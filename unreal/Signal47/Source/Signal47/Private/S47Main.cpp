#include "S47Main.h"
#include "S47CountyMap.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "S47UfoClose.h"
#include "S47RockLanding.h"
#include "S47IndoorAudio.h"
#include "S47PlayLog.h"
#include "S47SaroWallWatch.h"
#include "S47LandWindmill.h"
#include "S47LandLineShack.h"
#include "S47LandMine.h"
#include "S47LandCairn.h"
#include "S47DirectorCam.h"
#include "S47DevWaves.h"
#include "S47MidnightShift.h"
#include "S47MidnightLink.h"
#include "S47AlienInPlay.h"
#include "S47CarPaint.h"
#include "S47TripoCreature.h"
#include "S47EyeGlint.h"
#include "S47Flashlight.h"
#include "S47Sky.h"
#include "S47FreeformInWorldTest.h"
#include "S47FieldRadio.h"
#include "S47Stress.h"
#include "S47Omen.h"
#include "S47GearFlicker.h"
#include "S47Soundscape.h"
#include "S47Animals.h"
#include "S47StationInsects.h"
#include "S47CalicheFx.h"
#include "S47StationDressing.h"
#include "S47StationLook.h"
#include "S47OneStation.h"
#include "S47StationSurfaces.h"
#include "S47StationExterior.h"
#include "S47StationGrime.h"
#include "S47StationShelves.h"
#include "S47StationWindow.h"
#include "S47CalicheLift.h"
#include "S47FreeformTest.h"
#include "S47FreeformJourneyTest.h"
#include "S47Freeform.h"
#include "S47FreeformWorld.h"
#include "S47Thoughts.h"
#include "S47LocationCards.h"
#include "S47FreeformDirector.h"
#include "S47HighwayUfo.h"
#include "S47HighwayUfoTest.h"
#include "S47GradeTest.h" // SCEN-GRADE-20261122
#include "S47CattleGuardTest.h"
#include "S47PropFix.h" // PROP-FIX-20261124
#include "S47PumpTest.h"
#include "S47ArroyoTest.h"
#include "S47CairnTest.h"
#include "S47SchoolYardTest.h"
#include "S47AlienDoorTest.h"
#include "S47ShadowManTest.h"
#include "S47HaulroadTest.h"
#include "S47M1ViewTest.h"
#include "S47WaterTankTest.h"
#include "S47ExposedTest.h"
#include "S47RedHillTest.h" // SCEN-REDHILL-20261122
#include "S47UfoVisualTest.h"
#include "S47ArrayOrbsTest.h"
#include "S47SiegeTest.h"
#include "S47DevEvents.h"
#include "S47Rhythm.h"
#include "S47Evening.h"
#include "S47Substation.h"
#include "S47Office.h"
#include "S47RoomLights.h"
#include "S47SaroInterior.h"
#include "S47SaroToilet.h"
#include "S47SaroLocks.h"
#include "S47GraphicsTest.h"
#include "S47SkyVisitors.h"
#include "S47PlasterCast.h"
#include "S47GreyErrand.h"
#include "S47LandPlaceFixes.h"
#include "SS47Widgets.h"
#include "S47TownLayer.h"
#include "S47Diner.h"
#include "S47MotelTv.h"
#include "S47Seen.h"
#include "S47Web.h"
#include "Misc/Parse.h"
#include "S47TripoNpcs.h"
#include "S47Lived.h"
#include "S47FarmLights.h"
#include "S47SaroRooms.h"
#include "S47SaroInside.h"
#include "S47SaroLegacyCleanup.h"
#include "S47Rx3Detail.h"
#include "S47SaroPeriodProps.h"
#include "S47PeriodFixtures.h"
#include "S47SaroFixes.h"
#include "S47Lookdev.h"

#include "S47Flow.h"
#include "S47Radio.h"
#include "S47NightLine.h"
#include "S47TripRadio.h"
#include "S47Score.h"
#include "S47Sideband.h"
#include "S47Three.h"
#include "Misc/CommandLine.h"
#include "S47HUD.h"
#include "S47Night.h"
#include "S47Phones.h"
#include "S47SaroNight.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47Audio.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WorldLife.h"
#include "S47PassCurve.h"
#include "S47FeltEvents.h"
#include "S47TownCars.h"
#include "S47TownHumour.h"
#include "S47WildLife.h"

namespace
{
	TWeakObjectPtr<US47Main> GMain; // the game in play (one world at a time)
}

namespace S47CountyAudio
{
	// Freeform E keeps one driving leg. Acoustic location follows the listener,
	// never the leg name. Cache only weak references, not editor coordinates.
	struct FPlaces
	{
		TWeakObjectPtr<ULevel> Level;
		int32 Count = 0;
		TWeakObjectPtr<AActor> Diner;
		TArray<TWeakObjectPtr<AActor>> Town, Motel, Stops;
		TWeakObjectPtr<AActor> Station;
		double LastLook = -1.;
		FVector LastFeet = FVector::ZeroVector;
		bool bRoom = false;

		void Bind(ULevel* Live)
		{
			if (Level.Get() == Live && Count == Live->Actors.Num()) return;
			*this = FPlaces{};
			Level = Live;
			Count = Live->Actors.Num();
			int32 Diners = 0;
			for (AActor* A : Live->Actors)
			{
				if (!IsValid(A)) continue;
				for (FName Tag : A->Tags)
				{
					if (Tag == TEXT("Caliche6B.Plot_saro")) Station = A;
					else if (Tag == TEXT("Caliche6B.Plot_gasStation") || Tag == TEXT("Caliche6B.Plot_radio")) Town.Add(A);
					else
					{
						const FString Id = Tag.ToString();
						if (!Id.StartsWith(TEXT("S47County."))) continue;
						if (Id.EndsWith(TEXT(".Anchor"))) Stops.Add(A);
						if (!Id.EndsWith(TEXT(".Floor")) || !A->IsA<AStaticMeshActor>()) continue;
						if (Id.StartsWith(TEXT("S47County.Motel."))) Motel.Add(A);
						if (Id.StartsWith(TEXT("S47County.Town."))) Town.Add(A);
						if (Tag == TEXT("S47County.Town.Diner.Floor")) { ++Diners; Diner = A; }
					}
				}
			}
			if (Diners != 1) Diner.Reset();
		}
	};

