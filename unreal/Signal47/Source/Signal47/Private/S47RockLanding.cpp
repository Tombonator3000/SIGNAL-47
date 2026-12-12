// ROCK-LANDING-20261205 (RANKING-5 N-45): night 9, the craft down at the flat-top rock with three in its light (S47RockLanding.h).
#include "S47RockLanding.h"
#include "S47CraftBody.h"
#include "S47Drive.h"
#include "S47Figures.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Gaze.h"
#include "S47Happenings.h"
#include "S47HighwayUfo.h"
#include "S47Image.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "S47NightTally.h"
#include "S47LoudSlots.h"
#include "S47Omen.h"
#include "S47OutsideLight.h"
#include "S47OpenLand.h"
#include "S47PhotoGaze.h"
#include "S47Places.h"
#include "S47ScriptPlayer.h"
#include "S47Seen.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47UfoClose.h"
#include "S47UfoPresentation.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCase.h"
#include "S47World.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"

namespace S47RockLandingLocal
{
	TAutoConsoleVariable<int32> CvRock(TEXT("s47.ufo.RockLanding"), 1, TEXT("ROCK-LANDING-20261205 (RANKING-5 N-45, NETTENE night 9): 1 night 9 (10 or 11 if it could not be set), 22:00 to 05:00, the craft stands down past the flat-top rock west of town, a hard white light under it, three dark figures in that light with long shadows toward the player; set when the player is 200 to 1500 m off, it waits for him. Looked at 3 s (or 20 s unwatched within 320 m): the light goes out and the three with it, then it lifts straight up. Nearer than 50 m: all gone at once. Leaves the landing's burned ring and its prints; seen, a field record. Once a game. 0: exactly as before."));

	using namespace S47RockLanding;
	const TCHAR* const PlaceId = TEXT("saucer_rock");
	const TCHAR* const Title = TEXT("the flat-top rock west of town");
	const TCHAR* const GazeId = TEXT("road:saucer_wash");
	const FVector2D RockRoad(-760, 2240);
	// The painted outline's card (S47Figures: 1.36 m high, the figure in it 1.2 m, its feet 7.4 per cent up, .68 wide)
	constexpr double CardH = 1.36, CardW = .68, CardFeet = .074, FigH = 1.2;
	const uint32 EdgeLit = 0x6a5c4cu; // the craft's light along their edge, warm; the rest of them dark (half lit, as N-21)
	const FLinearColor Lamp(1.f, .9f, .78f);

	struct FState
	{
		const FS47FreeformSession* Session = nullptr;
		int32 SessionSeed = 0;
		double LastClock = -1, CheckIn = 0;
		bool bHadCached = false; int32 HadNightCached = -1;
		FRun R;
		int32 Night = 0;
		double Clock = 0, Age = 0, LiftAge = 0, Nearest = 1e9, SeenAtDist = -1, HoldLeft = 0;
		bool bLogSeen = false, bPhoto = false, bDev = false, bShadowsPlaced = false;
		FVector Craft = FVector::ZeroVector; // three-space, the lamps' height
		double CraftGround = 0;
		FVector2D CraftRoad = FVector2D::ZeroVector;
		FVector Feet[3];
		double Scale[3] = { 1, 1, 1 };
		FString Area;
		// drawn
		TWeakObjectPtr<AS47Web> BuiltFor;
		TUniquePtr<FS47UfoPresentation> Ufo;
		TUniquePtr<FS47CraftBody> Body;
		TUniquePtr<FS47CardSilhouette> Figs[3];
		TUniquePtr<FS47Group> Shadows;
		FS47Node* ShadowNode[3] = { nullptr, nullptr, nullptr };
		FS47Node* ShadowTilt[3] = { nullptr, nullptr, nullptr };
		UMaterialInstanceDynamic* ShadowMat = nullptr;
		S47Gaze::FWatcher Gaze;
		S47Gaze::FSampled Sight;
		TArray<UPrimitiveComponent*> Parts;
	};
	// never destroyed: it holds engine components (no static destructor at exit)
	FState& G() { static FState* S = new FState(); return *S; }

