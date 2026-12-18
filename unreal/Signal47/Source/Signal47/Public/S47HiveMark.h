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
//   s47.hive.MarkWorld 1: the channels out in the world (HIVE-MARK2-20261203, below); 0: those as before.
namespace S47HiveAuthor { struct FBook; }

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
 // TUNE-SHOTS-20261203 (dev, the picture test -S47TuneShots=<dir> only; S47TuneShotsTest.cpp): the channels in Mask (bits of EChannel)
 // drawn on the Hive's acts every night past the budget, as s47.hive.MarkOnly does for one; s47.hive.Mark 0 still draws nothing. Ignored
 // (and nothing set) without -S47TuneShots= (or MARK-WORLD-SHOTS-20261203's -S47MarkWorldShots=) on the command line. 0: off.
 SIGNAL47_API void SetTestChannels(uint32 Mask);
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
 // MARK-FEWER-20261203 (Tom 3 Dec 08:45; horror-critique3.md: "fourteen channels make the mark wallpaper"): s47.hive.MarkFewer 1 cuts
 // the notebook (indent, margin, map), the dogs (the week-one three too), the truck's dash and the phone's ring: For refuses them (bShow
 // false, the stage kept), so each does what it did without the mark. The printer had no early mark (nothing asks For for it before night
 // 29); its night-29/30 sheet stays as it was, and the sheet's margin dots (any channel shown that night) now follow the kept channels
 // only. Kept: TUNE zoom, waterfall, readout, OPS line, ground, lights, sound, photo, dishes. An explicit ask still shows a cut channel:
 // s47.hive.MarkOnly or the picture tests' mask (Asked), so dev pictures keep working. 0: every channel as before. ForWith stays pure.
 SIGNAL47_API bool FewerOn();                                    // s47.hive.MarkFewer
 SIGNAL47_API bool CutWith(bool bFewer, EChannel C, int32 Night); // pure: the cut channels
 SIGNAL47_API bool Cut(EChannel C, int32 Night);                  // CutWith(FewerOn(), ...)
 SIGNAL47_API bool Asked(EChannel C);                             // s47.hive.MarkOnly is C, or C is in the picture tests' mask
 SIGNAL47_API bool Refused(EChannel C, int32 Night);              // Cut and not Asked: what For refuses
 // For the self tests: holds the switches (MarkFewer, Mark, MarkOnly; -1 the cvar's own) and the picture mask, and an empty author's
 // book (nothing shown or noticed), and gives all of them back after.
 class SIGNAL47_API FTestHold
 {
 public:
  explicit FTestHold(int32 bFewer, int32 bOn = 1, int32 Only = -1, uint32 Mask = 0);
  ~FTestHold();
  FTestHold(const FTestHold&) = delete;
  FTestHold& operator=(const FTestHold&) = delete;
 private:
  int32 WasFewer = -1, WasOn = -1, WasOnly = -2; uint32 WasMask = 0;
  TUniquePtr<S47HiveAuthor::FBook> WasBook;
 };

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
 SIGNAL47_API int32 ShownNights(EChannel C); // on how many nights of this game C has shown (the dishes: three at most in a game)

 // ---- HIVE-MARK2-20261203: the channels out in the world (TOTAL-PAKKE.md 2.4 F-M, W4, W9) ----
 //   s47.hive.MarkWorld 1 (with s47.hive.Mark): the ground's marks, the lights' formation and the pacer, the dogs, the extra frame's
 //   edge number, the notebook, the phone's ring, the dash's pulse, the fourth dish, the creatures' voices, the player's own sound as the
 //   fourth beat, and night 30's line. 0: those as before (the receiver's channels and the lamps keep s47.hive.Mark alone).
 SIGNAL47_API bool WorldOn();
 // For a Hive act that is not a lure but whose channel the design gives a week-two form (the notebook's indent after a gap, the dogs'
 // fourth toward the lure place, the creatures' fourth on its acts): in week 2 it asks as an honest sign (bLure), else as an act.
 SIGNAL47_API FMark ForAct(EChannel C, int32 Night, int32 Seed, bool bHiveAct);
 // The motif on any clock: beats Period apart, the motif again every Cycle seconds (BeatsIn is this with BeatS and CycleS). Week 1's
 // three is played too when bThree (the dogs, the phone): the three is the background.
 SIGNAL47_API void BeatsInP(const FMark& Mk, double Period, double Cycle, double From, double To, bool bThree, TFunctionRef<void(double At, float Cents, double Len, bool bFourth)> Out);
 SIGNAL47_API float RateOf(float Cents); // a playback rate for a pitch in cents

 // G. The ground: of Count marks round a ring (equal steps), the first four laid as the mark: three on the arc and the fourth .62 of a
 // step on and pulled inside (radius x .7, too near and to the side); week 3 the fourth first; Missing: three and the fourth's place
 // empty (bOutGap). OutSteps: the angle in steps of the ring; OutRadiusK: of the ring's radius. False: this mark lies as before.
 SIGNAL47_API bool GroundSlot(EStage S, int32 Index, int32 Count, double& OutSteps, double& OutRadiusK, bool& bOutGap);
 // H. A formation of lights: Light's offset in spacings, X along the way (the fourth on and forward), Y up (the fourth down); bOutGap:
 // the fourth's empty place (Missing). False: no such light in this stage's mark.
 SIGNAL47_API bool FormationSlot(EStage S, int32 Light, FVector2D& Out, bool& bOutGap);
 // How long the others wait behind the first light when the fourth comes first (week 3), seconds; 0 otherwise.
 SIGNAL47_API double FormationLead(EStage S);
 // I. The dog wave as the mark: up to four barks; each its time (Period apart, the motif's), whether it is from a yard off the line
 // (the fourth: toward the lure place), and whether it whimpers and lies down instead of barking (week 4: the dog nearest the player).
 struct FBark { double T = 0; float Cents = 0.f; bool bOff = false; bool bWhimper = false; };
 SIGNAL47_API void DogBarks(EStage S, double Period, FBark (&Out)[4], int32& OutN);
 // K. The extra frame: week 3 (the empty chair) and week 4 carry an edge number "nnA" on the film's rebate. Burned into the print's
 // pixels (W x H) in the film's orange, small, at the foot; digits and A only.
 SIGNAL47_API bool FrameMarked(EStage S);
 SIGNAL47_API void EdgeNumber(TArray<FColor>& Px, int32 W, int32 H, const FString& Text);
 // F. The notebook: week 2 an indent (pressed through from a page above, seen only as a faint shadow), week 3 the mark pencilled in the
 // margin of the player's own report, mirrored, week 4 the drawing on the map (four of the player's own pencil marks: three places of
 // the week and the next lure's place or their habit). None otherwise.
 enum class ENote : uint8 { None, Indent, Margin, Map };
 SIGNAL47_API ENote NoteForm(EStage S);
 // Phone: the ring's cadence (a ring every RingP seconds, the motif every RingCycle).
 inline constexpr double RingP = 1.5, RingCycle = 9.;
 // M. The dishes: how many the beat aims when the mark is shown (week 3 three at the window and no fourth; week 4 four: three at the
 // window and the fourth, the one nearest the truck, at the truck), and never past DishMost nights a game (Before: nights shown
 // already). 0: as before.
 SIGNAL47_API int32 DishCount(EStage S, int32 Before, bool bQuiet, bool& bOutFourthAtTruck); // bQuiet (s47.dread.Quiet): two at most
 inline constexpr int32 DishMost = 3;
 // W9. The creatures' voices: the greys' clicks carry the motif, the pale one's double pulse is two of the three, the tall one's inhale
 // only the three (the fourth beat is the silence after). Times in Period, cents, lengths (of the clip).
 enum class EVoice : uint8 { Clicks, Double, Inhale };
 SIGNAL47_API void VoiceBeats(EStage S, EVoice V, double Period, double (&OutT)[4], float (&OutCents)[4], float (&OutLen)[4], int32& OutN);
 // Night 30's line, the only time the number stands: "HELD OVER ARRAY 47 SEC  -0 LY  .  .  . ."
 SIGNAL47_API FString HeldLine(int32 Seconds=47);

 // ---- HIVE-MARK3-20261203: the rest of TOTAL-PAKKE.md section 8 (items 1, 3, 4, 7) ----
 //   s47.hive.MarkRest 1 (with s47.hive.Mark and MarkWorld): the fourth point on the player's own photographs of the lights, the player
 //   noticing the ground, the print, the OPS line and the waterfall (the Hive leans on them as on TUNE), fresh marks at a week-3 lure's
 //   place at the catch, and the craft's fourth lamp. 0: those as before.
 SIGNAL47_API bool RestOn();
 // 1. The photographs: week 1 (the week's one fourth, on night 6 or 7) and week 2 (the Hive's lights on a lure's night) only.
 SIGNAL47_API bool PhotoStage(EStage S);
 // Where the fourth point stands on a print (u, v from the top left) of lights at Lights (2 to 8 used; one light: a short spacing), the
 // print Aspect wide to 1 high: .62 of a spacing on past the last light along their line and half a spacing below it (too near, low).
 // False: no lights, a stage with no photo point, or the point would fall off the frame.
 SIGNAL47_API bool PhotoFourth(EStage S, const TArray<FVector2D>& Lights, double Aspect, FVector2D& OutUv);
 // A small soft point of light on film at Uv, drawn into the pixels before the grain: its tint and strength taken from the brightest
 // pixels at the lights already on it (Ref), times Gain (a little dimmer); a core of about 1.5 px on a 640 print and a faint halation.
 SIGNAL47_API void FilmPoint(TArray<FColor>& Px, int32 W, int32 H, const FVector2D& Uv, const TArray<FVector2D>& Ref, float Gain);
 // 2. Noticing: the ground's marks within GroundSeenM with the lamp lit, on foot; an OPS log line that ends in the mark's dots; the
 // waterfall with the mark keyed into its rows on screen for FallSeenS. Channels that are one thing to the player (Group) are noticed
 // as one when the Hive leans (NoticedGroup).
 inline constexpr double GroundSeenM = 6., FallSeenS = 4.;
 SIGNAL47_API bool GroundSeen(double DistM, bool bLamp, bool bOnFoot);
 SIGNAL47_API bool OpsCarries(const FString& Line);
 SIGNAL47_API int32 NoticedGroup(EChannel C);
 // 3. Week 3 (the fourth first): a caught lure whose place is on the land gets its marks there at the catch, before anything lands.
 SIGNAL47_API bool FreshBefore(EStage S, bool bLure, bool bPlace);
 // Only on a site with nothing standing: not armed (which takes in raked, a week case's and a landing's marks), no field visit, no visit
 // under way. Laid with nothing coming to them (FS47FarmSite::ArmFresh).
 SIGNAL47_API bool FreshMayArm(bool bArmed, bool bField, bool bVisitOn);
 // A later arming (the landing) on the fresh marks keeps their layout: they still stand (armed, not raked) at the same place.
 SIGNAL47_API bool FreshKept(bool bFresh, bool bArmed, bool bRaked, bool bSamePlace);
 // 4. The craft's lamps: three equal in a ring and the fourth, from week 2: OutSteps in lamp steps round the ring (2.62: on past the
 // third; week 3 -.62: before the first), OutRadiusK of the ring's radius (.7 inside; week 4 0: under the middle, over the player).
 // False: no fourth lamp (week 1, 28-29).
 SIGNAL47_API bool LampSlot(EStage S, double& OutSteps, double& OutRadiusK);
 // The fourth lamp's light, .1 to 1: lit only on the motif's fourth beat (early: .62 of a step after the third, or first in week 3).
 SIGNAL47_API double FourthLampPulse(const FMark& Mk, double T, double Period);

 // HIVE-NEXT-20261203 (TOTAL-PAKKE.md 7.2 and 8 items 4 and 11).
 // s47.hive.LandOnFresh (1): the landing that follows the Hive's fresh marks (week 3) sets down on them (FS47Happenings::BeginLanding, the
 // Director's landing_trace): the ring's middle the marks' middle, so the marks and the landing agree. 0: where the landing's own draw put it.
 SIGNAL47_API bool LandOnFreshOn();
 // Pure: a landing (not forced from F10, not the spine's night 6) sets down on fresh marks that stand in the area it comes in.
 SIGNAL47_API bool LandsOnFresh(bool bOn, bool bFreshStand, bool bSameArea, bool bForced, bool bSpine);
 // s47.hive.EarTag (1): week 2 (the fourth), once a game, the first site whose marks are laid as the mark has a small yellow ear tag (the
 // missing Hereford's, ALDERETE 25) lying in the fourth mark: no text, no toast. 0: none.
 SIGNAL47_API bool EarTagOn();
 // Pure: the tag lies at this site: on, the site's marks shown as the mark in week 2, and the game's tag night none yet (0) or this one.
 SIGNAL47_API bool EarTagFits(bool bOn, EStage S, bool bShown, int32 TagNight, int32 SiteNight);

 // ---- HORROR-CRIT3-20261203 (scratch-bm/night-20261202/horror-critique3.md, changes 2, 4, 5, 8) ----
 // 2. s47.hive.MarkBigOnce (1): the first lure night the mark shows on TUNE its spurs are plain (BigSpurPx wide, BigSpurH of the
 //    carrier's height, readable without the GAIN); every later night as subtle as before. The false digit (week 3) holds FalseDigitS
 //    (0.3 s) a cycle, long enough to be seen. 0: as before (2.4 px, .32, 0.07 s).
 SIGNAL47_API bool BigOnceOn();
 inline constexpr double SpurPx = 2.4, SpurH = .32, BigSpurPx = 6., BigSpurH = .55;
 // The first night from night 8 on which C was shown in this game (0: none yet). Reads the author's book.
 SIGNAL47_API int32 FirstShownFrom(EChannel C, int32 From);
 // Pure: Mk, shown on Night, is the plain one: on, the week-2 stage, and no earlier night from 8 drew it (FirstNight 0 or Night).
 SIGNAL47_API bool BigNight(bool bOn, const FMark& Mk, int32 Night, int32 FirstNight);
 SIGNAL47_API double FalseDigitS(); // 0.3 with BigOnce, else 0.07
 // s47.hive.MarkPlain (1; TuneShots pictures 3 Dec: week 2 looked as with the mark off): the Hive's carrier on the TUNE zoom is a clear
 // narrow peak while it is in the window (CarrierRest of its keyed height between keys, CarrierPx wide), and from week 2 each spur a
 // narrow peak PlainSpurH of the carrier's keyed height on its beat (PlainSpurOff of that between beats, the fourth PlainFourthK), PlainSpurPx
 // wide; the plain once (MarkBigOnce) twice that. The waterfall's mark short bright traces (FallHalf of the width each side, FallRowsTall rows
 // down), the fourth FallFourth aside. Week 1 (GAIN over 70) and week 3's ruler-flat noise as before. 0: the old sizes.
 SIGNAL47_API bool PlainOn();
 inline constexpr double CarrierRest = .5, CarrierPx = 6., PlainSpurH = .42, PlainSpurOff = .4, PlainFourthK = .8, PlainSpurPx = 3.5;
 inline constexpr float FallHalf = .027f, FallFourth = .075f; inline constexpr int32 FallRowsTall = 3;
 // Pure: a spur's height over the carrier's keyed height (Full 1): bPlain the plain sizes, bBig twice the spur; else the old .32 / .55.
 SIGNAL47_API double SpurHeight(bool bPlain, bool bBig, bool bFourth, bool bOnBeat);
 // Pure: the plain sizes are for Mk only with the switch, the mark shown, and the stages that are meant to read: week 2 (Fourth) and
 // week 4 (FourthIsYou). Week 1, week 3's too-clean stage, 28-30 and the mark off keep the old sizes exactly.
 SIGNAL47_API bool PlainStage(bool bPlain, const FMark& Mk);
 // Pure: the Hive carrier on the TUNE zoom: its keyed height (Full), and this frame's height and width; bDraw false: not drawn.
 struct FCarrierLook { double Full = 0, Amp = 0, Sigma = 0; bool bDraw = false; };
 SIGNAL47_API FCarrierLook CarrierLook(bool bPlainStage, double Level, double H, bool bLive, bool bKeyed, double KeySigma);
 // s47.hive.MarkRising (1; HORROR-CRIT3-20261203, TuneShots pictures d241: week 4 read weaker than week 2): the mark rises week by week, so
 // week 4's spurs (FourthIsYou, with the plain sizes) are never smaller than week 2's on its plain-once night for the same carrier: RisingK
 // times the plain spur (as the plain once), RisingOff of that between beats, and the fourth on the player's dial RisingFourthK, taller
 // than the three; RisingSpurPx wide, the fourth RisingFourthPx so its flanks show either side of the amber TUNED line drawn over it.
 // 0: week 4 with week 2's ordinary plain sizes, as before.
 SIGNAL47_API bool RisingOn();
 inline constexpr double RisingK = 2., RisingOff = .5, RisingFourthK = 1.1, RisingSpurPx = 6., RisingFourthPx = 5.;
 // Pure: Mk gets the rising sizes: the switch, a plain stage (PlainStage) and week 4 (FourthIsYou).
 SIGNAL47_API bool RisingStage(bool bRising, bool bPlainStage, const FMark& Mk);
 // Pure: a spur's height over the carrier's keyed height with the rising week-4 sizes when bRising, else SpurHeight exactly.
 SIGNAL47_API double SpurHeightRising(bool bRising, bool bPlain, bool bBig, bool bFourth, bool bOnBeat);
 // 4. s47.hive.HonestNotice (1): the Hive leans only where the player really looked: the OPS log's new foreign line on screen for
 //    OpsSeenS with the page open (the panel in view, not scrolled away), the TUNE zoom open with the mark drawn on it for TuneSeenS.
 //    0: as before (the page drawn with the line on it; 3 s listening near the carrier).
 SIGNAL47_API bool HonestNoticeOn();
 inline constexpr double OpsSeenS = 3., TuneSeenS = 2.;
 // Pure: Acc grows by Dt while bSeen and drops to 0 when not; true once, on the step it reaches Need.
 SIGNAL47_API bool SeenFor(double& Acc, bool bSeen, double Dt, double Need);
 // 5. s47.hive.RangeWander (1): the OPS line's light years are no countdown. Per game (Seed) the distance wanders from night to night
 //    between -14 and -30 in weeks 2 and 3, once in those weeks comes in to -2..-6 for one night and the next night is far again; only
 //    in week 4 does it close in (-1..-12, still not in order); -0 only on night 30. Never 47. 0: RangeLy (-31 creeping to -0).
 SIGNAL47_API bool RangeWanderOn();
 SIGNAL47_API int32 RangeLyFor(int32 Seed, int32 Night);
 SIGNAL47_API int32 RangeNow(int32 Seed, int32 Night); // RangeLyFor with the switch, else RangeLy
 // 8. s47.hive.FirstFourth (1): the week-1 fourth comes: the first sky print taken on night 6 or 7 (lights in it or not) carries the
 //    fourth point, once in the week (and on more frames that same night). 0: only the low lights photographed on the week's one night.
 SIGNAL47_API bool FirstFourthOn();
 // Pure: on night 6 or 7, with no other night of week 1 already carrying the photo's fourth (ShownOther).
 SIGNAL47_API bool FirstFourthShows(bool bOn, int32 Night, int32 ShownOther);
 SIGNAL47_API int32 PhotoNightsWeekOne(int32 Except); // nights 1-7 but Except whose photo carried the fourth (the book)
 // A frame aims at the sky: its forward (three.js, y up, normalised) at least SkyUp above the horizon.
 inline constexpr double SkyUp = .1;
 SIGNAL47_API bool SkyFrame(const FVector& Forward);
 // Where an unseen point stands on a sky frame with no lights in it: a direction off Forward, a few degrees (seeded by Seed and Shot),
 // never at the middle; the photo's fourth is laid .62 of a spacing on from it.
 SIGNAL47_API FVector SkyPointDir(const FVector& Forward, int32 Seed, int32 Shot);

 // ---- HORROR-CRIT4-20261203 (scratch-bm/night-20261202/horror-critique4.md, changes 1 and 3) ----
 // 1. s47.hive.CleanReads (1; TuneShots pictures d242: week 3 and night 28 read as an ordinary quiet graph): week 3's too-clean zone on
 //    the TUNE zoom is wide (CleanWideDelta beat spacings each side of the carrier, at most CleanWideMaxW of the plot and never narrower
 //    than before), ruler-flat (no noise, no spur between its beats) and ends in a hard edge where the noise starts again. Nights 28-29:
 //    the carrier and its three spurs in the plain sizes, and where the fourth should stand the floor drops flat (GapDipK of the plot
 //    lower, no noise, no spur) for exactly one beat spacing. Weeks 1, 2 and 4 as before. 0: as before.
 SIGNAL47_API bool CleanReadsOn();
 inline constexpr double CleanOldDelta = 2.5, CleanOldRamp = .5, CleanWideDelta = 6., CleanWideMaxW = .2, GapDipK = .045;
 // Pure: the too-clean zone round the carrier, in px: Half each side, Ramp the soft edge after it (0: a hard edge); bDeadBetween: no
 // spur between the beats inside it. bAhead: the stages whose spike comes early (weeks 3 and 4), as the zoom has always drawn it.
 struct FCleanZone { double Half = 0, Ramp = 0; bool bDeadBetween = false; };
 SIGNAL47_API FCleanZone CleanZone(bool bOn, const FMark& Mk, bool bAhead, double Delta, double PlotW);
 // Pure: how clean the trace is at Dist px from the carrier, 0 to 1 (Ramp 0: 1 inside Half, 0 outside; else the old soft ramp exactly).
 SIGNAL47_API double CleanAt(const FCleanZone& Z, double Dist);
 // Pure: nights 28-29 drawn plain (the carrier and the three in the plain sizes, the gap): the switch, the mark shown, Missing.
 SIGNAL47_API bool MissingPlain(bool bOn, const FMark& Mk);
 // Pure: X lies in the gap, one beat spacing (Delta) wide, centred on the fourth's place GapX.
 SIGNAL47_API bool InGap(double X, double GapX, double Delta);
 // 3. s47.hive.FallRising (1; TuneShots pictures d242: week 4's waterfall blocks were smaller than week 2's): week 4's marked traces in
 //    the waterfall are FallRiseWide times as wide and FallRiseRows rows long (the fourth further aside so the hook still reads), and the
 //    burn after the carrier has gone keeps that size for FallRiseBurnS. Week 1, week 3 and week 2 as before. 0: as before.
 SIGNAL47_API bool FallRisingOn();
 inline constexpr float FallRiseWide = 1.5f; inline constexpr int32 FallRiseRows = 4; inline constexpr double FallBurnS = 90., FallRiseBurnS = 180.;
 // Pure: a beat's trace in the waterfall: Half its half width (of the window), Rows rows down, Fourth how far aside the fourth stands;
 // the burn's half width, rows and seconds. bPlain: PlainStage (weeks 2 and 4 with s47.hive.MarkPlain).
 struct FFallSize { float Half = .009f; int32 Rows = 1; float Fourth = .03f; float BurnHalf = .009f; int32 BurnRows = 1; double BurnS = FallBurnS; };
 SIGNAL47_API FFallSize FallSize(bool bRising, bool bPlain, EStage S);
 SIGNAL47_API float FallArea(const FFallSize& Z); // a trace's area: its width times its rows

 // ---- GROUND-SEEN-20261203 (markworld shots d245: 5 m off with the lamp on them the marks were one faint ring in the dirt) ----
 // s47.hive.GroundReads (1; with s47.hive.MarkWorld): the four marks laid as the Hive's mark (GroundSlot's stages) read as pressed
 // imprints: a darker wall, a darkest core, a lighter rim of soil pressed up round them and dust pushed out (week 4: a faint scorch
 // instead), matte so the lamp's hotspot does not turn them into a grey plate; and they lie in the mark's own straight line (three
 // GroundStepM apart, the fourth .62 of a step on and half a step to the inside), turned round the ring clear of the herd (GroundTurn).
 // The ring's other marks as before. 0: exactly as before (the old disc round the ring).
 SIGNAL47_API bool GroundReadsOn();
 inline constexpr double GroundStepM = 1.85, GroundCowClearM = 2.4;
 // Pure: how a Hive mark looks on the ground. bReads false (or week 1's three): the old disc, W x D 1.5 x .8 m, StepM 0 (round the
 // ring). Sizes in metres at full size (the site scales them on a street front); colours linear albedo.
 struct FGroundLook
 {
  bool bReads = false;
  double W = 1.5, D = .8;                                    // the pressed wall
  FLinearColor Wall = FLinearColor(.035f, .028f, .02f); float WallRough = .95f; // (matte by roughness alone: no Specular parameter on the web materials)
  double CoreK = 0; FLinearColor Core = FLinearColor::Black;  // the deepest part, of the wall's size (0: none)
  double RimK = 0; FLinearColor Rim = FLinearColor::Black;    // soil pressed up round it (0: none)
  double HaloK = 0; FLinearColor Halo = FLinearColor::Black; float HaloOpacity = 0.f; bool bScorch = false; // dust pushed out; week 4 a scorch
  double StepM = 0;                                          // > 0: the four in the mark's straight line this far apart
  double Fresh = 0;                                          // 0..1: week 2 .55, week 3 .75, nights 28-29 .85, week 4 and 30 1
 };
 SIGNAL47_API FGroundLook GroundLook(bool bReads, EStage S);
 SIGNAL47_API float GroundLum(const FLinearColor& C); // a colour's luminance (the self test's "darker")
 // Pure: the Index'th (0..3) of the four in the line, in steps: X along the line (centred on it), Y to the side (< 0: toward the
 // ring's middle). Week 3 mirrored, Missing: the gap's place (bOutGap). False: week 1's three or Index out of range.
 SIGNAL47_API bool GroundLine(EStage S, int32 Index, FVector2D& Out, bool& bOutGap);
 // Pure: of Turns equal turns of the ring (k * 2 pi / Turns, the ring's own steps), the first where the Four and the Rest of the ring
 // (offsets from the middle at turn 0) all stand ClearM from every cow (offsets from the middle); none: the first where the Four do;
 // none: the one with the most room for the Four. 0 with no cows.
 SIGNAL47_API int32 GroundTurn(TArrayView<const FVector2D> Four, TArrayView<const FVector2D> Rest, TArrayView<const FVector2D> Cows, int32 Turns, double ClearM);

 // ---- GROUND-FX-20261203 (Tom 3 Dec: «Merker i bakken må være Niagara fx / Unreal shaders etc») ----
 // s47.hive.GroundFx (1; on top of s47.hive.GroundReads, which lays the four): each of the four is a projected deferred decal that
 // follows the ground, M_Fab1123_SurfaceDecal (the FAB pack's PBR decal: colour x Tint x AO, a tangent normal, roughness, a soft torn
 // region) fed per mark with maps made here (a pressed bowl with a pushed-up rim in the normal; the darker wall and darkest core in
 // the AO; matte roughness), and a second, wider decal for the dust pushed out (week 4: a char of the pack's cracked mud). Niagara:
 // a little dust settling once when the lamp first falls on the night's marks (NS_S47_Smoke), and in week 4 a faint ember at the
 // fourth (NS_S47_Glow, tiny and dim). 0: the GroundReads pieces (cylinders) exactly as before; the decal material missing: the same.
 SIGNAL47_API bool GroundFxOn();
 inline constexpr const TCHAR* GroundFxDecal = TEXT("/Game/Licensed/Fab20261123/Surfaces/M_Fab1123_SurfaceDecal.M_Fab1123_SurfaceDecal");
 inline constexpr const TCHAR* GroundFxCharColor = TEXT("/Game/Licensed/Fab20261123/Surfaces/T_Fab1123_CrackedMud_BaseColor.T_Fab1123_CrackedMud_BaseColor");
 inline constexpr const TCHAR* GroundFxCharNormal = TEXT("/Game/Licensed/Fab20261123/Surfaces/T_Fab1123_CrackedMud_Normal.T_Fab1123_CrackedMud_Normal");
 inline constexpr const TCHAR* GroundFxCharOrh = TEXT("/Game/Licensed/Fab20261123/Surfaces/T_Fab1123_CrackedMud_ORH.T_Fab1123_CrackedMud_ORH");
 /** The object's package is in this build (FPackageName::DoesPackageExist; false for an empty or malformed path). */
 SIGNAL47_API bool GroundFxHas(const TCHAR* ObjectPath);
 // Which pieces a Hive mark is drawn with: the old disc, GroundReads' cylinders, or GroundFx's decals. Pure.
 enum class EGroundPath : uint8 { Old, Reads, Fx };
 SIGNAL47_API EGroundPath GroundPath(bool bReadsOn, bool bFxOn, bool bLookReads, bool bDecalThere);
 // GROUND-FX2-20261203 (d247's stills: each mark a flat, uniformly dark ellipse, a hole in the picture; no rim, no wall, no dust):
 // the imprint is the farm's own kind of dirt, not a flat colour. Its colour is a FAB soil scan (the gravel road's fine dirt, the most
 // neutral of the pack's three: its mean linear colour below, measured off the prepared 2K PNG) tinted to the colour wanted, darkened
 // only by the AO map made here (wall ~.45 of the rim, floor ~.55: no black), the bowl and a wider, higher, crumbly rim baked into the
 // normal with the relief exaggerated for a grazing lamp (NormalGain). The dust is the same scan, lighter than the ground; week 4's
 // char the cracked mud brought dark but not black. The soil scan missing: the plain maps, the same colours.
 inline constexpr const TCHAR* GroundFxSoilColor = TEXT("/Game/Licensed/Fab20261123/Surfaces/T_Fab1123_GravelRoad_BaseColor.T_Fab1123_GravelRoad_BaseColor");
 inline constexpr const TCHAR* GroundFxSoilNormal = TEXT("/Game/Licensed/Fab20261123/Surfaces/T_Fab1123_GravelRoad_Normal.T_Fab1123_GravelRoad_Normal");
 inline constexpr const TCHAR* GroundFxSoilOrh = TEXT("/Game/Licensed/Fab20261123/Surfaces/T_Fab1123_GravelRoad_ORH.T_Fab1123_GravelRoad_ORH");
 inline constexpr float GroundFxSoilMean[3] = {.189f, .154f, .126f}; // T_Fab1123_GravelRoad_BaseColor, linear
 inline constexpr float GroundFxCharMean[3] = {.241f, .115f, .075f}; // T_Fab1123_CrackedMud_BaseColor, linear
 inline constexpr double GroundFxSoilSpanM = 2.;                       // the scans' own size on the ground (the pack's span_m)
 // the farm's flats under the lamp, linear luminance, about (d246: GroundReads' rim cylinders, .30, read the ground's own brightness)
 inline constexpr float GroundFxGroundLum = .30f;
 // Pure: the decal's Tint for a colour wanted over a scan of mean colour Mean (per channel Want / Mean; null Mean: the plain white
 // map, Want itself). Clamped to 0..12.
 SIGNAL47_API FLinearColor GroundFxTint(const FLinearColor& Want, const float* Mean);
 // Pure: the decals for a GroundLook at the site's scale K (1 open ground, .75 a street front). Radii in metres, in the mark's own
 // frame (X along W). The wall's edge is GroundLook's W x D; the imprint decal reaches past it to the pressed-up rim's outer edge,
 // wider than GroundLook's RimK (GroundFxRimWiden), and the dust further (at least GroundFxHaloOver of the imprint).
 inline constexpr double GroundFxRimWiden = 2.2, GroundFxHaloOver = 1.5, GroundFxNormalGain = 2.;
 struct FGroundFx
 {
  double PrintRX = 0, PrintRY = 0;        // the rim's outer edge (the imprint decal's soft region)
  double WallFrac = 1, CoreFrac = 0;      // the wall's edge and the core's, of the rim's radius
  double HaloRX = 0, HaloRY = 0;          // the dust pushed out, or week 4's char
  double PrintHalfM = 0, HaloHalfM = 0;   // each decal's box, half its side (it lies square to the world: the maps are turned instead)
  double DepthCm = 35;                    // the box's half depth along the projection: the ground's rise and fall under it
  float FadeScreen = .004f;               // the decal's fade screen size (a 1.3 m mark stays drawn far past 20 m)
  double BowlM = 0, RimUpM = 0;           // the bowl's depth at the middle, the rim's rise (only the normal map shows them)
  double NormalGain = 1;                  // the relief's slopes times this in the normal map (a grazing lamp reads 2x as true)
  double FadeM = 0, TearM = 0;            // the imprint's soft edge (the rim's outer slope into the ground) and its torn, crumbly edge
  FLinearColor Tint = FLinearColor::White; // the rim's colour wanted (linear albedo); the wall and floor darker by the AO map
  float WallAO = 1.f, CoreAO = 1.f;       // the inner wall's colour and the floor's (the core) over the rim's
  float RoughRim = .92f, RoughPit = 1.f;  // matte (no hotspot sheen)
  FLinearColor Halo = FLinearColor::Black; float HaloOpacity = 0.f; bool bScorch = false; // the dust's (or char's) colour wanted
  float DustAlpha = .22f; FLinearColor Dust = FLinearColor(.58f, .50f, .38f); // the settling puffs (NS_S47_Smoke): lit dust, lighter than the ground
  int32 MapSize = 256;                    // the imprint's normal and AO maps, texels a side (~7 mm a texel: the clods resolved)
 // GROUND-FX3-20261204 (s47.hive.GroundFx3): the round-3 shape and maps (false: exactly GROUND-FX2's). Fractions of the rim's radius.
 bool bFx3 = false;
 double WallBand = 0;                    // the wall's steep band just inside its edge (the crisp dark line round the floor)
 double LipFrac = 0;                     // the scorched lip just outside the edge (pale, AO 1), then the rim's outer slope at RimAO
 float RimAO = 1.f;                      // the rim's outer slope over the lip's colour (about the ground's own brightness)
 double GrooveM = 0, GrooveW = 0;        // the floor's two pressed rings: depth (m) and half width (of the rim's radius)
 int32 Pebbles = 0; double PebbleRM = 0; // small stones shoved out onto the rim (count, the largest radius in m)
 };
 SIGNAL47_API FGroundFx GroundFxLook(const FGroundLook& L, double K);
 // GROUND-FX3-20261204 (d249: «utseendet er ikke vurdert»; d247/d249 stills: the four read as flat dark puddles; N-12): s47.hive.GroundFx3
 // (1; under s47.hive.GroundFx): each imprint reads as a deliberate print pressed and burnt into the desert soil, and the four stay apart
 // so the hook reads in the lamp's cone at 5 m: the rim narrower (GroundFx3RimWiden) and the dust a thin skirt (GroundFx3HaloOver, lower
 // opacity), so plain ground shows between the prints; the floor about the ground's own brightness and smoother (pressed: roughness
 // .68, week 4 glazed .55, darker by the burn), a steep wall band with a crisp dark line, a pale scorched lip just outside it (the
 // decal's Tint), the rim's outer slope back near the ground, two faint pressed rings in the floor, and pebbles shoved out onto the rim
 // (with contact shadows); the relief's slopes GroundFx3Gain for the grazing lamp. 0: GROUND-FX2's look exactly.
 SIGNAL47_API bool GroundFx3On();
 // PHOTO-DECAL-MARKS-20261204 (N-12 follow-up): s47.hive.PhotoDecalMarks (1): a photo's "marks in the ground" claim counts the Hive's four
 // also while they are drawn as decals (GroundFx hides their walls, so FS47FarmSite::PhotoMarks missed them and the claim needed the
 // ring's other marks in frame). 0: as before (the visible pieces only).
 SIGNAL47_API bool PhotoDecalMarksOn();
 // Pure: a mark drawn as a decal counts in the claim (the switch, the site shown, this mark drawn so).
 SIGNAL47_API bool PhotoDecalCounts(bool bOn, bool bShown, bool bDrawnAsDecal);
 // Pure: the claim's box for one such mark: AtUE its middle on the ground (engine cm), HalfCm the print's half width; 2 cm high.
 SIGNAL47_API FBox PhotoDecalBox(const FVector& AtUE, double HalfCm);
 inline constexpr double GroundFx3RimWiden = 1.2, GroundFx3HaloOver = 1.15, GroundFx3Gain = 2.4;
 // Pure: bRound3 false is GroundFxLook(L, K) exactly.
 SIGNAL47_API FGroundFx GroundFxLook(const FGroundLook& L, double K, bool bRound3);
 // Pure: the imprint's height (m, < 0 pressed in, > 0 pushed up) at Lx, Ly metres from its middle in its own frame; 0 past the rim.
 SIGNAL47_API double GroundFxHeight(const FGroundFx& F, double Lx, double Ly);
 // Pure: the imprint's two maps, MapSize x MapSize, row-major, square to the world (U along world X, V along world Y; metres from the
 // middle (U - .5) x 2 PrintHalfM), the mark turned by Turn (radians, its W axis from world X toward world Y). Normal: tangent RG (a
 // decal's tangent frame at yaw 0 is world X, Y: the engine's TransformTangentNormalToWorld for decals, local Z -> tangent X and
 // local Y -> tangent Y, the box pitched -90 so local Z is world X), B up; the slopes times NormalGain. Orh: R the AO (the rim 1, the
 // inner wall WallAO, the floor CoreAO, a clods' speckle over it), G the roughness, B 0. Seed: the clods' noise.
 SIGNAL47_API void GroundFxMaps(const FGroundFx& F, double Turn, uint32 Seed, TArray<FColor>& OutNormal, TArray<FColor>& OutOrh);
 /** A decal's screen size (its box's bounding radius over the view's half height) at DistM with a vertical Fov in degrees. Pure. */
 SIGNAL47_API double GroundFxScreen(const FGroundFx& F, double DistM, double FovDeg);
 /** The lamp falls on a mark: lit, on foot, within GroundSeenM and the view within about 25 degrees of it. Pure. */
 SIGNAL47_API bool GroundFxLit(bool bLamp, bool bOnFoot, double DistM, double CosToMark);
 inline constexpr double GroundFxDustS = .55, GroundFxEmberM = 30.; // the dust: seconds at each mark; the ember drawn within this
 inline constexpr double GroundFxEmberBright = .06;
 inline constexpr int32 GroundFxSortDust = 90; // the dust's (or char's) decal; the imprint's one over it: over every decal of the farm's ground                    // the ember's breath at its fullest (GROUND-FX2: .03 was not seen)

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
