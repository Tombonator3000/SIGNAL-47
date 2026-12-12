// UFO-CLOSE-20261203: the craft up close (S47UfoClose.h).
#include "S47UfoClose.h"
#include "S47Attention.h"
#include "S47DreadArray.h"
#include "S47Drive.h"
#include "S47FieldRadio.h"
#include "S47Flow.h"
#include "S47FarmAnchors.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Gaze.h"
#include "S47Happenings.h"
#include "S47HighwayUfo.h"
#include "S47Hive.h"
#include "S47HiveCore.h"
#include "S47HiveAuthor.h"
#include "S47Dread30.h"
#include "S47HiveMark.h"
#include "S47IndoorDread.h"
#include "S47LightAct.h"
#include "S47LoudSlots.h"
#include "S47Main.h"
#include "S47NightRhythm.h"
#include "S47NightTally.h"
#include "S47NightTiers.h"
#include "S47OpenLand.h"
#include "S47Omen.h"
#include "S47OutsideLight.h"
#include "S47Radio.h"
#include "S47RockLanding.h"
#include "S47Rumble.h"
#include "S47SaroAnchors.h"
#include "S47ScriptPlayer.h"
#include "S47Seen.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47Trouble.h"
#include "S47Truck.h"
#include "S47UfoPresentation.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47WeekCase.h"
#include "S47WindowWarn.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"

namespace S47UfoCloseLocal
{
	TAutoConsoleVariable<int32> CvWeekly(TEXT("s47.ufo.CraftWeekly"), 1, TEXT("UFO-CLOSE-20261203 (1): from night 5, between 22:00 and 05:00, a structured craft passes low over the player (the nearest point under 150 m), silent, lamps turning and pulsing; the night goes still before it and the pad hums under it. Week 2 about one, week 3 two, week 4 three, on the Hive's craft nights or the seed's. A real omen source; seen, a field record. The highway's craft may come from 22:00 on those nights. 0: as before."));
	TAutoConsoleVariable<int32> CvWired(TEXT("s47.ufo.CraftHiveWired"), 1, TEXT("UFO-CLOSE-20261203, HIVE-MARK-20261203 (W3): 1 (default since the author asks for the whole weekly quota): the weekly craft comes only on the nights the Hive's author named (S47UfoClose::PlanCraft): the Hive chooses which nights, the count stays 1, 2, 3 in weeks 2, 3, 4 (week 4 nights 22-24). Needs s47.hive.LureHook (else as 0). 0: the week's quota by the seed, the Hive's plan read."));
	// HIVE-MARK-20261203 (TOTAL-PAKKE.md 2.4 H, W3): the craft's lamps pulse in the Hive's mark (S47HiveMark::LampPulse); the fallback is
	// the old pulse
	double MarkPulse(const US47Main* M, int32 Night, double T, double Period, double Fallback, bool* bOutShown = nullptr)
	{
		if (bOutShown) *bOutShown = false;
		if (!M || !M->Freeform) return Fallback;
		const S47HiveMark::FMark Mk = S47HiveMark::For(S47HiveMark::EChannel::Lights, Night, M->Freeform->Seed(), true, false);
		if (Mk.bShow) S47HiveMark::NoteShown(S47HiveMark::EChannel::Lights, Night);
		if (bOutShown) *bOutShown = Mk.bShow;
		return S47HiveMark::LampPulse(Mk, T, Period, Fallback);
	}
	// HIVE-MARK3-20261203 (s47.hive.MarkRest; TOTAL-PAKKE.md 2.4 H, 8.7): the Hive's craft carries a fourth lamp off its ring of three,
	// lit early in the pulse (week 3 first, week 4 under the middle, over the player); none in week 1 or 28-29. Asked as MarkPulse asks
	// (an act, not a lure), so the fourth and the three equal lamps come and go together (week 2: the mark is on lures only, so neither)
	void FourthLamp(const US47Main* M, int32 Night, double T, double Period, FS47UfoPresentation::FFrame& Fr)
	{
		if (!M || !M->Freeform || !S47HiveMark::RestOn()) return;
		const S47HiveMark::FMark Mk = S47HiveMark::For(S47HiveMark::EChannel::Lights, Night, M->Freeform->Seed(), true, false);
		double Steps = 0, RadK = 1;
		if (!Mk.bShow || !S47HiveMark::LampSlot(Mk.Stage, Steps, RadK)) return;
		Fr.bFourth = true; Fr.FourthSteps = Steps; Fr.FourthRadiusK = RadK; Fr.FourthPulse = S47HiveMark::FourthLampPulse(Mk, T, Period);
		S47HiveMark::NoteShown(S47HiveMark::EChannel::Lights, Night);
	}
	// MARK-WORLD-SHOTS-20261203: the night the weekly pass's own lamps last pulsed in the Hive's mark (PassMarkedNight), read only
	int32 UcPassMarkedNight = 0;
	TAutoConsoleVariable<int32> CvStays(TEXT("s47.ufo.LandingStays"), 1, TEXT("UFO-CLOSE-20261203 (2): from night 15 a landing waits on the ground (lamps low, the gear and the animals near it disturbed) until the player is within 150 m, holds while looked at, and lifts straight up, fast and silent; close, a field record. 0: as before."));
	TAutoConsoleVariable<int32> CvCar(TEXT("s47.ufo.CarDiesCraft"), 1, TEXT("UFO-CLOSE-20261203 (3): from night 8 and 22:00, about half of car_dies: the craft hangs silent over the truck 2 to 4 s (light down through the windshield, the compass spins, the radio a bare carrier, the engine dies), then gone and the engine catches. Never with the truck pulse or a scripted stall. 0: as before."));
	TAutoConsoleVariable<int32> CvSaro(TEXT("s47.ufo.SaroWindows"), 1, TEXT("UFO-CLOSE-20261203 (4): week 3 on, rarely, inside SARO from 22:00: light floods in at every window from above, the frames' shadows sweep the floor, the screens roll, the lamps go out, then dark and the lamps come back. No taking. 0: as before."));

	const TCHAR* const CraftActs[] = { TEXT("close_pass"), TEXT("highway_ufo"), TEXT("car_light"), TEXT("landing"), TEXT("flyover") };

	TAutoConsoleVariable<int32> CvHorizon(TEXT("s47.ufo.CraftHorizon"), 1, TEXT("CRAFT-HORIZON-20261204 (RANKING N-03): 1 on foot the weekly craft first shows low over a known outline (the mesa, the land west of the station; else straight ahead) 0.7 to 2.6 km off in front of the view, stands there gliding until the player has looked at it 3 s (or 90 s pass), then comes in (the lamps dim and the crickets stop as it nears) and passes over as before. Not looked at in 90 s, or at the wheel: it passes as before. 0: exactly as before."));

	TAutoConsoleVariable<int32> CvHorizonGlow(TEXT("s47.ufo.CraftHorizonGlow"), 1, TEXT("CRAFT-HORIZON-20261205 (N-50): 1 the craft holding on the horizon is drawn about 58 px wide at 1080p (was 32), its lamps sized to it, its ground beam and white fill stronger with a slow pulse (about 6 s), so it reads as a craft and not a red smudge; it comes in as before. 0: exactly as before."));

	// N-47 (s47.perf.ActStart): the horizon's outline scan carried over frames (7 lines a frame), from the eye and feet of its first frame
	struct FHScan
	{
		bool bPending = false, bInit = false;
		int32 Stage = 0; // 0 over the picked outline, 1 straight ahead
		FVector Eye = FVector::ZeroVector, Me = FVector::ZeroVector, Fwd = FVector(0, 0, 1), At = FVector::ZeroVector;
		FString Id, Name;
		S47UfoClose::FRiseScan R;
		double Ms = 0;
	};
	struct FPass
	{
		FHScan Scan;
		bool bOn = false, bSeen = false;
		double T = 0, Side = 0, Alt = 0, NextRumble = 0, Nearest = 1e9, Clock = 0;
		FVector Origin = FVector::ZeroVector, Dir = FVector(1, 0, 0), LastFeet = FVector::ZeroVector;
		int32 Night = 0;
		FString Area;
		// CRAFT-HORIZON-20261204: from the horizon (bHorizon while it holds or comes in; bFromHorizon once it did, for the pass after)
		bool bHorizon = false, bFromHorizon = false, bHorizonSeen = false;
		S47UfoClose::FHorizon H;
		FVector HorizonAt = FVector::ZeroVector, InFrom = FVector::ZeroVector, Now = FVector::ZeroVector;
		FString HorizonId, HorizonName;
		S47Gaze::FWatcher Gaze;
		S47Gaze::FSampled Sight; // GAZE-RATE-20261205 (s47.perf.GazeRate): the horizon hold's sight (and indoors) drawn 10 times a second
	};
	struct FCar { bool bOn = false; int32 Serial = 0, Night = 0; double Hover = 3, NextRumble = 0; bool bStalled = false, bLit = false; };
	struct FLand
	{
		bool bOn = false, bClose = false, bRecorded = false, bLifting = false;
		int32 Serial = 0, Night = 0;
		double NextRumble = 0, Clock = 0;
		S47UfoClose::FStay S;
	};
	struct FSaro { bool bOn = false, bWay = false; double T = 0, Clock = 0, NextRumble = 0; FVector From = FVector::ZeroVector; int32 Night = 0, Pane = INDEX_NONE; };
	struct FState
	{
		US47Main* For = nullptr;
		const FS47FreeformSession* Session = nullptr; // a new game or a save opened: everything here starts afresh
		int32 SessionSeed = 0;
		double LastClock = -1;
		TUniquePtr<FS47UfoPresentation> Ufo;
		TWeakObjectPtr<AS47Web> UfoWeb;
		TSharedPtr<FS47OutsideLight> Flood;
		FPass P;
		FCar C;
		TSet<int32> CarHad;
		FLand L;
		FSaro W;
		int32 PassDoneNight = 0, SaroDoneNight = 0, CompassNight = 0;
		TMap<int32, double> Plans;
		TSet<int32> Shown; // nights a craft passed this session (with the findings, the week's count)
		bool bCompassHeld = false;
	};
	// never destroyed: the presentation and the massive light hold engine components (no static destructor at exit)
	FState& G() { static FState* S = new FState(); return *S; }

