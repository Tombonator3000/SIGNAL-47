#pragma once
#include "CoreMinimal.h"
#include "S47DevWaves.h"

class US47Main;

// INVASION-EXTRAS-20261116 (Tom 16 Nov: ja til alle ekstraidéene). Where a round of INVASION is fought, as data: four arenas, each
// with its middle, where the player starts, its ways in (which edge of the arena a wave comes over, and what the radio calls it),
// its own lamps, its generator (SARO's own at the yard, a stand-in elsewhere: S47InvasionExtras.h), the light of each wave (a plain night, total dark, lamps that
// will not hold, red emergency light, or inside a building while the craft's flood sweeps in through the windows) and, at Tafoya
// Flat, lightning in the fight (S47StrikeField). Chosen on the title (INVASION's ARENA line) or in F10. And what is kept of it: a
// top-ten list per arena (score, wave, date, three letters as at an arcade) in a file of its own (Saved/Invasion/records.json, never
// in a Freeform save), and the rule that may one day lock INVASION (open now).
// Compass: north is -z, east +x (the walker's yaw 0 faces north).
namespace S47InvasionArenas
{
 enum class EEdge : uint8 { North, East, South, West, Num };
 SIGNAL47_API const TCHAR* EdgeWord(EEdge E);
 // Which edge a ground offset from the middle lies on (east +x, north -z).
 SIGNAL47_API EEdge EdgeOf(double DX, double DZ);
 // A way in: its offset from the middle (metres) and what the radio says of it ("over the east fence").
 struct FGate { EEdge Edge = EEdge::North; double DX = 0, DZ = 0; const TCHAR* What = TEXT(""); };
 // A lamp of the place (stand-ins: a light where the real one stands): offset, height, candela, colour.
 struct FLamp { double DX = 0, DZ = 0, Height = 6, Candela = 500; float R = 1, G = 1, B = 1; };
 // INVASION-R4-20261116 (Tom, d79-d81: «ALT for lyse»): an arena lamp gives a pool, not a lit yard: no more than LampMostCandela
 // (some 600 cd from 8 m up is about 9 lux under it, the farm's yard lamp's order), and its light reaches LampReachM (was 32 m)
 inline constexpr double LampMostCandela = 650, LampReachM = 22;
 // The light of a wave (Tom 16 Nov: «flere forskjellige lyseffekter per bølge»):
 //   Night    the lifted blue night, the lamps as they are
 //   Dark     nothing lit at all: the gun's lamp and the muzzle (the night not lifted, every lamp off)
 //   Flicker  the lamps will not hold: they drop out and come back (never more than three changes a second)
 //   Red      the emergency light: every lamp red, turning slowly
 //   Indoor   inside the arena's building while the craft's flood stands outside and sweeps in through the windows
 enum class ELight : uint8 { Night, Dark, Flicker, Red, Indoor, Num };
 SIGNAL47_API const TCHAR* LightName(ELight L);
 struct FArenaDef
 {
  const TCHAR* Id = TEXT(""); const TCHAR* Label = TEXT(""); const TCHAR* Area = TEXT("saro");
  double X = 0, Z = 0, Yaw = 0;           // the middle, in the area's metres; the way the player first faces
  double StartDX = 0, StartDZ = 0;        // where the player starts, off the middle
  TArray<FGate> Gates;
  TArray<FLamp> Lamps;
  bool bPost = true; double PostDX = 0, PostDZ = 0; // the generator (a stand-in), off the arena's middle
  bool bSaroPower = false; // INVASION-SARO-POWER-20261116: the station's own power and generator instead (S47InvasionExtras.h)
  bool bStrikes = false;                   // lightning comes down in the fight (Tafoya Flat)
  double RoadX = 0, RoadZ = 0;             // the middle in road-local metres (S47StrikeField's terms)
  TArray<ELight> Lights;                   // the waves' light in turn (a boss wave is always Night: the craft's beam is its light)
  // the building of an Indoor wave: where the player stands inside (area metres), facing; and where the craft's flood hangs
  // (offset from there: east, up, south)
  bool bIndoor = false; double InX = 0, InZ = 0, InYaw = 0, FloodDX = 0, FloodUp = 0, FloodDZ = 0; const TCHAR* InWhat = TEXT("");
 };
 SIGNAL47_API const TArray<FArenaDef>& All();
 SIGNAL47_API const FArenaDef& At(int32 I);
 SIGNAL47_API int32 IndexOf(const FString& Id);
 // The arenas as the shooter reads them (S47DevWaves::Arenas): X, Z the player's start.
 SIGNAL47_API TArray<S47DevWaves::FArena> AsArenas();
 // The edge a wave comes over: a fixed turn through the arena's edges, never the same twice running when it has more than one.
 SIGNAL47_API EEdge WaveEdge(const FArenaDef& A, int32 Wave);
 // The gates on an edge (indices into Gates); the first gate when none is on it.
 SIGNAL47_API void GatesOn(const FArenaDef& A, EEdge E, TArray<int32>& Out);
 // The ground point (area metres, x and z) of a gate for the Serial-th one through it (before the jitter the world adds).
 SIGNAL47_API FVector2D GatePoint(const FArenaDef& A, EEdge E, int32 Serial);
 // The light of a wave there.
 SIGNAL47_API ELight LightOf(const FArenaDef& A, int32 Wave);
 // The lamps in Flicker at T seconds: 1 lit .. 0 out (Calm flashes: never out, only a dip), in steps no shorter than a third of a second.
 SIGNAL47_API double FlickerK(double T, uint32 Seed, bool bCalm);
 inline constexpr double FlickerStepS = .36, FlickerStepCalmS = .8;

