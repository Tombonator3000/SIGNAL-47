#pragma once
#include "CoreMinimal.h"
#include "S47FieldPay.h"

class US47Main;
class FS47FreeformSession;

// FELT-0212 (Tom, 2 December: «mye skjer, men merkes ikke»), slice A: each field tool answers its own question about a place, and a place
// that answers more than one is felt. See ~/scratch-bm/felt-20261202/six-map.md (A) and audit.md (7, 10, 12, 13, 14).
//
//   photo                          WHAT     what was there
//   needle (magnetometer), survey  WHERE    where exactly it was
//   recording, logger, tape        WHEN     when it was there
//   cast, sample-*                 TOUCHED  that it touched the ground
//
// What a source has answered is read from FS47FieldPay's rows (registered once per Ref and Type), so nothing new is saved for it: a tape
// (paid by its own key, "tape_N") is tied to the source it was taped by with a row of no money under TieRef ("q:src.n3.1"), which no
// other count reads (FirstKindOf finds no source for it). The grade, by how many questions a source has answered: SEEN, PLACED,
// CORROBORATED, DOCUMENTED. Dossier's rule (no counters, no empty boxes) stands: the grade and the questions answered are said on the
// pay slip and in the toast, never as boxes to fill. At the 2nd and the 3rd question a place has answered: a felt moment (its own two
// notes, a toast or a slip line, money outside the allowance, two standing marks), once each, as the rows only ever grow.
//
//   s47.field.Questions  1 the above; 0 exactly as before (EarnFieldFor unchanged, no tie rows, no survey or tape question).
//   s47.field.NeedleFix  1 stand still ~3 s at the strongest pull inside a live bearing circle: the needle's WHERE, paid and pencilled.
//   s47.field.Needle     1 the magnetometer is a held instrument: a dial on screen, a needle that swings with the pull, ticks that
//                        speed up near; 0 the old five-second text ticker.
//   s47.field.TapeFeel   1 the recorder shows REC, its reels and level needle; the stop line says whether something got on the tape.
//   s47.field.CastFeel   1 plaster pours, settles and lifts with sounds; the setting is seen; the lifted cast shows its print's depth.
//   s47.field.NeedleInCircle  (FELT-GAPS-20261205) 1 a pencilled circle (CROSSTALK, crossing, note, call, an event's or a source's) counts
//                        as looked at the moment the player stands in it, but the needle still finds what it points at, and the fix
//                        can be taken, until it is fixed, its cause settled or its place found; 0 as before (the needle drops it at once).
//   s47.field.CountAtSource   (FELT-GAPS-20261205) 1 a needle fix in a circle without a source of its own is tied to the night's source
//                        at the circle's place, and a cast lifted at a source is tied to it (TOUCHED) when lifted, not only on the
//                        shelf: both count for that source's outcome (S47FieldOutcome); 0 as before.
namespace S47FieldQuestions
{
 enum : uint8 { None=0, What=1, Where=2, When=4, Touched=8, All=15 };
 inline constexpr int32 PayTwo=5,PayThree=8,Marks=2,NeedlePay=4,SurveyPay=4;
 inline constexpr const TCHAR* TiePrefix=TEXT("q:");
 SIGNAL47_API bool On();
 SIGNAL47_API bool NeedleFixOn();
 SIGNAL47_API bool NeedleOn();
 SIGNAL47_API bool TapeFeel();
 SIGNAL47_API bool CastFeel();
 SIGNAL47_API bool NeedleInCircleOn(); // FELT-GAPS-20261205
 SIGNAL47_API bool CountAtSourceOn();  // FELT-GAPS-20261205
 struct SIGNAL47_API FTestHold{bool bPrevQ=true,bPrevC=true;explicit FTestHold(int32 Q,int32 C=-1);~FTestHold();};
 // The held instruments (dial, recorder) only in Freeform's live play: never in INVASION, a cinematic, a menu or a held night.
 SIGNAL47_API bool InstrumentsLive(const US47Main* M);
 // ---- pure ----
 SIGNAL47_API uint8 QuestionOf(const FString& Type);
 SIGNAL47_API const TCHAR* Word(uint8 Bit); // "WHAT"
 SIGNAL47_API int32 Count(uint8 Mask);
 SIGNAL47_API FString GradeWord(int32 Count); // "" for none, SEEN, PLACED, CORROBORATED, DOCUMENTED
 SIGNAL47_API FString Names(uint8 Mask);      // "WHAT, WHERE"
 inline FString TieRef(const FString& Src){return FString(TiePrefix)+Src;}
 SIGNAL47_API uint8 Answered(const TArray<FS47FieldPay::FPaid>& Rows,const FString& Ref);
 // The threshold Before -> After reached that pays (2 or 3), else 0; Documented: 4 reached (said, not paid).
 SIGNAL47_API int32 PaidThreshold(uint8 Before,uint8 After);
 SIGNAL47_API bool Documented(uint8 Before,uint8 After);
 SIGNAL47_API int32 PayAt(int32 Threshold);
 SIGNAL47_API FString MomentToast(int32 Count);
 SIGNAL47_API FString SlipLine(int32 Count,uint8 Mask,int32 Paid);
 SIGNAL47_API FString ReceiptLine(uint8 Mask);
 SIGNAL47_API TArray<FString> Words();
 // ---- the session ----
 // Called by EarnFieldFor after a sound Ref's row is noted (Before: what it answered before). Says the receipt's line on an open slip,
 // and the moment at a threshold. Returns the money paid outside the allowance for it.
 SIGNAL47_API int32 Settle(FS47FreeformSession& F,US47Main* M,const FString& Ref,uint8 Before);
 // A piece of evidence paid under its own key, tied to the source it was got at (Type "tape"): a row of no money, then Settle.
 SIGNAL47_API int32 Tie(FS47FreeformSession& F,US47Main* M,const FString& Src,const FString& Type);
 // FELT-GAPS-20261205 (s47.field.CountAtSource): evidence registered under Ref (its own key) that was got at source Src counts for it:
 // Tie(Src,Type) when the switch is on, Src known and not Ref itself. True when a tie row was written now.
 SIGNAL47_API bool TieAtSource(FS47FreeformSession& F,US47Main* M,const FString& Src,const FString& Ref,const FString& Type);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

// FELT-0212: the magnetometer as an instrument (s47.field.Needle, s47.field.NeedleFix). FS47Places::StepNeedle finds what pulls (Find,
// ten times a second) and this keeps the dial, the ticks and the fix.
namespace S47NeedleInstrument
{
 struct FTarget
 {
  bool bAny=false;double Best=1e9;FVector Toward=FVector::ZeroVector;FString What;double AtX=0,AtZ=0; // AtX, AtZ: what pulls, road-local
  // a live bearing circle the player stands in, and what the fix registers against (its source, or its own key)
  bool bCircle=false;double CircleBest=1e9,ToX=0,ToZ=0;FString Ref,Target;int32 Day=0;
  FString Src; // FELT-GAPS-20261205 (s47.field.CountAtSource): with Ref its own key, the night's source at the circle's place (may be empty)
  double Wander=0; // Tafoya Flat: the needle will not settle
 };
 inline constexpr double Range=90,FixM=10,FixHoldS=3,StillM=1.2;
 // Pure: the pull 0..1 at Metres (0 past Range), the ticks' gap in seconds, the fix's reach with the magnetometer's gear edge.
 SIGNAL47_API double Pull(double Metres);
 SIGNAL47_API double TickGap(double Pull01);
 SIGNAL47_API double FixReach(double Edge);
 SIGNAL47_API FString OwnRef(const FString& Target,int32 Day);
 SIGNAL47_API FString FixToast();
 SIGNAL47_API FString FixRecord(int32 Day);
 SIGNAL47_API void Step(US47Main* M,double Dt,TFunctionRef<void(FTarget&)> Find);
 SIGNAL47_API void Rest(US47Main* M);
 // The five-second ticker's words with the dial up: only when the pull's strength rises (1 small lean .. 3 hard over), 0 resets.
 SIGNAL47_API bool Rose(int32 Strength);
 // FELT-GAPS-20261205 (s47.field.NeedleInCircle), pure: whether the needle still looks into a circle. bChecked: as the map has it;
 // bCheckedUnvisited: the same with standing in it not counted; bDone: fixed, its cause settled or its place found. Switch off: !bChecked.
 SIGNAL47_API bool CircleOpen(bool bChecked,bool bCheckedUnvisited,bool bVisited,bool bDone,bool bSwitch);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
