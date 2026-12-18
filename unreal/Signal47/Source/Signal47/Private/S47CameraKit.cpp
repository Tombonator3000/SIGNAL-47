// CAMERA-UPGRADES-20261116: the field camera's long lens and flash (S47CameraKit.h)
#include "S47CameraKit.h"
#include "S47Body.h"
#include "S47WeekCase.h"

#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "S47Audio.h"
#include "S47FarmSite.h"
#include "S47FieldCamera.h"
#include "S47FieldChase.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Glimpses.h"
#include "S47InvasionExtras.h"
#include "S47InvasionVoices.h"
#include "S47Json.h"
#include "S47Mail.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Noise.h"
#include "S47Openings.h"
#include "S47PaleBody.h"
#include "S47RoswellBrain.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47CameraKit, Log, All);

// ---------- the lens ----------

double S47CameraKit::Reach(double Zoom) { return FMath::Clamp(Zoom, 1.0, MaxZoom); }

double S47CameraKit::LensFov(double Standard, double Zoom)
{
	const double Z = FMath::Clamp(FMath::IsFinite(Zoom) ? Zoom : 1.0, 1.0, MaxZoom);
	if (Z <= 1.0 + 1e-9) return Standard;
	// the same picture, cut down by the longer focal length: the tangent of the half angle divides by it
	return 2.0 * FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Standard) / 2.0) / Z));
}

double S47CameraKit::ClampZoom(double Zoom, bool bLens) { return bLens && FMath::IsFinite(Zoom) ? FMath::Clamp(Zoom, 1.0, MaxZoom) : 1.0; }

double S47CameraKit::StepZoom(double Now, double& Set, bool bHeld, int32 Wheel, bool bLens, double Dt)
{
	if (!bLens) { Set = 1; return 1; }
	if (Wheel != 0) Set = ClampZoom(Set + Wheel * WheelStep * MaxZoom / 2.0, true);
	const double Want = bHeld ? MaxZoom : ClampZoom(Set, true);
	// a hand turning the barrel: quick, not a jump
	const double K = FMath::Clamp(Dt * 7.0, 0.0, 1.0);
	const double Next = ClampZoom(FMath::Lerp(ClampZoom(Now, true), Want, K), true);
	return FMath::Abs(Next - Want) < .003 ? Want : Next;
}

double S47CameraKit::TurnScale(double Zoom) { return 1.0 / FMath::Pow(ClampZoom(Zoom, true), .75); }

FVector2D S47CameraKit::Shake(double Zoom, double T) { return Shake(Zoom, T, S47Body::Shake()); }

FVector2D S47CameraKit::Shake(double Zoom, double T, double Floor)
{
	// the breath and the pulse in the hands, as the long lens magnifies them: a slow sway with a little tremble on it
	const double K = (ClampZoom(Zoom, true) - 1.0) / (MaxZoom - 1.0);
	// N-62 (s47.body.Aftershake): the hands that remember a meeting: an uneven tremor, felt at the standard lens too
	const double F = FMath::IsFinite(Floor) ? FMath::Clamp(Floor, 0.0, S47Body::MostFloor) : 0.0;
	if ((K <= 0 && F <= 0) || !FMath::IsFinite(T)) return FVector2D::ZeroVector;
	const double Yaw = .10 * FMath::Sin(T * 1.3) + .035 * FMath::Sin(T * 7.1 + 1.0);
	const double Pitch = .08 * FMath::Sin(T * .9 + 2.0) + .03 * FMath::Sin(T * 8.3);
	FVector2D Out = FVector2D(Yaw, Pitch) * FMath::Max(K, 0.0);
	if (F > 0)
	{
		const double A = F * (.9 + .6 * FMath::Max(K, 0.0));
		Out += FVector2D(.6 * FMath::Sin(T * 4.1 + .7) + .4 * FMath::Sin(T * 9.3) * FMath::Sin(T * 1.7), .55 * FMath::Sin(T * 3.3 + 2.1) + .35 * FMath::Sin(T * 8.1 + .4)) * A;
	}
	return Out;
}

int32 S47CameraKit::FocalMm(double Zoom) { return FMath::RoundToInt(StandardMm * ClampZoom(Zoom, true)); }

double S47CameraKit::DarkThreshold(bool bFastFilm, bool bFlashLit) { return bFlashLit ? 5.0 : bFastFilm ? 8.0 : 15.0; }

// ---------- the flash ----------

bool S47CameraKit::GivesAway(const FVector& Eye, const FVector& At, bool bClear)
{
	if (!bClear || Eye.ContainsNaN() || At.ContainsNaN()) return false;
	return FVector::Dist(Eye, At) <= SeenM;
}

