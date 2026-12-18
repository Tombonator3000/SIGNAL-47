#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47Freeform.h"
#include "S47FxPass.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47RainCover.h"
#include "S47Sky.h"
#include "S47Walker.h"
#include "S47Weather.h"
#include "S47WeatherLive.h"
#include "S47Web.h"
#include "S47WorldLife.h"
#include "Containers/Ticker.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47WeatherSweep, Log, All);

// WEATHER-ALL-20261125 (Tom: all weathers in the F10 dev testing). F10 group "Weather (all)": every weather the game has, each set through
// the game's own developer weather (FS47WeatherLive::Dev, the line the log shows as "S47: weather: developer <kind> for <s> s"), by day and
// by night where it looks different, and a picture of each at three places: SARO's yard looking at the station, the highway, Caliche's
// main street. -S47DevSweep=/tmp/dir "-S47DevSweepGroup=Weather (all)" runs it, one PASS/FAIL line per shot ("F10 sweep n/m PASS|FAIL").
//   The weathers the code has (S47Weather::FNow and FS47WeatherLive::EDev; INVASION's four are these: Clear = calm, Dust = sand,
//   Storm = shower with the rain at .85, Fog = haze; the Tafoya Flat storm is the strike field's own, standing over that field only):
//   calm, blowing sand, a stray shower (in the rain, just after, two hours after), a storm night (shower with the rain at .85), haze,
//   dry lightning on the horizon.
// Each shot checks: the state is on the world (FS47WeatherLive::DevNow and what S47Weather::Live() says of it); the rain's Niagara
// (NS_S47_Rain: SHOWER-RAIN-20261125 with s47.weather.ShowerRain 1 the game's own, FS47WeatherLive's shower rain; the storm's .85, which
// is INVASION's own rain, and every rain with the switch 0, a test rig driven the way FS47InvasionStage drives it, the same
// S47RainCover::Drive, claimed so the weather's rain stands aside) is active when the state rains,
// or SKIP when it is not loaded or invalid (the GPU emitter in an editor run); in SARO's control room with rain the cover's alpha is 0;
// the sky is only READ (FS47Sky::StarDimming before and after, InvasionLift 1): never written. The weather is put back by the last line
// and by any other F10 line (ClearRunning calls WeatherAllClear).
namespace
{
	using EDev = FS47WeatherLive::EDev;

	struct FWxRig
	{
		TWeakObjectPtr<UNiagaraComponent> C;
		S47RainCover::FState Cover;
		FTSTicker::FDelegateHandle H;
		double K = 0, Force = -1;   // the rain now; Force >= 0 is a rain set by the state (the storm's .85)
		bool bShower = false;       // follow the shower's own course (Live().ShowerH)
		bool bReal = false;         // SHOWER-RAIN-20261125: this shot checks the game's own rain (FS47WeatherLive), no rig
		bool bKnown = false, bWasLive = false;
		void Clear()
		{
			if (H.IsValid()) { FTSTicker::GetCoreTicker().RemoveTicker(H); H.Reset(); }
			if (UNiagaraComponent* N = C.Get()) N->DestroyComponent();
			C.Reset(); Cover = S47RainCover::FState(); K = 0; Force = -1; bShower = false; bReal = false;
		}
	};

	struct FWxState { const TCHAR* Label; EDev Kind; double Hour, ShowerH, RainForce; };
	// Hours: by day where it belongs (sand 16:00, a shower 17:00, haze 06:30), by night 23:00.
	const FWxState States[] = {
		{ TEXT("Calm, day"), EDev::Calm, 11, 0, -1 },
		{ TEXT("Calm, night"), EDev::Calm, 23, 0, -1 },
		{ TEXT("Blowing sand, afternoon"), EDev::Sand, 16, 0, -1 },
		{ TEXT("Blowing sand, night"), EDev::Sand, 23, 0, -1 },
		{ TEXT("Shower in the rain, day"), EDev::Shower, 17, .5, -1 },
		{ TEXT("Shower in the rain, night"), EDev::Shower, 23, .5, -1 },
		{ TEXT("Shower just after, day"), EDev::Shower, 17, 1.2, -1 },
		{ TEXT("Shower two hours after, day"), EDev::Shower, 17, 3.2, -1 },
		{ TEXT("Storm night (INVASION rain)"), EDev::Shower, 23, .5, .85 },
		{ TEXT("Haze, morning"), EDev::Haze, 6.5, 0, -1 },
		{ TEXT("Dry lightning, night"), EDev::Lightning, 23, 0, -1 },
	};

