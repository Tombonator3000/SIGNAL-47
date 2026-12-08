#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "S47BoardRules.h"
#include "S47Seen.h"
#include "S47Session.h"
#include "UObject/Object.h"
#include "S47Main.generated.h"

class AS47Web;
class AS47Story;
class AS47HUD;
class AS47Walker;
class US47Audio;
class US47Inter;
class US47UI;
class US47FieldCamera;

// What the web version's main.ts holds in its boot() closure and hands to every module as its
// deps: the world, the story host (the prologue, as Prologue.ts is the host of the chapters),
// the screen, the sound, the things that can be used and the player. A ported module keeps a
// pointer to this and reaches the rest through it (M->Web, M->UI, M->Audio ...), so it reads
// as its TypeScript did (this.d.ui.toast(...) is M->UI->Toast(...)).
//
// The systems main.ts builds and steps one after another (the night's curve, the radio, the
// album, the saves ...) are added here as they are ported, with their step in Step().
UCLASS()
class SIGNAL47_API US47Main : public UObject
{
	GENERATED_BODY()

public:
	static US47Main* Get(const UObject* WorldContext);

	UPROPERTY() TObjectPtr<AS47Web> Web;
	UPROPERTY() TObjectPtr<AS47Story> Story;  // Prologue.ts: the host of the chapters
	UPROPERTY() TObjectPtr<AS47HUD> Hud;
	UPROPERTY() TObjectPtr<AS47Walker> Player;
	UPROPERTY() TObjectPtr<US47Audio> Audio;
	UPROPERTY() TObjectPtr<US47Inter> Inter;
	UPROPERTY() TObjectPtr<US47UI> UI;
	UPROPERTY() TObjectPtr<class US47World> World;   // world/World.ts: areas and trips
	// main.ts's flow: the title, the saves, the pause menu, the notebook (S47Flow.h)
	UPROPERTY() TObjectPtr<class US47Flow> Flow;
	// main.ts requestAutosave: progress asks for an autosave (milestone: a new generation, as a
	// chapter or an area begins); it is written after the frame, once the game may be saved
	void RequestAutosave(bool bMilestone = false);
	void MarkSaveMilestone(const FString& Why); // REVIEW2-20261124: US47Flow::MarkSaveMilestone
	UPROPERTY() TObjectPtr<US47FieldCamera> FieldCamera; // core/FieldCamera.ts (made with chapter one)
	UPROPERTY() TObjectPtr<class US47CaseBoard> CaseBoard;
	UPROPERTY() TObjectPtr<class US47Annex> Annex; // world/Annex.ts: the records wing (SARO power, archive phone, tubes); shared, not chapter two's
	UPROPERTY() TObjectPtr<class US47Yard> Yard;       // world/ServiceYard.ts: the service yard and photo lab (FS47PhotoLab makes it)
	TSharedPtr<class FS47PhotoLab> PhotoLab;          // the field camera in hand and the wet bench (S47PhotoLab.h); not chapter one's
	UPROPERTY() TObjectPtr<class US47Station> Station; // world.site: STATION 01 (built from the export); shared, not chapter three's
	UPROPERTY() TObjectPtr<class US47Room6> Room6;    // World.ts: room 6 at the motel; shared, not chapter four's
	UPROPERTY() TObjectPtr<class US47Motel> Motel;    // World.ts: the motel's front (MotelFront); shared, not chapter four's
	TSharedPtr<class FS47Substation> Substation; // local, persistent Caliche Junction inspection circuit
	TSharedPtr<class FS47RoomLights> RoomLights; // saved room switches; electrical supply remains upstream
	TSharedPtr<class FS47EastWing> EastWing; // native east wing: test lab, parts, calibration, garage
	TSharedPtr<class FS47Office> Office; // physical Operations key, office and field-sheet route
	TSharedPtr<class FS47GraphicsTest> GraphicsTest; // opt-in isolated settings contract
	TSharedPtr<class FS47TripoNpcs> TripoNpcs; // temporary static Tripo roster, existing story anchors
	TSharedPtr<class FS47SkyVisitors> SkyVisitors; // optional world-space sky progression, separately saved
	TSharedPtr<class FS47FreeformSession> Freeform;
	TSharedPtr<class FS47HighwayUfo> HighwayUfo; // shared, saved road encounter; no player driving override
	TSharedPtr<class FS47HighwayUfoTest> HighwayUfoTest;
	TSharedPtr<class FS47GradeTest> GradeTest; // SCEN-GRADE-20261122: -S47GradeTest
	TSharedPtr<class FS47CattleGuardTest> CattleGuardTest; // SCEN-CATTLEGUARD-20261121: -S47CattleGuardTest
	TSharedPtr<class FS47PumpTest> PumpTest; // SCEN-PUMP-20261122: -S47PumpTest
	TSharedPtr<class FS47ArroyoTest> ArroyoTest; // SCEN-ARROYO-20261121: -S47ArroyoTest
	TSharedPtr<class FS47CairnTest> CairnTest; // SCEN-CAIRN-20261121: -S47CairnTest
	TSharedPtr<class FS47SchoolYardTest> SchoolYardTest; // SCEN-SCHOOLYARD-20261121: -S47SchoolYardTest
	TSharedPtr<class FS47AlienDoorTest> AlienDoorTest; // PLAY-31-19: -S47AlienDoorTest=<dir>
	TSharedPtr<class FS47M1ViewTest> M1ViewTest; // D164 picture test: -S47M1ViewTest
	TSharedPtr<class FS47ShadowManTest> ShadowManTest; // SCEN-SHADOWMAN-20261121: -S47ShadowManTest
	TSharedPtr<class FS47HaulroadTest> HaulroadTest; // SCEN-HAULROAD-20261122: -S47HaulroadTest
	TSharedPtr<class FS47WaterTankTest> WaterTankTest; // SCEN-WATERTANK-20261121: -S47WaterTankTest
	TSharedPtr<class FS47ExposedTest> ExposedTest; // SCEN-CE5-20261121: -S47ExposedTest
	TSharedPtr<class FS47RedHillTest> RedHillTest; // SCEN-REDHILL-20261122: -S47RedHillTest
	TSharedPtr<class FS47UfoVisualTest> UfoVisualTest;
	TSharedPtr<class FS47ArrayOrbsTest> ArrayOrbsTest; // SCEN-ARRAYORBS-20261121: -S47ArrayOrbsTest
	TSharedPtr<class FS47SiegeTest> SiegeTest; // SCEN-SIEGE-20261122: -S47SiegeTest
	TSharedPtr<class FS47MidnightShift> Midnight;
	TSharedPtr<class FS47MidnightLink> CountyLink;
	ES47SessionMode SessionMode = ES47SessionMode::Story;
	bool IsFreeform() const { return SessionMode == ES47SessionMode::Freeform; }
	TSharedPtr<class FS47FieldRadio> FieldRadio; // carried SARO radio and shared encounter sound
	TSharedPtr<class FS47Stress> Stress; // the player's strain, 0 to 1, shown as a darker edge, a narrower view and heavier breathing (S47Stress.h)
	// M2, Freeform only: what is out there near the player (S47Omen.h), and the three things that read it: the gear that fails
	// (S47GearFlicker.h), the night's sounds and their silence (S47Soundscape.h), the animals (S47Animals.h).
	TSharedPtr<class FS47Omen> Omen;
	TSharedPtr<class FS47GearFlicker> Gear;
	TSharedPtr<class FS47Soundscape> Soundscape;
	TSharedPtr<class FS47Animals> Animals;
	TSharedPtr<class FS47StationInsects> StationInsects; // GAS-STATION-LIFT-01: the canopy's moths and dust (S47StationInsects.h)
	TSharedPtr<class FS47CalicheFx> CalicheFx; // D323: shop dust, cooler mist, desert drift (S47CalicheFx.h)
	TSharedPtr<struct FS47OneStationState> OneStation; // ONE-STATION-20261208: the static fixtures, rack and pump choice outside their own modes (S47OneStation.cpp)
	TSharedPtr<class FS47StationDressing> StationDressing; // GAS-STATION-LIFT-01: bought Cosmos props in the shop, if present (S47StationDressing.h)
	TSharedPtr<class FS47StationLook> StationLook; // GAS-STATION-LIFT-01: the shop's own picture, a bounded post-process volume (S47StationLook.h)
	TSharedPtr<class FS47StationSurfaces> StationSurfaces; // GAS-PHOTO-20261207 L-03/L-06
	TSharedPtr<class FS47DevEvents> DevEvents; // F10: developer events in a night (S47DevEvents.h)
	TSharedPtr<class FS47Rhythm> Rhythm; // the rhythm of a Freeform night, as data (S47Rhythm.h)
	TSharedPtr<class FS47FreeformInWorldTest> FreeformInWorldTest;
	TSharedPtr<class FS47FreeformTest> FreeformTest;
	TSharedPtr<class FS47FreeformJourneyTest> FreeformJourneyTest;
	TSharedPtr<class FS47Evening> Evening; // authored evening opening and persistent pack gates
	TSharedPtr<class FS47CB> CB; // core/cb.ts: the CB under the truck's dash (main.ts const cb; made with chapter four)

