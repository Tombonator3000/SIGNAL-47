#include "S47Flow.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "S47Inter.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "S47Media.h"
#endif
#include "S47CountyMap.h"
#include "S47CountySave.h"
#include "S47TownLevel.h"
#include "S47WorldLayer.h"
#include "Engine/GameInstance.h"
#include "SS47LastBroadcast.h"
#include "S47ArchiveWalk.h"
#include "S47BroadcastErrand.h"
#include "S47GameStyle.h"
#include "Components/WidgetComponent.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "S47TownRemodel.h"
#include "S47MidnightLink.h"
#include "S47Nosebleed.h"
#include "HAL/IConsoleManager.h"
#include "S47DreadHaunt.h"
#include "S47TextFix.h"
#include "S47TextCritic.h"
#include "S47PhotoOwn.h"
#include "S47Atmos.h"
#include "S47LampLift.h"
#include "S47SaroLight.h"
#include "S47Startup.h"
#include "S47Warmup.h"
#include "S47Pointer.h"
#include "S47FieldLife.h"
#include "S47DirectorCam.h"
#include "S47DevWaves.h"
#include "S47InvasionArenas.h"
#include "S47MidnightShift.h"
#include "S47NightLog.h"
#include "S47RoomDecor.h"
#include "S47EastWing.h"
#include "SS47FreeformStart.h"
#include "S47TitleEraseSound.h"
#include "UnrealClient.h"
#include "S47FieldRadio.h"
#include "S47Freeform.h"
#include "S47Aftermath.h"
#include "S47WeekCase.h"
#include "S47Handling.h"
#include "S47Breather.h"
#include "S47TownUse.h"
#include "S47SaroCot.h"
#include "S47SaroRoomThings.h"
#include "S47Townsfolk.h"
#include "S47Visitors.h"
#include "S47Rhythm.h"
#include "S47FreeformWorld.h"
#include "S47FreeformDirector.h"
#include "S47Mail.h"
#include "S47MailBox.h"
#include "S47HighwayUfo.h"
#include "S47FarmWorld.h"
#include "S47Observing.h"
#include "SS47Dev.h"
#include "S47DevEvents.h"
#include "S47Taken.h"
#include "S47Bumper.h"
#include "Misc/App.h"
#include "HAL/PlatformProcess.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "S47Evening.h"
#include "S47Substation.h"
#include "S47Office.h"
#include "S47RoomLights.h"
#include "S47SkyVisitors.h"
#include "S47WorldLife.h"
#include "S47Sky.h"

#include "AudioDevice.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Misc/CoreDelegates.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "S47DishArray.h"
#include "S47PaleBody.h"
#include "S47EyeGlint.h"
#include "Components/BoxComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "S47Audio.h"
#include "S47CB.h"
#include "S47FieldCamera.h"
#include "S47HUD.h"
#include "S47HudGauges.h"
#include "S47Script.h"
#include "S47Marginalia.h"
#include "S47NpcPanel.h"
#include "S47PinBoard.h"
#include "S47TonightNote.h"
#include "S47GoalLine.h"
#include "S47Image.h"
#include "S47Keys.h"
#include "S47Mirrors.h"
#include "S47Kit.h"
#include "S47Album.h"
#include "S47KnowledgePic.h"
#include "S47Darkroom.h"
#include "S47DarkroomWall.h"
#include "S47Flashlight.h"
#include "S47Main.h"
#include "S47PhotoLab.h"
#include "S47Night.h"
#include "S47Radio.h"
#include "S47NightLine.h"
#include "S47ReadAloud.h"
#include "S47Roadside.h"
#include "S47TripRadio.h"
#include "S47Score.h"
#include "S47Media.h"
#include "S47Sideband.h"
#include "S47World.h"
#include "S47Phones.h"
#include "S47Picture.h"
#include "S47Bodycam.h"
#include "S47Look86.h"
#include "S47SaroNight.h"
#include "S47ArrayBack.h"
#include "S47Away.h"
#include "S47TownLayer.h"
#include "S47Caliche.h"
#include "S47NpcDialogue.h"
#include "S47EarlDialogue.h"
#include "S47TownEvents.h"
#include "S47Town.h"
#include "S47RoadTerrain.h"
#include "S47Lines.h"
#include "S47Opening.h"
#include "S47Story.h"
#include "S47Theme.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47MesaDinerV2.h"
#include "S47Web.h"
#include "S47World.h"
#include "SS47AreaMap.h"
#include "SS47FieldMap.h"
#include "S47Places.h"
#include "S47Tape.h"
#include "S47Holdings.h"
#include "S47CameraKit.h"
#include "S47LeftGear.h"
#include "S47Openings.h"
#include "S47Happenings.h"
#include "S47Crosstalk.h"
#include "S47Attention.h"
#include "S47Tension.h"
#include "S47SpineWeek1.h"
#include "S47Predecessor.h"
#include "S47WardReport.h"
#include "SS47Ending.h"
#include "SS47Notebook.h"
#include "S47NotebookUnease.h"
#include "SS47SaveMenu.h"

// SAVE-VHS2-20261122: s47.ui.TitleTape: the tape line under Continue on the title (1, default) or none (0)
// MENU-V2-20261127 (Tom 27 Nov: «Gjør SARO til motivet»): the title camera's own grade, only while it is the view (main menu): the deep
// blue of the night sky behind the dishes lifted (a gain on the shadows, so the black silhouettes stay black and read against it), the
// lamps a little warmer, and the stars a touch dimmer (FS47Sky::MenuStarDim). Off with s47.ui.MenuV2 0; play never sees any of it.
static TAutoConsoleVariable<float> CVarMenuSkyLift(TEXT("s47.ui.MenuSkyLift"), 1.f, TEXT("Main menu (s47.ui.MenuV2 1) only: how much the title camera lifts the blue night sky behind the dishes and warms the lamps, 0..2 (1 as made, 0 none)."), ECVF_Default);
static TAutoConsoleVariable<float> CVarMenuStarDim(TEXT("s47.ui.MenuStarDim"), .25f, TEXT("Main menu (s47.ui.MenuV2 1) only: how much dimmer the stars are behind the title, 0..0.6 (the faint ones go first; 0 as in play)."), ECVF_Default);
// MENU-SHOTS-20261202 (Tom 2 Dec: «start menyen alternerer mellom SARO Interior se ut mot array og mer nærbilde av arrays»): the title
// camera cycles through held shots (inside the control room out of the window at the dishes, low on the road up at the array, one dish
// close, the old wide view), each held ~14 s with a slow drift and a short fade between. 0: the single drifting camera, as before.
static TAutoConsoleVariable<int32> CVarMenuShots(TEXT("s47.ui.MenuShots"), 1, TEXT("Title: 1 the camera cycles through SARO shots (window, road, dish, wide), 0 the single drifting camera as before."), ECVF_Default);
static TAutoConsoleVariable<FString> CVarMenuShotsCams(TEXT("s47.ui.MenuShotsCams"), TEXT(""), TEXT("Title (s47.ui.MenuShots 1), for tuning: 'fx fy fz lx ly lz fov inside;...' replaces the built-in shots (three.js metres); empty: built in."), ECVF_Default);
// MENU-SHOTS2-20261202 (Tom 2 Dec: «som konsept bildene viser»): menu-only light for the shots, all of it gone with s47.ui.MenuShots 0 and
// before play: a warm desk lamp in the window shot, slow red lamps on the dishes' feeds, a cool fill from the side on the outdoor shots
// MENU-SHOTS3-20261202: the window shot's lamp is the real banker's lamp (PI_DeskLamp, as in Dale's office and the records room) set on
// the desk under the window, its warm light inside the shade; a cup and a file with a pen beside it. Only on the title, only in that shot.
// MENU-SHOTS5-20261202: the lamp, cup and file stood 0.85-1.2 m from the eye, under the frame's bottom edge (the capture log's screen
// positions: below the picture), so the lamp never showed and its light only lit the white computer behind the frame's edge; now they
// stand further out on the desk, in the frame, and the shot turns left so the computer stays under the menu
static TAutoConsoleVariable<FString> CVarMenuShotsDesk(TEXT("s47.ui.MenuShotsDesk"), TEXT("1.75 0.5 0.2 200"), TEXT("Title (s47.ui.MenuShots 1), the window shot: the desk lamp 'forward right bulb lumens' (metres from the eye along the floor; the bulb's height over the lamp's foot; lumens 0: no lamp, no props)."), ECVF_Default);
static TAutoConsoleVariable<FString> CVarMenuShotsProps(TEXT("s47.ui.MenuShotsProps"), TEXT("1.3 -0.3 1.4 0.0 0.84"), TEXT("Title (s47.ui.MenuShots 1), the window shot: 'cupForward cupRight fileForward fileRight deskY' (metres from the eye; deskY the top used where no desk is found under them)."), ECVF_Default);
static TAutoConsoleVariable<float> CVarMenuShotsFillRoad(TEXT("s47.ui.MenuShotsFillRoad"), .65f, TEXT("Title (s47.ui.MenuShots 1), the road shot and the wide shot: the cool fill from the camera's side, lux (0: the side fill from the west)."), ECVF_Default);
static TAutoConsoleVariable<float> CVarMenuShotsInsideCool(TEXT("s47.ui.MenuShotsInsideCool"), 1.f, TEXT("Title (s47.ui.MenuShots 1), the window shot: how much cooler the dark outside reads while the lamp stays warm, 0..2 (0 none)."), ECVF_Default);
static TAutoConsoleVariable<float> CVarMenuShotsRim(TEXT("s47.ui.MenuShotsRim"), .8f, TEXT("Title (s47.ui.MenuShots 1), outdoor shots: the cool fill from the side on the dishes, lux (0: none)."), ECVF_Default);
// MENU-SHOTS3-20261202: the close dish shot (the third) has its cool fill from the camera's side, stronger, so the dish parts from the sky
static TAutoConsoleVariable<float> CVarMenuShotsFillClose(TEXT("s47.ui.MenuShotsFillClose"), 1.2f, TEXT("Title (s47.ui.MenuShots 1), the close dish shot: the cool fill from the camera's side, lux (0: the side fill as the other shots)."), ECVF_Default);
static TAutoConsoleVariable<float> CVarMenuShotsBeaconSize(TEXT("s47.ui.MenuShotsBeaconSize"), 1.5f, TEXT("Title (s47.ui.MenuShots 1): the red lamps' size, metres per dish scale."), ECVF_Default);
static TAutoConsoleVariable<int32> CVarMenuShotsBeaconAt(TEXT("s47.ui.MenuShotsBeaconAt"), 1, TEXT("Title (s47.ui.MenuShots 1): where the red lamps sit, 1 on the top of the dish's rim (seen from behind too), 0 over the feed."), ECVF_Default);
// (round 2 had them off: placed over the feed, in front of the bowl, and every shot sees the dishes from behind; MENU-SHOTS3 sets them on the rim)
static TAutoConsoleVariable<float> CVarMenuShotsBeacons(TEXT("s47.ui.MenuShotsBeacons"), 1.f, TEXT("Title (s47.ui.MenuShots 1): the dishes' slow red lamps on their rims, brightness 0..3 (0: none)."), ECVF_Default);
// MENU-TALL-20261203 (Tom 2 Dec, 23:40: «Legg til en tall one står der så man bare ser vagt omrisset og det hvite i øynene dens»)
static TAutoConsoleVariable<int32> CVarMenuTallWatch(TEXT("s47.menu.TallWatch"), 1, TEXT("Title (s47.ui.MenuShots 1), the window shot: the Tall One stands out at the array's fence, only a vague outline and its eyes' glint. 1 lit by the sky alone (almost black), 2 lit by the yard's lights as in play, 0 none: the menu exactly as before."), ECVF_Default);
static TAutoConsoleVariable<float> CVarMenuTallWatchGlint(TEXT("s47.menu.TallWatchGlint"), 3.f, TEXT("Title (s47.menu.TallWatch): the menu Tall One's eye glints, strength against the game's own (1), a cold white (MENU-TALL2: 3, was 1.2: lost in the window's haze)."), ECVF_Default);
// MENU-TALL2-20261203 (capture of 0.9.238: black on black before the dark dish base, one eye): it stands in front of the fence before the lit
// tower base, a faint cold light from behind on it alone, its eyes a fixed few pixels across
static TAutoConsoleVariable<FString> CVarMenuTallWatchAt(TEXT("s47.menu.TallWatchAt"), TEXT("0.69 -0.06 0.55"), TEXT("Title (s47.menu.TallWatch): where it stands, 'chestX faceY front': its chest's and face's place on the picture (normalised device, -1..1, y up) and how many metres in front of the array's fence (the building's side) its feet are. Read when the title starts."), ECVF_Default);
static TAutoConsoleVariable<float> CVarMenuTallWatchRim(TEXT("s47.menu.TallWatchRim"), 60.f, TEXT("Title (s47.menu.TallWatch 1): the faint cold light from behind and above it, on it alone (lumens, 0: none), so its head and shoulders' edge read barely; never its front."), ECVF_Default);
static TAutoConsoleVariable<float> CVarMenuTallWatchEyePx(TEXT("s47.menu.TallWatchEyePx"), 3.5f, TEXT("Title (s47.menu.TallWatch): each eye glint's size on the picture, pixels at 1440 lines (scaled with the window's height; 0: the game's own size by distance)."), ECVF_Default);
// MENU-TALL-SAVE-20261203 (horror critique 3, change 7: «Menyens høye leser lagringen»): the title's Tall One reads the newest save's header
// (its card: the night, DAY n, and the night of a taking; never the world): none before the first save; then out beyond the array's fence,
// one fence post (2.5 m, S47ArrayFence) nearer each week of the save's night (three posts out in week 1, one in week 3); from night 22
// inside the fence where s47.menu.TallWatchAt puts it; gone after a taking in that save, until a new game's save. A -S47MenuShotsCapture
// run shows it whatever the save says (week 1 without one). 0: as before (always at the fence, s47.menu.TallWatch alone).
static TAutoConsoleVariable<int32> CVarMenuTallWatchSave(TEXT("s47.menu.TallWatchSave"), 1, TEXT("Title (s47.menu.TallWatch): 1 the Tall One reads the newest save's card: none before the first save, then one fence post nearer each week of its night (out beyond the fence in week 1, near it by week 3), inside the fence from night 22, gone after a taking in that save until a new game. 0: as before."), ECVF_Default);
namespace S47MenuTallSaveLocal
{
	constexpr double MtsPostM = 2.5; // a post every 2.5 m along the array's fence (S47ArrayFence)
	struct FMtsWhere { bool bShow = false; bool bOwnFront = false; double FrontM = 0; };
	// pure: bSave a save exists, Night its Freeform night (0: not a Freeform save), bTaken a taking in it, bCapture the capture run
	FMtsWhere MtsFor(bool bSave, int32 Night, bool bTaken, bool bCapture)
	{
		FMtsWhere W;
		if (!bCapture && (!bSave || bTaken)) return W;
		W.bShow = true;
		const int32 N = FMath::Max(1, Night);
		if (N >= 22) { W.bOwnFront = true; return W; } // inside the fence (s47.menu.TallWatchAt's front)
		const int32 Week = FMath::Clamp((N - 1) / 7 + 1, 1, 3);
		W.FrontM = -MtsPostM * double(4 - Week); // beyond the fence: -7.5 m, -5 m, -2.5 m
		return W;
	}
	int32 MtsNightOf(const FString& Chapter)
	{
		const int32 At = Chapter.Find(TEXT("DAY "), ESearchCase::CaseSensitive);
		return At == INDEX_NONE ? 0 : FMath::Max(0, FCString::Atoi(*Chapter.Mid(At + 4)));
	}
	// the place's depth the save wants (Max: the cvar's own front) and the one used (a post nearer when nowhere to stand)
	double GMtsWant = TNumericLimits<double>::Max(), GMtsFront = TNumericLimits<double>::Max();
	bool GMtsShow = true;
	double GMtsReadAt = -1.;
}
static bool GMenuShotInside = false;
bool S47MenuShots::Inside() { return GMenuShotInside; }
static TAutoConsoleVariable<int32> CVarTitleTape(TEXT("s47.ui.TitleTape"), 1, TEXT("Title: 1 a small line under Continue with the newest save's tape label and synopsis, 0 as before."), ECVF_Default);
// STORY-OUT-20261123: the pause menu's LOAD listed every save, so an old Story save (hidden on the title since 16 Nov) could still be opened
// there into the old Story night at 23:41. Now it lists what the title's LOAD CASE lists; 1 lists every save again, as before.
static TAutoConsoleVariable<int32> CVarPauseListsStory(TEXT("s47.save.PauseListsStory"), 0, TEXT("Pause menu LOAD: 0 lists the saves the title's LOAD CASE lists (no old Story saves), 1 every save, as before."), ECVF_Default);
#include "SS47Screens.h"
#include "SS47Settings.h"
#include "SS47Widgets.h"
#include "Sound/SoundBase.h"
#include "S47StrikeField.h"
#include "S47Unlocks.h"
#include "S47VramGuard.h"
#include "S47PlaylogFixes.h"
#include "RHIGPUReadback.h"
#include "RHICommandList.h"
#include "RenderingThread.h"
#include "S47PassCurve.h"
#include "S47FeltEvents.h"
#include "TextureResource.h"
#include <atomic>

DEFINE_LOG_CATEGORY_STATIC(LogS47Flow, Log, All);

// Old saves have absolute coordinates. Restrict recovery to the previously open
// part of D01 and preserve X, facing and the player's side of the threshold.
static bool RecoverMesaDoorway(AS47Web* Web, AS47Walker* Player, FVector& P)
{
 if (!IsValid(Web) || !IsValid(Player) || !Web->MesaDinerV2() || P.ContainsNaN()
     || (Web->Area()!=TEXT("diner") && Web->Area()!=TEXT("road"))) return false;
 const FS47Obj Group=Web->Obj(TEXT("world.diner.group"));
 if (!Group) return false;
 const FVector Origin=Group.WorldPosition();
 const FVector Delta=Origin-S47MesaDinerV2::RootOrigin();
 if (Delta.ContainsNaN() || FMath::Abs(Delta.X)>.00001 || FMath::Abs(Delta.Y)>.00001 || FMath::Abs(Delta.Z)<.00001) return false;
 const FS47Rect* Door=nullptr;
 for (const FS47Rect& Zone : Web->Zones()) if (Zone.Id==TEXT("door"))
 {
  if (Door || !Zone.bEnabled) return false;
  Door=&Zone;
 }
 const double R=Player->Radius;
 if (!Door || !FMath::IsFinite(R) || R<=0. || !FMath::IsNearlyEqual((Door->MinZ+Door->MaxZ)*.5,Origin.Z,.00001)
     || P.X<Door->MinX+R || P.X>Door->MaxX-R) return false;
 const double Lo=Door->MinZ+R, Hi=Door->MaxZ-R;
 if (Lo+.004>=Hi || P.Z<Lo-Delta.Z-.000001 || P.Z>Hi-Delta.Z+.000001
     || (P.Z>=Lo && P.Z<=Hi) || Player->Walkable(P.X,P.Z)) return false;
 const double Z=FMath::Clamp(P.Z,Lo+.002,Hi-.002);
 if (FMath::Abs(Z-P.Z)>FMath::Abs(Delta.Z)+.002001 || !Player->Walkable(P.X,Z)) return false;
 for (const FS47Rect& C : Web->Colliders())
  if (C.bEnabled && Player->FloorY>=C.MinY && Player->FloorY<=C.MaxY
      && P.X+R>C.MinX+.000001 && P.X-R<C.MaxX-.000001 && Z+R>C.MinZ+.000001 && Z-R<C.MaxZ-.000001) return false;
 UE_LOG(LogS47Flow,Display,TEXT("S47: Mesa doorway restored %.6f %.6f to %.6f %.6f"),P.X,P.Z,P.X,Z);
 P.Z=Z;
 return true;
}


// LAG-AUTOSAVE-20261123 (Tom 23 Nov, 0.9.185: "a lot of lag"): 70 autosaves in 11 minutes of SARO, six of them in 1.4 s at the receiver,
// each 26 ms (median) to 228 ms in the frame (fsync, the .bak, the folder). A routine autosave (a door, a drawer, a light) now waits, still
// asked for, until s47.save.AutosaveSpacing seconds after the last save written; milestones, leaving the building, losing the focus,
// quitting and a manual save are written at once as before. 0: every request at once (0.9.185). Automated runs keep 0 unless it is set
// on their command line or console.
static TAutoConsoleVariable<float> CVarAutosaveSpacing(TEXT("s47.save.AutosaveSpacing"), 10.f, TEXT("Routine autosaves: at most one every this many seconds after the last save written (the request waits, nothing is lost); milestones, departures, focus loss and quitting at once. 0: every request at once, as 0.9.185."), ECVF_Default);
// AUTOSAVE-GAP-20261124 (Tom's play of 24 Nov: 0.9.203 autosaved every 10 real seconds at the receiver, each save a 70-290 ms hitch):
// see AutosaveDue. 0: the old rule (s47.save.AutosaveSpacing alone). Automated runs keep 0 unless it is set on their command line.
static TAutoConsoleVariable<float> CVarAutosaveMinGap(TEXT("s47.save.MinGap"), 45.f, TEXT("Routine autosaves: at most one every this many real seconds after the last save written (the request waits, nothing is lost); a milestone (checkpoint, pay or purchase, card registered, repair begun or done, a finding or case piece, a photo developed, a wall pin up or down, a telex torn off, new day or rest, back into SARO) is written about 4 s after it (one save for several), at least 15 s after the last; leaving SARO, focus loss, quitting, closing the window and the pause at once. 0: the old rule (s47.save.AutosaveSpacing). (REVIEW2-20261124: 45, was 90)"), ECVF_Default);
static TAutoConsoleVariable<int32> CVarSaveThumbAsync(TEXT("s47.save.ThumbAsync"), 1, TEXT("1: an autosave never holds the frame for a new save picture while the player plays: it reuses the last one (the stored one for the first save after a load), and takes a new one at most every 5 minutes, only when nothing was touched for 2 s; a manual save takes a new one. 0: as 0.9.203 (a new picture for milestones and every save but a routine autosave within 120 s)."), ECVF_Default);
// LAG-SAVETHUMB-20261123: the save on leaving the building took a new picture each time (a scene capture and a GPU readback: 109-529 ms
// in the frame at the door). It now shares a picture taken in the last s47.save.DepartureThumbAge seconds (at most 120, as the routine
// autosaves do); 0: a new picture every time, as 0.9.185.
// SAVE-THUMB-20261125: the save picture's GPU readback (176-288 ms in the save's frame) no longer holds the frame for an autosave
// D203-20261126 (Tom's play of 0.9.198: 106-191 ms at each autosave, "store 79 ms" of it the record's text, the .bak and the fsyncs):
// a routine autosave's record is built in the frame as before, its JSON text and disk write done by a worker (FS47SaveStore::bAsyncNext)
static TAutoConsoleVariable<int32> CVarSaveAsyncWrite(TEXT("s47.save.AsyncWrite"), 0, TEXT("D203: 1: a routine autosave's JSON text and disk write (the .bak, fsyncs, rename; the timed copy too) are done on a worker; the file written is the same; every other save, a load, a delete and quitting wait for it first. Manual saves, saves on the way out and NEW GAME's first save are written in the frame. 0: every save written in the frame, as before."), ECVF_Default);
static TAutoConsoleVariable<int32> CVarSaveAsyncThumb(TEXT("s47.save.AsyncThumb"), 1, TEXT("1: an autosave that wants a new save picture keeps the last one and has a new one read back from the GPU over the next frames, without waiting (the picture for the saves after it; also when the last one is a minute old); a manual save, the first picture of a case and a save under a menu still capture in the frame. 0: as before (every new picture read back in the save's frame)."), ECVF_Default);
static TAutoConsoleVariable<int32> CVarSaveThumbGuard(TEXT("s47.save.ThumbGuard"), 1, TEXT("REVIEW4-20261125: 1: a save picture read back late is dropped when a newer one was taken in the frame since it began, and a readback still on its way is let go on the render thread at the engine's exit (never freed after the RHI is down). 0: as before."), ECVF_Default);
// PLAYLOG-FIX-20261125 (Tom's play of 0.9.198: a 176-264 ms hitch at each autosave): a save that holds the frame this long or more says
// where its time went (the game state, the sleeve, the picture, the store's JSON, disk and sweep), so the next play log shows what is left
static TAutoConsoleVariable<float> CVarSaveTimeLog(TEXT("s47.save.TimeLog"), 50.f, TEXT("PLAYLOG-FIX-20261125: a save that takes this many ms or more in its frame logs its parts (state, sleeve, picture, the store's JSON, disk and sweep). 0: no such line, as before. Logging only."), ECVF_Default);
static TAutoConsoleVariable<float> CVarDepartureThumbAge(TEXT("s47.save.DepartureThumbAge"), 120.f, TEXT("The save on leaving SARO reuses a save picture taken within this many seconds (at most 120) instead of capturing a new one in that frame. 0: always a new picture, as 0.9.185."), ECVF_Default);

// UI-TV-20261115 (game-ui-ux): the text size and the HUD's screen edge from the store, into S47Style (every font, the HUD).
// A store from before the text size reads Large text as 150 %.
namespace S47FlowUiPrefs
{
	static void Load(const S47J::FObj& Store, bool bLargeText, float& OutScale, float& OutEdge)
	{
		S47Style::SetUiScale(float(S47J::Num(Store, TEXT("uiScale"), bLargeText ? 1.5 : 1.0)));
		S47Style::SetScreenEdge(float(S47J::Num(Store, TEXT("screenEdge"), 0.0)));
		OutScale = S47Style::UiScale();
		OutEdge = S47Style::ScreenEdge();
	}
}

using EMode = US47Main::EMode;

namespace
{
	class SS47LeaveWarning : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SS47LeaveWarning) : _UI(nullptr) {}
			SLATE_ARGUMENT(US47UI*, UI)
			SLATE_ARGUMENT(FString, Reason)
			SLATE_ARGUMENT(FString, ReturnTo)
			SLATE_ARGUMENT(TFunction<void()>, OnCancel)
			SLATE_ARGUMENT(TFunction<void()>, OnLeave)
		SLATE_END_ARGS()
		void Construct(const FArguments& A)
		{
			Cancel = A._OnCancel; Leave = A._OnLeave;
			ChildSlot[S47Kit::Shell(A._UI, TEXT("LEAVE THIS NIGHT?"), S47Kit::Col({
				S47Kit::Text(TEXT("Your current progress could not be saved. ") + A._Reason, -1),
				S47Kit::Text(A._ReturnTo),
				S47Kit::ButtonLive(TAttribute<FString>::CreateLambda([this] { return FString(Selected == 0 ? TEXT("> BACK TO PAUSE") : TEXT("BACK TO PAUSE")); }), [this] { const auto Fn = Cancel; if (Fn) Fn(); }, true),
				S47Kit::ButtonLive(TAttribute<FString>::CreateLambda([this] { return FString(Selected == 1 ? TEXT("> QUIT WITHOUT SAVING") : TEXT("QUIT WITHOUT SAVING")); }), [this] { const auto Fn = Leave; if (Fn) Fn(); }),
				S47Kit::Small(TEXT("UP / DOWN: CHOOSE   ENTER / A: CONFIRM   ESC / B: BACK"))
			}))];
		}
		virtual bool SupportsKeyboardFocus() const override { return true; }
		virtual void Tick(const FGeometry& G, const double InCurrentTime, const float InDeltaTime) override
		{
			SCompoundWidget::Tick(G, InCurrentTime, InDeltaTime);
			S47Theme::KeepFocus(SharedThis(this));
		}
		virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& E) override
		{
			const FKey K = E.GetKey();
			if (K == EKeys::Up || K == EKeys::Down || K == EKeys::Gamepad_DPad_Up || K == EKeys::Gamepad_DPad_Down) { Selected = 1 - Selected; return FReply::Handled(); }
			TFunction<void()> Fn;
			if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right) Fn = Cancel;
			else if (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Gamepad_FaceButton_Bottom) Fn = Selected ? Leave : Cancel;
			else return FReply::Unhandled();
			if (Fn) Fn();
			return FReply::Handled();
		}
	private:
		int32 Selected = 0;
		TFunction<void()> Cancel, Leave;
	};

	FString StorePath() { return FPaths::ProjectSavedDir() / TEXT("SaveGames") / TEXT("settings.json"); }

	// A test flag on the command line: any -S47... but the switches Tom's launchers pass to play (TITLE-DEFAULT-20261117: a start
	// with a building switch and no -S47Title went straight into the old Story night at 23:41; Story is gone, a player start shows the title).
	// LOOK86-20261117: -S47Look86 is the look for a normal game; its picture tour -S47Look86Views is a test flag.
	bool PlayerSwitch(const FString& Tok)
	{
		static const TCHAR* const Player[] = { TEXT("-S47Title"), TEXT("-S47Picture"), TEXT("-S47Quality"), TEXT("-S47FarmV2"),
			TEXT("-S47PulseCause"), TEXT("-S47DevWaves=play"), TEXT("-S47Look86"), TEXT("-S47Bumper"), TEXT("-S47NoBumper") };
		for (const TCHAR* P : Player) if (Tok.StartsWith(P, ESearchCase::CaseSensitive)) return !Tok.StartsWith(TEXT("-S47Look86Views"), ESearchCase::CaseSensitive);
		return false;
	}
	bool HasTestFlag()
	{
		const TCHAR* S = FCommandLine::Get();
		FString Tok;
		while (FParse::Token(S, Tok, false))
		{
			if (Tok.StartsWith(TEXT("-S47")) && !PlayerSwitch(Tok)) return true;
		}
		return false;
	}
	bool SmokeTest() { return FParse::Param(FCommandLine::Get(), TEXT("S47SmokeTest")); }

	// MERGEGATE-BATCH-E-20261115: an automated run (any -S47...Test, -S47GraphicsReview=, -S47ShotStills=, -S47SmokeTest):
	// the window losing the focus (someone using the computer, a stream started) must not pause it, or the run stands still
	bool AutomatedRun()
	{
		static const bool bAutomated = []
		{
			// M1 proof 22 Nov: an -unattended run nobody plays (the natural multi-night runs) sat on the pause menu at day 1 08:00 for
			// 80 minutes after the window lost the focus; Tom's game is never started -unattended.
			if (FApp::IsUnattended()) return true;
			const TCHAR* S = FCommandLine::Get();
			FString Tok;
			while (FParse::Token(S, Tok, false))
			{
				if (!Tok.StartsWith(TEXT("-S47"))) continue;
				const FString Name = Tok.Left(Tok.Find(TEXT("=")) == INDEX_NONE ? Tok.Len() : Tok.Find(TEXT("=")));
				// VEHICLE-VIEWS-20261118: and the picture tours (-S47...Views), whose window is on the left screen and may never have the focus
				if (Name.EndsWith(TEXT("Test")) || Name.EndsWith(TEXT("Views")) || Name == TEXT("-S47GraphicsReview") || Name == TEXT("-S47ShotStills")) return true;
			}
			return false;
		}();
		return bAutomated;
	}

	// FULLSCREEN-MOUSE-20261123 (review of 78da4d528): the pointer's input is not watched or set again in an automated run, which keeps
	// its own input state (the -S47MenuPointer... runs set and read it themselves; -S47MenuPointerPauseQuit= also runs alone, a name
	// AutomatedRun does not know)
	bool PointerSpared()
	{
		if (SmokeTest() || AutomatedRun()) return true;
		const TCHAR* S = FCommandLine::Get();
		FString Tok;
		while (FParse::Token(S, Tok, false)) if (Tok.StartsWith(TEXT("-S47MenuPointer"), ESearchCase::CaseSensitive)) return true;
		return false;
	}

	// LAG-AUTOSAVE-20261123: when the last save of any kind was written, and whether a routine autosave may be written now
	double GLastSaveWrittenAt = -1e9;
	bool RoutineAutosaveDue(double Now, double LastWritten, double Spacing, bool bMilestone)
	{
		return bMilestone || Spacing <= 0. || Now - LastWritten >= Spacing;
	}
	double AutosaveSpacing()
	{
		const bool bSetForRun = (CVarAutosaveSpacing->GetFlags() & ECVF_SetByMask) >= ECVF_SetByCommandline;
		return AutomatedRun() && !bSetForRun ? 0. : FMath::Max(0., double(CVarAutosaveSpacing.GetValueOnGameThread()));
	}

	// AUTOSAVE-GAP-20261124 (Tom's play of 24 Nov: an autosave every 10 real seconds at the receiver, each a hitch): routine requests come
	// all the time in Freeform (the session's own one every 30 s, FS47FreeformSession::Step; every card step, panel, door, drawer...), so
	// s47.save.AutosaveSpacing's 10 s was the cadence itself. Now a routine request waits s47.save.MinGap real seconds after the last save
	// written; a milestone (a Story checkpoint, pay or a purchase, a card registered, a repair, a new day or a rest, coming back into SARO)
	// is written MilestoneSettle seconds after it, so that what comes with it in the same few seconds is one save, but never sooner than
	// MilestoneMinGap after the last save. Leaving SARO, losing the focus, quitting and a manual save write at once, as before (Force).
	// Gap 0: the old rule (RoutineAutosaveDue with s47.save.AutosaveSpacing). Pure, for the self test.
	constexpr double MilestoneSettle = 4., MilestoneMinGap = 15.;
	bool AutosaveDue(double Now, double LastWritten, bool bPending, double MilestoneSince, double Gap, double OldSpacing, bool bForce)
	{
		if (!bPending) return false;
		if (bForce) return true;
		if (Gap <= 0.) return RoutineAutosaveDue(Now, LastWritten, OldSpacing, MilestoneSince >= 0.);
		// a waiting milestone holds the whole request until its settle is over (else a gap already passed wrote it in the first frame,
		// and a second milestone 3 s later was a second save); the gap is longer than MilestoneMinGap, so nothing waits past it
		if (MilestoneSince >= 0.) return Now - MilestoneSince >= MilestoneSettle && Now - LastWritten >= MilestoneMinGap;
		return Now - LastWritten >= Gap;
	}
	double AutosaveMinGap()
	{
		// as AutosaveSpacing: an automated run keeps the old rule unless the gap is set on its command line or console
		const bool bSetForRun = (CVarAutosaveMinGap->GetFlags() & ECVF_SetByMask) >= ECVF_SetByCommandline;
		return AutomatedRun() && !bSetForRun ? 0. : FMath::Max(0., double(CVarAutosaveMinGap.GetValueOnGameThread()));
	}
	// AUTOSAVE-GAP-20261124 (s47.save.ThumbAsync): whether a save takes a new picture (CaptureThumb: a scene capture and a GPU readback that
	// holds the frame, 176-288 ms) or uses the last one. Off: as before (a routine autosave reuses one under 120 s old, everything else
	// captures). On: a manual save, or the first with no picture at all, captures; any other save reuses, and captures only once the
	// picture is ThumbEvery old and the player has not touched anything for ThumbQuiet seconds (the hitch where nobody plays).
	// REVIEW2-20261124: the first save after a load (bStored: the picture is the one stored with the last save, maybe old) captures, and a
	// flush (the pause, the departure, focus loss, quitting) captures a picture ThumbFlushAge old whatever the input, the picture being
	// the player's view anyway; neither while a menu covers the screen (bCovered: the ordinary rule then).
	constexpr double ThumbEvery = 300., ThumbQuiet = 2., ThumbFlushAge = 30.;
	bool ThumbCaptureNow(bool bAsync, bool bManual, bool bReuseAsked, bool bHave, double Age, double SinceInput, bool bStored = false, bool bFlush = false, bool bCovered = false)
	{
		if (!bAsync) return !(bReuseAsked && bHave && Age < 120.);
		if (bManual || !bHave) return true;
		if (!bCovered && (bStored || (bFlush && Age >= ThumbFlushAge))) return true;
		return Age >= ThumbEvery && SinceInput >= ThumbQuiet;
	}
	// SAVE-THUMB-20261125 (US47Flow::ThumbWay): with the readback off the frame, a picture this old is renewed at any autosave
	constexpr double ThumbLaterEvery = 60.;
	// and one still on its way after this long is let go (a lost frame, a device reset)
	constexpr double ThumbReadbackGiveUp = 5.;

	// SAVE-SARO-20261108 / M7-E: a Freeform case that could be saved at all (not a developer run, not a contact, whose own words come
	// first) and the player not inside SARO: nothing but the departure is filed (S47SaroSave::StationBlock)
	bool CaseInPlay(const US47Main* M, int32 CaseId, bool bDevRun)
	{
		return M && M->IsFreeform() && M->Mode == EMode::Play && CaseId && !bDevRun && !(M->Freeform && M->Freeform->Dead());
	}
	bool AwayFromSaro(const US47Main* M, int32 CaseId, bool bDevRun) { return CaseInPlay(M, CaseId, bDevRun) && !S47SaroSave::InStation(M); }

	// a departure that could not be filed: the stamp of LOG FILED in red (SS47Hud, S47HudGauges::FiledRefused), and a dull dry thud
	// of a stamp that did not take. Critic round 5: Sfx goes by the buffer's name, "thudSoft"; "thud_soft" is its file and played nothing.
	void NotFiled(US47Main* M)
	{
		if (!M) return;
		if (M->UI) M->UI->Filed(S47SaroSave::NotFiledLine());
		if (M->Audio) M->Audio->Sfx(TEXT("thudSoft"), FS47Sound{ .Gain = .4f, .Rate = 1.35f, .Lp = 1600.f });
	}

	// ---------- SARO's places, until the world's modules are ported ----------
	// world/geo.ts MOTEL_RECT; world/Crossing.ts WEST and SHOULDER, outside, atMotel, onHighway;
	// world/Grounds.ts onRoad (ROAD_W, BEND, ROAD_Z, TRUCK_RAMP)
	struct FRectT { double MinX, MaxX, MinZ, MaxZ; };
	const FRectT MOTEL_RECT{ -50 - 2.5, -27.7 - 2.5, 1.5 + 650, 70.8 + 650 };
	const double WEST_Z1 = 64, SHOULDER_X0 = -33.5, SHOULDER_X1 = -15, SHOULDER_Z1 = MOTEL_RECT.MaxZ + 4;
	bool Outside(const FVector& P) { return P.X < -6.3 && P.X > MOTEL_RECT.MinX && P.Z > -5 && P.Z < SHOULDER_Z1; }
	bool AtMotel(const FVector& P) { return P.X >= MOTEL_RECT.MinX && P.X <= MOTEL_RECT.MaxX + 1 && P.Z >= MOTEL_RECT.MinZ - 4 && P.Z <= MOTEL_RECT.MaxZ + 4; }
	bool OnHighway(const FVector& P) { return P.Z > WEST_Z1 - 20 && P.X > SHOULDER_X0 && P.X < SHOULDER_X1 && !AtMotel(P); }
	bool OnRoad(const FVector& P)
	{
		const double ROAD_W = 5.0, Cx = 5.8, Cz = 20.5, R = 4.0, ROAD_Z = Cz + R, FOOT = 16.6;
		if (P.Z > ROAD_Z - ROAD_W / 2 && P.Z < ROAD_Z + ROAD_W / 2 && P.X < Cx && P.X > -20) return true;
		if (P.X > 9.8 - ROAD_W / 2 && P.X < 9.8 + ROAD_W / 2 && P.Z > FOOT && P.Z < Cz) return true;
		const double D = FMath::Sqrt(FMath::Square(P.X - Cx) + FMath::Square(P.Z - Cz));
		return P.X >= Cx && P.Z >= Cz && D > R - ROAD_W / 2 && D < R + ROAD_W / 2;
	}
	// the motel's zone 'office' (world/MotelFront.ts), the third of its zones in the export
	const TCHAR* MOTEL_OFFICE = TEXT("world.motel.zones[2]");

	const TCHAR* MEET_NOTE = TEXT("All three cross at the transit. I stood at it tonight.");
}

// ---------- the store (main.ts store: the settings, kept on this device) ----------

void US47Flow::LoadStore()
{
	FString Text;
	Store = FFileHelper::LoadFileToString(Text, *StorePath()) ? S47J::Read(Text) : S47J::FObj();
	if (!Store.IsValid()) Store = S47J::New();
}

void US47Flow::StoreSet(const TCHAR* K, const TSharedPtr<FJsonValue>& V)
{
	Store->SetField(K, V);
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(StorePath()), true);
	FFileHelper::SaveStringToFile(S47J::Write(Store, true), *StorePath(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
void US47Flow::StoreSet(const TCHAR* K, double V) { StoreSet(K, MakeShared<FJsonValueNumber>(V)); }
void US47Flow::StoreSet(const TCHAR* K, bool V) { StoreSet(K, MakeShared<FJsonValueBoolean>(V)); }
void US47Flow::StoreSet(const TCHAR* K, const FString& V) { StoreSet(K, MakeShared<FJsonValueString>(V)); }

UWorld* US47Flow::GameWorld() const { return M && M->Hud ? M->Hud->GetWorld() : nullptr; }

// ---------- boot ----------

void US47Flow::Init(US47Main* InM)
{
	M = InM;
	M->InitRadio();
	LoadStore();
	Saves.Init();
	Saves.OnAsyncFail = [this](const FString& Err) { AutosaveFailed(Err); }; // D203-20261126: a background write that failed
	// the settings shared by the pause menu and the title screen; all kept on this device
	// Old profiles retain their existing lighting; advanced preferences are device-wide.
	Quality = S47J::Str(Store, TEXT("quality"), TEXT("high"));
	Graphics = FS47GraphicsSettings::FromJson(S47J::Obj(Store, TEXT("graphics")), Quality);
	FString QualityOverride;
	if (FParse::Value(FCommandLine::Get(), TEXT("S47Quality="), QualityOverride)) Graphics = FS47GraphicsSettings::ForPreset(QualityOverride);
	Quality = Graphics.LegacyQuality();
	bArtBell = S47J::Bool(Store, TEXT("artBellRadioHost"), true);
	bCharacters = S47J::Bool(Store, TEXT("characterVoices"), true);
	if (M->Audio) M->Audio->bCharacterVoices = bCharacters;
	// main.ts: the reader (core/readAloud.ts): ui.narrator. (KINSKI-READ-OUT, Tom 9 November 2026: no Kinski reader for papers
	// and conversations, and the old 'kinskiReadAloud' setting is ignored. VOICE-CLONES-20261122, Tom 22 November (A5): no Serling
	// narrator either, a clone of a real person's voice: its banks are gone, ui.narrator stays unset, the opening card and the
	// chapter cards are text with their own timing, and an old 'serlingNarrator' setting is ignored.)
	// stopNarration(except): every voice but the one about to speak; onReadingStart, and the phone's call
	// (the character voices' and Earl's starts are wired with them: Chapter4's, TownLayer's)
	M->UI->OnReadingStart = [this](FS47ReadAloud* Reader)
	{
		StopNarration(Reader);
		if (M->Audio) M->Audio->StopPhoneCalls();
		if (M->CB.IsValid()) M->CB->Stop();
	};
	if (M->UI->NpcDialogue.IsValid())
	{
		// ui.onCharacterStart: stopNarration(npcDialogue), as well as the calls and the CB it stopped
		TFunction<void()> Before = M->UI->NpcDialogue->OnCharacterStart;
		M->UI->NpcDialogue->OnCharacterStart = [this, Before] { StopNarration(M->UI->NpcDialogue.Get()); if (Before) Before(); };
	}
	if (M->Audio)
	{
		// audio.onPhoneCall: stopNarration() (the readers among them) and cb.stop()
		TFunction<void()> Before = M->Audio->OnPhoneCall;
		M->Audio->OnPhoneCall = [this, Before] { StopNarration(nullptr); if (Before) Before(); };
	}
	// ui.canDescribe: in play, nothing cinematic, no call, the CB quiet, no character or Earl speaking
	M->UI->CanDescribe = [this]
	{
		if (M->Mode != EMode::Play || (M->Story && M->Story->IsCinematic()) || (M->Audio && M->Audio->PhonePlaying()) || (M->CB.IsValid() && M->CB->bBusy)) return false;
		const TSharedPtr<FS47NpcDialogue> Npc = M->UI->NpcDialogue;
		const TSharedPtr<FS47EarlDialogue> Earl = M->UI->EarlDialogue;
		return !(Npc.IsValid() && (Npc->Playing() || Npc->Loading())) && !(Earl.IsValid() && (Earl->Playing() || Earl->Loading()));
	};
	Volume = float(S47J::Num(Store, TEXT("vol"), 0.8));
	MusicLevel = float(S47J::Num(Store, TEXT("music"), 0.7));
	RadioLevel = float(S47J::Num(Store, TEXT("radioVol"), 1));
	// SIDEBAND-20261113 (anything unknown in the file reads as the default)
	MusicReacts = S47Sideband::ReactsId(S47Sideband::ModeFrom(S47J::Str(Store, TEXT("musicReacts"), TEXT("on"))));
	Stingers = S47Sideband::StingersId(S47Sideband::ModeFrom(S47J::Str(Store, TEXT("stingers"), TEXT("full"))));
	bRadioCast = S47J::Bool(Store, TEXT("radioCallerVoices"), true);
	bAbductOn = S47J::Bool(Store, TEXT("abductions"), true);
	Sens = float(S47J::Num(Store, TEXT("sens"), 1));
	bInvertY = S47J::Bool(Store, TEXT("invertY"), false);
	PadLookSpeed = FMath::Clamp(float(S47J::Num(Store, TEXT("padLookSpeed"), 1)), .3f, 2.5f);
	bPadInvertY = S47J::Bool(Store, TEXT("padInvertY"), false);
	BaseFov = float(S47J::Num(Store, TEXT("fov"), 70));
	bLargeText = S47J::Bool(Store, TEXT("largeText"), false);
	if (M->UI) M->UI->bLargeText = bLargeText;
	S47FlowUiPrefs::Load(Store, bLargeText, UiScale, ScreenEdge); // UI-TV-20261115
	bCalmFlash = S47J::Bool(Store, TEXT("calmFlash"), false);
	bStillShots = S47J::Bool(Store, TEXT("stillShots"), false);
	bHeadMotion = S47J::Bool(Store, TEXT("headMotion"), true);
	bCameraMoments = S47J::Bool(Store, TEXT("cameraMoments"), true); // N1110
	bLocationCards = S47J::Bool(Store, TEXT("locationCards"), true); // UI-20261112
	bVehicleMirrors = S47J::Bool(Store, TEXT("vehicleMirrors"), true);
	{
		bool bRun = bVehicleMirrors;
		FParse::Bool(FCommandLine::Get(), TEXT("S47Mirrors="), bRun);
		S47Mirrors::SetEnabled(bRun);
	}
	// An explicit saved look survives quality changes. CLI overrides affect this run only.
	const FString Chosen = S47J::Str(Store, TEXT("picture"));
	PictureStrength = S47Picture::Strength(float(S47J::Num(Store, TEXT("pictureStrength"), 1)));
	FParse::Value(FCommandLine::Get(), TEXT("S47PictureStrength="), PictureStrength);
	PictureStrength = S47Picture::Strength(PictureStrength);
	FString Cmd;
	ApplyPicture(FParse::Value(FCommandLine::Get(), TEXT("S47Picture="), Cmd) ? Cmd : !Chosen.IsEmpty() ? Chosen : S47Picture::DefaultForQuality(Quality), false);
	ApplyGraphics(Graphics, false);
	ApplyVolume();
	if (M->Audio) { M->Audio->SetMusic(MusicLevel); M->Audio->SetRadio(RadioLevel); }
	ApplySideband();
	if (M->Radio) { M->Radio->SetHostVoice(bArtBell); M->Radio->SetCallerVoice(bRadioCast); }
	ApplyLook();
	// the Unreal version's own settings: the brightness, and the keys as the player has bound them
	Brightness = float(S47J::Num(Store, TEXT("brightness"), 0.5));
	ApplyBrightness();
	S47Keys::Load(S47J::Obj(Store, TEXT("keys")));
	// HUD-D-20261109: the HUD's colours, as the player chose them (Settings > Picture > HUD color)
	S47HudGauges::SetHudColor(S47HudGauges::HudColorFrom(S47J::Str(Store, TEXT("hudColor"))));

	// the opening card (core/Opening.ts)
	FS47OpeningHooks H;
	H.Show = [this](const FS47OpeningActions& A) { return M->UI->OpeningCard(A); };
	H.Quiet = [this] { StopMusic(0.f); if (M->Audio) M->Audio->Silence(true); };
	H.Begin = [this](const FS47OpeningChoice& C) { FStart S; S.CaseId = C.CaseId; S.bReplaceCase = C.bReplace; StartGame(S); };
	H.Back = [this]
	{
		if (M->Audio) M->Audio->Silence(false);
		ShowTitleAgain();
		if (TitleEl.IsValid()) StaticCastSharedPtr<SS47Title>(TitleEl)->FocusStart();
	};
	H.Dismissed = [this] { if (M->Audio) M->Audio->Silence(false); if (M->Mode == EMode::Title) MenuMusic(); };
	Opening = MakeShared<FS47Opening>(M->UI->Narrator, MoveTemp(H));

	// the host's hook: game.onCheckpoint (a new safe point, 02:13 in the old Story night, starts a new autosave generation).
	// STORY-OUT-20261123: the chapter card (OnChapterCard, ChapterCardDone) and the chapters' loadCase went with the chapters.
	if (AS47Story* Host = M->Story) Host->OnCheckpoint = [this](const FString&) { RequestAutosave(true); };
	// doors.onChange: the change is saved (and SC01 to SC03 hear it in the old Story night)
	if (M->Web) M->Web->OnDoorChanged = [this](const FString& Id, bool bOpen) { DoorChanged(Id, bOpen); };

	// main.ts input.onKey (with no panel open; the panels answer their own keys)
	auto Notebook = [this](const TCHAR* Tab)
	{
		return [this, Tab]
		{
			if (M->Mode != EMode::Play) return false;
			if (M->Story && !M->Story->IsCinematic())
			{
				if (Tab) M->UI->NotebookAt(Tab);
				S47TonightNote::Seen().bPlain = !Tab; // D45-20261110: the plain notebook key may open on NOW when something is new there
				OpenNotebook();
			}
			return true;
		};
	};
	// (the keys as bound in Settings > Controls, S47Keys: Tab and N, M, I, H, Escape and P, V unless changed)
	M->OnAction(TEXT("notebook"), Notebook(nullptr));
	// the map, the kit and the controls, straight to their tabs in the notebook
	M->OnAction(TEXT("map"), Notebook(TEXT("map")));
	M->OnAction(TEXT("kit"), Notebook(TEXT("kit")));
	M->OnAction(TEXT("controls"), Notebook(TEXT("controls")));
	// Escape or P: the pause menu (with the field camera raised, Escape lowers it: chapter one's own
	// key, registered before this one)
	auto Pause = [this] { if (M->Mode != EMode::Play) return false; OpenPause(); return true; };
	M->OnAction(TEXT("pause"), Pause);
	// F9: keep a developer start point here (the title's Developer lists them)
	M->OnAction(TEXT("devevents"), [this] { if (M->Mode != EMode::Play || !M->DevEvents) return false; M->DevEvents->Open(); return true; });
	M->OnAction(TEXT("devstart"), [this] { if (M->Mode != EMode::Play) return false; DevSave(); return true; });
	// F8: DIRECTOR-MODE-01, the director's free camera, on or off (S47DirectorCam.h; it says itself why not, in a developer's run)
	M->OnAction(TEXT("director"), [this] { if (M->Mode != EMode::Play) return false; FString Why; S47DirectorCam::Toggle(M, Why); return true; });
	// V: the last description read again (ui.readLastDescription), not in a cinematic
	M->OnAction(TEXT("describe"), [this]
	{
		if (!FS47ReadAloud::bOfferInGame || M->Mode != EMode::Play) return false;
		if (!(M->Story && M->Story->IsCinematic())) M->UI->ReadLastDescription();
		return true;
	});

	// the window put away (main.ts visibilitychange and the lost pointer lock)
	if (FSlateApplication::IsInitialized()) ActivationHandle = FSlateApplication::Get().OnApplicationActivationStateChanged().AddUObject(this, &US47Flow::Activation);
	// REVIEW2-20261124: the engine's exit writes what waits (the window's close request is hooked in Step, once the game viewport is up)
	if (!PreExitHandle.IsValid()) PreExitHandle = FCoreDelegates::OnEnginePreExit.AddUObject(this, &US47Flow::OnEnginePreExit);
	// FULLSCREEN-MOUSE-20261123: what the game shows, for the pointer's input set again after a display change and on the window's
	// return (S47Pointer.h): a panel takes the keys as AS47HUD::SetModal gives them, the title takes them itself, play has the game's.
	// Not in an automated run (PointerSpared), which keeps its own input state.
	if (!PointerSpared())
	{
		TWeakObjectPtr<US47Flow> Self = this;
		S47Pointer::Watch([Self](S47Pointer::FKeys& Keys)
		{
			US47Main* Mn = Self.IsValid() ? Self->M.Get() : nullptr;
			if (!Mn) return S47Pointer::EWants::Leave;
			if (Mn->Hud && Mn->Hud->HasModal())
			{
				Keys.Widget = S47Kit::FocusTargetIn(Mn->Hud->ModalWidget().ToSharedRef());
				return S47Pointer::EWants::Menu;
			}
			if (Mn->Mode == EMode::Title)
			{
				// (the title's own FocusMenu, as Step gives the keys back to it)
				Keys.Widget = Self->TitleEl;
				Keys.Give = [Self] { if (Self.IsValid() && Self->TitleEl.IsValid()) StaticCastSharedPtr<SS47Title>(Self->TitleEl)->FocusMenu(); };
				return Keys.Widget.IsValid() ? S47Pointer::EWants::Menu : S47Pointer::EWants::Leave;
			}
			return Mn->Mode == EMode::Play ? S47Pointer::EWants::Play : S47Pointer::EWants::Leave;
		});
	}
}

void US47Flow::BeginDestroy()
{
 if(TitleEraseSound) TitleEraseSound->Stop();
	DropThumbReadback(); // SAVE-THUMB-20261125
	if (ActivationHandle.IsValid() && FSlateApplication::IsInitialized()) FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(ActivationHandle);
	if (PreExitHandle.IsValid()) { FCoreDelegates::OnEnginePreExit.Remove(PreExitHandle); PreExitHandle.Reset(); } // REVIEW2-20261124
	if (CloseHandle.IsValid() && CloseViewport.IsValid()) CloseViewport->OnCloseRequested().Remove(CloseHandle);
	CloseHandle.Reset();
	Super::BeginDestroy();
}

bool US47Flow::SelfCheckOnFreeform(const TCHAR* Cmd)
{
	if (!Cmd) return false;
	if (FParse::Param(Cmd, TEXT("S47Freeform"))) return true;
	// (with -S47Title the self check stays on the title: the delivery's candidate run, -S47Title -S47SelfTest -S47SmokeTest)
	return FParse::Param(Cmd, TEXT("S47SelfTest")) && FParse::Param(Cmd, TEXT("S47SmokeTest")) && !FParse::Param(Cmd, TEXT("S47Title"));
}

namespace
{
	// Never treat an unknown world, or a torn county record, as a pre-migration case.
	enum class ECaseMap { Legacy, County, Unsupported };
	ECaseMap CaseMap(const S47J::FObj& State)
	{
		if (!State) return ECaseMap::Unsupported;
		const FString Id = S47J::Str(State, TEXT("world"));
		if (Id == TEXT("caliche_e"))
		{
			if (State->HasTypedField<EJson::Number>(TEXT("worldRev")) && S47J::Num(State, TEXT("worldRev")) == 1.
				&& S47J::Str(State, TEXT("sessionMode")) == TEXT("freeform")
				&& S47J::Str(State, TEXT("checkpoint")) == TEXT("freeform") && S47J::Obj(State, TEXT("pose"))
				&& S47J::Str(State,TEXT("area")) == TEXT("saro") && S47J::Str(State,TEXT("truck")) == TEXT("saro")
				&& S47J::Str(S47J::Obj(State,TEXT("truckPose")), TEXT("at")) == TEXT("saro")
				&& S47CountySave::ValidRecord(S47J::Obj(State, TEXT("countyAnchor")))) return ECaseMap::County;
			return ECaseMap::Unsupported;
		}
		if (State->HasField(TEXT("countyAnchor")) || (State->HasField(TEXT("world")) && Id != TEXT("caliche_county_main"))
			|| (State->HasField(TEXT("worldRev")) && (!State->HasTypedField<EJson::Number>(TEXT("worldRev"))
				|| S47J::Num(State, TEXT("worldRev")) != 1.))) return ECaseMap::Unsupported;
		return ECaseMap::Legacy;
	}

	// An absolute travel URL carries only a nonce. Never take a save path or case replacement
	// instruction from a URL. The in-memory request is private to this game instance (also in PIE).
	struct FCountyTravel
	{
		FString Token;
		FString Target;
		US47Flow::FStart Start;
		FString SelectedId;
	};
#if WITH_DEV_AUTOMATION_TESTS
	// The isolated cold test spans two Flows. The chosen slot may rotate again
	// during restoration. Keep the exact input to StartGame, not another disk read.
	struct FCountyContinueProof
	{
		FString Before, Selected;
		S47J::FObj Input;
	};
	FCountyContinueProof CountyContinue;
#endif
	TMap<TWeakObjectPtr<UGameInstance>, FCountyTravel> CountyTravels;

	bool TravelToCase(UWorld* World, const TCHAR* Target, const US47Flow::FStart& Start, const FString& SelectedId = FString())
	{
		UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
		if (!Instance || !World->IsGameWorld()) return false;
		for (auto It = CountyTravels.CreateIterator(); It; ++It)
			if (!It.Key().IsValid()) It.RemoveCurrent();
		const FString Token = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		CountyTravels.Add(Instance, FCountyTravel{Token, Target, Start, SelectedId});
		UGameplayStatics::OpenLevel(World, FName(Target), true,
			TEXT("game=/Script/Signal47.S47GameMode?S47Transfer=") + Token);
		return true;
	}

	// The recorded pose alone cannot establish contact (a saved transform can be in midair).
	// Sample under both axles, not the vehicle itself, from the live level collision.
	bool CountyParkingSupported(UWorld* World, const S47CountySave::FPose& Pose)
	{
		bool bHasGarageSlab = false;
		FBox SlabBox(ForceInitToZero);
		if (ULevel* Saro = S47CountyMap::FindLayer(World, S47CountyMap::Saro))
		{
			for (const AActor* Actor : Saro->Actors)
			{
				if (!IsValid(Actor) || !Actor->ActorHasTag(TEXT("S47SaroPart.eastwing.EastWingProp_71_SM_EW_GarageSlab"))) continue;
				if (const auto* Mesh = Cast<UStaticMeshComponent>(Actor->GetRootComponent());
					Mesh && Mesh->IsRegistered() && Mesh->IsVisible())
				{
					SlabBox = Mesh->Bounds.GetBox();
					bHasGarageSlab = true;
				}
				break;
			}
		}
		const FVector Center = S47Three::ToUE(Pose.Truck);
		const FVector Axis(-FMath::Sin(Pose.Heading), -FMath::Cos(Pose.Heading), 0.);
		const FVector Up(0.,0.,55.);
		for (double Offset : {-120., 120.})
		{
			const FVector Point = Center + Axis * Offset;
			if (bHasGarageSlab && Point.X >= SlabBox.Min.X && Point.X <= SlabBox.Max.X
				&& Point.Y >= SlabBox.Min.Y && Point.Y <= SlabBox.Max.Y
				&& FMath::Abs(SlabBox.Max.Z - Point.Z) <= 25.)
			{
				continue;
			}
			TArray<FHitResult> Hits;
			World->LineTraceMultiByObjectType(Hits, Point + Up, Point - Up,
				FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(S47CountyPark), true));
			if (!Hits.ContainsByPredicate([&](const FHitResult& Hit)
			{
				const AActor* Owner = Hit.GetActor();
				if (!Owner || Hit.bStartPenetrating || Hit.ImpactNormal.Z < .8 || FMath::Abs(Hit.ImpactPoint.Z - Point.Z) > 25.) return false;
				return Owner->GetClass()->GetFName() == TEXT("Landscape") || Owner->GetClass()->GetFName() == TEXT("LandscapeStreamingProxy")
					|| Owner->ActorHasTag(TEXT("S47SaroPart.eastwing.EastWingProp_71_SM_EW_GarageSlab"));
			}))
			{
				UE_LOG(LogS47Flow, Warning, TEXT("S47 County: no parking support at %s, %d hits"), *Point.ToString(), Hits.Num());
				return false;
			}
		}
		return true;
	}

	// Rebuild both conventional pose objects for existing Night, Away and Freeform readers.
	// Work on a private copy. World-space coordinates carried in the file are never authoritative.
	bool ResolveCountyCase(UWorld* World, US47Flow::FStart& Start, S47CountySave::FPose& Pose)
	{
		if (!S47CountySave::Read(World, S47J::Obj(Start.State, TEXT("countyAnchor")), Pose)
			|| !CountyParkingSupported(World, Pose)) return false;
		auto State = S47J::Clone(Start.State);
		const auto Feet = S47J::Obj(State, TEXT("pose"));
		const auto Truck = S47J::Obj(State, TEXT("truckPose"));
		if (!Feet || !Truck) return false;
		auto Apply = [](const S47J::FObj& Obj, const FVector& Point)
		{
			S47J::Set(Obj, TEXT("x"), Point.X);
			S47J::Set(Obj, TEXT("y"), Point.Y);
			S47J::Set(Obj, TEXT("z"), Point.Z);
		};
		Apply(Feet, Pose.Feet);
		Apply(Truck, Pose.Truck);
		S47J::Set(Feet, TEXT("yaw"), Pose.Look);
		S47J::Set(Truck, TEXT("h"), Pose.Heading);
		Start.State = State;
		return true;
	}
}

void US47Flow::StartSaveCompatTicker()
{
	const TWeakObjectPtr<US47Flow> Self = this;
	const double Until = FPlatformTime::Seconds() + 180;
	TSharedRef<double> PlayFor = MakeShared<double>(0);
	TSharedRef<int32> Frames = MakeShared<int32>(0);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self, Until, PlayFor, Frames](float Dt)
	{
		if (!Self.IsValid() || !Self->M) return false;
		if (Self->M->Mode == EMode::Play && !Self->bStarting) { *PlayFor += FMath::Min(Dt, .1f); ++*Frames; }
		if (*PlayFor >= 8 && *Frames >= 240)
		{
			UE_LOG(LogS47Flow, Display, TEXT("S47: save compat PASS: %s session, area %s, clock %s, %d frames"), Self->M->IsFreeform() ? TEXT("Freeform") : TEXT("Story"),
				Self->M->World ? *Self->M->World->Area : TEXT("?"), Self->M->Story ? *Self->M->Story->ClockText(false) : TEXT("?"), *Frames);
			FPlatformMisc::RequestExit(false, TEXT("S47SaveCompatTest"));
			return false;
		}
		if (FPlatformTime::Seconds() > Until)
		{
			UE_LOG(LogS47Flow, Error, TEXT("S47: save compat FAIL: not in play for 8 s within 180 s after opening the save (mode %d)"), int32(Self->M->Mode));
			FPlatformMisc::RequestExitWithStatus(false, 1);
			return false;
		}
		return true;
	}));
}

void US47Flow::Boot()
{
	UWorld* Scene = GameWorld();
	FCountyTravel Pending;
	if (Scene && CountyTravels.RemoveAndCopyValue(Scene->GetGameInstance(), Pending))
	{
		const TCHAR* Nonce = Scene->URL.GetOption(TEXT("S47Transfer="), nullptr);
		if (Nonce && Pending.Token == Nonce && UWorld::RemovePIEPrefix(Scene->GetOutermost()->GetName()) == Pending.Target)
		{
#if WITH_DEV_AUTOMATION_TESTS
			if (FParse::Param(FCommandLine::Get(), TEXT("S47CountyFileTest"))
				&& FParse::Param(FCommandLine::Get(), TEXT("S47CountyTravelTest"))
				&& (Pending.Start.State.IsValid() || FParse::Param(FCommandLine::Get(), TEXT("S47CountyNewTest")))
				&& S47CountyMap::IsCountyE(Scene))
			{
				if (Pending.Start.State)
				{
					CountyContinue.Selected = Pending.SelectedId;
					CountyContinue.Input = Pending.Start.State;
				}
				StoryTitleTestStage = 1;
				UE_LOG(LogS47Flow, Display, TEXT("S47 County file: received validated title transfer"));
			}
#endif
			if (Pending.Start.bMidnight)
			{
				M->Mode = EMode::Title;
				StartMidnight(Pending.Start.bCountyFloor);
				return;
			}
			StartGame(Pending.Start);
			if (FString CompatFile; FParse::Value(FCommandLine::Get(), TEXT("S47SaveCompatTest="), CompatFile))
			{
				StartSaveCompatTicker();
			}
			return;
		}
		UE_LOG(LogS47Flow, Warning, TEXT("S47: discarded stale County travel request"));
	}
	if (FString SnapshotOut; FParse::Value(FCommandLine::Get(), TEXT("S47DumpWorldSnapshot="), SnapshotOut) && !SnapshotOut.IsEmpty())
	{
		FStart S;
		S.bFreeform = true;
		S.bDev = true;
		StartGame(S);
		return;
	}
	const bool bTitle = FParse::Param(FCommandLine::Get(), TEXT("S47Title")) || FParse::Param(FCommandLine::Get(), TEXT("S47MidnightTest"));
	// G2-20261119: -S47SaveCompatTest=<file.json> (a save's file, -UserDir under /tmp): opens that save's state as Continue opens it, in a
	// developer case that is never saved, and after 8 s (240 frames) of play says PASS (the mode, area and clock it came up in) and quits. A save
	// written while Story code existed (Story's session, or Freeform with storyDirector, spine or chapter fields) must open and play.
	if (FString File; FParse::Value(FCommandLine::Get(), TEXT("S47SaveCompatTest="), File))
	{
		FString User, Text; FParse::Value(FCommandLine::Get(), TEXT("UserDir="), User);
		const S47J::FObj Meta = User.StartsWith(TEXT("/tmp/")) && FFileHelper::LoadFileToString(Text, *File) ? S47J::Read(Text) : S47J::FObj();
		const S47J::FObj State = Meta.IsValid() ? S47J::Obj(Meta, TEXT("state")) : S47J::FObj();
		if (!State.IsValid()) { UE_LOG(LogS47Flow, Error, TEXT("S47: save compat FAIL: no save state in %s (or UserDir not under /tmp)"), *File); FPlatformMisc::RequestExitWithStatus(false, 1); return; }
		FStart S; S.bDev = true; S.State = State; S.bFreeform = S47J::Str(State, TEXT("sessionMode"), TEXT("story")) == TEXT("freeform");
		if (CaseMap(State) == ECaseMap::Legacy && S47CountyMap::IsCountyE(Scene))
		{
			if (!TravelToCase(Scene, S47CountyMap::Main, S))
			{
				UE_LOG(LogS47Flow, Error, TEXT("S47: save compat FAIL: could not travel to %s"), S47CountyMap::Main);
				FPlatformMisc::RequestExitWithStatus(false, 1);
			}
			return;
		}
		StartGame(S);
		StartSaveCompatTicker();
		return;
	}
	// D181: a bare -S47SaveCompatTest (no file, as a test chain gives it beside -S47Freeform -S47Relaunched) was not read at all: the run
	// was a plain developer game that never quit (d181 pregate: rc 124 after 2100 s, idle at SARO until 20:08). Now it makes its own
	// Story-era save: a developer Freeform game plays 8 s (240 frames), its save state (GameState, through the JSON text a save file is)
	// gets the fields a save written while Story code existed had (NEW STORY's storyDirector, the spine's SC04/SC08/SC11), and is opened
	// as Continue opens it (LeavePlay, StartGame). It must come up as Freeform and play 8 s more, and its next save drops storyDirector
	// and keeps the old spine as it was (G2-20261119). A FAIL quits with 1 within 240 s a stage; it never hangs. An old Story session's
	// own save still needs the file (=<file.json>).
	if (FParse::Param(FCommandLine::Get(), TEXT("S47SaveCompatTest")))
	{
		FString User; FParse::Value(FCommandLine::Get(), TEXT("UserDir="), User);
		if (!User.StartsWith(TEXT("/tmp/"))) { UE_LOG(LogS47Flow, Error, TEXT("S47: save compat FAIL: a bare -S47SaveCompatTest runs only with -UserDir under /tmp")); FPlatformMisc::RequestExitWithStatus(false, 1); return; }
		FStart S; S.bDev = true; S.bFreeform = true;
		StartGame(S);
		struct FRun { int32 Stage = 0; double PlayFor = 0; int32 Frames = 0; double Until = 0; };
		const TSharedRef<FRun> R = MakeShared<FRun>();
		R->Until = FPlatformTime::Seconds() + 240;
		const TWeakObjectPtr<US47Flow> Self = this;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self, R](float Dt)
		{
			if (!Self.IsValid() || !Self->M) return false;
			const auto Fail = [](const FString& Why) { UE_LOG(LogS47Flow, Error, TEXT("S47: save compat FAIL: %s"), *Why); FPlatformMisc::RequestExitWithStatus(false, 1); return false; };
			if (FPlatformTime::Seconds() > R->Until)
				return Fail(FString::Printf(TEXT("not in play for 8 s within 240 s (%s, mode %d)"), R->Stage == 0 ? TEXT("the developer game") : TEXT("the save opened"), int32(Self->M->Mode)));
			if (Self->M->Mode == EMode::Play && !Self->bStarting) { R->PlayFor += FMath::Min(Dt, .1f); ++R->Frames; }
			if (R->PlayFor < 8 || R->Frames < 240) return true;
			const FString Clock = Self->M->Story ? Self->M->Story->ClockText(false) : FString(TEXT("?"));
			const FString Area = Self->M->World ? Self->M->World->Area : FString(TEXT("?"));
			if (R->Stage == 0)
			{
				const S47J::FObj State = S47J::Read(S47J::Write(Self->GameState()));
				if (!State.IsValid() || !Self->M->IsFreeform() || S47J::Str(State, TEXT("sessionMode")) != TEXT("freeform"))
					return Fail(TEXT("the developer game gave no Freeform save state"));
				const S47J::FObj Director = S47J::New();
				S47J::Set(Director, TEXT("v"), 1); S47J::Set(Director, TEXT("act"), TEXT("arrival")); S47J::Set(Director, TEXT("flags"), TArray<FString>{ TEXT("dale_call") });
				S47J::Set(State, TEXT("storyDirector"), Director);
				const S47J::FObj Spine = S47J::New();
				S47J::Set(Spine, TEXT("v"), 1); S47J::Set(Spine, TEXT("sc04"), 2); S47J::Set(Spine, TEXT("sc08"), 1); S47J::Set(Spine, TEXT("sc11"), 0);
				S47J::Set(State, TEXT("spine"), Spine);
				UE_LOG(LogS47Flow, Display, TEXT("S47: save compat: the developer game's save at %s in %s, with storyDirector and spine as a Story-era save had them, opened as Continue opens it"), *Clock, *Area);
				Self->LeavePlay();
				FStart Open; Open.bDev = true; Open.State = State;
				Self->StartGame(Open);
				// StartGame keeps what it opened in Carry; a save it refused leaves the developer game's (which has no spine)
				if (!S47J::Obj(Self->Carry, TEXT("spine")).IsValid()) return Fail(TEXT("the save with Story-era fields was refused"));
				R->Stage = 1; R->PlayFor = 0; R->Frames = 0; R->Until = FPlatformTime::Seconds() + 240;
				return true;
			}
			const S47J::FObj Next = Self->GameState();
			const S47J::FObj Spine = S47J::Obj(Next, TEXT("spine"));
			const bool bFreeform = Self->M->IsFreeform() && S47J::Str(Next, TEXT("sessionMode")) == TEXT("freeform");
			const bool bNoDirector = Next.IsValid() && !Next->HasField(TEXT("storyDirector"));
			const bool bSpineKept = S47J::Int(Spine, TEXT("sc04"), -1) == 2 && S47J::Int(Spine, TEXT("sc08"), -1) == 1 && S47J::Int(Spine, TEXT("sc11"), -1) == 0;
			if (!bFreeform || !bNoDirector || !bSpineKept)
				return Fail(FString::Printf(TEXT("the save with Story-era fields played, but freeform %d, storyDirector dropped %d, spine kept %d"), int32(bFreeform), int32(bNoDirector), int32(bSpineKept)));
			UE_LOG(LogS47Flow, Display, TEXT("S47: save compat PASS: a Freeform save with Story-era fields (storyDirector, spine) opened and played, area %s, clock %s, %d frames; its next save drops storyDirector and keeps the spine"),
				*Area, *Clock, R->Frames);
			FPlatformMisc::RequestExit(false, TEXT("S47SaveCompatTest"));
			return false;
		}));
		return;
	}
 if (FParse::Param(FCommandLine::Get(),TEXT("S47FreeformInWorldTest")) || FParse::Param(FCommandLine::Get(),TEXT("S47FreeformJourneyTest")) || FParse::Param(FCommandLine::Get(),TEXT("S47FreeformTest")) || SelfCheckOnFreeform(FCommandLine::Get()))
 {
  FString User; FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  // D76-MENU: also a DEVELOPER line's relaunch (-S47Relaunched: case 0, never saved), or its Freeform test run came up as Story
  if (User.StartsWith(TEXT("/tmp/")) || FParse::Param(FCommandLine::Get(),TEXT("S47Relaunched")))
  {
   // PEAK-COMES-20261204 (blind critic d254): a -S47Freeform run under a /tmp profile is a developer night (case 0, never saved), and a
   // developer night has no rules (FS47FreeformSession::RulesLive false: no Hive plan, no loud book or budget, no first shift), so the
   // critic's night was not the game's. -S47PlayCase=N (1 to CASES, under /tmp, not a relaunch) starts a real new Freeform game in that
   // case of the /tmp profile, as the title's NEW GAME does (its saves there, any earlier ones archived at the first save).
   FStart S; S.bFreeform=true; int32 PlayCase=0;
   if (User.StartsWith(TEXT("/tmp/")) && !FParse::Param(FCommandLine::Get(),TEXT("S47Relaunched")) && FParse::Value(FCommandLine::Get(),TEXT("S47PlayCase="),PlayCase) && PlayCase>=1 && PlayCase<=S47Saves::CASES)
   { S.CaseId=PlayCase; S.bReplaceCase=true; UE_LOG(LogS47Flow, Display, TEXT("S47: -S47PlayCase=%d: a real Freeform game in case %d of this /tmp profile (the night's rules live)"), PlayCase, PlayCase); }
   else S.bDev=true;
   StartGame(S); return;
  }
  // STORY-OUT-20261123 (slice 3): refused here, a test run goes on below into the old Story prologue; said, so that a self check asked to
  // run on Freeform (-S47SelfTest -S47Freeform, AS47HUD::FinishSmokeTest's session line) is not read as one. GATE-FREEFORM-20261124: the
  // gate's self check (-S47SelfTest -S47SmokeTest) is asked to run on Freeform without -S47Freeform too (SelfCheckOnFreeform); the gate
  // gives -UserDir under /tmp, so it starts here, and a run without that gets the session line's FAIL
  if (!bTitle) { UE_LOG(LogS47Flow, Warning, TEXT("S47: a Freeform test start needs -UserDir under /tmp or -S47Relaunched (UserDir %s); this run plays the old Story prologue"), User.IsEmpty() ? TEXT("not given") : *User); }
 }
	if (HasTestFlag() && !bTitle)
	{
		// straight into play, as every test run starts (main.ts devStart: a run that is never saved,
		// unless -S47Case=N gives it a case to save into)
		int32 Case = 0;
		FParse::Value(FCommandLine::Get(), TEXT("S47Case="), Case);
		CaseId = FMath::Clamp(Case, 0, S47Saves::CASES);

		bDevRun = CaseId == 0;
		if (CaseId) Saves.SetActive(CaseId);
		M->Mode = EMode::Play;
		M->Playtime = 0;
		bSoundUnlocked = true;
		PlayInput();
		// (startGame's: a new night for the night's layer, and its log listening once the night has begun)
		// (Night::Restore puts SARO's, the times away, the town's and the phones' back too, in main.ts's order)
		if (M->Night) M->Night->Restore(S47J::FObj());
		FString Jump;
		if (FParse::Value(FCommandLine::Get(), TEXT("S47Jump="), Jump)) { M->Story->bEveningTimeline=FParse::Param(FCommandLine::Get(),TEXT("S47EveningTimeline")); M->Story->bOpeningHeld=false; M->Story->Jump(Jump); }
		// (STORY-OUT 29: the -S47Evening, -S47Evening= and -S47EveningRoute= start is gone; such a run plays the prologue like any other)
		else M->Story->Start();
		// then what is refiled after the story has begun, as the start from the title does
		if (M->SaroNight) M->SaroNight->Restored();
		if (M->Phones) M->Phones->Restored();
		if (M->Away) M->Away->Restored();
		if (M->TownLayer) M->TownLayer->Refile(S47J::FObj());
		if (M->Night) M->Night->Restored();
		if (M->Office) M->Office->Begin(nullptr, false);
		if (M->RoomLights) M->RoomLights->Begin();
		if (M->SkyVisitors) M->SkyVisitors->Begin(nullptr, M->Story->bEveningTimeline);
		if(M->FieldRadio) M->FieldRadio->Begin(nullptr);
		if (M->Life) M->Life->PassageReset(false);
		if (M->PhotoLab) M->PhotoLab->Restore(); // the camera on its bench (Story: chapter one's early camera)

		M->ResetRadio(M->Story ? M->Story->Clock() : 0);
		return;
	}
	// the first title: nothing of the night is heard yet (the room tone starts with the night), and
	// the station behind it is as the night begins (the Prologue's constructor resets it)
	if (M->Audio) M->Audio->Stop(TEXT("room"), 0.f);
	if (M->RoomLights) M->RoomLights->Stop();
	if (M->DevEvents) M->DevEvents->Stop();
	if (M->FieldRadio) M->FieldRadio->Stop();
	if (M->Evening) M->Evening->Stop();
	if (M->Story) M->Story->Reset();
	M->Mode = EMode::Title;
	ShowTitle();
}

void US47Flow::Step(double Dt)
{
 StoryTitleTest(Dt);
	Saves.Pump(); // D203-20261126 (s47.save.AsyncWrite): a background save write done: its sweep and seen.json
	StepThumbReadback(); // SAVE-THUMB-20261125: a save picture on its way back from the GPU
	// REVIEW2-20261124: the window's close request (ExitSave), on the game viewport as it is
	if (GEngine && GEngine->GameViewport && CloseViewport.Get() != GEngine->GameViewport)
	{
		if (CloseHandle.IsValid() && CloseViewport.IsValid()) CloseViewport->OnCloseRequested().Remove(CloseHandle);
		CloseViewport = GEngine->GameViewport;
		CloseHandle = GEngine->GameViewport->OnCloseRequested().AddUObject(this, &US47Flow::OnCloseRequested);
	}
	// VRAM-GUARD-20261123 (review of 4137b6d55): a level the guard held lighter only for a switch's few frames is checked again a few
	// seconds after (a time compare each frame), and the renderer gets the chosen level back when the move up fits
	if (S47VramGuard::SettleDue(FPlatformTime::Seconds()))
	{
		FS47GraphicsSettings Up;
		if (S47VramGuard::Settle(Up) && M && M->Web) M->Web->ApplyGraphicsSettings(Up);
	}
	// VRAM-GUARD-20261124: one line a minute of play with the video memory's numbers, and the pressure step (s47.display.VramLog, VramPressure)
	// TOWN-VRAM-20261124: with the area, the place and the truck, for the line and the early step (s47.display.VramLogArea, VramEarly)
	FS47VramWhere VramWhere;
	if (M && M->World) { VramWhere.Area = &M->World->Area; VramWhere.bDriving = M->World->bDriving; }
	if (M && M->Player) { VramWhere.X = M->Player->Pos.X; VramWhere.Z = M->Player->Pos.Z; }
	S47VramGuard::Watch(FPlatformTime::Seconds(), M && M->Mode == EMode::Play, VramWhere);
	// MENU-V2-20261127: the menu's dimmer stars never outlive the title
	if (M->Mode != EMode::Title && M->Life && M->Life->Sky.IsValid() && M->Life->Sky->MenuStarDim != 0) M->Life->Sky->MenuStarDim = 0;
	// MENU-SHOTS2-20261202: nor do the menu shots' fade, inside flag and lights, whatever way the title was left
	if (M->Mode != EMode::Title) MenuShotClear();
	if (M->Mode == EMode::Title)
	{
		TitleCam(M->T);
		// (a panel closed over the title gives the keys back to the game: they go back to the title)
		APlayerController* PC = M->Hud ? M->Hud->GetOwningPlayerController() : nullptr;
		if (PC && TitleEl.IsValid() && !M->UI->Modal() && !PC->bShowMouseCursor)
		{
			FInputModeUIOnly Mode;
			Mode.SetWidgetToFocus(TitleEl);
			Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PC->SetInputMode(Mode);
			PC->bShowMouseCursor = true;
			StaticCastSharedPtr<SS47Title>(TitleEl)->FocusMenu();
		}
	}
	if (M->Midnight) return;
	if (M->IsFreeform() && M->Freeform && M->Freeform->Dead() && (!bDeathShown || !M->ModalOpen()))
 {
  bDeathShown=true;
  M->UI->Open(S47Kit::Shell(M->UI,TEXT("FREEFORM / CONTACT LOST"),S47Kit::Col({
   S47Kit::Text(TEXT("This assignment uses death and reload. Continue from the latest successful save.")),
   S47Kit::Button(TEXT("Load last save"),[this] { if (const auto Last=Saves.Latest(CaseId)) OpenSave(*Last); else ToTitle(); },true),
   S47Kit::Button(TEXT("Return to title"),[this] { ToTitle(); })
  }),800));
 }
 // Never replace the pre-contact save with a dead session.
 if (M->IsFreeform() && M->Freeform && M->Freeform->Dead()) return;
	// SAVE-SARO-20261108: leaving the station files the log once (before the routine autosave, which it then stands in for)
	StepDeparture(Dt);
 // frame(): right after the frame, so the save's picture is this frame
	FlushAutosave();
}

// ---------- the title camera ----------

void US47Flow::TitleCam(double T)
{
	// main.ts titleCam: from (-22.5, 2, 70) towards (2, 9, -60), drifting
	if (!TitleCamera || bInRadioStudio) return;
	FVector From(-22.5 + FMath::Sin(T * 0.05) * 2.2, 2.0 + FMath::Sin(T * 0.08) * 0.15, 70 - FMath::Sin(T * 0.04) * 3);
	FVector Look(2 + FMath::Sin(T * 0.03) * 4, 9, -60);
	float ShotFov = BaseFov;
	if (!MenuShotCam(T, From, Look, ShotFov)) ShotFov = BaseFov;
	const double Dx = Look.X - From.X, Dy = Look.Y - From.Y, Dz = Look.Z - From.Z;
	TitleCamera->SetActorLocationAndRotation(S47Three::ToUE(From), S47Three::CameraRotation(FMath::Atan2(-Dx, -Dz), FMath::Atan2(Dy, FMath::Sqrt(Dx * Dx + Dz * Dz))));
	if (M && M->Web && M->Mode == EMode::Title && !bInRadioStudio) M->Web->SetPlayerEye(TitleCamera->GetActorLocation());
	FVector2D Size(16, 9);
	if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
	TitleCamera->GetCameraComponent()->SetFieldOfView(S47Three::HorizontalFov(ShotFov, float(Size.X / FMath::Max(1.0, Size.Y))));
	// MENU-V2-20261127: the menu's own grade on its own camera (see CVarMenuSkyLift), and its stars a touch dimmer
	const bool bV2 = SS47Title::V2();
	const float Lift = bV2 ? FMath::Clamp(CVarMenuSkyLift.GetValueOnGameThread(), 0.f, 2.f) : 0.f;
	UCameraComponent* Cam = TitleCamera->GetCameraComponent();
	FPostProcessSettings& PP = Cam->PostProcessSettings;
	PP.bOverride_ColorGainShadows = Lift > 0.f;
	PP.ColorGainShadows = FVector4(1.0 + .10 * Lift, 1.0 + .22 * Lift, 1.0 + .62 * Lift, 1.0 + .32 * Lift);
	PP.bOverride_ColorGainHighlights = Lift > 0.f;
	PP.ColorGainHighlights = FVector4(1.0 + .06 * Lift, 1.0 + .01 * Lift, 1.0 - .08 * Lift, 1.0);
	// MENU-SHOTS3-20261202: the window shot (s47.ui.MenuShots) only: the dark outside through the glass reads cool blue, the lamp stays warm
	const float Cool = GMenuShotInside ? FMath::Clamp(CVarMenuShotsInsideCool.GetValueOnGameThread(), 0.f, 2.f) : 0.f;
	if (Cool > 0.f)
	{
		PP.bOverride_ColorGainShadows = true;
		PP.ColorGainShadows = FVector4(PP.ColorGainShadows.X * (1.0 - .2 * Cool), PP.ColorGainShadows.Y * (1.0 - .04 * Cool), PP.ColorGainShadows.Z * (1.0 + .3 * Cool), PP.ColorGainShadows.W);
		PP.bOverride_ColorSaturationShadows = true;
		PP.ColorSaturationShadows = FVector4(1, 1, 1, 1.0 + .25 * Cool);
		PP.bOverride_ColorGainHighlights = true;
		PP.ColorGainHighlights = FVector4(PP.ColorGainHighlights.X * (1.0 + .04 * Cool), PP.ColorGainHighlights.Y, PP.ColorGainHighlights.Z * (1.0 - .04 * Cool), 1.0);
		// the sodium lamps out on the array are midtones: a little cooler, so the night outside reads blue against the warm desk
		PP.bOverride_ColorGainMidtones = true;
		PP.ColorGainMidtones = FVector4(1.0 - .1 * Cool, 1.0 - .02 * Cool, 1.0 + .14 * Cool, 1.0);
	}
	else PP.bOverride_ColorSaturationShadows = PP.bOverride_ColorGainMidtones = false;
	Cam->PostProcessBlendWeight = Lift > 0.f || Cool > 0.f ? 1.f : 0.f;
	if (M && M->Life && M->Life->Sky.IsValid()) M->Life->Sky->MenuStarDim = bV2 ? FMath::Clamp(double(CVarMenuStarDim.GetValueOnGameThread()), 0.0, 0.6) : 0.0;
}

// MENU-SHOTS-20261202: the shot for time T (false: s47.ui.MenuShots 0, the caller keeps the single drifting camera). Each shot drifts
// slowly from its first eye/aim to its second over the hold; the last .7 s fades to black and the next shot fades in from it.
bool US47Flow::MenuShotCam(double T, FVector& From, FVector& Look, float& Fov)
{
	struct FShot { FVector F0, F1, L0, L1; float ShotFov; bool bInside; };
	APlayerController* PC = M && M->Hud ? M->Hud->GetOwningPlayerController() : nullptr;
	APlayerCameraManager* PCM = PC ? PC->PlayerCameraManager.Get() : nullptr;
	if (CVarMenuShots.GetValueOnGameThread() == 0)
	{
		MenuShotClear();
		return false;
	}
	// MENU-SHOTS2-20261202 (review): the shots keep their own clock, held while the opening card or any panel is over the title, so
	// no fade or cut runs behind the opening choice or the settings; the shot holds still and clear until they are gone
	const bool bHeld = (Opening && Opening->Active()) || (M && M->UI && M->UI->Modal());
	if (MenuShotLastT >= 0 && !bHeld) MenuShotClock += FMath::Clamp(T - MenuShotLastT, 0.0, .25);
	MenuShotLastT = T;
	const double Now = T;
	T = MenuShotClock;
	TArray<FShot> Shots;
	const FString Custom = CVarMenuShotsCams.GetValueOnGameThread();
	TArray<FString> Parts;
	Custom.ParseIntoArray(Parts, TEXT(";"));
	for (const FString& Part : Parts)
	{
		TArray<FString> N; Part.ParseIntoArrayWS(N);
		if (N.Num() < 7) continue;
		auto V = [&N](int32 I) { return FCString::Atod(*N[I]); };
		const FVector F(V(0), V(1), V(2)), L(V(3), V(4), V(5));
		const FVector Side = FVector::CrossProduct(L - F, FVector(0, 1, 0)).GetSafeNormal();
		Shots.Add({ F, F + Side * .35 + (L - F).GetSafeNormal() * .4, L, L + Side * .6, float(V(6)), N.Num() > 7 && N[7] == TEXT("1") });
	}
	if (Shots.Num() == 0)
	{
		// A: the control room's window (FS47ArrayShot::WINDOW_EYE0 is at the glass), from a step behind it at the desk, out at the array
		// (MENU-SHOTS3: lower and a little further back, the desk with its lamp under the window as in the concept)
		// (MENU-SHOTS4: narrower, a little to the left and down, the dish in the window larger and the lamp on the desk in the frame)
		// (MENU-SHOTS5: seated lower, turned left so the white computer stands under the menu, a dish large in the window, the lamp in the frame)
		Shots.Add({ FVector(-0.75, 1.3, -1.95), FVector(-0.6, 1.3, -2.46), FVector(-22, 4, -48), FVector(-21.45, 4, -48.25), 44.f, true });
		// B: low on the road west of the building (the old view's road, nearer), the building and fence on the right, up at the dishes
		// (MENU-SHOTS3: narrower, the dishes larger, the aim a little right so the left third stays sky and road)
		Shots.Add({ FVector(-24, 1.1, 28), FVector(-24, 1.15, 22), FVector(2, 12.5, -60), FVector(4, 12.8, -60), 40.f, false });
		// C: one dish close, its structure against the sky
		// (MENU-SHOTS4: a step to the west, so the lamp post at the right edge falls out of the frame)
		// (MENU-SHOTS5: the aim a little left, so the dish's top stands clear of the title)
		Shots.Add({ FVector(-25.8, 1.5, -28), FVector(-25.2, 1.6, -30), FVector(-7.6, 11.5, -67.4), FVector(-6.6, 11.8, -67.4), 40.f, false });
		// D: the old wide view (main.ts titleCam), lower and turned a little towards the building so the road's empty foreground is less
		// (MENU-SHOTS3: closer and narrower, the dishes larger)
		// (MENU-SHOTS5: back to round 3's view, aimed a little higher so the empty road in front is less; round 4's dark dishes behind the fence read worse)
		Shots.Add({ FVector(-21, 1.15, 56), FVector(-20, 1.2, 53), FVector(7, 7.5, -20), FVector(9, 7.5, -20), 33.f, false });
	}
	const double Hold = 14.0, FadeT = .7;
	const int32 I = int32(FMath::Fmod(FMath::Max(T, 0.0) / Hold, double(Shots.Num())));
	const double K = FMath::Fmod(FMath::Max(T, 0.0), Hold) / Hold;
	const double E = K * K * (3 - 2 * K) * .6 + K * .4;
	const FShot& S = Shots[I];
	From = FMath::Lerp(S.F0, S.F1, E) + FVector(0, FMath::Sin(T * 0.7) * 0.01, 0);
	Look = FMath::Lerp(S.L0, S.L1, E);
	Fov = S.ShotFov;
	GMenuShotInside = S.bInside;
	const double Local = K * Hold;
	const float Black = bHeld ? 0.f : float(FMath::Max(FMath::Clamp(1.0 - Local / FadeT, 0.0, 1.0), FMath::Clamp((Local - (Hold - FadeT)) / FadeT, 0.0, 1.0)));
	if (PCM) { PCM->SetManualCameraFade(Black, FLinearColor::Black, false); bMenuShotFade = true; }
	{
		// CLOUD-DOTS-20261203: a new shot is a camera cut (the temporal history of the clouds starts over instead of filling the checkerboard)
		extern bool S47CloudsQualityOn();
		if (I != MenuShotLastShot) { if (PCM && S47CloudsQualityOn()) PCM->SetGameCameraCutThisFrame(); MenuShotLastShot = I; }
	}
	MenuShotLights(S.bInside, I, From, Look, Now);
	// MENU-TALL-20261203: the Tall One out at the fence in the window shot (s47.menu.TallWatch); placed by the hold's middle view
	MenuTallWatch(S.bInside, (S.F0 + S.F1) * .5, (S.L0 + S.L1) * .5, S.ShotFov, From, Now, int32(FMath::FloorToDouble(FMath::Max(T, 0.0) / (Hold * Shots.Num()))));
	// (a tool run, -S47MenuShotsCapture=<dir>: one picture of each shot halfway through its hold, with the menu, then quit)
	if (!bMenuShotCapRead) { bMenuShotCapRead = true; FParse::Value(FCommandLine::Get(), TEXT("S47MenuShotsCapture="), MenuShotCapDir); }
	if (!MenuShotCapDir.IsEmpty() && T > 20)
	{
		if (MenuShotCapStarted < 0) MenuShotCapStarted = T;
		if (Local > Hold * .5 && Local < Hold * .5 + 1.0 && !MenuShotCapDone.Contains(I) && T - MenuShotCapStarted > 2)
		{
			MenuShotCapDone.Add(I);
			// MENU-SHOTS5-20261202: where the desk's props stand on the picture, and whether they render
			if (S.bInside && PC) for (const auto& Wp : MenuDeskProps) if (const UStaticMeshComponent* Pc = Wp.Get())
			{
				FVector2D Px(-1, -1);
				const bool bOnScreen = PC->ProjectWorldLocationToScreen(Pc->Bounds.GetBox().GetCenter(), Px);
				FString Mats;
				for (int32 Mi = 0; Mi < Pc->GetNumMaterials(); ++Mi) Mats += (Pc->GetMaterial(Mi) ? Pc->GetMaterial(Mi)->GetName() : FString(TEXT("none"))) + TEXT(" ");
				UE_LOG(LogS47Flow, Display, TEXT("S47: menu shots: prop %s on screen %d at %s, visible %d, hidden in game %d, render state %d, proxy %d, mesh render data %d, materials %s"),
					*Pc->GetName(), bOnScreen ? 1 : 0, *Px.ToString(), Pc->IsVisible() ? 1 : 0, Pc->bHiddenInGame ? 1 : 0, Pc->IsRenderStateCreated() ? 1 : 0, Pc->SceneProxy ? 1 : 0,
					Pc->GetStaticMesh() && Pc->GetStaticMesh()->HasValidRenderData() ? 1 : 0, *Mats);
			}
			// MENU-TALL-20261203: where the Tall One stands on the picture
			if (S.bInside && PC && MenuTall && bMenuTallShown)
			{
				FVector2D FeetPx(-1, -1), FacePx(-1, -1);
				const bool bFeetOn = PC->ProjectWorldLocationToScreen(S47Three::ToUE(MenuTallFeet), FeetPx);
				const bool bFaceOn = PC->ProjectWorldLocationToScreen(S47Three::ToUE(MenuTallFeet + FVector(0, 2.15, 0)), FacePx);
				UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: in the picture, feet %d at %s, face %d at %s, %d eye glints drawn"), bFeetOn ? 1 : 0, *FeetPx.ToString(), bFaceOn ? 1 : 0, *FacePx.ToString(), S47EyeGlint::Shown());
			}
			FScreenshotRequest::RequestScreenshot(FPaths::Combine(MenuShotCapDir, FString::Printf(TEXT("menushot-%d.png"), I)), true, false);
			UE_LOG(LogS47Flow, Display, TEXT("S47: menu shots: picture of shot %d at %.1f s"), I, T);
		}
		if (MenuShotCapDone.Num() >= Shots.Num() && Local > Hold * .5 + 2.0) FPlatformMisc::RequestExit(false);
	}
	return true;
}

// MENU-SHOTS2-20261202: the menu-only lights for the shot on now. Inside (the control room's window): a warm lamp low on the desk in front
// and to the right of the eye. Every shot: a slow red lamp on each dish's feed (a small glowing ball, the nearest eight with a little red
// light on the feed). Outdoor: a cool, shadowed fill from high on the west so the dishes' structure reads against the sky (not the sky's
// own light: no atmosphere, no fog scattering). Made the first time, then only turned.
void US47Flow::MenuShotLights(bool bInside, int32 Shot, const FVector& Eye, const FVector& Aim, double T)
{
	AS47Web* W = M ? M->Web.Get() : nullptr;
	if (!W) return;
	// the desk lamp (MENU-SHOTS3-20261202: the real banker's lamp on the desk under the window, the warm light inside its shade, a cup and
	// a file with a pen beside it; placed once where the window shot first stands, seated on what is found under them)
	{
		TArray<FString> N; CVarMenuShotsDesk.GetValueOnGameThread().ParseIntoArrayWS(N);
		const auto Num = [&N](int32 I, double Or) { return N.IsValidIndex(I) ? FCString::Atod(*N[I]) : Or; };
		TArray<FString> P; CVarMenuShotsProps.GetValueOnGameThread().ParseIntoArrayWS(P);
		const auto PNum = [&P](int32 I, double Or) { return P.IsValidIndex(I) ? FCString::Atod(*P[I]) : Or; };
		const float Lumens = float(FMath::Max(0.0, Num(3, 90)));
		const bool bDesk = bInside && Lumens > 0;
		UPointLightComponent* L = MenuDeskLight.Get();
		if (bDesk && !L)
		{
			FVector Fwd = Aim - Eye; Fwd.Y = 0; Fwd = Fwd.GetSafeNormal();
			const FVector Right = FVector::CrossProduct(Fwd, FVector(0, 1, 0)).GetSafeNormal();
			const double DeskY = PNum(4, .8);
			// the desk's top under a point (three metres), or DeskY where nothing is found: the highest top of a piece of furniture (under
			// 4 m across) whose bounds stand over the point, under the eye (the room's parts have no collision on the title, so no trace)
			TInlineComponentArray<UStaticMeshComponent*> Parts(W);
			if (W->SaroLayer)
			{
				if (ULevel* Saro = W->SaroLayer->Get())
				{
					for (AActor* A : Saro->Actors)
					{
						if (!IsValid(A) || A == W || A->IsHidden()) continue;
						TInlineComponentArray<UStaticMeshComponent*> ActorParts(A);
						for (UStaticMeshComponent* Pc : ActorParts)
						{
							if (Pc && Pc->IsVisible() && !Pc->bHiddenInGame) Parts.Add(Pc);
						}
					}
				}
			}
			const auto TopAt = [&Parts, DeskY, &Eye](const FVector& At, FString& What)
			{
				const FVector P = S47Three::ToUE(At);
				double Best = -1;
				What = TEXT("nothing");
				for (const UStaticMeshComponent* Pc : Parts)
				{
					if (!Pc || !Pc->IsRegistered() || !Pc->IsVisible() || Pc->bHiddenInGame || Pc->GetName().StartsWith(TEXT("S47Menu"))) continue;
					const FBox B = Pc->Bounds.GetBox();
					if (P.X < B.Min.X || P.X > B.Max.X || P.Y < B.Min.Y || P.Y > B.Max.Y || B.GetSize().X > 400 || B.GetSize().Y > 400) continue;
					const double Top = S47Three::ToThree(FVector(P.X, P.Y, B.Max.Z)).Y;
					if (Top > .55 && Top < Eye.Y - .15 && Top > Best) { Best = Top; What = Pc->GetName(); }
				}
				return Best > 0 ? Best : DeskY;
			};
			UStaticMesh* LampMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_PI_DeskLamp.retro_office_props_PI_DeskLamp"));
			UStaticMesh* CupMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_Cup.retro_office_props_Cup"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			UStaticMesh* FileMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_File_A.retro_office_props_File_A"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			UStaticMesh* PenMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_Pen_B.retro_office_props_Pen_B"), nullptr, LOAD_NoWarn | LOAD_Quiet);
			// one prop: yaw about three's up, at most MaxSpan wide, its bottom on the desk, centred on the point
			const auto Prop = [this, W](const TCHAR* Name, UStaticMesh* Mesh, const FVector& At, double Yaw, double MaxSpan) -> UStaticMeshComponent*
			{
				if (!Mesh) return nullptr;
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, Name);
				C->SetupAttachment(W->GetRootComponent()); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh);
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetGenerateOverlapEvents(false); C->SetCanEverAffectNavigation(false);
				C->SetCastShadow(true);
				C->RegisterComponent();
				double Mx[16];
				S47Three::Compose(At, S47Three::Euler(0, Yaw, 0), FVector::OneVector, Mx);
				C->SetWorldTransform(S47Three::MatToUE(Mx));
				C->UpdateBounds();
				const FVector Size = C->Bounds.GetBox().GetSize() / 100.0;
				const double Span = FMath::Max(Size.X, Size.Y);
				if (Span > MaxSpan) { C->SetWorldScale3D(C->GetComponentScale() * (MaxSpan / Span)); C->UpdateBounds(); }
				const FBox B = C->Bounds.GetBox(); const FVector Want = S47Three::ToUE(At);
				C->AddWorldOffset(FVector(Want.X - B.GetCenter().X, Want.Y - B.GetCenter().Y, Want.Z - B.Min.Z));
				MenuDeskProps.Add(C);
				return C;
			};
			FString What;
			FVector LampAt = Eye + Fwd * Num(0, .95) + Right * Num(1, .42);
			LampAt.Y = TopAt(LampAt, What);
			// the shade turned to the eye: at yaw 0 the lamp's shade stands 11 cm towards -z of its foot (S47Office's OperationsDeskLight)
			FVector ToEye = Eye - LampAt; ToEye.Y = 0; ToEye = ToEye.GetSafeNormal();
			// (MENU-SHOTS5-20261202: turned .9 rad off the eye, so the shade reads as a lamp, not a lit bar along the sill)
			const double LampYaw = FMath::Atan2(-ToEye.X, -ToEye.Z) + .9;
			const UStaticMeshComponent* LampProp = Prop(TEXT("S47MenuDeskLampProp"), LampMesh, LampAt, LampYaw, .55);
			const bool bLamp = LampProp != nullptr;
			if (LampProp) UE_LOG(LogS47Flow, Display, TEXT("S47: menu shots: the lamp's bounds %s .. %s (three)"), *S47Three::ToThree(LampProp->Bounds.GetBox().Min).ToString(), *S47Three::ToThree(LampProp->Bounds.GetBox().Max).ToString());
			FString CupWhat, FileWhat;
			FVector CupAt = Eye + Fwd * PNum(0, .9) + Right * PNum(1, -.32); CupAt.Y = TopAt(CupAt, CupWhat);
			FVector FileAt = Eye + Fwd * PNum(2, .82) + Right * PNum(3, .02); FileAt.Y = TopAt(FileAt, FileWhat);
			Prop(TEXT("S47MenuDeskCup"), CupMesh, CupAt, LampYaw + 2.1, .12);
			if (UStaticMeshComponent* File = Prop(TEXT("S47MenuDeskFile"), FileMesh, FileAt, LampYaw + .18, .34))
				Prop(TEXT("S47MenuDeskPen"), PenMesh, FVector(FileAt.X, S47Three::ToThree(File->Bounds.GetBox().Max).Y, FileAt.Z) + Right * .05, LampYaw + 1.2, .15);
			L = NewObject<UPointLightComponent>(W, TEXT("S47MenuDeskLamp"));
			L->SetupAttachment(W->GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
			L->SetIntensityUnits(ELightUnits::Lumens); L->SetLightColor(FLinearColor(1.f, .62f, .3f));
			L->SetAttenuationRadius(160); L->SetSourceRadius(2); L->SetSoftSourceRadius(3);
			L->SetCastShadows(true); L->SetVolumetricScatteringIntensity(0); L->SetSpecularScale(.2f); // (MENU-SHOTS5: .2, was .6: its bright dot in the glass; reach 1.6 m, was 3.2: the pool on the desk, not the computer)
			L->RegisterComponent();
			// inside the shade, under its top: the shade's own shadow keeps the light on the desk, off the glass and the ceiling
			const FVector Bulb = LampAt + FVector(-.11 * FMath::Sin(LampYaw), Num(2, .2), -.11 * FMath::Cos(LampYaw));
			L->SetWorldLocation(S47Three::ToUE(bLamp ? Bulb : LampAt + FVector(0, .3, 0)));
			MenuDeskLight = L;
			UE_LOG(LogS47Flow, Display, TEXT("S47: menu shots: the desk lamp %s at %s on %s, the cup at %s on %s, the file at %s on %s (eye %s), %d props"),
				bLamp ? TEXT("prop") : TEXT("(no mesh: light only)"), *LampAt.ToString(), *What, *CupAt.ToString(), *CupWhat, *FileAt.ToString(), *FileWhat, *Eye.ToString(), MenuDeskProps.Num());
		}
		for (const auto& C : MenuDeskProps) if (UStaticMeshComponent* Pc = C.Get()) if (Pc->IsVisible() != bDesk) Pc->SetVisibility(bDesk);
		if (L)
		{
			if (L->IsVisible() != bDesk) L->SetVisibility(bDesk);
			// a bulb's small breath, never a flicker
			if (bDesk) L->SetIntensity(Lumens * float(1.0 + .015 * FMath::Sin(T * 2.3)));
		}
	}
	// the dishes' red lamps
	{
		FS47DishArray* D = M->SaroNight && M->SaroNight->Dishes.IsValid() ? M->SaroNight->Dishes.Get() : nullptr;
		const float Level = FMath::Clamp(CVarMenuShotsBeacons.GetValueOnGameThread(), 0.f, 3.f);
		const int32 Count = D && Level > 0 ? D->Dishes.Num() : 0;
		if (Count > 0 && MenuBeaconBalls.Num() == 0)
		{
			UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
			UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Unlit_Opaque.M_Web_Unlit_Opaque"));
			for (int32 I = 0; Ball && Base && I < Count; ++I)
			{
				// each ball its own material: each lamp keeps its own dish's phase
				UMaterialInstanceDynamic* Own = UMaterialInstanceDynamic::Create(Base, W);
				// unlit, as the room's indicator lamps are (S47IndicatorLighting): its colour is its light
				Own->SetVectorParameterValue(TEXT("Color"), FLinearColor::Black); Own->SetScalarParameterValue(TEXT("UseMap"), 0.f);
				Own->SetScalarParameterValue(TEXT("UseInstanceColor"), 0.f); Own->SetScalarParameterValue(TEXT("Untonemapped"), 0.f);
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("S47MenuBeacon%d"), I));
				C->SetupAttachment(W->GetRootComponent()); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Ball); C->SetMaterial(0, Own);
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false);
				C->RegisterComponent();
				MenuBeaconBalls.Add(C);
			}
			// (review: without the mesh or material no balls are made, so the lights wait too; else they would be added every frame)
			for (int32 I = 0; Ball && Base && I < FMath::Min(8, Count); ++I)
			{
				UPointLightComponent* L = NewObject<UPointLightComponent>(W, *FString::Printf(TEXT("S47MenuBeaconLight%d"), I));
				L->SetupAttachment(W->GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
				L->SetIntensityUnits(ELightUnits::Lumens); L->SetLightColor(FLinearColor(1.f, .1f, .05f));
				L->SetAttenuationRadius(700); L->SetSourceRadius(15); L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(0);
				L->RegisterComponent();
				MenuBeaconLights.Add(L);
			}
		}
		TArray<TPair<double, int32>> Near;
		for (int32 I = 0; I < MenuBeaconBalls.Num(); ++I)
		{
			UStaticMeshComponent* C = MenuBeaconBalls[I].Get();
			if (!C) continue;
			const bool bOn = D && Level > 0 && D->Dishes.IsValidIndex(I);
			if (C->IsVisible() != bOn) C->SetVisibility(bOn);
			if (!bOn) continue;
			// MENU-SHOTS3-20261202: on the top of the rim (every shot sees the dishes from behind, and the bowl hid the lamp over the feed)
			const double Sc = D->Dishes[I].Scale;
			const FVector At = MenuBeaconAt(*D, I);
			C->SetWorldLocationAndRotation(S47Three::ToUE(At), FQuat::Identity);
			// (MENU-SHOTS5-20261202: never wider than about .7 degrees from the eye, so the near dish in the window shot keeps a small lamp)
			const double Far = FVector::Dist(At, Eye) * .012;
			C->SetWorldScale3D(FVector(FMath::Min(double(FMath::Clamp(CVarMenuShotsBeaconSize.GetValueOnGameThread(), .05f, 8.f) * Sc), Far)));
			// a slow beacon: a soft rise and fall about every five seconds, dark for part of it
			const double S = FMath::Max(0.0, FMath::Sin(T * 1.25 + D->Dishes[I].Phase));
			const double B = .08 + .92 * S * S;
			if (UMaterialInstanceDynamic* Own = Cast<UMaterialInstanceDynamic>(C->GetMaterial(0))) Own->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, .07f, .035f) * float(B * 5.0 * Level));
			Near.Add({ FVector::DistSquared(At, Eye), I });
		}
		Near.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });
		// (once per shot: how many lamps stand inside a 25 degree cone of the aim, and the nearest)
		if (MenuBeaconSaidShot != Shot && Near.Num() > 0)
		{
			MenuBeaconSaidShot = Shot;
			const FVector Dir = (Aim - Eye).GetSafeNormal();
			int32 InView = 0;
			for (const TPair<double, int32>& Nr : Near) if (FVector::DotProduct((MenuBeaconAt(*D, Nr.Value) - Eye).GetSafeNormal(), Dir) > FMath::Cos(FMath::DegreesToRadians(25.0))) ++InView;
			const UStaticMeshComponent* First = MenuBeaconBalls[Near[0].Value].Get();
			UE_LOG(LogS47Flow, Display, TEXT("S47: menu shots: shot %d, %d red lamps on the dishes (%d in view), %d lights; the nearest at %s, %.1f m from the eye, %s"), Shot, Near.Num(), InView, MenuBeaconLights.Num(),
				First ? *S47Three::ToThree(First->GetComponentLocation()).ToString() : TEXT("-"), FMath::Sqrt(Near[0].Key), First && First->IsVisible() ? TEXT("shown") : TEXT("hidden"));
		}
		for (int32 K = 0; K < MenuBeaconLights.Num(); ++K)
		{
			UPointLightComponent* L = MenuBeaconLights[K].Get();
			if (!L) continue;
			const bool bOn = Near.IsValidIndex(K);
			if (L->IsVisible() != bOn) L->SetVisibility(bOn);
			if (!bOn) continue;
			const int32 I = Near[K].Value;
			const double S = FMath::Max(0.0, FMath::Sin(T * 1.25 + D->Dishes[I].Phase));
			L->SetWorldLocation(S47Three::ToUE(MenuBeaconAt(*D, I) + FVector(0, .6 * D->Dishes[I].Scale, 0)));
			// (MENU-SHOTS5-20261202: 350 lm, was 900: the red light on the rims bloomed amber on the dish tops)
			L->SetIntensity(float((.05 + .95 * S * S) * 350.0 * Level));
		}
	}
	// the cool fill on the outdoor shots
	{
		const float Lux = FMath::Max(0.f, CVarMenuShotsRim.GetValueOnGameThread());
		const bool bRim = !bInside && Lux > 0;
		UDirectionalLightComponent* R = MenuRimLight.Get();
		if (bRim && !R)
		{
			R = NewObject<UDirectionalLightComponent>(W, TEXT("S47MenuRim"));
			R->SetupAttachment(W->GetRootComponent()); R->SetMobility(EComponentMobility::Movable);
			R->SetCastShadows(true); R->SetAtmosphereSunLight(false); R->SetForwardShadingPriority(-1);
			R->SetVolumetricScatteringIntensity(0.f); R->SetSpecularScale(.5f); R->SetLightSourceAngle(2.f);
			R->SetLightColor(FLinearColor(.42f, .55f, 1.f));
			R->RegisterComponent();
			MenuRimLight = R;
		}
		if (R)
		{
			if (R->IsVisible() != bRim) R->SetVisibility(bRim);
			const float Close = FMath::Max(0.f, CVarMenuShotsFillClose.GetValueOnGameThread());
			const float Road = FMath::Max(0.f, CVarMenuShotsFillRoad.GetValueOnGameThread());
			// MENU-SHOTS5-20261202: the road and the wide shot get the same fill from the camera's side, so the dishes are no black shapes
			const float Side = Shot == 2 ? Close : (Shot == 1 || Shot == 3) ? Road : 0.f;
			if (bRim && Side > 0)
			{
				// MENU-SHOTS3-20261202: the close dish from the camera's side, a little from above and the right, so its face parts from the sky
				FVector Fwd = Aim - Eye; Fwd.Y = 0; Fwd = Fwd.GetSafeNormal();
				const FVector Right = FVector::CrossProduct(Fwd, FVector(0, 1, 0)).GetSafeNormal();
				R->SetWorldRotation(S47Three::DirToUE((Fwd - Right * .35 + FVector(0, -.3, 0)).GetSafeNormal()).Rotation());
				R->SetIntensity(Side);
			}
			else if (bRim)
			{
				// from high on the west and a little behind the dishes (three's -x, -z): it glances off the dishes' rims and the towers' sides
				R->SetWorldRotation(S47Three::DirToUE(FVector(.62, -.55, .38).GetSafeNormal()).Rotation());
				R->SetIntensity(Lux);
			}
		}
	}
}

// MENU-SHOTS3-20261202: where a dish's red lamp sits on the title: on the top of its rim (s47.ui.MenuShotsBeaconAt 1), else over the feed
FVector US47Flow::MenuBeaconAt(const FS47DishArray& D, int32 I)
{
	const double Sc = D.Dishes.IsValidIndex(I) ? D.Dishes[I].Scale : 1.0;
	return CVarMenuShotsBeaconAt.GetValueOnGameThread() != 0 ? D.RimTopAt(I) + FVector(0, .25 * Sc, 0) : D.BeaconAt(I) + FVector(0, 1.4 * Sc, 0);
}

// MENU-TALL-20261203: where the Tall One stands in the window shot, from the shot's own view (EyeMid, AimMid: the middle of its drift; FovV
// the vertical field, three.js): out on the ground just inside the array's fence (arrayLayout.ts FENCE_Z -20, S47ArrayFence; the array is
// to -z of it), right of the near dish's tower, its chest about a sixth of the picture in from the right edge and its feet a little under
// the horizon. The ground is the walker's own floor there (the title's parts have no collision to trace). Facing the window.
bool US47Flow::MenuTallPlace(const FVector& EyeMid, const FVector& AimMid, float FovV)
{
	AS47Walker* Walker = M ? M->Player.Get() : nullptr;
	if (!Walker) return false;
	constexpr double TallFenceZ = -20.0, TallChest = 1.45, TallFace = 2.15;
	// MENU-TALL2-20261203: on the picture, its chest over the lit tower base right of the near tower (0.9.238's capture: about .845 of the
	// width, .50 to .57 of the height down), its face a little under the horizon, its feet just in front of the fence so the lit chain-link
	// and base stand behind its head and torso
	TArray<FString> AtNums; CVarMenuTallWatchAt.GetValueOnGameThread().ParseIntoArrayWS(AtNums);
	const auto AtNum = [&AtNums](int32 Ix, double Or) { return AtNums.IsValidIndex(Ix) ? FCString::Atod(*AtNums[Ix]) : Or; };
	const double WantX = FMath::Clamp(AtNum(0, .69), -.95, .95), WantFaceY = FMath::Clamp(AtNum(1, -.06), -.95, .95);
	// MENU-TALL-SAVE-20261203: beyond the fence by the newest save's week (s47.menu.TallWatchSave), else the cvar's own front
	const double FrontM = S47MenuTallSaveLocal::GMtsFront < 1e6 ? S47MenuTallSaveLocal::GMtsFront : FMath::Clamp(AtNum(2, .55), -4.0, 6.0);
	const FVector ViewFwd = (AimMid - EyeMid).GetSafeNormal();
	const FVector ViewRight = FVector::CrossProduct(ViewFwd, FVector(0, 1, 0)).GetSafeNormal();
	const FVector ViewUp = FVector::CrossProduct(ViewRight, ViewFwd).GetSafeNormal();
	FVector Flat(ViewFwd.X, 0, ViewFwd.Z);
	if (ViewRight.IsNearlyZero() || !Flat.Normalize()) return false;
	FVector2D ViewSize(16, 9);
	if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(ViewSize);
	const double TanV = FMath::Tan(FMath::DegreesToRadians(double(FMath::Clamp(FovV, 5.f, 120.f))) * .5);
	const double TanH = TanV * (ViewSize.X / FMath::Max(1.0, ViewSize.Y));
	// normalised device x and y of a point (three metres) in this view; false behind the eye
	const auto Ndc = [&](const FVector& P, double& OutX, double& OutY)
	{
		const FVector Rel = P - EyeMid;
		const double Depth = FVector::DotProduct(Rel, ViewFwd);
		if (Depth < .5) return false;
		OutX = FVector::DotProduct(Rel, ViewRight) / (Depth * TanH);
		OutY = FVector::DotProduct(Rel, ViewUp) / (Depth * TanV);
		return true;
	};
	const FS47DishArray* Dishes = M->SaroNight && M->SaroNight->Dishes.IsValid() ? M->SaroNight->Dishes.Get() : nullptr;
	double BestScore = 1e9;
	bool bAny = false;
	for (double Col = WantX - .2; Col <= WantX + .2; Col += .01)
	{
		const FVector Dir = (Flat + ViewRight * (Col * TanH)).GetSafeNormal();
		for (double Dist = 6; Dist <= 45; Dist += .1)
		{
			const FVector At = EyeMid + Dir * Dist;
			// in front of the fence (FrontM metres on the building's side, within 35 cm), its lit chain-link behind it
			if (FMath::Abs(At.Z - (TallFenceZ + FrontM)) > .35) continue;
			const double Ground = Walker->GroundAt(At.X, At.Z, EyeMid.Y + 8);
			if (!FMath::IsFinite(Ground) || Ground > EyeMid.Y + 1 || Ground < EyeMid.Y - 8) continue;
			const FVector Foot(At.X, Ground, At.Z);
			double ChestX, ChestY, FootX, FootY, FaceX, FaceY;
			if (!Ndc(Foot + FVector(0, TallChest, 0), ChestX, ChestY) || !Ndc(Foot, FootX, FootY) || !Ndc(Foot + FVector(0, TallFace, 0), FaceX, FaceY)) continue;
			if (FMath::Abs(ChestX) > .93 || FMath::Abs(FaceX) > .93 || FaceY > .9 || FootY < -.95) continue;
			// clear of every dish's tower (its foot about four metres across at scale 1)
			bool bByDish = false;
			if (Dishes) for (const FS47Dish& Dish : Dishes->Dishes) bByDish |= FVector2D::Distance(FVector2D(Dish.X, Dish.Z), FVector2D(Foot.X, Foot.Z)) < 4.5 * FMath::Max(.5, Dish.Scale);
			if (bByDish) continue;
			const double Score = FMath::Abs(ChestX - WantX) + .25 * FMath::Abs(FaceY - WantFaceY) + .02 * FMath::Abs(Foot.Z - (TallFenceZ + FrontM));
			if (Score < BestScore) { BestScore = Score; MenuTallFeet = Foot; bAny = true; }
		}
	}
	if (!bAny) return false;
	// facing the window, as the screen's tall one turns to the glass (three-space atan2 of z over x)
	MenuTallYaw = FMath::Atan2(EyeMid.Z - MenuTallFeet.Z, EyeMid.X - MenuTallFeet.X);
	double LogChestX = 0, LogChestY = 0, LogFaceX = 0, LogFaceY = 0, LogFootX = 0, LogFootY = 0;
	Ndc(MenuTallFeet + FVector(0, TallChest, 0), LogChestX, LogChestY); Ndc(MenuTallFeet + FVector(0, TallFace, 0), LogFaceX, LogFaceY); Ndc(MenuTallFeet, LogFootX, LogFootY);
	// (on the picture as fractions from its top left, as a capture is read)
	UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: stands at %s (three), %.1f m from the window's eye %s, score %.3f; on the picture face %.3f,%.3f chest %.3f,%.3f feet %.3f,%.3f (want chest x %.3f)"), *MenuTallFeet.ToString(),
		FVector::Dist(EyeMid, MenuTallFeet + FVector(0, TallFace, 0)), *EyeMid.ToString(), BestScore, (LogFaceX + 1) * .5, (1 - LogFaceY) * .5, (LogChestX + 1) * .5, (1 - LogChestY) * .5,
		(LogFootX + 1) * .5, (1 - LogFootY) * .5, (WantX + 1) * .5);
	return true;
}

// MENU-TALL-20261203: the Tall One in the window shot, each frame of the title (bShot: the window shot is on). Absent on about one cycle
// in three (seeded once a start; never the first cycle, nor in a -S47MenuShotsCapture run). It never moves its feet: the idle clip, a slow
// small turn of the head, and the eye glints' own rare blink. Unlit by the yard (s47.menu.TallWatch 1): the sky's light alone, no shadow.
void US47Flow::MenuTallWatch(bool bShot, const FVector& EyeMid, const FVector& AimMid, float FovV, const FVector& EyeNow, double T, int32 Cycle)
{
	AS47Web* W = M ? M->Web.Get() : nullptr;
	const int32 Mode = CVarMenuTallWatch.GetValueOnGameThread();
	if (Mode <= 0 || !W)
	{
		if (MenuTall || bMenuTallPlaced) MenuTallClear();
		return;
	}
	if (MenuTallScene.Get() != W) { MenuTallClear(); MenuTallScene = W; }
	if (MenuTallSeed == 0) MenuTallSeed = uint32(FMath::Rand()) * 2654435761u | 1u;
	static bool bCapRead = false, bCapture = false;
	if (!bCapRead) { bCapRead = true; FString Dir; bCapture = FParse::Value(FCommandLine::Get(), TEXT("S47MenuShotsCapture="), Dir) && !Dir.IsEmpty(); }
	const bool bThisCycle = bCapture || Cycle <= 0 || HashCombineFast(MenuTallSeed, uint32(Cycle)) % 3u != 0u;
	// MENU-TALL-SAVE-20261203 (s47.menu.TallWatchSave): the newest save's card, read again every few seconds of the title (only its header)
	bool bFrontMoved = false;
	{
		using namespace S47MenuTallSaveLocal;
		if (GMtsReadAt < 0 || T < GMtsReadAt || T - GMtsReadAt > 3.)
		{
			GMtsReadAt = FMath::Max(0.0, T);
			double Front = TNumericLimits<double>::Max();
			bool bShow = true;
			if (CVarMenuTallWatchSave.GetValueOnGameThread() != 0)
			{
				const TOptional<FS47SaveMeta> Newest = Saves.ContinueSave();
				const int32 SaveNight = Newest ? MtsNightOf(Newest->Chapter) : 0;
				// (a taking: the card's own field, or for a card written before it the taking night's notebook line)
				const bool bTaken = Newest && (Newest->TakenNight > 0 || Newest->Synopsis.Contains(TEXT("a gap in the night I cannot account for")));
				const FMtsWhere Wh = MtsFor(Newest.IsSet(), SaveNight, bTaken, bCapture);
				bShow = Wh.bShow;
				if (Wh.bShow && !Wh.bOwnFront) Front = Wh.FrontM;
				if (bShow != GMtsShow || Front != GMtsWant)
					UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: the newest save (%s, night %d%s): %s"), Newest ? *Newest->Id : TEXT("none"), SaveNight, bTaken ? TEXT(", a taking") : TEXT(""),
						!bShow ? TEXT("not on the title") : Wh.bOwnFront ? TEXT("inside the fence") : *FString::Printf(TEXT("%.1f m out beyond the fence"), -Wh.FrontM));
			}
			bFrontMoved = Front != GMtsWant;
			if (bFrontMoved) GMtsWant = GMtsFront = Front;
			GMtsShow = bShow;
		}
		if (!GMtsShow)
		{
			if (MenuTall || bMenuTallPlaced) MenuTallClear();
			MenuTallEyeKey = MenuTallAimKey = FVector::ZeroVector; // (placed afresh if it comes back)
			return;
		}
	}
	// the place: once, from the window shot's view (again if the shot's view is changed, s47.ui.MenuShotsCams, or the save moved it)
	if (bShot && (bFrontMoved || !EyeMid.Equals(MenuTallEyeKey, .01) || !AimMid.Equals(MenuTallAimKey, .01)))
	{
		MenuTallEyeKey = EyeMid; MenuTallAimKey = AimMid;
		bMenuTallPlaced = MenuTallPlace(EyeMid, AimMid, FovV);
		// MENU-TALL-SAVE-20261203: out beyond the fence and nowhere to stand there: a post nearer, then the next, as far as the fence
		while (!bMenuTallPlaced && S47MenuTallSaveLocal::GMtsFront < -.1)
		{
			S47MenuTallSaveLocal::GMtsFront = FMath::Min(0.0, S47MenuTallSaveLocal::GMtsFront + S47MenuTallSaveLocal::MtsPostM);
			bMenuTallPlaced = MenuTallPlace(EyeMid, AimMid, FovV);
		}
		if (!bMenuTallPlaced) { UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: nowhere at the fence in the window shot")); }
	}
	const bool bWant = bShot && bThisCycle && bMenuTallPlaced && !bMenuTallFailed;
	if (bWant && !MenuTall)
	{
		// the game's own Tall One: its Tripo body, clips and eye glints, built as the screen's tall one is (S47ScreenTall)
		MenuTall = MakeShared<FS47PaleBody>();
		MenuTall->CreatureAsset = S47KindBody::Tall; MenuTall->Style = ES47PaleStyle::Tall;
	}
	if (bWant && MenuTall && !MenuTall->bBuilt)
	{
		if (!MenuTall->Build(W, TEXT("#root"), TEXT("S47MenuTall")))
		{
			if (MenuTall->bFailed) { bMenuTallFailed = true; UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: no tall body in this build")); }
			return; // (the web not loaded yet: again next frame)
		}
		UPoseableMeshComponent* Skin = MenuTall->Creature.Mesh.Get();
		if (!Skin)
		{
			// (the old SC02 parts alone are not the Tall One: none on the title then, and not tried again on this title)
			UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: the Tall One's skin is not in this build, none on the title"));
			MenuTallClear();
			MenuTallScene = W; MenuTallEyeKey = EyeMid; MenuTallAimKey = AimMid; bMenuTallFailed = true;
			return;
		}
		// almost black: outside the yard's lights (their channel 0) unless s47.menu.TallWatch 2, the sky's light only; no shadow to give it away
		Skin->SetCastShadow(false);
		if (Mode == 1) Skin->SetLightingChannels(false, true, false);
		MenuTallSince = T;
		UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: built (%s), %d eye glints"), Mode == 1 ? TEXT("the sky's light only") : TEXT("in the yard's lights"), MenuTall->Creature.Glints.Num());
	}
	if (!MenuTall || !MenuTall->bBuilt) return;
	if (UPoseableMeshComponent* Skin = MenuTall->Creature.Mesh.Get())
	{
		const bool bSkyOnly = Mode == 1;
		if (Skin->LightingChannels.bChannel0 == bSkyOnly) Skin->SetLightingChannels(!bSkyOnly, bSkyOnly, false);
	}
	if (bWant)
	{
		MenuTall->Act = ES47Clip::Num; MenuTall->Stand = ES47Clip::Idle;
		// a very slow, small turn of the head (about three degrees), never a step
		const double Since = MenuTallSince >= 0 ? T - MenuTallSince : 0.0;
		const double HeadTurn = .055 * FMath::Sin(Since * .19 + double(MenuTallSeed % 628u) * .01);
		MenuTall->Apply(true, MenuTallFeet, MenuTallYaw, MenuTallYaw + HeadTurn, 0, 0, Since, FS47PaleBody::EPose::Walk);
		if (!bMenuTallShown) { bMenuTallShown = true; UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: stands (cycle %d)"), Cycle); }
		// its eyes measured from the title's camera, a slightly cold white
		S47EyeGlint::SetViewer(S47Three::ToUE(EyeNow));
		const float Gain = FMath::Clamp(CVarMenuTallWatchGlint.GetValueOnGameThread(), 0.f, 8.f);
		S47EyeGlint::SetTint(MenuTall->Creature.Glints, FLinearColor(.82f, .92f, 1.f) * Gain);
		// MENU-TALL2-20261203: each glint a fixed few pixels across (both whole, set out of the head), from the title camera's own view
		{
			FVector2D EyeView(2560, 1440);
			if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(EyeView);
			const double EyePx = FMath::Clamp(double(CVarMenuTallWatchEyePx.GetValueOnGameThread()), 0.0, 20.0) * FMath::Max(1.0, EyeView.Y) / 1440.0;
			const double EyeDist = FVector::Dist(EyeNow, MenuTallFeet + FVector(0, 2.15, 0));
			const double PerPx = 2.0 * FMath::Tan(FMath::DegreesToRadians(double(FMath::Clamp(FovV, 5.f, 120.f))) * .5) / FMath::Max(1.0, EyeView.Y);
			S47EyeGlint::SetSize(MenuTall->Creature.Glints, EyePx * PerPx * EyeDist);
		}
		// MENU-TALL2-20261203: a faint cold light from behind and above, on its own lighting channel (the body alone in s47.menu.TallWatch 1):
		// it touches only what faces away from the window, so the head's and shoulders' edge read barely and its front stays dark
		const float RimLm = Mode == 1 ? FMath::Max(0.f, CVarMenuTallWatchRim.GetValueOnGameThread()) : 0.f;
		UPointLightComponent* Rim = MenuTallRim.Get();
		if (RimLm > 0 && !Rim)
		{
			Rim = NewObject<UPointLightComponent>(W, TEXT("S47MenuTallRim"));
			Rim->SetupAttachment(W->GetRootComponent()); Rim->SetMobility(EComponentMobility::Movable);
			Rim->SetIntensityUnits(ELightUnits::Lumens); Rim->SetLightColor(FLinearColor(.55f, .68f, 1.f));
			Rim->SetAttenuationRadius(450); Rim->SetSourceRadius(4); Rim->SetCastShadows(false); Rim->SetVolumetricScatteringIntensity(0);
			Rim->SetLightingChannels(false, true, false);
			Rim->RegisterComponent();
			MenuTallRim = Rim;
		}
		if (Rim)
		{
			FVector Away = MenuTallFeet - EyeNow; Away.Y = 0;
			Away = Away.GetSafeNormal();
			Rim->SetWorldLocation(S47Three::ToUE(MenuTallFeet + Away * 1.6 + FVector(0, 2.9, 0)));
			Rim->SetIntensity(RimLm);
			if (Rim->IsVisible() != (RimLm > 0)) Rim->SetVisibility(RimLm > 0);
		}
	}
	else if (bMenuTallShown)
	{
		bMenuTallShown = false;
		MenuTall->Apply(false, MenuTallFeet, MenuTallYaw, MenuTallYaw, 0, 0, 0, FS47PaleBody::EPose::Walk);
		if (UPointLightComponent* Rim = MenuTallRim.Get()) Rim->SetVisibility(false);
		S47EyeGlint::SetViewer(TOptional<FVector>());
	}
}

// MENU-TALL-20261203: the menu's Tall One gone, every component of it (its skin, its glints, the old parts, a shadow twin), and the eye
// glints measured from the player's eye again. Called with the menu's other things (MenuShotClear) whatever way the title is left.
void US47Flow::MenuTallClear()
{
	S47EyeGlint::SetViewer(TOptional<FVector>());
	if (UPointLightComponent* Rim = MenuTallRim.Get()) Rim->DestroyComponent();
	MenuTallRim.Reset();
	if (MenuTall)
	{
		TArray<USceneComponent*> Under;
		UBoxComponent* Root = MenuTall->RootComp.Get();
		if (Root) Root->GetChildrenComponents(true, Under);
		if (USkeletalMeshComponent* Lead = MenuTall->LeadSkin.Get()) Under.AddUnique(Lead);
		for (int32 K = Under.Num() - 1; K >= 0; --K) if (USceneComponent* Part = Under[K])
		{
			if (AActor* Owner = Part->GetOwner()) Owner->RemoveInstanceComponent(Part);
			Part->DestroyComponent();
		}
		if (Root) Root->DestroyComponent();
		MenuTall.Reset();
		UE_LOG(LogS47Flow, Display, TEXT("S47: menu tall: gone (%d parts)"), Under.Num() + (Root ? 1 : 0));
	}
	MenuTallScene.Reset();
	MenuTallEyeKey = MenuTallAimKey = FVector::ZeroVector;
	MenuTallSince = -1;
	bMenuTallPlaced = bMenuTallFailed = bMenuTallShown = false;
}

void US47Flow::MenuShotClear()
{
	GMenuShotInside = false;
	MenuShotClock = 0; MenuShotLastT = -1;
	MenuShotLastShot = -1;
	MenuBeaconSaidShot = -1;
	MenuShotCapDir.Empty();
	bMenuShotCapRead = false;
	MenuShotCapDone.Reset();
	MenuShotCapStarted = -1;
	if (bMenuShotFade) if (APlayerController* FadePC = M && M->Hud ? M->Hud->GetOwningPlayerController() : nullptr) if (FadePC->PlayerCameraManager) FadePC->PlayerCameraManager->SetManualCameraFade(0.f, FLinearColor::Black, false);
	bMenuShotFade = false;
	if (TitleCamera)
	{
		if (UCameraComponent* Cam = TitleCamera->GetCameraComponent())
		{
			Cam->PostProcessBlendWeight = 0.f;
			FPostProcessSettings& PP = Cam->PostProcessSettings;
			PP.bOverride_ColorGainShadows = false;
			PP.bOverride_ColorGainHighlights = false;
			PP.bOverride_ColorSaturationShadows = false;
			PP.bOverride_ColorGainMidtones = false;
		}
	}
	// the menu's own lights never stand in play
	if (UPointLightComponent* L = MenuDeskLight.Get()) L->DestroyComponent();
	if (UDirectionalLightComponent* R = MenuRimLight.Get()) R->DestroyComponent();
	for (const auto& C : MenuDeskProps) if (C.IsValid()) C->DestroyComponent();
	MenuDeskProps.Reset();
	for (const auto& C : MenuBeaconBalls) if (C.IsValid()) C->DestroyComponent();
	for (const auto& L : MenuBeaconLights) if (L.IsValid()) L->DestroyComponent();
	MenuDeskLight.Reset(); MenuRimLight.Reset(); MenuBeaconBalls.Reset(); MenuBeaconLights.Reset();
	MenuTallClear(); // MENU-TALL-20261203
}

void US47Flow::TitleView(bool bOn)
{
	// MENU-SHOTS-20261202: the title's fade, its inside shot and its lights never outlive the title
	if (!bOn) MenuShotClear();
	if (!bOn && M->Life && M->Life->Sky.IsValid()) M->Life->Sky->MenuStarDim = 0; // MENU-V2-20261127
	APlayerController* PC = M->Hud ? M->Hud->GetOwningPlayerController() : nullptr;
	UWorld* World = GameWorld();
	if (!PC || !World) return;
	if (bOn)
	{
		if (!TitleCamera)
		{
			TitleCamera = World->SpawnActor<ACameraActor>();
			if (TitleCamera) TitleCamera->GetCameraComponent()->bConstrainAspectRatio = false;
		}
		TitleCam(M->T);
		if (TitleCamera) PC->SetViewTarget(TitleCamera);
	}
	else if (M->Player) PC->SetViewTarget(M->Player);
}

void US47Flow::PlayInput()
{
	// input.enabled, the pointer taken: the walker's eyes, the keys to the game
	TitleView(false);
	if (APlayerController* PC = M->Hud ? M->Hud->GetOwningPlayerController() : nullptr)
	{
		FInputModeGameOnly Mode;
		Mode.SetConsumeCaptureMouseDown(false);
		PC->SetInputMode(Mode);
		PC->bShowMouseCursor = false;
	}
}

// ---------- the title ----------

void US47Flow::MenuMusic()
{
	// Music on the title screen, from the first key or click: Tom's own "Signal 47 - menu" from the private
	// sound folder (Tom 5 Nov). "Signal to Noise" stays for the end, and for a clone without the private folder.
	if (M->Mode != EMode::Title || bInRadioStudio || (Opening && Opening->Active())) return;
	// audio.loop('music', 'titleMusic', { dest: audio.music, gain: 0.6 }): the one before stops
	// Refreshing title controls must not restart the VHS texture.
	// AMBIENT2-20261116 (Tom 16 Nov: «Mellom bølgene skal spille på STARTMENYEN»): INVASION's still bed between the waves, looped,
	// when build_music.py invasion has staged it; a refresh of the title keeps it where it is. Without it, Tom's menu track as before.
	const TCHAR* TitleBedFile = TEXT("music/s47_inv_mellom_bolgene.mp3");
	if (M->Audio && M->Audio->Ctx && M->Audio->Music && (TitleBed || S47Score::MediaPresent(TitleBedFile)))
	{
		if (!TitleBed)
		{
			M->Audio->Stop(TEXT("music"), 0.05f);
			TitleBed = FS47MediaSource::Open(M->Audio->Ctx.ToSharedRef(), TitleBedFile);
			if (TitleBed)
			{
				TitleBedLevel = M->Audio->Ctx->CreateGain();
				const double Now = M->Audio->Ctx->CurrentTime();
				// (in over 2.5 s, as INVASION brings it in under its banner; a little over the score's 0.36, since here it is alone)
				TitleBedLevel->Gain.SetValueAtTime(0., Now); TitleBedLevel->Gain.LinearRampToValueAtTime(.5, Now + 2.5);
				TitleBed->Connect(TitleBedLevel); TitleBedLevel->Connect(M->Audio->Music);
				const TWeakPtr<FS47MediaSource> Weak = TitleBed;
				TitleBed->OnEnded = [Weak] { if (const TSharedPtr<FS47MediaSource> B = Weak.Pin()) { B->Seek(0); B->Play(); } };
				TitleBed->Play();
				UE_LOG(LogS47Flow, Display, TEXT("S47: title music: Mellom bølgene (%.0f s, looped)"), TitleBed->Duration());
			}
		}
		if (TitleBed) { M->Audio->TitleTexture(true); return; }
	}
	if (M->Audio) M->Audio->Stop(TEXT("music"), 0.05f);
	if (M->Audio)
	{
		const TCHAR* Own = TEXT("lic:signal47_menu");const bool bOwn = M->Audio->Buf.Contains(Own);
		// Mastered 9.4 LU louder than the old track: the same level in the room.
		FS47Sound O; O.DestNode = M->Audio->Music; O.Gain = bOwn ? 0.2f : 0.6f; M->Audio->LoopSfx(TEXT("music"), bOwn ? Own : TEXT("titleMusic"), O); M->Audio->TitleTexture(true);
	}
}

void US47Flow::StopMusic(float Fade)
{
	// audio.stop('music', fade): setTargetAtTime(0, t, fade), gone after six of it
	StopTitleBed(Fade);
	if (M->Audio) { M->Audio->Stop(TEXT("music"), Fade); M->Audio->TitleTexture(false); }
}

void US47Flow::StopTitleBed(float Fade)
{
	if (!TitleBed) return;
	const TSharedPtr<FS47MediaSource> Bed = MoveTemp(TitleBed);
	const TSharedPtr<FS47GainNode> Level = MoveTemp(TitleBedLevel);
	TitleBed.Reset(); TitleBedLevel.Reset();
	Bed->OnEnded = nullptr;
	if (Fade <= 0.f || !M || !M->Audio || !M->Audio->Ctx || !Level)
	{
		Bed->Stop(); Bed->Disconnect(); if (Level) Level->Disconnect();
		return;
	}
	// down over the fade, then stopped and let go (the ticker's closure keeps both alive until then)
	const double Now = M->Audio->Ctx->CurrentTime();
	Level->Gain.CancelScheduledValues(Now); Level->Gain.SetValueAtTime(Level->Gain.ValueAt(Now), Now); Level->Gain.SetTargetAtTime(0., Now, FMath::Max(.05, Fade / 4.));
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Bed, Level](float) { Bed->Stop(); Bed->Disconnect(); Level->Disconnect(); return false; }), Fade * 1.5f + .1f);
}


#if WITH_DEV_AUTOMATION_TESTS
namespace
{
 // One unattended title journey per process. The input file contains steering targets,
 // never transforms to apply. Walker and the regular cab consume exactly the same axes.
 struct FCountyJourney
 {
  struct FTarget { FVector2D At; double Speed; int Stop; };
  TArray<FTarget> Path;
  int32 Logged=-1, Index=0, Stage=0, Stop=0, Cash=0;
  double Time=0, Idle=0, Fuel=0, Distance=0, OffAirWait=0;
  FVector2D Last=FVector2D::ZeroVector, DoorStep=FVector2D::ZeroVector, PhotoSpot=FVector2D::ZeroVector;
  bool bTown=false, bRadio=false;
  FString Print;

  bool Read(const FString& Dir)
  {
   TArray<FString> Lines;
   if (!FFileHelper::LoadFileToStringArray(Lines,*(Dir/TEXT("route.txt"))) || Lines.Num()>20000) return false;
   FVector2D Prev(35.4,-.4);
   int Next=1;
   for (const FString& Line : Lines)
   {
    TArray<FString> Row;
    if (Line.ParseIntoArrayWS(Row)!=4) return false;
    FTarget P{};
    if (!LexTryParseString(P.At.X,*Row[0]) || !LexTryParseString(P.At.Y,*Row[1])
        || !LexTryParseString(P.Speed,*Row[2]) || !LexTryParseString(P.Stop,*Row[3])
        || P.At.ContainsNaN() || !(P.Speed>=1. && P.Speed<=20.) || (P.At-Prev).Size()<=.01 || (P.At-Prev).Size()>1.6) return false;
    if (P.Stop)
    {
     const FVector2D Stops[]={{-458.1,2357.4925},{554.,1708.},{35.4,0.}};
     if (Next>3 || P.Stop!=Next || (P.At-Stops[Next-1]).Size()>.1) return false;
     ++Next;
    }
    Prev=P.At;
    Path.Add(P);
   }
   return Next==4 && Path.Last().Stop==3;
  }
  void Next(int To)
  {
   Time=Idle=0.; Stage=To;
   UE_LOG(LogS47Flow,Display,TEXT("S47 Journey stage=%d point=%d length=%.1f"),Stage,Index,Distance);
  }
  static void Photo(const FString& Dir,const TCHAR* Name)
  {
   FScreenshotRequest::RequestScreenshot(Dir/Name,true,false);
  }
  // Photographic comparison only. Never count a positioned view as a driven
  // route or write a route completion/save marker for it. This path is entered
  // from the isolated New Game harness once the real Jeep has been entered.
  int32 ViewIndex=0;
  FString ViewFile;
  struct FLens { int32 Id; FVector Eye, Aim; };
  TArray<FLens> Lenses;
  TArray<double> GpuSamples;
  FString CaptureCounty(US47Main* Game, const FString& Dir)
  {
   // E13 survey coordinates in metres, before the gameplay origin shift.
   // Foot lenses use the live ground below the camera. All cab positions use
   // the real suspension, eye and windshield. NM06/07 share a single station.
   struct FSite { int32 Id; double X,Y,Az,Height,Pitch; float Fov; };
   static constexpr FSite Sites[]={
    {1,630.,-985.,-94.,1.65,2.,54.43f},
    {2,-319.79,-902.04,167.98,0.,0.,90.f},
    {3,-811.45,-150.98,67.91,0.,0.,90.f},
    {4,-783.1,265.7,37.,.8,-11.,41.11f},
    {5,-229.4,685.6,3.7,0.,0.,90.f},
    {6,225.,985.8,90.,0.,0.,90.f},
    {8,194.4,1130.4,97.78,0.,0.,90.f}
   };
   static constexpr double Hours[]={14.,18.6,21.};
   static constexpr const TCHAR* Phase[]={TEXT("day"),TEXT("dusk"),TEXT("night")};
   const bool Contacts=FParse::Param(FCommandLine::Get(),TEXT("S47CountyGroundViews"));
   if (Contacts && Lenses.IsEmpty())
   {
    // Absolute survey centimetres, converted once per lens with the live origin.
    TArray<FString> Lines;
    if (!FFileHelper::LoadFileToStringArray(Lines,*(Dir/TEXT("ground.txt"))) ||
        Lines.IsEmpty() || Lines.Num()>32) return TEXT("invalid ground view list");
    for (const auto& Line:Lines)
    {
     TArray<FString> V;
     FLens L{};
     if (Line.ParseIntoArrayWS(V)!=7 || !LexTryParseString(L.Id,*V[0]) || L.Id<1 || L.Id>99 ||
         Lenses.ContainsByPredicate([&](const FLens& Existing){return Existing.Id==L.Id;})) return TEXT("ground view id");
     for (int I=0;I<3;++I)
      if (!LexTryParseString(L.Eye[I],*V[I+1]) || !LexTryParseString(L.Aim[I],*V[I+4])) return TEXT("ground coordinates");
     if (L.Eye.ContainsNaN() || L.Aim.ContainsNaN() || L.Eye.GetAbsMax()>201600. ||
         FVector::Dist(L.Eye,L.Aim)<10. || FVector::Dist(L.Eye,L.Aim)>3000.) return TEXT("ground view range");
     Lenses.Add(L);
    }
   }
   const int32 Count=Contacts ? Lenses.Num() : UE_ARRAY_COUNT(Sites);
   if (Stage==83)
   {
    if (Time>1.) FPlatformMisc::RequestExitWithStatus(false,0);
    return {};
   }
   const int32 Light=ViewIndex/Count, At=ViewIndex%Count;
   const FSite& Site=Sites[Contacts ? 0 : At];
   auto* D=Game->World->CabDrive();
   auto* Cab=Game->World->CabTruck();
   auto* PC=Game->Player->GetWorld()->GetFirstPlayerController();
   auto* Cam=PC ? PC->PlayerCameraManager.Get() : nullptr;
   if (!D || !Cab || !Cam || !D->Area || !Game->World->bDriving) return TEXT("survey lost driver");
   if (Stage==80)
   {
    if (At==0)
    {
     const double Delta=Hours[Light]*3600.-Game->Freeform->Clock();
     if (Delta<0. || !Game->Freeform->TestAdvance(Delta)) return TEXT("survey clock");
    }
    const FIntVector Origin=Game->Player->GetWorld()->OriginLocation;
    const double X=Site.X-Origin.X*.01, Z=Site.Y-Origin.Y*.01;
    const double Az=FMath::DegreesToRadians(Site.Az);
    // During foot views keep the parked Jeep out of frame on the approach.
    GpuSamples.Reset();
    if (Contacts)
    {
     const FLens& L=Lenses[At];
     const FVector Delta=L.Aim-L.Eye;
     const FVector Local=(L.Eye-FVector(Origin))*.01;
     const FS47View Foot{FVector(Local.X,Local.Z,Local.Y),FMath::Atan2(-Delta.X,-Delta.Y),
                          FMath::Atan2(Delta.Z,Delta.Size2D()),0.};
     D->Place(FVector(624.-Origin.X*.01,0.,-950.-Origin.Y*.01),0.);
     Game->Player->CameraOverride=[Foot](double,const FVector2D&,const FVector2D&,FS47View& Out){Out=Foot;return true;};
    }
    else if (Site.Height>0.)
    {
     if (!Game->Player->LandFloor) return TEXT("survey without terrain");
     const double Ground=Game->Player->LandFloor(X,Z);
     if (!FMath::IsFinite(Ground)) return TEXT("no ground at review lens");
     D->Place(Site.Id==1 ? FVector(624.-Origin.X*.01,0.,-950.-Origin.Y*.01) : FVector(-803.-Origin.X*.01,0.,230.-Origin.Y*.01),0.);
     const FS47View Foot{FVector(X,Ground+Site.Height,Z),-Az-(UE_DOUBLE_PI*.5),FMath::DegreesToRadians(Site.Pitch),0.};
     Game->Player->CameraOverride=[Foot](double,const FVector2D&,const FVector2D&,FS47View& Out){Out=Foot;return true;};
    }
    else
    {
     Game->Player->CameraOverride=DriveView;
     D->Place(FVector(X,0.,Z),-Az-(UE_DOUBLE_PI*.5));
    }
    Cam->SetFOV(Site.Fov);
    Game->World->HoldTruck(1.);
    ViewFile=Contacts ? Dir/FString::Printf(TEXT("GB%02d_%s.png"),Lenses[At].Id,Phase[Light]) :
                       Dir/FString::Printf(TEXT("NM%02d_%s.png"),Site.Id==6 && Light==2 ? 7 : Site.Id,Phase[Light]);
    if (FPaths::FileExists(ViewFile)) return TEXT("existing survey frame");
    Next(81);
    return {};
   }
   Cab->SetHeadlights(Light!=0 && Site.Height==0.);
   if (Contacts && Stage==81 && Time>=3.)
   {
    const double Ms=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
    if (Ms>0. && FMath::IsFinite(Ms)) GpuSamples.Add(Ms);
   }
   if (Stage==81 && Time>=(At==0 ? 8. : Contacts ? 6. : 4.))
   {
    if (FScreenshotRequest::IsScreenshotRequested()) return {};
    const FVector Eye=Cam->GetCameraLocation();
    if (Contacts)
    {
     if (FVector::Dist(Eye+FVector(Game->Player->GetWorld()->OriginLocation),Lenses[At].Eye)>2.) return TEXT("ground view eye mismatch");
     if (GpuSamples.Num()<20) return TEXT("no GPU samples");
     GpuSamples.Sort();
     const int32 N=GpuSamples.Num();
     UE_LOG(LogS47Flow,Display,TEXT("S47 contact %s n=%d median=%.4f p95=%.4f"),*FPaths::GetCleanFilename(ViewFile),
      N,GpuSamples[N/2],GpuSamples[FMath::CeilToInt(.95*N)-1]);
    }
    if (Site.Height==0. && FVector::Dist(Eye,S47Three::ToUE(D->CamPos))>15.) return TEXT("survey detached from cab");
    UE_LOG(LogS47Flow,Display,TEXT("S47 survey %s clock=%.2f eye=%s rot=%s fov=%.2f"),*FPaths::GetCleanFilename(ViewFile),
     Game->Freeform->Clock(),*Eye.ToString(),*Cam->GetCameraRotation().ToString(),Cam->GetFOVAngle());
    FScreenshotRequest::RequestScreenshot(ViewFile,false,false);
    Next(82);
   }
   else if (Stage==82 && Time>.4 && !FScreenshotRequest::IsScreenshotRequested() && FPaths::FileExists(ViewFile))
   {
    if (++ViewIndex==Count*int32(UE_ARRAY_COUNT(Hours)))
    {
     Game->Player->CameraOverride=MoveTemp(DriveView);
     Cam->UnlockFOV();
     UE_LOG(LogS47Flow,Display,TEXT("S47 County visual survey complete, positioned views only"));
     Next(83);
    }
    else Next(80);
   }
   return {};
  }
  decltype(AS47Walker::CameraOverride) DriveView;
  FString Tick(US47Main* Game, const FString& Dir, double Dt)
  {
   auto& P=*Game->Player;
   auto& World=*Game->World;
   auto& Session=*Game->Freeform;
   auto& Field=*Session.Field;
   Time+=Dt;
   P.TestMove=FVector2D::ZeroVector;
   P.bTestRun=false;
   const FVector2D Feet(P.Pos.X,P.Pos.Z);
   auto Walk=[&](double X,double Z,double Range)
   {
    const FVector2D Delta=FVector2D(X,Z)-Feet;
    if (Delta.Size()<Range) return true;
    P.Yaw=FMath::Atan2(-Delta.X,-Delta.Y);
    P.Pitch=-.05;
    P.TestMove=FVector2D(0.,-1.);
    P.bTestRun=Delta.Size()>2.;
    return false;
   };
   auto Use=[&](const TCHAR* Id, const FVector& Target)
   {
    const FVector Eye=P.EyeUE();
    const FVector Ray=Target.IsZero()? P.ForwardUE() : S47Three::ToUE(Target)-Eye;
    const FString Picked=Game->Inter->Pick(Eye,Ray);
    UE_LOG(LogS47Flow,Display,TEXT("S47 Journey pick=%s expected=%s feet=%s"),*Picked,Id,*Feet.ToString());
    if (!P.OnUse || Picked!=Id) return false;
    P.OnUse(Picked);
    return true;
   };
   // Isolated cold-load fixture only. These two positioned views are not a trip.
   if (Stage==90 || Stage==93 || (Stage>=95 && Stage<=97))
   {
    if (FScreenshotRequest::IsScreenshotRequested() || Time<(Stage==90 || Stage==96 ? 6. : 3.)) return {};
    if (Stage==90 || Stage==93 || Stage==95)
    {
     const float K=Game->EastWing->RoomLight(3);
     const bool On=Stage==93;
     UE_LOG(LogS47Flow,Display,TEXT("S47 County garage stage=%d room=%d light=%.3f"),Stage,Game->EastWing->RoomOfPlayer(),K);
     if (Game->EastWing->RoomOfPlayer()!=3 || !Session.HasPowerForReactiveLight() ||
         S47J::Bool(Game->EastWing->Save(),TEXT("garageTubes"),!On)!=On ||
         !FMath::IsFinite(K) || K<0.f || (On ? K<.8f : K>.05f)) return TEXT("garage tube state");
     if (Stage==90)
     {
      P.Place(32.85,4.1,0.);
      P.Pitch=0.;
      Next(91);
      return {};
     }
     if (Stage==93) { Photo(Dir,TEXT("garage-on.png")); Next(94);return {}; }
    }
    ULevel* Radio=S47CountyMap::FindLayer(P.GetWorld(),S47CountyMap::Radio);
    if (!Radio) return TEXT("missing radio level");
    if (Stage==95)
    {
     for (AActor* A:Radio->Actors)
     {
      if (!IsValid(A) || !A->ActorHasTag(TEXT("S47TownPart.radio.SM_TR_Radio_Glass")) || !A->GetRootComponent()) continue;
      const FTransform Frame=A->GetRootComponent()->GetComponentTransform();
      const FVector At=S47Three::ToThree(Frame.TransformPosition(FVector(137.,157.,125.)));
      const FVector To=S47Three::ToThree(Frame.TransformPosition(FVector(152.,546.,115.)))-At;
      const FS47View View{At,FMath::Atan2(-To.X,-To.Z),FMath::Atan2(To.Y,FVector2D(To.X,To.Z).Size()),0.};
      P.Place(At.X,At.Z,View.Yaw);
      P.CameraOverride=[View](double,const FVector2D&,const FVector2D&,FS47View& Out){Out=View;return true;};
      Next(96);
      return {};
     }
     return TEXT("missing radio glass");
    }
    if (Stage==96)
    {
     TSet<FName> Found;
     for (AActor* A:Radio->Actors)
     {
      if (!IsValid(A)) continue;
      auto* C=Cast<ULocalLightComponent>(A->GetRootComponent());
      if (!C) continue;
      for (const FName Tag:C->ComponentTags)
      {
       const FString Id=Tag.ToString();
       const bool Control=Id.StartsWith(TEXT("S47TownLight_radio_can_control_"));
       if (!Control && !Id.StartsWith(TEXT("S47TownLight_radio_can_studio_"))) continue;
       const bool Lit=!A->IsHidden() && C->IsVisible() && !C->bHiddenInGame && C->Intensity>0.f;
       UE_LOG(LogS47Flow,Display,TEXT("S47 County lamp %s lit=%d intensity=%.2f"),*Id,Lit,C->Intensity);
       if (Found.Contains(Tag) || !C->IsRegistered() || Lit!=Control ||
           FVector::DistSquared(P.EyeUE(),C->GetComponentLocation())>FMath::Square(2000.)) return TEXT("radio night lamp state");
       Found.Add(Tag);
      }
     }
     if (Found.Num()!=9) return TEXT("unexpected radio lamp count");
     for (int32 I=1; I<=5; ++I)
      if (!Found.Contains(FName(*FString::Printf(TEXT("S47TownLight_radio_can_control_%d"),I))) ||
          (I<=4 && !Found.Contains(FName(*FString::Printf(TEXT("S47TownLight_radio_can_studio_%d"),I))))) return TEXT("missing radio fixture");
     Photo(Dir,TEXT("control.png")); Next(97);return {};
    }
    for (const TCHAR* Name:{TEXT("garage-off.png"),TEXT("garage-on.png"),TEXT("control.png")})
     if (!FPaths::FileExists(Dir/Name)) return TEXT("missing lamp shot");
    Next(98);
    return {};
   }
   if (Stage==91 || Stage==92 || Stage==94)
   {
    if (Time<2. || FScreenshotRequest::IsScreenshotRequested()) return {};
    if (Stage==91) { Photo(Dir,TEXT("garage-off.png")); Next(92); return {}; }
    if (!Use(TEXT("eastwing:garage-switch"),FVector(32.85,1.3,5.239))) return TEXT("garage switch pick");
    Next(Stage+1);
    return {};
   }
   // 1420 AM is silent in daylight. Keep the clock, cab, programme and events
   // running until sign-on. Only this bounded, stationary wait is outside the drive budget.
   if (Stage==70)
   {
    if (!World.bDriving || !World.CabDrive() || !World.CanGetOut() || !Path.IsValidIndex(Index-1)
        || (FVector2D(World.CabDrive()->Pos.X,World.CabDrive()->Pos.Z)-Path[Index-1].At).Size()>1.)
     return TEXT("left parking spot before Night Line");
    if (!S47NightLine::OnAir(Session.Clock()))
    {
     OffAirWait+=Dt;
     if (OffAirWait>1500.) return TEXT("station sign-on never reached");
     return {};
    }
    UE_LOG(LogS47Flow,Display,TEXT("S47 Journey broadcast window clock=%.2f waited=%.1f"),Session.Clock(),OffAirWait);
    Next(7);
    return {};
   }
   if (Stage!=6 && Time>40.) return FString::Printf(TEXT("action stalled at %s"),*Feet.ToString());
   if (Stage>=80 && Stage<=83) return CaptureCounty(Game,Dir);
   if (World.bBusy) return {};
   const FVector Jeep=World.bDriving && World.CabDrive()?World.CabDrive()->Pos:World.ServicePosition();
   const FVector2D Truck(Jeep.X,Jeep.Z);
   switch (Stage)
   {
    case 0:
    {
     if (!Read(Dir) || !Game->EastWing || !Game->EastWing->GarageShut() || Game->Web->DishCount()!=27)
      return TEXT("route, arrays or garage");
     // Live walker binding, both edges and the centre of the truck ramp.
     if (!P.LandFloor) return TEXT("missing walker terrain query");
     for (double X : {6.7, 9.8, 12.9})
      for (double Z : {12.4, 14.5, 16.6})
      {
       const double Height=P.LandFloor(X,Z);
       if (!FMath::IsNearlyEqual(Height,-.6*(Z-12.4)/4.2,.001))
        return FString::Printf(TEXT("ramp x=%.2f z=%.2f height=%.4f"),X,Z,Height);
      }
     UE_LOG(LogS47Flow,Display,TEXT("S47 Journey truck ramp 9 points: 0/-30/-60 cm"));
     Next(20); break;
    }
    case 20:
    {
     if (Time<.5) break;
     Photo(Dir,TEXT("mailbox.png"));
     Next(21); break;
    }
    case 21:
    {
     if (Time<.5) break;
     UE_LOG(LogS47Flow,Display,TEXT("S47 Journey mailbox floor=%.4f eye=%s ray=%s"),P.FloorY,*P.EyeUE().ToString(),*P.ForwardUE().ToString());
     if (FMath::Abs(P.FloorY + .576) > .04 || FMath::Abs(P.EyeUE().Z - 104.4) > 4.) return TEXT("operator not on visible grade");
     if (!Use(TEXT("ff:mail:box"),FVector::ZeroVector)) return TEXT("missed mailbox");
     Next(1); break;
    }
    case 1:
     if (Time<1. || Session.StationLocked()) break;
     if (Game->UI->Modal()) Game->UI->Close(true);
     Next(2); break;
    case 2:
     if (Walk(35.4,29.,.4)) Next(3);
     break;
    case 3:
     if (Walk(38.,6.85,.35))
     {
      if (!Use(TEXT("eastwing:garage-door-out"),FVector(38.1,1.35,5.535))) return TEXT("missed opener");
      Next(4);
     }
     break;
    case 4:
     if (Time<10. || Game->EastWing->GarageShut()) break;
     Photo(Dir,TEXT("garage.png")); Next(40); break;
    case 40:
     if (Walk(35.4,6.6,.25)) Next(41);
     break;
    case 41:
     if (Walk(35.4,2.48,.17)) Next(5);
     break;
    case 5:
     if ((Feet-Truck).Size()>3.2) return TEXT("Jeep not within reach");
     if (!Use(TEXT("truck"),Jeep+FVector(0.,1.3,0.))) return TEXT("missed truck");
     Next(51); break;
    case 51:
     if (!World.bDriving || !World.CabDrive()) break;
     if (Time>.6)
     {
      if (FParse::Param(FCommandLine::Get(),TEXT("S47CountyViews")))
      {
       DriveView=P.CameraOverride;
       Next(80); break;
      }
      Last=Truck;
      if (!Game->CabRadioOn()) Game->RadioPower();
      Next(6);
     }
     break;
    case 6:
    {
     auto* D=World.CabDrive();
     if (!D || !World.bDriving || !Path.IsValidIndex(Index)) return TEXT("lost cab");
     const FVector2D Here(D->Pos.X,D->Pos.Z);
     const double Delta=(Here-Last).Size();
     if (Delta>6.) return TEXT("discontinuous drive");
     Last=Here; Distance+=Delta;
     while (!Path[Index].Stop && (Path[Index+1].At-Here).SizeSquared()<=(Path[Index].At-Here).SizeSquared()) ++Index;
     const double Cross=(Here-Path[Index].At).Size();
     if (Stop==2 && !bTown && (Here-FVector2D(-423.,2882.)).Size()<6.)
     {
      bTown=true; Photo(Dir,TEXT("caliche.png"));
      UE_LOG(LogS47Flow,Display,TEXT("S47 Journey Caliche %s"),*Here.ToString());
     }
     if (Index%300==1 && Index!=Logged) UE_LOG(LogS47Flow,Display,TEXT("S47 Journey progress %d %s speed %.2f gap %.2f"),Index,*Here.ToString(),D->Speed,Cross);
     Logged=Index;
     Idle=Delta<.01 ? Idle+Dt : 0.;
     if (Cross>5.5 || Idle>6. || !D->bEngine || D->Reversing())
      return FString::Printf(TEXT("stalled at %s h=%.3f speed=%.2f gap=%.2f engine=%d reverse=%d fuel=%.3f"),
       *Here.ToString(),D->Heading,D->Speed,Cross,D->bEngine,D->Reversing(),Field.VehicleFuel());
     // Curvature steering, and a braking envelope over the next 60 metres.
     int Aim=Index;
     const double Lead=FMath::Clamp(2.9+.44*D->Speed,3.,11.);
     double V=Path[Index].Speed;
     for (int K=Index;K<Path.Num();++K)
     {
      const double Gap=(Path[K].At-Here).Size();
      if (Gap>60.) break;
      if (Aim==K && Gap<Lead && !Path[K].Stop) ++Aim;
      if (Path[K].Stop)
      {
       V=FMath::Min(V,FMath::Sqrt(5.*FMath::Max(0.,Gap-.25)));
       if (Gap<.65)
       {
        V=0.;
        if (FMath::Abs(D->Speed)<.25 && World.CanGetOut())
        {
         Stop=Path[K].Stop;Index=K+1;
         UE_LOG(LogS47Flow,Display,TEXT("S47 Journey stop=%d at=%s fuel=%.6f cash=%d"),Stop,*Here.ToString(),Field.VehicleFuel(),Session.Budget());
         Photo(Dir,Stop==1?TEXT("mesa.png"):Stop==2?TEXT("am.png"):TEXT("home.png"));
         if (Stop==2) UE_LOG(LogS47Flow,Display,TEXT("S47 Journey parked for Night Line clock=%.2f"),Session.Clock());
         Next(Stop==2?70:7); return {};
        }
       }
       break;
      }
      V=FMath::Min(V,FMath::Sqrt(FMath::Square(Path[K].Speed)+5.*Gap));
     }
     const FVector2D To=Path[Aim].At-Here;
     const double Right=To.X*FMath::Cos(D->Heading)-To.Y*FMath::Sin(D->Heading);
     const double Steering=D->SteerFor(2.*Right/FMath::Max(4.,To.SizeSquared()));
     P.TestMove=FVector2D(Steering,FMath::Clamp((D->Speed-V)*.8,-1.,1.));
     break;
    }
    case 7:
    {
     if (Time<.5) break;
     if (Stop==2)
     {
      if (!Game->CarRadio || !Game->Radio) return TEXT("no station");
      if (!Game->CabRadioOn()) { Game->RadioPower(); break; }
      if (Game->CarRadio->Station!=TEXT("caliche")) { Game->TurnRadio(); break; }
      auto Station=Game->Radio->Stations.FindRef(TEXT("caliche"));
      if (!Station) return TEXT("missing 1420 station");
      if (FMath::FloorToInt(Time/5.)!=FMath::FloorToInt((Time-Dt)/5.))
       UE_LOG(LogS47Flow,Display,TEXT("S47 Journey receiver clock=%.2f cab=%d heard=%d awake=%d listeners=%d segment=%s trackFailed=%d"),
        Session.Clock(),Game->CarRadio->Live(),Game->bRadioHeard,Station->Awake(),Station->Listeners,
        Station->Queue.IsEmpty()?TEXT("empty"):*Station->Seg().Kind,Station->bTrackFailed);
      if (!Game->CarRadio->Live() || !Game->bRadioHeard || !Station->Awake() || !Station->Listeners || Station->Queue.IsEmpty() || !Station->OnAir()) break;
      const auto Track=Station->TrackEl();
      if (!(Track && !Track->Paused() && Track->CurrentTime()>.05) && !Station->HostStatus().bPlaying && !Station->CallerStatus().bPlaying) break;
      bRadio=true;
      UE_LOG(LogS47Flow,Display,TEXT("S47 Journey 1420 live, listeners=%d clock=%.2f segment=%s track=%.2f host=%d caller=%d"),
       Station->Listeners,Session.Clock(),*Station->Seg().Kind,Track && !Track->Paused()?Track->CurrentTime():0.,
       Station->HostStatus().bPlaying,Station->CallerStatus().bPlaying);
     }
     if (!World.GetOutHere()) return TEXT("failed to park");
     Next(Stop==1?8:Stop==2?13:17);
     break;
    }
    case 8:
     if (Time>.5) Next(Feet.X>Truck.X ? 9 : 11);
     break;
    case 9:
     if (Walk(Truck.X+2.,Truck.Y-3.9,.2)) Next(10);
     break;
    case 10:
     if (Walk(Truck.X-2.1,Truck.Y-3.9,.2)) Next(11);
     break;
    case 11:
     if (Walk(-460.0441,2357.4925,.25))
     {
      Cash=Session.Budget(); Fuel=Field.VehicleFuel();
      if (!Use(TEXT("ff:pump"),FVector(-461.5941,-86.7081,2357.4925))) return TEXT("REGULAR not picked");
      Next(12);
     }
     break;
    case 12:
     if (Field.PumpCharges()==0 && Field.PumpActive()) break;
     if (Field.PumpActive() && !Use(TEXT("ff:pump"),FVector(-461.5941,-86.7081,2357.4925))) return TEXT("pump stop missed");
     if (Session.Budget()!=Cash-1 || Field.PumpCharges()!=1 || Field.VehicleFuel()<=Fuel || Field.PumpActive()) return TEXT("sale mismatch");
     UE_LOG(LogS47Flow,Display,TEXT("S47 Journey paid $1, fuel %.5f to %.5f"),Fuel,Field.VehicleFuel());
     Photo(Dir,TEXT("paid.png")); Next(5); break;
    case 13:
    {
     if (Time<.5) break;
     // Walk clear of the bonnet before aiming across the Jeep. Return along
     // that same side to the door, so both use and sight keep normal collision.
     if (Index<2 || Path[Index-1].Stop!=2) return TEXT("missing AM approach");
     DoorStep=Feet;
     PhotoSpot=Feet+4.*(Path[Index-1].At-Path[Index-2].At).GetSafeNormal();
     Next(131); break;
    }
    case 131:
    {
     if (!Walk(PhotoSpot.X,PhotoSpot.Y,.23)) break;
     // Expected E13 facade independent of the album's live actor resolver.
     const FVector Target(572.15,-62.667,1725.);
     const FVector To=Target-FVector(P.Pos.X,P.FloorY+P.Eye,P.Pos.Z);
     P.Yaw=FMath::Atan2(-To.X,-To.Z);
     P.Pitch=FMath::Atan2(To.Y,FVector2D(To.X,To.Z).Size());
     if (!Game->FieldCamera || !Game->Night->Album) return TEXT("field camera unavailable");
     Game->FieldCamera->Raise(true); Next(14);break;
    }
    case 14:
    {
     if (Time<.6) break;
     Game->FieldCamera->Sync();
     ULevel* Radio = S47CountyMap::FindLayer(P.GetWorld(), S47CountyMap::Radio);
     if (!Radio) return TEXT("missing local AM layer");
     int32 Tagged=0, Lit=0;
     double Lumens=0.;
     for (AActor* A : Radio->Actors)
     {
      if (!IsValid(A)) continue;
      auto* C = Cast<ULocalLightComponent>(A->GetRootComponent());
      if (!C || !C->ComponentTags.ContainsByPredicate([](FName Tag){return Tag.ToString().StartsWith(TEXT("S47TownLight_radio_"));})) continue;
      ++Tagged;
      if (!A->IsHidden() && C->IsRegistered() && C->IsVisible() && !C->bHiddenInGame && C->Intensity>0.f &&
          FVector::DistSquared(P.EyeUE(),C->GetComponentLocation()) < FMath::Square(12000.))
      {
       ++Lit;
       Lumens+=C->Intensity;
      }
     }
     UE_LOG(LogS47Flow,Display,TEXT("S47 Journey radio lamps live=%d/%d lumens=%.1f"),Lit,Tagged,Lumens);
     if (!Lit) return TEXT("no live radio lights near camera");
     // Finish the viewport readback before closing the shutter.
     Photo(Dir,TEXT("studio.png")); Next(132);break;
    }
    case 132:
    {
     if (Time<.5) break;
     Game->FieldCamera->Sync();
     UE_LOG(LogS47Flow,Display,TEXT("S47 Journey shutter area=%s eye=%s ray=%s"),*World.Area,*P.EyeUE().ToString(),*P.ForwardUE().ToString());
     FHitResult Sight;
     if (P.GetWorld()->LineTraceSingleByChannel(Sight,P.EyeUE(),P.EyeUE()+P.ForwardUE()*4000.,ECC_Visibility,
         FCollisionQueryParams(SCENE_QUERY_STAT(S47CountyShutter),true)))
      UE_LOG(LogS47Flow,Display,TEXT("S47 Journey sight %s at %.2f m"),*GetNameSafe(Sight.GetComponent()),Sight.Distance/100.);
     const auto Shot=Game->Night->Album->Expose();
     Game->FieldCamera->Raise(false); Game->UI->Viewfinder(false);
     UE_LOG(LogS47Flow,Display,TEXT("S47 Journey photograph %s %s pose=%d bytes=%d"),*Shot.Id,*Shot.Text,Shot.Pose && Shot.Pose->Valid(),Shot.Url.Len());
     if (!Shot.Pose || !Shot.Pose->Valid() || !Shot.Url.StartsWith(TEXT("data:image/")) ||
         (!Shot.Text.Contains(TEXT("1420")) && !Shot.Text.Contains(TEXT("studio")) && !Shot.Text.Contains(TEXT("Earl at the microphone"))))
      return TEXT("missing radio photograph");
     Print=Shot.Id;
     Next(15);break;
    }
    case 15:
     if (Time>.7 && Walk(DoorStep.X,DoorStep.Y,.23)) Next(5);
     break;
    case 17:
     if (Time<1.) break;
     if (!bTown || !bRadio || Print.IsEmpty() || Distance<12000. || Index!=Path.Num() || !S47SaroSave::InStation(Game))
      return TEXT("incomplete circuit");
     P.TestMove.Reset(); Next(18); break;
   }
   return {};
  }
 };
}
#endif

void US47Flow::StoryTitleTest(double Dt)
{
#if WITH_DEV_AUTOMATION_TESTS
	// Focused disk round trip on an empty disposable profile. Station fixture, not a route test.
	static const bool bCountyFile = FParse::Param(FCommandLine::Get(), TEXT("S47CountyFileTest"));
	if (bCountyFile)
	{
		if (StoryTitleTestStage < 0) return;
		StoryTitleTestT += Dt;
		auto Fail = [&](const FString& Reason)
		{
			StoryTitleTestStage = -1;
			UE_LOG(LogS47Flow, Error, TEXT("S47 County file FAIL: %s"), *Reason);
			FPlatformMisc::RequestExitWithStatus(false, 1);
		};
		const bool bCircuit = FParse::Param(FCommandLine::Get(), TEXT("S47CountyCircuit"));
		static FCountyJourney Journey;
		if (StoryTitleTestT > (bCircuit && StoryTitleTestStage==3 ? 2000.+Journey.OffAirWait : StoryTitleTestStage==5 ? 55. : 15.)) { Fail(TEXT("timed out")); return; }
		if (StoryTitleTestT < 2. || bStarting || !M || !M->Web || !M->Web->IsLoaded()) return;
		const bool bRead = FParse::Param(FCommandLine::Get(), TEXT("S47Title"));
		const bool bTravel = bRead && FParse::Param(FCommandLine::Get(), TEXT("S47CountyTravelTest"));
		FString User;
		if (!FApp::IsUnattended() || !FParse::Value(FCommandLine::Get(), TEXT("UserDir="), User)
			|| !User.StartsWith(TEXT("/tmp/s47-ap2-case-")) || User.Contains(TEXT("..")) ||
			!FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Saves.Dir), User)
			|| !S47CountyMap::IsCountyE(GameWorld()))
		{ Fail(TEXT("requires isolated County profile on Caliche_E")); return; }
		const bool bNew = FParse::Param(FCommandLine::Get(), TEXT("S47CountyNewTest"));
		const bool bLights = bCircuit && bTravel && !bNew && FParse::Param(FCommandLine::Get(),TEXT("S47CountyLights"));
		if (bLights && StoryTitleTestStage==5)
		{
			if (!M->Player || !M->World || !M->IsFreeform() || !M->Freeform || !M->Freeform->Field || !M->EastWing ||
				!M->Inter || !M->Night || bDevRun || CaseId!=1) { Fail(TEXT("lost restored session")); return; }
			const FString Error=Journey.Tick(M,User,Dt);
			if (!Error.IsEmpty()) { Fail(FString::Printf(TEXT("lamp stage %d: %s"),Journey.Stage,*Error)); return; }
			if (Journey.Stage!=98) return;
			UE_LOG(LogS47Flow,Display,TEXT("S47 County lights PASS"));
			StoryTitleTestStage=-1;
			FPlatformMisc::RequestExitWithStatus(false,0);
			return;
		}
		if (bCircuit && bNew && StoryTitleTestStage==3)
		{
			if (!M->Player || !M->World || !M->IsFreeform() || !M->Freeform || !M->Freeform->Field ||
				!M->Inter || !M->Night || bDevRun || CaseId!=1) { Fail(TEXT("lost live session")); return; }
			const FString Error=Journey.Tick(M,User,Dt);
			if (!Error.IsEmpty())
			{
				Fail(FString::Printf(TEXT("route stage %d index %d: %s"),Journey.Stage,Journey.Index,*Error)); return;
			}
			if (Journey.Stage!=18) return;
			if (!ManualSaveBlock().IsEmpty()) { if (Journey.Time>12.) Fail(ManualSaveBlock()); return; }
			FString Why;
			if (!WriteSave(TEXT("manual"),0,Why)) {Fail(Why);return;}
			StoryTitleTestStage=4;
			StoryTitleTestT=0.;
			return;
		}
		if (bNew && StoryTitleTestStage!=4)
		{
			if (!bTravel)
			{ Fail(TEXT("NEW GAME requires title travel into E")); return; }
			if (M->Mode == EMode::Title)
			{
				if (Saves.List().Num() || M->Mode != EMode::Title)
				{ Fail(TEXT("NEW GAME requires an empty title profile")); return; }
				if (!StoryTitleTestStage)
				{
					if (!TitleEl || M->UI->Modal()) return;
					const auto Menu = StaticCastSharedPtr<SS47Title>(TitleEl);
					if (!Menu->ChooseLineForTest(TEXT("NEW GAME"))) return;
					StoryTitleTestStage = 2;
					UE_LOG(LogS47Flow,Display,TEXT("S47 County file: chose NEW GAME on Caliche_E"));
					return;
				}
				if (!M->UI->Modal()) return;
				const auto Panel = FSlateApplication::Get().GetKeyboardFocusedWidget();
				if (!Panel || Panel->GetType() != TEXT("SS47FreeformStart")) return;
				StoryTitleTestStage = 1; StoryTitleTestT = 0.;
				Panel->OnKeyDown(Panel->GetCachedGeometry(), FKeyEvent(EKeys::Enter, FModifierKeysState(), 0, false, 0, 0));
				return;
			}
			if (StoryTitleTestStage != 1 || M->Mode != EMode::Play
				|| !M->Player || !M->Freeform || !M->Freeform->Field || !M->World || !M->World->SaroTruck()
				|| bDevRun || CaseId != 1 || !M->Freeform->bMailboxStart || !M->Freeform->StationLocked()
				|| !M->Player->Walkable(M->Player->Pos.X, M->Player->Pos.Z)
				|| FMath::Abs(M->Player->Pos.X-(FS47MailBoxModel::PostX-.95)) > .2
				|| FMath::Abs(M->Player->Pos.Z-(FS47MailBoxModel::PostZ+1.35)) > .2)
			{ Fail(TEXT("NEW GAME did not start at the locked station mailbox")); return; }
			StoryTitleTestStage = bCircuit ? 3 : -1;
			UE_LOG(LogS47Flow,Display,TEXT("S47 County file NEW GAME: mailbox %s cash=%d fuel=%.3f"),
				*M->Player->Pos.ToString(), M->Freeform->Budget(), M->Freeform->Field->VehicleFuel());
			return;
		}
		const bool bDirectTitleContinue = StoryTitleTestStage == 0 && S47CountyMap::IsCountyE(GameWorld()) && M->Mode == EMode::Title;
		if (bTravel && StoryTitleTestStage != 1 && !bDirectTitleContinue && !(bCircuit && bNew && StoryTitleTestStage==4))
		{ Fail(TEXT("missing County title session")); return; }
		if (StoryTitleTestStage == 0)
		{
			if (bRead)
			{
				if (M->Mode != EMode::Title || !TitleEl || M->UI->Modal()) return;
				const TOptional<FS47SaveMeta> Case = Saves.ContinueSave();
				if (!Case || Case->CaseId != 1 || Case->bChewed || Case->Id != S47Saves::SaveId(1,Case->Kind,Case->Slot))
				{ Fail(TEXT("unexpected Continue target")); return; }
				if (Case->Kind != TEXT("manual") || Case->Slot != 0)
				{
					// Full journey profile: a later event can follow the manual save.
					bool bAfterManual = false;
					if (bCircuit && bTravel && Case->Kind == TEXT("auto") && !Case->Photos.IsEmpty())
						for (const auto& Manual : Saves.List(1))
							if (Manual.Id == S47Saves::SaveId(1,TEXT("manual"),0) && !Manual.bChewed &&
								Manual.SavedAt < Case->SavedAt && Manual.Photos == Case->Photos) bAfterManual = true;
					if (!bAfterManual) { Fail(TEXT("missing earlier manual with same album")); return; }
				}
				CountyContinue = FCountyContinueProof{};
				CountyContinue.Before = Case->Id;
				const auto Menu = StaticCastSharedPtr<SS47Title>(TitleEl);
				if (!Menu->ChooseLineForTest(TEXT("CONTINUE"))) return;
			}
			else
			{
				if (M->Mode != EMode::Play || !M->IsFreeform() || !M->Player || !M->Freeform || CaseId != 1
					|| bDevRun || Saves.List().Num() != 0)
				{ Fail(TEXT("requires real, empty case 1")); return; }
				const FVector Console = S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));
				M->Player->Place(Console.X, Console.Z + 1.1, .12);
				M->Freeform->Earn(7);
			}
			StoryTitleTestStage = 1;
			StoryTitleTestT = 0.;
			return;
		}
		if (M->Mode != EMode::Play || !M->IsFreeform() || !M->Player || !M->Freeform
			|| !M->Freeform->Field || !M->World || !M->Night || CaseId != 1 || bDevRun ||
			!S47SaroSave::InStation(M))
		{ Fail(TEXT("not active in SARO")); return; }
		if (!bRead)
		{
			const FString Block = ManualSaveBlock();
			if (!Block.IsEmpty()) { Fail(Block); return; }
			FString Error;
			if (!WriteSave(TEXT("manual"), 0, Error)) { Fail(Error); return; }
		}
		const bool bContinue = bRead && !bNew;
		S47J::FObj Disk;
		if (bContinue)
		{
			if (!CountyContinue.Input || CountyContinue.Before.IsEmpty() || !CountyContinue.Selected.Equals(CountyContinue.Before,ESearchCase::CaseSensitive))
			{ Fail(TEXT("CONTINUE selection mismatch")); return; }
			Disk = CountyContinue.Input;
		}
		else
		{
			// Verify the slot WriteSave wrote, even if the normal event pump has
			// already saved again. Only the next title process chooses CONTINUE.
			const FString ManualId = S47Saves::SaveId(1, TEXT("manual"), 0);
			const auto Entries = Saves.List(1);
			const auto* Entry = Entries.FindByPredicate([&](const FS47SaveMeta& Item){ return Item.Id == ManualId; });
			if (!Entry || Entry->bChewed || Entry->Kind != TEXT("manual") || Entry->CaseId != 1 || Entry->Slot != 0)
			{ Fail(TEXT("missing manual slot")); return; }
			Disk = Saves.Load(ManualId);
			UE_LOG(LogS47Flow, Display, TEXT("S47 County manual readback id=%s latest=%s"), *ManualId, *Entries[0].Id);
		}
		FStart Check;
		Check.State = Disk;
		S47CountySave::FPose Expected;
		const FVector Feet(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z);
		if (CaseMap(Disk) != ECaseMap::County || !ResolveCountyCase(GameWorld(), Check, Expected)
			|| !Feet.Equals(Expected.Feet, .03) || !M->World->SaroTruck()
			|| !M->World->SaroTruck()->Position.Equals(Expected.Truck, .03))
		{ Fail(TEXT("saved positions disagree with live positions")); return; }
		if (bContinue)
		{
			const auto Free = S47J::Obj(Disk,TEXT("freeform"));
			const auto Field = S47J::Obj(Free,TEXT("field"));
			if (S47J::Num(Free,TEXT("cash"),-1.) != M->Freeform->Budget() ||
				!FMath::IsNearlyEqual(S47J::Num(Field,TEXT("fuel"),-1.),M->Freeform->Field->VehicleFuel(),1.e-6))
			{ Fail(TEXT("CONTINUE cash or fuel mismatch")); return; }
			const auto SavedShots = S47J::Arr(S47J::Obj(Disk,TEXT("album")),TEXT("shots"));
			const auto* Loaded = M->Night->Album.Get();
			if (!Loaded || SavedShots.Num() != Loaded->Shots().Num())
			{ Fail(TEXT("CONTINUE album size mismatch")); return; }
			for (int32 I=0; I<SavedShots.Num(); ++I)
			{
				const auto& Live = Loaded->Shots()[I];
				const S47J::FObj Saved = SavedShots[I] && SavedShots[I]->Type == EJson::Object ? SavedShots[I]->AsObject() : nullptr;
				if (!Saved || Live.bUnavailable || Live.Id.IsEmpty() || Live.Url.IsEmpty() ||
					!Live.Id.Equals(S47J::Str(Saved,TEXT("id")),ESearchCase::CaseSensitive) ||
					!Live.Url.Equals(S47J::Str(Saved,TEXT("url")),ESearchCase::CaseSensitive))
				{ Fail(TEXT("CONTINUE album print mismatch")); return; }
			}
		}
		if (bCircuit)
		{
			const auto* Album=M->Night->Album.Get();
			if (!Album || Album->Shots().IsEmpty()) { Fail(TEXT("album empty"));return; }
			const auto& Shot=Album->Shots().Last();
			if (Shot.bUnavailable || !Shot.Pose || !Shot.Pose->Valid() || !Shot.Url.StartsWith(TEXT("data:image/"))
				|| (bNew && Shot.Id!=Journey.Print)) { Fail(TEXT("album print lost")); return; }
			UE_LOG(LogS47Flow,Display,TEXT("S47 Journey album %s count=%d data=%08x"),*Shot.Id,Album->Shots().Num(),FCrc::StrCrc32(*Shot.Url));
			FScreenshotRequest::RequestScreenshot(User/(bNew?TEXT("saved.png"):TEXT("continued.png")),true,false);
		}
		if (bContinue)
		{
			UE_LOG(LogS47Flow, Display, TEXT("S47 County CONTINUE after id=%s album=%d"), *CountyContinue.Selected, M->Night->Album->Shots().Num());
			CountyContinue = FCountyContinueProof{};
		}
		UE_LOG(LogS47Flow, Display, TEXT("S47 County file %s: operator=%s truck=%s cash=%d fuel=%.6f"), bRead && !bNew ? TEXT("CONTINUE") : TEXT("WRITE"),
			*Feet.ToString(), *Expected.Truck.ToString(), M->Freeform->Budget(), M->Freeform->Field->VehicleFuel());
		if (bLights)
		{
			if (S47J::Bool(S47J::Obj(Disk,TEXT("eastWingDoors")),TEXT("garageTubes"),true))
			{ Fail(TEXT("requires night return save with garage switch off")); return; }
			const double Hour=FS47Happenings::NightHour(M->Freeform->Clock());
			if (!(Hour>=20. && Hour<30.)) { Fail(TEXT("outside night fixture hours")); return; }
			for (const TCHAR* Name:{TEXT("garage-off.png"),TEXT("garage-on.png"),TEXT("control.png")})
				if (FPaths::FileExists(User/Name)) { Fail(TEXT("existing lamp shot")); return; }
			StoryTitleTestStage=5;
			StoryTitleTestT=0.;
			Journey.Next(90);
			return;
		}
		if (bCircuit)
			GameWorld()->GetTimerManager().SetTimerForNextTick([] {
				FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
				{ FPlatformMisc::RequestExitWithStatus(false,0);return false; }),1.f);
			});
		StoryTitleTestStage = -1;
		return;
	}
#endif
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TitleTextureContract")))
 {
  if(StoryTitleTestStage<0)return;
  StoryTitleTestT+=Dt;
  const FString Proof=FPaths::ProjectSavedDir()/TEXT("TitleTest");
  static TArray<TSharedPtr<FJsonValue>> Evidence;
  auto Finish=[&](bool Good,const FString& Why)
  {
   IFileManager::Get().MakeDirectory(*Proof,true);auto O=S47J::New();S47J::Set(O,TEXT("status"),Good?TEXT("PASS"):TEXT("FAIL"));S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("scope"),TEXT("title-texture-lifecycle-fixture"));
   S47J::Set(O,TEXT("method"),TEXT("Bounded title PCM selftest plus actual Flow MenuMusic/StopMusic/ToTitle and Main mode guard. Explicit Play-mode fixture, not a full StartGame or listening acceptance."));O->SetArrayField(TEXT("evidence"),Evidence);
   FFileHelper::SaveStringToFile(S47J::Write(O),*(Proof/TEXT("result.json")));StoryTitleTestStage=-1;FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
  };
  auto Check=[&](bool Good,const FString& What){auto O=S47J::New();S47J::Set(O,TEXT("pass"),Good);S47J::Set(O,TEXT("check"),What);Evidence.Add(MakeShared<FJsonValueObject>(O));UE_LOG(LogS47Flow,Display,TEXT("S47 title texture %s: %s"),Good?TEXT("PASS"):TEXT("FAIL"),*What);if(!Good)Finish(false,What);return Good;};
  FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  if(!User.StartsWith(TEXT("/tmp/S47-night-20261103-title-"))){Check(false,TEXT("isolated title contract profile required"));return;}
  if(StoryTitleTestT>30){Finish(false,TEXT("bounded title lifecycle timeout"));return;}
  if(!M||!M->Audio||!M->Web||!M->Web->IsLoaded()||bStarting||StoryTitleTestT<.3)return;
  auto Next=[&](int32 Stage){StoryTitleTestStage=Stage;StoryTitleTestT=0;};
  if(StoryTitleTestStage==0)
  {
   if(!Check(M->Mode==EMode::Title&&TitleEl.IsValid(),TEXT("native title is present before explicit audio unlock")))return;
   TArray<FString> Lines;const bool Good=US47Audio::TitleTextureSelfTest(Lines);for(const auto& Line:Lines)UE_LOG(LogS47Flow,Display,TEXT("S47 title texture PCM: %s"),*Line);
   if(!Check(Good,TEXT("bounded production PCM selftest: finite soft samples, single graph and silence after stop")))return;
   const auto Pass=SS47Title::SampleTitlePass(10.5f),Repeat=SS47Title::SampleTitlePass(45.5f);
   if(!Check(!SS47Title::SampleTitlePass(0).bVisible&&!SS47Title::SampleTitlePass(7.9f).bVisible&&!SS47Title::SampleTitlePass(13.f).bVisible&&!SS47Title::SampleTitlePass(42.9f).bVisible&&Pass.bVisible&&Repeat.bVisible&&Pass.Opacity>0&&Pass.Position.Equals(Repeat.Position,.0001f),TEXT("title pass sample is hidden outside five-second window and repeats after 35 seconds")))return;
   if(!Check(M->Audio->Ctx.IsValid(),TEXT("production audio context is ready before menu sound unlock")))return;
   if(!Check(M->Audio->Buf.Contains(TEXT("lic:signal47_menu"))&&M->Audio->Buf.Contains(TEXT("titleMusic")),TEXT("menu music and the kept title track are both in the sound bank")))return;
   bSoundUnlocked=true;MenuMusic();
   if(!Check(M->Audio->TitleTextureOn(),TEXT("actual title MenuMusic enables texture after explicit unlock")))return;
   ShowTitleAgain();ShowTitleAgain();Next(1);return;
  }
  if(StoryTitleTestStage==1)
  {
   if(!Check(TitleEl.IsValid()&&M->Audio->TitleTextureOn(),TEXT("repeated native menu refresh preserves enabled title texture")))return;
   IFileManager::Get().MakeDirectory(*Proof,true);FScreenshotRequest::RequestScreenshot(Proof/TEXT("title-entry.png"),true,false);Next(2);return;
  }
  if(StoryTitleTestStage==2)
  {
   StopMusic(0);if(!Check(!M->Audio->TitleTextureOn(),TEXT("production StopMusic disables title texture")))return;
   ShowTitleAgain();if(!Check(M->Audio->TitleTextureOn(),TEXT("title refresh restarts texture after explicit stop")))return;
   M->Mode=EMode::Play;MenuShotClear();Next(3);return; // Main::Step must clear texture after this Flow step. (MENU-SHOTS2: and the shots' fade)
  }
  if(StoryTitleTestStage==3)
  {
   if(!Check(!M->Audio->TitleTextureOn(),TEXT("Main frame guard stops texture outside title mode")))return;
   ToTitle();
   // Explicit activation event matches the existing title-erasure contract;
   // actual title Tick still enforces gate, visibility and window state.
   FSlateApplication::Get().ProcessApplicationActivationEvent(true);
   UE_LOG(LogS47Flow,Display,TEXT("S47 title texture fixture: synthetic Slate application activation; no human input claimed"));
   Next(4);return;
  }
  if(StoryTitleTestStage==4)
  {
   if(!Check(M->Mode==EMode::Title&&TitleEl.IsValid()&&M->Audio->TitleTextureOn(),TEXT("actual ToTitle restores native menu and texture on reentry")))return;
   FScreenshotRequest::RequestScreenshot(Proof/TEXT("title-reentry.png"),true,false);Next(5);return;
  }
  if(StoryTitleTestStage==5)
  {
   const auto Title=StaticCastSharedPtr<SS47Title>(TitleEl);if(!Title.IsValid()){Check(false,TEXT("native title retained while waiting for visible pass"));return;}
   const float Elapsed=Title->TitlePassElapsed();if(Elapsed<9.f)return;
   if(!Check(Elapsed<13.f&&SS47Title::SampleTitlePass(Elapsed).bVisible&&M->Audio->TitleTextureOn(),TEXT("actual visible native title clock reaches first UFO pass with texture still enabled")))return;
   FScreenshotRequest::RequestScreenshot(Proof/TEXT("title-ufo-pass.png"),true,false);Next(6);return;
  }
  if(StoryTitleTestStage==6){StopMusic(0);if(!Check(!M->Audio->TitleTextureOn(),TEXT("final lifecycle cleanup stops title texture")))return;Finish(true,TEXT("Title pass, texture PCM and native lifecycle passed."));return;}
  return;
 }
}

void US47Flow::RememberTitleErasure()
{
 if(TitleEl.IsValid()) TitleEraseResume=StaticCastSharedPtr<SS47Title>(TitleEl)->Erase47Elapsed();
 if(TitleEraseSound) TitleEraseSound->Stop();
}

void US47Flow::ShowTitle()
{
 RememberTitleErasure();
	// BUMPER-20261117: no "press any key" gate (Unreal needs no first gesture for its sound). The first time, the music
	// and the menu's keys wait for the start tape (S47Bumper) to end or be skipped; with no tape, and back from a night, at once.
	if (bSoundUnlocked) MenuMusic();
	else
	{
		TWeakObjectPtr<US47Flow> Unlock = this;
		S47Bumper::WhenOver([Unlock] { if (!Unlock.IsValid()) return; Unlock->bSoundUnlocked = true; Unlock->MenuMusic(); });
	}
	// FREEFORM-ONLY (Tom 16 Nov): Story is put away; its saves stay on disk untouched but the title does not offer them
	// (Continue and LOAD CASE start Freeform only; starting a Story save would be the one way back in).
	TArray<FS47SaveMeta> Playable = Saves.List();
	Playable.RemoveAll([this](const FS47SaveMeta& Mt) { return Saves.IsStorySave(Mt.Id); });
	TOptional<FS47SaveMeta> Cont;
	if (Playable.Num())
	{
		const int32 Active = Saves.Active();
		const FS47SaveMeta* Pick = Playable.FindByPredicate([Active](const FS47SaveMeta& Mt) { return Mt.CaseId == Active; });
		Cont = Pick ? *Pick : Playable[0];
	}
	FS47TitleOpts O;
 O.bHide47=Saves.Title47Erased(); O.bErase47=Saves.StoryCompleted() && !O.bHide47;
 O.Erase47InitialTime=TitleEraseResume;
 TWeakObjectPtr<US47Flow> Self=this;
 O.OnErase47Start=[Self]
 {
  if(!Self.IsValid() || !Self->bSoundUnlocked) return;
  if(!Self->TitleEraseSound)Self->TitleEraseSound=MakeShared<FS47TitleEraseSound>();
  if(Self->TitleEraseSound->Start(Self->M->Audio,Self->bCalmFlash))++Self->TitleEraseStarts;
 };
 O.OnErase47Done=[Self]
 {
  if(!Self.IsValid())return;
  const bool Saved=Self->Saves.MarkTitle47Erased();
  UE_LOG(LogS47Flow,Display,TEXT("S47: title 47 erasure %s"),Saved?TEXT("retained"):TEXT("not saved"));
 };
	// Continue uses the story name, including legacy numbered save metadata.
	O.Cont = Cont ? FString::Printf(TEXT("CASE %d \u00B7 %s \u00B7 %s \u00B7 %s"), Cont->CaseId, *(Cont->Chapter.StartsWith(TEXT("FREEFORM")) ? Cont->Chapter : S47Theme::ChapterLine(Cont->Chapter).Key), *Cont->Clock, *Cont->Place.ToUpper()) : FString();
	// SAVE-VHS2-20261122: a tiny line under Continue: the tape's label and the first sentence of its synopsis (s47.ui.TitleTape 0: none)
	if (Cont && CVarTitleTape.GetValueOnGameThread() != 0 && S47SaveMenu::Vhs() && !S47SaveMenu::Chewed(*Cont))
	{
		FString Syn = S47SaveMenu::SynopsisOf(*Cont);
		int32 End = INDEX_NONE;
		for (int32 K = 0; K < Syn.Len(); ++K) if ((Syn[K] == TEXT('.') || Syn[K] == TEXT('!') || Syn[K] == TEXT('?')) && (K + 1 >= Syn.Len() || FChar::IsWhitespace(Syn[K + 1]))) { End = K; break; }
		if (End != INDEX_NONE) Syn.LeftInline(End + 1);
		O.Cont += TEXT("\n") + S47SaveMenu::TapeLabel(*Cont) + (Syn.IsEmpty() ? FString() : TEXT(" \u2014 ") + Syn); // (after a newline: the title splits it off)
	}
	// Quit: the desktop's way out
	O.OnDev = [this] { OpenDev(); };
	// INVASION (Tom 16 Nov: «Endre tittelen til INVASION i startmenyen»; was the DEV TOY wave shooter): the same entry as F10 but in a
	// Freeform developer night (case 0, never saved), in every build now that it is stable; a bonus to be unlocked later (open now).
	// Its look: Bodycam unless chosen on the title's LOOK line (kept in the settings store, never in a save); put on the screen as it
	// starts and the player's own look given back as it stops (FS47DevWaves::LookHook).
	{
		const FString Kept = S47J::Str(Store, TEXT("invasionLook"));
		FS47DevWaves::Look() = S47Picture::Normalize(Kept.IsEmpty() ? FString(TEXT("bodycam")) : Kept);
		O.InvasionLook = FS47DevWaves::Look();
		O.OnInvasionLook = [this](const FString& L) { FS47DevWaves::Look() = S47Picture::Normalize(L); StoreSet(TEXT("invasionLook"), FS47DevWaves::Look()); };
		TSharedRef<FString> Own = MakeShared<FString>();
		TWeakObjectPtr<US47Flow> Me = this;
		FS47DevWaves::LookHook() = [Me, Own](const FString& L)
		{
			if (!Me.IsValid()) return;
			if (!L.IsEmpty()) { if (Own->IsEmpty()) *Own = Me->Picture; Me->ApplyPicture(L, false); }
			else if (!Own->IsEmpty()) { Me->ApplyPicture(*Own, false); Own->Empty(); }
		};
	}
	// INVASION-UNLOCK-20261116 (S47Unlocks.h; replaces INVASION-EXTRAS' day rule): LOOP-R12A-20261117, Ward's assessment letter read
	// unlocks it for good (Saved/S47Unlocks.json; the second big night no longer does); the rule is off unless s47.invasion.Lock=1 or
	// -S47InvasionLock, and -S47InvasionOpen keeps it open.
	// Locked, the title shows the line, not usable, and no LOOK or ARENA under it.
	FS47DevWaves::bInvasionUnlocked = S47Unlocks::InvasionOpenNow();
	O.bInvasionLocked = !FS47DevWaves::bInvasionUnlocked;
	// D76-MENU (Tom 16 Nov): in this process, not a relaunch. The relaunched packaged game came up in a developer Story night
	// (-S47Freeform starts Freeform only under a /tmp profile), where the shooter waited for Freeform for ever. Now a Freeform
	// developer night (case 0, never saved) starts here and the shooter starts in it; the title's QUIT TO TITLE comes back here.
	O.OnDevWaves = [this]
	{
		if (bStarting || M->Mode != EMode::Title || M->UI->Modal()) return;
		UE_LOG(LogS47Flow, Display, TEXT("S47: INVASION: a Freeform developer night in this process, the shooter to start at SARO (look %s)"), *FS47DevWaves::Look());
		FS47DevWaves::PlayNow(true);
		FStart S; S.bDev = true; S.bFreeform = true;
		StartGame(S);
	};
	O.OnQuit = [this] { UKismetSystemLibrary::QuitGame(M->Hud, M->Hud ? M->Hud->GetOwningPlayerController() : nullptr, EQuitPreference::Quit, false); };
	FString Version;
	if (!GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Version, GGameIni)) GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Version, GEngineIni);
	O.Version = FString::Printf(TEXT("VERSION %s"), Version.IsEmpty() ? TEXT("0.0") : *Version); // D46: Tom wants the version on the start screen
	O.OnContinue = [this, Cont] { if (Cont) OpenSave(*Cont); };
	O.OnFreeform = [this] { RequestNewFreeform(); };
	// (NEW STORY is gone from the title, Tom 16 Nov; RequestNewFreeform(true) and the legacy opening stay for DEVELOPER and the tests.)
	O.bCanLoad = Playable.Num() > 0;
	O.OnLoad = [this, Playable]
	{
		FS47SaveMenuOpts S;
		S.Mode = TEXT("load"); S.Metas = Playable; S.ActiveCase = Saves.Active(); S.bFallback = Saves.bFallback;
		S.OnLoad = [this](const FS47SaveMeta& Mt) { OpenSave(Mt); };
		S.OnDelete = [this](const FS47SaveMeta& Mt, FString& Err) { return Saves.Remove(Mt.Id, Err); };
		S.OnBack = [this] { if (M->Mode == EMode::Title) ShowTitleAgain(); };
		S47SaveMenu::Open(M->UI, S);
	};
	O.OnSettings = [this]
	{
		FS47PauseOpts S = Settings();
		S.Title = TEXT("Settings"); S.bSettingsOnly = true; S.OnResume = [] {}; S.OnTitle = [] {};
		M->UI->Pause(S);
	};
	// the warning before the night: flashing images near the end, or slow fades instead
	O.bCalm = bCalmFlash;
	O.OnFlashPick = [this](bool bCalm) { bCalmFlash = bCalm; ApplyPicture(Picture, false); StoreSet(TEXT("calmFlash"), bCalm); };
 auto Leaving=[this](TFunction<void()> Fn)->TFunction<void()>{return [this,Fn=MoveTemp(Fn)]{RememberTitleErasure();if(Fn)Fn();};};
 O.OnLastBroadcast=Leaving([this] { StartLastBroadcast(); });
 O.OnMidnight=Leaving([this] { StartMidnight(); });
	O.OnJoinCounty=[this] { FS47MidnightLink::OpenJoin(M); };
 O.OnContinue=Leaving(MoveTemp(O.OnContinue));
 O.OnFreeform=Leaving(MoveTemp(O.OnFreeform));O.OnLoad=Leaving(MoveTemp(O.OnLoad));
 O.OnSettings=Leaving(MoveTemp(O.OnSettings));O.OnDev=Leaving(MoveTemp(O.OnDev));O.OnDevWaves=Leaving(MoveTemp(O.OnDevWaves));O.OnQuit=Leaving(MoveTemp(O.OnQuit));
	M->UI->RemoveScreen(TitleEl);
	TitleEl = M->UI->Title(O);
#if !UE_BUILD_SHIPPING
	// ONE-STATION-20261208: -S47DeadAirShop goes from the first title straight into DEAD AIR COUNTY (5 s for the title's town and camera),
	// which then opens its shop (StartLastBroadcast): the station's pictures and check in Dead Air without the menu
	static bool bDeadAirAsked = false;
	if (!bDeadAirAsked && FParse::Param(FCommandLine::Get(), TEXT("S47DeadAirShop")))
	{
		bDeadAirAsked = true;
		TWeakObjectPtr<US47Flow> WeakFlow = this;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakFlow](float) { if (WeakFlow.IsValid() && WeakFlow->M && WeakFlow->M->Mode == EMode::Title) { WeakFlow->RememberTitleErasure(); WeakFlow->StartLastBroadcast(); } return false; }), 5.f);
	}
#endif
	TitleView(true);
	// SAVE-SAFETY-20261116: what the save store set aside or recovered when it opened, said once on the title
	for (const FString& Notice : Saves.TakeNotices()) M->UI->Toast(Notice, 8);
	UE_LOG(LogS47Flow, Display, TEXT("S47: title shown%s, %d saves"), S47Bumper::Playing() ? TEXT(" (behind the start tape)") : TEXT(""), Saves.List().Num());
	S47Startup::AllowPointerCaptureWhileInactive(); // WINDOWED-CLICK-20261116 (idempotent; Slate is surely up here)
	S47Startup::LogPointerState(TEXT("title shown"));
	// the developer screen straight away, for its screenshot (Scripts/screenshots.sh dev)
	static bool bDevShown = false;
	if (!bDevShown && FParse::Param(FCommandLine::Get(), TEXT("S47DevScreen"))) { bDevShown = true; OpenDev(); }
}

void US47Flow::ShowTitleAgain()
{
 RememberTitleErasure();
	M->UI->RemoveScreen(TitleEl);
	TitleEl.Reset();
	ShowTitle();
}

void US47Flow::RequestNewFreeform(bool bStory)
{
 if (bStarting || M->Mode != EMode::Title) return;
 auto Choose = [this,bStory](bool bLethal)
 {
  UE_LOG(LogS47Flow,Display,TEXT("S47: Freeform consequences selected: %s"),bLethal?TEXT("reload"):TEXT("local recovery"));
  M->UI->Close();
  auto Start = [this,bLethal,bStory](int32 Id,bool bReplace)
  { FStart S; S.CaseId=Id; S.bReplaceCase=bReplace; S.bFreeform=true; S.bLethal=bLethal;
    if (!S47CountyMap::IsCountyE(GameWorld()))
    {
     MenuShotClear();
     if (!TravelToCase(GameWorld(), S47CountyMap::CountyE, S)) ShowTitleAgain();
     else
     {
      M->UI->RemoveScreen(TitleEl);
      TitleEl.Reset();
      StopMusic(0.f);
     }
     return;
    }
    StartGame(S); };
  // SAVE-SAFETY-20261116: a case of only Story saves is free for Freeform (its saves are archived at the first save, never deleted)
  const int32 Free = Saves.FreeFreeformCase();
  if (Free && !Saves.List(Free).Num()) { Start(Free,false); return; }
  if (Free)
  {
   // SAVE-SAFETY-20261117: the case holds saves (Story ones): asked first, as they are archived at the new game's first save
   FS47SaveMenuOpts O; O.Mode=TEXT("new"); O.bNewFreeform=true; O.Metas=Saves.List(); O.ActiveCase=Saves.Active(); O.AskCase=Free;
   O.OnNewCase=[Start](int32 Id) { Start(Id,true); }; S47SaveMenu::Open(M->UI,O);
   return;
  }
  FS47SaveMenuOpts O; O.Mode=TEXT("new"); O.bNewFreeform=true; O.Metas=Saves.List(); O.ActiveCase=Saves.Active();
  O.OnNewCase=[Start](int32 Id) { Start(Id,true); }; S47SaveMenu::Open(M->UI,O);
 };
 // A start choice stays open until an explicit selection or Back. The generic
 // document shell dismisses on backdrop clicks and has no menu keyboard focus.
 M->UI->Open(SNew(SS47FreeformStart).Story(bStory).OnChoose(Choose).OnBack([this] { M->UI->Close(); }));
}

void US47Flow::RequestNewNight(int32 InCaseId, bool bReplace)
{
	if (bStarting || M->Mode != EMode::Title || Opening->Active()) return;
	FS47OpeningChoice C;
	C.CaseId = InCaseId; C.bReplace = bReplace;
	Opening->Open(C);
}

// Open a save: from the title, the pause menu or Continue.
void US47Flow::OpenSave(const FS47SaveMeta& Meta)
{
	// SAVE-SAFETY-20261116: a save from a newer build is not opened (this build would drop what it does not know at the first autosave)
	if (const FString Newer = Saves.NewerBuild(Meta.Id); !Newer.IsEmpty())
	{
		if (M->Mode != EMode::Play) ShowTitleAgain();
		M->UI->Toast(FString::Printf(TEXT("Saved by a newer build (%s). Not opened."), *Newer), 6);
		return;
	}
	const S47J::FObj State = Saves.Load(Meta.Id);
 if (State)
 {
  const FString Identity=S47J::Str(State,TEXT("sessionMode"),TEXT("story"));
  const auto F=S47J::Obj(State,TEXT("freeform")); const auto V=F?F->TryGetField(TEXT("v")):nullptr;
  if ((Identity!=TEXT("story")&&Identity!=TEXT("freeform")) || (Identity==TEXT("freeform")&&(!V||V->Type!=EJson::Number||V->AsNumber()!=1)))
  { M->UI->Toast(TEXT("This save needs a compatible session version. The current game is still running."),5); return; }
 }

	if (!State.IsValid())
	{
		M->UI->Toast(TEXT("That save could not be read. Your other saves are unchanged."), 5);
		if (M->Mode != EMode::Play) ShowTitleAgain();
		return;
	}
	FStart S;
	S.CaseId = Meta.CaseId; S.Playtime = Meta.Playtime; S.State = State;
	const ECaseMap Map = CaseMap(State);
	if (Map == ECaseMap::Unsupported)
	{
		if (M->Mode != EMode::Play) ShowTitleAgain();
		M->UI->Toast(TEXT("This save needs a different world version."), 5);
		return;
	}
	const bool bCounty = Map == ECaseMap::County;
#if WITH_DEV_AUTOMATION_TESTS
	if (bCounty && !CountyContinue.Before.IsEmpty() && FParse::Param(FCommandLine::Get(), TEXT("S47CountyFileTest")))
	{
		UE_LOG(LogS47Flow, Display, TEXT("S47 County CONTINUE before id=%s expected=%s"), *Meta.Id, *CountyContinue.Before);
		if (S47CountyMap::IsCountyE(GameWorld()))
		{
			CountyContinue.Selected = Meta.Id;
			CountyContinue.Input = State;
		}
	}
#endif
	if (bCounty != S47CountyMap::IsCountyE(GameWorld()))
	{
		MenuShotClear();
		// D335 cases return to their own reference map. Never overwrite them with an inferred position.
		if (!TravelToCase(GameWorld(), bCounty ? S47CountyMap::CountyE : S47CountyMap::Main, S, Meta.Id))
		{
			if (M->Mode != EMode::Play) ShowTitleAgain();
			M->UI->Toast(TEXT("The saved map could not be opened."), 5);
			return;
		}
		Opening->Dismiss();
		if (M->Mode == EMode::Play) LeavePlay();
		else
		{
			// The viewport survives OpenLevel. The new Flow cannot remove this screen.
			M->UI->RemoveScreen(TitleEl);
			TitleEl.Reset();
			M->UI->Close(true);
			StopMusic(0.f);
		}
		return;
	}
	StartGame(S);
}

// ---------- a night ----------

bool US47Flow::SelectMidnightFromTitleForTest()
{
	if (M->Mode != EMode::Title || !TitleEl || M->UI->Modal()) return false;
	const TSharedPtr<SS47Title> Title = StaticCastSharedPtr<SS47Title>(TitleEl);
	return Title->ChooseLineForTest(TEXT("CALICHE NIGHT SHIFT")) && M->Midnight.IsValid();
}

bool US47Flow::SelectCountyDeskFromTitleForTest()
{
	if(M->Mode!=EMode::Title || !TitleEl || M->UI->Modal()) return false;
	const auto Title=StaticCastSharedPtr<SS47Title>(TitleEl);
	return Title->ChooseLineForTest(TEXT("JOIN COUNTY DESK")) && M->UI->Modal();
}

namespace
{
// Printed artwork belongs to this shift. The world actor outlives both the broadcast and its walks.
TArray<TWeakObjectPtr<UWidgetComponent>> HangRadioPrints(AActor* Owner, const UStaticMeshComponent* RadioFrame)
{
 TArray<TWeakObjectPtr<UWidgetComponent>> Prints;
 auto Hang=[&](const TCHAR* File,const FVector& Position,const FRotator& Rotation,FIntPoint Pixels,double WidthCm)
 {
  UTexture2D* Texture=S47Image::FromFile(FPaths::ProjectContentDir()/TEXT("LastBroadcast/Art")/File);
  if(!Texture) return;
  auto* Face=NewObject<UWidgetComponent>(Owner);
  Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Face->SetDrawSize(FVector2D(Pixels.X,Pixels.Y));
  Face->SetManuallyRedraw(true);
  Face->SetWorldTransform(FTransform(Rotation,S47Three::ToUE(Position),FVector(WidthCm/Pixels.X)));
  Face->SetSlateWidget(SNew(SImage).Image(S47Game::Picture(Texture)));
  Face->RegisterComponent();
  Face->RequestRenderUpdate();
  Prints.Add(Face);
 };
 FVector Stand,Board;
 if(S47TownRemodel::Point(TEXT("radio"),TEXT("radio_board"),Stand,&Board))
 {
  const FVector Normal=S47Three::DirToUE(Stand-Board).GetSafeNormal2D();
  const FVector InRoom=FVector(Normal.X,0,Normal.Y)*.035;
  Hang(TEXT("caliche-1420.jpg"),Board+InRoom,Normal.Rotation(),{440,224},58.);
 }
 FVector Console;
 if(S47TownRemodel::Point(TEXT("radio"),TEXT("console"),Stand,&Console))
 {
  // The record bin is immediately to the left of the console, within reach of the operator.
  FVector RecordPos=Console+FVector(-1.03,.01,-2.34);
  FRotator RecordRot(90,-62,0);
  if(RadioFrame)
  {
   const FTransform& Frame=RadioFrame->GetComponentTransform();
   RecordPos=Console+S47Three::ToThree(Frame.TransformVectorNoScale(S47Three::ToUE(FVector(-1.03,.01,-2.34))));
   RecordRot=(Frame.GetRotation()*FQuat(RecordRot)).Rotator();
  }
  Hang(TEXT("missing-calf.jpg"),RecordPos,RecordRot,{320,320},30.);
 }
 return Prints;
}
}

void US47Flow::StartLastBroadcast()
{
 if (bStarting || bInRadioStudio || M->Mode!=EMode::Title || !M->World || !TitleCamera) return;
 const FString PreviousArea=M->World->Area;
 M->World->Enter(TEXT("diner"));
 FVector Console;
 if (!S47TownRemodel::Point(TEXT("radio"),TEXT("console"),Console))
 {
  M->World->Enter(PreviousArea);
  M->UI->Toast(TEXT("1420 AM studio is unavailable."),4);
  return;
 }
 bInRadioStudio=true;
 MenuShotClear();
 StopMusic(.2f);
 M->UI->RemoveScreen(TitleEl);
 TitleEl.Reset();
 TitleCamera->GetCameraComponent()->SetFieldOfView(82.f);
 TWeakObjectPtr<US47Flow> Self=this;
 const auto Studio=SNew(SWidgetSwitcher);
 const TWeakPtr<SWidgetSwitcher> WeakStudio=Studio;
 auto Leave=[Self] { if (Self.IsValid()) Self->M->UI->Close(); };
 const auto Session=MakeShared<S47LastBroadcast::FStudio>();
 TWeakPtr<S47LastBroadcast::FStudio> WeakSession=Session;
 auto Floor=[WeakStudio,WeakSession] {
  const auto Pages=WeakStudio.Pin();
  const auto Show=WeakSession.Pin();
  if(!Pages || !Show || !Pages->GetNumWidgets()) return;
  Pages->SetActiveWidgetIndex(0);
  const auto Walk=Pages->GetActiveWidget().ToSharedRef();
  S47ArchiveWalk::ResumeStudio(Walk,Show->MayAuditTape(),Show->MayShop(false)||Show->MayShop(true));
  FSlateApplication::Get().SetAllUserFocus(Walk,EFocusCause::SetDirectly);
 };
 *Session=S47LastBroadcast::MakeStudio(Leave,Floor);
 auto AtStation=[Self,WeakStudio,WeakSession,Floor](FName Station) {
  const auto Pages=WeakStudio.Pin();
  const auto Show=WeakSession.Pin();
  if(!Self.IsValid() || !Pages || !Show || Pages->GetActiveWidgetIndex()!=0) return;
  const auto Walk=Pages->GetActiveWidget().ToSharedRef();
  if(Station==TEXT("shop"))
  {
   const bool Coffee=Show->MayShop(true) && !Show->MayShop(false);
   const bool Order=Show->MayShop(Coffee) && Show->BeginShop(Coffee);
   auto Back=[WeakStudio,WeakSession,Floor,Coffee,Order](bool Purchased) {
    const auto Host=WeakStudio.Pin();
    const auto Program=WeakSession.Pin();
    if(!Host || !Program) return;
    const auto Trip=Host->GetActiveWidget();
    Host->SetActiveWidgetIndex(0);
    if(Trip) Host->RemoveSlot(Trip.ToSharedRef());
    if(Order) Program->StoreReturn(Coffee,Purchased);
    Program->Zone(0);
    Floor();
   };
   S47ArchiveWalk::SuspendStudio(Walk);
   const auto Trip=S47BroadcastErrand::Make(Self->M->Player,Self->TitleCamera,Coffee,MoveTemp(Back),Show->Zone,true,!Order,Show->TickFloor);
   Pages->AddSlot()[Trip];
   Pages->SetActiveWidgetIndex(2);
   FSlateApplication::Get().SetAllUserFocus(Trip,EFocusCause::SetDirectly);
   return;
  }
  if(!Show->Use(Station)) return;
  S47ArchiveWalk::SuspendStudio(Walk);
  Pages->SetActiveWidgetIndex(1);
  FSlateApplication::Get().SetAllUserFocus(Show->Panel,EFocusCause::SetDirectly);
 };
#if !UE_BUILD_SHIPPING
 // ONE-STATION-20261208: -S47DeadAirShop opens the shop at once after the studio (browse only, as walking in without the errand): the
 // station's pictures and -S47OneStationCheck reach Dead Air's shop without playing a broadcast to the cassette run
 const auto OpenShopForTest=AtStation;
#endif
 const auto Walk=S47ArchiveWalk::MakeStudio(M->Player,TitleCamera,MoveTemp(AtStation),Session->Tape,Session->Objective,Session->TickFloor,Leave);
 Studio->AddSlot()[Walk];
 Studio->AddSlot()[Session->Panel.ToSharedRef()];
 const UStaticMeshComponent* RadioFrame=M && M->Web && M->Web->CountyRadio.IsValid() && S47CountyMap::IsCountyE(GameWorld()) ? M->Web->CountyRadio->RadioFrame() : nullptr;
 const auto Prints=HangRadioPrints(TitleCamera,RadioFrame);
 const TWeakPtr<SWidget> WeakWalk=Walk;
 M->UI->Open(Studio,[Self,PreviousArea,Prints,Session,WeakWalk] {
  if(const auto FloorWidget=WeakWalk.Pin()) S47ArchiveWalk::FinishStudio(FloorWidget.ToSharedRef());
  for(const auto& Print:Prints) if(Print.IsValid()) Print->DestroyComponent();
  if (!Self.IsValid()) return;
  S47TownRemodel::SetRadioArchiveReading(false);
  Self->bInRadioStudio=false;
  Self->M->World->Enter(PreviousArea);
  Self->ShowTitleAgain();
 });
 Floor();
 UE_LOG(LogS47Flow,Display,TEXT("S47: DEAD AIR COUNTY opened on the studio floor at 1420 AM"));
#if !UE_BUILD_SHIPPING
 if(FParse::Param(FCommandLine::Get(),TEXT("S47DeadAirShop")))
 {
  OpenShopForTest(TEXT("shop"));
  UE_LOG(LogS47Flow,Display,TEXT("S47: DEAD AIR COUNTY shop opened for a test (-S47DeadAirShop), errand %s"),S47BroadcastErrand::Active()?TEXT("on"):TEXT("NOT on"));
 }
#endif
}

void US47Flow::StartMidnight(bool bCountyFloor)
{
	if (bStarting || (M->Mode != EMode::Title && !M->Midnight)) return;
	if (!M->World || !M->Web || !M->Web->IsLoaded() || !M->Player) return;
	if (!S47CountyMap::IsCountyE(GameWorld()))
	{
		FStart S;
		S.bMidnight = true;
		S.bCountyFloor = bCountyFloor;
		MenuShotClear();
		if (!TravelToCase(GameWorld(), S47CountyMap::CountyE, S))
		{
			if (M->Mode != EMode::Play) ShowTitleAgain();
			M->UI->Toast(TEXT("Caliche Night Shift map could not be opened."), 5);
			return;
		}
		Opening->Dismiss();
		if (M->Mode == EMode::Play) LeavePlay();
		else
		{
			M->UI->RemoveScreen(TitleEl);
			TitleEl.Reset();
			M->UI->Close(true);
			StopMusic(0.f);
		}
		return;
	}
	bStarting = true;
	RememberTitleErasure();
	M->UI->RemoveScreen(TitleEl);
	TitleEl.Reset();
	M->UI->Close(true);
	StopMidnight();
	if (!S47CountyMap::RebaseOrigin(GameWorld(), M->Web, S47CountyMap::Fuel, true))
	{
		UE_LOG(LogS47Flow, Error, TEXT("S47: Caliche Night Shift failed to rebase origin to Fuel"));
		bStarting = false;
		if (M->Mode != EMode::Title) ToTitle();
		else ShowTitleAgain();
		M->UI->Toast(TEXT("Caliche Night Shift could not be opened."), 5);
		return;
	}
	bMidnightRebased = true;
	M->Web->SetPlayerEye(M->Player->EyeUE());
	M->UI->ClearToasts();
	ClearPendingAutosave();
	CaseId = 0;
	bDevRun = false;
	M->SessionMode = ES47SessionMode::Midnight;
	M->Mode = EMode::Play;
	M->Playtime = 0;
	PlayInput();
	StopMusic(.5f);
	if (M->Audio) M->Audio->Silence(false);
	if (M->Story) M->Story->SetClock(22 * 3600.);
	M->Midnight = MakeShared<FS47MidnightShift>(M);
	if (M->World->bDriving) M->World->StopDriving();
	M->World->Enter(TEXT("diner"));
	bStarting = false;
	if(bCountyFloor) M->Midnight->BeginCountyFloor(); else M->Midnight->Begin();
	M->Web->SetPlayerEye(M->Player->EyeUE());
	UE_LOG(LogS47Flow, Display, TEXT("S47: Caliche Night Shift opened"));
}

void US47Flow::StopMidnight()
{
	if (M && M->Midnight)
	{
		M->Midnight->Stop();
		M->Midnight.Reset();
		M->SessionMode = ES47SessionMode::Story;
	}
	if (bMidnightRebased)
	{
		if (S47CountyMap::IsCountyE(GameWorld()) && M && M->Web)
		{
			if (S47CountyMap::RebaseOrigin(GameWorld(), M->Web, S47CountyMap::Saro))
			{
				bMidnightRebased = false;
				if (M->Player) M->Web->SetPlayerEye(M->Player->EyeUE());
			}
		}
		else
		{
			bMidnightRebased = false;
		}
	}
}

void US47Flow::StartGame(const FStart& Request)
{
 RememberTitleErasure();
	if (bStarting) return;
	FStart O = Request;
	const bool bCountyRestore = O.State && S47CountyMap::IsCountyE(GameWorld());
	S47CountySave::FPose Expected;
	if (O.State && (CaseMap(O.State) != (bCountyRestore ? ECaseMap::County : ECaseMap::Legacy)
		|| (bCountyRestore && (!M->World || !M->Player || !M->Night || !ResolveCountyCase(GameWorld(), O, Expected)))))
	{
		if (M->Mode != EMode::Play) ToTitle();
		M->UI->Toast(TEXT("The saved map or one of its location markers is unavailable."), 6);
		return;
	}
 const FString Identity = S47J::Str(O.State,TEXT("sessionMode"),TEXT("story"));
 const bool bFreeform = O.State ? Identity==TEXT("freeform") : O.bFreeform;
 if (O.State && (Identity!=TEXT("story") && Identity!=TEXT("freeform"))) { M->UI->Toast(TEXT("This session mode is not supported by this version."),5); return; }
 const auto FreeState=S47J::Obj(O.State,TEXT("freeform"));
 const auto FreeVersion=FreeState?FreeState->TryGetField(TEXT("v")):nullptr;
 if (bFreeform && O.State && (!FreeVersion || FreeVersion->Type!=EJson::Number || FreeVersion->AsNumber()!=1))
 { M->UI->Toast(TEXT("This Freeform save version cannot be opened safely."),5); return; }
 if (O.State && M->Mode == EMode::Play) LeavePlay();
 StopMidnight();
 if (M->Freeform) M->Freeform->Stop();
 if (M->RoomLights) M->RoomLights->Stop();
 S47PassCurve::Release(M); // PASS-CURVE-20261203: a pass under way when a game is started or continued: its lamps and crickets given back
 S47FeltEvents::Release(M); // FELT-EVENTS-20261204: a lamp or room put out by a scene event given back
 // MISSION-LIGHT-20261116: lines still queued from before a load (Alderete's «You leave the barn behind») do not show in the game loaded.
 if (M->UI) M->UI->ClearToasts();
 if (M->World) M->World->ResetCabSwitches(); // TRUCK-SWITCHES-20261118: the truck's CB on again in a new game or a Continue
 Journal.Load(S47J::Obj(O.State,TEXT("journal")));
 if(M->UI)M->UI->NbTab=TEXT("tasks");
 M->SessionMode = bFreeform ? ES47SessionMode::Freeform : ES47SessionMode::Story;
 // G2-20261119: NEW STORY (a Freeform session marked as Story) is gone; a save's storyDirector field is read as nothing.
 // The shared world is built before mode selection. Apply its farm layout before
 // any restored truck/player pose is tested against the area's ground.
 if (!S47CountyMap::IsCountyE(GameWorld())) S47FarmWorld::Reconcile(M);
 bDeathShown=false;
	bStarting = true;
	if (M->HighwayUfo) M->HighwayUfo->Stop();
	if (M->DevEvents) M->DevEvents->Stop();
	if (M->FieldRadio) M->FieldRadio->Stop();
	if (M->Evening) M->Evening->Stop();
	const bool bEveningTimeline = !bFreeform && ((!O.State.IsValid() && O.Jump.IsEmpty()) || S47J::Int(O.State,TEXT("timelineVersion"),1)==2);
	const auto EveningSaved = S47J::Obj(O.State,TEXT("evening"));
	const bool bOpening = bEveningTimeline && (!O.State.IsValid() || S47J::Str(O.State,TEXT("checkpoint"))==TEXT("evening"));
	M->Story->bEveningTimeline=bEveningTimeline; M->Story->bOpeningHeld=false;
	Opening->Dismiss();
	bDevRun = O.bDev;
	bSoundUnlocked = true;
	M->UI->RemoveScreen(TitleEl);
	TitleEl.Reset();
	M->UI->Close(true);
	M->UI->Fade(true, FString());
	M->Mode = EMode::Play;
	PlayInput();
	// (TUNING RECEIVERS: the sounds are not decoded late here)
	if (M->Audio) M->Audio->Silence(false);
	StopMusic(1.2f); // the title screen's music
	// SAVE-SAFETY-20261116: replacing a case deletes nothing. Its saves stay until the new game's first save, which moves them to
	// archive/ (S47Saves.h ReplaceOnFirstSave); a game started some other way first forgets a replacement not yet made.
	Saves.CancelReplace();
	if (O.bReplaceCase) Saves.ReplaceOnFirstSave(O.CaseId);
	// a save made at the station or in room 6 needs that area (the exported world has them all)
	const FString SavedArea = S47J::Str(O.State, TEXT("area"));
	const FString Area = SavedArea == TEXT("station01") || SavedArea == TEXT("room6") || SavedArea == TEXT("diner") || SavedArea == TEXT("road") ? SavedArea : FString(TEXT("saro"));
	CaseId = O.CaseId;
	M->Playtime = O.Playtime;
	if (!bCountyRestore && CaseId) Saves.SetActive(CaseId);
	if (M->Audio) M->Audio->StartRoomTone();
	// (audio.startNight, space = 'room': the night's sound starts with the HUD)
	// (world.placeTruck and the odometer: S47Away's restore, in main.ts's order)
	if (M->World) M->World->Enter(TEXT("saro")); else if (M->Web) M->Web->Enter(TEXT("saro"));
	Restoring = O.State;
	bRestoringNow = true;
	// what is saved for the systems not ported yet goes back into the next save as it was
	Carry = O.State.IsValid() ? S47J::Clone(O.State) : S47J::FObj();
	// the flashlight, the seen log, the curve, townSeen, glimpses, nightEvents and the album (S47Night)
	if (M->Night) M->Night->Restore(O.State);
	// (Night::Restore puts the rest back in main.ts's order: the town's, the times away, the phones, the thread)
	const FString Checkpoint = O.State.IsValid() ? S47J::Str(O.State, TEXT("checkpoint")) : FString();
	if (bFreeform) M->Story->BeginFreeform(S47J::Obj(O.State,TEXT("routine")));
	else if (bOpening) { M->Story->Reset(); M->Story->bOpeningHeld=true; }
	else StartStory(!Checkpoint.IsEmpty() ? Checkpoint : O.Jump);
	if (LoadBoard && O.State.IsValid()) LoadBoard(S47J::Obj(S47J::Obj(O.State, TEXT("case")), TEXT("board")));
	// the doors as they were left
	if (const S47J::FObj Doors = S47J::Obj(O.State, TEXT("doors")); Doors.IsValid() && M->Web)
	{
		for (const auto& KV : Doors->Values)
		{
			bool bOpen = false;
			KV.Value->TryGetBool(bOpen);
			M->Web->SetDoorById(FString(*KV.Key), bOpen, true);
		}
	}
	// saroDark.restore, follow.restore, arrayBack.restore, reelTape.stop (S47SaroNight)
	if (M->SaroNight) M->SaroNight->Restored();
	// the archive and the field book (S47Phones)
	if (M->Phones) M->Phones->Restored();
	// abduction.refile, lostNights.restore (S47Away)
	if (M->Away) M->Away->Restored();
	// the town's papers, motelTv (S47TownLayer)
	if (M->TownLayer) M->TownLayer->Refile(O.State);
	bRestoringNow = false;
	MilestoneMark = MilestoneNow(); // AUTOSAVE-GAP-20261124: what was loaded is no milestone
	Restoring.Reset();
	// roadside.reset is in TownLayer::Refile; the CB is its own port.
	M->ResetRadio(M->Story ? M->Story->Clock() : 0);
	if (M->Audio) M->Audio->StopPhoneCalls();
	// world.enter(area); (placeAtStation, placeAtDiner: the world's, not ported yet) (through the world,
	// so its area is the one the chapters ask for: chapter four in room 6)
	if (M->World && Area != TEXT("saro")) M->World->Enter(Area);
	else if (M->Web && Area != TEXT("saro")) M->Web->Enter(Area);
	// if (world.area === 'room6') world.placeAtRoom6()
	if (M->World && M->World->Area == TEXT("room6") && M->Web && M->Player)
	{
		const FS47Pose A = M->Web->Pose(TEXT("world.room6.anchors.arrive"));
		if (A.bValid) M->Player->Place(A.X, A.Z, A.Yaw);
	}
	if (bEveningTimeline && M->Evening) M->Evening->Begin(EveningSaved,!bOpening);
	if (bFreeform) { if(M->Office)M->Office->Begin(S47J::Obj(O.State,TEXT("office")),false); if(M->SkyVisitors)M->SkyVisitors->Begin(nullptr,false); }
	if (!bFreeform && M->Office) M->Office->Begin(S47J::Obj(O.State, TEXT("office")), !O.State.IsValid() && O.Jump.IsEmpty());
 if (M->RoomLights) M->RoomLights->Begin(S47J::Obj(O.State,TEXT("roomLights")));
 if (M->EastWing) M->EastWing->Begin(S47J::Obj(O.State,TEXT("eastWingDoors")));
	if (!bFreeform && M->SkyVisitors) M->SkyVisitors->Begin(S47J::Obj(O.State, TEXT("skyVisitors")), !O.State.IsValid() && O.Jump.IsEmpty());
	if(M->FieldRadio) M->FieldRadio->Begin(S47J::Obj(O.State,TEXT("fieldRadio")));
	if (M->Life)
	{
		// Restore playback only after genuine story state; geography is seeded on the first live frame.
		if (O.State.IsValid()) M->Life->PassageLoad(O.State->TryGetField(TEXT("meteorPassage")));
		else M->Life->PassageReset(false);
	}
	if (!bFreeform && M->Substation) M->Substation->Begin(S47J::Obj(O.State, TEXT("substation")));
	if (Checkpoint == TEXT("routine") || Checkpoint == TEXT("nightService")) M->Story->RestoreRoutine(S47J::Obj(O.State,TEXT("routine")));
 // STORY-OUT-20261123 (slice 5): a Story game's only. A Freeform game stopped the evening host above (Stop) and never begins it, so
 // it returned at once there (not on). (STORY-OUT 29: ValidateServiceRestore went with the T01 service route.)
 if (!bFreeform && M->Evening) M->Evening->ValidateInvestigationRestore();
	if (bFreeform && M->Freeform)
 {
  // Legacy Story recovery maps a generic road save back to SARO. Freeform
  // restores the explicitly saved parked service vehicle independently.
  if(M->World)
  {
   FString At=S47J::Str(O.State,TEXT("truck"),TEXT("saro"));if(At!=TEXT("saro")&&At!=TEXT("motel")&&At!=TEXT("station01")&&At!=TEXT("diner"))At=TEXT("saro");
   M->World->PlaceTruck(At,S47J::Obj(O.State,TEXT("truckPose")));
  }
  M->Freeform->Begin(S47J::Obj(O.State,TEXT("freeform")),O.bLethal);
  // STORY-OUT-20261123: the SARO room's radio and jacket, from the routine where the Story host kept them (AS47Story::BeginFreeform
  // no longer turns its own radio on in Freeform)
  if(M->Freeform->SaroRoom)M->Freeform->SaroRoom->Begin(S47J::Obj(O.State,TEXT("routine")));
  if (M->Night && M->Night->Flashlight) M->Night->Flashlight->bHave=true;
  // A new operator arrives on foot at the visitor entrance, the station shut and the Jeep in its garage.
  // Tom 5 Nov. Saves and tests written for the old start keep theirs. JOURNEY-MAILBOX-20261117: the normal journey (-S47NormalJourney)
  // now takes the real player's start (mailbox, station locked and dark, Jeep shut in its garage); its stage 5 checks exactly that.
  if(!O.State.IsValid()&&(!bDevRun||FParse::Param(FCommandLine::Get(),TEXT("S47GarageStartTest"))||FParse::Param(FCommandLine::Get(),TEXT("S47FirstStartTest"))||FParse::Param(FCommandLine::Get(),TEXT("S47RescueJourneyTest"))))
  {
   auto Pose=S47J::New();S47J::Set(Pose,TEXT("at"),TEXT("saro"));S47J::Set(Pose,TEXT("x"),35.4);S47J::Set(Pose,TEXT("y"),0.);S47J::Set(Pose,TEXT("z"),-.4);S47J::Set(Pose,TEXT("h"),UE_DOUBLE_PI);
   if(M->World)M->World->PlaceTruck(TEXT("saro"),Pose);
   auto Shut=S47J::New();S47J::Set(Shut,TEXT("personnel"),false);S47J::Set(Shut,TEXT("service"),false);S47J::Set(Shut,TEXT("garage"),0.);S47J::Set(Shut,TEXT("garageUp"),false);
   if(M->EastWing)M->EastWing->Begin(Shut);
   if(M->Web)for(const auto& Door:M->Web->DoorStates())M->Web->SetDoorById(Door.Key,false,true);
   // SPAWN-MAILBOX-20261109 (Tom): a new operator's first sight is the box at the road with Dr. Ward's letter in it, SARO behind it.
   // On the highway's shoulder, a step south-west of the box: its side with SARO / BOX 19 and its door in view, the station on the
   // same line beyond it. The letter is in the box from the first second (as FS47Predecessor posts it at the shift's start), and the
   // HUD's card asks for it before the first shift's OPS (FS47FreeformSession::Objective). Tests written for the visitor ramp
   // (-S47GarageStartTest, -S47RescueJourneyTest and other developer runs) keep that start; -S47MailboxStart asks for this one.
   const bool bAtBox=!bDevRun||FParse::Param(FCommandLine::Get(),TEXT("S47MailboxStart"))||FParse::Param(FCommandLine::Get(),TEXT("S47FirstStartTest"));
   const double BoxX=FS47MailBoxModel::PostX,BoxZ=FS47MailBoxModel::PostZ,StandX=BoxX-.95,StandZ=BoxZ+1.35;
   if(M->Player&&bAtBox&&(M->Player->Walkable(StandX,StandZ)||!M->Player->Walkable(-9.5,5.7)))
   {
    // Facing the box's middle (1.17 m up), the eyes a little down to it and the station on the horizon past it.
    M->Player->Place(StandX,StandZ,FMath::Atan2(-(BoxX-StandX),-(BoxZ-StandZ)));M->Player->Pitch=-.12;
    if (S47CountyMap::IsCountyE(GameWorld()))
    {
     // County E raised the shoulder to the operator's grade. Face the centre of
     // the box, which extends 15 cm toward the road, instead of grazing its lid.
     const double DX=BoxX-.15-StandX, DZ=BoxZ-StandZ;
     M->Player->Yaw=FMath::Atan2(-DX,-DZ);
     M->Player->Pitch=FMath::Atan2(1.18-M->Player->Eye,FVector2D(DX,DZ).Size());
    }
    M->Freeform->bMailboxStart=true;
    if(FParse::Param(FCommandLine::Get(),TEXT("S47FirstStartTest"))){M->Freeform->TestLiveRules();if(M->Freeform->Mail)M->Freeform->Mail->TestOn();} // the real game's rules in a developer run
    if(M->Freeform->Mail&&M->Freeform->Mail->Live()&&!M->Freeform->Mail->Ever(TEXT("ward:letter")))M->Freeform->Mail->PostWard(TEXT("letter"),true);
    // FIX-20261110 (Tom, points 4 and 8): the station is shut up and dark. The keys are in the envelope with the letter (the
    // doors stay locked until it is out of the box, FS47FreeformSession::RefuseLocked), and every room's light is off at its
    // switch for the operator to put on. -S47StationOpen keeps a developer's mailbox start unlocked and lit.
    if(!FParse::Param(FCommandLine::Get(),TEXT("S47StationOpen")))
    {
     M->Freeform->LockStation();
     if(M->RoomLights)
     {
      auto Dark=S47J::New();S47J::Set(Dark,TEXT("v"),1);
      for(const TCHAR* Room:{TEXT("control"),TEXT("corridor"),TEXT("records"),TEXT("office")})S47J::Set(Dark,Room,false);
      M->RoomLights->Begin(Dark);
     }
    }
    UE_LOG(LogS47Flow,Display,TEXT("S47: new Freeform operator at the mailbox (%.2f %.2f), letter %s, station %s"),StandX,StandZ,M->Freeform->Mail&&M->Freeform->Mail->Holds(TEXT("ward:letter"))?TEXT("in the box"):TEXT("not posted"),M->Freeform->bStationLocked?TEXT("locked and dark"):TEXT("open"));
   }
   else if(M->Player)M->Player->Place(-9.5,5.7,-UE_DOUBLE_PI/2);
  }
 }
 // New Freeform operators collect the camera physically. Every legacy Freeform
 // save had the automatic grant, so absence of this new field preserves that right.
 if (bFreeform && M->FieldCamera)
 {
  M->FieldCamera->Raise(false);
  M->FieldCamera->bHave=O.State.IsValid()?S47J::Bool(O.State,TEXT("freeformCameraOwned"),true):false;
 }
 if (M->PhotoLab) M->PhotoLab->Restore(); // the camera on its bench (Story: chapter one's early camera)

 if (!S47CountyMap::IsCountyE(GameWorld())) S47FarmWorld::Reconcile(M);
	// put the player back where they stood, if the restored world lets them stand there
	const S47J::FObj Pose = S47J::Obj(O.State, TEXT("pose"));
	bool bPlaced = false;
	if (Pose.IsValid() && Checkpoint != TEXT("residual") && M->Player)
	{
		FVector RestoredPose(S47J::Num(Pose, TEXT("x")), 0, S47J::Num(Pose, TEXT("z")));
		// Migrate changed native interior bounds before rejecting an old valid room pose.
		if (!bCountyRestore && M->Office) M->Office->MigrateRestoredPose(RestoredPose, M->Player->Radius);
		// (the saved floor first, so Place picks the storey the feet were on; older saves have none and keep the old way)
		if (Pose->HasField(TEXT("y"))) M->Player->FloorY = S47J::Num(Pose, TEXT("y"));
		if (!bCountyRestore && M->IsFreeform()) RecoverMesaDoorway(M->Web.Get(), M->Player.Get(), RestoredPose);
		const double X = RestoredPose.X, Z = RestoredPose.Z;
		// Old saves can have a closed door disabling the threshold under their pose.
		// Recover that one doorway before applying the normal saved-pose walkability gate.
		if (!M->Player->Walkable(X, Z) && M->Web) M->Web->RestoreDoorwayAt(FVector(X, 0, Z), M->Player->Radius);
		if (!M->Player->Walkable(X, Z) && M->Office) M->Office->RestoreDoorwayAt(FVector(X, 0, Z), M->Player->Radius);
		if (M->Player->Walkable(X, Z))
		{
			M->Player->Place(X, Z, S47J::Num(Pose, TEXT("yaw")));
			M->Player->Pitch = S47J::Num(Pose, TEXT("pitch"));
			bPlaced = true;
		}
	}
	if (bCountyRestore)
	{
		const FVector Feet(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z);
		const auto Truck = S47J::Obj(M->World->TruckSave(), TEXT("pose"));
		if (!bPlaced || !Feet.Equals(Expected.Feet, .03) || !Truck ||
			!FVector(S47J::Num(Truck,TEXT("x")), S47J::Num(Truck,TEXT("y")), S47J::Num(Truck,TEXT("z"))).Equals(Expected.Truck, .03)
			|| FMath::Abs(FMath::FindDeltaAngleRadians(S47J::Num(Truck,TEXT("h")), Expected.Heading)) > .001)
		{
			UE_LOG(LogS47Flow, Warning, TEXT("S47 County: rejected changed placement, expected %s, actual %s"), *Expected.Feet.ToString(), *Feet.ToString());
			bStarting = false;
			ClearPendingAutosave();
			ToTitle();
			M->UI->Toast(TEXT("A saved position is blocked or no longer on the ground. The save is unchanged."), 6);
			return;
		}
		if (CaseId) Saves.SetActive(CaseId);
		UE_LOG(LogS47Flow, Display, TEXT("S47 County: restored operator %s and Jeep %s"), *Feet.ToString(), *Expected.Truck.ToString());
	}
	bStarting = false;
	// A chosen departure survives a save before the roof-step wrapper/transition finishes.
	// seenSync(); seenQuiet = false: the night's log listens again
	if (M->Night) M->Night->Restored();
	if (M->HighwayUfo) M->HighwayUfo->Begin(S47J::Obj(O.State,TEXT("highwayUfo")));
	if (!bFreeform && !bEveningTimeline && O.State.IsValid()) M->Story->Note(TEXT("Legacy case timeline retained: original 02:13 references and photographs are unchanged. Any unstored printout acquisition time is marked unavailable."));
	// WARMUP-20261123 (Tom 23 Nov: "a lot of lag" after Continue; S47Warmup.h): the black stays while the tape tracks and the new world's
	// first frames render unseen behind it, the game held; then PLAY and the fade lifts. s47.startup.Warmup 0: it lifts 0.25 s after the build.
	TWeakObjectPtr<US47Flow> WarmSelf = this;
	if (!S47Warmup::Begin(M, [WarmSelf] { if (WarmSelf.IsValid() && WarmSelf->M && WarmSelf->M->UI) WarmSelf->M->UI->Fade(false); })) FadeInSoon(0.25f);
	UE_LOG(LogS47Flow, Display, TEXT("S47: night started, case %d, %s"), CaseId, Checkpoint.IsEmpty() ? TEXT("new") : *Checkpoint);
}

void US47Flow::StartStory(const FString& Checkpoint)
{
	// Prologue.start(checkpoint): back to the start of the night, the player at the spawn, then the
	// checkpoint's beat, or the night from 23:41
	if (!M->Story) return;
	if (Checkpoint.IsEmpty() || Checkpoint == TEXT("routine") || Checkpoint == TEXT("nightService")) { M->Story->Start(); return; }
	if (M->Web && M->Player) { const FVector Sp = M->Web->SpawnThree(); M->Player->Place(Sp.X, Sp.Z, Sp.Y); }
	M->Story->Jump(Checkpoint);
}

void US47Flow::FadeInSoon(float Secs)
{
	TWeakObjectPtr<US47Flow> Self = this;
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self](float)
	{
		if (Self.IsValid() && Self->M && Self->M->UI) Self->M->UI->Fade(false);
		return false;
	}), Secs);
}

// Stop the night that is running, without the title screen (before opening another save).
void US47Flow::LeavePlay()
{
	StopMidnight();
	if (M->HighwayUfo) M->HighwayUfo->Stop();
	if (M->Freeform) M->Freeform->Stop();
	S47PassCurve::Release(M); // PASS-CURVE-20261203: the lamps and the crickets given back
	S47FeltEvents::Release(M); // FELT-EVENTS-20261204
 if (M->RoomLights) M->RoomLights->Stop();
	M->UI->Fade(true, FString());
	// (fcam.raise(false): the field camera is chapter one's)
	M->UI->Viewfinder(false);
	M->UI->Close(true);
	StopMusic(0.5f);
	if (M->Score) M->Score->Stop();
	if (M->Radio) M->Radio->Reset(M->Story ? M->Story->Clock() : 0);
	if (M->Audio) { M->Audio->StopMotors(); M->Audio->SetCarrier(0, 0, 0); M->Audio->SignalOff(); M->Audio->StopPhoneCalls(); }
	// saroDark.halt, follow, arrayBack, recWalk, reelTape (S47SaroNight)
	if (M->SaroNight) M->SaroNight->Leave();
	// nightEvents, the seen log (quiet) and the curve (S47Night)
	if (M->Night) M->Night->Leave();
	// archive.halt, arrayTip.reset, roofSteps.reset, officePhone.reset (S47Phones)
	if (M->Phones) M->Phones->Leave(false);
	// abduction.halt, truckB.reset, truckTaken.reset, reelTape.stop, the odometer (S47Away)
	if (M->Away) M->Away->Leave(false);
	// motelTv, roadside, townEvents (S47TownLayer)
	if (M->TownLayer) M->TownLayer->Leave(false);
	if (M->DevEvents) M->DevEvents->Stop();
	if (M->FieldRadio) M->FieldRadio->Stop();
	if (M->Evening) M->Evening->Stop();
	if (M->Story) M->Story->Reset();
	if (M->World) M->World->Enter(TEXT("saro")); else if (M->Web) M->Web->Enter(TEXT("saro"));
	ClearPendingAutosave();
}

void US47Flow::ToTitle()
{
	StopMidnight();
 FS47DevWaves::PlayNow(false); // D76-MENU: a WAVES (DEV) wish not yet met ends with the night
	if (M->HighwayUfo) M->HighwayUfo->Stop();
	if (M->Freeform) M->Freeform->Stop();
 if (M->RoomLights) M->RoomLights->Stop();
	S47PassCurve::Release(M); // PASS-CURVE-20261203: the lamps and the crickets given back
	S47FeltEvents::Release(M); // FELT-EVENTS-20261204
	Opening->Dismiss();
	if (M->Audio) M->Audio->Silence(false);
	M->Mode = EMode::Title;
	M->UI->Viewfinder(false);
	M->UI->Close(true);
	StopMusic(1.5f);
	if (M->Score) M->Score->Stop();
	if (M->Radio) M->Radio->Reset(M->Story ? M->Story->Clock() : 0);
	if (M->Audio) { M->Audio->StopMotors(); M->Audio->SetCarrier(0, 0, 0); M->Audio->SignalOff(); M->Audio->StopPhoneCalls(); }
	// saroDark.halt, follow, arrayBack, recWalk (S47SaroNight)
	if (M->SaroNight) M->SaroNight->Leave(true);
	// the curve (S47Night)
	if (M->Night) M->Night->Leave(true);
	// archive.halt, arrayTip.reset (S47Phones)
	if (M->Phones) M->Phones->Leave(true);
	// abduction.halt, truckTaken.reset (S47Away)
	if (M->Away) M->Away->Leave(true);
	// motelTv, roadside (S47TownLayer)
	if (M->TownLayer) M->TownLayer->Leave(true);
	if (M->DevEvents) M->DevEvents->Stop();
	if (M->FieldRadio) M->FieldRadio->Stop();
	if (M->Evening) M->Evening->Stop();
	if (M->Story) M->Story->Reset();
	if (M->World) M->World->Enter(TEXT("saro")); else if (M->Web) M->Web->Enter(TEXT("saro"));
	ClearPendingAutosave();
	M->UI->Fade(false);
	ShowTitle();
}

// ---------- pause and the settings ----------

void US47Flow::StopNarration(const void* Except)
{
	// main.ts stopNarration: for (const player of [narrator, earlDialogue, npcDialogue]) if (player !== except) player.stop()
	US47UI* UI = M->UI;
	if (UI->Narrator.IsValid() && UI->Narrator.Get() != Except) UI->Narrator->Stop();
	if (UI->EarlDialogue.IsValid() && static_cast<const void*>(UI->EarlDialogue.Get()) != Except) UI->EarlDialogue->Stop();
	if (UI->NpcDialogue.IsValid() && static_cast<const void*>(UI->NpcDialogue.Get()) != Except) UI->NpcDialogue->Stop();
}

void US47Flow::OpenPause()
{
	if (M->bPausedByMenu) return;
	// AUTOSAVE-GAP-20261124: what waits out s47.save.MinGap is written as the game stops (the old rule never left one waiting)
	if (AutosaveMinGap() > 0) FlushPendingAutosave(TEXT("pause"));
	// readAloud, earlDialogue, narrator and npcDialogue stop
	M->UI->StopSpeech();
	M->bPausedByMenu = true;
	if (M->Audio) M->Audio->Suspend(true);
	if (M->Score) M->Score->Pause(true);
	// audio.suspend(true), and the frame does nothing: the world stops, and its sounds with it
	UGameplayStatics::SetGamePaused(M->Hud, true);
	TWeakObjectPtr<US47Flow> Self = this;
	const double PausedAt = FPlatformTime::Seconds();
	auto Resume = [Self, PausedAt]
	{
		if (!Self.IsValid()) return;
		// PLAYLOG-20261124 (s47.pause.ResumeProbe): a 2 s stall on the first frames after a 4-minute pause; each step timed, then the frames
		S47PlaylogFix::ResumeBegin(FPlatformTime::Seconds() - PausedAt);
		double At = FPlatformTime::Seconds();
		auto Lap = [&At](const TCHAR* What) { const double Now = FPlatformTime::Seconds(); S47PlaylogFix::ResumeStep(What, (Now - At) * 1000.); At = Now; };
		Self->M->bPausedByMenu = false;
		if (Self->M->Audio) Self->M->Audio->Suspend(false);
		Lap(TEXT("audio"));
		if (Self->M->Score) Self->M->Score->Pause(false);
		Lap(TEXT("score"));
		UGameplayStatics::SetGamePaused(Self->M->Hud, false);
		Lap(TEXT("unpause"));
	};
	if (M->Midnight)
	{
		FS47PauseOpts O = Settings();
		O.Title = TEXT("Caliche Night Shift");
		O.Chapter = TEXT("BONUS SHIFT");
		O.Clock = M->Story ? M->Story->Clock() : -1;
		O.Place = PlaceName();
		O.Objective = M->Midnight->SharedHuntRunning() ? TEXT("Your colleague and the tracker are still in the station. The hunt continues while this menu is open.") : TEXT("Restart or leave to discard the current shift. Completed nights are kept on the station roster.");
		O.OnResume = Resume;
		O.OnTitle = [this, Resume] { Resume(); ToTitle(); };
		if(!M->Midnight->IsCountyFloor()) O.OnRestartShift = [this, Resume] { Resume(); StartMidnight(); };
		M->UI->Pause(O);
		return;
	}
	FS47PauseOpts O = PauseStatus(Settings());
	UE_LOG(LogS47Flow, Display, TEXT("S47: tonight's note: %s"), *S47TonightNote::Plain(O.Note).Replace(TEXT("\n"), TEXT(" | ")));
	O.OnResume = Resume;
	O.OnTitle = [this, Resume] { RequestTitle(Resume); };
	// the case menus sit on top of the pause menu and go back to it
	O.OnSave = [this]
	{
		FS47SaveMenuOpts S;
		S.Mode = TEXT("save"); S.Metas = Saves.List(); S.ActiveCase = CaseId; S.Block = ManualSaveBlock(); S.bFallback = Saves.bFallback;
		// SAVE-SARO-20261108: in Freeform the log is filed at the station; elsewhere the menu says so and offers no save
		S.bFreeform = M->IsFreeform();
		if (S.bFreeform) S.Note = FString::Printf(TEXT("Case %d. The log is filed here at the station, and an autosave is made each time you leave SARO. Manual saves stay until you overwrite them."), CaseId ? CaseId : 1);
		S.OnSave = [this](int32 Slot, FString& Err) { return WriteSave(TEXT("manual"), Slot, Err); };
		S.OnBack = [this] { M->bPausedByMenu = false; OpenPause(); };
		S47SaveMenu::Open(M->UI, S);
	};
	O.OnLoad = [this, Resume]
	{
		FS47SaveMenuOpts S;
		const bool bHideStory = CVarPauseListsStory.GetValueOnGameThread() == 0;
		S.Mode = TEXT("load"); S.Metas = Saves.List(); S.ActiveCase = CaseId; S.bFallback = Saves.bFallback;
		if (bHideStory) S.Metas.RemoveAll([this](const FS47SaveMeta& Mt) { return Saves.IsStorySave(Mt.Id); });
		S.bConfirmLoad = true; // PT159-INPUT-20261121: a night is being played; the load asks first
		AddArchive(S, bHideStory);
		S.OnLoad = [this, Resume](const FS47SaveMeta& Mt) { Resume(); OpenSave(Mt); };
		S.OnDelete = [this](const FS47SaveMeta& Mt, FString& Err) { return Saves.Remove(Mt.Id, Err); };
		S.OnBack = [this] { M->bPausedByMenu = false; OpenPause(); };
		S47SaveMenu::Open(M->UI, S);
	};
	M->UI->Pause(O);
	UE_LOG(LogS47Flow, Display, TEXT("S47: pause opened"));
}

void US47Flow::RequestTitle(TFunction<void()> Resume)
{
	FString Reason;
	// M7-E: away from SARO nothing is filed on quitting either; the warning says Continue goes back to the log filed on leaving
	const bool bAway = AwayFromSaro(M, CaseId, bDevRun);
	if (bAway) Reason = S47SaroSave::StationOnly();
	else if (AutosaveNow(&Reason)) { if (Resume) Resume(); ToTitle(); return; }
	// Unreal: leaving an unsafe story state or a failed disk write requires an informed choice.
	const TOptional<FS47SaveMeta> Last = CaseId ? Saves.Latest(CaseId) : TOptional<FS47SaveMeta>();
	FString ReturnTo = Last
		? (bAway ? S47SaroSave::QuitAwayText(Last->Chapter, Last->Place, Last->Clock)
			: FString::Printf(TEXT("Continue returns to %s, %s (%s). Progress since that save must be repeated."), *Last->Chapter, *Last->Place, *Last->Clock))
		: FString(TEXT("This night has no saved checkpoint. Leaving now loses this night's progress."));
	UE_LOG(LogS47Flow, Display, TEXT("S47: quit warning: %s / %s"), *Reason, *ReturnTo);
	TWeakObjectPtr<US47Flow> Self = this;
	const TSharedRef<bool> Leaving = MakeShared<bool>(false);
	M->UI->Open(SNew(SS47LeaveWarning).UI(M->UI).Reason(Reason).ReturnTo(ReturnTo)
		.OnCancel([Self] { if (Self.IsValid()) Self->M->UI->Close(); })
		.OnLeave([Self, Leaving, Resume]
		{
			if (!Self.IsValid()) return;
			*Leaving = true;
			if (Resume) Resume();
			Self->ToTitle();
		}), [Self, Leaving]
	{
		if (!Self.IsValid() || *Leaving) return;
		Self->M->bPausedByMenu = false;
		Self->OpenPause();
	});
}

namespace S47FlowNotebook
{
	// PT-NOTEBOOK-20261109: the night's plan as the pause menu's note and the notebook's NOW both read it (S47TonightNote::Gather): the
	// task list, the HUD's objective card and the case windows; in Freeform with what is remembered done tonight.
	S47TonightNote::FIn TonightIn(US47Main* M, const TArray<FS47Task>& Tasks, const FString& Objective, double Clock)
	{
		S47TonightNote::FIn In;
		for (const FS47Task& T : Tasks) In.Tasks.Add({ T.Text, T.bDone });
		In.Next = Objective;
		In.Clock = Clock;
		if (M->IsFreeform() && M->Freeform)
		{
			const FS47FreeformSession& F = *M->Freeform;
			In.bFreeform = true;
			In.Clock = F.Clock();
			In.Next = F.HudObjective();
			In.NextRow = F.ObjectiveRow(); // TASKS-TEN-20261113 (change 2): the row the ladder chose is the note's Next
			if (F.WeekCase && F.WeekCase->DayPreparationOpen())
				// MANUS-20261129 (s47.text.Manus1): once tried, when to come back (after a load, or with nobody to say it)
				In.StoryLead = { F.WeekCase->DayPrepared() && S47Manus1On() ? TEXT("ALDERETE SHED / Padlock tried. Back tomorrow night, after 02:00.") : TEXT("ALDERETE SHED / Try the padlock by 18:00."), F.WeekCase->DayPrepared() };
			else if (F.WeekCase && F.WeekCase->NightArrivalOpen())
				In.StoryLead = { S47Manus1(TEXT("ALDERETE SHED / The shed with the chain, after 02:00. By 03:00."), TEXT("ALDERETE SHED / Look around after 02:00.")), false }; // MANUS-20261129: which building, and ArriveBy
			else if (S47Tension::NightSpineOn() && F.RulesLive() && !F.InTutorial() && F.Happenings)
			{
				const int32 Night = FS47FreeformSession::NightOf(In.Clock);
				const double Hour = FS47Happenings::NightHour(In.Clock);
				if ((Night == 6 || Night == 7) && Hour < FS47Happenings::SpineLeadUntil(Night) && !F.Happenings->SpineLeadStarted(Night))
				{
					// MANUS-20261129 (s47.text.Manus1): night 7's glimpse and its prints are on the highway, as the notes and the map say
					const TCHAR* Row = Night == 6 ? TEXT("SARO YARD / Watch the field from 23:00.") : S47Manus1(TEXT("HIGHWAY / After 00:15, drive it slowly, headlights on."), TEXT("COUNTY ROAD / After 00:15, drive slowly with your headlights on."));
					In.StoryLead = { Row, false };
				}
				else
				{
					// TOM-1127-22: the spine's own rows (night 2's windmill with the big night on 3, night 8's cow, night 22's room 6)
					const FString SpineRow = F.Happenings->SpineRowText(In.Clock);
					if (!SpineRow.IsEmpty()) In.StoryLead = { SpineRow, false };
				}
			}
			// TOM-1127-22 (s47.spine.Weeks24): night 16, be at the station from 23:30 (the sabotage waits for the player there)
			// (review: beside another story row it stands as a task line, as the aftermath's row does)
			if (F.Attention && F.RulesLive() && !F.InTutorial())
			{
				const FString SabRow = F.Attention->SpineRow(In.Clock);
				if (!SabRow.IsEmpty())
				{
					if (In.StoryLead.Text.IsEmpty()) In.StoryLead = { SabRow, false };
					else In.Tasks.Add({ SabRow, false });
				}
			}
			// TOM-1127-22 (s47.spine.Week1b): night 4's desk at 02:10 and its 02:14 line, when the shed's day row is done
			const FString LogRow = F.WeekCase ? F.WeekCase->ArrayLogRow() : FString();
			if (In.StoryLead.Text.IsEmpty() && !LogRow.IsEmpty()) In.StoryLead = { LogRow, false };
			// TOM-1127-22: the night after the big night, its marks; under the shed's row when that night is the shed's day (big night on 3).
			// INTEG-FIX-20261201: beside the 02:14 desk row as a task line too (its miss slip comes at dawn, so it is never hidden)
			if (F.Happenings)
			{
				const FString AfterRow = F.Happenings->AftermathRow(In.Clock);
				switch (S47SpineWeek1::RowSlot(In.StoryLead.Text, AfterRow))
				{
				case S47SpineWeek1::ERowSlot::Lead: In.StoryLead = { AfterRow, false }; break;
				case S47SpineWeek1::ERowSlot::Task: In.Tasks.Add({ AfterRow, false }); break;
				default: break;
				}
				// TOM-1127-22 (s47.spine.Weeks24b): a beat of tonight's chain (night 10's dishes at dusk, 19's yard after 00:30, 21's flat-top
				// rock from town, 25's desk in the afternoon), the lead when none stands, else a task line beside it
				const FString BeatRow = F.Happenings->SpineBeatRow(In.Clock);
				switch (S47SpineWeek1::RowSlot(In.StoryLead.Text, BeatRow))
				{
				case S47SpineWeek1::ERowSlot::Lead: In.StoryLead = { BeatRow, false }; break;
				case S47SpineWeek1::ERowSlot::Task: In.Tasks.Add({ BeatRow, false }); break;
				default: break;
				}
			}
			// what there is to do besides the objective's step: the film waiting in the lab (AvailableActivities says it only when
			// nothing comes before it), and with a case's field test in focus the day's work as the HUD would have it unfocused (not
			// "follow the plan": the plan's own step is on the note with its window)
			if (M->Night && M->Night->Album && M->Night->Album->PendingLabPhoto() && !In.Next.Contains(TEXT("WET BENCH"))
				&& !Tasks.ContainsByPredicate([](const FS47Task& T) { return T.Text.Contains(TEXT("WET BENCH")); }))
				In.Tasks.Insert({ TEXT("PHOTO LAB: DEVELOP, FIX AND COLLECT YOUR EXPOSED PHOTOGRAPH AT THE WET BENCH."), false }, 0);
			// PT159-N2 (playtest d159: no text said where to sleep): from the night log's "before you sleep" to the morning, REST and the
			// cot's room with the way there from the control room
			if (F.Cot) { const FString Rest = F.Cot->RestTask(F.Clock()); if (!Rest.IsEmpty()) In.Tasks.Add({ Rest, false }); }
			// TASKS-TEN-20261113 (change 3): the town's word of the Breather (N1110) is a rumour notice, not a task: it stays in the town's
			// talk and the field guide, off tonight's list
			FString Card;
			if (F.FocusedFieldCase() >= 0) F.AvailableActivities(&Card);
			if (!Card.IsEmpty() && Card != In.Next && !Card.Contains(TEXT("FOLLOW THE PLAN")) && !Card.Contains(TEXT("WET BENCH"))) In.Tasks.Insert({ Card, false }, 0);
			// CASES-OPS-20261109: the cases as FS47FreeformSession::CaseStep has them: waiting on evidence while a test is to be chosen; a
			// conclusion or a filing is a line of its own (from Tasks); a planned test brings its window
			for (int32 Line = 0; Line < FS47FreeformCases::CaseCount; ++Line)
			{
				using EStep = FS47FreeformSession::ECaseStep;
				const FS47FreeformSession::FCaseStep Step = F.CaseStep(Line);
				if (Step.Step == EStep::ChooseTest || Step.Step == EStep::Gather) { In.WaitingCases.Add(FS47FreeformCases::Def(Line).Title); continue; } // (CASES-WARD-20261124: GATHER waits on evidence too)
				if (Step.Step != EStep::RunPlan) continue;
				double Start = 0, End = 0;
				// (a field test not yet prepared has only a preview of its window: the step is to prepare it now)
				if (!F.CaseTestWindow(Line, Start, End) || F.CaseWindowText(Line).Contains(TEXT("PREVIEW ONLY"))) continue;
				// the step in the words FS47FreeformSession::Tasks gives it, so that the window lands on that line
				In.Windows.Add({ Step.Task, Start, End });
			}
			double Up = 0;
			if (const FS47FreeformSession::FJob* SoonCard = F.NextEveningCard(Up)) { In.EveningUp = Up; In.bNightWatch = FS47FreeformSession::NightWatch(*SoonCard); In.bSlip = F.SlipToFollow(); }
			// TASKS-TEN-20261113 (change 4): the cards, counted as FS47FreeformSession::CardsUp counts them; one not up yet only when it comes up
			// before 08:00, with its window on the world clock (as NextEveningCard reckons it)
			{
				const double Now = F.Clock(), Base = FMath::FloorToDouble((Now - 8 * 3600.) / 86400.) * 86400.;
				for (const FS47FreeformSession::FJob& J : F.Jobs())
				{
					if (J.Stage == FS47FreeformSession::EJobStage::Filed || J.bDuplicateRejected || J.CaseTest >= 0) continue;
					S47TonightNote::FIn::FCard C; C.Id = J.Id; C.Source = FS47Observing::Runs().IsValidIndex(J.Source) ? FString(FS47Observing::Runs()[J.Source].Source) : FString(); C.Pay = F.JobPay(J);
					C.bNightWatch = FS47FreeformSession::NightWatch(J);
					C.Choice = F.ThirdCardChoice(J); // PT160-LOOPS-20261121: the night card's choice on its row
					if (!F.EveningGated(J)) { C.bUp = true; C.Shut = J.Stage == FS47FreeformSession::EJobStage::New && J.Day >= 2 ? Base + F.ShutFor(J) : -1; In.Cards.Add(C); continue; } // FIELD-SOURCES-20261114 trinn 2: a held night watch shuts later
					double At = Base + FS47FreeformSession::EveningUp(J);
					if (At <= Now) At += 86400.;
					if (At >= Base + 32 * 3600.) continue; // not before 08:00: not tonight's
					C.Up = At; C.Shut = At - FS47FreeformSession::EveningUp(J) + F.ShutFor(J);
					In.Cards.Add(C);
				}
			}
			// TASKS-TEN-20261113 (change 9): the open matters the list has no line of its own for. The station: ONE row for the array chain
			// with the work order's next step inside (the goal's and the work order's lines fold into it). Ward: the weekly report (until
			// now only on OPS) and the assessment.
			{
				const FString Goal = F.StationGoalLine(), Order = F.ActiveServiceGuide() == 1 ? F.ServiceObjective() : FString();
				if (!Goal.IsEmpty()) In.StationRows.Add(Goal);
				if (!Order.IsEmpty()) In.StationRows.Add(Order);
				if (!Goal.IsEmpty() || !Order.IsEmpty())
				{
					S47TonightNote::FLine L; L.Matter = TEXT("Station"); L.Key = TEXT("matter:station"); L.Source = Goal.IsEmpty() ? Order : Goal; L.Giver = TEXT("STATION");
					FString Body = Goal; Body.RemoveFromStart(TEXT("STATION GOAL / "));
					L.Where = TEXT("ARRAY STATUS");
					L.What = Goal.IsEmpty() ? FString() : S47HudGauges::Handwritten(S47GoalLine::FirstSentence(Body, 110), false);
					if (!Order.IsEmpty()) L.What += (L.What.IsEmpty() ? FString() : FString(TEXT(" "))) + TEXT("Work order: ") + S47HudGauges::Handwritten(S47GoalLine::FirstSentence(Order, 90), false);
					const int32 Plus = Goal.Find(TEXT("(+"));
					L.Worth = Plus != INDEX_NONE ? Goal.Mid(Plus + 1, Goal.Find(TEXT(")"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Plus) - Plus - 1).ToLower() : FString(TEXT("the array"));
					L.Span = FS47FreeformSession::GoalWaits(F.Clock()) ? TEXT("by daylight") : TEXT("open");
					// LOOP-R4A-20261117: what the repair gives, beside the antennas (FS47ArrayWear::FBranch::Gives)
					if (const FS47ArrayWear::FBranch* Next = F.Field && F.Field->ArrayWear().bActive ? F.Field->ArrayWear().NextBranch() : nullptr; Next && !Goal.IsEmpty() && Next->Gives && *Next->Gives)
						L.Worth += FString(TEXT(", ")) + Next->Gives;
					In.Matters.Add(L);
				}
				// LOOP-R4A-20261117: the array whole, the station's next gear; and the catalog's next big step with its progress
				else if (const FString Kit = F.StationKitLine(); !Kit.IsEmpty())
				{
					FString Body = Kit; Body.RemoveFromStart(TEXT("STATION GOAL / "));
					S47TonightNote::FLine L; L.Matter = TEXT("Station"); L.Key = TEXT("matter:station-kit"); L.Source = Kit; L.Giver = TEXT("STATION"); L.Where = TEXT("OPS SUPPLIES");
					L.What = S47HudGauges::Handwritten(Body, false); L.Span = TEXT("open"); L.Worth = TEXT("the station");
					In.Matters.Add(L);
				}
				if (const FString Next = F.CatalogNextLine(); !Next.IsEmpty())
				{
					FString Body = Next; Body.RemoveFromStart(TEXT("NEXT / "));
					S47TonightNote::FLine L; L.Matter = TEXT("Next"); L.Key = TEXT("matter:catalog"); L.Source = Next; L.Giver = TEXT("CATALOG"); L.Where = TEXT("OPS SUPPLIES");
					L.What = S47HudGauges::Handwritten(Body, false); L.Span = TEXT("open"); L.Worth = TEXT("the next gear");
					In.Matters.Add(L);
				}
				if (F.WardReport)
					for (const FS47WardReport::FReport& R : F.WardReport->Reports())
					{
						if (R.Sent >= 0) continue;
						S47TonightNote::FLine L; L.Matter = TEXT("Ward"); L.Key = FString::Printf(TEXT("matter:report-%d"), R.Week); L.Where = TEXT("OPS");
						L.What = TEXT("The weekly report to Dr. Ward waits to be sent."); L.Source = L.What; L.Giver = TEXT("WARD");
						L.Span = FString::Printf(TEXT("by day %d"), FS47FreeformSession::NightOf(R.Due)); L.Worth = TEXT("counts for the review");
						In.Matters.Add(L);
					}
				if (F.Predecessor)
				{
					const FString Standing = F.Predecessor->TaskLine();
					FString Rest;
					// LOOP-R4A-20261117: her standing every day, also while a paper of hers waits in the tray or the box
					const FString Points = F.Predecessor->StandingLine();
					if ((Standing.StartsWith(TEXT("SARO under review / ")) && Standing.Split(TEXT(" / "), nullptr, &Rest)) || !Points.IsEmpty())
					{
						S47TonightNote::FLine L; L.Matter = TEXT("Ward"); L.Key = TEXT("matter:assessment"); L.Where = TEXT("OPS"); L.What = Points.IsEmpty() ? Rest : S47HudGauges::Handwritten(Points, false);
						L.Source = Standing.StartsWith(TEXT("SARO under review / ")) ? Standing : Points; L.Giver = TEXT("WARD");
						L.Span = FString::Printf(TEXT("by day %d"), F.Predecessor->AssessmentDay()); L.Worth = TEXT("the review");
						In.Matters.Add(L);
					}
					// LOOP-R4A-20261117: the week's order, a WEEK row
					if (const FString WeekAsk = F.Predecessor->OrderLine(); !WeekAsk.IsEmpty())
					{
						FString Body = WeekAsk; Body.RemoveFromStart(TEXT("WEEK / "));
						S47TonightNote::FLine L; L.Matter = TEXT("Week"); L.Key = FString::Printf(TEXT("matter:order-%d"), F.Predecessor->WeekOrder().Week); L.Where = TEXT("OPS");
						L.What = S47HudGauges::Handwritten(Body, false); L.Source = WeekAsk; L.Giver = TEXT("WARD");
						L.Span = FString::Printf(TEXT("by day %d"), F.Predecessor->WeekOrder().Due); L.Worth = FString::Printf(TEXT("$%d outside the allowance"), FS47Predecessor::OrderPay);
						In.Matters.Add(L);
					}
				}
			}
			In.bAntennasWait = FS47FreeformSession::GoalWaits(F.Clock()) && !F.StationGoalLine().IsEmpty();
			In.Done = &S47TonightNote::Tonight();
			In.Pinned = F.PinnedKey(); // TASKS-TEN-20261113 (change 10)
			In.Game = (uint64(uint32(M->Flow ? M->Flow->CaseId : 0)) << 32) | uint32(F.Seed());
		}
		return In;
	}
}

FS47PauseOpts US47Flow::PauseStatus(FS47PauseOpts O) const
{
	// the strip's lines: the chapter, the clock and the place, the case and when it was last saved
	AS47Story* S = M->Story;
	O.Chapter = M->IsFreeform() && M->Freeform ? FString::Printf(TEXT("%s / DAY %d"), TEXT("FREEFORM"), M->Freeform->Day()) : S ? S->ChapterTitle() : FString();
	O.Clock = S ? FMath::Fmod(S->Clock()+86400.,86400.) : -1;
	if (M->Evening && M->Evening->Commute()) O.Clock=-1;
	O.Place = PlaceName();
	static const TSet<FString> SaroRooms = { TEXT("Control room"), TEXT("Records room"), TEXT("South corridor"), TEXT("Photo lab"), TEXT("Truck pad"), TEXT("Service yard"), TEXT("Service road") };
	if ((M->Web ? M->Web->Area() : FString(TEXT("saro"))) == TEXT("saro") && SaroRooms.Contains(O.Place)) O.Place += TEXT(", SARO");
	if (bDevRun || !CaseId) O.CaseLine = TEXT("DEVELOPER RUN \u00B7 NOTHING IS SAVED");
	else
	{
		const TOptional<FS47SaveMeta> Last = Saves.Latest(CaseId);
		O.CaseLine = FString::Printf(TEXT("CASE %d \u00B7 %s"), CaseId, Last ? *S47Theme::SavedAgo(Last->SavedAt) : TEXT("NOT SAVED YET"));
	}
	// tonight's card: the chapter's objective, the tasks not done, the latest note
	if (S)
	{
		if (M->IsFreeform() && M->Freeform) O.Objective=M->Freeform->Objective();
		const TArray<FS47Task> Tasks = S->Tasks();
		for (const FS47Task& T : Tasks) if (!T.bDone) O.OpenTasks.Add(T.Text);
		if (S->Notes().Num() && !M->IsFreeform()) O.LastNote = S->Notes().Last(); // Freeform: events (a camera collected) stay in the notebook, not as a standing line on the card
		// TONIGHT-NOTE-20261109: the card as the night's plan, from the same list, the HUD's objective card and the case windows;
		// PT-NOTEBOOK-20261109: built as the notebook's NOW builds it (S47FlowNotebook::TonightIn, S47TonightNote::Gather)
		const S47TonightNote::FIn In = S47FlowNotebook::TonightIn(M, Tasks, O.Objective, O.Clock);
		// the handwritten note keeps to Freeform's limits as the plan does
		if (In.bFreeform && !S47Script::LintText(O.LastNote).IsEmpty()) O.LastNote.Reset();
		O.Note = S47TonightNote::Gather(In);
	}
	return O;
}

void US47Flow::ApplySideband()
{
	if (!M || !M->Sideband) return;
	M->Sideband->Reacts = S47Sideband::ModeFrom(MusicReacts);
	M->Sideband->Stingers = S47Sideband::ModeFrom(Stingers);
}

FS47PauseOpts US47Flow::Settings()
{
	FS47PauseOpts O;
	O.bCharacters = bCharacters;
	O.OnCharacters = [this](bool V) { bCharacters = V; if (M->TownLayer && M->TownLayer->Caliche->NpcDialogue) M->TownLayer->Caliche->NpcDialogue->SetEnabled(V); if (M->Audio) { M->Audio->bCharacterVoices = V; if (!V) M->Audio->StopPhoneCalls(); } StoreSet(TEXT("characterVoices"), V); };
	O.bArtBell = bArtBell;
	O.OnArtBell = [this](bool V) { bArtBell = V; if (M->TownLayer && M->TownLayer->Caliche->EarlDialogue) M->TownLayer->Caliche->EarlDialogue->SetEnabled(V); if (M->Radio) M->Radio->SetHostVoice(V); StoreSet(TEXT("artBellRadioHost"), V); };
	O.bRadioCast = bRadioCast;
	O.OnRadioCast = [this](bool V) { bRadioCast = V; if (M->Radio) M->Radio->SetCallerVoice(V); StoreSet(TEXT("radioCallerVoices"), V); };
	O.Volume = Volume; O.Sens = Sens;
	O.OnVolume = [this](float V) { Volume = V; ApplyVolume(); StoreSet(TEXT("vol"), double(V)); };
	O.Music = MusicLevel;
	O.NowPlaying = M->Score ? M->Score->NowPlaying() : FString(); // MUSIC-20261113
	O.OnMusic = [this](float V) { MusicLevel = V; if (M->Audio) M->Audio->SetMusic(V); StoreSet(TEXT("music"), double(V)); };
	O.Radio = RadioLevel;
	O.OnRadio = [this](float V) { RadioLevel = V; if (M->Audio) M->Audio->SetRadio(V); StoreSet(TEXT("radioVol"), double(V)); };
	O.MusicReacts = MusicReacts;
	O.OnMusicReacts = [this](const FString& V) { MusicReacts = S47Sideband::ReactsId(S47Sideband::ModeFrom(V)); ApplySideband(); StoreSet(TEXT("musicReacts"), MusicReacts); };
	O.Stingers = Stingers;
	O.OnStingers = [this](const FString& V) { Stingers = S47Sideband::StingersId(S47Sideband::ModeFrom(V)); ApplySideband(); StoreSet(TEXT("stingers"), Stingers); };
	O.OnSens = [this](float V) { Sens = V; ApplyLook(); StoreSet(TEXT("sens"), double(V)); };
	O.Graphics = Graphics;
	O.OnGraphics = [this](const FS47GraphicsSettings& G) { ApplyGraphics(G); };
	O.OnReapplyGraphics = [this] { ApplyGraphics(Graphics, false); };
	O.Quality = Quality;
	O.OnQuality = [this](const FString& Q) { ApplyQuality(Q); };
	O.bUltraOk = true; // a computer
	O.Picture = Picture;
	O.OnPicture = [this](const FString& P) { ApplyPicture(P); };
	O.PictureStrength = PictureStrength;
	O.OnPictureStrength = [this](float V) { PictureStrength = S47Picture::Strength(V); ApplyPicture(Picture, false); StoreSet(TEXT("pictureStrength"), double(PictureStrength)); };
	O.PadLookSpeed = PadLookSpeed; O.bPadInvertY = bPadInvertY;
	O.OnPadLookSpeed = [this](float V) { PadLookSpeed = FMath::Clamp(V,.3f,2.5f); ApplyLook(); StoreSet(TEXT("padLookSpeed"), double(PadLookSpeed)); };
	O.OnPadInvertY = [this](bool V) { bPadInvertY = V; ApplyLook(); StoreSet(TEXT("padInvertY"), V); };
	O.bInvertY = bInvertY;
	O.OnInvertY = [this](bool V) { bInvertY = V; ApplyLook(); StoreSet(TEXT("invertY"), V); };
	O.Fov = BaseFov;
	O.OnFov = [this](float V) { BaseFov = V; StoreSet(TEXT("fov"), double(V)); ApplyLook(); };
	O.bLargeText = bLargeText;
	O.OnLargeText = [this](bool V) { bLargeText = V; M->UI->bLargeText = V; StoreSet(TEXT("largeText"), V); };
	// UI-TV-20261115: the text size (every screen font, S47Style::TextPx) and the HUD's screen edge, at once and kept
	O.UiScale = FMath::RoundToInt32(UiScale * 100.f);
	O.OnUiScale = [this](int32 Pct) { S47Style::SetUiScale(Pct / 100.f); UiScale = S47Style::UiScale(); StoreSet(TEXT("uiScale"), double(UiScale)); };
	O.ScreenEdge = ScreenEdge;
	O.OnScreenEdge = [this](float V) { S47Style::SetScreenEdge(V); ScreenEdge = S47Style::ScreenEdge(); StoreSet(TEXT("screenEdge"), double(ScreenEdge)); };
	O.bCalmFlash = bCalmFlash;
	O.OnCalmFlash = [this](bool V) { bCalmFlash = V; ApplyPicture(Picture, false); StoreSet(TEXT("calmFlash"), V); };
	O.bStillShots = bStillShots;
	O.OnStillShots = [this](bool V) { bStillShots = V; ApplyPicture(Picture, false); StoreSet(TEXT("stillShots"), V); };
	O.bHeadMotion = bHeadMotion;
	O.OnHeadMotion = [this](bool V) { bHeadMotion = V; ApplyLook(); StoreSet(TEXT("headMotion"), V); };
	O.bCameraMoments = bCameraMoments; // N1110: read by FS47CameraMoment::Start as a moment is asked for
	O.OnCameraMoments = [this](bool V) { bCameraMoments = V; StoreSet(TEXT("cameraMoments"), V); };
	O.bLocationCards = bLocationCards; // UI-20261112: read by S47LocationCards::Step as a place is come to
	O.OnLocationCards = [this](bool V) { bLocationCards = V; StoreSet(TEXT("locationCards"), V); };
	O.bVehicleMirrors = bVehicleMirrors;
	O.OnVehicleMirrors = [this](bool V) { bVehicleMirrors = V; S47Mirrors::SetEnabled(V); StoreSet(TEXT("vehicleMirrors"), V); };
	O.bAbduct = bAbductOn;
	O.OnAbduct = [this](bool V) { bAbductOn = V; StoreSet(TEXT("abductions"), V); };
	O.Brightness = Brightness;
	O.OnBrightness = [this](float V) { Brightness = V; ApplyBrightness(); StoreSet(TEXT("brightness"), double(V)); };
	O.OnKeys = [this] { StoreSet(TEXT("keys"), MakeShared<FJsonValueObject>(S47Keys::Save())); };
	O.HudColor = S47HudGauges::HudColorId(S47HudGauges::HudColor());
	O.OnHudColor = [this](const FString& Id) { S47HudGauges::SetHudColor(S47HudGauges::HudColorFrom(Id)); StoreSet(TEXT("hudColor"), S47HudGauges::HudColorId(S47HudGauges::HudColor())); };
	return O;
}

void US47Flow::ApplyQuality(const FString& Q)
{
	ApplyGraphics(FS47GraphicsSettings::ForPreset(Q));
}

void US47Flow::ApplyGraphics(const FS47GraphicsSettings& Settings, bool bSave)
{
	Graphics = Settings;
	Graphics.Normalize();
	Quality = Graphics.LegacyQuality();
	// VRAM-GUARD-20261123: the renderer gets the level that fits the driver's video memory budget at this output size (S47VramGuard,
	// at the start, on each graphics change and after each display change); the choice itself (Graphics, the store, the menu) stays as
	// chosen, and the Graphics tab says so when the two differ
	if (M && M->Web) M->Web->ApplyGraphicsSettings(S47VramGuard::Choose(Graphics, AutomatedRun()));
	if (bSave && !SmokeTest())
	{
		// One settings write keeps all choices together. Film, input and case saves stay separate.
		Store->SetStringField(TEXT("quality"), Quality);
		StoreSet(TEXT("graphics"), MakeShared<FJsonValueObject>(Graphics.ToJson()));
	}
}

void US47Flow::ApplyPicture(const FString& P, bool bChosen)
{
	Picture = S47Picture::Normalize(P);
	if (bChosen) StoreSet(TEXT("picture"), Picture);
	float Calm = bCalmFlash || bStillShots ? 1.f : 0.f;
	FParse::Value(FCommandLine::Get(), TEXT("S47PictureCalm="), Calm);
	if (M && M->Flow == this) S47Theme::SetTapeComfort(Picture == TEXT("off") ? 0.f : S47Picture::Strength(PictureStrength), Calm >= .5f);
	// Preserve the legacy Vhs blend for scene materials. The tone pass has a separate mode enum.
	UWorld* World = GameWorld();
	UMaterialParameterCollection* Mpc = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Web/Base/MPC_Web.MPC_Web"));
	if (UMaterialParameterCollectionInstance* I = World && Mpc ? World->GetParameterCollectionInstance(Mpc) : nullptr)
	{
		const int32 Mode = S47Picture::Mode(Picture);
		const float Strength = S47Picture::Strength(PictureStrength);
		// D45-20261110 (D45-19): Bodycam 1986 needs the rebuilt M_WebTone (MPC_Body); older content keeps the VHS look.
		const bool bBodyShader = FS47Bodycam::HasShader();
		static bool bToldBody = false;
		if (S47Picture::IsBody(Mode) && !bBodyShader && !bToldBody)
		{
			bToldBody = true;
			UE_LOG(LogS47Flow, Warning, TEXT("S47: picture bodycam needs MPC_Body (import_web.py S47_ONLY=picture); showing the VHS tape look"));
		}
		I->SetScalarParameterValue(TEXT("PictureMode"), float(S47Picture::ShaderMode(Mode, bBodyShader)));
		I->SetScalarParameterValue(TEXT("Vhs"), Mode == 0 ? 0.f : Strength);
		I->SetScalarParameterValue(TEXT("PictureStrength"), Strength);
		I->SetScalarParameterValue(TEXT("PictureCalm"), S47Picture::Strength(Calm));
		float ActualMode = -1.f, ActualVhs = -1.f, ActualStrength = -1.f, ActualCalm = -1.f;
		const bool bMode = I->GetScalarParameterValue(TEXT("PictureMode"), ActualMode);
		const bool bVhs = I->GetScalarParameterValue(TEXT("Vhs"), ActualVhs);
		const bool bStrength = I->GetScalarParameterValue(TEXT("PictureStrength"), ActualStrength);
		const bool bCalm = I->GetScalarParameterValue(TEXT("PictureCalm"), ActualCalm);
		if (bMode && bVhs && bStrength && bCalm)
		{
			UE_LOG(LogS47Flow, Display, TEXT("S47: picture %s MPC mode=%.0f vhs=%.3f strength=%.3f calm=%.3f"), *Picture, ActualMode, ActualVhs, ActualStrength, ActualCalm);
		}
		else
		{
			UE_LOG(LogS47Flow, Warning, TEXT("S47: picture MPC parameter missing (PictureMode=%d Vhs=%d PictureStrength=%d PictureCalm=%d)"), bMode, bVhs, bStrength, bCalm);
		}
	}
}

void US47Flow::ApplyLook()
{
	// input.sensitivity, invertY, and resize(): the lens is the field of view on a computer
	if (!M->Player) return;
	M->Player->Sensitivity = Sens;
	M->Player->bInvertY = bInvertY;
	M->Player->bHeadMotion = bHeadMotion;
	M->Player->PadLookSpeed = PadLookSpeed; M->Player->bPadInvertY = bPadInvertY;
	M->Player->Fov = BaseFov;
}

void US47Flow::ApplyBrightness()
{
	// the light going into M_WebTone's curve: MPC_Web's ToneK (AS47Web: exposure / 0.6, times -S47Scene=)
	// times 2^((b - .5) * 1.5), so .5 is the picture as made and the ends are .59 and 1.68 of it
	UWorld* World = GameWorld();
	UMaterialParameterCollection* Mpc = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Web/Base/MPC_Web.MPC_Web"));
	UMaterialParameterCollectionInstance* I = World && Mpc ? World->GetParameterCollectionInstance(Mpc) : nullptr;
	if (!I || !M->Web) return;
	M->Web->BrightnessEV = (Brightness - 0.5f) * 1.5f;
	M->Web->RefreshExposure();
	I->SetScalarParameterValue(TEXT("ToneK"), float(M->Web->ToneMappingExposure / 0.6) * M->Web->SceneScale * FMath::Pow(2.f, (Brightness - 0.5f) * 1.5f));
}

void US47Flow::ApplyVolume()
{
	// audio.setVolume: the master level
	if (M->Audio) M->Audio->SetVolume(Volume);
}

void US47Flow::Activation(bool bActive)
{
	// main.ts: the tab put away (a phone may close it in the background) or the pointer lock lost:
	// save, and pause. (Not in the automated runs, where the window may never have the focus, or loses it to
	// whoever uses the computer meanwhile: AutomatedRun.)
	// FULLSCREEN-MOUSE-20261123: on the window's return the game's view may take the pointer back under the pause this opened
	// (FSceneViewport::OnViewportActivated): the input the menu or the walk wants is set again after the engine's own events
	// (not in an automated run, as the pause below: PointerSpared)
	if (bActive) { if (!PointerSpared()) S47Pointer::Resync(TEXT("focus regained")); return; }
	if (!M || M->Mode != EMode::Play) return;
	if (SmokeTest() || AutomatedRun()) { UE_LOG(LogS47Flow, Display, TEXT("S47: window lost the focus; no pause in an automated run")); return; }
	UE_LOG(LogS47Flow, Display, TEXT("S47: window lost the focus: autosave and pause"));
	// M7-E: away from SARO it only pauses; the routine autosave waits until the player is back inside
	if (!AwayFromSaro(M, CaseId, bDevRun)) AutosaveNow();
	if (!M->bPausedByMenu) OpenPause();
}

void US47Flow::DoorChanged(const FString& Id, bool bOpen)
{
	// Prologue.doorChanged (the chapters that remembered the doors went in G2-20261119)
	if (M->Mode == EMode::Play && !bRestoringNow) RequestAutosave(false);
}

// ---------- saving ----------

FString US47Flow::FreeformSaveBlock() const
{
 if(bStarting || (M->World && M->World->bBusy))return TEXT("Let the journey finish before saving.");
 if(M->Freeform&&M->Freeform->Taken&&M->Freeform->Taken->Busy())return TEXT("Not now.");
 // SAVE-SARO-20261108: what no save can carry (a visit on the ground, one at a door or a window, the wrong voice): a save in the
 // middle of it would be a way out of it, so the autosaves, the save on quitting and a manual save all wait until it is over.
 if(const FString Out=S47SaroSave::Unsaved(M);!Out.IsEmpty())return Out;
 if(M->World && M->World->bDriving)return TEXT("Park and get out before saving the current supply trip.");
 return FString();
}

FString US47Flow::ManualSaveBlock() const
{
	// Freeform files the log at the station: anywhere else the menu says so (a developer run's, a dead session's own words first).
	// M7-E: the routine autosave, the one on losing the focus and the one on quitting keep the same rule (FlushAutosave, Activation,
	// RequestTitle); only the departure is filed outside (FileDeparture asks SaveBlock).
	return S47SaroSave::StationBlock(CaseInPlay(M, CaseId, bDevRun), S47SaroSave::InStation(M), SaveBlock());
}

// ---------- the departure from SARO (SAVE-SARO-20261108) ----------

bool US47Flow::DepartureLive() const
{
	return M->IsFreeform() && M->Mode == EMode::Play && M->Freeform && M->Freeform->Active() && !bStarting && !bRestoringNow && M->Web && M->Player && M->World;
}

FS47SaroDeparture::FIn US47Flow::DepartureIn(double Dt) const
{
	FS47SaroDeparture::FIn In;
	In.bInside = S47SaroSave::InStation(M);
	In.bDriving = M->World && M->World->bDriving;
	In.bBusy = M->World && M->World->bBusy;
	In.Area = M->Web ? M->Web->Area() : FString();
	if (M->Player) In.At = FVector2D(M->Player->Pos.X, M->Player->Pos.Z);
	// the truck left at the station, and the player beside it: arrived (the farm and the motel share SARO's scene and its place name)
	In.bTruckAtSaro = M->World && M->World->TruckAt == TEXT("saro") && In.Area == TEXT("saro") && S47SaroSave::OnStationGround(In.At.X, In.At.Y);
	In.Dt = Dt;
	return In;
}

void US47Flow::StepDeparture(double Dt)
{
	// a new game, a Continue or the title: nothing armed, nothing waiting
	const void* Session = M->IsFreeform() && M->Freeform ? static_cast<const void*>(M->Freeform.Get()) : nullptr;
	if (!DepartureLive() || Session != DepartureSession) { Departure.Reset(); DepartureSession = Session; DepartureWaitSaid.Empty(); return; }
	if (M->bPausedByMenu) return;
	const FS47SaroDeparture::FIn In = DepartureIn(Dt);
	const FS47SaroDeparture::EHow How = Departure.Look(In);
	if (How != FS47SaroDeparture::EHow::None)
	{
		UE_LOG(LogS47Flow, Display, TEXT("S47: SARO departure, %s, at %s (%s %.1f %.1f)"), FS47SaroDeparture::Name(How), *PlaceName(), *In.Area, In.At.X, In.At.Y);
	}
	else if (Departure.TakeSpaced())
	{
		UE_LOG(LogS47Flow, Display, TEXT("S47: SARO departure within a minute of the last: not filed again"));
		DepartureText = TEXT("not filed: within a minute of the last departure");
	}
	if (!Departure.Pending()) return;
	if (Departure.Expired(In))
	{
		UE_LOG(LogS47Flow, Display, TEXT("S47: SARO departure not filed: no safe moment (%s)"), DepartureWaitSaid.IsEmpty() ? TEXT("gone on") : *DepartureWaitSaid);
		DepartureText = TEXT("not filed: ") + (DepartureWaitSaid.IsEmpty() ? FString(TEXT("the player went on")) : DepartureWaitSaid);
		Departure.Drop(); DepartureWaitSaid.Empty(); bDepartureShow = false;
		NotFiled(M);
		return;
	}
	FileDeparture(false);
}

void US47Flow::DepartingByTruck()
{
	if (!DepartureLive()) return;
	const FS47SaroDeparture::FIn In = DepartureIn(0);
	const FS47SaroDeparture::EHow How = Departure.Drive(In);
	if (How == FS47SaroDeparture::EHow::None) return;
	UE_LOG(LogS47Flow, Display, TEXT("S47: SARO departure, %s, at %s"), FS47SaroDeparture::Name(How), *PlaceName());
	// at the wheel nothing is saved: this is its moment, or none
	FileDeparture(true);
}

void US47Flow::DevDeparture()
{
	Departure.Arm(); bDepartureShow = true;
	DepartureText = TEXT("armed: not left yet");
}

bool US47Flow::FileDeparture(bool bLastChance)
{
	const FString How = FS47SaroDeparture::Name(Departure.PendingHow());
	if (bDevRun || !CaseId)
	{
		// a developer run is never saved: the departure is seen, and its mark shown when F10 asked for it
		UE_LOG(LogS47Flow, Display, TEXT("S47: SARO departure (%s): developer run, nothing is saved"), *How);
		DepartureText = TEXT("seen: developer run, nothing is saved");
		if (bDepartureShow && M->UI) M->UI->Filed(TEXT("LOG FILED  DEV RUN, NOT SAVED"));
		bDepartureShow = false; Departure.Drop(); DepartureWaitSaid.Empty();
		return false;
	}
	// the departure asks SaveBlock, not the station's rule (ManualSaveBlock): leaving is the one save written outside the building
	const FString Danger = S47SaroSave::Danger(M), Block = Danger.IsEmpty() ? SaveBlock() : FString();
	const S47SaroSave::EFile Now = S47SaroSave::FileNow(Danger, Block, bLastChance);
	const FString Why = Danger.IsEmpty() ? Block : Danger;
	if (Now != S47SaroSave::EFile::Write)
	{
		if (Now == S47SaroSave::EFile::NotFiled)
		{
			UE_LOG(LogS47Flow, Display, TEXT("S47: SARO departure (%s) not filed: %s"), *How, *Why);
			DepartureText = TEXT("not filed: ") + Why;
			Departure.Drop(); DepartureWaitSaid.Empty(); bDepartureShow = false;
			NotFiled(M);
			return false;
		}
		if (DepartureWaitSaid != Why)
		{
			UE_LOG(LogS47Flow, Display, TEXT("S47: SARO departure (%s) waits: %s"), *How, *Why);
			DepartureWaitSaid = Why; DepartureText = TEXT("waiting: ") + Why;
		}
		return false;
	}
	// The case's own autosave slots, never a manual one. A slot of its own (a new generation, as a chapter's), and the next routine
	// autosave starts another, so the moment of leaving is kept until the slots have turned round.
	Saves.NewGeneration(CaseId);
	ClearPendingAutosave(); // AUTOSAVE-GAP-20261124: it stands in for what waited
	FString Err;
	// LAG-SAVETHUMB-20261123: a save picture taken in the last s47.save.DepartureThumbAge seconds serves, not a new capture at the door
	const float ThumbAge = FMath::Min(CVarDepartureThumbAge.GetValueOnGameThread(), 120.f);
	bReuseThumb = ThumbAge > 0.f && !LastThumb.IsEmpty() && LastThumbCase == CaseId && FPlatformTime::Seconds() - LastThumbAt < ThumbAge;
	bThumbFlush = true; // REVIEW2-20261124 (ThumbCaptureNow: the place left, whatever the input)
	const TOptional<FS47SaveMeta> Meta = WriteSave(TEXT("auto"), -1, Err);
	bReuseThumb = bThumbFlush = false;
	DepartureWaitSaid.Empty(); bDepartureShow = false;
	if (!Meta)
	{
		UE_LOG(LogS47Flow, Warning, TEXT("S47: SARO departure (%s): autosave failed: %s"), *How, *Err);
		DepartureText = TEXT("not filed: ") + Err;
		if (M->UI) M->UI->Toast(TEXT("Autosave failed: ") + Err, 5);
		Departure.Drop();
		NotFiled(M);
		return false;
	}
	Saves.NewGeneration(CaseId);
	Departure.Filed();
	UE_LOG(LogS47Flow, Display, TEXT("S47: SARO departure (%s) filed as %s (%s, %s)"), *How, *Meta->Id, *Meta->Place, *Meta->Clock);
	DepartureText = FString::Printf(TEXT("filed as %s (%s, %s)"), *Meta->Id, *Meta->Place, *Meta->Clock);
	if (M->UI) M->UI->Filed(S47HudGauges::FiledLine(Meta->Clock));
	return true;
}

FString US47Flow::SaveBlock() const
{
	if (M->Midnight) return TEXT("The Caliche station roster is separate from case saves.");
	if (bDevRun) return TEXT("This is a developer run. Nothing is saved.");
	if (FS47DevWaves::On(M)) return TEXT("The developer wave shooter is running. Stop it from F10 first; nothing is saved while it runs.");
	if (M->Mode != EMode::Play || !CaseId) return TEXT("There is no night running to save.");
	if (M->IsFreeform() && M->Freeform && M->Freeform->Dead()) return TEXT("Load the last save to resume this assignment.");
	if (M->IsFreeform()) return FreeformSaveBlock();
	// (the time away's 47 seconds, the array put back, SARO going dark: not in the Unreal version yet)
	// (nor from the archive's phone ringing until the dishes are down, nor while reel 047 runs)
	if (M->Phones) { const FString B = M->Phones->SaveBlock(); if (!B.IsEmpty()) return B; }
	// (the time away's 47 seconds and the taking, the truck's count on B: S47Away)
	if (M->Away) { const FString B = M->Away->SaveBlock(); if (!B.IsEmpty()) return B; }
	// (the truck's count on B: not in the Unreal version yet)
	// (the time away's 47 seconds, the archive's phone, the truck's count on B: those races are not in
	// the Unreal version yet)
	// (the array on the schedule and going back, and SARO going dark: S47SaroNight)
	if (M->SaroNight) { const FString B = M->SaroNight->SaveBlock(); if (!B.IsEmpty()) return B; }
	return GameSaveBlock();
}

void US47Flow::RequestAutosave(bool bMilestone, const FString& Why)
{
	// Progress asks for an autosave; it is written after the next frame, once the game may be saved.
	if (!CaseId || M->Mode != EMode::Play || bRestoringNow) return;
	const double Now = FPlatformTime::Seconds();
	if (bMilestone) { Saves.NewGeneration(CaseId); bPendingFreshThumb = true; }
	if (!bPendingAuto) PendingSince = Now;
	bPendingAuto = true; ++PendingRequests;
	if (bMilestone) MarkMilestone(Why.IsEmpty() ? FString(TEXT("checkpoint")) : Why, Now);
}

void US47Flow::MarkMilestone(const FString& Why, double Now)
{
	// AUTOSAVE-GAP-20261124: a milestone joins the waiting request (no new save generation: only a Story checkpoint asks for that)
	if (!bPendingAuto) { PendingSince = Now; bPendingAuto = true; }
	if (MilestoneSince < 0) MilestoneSince = Now;
	PendingWhy.AddUnique(Why);
}

US47Flow::FMilestoneMark US47Flow::MilestoneNow() const
{
	FMilestoneMark K;
	if (!M || !M->IsFreeform() || !M->Freeform) return K;
	const FS47FreeformSession& F = *M->Freeform;
	K.Session = &F;
	K.Cash = F.Budget(); K.Loan = F.Debt(); K.Day = F.Day(); K.Clock = F.Clock();
	for (const FS47FreeformSession::FJob& J : F.Jobs()) if (J.Stage >= FS47FreeformSession::EJobStage::Registered) ++K.Registered;
	if (F.Field) { K.Repaired = F.Field->RepairedDishes().Num(); K.bRepairing = F.Field->QuickWorking(); }
	// REVIEW2-20261124
	K.Findings = F.FindingCount();
	K.Torn = F.TelexTray().Num();
	if (M->Night && M->Night->Album) for (const FS47AlbumShot& Sh : M->Night->Album->Shots()) K.Developed += Sh.LabStage == 3;
	if (F.Darkroom) if (const FS47DarkroomWall* Wl = F.Darkroom->Wall())
	{
		K.Wall = uint32(Wl->Pins().Num());
		for (const auto& P : Wl->Pins()) K.Wall = HashCombineFast(K.Wall, GetTypeHash(P.Id));
	}
	K.bInside = S47SaroSave::InStation(M);
	return K;
}

void US47Flow::WatchMilestones(double Now)
{
	// AUTOSAVE-GAP-20261124: what must not wait out the gap, from the play state itself (no call site has to say it); a new session
	// (a start, a Continue, a load) or a frame that cannot be saved only takes the state as it is
	const FMilestoneMark K = MilestoneNow();
	FMilestoneMark& W = MilestoneMark;
	if (!K.Session || K.Session != W.Session || !CaseId || M->Mode != EMode::Play || bRestoringNow || bStarting) { W = K; return; }
	if (K.Cash != W.Cash || K.Loan != W.Loan) MarkMilestone(K.Cash > W.Cash || K.Loan < W.Loan ? TEXT("paid") : TEXT("purchase"), Now);
	if (K.Registered > W.Registered) MarkMilestone(TEXT("job registered"), Now);
	if (K.Repaired > W.Repaired) MarkMilestone(TEXT("repair completed"), Now);
	if (K.Day != W.Day) MarkMilestone(TEXT("new day"), Now);
	else if (K.Clock - W.Clock > 600.) MarkMilestone(TEXT("rest"), Now); // the play log's REST: the clock past ten minutes in one frame
	if (K.bInside && !W.bInside) MarkMilestone(TEXT("back in SARO"), Now);
	TArray<const TCHAR*> More; // REVIEW2-20261124
	MilestonesBetween(W, K, More);
	for (const TCHAR* Why : More) MarkMilestone(Why, Now);
	W = K;
}

void US47Flow::MilestonesBetween(const FMilestoneMark& W, const FMilestoneMark& K, TArray<const TCHAR*>& Out)
{
	// REVIEW2-20261124: the routine events that matter, from the play state (a count up, or the wall's pins changed either way)
	if (K.Findings > W.Findings) Out.Add(TEXT("finding"));
	if (K.Developed > W.Developed) Out.Add(TEXT("photo developed"));
	if (K.Wall != W.Wall) Out.Add(TEXT("wall pin"));
	if (K.Torn > W.Torn) Out.Add(TEXT("telex torn off"));
	if (K.bRepairing && !W.bRepairing) Out.Add(TEXT("repair begun"));
}

void US47Flow::MarkSaveMilestone(const FString& Why)
{
	if (!CaseId || !M || M->Mode != EMode::Play || bRestoringNow) return;
	const double Now = FPlatformTime::Seconds();
	RequestAutosave(false);
	if (AutosaveMinGap() > 0) MarkMilestone(Why, Now);
}

void US47Flow::ClearPendingAutosave()
{
	bPendingAuto = false; PendingSince = MilestoneSince = -1; PendingRequests = 0; PendingWhy.Reset();
}

void US47Flow::WriteAutosave(const TCHAR* How)
{
	// the waiting request, written: one log line with why, how long since the last save and how its picture was got
	const double Before = GLastSaveWrittenAt;
	FString Why = PendingWhy.IsEmpty() ? FString(TEXT("routine")) : FString::Join(PendingWhy, TEXT(", "));
	if (How && *How) Why = FString(How) + TEXT(": ") + Why;
	const int32 Requests = PendingRequests;
	ClearPendingAutosave();
	// Rendering a save's picture stops the game for about 60 ms, and Freeform autosaves at least every
	// 30 seconds. Routine autosaves share a recent picture; milestones and every other save take a new one.
	bReuseThumb = !bPendingFreshThumb; bPendingFreshThumb = false;
	FString Err;
	Saves.bAsyncNext = CVarSaveAsyncWrite.GetValueOnGameThread() != 0; // D203-20261126 (s47.save.AsyncWrite): the routine autosave only
	const TOptional<FS47SaveMeta> Meta = WriteSave(TEXT("auto"), -1, Err);
	Saves.bAsyncNext = false; bReuseThumb = false;
	if (!Meta.IsSet()) { AutosaveFailed(Err); return; }
	UE_LOG(LogS47Flow, Display, TEXT("S47: autosave %s (reason: %s; %d request%s; %s since last; thumb %s)"), *Meta->Id, *Why, Requests, Requests == 1 ? TEXT("") : TEXT("s"),
		Before < -1e8 ? TEXT("first") : *FString::Printf(TEXT("%.0f s"), GLastSaveWrittenAt - Before), *LastThumbHow);
}

void US47Flow::FlushAutosave()
{
	// M7-E: in Freeform away from SARO it is not written, and stays asked for until the player is back inside
	// LAG-AUTOSAVE-20261123 / AUTOSAVE-GAP-20261124: a request waits out the gap after the last save written (AutosaveDue)
	const double Now = FPlatformTime::Seconds(), Gap = AutosaveMinGap();
	if (Gap > 0) WatchMilestones(Now); else MilestoneMark = FMilestoneMark();
	if (!AutosaveDue(Now, GLastSaveWrittenAt, bPendingAuto, Gap > 0 ? MilestoneSince : (bPendingFreshThumb ? Now : -1.), Gap, AutosaveSpacing(), false) || !ManualSaveBlock().IsEmpty()) return;
	WriteAutosave(nullptr);
}

void US47Flow::FlushPendingAutosave(const TCHAR* Why)
{
	// AUTOSAVE-GAP-20261124: the pause (and anything else that stops play) writes what waits, where the station rule allows it
	if (!bPendingAuto || !ManualSaveBlock().IsEmpty()) return;
	bThumbFlush = true; // REVIEW2-20261124: a flush may take a new picture whatever the input (ThumbCaptureNow)
	WriteAutosave(Why);
	bThumbFlush = false;
}

void US47Flow::OnCloseRequested(FViewport*)
{
	// REVIEW2-20261124: the window's close button (the viewport's close request, before the engine starts to go down)
	ExitSave(TEXT("window closed"));
}

void US47Flow::OnEnginePreExit()
{
	// REVIEW2-20261124: any other way out that still runs the engine's exit (a quit request, a signal), before modules shut down
	ExitSave(TEXT("exit"));
	// REVIEW4-20261125 (s47.save.ThumbGuard): a readback still on its way is let go now, on the render thread while it lives (later the
	// last reference could be dropped on the game thread after the RHI is shut down), and no new one begins
	if (CVarSaveThumbGuard.GetValueOnGameThread() != 0) { bThumbsClosed = true; DropThumbReadback(); }
}

void US47Flow::ExitSave(const TCHAR* Why)
{
	// REVIEW2-20261124: the request still waiting out s47.save.MinGap is written synchronously as the game goes, with the last picture
	// (no capture on the way out). Never during a crash or a garbage collection, never twice, never where a save may not be written.
	if (bExitSaved || GIsCriticalError || IsGarbageCollecting() || !IsValid(this) || HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed)) return;
	if (!M || !IsValid(M) || M->Mode != EMode::Play || !bPendingAuto || bRestoringNow || AutomatedRun() || !ManualSaveBlock().IsEmpty()) return;
	bExitSaved = true;
	bNoThumbCapture = true;
	WriteAutosave(Why);
	bNoThumbCapture = false;
}

void US47Flow::AutosaveFailed(const FString& Err)
{
	// SAVE-SAFETY-20261117: Freeform autosaves every 30 s; a lasting failure (every slot a newer build's) is said once, then logged
	const double T = FPlatformTime::Seconds();
	UE_LOG(LogS47Flow, Warning, TEXT("S47: autosave failed: %s"), *Err);
	if (Err == AutoFailSaid && T - AutoFailSaidAt < 300) return;
	AutoFailSaid = Err; AutoFailSaidAt = T;
	if (M && M->UI) M->UI->Toast(TEXT("Autosave failed: ") + Err, 5);
}

void US47Flow::AddArchive(FS47SaveMenuOpts& S, bool bHideStory)
{
	S.Archive = Saves.ListArchive();
	S.OnRestore = [this](const FS47ArchivedCase& A, int32& Into, FString& Err) { return Saves.RestoreArchived(A.Dir, Into, Err); };
	S.OnRefresh = [this, bHideStory](TArray<FS47SaveMeta>& Metas, TArray<FS47ArchivedCase>& Archive)
	{
		Metas = Saves.List();
		if (bHideStory) Metas.RemoveAll([this](const FS47SaveMeta& Mt) { return Saves.IsStorySave(Mt.Id); });
		Archive = Saves.ListArchive();
	};
}

bool US47Flow::AutosaveNow(FString* OutError)
{
	// right now, before leaving
	const FString Block = SaveBlock();
	if (!Block.IsEmpty()) { if (OutError) *OutError = Block; return false; }
	const double Before = GLastSaveWrittenAt;
	const FString Why = PendingWhy.IsEmpty() ? FString(TEXT("now")) : TEXT("now, with ") + FString::Join(PendingWhy, TEXT(", "));
	ClearPendingAutosave();
	FString Err;
	bThumbFlush = true; // REVIEW2-20261124: focus loss, quitting
	const TOptional<FS47SaveMeta> Meta = WriteSave(TEXT("auto"), -1, Err);
	bThumbFlush = false;
	const bool bSaved = Meta.IsSet();
	if (bSaved) UE_LOG(LogS47Flow, Display, TEXT("S47: autosave %s (reason: %s; %s since last; thumb %s)"), *Meta->Id, *Why,
		Before < -1e8 ? TEXT("first") : *FString::Printf(TEXT("%.0f s"), GLastSaveWrittenAt - Before), *LastThumbHow);
	if (OutError) *OutError = Err;
	else if (!bSaved) AutosaveFailed(Err);
	return bSaved;
}

S47J::FObj US47Flow::GameState()
{
	const FString Checkpoint = CheckpointName();
	const bool bPrologue = Checkpoint == TEXT("residual");
	// (the fields of the systems not in the Unreal version yet, as the opened save had them)
	const S47J::FObj State = Carry.IsValid() ? S47J::Clone(Carry) : S47J::New();
	S47J::Set(State, TEXT("v"), 3);
	S47J::Set(State,TEXT("sessionMode"),M->IsFreeform()?TEXT("freeform"):TEXT("story"));
	if(M->IsFreeform())S47J::Set(State,TEXT("freeformCameraOwned"),M->FieldCamera&&M->FieldCamera->bHave);
	else State->RemoveField(TEXT("freeformCameraOwned"));
	if (M->HighwayUfo) S47J::Set(State,TEXT("highwayUfo"),M->HighwayUfo->Save());
	if (M->IsFreeform() && M->Freeform) S47J::Set(State,TEXT("freeform"),M->Freeform->Save()); else State->RemoveField(TEXT("freeform"));
	State->RemoveField(TEXT("storyDirector")); // G2-20261119: NEW STORY's director is gone; an old save's field is not carried on
	S47J::Set(State,TEXT("journal"),Journal.Save());
	S47J::Set(State,TEXT("timelineVersion"),M->Story && M->Story->bEveningTimeline ? 2 : 1);
	if (M->Evening && M->Evening->Enabled()) S47J::Set(State,TEXT("evening"),M->Evening->Save());
	// STORY-OUT-20261123 (slice 4): Freeform never begins the Story anomaly pilot, so its "anomaly" object was the pilot's defaults, read by
	// nothing. Not written in Freeform, and an old Freeform save's copy is dropped as "observing" is. STORY-OUT 26: the pilot (FS47Anomaly,
	// FS47AnomalyWorld, FS47AnomalyDread) is gone; an old Story save's copy is carried on untouched (Carry) and read by nothing.
	if (M->IsFreeform()) State->RemoveField(TEXT("anomaly"));
	if (M->Substation) S47J::Set(State,TEXT("substation"),M->Substation->Save());
	if (M->Office) S47J::Set(State,TEXT("office"),M->Office->Save());
 if (M->RoomLights) S47J::Set(State,TEXT("roomLights"),M->RoomLights->Save());
 if (M->EastWing) S47J::Set(State,TEXT("eastWingDoors"),M->EastWing->Save());
	if (M->SkyVisitors) S47J::Set(State,TEXT("skyVisitors"),M->SkyVisitors->Save());
	if(M->FieldRadio) S47J::Set(State,TEXT("fieldRadio"),M->FieldRadio->Save());
	if (M->Life)
	{
		State->SetField(TEXT("meteorPassage"), M->Life->PassageSave());
	}
	State->RemoveField(TEXT("observing")); // STORY-OUT-20261123: the Story evening's observing schedule is gone; an old save's field is dropped, as Freeform always did
	// G2-20261119: the spine (SC04, SC08, SC11) is gone; an old save's "spine" is kept as it was (read by nothing).
 // Otherwise retain Carry's exact unknown JSON value; disabling an unsupported version must not erase it.
	if (Checkpoint == TEXT("freeform") || Checkpoint == TEXT("routine"))
	{
		const S47J::FObj Routine = M->Story->SaveRoutine();
		// STORY-OUT-20261123: in Freeform the room's radio and jacket (S47SaroRoomThings) under the routine's names, radioOn, radioHeard, jacket
		if (M->IsFreeform() && M->Freeform && M->Freeform->SaroRoom) M->Freeform->SaroRoom->SaveTo(Routine);
		S47J::Set(State,TEXT("routine"),Routine);
	}
	else State->RemoveField(TEXT("routine"));
	S47J::Set(State, TEXT("town"), M->TownSeen.Array());
	S47J::Set(State, TEXT("checkpoint"), Checkpoint);
	S47J::Set(State, TEXT("case"), SnapshotCase());
	S47J::Set(State, TEXT("area"), M->World ? M->World->Area : M->Web ? M->Web->Area() : FString(TEXT("saro")));
	// (the truck, its pose and the odometer: S47Away's save)
	if (M->Web)
	{
		const S47J::FObj Doors = S47J::New();
		for (const TPair<FString, bool>& D : M->Web->DoorStates()) S47J::Set(Doors, *D.Key, D.Value);
		S47J::Set(State, TEXT("doors"), Doors);
	}
	if (bPrologue || !M->Player) S47J::SetNull(State, TEXT("pose"));
	else
	{
		const S47J::FObj Pose = S47J::New();
		// LADDERS-20261126: on a ladder or up on its deck the save holds the ladder's foot (the climb is not saved)
		double PoseX = 0, PoseZ = 0, PoseY = 0;
		M->Player->SavePoint(PoseX, PoseZ, PoseY);
		S47J::Set(Pose, TEXT("x"), PoseX);
		S47J::Set(Pose, TEXT("z"), PoseZ);
		// ALDERETE-V2-20261115 (trinn 3): the feet's height too. Where two floors lie over the same x, z (the farmhouse's plan 02 over
		// plan 01) the walker's floor is the one nearest its own (FloorAt's RefY); without it a load in plan 02 put the player downstairs.
		S47J::Set(Pose, TEXT("y"), PoseY);
		S47J::Set(Pose, TEXT("yaw"), M->Player->Yaw);
		S47J::Set(Pose, TEXT("pitch"), M->Player->Pitch);
		S47J::Set(State, TEXT("pose"), Pose);
	}
	// flashlight, town, seen, curve, album (S47Night)
	if (M->Night) M->Night->Save(State);
	// abduct, odo, the truck and its pose, the pose on your back (S47Away)
	if (M->Away) M->Away->Save(State);
	// AbductSave.dishes while the time away is not ported (S47SaroNight)
	if (M->SaroNight) M->SaroNight->Save(State);
	// townEvents and the rest of the town's (S47TownLayer)
	if (M->TownLayer) M->TownLayer->Save(State);
	if (S47CountyMap::IsCountyE(GameWorld()) && M->IsFreeform())
	{
		S47J::Set(State, TEXT("world"), TEXT("caliche_e"));
		S47J::Set(State, TEXT("worldRev"), 1);
		State->RemoveField(TEXT("countyAnchor"));
		const auto Feet = S47J::Obj(State, TEXT("pose"));
		const auto Truck = S47J::Obj(State, TEXT("truckPose"));
		if (Feet && Truck && M->World && !M->World->bDriving && S47J::Str(State, TEXT("area")) == TEXT("saro")
			&& S47J::Str(State, TEXT("truck")) == TEXT("saro") && S47J::Str(Truck, TEXT("at")) == TEXT("saro")
			&& Checkpoint == TEXT("freeform"))
		{
			auto Point = [](const S47J::FObj& Part)
			{
				return FVector(S47J::Num(Part,TEXT("x")), S47J::Num(Part,TEXT("y")), S47J::Num(Part,TEXT("z")));
			};
			const S47CountySave::FPose Pair{Point(Feet), Point(Truck), S47J::Num(Feet, TEXT("yaw")), S47J::Num(Truck, TEXT("h"))};
			if (CountyParkingSupported(GameWorld(), Pair)) S47J::Set(State, TEXT("countyAnchor"), S47CountySave::Write(GameWorld(), Pair));
		}
	}
	return State;
}

TOptional<FS47SaveMeta> US47Flow::WriteSave(const FString& Kind, int32 Slot, FString& OutError)
{
	const double SaveT0 = FPlatformTime::Seconds(); // (PLAYLOG-FIX-20261125: s47.save.TimeLog)
	const S47J::FObj State = GameState();
	const double SaveT1 = FPlatformTime::Seconds();
	if (S47CountyMap::IsCountyE(GameWorld()) && M->IsFreeform() && CaseMap(State) != ECaseMap::County)
	{
		OutError = TEXT("Cannot file this position. Park the Jeep near a marked location and return to SARO.");
		return {};
	}
	const bool bPrologue = S47J::Str(State, TEXT("checkpoint")) == TEXT("residual");
	FS47SaveCard Card;
	Card.Chapter = M->IsFreeform() && M->Freeform ? FString::Printf(TEXT("%s / DAY %d"), TEXT("FREEFORM"), M->Freeform->Day()) : M->Story ? M->Story->ChapterTitle() : FString();
	Card.Place = PlaceName();
	Card.Clock = M->Evening && M->Evening->Commute() ? FString(TEXT("Late afternoon")) : bPrologue ? FString(M->Story && M->Story->bEveningTimeline ? TEXT("00:13") : TEXT("02:13")) : S47Text::ClockText(M->Story ? M->Story->Clock() : 0, false);
	Card.Playtime = M->Playtime;
	// SAVE-VHS-20261122: the sleeve's few lines, from what the game holds now (Freeform only; a story save gets its line from its chapter)
	if (M->IsFreeform() && M->Freeform)
	{
		FS47SynopsisIn In;
		In.Night = M->Freeform->Day(); In.Place = Card.Place; In.Clock = Card.Clock;
		if (M->Freeform->Happenings)
		{
			M->Freeform->Happenings->SaveGlance(In.Seen, In.bNoticed);
		}
		In.bCaseOpen = M->Freeform->FocusedFieldCase() >= 0 || !M->Freeform->DeadlineLine().IsEmpty();
		for (int32 I = M->Freeform->DaleAsks().Num() - 1; I >= 0; --I) // the last ask still open tonight
		{
			const auto& A = M->Freeform->DaleAsks()[I];
			if (!A.bDone && A.Night == In.Night) { In.AskKind = A.Kind; break; }
		}
		Card.Synopsis = S47Saves::Synopsis(In);
		Card.TakenNight = M->Freeform->Aftermath ? M->Freeform->Aftermath->TakenOn() : 0; // MENU-TALL-SAVE-20261203: the title's tall one reads it
	}
	const double SaveT2 = FPlatformTime::Seconds();
	// the picture without what stands over you on waking (story/abduction.ts)
	const bool bOver = M->Away && M->Away->HideOver(true);
	const double ThumbNow = FPlatformTime::Seconds();
	// AUTOSAVE-GAP-20261124 (s47.save.ThumbAsync, ThumbCaptureNow): the first save after a load may use the picture stored with the last save
	const bool bThumbAsync = CVarSaveThumbAsync.GetValueOnGameThread() != 0, bManualSave = Kind == TEXT("manual");
	bool bStored = false;
	if ((bThumbAsync || bNoThumbCapture) && !bManualSave && (LastThumb.IsEmpty() || LastThumbCase != CaseId))
		if (const TOptional<FS47SaveMeta> Had = Saves.Latest(CaseId); Had && !Had->Thumb.IsEmpty()) { LastThumb = Had->Thumb; LastThumbCase = CaseId; LastThumbAt = ThumbNow; bStored = true; }
	const bool bHaveThumb = !LastThumb.IsEmpty() && LastThumbCase == CaseId;
	const double SinceInput = FSlateApplication::IsInitialized() ? ThumbNow - FSlateApplication::Get().GetLastUserInteractionTime() : 1e9;
	const bool bCovered = M->Hud && M->Hud->HasModal(); // REVIEW2-20261124
	// REVIEW2-20261124: on the way out (ExitSave) never a capture: the last picture, or none
	const bool bCaptureWanted = !bNoThumbCapture && ThumbCaptureNow(bThumbAsync, bManualSave, bReuseThumb, bHaveThumb, ThumbNow - LastThumbAt, SinceInput, bStored, bThumbFlush, bCovered);
	// SAVE-THUMB-20261125 (s47.save.AsyncThumb, ThumbWay): a new picture for an autosave in play is read back over the next frames; 0: as before
	const EThumbWay Way = bNoThumbCapture ? EThumbWay::Reuse
		: ThumbWay(CVarSaveAsyncThumb.GetValueOnGameThread() != 0, bCaptureWanted, bManualSave, bHaveThumb, bCovered, ThumbReadback.IsValid(), ThumbNow - LastThumbAt);
	if (Way != EThumbWay::Now)
	{
		Card.Thumb = LastThumb; LastThumbHow = bStored ? TEXT("stored") : FString::Printf(TEXT("reused, %.0f s old"), ThumbNow - LastThumbAt);
		if (Way == EThumbWay::Later && BeginThumbCapture()) LastThumbHow += TEXT(", a new one on its way");
	}
	else { Card.Thumb = CaptureThumb(); LastThumb = Card.Thumb; LastThumbCase = CaseId; LastThumbAt = ThumbNow; LastThumbHow = TEXT("new"); }
	if (bOver) M->Away->HideOver(false);
	const double SaveT3 = FPlatformTime::Seconds();
	TOptional<FS47SaveMeta> Meta = Saves.Save(CaseId, Kind, Slot, State, Card, OutError);
	if (Meta.IsSet()) GLastSaveWrittenAt = FPlatformTime::Seconds(); // LAG-AUTOSAVE-20261123
	// PLAYLOG-FIX-20261125 (s47.save.TimeLog): where a slow save's time went
	const double SaveT4 = FPlatformTime::Seconds(), SlowMs = CVarSaveTimeLog.GetValueOnGameThread();
	if (SlowMs > 0 && (SaveT4 - SaveT0) * 1000. >= SlowMs)
	{
		UE_LOG(LogS47Flow, Display, TEXT("S47: save timing: %s %.0f ms (state %.1f, sleeve %.1f, picture %.1f %s, store %.1f %s)"), *Kind, (SaveT4 - SaveT0) * 1000.,
			(SaveT1 - SaveT0) * 1000., (SaveT2 - SaveT1) * 1000., (SaveT3 - SaveT2) * 1000., *LastThumbHow, (SaveT4 - SaveT3) * 1000., *Saves.LastTiming);
	}
	return Meta;
}

FString US47Flow::CaptureThumb()
{
	// a small picture of what the player sees: 192 x 108, cut from the view as the web version's
	// canvas copy (cover), as a JPEG at .72. A capture from the player's eye carries the world's
	// post process (M_WebTone and the tape), and none of the panels over it.
	if (!AimThumbCapture()) return FString();
	TArray<FColor> Px;
	if (!S47Image::ReadPixels(ThumbTarget, Px) || Px.Num() != 192 * 108) return FString();
	for (FColor& C : Px) C.A = 255;
	return S47Image::ToDataUrl(Px, 192, 108, true, 72);
}

bool US47Flow::AimThumbCapture()
{
	// (CaptureThumb's capture, shared with BeginThumbCapture: SAVE-THUMB-20261125)
	AS47Walker* W = M->Player;
	UWorld* World = GameWorld();
	if (!W || !World) return false;
	if (!ThumbTarget)
	{
		ThumbTarget = NewObject<UTextureRenderTarget2D>(this);
		ThumbTarget->InitCustomFormat(192, 108, PF_B8G8R8A8, true);
		ThumbTarget->UpdateResourceImmediate(true);
	}
	if (!ThumbCapture && M->Hud)
	{
		ThumbCapture = NewObject<USceneCaptureComponent2D>(M->Hud, TEXT("S47Thumb"));
		ThumbCapture->bCaptureEveryFrame = false;
		ThumbCapture->bCaptureOnMovement = false;
		ThumbCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
		ThumbCapture->TextureTarget = ThumbTarget;
		// as the field camera's: a view state (without one the world's post-process materials, M_WebTone
		// and its exposure, are skipped and the picture comes out dark), one frame with no history,
		// and the eye's near plane
		ThumbCapture->bAlwaysPersistRenderingState = true;
		ThumbCapture->PostProcessBlendWeight = 1.f;
		ThumbCapture->ShowFlags.SetTemporalAA(false);
		ThumbCapture->bOverride_CustomNearClippingPlane = true;
		ThumbCapture->CustomNearClippingPlane = 5.f; // 0.05 m
		ThumbCapture->RegisterComponentWithWorld(World);
	}
	if (!ThumbCapture) return false;
	FVector2D Size(16, 9);
	if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Size);
	const float Aspect = FMath::Min(float(Size.X / FMath::Max(1.0, Size.Y)), 16.f / 9.f);
	ThumbCapture->FOVAngle = S47Three::HorizontalFov(W->Fov, Aspect);
	ThumbCapture->SetWorldLocationAndRotation(W->EyeUE(), FRotationMatrix::MakeFromX(W->ForwardUE()).Rotator());
	{ extern bool S47CloudsQualityOn(); if (S47CloudsQualityOn()) ThumbCapture->bCameraCutThisFrame = true; } // CLOUD-DOTS-20261203
	ThumbCapture->CaptureScene();
	return true;
}

// SAVE-THUMB-20261125 (s47.save.AsyncThumb): the save picture without the wait. CaptureScene only queues the drawing; ReadPixels then
// flushed the render thread and waited for the GPU in the save's frame (the hitch at an autosave). Here the copy of the target into a
// readback is queued behind the drawing, the render thread asks each frame whether the GPU is done (never waiting), copies the rows out
// once it is, and the game thread makes the JPEG and keeps it as the last picture (the next save's). The engine's own async thumbnails
// (ObjectTools ReadbackThumbnailAsync) work the same way.
struct US47Flow::FThumbReadback
{
	TUniquePtr<FRHIGPUTextureReadback> Readback; // made, used and let go on the render thread
	TArray<FColor> Px;                            // the rows, written on the render thread before bDone
	std::atomic<bool> bPollInFlight{ false }, bDone{ false }, bFailed{ false };
	int32 CaseId = 0;
	double StartedAt = 0;
	int32 Polls = 0;
};

bool US47Flow::BeginThumbCapture()
{
	if (ThumbReadback.IsValid() || !FApp::CanEverRender()) return false;
	if (bThumbsClosed && CVarSaveThumbGuard.GetValueOnGameThread() != 0) return false; // REVIEW4-20261125: the engine is going down
	if (!AimThumbCapture() || !ThumbTarget) return false;
	FTextureRenderTargetResource* Res = ThumbTarget->GameThread_GetRenderTargetResource();
	if (!Res) return false;
	TSharedPtr<FThumbReadback, ESPMode::ThreadSafe> Rb = MakeShared<FThumbReadback, ESPMode::ThreadSafe>();
	Rb->CaseId = CaseId;
	Rb->StartedAt = FPlatformTime::Seconds();
	ThumbReadback = Rb;
	ENQUEUE_RENDER_COMMAND(S47ThumbReadbackCopy)([Rb, Res](FRHICommandListImmediate& RHICmdList)
	{
		FRHITexture* Tex = Res->GetRenderTargetTexture();
		if (!Tex) { Rb->bFailed.store(true); Rb->bDone.store(true); return; }
		Rb->Readback = MakeUnique<FRHIGPUTextureReadback>(TEXT("S47SaveThumb"));
		RHICmdList.Transition(FRHITransitionInfo(Tex, ERHIAccess::SRVMask, ERHIAccess::CopySrc));
		Rb->Readback->EnqueueCopy(RHICmdList, Tex, FResolveRect(0, 0, 192, 108));
		RHICmdList.Transition(FRHITransitionInfo(Tex, ERHIAccess::CopySrc, ERHIAccess::SRVMask));
	});
	return true;
}

void US47Flow::StepThumbReadback()
{
	if (!ThumbReadback.IsValid()) return;
	TSharedPtr<FThumbReadback, ESPMode::ThreadSafe> Rb = ThumbReadback;
	if (Rb->bDone.load())
	{
		ThumbReadback.Reset();
		const double Took = FPlatformTime::Seconds() - Rb->StartedAt;
		if (Rb->bFailed.load() || Rb->Px.Num() != 192 * 108)
		{
			UE_LOG(LogS47Flow, Display, TEXT("S47: save picture: the readback gave nothing (%.0f ms); the last picture stays"), Took * 1000.);
			return;
		}
		if (Rb->CaseId != CaseId || CaseId == 0) return; // another game by now: not its picture
		// REVIEW4-20261125 (s47.save.ThumbGuard): a picture taken in the frame since this one began is newer: it stays
		if (CVarSaveThumbGuard.GetValueOnGameThread() != 0 && LastThumbCase == Rb->CaseId && !LastThumb.IsEmpty() && Rb->StartedAt < LastThumbAt)
		{
			UE_LOG(LogS47Flow, Display, TEXT("S47: save picture: the readback (%.0f ms) is older than the picture taken since; dropped"), Took * 1000.);
			return;
		}
		for (FColor& C : Rb->Px) C.A = 255;
		const FString Url = S47Image::ToDataUrl(Rb->Px, 192, 108, true, 72);
		if (Url.IsEmpty()) return;
		LastThumb = Url; LastThumbCase = Rb->CaseId; LastThumbAt = Rb->StartedAt;
		UE_LOG(LogS47Flow, Display, TEXT("S47: save picture read back without a wait (%.0f ms, %d polls), for the next save"), Took * 1000., Rb->Polls);
		return;
	}
	if (FPlatformTime::Seconds() - Rb->StartedAt > ThumbReadbackGiveUp)
	{
		UE_LOG(LogS47Flow, Display, TEXT("S47: save picture: no readback after %.0f s, let go; the last picture stays"), ThumbReadbackGiveUp);
		DropThumbReadback();
		return;
	}
	// one poll at a time on the render thread; it returns at once when the GPU is not done (the next frame asks again)
	bool bExpected = false;
	if (!Rb->bPollInFlight.compare_exchange_strong(bExpected, true)) return;
	++Rb->Polls;
	ENQUEUE_RENDER_COMMAND(S47ThumbReadbackPoll)([Rb](FRHICommandListImmediate&)
	{
		if (Rb->bDone.load() || !Rb->Readback) { Rb->bPollInFlight.store(false); return; }
		if (!Rb->Readback->IsReady()) { Rb->bPollInFlight.store(false); return; }
		int32 Pitch = 0, Height = 0;
		const FColor* Src = static_cast<const FColor*>(Rb->Readback->Lock(Pitch, &Height));
		if (Src && Pitch >= 192 && Height >= 108)
		{
			Rb->Px.SetNumUninitialized(192 * 108);
			for (int32 Y = 0; Y < 108; ++Y) FMemory::Memcpy(Rb->Px.GetData() + Y * 192, Src + Y * Pitch, 192 * sizeof(FColor));
		}
		else Rb->bFailed.store(true);
		Rb->Readback->Unlock();
		Rb->Readback.Reset();
		Rb->bDone.store(true);
		Rb->bPollInFlight.store(false);
	});
}

void US47Flow::DropThumbReadback()
{
	if (!ThumbReadback.IsValid()) return;
	TSharedPtr<FThumbReadback, ESPMode::ThreadSafe> Rb = MoveTemp(ThumbReadback);
	ThumbReadback.Reset();
	if (!GIsRHIInitialized)
	{
		// REVIEW4-20261125 (s47.save.ThumbGuard): the RHI is down: never free the GPU readback now (left to the process's end)
		if (CVarSaveThumbGuard.GetValueOnGameThread() != 0) (void)Rb->Readback.Release();
		return;
	}
	ENQUEUE_RENDER_COMMAND(S47ThumbReadbackDrop)([Rb](FRHICommandListImmediate&) { Rb->Readback.Reset(); Rb->bDone.store(true); });
}

US47Flow::EThumbWay US47Flow::ThumbWay(bool bAsyncReadback, bool bCaptureWanted, bool bManual, bool bHave, bool bCovered, bool bBusy, double Age)
{
	// 0: exactly the old rule (ThumbCaptureNow: a capture in the frame, or the last picture)
	if (!bAsyncReadback) return bCaptureWanted ? EThumbWay::Now : EThumbWay::Reuse;
	// a manual save shows its own picture at once; the first save of a case has none to keep; under a menu nobody sees a frame held
	if (bManual || !bHave || bCovered) return bCaptureWanted ? EThumbWay::Now : EThumbWay::Reuse;
	if (bBusy) return EThumbWay::Reuse; // one on its way already: it is the next save's
	return bCaptureWanted || Age >= ThumbLaterEvery ? EThumbWay::Later : EThumbWay::Reuse;
}

bool US47Flow::ThumbReadbackSelfTest(TArray<FString>& Out)
{
	bool bOk = true;
	auto Check = [&](const TCHAR* Name, bool bPass)
	{
		Out.Add(bPass ? FString::Printf(TEXT("ok  save thumb: %s"), Name) : FString::Printf(TEXT("FAIL save thumb: %s"), Name));
		bOk &= bPass;
	};
	using W = EThumbWay;
	Check(TEXT("AsyncThumb 0: a wanted picture is captured in the frame, else the last one (as before)"),
		ThumbWay(false, true, false, true, false, false, 400.) == W::Now && ThumbWay(false, false, false, true, false, true, 400.) == W::Reuse
		&& ThumbWay(false, true, true, false, true, true, 0.) == W::Now);
	Check(TEXT("AsyncThumb 1: an autosave in play that wants one reads it back later, never in the frame"),
		ThumbWay(true, true, false, true, false, false, 10.) == W::Later);
	Check(TEXT("AsyncThumb 1: a manual save, the first picture and a save under a menu still capture in the frame"),
		ThumbWay(true, true, true, true, false, false, 1.) == W::Now && ThumbWay(true, true, false, false, false, false, 0.) == W::Now
		&& ThumbWay(true, true, false, true, true, false, 10.) == W::Now && ThumbWay(true, false, false, true, true, false, 400.) == W::Reuse);
	Check(TEXT("AsyncThumb 1: a minute-old picture is renewed off the frame; a younger one is kept"),
		ThumbWay(true, false, false, true, false, false, ThumbLaterEvery + 1.) == W::Later && ThumbWay(true, false, false, true, false, false, ThumbLaterEvery - 1.) == W::Reuse);
	Check(TEXT("AsyncThumb 1: one readback at a time (a save while one is on its way keeps the last picture)"),
		ThumbWay(true, true, false, true, false, true, 400.) == W::Reuse);
	return bOk;
}

FString US47Flow::PlaceName() const
{
	return PlaceName(M->Player ? M->Player->Pos : FVector::ZeroVector);
}

FString US47Flow::PlaceName(const FVector& P) const
{
	if (M->Midnight) return TEXT("Caliche Motor Service");
	// main.ts placeName: the place on a save's card
	const FString Area = M->Web ? M->Web->Area() : FString(TEXT("saro"));
	if (M->IsFreeform() && (Area == TEXT("saro") || Area == TEXT("road") || Area == TEXT("diner")))
	{
		if (UWorld* Scene = GameWorld(); S47CountyMap::IsCountyE(Scene))
		{
			ULevel* Live = Scene->PersistentLevel;
			static TWeakObjectPtr<ULevel> CachedLevel;
			static int32 CachedCount = 0;
			static TWeakObjectPtr<AActor> FarmBarn, FarmHouse;
			if (Live && (CachedLevel.Get() != Live || CachedCount != Live->Actors.Num()))
			{
				CachedLevel = Live; CachedCount = Live->Actors.Num();
				FarmBarn.Reset(); FarmHouse.Reset();
				for (AActor* A : Live->Actors)
				{
					if (!IsValid(A)) continue;
					if (A->ActorHasTag(TEXT("S47County.Farm.Barn"))) FarmBarn = A;
					if (A->ActorHasTag(TEXT("S47County.Farm.House"))) FarmHouse = A;
				}
			}
			const FVector PosUE = S47Three::ToUE(P);
			for (AActor* A : { FarmBarn.Get(), FarmHouse.Get() })
			{
				if (IsValid(A) && FVector::DistSquaredXY(PosUE, A->GetActorLocation()) <= FMath::Square(12000.))
					return TEXT("Alderete farm");
			}
		}
		else
		{
			const FVector Farm = P - S47FarmWorld::RoadToArea(Area, FVector::ZeroVector);
			if (S47FarmWorld::InRoadAccess(Farm.X, Farm.Z)) return TEXT("Alderete farm");
		}
	}
	if (Area == TEXT("saro") && M->Office && M->Office->Contains(P)) return TEXT("SARO Operations office");
	if (M->Substation && M->Substation->Ready() && (Area == TEXT("road") || Area == TEXT("diner")) && P.X >= 7878 && P.X <= 7902 && P.Z >= 519 && P.Z <= 546) return TEXT("Caliche Junction Substation");
	auto In = [&](const TCHAR* Path) { return M->Web && M->Web->Rect(Path).Contains(P.X, P.Z); };
	// (world.indoors, the town and the road's stops are the world's, not ported yet: the inside of the
	// hut by its bounds, the rest by the area's own name)
	if (Area == TEXT("station01")) return In(TEXT("world.site.hutBounds")) ? TEXT("STATION 01, field hut") : TEXT("STATION 01");
	if (Area == TEXT("road")) return TEXT("Highway south");
	if (Area == TEXT("room6")) return TEXT("Sierra Motor Court");
	if (Area == TEXT("diner"))
	{
		if (M->World && M->World->Indoors(P)) return TEXT("Mesa Diner");
		if (M->TownLayer && M->TownLayer->Town->InTown(P.X, P.Z)) return M->TownLayer->Town->PlaceAt(P.X, P.Z);
		for (const auto& Stop : S47RoadTerrain::ROAD_STOPS()) if (P.X - 8000 >= Stop.MinX && P.X - 8000 <= Stop.MaxX && P.Z >= Stop.MinZ && P.Z <= Stop.MaxZ) return Stop.Name;
		return TEXT("Mesa Diner, the lot");
	}
	if (Area == TEXT("roswell")) return TEXT("The old Roswell road");
	if (In(MOTEL_OFFICE)) return TEXT("Sierra Motor Court, office");
	if (OnRoad(P)) return TEXT("Service road");
	if (Outside(P) && P.Z > -5) return AtMotel(P) ? TEXT("Sierra Motor Court") : OnHighway(P) ? TEXT("The highway south") : TEXT("West lot");
	// (world.field.inField and placeAt, the antenna field: world/Field.ts, not ported yet)
	// grounds.onGround: the floor under the player is SARO's ground, below the floors
	if (M->Player && M->Player->FloorY < -0.3) return TEXT("SARO grounds");
	if (CheckpointName() == TEXT("residual")) return TEXT("Control room");
	if (In(TEXT("annex.zone.records")) || In(TEXT("annex.zone.recordsDoor"))) return TEXT("Records room");
	if (In(TEXT("annex.zone.corridor")) || In(TEXT("annex.zone.southDoor"))) return TEXT("South corridor");
	if (In(TEXT("room.bounds"))) return TEXT("Control room");
	if (In(TEXT("yard.zone.lab"))) return TEXT("Photo lab");
	if (In(TEXT("yard.zone.truckPad"))) return TEXT("Truck pad");
	return TEXT("Service yard");
}

// ---------- the case (story/Prologue.ts) ----------

FString US47Flow::CheckpointName() const
{
	if (M->IsFreeform()) return TEXT("freeform");
	// Where a save resumes. The prologue only has safe points at the start of the night and at
	// 02:13; inside a chapter the chapter's own state is the resume point.
	const AS47Story* S = M->Story;
	if (M->Evening && M->Evening->Opening()) return TEXT("evening");
	if (!S) return TEXT("start");
	if (S->bEveningTimeline && S->Phase() == ES47Phase::Shift) return TEXT("routine");
	return S->At(ES47Phase::Residual) ? TEXT("residual") : TEXT("start");
}

FString US47Flow::GameSaveBlock() const
{
	// Prologue.saveBlock: why the game cannot be saved right now, or empty when it can
	const AS47Story* S = M->Story;
	if (!S) return TEXT("There is no night running to save.");
	if (M->Evening && M->Evening->Opening()) return M->World && M->World->bBusy ? TEXT("Let the car finish parking first.") : FString();
	if (S->bEveningTimeline && S->Phase() == ES47Phase::Shift && !S->IsCinematic() && (S->BootT < 0 || S->Gt()-S->BootT > 2)) return FString();
	if (!S->At(ES47Phase::Residual)) return S->bEveningTimeline ? TEXT("The survey saves when the routine interval finishes at 00:13. The opening can be saved before the handover.") : TEXT("The night can be saved from 02:13, once the survey has been running for a while.");
	if (S->IsCinematic()) return TEXT("Not right now. Let the moment finish first.");
	if (S->At(ES47Phase::Ringing)) return TEXT("Not during the call and what follows it. The game saves again when the night moves on.");
	return FString();
}

S47J::FObj US47Flow::SnapshotCase() const
{
	// the case as it stands, for a save: null, as only the chapters kept one (ComposeCase went with them, STORY-OUT-20261123)
	return S47J::FObj();
}

// ---------- the notebook ----------

void US47Flow::OpenNotebook()
{
	// Prologue.openNotebook, with main.ts's map, kit and people; the case board from the journal at any time
	const AS47Story* S = M->Story;
	if (!S) return;
	TWeakObjectPtr<US47UI> UI = M->UI;
	TFunction<void()> OnBoard;
	if (M->Board.Open)
	{
		TWeakObjectPtr<US47Main> Main = M;
		OnBoard = [Main] { if (Main.IsValid() && Main->Board.Open) Main->Board.Open(FString(), FString()); };
	}
	// (game.openDoc: T. Vega's field book opens in a view of its own, story/fieldBook.ts)
	TWeakObjectPtr<US47Main> Mn = M;
	TArray<FS47Task> NotebookTasks = S->Tasks();
	if (!M->IsFreeform() && M->Substation) NotebookTasks.Append(M->Substation->FollowupTasks());
	M->UI->Notebook(NotebookTasks, S->Notes(), S->Docs(), [UI, Mn](const FS47Doc& Doc)
 {
  if (Mn.IsValid() && Mn->Phones && Mn->Phones->OpenDoc(Doc)) return;
  if (UI.IsValid() && Mn.IsValid() && Mn->Substation && Doc.Id == TEXT("EV_TRAFO_FOLLOWUP"))
  {
   const FS47Doc Filed = Mn->Substation->FiledFollowupDocument(true);
   UI->Document(Filed.Id.IsEmpty() ? Doc : Filed, [] {}); return;
  }
  if (UI.IsValid()) UI->Document(Doc, [] {});
 },
		M->IsFreeform() && M->Freeform ? FString::Printf(TEXT("SARO / Day %d / %s"), M->Freeform->Day(), *S47TonightNote::HourMinute(M->Freeform->Clock())) : S->ChapterTitle(), OnBoard, NotebookExtras());
}

FS47NbExtras US47Flow::NotebookExtras() const
{
	FS47NbExtras X;
	const bool Free = M->IsFreeform() && M->Freeform; X.bFreeform = Free;
	FS47MapView V = MapView();
	S47DreadHaunt::FillMap(M, V); // DREAD-SETS-20261202 (s47.dread.UiLie): once in week 4, a mark the player never made, for a while
	X.Map = V;
	X.MapDescription = V.bField ? S47FieldMap::Description(V) : S47AreaMap::Description(V);
	if (V.bField)
	{
		TWeakObjectPtr<US47Main> Mw = M;
		X.OnMapNote = [Mw](double Px, double Pz, double Within)
		{
			TArray<FS47MapNote> Notes;
			if (!Mw.IsValid() || !Mw->Freeform || !Mw->Freeform->Places) return Notes;
			Mw->Freeform->Places->ToggleMark(Px, Pz, Within);
			const TArray<FVector2D>& Kept = Mw->Freeform->Places->MapMarks();
			for (int32 I = 0; I < Kept.Num(); ++I) { FS47MapNote Note; Note.X = Kept[I].X; Note.Z = Kept[I].Y; Note.N = I + 1; Notes.Add(Note); }
			return Notes;
		};
	}
	if (!Free && S47AreaMap::LinesMeet(V)) X.MapNote = MEET_NOTE;
	X.Kit = KitItems();
	if (Free)
	{
		// PT-NOTEBOOK-20261109: WHO & WHAT in place of the empty People: Caliche's regulars as the player has met them, one plain line
		// each from what they have told (FS47Townsfolk::Cards), and only that someone is gone, never why. Freeform's spoiler limits.
		TArray<FS47PersonCard> Folk;
		if (M->Freeform->Townsfolk)
			for (const FS47Townsfolk::FCard& Cd : M->Freeform->Townsfolk->Cards())
			{
				FS47PersonCard P; P.Name = Cd.Name; P.Role = Cd.Role; P.Note = S47Script::LintText(Cd.Line).IsEmpty() ? Cd.Line : FString();
				if (S47Script::LintText(P.Name + TEXT(" / ") + P.Role).IsEmpty()) Folk.Add(P);
			}
		X.People = Folk;
		// MARGINALIA-20261109: WHO & WHAT's pencil, PEOPLE and THEM, from what has really happened (S47Marginalia; nothing new is saved)
		if (M->Story) S47Marginalia::Fill(S47Marginalia::FactsOf(*M->Freeform, M->Story->Docs()), X.Scribbles);
		// NPC-TALK-C-20261124: KNOWLEDGE > TALKS, every talk in pencil, newest first (S47NpcPanel::TalkLog, saved with FS47Townsfolk)
		X.Talks = S47NpcPanel::TalkLog();
		// EVIDENCE-DOSSIER-20261113: THEM's files of the unknown as they stand now (S47Dossier): always in the pocket, never a trip to a PC
		const TArray<S47Dossier::FFile> UnknownFiles = M->Freeform->Unknowns.Files();
		for (const S47Dossier::FFile& UnknownFile : UnknownFiles)
		{
			FS47NbUnknown Sheet; Sheet.Title = UnknownFile.Title; Sheet.Stage = UnknownFile.Stage; Sheet.Next = UnknownFile.Next; Sheet.Gave = UnknownFile.Gave; // LOOP-DOSSIER-GIVES-20261113
			for (const S47Dossier::FBox& Slot : UnknownFile.Boxes) { Sheet.Boxes.Add({ Slot.Label, Slot.How, Slot.Note, Slot.bFilled }); Sheet.Boxes.Last().Struck = Slot.Struck; } // (slice 2: the struck pencil)
			// slice 3: the player's name, FILED, what is filed in it as one, the sketches per stage reached
			Sheet.Name = UnknownFile.Name; Sheet.bFiled = UnknownFile.bFiled; Sheet.StageN = int32(M->Freeform->Unknowns.StageOfFile(UnknownFile.Number));
			Sheet.Build = int32(S47Dossier::SketchOf(UnknownFile)); Sheet.Prints = S47Dossier::PrintsOf(UnknownFile); Sheet.Hours = UnknownFile.Hours;
			Sheet.Merged = S47Dossier::MergedLine(UnknownFile.Merged);
			X.Unknowns.Add(Sheet);
		}
		// EVIDENCE-DOSSIER slice 2: the pairs a find showed to be one thing, side by side, never merged: where their boxes agree
		for (const FIntPoint& Pair : M->Freeform->Unknowns.Beside())
		{
			// slice 3: by number (a number filed in another as one is not in the list)
			const S47Dossier::FFile* LeftAt = UnknownFiles.FindByPredicate([&Pair](const S47Dossier::FFile& Each) { return Each.Number == Pair.X; });
			const S47Dossier::FFile* RightAt = UnknownFiles.FindByPredicate([&Pair](const S47Dossier::FFile& Each) { return Each.Number == Pair.Y; });
			if (!LeftAt || !RightAt) continue;
			const S47Dossier::FFile& LeftFile = *LeftAt; const S47Dossier::FFile& RightFile = *RightAt;
			FS47NbUnknownPair Two; Two.Left = LeftFile.Named; Two.Right = RightFile.Named; Two.Said = S47Dossier::BesideWords(LeftFile, RightFile); Two.Marks = S47Dossier::Agreement(LeftFile, RightFile);
			for (int32 BoxAt = 0; BoxAt < LeftFile.Boxes.Num() && BoxAt < RightFile.Boxes.Num(); ++BoxAt) { Two.Labels.Add(LeftFile.Boxes[BoxAt].Label); Two.LeftFilled.Add(LeftFile.Boxes[BoxAt].bFilled); Two.RightFilled.Add(RightFile.Boxes[BoxAt].bFilled); }
			X.UnknownPairs.Add(Two);
		}
		// NOTEBOOK-20261118: WHAT, on THEM's page: the close-encounter kinds the player's own field records are classified as, and the
		// places the night log has something seen or heard at. Only what is kept already; nothing new is saved.
		if (M->Story)
		{
			TArray<S47Marginalia::FRecordMet> Records;
			for (const FS47Doc& D : M->Story->Docs())
				if (D.Id.StartsWith(TEXT("freeform-"), ESearchCase::CaseSensitive) && M->Freeform->HasFinding(D.Id.Mid(9)))
					Records.Add({ D.Id.Mid(9), S47Marginalia::NightOfStamp(D.Stamp) });
			X.What = S47Marginalia::KindsMet(Records);
		}
		if (M->Freeform->NightLog)
		{
			TArray<S47Marginalia::FPlaceMet> Places;
			for (const FS47NightLog::FEvent& E : M->Freeform->NightLog->Events()) if (!E.bHearsay) Places.Add({ E.Place, FS47FreeformSession::NightOf(E.Clock) }); // only where the player met it, not what callers said
			X.What.Append(S47Marginalia::PlacesMet(Places));
		}
		// PT-NOTEBOOK-20261109: DOCUMENTS is the papers only, as the tray by the pinboard has them: the field records are Knowledge's
		if (M->Freeform->PinBoard) X.Papers = M->Freeform->PinBoard->Papers();
		// D48-20261110 (D46-19): the EVENTS page: what the player has met, by date, time, place and kind, and a way to log one by hand
		if (M->Freeform->NightLog)
		{
			TWeakObjectPtr<US47Main> Mw = M;
			const auto Gather = [Mw]() -> TArray<FS47NbEvent>
			{
				TArray<FS47NbEvent> Got;
				if (!Mw.IsValid() || !Mw->Freeform || !Mw->Freeform->NightLog) return Got;
				for (const FS47NightLog::FEvent& E : Mw->Freeform->NightLog->Events()) { FS47NbEvent N; N.When = E.When; N.Place = E.Place; N.Kind = E.Kind; N.Text = E.Text; N.bOwn = E.bOwn; Got.Add(N); }
				return Got;
			};
			X.bEvents = true; X.Events = Gather(); X.GetEvents = Gather;
			X.EventKinds = FS47NightLog::EventKinds(); X.EventPhrases = FS47NightLog::EventPhrases();
			X.EventPlace = M->Freeform->NightLog->PlaceNow(); X.EventNow = S47TonightNote::HourMinute(M->Freeform->Clock());
			X.OnLogEvent = [Mw](int32 Kind, int32 Phrase) { return Mw.IsValid() && Mw->Freeform && Mw->Freeform->NightLog && Mw->Freeform->NightLog->LogOwn(Kind, Phrase); };
			// NOTEBOOK-NOW-20261122 (A16 b): the scares the night log has met so far, for the margin's pencil (S47NbUnease::Make draws those
			// of tonight and last night): only what the player met, not hearsay, not the player's own entries
			for (const FS47NightLog::FEvent& E : M->Freeform->NightLog->Events())
				if (!E.bOwn && !E.bHearsay && E.Clock <= M->Freeform->Clock())
					if (const FString Kind = S47NbUnease::ScareKind(E.Kind, E.Text); !Kind.IsEmpty()) X.Scares.Add({ FS47FreeformSession::NightOf(E.Clock), E.Clock, Kind });
		}
		// NOTEBOOK-NOW-20261122 (A16 b): the week the book has worn to, tonight's night, and the game's seed for where its stains fall
		X.UneaseDay = M->Freeform->Day();
		X.UneaseNight = FS47FreeformSession::NightOf(M->Freeform->Clock());
		X.UneaseSeed = uint32(M->Freeform->Seed());
		// N-73 (s47.body.Nosebleed): the nights the nose bled again (the field records' own keys, so a Continue has them)
		if (S47Nosebleed::On())
			for (const TPair<FString, int32>& K : M->Freeform->FindingDayMap())
				if (S47Nosebleed::IsKey(K.Key) && S47Nosebleed::ClockOf(K.Key) >= 0.) X.BleedNights.AddUnique(FS47FreeformSession::NightOf(S47Nosebleed::ClockOf(K.Key)));
	}
	else X.People = PeopleItems();
	US47Flow* Self = const_cast<US47Flow*>(this);
	X.HintLevel = [Self](const FString& Id) { return Self->JournalHintLevel(Id); };
	X.RevealHint = [Self](const FString& Id) { return Self->RevealJournalHint(Id); };
	X.EntryRead = [Self](const FString& Id) { return Self->JournalEntryRead(Id); };
	X.MarkRead = [Self](const FString& Id) { Self->MarkJournalEntryRead(Id); };
	X.GuideEntries.Add({ TEXT("guide:records"), TEXT("Notebook and retained records"), TEXT("Now lists work already assigned. Knowledge holds retained evidence, notes and known people. Documents keeps the original papers and the Album the photographs. Kit lists equipment and supplies. The map records known places.\n\nAn observation is not a conclusion. Keep its original record, compare it with a control, and use the case board when the evidence supports a connection. Opening this notebook does not complete work or reveal hints.\n\nQ/E or LB/RB: main tabs. Comma or LS click: sections. Arrows or D-pad: entries. Enter or A: the printed action. F2 or RS click on Now: pin the chosen work, or unpin it. F1, or Y on Now while there is no case board: reveal the next optional hint.") });
	if (Free)
	{
		const auto F = M->Freeform;
		static const TCHAR* Stages[] = { TEXT("Assigned"), TEXT("Pointed"), TEXT("Recording"), TEXT("Chart waiting"), TEXT("Original collected"), TEXT("Registered"), TEXT("Packet collected"), TEXT("Filed") };
		for (int32 I = 0; I < F->Jobs().Num(); ++I)
		{
			const auto& J = F->Jobs()[I];
			FS47NbWorkItem W;
			W.Id = J.Id + TEXT("/") + FString::FromInt(int32(J.Stage));
			W.bCard = true; // PT-NOTEBOOK-20261109: folded under NOW's one line for the job cards
			W.Title = J.Id + TEXT(" / ") + FS47Observing::Runs()[FMath::Clamp(J.Source, 0, 3)].Source; W.bCanFollow = true; W.bEarlier = J.Day < F->Day() || J.Stage == FS47FreeformSession::EJobStage::Filed; W.bFollowed = I == F->SelectedJob() && !F->ServiceGuideFocused();
			W.Status = FString(W.bFollowed ? TEXT("Following / ") : TEXT("")) + Stages[FMath::Clamp(int32(J.Stage), 0, 7)];
			W.NextAction = W.bFollowed ? F->NextAction() : F->JobNextAction(J); W.Location = F->JobLocation(J);
			W.bDone = J.Stage == FS47FreeformSession::EJobStage::Filed;
			if (W.bDone) { W.Status = TEXT("Complete / retained"); W.NextAction = TEXT("Result already registered. Select open work at OPS."); }
			if (!W.bDone)
			{
				FString Why;
				switch (J.Stage)
				{
				case FS47FreeformSession::EJobStage::New: Why = FS47FreeformSession::FindOnReceiver() ? TEXT("Aim the antenna array at TRACKING (right PC), then find the source on the receiver's ACQUIRE sky chart before tuning.") : TEXT("Find the source by ear at TRACKING (right PC) and point the array; then ACQUIRE it on the receiver's sky chart, then tune."); break; // TRACK-REQUIRED-20261124
				case FS47FreeformSession::EJobStage::Pointed: Why = TEXT("ACQUIRE the source on the receiver's sky chart, then match frequency, gain and bandwidth to this work card. Start when reception reaches 100%."); break; // TRACK-REQUIRED-20261124
				case FS47FreeformSession::EJobStage::Integrating: Why = TEXT("The recording keeps valid seconds. Automatic reference scans move the dishes between samples; wait for them to settle."); break;
				case FS47FreeformSession::EJobStage::Chart: Why = TEXT("The measurement is finished. Collect its paper original before registering the result."); break;
				case FS47FreeformSession::EJobStage::Recorded: Why = FS47FreeformSession::PlainAnomaly(J) ? (J.bAudioReviewed ? TEXT("The take is checked on tape. Confirm the anomaly at OPS; the packet prints for the binder.") : FS47FreeformSession::RetainWaits(J) ? TEXT("The take is on tape. Retain it on the receiver's RECORD tab; its 8-second station reference records with it.") : TEXT("The take is retained. At the reel deck play it and its reference, mark the extra ticks, then press RETAIN.")) : J.bAnomaly ? TEXT("The original is already retained. Complete the independent comparison requested by this work order.") : TEXT("The original is already retained. A routine result needs no comparison; register it for payment."); break;
				case FS47FreeformSession::EJobStage::Registered: Why = TEXT("Registration is complete. Collect the labeled paper packet before filing it."); break;
				default: Why = TEXT("The packet is already collected. Place it in the records-room binder to finish this order."); break;
				}
				// ENTRANCE-USABLE-20261204 (critic d255: DO THIS NOW said "Control room." while the card's hint sent the player to TRACKING
				// and its place read "TRACKING / right PC"): before the first shift's first card is accepted, a new card's hint and place are
				// the step the slip and the HUD give, OPS in the control room; TRACKING comes after it. s47.ff.SlipSteady 0: as before.
				static IConsoleVariable* const SlipSteadyCv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.ff.SlipSteady"));
				if (F->TutorialStep() == 1 && J.Stage == FS47FreeformSession::EJobStage::New && (!SlipSteadyCv || SlipSteadyCv->GetInt() != 0))
				{
					W.Location = TEXT("CONTROL ROOM (the door marked CONTROL) / OPS (corner PC)"); // CONTROL-DOOR-20261204
					Why = TEXT("Accept the job at OPS first: the corner PC in the control room, through the door marked CONTROL (the Operations office is another room), DAILY WORK. TRACKING (right PC) comes after that.");
				}
				W.Hints = { Why, TEXT("Find this station: ") + W.Location, W.NextAction };
			}
			if (I == F->SelectedJob()) X.WorkItems.Insert(W, 0); else X.WorkItems.Add(W);
		}
		// Keep the followed order first, then unfinished work before completed records.
		if (X.WorkItems.Num() > 1)
		{
			TArray<FS47NbWorkItem> Ordered; Ordered.Add(X.WorkItems[0]);
			for (int32 I = 1; I < X.WorkItems.Num(); ++I) if (!X.WorkItems[I].bDone) Ordered.Add(X.WorkItems[I]);
			for (int32 I = 1; I < X.WorkItems.Num(); ++I) if (X.WorkItems[I].bDone) Ordered.Add(X.WorkItems[I]);
			X.WorkItems = MoveTemp(Ordered);
		}
		for (int32 Line = 0; Line < FS47FreeformCases::CaseCount; ++Line)
		{
			const int32 Test = F->PlannedFieldTest(Line);
			// CASES-OPS-20261109: every open case has its own entry on Now, its step from FS47FreeformSession::CaseStep
			if (Test < 0 && F->FocusedFieldCase() != Line)
			{
				const FS47FreeformSession::FCaseStep Step = F->CaseStep(Line);
				if (Step.Step == FS47FreeformSession::ECaseStep::Closed) continue;
				static const TCHAR* StepNames[] = { TEXT("Closed"), TEXT("Choose a test"), TEXT("Test planned"), TEXT("Conclude"), TEXT("File an assessment"), TEXT("Reply due") };
				FS47NbWorkItem W; W.Id = FString::Printf(TEXT("case/%d/%d"), Line, int32(Step.Step));
				W.Title = FString(TEXT("Case / ")) + FS47FreeformCases::Def(Line).Title;
				W.Status = FString::Printf(TEXT("%s / %d of 3 explanations left"), StepNames[FMath::Clamp(int32(Step.Step), 0, int32(UE_ARRAY_COUNT(StepNames)) - 1)], F->CaseFile().Remaining(Line));
				// TELEX-20261109: a reply, due or in, is the telex's in the control room
				W.NextAction = Step.Next; W.Location = Step.Step == FS47FreeformSession::ECaseStep::RunPlan ? TEXT("OPS / DAILY WORK") : Step.Next.StartsWith(TEXT("TELEX")) ? TEXT("CONTROL ROOM / TELEX") : TEXT("OPS / CASE BOARD");
				W.Hints = { TEXT("A case is closed by your own retained tests or by an assessment you file. The case board shows what each test predicts."), W.NextAction };
				X.WorkItems.Add(W);
				continue;
			}
			FS47NbWorkItem W; W.Id = FString::Printf(TEXT("field-plan/%d"), Line);
			W.Title = Test >= 0 ? FString(TEXT("Field test / ")) + FS47FreeformCases::Def(Line).Tests[Test].Name : FString(TEXT("Review / ")) + FS47FreeformCases::Def(Line).Title; W.bCanFollow = true; W.bFollowed = F->FocusedFieldCase() == Line;
			W.Status = W.bFollowed ? TEXT("Following / field plan retained") : TEXT("Field plan retained");
			W.NextAction = F->FieldNextAction(Line); W.Location = TEXT("SARO / field control");
			W.Hints = { TEXT("A field plan remains available while you work on a normal observation."), W.NextAction };
			if (W.bFollowed) X.WorkItems.Insert(W, 0); else X.WorkItems.Add(W);
		}
		if (F->Field && F->Field->ArrayWear().bActive)
			if (const auto* Next = F->Field->ArrayWear().NextBranch())
			{
				// D45-20261110: the live count (ArrayUpCount), the branches mended, what this one brings back, and its junction inked on the map
				const int32 Up = F->ArrayUpCount();
				const FString Missing = F->Field->BranchNeeds(*Next);
				FS47NbWorkItem W; W.Id = TEXT("array/") + FString(Next->Id); W.Title = FString::Printf(TEXT("Restore the array / %d of 27, branches %d of %d"), Up, F->Field->ArrayWear().Restored.Num(), FS47ArrayWear::Branches().Num()); W.Status = TEXT("Station goal");
				W.NextAction = FString::Printf(TEXT("%s (+%d antennas): %s %s"), Next->Title, Next->Dishes.Num(), Next->Fault, Missing.IsEmpty() ? TEXT("You have what it needs.") : *(TEXT("Needs ") + Missing + TEXT(".")));
				W.Location = FString::Printf(TEXT("%s junction, beside antenna %s. Marked on your map."), Next->Title, Next->Junction);
				W.Hints = { FString::Printf(TEXT("The junction beside %s is inked on your map, and its fault lamp is lit out there."), Next->Junction), W.NextAction };
				X.WorkItems.Add(W);
			}
		if (F->ActiveServiceGuide() > 0)
		{
			FS47NbWorkItem W; W.Id = TEXT("service/") + FString::FromInt(F->ActiveServiceGuide()); W.Title = (F->Field ? F->Field->ServiceDishId() : FString(TEXT("Array"))) + TEXT(" service work order");
			W.bDone = F->ActiveServiceGuide() == 2; W.bFollowed = F->ServiceGuideFocused(); W.Status = W.bDone ? TEXT("Archived") : W.bFollowed ? TEXT("Following / service") : TEXT("Open");
			W.NextAction = F->ServiceObjective(); W.Location = TEXT("ARRAY / left PC / local service box / ") + (F->Field ? F->Field->ServiceDishId() : FString(TEXT("named service antenna")));
			if (!W.bDone) W.Hints = { TEXT("Start with the current service work order, then inspect the named physical panel."), TEXT("Supply parcels must be delivered at GARAGE RECEIVING before their parts become usable stock."), W.NextAction };
			if (W.bFollowed) X.WorkItems.Insert(W, 0); else X.WorkItems.Add(W);
		}
		if (F->Director) for (const auto& Claim : F->Director->PhotoClaims())
		{
			// Camera guidance is independent of work/service focus and documentation payment.
			if (Claim.ControlPlannedAt >= 0)
			{
				FS47NbWorkItem W; W.Id = TEXT("photo-return/") + Claim.Id; W.Title = TEXT("Return photograph / ") + Claim.Title;
				W.bDone = !Claim.ControlPhotoId.IsEmpty(); W.bEarlier = W.bDone;
				const FS47AlbumShot* Original = M->Night && M->Night->Album ? M->Night->Album->Shots().FindByPredicate([&](const auto& P){return P.Id == Claim.ControlOriginalId;}) : nullptr;
				const bool Available = Original && !Original->bUnavailable && !Original->Url.IsEmpty() && Original->IsDeveloped() && Original->Pose.IsSet() && Original->Pose->Valid();
				const bool Selected = !W.bDone && F->Director->PhotoControlFocusId() == Claim.Id;
				W.bCanFollow = !W.bDone && Available && F->CanRegisterPhotoEvidence();
				W.Status = W.bDone ? TEXT("Comparison retained / no further payment") : !Available ? TEXT("Reference unavailable / plan retained") : Selected ? TEXT("Camera return guide / selected") : TEXT("Camera return plan retained");
				W.NextAction = W.bDone ? TEXT("Both originals and the comparison remain in OPS / PHOTOGRAPHS.") : F->Director->PhotoControlHint(Claim.Id);
				W.Location = W.bDone || !Available ? TEXT("OPS / corner PC / PHOTOGRAPHS") : TEXT("SARO / original viewpoint; directions from S-03 above");
				if (!W.bDone && Available && M->Night && M->Night->Album)
				{
					bool Exposed=false,Developed=false;
					for (const auto& P : M->Night->Album->Shots()) if (!P.bUnavailable && !P.Url.IsEmpty() && P.Targets.ContainsByPredicate([&](const auto& T){return T.Key == TEXT("freeform-control:") + Claim.Id;})) { Exposed=true; Developed |= P.IsDeveloped(); }
					if (Developed) { W.NextAction=TEXT("OPS / PHOTOGRAPHS: compare the two developed originals and retain the comparison; no extra payment."); W.Location=TEXT("OPS / corner PC"); }
					else if (Exposed) { W.NextAction=TEXT("PHOTO LAB: develop, fix and collect the separate return photograph, then compare at OPS."); W.Location=TEXT("PHOTO LAB / wet bench"); }
					else if (Selected) { bool Ready=false; W.NextAction=F->Director->PhotoControlFieldHint(Ready)+TEXT("\n")+W.NextAction; }
				}
				if (!W.bDone && Available && !Selected && !W.bCanFollow) W.NextAction += TEXT("\nSelect this camera return guide at the powered OPS workstation.");
				X.WorkItems.Add(W);
			}
			if (Claim.bPaid) continue;
			FS47NbWorkItem W; W.Id = TEXT("photo/") + Claim.Id; W.Title = TEXT("Photo documentation / ") + Claim.Title;
			const FS47AlbumShot* Photo = M->Night && M->Night->Album ? M->Night->Album->Shots().FindByPredicate([&Claim](const FS47AlbumShot& P) { return P.Id == Claim.PhotoId; }) : nullptr;
			const bool Developed = Photo && Photo->IsDeveloped();
			W.Status = Developed ? (S47PhotoOwn::PayAtOps() ? TEXT("Developed original / filed for pay") : TEXT("Developed original / awaiting registration")) : TEXT("Exposed original / needs developing");
			if (S47PhotoOwn::PayAtOps()) W.NextAction = Developed ? FString::Printf(TEXT("OPS PC: File the developed original for pay, $%d field allowance, under PHOTOGRAPHS. The image remains in the Album."), Claim.Reward) // PAY-AT-OPS-20261127
				: TEXT("PHOTO LAB: Develop the original at the wet bench, then file it for pay at the OPS PC.");
			else W.NextAction = Developed ? FString::Printf(TEXT("OPS: Register the developed original for $%d field allowance. The image remains in the Album."), Claim.Reward) : TEXT("PHOTO LAB: Develop, fix and collect the original at the wet bench before registering it at OPS.");
			W.Location = Developed ? TEXT("OPS / corner PC") : TEXT("PHOTO LAB / wet bench"); X.WorkItems.Add(W);
		}
		// LOOP-R7B-20261116: OPS's "Wait until <source> is up" from the notebook (its own line on NOW; Enter asks, as OPS does)
		if (const FString Wait = F->FieldWaitLabel(false); !Wait.IsEmpty())
		{
			FS47NbWorkItem W; W.Id = TEXT("wait/card"); W.Title = Wait; W.bCanFollow = true; W.Location = TEXT("Anywhere you can stop");
			const FString Why = F->FieldWaitBlock();
			W.Status = Why.IsEmpty() ? TEXT("Ready") : Why;
			W.NextAction = Why.IsEmpty() ? TEXT("Wait here until the card's source is up. The same rules as at OPS: anything close by wakes you, and a danger or something under way refuses it.") : Why;
			X.WorkItems.Add(W);
		}
		// PT-NOTEBOOK-20261109: NOW is the pause menu's note at full length (S47TonightNote::Gather with no limit), in the same words:
		// the next step, by the clock, to do, also open, done tonight. The work items stay for a line's details, hints and FOLLOW; the
		// job cards fold under one line, and work with no line of its own on the note is a line under ALSO OPEN.
		if (M->Story)
		{
			const S47TonightNote::FNote Note = S47TonightNote::Gather(S47FlowNotebook::TonightIn(M, M->Story->Tasks(), FString(), -1), true);
			const auto FindItem = [&X](const FString& Prefix)
			{
				const FS47NbWorkItem* W = X.WorkItems.FindByPredicate([&Prefix](const FS47NbWorkItem& I) { return I.Id.StartsWith(Prefix); });
				return W ? W->Id : FString();
			};
			const FString Objective = F->HudObjective();
			const auto ItemFor = [&](const FString& Source) -> FString
			{
				if (Source.IsEmpty()) return FString();
				for (int32 Line = 0; Line < FS47FreeformCases::CaseCount; ++Line)
					if (const FString Step = F->CaseStep(Line).Task; !Step.IsEmpty() && Step == Source)
					{
						const FString Plan = FindItem(FString::Printf(TEXT("field-plan/%d"), Line));
						return Plan.IsEmpty() ? FindItem(FString::Printf(TEXT("case/%d/"), Line)) : Plan;
					}
				if (Source == F->StationGoalLine()) return FindItem(TEXT("array/"));
				if (F->ActiveServiceGuide() > 0 && Source == F->ServiceObjective()) return FindItem(TEXT("service/"));
				if (F->Director) { bool bReady = false; if (Source == F->Director->PhotoControlFieldHint(bReady)) return FindItem(TEXT("photo-return/") + F->Director->PhotoControlFocusId()); }
				if (Source == Objective) { const FS47NbWorkItem* W = X.WorkItems.FindByPredicate([](const FS47NbWorkItem& I) { return I.bFollowed; }); return W ? W->Id : FString(); }
				return FString();
			};
			using S47TonightNote::EMark;
			TSet<FString> Used;
			const auto Add = [&](const FString& Group, const S47TonightNote::FLine& L)
			{
				// REVIEW-20261113: built by S47TonightNote::NowLine (its Item and bDone once sat behind a comment and were never set)
				const FS47NbNowLine N = S47TonightNote::NowLine(Group, L, L.Key == TEXT("matter:station") ? FindItem(TEXT("array/")) : ItemFor(L.Source));
				if (!N.Item.IsEmpty()) Used.Add(N.Item);
				X.Now.Add(N);
			};
			// TASKS-TEN-20261113 (changes 6 and 9): the next step (the red arrow), then tonight's WORK, FOLLOW-UP and YOUR OWN TIME (as the
			// pause menu's card has them, in full), DONE TONIGHT struck through, and the second section, OPEN MATTERS: Cases, Station, Post,
			// Unknowns, Ward, no ticks, until each is closed.
			for (const S47TonightNote::FLine& L : Note.Lines) if (L.Mark == EMark::Next) Add(TEXT("next"), L);
			static const TCHAR* const Kinds[] = { TEXT("work"), TEXT("follow"), TEXT("own") };
			for (uint8 K = 0; K < 3; ++K)
			{
				for (const S47TonightNote::FLine& L : Note.Lines) if (L.Mark == EMark::Open && L.Kind == K) Add(Kinds[K], L);
				if (K != 2) continue;
				// work with no line of its own on the note (a photograph to register, a return guide): his own time
				for (const FS47NbWorkItem& W : X.WorkItems)
				{
					if (W.bCard || W.bDone || W.bEarlier || Used.Contains(W.Id) || W.Id.StartsWith(TEXT("case/")) || W.Id.StartsWith(TEXT("array/")) || W.Id.StartsWith(TEXT("service/")) || W.Id.StartsWith(TEXT("field-plan/"))) continue;
					if (!S47Script::LintText(W.Title).IsEmpty()) continue;
					FS47NbNowLine N; N.Group = Kinds[K]; N.Rank = 2; N.Text = N.What = W.Title; N.Why = W.NextAction; N.Item = N.Key = W.Id; N.Tag = TEXT("STATION / until 08:00 / allowance"); X.Now.Add(N);
				}
				// PLAYTEST-D74-20261115 (Tom: «Hvor er logger?»): once the logger is authorized and until its first issue, where it is had.
				if (M->Freeform->Field && M->Freeform->Field->LoggerAccess() && !M->Freeform->Field->FieldLogger().bLoanIssued)
				{
					FS47NbNowLine N; N.Group = Kinds[K]; N.Rank = 2; N.Text = N.What = S47Holdings::LoggerIssueLine(); N.Why = S47Holdings::LoggerIssueWhy();
					N.Key = TEXT("logger:issue"); N.Tag = TEXT("EAST WING / CALIBRATION / REPAIR"); X.Now.Add(N);
				}
			}
			for (const S47TonightNote::FLine& L : Note.Lines) if (L.Mark == EMark::Done) Add(TEXT("done"), L);
			for (const S47TonightNote::FLine& L : Note.Matters) Add(TEXT("matter:") + L.Matter, L);
			X.NowClock = Note.Clock;
			X.bNow = true;
			// N1110 (N1110-9): the three goals over the list: tonight (the note's next step, else the first thing open), this week (the
			// weekly sheet) and the bigger question (the open case), from what NOW already has (S47GoalLine.h)
			{
				S47GoalLine::FIn Goal;
				const S47TonightNote::FLine* Step = Note.Lines.FindByPredicate([](const S47TonightNote::FLine& L) { return L.Mark == EMark::Next; });
				if (!Step) Step = Note.Lines.FindByPredicate([](const S47TonightNote::FLine& L) { return L.Mark == EMark::Open; });
				if (Step) Goal.Next = S47TonightNote::LineText(*Step);
				if (F->RulesLive())
				{
					Goal.ReviewDay = F->NextReviewDay();
					Goal.SheetSoFar = F->ReviewPowerNow() + FS47FreeformSession::ReviewFuel + F->WeekCosts((F->NextReviewDay() - 1) / 7).Total() + F->Arrears();
					Goal.AllowanceLeft = F->SideLeftThisWeek();
				}
				int32 Open = F->UrgentCase();
				for (int32 C = 0; Open < 0 && C < FS47FreeformCases::CaseCount; ++C)
					if (const FS47FreeformCases::FCase* K = F->CaseFile().Get(C); K && K->bOpen && !K->bConcluded) Open = C;
				if (Open >= 0) { Goal.CaseTitle = FS47FreeformCases::Def(Open).Title; Goal.CaseQuestion = F->CaseFile().QuestionText(Open); }
				// TASKS-TEN-20261113 (change 5): of the three goal lines only the week's stays over NOW (tonight's is the arrow below, the
				// question is the case's open matter)
				const S47GoalLine::FGoals Made = S47GoalLine::Make(Goal);
				X.Goals.Reset();
				if (!Made.Week.IsEmpty()) X.Goals.Add(Made.Week);
			}
			// D45-20261110: a line NOW has not shown before is NEW, and the notebook opens on NOW for it (SS47Notebook, which counts it
			// seen once shown). A game just begun or loaded counts what it has at first as seen, so that only what comes after is new.
			{
				S47TonightNote::FSeen& Shown = S47TonightNote::Seen();
				const uint64 GameId = (uint64(uint32(CaseId)) << 32) | uint32(F->Seed());
				const bool bFresh = !Shown.bBegun || Shown.Game != GameId;
				if (bFresh) { Shown.Keys.Reset(); Shown.Game = GameId; Shown.bBegun = true; }
				// NOTEBOOK-R2-20261119: and its EVENTS lines (their NEW stamp and the tabs' red count: session only, nothing saved)
				if (bFresh) for (const FS47NbEvent& E : X.Events) Shown.Keys.Add(SS47Notebook::EventKey(E));
				for (FS47NbNowLine& N : X.Now)
				{
					if (N.Key.IsEmpty() || N.bDone) continue;
					if (bFresh) Shown.Keys.Add(N.Key); else N.bNew = !Shown.Keys.Contains(N.Key);
				}
			}
			// NOTEBOOK-20261118 (Tom: NOW as good as TONIGHT): SEEN AND HEARD TONIGHT, what the player has already met tonight (the night
			// log's events, not what callers said), after the open matters; never NEW (added after the count of what is new), never ticked or pinned
			if (F->NightLog)
			{
				TArray<S47TonightNote::FMet> Met;
				for (const FS47NightLog::FEvent& E : F->NightLog->Events()) if (!E.bHearsay) Met.Add({ E.Clock, E.Place, E.Text, E.bOwn }); // a caller's word is not met
				const TArray<FS47NbNowLine> Seen = S47TonightNote::MetTonight(Met, F->Clock());
				X.Now.Append(Seen); // last, after the open matters: the rows before keep their places (the chosen row stays chosen)
			}
			// TASKS-TEN-20261113 (change 5): the field guide no longer opens on a third copy of tonight's list ("Tonight's list"): NOW is the list
		}
		// TASKS-TEN-20261113 (change 10): a NOW row pinned or unpinned
		X.OnPin = [Self](const FString& Key, const FString& Row) { if (Self->M && Self->M->Freeform) Self->M->Freeform->PinRow(Key, Row); };
		X.OnFollow = [Self](const FString& Id)
		{
			if (!Self->M || !Self->M->Freeform) return;
			const auto F = Self->M->Freeform;
			if (Id.StartsWith(TEXT("wait/"))) { F->OpenFieldWait(false); return; } // LOOP-R7B-20261116
			if (Id.StartsWith(TEXT("photo-return/"))) { if (F->Director) F->Director->FollowPhotoControl(Id.Mid(13)); Self->OpenNotebook(); return; }
			if (Id.StartsWith(TEXT("field-plan/"))) { F->FocusFieldCase(FCString::Atoi(*Id.Mid(11))); Self->OpenNotebook(); return; }
			for (int32 I = 0; I < F->Jobs().Num(); ++I) if (Id.StartsWith(F->Jobs()[I].Id + TEXT("/"))) { F->SelectJob(I); break; }
			Self->OpenNotebook();
		};
		X.GuideEntries.Add({ TEXT("guide:observation"), TEXT("An observing shift"), TEXT("OPS assigns work and registers retained results. TRACKING (right PC) points the array; requested coordinates and actual encoders must agree. The receiver tunes frequency, gain and bandwidth and records the signal. Wait for the recording to finish, then collect its original at the printer.\n\nRoutine results return to OPS for payment. If the work order asks for comparison, retain the original and complete the requested control or measurement first. The reel deck compares recorded material; a live signal alone is not a completed review. Register the reviewed packet at OPS, collect it from the printer and file it in the archive binder.") });
		if (HaveCamera && HaveCamera()) X.GuideEntries.Add({ TEXT("guide:photography"), TEXT("Field photography"), FString::Printf(TEXT("%s raises the physical field camera; %s takes a photograph while it is raised. Frame a visible subject clearly and keep the original image in Documents / Photos. The camera remains listed in Kit.\n\nDevelop exposed photographs physically at the PHOTO LAB wet bench. First close the lab door and switch on the safelight (the switch is by the door, inside); white light ruins a print until it is fixed. Then load the tank, transfer to fixer, and collect the print. A qualifying developed incident photograph earns $20 field allowance when registered at the physical OPS terminal. Now lists pending claims. Each incident pays once; duplicate photographs earn no extra credit. Unclear photographs do not qualify."), *S47Keys::Label(TEXT("camera")), *S47Keys::Label(TEXT("shutter")))
			.Replace(TEXT("Then load the tank, transfer to fixer, and collect the print."), FS47Darkroom::OnePressOn() // DARKROOM-BENCH-20261122
				? TEXT("Then one press at the bench develops, fixes and collects the print. The enlarger beside the bench makes a larger print of a developed one.") : TEXT("Then load the tank, transfer to fixer, and collect the print."))
			.Replace(TEXT("A qualifying developed incident photograph earns $20 field allowance when registered at the physical OPS terminal. Now lists pending claims. Each incident pays once; duplicate photographs earn no extra credit."), S47PhotoOwn::PayAtOps() ? TEXT("A developed print of an incident is filed for pay. The OPS PC pays it under PHOTOGRAPHS, PHOTO PAY, up to the weekly cap. Each incident pays once; duplicate photographs earn no extra credit.") : S47TextCritic::On() && S47PhotoOwn::PayAtBench() ? TEXT("The wet bench pays for a qualifying developed incident photograph when you collect the print, up to the weekly cap. Each incident pays once; duplicate photographs earn no extra credit.") : TEXT("A qualifying developed incident photograph earns $20 field allowance when registered at the physical OPS terminal. Now lists pending claims. Each incident pays once; duplicate photographs earn no extra credit.")) });
		else X.GuideEntries.Add({ TEXT("guide:photography"), TEXT("Collect the field camera"), (S47PhotoOwn::PayAtOps() ? TEXT("The SARO field camera is on the dry archive bench in the PHOTO LAB, in the service yard east of the control room. Follow the PHOTOGRAPHIC LAB sign, enter the lab and look at the south end of the bench along its east wall. Approach the camera and use Collect field camera. It then appears in Kit.\n\nExpose a photograph with the camera and develop it at the wet bench in this same lab. The print is filed for pay; the OPS PC pays it under PHOTOGRAPHS.") : S47TextCritic::On() && S47PhotoOwn::PayAtBench() ? TEXT("The SARO field camera is on the dry archive bench in the PHOTO LAB, in the service yard east of the control room. Follow the PHOTOGRAPHIC LAB sign, enter the lab and look at the south end of the bench along its east wall. Approach the camera and use Collect field camera. It then appears in Kit.\n\nExpose a photograph with the camera and process it at the wet bench in this same lab. The bench pays for a qualifying developed incident photograph when you collect the print.") : TEXT("The SARO field camera is on the dry archive bench in the PHOTO LAB, in the service yard east of the control room. Follow the PHOTOGRAPHIC LAB sign, enter the lab and look at the south end of the bench along its east wall. Approach the camera and use Collect field camera. It then appears in Kit.\n\nExpose a photograph with the camera, process it at the wet bench in this same lab, then take a qualifying developed incident photograph to the physical OPS terminal for registration.")) });
		X.GuideEntries.Add({ TEXT("guide:transport"), TEXT("Supplies and physical cargo"), TEXT("The service truck starts on its pad outside the SERVICE YARD exit. Check Kit for its current area before setting out. Caliche and its supply counter inside the gas station are south of SARO; the map shows the route and opening hours. Take the truck for the supply trip.\n\nBuy several items at the counter without leaving the shop menu. Paid items are packed together in one parcel beside the counter; collect it when your order is ready. A parcel at the shop, in your hands, in the truck or set down outside is not delivered stock. Carry it to the truck and secure it in the cargo rack. Back at SARO, unload and deliver it at GARAGE RECEIVING. Kit shows the current parcel separately from usable stock. Fuel in the vehicle and generator is separate from spare cans.") });
		X.GuideEntries.Add({ TEXT("guide:service"), TEXT("Power and array service"), TEXT("Read the status and physical service labels before replacing anything. Backup power can keep the station operating while the feeder is repaired. Repairs require the relevant physical panel, parts and tests. The service bay lists retained supplies and workbench progress. If a feeder fault leaves you without a fuse or purchasing power, check the emergency fuse requisition at Caliche's indoor supply counter.") });
	}
	else if (M->Story)
	{
		const auto Tasks = M->Story->Tasks();
		for (int32 I = 0; I < Tasks.Num(); ++I)
		{
			FS47NbWorkItem W; W.Id = FString::Printf(TEXT("story/0/%08x"), FCrc::StrCrc32(*Tasks[I].Text)); // (0: the prologue's, as the chapters' numbers went)
			W.Title = Tasks[I].Text; W.bDone = Tasks[I].bDone; W.Status = W.bDone ? TEXT("Complete") : TEXT("Open");
			W.NextAction = W.bDone ? TEXT("Already completed.") : Tasks[I].Text;
			if (!W.bDone) W.Hints = { TEXT("Read the current task and the most recent retained note together."), TEXT("Documents contains the original records. Knowledge keeps your notes and the people already known to this case."), TEXT("Use only places and records already named in your task. The case board can compare retained evidence.") };
			X.WorkItems.Add(W);
		}
	}
	if (M->Night && M->Night->Album && M->Story) X.Album = M->Night->Album->View(Free ? M->Freeform->Clock() : M->Story->Clock());
	// KNOWLEDGE-PIC-20261201 (S47KnowledgePic.h): the best developed print of a record's subject, else the sketch its unknown's file holds.
	// A print belongs to a record by a frame target "freeform:<claim>" (the record's own key, or a claim in the file the record is tagged to)
	// or by the field observation the record is named for.
	if (Free && S47KnowledgePic::On())
	{
		TWeakObjectPtr<US47Flow> WeakPic = const_cast<US47Flow*>(this);
		X.KnowledgePic = [WeakPic](const FString& DocId, int32& Sketch) -> FString
		{
			Sketch = 0;
			if (!WeakPic.IsValid() || !WeakPic->M || !WeakPic->M->Freeform || !WeakPic->M->Night || !WeakPic->M->Night->Album) return FString();
			const FS47FreeformSession& Fs = *WeakPic->M->Freeform;
			const FString Key = DocId.StartsWith(TEXT("freeform-")) ? DocId.Mid(9) : DocId;
			TArray<FString> FileClaims; // the photograph claims of the file this record is tagged to: a fallback, and only when the file has one subject
			int32 Shape = 0;
			for (const auto& Tag : Fs.Unknowns.Tags())
			{
				if (Tag.Key != Key || Tag.File <= 0) continue;
				for (const S47Dossier::FFile& File : Fs.Unknowns.Files())
					if (File.Number == Tag.File) { FileClaims = File.Photos; Shape = int32(S47Dossier::SketchOf(File)); }
				break;
			}
			FString ObservedShot;
			if (Fs.Director) for (const auto& O : Fs.Director->Observations()) if (O.Id == Key) ObservedShot = O.PhotoId;
			const auto Collect = [&](const FString* Claim, bool bObserved)
			{
				TArray<S47KnowledgePic::FCand> Out;
				for (const FS47AlbumShot& Sh : WeakPic->M->Night->Album->Shots())
				{
					if (Sh.bUnavailable || Sh.bInTrail || Sh.Url.IsEmpty() || !Sh.IsDeveloped()) continue;
					const bool bHis = (bObserved && !ObservedShot.IsEmpty() && Sh.Id == ObservedShot)
						|| (Claim && Sh.Targets.ContainsByPredicate([Claim](const TPair<FString, FVector2D>& T) { return T.Key == TEXT("freeform:") + *Claim; }));
					if (bHis) Out.Add({ Sh.Url, Sh.Grade });
				}
				return Out;
			};
			TArray<S47KnowledgePic::FCand> Prints = Collect(&Key, true); // its own key or its own observation's print first
			if (Prints.IsEmpty() && FileClaims.Num() == 1) Prints = Collect(&FileClaims[0], false);
			const S47KnowledgePic::FPick Got = S47KnowledgePic::Pick(Prints, Shape);
			Sketch = Got.Sketch;
			return Got.Url;
		};
	}
	if (X.Album && Free)
	{
		TWeakObjectPtr<US47Flow> Weak = const_cast<US47Flow*>(this);
		// A print a case, a control or a field note points at stays: those records show the image.
		X.Album->CanDiscard = [Weak](const FString& Id)
		{
			if (!Weak.IsValid() || !Weak->M || !Weak->M->Freeform) return false;
			const FS47Album* Album = Weak->M->Night && Weak->M->Night->Album ? Weak->M->Night->Album.Get() : nullptr;
			const FS47AlbumShot* Shot = Album ? Album->Shots().FindByPredicate([&Id](const FS47AlbumShot& S) { return S.Id == Id; }) : nullptr;
			// Targets are what the game saw in the frame: controls and anomalies find their print by them.
			if (!Shot || Shot->bOdd || Shot->HasSeenTarget() || (Album->FaceShot() && Album->FaceShot()->Id == Id)) return false;
			const auto& Dir = Weak->M->Freeform->Director;
			if (!Dir) return true;
			if (Dir->HoldsPhoto(Id)) return false;
			if (Weak->M->Freeform->Decor && Weak->M->Freeform->Decor->HoldsPhoto(Id)) return false;
			for (const auto& C : Dir->PhotoClaims()) if (C.PhotoId == Id || C.ControlOriginalId == Id || C.ControlPhotoId == Id || C.LocalNoiseOriginalId == Id) return false;
			for (const auto& O : Dir->Observations()) if (O.PhotoId == Id) return false;
			return true;
		};
		X.Album->OnDiscard = [Weak](const FString& Id)
		{
			if (!Weak.IsValid() || !Weak->M || !Weak->M->Night || !Weak->M->Night->Album) return;
			const bool bGone = Weak->M->Night->Album->Discard(Id);
			UE_LOG(LogS47Flow, Display, TEXT("S47: album discard %s: %s"), *Id, bGone ? TEXT("removed") : TEXT("refused"));
			if (Weak->M->UI) Weak->M->UI->NotebookAt(TEXT("photos"));
			Weak->OpenNotebook();
		};
		// PHOTO-WALL-20261124 (s47.photo.Wall): a print taken from the album to the darkroom's walls
		X.Album->CanPin = [Weak](const FString& Id)
		{
			const FS47DarkroomWall* W = Weak.IsValid() && Weak->M && Weak->M->Freeform && Weak->M->Freeform->Darkroom ? Weak->M->Freeform->Darkroom->Wall() : nullptr;
			return W && W->CanPin(Id);
		};
		X.Album->OnPin = [Weak](const FString& Id)
		{
			FS47DarkroomWall* W = Weak.IsValid() && Weak->M && Weak->M->Freeform && Weak->M->Freeform->Darkroom ? Weak->M->Freeform->Darkroom->Wall() : nullptr;
			if (!W || !W->CanPin(Id)) return;
			if (Weak->M->UI) Weak->M->UI->Close();
			W->Hold(Id);
		};
		// WALL-PINS-20261202 (s47.room.WallPins): no frames to hang a poster in; the album lists the posters had, to pin
		X.Album->HasPosters = [Weak]
		{
			return Weak.IsValid() && Weak->M && Weak->M->Freeform && Weak->M->Freeform->Decor && Weak->M->Freeform->Decor->AnyPosterToPin();
		};
		X.Album->OnPosters = [Weak]
		{
			if (!Weak.IsValid() || !Weak->M || !Weak->M->Freeform || !Weak->M->Freeform->Decor) return;
			const TSharedPtr<FS47RoomDecor> Decor = Weak->M->Freeform->Decor;
			if (Weak->M->UI) Weak->M->UI->Close();
			Decor->OpenPosters();
		};
	}
	return X;
}

FS47MapView US47Flow::MapView() const
{
	FS47MapView V;
	V.At = MapAt();
	if (M->IsFreeform() && M->Freeform && M->Freeform->Places) M->Freeform->Places->FillMap(V);
	if (M->IsFreeform() && M->Freeform && M->Freeform->StrikeField) M->Freeform->StrikeField->FillMap(V); // STRIKE-FIELD-20261116: Tafoya Flat
	if (M->IsFreeform() && M->Freeform && M->Freeform->Predecessor) M->Freeform->Predecessor->FillMap(V);
	if (M->IsFreeform() && M->Freeform && M->Freeform->Happenings) M->Freeform->Happenings->FillMap(V);
	if (M->IsFreeform() && M->Freeform && M->Freeform->TownUse) M->Freeform->TownUse->FillMap(V); // the saucer map's sites, lures set out
	if (M->IsFreeform() && M->Freeform && M->Freeform->Cot) M->Freeform->Cot->FillMap(V); // PT159-N2: where the cot stands at SARO
	if (M->IsFreeform() && M->Freeform && M->Freeform->Townsfolk) M->Freeform->Townsfolk->FillMap(V); // where one of the town was last seen
	if (M->IsFreeform() && M->Freeform && M->Freeform->Visitors) M->Freeform->Visitors->FillMap(V); // where Baca says to look
	if (M->IsFreeform() && M->Freeform) M->Freeform->DossierMap(V); // LOOP-DOSSIER-GIVES-20261113: where each file of the unknown was first logged
	if (M->IsFreeform() && M->Freeform) M->Freeform->DirectionMap(V); // LOOP-DIRECTION-20261120: the floor's traces in pencil
	if (M->IsFreeform())
	{
		// Freeform has no Story chapter clues. It has the survey sheet (MAP-20261108): where the player and the truck are, exactly,
		// on the land's one frame, and the player's own marks.
		V.bStation = true; V.bField = true;
		if (M->Freeform)
		{
			const bool bDaleOut = M->Freeform->DaleAsks().ContainsByPredicate([F = M->Freeform](const FS47FreeformSession::FDaleAsk& A) { return A.Kind == TEXT("look") && !A.bDone && A.Night == FS47FreeformSession::NightOf(F->Clock()); });
			V.bDeskStamp = S47FieldMap::DeskStampShows(M->Freeform->InTutorial(), M->Freeform->SlipToFollow(), bDaleOut); // D69-20261113
		}
		double X = 0, Z = 0, Heading = 0; FString Area; bool bDriving = false;
		if (S47FieldMap::Me(M, X, Z, Heading, Area, bDriving)) { V.bMe = true; V.MeX = X; V.MeZ = Z; V.MeHeading = Heading; V.MeArea = Area; V.bDriving = bDriving; }
		if (S47FieldMap::Truck(M, X, Z, Heading)) { V.bTruck = true; V.TruckX = X; V.TruckZ = Z; V.TruckHeading = Heading; }
		if (M->Freeform && M->Freeform->Places)
			for (int32 I = 0; I < M->Freeform->Places->MapMarks().Num(); ++I) { const FVector2D& Mk = M->Freeform->Places->MapMarks()[I]; FS47MapNote Note; Note.X = Mk.X; Note.Z = Mk.Y; Note.N = I + 1; V.Notes.Add(Note); }
		if (M->Freeform && M->Freeform->Places && S47Crosstalk::MapDotOn()) M->Freeform->Places->MarkDots(V.Notes, FS47FreeformSession::NightOf(M->Freeform->Clock()), FS47Happenings::NightHour(M->Freeform->Clock())); // N-78
		S47FieldMap::GatherJobs(M, V);
		return V;
	}
	// (STATION 01 from chapter three, the old road from five and line C from six: the chapters went in G2-20261119)
	for (const FS47TownMark& Mk : S47TownMarks(M->TownSeen))
	{
		FS47MapMark Mark; Mark.Kind = Mk.Kind; Mark.Clock = Mk.Clock; Mark.Line = S47Lines::LineOfMark(Mk.Kind);
		if (Mk.Kind == TEXT("tv") || Mk.Kind == TEXT("ninth")) { FS47MapAt A; A.Spot = Mk.Kind == TEXT("tv") ? TEXT("office") : TEXT("station01"); Mark.At = A; }
		else if (Mk.Kind == TEXT("cutout") || Mk.Kind == TEXT("car") || Mk.Kind == TEXT("lights") || Mk.Kind == TEXT("cows") || Mk.Kind == TEXT("truck4") || Mk.Kind == TEXT("truck7") || Mk.Kind == TEXT("truck7m")) if (const auto* Pt = S47Lines::PLACES().Find(Mk.Kind)) { FS47MapAt A; A.Spot = TEXT("highway"); A.M = S47Lines::MSouth(Pt->Y); A.bM = true; Mark.At = A; }
		V.Marks.Add(Mark);
	}
	// the times away (S47Away), then all by the clock
	if (M->Away) V.Marks.Append(M->Away->MapMarks());
	V.Marks.Sort([](const FS47MapMark& A, const FS47MapMark& B) { return A.Clock < B.Clock; });
	return V;
}

FS47MapAt US47Flow::MapAt() const
{
	// main.ts mapAt: where the player is on the pencil map (on foot: the truck is not ported yet)
	const FVector P = M->Player ? M->Player->Pos : FVector::ZeroVector, Q = P;
	const FString Area = M->Web ? M->Web->Area() : FString(TEXT("saro"));
	FS47MapAt A;
	if (Area == TEXT("road")) { A.Spot = TEXT("highway"); A.M = Q.Z - 0 + 300; A.bM = true; return A; } // ROAD_ORIGIN.z 0, SARO_IN_ROAD.z -300
	if (Area == TEXT("diner")) { if (M->World && M->World->RoadStopAt(P)) { A.Spot = TEXT("highway"); A.M = P.Z + 300; A.bM = true; } else A.Spot = TEXT("diner"); return A; }
	if (Area == TEXT("room6")) { A.Spot = TEXT("motel"); return A; }
	if (Area == TEXT("roswell")) { A.Spot = TEXT("oldroad"); A.Mi = 0; A.bMi = true; return A; } // (world.oldRoad.where: not ported yet)
	if (Area == TEXT("station01")) { A.Spot = TEXT("station01"); return A; }
	if ((M->Web && M->Web->Rect(MOTEL_OFFICE).Contains(Q.X, Q.Z)) || (Outside(Q) && AtMotel(Q))) { A.Spot = TEXT("motel"); return A; }
	// on the highway at SARO, or down it, metres south of SARO
	if (Outside(Q) || Q.Z > 64) { A.Spot = TEXT("highway"); A.M = FMath::Max(0.0, Q.Z); A.bM = true; return A; }
	if ((M->Player && M->Player->FloorY < -0.3) || OnRoad(P) || (M->Web && M->Web->Rect(TEXT("yard.zone.truckPad")).Contains(P.X, P.Z))) { A.Spot = TEXT("yard"); return A; }
	A.Spot = TEXT("saro");
	return A;
}

TArray<FString> US47Flow::TownSeen() const
{
	return M ? M->TownSeen.Array() : S47J::Strs(Carry, TEXT("town"));
}

TArray<FS47KitItem> US47Flow::KitItems() const
{
	// main.ts kitItems. INVENTORY-VIEW-20261114 (S47Holdings.h): each thing is put with its id; in Freeform the page is then sorted
	// into ON ME, FIELD CASE, IN THE TRUCK and AT SARO with the sample case, the casts and the stores read from their owners. Story's
	// page is the drawings as before (no group, no Freeform thing).
	using S47Holdings::EWhere;
	const AS47Story* S = M->Story;
	const TArray<FS47Doc> Docs = S ? S->Docs() : TArray<FS47Doc>();
	int32 Photos = 0, Frames = 0;
	for (const FS47Doc& D : Docs)
	{
		if (D.Kind == TEXT("photo") && !D.Image.IsEmpty()) ++Photos;
		if (D.Id.StartsWith(TEXT("frame")) || D.Id.StartsWith(TEXT("away"))) ++Frames;
	}
	const int32 Papers = Docs.Num() - Photos;
	const auto Truck = M->World ? M->World->TruckSave() : S47J::FObj();
	const bool bDriving = M->World && M->World->bDriving;
	const FString TruckAt = bDriving ? TEXT("Driving") : Truck ? TEXT("Parked / ") + S47J::Str(Truck, TEXT("area")) : TEXT("No retained vehicle position");
	const TArray<FString> Town = TownSeen();
	const bool bFree = M->IsFreeform() && M->Freeform;
	const bool bOut = bFree && !M->Freeform->AtSaroNow();
	TArray<FS47KitItem> Kit;
	TArray<S47Holdings::FLine> Meta; // (Freeform) each one's id, whether it is usable now, and where it is when it says so itself
	auto Put = [&Kit, &Meta](const TCHAR* Id, FS47KitItem&& Item, bool bNow = false, EWhere At = EWhere::None)
	{
		S47Holdings::FLine L; L.Id = Id; L.bNow = bNow; L.At = At;
		Item.Id = Id;
		Meta.Add(L); Kit.Add(MoveTemp(Item));
	};
	Put(TEXT("notebook"), { TEXT("Notebook"), FString::Printf(TEXT("%s opens it. Tabs: Now, Knowledge, Documents, Album, Kit, Map and Guide."), *S47Keys::Said(TEXT("notebook"))), FString(), TEXT("notebook"), FString() });
	if (HaveCamera && HaveCamera())
	{
		Put(TEXT("camera"), { TEXT("Field camera"), FString::Printf(TEXT("The SARO field camera. %s raises it, %s takes the picture: the case frames on sheet film, anything else out of the instant back, into the album."), *S47Keys::Said(TEXT("camera")), *S47Keys::Said(TEXT("shutter"))),
			FString::Printf(TEXT("%d case frames%s"), Frames, RollText ? *(TEXT(", ") + RollText()) : TEXT("")), TEXT("camera"), FString() }, !bDriving);
	}
	if (M->Night && M->Night->Flashlight && M->Night->Flashlight->bHave)
	{
		// D45-20261110 (Tom: where is the charger?): in Freeform its battery, whether it is charging, the dry cells, and where it charges
		const FS47Flashlight& Lamp = *M->Night->Flashlight;
		const TSharedPtr<FS47FreeformWorld> Field = M->IsFreeform() && M->Freeform ? M->Freeform->Field : nullptr;
		const bool bLit = Lamp.BatteryLevel() > 0.01;
		if (Field.IsValid())
		{
			const int32 Cells = Field->InventoryCount(TEXT("cell"));
			const FString Help = FString::Printf(TEXT("From the passenger seat of the truck. %s switches it. It runs about half a night lit. Battery %d%%. Dry cells: %d. %s"),
				*S47Keys::Said(TEXT("light")), FMath::RoundToInt32(100 * Lamp.BatteryLevel()), Cells, *Field->FlashlightHelp());
			const FString State = Lamp.bOn ? FString::Printf(TEXT("On / %d%%"), FMath::RoundToInt32(100 * Lamp.BatteryLevel())) : Field->LampCharging() ? FString::Printf(TEXT("Charging / %d%%"), FMath::RoundToInt32(100 * Lamp.BatteryLevel()))
				: FString::Printf(TEXT("Off / %d%%"), FMath::RoundToInt32(100 * Lamp.BatteryLevel()));
			Put(TEXT("flashlight"), { TEXT("Flashlight"), Help, State, TEXT("flashlight"), FString() }, bLit);
		}
		else Put(TEXT("flashlight"), { TEXT("Flashlight"), FString::Printf(TEXT("From the passenger seat of the truck. %s switches it."), *S47Keys::Said(TEXT("light"))), M->Night->Flashlight->bOn ? TEXT("On") : TEXT("Off"), TEXT("flashlight"), FString() }, bLit);
	}
	if (M->IsFreeform()) Put(TEXT("truck_keys"), { TEXT("Truck keys"), TEXT("The service truck starts on the pad outside the SERVICE YARD exit. The keys stay in it. Its current area is recorded below."), TruckAt, TEXT("keys"), TEXT("SERVICE") });
	if (Papers) Put(TEXT("papers"), { TEXT("Papers"), TEXT("Every paper and field record kept, counted together. Documents shows the originals; Knowledge the field records."), FString::FromInt(Papers), TEXT("papers"), FString() });
	// PT-NOTEBOOK-20261109: Freeform's town calls never ring the payphone (its events wait for Story's chapters), but a key kept over from
	// a Story run in the same session would bring the nickel along: there it shows no year, and not the drawing with the date on it.
	if (Town.Contains(TEXT("nickel"))) Put(TEXT("nickel"), { TEXT("A nickel"), TEXT("From the coin return of the payphone in Caliche. Bright as the day it was struck."), M->IsFreeform() ? FString() : FString(TEXT("1947")), M->IsFreeform() ? FString() : FString(TEXT("nickel")), FString() });
	// (story/archivePhone.ts: from the fire drawer behind the STATION 01 box)
	if (Town.Contains(TEXT("arc:reel")))
	{
		Put(TEXT("reel"), { TEXT("Reel 047"), TEXT("A reel of tape in a gray box, from the fire drawer behind the STATION 01 box. NOT FOR CATALOGUE, in pencil. It fits the deck on the signal processor."),
			Town.Contains(TEXT("arc:heard")) ? TEXT("Heard") : TEXT("10-AUG-79"), FString(), FString() });
	}
	// WALKIE-USE-20261108: the set in the player's own hand, and its channel
	if (M->FieldRadio && M->FieldRadio->Owned()) Put(TEXT("walkie"), { TEXT("Field radio"), FString::Printf(TEXT("Portable SARO field set. Channel 1 is Dale's. %s talks on it or answers him, %s turns the channel. Something you only heard on it doesn't count as a filed observation."), *S47Keys::Label(TEXT("walkie")), *S47Keys::Label(TEXT("channel"))), FString::Printf(TEXT("Carried / channel %d"), M->FieldRadio->Channel()), FString(), FString() }, true);
	// TAPE-20261108: the field recorder, while it is carried; its cassettes either way, once there are any.
	if (bFree && M->Freeform->Tape && (M->Freeform->Tape->Carried() || M->Freeform->Tape->Takes().Num()))
	{
		const FS47Tape& Tp = *M->Freeform->Tape;
		Put(TEXT("recorder"), { TEXT("Field recorder"), Tp.Carried()
			? FString::Printf(TEXT("A portable cassette recorder, SARO's field set, a C-60 in it. %s starts and stops it. Its place is %s; play the cassettes back there."), *S47Keys::Said(TEXT("tape")), Tp.Where())
			: FString::Printf(TEXT("It is %s. Its cassettes play back there."), Tp.Where()),
			Tp.Recording() ? FString(TEXT("Recording")) : Tp.Carried() ? FString::Printf(TEXT("Carried / %d %s"), Tp.Takes().Num(), Tp.Takes().Num() == 1 ? TEXT("tape") : TEXT("tapes")) : FString::Printf(TEXT("On the %s / %d %s"), Tp.Top(), Tp.Takes().Num(), Tp.Takes().Num() == 1 ? TEXT("tape") : TEXT("tapes")),
			FString(), FString() }, Tp.Carried(), Tp.Carried() ? EWhere::OnMe : EWhere::Saro);
	}
	// STONE-POCKET-20261109: the stones in the jacket pocket, said in words, not as a number
	if (bFree && M->Freeform->Handling && M->Freeform->Handling->PocketCount() > 0)
	{
		Put(TEXT("stones"), { TEXT("Stones"), FS47Handling::PocketLine(M->Freeform->Handling->PocketCount()) + FString::Printf(TEXT(" Off bare ground, each about the size of a fist. %s with an empty hand brings one out; a tap with a stone in your hand puts it in. Three fit. They knock together when you run."), *S47Keys::Said(TEXT("throw"))),
			TEXT("Jacket pocket"), FString(), FString() }, !bDriving);
	}
	if (bFree && M->Freeform->Predecessor && M->Freeform->Predecessor->Live()) Put(TEXT("station_keys"), { TEXT("Station keys"), TEXT("Your set, on a plain ring. The board by the lockers in the east wing takes them, if you are done here."), FString(), TEXT("keys"), TEXT("SARO") });
	if (!bFree || !M->Freeform->Field) return Kit;

	// ---- Freeform: the rest from the owners, then the groups (S47Holdings)
	FS47FreeformSession& Ses = *M->Freeform;
	const auto F = Ses.Field;
	Put(TEXT("budget"), { TEXT("Operating budget"), TEXT("Available funds and outstanding station advance. Register completed work and eligible photographs at OPS; repayments are deducted from earnings."), FString::Printf(TEXT("$%d available / $%d advance"), Ses.Budget(), Ses.Debt()), FString(), FString() });
	// GEIGER-USE-20261114: the counter once it is built at the bench (its tube offer is parts, kept at SARO until then)
	// PLAYTEST-D74-20261115 (Tom: «Hvor er logger?»): the field logger, once authorized, said where it is
	if (F->LoggerAccess())
	{
		const FS47FieldLogger& Lg = F->FieldLogger();
		Put(TEXT("fieldlogger"), { TEXT("Field logger"), S47Holdings::LoggerIssueWhy(), S47Holdings::LoggerState(Lg.bLoanIssued, Lg.bCheckedOut, Lg.Site >= 0), FString(), FString() },
			!Lg.bLoanIssued, Lg.bCheckedOut && Lg.Site < 0 ? EWhere::OnMe : EWhere::Saro);
	}
	const bool bCounter = F->Workshop().IsBuilt(TEXT("geiger"));
	if (bCounter) Put(TEXT("geiger"), { TEXT("Geiger counter"), TEXT("Built at the CALIBRATION / REPAIR bench: the tube, a recorder housing, a lead and a dry cell. Held up out on the land it ticks; over burned or pressed ground it ticks faster. A reading, never an answer."), FString(), FString(), FString() }, bOut);
	// M7: the gear bought for the truck, the field and the station (FS47Openings), each where it is kept
	for (const FS47KitOffer& O : FS47Openings::Defs())
	{
		if (!Ses.HasKit(O.Id) || (bCounter && FCString::Strcmp(O.Id, TEXT("geiger_tube")) == 0)) continue;
		const FString Id = FString(TEXT("kit:")) + O.Id;
		const FString Name = S47Holdings::Title(Id).IsEmpty() ? FString(O.Title) : S47Holdings::Title(Id);
		// CAMERA-UPGRADES-20261116: the camera's pieces say how they stand (S47CameraKit::KitLines)
		FString State = S47Holdings::Where(Id) == EWhere::Truck ? FString(TEXT("Fitted")) : FString();
		for (const TPair<FString, FString>& L : S47CameraKit::KitLines(M)) if (L.Key == O.Id) State = L.Value;
		Put(*Id, { Name, FString(O.Title) + TEXT(". ") + O.What, State, FString(), FString() });
	}
	// TODO(INVENTORY-VIEW, J's branch claude/fatigue-coffee): the thermos, once FS47Fatigue::ThermosCups() (0 to 3) is merged here. Under IN
	// THE TRUCK (S47Holdings already places "thermos" there), only while there is coffee in it:
	//   if (Ses.Fatigue) if (const int32 Cups = Ses.Fatigue->ThermosCups(); Cups > 0)
	//     Put(TEXT("thermos"), { TEXT("Thermos"), TEXT("Coffee from the pot in the control room, in the truck."), FString::Printf(TEXT("%d %s"), Cups, Cups == 1 ? TEXT("cup") : TEXT("cups")), FString(), FString() }, true);
	// TRUCK-LOAD-20261112: what rides in the truck itself (the spare wheel and water it starts with, the tools behind the seat); the
	// line is S47Holdings' (only what it has), the note keeps what is missing and where it is bought.
	{
		TArray<FString> Said;
		for (const TPair<FString, FString>& Line : FS47TruckCare::LoadLines(F->InventoryCount(TEXT("spare")), F->InventoryCount(TEXT("water")), F->InventoryCount(TEXT("rope")), F->InventoryCount(TEXT("wire"))))
			Said.Add(Line.Key + TEXT(": ") + Line.Value);
		Put(TEXT("load"), { TEXT("In the truck"), FString::Join(Said, TEXT(". ")) + TEXT(". The cargo rack on the back of the parked truck shows the same, with the fuel and what to do when it is stuck."), FString(), FString(), FString() });
	}
	const bool bTankLow = F->VehicleFuel() < 1.0;
	Put(TEXT("vehicle_fuel"), { TEXT("Vehicle fuel"), TEXT("Fuel already in the truck tank; spare cans are separate."), FString::Printf(TEXT("%.1f / %.0f"), F->VehicleFuel(), F->TankCap()), FString(), FString() });
	Put(TEXT("generator"), { TEXT("Backup generator"), TEXT("Fuel already in the generator; spare cans are separate."), FString::Printf(TEXT("%s / %.1f hours"), F->GeneratorRunning() ? TEXT("Running") : TEXT("Stopped"), F->GeneratorHours()), FString(), FString() });
	if (F->ParcelStage() > 0)
	{
		static const TCHAR* Places[] = { TEXT("None"), TEXT("Shop counter"), TEXT("Carried"), TEXT("Loaded in truck"), TEXT("Set down") };
		const int32 Stage = FMath::Clamp(F->ParcelStage(), 0, 4);
		Put(TEXT("parcel"), { TEXT("Paid parcel"), F->ParcelDescription() + TEXT(". ") + S47PartsAtHand::ParcelNote(Stage, F->ParcelItem()), Places[Stage], FString(), FString() }, // PARTS-COUNTER-20261125
			Stage >= 2 && !bOut, Stage == 3 ? EWhere::Truck : Stage == 4 && !bOut ? EWhere::Saro : EWhere::OnMe);
	}

	S47Holdings::FInput In;
	In.bOut = bOut;
	for (int32 I = 0; I < Kit.Num(); ++I)
	{
		S47Holdings::FLine L = Meta[I];
		L.Name = Kit[I].Name; L.Line = Kit[I].State; L.Note = Kit[I].Note;
		In.Things.Add(MoveTemp(L));
	}
	for (const FString& Id : S47Holdings::Ids()) if (const int32 N = F->InventoryCount(Id); N > 0) In.Stock.Add(Id, N);
	for (const FS47FieldSamples::FSample& Sm : Ses.Samples.All())
	{
		S47Holdings::FJar J; J.N = Sm.Jar; J.Kind = Sm.Kind; J.Trace = Sm.Trace; J.Place = Sm.Place; J.Night = Sm.Night; J.bIn = Sm.bIn; J.bRead = Sm.ReadAt >= 0;
		In.Jars.Add(J);
	}
	for (const FS47PlasterCasts::FCast& Ct : Ses.Casts.All())
	{
		S47Holdings::FCast C; C.N = Ct.N; C.Shape = Ct.Shape; C.Stage = Ct.Stage; C.Place = Ct.Place; C.Night = Ct.Night; C.MinutesLeft = Ses.Casts.MinutesLeft(Ct, Ses.Clock());
		In.Casts.Add(C);
	}
	In.CastRoom = FMath::Max(0, S47Cast::Carry - Ses.Casts.InHand());
	if (Ses.Gear) for (const FS47LeftGear::FLeft& L : Ses.Gear->Items()) In.Left.Add(FString::Printf(TEXT("the %s (%s)"), *FS47LeftGear::NameOf(L.Item), *L.Title));
	In.bLampLow = M->Night && M->Night->Flashlight && M->Night->Flashlight->bHave && M->Night->Flashlight->BatteryLevel() < 0.25;
	In.bTankLow = bTankLow;
	// (the reader) what a repair under way or the kit's state wants, said under AT SARO even when there is none: the next branch's
	// parts short of what it needs, a fuse while the feeder is isolated, fuel cans for a low tank
	if (const FS47ArrayWear::FBranch* Next = F->ArrayWear().NextBranch())
		for (const FS47ArrayWear::FNeed& Need : Next->Needs) if (F->InventoryCount(Need.Item) < Need.Count) In.Wanted.AddUnique(Need.Item);
	if (F->FeederIsolated()) In.Wanted.AddUnique(TEXT("fuse"));
	if (bTankLow) In.Wanted.AddUnique(TEXT("fuel"));
	if (F->StockLive()) In.Wanted.AddUnique(TEXT("plaster")); // DISCOVER-20261114: no plaster in the case says where it is sold
	// the drawings and tags stay with their things; the rest is the table's
	TMap<FString, FS47KitItem> Drawn;
	for (int32 I = 0; I < Kit.Num(); ++I) Drawn.Add(Meta[I].Id, Kit[I]);
	TArray<FS47KitItem> Out;
	for (const S47Holdings::FGroup& G : S47Holdings::Gather(In))
		for (const S47Holdings::FLine& L : G.Lines)
		{
			FS47KitItem It;
			if (const FS47KitItem* Had = Drawn.Find(L.Id)) It = *Had;
			It.Name = L.Name; It.Note = L.Note; It.State = L.Line; It.Group = S47Holdings::Heading(G.Where); It.bNow = L.bNow; It.Id = L.Id;
			Out.Add(MoveTemp(It));
		}
	return Out;
}

TArray<FS47PersonCard> US47Flow::PeopleItems() const
{
	// main.ts peopleItems: the people in the case as the night meets them, with their faces where
	// the portraits are (core/portraits.ts: Content/WebData/art/portrait_<id>)
	TArray<FS47PersonCard> P;
	P.Add({ TEXT("Dale"), TEXT("SARO, the shift before"), TEXT("Left the shift log on the desk and went home. \"Don't break anything. D.\""), TEXT("portrait_dale") });
	P.Append(FS47Caliche::TownPeople(M->TownSeen));
	return P;
}

// ---------- tests ----------

bool US47Flow::OpenTestView(const FString& View)
{
	// what a click on the title or in the pause menu would open (the screenshot runs)
	if (View == TEXT("opening")) { RequestNewNight(FMath::Max(1, Saves.FreeCase())); return true; }
	if (View.StartsWith(TEXT("notebook:"))) { M->UI->NotebookAt(View.Mid(9)); OpenNotebook(); return true; }
	if (View == TEXT("continue")) { const TOptional<FS47SaveMeta> C = Saves.ContinueSave(); if (C) OpenSave(*C); return true; }
	// New night and Begin night on the opening card; the pause menu's Quit to title
	if (View == TEXT("newnight")) { RequestNewNight(FMath::Max(1, Saves.FreeCase())); Opening->Begin(); return true; }
	if (View == TEXT("totitle")) { if (!AwayFromSaro(M, CaseId, bDevRun)) AutosaveNow(); ToTitle(); return true; }
	// the settings, or the settings at a tab (settings:picture)
	if (View == TEXT("settings") || View.StartsWith(TEXT("settings:")))
	{
		FS47PauseOpts S = Settings(); S.Title = TEXT("Settings"); S.bSettingsOnly = true; S.OnResume = [] {}; S.OnTitle = [] {};
		S.Tab = View.Mid(9);
		M->UI->Pause(S);
		return true;
	}
	if (View == TEXT("save") || View == TEXT("load"))
	{
		FS47SaveMenuOpts S;
		S.Mode = View; S.Metas = Saves.List(); S.ActiveCase = M->Mode == EMode::Title ? Saves.Active() : CaseId; S.Block = ManualSaveBlock(); S.bFallback = Saves.bFallback;
		S.bFreeform = M->IsFreeform() && M->Mode == EMode::Play;
		S.OnSave = [this](int32 Slot, FString& Err) { return WriteSave(TEXT("manual"), Slot, Err); };
		S.OnLoad = [this](const FS47SaveMeta& Mt) { OpenSave(Mt); };
		S.OnDelete = [this](const FS47SaveMeta& Mt, FString& Err) { return Saves.Remove(Mt.Id, Err); };
		S.bConfirmLoad = M->Mode == EMode::Play; // PT159-INPUT-20261121
		if (View == TEXT("load")) AddArchive(S);
		S47SaveMenu::Open(M->UI, S);
		return true;
	}
	return false;
}

// ---------- self test ----------

bool US47Flow::SelfTest(TArray<FString>& Out)
{
	bool bOk = S47Picture::SelfTest(Out);
	bOk &= FS47Bodycam::SelfTest(Out); // D45-20261110 (D45-19)
	bOk &= FS47Look86::SelfTest(Out); // LOOK86-20261117
	bOk &= S47Atmos::SelfTest(Out); // ATMOS-20261119: the night haze, the heat haze and the longer dusk
	bOk &= S47LampLift::SelfTest(Out); // LAMP-LIFT-20261125: which lights are practical lamps, lifted and never lowered
	bOk &= FS47SaroLight::SelfTest(Out); // SARO-LIGHT-20261203: the switch 0 exact, the shadow budget per tier, no light without a fixture
	bOk &= FS47Rhythm::SelfTest(Out);
	bOk &= S47Bumper::SelfTest(Out); // BUMPER-20261117: the start tape's pack header and its clock
	bOk &= S47Warmup::SelfTest(Out); // WARMUP-20261123: the world's entry as the tape tracking: its least time, its cap, the hitches, the boosts
	bOk &= SS47Title::SelfTest(Out) & SS47SaveMenu::SelfTest(Out); // PT159-INPUT-20261121: the title's QUIT asks; a load in a game asks
	auto Check = [&](const TCHAR* Name, bool bPass, const FString& Got = FString())
	{
		Out.Add(bPass ? FString::Printf(TEXT("ok  flow: %s"), Name) : FString::Printf(TEXT("FAIL flow: %s %s"), Name, *Got));
		bOk &= bPass;
	};
	// SaveMenu.ts played()
	{
		int32 Cancelled = 0, Left = 0;
		const TSharedRef<SS47LeaveWarning> Warning = SNew(SS47LeaveWarning).Reason(TEXT("Not on the road.")).ReturnTo(TEXT("Continue returns to the diner."))
			.OnCancel([&] { ++Cancelled; }).OnLeave([&] { ++Left; });
		auto Key = [&](const FKey& K) { Warning->OnKeyDown(FGeometry(), FKeyEvent(K, FModifierKeysState(), 0, false, 0, 0)); };
		Key(EKeys::Enter);
		Check(TEXT("quit warning defaults to keeping the night open"), Cancelled == 1 && Left == 0);
		Key(EKeys::Down); Key(EKeys::Enter);
		Check(TEXT("quit warning requires choosing the unsaved exit"), Cancelled == 1 && Left == 1);
		Key(EKeys::Gamepad_FaceButton_Right);
		Key(EKeys::Gamepad_DPad_Up); Key(EKeys::Gamepad_FaceButton_Bottom);
		Check(TEXT("quit warning supports Xbox cancellation and confirmation"), Cancelled == 3 && Left == 1);
	}
	// UI-TV-20261115: the text floor at each size with and without the controller; the screen edge set in Settings, kept and read back
	{
		Check(TEXT("text floor 18 px on a computer"), S47Style::TextPx(12.f, 1.f, false) == 18.f && S47Style::TextPx(24.f, 1.f, false) == 24.f);
		Check(TEXT("text floor 26 px with the controller"), S47Style::TextPx(18.f, 1.f, true) == 26.f && S47Style::TextPx(30.f, 1.f, true) == 30.f);
		Check(TEXT("text size scales above the floor"), S47Style::TextPx(20.f, 1.25f, false) == 25.f && S47Style::TextPx(20.f, 1.5f, false) == 30.f
			&& S47Style::TextPx(20.f, 2.f, true) == 40.f && S47Style::TextPx(10.f, 2.f, true) == 26.f && S47Style::TextPx(10.f, 1.5f, false) == 18.f);
		const float OldScale = S47Style::UiScale(), OldEdge = S47Style::ScreenEdge();
		S47Style::SetUiScale(1.4f);
		Check(TEXT("text size snaps to 100/125/150/200 %"), S47Style::UiScale() == 1.5f, FString::SanitizeFloat(S47Style::UiScale()));
		S47Style::SetUiScale(2.f);
		{
			const S47Style::FFixedText Fixed;
			Check(TEXT("text painted into a texture keeps its size"), S47Style::TextPx(12.f) == 12.f);
		}
		Check(TEXT("screen fonts get the text size and the floor"), S47Style::TextPx(12.f) >= 24.f
			&& FMath::IsNearlyEqual(S47Style::Mono(20.f).Size, S47Style::FontRaw(TEXT("VT323-Regular.ttf"), 40.f).Size)
			&& FMath::IsNearlyEqual(S47Theme::Term(20.f).Size, S47Style::FontRaw(TEXT("VT323-Regular.ttf"), 20.f * S47Theme::U * 2.f).Size));
		S47J::FObj UiStore = MakeShared<FJsonObject>();
		const TSharedRef<FS47PauseOpts> Opts = MakeShared<FS47PauseOpts>();
		Opts->OnScreenEdge = [&UiStore](float V) { S47Style::SetScreenEdge(V); UiStore->SetNumberField(TEXT("screenEdge"), S47Style::ScreenEdge()); };
		Opts->OnUiScale = [&UiStore](int32 Pct) { S47Style::SetUiScale(Pct / 100.f); UiStore->SetNumberField(TEXT("uiScale"), S47Style::UiScale()); };
		{
			const TSharedRef<SS47Settings> Panel = SNew(SS47Settings).Opts(Opts).Tab(TEXT("picture"));
			auto Press = [&Panel](const FKey& K) { Panel->OnKeyDown(FGeometry(), FKeyEvent(K, FModifierKeysState(), 0, false, 0, 0)); };
			for (int32 I = 0; I < 60 && Panel->SelectedRowLabel() != TEXT("Screen edge"); ++I) Press(EKeys::Down);
			const bool bFound = Panel->SelectedRowLabel() == TEXT("Screen edge");
			Press(EKeys::Right); Press(EKeys::Right); Press(EKeys::Right);
			float Scale = 0.f, Edge = 0.f;
			S47FlowUiPrefs::Load(S47J::Read(S47J::Write(UiStore)), false, Scale, Edge);
			Check(TEXT("Settings > Picture > Screen edge is kept in the store and read back"), bFound && FMath::IsNearlyEqual(Edge, .03f) && FMath::IsNearlyEqual(Opts->ScreenEdge, .03f) && Scale == 1.f,
				FString::Printf(TEXT("found=%d edge=%.3f scale=%.2f"), bFound ? 1 : 0, Edge, Scale));
		}
		UiStore->SetNumberField(TEXT("screenEdge"), .2);
		UiStore->SetNumberField(TEXT("uiScale"), 2.);
		float Scale = 0.f, Edge = 0.f;
		S47FlowUiPrefs::Load(UiStore, false, Scale, Edge);
		Check(TEXT("screen edge is held to 5 % and a stored text size comes back"), FMath::IsNearlyEqual(Edge, .05f) && Scale == 2.f);
		S47FlowUiPrefs::Load(MakeShared<FJsonObject>(), true, Scale, Edge);
		Check(TEXT("an old store's Large text reads as 150 %"), Scale == 1.5f && Edge == 0.f);
		S47Style::SetUiScale(OldScale);
		S47Style::SetScreenEdge(OldEdge);
	}
	Check(TEXT("played 0"), S47Css::Played(0) == TEXT("under a minute"));
	Check(TEXT("played 59"), S47Css::Played(59) == TEXT("under a minute"));
	Check(TEXT("played 60"), S47Css::Played(60) == TEXT("1 min"));
	Check(TEXT("played 3599"), S47Css::Played(3599) == TEXT("59 min"));
	Check(TEXT("played 3600"), S47Css::Played(3600) == TEXT("1 h 0 min"));
	Check(TEXT("played 7385"), S47Css::Played(7385) == TEXT("2 h 3 min"), S47Css::Played(7385));
	FS47SaveMeta Ms; Ms.Kind = TEXT("auto"); Ms.Slot = 1;
	Check(TEXT("kind name"), S47SaveMenu::KindName(Ms) == TEXT("AUTOSAVE 2"));
	const FString W = S47SaveMenu::When(1792670700000.0); // 22 October 2026, 12:05 UTC (the hour by the local zone)
	Check(TEXT("when"), W.StartsWith(TEXT("Oct 22, ")) && W.Len() == 13, W);
 Check(TEXT("fresh title number is intact before the erasure"),SS47Title::SampleErase47(.99f,false).Opacity==1.f);
 Check(TEXT("calm title effect is a smooth unshifted fade"),FMath::IsNearlyEqual(SS47Title::SampleErase47(1.75f,true).Opacity,.5f) && SS47Title::SampleErase47(1.75f,true).Offset.IsNearlyZero());
 Check(TEXT("both title presentations leave no number at the end"),SS47Title::SampleErase47(2.7f,false).Opacity==0 && SS47Title::SampleErase47(2.7f,true).Opacity==0);
	// the opening card's five paragraphs
	Check(TEXT("opening"), FS47Opening::Paragraphs().Num() == 5 && FS47Opening::Paragraphs()[3] == TEXT("The record calls it interference."));
	// a finding's line in the notebook
	FS47Doc D;
	D.Id = TEXT("p04"); D.Page = TEXT("P04  SUPPORTED / The service copy leaves out C.\n\nThe original has A, B and C.");
	Check(TEXT("excerpt"), SS47Notebook::Excerpt(D) == TEXT("The service copy leaves out C. The original has A, B and C."), SS47Notebook::Excerpt(D));
	D.Id = TEXT("e07"); D.Transcript = FString::ChrN(140, TEXT('a')) + TEXT(" bbbbbbbbbbbbbbbbbbbb");
	Check(TEXT("excerpt cut"), SS47Notebook::Excerpt(D) == FString::ChrN(140, TEXT('a')) + TEXT("..."), SS47Notebook::Excerpt(D));
	// the pencil map's places
	FS47MapAt A; A.Spot = TEXT("highway"); A.M = 690;
	Check(TEXT("map highway"), S47AreaMap::SpotXY(A) == FVector2f(420, 261));
	A.Spot = TEXT("track"); A.T = 0.5;
	Check(TEXT("map track"), S47AreaMap::SpotXY(A).Equals(FVector2f((408 + 196) / 2.f, (360 + 372) / 2.f), 0.01f));
	FS47MapView V; V.At = A;
	Check(TEXT("map description"), S47AreaMap::Description(V).Last() == TEXT("The red cross marks me on the track to STATION 01.") && S47AreaMap::Description(V).Contains(TEXT("The old road is closed.")));
	// SARO's places (Crossing.ts, Grounds.ts)
	Check(TEXT("service road"), OnRoad(FVector(0, 0, 24.5)) && !OnRoad(FVector(0, 0, 10)));
	Check(TEXT("outside"), Outside(FVector(-20, 0, 10)) && !Outside(FVector(0, 0, 0)));
	Check(TEXT("at the motel"), AtMotel(FVector(-40, 0, 680)) && !AtMotel(FVector(-40, 0, 100)));
	Check(TEXT("highway south"), OnHighway(FVector(-25, 0, 100)) && !OnHighway(FVector(-30, 0, 680)));
	US47Main* Main = NewObject<US47Main>(); US47Flow* Flow = NewObject<US47Flow>(); Flow->M = Main;
	// Test the real apply path without a world or any writes to the user's settings file.
	Flow->Store = S47J::New();
	Check(TEXT("old settings default to head motion enabled"), S47J::Bool(Flow->Store, TEXT("headMotion"), true));
	for (const bool bMotion : { false, true })
	{
		const S47J::FObj MotionSettings = S47J::New();
		S47J::Set(MotionSettings, TEXT("headMotion"), bMotion);
		const S47J::FObj LoadedMotion = S47J::Read(S47J::Write(MotionSettings));
		Flow->bHeadMotion = S47J::Bool(LoadedMotion, TEXT("headMotion"), true);
		const FS47PauseOpts MotionOpts = Flow->Settings();
		Check(bMotion ? TEXT("head motion on survives settings JSON and pause options") : TEXT("head motion off survives settings JSON and pause options"),
			Flow->bHeadMotion == bMotion && MotionOpts.bHeadMotion == bMotion && bool(MotionOpts.OnHeadMotion));
	}
	// SIDEBAND-20261113: the two music settings default to on and full, and each of their three values survives the file and the menu
	{
		// REVIEW-20261113: on a fresh settings file, not the player's own (a machine set to "off" failed here), and the player's two
		// values put back and applied afterwards
		const FString WasReacts = Flow->MusicReacts, WasStingers = Flow->Stingers;
		const S47J::FObj Blank = S47J::New();
		Flow->MusicReacts = S47Sideband::ReactsId(S47Sideband::ModeFrom(S47J::Str(Blank, TEXT("musicReacts"), TEXT("on"))));
		Flow->Stingers = S47Sideband::StingersId(S47Sideband::ModeFrom(S47J::Str(Blank, TEXT("stingers"), TEXT("full"))));
		const FS47PauseOpts Fresh = Flow->Settings();
		Check(TEXT("old settings default to music reacts on and stingers full"), Fresh.MusicReacts == TEXT("on") && Fresh.Stingers == TEXT("full")
			&& bool(Fresh.OnMusicReacts) && bool(Fresh.OnStingers));
		bool bKept = true;
		for (const TCHAR* Id : { TEXT("on"), TEXT("soft"), TEXT("off") })
		{
			const S47J::FObj MusicSettings = S47J::New();
			const FString Sting = S47Sideband::StingersId(S47Sideband::ModeFrom(Id));
			S47J::Set(MusicSettings, TEXT("musicReacts"), Id); S47J::Set(MusicSettings, TEXT("stingers"), Sting);
			const S47J::FObj Back = S47J::Read(S47J::Write(MusicSettings));
			Flow->MusicReacts = S47Sideband::ReactsId(S47Sideband::ModeFrom(S47J::Str(Back, TEXT("musicReacts"), TEXT("on"))));
			Flow->Stingers = S47Sideband::StingersId(S47Sideband::ModeFrom(S47J::Str(Back, TEXT("stingers"), TEXT("full"))));
			const FS47PauseOpts MusicOpts = Flow->Settings();
			bKept &= Flow->MusicReacts == Id && MusicOpts.MusicReacts == Id && MusicOpts.Stingers == Sting && (Sting == TEXT("full")) == (FString(Id) == TEXT("on"));
		}
		Flow->MusicReacts = WasReacts; Flow->Stingers = WasStingers; Flow->ApplySideband();
		Check(TEXT("music reacts on, soft and off and stingers full, soft and off survive settings JSON and pause options"), bKept);
		Check(TEXT("a music setting that is no known word reads as the default"),
			S47Sideband::ModeFrom(TEXT("loud")) == S47Sideband::EMode::On && FString(S47Sideband::StingersId(S47Sideband::ModeFrom(TEXT("")))) == TEXT("full"));
	}
	Check(TEXT("old settings default to vehicle mirrors on"), S47J::Bool(Flow->Store, TEXT("vehicleMirrors"), true));
	for (const bool bMirrors : { false, true })
	{
		const S47J::FObj MirrorSettings = S47J::New();
		S47J::Set(MirrorSettings, TEXT("vehicleMirrors"), bMirrors);
		Flow->bVehicleMirrors = S47J::Bool(S47J::Read(S47J::Write(MirrorSettings)), TEXT("vehicleMirrors"), true);
		const FS47PauseOpts MirrorOpts = Flow->Settings();
		Check(bMirrors ? TEXT("vehicle mirrors on survive settings JSON and pause options") : TEXT("vehicle mirrors off survive settings JSON and pause options"),
			Flow->bVehicleMirrors == bMirrors && MirrorOpts.bVehicleMirrors == bMirrors && bool(MirrorOpts.OnVehicleMirrors));
	}
	S47J::Set(Flow->Store, TEXT("picture"), TEXT("off"));
	const FString SettingsBefore = S47J::Write(Flow->Store);
	Flow->ApplyPicture(TEXT("  CARPENTER  "), false);
	Check(TEXT("runtime override applies normalized look without saving"), Flow->Picture == TEXT("carpenter") && S47J::Write(Flow->Store) == SettingsBefore);
	Flow->PictureStrength = 0.f;
	Flow->ApplyPicture(Flow->Picture, false);
	Check(TEXT("zero strength retains selected look and saved preference"), Flow->Picture == TEXT("carpenter") && Flow->PictureStrength == 0.f && S47J::Write(Flow->Store) == SettingsBefore);
	for (const FString& Id : S47Picture::Ids())
	{
		const auto Settings = S47J::New();
		S47J::Set(Settings, TEXT("picture"), Id); S47J::Set(Settings, TEXT("pictureStrength"), 0.35);
		const auto Loaded = S47J::Read(S47J::Write(Settings));
		Flow->PictureStrength = S47Picture::Strength(float(S47J::Num(Loaded, TEXT("pictureStrength"), 1)));
		Flow->ApplyPicture(S47J::Str(Loaded, TEXT("picture")), false);
		Check(*FString::Printf(TEXT("%s look and strength survive settings JSON"), *Id), Flow->Picture == Id && FMath::IsNearlyEqual(Flow->PictureStrength, 0.35f));
	}
	Flow->Carry = S47J::New(); S47J::Set(Flow->Carry,TEXT("unported"),TEXT("preserved"));
	for (const TCHAR* K : {TEXT("ev:boy"),TEXT("mark:boy@9000"),TEXT("tr:out1"),TEXT("ln:reel")}) Main->TownSeen.Add(K);
	const auto Saved = S47J::Read(S47J::Write(Flow->GameState())); const auto Town = S47J::Strs(Saved,TEXT("town"));
	Check(TEXT("radio and trip findings survive save JSON"), Town.Num() == 4 && Town.Contains(TEXT("ev:boy")) && Town.Contains(TEXT("tr:out1")) && S47J::Str(Saved,TEXT("unported")) == TEXT("preserved"));
	Main->Audio = NewObject<US47Audio>(); Main->Radio = MakeShared<FS47Radio>(Main->Audio); Main->ResetRadio(3 * 3600);
	Check(TEXT("heard boy and old reel prevent a repeat after restore"), Main->Radio->bBoyCalled && !Main->Radio->Receivers.Num());
	Main->TripRadio.Reset(); Main->Radio.Reset();
	// LAG-AUTOSAVE-20261123: a routine autosave 3 s after the last save waits, at 10 s it goes; a milestone and spacing 0 never wait;
	// the receiver's six requests in 1.4 s (08:13:57) are one write
	Check(TEXT("routine autosaves wait out the spacing after the last save written"), !RoutineAutosaveDue(103., 100., 10., false) && RoutineAutosaveDue(110., 100., 10., false)
		&& RoutineAutosaveDue(100.5, 100., 10., true) && RoutineAutosaveDue(100.5, 100., 0., false) && RoutineAutosaveDue(0., -1e9, 10., false));
	{
		int32 Writes = 0; double Last = -1e9;
		for (const double T : { 837., 837.2, 837.5, 837.9, 838.1, 838.4 }) if (RoutineAutosaveDue(T, Last, 10., false)) { ++Writes; Last = T; }
		Check(TEXT("six routine requests in 1.4 s are one write"), Writes == 1);
	}
	// AUTOSAVE-GAP-20261124: the policy as a stream of requests, one frame each 0.1 s (Sim: when each save is written; a milestone at the
	// times in Ms, routine requests every Every seconds from 0 until Until, a quit at Quit)
	{
		const auto Sim = [](double Gap, double Every, double Until, TArray<double> Ms, double Quit, double End)
		{
			TArray<double> Saves; double Last = -1e9, MSince = -1; bool bPending = false;
			double NextReq = 0;
			for (int32 I = 0; I <= int32(End * 10); ++I)
			{
				const double T = I / 10.;
				if (Every > 0 && T <= Until && T + 1e-6 >= NextReq) { bPending = true; NextReq += Every; }
				for (const double Mt : Ms) if (FMath::Abs(T - Mt) < .05) { bPending = true; if (MSince < 0) MSince = T; }
				const bool bForce = Quit >= 0 && FMath::Abs(T - Quit) < .05;
				if (AutosaveDue(T, Last, bPending, Gap > 0 ? MSince : (MSince >= 0 ? T : -1.), Gap, 10., bForce)) { Saves.Add(T); Last = T; bPending = false; MSince = -1; }
			}
			return Saves;
		};
		const TArray<double> Routine = Sim(90., 10., 600., {}, -1., 600.);
		bool bSpaced = Routine.Num() == 7;
		for (int32 I = 1; I < Routine.Num(); ++I) bSpaced &= FMath::IsNearlyEqual(Routine[I] - Routine[I - 1], 90., .15);
		Check(TEXT("routine requests every 10 s give saves 90 s apart (gap 90)"), bSpaced);
		const TArray<double> One = Sim(90., 0., 0., { 200. }, -1., 260.);
		Check(TEXT("a milestone is written within its 4 s settle, not after the gap"), One.Num() == 1 && One[0] >= 200. && One[0] <= 204.2);
		const TArray<double> Two = Sim(90., 0., 0., { 200., 203. }, -1., 260.);
		Check(TEXT("two milestones 3 s apart are one save"), Two.Num() == 1 && Two[0] <= 204.2);
		const TArray<double> Burst = Sim(90., 0., 0., { 10., 20., 30., 40. }, -1., 100.);
		Check(TEXT("milestones never come closer than 15 s"), Burst.Num() >= 2 && [&] { for (int32 I = 1; I < Burst.Num(); ++I) if (Burst[I] - Burst[I - 1] < 14.9) return false; return true; }());
		const TArray<double> Quit = Sim(90., 10., 600., {}, 125., 130.);
		Check(TEXT("quitting writes the waiting request at once"), Quit.Num() == 3 && FMath::IsNearlyEqual(Quit.Last(), 125., .15));
		const TArray<double> Old = Sim(0., 10., 100., {}, -1., 100.);
		Check(TEXT("s47.save.MinGap 0 keeps the old spacing (a save each 10 s request)"), Old.Num() == 11);
		Check(TEXT("nothing asked, nothing written; a forced write still needs a request"), !AutosaveDue(500., 0., false, -1., 90., 10., true));
		// the save picture: off as before; on, a routine or milestone save never captures while the player plays
		Check(TEXT("ThumbAsync 0 keeps the old picture rule"), !ThumbCaptureNow(false, false, true, true, 60., 0.) && ThumbCaptureNow(false, false, false, true, 60., 0.) && ThumbCaptureNow(false, false, true, true, 130., 0.));
		Check(TEXT("ThumbAsync 1: a milestone reuses, a 5-minute-old picture waits for 2 s without input, manual and first saves capture"),
			!ThumbCaptureNow(true, false, false, true, 60., 10.) && !ThumbCaptureNow(true, false, true, true, 400., .5) && ThumbCaptureNow(true, false, true, true, 400., 3.)
			&& ThumbCaptureNow(true, true, false, true, 1., 0.) && ThumbCaptureNow(true, false, true, false, 0., 0.));
		// REVIEW2-20261124: the default gap, the first save after a load, a flush, a menu over the screen, the routine milestones
		Check(TEXT("s47.save.MinGap defaults to 45 s"), FMath::IsNearlyEqual(CVarAutosaveMinGap->GetFloat(), 45.f) || (CVarAutosaveMinGap->GetFlags() & ECVF_SetByMask) > ECVF_SetByConstructor);
		const TArray<double> R45 = Sim(45., 10., 300., {}, -1., 300.);
		bool b45 = R45.Num() >= 6;
		for (int32 I = 1; I < R45.Num(); ++I) b45 &= FMath::IsNearlyEqual(R45[I] - R45[I - 1], 50., .15) || FMath::IsNearlyEqual(R45[I] - R45[I - 1], 45., .15);
		Check(TEXT("gap 45: routine requests every 10 s give a save about every 45-50 s"), b45);
		Check(TEXT("ThumbAsync 1: the first save after a load and a flush with a 30 s old picture capture whatever the input; not under a menu"),
			ThumbCaptureNow(true, false, true, true, 1., 0., true) && ThumbCaptureNow(true, false, true, true, 31., .1, false, true) && !ThumbCaptureNow(true, false, true, true, 10., .1, false, true)
			&& !ThumbCaptureNow(true, false, true, true, 31., .1, true, true, true) && !ThumbCaptureNow(false, false, true, true, 31., .1, true, true));
		FMilestoneMark MkA, MkB;
		TArray<const TCHAR*> MsGot;
		MilestonesBetween(MkA, MkB, MsGot);
		const bool bNone = MsGot.Num() == 0;
		MkB.Findings = 1; MkB.Developed = 1; MkB.Wall = 7; MkB.Torn = 1; MkB.bRepairing = true;
		MilestonesBetween(MkA, MkB, MsGot);
		TArray<const TCHAR*> Down; FMilestoneMark MkC = MkB; MkC.Wall = 3; MkC.Torn = 0; MkC.bRepairing = false;
		MilestonesBetween(MkB, MkC, Down);
		Check(TEXT("routine milestones: a finding, a photo developed, the wall changed, a telex torn off, a repair begun; a pin down is one too, a tray emptied or a repair ended is not"),
			bNone && MsGot.Num() == 5 && Down.Num() == 1 && FCString::Strcmp(Down[0], TEXT("wall pin")) == 0);
	}
	return bOk;
}

// ---------- the developer screen ----------

FString US47Flow::DevDir() { return FPaths::ProjectSavedDir() / TEXT("DevStarts"); }

void US47Flow::DevRelaunch(const FString& Args)
{
	// A fresh process with the same flags the contracts use, in the developer case (never saved).
	// Packaged: the binary with the project name, as Signal47.sh starts it; in the editor: -game.
	const FString Exe = FPlatformProcess::ExecutablePath();
	FString Lead = FApp::GetProjectName();
	if (GIsEditor || FPaths::GetCleanFilename(Exe).StartsWith(TEXT("UnrealEditor"))) Lead = FString::Printf(TEXT("\"%s\" -game"), *FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath()));
	FString Keep, UserDir;
	if (FParse::Value(FCommandLine::Get(), TEXT("UserDir="), UserDir)) Keep = FString::Printf(TEXT(" -UserDir=\"%s\""), *UserDir);
	const FString Line = FString::Printf(TEXT("%s -S47Case=0 -S47Relaunched %s%s"), *Lead, *Args, *Keep);
	UE_LOG(LogS47Flow, Display, TEXT("S47: developer start: %s %s"), *Exe, *Line);
	FProcHandle P = FPlatformProcess::CreateProc(*Exe, *Line, true, false, false, nullptr, 0, nullptr, nullptr);
	if (!P.IsValid()) { M->UI->Toast(TEXT("The developer start could not launch a new game process."), 5); return; }
	FPlatformProcess::CloseProc(P);
	UKismetSystemLibrary::QuitGame(M->Hud, M->Hud ? M->Hud->GetOwningPlayerController() : nullptr, EQuitPreference::Quit, false);
}

void US47Flow::DevSave()
{
	if (M->Mode != EMode::Play || bStarting) return;
	const S47J::FObj State = GameState();
	if (!State.IsValid()) { M->UI->Toast(TEXT("No start point: the night has no state to keep yet."), 3); return; }
	const FString Area = M->World ? M->World->Area : FString(TEXT("night"));
	const FString Name = FString::Printf(TEXT("%s %s %s %s"), *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H%M%S")),
		*M->Story->ClockText(false).Replace(TEXT(":"), TEXT("")), *M->Story->ChapterKey, *Area);
	const FString File = DevDir() / (Name.TrimStartAndEnd() + TEXT(".json"));
	if (!FFileHelper::SaveStringToFile(S47J::Write(State, true), *File)) { M->UI->Toast(TEXT("The start point could not be written."), 4); return; }
	UE_LOG(LogS47Flow, Display, TEXT("S47: developer start point saved %s"), *File);
	M->UI->Toast(FString::Printf(TEXT("Developer start point kept: %s, %s. Title > Developer lists it."), *M->Story->ClockText(false), *Area), 4);
}

void US47Flow::OpenDev()
{
	if (bStarting || M->UI->Modal()) return;
	TArray<FS47DevEntry> E;
	const auto Add = [this, &E](const TCHAR* Group, const TCHAR* Label, const TCHAR* Note, const FString& Args)
	{ E.Add({ Group, Label, Note, [this, Args] { DevRelaunch(Args); } }); };
	Add(TEXT("Freeform"), TEXT("Test run"), TEXT("a new Freeform game where nothing is saved; F10 starts any event"), TEXT("-S47Freeform"));
	Add(TEXT("Freeform"), TEXT("Test run, the night by its own rules at x15"), TEXT("what a developer run otherwise switches off is on; F10 changes the speed"), TEXT("-S47Freeform -S47NaturalNight=15"));
	// STORY-OUT-20261123 (slice 4): the Story evening's four starts (-S47Evening=commute, diner, parking, phone) and the night's
	// "The event" (-S47EveningTimeline -S47Jump=event) are gone from this screen; a developer start is a Freeform one.
	// F9's own start points, newest first: loaded in this process into the developer case.
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(DevDir() / TEXT("*.json")), true, false);
	Files.Sort([](const FString& A, const FString& B) { return A > B; });
	for (int32 i = 0; i < Files.Num() && i < 24; ++i)
	{
		const FString Path = DevDir() / Files[i];
		E.Add({ TEXT("Your start points (F9)"), FPaths::GetBaseFilename(Files[i]), TEXT("load"), [this, Path]
		{
			FString Text;
			const S47J::FObj State = FFileHelper::LoadFileToString(Text, *Path) ? S47J::Read(Text) : S47J::FObj();
			M->UI->Close(true);
			if (!State.IsValid()) { M->UI->Toast(TEXT("That start point could not be read."), 4); return; }
			M->UI->RemoveScreen(TitleEl); TitleEl.Reset();
			FStart S; S.CaseId = 0; S.bDev = true; S.State = State;
			StartGame(S);
		} });
	}
	if (Files.IsEmpty()) E.Add({ TEXT("Your start points (F9)"), TEXT("None yet"), TEXT("F9 in a night"), [] {} });
	TSharedRef<SS47Dev> El = SNew(SS47Dev).Entries(E).OnBack([this] { M->UI->Close(true); });
	M->UI->Open(El, [this] { if (M->Mode == EMode::Title) ShowTitleAgain(); });
	FSlateApplication::Get().SetKeyboardFocus(El);
	UE_LOG(LogS47Flow, Display, TEXT("S47: developer screen with %d entries, %d start points"), E.Num(), Files.Num());
}

bool US47Flow::ValidJournalHint(const FString& Id)const
{
 if(!M||!M->Story)return false;
 // Story task keys identify the current chapter and visible task, never future facts.
 const auto Tasks=M->Story->Tasks();
 for(int32 I=0;I<Tasks.Num();++I)if(Id==FString::Printf(TEXT("story/0/%08x"),FCrc::StrCrc32(*Tasks[I].Text)))return true;
 return false;
}
bool US47Flow::ValidJournalEntry(const FString& Id)const
{return FS47Journal::Guide(Id)||(M&&M->Story&&M->Story->Docs().ContainsByPredicate([&](const FS47Doc& D){return D.Id==Id;}));}
int32 US47Flow::JournalHintLevel(const FString& Id)const{return M&&M->IsFreeform()&&M->Freeform?M->Freeform->JournalHintLevel(Id):Journal.Hints.FindRef(Id);}
int32 US47Flow::RevealJournalHint(const FString& Id){if(M&&M->IsFreeform()&&M->Freeform)return M->Freeform->RevealJournalHint(Id);if(!ValidJournalHint(Id))return 0;int32& L=Journal.Hints.FindOrAdd(Id);L=FMath::Min(3,L+1);RequestAutosave(false);return L;}
bool US47Flow::JournalEntryRead(const FString& Id)const{return M&&M->IsFreeform()&&M->Freeform?M->Freeform->JournalEntryRead(Id):Journal.Read.Contains(Id);}
void US47Flow::MarkJournalEntryRead(const FString& Id){if(M&&M->IsFreeform()&&M->Freeform){M->Freeform->MarkJournalEntryRead(Id);return;}if(ValidJournalEntry(Id)&&!Journal.Read.Contains(Id)){Journal.Read.Add(Id);RequestAutosave(false);}}