	bool Alive(const US47Main* M) { return M && M->Freeform && M->Freeform->Active() && M->Web && M->Player; }
	double NightHourNow(const US47Main* M) { return FS47Happenings::NightHour(M->Freeform->Clock()); }
	int32 NightNow(const US47Main* M) { return FS47FreeformSession::NightOf(M->Freeform->Clock()); }
	FString Hm(double Clock)
	{
		const double S = FMath::Fmod(FMath::Fmod(Clock, 86400.) + 86400., 86400.);
		const int32 Mins = int32(S / 60.);
		return FString::Printf(TEXT("%02d:%02d"), (Mins / 60) % 24, Mins % 60);
	}
	FS47UfoPresentation* Ufo(US47Main* M)
	{
		FState& S = G();
		if (!M || !M->Web) return nullptr;
		if (!S.Ufo || S.UfoWeb.Get() != M->Web.Get()) { S.Ufo = MakeUnique<FS47UfoPresentation>(M->Web.Get()); S.UfoWeb = M->Web.Get(); }
		return S.Ufo.Get();
	}
	FS47OutsideLight* Flood(US47Main* M)
	{
		FState& S = G();
		if (!S.Flood || S.For != M) { S.Flood = MakeShared<FS47OutsideLight>(M); S.For = M; }
		return S.Flood.Get();
	}
	// where the player is: the cab at the wheel, else the feet
	FVector Feet(const US47Main* M)
	{
		if (M->World && M->World->bDriving) if (const FS47DriveController* D = M->World->CabDrive()) return D->Pos;
		return FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z);
	}
	bool Looking(const US47Main* M, const FVector& At, double Far, double CosHalf = .82)
	{
		const FS47Cam Cam = FS47Cam::Of(M->Player);
		const FVector To = At - Cam.Pos;
		const double D = To.Size();
		return D > 1 && D < Far && FVector::DotProduct(To / D, Cam.Forward.GetSafeNormal()) > CosHalf;
	}
	bool Indoors(const US47Main* M)
	{
		if (M->World && M->World->bDriving) return false;
		const FS47FreeformSession& F = *M->Freeform;
		return FS47FieldRadio::InSaroBuilding(M) || (F.Taken && F.Taken->Indoors());
	}
	// another event, a scene, a taking, the week's case, the massive light already up, a power cut in the sky
	bool Held(US47Main* M)
	{
		const FS47FreeformSession& F = *M->Freeform;
		if (F.InTutorial() || F.Held() || F.Dead() || F.SkyCutLive()) return true;
		if (F.Happenings && F.Happenings->EventOn()) return true;
		if (F.Director && F.Director->Busy()) return true;
		if (F.Taken && F.Taken->Busy()) return true;
		if (M->HighwayUfo && M->HighwayUfo->Busy()) return true;
		if (FS47ScriptPlayer::Busy(M) || FS47WeekCase::Holds(M)) return true;
		if (S47RockLanding::Busy()) return true; // ROCK-LANDING-20261205 (N-45): one craft at a time
		if (S47NightTally::Busy()) return true;
		return FS47OutsideLight::AnyShown();
	}
	// a pass came that night, seen (its record) or not (its quiet mark): kept through Continue
	bool PassHad(const US47Main* M, int32 Night)
	{
		return M->Freeform->HasFinding(FString::Printf(TEXT("lights_trace_craft_d%d"), Night)) || M->Freeform->HasFinding(S47UfoClose::PassKey(Night));
	}
	bool SaroHad(const US47Main* M, int32 Night)
	{
		return M->Freeform->HasFinding(FString::Printf(TEXT("lights_trace_saro_d%d"), Night)) || M->Freeform->HasFinding(S47UfoClose::SaroKey(Night));
	}
	int32 ShownThisWeek(const US47Main* M, int32 Night)
	{
		int32 First = 0, Last = 0;
		S47UfoClose::WeekSpan(Night, First, Last);
		int32 N = 0;
		for (int32 I = First; I <= Last && I < Night; ++I)
			if (G().Shown.Contains(I) || PassHad(M, I) || S47RockLanding::HadNight(M, I)) ++N; // ROCK-LANDING-20261205: the landing at the rock is week 2's craft once set
		return N;
	}
	void PostReal(US47Main* M, const TCHAR* Id, const FVector& At, double Severity, double Reach, double Seconds, bool bComing)
	{
		if (!M->Omen) return;
		FS47OmenSource Src; Src.Id = Id; Src.At = At; Src.Severity = Severity; Src.Reach = Reach; Src.bComing = bComing;
		M->Omen->Post(Src, Seconds);
	}
	void Unpost(US47Main* M, const TCHAR* Id) { if (M && M->Omen) { FS47OmenSource Src; Src.Id = Id; M->Omen->Post(Src, 0); } }
	// the compass on the dash turns round and round while something is over it (only while nobody else pulls it: Story's own is Away's)
	void SpinCompass(US47Main* M, double T, bool bOn)
	{
		FState& S = G();
		FS47Truck* Tr = M && M->World ? M->World->CabTruck() : nullptr;
		if (!Tr) { S.bCompassHeld = false; return; }
		if (bOn) { Tr->CompassPull = FS47Truck::FPull{ FMath::Fmod(T * 260., 360.), 1. }; S.bCompassHeld = true; }
		else if (S.bCompassHeld) { Tr->CompassPull.Reset(); S.bCompassHeld = false; }
	}

	// ---------- 1 the pass ----------
	// the old line: across the way the player looks, a little ahead: it comes from one side of the view
	void OldLine(US47Main* M, FPass& P)
	{
		const FS47FreeformSession& F = *M->Freeform;
		P.Origin = Feet(M); P.LastFeet = P.Origin;
		const FS47Cam Cam = FS47Cam::Of(M->Player);
		const FVector Fwd = FVector(Cam.Forward.X, 0, Cam.Forward.Z).GetSafeNormal();
		const FVector Across = FVector(-Fwd.Z, 0, Fwd.X);
		const bool bLeft = FS47NightRhythm::Roll(F.Seed(), P.Night, 0x55464f4cu) < .5f;
		P.Dir = Fwd.IsNearlyZero() ? FVector(1, 0, 0) : (bLeft ? Across : -Across);
		P.Origin += Fwd * 12.; // over ground the player sees
	}
	// CRAFT-HORIZON-20261204: the ground's height under a point of the scene (as S47FarmAnchors' own: a trace straight down, the first
	// visible part of the area shown); FallbackY when nothing is met
	double GroundUnder(US47Main* M, double X, double Z, double FallbackY, bool* bOutHit = nullptr)
	{
		if (bOutHit) *bOutHit = false;
		UWorld* World = M && M->Web ? M->Web->GetWorld() : nullptr;
		if (!World) return FallbackY;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(S47UfoHorizonGround), true);
		const FVector From = S47Three::ToUE(FVector(X, FallbackY + 1500., Z)), To = S47Three::ToUE(FVector(X, FallbackY - 1500., Z));
		for (int32 K = 0; K < 8; ++K)
		{
			FHitResult Hit;
			if (!World->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Q)) return FallbackY;
			UPrimitiveComponent* C = Hit.GetComponent();
			if (!C || (C->IsVisible() && !C->bHiddenInGame && !M->Web->OutOfArea(C))) { if (bOutHit) *bOutHit = true; return S47Three::ToThree(Hit.ImpactPoint).Y; }
			Q.AddIgnoredComponent(C);
		}
		return FallbackY;
	}
	// the known outlines of the area (the scene's terms; only the station's land has them: the farm's mesa and the land west of the
	// station. Not the dish row: its middle is only 70 m from the building, no horizon)
	void HorizonCands(US47Main* M, TArray<S47UfoClose::FHorizonCand>& Out)
	{
		const FString Area = M->Web->Area();
		if (Area != TEXT("saro")) return;
		const S47FarmAnchors::FAnchor& Mesa = S47FarmAnchors::MesaCached();
		if (Mesa.bStage) Out.Add({ S47OpenLand::FromRoad(Area, Mesa.StageX, Mesa.StageZ), TEXT("farm:mesa_light"), TEXT("the mesa") });
		const S47SaroAnchors::FAnchor& West = S47SaroAnchors::Get(S47SaroAnchors::EAnchor::RoofWest);
		Out.Add({ FVector(West.StageX, 0, West.StageZ), TEXT("saro:roof_west"), TEXT("the land west of the station") });
	}
	// GAZE-RATE-20261205 (s47.perf.GazeRate): asked every call (PhotoParts' filter: shown, visible, Lamp4 lit, the hull's frame), so
	// always the very list of 0; with 1 the result goes into one kept array (asked only at the 10 Hz draws and the outline's rise)
	TArrayView<UPrimitiveComponent* const> CraftParts()
	{
		static TArray<UPrimitiveComponent*> Kept;
		FS47UfoPresentation* U = G().Ufo.Get();
		if (!U) Kept.Reset();
		else if (S47Gaze::RateOn()) U->PhotoPartsInto(Kept);
		else { Kept.Reset(); for (UStaticMeshComponent* C : U->PhotoParts()) Kept.Add(C); }
		return TArrayView<UPrimitiveComponent* const>(Kept);
	}
	bool ClearLine(US47Main* M, const FVector& From, const FVector& To, TArrayView<UPrimitiveComponent* const> Ignore, double SlackUE)
	{
		return S47Gaze::ClearTo(M->Web.Get(), S47Three::ToUE(From), S47Three::ToUE(To), Ignore, SlackUE);
	}
	// over the outline: from just over the ground there, raised until the eye's line to it clears the ground's edge, then HorizonUpM more.
	// False (OutY untouched): no ground met there, or no clear line within 300 m of rise (it would hang hidden behind the outline)
	bool OverOutline(US47Main* M, const FVector& Eye, const FVector& At, double FeetY, double& OutY)
	{
		bool bHit = false;
		double Y = GroundUnder(M, At.X, At.Z, FeetY, &bHit) + 5.;
		if (!bHit) return false;
		const TArrayView<UPrimitiveComponent* const> Ignore = CraftParts();
		S47UfoClose::FRiseScan R; R.Y = Y;
		S47UfoClose::RiseStep(R, MAX_int32, [&](double Yy) { return ClearLine(M, Eye, FVector(At.X, Yy, At.Z), Ignore, 2000.); });
		if (!R.bFound) return false;
		OutY = FMath::Max(R.Y, Eye.Y) + S47UfoClose::HorizonUpM;
		return true;
	}
	// the horizon is set up (both ways of scanning end here)
	void SetHorizon(FPass& P, const FVector& At, bool bOutline, const FString& Id, const FString& Name, const FVector& Me)
	{
		P.bHorizon = true; P.H = S47UfoClose::FHorizon(); P.HorizonAt = At; P.Now = At;
		P.HorizonId = bOutline ? Id : FString(TEXT("ahead"));
		P.HorizonName = bOutline ? Name : FString(TEXT("the land ahead"));
		P.Gaze.Begin(TEXT("ufo:horizon"), TEXT("craft"), P.HorizonId, P.Night);
		UE_LOG(LogTemp, Display, TEXT("S47: ufo close: the craft shows on the horizon over %s, %.0f m off, %.0f m over the player's feet"),
			*P.HorizonId, FVector2D(At.X - Me.X, At.Z - Me.Z).Size(), At.Y - Me.Y);
	}
	// N-47: up to 7 lines of the scan (a third of the 21); true when it is over and the horizon is set (or given up: no horizon)
	bool StepScan(US47Main* M, FPass& P)
	{
		FHScan& H = P.Scan;
		if (!H.bPending) return false;
		const double T0 = FPlatformTime::Seconds();
		int32 Budget = 7;
		const TArrayView<UPrimitiveComponent* const> Ignore = CraftParts();
		bool bEnd = false, bOutline = false;
		while (Budget > 0 && !bEnd)
		{
			if (!H.bInit)
			{
				bool bHit = false;
				const double Y = GroundUnder(M, H.At.X, H.At.Z, H.Me.Y, &bHit) + 5.;
				H.bInit = true; H.R = S47UfoClose::FRiseScan(); H.R.Y = Y; H.R.bDone = !bHit;
			}
			Budget -= S47UfoClose::RiseStep(H.R, Budget, [&](double Yy) { return ClearLine(M, H.Eye, FVector(H.At.X, Yy, H.At.Z), Ignore, 2000.); });
			if (!H.R.bDone) break;
			if (H.R.bFound) { H.At.Y = FMath::Max(H.R.Y, H.Eye.Y) + S47UfoClose::HorizonUpM; bOutline = H.Stage == 0; bEnd = true; }
			else if (H.Stage == 0) { H.Stage = 1; H.At = S47UfoClose::HorizonAhead(H.Me, H.Fwd); H.bInit = false; }
			else { H.At.Y = S47UfoClose::HorizonSkyY(H.Eye.Y); bEnd = true; }
		}
		H.Ms += (FPlatformTime::Seconds() - T0) * 1000.;
		if (!bEnd) return false;
		H.bPending = false;
		SetHorizon(P, H.At, bOutline, H.Id, H.Name, H.Me);
		S47Gaze::LogActStart(TEXT("ufoclose"), H.Ms);
		return true;
	}
	bool BeginHorizon(US47Main* M, FPass& P)
	{
		if (!S47UfoClose::CraftHorizonOn() || (M->World && M->World->bDriving)) return false;
		const FVector Me = Feet(M);
		const FS47Cam Cam = FS47Cam::Of(M->Player);
		TArray<S47UfoClose::FHorizonCand> Cands;
		HorizonCands(M, Cands);
		const int32 I = S47UfoClose::HorizonPick(Me, Cam.Forward, Cands);
		FVector At = I != INDEX_NONE ? Cands[I].At : S47UfoClose::HorizonAhead(Me, Cam.Forward);
		if (S47Gaze::ActStartOn())
		{
			// N-47: the same scan from this frame's eye and feet, carried over three frames (the craft shows up to two frames later)
			FHScan& H = P.Scan;
			H = FHScan();
			H.bPending = true; H.Eye = Cam.Pos; H.Me = Me; H.Fwd = Cam.Forward;
			H.Stage = I != INDEX_NONE ? 0 : 1;
			H.At = I != INDEX_NONE ? Cands[I].At : S47UfoClose::HorizonAhead(Me, Cam.Forward);
			if (I != INDEX_NONE) { H.Id = Cands[I].Id; H.Name = Cands[I].Name; }
			StepScan(M, P);
			return true;
		}
		bool bOutline = I != INDEX_NONE && OverOutline(M, Cam.Pos, At, Me.Y, At.Y);
		if (!bOutline)
		{
			// no outline in front, or it would hang hidden behind it: straight ahead, over the ground there, or clearly over the skyline
			At = S47UfoClose::HorizonAhead(Me, Cam.Forward);
			if (!OverOutline(M, Cam.Pos, At, Me.Y, At.Y)) At.Y = S47UfoClose::HorizonSkyY(Cam.Pos.Y);
		}
		SetHorizon(P, At, bOutline, bOutline ? Cands[I].Id : FString(), bOutline ? Cands[I].Name : FString(), Me);
		return true;
	}
	// the craft's frame while it holds or comes in (the pass's own frame after)
	void ShowHorizon(US47Main* M, FPass& P, double Opacity, double Beam)
	{
		FS47UfoPresentation* U = Ufo(M);
		if (!U) return;
		const double Age = P.H.Held + P.H.In;
		FS47UfoPresentation::FFrame Fr;
		Fr.Position = P.Now;
		Fr.GroundTarget = FVector(P.Now.X, P.Now.Y - 40., P.Now.Z);
		const double Turn = Age * .55;
		Fr.Forward = FVector(FMath::Sin(Turn), 0, FMath::Cos(Turn));
		Fr.Seconds = Age; Fr.Opacity = Opacity;
		// far off it keeps 25 to 40 px on the screen (HorizonWidth), back to its own 14 m as it comes in; its lights stay a 14 m craft's
		Fr.Width = S47UfoClose::HorizonWidth(FVector::Dist(FS47Cam::Of(M->Player).Pos, P.Now));
		// N-50: the last second of the approach settles on the pass's own 14 m, so the size does not pop when the pass takes over
		if (S47UfoClose::HorizonGlowOn() && P.H.Phase == S47UfoClose::EHorizon::Approach)
		{
			const double Tail = FMath::Clamp((P.H.In - (S47UfoClose::ApproachSeconds - 1.)) / 1., 0., 1.);
			Fr.Width = FMath::Lerp(Fr.Width, 14., Tail * Tail * (3. - 2. * Tail));
		}
		Fr.LightWidth = S47UfoClose::HorizonLightWidth(Fr.Width);
		bool bPassMarked = false;
		const double Pulse = MarkPulse(M, P.Night, Age, .55, .5 + .5 * FMath::Sin(Age * 2.4), &bPassMarked);
		if (bPassMarked) UcPassMarkedNight = P.Night;
		// N-50: held far off (Beam .2) the ground patch is HorizonGlowBeam, on a slow pulse; coming in it follows Beam as before
		const double Slow = S47UfoClose::HorizonPulse(Age);
		const double BeamUse = S47UfoClose::HorizonGlowOn() ? FMath::Max(Beam, S47UfoClose::HorizonGlowBeam * (1. - P.H.In / S47UfoClose::ApproachSeconds)) : Beam;
		Fr.Beam = BeamUse * Pulse * Slow; Fr.NearWhite = .25 * Pulse * (S47UfoClose::HorizonGlowOn() ? 1.6 * Slow : 1.);
		Fr.bCalm = M->Flow && M->Flow->bCalmFlash;
		FourthLamp(M, P.Night, Age, .55, Fr);
		U->Show(Fr);
	}
	// true while the horizon holds the pass (the pass's own step waits); false once it is over (it came in, or gave up: the old line)
	bool StepHorizon(US47Main* M, FPass& P, double Dt, const FVector& FeetNow)
	{
		if (!P.bHorizon) return false;
		const S47UfoClose::EHorizon Was = P.H.Phase;
		bool bLooking = false;
		if (Was == S47UfoClose::EHorizon::Hold)
		{
			P.Now = S47UfoClose::HorizonHold(P.HorizonAt, FeetNow, P.H.Held);
			// GAZE-RATE-20261205 (s47.perf.GazeRate): the trace and the roof check drawn 10 times a second, the last held between
			if (P.Sight.Due(Dt))
			{
				const FS47Cam Cam = FS47Cam::Of(M->Player);
				const TArrayView<UPrimitiveComponent* const> Ignore = CraftParts();
				const FVector Pts[] = { P.Now };
				const S47Gaze::FSight Sight = S47Gaze::Sees(Cam.Pos, Cam.Forward, Pts, S47Gaze::GlanceDeg, S47UfoClose::HorizonMaxM + 800.,
					[M, Ignore](const FVector& A, const FVector& B) { return ClearLine(M, A, B, Ignore, 1500.); });
				// indoors nothing counts (not through the glass either): the gaze line and the coming-in agree
				P.Sight.Keep(Indoors(M) ? S47Gaze::FSight() : Sight);
			}
			const S47Gaze::FSight& Sight = P.Sight.Last;
			P.Gaze.Tick(Dt, Sight);
			bLooking = Sight.bClear && Sight.OffDeg >= 0 && Sight.OffDeg <= S47Gaze::SeenDeg;
		}
		else P.Sight.Reset();
		S47UfoClose::HorizonStep(P.H, Dt, bLooking, M->World && M->World->bDriving);
		if (!P.bHorizonSeen && P.H.Seen >= S47Gaze::SeenSecs) P.bHorizonSeen = true; // (seen as a pass only by the pass's own look)
		const double Off = FVector2D(P.Now.X - FeetNow.X, P.Now.Z - FeetNow.Z).Size();
		if (P.H.Phase == S47UfoClose::EHorizon::GiveUp)
		{
			// never looked at (or the player took the wheel): gone from there, and the pass comes as before
			if (P.Gaze.bActive) P.Gaze.End();
			if (G().Ufo) G().Ufo->Hide();
			UE_LOG(LogTemp, Display, TEXT("S47: ufo close: horizon over %s, gaze %.1fs in %.0fs, gave up: the pass as before"), *P.HorizonId, P.H.Seen, P.H.Held);
			P.bHorizon = false;
			OldLine(M, P);
			P.T = 0;
			return true;
		}
		if (Was == S47UfoClose::EHorizon::Hold && P.H.Phase == S47UfoClose::EHorizon::Approach)
		{
			// seen: it comes in, from where it stood to where the pass begins, the line running from it over the player
			if (P.Gaze.bActive) P.Gaze.End();
			P.InFrom = P.Now;
			const FVector Line = FVector(FeetNow.X - P.Now.X, 0, FeetNow.Z - P.Now.Z).GetSafeNormal();
			P.Dir = Line.IsNearlyZero() ? P.Dir : Line;
			P.Origin = FeetNow;
			UE_LOG(LogTemp, Display, TEXT("S47: ufo close: horizon over %s, gaze seen %.1fs, then over (%.0f m off, held %.0fs)"), *P.HorizonId, P.H.Seen, Off, P.H.Held);
		}
		if (P.H.Phase == S47UfoClose::EHorizon::Over)
		{
			P.bHorizon = false; P.bFromHorizon = true;
			P.T = S47UfoClose::BeforeSeconds; // the stillness came with it: the pass itself now
			return false;
		}
		if (P.H.Phase == S47UfoClose::EHorizon::Approach)
		{
			P.Now = S47UfoClose::ApproachAt(P.InFrom, S47UfoClose::PassAt(P.Origin, P.Dir, P.Side, P.Alt, 0.), P.H.In);
			// coming: the night goes still before it (a source only coming), the lamps and the crickets take it on the pass curve
			PostReal(M, TEXT("ufo:craft"), P.Now, .6, 260, .6, true);
			ShowHorizon(M, P, 1., .3);
			return true;
		}
		ShowHorizon(M, P, FMath::Clamp(P.H.Held / 1.5, 0., 1.), .2);
		return true;
	}
	void EndPass(US47Main* M, const TCHAR* Why)
	{
		FState& S = G();
		FPass& P = S.P;
		if (!P.bOn) return;
		P.bOn = false; P.Scan.bPending = false;
		if (S.Ufo) S.Ufo->Hide();
		Unpost(M, TEXT("ufo:craft"));
		S47NightTally::End(S47LoudSlots::ESys::Craft, TEXT("pass"), P.bHorizon ? TEXT("horizon broken off") : Why);
		if (P.Gaze.bActive) P.Gaze.End(); // CRAFT-HORIZON-20261204: its gaze line, if it still held on the horizon
		if (P.bHorizon)
		{
			// broken off on the horizon or coming in (the player left, the session ended): not shown, not seen, no record; the night's
			// craft may come again (its slot stays taken: the same act asks again)
			S.Shown.Remove(P.Night);
			if (S.PassDoneNight == P.Night) S.PassDoneNight = 0;
			UE_LOG(LogTemp, Display, TEXT("S47: ufo close: the craft on the horizon over %s is gone (%s) before it came in, night %d: not counted, it may come again"), *P.HorizonId, Why, P.Night);
			return;
		}
		// what is on paper after: the dry voice, no thought now (round-2 critique). Not seen: only what the gear and the night did, kept
		// quietly (it counts toward the week's craft through Continue)
		if (Alive(M) && P.bSeen)
			M->Freeform->RecordEvidence(FString::Printf(TEXT("lights_trace_craft_d%d"), P.Night),
				FString::Printf(TEXT("%sSomething went over low at %s, slow, %d feet up or less. No sound at all. Lamps under it turning. The lamp and the radio went while it was over. About %d seconds."),
					P.bHorizonSeen && P.bFromHorizon && P.T - S47UfoClose::BeforeSeconds >= S47UfoClose::PassSeconds * .5 ? *FString::Printf(TEXT("It stood low over %s first, a long way off, and came in once I had looked at it. "), *P.HorizonName) : TEXT(""),
					*Hm(P.Clock), int32(FMath::RoundToDouble(P.Alt * 3.28 / 50.) * 50.), int32(S47UfoClose::PassSeconds)));
		else if (Alive(M) && P.T >= S47UfoClose::BeforeSeconds)
			M->Freeform->RecordEvidence(S47UfoClose::PassKey(P.Night),
				FString::Printf(TEXT("The lamp and the radio went dead at %s for about twenty seconds, and the crickets stopped. Nothing to see."), *Hm(P.Clock)));
		UE_LOG(LogTemp, Display, TEXT("S47: ufo close: the craft pass ends (%s), night %d, nearest %.0f m, %s"), Why, P.Night, P.Nearest, P.bSeen ? TEXT("seen: a field record") : TEXT("not seen"));
	}
	void StartPass(US47Main* M, int32 Night)
	{
		FState& S = G();
		FPass& P = S.P;
		const FS47FreeformSession& F = *M->Freeform;
		P = FPass();
		P.bOn = true; P.Night = Night; P.Clock = F.Clock(); P.Area = M->Web->Area();
		OldLine(M, P);
		S47UfoClose::PassShape(F.Seed(), Night, P.Side, P.Alt);
		BeginHorizon(M, P); // CRAFT-HORIZON-20261204 (s47.ufo.CraftHorizon; 0 or at the wheel: nothing, as before)
		S.PassDoneNight = Night; S.Shown.Add(Night);
		UE_LOG(LogTemp, Display, TEXT("S47: ufo close: a craft passes over the player, night %d %s, %.0f m off, %.0f m up%s"), Night, *Hm(P.Clock), P.Side, P.Alt,
			S.Plans.Contains(Night) ? TEXT(" (the Hive's)") : S47UfoClose::HivePlansCraft(Night) ? TEXT(" (a Hive craft night)") : TEXT(""));
	}
	void StepPass(US47Main* M, double Dt)
	{
		FState& S = G();
		FPass& P = S.P;
		if (!P.bOn) return;
		if (!Alive(M) || M->Web->Area() != P.Area || !S47UfoClose::CraftWeeklyOn()) { EndPass(M, TEXT("left")); return; }
		// at the wheel it paces the truck (the old road story): its line moves on with the cab
		const FVector FeetNow = Feet(M);
		if (M->World && M->World->bDriving) P.Origin += FVector(FeetNow.X - P.LastFeet.X, 0, FeetNow.Z - P.LastFeet.Z);
		P.LastFeet = FeetNow;
		if (P.Scan.bPending) { StepScan(M, P); return; } // N-47: the scan goes on (the pass waits, as it does while the horizon holds)
		if (StepHorizon(M, P, Dt, FeetNow)) return; // CRAFT-HORIZON-20261204: it holds on the horizon or comes in
		P.T += Dt;
		const double T = P.T - S47UfoClose::BeforeSeconds;
		const FVector At = S47UfoClose::PassAt(P.Origin, P.Dir, P.Side, P.Alt, FMath::Max(0., T));
		if (T < 0)
		{
			// before it: the night goes still (a source only coming: the crickets stop, the floor under the bed drops to nothing)
			PostReal(M, TEXT("ufo:craft"), At, .6, 260, .6, true);
			return;
		}
		if (T >= S47UfoClose::PassSeconds) { EndPass(M, TEXT("gone")); return; }
		const FVector Me = Feet(M);
		const double Dist = FVector::Dist(At, Me);
		P.Nearest = FMath::Min(P.Nearest, Dist);
		const double Near = FMath::Clamp(1. - (Dist - P.Alt) / 120., 0., 1.);
		PostReal(M, TEXT("ufo:craft"), At, .65, 280, .6, false);
		if (FS47UfoPresentation* U = Ufo(M))
		{
			FS47UfoPresentation::FFrame Fr;
			Fr.Position = At;
			Fr.GroundTarget = FVector(At.X, Me.Y, At.Z);
			const double Turn = P.T * .55; // the hull turns slowly: its lamps go round
			Fr.Forward = FVector(FMath::Sin(Turn), 0, FMath::Cos(Turn));
			Fr.Seconds = P.T; Fr.Width = 14;
			Fr.Opacity = P.bFromHorizon ? S47UfoClose::HorizonPassOpacity(T) : S47UfoClose::PassOpacity(T);
			bool bPassMarked = false;
			const double Pulse = MarkPulse(M, P.Night, P.T, .55, .5 + .5 * FMath::Sin(P.T * 2.4), &bPassMarked);
			if (bPassMarked) UcPassMarkedNight = P.Night;
			Fr.Beam = .15 + .35 * Near * Pulse; Fr.NearWhite = .25 + .45 * Near * Pulse;
			Fr.bCalm = M->Flow && M->Flow->bCalmFlash;
			FourthLamp(M, P.Night, P.T, .55, Fr);
			U->Show(Fr);
		}
		// felt in the chest while it is over: long, low, soft (RUMBLE Low)
		if (Dist < S47UfoClose::NearM + 30 && P.T >= P.NextRumble) { S47Rumble::Pulse(M, float(.3 + .3 * Near), 1.4f, S47Rumble::Low); P.NextRumble = P.T + 1.3; }
		if (!P.bSeen && Looking(M, At, 400, .78)) P.bSeen = true;
	}

	// ---------- 4 the windows ----------
	void EndSaro(US47Main* M)
	{
		FState& S = G();
		if (!S.W.bOn) return;
		S.W.bOn = false;
		if (S.Flood) { S.Flood->SetAir(0, FVector::ZeroVector, FLinearColor::White, true); S.Flood->Hide(); }
		Unpost(M, TEXT("ufo:saro"));
		S47NightTally::End(S47LoudSlots::ESys::Flood, TEXT("saro_windows"), TEXT("windows cleared"));
		// broken off before its end: kept quietly, so that Continue does not bring it again tonight
		if (Alive(M) && S47UfoClose::SaroPhase(S.W.T) != S47UfoClose::ESaro::Done && S.W.T >= S47UfoClose::SaroBefore)
			M->Freeform->RecordEvidence(S47UfoClose::SaroKey(S.W.Night), FString::Printf(TEXT("The control room lamps went out at %s and came back by themselves."), *Hm(S.W.Clock)));
		UE_LOG(LogTemp, Display, TEXT("S47: ufo close: the light at SARO's windows is gone, the lamps back"));
	}
	void StepSaro(US47Main* M, double Dt)
	{
		FState& S = G();
		FSaro& W = S.W;
		if (!W.bOn) return;
		if (!Alive(M) || M->Web->Area() != TEXT("saro") || !FS47FieldRadio::InSaroBuilding(M) || !S47UfoClose::SaroWindowsOn()) { EndSaro(M); return; }
		W.T += Dt;
		const S47UfoClose::ESaro Ph = S47UfoClose::SaroPhase(W.T);
		const FVector Chest(M->Player->Pos.X, M->Player->FloorY + 1.25, M->Player->Pos.Z);
		const FVector Over(Chest.X, Chest.Y + 40, FS47WindowWarn::GlassZ - 25);
		if (Ph == S47UfoClose::ESaro::Done)
		{
			EndSaro(M);
			// on paper after: what it did to the room, no word of what it was
			M->Freeform->RecordEvidence(FString::Printf(TEXT("lights_trace_saro_d%d"), W.Night),
				FString::Printf(TEXT("Light at every window of the control room at once at %s, from above, about ten seconds. The screens rolled and the lamps went out. Dark after, then the lamps came back on by themselves."), *Hm(W.Clock)));
			return;
		}
		if (Ph == S47UfoClose::ESaro::Before) { PostReal(M, TEXT("ufo:saro"), Over, .55, 160, .6, true); return; }
		PostReal(M, TEXT("ufo:saro"), Over, .6, 180, .6, false); // the screens roll with it (the interference reads the gear), the gear goes
		if (Ph == S47UfoClose::ESaro::Flood && W.T >= W.NextRumble) { S47Rumble::Pulse(M, .4f, 1.5f, S47Rumble::Low); W.NextRumble = W.T + 1.4; }
		FS47OutsideLight* L = Flood(M);
		if (!L) return;
		FS47OutsideLight::FFrame Fr;
		const double Ft = W.T - S47UfoClose::SaroBefore;
		Fr.Aim = Chest; Fr.From = FS47OutsideLight::Swept(W.From, Chest, Ft * 1.6); // the frames' shadows sweep the floor
		Fr.Color = FLinearColor(.86f, .9f, 1.f); Fr.K = S47UfoClose::SaroK(W.T); Fr.Seconds = Ft;
		// HIVE-MARK-20261203: the flood's pulse in the mark (SaroK's own pulse stays when it is not shown)
		if (Ph == S47UfoClose::ESaro::Flood) { const double Mp = MarkPulse(M, W.Night, Ft, .6, -1.); if (Mp >= 0.) Fr.K = Fr.K / FMath::Max(.6, .8 + .2 * FMath::Sin(Ft * 3.1)) * (.8 + .2 * Mp); }
		Fr.bKeepPower = true; // the lamps near the room go out with it; SARO's power is not its to cut, nor to give back early
		L->Show(Fr); // (K 0 in the dark: the lamps stay out until Hide gives them back)
		L->SetAir(Ph == S47UfoClose::ESaro::Flood ? FMath::Min(1., Ft / 1.5) * .8 : 0., Chest - FVector(0, .15, 0), Fr.Color, true);
	}
	void TryStartSaro(US47Main* M, int32 Night, double Hour)
	{
		FState& S = G();
		if (S.W.bOn || S.SaroDoneNight == Night || !S47UfoClose::SaroWindowsOn() || Night < S47UfoClose::SaroFromNight || Night > 30) return;
		// N-39 (s47.perf.LedgerCache): the hour and the seed first (plain numbers), the findings (two strings built) after; the same verdict
		const bool bCache = S47Dread30::LedgerCache();
		if (!bCache && SaroHad(M, Night)) return;
		if (M->Freeform->Attention && M->Freeform->Attention->Visiting()) return; // a visit at the station has the night
		if (!S47UfoClose::HoursOk(Night, Hour) || !S47UfoClose::SaroTonight(M->Freeform->Seed(), Night)) return;
		if (bCache && SaroHad(M, Night)) return;
		// its hour: drawn by the seed between 22:30 and 03:00
		if (Hour < 22.5 + 4.5 * FS47NightRhythm::Roll(M->Freeform->Seed(), Night, 0x53524f48u)) return;
		if (M->Web->Area() != TEXT("saro") || !FS47FieldRadio::InSaroBuilding(M) || Held(M) || S.P.bOn || M->Freeform->PowerFault()) return;
		// LIGHTS-ONE-20261203 (s47.lights.NoOverlap): once a game, and only as the night's one light act (the Hive's pick holds the night);
		// asked only once its night, hour and place have come (the findings are read back at most once a frame then)
		if (S47LightAct::NoOverlap())
		{
			bool bHadBefore = S.SaroDoneNight > 0 && S.SaroDoneNight != Night;
			for (int32 Before = S47UfoClose::SaroFromNight; Before < Night && !bHadBefore; ++Before) bHadBefore |= SaroHad(M, Before);
			if (!S47LightAct::WindowsWith(true, bHadBefore) || !S47LightAct::May(TEXT("saro_windows"), Night, Hour)) return;
		}
		const FVector Chest(M->Player->Pos.X, M->Player->FloorY + 1.25, M->Player->Pos.Z);
		// from above the north glass first (S47WindowWarn's plane and panes), else any window that reaches the player
		FVector From;
		bool bWay = FS47OutsideLight::FindWayInToward(M, Chest, FVector(0, 0, -1), 70, 30, From);
		if (!bWay) bWay = FS47OutsideLight::FindWayIn(M, Chest, From);
		if (!bWay) return; // no glass reaches them here: later, from another room
		int32 Pane = INDEX_NONE;
		if (From.Z < FS47WindowWarn::GlassZ && Chest.Z > FS47WindowWarn::GlassZ)
		{
			const double K = (FS47WindowWarn::GlassZ - Chest.Z) / (From.Z - Chest.Z);
			Pane = FS47WindowWarn::PaneAt(Chest + (From - Chest) * K);
		}
		// LOUD-SLOTS-20261203 (s47.hive.LoudSlots): the flood needs the night's loud slot; refused, it may come on a later night (once a game)
		if (!S47LoudSlots::May(S47LoudSlots::ESys::Flood, Night, Hour, false, TEXT("saro_windows"))) return;
		S47LoudSlots::Took(S47LoudSlots::ESys::Flood, Night, false, TEXT("saro_windows")); // (nothing below stops it: it begins now)
		S.SaroDoneNight = Night;
		S47LightAct::Note(TEXT("saro_windows"), Night);
		S.W = FSaro(); S.W.bOn = true; S.W.bWay = true; S.W.From = From; S.W.Night = Night; S.W.Clock = M->Freeform->Clock(); S.W.Pane = Pane;
		UE_LOG(LogTemp, Display, TEXT("S47: ufo close: light at SARO's windows from above, night %d %s (north pane %d)"), Night, *Hm(S.W.Clock), Pane);
	}
}

