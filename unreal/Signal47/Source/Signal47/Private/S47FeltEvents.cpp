// FELT-EVENTS-20261204: see S47FeltEvents.h.
#include "S47FeltEvents.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Main.h"
#include "S47Omen.h"
#include "S47RoomLights.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Gaze.h"
#include "S47HeldView.h"
#include "S47Night.h"
#include "S47SaroLocks.h"
#include "S47Seen.h"
#include "S47DoorLoop.h"
#include "S47Hide.h"
#include "S47Stress.h"
#include "S47Taken.h"
#include "S47World.h"
#include "Components/PointLightComponent.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Felt, Log, All);

namespace S47FeltLocal
{
	TAutoConsoleVariable<int32> CvFelt(TEXT("s47.events.Felt"), 1,
		TEXT("FELT-EVENTS-20261204 (blind critic d254, «felt, not fired»): SARO's scene events made noticeable. dusk_orb: the low lights nearer, ")
		TEXT("higher in the view, bigger and brighter, the yard lamps near one flicker for a few seconds as it comes, the toast says where the camera is; roof_steps: the ")
		TEXT("steps over the player, louder, dust from the roof, the nearest lamp swings (indoors the room's light jumps); the lamp cutting out puts ")
		TEXT("the near room or yard lamp out for a few seconds; the crickets stopping is a total silence of 20 s; observer: a figure at the edge of a ")
		TEXT("yard lamp's light 40-60 m off, never near before night 5 and 22:00. 0: exactly as before."));

	TAutoConsoleVariable<int32> CvFeltOut(TEXT("s47.events.FeltOut"), 1,
		TEXT("FELT-OUT-20261204 (N-04, the d255 critic: the small outdoor events fired unnoticed): the service door opens only within 60 m ")
		TEXT("or in sight (120 m), with a creak; the radio crackle on the carried set holds the set up in the picture with its receive lamp lit, ")
		TEXT("louder and twice; the crickets stop only on foot outdoors, to nothing at once for 20 s; the lamp cutting out with no yard lamp near ")
		TEXT("puts the flashlight out for 1.6 s. Each watched (S47Gaze, felt:<id>). 0: exactly as before."));

	enum class EOut : uint8 { Door, Walkie, Torch };
	struct FOutWatch { FString Id, How; EOut Kind = EOut::Door; double Start = 0; FVector At = FVector::ZeroVector; bool bCab = false; };

	enum class EFx : uint8 { Out, Swing };
	struct FLampFx { FVector At = FVector::ZeroVector; double Start = 0, Secs = 0, Deg = 0; EFx Kind = EFx::Out; };
	struct FPass { FVector At = FVector::ZeroVector, BornAt = FVector::ZeroVector; double Until = 0, Born = 0; };
	constexpr double PassFlickerSecs = 8, PassMoveM = 15; // a light flickers the lamps for its first seconds near them, again once it has moved on
	struct FRoomFx { FString Room; double Start = 0, Secs = 0; bool bJump = false, bDark = false; int32 Serial = -1; }; // Serial: the room's SetDark count after our last call
	struct FState
	{
		double Now = 0, LampAt = -1e9, HushAt = -1e9;
		double HushUntil = -1; // our held silence ends (S.Now): Release lets it go
		int32 GustHushNight = MIN_int32; // the night an ordinary gust last got the full silence (once a night)
		bool bCalm = false;
		TArray<FLampFx> Lamps;
		TArray<FPass> Pass;
		TArray<FRoomFx> Rooms;
		// FELT-OUT-20261204
		TArray<FOutWatch> Watches;
		double TorchStart = -1, WalkieStart = -1;
		bool bHushOut = false; // HushUntil is night_hush's (PlayOut), not the omen's
		TWeakObjectPtr<UPointLightComponent> WalkieLamp;
		bool Any() const { return Lamps.Num() > 0 || Pass.Num() > 0 || Rooms.Num() > 0; }
	};
	FState& G() { static FState S; return S; }
	uint32 SeedOf(const FVector& P) { return uint32(FMath::RoundToInt(P.X * 10)) * 73856093u ^ uint32(FMath::RoundToInt(P.Z * 10)) * 19349663u ^ uint32(FMath::RoundToInt(P.Y * 10)) * 83492791u; }
	double Hash01(uint32 X) { X ^= X >> 16; X *= 0x7feb352du; X ^= X >> 15; X *= 0x846ca68bu; X ^= X >> 16; return double(X & 0xffffff) / double(0x1000000); }
	double Level2D(const FVector& A, const FVector& B) { return FVector2D::Distance(FVector2D(A.X, A.Z), FVector2D(B.X, B.Z)); }
}

bool S47FeltEvents::On() { return S47FeltLocal::CvFelt.GetValueOnGameThread() != 0; }
bool S47FeltEvents::OutOn() { return S47FeltLocal::CvFeltOut.GetValueOnGameThread() != 0; }

// ---------- FELT-OUT: the pure rules ----------

bool S47FeltEvents::DoorMayOpen(bool bShut, double DistM, bool bInView)
{
	if (!bShut || !FMath::IsFinite(DistM) || DistM < 0) return false;
	return DistM <= DoorHeardM || (bInView && DistM <= DoorSeenM);
}

bool S47FeltEvents::CrackleMay(bool bNearRack, bool bCarried, bool bDriving) { return bNearRack || (bCarried && !bDriving); }

bool S47FeltEvents::TorchOutFair(bool bHunted, bool bChased, bool bHidden) { return !bHunted && !bChased && !bHidden; }

bool S47FeltEvents::HushHeard(bool bOutdoors, bool bDriving) { return bOutdoors && !bDriving; }

float S47FeltEvents::WalkieLampLevel(double T, double Secs, bool bCalm)
{
	if (!FMath::IsFinite(T) || T < 0 || Secs <= 0 || T >= Secs) return 0.f;
	const double Fade = FMath::Clamp((Secs - T) / .5, 0., 1.);
	if (bCalm) return float(.8 * Fade);
	// the two crackles (at 0 and 0.9 s): the lamp stutters with each for a third of a second, then holds
	const auto Stutter = [](double U) { return U >= 0 && U < .35 ? (FMath::Fmod(U, .09) < .05 ? 1. : .35) : -1.; };
	double K = Stutter(T);
	if (K < 0) K = Stutter(T - .9);
	if (K < 0) K = .85;
	return float(K * Fade);
}