	static FPlaces* Places(const US47Main* Main)
	{
		if (!Main || !Main->IsFreeform() || !Main->Web) return nullptr;
		UWorld* Scene = Main->Web->GetWorld();
		if (!S47CountyMap::IsCountyE(Scene) || !Scene->PersistentLevel) return nullptr;
		static FPlaces Sites;
		Sites.Bind(Scene->PersistentLevel);
		return &Sites;
	}

	static FVector Listener(const US47Main* Main)
	{
		const auto* P = Main->Player.Get();
		if (Main->World && Main->World->bDriving) return S47Three::ToThree(P->EyeUE());
		return FVector(P->Pos.X, P->FloorY, P->Pos.Z);
	}

	static bool Indoors(const US47Main* Main)
	{
		FPlaces* Sites = Places(Main);
		if (!Sites || Main->Player->OnRoof()) return false;
		const FVector Feet = Listener(Main);
		// Match IndoorAudio's 10 Hz probe, refreshing immediately after a relocation.
		if (Main->T < Sites->LastLook || Main->T - Sites->LastLook >= .1 || !Feet.Equals(Sites->LastFeet, 1.))
		{
			Sites->LastLook = Main->T;
			Sites->LastFeet = Feet;
			Sites->bRoom = S47IndoorAudio::Traced(Main->Web->GetWorld(), Feet, Main->Player).Interior > .7;
		}
		return Sites->bRoom;
	}

	// Also used by S47Score. None selects the existing non-County logic.
	FName Zone(const US47Main* Main)
	{
		const FPlaces* Sites = Places(Main);
		if (!Sites || !Main->Player) return NAME_None;
		const FVector Point = S47Three::ToUE(Listener(Main));
		auto Near = [&Point](const TArray<TWeakObjectPtr<AActor>>& Group, double Metres)
		{
			for (const auto& Ref : Group)
			{
				const AActor* A = Ref.Get();
				if (!A) continue;
				if (A->IsA<AStaticMeshActor>())
				{
					// County floors are scaled one-metre cubes. Include the forecourt.
					const FTransform& T = A->GetActorTransform();
					const FVector Local = T.InverseTransformPositionNoScale(Point).GetAbs();
					const FVector Half = T.GetScale3D().GetAbs() * 50.;
					if (Local.X <= Half.X + Metres*100. && Local.Y <= Half.Y + Metres*100. && Local.Z < 1500.) return true;
				}
				else if (FVector::DistSquared(Point, A->GetActorLocation()) <= FMath::Square(Metres*100.)) return true;
			}
			return false;
		};
		if (Near(Sites->Motel, 4.)) return TEXT("motel");
		if (Near(Sites->Town, 32.)) return TEXT("diner");
		if (Near(Sites->Stops, 35.)) return TEXT("stop");
		if (Sites->Station.IsValid() && FVector::DistSquared(Point, Sites->Station->GetActorLocation()) <= FMath::Square(10000.)) return TEXT("saro");
		return TEXT("road");
	}
}

US47Main* US47Main::Get(const UObject* WorldContext)
{
	(void)WorldContext;
	if (!GMain.IsValid())
	{
		// made on first use; the HUD fills it in when the game starts
		US47Main* M = NewObject<US47Main>(GetTransientPackage());
		M->AddToRoot();
		GMain = M;
	}
	return GMain.Get();
}

// QUICK-REPAIR-20261124: the short repair's box does not count as a panel: the night goes on round it (FS47FreeformWorld::MiniRunsClock)
bool US47Main::ModalOpen() const { return UI && UI->Modal() && !(Freeform && Freeform->Field && Freeform->Field->MiniRunsClock()); }

bool US47Main::OneAtATime() const { if (HighwayUfo && HighwayUfo->Busy()) return true; if (IsFreeform()) return (Freeform && Freeform->Director && Freeform->Director->Busy()) || S47DirectorCam::On(this) || FS47DevWaves::On(this) || S47AlienInPlay::Live(this); /* ALIEN-INPLAY-20261120: an encounter of the figures' brain in a normal night */ /* DIRECTOR-MODE-01: the director's camera */ return (Evening && Evening->MealBusy()) || (Night && Night->OneAtATime()); }

void US47Main::RequestAutosave(bool bMilestone)
{
	if (Flow) Flow->RequestAutosave(bMilestone);
}

void US47Main::MarkSaveMilestone(const FString& Why)
{
	if (Flow) Flow->MarkSaveMilestone(Why);
}