// ---------------------------------------------------------------- switches
bool S47UfoClose::CraftWeeklyOn() { return S47UfoCloseLocal::CvWeekly.GetValueOnGameThread() > 0; }
bool S47UfoClose::HiveWiredOn() { return S47UfoCloseLocal::CvWired.GetValueOnGameThread() > 0 && S47HiveAuthor::LureHookOn(); }
bool S47UfoClose::LandingStaysOn() { return S47UfoCloseLocal::CvStays.GetValueOnGameThread() > 0; }
bool S47UfoClose::CarDiesCraftOn() { return S47UfoCloseLocal::CvCar.GetValueOnGameThread() > 0; }
bool S47UfoClose::SaroWindowsOn() { return S47UfoCloseLocal::CvSaro.GetValueOnGameThread() > 0; }

// ---------------------------------------------------------------- pure
bool S47UfoClose::HoursOk(int32 Night, double NightHour) { return Night >= FromNight && NightHour >= FromHour && NightHour < UntilHour; }

int32 S47UfoClose::WeeklyQuota(int32 Night)
{
	if (Night < 1 || Night > 30) return 0;
	return FMath::Clamp(S47NightTiers::WeekOf(Night) - 1, 0, 3);
}
void S47UfoClose::WeekSpan(int32 Night, int32& OutFirst, int32& OutLast)
{
	const int32 W = S47NightTiers::WeekOf(Night);
	OutFirst = W >= 4 ? S47NightTiers::LateFromNight : (W - 1) * 7 + 1;
	OutLast = W >= 4 ? 30 : W * 7;
	OutFirst = FMath::Max(OutFirst, FromNight);
}
bool S47UfoClose::CraftNight(int32 Seed, int32 Night)
{
	const int32 Quota = WeeklyQuota(Night);
	if (Quota <= 0 || Night < FromNight) return false;
	int32 First = 0, Last = 0;
	WeekSpan(Night, First, Last);
	// the week's nights by the seed's draw: the Quota lowest are its craft nights
	const float Mine = FS47NightRhythm::Roll(Seed, Night, 0x43524654u);
	int32 Below = 0;
	for (int32 N = First; N <= Last; ++N)
	{
		if (N == Night) continue;
		const float R = FS47NightRhythm::Roll(Seed, N, 0x43524654u);
		if (R < Mine || (R == Mine && N < Night)) ++Below;
	}
	return Below < Quota;
}
double S47UfoClose::CraftHour(int32 Seed, int32 Night) { return 22.25 + 5. * FS47NightRhythm::Roll(Seed, Night, 0x43524848u); }
bool S47UfoClose::PlannedWith(bool bOn, bool bWired, const FTonightIn& In)
{
	if (!bOn || In.Night < FromNight) return false;
	if (bWired) return In.bPlanCraft;
	const int32 Quota = WeeklyQuota(In.Night);
	if (In.ShownThisWeek >= Quota) return false;
	if (In.bHivePlan || In.bPlanCraft || CraftNight(In.Seed, In.Night)) return true;
	int32 First = 0, Last = 0;
	WeekSpan(In.Night, First, Last);
	return Last - In.Night + 1 <= Quota - In.ShownThisWeek; // the week's last nights make up what it owes
}
FVector S47UfoClose::PassAt(const FVector& Origin, const FVector& Dir, double Side, double Alt, double T)
{
	const FVector D = FVector(Dir.X, 0, Dir.Z).GetSafeNormal();
	const FVector Across(-D.Z, 0, D.X);
	const double Along = (T - PassSeconds * .5) * PassSpeed;
	// a slight sag at the middle, as if it looked down at what it passes
	const double Sag = 8. * FMath::Clamp(1. - FMath::Abs(T - PassSeconds * .5) / (PassSeconds * .5), 0., 1.);
	return Origin + D * Along + Across * Side + FVector(0, Alt - Sag, 0);
}
void S47UfoClose::PassShape(int32 Seed, int32 Night, double& OutSide, double& OutAlt)
{
	OutSide = (20. + 40. * FS47NightRhythm::Roll(Seed, Night, 0x50534944u)) * (FS47NightRhythm::Roll(Seed, Night, 0x5053474eu) < .5f ? -1. : 1.);
	OutAlt = 60. + 40. * FS47NightRhythm::Roll(Seed, Night, 0x50414c54u);
}
double S47UfoClose::PassOpacity(double T) { return FMath::Min(FMath::Clamp(T / 1.5, 0., 1.), FMath::Clamp((PassSeconds - T) / 1.5, 0., 1.)); }

