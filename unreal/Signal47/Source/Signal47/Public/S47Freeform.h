#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47CaptureSound.h"
#include "S47SignalKept.h"
#include "S47Journal.h"
#include "S47Rx.h"
#include "S47FreeformJobs.h"
#include "S47FreeformCases.h"
#include "S47RecordsBinder.h"
#include "S47Dossier.h"
#include "S47FieldSources.h"
#include "S47FieldPay.h"
#include "S47FieldSamples.h"
#include "S47PlasterCast.h"
#include "S47GreyErrand.h"
#include "S47Feedback.h"
#include "S47FreeformOpsLog.h"
class US47Main;
class FS47FreeformDirector;
class FS47FreeformWorld;
class FS47CaseFieldTests;
struct FS47Task;
struct FS47AlbumShot;
struct FS47Doc;
struct FS47MapView;
struct FS47HiveEmission; // CROSSTALK-20261125 (S47Hive.h)
namespace S47PhotoLoop{struct FFiled;} // PAY-AT-OPS-20261127 (S47PhotoLoop.h)

// Separate, persistent SARO working life. Story progression never grants its jobs or facts.
struct FS47RxLive;
struct FS47RhythmData;
class FS47RxFeed;
class FS47FreeformSession
{
 // The month's assessment test (S47AssessMonthTest.cpp, profile "cases"): files the day's jobs as a fixture.
 friend struct FS47AssessMonthTest;
public:
 enum class EJobStage : uint8 { New, Pointed, Integrating, Chart, Recorded, Registered, Packet, Filed };
 struct FJob
 {
  FString Id, Phenomenon;
  int32 Day=1, Slot=0, Source=0;
  EJobStage Stage=EJobStage::New;
  double Elapsed=0, Quality=1, ReceivedLevel=1;
  // Background timbre captured at accepted acquisition; evidence ticks stay independent.
  S47CaptureSound::FTrack CaptureOriginal,CaptureControl;
  int32 RecordingSoundVersion=0;
  double RecordingGain=0,RecordingBandwidth=0,RecordingQuality=0;
  // SIGNAL-EXT-04 (S47SignalKept.h): the take as the receiver heard it while it was written, stretch by stretch (how clearly, the dials'
  // shaping, the texture's levels), for every card source: the reel deck, its trace, needles and spectrogram and the kept marks play and
  // show it so, whatever the dials say later. Saved as "asHeard" (optional: a take from before, or written with s47.signal.KeptAsHeard 0,
  // has none and plays as before).
  S47SignalKept::FTake AsHeard;
  double ChartFeed=0, PacketFeed=0, DuplicateFeed=0; // Physical printer seconds; retained across Continue.
  TArray<double> TraceTicks;
  bool bLegacyTrace=false;
  bool bGenerated=false;FS47FreeformJobs::FCard Card;
  bool bAnomaly=false,bControl=false,bAudioReviewed=false,bPrinted=false,bPaid=false;
  double ControlAt=0, OriginalCovered=0,ControlCovered=0, MarkStart=-1,MarkEnd=-1;
  // R8C-REEL-20261117: the last unbroken stretch of the original heard at the deck (from, to; -1 none). Not saved: a repeat
  // review heard across the tick window needs no full replay (TicksHeard), and a Continue mid-review only plays it again.
  double HeardFrom=-1,HeardTo=-1;bool bTicksHeard=false; // (the latch: once a stretch covered the window, it stays heard)
  double ReferenceEndedAt=0,ReferenceTunedMHz=0; // End time and tuning of a paired day-three station reading.
  double ReceiverClock=0,ReferenceClock=0,ControlReceiverClock=0,ControlReferenceClock=0,DuplicateClock=0,DuplicateInterval=0;
  int32 BeamPoint=0;double BeamSettle=0,BeamSample=0;
  TArray<double> BeamAz,BeamEl,BeamAmplitude;
  bool bBeamVerified=false,bClockMeasured=false,bDuplicateCollected=false,bDuplicateRejected=false; // rejected legacy copy never becomes evidence
  FString OriginalPage,OriginalStamp,DuplicatePage,DuplicateStamp;
  // Case test job (FS47FreeformCases); -1 for ordinary work.
  int32 CaseLine=-1,CaseTest=-1;
  bool bCaseValid=true,bCaseRecorded=false;
  int32 PaidAmount=-1; // N1110 (T16-20): what was credited when this card paid, for the shift log; -1 before it paid (or in a save from before)
  bool bDocked=false; // the day the player was taken: this card pays half (TakenCosts)
  // Critic 12 Nov (GAMEPLAY-LOOP-01): what the take will be, decided once as the tuned receiver first shows it (DecideTake), so that
  // ANOMALY DETECTED and the take agree whatever the Director says later. -1 not yet, 0 routine, 1 unusual. Saved while Pointed.
  int32 TakeDecided=-1;bool bTakeOut=false;FString TakePhen;
  // CASES-WARD-20261124 (s47.ward.OriginalsEarly): an original filed after ROUTING 7's telex of week three: 0 as before (sent up), 1 sent
  // up with the weekly report by choice, 2 kept at the station (not paid; FS47Predecessor counts it as kept). Saved as "routed" when set.
  int32 Routed=0;
  // AGENDA-W3W4-20261125 (S47AgendaOriginals.cpp; s47.alien.AgendaOriginals, AgendaRetrieve): a kept original (Routed 2) out of its
  // sleeve since OutNight (0: in it), gone from the station on GoneNight (0: here); each seen by the player (the records room). Saved as
  // "outNight", "goneNight", "outSeen", "goneSeen" when set (an older save has none: in its sleeve, here).
  int32 OutNight=0,GoneNight=0;bool bOutSeen=false,bGoneSeen=false;
  // ORIGINALS-BACK-20261125 (s47.alien.AgendaReturn): one gone came back on BackNight (0: not), lying on the floor of the records room
  // until the player sees it there (bBackSeen); counted as kept again from its return. Saved as "backNight", "backSeen" when set.
  int32 BackNight=0;bool bBackSeen=false;
  // FIELD-SOURCES-20261114 trinn 1: the source the take was odd because of (bTakeOut); saved as "src" (optional).
  FString SourceId;
  // RX-ACQUIRE-SKY-20261113: the source found on the receiver's sky chart (ACQUIRE) for this pointing. Saved while Pointed ("sky");
  // a save from before has none, and a job back at the start loses it.
  bool bSky=false;
  // LOOP-CAREFUL-PAYS-20261113 (→ M3, M2): how the fix was made: 0 not known (no chart rule, an older save), 1 by hand (or the
  // programmatic way through, AcquireSky, which counts as a hand fix), 2 the assist pulled the reticle in (no clean bonus). Saved
  // ("skyBy") at every stage from the lock on; a job back at the start loses it with its fix.
  int32 SkyBy=0;
  // LOOP-CAREFUL-PAYS-20261113: both reel-deck marks were the operator's own when the take was confirmed (none filled in). Saved ("ownMarks").
  bool bOwnMarks=false;
  // FIELD-SOURCES-20261114 trinn 2 (LATE-CARD): the night watch held for field work (FS47FreeformSession::ShutFor). Saved ("heldLate").
  bool bHeldLate=false;
  // DAY-WORK-MORE-20261125 (s47.loop.DayWorkMore): how many cards its day was issued with (3 to FS47FreeformJobs::MaxDaily). Saved as
  // "dayCards" when more than 3 (an older save has none: 3). DAY-PAY-20261125: no longer splits the pay (a day survey pays its own $1).
  int32 DayCards=3;
  // LOOP-DESK-20261120 (S47LoopDesk.cpp): the take seconds measured while the level drift was live, and those with the TAKE LEVEL needle
  // centred. Saved as "deskHold" [held, counted] while counted (an older save has none: the take is judged on what is left of it).
  double DeskHeld=0,DeskCounted=0;
 };
 explicit FS47FreeformSession(US47Main* Main);
 ~FS47FreeformSession();
 // bOneNight (STORY-ON-FREEFORM-01 step 2): a new Story night begins on day 1 at 18:00 with no first-shift tutorial. A saved game ignores it.
 void Begin(const S47J::FObj& Saved,bool bLethal=false,bool bOneNight=false);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const;
 bool Active() const { return bActive; }
 bool Held() const;
 bool ArrayMotionHeld() const;
 bool MotorFeedbackActive() const { return bMotorFeedback; }
 // PT-DISHMOTOR-20261117 (Tom, d98: the motor after the S-16 repair very loud): the drive motor is heard from the nearest dish that
 // turns, placed as the generator is (FS47FreeformWorld::GenHeard: full within 4 m, gone by 55 m) and below it (MotorNear of the made
 // motor's 0.16: about -32 dBFS RMS at the dish against the generator's -30). Pure (SelfTest): the motor's level (0..1) at Dist metres.
 // Below it, from anywhere at SARO, a dull floor for the array turning together (MotorFloor times Turning/10, at most 1).
 static constexpr double MotorNear=.3,MotorFloor=.04;
 static double MotorHeard(double Dist,int32 Turning);
 int32 AvailableDishCount() const;
 // D45-20261110 (Tom: "array 12 of 27" never moved): the one station-goal count, live. The antennas on remote now, so a relay fault and
 // its repair move it as well as a mended branch; without the world (self-tests) 27 less the worn branches.
 int32 ArrayUpCount() const;
 static double MeasurementRateForCount(int32 Count);
 double ArrayMeasurementRate() const;
 FString ArrayMeasurementStatus() const;
 FString TrackingArrayLine() const; // R8A-20261117: "12/27 ANTENNAS / 43% RATE" under TRACKING's state box
 int32 CommandFeedbackCount() const { return CommandClicks; }
 int32 ServiceFeedbackCount() const { return ServiceClicks; }
 int32 ActiveServiceGuide() const { return ServiceGuide; }
 bool ServiceGuideFocused() const { return ServiceGuide==1&&bGuideFocus&&FieldFocus<0; }
 int32 Day() const { return DayNumber; }
 // ENTRANCE-USABLE-20261204: the first shift's step (0 done or off, 1 accept a job at OPS, 2.. the job), for the notebook and the locks
 int32 TutorialStep() const { return Tutorial; }
 // The shift's date. New games start on Monday 28 April 1986; a save from before that keeps the calendar it began on (OldCalendar),
 // so the date never moves under a game in progress. The field "calendar" says which: an older save does not have it.
 FDateTime Date() const { return DateOfDay(DayNumber); }
 FDateTime DateOfDay(int32 ShiftDay) const;
 bool OldCalendar() const { return bOldCalendar; }
 double Clock() const { return WorldClock; }
 // Daylight 06–19 takes 30 active minutes; night 19–06 takes 45.
 // Pure conversion also handles a step crossing midnight or either phase boundary.
 static double AdvanceClock(double Clock,double ActiveSeconds);
 int32 Budget() const { return Cash; }
 int32 Debt() const { return Loan; }
 bool Lethal() const { return bDeadly; }
 bool Dead() const { return bDead; }
 bool Use(const FString& Id);
 FString Label(const FString& Id) const;
 FString Objective() const;
 int32 JournalHintLevel(const FString& Id) const;
 int32 RevealJournalHint(const FString& Id);
 bool JournalEntryRead(const FString& Id) const;
 void MarkJournalEntryRead(const FString& Id);
 FString NextAction() const;
 FString JobNextAction(const FJob& J) const;
 bool EveningGated(const FJob& Job) const;
 FString EveningLine(const FJob& Job) const;
 // WHY-GREY-20261115 (Tom, d74 playtest 15 November, notes 17 and 31: POINT ARRAY grey at 03:27 with only «in view from 19:00» on the
 // glass): a grey key or a held job always says why and what can be done now. WindowShut: an evening card held because tonight's
 // window has shut (not begun before ShutFor; it opens again the next evening), not because it has not opened yet. GateWord: the
 // held card's state in a few words for the job tables (OPENS 19:20, CLOSED / NEXT EVENING). WorkNow: the job that can be worked
 // now instead (or the day's own work). PointWhy, RecordWhy, PhotoWhy: why POINT ARRAY, the receiver's recording key and the OPS
 // photograph registration are grey; empty while they are not.
 bool WindowShut(const FJob& Job) const;
 FString GateWord(const FJob& Job) const;
 FString GateWhy(const FJob& Job) const;
 FString WorkNow() const;
 FString PointWhy() const;
 FString RecordWhy() const;
 FString PhotoWhy() const;
 FString JobLocation(const FJob& J) const;
 bool ChargeEmergencyFeederFuse();
 bool CanRegisterPhotoEvidence() const;
 TArray<FS47Task> Tasks() const;
 // FIRSTHOUR-20261122 (s47.loop.FirstHour, S47FirstDay.cpp): at 08:00 on day 2, THE REPEATED INTERVAL opened on the first night, its source
 // RefClock (the barn's frame, or the 00:41 turn), the barn's observation a lead (Lead, empty: none), with the case's own message and the
 // phase's sound; while it waits for its first test NOW has a row for each test it offers (FirstHourCaseRows). False: it was open already.
 bool OpenFirstHourCase(double RefClock,const FString& Lead);
 bool FirstHourCaseRows(TArray<FS47Task>& Result) const;
 void OpenOperations();
 void OpenTracking();
 void OpenBearingPlot(); // LOOP-R5A-20261117: PLOT A BEARING FROM STATION, April's figure (FS47SaroKnows::PlotBearing)
 void OpenStatus();
 void OpenReceiver();
 // D48-20261110 (D46-16): the operator says the take sounds like a known reference (the reel deck's MATCH key, the DATA page's MATCH key).
 void MarkReference(int32 Reference);
 void OpenAudio();
 void OpenTapePanel();
 bool TapePanelOpen() const { return bTapePanel; }
 const FString& FeedbackText() const { return Feedback; }
 bool TerminalOnGlass() const;
 bool TerminalWindowRendered() const;
 int32 ActiveTerminalScreen() const { return ActiveTerminal; }
 int32 OperationsSection() const { return OpsSection; }
 // OPS-FREEFORM-20261203 (s47.hive.OpsFreeform): the station's console lines kept by night (AS47Story::ConsoleLog hands them on in
 // Freeform), listed on OPS / DAILY WORK under the work queue; saved with the game. Section 1 opens DAILY WORK (the picture test).
 void OpsConsoleAdd(double AtClock,TOptional<double> Shown,const FString& Text);
 const TArray<S47FreeformOpsLog::FLine>& OpsConsole() const { return OpsConsoleLines; }
 // HORROR-CRIT3-20261203 (s47.hive.OpsLogInQueue): the rows DAILY WORK's console log shows now (S47FreeformOpsLog::PanelRows with the
 // game's seed and the day's first card); bOutCarries: a row ends in the mark's dots
 TArray<FString> OpsPanelRows(bool& bOutCarries) const;
 void OpenOperationsAt(int32 Section){OpsSection=Section;OpenOperations();}
 bool DriveCheckRunning() const { return DriveCheckAt>=0; }
 const FString& DriveCheckText() const { return DriveCheckResult; }
 bool DriveCheckedToday() const { return DriveCheckAt<0&&DriveCheckDay==DayNumber; }
 const FString& DriveCheckResultText() const { return DriveCheckResult; }
 TArray<FString> TerminalLines(int32 Screen) const;
 // FIX-20261110: the live strip under an idle screen's lines (SS47Crt), and what is on the air
 // around the station (the gear's own level: the lamp, the walkie and the watch feel the same thing).
 struct FTerminalIdle { TArray<uint8> Dish; float Tuned=0,Card=0,Az=0,El=0,AimAz=0,AimEl=0,Rec=-1; bool bReady=false,bWaiting=false; };
 FTerminalIdle TerminalIdle(int32 Screen) const;
 float ScreenInterference() const;
 // One line for screen 0 to 3 from the HUD's objective: "NEXT / USE THIS PC", "NEXT / <place>", or empty if it will not fit.
 static FString TerminalNextLine(const FString& Text,int32 Screen);
 FString MeasurementRecord() const;
 bool ArrayBlocked() const; // too few antennas to measure at all
 // bBinderOffGlass: off the OPS glass, the records-room binder (OpenBinder); false: the paper records page itself.
 void OpenArchive(bool bBinderOffGlass=true);
 void OpenPhotos(); // FIX-20261110: OPS / PHOTOGRAPHS, the film record and the allowance desk
 // PAY-AT-OPS-20261127 (s47.econ.PayAtOps, S47PhotoOwn.h): the prints filed for pay (developed originals with an unpaid claim, the
 // night's field records due; never a lost, fogged or paid one), each with what it is owed of the allowance at most, and the panel's row
 // for each (Rows, optional). PayFiledPrints: at the physical OPS PC, every filed print registered and paid once, on one PHOTO PAY slip,
 // through the same registrations as one at a time (RegisterPhotoClaim, RegisterFieldRecord: the same numbers, the week's cap); the
 // number registered (0: nothing filed, or not at the OPS PC).
 void FiledPrints(TArray<S47PhotoLoop::FFiled>& Out,TArray<FString>* Rows=nullptr) const;
 int32 PayFiledPrints();
 static constexpr const TCHAR* FiledRecordKey=TEXT("record:"); // a filed field record's key: this + the frame's id
 int32 ArchiveTab=0,ArchivePage=0;FString ArchivePick; // presentation only, never saved
 // RECORDS-BINDER (-> M3): the records-room binder on paper (S47RecordsBinder.h the model, SS47Binder.h the pages; the session's
 // part is S47FreeformBinder.cpp). OpenArchive opens it whenever the records are not on the OPS glass. BinderShow opens it at one
 // entry ("file:station-03", "job:<id>", "case:0", "rec:<finding>"). Where it is open is presentation only; the one thing saved is
 // when each packet went in ("binderFiled", by job id; an older save has none, and its filed pages carry their day alone).
 void OpenBinder();
 void BinderShow(const FString& EntryKey,int32 Page=0);
 S47Binder::FSource BinderSource() const;
 TSharedRef<S47Binder::FView> BinderView=MakeShared<S47Binder::FView>();
 static bool BinderSelfTest(TArray<FString>& Lines); // the stamps across a Continue, and what the session hands the binder
 // EVIDENCE-DOSSIER-20261113 (-> M3, M4), slice 1: one file for each unknown thing the player has logged (S47Dossier.h; the session's
 // part is S47FreeformDossier.cpp). TagEvidence puts a find in its file where the source already knows which one it was, and stamps
 // it on the screen there and then (the file's number and the kind of evidence, nothing else); a find tagged already is left alone.
 // Night 0: today. TagPhotoClaim: a photograph claim ("strange.<group>.n<night>"), when its group is one of the five. Saved as
 // "dossier" once there is a tag; a save from before is rebuilt from what it kept (FS47Dossier::Rebuild).
 FS47Dossier Unknowns;
 // FIELD-SOURCES-20261114 trinn 1 (S47FieldSources.h): the field's sources, saved as "sources" (optional). Nothing reads it to decide
 // anything yet. SourcesLive: Freeform's own rules (RulesLive), never a Story night. SourceFor: Ensure for what is out tonight
 // (FS47Happenings::OutTonight's Event; tonight's lead keeps its place id). SourceOutTonight: the same, asked now (the take's).
 // SourceNear: a source of the night of Clock within reach of X, Z (road-local); SourceHere: of the player, now.
 FS47FieldSources FieldSources;
 bool SourcesLive() const;
 FString SourceFor(int32 Night,const FString& Event,const FString& Place,double X,double Z);
 FString SourceOutTonight();
 FString SourceNear(double X,double Z,double AtClock) const;
 FString SourceHere() const;
 void SourceLink(const FString& Id,const FString& What,const FString& Ref,double At=-1);
 static bool FieldSourcesSelfTest(TArray<FString>& Lines);
 // FIELD-SOURCES-20261114 trinn 2 (S47FreeformSources.cpp; the causes in S47FieldSources.h). PulseSourceFor: the source of an
 // unusual take with no instrument cause (the first pulse, one odd because of what is out tonight, or a local cause still standing),
 // made with its cause when it is first decided; bInOut goes false unless the cause is the unknown out tonight (then it is the night's
 // lead, as before). Empty outside SourcesLive (as trinn 1: the lead's when bInOut). PulseStanding: a local cause still on the pulsar
 // card tonight (TakeAnomalous then makes the take odd). PulseRigAt: the transmitter's rig stands at that place now (FS47Places
 // draws it); PulsePatchLoose: the equipment's feed cable under the printer is loose now. SettlePulse: the player put an end to it.
 // PulsePacketLine: what the packet says of it when it gives no bearing of its own (empty: nothing).
 FString PulseSourceFor(const FJob& J,bool& bInOut);
 const FS47FieldSources::FSource* PulseStanding(const FJob& J) const;
 FS47FieldSources::ECause PulseCauseFor(int32 Night,bool bFirst) const;
 // LOOP-R1-20261116: the rule on a drawn cause: the first pulse a transmitter, the equipment's not before EquipmentFromNight.
 static constexpr int32 EquipmentFromNight=3;
 // LOOP-R2-SIDE-20261116: a night of the station's own cable sends the player out too: the side log's circle (S47FreeformSources.cpp).
 // True when it was pencilled now (once a day).
 bool SideLogCircle(int32 Night);
 static constexpr double SideLogSpread=20;
 static const TCHAR* SideLogToast(){return TEXT("SARO LOG / Apart from the ticks, the side log has a faint return off the main beam, out on the land. Circled on your map. The rack can wait for you.");}
 static FS47FieldSources::ECause PulseCauseRule(FS47FieldSources::ECause Drawn,int32 Night,bool bFirst);
 bool PulseRigAt(const FString& PlaceId) const;
 bool PulsePatchLoose() const;
 bool SettlePulse(FS47FieldSources::ECause Cause,const FString& Words,const FString& PlaceId=FString());
 FString PulsePacketLine(const FJob& J) const;
 // LOOP-ARRAYPULLS-20261124 (s47.loop.ArrayPulls): the packet's section (bTail false) or the collect line's tail (true) for a take that
 // leaned toward a branch that was out (FS47Places::DeafFor): the branch, its fault and parts, MAINTENANCE, what mending gives. Empty: none.
 FString DeafPacketLine(const FString& JobId,bool bTail) const;
 // Each frame: the walkie near the rig, the click under the printer, the late card held for field work.
 void StepPulse(double Dt);
 // DISCOVER-20261114 (S47FreeformDiscover.cpp; a reader followed a new player through Freeform and found the new systems could not
 // be found): each says itself once. StepDiscover: the first time within JarsReach of a field source with an empty jar to fill, one
 // thought with the kit's key (JarsThought). SettledPay: a cause put right (the lead seated, the rig unclipped) pays once a source as
 // the kind "settled" (SettlePulse; SettledLine is OPS's line in the notebook). NoteGeigerOpen: the first field record that opens the
 // Geiger tube on OPS's list says what a counter is built from (RecordEvidence; Dale over the walkie when he hears, a toast always).
 // PauseEased: the stress the pause brought down through the narrower view's mark, a thought at most once a night (FS47Stress).
 // Discovered: the ones said ("jars", "geiger"), saved as "discovered"; PauseEasedNight: saved as "pauseEased". Both optional.
 static constexpr double JarsReach=40;
 static constexpr int32 SettledPay=6;
 void StepDiscover(double Dt);
 void NoteGeigerOpen(const FString& Id);
 bool PauseEased();
 bool Discovered(const TCHAR* Key) const{return DiscoveredSaid.Contains(Key);}
 static FString JarsThought(const FString& KeyLabel);
 static FString SettledLine(FS47FieldSources::ECause Cause,int32 Code);
 static FString GeigerPartsLine();
 static FString GeigerPartsDale();
 static FString PauseThought();
 static TArray<FString> DiscoverWords(); // every word of these (the lint), the notebook's sample row and the ashtray's prompt with them
 static bool DiscoverSelfTest(TArray<FString>& Lines);
 TSet<FString> DiscoveredSaid;
 FString SettledSaid; // the last SettledLine, until the finder's toast takes it (TakeSettledLine)
 FString TakeSettledLine(){FString Out=MoveTemp(SettledSaid);SettledSaid.Reset();return Out;}
 int32 PauseEasedNight=0;
 double DiscoverIn=0;
 bool JarsToFill() const; // an empty jar (or a bag) for the next sample, as TakeSampleAt would find it
 // LATE-CARD (Tom 14 November, point 3): the night watch held for field work. FieldWorkHolds: a source of tonight is a field
 // investigation under way now (FS47FieldSources::HoldsFieldWork, with the player's place). A night watch card not begun, of tonight,
 // is held (FJob::bHeldLate, saved "heldLate") once that is true while its window is open; held, it shuts at NightWatchHeldCloses
 // (06:30 on the shift's clock, before the day turns), so it is the same shift's card and pays as one taken on time. ShutFor: the
 // card's own shut, held or not.
 static constexpr double NightWatchHeldCloses=30.5*3600.;
 bool FieldWorkHolds() const;
 bool AtSaroNow() const; // on SARO's grounds (its area), what lets a hold go before 04:00
 // DARK-OUT-20261117: out in the county now, on foot or in the truck, off SARO's ground and not under a roof (S47NightTiers::AwayOutdoors):
 // where the dark opens the tiers. False with no world.
 // LOOP-R13A: asked every frame (SIDEBAND, the groups' stare): the answer is kept for AwayCacheSeconds of real time, and asked again at once
 // when the area, the truck or the player's place (more than AwayCacheMoveM) changes. AwayCacheFresh: the rule, pure.
 bool AwayOutdoorsNow() const;
 static constexpr double AwayCacheSeconds=.25,AwayCacheMoveM=2.;
 static bool AwayCacheFresh(double Now,double At,bool bSameArea,bool bSameDriving,double MovedM){return At>=0&&Now>=At&&Now-At<AwayCacheSeconds&&bSameArea&&bSameDriving&&MovedM<AwayCacheMoveM;}
 mutable double AwayCacheAt=-1;mutable FString AwayCacheArea;mutable FVector2D AwayCachePos=FVector2D::ZeroVector;mutable bool bAwayCacheDriving=false,bAwayCache=false;
 double ShutFor(const FJob& J) const{return NightWatch(J)&&J.bHeldLate?NightWatchHeldCloses:EveningShut(J);}
 // Tests (pure): where the player is for FieldWorkHolds, -1 the world's, 0 at SARO, 1 away 1 km off a source, 2 out at it, 3 away 3 km off.
 void TestFieldPlace(int32 Where){TestPlace=Where;}
 static bool PulseCauseSelfTest(TArray<FString>& Lines);
 // -S47PulseCauseTest: the same extra pulse with each of the three causes in one run, PASS or FAIL per cause, then the game exits
 // (S47FreeformSources.cpp; called from StepPulse). TestCause: forces the cause as -S47PulseCause does (None: not).
 void StepPulseCauseTest(double Dt);
 FS47FieldSources::ECause TestCause=FS47FieldSources::ECause::None;
 int32 PulseTestStage=-1;double PulseTestAge=0;
 // LOOP-DOSSIER-GIVES-20261113: bHere, the find was got where the player stands (its hour and place go in the tag); false for a bench's
 // (an enlargement in the darkroom). What each stage gives: the map's mark (DossierMap), the extra bearing (FS47Places::AfterRegistered
 // asks DossierExtraOpen and DossierSpendExtra), the hours on tonight's note (DossierTasks).
 bool TagEvidence(const FString& Key,S47Dossier::EKind Kind,S47Dossier::EType Type,int32 Night=0,bool bHere=true);
 bool TagPhotoClaim(const FString& ClaimId,bool bHere=true);
 bool bHoldStamp=false; // PHOTO-OWN-20261120: the dossier's stamp is not said for this tag (the shutter; not saved)
 // TRAIL-CAM-20261114: a photograph claim got elsewhere than where the player stands (the trail camera's post): its hour and place given.
 bool TagPhotoClaimAt(const FString& ClaimId,int32 Hour,const FVector2D* Where);
 // EVIDENCE-DOSSIER slice 2 (14 November): with the hour and the place given (Hour -1, Where null: not kept), as a tape played back
 // at the desk has them from where it was recorded. The file is the one the player could tie it to (FS47Dossier::Tag).
 bool TagEvidenceAt(const FString& Key,S47Dossier::EKind Kind,S47Dossier::EType Type,int32 Night,int32 Hour,const FVector2D* Where);
 // The receiver's unusual take, heard (S47AlienKinds' kind as an int, the tier of its hour as ES47Allowed): the far two's TAPE.
 void DossierHeardTake(int32 SigNight,const FString& JobId,int32 AlienKind,int32 TierCode,double Cursor);
 static int32 DossierHabitsFrom(const FS47RhythmData& Rules); // the curve's first week with danger in it
 // NEAR-CONTACT-20261117: the first night a field or site visit may come: their from_day, and not before the curve's first row with
 // danger in it (FS47Rhythm::May's first_days; day 5 as shipped).
 static int32 DossierVisitFrom(const FS47RhythmData& Rules);
 void DossierMap(FS47MapView& View) const;
 void DossierTasks(TArray<FS47Task>& Out) const;
 bool DossierExtraOpen(int32 Night) const;
 bool DossierSpendExtra(int32 Night);
 void BinderUnknowns(S47Binder::FSource& Src) const; // the files as the binder's UNKNOWNS divider has them
 void LoadDossier(const S47J::FObj& Saved);
 void SaveDossier(const S47J::FObj& Record) const;
 // EVIDENCE-DOSSIER slice 3 (14 November). At the binder in the records room (bAt: NearBinder; a test passes it): the player's own
 // name written on a file, two filed as one, one taken out again (until 08:00); the slip's words either way. DossierAct: a binder
 // line's Do ("name:2", "merge:1:3", "out:1:3"). A file FILED (named, at HABITS) is paid FiledAllowance once, under the week's cap
 // (DossierPayFiled). The habits as the player's own thoughts, once a night a file (HabitThought, by number; tonight's saved as "habitCame"): the hour
 // coming up on a night out (DossierHabitStep, every frame from S47Thoughts::Step) and the lamp raised near one (DossierHabitLamp,
 // FS47FarmSite). Dr. Ward's count is Unknowns.KindsFiled (FS47Predecessor::Count).
 bool DossierName(int32 Number,const FString& Typed,FString& Words,bool bAt);
 bool DossierFileAsOne(int32 A,int32 B,FString& Words,bool bAt);
 bool DossierTakeOut(int32 Into,int32 From,FString& Words,bool bAt);
 bool DossierAct(const FString& Do,const FString& Typed,FString& Words);
 int32 DossierPayFiled();
 void DossierHabitStep();
 bool DossierHabitLamp(S47Dossier::EKind Near);
 // REVIEW (14 Nov): the hour's habit is a quiet thought: never while the night is held, a visit is on (at the site or at SARO), the
 // carried set hears something hunting, or a light is taking someone
 static bool HabitHourMay(bool bHeld,bool bVisit,bool bHunted,bool bTaking){return !bHeld&&!bVisit&&!bHunted&&!bTaking;}
 TMap<int32,int32> HabitThought;double HabitLastCheck=-1e9;
 static constexpr int32 FiledAllowance=5;
 FString TestNameDossier();   // F10: every file named by its suggestion, as at the binder
 FString TestMergeDossier();  // F10: the first pair kept side by side filed as one, or taken out again tonight
 FString TestFillDossier(); // F10: sample evidence for three files; what it says
 // DOSSIER-23-20261122 (lane C1). The stamp the last tag was given, as it was or would have been said (not saved; the self-test reads
 // it). F10: the five after the month (J to N) each over two nights in its own file at MARKS; the files as they stand checked against
 // their own rules (FS47Dossier::Audit, with the switches' state), each line in the log; what it says.
 FString LastDossierStamp;
 FString TestFillLaterDossier();
 FString TestCheckDossier();
 static bool DossierSelfTest(TArray<FString>& Lines);
 // FIELD-SOURCES-20261114 trinn 3 (S47FieldPay.h, S47FieldSamples.h; the session's part is S47FreeformFieldEvidence.cpp).
 // EarnFieldFor: field money once a Ref (a field source's id) and Type (the kind of evidence), through EarnSide and so under the
 // week's cap; a second time pays 0 and is counted as refused. No Ref, or outside Freeform's rules: EarnSide as before. Each payment
 // and each week's end is logged with what film and fuel cost that week (FieldPay.WeekLine). Distance gives no bonus.
 FS47FieldPay FieldPay;
 // OutWhy (review): what the player is told: Paid in full, Capped (the week's cap took some or all of it), Before (that source and
 // kind were paid before: nothing, whatever the cap). PaidBeforeLine: the receipt's and the toast's words for Before.
 enum class EFieldPay : uint8 { Paid, Capped, Before };
 // ECON-R3-20261117 (foreløpig, Tom ser over tallene): TakenAt, the clock the evidence was got (-1: not known); bNearBeing: the being
 // itself was in reach (a figure in the frame). Close work (CloseWork): got while the source was live (from when it was first met to
 // its Until, or CloseWorkWindow after it when no Until is known) or near the being: CloseWorkPay outside the week's cap, once with
 // the evidence's own payment (a second of the same Ref and Type is refused before it gets here). The week's new kinds
 // (WeekKindPay): from week 2, the first delivery of each kind of source (FirstKindKey) in a week adds WeekKindPay outside the cap,
 // when the first of its kind did not pay for it; counted from FieldPay's rows, so nothing new is saved.
 static constexpr int32 CloseWorkPay=10,WeekKindPay=10;
 static constexpr double CloseWorkWindow=3600;
 static bool CloseWork(double From,double Until,double TakenAt,bool bNearBeing);
 int32 EarnFieldFor(int32 Amount,const TCHAR* Kind,const FString& Ref,const FString& Type,EFieldPay* OutWhy=nullptr,double TakenAt=-1,bool bNearBeing=false);
 int32 PayWeekKind(const FString& Ref,const FString& Type);
 static FString PaidBeforeLine(const TCHAR* What);
 // LOOP-R1-20261116 (Tom: «gameplay loop er viktigst»): what a toast says of field money paid: the sum, or that the week's allowance
 // is used up, or (Before) that it was paid before. PayRecording: a field logger's tape or a cassette with something on it, once a
 // tape (Type "logger", under the week's cap); returns the toast's words.
 static FString FieldPayLine(int32 Paid,EFieldPay Why);
 static constexpr int32 LoggerPay=6,TapePay=6;
 FString PayRecording(const FString& Ref,const TCHAR* Kind,int32 Amount);
 // LOOP-R1-20261116: NOW's row while Dr. Ward's reply on a jar read at the bench is still to come; empty with none.
 FString WardDueRow() const;
 static FString FogRefusal(); // OPS's words for a fogged frame
 static TArray<FString> FieldEvidenceWords(); // the session's own words for trinn 3 (the lint)
 bool FieldPaidFor(const FString& Ref,const FString& Type) const{return FieldPay.Has(Ref,Type);}
 // Tom's rule for photographs (decision 6): a frame still on the roll in the camera (exposed, not yet in the developing tank) when
 // the player is taken from the field is not secured: it is fogged in the light, counts for nothing at OPS, and its claim stays in
 // the dossier as seen, never on film. A frame in the tank or further, at SARO, is secured and counts as any. FogFrames marks them
 // (the count); SyncFog sets the dossier's lost photographs from the claims' prints. Saved as "fogged" (optional).
 TSet<FString> FoggedShots;
 bool PhotoFogged(const FString& ShotId) const{return FoggedShots.Contains(ShotId);}
 int32 FogFrames(const TArray<FString>& ShotIds);
 void SyncFog();
 // The roll at the taking (review): the frames still in the camera fogged, once a taking, whoever asks first (FieldEvidenceStep
 // at the lift, FS47Taken at the waking); the count for this taking either way (0: none on the roll, or not out in the field).
 int32 FogTheRoll();
 int32 LastFogCount=0;
 // Samples (decision 7): the sample kit's key ("sample"): out on the land it takes the next sample the ground here holds
 // (TakeSampleAt: road-local metres; the jar, 0 none, and the words either way); at SARO it puts the next jar on the TEST LAB bench
 // (ReadNextSample), which sends it on to Dr. Ward; her reply comes on the telex the next morning and pays once a source and a
 // kind of sample (WardReplies). Saved as "samples" (optional).
 FS47FieldSamples Samples;
 bool UseSampleKit();
 int32 TakeSampleAt(double X,double Z,FString& Words);
 FString BloodPayRef(const FString& Ref) const; // N-73 (S47Nosebleed.h): the key a nosebleed's blood is paid under (the taking's)
 int32 TakeSleeveSample(double X,double Z,FString& Words); // GEIGER-USE-20261114: the sleeve the counter read after coming to (S47GeigerSurvey.h)
 bool ReadNextSample(FString& Words);
 // The TEST LAB bench in the east wing (FS47FreeformWorld::AnalyzeJar, BenchJob "jar:<n>"): the jars carried in, the next one for
 // the holder (0: none), and the bench's reading when its run is done (once a jar; false: no such jar or read already).
 int32 JarsForBench();
 int32 NextJarForBench();
 bool ReadJar(int32 Jar,FString& Words);
 int32 WardReplies();
 // The phenomenon's entry for one field source on a dossier sheet: what came from that place and night (S47Dossier::EntryHead,
 // EntryRow). Empty when the source has nothing to show.
 FString SourceEntry(const FString& SourceId) const;
 FString SourcePlaceTitle(const FS47FieldSources::FSource& Source) const;
 // Every frame from DossierHabitStep: the sample key, the light on the roll, what film and fuel cost, Dr. Ward's replies, the week's line.
 void FieldEvidenceStep();
 void SaveFieldEvidence(const S47J::FObj& Record) const;
 void LoadFieldEvidence(const S47J::FObj& Saved);
 static bool FieldEvidenceSelfTest(TArray<FString>& Lines);
 // PLASTER-CAST-20261114 (S47PlasterCast.h; the session's part is in S47PlasterCast.cpp): plaster casts of prints and marks, saved as
 // "casts" (optional). PlasterInStock: casts' worth in the stock ("plaster"). CastRefusal: why none can be poured there now (empty:
 // it can). PourCast: poured at G, with its field source (the one there that night, or one made for it); its number, 0 and Words
 // why not. LiftCast: once set, into the field case, with its notebook line and its find filed with the source. ShelveCast: the next
 // cast brought in onto the shelf in parts storage, paid once a source and the kind "cast". StepCasts: rain or the print going
 // spoils plaster that has not set; a set cast never lifted is lost after LostAfter, a spoilt row goes with its puddle. RainIn: the
 // first rain in (From, To], -1 none.
 FS47PlasterCasts Casts;
 // GREY-TRACES-20261115 (S47GreyErrand.h): what the small grey ones left at SARO and until when, saved as "greyTraces" (optional)
 TArray<S47GreyErrand::FKeptTrace> GreyTraces;
 int32 PlasterInStock() const;
 FString CastRefusal(const S47Cast::FGround& G) const;
 int32 PourCast(const S47Cast::FGround& G,const FString& Area,double RoadX,double RoadZ,FString& Words);
 bool LiftCast(int32 N,FString& Words);
 bool ShelveCast(FString& Words);
 bool DiscardCast(FString& Words); // review: the oldest cast on a full shelf taken down and thrown out
 int32 StepCasts();
 double RainIn(double From,double To) const;
 static bool PlasterCastSelfTest(TArray<FString>& Lines);
 int32 FieldWeekLogged=0,FieldFramesSeen=-1;double FieldFuelSeen=-1,FieldEvidenceLast=-1e9;bool bFogDone=false,bSampleKey=false;
 // FIX-20261110: the station's files (S47StationFiles), a new one marks RECORDS. FIX10-10 (12 Nov): the files opened are saved
 // (stationFilesSeen, by key), so a released file stays marked until it is read, across days and Continue.
 uint32 StationFilesSeen=0;bool StationFileDue() const;
 void OpenCaseBoard(int32 Line=-1,bool bNotes=false);
 void OpenSimpleCaseBoard(int32 Line); // CASES-WARD-20261124: the board as one question and what was brought to it
 void AskOriginalRoute(); // CASES-WARD-20261124: the paper at the binder: send it up with the weekly report, or keep it here // D48-20261110: bNotes opens it with the case notes (traces, leads, records) unfolded
 bool PlanCaseTest(int32 Line,int32 Test);
 bool FocusFieldTest(int32 Line);
 bool FocusFieldCase(int32 Line);
 bool SetCaseHunch(int32 Line,int32 Cause);
 bool CaseTestWindow(int32 Line,double& Start,double& End) const;
 FString CaseWindowText(int32 Line) const;
 bool CaseWaitTarget(int32 Line,double& Target) const;
 FString WaitConsequences(double Target, bool bStation=true) const;
 bool WaitUntil(double Target);
 // A long wait that crosses two in the morning, on a night when something is due, stops between 02:05 and 03:00 and
 // something wakes the player. Once a night: the next rest goes straight through. Developer runs sleep through it
 // (their fixtures count on Rest reaching the morning) unless a test asks.
 void TestAllowWake(){bTestWake=true;}
 // N-86 (s47.body.SleepWalk), F10: the next rest at the station through 02:30 to 04:00 sleepwalks, whatever the taking and the week
 void DevSleepWalk(){bDevSleepWalk=true;}
 bool DevSleepWalkArmed() const{return bDevSleepWalk;}
 int32 LastSleepWalkNight() const{return SleepWalkNight;}
 int32 LastRousedNight() const{return RousedNight;}
 double LastWakeClock() const{return WakeClock;}
 int32 FocusedFieldCase() const { return FieldFocus; }
 FString FieldNextAction(int32 Line) const;
 // What there is to do with no job under way. Card: the same in a line the HUD's cassette card has room for (S47HudGauges::CardLine).
 FString AvailableActivities(FString* Card=nullptr) const;
 // The next branch of a worn array, on one line for the HUD; empty once it is whole, or in a save without wear. From one in the
 // morning until daylight it waits (GoalWaits): the antennas are out in the dark, and Dale wants the player in the building.
 FString StationGoalLine() const;
 // PT160 (playtest d160, 421): the NOW line of a plain array fault (no work order yet), by its kind: a fault of the new kinds says how it
 // reads (NO POWER, NO DRIVE, SKEWED) and that the part shows at the dish; only the old relay order says relay. Empty with no fault.
 FString ServiceFaultLine() const;
 static FString ServiceFaultLineOf(const FString& Dish,bool bKind,const FString& Reads);
 static constexpr double GoalWaitFrom=1*3600.,GoalWaitUntil=6*3600.;
 static bool GoalWaits(double Clock){const double T=FMath::Fmod(Clock,86400.);return T>=GoalWaitFrom&&T<GoalWaitUntil;}
 // M7-HUD-20261109: the objective as the HUD's card says it, at most S47HudGauges::CardMost characters: the place and the next thing
 // to do. Objective() stays whole for the pause menu and the notebook.
 FString HudObjective() const;
 FString HudCard() const; // TOM-1127-14: the HUD note: place and time first for a SARO screen
 // Dr. Ward's letter or her assessment waiting (FS47Predecessor::TaskLine "MAILBOX / ...", "OPS / There is a letter ...", "OPS / Dr.
 // Ward's assessment ..."): the next thing to do once the first shift is done.
 static bool LetterWaits(const FString& Line);
 // TASKS-TEN-20261113 (change 3): a line that says how things stand (SARO under review, the post's flag up, a parcel due, YOU / Tired):
 // never a row on the night's list
 static bool IsStatusLine(const FString& Line);
 // From day two the day's third card is a real evening's work: its source is not up until about half an hour before the
 // card's suggested time. Nothing else waits on it, it never expires, and OPS can wait for it. Developer runs leave it
 // open (their fixtures run all three cards in one sitting) unless a test asks.
 // LOOP-NIGHT-WATCH-20261113 (→ M1, M7): from day 2 the third card is the night watch (FS47FreeformJobs::NightWatch): its source is
 // up between 01:15 and 01:45, after midnight on its own shift day, and one not begun by 04:00 (NightWatchCloses) waits for the next
 // night. Both times are on the shift's clock (FS47FreeformJobs::ShiftClock: 08:00 to 08:00, the small hours after 24:00).
 static constexpr double EveningLead=30*60.,EveningOpens=19*3600.,EveningCloses=23.5*3600.,NightWatchCloses=28*3600.;
 // The clock of day this card's source comes up, on the shift's clock: never before seven in the evening.
 // DAY-WORK-20261124 (s47.jobs.DayWork): from day 2 the first two cards open by day, as soon as their source is up
 // (FS47FreeformJobs::DayWorkUp); the night watch, a case test and day 1 as before.
 static double EveningUp(const FJob& Job)
 {
  if(Job.bGenerated&&Job.CaseTest<0&&(Job.Day>=2||FS47FreeformJobs::DaySurvey(Job.Card))&&!NightWatch(Job))return FS47FreeformJobs::OpensAt(Job.Card); // DAY-WORK-WEEKS-20261203: day 1's surveys too
  return FMath::Max(EveningOpens,FS47FreeformJobs::ShiftClock(Job.Card.SuggestedClock)-EveningLead);
 }
 // When one not begun by then waits for the next evening (or night), on the shift's clock.
 static double EveningShut(const FJob& Job){return NightWatch(Job)?NightWatchCloses:EveningCloses;}
 static bool NightWatch(const FJob& Job){return Job.bGenerated&&Job.CaseTest<0&&FS47FreeformJobs::NightWatch(Job.Card);}
 // LOOP-NIGHT-WATCH-20261113: whether OPS may say "or rest" now: not from 19:00 until 02:30 of a shift from day 2 (the night watch
 // keeps him up into the full hours), unless he is worn out (FS47Fatigue at S47Thoughts::ExhaustedFrom). Pure.
 static bool RestSuggestedAt(double AtClock,int32 ShiftDay,bool bLive,bool bWorn);
 // LOOP-NIGHT-WATCH-20261113 (Tom 13 November: «nattevakta gå foran»): from 19:00 until 04:00 on the shift's clock, while one of the
 // night's cards from day 2 (the night watch last) is still to be done, the cards and the night watch's notice come before the station
 // goal on the next step (WorkActivities) and in the notebook (Tasks); the goal is said after them, and leads again by day.
 bool NightBeforeGoal() const;
 // A live bearing slip whose circle on the map has not been stood in yet (FS47Places::SlipRows).
 bool SlipToFollow() const;
 // FELT-WEEK1-20261114 (→ M1, M3): tonight's night watch, not yet worked (before REGISTER): its source's hour (EveningUp, the «be
 // back by» time) and its suggested time, in hours on the shift's clock (25.5 is 01:30). False on a night with none, or done.
 bool NightWatchOpen(double& UpHours,double& SuggestedHours) const;
 // TASKS-TEN-20261113 (Tom 13 November, «Godtar ti endringene»; change 2, one arbiter): the HUD's ladder (Objective, NextAction,
 // AvailableActivities, WorkActivities) is the one ordering every surface reads: the HUD card, the pause menu's TONIGHT Next, the
 // notebook's arrow and the workstations' NEXT line. Blocking now (paper on the printer, the power, a take under way, RETAIN) > a
 // window open now > a paid card that is up > the night watch or the evening's card with its time > a deadline before noon (the
 // bearing slip, a report, worth a look, what Dale asked) > free time. ObjectiveRow: which of the night's rows the step is (the
 // note marks that one), as the ladder chose it: "cards" (the cards up), "card:<id>" (a card not up yet), a task line's own words,
 // or empty (the step is no row of the list: the note writes it as the HUD has it).
 FString ObjectiveRow() const;
 // D69-20261113: whether the ladder has a step above a deadline (paper on the printer, the telex, a window open now, a paid card
 // up, a planned case test's job, the night's cards from 19:00): Dr. Ward's unread letter waits under those, with the deadlines.
 bool StepAheadOfLetter() const;
 // The field test whose dated window is open now, its step in Next. False: none.
 bool WindowOpenStep(FString& Next) const;
 // A field test made ready whose window has not opened: it waits, named with its time; it is no next step before then.
 bool FieldWindowWaits(int32 Line) const;
 // The first deadline before noon still open: a bearing slip's circle, a report, a worth-a-look, what Dale asked. Empty: none.
 FString DeadlineLine() const;
 // TASKS-TEN-20261113 (change 7): what Dale asks over the walkie (get outside and look, put it on your map, write it in the night log)
 // is kept: a row "DALE ASKED / ..." under FOLLOW-UP on the note and NOW, in his own words (no new line of his), and a line in the
 // night log as he asks; ticked off when it is done (outdoors, the map looked at, a line logged by hand), gone at 08:00. Saved with
 // the notebook's state ("notePlan"; an older save has none). DaleSaid: a line of his heard on the set (FS47FieldRadio::Message).
 struct FDaleAsk { FString Kind, Row; int32 Night=0; int32 Base=0; bool bDone=false; };
 void DaleSaid(const FString& Words);
 TArray<FString> DaleAskRows() const; // the open ones, oldest first
 const TArray<FDaleAsk>& DaleAsks() const { return DaleAskList; }
 // TASKS-TEN-20261113 (change 10): the row the player pinned on NOW ("this is what I am doing"; the notebook's PIN, the due tabs'
 // star). With a pin the ladder's step is the pinned matter's next step, after what blocks now (paper waiting, the power, a take
 // under way); CloseSoonLine is the one line beside it when something else closes within 30 minutes. A pin whose row is done or
 // shut stays inert and clears at 08:00. Saved with the notebook's state ("notePlan"). Pin again (the same key) to take it off.
 void PinRow(const FString& Key,const FString& Row);
 FString PinnedKey() const { return bPinLive?PinKey:FString(); }
 // REVIEW-20261113: whether a pinned Ward matter still stands: "matter:report-N" while week N's report is unsent (Unsent), and
 // "matter:assessment" while the predecessor's line says the station is under review (Standing); any other matter key: true. Pure.
 static bool MatterLive(const FString& Key,const TArray<int32>& Unsent,const FString& Standing);
 bool PinnedStep(FString& Full,FString& Short) const;
 FString CloseSoonLine() const;
 // The soonest of the cards waiting for the evening, and the next time it comes up; null if none is.
 const FJob* NextEveningCard(double& Up) const;
 // The rules a real game plays by. Developer fixtures keep the fixed ones unless a test asks (TestLiveRules).
 bool RulesLive() const{return bTestRules||(M&&LiveFlow());}
 void TestLiveRules(){bTestRules=true;}
 // Whose night a clock falls in: the shift day it belongs to. Bodies keep to their own start each night (S47NightRhythm.h).
 static int32 NightOf(double AtClock){return FMath::Max(1,int32(FMath::FloorToDouble((AtClock-8*3600.)/SecondsInDay))+1);}
 // D45-20261110 (D45-26): where OPS's "Wait until dusk" ends on the day of AtClock: 19:00, and on the first day 18:20, so that the
 // first dusk's light (18:30) starts in front of the player instead of half over by the time the wait is done.
 static double DuskWaitAt(double AtClock,int32 ShiftDay){return FMath::FloorToDouble(AtClock/SecondsInDay)*SecondsInDay+(ShiftDay==1?18*3600.+20*60.:19*3600.);}
 // The last night that is over: from four in the morning after it. A rest that jumps the clock to 08:00 has slept through it, and
 // whatever settles a night in the morning (S47Townsfolk, S47Visitors) settles every night up to this one, not only the night of now.
 static int32 NightsOver(double AtClock){return NightOf(AtClock+4*3600.)-1;}
 double BodyStartHour(int32 Night) const;
 bool QuietNight(int32 Night) const;
 bool TheirHoursNow(double AtClock) const;
 // DARK-OUT-20261117: the same where the player is: bAwayOutdoors (AwayOutdoorsNow) starts them as much earlier as the full tier moves out
 // there (S47NightTiers::AwayStartHour), still until six and never on a calm night; false: TheirHoursNow(AtClock).
 bool TheirHoursNow(double AtClock,bool bAwayOutdoors) const;
 // Past the night's start, calm or not: a call can come on a calm night too. Leads nowhere then.
 bool NightStarted(double AtClock) const;
 int32 TimesTaken() const{return TakenCount;}
 bool FaultDue() const;
 // Time has a price (Tom, 7 November), low enough not to rush anyone. A card pays in full on its day and the next, then less.
 // Waiting costs a little in standby. Each week the station's review takes power and fuel. Nothing here can lock the game:
 // what cannot be paid is waived (standby) or carried, capped, to the next review, and never touches the requisition.
 // M7 (Tom, 9 November): less for a card, more for a card done well. The base by how old the card is, and on top of it $2 for a card
 // registered on its day or the next, $3 for a recording that reads (CleanRecordQuality), and $1 for an anomaly carried through its
 // check (the reel deck's one listen, or an instrument's control: GAMEPLAY-LOOP-01). A good card pays $19 against the old $20; a sloppy late one $10 or less. Quality pays better than quantity.
 // ECON-R3-20261117 (foreløpig): the base $14 to $8 (and the older days in step), the bonuses as they were: a good card $13, three a night
 // about $39, so that the field, not the desk, is the way on; the desk stays a safe floor.
 // ECON-TUNE21-20261121 (forslag, venter på Tom; s47.econ.Tune21, 1 = new, 0 = the R3 numbers above): a 30-night careful desk run
 // went $62 to $964 (+$190 to $240 a week against the $0 to $150 target). The base $8 to $4 (older days $3/$2/$1): the bonuses
 // stay, so quality is what pays ($9 for a good card, $6 on time and muddy), and the station's upkeep rises (UpkeepRamp).
 static bool Tune21();
 static int32 PayAfterDaysFor(int32 Days,bool bTune){return bTune?(Days<=1?4:Days==2?3:Days==3?2:1):(Days<=1?8:Days==2?6:Days==3?4:2);}
 // LOOP-SIMPLE-20261124 (s47.econ.EvidenceLeads, 1 = new, 0 = old; Tom 24 Nov: «bedre bevis gir mer penger»): with Tune21 the card's
 // base is a dollar less ($3 on its day and the next, then $2, then $1), the field allowance is SideCapLead a week, and a photograph
 // at a field source pays by its quality (FS47FreeformDirector::ClaimReward). A desk-only week still covers its sheet; going out pays more.
 static bool EvidenceLeads();
 static int32 PayAfterDaysLead(int32 Days){return Days<=1?3:Days==2?2:1;}
 static int32 PayAfterDays(int32 Days){return EvidenceLeads()&&Tune21()?PayAfterDaysLead(Days):PayAfterDaysFor(Days,Tune21());}
 // LOOP-SIMPLE-20261124 (s47.loop.DeckDecides, 1 = new, 0 = old): the reel deck decides odd or not. An odd take is kept with its 8 s
 // reference by the station itself as it ends (no RETAIN TAKE on the receiver); MARK IN/OUT and RETAIN at the deck register it and print
 // the packet with the bearing (ConfirmOnTape, as REEL-DIRECT-20261114), so the step at OPS is not asked for either.
 static bool DeckDecides();
 // LOOP-SIMPLE-20261124 (s47.loop.AutoFile, 1 = new, 0 = old): a routine card (no anomaly, no case test, not the first shift's) keeps
 // its original by itself as the take ends (no chart to collect at the printer) and is stamped filed in the binder when OPS registers
 // it. Anomaly packets still come off the printer, with the bearing.
 static bool AutoFile();
 bool AutoFiles(const FJob& J) const;
 // LOOP-SIMPLE-20261124 (s47.econ.OneLineBill, 1 = new, 0 = old): the weekly sheet shows one upkeep line (power, fuel and stores, truck,
 // film, cassettes, re-checks) and the repairs, and no mid-week sheet. What is charged is the same to the dollar.
 static bool OneLineBill();
 // LOOP-SIMPLE-20261124: for self-tests, a console switch set for a scope and put back as it was after it (nothing without the variable).
 struct FSwitchScope{class IConsoleVariable* Cv=nullptr;int32 Was=0;uint32 WasFlags=0;FSwitchScope(const TCHAR* Name,int32 Value);~FSwitchScope();FSwitchScope(const FSwitchScope&)=delete;FSwitchScope& operator=(const FSwitchScope&)=delete;};
 struct SIGNAL47_API FEconTestHold
 {
  bool bPrevStanding=true,bPrevLeads=true,bPrevOneLine=true,bPrevTune21=true;
  explicit FEconTestHold(int32 InStanding,int32 InLeads=-1,int32 InOneLine=-1,int32 InTune21=-1);
  ~FEconTestHold();
  FEconTestHold(const FEconTestHold&)=delete;
  FEconTestHold& operator=(const FEconTestHold&)=delete;
 };
 static bool EvidenceStandingHold();
 static constexpr int32 OnTimeBonus=2,CleanBonus=3,ControlBonus=1;
 static constexpr double CleanRecordQuality=.6;
 // LOOP-CAREFUL-PAYS-20261113 (→ M3, M2): the clean bonus only for a sky fix the operator made himself (FJob::SkyBy 2: none). Hints cost nothing.
 static bool CleanBonusFor(const FJob& Job){return Job.SkyBy!=2;}
 // LOOP-CAREFUL-PAYS-20261113: marks tight round the extra ticks (9.30 to 12.60 s): covering them (MarkCoversTicks) with at most
 // TightSlack seconds to spare in all, against the 2.7 s the RETAIN check allows. 9.0 to 13.0 is tight; 8.0 to 13.5 is not.
 static constexpr double TightSlack=1.;
 static bool MarksTight(double In,double Out);
 // LOOP-ANOMALY-ANY-CARD-20261113 (→ M7): from day AnyCardFrom the take that is odd because of what is out tonight may fall on the
 // pulsar (card 2) or the third card (hydrogen drift or Virgo A, the night watch), never the pointing cross (card 1: its 12 s take can
 // end before the last extra tick, and it carries the five-point cross). The day's own carrier by the seed (OddCarrier: 1 or 2); the
 // other only once the carrier's card is past without it. At most one a night. Pure.
 static constexpr int32 AnyCardFrom=15;
 static int32 OddCarrier(int32 Seed,int32 Day);
 int32 JobPay(const FJob& Job) const;
 // DAY-PAY-20261125 (Tom 25 Nov: «Full pay, small extras»): the day's three cards pay as they always did (no split); a day survey
 // (slots 3 up, DAY-WORK-MORE) pays a flat FS47FreeformJobs::SurveyPay ($1) while in its two days, $0 once lapsed, never more, no
 // bonus; at most FS47FreeformJobs::SurveyWeekCap a week (by the card's day) from the day surveys. SurveyPaidInWeek: what the week's
 // paid surveys took (Except: that card not counted).
 static bool DaySurveyCard(const FJob& Job);
 int32 SurveyPayFor(const FJob& Job) const;
 int32 SurveyPaidInWeek(int32 Week,const FString& Except) const;
 // Whether AddDay issues a day's day surveys: the switch, in a real game (or a self-test that asks); developer fixtures keep three.
 bool DayWorkMoreLive() const{return FS47FreeformJobs::DayWorkMore()&&(bTestDayMore||LiveFlow());}
 void TestDayMore(){bTestDayMore=true;}
 // LOOP-CASH-20261123 (s47.econ.CaseTestsUnpaid, 1 = new, 0 = default: a case test paid as a routine card, as approved 13 Nov; Tom decides): a case test is the case's own work,
 // ordered from the case board on top of the night's cards. The proof of 0.9.193 paid three of them ($27) on nights 1 and 2, the early
 // nights' extra pay. What a test earns is the case: its result, the service relay the first one credits, the access a conclusion opens.
 static bool CaseTestsUnpaid();
 static FString CasePaidWords(const TCHAR* What,int32 Paid); // "Case test registered, $9 credited." or, unpaid, "... for the case; ..."
 // What of JobPay is the bonus for good work (0 to 6), and the words for it ("on time, clean recording").
 // PT160-LOOPS-20261121 (playtest d160: the Virgo A choice sat behind the third card's own OPS page, never opened before its window): the
 // choice in a line for the tonight note's card row, while the third card can still be chosen; empty otherwise (S47LoopLedger off too).
 FString ThirdCardChoice(const FJob& J) const;
 int32 JobBonus(const FJob& Job,FString* Why=nullptr,TArray<FString>* Parts=nullptr) const; // Parts: "+$2 being on time", a line each (PT160-LOOPS-20261121, the routine pay slip)
 // The first evening's training card (the tutorial's) pays the old flat $20 whatever its state: Ward's welcome.
 bool TrainingCard(const FJob& Job) const{return !TutorialJobId.IsEmpty()&&Job.Id==TutorialJobId;}
 // M7 (C's economy model): the county's power line is charged a base and a fault tariff for each antenna that is out of service.
 // CHAIN-5-20261109: it used to be a charge per antenna in service, so every repair made the sheet dearer; now every repair makes it
 // cheaper (a full array costs the base only). The tariff goes up with the weeks (UpkeepHalves, half-dollars; ECON-R3 below).
 static constexpr int32 ReviewPowerBase=10,ReviewPowerPerDish=1,ReviewFuel=15,ArrearsCap=80,LostHoursDiscount=15;
 // ECON-R3-20261117 (foreløpig): doubled from the first sheet, $2 an antenna out, $2.50 on the second and third, $3 from the fourth, so
 // that a repaired antenna pays for its relay in four to six weeks. $10 to $91 with every antenna out.
 static int32 UpkeepHalves(int32 Week){return Week<=1?4:Week<=3?5:6;}
 // ECON-TUNE21-20261121: the station's upkeep rises with the weeks whatever the array does: $25 on the first sheet, +$15 a week, at most $70
 // (week four on). It is the part of the county line a repaired antenna cannot take away, so the desk alone is a floor that thins.
 // LOOP-CASH-20261123 (s47.econ.FirstSheet40, 1 = new, 0 = default: $25 as approved 21 Nov; Tom decides): the 30-night proof of 0.9.193 kept $164 of week one
 // after its sheet against $90 in week two: the first sheet was the thinnest by far. The ramp starts at $40 (then $55, $70 from week three);
 // it still rises $15 a week to the same $70.
 static int32 UpkeepFirst();
 static int32 UpkeepRampFor(int32 Week,bool bTune){return bTune?FMath::Min(70,UpkeepFirst()+15*(FMath::Max(1,Week)-1)):0;}
 static int32 UpkeepRamp(int32 Week){return UpkeepRampFor(Week,Tune21());}
 static int32 ReviewPowerFor(int32 Week,int32 Dishes,bool bTune){return ReviewPowerBase+UpkeepRampFor(Week,bTune)+FMath::Clamp(27-Dishes,0,27)*UpkeepHalves(Week)/2;}
 static int32 ReviewPowerFor(int32 Week,int32 Dishes){return ReviewPowerFor(Week,Dishes,Tune21());} // Dishes: antennas in service (CHAIN-5-20261109)
 int32 ReviewPowerNow() const{return ReviewPowerFor(ReviewWeek+1,AvailableDishCount());}
 // M7 (Tom, 9 November): money from the field work (copies sold to the souvenir man, the documentation credit for a photograph, a tip
 // read on 1420, the sky-watch van) is worth having, and capped so that it never beats the job: SideCap a week, the rest goes unpaid.
 // CHAIN-5-20261109: in the fiction the cap is the university's field allowance, a fixed sum a week that the weekly sheet names.
 // Returns what was paid. Kind is for the log.
 // ECON-R3-20261117 (foreløpig): $35 to $60, for evidence from a source or a happening (photographs, samples, recordings, casts, the
 // night's field record). The small change of the town (a souvenir copy, a tip read on 1420) is paid outside it, OddCap a day in all
 // (EarnOdd; saved as "oddDay", "oddPaid", optional). StartCash: what a new game begins with ($120 to $60: the first buys are choices).
 static constexpr int32 SideCap=60,OddCap=3,StartCash=60;
 // LOOP-SIMPLE-20261124 (s47.econ.EvidenceLeads): the allowance is $120 a week with the switch on, SideCap ($60) with it off. SideCapNow
 // is the one every rule and line reads; a saved week's paid sum is kept up to SideCapLead.
 static constexpr int32 SideCapLead=120;
 // STANDING-20261124 (s47.econ.EvidenceStanding): with it on as well, the allowance is SideCap again ($60): the evidence pays half.
 static int32 SideCapNow(){return EvidenceLeads()&&!EvidenceStanding()?int32(SideCapLead):int32(SideCap);}
 // ---- STANDING-20261124 (s47.econ.EvidenceStanding, 1 = new, 0 = exactly as before; Tom 24 Nov: "instead of money, photos and
 // evidence give points that increase the chance of keeping SARO open", the BLEND): S47EvidenceStanding.cpp.
 //  Standing is the main reward for evidence. Each photograph registered at OPS (or at the bench or the counter) and each piece of field
 //  evidence paid from the allowance (a jar, a logger tape or recording, a plaster cast) adds marks to Dr. Ward's file by its quality: a photograph by
 //  its grade (PhotoMarks: FAINT 1, FAIR 2, CLEAR 4, CLOSE 6; no grade 2, as its pay is x1), other evidence by its offered pay at the
 //  EvidenceLeads level (RecordMarks: a quarter of it, 1 to 4). At most StandingWeekCap marks a week count; StandingPerPoint marks of
 //  the month's counted sum make one of Ward's points (FS47Predecessor::Points: in place of the photographs' and land records' part).
 //  The pay for evidence is half the EvidenceLeads level (EvidencePay; only with EvidenceLeads on), the allowance SideCap.
 //  Not with the heavy tests written for the old rules (S47CasesWard::OldRulesRun). Kept: "standing" (week: marks), only with the switch on;
 //  a save without it (older, or made with the switch at 0) is "standingOld": its photographs and land records count at least as before.
 static bool EvidenceStanding();
 static constexpr int32 StandingWeekCap=10,StandingPerPoint=5;
 static int32 EvidencePay(int32 Amount){return EvidenceStanding()&&EvidenceLeads()&&Amount>0?FMath::Max(1,(Amount+1)/2):Amount;}
 static int32 PhotoMarks(int32 Grade);
 static int32 RecordMarks(int32 Offered){return Offered<=0?0:FMath::Clamp((Offered+2)/4,1,4);}
 // Adds marks in the given week (raw; the cap is applied when they are counted). Returns the marks that counted under the week's cap.
 int32 AddStanding(int32 Week,int32 Marks);
 // Marks for evidence brought in now (this week), with the switch on; 0 marks or off: nothing. Sets LastStandingOffered/Counted.
 int32 NoteStanding(int32 Marks);
 int32 StandingMarksIn(int32 Week) const{const int32* N=StandingWeeks.Find(Week);return N?*N:0;}
 int32 StandingCounted() const; // the month's marks, each week up to StandingWeekCap
 bool StandingOld() const{return bStandingOld;}
 int32 ShotGrade(const FString& ShotId) const; // the album's grade for a frame (GradeNone: none, or no album)
 // The receipt's words for marks offered and counted ("Dr. Ward's file on the station is clearly the better for it."); empty with the
 // switch off or nothing offered. StandingNow: the last NoteStanding's.
 static FString StandingSaid(int32 Offered,int32 Counted);
 FString StandingNow() const{return StandingSaid(LastStandingOffered,LastStandingCounted);}
 void LoadStanding(const S47J::FObj& Saved);
 void SaveStanding(const S47J::FObj& Record) const;
 static bool StandingSelfTest(TArray<FString>& Lines);
 TMap<int32,int32> StandingWeeks;bool bStandingOld=false;int32 LastStandingOffered=0,LastStandingCounted=0;
 int32 EarnSide(int32 Amount,const TCHAR* Kind);
 int32 EarnOdd(int32 Amount,const TCHAR* Kind);
 int32 OddLeftToday() const{return OddDay==DayNumber?FMath::Max(0,OddCap-OddPaid):OddCap;}
 int32 OddDay=0,OddPaid=0;
 // Set by EarnFieldFor for the pay toast EarnSide makes ("+$10 close work"); not saved.
 int32 CloseTail=0;
 int32 SideLeftThisWeek() const;
 // M7 (Tom, 9 November): time is the second currency. Each card registered takes time off the night and adds to how tired you are
 // (FS47Fatigue::Desk); a third card in one evening more. What the evening's cards took is on OPS.
 static constexpr double DeskHoursPerCard=.25,DeskHoursThirdCard=.6;
 // Cards registered at OPS this night (from 08:00 to 08:00), as they were registered; not saved (a Continue starts the count again).
 int32 CardsTonight() const;
 // TASKS-TEN-20261113 (change 4): the job cards up now, counted one way on every surface (the HUD, the note, NOW, the map, OPS):
 // not filed, not dropped, no case test (that is the case's own row), its source up (not EveningGated). A card not up yet is never
 // counted: it is named with its time.
 int32 CardsUp() const;
 // M7 (Tom, 9 November): gear can break near what is out there (FS47Upgrades::StepBreakage): what it costs to put right goes on the next sheet.
 static constexpr int32 RepairCap=12; // a week's sheet at most
 void BreakGear(const FString& What,int32 Fee);
 int32 RepairsDue() const{return Repairs;}
 // T16-POWER-20261124 (S47TakenBill.h, s47.taken.RepairBill): being taken puts the light's repair on the same pot, under RepairCap, with its own
 // line on the sheet. bTruck: the truck was in the light (S47TakenBill::TruckInLight); Week: the week the taking fell in. Returns what was
 // added (0 with the switch off, the rules not live, or the week's repairs already at the cap).
 int32 TakenRepair(bool bTruck,int32 Week);
 int32 TakenRepairsDue() const{return TakenRep;}
 // PROOF-W4-20261125 (S47TakenBill::Waived, s47.taken.RepairWaive): what the nights of Week (1-based) paid, from their morning sheets, and
 // for the night whose sheet is not printed yet (the review comes at the same 08:00, before it) what it has paid so far.
 int32 WeekPaid(int32 Week) const;
 // The running costs on the weekly sheet besides power and stores (critic, 8 November; Claude's numbers, kept low): truck wear per
 // two kilometres driven, film and darkroom chemicals per print developed, and Ward's re-check of a recording nobody can read.
 static constexpr int32 WearPerTwoKm=1,WearCap=15,FilmPerPrint=2,FilmCap=10,PoorRecordFee=3,FeeCap=15;
 // M7 (Tom, 9 November): cassettes are used up in the field too: a dollar a take recorded that week (FS47Tape), at most TapeCap.
 static constexpr int32 TapePerTake=1,TapeCap=6;
 static constexpr double PoorRecordQuality=.3;
 struct FWeekCosts{int32 Wear=0,Film=0,Fee=0,Poor=0,Prints=0,Tapes=0,Tape=0,Repairs=0;double Km=0;int32 Total() const{return Wear+Film+Fee+Tape+Repairs;}};
 // For the review that falls at the end of this week (1-based): what it will charge besides power and stores.
 FWeekCosts WeekCosts(int32 Week) const;
 // The prints developed with SARO's chemicals among Shots in week Week (as WeekCosts counts them), and the wet bench's CHEMICALS line for
 // the print Id just collected: empty when the rules are off (S47LoopLedger, town lab, unknown print, a week already reviewed).
 // PT160-LOOPS-20261121: one function for the bench (FS47PhotoLab::UseWetBench) and its self-test.
 static int32 WeekPrintsIn(const TArray<FS47AlbumShot>& Shots,int32 Week);
 static FString BenchChemicals(const TArray<FS47AlbumShot>& Shots,const FString& Id,int32 ReviewDay,bool bLive);
 // LOOP-R3C-20261116: the week's truck wear for Km driven (WeekCosts uses it; the self-test measures it)
 static int32 WearFor(double Km){return FMath::IsFinite(Km)&&Km>0?FMath::Min(WearCap,int32(Km/2.)*WearPerTwoKm):0;}
 static int32 StandbyFor(double WaitSeconds){return FMath::Clamp(FMath::CeilToInt(WaitSeconds/(3*3600.)),0,4);}
 int32 StandbyPaid() const{return StandbyTotal;}
 int32 Arrears() const{return Carried;}
 int32 NextReviewDay() const{return (ReviewWeek+1)*7+1;}
 // PLAY-1127-C: the next review still ahead of today (after a time skip ReviewWeek can lag the calendar while the review loop runs)
 int32 NextFutureReviewDay() const{return FMath::Max(NextReviewDay(),((DayNumber-1)/7+1)*7+1);}
 static bool SlipTruth();
 static FString SlipNetLine(int32 Pay,int32 Standby,int32 Held);
 FString StandbyNetLine(int32 Pay) const{return SlipTruth()&&LastStandby>0&&WorldClock-LastStandbyClock<7200.?SlipNetLine(Pay,LastStandby,0):FString();}
 FString NextReviewText() const;
 void StepWeeklyReview();
 // LOOP-R8B-20261117 (the week-two critic: what went over ArrearsCap was dropped without a word): the sheet names what it wrote off,
 // and two days before a sheet (days 6, 13, ...) one toast says when what it comes to so far (as NextReviewText) is more than the
 // budget holds. Nothing in the numbers changes; once a day, not saved (a Continue may say it again).
 int32 ProjectedBill() const;
 static bool BillWarnDue(int32 Day,int32 ReviewDay,int32 Bill,int32 InHand){return Day==ReviewDay-2&&Bill>InHand;}
 static FString BillWarnText(int32 Bill,int32 InHand);
 static FString ForgivenLine(int32 Forgiven);
 // LOOP-SIMPLE-20261124 (s47.econ.OneLineBill): the weekly sheet as one upkeep line, the repairs' lines (S47TakenBill::SheetLines) and the
 // totals. Upkeep: everything charged but the repairs and what was carried. Pure.
 static FString OneLineSheet(int32 Week,int32 Upkeep,const FString& RepairLines,int32 Charges,int32 Before,int32 Paid,int32 CarriedOn,int32 Forgiven);
 static FString UpkeepLine(int32 Week); // ECON-TUNE21: "STATION UPKEEP, WEEK n: $x (...)", empty with the switch off
 bool StepBillWarning(); // true when the warning was said now
 int32 BillWarnedDay=0;
 // Being taken costs (Tom, 7 November): cards docked, windows gone by, a case of its own. Secured work, money earned, film and originals stay.
 FString TakenCosts(double SafeClock);
 void LostTimeTrace(int32 Clue);
 bool CameraLeftOut() const;
 TSharedPtr<class FS47LeftGear> Gear;
 TSharedPtr<class FS47Places> Places;
 // STRIKE-FIELD-20261116: Tafoya Flat, the lightning field (S47StrikeField.h); only with -S47StrikeField. Saved as "strike".
 TSharedPtr<class FS47StrikeField> StrikeField;
 // D48-20261110: the balloon find's model, its blinking beacon and its instrument box, and what the box brings (S47Balloon.h).
 TSharedPtr<class FS47Balloon> Balloon;
 // Where a night's event happens: one list for the whole land, the farm one place on it (S47EventPlaces.h).
 TSharedPtr<class FS47EventPlaces> EventPlaces;
 // The operator before you, Ward's review, and the keys (Tom, 7 November).
 TSharedPtr<class FS47Predecessor> Predecessor;
 // The box at the road and the post that comes to it: Ward's papers, the Ledger, the catalog and its parcels, bills (S47Mail.h).
 TSharedPtr<class FS47Mail> Mail;
 TSharedPtr<class FS47RadioTips> Tips;
 // M4: Caliche's counters (1420 AM's tips and parts, the Feed & Seed, the souvenir shop), TOWN-USE-20261108: S47TownUse.h. And the
 // temporary boxes where new buildings will stand (the trailer park, the school, the Grange hall), NEW-PLACES-20261108: S47TownSites.h.
 TSharedPtr<class FS47TownUse> TownUse;
 TSharedPtr<class FS47TownSites> TownSites;
 // Caliche's regulars, who remember, talk, and are missed when they are gone (TOWNSFOLK-20261108): S47Townsfolk.h.
 TSharedPtr<class FS47Townsfolk> Townsfolk;
 // From outside town: the old neighbor, the sky-watch van, the military after big nights (NEIGHBOR, ENTHUSIASTS, MILITARY): S47Visitors.h.
 TSharedPtr<class FS47Visitors> Visitors;
 // A night at the Sierra Motor Court, and its own dangers; not filed until back at SARO (MOTEL-SLEEP-20261108): S47MotelNight.h.
 TSharedPtr<class FS47MotelNight> MotelNight;
 TSharedPtr<class FS47TruckLamp> TruckLamp;
 // ECON-FOLLOW-20261122: the work lights on the roll bar, their switch in the cab, and what they do (S47EconFollow.h; s47.econ.FollowWorkLights).
 TSharedPtr<class FS47WorkLights> WorkLights;
 // M7 (Tom, 9 November): the truck's upgrades and the field gear that opens the night, as bought (S47Outfit.h).
 TSharedPtr<class FS47Outfit> Outfit;
 TSharedPtr<class FS47YardAlarm> YardAlarm;
 TSharedPtr<class FS47TruckCare> Care;
 TSharedPtr<class FS47TripCamera> TripCamera;
 TSharedPtr<class FS47TrailCamera> TrailCamera; // TRAIL-CAM-20261114 (S47TrailCamera.h)
 TSharedPtr<class FS47DayRound> Round;
 TSharedPtr<class FS47RoadsideCar> RoadCar;
 // What can happen out in the night (TODO NIGHT31-20261108 proposals 1 to 8), and the counter (GEIGER-20261108): S47Happenings.h.
 TSharedPtr<class FS47Happenings> Happenings;
 // WEEKLY-CASE-20261109: the week's authored case, one owner that whoever asks about danger sees (S47WeekCase.h).
 TSharedPtr<class FS47WeekCase> WeekCase;
 // WEEK3-CASE-20261117: the same case once more in week three, at the empty post in town (S47WeekCasePost.h).
 TSharedPtr<class FS47WeekCasePost> WeekPost;
 // PLAN-CHECK-3: the same case in week two, at the church in Caliche (S47WeekCaseChurch.h, s47.week.Case2).
 TSharedPtr<class FS47WeekCaseChurch> WeekChurch;
 // WEEK4-CASE-20261202: the same case in week four, on SARO's antenna field (S47WeekCaseField.h, s47.week.Case4).
 TSharedPtr<class FS47WeekCaseField> WeekField;
 // DIRECTOR-TOOL-20261109: Tom's scripted events (Content/Director/scripted) and their editor behind F10: S47ScriptPlayer.h.
 TSharedPtr<class FS47ScriptPlayer> Scripts;
 // The night's typed log at 06:00, in the notebook and on the telex to Dr. Ward (NIGHTLOG-20261108): S47NightLog.h.
 TSharedPtr<class FS47NightLog> NightLog;
 // The field recorder off the desk by the array's PC, and its cassettes (TAPE-20261108): S47Tape.h.
 TSharedPtr<class FS47Tape> Tape;
 // The old pinboard's data (CASEBOARD-20261108): no screen any more (D46-20261110); kept for the save key, the papers and AtSaro. S47PinBoard.h.
 TSharedPtr<class FS47PinBoard> PinBoard;
 // The photo lab's enlarger, by the wet bench (ENLARGE-20261108): S47Enlarger.h.
 TSharedPtr<class FS47Enlarger> Enlarger;
 // D45-20261110 (D45-17): the lab as a darkroom, its SAFELIGHT switch by the door and the one rule for bench and enlarger: S47Darkroom.h.
 TSharedPtr<class FS47Darkroom> Darkroom;
 // The weekly report to Dr. Ward, made from the night logs, what goes in the player's choice (WARD-REPORT-20261108): S47WardReport.h.
 TSharedPtr<class FS47WardReport> WardReport;
 // A point of the sky held off schedule, and what may answer from it the next night (ANSWER-20261108): S47Answer.h.
 TSharedPtr<class FS47Answer> SkyAnswer;
 // The day's weather on the world (WEATHER-20261108, S47Weather::Day is the truth the paper prints): S47WeatherLive.h.
 TSharedPtr<class FS47WeatherLive> Weather;
 // The hours awake, sleep and the coffee pot (FATIGUE-20261108): S47Fatigue.h.
 TSharedPtr<class FS47Fatigue> Fatigue;
 // STORY-OUT-20261123: the SARO room's doors, radio, wall clock, map, Dale's card, poster, jacket, mug and pot, which came from the Story
 // host's fallback before (S47SaroRoomThings.h). Its radio and jacket are saved in the case's routine, as the host's were.
 TSharedPtr<class FS47SaroRoomThings> SaroRoom;
 // STORY-OUT-20261123 (slice 5): Dale's eleven office papers, which Freeform's office opened from the Story evening's host
 // (M->Evening->Pack) before: the same papers from the same pack data, under the same ids (S47OfficePapers.h). Made with the
 // session, filled on the first paper asked for. Nothing saved.
 TSharedPtr<class FS47OfficePapers> OfficePapers;
 // Loose things in the hand, carried and thrown, and what hears them land (PHYSICS-20261108): S47Handling.h. Saved: only the mug's place and the ashtray (VISIBLE-GEAR-20261114).
 TSharedPtr<class FS47Handling> Handling;
 // The cot at SARO, the same rest as OPS (SARO-COT): S47SaroCot.h.
 TSharedPtr<class FS47SaroCot> Cot;
 // N1110 (HORROR-IDEAS-20261106-10 point 6): hiding under the control-room desk or the archive table (S47Hide.h). Nothing saved.
 TSharedPtr<class FS47Hide> Hide;
 // N1110 (N1110-1, N1110-2): how much the player has been bothering them, and what comes of it (S47Attention.h). Saved "attention".
 TSharedPtr<class FS47Attention> Attention;
 // N1110 (N1110-6): the door loop at SARO, the visit's other shape (S47DoorLoop.h). Nothing saved.
 TSharedPtr<class FS47DoorLoop> DoorLoop;
 // SARO-KNOWS-20261114: the traces that somebody above the station knows more than it says (S47SaroKnows.h). Saved "saroKnows".
 TSharedPtr<class FS47SaroKnows> SaroKnows;
 // A fault is drawn for today and has not yet come: what a round can still catch.
 bool FaultDueLater() const;
 int32 RecordsOnDay(int32 OnDay) const;
 // What the station has got hold of (FS47Openings). Saved by name; an older save has none.
 bool HasKit(const FString& Id) const{return Kit.Contains(Id);}
 // Empty when it is on offer; otherwise, what it is waiting for.
 FString KitWaits(const FString& Id) const;
 // What it costs now: an assessment on THE LOST HOURS takes something off the magnetometer.
 int32 KitPrice(const FString& Id) const;
 // A place found out on the land, or marks at a site kept as a record: the first field work away from the station.
 bool FieldRecordKept() const;
 // CHAIN-2-20261109: one record's key is of that kind: a place, marks, what the night left out there, a field time set against the array.
 static bool FieldRecordKey(const FString& Key);
 // N1110 (pace, critic 2): a lesson learned in the field (the stare rule, the still rule held, the still rule broken): its record, once, pays
 // FieldRecordPay like any field record, through the field allowance (EarnSide). Not a field record for what it unlocks.
 static bool LessonRecordKey(const FString& Key){return Key==TEXT("attention_rule")||Key==TEXT("rule-still-held")||Key==TEXT("rule-pale-broken");}
 // Kinds of record the night's events have left (FS47Happenings::IsNightFinding), from that day on: for Ward and the assessment.
 int32 NightRecordKinds(int32 FromDay=0) const;
 bool BuyKit(const FString& Id);
 // Gear that came by post, already paid for (FS47Mail): the station has it now. False: no such gear, or it has it already.
 bool ReceiveKit(const FString& Id);
 // CAMERA-UPGRADES-20261116: kit sold over a counter in Caliche (FS47Openings::InTown: the flash at the film counter), paid for and
 // in hand at once. False: not such kit, already in hand, or not the money (Feedback says).
 bool BuyKitAtCounter(const FString& Id);
 // The flash armed on the camera (S47CameraKit::ToggleFlash); saved as the optional "camFlash" (an older save: off).
 bool bFlashArmed=false;
 void TestGiveKit(const FString& Id){Kit.Add(Id);}
 void TestTakeKit(const FString& Id){Kit.Remove(Id);}
 // Sleeping away from the station. At a motel nothing wakes you; on a cot out on the land whatever comes by does.
 enum class ERest:uint8{Station,Motel,Field};
 static constexpr int32 MotelRoom=8;
 // A room tonight: MotelRoom, or less with the Ledger's coupon clipped (FS47Mail).
 int32 MotelPrice() const;
 // bPaid: the room was paid for already tonight (back to sleep after the night woke you): nothing is charged again.
 bool RestAt(double Target,ERest Where,bool bPaid=false);
 ERest LastRest() const{return RestPlace;}
 float SiteVisitChance() const;
 void TestEveningGate(){bTestEvening=true;}
 static constexpr double SecondsInDay=86400.;
 double DayThreeReferenceOpens() const; // Absolute time. Zero when no paired check is on offer.
 bool CanStartDayThreeReference() const;
 const FJob* DayThreeReference(bool bNight=false) const;
 bool StartReferenceCheck();
 // The optional reference check's job (StartReferenceCheck): free, so it is not paid observing work (FS47Predecessor::Count).
 static bool ReferenceCheck(const FJob& Job){return Job.Id.Contains(TEXT("-REFERENCE-"));}
 // bByPieces (CASES-WARD-20261124): closed because enough pieces were brought in (FS47FreeformCases::ConcludeByPieces); Cause unused.
 bool ConcludeCase(int32 Line,int32 Cause,bool bByPieces=false);
 // ---- CASES-WARD-20261124 (S47CasesWard.cpp): the case engine made simple, the board shut in week one, the originals' choice ----
 // s47.loop.SimpleCases: a case is one open question; each fitting piece brought in (a recording, a photograph, a field record, a
 // sample) ticks it on with one plain line, and PiecesNeeded close it. No explanations to pick, no control tests.
 static bool SimpleCasesOn();
 // s47.loop.CasesFromWeek2: the case board is shut in week one (nights 1 to 7), and the instrument comparisons on the job cards wait too.
 static bool CasesFromWeek2On();
 bool CasesHeld() const;
 bool ControlStepsHeld(int32 JobDay) const;
 FString CaseBoardOpensLine() const;
 mutable TSet<int64> CaseNotedDay;
 mutable TMap<FString,double> CaseNotedAt; // PLAY-1127-B (5): the same "Noted" words and the WorldClock they were said at (not saved)
 // Whether a "Noted for the case board" line for this case may be said now: once per case and night, and the same words not twice within 10 minutes.
 bool NoteCaseOnce(int32 Line,const FString& Text) const; // PLAY-1127-B (5): (case line, day) pairs whose "Noted for the case board" line has been shown (not saved)
 // The question's line of news when a case opens (Old: what it said before); in week one the board is shut, so it says that.
 FString CaseNewsLine(int32 Line,const FString& Old) const;
 int32 CasePieces(int32 Line) const{return Cases.PieceCount(Line);}
 // One piece of evidence for a question (a finding, an observation, a registered take). Nothing unless the simple cases are on and
 // the question is open; a duplicate is nothing. In week one (CasesHeld) it is kept, noted, and counted when the board opens on day 8.
 // Closes the question at PiecesNeeded. Pieces are keyed by night (PieceKey): the same kind again on another night is a further piece.
 // Grade (CASE-HONEST-20261203): a photograph's grade (S47PhotoLoop, -1 none); with s47.case.Honest a CLEAR or CLOSE frame weighs two.
 bool BringPiece(int32 Line,const FString& Id,const FString& Said,bool bLand,int32 Grade=-1);
 // CASE-HONEST-20261203 (s47.case.Honest, S47CasesWard.h): BringPiece once it is known whether the piece is from the Hive's act
 // (PieceFromHive); such a piece is kept without a word, holds the land's cause at "not accounted for" and the question for the filing.
 bool BringPieceFrom(int32 Line,const FString& Id,const FString& Said,bool bLand,int32 Grade,bool bFromHive);
 bool PieceFromHive(int32 Line,const FString& Id) const; // never in a session without the game (the self tests' own)
 bool HonestWaits(int32 Line) const; // an open question that waits for the player's filing, not for more pieces
 // Dr. Ward's Monday words on the field reports filed before Today and not yet answered; each answered once, an agreeing one adding
 // S47CaseHonest::AgreeMarks to its week inside StandingWeekCap. Empty with none, or with the switch at 0.
 FString HonestWardLine(int32 Today);
 static bool CaseHonestSelfTest(TArray<FString>& Lines);
 // review 24 Nov: a finding's key and night as a piece ("time_disagreement" on day 9 and "time_disagreement.day9" are one piece).
 static FString PieceKey(const FString& Id,int32 Day);
 // The key a finding of this kind is kept under: Base the first time, Base.dayN after (as the director keys its repeats).
 FString RepeatKey(const FString& Base) const;
 // An older save (before the pieces) counts the traces it already kept as pieces brought: their lines and the land's (Begin).
 void FillOlderPieces();
 // The one plain line a finding gives as a piece: its kind and its first sentence.
 FString PieceLine(const FString& Id,const FString& Text) const;
 // bWhereNow: also by where the player stands now (not for a piece read from an older save)
 bool PieceFromLand(int32 Line,const FString& Id,bool bWhereNow=true) const;
 // s47.ward.OriginalsEarly: once ROUTING 7's telex of week three is in, an original filed at the binder asks: send it up, or keep it.
 bool OriginalChoiceLive() const;
 bool OriginalAsks(const FJob& J) const;
 // The packet is an original that matches no known source: an odd take, not an instrument fault (a clock, a duplicate print, an
 // off-source response explained at the rack) and not a case test. Only such a packet is asked about.
 static bool OriginalKind(const FJob& J);
 static FString OriginalAskText(const FString& Id); // the binder's question (STANDING-20261124: a kept one is never seen by Dr. Ward)
 // ---- AGENDA-W3W4-20261125 (S47AgendaOriginals.cpp, S47AlienAgenda.h): the originals kept here, sought in weeks three and four ----
 static bool AgendaKeptKind(const FJob& J); // kept at the station and not gone (in its sleeve or out of it)
 int32 AgendaKept() const;
 // A hand at the binder: one kept original in its sleeve out of it (the seed's pick) on Night; its id, empty for none.
 FString AgendaPullOne(int32 Night);
 // Every one out of its sleeve that S47AlienAgenda::CollectDue lets go is gone on Night; how many.
 int32 AgendaCollect(int32 Night,double NightHour,bool bOccasion);
 // Opening the binder at the binder: every one out of its sleeve back in it; their ids.
 TArray<FString> AgendaPutBack();
 // The binder's words after the result: " / OUT OF ITS SLEEVE", " / SLEEVE EMPTY", or empty.
 static FString AgendaSleeveWords(const FJob& J);
 // ORIGINALS-BACK-20261125: every one gone that S47AlienAgenda::ReturnDue lets come back is back on Night (on the floor by the binder); how many.
 int32 AgendaReturn(int32 Night,double NightHour);
 // Gone from the station now (GoneNight set and its return not yet due by this game's clock): FS47Predecessor's tally does not count it.
 bool AgendaAway(const FJob& J) const;
 void StepAgendaOriginals(double Dt);
 static bool AgendaOriginalsSelfTest(TArray<FString>& Lines);
 // CROSSTALK-20261125 (S47Crosstalk.h, S47Crosstalk.cpp; s47.signal.Crosstalk with s47.alien.Hive): the hive's emissions at the receiver.
 // StepCrosstalk: each step (the acts' places for the hive, what is on the air, the catch on the TUNE page, followed, ignored).
 // CrosstalkEar: the monitor's frame, its key as far as the band reaches it (beside the neighbour's). CrosstalkTune: the search layer's
 // closeness to it on TUNE (false: nothing to tune to). CrosstalkTarget: the road-local place a caught one points at (false: none).
 void StepCrosstalk(double Dt);
 void CrosstalkEar(double AudioFrom,double AudioTo,float Gain);
 bool CrosstalkTune(double& OutCloseness,bool& bOutLocked) const;
 // NUMBERS-STATION-20261203: every CROSSTALK carrier on the air now for Card, MHz, into Out (at most Max); how many
 int32 CrosstalkCarriersAt(const FS47Profile& Card,double* Out,int32 Max) const;
 bool CrosstalkTarget(const FS47HiveEmission& E,FVector2D& Out,FString& OutTarget) const;
 // TENSION-20261127 slice 2 (s47.tension.Promises): whether a circled CROSSTALK act (a night happening) is held for the player: its
 // circle's window open and the player not yet come into it, and not yet half an hour from the act's own end (OwnEndH, night hours,
 // under 0 none known: S47Tension::HoldReleased). FS47Happenings::MayStart asks it.
 bool CrosstalkHolds(const FString& Id,double OwnEndH) const;
 // HIVE-PLACES-20261201 (S47Crosstalk.h; s47.hive.RealPlaces, s47.hive.JobLeak). CrosstalkActPlace: where an act of Night's plan really
 // happens (a scenario's place; with RealPlaces a happening's own place, or a land act's one place of the land), road-local; false with
 // bOutNoPlace when it has no one place (no bearing), false alone when it goes as before. CrosstalkLeakFor: the act the night's extra pulse
 // leaks, its slot and place (false: no leak tonight). CrosstalkLeakTracked: the leak's bearing given, the act's place marked as a caught
 // CROSSTALK's (its record, the weekly cap, the promise); nothing for a source that is not a leak.
 bool CrosstalkActPlace(FName Act,int32 Night,FString& OutPlace,double& OutX,double& OutZ,bool& bOutNoPlace) const;
 bool CrosstalkLeakFor(int32 Night,FName& OutAct,int32& OutSlot,FString& OutPlace,double& OutX,double& OutZ) const;
 void CrosstalkLeakTracked(const FString& SourceId);
 // HOOK-WAITS-20261203 (S47Crosstalk.h, s47.hive.HookWaits): tonight's lure as the rest of the night sees it, when it was caught or
 // circled wide uncaught: its hook act (None: none), the event place it points at (empty: a point on the land only), whether caught at
 // the receiver, and whether it still waits for the player (its window open, not yet followed). False: none, or the switch off.
 // bOutEngaged (optional): the hook has met the player: shown tonight, or the player arrived in the lure's circle, or followed out.
 bool CrosstalkLureTonight(int32 Night,FName& OutHook,FString& OutPlace,bool& bOutCaught,bool& bOutOpen,bool* bOutEngaged=nullptr) const;
 // ... and whether its hook act came tonight: shown (not saved), or what a Continue keeps (the happening's LastDays, the night's light act).
 bool CrosstalkHookCame(FName Hook,int32 Night) const;
 // The route the next FilePacket takes (1 send up, 2 keep); reset after it. 0: as before.
 int32 RouteNext=0;bool bRouteAskDue=false;
 // AGENDA-W3W4-20261125 (not saved: the jobs carry their own state): the visits and sabotages seen (-1 not yet read), the last night
 // a hand took one out, the cue on entering the station said, the next try, the clock last stepped.
 int32 AgSeenVisits=-1,AgSeenSabs=-1,AgPullNight=0;bool bAgCue=false;double AgTryT=0,AgLastClock=-1;
 static bool CasesWardSelfTest(TArray<FString>& Lines);
 // Critic round 5: the line has something behind it as Dr. Ward counts it (FS47FreeformCases::Supported, with the traces kept):
 // FS47Predecessor::Count and the case board's warning before a filing go by the same sum.
 bool CaseSupported(int32 Line) const;
 // CHAIN-2-20261109: carried through (CaseSupported) with something brought in from out there: OUT ON THE LAND itself, a control done
 // in the field, a lead that is a field record, or a mystery's place away from the station looked at. Ward wants one (Decide).
 bool CaseFromField(int32 Line) const;
 FString TonightPlan() const;
 // CASES-OPS-20261109 (Docs/Research/Gameplay/SAKER_OPS_2026-11-09.md): where an open case stands and its next step, worked out from
 // the case file and the work list as they are (nothing saved). The OPS banner and the HUD (Objective), the task list
 // (Tasks), TONIGHT'S PLAN and the pause menu's note, the notebook's Now and the case board's star (CaseAwaitingChoice) all read it.
 // CHOOSE_TEST: a test (or control) can be planned; for a mystery, or a filing. RUN_PLAN: the planned test can be run now.
 // CONCLUDE: a trial case with one explanation left. FILE: a mystery with one
 // left, its trail cold or no control to be had. AWAIT_REPLY: filed, the morning's reply not in, or in on the telex and not torn off
 // yet (TELEX-20261109). CLOSED: nothing (or not open; the interval case opens when its comparison is registered at OPS).
 // (Tom, 13 November: WAIT_WINDOW, the repeat test's wait for its dated window, went with the repeat test.)
 // CASES-WARD-20261124 (s47.loop.SimpleCases): GATHER, the question is open and waits for the next piece of evidence brought in;
 // nothing to choose on the board (never a star, never an action).
 enum class ECaseStep : uint8 { Closed, ChooseTest, RunPlan, Conclude, File, AwaitReply, Gather };
 struct FCaseStep
 {
  ECaseStep Step=ECaseStep::Closed;
  FString Next; // the whole step, as the objective says it: "OPS / CASE BOARD: REGISTER THE SUPPORTED CONCLUSION FOR ..."
  FString Card; // the HUD's card when the case is the objective: "CASE BOARD // ..."
  FString Short;// the HUD card's second line: "THE SAME MINUTE: REPLY DUE 08:00."
  FString Task; // the task list's line: "CASE / THE SAME MINUTE: file your assessment on the OPS case board"; empty: not a task
 };
 FCaseStep CaseStep(int32 Line) const;
 FCaseStep GatherStep(int32 Line) const; // CASES-WARD-20261124: an open question under s47.loop.SimpleCases
 void SettlePieces(int32 Line); // CASES-WARD-20261124: closes the question once enough is in (BringPiece, Step)
 // The open case whose step is most pressing: CONCLUDE, RUN_PLAN, FILE, CHOOSE_TEST, then (bActionOnly false) AWAIT_REPLY; the
 // lower line first among equals. -1: none.
 int32 UrgentCase(bool bActionOnly=false) const;
 // (TASKS-TEN-20261113, change 5: the HUD card's second line for a case, HudCaseLine, is gone: one line, from one arbiter)
 // A case record kept (FS47FreeformCases::IsCaseRecord) as one line under the night log's WORK: "THE REPEATED INTERVAL:
 // off-source pointing registered; rules out Follows the sky source." Empty for any other finding.
 FString CaseRecordLine(const FString& Key) const;
 const FS47FreeformCases& CaseFile() const { return Cases; }
 // CASES-OPS-20261109, step 4 (Docs/Research/Gameplay/SAKER_OPS_2026-11-09.md): the case sheet as OPS / CASE BOARD heads it and the
 // printed result sheet repeats it. NEXT from CaseStep ("NEXT > CONCLUDE: INSTRUMENT ARTEFACT"); the kind ("TRIAL CASE", "ASSESSMENT");
 // how it closes; what closing it brings, before the choice ("ON CLOSE: ..."); where it came from with the original's own clock; and
 // each explanation's standing ("STILL POSSIBLE", "RULED OUT D03"). Worked out from the case file as it is; nothing saved.
 FString CaseNextLine(int32 Line) const;
 static FString CaseKind(int32 Line);
 static FString CaseClosesWhen(int32 Line);
 FString CaseOnClose(int32 Line) const;
 FString CaseSource(int32 Line) const;
 FString CaseStanding(int32 Line,int32 Cause) const;
 // The block of lines at the head of the sheet: kind, closes when, on close, source, then A/B/C with their standing.
 FString CaseSheetHead(int32 Line,int32 MarkTest=-1) const; // MarkTest: the result whose fallen explanations say "<< THIS RESULT"
 // The result sheet (step 4): each test result registered (a case job at OPS, or a field test reported) is printed on the OPS printer,
 // stamped RULED OUT / Dnn or STILL POSSIBLE, after any job's paper. Collected at the printer like an original; it opens as a paper,
 // goes in the documents, and the next visit to OPS opens CASE BOARD on that case. Saved while waiting (an older save has none).
 struct FResultSheet { int32 Line=-1,Test=-1,Day=0; double Feed=0; FString Job,Stamp,Page; };
 const TArray<FResultSheet>& ResultSheets() const { return CaseSheets; }
 // LOOP-1-20261109: a bearing slip (FS47Places::AfterRegistered) waits in the same queue as a sheet of no case: Line and Test -1, Job
 // its document's id. Printed after any job's paper and collected at the printer the same way; saved while waiting. False: the
 // printer already holds as many papers as it takes, and the bearing is on the map without it.
 static bool IsBearingSlip(const FResultSheet& Sh){return Sh.Line<0&&Sh.Test<0&&Sh.Job.StartsWith(TEXT("freeform-bearing-"));}
 bool QueueBearingSlip(int32 Day,const FString& Line,const FString& Note,bool bAgain=false); // bAgain: a second slip that night (LOOP-DOSSIER-GIVES-20261113, MARKS), a paper of its own
 // -1: no result sheet waiting; otherwise its paper fraction 0..1 (it feeds only while no job's paper is waiting).
 double SheetProgress() const;
 // TELEX-20261109 (Tom, 9 November, DECISIONS "Saker og OPS"): the telex in the control room is paper. What comes back to SARO, a
 // filed case's morning reply, Dr. Ward's office on a weekly report (and her query about one) or the receipt for a night log she has
 // initialed, prints there with its motor and type bars while the paper grows out of the top (S47FreeformTelex.cpp). The player tears
 // it off at the machine (E, "Tear off the telex"); only then is it a document in the notebook and a paper IN THE TRAY at OPS. What
 // SARO sends still goes from OPS. The sheets on the machine and the tray are saved ("telex"); an older save has none.
 struct FTelexSheet { FString DocId,Title,Stamp,Page; int32 Day=0; double Feed=0; };
 static constexpr double TelexSeconds=8.;
 // A sheet for the telex. False when that paper is already on the machine or the machine holds MostTelex (the caller files it as
 // before, so that nothing is lost).
 bool QueueTelex(const FString& DocId,const FString& Title,const FString& Stamp,const FString& Page);
 bool OnTelex(const FString& DocId) const; // printing or printed, not torn off yet
 bool InTelexTray(const FString& DocId) const;
 bool TelexReady() const;                   // the first sheet has printed and can be torn off
 int32 TelexWaiting() const { return TelexSheets.Num(); }
 const TArray<FTelexSheet>& TelexQueue() const { return TelexSheets; }
 const TArray<FTelexSheet>& TelexTray() const { return TelexTorn; }
 // Tears off the first printed sheet: its document goes in the notebook (and opens), the paper in the OPS tray. Out: that document.
 bool TearOffTelex(FS47Doc* Out=nullptr);
 // What the machine says: "TELEX: A reply is waiting" (printed), "TELEX: printing" (not yet), empty with nothing on it.
 FString TelexLine() const;
 static constexpr int32 MostTelex=8,MostTray=6;
 static constexpr int32 CaseBoardRecords=12; // LOOP-WHOLE-20261109: field records shown on a case board; the rest are counted
 // LOOP-3-20261109 (HELHETLIG_LOKKE step 3): what comes back from the field comes home as a question. The array keeps its own log of
 // what it caught off schedule, minute by minute (ArrayLog: a landing, whether anyone saw it, a burst off the main beam, the big
 // night's turn, an answer on the monitor channel). A time from the field (a developed photograph from a night out there, a trip
 // camera frame, the loan field logger's loudest minute) is set against it when the player is back at SARO (FS47PinBoard::AtSaro,
 // the session's Step, no button of its own): "SAME MINUTE ON ARRAY: YES/NO" on the telex, and a field record of OUT ON THE LAND. YES
 // strikes Animals and weather there (FS47FreeformCases::RuleOutWind); NO strikes nothing. Asked once a record. Saved under
 // "minutes"; an older save has none and its log is read again from the array's own records (the "At 02:14" in them).
 struct FArrayMark{double From=0,To=0;FString Kind;};
 static constexpr int32 MostArrayMarks=48,MostNightClocks=64,MostAsked=1024,MostAskedAtOnce=3,FieldRecordPay=8;
 static constexpr double SameSlack=60,NightPhotoNear=30*60;
 // The array caught something from From to To (game clock). Kept newest last, at most MostArrayMarks.
 void NoteArrayMinute(double From,double To,const FString& Kind);
 const TArray<FArrayMark>& ArrayLog() const{return ArrayMarks;}
 // Pure: whether the log has something within a minute of Clock.
 static bool SameMinute(const TArray<FArrayMark>& Marks,double Clock);
 // Pure: the first "At 02:14" or " at 02:14" in a record, as seconds into the day; false when it has none.
 static bool ClockIn(const FString& Text,int32& OutSeconds);
 // The night record a photograph taken at ShotClock belongs to (kept within half an hour of it, at night), or empty.
 FString NightPhotoFrom(double ShotClock) const;
 // TOM-PHOTOCLAIM-20261117 (Tom: OPS paid "From the night's record: animals flee" for a frame of Saucer Rock). What OPS pays for: the
 // night record near the frame's clock whose subject is in the frame itself (Targets: FS47FreeformDirector::TagPhoto keeps each drawn
 // prop of the night's happenings in the frame, legible and in the clear, as NightTarget + its kind). A record that leaves nothing to
 // see (the animals have gone, the dogs went quiet) is claimed by no photograph. Empty: none.
 FString NightPhotoShows(double ShotClock,const TArray<TPair<FString,FVector2D>>& Targets) const;
 static constexpr const TCHAR* NightTarget=TEXT("freeform-night:");
 // On every frame TagPhoto has read for it. A frame without it (an older save's) keeps the clock rule (NightPhotoFrom), so a print
 // already on the roll still pays once. LightSeenM: how far a lit lamp is made out on the print by its glow.
 static constexpr const TCHAR* NightReadTarget=TEXT("freeform-read");
 static constexpr double LightSeenM=90;
 // Pure: whether one of the drawn things of the record's happening (by its kind, FS47Happenings::NightFindingKind) is in Targets.
 static bool NightSubjectShown(const FString& RecordId,const TArray<TPair<FString,FVector2D>>& Targets);
 // Sets a field time against the array's log once (RecordId: the photograph, the tape): the telex, the record, the case. True when
 // it was asked now.
 bool AskSameMinute(const FString& RecordId,double Clock,const FString& What);
 // Asked already: its YES or NO record is kept for good (Findings, saved), or it is in Asked (a record primed from an older save, which
 // has none). The records are the mark, so trimming Asked never makes a record due again.
 bool AskedSameMinute(const FString& RecordId) const;
 // At SARO (asked from Step once a second, D46-20261110): every developed photograph from a night out there, trip camera frame and retrieved logger tape not
 // asked yet, the newest first, at most MostAskedAtOnce at a time. The number asked.
 int32 AskWhatCameBack();
 // FIX10-9 (→ M3, "mer å merke for den som blir inne"): what the player logged by hand in the notebook in a night's dark hours
 // (FS47NightLog::LogOwn, EVENTS) is a time too. Once that night is over (06:00) and the player is at SARO, OPS sets one of them against
 // the array's log, the same question and the same telex as a photograph's: the first in the same minute as something the array
 // caught, otherwise the night's first. Asked once a night ("own-N"), only for the night just over: a held night's notes, or an older
 // save's, are never asked all at once. Pure: the index into Clocks, -1 none.
 static int32 OwnNoteFor(const TArray<double>& Clocks,const TArray<FArrayMark>& Marks,int32 Night);
 static FString OwnNoteId(int32 Night){return FString::Printf(TEXT("own-%d"),Night);}
 static constexpr const TCHAR* OwnNoteWhat=TEXT("your own note in the notebook");
 double MinuteLook=0; // D46-20261110: seconds since AskWhatCameBack was last tried at SARO
 // OPS (FS47FreeformDirector::RegisterFieldRecord): a developed photograph from one of the night's happenings out there is a field
 // record the station pays for once, as field money under the week's cap (EarnSide, FieldRecordPay). -1: refused (not developed, not
 // from a night out there, already registered); otherwise what was paid (0 when the week's field money is used up).
 // (TOM-PHOTOCLAIM-20261117: Targets, the frame's own: a night's frame pays only with its record's subject in it, NightPhotoShows)
 int32 RegisterNightPhoto(const FString& ShotId,double ShotClock,bool bDeveloped,const FString& Title,const TArray<TPair<FString,FVector2D>>& Targets);
 // PHOTO-LOOP-20261122 (s47.photo.Coherence; review of 22 Nov): a known landmark in a night's field record (S47PhotoLoop::LandmarkIn)
 // pays CoherencePay outside the allowance once a night record (NightPhotoShows), with the first of its frames registered with one in
 // it. A later frame of the same record is a field record as before, without it: OutMark is set and 0 is paid (the slip and the
 // receipt say it went with the first print). Called for a frame RegisterNightPhoto took. OutMark empty: no landmark, a trip camera's
 // frame, no record or the setting off. CoherencePaid keeps the records paid, newest last, only those still among NightClocks; saved
 // under "minutes" as "coherence" (optional: an older save has none, and a record's next frame with a landmark pays it once).
 int32 PayNightCoherence(double ShotClock,const FString& Title,const TArray<TPair<FString,FVector2D>>& Targets,FString& OutMark);
 // CHAIN-2-20261109: taken and registered on the night of tonight's lead (FS47Happenings::Lead: the night the card ran off and the slip
 // pointed out there), it pays the same-night rate, still under the week's cap. The receipt says so (SameNightMark).
 static constexpr int32 SameNightPay=4;
 static constexpr const TCHAR* SameNightMark=TEXT("Same-night rate");
 bool NightPhotoRegistered(const FString& ShotId) const{return HasFinding(TEXT("field-registration.")+ShotId);}
 // CLOSE-ENCOUNTERS-20261118 (S47CloseEncounter.h, S47CloseEncounter.cpp): CE-5, the player answering them, once a night from night 5
 // and 22:00. SendBackTake: the retained unusual take on the reel deck sent back out on the calibration line (the deck's SEND BACK key).
 // AnswerLights: the flashlight flashed Flashes times at lights hanging over Place (FS47Happenings::StepSignal); true: they flash it back.
 // Either way their attention rises (ReplyAttention) and tonight is open to a taking (Provoked); the first try in a game brings Dale's
 // word against it. An answer is a night record (ReplyKey, LightsKey), paid once here under the week's cap; a silence a notebook line.
 // ReplyWhy: why SEND BACK is not lit now (empty: it may go).
 FString ReplyWhy() const;
 bool SendBackTake();
 // SCEN-CE5-20261121: bSure, the one who shines always flashes it back (scenario H); the gates, the pay and Dale's word as ever.
 bool AnswerLights(int32 Flashes,const FString& Place,bool bSure=false);
 // WALKIE-CE5-20261118 (Tom: «Kanal 3: 5. grad også svarer»): the walkie keyed Keys times on channel 3 (FS47FieldRadio's pattern).
 // bLights: their lights are seen hanging over Place now (FS47Happenings::LightsSignal). With the lights and tonight's try unused:
 // the same gates, attention and Dale's word as AnswerLights, its own seeded chance (WalkieAnswers): Answer or Silence. Within
 // SendBackWindow of a SEND BACK the calibration line answered: Echo, the same CE-5 heard again (no record, no pay, no attention).
 // NotNow: none of these (the set's ordinary reply).
 enum class EWalkieBack : uint8 { NotNow, Silence, Answer, Echo };
 EWalkieBack AnswerWalkie(int32 Keys,const FString& Place,bool bLights);
 // The set listens for a pattern on channel 3: the lights are seen, or a SEND BACK went out within SendBackWindow.
 bool WalkieListens(bool bLights) const;
 bool TriedReplyTonight() const;
 bool Provoked() const;
 static bool CloseEncounterSelfTest(TArray<FString>& Lines);
 static bool MinuteSelfTest(TArray<FString>& Lines);
 // N1110 CASEBOARD-20261108: one line of the case board's trace book: day, time (none if Clock<0), place (may be empty), kind, text.
 static FString TraceBookLine(int32 Day,double Clock,const FString& Place,const TCHAR* Kind,const FString& Text);
 // Field-work case tests (FS47FreeformCases::ECondition::FieldWork) are carried out in the world.
 // The world asks which test is planned and what the hidden cause makes it show, enacts that
 // physically, then reports what the player actually secured. -1 when no field test is planned.
 int32 PlannedFieldTest(int32 Line) const;
 bool CancelFieldTest(int32 Line);
 bool CancelCaseJob(int32 Line); // a planned receiver test, before it records (CASETEST-20261109: also once pointed, or spoiled)
 bool FieldTestExpectsPresent(int32 Line,int32 Test) const;
 bool ReportFieldTest(int32 Line,int32 Test,bool bValid,bool bPresent,const FString& Evidence);
 // LOOP-WHOLE-20261109, step 2: OUT ON THE LAND's controls are the kit the player has. What a planned one still needs (empty: it can
 // be planned): the trip camera built, the magnetometer bought (the field logger's loan is the test's own access).
 FString LandTestNeeds(int32 Line,int32 Test) const;
 void OpenServiceGuide();
 // PLAY2-REPAIR-20261124 (Tom, 0.9.201: "the one you choose to repair could come up on the player's todo list"; "SHOW ON ARRAY PC has
 // no function"). s47.loop.RepairRow 1 (0: as before): a repair chosen (a down dish picked on the ARRAY PC's grid or its MAINTENANCE
 // list, MAKE THIS NEXT, the alarm acknowledged, or OPS's SHOW ON ARRAY PC) is the pinned row "repair:<id>" (Id "relay" for the dish's
 // own fault, else a branch's id): one line on the note, NOW and the HUD, "S-05 / REPAIR: ...", the part and where it comes from, the
 // dish's place and the one next step; kept until the dish or branch is back in service (not cleared at 08:00), one at a time.
 static bool RepairRowOn();
 bool ChooseRepair(const FString& Id,bool bSay=true);
 FString RepairRow(const FString& Id) const; // empty: nothing open to repair under that id
 FString RepairPicked() const;               // the chosen repair's id while it is open; empty: none
 FString RepairDish(const FString& Id) const; // the dish it is done at ("S-05"; a branch's junction)
 FString RepairForDish(const FString& Dish) const; // the repair a down dish belongs to ("relay", a branch's id); empty: none open
 static FString RepairPlace(double X,double Z); // "south-west of the station", from SARO's own X (east) and Z (south)
 bool StartServiceGuide(bool bSupplyTrip);
 // QUICK-REPAIR-20261124: bByItself, the passed test signs the open order off where the player is (no desk, no power asked); QuickSignOff
 // does that when s47.loop.QuickRepair is 1 and the order can be completed (false otherwise: it waits for the desk as before)
 bool CompleteServiceGuide(bool bByItself=false);
 bool QuickSignOff();
 bool CanCompleteServiceGuide() const;
 FString ServiceObjective() const;
 bool SelectJob(int32 Index);
 bool ChooseThird(bool bVirgo);
 bool PointSelected();
 bool StartAcquisition();
 bool FirstPulseDue(const FJob& Candidate) const;
 void TestFirstPulse(){bTestFirstPulse=true;}
 bool CollectChart();
 static constexpr double PrinterSeconds=5.2;
 FString PrinterJobId() const;
 double PrinterProgress() const; // -1 empty, otherwise paper fraction 0..1
 bool PrinterFeedbackActive() const { return bPrinterFeedback; }
 bool StartControl();
 // The receiver offers a control only for the instrument discrepancies now (GAMEPLAY-LOOP-01). An extra-tick take has none to
 // record: its 8-second control stays possible at the physical rack, optional and never asked for.
 bool CanRecordControl() const;
 // GAMEPLAY-LOOP-01 (Tom, 12 November): the unusual pulsar take, extra ticks off the card, goes straight through six steps, each one
 // thing at one place: ANOMALY DETECTED on the receiver, record it there, one listen at the reel deck, confirm at OPS, the packet at
 // the printer, the binder. No control to record, no second reel, no chart to fetch: the original is kept as the take ends.
 static bool PlainAnomaly(const FJob& J);
 static bool TapeWaits(const FJob& J); // the retained take waits for the reel deck (REEL-DIRECT-20261114: public for the deck's due lamp)
 // One listen at the reel deck: the original heard from the start past its last extra tick.
 static bool TapeHeard(const FJob& J);
 // R8C-REEL-20261117 (critics: the fifth full replay is a chore): once one anomaly has been reviewed in full in this save (its
 // finding, pulse-review), a later take is heard when one unbroken stretch of play covers the tick window (MarkCoversTicks' ends).
 static bool TicksHeard(const FJob& J);
 // one step of listening at the deck from Was to At: the heard edge (OriginalCovered / ControlCovered) and the original's stretch
 static void AdvanceHeard(FJob& J,double Was,double At,bool bOriginal);
 bool RepeatReview() const;
 bool ReviewHeard(const FJob& J) const;
 // RX-ANOMALY-FLOW-20261113 (-> M3, Tom 13 November: from RECORD on the receiver to the sound confirmed at the reel deck, with a
 // reference to hear it against). The extra-tick take, once it ends, waits on the receiver's RECORD tab until the operator retains it
 // there (RetainTake): its original page goes into the notebook and the 8-second station reference (antennas out, the internal
 // control) records with it. Only then does the reel deck play it; RETAIN at the deck is the operator's own press (ConfirmOnTape).
 static bool RetainWaits(const FJob& J);
 static FString PlainAnomalyNext(const FJob& J); // the next step of an extra-tick take after its take ends
 bool RetainTake();
 // LOOP-SIMPLE-20261124 (s47.loop.DeckDecides): RETAIN TAKE done by the station itself for the selected job, without a line of its own
 // (the caller says the next step); false when off, nothing waits, no power or no paper. Its words for the next step after it.
 bool DeckRetain();
 static const TCHAR* DeckNextLine(){return TEXT("ANOMALY ON TAPE. The station keeps the take and its 8 s reference by itself. NEXT: REEL DECK (wall table): play the take, MARK IN and MARK OUT round the extra ticks, press RETAIN.");}
 // LOOP-SIMPLE-20261124 (s47.loop.AutoFile): the routine take's original kept by itself as it ends; false when it is not one or no paper.
 bool AutoKeepRoutine(FJob& J);
 // LOOP-SIMPLE-20261124: the scripted journey tests (FS47FreeformTest and its kin) were written for the old ladder: they run with
 // s47.loop.DeckDecides and s47.loop.AutoFile at 0 unless -S47LoopSimple is given. The card bot (S47DevFreeform) and the self test run the new.
 static void JourneyLadder();
 bool bHushChanged=false; // LOOP-SIMPLE-20261124: Changed keeps its line to itself while set (DeckRetain); not saved
 // The receiver's RECORD tab holds the extra-tick take from ANOMALY DETECTED until it is retained there.
 bool RecordTabHoldsAnomaly() const;
 // The receiver tab open and the tab due (-1 none): 0 ACQUIRE, 1 TUNE, 2 ARRAY, 3 RECORD, 4 DATA (read by the native test).
 int32 ReceiverPage() const { return ReceiverTab; }
 int32 ReceiverDuePage() const { return ReceiverDueTab(); }
 // The selected job, tuned and ready, would be an extra-tick take if recorded now (StartAcquisition decides the same way).
 bool AnomalyAhead() const;
 // Tom 15 Nov: the receiver does not say ANOMALY DETECTED at once. From the moment the condition first holds for a take it shows
 // ANALYSING for 3 to 5 s (the delay is the take's own, from its id), then ANOMALY DETECTED blinking 0.5 s on / 0.5 s off for
 // 3.5 s, then steady. Only what the glass and the HUD line show is held back; RECORD, the take and the hints are as before.
 enum class EAnomalyShow:uint8{None,Analysing,BlinkOn,BlinkOff,Steady};
 static constexpr double AnomalyBlinkSpan=3.5;
 static double AnomalyDelay(const FString& JobId);
 static EAnomalyShow AnomalyShowAt(double Age,double Delay);
 bool AnomalyCondition(const FJob& J) const; // tuned and ready, or the unusual take on tape before the reel deck has heard it
 EAnomalyShow AnomalyShow() const; // the current job
 double AnomalyAgeSeconds() const { return AnomalyAge; }
 // RX-ACQUIRE-SKY-20261113 (-> M3, Tom 13 November): the receiver's ACQUIRE page is a sky chart; the operator steers a reticle to where
 // the antennas' bearings cross and the receiver takes the fix, then TUNE is the frequency search (S47SkyAcquire.h the rule,
 // SS47SkyChart the picture, S47FreeformSky.cpp the session's part). Where the rule is live (a real game; a developer run only
 // when a test asks) recording waits for the fix: ReceiverReady asks SkyAcquired.
 // AcquireSky: the way through without a hand on the chart (bots, tests, the F10 card player): the fix at once, if the selected
 // job's array is on target and settled. True when the job has its fix (now or already).
 bool AcquireSky();
 bool SkyAcquired() const;
 bool SkyRuleLive() const;
 void TestSkyRule(){bTestSky=true;}
 // The selected job's source is the unusual kind on the chart (the same answer the take will give: AnomalyAhead's, without the tuning).
 bool SkyOdd() const;
 TSharedPtr<class FS47SkyAcquire> SkyFix;
 // RX-SEARCH-SOUND-20261113: Tom's search sound under ACQUIRE and TUNE (S47RxSearch.h), stepped once a frame by the session
 TSharedPtr<class FS47RxSearch> RxSearch;
 void StepRxSearch(double Dt);
 // NUMBERS-STATION-20261203 (S47NumbersStation.h; s47.rx.Numbers): a numbers station now and then on the air between channels on the
 // TUNE page, stepped once a frame with the receiver's monitor (bListen: the TUNE page heard, not a take); nothing saved
 TSharedPtr<class FS47NumbersStation> NumbersRx;
 void StepNumbers(bool bListen,const FS47Profile* Card,double Dt);
 static bool SkySelfTest(TArray<FString>& Lines);
 // RX-LOOK-20261113 (-> M3, M6; Tom 13 November: the receiver to look like his reference picture): what the receiver PC's frame
 // shows this frame (S47RxLook.h): the header's clock and the array's own pointing, the state banner's words (the same order and
 // conditions as ReceiverNextAction and the idle picture's ANOMALY DETECTED), the card's frequency, and the receiver's own numbers
 // for the small scopes. Nothing is decided here. RxFeed: one reading a frame for every painted part. SiderealDeg: the station's
 // sidereal time from the world's clock and date, for the sky chart's stars.
 FS47RxLive RxLive() const;
 // D81-HEADERS-20261116 (Tom, d81: the other PCs still lacked the receiver's header): the same header's reading for any of the four
 // terminals (0 array, 1 receiver, 2 tracking, 3 OPS): its own name drawn large and its own TERM, the clock and the array's pointing.
 FS47RxLive HeaderLive(int32 Screen) const;
 TSharedRef<FS47RxFeed> RxFeed() const;
 double SiderealDeg() const;
 bool AudioAction(const FString& Action);
 void SeekAudio(double At);
 // Marks by a place on the tape, without moving it: first click is MARK IN, second MARK OUT, a third starts over.
 bool MarkAudioAt(double At);
 static FString MarkSaid(const FJob& J); // RX-ANOMALY-FLOW-20261113: what the marks cover, in the deck's words
 bool CompareInstrument();
 bool RegisterComparison(const FString& Conclusion);
 bool FilePacket();
 FString FiledLine(const FJob& J,bool bSheetNow)const; // FELT-WEEK1-REST (3)
 static bool PulsarTapeOn(); // FELT-WEEK1-REST: s47.dossier.PulsarTape
 // The player stands at the records-room binder (where a packet can be filed); also read by the F10 card player.
 bool NearBinder() const;
 bool Rest();
 bool Upgrade(int32 Index);
 bool HasUpgrade(int32 Index) const { return Upgrades.IsValidIndex(Index) && Upgrades[Index]; }
 void RecordEvidence(const FString& Id,const FString& Text);
 void RegisterFinding(const FString& Id,const FString& Text) { RecordEvidence(Id,Text); }
 bool HasFinding(const FString& Id) const { return Findings.Contains(Id); }
 FString FindingText(const FString& Id) const { return Findings.FindRef(Id); }
 // ARRAY-WORK-20261120: a line added to a record already kept (the dish that heard a burst), once
 void AppendFinding(const FString& Id,const FString& More){if(FString* T=Findings.Find(Id);T&&!More.IsEmpty()&&!T->Contains(More))*T+=More;}
 // The day a finding was kept on (0: never), and every finding kept on or after a day: what the Ledger reads for its front page.
 int32 FindingDay(const FString& Id) const { return FindingDays.FindRef(Id); }
 const TMap<FString,int32>& FindingDayMap() const { return FindingDays; } // SARO-KNOWS-20261114
 TArray<FString> FindingIdsFrom(int32 FromDay) const;
 // N1110 (pace, critic 3): the night's one big thing. A record is one if it is a taking on this day (taken-<day>-<clock>), the broken rule kept this
 // day, or the door loop or its chase on this day. The chase, the attention visit, the door loop and a landing the night did not plan wait when one has played.
 static bool BigThingKey(const FString& Key,int32 Day,int32 KeptDay){return Key.StartsWith(FString::Printf(TEXT("taken-%d-"),Day))||(Key==TEXT("rule-pale-broken")&&KeptDay==Day)||Key==FString::Printf(TEXT("door-loop-d%d"),Day)||Key==FString::Printf(TEXT("door-loop-chase-d%d"),Day);}
 bool BigThingToday() const{for(const TPair<FString,int32>& K:FindingDays)if(K.Value==DayNumber&&BigThingKey(K.Key,DayNumber,K.Value))return true;return false;}
 bool InTutorial() const { return Tutorial>0; }
 // SPAWN-MAILBOX-20261109: this new game began at the box at the road (US47Flow), so Dr. Ward's letter there is the HUD's first
 // task, before the first shift's OPS. Not saved: a Continue goes on with the tutorial as it was.
 bool bMailboxStart=false;
 // FIX-20261110 (Tom, points 4 and 8): a new operator finds the station shut up and dark; the keys are in the envelope with
 // Dr. Ward's letter in the box at the road. Saved only while locked: an older save, a developer start and every game after the
 // letter is out of the box have the keys. Never a trap: a locked station with no letter left in the box opens (StationLocked).
 bool StationLocked();
 void LockStation();            // US47Flow, the new game at the box
 void StationKeyFound();        // FS47Mail, the letter taken out
 bool RefuseLocked(const FString& DoorId); // true: this way in is locked, and the player was told so
 static bool StationDoor(const FString& Id);
 bool bStationLocked=false,bDarkTold=false;
 void AcceptTutorialJob();
 int32 FindingCount() const { return Findings.Num(); }
 void Recover(const FString& Why);
 bool Spend(int32 Amount,bool bEmergency=false);
 // The county's tow for a truck that cannot be mended: cash if the budget covers it (true), otherwise the whole fee goes on the
 // weekly sheet as carried arrears (false, capped like any carried bill). Never refused and never touches the requisition.
 bool BillTow(int32 Fee);
 void Earn(int32 Amount);
 // LOOP-R1-20261116: what of the last pay went to the requisition and the weekly sheet first (not saved), and the toast's words.
 int32 LastHeld=0;
 static FString HeldLine(int32 Amount,int32 Held);
 // ---- LOOP-R2A-20261116 (Tom: «iterer gameplay-loopen til AAA»; S47FreeformRewards.cpp) ----
 // Field money that matters: the first of each kind of source delivered (FirstKindKey: "landing", "carcass", "rv", "jar", "logger")
 // pays FirstKindPay once in a game outside the week's $35 allowance (FieldPay.HasFirst, saved with "fieldPay"); the full Alderete
 // report pays AldereteReportPay outside it too. EarnOutside: money outside the allowance (a toast says so).
 static constexpr int32 FirstKindPay=15,AldereteReportPay=25;
 static FString FirstKindKey(const FString& SourceKind,const FString& Type);
 static FString FirstKindTitle(const FString& Key);
 FString FirstKindOf(const FString& Ref,const FString& Type) const;
 int32 PayFirstKind(const FString& Ref,const FString& Type);
 int32 FirstKindsPaid() const{return FieldPay.FirstsPaid().Num()*FirstKindPay;}
 int32 EarnOutside(int32 Amount,const TCHAR* Kind);
 // The pay toast's tail for field money: "Allowance $27 of $35 left this week."
 FString AllowanceLine() const;
 // PLAY-1126-11 (s47.econ.PhotoPayText): the week's cap said when it cut a pay: "Allowance $60 of $60 used this week. Resets Monday."
 static FString CapUsedLine();
 // What the night paid, by kind (not saved: a Continue starts the night's count again), and the morning sheet at 08:00 that sums it
 // up in the notebook ("morning-sheet-<night>") and a toast. Pay counts what Earn took in; Held what of it went to credit first.
 enum class EPayAs:uint8{Desk,Field,Ward,Outside};
 struct FNightPay{int32 Night=0,Desk=0,Field=0,Ward=0,Outside=0,Held=0;int32 Total() const{return Desk+Field+Ward+Outside;}};
 FNightPay NightPay;EPayAs PayAs=EPayAs::Desk;double PaySoundAt=-1e9;
 // LOOP-LEDGER-20261120 (S47LoopLedger, s47.loop.Ledger): one registration, one stamped pay slip. Between OpenSlip and CloseSlip the
 // pays say themselves as lines on the slip (SlipNote: true when it took the line, and no toast of its own follows), Earn counts what
 // was paid and held, and CloseSlip shows it as one toast with the desk stamp (the milestone's sound when a first of its kind is on
 // it). Not saved: a slip is one moment. CloseSlip returns the slip's text, empty when none was open (the rules off, or the setting).
 TArray<FString> SlipLines;int32 SlipDepth=0,SlipPaid=0,SlipHeld=0;bool bSlipMilestone=false; // SlipDepth: 0 closed, 1 open
 FString LastSlip; // the last slip stamped (the self-tests read it; not saved)
 bool OpenSlip(); // true when this call opened it (and so is the one to close it)
 bool SlipOpen() const{return SlipDepth>0;}
 bool SlipNote(const FString& Line);
 FString CloseSlip(const FString& Title,const FString& Tail=FString(),bool bAllowance=true); // bAllowance false: a desk card's slip (the field allowance is not its business)
 // LOOP-LEDGER-20261120: a careful take's packet section when it got no bearing (S47LoopLedger::CareSection), set by CollectChart for the
 // PrintJob of its packet only (not saved: the packet's page keeps it)
 FString CarePage;
 // SAVE-SAFETY-20261116: the fields of the loaded "freeform" this build does not know (a newer build's), put back by every Save
 mutable TMap<FString,TSharedPtr<FJsonValue>> UnknownSaved;
 // SAVE-SAFETY-20261117: the names this build knows: the list of what Save (and its helpers) can write, and everything a Save in this
 // run has written. A name on it is never carried over from the loaded save (a field this build stopped writing, camFlash off,
 // caseSheets empty, goes); the self test checks that Save writes nothing that is not on the list.
 static const TSet<FString>& ListedSaveKeys();
 static TSet<FString>& KnownSaveKeys();
 static FString MorningSheetText(const FNightPay& P);
 bool StepMorningSheet();
 void PaySound();
 // FEEL-TIERS-20261117 (S47Feedback): a milestone's card (three typed lines, lock_confirm, the pay stamp; other toasts wait 2 s),
 // a tier's sound alone (bHint: a phase with the receiver's hint instead of the chip), a sound from Content/RxAcquire/Audio or Else.
 void Milestone(const FString& L1,const FString& L2,const FString& L3=FString());
 void TierSound(S47Feedback::ETier Tier,bool bHint=false);
 void RxSfx(const TCHAR* Name,float Gain,float Rate,TFunctionRef<void()> Else);
 // A mission's report filed whole (Mine, Rock, Alderete): the first of them in a game is a milestone (Findings has its report).
 void MissionFiled(const FString& Title);
 int32 PhotoToldDay=0; // the day the lab's instruction was last said after a frame (not saved: once more after a Continue)
 // The catalog opened by what was done: offers open now that were not (KitWaits), each said once with a toast, a notebook line and a
 // row in the mailbox. Saved as "kitOpen" (optional; an older save takes what is open as known, without a word).
 TSet<FString> KitOpened;bool bKitOpenedKnown=false;double KitOpenLook=0;
 int32 CatalogToastDay=-1; // CATALOG-DIGEST-20261124: the day the one NEW ON THE CATALOG line was said (not saved)
 static FString CatalogDigestToast(int32 Count,const FString& Title,int32 Price);
 static bool KitOpenedByField(const FString& Id);
 static FString NewOnCatalogLine(const FString& Title,int32 Price,bool bField);
 int32 StepKitOpenings();
 // NOW's first row: tonight's one goal (the mission, the burst, the slip, Ward's reply, in that order), where, how far, what it gives.
 // OutWhat: the row it names (LOOP-R3A-20261116: Tasks() leaves that row out below it, so it is not said twice)
 FString TonightRow(FString* OutWhat=nullptr) const;
 FString FieldOpensNext() const;
 void StepRewards(double Dt);
 static bool RewardsSelfTest(TArray<FString>& Lines);
 // LOOP-WEEK1-20261120 (s47.loop.Week1; S47LoopWeek1.cpp). BigTakeOpen: the receiver's key keeps a take of the big night now
 // (FS47Happenings::BigTakeOpen; StartAcquisition asks it first). BigNightSheet: the morning sheet's lines for the big night's night.
 // The mid-week sheet: from 08:00 on day 5 of week one, once (its finding "midweek-sheet-1" is what is saved), after that night's
 // morning sheet: the running costs so far (WeekCosts), the fuel and stores account, the tariff as the array stands, the earnings of
 // the nights so far (read from their morning sheets, SheetPaid), today's budget, and the day-8 sheet at this rate (MidWeekBill:
 // the running costs carried to seven days, each at its cap) and what it leaves (MidWeekProjection: today's budget and the nights left
 // at the week's own rate, less the bill). Below nothing: ACCOUNT LOW, stamped red across the paper. Nothing is charged by it.
 bool BigTakeOpen() const;
 FString BigNightSheet(int32 Night) const;
 struct FMidWeek{int32 Day=0;double Km=0;int32 Wear=0,Prints=0,Film=0,Tapes=0,Tape=0,Repairs=0,Fee=0,Power=0,Upkeep=0,Fuel=0,Carried=0,Earned=0,Nights=0,Cash=0;};
 static int32 SheetPaid(const FString& Sheet);
 static int32 MidWeekBill(const FMidWeek& W);
 static int32 MidWeekProjection(const FMidWeek& W);
 static FString MidWeekSheetText(const FMidWeek& W);
 static bool MidWeekDue(bool bOn,int32 Day,int32 WeekReviewed,bool bDone,bool bMorningOwed);
 FMidWeek MidWeekNow() const;
 bool StepMidWeekSheet();
 static bool LoopWeek1SelfTest(TArray<FString>& Lines);
 // LOOP-R4A-20261117 (S47FreeformHorizons.cpp): goals on three horizons. StationKitLine: once the worn array is whole, the first station or
 // truck gear not in hand, with its price and why it waits (KitGoalText). KitDay: the first day an offer can be had; the catalog's third
 // step follows Dr. Ward's letter at the middle of the month (FS47Predecessor::LateCatalogDay). CatalogNextLine: NOW's NEXT row, the next
 // big step on the catalog with its progress (CatalogProgress). CaseTotalLine: the case board's total and the later cases' day.
 FString StationKitLine() const;
 static FString KitGoalText(const FString& Title,const FString& Kind,int32 Price,const FString& Waits,int32 Cash);
 int32 KitDay(const FString& Id) const;
 FString CatalogNextLine() const;
 static FString CatalogProgress(int32 Day,int32 EngineDay,int32 EngineKinds,int32 RdfDay,int32 RdfKinds,bool bEngineOpen,bool bRdfOpen,bool bHaveEngine,bool bHaveRdf);
 int32 CasesConcluded() const;
 static FString CaseTotalLine(int32 Concluded,int32 Day);
 static bool HorizonsSelfTest(TArray<FString>& Lines);
 // LOOP-R7B-20261116 (S47FreeformTempo.cpp): night 1 from 02:00 has REST UNTIL MORNING as NOW's next step (after Dale's or the OPS
 // line that the night is quiet, FS47Happenings' night_over); and OPS's "Wait until <source> is up" from the notebook and the parked
 // truck, with WaitUntil's own wake and refusals.
 static constexpr double FirstNightRestHour=26;
 static bool FirstNightRestAt(double AtClock,bool bTutorial,bool bLive);
 bool FirstNightRest() const;
 static const TCHAR* FirstNightRestRow(){return TEXT("REST UNTIL MORNING / The night is quiet from here. Nothing more is on the schedule before 08:00.");}
 static FString FieldWaitWhy(bool bLive,bool bTutorial,bool bDriving,bool bEvent,const FString& RestBlock,bool bHunted,bool bTarget);
 bool FieldWaitTarget(double& At,FString& Source) const;
 FString FieldWaitLabel(bool bTruck) const;
 FString FieldWaitBlock() const;
 bool WaitFromField(double At,bool bTruck);
 void OpenFieldWait(bool bTruck);
 static bool TempoSelfTest(TArray<FString>& Lines);
 // LOOP-DIRECTION-20261120 (Tom 20 November, carte blanche on the loops; S47LoopDirection.cpp): the night has a direction. Three
 // linked pieces, all from what the game already keeps, all off with s47.loop.Direction 0 (the old lines then):
 //  1. the errand: from night 2, the hours before the night watch name ONE concrete thing to do (an open bearing slip, the place a
 //     file of the unknown at OUTLINE was first logged, last night's floor trace, film to develop or prints back at the counter, a
 //     bearing's source not looked at, else the receiver), on OPS's NEXT, the HUD card and the notebook; Dale says it once at 20:45.
 //  2. the floor's trace: what the floor gives a quiet night (FS47Happenings::StepFloor) keeps a record with its place and a pencil
 //     pin on the field map, and a rest it broke says what woke the player. Saved "floorTraces" (absent: none).
 //  3. the night read: Dale's one plain word at 19:00 from the director's own numbers (the week's danger, the calm night, the
 //     floor's lean, the big night), also a NIGHT READ row; never real danger while the week's danger is 0 (nights 1 to 4).
 static bool DirectionOn();
 struct FErrand{FString Kind,Full,Short,Dale,Place;double X=0,Z=0;bool bPlace=false;bool IsSet() const{return !Kind.IsEmpty();}};
 FErrand MainFieldLead() const;
 bool LineShackWaitsForLanding() const;
 FErrand ErrandNow() const;
 // ERRAND-AGES-20261124 (s47.loop.ErrandAges, 1; 0: as before. The 30-night proof of 0.9.193: the Alderete row was the errand on nights
 // 2 to 11, the dry wash's on 12 to 19, while the water tank's and the feed store's stayed hidden): a mission's NOW row has an age, the
 // night it was first seen open (ErrandRowNight, saved "errandRows"; a row not in it, as with an older save, counts from tonight). A row
 // open ErrandAgeNights nights is no longer the errand; the errand is the newest open row (ErrandRowPick), else the steps after it. The
 // next evening, in the errand's place on the walkie or at OPS, one line says Dr. Ward's office has the oldest such mission now
 // (ErrandHandOverWords): it is over, filed by the office (FS47Missions::HandOverRow, S47Mission::HandOver), its pay given up, a record kept.
 // Never a SARO row (a report the player has earned), nor one under way.
 static bool ErrandAgesOn();
 static constexpr int32 ErrandAgeNights=2;
 static bool ErrandRowAged(int32 OpenedNight,int32 Night){return OpenedNight>0&&Night-OpenedNight>=ErrandAgeNights;}
 // The row that is the errand (-1: none): without ages the first open one, as before; with them the newest not aged, the first of a
 // night first. Opened: each row's first night (missing: Night). Pure.
 static int32 ErrandRowPick(const TArray<TPair<FString,bool>>& Rows,const TMap<FString,int32>& Opened,int32 Night,bool bAges);
 // The oldest aged open row Dr. Ward's office may take (-1: none; never one at SARO). Pure.
 static int32 ErrandHandOverPick(const TArray<TPair<FString,bool>>& Rows,const TMap<FString,int32>& Opened,int32 Night);
 static FString ErrandHandOverWords(const FString& MissionTitle);
 TMap<FString,int32> ErrandRowNight;
 static constexpr int32 ErrandRowsMost=24;
 // Each open mission row gets its first night (StepDirection, once a minute of the clock, and before the hand-over is asked).
 // ERRAND-AGES review: a row no longer open (closed, or gone from the rows, as the barn's on the way to the report) loses its first
 // night, so a row that comes back on a later phase starts again from that night; a full list adds no more (never drops an open one).
 void NoteErrandRows(int32 Night);
 // The pure part: Opened keeps only Rows' open rows, and each new open row gets Night (MostRows at most). Pure.
 static void ErrandRowsNote(TMap<FString,int32>& Opened,const TArray<TPair<FString,bool>>& Rows,int32 Night,int32 MostRows=ErrandRowsMost);
 int64 ErrandNotedMinute=-1; // the clock's minute the rows were last noted (not saved)
 // The errand's own hours: from night 2, 20:30 until the night watch is up (01:15 without one), nothing up at OPS. PT160-LOOPS-20261121
 // (playtest d160: one card left up till its 23:30 shut kept the errand silent all evening): bWithCards, the same hours with cards up,
 // the errand then said as what comes after them (the notebook's row, and Dale from ErrandLateHour).
 bool ErrandHours(double AtClock,bool bWithCards=false) const;
 static constexpr double ErrandFromHour=20.5,ErrandDaleHour=20.75,ReadDaleHour=19.,ErrandLateHour=22.;
 // Whether Dale (or OPS) says the errand now, at shift hour H: free hours from ErrandDaleHour, with cards still up from ErrandLateHour.
 static bool ErrandSayNow(double H,bool bFree,bool bWithCards){return (bFree&&H>=ErrandDaleHour)||(bWithCards&&H>=ErrandLateHour);}
 static FString ErrandAfterCards(const FString& Full){return TEXT("AFTER THE CARDS: ")+Full;}
 // The night's card line with the errand ("NIGHT WATCH // 01:15. YOUR OWN TIME: THE SLIP'S CIRCLE."); empty when it would not fit.
 static FString ErrandCard(const FString& UpClock,const FString& Short);
 enum class ENightRead:uint8{Quiet,Restless,StayIn};
 static ENightRead NightReadFor(float WeekDanger,bool bQuiet,bool bLeans,bool bBig);
 static FString NightReadWords(ENightRead Read,float WeekDanger,double StayInClockHour);
 ENightRead NightReadTonight(float* OutDanger=nullptr,double* OutHour=nullptr) const;
 FString NightReadRow() const;
 struct FFloorTrace{int32 Night=0;FString Id,Title,Line,Wake,Label;double X=0,Z=0,Clock=0;bool bPlace=false;};
 // FS47Happenings: the floor's event (or piece of unease) Id has started; Title the place, X, Z road-local when bPlace.
 void FloorTrace(const FString& Id,const FString& Title,bool bPlace,double X,double Z);
 const TArray<FFloorTrace>& FloorTraceList() const{return FloorTraces;}
 // "the Alderete farm, 1.2 miles north-east of SARO" (only the title within a quarter mile of SARO). Pure.
 static FString PlaceWords(const FString& Title,bool bPlace,double X,double Z);
 void DirectionMap(FS47MapView& View) const;
 static bool DirectionSelfTest(TArray<FString>& Lines);
 // LOOP-DESK-20261120 (S47LoopDesk.cpp, s47.loop.Desk; 0 = as before): the desk is played, not waited. DeskLive: the live rules, not the
 // first shift's card, not a case test. While such a take is written (not the calibration cross) the take level drifts (S47LoopDesk::Drift)
 // and the receiver's own GAIN dial holds it centred (DeskNeedle); the share of the take held decides the recording's quality at its end
 // (FinishDesk), so the $3 clean bonus. Doing nothing still gives a usable take. The calibration cross is the player's, a point at a time on
 // TRACKING (PickCross: the dishes slew, the encoders count, a level reads at the point); AUTO SCAN is the slower fallback (bCrossAuto, not
 // saved: after a Continue the next point waits for a click). RegisterAtBench: a field photograph's claim registered and paid as its print
 // is collected from the fixer tray (the same RegisterPhotoClaim as OPS, with the bench standing in for the OPS desk, bLabRegister).
 bool DeskLive(const FJob& J) const;
 bool DriftLive(const FJob& J) const;
 bool CrossByHand() const;
 bool CrossWaiting() const;
 bool PickCross(int32 Point);
 void AutoCross(bool bTimedOut=false);
 bool HoldGainLikePlayer(); // scripted careful player: trims GAIN until TAKE LEVEL reads centred (true when it moved)
 void StepCrossIdle(double Dt); // CROSS-NOSTALL-20261121: a cross left waiting for a click carries on by itself on the slower auto scan after CrossIdleLimit
 static constexpr double CrossIdleLimit=15.;
 double CrossIdle=0;
 void CrossRead(int32 Point);
 FVector2D CrossOffsetNow() const;
 double DeskNeedle(const FJob& J) const;
 double DeskTone() const;
 bool DeskShown() const;
 FString DeskLevelText() const;
 float DeskHoldFill() const;
 FString DeskStatus(const FJob& J) const;
 void StepDesk(FJob& J,double Measured);
 void FinishDesk(FJob& J);
 int32 RegisterAtBench(const FString& PhotoId);
 bool bCrossAuto=false,bLabRegister=false;int32 DeskWas=-1;double DeskSaidAt=-1e9;
 static bool DeskSelfTest(TArray<FString>& Lines);
 // PHOTO-LOOP-20261122 (S47PhotoLoop.h, s47.photo.PayAtPickup): RegisterAtCounter, a print collected over the Caliche film counter is
 // registered and paid there (bCounterRegister: the counter stands in for the OPS desk, for those calls only); RegisterOnPrint, what the
 // bench and the counter register for a print: its unpaid claims, and with PayAtPickup the night's field record it is (FieldRecordDue).
 int32 RegisterAtCounter(const FString& PhotoId);
 int32 RegisterOnPrint(const FString& PhotoId,const TCHAR* Where);
 bool bCounterRegister=false;
 static bool PhotoLoopSelfTest(TArray<FString>& Lines);
 // LOOP-R1-20261116: the first shift may not hold the first night: NOW says so from 18:00, and at 19:00 Ward's office closes it as
 // it stands (its job stays on the list as ordinary work). True when it was closed now.
 // LOOP-R3A-20261116: the warning from 16:00 (was 18:00), with the hour it closes
 static constexpr double FirstShiftWarnHour=16,FirstShiftEndHour=19;
 static const TCHAR* FirstShiftRowText(){return TEXT("Finish the first-shift job by 19:00; tonight's work waits on it");}
 FString FirstShiftRow() const;
 bool StepFirstShiftDeadline();
 // Money handed back for something not had (a parcel that could not be handed over): to cash, never to the requisition.
 void Refund(int32 Amount);
 int32 InventoryCount(const FString& Id) const;
 void AddItem(const FString& Id,int32 Count);
 bool Consume(const FString& Id);
 void SetPowerFault(bool bFault);
 // INVASION-SARO-POWER-20261116: the fault set or given back without the toast and the autosave (INVASION saves nothing); the county's
 // restore time with it, so a lockout left by a passage is put back as it was.
 void SetPowerFaultQuietly(bool bFault,double SkyUntil=0){bPowerFault=bFault;SkyFaultUntil=SkyUntil;}
 bool PowerFault() const { return bPowerFault; }
 // FINALE-20261201: a fault that is on gets the county's restore time (as the sky cut's, SkyFaultUntil, saved); nothing when it is off.
 void SetPowerFaultUntil(double Until){if(bPowerFault&&Until>0)SkyFaultUntil=Until;}
 bool PowerSagging() const { return PowerSagT>=0; } // M1-POWERFELT-20261122: the lights still sagging before the cut
 // FIX-20261110 (Tom, point 2): what passes over SARO takes the mains with it. Sag seconds of dips and torn screens first (time to
 // get to the standby generator), then the mains are out for Out seconds. A running generator carries the station through it, and
 // the line recorder keeps writing (SkyRode: the record the passage leaves). Nothing of the passage itself is saved.
 // FIX10-10 (12 Nov, critics: "the power comes back by itself after barely two minutes"): when the mains try to come back, the
 // feeder's protection locks out and leaves an ordinary feeder fault (bPowerFault, saved). The station stays dark until the
 // generator carries it or the remote feeder (ff:feeder) is mended (FS47FreeformWorld, the existing repair); the county line crew
 // restores it by itself SkyFaultMinutes game minutes later (SkyFaultUntil, saved), so nobody is left without a way on. Not on a
 // Story night: there the act's own feeder_fault owns the power_fault and power_restored flags.
 static constexpr double SkyFaultMinutes=180; // Tom 12 Nov: about 12 real minutes at night (night rate ~245 s per game hour)
 double SkyFaultClock() const { return SkyFaultUntil; }
 void SkyCutBegin(double Sag,double Out);
 bool SkySagging() const { return SkySag>0; }
 bool SkyMainsOut() const { return SkySag<=0&&SkyOut>0; }
 bool SkyCutLive() const { return SkySag>0||SkyOut>0; }
 bool SkyRode() const { return bSkyRode&&SkyDark<12; }
 float SkyLevel() const;
 bool HasPowerForReactiveLight() const { return HasPower(); }
 void SetAnomaly(bool bValue);
 bool Anomaly() const { return bAnomaly; }
 // CHAIN-1-20261109: something is out on the land tonight that a bearing may still point at (FS47Happenings::OutTonight): the
 // pulsar card run tonight then shows a discrepancy by itself, and registering it prints the slip toward that place.
 bool OutThereTonight() const;
 void SetPhenomenon(const FString& Id) { if(PhenomenonId!=Id)UndecideTakes(); PhenomenonId=Id; Changed(); }
 // Critic 12 Nov: an instrument fault set or cleared is a new question for what the tuned receiver shows (FJob::TakeDecided).
 void UndecideTakes() { for(FJob& W:Work)if(W.Stage==EJobStage::Pointed)W.TakeDecided=-1; }
 const FString& Phenomenon() const { return PhenomenonId; }
 int32 SelectedJob() const { return FieldFocus>=0?-1:Selected; }
 const TArray<FJob>& Jobs() const { return Work; }
 const FJob* CurrentJob() const;
 S47J::FObj CaptureSoundState() const; // read-only transport proof for native tests
 double AudioPosition() const { return AudioCursor; }
 bool AudioPlaying() const { return bAudioPlaying; }
 bool AudioPreparing() const { return CaptureStartStage!=0; }
 const FString& AudioStopReason() const { return AudioStopWhy; } // why the reel transport last stopped; a toast does not reach FeedbackText
 int32 AudioSource() const { return AudioSourceIndex; }
 double AudioLevel() const;
 FString AudioDisplay() const;
 FString AudioCaptureStatus() const;
 const FS47Profile* ConsoleProfile() const;
 TSharedPtr<class FS47FreeformAudioDesk> AudioDesk;
 TSharedPtr<class FS47RoomDecor> Decor;
 TSharedPtr<class FS47FarmSite> FarmSite;
 TSharedPtr<class FS47Taken> Taken;
 // What stays a little wrong for a while after being taken, or after a night with them at the farm.
 TSharedPtr<class FS47Aftermath> Aftermath;
 // The county's night patrol, once a letter has said it would come by.
 TSharedPtr<class FS47DeputyRound> Deputy;
 bool DeputyOnRoute() const;
 int32 SheriffTrust() const;
 // The county, plus Caliche: someone seen out at a few places gets told more on the air.
 int32 TownTrust() const;
 int32 Seed() const{return JobSeed;}
 // The workstation's own day and clock, as its header shows them. Only what it shows: WorldClock is never touched.
 FString TerminalClock() const;
 // CASES-OPS-20261109: the header's left side, as Story's operations system has it ("SARO OPS V4.2  TERM 1  OPR NIGHT"), and the
 // calendar date of a clock ("28-APR-86").
 static FString TerminalStation(int32 Screen);
 static FString TerminalName(int32 Screen); // D81-HEADERS-20261116: "SARO OPS", "SARO ARRAY", "SARO RECEIVER", "SARO TRACKING"
 FString TerminalDate(double AtClock) const;
 // The procedure card taped to the desk by the OPS terminal: what the screens used to explain, to be read when wanted.
 static FS47Doc SopCard();
 // OPS's own system lines (S47FreeformScreens.cpp): the queue ("MORE WORK / 2 OPEN TODAY / 1 FROM EARLIER / NEW JOBS 08:00") and the
 // account on the glass ("BUDGET $31 / REQ $12"). REQUISITION, never debt.
 static FString QueueLine(int32 Remaining,int32 Today,int32 Earlier,int32 Rejected);
 static FString OpsAccountLine(int32 Budget,int32 Requisition);
 bool OpsOnGlass() const { return ActiveTerminal==3&&TerminalOnGlass(); }
 // Gone for this long: the clock moves, and work under way is broken off as after contact. Nothing secured is lost.
 void TakenAway(double WorldSeconds);
 void TestEndFirstShift(){Tutorial=0;}
 TSharedPtr<class FS47FarmNight> FarmNight;
 TSharedPtr<class FS47FarmHouseDoors> HouseDoors;
 TSharedPtr<class FS47IndoorDread> IndoorDread;
 // The yellow marker on the tracking plot: the array can be commanded once it is on the source.
 FVector2D AimAzEl();
 bool AimOnTarget() const;
 // D45-20261110: how near a plot position (az 0..180, el 0..90) is to the source: 0 far off, 1 inside AimOnTarget's tolerance
 double AimNearness(FVector2D AzEl) const;
 void SetAim(FVector2D AzEl);
 void AimAtSource(){SetAim(FVector2D(TargetAz(),TargetEl()));}
 // TOM-TRACK-20261117 (Tom, d98: the source is found by ear): true once the current job's source has been found on the tracking plot
 // (the marker on it, held for the job even if dragged off after), or the array is already pointed there. Until then no page gives
 // the source's AZ / EL. Kept for the session, not saved (a Continue finds it again, or the job is already pointed).
 bool SourceFound() const;
 // FIND-ONCE-20261124 / TRACK-REQUIRED-20261124. s47.rx.FindOnReceiver, 0 by default (Tom 24 Nov: TRACKING is required): the source
 // is found by ear on TRACKING, then POINT ARRAY, then the ACQUIRE fix on the receiver's sky chart, then TUNE. 1: TRACKING has no
 // search (the card's figures are shown, POINT ARRAY is offered at once); the source is found on the ACQUIRE chart only.
 static bool FindOnReceiver();
 // TRACK-REQUIRED-20261124: the work card's four steps in order (bTrack: the find by ear on TRACKING; bAcquire: the receiver's fix). Pure.
 static FString JobSteps(bool bTrack,bool bAcquire);
 // TUNE-VARIETY-20261124: the seed of a job's own TUNE look (S47FreeformTerminal::TuneLook): its id, its night and the game's seed.
 uint32 TuneSeed(const FJob& J) const;
 // TRACK-PEAK-20261124 (S47FreeformScreens.cpp): s47.rx.TrackPeak, 1 by default: the search tick on TRACKING climbs steeply as the
 // marker closes in and locks on the source (louder, steady, the hiss gone, a relay once); 0: the tick as before.
 static bool TrackPeak();
 // The search tick's level, its hiss and its gap at a nearness (0 far off, 1 on the source), for the switch's value. Pure.
 struct FProbeLevel { float Freq=0,Dur=0,Gain=0,Hiss=0; double Gap=0; };
 static FProbeLevel ProbeLevel(float Near,bool bPeak);
 static bool PointOffers(bool bFind,bool bStageOk,bool bOnTarget,bool bGated){return bStageOk&&!bGated&&(bFind||bOnTarget);}
 // TRACK-REQUIRED-20261124 (Tom 24 Nov: TRACKING, POINT ARRAY, ACQUIRE, TUNE, in that order): s47.rx.FindOnReceiver 0 by default; the
 // TUNE page waits for the ACQUIRE fix at either value.
 static bool TuneOpens(bool bAcquired,bool bBigTake){return bAcquired||bBigTake;}
 bool PointOffered(); // POINT ARRAY's enable on TRACKING
 bool TuneOpen() const; // the receiver's TUNE page may open for the selected card
 int32 ReceiverTabFor(int32 Want) const; // the tab a pick of Want opens (TUNE before the fix: ACQUIRE)
 void PickReceiverTab(int32 Want);
 TSharedPtr<FS47FreeformDirector> Director;
 TSharedPtr<FS47FreeformWorld> Field;
 TSharedPtr<FS47CaseFieldTests> CaseField;
 static bool SelfTest(TArray<FString>& Lines);
 // Isolated developer controls, no player-state mutation outside this session.
 bool TestAdvance(double WorldSeconds);
 bool SpendTime(double WorldSeconds) { return TestAdvance(WorldSeconds); }
private:
 FString WorkActivities(FString* Card) const; // AvailableActivities without the letter
 FVector2D Aim=FVector2D::ZeroVector;FString AimJob;bool bAimLocked=false;
 TSet<FString> FoundJobs; // TOM-TRACK-20261117 (SourceFound)
 FString ArrayJob; // D48-20261110: the job whose pointing the array and receiver last held (saved "arrayJob"; an older save has none)
 void ReleaseForNewJob(); // D48-20261110: a new job on the same target as the last starts from a released array and a stood-down receiver
 TSharedPtr<FS47CapturePlayer> LiveCapture,TapeCapture;
 // REEL-GHOST-20261114: passes of each take's original played from its start, and the takes whose knocks have come (not saved)
 TMap<FString,int32> TapePasses;TSet<FString> TapeGhostDone;
 bool UsesCapturedAudio() const;
 int32 CaptureStartStage=0; // 1 prepare; 2 discard build frame; 3 start on stable frame
 FString AudioStopWhy;
 void NoteAudioStop(const TCHAR* Why,double Dt);
 bool QueueCapture(S47CaptureSound::FTrack& Track,double From,double To,double Dt,double Rate,const S47CaptureSound::FFrame& Input);
 void InterruptCapture(const FString& Why);