	// The case board (story/caseBoard.ts): every chapter's rule book, and the hook the chapters
	// open and refresh it with. Unset Board.Open: no board yet; a chapter then falls back to the
	// panels it had before the board (ui/Panels.ts referenceFile, the conclusion buttons).
	TArray<class FS47RuleBook*> Books;
	FS47BoardHook Board;

	// The night's layer (S47Night.h): the seen log, the curve, the night's events, the calls, the
	// glimpses, the flashlight and the album, with main.ts's saw(), seenStep() and curveStep().
	UPROPERTY() TObjectPtr<class US47Night> Night;
	// SARO's own happenings (S47SaroNight.h): SARO dark and Hondo's telex, the array put back, the
	// dishes that follow, the lights on B, the reels, the recording's walk
	UPROPERTY() TObjectPtr<class US47SaroNight> SaroNight;
	// main.ts townSeen: what the night has had, by key; a key added fresh is written in the seen log
	FS47TownSeen TownSeen;
	// main.ts oneAtATime(): one of the night's things is going, so nothing else of the night may start
	bool OneAtATime() const;
	// The phones, the archive and the records (S47Phones.h): the archive's phone and the dishes it tips,
	// the motel office's telephone, the steps on the roof, the field book, the thread nobody tied, the looks.
	UPROPERTY() TObjectPtr<class US47Phones> Phones;
	// The time away and the trucks (S47Away.h): the abduction, taken in the truck, the truck on B, the lost
	// nights, the third one, no stars at 026, FLASH's frames.
	UPROPERTY() TObjectPtr<class US47Away> Away;
	UPROPERTY() TObjectPtr<class US47TownLayer> TownLayer; // main.ts: the town, roadside, herd, ninth, TV and morning
	// main.ts zoomK: the closer look, 0 to 1 (right mouse held)
	double ZoomK = 0;
	// The world's own life (S47WorldLife.h): the sky over the night, the glows' blink, the ground cover
	// round the camera, the light in the air, the life in the night, the windows' light, the PC tier's lamps.
	UPROPERTY() TObjectPtr<class US47WorldLife> Life;

