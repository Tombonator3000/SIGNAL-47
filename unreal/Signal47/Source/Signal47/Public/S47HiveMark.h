#pragma once
#include "CoreMinimal.h"

// HIVE-MARK-20261203 (Tom 2 Dec, 23:13: «Hvis hive lokking kommer på TUNE må det komme litt ekstra grafisk identitet som hinter spiller /
// noe som ikke hører hjemme der: en ukjent linje i OPS-loggen. Vi må koble alt med skrekk, signaler, ufoer, aliens, hive sammen. En total
// pakke.»; scratch-bm/night-20261202/TOTAL-PAKKE.md, sections 2 and 4.3). The one mark every channel of the Hive draws or plays: three
// equal beats (or points), and a fourth that comes too early and falls off the line. In time: three beats P apart, the fourth .62 P after
// the third, a quarter tone lower and .6 as long. In space: (0,0), (1,0), (2,0) and (2.62, -.5). In frequency: the fourth keyed below the
// carrier, so the waterfall draws the hook by itself. In text: ".  .  . .". What it means changes week by week (StageFor):
//   1-7 Three (only the three; the week's one fourth on night 6 or 7), 8-14 Fourth (only on the Hive's lures), 15-21 FourthFirst (the
//   fourth comes first, mirrored; on the Hive's acts that are not lures, the lures lose it), 22-27 FourthIsYou (the fourth is the player:
//   their sound, their place, their dial), 28-29 Missing (three and a gap), 30 Complete.
// It is never explained (no thought, toast, line or record names it), it is only ever the Hive's (crypt ids, the world's own oddities,
// the week cases and the big nights' fixed parts never carry it), it never pays and never shows 47. A budget per night (Budget) keeps it
// rare: week 1 one channel in the whole week, week 2 one or two and only on the Hive's nights, week 3 two or three, week 4 up to four;
// never both text channels (OPS and the printer) on one night before night 29; two nights a week with no mark at all. Where the player
// noticed it (NoteNoticed) the Hive leans on that channel a little (at most .3 of its quiet nights).
// Pure, no engine types, like S47HiveCore; what was shown and noticed is kept in the author's book (S47HiveAuthor::FBook, saved).
//   s47.hive.Mark     1: the channels draw and play the mark. 0: no channel draws it, everything as before.
//   s47.hive.MarkOnly <channel> (dev, -1 off): only that channel, every night, past the budget (pictures for Tom).
namespace S47HiveMark
{
 enum class EStage : uint8 { Three, Fourth, FourthFirst, FourthIsYou, Missing, Complete };
 enum class EChannel : uint8 { TuneZoom, Waterfall, Readout, OpsLine, Printer, Notebook, Ground, Lights, Dogs, Sound, Photo, Phone, Dash, Dishes, Count };
 struct FMark
 {
  EStage Stage=EStage::Three;
  float Strength=0.f;  // how plainly, 0 to 1 (.15 the week-one three, 1 the end)
  bool bMirror=false;  // the fourth first (week 3)
  bool bOnPlayer=false;// the fourth is the player's (week 4)
  bool bShow=false;    // false: draw nothing of it (the budget, a quiet night, not the Hive's, week 2 and not a lure, week 3 and a lure)
 };

