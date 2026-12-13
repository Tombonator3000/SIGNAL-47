// core/album.ts
#include "S47Album.h"
#include "S47Body.h" // N-91 (s47.body.Budget)
#include "S47UfoTropes.h" // STUDY-20261205 (N-74a)
#include "S47PhotoOwn.h"
#include "S47PhotoLoop.h"
#include "S47PhotoGaze.h"
#include "S47GeigerSurvey.h"

#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInterface.h"
#include "S47Bodycam.h"
#include "S47Docs.h"
#include "S47CameraKit.h"
#include "S47FieldCamera.h"
#include "S47FilmFace.h"
#include "S47Image.h"
#include "S47Three.h"
#include "S47Web.h"

namespace
{
	/** Seconds of the night for an instant print to come up in the album. */
	const double DEVELOP = 90;
	const double MIN_SCORE = 0.05;
	double Rnd(double A, double B) { return A + FMath::FRand() * (B - A); }
	double NowMs() { return FPlatformTime::Seconds() * 1000.0; }
	FVector DirToThree(const FVector& U) { return FVector(U.X, U.Z, U.Y); }
}

const TCHAR* FS47Album::NOBODY = TEXT("Nobody was there when I took it.");
const TCHAR* FS47Album::FACE_LINE = TEXT("Nobody was there when I took it.");

FString FS47Album::RollText(int32 InLeft) { return FString::Printf(TEXT("%d of %d free frames left"), InLeft, ROLL); }

FS47Album::FS47Album(FS47AlbumDeps InD) : D(MoveTemp(InD))
{
	// the same figure as the glimpses, with a little more of a rim (the film sees more than the eye),
	// and round a figure the faint pale smear the film keeps; all three under the scene, hidden
	Ghost = S47SceneObject(D.Web, TEXT("album:ghost"));
	if (D.Web)
	{
		for (int32 I = 0; I < D.Web->PartCount(); ++I)
		{
			const FS47WebNode* N = D.Web->Node(I);
			if (N && N->Parent < 0 && N->Name == TEXT("album:halo")) Halos.Add(FS47Obj(D.Web, I));
		}
	}
	ShowFilmOnly(false);
}

namespace S47AlbumStood
{
	TAutoConsoleVariable<int32> CvStoodThere(TEXT("s47.photo.StoodThere"), 1, TEXT("STOOD-THERE-20261205 (N-66): 1 from night 8, after 22:00, a free frame taken 6 to 60 m ahead of a place where an earlier night's frame was taken (same scene, the old lens in the clear) keeps the small figure on that very spot, facing the lens, on the film only. Week 2 and 3 once a week, week 4 on twice; not in the frame the random edge figure is in. Saved. 0: exactly as before."));
	TAutoConsoleVariable<int32> CvStoodFinale(TEXT("s47.photo.StoodFinale"), 1, TEXT("STOOD-FINALE-20261205 (N-80): 1 from 22:00 at SARO, the first free frame taken while the leaving is under way keeps the small figure on the nearest old place where the player took a frame (6 to 60 m inside the frame; else the place most frames were taken from, if it is well in frame), without the week's quota. Once a night, saved. 0: as s47.photo.StoodThere alone."));
	/** FS47FreeformSession::NightOf, without the whole session. */
	int32 NightAt(double Clock) { return FMath::Max(1, int32(FMath::FloorToDouble((Clock - 8 * 3600.) / 86400.)) + 1); }
}

namespace S47AlbumFog
{
	TAutoConsoleVariable<int32> CvFilmFog(TEXT("s47.body.FilmFog"), 1, TEXT("FILM-FOG-20261205 (N-90): 1 a frame taken while the body still reads over the background after a taking (N-64, about the first forty hours) is developed veiled over the whole frame, the edges too, and its grade one step lower (never below FAINT, never twice), so the claim pays less. Said on the print's back and the darkroom wall. 0: exactly as before."));
}
bool FS47Album::FogOn() { return S47AlbumFog::CvFilmFog.GetValueOnGameThread() != 0; }
bool FS47Album::VeilsAt(float Dose, bool bOn) { return bOn && FMath::IsFinite(Dose) && Dose >= FogAt; }
int32 FS47Album::VeilGrade(int32 Grade, float Dose, bool bAlready, bool bOn)
{
	if (!VeilsAt(Dose, bOn) || bAlready || Grade <= S47PhotoLoop::GradeFaint) return Grade;
	return Grade - 1;
}
FString FS47Album::VeilTail(bool bVeiled) { return bVeiled && FogOn() ? FString(TEXT(" / FOGGED")) : FString(); }
FString FS47Album::VeilLine(bool bVeiled) { return bVeiled && FogOn() ? FString(TEXT("Veiled over the whole frame, the edges too.")) : FString(); }
bool FS47Album::StoodFinaleOn() { return S47AlbumStood::CvStoodFinale.GetValueOnGameThread() != 0; }
bool FS47Album::StoodFinaleNow(double Hour, bool bDeparting) { return bDeparting && (Hour >= 22.0 || Hour < 6.0); }
bool FS47Album::StoodFinaleSpent(bool bFinal, bool bDev, bool bFigureInFrame) { return bFinal && !bDev && bFigureInFrame; }

TOptional<FS47Album::FStood> FS47Album::StoodCommon(const TArray<FS47AlbumShot>& Shots, const FString& Scene, const FVector& NowEye, int32 Night)
{
	// the 10 m cell most frames were taken in (the latest eye in it), 6 to 60 m off; the projection is the caller's
	TMap<FIntPoint, int32> Count; TMap<FIntPoint, const FS47AlbumShot*> Latest;
	for (const FS47AlbumShot& S : Shots)
	{
		if (!S.Pose.IsSet() || !S.Pose->Valid() || S.Pose->Scene != Scene || !S.Enlarged.IsEmpty() || S.bUnavailable || S.bInTrail) continue;
		if (S47AlbumStood::NightAt(S.Clock) >= Night) continue;
		const FIntPoint Cell(FMath::FloorToInt(S.Pose->Eye.X / 10.0), FMath::FloorToInt(S.Pose->Eye.Z / 10.0));
		Count.FindOrAdd(Cell)++;
		const FS47AlbumShot*& L = Latest.FindOrAdd(Cell);
		if (!L || S.Clock > L->Clock) L = &S;
	}
	FIntPoint Top(0, 0); int32 TopN = 0;
	for (const TPair<FIntPoint, int32>& P : Count) if (P.Value > TopN || (P.Value == TopN && (P.Key.X < Top.X || (P.Key.X == Top.X && P.Key.Y < Top.Y)))) { Top = P.Key; TopN = P.Value; }
	if (!TopN) return {};
	const FS47AlbumShot* S = Latest[Top];
	const double Dist = FVector(S->Pose->Eye.X - NowEye.X, 0, S->Pose->Eye.Z - NowEye.Z).Size();
	if (Dist < 6.0 || Dist > 60.0) return {};
	return FStood{ S->Pose->Eye, S47AlbumStood::NightAt(S->Clock), Dist };
}

bool FS47Album::StoodOn() { return S47AlbumStood::CvStoodThere.GetValueOnGameThread() != 0; }

TOptional<FS47Album::FStood> FS47Album::StoodPick(const TArray<FS47AlbumShot>& Shots, const FString& Scene, const FVector& NowEye, const FVector& NowForward, double HalfFovDeg, int32 Night, double Hour, int32 UsedWeek, int32 UsedN, bool bFinale)
{
	if (Night < 8 || !(Hour >= 22.0 || Hour < 6.0) || Scene.IsEmpty()) return {};
	const int32 Week = (Night - 1) / 7 + 1;
	if (!bFinale && (Week < 2 || (UsedWeek == Week && UsedN >= (Week >= 4 ? 2 : 1)))) return {}; // STOOD-FINALE-20261205: the leaving's print keeps no quota
	const FVector Fwd = FVector(NowForward.X, 0, NowForward.Z).GetSafeNormal();
	TOptional<FStood> Best;
	for (const FS47AlbumShot& S : Shots)
	{
		if (!S.Pose.IsSet() || !S.Pose->Valid() || S.Pose->Scene != Scene || !S.Enlarged.IsEmpty() || S.bUnavailable || S.bInTrail) continue;
		const int32 Then = S47AlbumStood::NightAt(S.Clock);
		if (Then >= Night) continue;
		const FVector Flat(S.Pose->Eye.X - NowEye.X, 0, S.Pose->Eye.Z - NowEye.Z);
		const double Dist = Flat.Size();
		if (Dist < 6.0 || Dist > 60.0 || FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Flat / Dist, Fwd), -1.0, 1.0))) > HalfFovDeg) continue; // inside the frustum's width
		// the leaving's print takes the nearest place, the N-66 frame the latest night
		if (!Best || (bFinale ? Dist < Best->Dist : Then > Best->Night)) Best = FStood{ S.Pose->Eye, Then, Dist };
	}
	return Best;
}

FS47Cam FS47Album::PhotoCam() const
{
	// fcam.photoCam: the player's eye, the photograph's lens (PHOTO_FOV, 16:10)
	FS47Cam C;
	C.Fov = D.Fcam ? D.Fcam->LensFov() : US47FieldCamera::PHOTO_FOV; // CAMERA-UPGRADES-20261116: the lens on now
	C.Aspect = double(US47FieldCamera::PHOTO_W) / US47FieldCamera::PHOTO_H;
	if (!D.Fcam) return C;
	const FRotationMatrix R(D.Fcam->PhotoRot);
	C.Pos = S47Three::ToThree(D.Fcam->PhotoLoc);
	C.Forward = DirToThree(R.GetUnitAxis(EAxis::X));
	C.Right = DirToThree(R.GetUnitAxis(EAxis::Y));
	C.Up = DirToThree(R.GetUnitAxis(EAxis::Z));
	return C;
}

void FS47Album::ShowFilmOnly(bool bOn)
{
	Ghost.SetVisible(bOn);
	for (FS47Obj& H : Halos) H.SetVisible(bOn);
}

void FS47Album::PlaceHalos(const TArray<FVector>& Figs)
{
	// the smears behind the figures in this frame (the glimpse, the one on the film only), and the
	// rest far under the ground: drawn in every free frame all the same
	const FS47Cam Cam = PhotoCam();
	for (int32 I = 0; I < Halos.Num(); ++I)
	{
		if (Figs.IsValidIndex(I))
		{
			const FVector& F = Figs[I];
			const FVector Away = FVector(F.X - Cam.Pos.X, 0, F.Z - Cam.Pos.Z).GetSafeNormal();
			Halos[I].SetPosition(FVector(F.X, F.Y + 0.62, F.Z) + Away * 0.35);
		}
		else Halos[I].SetPosition(FVector(Cam.Pos.X, -9000, Cam.Pos.Z));
		Halos[I].SetQuaternion(Cam.Quaternion());
	}
}

int32 FS47Album::Left() const { return FMath::Max(0, Data.FilmCapacity - Data.Shots.Num() - Data.Discarded - (D.Extra ? D.Extra() : 0)); }

bool FS47Album::Discard(const FString& Id)
{
	if (Id.IsEmpty() || (Data.Face && Data.Face->Id == Id)) return false;
	const int32 At = Data.Shots.IndexOfByPredicate([&](const FS47AlbumShot& S) { return S.Id == Id; });
	if (At == INDEX_NONE) return false;
	Data.Shots.RemoveAt(At); ++Data.Discarded;
	return true;
}

bool FS47Album::AddFilm(int32 Frames)
{
 // Only the explicit Freeform stock action calls this; Story retains its original roll.
 if (Frames <= 0 || Frames > 1000000 - Data.FilmCapacity) return false;
 Data.FilmCapacity += Frames;
 return true;
}

