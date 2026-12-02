#pragma once
#include "CoreMinimal.h"
struct FS47AlbumShot;
class US47Main;

// PHOTO-LOOP-20261122 (Tom 22 November, A4 (a) to (d) of the question sheet: yes to all four; PHOTO-OWN-20261120 and the critics' reading
// of the photo loop, Docs/Research/Gameplay/FOTO_LOKKE_KRITIKK_2026-11-20.md): a photograph a skill, a wasted trip something learned.
// Four changes woven into what is there, each with a console variable that brings the old behaviour back (0):
//   s47.photo.Coherence       1: a frame that shows its subject and a known landmark pays CoherencePay more, outside the week's field
//                                allowance, as close work does; the pay slip and the print say which landmark. The landmarks are kept on
//                                the frame at the exposure as LandmarkTarget + id, by the photo tests that are there: the album's own
//                                subjects (the dish array, only from ArrayOutM outside it; the Mesa Diner's sign) and the Director's frame
//                                test of drawn things (the windmill on the Baca lease, the trailer park's water tower). Once a claim
//                                (its own once-only pay) and once a night record (review: FS47FreeformSession::PayNightCoherence); a
//                                later frame of the same record says the landmark went with its first print.
//   s47.photo.PayAtPickup     1: what a print is owed (its claims and its night's field record) is registered and paid as the print is
//                                picked up: from the fixer tray at SARO's wet bench, or over the Caliche film counter; OPS files what is left
//                                (an older print, one picked up with this at 0). Not when it is developed.
//   s47.photo.NarrowAfterMiss 1: a trip into a bearing's circle that brought nothing back (no frame with something on it, no find taken)
//                                is a miss; after MissesToNarrow of them in a row the next bearing given is a step narrower (the mended
//                                branches' ladder, FS47Places::SpreadFor), a bearing called in from out there never under CallFloor
//                                (DECISIONS, ANYWHERE: at least 15 degrees). The slip says so; a trip that brought something back clears them.
//   s47.photo.DriveOut        1: once in each EveryNights nights from FromNight, a harmless thing to drive out to: two lights backing a
//                                stock trailer up to a gate far out on the land, called in on the CB (or passed on by Dale on the walkie),
//                                the ANYWHERE way: a vague circle on the map, a photo chance, nothing explained (S47DriveOut.cpp).
// Saved: nothing here. The landmark is a target on the frame (saved with the album), the night records it was paid for the session's
// ("minutes", optional), the misses and a trip's start are the bearings' (FS47Places, optional keys), the drive-out is its circle and its records. An older save reads as no misses and nothing to judge.
// FELT-0212 (s47.photo.LiveFocus, ShutterFeel; S47PhotoLoop (f) below): what the Freeform viewfinder draws live, as the photo lab
// (FS47PhotoLab::Update) smooths it each frame and hands it through US47UI::Viewfinder to the HUD (SS47Hud's viewfinder). bOn false: the
// finder as before.
struct FS47LiveFinder
{
 bool bOn=false;
 bool bSubject=false,bSteady=false;
 int32 Band=0;               // 0 far or nothing, 1 within 70 m, 2 within 30 m, 3 within 12 m
 float Split=1.f;            // the rangefinder's two halves apart: 1 wide open, 0 closed
 float Steady=0.f;           // the STEADY needle's way to its mark, 0 to 1
 float Shake=0.f;            // how hard the hand swings that needle, 0 to 1
 float Price=0.f;            // the light meter's reading, 0 to 1 (what is out there, and how much they mind the player)
 float Tell=0.f;             // the meter slammed to the pin, 1 falling to 0
 int32 Frames=-1,FramesWas=-1; // the roll's frame counter (-1 none) and the number it is turning over from
 float Roll=1.f;             // the counter's turn, 0 to 1 (1: at rest)
 FString Stamp;              // the data back's word after a frame (IN FRAME, HOT FRAME, NOTHING ...)
 float StampT=0.f;           // its strength, 1 falling to 0
 int32 StampKind=0;          // 0 dim, 1 caught, 2 hot
};

