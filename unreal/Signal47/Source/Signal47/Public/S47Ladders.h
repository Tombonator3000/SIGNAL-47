#pragma once
#include "CoreMinimal.h"

class AS47Walker;
class AS47Web;
class US47Inter;

// LADDERS-20261126 (Tom 26 Nov: «vil ha klatring i spillet ved stiger (også ved saro)»). s47.play.Ladders 1 (0: as before, the
// ladders are only looked at). The ladders that lead somewhere, each with the walk area (a deck) it leads to:
//   barn   barn.py's loft ladder (x 1.0, y .59 in the barn's metres; rungs every 30 cm to 3.02, rails to 3.30) up to the hay loft
//          (its boards' top 2.81 over the barn's anchor). The loft deck is the bay a man can stand in (1.75 m clear or more): between
//          the plates over the post rows (x -1.2 and 4.8, under side 3.50) and between the tie beams (y 1.35 and 3.85, under side
//          3.68: 0.87 m over the boards), so x -1.12..4.72, y 1.43..3.77, landed on from the ladder over the first tie. The strip
//          between the loft's edge and the first tie and the bay behind the second are not walked (barn.py would have to open them).
//   saro   the steel ladder on the control room's north wall (FS47CaseFieldTests, x 5.85, z -4.98) up to the control room's flat roof
//          (3.6; x -6.3..6.3, z -4.8..4.8).
// Look at a ladder within 1.2 m and Use, or walk into it facing it: the body takes hold, Forward climbs and Back climbs down at
// 1.2 m/s, a hand or a foot on a rung every 30 cm (the existing wood steps and the metal knock, no new sounds) and a small sway of the
// eye. At the top it steps off onto the deck when the landing is clear; at the foot Back steps off. Jump lets go (a drop of the height
// climbed, the walker's own fall). On a deck its edges hold (no falling off): the walker walks only inside it, the colliders of the
// building under it do not count, and the floor is the deck's. From the deck, look down at the ladder's top and Use (or walk into the
// edge at it, facing out) to climb down.
// Nothing of it is saved: a save taken on a ladder or a deck has the ladder's foot (SafeSpot), and Place lets go of both.
// Aliens: their senses and walks are on x, z (S47AlienAI, the Hive): someone on a ladder or a roof is where they stand, near or far,
// seen and taken as anywhere else; there is no safe place up there.
class SIGNAL47_API FS47Ladders
{
public:
	struct FLadder
	{
		FString Id;
		FVector2D Rung = FVector2D::ZeroVector; // the rung line's middle on the ground (three's x, z)
		FVector2D Fwd = FVector2D(0, 1);        // from the climber to the ladder (unit)
		double Bottom = 0, Top = 0;             // the feet's floor at its foot, the deck's floor at its top
		double Back = .42;                      // the eye this far behind the rung line while climbing
		double Land = .7;                       // the landing on the deck, this far past the rung line
		double Above = .55;                     // the rails over the deck
		bool bMetal = false;
		bool bOutdoors = false;                 // its ladder and deck are out under the sky (SARO's roof)
		int32 Deck = -1;
		FString Area;                           // the walk area it is listed in
	};
	struct FDeck
	{
		FString Id;
		FVector2D O = FVector2D::ZeroVector, U = FVector2D(1, 0), V = FVector2D(0, 1); // its frame: point = O + u U + v V
		double U0 = 0, U1 = 0, V0 = 0, V1 = 0, Y = 0;
		TArray<FBox2D> Blocks; // in u, v: posts and the like
	};
	enum class EPhase : uint8 { None, Mount, Climb, OffTop, OffBottom };

	static bool Enabled();
	// the ladders and decks in the walker's area now (Freeform; only where the ladder is drawn)
	void Refresh(const AS47Walker& W);
	void Invalidate() { ListAt = -1e9; }
	const TArray<FLadder>& Ladders() const { return List; }
	const TArray<FDeck>& Decks() const { return DeckList; }

