#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "S47HeldView.h"

class US47Main;
class UStaticMeshComponent;
class UMaterialInterface;
class UPrimitiveComponent;
class UNiagaraComponent;

// PHYSICS-20261108 (Tom, 8 November): picking up, carrying and throwing loose things in Freeform. The parcel from the shop keeps
// its own carry (FS47FreeformCarry); this is everything else: a stone off the ground wherever the player stands outdoors, and the
// loose things at SARO (a coffee can, a cardboard box, a wooden crate in the garage, a few stones by the door).
//
// What the player notices: a thing in the hand hangs behind it as the view turns and the feet move, a light one quickly, a heavy one
// slowly and low in both arms, and a heavy one slows the walk. The throw key held draws the arm back; let go, it is thrown as hard as
// it was held long (a crate only heaved a step or two). Tapped, or Use with nothing else in view, the thing is set down steady and
// upright on what is in front of you, floor or table. Each impact sounds by what hit what and how hard (existing recordings: gravel,
// concrete and wood steps, the metal door, the soft thud), and nothing flies through a wall: each move is a swept box against the
// world, and the walk zones stand in for a wall the sweep did not see.
//
// The consequence: an impact loud enough is posted to S47Noise where it happened, and what listens hears it there (the small ones
// go to look; a visit turns to it), so a stone thrown off to the side draws them away from you. Nothing of it is saved: the things
// at SARO are back in their places when a save is opened, and a stone taken off the ground is only a stone.
//
// STONE-POCKET-20261109 (Tom, 9 November): a jacket pocket for three stones. The throw key tapped with a stone in the hand puts it
// in the pocket (looking at bare ground, the next one comes up off it at once); empty-handed, the key brings one out of the pocket
// before it looks for one on the ground. The player has it without a number on the screen: the stones knock together, quietly, when
// running or jumping with them, and the notebook's kit has a line for them ("Two stones in your pocket."). Not saved: the pocket is
// empty when a save is opened and when a new day begins.
//
// VISIBLE-GEAR-20261114 (Tom, 14 November: «Ikke lag hender, bare bruker objekter som synes»; kaffe og røykepause, trinn 3): what is
// in the hand stands where S47HeldView's table puts it (the right), and goes out of the picture while the field camera is raised.
// Two new things to hold, Freeform only, never in a Story night:
// - SARO's mug (Cup): it stands where the web's mug stood on the control room desk (that one is hidden in Freeform) and is picked up
//   like the can. With coffee in it (FS47Fatigue's own mug, filled at the machine as before) Use with nothing else in view drinks
//   (FS47Fatigue::Use("mug"), its caffeine and its words); the throw key sets it down anywhere, upright, and there it stays: saved as
//   the session's optional "mugAt" (an older save: on the desk; FS47Fatigue's "mug" still says how full it is). Thrown, it clatters
//   and is heard as the can is (S47Noise). Run with it, jump, or throw it, and the coffee is gone. After ten minutes of the clock the
//   coffee is cold: only its words change.
// - A cigarette (Cigarette), from the pack bought at the gas station ("cigarettes", twenty to a pack, unpacked at GARAGE RECEIVING
//   into SARO's stock), lit with the lighter at the glass ashtray on the fire exit's stoop (Ashtray): a click, a flame, then the
//   coal at its end glowing in the picture, brighter at a draw (Use). It burns some three minutes of play; the end goes in the
//   ashtray (it keeps them, saved as "ashtray") or anywhere, set down or flicked away. No glow seen by anything out there yet (Tom:
//   it waits), no health and no strain taken off by itself.
// The one thing it does: a pause. Standing still at the stoop, or standing still with the mug or a cigarette in the hand, for
// PauseAfter seconds (PausedFor, read by FS47Stress), with nothing near and the night quiet, the strain falls twice as fast.
//
// SMOKE-EMBER-20261122 (DECISIONS, Tom 14 November 4: «Røykepausen kommer sammen med koppen; gløden som kan røpe spilleren venter»).
// The smoke break on SARO's steps eases the strain exactly as the coffee does: one pause, held by the mug or the cigarette alike
// (PausesWith; FS47Stress::PauseEase, no more and no less). Now the glow: at night the coal lights a little round itself, a small
// orange point light (EmberReachM, about 0.3 m) that flickers and flares with each draw, so the burning end and the paper show warm in
// the picture low on the right (there are no hands: Tom's «Ikke lag hender»; the light is on what is held). And the ember is seen out
// there: outdoors in the dark it adds a little to their attention (FS47Attention, the one number, nobody's kind), EmberPerSec while it
// burns and EmberDraw at each draw, well under what the generator adds in the dark (GenPerSec) and nothing like the lamp on one of
// them. Never a danger in the first week: it counts from night EmberFromNight (week two). s47.pause.Smoke (1): 0, no light and
// nothing seen, as before. Before release Tom checks the age rating and the store rules for smoking in the game (flagged in DECISIONS
// 14 November, point 4).
class SIGNAL47_API FS47Handling
{
public:
	enum class EKind : uint8 { Stone, Can, Box, Crate, Cup, Cigarette, Ashtray, Count };
	enum class ESurface : uint8 { Dirt, Hard, Wood, Metal, Soft };
	struct FKindDef
	{
		const TCHAR* Id; const TCHAR* Name;
		double Mass;          // kg
		FVector Half;         // the box round it, half extents, centimetres, in its own (Unreal) axes
		uint32 Colour; float Rough;
		double Bounce, Grip;  // restitution, and how much of the sliding speed a contact takes
		double Loud;          // times a stone's loudness at the same speed
		bool bBlocksSight;    // big enough to stand in a line of sight (and in a thrown stone's way)
	};
	static const FKindDef& Def(EKind K);