namespace S47PhotoLoop
{
 SIGNAL47_API bool Coherence();
 SIGNAL47_API bool PayAtPickup();
 SIGNAL47_API bool NarrowAfterMiss();
 SIGNAL47_API bool DriveOut();

 // ---- (a) the frame that shows where
 inline constexpr const TCHAR* LandmarkTarget=TEXT("freeform-landmark:");
 inline constexpr int32 CoherencePay=10;
 // The array counts only from this far outside it (every dish this far off): in the yard it stands behind every frame.
 inline constexpr double ArrayOutM=150.;
 // The landmarks by id, in the order they are named: "array", "windmill", "tower", "diner".
 SIGNAL47_API const TArray<FString>& Landmarks();
 SIGNAL47_API FString LandmarkKey(const FString& Id);
 // "the dish array", "the windmill on the Baca lease", "the trailer park's water tower", "the Mesa Diner's sign"; empty for no landmark.
 SIGNAL47_API FString LandmarkWords(const FString& Id);
 // Pure: the landmark a frame (its Targets) shows with ClaimId's own subject ("freeform:" + ClaimId on it); empty when it shows none,
 // when the claim is a place's own photograph (the place is the subject), when the landmark is the subject's own ground (a forced
 // cabinet in the array), or for a trip camera's frame (nobody framed it).
 SIGNAL47_API FString CoherentWith(const TArray<TPair<FString,FVector2D>>& Targets,const FString& ClaimId,bool bTrip);
 // Pure: the landmark on a frame (a night's field record: its subject is in the frame by NightPhotoShows); empty for none or bTrip.
 SIGNAL47_API FString LandmarkIn(const TArray<TPair<FString,FVector2D>>& Targets,bool bTrip);
 // The words: the pay slip's line, the toast without a slip, the print's line at pickup, the receipt's tail.
 SIGNAL47_API FString SlipLine(const FString& Id,int32 Pay);
 SIGNAL47_API FString ToastLine(const FString& Id,int32 Pay);
 SIGNAL47_API FString PrintLine(const FString& Id);
 SIGNAL47_API FString ReceiptLine(const FString& Id,int32 Pay);
 // A later frame of a night record already paid for its landmark: the slip's line and the receipt's tail (no money in either).
 SIGNAL47_API FString SlipBeforeLine(const FString& Id);
 SIGNAL47_API FString ReceiptBeforeLine(const FString& Id);