FS47AlbumShot FS47Album::Expose()
{
	US47FieldCamera* F = D.Fcam;
	const double T0 = NowMs();
	if (F) F->Sync();
	const double Clock = D.Clock ? D.Clock() : 0;
	const FString Place = D.Place ? D.Place() : FString();
	const int32 N = Data.Shots.Num();
	// the face a foot from the lens, once (core/filmFace.ts); a frame that keeps it keeps nothing else
	const bool bFace = bForceFace || (!Data.Face && D.Face && D.Face());
	bForceFace = false;
	// someone at the edge of the frame, on the film only
	const double Day = FMath::Fmod(FMath::Fmod(Clock, 86400.0) + 86400.0, 86400.0), K = FMath::Clamp((Day - 2.5 * 3600) / (2.5 * 3600), 0.0, 1.0);
	// STOOD-THERE-20261205 (s47.photo.StoodThere): the figure on the player's own old footprint comes before the dice, and then the dice
	// do not roll for this frame
	TOptional<FVector> GhostAt;
	const bool bDevF = bDevFinale; bDevFinale = false;
	bool bStood = false, bLast = false;
	int32 StoodNight = 0; // STUDY-20261205: the night the lens stood there (0: F10's)
	const int32 NightNow = S47AlbumStood::NightAt(Clock);
	// STOOD-FINALE-20261205 (s47.photo.StoodFinale): the first frame of the leaving, at SARO, once a night
	const bool bFin = !bFace && (bDevF || (StoodFinaleOn() && Data.StoodFinale != NightNow && D.Departure && D.Web && D.Web->Area() == TEXT("saro") && StoodFinaleNow(Day / 3600.0, D.Departure())));
	// STUDY-20261205 (N-74a, s47.study.OneGate): N-66's figure not on a night something else has already studied the player (F10's figure aside);
	// the last print (N-80) is never held by the gate
	const bool bStoodFree = StoodOn() && (DevStoodEye.IsSet() || !S47UfoTropes::StudyTaken(NightNow));
	if (!bFace && F && D.GhostGround && (bStoodFree || bFin))
	{
		const FS47Cam SCam = PhotoCam();
		const double HalfH = FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(FMath::DegreesToRadians(SCam.Fov) / 2) * SCam.Aspect));
		TOptional<FStood> Pick = StoodPick(Data.Shots, D.Web ? D.Web->Area() : FString(), SCam.Pos, SCam.Forward, HalfH, S47AlbumStood::NightAt(Clock), Day / 3600.0, Data.StoodWeek, Data.StoodN, bFin);
		if (bFin && !Pick && !DevStoodEye)
		{
			// no place in the frustum's width: the place most frames were taken from, if the lens sees it (6 to 60 m, well inside the frame); else the next frame tries
			Pick = StoodCommon(Data.Shots, D.Web ? D.Web->Area() : FString(), SCam.Pos, NightNow);
			if (Pick)
			{
				const FS47Projection Q = F->Project(FVector(Pick->Eye.X, Pick->Eye.Y - 1.6, Pick->Eye.Z));
				if (!Q.bFront || Q.U < 0.05 || Q.U > 0.95 || Q.V < 0.05 || Q.V > 0.95) Pick.Reset();
			}
		}
		if (DevStoodEye) { Pick = FStood{ *DevStoodEye, 0, FVector::Dist(FVector(DevStoodEye->X, 0, DevStoodEye->Z), FVector(SCam.Pos.X, 0, SCam.Pos.Z)) }; DevStoodEye.Reset(); }
		if (Pick)
		{
			GhostAt = PlaceGhostAt(Pick->Eye, D.GhostGround());
			if (GhostAt)
			{
				bStood = true; bLast = bFin; StoodNight = bFin ? 0 : Pick->Night; // (STUDY-20261205: the last print is not logged)
				if (bFin) { UE_LOG(LogTemp, Display, TEXT("S47: album: the last print, someone where the player stood on night %d (%.1f m)"), Pick->Night, Pick->Dist); }
				else { UE_LOG(LogTemp, Display, TEXT("S47: album: on the film where the player stood on night %d (%.1f m)"), Pick->Night, Pick->Dist); }
			}
		}
	}
	TFunction<double(double, double)> Ground;
	if (!bStood && !bFace && Data.Ghosts < 2 && (bForceGhost || (N >= 3 && FMath::FRand() < 0.05 + 0.12 * K)) && D.GhostGround) Ground = D.GhostGround();
	if (!bStood) bForceGhost = false;
	if (!bStood && Ground) GhostAt = PlaceGhost(Ground);
	TArray<FS47Subject> List = D.Subjects ? D.Subjects() : TArray<FS47Subject>();
	if (GhostAt)
	{
		FS47Subject S;
		S.Name = TEXT("someone on the film only"); S.At = { FVector(GhostAt->X, GhostAt->Y + 0.7, GhostAt->Z) }; S.R = 0.45; S.Max = 60; S.Odd = NOBODY; S.H = 1.25;
		List.Add(S);
	}
	const TArray<FSeen> Seen = InFrame(List);
	const double T1 = NowMs();
	const bool bSmall = D.Small && D.Small();
	const FS47Cam Cam = PhotoCam();
	// the figure and the smears are drawn in every free frame, far under the ground when they are not
	// in this one, so the frame that keeps one costs no more than any other (no stutter to give it away)
	if (!GhostAt) Ghost.SetPosition(FVector(Cam.Pos.X, -9000, Cam.Pos.Z));
	const bool bGlimpse = Seen.ContainsByPredicate([](const FSeen& X) { return X.S->Odd == NOBODY && X.S->Name == TEXT("someone"); });
	const FS47Obj G = bGlimpse ? S47SceneObject(D.Web, TEXT("glimpse")) : FS47Obj();
	TArray<FVector> Figs;
	if (GhostAt) Figs.Add(*GhostAt);
	if (G && G.Visible()) Figs.Add(G.Position());
	PlaceHalos(Figs);
	const double Seed = FMath::FloorToDouble(Clock * 1000) + N * 7919;
	const int32 Side = (US47FieldCamera::ToUint32(Seed) >> 4) & 1 ? 1 : -1;
	FS47SnapOptions O;
	O.Before = [this] { if (D.Before) D.Before(); ShowFilmOnly(true); };
	O.After = [this] { ShowFilmOnly(false); if (D.After) D.After(); };
	O.Seed = Seed;
	O.W = bSmall ? 320 : 640;
	O.Super = !bSmall && D.Negative && D.Negative() ? 2 : 1;
	// CAMERA-UPGRADES-20261116: the flash, armed and in hand, fires for the player's own free frames (S47CameraKit.h)
	O.bFlash = F && F->bFlashOn && D.Flash && D.Flash();
	// D48-20261110 (D46-27): the data back's date in the corner of every frame, on the film before the grain (and on the face's frame too)
	const FString Imprint = D.Date ? US47FieldCamera::DataBackText(D.Date(Clock)) : FString();
	// HIVE-MARK3-20261203 (s47.hive.MarkRest; TOTAL-PAKKE.md 2.4 H, K): a photograph of the lights shows one point more than the player
	// saw, small and soft on the film, too near and low (week 1 once in the week, week 2 the Hive's lights on a lure's night)
	FVector2D HmUv = FVector2D::ZeroVector; TArray<FVector2D> HmRef; int32 HmNight = 0; float HmGain = 0.f;
	if (F && !bFace && D.MarkLights)
	{
		TArray<FVector> HmLights; S47HiveMark::FMark HmMk; int32 HmAsked = 0;
		if (D.MarkLights(HmLights, HmMk, HmAsked) && HmMk.bShow && HmAsked > 0)
		{
			for (const FVector& HmAt : HmLights)
			{
				const FS47Projection HmQ = F->Project(HmAt);
				if (HmQ.bFront && HmQ.U >= .03 && HmQ.U <= .97 && HmQ.V >= .03 && HmQ.V <= .97) HmRef.Add(FVector2D(HmQ.U, HmQ.V));
			}
			if (HmRef.Num() && S47HiveMark::PhotoFourth(HmMk.Stage, HmRef, double(US47FieldCamera::PHOTO_W) / double(US47FieldCamera::PHOTO_H), HmUv))
			{ HmNight = HmAsked; HmGain = HmMk.Stage == S47HiveMark::EStage::Three ? .7f : .85f; }
		}
	}
	// N-90 FILM-FOG-20261205: the dose is read once; the pixels and the flag both follow it
	const float FogDose = bDevVeil ? FogAt : (D.BodyRead ? D.BodyRead() : 0.f);
	// N-91 (s47.body.Budget): one photo penalty a frame: the veil only with steady hands (N-62's floor 0); the hands own the nights
	const bool bVeilNow = FogOn() && !bFace && (bDevVeil || (VeilsAt(FogDose, true) && !(S47Body::BudgetOn() && S47Body::Shake() > 0)));
	if (bFace || !Imprint.IsEmpty() || HmNight > 0 || bVeilNow) O.Post = [Seed, Side, bFace, Imprint, HmNight, HmUv, HmRef, HmGain, bVeilNow](TArray<FColor>& Raw, int32 W, int32 H)
	{
		// the veil: lifted blacks and flattened contrast over the whole frame, edges too, before the date stamp so that stays crisp
		if (bVeilNow) for (FColor& C : Raw) { C.R = uint8(FMath::Clamp(FMath::RoundToInt(C.R * 0.7f + 63.f), 0, 255)); C.G = uint8(FMath::Clamp(FMath::RoundToInt(C.G * 0.7f + 63.f), 0, 255)); C.B = uint8(FMath::Clamp(FMath::RoundToInt(C.B * 0.7f + 63.f), 0, 255)); }
		if (HmNight > 0) S47HiveMark::FilmPoint(Raw, W, H, HmUv, HmRef, HmGain);
		if (bFace) S47FilmFace::FilmFace(Raw, W, H, Seed, Side);
		if (!Imprint.IsEmpty()) US47FieldCamera::DataBack(Raw, W, H, Imprint);
	};
 FS47PhotoPose Pose;
 if(F&&D.Web){Pose.Scene=D.Web->Area();Pose.Eye=S47Three::ToThree(F->PhotoLoc);Pose.Forward=S47Three::ToThree(F->PhotoRot.Vector()).GetSafeNormal();Pose.Fov=F->LensFov();}
	FS47Snap Snap;
	// LOOP-R3C-20261116: no flash (and nobody out there seeing one) for a frame that did not render
	if (F) { Snap = F->Snap(O); if (FlashGoesOff(O.bFlash, Snap.bRendered) && D.Fired) D.Fired(); }
	else { Snap.W = O.W; Snap.H = O.W * 400 / 640; Snap.Px.Init(FColor(0, 0, 0, 255), Snap.W * Snap.H); }
	// (view.draw: the screen is never touched by the photograph here)
	const FString Url = S47Image::ToDataUrl(Snap.Px, Snap.W, Snap.H, true, bSmall ? 62 : 74);
	TArray<FString> Odd, Names;
	for (const FSeen& X : Seen) if (!X.S->Odd.IsEmpty()) Odd.AddUnique(X.S->Odd);
	for (const FSeen& X : Seen) if (X.S->Odd.IsEmpty()) Names.Add(X.S->Name);
	if (bLast && GhostAt && StoodFinaleSpent(true, bDevF, Seen.ContainsByPredicate([](const FSeen& X) { return X.S->Name == TEXT("someone on the film only"); }))) Data.StoodFinale = NightNow; // the quota is not touched; the one print a night
	else if (bStood && GhostAt && !bLast && Odd.Contains(NOBODY))
	{
		const int32 SWeek = (S47AlbumStood::NightAt(Clock) - 1) / 7 + 1;
		Data.StoodN = Data.StoodWeek == SWeek ? Data.StoodN + 1 : 1; Data.StoodWeek = SWeek;
		// STUDY-20261205 (N-74a): in the log of being studied (where the player is: N-43's ring), and the night is had; F10's frame is not
		if (StoodNight > 0) S47UfoTropes::NoteStudy(S47AlbumStood::NightAt(Clock), S47Dossier::EStudy::Stood, Clock, nullptr, StoodNight, FString(), true);
	}
	else if (GhostAt && !bLast && Odd.Contains(NOBODY)) Data.Ghosts++;
	// "S-03 and B-12.", "Halley's comet, low in the south, and the truck."
	const FString Main = Names.Num() ? FString::Join(Names, Names[0].Contains(TEXT(",")) ? TEXT(", and ") : TEXT(" and ")) + TEXT(".") : Snap.Mean < 15 && !Odd.Num() ? FString(S47PhotoOwn::EmptyCaption(S47PhotoOwn::LateTitle())) : FString();
	// the print with the face is written about for that alone
	TArray<FString> Parts;
	if (!Main.IsEmpty()) Parts.Add(Main.Left(1).ToUpper() + Main.Mid(1));
	Parts.Append(Odd);
	FS47AlbumShot Shot;
	Shot.Id = FString::Printf(TEXT("free%d@%d"), N + 1, int32(FMath::FloorToDouble(Clock + 0.5)));
	Shot.Url = Url; Shot.Clock = Clock; Shot.Place = Place;
	Shot.bFlash = FlashGoesOff(O.bFlash, Snap.bRendered); // LOOP-R2A-20261116
	if (HmNight > 0 && Snap.bRendered) { Shot.HiveMark = HmNight; S47HiveMark::NoteShown(S47HiveMark::EChannel::Photo, HmNight); }
	if (Snap.Neg.Num()) Shot.Neg = S47Image::ToDataUrl(Snap.Neg, Snap.NegW, Snap.NegH, true, 64);
 if(Snap.bRendered&&Pose.Valid())Shot.Pose=Pose;
	Shot.LabStage = D.RequiresLab && D.RequiresLab() ? 0 : -1;
	Shot.Text = bFace ? FString(FACE_LINE) : FString::Join(Parts, TEXT(" "));
	if (Odd.Num() || bFace) Shot.bOdd = true;
	for (const FSeen& X : Seen)
	{
		if (X.S->Target.IsEmpty() || !F) continue;
		const FS47Projection Q = F->Project(X.P);
		Shot.Targets.RemoveAll([&X](const TPair<FString, FVector2D>& T) { return T.Key == X.S->Target; });
		Shot.Targets.Add(TPair<FString, FVector2D>(X.S->Target, FVector2D(Q.U, Q.V)));
	}
	// PHOTO-LOOP-20261122 (S47PhotoLoop.h, s47.photo.Coherence): a known landmark in the frame keeps its target even when the caption had no
	// room to name it (two names at most, one of a group): in the frame, legible (MIN_SCORE) and in the clear, as InFrame asks of what it
	// names; its three likeliest points at most are traced, once a frame (never every frame).
	if (F && S47PhotoLoop::Coherence())
		for (const FS47Subject& S : List)
		{
			if (!S.Target.StartsWith(S47PhotoLoop::LandmarkTarget) || Shot.Targets.ContainsByPredicate([&S](const TPair<FString, FVector2D>& T) { return T.Key == S.Target; })) continue;
			int32 Tried = 0;
			for (const FVector& P : S.At)
			{
				if (Tried >= 3) break;
				const double Dist = FVector::Dist(P, Cam.Pos);
				if (Dist > S.Max.Get(120) * S47CameraKit::Reach(F->Zoom) || Dist < 0.25) continue;
				const FS47Projection Q = F->Project(P);
				if (!Q.bFront || Q.U < 0.01 || Q.U > 0.99 || Q.V < 0.01 || Q.V > 0.99) continue;
				const double Ang = S.Ang ? *S.Ang : FMath::RadiansToDegrees(FMath::Atan(S.R.Get(1) / Dist));
				const double Off = FMath::Min(1.0, FMath::Sqrt(FMath::Square((Q.U - 0.5) * US47FieldCamera::PHOTO_W / US47FieldCamera::PHOTO_H) + FMath::Square(Q.V - 0.5)) / 0.9);
				if (S.W.Get(1) * FMath::Min(1.0, Ang / 8) * (1 - 0.5 * Off) < MIN_SCORE) continue;
				++Tried;
				if (Blocked(Cam.Pos, P, S.R.Get(1), S.bSky ? 1500 : 1e30)) continue;
				Shot.Targets.Add(TPair<FString, FVector2D>(S.Target, FVector2D(Q.U, Q.V)));
				break;
			}
		}
	if (D.Tag && Snap.bRendered) D.Tag(Shot);
	// PHOTO-GAZE-20261203 (s47.photo.GazeProof): a legible frame (the Director graded it) with a watched thing standing in the lens's own
	// frame and a clear line: a seen photograph (its gaze verdict tonight seen, the line in the log) and its grade one step up. Read while
	// the camera still stands at the lens.
	if (F && D.Web && Snap.bRendered && !bFace && Shot.Grade >= S47PhotoLoop::GradeFaint)
	{
		Shot.GazeSeen = S47PhotoGaze::Seen(D.Web, *F, Shot.Targets);
		if (!Shot.GazeSeen.IsEmpty())
		{
			const int32 Was = Shot.Grade;
			Shot.Grade = S47PhotoGaze::Lift(Shot.Grade, true);
			UE_LOG(LogTemp, Display, TEXT("S47: photo gaze %s: %s graded %s -> %s"), *Shot.GazeSeen, *Shot.Id, *S47PhotoLoop::GradeWord(Was), *S47PhotoLoop::GradeWord(Shot.Grade));
		}
	}
	// N-90 FILM-FOG-20261205 (s47.body.FilmFog): the body still reads over the background (N-64): the film is veiled all over, its grade one step down
	// (the claim's pay and what Dr. Ward reads go with the grade). After the gaze proof's lift; a face frame and a failed render are left alone.
	if (bVeilNow && Snap.bRendered)
	{
		const float Dose = FogDose;
		bDevVeil = false;
		const int32 Was = Shot.Grade;
		Shot.bVeiled = true;
		Shot.Grade = Shot.Grade >= 0 && S47PhotoLoop::Grade() ? VeilGrade(Shot.Grade, Dose, false, true) : Shot.Grade;
		UE_LOG(LogTemp, Display, TEXT("S47: photo: veiled by the body (grade %s -> %s)"), *S47PhotoLoop::GradeWord(Was), *S47PhotoLoop::GradeWord(Shot.Grade));
	}
	Data.Shots.Add(Shot);
	// The saves have room for so many negatives: the oldest give theirs up.
	{
		int32 Kept = 0;
		for (int32 I = Data.Shots.Num() - 1; I >= 0; --I) if (!Data.Shots[I].Neg.IsEmpty() && ++Kept > MostNegatives) Data.Shots[I].Neg.Empty();
	}
	if (bFace) Data.Face = FS47FaceSave{ Shot.Id };
	FLast L;
	L.Names = Names; L.Odd = Odd; L.Mean = Snap.Mean; L.Ms = NowMs() - T0; L.LookMs = T1 - T0; L.bGhost = GhostAt.IsSet(); L.bFace = bFace;
	if (bFace) L.Eye = S47FilmFace::FilmFaceEye(Side);
	Last = L;
	if (D.Done) D.Done(Shot, N == 0, Left());
	return Shot;
}

