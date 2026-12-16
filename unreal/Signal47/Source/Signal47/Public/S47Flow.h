#pragma once

#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Journal.h"
#include "S47Saves.h"
#include "S47Graphics.h"
#include "S47SaroSave.h"
#include "S47UI.h"
#include "UObject/Object.h"
#include "S47Flow.generated.h"

class US47Main;
class ACameraActor;
class UAudioComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class FS47Opening; struct FS47SaveMenuOpts; struct FS47PaleBody;

// The game's flow from web/src/main.ts: the title (boot, showTitle, ungate, the title camera),
// the opening card and a new night (requestNewNight, startGame and the order it puts a save
// back in), leaving a night (leavePlay, toTitle), the pause menu and the settings it shares
// with the title (openPause, settings(), the store), the saves (requestAutosave, flushAutosave,
// writeSave, autosaveNow, saveBlock, placeName, captureThumb), the notebook's keys and its map,
// kit and people (the chapter card went with the chapters, STORY-OUT-20261123).
//
// The parts of story/Prologue.ts that belong to saving are here as well (composeCase, the saved
// case's shape, checkpointName, saveBlock, snapshotCase, openNotebook), as they read the host
// (AS47Story) from outside; the host keeps its OnCheckpoint hook, which this sets.
//
// What main.ts saves for the night's systems that are not in the Unreal version yet (the truck,
// the time away, the odometer, and in the case the threads, the array and Hondo's telex) is kept
// from the save that was opened and written back unchanged, so a save from the web version keeps
// its fields. The night's layer (S47Night: the flashlight, townSeen, the seen log, the curve, the
// album) writes its own and is put back in startGame's order.
UCLASS()
class SIGNAL47_API US47Flow : public UObject
{
	GENERATED_BODY()

public:
	void Init(US47Main* InM);
	// boot(): the title, or straight into play when the game is started with a test flag
	// (-S47...; -S47Title forces the title, -S47Case=N plays case N)
	void Boot();
	// main.ts step() for the flow: the title camera; then flushAutosave after the frame
	void Step(double Dt);

	// ---------- saving (main.ts) ----------
	// AUTOSAVE-GAP-20261124: Why names a milestone for the save's log line (empty: "checkpoint" for a milestone, "routine" otherwise)
	void RequestAutosave(bool bMilestone, const FString& Why = FString());
	void FlushAutosave();
	void FlushPendingAutosave(const TCHAR* Why); // AUTOSAVE-GAP-20261124: a request still waiting out s47.save.MinGap is written now (pause)
	// REVIEW2-20261124: a routine event that matters (a case piece filed, ...) asks for a save as a milestone does (written about 4 s after,
	// no new save generation); in play only, as RequestAutosave
	void MarkSaveMilestone(const FString& Why);
	bool AutosaveNow(FString* OutError = nullptr);
	TOptional<FS47SaveMeta> WriteSave(const FString& Kind, int32 Slot, FString& OutError);
	FString SaveBlock() const;                 // why the game cannot be saved now; empty when it can
	FString FreeformSaveBlock() const;         // Freeform's own reasons, for developer runs too: SaveBlock says a developer run never saves
	// SAVE-SARO-20261108 (S47SaroSave.h): the log is filed at the station, and an autosave is written each time the player leaves it
	FString ManualSaveBlock() const;           // the save menu's: in Freeform, anywhere but inside SARO; then SaveBlock
	void DepartingByTruck();                   // US47World::StartTrip, before the trip begins: a departure in a vehicle
	void DevDeparture();                       // F10: armed as if the player had been inside a while; the departure shows its mark
	const FString& DepartureNote() const { return DepartureText; } // what became of the last departure
	FString PlaceName() const;                 // the place on a save's card
	FString PlaceName(const FVector& P) const; // placeName(p): the place of a point (the truck's, in the cab)
	FString CaptureThumb();                    // 192 x 108 JPEG of the player's view
	// SAVE-THUMB-20261125 (s47.save.AsyncThumb): how a save gets its picture. Reuse: the last one; Now: CaptureThumb in the save's frame
	// (the GPU readback holds the frame); Later: the last one now, and a capture whose copy is read back over the next frames (no wait),
	// the picture for the saves after it. Pure, for the self test.
	enum class EThumbWay : uint8 { Reuse, Now, Later };
	static EThumbWay ThumbWay(bool bAsyncReadback, bool bCaptureWanted, bool bManual, bool bHave, bool bCovered, bool bBusy, double Age);
	static bool ThumbReadbackSelfTest(TArray<FString>& Out);
	S47J::FObj GameState();                    // the GameState a save holds (writeSave)