 // ---- (b) paid as it is picked up
 // The wet bench registers what its print is owed: with s47.loop.Desk (its claims, as before) or with PayAtPickup.
 SIGNAL47_API bool BenchPays();
 // Pure: the rule behind it. PAY-AT-OPS-20261127 (s47.econ.PayAtOps, S47PhotoOwn::PayAtOps): with bAtOps neither the bench nor the counter
 // pays; without it the old rule (the bench with s47.loop.Desk or PayAtPickup), exactly.
 inline bool BenchPaysFor(bool bDesk,bool bPickup,bool bAtOps){return !bAtOps&&(bDesk||bPickup);}
 inline bool CounterPaysFor(bool bPickup,bool bAtOps){return !bAtOps&&bPickup;}
 // PAY-AT-OPS-20261127: the OPS PC's PHOTO PAY. One filed print (a developed original with an unpaid claim, or a field record due):
 // its key (the claim's id, or the frame's for a record), what it is owed of the allowance at most, and whether it is already paid.
 struct FFiled{FString Key;int32 Owed=0;bool bPaid=false;};
 struct FFiledPlan{TArray<FString> Keys;int32 Filed=0,Owed=0,FromAllowance=0,Kept=0,KeptOwed=0;};
 // Pure: what one PAY FILED PRINTS does. Of the Filed unpaid filed prints (a paid one never again, one key once), in order, each one is
 // paid now (Keys, owed Owed, FromAllowance of it inside the cap) while what the ones before it are owed is under Left, the week's
 // allowance left (the last may be paid in part, as a registration always was); the rest (Kept, owed KeptOwed) stay filed and are paid
 // after Monday's reset. Left 0: nothing now (the key is off: AllowanceUsedWhy). The pay itself is the registrations' own (EarnSide).
 SIGNAL47_API FFiledPlan PlanFiled(const TArray<FFiled>& Filed,int32 Left);
 // The words: the panel's lines (no "taken": a 1986 desk's few words).
 SIGNAL47_API FString FiledRow(const FString& Frame,const FString& Shows,int32 Owed);
 SIGNAL47_API FString FiledSum(const FFiledPlan& Plan,int32 Left,int32 Cap);
 SIGNAL47_API FString CounterOpsTail();
 SIGNAL47_API FString AllowanceUsedWhy();   // "Allowance used. Resets Monday."
 SIGNAL47_API FString NothingPaidLine();    // PAY pressed and no registration took (said, never silent)
 // The film counter's line as the prints are collected: Registered of them paid over the counter (PayAtPickup), or the old line.
 SIGNAL47_API FString CounterLine(int32 Prints,int32 Registered,bool bAtPickup);

 // ---- (c) a narrower bearing after empty trips
 inline constexpr int32 MissesToNarrow=2,MostMisses=9;
 // CallFloor: a bearing called in from out there is never narrower than this (DECISIONS, ANYWHERE). A trip is over once the player is back
 // within BackAtSaroM of SARO (TripLeadS after the circle was entered), or TripWindowS after it was entered, or when its slip goes cold. A
 // frame counts from TripLeadS before the circle was entered (taken on the way in).
 inline constexpr double CallFloor=15.,TripWindowS=4*3600.,TripLeadS=600.,BackAtSaroM=300.; // (game seconds: a night of 11 hours goes by in about 45 minutes)
 // Pure: one step narrower on the ladder of FS47Places::SpreadFor (40, 20, 12, 7, 4), never under Floor, never wider than Spread.
 SIGNAL47_API double Narrower(double Spread,double Floor);
 // Pure: whether a frame brought something back: a claim, a night's subject, or a small thing for the enlarger on it.
 SIGNAL47_API bool FrameFinds(const FS47AlbumShot& Shot);
 // Pure: whether any frame taken from From - TripLeadS to To brought something back.
 SIGNAL47_API bool TripFound(const TArray<FS47AlbumShot>& Shots,double From,double To);
 // Pure: the misses after a trip (found: none).
 inline int32 MissesAfter(int32 Misses,bool bFound){return bFound?0:FMath::Min(FMath::Max(0,Misses)+1,MostMisses);}
 // The words: the slip's own line (upper case), the record's tail, the call's tail, the toast when the second miss is in.
 SIGNAL47_API FString NarrowSlipWords(double Spread);
 SIGNAL47_API FString NarrowRecordWords(double Spread);
 SIGNAL47_API FString NarrowSaid();
 SIGNAL47_API FString MissToast();