namespace S47FeltLocal
{
	bool OutdoorsNow(US47Main* M) { return M && M->Freeform && M->Freeform->Taken && !M->Freeform->Taken->Indoors(); }
	bool DrivingNow(US47Main* M) { return M && M->World && M->World->bDriving; }
	// REVIEW N-04: no unfair darkness: something hunting (the carried set's own reading), the door loop's chase, a taking under way,
	// or the player hidden (SARO's places, or the farm's: the strain's hidden share)
	bool TorchFairNow(US47Main* M)
	{
		if (!M) return false;
		const FS47FreeformSession* F = M->Freeform.Get();
		const bool bHunted = M->FieldRadio.IsValid() && M->FieldRadio->PresenceHunting();
		const bool bChased = F && ((F->DoorLoop.IsValid() && F->DoorLoop->Chasing()) || (F->Taken.IsValid() && F->Taken->Busy()));
		const bool bHidden = (F && F->Hide.IsValid() && F->Hide->Hidden()) || (M->Stress.IsValid() && M->Stress->Hidden() >= .5);
		return S47FeltEvents::TorchOutFair(bHunted, bChased, bHidden);
	}
	int32 NightNow(US47Main* M) { return M && M->Freeform ? FS47FreeformSession::NightOf(M->Freeform->Clock()) : 0; }
	FString PlaceNow(US47Main* M) { return M && M->Web ? M->Web->Area() : FString(); }
	const TCHAR* const ServiceDoorId = TEXT("doorEast");
	FVector DoorAt(US47Main* M, const FVector& Fallback)
	{
		if (M && M->Web) if (const FS47WebItem* D = M->Web->Item(ServiceDoorId)) return M->Web->ObjAt(D->Node).WorldPosition();
		return Fallback;
	}
	bool CarriedSetAway(US47Main* M, const FVector& PlayerAt, const FVector& Rack)
	{
		return M && M->FieldRadio && M->FieldRadio->Owned() && !M->FieldRadio->LeftOut() && Level2D(PlayerAt, Rack) > 22;
	}
	void BeginWatch(US47Main* M, EOut Kind, const FString& Id, const FString& How, const FVector& At)
	{
		FState& S = G();
		S.Watches.RemoveAll([&](const FOutWatch& W) { return W.Id == Id; });
		FOutWatch W; W.Id = Id; W.How = How; W.Kind = Kind; W.Start = S.Now; W.At = At; W.bCab = DrivingNow(M);
		S.Watches.Add(W);
		S47Gaze::Watch(TEXT("felt:") + Id, Kind == EOut::Door ? TEXT("door") : Kind == EOut::Walkie ? TEXT("set") : TEXT("lamp"), PlaceNow(M), NightNow(M));
	}
	S47Gaze::FSight SightOf(US47Main* M, const FOutWatch& W)
	{
		S47Gaze::FSight Sg;
		if (!M || !M->Player) return Sg;
		if (W.Kind == EOut::Door)
		{
			const FVector Ue = S47Three::ToUE(W.At);
			const AS47Web* Web = M->Web;
			Sg = S47Gaze::Sees(M->Player->EyeUE(), M->Player->ForwardUE(), TArrayView<const FVector>(&Ue, 1), S47Gaze::GlanceDeg, S47FeltEvents::DoorSeenM * 100.,
				[Web](const FVector& From, const FVector& To) { return S47Gaze::ClearTo(Web, From, To, TArrayView<UPrimitiveComponent* const>(), 120.); });
			Sg.Dist /= 100.;
			return Sg;
		}
		if (W.Kind == EOut::Walkie)
		{
			// the set held up on the left of the picture: what the eye has of it is where it is drawn, and only while it is drawn
			const bool bShown = M->FieldRadio && M->FieldRadio->UpInView() && S47HeldView::Resolve(S47HeldView::Gather(M)).bWalkie;
			const FS47Cam Cam = FS47Cam::Of(M->Player);
			const FVector At = S47HeldView::At(Cam, S47HeldView::EGear::Walkie, S47HeldView::ESlot::Left);
			Sg.OffDeg = S47Gaze::OffDeg(Cam.Pos, Cam.Forward, At); Sg.Dist = FVector::Dist(Cam.Pos, At);
			Sg.bInCone = bShown && Sg.OffDeg >= 0 && Sg.OffDeg <= S47Gaze::GlanceDeg; Sg.bClear = Sg.bInCone;
			return Sg;
		}
		// the flashlight: its beam is the middle of the picture while it is lit in the hand
		const bool bLit = M->Night && M->Night->Flashlight.IsValid() && M->Night->Flashlight->bOn && !DrivingNow(M);
		Sg.OffDeg = bLit ? 0. : -1.; Sg.Dist = bLit ? 3. : -1.; Sg.bInCone = Sg.bClear = bLit;
		return Sg;
	}
	void EndWatch(const FOutWatch& W)
	{
		const FString Key = TEXT("felt:") + W.Id;
		const S47Gaze::FWatcher* Wt = S47Gaze::Find(Key);
		const S47Gaze::EVerdict V = Wt ? Wt->Verdict() : S47Gaze::EVerdict::Missed;
		const double Secs = Wt ? Wt->Secs : 0.;
		UE_LOG(LogS47Felt, Display, TEXT("S47: felt %s out: %s, %s (%s %.1fs)"), *W.Id, *W.How, W.Kind == EOut::Torch ? TEXT("in the hand") : TEXT("heard"), S47Gaze::VerdictName(V), Secs);
		S47Gaze::Close(Key);
	}
	void ReleaseFelt(US47Main* M);
	void ReleaseOut(US47Main* M, bool bQuiet = false)
	{
		FState& S = G();
		if (S.TorchStart >= 0 && M && M->Night && M->Night->Flashlight.IsValid()) M->Night->Flashlight->Sag(0, TEXT("felt_out"));
		S.TorchStart = -1;
		if (UPointLightComponent* L = S.WalkieLamp.Get()) { L->SetIntensity(0.f); L->SetVisibility(false); }
		S.WalkieStart = -1;
		if (S.bHushOut)
		{
			if (S.HushUntil > S.Now && M && IsValid(M->Audio) && M->Audio->Night.IsValid()) M->Audio->Night->Hush(0, 1, .3, .3);
			S.HushUntil = -1; S.bHushOut = false;
		}
		for (const FOutWatch& W : S.Watches) { if (bQuiet) S47Gaze::ClosePrefix(*(FString(TEXT("felt:")) + W.Id), true); else EndWatch(W); }
		S.Watches.Reset();
	}
	void WalkieLampHide()
	{
		FState& S = G();
		if (UPointLightComponent* L = S.WalkieLamp.Get()) { L->SetIntensity(0.f); L->SetVisibility(false); }
		S.WalkieStart = -1;
	}
	void StepOut(US47Main* M, double Dt)
	{
		FState& S = G();
		if (S.bHushOut && S.HushUntil <= S.Now) { S.bHushOut = false; S.HushUntil = -1; }
		// the walkie's receive lamp, at the held set while it is drawn
		if (S.WalkieStart >= 0)
		{
			const double T = S.Now - S.WalkieStart;
			const float K = S47FeltEvents::WalkieLampLevel(T, S47FeltEvents::CrackleHoldSecs, S.bCalm);
			const bool bShown = M && M->Player && M->FieldRadio && M->FieldRadio->UpInView() && S47HeldView::Resolve(S47HeldView::Gather(M)).bWalkie;
			if (T >= S47FeltEvents::CrackleHoldSecs) WalkieLampHide();
			else if (UPointLightComponent* L = S.WalkieLamp.Get())
			{
				if (bShown)
				{
					const FS47Cam Cam = FS47Cam::Of(M->Player);
					// at the set's top, a little toward the eye: the lamp sits by the antenna
					const FVector At = S47HeldView::At(Cam, S47HeldView::EGear::Walkie, S47HeldView::ESlot::Left) + Cam.Up * .09 - Cam.Forward * .03;
					L->SetWorldLocation(S47Three::ToUE(At));
				}
				L->SetVisibility(bShown && K > 0);
				L->SetIntensity(6.f * K);
			}
		}
		// the flashlight out in the hand: down the way a lamp goes out, back with a slow strike (reduced flashes: a dip to 0.4)
		if (S.TorchStart >= 0)
		{
			const double T = S.Now - S.TorchStart;
			FS47Flashlight* Torch = M && M->Night ? M->Night->Flashlight.Get() : nullptr;
			if (T >= S47FeltEvents::TorchOutSecs || !Torch || !TorchFairNow(M)) { if (Torch) Torch->Sag(0, TEXT("felt_out")); S.TorchStart = -1; }
			else Torch->Sag((S.bCalm ? .6 : 1.) * (1. - S47FeltEvents::OutLevel(T, S47FeltEvents::TorchOutSecs, S.bCalm)), TEXT("felt_out"));
		}
		// the watchers: a frame each, closed with their line after their seconds
		for (int32 I = S.Watches.Num() - 1; I >= 0; --I)
		{
			const FOutWatch W = S.Watches[I];
			if (S47Gaze::FWatcher* Wt = S47Gaze::Find(TEXT("felt:") + W.Id)) if (Wt->bActive) Wt->Tick(Dt, SightOf(M, W));
			if (S.Now - W.Start >= S47FeltEvents::OutWatchSecs) { EndWatch(W); S.Watches.RemoveAt(I); }
		}
	}
}