void US47Main::Step(double Dt)
{
	T += Dt;
	if (Mode == EMode::Play) Playtime += Dt;
	if (Flow) Flow->Step(Dt);
	if (CountyLink) CountyLink->Tick();
#if !UE_BUILD_SHIPPING
	static const bool bCountyPair=FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairHost")) || FParse::Param(FCommandLine::Get(),TEXT("S47CountyPairGuest"));
	if (bCountyPair) FS47MidnightLink::TestTick(this);
#endif
	static const bool bMidnightTest = FParse::Param(FCommandLine::Get(), TEXT("S47MidnightTest"));
	static const bool bMidnightWalk=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightWalkTest"));
#if !UE_BUILD_SHIPPING
	static const bool bMidnightFullWalk=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightFullWalkTest"));
	if (bMidnightFullWalk) S47MidnightTest::FullWalk(this,Dt);
	else
#endif
	if (bMidnightWalk) S47MidnightTest::Walk(this,Dt);
	else if (bMidnightTest) S47MidnightTest::Step(this, Dt);
	if (const TSharedPtr<FS47MidnightShift> Shift = Midnight)
	{
		if (bPausedByMenu) { Shift->ClearFocus(); if(Shift->SharedHuntRunning()) Shift->Step(Dt); if(Midnight==Shift) Shift->StepScore(true); return; }
		Shift->Step(Dt);
		if (Midnight != Shift) return;
		Shift->StepCloserLook(Dt); // s47.caliche.CloserLook: the closer look in Night Shift (it returns below, before US47Phones::LookStep)
		if (Life) Life->Step(Dt);
		if (!TripoNpcs) TripoNpcs = MakeShared<FS47TripoNpcs>(this);
		TripoNpcs->Step();
		if (!StationDressing) StationDressing = MakeShared<FS47StationDressing>(this);
		StationDressing->Step();
		if (!StationLook) StationLook = MakeShared<FS47StationLook>(this);
		StationLook->Step();
		if (!StationSurfaces) StationSurfaces = MakeShared<FS47StationSurfaces>(this);
		StationSurfaces->Step();
		S47StationExterior::Step(this); // L-04/L-07
		S47StationGrime::Step(this); // L-10
		S47StationShelves::Step(this); // L-11
		S47StationWindow::Step(this); // L-12
		S47CalicheLift::Step(this); // MODEL-LIFT (s47.look.GasModels)
		// ONE-STATION-20261208 (S47OneStation.h): the canopy's moths and the one station's step in the Night Shift too
		if (!StationInsects) StationInsects = MakeShared<FS47StationInsects>(this);
		StationInsects->Step(Dt);
		if (!CalicheFx) CalicheFx = MakeShared<FS47CalicheFx>(this);
		CalicheFx->Step(Dt);
		if (Night) Night->FlashlightStep(Dt);
		S47OneStation::Step(this);
		Shift->StepScore(ModalOpen());
		if (Player && Audio)
		{
			S47IndoorAudio::Step(this, Dt);
			const FString Place=S47IndoorAudio::Current()>.7 ? TEXT("room") : TEXT("yard");
			if(Place!=Space) { Space=Place; Audio->SetSpace(Space); }
			Audio->NightLife(ModalOpen() ? 0.f : float(Dt), Player->Pos, Story ? Story->Clock() : 0.);
		}
		if (Hud) Hud->SetPrompt(Shift->UpdateFocus(), FString());
		return;
	}
	if (SkyVisitors && SkyVisitors->StepFinaleTest()) return;
	if (Audio && Audio->TitleTextureOn())
	{
		if (Mode != EMode::Title) Audio->TitleTexture(false);
		else if (Audio->Ctx) Audio->TitleTextureFrame(Audio->Ctx->CurrentTime());
	}
	const bool bFree = IsFreeform();
	if (Freeform && bFree) Freeform->Step(Dt);
	const bool bCountySites = bFree && Web && S47CountyMap::IsCountyE(Web->GetWorld());
	if (!bCountySites) S47LandPlaceFixes::Update(this, Dt); // LAND-PLACES-FIXES-20261114: the shack's and the cairn's walk boxes and truck obstacles, where they stand
	if (bFree) S47GreyErrand::Update(this, Dt); // GREY-ERRAND-20261114: the small grey ones on their own round of SARO (S47GreyErrand.h)
	S47PlasterCast::Update(this); // PLASTER-CAST-20261114: plaster casts of prints (S47PlasterCast.h); outside Freeform's rules it hides what it drew
	S47PlayLog::Step(this, Dt); // PLAYLOG-20261115: the play log (S47PlayLog.h)
	S47Thoughts::Step(this, Dt); S47LocationCards::Step(this, Dt); // UI-20261112 (Tom): the thoughts that wait and 02:00; the location card of a place just come to
	if (!bFree && Evening) Evening->Step(Dt);
	if (Office) Office->Step(Dt); // Doors, drawers and room visibility also update in Freeform.
	if (World) World->Update(Dt, T); // Parked native vehicle choices also exist before any road leg is built.
	if (HighwayUfo) HighwayUfo->Step(Dt);
	if (HighwayUfoTest) HighwayUfoTest->Step(Dt);
	if (GradeTest) GradeTest->Step(Dt); // SCEN-GRADE-20261122
	if (CattleGuardTest) CattleGuardTest->Step(Dt);
	if (PumpTest) PumpTest->Step(Dt); // SCEN-PUMP-20261122
	if (ArroyoTest) ArroyoTest->Step(Dt); // SCEN-ARROYO-20261121
	if (CairnTest) CairnTest->Step(Dt);
	// Decide once per tick so entering or leaving stage 7 cannot run the fixture twice.
	const bool bYardAfterLamp = SchoolYardTest && SchoolYardTest->CaptureAfterLamp();
	if (SchoolYardTest && !bYardAfterLamp) SchoolYardTest->Step(Dt);
	if (AlienDoorTest) AlienDoorTest->Step(Dt); // PLAY-31-19
	if (M1ViewTest) M1ViewTest->Step(Dt);
	if (ShadowManTest) ShadowManTest->Step(Dt); // SCEN-SHADOWMAN-20261121
	if (HaulroadTest) HaulroadTest->Step(Dt); // SCEN-HAULROAD-20261122
	if (WaterTankTest) WaterTankTest->Step(Dt); // SCEN-WATERTANK-20261121
	if (ExposedTest) ExposedTest->Step(Dt);
	if (RedHillTest) RedHillTest->Step(Dt); // SCEN-REDHILL-20261122
	if (UfoVisualTest) UfoVisualTest->Step(Dt);
	if (ArrayOrbsTest) ArrayOrbsTest->Step(Dt);
	if (SiegeTest) SiegeTest->Step(Dt); // SCEN-SIEGE-20261122
	if (DevEvents) { DevEvents->Step(Dt); DevEvents->ControlTest(Dt); }
	S47DirectorCam::Tick(this, Dt); // DIRECTOR-MODE-01: the director's free camera (its keys, its text, leaving by itself)
	if (Rhythm) Rhythm->Observe(Dt);
	if (FreeformInWorldTest) FreeformInWorldTest->Step(Dt);
	if (FreeformTest) FreeformTest->Step(Dt);
	if (FreeformJourneyTest) FreeformJourneyTest->Step(Dt);
	if (Substation)
	{
		if (bFree) Substation->StepVisuals(Dt); // Shared site feedback, without advancing authored T01/T02.
		else Substation->Step(Dt);
	}
	const bool bOpening = Evening && Evening->Opening();
	// main.ts, after game.update: the walk gap to STATION 01 from chapter three, the old road's barricades
	// open from chapter five's road (World.setStoryPlaces)
	if (bFree && Mode == EMode::Play && World) World->SetStoryPlaces(true, true);
	// (the old Story night: both shut, as they opened in chapters three and six; STORY-OUT-20261123)
	if (!bFree && Mode == EMode::Play && World && Story) World->SetStoryPlaces(false, false);
	if (Mode == EMode::End)
	{
		if (TownLayer) TownLayer->Leave(true);
		if (Score && Score->HasAudio()) Score->Stop();
		if (Radio && ((CarRadio && (CarRadio->bOn || CarRadio->Carrying())) || (DinerRadio && DinerRadio->bOn))) Radio->Reset(0);
	}
	if (!Player || !Audio) return;
	const FVector P = Player->Pos;
	// TV-SCHEDULE-20261109 (Tom): the late programme on the motel office's set in both modes, by the station's hours; the test card
	// the rest of the day (and at every hour without the local frame pack). -S47MotelTvFilm or -S47TvOnAir: the film at any hour.
	// TV-CHANNEL-20261110 (Tom: every set on the one channel): the station's day goes on here, once a frame. Freeform: on the air
	// from six until two, then the sign-off in front of whoever is watching, the card and snow (FS47TvProgramme::Advance); the
	// story keeps the late station's hours. Dale's set (S47OfficeTv) and the motel office's read it.
	const double TvClock = bFree && Freeform ? Freeform->Clock() : Story ? Story->Clock() : 0;
	FS47TvProgramme::ChannelStep(TvClock, Mode == EMode::Play ? Dt : 0.0, bFree && Freeform);
	if (TownLayer && TownLayer->MotelTv)
	{
		FS47MotelTv& Set = *TownLayer->MotelTv;
		Set.bChannel = bFree && Freeform; Set.Air = FS47TvProgramme::Air();
		Set.bCardOnly = Set.bChannel ? Set.Air != FS47TvProgramme::EAir::Programme && Set.Air != FS47TvProgramme::EAir::SignOff
			: !(FS47TvProgramme::ForcedOnAir() || FS47TvProgramme::OnAir(TvClock));
	}
	if (!bFree && Mode == EMode::Play && TownLayer) TownLayer->WorldStep(Dt);
	// NEON-20261119: Freeform does not run the town layer's step (the diner's Update is Story's): the diner's neon goes on here
	if (bFree && Mode == EMode::Play && TownLayer && TownLayer->Diner && Web) TownLayer->Diner->NeonStep(this->T, Web->Area() == TEXT("diner") || Web->Area() == TEXT("road"));
	// MOTEL-REAL-20261108: in Freeform the town layer's world step does not run, so the motel office's set never got past the
	// first frame it was painted with. Its picture (the late programme, or the test card and its snow) and its sound go on here;
	// none of the story's television event (bOk false). -S47MotelTvFrozen: as before, for a picture before and after.
	if (bFree && Mode == EMode::Play && TownLayer && TownLayer->MotelTv && Web && !FParse::Param(FCommandLine::Get(), TEXT("S47MotelTvFrozen")))
	{
		FS47MotelTvIn Tv; Tv.bSaro = Web->Area() == TEXT("saro"); Tv.Cam = FS47Cam::Of(Player, 5000); Tv.Clock = Freeform ? Freeform->Clock() : 0;
		Tv.Jam = FMath::Max(Freeform ? double(Freeform->ScreenInterference()) : 0.0, FS47TvProgramme::JamAsked());
		TownLayer->MotelTv->Update(Dt, Tv);
	}
	// main.ts: the closer look, the lens narrowing while right mouse is held (S47Phones.cpp)
	if (Phones) Phones->LookStep(Dt);
	// M2: what is out there near the player, then what reads it: the gear (before the flashlight's own update, which shows it),
	// the night's sounds, the animals. Each does nothing outside Freeform and gives back what it touched.
	if (!Omen) Omen = MakeShared<FS47Omen>(this);
	if (!Gear) Gear = MakeShared<FS47GearFlicker>(this);
	if (!Soundscape) Soundscape = MakeShared<FS47Soundscape>(this);
	if (!Animals) Animals = MakeShared<FS47Animals>(this);
	Omen->Step(Dt);
	S47UfoClose::Step(this, Dt); // UFO-CLOSE-20261203: the craft up close (its sources are on the omen from the next frame)
	S47RockLanding::Step(this, Dt); // ROCK-LANDING-20261205 (s47.ufo.RockLanding, N-45): night 9, the craft down at the flat-top rock, three in its light
	Gear->Step(Dt);
	Soundscape->Step(Dt);
	S47FeltEvents::Step(this, Dt); // FELT-EVENTS-20261204 (s47.events.Felt): the lamps and rooms the scene events put out or shake, given back on time
	S47PassCurve::Step(this, Dt); // PASS-CURVE-20261203 (s47.night.PassCurve): a passing craft takes the near lamps and the crickets down on one curve
	Animals->Step(Dt);
	// WORLD-LIFE-20261114 (s47.world.Life): the land's small animals by the hour, and Caliche's cars with their people (Freeform only)
	if (!bCountySites)
	{
		S47WildLife::Step(this, Dt);
		S47TownCars::Step(this, Dt);
		// TOWN-HUMOUR-20261122 (s47.town.Humour): the town's small funny things by day
		S47TownHumour::Step(this, Dt);
	}
	// GAS-STATION-LIFT-01: the moths under the gas station's tubes (after the night's sounds: they leave in its hush)
	if (!StationInsects) StationInsects = MakeShared<FS47StationInsects>(this);
	StationInsects->Step(Dt);
	if (!CalicheFx) CalicheFx = MakeShared<FS47CalicheFx>(this);
	CalicheFx->Step(Dt);
	if (!StationDressing) StationDressing = MakeShared<FS47StationDressing>(this);
	StationDressing->Step();
	if (!StationLook) StationLook = MakeShared<FS47StationLook>(this);
	StationLook->Step();
	if (!StationSurfaces) StationSurfaces = MakeShared<FS47StationSurfaces>(this);
	StationSurfaces->Step();
	S47StationExterior::Step(this); // L-04/L-07
	S47StationGrime::Step(this); // L-10
	S47StationShelves::Step(this); // L-11
	S47StationWindow::Step(this); // L-12
	S47CalicheLift::Step(this); // MODEL-LIFT (s47.look.GasModels)
	S47OneStation::Step(this); // ONE-STATION-20261208: the fixtures outside the Night Shift, the static SARO rack, the REGULAR pump's choice
	// main.ts: the flashlight held from the eyes (core/Flashlight.ts)
	if (Night) Night->FlashlightStep(Dt);
	if (bYardAfterLamp && SchoolYardTest) SchoolYardTest->Step(Dt);
	// the player's strain (after the flashlight: a lit lamp is one thing it reads)
	if (!Stress) Stress = MakeShared<FS47Stress>(this);
	Stress->Step(Dt);
	const FName CountyZone = S47CountyAudio::Zone(this);
	const bool bCounty = !CountyZone.IsNone();
	const bool bCountyField = bCounty && CountyZone != TEXT("saro") && World && !World->bDriving;
	if (bCountyField)
	{
		// Do not feed the previous frame's room flag back into the enclosure test.
		const bool bInside = S47CountyAudio::Indoors(this);
		const FString Acoustic = bInside ? TEXT("room") : TEXT("yard");
		if (Space != Acoustic) { Space = Acoustic; Audio->SetSpace(Space); }
	}
	if (bCounty && Mode == EMode::Play && !Radio && Audio->Ctx) InitRadio();
	// main.ts radioStep: the car's and the diner's receivers, the radio, the trip's radio
	if (Mode == EMode::Play && !bOpening) RadioStep(Dt);
	// main.ts: the night outside (core/ambience.ts) heard from where the player stands
	if (Mode == EMode::Play) Audio->NightLife(float(ModalOpen() ? 0.0 : Dt), bCounty ? S47CountyAudio::Listener(this) : P, bCounty && Freeform ? Freeform->Clock() : Story ? Story->Clock() : 0.0);
	// main.ts: the music by cue (core/score.ts)
	if (Mode == EMode::Play && Score && !bOpening)
	{
		// D45-20261110 (Tom, d45: the town's piece played on while the tall one came at the feed store): in Freeform the set's own
		// reading of what is near picks the cue (FS47FieldRadio::MusicMood: heard, eerie; seen or close, tension; coming, action).
		// Story keeps the music it had: only a body in view asks for anything.
		if (bFree && FieldRadio)
		{
			double MoodUrgency = 0;
			const FString MoodCue = FieldRadio->MusicMood(MoodUrgency);
			Score->RequestMood(MoodCue, MoodUrgency);
		}
		else
		{
			const double Danger = FieldRadio ? FieldRadio->ObservedThreat() : 0;
			Score->RequestMood(Danger >= 1 ? TEXT("action") : Danger > 0 ? TEXT("tension") : FString(), Danger);
		}
		// SIDEBAND-20261113, channels: in Freeform, with "Music reacts" on, an own mix plays as its stems and the tension lets them in and out
		// (TOM-0112-20261201: not in INVASION with s47.music.SidebandInvasion 0: its piece is the plain mix)
		Score->SetStems(bFree && Sideband && Sideband->Reacts == S47Sideband::EMode::On && !FS47Sideband::InvasionOff(this), Sideband ? Sideband->Tension() : 0.);
		Score->Update(bPausedByMenu ? 0 : Dt, Score->MusicWant(), Score->MusicHeld());
		// Critics, 10 Nov: the bought ground under a meeting is the music then (Tom's idea); the score stands back to a third.
		// D45-20261110: in Freeform a place's own piece (town, dawn, the motel, the drive) goes all but under it, and already as
		// something is heard coming, until the cue for it has crossed in.
		// SIDEBAND-20261113: with the colour bus in, the score stands back at the bus's head (the score alone: FLARES' bed and
		// stingers join after it), and the score's own bus keeps the listening duck, which takes all of it.
		const bool bPlacePiece = bFree && Score->PlacePieceSounding();
		const double Dread = FieldRadio ? FieldRadio->DreadNow() : 0., Heard = bFree && FieldRadio ? FieldRadio->Approach() : 0.;
		if (Sideband && Score->Inserted())
		{
			Score->SetDuck(Score->MusicDuck());
			Sideband->SetStandBack(Sideband->StandBackFor(bPlacePiece, Dread, Heard));
		}
		else Score->SetDuck(Score->MusicDuck() * FS47Score::DreadDuck(bPlacePiece, Dread, Heard));
	}
	if (Sideband) Sideband->Step(Mode == EMode::Play && !bPausedByMenu && !bOpening ? Dt : 0.);
	// main.ts: the face's print come up, seenStep, curveStep, then the night's things (S47Night.cpp)
	if (Night && !bOpening) Night->Step(Dt);
	// SHADE-GLINT-20261203: the Shadow Man's faint eye glint is lit by the flashlight's edge (S47EyeGlint::EdgeK)
	S47EyeGlint::SetLamp(Night && Night->Flashlight.IsValid() ? Night->Flashlight->Light() : nullptr);
	if (Player) S47EyeGlint::Step(Player->EyeUE(), Life && Life->Sky.IsValid() ? Life->Sky->Daylight() : 0.);
	// main.ts: every frame, the dishes' lamps, the sky light, the reel's own timer (S47SaroNight.cpp)
	if (!bFree && SaroNight && !bOpening) SaroNight->Frame(Dt);
	// main.ts: the acoustic space, from where the player stands
	FString Sp;
	if (World && World->bDriving) Sp = US47Audio::CabSpaceOn() ? TEXT("cab") : TEXT("lab"); // SOUND-SPACE-20261202: the cab its own muffled space
	else if (bCountyField) Sp = Space;
	else if (World && (World->Area == TEXT("station01") || World->Area == TEXT("room6") || World->Area == TEXT("diner"))) Sp = World->Indoors(P) ? TEXT("room") : TEXT("yard");
	else if (Web)
	{
		static const TCHAR* Indoors[] = { TEXT("room.bounds"), TEXT("annex.zone.southDoor"), TEXT("annex.zone.corridor"), TEXT("annex.zone.recordsDoor"), TEXT("annex.zone.records") };
		bool bIn = !bCounty && Web->Rect(TEXT("world.motel.zones[2]")).Contains(P);
		for (const TCHAR* B : Indoors) bIn |= Web->Rect(B).Contains(P);
		bIn |= Office && Office->Contains(P);
		bIn |= S47SaroInterior::ContainsPassingBay(Web, P);
		bIn |= S47SaroToilet::Contains(this, P); // SARO-TOILET-20261116: the restroom off the corridor's end
		bIn |= Web->Area() == TEXT("saro") && S47SaroInterior::BandsOn() && S47SaroInterior::DoorBandAt(P.X, P.Z); // ROOM-VIS-20261124: its threshold too
		Sp = bIn ? TEXT("room") : Web->Rect(TEXT("yard.zone.lab")).Contains(P) ? TEXT("lab") : TEXT("yard");
		if (Player && Player->OnRoof()) Sp = TEXT("yard"); // LADDERS-20261126: on SARO's roof (or its ladder) the night is all round
	}
	if (Sp != Space) { Space = Sp; Audio->SetSpace(Sp); }
	S47IndoorAudio::Step(this, Dt); // INDOOR-QUIET-20261120: no outdoor sound inside a building (S47IndoorAudio.h)
	// main.ts: the extension has no windows: draw its rooms only from inside, or through the open door
	// (the archive's drawer, box and switchboard and the records room's dust are in them; the exit's
	// leaf open is the door's state here, annex.exitOpen in the web version)
	if (Web)
	{
		bool bIn = false;
		for (const TCHAR* B : { TEXT("annex.zone.southDoor"), TEXT("annex.zone.corridor"), TEXT("annex.zone.recordsDoor"), TEXT("annex.zone.records") }) bIn |= Web->Rect(B).Contains(P);
		bIn |= Office && Office->Contains(P);
		bIn |= S47SaroInterior::ContainsPassingBay(Web, P);
		bIn |= S47SaroToilet::Contains(this, P); // SARO-TOILET-20261116: from the restroom the corridor is there through its door
		bIn |= Web->Rect(TEXT("room.bounds")).Contains(P) && Web->Obj(TEXT("room.southDoorHinge")).Rotation().Y > 0.01;
		bIn |= Web->DoorStates().FindRef(TEXT("exit")) && Web->Rect(TEXT("world.crossing.zone.stoop")).Contains(P);
		bIn |= Web->Rect(TEXT("annex.zone.exitDoor")).Contains(P);
		// ROOM-VIS-20261124: and in every annex door's band (S47SaroInterior.h; the restroom's threshold was in no zone)
		const TCHAR* Band = Web->Area() == TEXT("saro") && S47SaroInterior::BandsOn() ? S47SaroInterior::DoorBandAt(P.X, P.Z) : nullptr;
		const bool bByBand = !bIn && Band;
		bIn |= Band != nullptr;
		FS47Obj Interior = Web->Obj(TEXT("annex.interior"));
		const bool bDrawn = Mode == EMode::Play && (!World || World->Area == TEXT("saro")) && bIn;
		// one line when it is hidden or shown at SARO (a second at most; the changes in between are counted)
		if (Interior && bDrawn != Interior.Visible() && Web->Area() == TEXT("saro"))
		{
			static double LastRoomVisLog = -1e9; static int32 RoomVisQuiet = 0;
			if (T - LastRoomVisLog >= 1.)
			{
				const FString What = FString::Printf(TEXT("annex interior %s at (%.2f %.2f)%s%s%s"), bDrawn ? TEXT("shown") : TEXT("hidden"), P.X, P.Z,
					Mode != EMode::Play ? TEXT(", not playing") : bByBand ? *FString::Printf(TEXT(", by the %s door band"), Band) : bIn ? TEXT(", in a zone") : TEXT(", in no zone"),
					RoomVisQuiet > 0 ? *FString::Printf(TEXT(", %d changes not logged"), RoomVisQuiet) : TEXT(""), S47SaroInterior::BandsOn() ? TEXT("") : TEXT(" (bands off)"));
				UE_LOG(LogTemp, Display, TEXT("S47: room vis: %s"), *What);
				S47PlayLog::Note(this, TEXT("ROOMVIS"), What);
				LastRoomVisLog = T; RoomVisQuiet = 0;
			}
			else ++RoomVisQuiet;
		}
		Interior.SetVisible(bDrawn);
	}
	// main.ts: ui.examine, what a closer look says under the crosshair
	if (Phones) Phones->ExamineStep();
	// main.ts: the sky, the lamps, the shared lights, the fog's colour, the painted horizon, the areas'
	// glows and windows (and World.update's light in the air), the ground cover before the picture
	if (Life) Life->Step(Dt);
	if (RoomLights) RoomLights->Step(Dt);
	if (Web && Web->IsLoaded())
	{
		if (!TripoNpcs) TripoNpcs = MakeShared<FS47TripoNpcs>(this);
		TripoNpcs->Step();
		// SHERIFF-CAR (Tom 9 November: the cars in town drawn as grey clay): every car in the town's own materials (S47CarPaint.h).
		S47CarPaint::Step(Web.Get(), Dt);
		FS47SaroRooms::Update(this, Dt);
		S47SaroWallWatch::Guard(this, Dt); // WORLD-04 (26 November): s47.fix.World04
		S47Lived::Update(this, Dt);
		// FARM-LIGHTS (Tom, 9 November): the barn's swinging bulb, the yard's dusk-to-dawn lamp, the old house's lit room. Freeform only.
		if (!bCountySites) S47FarmLights::Update(this, Dt);
		if (!bCountySites)
		{
			// LAND-PLACES-WINDMILL-20261114: the windmill's model on the Baca lease and at the farm: its seat, its wheel, head, rod and lid.
			S47LandWindmill::Update(this, Dt);
			// LAND-PLACES-LINESHACK-20261114: the line shack's model: its seat, its door, the lamp in it, its walk boxes.
			S47LandLineShack::Update(this, Dt);
			// LAND-PLACES-MINE-20261114: the Esperanza mine's model: its seat, its walk boxes and the truck's obstacles.
			S47LandMine::Update(this, Dt);
			S47LandCairn::Update(this, Dt);
		}
		if (Web && Web->IsLoaded()) S47SaroLegacyCleanup::Build(Web.Get());
		FS47Rx3Detail::Update(this, Dt);
		FS47SaroPeriodProps::Update(this, Dt);
		S47PeriodFixtures::Update(this, Dt);
		// Tom's test of d36 at SARO (PT-RAMP, PT-PATHS, PT-STOP, PT-HALL, PT-DALE-LIGHT, PT-SWITCH; PT-RECORDS in its own file).
		S47SaroFixes::Update(this, Dt);
		S47SaroToilet::Update(this, Dt); // SARO-TOILET-20261116: the restroom finished, a place to hide (S47SaroToilet.h)
		S47SaroLocks::Update(this, Dt); // TOM-LOCKS-20261117: the keyholes on the station's outside doors (S47SaroLocks.h)
		S47RecordsDressing::Update(this, Dt);
		S47RecordsRoom::Update(this, Dt); // RECORDS-ROOM-LIFT-20261113: after the dressing it re-houses
		S47PropFix::Update(this, Dt); // PROP-FIX-20261124: the control room's west wall and console, nothing in another (S47PropFix.h)
		S47Lookdev::Update(this, Dt);
		FS47SaroInside::Update(this, Dt); // SARO-INSIDE-20261201: the rooms as a 1986 photograph, last (it reads the tubes as set this frame)
	}
	if (!bFree && SkyVisitors) SkyVisitors->Step(Dt);
	if (GraphicsTest) GraphicsTest->Step(Dt);
	if(FieldRadio) FieldRadio->Step(Dt);
}

