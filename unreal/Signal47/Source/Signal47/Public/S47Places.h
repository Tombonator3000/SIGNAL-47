#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Obj.h"
#include "S47FieldSources.h"
class US47Main;
class AS47Web;
class UStaticMeshComponent;
class UPrimitiveComponent;
struct FS47MapView;
struct FS47MapNote;

// Freeform only: somewhere to drive to (Tom, 7 November). Small places out on the land, each with one thing to find, and a place
// lights can stand over. Simple props from basic shapes where the project has no model; they want real models later. Heard
// about on the radio, or found: a pencil mark on the notebook's map. A registered discrepancy (or work with a mended branch) gives a
// bearing, a sector on the same map and a slip on the printer: which way, never what. It is cold by the next noon. Also where a cot can be put up, and what the magnetometer reads.
class FS47Places
{
public:
 explicit FS47Places(US47Main* Main):M(Main){}
 struct FDef{const TCHAR* Id;const TCHAR* Title;const TCHAR* Kind;double X,Z;const TCHAR* Finding;const TCHAR* Needle;};
 static const TArray<FDef>& Defs();
 static const FDef* Def(const FString& Id);
 static FString UseId(const FString& Id){return TEXT("ff:place:")+Id;}
 // T16-17 (→ M1): the two things to look at inside the old farmhouse (the kitchen table's tally book, the back room's chair at the
 // window). They stand on SARO's ground like the motel's desk, but their X and Z are the land's (the house's own frame), so Spot,
 // the needle's history and the counter read them as any place. Never on the map, never what a slip points at, no cot, no trip camera.
 static bool InOldHouse(const FString& Id){return Id==TEXT("kitchen")||Id==TEXT("backroom");}
 static bool AtSaro(const FString& Id){return Id==TEXT("motel")||InOldHouse(Id);}
 // PT-D74-MOTEL-20261115 (Tom, d74: «kan leie rom med placeholder som er på parkeringsplassen»): the motel's room is taken at the
 // office, at the night bell on its front wall beside the door (S47Geo::MOTEL_AT; the door at -41.1, 24.1 in the court's frame), not
 // at a post on the lot. MotelDesk: where it stands (SARO's x and z); MotelLabel: what E says there.
 static FVector2D MotelDesk();
 static FString MotelLabel(bool bPaid,int32 Price);
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const;
 bool Found(const FString& Id) const{return bHasFound(Id);}
 bool Heard(const FString& Id) const{return HeardOf.Contains(Id);}
 void Hear(const FString& Id);
 // The first place the player has neither found nor heard of, by this game's seed; empty when there is none.
 FString NextUnknown(int32 Salt) const;
 bool Use(const FString& Id);
 // LAND-PLACES-WINDMILL-20261114: the windmill's head for its model (S47LandWindmill): the compass way the wheel faces, and whether the
 // first days' traces (the new wire) show now. False until the place is built.
 bool MillHead(double& OutAz,bool& bOutTraces) const;
 void FillMap(FS47MapView& View) const;
 // Registered work gives one bearing a night: a discrepancy always (LOOP-1-20261109, HELHETLIG_LOKKE step 1: also with no branch
 // mended, then wide), routine work only with mended branches. The Director holds the night's one pointing-out (MayPointOut) and
 // the tiers (MayPointAt). The bearing goes on the map and its slip on the OPS printer (FS47FreeformSession::QueueBearingSlip).
 // True if it gave one.
 // LOOP-SLIP-IN-PACKET-20261113 (→ M3, Tom 13 November): for a discrepancy (Packet: the job's take) the slip is not a paper of its
 // own: it is decided here, by the same rules and in the same order, spends the night's pointing-out here, and is held for the job's
 // registered packet (HeldFor), whose last page it prints as (PacketSection). The map, the record and the toast come when the packet
 // is collected (ReleasePacket). LOOP-CAREFUL-PAYS-20261113 (→ M3, M2): a sky fix made by hand and reel-deck marks tight round the
 // ticks each take one step off the spread (SpreadFor) and so the circle (RingFor), down to the narrowest.
 // FIELD-SOURCES-20261114 trinn 1: SourceId, the source of the take's discrepancy (FS47FreeformSession::FJob::SourceId), when bOut.
 struct FTake{FString Job;bool bHandFix=false,bTightMarks=false,bOut=false,bOwnMarks=false,bTicks=false;double MarkIn=-1,MarkOut=-1;FString SourceId;};
 bool AfterRegistered(bool bAnomaly=false,const FTake* Packet=nullptr);
 // Why bits: 1 a hand fix, 2 marks tight, 4 a take with extra ticks (bTicks: the reel-deck marks are possible). Steps: how many were taken off (clamped at the narrowest step the branches leave).
 struct FBearing; // (defined below; PacketSection names it)
 struct FHeld{FString Job;int32 Branches=0,Steps=0;uint8 Why=0;bool bExtra=false,bSame=false,bOwnMarks=false;double MarkIn=-1,MarkOut=-1;};
 // Pure: the careful steps (0 to 2) and how many of them the spread can still take with Branches mended.
 static int32 CarefulSteps(bool bHandFix,bool bTightMarks){return (bHandFix?1:0)+(bTightMarks?1:0);}
 static int32 StepsTaken(int32 Branches,int32 Steps){const int32 B=FMath::Clamp(Branches,0,4);return FMath::Min(B+FMath::Max(0,Steps),4)-B;}
 // Pure: the packet's last section (OFF-BEAM BEARING ...), upper case, in the slip's plain words.
 static FString PacketSection(const FBearing& B,const FHeld& H);
 // Pure: the line that says why the area is narrower (or how it can be), and the line that ties the bearing to the take.
 static FString CarefulLine(const FHeld& H);
 static FString TieLine(const FHeld& H);
 bool HeldFor(const FString& Job) const{return Held.ContainsByPredicate([&Job](const FHeldFix& X){return X.Info.Job==Job;});}
 FString PacketSection(const FString& Job) const;
 // The packet is collected: the held bearing goes on the map, into the field record and the toast. OutPage/OutDay/bOutExtra: the
 // section and the slip's day, for the notebook's "Bearing slip, D0N". True if there was one.
 // REVIEW-20261113: collected after its noon (the packet waited on the printer), the bearing's time on the map starts again from the
 // collection: live until the next noon (ColdAt), so "before noon" stays true and the circle is not off the map as it arrives.
 // AtClock: the collection's clock (-1: the session's).
 bool ReleasePacket(const FString& Job,FString* OutPage=nullptr,int32* OutDay=nullptr,bool* bOutExtra=nullptr,double AtClock=-1);
 int32 HeldCount() const{return Held.Num();}
 // WEEKLY-CASE-20261109: the evening after the first big night the night's one pointing-out is the week's case's (FS47WeekCase): a
 // slip from SARO toward Target (road-local ToX, ToZ), its sector over it, the spread by the mended branches as a registration's.
 // The same rules: once a night (the Director's MayPointOut), on the map and the OPS printer. True if it gave one.
 bool PointAt(const FString& Target,double ToX,double ToZ);
 // LOOP-WEEK1-20261120 (S47LoopWeek1.cpp): the big night's bearing from the receiver's take (FS47Happenings::BigOutcomes): from SARO
 // toward To (road-local) at the narrowest give or take, on the map and its slip on the OPS printer. Not the night's pointing-out
 // (the big night owns its night). True when the bearing is on the map.
 bool BigTakeFix(double ToX,double ToZ,const FString& Target);
 // A bearing on the map. From SARO, or (bCar) from where the truck stood when the direction finder nulled (From, road-local x and z),
 // so that two from different places can cross. Clock: when it was taken; Until: when it goes cold (the next noon). Older saves have
 // neither (-1): no time, never cold, from SARO.
 // D45-20261110 (Tom: the slip's mark landed far south, off the land): what a slip from SARO points at (To, road-local, never shown
 // exactly) and the pencilled circle "look about here" round it (Ring, R metres), always on the land, inside the bearing's sector; and
 // whether the player has stood inside it while it was live. Saved with the bearing; an older save has none (the wedge alone).
 struct FBearing{int32 Day=0;double Az=0,Spread=0;FString Target;double Clock=-1,Until=-1;bool bCar=false;double FromX=0,FromZ=0;
  bool bTo=false;double ToX=0,ToZ=0;bool bRing=false;double RingX=0,RingZ=0,RingR=0;bool bVisited=false;
  // FIELD-SOURCES-20261114 trinn 1: the field source the slip points at (what is out there tonight), saved as "src"; empty for others.
  FString SourceId;
  // LOOP-R2-NOTE-20261116: a circle pencilled from a paper, not printed by the array (NoteCircle): NoteFile, April's file's last line;
  // NoteSide, the side log on a night of the station's own cable. Saved as "why"; empty for every slip (an older save has none).
  FString Why;
  // TOM-SLIPFINDS-20261117 (Tom: «sirkelen forsvant ikke da jeg hadde vært på Saucer Rock»): the place it points at has been looked at
  // while the slip was live (ResolveAt): its circle and wedge are off the map, its row ticked. Saved as "resolved"; an older save has none.
  bool bResolved=false;
  // PHOTO-LOOP-20261122 (S47PhotoLoop.h, s47.photo.NarrowAfterMiss): VisitAt, the clock its circle was first stood in (or its place looked
  // at while it was live), -1 never; bJudged, that trip has been set against what came back (TripOver, FS47Places::JudgeTrip); bNarrowed,
  // given a step narrower after two empty trips (its slip says so). Saved as "visitAt", "judged" and "narrowed", each only when set; an
  // older save has none (its visited slips are never judged).
  double VisitAt=-1;bool bJudged=false,bNarrowed=false;
  // FELT-0212 (s47.signal.CrosstalkCross): a CROSSTALK wedge's state (XCrossed: a second line crossed it; XTelexed: EXT-05's telex has
  // been sent for it) and, on a crossing's circle, the day of the wedge it crossed (WedgeDay). Saved as "x" and "wday", each only when
  // set; an older save has neither.
  uint8 XState=0;int32 WedgeDay=0;};
 static constexpr uint8 XCrossed=1,XTelexed=2;
 // PHOTO-LOOP-20261122 (s47.photo.NarrowAfterMiss): the trips. A trip into a circle that brought nothing back is a miss (S47PhotoLoop::
 // TripFound, and the slip's find at its place), one that did clears them; after S47PhotoLoop::MissesToNarrow in a row NarrowDue is true
 // and the next bearing given (a slip from SARO, the array's burst, a landing called in, the drive-out's call) is a step narrower; giving
 // it spends them (NarrowSpent). Saved as "misses", only when there are any. TripOver (pure): back within S47PhotoLoop::BackAtSaroM of
 // SARO TripLeadS after the circle was entered, TripWindowS after it, or once its slip has gone cold.
 int32 Misses() const{return MissCount;}
 bool NarrowDue() const;
 void NarrowSpent(const TCHAR* What);
 static bool TripOver(const FBearing& B,double Now,bool bBackAtSaro);
 // PHOTO-LOOP-20261122 (s47.photo.DriveOut, S47DriveOut.cpp): a circle from what somebody out there called in (ANYWHERE: vague, off the true
 // line by AzOff, its circle round To but not on it, RingOf's rule): NoteCall, once a day, on NOW in the CB's words; it takes none of the
 // night's pointing-out. Spread: the give or take; LiveFor: seconds it is live. True when it was pencilled.
 static constexpr const TCHAR* NoteCall=TEXT("call");
 bool CallCircle(const FString& Target,double ToX,double ToZ,double Clock,int32 Day,double Spread,double AzOff,float RingRoll,double LiveFor);
 // LOOP-R2-NOTE-20261116 (critic, round 2: «SaroKnows skal sende spilleren UT», «Equipment-netter trenger feltmål»): a circle toward
 // Target (road-local ToX, ToZ) from SARO that takes none of the night's pointing-out (never MayPointOut, LastFixDay or the printer's
 // slip): on the map as any slip's circle, on NOW (SlipRows, its own words) until it has been stood in or LiveFor seconds have gone.
 // Spread: the give or take (the circle is RingFor of it). Once a Why a day (HasNote). True when it was pencilled.
 static constexpr const TCHAR* NoteFile=TEXT("file");
 static constexpr const TCHAR* NoteSide=TEXT("side");
 // LOOP-LEDGER-20261120 (S47LoopLedger): a careful take (a sky fix by hand, marks tight) that got no bearing: a ring round the nearest place
 // the player has found to where the take leaned (RefX, RefZ road-local; bRef false: from SARO), on the bearings' own ladder (SpreadFor of
 // Branches+Steps), live until noon. Once a day; takes none of the night's pointing-out. The place's title, empty when none was ringed.
 static constexpr const TCHAR* NoteCare=TEXT("care");
 // CROSSTALK-20261125 (S47Crosstalk.h): a caught CROSSTALK's bearing from week two, the same pencilled circle (NoteCircle), its own NOW row.
 static constexpr const TCHAR* NoteCrosstalk=TEXT("crosstalk");
 // TOM-1127-22 (s47.spine.Week1b, S47SpineWeek1.h): night 4's 02:14 line, the bearing to the Alderete shed; the same pencilled circle,
 // no row of its own (the week's case has the row: FS47WeekCase::ArrayLogRow, then the shed's).
 static constexpr const TCHAR* NoteLog=TEXT("log214");
 // LOOP-ARRAYPULLS-20261124 (s47.loop.ArrayPulls): LeanAz, the degrees the take leaned on when its branch was out (DeafFor; negative: not
 // known). With it and no source to lean on (bRef false), the found place nearest that line (PickOnLine) is ringed first; with no place
 // found that way, or none found at all, the place of the land nearest that line (else nearest RefX, RefZ) that nobody has looked at yet,
 // put on the map with a question mark (Hear) as the tally book's are; bOutGuess says so. Off: as before.
 FString CareRing(int32 Day,double Clock,int32 Branches,int32 Steps,double RefX,double RefZ,bool bRef,double LeanAz=-1,bool* bOutGuess=nullptr);
 // Pure: of Spots (road-local), the one whose bearing from From is nearest Az, within Half degrees (ties: the nearer); INDEX_NONE none.
 static int32 PickOnLine(const TArray<FVector2D>& Spots,double FromX,double FromZ,double Az,double Half);
 static constexpr double LineHalf=45.; // a branch's quarter of the sky either side of the line (S47ArrayWork's sectors are 90 degrees)
 // LOOP-ARRAYPULLS-20261124: the job whose registration leaned toward a branch that was out (AfterRegistered: no bearing), that branch's
 // id and the degrees; the last one only. Saved ("deaf", optional). True for that job.
 bool DeafFor(const FString& Job,FString& OutBranch,double& OutAz) const;
 bool NoteCircle(const FString& Why,const FString& Target,double ToX,double ToZ,double Clock,int32 Day,double Spread,double LiveFor);
 bool HasNote(const FString& Why,int32 Day=-1) const;
 // Its NOW row, in plain words (pure).
 static FString NoteRow(const FBearing& B);
 // LOOP-R2-NOTE-20261116: the place the side log points at on Night: tonight's lead when it is at one of the land's places (LeadPlace,
 // from FS47Happenings), else where tomorrow's daylight trace will be, else a place nobody has looked at, never the motel, the old
 // house, the cairn or Saucer Rock. Pure but In (the unknown place).
 static FString SidePlace(const FS47Places* In,int32 Seed,int32 Night,const FString& LeadPlace);
 const TArray<FBearing>& Bearings() const{return Fixes;}
 // PLAYTEST-20261115: a circle this wide or wider (no branch mended, or one), searched this many seconds with the player never this
 // near its place, gets the one thought (StepSlips).
 static constexpr double WideRing=300.,WideSearch=75.,WideNear=60.;
 static const TCHAR* WideThought(){return TEXT("The circle's wide. A better fix would narrow it.");}
 // R9A-20261117 (paper-play critic 2: a 6 m place in a 450 m circle): the same search, when its slip points at a place not found or
 // heard of yet, puts that place on the map with a question mark (Hear) and says so instead: once per slip (the search starts once, as
 // the circle is first stood in). Pure: 1 the pin and WidePinThought, 2 WideThought (once a game), 0 nothing.
 static const TCHAR* WidePinThought(){return TEXT("The circle's wide. The plotter's best guess is penciled on your map.");}
 static int32 WideSays(bool bPinnable,bool bWideSaid){return bPinnable?1:bWideSaid?0:2;}
 // R9A-20261117 (critic 1): the first look at the place a live slip from SARO points at says so, once (it is the find).
 static const TCHAR* SlipFoundToast(){return TEXT("BEARING SLIP / This is what the array pointed at.");}
 bool LiveSlipAt(const FString& Id,double Now) const;
 // What Use toasts on a look at Id (bFirst: the find): SlipFoundToast when a live slip points there, else empty.
 FString FoundToast(const FString& Id,bool bFirst,double Now) const;
 // R9A-20261117 (review, critic 9): the line shack's tally up by one, as the Esperanza mission says it at the shack (S47MissionMine), and
 // the shack's own words once that has been said (its record "esperanza-followup" holds the line): "four" for "three". Pure.
 static const TCHAR* ShackTallyUp(){return TEXT(" The tally on the door frame is up by one since you were here: the last group has four now.");}
 static FString ShackFinding(bool bTallyUp);
 // R9A-20261117 (critic 8): a live slip toward the place of the next morning's daylight trace, looked at in the dark: the ground cannot
 // be read yet. TraceSlipDay: the day of that trace when a live slip from SARO points at Id for one, else 0. TooDark: what is said
 // then instead of NothingNew (Use: from 19:00 to 06:00, the trace not yet kept).
 // OutWhen: that slip's NoonWords at Now ("before noon", "by noon tomorrow"). DarkAtTrace: whether TooDark is said at Hour (19:00 to 06:00,
 // a trace day, not kept). Pure.
 int32 TraceSlipDay(const FString& Id,int32 Seed,double Now,FString* OutWhen=nullptr) const;
 static bool DarkAtTrace(double Hour,int32 TraceDay,bool bKept);
 static FString TooDark(const FString& When);
 // R9A-20261117 (critics 4 and 6): what a dead-end place points on to (a place it puts on the map: the stake's arrow read backwards,
 // the trough's prints), the line said when it does, and the first find's footer. Pure.
 static FString PointsOnTo(const FString& Id);
 static FString PointsOnLine(const FString& Id,const FString& MapKey);
 static FString FoundFooter(const FString& Id,bool bFirst);
 // TOM-SLIPFINDS-20261117 (Tom, d99: followed a slip to Saucer Rock and «there was nothing to do or find»): every place of the land a
 // slip leads to has one concrete thing left there by the night it was pointed out, chosen by the seed from what fits the place and
 // the slip's cause (FS47FieldSources): a trace in the ground to note, a small thing to take, or a sound on the walkie to record. It
 // is shown in the place's panel with its own button (the look closer at the place is the prompt; the resolving toast points at it),
 // and goes in the field records once (SlipFindKey). A recording on the field recorder pays LoggerPay once (EarnFieldFor, Ref the
 // key, under the week's cap); notes and things taken pay nothing of their own. The place itself in a photograph pays PlacePhotoPay
 // once a place (FS47FreeformDirector: "strange.place.n<night>.<id>", Ref PlacePhotoRef). Day 1 keeps its authored find (the
 // windmill's traces), the morning's trace is a trace slip's find, a mission's place keeps the mission's. Pure but ResolveAt/TakeSlipFind.
 enum class ESlipFind : uint8 { None, Trace, Object, Recording };
 struct FSlipFind{ESlipFind Kind=ESlipFind::None;FString Id,Tag,Key,Words,Button;int32 Day=0;};
 static FSlipFind SlipFindFor(const FString& Id,int32 Seed,int32 Day,FS47FieldSources::ECause Cause);
 static TArray<FString> SlipFindTags(const FString& Id,FS47FieldSources::ECause Cause); // what may be found there (the cause's, else any that fits)
 static FString SlipFindKey(const FString& Id,int32 Day){return FString::Printf(TEXT("slipfind_%s_d%d"),*Id,Day);}
 static FString SlipFindRecord(const FSlipFind& S,const FString& Title); // the field record's words
 static FString ResolvedToast(const FSlipFind& S); // SlipFoundToast, and where to look when there is a find
 static FString SlipFindButton(const FSlipFind& S,bool bRecorder);
 static TArray<FString> SlipFindWords(); // every word of these (the lint)
 // Whether looking at Id now resolves B: a live slip from SARO (or a pencilled circle) toward that place, not resolved yet, not the
 // mission's (bFollowed), and not waiting for the next morning's trace there (bTraceOpen). Pure.
 static bool ResolvesAt(const FBearing& B,const FString& Id,double Now,bool bFollowed,bool bTraceOpen);
 // OnSheet: live, or its circle still on the sheet (a day past its noon). ResolveAt: how many it resolved; OutWaiting, how many it
 // would have but for the morning's trace (TraceWaitToast). The With forms take the session (null: none), for the tests.
 static bool OnSheet(const FBearing& B,double Now);
 static bool TraceOpen(const FBearing& B,const FString& Id,const class FS47FreeformSession* F);
 int32 ResolveAt(const FString& Id,double Now,int32* OutWaiting=nullptr);
 int32 ResolveWith(const FString& Id,double Now,const class FS47FreeformSession* F,int32* OutWaiting=nullptr);
 static FString TraceWaitToast(const FString& When);
 FSlipFind SlipFindAt(const FString& Id) const; // the newest resolved slip's find there not yet taken (None: nothing)
 FSlipFind SlipFindWith(const FString& Id,const class FS47FreeformSession& F) const;
 bool TakeSlipFind(const FString& Id,bool bRecorder);
 bool TakeWith(const FString& Id,bool bRecorder,class FS47FreeformSession& F,FString& OutSaid);
 // The places of the land slips have pointed at (the photograph's), and a place's drawn parts in the clear (false before it is built).
 static constexpr int32 PlacePhotoPay=1;
 static FString PlacePhotoRef(const FString& Id){return TEXT("place:")+Id;}
 static FString PlaceClaimKey(int32 Night,const FString& Id){return FString::Printf(TEXT("strange.place.n%d.%s"),Night,*Id);}
 static FString PlaceOfClaim(const FString& ClaimId); // "saucer_rock" for "strange.place.n9.saucer_rock"; empty for any other claim
 // TOM-PHOTOCLAIM-20261117 (Tom: a frame of Saucer Rock read PLACE "The truck, mesa Diner, the lot"). The place of the land a frame
 // shows: its claim's place (ClaimId, or a "freeform:" claim target on it), else the largest legible in the frame at the exposure
 // (FramePlaceTarget + id, FS47FreeformDirector::TagPhoto); empty for none. The claim's place comes first, so PLACE and a place's $1
 // claim always name the same place. Pure.
 static constexpr const TCHAR* FramePlaceTarget=TEXT("freeform-place:");
 static FString FramePlace(const TArray<TPair<FString,FVector2D>>& Targets,const FString& ClaimId);
 // PLACE on OPS PHOTOGRAPHS: the place's title when the frame shows one (PlaceId), else the album's area ("DAY 2 / Mesa Diner, the
 // lot" read as the area) with a frame of one named thing ("The truck.") putting its name first; "Not recorded" with neither. Pure.
 static FString PhotoPlaceLine(const FString& AlbumPlace,const FString& Text,bool bRead,const FString& PlaceId);
 TArray<FString> SlipPlaces(double Now) const;
 bool PhotoBody(const FString& Id,FBox& OutBox,TArray<const UPrimitiveComponent*>& OutParts) const;
 static const TCHAR* MillOlderTracks(){return TEXT(" Under the new tracks, older ones, the same tread as the station truck.");}
 // D45-20261110: the circle's radius by the spread (the mended branches): 450 m with none, down to 140 m with four or more.
 static double RingFor(double Spread){return Spread>=40?450.:Spread>=20?320.:Spread>=12?240.:Spread>=7?180.:140.;}
 // Pure: the circle round B's To, its centre off To by up to .45 R (Roll 0 to 1), the whole circle inside the rim, not on a hill that
 // stops a truck, its centre inside the sector; pulled halfway back toward To until it is, To itself at worst (the circle then made
 // smaller if the rim is that near). Sets bRing; needs bTo.
 static void RingOf(FBearing& B,float Roll);
 // "south-southwest": the sixteen points, as the survey sheet says them (S47FieldMap::Compass). Pure.
 static FString CompassWord(double Az);
 // "1.1 miles south-southwest of SARO": where the circle is (an older bearing: only which way). Pure.
 static FString SlipWhere(const FBearing& B);
 // The slip's own words under its line: what a branch is and what it does to the area, and where the circle is. Pure, upper case.
 static FString SlipNote(const FBearing& B,int32 Branches);
 // NOW and the task list (FS47FreeformSession::Tasks): each live slip from SARO, newest first, two at most, ticked off once the circle
 // has been stood in (or its place found). The words stay the same done or not and over midnight (the noon words come from the
 // slip's logged time), so the note's key and a pin hold.
 TArray<TPair<FString,bool>> SlipRows(double Now) const;
 // R8D-20261117 (first-hour critic: a slip read at 12:30 as already missed): "before noon", or "by noon tomorrow" when Until falls on a
 // later day than Now. Pure.
 static FString NoonWords(double Until,double Now);
 // R8D-20261117: the newest live slip from SARO not yet stood in (no truck line, no note row): its NoonWords at Now. Empty: none.
 FString SlipDue(double Now) const;
 // LOOP-1-20261109: no branch mended is a wide sector (±40), never none; every mended branch narrows it.
 static double SpreadFor(int32 Branches){return Branches<=0?40.:Branches==1?20.:Branches==2?12.:Branches==3?7.:4.;}
 // Whether registered work points out at all: a discrepancy always, routine work with a mended branch.
 static bool Gives(bool bAnomaly,int32 Branches){return bAnomaly||Branches>0;}
 // LOOP-DOSSIER-GIVES-20261113 (→ M3, M4): whether a registration may point out now. 0 no; 1 the night's own (not Spent yet); 2 one more,
 // because a file of the unknown at MARKS has an extra bearing open (FS47FreeformSession::DossierExtraOpen) once the night's own is
 // spent: never for the first day's free slips (bFree), and nothing at all on the big night (bBigOwns). Pure.
 static int32 SlipAllowed(bool bFree,bool bSpent,bool bExtraOpen,bool bBigOwns){return bBigOwns?0:!bSpent?1:(!bFree&&bExtraOpen)?2:0;}
 // CHAIN-1-20261109: what the slip points at, in this order: 1 marks standing at a place, 2 what is out there tonight
 // (FS47Happenings::OutTonight: what has come, or tonight's lead), 3 a place on the land nobody has looked at, 0 nothing (no slip).
 // T16-17 (→ M1, "the bearings run out"): 4, once every place has been found or heard of, the place where tomorrow's daylight trace
 // stands (TracePlace), so that a registration still points somewhere worth the drive.
 static int32 SlipPoints(bool bMarks,bool bTonight,bool bUnknown,bool bTrace=false){return bMarks?1:bTonight?2:bUnknown?3:bTrace?4:0;}
 // T16-17 (→ M1): the place carrying DayTrace on Day (never the motel); empty when none. Pure.
 static FString TracePlace(int32 Seed,int32 Day);
 // D45-20261110 (D45-26): the first night's line. One place on the land for the noon slip and the night's burst to share (inside the
 // rim, never the cairn, which landed off the map in d45): the windmill, which Ward's case paper already puts on the map, while it
 // stands there; otherwise one of the others with a survey tag, by the seed. And the one bearing to it from SARO, off the true line by
 // up to five degrees by the seed (never more than .45 of the narrowest sector it is printed in), whole degrees, never Story's number.
 // The same in any Continue; nothing saved. Pure.
 static FString ArcPlace(int32 Seed);
 static double ArcBearing(int32 Seed,double FromX,double FromZ,double ToX,double ToZ,double Spread);
 // D48-20261110 (D46-18: Tom found "nothing there"): the first day's circle is small and sits on the place: about 150 m, centred on To
 // (smaller only where the rim leaves no room), whatever the branches. Needs bTo. Pure.
 static void ArcRing(FBearing& B);
 // D48-20261110: whether the first day's traces stand at a place (the arc place, on the first two days) and the head of the windmill
 // is turned toward the bearing (compass degrees); the NOW line once the place is found. Pure.
 static bool Traced(const FString& Id,int32 Seed,int32 Day){return Id==TEXT("windmill")&&Day<=2&&ArcPlace(Seed)==Id;}
 // N1110 (rhythm, item 12): the one thing the land shows by day that nobody explains. From day 2 one place a day (seeded, never the
 // cairn or Saucer Rock, which stand off the map) has a trace of the night in plain words, one of four: tracks that stop, a dead circle
 // of grass, a fence wire cut clean, birds all facing one way. Empty: no trace there that day (or day 1). Pure.
 static FString DayTrace(const FString& Id,int32 Seed,int32 Day);
 // D45-20261110: a slip printed in daylight on the first day (08:00 to 18:00 of night 1) does not take the night's one pointing-out:
 // it leaves it for the dark hours (the burst; AfterRegistered: so does any slip that night while the burst is still to come). Once
 // that day, still.
 static bool FreeSlip(int32 Night,double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return Night==1&&H>=8&&H<18;}
 // A bearing from SARO (From, road-local) toward To, as a registration takes it: the spread by the branches, the line off the true
 // one by up to half of it (Roll 0 to 1), whole degrees, cold by the next noon. D45-20261110: it keeps To and its circle (RingRoll).
 static FBearing StationFix(int32 Day,double Clock,int32 Branches,double FromX,double FromZ,double ToX,double ToZ,float Roll,const FString& Target,float RingRoll=.37f);
 // The bearing slip, as the printer has it (D45-20261110, plain words and no degree sign):
 // "DIRECTION 110 DEGREES (EAST-SOUTHEAST), GIVE OR TAKE 40 / LOGGED 19:52 / GOOD UNTIL NOON".
 static FString SlipLine(const FBearing& B);
 // A clock for paper, hh:mm, that is never Story's (08:15, 20:15, or a 47 anywhere): a minute on is as good.
 static FString SlipClock(double Clock);
 // Whole degrees 0 to 359 that never read as Story's number (S47Happenings' Bearing rule: 47, 147 ... become a degree more).
 static double Whole(double Az);
 // The next noon after Clock: when a bearing taken then goes cold.
 static double ColdAt(double Clock);
 // 1 just taken, falling to 0 at Until; 1 for an older one with no time. Live: not cold yet.
 static double Freshness(const FBearing& B,double Now);
 static bool Live(const FBearing& B,double Now){return B.Until<0||Now<B.Until;}
 // LOOP-4-20261109: whether the Geiger counter ticks at the place a bearing points at: only while it is live (a cold one gives no dose).
 static bool Dosed(const FBearing& B,double Now){return Live(B,Now)&&Def(B.Target)!=nullptr;}
 // LOOP-4-20261109: the magnetometer at a place, with its history (FS47Happenings::StirredNear): the place's own reading, and when
 // something happened near it in the last two nights, a needle that will not settle. Pure.
 static FString NeedleReading(const FString& Needle,bool bStirred);
 // T16-17 (→ M1): the back room after a night with something near the farm, and the line for a second look that finds nothing new
 // (bHouse: the old house's own). Pure.
 static FString BackRoomAgain();
 static FString NothingNew(bool bHouse);
 // Where the middle lines of two bearings from different places meet, ahead of both (road-local); false when they do not.
 static bool Cross(const FBearing& A,const FBearing& B,FVector2D& Out);
 // Whether a road-local point is inside a bearing's sector.
 static bool InSector(const FBearing& B,double X,double Z);
 // The direction finder (FS47Outfit): a bearing from the truck, road-local, toward Target (what keyed the band). One near the last
 // from the truck toward the same thing replaces it; a few kept per target. True when it is a new line on the map.
 static constexpr double CarSpread=8,CarApart=300;
 static constexpr int32 MaxFixes=12;
 // FIX10-9 (→ M3): the same kind of line from SARO itself, pencilled from a control room window toward a figure seen on the rise
 // (FS47Happenings): its target, so that the map says "Day N window" and never doses the counter (no place).
 static constexpr const TCHAR* WindowTarget=TEXT("window:figure");
 bool AddCarFix(double FromX,double FromZ,double Az,const FString& Target,double Clock,int32 Day);
 // ---- FELT-0212 (s47.signal.CrosstalkCross; six-map E): crossing CROSSTALK bearings ----
 // From week two (after the first bearing has been circled, so the player learns the circle first) a catch at SARO gives a WEDGE: a
 // line from SARO toward its act's place with its give or take (NoteXWedge, no circle), on the map two nights (to the second noon).
 // A second line toward the same place crosses it: the truck's direction finder nulling on the carrier (bTruck) or EXT-05's telex the
 // same night, 20 to 40 game minutes after the catch (NoteExt05, a line from the rim: the station is off the sheet). Where they cross (WedgeCross: the second line's middle
 // within the wedge, ahead of both), a circle is pencilled at the crossing (NoteXCross, CrossRingR: narrower than the wedge's), its
 // label "crossed, day N / day M" (CrossLabel). Two from SARO never cross. s47.signal.CrosstalkCross 0: none of it (the old circle).
 static constexpr const TCHAR* NoteXWedge=TEXT("xwedge");
 static constexpr const TCHAR* NoteXCross=TEXT("xcross");
 static constexpr const TCHAR* NoteExt05=TEXT("ext05");
 static constexpr double Ext05Spread=4;      // EXT-05's own line (their array is better than a truck's loop)
 bool CrosstalkWedge(const FString& Target,double ToX,double ToZ,double Spread,double Clock,int32 Day);
 const FBearing* LiveWedge(const FString& Target,double Now) const;
 enum class EXLine:uint8{None,Line,Crossed};
 // A second line toward Target from (FromX, FromZ); OutAt: where it crossed; OutWedgeDay: the wedge's day.
 EXLine CrosstalkLine(const FString& Target,double FromX,double FromZ,double Az,double Clock,int32 Day,bool bTruck,FVector2D* OutAt=nullptr,int32* OutWedgeDay=nullptr);
 static bool WedgeCross(const FBearing& Wedge,const FBearing& Line,FVector2D& Out); // pure
 static double CrossRingR(double LineFromX,double LineFromZ,double LineAz,const FVector2D& At,double WedgeAz); // pure
 static FString CrossLabel(int32 WedgeDay,int32 Day); // pure
 // EXT-05's line for a wedge: where it comes onto the sheet (road-local, inside the rim) and its degrees. Pure, from the seed.
 static bool Ext05Line(int32 Seed,const FBearing& Wedge,double& OutFromX,double& OutFromZ,double& OutAz);
 // The live, uncrossed wedges EXT-05 answers the same night, Ext05Delay after the catch (20 to 40 game minutes, the seed's), each once
 // (XTelexed). Pure delay.
 static double Ext05Delay(int32 Seed,const FBearing& Wedge);
 TArray<FBearing> WedgesForTelex(double Now,int32 Seed) const;
 // A CROSSTALK circle has really been pencilled in this game (NoteCircle with NoteCrosstalk): the wedges may begin. Saved ("xcircled");
 // an older save: whether one is still among its bearings.
 bool CrosstalkCircled() const{return bXCircled;}
 void MarkTelexed(const FString& Target,int32 Day);
 // ---- FELT-0212 (s47.hive.PlaceMemory; six-map F): the place remembers you ----
 // A place of the land the player came back to on a later night (S47Hive::PlaceSign) shows one sign of a visit after theirs: a ring of
 // stones round where their truck stood, a stone circle where they stood with the camera, their cast hole dug out (basic shapes, built
 // here while the player is near), a thought when they come close and a line in the place's panel (MemoryLine). Pure words.
 static FString MemoryLine(uint8 Sign);
 static FString MemoryThought(uint8 Sign);
 // HORROR-MEMORY-20261202 (s47.hive.MemoryGrow): the sign is said only when seen: within SignSeeM, in view, lit (the lamp's beam by its own
 // cone and reach, or daylight) and nothing solid between (a trace to the stone's top); the hid ring (SignHid) needs no lamp. Pure: SignSays.
 static constexpr double SignSeeM=8.;
 static bool SignSays(bool bGrow,uint8 Sign,double NearestM,bool bSeenLit,bool bSeenUnlit);
 // The line's stones: from the sign's start toward SARO's bearing, Count of them Step apart (road-local). Pure.
 static TArray<FVector2D> LineStones(double FromX,double FromZ,double SaroX,double SaroZ,int32 Count,double Step);
 // N-70 (s47.hive.SurveyCopy): SignSurvey lays one small stone on each point of the player's own counter survey here (FS47Happenings::SurveyWalk,
 // road-local, in the order walked). SurveyTick: what the counter ticks at RoadX, RoadZ over such a stone (S47Geiger::StoneDose of the nearest);
 // 0 when none is laid or the switch is 0. The counter's sound only: FS47Happenings::StoneTick takes it out of every reading kept.
 float SurveyTick(double RoadX,double RoadZ) const;
 // N-81 (s47.hive.SaroSurvey): the player's newest kept survey walk, laid on SARO's gravel with its first stone by the control room's door
 // (S47Hive::PlaceWalkAt), the points on a wall, in a room or under a rail left out. Back at SARO only (the area); false when none is
 // kept, fewer than the counter's minimum of points are clear, or the switch is 0. The caller (FS47NightOperator::StepAway) decides when.
 // It is told by StepSaroSurvey when the lamp finds it, and taken away the next evening out of sight; the counter ticks over it
 // (SurveyTick, sound only).
 bool LaySaroSurvey(double Clock,int32 Night);
 static constexpr double SaroSurveyReachM=40.; // no stone farther than this from the door
 // The points that stand on clear ground (pure over the rectangles: Blocked): Pts moved by PlaceWalkAt, those inside any Block removed.
 static TArray<FVector2D> ClearPoints(const TArray<FVector2D>& RoadPts,TFunctionRef<bool(double,double)> Blocked);
 // FillMap with a clock: what is live, faded as it cools, the known places inside a sector marked, and where lines cross.
 void FillMapAt(FS47MapView& View,double Now) const;
 static double AzimuthOf(double FromX,double FromZ,double ToX,double ToZ); // Degrees, north 0, east 90. Road-local: z runs south.
 // Some small things are not where they were: metres from where they first stood, following from the game and the day, so a
 // Continue changes nothing. Only what could be carried. Only moved while nobody is near.
 static FVector2D DriftOf(const FString& Id,int32 Seed,int32 Day);
 static bool Drifts(const FString& Id);
 static bool PartOf(const FString& Kind,int32 Index,FVector& OutAt,FVector& OutSize); // LAND-PLACES-FIXES-20261114: a basic shape as it is drawn (its middle and size, the place's metres)
 // Where the place really stands, road-local, after the land has had its say.
 bool Spot(const FString& Id,double& OutX,double& OutZ) const;
 // D48-20261110: where a built place stands with its ground, three-space world metres (the motel on SARO's ground, the rest on the
 // road's), and whether the player's own floor has been measured there yet (Seat). False before it is built.
 bool Stand(const FString& Id,FVector& OutWorld,bool& bOutSeated) const;
 // The player's own pencil marks on the notebook's map (MAP-20261108): road-local, numbered in the order they were made. One within
 // Within metres of a mark already there rubs that one out instead. Saved; false when nothing changed.
 const TArray<FVector2D>& MapMarks() const{return Marks;}
 // N-67 (s47.hive.ReadsMap): MarkNights runs parallel to Marks, the night each was made by the player (0: older save, or the hive's own hand).
 // bAuto: a mark the game draws, the hive's (S47HiveMarkWorld) or a needle fix's (S47FieldQuestions): night 0, never read back as a hand-placed one.
 bool ToggleMark(double X,double Z,double Within,bool bAuto=false);
 static int32 MarkNightFor(bool bAuto,int32 ClockNight){return bAuto?0:FMath::Max(0,ClockNight);}
 // N-67: the one place a night's first land act was sent to by the pencil, kept so a later mark never moves it (saved).
 bool PencilFrozen(int32 Night,const FString& Act,FString& OutPlace) const{if(PencilNight!=Night||PencilAct!=Act||PencilPlace.IsEmpty())return false;OutPlace=PencilPlace;return true;}
 void FreezePencil(int32 Night,const FString& Act,const FString& Place){PencilNight=Night;PencilAct=Act;PencilPlace=Place;}
 // The player's newest pencil mark and the night it was made; false when none carries a night.
 bool LatestPencil(FVector2D& At,int32& Night) const;
 // N-78 (s47.hive.MapDot): the hive's dot. A read is a pencil mark its land act went to (Night, its place road-local, visited: the player came within
 // VisitM of it that night). bOwn: the hive's own dot where the player stands most, with no mark under it. Saved ("rdN"/"rdXZ"/"rdF").
 struct FRead{int32 Night=0;FVector2D At=FVector2D::ZeroVector;bool bVisited=false,bOwn=false;};
 static constexpr double VisitM=300.;static constexpr int32 DecoyLimit=2,MaxReads=16;static constexpr double DotFromHour=30.; // 30 = 06:00 (FS47Happenings::NightHour)
 // The dot shows from 06:00 the morning after the night it was read (a night turns at 08:00, so the same night's hour 30 on, or any later night).
 static bool DotShown(int32 ReadNight,int32 Night,double Hour){return ReadNight>0&&(Night>ReadNight||(Night==ReadNight&&Hour>=DotFromHour));}
 // Marks read on nights before Night that the player never came near. A visited mark does not take the count back.
 static int32 Unvisited(const TArray<FRead>& R,int32 Night){int32 N=0;for(const FRead& X:R)if(!X.bOwn&&!X.bVisited&&X.Night<Night)++N;return N;}
 static void EncodeReads(const TArray<FRead>& R,TArray<double>& OutN,TArray<double>& OutXz,TArray<double>& OutF);
 static void DecodeReads(const TArray<double>& N,const TArray<double>& Xz,const TArray<double>& F,TArray<FRead>& Out);
 const TArray<FRead>& PencilReads() const{return Reads;}
 // A read of the player's mark (once a night), or the hive's own dot on the player's habit. False when the night has one already.
 bool NoteRead(int32 Night,const FVector2D& At,bool bOwn);
 int32 UnvisitedReads(int32 Night) const{return Unvisited(Reads,Night);}
 // The map's notes with the dots: a note whose mark was read gets bRead, the hive's own dots are added as notes with N 0.
 void MarkDots(TArray<FS47MapNote>& Notes,int32 Night,double Hour) const;
 // N-34 (s47.dread.MarkMoved): the mark nearest a point (INDEX_NONE with none), and one mark carried to another place on the land: it keeps its
 // index (its number on the sheet); nothing is added or rubbed out. False for a bad index or a point off the land. Saved with the rest.
 int32 NearestMark(double X,double Z) const;
 bool MoveMark(int32 Index,FVector2D Road);
 static constexpr int32 MaxMarks=40;
 // PT-SAUCER-ROCK-20261109: what Saucer Rock shows by the hour. 0 day (and the hours before dawn, and to 18:30), 1 dusk 18:30 to
 // 19:30, 4 the rest of the evening to 24, 2 after midnight to 2, 3 after 2 to the night's end. The text for each (bMap: the player
 // has the souvenir man's map).
 static int32 SaucerTier(double Hour);
 static FString SaucerAt(int32 Tier,bool bMap);
 static bool SelfTest(TArray<FString>& Lines);
 // FIELD-SOURCES-20261114 trinn 2: where an extra pulse's cause is (S47FieldSources.h). Equipment: SARO's own rack (PatchPlace, at
 // SARO on the road's ground). Transmitter: one of the land's places by the seed and the night (RigPlace: never the motel, the old
 // house, Saucer Rock, the cairn, the balloon or Avoid). Unknown: the first night's line (ArcPlace). X, Z road-local, from the built
 // place when In has it (Spot), its planned spot otherwise. Empty: none. Pure but In.
 static constexpr const TCHAR* PatchPlace=TEXT("saro_rack");
 static bool RigFits(const FString& Id);
 static FString RigPlace(int32 Seed,int32 Night,const FString& Avoid);
 static FString PulsePlace(const FS47Places* In,FS47FieldSources::ECause Cause,int32 Seed,int32 Night,const FString& Avoid,double& OutX,double& OutZ);
 // The rig's words when it is found, and the record's; the patch's. Pure.
 static FString RigFound();
 static FString RigRecord(const FString& Title);
 static FString PatchFound();
 // The rig's own thing to use (its parts, not the place's): "ff:place:<id>:rig". UseRig unclips it, only there.
 static FString RigUseId(const FString& Id){return UseId(Id)+TEXT(":rig");}
 bool UseRig(const FString& Id);
 static FString RigNearby();
 // Whether the rig's parts are drawn at a place now (the cause test).
 bool RigShown(const FString& Id) const{const FBuilt* B=Built.FindByPredicate([&Id](const FBuilt& X){return X.Id==Id;});return B&&B->RigFrom>=0&&B->bRigOn;}
private:
 US47Main* M=nullptr;
 // RigFrom (trinn 2): the first of the transmitter rig's parts (hidden until the rig stands there, bRigOn), -1 none.
 struct FBuilt{FString Id;double X=0,Z=0,Y=0;bool bSeated=false;FVector2D Shift=FVector2D::ZeroVector;int32 ShiftDay=0;TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;TArray<FVector> Local;FS47Obj Hit;int32 TraceFrom=-1;bool bTraceOn=true;double HeadAz=0;int32 RigFrom=-1;bool bRigOn=false;};
 TArray<FBuilt> Built;
 TSet<FString> HeardOf;
 TArray<FBearing> Fixes;
 struct FHeldFix{FBearing B;FHeld Info;};
 TArray<FHeldFix> Held; // LOOP-SLIP-IN-PACKET-20261113: bearings waiting for their packet, saved ("held"), never on the map
 static constexpr int32 MaxHeld=4;
 static bool ReadFix(const S47J::FObj& O,FBearing& B);
 static S47J::FObj WriteFix(const FBearing& B);
 TArray<FVector2D> Marks;
 TArray<int32> MarkNights;
 int32 PencilNight=0;FString PencilAct,PencilPlace;
 TArray<FRead> Reads; // N-78
 double ReadsIn=0;int32 SeenNight=0;FVector2D SeenAt=FVector2D::ZeroVector; // N-78 (not saved: a visit is looked for again each second)
 void StepReads(double Dt);
 TSharedPtr<uint8> Life;
 TWeakObjectPtr<AS47Web> Scene;
 bool bBuilt=false;
 double NeedleIn=0,SlipIn=0;
 bool bMillThought=false; // D48-20261110
 // PLAYTEST-20261115 (Tom: nothing says the circle shrinks with a better bearing): the first long search in a wide circle that
 // turns up nothing gets one thought (StepSlips); said once in a game, saved ("wideSaid").
 // R9A-20261117 (review): the searched slip by its identity (WideKeyOf: day, clock, bearing, target, note), not an index into Fixes.
 bool bWideSaid=false;FString WideKey;double WideIn=0;
 static FString WideKeyOf(const FBearing& B);
 int32 LastFixDay=0;
 int32 MissCount=0; // PHOTO-LOOP-20261122: trips in a row that brought nothing back (saved "misses")
 // LOOP-ARRAYPULLS-20261124: the last take that leaned toward a branch that was out (DeafFor), and the week of nights the OPS toast for it
 // was last said (S47LoopLedger::WeekDue). Saved "deaf" and "deafWeek", each only when set; an older save has neither.
 FString DeafJob,DeafBranch;double DeafAz=0;int32 DeafWeek=0;
 void JudgeTrip(FBearing& B,double Now); // PHOTO-LOOP-20261122: the trip into B's circle is over: a miss or not
 void StepSlips(double Dt); // D45-20261110: the player inside a live slip's circle checks it
 // FIELD-SOURCES-20261114 trinn 2: the feed cable under the printer (built once SARO's room is there), usable while it is loose
 void StepPatch();
 TWeakObjectPtr<UStaticMeshComponent> Patch;bool bPatchTried=false;
 static void SaroRoad(double& X,double& Z);
 bool bHasFound(const FString& Id) const;
 // T16-17 (→ M1): a slip is ticked off once its circle is stood in, or its place found; a slip toward a place already found for the
 // trace the next morning leaves there (TracePlace), once that trace is kept.
 bool Checked(const FBearing& B) const;
 // R9A-20261117 (paper-play critic 1: the row ticked on entering the circle with nothing found): Checked by its facts. A note's circle or
 // a slip toward no place of the land (an event's, a source's) is checked by standing in it; a slip toward a place only once that place
 // is found (standing in the circle only toasts); found before, once the next morning's trace there is kept (bTraceDue, bTraceKept).
 // An older save's bVisited slip toward a place not found shows unticked until it is. Pure.
 static bool CheckedBy(const FBearing& B,bool bFollowed,bool bFound,bool bTraceDue,bool bTraceKept);
 // MISSION-CIRCLE-20261116 (Tom, d76): a slip the planned mission has followed up (its second fix is in): ticked, paled, no wedge or
 // NOW row; the mission's own circle takes over (FS47FreeformDirector::MissionCircle).
 bool Followed(const FBearing& B) const;
 // LOOP-R1-20261116 (Tom: the circle stood at the windmill after the follow-up): any slip's circle within MillFollowM of the windmill
 // is followed up with it, whatever place its slip points at (one taken before the fix; a later one stays open).
 static constexpr double MillFollowM=300.;
 static bool NearMill(const FBearing& B,const FVector2D& Mill){return B.bRing&&FVector2D::Distance(FVector2D(B.RingX,B.RingZ),Mill)<=MillFollowM;}
 bool Build();
 void Seat(FBuilt& B);
 void StepNeedle(double Dt);
 void Panel(const FDef& D,bool bFirst,const FString& Extra);
 // FELT-0212 (s47.hive.PlaceMemory): the sign's shapes at the place it is for tonight (one place at a time), and the thought said once
 void StepMemory(double Dt);
 // N-81: the stones on SARO's gravel (components in SARO's own group, drawn only at SARO), told once when found in the lamp
 void StepSaroSurvey();
 TArray<TWeakObjectPtr<UStaticMeshComponent>> SaroStones;bool bSaroStonesUp=false;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Stones;FString StonesAt;int32 StonesNight=0;uint8 StonesSign=0;double MemoryIn=0;FString MemorySaid;
 // HORROR-MEMORY-20261202 (s47.hive.MemoryGrow): where the sign's stones lie (road-local), for the sight that finds them
 TArray<FVector2D> StonesXZ;
 bool bXCircled=false; // FELT-0212 (CrosstalkCircled)
};