TOptional<bool> S47FeltEvents::FitsOut(US47Main* M, const FString& Id, const FVector& PlayerAt, const FVector& Anchor, TFunctionRef<bool(const FVector&)> InView)
{
	using namespace S47FeltLocal;
	if (!OutOn() || !M || !M->Web) return {};
	if (Id == TEXT("service_door_open"))
	{
		const FVector At = DoorAt(M, Anchor);
		return DoorMayOpen(!M->Web->IsDoorOpen(ServiceDoorId), Level2D(PlayerAt, At), InView(At));
	}
	if (Id == TEXT("night_hush")) return HushHeard(OutdoorsNow(M), DrivingNow(M));
	if (Id == TEXT("radio_crackle")) return CrackleMay(Level2D(PlayerAt, Anchor) <= 22, M->FieldRadio && M->FieldRadio->Owned() && !M->FieldRadio->LeftOut(), DrivingNow(M));
	return {};
}

bool S47FeltEvents::PlayOut(US47Main* M, const FString& Id, const FVector& Anchor)
{
	using namespace S47FeltLocal;
	if (!OutOn() || !M || !M->Audio || !M->Player) return false;
	FState& S = G();
	US47Audio& A = *M->Audio;
	if (Id == TEXT("service_door_open"))
	{
		// the old play opens it (or tries its handle when it is locked); here only the creak with it, and the watch
		const FVector At = DoorAt(M, Anchor);
		const bool bOpens = S47SaroLocks::VisitorMayOpen(S47SaroLocks::LockedNow(M, ServiceDoorId));
		if (bOpens) { FS47Sound O; O.At = At; O.Gain = .55f; O.Rate = .7f; O.Lp = 2200; A.Sfx(TEXT("doorCreak1"), O); }
		BeginWatch(M, EOut::Door, Id, FString::Printf(TEXT("%s %.0f m off"), bOpens ? TEXT("the door creaks open") : TEXT("the handle tried"), Level2D(M->Player->Pos, At)), At);
		return false;
	}
	if (Id == TEXT("radio_crackle"))
	{
		if (!CarriedSetAway(M, M->Player->Pos, Anchor)) return false; // at the rack: the old crackle from the rack
		const bool bCab = DrivingNow(M);
		FS47Sound O; O.Gain = .6f; O.Dest = TEXT("radio");
		A.Sfx(A.Or(TEXT("radio_crackle_short"), TEXT("alienRadio")), O);
		O.Gain = .45f; O.When = .9f; A.Sfx(A.Or(TEXT("radio_crackle_short"), TEXT("alienRadio")), O);
		if (!bCab)
		{
			M->FieldRadio->DevHoldUp(CrackleHoldSecs);
			if (!S.WalkieLamp.IsValid() && M->Web)
			{
				UPointLightComponent* L = NewObject<UPointLightComponent>(M->Web, NAME_None);
				L->SetupAttachment(M->Web->GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
				L->SetIntensityUnits(ELightUnits::Candelas); L->SetLightColor(FLinearColor(1.f, .16f, .06f));
				L->SetAttenuationRadius(45.f); L->SetSourceRadius(.4f); L->SetCastShadows(false); L->SetIntensity(0.f); L->SetVisibility(false);
				M->Web->AddInstanceComponent(L); L->RegisterComponent();
				S.WalkieLamp = L;
			}
			S.WalkieStart = S.Now;
		}
		BeginWatch(M, EOut::Walkie, Id, bCab ? TEXT("the set on the seat, in the cab") : TEXT("walkie lamp"), Anchor);
		return true;
	}
	if (Id == TEXT("night_hush"))
	{
		if (!M->Audio->Night.IsValid()) return false;
		// to nothing at once and held, as the crickets stopping for something real (OnOmen's): not a slow sag to a twentieth
		M->Audio->Night->Hush(HushSecs, 0.0, .03, 3.0);
		S.HushAt = S.Now; S.HushUntil = S.Now + HushSecs; S.bHushOut = true;
		const bool bHeard = HushHeard(OutdoorsNow(M), DrivingNow(M));
		UE_LOG(LogS47Felt, Display, TEXT("S47: felt night_hush out: the night's bed to nothing for %.0f s, %s"), HushSecs, bHeard ? TEXT("heard (on foot, out of doors)") : TEXT("not heard (indoors or at the wheel)"));
		if (S47Gaze::LogOn())
		{
			S47Gaze::FRecord R; R.Id = Id; R.Kind = TEXT("heard"); R.Place = PlaceNow(M); R.Night = NightNow(M);
			R.Verdict = bHeard ? S47Gaze::EVerdict::Seen : S47Gaze::EVerdict::Missed; R.Secs = bHeard ? HushSecs : 0.; R.Dist = 0; R.EndedAt = FPlatformTime::Seconds();
			S47Gaze::Note(R);
		}
		return true;
	}
	return false;
}

// ---------- the pure rules ----------

FVector S47FeltEvents::OrbPull(const FVector& Drawn, const FVector& Eye, double Age, int32 Index)
{
	const FVector2D D(Drawn.X - Eye.X, Drawn.Z - Eye.Z);
	const double Dist = D.Size();
	if (!FMath::IsFinite(Dist) || Dist < 1e-3) return Drawn;
	const FVector2D Dir = D / Dist, Side(-Dir.Y, Dir.X);
	// pulled in (never pushed out): a share of the way, kept between OrbNearM and OrbFarM
	const double Want = FMath::Min(Dist, FMath::Clamp(Dist * OrbPullShare, OrbNearM, OrbFarM));
	const double Drift = FMath::Sin(Age * .13 + Index * 1.7) * OrbDriftM;
	const FVector2D P = FVector2D(Drawn.X, Drawn.Z) + Dir * (Want - Dist) + Side * Drift;
	// up into the view band: about nine degrees over the eye at its new distance, with a slow bob of its own
	const double Y = FMath::Max(Drawn.Y, Eye.Y + OrbLiftTan * Want) + .4 * FMath::Sin(Age * .7 + Index);
	return FVector(P.X, Y, P.Y);
}

bool S47FeltEvents::NearContactAllowed(int32 Night, double NightHour)
{
	return Night >= 5 && NightHour >= 22.0;
}

bool S47FeltEvents::ObserverKeptFar(int32 Night) { return Night < 5; }

void S47FeltEvents::FigureSpots(const FVector& Eye, const FVector& Fwd, const TArray<FVector>& Lamps, TArray<FVector>& Out, TArray<bool>& OutAtLamp)
{
	Out.Reset(); OutAtLamp.Reset();
	const FVector2D F2(Fwd.X, Fwd.Z);
	if (F2.SizeSquared() < 1e-8) return;
	const FVector2D F = F2.GetSafeNormal(), E(Eye.X, Eye.Z);
	TArray<TPair<double, int32>> ByCos;
	for (int32 I = 0; I < Lamps.Num(); ++I)
	{
		const FVector2D T = FVector2D(Lamps[I].X, Lamps[I].Z) - E;
		const double D = T.Size();
		if (D < FigNearM + FigLampBack || D > FigFarM + FigLampBack) continue;
		const double C = FVector2D::DotProduct(F, T / D);
		if (C >= FMath::Cos(FMath::DegreesToRadians(FigHalfDeg - 4))) ByCos.Add({ C, I });
	}
	ByCos.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key > B.Key; });
	for (const TPair<double, int32>& L : ByCos)
	{
		const FVector2D T = FVector2D(Lamps[L.Value].X, Lamps[L.Value].Z) - E;
		const FVector2D P = E + T.GetSafeNormal() * (T.Size() - FigLampBack);
		Out.Add(FVector(P.X, Eye.Y - 1.6, P.Y)); OutAtLamp.Add(true);
	}
	for (const double Deg : { 0., 12., -12., 24., -24. })
	{
		const FVector2D Dir = F.GetRotated(Deg);
		const FVector2D P = E + Dir * ((FigNearM + FigFarM) * .5);
		Out.Add(FVector(P.X, Eye.Y - 1.6, P.Y)); OutAtLamp.Add(false);
	}
}