	explicit FS47Handling(US47Main* Main) : M(Main) {}
	~FS47Handling();

	/** Saved: the session's save (its optional "mugAt", "mugPoured" and "ashtray"); none: the mug on the desk, the ashtray empty. */
	void Begin(const TSharedPtr<class FJsonObject>& Saved = nullptr);
	/** VISIBLE-GEAR-20261114: the mug's place and the ends in the ashtray, into the session's save (optional keys, none when as new). */
	void SaveInto(const TSharedPtr<class FJsonObject>& O) const;
	void Stop();
	void Step(double Dt);

	bool Holding() const { return Held >= 0; }
	bool Charging() const { return bDown && Held >= 0 && !bPressTaken; }
	FString HeldName() const;
	/** The prompt with nothing else in view while something is held (E sets it down; the walker offers "phys:put"). */
	FString PutLabel() const;
	bool Put();
	/** Use with nothing else in view while something is held: a mouthful of the coffee, a draw on the cigarette, else set it down. */
	bool UseHeld();
	/** RT-DRINK-20261115: whether the pad's right trigger drinks or draws (else it is the shutter's, or nothing). */
	static bool RtDrinks(EKind InHand, int32 CoffeeLeft, bool bLitCig, bool bCameraUp, bool bPad);
	bool RtUse();