	// ---------- the case (story/Prologue.ts) ----------
	S47J::FObj SnapshotCase() const;           // null: only the chapters kept a case (STORY-OUT-20261123)
	FString CheckpointName() const;            // 'start' | 'residual' | 'chapter1' ...
	FString GameSaveBlock() const;             // Prologue.saveBlock
 int32 JournalHintLevel(const FString& Id) const;
 int32 RevealJournalHint(const FString& Id);
 bool JournalEntryRead(const FString& Id) const;
 void MarkJournalEntryRead(const FString& Id);
	void OpenNotebook();                       // Prologue.openNotebook with main.ts's extras

	// ---------- the flow ----------
	void ShowTitle();
	void ShowTitleAgain();
	// The developer screen (SS47Dev.h): start points by relaunching with the test flags, and F9's own.
	void OpenDev();
	void DevRelaunch(const FString& Args);
	void DevSave();
	static FString DevDir();
	void RequestNewNight(int32 InCaseId, bool bReplace = false);
	void RequestNewFreeform(bool bStory = false);
	void OpenSave(const FS47SaveMeta& Meta);
	struct FStart { int32 CaseId = 0; double Playtime = 0; S47J::FObj State; FString Jump; bool bDev = false; bool bReplaceCase = false; bool bFreeform = false; bool bLethal = false; bool bMidnight = false; bool bCountyFloor = false; };
	void StartGame(const FStart& O);
	void StartMidnight(bool bCountyFloor=false);
	void StartLastBroadcast();
	bool SelectMidnightFromTitleForTest();
	bool SelectCountyDeskFromTitleForTest();
	void StopMidnight();
	void LeavePlay();
	void ToTitle();
	void OpenPause();
	FS47PauseOpts Settings();
	/** main.ts stopNarration(except): readAloud, the narrator, Earl and the character voices stop, all but Except. */
	void StopNarration(const void* Except);

	// what the save holds of the night's systems not ported yet (the hooks to give them back once they are)
	TFunction<S47J::FObj()> SaveBoard;                // story/caseBoard.ts layout: { pos: { id: [x, y] } }
	TFunction<void(const S47J::FObj&)> LoadBoard;     // given the case's board when a save is opened (afterPrologue's boardSave)
	// the notebook's kit: the field camera (chapter one's FieldCamera.have) and the album's roll (core/album.ts rollText)
	TFunction<bool()> HaveCamera;
	TFunction<FString()> RollText;

	FS47SaveStore Saves;
	int32 CaseId = 0;               // the case being played, 0 before a night starts
	bool bDevRun = false;           // a run that is never saved
	bool bStarting = false;         // between Start or Continue and the first playable frame
	bool bRestoringNow = false;
	bool bPendingAuto = false;
	S47J::FObj Restoring;           // the save being opened; the chapters read their case from it
	S47J::FObj Carry;               // the save that was opened, for the fields this version does not write