double S47CameraKit::Held(const FVector& Eye, double Yaw, const FVector& At)
{
	return S47InvasionExtras::FlashDaze(FVector2D(Eye.X, Eye.Z), Yaw, FVector2D(At.X, At.Z));
}

S47CameraKit::EFlashChase S47CameraKit::FlashChase(FS47FieldChase& Chase, const FVector& Eye, const FVector& BodyAt, const FVector& Feet, bool bClear)
{
	if (!GivesAway(Eye, BodyAt, bClear)) return EFlashChase::None;
	// LOOP-R3C-20261116: already after the player: the flash shows it where they are now, nothing more (a new Spot put SignAt back to 0
	// at every flash, and MayTake never came)
	if (Chase.Know(Feet)) return EFlashChase::Known;
	// Tom: «øyeblikkelig oppdaget»: it has the player at once, whatever it was doing and whatever tonight's chase was (the flash is
	// the sign: the take still waits FS47FieldChase::TakeAfterSign, as every hunt does)
	Chase.SetAllowHunt(true);
	Chase.Spot(Feet, false);
	return Chase.Phase() == FS47FieldChase::EPhase::Hunt ? EFlashChase::Began : EFlashChase::None;
}

FString S47CameraKit::SeenThought(int32 Who)
{
	return Who == 2 ? FString(TEXT("The flash. It turned all of itself toward it. It knows where I am."))
		: Who == 1 ? FString(TEXT("The flash went off and it dropped flat. Now it is coming, fast."))
		: FString(TEXT("The flash. Every one of them looked at me at once."));
}

namespace S47CameraKitLocal
{
	TSharedPtr<FS47InvasionVoices>& Voices() { static TSharedPtr<FS47InvasionVoices> V; return V; }
	bool bVoicesTried = false;
	S47AlienAI::EKind KindOf(int32 Who) { return Who == 2 ? S47AlienAI::EKind::Tall : Who == 1 ? S47AlienAI::EKind::Pale : S47AlienAI::EKind::Small; }
	// LOOP-R10A: the first voice held back at the flash: whose, and until when (the game's clock); -1 none
	struct FHeld { int32 Who = -1; double Until = 0; };
	FHeld& Held() { static FHeld H; return H; }
	FS47InvasionVoices* VoicesFor(US47Main* M)
	{
		if (!Voices() && !bVoicesTried && M && M->Audio)
		{
			bVoicesTried = true;
			Voices() = MakeShared<FS47InvasionVoices>();
			if (!Voices()->Load(M->Audio.Get())) Voices().Reset();
		}
		return Voices().Get();
	}
	FVector EarOf(const US47Main* M, const FVector& Or) { return M && M->Player ? FVector(M->Player->Pos.X, M->Player->FloorY + 1.6, M->Player->Pos.Z) : Or; }
	// Where the held one's voice comes from now: the body out at the visit, or the nearest of the small ones
	TOptional<FVector> MouthOf(US47Main* M, int32 Who)
	{
		if (!M || !M->Freeform) return {};
		if (Who != 0) { const auto& Site = M->Freeform->FarmSite; if (Site && Site->VisitKind() == Who) if (const TOptional<FVector> E = Site->VisitBodyEye()) return *E; return {}; }
		const auto G = M->Night ? M->Night->Glimpses : TSharedPtr<FS47Glimpses>();
		if (!G) return {};
		const FVector Ear = EarOf(M, FVector::ZeroVector);
		TOptional<FVector> Best; double BestD = 1e9;
		for (const auto& I : G->Individuals()) { const double D = FVector::Dist(I.Eye, Ear); if (D < BestD) { BestD = D; Best = I.Eye; } }
		return Best;
	}
}

double S47CameraKit::LookAt(double Yaw, const FVector& Ear, const FVector& From)
{
	const FVector2D Ahead(-FMath::Sin(Yaw), -FMath::Cos(Yaw)), To(From.X - Ear.X, From.Z - Ear.Z);
	const double D = To.Size();
	return D > .01 ? FMath::Clamp(FVector2D::DotProduct(Ahead, To / D), 0., 1.) : 1.;
}

bool S47CameraKit::FirstVoiceMay(double Dist, double Look)
{
	return S47InvasionVoice::FreeformFirstMay(Dist, Look) && Dist < S47InvasionVoice::VoiceReach;
}

void S47CameraKit::ForgetFirstVoice() { S47CameraKitLocal::Held() = {}; }
int32 S47CameraKit::FirstHeldWho() { return S47CameraKitLocal::Held().Who; }

bool S47CameraKit::HoldFirst(bool bFirstHad, int32 Who, double Clock)
{
	if (bFirstHad) return false;
	S47CameraKitLocal::Held() = { Who, Clock + FirstWaitSeconds };
	return true;
}