	// ---------- VISIBLE-GEAR-20261114: the mug, the cigarette, the pause ----------
	/** What is in the hand, as S47HeldView's table has it (Count: nothing). */
	S47HeldView::EGear HeldGear() const;
	static S47HeldView::EGear GearOf(EKind K);
	/** Game seconds a cup stays hot; real seconds a cigarette burns (Tom's coordinator: real time, about three minutes, so that the
	 *  pause comes while it burns); real seconds standing still before it is a pause. */
	static constexpr double ColdAfter = 600, SmokeFor = 180, PauseAfter = 20;
	/** Seconds the player has stood still at the stoop, or with the mug or a cigarette in the hand (0: not now). FS47Stress reads it. */
	double PausedFor() const { return PauseStill; }
	/** Out on the fire exit's stoop at SARO, by the ashtray. */
	bool AtStoop() const;
	/** The coffee the mug has now, as FS47Fatigue keeps it (0 none, 1 full, 2 half), none once it has been spilled. */
	int32 Coffee() const;
	bool Spilled() const { return bSpilled; }
	bool CigaretteLit() const { return bLit; }
	int32 Ashtray() const { return Stubs; }
	/** A cigarette out of the pack and lit, into the empty hand (bFree: F10, without the pack). */
	bool LightCigarette(bool bFree = false);
	/** The cigarette in the hand put out in the ashtray, or its end dropped there. */
	bool StubOut();
	// the pure rules (tested)
	/** Whether the coffee goes over the rim: running (faster than the walk by a quarter) or in the air. */
	static bool Spills(double Mps, double WalkMps, bool bInAir);
	static bool ColdNow(double PouredAt, double Now) { return PouredAt >= 0 && FMath::IsFinite(Now) && Now - PouredAt >= ColdAfter; }
	/** How far the cigarette has burnt, 0 just lit to 1 the end (seconds of play, the game not held). */
	static double Burnt(double LitAt, double Now) { return LitAt < 0 || !FMath::IsFinite(Now) ? 1.0 : FMath::Clamp((Now - LitAt) / SmokeFor, 0.0, 1.0); }
	/** The coal's glow, 0 to 1: alive while it burns, brighter for a moment at a draw, gone at the end. */
	static double CoalGlow(double Burn, double DrawLeft);
	// ---------- SMOKE-EMBER-20261122 (pure, tested) ----------
	/** What makes standing still a pause besides the stoop: the mug and the cigarette, alike (the coffee's drop is the smoke's). */
	static bool PausesWith(EKind K) { return K == EKind::Cup || K == EKind::Cigarette; }
	static bool SmokeOn(); // s47.pause.Smoke
	static constexpr int32 EmberFromNight = 8;            // week two
	static constexpr double EmberPerSec = .01, EmberDraw = .12; // attention points (FS47Attention::GenPerSec is .03 a second)
	static constexpr double EmberReachM = .3, EmberDrawReachM = .45, EmberLumens = 12, EmberDark = .35;
	/** Their attention from the ember over Dt seconds (a draw begun now: EmberDraw more): lit, outdoors, in the dark, week two on. */
	static double EmberSeen(double Dt, bool bDrawBegun, bool bLitNow, bool bOutdoors, bool bDark, int32 Night);
	/** The coal's flicker, .7 to 1, on its own clock (no randomness: the same every run). */
	static double EmberFlicker(double T);
	/** The ember light's lumens for the coal's glow (CoalGlow) and the flicker; 0 by day (Daylight at or over EmberDark) or not lit. */
	static double EmberLight(double Glow, double Flicker, double Daylight);
	/** Its reach in metres: EmberReachM, out to EmberDrawReachM at the height of a draw (DrawLeft as CoalGlow has it). */
	static double EmberReach(double DrawLeft);
	/** DISCOVER-20261114: the ashtray's prompt with no pack, so the cigarette can be found before one is bought (the session's lint). */
	static const TCHAR* NoPackLabel() { return TEXT("Ashtray / out of cigarettes (the gas station sells them)"); }
	/** F10 (Visible gear): the mug into the hand, wherever it stands, with whatever coffee FS47Fatigue says it has. */
	bool DevMugInHand();
	// ---------- N-36 (s47.dread.MugPoured): the mug moved, full and hot, while the player was away ----------
	static bool MugPouredOn(); // s47.dread.MugPoured
	/** Where the mug lives (the desk) and where it is now, in three-space metres; false when there is no SARO mug or it is in the hand. */
	bool MugWhere(FVector& Home, FVector& NowAt) const;
	/** The mug set down at Bottom (three-space), turned Yaw, full, with the coffee hot and not started cooling until found (MugWarm). */
	bool MugUnseen(const FVector& Bottom, double Yaw);
	/** The player found it: the coffee is hot from now (ColdAfter). */
	void MugWarm();
	/** The mug was never found before the night turned: its coffee has gone cold (the heat clock set well back). */
	void MugCool();
	/** Whether a mug at rest shows steam: the cvar on, coffee in it, not gone cold. */
	static bool MugSteams(bool bOn, bool bAtRest, bool bCoffee, bool bCold) { return bOn && bAtRest && bCoffee && !bCold; }

	// ---------- the pure rules (tested) ----------
	/** How much of a full throw, 0 to 1, after the key was held this long (a tap is none). */
	static double ChargeOf(double HeldSeconds);
	/** Metres a second out of the hand: a stone from a lob to some fourteen, a crate only heaved. */
	static double ThrowSpeed(double Mass, double Charge);
	/** How quickly the thing in the hand follows it (the spring's rate, 1/s): fast for a stone, slow for a crate. */
	static double FollowRate(double Mass);
	/** The walk with it in the arms, times the usual. */
	static double WalkScale(double Mass);
	/** How loud an impact is for whatever listens (S47Noise; heard out to ten metres times this). */
	static double Loudness(EKind Kind, ESurface Surface, double ImpactMps);
	static const TCHAR* SurfaceName(ESurface S);
	/** Drawn and solid: a hidden proxy or a see-through light shaft is in the Visibility channel too, and is no wall or floor. */
	static bool Solid(const UPrimitiveComponent* C);
	static bool SelfTest(TArray<FString>& Lines);