	bool Alive(const US47Main* M) { return M && M->Freeform && M->Freeform->Active() && M->Web && M->Player && M->IsFreeform(); }
	FString Hm(double Clock)
	{
		const double S = FMath::Fmod(FMath::Fmod(Clock, 86400.) + 86400., 86400.);
		int32 Mins = int32(S / 60.);
		if (Mins % 60 == 47) ++Mins; // (never «47» in the player's text)
		return FString::Printf(TEXT("%02d:%02d"), (Mins / 60) % 24, Mins % 60);
	}
	FVector Feet(const US47Main* M)
	{
		if (M->World && M->World->bDriving) if (const FS47DriveController* D = M->World->CabDrive()) return D->Pos;
		return FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z);
	}
	// the ground under a point of the road's area (a trace straight down, the first visible part of the area); false: none met
	bool GroundAt(US47Main* M, double X, double Z, double RefY, double& OutY)
	{
		UWorld* World = M && M->Web ? M->Web->GetWorld() : nullptr;
		if (!World) return false;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(S47RockLandingGround), true);
		const FVector From = S47Three::ToUE(FVector(X, RefY + 400., Z)), To = S47Three::ToUE(FVector(X, RefY - 400., Z));
		for (int32 K = 0; K < 8; ++K)
		{
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Q)) return false;
			UPrimitiveComponent* C = Hit.GetComponent();
			if (!C || (C->IsVisible() && !C->bHiddenInGame && !M->Web->OutOfArea(C))) { OutY = S47Three::ToThree(Hit.ImpactPoint).Y; return true; }
			Q.AddIgnoredComponent(C);
		}
		return false;
	}
	// the rock in this area's terms, on its ground (the built place's own seat, else the road's numbers)
	FVector RockThree(const US47Main* M)
	{
		FVector At; bool bSeated = false;
		if (M->Freeform->Places && M->Freeform->Places->Stand(PlaceId, At, bSeated)) return At;
		At = S47OpenLand::FromRoad(TEXT("road"), RockRoad.X, RockRoad.Y);
		At.Y = M->Player ? M->Player->FloorY : 0.;
		return At;
	}
	bool NightFree(US47Main* M, int32 Night)
	{
		const FS47FreeformSession& F = *M->Freeform;
		if (F.InTutorial() || F.Held() || F.Dead() || F.SkyCutLive()) return false;
		if (F.Happenings && F.Happenings->EventOn()) return false;
		if (F.Director && F.Director->Busy()) return false;
		if (F.Taken && F.Taken->Busy()) return false;
		if (M->HighwayUfo && M->HighwayUfo->Busy()) return false;
		if (FS47ScriptPlayer::Busy(M) || FS47WeekCase::Holds(M)) return false;
		if (S47UfoClose::CraftNow() || FS47OutsideLight::AnyShown()) return false;
		// one craft a night: not on a night the weekly pass came (its record or its quiet mark)
		return !F.HasFinding(FString::Printf(TEXT("lights_trace_craft_d%d"), Night)) && !F.HasFinding(S47UfoClose::PassKey(Night));
	}
	bool HadBefore(const US47Main* M)
	{
		for (int32 N = FirstNight; N <= LastNight; ++N) if (HadNight(M, N)) return true;
		return false;
	}
	void PostOmen(US47Main* M, const FVector& At, double Severity, double Reach)
	{
		if (!M->Omen) return;
		FS47OmenSource Src; Src.Id = TEXT("ufo:rock"); Src.At = At; Src.Severity = Severity; Src.Reach = Reach;
		M->Omen->Post(Src, Severity > 0 ? .6 : 0.);
	}

	// ---------- drawn ----------
	void Drop(FState& S)
	{
		if (S.Ufo) S.Ufo->Hide();
		if (S.Body) { S.Body->Drop(); S.Body.Reset(); }
		for (TUniquePtr<FS47CardSilhouette>& F : S.Figs) { if (F && F->G) { F->G->SetVisible(false); F->G->RemoveFromScene(); } F.Reset(); }
		if (S.Shadows) { S.Shadows->SetVisible(false); S.Shadows->RemoveFromScene(); }
		S.Shadows.Reset();
		for (int32 I = 0; I < 3; ++I) { S.ShadowNode[I] = S.ShadowTilt[I] = nullptr; }
		S.ShadowMat = nullptr;
	}
	bool Build(US47Main* M, FState& S)
	{
		AS47Web* W = M->Web.Get();
		if (S.BuiltFor.Get() != W) { Drop(S); S.Ufo.Reset(); S.BuiltFor = W; }
		if (!S.Ufo) S.Ufo = MakeUnique<FS47UfoPresentation>(W);
		if (S47CraftBody::On() && !S.Body) S.Body = MakeUnique<FS47CraftBody>();
		static const FS47CardSilhouette::EPose Poses[3] = { FS47CardSilhouette::EPose::Stand, FS47CardSilhouette::EPose::Bent, FS47CardSilhouette::EPose::Turned };
		for (int32 I = 0; I < 3; ++I)
		{
			if (S.Figs[I]) continue;
			S.Figs[I] = MakeUnique<FS47CardSilhouette>(W, FString::Printf(TEXT("rock:figure%d"), I), EdgeLit, Poses[I]);
			if (!S.Figs[I]->Painted() || !S.Figs[I]->G) { UE_LOG(LogTemp, Display, TEXT("S47: rock landing: the painted outline is not in this build; nothing is set")); Drop(S); return false; }
			S.Figs[I]->G->RenderOrder(2); S.Figs[I]->G->AddToScene(); S.Figs[I]->G->SetVisible(false);
		}
		if (!S.Shadows)
		{
			UTexture2D* Tex = S47Image::Art(TEXT("silhouetteStand"));
			TUniquePtr<FS47Group> Sg = MakeUnique<FS47Group>(W, TEXT("rock:shadows"));
			S.ShadowMat = Tex ? Sg->Basic(FLinearColor::Black, TEXT("M_Web_Unlit_Trans_2S")) : nullptr;
			if (S.ShadowMat)
			{
				S47Figures::SetMap(S.ShadowMat, Tex); S47Figures::SetOpacity(S.ShadowMat, 0);
				// each: a node turned toward where the shadow runs, under it one laid flat (its +y along the ground), the card on it with
				// the outline's feet at the node (its length set in Pose by scale)
				for (int32 I = 0; I < 3; ++I)
				{
					S.ShadowNode[I] = Sg->Group(&Sg->Root());
					S.ShadowTilt[I] = Sg->Group(S.ShadowNode[I], FVector::ZeroVector, FVector(-UE_DOUBLE_HALF_PI, 0, 0));
					Sg->Plane(S.ShadowTilt[I], 1., 1., S.ShadowMat, FVector(0, .5 - CardFeet, 0));
				}
				Sg->RenderOrder(1); Sg->AddToScene(); Sg->SetVisible(false);
				S.Shadows = MoveTemp(Sg);
			}
		}
		return true;
	}
	// the three, their shadows, the craft and its light as the phase has them (K: the craft's fade; Lift: metres risen)
	void Pose(US47Main* M, FState& S, double Dt)
	{
		const EPhase P = S.R.Phase;
		const FS47Cam Cam = FS47Cam::Of(M->Player);
		const bool bFig = FiguresDrawn(P);
		for (int32 I = 0; I < 3; ++I)
		{
			FS47CardSilhouette* F = S.Figs[I].Get();
			if (!F || !F->G) continue;
			if (F->G->Visible() != bFig) F->G->SetVisible(bFig);
			if (!bFig) continue;
			F->G->Root().Position = S.Feet[I]; F->G->Root().Scale = FVector(S.Scale[I]); F->G->Root().Apply();
			F->Face(Cam.Pos);
		}
		if (S.Shadows)
		{
			if (S.Shadows->Visible() != bFig) S.Shadows->SetVisible(bFig);
			if (bFig && S.ShadowMat && !S.bShadowsPlaced)
			{
				S.bShadowsPlaced = true; // (laid once when it is set: the spots do not move; three traces for their far ends)
				S47Figures::SetOpacity(S.ShadowMat, .72);
				for (int32 I = 0; I < 3; ++I)
				{
					if (!S.ShadowNode[I] || !S.ShadowTilt[I]) continue;
					const FVector Away = FVector(S.Feet[I].X - S.Craft.X, 0, S.Feet[I].Z - S.Craft.Z);
					const double Dist = Away.Size();
					const FVector D = Dist > .1 ? Away / Dist : FVector(0, 0, 1);
					const double H = FigH * S.Scale[I];
					const double Len = ShadowLength(H, Dist, S.Craft.Y - S.CraftGround);
					// pitched to the ground at its far end
					double EndY = S.Feet[I].Y;
					GroundAt(M, S.Feet[I].X + D.X * Len, S.Feet[I].Z + D.Z * Len, S.Feet[I].Y, EndY);
					const double Pitch = FMath::Atan2(FMath::Clamp(EndY - S.Feet[I].Y, -Len * .4, Len * .4), Len);
					S.ShadowNode[I]->Position = S.Feet[I] + FVector(0, .05, 0);
					S.ShadowNode[I]->Rotation = FVector(0, FMath::Atan2(-D.X, -D.Z), 0);
					S.ShadowNode[I]->Apply();
					S.ShadowTilt[I]->Rotation = FVector(-UE_DOUBLE_HALF_PI + Pitch, 0, 0);
					// wider at its end (the lamp is near): the card's width a third more than the figure's, its length the shadow's
					S.ShadowTilt[I]->Scale = FVector(CardW * S.Scale[I] * 1.35, Len * CardH / FigH, 1.); // (the figure is FigH of the card's CardH)
					S.ShadowTilt[I]->Apply();
				}
			}
		}
		if (!CraftDrawn(P)) { if (S.Ufo) S.Ufo->Hide(); if (S.Body) S.Body->Hide(); return; }
		const double Up = P == EPhase::Lift ? S47UfoClose::LiftUp(S.R.PhaseAge) - 5. : 0.;
		const double K = P == EPhase::Lift ? FMath::Clamp((LiftS - S.R.PhaseAge) / 1., 0., 1.) : 1.;
		const FVector At = S.Craft + FVector(0, FMath::Max(0., Up), 0);
		FVector FigMid = FVector::ZeroVector;
		for (const FVector& F : S.Feet) FigMid += F / 3.;
		const double Breath = .5 + .5 * FMath::Sin(S.Age * 1.1);
		if (S.Ufo)
		{
			FS47UfoPresentation::FFrame Fr;
			Fr.Position = At;
			// the beam laid low across the ground toward the three and past them: the light comes at the player from under it
			Fr.GroundTarget = BeamDrawn(P) ? FigMid : FVector(At.X, S.CraftGround, At.Z);
			const double Turn = S.Age * .12;
			Fr.Forward = FVector(FMath::Sin(Turn), 0, FMath::Cos(Turn));
			Fr.Seconds = S.Age; Fr.Width = CraftWidthM; Fr.LightWidth = 30.;
			Fr.bHull = false; // the procedural body is the hull (FS47CraftBody)
			Fr.bSlowBeam = true;
			if (P == EPhase::Shown) { Fr.Opacity = 1.; Fr.Beam = .9 + .1 * Breath; Fr.NearWhite = .85; }
			else { Fr.Opacity = .35 * K; Fr.Beam = 0.; Fr.NearWhite = 0.; } // dark: the lamps low, red, no light on the ground
			Fr.bCalm = M->Flow && M->Flow->bCalmFlash;
			S.Ufo->Show(Fr);
		}
		if (S.Body)
		{
			FS47CraftBody::FFrame Bf;
			Bf.CentreUE = S47Three::ToUE(At); Bf.ForwardUE = S47Three::DirToUE(FVector(FMath::Sin(S.Age * .12), 0, FMath::Cos(S.Age * .12)));
			Bf.SizeM = CraftWidthM; Bf.Seconds = S.Age; Bf.Opacity = K; Bf.Lamp = Lamp;
			Bf.Glow = P == EPhase::Shown ? .9 : .2 * K;
			Bf.bNearLights = false; // the light budget: the presentation's shadowed beam and its one fill, nothing more
			S.Body->Show(M->Web.Get(), uint32(S.Night) * 7919u + 0x524bu, Bf);
		}
		(void)Dt;
	}
	TArrayView<UPrimitiveComponent* const> CraftParts(FState& S)
	{
		S.Parts.Reset();
		if (S.Ufo) S.Ufo->PhotoPartsInto(S.Parts);
		if (S.Body) if (UStaticMeshComponent* C = S.Body->Component()) S.Parts.Add(C);
		return TArrayView<UPrimitiveComponent* const>(S.Parts);
	}

	// ---------- set and end ----------
	bool Set(US47Main* M, FState& S, int32 Night, bool bDev, bool bHold)
	{
		const FVector Me = Feet(M);
		const FVector Rock = RockThree(M);
		FVector2D MeRoad;
		if (!S47OpenLand::RoadOf(M->Web->Area(), Me.X, Me.Z, MeRoad.X, MeRoad.Y)) return false;
		const FLayout L = Layout(RockRoad, MeRoad, M->Freeform->Seed());
		const FVector Off = S47OpenLand::FromRoad(TEXT("road"), 0, 0);
		// every spot on the ground in the wash, traced; without ground there, nothing (never hung in the air)
		const FVector CraftXZ(L.Craft.X + Off.X, 0, L.Craft.Y + Off.Z);
		double Gy = 0;
		if (!GroundAt(M, CraftXZ.X, CraftXZ.Z, Rock.Y, Gy)) { UE_LOG(LogTemp, Display, TEXT("S47: rock landing: no ground traced where the craft would sit; not set")); return false; }
		FVector FeetAt[3];
		for (int32 I = 0; I < 3; ++I)
		{
			double Fy = 0;
			if (!GroundAt(M, L.Fig[I].X + Off.X, L.Fig[I].Y + Off.Z, Rock.Y, Fy)) { UE_LOG(LogTemp, Display, TEXT("S47: rock landing: no ground traced under figure %d; not set"), I); return false; }
			FeetAt[I] = FVector(L.Fig[I].X + Off.X, Fy, L.Fig[I].Y + Off.Z);
		}
		if (!Build(M, S)) return false;
		S.R = FRun(); S.R.Phase = EPhase::Shown;
		S.Night = Night; S.Clock = M->Freeform->Clock(); S.Age = 0; S.Nearest = 1e9; S.SeenAtDist = -1;
		S.bLogSeen = false; S.bPhoto = false; S.bShadowsPlaced = false; S.bDev = bDev; S.HoldLeft = bHold ? HoldS : 0.;
		S.CraftGround = Gy; S.Craft = FVector(CraftXZ.X, Gy + LampUpM, CraftXZ.Z); S.CraftRoad = L.Craft;
		for (int32 I = 0; I < 3; ++I) { S.Feet[I] = FeetAt[I]; S.Scale[I] = L.Scale[I]; }
		S.Area = M->Web->Area();
		S.Sight.Reset();
		S.Gaze.Begin(GazeId, TEXT("figure"), TEXT("road"), Night);
		Pose(M, S, 0);
		UE_LOG(LogTemp, Display, TEXT("S47: rock landing: set past the flat-top rock, night %d %s%s: the craft %.0f m past the rock, the three %.0f m from the player, %.1f and %.1f m apart"),
			Night, *Hm(S.Clock), bDev ? TEXT(" (F10)") : TEXT(""), FVector2D::Distance(L.Craft, RockRoad),
			FVector2D::Distance((L.Fig[0] + L.Fig[1] + L.Fig[2]) / 3., MeRoad), FVector2D::Distance(L.Fig[0], L.Fig[1]), FVector2D::Distance(L.Fig[1], L.Fig[2]));
		return true;
	}
	void Finish(US47Main* M, FState& S, const TCHAR* Why)
	{
		const bool bWasOut = S.R.Phase != EPhase::Idle;
		const bool bGlanced = S.Gaze.bGlance;
		const double SeenSecs = S.Gaze.Secs;
		if (S.Gaze.bActive) S.Gaze.End();
		S.Sight.Reset();
		Drop(S);
		if (M && M->Omen) { FS47OmenSource Src; Src.Id = TEXT("ufo:rock"); M->Omen->Post(Src, 0); }
		S.R.Phase = EPhase::Idle;
		if (bWasOut) S47NightTally::End(S47LoudSlots::ESys::Craft, TEXT("rock_landing"), Why);
		if (!bWasOut || !Alive(M)) return;
		const FS47FreeformSession& F = *M->Freeform;
		const bool bPhoto = S47Gaze::PhotoSeen(GazeId, S.Night) > 0;
		const bool bClose = S.R.bNear || S.R.bSeen || bPhoto;
		// what it leaves: the landing's own ring where it sat (burned, its coals, its four pressed feet), its bearing known when seen
		if (F.Happenings) M->Freeform->Happenings->LeaveRingAt(PlaceId, Title, S.CraftRoad.X, S.CraftRoad.Y, S.Night, M->Freeform->Clock(), bClose || bGlanced);
		if (S.bDev && !bClose && !bGlanced) { UE_LOG(LogTemp, Display, TEXT("S47: rock landing: gone (%s), F10: no mark kept"), Why); return; }
		if (bClose || bGlanced)
		{
			const FString Near = S.R.bNear
				? FString(TEXT("I got within fifty yards and it was all gone at once, the light, the three of them and the thing itself, no sound at all."))
				: FString(TEXT("The light went out all at once and the three of them were gone with it. The lamps on it glowed low a second, then it went straight up, fast, no sound."));
			M->Freeform->RecordEvidence(FieldKey(S.Night), FString::Printf(TEXT("Out past the flat-top rock west of town at %s. Something sat down in the wash with a hard white light under it, the sand lit up for fifty yards. Three of them stood in the light between it and me, small, a little apart, not moving. Their shadows came across the ground at me. %s A burned ring in the sand where it sat, and prints.%s"),
				*Hm(S.Clock), *Near, bPhoto ? TEXT(" I have it on film.") : TEXT("")));
		}
		else M->Freeform->RecordEvidence(QuietKey(S.Night), FString::Printf(TEXT("The crickets went quiet out west of town at %s for a minute or two. Nothing to see by the time I looked."), *Hm(S.Clock)));
		UE_LOG(LogTemp, Display, TEXT("S47: rock landing: gone (%s), night %d, nearest %.0f m, seen %.1fs%s; the ring left at road %.0f, %.0f"),
			Why, S.Night, S.Nearest, SeenSecs, bPhoto ? TEXT(", photographed") : TEXT(""), S.CraftRoad.X, S.CraftRoad.Y);
	}
}