	// main.ts: mode and the flags that hold the game
	enum class EMode : uint8 { Title, Play, End };
	EMode Mode = EMode::Play;
	bool bPausedByMenu = false;
	double T = 0;        // seconds since start (main.ts t)
	double Playtime = 0;

	// main.ts input.onKey: a key the game answers while walking (no panel open). A module adds
	// its keys here (C raises the camera, B opens the board, ...); the first handler that returns
	// true takes the press. bEvenModal: also while a panel is open (Esc, Tab).
	void OnKey(const FKey& Key, TFunction<bool()> Fn, bool bEvenModal = false) { Keys.Add({ Key, MoveTemp(Fn), bEvenModal }); }
	// the same for an action the player can rebind (S47Keys: 'camera', 'light', 'pause' ...): its keys as they are bound now
	void OnAction(FName Action, TFunction<bool()> Fn, bool bEvenModal = false) { Keys.Add({ FKey(), MoveTemp(Fn), bEvenModal, Action }); }
	struct FKeyHandler { FKey Key; TFunction<bool()> Fn; bool bEvenModal = false; FName Action; };
	TArray<FKeyHandler> Keys;

	// What main.ts's step() does each frame after the player moved (the story is stepped by its
	// own actor; the systems ported from main.ts go here in main.ts's order).
	void Step(double Dt);
	// main.ts: the airwaves, the two receivers, the programme on the way and the place's score.
	void InitRadio();
	void RadioStep(double Dt);
	void TurnRadio();
	// TRUCK-SWITCHES-20261118 (Tom: «radio OG CB må kunne slås av og på i bilen»): a click on the cab's radio faceplate turns it on
	// or off on the station it was on (TurnRadio, R, still steps the dial); CabRadioOn: whether the cab's radio plays now.
	void RadioPower();
	bool CabRadioOn() const;
	void ResetRadio(double Clock);
	TSharedPtr<class FS47Radio> Radio;
	TSharedPtr<class FS47Receiver> CarRadio, DinerRadio;
	TSharedPtr<class FS47TripRadio> TripRadio;
	TSharedPtr<class FS47Score> Score;
	TSharedPtr<class FS47Sideband> Sideband; // SIDEBAND-20261113: the colour bus on the score's own bus, FLARES and the drivers (S47Sideband.h)
	bool bRadioHeard = false, bCarNear = false;
	FVector RadioAt = FVector::ZeroVector, CounterAt = FVector::ZeroVector;
	FString RadioTest; // -S47Radio=<station>: an audible receiver beside the test camera
	bool bRadioTestLogged = false;
	FString Space; // the acoustic space the sound is in: 'room' | 'yard' | 'lab' (main.ts)
	bool ModalOpen() const;
};