bool S47FeltEvents::InViewBand(const FVector& Eye, const FVector& Fwd, const FVector& At, double HalfDeg)
{
	const FVector2D F(Fwd.X, Fwd.Z), T(At.X - Eye.X, At.Z - Eye.Z);
	if (F.SizeSquared() < 1e-8 || T.SizeSquared() < 1e-8) return false;
	return FVector2D::DotProduct(F.GetSafeNormal(), T.GetSafeNormal()) >= FMath::Cos(FMath::DegreesToRadians(HalfDeg));
}

int32 S47FeltEvents::NearestLamp(const FVector& At, const TArray<FVector>& Lamps, double MaxM)
{
	int32 Best = INDEX_NONE; double BestD = MaxM;
	for (int32 I = 0; I < Lamps.Num(); ++I)
	{
		const double D = S47FeltLocal::Level2D(At, Lamps[I]);
		if (D <= BestD) { BestD = D; Best = I; }
	}
	return Best;
}

bool S47FeltEvents::FigureSpot(const FVector& Eye, const FVector& Fwd, const TArray<FVector>& Lamps, FVector& Out, bool* bOutAtLamp)
{
	if (bOutAtLamp) *bOutAtLamp = false;
	const FVector2D F2(Fwd.X, Fwd.Z);
	if (F2.SizeSquared() < 1e-8) return false;
	const FVector2D F = F2.GetSafeNormal(), E(Eye.X, Eye.Z);
	// a lamp 45 to 65 m off in the band: the figure FigLampBack in front of it, on the line from the eye, its light behind
	int32 Best = INDEX_NONE; double BestCos = -2;
	for (int32 I = 0; I < Lamps.Num(); ++I)
	{
		const FVector2D T = FVector2D(Lamps[I].X, Lamps[I].Z) - E;
		const double D = T.Size();
		if (D < FigNearM + FigLampBack || D > FigFarM + FigLampBack) continue;
		const double C = FVector2D::DotProduct(F, T / D);
		if (C < FMath::Cos(FMath::DegreesToRadians(FigHalfDeg - 4)) || C <= BestCos) continue;
		BestCos = C; Best = I;
	}
	FVector2D P;
	if (Best != INDEX_NONE)
	{
		const FVector2D T = FVector2D(Lamps[Best].X, Lamps[Best].Z) - E;
		P = E + T.GetSafeNormal() * (T.Size() - FigLampBack);
		if (bOutAtLamp) *bOutAtLamp = true;
	}
	else P = E + F * ((FigNearM + FigFarM) * .5);
	Out = FVector(P.X, Eye.Y - 1.6, P.Y);
	return true;
}