// ---------------------------------------------------------------- pure
bool S47RockLanding::On() { return S47RockLandingLocal::CvRock.GetValueOnGameThread() > 0; }
FString S47RockLanding::FieldKey(int32 Night) { return FString::Printf(TEXT("lights_trace_rock_d%d"), Night); }
FString S47RockLanding::QuietKey(int32 Night) { return FString::Printf(TEXT("ufo_close_rock_d%d"), Night); }

bool S47RockLanding::RockDue(int32 Night, double NightHour, bool bHadBefore, int32 QuotaLeft, bool bNightFree)
{
	return Night >= FirstNight && Night <= LastNight && S47UfoClose::HoursOk(Night, NightHour) && NightHour >= FromHour && NightHour < UntilHour && !bHadBefore
		&& QuotaLeft > 0 && bNightFree;
}
bool S47RockLanding::PendingWith(bool bOn, int32 Night, bool bHadBefore) { return bOn && !bHadBefore && Night >= PendFromNight && Night <= LastNight; }
bool S47RockLanding::Pending(const US47Main* M, int32 Night)
{
	if (!On() || !M || !M->Freeform || Night < PendFromNight || Night > LastNight) return false; // (plain numbers first: no findings read)
	return PendingWith(true, Night, S47RockLandingLocal::HadBefore(M));
}
bool S47RockLanding::SetsFrom(double DistM, double OffDeg)
{
	if (!FMath::IsFinite(DistM) || DistM < ShowMinM || DistM > ShowMaxM) return false;
	return OffDeg < 0 || OffDeg > ShowHiddenDeg || DistM >= ShowFarM;
}
S47RockLanding::FLayout S47RockLanding::Layout(const FVector2D& Rock, const FVector2D& From, int32 Seed)
{
	FLayout L;
	FVector2D Away = Rock - From;
	Away = Away.IsNearlyZero() ? FVector2D(-1, 0) : Away.GetSafeNormal();
	const double Side = FS47NightRhythm::Roll(Seed, FirstNight, 0x524b5344u) < .5f ? -1. : 1.;
	const double A = FMath::DegreesToRadians(CraftTurnDeg) * Side;
	const FVector2D Turned(Away.X * FMath::Cos(A) - Away.Y * FMath::Sin(A), Away.X * FMath::Sin(A) + Away.Y * FMath::Cos(A));
	L.Craft = Rock + Turned * CraftPastRockM;
	FVector2D Toward = From - L.Craft;
	Toward = Toward.IsNearlyZero() ? -Turned : Toward.GetSafeNormal();
	const FVector2D Across(-Toward.Y, Toward.X);
	const FVector2D Mid = L.Craft + Toward * FiguresFromCraftM;
	const double G0 = GapMinM + (GapMaxM - GapMinM) * FS47NightRhythm::Roll(Seed, FirstNight, 0x524b4730u);
	const double G1 = GapMinM + (GapMaxM - GapMinM) * FS47NightRhythm::Roll(Seed, FirstNight, 0x524b4731u);
	const double Depth[3] = { .35, -.3, .15 };
	L.Fig[0] = Mid - Across * G0 + Toward * Depth[0];
	L.Fig[1] = Mid + Toward * Depth[1];
	L.Fig[2] = Mid + Across * G1 + Toward * Depth[2];
	// about 1.6 to 1.75 m: the painted 1.2 m figure scaled (the middle one the tallest)
	L.Scale[0] = 1.32; L.Scale[1] = 1.45; L.Scale[2] = 1.27;
	return L;
}
double S47RockLanding::ShadowLength(double Height, double Dist, double LampUp)
{
	if (!FMath::IsFinite(Height) || !FMath::IsFinite(Dist) || Height <= 0) return 0;
	if (LampUp <= Height + .05) return ShadowMaxM;
	return FMath::Min(ShadowMaxM, Height * FMath::Max(0., Dist) / (LampUp - Height));
}
void S47RockLanding::RunStep(FRun& R, double Dt, double DistM, double SeenSecs, bool bLooking)
{
	if (R.Phase == EPhase::Idle || R.Phase == EPhase::Gone) return;
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	if (DistM < NearM) { R.bNear = R.Phase == EPhase::Shown; R.Phase = EPhase::Gone; R.PhaseAge = 0; return; } // (near after the light went out: gone, not "near")
	R.PhaseAge += Dt;
	if (R.Phase == EPhase::Shown)
	{
		if (SeenSecs >= SeenS) { R.Phase = EPhase::Dark; R.bSeen = true; R.PhaseAge = 0; return; }
		if (DistM <= WaitStageM && !bLooking) R.Wait += Dt;
		if (R.Wait >= WaitS) { R.Phase = EPhase::Dark; R.bMissed = true; R.PhaseAge = 0; }
		return;
	}
	if (R.Phase == EPhase::Dark) { if (R.PhaseAge >= DarkS) { R.Phase = EPhase::Lift; R.PhaseAge = 0; } return; }
	if (R.Phase == EPhase::Lift && R.PhaseAge >= LiftS) { R.Phase = EPhase::Gone; R.PhaseAge = 0; }
}
bool S47RockLanding::FiguresDrawn(EPhase P) { return P == EPhase::Shown; }
bool S47RockLanding::CraftDrawn(EPhase P) { return P == EPhase::Shown || P == EPhase::Dark || P == EPhase::Lift; }
bool S47RockLanding::BeamDrawn(EPhase P) { return P == EPhase::Shown; }