// CRAFT-HORIZON-20261204
int32 S47UfoClose::RiseStep(FRiseScan& S, int32 Budget, TFunctionRef<bool(double)> Clear)
{
	int32 Used = 0;
	while (!S.bDone && Used < Budget)
	{
		++Used;
		if (Clear(S.Y)) { S.bFound = true; S.bDone = true; break; }
		if (++S.K > 20) { S.bDone = true; break; }
		S.Y += 15.;
	}
	return Used;
}

bool S47UfoClose::CraftHorizonOn() { return S47UfoCloseLocal::CvHorizon.GetValueOnGameThread() > 0; }
int32 S47UfoClose::HorizonPick(const FVector& Feet, const FVector& ViewForward, TArrayView<const FHorizonCand> Cands)
{
	const FVector2D F = FVector2D(ViewForward.X, ViewForward.Z).GetSafeNormal();
	if (F.IsNearlyZero()) return INDEX_NONE;
	const double CosCone = FMath::Cos(FMath::DegreesToRadians(HorizonConeDeg));
	int32 Best = INDEX_NONE;
	double BestCos = -2;
	for (int32 I = 0; I < Cands.Num(); ++I)
	{
		const FVector2D D(Cands[I].At.X - Feet.X, Cands[I].At.Z - Feet.Z);
		const double L = D.Size();
		if (L < HorizonMinM || L > HorizonMaxM) continue;
		const double C = FVector2D::DotProduct(D / L, F);
		if (C >= CosCone && C > BestCos) { Best = I; BestCos = C; }
	}
	return Best;
}
FVector S47UfoClose::HorizonAhead(const FVector& Feet, const FVector& ViewForward)
{
	FVector F = FVector(ViewForward.X, 0, ViewForward.Z).GetSafeNormal();
	if (F.IsNearlyZero()) F = FVector(0, 0, -1);
	return Feet + F * HorizonFallbackM;
}
void S47UfoClose::HorizonStep(FHorizon& H, double Dt, bool bLooking, bool bQuit)
{
	if (!FMath::IsFinite(Dt) || Dt < 0) Dt = 0;
	switch (H.Phase)
	{
	case EHorizon::Hold:
		H.Held += Dt;
		if (bLooking) H.Seen += FMath::Min(Dt, S47Gaze::MaxStep);
		if (H.Seen >= HorizonSeenS) H.Phase = EHorizon::Approach;
		else if (bQuit || H.Held >= HorizonWaitS) H.Phase = EHorizon::GiveUp;
		break;
	case EHorizon::Approach:
		H.In += Dt;
		if (H.In >= ApproachSeconds) H.Phase = EHorizon::Over;
		break;
	default: break;
	}
}
FVector S47UfoClose::HorizonHold(const FVector& From, const FVector& Feet, double Held)
{
	FVector Line = FVector(From.X - Feet.X, 0, From.Z - Feet.Z).GetSafeNormal();
	if (Line.IsNearlyZero()) Line = FVector(0, 0, -1);
	const FVector Across(-Line.Z, 0, Line.X);
	return From + Across * (HorizonGlideM * FMath::Sin(Held * HorizonGlideRate)) + FVector(0, 2. * FMath::Sin(Held * .4), 0);
}
FVector S47UfoClose::ApproachAt(const FVector& From, const FVector& To, double T)
{
	const double K = FMath::Clamp(T / ApproachSeconds, 0., 1.);
	return FMath::Lerp(From, To, K * K * (3. - 2. * K));
}
bool S47UfoClose::HorizonGlowOn() { return S47UfoCloseLocal::CvHorizonGlow.GetValueOnGameThread() > 0; }
double S47UfoClose::HorizonWidth(double DistM)
{
	const bool bGlow = HorizonGlowOn();
	return FMath::Clamp(DistM * (bGlow ? HorizonGlowPx : HorizonPx) / PxPerRadian, 14., bGlow ? HorizonGlowMax : HorizonWidthMax);
}
double S47UfoClose::HorizonLightWidth(double WidthM) { return HorizonGlowOn() ? FMath::Clamp(.5 * WidthM, 14., 60.) : 14.; }
double S47UfoClose::HorizonPulse(double Age) { return HorizonGlowOn() ? 1. + .3 * FMath::Sin(Age * 1.05) : 1.; }
double S47UfoClose::HorizonSkyY(double EyeY) { return EyeY + HorizonFallbackM * FMath::Tan(FMath::DegreesToRadians(HorizonSkyDeg)); }
double S47UfoClose::HorizonPassOpacity(double T) { return FMath::Clamp((PassSeconds - T) / 1.5, 0., 1.); }
bool S47UfoClose::DevHorizon(US47Main* M)
{
	using namespace S47UfoCloseLocal;
	if (!Alive(M) || !M->IsFreeform()) return false;
	EndPass(M, TEXT("F10"));
	StartPass(M, NightNow(M));
	for (int32 Guard = 0; G().P.Scan.bPending && Guard < 8; ++Guard) StepScan(M, G().P); // N-47: the scan finished at once for the F10 lines
	UE_LOG(LogTemp, Display, TEXT("S47: ufo close: F10 craft from the horizon (%s)"), G().P.bHorizon ? TEXT("on the horizon") : TEXT("s47.ufo.CraftHorizon 0 or at the wheel: the pass as before"));
	return G().P.bHorizon;
}
bool S47UfoClose::DevCraftAt(FVector& Out)
{
	const auto& P = S47UfoCloseLocal::G().P;
	if (!P.bOn) return false;
	if (P.bHorizon) { Out = P.Now; return true; }
	Out = PassAt(P.Origin, P.Dir, P.Side, P.Alt, FMath::Max(0., P.T - BeforeSeconds));
	return true;
}
FString S47UfoClose::DevState()
{
	const auto& P = S47UfoCloseLocal::G().P;
	if (!P.bOn) return TEXT("craft: none");
	if (P.Scan.bPending) return TEXT("craft: horizon, looking for the outline (up to 2 frames)");
	if (P.bHorizon)
		return FString::Printf(TEXT("craft: horizon %s over %s (held %.1fs, seen %.1fs, coming in %.1fs)"), P.H.Phase == EHorizon::Hold ? TEXT("holding") : TEXT("coming in"),
			*P.HorizonId, P.H.Held, P.H.Seen, P.H.In);
	return FString::Printf(TEXT("craft: pass %.1fs of %.0f%s, nearest %.0f m, %s"), P.T - BeforeSeconds, PassSeconds, P.bFromHorizon ? TEXT(" (from the horizon)") : TEXT(""),
		P.Nearest, P.bSeen ? TEXT("seen") : TEXT("not seen"));
}