float S47FeltEvents::PassFlicker(double T, uint32 Seed, bool bCalm)
{
	if (bCalm) return float(.55 + .45 * (.5 + .5 * FMath::Cos(T * 1.3)));
	// slots of a third of a second: at most one dip in each, so never more than three a second
	constexpr double Slot = .34;
	const int64 N = int64(FMath::FloorToDouble(T / Slot));
	const double In = T - N * Slot;
	const double H = S47FeltLocal::Hash01(Seed ^ uint32(N * 2654435761u));
	if (H < .45 && In < .11) return float(.15 + .25 * S47FeltLocal::Hash01(Seed + uint32(N)));
	return float(.75 + .25 * H);
}

float S47FeltEvents::OutLevel(double T, double Secs, bool bCalm)
{
	if (T < 0 || T >= Secs || Secs <= 0) return 1.f;
	constexpr double In = .3, Back = .8;
	if (T < In) return bCalm ? float(1 - T / In) : (FMath::Fmod(T, .1) < .05 ? 0.f : .7f);
	if (T < Secs - Back) return 0.f;
	const double K = (T - (Secs - Back)) / Back;
	return float(K * K);
}

double S47FeltEvents::SwayDeg(double T, double Secs, double Deg)
{
	if (T < 0 || T >= Secs || Secs <= 0) return 0;
	return Deg * FMath::Pow(1 - T / Secs, 1.5) * FMath::Sin(2 * UE_DOUBLE_PI * .75 * T);
}

// ---------- the game ----------

float S47FeltEvents::LampFactor(const FVector& LampUE)
{
	using namespace S47FeltLocal;
	FState& S = G();
	if (!S.Any() || !On()) return 1.f;
	const FVector P = S47Three::ToThree(LampUE);
	float K = 1.f;
	for (const FLampFx& L : S.Lamps)
		if (L.Kind == EFx::Out && FVector::Dist(P, L.At) < 1.0) K = FMath::Min(K, OutLevel(S.Now - L.Start, L.Secs, S.bCalm));
	for (const FPass& O : S.Pass)
		if (S.Now - O.Born < PassFlickerSecs && Level2D(P, O.At) < OrbLampReach) { K = FMath::Min(K, PassFlicker(S.Now, SeedOf(P), S.bCalm)); break; }
	return K;
}

FRotator S47FeltEvents::LampSway(const FVector& LampUE)
{
	using namespace S47FeltLocal;
	FState& S = G();
	if (S.Lamps.IsEmpty() || !On()) return FRotator::ZeroRotator;
	const FVector P = S47Three::ToThree(LampUE);
	for (const FLampFx& L : S.Lamps)
		if (L.Kind == EFx::Swing && FVector::Dist(P, L.At) < 1.0)
		{
			const double T = S.Now - L.Start;
			return FRotator(SwayDeg(T, L.Secs, L.Deg), SwayDeg(T + .33, L.Secs, L.Deg * .6), 0);
		}
	return FRotator::ZeroRotator;
}

void S47FeltEvents::OrbOver(const FVector& At)
{
	using namespace S47FeltLocal;
	if (!On()) return;
	FState& S = G();
	for (FPass& O : S.Pass) if (FVector::Dist(O.At, At) < 3.0)
	{
		O.At = At; O.Until = S.Now + .3;
		if (Level2D(O.BornAt, At) > PassMoveM) { O.Born = S.Now; O.BornAt = At; }
		return;
	}
	if (S.Pass.Num() < 4) { FPass O; O.At = O.BornAt = At; O.Until = S.Now + .3; O.Born = S.Now; S.Pass.Add(O); }
}

void S47FeltEvents::LampOut(const FVector& LampThree, double Secs)
{
	using namespace S47FeltLocal;
	FState& S = G();
	S.Lamps.RemoveAll([&](const FLampFx& L) { return L.Kind == EFx::Out && FVector::Dist(L.At, LampThree) < 1.0; });
	FLampFx L; L.At = LampThree; L.Start = S.Now; L.Secs = Secs; L.Kind = EFx::Out;
	S.Lamps.Add(L);
}

void S47FeltEvents::LampSwing(const FVector& LampThree, double Secs, double Deg)
{
	using namespace S47FeltLocal;
	FState& S = G();
	S.Lamps.RemoveAll([&](const FLampFx& L) { return L.Kind == EFx::Swing && FVector::Dist(L.At, LampThree) < 1.0; });
	FLampFx L; L.At = LampThree; L.Start = S.Now; L.Secs = Secs; L.Deg = Deg; L.Kind = EFx::Swing;
	S.Lamps.Add(L);
}

FString S47FeltEvents::RoomHere(US47Main* M)
{
	if (!M || !M->RoomLights) return FString();
	for (const TCHAR* R : { TEXT("control"), TEXT("corridor"), TEXT("records"), TEXT("office") })
		if (M->RoomLights->PlayerInRoom(R)) return R;
	return FString();
}

