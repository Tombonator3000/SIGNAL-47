#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"

class US47Main;
class FS47MidnightGore;
class USceneComponent;
class UInstancedStaticMeshComponent;
class UNiagaraComponent;
class FJsonObject;

// BINPILE (Night Shift, 8 Dec; Tom: «er det lagt inn at lik kan kastes i søppelcontaineren … blir de liggende der og hoper seg opp?»).
// s47.caliche.BinPile, default 1; 0 is the day's build exactly: a thrown body or skin is gone and the yard bin is just the bin.
//
// Every body (S2 GORE's carried liner) and every skin (S1's rolled skin) thrown into the yard bin STAYS there as a liner bundle, drawn
// from the engine's basic shapes on the trash-bag and the lit web material like the carried bundle (instanced, no collision). Each
// bundle is varied by its place in the heap: size, a hand, hair, a copy's green hand, a skin's tan liner.
//   1..BinHolds   in the bin, two on the floor and two on top; the lid is propped LidPerBundle further open with each (LidRest)
//   LimbsFrom..   an arm over the front rim, from the fourth a shoe too; the drip runs down the front and pools under it
//   > BinHolds    the lid stays at LidMost and the rest lean against the west end of the bin on the ground, one walk block for the stack
//   flies         the one moth swarm of the game (S47Moths) hung over the heap, more with each bundle, tinted dark
//   blood         S2's own marks (FS47MidnightGore::LooseMark: its decal, or its flattened drop): a streak down the front per bundle and a
//                 pool under it that grows; S2's drip system (NS_S47_BloodDrip) off the rim from LimbsFrom
// What follows, woven into what is there:
//   the timecard  "binPile" (count and the kinds) next to the other chain fields; a card without it reads as an empty bin
//   the truck     the county refuse truck empties the bin the morning after every TruckEvery-th night (a closing-sheet line, the
//                 driver's remark growing with the count); other nights a line says what is in it and when the truck comes
//   overflow      OverflowCentsPerBundle on the closing sheet for each liner that went over the rim TONIGHT (once; at most
//                 OverflowMostCents; a carried heap and the truck cost nothing), and on such a night the G-05 eyes take it as a look
//                 (FS47MidnightStation::WatcherSeenTonight): one step nearer next night
//   locals        with an arm or shoe over the rim, a local walking in from the pavement within PassSight slows and looks
//                 (PassHoldSeconds), the way S2's local stops in the door at blood; that visitor's review has its own comment and a Bin
//                 line (the clean areas are untouched); the line is said once a night
//   co-op         the guest draws the host's heap from the yard bin view (pile, pileKinds) under the host's lid; no blood there
//   the knock     on a knock night the occupant has made room among the liners (one line)
// Hooks are marked "BINPILE": S47MidnightStation.cpp (state, bind, step, lid, review, report, the gore route), S47MidnightGore.h/.cpp
// (OnBinned, LooseMark), S47MidnightTurn.h/.cpp (Binned), S47MidnightShift.cpp (card, fee, closing note), S47MidnightReview.h/.cpp,
// S47MidnightTest.cpp and Scripts/caliche-shift-test.py (route bin-pile).
namespace S47MidnightBinPile
{
	bool On();

	// ---------- the numbers (named so Tom can turn them) ----------
	// The bin's inside (Config/Props/caliche_lift/yard_bin.json, AtBin metres): x -.45..+.45 (front +x, hinge -x), z -.77..+.77, floor
	// .18, rim .93, the lid's hinge at (-.49, .954, 0), 0 shut, 100 open.
	inline constexpr int32 BinHolds = 4, LimbsFrom = 3, ShoeFrom = 4, MaxBeside = 6, KeepKinds = 16, MaxStreaks = 5;
	inline constexpr double LidPerBundle = 14., LidMost = 68.;
	inline constexpr int32 TruckEvery = 3;
	inline constexpr int32 OverflowCentsPerBundle = 50, OverflowMostCents = 300;
	inline constexpr double PassSight = 7.5, PassHoldSeconds = 2.2;
	inline constexpr double FlyPerBundle = .08, FlyShareMost = .6;
	inline constexpr double PoolCmFirst = 34., PoolCmPerBundle = 16., PoolCmMost = 170.;
	inline constexpr double DripRateFirst = 1.5, DripRatePerBundle = .6, DripRateMost = 6.;