bool S47UfoClose::StaysWith(bool bOn, int32 Night, bool bForced, bool bSpine) { return bOn && !bForced && !bSpine && Night >= StaysFromNight; }
void S47UfoClose::StayStep(FStay& S, double Dt, double DistM, bool bLooking)
{
	switch (S.Phase)
	{
	case EStay::Waiting:
		S.Sat += Dt;
		if (DistM < WaitRadiusM) S.Phase = EStay::Holding;
		else if (S.Sat >= StayMaxSeconds) S.Phase = EStay::Lifting; // nobody came: it goes, unseen
		break;
	case EStay::Holding:
		S.Held += Dt;
		if (bLooking) S.Looked += Dt;
		if (S.Looked >= HoldSeconds || S.Held >= HoldGiveUp) S.Phase = EStay::Lifting;
		break;
	case EStay::Lifting:
		S.Lift += Dt;
		if (S.Lift >= LiftSeconds) S.Phase = EStay::Gone;
		break;
	default: break;
	}
}
double S47UfoClose::LiftUp(double LiftT) { const double T = FMath::Max(0., LiftT); return 5. + 40. * T + 170. * T * T; }

bool S47UfoClose::MayCarCraft(bool bOn, int32 Night, double NightHour, float Roll, bool bPulse, bool bScripted)
{
	return bOn && !bPulse && !bScripted && Night >= CarFromNight && HoursOk(Night, NightHour) && Roll < CarCraftShare;
}
double S47UfoClose::HoverFor(float Roll) { return HoverLeast + (HoverMost - HoverLeast) * FMath::Clamp(double(Roll), 0., 1.); }