S47CameraKit::EFirst S47CameraKit::FirstStep(double Clock, bool bMayNow, const TOptional<FVector>& Mouth, const FVector& Ear, double Yaw, double& OutDist, double& OutLook)
{
	S47CameraKitLocal::FHeld& H = S47CameraKitLocal::Held();
	if (H.Who < 0) return EFirst::None;
	if (Clock > H.Until) { H.Who = -1; return EFirst::Lapse; }
	if (!bMayNow || !Mouth) return EFirst::Wait;
	OutDist = FVector::Dist(*Mouth, Ear); OutLook = LookAt(Yaw, Ear, *Mouth);
	if (!FirstVoiceMay(OutDist, OutLook)) return EFirst::Wait;
	H.Who = -1;
	return EFirst::Say;
}

void S47CameraKit::StepFirstVoice(US47Main* M, bool bMayNow)
{
	namespace L = S47CameraKitLocal;
	const int32 Who = L::Held().Who;
	if (Who < 0) return;
	if (!M || !M->IsFreeform() || !M->Freeform || !M->Player || !M->Audio) { ForgetFirstVoice(); return; }
	const bool bMay = bMayNow && !(M->Freeform->Taken && M->Freeform->Taken->Busy());
	const TOptional<FVector> Mouth = bMay ? L::MouthOf(M, Who) : TOptional<FVector>();
	const FVector Ear = L::EarOf(M, Mouth.Get(FVector::ZeroVector));
	double Dist = 0, Look = 0;
	const EFirst Got = FirstStep(M->Freeform->Clock(), bMay, Mouth, Ear, M->Player->Yaw, Dist, Look);
	if (Got == EFirst::Lapse) { UE_LOG(LogS47CameraKit, Display, TEXT("S47: camera flash: the held first voice lapsed (kind %d never behind the player in time); the next encounter is the first"), Who); }
	if (Got != EFirst::Say) return;
	FS47InvasionVoices* V = L::VoicesFor(M);
	const bool bSaid = V && V->Say(L::KindOf(Who), S47InvasionVoice::EEvent::Notice, *Mouth, Ear, FPlatformTime::Seconds(), 4700 + Who, S47InvasionVoice::FreeformScale);
	if (!bSaid) M->Audio->Sfx(TEXT("alienRadio"), FS47Sound{ .Gain = .45f, .Rate = Who == 2 ? .7f : Who == 0 ? 1.35f : 1.f, .At = *Mouth });
	M->Freeform->DiscoveredSaid.Add(FirstVoiceKey);
	UE_LOG(LogS47CameraKit, Display, TEXT("S47: camera flash: the first voice of the game, kind %d, from behind: dist %.1f m, look %.2f%s"), Who, Dist, Look, bSaid ? TEXT("") : TEXT(" (the radio noise: no staged takes)"));
	M->RequestAutosave();
}

void S47CameraKit::Voice(US47Main* M, int32 Who, const FVector& At)
{
	namespace L = S47CameraKitLocal;
	if (!M || !M->Audio) return;
	L::VoicesFor(M);
	// LOOP-R10A (3): the game's first voice is never this one, in front at the flash: held until it is behind (StepFirstVoice)
	if (M->IsFreeform() && M->Freeform && HoldFirst(M->Freeform->Discovered(FirstVoiceKey), Who, M->Freeform->Clock()))
	{
		UE_LOG(LogS47CameraKit, Display, TEXT("S47: camera flash: the first voice of the game is held back (kind %d, in front at the flash)"), Who);
		return;
	}
	const FVector Ear = L::EarOf(M, At);
	// its own voice at full level (no Freeform sparing here: this is the moment it has you); without the staged takes, the radio noise
	const bool bSaid = L::Voices() && L::Voices()->Say(L::KindOf(Who), S47InvasionVoice::EEvent::Notice, At, Ear, FPlatformTime::Seconds(), 4700 + Who, 1.0);
	if (!bSaid) M->Audio->Sfx(TEXT("alienRadio"), FS47Sound{ .Gain = .7f, .Rate = Who == 2 ? .7f : Who == 0 ? 1.35f : 1.f, .At = At });
}