	bool Attached() const { return Phase != EPhase::None; }
	bool OnDeck() const { return Phase == EPhase::None && DeckOn >= 0; }
	bool Engaged() const { return Attached() || DeckOn >= 0; }
	bool Outside() const { return Engaged() && Cur.bOutdoors; }
	EPhase PhaseNow() const { return Phase; }
	double Feet() const { return FeetY; }
	const FLadder& Current() const { return Cur; }
	FString DeckId() const { return DeckOn >= 0 ? Deck.Id : FString(); }

	// the walker's hooks
	bool DeckWalkable(double X, double Z, double Radius) const;
	bool DeckFloor(double X, double Z, double& OutY) const;
	// what the eye picks (three's eye and direction): the ladder's use id, or empty
	FString Aim(const AS47Walker& W, const FVector& Eye, const FVector& Dir) const;
	// walking into a ladder facing it (after the frame's step)
	void WalkInto(AS47Walker& W, double Mx, double Mz);
	// the climb's frame: Up from -1 (down) to 1 (up), LetGo the Jump key; writes the walker's Pos, FloorY and the eye (three's). False
	// when it let go this frame (the walker goes on as itself).
	bool Step(AS47Walker& W, double Dt, double Up, bool bLetGo, FVector& OutEye);
	bool Use(AS47Walker& W, const FString& Id);
	void LetGo(AS47Walker& W);
	void Release() { Phase = EPhase::None; DeckOn = -1; }
	// the use ids and their prompts with the interaction list (once per list)
	void Register(AS47Walker& W, US47Inter* Inter);
	// where a save taken now puts the player: the ladder's foot while on a ladder or a deck
	bool SafeSpot(double& X, double& Z, double& Y) const;

	// pure parts (the self-test's)
	static FVector2D StandPoint(const FLadder& L) { return L.Rung - L.Fwd * L.Back; }
	static FVector2D LandPoint(const FLadder& L) { return L.Rung + L.Fwd * L.Land; }
	static double YawOf(const FVector2D& Fwd) { return FMath::Atan2(-Fwd.X, -Fwd.Y); } // the walker's forward is (-sin, -cos)
	static bool InDeck(const FDeck& D, double X, double Z, double Radius);
	static double TopFeet(const FLadder& L) { return L.Top - .25; }
	static double ClimbTo(double Feet, double Up, double Dt, double Bottom, double TopFeet);
	static bool RayHits(const FLadder& L, const FVector& Eye, const FVector& Dir, double Reach);
	static double ClampYaw(double Yaw, double Around, double Half);
	static constexpr double Speed = 1.2, RungStep = .3, Reach = 1.2;
	static void Barn(const FVector2D& Origin, double Yaw, double Anchor, FLadder& OutL, FDeck& OutD);
	static void Saro(double Ground, FLadder& OutL, FDeck& OutD);
	// barn.py: the clear height over the loft's boards at x, y (its metres): the roof, the plates over the post rows, the tie beams
	static double LoftHeadroom(double X, double Y);
	static bool SelfTest(TArray<FString>& Lines);

private:
	TArray<FLadder> List;
	TArray<FDeck> DeckList;
	FString ListArea;
	double ListAt = -1e9;
	EPhase Phase = EPhase::None;
	FLadder Cur;
	FDeck Deck;
	int32 DeckOn = -1;
	double T = 0, Dur = 0, FeetY = 0, FeetFrom = 0, FeetTo = 0, YawFrom = 0, YawTo = 0, Moved = 0;
	FVector2D From = FVector2D::ZeroVector, To = FVector2D::ZeroVector, Entry = FVector2D::ZeroVector;
	bool bFromTop = false, bHand = false, bWaitUp = false;
	TWeakObjectPtr<US47Inter> RegisteredWith;
	void Attach(AS47Walker& W, const FLadder& L, bool bTop);
	// the walkable ground nearest the ladder's stand point, straight back from it first (within 1.5 m)
	static bool FootSpot(const AS47Walker& W, const FLadder& L, FVector2D& Out);
	void RungSound(AS47Walker& W);
};

// -S47LadderTest=<dir>: in Freeform at SARO, each ladder climbed up and down by the walker's own input (TestMove), a let-go, the save
// point while attached; pictures and result.json into <dir>, then the game quits (0 all passed).
namespace S47LadderTest { void Update(AS47Web* Web); }