bool S47UfoClose::SaroTonight(int32 Seed, int32 Night) { return Night >= SaroFromNight && Night <= 30 && FS47NightRhythm::Roll(Seed, Night, 0x5341524fu) < SaroShare; }
S47UfoClose::ESaro S47UfoClose::SaroPhase(double T)
{
	if (T < SaroBefore) return ESaro::Before;
	if (T < SaroBefore + SaroFlood) return ESaro::Flood;
	if (T < SaroBefore + SaroFlood + SaroDark) return ESaro::Dark;
	return ESaro::Done;
}
double S47UfoClose::SaroK(double T)
{
	if (SaroPhase(T) != ESaro::Flood) return 0;
	const double Ft = T - SaroBefore;
	const double Up = FMath::Clamp(Ft / 1., 0., 1.), Down = FMath::Clamp((SaroFlood - Ft) / .4, 0., 1.);
	return FMath::Min(Up, Down) * (.8 + .2 * FMath::Sin(Ft * 3.1)) * 1.6;
}

// ---------------------------------------------------------------- the Hive
bool S47UfoClose::IsCraftAct(const TCHAR* Id)
{
	if (!Id) return false;
	for (const TCHAR* A : S47UfoCloseLocal::CraftActs) if (FCString::Strcmp(A, Id) == 0) return true;
	return false;
}
bool S47UfoClose::HivePlansCraft(int32 Night)
{
	if (!S47Hive::On()) return false;
	const S47HiveCore::FMind* Mind = S47Hive::LiveMind();
	if (!Mind || Mind->Plan.Night != Night) return false;
	const TArray<S47HiveCore::FAct>& Cat = S47Hive::Catalog();
	for (int32 I = 0; I < Mind->Plan.Count && I < S47HiveCore::MaxPlan; ++I)
	{
		const int32 A = Mind->Plan.Act[I];
		if (Cat.IsValidIndex(A) && IsCraftAct(Cat[A].Id)) return true;
	}
	return false;
}
bool S47UfoClose::PlanCraft(int32 Night, double NightHour)
{
	if (Night < FromNight || Night > 30 || (NightHour >= 0 && !HoursOk(Night, NightHour))) return false;
	S47UfoCloseLocal::G().Plans.Add(Night, NightHour);
	return true;
}
int32 S47UfoClose::CameThisWeek(const US47Main* M, int32 Night) { return M && M->Freeform ? S47UfoCloseLocal::ShownThisWeek(M, Night) : 0; }
void S47UfoClose::ClearPlans() { S47UfoCloseLocal::G().Plans.Reset(); }

// ---------------------------------------------------------------- the game
bool S47UfoClose::Planned(US47Main* M, int32 Night)
{
	using namespace S47UfoCloseLocal;
	if (!CraftWeeklyOn() || !M || !M->Freeform) return false;
	FTonightIn In;
	In.Seed = M->Freeform->Seed(); In.Night = Night; In.ShownThisWeek = ShownThisWeek(M, Night);
	In.bHivePlan = HivePlansCraft(Night); In.bPlanCraft = G().Plans.Contains(Night);
	return PlannedWith(true, HiveWiredOn(), In);
}
bool S47UfoClose::RoadHoursWiden(US47Main* M)
{
	if (!CraftWeeklyOn() || !S47UfoCloseLocal::Alive(M)) return false;
	const int32 Night = S47UfoCloseLocal::NightNow(M);
	return HoursOk(Night, S47UfoCloseLocal::NightHourNow(M)) && (Planned(M, Night) || S47UfoCloseLocal::G().PassDoneNight == Night);
}
void S47UfoClose::Step(US47Main* M, double Dt)
{
	using namespace S47UfoCloseLocal;
	FState& S = G();
	if (!Alive(M) || !M->IsFreeform()) { if (S.P.bOn || S.W.bOn || S.C.bOn || S.L.bOn) Hide(M); return; }
	// a new game, or a save opened (another session, another seed, or the clock gone back): what this held starts afresh; what came
	// before is read again from the findings (PassHad, SaroHad)
	{
		const FS47FreeformSession* Ses = M->Freeform.Get();
		const double Clock = Ses->Clock();
		if (S.Session != Ses || S.SessionSeed != Ses->Seed() || Clock < S.LastClock - 1.)
		{
			Hide(M);
			S.Plans.Reset(); S.Shown.Reset(); S.CarHad.Reset(); S.PassDoneNight = S.SaroDoneNight = S.CompassNight = 0;
			S.P = FPass(); S.C = FCar(); S.L = FLand(); S.W = FSaro();
			S.Session = Ses; S.SessionSeed = Ses->Seed();
		}
		S.LastClock = Clock;
	}
	// the happening that holds the craft over the truck or the waiting landing ended some other way: let go of what it held
	const FS47Happenings* H = M->Freeform->Happenings.Get();
	if (S.C.bOn && !(H && H->Live(TEXT("car_dies")))) CarCraftEnd(M);
	if (S.L.bOn && !(H && H->Live(TEXT("landing")))) { S.L.bOn = false; Unpost(M, TEXT("ufo:landing")); SpinCompass(M, 0, false); }
	StepPass(M, Dt);
	StepSaro(M, Dt);
	if (S.P.bOn || S.W.bOn) return;
	const int32 Night = NightNow(M);
	const double Hour = NightHourNow(M);
	// 1 the weekly craft: due from its hour, waits for the player out in the open until 05:00
	// (ROCK-LANDING-20261205: never on the night the craft was set down at the rock, nor on nights 8 to 11 while it is still due: week 2's
	// craft is kept for it; lapsed after 11, the pass is free on 12 to 14)
	if (CraftWeeklyOn() && S.PassDoneNight != Night && HoursOk(Night, Hour) && !PassHad(M, Night) && !S47RockLanding::HadNight(M, Night)
		&& !S47RockLanding::Pending(M, Night) && Planned(M, Night))
	{
		const double* Asked = S.Plans.Find(Night);
		const double Due = Asked && *Asked >= 0 ? *Asked : CraftHour(M->Freeform->Seed(), Night);
		// LOUD-SLOTS-20261203: due with the player indoors, the craft cannot come to them now: its hold on the night's budget goes
		if (Hour >= Due && Indoors(M)) S47LoudSlots::Release(S47LoudSlots::ESys::Craft, Night);
		if (Hour >= Due && !Indoors(M) && !Held(M))
		{
			// LOUD-SLOTS-20261203 (s47.hive.LoudSlots): the night's loud slot first; refused, the week still owes it (the Hive asks again on a
			// later night), and on the week's make-up night it is exempt (the weekly rise is kept)
			int32 First = 0, Last = 0;
			WeekSpan(Night, First, Last);
			if (HiveWiredOn() && S47NightTiers::WeekOf(Night) >= 4) Last = FMath::Min(Last, 24);
			const bool bMakeUp = S47LoudSlots::CraftMakeUp(Night, Last, WeeklyQuota(Night) - ShownThisWeek(M, Night));
			if (S47LoudSlots::May(S47LoudSlots::ESys::Craft, Night, Hour, bMakeUp, TEXT("pass")))
			{
				StartPass(M, Night);
				S47LoudSlots::Took(S47LoudSlots::ESys::Craft, Night, bMakeUp, TEXT("pass")); // (it has begun: it counts)
			}
			else S47LoudSlots::Release(S47LoudSlots::ESys::Craft, Night); // (refused tonight: its hold goes, the week owes it still)
		}
	}
	// 4 the windows
	TryStartSaro(M, Night, Hour);
}

bool S47UfoClose::CarCraftBegin(US47Main* M, int32 Serial)
{
	using namespace S47UfoCloseLocal;
	FState& S = G();
	S.C = FCar();
	if (!Alive(M) || !M->World) return false;
	const FS47FreeformSession& F = *M->Freeform;
	const int32 Night = NightNow(M);
	bool bScripted = M->World->CabHeld && M->World->CabHeld();
	if (F.WeekCase.IsValid()) { const FS47WeekCase::FCab& Cab = F.WeekCase->CabNow(); bScripted |= Cab.bStalled && !Cab.bCaught; }
	const float Roll = FS47NightRhythm::Roll(F.Seed(), Night, 0x43415243u + uint32(Serial));
	if (!MayCarCraft(CarDiesCraftOn(), Night, NightHourNow(M), Roll, S47DreadArray::PulseHolds(), bScripted)) return false;
	S.C.bOn = true; S.C.Serial = Serial; S.C.Night = Night; S.C.Hover = HoverFor(FS47NightRhythm::Roll(F.Seed(), Night, 0x484f5652u));
	S.CarHad.Add(Serial);
	UE_LOG(LogTemp, Display, TEXT("S47: ufo close: car_dies %d has the craft over the truck (%.1f s)"), Serial, S.C.Hover);
	return true;
}
bool S47UfoClose::CarCraftStep(US47Main* M, double Age, const FVector& TruckAt, const FVector& Dir)
{
	using namespace S47UfoCloseLocal;
	FState& S = G();
	FCar& C = S.C;
	if (!C.bOn) return false;
	if (!Alive(M) || !M->World) { CarCraftEnd(M); return false; }
	const double T = Age - CarCraftAt;
	FS47Truck* Tr = M->World->bDriving ? M->World->CabTruck() : nullptr;
	if (T < -1.2) { PostReal(M, TEXT("ufo:car"), TruckAt + FVector(0, CarCraftAlt, 0), .7, 220, .5, true); return true; } // still before it
	if (T >= C.Hover + .6) { CarCraftEnd(M); return true; }
	const bool bOver = T >= 0 && T < C.Hover;
	// it comes in fast and low from ahead, stops dead over the cab, hangs, and is gone up in a blink
	const double In = FMath::Clamp((T + 1.2) / 1.2, 0., 1.);
	const double Out = T > C.Hover ? (T - C.Hover) / .6 : 0.;
	const FVector Over = TruckAt + Dir * FMath::Lerp(140., 0., 1. - FMath::Square(1. - In)) + FVector(0, CarCraftAlt + 600. * Out * Out, 0);
	PostReal(M, TEXT("ufo:car"), Over, .75, 240, .5, false);
	if (FS47UfoPresentation* U = Ufo(M))
	{
		FS47UfoPresentation::FFrame Fr;
		Fr.Position = Over; Fr.GroundTarget = TruckAt; Fr.Forward = FVector(FMath::Sin(Age * .8), 0, FMath::Cos(Age * .8));
		Fr.Seconds = Age; Fr.Width = 12; Fr.Opacity = 1. - FMath::Clamp(Out, 0., 1.);
		Fr.Beam = bOver ? 1. : .3; Fr.NearWhite = bOver ? .9 : .4; Fr.bSlowBeam = bOver;
		Fr.bCalm = M->Flow && M->Flow->bCalmFlash;
		S47UfoCloseLocal::FourthLamp(M, C.Night, Age, .3, Fr);
		U->Show(Fr);
	}
	if (Tr) { Tr->LightFromAbove(bOver ? .85 + .15 * (2. * S47UfoCloseLocal::MarkPulse(M, C.Night, Age, .3, .5 + .5 * FMath::Sin(Age * 9.)) - 1.) : 0.); C.bLit = true; } // the light pours in through the windshield
	SpinCompass(M, Age, bOver);
	if (bOver && M->CarRadio) M->CarRadio->Carrier(.4); // the radio sweeps to a bare carrier
	if (bOver && !C.bStalled && M->World->bDriving && M->World->CabDrive())
	{
		// the engine dies under it and catches by itself after (no key: the truck pulse never takes this stall)
		FS47TroubleOpts O; O.Tries = 1;
		M->World->Trouble.Start(ES47Trouble::Stall, O);
		C.bStalled = true;
	}
	if (bOver && Age >= C.NextRumble) { S47Rumble::Pulse(M, .55f, 1.2f, S47Rumble::Low); C.NextRumble = Age + 1.; }
	return true;
}
void S47UfoClose::CarCraftEnd(US47Main* M)
{
	using namespace S47UfoCloseLocal;
	FState& S = G();
	if (!S.C.bOn) return;
	S.C.bOn = false;
	if (S.Ufo) S.Ufo->Hide();
	if (M && M->World && S.C.bLit) if (FS47Truck* Tr = M->World->CabTruck()) Tr->LightFromAbove(0);
	SpinCompass(M, 0, false);
	Unpost(M, TEXT("ufo:car"));
}
int32 S47UfoClose::PassMarkedNight() { return S47UfoCloseLocal::UcPassMarkedNight; }
bool S47UfoClose::CraftNow() { const auto& S = S47UfoCloseLocal::G(); return S.P.bOn || S.W.bOn || S47RockLanding::Busy(); } // (ROCK-LANDING-20261205: the craft at the rock too)
FString S47UfoClose::PassKey(int32 Night) { return FString::Printf(TEXT("ufo_close_pass_d%d"), Night); }
FString S47UfoClose::SaroKey(int32 Night) { return FString::Printf(TEXT("ufo_close_saro_d%d"), Night); }
bool S47UfoClose::CarCraftNow() { return S47UfoCloseLocal::G().C.bOn; }
bool S47UfoClose::CarCraftHad(int32 Serial) { return S47UfoCloseLocal::G().CarHad.Contains(Serial); }

