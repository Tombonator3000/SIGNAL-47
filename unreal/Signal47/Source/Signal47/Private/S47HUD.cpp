#include "S47HUD.h"
#include "S47WorldSnapshot.h"
#include "S47FreeformTerrain.h"
#include "S47AnchorRegistry.h"
#include "SS47LastBroadcast.h"
#include "S47DreadHaunt.h"
#include "S47Dread30.h"
#include "S47DreadEcho.h"
#include "S47FieldOutcome.h"
#include "S47FieldTicker.h"
#include "S47HiveFieldManifest.h"
#include "S47Ordinary.h"
#include "S47EventsWait.h"
#include "S47ReceiverAnswer.h"
#include "S47UfoTropes.h"
#include "S47SoundTakes.h"
#include "S47SpineWeek1.h"
#include "S47SpineBeats.h"
#include "S47Tension.h"
#include "S47ReadableFar.h"
#include "S47TexCap.h"
#include "S47CraftBody.h" // UFO-BODIES-20261203
#include "S47ShopClear.h"
#include "S47CasesWard.h"
#include "S47EconFollow.h"
#include "S47Kit.h"
#include "S47IndoorAudio.h"
#include "S47ArrayMini.h"
#include "S47ArrayWork.h"
#include "S47ArrayAlarmLamp.h"
#include "S47TelexMachine.h"
#include "S47FeederLook.h"
#include "S47AlienVoice.h"
#include "S47CameraKit.h"
#include "S47Body.h"
#include "S47PlayLog.h"
#include "S47LandWindmill.h"
#include "S47LandLineShack.h"
#include "S47LandMine.h"
#include "S47LandCairn.h"
#include "S47GroundEdits.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "S47StreetLamps.h"
#include "S47CarPaint.h"
#if PLATFORM_LINUX
#include "Linux/LinuxPlatformApplicationMisc.h"
#endif
#include "S47MenuPointerTest.h"
#include "S47Pointer.h"
#include "S47CaptureSoundTest.h"
#include "S47TitleEraseSound.h"
#include "S47FreeformInWorldTest.h"
#include "S47FieldRadio.h"
#include "S47DaleVoice.h"
#include "S47HudGauges.h"
#include "S47AimDot.h"
#include "S47FreeformTerminal.h"
#include "S47FreeformRecords.h"
#include "S47MessageQueue.h"
#include "S47Thoughts.h"
#include "S47LocationCards.h"
#include "S47TonightNote.h"
#include "S47SaroSave.h"
#include "S47Stress.h"
#include "S47Fatigue.h"
#include "S47Handling.h"
#include "S47SaroCot.h"
#include "S47SaroRoomThings.h"
#include "S47Hide.h"
#include "S47WeatherLive.h"
#include "S47Sneak.h"
#include "S47Omen.h"
#include "S47OneNear.h"
#include "S47SelfSource.h"
#include "S47GearFlicker.h"
#include "S47Soundscape.h"
#include "S47Animals.h"
#include "S47FreeformTest.h"
#include "S47FreeformJobs.h"
#include "S47FreeformCases.h"
#include "S47EastWing.h"
#include "S47FreeformJourneyTest.h"
#include "S47Freeform.h"
#include "S47FreeformOpsLog.h"
#include "S47NumbersStation.h"
#include "S47LandPlaceFixes.h"
#include "S47FreeformDirector.h"
#include "S47CaseFieldTests.h"
#include "S47HighwayUfo.h"
#include "S47HighwayUfoTest.h"
#include "S47GradeTest.h" // SCEN-GRADE-20261122
#include "S47CattleGuardTest.h"
#include "S47PropFix.h" // PROP-FIX-20261124
#include "S47SaroNoRadio.h" // NO-RADIO-20261125
#include "S47PumpTest.h"
#include "S47ArroyoTest.h"
#include "S47CairnTest.h"
#include "S47SchoolYardTest.h"
#include "S47AlienDoorTest.h"
#include "S47EastWingAiTest.h"
#include "S47ShadowManTest.h"
#include "S47HaulroadTest.h"
#include "S47M1ViewTest.h"
#include "S47WaterTankTest.h"
#include "S47ExposedTest.h"
#include "S47RedHillTest.h" // SCEN-REDHILL-20261122
#include "S47UfoVisualTest.h"
#include "S47ArrayOrbsTest.h"
#include "S47SiegeTest.h"
#include "S47FreeformWorld.h"
#include "S47NormalJourney.h"
#include "S47TripoCreature.h"
#include "S47RoswellAIProbe.h"
#include "S47Observing.h"
#include "S47DevEvents.h"
#include "S47Rhythm.h"
#include "S47Taken.h"
#include "S47NightRhythm.h"
#include "S47DeputyRound.h"
#include "S47LeftGear.h"
#include "S47Balloon.h"
#include "S47Places.h"
#include "S47CloseEncounter.h"
#include "S47EventPlaces.h"
#include "S47Predecessor.h"
#include "S47Mail.h"
#include "S47ArrayFence.h"
#include "S47AuthoredArray.h"
#include "S47RadioTips.h"
#include "S47TownSites.h"
#include "S47CalicheNewHomes.h"
#include "S47TownRemodel.h"
#include "S47Neon.h"
#include "S47TownUse.h"
#include "S47Townsfolk.h"
#include "S47Visitors.h"
#include "S47MotelNight.h"
#include "S47Openings.h"
#include "S47GearEdge.h"
#include "S47CaseTokens.h"
#include "S47PointOut.h"
#include "S47LoopWeek1.h"
#include "S47Happenings.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47WeekCaseChurch.h"
#include "S47WeekCaseField.h"
#include "S47Script.h"
#include "S47WorldCmd.h"
#include "S47EventScript.h"
#include "S47CameraMoment.h"
#include "S47Glance.h"
#include "S47ForcedGlance.h"
#include "S47TruckVisited.h"
#include "S47Shot.h"
#include "S47DirectorCam.h"
#include "S47ShotStills.h"
#include "S47FieldLife.h"
#include "S47TrailCamera.h"
#include "S47Outfit.h"
#include "S47NightLog.h"
#include "S47Tape.h"
#include "S47PinBoard.h"
#include "S47Enlarger.h"
#include "S47WardReport.h"
#include "S47Answer.h"
#include "SS47FieldMap.h"
#include "S47Gamepad.h"
#include "S47Evening.h"
#include "S47Substation.h"
#include "S47Office.h"
#include "S47RoomLights.h"
#include "S47Darkroom.h"
#include "S47ReactiveLightTest.h"
#include "S47FarmWorld.h"
#include "S47FabFactory.h"
#include "S47OpenLand.h"
#include "S47Blockers.h"
#include "S47GasBayDoor.h"
#include "S47Convent.h"
#include "S47Graphics.h"
#include "S47GraphicsTest.h"
#include "S47SkyVisitors.h"
#include "S47Props.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SViewport.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "RHI.h"
#include "RenderingThread.h"
#include "S47ArrayShot.h"
#include "S47Audio.h"
#include "S47NightLife.h"
#include "S47StationInsects.h"
#include "S47Moths.h"
#include "S47StationDressing.h"
#include "S47StationLook.h"
#include "S47StationSurfaces.h"
#include "S47StationExterior.h"
#include "S47StationGrime.h"
#include "S47StationShelves.h"
#include "S47StationWindow.h"
#include "S47CalicheLift.h"
#include "S47CalicheFx.h"
#include "S47OneStation.h"
#include "S47MidnightDressing.h"
#include "S47TownDay.h"
#include "S47PropCatalogue.h"
#include "S47PropsReuse.h"
#include "S47CookCoverage.h"
#include "S47SaroFixes.h"
#include "S47Ops.h"
#include "S47Rx.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47Story.h"
#include "S47BoardRules.h"
#include "S47CaseBoard.h"
#include "S47Inter.h"
#include "S47DinerProps.h"
#include "S47Flow.h"
#include "S47DevFreeform.h"
#include "S47FieldCamera.h"
#include "S47Drive.h"
#include "S47Annex.h"
#include "S47PhotoLab.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightEvents.h"
#include "S47Radio.h"
#include "S47TripRadio.h"
#include "S47Score.h"
#include "S47Sideband.h"
#include "S47Media.h"
#include "S47Phones.h"
#include "S47Station.h"
#include "S47Room6.h"
#include "S47Motel.h"
#include "S47SaroNight.h"
#include "S47Reel047.h"
#include "S47LineLights.h"
#include "S47DishArray.h"
#include "S47ArchiveDishes.h"
#include "S47Away.h"
#include "S47ArchivePhone.h"
#include "S47CB.h"
#include "S47Drawings.h"
#include "S47Drawings2.h"
#include "S47EngineSound.h"
#include "S47PhoneScripts.h"
#include "S47Walkie.h"
#include "SS47Ending.h"
#include "SS47MapOverlay.h"
#include "S47OfficePhone.h"
#include "S47Seen.h"
#include "S47DishesFollow.h"
#include "S47Abduction.h"
#include "S47TownLayer.h"
#include "S47SaroDark.h"
#include "S47Curve.h"
#include "S47DecoderDesk.h"
#include "S47ReadAloud.h"
#include "S47GameStyle.h"
#include "SS47Notebook.h"
#include "S47Glimpses.h"
#include "S47MorningHolds.h"
#include "S47TownEvents.h"
#include "S47Roadside.h"
#include "S47NpcDialogue.h"
#include "S47LostNights.h"
#include "S47Caliche.h"
#include "S47Town.h"
#include "S47Saves.h"
#include "S47Keys.h"
#include "S47DevWaves.h"
#include "S47MidnightShift.h"
#include "S47MidnightCounter.h"
#include "S47MidnightStation.h"
#include "S47MidnightPests.h"
#include "S47Theme.h"
#include "S47Startup.h"
#include "S47Warmup.h"
#include "S47Bumper.h"
#include "Containers/Ticker.h"
#include "Internationalization/Regex.h"
#include "S47UI.h"
#include "S47World.h"
#include "S47Mirrors.h"
#include "S47Bobblehead.h"
#include "S47RoomDecor.h"
#include "S47WorldLife.h"
#include "S47Walker.h"
#include "SS47Crt.h"
#include "S47EyeGlint.h"
#include "S47TripoNew.h"
#include "S47Tripo5.h"
#include "S47MesaDinerV2.h"
#include "S47Tripo1115.h"
#include "S47Fab1116.h"
#include "S47Fab1123.h"
#include "S47Fab1123B.h"
#include "S47Megaplants.h"
#include "SS47ScreenView.h"
#include "S47CabinetZoom.h"
#include "SS47Widgets.h"
#include "S47UiSound.h"
#include "S47FreeformAudioDesk.h"
#include "Slate/WidgetRenderer.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "S47HoofPrints.h"
#include "S47CowTracks.h"
#include "S47ImpactSite.h"
#include "S47GreyErrand.h"
#include "S47SaroToilet.h"
#include "S47SaroInterior.h"
#include "S47SaroDoorDetail.h"
#include "S47Mission.h"
#include "S47MissionAlderete.h"
#include "S47FxPass.h"
#include "S47FxLift.h"
#include "S47SkyFlicker.h"
#include "S47RainCover.h"
#include "S47StrikeField.h"
#include "S47Unlocks.h"
#include "S47TownCars.h"
#include "S47TownHumour.h"
#include "S47WildLife.h"
#include "S47AlienAgenda.h"
#include "S47PlaylogFixes.h"
#include "S47HighwayPower.h"
#include "S47Hive.h"
#include "S47HiveAuthor.h"
#include "S47HiveLures.h"
#include "S47LoudSlots.h"
#include "S47NightTally.h"
#include "S47NightBudget.h"
#include "S47NightPage.h"
#include "S47NightShape.h"
#include "S47HiveMark.h"
#include "S47HiveMarkWorld.h"
#include "S47Crosstalk.h"
#include "S47Rumble.h"
#include "S47UfoClose.h"
#include "S47RockLanding.h"
#include "S47PassCurve.h"
#include "S47SaroBeacon.h"
#include "S47FeltEvents.h"
#include "S47LightAct.h"
#include "S47Gaze.h"
#include "S47PhotoGaze.h" // PHOTO-GAZE-20261203
#include "S47Cryptid.h"
#include "S47FarmAnchors.h"
#include "S47SaroAnchors.h"
#include "S47RoadAnchors.h"
#include "S47AnchorActs.h"
#include "S47GateLight.h"
#include "S47MissedPrints.h" // MISSED-PRINTS-20261205
#include "S47TownAnchors.h"
#include "S47Ladders.h"
#include "S47HighwayLandscape.h"
#include "S47TownFacade.h"
#include "S47TownLots.h"
#include "S47TownMap.h"
#include "S47TownMapDev.h"
#include "S47TownRoad.h"
#include "S47TownStairs.h"
#include "S47TownWalk.h"
#include "S47TownWalls.h"
#include "S47SaroLocks.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47HUD, Log, All);

// SELFTEST-OOM-20261124: one line before each self test in AS47HUD::Start, flushed at once, so that a test that hangs or runs away
// (0.9.208: S47NpcPanel::Split, OOM-killed with nothing in the log for 2 m 40 s) shows in the log where the run was.
static void S47SelfTestStep(const TCHAR* Name)
{
	UE_LOG(LogS47HUD, Display, TEXT("S47: self test step: %s"), Name);
	if (GLog) GLog->Flush();
}

// STORY-OUT-20261123 (slice 3): the self check on a Freeform game. The merge gate's self check (-S47SmokeTest -S47Seconds=8 -S47SelfTest
// -S47Face=room) runs every check in AS47HUD::Start on the checks' own fixtures, before US47Flow::Boot starts any game: -S47Freeform changes
// nothing in them and gives the same "self test OK (N checks)". What differs is the 8 s of play after them: without -S47Freeform the old
// Story prologue (Boot's test start: AS47Story::Start); with it (and -UserDir under /tmp, or
// -S47Relaunched) a Freeform developer game that is never saved (US47Flow::StartGame). At the end of those 8 s FinishSmokeTest names the
// game in "S47: self check session: ...". Asked for Freeform, the line says FAIL when the game was not a Freeform developer game with the
// Story evening and its timeline left alone. Not asked for Freeform it never says FAIL. (STORY-OUT 26: the anomaly pilot and its two
// facts went; nothing begins it any more.)
// GATE-FREEFORM-20261124 (Tom 24 Nov): the gate's self check is asked for Freeform without -S47Freeform (US47Flow::SelfCheckOnFreeform:
// -S47SelfTest -S47SmokeTest and no -S47Title), so it plays a Freeform developer game and a Story prologue there is its FAIL. The check
// count is the same: every check above runs in AS47HUD::Start before Boot, whichever game follows.
namespace S47SelfSession
{
	struct FFacts
	{
		bool bAskedFreeform = false;   // -S47Freeform on the command line
		bool bPlay = false;            // a game in play (not the title)
		bool bFreeform = false;        // US47Main::IsFreeform()
		bool bHostFreeform = false;    // the station host's key is "freeform" (AS47Story::BeginFreeform), not the prologue's
		bool bDevRun = false;          // US47Flow::bDevRun: never saved
		int32 CaseId = -1;
		bool bSessionLive = false;     // the Freeform session there and not dead
		bool bEveningOn = false;       // FS47Evening::Enabled()
		bool bEveningTimeline = false; // AS47Story::bEveningTimeline
		FString Chapter;               // AS47Story::ChapterKey
	};

	// The line; false only when Freeform was asked for and the game was not a clean Freeform developer game.
	bool Judge(const FFacts& F, FString& Line)
	{
		if (!F.bAskedFreeform)
		{
			if (!F.bPlay) Line = TEXT("S47: self check session: the title (no game started)");
			else if (F.bFreeform) Line = FString::Printf(TEXT("S47: self check session: Freeform (case %d)"), F.CaseId);
			else Line = FString::Printf(TEXT("S47: self check session: the Story prologue (chapter %s); -S47Freeform plays a Freeform developer game instead (STORY-OUT)"), *F.Chapter);
			return true;
		}
		TArray<FString> Wrong;
		if (!F.bPlay) Wrong.Add(TEXT("no game in play"));
		if (!F.bFreeform) Wrong.Add(TEXT("the game is Story (a Freeform test start needs -UserDir under /tmp or -S47Relaunched)"));
		if (!F.bHostFreeform) Wrong.Add(FString::Printf(TEXT("the station host is on chapter %s"), *F.Chapter));
		if (!F.bDevRun || F.CaseId != 0) Wrong.Add(FString::Printf(TEXT("not a developer game that is never saved (case %d)"), F.CaseId));
		if (!F.bSessionLive) Wrong.Add(TEXT("no live Freeform session"));
		if (F.bEveningOn) Wrong.Add(TEXT("the Story evening is on"));
		if (F.bEveningTimeline) Wrong.Add(TEXT("the evening timeline is on"));
		if (Wrong.IsEmpty())
		{
			Line = TEXT("S47: self check session: Freeform developer game (case 0, never saved); the Story prologue not started, its evening off");
			return true;
		}
		Line = TEXT("S47: self check session FAIL: -S47Freeform asked for, but ") + FString::Join(Wrong, TEXT("; "));
		return false;
	}

	bool SelfTest(TArray<FString>& Lines)
	{
		bool bOk = true;
		const auto Check = [&Lines, &bOk](const TCHAR* What, bool bGood)
		{
			Lines.Add(FString::Printf(TEXT("%s self session: %s"), bGood ? TEXT("ok ") : TEXT("FAIL"), What));
			bOk &= bGood;
		};
		FString Got;
		FFacts FreeF; FreeF.bAskedFreeform = true; FreeF.bPlay = true; FreeF.bFreeform = true; FreeF.bHostFreeform = true;
		FreeF.bDevRun = true; FreeF.CaseId = 0; FreeF.bSessionLive = true; FreeF.Chapter = TEXT("freeform");
		Check(TEXT("a clean Freeform developer game passes and names itself"), Judge(FreeF, Got) && Got.Contains(TEXT("Freeform developer game")) && !Got.Contains(TEXT("FAIL")));
		FFacts PrologueF; PrologueF.bAskedFreeform = true; PrologueF.bPlay = true; PrologueF.bDevRun = true; PrologueF.CaseId = 0; PrologueF.bSessionLive = true; PrologueF.Chapter = TEXT("prologue");
		Check(TEXT("-S47Freeform that came up as the Story prologue is refused and says why"), !Judge(PrologueF, Got) && Got.Contains(TEXT("FAIL")) && Got.Contains(TEXT("the game is Story")) && Got.Contains(TEXT("chapter prologue")));
		FFacts EveningF = FreeF; EveningF.bEveningOn = true; EveningF.bEveningTimeline = true;
		Check(TEXT("a Freeform game with the Story evening and its timeline on is refused"), !Judge(EveningF, Got) && Got.Contains(TEXT("the Story evening is on")) && Got.Contains(TEXT("the evening timeline is on")));
		FFacts SavedF = FreeF; SavedF.bDevRun = false; SavedF.CaseId = 2;
		Check(TEXT("a Freeform game that could be saved is refused"), !Judge(SavedF, Got) && Got.Contains(TEXT("case 2")));
		FFacts OldF = PrologueF; OldF.bAskedFreeform = false; OldF.bEveningOn = true;
		Check(TEXT("a run not asked for Freeform (no -S47Freeform, not the gate's self check) names the prologue and is never refused"), Judge(OldF, Got) && !Got.Contains(TEXT("FAIL")) && Got.Contains(TEXT("Story prologue (chapter prologue)")));
		FFacts TitleF;
		Check(TEXT("the title without -S47Freeform is named and never refused"), Judge(TitleF, Got) && !Got.Contains(TEXT("FAIL")) && Got.Contains(TEXT("the title")));
		// GATE-FREEFORM-20261124: which runs are asked for Freeform
		Check(TEXT("the gate's self check (-S47SmokeTest -S47Seconds=8 -S47SelfTest -S47Face=room) is asked for Freeform"), US47Flow::SelfCheckOnFreeform(TEXT("-S47SmokeTest -S47Seconds=8 -S47SelfTest -S47Face=room -UserDir=/tmp/s47-mergegate-self")));
		Check(TEXT("-S47Freeform asks for Freeform, with or without the self check"), US47Flow::SelfCheckOnFreeform(TEXT("-S47Freeform -S47FreeformEvidenceTest")) && US47Flow::SelfCheckOnFreeform(TEXT("-S47SelfTest -S47Freeform")));
		Check(TEXT("the delivery's candidate run (-S47Title -S47SelfTest -S47SmokeTest) stays on the title"), !US47Flow::SelfCheckOnFreeform(TEXT("-S47Title -S47SelfTest -S47SmokeTest -S47Seconds=10")));
		Check(TEXT("a smoke run without the self check, and the self check without a smoke run, are not asked"), !US47Flow::SelfCheckOnFreeform(TEXT("-S47SmokeTest -S47Seconds=8")) && !US47Flow::SelfCheckOnFreeform(TEXT("-S47SelfTest")) && !US47Flow::SelfCheckOnFreeform(TEXT("-S47FreeformTest")) && !US47Flow::SelfCheckOnFreeform(nullptr));
		return bOk;
	}
}

AS47HUD::AS47HUD()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
}

void AS47HUD::BeginPlay()
{
	Super::BeginPlay();
	FTimerHandle T;
	GetWorldTimerManager().SetTimer(T, this, &AS47HUD::Start, 0.1f, false);
}