// FS47FarmSite's part (S47FarmSite.h): the body out at tonight's visit sees the flash
bool FS47FarmSite::FlashSeen(const FVector& Eye, double Yaw)
{
	if (!M || !M->Player || (Visit != 2 && Visit != 3)) return false;
	const FVector Feet(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z);
	UWorld* W = M->Web ? M->Web->GetWorld() : nullptr;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(S47FlashSeen), true);
	Q.AddIgnoredActor(M->Player);
	if (VisitBody) for (const auto& Part : VisitBody->All) if (auto* C = Part.Get()) Q.AddIgnoredComponent(C);
	const auto Clear = [W, &Q](const FVector& A, const FVector& B)
	{
		FHitResult Hit;
		return !W || !W->LineTraceSingleByChannel(Hit, S47Three::ToUE(A), S47Three::ToUE(B), ECC_Visibility, Q);
	};
	const int32 Night = FS47FreeformSession::NightOf(M->Freeform->Clock());
	bool bSeen = false; FVector SeenAt = Feet;
	if (VisitWho == 0)
	{
		// the small ones: any of them with a line to the lens
		const auto G = M->Night ? M->Night->Glimpses : TSharedPtr<FS47Glimpses>();
		if (!G) return false;
		for (const auto& I : G->Individuals()) if (S47CameraKit::GivesAway(Eye, I.Eye, Clear(I.Eye, Eye))) { bSeen = true; SeenAt = I.Pos; break; }
		if (!bSeen) return false;
		// LOOP-R3C-20261116: already hunting: they only learn where the player is now (a loud thing at the feet their brains hear,
		// FS47RoswellGroup reads S47Noise); no new hunt, no new words or voice
		if (bSmallHunting) { S47Noise::Make(Feet, 2.0, TEXT("flash"), true); return true; }
		const auto& T = FS47FieldChase::Temper(0);
		G->DevMode(FS47RoswellBrain::EMode::Hunt, T.SearchSeconds, T.SearchRadius);
		Visit = 3; VisitPatience = FMath::Max(VisitPatience, 60.); bSmallHunting = true; bSmallSearchSaid = bSmallGaveUp = false;
		ChaseSignAge = 0;
	}
	else
	{
		const TOptional<FVector> BodyEye = VisitBodyEye();
		if (!BodyEye) return false;
		const S47CameraKit::EFlashChase Got = S47CameraKit::FlashChase(Chase, Eye, *BodyEye, Feet, Clear(*BodyEye, Eye));
		if (Got == S47CameraKit::EFlashChase::None) return false;
		// LOOP-R3C-20261116: a hunt already on only learns the place (FlashChase): no freeze, no voice, no words again
		if (Got == S47CameraKit::EFlashChase::Known) return true;
		bSeen = true; SeenAt = BodyAt; Visit = 3;
		// one in the flash's cone is held by it a moment before it comes (INVASION's cone); once a visit
		const double Hold = bFlashHeld ? 0. : S47CameraKit::Held(Eye, Yaw, BodyAt);
		// (ALIEN-OWNER-20261123: the Tall One's freeze is its owner's, FS47TallOne::Hold; the Pale One's hold its owner's, FS47PaleOne::Hold,
		// which lets it go again: the site's own FreezeLeft never ran out for the low one, and its attention stood still for the visit)
		if (Hold > 0) { if (TallOwned()) Tall.Hold(Hold); else if (PaleOwned()) Pale.Hold(Hold); else FreezeLeft = FMath::Max(FreezeLeft, Hold); bFlashHeld = true; }
	}
	ChaseNight = Night; ChaseSaidAt = VisitAge; M->RequestAutosave();
	UE_LOG(LogS47CameraKit, Display, TEXT("S47: camera flash: kind %d saw it %.0f m off and hunts (night %d)"), VisitWho, FVector::Dist(Eye, SeenAt), Night);
	S47CameraKit::Voice(M, VisitWho, SeenAt + FVector(0, VisitWho == 2 ? 2.2 : 1.0, 0));
	if (M->UI) M->UI->Thought(S47CameraKit::SeenThought(VisitWho), 4.5f);
	if (M->Night && M->Night->Flashlight && !(M->Flow && M->Flow->bCalmFlash)) M->Night->Flashlight->FlickerOut(.5);
	return true;
}

// ---------- in the game ----------

bool S47CameraKit::HasLens(const US47Main* M) { return M && M->IsFreeform() && M->Freeform && M->Freeform->HasKit(ZoomLensId); }
bool S47CameraKit::HasFlash(const US47Main* M) { return M && M->IsFreeform() && M->Freeform && M->Freeform->HasKit(FlashId); }

bool S47CameraKit::ToggleFlash(US47Main* M)
{
	US47FieldCamera* F = M ? M->FieldCamera.Get() : nullptr;
	if (!F || !F->bRaised || !HasFlash(M)) return false;
	F->bFlashOn = !F->bFlashOn;
	M->Freeform->bFlashArmed = F->bFlashOn;
	if (M->Audio) M->Audio->Sfx(TEXT("click"), FS47Sound{ .Gain = .4f, .Rate = F->bFlashOn ? 1.5f : 1.1f });
	// charging: the thin rising whine of a 1986 flash unit
	if (F->bFlashOn && M->Audio) M->Audio->Beep(3400.f, .5f, .015f, 0.f, TEXT("sine"));
	// LOOP-R2A-20261116: the first time it is armed it says how far the light carries (once in a game: DiscoveredSaid "flash")
	const bool bFirst = F->bFlashOn && !M->Freeform->DiscoveredSaid.Contains(TEXT("flash"));
	if (bFirst) M->Freeform->DiscoveredSaid.Add(TEXT("flash"));
	if (M->UI) M->UI->Toast(bFirst ? FString(FirstArmLine()) : F->bFlashOn ? FString(TEXT("Flash armed. It will light the frame, and anything out there will see it.")) : FString(TEXT("Flash off.")), bFirst ? 6.f : 3.f);
	UE_LOG(LogS47CameraKit, Display, TEXT("S47: camera flash %s"), F->bFlashOn ? TEXT("armed") : TEXT("off"));
	M->RequestAutosave();
	return true;
}