 SIGNAL47_API bool On();          // s47.hive.Mark
 SIGNAL47_API int32 OnlyChannel(); // s47.hive.MarkOnly (-1: none)
 SIGNAL47_API EStage StageFor(int32 Night);
 SIGNAL47_API const TCHAR* StageName(EStage S);
 SIGNAL47_API const TCHAR* ChannelName(EChannel C);
 // Channels that are one thing to the player count once in the budget: the receiver's zoom, its waterfall and the monitor's key are the
 // same keying ("sound and picture are the same object").
 SIGNAL47_API int32 Group(EChannel C);
 SIGNAL47_API bool TextChannel(EChannel C); // OPS and the printer
 // The week's one fourth in week 1 (night 6 or 7), and the two nights a week (2 to 4) with no mark at all. Pure.
 SIGNAL47_API int32 WeekOneNight(int32 Seed);
 SIGNAL47_API bool QuietNight(int32 Seed, int32 Night);
 SIGNAL47_API int32 Cap(EStage S); // channel groups a night
 // Whether C may show tonight with ShownTonight (bits of EChannel) already shown. Pure.
 SIGNAL47_API bool Budget(EChannel C, int32 Night, int32 Seed, uint32 ShownTonight);
 // The one call every drawer makes. bHiveAct: this belongs to the Hive's plan; bLure: it is a lure. Pure with the switch, the dev channel,
 // what was shown tonight and how often the player noticed C given.
 SIGNAL47_API FMark ForWith(bool bOn, int32 Only, EChannel C, int32 Night, int32 Seed, bool bHiveAct, bool bLure, uint32 ShownTonight, int32 Noticed);
 SIGNAL47_API FMark For(EChannel C, int32 Night, int32 Seed, bool bHiveAct, bool bLure);

 // ---- the shape ----
 SIGNAL47_API void Points(EStage S, FVector2D (&Out)[4], int32& OutN); // (0,0),(1,0),(2,0),(2.62,-.5); mirrored in week 3; Missing: N 3, Out[3] the gap
 SIGNAL47_API void Beats(EStage S, double Period, double (&OutT)[4], float (&OutCents)[4], float (&OutLen)[4], int32& OutN); // in time order; the fourth -50 cents, .6 long
 SIGNAL47_API int32 FourthOf(EStage S); // which of Beats is the fourth (-1: none)
 SIGNAL47_API double FourthKHz();       // -0.5: the fourth beat's carrier, below the carrier
 SIGNAL47_API FString Text(EStage S);   // ".  .  . ." / ". .  .  ." / ".  .  ."
 SIGNAL47_API uint8 FalseDigit();       // seven-segment bits a..g (bit 0 a): a, b, c, d lit, g dark: a closed hook
 SIGNAL47_API FString FilmFrame(int32 Before); // "12A"
 SIGNAL47_API int32 RangeLy(int32 Night);      // -31 on night 8 creeping to -0 on night 30; never -47
 SIGNAL47_API FString RangeText(int32 Night);  // "-31 LY"

 // ---- the motif on a clock (the receiver's key, the lamps) ----
 inline constexpr double BeatS = .42, CycleS = 7.5; // a beat's spacing and the motif's repeat on the monitor's clock
 // The beat of Mk keyed at T (0..3, in Beats' order), -1 none. Nothing before week 2 (the three is the survey's own key).
 SIGNAL47_API int32 BeatAt(const FMark& Mk, double T);
 // Each beat onset in (From, To]: its time, its cents, its length (seconds) and whether it is the fourth.
 SIGNAL47_API void BeatsIn(const FMark& Mk, double From, double To, TFunctionRef<void(double At, float Cents, double Len, bool bFourth)> Out);
 // A lamp's pulse, 0 to 1, in the motif (Period between beats, the motif again every 4.4 Periods); Fallback when the mark is not shown.
 SIGNAL47_API double LampPulse(const FMark& Mk, double T, double Period, double Fallback);

 // ---- what was shown and noticed (the author's book) ----
 SIGNAL47_API void NoteShown(EChannel C, int32 Night);
 SIGNAL47_API uint32 ShownTonight(int32 Night);
 SIGNAL47_API bool Shown(EChannel C, int32 Night);
 SIGNAL47_API void NoteNoticed(EChannel C, int32 Night);
 SIGNAL47_API int32 Noticed(EChannel C);
 // A new game or a save opened (S47HiveAuthor::Begin): the session's once-a-night notes start again; Session() moves (the waterfall's
 // burn is dropped with it).
 SIGNAL47_API void ResetSession();
 SIGNAL47_API uint32 Session();

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