	// What went in: a shot local, a shot copy, a rolled skin.
	enum class EKind : uint8 { Local, Copy, Skin };

	// ---------- pure ----------
	double LidRest(int32 Count);
	inline int32 InBin(int32 Count) { return FMath::Clamp(Count, 0, BinHolds); }
	inline int32 Beside(int32 Count) { return FMath::Clamp(Count - BinHolds, 0, MaxBeside); }
	inline bool Limbs(int32 Count) { return Count >= LimbsFrom; }
	inline bool Overflowing(int32 Count) { return Count > BinHolds; }
	int32 OverflowCents(int32 Count);
	// Review 8 Dec: charged once, for the liners that went over tonight (a heap carried over costs nothing again; the truck charges nothing).
	inline int32 TonightCents(int32 Count, int32 ThrownTonight) { return OverflowCents(Count) - OverflowCents(FMath::Max(0, Count - FMath::Max(0, ThrownTonight))); }
	// Review 8 Dec: the eyes come a step nearer only on a night when something was thrown onto an overflowing heap.
	inline bool ThrownOver(int32 Count, int32 ThrownTonight) { return Overflowing(Count) && ThrownTonight > 0; }
	// The truck comes the morning after night Night (every TruckEvery-th night).
	inline bool TruckMorning(int32 Night) { return Night > 0 && Night % TruckEvery == 0; }
	// What the card carries into the next night: nothing after a truck morning.
	inline int32 AfterMorning(int32 Night, int32 Count) { return TruckMorning(Night) ? 0 : FMath::Max(0, Count); }
	// Nights until the truck comes (1: the morning after the next shift), 0 on a truck night.
	inline int32 NightsToTruck(int32 Night) { return TruckMorning(Night) ? 0 : TruckEvery - FMath::Max(0, Night) % TruckEvery; }
	FString TruckLine(int32 Count);
	// bLimbs: an arm (or shoe) over the rim shows now (a skin has none, review 8 Dec).
	FString ThrowLine(int32 CountAfter, EKind Kind, bool bLimbs = true);

	// ---------- the timecard ("binPile") ----------
	struct FCard
	{
		int32 Count = 0;
		TArray<EKind> Kinds; // the first KeepKinds bundles, oldest first
		bool IsDefault() const { return Count <= 0; }
	};
	FCard& Signed();
	void ReadCard(const TSharedPtr<FJsonObject>& Card, FCard& Out);
	void WriteCard(const TSharedPtr<FJsonObject>& Card, const FCard& In);
	// The card carried into the next night (the truck may have come).
	FCard Morning(int32 Night, const FCard& Tonight);

	void SelfTest(TFunctionRef<void(bool, const FString&)> Check);
}

class FS47MidnightBinPile
{
public:
	using EKind = S47MidnightBinPile::EKind;
	struct FContext
	{
		US47Main* M = nullptr;
		FS47MidnightGore* Gore = nullptr;                  // S2's marks (LooseMark); null: no blood
		TFunction<FVector(double, double, double)> AtBin; // the bin's frame to three-space metres (S47MidnightStation's AtBin)
		FVector2D Centre = FVector2D::ZeroVector;          // the bin's middle, web metres (x, z)
		FVector2D DoorOutside = FVector2D::ZeroVector, DoorInside = FVector2D::ZeroVector;
		TFunction<void(const FString&)> Say;
		// Review 8 Dec: the stack's walk block has just been added (the station moves a copy watcher standing in it to a free lurk spot).
		TFunction<void()> Blocked;
	};
	FS47MidnightBinPile() = default;
	~FS47MidnightBinPile();
	FS47MidnightBinPile(const FS47MidnightBinPile&) = delete;
	FS47MidnightBinPile& operator=(const FS47MidnightBinPile&) = delete;

	// At clock-in, after the yard bin is installed: the heap the card carried, drawn at once. Nothing with the switch off.
	void Begin(FContext In, int32 Night, const S47MidnightBinPile::FCard& Carried);
	void End();
	bool Live() const { return bLive; }