	// ---------- the pocket (STONE-POCKET-20261109) ----------
	static constexpr int32 PocketSize = 3;
	/** What the throw key does pressed with nothing in the hand. */
	enum class EEmpty : uint8 { PickUpInView, FromPocket, OffTheGround };
	static EEmpty EmptyHanded(bool bThingInView, int32 InPocket);
	/** What a tap of the throw key does with this in the hand (held longer, it is thrown as ever). */
	enum class ETap : uint8 { IntoPocket, SetDown };
	static ETap Tapped(EKind InHand, int32 InPocket);
	/** The kit's line for it, in words: "Two stones in your pocket."; empty for none. */
	static FString PocketLine(int32 InPocket);
	/** Whether the stones knock together now: some in the pocket, and running (faster than the walk by a quarter) or in the air. */
	static bool Rattles(int32 InPocket, double Mps, double WalkMps, bool bInAir);
	int32 PocketCount() const { return PocketItems.Num(); }
	/** The stone in the hand into the pocket, if there is room. */
	bool PocketHeld();
	/** A stone out of the pocket into the empty hand. */
	bool TakeOut();
	/** ROOM-DECOR-20261106-03: a stone off the land (not one of SARO's own) in the hand or the pocket; and giving one up to the shelf at
	 *  SARO (FS47RoomDecor keeps it from then on): the one in the hand first, else one out of the pocket. It goes back to being the
	 *  ground, as an emptied pocket's do, and answers no trace. */
	bool HasLandStone() const;
	bool GiveLandStone();