bool FS47Album::ExposeFrom(const FVector& Eye, const FVector& Look, const FString& Text, const FString& Place, FString& OutId)
{
	US47FieldCamera* F = D.Fcam;
	if (!F || (Look - Eye).IsNearlyZero()) return false;
	const FVector OldLoc = F->PhotoLoc;
	const FRotator OldRot = F->PhotoRot;
	F->PhotoLoc = S47Three::ToUE(Eye);
	F->PhotoRot = (S47Three::ToUE(Look) - F->PhotoLoc).Rotation();
	const double Clock = D.Clock ? D.Clock() : 0;
	const int32 N = Data.Shots.Num();
	FS47SnapOptions O;
	O.Before = [this] { if (D.Before) D.Before(); };
	O.After = [this] { if (D.After) D.After(); };
	O.Seed = FMath::FloorToDouble(Clock * 1000) + N * 7919 + 13;
	const bool bSmall = D.Small && D.Small();
	O.W = bSmall ? 320 : 640;
	O.Super = !bSmall && D.Negative && D.Negative() ? 2 : 1;
	// N1110 (D46-13): its frames come off a surveillance tape (wide lens, green monochrome, smear, noise) with the unit label and the
	// date and time burned in, in place of the film data back; only these frames, never the player's own photographs.
	const FDateTime Day = D.Date ? D.Date(Clock) : FDateTime(1986, 4, 28);
	const FString Stamp = FS47Bodycam::StampText(FS47Bodycam::Stamp(Day.GetMonth(), Day.GetDay(), Day.GetYear(), Clock));
	O.Post = [Stamp, Seed = O.Seed](TArray<FColor>& Raw, int32 W, int32 H) { US47FieldCamera::TripCamLook(Raw, W, H, Seed, Stamp, TEXT("TRIP CAM 3")); };
	// CAMERA-UPGRADES-20261116: the trip camera has its own wide lens, whatever the player's camera has on
	const double OldZoom = F->Zoom; const bool bOldFlash = F->bLastFlash;
	F->Zoom = 1;
	const FS47Snap Snap = F->Snap(O);
	F->Zoom = OldZoom; F->bLastFlash = bOldFlash;
	F->PhotoLoc = OldLoc;
	F->PhotoRot = OldRot;
	if (!Snap.bRendered) return false;
	FS47AlbumShot Shot;
	Shot.Id = FString::Printf(TEXT("trip%d@%d"), N + 1, int32(FMath::FloorToDouble(Clock + 0.5)));
	Shot.Url = S47Image::ToDataUrl(Snap.Px, Snap.W, Snap.H, true, bSmall ? 62 : 74);
	if (Snap.Neg.Num()) Shot.Neg = S47Image::ToDataUrl(Snap.Neg, Snap.NegW, Snap.NegH, true, 64);
	Shot.Clock = Clock; Shot.Place = Place; Shot.Text = Text; Shot.bOdd = true;
	Shot.LabStage = D.RequiresLab && D.RequiresLab() ? 0 : -1;
	// Its own film: one more frame on the books, so Left() is what it was.
	Data.FilmCapacity += 1;
	Data.Shots.Add(Shot);
	OutId = Shot.Id;
	return true;
}

bool FS47Album::ExposeRoom(const FVector& Eye, const FVector& Look, const FString& Text, const FString& Place, FString& OutId)
{
	US47FieldCamera* F = D.Fcam;
	if (!F || (Look - Eye).IsNearlyZero()) return false;
	const FVector OldLoc = F->PhotoLoc;
	const FRotator OldRot = F->PhotoRot;
	F->PhotoLoc = S47Three::ToUE(Eye);
	F->PhotoRot = (S47Three::ToUE(Look) - F->PhotoLoc).Rotation();
	const double Clock = D.Clock ? D.Clock() : 0;
	const int32 N = Data.Shots.Num();
	FS47SnapOptions O;
	O.Before = [this] { if (D.Before) D.Before(); };
	O.After = [this] { if (D.After) D.After(); };
	O.Seed = FMath::FloorToDouble(Clock * 1000) + N * 7919 + 29;
	const bool bSmall = D.Small && D.Small();
	O.W = bSmall ? 320 : 640;
	O.Super = 1;
	// the player's own film: its grain, and the data back's date in the corner as on every frame of the roll
	const FString Imprint = D.Date ? US47FieldCamera::DataBackText(D.Date(Clock)) : FString();
	if (!Imprint.IsEmpty()) O.Post = [Imprint](TArray<FColor>& Raw, int32 W, int32 H) { US47FieldCamera::DataBack(Raw, W, H, Imprint); };
	const double OldZoom = F->Zoom; const bool bOldFlash = F->bLastFlash;
	F->Zoom = 1;
	const FS47Snap Snap = F->Snap(O);
	F->Zoom = OldZoom; F->bLastFlash = bOldFlash;
	F->PhotoLoc = OldLoc;
	F->PhotoRot = OldRot;
	if (!Snap.bRendered) return false;
	FS47AlbumShot Shot;
	Shot.Id = FString::Printf(TEXT("free%d@%d"), N + 1, int32(FMath::FloorToDouble(Clock + 0.5)));
	Shot.Url = S47Image::ToDataUrl(Snap.Px, Snap.W, Snap.H, true, bSmall ? 62 : 74);
	Shot.Clock = Clock; Shot.Place = Place; Shot.Text = Text; Shot.bOdd = true; Shot.bExtraFrame = true;
	Shot.LabStage = D.RequiresLab && D.RequiresLab() ? 3 : -1;
	Data.FilmCapacity += 1;
	Data.Shots.Add(Shot);
	OutId = Shot.Id;
	return true;
}

bool FS47Album::ExposeTrail(const FVector& Eye, const FVector& Look, const FString& Text, const FString& Place, bool bOdd, FString& OutId)
{
	US47FieldCamera* F = D.Fcam;
	if (!F || (Look - Eye).IsNearlyZero()) return false;
	const FVector OldLoc = F->PhotoLoc;
	const FRotator OldRot = F->PhotoRot;
	const double OldZoom = F->Zoom; const bool bOldFlash = F->bLastFlash;
	F->PhotoLoc = S47Three::ToUE(Eye);
	F->PhotoRot = (S47Three::ToUE(Look) - F->PhotoLoc).Rotation();
	F->Zoom = 1; // its own fixed lens, whatever the player's camera has on
	const double Clock = D.Clock ? D.Clock() : 0;
	const int32 N = Data.Shots.Num();
	FS47SnapOptions O;
	O.Before = [this] { if (D.Before) D.Before(); };
	O.After = [this] { if (D.After) D.After(); };
	O.Seed = FMath::FloorToDouble(Clock * 1000) + N * 7919 + 29;
	const bool bSmall = D.Small && D.Small();
	O.W = bSmall ? 320 : 640;
	O.Super = !bSmall && D.Negative && D.Negative() ? 2 : 1;
	// A 1986 trail camera is a 35 mm camera with a flash and a date back: the film's own look and the date in the corner, as the
	// player's frames have, never the trip camera's tape. Its flash lights the ground in front of the post, and it is
	// seen: the screen's flash (US47FieldCamera::FlashScreen) goes off with it, a tell that the camera fired (kept on purpose, N-21 review).
	O.bFlash = true;
	const FString Imprint = D.Date ? US47FieldCamera::DataBackText(D.Date(Clock)) : FString();
	if (!Imprint.IsEmpty()) O.Post = [Imprint](TArray<FColor>& Raw, int32 W, int32 H) { US47FieldCamera::DataBack(Raw, W, H, Imprint); };
	const FS47Snap Snap = F->Snap(O);
	bool bKept = false;
	if (Snap.bRendered)
	{
		FS47AlbumShot Shot;
		int32 Next = N;
		do { Shot.Id = FString::Printf(TEXT("trail%d@%d"), ++Next, int32(FMath::FloorToDouble(Clock + 0.5))); }
		while (Data.Shots.ContainsByPredicate([&Shot](const FS47AlbumShot& S) { return S.Id == Shot.Id; }));
		Shot.Url = S47Image::ToDataUrl(Snap.Px, Snap.W, Snap.H, true, bSmall ? 62 : 74);
		if (Snap.Neg.Num()) Shot.Neg = S47Image::ToDataUrl(Snap.Neg, Snap.NegW, Snap.NegH, true, 64);
		Shot.Clock = Clock; Shot.Place = Place; Shot.Text = Text; Shot.bOdd = bOdd;
		Shot.bFlash = FlashGoesOff(true, Snap.bRendered);
		Shot.LabStage = D.RequiresLab && D.RequiresLab() ? 0 : -1;
		Shot.bInTrail = Shot.LabStage == 0;
		// What is really in the frame, by the same rules as the player's own (the night's drawn subjects, the place, a claim); read while
		// the camera still stands at the lens.
		if (D.Tag) D.Tag(Shot);
		// Its own film: one more frame on the books, so Left() is what it was.
		Data.FilmCapacity += 1;
		Data.Shots.Add(Shot);
		{
			int32 Kept = 0;
			for (int32 I = Data.Shots.Num() - 1; I >= 0; --I) if (!Data.Shots[I].Neg.IsEmpty() && ++Kept > MostNegatives) Data.Shots[I].Neg.Empty();
		}
		if (D.Remote) D.Remote(Data.Shots.Last());
		OutId = Shot.Id; bKept = true;
	}
	F->Zoom = OldZoom; F->bLastFlash = bOldFlash;
	F->PhotoLoc = OldLoc;
	F->PhotoRot = OldRot;
	return bKept;
}