void S47CameraKit::Fired(US47Main* M)
{
	US47FieldCamera* F = M ? M->FieldCamera.Get() : nullptr;
	if (!F || !M->Player) return;
	if (M->Audio) { M->Audio->Sfx(TEXT("click"), FS47Sound{ .Gain = .55f, .Rate = 1.3f }); M->Audio->Beep(2600.f, .22f, .025f, 0.f, TEXT("sine")); }
	const FVector Eye = S47Three::ToThree(F->PhotoLoc);
	const double Yaw = M->Player->Yaw;
	bool bSeen = false;
	if (M->IsFreeform() && M->Freeform && M->Freeform->FarmSite) bSeen = M->Freeform->FarmSite->FlashSeen(Eye, Yaw);
	// PLAN-CHECK-1 (UKESAKER patch 4): the week case's searcher hears the flash, and caught in the frame it is the better find
	if (!bSeen && M->IsFreeform() && M->Freeform && M->Freeform->WeekCase) bSeen = M->Freeform->WeekCase->FlashSeen(Eye, Yaw);
	UE_LOG(LogS47CameraKit, Display, TEXT("S47: camera flash fired at %.1f %.1f %.1f: %s"), Eye.X, Eye.Y, Eye.Z, bSeen ? TEXT("seen") : TEXT("nobody saw it"));
}

FString S47CameraKit::ViewfinderLine(const US47Main* M)
{
	TArray<FString> Parts;
	const US47FieldCamera* F = M ? M->FieldCamera.Get() : nullptr;
	if (HasLens(M)) Parts.Add(FString::Printf(TEXT("%d MM"), FocalMm(F ? F->Zoom : 1.0)));
	if (HasFlash(M)) Parts.Add(F && F->bFlashOn ? FString(TEXT("FLASH ON")) : FString(TEXT("FLASH OFF")));
	return FString::Join(Parts, TEXT(" / "));
}

TArray<TPair<FString, FString>> S47CameraKit::KitLines(const US47Main* M)
{
	TArray<TPair<FString, FString>> Out;
	if (HasLens(M)) Out.Add({ ZoomLensId, TEXT("On the camera, 50 to 135 mm") });
	const US47FieldCamera* F = M ? M->FieldCamera.Get() : nullptr;
	if (HasFlash(M)) Out.Add({ FlashId, F && F->bFlashOn ? FString(TEXT("Armed")) : FString(TEXT("Off")) });
	return Out;
}

// ---------- self-test ----------