	// ---------- for F10 and the tests ----------
	struct FView { EKind Kind = EKind::Stone; FString Id, Area; FVector At = FVector::ZeroVector; bool bHeld = false, bFlying = false, bResting = true; int32 Impacts = 0; double Speed = 0; };
	int32 Num() const { return Items.Num(); }
	FView View(int32 Index) const;
	/** A thing of this kind at At (three-space, its bottom on the ground there), in this area; its index. */
	int32 Spawn(EKind Kind, const FVector& At, double YawRad, const FString& Area, bool bLoose);
	bool PickUp(int32 Index);
	/** A stone off the ground in view, if the player stands outdoors looking at bare ground within reach. */
	bool PickStone();
	/** Throw what is held now, this much of a full throw, along the view. */
	bool ThrowNow(double Charge);
	int32 HeldIndex() const { return Held; }
	int32 IndexOf(const FString& Id) const;
	/** The loudest impact since the last throw (or the last one, between throws), in words. */
	FString LastImpact() const { return LastHit; }
	/** How loud that loudest impact was (S47Noise's scale); negative before any. */
	double ThrowLoudness() const { return ThrowLoud; }
	int32 ImpactCount() const { return Hits; }

private:
	enum class EState : uint8 { Rest, Held, Fly };
	struct FItem
	{
		EKind Kind = EKind::Stone;
		FVector Scale0 = FVector::OneVector; // as made (a cigarette's end is shorter)
		// GEAR-MESHES-20261114: a free model drawn for it (the basic shape then only its box, hidden in game): moved with it (Apply)
		TWeakObjectPtr<UStaticMeshComponent> Model;
		FTransform ModelRel = FTransform::Identity;
		bool bModel = false;
		// GEAR-MODELS-20261115: the model is the Gear20261122 one (S47HeldView::Model), its bounds' middle in its own centimetres
		bool bGear = false;
		FVector GearMid = FVector::ZeroVector;
		FString Id, Area;
		TWeakObjectPtr<UStaticMeshComponent> Comp;
		TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;
		int32 Node = -1;
		EState State = EState::Rest;
		FVector Loc = FVector::ZeroVector, Vel = FVector::ZeroVector, Spin = FVector::ZeroVector; // Unreal: cm, cm/s, rad/s
		FVector Half = FVector(5, 5, 5); // its own box (a stone each its own size), cm
		FQuat Q = FQuat::Identity;
		FVector HomeLoc = FVector::ZeroVector; FQuat HomeQ = FQuat::Identity;
		double Air = 0, LastHitAt = -10, Far = 0, Age = 0;
		int32 Impacts = 0;
		bool bLoose = false, bWasWalkable = true;
	};
	US47Main* M = nullptr;
	TSharedPtr<uint8> Life = MakeShared<uint8>(0);
	TArray<FItem> Items;
	int32 Held = -1, Hits = 0, StoneCount = 0;
	bool bBuilt = false, bDown = false, bPressTaken = false, bOwnSpeed = false, bPutAdded = false, bRtBound = false;
	double DownFor = 0, Clock = 0, BaseSpeed = 1.9, AppliedSpeed = 1.9, ThrowLoud = -1;
	FString LastHit;
	UMaterialInterface* Base = nullptr;
	// the pocket: the stones in it, by index (hidden, in no area); the walk measured for their knocking
	TArray<int32> PocketItems;
	int32 PocketDay = -1, Knocks = 0;
	bool bFromPocket = false, bPocketPos = false, bPocketAir = false;
	double KnockDist = 0;
	FVector PocketPos = FVector::ZeroVector;
	void EmptyPocket();
	void StepPocket(double Dt);
	// VISIBLE-GEAR-20261114
	int32 CupIndex = -1, CigIndex = -1, TrayIndex = -1, CoffeePart = -1, MugNode = -1, MugSeen = -1, Stubs = 0;
	int32 SavedStubs = 0;
	int32 TrayAsh = -1, TrayStub0 = -1, TrayPack = -1; // the ashtray's parts: the ash, the first of the ends, the pack beside it
	TOptional<FVector4> SavedMug; // three: the bottom's x, y, z and the yaw
	double SavedPoured = -1, MugPoured = -1, MugPoll = 0, SinceRun = 1e9, RunFor = 0, LitAt = -1, DrawLeft = 0, FlameLeft = 0, PauseStill = 0;
	bool bTooClose = false;
	bool bHidMug = false, bSpilled = false, bSpillReset = false, bLit = false, bHideHand = false, bPauseFeet = false, bColdSaid = false;
	FVector PauseFeet = FVector::ZeroVector, LastFeet = FVector::ZeroVector;
	bool bLastFeet = false;
	TWeakObjectPtr<class UMaterialInstanceDynamic> Coal;
	// SMOKE-EMBER-20261122: the coal's piece (the light hangs on it), the light, and a draw begun since the last step
	TWeakObjectPtr<UStaticMeshComponent> CoalPart;
	TWeakObjectPtr<class UPointLightComponent> Ember;
	bool bDrawBegun = false;
	// GEAR-MODELS-20261115: the coal is the Gear20261122 cigarette's Ember slot (Coal its instance; the piece then only holds the light)
	bool bCoalGear = false;
	void StepEmber(double Dt, double Burn);
	double Now() const;
	void BuildGear();
	void HideWebMug();
	void PollMug(double Dt);
	void ShowCoffee();
	void Spill(const TCHAR* Why);
	void StepSmoke(double Dt);
	void StepMugSteam();
	TWeakObjectPtr<UNiagaraComponent> MugSteam;
	bool bMugSteamTried = false;
	void StepPause(double Dt);
	void ShowStubs();
	bool Drink();
	void MugInHand();
	void Place(FItem& It, const FVector& BottomThree, double YawRad);
	void CigaretteModel(FItem& It, bool bEnd);

	bool Live() const;
	bool CameraUp() const;
	void Build();
	void AddUse(int32 Index);
	void Show(FItem& It);
	void Collide(FItem& It, bool bWorld) const;
	void Apply(FItem& It) const;
	void StepHeld(FItem& It, double Dt);
	void StepFly(FItem& It, double Dt);
	void Settle(FItem& It, const FVector& SurfaceNormal);
	void Impact(FItem& It, const FHitResult* Hit, const FVector& Normal, double Mps);
	ESurface SurfaceOf(const FHitResult* Hit, const FVector& AtUE, const FVector& Normal) const;
	double FloorUnder(const FVector& AtUE) const; // cm, Unreal Z; NaN: none known
	double HalfUp(const FItem& It, const FVector& Up = FVector::UpVector) const;
	bool Walkable(const FVector& AtUE) const;
	FCollisionQueryParams Query(const FItem* Self) const;
	bool Trace(FHitResult& H, const FVector& A, const FVector& B, FCollisionQueryParams P) const;
	bool Sweep(FHitResult& H, const FVector& A, const FVector& B, const FQuat& Q, const struct FCollisionShape& S, FCollisionQueryParams P) const;
	void Release(bool bRestoreSpeed);
};