int32 FS47Album::TakeFromTrail(const TArray<FString>& Ids)
{
	int32 N = 0;
	for (FS47AlbumShot& S : Data.Shots) if (S.bInTrail && (Ids.IsEmpty() || Ids.Contains(S.Id))) { S.bInTrail = false; ++N; }
	return N;
}
int32 FS47Album::InTrail() const { int32 N = 0; for (const FS47AlbumShot& S : Data.Shots) N += S.bInTrail ? 1 : 0; return N; }

FString FS47Album::AddEnlargement(const FS47AlbumShot& From, const TArray<FColor>& Px, int32 W, int32 H, const FString& Text, const TPair<FString, FVector2D>& Target)
{
	if (W <= 0 || H <= 0 || Px.Num() != W * H) return FString();
	FS47AlbumShot Shot;
	int32 N = Data.Shots.Num();
	do { Shot.Id = FString::Printf(TEXT("enl%d@%d"), ++N, int32(FMath::FloorToDouble(From.Clock + 0.5))); }
	while (Data.Shots.ContainsByPredicate([&Shot](const FS47AlbumShot& S) { return S.Id == Shot.Id; }));
	Shot.Url = S47Image::ToDataUrl(Px, W, H, true, 74);
	Shot.Clock = From.Clock; Shot.Place = From.Place; Shot.Pose = From.Pose; Shot.Text = Text; Shot.Enlarged = From.Id;
	Shot.LabStage = -1; // a finished print off the enlarger
	if (!Target.Key.IsEmpty()) Shot.Targets.Add(Target);
	// Paper, not film: one more frame on the books, so Left() is what it was.
	Data.FilmCapacity += 1;
	Data.Shots.Add(Shot);
	return Shot.Id;
}

bool FS47Album::AddUnbidden(bool bGround)
{
	if (Left() <= 0) return false;
	const double Clock = D.Clock ? D.Clock() : 0;
	const bool bSmall = D.Small && D.Small();
	const int32 W = bSmall ? 320 : 640, H = W * 400 / 640;
	const double Seed = FMath::FloorToDouble(Clock * 1000) + Data.Shots.Num() * 104729 + 31;
	FRandomStream R(int32(US47FieldCamera::ToUint32(Seed) & 0x7fffffff));
	constexpr int32 GX = 12, GY = 8;
	double Coarse[(GY + 1) * (GX + 1)];
	for (double& C : Coarse) C = R.FRand();
	TArray<FColor> Px;
	Px.SetNumUninitialized(W * H);
	for (int32 Y = 0; Y < H; ++Y) for (int32 X = 0; X < W; ++X)
	{
		double V = 4 + 5.0 * Y / H;
		if (bGround)
		{
			// mottled earth: a slow unevenness, nothing in it that reads as a thing
			const double Fx = double(X) / W * GX, Fy = double(Y) / H * GY;
			const int32 Ix = FMath::Min(int32(Fx), GX - 1), Iy = FMath::Min(int32(Fy), GY - 1);
			const double Tx = Fx - Ix, Ty = Fy - Iy;
			const double A = FMath::Lerp(Coarse[Iy * (GX + 1) + Ix], Coarse[Iy * (GX + 1) + Ix + 1], Tx);
			const double B = FMath::Lerp(Coarse[(Iy + 1) * (GX + 1) + Ix], Coarse[(Iy + 1) * (GX + 1) + Ix + 1], Tx);
			V = 9 + 16 * FMath::Lerp(A, B, Ty);
		}
		const uint8 G = uint8(FMath::Clamp(V, 0.0, 255.0));
		Px[Y * W + X] = FColor(G, G, uint8(FMath::Min(255, int32(G) + 2)), 255);
	}
	// stars over the sky, a few pale stones on the ground: small, sparse, a little different in brightness
	const int32 Specks = bGround ? 22 : 70;
	for (int32 I = 0; I < Specks; ++I)
	{
		const int32 Sx = R.RandRange(1, W - 3), Sy = R.RandRange(1, H - 3);
		const int32 Br = R.RandRange(bGround ? 40 : 90, bGround ? 90 : 230);
		for (int32 Dy = 0; Dy < 2; ++Dy) for (int32 Dx = 0; Dx < 2; ++Dx)
		{
			const uint8 G = uint8(Dx + Dy == 0 ? Br : Br / 3);
			Px[(Sy + Dy) * W + Sx + Dx] = FColor(G, G, G, 255);
		}
	}
	US47FieldCamera::FilmLook(Px, W, H, Seed);
	FS47AlbumShot Shot;
	int32 N = Data.Shots.Num();
	do { Shot.Id = FString::Printf(TEXT("free%d@%d"), ++N, int32(FMath::FloorToDouble(Clock + 0.5))); }
	while (Data.Shots.ContainsByPredicate([&Shot](const FS47AlbumShot& S) { return S.Id == Shot.Id; }));
	Shot.Url = S47Image::ToDataUrl(Px, W, H, true, bSmall ? 62 : 74);
	Shot.Clock = Clock; Shot.Place = D.Place ? D.Place() : FString();
	Shot.LabStage = D.RequiresLab && D.RequiresLab() ? 0 : -1;
	Data.Shots.Add(Shot);
	return true;
}

TPair<TArray<FString>, TArray<FString>> FS47Album::Peek()
{
	if (D.Fcam) D.Fcam->Sync();
	const TArray<FS47Subject> List = D.Subjects ? D.Subjects() : TArray<FS47Subject>();
	const TArray<FSeen> Seen = InFrame(List);
	TPair<TArray<FString>, TArray<FString>> Out;
	for (const FSeen& X : Seen) (X.S->Odd.IsEmpty() ? Out.Key : Out.Value).Add(X.S->Odd.IsEmpty() ? X.S->Name : X.S->Odd);
	return Out;
}

void FS47Album::Restore(const S47J::FObj& V)
{
	Data = FS47AlbumSave();
	if (V.IsValid())
	{
		const double Capacity = S47J::Num(V, TEXT("filmCapacity"), ROLL);
		if (FMath::IsFinite(Capacity) && Capacity >= ROLL && Capacity <= 1000000 && FMath::FloorToDouble(Capacity) == Capacity)
			Data.FilmCapacity = int32(Capacity);
		Data.Discarded = FMath::Clamp(S47J::Int(V, TEXT("discarded")), 0, 1000000);
		for (const TSharedPtr<FJsonValue>& Sv : S47J::Arr(V, TEXT("shots")))
		{
			const TSharedPtr<FJsonObject>* O = nullptr;
			if (!Sv.IsValid() || !Sv->TryGetObject(O) || !O) continue;
			FS47AlbumShot S;
			S.Id = S47J::Str(*O, TEXT("id")); S.Url = S47J::Str(*O, TEXT("url")); S.Clock = S47J::Num(*O, TEXT("clock"));
			S.Place = S47J::Str(*O, TEXT("place")); S.Text = S47J::Str(*O, TEXT("text")); S.bOdd = S47J::Bool(*O, TEXT("odd")); S.bFlash = S47J::Bool(*O, TEXT("flash")); S.bDevChecked = S47J::Bool(*O, TEXT("devChecked"));
			S.bUnavailable = S47J::Bool(*O, TEXT("unavailable"));
			S.Neg = S47J::Str(*O, TEXT("neg")); S.Enlarged = S47J::Str(*O, TEXT("enlarged")).Left(64);
			if (!S.Neg.StartsWith(TEXT("data:image/"))) S.Neg.Empty();
   if(const auto P=S47J::Obj(*O,TEXT("shutterPose")))
   {
    FS47PhotoPose Pose;Pose.Scene=S47J::Str(P,TEXT("scene"));const auto Eye=S47J::Nums(P,TEXT("eye")),Forward=S47J::Nums(P,TEXT("forward"));Pose.Fov=S47J::Num(P,TEXT("fov"));
    if(Eye.Num()==3&&Forward.Num()==3){Pose.Eye=FVector(Eye[0],Eye[1],Eye[2]);Pose.Forward=FVector(Forward[0],Forward[1],Forward[2]);if(Pose.Valid())S.Pose=Pose;}
   }
			if ((*O)->HasField(TEXT("labStage"))) S.LabStage = FMath::Clamp(S47J::Int(*O, TEXT("labStage")), 0, 3);
			// TOWN-LAB-20261118 (optional; absent in an older save: not away). Only exposed film can be away.
			if ((*O)->HasField(TEXT("townLab")) && S.LabStage == 0) { const double T = S47J::Num(*O, TEXT("townLab"), -1); S.TownUntil = FMath::IsFinite(T) && T >= 0 ? T : -1; }
			// TRAIL-CAM-20261114 (optional; absent in an older save: not in the camera). Only exposed film, not away, can be in it.
			S.bInTrail = S.LabStage == 0 && !S.IsAway() && S47J::Bool(*O, TEXT("trailCam"));
			S.bTownDev = S.LabStage == 3 && S47J::Bool(*O, TEXT("townDev")); // LOOP-LEDGER-20261120 (optional)
			S.bExtraFrame = S47J::Bool(*O, TEXT("extraFrame")); // HORROR-IDEAS-20261106-10 (optional)
			S.HiveMark = FMath::Clamp(S47J::Int(*O, TEXT("hm"), 0), 0, 30); // HIVE-MARK3-20261203 (optional)
			S.GazeSeen = S47J::Str(*O, TEXT("gz")).Left(64); // PHOTO-GAZE-20261203 (optional)
			S.bVeiled = S47J::Bool(*O, TEXT("veil")); // N-90 FILM-FOG-20261205 (optional)
			if ((*O)->HasField(TEXT("grade"))) S.Grade = FMath::Clamp(S47J::Int(*O, TEXT("grade"), -1), -1, 3); // PHOTO-GRADE-20261124 (optional)
			if (const S47J::FObj T = S47J::Obj(*O, TEXT("targets")))
			{
				for (const auto& KV : T->Values)
				{
					const FString Key(*KV.Key);
					if (const TOptional<FVector2D> Uv = S47J::Uv(T, *Key)) S.Targets.Add(TPair<FString, FVector2D>(Key, *Uv));
				}
			}
			Data.Shots.Add(S);
		}
		Data.Ghosts = S47J::Int(V, TEXT("ghosts"), 0);
		Data.StoodWeek = FMath::Clamp(S47J::Int(V, TEXT("stoodWeek"), 0), 0, 1000); Data.StoodN = FMath::Clamp(S47J::Int(V, TEXT("stoodN"), 0), 0, 1000); Data.StoodFinale = FMath::Clamp(S47J::Int(V, TEXT("stoodFinale"), 0), 0, 1000000); // STOOD-FINALE-20261205 (optional) // STOOD-THERE-20261205 (optional)
		if (const S47J::FObj Fc = S47J::Obj(V, TEXT("face"))) Data.Face = FS47FaceSave{ S47J::Str(Fc, TEXT("id")), S47J::Bool(Fc, TEXT("up")), S47J::Bool(Fc, TEXT("seen")) };
	}
	ShowFilmOnly(false);
}