	// A body or skin thrown in: true when the heap took it (and said its line); false with the switch off (the old line is said).
	bool Add(EKind Kind);
	int32 Count() const { return bLive ? Card.Count : 0; }
	int32 Tonight() const { return bLive ? Thrown : 0; }
	// The lid's resting angle now (0 with the switch off or an empty bin).
	double LidRest() const { return bLive ? S47MidnightBinPile::LidRest(Card.Count) : 0.; }
	// Each frame: the flies and the drip.
	void Step(double Dt);

	// The shift: whether the next visitor is a copy (as S2's), latched when they arrive.
	void NextVisitor(bool bCopy) { bPendingCopy = bCopy; }
	void VisitorArrives() { bVisitorCopy = bPendingCopy; bPassDone = false; bVisitorSlowed = false; PassHold = 0.; }
	// A local walking in from the pavement slows at limbs over the rim. True while held; Yaw turned toward the bin for the middle.
	bool HoldPast(double Dt, const FVector2D& At, bool bEntering, double& Yaw);
	int32 SeenByLocals() const { return bLive ? Seen : 0; }
	// Review 8 Dec: THIS visitor (a local) slowed at the limbs on the way in; the review reads it per visit.
	bool VisitorSlowed() const { return bLive && bVisitorSlowed; }
	// Review 8 Dec: the leaned stack (and its walk block) is there; the knock-night occupant climbs out the other end.
	bool HasStack() const { return bLive && DrawnOut > 0; }
	static const TCHAR* BlockId();
	// Co-op (review 8 Dec): the guest draws the host's heap from the yard bin view (count and kinds); no blood, truck or fee there.
	void Mirror(FContext In, int32 Count, const FString& Kinds);
	FString KindsText() const;

	// Closing: the fee, whether it draws the eyes, the line, and what the card carries.
	int32 FeeCents() const { return bLive && !bMirror ? S47MidnightBinPile::TonightCents(Card.Count, Thrown) : 0; }
	bool DrawsWatcher() const { return bLive && !bMirror && S47MidnightBinPile::ThrownOver(Card.Count, Thrown); }
	FString ReportLine() const;
	S47MidnightBinPile::FCard SignedCard() const { return bLive ? S47MidnightBinPile::Morning(Night, Card) : S47MidnightBinPile::Signed(); }

#if !UE_BUILD_SHIPPING
	int32 DrawnInBinForTest() const { return DrawnIn; }
	int32 DrawnBesideForTest() const { return DrawnOut; }
	int32 LimbsForTest() const { return DrawnLimbs; }
	bool BlockForTest() const;
	// The bin-pile route (S47MidnightBinPileTest, after the gore route's first throw): the context lends the station's hands.
	struct FProbe
	{
		TFunction<FString()> Prompt;
		TFunction<bool()> Use;
		TFunction<void(const FVector2D&, const FVector&)> StandAndAim; // web metres; a three-space point to look at
		TFunction<void(bool)> LayBody;                                 // a shot customer on the tile at the till (copy or not)
		TFunction<double()> LidAngle;
		FVector2D TillStand = FVector2D::ZeroVector, BinStand = FVector2D::ZeroVector;
		FVector TillAim = FVector::ZeroVector, BinAim = FVector::ZeroVector;
	};
	// -1 failed (Line says why), 0 going on, 1 passed (Line is the PASS detail).
	int32 ProbeForTest(const FProbe& P, FString& Line);
#endif

private:
	FContext Ctx;
	bool bLive = false;
	int32 Night = 0, Thrown = 0, Seen = 0;
	S47MidnightBinPile::FCard Card;
	TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Sets;
	TArray<TWeakObjectPtr<USceneComponent>> MarksMade;
	TWeakObjectPtr<UNiagaraComponent> Flies, Drip;
	int32 DrawnIn = 0, DrawnOut = 0, DrawnLimbs = 0;
	bool bPendingCopy = false, bVisitorCopy = false, bPassDone = false, bVisitorSlowed = false, bSaidPass = false, bMirror = false;
	double PassHold = 0., Quiet = 0.;
	void Draw();
	void Clear();
	void SetBlock(bool bOn);
	FVector Ue(double X, double Y, double Z) const;
	FVector BinDirUE(double X, double Y, double Z) const;
#if !UE_BUILD_SHIPPING
	int32 ProbeStep = 0, ProbeThrown = 0;
	double ProbeSince = 0., ProbeUsedAt = -1e9, ProbeLastLid = 0., ProbeFirstLid = 0.;
#endif
};