void US47Main::InitRadio()
{
	if (Radio || !Audio || !Audio->Ctx) return;
	Radio = MakeShared<FS47Radio>(Audio);
	CarRadio = Radio->Receiver({0.38, 1.0}); DinerRadio = Radio->Receiver({0.3, 1.6});
	TripRadio = MakeShared<FS47TripRadio>(*Radio, TownSeen);
	Score = MakeShared<FS47Score>(this, Audio->Ctx.ToSharedRef(), Audio->Music);
	// SIDEBAND-20261113: between the score's decks and its bus; nothing else in the game passes it (-S47NoSideband: left out)
	if (!FParse::Param(FCommandLine::Get(), TEXT("S47NoSideband")))
	{
		Sideband = MakeShared<FS47Sideband>(this, Audio->Ctx.ToSharedRef());
		Score->Insert(Sideband->Bus->Head, Sideband->Bus->Out);
		if (Flow) Flow->ApplySideband();
	}
	if (World) World->OnRadio = [this] { TurnRadio(); };
	if (World) World->OnRadioPower = [this] { RadioPower(); }; // TRUCK-SWITCHES-20261118: the faceplate's click
	FParse::Value(FCommandLine::Get(), TEXT("S47Radio="), RadioTest);
	if (!S47Radio::DIAL.Contains(RadioTest)) RadioTest.Empty();
	Radio->OnLine = [this](const FString& Id, const FString& Text, const FString& By, TOptional<double> Duration)
	{
		const bool bCar = CarRadio->Live() && !CarRadio->Carrying() && CarRadio->Station == Id && bCarNear;
		const bool bDiner = DinerRadio->Live() && DinerRadio->Power > 0.5 && DinerRadio->Station == Id && World && !World->bDriving && Player && FVector::Distance(S47CountyAudio::Places(this) ? S47CountyAudio::Listener(this) : Player->Pos, CounterAt) < 12;
		if (Mode != EMode::Play || (Story && Story->IsCinematic()) || !(bCar || bDiner)) return;
		if (Radio->Stations[Id]->Strength(Radio->Clock, Radio->Time) < 0.35) return;
		const FString Caption = By.IsEmpty() ? FString::Printf(TEXT("RADIO: \"%s\""), *Text) : FString::Printf(TEXT("RADIO, %s: \"%s\""), *By, *Text);
		if (UI) UI->Toast(Caption, Duration.IsSet() ? FMath::Max(2.4, *Duration + 0.2) : FMath::Min(8., 2.2 + Text.Len() / 22.), [Ctx = Audio->Ctx] { return Ctx->CurrentTime(); });
		if (By == TEXT("a boy") && !TownSeen.Contains(TEXT("ev:boy")))
		{
			TownSeen.Add(TEXT("ev:boy")); TownSeen.Add(FString::Printf(TEXT("mark:boy@%d"), FMath::RoundToInt32(Story ? Story->Clock() : Radio->Clock)));
			if (Story) Story->Note(Story->ClockText(false) + TEXT(". Night Line, 1420. A boy calling about a star with a tail, low in the south, and a light over the mesa. From his father's ranch. He said it was July."));
			RequestAutosave(false);
		}
	};
}
void US47Main::TurnRadio()
{
	if (Evening && Evening->Commute()) { Evening->Use(TEXT("evening:radio")); return; }
	if (Mode != EMode::Play || ModalOpen() || !World || !World->bDriving || (Story && Story->IsCinematic())) return;
	if (!World->TruckHere()) { if (UI) UI->Toast(TEXT("The radio stays on the Roswell station."), 2.5f); return; }
	if (!CarRadio) return;
	const FString St = CarRadio->Next(); FS47Sound O; O.Gain = 0.5; O.Rate = 0.8; Audio->Sfx(TEXT("click"), O);
	if (UI) UI->Toast(St.IsEmpty() ? TEXT("Radio off") : FString::Printf(TEXT("AM %d"), S47Radio::Freq(St)), 1.6f);
}
void US47Main::RadioPower()
{
	// TRUCK-SWITCHES-20261118: the same gates, click and toast as TurnRadio; on and off only, the station kept
	if (Evening && Evening->Commute()) { Evening->Use(TEXT("evening:radio")); return; }
	if (Mode != EMode::Play || ModalOpen() || !World || !World->bDriving || (Story && Story->IsCinematic())) return;
	if (!World->TruckHere()) { if (UI) UI->Toast(TEXT("The radio stays on the Roswell station."), 2.5f); return; }
	if (!CarRadio) return;
	CarRadio->Set(!CarRadio->bOn);
	FS47Sound O; O.Gain = 0.5; O.Rate = 0.8; if (Audio) Audio->Sfx(TEXT("click"), O);
	if (UI) UI->Toast(CarRadio->bOn ? FString::Printf(TEXT("AM %d"), S47Radio::Freq(CarRadio->Station)) : FString(TEXT("Radio off")), 1.6f);
	UE_LOG(LogTemp, Display, TEXT("S47: truck radio switched %s"), CarRadio->bOn ? TEXT("on") : TEXT("off"));
}
bool US47Main::CabRadioOn() const
{
	if (Evening && Evening->Commute()) return Evening->RadioOn();
	return CarRadio.IsValid() && CarRadio->bOn;
}
void US47Main::ResetRadio(double Clock)
{
	if (!Radio) return;
	Radio->bEveningTimeline = Story && Story->bEveningTimeline;
	Radio->bBoyCalled = TownSeen.Contains(TEXT("ev:boy")) || TownSeen.Contains(TEXT("ln:reel")); Radio->Reset(Clock); bRadioHeard = false;
	// TripRadio's trip/last refer to the previous night's stations, not to the new case.
	TripRadio = MakeShared<FS47TripRadio>(*Radio, TownSeen);
}
void US47Main::RadioStep(double Dt)
{
	if (!Radio || !World || !Player) return;
	FS47Truck* Tr = World->TruckHere();
	const auto* Sites = S47CountyAudio::Places(this);
	const FVector Ear = Sites ? S47CountyAudio::Listener(this) : Player->Pos;
	if (Sites && Tr && !Tr->IsValid()) Tr = nullptr;
	if (Sites && Tr)
	{
		// The active dash follows the parked or driven Jeep, including its pitch and roll.
		const FVector Mount = Tr->Jeep2Cab() ? FVector(.435,1.331,-.116) : Tr->JeepCabReady() ? FVector(.20,1.095,-.125)
			: FVector(.14,1.06,-.4) + (Tr->TripoJeep() ? FVector(0,.115,.242) : FVector::ZeroVector);
		RadioAt = Tr->Group.LocalToWorld(Mount);
	}
	else if (Tr) { RadioAt = Tr->Group.WorldPosition(); RadioAt.Y += 1.05; }
	CarRadio->Pos = Tr ? TOptional<FVector>(RadioAt) : TOptional<FVector>();
	CarRadio->Power = (World->bDriving ? World->Trouble.RadioLevel() : 1) * (!World->bDriving && Space == TEXT("room") ? 0.3 : 1);
	CarRadio->Muffle = World->bDriving ? 0 : 1;
	if (Tr) Tr->SetRadio(S47Radio::DialX(S47Radio::Freq(CarRadio->Station)), CarRadio->bOn || CarRadio->Carrying());
	bCarNear = Tr && (World->bDriving || FVector::Distance(Ear, RadioAt) < 7);
	bool bDinerOn = false;
	bool bCounter = false;
	if (Sites)
	{
		if (const AActor* Floor = Sites->Diner.Get())
		{
			// The editable diner floor is the local datum until a counter is installed.
			CounterAt = S47Three::ToThree(Floor->GetActorTransform().TransformPositionNoScale(FVector(0.,0.,105.)));
			bCounter = true;
		}
	}
	else if (Web && (World->Area == TEXT("diner") || World->Area == TEXT("road")))
	{
		const FS47Obj Counter = Web->Obj(TEXT("world.diner.proxies.counter"));
		if (Counter) { CounterAt = Counter.WorldPosition(); bCounter = true; }
	}
	if (bCounter)
	{
		const bool bNear = FVector::Distance(World->bDriving ? S47Three::ToThree(Player->EyeUE()) : Ear, CounterAt) < 60;
		const FString St = Radio->Stations[TEXT("caliche")]->OnAir() ? TEXT("caliche") : Radio->Stations[TEXT("roswell")]->OnAir() ? TEXT("roswell") : FString();
		if (bNear && !St.IsEmpty()) { bDinerOn = true; DinerRadio->Set(true, St); }
	}
	if (!bDinerOn && DinerRadio->bOn) DinerRadio->Set(false);
	DinerRadio->Pos = bDinerOn ? TOptional<FVector>(CounterAt) : TOptional<FVector>();
	// A test receiver uses the same graph, positioned by the camera, without starting a trip.
	if (!RadioTest.IsEmpty()) { CarRadio->Set(true, RadioTest); CarRadio->Pos = S47Three::ToThree(Player->EyeUE()); CarRadio->Power = 1; CarRadio->Muffle = 0; bCarNear = true; }
	// NIGHT-RADIO-20261109: in Freeform 1420 is Earl's Night Line from eight to four, made for the night (S47NightLine).
	if (IsFreeform() != bool(Radio->NightLineIn)) Radio->NightLineIn = IsFreeform() ? TFunction<bool(FS47NightLineIn&)>([this](FS47NightLineIn& In) { return S47NightLine::Fill(this, In); }) : TFunction<bool(FS47NightLineIn&)>();
	const double RadioClock = Sites && Freeform ? Freeform->Clock() : Story ? Story->Clock() : 0;
	Radio->Update(Dt, RadioClock);
	if (TripRadio) TripRadio->Update({World->TripNow(), Story ? Story->ChapterKey : FString(), RadioClock, World->bDriving && CarRadio->Live() && !(Story && Story->IsCinematic()) ? CarRadio->Station : FString()});
	bRadioHeard = (CarRadio->Live() && bCarNear) || (DinerRadio->Live() && !World->bDriving && FVector::Distance(Ear, CounterAt) < 12);
	if (!RadioTest.IsEmpty() && !bRadioTestLogged && CarRadio->Live() && Radio->Stations[RadioTest]->Awake())
	{
		bRadioTestLogged = true;
		UE_LOG(LogTemp, Display, TEXT("S47: radio %s live, AM %d, %s, listeners %d"), *RadioTest, S47Radio::Freq(RadioTest), *Radio->Stations[RadioTest]->Seg().Kind, Radio->Stations[RadioTest]->Listeners);
	}
}

namespace S47PieCleanup
{
void ReleaseSession(AS47Web* Web)
{
 // Do not call Get() during shutdown: that would create a new rooted session.
 US47Main* Main = GMain.Get();
 if (!Main || Main->Web.Get() != Web) return;
 // Release cabinet originals and town bulbs before returning borrowed world components.
 Main->Freeform.Reset();
 if (Main->Life) Main->Life->Sky.Reset();
 // Keep the weak lookup valid for other actors finishing EndPlay in this frame.
 if (Main->IsRooted()) Main->RemoveFromRoot();
}
}