S47J::FObj FS47Album::SaveData() const
{
	const S47J::FObj O = S47J::New();
	TArray<TSharedPtr<FJsonValue>> Shots;
	for (const FS47AlbumShot& S : Data.Shots)
	{
		const S47J::FObj J = S47J::New();
		S47J::Set(J, TEXT("id"), S.Id); S47J::Set(J, TEXT("url"), S.Url); S47J::Set(J, TEXT("clock"), S.Clock);
		S47J::Set(J, TEXT("place"), S.Place); S47J::Set(J, TEXT("text"), S.Text);
  if(S.Pose.IsSet()&&S.Pose->Valid())
  {
   const auto& P=S.Pose.GetValue();auto V=S47J::New();S47J::Set(V,TEXT("scene"),P.Scene);S47J::Set(V,TEXT("eye"),TArray<double>{P.Eye.X,P.Eye.Y,P.Eye.Z});S47J::Set(V,TEXT("forward"),TArray<double>{P.Forward.X,P.Forward.Y,P.Forward.Z});S47J::Set(V,TEXT("fov"),P.Fov);S47J::Set(J,TEXT("shutterPose"),V);
  }
		if (S.bOdd) S47J::Set(J, TEXT("odd"), true);
		if (S.bFlash) S47J::Set(J, TEXT("flash"), true); // LOOP-R2A-20261116 (optional)
		if (S.bDevChecked) S47J::Set(J, TEXT("devChecked"), true); // DEVELOP-FINDS-20261117 (optional)
		if (S.bUnavailable) S47J::Set(J, TEXT("unavailable"), true);
		if (!S.Neg.IsEmpty()) S47J::Set(J, TEXT("neg"), S.Neg);
		if (!S.Enlarged.IsEmpty()) S47J::Set(J, TEXT("enlarged"), S.Enlarged);
		if (S.LabStage >= 0) S47J::Set(J, TEXT("labStage"), S.LabStage);
		if (S.IsAway()) S47J::Set(J, TEXT("townLab"), S.TownUntil); // TOWN-LAB-20261118 (optional)
		if (S.bInTrail && S.LabStage == 0) S47J::Set(J, TEXT("trailCam"), true); // TRAIL-CAM-20261114 (optional)
		if (S.bTownDev && S.LabStage == 3) S47J::Set(J, TEXT("townDev"), true); // LOOP-LEDGER-20261120 (optional)
		if (S.bExtraFrame) S47J::Set(J, TEXT("extraFrame"), true); // HORROR-IDEAS-20261106-10 (optional)
		if (S.Grade >= 0) S47J::Set(J, TEXT("grade"), S.Grade); // PHOTO-GRADE-20261124 (optional)
		if (S.HiveMark > 0) S47J::Set(J, TEXT("hm"), S.HiveMark); // HIVE-MARK3-20261203 (optional)
		if (!S.GazeSeen.IsEmpty()) S47J::Set(J, TEXT("gz"), S.GazeSeen); // PHOTO-GAZE-20261203 (optional)
		if (S.bVeiled) S47J::Set(J, TEXT("veil"), true); // N-90 FILM-FOG-20261205 (optional)
		if (S.Targets.Num())
		{
			const S47J::FObj T = S47J::New();
			for (const TPair<FString, FVector2D>& K : S.Targets) S47J::Set(T, *K.Key, TArray<double>{ K.Value.X, K.Value.Y });
			S47J::Set(J, TEXT("targets"), T);
		}
		Shots.Add(MakeShared<FJsonValueObject>(J));
	}
	O->SetArrayField(TEXT("shots"), Shots);
	S47J::Set(O, TEXT("ghosts"), Data.Ghosts);
	if (Data.StoodWeek > 0) { S47J::Set(O, TEXT("stoodWeek"), Data.StoodWeek); S47J::Set(O, TEXT("stoodN"), Data.StoodN); } // STOOD-THERE-20261205 (optional)
	if (Data.StoodFinale > 0) S47J::Set(O, TEXT("stoodFinale"), Data.StoodFinale); // STOOD-FINALE-20261205 (optional)
	if (Data.FilmCapacity != ROLL) S47J::Set(O, TEXT("filmCapacity"), Data.FilmCapacity);
	if (Data.Discarded > 0) S47J::Set(O, TEXT("discarded"), Data.Discarded);
	if (Data.Face)
	{
		const S47J::FObj Fc = S47J::New();
		S47J::Set(Fc, TEXT("id"), Data.Face->Id);
		if (Data.Face->bUp) S47J::Set(Fc, TEXT("up"), true);
		if (Data.Face->bSeen) S47J::Set(Fc, TEXT("seen"), true);
		S47J::Set(O, TEXT("face"), Fc);
	}
	return O;
}

const FS47AlbumShot* FS47Album::PendingLabPhoto() const
{
	return Data.Shots.FindByPredicate([](const FS47AlbumShot& S) { return S.LabStage >= 0 && S.LabStage < 3 && !S.bUnavailable && !S.Url.IsEmpty() && !S.IsAway() && !S.bInTrail; });
}

// ---------- TOWN-LAB-20261118: developing at the Caliche Drug film counter ----------
double FS47Album::TownLabReady(double DropClock)
{
	if (!FMath::IsFinite(DropClock) || DropClock < 0) return -1;
	return (FMath::FloorToDouble(DropClock / 86400.) + 1.) * 86400. + 12. * 3600.;
}
int32 FS47Album::TownLabReadyToSend() const
{
	int32 N = 0;
	for (const FS47AlbumShot& S : Data.Shots) N += S.LabStage == 0 && !S.IsAway() && !S.bInTrail && !S.bUnavailable && !S.Url.IsEmpty() ? 1 : 0;
	return N;
}
int32 FS47Album::SendToTown(double ReadyAt)
{
	if (!FMath::IsFinite(ReadyAt) || ReadyAt < 0) return 0;
	int32 N = 0;
	for (FS47AlbumShot& S : Data.Shots) if (S.LabStage == 0 && !S.IsAway() && !S.bInTrail && !S.bUnavailable && !S.Url.IsEmpty()) { S.TownUntil = ReadyAt; ++N; }
	return N;
}
int32 FS47Album::AwayInTown() const { int32 N = 0; for (const FS47AlbumShot& S : Data.Shots) N += S.IsAway() ? 1 : 0; return N; }
double FS47Album::TownBackAt() const
{
	double At = -1;
	for (const FS47AlbumShot& S : Data.Shots) if (S.IsAway() && (At < 0 || S.TownUntil < At)) At = S.TownUntil;
	return At;
}
TArray<FString> FS47Album::CollectFromTown(double Clock)
{
	TArray<FString> Out;
	for (FS47AlbumShot& S : Data.Shots)
		if (S.IsAway() && Clock >= S.TownUntil) { S.TownUntil = -1; if (S.LabStage == 0) { S.LabStage = 3; S.bTownDev = true; } Out.Add(S.Id); }
	return Out;
}

bool FS47Album::AdvanceLabPhoto(const FString& Id, int32 ExpectedStage)
{
	FS47AlbumShot* S = Data.Shots.FindByPredicate([&](const FS47AlbumShot& P) { return P.Id == Id; });
	if (!S || S->bUnavailable || S->bInTrail || S->Url.IsEmpty() || ExpectedStage < 0 || ExpectedStage >= 3 || S->LabStage != ExpectedStage) return false;
	++S->LabStage;
	return true;
}

// D45-20261110 (D45-17): a fogged print goes back one step; nothing else about the original changes, so it is still paid once.
bool FS47Album::FogLabPhoto(const FString& Id)
{
	FS47AlbumShot* S = Data.Shots.FindByPredicate([&](const FS47AlbumShot& P) { return P.Id == Id; });
	if (!S || S->bUnavailable || S->Url.IsEmpty() || S->LabStage != 1) return false;
	S->LabStage = 0;
	return true;
}

double FS47Album::Dev(const FS47AlbumShot& S, double Clock) const
{
	if (S.LabStage >= 0) return S.IsDeveloped() ? 1.0 : 0.0;
	return FMath::Clamp((Clock - S.Clock) / DEVELOP, 0.0, 1.0);
}

const FS47AlbumShot* FS47Album::FaceShot() const
{
	if (!Data.Face || Data.Face->Id.IsEmpty()) return nullptr;
	return Data.Shots.FindByPredicate([this](const FS47AlbumShot& S) { return S.Id == Data.Face->Id; });
}

const FS47AlbumShot* FS47Album::FaceUp(double Clock)
{
	const FS47AlbumShot* S = FaceShot();
	if (!Data.Face || Data.Face->bUp || !S || Dev(*S, Clock) < 1) return nullptr;
	Data.Face->bUp = true;
	return S;
}

void FS47Album::Looked(const FString& Id)
{
	// HIVE-MARK3-20261203 (s47.hive.MarkRest): a developed print with the fourth point on it, looked at closely: the Hive learns the
	// player looks at their prints
	if (S47HiveMark::RestOn())
		if (const FS47AlbumShot* Hm = Data.Shots.FindByPredicate([&Id](const FS47AlbumShot& X) { return X.Id == Id; }); Hm && Hm->HiveMark > 0 && Dev(*Hm, D.Clock ? D.Clock() : 0) >= 1)
			S47HiveMark::NoteNoticed(S47HiveMark::EChannel::Photo, Hm->HiveMark);
	const FS47AlbumShot* S = FaceShot();
	if (!Data.Face || Data.Face->bSeen || !S || S->Id != Id || Dev(*S, D.Clock ? D.Clock() : 0) < 1) return;
	Data.Face->bSeen = Data.Face->bUp = true;
	if (D.FaceSeen) D.FaceSeen(*S);
}

FS47AlbumView FS47Album::View(double Clock)
{
	// for the notebook: each print, how far it has come up by now; the caption on the print with the
	// face is written once it has come up (PHOTO-OWN-20261120: and so is every print's, while s47.photo.LateTitle is 1)
	FS47AlbumView V;
	const FString Face = Data.Face ? Data.Face->Id : FString();
	V.Roll = Data.FilmCapacity; V.Left = Left();
	for (const FS47AlbumShot& S : Data.Shots)
	{
		if (S.bInTrail) continue; // TRAIL-CAM-20261114: still in the trail camera out at its post
		const double Dv = Dev(S, Clock);
		if (S.LabStage >= 0 && !S.IsDeveloped())
		{
			V.Shots.Add({ S.Id, FString(), TEXT("PHOTO LAB: Develop this exposed photograph at the wet bench."), FString::Printf(TEXT("%s, %s"), *S.Place, *S47Text::ClockText(S.Clock, false)), 0.0, false });
			continue;
		}
		// PHOTO-GRADE-20261124: the grade on the back of a developed print, after its place and time ("Baca lease, 01:12 / CLEAR")
		const FString Back = (S.Grade >= 0 && S47PhotoLoop::Grade() ? TEXT(" / ") + S47PhotoLoop::GradeWord(S.Grade) : FString()) + S47PhotoGaze::BackTail(S.GazeSeen) + VeilTail(S.bVeiled); // PHOTO-GAZE-20261203: " / SEEN"; N-90: " / FOGGED"
		V.Shots.Add({ S.Id, S.Url, Dv < 1 && (S47PhotoOwn::LateTitle() || S.Id == Face || S.Targets.ContainsByPredicate([](const auto& T){return T.Key==TEXT("anomaly:n02trace")||T.Key==TEXT("anomaly:printshadow");})) ? FString() : S47PhotoGaze::PrintCaption(S), FString::Printf(TEXT("%s, %s"), *S.Place, *S47Text::ClockText(S.Clock, false)) + Back, Dv, S.bOdd });
	}
	V.Look = [this](const FString& Id) { Looked(Id); };
	return V;
}