void AS47HUD::Start()
{
	UGameViewportClient* Viewport = GEngine ? GEngine->GameViewport : nullptr;
	APlayerController* PC = GetOwningPlayerController();
	if (!Viewport || !PC) return;
	S47Startup::Mark(TEXT("HUD:start")); // LAG-STARTUP-20261126 (log only)
	// BUMPER-COVER-20261123 (Tom 23 Nov: the start tape "stops for 10 seconds"): all of this function, through the title and
	// S47Startup::Prepare, is one game-thread frame of some 12 s; MoviePlayer's loading thread paints the tape meanwhile and
	// stops when this scope ends (only while the tape is on the screen: never in a test or tool run; s47.startup.BumperCover 0
	// or -S47NoBumperCover: as before). Nothing below runs differently or in another order.
	S47Bumper::FCover BumperCover(TEXT("AS47HUD::Start"));
	S47Gamepad::Init(PC);
	for (TActorIterator<AS47Web> It(GetWorld()); It; ++It) Saro = *It;
	// A failed map can leave a live actor until the editor finishes ending PIE.
	// Never bind the interface or start a save on that partial world.
	if (Saro.IsValid() && Saro->HasActorBegunPlay() && !Saro->IsLoaded())
	{
	 UE_LOG(LogS47HUD, Error, TEXT("S47: world failed to load before HUD binding"));
	 return;
	}
	for (TActorIterator<AS47Story> It(GetWorld()); It; ++It) Story = *It;
	Walker = Cast<AS47Walker>(PC->GetPawn());
	Audio = NewObject<US47Audio>(this);
	Audio->Init(GetWorld());
	S47Startup::Mark(TEXT("HUD:Audio->Init")); // LAG-STARTUP-20261126 (log only)
	UE_LOG(LogS47HUD, Display, TEXT("S47: station %s, story %s, walker %s, RHI %s"), Saro.IsValid() ? TEXT("found") : TEXT("MISSING"), Story.IsValid() ? TEXT("found") : TEXT("MISSING"), Walker.IsValid() ? TEXT("found") : TEXT("MISSING"), GDynamicRHI ? GDynamicRHI->GetName() : TEXT("none"));

	if (FParse::Param(FCommandLine::Get(), TEXT("S47SelfTest")))
	{
		TArray<FString> Lines;
		// CASES-WARD-20261124: the checks written for the old case board, telex and Monday note run with its four switches at 0 (their own
		// checks set them to 1); put back as they were at the end of this block
		const S47CasesWard::FSwitches CasesWardOld(0);
		// STANDING-20261124: likewise s47.econ.EvidenceStanding at 0 for the checks written before it (its own hold it at 1)
		const FS47FreeformSession::FSwitchScope StandingOld(TEXT("s47.econ.EvidenceStanding"),0);
		// ALIEN-AGENDA-20261124: the checks before it hold the behaviour they were written for (s47.alien.Agenda 0, as before); the agenda's own
		// checks (S47AlienAgenda::SelfTest, below) hold it on where they ask
		const S47AlienAgenda::FTestHold AgendaAsBefore(0);
		// CRYPTID-ARC (3 Dec, s47.cryptid.Arc on by default): the checks written for S47EarlyJN's weeks hold the Arc at 0 as before; the
		// cryptid checks that ask for the Arc hold it at 1 themselves (S47Cryptid::FTestHold)
		const S47Cryptid::FTestHold ArcAsBefore(-1,0,-1);
		S47SelfTestStep(TEXT("S47Docs::SelfTest"));
		bool bOk = S47Docs::SelfTest(Lines);
		const bool bBroadcastOk = S47LastBroadcast::SelfTest();
		Lines.Add(bBroadcastOk ? TEXT("ok   Dead Air County broadcast, faders, outcomes and replay") : TEXT("FAIL Dead Air County broadcast, faders, outcomes and replay"));
		bOk &= bBroadcastOk;
		S47SelfTestStep(TEXT("FS47MidnightCounter::SelfTest"));
		FS47MidnightCounter::SelfTest([&](bool bPass, const FString& What)
		{
			Lines.Add((bPass ? FString(TEXT("ok   ")) : FString(TEXT("FAIL "))) + What);
			bOk &= bPass;
		});
		// Caliche loop batch 1 (7 Dec): G-10/G-11 echo nights and night-13 mirror, G-09 pest pay scale (pure)
		S47SelfTestStep(TEXT("FS47MidnightStation::EchoSelfTest"));
		FS47MidnightStation::EchoSelfTest([&](bool bPass, const FString& What)
		{
			Lines.Add((bPass ? FString(TEXT("ok   ")) : FString(TEXT("FAIL "))) + What);
			bOk &= bPass;
		});
		// Caliche loop batch 2 (7 Dec): G-03/G-07 hunt chain gate and returning copies (pure)
		S47SelfTestStep(TEXT("FS47MidnightStation::HuntChainSelfTest"));
		FS47MidnightStation::HuntChainSelfTest([&](bool bPass, const FString& What)
		{
			Lines.Add((bPass ? FString(TEXT("ok   ")) : FString(TEXT("FAIL "))) + What);
			bOk &= bPass;
		});
		// Caliche loop batch 3 (7 Dec): G-05 watcher steps and G-06 carried injury (pure); G-02 is in FS47MidnightCounter::SelfTest
		S47SelfTestStep(TEXT("FS47MidnightStation::TimecardChainSelfTest"));
		FS47MidnightStation::TimecardChainSelfTest([&](bool bPass, const FString& What)
		{
			Lines.Add((bPass ? FString(TEXT("ok   ")) : FString(TEXT("FAIL "))) + What);
			bOk &= bPass;
		});
		{
			const bool bPestPay = FS47MidnightPests::PayScaleSelfTest();
			Lines.Add(bPestPay ? TEXT("ok   Caliche pest pay: 25 cents and $1.25 in the till's scale, $5 and $25 with the switch off") : TEXT("FAIL Caliche pest pay: 25 cents and $1.25 in the till's scale, $5 and $25 with the switch off"));
			bOk &= bPestPay;
		}
		S47SelfTestStep(TEXT("S47AlienAgenda::SelfTest"));
		bOk &= S47AlienAgenda::SelfTest(Lines); // ALIEN-AGENDA-20261124: the phases, the table, the crew and the cryptids, the trail (pure)
		S47SelfTestStep(TEXT("S47Body::SelfTest"));
		bOk &= S47Body::SelfTest(Lines); // N-62 HANDS-REMEMBER-20261205: the hands' floor after a taking or a near figure, coffee, sleep, the switch, the STEADY needle slower but reached, the finder (pure)
		S47SelfTestStep(TEXT("S47Hive::SelfTest"));
		bOk &= S47Hive::SelfTest(Lines); // HIVE-20261125: the catalog, thirty-night months for ten seeds and four ways of playing, the switch, the save, the journal, the learning (pure, bounded)
		S47SelfTestStep(TEXT("S47Crosstalk::SelfTest"));
		bOk &= S47Crosstalk::SelfTest(Lines); // CROSSTALK-20261125: the week's shaping, the carrier and its key, caught/followed/ignored to the hive, the act's place, the evidence cap, the switches (pure, bounded)
		S47SelfTestStep(TEXT("S47HiveAuthor::SelfTest"));
		bOk &= S47HiveAuthor::SelfTest(Lines); // HIVE-AUTHOR-20261203 (see below)
		S47SelfTestStep(TEXT("S47HiveAuthor::DebtSelfTest"));
		bOk &= S47HiveAuthor::DebtSelfTest(Lines); // RETREAT-DEBT-20261203: debt added on retreat (lure let go, field left, stayed home), decays, capped, spent the next night, nothing with the switch 0, an older save loads (pure)
		S47SelfTestStep(TEXT("S47HiveLures::SelfTest"));
		bOk &= S47HiveLures::SelfTest(Lines); // LURES-20261203: lure share by week (none in week 1, more in 2, clearly more in 3-4), plans no fuller, switch 0 exact, the seed's month, faces never before night 8 or 22:00 (pure)
		S47SelfTestStep(TEXT("S47LoudSlots::SelfTest"));
		bOk &= S47LoudSlots::SelfTest(Lines); // LOUD-SLOTS-20261203: one loud budget a night (the table, the plan's holds, 240 seeds' months: no night over, musts and craft quota kept, week one not empty, the switch)
		S47SelfTestStep(TEXT("S47NightTally::SelfTest"));
		bOk &= S47NightTally::SelfTest(Lines); // NIGHT-TALLY-20261203: the spine counted (exempt, never refused), no stacking while a loud act is in progress, seeded draws the same for the same seed, night and salt (pure, bounded; the live path restored)
		S47SelfTestStep(TEXT("S47NightBudget::SelfTest"));
		bOk &= S47NightBudget::SelfTest(Lines); // NIGHT-BUDGET-20261203: the curve per night 1-30, the cost table and earliest nights (near: night 5 and 22:00), a night's points spent and saved, the plan's holds in points, the seeded order, switch 0 = the old choices for fixed seeds (pure, bounded)
		S47SelfTestStep(TEXT("S47NightShape::SelfTest"));
		bOk &= S47NightShape::SelfTest(Lines); // NIGHT-SHAPE-20261203: the night's phases for scripted nights (clock and arrival), loud refused in Signs and Afterglow and let in the Peak, exempt always, the chase home, save and load, switch 0 = the old grants at a fixed seed (pure, bounded)
		S47SelfTestStep(TEXT("S47NightPage::SelfTest"));
		bOk &= S47NightPage::SelfTest(Lines); // NIGHT-PAGE-20261203: F10 "Tonight (N)": clock order, claimed/exempt/refused, started/ended, gaze and photo joined, the header (pure)
		S47SelfTestStep(TEXT("S47HiveMark::SelfTest"));
		bOk &= S47HiveMark::SelfTest(Lines); // HIVE-MARK-20261203 (the one mark: shape, beats, stages, whose, the budget a night, never 47; pure)
		S47SelfTestStep(TEXT("S47FreeformOpsLog::SelfTest"));
		bOk &= S47FreeformOpsLog::SelfTest(Lines); // OPS-FREEFORM-20261203 (the console log on Freeform's OPS PC: order, stamps, the page's rows, the save; pure)
		S47SelfTestStep(TEXT("FS47NumbersStation::SelfTest"));
		bOk &= FS47NumbersStation::SelfTest(Lines); // NUMBERS-STATION-20261203 (the roll rare and seeded, never on the card, the neighbour or a CROSSTALK carrier, night 1 waits for a tuned card, the graph plays and lets go, s47.rx.Numbers 0 exact)
		S47SelfTestStep(TEXT("S47HiveMarkWorld::SelfTest"));
		bOk &= S47HiveMarkWorld::SelfTest(Lines); // HIVE-MARK2-20261203 (the map's three places and the fourth; pure)
		// HIVE-AUTHOR-20261203: the plan decides the ledger's beats, the draws, the lure by week, the mask, the bait learned, the job card, the answer (pure)
		S47SelfTestStep(TEXT("FS47FreeformSession::AgendaOriginalsSelfTest"));
		bOk &= FS47FreeformSession::AgendaOriginalsSelfTest(Lines); // AGENDA-W3W4-20261125: the originals kept here in weeks three and four (bounded)
		S47SelfTestStep(TEXT("FS47OpsTerminal::SelfTest"));
		bOk &= FS47OpsTerminal::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47RxSelfTest(Lines);"));
		bOk &= S47RxSelfTest(Lines);
		S47SelfTestStep(TEXT("FS47RuleBook::SelfTest"));
		bOk &= FS47RuleBook::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47Drawings2::SelfTest & S47PhoneScripts::SelfTest"));
		bOk &= S47Drawings2::SelfTest(Lines) & S47PhoneScripts::SelfTest(Lines); // (G2-20261119: what chapter two's self-test held of the shared parts)
		S47SelfTestStep(TEXT("US47Audio::SelfTest"));
		bOk &= US47Audio::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47Saves::SelfTest & US47Flow::SelfTest"));
		bOk &= S47Saves::SelfTest(Lines) & US47Flow::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47SelfSession::SelfTest"));
		bOk &= S47SelfSession::SelfTest(Lines); // (STORY-OUT-20261123: the line naming the game the self check played after these checks)
		S47SelfTestStep(TEXT("S47Drive::SelfTest"));
		bOk &= S47Drive::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47Mirrors::SelfTest"));
		bOk &= FS47Mirrors::SelfTest(Lines); // (the Jeep's live mirrors: switch, captures in the cab only, their render targets)
		S47SelfTestStep(TEXT("FS47BobbleSpring::SelfTest"));
		bOk &= FS47BobbleSpring::SelfTest(Lines); // (D45-20261110, D45-29: the dashboard bobblehead's head on its spring, and its place on the Jeep's dash)
		S47SelfTestStep(TEXT("FS47RoomDecor::SelfTest"));
		bOk &= FS47RoomDecor::SelfTest(Lines); // (ROOM-DECOR-20261106-03: the posters, the kept things, the words, the save)
		S47SelfTestStep(TEXT("US47FieldCamera::SelfTest & S47Drawings::SelfTest"));
		bOk &= US47FieldCamera::SelfTest(Lines) & S47Drawings::SelfTest(Lines); // (G2-20261119: from chapter one's self-test)
		S47SelfTestStep(TEXT("US47CaseBoard::SelfTest"));
		bOk &= US47CaseBoard::SelfTest(Lines);
		S47SelfTestStep(TEXT("US47Night::SelfTest"));
		bOk &= US47Night::SelfTest(Lines); // (the seen log, the lines, the curve, the night's events, the calls, the glimpses, the flashlight, the film's face, the album)
		S47SelfTestStep(TEXT("FS47Radio::SelfTest & FS47TripRadio::SelfTest & FS47Score::SelfTest & FS47MediaSource::SelfTest & FS47RadioVoice::SelfTest"));
		bOk &= FS47Radio::SelfTest(Lines) & FS47TripRadio::SelfTest(Lines) & FS47Score::SelfTest(Lines) & FS47MediaSource::SelfTest(Lines) & FS47RadioVoice::SelfTest(Lines);
		S47SelfTestStep(TEXT("US47TownLayer::SelfTest"));
		bOk &= US47TownLayer::SelfTest(Lines);
		S47SelfTestStep(TEXT("US47Phones::SelfTest"));
		bOk &= US47Phones::SelfTest(Lines); // (the archive's phone and its dishes, the roof, the office's telephone, the field book, the looks, the thread)
		S47SelfTestStep(TEXT("US47SaroNight::SelfTest"));
		bOk &= US47SaroNight::SelfTest(Lines); // (SARO dark, the array put back, the dishes that follow, the lights on B, the reels, the recording)
		S47SelfTestStep(TEXT("US47Away::SelfTest"));
		bOk &= US47Away::SelfTest(Lines); // (the time away, the trucks, the lost nights, the third one, the star hole, FLASH's frames)
		S47SelfTestStep(TEXT("FS47CB::SelfTest & S47Walkie::SelfTest"));
		bOk &= FS47CB::SelfTest(Lines) & S47Walkie::SelfTest(Lines); // (G2-20261119: from chapter four's self-test)
		S47SelfTestStep(TEXT("S47Dread30::SelfTest & S47DreadEcho::SelfTest"));
		bOk &= S47Dread30::SelfTest(Lines) & S47DreadEcho::SelfTest(Lines); // DREAD-20261202 (FELT-0212 D): the ledger's thirty nights, the wrong call, the walkie's echo (pure)
		S47SelfTestStep(TEXT("S47DreadHaunt::SelfTest"));
		bOk &= S47DreadHaunt::SelfTest(Lines); // DREAD-SETS-20261202: the set pieces quiet, the month's printer, it waits there, the sheet lies once (pure)
		S47SelfTestStep(TEXT("S47MapOverlay::SelfTest"));
		bOk &= S47MapOverlay::SelfTest(Lines); // (G2-20261119: from chapter five's self-test)
		S47SelfTestStep(TEXT("US47WorldLife::SelfTest"));
		bOk &= US47WorldLife::SelfTest(Lines); // (the glows' blink, the wind, the sky's clock, the flora's cells as the web version draws them)
		S47SelfTestStep(TEXT("SS47Ending::SelfTest & FS47EngineSound::SelfTest"));
		bOk &= SS47Ending::SelfTest(Lines) & FS47EngineSound::SelfTest(Lines); // (G2-20261119: from chapter six's self-test; the ending's cards are Freeform's too)
		S47SelfTestStep(TEXT("FS47DecoderDesk::SelfTest & FS47ReadAloud::SelfTest"));
		bOk &= FS47DecoderDesk::SelfTest(Lines) & FS47ReadAloud::SelfTest(Lines); // (the signal processor's desk and panel; read-aloud's text matching)
		S47SelfTestStep(TEXT("FS47GraphicsSettings::SelfTest"));
		bOk &= FS47GraphicsSettings::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47Keys::SelfTest & S47Theme::SelfTest & S47Gamepad::SelfTest"));
		bOk &= S47Keys::SelfTest(Lines) & S47Theme::SelfTest(Lines) & S47Gamepad::SelfTest(Lines); // (the keys' binding map; the menus' words: the chapter line, the tape's date)
		S47SelfTestStep(TEXT("S47Game::SelfTest & SS47Notebook::SelfTest"));
		bOk &= S47Game::SelfTest(Lines) & SS47Notebook::SelfTest(Lines); // (the HUD's day line, the captions' speakers; the notebook's keys)
		S47SelfTestStep(TEXT("FS47ArrayShot::SelfTest & FS47NightLife::SelfTest"));
		bOk &= FS47ArrayShot::SelfTest(Lines) & FS47NightLife::SelfTest(Lines); // (Unreal only: the camera at the window while the array turns, the quicker turn; the moths' lamps)
		S47SelfTestStep(TEXT("FS47StationInsects::SelfTest & S47Moths::SelfTest"));
		bOk &= FS47StationInsects::SelfTest(Lines) & S47Moths::SelfTest(Lines); // (MOTHS-SAME-20261115: the lamps' swarms by the canopy's rule) (GAS-STATION-LIFT-01: the canopy swarm's population by light, hour, weather and hush)
		S47SelfTestStep(TEXT("FS47StationDressing::SelfTest"));
		bOk &= FS47StationDressing::SelfTest(Lines); // (GAS-STATION-LIFT-01: the shop's Cosmos props: the file, their places; with or without the assets)
		S47SelfTestStep(TEXT("FS47StationLook::SelfTest"));
		bOk &= FS47StationLook::SelfTest(Lines); // (GAS-STATION-PHOTO: the shop's and forecourt's grade from gas_look.json, the box inside the shop)
		S47SelfTestStep(TEXT("FS47StationSurfaces::SelfTest"));
		bOk &= FS47StationSurfaces::SelfTest(Lines); // (GAS-PHOTO-20261207 L-03/L-06: the shop's floor, wood, laminate and ceiling)
		S47SelfTestStep(TEXT("S47StationExterior::SelfTest"));
		bOk &= S47StationExterior::SelfTest(Lines); // (GAS-PHOTO-20261207 L-04/L-07: the canopy and the roadside neon)
		S47SelfTestStep(TEXT("S47StationGrime::SelfTest"));
		bOk &= S47StationGrime::SelfTest(Lines); // (GAS-PHOTO-20261207 L-10: wear and grime with a cause, clear of the Night Shift's pick-up places; the maps)
		S47SelfTestStep(TEXT("S47StationShelves::SelfTest"));
		bOk &= S47StationShelves::SelfTest(Lines); // (GAS-PHOTO-20261207 L-11: crooked tags, loose packages, overstock; clear of the stock display)
		S47SelfTestStep(TEXT("S47StationWindow::SelfTest"));
		bOk &= S47StationWindow::SelfTest(Lines); // (GAS-PHOTO-20261207 L-12: the night window reflects the room, never opaque)
		S47SelfTestStep(TEXT("S47CalicheLift::SelfTest"));
		bOk &= S47CalicheLift::SelfTest(Lines); // (MODEL-LIFT-20261207: the six model switches, their configs, the cooler's and lid's axes, the stock display's decks)
		S47SelfTestStep(TEXT("S47OneStation::SelfTest"));
		bOk &= S47OneStation::SelfTest(Lines); // (ONE-STATION-20261208: one station in every mode: the gates, the REGULAR pump's choice, the rear yard, the SARO rack)
		S47SelfTestStep(TEXT("S47MidnightDressing::SelfTest"));
		bOk &= S47MidnightDressing::SelfTest(Lines); // (BACKROOMS-3A: the two switches, placing by bounds, the light budget, the tiling, the dressing off the routes)
		S47SelfTestStep(TEXT("S47RecordsRoom::SelfTest"));
		bOk &= S47RecordsRoom::SelfTest(Lines); // (RECORDS-ROOM-LIFT-20261113: the room's measures and what it stands on; with or without the assets)
		S47SelfTestStep(TEXT("S47PropFix::SelfTest"));
		bOk &= S47PropFix::SelfTest(Lines); // (PROP-FIX-20261124: the west wall's boxes: 0.9.203's clashes found, the fixed placement clean)
		S47SelfTestStep(TEXT("S47SaroNoRadio::SelfTest"));
		bOk &= S47SaroNoRadio::SelfTest(Lines); // (NO-RADIO-20261125: no radio at SARO: its notice's words, no prompt or sound for it, the album, the door loop's step 2)
		S47SelfTestStep(TEXT("S47LandCairn::SelfTest"));
		bOk &= S47LandCairn::SelfTest(Lines); // (LAND-PLACES-CAIRN-20261114: its turn toward the array, walk box and truck circle, the clear zone, the can's recess, the hooks; with or without the assets)
		S47SelfTestStep(TEXT("S47LandMine::SelfTest"));
		bOk &= S47LandMine::SelfTest(Lines); // (LAND-PLACES-MINE-20261114: its frame, walk and truck boxes, the hooks, the apron; with or without the assets)
		S47SelfTestStep(TEXT("S47LandWindmill::SelfTest"));
		bOk &= S47LandWindmill::SelfTest(Lines); // (LAND-PLACES-WINDMILL-20261114: the model's walk boxes, its hooks, what moves, its seat; with or without the assets)
		S47SelfTestStep(TEXT("S47LandLineShack::SelfTest"));
		bOk &= S47LandLineShack::SelfTest(Lines); // (LAND-PLACES-LINESHACK-20261114: two ways out, the walk boxes, the seat, the hooks, the lamp's window; with or without the assets)
		S47SelfTestStep(TEXT("S47PropCatalogue::SelfTest"));
		bOk &= S47PropCatalogue::SelfTest(Lines); // (PROPS-REUSE-20261113: the shared real models: ids, paths, sizes, fronts; with or without the assets)
		S47SelfTestStep(TEXT("S47PropsReuse::SelfTest"));
		bOk &= S47PropsReuse::SelfTest(Lines); // (PROPS-REUSE-20261113: the set dressing's table: each piece on its surface, beside the doorways, the lanterns' hours; with or without the assets)
		S47SelfTestStep(TEXT("S47StreetLamps::SelfTest"));
		bOk &= S47StreetLamps::SelfTest(Lines); // (STREETLAMP-GLOW: every LOD's lens, no WorldGrid slot, the spot in the head, the glow on and off)
		// D37-SARO-EMPTY-20261109: the fleet cars keep their paint; no parked staff cars at SARO, no S-03 text on any car.
		S47SelfTestStep(TEXT("S47CarPaint::SelfTest"));
		bOk &= S47CarPaint::SelfTest(Lines);
		if (Saro.IsValid() && !Saro->AuditStaffFleet(Lines) && !Lines.Last().StartsWith(TEXT("SKIP"))) bOk = false;
		if (Saro.IsValid()) bOk &= Saro->AuditDoorReach(Lines); // PLAY2-DOORLEAF-20261124: every SARO door usable from 1.5 m in front of its leaf, both sides
		// D45-20261110 (D45-14): the array fence's panel layout (counts, stretch within 10 %), and the fence as built when the kit is imported.
		S47SelfTestStep(TEXT("S47ArrayFence::SelfTest"));
		bOk &= S47ArrayFence::SelfTest(Lines);
		if (Saro.IsValid() && S47ArrayFence::Audit(Saro.Get(), Lines) > 0) bOk = false;
		// TOM-ANSWERS-20261123 (s47.look.AnyDish 1, 15 m): the AnyMachine dish's size, its foot in the walk box, the rim over a head; in
		// this world each antenna clear of the others, the feet in their boxes and on the land
		S47SelfTestStep(TEXT("S47AuthoredArray::SelfTest"));
		bOk &= S47AuthoredArray::SelfTest(Lines, Saro.Get());
		// STORY-OUT-20261123: the Story evening's own fixtures (its pack's scenarios, the personal car's bays, door and transport save, the
		// takeaway); they need no prologue (none of these checks does: they all run before Boot) and go with FS47Evening. Its one check of
		// shared code (a parked truck stands level) is also in S47Drive::SelfTest. Observing's are the four sources' table Freeform uses.
		S47SelfTestStep(TEXT("FS47Evening::SelfTest"));
		bOk &= FS47Evening::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47Observing::SelfTest"));
		bOk &= FS47Observing::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47FreeformSession::SelfTest"));
		bOk &= FS47FreeformSession::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47FreeformJobs::SelfTest"));
		bOk &= FS47FreeformJobs::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47FreeformCases::SelfTest"));
		bOk &= FS47FreeformCases::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47CasesWard::SelfTest"));
		bOk &= S47CasesWard::SelfTest(Lines); // CASES-WARD-20261124: the simple cases, the board from week two, Ward's ledger, ROUTING 7 at week three
		S47SelfTestStep(TEXT("FS47FreeformSession::StandingSelfTest"));
		bOk &= FS47FreeformSession::StandingSelfTest(Lines); // STANDING-20261124: evidence as standing with Dr. Ward, half the pay, the week's cap
		S47SelfTestStep(TEXT("S47Binder::SelfTest & FS47FreeformSession::BinderSelfTest"));
		bOk &= S47Binder::SelfTest(Lines) & FS47FreeformSession::BinderSelfTest(Lines); // (RECORDS-BINDER: the records-room binder's dividers, order, filing and stamps)
		S47SelfTestStep(TEXT("S47Records::SelfTest"));
		bOk &= S47Records::SelfTest(Lines); // (OPS-RECORDS-20261115: the records list's TIME, title, PLACE and kind of record)
		S47SelfTestStep(TEXT("FS47FieldSources::SelfTest & FS47FreeformSession::FieldSourcesSelfTest"));
		bOk &= FS47FieldSources::SelfTest(Lines) & FS47FreeformSession::FieldSourcesSelfTest(Lines); // (FIELD-SOURCES-20261114 trinn 1: the register, its save, an older save, one source for the take and the bearing)
		S47SelfTestStep(TEXT("FS47FieldSources::CauseSelfTest & FS47FreeformSession::PulseCauseSelfTest"));
		bOk &= FS47FieldSources::CauseSelfTest(Lines) & FS47FreeformSession::PulseCauseSelfTest(Lines); // (FIELD-SOURCES-20261114 trinn 2: the three causes, the flag, one bearing per source, the late card held)
		S47SelfTestStep(TEXT("S47FieldOutcome::SelfTest & S47Ordinary::SelfTest"));
		bOk &= S47FieldOutcome::SelfTest(Lines) & S47Ordinary::SelfTest(Lines); // (FELT-0212 slices D and C: results change the world, ordinary leads pay)
		S47SelfTestStep(TEXT("S47Dossier::SelfTest & FS47FreeformSession::DossierSelfTest"));
		bOk &= S47Dossier::SelfTest(Lines) & FS47FreeformSession::DossierSelfTest(Lines); // (EVIDENCE-DOSSIER: the files of the unknown, their stages, the save and an older save)
		S47SelfTestStep(TEXT("FS47EastWing::SelfTest"));
		bOk &= FS47EastWing::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47FreeformDirector::SelfTest"));
		bOk &= FS47FreeformDirector::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47Mission::SelfTest & FS47Missions::SelfTest"));
		bOk &= S47Mission::SelfTest(Lines) & FS47Missions::SelfTest(Lines); // MISSION-ALDERETE-20261115: the planned scenes' frame and its first mission
		S47SelfTestStep(TEXT("S47Unlocks::SelfTest"));
		bOk &= S47Unlocks::SelfTest(Lines); // INVASION-UNLOCK-20261116
		S47SelfTestStep(TEXT("FS47CaseFieldTests::SelfTest"));
		bOk &= FS47CaseFieldTests::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47HighwayUfo::SelfTest"));
		bOk &= FS47HighwayUfo::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47FreeformWorld::SelfTest"));
		bOk &= FS47FreeformWorld::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47Workshop::SelfTest"));
		bOk &= FS47Workshop::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47ArrayWear::SelfTest"));
		bOk &= FS47ArrayWear::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47ArrayWork::SelfTest"));
		bOk &= S47ArrayWork::SelfTest(Lines); // ARRAY-WORK-20261120: sectors, faults, steps, the alarm, the sounds
		S47SelfTestStep(TEXT("S47AlarmLamp::SelfTest"));
		bOk &= S47AlarmLamp::SelfTest(Lines); // ALARM-LAMP-20261124: the pilot lamp on the ARRAY monitor's side, placed from the monitor
		S47SelfTestStep(TEXT("S47TelexMachine::SelfTest"));
		bOk &= S47TelexMachine::SelfTest(Lines); // TELEX-V2-20261124: a sheet only when something waits, the teleprinter inside the old machine's box
		S47SelfTestStep(TEXT("S47FeederLook::SelfTest"));
		bOk &= S47FeederLook::SelfTest(Lines); // FEEDER-V2-20261124: the feeder's state to the isolation switch's door, handle, needles and lamps
		S47SelfTestStep(TEXT("S47ArrayMini::SelfTest"));
		bOk &= S47ArrayMini::SelfTest(Lines); // ARRAY-MINI-20261120: the repair jobs done by hand
		S47SelfTestStep(TEXT("FS47SkyVisitors::SelfTest"));
		bOk &= FS47SkyVisitors::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47FieldRadio::SelfTest"));
		bOk &= FS47FieldRadio::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47MessageQueue::SelfTest"));
		bOk &= FS47MessageQueue::SelfTest(Lines); // MSG-ONE-20261109, TRUCK-HINT-20261109
		S47SelfTestStep(TEXT("S47Thoughts::SelfTest"));
		bOk &= S47Thoughts::SelfTest(Lines); // D46-5-20261110
		S47SelfTestStep(TEXT("S47PlayLog::SelfTest"));
		bOk &= S47PlayLog::SelfTest(Lines); // PLAYLOG-20261115: the play log's line, its repeats, its file and Story
		S47SelfTestStep(TEXT("S47LocationCards::SelfTest"));
		bOk &= S47LocationCards::SelfTest(Lines); // UI-20261112 (Tom): the location cards
		S47SelfTestStep(TEXT("FS47DaleVoice::SelfTest"));
		bOk &= FS47DaleVoice::SelfTest(Lines); // (DALE-WIRE-20261109: Dale's own takes on the walkie and the service line)
		S47SelfTestStep(TEXT("FS47Stress::SelfTest & S47HudGauges::SelfTest & S47Sneak::SelfTest"));
		bOk &= FS47Stress::SelfTest(Lines) & S47HudGauges::SelfTest(Lines) & S47Sneak::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47Rumble::SelfTest"));
		bOk &= S47Rumble::SelfTest(Lines); // FELT-0212: the rumble's shapes, the danger cue, the visit's and attention's steps, CROSSTALK's arrival, the hidden tells
		S47SelfTestStep(TEXT("S47UfoClose::SelfTest"));
		bOk &= S47UfoClose::SelfTest(Lines); // UFO-CLOSE-20261203: the craft up close, its gates by night, hour and week
		S47SelfTestStep(TEXT("S47RockLanding::SelfTest"));
		bOk &= S47RockLanding::SelfTest(Lines); // ROCK-LANDING-20261205 (N-45): night 9 at the rock, its gate, its layout, its shadows, gone under 50 m
		S47SelfTestStep(TEXT("S47PassCurve::SelfTest"));
		bOk &= S47PassCurve::SelfTest(Lines); // PASS-CURVE-20261203: the lamps and the crickets on one curve as a craft passes
		S47SelfTestStep(TEXT("S47SaroBeacon::SelfTest"));
		bOk &= S47SaroBeacon::SelfTest(Lines); // SARO-BEACON-20261204: the red lamps' flash, the drop for a pass and the way back out of step
		S47SelfTestStep(TEXT("S47FeltEvents::SelfTest"));
		bOk &= S47FeltEvents::SelfTest(Lines); // FELT-EVENTS-20261204: the scene events noticed (orb in the band, the figure far, the lamps, the switch 0)
		S47SelfTestStep(TEXT("S47LightAct::SelfTest"));
		bOk &= S47LightAct::SelfTest(Lines); // LIGHTS-ONE-20261203: one light act a night, the Hive picks which (s47.lights.NoOverlap)
		S47SelfTestStep(TEXT("S47Gaze::SelfTest & S47FarmAnchors::SelfTest"));
		bOk &= S47Gaze::SelfTest(Lines) & S47FarmAnchors::SelfTest(Lines); // GAZE-20261203, ANCHOR-FARM-20261203: the shared gaze check, the farm's two anchors
		S47SelfTestStep(TEXT("S47Gaze::TraceSelfTest"));
		bOk &= S47Gaze::TraceSelfTest(GetWorld(), Lines); // GAZE-HIDDEN-20261203: only tagged hidden look proxies are looked past, against real traces
		S47SelfTestStep(TEXT("S47PhotoGaze::SelfTest"));
		bOk &= S47PhotoGaze::SelfTest(Lines); // PHOTO-GAZE-20261203: a photograph proves the gaze (in the lens's frame and clear: seen; else not)
		S47SelfTestStep(TEXT("S47SaroAnchors::SelfTest"));
		bOk &= S47SaroAnchors::SelfTest(Lines); // ANCHOR-SARO-20261203: the station's ten anchors, two wired
		S47SelfTestStep(TEXT("S47RoadAnchors::SelfTest"));
		bOk &= S47RoadAnchors::SelfTest(Lines); // ANCHOR-ROAD-20261203: the road's six anchors, two wired
		S47SelfTestStep(TEXT("S47RoadAnchors::StartMirrorSelfTest"));
		bOk &= S47RoadAnchors::StartMirrorSelfTest(Lines); // N-42 (s47.road.MirrorStart): the pale one in the mirror at the start
		S47SelfTestStep(TEXT("S47TownAnchors::SelfTest"));
		bOk &= S47TownAnchors::SelfTest(Lines); // ANCHOR-TOWN-20261204: Caliche's six anchors, each with its own act
		S47SelfTestStep(TEXT("S47TownAnchors::RefugeSelfTest"));
		bOk &= S47TownAnchors::RefugeSelfTest(Lines); // N-52 (s47.town.Refuge29): the cinema keeps the player on night 29; the lights hold outside its doors and attend to the glass
		S47SelfTestStep(TEXT("S47AnchorActs::SelfTest"));
		bOk &= S47AnchorActs::SelfTest(Lines); // ANCHOR-ACTS-20261204: the acts of SARO's seven and the road's four anchors that were data only
		S47SelfTestStep(TEXT("S47AnchorActs::InspectorCarSelfTest"));
		bOk &= S47AnchorActs::InspectorCarSelfTest(Lines); // N-53: the inspector's car at wagon 23, night 25 door open and radio on, 26-28 shut and dark, his notebook (pure)
		S47SelfTestStep(TEXT("S47AnchorActs::CairnSouthSelfTest"));
		bOk &= S47AnchorActs::CairnSouthSelfTest(Lines); // N-60: the pale one from the south at the cairn, night 28 after the act on the rise (pure, save/load)
		S47SelfTestStep(TEXT("S47AnchorRegistrySelfTest"));
		bOk &= S47AnchorRegistrySelfTest(Lines); // Etappe 1C: tag parsing, LiveActor > MarksJson > DefaultDef priority, UE <-> Three/FromRoad conversions
		S47SelfTestStep(TEXT("FS47FieldTicker::SelfTest & FS47HiveFieldManifest::SelfTest"));
		bOk &= FS47FieldTicker::SelfTest(Lines) & FS47HiveFieldManifest::SelfTest(Lines); // Etappe 4B/4C: datadrevne felt-tickers, 3D Hive-lokker, ankeroppslag og neste-natt-konsekvenser
		S47SelfTestStep(TEXT("S47GateLight::SelfTest"));
		bOk &= S47GateLight::SelfTest(Lines); // GATE-LIGHT-20261205: the light that turns at the gate on 9-14, and not on 15
		S47SelfTestStep(TEXT("S47MissedPrints::SelfTest"));
		bOk &= S47MissedPrints::SelfTest(Lines); // MISSED-PRINTS-20261205 (N-46): a missed figure's prints, on its line, at most four, saved
		S47SelfTestStep(TEXT("FS47Ladders::SelfTest"));
		bOk &= FS47Ladders::SelfTest(Lines); // LADDERS-20261126: the barn's and SARO's ladders, their decks, the climb, the aim, the save point
		S47SelfTestStep(TEXT("S47AimDot::SelfTest"));
		bOk &= S47AimDot::SelfTest(Lines); // AIM-DOT-20261124: when the aim point shows, and as what
		S47SelfTestStep(TEXT("S47HighwayPower::SelfTest"));
		bOk &= S47HighwayPower::SelfTest(Lines); // POLE-FIX-20261124: every roadside pole seated on the land, wired, its dead ends guyed
		S47SelfTestStep(TEXT("S47FreeformTerminal::SelfTest"));
		bOk &= S47FreeformTerminal::SelfTest(Lines); // (D45-20261110: the tubes' rare, faint hum bar)
		S47SelfTestStep(TEXT("FS47SaroRoomThings::SelfTest"));
		bOk &= FS47SaroRoomThings::SelfTest(Lines); // (STORY-OUT-20261123: the SARO room's things in Freeform, the Story host's words and the routine's fields)
		S47SelfTestStep(TEXT("FS47Fatigue::SelfTest & FS47WeatherLive::SelfTest"));
		bOk &= FS47Fatigue::SelfTest(Lines) & FS47WeatherLive::SelfTest(Lines); // (M5: FATIGUE-20261108, WEATHER-20261108; the day's weather itself with the paper's: FS47Mail)
		S47SelfTestStep(TEXT("US47Inter::SelfTest"));
		bOk &= US47Inter::SelfTest(Lines); // PT159-S4/S7: the use ray's sight, reach and door rules
		S47SelfTestStep(TEXT("FS47Handling::SelfTest & FS47SaroCot::SelfTest & FS47Hide::SelfTest"));
		bOk &= FS47Handling::SelfTest(Lines) & FS47SaroCot::SelfTest(Lines) & FS47Hide::SelfTest(Lines); // (N1110: hiding; M5: PHYSICS-20261108 and its lure, SARO-COT)
		S47SelfTestStep(TEXT("FS47SaroDeparture::SelfTest"));
		bOk &= FS47SaroDeparture::SelfTest(Lines); // (SAVE-SARO-20261108: one autosave each time the player leaves the station)
		S47SelfTestStep(TEXT("FS47Omen::SelfTest & FS47GearFlicker::SelfTest & FS47Soundscape::SelfTest & FS47Animals::SelfTest"));
		bOk &= FS47Omen::SelfTest(Lines) & FS47GearFlicker::SelfTest(Lines) & FS47Soundscape::SelfTest(Lines) & FS47Animals::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47OneNear::SelfTest"));
		bOk &= S47OneNear::SelfTest(Lines); // PROXIMITY-ONE-20261203: one nearness value (the mapping's ends, the easing, nothing near 0, no fakes, the switch off untouched; pure)
		S47SelfTestStep(TEXT("S47SelfSource::SelfTest"));
		bOk &= S47SelfSource::SelfTest(Lines); // N-71: the two nights, inert as an omen source, the turn and the pulses, the switch off
		S47SelfTestStep(TEXT("FS47TitleEraseSound::SelfTest"));
		bOk &= FS47TitleEraseSound::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47EncounterSound::SelfTest"));
		bOk &= FS47EncounterSound::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47SoundTakes::SelfTest & S47ReceiverAnswer::SelfTest"));
		bOk &= S47SoundTakes::SelfTest(Lines) & S47ReceiverAnswer::SelfTest(Lines); // SOUND-CONTENT-20261202 (sound slice B: takes, pool, echo steps, vacuum limit, the receiver's answer)
		S47SelfTestStep(TEXT("S47UfoTropes::SelfTest"));
		bOk &= S47UfoTropes::SelfTest(Lines); // UFO-TROPES-20261203 (the film tropes the Hive calls: pacer, radio, devices, compass, dogs, shadow, miles, sleep, answer)
		S47SelfTestStep(TEXT("S47AlienVoice::SelfTest"));
		bOk &= S47AlienVoice::SelfTest(Lines); // ALIEN-VOICES-20261118 (the bodies' voices: clips, reach, every appearance has one, played offline)
		S47SelfTestStep(TEXT("S47UiSound::SelfTest"));
		bOk &= S47UiSound::SelfTest(Lines); // (FIX10-7: the UI clicks and the TV static from the bundle: fallback, variants, rate, pause, levels)
		S47SelfTestStep(TEXT("FS47Sideband::SelfTest"));
		bOk &= FS47Sideband::SelfTest(Lines); // SIDEBAND-20261113 (the stems' own test with it)
		S47SelfTestStep(TEXT("FS47Taken::SelfTest"));
		bOk &= FS47Taken::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47NightRhythm::SelfTest"));
		bOk &= FS47NightRhythm::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47NightTiers::SelfTest"));
		bOk &= S47NightTiers::SelfTest(Lines); // (TIERS-20261109: hint, glimpse, full by the clock and the week)
		S47SelfTestStep(TEXT("S47CloseEncounter::SelfTest"));
		bOk &= S47CloseEncounter::SelfTest(Lines); // (CLOSE-ENCOUNTERS-20261118: Hynek's kinds over the night's records, the planner's month, CE-4 and CE-5's gates)
		S47SelfTestStep(TEXT("S47GreyErrand::SelfTest"));
		bOk &= S47GreyErrand::SelfTest(Lines); // (GREY-ERRAND-20261114: the small grey ones' round: the draw, the way, what they do about the player)
		S47SelfTestStep(TEXT("S47SaroToilet::SelfTest"));
		bOk &= S47SaroToilet::SelfTest(Lines); // (SARO-TOILET-20261116: the restroom as a hiding place: the cover, the visit that never opens a bolted door, the music)
		S47SelfTestStep(TEXT("S47SaroInterior::SelfTest"));
		bOk &= S47SaroInterior::SelfTest(Lines); // (ROOM-VIS-20261124: every annex door's opening and .3 m either side draws the annex interior)
		S47SelfTestStep(TEXT("S47SaroDoorDetail::FitSelfTest"));
		bOk &= S47SaroDoorDetail::FitSelfTest(Lines); // (DOORFIT2-20261125: the visitor entrance and the service door fitted to their frames, a stop each)
		S47SelfTestStep(TEXT("S47HoofPrints::SelfTest"));
		bOk &= S47HoofPrints::SelfTest(Lines); // (HOOF-PRINTS-20261115: the cattle ring's hoof prints for the plaster cast: the map, the layout, only where the hook is live)
		S47SelfTestStep(TEXT("S47CowTracks::SelfTest"));
		bOk &= S47CowTracks::SelfTest(Lines); // (COW-TRACKS-20261122: the cows' trails to cast by the herd and at the waters, ten feet short of the trough, none near the tank's rim)
		S47SelfTestStep(TEXT("S47ImpactSite::SelfTest"));
		bOk &= S47ImpactSite::SelfTest(Lines); // (IMPACT-SITE-20261117: the big night's mark: fresh, cooling and cold by age, what is laid, the smoke, sparks and glow capped, the maps)
		S47SelfTestStep(TEXT("S47TonightNote::SelfTest"));
		bOk &= S47TonightNote::SelfTest(Lines); // (TONIGHT-NOTE-20261109: the pause menu's note: the next step, done ticked, the spoiler limits)
		S47SelfTestStep(TEXT("FS47DeputyRound::SelfTest"));
		bOk &= FS47DeputyRound::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47LeftGear::SelfTest"));
		bOk &= FS47LeftGear::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47Places::SelfTest"));
		bOk &= FS47Places::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47StrikeField::SelfTest"));
		bOk &= S47StrikeField::SelfTest(Lines); // STRIKE-FIELD-20261116: Tafoya Flat's storms, thunder and danger (pure)
		S47SelfTestStep(TEXT("S47FxPass::SelfTest"));
		bOk &= S47FxPass::SelfTest(Lines); // NIAGARA-PASS-20261116: the seven systems' parameters, by tier (pure)
		S47SelfTestStep(TEXT("S47FxLift::SelfTest"));
		bOk &= S47FxLift::SelfTest(Lines); // FX-LIFT-SKY-20261125: the sky glow, the craft's cone and dust, the fog reach (pure)
		S47SelfTestStep(TEXT("S47SkyFlicker::SelfTest"));
		bOk &= S47SkyFlicker::SelfTest(Lines); // SKY-FLICKER-20261125: the strobe rule, Calm, roles, the air's twinkle, off is the old look (pure)
		S47SelfTestStep(TEXT("S47RainCover::SelfTest"));
		bOk &= S47RainCover::SelfTest(Lines); // RAIN-INDOOR-20261124: the rain fades out indoors and falls only under open sky (pure)
		S47SelfTestStep(TEXT("FS47CalicheFx::SelfTest"));
		bOk &= FS47CalicheFx::SelfTest(Lines); // CALICHE-ATMOS-20261208: null safety, tier scaling, wind coupling, light gating and exhaust math (pure)
		S47SelfTestStep(TEXT("S47PlaylogFix::SelfTest"));
		bOk &= S47PlaylogFix::SelfTest(Lines); // (PLAYLOG-20261124: the truck's stop hint once a stop, the first day's slip said as tomorrow's)
		S47SelfTestStep(TEXT("S47LandPlaceFixes::SelfTest"));
		bOk &= S47LandPlaceFixes::SelfTest(Lines); // (LAND-PLACES-FIXES-20261114: the shack's lamp in its window, lights and marks outside, the cairn's tag and ring, the walk boxes)
		S47SelfTestStep(TEXT("FS47Balloon::SelfTest"));
		bOk &= FS47Balloon::SelfTest(Lines); // (D48-20261110: the balloon find, its beacon and its instrument box)
		S47SelfTestStep(TEXT("FS47EventPlaces::SelfTest"));
		bOk &= FS47EventPlaces::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47Predecessor::SelfTest"));
		bOk &= FS47Predecessor::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47Mail::SelfTest"));
		bOk &= FS47Mail::SelfTest(Lines); // (the post, the Ledger and the weather and almanac it prints: S47Weather)
		S47SelfTestStep(TEXT("FS47RadioTips::SelfTest"));
		bOk &= FS47RadioTips::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47GroundEdits::SelfTest"));
		bOk &= S47GroundEdits::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47TownDay::SelfTest"));
		bOk &= S47TownDay::SelfTest(Lines); // (NPC-DAY: Caliche's people's days, hours and habits)
		S47SelfTestStep(TEXT("S47WildLife::SelfTest & S47TownCars::SelfTest & S47TownHumour::SelfTest"));
		bOk &= S47WildLife::SelfTest(Lines) & S47TownCars::SelfTest(Lines) & S47TownHumour::SelfTest(Lines); // (WORLD-LIFE-20261114: the animals' hours and the power line's wires, the town's cars by their people's days; TOWN-HUMOUR-20261122: the days and hours of the town's funny things)
		S47SelfTestStep(TEXT("S47TownSites::SelfTest & FS47TownUse::SelfTest & FS47Townsfolk::SelfTest & FS47Visitors::SelfTest & FS47MotelNight::SelfTest"));
		bOk &= S47TownSites::SelfTest(Lines) & FS47TownUse::SelfTest(Lines) & FS47Townsfolk::SelfTest(Lines) & FS47Visitors::SelfTest(Lines) & FS47MotelNight::SelfTest(Lines); // (M4: the temporary boxes, Caliche's counters and its regulars)
		S47SelfTestStep(TEXT("S47Neon::SelfTest"));
		bOk &= S47Neon::SelfTest(Lines); // (NEON-20261119: the tubes' shimmer, stutter and dropout stay rare and in range; off is as before)
		S47SelfTestStep(TEXT("S47TownRemodel::SelfTest"));
		bOk &= S47TownRemodel::SelfTest(Lines); // (TOWN-REMODEL-20261118: the four rebuilt buildings' frames, each contract that is there through the walk rules, what stands)
		S47SelfTestStep(TEXT("S47CalicheNewHomes::SelfTest"));
		bOk &= S47CalicheNewHomes::SelfTest(Lines); // (CALICHE-HOMES: no house in the road or in another, a home for each of the town's people)
		S47SelfTestStep(TEXT("FS47Openings::SelfTest"));
		bOk &= FS47Openings::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47FreeformWorld::PartsSelfTest"));
		bOk &= FS47FreeformWorld::PartsSelfTest(Lines); // (PARTS-AT-HAND-20261124: a part in the truck's parcel close by counts and is spent, out of reach not, the pouch first, the counts, the counter)
		S47SelfTestStep(TEXT("S47ShopClear::SelfTest"));
		bOk &= S47ShopClear::SelfTest(Lines); // (SHOP-CLEAR-20261125: the counter's tags, CASH and OWED, the rows as keys; the switches)
		S47SelfTestStep(TEXT("S47GearEdge::SelfTest"));
		bOk &= S47GearEdge::SelfTest(Lines); // (GEAR-EDGE-20261124: each piece of gear eases one number, its words; the parcel to the depot, the kit from week 2)
		S47SelfTestStep(TEXT("S47CaseTokens::SelfTest"));
		bOk &= S47CaseTokens::SelfTest(Lines); // (CASE-TOKENS-20261202: four case accesses open what the plan gave them, their words, the held day, save and Continue)
		S47SelfTestStep(TEXT("S47PointOut::SelfTest"));
		bOk &= S47PointOut::SelfTest(Lines); // (PLAN-CHECK-5 / P3: the case points out a place in the plan's order, kept on the plan or the question; Earl confirms with a recording he has)
		S47SelfTestStep(TEXT("S47LoopWeek1::SelfTest"));
		bOk &= S47LoopWeek1::SelfTest(Lines); // (LOOP-WEEK1-20261120: the big night's take or frame and its sheet, the lamps and recorder on day 4, the mid-week sheet)
		S47SelfTestStep(TEXT("S47CameraKit::SelfTest"));
		bOk &= S47CameraKit::SelfTest(Lines); // (CAMERA-UPGRADES-20261116: the long lens, the flash, the hunt it starts, buying and old saves)
		S47SelfTestStep(TEXT("FS47YardAlarm::SelfTest"));
		bOk &= FS47YardAlarm::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47Happenings::SelfTest"));
		bOk &= FS47Happenings::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47EventsWait::SelfTest"));
		bOk &= S47EventsWait::SelfTest(Lines); // (EVENTS-WAIT-20261127: reported happenings wait for the player until dawn; one Dale task at a time)
		S47SelfTestStep(TEXT("S47Tension::SelfTest"));
		bOk &= S47Tension::SelfTest(Lines); // (TENSION-20261127: the meter counts what was noticed against the night's row; promises; the credits after night 30)
		S47SelfTestStep(TEXT("S47ReadableFar::SelfTest"));
		bOk &= S47ReadableFar::SelfTest(Lines); // (READABLE-FAR-20261127: far points for lights, seen means seen, circles that read)
		S47SelfTestStep(TEXT("S47CircleFeedback::SelfTest"));
		bOk &= S47CircleFeedback::SelfTest(Lines); // (CIRCLE-FEEDBACK-20261127: needle, words and Dale on entering a circle; the trip's end)
		S47SelfTestStep(TEXT("FS47WeekCase::SelfTest"));
		bOk &= FS47WeekCase::SelfTest(Lines); // (WEEKLY-CASE-20261109: the week's case, its ways out, the gate on Story's minute)
		S47SelfTestStep(TEXT("S47SpineWeek1::SelfTest"));
		bOk &= S47SpineWeek1::SelfTest(Lines); // (TOM-1127-22: a lead each night 1 to 7, the big night's aftermath, the 02:14 line on night 4 only)
		S47SelfTestStep(TEXT("S47SpineBeats::SelfTest"));
		bOk &= S47SpineBeats::SelfTest(Lines); // (TOM-1127-22, s47.spine.Weeks24b: nights 10, 19, 21 and 25's beats, their chain, misses, rows and words)
		S47SelfTestStep(TEXT("FS47WeekCasePost::SelfTest"));
		bOk &= FS47WeekCasePost::SelfTest(Lines); // (WEEK3-CASE-20261117: the same case in week three at the empty post, its night, the tiers, old saves)
		S47SelfTestStep(TEXT("FS47WeekCaseChurch::SelfTest"));
		bOk &= FS47WeekCaseChurch::SelfTest(Lines); // (PLAN-CHECK-3, s47.week.Case2: week two at the church: its night, phases, ways out, hiding places, words, saves)
		S47SelfTestStep(TEXT("FS47WeekCaseField::SelfTest"));
		bOk &= FS47WeekCaseField::SelfTest(Lines); // (WEEK4-CASE-20261202, s47.week.Case4: week four on the antenna field: its night, phases, ways out, looks, words, saves)
		S47SelfTestStep(TEXT("S47Script::SelfTest"));
		bOk &= S47Script::SelfTest(Lines); // (DIRECTOR-TOOL-20261109: the scripted events' JSON, triggers, the night's tiers and the lint)
		S47SelfTestStep(TEXT("S47EventScript::SelfTest"));
		bOk &= S47EventScript::SelfTest(Lines); // (D46-20261110: every event script parses, knows its beats and keeps to the rules)
		S47SelfTestStep(TEXT("S47WorldCmd::SelfTest"));
		bOk &= S47WorldCmd::SelfTest(Lines); // (EVENT-VOCAB-20261204: one command vocabulary, its text and its one dispatcher)
		S47SelfTestStep(TEXT("S47CameraMoment::SelfTest"));
		bOk &= S47CameraMoment::SelfTest(Lines); // (N1110: the camera moment's curve, look-at and reduced motion)
		S47SelfTestStep(TEXT("S47Glance::SelfTest"));
		bOk &= S47Glance::SelfTest(Lines); // (GLANCE-20261130: the glance's budget, cooldown, teach-then-cue and refusals)
		S47SelfTestStep(TEXT("S47ForcedGlance::SelfTest"));
		bOk &= S47ForcedGlance::SelfTest(Lines); // (FORCED-GLANCE-20261203: the ease and its clamps, the reach, once a week, near contact)
		S47SelfTestStep(TEXT("S47TruckVisited::SelfTest"));
		bOk &= S47TruckVisited::SelfTest(Lines); // (TRUCK-VISITED-20261205: the gates, the unseen time, the heading, the turn's clearance, the second turn catches)
		S47SelfTestStep(TEXT("S47Shot::SelfTest"));
		bOk &= S47Shot::SelfTest(Lines); // (SHOT-BEAT-01: the director shot's pose, weight, reduced motion and limits)
		S47SelfTestStep(TEXT("S47DirectorCam::SelfTest"));
		bOk &= S47DirectorCam::SelfTest(Lines); // (DIRECTOR-MODE-01: the director's free camera, one step of flying)
		S47SelfTestStep(TEXT("S47ShotStills::SelfTest"));
		bOk &= S47ShotStills::SelfTest(Lines); // (DIRECTOR-MODE-01 stills: picture names, frames, top height, warnings, the sheet)
		S47SelfTestStep(TEXT("S47EyeGlint::SelfTest"));
		bOk &= S47EyeGlint::SelfTest(Lines); // (ALIEN-EYES: the faint dot in the aliens' eyes, only in the dark and within 50 m)
		S47SelfTestStep(TEXT("S47TripoNew::SelfTest"));
		bOk &= S47TripoNew::SelfTest(Lines); // (TRIPO-NEW: Tom's nine Tripo models of 9 November, private, with stand-ins when missing)
		S47SelfTestStep(TEXT("S47Tripo5::SelfTest"));
		bOk &= S47Tripo5::SelfTest(Lines); // (TRIPO5-20261121: Tom's five figures of the encounter sheets, private, glimpse_<id> props)
		S47SelfTestStep(TEXT("S47MesaDinerV2::SelfTest"));
		bOk &= S47MesaDinerV2::SelfTest(Lines); // (MESA-DINER-V2: the plan's openings, aisles and routes; today's diner when the parts are missing)
		S47SelfTestStep(TEXT("S47Fab1116::SelfTest"));
		bOk &= S47Fab1116::SelfTest(Lines); // (FAB-1116: Tom's Megascans asphalt, ground and nature of 16 November, today's when missing)
		S47SelfTestStep(TEXT("S47Fab1123::SelfTest"));
		bOk &= S47Fab1123::SelfTest(Lines); // (FAB-1123: Tom's Megascans of 23 November, list A; as before when missing)
		S47SelfTestStep(TEXT("S47Fab1123B::SelfTest"));
		bOk &= S47Fab1123B::SelfTest(Lines); // (FAB-1123B: list B, the office kit, the dressing and the pump switch; as before when missing)
		S47SelfTestStep(TEXT("S47Megaplants::SelfTest"));
		bOk &= S47Megaplants::SelfTest(Lines); // (MEGAPLANTS-20261123: greasewood, reed and juniper from the editor's Fab plugin; passes with none)
		S47SelfTestStep(TEXT("S47Tripo1115::SelfTest"));
		bOk &= S47Tripo1115::SelfTest(Lines); // (TRIPO-1115: the three dead cows and the single-wide shell of 15 November, the old ones when missing)
		S47SelfTestStep(TEXT("FS47TruckCare::SelfTest"));
		bOk &= FS47TruckCare::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47DevFreeform::SelfTest"));
		bOk &= FS47DevFreeform::SelfTest(Lines); // (F10-CLOSES-20261112: a sheet is put down unread only when nobody plays)
		S47SelfTestStep(TEXT("FS47Outfit::SelfTest"));
		bOk &= FS47Outfit::SelfTest(Lines); // (M7: the truck's upgrades and the gear that opens the night)
		S47SelfTestStep(TEXT("S47EconFollow::SelfTest"));
		bOk &= S47EconFollow::SelfTest(Lines); // (ECON-FOLLOW-20261122: the winch and the mud, the work lights, the card's time at the desk)
		S47SelfTestStep(TEXT("FS47TripCamera::SelfTest"));
		bOk &= FS47TripCamera::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47TrailCamera::SelfTest"));
		bOk &= FS47TrailCamera::SelfTest(Lines); // (TRAIL-CAM-20261114)
		S47SelfTestStep(TEXT("FS47DayRound::SelfTest"));
		bOk &= FS47DayRound::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47NightLog::SelfTest & S47FieldMap::SelfTest & FS47Tape::SelfTest & FS47PinBoard::SelfTest & FS47Enlarger::SelfTest & FS47WardReport::SelfTest & FS47Answer::SelfTest"));
		bOk &= FS47NightLog::SelfTest(Lines) & S47FieldMap::SelfTest(Lines) & FS47Tape::SelfTest(Lines) & FS47PinBoard::SelfTest(Lines) & FS47Enlarger::SelfTest(Lines) & FS47WardReport::SelfTest(Lines) & FS47Answer::SelfTest(Lines); // (NIGHTLOG, MAP and TAPE, 8 November)
		S47SelfTestStep(TEXT("FS47RoadsideCar::SelfTest"));
		bOk &= FS47RoadsideCar::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47Office::SelfTest"));
		bOk &= FS47Office::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47RoomLights::SelfTest"));
		bOk &= FS47RoomLights::SelfTest(Lines);
		S47SelfTestStep(TEXT("FS47Darkroom::SelfTest"));
		bOk &= FS47Darkroom::SelfTest(Lines); // (D45-20261110: the darkroom's door and safelight rule, the fogged print, its saved switch)
		S47SelfTestStep(TEXT("S47FarmWorld::SelfTest"));
		bOk &= S47FarmWorld::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47FabFactory::SelfTest"));
		bOk &= S47FabFactory::SelfTest(Lines); // (FAB-FACTORY-20261120: the FAB props' places at SARO, the cvar and the pack)
		S47SelfTestStep(TEXT("S47OpenLand::SelfTest"));
		bOk &= S47OpenLand::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47Convent::SelfTest"));
		bOk &= S47Convent::SelfTest(Lines); // (CHURCH-COLONIAL-20261113: San Isidro as the mission church or the old one, never both; two ways out; the cemetery path at a door)
		S47SelfTestStep(TEXT("S47GasBayDoor::SelfTest"));
		bOk &= S47GasBayDoor::SelfTest(Lines); // (GAS-BAY-DOOR-20261113: the gas station's roll-up door, its height, its lock and the wall cut round it) // (HWY-FENCE-GONE-20261113: the highway's fence gone in Freeform, the pasture's remnants kept)
		S47SelfTestStep(TEXT("FS47Substation::SelfTest"));
		bOk &= FS47Substation::SelfTest(Lines);
		// (STORY-OUT 26: FS47Anomaly::SelfTest and FS47AnomalyWorld::SelfTest went with the Story anomaly pilot)
		S47SelfTestStep(TEXT("AS47Props::SelfTest"));
		bOk &= AS47Props::SelfTest(Lines); // (Unreal only: the free models' data files, Config/Props)
		S47SelfTestStep(TEXT("S47CookCoverage::SelfTest"));
		bOk &= S47CookCoverage::SelfTest(Lines); // (PACKAGE-GAS-TRIM-20261114: every /Game path the tables name has a cook rule; trims and patch meshes are here)
		S47SelfTestStep(TEXT("FS47FreeformAudioDesk::SelfTest"));
		bOk &= FS47FreeformAudioDesk::SelfTest(Lines); // (review 14 Nov, B3: REFERENCE in the plain anomaly flow, CONTROL in Story, on the key, readout and toast)
		S47SelfTestStep(TEXT("FS47ScreenUnder::SelfTest"));
		bOk &= FS47ScreenUnder::SelfTest(Lines); // (OPS-READ-20261117: a paper read at a screen goes back to it)
		S47SelfTestStep(TEXT("S47Kit::SelfTest"));
		bOk &= S47Kit::SelfTest(Lines); // (PT159-INPUT-20261121: a Kit panel's keys start on its default key; Enter presses it, Esc and B close)
		S47SelfTestStep(TEXT("S47Pointer::SelfTest"));
		bOk &= S47Pointer::SelfTest(Lines); // (FULLSCREEN-MOUSE-20261123: the display choice to the mode applied, per platform and cvar; old files; the input re-sync's rules)
		S47SelfTestStep(TEXT("SS47ScreenView::SelfTest"));
		bOk &= SS47ScreenView::SelfTest(Lines); // (the station's screens in use: the camera's aim, the glass's pixels; the board's cursor)
		S47SelfTestStep(TEXT("FS47CabinetZoom::SelfTest"));
		bOk &= FS47CabinetZoom::SelfTest(Lines); // (CABINET-ZOOM-20261127: the array cabinet's zoom: the photograph's size on the face, the eye's distance and aim)
		S47SelfTestStep(TEXT("S47TownStairs::SelfTest"));
		bOk &= S47TownStairs::SelfTest(Lines); // (REFACTOR-20261201: the town map's stair maths, pure; until now only an automation test)
		{
			auto RunErrTest = [&](const TCHAR* Tag, TFunctionRef<bool(TArray<FString>&)> Fn)
			{
				TArray<FString> Errs;
				const bool bPass = Fn(Errs);
				bOk &= bPass;
				for (const FString& E : Errs) Lines.Add(FString::Printf(TEXT("FAIL %s: %s"), Tag, *E));
				if (bPass) Lines.Add(FString::Printf(TEXT("ok   %s"), Tag));
			};
			S47SelfTestStep(TEXT("S47TownMap::SelfTest"));
			RunErrTest(TEXT("townmap"), S47TownMap::SelfTest);
			S47SelfTestStep(TEXT("S47TownRoad::SelfTest"));
			RunErrTest(TEXT("townroad"), S47TownRoad::SelfTest);
		}
		S47SelfTestStep(TEXT("S47TownLots::SelfTest"));
		bOk &= S47TownLots::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47TownFacade::SelfTest"));
		bOk &= S47TownFacade::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47TownWalls::SelfTest"));
		bOk &= S47TownWalls::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47TownWalk::SelfTest"));
		bOk &= S47TownWalk::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47TownMapDev::SelfTest"));
		bOk &= S47TownMapDev::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47HighwayLandscape::SelfTest"));
		bOk &= S47HighwayLandscape::SelfTest(Lines);
		S47SelfTestStep(TEXT("S47IndoorAudio::SelfTest"));
		bOk &= S47IndoorAudio::SelfTest(Lines); // (INDOOR-QUIET-20261120: no outdoor sound inside a building; an open door lets a little in)
		S47SelfTestStep(TEXT("US47Flow::ThumbReadbackSelfTest"));
		bOk &= US47Flow::ThumbReadbackSelfTest(Lines); // (SAVE-THUMB-20261125: an autosave's new picture read back over the next frames, s47.save.AsyncThumb)
		S47SelfTestStep(TEXT("S47TexCap::SelfTest"));
		bOk &= S47TexCap::SelfTest(Lines); // (D203-20261126: the 8192 imports at 4096 below Ultra, s47.perf.Tex8kBias)
		S47SelfTestStep(TEXT("S47CraftBody::SelfTest"));
		bOk &= S47CraftBody::SelfTest(Lines, Saro.Get()); // (UFO-BODIES-20261203: the four bodies build within their size, one per act, s47.craft.Bodies 0 makes none)
		S47SelfTestStep(TEXT("S47Blockers::SelfTest"));
		bOk &= S47Blockers::SelfTest(Lines); // (BLOCKERS-20261109: Meets, IsUsableBlocker, Inside, KnownOf, NearestDrawn)
		// Several modules prefix their failures ("props: FAIL ...") or put FAIL
		// after the check name. Keep those diagnostics when the overall test fails.
		for (const FString& L : Lines)
		{
			if (L.StartsWith(TEXT("FAIL")) || L.Contains(TEXT(": FAIL")) || L.EndsWith(TEXT(" FAIL")))
			{
				UE_LOG(LogS47HUD, Warning, TEXT("S47: %s"), *L);
			}
			else if (L.StartsWith(TEXT("INFO ")))
			{
				UE_LOG(LogS47HUD, Display, TEXT("S47: %s"), *L); // (measured figures beside the checks, e.g. SIDEBAND's against its prototype)
			}
		}
		// D45-20261110: a failure whose line has none of the markers above is still findable: every line goes to Saved
		if (!bOk) FFileHelper::SaveStringArrayToFile(Lines, *(FPaths::ProjectSavedDir() / TEXT("S47SelfTest-lines.txt")));
		UE_LOG(LogS47HUD, Display, TEXT("S47: self test %s (%d checks)"), bOk ? TEXT("OK") : TEXT("FAILED"), Lines.Num());
	}
	S47Startup::Mark(TEXT("HUD:SelfTest")); // LAG-STARTUP-20261126 (log only)

	// the deps every ported module is handed (main.ts)
	US47Main* M = US47Main::Get(this);
	S47Startup::Mark(TEXT("HUD:824 US47Main M = US47Main::Get(this)")); // LAG-STARTUP-20261126 (log only)
	M->Web = Saro.Get();
	S47Startup::Mark(TEXT("HUD:825 M->Web = Saro.Get()")); // LAG-STARTUP-20261126 (log only)
	M->Story = Story.Get();
	S47Startup::Mark(TEXT("HUD:826 M->Story = Story.Get()")); // LAG-STARTUP-20261126 (log only)
	M->Hud = this;
	S47Startup::Mark(TEXT("HUD:827 M->Hud = this")); // LAG-STARTUP-20261126 (log only)
	M->Player = Walker.Get();
	S47Startup::Mark(TEXT("HUD:828 M->Player = Walker.Get()")); // LAG-STARTUP-20261126 (log only)
	M->Audio = Audio;
	S47Startup::Mark(TEXT("HUD:829 M->Audio = Audio")); // LAG-STARTUP-20261126 (log only)
	M->Inter = NewObject<US47Inter>(M);
	S47Startup::Mark(TEXT("HUD:830 M->Inter = NewObjectUS47Inter>(M)")); // LAG-STARTUP-20261126 (log only)
	M->Inter->Init(Saro.Get());
	S47Startup::Mark(TEXT("HUD:831 M->Inter->Init(Saro.Get())")); // LAG-STARTUP-20261126 (log only)
	{
		TWeakObjectPtr<AS47Story> St = Story;
		S47Startup::Mark(TEXT("HUD:833 TWeakObjectPtrAS47Story> St = Story")); // LAG-STARTUP-20261126 (log only)
		// STORY-OUT-20261123: in Freeform the SARO room's doors, radio, clock, map, card, poster, jacket, mug and pot are answered by
		// FS47FreeformSession::SaroRoom (S47SaroRoomThings.h) where the Story host answered them before; everything else as before
		const TWeakObjectPtr<US47Main> Wm = M;
		S47Startup::Mark(TEXT("HUD:836 const TWeakObjectPtrUS47Main> Wm = M")); // LAG-STARTUP-20261126 (log only)
		M->Inter->FallbackLabel = [St, Wm](const FString& Id) { FString L; if (FS47SaroRoomThings::LabelIn(Wm.Get(), Id, L)) return L; return St.IsValid() ? St->Label(Id) : FString(); };
		S47Startup::Mark(TEXT("HUD:837 M->Inter->FallbackLabel = St, Wm(const FString Id)  FString L if (FS47")); // LAG-STARTUP-20261126 (log only)
		M->Inter->FallbackUse = [St, Wm](const FString& Id) { if (FS47SaroRoomThings::UseIn(Wm.Get(), Id)) return; if (St.IsValid()) St->Use(Id); };
		S47Startup::Mark(TEXT("HUD:838 M->Inter->FallbackUse = St, Wm(const FString Id)  if (FS47SaroRoomThin")); // LAG-STARTUP-20261126 (log only)
	}
	M->UI = NewObject<US47UI>(M);
	S47Startup::Mark(TEXT("HUD:840 M->UI = NewObjectUS47UI>(M)")); // LAG-STARTUP-20261126 (log only)
	M->UI->Init(this);
	S47Startup::Mark(TEXT("HUD:841 M->UI->Init(this)")); // LAG-STARTUP-20261126 (log only)
	M->World = NewObject<US47World>(M);
	S47Startup::Mark(TEXT("HUD:842 M->World = NewObjectUS47World>(M)")); // LAG-STARTUP-20261126 (log only)
	M->World->Init(M);
	S47Startup::Mark(TEXT("HUD:843 M->World->Init(M)")); // LAG-STARTUP-20261126 (log only)
	M->CaseBoard = NewObject<US47CaseBoard>(M); M->CaseBoard->Init(M);
	S47Startup::Mark(TEXT("HUD:844 M->CaseBoard = NewObjectUS47CaseBoard>(M) M->CaseBoard->Init(M)")); // LAG-STARTUP-20261126 (log only)
	if (!M->DevEvents) M->DevEvents = MakeShared<FS47DevEvents>(M);
	S47Startup::Mark(TEXT("HUD:845 if (M->DevEvents) M->DevEvents = MakeSharedFS47DevEvents>(M)")); // LAG-STARTUP-20261126 (log only)
	if (!M->Rhythm) { M->Rhythm = MakeShared<FS47Rhythm>(M); M->Rhythm->Load(); }
	if (!M->FieldRadio) M->FieldRadio = MakeShared<FS47FieldRadio>(M);
	S47Startup::Mark(TEXT("HUD:847 if (M->FieldRadio) M->FieldRadio = MakeSharedFS47FieldRadio>(M)")); // LAG-STARTUP-20261126 (log only)
	// The records wing is shared world (SARO power, the archive phone and its tubes): made here, before the chapters.
	if (!M->Annex) { M->Annex = NewObject<US47Annex>(M); M->Annex->Init(M); }
	// The records room's things answer the ray in any mode (Freeform's labels and uses win in Inter::LabelOf and
	// HUD::Use); chapter two replaces these entries with its own while Story code exists.
	if (M->Inter && M->Annex)
		for (const TCHAR* Id : { TEXT("fieldBox"), TEXT("binder"), TEXT("lineage"), TEXT("workTable"), TEXT("recPhone"), TEXT("vending"), TEXT("restroomDoor") })
		{
			FS47Interactable It; It.Id = Id; It.Object = M->Annex->Obj(Id);
			M->Inter->Add(It);
		}
	// So are STATION 01 (its walk gap stands open in Freeform; chapter three adds its own hour) and the motel's room 6 and front.
	if (!M->Station)
	{
		M->Station = NewObject<US47Station>(M); M->Station->Init(M);
		S47Startup::Mark(TEXT("HUD:861 M->Station = NewObjectUS47Station>(M) M->Station->Init(M)")); // LAG-STARTUP-20261126 (log only)
		M->Station->StationOpen = [M] { return M && M->IsFreeform(); };
		S47Startup::Mark(TEXT("HUD:862 M->Station->StationOpen = M  return M  M->IsFreeform() ")); // LAG-STARTUP-20261126 (log only)
	}
	// The truck on the diner's lot (world.onDinerTruck; chapter five binds the same box and replaces this
	// entry while Story code exists). An older export without the box uses the road truck, only on the lot.
	if (M->Inter && M->Web && M->World)
	{
		const FS47Obj Px = M->Web->Obj(TEXT("world.dinerTruckProxy"));
		S47Startup::Mark(TEXT("HUD:868 const FS47Obj Px = M->Web->Obj(TEXT())")); // LAG-STARTUP-20261126 (log only)
		const FS47Obj Truck = Px ? Px : M->Web->Obj(TEXT("world.legs.road.drive.truck.group"));
		S47Startup::Mark(TEXT("HUD:869 const FS47Obj Truck = Px  Px : M->Web->Obj(TEXT())")); // LAG-STARTUP-20261126 (log only)
		if (Truck)
		{
			auto OnLot = [M] { return M->World && M->World->TruckAt == TEXT("diner") && !M->World->bDriving; };
			const bool bProxy = !!Px;
			FS47Interactable It;
			It.Id = TEXT("dinerTruck"); It.Object = Truck; It.Range = 3.2;
			It.Label = [M, bProxy, OnLot]
			{
				if (!bProxy && !OnLot()) return FString();
				if (!M->World || M->World->Area != TEXT("diner") || !M->World->TruckChoice) return FString();
				return M->World->TruckChoice(TEXT("diner")).Label;
			};
			It.Use = [M] { if (!M->World || !M->World->TruckChoice) return; const US47World::FChoice C = M->World->TruckChoice(TEXT("diner")); if (C.Use) C.Use(); };
			It.Examine = [M, bProxy, OnLot] { return (bProxy || OnLot()) && M->World && M->World->Area == TEXT("diner") ? M->World->ServiceDescription(TEXT("diner")) : FString(); };
			M->Inter->Add(It);
		}
	}
	if (!M->Room6) { M->Room6 = NewObject<US47Room6>(M); M->Room6->Init(M); }
	if (!M->Motel) { M->Motel = NewObject<US47Motel>(M); M->Motel->Init(M); }
	// The field camera, the yard and the camera's keys (main.ts; chapter one made them before): first, as they were.
	if (!M->PhotoLab) { M->PhotoLab = MakeShared<FS47PhotoLab>(M); M->PhotoLab->Init(); }
	// G2-20261119 (from chapter four's Register, kept when the chapters went): the CB under the truck's dash, the night's character voices
	// (ui.npcDialogue: a character's line stops the phone calls and the CB) and a phone call's stop of both.
	if (!M->CB.IsValid()) M->CB = MakeShared<FS47CB>(M->Audio);
	S47Startup::Mark(TEXT("HUD:893 if (M->CB.IsValid()) M->CB = MakeSharedFS47CB>(M->Audio)")); // LAG-STARTUP-20261126 (log only)
	if (M->UI && !M->UI->NpcDialogue.IsValid())
	{
		M->UI->NpcDialogue = MakeShared<FS47NpcDialogue>(M->Audio);
		S47Startup::Mark(TEXT("HUD:896 M->UI->NpcDialogue = MakeSharedFS47NpcDialogue>(M->Audio)")); // LAG-STARTUP-20261126 (log only)
		M->UI->NpcDialogue->SetEnabled(M->Audio ? M->Audio->bCharacterVoices : true);
		S47Startup::Mark(TEXT("HUD:897 M->UI->NpcDialogue->SetEnabled(M->Audio  M->Audio->bCharacterVoices : ")); // LAG-STARTUP-20261126 (log only)
		M->UI->NpcDialogue->OnCharacterStart = [M] { if (M->Audio) M->Audio->StopPhoneCalls(); if (M->CB) M->CB->Stop(); };
		S47Startup::Mark(TEXT("HUD:898 M->UI->NpcDialogue->OnCharacterStart = M  if (M->Audio) M->Audio->Stop")); // LAG-STARTUP-20261126 (log only)
	}
	if (M->Audio && !M->Audio->OnPhoneCall)
		M->Audio->OnPhoneCall = [M] { if (M->UI && M->UI->NpcDialogue) M->UI->NpcDialogue->Stop(); if (M->CB) M->CB->Stop(); };
	// G2-20261119: the diner's things (chapter five bound them), once the town layer's diner is there.
	S47DinerProps::Bind(M);
	S47Startup::Mark(TEXT("HUD:903 S47DinerProps::Bind(M)")); // LAG-STARTUP-20261126 (log only)
	if (Walker.IsValid() && Saro.IsValid())
	{
		Walker->Web = Saro;
		S47Startup::Mark(TEXT("HUD:906 Walker->Web = Saro")); // LAG-STARTUP-20261126 (log only)
		Walker->Inter = M->Inter;
		S47Startup::Mark(TEXT("HUD:907 Walker->Inter = M->Inter")); // LAG-STARTUP-20261126 (log only)
		TWeakObjectPtr<AS47HUD> Self = this;
		S47Startup::Mark(TEXT("HUD:908 TWeakObjectPtrAS47HUD> Self = this")); // LAG-STARTUP-20261126 (log only)
		// USE-ONCE-20261124: one physical press is one use of what the crosshair is on (S47Keys::FUseGate)
		Walker->OnUse = [Self](const FString& Id) { if (Self.IsValid() && Self->UseOnce(TEXT("use:") + Id)) Self->Use(Id); };
		S47Startup::Mark(TEXT("HUD:910 Walker->OnUse = Self(const FString Id)  if (Self.IsValid()  Self->UseO")); // LAG-STARTUP-20261126 (log only)
		Walker->SetActive(true);
		S47Startup::Mark(TEXT("HUD:911 Walker->SetActive(true)")); // LAG-STARTUP-20261126 (log only)
		UE_LOG(LogS47HUD, Display, TEXT("S47: web world %s"), *Saro->Summary());
		S47Startup::Mark(TEXT("HUD:912 UE_LOG(LogS47HUD, Display, TEXT(), Saro->Summary())")); // LAG-STARTUP-20261126 (log only)
	}
	// (ui.showHud: the HUD is shown in play, not on the title)
	auto Playing = [this] { const US47Main* Mn = US47Main::Get(this); return !Mn || Mn->Mode == US47Main::EMode::Play; };
	S47Startup::Mark(TEXT("HUD:915 auto Playing = this  const US47Main Mn = US47Main::Get(this) return Mn")); // LAG-STARTUP-20261126 (log only)
	Hud = SNew(SS47Hud).Visibility(EVisibility::HitTestInvisible)
		.Prompt_Lambda([this] { return FText::FromString(PromptLabel); })
		.PromptAlt_Lambda([this] { return FText::FromString(PromptAlt); })
		// (in the cab only what the drive offers: the walker's last look is not a prompt there)
		.ShowPrompt_Lambda([this, Playing, M] { return !Modal.IsValid() && Playing() && (bPromptOwn || !(M->World && M->World->bDriving)); })
		.Clock_Lambda([this, Playing, M]
		{
			// The watch leaves the picture with the driver; captions and pause controls retain their own widgets.
			const FString Watch = Story.IsValid() && Playing() && !Modal.IsValid() && !(M->Evening && M->Evening->Commute()) ? Story->ClockText(false) : FString();
			// GEAR-FLICKER-20261108: close to something, the watch jumps for a moment
			return FText::FromString(M->IsFreeform() && M->Gear.IsValid() ? M->Gear->ClockSays(Watch) : Watch);
		})
		.ShowAim_Lambda([this, Playing, M] { return !Modal.IsValid() && Playing() && !(M->World && M->World->bDriving); });
	Viewport->AddViewportWidgetContent(Hud.ToSharedRef(), 20);
	S47Startup::Mark(TEXT("HUD:929 Viewport->AddViewportWidgetContent(Hud.ToSharedRef(), 20)")); // LAG-STARTUP-20261126 (log only)
	PC->bShowMouseCursor = false;
	S47Startup::Mark(TEXT("HUD:930 PC->bShowMouseCursor = false")); // LAG-STARTUP-20261126 (log only)
	FInputModeGameOnly Mode;
	S47Startup::Mark(TEXT("HUD:931 FInputModeGameOnly Mode")); // LAG-STARTUP-20261126 (log only)
	Mode.SetConsumeCaptureMouseDown(false);
	S47Startup::Mark(TEXT("HUD:932 Mode.SetConsumeCaptureMouseDown(false)")); // LAG-STARTUP-20261126 (log only)
	PC->SetInputMode(Mode);
	S47Startup::Mark(TEXT("HUD:933 PC->SetInputMode(Mode)")); // LAG-STARTUP-20261126 (log only)

	if (Story.IsValid())
	{
		Story->Bind(Saro.Get(), this, Audio);
		S47Startup::Mark(TEXT("HUD:937 Story->Bind(Saro.Get(), this, Audio)")); // LAG-STARTUP-20261126 (log only)
		if (Saro.IsValid())
		{
			TWeakObjectPtr<US47Audio> A = Audio;
			TWeakObjectPtr<AS47HUD> Self = this;
			Saro->OnMugShatter = [A, Self](const FVector& P) { if (A.IsValid()) A->Play(TEXT("ceramic"), 1.f, P + FVector(0, 0, 20)); };
		}
		Audio->StartRoomTone();
		S47Startup::Mark(TEXT("HUD:944 Audio->StartRoomTone()")); // LAG-STARTUP-20261126 (log only)
		Audio->StartNight(); // main.ts: the night outside (core/ambience.ts)
		S47Startup::Mark(TEXT("HUD:945 Audio->StartNight()")); // LAG-STARTUP-20261126 (log only)
		if (Saro.IsValid())
		{
			TWeakObjectPtr<US47Audio> A = Audio;
			// Doors.toggle: the latch, a creak, then the leaf meets the frame (the chapters that heard it went in G2-20261119)
			Saro->OnDoor = [A](const FString& Id, bool bOpen, const FVector& At, bool bHeavy)
			{
				if (!A.IsValid()) return;
				A->Play(TEXT("door_latch"), bHeavy ? 0.55f : 0.45f, At, bOpen ? 1.f : 0.85f);
				A->Play(FMath::FRand() < 0.5f ? TEXT("door_creak0") : TEXT("door_creak1"), bHeavy ? 0.16f : 0.12f, At, bHeavy ? 0.8f : 1.f);
				if (!bOpen) A->Play(bHeavy ? TEXT("door_heavy") : TEXT("door_light"), bHeavy ? 0.32f : 0.4f, At);
			};
		}
		// main.ts boot(): the title, or with a test flag straight into play (-S47Jump= or the night's start)
		M->Flow = NewObject<US47Flow>(M);
		S47Startup::Mark(TEXT("HUD:959 M->Flow = NewObjectUS47Flow>(M)")); // LAG-STARTUP-20261126 (log only)
		M->Flow->Init(M);
		S47Startup::Mark(TEXT("HUD:960 M->Flow->Init(M)")); // LAG-STARTUP-20261126 (log only)
		// the case board's layout goes with the case (Prologue.boardSave), and its threads save
		if (US47CaseBoard* CB = M->CaseBoard)
		{
			TWeakObjectPtr<US47CaseBoard> Wb = CB;
			M->Flow->SaveBoard = [Wb] { return Wb.IsValid() ? Wb->Save() : S47J::FObj(); };
			M->Flow->LoadBoard = [Wb](const S47J::FObj& O) { if (Wb.IsValid()) Wb->Load(O); };
			CB->OnSave = [M] { M->RequestAutosave(false); };
		}
		M->Flow->HaveCamera = [M] { return M->FieldCamera && M->FieldCamera->bHave; };
		S47Startup::Mark(TEXT("HUD:969 M->Flow->HaveCamera = M  return M->FieldCamera  M->FieldCamera->bHave ")); // LAG-STARTUP-20261126 (log only)
		// main.ts: the night's layer (the seen log, the curve, the night's events, the calls, the glimpses, the flashlight, the album)
		M->Night = NewObject<US47Night>(M); M->Night->Init(M);
		S47Startup::Mark(TEXT("HUD:971 M->Night = NewObjectUS47Night>(M) M->Night->Init(M)")); // LAG-STARTUP-20261126 (log only)
		{
			// main.ts nightEvents' radio hooks: the truck's radio and the bulletin on 1420
			FS47NightHooks& H = M->Night->Hooks;
			H.CarRadioOn = [M] { return M->CarRadio.IsValid() && M->CarRadio->bOn; };
			H.Radio1420 = [M] { if (!M->CarRadio.IsValid() || !M->Radio.IsValid() || !M->CarRadio->Live() || M->CarRadio->Station != TEXT("caliche")) return false; const TSharedPtr<FS47Station>* St = M->Radio->Stations.Find(TEXT("caliche")); return St && St->IsValid() && (*St)->Free(); };
			H.CarRadioDrift = [M](double Secs) { return M->CarRadio.IsValid() && M->CarRadio->Live() && M->CarRadio->Drift(Secs); };
			H.SetCarRadio = [M](const FString& St) { if (M->CarRadio.IsValid()) M->CarRadio->Set(true, St); };
			H.Bulletin = [M]() -> double
			{
				const TSharedPtr<FS47Station>* St = M->Radio.IsValid() ? M->Radio->Stations.Find(TEXT("caliche")) : nullptr;
				if (!St || !St->IsValid()) return 0;
				TArray<FS47RadioLine> Lines;
				for (const FS47BulletinLine& L : S47Bulletin()) { FS47RadioLine R; R.Text = L.Text; R.Who = L.Who; R.By = L.By; Lines.Add(R); }
				return (*St)->CutIn(Lines, M->Story ? M->Story->Clock() : 0);
			};
			H.BulletinProgress = [M]() -> TOptional<FS47ArchiveProgress>
			{
				const TSharedPtr<FS47Station>* St = M->Radio.IsValid() ? M->Radio->Stations.Find(TEXT("caliche")) : nullptr;
				return St && St->IsValid() ? (*St)->ArchiveStatus() : TOptional<FS47ArchiveProgress>();
			};
			H.BulletinHeard = [M]
			{
				return M->World && M->World->bDriving && M->CarRadio.IsValid() && M->CarRadio->Live() && M->CarRadio->Station == TEXT("caliche") && M->CarRadio->Power > 0.5
					&& FMath::Fmod(M->Story ? M->Story->Clock() : 0.0, 86400.0) < S47Radio::SIGN_OFF;
			};
		}
		// main.ts: the phones, the archive and the records (the archive's phone, the office's telephone, the roof, the field book, the looks)
		M->Phones = NewObject<US47Phones>(M); M->Phones->Init(M);
		S47Startup::Mark(TEXT("HUD:999 M->Phones = NewObjectUS47Phones>(M) M->Phones->Init(M)")); // LAG-STARTUP-20261126 (log only)
		// main.ts: SARO's own happenings (SARO dark, the array, the dishes that follow, the lights on B, the reels, the recording)
		M->SaroNight = NewObject<US47SaroNight>(M); M->SaroNight->Init(M);
		S47Startup::Mark(TEXT("HUD:1001 M->SaroNight = NewObjectUS47SaroNight>(M) M->SaroNight->Init(M)")); // LAG-STARTUP-20261126 (log only)
		if (US47Phones* Ph = M->Phones; Ph && M->SaroNight)
		{
			// main.ts: what SARO's own happenings and the archive's phone know of each other
			US47SaroNight* Sn = M->SaroNight;
			TWeakObjectPtr<US47SaroNight> Ws = Sn;
			TWeakObjectPtr<US47Phones> Wp = Ph;
			Sn->Zoom = [M] { return M->ZoomK; };
			Sn->TipMoving = [Wp] { return Wp.IsValid() && Wp->ArrayTip.IsValid() && Wp->ArrayTip->Moving(); };
			Sn->TipHolds = [Wp] { return Wp.IsValid() && Wp->ArrayTip.IsValid() && Wp->ArrayTip->Holds(); };
			Ph->Dark = [M] { return M->Story && M->Story->bDark; };                       // game.dark
			// cb.busy (core/cb.ts: the CB under the truck's dash, made with chapter four)
			Ph->CbBusy = [M] { return M->CB.IsValid() && M->CB->bBusy; };
			Sn->CbBusy = [M] { return M->CB.IsValid() && M->CB->bBusy; };
			Ph->DishRogue = [Ws](int32 I) { return Ws.IsValid() && Ws->Dishes.IsValid() && Ws->Dishes->Dishes.IsValidIndex(I) && Ws->Dishes->Dishes[I].bRogue; };
			Ph->DishBack = [Ws](int32 I) { return Ws.IsValid() && Ws->Dishes.IsValid() && Ws->Dishes->Dishes.IsValidIndex(I) && Ws->Dishes->Dishes[I].bBack; };
			// (the array tipped by the archive's phone blinks its red lamps as one: ext.dishArray.beaconPhase)
			Ph->DishArray = [Ws] { return Ws.IsValid() ? Ws->Dishes.Get() : nullptr; };
			Ph->Foretell = [Ws] { if (Ws.IsValid() && Ws->LineLights.IsValid()) Ws->LineLights->bAnyWay = true; }; // (pasture.now first: US47TownLayer::Init wraps it)
			// reel 047 on the processor's deck (story/reel047.ts as the archive's deck)
			Ph->Reel047.Playing = [Ws] { return Ws.IsValid() && Ws->Reel047.IsValid() && Ws->Reel047->bPlaying; };
			Ph->Reel047.Finished = [Ws] { return Ws.IsValid() && Ws->Reel047.IsValid() && Ws->Reel047->bFinished; };
			Ph->Reel047.Update = [Ws](double Dt) { if (Ws.IsValid() && Ws->Reel047.IsValid()) Ws->Reel047->Update(Dt); };
			Ph->Reel047.Play = [Ws](TFunction<void(const FString&)> Cue) { if (Ws.IsValid() && Ws->Reel047.IsValid()) Ws->Reel047->Play([Cue](const FS47ReelCue& C) { if (Cue) Cue(C.Kind); }); };
			Ph->Reel047.Reset = [Ws] { if (Ws.IsValid() && Ws->Reel047.IsValid()) Ws->Reel047->Reset(); };
		}
		// main.ts: the time away and the trucks (the abduction, taken in the truck, the truck on B, the lost nights, the third one, the star hole)
		M->Away = NewObject<US47Away>(M); M->Away->Init(M);
		S47Startup::Mark(TEXT("HUD:1028 M->Away = NewObjectUS47Away>(M) M->Away->Init(M)")); // LAG-STARTUP-20261126 (log only)
		{
			// main.ts: the time away and what hangs on it (SARO's dishes that follow, the station taken in
			// chapter three, the third one on film, the archive's count)
			US47Away* Aw = M->Away;
			TWeakObjectPtr<US47Away> Wa = Aw;
			if (US47SaroNight* Sn = M->SaroNight)
			{
				FS47AbductView& V = Sn->Abduct;
				V.Stage = [Wa] { return Wa.IsValid() && Wa->Abduction.IsValid() ? Wa->Abduction->Stage : FString(TEXT("calm")); };
				V.Warn = [Wa]() -> TOptional<FS47FollowIn::FWarn>
				{
					if (!Wa.IsValid() || !Wa->Abduction.IsValid()) return {};
					const auto W = Wa->Abduction->Warn();
					if (!W) return {};
					FS47FollowIn::FWarn F; F.T = W->T; F.Len = W->Len;
					return F;
				};
				V.BackAt = [Wa] { return Wa.IsValid() && Wa->Abduction.IsValid() ? Wa->Abduction->BackAt : TOptional<FVector>(); };
				V.Last = [Wa] { return Wa.IsValid() && Wa->Abduction.IsValid() ? Wa->Abduction->Data.Last : -1e9; };
				V.Over = [Wa] { return Wa.IsValid() && Wa->Abduction.IsValid() && !Wa->Abduction->OverPhase().IsEmpty(); };
				V.GetDishes = [Wa] { return Wa.IsValid() && Wa->Abduction.IsValid() ? FS47DishesSave::Copy(Wa->Abduction->Data.Dishes) : TOptional<FS47DishesSave>(); };
				V.SetDishes = [Wa](const FS47DishesSave& D) { if (Wa.IsValid() && Wa->Abduction.IsValid()) Wa->Abduction->Data.Dishes = D.ToJson(); };
				V.ClearDishes = [Wa] { if (Wa.IsValid() && Wa->Abduction.IsValid()) Wa->Abduction->Data.Dishes.Reset(); };
				// the corner clock in seconds: abduction.warnClock ?? saroDark.clockShow ?? archive.clockShow ?? ch6.clockShow
				Sn->ClockBefore = [Wa]
				{
					if (!Wa.IsValid() || !Wa->Abduction.IsValid()) return FString();
					const auto Wc = Wa->Abduction->WarnClock();
					return Wc ? Wc->Hm + TEXT(":") + Wc->Ss : FString();
				};
				TWeakObjectPtr<US47Phones> Wp = M->Phones;
				Sn->ClockAfter = [Wp]
				{
					if (Wp.IsValid() && Wp->Archive.IsValid() && Wp->Archive->ClockShow) return Wp->Archive->ClockShow->Hm + TEXT(":") + Wp->Archive->ClockShow->Ss;
					return FString();
				};
				// the recording's walk (story/recording.ts): recs: () => abduction.recordings(),
				// hold: (n, h) => abduction.holdRecord(n, h); the figures are the time away's own
				V.Recordings = [Wa] { return Wa.IsValid() && Wa->Abduction.IsValid() ? Wa->Abduction->Recordings() : TArray<TSharedPtr<FS47Rec>>(); };
				V.HoldRecord = [Wa](int32 N, bool bHeld) { if (Wa.IsValid() && Wa->Abduction.IsValid()) Wa->Abduction->HoldRecord(N, bHeld); };
				// (recWalk.reset() when Missing time is turned off while it walks)
				TWeakObjectPtr<US47SaroNight> Ws = Sn;
				Aw->RecWalkReset = [Ws] { if (Ws.IsValid() && Ws->RecWalk.IsValid()) Ws->RecWalk->Reset(); };
				// arrayBack.update before ab.update (the time away may not begin while the array is on the schedule)
				Aw->BeforeAbduction = [Ws](double Dt, bool bModal) { if (Ws.IsValid()) Ws->StepArray(Dt, bModal); };
				// the lost nights play Earl's reel on SARO's deck (main.ts new LostNights({ tape: reelTape }): core/reelTape.ts)
				Aw->ReelTape.Busy = [Ws] { return Ws.IsValid() && Ws->ReelTape.IsValid() && Ws->ReelTape->bBusy; };
				Aw->ReelTape.Play = [Ws](TFunction<void(const FS47LostTape::FCue&)> Cue, TFunction<void(bool)> Done)
				{
					if (!Ws.IsValid() || !Ws->ReelTape.IsValid()) { if (Done) Done(false); return; }
					Ws->ReelTape->Play([Cue](const FS47TapeCue& C)
					{
						if (!Cue) return;
						FS47LostTape::FCue X; X.Kind = C.Kind; X.Text = C.Text; X.I = C.I;
						Cue(X);
					}, MoveTemp(Done));
				};
				Aw->ReelTape.Stop = [Ws] { if (Ws.IsValid() && Ws->ReelTape.IsValid()) Ws->ReelTape->Stop(); };
			}
			if (M->Phones) M->Phones->AbductionCount = [Wa] { return Wa.IsValid() && Wa->Abduction.IsValid() ? Wa->Abduction->Data.Count : 0; };
		}
		M->TownLayer = NewObject<US47TownLayer>(M); M->TownLayer->Init(M);
		S47Startup::Mark(TEXT("HUD:1090 M->TownLayer = NewObjectUS47TownLayer>(M) M->TownLayer->Init(M)")); // LAG-STARTUP-20261126 (log only)
		if (US47TownLayer* Tl = M->TownLayer)
		{
			// main.ts: what the town and the time away know of each other (Earl's reel is the lost nights';
			// the woman and the smoker are among people; the other voices hush for the reel)
			TWeakObjectPtr<US47TownLayer> Wt = Tl;
			if (US47Away* Aw = M->Away)
			{
				TWeakObjectPtr<US47Away> Wa = Aw;
				Aw->TownWomanIn = [Wt] { return Wt.IsValid() && Wt->Town.IsValid() && Wt->Town->bWomanIn; };
				Aw->TownSmokerIn = [Wt] { return Wt.IsValid() && Wt->Town.IsValid() && Wt->Town->bSmokerIn; };
				Aw->HushVoices = [Wt, M] { if (Wt.IsValid() && Wt->Caliche.IsValid()) Wt->Caliche->StopSpeech(); if (M->UI) M->UI->StopSpeech(); if (M->CB) M->CB->Stop(); };
				if (Tl->Caliche.IsValid())
				{
					FS47Caliche::FReel& R = Tl->Caliche->Reel;
					R.Ready = [Wa] { return Wa.IsValid() && Wa->LostNights.IsValid() && Wa->LostNights->ReelReady(); };
					R.Play = [Wa](TFunction<void(const TArray<FS47TalkLine>&)> Lines, TFunction<void(bool)> Done)
					{
						if (!Wa.IsValid() || !Wa->LostNights.IsValid()) { if (Done) Done(false); return; }
						Wa->LostNights->PlayReel([Lines](const TArray<FS47LostLine>& L)
						{
							TArray<FS47TalkLine> Out;
							for (const FS47LostLine& X : L) Out.Add(FS47TalkLine{ X.Key, X.Value });
							if (Lines) Lines(Out);
						}, Done);
					};
					R.Stop = [Wa] { if (Wa.IsValid() && Wa->LostNights.IsValid()) Wa->LostNights->StopReel(); };
				}
			}
		}
		// main.ts: the world's own life (the sky, the glows, the ground cover, the air, the night's life, the windows, Ultra's lamps)
		M->Life = NewObject<US47WorldLife>(M); M->Life->Init(M);
		S47Startup::Mark(TEXT("HUD:1121 M->Life = NewObjectUS47WorldLife>(M) M->Life->Init(M)")); // LAG-STARTUP-20261126 (log only)
		{
			// main.ts: world.lifeQuiet, saroDark.adapt in the room's hemisphere light, morning.busy
			US47WorldLife::FHooks& H = M->Life->Hooks;
			H.LifeQuiet = [M]
			{
				if (M->Mode != US47Main::EMode::Play || (M->Story && M->Story->IsCinematic())) return true;
				if (M->TownLayer && M->TownLayer->Roadside.IsValid() && M->TownLayer->Roadside->bSilent) return true;
				if (M->Night && M->Night->Glimpses.IsValid() && !M->Night->Glimpses->Up.IsEmpty()) return true;
				if (M->TownLayer && M->TownLayer->TownEvents.IsValid() && M->TownLayer->TownEvents->Now != TEXT("none")) return true;
				return M->Night && M->Night->Curve.IsValid() && M->Night->Curve->Phase == TEXT("peak") && !M->Night->Curve->bFree;
			};
			H.SaroDarkAdapt = [M] { return M->SaroNight && M->SaroNight->Dark.IsValid() ? M->SaroNight->Dark->Adapt : 1.0; };
			H.MorningBusy = [M] { return M->TownLayer && M->TownLayer->Morning.IsValid() && M->TownLayer->Morning->Busy(); };
			// game.ch6.skyLift, game.ch6.sunElev (chapter six puts them on the world: AS47Web's overrides)
			H.SkyLift = [M] { return M->Web ? M->Web->DawnLift() : TOptional<double>(); };
			H.SunElev = [M] { return M->Web ? M->Web->SunElevation() : TOptional<double>(); };
		}
		// main.ts musicHeld: the music held while the recording walks, the face's quiet, the steps on the
		// roof, Earl's reel, SARO dark, the office's telephone, the archive's phone and the array put back
		// (the roadside, the television, the ninth, the morning, the time away and the truck on B are set
		// by their layers)
		if (M->Score.IsValid() && M->Night)
		{
			FS47Score::FHeldHooks& Hd = M->Score->Held;
			const FS47NightHooks& H = M->Night->Hooks;
			Hd.RecWalkBusy = H.RecWalkBusy;
			Hd.FaceQuiet = [M] { return M->Night ? M->Night->FaceQuiet : 0.0; };
			Hd.RoofStepsBusy = H.RoofStepsBusy; Hd.ReelTapeBusy = H.ReelTapeBusy; Hd.SaroDarkBusy = H.SaroDarkBusy;
			Hd.OfficePhoneBusy = H.OfficePhoneBusy; Hd.ArchiveBusy = H.ArchiveBusy; Hd.ArrayBackBusy = H.ArrayBackBusy;
		}
		M->Evening = MakeShared<FS47Evening>(M);
		S47Startup::Mark(TEXT("HUD:1152 M->Evening = MakeSharedFS47Evening>(M)")); // LAG-STARTUP-20261126 (log only)
		M->SkyVisitors = MakeShared<FS47SkyVisitors>(M);
		S47Startup::Mark(TEXT("HUD:1153 M->SkyVisitors = MakeSharedFS47SkyVisitors>(M)")); // LAG-STARTUP-20261126 (log only)
		M->Office = MakeShared<FS47Office>(M);
		S47Startup::Mark(TEXT("HUD:1154 M->Office = MakeSharedFS47Office>(M)")); // LAG-STARTUP-20261126 (log only)
		M->RoomLights = MakeShared<FS47RoomLights>(M);
		S47Startup::Mark(TEXT("HUD:1155 M->RoomLights = MakeSharedFS47RoomLights>(M)")); // LAG-STARTUP-20261126 (log only)
		M->Office->Init();
		if (!M->Office->Ready() && !FS47Office::CheckDeskStartup(M->Web, true))
		{
			SetActorTickEnabled(false);
			return; // Do not boot, select a save or step a half-built room.
		}
		S47Startup::Mark(TEXT("HUD:1156 M->Office->Init()")); // LAG-STARTUP-20261126 (log only)
		M->EastWing = MakeShared<FS47EastWing>(M);
		S47Startup::Mark(TEXT("HUD:1157 M->EastWing = MakeSharedFS47EastWing>(M)")); // LAG-STARTUP-20261126 (log only)
		M->EastWing->Init();
		S47Startup::Mark(TEXT("HUD:1158 M->EastWing->Init()")); // LAG-STARTUP-20261126 (log only)
		M->Substation = MakeShared<FS47Substation>(M);
		S47Startup::Mark(TEXT("HUD:1159 M->Substation = MakeSharedFS47Substation>(M)")); // LAG-STARTUP-20261126 (log only)
		M->Substation->Begin();
		S47Startup::Mark(TEXT("HUD:1160 M->Substation->Begin()")); // LAG-STARTUP-20261126 (log only)
		M->GraphicsTest = MakeShared<FS47GraphicsTest>(M);
		S47Startup::Mark(TEXT("HUD:1161 M->GraphicsTest = MakeSharedFS47GraphicsTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->Freeform = MakeShared<FS47FreeformSession>(M);
		S47Startup::Mark(TEXT("HUD:1162 M->Freeform = MakeSharedFS47FreeformSession>(M)")); // LAG-STARTUP-20261126 (log only)
		M->HighwayUfo = MakeShared<FS47HighwayUfo>(M);
		S47Startup::Mark(TEXT("HUD:1163 M->HighwayUfo = MakeSharedFS47HighwayUfo>(M)")); // LAG-STARTUP-20261126 (log only)
		M->HighwayUfoTest = MakeShared<FS47HighwayUfoTest>(M);
		S47Startup::Mark(TEXT("HUD:1164 M->HighwayUfoTest = MakeSharedFS47HighwayUfoTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->GradeTest = MakeShared<FS47GradeTest>(M); // SCEN-GRADE-20261122
		S47Startup::Mark(TEXT("HUD:1165 M->GradeTest = MakeSharedFS47GradeTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->CattleGuardTest = MakeShared<FS47CattleGuardTest>(M);
		S47Startup::Mark(TEXT("HUD:1166 M->CattleGuardTest = MakeSharedFS47CattleGuardTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->PumpTest = MakeShared<FS47PumpTest>(M); // SCEN-PUMP-20261122
		S47Startup::Mark(TEXT("HUD:1167 M->PumpTest = MakeSharedFS47PumpTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->ArroyoTest = MakeShared<FS47ArroyoTest>(M); // SCEN-ARROYO-20261121
		S47Startup::Mark(TEXT("HUD:1168 M->ArroyoTest = MakeSharedFS47ArroyoTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->CairnTest = MakeShared<FS47CairnTest>(M);
		S47Startup::Mark(TEXT("HUD:1169 M->CairnTest = MakeSharedFS47CairnTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->SchoolYardTest = MakeShared<FS47SchoolYardTest>(M); // SCEN-SCHOOLYARD-20261121
		M->AlienDoorTest = MakeShared<FS47AlienDoorTest>(M); // PLAY-31-19
		S47Startup::Mark(TEXT("HUD:1170 M->SchoolYardTest = MakeSharedFS47SchoolYardTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->M1ViewTest = MakeShared<FS47M1ViewTest>(M);
		S47Startup::Mark(TEXT("HUD:1171 M->M1ViewTest = MakeSharedFS47M1ViewTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->ShadowManTest = MakeShared<FS47ShadowManTest>(M); // SCEN-SHADOWMAN-20261121
		S47Startup::Mark(TEXT("HUD:1172 M->ShadowManTest = MakeSharedFS47ShadowManTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->HaulroadTest = MakeShared<FS47HaulroadTest>(M); // SCEN-HAULROAD-20261122
		S47Startup::Mark(TEXT("HUD:1173 M->HaulroadTest = MakeSharedFS47HaulroadTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->WaterTankTest = MakeShared<FS47WaterTankTest>(M); // SCEN-WATERTANK-20261121
		S47Startup::Mark(TEXT("HUD:1174 M->WaterTankTest = MakeSharedFS47WaterTankTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->ExposedTest = MakeShared<FS47ExposedTest>(M); // SCEN-CE5-20261121
		S47Startup::Mark(TEXT("HUD:1175 M->ExposedTest = MakeSharedFS47ExposedTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->RedHillTest = MakeShared<FS47RedHillTest>(M); // SCEN-REDHILL-20261122
		S47Startup::Mark(TEXT("HUD:1176 M->RedHillTest = MakeSharedFS47RedHillTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->UfoVisualTest = MakeShared<FS47UfoVisualTest>(M);
		S47ReadableFar::StartShot(M); // READABLE-FAR-20261127: only with -S47ReadableFarShot=<dir>
		S47CraftBody::StartLineup(M); // UFO-BODIES-20261203: only with -S47CraftLineup=<dir>
		S47Startup::Mark(TEXT("HUD:1177 M->UfoVisualTest = MakeSharedFS47UfoVisualTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->ArrayOrbsTest = MakeShared<FS47ArrayOrbsTest>(M);
		S47Startup::Mark(TEXT("HUD:1178 M->ArrayOrbsTest = MakeSharedFS47ArrayOrbsTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->SiegeTest = MakeShared<FS47SiegeTest>(M); // SCEN-SIEGE-20261122
		S47Startup::Mark(TEXT("HUD:1179 M->SiegeTest = MakeSharedFS47SiegeTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->FreeformInWorldTest = MakeShared<FS47FreeformInWorldTest>(M);
		S47Startup::Mark(TEXT("HUD:1180 M->FreeformInWorldTest = MakeSharedFS47FreeformInWorldTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->FreeformTest = MakeShared<FS47FreeformTest>(M);
		S47Startup::Mark(TEXT("HUD:1181 M->FreeformTest = MakeSharedFS47FreeformTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->FreeformJourneyTest = MakeShared<FS47FreeformJourneyTest>(M);
		S47Startup::Mark(TEXT("HUD:1182 M->FreeformJourneyTest = MakeSharedFS47FreeformJourneyTest>(M)")); // LAG-STARTUP-20261126 (log only)
		M->Flow->Boot();
		S47Startup::Mark(TEXT("HUD:1183 M->Flow->Boot()")); // LAG-STARTUP-20261126 (log only)
		FString FaceAt;
		S47Startup::Mark(TEXT("HUD:1184 FString FaceAt")); // LAG-STARTUP-20261126 (log only)
		if (FParse::Value(FCommandLine::Get(), TEXT("S47Face="), FaceAt)) Face(FaceAt);
		S47Startup::Mark(TEXT("HUD:1185 if (FParse::Value(FCommandLine::Get(), TEXT(), FaceAt)) Face(FaceAt)")); // LAG-STARTUP-20261126 (log only)
	}
// Slate writes linear colour; the sRGB CRT target encodes it once.
	Renderer = new FWidgetRenderer(false);
	S47Startup::Mark(TEXT("HUD:1188 Renderer = new FWidgetRenderer(false)")); // LAG-STARTUP-20261126 (log only)
	const SS47Crt::EKind Kinds[4] = { SS47Crt::EKind::Status, SS47Crt::EKind::Spectrum, SS47Crt::EKind::Tracking, SS47Crt::EKind::Ops };
	S47Startup::Mark(TEXT("HUD:1189 const SS47Crt::EKind Kinds4 =  SS47Crt::EKind::Status, SS47Crt::EKind:")); // LAG-STARTUP-20261126 (log only)
	for (int32 i = 0; i < 4; ++i) Crts[i] = SNew(SS47Crt).Kind(Kinds[i]).Story(Story.Get()).Saro(Saro.Get());
	S47Startup::Mark(TEXT("HUD:1190 for (int32 i = 0 i  4 i) Crtsi = SNew(SS47Crt).Kind(Kindsi).Story(Stor")); // LAG-STARTUP-20261126 (log only)
	// Create the runtime-only sky/materials and actually render the CRT targets before waiting.
	M->Step(0);
	S47Startup::Mark(TEXT("HUD:1192 M->Step(0)")); // LAG-STARTUP-20261126 (log only)
	DrawCrts(0.1f);
	S47Startup::Mark(TEXT("HUD:1193 DrawCrts(0.1f)")); // LAG-STARTUP-20261126 (log only)
	TWeakObjectPtr<AS47HUD> StartupSelf = this;
	S47Startup::Mark(TEXT("HUD:1194 TWeakObjectPtrAS47HUD> StartupSelf = this")); // LAG-STARTUP-20261126 (log only)
	S47Startup::Prepare(PC, M, [StartupSelf] { if (StartupSelf.IsValid()) StartupSelf->StartTests(); });
	S47Startup::Mark(TEXT("HUD:1195 S47Startup::Prepare(PC, M, StartupSelf  if (StartupSelf.IsValid()) Sta")); // LAG-STARTUP-20261126 (log only)
}

void AS47HUD::StartTests()
{
	if (FString DumpDir; FParse::Value(FCommandLine::Get(), TEXT("S47DumpWorldSnapshot="), DumpDir) && !DumpDir.IsEmpty())
	{
		TWeakObjectPtr<AS47HUD> Self = this;
		const double WaitUntil = FPlatformTime::Seconds() + 1.5;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self, DumpDir, WaitUntil](float)
		{
			if (!Self.IsValid()) return false;
			if (FPlatformTime::Seconds() < WaitUntil) return true;
			US47Main* M = US47Main::Get(Self.Get());
			if (!M || !M->Web || !M->Web->IsLoaded()) return true;
			S47FreeformTerrain::Reconcile(M);
			const bool bOk = S47WorldSnapshot::Dump(M, DumpDir);
			if (bOk) FPlatformMisc::RequestExit(false, TEXT("S47DumpWorldSnapshot"));
			else FPlatformMisc::RequestExitWithStatus(false, 1);
			return false;
		}), 0.25f);
		return;
	}
	S47CaptureSoundTest::Start(US47Main::Get(this));
	S47MenuPointerTest::Start(US47Main::Get(this));
	S47ReactiveLightTest::Start(US47Main::Get(this));
	S47CreaturePreview::Start(US47Main::Get(this));
	S47RoswellAIProbe::Start(US47Main::Get(this));
	FS47EastWingAiTest::Start(US47Main::Get(this));
	S47NormalJourney::Start(US47Main::Get(this));
	if (FParse::Param(FCommandLine::Get(), TEXT("S47SmokeTest")))
	{
		float Seconds = 3.f;
		FParse::Value(FCommandLine::Get(), TEXT("S47Seconds="), Seconds);
		// (on the core ticker, not the world's timers: those stand still while the pause menu holds the game)
		TWeakObjectPtr<AS47HUD> Self = this;
		FString Shot;
		FParse::Value(FCommandLine::Get(), TEXT("S47Shot="), Shot);
		// (a long frame, a picture painted on the CPU, can bring the shot and the end into one frame:
		// the end waits for the shot's file, up to ten seconds more)
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self, Shot](float)
		{
			TSharedRef<int32> Waits = MakeShared<int32>(0);
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self, Shot, Waits](float)
			{
				if (!Self.IsValid()) return false;
				if (!Shot.IsEmpty() && !IFileManager::Get().FileExists(*Shot) && ++*Waits <= 20) return true;
				Self->FinishSmokeTest();
				return false;
			}), 0.5f);
			return false;
		}), FMath::Max(0.f, Seconds - 0.5f));
		if (!Shot.IsEmpty())
		{
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Shot](float) { FScreenshotRequest::RequestScreenshot(Shot, true, false); return false; }), FMath::Max(0.5f, Seconds - 1.f));
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("S47Use")))
		{
			FTimerHandle UseTimer;
			GetWorldTimerManager().SetTimer(UseTimer, [this] { if (Walker.IsValid() && !Walker->FocusedId().IsEmpty()) Use(Walker->FocusedId()); else UE_LOG(LogS47HUD, Warning, TEXT("S47: nothing to use in front of the player")); }, 2.5f, false);
		}
		FString View;
		if (FParse::Value(FCommandLine::Get(), TEXT("S47Open="), View))
		{
			// -S47Press=Down,Enter: then the keys, as from the keyboard (S47Keys::TestPresses), from the
			// moment the view is open (a slow first frame must not send them before it)
			FString Press;
			FParse::Value(FCommandLine::Get(), TEXT("S47Press="), Press, false);
			FTimerHandle OpenTimer;
			GetWorldTimerManager().SetTimer(OpenTimer, [this, View, Press]
			{
				OpenView(View);
				if (!Press.IsEmpty()) FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Press](float) { S47Keys::TestPresses(Press, 0.5f); return false; }), 0.6f);
			}, 2.0f, false);
		}
	}
}

void AS47HUD::OpenView(const FString& View)
{
	if (View == TEXT("notebook")) OpenNotebook();
	else if (View == TEXT("console")) { if (Story.IsValid()) { Story->bConsoleOpen = true; } OpenConsole(); }
	else if (View == TEXT("ops")) OpenOps();
	else if (View == TEXT("log")) ShowDocument(S47Docs::ShiftLog(), [] {});
	else if (View.StartsWith(TEXT("doc:")) && Story.IsValid()) { for (const FS47Doc& D : Story->Docs()) if (D.Id == View.Mid(4)) { ShowDocument(D, [] {}); break; } } // a paper the story holds, by its id
	else if (View == TEXT("board")) { if (US47Main* M = US47Main::Get(this); M && M->CaseBoard) M->CaseBoard->Open(); }
	else if (View == TEXT("pause")) { if (US47Main* M = US47Main::Get(this); M && M->Flow) M->Flow->OpenPause(); }
	else if (View == TEXT("saves")) { if (US47Main* M = US47Main::Get(this); M && M->Flow) M->Flow->OpenTestView(TEXT("load")); } // SAVE-VHS-20261122: the tape rack (-S47SaveMenuSample fills it)
	else if (US47Main* M = US47Main::Get(this); M && M->Flow) M->Flow->OpenTestView(View);
	UE_LOG(LogS47HUD, Display, TEXT("S47: opened %s"), *View);
}

bool AS47HUD::UseOnce(const FString& Target)
{
	// USE-ONCE-20261124 (S47Keys::FUseGate): false when this use is a second of the same target inside the debounce window
	double Gap = 0;
	if (S47Keys::UseGate().Pass(Target, FPlatformTime::Seconds(), S47Keys::UseDebounce(), &Gap)) return true;
	UseSwallowed(Target, Gap);
	return false;
}
void AS47HUD::UseSwallowed(const FString& Target, double Gap)
{
	UE_LOG(LogS47HUD, Display, TEXT("S47: use swallowed: %s again after %.0f ms (s47.input.UseDebounce %.0f ms; one press, one use)"), *Target, Gap * 1000, S47Keys::UseDebounce() * 1000);
	if (US47Main* M = US47Main::Get(this)) S47PlayLog::Note(M, TEXT("USE(swallowed)"), FString::Printf(TEXT("%s again after %.0f ms"), *Target, Gap * 1000));
}
void AS47HUD::Use(const FString& Id)
{
	if (Modal.IsValid()) return;
	if (US47Main* M = US47Main::Get(this); M && M->Midnight)
	{
		const TSharedPtr<FS47MidnightShift> Shift = M->Midnight;
		Shift->Use();
		return;
	}
	UE_LOG(LogS47HUD, Display, TEXT("S47: used %s"), *Id);
	S47PlayLog::Use(US47Main::Get(this), Id); // PLAYLOG-20261115
	if (US47Main* M = US47Main::Get(this); M && M->Inter) { if (!(M->IsFreeform() && M->Freeform && M->Freeform->Use(Id)) && !(M->Evening && M->Evening->Use(Id))) M->Inter->UseId(Id); }
	else if (Story.IsValid()) Story->Use(Id);
}

// ---------- the story's requests ----------

void AS47HUD::Toast(const FString& Text, float Secs)
{
	if (Hud.IsValid()) Hud->Toast(Text, Secs);
}

static bool S47HudCursorWarpIsWrong()
{
#if PLATFORM_LINUX
	return FLinuxPlatformApplicationMisc::IsUsingWayland();
#else
	return false;
#endif
}

void AS47HUD::SetModal(TSharedPtr<SWidget> Widget, TFunction<void()> OnClosed)
{
	UGameViewportClient* Viewport = GEngine ? GEngine->GameViewport : nullptr;
	APlayerController* PC = GetOwningPlayerController();
	if (!Viewport || !PC) return;
	// OPS-READ-20261117: a panel other than a paper takes the screen under a paper away first
	if (Under.Holds() && !bPaperOpening) DropUnder();
	// A dialogue line replaced by the next one closes and reopens the panel. Keep the pointer where
	// the player left it instead of where the brief game-mode capture parked it (FIX-06).
	const bool bSwap = Modal.IsValid();
	const bool bReopen = !bSwap && LastModalClosedAt > 0 && FPlatformTime::Seconds() - LastModalClosedAt < .75;
	const FVector2D KeepCursor = LastModalCursor;
	// A panel rebuilt by its own button never leaves menu input, so the pointer has nothing to recover from.
	bSwappingModal = bSwap;
	CloseModal();
	bSwappingModal = false;
	Modal = Widget;
	ModalClosed = MoveTemp(OnClosed);
	Viewport->AddViewportWidgetContent(Widget.ToSharedRef(), 30);
	TSharedPtr<SWidget> ModalKeys;
	if (FSlateApplication::IsInitialized())
	{
		// PT159-INPUT-20261121 (playtest of 0.9.159: a panel's keys did nothing and a click on it was lost): the pointer the walk held
		// is let go now (the input mode below lets go of it only at the end of the frame), and the keys go to what takes them: the
		// modal itself (a screen, a menu, a Kit panel, which hands them to its default key) or else its first key (S47Kit::FocusTargetIn).
		// Before, a modal that takes no keys left them on the game's viewport, where a UI-only modal ignores them.
		if (!bSwap) FSlateApplication::Get().ReleaseAllPointerCapture();
		const TSharedRef<SWidget> Keys = S47Kit::FocusTargetIn(Widget.ToSharedRef());
		FSlateApplication::Get().SetAllUserFocus(Keys, Keys == Widget ? EFocusCause::SetDirectly : EFocusCause::Navigation);
		// PLAYLOG-20261124 ("InputMode:UIOnly - Attempting to focus Non-Focusable widget SS47KitShell", 5x in Tom's play): a Kit shell
		// hands the keys on to its default key as it takes them, and from then on is not focusable itself (SupportsKeyboardFocus is
		// false while a key in it has them), so the UI mode below must name the key that has them now, not the shell
		ModalKeys = Keys->SupportsKeyboardFocus() ? Keys : S47Kit::FocusTargetIn(Widget.ToSharedRef());
	}
	PC->bShowMouseCursor = true;
	// PT160 (playtest d160: pause -> LOAD -> Esc back to the pause menu, whose keys then did nothing): a modal opened from the close of
	// the one before (CloseModal's callback: the case menu's BACK reopening the pause menu) comes after CloseModal's FInputModeGameOnly,
	// which queued the keyboard's focus for the game's viewport at the end of the frame. The UI mode names the modal's key target, so
	// the focus queued last is the modal's.
	FInputModeUIOnly UiMode;
	if (ModalKeys.IsValid() && ModalKeys->SupportsKeyboardFocus()) UiMode.SetWidgetToFocus(ModalKeys);
	PC->SetInputMode(UiMode);
	// Wayland hides the window position, so the engine's warp lands up to one monitor to the right.
	if (bReopen && !S47HudCursorWarpIsWrong() && FSlateApplication::IsInitialized()) FSlateApplication::Get().SetCursorPos(KeepCursor);
	if (Walker.IsValid()) Walker->SetActive(false);
	if (Story.IsValid()) Story->SetPaused(true);
}

void AS47HUD::CloseModal()
{
	UGameViewportClient* Viewport = GEngine ? GEngine->GameViewport : nullptr;
	APlayerController* PC = GetOwningPlayerController();
	if (!Modal.IsValid() || !Viewport || !PC) return;
	if (FSlateApplication::IsInitialized()) LastModalCursor = FSlateApplication::Get().GetCursorPos();
	LastModalClosedAt = FPlatformTime::Seconds();
	Viewport->RemoveViewportWidgetContent(Modal.ToSharedRef());
	Modal.Reset();
	const bool bDown = bPaperDown;
	bPaperDown = false;
	// OPS-READ-20261117: a paper put down by itself goes back to the screen it was read from, on its page and scroll; the input stays
	// the menus' with the pointer shown, the walker held and the night paused. The keys go to the screen on the next tick, so the
	// character of the key that put the paper down (E) is not typed on the screen.
	const FS47ScreenUnder::EClose After = FS47ScreenUnder::OnClose(bSwappingModal, bDown, Under.Holds());
	if (After == FS47ScreenUnder::EClose::BackToScreen)
	{
		TFunction<void()> PaperFn = MoveTemp(ModalClosed);
		ModalClosed = nullptr;
		Under.Restore(Modal, ModalClosed);
		PC->bShowMouseCursor = true;
		PC->SetInputMode(FInputModeUIOnly());
		const TWeakObjectPtr<AS47HUD> Self = this;
		const TWeakPtr<SWidget> Back = Modal;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self, Back](float)
		{
			const TSharedPtr<SWidget> W = Back.Pin();
			if (Self.IsValid() && W.IsValid() && Self->Modal == W && FSlateApplication::IsInitialized()) FSlateApplication::Get().SetAllUserFocus(W, EFocusCause::SetDirectly);
			return false;
		}), 0.f);
		UE_LOG(LogS47HUD, Display, TEXT("S47: paper put down, back on the screen"));
		if (PaperFn) PaperFn();
		return;
	}
	// any other close of a paper over a screen closes the screen too (back in the room, as before)
	TFunction<void()> UnderFn;
	if (After == FS47ScreenUnder::EClose::ScreenToo)
	{
		TSharedPtr<SWidget> Gone;
		UnderFn = Under.Drop(Gone);
		if (Gone.IsValid()) Viewport->RemoveViewportWidgetContent(Gone.ToSharedRef());
	}
	if (!bSwappingModal)
	{
		FInputModeGameOnly Mode;
		Mode.SetConsumeCaptureMouseDown(false);
		PC->SetInputMode(Mode);
		PC->bShowMouseCursor = false;
	}
	const US47Main* Mn = US47Main::Get(this);
	if (Walker.IsValid() && !bEnded && (!Mn || (Mn->Mode == US47Main::EMode::Play && !(Mn->Evening && Mn->Evening->MealBusy())))) Walker->SetActive(true);
	if (Story.IsValid()) Story->SetPaused(false);
	TFunction<void()> Fn = MoveTemp(ModalClosed);
	ModalClosed = nullptr;
	if (UnderFn) UnderFn();
	if (Fn) Fn();
}

void AS47HUD::DropUnder()
{
	TSharedPtr<SWidget> Gone;
	TFunction<void()> Fn = Under.Drop(Gone);
	if (Gone.IsValid() && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(Gone.ToSharedRef());
	if (Fn) Fn();
}

bool FS47ScreenUnder::IsScreen(const TSharedPtr<SWidget>& W) { return W.IsValid() && W->GetType() == FName(TEXT("SS47ScreenView")); }

bool FS47ScreenUnder::Park(TSharedPtr<SWidget>& Modal, TFunction<void()>& ModalClosed)
{
	if (Holds() || !IsScreen(Modal)) return false;
	Screen = MoveTemp(Modal);
	Modal.Reset();
	Closed = MoveTemp(ModalClosed);
	ModalClosed = nullptr;
	// under the paper it takes no clicks (a click off its glass would step back from it), no keys, and lets go of the pointer
	Screen->SetVisibility(EVisibility::HitTestInvisible);
	StaticCastSharedPtr<SS47ScreenView>(Screen)->SetParked(true);
	return true;
}

bool FS47ScreenUnder::Restore(TSharedPtr<SWidget>& Modal, TFunction<void()>& ModalClosed)
{
	if (!Holds()) return false;
	Screen->SetVisibility(EVisibility::Visible);
	StaticCastSharedPtr<SS47ScreenView>(Screen)->SetParked(false);
	Modal = MoveTemp(Screen);
	Screen.Reset();
	ModalClosed = MoveTemp(Closed);
	Closed = nullptr;
	return true;
}

TFunction<void()> FS47ScreenUnder::Drop(TSharedPtr<SWidget>& Removed)
{
	Removed = MoveTemp(Screen);
	Screen.Reset();
	TFunction<void()> Fn = MoveTemp(Closed);
	Closed = nullptr;
	return Fn;
}

bool FS47ScreenUnder::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const TCHAR* Name) { Lines.Add(FString(bPass ? TEXT("ok  screen under paper: ") : TEXT("FAIL screen under paper: ")) + Name); bOk &= bPass; };
	int32 ScreenClosed = 0, Left = 0;
	FS47Doc D; D.Kind = TEXT("typed"); D.Title = TEXT("Read at the terminal"); D.Page = TEXT("A paper.");
	const TSharedRef<SS47ScreenView> View = SNew(SS47ScreenView).OnLeft([&Left] { ++Left; });
	const TSharedRef<SWidget> Page = SNew(SBox);
	View->SetScreen(Page, Page);
	// the terminal is the modal; a paper opens from it
	TSharedPtr<SWidget> Modal = View;
	TFunction<void()> ModalClosed = [&ScreenClosed] { ++ScreenClosed; };
	FS47ScreenUnder U;
	Check(U.Park(Modal, ModalClosed) && !Modal.IsValid() && !ModalClosed && U.Holds() && View->GetVisibility() == EVisibility::HitTestInvisible && View->Parked(), TEXT("the screen waits under the paper, taking no clicks"));
	const auto KeyEv = [](const FKey& K, bool bRepeat) { return FKeyEvent(K, FModifierKeysState(), 0, bRepeat, 0, 0); };
	Check(!View->OnKeyDown(FGeometry(), KeyEv(EKeys::Escape, false)).IsEventHandled() && Left == 0, TEXT("a parked screen takes no Esc (the paper has it)"));
	Modal = SNew(SS47Document).Doc(D).UI(nullptr).OnClose([] {});
	Check(!U.Park(Modal, ModalClosed) && FS47ScreenUnder::IsScreen(U.Screen) && !FS47ScreenUnder::IsScreen(Modal), TEXT("a second paper keeps the same screen under it"));
	// the paper put down by itself: the same screen, on the same page, with its own close
	Modal.Reset();
	Check(U.Restore(Modal, ModalClosed) && Modal == TSharedPtr<SWidget>(View) && View->KeyTarget() == TSharedPtr<SWidget>(Page) && !U.Holds() && View->GetVisibility() == EVisibility::Visible && !View->Parked() && ScreenClosed == 0 && Left == 0, TEXT("putting the paper down gives back the same screen and page"));
	View->OnKeyDown(FGeometry(), KeyEv(EKeys::Escape, false));
	Check(Left == 0, TEXT("the moment after the paper is down, Esc does not step back from the screen too"));
	View->OnKeyUp(FGeometry(), KeyEv(EKeys::Escape, false));
	View->OnKeyDown(FGeometry(), KeyEv(EKeys::Escape, true));
	Check(Left == 0, TEXT("a held key's repeat never steps back"));
	View->OnKeyDown(FGeometry(), KeyEv(EKeys::Escape, false));
	Check(Left == 1, TEXT("a second Esc, pressed again, steps back to the room"));
	if (ModalClosed) ModalClosed();
	Check(ScreenClosed == 1, TEXT("closing the screen afterwards is its own close, once (back to the room)"));
	// another close of the paper: the screen goes with it
	ModalClosed = [&ScreenClosed] { ++ScreenClosed; };
	U.Park(Modal, ModalClosed);
	TSharedPtr<SWidget> Gone;
	TFunction<void()> Fn = U.Drop(Gone);
	if (Fn) Fn();
	Check(Gone == TSharedPtr<SWidget>(View) && !U.Holds() && ScreenClosed == 2 && !U.Restore(Modal, ModalClosed), TEXT("a game close of the paper closes the screen under it too"));
	using EC = FS47ScreenUnder::EClose;
	Check(FS47ScreenUnder::OnClose(false, true, true) == EC::BackToScreen && FS47ScreenUnder::OnClose(false, false, true) == EC::ScreenToo
		&& FS47ScreenUnder::OnClose(true, true, true) == EC::Plain && FS47ScreenUnder::OnClose(false, true, false) == EC::Plain,
		TEXT("CloseModal: put down goes back, a game close takes the screen too, a swap or no screen does neither"));
	TSharedPtr<SWidget> NotScreen = Page;
	TFunction<void()> NoFn;
	Check(!U.Park(NotScreen, NoFn) && NotScreen == TSharedPtr<SWidget>(Page), TEXT("only a station screen is kept under a paper"));
	return bOk;
}

void AS47HUD::ShowDocument(const FS47Doc& Doc, TFunction<void()> OnClose)
{
	TWeakObjectPtr<AS47HUD> Self = this;
	if (Audio) Audio->Play(TEXT("paper0"), 0.5f);
	// UI.document: the page is text only (KINSKI-READ-OUT); the transcript is read by the description
	// reader (Read description) when it is on: the view's own actions (SS47Document)
	US47UI* UI = US47Main::Get(this)->UI;
	if (UI) UI->StopSpeech();
	// OPS-READ-20261117: read from a station screen, the paper lies over it and its own close goes back to it (FS47ScreenUnder)
	if (GEngine && GEngine->GameViewport && GetOwningPlayerController()) Under.Park(Modal, ModalClosed);
	bPaperOpening = true;
	SetModal(SNew(SS47Document).Doc(Doc).UI(UI).OnClose([Self] { if (Self.IsValid()) { Self->bPaperDown = true; Self->CloseModal(); Self->bPaperDown = false; } }), MoveTemp(OnClose));
	bPaperOpening = false;
	UE_LOG(LogS47HUD, Display, TEXT("S47: document %s"), *Doc.Id);
}

void AS47HUD::OpenConsole()
{
	TWeakObjectPtr<AS47HUD> Self = this;
	TWeakObjectPtr<US47Audio> A = Audio;
	TWeakObjectPtr<AS47Story> S = Story;
	// on the centre CRT itself, the camera up to its glass (SS47ScreenView); the modal closes when it is back
	const TSharedRef<SS47ScreenView> V = SNew(SS47ScreenView).Screen(1).Web(Saro.Get()).Walker(Walker.Get()).OnLeft([Self] { if (Self.IsValid()) Self->CloseModal(); });
	const TWeakPtr<SS47ScreenView> W = V;
	const TSharedRef<SS47Console> C = SNew(SS47Console).Story(Story.Get()).OnClose([W] { if (const TSharedPtr<SS47ScreenView> P = W.Pin()) P->Leave(); }).OnClick([A] { if (A.IsValid()) A->Play(TEXT("click"), 0.5f); });
	V->SetScreen(C, C);
	SetModal(V, [S] { if (S.IsValid()) S->ConsoleClosed(); });
	UE_LOG(LogS47HUD, Display, TEXT("S47: console opened"));
}

void AS47HUD::OpenOps(const FString& RunFirst)
{
	TWeakObjectPtr<AS47HUD> Self = this;
	// on the west desk's CRT (screen 3), the command line taking the keys (E is typed there)
	const TSharedRef<SS47ScreenView> V = SNew(SS47ScreenView).Screen(3).Web(Saro.Get()).Walker(Walker.Get()).bUseLeaves(false).OnLeft([Self] { if (Self.IsValid()) Self->CloseModal(); });
	const TWeakPtr<SS47ScreenView> W = V;
	const TSharedRef<SS47Ops> O = SNew(SS47Ops).Story(Story.Get()).OnClose([W] { if (const TSharedPtr<SS47ScreenView> P = W.Pin()) P->Leave(); });
	V->SetScreen(O, O->Line());
	SetModal(V, nullptr);
	if (!RunFirst.IsEmpty()) O->RunCommand(RunFirst);
	UE_LOG(LogS47HUD, Display, TEXT("S47: ops terminal opened"));
}

void AS47HUD::OpenNotebook()
{
	// game.openNotebook (S47Flow: ui/UI.ts notebook)
	if (US47Main* M = US47Main::Get(this); M && M->Flow) M->Flow->OpenNotebook();
	UE_LOG(LogS47HUD, Display, TEXT("S47: notebook opened"));
}

void AS47HUD::Fade(bool bOn, const FString& Text)
{
	if (Hud.IsValid()) Hud->Fade(bOn, Text);
}

void AS47HUD::Place(double X, double Z, double Yaw)
{
	if (Walker.IsValid()) Walker->Place(X, Z, Yaw);
}

void AS47HUD::Face(const FString& Spot)
{
	if (!Walker.IsValid() || !Saro.IsValid()) return;
	// fixed spots in the web version's terms, or one metre and a bit in front of an item, facing it
	if (Spot == TEXT("room")) { const FVector Sp = Saro->SpawnThree(); Walker->Place(Sp.X, Sp.Z, Sp.Y); }
	else if (Spot == TEXT("window")) Walker->Place(0.0, -3.4, 0.0);
	else if (Spot == TEXT("outside")) Walker->Place(9.0, -8.0, 0.0);
	else if (Spot == TEXT("dish")) Walker->Place(9.5, -18.5, 0.0);
	else if (Spot.StartsWith(TEXT("at:")))
	{
		// at:x;z;yaw;pitch in the web version's terms (the command line stops a value at a comma)
		TArray<FString> V;
		Spot.Mid(3).ParseIntoArray(V, TEXT(";"));
		if (V.Num() >= 3) Walker->Place(FCString::Atod(*V[0]), FCString::Atod(*V[1]), FCString::Atod(*V[2]));
		if (V.Num() >= 4) Walker->Pitch = FCString::Atod(*V[3]);
	}
	else if (const FS47WebItem* It = Saro->Item(Spot))
	{
		const FVector C = It->bBox ? (It->Min + It->Max) * 0.5 : S47Three::ToThree(Saro->WorldUE(It->Node));
		FVector2D Away(-C.X, -C.Z);
		if (Away.Size() < 0.1) Away = FVector2D(0, 1);
		Away.Normalize();
		const double D = FMath::Min(1.3, It->Range * 0.6);
		const double Px = C.X + Away.X * D, Pz = C.Z + Away.Y * D;
		Walker->Place(Px, Pz, FMath::Atan2(-(C.X - Px), -(C.Z - Pz)));
		Walker->Pitch = FMath::Atan2(C.Y - 1.62, D);
	}
	UE_LOG(LogS47HUD, Display, TEXT("S47: walker placed at %s"), *Spot);
}

void AS47HUD::Checkpoint(const FString& Name)
{
	UE_LOG(LogS47HUD, Display, TEXT("S47: checkpoint %s"), *Name);
}

void AS47HUD::Shake(float Strength)
{
	if (Walker.IsValid()) Walker->Shake = Strength;
}

void AS47HUD::EndCard(const TArray<FString>& Lines)
{
	bEnded = true;
	if (US47Main* Mn = US47Main::Get(this)) Mn->Mode = US47Main::EMode::End; // (main.ts showCard: mode 'end')
	TWeakObjectPtr<AS47HUD> Self = this;
	SetModal(SNew(SS47EndCard).Lines(Lines)
		.OnAgain([Self] { if (Self.IsValid()) { if (US47Main* Mn = US47Main::Get(Self.Get())) Mn->Mode = US47Main::EMode::Play; Self->bEnded = false; Self->CloseModal(); Self->Fade(false, TEXT("")); if (Self->Story.IsValid()) Self->Story->Start(); } })
		.OnQuit([Self] { if (Self.IsValid()) UKismetSystemLibrary::QuitGame(Self.Get(), Self->GetOwningPlayerController(), EQuitPreference::Quit, false); }), nullptr);
	UE_LOG(LogS47HUD, Display, TEXT("S47: end card"));
}

void AS47HUD::LookTowards(const FVector& T, float K)
{
	// Prologue.update: the gentle look towards the array
	if (!Walker.IsValid()) return;
	AS47Walker* W = Walker.Get();
	const double Dx = T.X - W->Pos.X, Dz = T.Z - W->Pos.Z;
	const double Yaw = FMath::Atan2(-Dx, -Dz), Pitch = FMath::Atan2(T.Y - W->Eye, FMath::Sqrt(Dx * Dx + Dz * Dz));
	double Dy = Yaw - W->Yaw;
	Dy = FMath::Atan2(FMath::Sin(Dy), FMath::Cos(Dy));
	W->Yaw += Dy * K;
	W->Pitch += (Pitch - W->Pitch) * K;
}

// ---------- per frame ----------

void AS47HUD::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const bool bWasStarting = S47Startup::Blocking();
	S47Startup::Tick();
	// WARMUP-20261123: so does the world's entry while the tape tracks (S47Warmup.h), and the frame that ends it; its Tick also
	// writes the minute's lines after the entry, so it runs every frame
	const bool bWasWarming = S47Warmup::Blocking();
	S47Warmup::Tick();
	// The frame which releases the loading screen still belongs to warmup. Do not charge its
	// delta to the story, audio or the newly scheduled smoke-test actions.
	if (bWasStarting || bWasWarming) { DrawCrts(DeltaSeconds); return; }
	const double AudioFrom = FPlatformTime::Seconds();
	if (Audio) Audio->Tick(DeltaSeconds);
	const double AudioMs = (FPlatformTime::Seconds() - AudioFrom) * 1000.;
	// UI-TV-20261115 (game-ui-ux): one check for every modal. When the keys belong to nobody (nothing
	// focused, or only the game's viewport, as after a click on nothing), they go back to the open modal;
	// a screen view passes them on to its own key target (SS47ScreenView::OnFocusReceived). The
	// menus' own KeepFocus stays; this only acts when nothing has the keys, so it never takes them from
	// a dialog or an ending laid over the modal.
	// PT160: the keyboard's own user (S47Theme::HoldsKeys), not any user: a screen's virtual user could hold the modal while the keys
	// had gone to the viewport
	if (Modal.IsValid() && FSlateApplication::IsInitialized() && !S47Theme::HoldsKeys(Modal.ToSharedRef()))
	{
		const TSharedPtr<SWidget> Focused = FSlateApplication::Get().GetUserFocusedWidget(0);
		const TSharedPtr<SWidget> Game = GEngine && GEngine->GameViewport ? StaticCastSharedPtr<SWidget>(GEngine->GameViewport->GetGameViewportWidget()) : nullptr;
		// OPS-READ-20261117: nor the screen under a paper (a click on its glass opened the paper and may have left it the keys)
		if (!Focused.IsValid() || Focused == Game || (Under.Holds() && Under.Screen->HasAnyUserFocusOrFocusedDescendants()))
		{
			const TSharedRef<SWidget> Keys = S47Kit::FocusTargetIn(Modal.ToSharedRef()); // (PT159-INPUT-20261121, as SetModal)
			FSlateApplication::Get().SetAllUserFocus(Keys, Keys == Modal ? EFocusCause::SetDirectly : EFocusCause::Navigation);
		}
	}
	APlayerController* PC = GetOwningPlayerController();
	// (Tab and the notebook's other keys are the flow's, registered with M->OnKey)
	// the prompt for what the player looks at (UI.prompt), unless something set its own this frame
	US47Main* M = US47Main::Get(this);
	const bool bPlaying = !M || M->Mode == US47Main::EMode::Play;
	const double StepFrom = FPlatformTime::Seconds();
	if (M) M->Step(DeltaSeconds);
	S47PlaylogFix::ResumeFrame((FPlatformTime::Seconds() - StepFrom) * 1000., AudioMs); // PLAYLOG-20261124: the frames after a pause (nothing otherwise)
	if (Walker.IsValid() && FParse::Param(FCommandLine::Get(), TEXT("S47GamepadLog")))
	{
		static double Next = 0; const double Now = FPlatformTime::Seconds();
		if (Now >= Next) { Next = Now + .25; const FVector2D Move = S47Gamepad::Move(), Drive = S47Gamepad::Drive();
			UE_LOG(LogS47HUD, Display, TEXT("S47: pad state mode=%s modal=%d move=%.3f,%.3f drive=%.3f,%.3f pos=%.3f,%.3f yaw=%.4f pitch=%.4f"), S47Gamepad::UsingGamepad()?TEXT("xbox"):TEXT("keyboard"), Modal.IsValid()?1:0, Move.X,Move.Y,Drive.X,Drive.Y,Walker->Pos.X,Walker->Pos.Z,Walker->Yaw,Walker->Pitch);
			if (M && M->World && M->World->bDriving) if (const FS47DriveController* D = M->World->CabDrive())
				UE_LOG(LogS47HUD, Display, TEXT("S47: pad vehicle speed=%.4f pos=%.3f,%.3f heading=%.4f"), D->Speed, D->Pos.X, D->Pos.Z, D->Heading);
		}
	}
	// the keys the ported modules answer (main.ts input.onKey)
	if (M && PC)
	{
		TSet<FKey> Taken;
		const FString Focus = Walker.IsValid() ? Walker->FocusedId() : FString(); // REVIEW2-20261124: the gate's target (S47Keys::KeyGateId)
		for (int32 Hi = 0; Hi < M->Keys.Num(); ++Hi)
		{
			const US47Main::FKeyHandler& K = M->Keys[Hi];
			if (M->Midnight && K.Action != TEXT("pause")) continue;
			if (Modal.IsValid() && !K.bEvenModal) continue;
			// (an action's keys as S47Keys has them bound; the handler answers once a frame)
			const TArray<FKey, TInlineAllocator<2>> Ks = K.Action.IsNone() ? TArray<FKey, TInlineAllocator<2>>{ K.Key } : S47Keys::KeysOf(K.Action);
			for (const FKey& Key : Ks)
			{
				if (!Key.IsValid() || Taken.Contains(Key) || !S47Keys::WasPressed(PC, Key)) continue;
				// INVASION-PAD-20261124: a key INVASION uses for something else (the pad's X reloads, D-pad left and right change the gun, LB is
				// the flash), or an action with no place in it (the field camera, the walkie), is not the game's while it runs
				if (!K.Action.IsNone() && FS47DevWaves::TakesKey(M, K.Action, Key)) continue;
				// USE-ONCE-20261124: a toggle the keys answer once a press: a second within s47.input.UseDebounce of the one that went
				// ahead is swallowed. REVIEW2-20261124: per handler, action and world target (S47Keys::KeyGateId), not one "key:use"
				const FString GateId = S47Keys::KeyGateId(K.Action, K.Action.IsNone() && Key == EKeys::LeftMouseButton, Hi, Focus);
				double Gap = 0;
				if (!GateId.IsEmpty() && S47Keys::UseGate().Recent(GateId, FPlatformTime::Seconds(), S47Keys::UseDebounce(), &Gap)) { UseSwallowed(GateId, Gap); Taken.Add(Key); break; }
				if (K.Fn && K.Fn()) { Taken.Add(Key); S47PlayLog::Key(M, K.Action, Key); if (!GateId.IsEmpty()) S47Keys::UseGate().Took(GateId, FPlatformTime::Seconds()); } // PLAYLOG-20261115
				break;
			}
		}
	}
	if (!Modal.IsValid() && Walker.IsValid() && Story.IsValid())
	{
		if (!bPromptSet)
		{
			const FString F = Walker->FocusedId();
			const FString L = F.IsEmpty() || !M || !M->Inter || !bPlaying ? FString() : M->Inter->LabelOf(F);
			PromptLabel = L;
			PromptAlt.Reset();
			// ENTRANCE-USABLE-20261204 (s47.saro.LockSafe): a shut outside door of SARO offers its lock as the second choice (Q)
			if (!L.IsEmpty()) PromptAlt = S47SaroLocks::AltLabel(M, F);
			bPromptOwn = false;
		}
		// (input.enabled: only in play; the title and the end card hold the player)
		Walker->SetActive(bPlaying && !Story->IsCinematic() && !(M && M->Evening && M->Evening->MealBusy()) && !bEnded);
	}
	bPromptSet = false;
	DrawCrts(DeltaSeconds);
}

void AS47HUD::DrawCrts(float DeltaSeconds)
{
	CrtTimer += DeltaSeconds;
	if (CrtTimer < 1.f / 12.f || !Renderer || !Saro.IsValid() || !Story.IsValid()) return;
	const float Dt = CrtTimer;
	CrtTimer = 0.f;
	for (int32 i = 0; i < 4; ++i)
	{
		if (!Crts[i].IsValid()) continue;
		if (i < 3 && !Story->bPowered) continue;
		const S47Style::FFixedText Fixed; // UI-TV-20261115: the CRTs are textures, no UI text size
		if (UTextureRenderTarget2D* RT = Saro->CrtTarget(i)) Renderer->DrawWidget(RT, Crts[i].ToSharedRef(), FVector2D(AS47Web::CrtW, AS47Web::CrtH), Dt);
	}
	// the ops screen glows as soon as the station has power
	Saro->SetCrtPowered(3, Story->bPowered);
}

void AS47HUD::FinishSmokeTest()
{
	// STORY-OUT-20261123 (slice 3): which game the self check's 8 s of play were (S47SelfSession at the top of this file)
	if (FParse::Param(FCommandLine::Get(), TEXT("S47SelfTest")))
	{
		S47SelfSession::FFacts Facts;
		Facts.bAskedFreeform = US47Flow::SelfCheckOnFreeform(FCommandLine::Get()); // (GATE-FREEFORM-20261124: the gate's self check too)
		if (const US47Main* Mn = US47Main::Get(this))
		{
			Facts.bPlay = Mn->Mode == US47Main::EMode::Play;
			Facts.bFreeform = Mn->IsFreeform();
			if (Mn->Flow) { Facts.bDevRun = Mn->Flow->bDevRun; Facts.CaseId = Mn->Flow->CaseId; }
			Facts.bSessionLive = Mn->Freeform.IsValid() && !Mn->Freeform->Dead();
			Facts.bEveningOn = Mn->Evening.IsValid() && Mn->Evening->Enabled();
		}
		if (Story.IsValid())
		{
			Facts.Chapter = Story->ChapterKey;
			Facts.bHostFreeform = Story->ChapterKey == TEXT("freeform");
			Facts.bEveningTimeline = Story->bEveningTimeline;
		}
		FString SessionLine;
		if (S47SelfSession::Judge(Facts, SessionLine)) { UE_LOG(LogS47HUD, Display, TEXT("%s"), *SessionLine); }
		else { UE_LOG(LogS47HUD, Error, TEXT("%s"), *SessionLine); }
	}
	FVector2D Size(0, 0);
	if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
	UE_LOG(LogS47HUD, Display, TEXT("S47: smoke test OK, RHI %s, frame %llu, viewport %dx%d, parts %d, phase %d, modal %s"),
		GDynamicRHI ? GDynamicRHI->GetName() : TEXT("none"), (unsigned long long)GFrameCounter, int32(Size.X), int32(Size.Y),
		Saro.IsValid() ? Saro->PartCount() : 0, Story.IsValid() ? (int32)Story->Phase() : -1, Modal.IsValid() ? TEXT("open") : TEXT("none"));
	FPlatformMisc::RequestExit(false, TEXT("S47SmokeTest"));
}

void AS47HUD::EndPlay(const EEndPlayReason::Type Reason)
{
	if (US47Main* M = US47Main::Get(this); M && M->Hud == this && M->Flow && M->Midnight) M->Flow->StopMidnight();
	S47Gamepad::Shutdown();
	if (Renderer) { BeginCleanup(Renderer); Renderer = nullptr; }
	if (GEngine && GEngine->GameViewport)
	{
		if (Hud.IsValid()) GEngine->GameViewport->RemoveViewportWidgetContent(Hud.ToSharedRef());
		if (Modal.IsValid()) GEngine->GameViewport->RemoveViewportWidgetContent(Modal.ToSharedRef());
		if (Under.Holds()) GEngine->GameViewport->RemoveViewportWidgetContent(Under.Screen.ToSharedRef());
	}
	Under = FS47ScreenUnder();
	Hud.Reset();
	Modal.Reset();
	for (int32 i = 0; i < 4; ++i) Crts[i].Reset();
	Super::EndPlay(Reason);
}

void AS47HUD::SetPrompt(const FString& Label, const FString& Alt)
{
	// UI.prompt: E and the label, Q and the second thing (the HUD draws the keycaps)
	PromptLabel = Label;
	PromptAlt = Alt;
	bPromptOwn = true;
	bPromptSet = true;
}