 // ---- (d) one harmless thing to drive out to
 // One night in each EveryNights from FromNight (the seed's), the call between CallFrom and CallTo (hours of the night: 24 is midnight),
 // never after CallLast. Its circle is live LiveS; the rig stands while it is, in the dark (to DarkUntil), or while the player is within
 // StayNearM. Coming within ApproachM it backs the last BackM to the gate over BackS seconds, in two pulls (then a door and the trailer's
 // gate on its chain, heard within HeardM). Seen within SeenM (its own lamps), made out within MakeOutM; drawn within DrawnM.
 inline constexpr int32 FromNight=3,EveryNights=4;
 inline constexpr double CallFrom=22.,CallTo=24.5,CallLast=26.,DarkUntil=29.5,LiveS=150*60.,BackS=75.,BackM=7.,RestM=8.4,ApproachM=700.,StayNearM=500.,SeenM=900.,MakeOutM=150.,HeardM=300.,DrawnM=1500.;
 inline constexpr const TCHAR* EventId=TEXT("drive_out");
 inline constexpr const TCHAR* RecordKey=TEXT("drive_out_d");     // + the day: the night record of OUT ON THE LAND (seen)
 inline constexpr const TCHAR* CallKey=TEXT("drive_out_call_d");  // + the day: the call, a field note (heard)
 inline constexpr const TCHAR* RigKind=TEXT("driveout_rig");
 inline constexpr const TCHAR* ReverseKind=TEXT("driveout_reverse");
 inline constexpr const TCHAR* GateKind=TEXT("driveout_gate");
 // PLAY-1126-08 (CattleRig2): the rig of real models, its reverse lamps and its driver; "driveout_" as the others (the photo subjects).
 inline constexpr const TCHAR* Rig2Kind=TEXT("driveout_rig2");
 inline constexpr const TCHAR* Reverse2Kind=TEXT("driveout_reverse2");
 inline constexpr const TCHAR* DriverKind=TEXT("driveout_driver");
 // Pure: the night of Night's block of EveryNights that has it (0 before FromNight), and whether Night is that night.
 SIGNAL47_API int32 NightOfBlock(int32 Seed,int32 Night);
 SIGNAL47_API bool Tonight(int32 Seed,int32 Night);
 // Pure: the hour of the night its call comes (CallFrom to CallTo).
 SIGNAL47_API double CallHour(int32 Seed,int32 Night);
 // Pure: metres off its rest at Age seconds after it began backing (BackM at 0, 0 from BackS), and whether it is moving then.
 SIGNAL47_API double BackOffset(double Age);
 SIGNAL47_API bool Backing(double Age);
 // PLAY-1126-08 (Tom 26 Nov: «kodeklosser, ingen sjåfør, rygging ferdig før Tom kom»), s47.events.CattleRig2 1: the rig is the 1966 C10
 // pickup (Free/Vehicles, CC BY 4.0, credited) and the farm's own stock trailer (Lived/Farmyard), the diner's seated driver at the wheel
 // turned to look back in his cab lamp, cattle in the trailer (the farm's CC0 lowing, kicks on its sides). It waits idling with its tail
 // lamps lit until the player is within Rig2StartM with the rig in sight, or within Rig2CloseM whichever way they look, then backs
 // Rig2BackM over Rig2BackS in two pulls; the white reverse lamps are lit from the first pull until Rig2HoldS after it stops. A player who
 // stays within Rig2StartM for Rig2WaitS without ever having it in sight (behind a rise, looking the other way) sets it going anyway.
 // 0: as before.
 SIGNAL47_API bool CattleRig2();
 inline constexpr double Rig2StartM=260.,Rig2CloseM=60.,Rig2BackS=48.,Rig2BackM=14.,Rig2HoldS=20.,Rig2WaitS=300.;
 // Where on the rig (its foot, before its yaw; +z the nose): the pickup's middle, and the driver: the diner's seated driver (TripoNPC
 // patron, a seated bake with its hips .59 m over its origin) on the left of the bench seat, hips about a metre up, turned to look back
 // over his right shoulder as a man backing a trailer does.
 inline constexpr double Rig2PickupZ=1.52,Rig2SeatX=.38,Rig2SeatY=.41,Rig2SeatZ=1.64,Rig2DriverTurn=-.45;
 // Pure: whether it starts backing now (Away: metres from the player, < 0 unknown; bSight: the rig is in the player's sight; NearFor:
 // seconds the player has been within Rig2StartM while it waited). bRig2 false: the old rule (within ApproachM, nothing else asked).
 SIGNAL47_API bool BackStarts(bool bRig2,double Away,bool bSight,double NearFor=0);
 // Pure: BackOffset and Backing for any rig's own measures (Secs to back Metres); the old rig is BackS and BackM.
 SIGNAL47_API double BackOffsetFor(double Age,double Secs,double Metres);
 SIGNAL47_API bool BackingFor(double Age,double Secs);
 // Pure (Rig2): the reverse lamps lit at Age (from the first pull, through the stop between the pulls, until Rig2HoldS after the last).
 SIGNAL47_API bool ReverseLit(double Age);
 // Pure: a pull starts or stops between WasAge and Age (the trailer jolts, the cattle shift and kick its sides). WasAge < 0: not yet begun.
 SIGNAL47_API bool Jolt(double WasAge,double Age,double Secs);
 // The words: the stranger on the CB, Dale's gist on the walkie, the call's note, the record (bNear: made out), NOW's row.
 SIGNAL47_API TArray<FString> CbLines(const FString& Place);
 SIGNAL47_API FString DaleLine(const FString& Place);
 SIGNAL47_API FString CallNote(const FString& Clock,const FString& Place);
 SIGNAL47_API FString Record(const FString& Clock,const FString& Place,bool bNear);
 SIGNAL47_API FString NearLine();
 SIGNAL47_API FString NowRow(const FString& Where);
 SIGNAL47_API FString MapSaid(const FString& MapKey);