 FS47Journal Journal;
 bool ValidJournalHint(const FString& Id) const;
 bool ValidJournalEntry(const FString& Id) const;
 US47Main* M=nullptr;
 bool bActive=false,bDeadly=false,bDead=false,bPowerFault=false,bAnomaly=false,bOldCalendar=false;
 double SkySag=0,SkySagAll=1,SkyOut=0,SkyDipAt=0,SkyDip=0,SkyDark=0;bool bSkyRode=false;int32 SkyTold=0;
 bool bLightsBackOwed=false; // POWER-RESTORE-20261115: the station's power came back; the thought waits for the player inside (not saved)
 double SkyFaultUntil=0; // FIX10-10: game clock at which the county restores a lockout left by a passage; 0 = none
 void StepSky(double Dt);
 FString ArchiveNote;
 // RECORDS-BINDER: the shift day and clock each packet went into the binder, by job id (saved "binderFiled").
 struct FBinderStamp{int32 Day=0;double Clock=0;};
 TMap<FString,FBinderStamp> BinderFiled;
 void ShowBinder();
 bool FileAtBinder(FString& Words);
 void BinderRead(const FString& EntryKey);
 void LoadBinder(const S47J::FObj& Saved);
 void SaveBinder(const S47J::FObj& Record) const;
 bool bTelemetry=false,bAudioOpen=false,bAudioPlaying=false,bRecovering=false,bTapePanel=false;
 bool bPowerApplied=false,bLastPower=true;
 double PowerSagT=-1,PowerToastIn=-1;int32 PowerSagLast=-1;FString PowerToastText; // M1-POWERFELT-20261122: sag clock, the toast held behind it (transient, never saved)
 bool bMotorFeedback=false,bPrinterFeedback=false;
 int32 PrinterIndex() const;
 static int32 PendingPrint(const FJob& J); // 0 original, 1 packet, 2 duplicate; -1 none
 static double& PrintFeed(FJob& J,int32 Kind);
 static double PrintFeed(const FJob& J,int32 Kind);
 FString PrinterHint() const;
 void StepPrinter(double Dt);
 void StopPrinterFeedback();
 int32 LastServiceFeedback=0,CommandClicks=0,ServiceClicks=0;
 TArray<FVector2D> FeedbackEncoders;
 void StepEquipmentFeedback();
 void StopEquipmentFeedback();
 void CommandFeedback();
 int32 RecoveryEpoch=0,JobSeed=470047,ActiveTerminal=-1;
 TWeakPtr<class SS47ScreenView> TerminalView;
 FString TerminalTitle; // FIX-20261110: the page on the glass (a new one is heard arriving)
 uint32 TerminalPageEpoch = 0; // HORROR-CRIT4-20261203 (s47.hive.OpsType): moves each time a page is opened anew on the glass (a new title or a terminal opened), never on a rebuild of the same page
 int32 ServiceGuide=0,GuideServiceBaseline=0,GuideSupplyBaseline=0;
 // First shift tutorial (0 done/off, 1 accept a job at OPS, 2.. follows the job to filing).
 int32 Tutorial=0;FString TutorialJobId;void StepTutorial();FString TutorialObjective()const;
 // R8D-20261117 (first-hour critic): where the player is, for the first shift's words: 0 the control room (or away from SARO, or no
 // rooms loaded), 1 outdoors at SARO, 2 the hall inside the visitor entrance (the dresser with the walkie).
 int32 FirstShiftWhere()const;
 mutable bool bFirstShiftInside=false; // ENTRANCE-USABLE-20261204 (s47.ff.SlipSteady): the player has been inside SARO this session
 // The first shift's steps, one count from the first step to the last (an older save's packet steps count as the last).
 static constexpr int32 FirstShiftSteps=5;
 // "FIRST SHIFT 1/5 (by 19:00) / VISITOR ENTRANCE, THEN THE DOOR MARKED CONTROL: OPS (corner PC): ..." and its HUD card (the walkie on the hall
 // dresser after it while the player is in the hall and the line has room). Pure.
 static FString FirstShiftLine(int32 Step,const FString& Next,int32 Where);
 static FString FirstShiftCard(const FString& Full,int32 Step,int32 Where,bool bWalkieInHall);
 // Day one with job cards up and a live slip: the cards first, then the slip's circle, in one ordered line. Pure.
 static FString CardsThenSlip(int32 Up,const FString& Due,FString& Short);
 // After POINT ARRAY: the next place first (the receiver) and how far the array still has to slew, or that it is settling. Pure.
 static FString SlewLine(bool bOnTarget,double ErrorDeg,bool bThenAcquire=false);
 // The first job's acceptance: the steps, the training rate and what regular cards pay (JobPay's numbers). Pure.
 static FString TutorialAcceptLine(const FString& Id,int32 Training,int32 Regular,bool bAcquire=false,bool bTrack=false);
 int32 FieldFocus=-1;
 // The case board's "file anyway?" for a filing with nothing behind it yet (critic round 5): its line and cause, -1 none. Not saved.
 int32 FileAskLine=-1,FileAskCause=-1;
 void ClearCompletedSelection();
 bool bGuideSupply=false,bGuideFocus=false;
 int32 DayNumber=1,Cash=StartCash,Loan=0,Selected=0,AudioSourceIndex=0,SelectedDish=0;
 double WorldClock=8*3600,Settle=0,AudioCursor=0,AutosaveAt=0,IntegrationPulse=0;
 double SendBackClock=-1e18; // WALKIE-CE5-20261118: the world clock of the last SEND BACK (AnswerWalkie's window; not saved)
 int32 WokenNight=0;
 int32 RousedNight=0; // the last night a rest was really broken: never two running
 int32 FloorWokeNight=0; // FLOOR-SLEEP-20261117: the last night a rest was broken for the night's floor (FS47Happenings::FloorWakeAt)
 bool bWokeForFloor=false; // FLOOR-MOTEL-20261117: the last rest broken was broken for the floor (WokeForFloor)
 // LOOP-DIRECTION-20261120: the floor's traces (saved "floorTraces"), the clock a rest was broken for the floor (until the floor's
 // thing has named itself), and the nights Dale has given the read and the errand (not saved: a Continue may hear them again)
 TArray<FFloorTrace> FloorTraces;
 double FloorWakeNamedFrom=-1;
 int32 ReadSaidNight=0,ErrandSaidNight=0;
 void StepDirection();
 void SaveDirection(const S47J::FObj& Out) const;
 void LoadDirection(const S47J::FObj& Saved);
 bool bTestEvening=false,bTestFirstPulse=false,bTestRules=false,bTestDayMore=false;
 // FIELD-SOURCES-20261114 trinn 2: TestFieldPlace's (-1: the world's), and the next walkie tick and the next click under the printer
 int32 TestPlace=-1;double PulseRadioIn=0,PulsePatchIn=0;int32 PulseRadioBand=-1;double PulseRadioSaid=1e9; // TEXT-CALM-20261115: the band the walkie last said the ticks in (-1 none), seconds since
 int32 ReviewWeek=0,Carried=0,StandbyTotal=0,LastPay=20,LastStandby=0;double LastStandbyClock=-1e9;
 // M7 (Tom, 9 November): the week the side money was counted for (1-based), what it has paid that week, and repairs for the next sheet.
 int32 SideWeek=0,SidePaid=0,Repairs=0;
 // T16-POWER-20261124: of Repairs, what a taking left (TakenRepair) and the sheet's word for it; saved as "takenRepairs", "takenRepairWhat".
 int32 TakenRep=0;FString TakenRepWhat;
 FString DeskLine;
 // ECON-FOLLOW-20261122 (s47.econ.FollowCardTime): the write-up's own sentence of the last card paid (S47EconFollow::CardTimeLine), empty for none.
 FString PaperLine;
 int32 DeskNight=0,DeskCards=0,DeskDayCards=0; // DAY-WORK-MORE-20261125: of DeskCards, the day surveys (never a third card's eyes)
 void DeskWork(const FJob& J);
 TSet<FString> Kit;
 // N1110 (PLAY-31-34): the control room's ceiling tubes that have gone out for good in this game (indices 2 to 7 of room.tubes; 0 and 1 are the
 // working light and never go). Saved "brokenTubes", absent = none; AS47Web::TubeLit keeps them dark through a power return, Continue and a change of area.
 TSet<int32> BrokenTubes;
 // PLAY-31-34 (14 November, Tom's «Vurder»): those of BrokenTubes that burned out of age (FS47Calm's tube_wear, from week 2): the day
 // shift puts new ones in at the next 08:00 (AddDay), and Dale says a dry word that evening (tube_wear_dale). Saved "wornTubes",
 // "tubeWornDay", "tubeRemarkDay"; absent = none.
 TSet<int32> WornTubes;
 int32 TubeWornDay=0,TubeRemarkDay=0;
public:
 // FLOOR-MOTEL-20261117: the last broken rest was the floor's wake (nothing of its own to tell: the generic wake only).
 bool WokeForFloor() const{return bWokeForFloor;}
 bool TubeBroken(int32 K) const{return BrokenTubes.Contains(K);}
 int32 BrokenTubeCount() const{return BrokenTubes.Num();}
 // True when it was whole until now. Only tubes 2 to 7.
 bool BreakTube(int32 K){return K>=2&&K<=7&&!BrokenTubes.Contains(K)&&(BrokenTubes.Add(K),true);}
 // N1110: the next N still-working tubes of 2 to 7, lowest first (what every sabotage puts out: {"beat":"tube","next":2}); nothing is changed.
 TArray<int32> NextTubes(int32 N) const{TArray<int32> Out;for(int32 K=2;K<=7&&Out.Num()<N;++K)if(!BrokenTubes.Contains(K))Out.Add(K);return Out;}
 // N1110: a pair of tubes from the store (PARTS STORAGE) puts back the last N that went out, highest first. Returns how many came back.
 int32 MendTubes(int32 N){int32 Mended=0;for(int32 K=7;K>=2&&Mended<N;--K)if(BrokenTubes.Remove(K)){WornTubes.Remove(K);++Mended;}return Mended;}
 // PLAY-31-34 (14 November): a tube burned out of age on shift day Day: dark as a broken one (TubeLit), until the day shift.
 bool WearTube(int32 K,int32 Day){if(!BreakTube(K))return false;WornTubes.Add(K);TubeWornDay=Day;return true;}
 bool TubeWorn(int32 K) const{return WornTubes.Contains(K);}
 int32 WornTubeCount() const{return WornTubes.Num();}
 // At the turn to shift day Day (08:00): the day shift replaces what burned out before it; returns how many. Dale remarks that evening.
 // REVIEW (14 Nov): bWatched, the player in the control room: nobody comes in while he is there, so a tube never relights by itself
 // in front of him; it waits until he has gone out (Step asks again; TubeWatched).
 int32 DayShiftTubes(int32 Day,bool bWatched=false){if(bWatched||WornTubes.IsEmpty()||Day<=TubeWornDay)return 0;const int32 N=WornTubes.Num();for(const int32 K:WornTubes)BrokenTubes.Remove(K);WornTubes.Reset();TubeWornDay=0;TubeRemarkDay=Day;return N;}
 bool TubeRemarkDue(int32 Day) const{return TubeRemarkDay>0&&TubeRemarkDay==Day;}
 bool TubeWatched() const; // the player in the control room (US47Audio::InControlRoom); false without a world
 // PT159-GEN-IDLE-20261121: a case test that must record on the standby generator is recording now (the set carries a load)
 bool GeneratorCaseRecording() const;
 void TubeRemarkSaid(){TubeRemarkDay=0;}
 static TSet<int32> TubesFrom(const TArray<double>& Saved);
 static TArray<double> TubesToSave(const TSet<int32>& Broken);
private:
 ERest RestPlace=ERest::Station;
 int32 TakenCount=0; // follows from the findings: an older save has it too, nothing new is stored
 bool LiveFlow() const;
 double WakeClock=0;
 int32 LampUsedLast=0; // N-33: the last night the lamp was used in the sleep (not saved: a Continue may allow one a week early)
 int32 SleepWalkNight=0; // N-86: the night of the last sleepwalk (saved: "walkNight"; once per taking)
 bool bDevSleepWalk=false; // N-86 F10 (not saved)
 bool SleepWalkTo(const FVector& Bed,double Clock); // N-86: put the player at the hall door and lay their prints; false: nothing moved
 bool bTestWake=false;
 bool WakeBefore(double Target,double& Out);
 struct FStoryRest
 {
  double WakeAt=-1;
  const TCHAR* Refusal=nullptr;
 };
 FStoryRest StoryRest(double Target,ERest Where) const;
 // WAKE-FOR-BEAT-20261127 (s47.tension.WakeForBeat): a rest at the station broken for a beat the player must feel (S47Tension::BeatWakeAt,
 // FS47Happenings::MustFeelBetween): where it stops (false: it does not), this night's count of such wakes, the drives heard meanwhile.
 bool BeatWakeBefore(double Target,double& Out,FString& OutId) const;
 void StepBeatWake(double Dt);
 int32 BeatWakeNight=0,BeatWakes=0;
 double BeatMotorsLeft=-1;
 int32 CrossPoint=0; double CrossSample=0;
 bool bCrossRunning=false,bShowEarlierJobs=false;
 TArray<FJob> Work;
 TMap<FString,FString> Findings;
 TMap<FString,int32> FindingDays;
 FS47FreeformCases Cases;
 void OpenCaseFor(const FString& FindingId);
 // LOOP-WHOLE-20261109, step 2: a record that answers the land's planned control: the trip camera read in the morning (its own frames
 // say yes or no) or a magnetometer reading at a place out there (also one already kept).
 void LandRecord(const FString& Id);
 void RecordCaseResult(FJob& J);
 void StepCaseReplies();
 // PLAN-CHECK-5 / P3 (S47PointOut.cpp, s47.case.PointOut): with the simple board, OUT ON THE LAND points out the day's place once a day
 // (FS47FreeformCases::SetPointed), pencilled on the map, said once.
 void StepPointOut();
 bool StationSealed() const;
 bool CaseObserved(const FJob& J) const;
 FString CasePrecondition(const FJob& J) const;
 // CASETEST-20261109: a broken condition stops the recording and keeps the plan on the same job; a relay fitted for the timing swap
 // goes back to the depot when its recording stops short; Continue observation prefers a case test that can be recorded now.
 void SpoilCaseTest(FJob& J,const FString& Why);
 void UnfitCaseRelay(const FJob& J);
 int32 ContinueJob() const;
 int32 CaseAwaitingChoice() const;
 void IngestObservations();
 int32 IngestedObservations=0;
 int32 OpsSection=0,ReceiverTab=0;
 TArray<S47FreeformOpsLog::FLine> OpsConsoleLines; // OPS-FREEFORM-20261203
 FString OpsCountedRow, OpsSeenRow; double OpsSeenAcc = 0, OpsSeenPaint = -1; // HORROR-CRIT3-20261203 (s47.hive.HonestNotice): the OPS log's foreign line last counted as seen, and how long the newest has stood in view
 FString OpsTypedRow, OpsTypeRow; double OpsTypeOpen = -1; uint32 OpsTypeEpoch = 0; // HORROR-CRIT4-20261203 (s47.hive.OpsType): the foreign row typed whole this session, and the one typing now (when it began, in which opening of the page)
 // RX-ACQUIRE-SKY-20261113: the job the chart's search is for, the job and state the receiver last chose its page for (a tab picked
 // by hand stays), when the page goes over to TUNE after a lock (real seconds; -1 none), and the sounds read once. None of it saved.
 bool bTestSky=false,bSkySoundsTried=false;FString SkyFixJob,SkyTabKey;double SkyHandAt=-1;
 void SyncSkyFix();void SkyChartStep(double Dt);void SkyHeld(FJob& HeldJob,bool bByHand,bool bCarried=false);bool CarrySkyFix(FJob& SkyJob); /* PT159-S6 */ public: static bool CarriesFix(bool bPointed,bool bHeld,bool bFoundOnTracking,bool bRuleLive,bool bPowered,bool bOnTarget,bool bSettled){return bPointed&&!bHeld&&bFoundOnTracking&&bRuleLive&&bPowered&&bOnTarget&&bSettled;} private:void StepSkyFix();
 void LoadSkySounds();void SkySound(uint32 Events,int32 Blip);
 FString SkyPrompt() const;
 // (RX-LOOK-20261113: the page reads the frame's feed, and fills the body height the frame tells it)
 TSharedRef<class SWidget> SkyPage(TSharedPtr<class SWidget>& KeysTo,TSharedRef<FS47RxFeed> Feed,TSharedPtr<float> BodyHigh);
 int32 DataRef=0; // D48-20261110 (D46-16): the reference the receiver's DATA page shows beside the take; not saved
 // D45-20261110: ARRAY STATUS's tab (0 STATUS, 1 MAINTENANCE) and the fault picked on MAINTENANCE; presentation only, never saved
 int32 StatusTab=0;FString MaintPick;
 FString LastPage[4]; // N1110 PC-WORLD-DISPLAY-04: the page each PC was last left on, shown on its idle glass; presentation only, never saved
 TSharedRef<class SWidget> MaintenancePage();
 FString MaintenanceLine() const; // the array PC's line across the room: "MAINTENANCE / 3 FAULTS / NEXT S-13"
 // CASES-OPS-20261109: the result sheets on the printer (FResultSheet), the case the next OPS visit opens on (-1: the overview), the
 // test whose sheet was last collected (its row is marked on the board), and whether the board's traces are folded (presentation only).
 TArray<FResultSheet> CaseSheets;
 int32 BoardLine=-1,FreshLine=-1,FreshTest=-1;bool bCaseDetails=false;
 int32 BoardPick=-1,BoardPickLine=-1; // D48-20261110: the test card selected on the board, and the case it belongs to (presentation only)
 void QueueResultSheet(int32 Line,int32 Test,const FString& Job);
 bool CollectResultSheet();
 int32 SheetIndex() const;
 TWeakObjectPtr<class UStaticMeshComponent> SopProp;TWeakObjectPtr<class AS47Web> SopScene;
 void StepSopCard();
 void StopSopCard();
 // TELEX-20261109: the sheets on the machine (the first feeds first) and the ones torn off, newest last; the paper on the machine and
 // its sound (not saved: built again from the sheets).
 TArray<FTelexSheet> TelexSheets,TelexTorn;
 TWeakObjectPtr<class UStaticMeshComponent> TelexPaper;TWeakObjectPtr<class AS47Web> TelexScene;
 bool bTelexMotor=false;int32 TelexStrikes=0;
 void StepTelex(double Dt);
 void StopTelex();
 void LoadTelex(const S47J::FObj& Saved);
 void SaveTelex(const S47J::FObj& Out) const;
 // LOOP-3-20261109: the array's own log, when each night record was kept, and what has been asked (S47FreeformMinute.cpp).
 TArray<FArrayMark> ArrayMarks;
 TMap<FString,double> NightClocks;
 TArray<FString> Asked; // newest last, at most MostAsked; the YES/NO records are the lasting mark (AskedSameMinute)
 TArray<FString> CoherencePaid; // PHOTO-LOOP-20261122 (PayNightCoherence): the night records whose landmark pay is paid, newest last
 // CRIT9: the list's chores that simply stop when done (the post, the truck, the feeder, the tank, the relay): by kind, the line last
 // open tonight, and the one gone from it since (shown ticked off until 08:00, as the note's header promises). In memory only.
 mutable TMap<FString,FString> ChoresOpen,ChoresDone;mutable int32 ChoresNight=0;mutable double ChoresClock=-1;
 mutable FString PickRow; // TASKS-TEN-20261113: the row the ladder's last answer is (ObjectiveRow)
 TArray<FDaleAsk> DaleAskList; // TASKS-TEN-20261113 (change 7)
 FString PinKey,PinText;int32 PinNight=0;bool bPinLive=false;double PinCheckAt=-1; // TASKS-TEN-20261113 (change 10)
 void StepPin();
 void StepDaleAsks();
 void LoadNotePlan(const S47J::FObj& Saved);
 void SaveNotePlan(const S47J::FObj& Out) const;
 void NoteChore(TArray<FS47Task>& Result,const TCHAR* Kind,const FString& OpenLine,const FString& DoneLine) const;
 double PrimeBefore=-1; // an older save: what came back before this clock is not asked again (-1: nothing to prime)
 int32 AskLook=-1;
 void NoteArrayRecord(const FString& Id,const FString& Text,bool bKeptNow=true);
 void LoadMinutes(const S47J::FObj& Saved);
 void SaveMinutes(const S47J::FObj& Out) const;
 // Tom, 9 November: the first case opens when its job is registered at OPS, not at the reel deck's RETAIN. True while the interval
 // case is not open and a reviewed pulsar comparison still waits for its registration: what the reel deck and the event retain then
 // does not open it (OpenCaseFor, Begin); RegisterComparison does (OpenFirstCase).
 bool FirstCaseHeld() const;
 bool OpenFirstCase(const FJob& J);
 TSharedRef<class SWidget> OpsShell(int32 Section,TSharedRef<class SWidget> Content);
 void PhotoDeskRows(TArray<TSharedRef<class SWidget>>& Rows);void PhotoPickSheet();
 bool FieldRecordDue(const struct FS47AlbumShot& P) const;bool PhotoDeskDue() const;
 FString PhotoPick;int32 PhotoPage=0;
 TArray<int32> MysterySteps;
 TArray<bool> Upgrades;
 FString Feedback, PhenomenonId;
 TArray<double> SavedAngles;
 bool bRestoreAngles=false;
 FJob* Job();
 bool bFirstTurnStripRead=false;
 const struct FS47Doc* FirstTurnStripDoc() const;
 void AddDay(int32 Number);
 void LapseExpiredReferences();
 int32 LapseUntakenCards(); // CHAIN-5-20261109: at the turn of the day (not TestAdvance) cards nobody began fall away
 void Changed(const FString& Text=FString(),S47Feedback::ETier Tier=S47Feedback::ETier::Info); // FEEL-TIERS-20261117
 void UpdateMysteries();
 bool PointReady() const;
 bool ReceiverReady() const;
 FString ReceiverNextAction() const;
 // RX-TABS-DUE-20261113 (Tom 13 Nov: the receiver tab to use next blinks): the receiver tab that holds the next step, read from the
 // same predicates and in the same order as ReceiverNextAction (and CanRecordControl after the take); -1 when there is nothing to do
 // at this receiver, or the step's tab is the one already open. Tabs: 0 ACQUIRE, 1 TUNE, 2 ARRAY, 3 RECORD, 4 DATA.
 enum ERxTab : int32 { RxAcquire=0, RxTune=1, RxArray=2, RxRecord=3, RxData=4 };
 struct FRxDueIn
 {
  bool bJob=false,bGated=false,bTutorialGate=false,bPower=true,bCaseWaits=false,bArrayBlocked=false;
  bool bPointReady=false,bSettled=false,bSky=false,bTuned=false,bCrossRunning=false,bCanControl=false,bDataAsk=false;
  bool bAnomalyAhead=false,bPlainTake=false,bRetain=false; // RX-ANOMALY-FLOW-20261113: the extra-tick take is RECORD's
  EJobStage Stage=EJobStage::New;int32 Open=-1;
 };
 static int32 RxDueTab(const FRxDueIn& In);
 int32 ReceiverDueTab() const;
 bool RxDataAsk(const FJob& J) const; // an unusual take on tape with its case open and comparisons left, its DATA page not yet seen
 FString RxDataSeenJob; // not saved: the job whose DATA page was opened
 mutable uint64 RxDueFrame=~0ull;mutable int32 RxDueCache=-1;
 // The OPS PC's DAILY WORK line is due while the job's next step is an OPS one there (confirm, register, compare): JobNextAction's own words.
 static bool OpsWorkDueFor(EJobStage Stage,const FString& Next);
 bool OpsWorkDue() const;
 bool EncodersAt(double Az,double El) const;
 void PointBeamControl();
 void CollectDuplicate();
 FString ControlSummary(const FJob& J) const;
 bool HasPower() const;
 bool RequirePower();
 double TargetAz() const;
 double TargetEl() const;
 double SourceSeconds() const;
 void PointCross();
 void StepWork(double Dt);
 void StepAudio(double Dt);
 // FIX-20261110 (Tom: the array PC has too little to do): the drive check. The left-hand PC runs every element's drive against a
 // dummy load, one after the other, and says what it heard: a relay that will not last the day (FaultDueLater: the fault the
 // station round catches with a relay in stock), one that is creeping for tomorrow, or nothing. Nothing new is decided here.
 void StartDriveCheck();void StepDriveCheck(double Dt);void FinishDriveCheck();
 double DriveCheckAt=-1;int32 DriveCheckDay=0,DriveCheckDish=-1,DriveCheckTone=0;FString DriveCheckResult;
 void TransportSound(); // FIX-20261110: the reel deck's motor, rewind, tape change and marks, heard
 bool bTransportPrimed=false,bTransportRun=false;int32 TransportSource=0;double TransportCursor=0,TransportMark=0;
 double ReceiverReception() const;
 // D45-20261110 (Tom: the target shows on the receiver only once the array has locked): how much of the source the receiver shows
 // and plays while the array comes round (wide, so it grows over the slew), and the largest dish error left. The recording and
 // its gate keep ReceiverReception, PointReady and Settle.
 double ReceiverApproach() const;
 double ArrayErrorDeg() const;
 void PrintJob(bool bPacket,bool bShow=true);
 // GAMEPLAY-LOOP-01: what StartAcquisition decides, without deciding it (Phen: the phenomenon it would carry; bOutThere: from the land).
 bool TakeAnomalous(const FJob& J,FString& Phen,bool& bOutThere) const;
 // LOOP-ANOMALY-ANY-CARD-20261113: whether J may carry tonight's out-there take (card 2 only before AnyCardFrom), and whether another
 // take tonight already does (decided while pointed, or recorded tonight with no instrument cause).
 bool OddCarries(const FJob& J) const;
 bool OutTakeTonight(const FJob& Except) const;
 // The take's decision kept on the job (FJob::TakeDecided): TakeAnomalous once, then what it said.
 void DecideTake(FJob& J);
 bool DecidedTake(const FJob& J,FString& Phen,bool& bOutThere) const;
 void RetainOriginal(FJob& J); // the original page kept as the take ends, with no chart to fetch
 bool ConfirmOnTape(FJob& J); // the reel deck's one listen: marks the ticks if they are not, keeps the review, registers a plain anomaly (REEL-DIRECT-20261114)
 // Critic 12 Nov: an extra-tick take waiting for its one listen at the deck; and the deck threading the oldest of them when the
 // selected job is not one (OpenAudio, OpenTapePanel).
 void FollowTapeJob();
 double AnomalyAge=0;FString AnomalyAgeJob;bool bAnomalyBeeped=false; // seconds the anomaly condition has held for this take (not saved)
 void StepAnomalyReveal(double Dt);
 FString DetectedJob; // the job whose ANOMALY DETECTED was last said aloud (once a take; not saved)
 void SetPanel(TSharedRef<class SWidget> Widget,bool bLive=false,bool bAudio=false);
 // KeysTo (RX-ACQUIRE-SKY-20261113): the widget on the page that has the keys first; none: the page itself, as before.
 void OpenTerminal(int32 Screen,const FString& Title,TSharedRef<SWidget> Body,bool bLive=false,TSharedPtr<SWidget> KeysTo=nullptr);
 // RX-LOOK-20261113: OpenTerminal's two halves, for a screen that brings its own frame (the receiver's, S47FreeformTerminal::RxFrame).
 bool TerminalBegin(int32 Screen,const FString& Title);
 void TerminalShow(int32 Screen,TSharedRef<SWidget> Content,bool bLive,TSharedPtr<SWidget> KeysTo,bool bOwnKeyRow);
 void OpenWaitConfirmation(double Target);
 FS47Profile EffectiveProfile(const FJob& Job) const;
 FString JobLine(const FJob& J) const;
 FString Reference(const FJob& J) const;
 static FS47Profile Profile(int32 Source);
};