// ---------------------------------------------------------------- the game
bool S47RockLanding::Busy() { const auto P = S47RockLandingLocal::G().R.Phase; return P == EPhase::Shown || P == EPhase::Dark || P == EPhase::Lift; }
bool S47RockLanding::HadNight(const US47Main* M, int32 Night)
{
	if (!On() || !M || !M->Freeform || Night < FirstNight || Night > LastNight) return false; // (0: nothing of it, the week's count as before)
	return M->Freeform->HasFinding(FieldKey(Night)) || M->Freeform->HasFinding(QuietKey(Night)) || (Busy() && S47RockLandingLocal::G().Night == Night);
}
void S47RockLanding::Step(US47Main* M, double Dt)
{
	using namespace S47RockLandingLocal;
	FState& S = G();
	if (!Alive(M) || !On())
	{
		if (Busy()) Finish(M, S, !On() ? TEXT("switched off") : TEXT("the session ends"));
		return;
	}
	// a new game, or a save opened: whatever was out goes (not kept); what came before is read from the findings
	{
		const FS47FreeformSession* Ses = M->Freeform.Get();
		const double Clock = Ses->Clock();
		if (S.Session != Ses || S.SessionSeed != Ses->Seed() || Clock < S.LastClock - 1.)
		{
			if (Busy()) { S.R.Phase = EPhase::Idle; if (S.Gaze.bActive) S.Gaze.End(); Drop(S); }
			if (M->Omen) { FS47OmenSource Src; Src.Id = TEXT("ufo:rock"); M->Omen->Post(Src, 0); } // (its source off the omen too)
			S.Session = Ses; S.SessionSeed = Ses->Seed(); S.CheckIn = 0; S.HadNightCached = -1;
		}
		S.LastClock = Clock;
	}
	const int32 Night = FS47FreeformSession::NightOf(M->Freeform->Clock());
	const double Hour = FS47Happenings::NightHour(M->Freeform->Clock());
	if (!Busy())
	{
		// asked twice a second, not every frame (the findings are strings): the night and the hour first, plain numbers
		S.CheckIn -= Dt;
		if (S.CheckIn > 0) return;
		S.CheckIn = .5;
		if (Night < FirstNight || Night > LastNight || Hour < FromHour || Hour >= UntilHour) return;
		if (M->Web->Area() != TEXT("road")) return;
		if (S.HadNightCached != Night) { S.bHadCached = HadBefore(M); S.HadNightCached = Night; }
		const int32 QuotaLeft = S47UfoClose::WeeklyQuota(Night) - S47UfoClose::CameThisWeek(M, Night);
		if (!RockDue(Night, Hour, S.bHadCached, QuotaLeft, NightFree(M, Night))) return;
		const FVector Me = Feet(M);
		// the very point the layout is made round (the road's numbers), on the rock's ground
		FVector Rock = S47OpenLand::FromRoad(TEXT("road"), RockRoad.X, RockRoad.Y);
		Rock.Y = RockThree(M).Y;
		const double Dist = FVector2D::Distance(FVector2D(Me.X, Me.Z), FVector2D(Rock.X, Rock.Z));
		const FS47Cam Cam = FS47Cam::Of(M->Player);
		if (!SetsFrom(Dist, S47Gaze::OffDeg(Cam.Pos, Cam.Forward, Rock + FVector(0, 2, 0)))) return;
		// LOUD-SLOTS-20261203 (s47.hive.LoudSlots): the night's craft slot; refused, a later night (up to 11), then it lapses
		if (S47NightTally::Busy()) { S.CheckIn = 5.; return; }
		if (!S47LoudSlots::May(S47LoudSlots::ESys::Craft, Night, Hour, false, TEXT("rock_landing"))) { S.CheckIn = 5.; return; }
		if (Set(M, S, Night, false, false)) { S.HadNightCached = -1; S47LoudSlots::Took(S47LoudSlots::ESys::Craft, Night, false, TEXT("rock_landing")); }
		else S.CheckIn = 2.;
		return;
	}
	// ---- out ----
	S.Age += Dt;
	if (M->Web->Area() != S.Area) { Finish(M, S, TEXT("the player left the land")); return; }
	if (!S.bDev && (Night != S.Night || Hour >= UntilHour + 1.)) { Finish(M, S, TEXT("the night is over")); return; }
	const FVector Me = Feet(M);
	double DistM = 1e9;
	for (const FVector& F : S.Feet) DistM = FMath::Min(DistM, FVector2D::Distance(FVector2D(Me.X, Me.Z), FVector2D(F.X, F.Z)));
	DistM = FMath::Min(DistM, FVector2D::Distance(FVector2D(Me.X, Me.Z), FVector2D(S.Craft.X, S.Craft.Z)));
	S.Nearest = FMath::Min(S.Nearest, DistM);
	// gone far off before he ever looked at it: it was never there for him; taken back (not spent), it may be set again
	if (S.R.Phase == EPhase::Shown && !S.Gaze.bGlance && DistM > LeaveM)
	{
		S.R.Phase = EPhase::Idle;
		if (S.Gaze.bActive) S.Gaze.End();
		S.Sight.Reset(); Drop(S);
		if (M->Omen) { FS47OmenSource Src; Src.Id = TEXT("ufo:rock"); M->Omen->Post(Src, 0); }
		if (!S.bDev) S47LoudSlots::Untake(S47LoudSlots::ESys::Craft, S.Night, TEXT("rock_landing"));
		else S47NightTally::End(S47LoudSlots::ESys::Craft, TEXT("rock_landing"), TEXT("left before looking"));
		UE_LOG(LogTemp, Display, TEXT("S47: rock landing: the player went %.0f m off without a look; taken back, nothing spent"), DistM);
		return;
	}
	const EPhase Was = S.R.Phase;
	bool bLooking = false;
	if (Was == EPhase::Shown)
	{
		// sight: a far light judged by its size (the craft), or the three themselves; drawn 10 times a second (s47.perf.GazeRate)
		if (S.Sight.Due(Dt))
		{
			const AS47Web* Web = M->Web.Get();
			const TArrayView<UPrimitiveComponent* const> Ignore = CraftParts(S);
			FVector Pts[4];
			for (int32 I = 0; I < 3; ++I) Pts[I] = S47Three::ToUE(S.Feet[I] + FVector(0, .85 * S.Scale[I], 0));
			Pts[3] = S47Three::ToUE(S.Craft);
			S47Gaze::FSight Sg = S47Gaze::SeesLight(M->Player->EyeUE(), M->Player->ForwardUE(), S47Three::ToUE(S.Craft), CraftWidthM * .5, TArrayView<const FVector>(Pts, 4), ShowMaxM * 1.3 * 100., 100.,
				[Web, Ignore](const FVector& From, const FVector& To) { return S47Gaze::ClearTo(Web, From, To, Ignore, 150.); });
			if (Sg.Dist > 0) Sg.Dist /= 100.;
			S.Sight.Keep(Sg);
		}
		const S47Gaze::FSight& Sg = S.Sight.Last;
		S.Gaze.Tick(Dt, Sg);
		bLooking = S.Gaze.bLookingNow;
		// it stands for a photograph (a frame of it is a seen frame)
		FVector Ue[4];
		for (int32 I = 0; I < 3; ++I) Ue[I] = S47Three::ToUE(S.Feet[I] + FVector(0, .85 * S.Scale[I], 0));
		Ue[3] = S47Three::ToUE(S.Craft);
		S47PhotoGaze::Stands(GazeId, S.Night, TArrayView<const FVector>(Ue, 4), ShowMaxM * 100., 150., CraftParts(S), false);
	}
	// F10's hold: the gaze does not end it for a while (pictures); nearer than NearM still does
	double Seen = S.Gaze.Secs;
	if (S.HoldLeft > 0) { S.HoldLeft -= Dt; Seen = 0; bLooking = true; }
	RunStep(S.R, Dt, DistM, Seen, bLooking);
	if (Was == EPhase::Shown && S.R.Phase != EPhase::Shown)
	{
		if (S.R.bSeen) { UE_LOG(LogTemp, Display, TEXT("S47: rock landing: the craft down in the wash, three in its light (seen %.1fs, %.0f m): the light goes out, the three with it"), S.Gaze.Secs, DistM); }
		else if (S.R.bMissed) { UE_LOG(LogTemp, Display, TEXT("S47: rock landing: not looked at for %.0f s within %.0f m (%.0f m): the light goes out, it lifts"), WaitS, WaitStageM, DistM); }
		else if (S.R.bNear) { UE_LOG(LogTemp, Display, TEXT("S47: rock landing: the player came within %.0f m (%.0f m): everything gone at once"), NearM, DistM); }
		if (S.Gaze.bActive) S.Gaze.End(); // (the verdict now: the light is out)
	}
	if (S.R.Phase == EPhase::Gone) { Finish(M, S, S.R.bNear ? TEXT("the player came too near") : S.R.bSeen ? TEXT("seen, lifted") : TEXT("unwatched, lifted")); return; }
	// a real source while it is out: the crickets stop, the lamp and the walkie go near it
	PostOmen(M, S.Craft, S.R.Phase == EPhase::Shown ? .55 : .45, 260.);
	Pose(M, S, Dt);
}