bool S47UfoClose::LandingStayBegin(US47Main* M, int32 Serial, bool bForced, bool bSpine)
{
	using namespace S47UfoCloseLocal;
	FState& S = G();
	S.L = FLand();
	if (!Alive(M)) return false;
	const int32 Night = NightNow(M);
	if (!StaysWith(LandingStaysOn(), Night, bForced, bSpine)) return false;
	S.L.bOn = true; S.L.Serial = Serial; S.L.Night = Night; S.L.Clock = M->Freeform->Clock();
	UE_LOG(LogTemp, Display, TEXT("S47: ufo close: landing %d waits on the ground for the player (night %d)"), Serial, Night);
	return true;
}
bool S47UfoClose::LandingStayIs(int32 Serial) { const auto& L = S47UfoCloseLocal::G().L; return L.bOn && L.Serial == Serial; }
bool S47UfoClose::LandingStayStep(US47Main* M, double Dt, const FVector& Ground, bool bHere, double SinceDown, FVector& Out, bool& bOutShown)
{
	using namespace S47UfoCloseLocal;
	FState& S = G();
	FLand& L = S.L;
	Out = bHere ? Ground + FVector(0, 5, 0) : FVector::ZeroVector; bOutShown = false;
	if (!L.bOn || !Alive(M)) return true;
	const FVector Me = Feet(M);
	// away in another area: far, not looked at; the wait runs out all the same (StayMaxSeconds of play, or as long on the game clock)
	const double Dist = bHere ? FVector2D::Distance(FVector2D(Me.X, Me.Z), FVector2D(Ground.X, Ground.Z)) : 1e9;
	const bool bLooking = bHere && Looking(M, Ground + FVector(0, 3, 0), 600, .8);
	StayStep(L.S, Dt, Dist, bLooking);
	if (L.S.Phase == EStay::Waiting && M->Freeform->Clock() - L.Clock >= StayMaxSeconds + 36.) L.S.Phase = EStay::Lifting;
	if (!bHere && L.S.Phase == EStay::Lifting) L.S.Phase = EStay::Gone; // nothing to show lifting where nobody is
	if (L.S.Phase == EStay::Holding && !L.bClose)
	{
		L.bClose = true;
		UE_LOG(LogTemp, Display, TEXT("S47: ufo close: the player came within %.0f m of the landing; it holds"), Dist);
	}
	if (L.S.Phase == EStay::Gone)
	{
		L.bOn = false;
		Unpost(M, TEXT("ufo:landing"));
		SpinCompass(M, 0, false);
		if (L.bClose && !L.bRecorded)
		{
			L.bRecorded = true;
			M->Freeform->RecordEvidence(FString::Printf(TEXT("lights_trace_lift_d%d"), L.Night),
				FString::Printf(TEXT("Lights still on the ground when I got within %d yards. Lamps low, the ground lit under it, no insects. The compass and the radio no good near it. It went straight up, fast, no sound. Ring on the ground where it sat."),
					int32(FMath::RoundToDouble(WaitRadiusM * 1.094 / 10.) * 10.)));
		}
		UE_LOG(LogTemp, Display, TEXT("S47: ufo close: the landing lifted and is gone (%s)"), L.bClose ? TEXT("the player close") : TEXT("nobody came"));
		return true;
	}
	if (!bHere) { Unpost(M, TEXT("ufo:landing")); return false; } // waiting where nobody is: nothing posted, nothing shown
	if (L.S.Phase == EStay::Lifting)
	{
		Out = Ground + FVector(0, LiftUp(L.S.Lift), 0); bOutShown = true;
		PostReal(M, TEXT("ufo:landing"), Out, .5, 260, .5, false);
		return false;
	}
	// down and waiting: the lamps low, slow; a real source on the ground (the walkie, the lamp, the truck's compass; the insects still)
	const double Breath = .5 + .5 * FMath::Sin(SinceDown * 1.3);
	Out = Ground + FVector(0, 3.5 + .4 * Breath, 0); bOutShown = Breath > .12 || L.S.Phase == EStay::Holding;
	PostReal(M, TEXT("ufo:landing"), Ground + FVector(0, 3, 0), L.S.Phase == EStay::Holding ? .7 : .55, 320, .5, false);
	SpinCompass(M, SinceDown, M->World && M->World->bDriving && Dist < 500);
	if (M->CarRadio && Dist < 500) M->CarRadio->Carrier(.3);
	if (Dist < 320 && SinceDown >= L.NextRumble) { S47Rumble::Pulse(M, float(FMath::Clamp(1. - Dist / 320., .15, 1.) * .5), 1.6f, S47Rumble::Low); L.NextRumble = SinceDown + 2.; }
	return false;
}

void S47UfoClose::Hide(US47Main* M)
{
	using namespace S47UfoCloseLocal;
	FState& S = G();
	EndPass(M, TEXT("the session ends"));
	EndSaro(M);
	CarCraftEnd(M);
	if (S.L.bOn) { S.L.bOn = false; Unpost(M, TEXT("ufo:landing")); }
	if (S.Ufo) S.Ufo->Hide();
	SpinCompass(M, 0, false);
}