 // ---- the choice (the title's ARENA line, F10), kept in the records file ----
 SIGNAL47_API int32 Chosen();
 SIGNAL47_API void Choose(int32 I);
 SIGNAL47_API void Cycle(int32 Dir);
 // The title's lines: the ARENA line's words, INVASION's own, and the arena's list beside the menu.
 SIGNAL47_API FString MenuLine();
 SIGNAL47_API FString InvasionMeta();
 SIGNAL47_API FString TopText(int32 Arena, int32 Mark = 0);

 // ---- the records: a top ten per arena ----
 inline constexpr int32 TopMost = 10;
 struct FEntry { int32 Score = 0, Wave = 0; FString Who, When; };
 struct FRecord { int32 BestWave = 0, BestScore = 0, Rounds = 0; TArray<FEntry> Top; };
 struct SIGNAL47_API FRecords
 {
  TMap<FString, FRecord> By;
  FString Chosen, LastWho = TEXT("AAA");
  // Where a score would stand on the arena's list (1 .. TopMost), 0: not on it (or nothing scored). Ties go under the old.
  int32 PlaceFor(const FString& Arena, int32 Score) const;
  // A round over at Arena: the wave reached and the score, by Who at When. Returns its place on the list (0: not on it); says
  // which bests it beat.
  int32 Add(const FString& Arena, int32 Wave, int32 Score, const FString& Who, const FString& When, bool& bNewWave, bool& bNewScore);
  FRecord Of(const FString& Arena) const { const FRecord* R = By.Find(Arena); return R ? *R : FRecord(); }
  FString ToJson() const;
  static bool FromJson(const FString& Text, FRecords& Out);
 };
 SIGNAL47_API FString RecordPath();
 // Read once from RecordPath; Save writes it back (Path empty: RecordPath).
 SIGNAL47_API FRecords& Records();
 SIGNAL47_API bool SaveRecords(const FRecords& R, const FString& Path = FString());
 SIGNAL47_API bool LoadRecords(const FString& Path, FRecords& Out);
 SIGNAL47_API FString Stamp(const FDateTime& T); // "16 NOV 23:10"

 // Three letters, as at an arcade: up and down turn the letter, left and right move along, done keeps them (keys or the pad).
 struct SIGNAL47_API FInitials
 {
  TCHAR L[3] = { 'A', 'A', 'A' };
  int32 Slot = 0;
  void From(const FString& S);
  void Turn(int32 Dir);
  void Move(int32 Dir) { Slot = FMath::Clamp(Slot + Dir, 0, 2); }
  FString Text() const { FString S; for (TCHAR C : L) S.AppendChar(C); return S; }
 };

 // ---- the lock (Tom: a bonus to be unlocked later; open now) ----
 // With bLockRule on, INVASION opens once a Freeform night has reached day UnlockDay (the best day among the saves on the title).
 inline constexpr bool bLockRule = false;
 inline constexpr int32 UnlockDay = 7;
 SIGNAL47_API int32 DayOfChapter(const FString& Chapter); // "FREEFORM · DAY 8" -> 8; 0 when it names no day
 inline bool Unlocked(int32 BestDay, bool bRule = bLockRule) { return !bRule || BestDay >= UnlockDay; }

 // ---- the way there and back ----
 // May a round of this arena begin from this area (SARO, or the arena's own area: the shooter takes the player there).
 SIGNAL47_API bool AreaOk(const FString& Area, int32 Arena);
 // The player is not in the arena's area: they are taken there (the area entered, put at the start) and INVASION starts once
 // they stand there. True while that is under way (the caller waits); false: already there.
 SIGNAL47_API bool Travel(US47Main* M, int32 Arena);
 // After the round: back to the area and the place they were taken from, when they were taken.
 SIGNAL47_API void Return(US47Main* M);
 // TAFOYA-WALK-20261116: the arena's start, pure: in a walk area with open land (saro, diner; never the drive leg road), within
 // it, clear of the stand-in generator and the lamps. Why says what is wrong.
 SIGNAL47_API bool StartOnFoot(const FArenaDef& A, FString& Why);
 // Live, as a round begins: the player on walkable ground with steps open round them, not held (MoveScale, under a table).
 // Logs "start check ok" or a Warning "start check FAIL: ...".
 SIGNAL47_API bool StartCheck(US47Main* M, int32 Arena);

 SIGNAL47_API TArray<FString> Words();
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