 // ---- (e) PHOTO-GRADE-20261124 (Tom 24 November: Fatal Frame for the photo part, «bedre bilder gir mer»; evidence, never a weapon)
 //   s47.photo.Grade  1: each free frame with a subject the station records is graded at the shutter from what is measured there, and
 //                       the grade is written on the back of the print, seen only once it is developed (the wet bench, the town lab):
 //                       FAINT, FAIR, CLEAR, CLOSE. It multiplies the claim's own pay at registration (GradeFactor) and is what Dr. Ward's
 //                       weekly reading ranks and reads (S47WardPhoto). 0: no grade, pay and reading as before.
 // The points (GradePoints): how near (by the subject's distance from the lens: CloseM 3, NearM 2, FarM 1; by its size in the frame when
 // the distance is not known; never more than 1 for a thing under SmallSize of the frame), centred (1), it was watching the player (1:
 // their attention at the hot frame's number, or a body out at a visit that knows where the player is), it was coming (2: a body out
 // at a visit walking at the player, or hunting with the player in its sight: the late frame), a known landmark in the frame with it (1),
 // and the hand: walking costs 1, running 2. FAINT under 2, FAIR 2 to 3, CLEAR 4 to 5, CLOSE 6 and up. CLOSE needs a near frame of one
 // that is watching, or a late one; the existing danger rules (the attention, the hunt, the taking at FS47Taken::Gate) are what it costs.
 // Saved: the grade on the frame ("grade", only when graded); an older save's frames have none (pay times 1, read as before).
 SIGNAL47_API bool Grade();
 inline constexpr int32 GradeNone=-1,GradeFaint=0,GradeFair=1,GradeClear=2,GradeClose=3;
 inline constexpr double CloseM=12.,NearM=30.,FarM=70.,SmallSize=.04,CentredOff=.18,WalkHand=1.2,RunHand=3.2;
 struct FGradeIn
 {
  double Size=0;                       // the subject's size in the frame (the Director's TaggedQuality), 0 to 1
  double DistM=-1;                     // the lens to the subject in metres; -1 not known (a mission frame, the sky)
  FVector2D Centre=FVector2D(.5,.5);   // where the subject is in the frame (u right, v down)
  bool bWatching=false,bComing=false,bLandmark=false;
  double HandSpeed=0;                  // how fast the player was moving at the shutter, metres a second
  double SteadyFor=0;                  // FELT-0212 (s47.photo.HoldSteady): seconds the frame was held still on the subject before it
  double TurnRate=0;                   // FELT-0212: how fast the view was turning then, degrees a second (smoothed)
 };
 SIGNAL47_API int32 GradePoints(const FGradeIn& In);
 SIGNAL47_API int32 GradeFromPoints(int32 Points);
 inline int32 GradeOf(const FGradeIn& In){return GradeFromPoints(GradePoints(In));}
 // PHOTO-SNEAK-20261130 (Tom 30 November, «flere foto- og snikemuligheter»; SKREKK_FREKVENS_FOTO_SNIK_2026-11-30.md, Gruppe 2):
 //   s47.photo.UnseenGrade 1: a frame of a subject within NearM (its distance known) that was neither watching nor coming gains
 //                            UnseenPoints, and watching counts 0 and coming 1 (not 1 and 2): the close frame nobody noticed grades
 //                            best, not the one that got the player seen. 0: the points as before.
 //   s47.photo.FlashClose  1: a flash frame of a subject within S47CameraKit::FlashLightM grades at least CLOSE; the flash still gives
 //                            the player away and starts the hunt as before (FS47FarmSite::FlashSeen): the risk chosen. 0: as before.
 // GradePointsFor and FlashGradeFor are the pure rules with the switch given (the self-test runs both ways).
 inline constexpr int32 UnseenPoints=2;
 SIGNAL47_API bool UnseenGrade();
 SIGNAL47_API bool FlashClose();
 SIGNAL47_API bool Unseen(const FGradeIn& In);
 SIGNAL47_API int32 GradePointsFor(const FGradeIn& In,bool bUnseenRule,bool bSteadyRule=false);
 inline int32 GradeOfFor(const FGradeIn& In,bool bUnseenRule,bool bSteadyRule=false){return GradeFromPoints(GradePointsFor(In,bUnseenRule,bSteadyRule));}
 SIGNAL47_API int32 FlashGradeFor(int32 Grade,bool bFlash,double DistM,bool bRule);
 // "FAINT" .. "CLOSE"; empty for none. The pay's factor (1 for none: an older save's frame, or a frame with the setting at 0).
 SIGNAL47_API FString GradeWord(int32 Grade);
 SIGNAL47_API double GradeFactor(int32 Grade);
 SIGNAL47_API int32 GradedPay(int32 Reward,int32 Grade);
 // The words: on the back of the print (the bench's result, the album's line), and the pay slip's.
 SIGNAL47_API FString GradeBackLine(int32 Grade);
 SIGNAL47_API FString GradeSlipLine(int32 Grade,int32 Base,int32 Paid);
 // The hand at the shutter: the photo lab's camera step says how fast the player moves while the camera is up (smoothed).
 SIGNAL47_API void NoteHand(double MetresPerSecond);
 SIGNAL47_API double HandSpeed();
 // FELT-0212 (s47.photo.HoldSteady): the photo lab's camera step says how long the frame has been held still on a subject (0 when not).
 SIGNAL47_API void NoteSteady(double Seconds);
 SIGNAL47_API double SteadyNow();
 SIGNAL47_API void NoteTurn(double DegPerSec);
 SIGNAL47_API double TurnNow();
 // FELT-0212 (review): what both the shutter (GradeNow) and the live finder (FS47FreeformDirector::LiveSubject) judge the same way, so the
 // two cannot drift: the hand, the held time and the turn, and whether the subject at At (unset: not placed) is watching or coming (the
 // attention at the hot frame's number, the body out at a visit within 3 m of At, the light over the land coming). M null: the hand only.
 SIGNAL47_API void JudgeFrame(const US47Main* M,FGradeIn& In,const TOptional<FVector>& At);
 // The grade the shutter writes for In (the flash rule over GradeOf); GradeNow returns exactly this.
 SIGNAL47_API int32 ShutterGrade(const FGradeIn& In,bool bFlash);
 // The game's side: the grade of a frame just tagged with a claim (Quality, Region: the Director's; At: the subject in three-space, or
 // unset). GradeNone with the setting off or nothing to grade.
 SIGNAL47_API int32 GradeNow(US47Main* M,const FS47AlbumShot& Shot,double Quality,const FBox2D& Region,const TOptional<FVector>& At);