	struct FWxPlace { const TCHAR* Name; const TCHAR* Area; FVector2D Road; FVector2D Look; bool bSaro; };
	// Road-local points for the diner's land (the highway's lane x 1.8; Caliche's main street as S47TownDev has it).
	const FWxPlace Places[] = {
		{ TEXT("SARO yard"), TEXT("saro"), FVector2D(7, 19), FVector2D(0, 0), true },
		{ TEXT("highway"), TEXT("diner"), FVector2D(1.8, 1000), FVector2D(1.8, 1150), false },
		{ TEXT("main street"), TEXT("diner"), FVector2D(0, 2090), FVector2D(0, 2200), false },
	};

	bool Rains(const FWxState& S) { return S.RainForce >= 0 || (S.Kind == EDev::Shower && S.ShowerH < 1.1); }
}

void FS47DevFreeform::AddWeatherAll(FS47DevEvents& E)
{
	static const TCHAR* const Group = TEXT("Weather (all)");
	TSharedRef<FWxRig> Rig = MakeShared<FWxRig>();
	WeatherAllClear = [Rig] { Rig->Clear(); };

	// One shot: stand at the place at the state's hour, set the weather, let it settle, check, say it.
	const auto Shot = [this, Rig](const FWxState S, const FWxPlace P, bool bRoom)
	{
		const double Settle = bRoom ? 5.0 : 3.2;
		FStage St; St.From = S.Hour; St.To = S.Hour + 1.4; St.Area = bRoom ? TEXT("saro") : P.Area;
		const auto RoomCentre = [this]
		{
			const auto Room = M->Web->Rect(TEXT("room.bounds"));
			return FVector2D((Room.MinX + Room.MaxX) * .5, (Room.MinZ + Room.MaxZ) * .5);
		};
		if (bRoom) St.Where = [RoomCentre] { return RoomCentre(); };
		else
		{
			const FVector Origin = S47Legs::ORIGINS(TEXT("diner"));
			const FVector2D Road = P.Road, Look = P.Look; const bool bSaro = P.bSaro;
			St.Where = [Road, Origin, bSaro] { return bSaro ? Road : FVector2D(Origin.X + Road.X, Origin.Z + Road.Y); };
			if (!bSaro) { St.Yaw = FMath::Atan2(-(Look.X - Road.X), -(Look.Y - Road.Y)); St.Pitch = -.04; }
		}
		Go(St, [this, Rig, S, P, bRoom, RoomCentre, Settle]
		{
			FS47FreeformSession* F = Session(); FS47WeatherLive* Wx = F ? F->Weather.Get() : nullptr;
			if (!Wx || !M->Player || !M->Web) { Tell(false, TEXT("Freeform only")); return; }
			if (bRoom) { const FVector2D C = RoomCentre(); AimAt(FVector(C.X + 1.0, 3.6, C.Y)); }
			else if (P.bSaro) AimAt(FVector(0, 3.0, 0)); // the station from its yard
			const TSharedPtr<FS47Sky> Sky = M->Life ? M->Life->Sky : nullptr;
			const double Stars0 = Sky.IsValid() ? Sky->StarDimming() : -1.0;
			if (!Rig->bKnown) { Rig->bKnown = true; Rig->bWasLive = Wx->DevLiveOn(); }
			Wx->DevLive(true);
			Wx->Dev(S.Kind, 240, S.ShowerH);
			// the rain: the game's own shower rain (FS47WeatherLive, SHOWER-RAIN-20261125) when it is switched on; otherwise, and for the storm's
			// .85 (INVASION's rain, not the weather's), the rig: NS_S47_Rain driven as the INVASION stage drives it (S47RainCover::Drive)
			Rig->Clear();
			Rig->bReal = FS47WeatherLive::ShowerRainOn() && S.RainForce < 0;
			if (!Rig->bReal)
			{
				Rig->bShower = S.Kind == EDev::Shower; Rig->Force = S.RainForce;
				if (AS47Web* W = M->Web.Get()) Rig->C = S47FxPass::Make(W, W->GetRootComponent(), S47FxPass::Rain, TEXT("S47WeatherSweepRainFx"));
				const TWeakObjectPtr<US47Main> WeakMain(M); // REVIEW5-20261125: the ticker can outlive the world (a map change, PIE end)
				const TWeakPtr<FWxRig> Weak = Rig;
				Rig->H = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak, WeakMain](float DtF)
				{
					const TSharedPtr<FWxRig> R = Weak.Pin();
					if (!R.IsValid()) return false;
					US47Main* Main = WeakMain.Get();
					if (!Main) { R->H.Reset(); R->C.Reset(); return false; } // (the world is gone: the ticker with it)
					if (!Main->Player) return true;
					const double Dt = FMath::Clamp(double(DtF), 0.0, .1);
					const S47Weather::FLive& L = S47Weather::Live();
					double K = 0;
					if (R->Force >= 0) K = R->Force;
					else if (R->bShower) { double Wet = 0, Cl = 0; bool bTh = false; S47Weather::ShowerCourse(L.ShowerH, true, K, Wet, Cl, bTh); }
					R->K = K;
					const S47FxPass::FRain Rt = S47FxPass::RainRates(K, S47FxPass::Tier(Main));
					const bool bWant = Rt.Cpu + Rt.Gpu > 0;
					const FVector Feet(Main->Player->Pos.X, Main->Player->FloorY, Main->Player->Pos.Z);
					UNiagaraComponent* N = R->C.Get();
					if (N)
					{
						if (bWant)
						{
							if (!N->IsActive()) N->Activate(true);
							S47RainCover::Drive(R->Cover, Main, N, Feet, Dt, Rt.Cpu, Rt.Gpu, Rt.Splash, FVector(L.DirX, L.DirZ, 0) * 260. * FMath::Max(.3, L.Wind), 1.0);
						}
						else if (N->IsActive()) N->DeactivateImmediate();
					}
					else if (bWant) S47RainCover::Step(R->Cover, Main, Feet, Dt); // (not loaded: the cover is still measured, nothing is drawn)
					if (bWant) S47RainCover::Claim(); // the weather's own shower rain stands aside: no rain twice
					return true;
				}), 0.f);
			}
			After(Settle, [this, Rig, S, P, bRoom, Sky, Stars0]
			{
				// REVIEW5-20261125: the session and its weather fetched again after the wait (not the pointer from before it)
				FS47FreeformSession* Fs = Session(); FS47WeatherLive* Wx = Fs ? Fs->Weather.Get() : nullptr;
				if (!Wx || !M || !M->Web) { Tell(false, TEXT("Freeform only (the session went during the wait)")); return; }
				const S47Weather::FLive& L = S47Weather::Live();
				bool bOk = true, bSkip = false; FString Said;
				// 1) the state is on the world
				bool bState = Wx->DevNow() == S.Kind && L.bOn;
				switch (S.Kind)
				{
				case EDev::Calm: bState &= L.Dust < .05 && L.Rain < .05 && L.Haze < .05; break;
				case EDev::Sand: bState &= L.Dust > .5; break;
				case EDev::Haze: bState &= L.Haze > .5; break;
				case EDev::Lightning: bState &= L.Lightning >= S47Weather::FDay::StormNight; break;
				case EDev::Shower:
				{
					double Rain = 0, Wet = 0, Cl = 0; bool bTh = false; S47Weather::ShowerCourse(L.ShowerH, true, Rain, Wet, Cl, bTh);
					// (indoors the world shows less of it: the room's own checks are the cover's)
					if (!bRoom) { if (Rain > .05) bState &= L.Rain > .02; if (Wet > .1) bState &= L.Wet > .02; }
					break;
				}
				default: break;
				}
				bOk &= bState;
				Said += FString::Printf(TEXT("state %s (%s)"), bState ? TEXT("on") : TEXT("NOT on"), *Wx->Describe().Left(150));
				// 2) the rain's Niagara runs when the state rains (the game's own component, or the rig's)
				const double K = Rig->bReal ? Wx->RainDrawn() : Rig->K;
				const S47RainCover::FState& Cover = Rig->bReal ? Wx->RainCoverNow() : Rig->Cover;
				const TCHAR* Whose = Rig->bReal ? TEXT("the weather's own") : TEXT("rig");
				// (the game's rain counts as wanted by the shower's course too, so a rain the weather failed to draw is a FAIL, not "none wanted")
				double CourseRain = 0;
				if (Rig->bReal && S.Kind == EDev::Shower) { double Wet = 0, Cl = 0; bool bTh = false; S47Weather::ShowerCourse(L.ShowerH, true, CourseRain, Wet, Cl, bTh); }
				const bool bRain = K > .02 || CourseRain > .05;
				if (bRain)
				{
					UNiagaraComponent* N = Rig->bReal ? nullptr : Rig->C.Get();
					const bool bMade = Rig->bReal ? Wx->RainFxOn() : N != nullptr;
					const bool bActive = Rig->bReal ? Wx->RainFxActive() : (N && N->IsActive());
#if WITH_EDITOR && WITH_EDITORONLY_DATA
					S47FxPass::AuditRain(false, nullptr);
#endif
					const UNiagaraSystem* Sys = S47FxPass::Has(S47FxPass::Rain) ? LoadObject<UNiagaraSystem>(nullptr, S47FxPass::Rain, nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
					if (!S47FxPass::Has(S47FxPass::Rain)) { bSkip = true; Said += TEXT("; SKIP rain FX: NS_S47_Rain not loaded"); }
					else if (!Sys || !Sys->IsValid() || !Sys->IsReadyToRun()) { bSkip = true; Said += TEXT("; SKIP rain FX: NS_S47_Rain invalid here (the GPU emitter in an editor run)"); }
					else if (bMade && bActive) Said += FString::Printf(TEXT("; rain FX active (%s, %.2f)"), Whose, K);
					else { bOk = false; Said += FString::Printf(TEXT("; rain FX NOT active (%s%s, rain %.2f, course %.2f)"), Whose, bMade ? TEXT("") : TEXT(", not made"), K, CourseRain); }
				}
				else Said += TEXT("; no rain wanted");
				// 3) in the control room with rain the cover is out
				if (bRoom)
				{
					const bool bCover = Cover.Cells.Num() > 0 && Cover.Alpha <= .01;
					bOk &= bCover;
					Said += FString::Printf(TEXT("; control room cover alpha %.2f, %d cells seen%s"), Cover.Alpha, Cover.Cells.Num(), bCover ? TEXT("") : TEXT(" (WRONG: rain must be out indoors)"));
				}
				// 4) the sky is only read: the stars as they were, INVASION's lift not on
				const double Stars1 = Sky.IsValid() ? Sky->StarDimming() : -1.0;
				const bool bSky = Sky.IsValid() && FMath::Abs(Stars1 - Stars0) < .02 && FS47Sky::InvasionLift == 1;
				bOk &= bSky;
				Said += FString::Printf(TEXT("; sky %s (stars %.2f -> %.2f)"), bSky ? TEXT("unchanged") : TEXT("CHANGED"), Stars0, Stars1);
				UE_LOG(LogS47WeatherSweep, Display, TEXT("S47: weather sweep %s @ %s: %s%s"), S.Label, bRoom ? TEXT("control room") : P.Name, bOk ? TEXT("ok") : TEXT("BAD"), *(FString(TEXT(" ")) + Said));
				Tell(bOk, FString::Printf(TEXT("%s%s"), bSkip ? TEXT("(rain FX SKIP) ") : TEXT(""), *Said).Left(480), 9);
			});
		});
	};

	for (const FWxState& S : States)
		for (const FWxPlace& P : Places)
		{
			const FWxState SC = S; const FWxPlace PC = P;
			E.AddFreeform(Group, FString::Printf(TEXT("%s: %s"), S.Label, P.Name), FString::Printf(TEXT("%.0f:%02.0f, the weather set by F10's own, then a picture and its checks"), FMath::FloorToDouble(S.Hour), FMath::Frac(S.Hour) * 60), [Shot, SC, PC] { Shot(SC, PC, false); });
		}
	for (const FWxState& S : States)
		if (Rains(S))
		{
			const FWxState SC = S;
			E.AddFreeform(Group, FString::Printf(TEXT("%s: SARO control room"), S.Label), TEXT("under the ceiling in the rain: the rain's cover alpha is 0"), [Shot, SC] { Shot(SC, Places[0], true); });
		}
	E.AddFreeform(Group, TEXT("Weather (all): put the weather back"), TEXT("the day's own weather again, the developer weather as it was before this group"), [this, Rig]
	{
		FS47FreeformSession* F = Session(); FS47WeatherLive* Wx = F ? F->Weather.Get() : nullptr;
		if (!Wx) { Tell(false, TEXT("Freeform only")); return; }
		Rig->Clear();
		Wx->Dev(EDev::None, 0);
		if (Rig->bKnown) Wx->DevLive(Rig->bWasLive);
		const bool bBack = Wx->DevNow() == EDev::None && FS47Sky::InvasionLift == 1;
		Tell(bBack, FString::Printf(TEXT("the weather is the day's own again (developer weather %s, sky lift %.2f)"), Wx->DevNow() == EDev::None ? TEXT("off") : TEXT("STILL ON"), FS47Sky::InvasionLift), 6);
	});
}