bool S47RockLanding::DevArm(US47Main* M, bool bHold)
{
	using namespace S47RockLandingLocal;
	FState& S = G();
	if (!Alive(M) || !On()) return false;
	if (Busy()) { S.bDev = true; Finish(M, S, TEXT("F10 again")); }
	if (M->Web->Area() != TEXT("road")) return false;
	return Set(M, S, FS47FreeformSession::NightOf(M->Freeform->Clock()), true, bHold);
}
bool S47RockLanding::DevFiguresAt(FVector& Out)
{
	const auto& S = S47RockLandingLocal::G();
	if (!Busy()) return false;
	Out = FVector::ZeroVector;
	for (int32 I = 0; I < 3; ++I) Out += (S.Feet[I] + FVector(0, .85 * S.Scale[I], 0)) / 3.;
	return true;
}
FString S47RockLanding::DevState()
{
	const auto& S = S47RockLandingLocal::G();
	static const TCHAR* const Names[] = { TEXT("idle"), TEXT("shown"), TEXT("dark"), TEXT("lifting"), TEXT("gone") };
	if (!Busy()) return FString::Printf(TEXT("rock landing %s (s47.ufo.RockLanding %d)"), Names[int32(S.R.Phase)], On() ? 1 : 0);
	return FString::Printf(TEXT("rock landing %s %.1fs, night %d, gaze %.1fs (glance %d), wait %.1fs, nearest %.0f m, hold %.0fs, craft body %d, beam %d"),
		Names[int32(S.R.Phase)], S.R.PhaseAge, S.Night, S.Gaze.Secs, S.Gaze.bGlance ? 1 : 0, S.R.Wait, S.Nearest, FMath::Max(0., S.HoldLeft),
		S.Body && S.Body->Shown() ? 1 : 0, BeamDrawn(S.R.Phase) ? 1 : 0);
}