	// the settings (main.ts store), as they are now
	float Volume = 0.8f, MusicLevel = 0.7f, RadioLevel = 1.f, Sens = 1.f, PadLookSpeed = 1.f, BaseFov = 70.f, UiScale = 1.f, ScreenEdge = 0.f; // UI-TV-20261115: uiScale, screenEdge
	// SIDEBAND-20261113: "Music reacts" on | soft | off, and "Stingers" full | soft | off (S47Sideband.h)
	FString MusicReacts = TEXT("on"), Stingers = TEXT("full");
	void ApplySideband(); // to the session's music system, once it is there (US47Main::InitRadio calls it too)
	bool bInvertY = false, bPadInvertY = false, bLargeText = false, bCalmFlash = false, bStillShots = false, bHeadMotion = true, bAbductOn = true;
	bool bCameraMoments = true;   // N1110: the short snaps of the view in events (FS47CameraMoment; settings "cameraMoments")
	bool bLocationCards = true;   // UI-20261112 (Tom): the place's name typed out on arriving (S47LocationCards; settings "locationCards")
	bool bCharacters = true, bArtBell = true, bRadioCast = true; // (VOICE-CLONES-20261122: no Serling narrator, so no 'serlingNarrator')
	bool bVehicleMirrors = true;   // the Jeep's live mirrors (settings "vehicleMirrors"; -S47Mirrors=0/1 for this run only)
	FString Quality = TEXT("high"), Picture = TEXT("carpenter");
	FS47GraphicsSettings Graphics; // device preferences, separate from case saves
	float PictureStrength = 1.f;   // film/tape blend; zero keeps the selected look for later
	float Brightness = 0.5f;        // the Unreal version's own: the light into the tone curve (0..1, .5 as made)

	// tests (-S47Open=<view>): opening, save, load, settings, card
	bool OpenTestView(const FString& View);

	// self test: the pieces that work without the world
	static bool SelfTest(TArray<FString>& Out);
	// GATE-FREEFORM-20261124 (Tom 24 Nov, «ja flytt og fjern»): the merge gate's self check (-S47SelfTest -S47SmokeTest, no -S47Title) plays
	// its seconds on a Freeform developer game, as -S47Freeform does; the old Story prologue is no longer its test start. Boot and
	// AS47HUD::FinishSmokeTest's session line read the same rule.
	static bool SelfCheckOnFreeform(const TCHAR* Cmd);
	virtual void BeginDestroy() override;

private:
	bool bPendingFreshThumb = false, bReuseThumb = false;
	// AUTOSAVE-GAP-20261124 (s47.save.MinGap): when the waiting request began, its first milestone (-1: none), how many requests and
	// which milestones it holds; what the play state was at the last save (its changes are milestones: pay or purchase, a card registered,
	// a repair, a new day or a rest, coming back into SARO); how the last save's picture was got (for the log line)
	double PendingSince = -1, MilestoneSince = -1;
	int32 PendingRequests = 0;
	TArray<FString> PendingWhy;
	// REVIEW2-20261124: and the routine events that matter: a finding (evidence, a registered photo, a claim, a case record), a photo
	// developed, the darkroom wall changed (a pin up or down), a telex sheet torn off, a repair begun at a cabinet (MilestonesBetween)
	struct FMilestoneMark { const void* Session = nullptr; int32 Cash = 0, Loan = 0, Day = 0, Registered = 0, Repaired = 0, Findings = 0, Developed = 0, Torn = 0; uint32 Wall = 0; double Clock = 0; bool bInside = false, bRepairing = false; };
	static void MilestonesBetween(const FMilestoneMark& Was, const FMilestoneMark& Now, TArray<const TCHAR*>& Out); // pure, for the self test
	FMilestoneMark MilestoneMark;
	FString LastThumbHow;
	void MarkMilestone(const FString& Why, double Now);
	void WatchMilestones(double Now);
	FMilestoneMark MilestoneNow() const;
	void WriteAutosave(const TCHAR* How);
	void ClearPendingAutosave();
	// SAVE-SAFETY-20261117: the last autosave failure said on screen, and when (the same one is not toasted again for 5 minutes)
	FString AutoFailSaid;
	double AutoFailSaidAt = -1e9;
	void AutosaveFailed(const FString& Err);
	// LOAD CASE -> ARCHIVE in a load menu (bHideStory: its refresh leaves out the old Story saves, as the list it refreshes did)
	void AddArchive(FS47SaveMenuOpts& S, bool bHideStory = false);
	FString LastThumb; int32 LastThumbCase = 0; double LastThumbAt = 0;
	// SAVE-THUMB-20261125: the picture on its way back from the GPU (S47Flow.cpp), at most one; Step picks it up
	struct FThumbReadback;
	TSharedPtr<FThumbReadback, ESPMode::ThreadSafe> ThumbReadback;
	bool bThumbsClosed = false; // REVIEW4-20261125: set at the engine's exit (OnEnginePreExit): no new readback
	bool AimThumbCapture();      // the target and the capture made once, aimed at the eye, the scene drawn (queued); false: none
	bool BeginThumbCapture();    // AimThumbCapture and the copy to a readback queued; false when it could not start
	void StepThumbReadback();    // the readback polled on the render thread; the picture taken into LastThumb once it is there
	void DropThumbReadback();    // the readback let go on the render thread
	// SAVE-SARO-20261108: the departure from SARO and its autosave
	FS47SaroDeparture Departure;
	const void* DepartureSession = nullptr;
	FString DepartureText, DepartureWaitSaid;
	bool bDepartureShow = false;
	FS47SaroDeparture::FIn DepartureIn(double Dt) const;
	bool DepartureLive() const;
	void StepDeparture(double Dt);
	bool FileDeparture(bool bLastChance);
 FS47Journal Journal;
 bool ValidJournalHint(const FString& Id) const;
 bool ValidJournalEntry(const FString& Id) const;
	UPROPERTY() TObjectPtr<US47Main> M;
	UPROPERTY() TObjectPtr<ACameraActor> TitleCamera;
	UPROPERTY() TObjectPtr<UAudioComponent> Music;
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> ThumbCapture;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> ThumbTarget;
	TSharedPtr<class SWidget> TitleEl;
	bool bInRadioStudio = false;
 TSharedPtr<class FS47TitleEraseSound> TitleEraseSound;
 float TitleEraseResume=0;
 void RememberTitleErasure();
 void StoryTitleTest(double Dt);
 int32 StoryTitleTestStage=0;
 double StoryTitleTestT=0;
 int32 TitleEraseStarts=0;