// ---------- what is in the frame ----------
// Every point of every subject in the photograph and near enough is scored by how big it looks and
// how near the middle it is; then, most prominent first, a line of sight is looked for to at most
// three of its points. Two things are named at most; the odd ones are always looked for.
TArray<FS47Album::FSeen> FS47Album::InFrame(const TArray<FS47Subject>& List) const
{
	const US47FieldCamera* F = D.Fcam;
	const FVector C = PhotoCam().Pos;
	TArray<TArray<FSeen>> By;
	for (const FS47Subject& S : List)
	{
		TArray<FSeen> Pts;
		for (const FVector& P : S.At)
		{
			const double Dist = FVector::Dist(P, C);
			// CAMERA-UPGRADES-20261116: through the long lens things are named from farther, and stand bigger on the print
			const double Zoom = F ? F->Zoom : 1.0;
			if (Dist > S.Max.Get(120) * S47CameraKit::Reach(Zoom) || Dist < 0.25) continue;
			if (S.H && *S.H / Dist * 400 / (2 * FMath::Tan((F ? F->LensFov() : US47FieldCamera::PHOTO_FOV) * UE_DOUBLE_PI / 360)) < 4) continue;
			if (!F) continue;
			const FS47Projection Q = F->Project(P);
			if (!Q.bFront || Q.U < 0.01 || Q.U > 0.99 || Q.V < 0.01 || Q.V > 0.99) continue;
			const double Ang = S.Ang ? *S.Ang : FMath::RadiansToDegrees(FMath::Atan(S.R.Get(1) / Dist));
			const double Off = FMath::Min(1.0, FMath::Sqrt(FMath::Square((Q.U - 0.5) * US47FieldCamera::PHOTO_W / US47FieldCamera::PHOTO_H) + FMath::Square(Q.V - 0.5)) / 0.9);
			Pts.Add({ &S, P, S.W.Get(1) * FMath::Min(1.0, Ang / 8) * (1 - 0.5 * Off) });
		}
		if (Pts.Num()) { Pts.StableSort([](const FSeen& A, const FSeen& B) { return A.Score > B.Score; }); By.Add(Pts); }
	}
	By.StableSort([](const TArray<FSeen>& A, const TArray<FSeen>& B) { return A[0].Score > B[0].Score; });
	TArray<FSeen> Out;
	TSet<FString> Groups, Names;
	const FString Place = (D.Place ? D.Place() : FString()).ToLower();
	int32 Rays = 0;
	for (const TArray<FSeen>& Pts : By)
	{
		const FS47Subject& S = *Pts[0].S;
		if (S.Odd.IsEmpty())
		{
			int32 Named = 0;
			for (const FSeen& X : Out) if (X.S->Odd.IsEmpty()) Named++;
			if (Named >= 2 || Rays >= 12 || Pts[0].Score < MIN_SCORE) continue;
			if ((!S.Group.IsEmpty() && Groups.Contains(S.Group)) || Names.Contains(S.Name) || Place.Contains(S.Name.ToLower())) continue;
		}
		for (int32 I = 0; I < FMath::Min(3, Pts.Num()); ++I)
		{
			Rays++;
			if (Blocked(C, Pts[I].P, S.R.Get(1), S.bSky ? 1500 : 1e30)) continue;
			Out.Add(Pts[I]);
			if (!S.Group.IsEmpty()) Groups.Add(S.Group);
			Names.Add(S.Name);
			break;
		}
	}
	return Out;
}

bool FS47Album::Blocked(const FVector& From, const FVector& To, double R, double Cap) const
{
	// Is anything solid and shown between From and To? Stops short of the thing itself. (three's ray
	// over the shown meshes; here the world's traces, a hidden or see-through thing passed through:
	// a hidden mesh, an additive one, a transparent one under half opaque)
	UWorld* World = D.Web ? D.Web->GetWorld() : nullptr;
	if (!World) return false;
	const FVector Dir = (To - From).GetSafeNormal();
	const double Len = FMath::Min(FVector::Dist(From, To), Cap);
	const double Near = 0.2, Far = FMath::Max(0.25, Len - FMath::Max(0.5, R * 1.1));
	FCollisionQueryParams Q(SCENE_QUERY_STAT(S47AlbumSight), true);
	const FVector B = S47Three::ToUE(From + Dir * Far);
	FVector A = S47Three::ToUE(From + Dir * Near);
	for (int32 Tries = 0; Tries < 24; ++Tries)
	{
		FHitResult H;
		if (!World->LineTraceSingleByChannel(H, A, B, ECC_Visibility, Q)) return false;
		UPrimitiveComponent* C = H.GetComponent();
		bool bSolid = C && C->IsVisible();
		if (bSolid)
		{
			if (const UMaterialInterface* M = C->GetMaterial(FMath::Max<int32>(0, H.ElementIndex)))
			{
				const EBlendMode Bm = M->GetBlendMode();
				float Opacity = 1.f;
				M->GetScalarParameterValue(FName(TEXT("Opacity")), Opacity);
				if (Bm == BLEND_Additive || (Bm == BLEND_Translucent && Opacity < 0.5f)) bSolid = false;
			}
		}
		if (bSolid) return true;
		if (C) Q.AddIgnoredComponent(C);
		A = H.ImpactPoint;
	}
	return false;
}

// ---------- on the film only ----------
TOptional<FVector> FS47Album::PlaceGhost(const TFunction<double(double, double)>& Ground)
{
	// a place 14 to 34 m off near the left or right edge of the frame, on the ground, in plain sight of the camera
	const US47FieldCamera* F = D.Fcam;
	if (!F) return {};
	const FS47Cam Cam = PhotoCam();
	const FVector C = Cam.Pos;
	const double TanV = FMath::Tan(FMath::DegreesToRadians(Cam.Fov) / 2);
	for (int32 I = 0; I < 30; ++I)
	{
		const double Side = FMath::FRand() < 0.5 ? -1 : 1;
		// new Vector3(side * rnd(0.6, 0.86), 0, 0.5).unproject(cam).sub(c).setY(0).normalize()
		const FVector Ray = Cam.Forward + Cam.Right * (Side * Rnd(0.6, 0.86) * TanV * Cam.Aspect);
		const FVector Dir = FVector(Ray.X, 0, Ray.Z).GetSafeNormal();
		FVector P = C + Dir * Rnd(14, 34);
		P.Y = Ground(P.X, P.Z);
		if (!FMath::IsFinite(P.Y) || FMath::Abs(P.Y - (C.Y - 1.6)) > 5) continue;
		const FS47Projection Feet = F->Project(P), Head = F->Project(FVector(P.X, P.Y + 1.25, P.Z));
		if (!Feet.bFront || Feet.V > 0.97 || Head.V < 0.03 || Feet.U < 0.03 || Feet.U > 0.97) continue;
		if (Blocked(C, FVector(P.X, P.Y + 0.7, P.Z), 0.4)) continue;
		Ghost.SetPosition(P);
		Ghost.SetRotY(FMath::Atan2(C.X - P.X, C.Z - P.Z));   // facing the camera
		return P;
	}
	return {};
}

TOptional<FVector> FS47Album::PlaceGhostAt(const FVector& At, const TFunction<double(double, double)>& Ground)
{
	// STOOD-THERE-20261205: the same checks as PlaceGhost, on a place given (where the lens once stood): on the ground there, feet and head in
	// the frame, in the clear
	const US47FieldCamera* F = D.Fcam;
	if (!F || !Ground) return {};
	const FS47Cam Cam = PhotoCam();
	const FVector C = Cam.Pos;
	FVector P(At.X, 0, At.Z);
	P.Y = Ground(P.X, P.Z);
	if (!FMath::IsFinite(P.Y) || FMath::Abs(P.Y - (C.Y - 1.6)) > 5) return {};
	const FS47Projection Feet = F->Project(P), Head = F->Project(FVector(P.X, P.Y + 1.25, P.Z));
	if (!Feet.bFront || Feet.V > 0.97 || Head.V < 0.03 || Feet.U < 0.03 || Feet.U > 0.97) return {};
	if (Blocked(C, FVector(P.X, P.Y + 0.7, P.Z), 0.4)) return {};
	Ghost.SetPosition(P);
	Ghost.SetRotY(FMath::Atan2(C.X - P.X, C.Z - P.Z));   // facing the camera
	return P;
}