// ---------------------------------------------------------------- self test
bool S47RockLanding::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s rock landing: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };
	// 1 the gate: night 9 (10, 11 when it could not be set), 22:00 to 05:00, once
	{
		bool bNights = true;
		for (int32 N = 1; N <= 30; ++N) for (double H : { 21.9, 22., 23.5, 26., 28.9, 29., 30. })
		{
			const bool bWant = N >= 9 && N <= 11 && H >= 22. && H < 29.;
			bNights &= RockDue(N, H, false, 1, true) == bWant;
		}
		Check(bNights, TEXT("1a the gate: nights 9 to 11 only, 22:00 to 05:00, never before 22:00 or night 5"));
		Check(!RockDue(9, 23, true, 1, true) && !RockDue(10, 23, true, 1, true) && !RockDue(9, 23, false, 1, false) && RockDue(10, 23, false, 1, true) && RockDue(11, 1 + 24, false, 1, true)
			&& !RockDue(12, 23, false, 1, true),
			TEXT("1b once a game: set before, never again; a held night waits; night 10 and 11 at a miss, then it lapses"));
		Check(!RockDue(9, 23, false, 0, true) && !RockDue(10, 23, false, 0, true) && !RockDue(11, 23, false, -1, true),
			TEXT("1d week 2 already had its craft: no landing (never two crafts in week 2)"));
		Check(S47UfoClose::WeeklyQuota(9) == 1 && S47UfoClose::WeeklyQuota(10) == 1 && S47UfoClose::WeeklyQuota(11) == 1,
			TEXT("1c the week's quota is its own: week 2 still owes one craft (a rock never set leaves it unchanged)"));
	}
	// 1e week 2's craft kept for it: no pass on nights 8 to 11 while it is due; set (or off): as before; lapsed (12 on): the pass free
	{
		bool bPend = true;
		for (int32 N = 1; N <= 30; ++N)
		{
			bPend &= PendingWith(true, N, false) == (N >= 8 && N <= 11);
			bPend &= !PendingWith(true, N, true) && !PendingWith(false, N, false);
		}
		Check(bPend && S47UfoClose::WeeklyQuota(12) == 1 && S47UfoClose::WeeklyQuota(14) == 1,
			TEXT("1e while it is due the weekly pass waits on nights 8 to 11; once set, switched off, or from night 12 (lapsed: week 2 still owes its one craft) the pass is free"));
	}
	// 2 set from afar, out of view or far
	{
		Check(SetsFrom(300, 90) && SetsFrom(900, 5) && !SetsFrom(300, 10) && !SetsFrom(150, 90) && !SetsFrom(1600, 90) && SetsFrom(ShowFarM, 0),
			TEXT("2 set 200 to 1500 m off, out of the view, or 700 m off and more (never at the player's feet, never in front of his eyes near)"));
	}
	// 3 the layout: the craft past the rock and off the line, the three between it and the player, 1.1 to 1.6 m apart
	{
		bool bLay = true;
		for (int32 Seed : { 1, 7, 4711, 90210 })
		{
			const FVector2D Rock(-760, 2240), From(-500, 2236);
			const FLayout L = Layout(Rock, From, Seed);
			const double Past = FVector2D::Distance(L.Craft, Rock);
			const FVector2D Line = (Rock - From).GetSafeNormal();
			const double Off = FMath::Abs(FVector2D::CrossProduct(Line, L.Craft - From));
			const double G0 = FVector2D::Distance(L.Fig[0], L.Fig[1]), G1 = FVector2D::Distance(L.Fig[1], L.Fig[2]);
			const FVector2D Mid = (L.Fig[0] + L.Fig[1] + L.Fig[2]) / 3.;
			bLay &= FMath::IsNearlyEqual(Past, CraftPastRockM, .01) && Off > 15. && G0 >= 1.0 && G0 <= 1.75 && G1 >= 1.0 && G1 <= 1.75
				&& FVector2D::Distance(Mid, From) < FVector2D::Distance(L.Craft, From) && FMath::Abs(FVector2D::Distance(Mid, L.Craft) - FiguresFromCraftM) < 1.
				&& L.Scale[1] > L.Scale[0] && L.Scale[1] > L.Scale[2];
		}
		Check(bLay, TEXT("3 the craft 34 m past the rock and off the line (the rock never hides it), the three 12 m toward the player, 1.1 to 1.6 m apart, the middle one tallest"));
	}
	// 4 the shadows run long at the player
	{
		const double L = ShadowLength(1.6, 12, LampUpM);
		Check(L > 8 && L <= ShadowMaxM && ShadowLength(1.6, 12, 1.5) == ShadowMaxM && ShadowLength(1.6, 2, LampUpM) < L && ShadowLength(0, 12, LampUpM) == 0,
			FString::Printf(TEXT("4 a 1.6 m figure 12 m from a lamp %.1f m up throws %.1f m of shadow (at most %.0f)"), LampUpM, L, ShadowMaxM));
	}
	// 5 the run: seen 3 s, dark, lift, gone; under 50 m all gone at once; 20 s unwatched within reach
	{
		FRun R; R.Phase = EPhase::Shown;
		RunStep(R, .1, 120, 2.9, true); const bool bHolds = R.Phase == EPhase::Shown;
		RunStep(R, .1, 120, 3.0, true); const bool bDark = R.Phase == EPhase::Dark && R.bSeen && !FiguresDrawn(R.Phase) && CraftDrawn(R.Phase) && !BeamDrawn(R.Phase);
		for (int32 I = 0; I < 13; ++I) RunStep(R, .1, 120, 3.0, false);
		const bool bLift = R.Phase == EPhase::Lift;
		for (int32 I = 0; I < 31; ++I) RunStep(R, .1, 120, 3.0, false);
		Check(bHolds && bDark && bLift && R.Phase == EPhase::Gone && !CraftDrawn(R.Phase) && !FiguresDrawn(R.Phase),
			TEXT("5a looked at 3 s: the light and the three gone in one step, the lamps low, then it lifts, then gone (nothing drawn)"));
		FRun N; N.Phase = EPhase::Shown;
		RunStep(N, .1, 49.9, 0, true);
		FRun Nd; Nd.Phase = EPhase::Dark;
		RunStep(Nd, .1, 30, 0, false);
		Check(N.Phase == EPhase::Gone && N.bNear && !CraftDrawn(N.Phase) && !FiguresDrawn(N.Phase) && !BeamDrawn(N.Phase) && Nd.Phase == EPhase::Gone && !Nd.bNear,
			TEXT("5b under 50 m: everything gone at once, in the same step (shown or going); it never comes nearer"));
		FRun W; W.Phase = EPhase::Shown;
		for (int32 I = 0; I < 400; ++I) RunStep(W, .1, 500, 0, false); // far: it waits
		const bool bWaits = W.Phase == EPhase::Shown;
		for (int32 I = 0; I < 150; ++I) RunStep(W, .1, 200, 0, true); // looked at but not yet seen: no wait spent
		const bool bLooked = W.Phase == EPhase::Shown && W.Wait == 0;
		for (int32 I = 0; I < 201; ++I) RunStep(W, .1, 200, 0, false);
		Check(bWaits && bLooked && W.Phase == EPhase::Dark && W.bMissed && !W.bSeen,
			TEXT("5c it waits for the player far off; within 320 m and not looked at 20 s: the light goes out (missed)"));
	}
	// 6 no body in the world when it is not out
	{
		const auto& S = S47RockLandingLocal::G();
		bool bNone = !Busy() ? (!S.Body || !S.Body->Shown()) : true;
		for (const TUniquePtr<FS47CardSilhouette>& F : S.Figs) if (!Busy() && F && F->G && F->G->Visible() && F->G->InScene()) bNone = false;
		Check(bNone && FieldKey(9) == TEXT("lights_trace_rock_d9") && QuietKey(10).StartsWith(TEXT("ufo_close_")),
			TEXT("6 nothing of it stands in the world when it is not out; its record is a field record, its quiet mark a quiet find"));
	}
	{
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.ufo.RockLanding"));
		Check(Cv && FCString::Atoi(*Cv->GetDefaultValue()) == 1, TEXT("7 s47.ufo.RockLanding is there, 1 by default"));
	}
	return bOk;
}