	TSharedPtr<FS47Opening> Opening;
	bool bDeathShown = false;
	bool bSoundUnlocked = false;    // audio.ctx: the first key or click on the title (or a night) has been
	S47J::FObj Store;               // main.ts store, kept in Saved/SaveGames/settings.json

	// main.ts store
	void LoadStore();
	void StoreSet(const TCHAR* K, const TSharedPtr<class FJsonValue>& V);
	void StoreSet(const TCHAR* K, double V);
	void StoreSet(const TCHAR* K, bool V);
	void StoreSet(const TCHAR* K, const FString& V);
	// the settings applied (applyQuality, applyPicture, resize, the levels)
	void ApplyQuality(const FString& Q);
	void ApplyGraphics(const FS47GraphicsSettings& Settings, bool bSave = true);
	void ApplyPicture(const FString& P, bool bChosen = true);
	void ApplyLook();
	void ApplyBrightness();
	FS47PauseOpts PauseStatus(FS47PauseOpts O) const; // the pause menu's status and tonight's card
	void ApplyVolume();
	void MenuMusic();
	void StopMusic(float Fade);
	// AMBIENT2-20261116 (Tom 16 Nov: «Mellom bølgene» on the title screen): INVASION's still bed, looped, when it is staged
	TSharedPtr<class FS47MediaSource> TitleBed;
	TSharedPtr<class FS47GainNode> TitleBedLevel;
	void StopTitleBed(float Fade);
	void TitleCam(double T);
	bool MenuShotCam(double T, FVector& From, FVector& Look, float& Fov); // MENU-SHOTS-20261202
	bool bMenuShotFade = false;
	// MENU-SHOTS2-20261202: the shots' own clock (held while the opening card or a panel is up), and the menu-only lights: the desk's
	// warm lamp in the window shot, the dishes' red lamps, the cool fill from the side. Made on the title, gone before play.
	double MenuShotClock = 0, MenuShotLastT = -1;
	TWeakObjectPtr<class UPointLightComponent> MenuDeskLight;
	TWeakObjectPtr<class UDirectionalLightComponent> MenuRimLight;
	TArray<TWeakObjectPtr<class UStaticMeshComponent>> MenuBeaconBalls;
	TArray<TWeakObjectPtr<class UPointLightComponent>> MenuBeaconLights;
	void MenuShotLights(bool bInside, int32 Shot, const FVector& Eye, const FVector& Aim, double T);
	// MENU-SHOTS3-20261202: the window shot's desk lamp, cup, file and pen (menu only, placed once, gone before play)
	TArray<TWeakObjectPtr<class UStaticMeshComponent>> MenuDeskProps;
	int32 MenuShotLastShot = -1, MenuBeaconSaidShot = -1;
	FString MenuShotCapDir;
	bool bMenuShotCapRead = false;
	TSet<int32> MenuShotCapDone;
	double MenuShotCapStarted = -1;
	bool bMidnightRebased = false;
	void MenuShotClear();
	void StartSaveCompatTicker();
	static FVector MenuBeaconAt(const class FS47DishArray& D, int32 I); // MENU-SHOTS3-20261202
	// MENU-TALL-20261203 (Tom 2 Dec, s47.menu.TallWatch): the Tall One standing out at the array's fence in the window shot, only its
	// outline and its eyes' glint; built the first time it is wanted, hidden in every other shot, gone with the menu's other things.
	TSharedPtr<FS47PaleBody> MenuTall;
	TWeakObjectPtr<class AS47Web> MenuTallScene;
	FVector MenuTallFeet = FVector::ZeroVector, MenuTallEyeKey = FVector::ZeroVector, MenuTallAimKey = FVector::ZeroVector;
	double MenuTallYaw = 0, MenuTallSince = -1;
	uint32 MenuTallSeed = 0;
	bool bMenuTallPlaced = false, bMenuTallFailed = false, bMenuTallShown = false;
	TWeakObjectPtr<class UPointLightComponent> MenuTallRim; // MENU-TALL2-20261203: its faint cold backlight (lighting channel 1: it alone)
	void MenuTallWatch(bool bShot, const FVector& EyeMid, const FVector& AimMid, float FovV, const FVector& EyeNow, double T, int32 Cycle);
	bool MenuTallPlace(const FVector& EyeMid, const FVector& AimMid, float FovV);
	void MenuTallClear();
	void TitleView(bool bOn);
	void PlayInput();
	void DoorChanged(const FString& Id, bool bOpen);
	void Activation(bool bActive);
	void RequestTitle(TFunction<void()> Resume);
	FDelegateHandle ActivationHandle;
	// REVIEW2-20261124: the window's close and the engine's exit write what waits (ExitSave); the save picture's rule on a flush
	FDelegateHandle CloseHandle, PreExitHandle;
	TWeakObjectPtr<class UGameViewportClient> CloseViewport;
	bool bExitSaved = false, bThumbFlush = false, bNoThumbCapture = false;
	void OnCloseRequested(class FViewport* Viewport);
	void OnEnginePreExit();
	void ExitSave(const TCHAR* Why);
	FS47NbExtras NotebookExtras() const;
public:
	// The case board reads the same view the map draws (bearings, pins).
	FS47MapView MapView() const;
private:
	FS47MapAt MapAt() const;
	TArray<FS47KitItem> KitItems() const;
	TArray<FS47PersonCard> PeopleItems() const;
	TArray<FString> TownSeen() const;          // what the save that was opened has from Caliche (town)
	void StartStory(const FString& Checkpoint);
	void FadeInSoon(float Secs);
	UWorld* GameWorld() const;
};

// MENU-SHOTS-20261202: true while s47.ui.MenuShots has the title camera inside SARO's control room (its indoor parts then show on the title)
namespace S47MenuShots { bool Inside(); }