bool S47CameraKit::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool B, const FString& What) { bOk &= B; Lines.Add(FString::Printf(TEXT("%s camera kit: %s"), B ? TEXT("PASS") : TEXT("FAIL"), *What)); };
	// the zoom's limits
	{
		const double Std = US47FieldCamera::PHOTO_FOV;
		const double Long = LensFov(Std, MaxZoom), Over = LensFov(Std, 9), Under = LensFov(Std, .2);
		Check(FMath::IsNearlyEqual(LensFov(Std, 1), Std) && Long < Std / 2.4 && Long > Std / 3.2 && FMath::IsNearlyEqual(Over, Long) && FMath::IsNearlyEqual(Under, Std),
			FString::Printf(TEXT("the field narrows from %.1f to %.1f degrees and no further either way"), Std, Long));
		Check(ClampZoom(2, false) == 1 && ClampZoom(9, true) == MaxZoom && ClampZoom(.5, true) == 1 && FocalMm(1) == 50 && FocalMm(MaxZoom) == 135, TEXT("without the lens 50 mm only; with it 50 to 135 mm"));
		double Set = 1, Z = 1;
		for (int32 I = 0; I < 120; ++I) Z = StepZoom(Z, Set, true, 0, true, 1. / 60);
		const double Held = Z;
		for (int32 I = 0; I < 120; ++I) Z = StepZoom(Z, Set, false, 0, true, 1. / 60);
		const double Let = Z;
		Z = StepZoom(Z, Set, false, 1, true, 1. / 60); for (int32 I = 0; I < 120; ++I) Z = StepZoom(Z, Set, false, 0, true, 1. / 60);
		const double Wheeled = Z;
		for (int32 I = 0; I < 10; ++I) Z = StepZoom(Z, Set, false, 1, true, 1. / 60);
		double NoSet = 2; const double NoLens = StepZoom(2, NoSet, true, 1, false, 1. / 60);
		Check(Held == MaxZoom && Let == 1 && Wheeled > 1.2 && Wheeled < MaxZoom && Set == MaxZoom && NoLens == 1 && NoSet == 1,
			FString::Printf(TEXT("held: full length; let go: back; the wheel steps (%.2f) up to 135 mm; no lens, no zoom"), Wheeled));
		Check(TurnScale(1) == 1 && TurnScale(MaxZoom) < .5 && TurnScale(MaxZoom) > .3 && Shake(1, 3, 0).IsZero() && Shake(MaxZoom, 3, 0).Size() > 0 && Shake(MaxZoom, 3, 0).Size() < .2,
			TEXT("through the long lens the aim is slower and shakes a little (under a fifth of a degree)"));
		Check(Reach(1) == 1 && FMath::IsNearlyEqual(Reach(MaxZoom), 2.7) && FMath::IsNearlyEqual(120 * Reach(MaxZoom), 324.), TEXT("the album names things up to 324 m off at full length (120 m without)"));
		// grading: the Director's quality is the subject's height in the frame (FS47FreeformDirector::TagPhoto): a figure 1.2 m tall 60 m
		// off is just under the legible size through the standard lens and clearly over it at 135 mm
		const auto SizeAt = [Std](double Fov, double H, double D) { return H / D / (2 * FMath::Tan(FMath::DegreesToRadians(Fov) / 2)); };
		const double Plain = SizeAt(Std, 1.2, 60), Long135 = SizeAt(LensFov(Std, MaxZoom), 1.2, 60);
		Check(Plain < .025 && Long135 > .025 && FMath::IsNearlyEqual(Long135 / Plain, MaxZoom, .01), FString::Printf(TEXT("a figure 60 m off grades %.3f plain and %.3f through the lens (legible from .025)"), Plain, Long135));
	}
	// the flash's light and its rule
	{
		Check(DarkThreshold(false, false) == 15 && DarkThreshold(true, false) == 8 && DarkThreshold(true, true) < 8 && DarkThreshold(false, true) < 8, TEXT("a flash-lit print reads in the dark at a lower mean"));
		Check(FlashCandela >= 30000 && FlashLightM >= 10 && FlashLightM <= 25 && FlashScreenSeconds < .3, TEXT("the flash is a short strong light reaching about 16 m"));
		US47FieldCamera* F = NewObject<US47FieldCamera>();
		Check(F->LensFov() == US47FieldCamera::PHOTO_FOV && !F->bFlashOn && !F->bLastFlash, TEXT("a camera comes with the standard lens and the flash off"));
		F->Zoom = MaxZoom; F->PhotoLoc = S47Three::ToUE(0, 1.6, 0); F->PhotoRot = S47Three::CameraRotation(0, 0, 0);
		const FS47Projection P = F->Project(FVector(.4, 1.6, -10));
		F->Zoom = 1; const FS47Projection Q = F->Project(FVector(.4, 1.6, -10));
		Check(P.bFront && Q.bFront && FMath::IsNearlyEqual(P.U - .5, (Q.U - .5) * MaxZoom, 1e-4), TEXT("the photograph's projection follows the lens (things off the middle move out 2.7 times)"));
		F->FlashScreen = 1; F->StepFlash(.09); const double Half = F->FlashScreen; F->StepFlash(1);
		Check(Half > 0 && Half < 1 && F->FlashScreen == 0, TEXT("the flash's moment on screen dies away within a fifth of a second"));
	}
	// the flash and them: near with a line, it hunts; far, or behind a wall, nothing comes of it
	{
		const FVector Eye(0, 1.6, 0), Feet(0, 0, 0);
		FS47FieldChase Near; Near.Reset(1, FVector(5, 0, 5)); Near.SetAllowHunt(false); // (tonight's chase already spent)
		const bool bNear = FlashChase(Near, Eye, FVector(0, .6, -30), Feet, true) == EFlashChase::Began;
		FS47FieldChase Far; Far.Reset(2, FVector(5, 0, 5));
		const bool bFar = FlashChase(Far, Eye, FVector(0, 1.9, -95), Feet, true) != EFlashChase::None;
		FS47FieldChase Walled; Walled.Reset(2, FVector(5, 0, 5));
		const bool bWalled = FlashChase(Walled, Eye, FVector(0, 1.9, -12), Feet, false) != EFlashChase::None;
		Check(bNear && Near.Phase() == FS47FieldChase::EPhase::Hunt && Near.Hunted() && FVector::Dist(Near.LastKnown(), Feet) < .01 && !Near.MayTake(),
			TEXT("a flash 30 m from the low one: it has the player at once and hunts, even on a night whose chase was spent; no take before the sign's seconds"));
		Check(!bFar && Far.Phase() == FS47FieldChase::EPhase::Unaware && !bWalled && Walled.Phase() == FS47FieldChase::EPhase::Unaware,
			TEXT("95 m off, or with a wall between: the flash gives nothing away"));
		// LOOP-R3C-20261116: a second flash in the hunt only moves where it goes; the sign's clock runs on and the take comes
		{
			FS47FieldChase H; H.Reset(1, FVector(5, 0, 5));
			const bool bFirst = FlashChase(H, Eye, FVector(0, .6, -30), Feet, true) == EFlashChase::Began;
			for (int32 I = 0; I < 120; ++I) H.Step(1. / 60, true, {}, FS47FieldChase::EBy::Sight, Feet, FVector(0, 0, -20));
			const double Before = H.SignAge();
			const FVector Moved(3, 0, 1);
			const EFlashChase Again = FlashChase(H, Eye, FVector(0, .6, -30), Moved, true);
			const double After = H.SignAge();
			for (int32 I = 0; I < 70; ++I) H.Step(1. / 60, true, {}, FS47FieldChase::EBy::Sight, Moved, FVector(0, 0, -20));
			Check(bFirst && Again == EFlashChase::Known && FMath::IsNearlyEqual(Before, After) && FVector::Dist(H.LastKnown(), Moved) < .01 && H.MayTake(),
				FString::Printf(TEXT("a flash during the hunt only tells it where (sign %.1f s kept, take after %.1f s)"), After, H.SignAge()));
			FS47FieldChase U; U.Reset(2, FVector(5, 0, 5));
			Check(!U.Know(Feet) && U.Phase() == FS47FieldChase::EPhase::Unaware, TEXT("with no chase on, knowing where is no hunt (the flash's Spot starts it)"));
		}
		Check(Held(Eye, 0, FVector(0, 0, -8)) > 0 && Held(Eye, 0, FVector(0, 0, 8)) == 0 && Held(Eye, 0, FVector(0, 0, -40)) == 0, TEXT("one in the flash's cone close by is held a moment (INVASION's cone); behind or far, not"));
		Check(!SeenThought(0).IsEmpty() && SeenThought(1) != SeenThought(2), TEXT("each kind has its own thought when it sees the flash"));
		// LOOP-R10A (3): a new game's first encounter, through the rule Voice and StepFirstVoice ask (HoldFirst, FirstStep). The flash is
		// seen by the tall one 10 m in front: held. The player turns and runs, it comes on slower, a panel open a while (held still);
		// the voice comes the first step it is fifteen metres off and out of sight. A second hold lets its time go by: it lapses.
		{
			ForgetFirstVoice();
			const double Clock0 = 2 * 86400. + 26 * 3600.;
			FVector Me(0, 0, 0), It(0, 1.9, -10); double Yaw = 0;
			const FVector Ear0(0, 1.6, 0);
			const bool bHeldOnce = HoldFirst(false, 2, Clock0) && FirstHeldWho() == 2 && !HoldFirst(true, 1, Clock0) && FirstHeldWho() == 2;
			double D0 = 0, L0 = 0;
			bool bFront = FirstStep(Clock0, true, It, Ear0, Yaw, D0, L0) == EFirst::Wait && L0 > .99;
			double SaidDist = -1, SaidLook = -1; int32 Steps = 0; bool bModalWaits = true;
			Yaw = PI;
			for (int32 I = 0; I < 300 && SaidDist < 0; ++I, ++Steps)
			{
				Me.Z += .3; It.Z += .2; // (the player 3 m/s, it 2 m/s, a tenth of a second a step; the clock at the night's rate)
				const FVector Ear(Me.X, 1.6, Me.Z);
				const bool bModal = I >= 20 && I < 60;
				double D = 0, Lk = 0;
				const EFirst Got = FirstStep(Clock0 + I * 1.5, !bModal, It, Ear, Yaw, D, Lk);
				if (bModal) bModalWaits &= Got == EFirst::Wait;
				if (Got == EFirst::Say) { SaidDist = D; SaidLook = Lk; }
			}
			const bool bOver = FirstHeldWho() < 0;
			HoldFirst(false, 0, Clock0);
			double Dx = 0, Lx = 0;
			const bool bLapse = FirstStep(Clock0 + FirstWaitSeconds - 1, true, TOptional<FVector>(), Ear0, 0, Dx, Lx) == EFirst::Wait
				&& FirstStep(Clock0 + FirstWaitSeconds + 1, true, FVector(0, 1.6, 30), Ear0, 0, Dx, Lx) == EFirst::Lapse && FirstHeldWho() < 0;
			const bool bSide = !FirstVoiceMay(20, LookAt(0, Ear0, FVector(14, 1.6, -14))) && FirstVoiceMay(20, LookAt(0, Ear0, FVector(20, 1.6, 0))) && !FirstVoiceMay(60, 0);
			FS47FreeformSession New(nullptr); New.Begin(nullptr);
			const bool bNew = !New.Discovered(FirstVoiceKey);
			New.DiscoveredSaid.Add(FirstVoiceKey); New.DiscoveredSaid.Add(FlashId);
			FS47FreeformSession Loaded(nullptr); Loaded.Begin(S47J::Read(S47J::Write(New.Save())));
			HoldFirst(false, 1, Clock0); FS47FreeformSession Fresh(nullptr); Fresh.Begin(nullptr);
			const bool bForgot = FirstHeldWho() < 0;
			bFront &= bHeldOnce && bModalWaits && bOver && bLapse && bForgot && Loaded.Discovered(FlashId);
			Check(bFront && SaidDist >= 15 && SaidLook < .2 && bSide && bNew && Loaded.Discovered(FirstVoiceKey),
				FString::Printf(TEXT("LOOP-R10A: a new game's first voice is not the flash's in front; it comes from behind, dist %.1f m, look %.2f (%.1f s after), never while a panel is open, 45 degrees ahead or past its reach; unmet in %.0f game minutes it lapses; a new game forgets it; once a game, and the flash's first tip, across a Continue"), SaidDist, SaidLook, Steps * .1, FirstWaitSeconds / 60.));
		}
	}
	// buying and delivery: the lens on the catalog with its wait, the flash over the counter; old saves load
	{
		const bool bLine = FS47Mail::Catalog().ContainsByPredicate([](const FS47Mail::FLine& L) { return FCString::Strcmp(L.Id, TEXT("kit:zoom_lens")) == 0 && L.Price < FS47Openings::Def(TEXT("zoom_lens"))->Price; });
		Check(bLine && FS47Openings::ByMail(ZoomLensId) && FS47Mail::SpecialRounds >= 1, TEXT("the lens is a special order on the catalog, cheaper than its list price, a round longer on the way"));
		FS47FreeformSession S(nullptr); S.Begin(nullptr);
		Check(S.KitWaits(ZoomLensId).IsEmpty() && S.KitWaits(FlashId).IsEmpty() && !S.HasKit(ZoomLensId), TEXT("both are on offer from the first day"));
		Check(!S.BuyKit(FlashId) && !S.HasKit(FlashId), TEXT("OPS does not sell the flash"));
		const int32 Cash = S.Budget();
		Check(S.BuyKitAtCounter(FlashId) && S.HasKit(FlashId) && S.Budget() == Cash - FS47Openings::Def(FlashId)->Price && !S.BuyKitAtCounter(FlashId), TEXT("the flash is paid over the film counter, once, and in hand"));
		Check(!S.BuyKitAtCounter(ZoomLensId) && S.ReceiveKit(ZoomLensId) && S.HasKit(ZoomLensId) && !S.ReceiveKit(ZoomLensId), TEXT("the lens is not a counter sale; it comes in the parcel and is signed for once"));
		FS47FreeformSession Poor(nullptr); Poor.Begin(nullptr); Poor.Spend(Poor.Budget() - 3);
		Check(!Poor.BuyKitAtCounter(FlashId) && !Poor.HasKit(FlashId) && Poor.Budget() == 3, TEXT("without the money, no flash"));
		S.bFlashArmed = true;
		FS47FreeformSession Again(nullptr); Again.Begin(S47J::Read(S47J::Write(S.Save())));
		Check(Again.HasKit(ZoomLensId) && Again.HasKit(FlashId) && Again.bFlashArmed, TEXT("the lens, the flash and the flash armed survive a Continue"));
		auto Old = S.Save(); Old->RemoveField(TEXT("camFlash")); S47J::Set(Old, TEXT("kit"), TArray<FString>{ TEXT("cot") });
		FS47FreeformSession Older(nullptr); Older.Begin(Old);
		Check(Older.HasKit(TEXT("cot")) && !Older.HasKit(ZoomLensId) && !Older.HasKit(FlashId) && !Older.bFlashArmed, TEXT("an older save without them loads: neither in hand, the flash off"));
		auto Odd = S.Save(); S47J::Set(Odd, TEXT("kit"), TArray<FString>{ TEXT("cot") });
		FS47FreeformSession Stray(nullptr); Stray.Begin(Odd);
		Check(!Stray.bFlashArmed, TEXT("a flash armed in a save without the flash in hand stays off"));
		S.Stop(); Poor.Stop(); Again.Stop(); Older.Stop(); Stray.Stop();
	}
	return bOk;
}