// ---------------------------------------------------------------- self test
bool S47UfoClose::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s ufo close: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };
	// Tom's gate
	{
		bool bGate = true;
		for (int32 N = 1; N < 5; ++N) for (double H = 19; H < 31; H += .5) bGate &= !HoursOk(N, H);
		for (double H : { 19., 21.9, 29., 30.5, 12., 18. }) bGate &= !HoursOk(10, H);
		for (double H : { 22., 23.5, 25., 28.9 }) bGate &= HoursOk(5, H) && HoursOk(25, H);
		Check(bGate, TEXT("never before night 5, only 22:00 to 05:00"));
	}
	// the weekly quota and the seed's nights
	{
		Check(WeeklyQuota(3) == 0 && WeeklyQuota(7) == 0 && WeeklyQuota(8) == 1 && WeeklyQuota(14) == 1 && WeeklyQuota(15) == 2 && WeeklyQuota(21) == 2 && WeeklyQuota(22) == 3 && WeeklyQuota(30) == 3 && WeeklyQuota(31) == 0,
			TEXT("week 1 none, week 2 one, week 3 two, week 4 three, none after the month"));
		bool bCount = true;
		for (int32 Seed : { 0, 1, 47, 123456, 9999 })
		{
			int32 W2 = 0, W3 = 0, W4 = 0, Early = 0;
			for (int32 N = 1; N <= 30; ++N)
			{
				const bool b = CraftNight(Seed, N);
				if (N < 8) Early += b; else if (N <= 14) W2 += b; else if (N <= 21) W3 += b; else W4 += b;
				bCount &= CraftHour(Seed, N) >= 22.25 && CraftHour(Seed, N) <= 27.25;
			}
			bCount &= Early == 0 && W2 == 1 && W3 == 2 && W4 == 3;
		}
		Check(bCount, TEXT("the seed's craft nights: exactly the quota each week, hours 22:15 to 03:15"));
		FTonightIn In; In.Seed = 47; In.Night = 10;
		FTonightIn Hive = In; Hive.bHivePlan = true;
		FTonightIn Spent = Hive; Spent.ShownThisWeek = 1;
		FTonightIn Early = Hive; Early.Night = 4;
		FTonightIn Owed = In; Owed.Night = 14;
		FTonightIn Wired = In; Wired.bPlanCraft = true;
		Check(PlannedWith(true, false, Hive) && !PlannedWith(true, false, Spent) && !PlannedWith(true, false, Early) && !PlannedWith(false, false, Hive) && PlannedWith(true, false, Owed),
			TEXT("a Hive craft night while the week owes one; never past the quota, before night 5 or switched off; the week's last night makes it up"));
		Check(PlannedWith(true, true, Wired) && !PlannedWith(true, true, Hive) && !PlannedWith(true, true, In), TEXT("wired: only the nights PlanCraft named"));
		Check(IsCraftAct(TEXT("close_pass")) && IsCraftAct(TEXT("highway_ufo")) && !IsCraftAct(TEXT("dusk_orb")) && !IsCraftAct(nullptr), TEXT("the Hive's craft acts"));
		const bool bRefuse = !PlanCraft(4, 23.) && !PlanCraft(12, 20.) && !PlanCraft(40, 23.);
		Check(bRefuse, TEXT("PlanCraft refuses before night 5, before 22:00 and after the month"));
	}
	// the pass's line: under 150 m at its nearest, never right on top, rising from the ground far off
	{
		bool bNear = true;
		for (int32 Seed : { 0, 1, 47, 123456 }) for (int32 N = 5; N <= 30; ++N)
		{
			double Side = 0, Alt = 0; PassShape(Seed, N, Side, Alt);
			double Nearest = 1e9;
			for (double T = 0; T <= PassSeconds; T += .1) Nearest = FMath::Min(Nearest, FVector::Dist(PassAt(FVector::ZeroVector, FVector(1, 0, 0), Side, Alt, T), FVector::ZeroVector));
			bNear &= Nearest < NearM && Nearest > 50 && Alt >= 60 && Alt <= 100 && FMath::Abs(Side) >= 20 && FMath::Abs(Side) <= 60;
		}
		const FVector Far = PassAt(FVector::ZeroVector, FVector(1, 0, 0), 30, 80, 0);
		Check(bNear && Far.Size() > 150 && PassOpacity(0) == 0 && PassOpacity(PassSeconds * .5) == 1 && PassOpacity(PassSeconds) == 0, TEXT("the pass: nearest under 150 m, 60 to 100 m up, faded in and out"));
	}
	// CRAFT-HORIZON-20261204: the craft from the horizon, in named parts
	{
		const FVector Feet(10, 2, 20), View(0, -.1, -1); // looking north (three's -z), a little down
		const FHorizonCand Ahead{ Feet + FVector(80, 0, -1500), TEXT("a"), TEXT("a") }, Behind{ Feet + FVector(0, 0, 1500), TEXT("b"), TEXT("b") },
			Near{ Feet + FVector(0, 0, -300), TEXT("c"), TEXT("c") }, Far{ Feet + FVector(0, 0, -4000), TEXT("d"), TEXT("d") },
			Side{ Feet + FVector(1500 * FMath::Sin(FMath::DegreesToRadians(70.)), 0, -1500 * FMath::Cos(FMath::DegreesToRadians(70.))), TEXT("e"), TEXT("e") },
			Edge{ Feet + FVector(700, 0, -1200), TEXT("f"), TEXT("f") };
		const FHorizonCand All[] = { Behind, Near, Side, Edge, Ahead, Far };
		const FHorizonCand None[] = { Behind, Near, Far, Side };
		Check(HorizonPick(Feet, View, All) == 4 && HorizonPick(Feet, View, None) == INDEX_NONE && HorizonPick(Feet, FVector(0, 1, 0), All) == INDEX_NONE,
			TEXT("horizon pick: the outline nearest the middle of the view, 0.7 to 2.6 km off, within 60 degrees; none behind, too near, too far or aside"));
		const FVector A = HorizonAhead(Feet, View);
		Check(FMath::Abs(FVector2D(A.X - Feet.X, A.Z - Feet.Z).Size() - HorizonFallbackM) < .01 && A.Z < Feet.Z && FMath::Abs(A.X - Feet.X) < .01,
			TEXT("horizon fallback: straight ahead on the flat view, 1.5 km off"));
		FHorizon Blind; for (int32 I = 0; I < 899; ++I) HorizonStep(Blind, .1, false, false);
		const bool bWaits = Blind.Phase == EHorizon::Hold;
		for (int32 I = 0; I < 3; ++I) HorizonStep(Blind, .1, false, false);
		FHorizon Hitch; HorizonStep(Hitch, 5., true, false);
		FHorizon Look; for (int32 I = 0; I < 29; ++I) HorizonStep(Look, .1, true, false);
		const bool bNotYet = Look.Phase == EHorizon::Hold;
		HorizonStep(Look, .11, true, false);
		const bool bIn = Look.Phase == EHorizon::Approach;
		for (int32 I = 0; I < int32(ApproachSeconds * 10) + 1; ++I) HorizonStep(Look, .1, false, false);
		FHorizon Wheel; HorizonStep(Wheel, .1, false, true);
		Check(bWaits && Blind.Phase == EHorizon::GiveUp && Hitch.Phase == EHorizon::Hold && Hitch.Seen <= S47Gaze::MaxStep && bNotYet && bIn && Look.Phase == EHorizon::Over && Wheel.Phase == EHorizon::GiveUp,
			TEXT("horizon wait: holds 90 s unseen then the old pass; comes in after 3 s looked at (a hitch counts at most a quarter second); at the wheel the old pass"));
		bool bGlide = true;
		FVector Was = HorizonHold(A, Feet, 0);
		for (double T = .1; T < 90; T += .1)
		{
			const FVector H = HorizonHold(A, Feet, T);
			bGlide &= FVector::Dist(H, A) <= HorizonGlideM + 2.01 && FVector::Dist(H, Was) / .1 < 4.;
			Was = H;
		}
		Check(bGlide, TEXT("horizon hold: stands or glides, within 30 m of its place, under 4 m/s"));
		// the line from it over the player: begins where the approach ends, nearest under 150 m, already there (no fade-in), out at its end
		bool bOver = true;
		for (int32 Seed : { 0, 47, 123456 }) for (int32 N = 5; N <= 30; N += 5)
		{
			double PSide = 0, PAlt = 0; PassShape(Seed, N, PSide, PAlt);
			const FVector Dir = FVector(Feet.X - A.X, 0, Feet.Z - A.Z).GetSafeNormal();
			const FVector Start = PassAt(Feet, Dir, PSide, PAlt, 0);
			double Nearest = 1e9, LastD = 1e9;
			for (double T = 0; T <= PassSeconds; T += .1) Nearest = FMath::Min(Nearest, FVector::Dist(PassAt(Feet, Dir, PSide, PAlt, T), Feet));
			bool bCloser = true;
			for (double T = 0; T <= ApproachSeconds; T += .25) { const double D = FVector::Dist(ApproachAt(A, Start, T), Feet); bCloser &= D <= LastD + .01; LastD = D; }
			bOver &= Nearest < NearM && ApproachAt(A, Start, 0).Equals(A, .01) && ApproachAt(A, Start, ApproachSeconds).Equals(Start, .01) && bCloser
				&& FVector::Dist(Start, A) < FVector::Dist(A, Feet); // it begins on the horizon's side
		}
		const auto Px = [](double D) { return HorizonWidth(D) / D * PxPerRadian; };
		const bool bGlowOn = HorizonGlowOn();
		const double PxLo = bGlowOn ? 45. : 25., PxHi = bGlowOn ? 70. : 40.;
		Check(Px(1500) >= PxLo && Px(1500) <= PxHi && Px(2600) >= PxLo && Px(2600) <= PxHi && HorizonWidth(150) == 14 && HorizonWidth(1e5) == (bGlowOn ? HorizonGlowMax : HorizonWidthMax)
			&& HorizonSkyY(2) - 2 > 100, TEXT("horizon size: 25 to 40 px at 1080p (45 to 70 with the glow) from 1.5 to 2.6 km, its own 14 m close in; the skyline fallback well up"));
		Check(HorizonLightWidth(14) == 14 && (!bGlowOn || (HorizonLightWidth(100) == 50 && HorizonLightWidth(200) == 60)) && (bGlowOn ? FMath::Abs(HorizonPulse(1.5)) > .7 && HorizonPulse(1.5) < 1.31 : HorizonPulse(1.5) == 1.),
			TEXT("horizon glow: lamps sized to the drawn width (14 to 60 m), slow pulse within .7 to 1.3; 14 m and 1 with the switch 0"));
		Check(bOver && HorizonPassOpacity(0) == 1 && HorizonPassOpacity(PassSeconds * .5) == 1 && HorizonPassOpacity(PassSeconds) == 0,
			TEXT("horizon to overhead: comes in all the way to the pass's start, then straight over the player (nearest under 150 m), no fade-in"));
	}
	// the landing that waits
	{
		Check(!StaysWith(true, 14, false, false) && StaysWith(true, 15, false, false) && !StaysWith(true, 20, true, false) && !StaysWith(true, 20, false, true) && !StaysWith(false, 20, false, false),
			TEXT("a landing waits from night 15, never forced, never the spine's, never with the switch off"));
		FStay S;
		for (int32 I = 0; I < 100; ++I) StayStep(S, 1., 400., true);
		const bool bWaits = S.Phase == EStay::Waiting;
		StayStep(S, .1, WaitRadiusM + 1, true);
		const bool bStill = S.Phase == EStay::Waiting;
		StayStep(S, .1, WaitRadiusM - 1, false);
		const bool bHolds = S.Phase == EStay::Holding;
		for (int32 I = 0; I < 40; ++I) StayStep(S, .1, 80., true);
		const bool bLifts = S.Phase == EStay::Lifting;
		for (int32 I = 0; I < 30; ++I) StayStep(S, .1, 80., true);
		Check(bWaits && bStill && bHolds && bLifts && S.Phase == EStay::Gone, TEXT("it waits until the player is within 150 m, holds while looked at, lifts, is gone"));
		FStay Away; for (int32 I = 0; I < 260; ++I) StayStep(Away, 1., 2000., false);
		FStay Blind; StayStep(Blind, .1, 50., false); for (int32 I = 0; I < 95; ++I) StayStep(Blind, .1, 50., false);
		Check(Away.Phase == EStay::Gone && Blind.Phase != EStay::Waiting && Blind.Phase != EStay::Holding, TEXT("nobody comes: it goes after four minutes; not looked at: it lifts anyway"));
		Check(LiftUp(0) == 5 && LiftUp(1) > 150 && LiftUp(LiftSeconds) > 1000, TEXT("the lift: straight up and fast"));
	}
	// the craft over the dying truck, never with the truck pulse
	{
		bool bNever = true;
		for (int32 N = 1; N <= 30; ++N) for (double H : { 21., 22.5, 26., 30. }) for (float R : { 0.f, .3f, .9f })
		{
			bNever &= !MayCarCraft(true, N, H, R, true, false);  // the pulse holds the stall
			bNever &= !MayCarCraft(true, N, H, R, false, true);  // a scripted stall
			bNever &= !MayCarCraft(false, N, H, R, false, false);
		}
		Check(bNever, TEXT("never with the truck pulse, never in a scripted stall, never with the switch off"));
		Check(!MayCarCraft(true, 7, 23, 0, false, false) && MayCarCraft(true, 8, 23, 0, false, false) && !MayCarCraft(true, 12, 21.5, 0, false, false) && !MayCarCraft(true, 12, 23, .6f, false, false),
			TEXT("from night 8 and 22:00, about half of them"));
		Check(HoverFor(0) == HoverLeast && HoverFor(1) == HoverMost && HoverFor(.5f) > 2.9 && HoverFor(.5f) < 3.1, TEXT("it hangs 2 to 4 s"));
	}
	// the light at every window: its course, and the lamps given back
	{
		int32 On = 0, Early = 0;
		for (int32 N = 1; N <= 400; ++N) { const int32 Night = 15 + (N % 16); if (SaroTonight(N, Night)) ++On; }
		for (int32 Seed = 0; Seed < 200; ++Seed) for (int32 Night = 1; Night < 15; ++Night) Early += SaroTonight(Seed, Night);
		Check(Early == 0 && On > 30 && On < 100, FString::Printf(TEXT("week 3 on only, rarely (%d of 400)"), On));
		const bool bCourse = SaroPhase(0) == ESaro::Before && SaroPhase(SaroBefore + 1) == ESaro::Flood && SaroPhase(SaroBefore + SaroFlood + .5) == ESaro::Dark && SaroPhase(SaroBefore + SaroFlood + SaroDark + .1) == ESaro::Done;
		bool bK = SaroK(0) == 0 && SaroK(SaroBefore + SaroFlood + 1) == 0 && SaroK(1e3) == 0 && SaroK(SaroBefore + 3) > .9;
		Check(bCourse && bK, TEXT("silence, the flood, dark, then over (the massive light out: its lamps and power given back)"));
		// the restore: from the dark on the light is at 0 and the course ends (Done: EndSaro hides the massive light, which gives the lamps,
		// SARO's power and its renderer values back), and nothing of it comes again that night (once a night, SaroDoneNight)
		bool bRestore = true;
		for (double T = SaroBefore + SaroFlood + .01; T < SaroBefore + SaroFlood + SaroDark + 5; T += .25) bRestore &= SaroK(T) == 0;
		Check(bRestore && SaroPhase(1e6) == ESaro::Done, TEXT("the window flood: dark and then over, never back up by itself"));
	}
	// the Tall One at the screen (s47.alien.RoleArc): never before night 5 with the switch on
	{
		const IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.alien.RoleArc"));
		bool bTall = Cv != nullptr;
		if (Cv && Cv->GetInt() > 0) for (int32 Seed = 0; Seed < 300; ++Seed) for (int32 N = 1; N < 5; ++N) bTall &= !FS47IndoorDread::ScreenTallTonight(Seed, N);
		int32 Later = 0;
		for (int32 Seed = 0; Seed < 300; ++Seed) Later += FS47IndoorDread::ScreenTallTonight(Seed, 6);
		Check(bTall && Later > 0, TEXT("the Tall One at the screen: from night 5 (Tom's gate), still on its nights after"));
	}
	// switched off: nothing
	{
		FTonightIn In; In.Seed = 47; In.Night = 25; In.bHivePlan = true; In.bPlanCraft = true;
		Check(!PlannedWith(false, false, In) && !PlannedWith(false, true, In) && !StaysWith(false, 25, false, false) && !MayCarCraft(false, 25, 23, 0, false, false), TEXT("every switch 0: exactly as before"));
	}
	ClearPlans();
	// N-47 (s47.perf.ActStart): the outline's rise scan spread over frames gives the very same answer as one go, for every budget and every
	// first clear step (or none), and asks no line more than the one go does
	{
		bool bSame = true;
		for (int32 Clear = -1; Clear <= 22; ++Clear)
			for (int32 Budget = 1; Budget <= 8; ++Budget)
			{
				const auto Pred = [Clear](double Y) { return Clear >= 0 && Y >= 100. + 15. * Clear - 1e-9; };
				FRiseScan One; One.Y = 100.;
				const int32 UsedOne = RiseStep(One, MAX_int32, Pred);
				FRiseScan Many; Many.Y = 100.;
				int32 UsedMany = 0, Calls = 0;
				while (!Many.bDone && Calls++ < 40) UsedMany += RiseStep(Many, Budget, Pred);
				bSame &= One.bDone && Many.bDone && One.bFound == Many.bFound && FMath::IsNearlyEqual(One.Y, Many.Y) && UsedOne == UsedMany && UsedOne <= 21
					&& One.bFound == (Clear >= 0 && Clear <= 20) && (!One.bFound || FMath::IsNearlyEqual(One.Y, 100. + 15. * Clear));
			}
		Check(bSame, TEXT("act start: the horizon's rise scan over frames (any budget) = one go: same found, same rise, at most 21 lines"));
	}
	return bOk;
}