bool FS47Album::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s album: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	double Clock = 3 * 3600;
	FS47AlbumDeps Deps;
	Deps.Clock = [&Clock] { return Clock; };
	Deps.Place = [] { return FString(TEXT("Service yard")); };
	FS47Album A(Deps);
	Check(A.Left() == 36 && RollText(36) == TEXT("36 of 36 free frames left"), TEXT("36 free frames"));
	Check(FlashGoesOff(true, true) && !FlashGoesOff(true, false) && !FlashGoesOff(false, true), TEXT("LOOP-R3C: the flash goes off with a rendered frame only (none for a frame that failed)"));
	// a save with two prints and the face, and back
	const S47J::FObj V = S47J::Read(TEXT("{\"shots\":[{\"id\":\"free1@10800\",\"url\":\"data:image/jpeg;base64,AA==\",\"clock\":10800,\"place\":\"Service yard\",\"text\":\"The antennas.\"},")
		TEXT("{\"id\":\"free2@10850\",\"url\":\"u\",\"clock\":10850,\"place\":\"Highway south\",\"text\":\"Nobody was there when I took it.\",\"odd\":true,\"targets\":{\"starhole\":[0.5,0.25]}}],\"ghosts\":1,\"face\":{\"id\":\"free2@10850\"}}"));
	A.Restore(V);
	Check(A.Shots().Num() == 2 && A.Data.Ghosts == 1 && A.Left() == 34 && A.Shots()[1].bOdd && A.Shots()[1].Targets.Num() == 1 && A.FaceShot() && A.FaceShot()->Id == TEXT("free2@10850"), TEXT("a save put back"));
	Check(S47J::Write(A.SaveData()) == S47J::Write(V), TEXT("and written as it came"));
	{ // STOOD-THERE-20261205 (s47.photo.StoodThere): the figure where the lens once stood
		auto Shot = [](double Clk, double X, double Z) { FS47AlbumShot S; S.Id = FString::Printf(TEXT("t@%d"), int32(Clk)); S.Clock = Clk; FS47PhotoPose P; P.Scene = TEXT("saro"); P.Eye = FVector(X, 1.6, Z); P.Forward = FVector(0, 0, 1); P.Fov = 40; S.Pose = P; return S; };
		const double N9 = 8 * 3600. + 8 * 86400. + 23 * 3600.; // night 9, 23:00
		const TArray<FS47AlbumShot> Old = { Shot(N9, 0, 15) };
		const FVector Now(0, 1.6, 0), Fwd(0, 0, 1);
		const int32 Night10 = 10; // week 2
		const auto Hit = FS47Album::StoodPick(Old, TEXT("saro"), Now, Fwd, 30.0, Night10, 23.0, 0, 0);
		Check(Hit && Hit->Night == 9 && FMath::IsNearlyEqual(Hit->Dist, 15.0, 0.01) && FMath::IsNearlyEqual(Hit->Eye.Z, 15.0), TEXT("stood there: an earlier night's frame 15 m ahead is the place; 50 m too, off to the side inside the frame"));
		Check(!FS47Album::StoodPick(Old, TEXT("saro"), Now, Fwd, 30.0, 9, 23.0, 0, 0) && !FS47Album::StoodPick({ Shot(N9 + 86400., 0, 15) }, TEXT("saro"), Now, Fwd, 30.0, 10, 23.0, 0, 0), TEXT("stood there: the same night gives nothing"));
		Check(!FS47Album::StoodPick({ Shot(N9, 0, 5) }, TEXT("saro"), Now, Fwd, 30.0, Night10, 23.0, 0, 0) && !FS47Album::StoodPick({ Shot(N9, 0, 61) }, TEXT("saro"), Now, Fwd, 30.0, Night10, 23.0, 0, 0) && FS47Album::StoodPick({ Shot(N9, 0, 60) }, TEXT("saro"), Now, Fwd, 30.0, Night10, 23.0, 0, 0), TEXT("stood there: under 6 m and over 60 m give nothing"));
		Check(!FS47Album::StoodPick({ Shot(N9, 0, -15) }, TEXT("saro"), Now, Fwd, 30.0, Night10, 23.0, 0, 0) && !FS47Album::StoodPick(Old, TEXT("diner"), Now, Fwd, 30.0, Night10, 23.0, 0, 0), TEXT("stood there: behind the lens, and another scene, give nothing"));
		// off the axis: 50 m at 25 degrees is inside a 30 degree half-angle, at 45 degrees it is not
		Check(FS47Album::StoodPick({ Shot(N9, 50 * FMath::Sin(FMath::DegreesToRadians(25.)), 50 * FMath::Cos(FMath::DegreesToRadians(25.))) }, TEXT("saro"), Now, Fwd, 30.0, Night10, 23.0, 0, 0)
			&& !FS47Album::StoodPick({ Shot(N9, 50 * FMath::Sin(FMath::DegreesToRadians(45.)), 50 * FMath::Cos(FMath::DegreesToRadians(45.))) }, TEXT("saro"), Now, Fwd, 30.0, Night10, 23.0, 0, 0), TEXT("stood there: inside the frustum up to 60 m is a place, outside it is not"));
		{ const TArray<FS47AlbumShot> Two = { Shot(N9 - 86400., 0, 20), Shot(N9, 0, 30) }; const auto Late = FS47Album::StoodPick(Two, TEXT("saro"), Now, Fwd, 30.0, Night10, 23.0, 0, 0); Check(Late && Late->Night == 9, TEXT("stood there: the most recent night is preferred")); }
		const double NightSixAt = 8 * 3600. + 5 * 86400. + 23 * 3600.; // night 6
		Check(!FS47Album::StoodPick({ Shot(NightSixAt, 0, 15) }, TEXT("saro"), Now, Fwd, 30.0, 7, 23.0, 0, 0) && !FS47Album::StoodPick({ Shot(N9, 0, 15) }, TEXT("saro"), Now, Fwd, 30.0, 7, 23.0, 0, 0), TEXT("stood there: nothing before night 8"));
		Check(!FS47Album::StoodPick(Old, TEXT("saro"), Now, Fwd, 30.0, Night10, 21.0, 0, 0) && !FS47Album::StoodPick(Old, TEXT("saro"), Now, Fwd, 30.0, Night10, 12.0, 0, 0) && FS47Album::StoodPick(Old, TEXT("saro"), Now, Fwd, 30.0, Night10, 1.5, 0, 0), TEXT("stood there: not before 22:00, not by day"));
		Check(!FS47Album::StoodPick(Old, TEXT("saro"), Now, Fwd, 30.0, Night10, 23.0, 2, 1) && FS47Album::StoodPick(Old, TEXT("saro"), Now, Fwd, 30.0, Night10, 23.0, 1, 1), TEXT("stood there: a week already used gives nothing, another week does"));
		Check(FS47Album::StoodPick(Old, TEXT("saro"), Now, Fwd, 30.0, 24, 23.0, 4, 1) && !FS47Album::StoodPick(Old, TEXT("saro"), Now, Fwd, 30.0, 24, 23.0, 4, 2) && !FS47Album::StoodPick(Old, TEXT("saro"), Now, Fwd, 30.0, 17, 23.0, 3, 1), TEXT("stood there: week 4 allows two, week 3 one"));
		// STOOD-FINALE-20261205 (N-80): the leaving's print
		Check(FS47Album::StoodPick(Old, TEXT("saro"), Now, Fwd, 30.0, 29, 23.0, 5, 9, true) && !FS47Album::StoodPick(Old, TEXT("saro"), Now, Fwd, 30.0, 29, 23.0, 5, 9, false), TEXT("stood finale: a week already used gives a place with bFinale, none without"));
		Check(FS47Album::StoodPick({ Shot(N9, 0, 60) }, TEXT("saro"), Now, Fwd, 30.0, 30, 23.0, 5, 9, true) && !FS47Album::StoodPick({ Shot(N9, 0, 61) }, TEXT("saro"), Now, Fwd, 30.0, 30, 23.0, 5, 9, true) && FS47Album::StoodPick({ Shot(N9, 0, 50) }, TEXT("saro"), Now, Fwd, 30.0, 30, 23.0, 5, 9, true), TEXT("stood finale: 50 m and 60 m are places, 61 m is not"));
		Check(!FS47Album::StoodPick(Old, TEXT("saro"), Now, Fwd, 30.0, 30, 21.0, 5, 9, true), TEXT("stood finale: still not before 22:00"));
		Check(FS47Album::StoodFinaleNow(23.0, true) && FS47Album::StoodFinaleNow(1.6, true) && !FS47Album::StoodFinaleNow(23.0, false) && !FS47Album::StoodFinaleNow(20.0, true), TEXT("stood finale: from 22:00, with the leaving under way, whatever the night"));
		{ // nearest, and the fallback place
			const TArray<FS47AlbumShot> Mix = { Shot(N9, 0, 40), Shot(N9 - 86400., 0, 12), Shot(N9 + 86400., 0, 25) };
			const auto Near = FS47Album::StoodPick(Mix, TEXT("saro"), Now, Fwd, 30.0, 30, 23.0, 5, 9, true);
			Check(Near && FMath::IsNearlyEqual(Near->Dist, 12.0, 0.01), TEXT("stood finale: the nearest place, not the latest night"));
			// off to the side, outside the half-angle, but the most-used 10 m cell
			const TArray<FS47AlbumShot> Side = { Shot(N9, 40, 5), Shot(N9 - 86400., 31, 8), Shot(N9 - 2 * 86400., 33, 7), Shot(N9, 0, 30) };
			const auto Com = FS47Album::StoodCommon(Side, TEXT("saro"), Now, 30);
			Check(Com && Com->Eye.X > 30. && Com->Eye.X < 40. && Com->Eye.Z < 10. && Com->Night == 8, TEXT("stood finale: fallback is the most-used 10 m cell, its latest eye"));
			Check(!FS47Album::StoodCommon({ Shot(N9, 0, 4) }, TEXT("saro"), Now, 30) && !FS47Album::StoodCommon({ Shot(N9, 0, 70) }, TEXT("saro"), Now, 30) && !FS47Album::StoodCommon(Side, TEXT("diner"), Now, 30), TEXT("stood finale: the fallback keeps 6 to 60 m and the scene"));
		}
		Check(FS47Album::StoodFinaleSpent(true, false, true) && !FS47Album::StoodFinaleSpent(true, false, false) && !FS47Album::StoodFinaleSpent(true, true, true) && !FS47Album::StoodFinaleSpent(false, false, true), TEXT("stood finale: spent only when the stood figure itself is in the frame (not a glimpse, not the F10 print)"));
		// N-90 FILM-FOG-20261205 (s47.body.FilmFog): the veil, in its named parts
		{
			using namespace S47PhotoLoop;
			const float Over = FS47Album::FogAt + .01f, Under = FS47Album::FogAt - .01f;
			Check(FS47Album::VeilGrade(GradeClear, Over, false, true) == GradeFair && FS47Album::VeilGrade(GradeClose, Over, false, true) == GradeClear && FS47Album::VeilGrade(GradeFair, Over, false, true) == GradeFaint, TEXT("film fog: over the dose the grade is one step lower"));
			Check(FS47Album::VeilGrade(GradeFaint, Over, false, true) == GradeFaint && FS47Album::VeilGrade(GradeNone, Over, false, true) == GradeNone, TEXT("film fog: never below Faint, an ungraded frame stays ungraded"));
			Check(FS47Album::VeilGrade(GradeClear, Over, true, true) == GradeClear, TEXT("film fog: a frame already veiled is not lowered twice"));
			Check(FS47Album::VeilGrade(GradeClear, Under, false, true) == GradeClear && FS47Album::VeilGrade(GradeClear, 0.f, false, true) == GradeClear && !FS47Album::VeilsAt(NAN, true), TEXT("film fog: under the dose, nothing"));
			Check(FS47Album::VeilGrade(GradeClear, Over, false, false) == GradeClear && !FS47Album::VeilsAt(Over, false), TEXT("film fog: s47.body.FilmFog 0 gives the same grade"));
			// the dose itself: over the threshold the first night after a taking, under it once the body has gone quiet (N-64's own curve)
			Check(S47Geiger::BodyReadAt(3600. * 5, true, true) >= FS47Album::FogAt && S47Geiger::BodyReadAt(3600. * 36, true, true) >= FS47Album::FogAt && S47Geiger::BodyReadAt(3600. * 60, true, true) < FS47Album::FogAt && S47Geiger::BodyReadAt(0., true, false) >= 0.f, TEXT("film fog: the body reads over the dose for about 39 hours after a taking, then not"));
			Check(FS47Album::VeilTail(true).IsEmpty() == !FS47Album::FogOn() && FS47Album::VeilTail(false).IsEmpty() && FS47Album::VeilLine(false).IsEmpty() && (!FS47Album::FogOn() || (FS47Album::VeilLine(true).Contains(TEXT("whole frame")) && FS47Album::VeilTail(true).EndsWith(TEXT("FOGGED")))), TEXT("film fog: the veiled print says so on its back and the wall"));
			// kept with the save, and written as it came
			FS47AlbumShot Vs; Vs.Id = TEXT("v1"); Vs.Url = TEXT("u"); Vs.bVeiled = true; Vs.Grade = GradeFair;
			FS47Album VA(Deps); VA.Data.Shots.Add(Vs);
			FS47Album VB(Deps); VB.Restore(S47J::Read(S47J::Write(VA.SaveData())));
			Check(VB.Shots().Num() == 1 && VB.Shots()[0].bVeiled && VB.Shots()[0].Grade == GradeFair && !A.Shots()[0].bVeiled, TEXT("film fog: the veil is saved and put back; an older save has none"));
			// the shutter's own run: the dose over, a rendered frame veiled (the grade of a frame needs a Director; the veil itself does not)
			Check(GradeFactor(GradeFair) < GradeFactor(GradeClear) && GradedPay(100, GradeFair) < GradedPay(100, GradeClear), TEXT("film fog: a step lower pays less (the grade's own factor)"));
		}
		FS47Album Fin(Deps); Fin.Restore(V); Fin.Data.StoodFinale = 30;
		FS47Album FinBack(Deps); FinBack.Restore(S47J::Read(S47J::Write(Fin.SaveData())));
		Check(FinBack.Data.StoodFinale == 30 && !A.SaveData()->HasField(TEXT("stoodFinale")), TEXT("stood finale: the night it was kept survives a Continue; an old save has none"));
		IConsoleVariable* CvF = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.photo.StoodFinale"));
		const int32 CvFWas = CvF ? CvF->GetInt() : 1;
		if (CvF) CvF->Set(0, ECVF_SetByCode);
		if (CvF && CvF->GetInt() == 0) { Check(!FS47Album::StoodFinaleOn(), TEXT("stood finale: s47.photo.StoodFinale 0 is as N-66")); CvF->Set(CvFWas, ECVF_SetByCode); }
		else Lines.Add(TEXT("ok album: stood finale: the cvar could not be set here, the 0 check is skipped"));
		FS47Album Stood(Deps); Stood.Restore(V); Stood.Data.StoodWeek = 3; Stood.Data.StoodN = 1;
		FS47Album StoodBack(Deps); StoodBack.Restore(S47J::Read(S47J::Write(Stood.SaveData())));
		Check(StoodBack.Data.StoodWeek == 3 && StoodBack.Data.StoodN == 1 && !A.SaveData()->HasField(TEXT("stoodWeek")), TEXT("stood there: the week it was used survives a Continue; an old save has none"));
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.photo.StoodThere"));
		const int32 CvWas = Cv ? Cv->GetInt() : 1;
		if (Cv) Cv->Set(0, ECVF_SetByCode);
		if (Cv && Cv->GetInt() == 0)
		{
			Check(!FS47Album::StoodOn(), TEXT("stood there: s47.photo.StoodThere 0 never picks (the dice are as before)"));
			Cv->Set(CvWas, ECVF_SetByCode);
		}
		else { Lines.Add(TEXT("ok album: stood there: the cvar could not be set here (set by a higher priority), the 0 check is skipped")); UE_LOG(LogTemp, Display, TEXT("S47: album self-test: s47.photo.StoodThere did not change on Set, skipped")); }
	}
	// the print with the face: no caption until it has come up, said once, looked at once
	Clock = 10850 + 45;
	FS47AlbumView View = A.View(Clock);
	Check(View.Shots[1].Text.IsEmpty() && FMath::IsNearlyEqual(View.Shots[1].Dev, 0.5) && View.Shots[0].Dev == 1 && View.Shots[0].Meta == TEXT("Service yard, 03:00") && !A.FaceUp(Clock), TEXT("the face's print coming up: no caption yet"));
	int32 Seen = 0;
	A.D.FaceSeen = [&Seen](const FS47AlbumShot&) { Seen++; };
	A.Looked(TEXT("free2@10850"));
	Clock = 10850 + 90;
	Check(Seen == 0 && A.FaceUp(Clock) && !A.FaceUp(Clock) && A.View(Clock).Shots[1].Text == FACE_LINE, TEXT("come up: said once, then the caption"));
	A.Looked(TEXT("free1@10800")); A.Looked(TEXT("free2@10850")); A.Looked(TEXT("free2@10850"));
	Check(Seen == 1 && A.Data.Face->bSeen && A.SaveData()->GetObjectField(TEXT("face"))->HasField(TEXT("seen")), TEXT("looked at closely once"));
	// En erstatning beholder den faktiske bildeteksten/klokka, men får aldri bli
	// originalfilm igjen bare fordi saken passerer en kapittel-/minnerundtur.
	auto Lost = S47J::Clone(V);
	const auto LostShot = S47J::Arr(Lost,TEXT("shots"))[0]->AsObject();
	S47J::Set(LostShot,TEXT("unavailable"),true);
	FS47Album Missing(Deps); Missing.Restore(Lost);
	Check(Missing.Shots()[0].bUnavailable && !Missing.Shots()[1].bUnavailable, TEXT("missing marker restored independently of picture bytes; legacy defaults available"));
	FS47Album Reloaded(Deps); Reloaded.Restore(S47J::Read(S47J::Write(Missing.SaveData())));
	Check(Reloaded.Shots()[0].bUnavailable && Reloaded.Shots()[0].Id==A.Shots()[0].Id && Reloaded.Shots()[0].Url==A.Shots()[0].Url && Reloaded.Shots()[0].Clock==A.Shots()[0].Clock && Reloaded.Shots()[1].Targets.Num()==1,
		TEXT("missing marker and original content metadata survive album JSON roundtrip"));
	// FS47SaveStore fjerner markøren bare når den opprinnelige filen kan leses.
	auto Recovered=Reloaded.SaveData(); S47J::Arr(Recovered,TEXT("shots"))[0]->AsObject()->RemoveField(TEXT("unavailable"));
	Reloaded.Restore(Recovered);
	Check(!Reloaded.Shots()[0].bUnavailable, TEXT("successfully recovered original clears missing marker on restore"));
	{ // HORROR-IDEAS-20261106-10: the frame nobody exposed stays unpaid after a Continue; an older save has none
		FS47Album Extra(Deps); Extra.Restore(V); const bool bNoneOld = !Extra.Shots()[0].bExtraFrame;
		Extra.Data.Shots[0].bExtraFrame = true;
		FS47Album ExtraBack(Deps); ExtraBack.Restore(S47J::Read(S47J::Write(Extra.SaveData())));
		Check(bNoneOld && ExtraBack.Shots()[0].bExtraFrame && !ExtraBack.Shots()[1].bExtraFrame, TEXT("a frame nobody exposed is still marked unpaid after a reload; an older save's frames are not"));
	}
	FS47Album Extended(Deps); Extended.Restore(V);
	Check(Extended.FilmCapacity() == ROLL && !Extended.SaveData()->HasField(TEXT("filmCapacity")), TEXT("old Story save keeps its 36-frame roll and unchanged wire shape"));
	const FString FirstId = Extended.Shots()[0].Id, FirstUrl = Extended.Shots()[0].Url;
	Check(Extended.AddFilm(ROLL) && Extended.Left() == 70 && Extended.Shots().Num() == 2 && Extended.Shots()[0].Id == FirstId && Extended.Shots()[0].Url == FirstUrl,
		TEXT("loading a Freeform film pack adds exposures without erasing existing photos"));
	FS47Album ExtendedRestore(Deps); ExtendedRestore.Restore(S47J::Read(S47J::Write(Extended.SaveData())));
	Check(ExtendedRestore.FilmCapacity() == 72 && ExtendedRestore.Left() == 70 && ExtendedRestore.Shots()[1].Targets.Num() == 1,
		TEXT("extra film capacity and original photo targets survive serialized reload"));
	Check(!ExtendedRestore.AddFilm(0) && !ExtendedRestore.AddFilm(-36) && !ExtendedRestore.AddFilm(MAX_int32) && ExtendedRestore.Left() == 70,
		TEXT("invalid film additions cannot remove frames or overflow capacity"));
	FS47Album Lab(Deps); Lab.Restore(V);
	Lab.Data.Shots[0].LabStage = 0;
	const FString OriginalId = Lab.Shots()[0].Id, OriginalUrl = Lab.Shots()[0].Url;
	const double OriginalClock = Lab.Shots()[0].Clock;
	Check(!Lab.Shots()[0].IsDeveloped() && Lab.View(OriginalClock + 86400).Shots[0].Dev == 0 && Lab.View(OriginalClock + 86400).Shots[0].Url.IsEmpty(), TEXT("Freeform exposed film does not develop with elapsed time or reveal an album image"));
	Check(Lab.PendingLabPhoto() && Lab.AdvanceLabPhoto(OriginalId, 0) && !Lab.AdvanceLabPhoto(OriginalId, 0) && !Lab.AdvanceLabPhoto(TEXT("missing"), 1), TEXT("physical tank action advances once; stale and unknown photo actions are rejected"));
	FS47Album LabRestored(Deps); LabRestored.Restore(S47J::Read(S47J::Write(Lab.SaveData())));
	Check(LabRestored.Shots()[0].LabStage == 1 && !LabRestored.Shots()[0].IsDeveloped(), TEXT("tank-processed photograph stays unpaid and unfinished after Continue"));
	{
		// D45-20261110 (D45-17): light on a print in the developer sends it back to exposed film, the original untouched; only from stage 1.
		FS47Album Fog(Deps); Fog.Restore(S47J::Read(S47J::Write(LabRestored.SaveData())));
		const int32 FogTargets = Fog.Shots()[0].Targets.Num(); const FString FogNeg = Fog.Shots()[0].Neg;
		const bool bFogged = Fog.FogLabPhoto(OriginalId) && Fog.Shots()[0].LabStage == 0 && !Fog.FogLabPhoto(OriginalId);
		Check(bFogged && Fog.Shots()[0].Id == OriginalId && Fog.Shots()[0].Url == OriginalUrl && Fog.Shots()[0].Clock == OriginalClock && Fog.Shots()[0].Targets.Num() == FogTargets && Fog.Shots()[0].Neg == FogNeg,
			TEXT("a fogged print returns to exposed film with its id, image, time, targets and negative kept"));
		Check(!Fog.FogLabPhoto(TEXT("missing")) && Fog.AdvanceLabPhoto(OriginalId, 0) && Fog.AdvanceLabPhoto(OriginalId, 1) && !Fog.FogLabPhoto(OriginalId) && Fog.AdvanceLabPhoto(OriginalId, 2) && !Fog.FogLabPhoto(OriginalId) && Fog.Shots()[0].IsDeveloped()
			&& !Fog.FogLabPhoto(Fog.Shots()[1].Id), TEXT("a new print from the negative is made as before; fixed, collected and instant prints cannot fog"));
	}
	Check(LabRestored.AdvanceLabPhoto(OriginalId, 1) && LabRestored.Shots()[0].LabStage == 2 && !LabRestored.Shots()[0].IsDeveloped(), TEXT("fixer action still requires collection of the original"));
	Check(LabRestored.AdvanceLabPhoto(OriginalId, 2) && LabRestored.Shots()[0].IsDeveloped() && !LabRestored.AdvanceLabPhoto(OriginalId, 2) && !LabRestored.PendingLabPhoto(), TEXT("collected original qualifies once; development cannot be repeated"));
	{
		// TOWN-LAB-20261118: film left at the Caliche counter. $3 a roll; back at noon the next day; while away it is not waiting at
		// the wet bench; collected there it is developed like a print collected at the bench; a Continue keeps it away; an older save has none.
		FS47Album Town(Deps); Town.Restore(V);
		Town.Data.Shots[0].LabStage = 0;
		const double Drop = 2 * 86400. + 15 * 3600. + 20 * 60.; // day 3, 15:20
		const double Back = TownLabReady(Drop);
		const bool bRule = FMath::IsNearlyEqual(Back, 3 * 86400. + 12 * 3600.) && TownLabReady(2 * 86400. + 23.9 * 3600.) == Back && TownLabPrice(0) == 0 && TownLabPrice(1) == 3 && TownLabPrice(36) == 3 && TownLabPrice(37) == 6;
		const bool bSent = Town.TownLabReadyToSend() == 1 && Town.SendToTown(Back) == 1 && Town.AwayInTown() == 1 && !Town.PendingLabPhoto() && Town.TownLabReadyToSend() == 0 && Town.SendToTown(Back) == 0
			&& FMath::IsNearlyEqual(Town.TownBackAt(), Back) && !Town.Shots()[0].IsDeveloped();
		FS47Album TownBack(Deps); TownBack.Restore(S47J::Read(S47J::Write(Town.SaveData())));
		const bool bKept = TownBack.AwayInTown() == 1 && FMath::IsNearlyEqual(TownBack.TownBackAt(), Back) && !TownBack.PendingLabPhoto();
		const bool bEarly = TownBack.CollectFromTown(Back - 60).IsEmpty() && TownBack.AwayInTown() == 1;
		const TArray<FString> Got = TownBack.CollectFromTown(Back);
		const bool bGot = Got.Num() == 1 && Got[0] == Town.Shots()[0].Id && TownBack.Shots()[0].IsDeveloped() && TownBack.Shots()[0].LabStage == 3 && TownBack.AwayInTown() == 0 && TownBack.TownBackAt() < 0
			&& TownBack.Shots()[0].Url == Town.Shots()[0].Url && TownBack.CollectFromTown(Back + 86400).IsEmpty() && !S47J::Arr(TownBack.SaveData(), TEXT("shots"))[0]->AsObject()->HasField(TEXT("townLab"));
		Check(bRule && bSent && bKept && bEarly && bGot, TEXT("TOWN-LAB: film left at the Caliche counter costs $3 a roll, is not at the wet bench while away, survives a Continue, and is collected developed from noon the next day"));
	}
	FS47Album Finished(Deps); Finished.Restore(S47J::Read(S47J::Write(LabRestored.SaveData())));
	Check(Finished.Shots()[0].LabStage == 3 && Finished.Shots()[0].Id == OriginalId && Finished.Shots()[0].Url == OriginalUrl && Finished.Shots()[0].Clock == OriginalClock && Finished.Shots()[1].Targets.Num() == 1, TEXT("developed original identity, image, timestamp and other photo targets survive Continue"));
	Check(Finished.Shots()[1].LabStage == -1 && !S47J::Arr(Finished.SaveData(), TEXT("shots"))[1]->AsObject()->HasField(TEXT("labStage")), TEXT("legacy and Story instant photographs retain their previous serialized shape"));
 const int32 LeftBeforeDiscard=Finished.Left();const FString ThrownId=Finished.Shots()[0].Id;
 Check(Finished.FaceShot()&&!Finished.Discard(Finished.FaceShot()->Id)&&Finished.Left()==LeftBeforeDiscard,TEXT("the print the case is waiting for cannot be thrown away"));
 Check(Finished.Discard(ThrownId)&&Finished.Left()==LeftBeforeDiscard&&!Finished.Discard(ThrownId),TEXT("a thrown-away print leaves the album and its frame stays used"));
 FS47Album ThrownBack(Deps);ThrownBack.Restore(S47J::Read(S47J::Write(Finished.SaveData())));
 Check(ThrownBack.Left()==LeftBeforeDiscard&&!ThrownBack.Shots().ContainsByPredicate([&](const FS47AlbumShot& S){return S.Id==ThrownId;}),TEXT("a thrown-away print stays gone after reload"));
 Check(!Extended.Shots()[0].Pose.IsSet(),TEXT("legacy image has no invented capture pose"));
 FS47PhotoPose Pose;Pose.Scene=TEXT("saro");Pose.Eye=FVector(1,1.62,-40);Pose.Forward=FVector(0,0,-1);Pose.Fov=44.6;
 Lab.Data.Shots[0].Pose=Pose;FS47Album PoseCopy(Deps);PoseCopy.Restore(S47J::Read(S47J::Write(Lab.SaveData())));
 Check(PoseCopy.Shots()[0].Pose.IsSet()&&PoseCopy.Shots()[0].Pose->Matches(Pose),TEXT("actual shutter pose round-trips with original"));
 FS47PhotoPose Wrong=Pose;Wrong.Eye.X+=2;Check(!Pose.Matches(Wrong),TEXT("control from another position is rejected"));
 Wrong=Pose;Wrong.Forward=FVector(1,0,0);Check(!Pose.Matches(Wrong),TEXT("control facing another direction is rejected"));
 Wrong=Pose;Wrong.Scene=TEXT("road");Check(!Pose.Matches(Wrong),TEXT("matching coordinates in another scene are not a same-place control"));
 Wrong=Pose;Wrong.Forward=FVector::ZeroVector;Check(!Wrong.Valid(),TEXT("malformed capture direction is not accepted"));
	// D48-20261110 (D46-27): the data back. A camera without a world exposes a dark frame; with Deps.Date the date is burned into its
	// lower right (orange through the JPEG), without it nothing is.
	{
		FS47AlbumDeps Stamped = Deps;
		Stamped.Fcam = NewObject<US47FieldCamera>();
		Stamped.Date = [](double AtClock) { return FDateTime(1986, 4, 28) + FTimespan::FromDays(FMath::FloorToDouble(AtClock / 86400.0)); };
		const auto Orange = [](const FString& Url, int32& Corner, int32& Elsewhere)
		{
			Corner = Elsewhere = 0;
			TArray<FColor> Px; int32 W = 0, H = 0;
			if (!S47Image::DecodePixels(Url, Px, W, H)) return false;
			for (int32 Y = 0; Y < H; ++Y) for (int32 X = 0; X < W; ++X)
			{
				const FColor& C = Px[Y * W + X];
				// (the film look's vignette and lift leave the corner's hot orange near 100/50/20, the dark frame near 10/9/12 plus grain)
				if (C.R > 70 && C.R > C.G + 20 && C.G >= C.B) (X >= W * .6 && Y >= H * .8 ? Corner : Elsewhere)++;
			}
			return W > 0 && H > 0;
		};
		Clock = 86400 + 3 * 3600 + 40 * 60; // D2 03:40: the 29th
		FS47Album WithBack(Stamped);
		const FS47AlbumShot Shot = WithBack.Expose();
		int32 Corner = 0, Elsewhere = 0;
		const bool bRead = Orange(Shot.Url, Corner, Elsewhere);
		Lines.Add(FString::Printf(TEXT("album: data back on an unlit frame: %d orange pixels in the corner, %d elsewhere"), Corner, Elsewhere));
		Check(bRead && Corner > 30 && Elsewhere < Corner / 10, TEXT("the data back's date is burned into the lower right of the print and nowhere else"));
		Check(US47FieldCamera::DataBackText(Stamped.Date(Clock)) == TEXT("4 29 '86"), TEXT("at 03:40 on the second night the back reads the 29th"));
		FS47AlbumDeps Plain = Deps; Plain.Fcam = Stamped.Fcam;
		FS47Album WithoutBack(Plain);
		const FS47AlbumShot Bare = WithoutBack.Expose();
		Check(Orange(Bare.Url, Corner, Elsewhere) && Corner == 0, TEXT("a camera without a data back burns nothing"));
	}

	return bOk;
}