bool S47FeltEvents::RoomOut(US47Main* M, const FString& Room, double Secs, bool bJump)
{
	using namespace S47FeltLocal;
	// only a room that is lit and not already put out by another (the night operator's lights failing, a world command): REVIEW F4
	if (!M || !M->RoomLights || Room.IsEmpty() || !M->RoomLights->RoomEnabled(Room) || M->RoomLights->IsDark(Room)) return false;
	FState& S = G();
	if (S.Rooms.ContainsByPredicate([&](const FRoomFx& R) { return R.Room == Room; })) return false;
	FRoomFx R; R.Room = Room; R.Start = S.Now; R.Secs = bJump ? .45 : Secs; R.bJump = bJump; R.Serial = M->RoomLights->DarkSerialOf(Room);
	S.Rooms.Add(R);
	return true;
}

void S47FeltEvents::Lamps(US47Main* M, TArray<FVector>& Out)
{
	Out.Reset();
	if (M && M->Web) M->Web->LitSaroLamps(Out);
}

void S47FeltEvents::OnOmen(US47Main* M, ES47OmenChannel Channel, const TCHAR* What, bool bReal)
{
	using namespace S47FeltLocal;
	if (!On() || !M || !M->IsFreeform() || !M->Player || !What) return;
	FState& S = G();
	const FString Said(What);
	if (Channel == ES47OmenChannel::Lamp && Said.Contains(TEXT("lamp cut out")) && S.Now - S.LampAt >= LampGap)
	{
		const FString Room = RoomHere(M);
		if (!Room.IsEmpty())
		{
			if (RoomOut(M, Room, LampOutSecs, false))
			{
				S.LampAt = S.Now;
				UE_LOG(LogS47Felt, Display, TEXT("S47: felt lamp: the %s room's light out for %.1f s with the flashlight (%s)"), *Room, LampOutSecs, bReal ? TEXT("something real") : TEXT("ordinary"));
			}
			return;
		}
		TArray<FVector> Lit; Lamps(M, Lit);
		const FVector Eye = S47Three::ToThree(M->Player->EyeUE());
		const int32 I = NearestLamp(Eye, Lit, LampNearM);
		if (I != INDEX_NONE)
		{
			S.LampAt = S.Now;
			LampOut(Lit[I], LampOutSecs);
			UE_LOG(LogS47Felt, Display, TEXT("S47: felt lamp: the yard lamp at %.1f %.1f (%.0f m off) out for %.1f s with the flashlight (%s)"), Lit[I].X, Lit[I].Z, Level2D(Eye, Lit[I]), LampOutSecs, bReal ? TEXT("something real") : TEXT("ordinary"));
		}
		// FELT-OUT-20261204 (s47.events.FeltOut; d255: «the lamp cut out, near the line shack», a fifth of a second nobody saw): out on the
		// land with no yard lamp near, the flashlight in the hand is the lamp, and it goes out properly for TorchOutSecs
		else if (OutOn() && M->Night && M->Night->Flashlight.IsValid() && M->Night->Flashlight->bOn && !DrivingNow(M) && TorchFairNow(M))
		{
			S.LampAt = S.Now; S.TorchStart = S.Now;
			BeginWatch(M, EOut::Torch, TEXT("lamp"), FString::Printf(TEXT("the flashlight out for %.1f s, no yard lamp near (%s)"), TorchOutSecs, bReal ? TEXT("something real") : TEXT("ordinary")), Eye);
		}
		return;
	}
	if (Channel == ES47OmenChannel::Hush && Said.StartsWith(TEXT("the crickets stopped")) && S.Now - S.HushAt >= HushGap && M->Audio && M->Audio->Night.IsValid())
	{
		// REVIEW F6: the full silence follows the crickets really stopping for something; an ordinary yard gust gets it once a night, not every time
		const int32 NightNo = M->Freeform ? FS47FreeformSession::NightOf(M->Freeform->Clock()) : 0;
		if (!bReal && S.GustHushNight == NightNo) return;
		if (!bReal) S.GustHushNight = NightNo;
		S.HushAt = S.Now; S.HushUntil = S.Now + HushSecs; S.bHushOut = false;
		FS47Ambience& Night = *M->Audio->Night;
		// at once and to nothing, held HushSecs, then back over a few seconds; an ordinary gust leaves the indoor bed alone, as the soundscape does
		if (bReal) Night.Hush(HushSecs, 0.0, .03, 3.0);
		else { auto Keep = MoveTemp(Night.OnHush); Night.OnHush = nullptr; Night.Hush(HushSecs, 0.0, .03, 3.0); Night.OnHush = MoveTemp(Keep); }
		UE_LOG(LogS47Felt, Display, TEXT("S47: felt crickets: the night's bed to nothing for %.0f s (%s)"), HushSecs, bReal ? TEXT("something real") : TEXT("ordinary"));
	}
}

void S47FeltEvents::Step(US47Main* M, double Dt)
{
	using namespace S47FeltLocal;
	FState& S = G();
	const double StepDt = FMath::IsFinite(Dt) && Dt > 0 ? FMath::Min(Dt, .25) : 0.;
	S.Now += StepDt;
	S.bCalm = M && M->Flow && M->Flow->bCalmFlash;
	// FELT-OUT-20261204 (its own switch): the set's lamp, the flashlight out, the held hush, the watchers; all given back at once with it 0
	if (S.WalkieStart >= 0 || S.TorchStart >= 0 || S.Watches.Num() > 0 || S.bHushOut)
	{
		if (OutOn()) StepOut(M, StepDt);
		else ReleaseOut(M);
	}
	if (!On()) { if (S.Any() || (S.HushUntil > S.Now && !S.bHushOut)) ReleaseFelt(M); return; }
	S.Pass.RemoveAll([&](const FPass& O) { return O.Until < S.Now; });
	S.Lamps.RemoveAll([&](const FLampFx& L) { return S.Now - L.Start >= L.Secs; });
	for (int32 I = S.Rooms.Num() - 1; I >= 0; --I)
	{
		FRoomFx& R = S.Rooms[I];
		const double T = S.Now - R.Start;
		// REVIEW F4: another (the night operator, a world command) has put the room out or lit it since our last call: it is theirs now
		if (!M || !M->RoomLights || M->RoomLights->DarkSerialOf(R.Room) != R.Serial) { S.Rooms.RemoveAt(I); continue; }
		// out: dark for its seconds; a jump: dark .12 s, lit .2 s, dark .1 s, lit
		const bool bDark = T < R.Secs && (!R.bJump || T < .12 || (T >= .32 && T < .42));
		if (bDark != R.bDark) { M->RoomLights->SetDark(R.Room, bDark); R.bDark = bDark; R.Serial = M->RoomLights->DarkSerialOf(R.Room); }
		if (T >= R.Secs) { if (R.bDark) M->RoomLights->SetDark(R.Room, false); S.Rooms.RemoveAt(I); }
	}
}