 // ---- (f) FELT-0212 (Tom 2 December: «mye skjer, men merkes ikke»; the camera is the game's verb, so it must be felt as it is used)
 //   s47.photo.LiveFocus   1: the Freeform viewfinder reads the subject live instead of the fixed ROUTINE REFERENCE line: a split-image
 //                            rangefinder patch that closes in steps as a subject comes inside FarM, NearM and CloseM, a STEADY match
 //                            needle that settles as the frame is held still on it, a light meter needle that twitches harder the
 //                            more is out there and the more they are minding the player (the price), a faint tone rising with the
 //                            frame, and the roll's frame counter in the corner, turning over at each exposure. The needle slams to
 //                            the pin, with a dry knock, when the hidden attention jumps while the camera is up or just after a frame
 //                            (the photograph or the long look noticed). Read four times a second (PreviewIn, from
 //                            FS47FreeformDirector::LiveSubject). 0: the old line, nothing live.
 //   s47.photo.HoldSteady  1: a frame held still on its subject for SteadyHoldS or more (the hand under SteadyHand) grades SteadyPoints
 //                            higher (the STEADY needle on its mark says so before the shutter). 0: the points as before.
 //   s47.photo.ShutterFeel 1: the shutter tells a frame that caught something from an empty or black one: its own words ("Something in
 //                            the frame." or "Nothing but dark."), a short white hold on the screen and the film wound on twice with a
 //                            heartbeat under it, more for a hot frame; an empty frame a dead click. The grade itself is still said
 //                            only on the developed print. 0: as before.
 SIGNAL47_API bool LiveFocus();
 SIGNAL47_API bool HoldSteady();
 SIGNAL47_API bool ShutterFeel();
 inline constexpr double SteadyHand=.35,SteadyTurnDeg=7.,SteadyHoldS=1.5,SteadyMostS=SteadyHoldS+.5,SteadyStepS=.1,LiveTickS=.25;
 inline constexpr int32 SteadyPoints=1;
 // Pure: whether a frame held SteadyFor seconds gets the steady point.
 inline bool SteadyEarned(double SteadyFor){return FMath::IsFinite(SteadyFor)&&SteadyFor>=SteadyHoldS;}
 // Pure: the held time after a frame of Dt (a hitch counts at most SteadyStepS) with the frame still or not: never over SteadyMostS (no
 // banking), and nothing at all once the view turns past SteadyTurnDeg (a new aim earns it again).
 SIGNAL47_API double SteadyStep(double SteadyFor,double Dt,bool bStill,double TurnRate);
 // What the viewfinder shows for a subject (In; bSubject false: nothing legible in the frame) with Price (0 to 1: the omens near and the
 // attention, PriceOf) under it. Pure and without side effects: Grade is exactly GradeOf(In) with a subject (the shutter's rule), GradeNone
 // without one. Band: 0 beyond FarM (or nothing), 1 within FarM, 2 within NearM, 3 within CloseM (by the size in the frame when the
 // distance is not known, as GradePoints does). Split: the rangefinder's two halves apart, 1 wide open to 0 closed. Steady01: the
 // STEADY needle's way to its mark; bSteady: on it (SteadyEarned).
 struct FPreview
 {
  bool bSubject=false,bSteady=false;
  int32 Band=0,Points=0,Grade=GradeNone;
  double Split=1,Steady01=0,Price=0;
 };
 SIGNAL47_API FPreview PreviewIn(const FGradeIn& In,bool bSubject,double Price);
 SIGNAL47_API int32 BandOf(const FGradeIn& In);
 SIGNAL47_API double SplitFor(int32 Band);
 // Pure: the light meter's price, 0 to 1: the strongest of the omens at the player's eyes (FS47Omen::Level) and the attention against
 // the visit's number (FS47Attention::VisitAt).
 SIGNAL47_API double PriceOf(double OmenLevel,double Attention);
 // Pure: the attention rose by Rise over the last window: a jump the player is meant to feel (a photograph of them noticed, the flash, a
 // long look), not the slow creep of a stare.
 inline constexpr double TellRise=.75;
 inline bool AttentionTell(double Rise){return FMath::IsFinite(Rise)&&Rise>=TellRise;}
 // The shutter's result, as the Director judged the frame (FS47FreeformDirector::ShutterResult).
 // Unknown: the frame was not judged (not rendered, no print to read): felt as the plain shutter, as before.
 enum class EShot : uint8 { Empty, Speck, Dark, Caught, Kept, Unknown };
 // How it is felt (pure): the words at the shutter (empty: the Director's own neutral line stands), the stamp in the finder, the hold
 // on the screen (bWhite: the white hold of a frame that caught something), the heartbeats, the film's clicks, and bDead: the dead click
 // of a frame with nothing on it. SHUTTER-QUIET-20261120 stands: an empty, black or far-off frame is never named at the shutter (no words,
 // no stamp); that nothing came out is learned in the darkroom. Its only tell is the sound.
 struct FShutterFeel { FString Line,Stamp; bool bWhite=false,bDead=false; int32 Beats=0,Clicks=1; double Hold=.28; };
 SIGNAL47_API FShutterFeel FeelOf(EShot Shot,bool bHot,int32 Grade,bool bNight);
 // The Director's shutter line with ShutterFeel (Caught only; every other frame keeps the old lines).
 SIGNAL47_API FString FeltShutterLine(EShot Shot,bool bHot);
 // HORROR-SETS-20261202 (the horror critique of FELT-0212, 7): s47.photo.ShutterQuietCaught 1: a frame that caught something is no
 // longer told at the shutter unless it is hot: only the film wound on twice (no words beyond the plain "Photo exposed." every frame
 // gets, no IN FRAME stamp, no white hold, no heartbeat). Whether anything is on it waits for the darkroom. A hot frame (they watched it
 // taken) keeps its heartbeat, its white hold and HOT FRAME. SHUTTER-QUIET stands for the empty ones (the dead click). 0: as FELT-0212.
 // The ...For forms take the rule as an argument (pure, for the self test); FeelOf and FeltShutterLine read the setting.
 SIGNAL47_API bool ShutterQuietCaught();
 SIGNAL47_API FShutterFeel FeelOfFor(EShot Shot,bool bHot,int32 Grade,bool bNight,bool bQuietCaught);
 SIGNAL47_API FString FeltShutterLineFor(EShot Shot,bool bHot,bool bQuietCaught);
 // HORROR-SETS-20261202 (critique 8, the meter's side): s47.photo.MeterLies 1: the light meter is an instrument, not a readout: its
 // needle wanders MeterJitter (15 %) either way of the price, slowly (a new seeded value every MeterJitterS, eased), and in about one of
 // FalseOdds (a quarter) of its FalseSlotS windows it twitches up by FalseKick for FalseTwitchS with nothing behind it. Seeded by the
 // night (the same night, the same lies). The true jump (AttentionTell's slam to the pin) is untouched. 0: the price as it is.
 // Pure: the needle's reading at T seconds for Price (0 to 1).
 SIGNAL47_API bool MeterLies();
 inline constexpr double MeterJitter=.15,MeterJitterS=.7,FalseSlotS=6.,FalseOdds=.25,FalseTwitchS=.35,FalseKick=.3;
 SIGNAL47_API double MeterReading(double Price,double T,int32 Seed,bool bLies);
 SIGNAL47_API bool FalseTwitchAt(double T,int32 Seed);

 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