void S47FeltEvents::Release(US47Main* M)
{
	S47FeltLocal::ReleaseOut(M);
	S47FeltLocal::ReleaseFelt(M);
}

void S47FeltLocal::ReleaseFelt(US47Main* M)
{
	FState& S = G();
	// rooms relit only where the darkness is still ours (REVIEW F4)
	for (const FRoomFx& R : S.Rooms) if (R.bDark && M && M->RoomLights && M->RoomLights->DarkSerialOf(R.Room) == R.Serial) M->RoomLights->SetDark(R.Room, false);
	S.Rooms.Reset(); S.Lamps.Reset(); S.Pass.Reset();
	// a held silence let go (REVIEW F6): the night's bed back at once
	if (S.HushUntil > S.Now && !S.bHushOut && M && IsValid(M->Audio) && M->Audio->Night.IsValid()) M->Audio->Night->Hush(0, 1, .3, .3);
	if (!S.bHushOut) S.HushUntil = -1;
	S.GustHushNight = MIN_int32;
	// the Director's far figure hidden and its felt state let go (REVIEW F3)
	if (M && M->Freeform && M->Freeform->Director) M->Freeform->Director->ResetFelt();
}

// ---------- self test ----------

bool S47FeltEvents::SelfTest(TArray<FString>& Lines)
{
	using namespace S47FeltLocal;
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s felt events: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };

	// dusk_orb: in from 49 m (the d254 yard) to about 29, from 120 to 42, never pushed out from 20; up in the view band; the same bearing
	const FVector Eye(12, 1.62, 0);
	auto Dist = [&](const FVector& P) { return Level2D(P, Eye); };
	auto Elev = [&](const FVector& P) { return FMath::RadiansToDegrees(FMath::Atan2(P.Y - Eye.Y, Dist(P))); };
	const FVector Home(-3.25, 2.2, -47);
	bool bIn = true, bBand = true, bBearing = true;
	for (double Age = 0; Age < 300; Age += 7)
	{
		const FVector P = OrbPull(Home, Eye, Age, 0);
		bIn &= Dist(P) >= OrbNearM - OrbDriftM - .01 && Dist(P) <= OrbFarM + OrbDriftM + .01;
		bBand &= Elev(P) >= 6 && Elev(P) <= 14;
		bBearing &= InViewBand(Eye, Home - Eye, P, 10);
	}
	Check(bIn && bBand && bBearing, TEXT("dusk_orb: the light from 49 m comes in to 28-42 m, 6 to 14 degrees over the eye, on the same bearing (within 10 degrees) all visit"));
	const FVector Far = OrbPull(FVector(12, 2.2, -120), Eye, 0, 0), Near = OrbPull(FVector(12, 2.2, -20), Eye, 0, 0);
	Check(FMath::Abs(Dist(Far) - OrbFarM) < OrbDriftM + .01 && FMath::Abs(Dist(Near) - 20) < OrbDriftM + .01 && Near.Y >= 2.2,
		TEXT("dusk_orb: from 120 m to 42; from 20 m it stays at 20 (never pushed away) and is never lowered"));

	// observer: near contact only from night 5 and 22:00; the figure 40-60 m off in the band, in front of a lamp when one is there
	Check(!NearContactAllowed(1, 28.4) && !NearContactAllowed(4, 23) && !NearContactAllowed(5, 21.5) && NearContactAllowed(5, 22) && NearContactAllowed(9, 28.4),
		TEXT("observer: night 1 at 04:24 keeps far; night 5 from 22:00 may come near"));
	const FVector Fwd(0, -.1, -1);
	TArray<FVector> Lit = { FVector(14, 4, -55), FVector(12, 4, 30), FVector(60, 4, -10) };
	FVector Spot; bool bLamp = false;
	const bool bSpot = FigureSpot(Eye, Fwd, Lit, Spot, &bLamp);
	Check(bSpot && bLamp && Dist(Spot) >= FigNearM && Dist(Spot) <= FigFarM && InViewBand(Eye, Fwd, Spot, FigHalfDeg) && Level2D(Spot, Lit[0]) < FigLampBack + .01,
		TEXT("observer: in front of the lamp 55 m ahead, at the edge of its light, 40-60 m off and in the view band (not the one behind nor the one off to the side)"));
	TArray<FVector> Spots; TArray<bool> AtLamp;
	FigureSpots(Eye, Fwd, Lit, Spots, AtLamp);
	bool bSpotsOk = Spots.Num() == 6 && AtLamp.Num() == 6 && AtLamp[0] && !AtLamp[1];
	for (const FVector& P : Spots) bSpotsOk &= Dist(P) >= FigNearM && Dist(P) <= FigFarM && InViewBand(Eye, Fwd, P, FigHalfDeg);
	Check(bSpotsOk && ObserverKeptFar(1) && ObserverKeptFar(4) && !ObserverKeptFar(5),
		TEXT("observer: the places to try, the lamp's first then five out in the dark, all 40-60 m and in the band; kept far before night 5 only"));
	TArray<FVector> None;
	const bool bAhead = FigureSpot(Eye, Fwd, None, Spot, &bLamp);
	Check(bAhead && !bLamp && FMath::Abs(Dist(Spot) - 50) < .01 && InViewBand(Eye, Fwd, Spot, 1) && !FigureSpot(Eye, FVector(0, 1, 0), None, Spot),
		TEXT("observer: no lamp in the band: 50 m straight ahead; looking straight up: no spot"));

	// the lamps: a pass never dips more than three times a second; out is out and comes back; a swing dies away
	int32 Dips = 0; bool bWas = false, bRate = true; double First = -1;
	for (double T = 0; T < 30; T += .01)
	{
		const bool bDip = PassFlicker(T, 1234u, false) < .5f;
		if (bDip && !bWas) { ++Dips; if (First >= 0 && T - First < .3) bRate = false; First = T; }
		bWas = bDip;
	}
	bool bCalm = true;
	for (double T = 0; T < 10; T += .05) bCalm &= PassFlicker(T, 1234u, true) >= .55f - 1e-4f;
	Check(Dips > 10 && bRate && bCalm, FString::Printf(TEXT("a light passing: %d dips in 30 s, never two within 0.3 s; with calm flashes a slow sag, never below 0.55"), Dips));
	Check(OutLevel(-.1, 3.5, false) == 1.f && OutLevel(1.5, 3.5, false) == 0.f && OutLevel(3.5, 3.5, false) == 1.f && OutLevel(3.3, 3.5, false) > 0.f && OutLevel(3.3, 3.5, false) < 1.f
		&& SwayDeg(0, 4, 7) == 0 && FMath::Abs(SwayDeg(.33, 4, 7)) > 3 && SwayDeg(4, 4, 7) == 0 && FMath::Abs(SwayDeg(3.6, 4, 7)) < 1,
		TEXT("a lamp out: dark in the middle, striking back at the end, itself again after; a swing big at first, dying away"));

	// the switch: 0 leaves every lamp exactly as it is; 1 takes the lamp put out
	IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.events.Felt"));
	FState Keep = G(); G() = FState();
	const FVector LampThree(5, 4, -9);
	LampOut(LampThree, 3.5); LampSwing(LampThree, 4, 7);
	G().Now += 1.5;
	// the on half with the switch forced on (REVIEW F8), the off half with it 0, then it is put back as it was
	const int32 Was = Var ? Var->GetInt() : 1;
	if (Var) Var->Set(1, ECVF_SetByCode);
	const bool bOnTaken = On();
	const float KOn = bOnTaken ? LampFactor(S47Three::ToUE(LampThree)) : 0.f, KOther = bOnTaken ? LampFactor(S47Three::ToUE(FVector(40, 4, -9))) : 1.f;
	const FRotator SwOn = bOnTaken ? LampSway(S47Three::ToUE(LampThree)) : FRotator(1, 0, 0);
	if (Var) Var->Set(0, ECVF_SetByCode);
	const bool bOffTaken = !On(); // (a console setting outranks the code's: then the off half is not asked)
	const float KOff = bOffTaken ? LampFactor(S47Three::ToUE(LampThree)) : 1.f;
	const FRotator SwOff = bOffTaken ? LampSway(S47Three::ToUE(LampThree)) : FRotator::ZeroRotator;
	if (Var) Var->Set(Was, ECVF_SetByCode);
	G() = Keep;
	Check(Var && KOn == 0.f && KOther == 1.f && !SwOn.IsNearlyZero() && KOff == 1.f && SwOff.IsNearlyZero(),
		TEXT("s47.events.Felt 0: a lamp put out and swung stays exactly as its owner has it (factor 1, no swing); 1: out, and only that lamp"));

	// FELT-OUT-20261204, in named parts
	// (a) the service door: d255 opened it 500 m off; now only heard (60 m) or seen (120 m), and only when shut
	Check(DoorMayOpen(true, 30, false) && DoorMayOpen(true, 59.9, false) && !DoorMayOpen(true, 61, false) && DoorMayOpen(true, 110, true)
		&& !DoorMayOpen(true, 130, true) && !DoorMayOpen(true, 500, false) && !DoorMayOpen(false, 10, true) && !DoorMayOpen(true, -1, true),
		TEXT("felt out (a) service door: heard within 60 m or in sight within 120 m, shut; never 500 m off (d255), never when already open"));
	// (b) the crickets: on foot out of doors only
	Check(HushHeard(true, false) && !HushHeard(true, true) && !HushHeard(false, false),
		TEXT("felt out (b) night_hush: heard on foot out of doors; not at the wheel, not indoors"));
	Check(CrackleMay(true, false, false) && CrackleMay(true, true, true) && CrackleMay(false, true, false) && !CrackleMay(false, true, true) && !CrackleMay(false, false, false),
		TEXT("felt out (b2) radio_crackle: at the rack as before; on the carried set on foot; it waits at the wheel"));
	Check(TorchOutFair(false, false, false) && !TorchOutFair(true, false, false) && !TorchOutFair(false, true, false) && !TorchOutFair(false, false, true),
		TEXT("felt out (e) the flashlight is never put out while something hunts or chases the player, nor while they are hidden"));
	// (c) the walkie's lamp: lit through the hold, stutters with the crackles, out after
	bool bLampIn = true; int32 Dims = 0; bool bWasDim = false;
	for (double T = 0; T < CrackleHoldSecs; T += .01)
	{
		const float K = WalkieLampLevel(T, CrackleHoldSecs, false);
		bLampIn &= K >= 0.f && K <= 1.f;
		const bool bDim = K < .5f && T < 1.4;
		if (bDim && !bWasDim) ++Dims;
		bWasDim = bDim;
	}
	Check(bLampIn && Dims >= 4 && WalkieLampLevel(2.5, CrackleHoldSecs, false) > .8f && WalkieLampLevel(CrackleHoldSecs, CrackleHoldSecs, false) == 0.f
		&& WalkieLampLevel(-.1, CrackleHoldSecs, false) == 0.f && WalkieLampLevel(1.5, CrackleHoldSecs, true) > .7f && WalkieLampLevel(.05, CrackleHoldSecs, true) == WalkieLampLevel(.1, CrackleHoldSecs, true),
		FString::Printf(TEXT("felt out (c) walkie lamp: %d stutters with the two crackles, lit through the hold, out after; calm flashes steady"), Dims));
	// (d) the switch: 0 gives the old rule (unset) and the old play (false) for each of the four
	IConsoleVariable* OutVar = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.events.FeltOut"));
	const int32 OutWas = OutVar ? OutVar->GetInt() : 1;
	if (OutVar) OutVar->Set(0, ECVF_SetByCode);
	bool bOffOld = true;
	if (!OutOn())
		for (const TCHAR* Id : { TEXT("service_door_open"), TEXT("night_hush"), TEXT("radio_crackle"), TEXT("rack_click") })
			bOffOld &= !FitsOut(nullptr, Id, FVector::ZeroVector, FVector::ZeroVector, [](const FVector&) { return true; }).IsSet() && !PlayOut(nullptr, Id, FVector::ZeroVector);
	if (OutVar) OutVar->Set(OutWas, ECVF_SetByCode);
	Check(OutVar && bOffOld, TEXT("felt out (d) s47.events.FeltOut 0: every small hint keeps its old rule and its old play"));
	return bOk;
}
