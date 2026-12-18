#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47DaleLights.h"
#include "S47Obj.h"
#include "Widgets/SWidget.h"
class FS47Group;
class UPointLightComponent;
class US47Main;
class AS47Web;
class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
struct FS47Doc;
struct FS47MapView;
class FS47DaleVoice;

// Freeform only (Tom, 7 November: "Forrige nattvakt: Reyes fra Story mode"). Why be at SARO, why build it up, why not just leave:
// Ward's review, thirty days out; the operator before you, whose locker, notes and survey tags are still here; Mara Ortiz's wagon on
// the flat; and a board by the lockers where you can hang your keys and go. Everything is the outside of what happened: text in
// S47PredecessorText.cpp, and its self-test refuses the far side. Saved under "predecessor"; a save from before it picks it up
// on load, its own calendar untouched, with a letter that says so. Nothing here takes away an original or a photograph.
namespace S47PredecessorText{struct FBark;struct FBookStep;}
class FS47Predecessor;
// -S47Freeform -S47AssessMonthTest=routine|investigator|taken|taken-again|cases, with -UserDir=/tmp/...: thirty days through the real StepNews, the
// post, the letter and the closing (S47AssessMonthTest.cpp). Does nothing without the flag.
struct FS47AssessMonthTest{static void Step(FS47Predecessor& P,double Dt);};
class FS47Predecessor
{
 friend struct FS47AssessMonthTest;
public:
 explicit FS47Predecessor(US47Main* Main):M(Main){}
 enum class EOutcome:uint8{None,Stays,KnowsEnough,ClosedOriginals,ClosedNothing,Gone};
 // What the assessment goes by: only what really happened in this game.
 // Clean: filed jobs whose recording was tuned well enough to read (critic, 8 November: quality and cases, not a count of cards).
 // Land: kinds of record kept from the land at night (the night's events, FS47Happenings), which count a little toward staying.
 // Logs: night logs her office has initialed (FS47NightLog, NIGHTLOG-20261108): a station that reports its nights counts a little.
 // Tapes: cassettes played back with something on them nobody heard out there (FS47Tape, TAPE-20261108): what she can send on.
 // Trust: what her office makes of the weekly reports (FS47WardReport, WARD-REPORT-20261108): whole ones raise it, a lie found out lowers it.
 // M7 (9 November): Concluded counts only a line with something behind it (FS47FreeformCases::Supported); a mystery filed on
 // nothing is Guessed, and counts for nothing. Photos: prints made in the camera, not enlargements of them. Reprieved: the times
 // taken when "Not yet" gave the nights back; only a taking after that sends somebody else.
 // EVIDENCE-DOSSIER-20261113 slice 3: Archived, of the near three, how many are FILED each in a file of its own (FS47Dossier::KindsFiled):
 // one point for two, two for all three (Tom, 13 November; S47Dossier::WardPoints). The threshold of PointsToStay is unchanged.
 // LOOP-R4A-20261117: bWhole, the worn array mended to its far branch (27 of 27, FS47ArrayWear "far"): two points (Points).
 struct FTally{int32 Filed=0,Clean=0,Concluded=0,Dishes=27,Arrears=0,Originals=0,Photos=0,Known=0,Taken=0,Land=0,Logs=0,Tapes=0,Trust=0,Guessed=0,Reprieved=0,Field=0,Archived=0,Kept=0,OddSent=0,KeptFiled=0,KeptClean=0,Evidence=0,WeekMarks=0;bool bWagon=false,bGap=false,bWhole=false,bOldEvidence=false,bBook=false;};
 // STORY-REST-20261201 (STORY_ANALYSE T3): bBook, Reyes's notebook handed to the deputy ("talk_deputy_book"); with bWagon one point each
 // toward the month (ReyesPoints, s47.story.Rest1201).
 // STANDING-20261124 (s47.econ.EvidenceStanding, FS47FreeformSession::EvidenceStanding): Evidence, the month's standing marks counted under
 // each week's cap (StandingCounted); WeekMarks, the marks of the last whole week (her Monday note's); bOldEvidence, a save from before
 // the marks were kept, whose photographs and land records count at least as before; KeptFiled and KeptClean, of Filed and Clean, the
 // originals kept at the station: she never sees them, so with the switch on they count nowhere in the points (Points).
 // CASES-WARD-20261124 (s47.ward.OriginalsEarly): Kept, the originals the operator kept at the station after ROUTING 7's telex of week
 // three (FS47FreeformSession::FJob::Routed 2); not in Originals, which are those that went up. OddSent: of Originals, the odd takes. Always 0 with the switch off.
 // CHAIN-2-20261109: Field, of the cases carried through, those with something brought in from out there (FS47FreeformSession::
 // CaseFromField); FieldToStay of them, or the station is not kept, however good the rest. The Monday note has the line every week.
 static constexpr int32 FieldToStay=1;
 // CasesToStay: routine alone does not keep the station (M7): the county wants at least one case carried through. LogsForPoint: the
 // night sheets count once, a little. CarriedWarn: from here Ward names the limit of the carried line in her own words.
 static constexpr int32 FiledFloor=10,PointsToStay=6,KnownEnough=10,TakenTooOften=3,FirstAssess=30,NoticeDays=7,CasesToStay=1,LogsForPoint=15,CarriedWarn=40,InspectorAfter=24,PayReplyDays=3;
 // LOOP-R11A-20261117 (critic: days 15 and 22 crowded, 27 to 29 empty): the inspector writes on day 25 (was 22).
 static constexpr double CleanQuality=.6;
 // M7, weeks three and four (S47PredecessorLate.cpp): the late cases from LateCaseDay, somebody gone from a post in town between
 // PostFrom and PostUntil when nobody has gone since AwayRest days (only with s47.late.ForcedPost 1: Tom said no to a forced
 // disappearance on 22 November, A6 (3)), the Sky Watch's bulletin from LateCaseDay (from BulletinBy
 // whatever the van saw), wagon 23's trip meter from LateTripDay, and the thermos's letter ThermosReplyDays after it went.
 // M7-SPREAD-20261113 (M7): the bulletin by day 13 (its minute the night of day 15, not 17); LOOP-R11A-20261117 (the month's critic: day
 // 15 is crowded since week two's round moved to 11 to 14) by day 15 again, its minute the night of day 17; and a late case nobody has gone to see
 // opens at the rack, the receiver log printing by itself, from PostOpenBy (somebody gone since an earlier day) and from RakedOpenBy
 // (the military in the last three nights, gone, and their ground not read): StepLateRack, LateRackDue.
 static constexpr int32 LateCaseDay=12,PostFrom=15,PostUntil=20,AwayRest=7,BulletinBy=15,LateTripDay=15,ThermosReplyDays=3,PostOpenBy=12,RakedOpenBy=18;
 static_assert(PostOpenBy>=LateCaseDay&&RakedOpenBy>=LateCaseDay&&BulletinBy>=LateCaseDay,"never before the late cases' own day");
 // What the station can show the county: cases carried through, the array mended, records that can be read, a few photographs,
 // and the work, which counts once it is there and no more for being piled up.
 static int32 Points(const FTally& T);
 static EOutcome Decide(const FTally& T);
 // M7: the third stretch of lost time is answered the morning after it is noticed (TakenWarning said so), not on the assessment day;
 // after "Not yet" only a further one does it. NoticedDay: the day it was first seen (0: not yet).
 static bool GoneDue(int32 Taken,int32 Reprieved,int32 NoticedDay,int32 Today){return Taken>=TakenTooOften&&Taken>Reprieved&&NoticedDay>0&&Today>NoticedDay;}
 // LOOP-GONE-LEGIBLE-20261113 (→ M7): the letter of hers that says the rule (StepWarnings): "ward-hours" after the first stretch of lost
 // time, "ward-taken" after the second; none once the third is in, and none after "Not yet". The rule and its rates are as they were.
 static FString WarnLetter(int32 Taken,int32 Reprieved){return Taken>Reprieved&&Taken>=1&&Taken<TakenTooOften?FString(Taken<TakenTooOften-1?TEXT("ward-hours"):TEXT("ward-taken")):FString();}
 static const TCHAR* NameOf(EOutcome O);
 static EOutcome OutcomeOf(const FString& Name);
 FTally Count() const;

 // Clock (N-29): the world clock the game is loaded at; a saved task of Dale's past its time is dropped (below 0: not known, kept).
 void Begin(const S47J::FObj& Saved,bool bOlderGame,int32 Today,double Clock=-1);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const;
 bool Live() const;

 bool Found(const FString& Id) const{return Seen.Contains(Id);}
 bool Heard(const FString& Id) const{return HeardOf.Contains(Id);}
 int32 Known() const;
 int32 AssessmentDay() const{return AssessDay;}
 EOutcome Result() const{return Outcome;}
 bool HasLeft() const{return bLeft;}
 bool Ringing() const{return bRinging;}
 // Dr. Ward keeps office hours (WARD-PHONE-20261108): no call to or from her from 21:00 until 08:00. Her letters, sheets and
 // answers wait in the tray and are told the next morning. Clock: the Freeform world clock in seconds.
 static bool WardHours(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H>=8.&&H<21.;}
 bool WardAvailable() const;
 // LOOP-R11A-20261117 (critic: the assessment came at any hour, by post): she decides on the day, in her hours, never at night;
 // the morning of it she rings the operations phone first, and her letter follows (AssessSteps: "call", then "letter"). The day
 // itself is FirstAssess, as it was. bMuted: the outcome told at once (EOutcome::Gone), the letter only.
 static bool AssessDue(int32 Today,int32 AssessOn,double Clock){return Today>=AssessOn&&WardHours(Clock);}
 static TArray<FString> AssessSteps(bool bMuted){return bMuted?TArray<FString>{TEXT("letter")}:TArray<FString>{TEXT("call"),TEXT("letter")};}
 static FString AssessCall(bool bByPost);
 // LOOP-R11A-20261117 (review): the operations phone rings only for a player in the building, not driving, and not over another ring
 // (the rule of Dale's slip); otherwise no ring and no call, only a word that a message waits at SARO, and the letter as ever.
 static bool AssessRings(bool bAtSaro,bool bDriving,bool bRinging){return bAtSaro&&!bDriving&&!bRinging;}
 static FString AssessNotice(bool bRings,bool bByPost){return bRings?AssessCall(bByPost):FString(AwayNotice());}
 static const TCHAR* AwayNotice(){return TEXT("A message from Dr. Ward's office is waiting at SARO.");}
 // TOMTEST-20261125 (Tom heard the control room phone and read "The control room phone is ringing." at the Alderete barn, about 500 m
 // off: SARO's area is the whole open land round it). With s47.phone.RingEarshot (m, 40) a ring is heard and told only within that of
 // the phone (in the building or in the yard by it), with a few metres more to stay heard once in it (no flutter at the edge); away, the
 // phone rings unheard and the "nobody answered" path is as before. Earshot 0: as before, anywhere in SARO's area.
 static bool InEarshot(double DistM,double Earshot,bool bWasHeard){return Earshot<=0||(DistM>=0&&DistM<=Earshot+(bWasHeard?5.:0.));}
 // LOOP-R12A-20261117 (Tom, 17 November: «tydelig»): after the assessment letter is read, the morning after, one telex from MERIDIAN /
 // ROUTING 7 that says it plainly: the contract sits above Ward's office, it collects the array's originals that match no known source,
 // and April 1 to 13 went to it in full. By outcome (Stays: the contract goes on; a closing one: the originals collected on schedule
 // before the station shuts), coloured by the Account 7 check (FS47SaroKnows::FState::Check: 0 none, 1 or 3 cashed, 2 kept). Never
 // after "Gone". Once ("routing7" in Seen); ReadDay: the day the letter was first read (saved "readDay"; an older save: its AssessDay).
 static bool RoutingDue(EOutcome O,bool bRead,int32 ReadOn,bool bSent,int32 Today,double Hour){return O!=EOutcome::None&&O!=EOutcome::Gone&&bRead&&!bSent&&ReadOn>0&&Today>ReadOn&&Hour>=8;}
 // bClosed: the closing order has already taken effect (StationClosed): past tense. Check 1: cashed, not yet presented; 3: presented.
 static FString RoutingText(EOutcome O,int32 Check,const FString& AssessOn,const FString& CloseOn,bool bClosed=false,int32 YouStage=0);
 // N-75 (s47.ward.YouOnFile): YouStage 0 none, 1 OUTLINE, 2 MARKS, 3 HABITS (S47Dossier::EStage). Ward's one paragraph (empty with no sheet that has a light on it; 47 is written 48),
 // ROUTING 7's point 7 (empty with no file), the count from the sheets she has had, the stage now (0 with the cvar off), and F10's one-line report.
 static FString YouParagraph(int32 Nights,int32 Stage);
 static FString RoutingYou(int32 Stage,EOutcome O,int32 Num=7); // Num 6 when the telex has no point 6 (Check 0)
 static FString YouLetter(int32 Nights); // the letter's paragraph, empty with the cvar at 0
 static int32 YouNights(const class FS47NightLog& Log);
 static int32 YouStageInt();
 static FString YouNote(class US47Main* Main);
 // LOOP-R12A-20261117 (Tom: «rulletekst, deretter continue mulighet»): the end credits (SS47Ending's roll, as Story's) once the letter
 // is read, at a calm moment (at SARO, by day, nothing open, nothing on), then a Continue page back into the same game: nothing is
 // reset; a closing outcome keeps its notice and its closing. Never after "Gone" or with the keys on the board. Once ("end-credits").
 // Review (round 12a): only once ROUTING 7's telex is out (bRouted), so that the plain word comes first. bCalm: CreditsCalm.
 static bool CreditsDue(EOutcome O,bool bRead,bool bSeen,bool bLeftKeys,bool bRouted,bool bAtSaro,double Hour,bool bCalm){return O!=EOutcome::None&&O!=EOutcome::Gone&&bRead&&!bSeen&&!bLeftKeys&&bRouted&&bAtSaro&&Hour>=8&&Hour<19&&bCalm;}
 // Nothing open or running: no page, no scripted beat, no pause, no drive, no phone ringing, nothing hunting or visiting the player,
 // no lost time under way, no big night on, and not in the middle of Dale's array run.
 static bool CreditsCalm(bool bModal,bool bOneAtATime,bool bPaused,bool bHeld,bool bDriving,bool bRinging,bool bThreat,bool bRolling,bool bSalute){return !bModal&&!bOneAtATime&&!bPaused&&!bHeld&&!bDriving&&!bRinging&&!bThreat&&!bRolling&&!bSalute;}
 // LOOP-R13B-20261117: ROUTING 7's telex is read once it is off the machine (torn off into the notebook): queued is not enough.
 static const TCHAR* RoutingDoc(){return TEXT("telex-routing7-after");}
 // Never torn off: two days after the letter was read the credits may come all the same (ReadDay+2), so that they are never lost.
 static bool RoutingRead(bool bQueued,bool bOnMachine,int32 ReadDay=0,int32 Day=0){return bQueued&&(!bOnMachine||(ReadDay>0&&Day>=ReadDay+2));}
 // LOOP-R13B-20261117: the roll closed before its end by the pause menu (or a lost focus) is not seen, and rolls again; closed any
 // other way, or ended, it is. The score stays paused while the pause menu is over it.
 static bool CreditsClosedSeen(bool bEnded,bool bPausedByMenu){return bEnded||!bPausedByMenu;}
 static bool CreditsScoreResumes(bool bPausedByMenu){return !bPausedByMenu;}
 // Review (round 13b): the score paused by the roll comes back once no roll is open and the pause menu is gone (Step).
 static bool CreditsScoreDue(bool bPausedByCredits,bool bRollOpen,bool bPausedByMenu){return bPausedByCredits&&!bRollOpen&&!bPausedByMenu;}
 static FString AfterCreditsText(EOutcome O,const FString& CloseOn,bool bClosed=false);
 // ---- CASES-WARD-20261124 (S47CasesWard.cpp) ----
 // s47.ward.Ledger: the Monday note's five conditions of Decide as plain lines the player can act on, the points as a word.
 static bool LedgerOn();
 static FString LedgerText(const FTally& T);
 static const TCHAR* PointsWord(int32 Points);
 // STANDING-20261124: the points the evidence brought (pure; used by Points with the switch on), and the ledger's second line on what moved
 // it in the week ("Mostly on the strength of what came in from the land."); empty with the switch off.
 static int32 EvidencePoints(const FTally& T);
 static FString MovedLine(int32 WeekMarks);
 // s47.ward.OriginalsEarly: ROUTING 7's telex at the turn into week three (day 15; day 16 with s47.story.Routing16), worded without the verdict; after it, the
 // originals are a choice (FS47FreeformSession::OriginalChoiceLive), and the telex after the assessment is not sent again.
 static bool OriginalsEarlyOn();
 static const TCHAR* EarlyRoutingDoc(){return TEXT("telex-routing7-early");}
 // TOM-1127-23 (Tom 27 Nov, 30-nattershistorien runde 2): s47.story.Routing16 (1) the early telex on day 16 (OpensOn+15), so the
 // middle of the month is one picture (night 15 the light outside the house, day 16 ROUTING 7); 0 = day 15 (OpensOn+14), as before.
 static bool Routing16On();
 static int32 EarlyRoutingLead(bool bDay16){return bDay16?15:14;}
 static bool EarlyRoutingDue(bool bOn,EOutcome O,bool bSent,int32 Today,int32 OpensOn,double Hour,bool bDay16=false){return bOn&&O==EOutcome::None&&!bSent&&Today>=OpensOn+EarlyRoutingLead(bDay16)&&Hour>=8;}
 // TENSION-20261127 slice 1b (s47.tension.Credits, STORY_ANALYSE T5): bSplit leaves point 4 (April 1 to 13) out; it comes after the
 // assessment as its own telex (Part4Doc, Part4Text), the morning after the letter was read. Sent so, "routing7-split" is in Seen.
 static FString EarlyRoutingText(int32 Check,const FString& AssessOn,bool bSplit=false);
 static const TCHAR* Part4Doc(){return TEXT("telex-routing7-part4");}
 static FString Part4Text(EOutcome O,const FString& AssessOn);
 // TOM-1127-23: s47.story.Part4After (1) point 4 comes AFTER the end credits: the credits no longer wait for it (they roll after the
 // assessment night as s47.tension.Credits has them), and point 4 is queued the morning after the roll was seen (CreditsDay), as a
 // sting once Continue has taken the player back into the game. 0 = as before: the morning after the letter, the credits waiting for it.
 static bool Part4AfterOn();
 static bool Part4AfterCreditsDue(bool bSplit,bool bSent,bool bOutcomeLive,bool bCreditsSeen,int32 CreditsOn,int32 Today,double Hour){return bSplit&&!bSent&&bOutcomeLive&&bCreditsSeen&&CreditsOn>0&&Today>CreditsOn&&Hour>=8;}
 // The credits wait for point 4 only when it was kept back and does not come after them.
 static bool CreditsWaitForPart4(bool bSplit,bool bAfterRoll){return bSplit&&!bAfterRoll;}
 // STORY-REST-20261201 (STORY_ANALYSE T3, T4; TEKST_KRITIKK 8): s47.story.Rest1201 (1). What was found of Reyes counts toward the
 // month (ReyesPoints: wagon 23 found, the notebook with the deputy, one point each) and Dr. Ward says so; her line has three topics on
 // MERIDIAN once its traces are met (Meets "meridian:contract", "meridian:ahead", "meridian:all"); Dale's plain evening reply on the
 // walkie is one of his recorded ones without "the amber is normal" (NoAmber). 0 = as before.
 static bool Rest1201On();
 static int32 ReyesPoints(const FTally& T){return Rest1201On()?(T.bWagon?1:0)+(T.bBook?1:0):0;}
 static FString NoAmber(const FString& Said,const FString& Last);
 // One or two sentences for the letter and the page after the credits: sent up, kept, or both. Empty before the early telex.
 static FString OriginalsSaid(int32 Sent,int32 Kept,bool bAfter);
 bool EarlyRouted() const{return Seen.Contains(TEXT("routing7-early"));}
 // review 24 Nov: the telex after the assessment counts as sent ("routing7"); but a save that had the early one (s47.ward.OriginalsEarly
 // 1) and goes on with the switch at 0 is owed it once, after the assessment as before ("routing7-late" when it came).
 bool RoutingSent() const{return Seen.Contains(TEXT("routing7"))&&(OriginalsEarlyOn()||!EarlyRouted()||Seen.Contains(TEXT("routing7-late")));}
 void StepEarlyRouting();
 static bool CasesWardSelfTest(TArray<FString>& Lines);
 bool CreditsRolling() const{return Ending.IsValid();}
 int32 TrayCount() const{return Tray.Num();}
 // Whether this paper of hers waits unread in the OPS tray (ReadDoc takes it out).
 bool InTray(const FString& Id) const{return Tray.Contains(Id);}
 bool RadioOn() const;
 // The closing order has taken effect: the county power is off, the array stowed, the truck the district's.
 bool StationClosed() const{return bClosed;}
 int32 ClosingDay() const{return CloseDay;}
 // The assessment letter has been read: until then OPS says only that it is made (M7: the status does not give it away).
 bool OutcomeRead() const{return bOutcomeRead;}
 // SARO kept open and the letter read: the station's own finale has happened or is due (StepKept).
 bool KeptOpen() const{return Outcome==EOutcome::Stays&&bOutcomeRead;}

 // OPS: what lies in the tray, the keys, and the station's status. SARO: UNDER REVIEW.
 // More: the session's own papers for the same tray (CASES-OPS-20261109: the morning's case replies), after Ward's and Reyes's.
 void OpsRows(TArray<TSharedRef<SWidget>>& Rows,const TArray<TSharedRef<SWidget>>& More=TArray<TSharedRef<SWidget>>());
 void OpsKeys(TArray<TSharedRef<SWidget>>& Rows);
 FString StatusLine() const;
 FString AccountLine() const;
 FString TaskLine() const;
 FString ReviewLine() const;
 // The records room: April's binder has a gap in it.
 FString ArchiveLabel() const;
 void OpenGap();
 // The control room's phone. False: nothing to do with it.
 bool UsePhone();
 // A person in Caliche: in Freeform they speak to you, and you are not Reyes. True when handled.
 bool Talk(const FString& Who);
 // NPC-TALK-20261124 (s47.npc.TalkOnBody): the same talk with Who met away from their post (on the street, at the pumps, on the way
 // home): Narration in place of the post's own (the window, the door, the counter), and only the topics told without a hand on
 // anything at the post (those with no narration of their own); those wait for the post.
 bool TalkAbroad(const FString& Who,const FString& Narration);
 void OpenLocker();
 void OpenWagon();
 void OpenKeys();
 void OpenAssessment();
 void OpenLeft();
 // Back: "locker" or "wagon" to come back to it when the page is put down.
 void ReadDoc(const FString& Id,const FString& Back=FString());
 // MAILBOX-20261108: Dr. Ward's papers come by post (FS47Mail): her letter, the Monday sheets, the warning and the assessment go into
 // the box at the road, or straight into the OPS tray where a game has no post. bNow: in the box already (the first letter).
 void Send(const FString& Id,bool bNow=false);
 // Taken out of the box: into the OPS tray as before, where TaskLine, OpsRows and the review look for them.
 void FromMail(const FString& Id);
 // In the box at the road, not yet taken out.
 bool InMailbox(const FString& Id) const;
 FString PaperTitle(const FString& Id) const;
 // The paper's word of something out on the land (the Ledger's search story: wagon 23).
 void HearOf(const FString& Id){Hear(Id);}
 void FillMap(FS47MapView& View) const;
 // T16-17 (→ M3/M7, "the Reyes trail ends in a letter"): Reyes's own notebook through the month (S47PredecessorBook.cpp,
 // S47PredecessorText::Book). PlaceRows: what a place's panel (FS47Places::Panel) shows of it there, a page due or one read before;
 // PlaceNews: a page lies there unread now, so the panel does not say "nothing new". BookDue: that step can be had today.
 void PlaceRows(const FString& Place,TArray<TSharedRef<SWidget>>& Rows);
 bool PlaceNews(const FString& Place) const;
 bool BookDue(const FString& Doc) const;
 // Pure: whether a step is open, with what has been read (Have) on the trail's day (1 the day it opens).
 static bool BookOpen(const S47PredecessorText::FBookStep& S,const TSet<FString>& Have,int32 TrailDay);
 // How many of the notebook's pages have been read (the folder and the sign-out card are not pages).
 int32 BookPages() const;
 // World position (x,z) of a thing out on the land or at the station, for the developer's menu and the tests.
 bool WorldSpot(const FString& Id,FString& OutArea,double& OutX,double& OutZ) const;

 // Developer's menu and tests: nothing here is saved in a developer run.
 void TestOn();
 void TestLetter();
 void TestWeek();
 void TestRing();
 // Dale's next due line over the walkie, whatever the day. False: none is due.
 bool TestBark();
 // Dale hails on the walkie now, with his next due line or a word of his own once it is answered. False: no set, or not on 1.
 bool TestHail();

 // WALKIE-USE-20261108: Dale on the walkie when the player calls him on channel 1. What comes back ("DALE: ..."), or empty: he
 // does not answer. Angry and short, by the hour and by what the player is doing; a line of his that is due comes first.
 FString AnswerWalkie();
 // DALE-ORBHINT-20261124: the low lights seen now (in view or close at the array, startled, or one away on the land): Dale's word on them
 // if he is called soon after (S47DaleLights).
 void LightsSeen(double Clock,bool bAway){S47DaleLights::Seen(Lights,Clock,bAway);}
 // WALKIE-NOISE-20261124: a call of the player's carried to something out there this night: his warning the next time he is reached.
 void WalkieCarried(int32 Night){NoiseNight=Night;bNoiseOwed=true;}
 // CB-WALKIE-20261108: a stranger's report as Dale passes it on over the walkie ("DALE: ..."). Empty when there is no Dale here.
 FString RelayLine(const FString& Tip) const;
 // The district's service band (the walkie's channel 2): wagon 23's open carrier, while its radio is on, in its part of the
 // land. Empty: nothing on it. The first time it puts the wagon on the map, as the CB's talk of it does.
 FString ServiceBand();
 // DALE-SCEN-20261125 (S47ScenLive): wagon 23 standing with its set keyed open (as ServiceBand hears it: the game live, the radio not
 // switched off today, nobody gone), once the player has found or heard of it; where it stands, road-local. False: not now.
 bool WagonOpenAt(double& OutX,double& OutZ) const;
 // What Dale's answer goes by. Hour: the Freeform clock's, 0 to 24. SinceLast: world-clock seconds since he last answered.
 // bAtAsk: the player is at the place of what he last sent them to check, and he has not had his word there yet (DALEHINT).
 struct FDaleCall{double Hour=20;bool bDriving=false,bInside=false,bAtStation=false,bFarOut=false,bMissed=false,bLostTime=false,bArrayDown=false,bAtAsk=false;double SinceLast=1e9;int32 Answered=0;};
 // The id of his reply in S47PredecessorText::WalkieLines(), or null: nobody at his bench, or he has had enough. "ask": his word for
 // the place he sent the player to (S47PredecessorText::AskLine), before any grumble but "enough", and never to one at the wheel.
 static const TCHAR* DaleReply(const FDaleCall& C);

 // DALEHINT-20261117 (Tom, 17 November): what Dale last sent the player to check over the walkie (a report he passed on, a mission's
 // first call): its kind (a key of S47PredecessorText::AskLines), the event place's id and region, where (road-local metres, the
 // place or the thing found at it) and how near counts. One at a time, the latest; it lapses at noon after it was said (Until), and
 // is had once: called from there, he says his word for it, and a second call gets his grumble. Not saved (as his answers today).
 // EVENTS-WAIT-20261127 (s47.events.WaitForPlayer, S47EventsWait.h): as a task it is out until DueBy (90 game minutes after it was said, or dawn if sooner, S47EventsWait::TaskDueBy;
 // 0 with the switch off: Until), the player reaching the place (bReached) or his word there (bSaid); bLapsed: past DueBy, told once.
 struct FDaleAsk
 {
  FString Kind,Place,Region,Title;
  double X=0,Z=0,Radius=45,Until=0,DueBy=0;
  bool bSaid=false,bReached=false,bLapsed=false,bFieldLead=false;
  bool IsSet() const{return !Kind.IsEmpty();}
 };
 // An ask at an event place (FS47EventPlaces), or at a thing near one when bAt (SiteX, SiteZ). Empty Kind: no such place, or a place no
 // word is given for (the flat-top rock is the late mission's: nothing is said about it).
 static FDaleAsk AskAt(const US47Main* InMain,const TCHAR* Kind,const FString& PlaceId,bool bAt=false,double SiteX=0,double SiteZ=0,double Radius=0);
 // Pure: noon after a world clock (a clock before 08:00 belongs to the night before: that same day's noon).
 static double NoonAfter(double Clock);
 // Pure: the ask still holds at this clock and is not yet had; and the player (road-local) is inside its radius.
 // N-29 (s47.save.DaleTask): the task in a save ("daleAsk") and back; false: none, malformed, or past its Until at Clock (>=0).
 static S47J::FObj AskSave(const FDaleAsk& A);
 static bool AskLoad(const S47J::FObj& O,double Clock,FDaleAsk& Out);
 static bool AskHolds(const FDaleAsk& A,double Clock);
 static bool AtAsk(const FDaleAsk& A,double Clock,const FVector2D& Player);
 // A delivered lead can take the task slot once the existing task is reached, resolved or expired.
 static bool NoteAsk(US47Main* InMain,const FDaleAsk& A);
 // For FS47FieldRadio::Report's OnHeard: remembers the ask once Dale has really passed the report on, then calls Then.
 static TFunction<void()> WillAsk(US47Main* InMain,const FDaleAsk& A,TFunction<void()> Then=nullptr);
 const FDaleAsk& Ask() const{return Asked;}
 const FDaleAsk* ActiveAsk(double Clock) const{return TaskOpenAt(Asked,Clock)?&Asked:nullptr;}
 // EVENTS-WAIT-20261127: pure, the task is still out at this clock (set, not had, not reached, before DueBy or else Until).
 static bool TaskOpenAt(const FDaleAsk& A,double Clock);
 // The same for his last task now, the player's place read first (inside its radius: reached, and logged once; past due: lapsed).
 bool TaskOpen(double Clock);
 void TestAsk(const FDaleAsk& A,double Clock){Asked=A;if(Asked.Until<=0)Asked.Until=NoonAfter(Clock);Asked.bSaid=false;}
 void TestOutcome(EOutcome O);
 void TestLeave();
 void TestAssessNow();
 void TestFound(const FString& Id);
 void TestHear(const FString& Id){Hear(Id);}
 bool TestRadioOff();
 void TestReset(){Outcome=EOutcome::None;bOutcomeRead=false;}
 // M7, weeks three and four (S47PredecessorLate.cpp), for F10 "Late cases (M7)": "post" somebody in Caliche gone now, "bulletin" the
 // Sky Watch's sheet in the box now, "minute" its burst due a minute from now, "trip" wagon 23 as on day 15 with the call-out read,
 // "thermos" the attendant's talk had, "reply" the thermos's letter due now. Why: what was done. False: not in a Freeform game.
 bool TestLate(const FString& What,FString& Why);
 // Where a late case's place is now (F10's Go): "post" the post of whoever is gone, "cairn", "rack". False: nowhere to go.
 bool LateSpot(const FString& What,FString& OutArea,double& OutX,double& OutZ) const;
 // The world clock of the Sky Watch's printed minute; 0 until the bulletin is posted.
 double MinuteClock() const{return LateMinuteAt>0?LateMinuteAt:LateBulletinDay>0?double(LateBulletinDay+2)*86400.+50*60.:0;}
 // ---- ROOM6-FREEFORM-20261122 (A9, Tom 22 November: «Rommet åpnes etter uke 3. Det er Reyes' rom med sporene hans, og du åpner det med
 // en nøkkel fra Caliche»; S47PredecessorRoom6.cpp) ----
 // Behind s47.motel.Room6 (1). The morning after night 21 the shop man on Main posts the station one of his postcards: he has kept a
 // key of Reyes's in his till since April. He hands it over at his counter (FS47TownUse::OpenSouvenir, Room6ShopRows) or on his stoop
 // (his talk "key"). It opens room 6 at the Sierra Motor Court by its own door and leaf (US47World::GoRoom6), where Reyes's traces are
 // read as papers of the trail (ReadDoc: a field record each through RecordEvidence, the cards on the wall a lead on the land), the
 // first visit pencils one line in the notebook, and the lit window seen from the road (s47.m1.Room6Seen) is the set left on in there.
 // The room has a place to hide (FS47Hide, under the table by the window) and a way out besides the door (the bathroom window, onto the
 // court's back road: US47World::LeaveRoom6To). Nothing of it counts toward Ward's review (Known). All of it is in Seen: r6_card_sent,
 // r6_card, r6_key, r6_open and the traces' papers; an older save has none of them and is offered the key from day 22 like any game.
 // 0: as before (room 6 shut in Freeform, N. Vega's room left as the web built it, the window lit from the road).
 static bool Room6On();
 // N-55 (RANKING-6, NETTENE night 22 "inne motel:room6_wall"), s47.motel.Room6Wall (1): night 22 after 23:00, the cards on room 6's wall
 // read and the paper closed: a shadow too tall passes outside, the neon dims along a sweep of 1.5 s and the television's snow jumps.
 // Stay on more than 60 s after it and the door handle is tried once (the motel night's own latch), then quiet. No text. 0: as before.
 static bool Room6WallOn();
 static constexpr int32 WallNight=22;
 static constexpr double WallHour=23.,WallSweepS=1.5,WallHandleS=60.;
 // Pure: Hour is the clock's hour 0..24 (23 to 05 is a night's late hours). Only on the edge from a paper open to closed.
 static bool WallShadowDue(bool bOn,int32 Night,double Hour,bool bReadWall,bool bModalNow,bool bModalWas){return bOn&&Night==WallNight&&(Hour>=WallHour||Hour<5.)&&bReadWall&&bModalWas&&!bModalNow;}
 // Pure: where the body passes, in three's terms (metres, y up): along the wall outside the window, from the far side of it to the door's
 // side; Out points from the room through the window; Lamp is the lamp's place, farther out and at the window's height.
 static void WallFigPath(const FVector& Win,const FVector& Door,const FVector& Inside,FVector& From,FVector& To,FVector& Out,FVector& Lamp)
 {
  Out=FVector(Win.X-Inside.X,0,Win.Z-Inside.Z).GetSafeNormal();if(Out.IsNearlyZero())Out=FVector(1,0,0);
  FVector T(-Out.Z,0,Out.X);if(FVector::DotProduct(T,Door-Win)<0)T=-T;
  From=Win+Out*.55-T*1.8;To=Win+Out*.55+T*1.8;Lamp=Win+Out*2.8+FVector(0,.3,0);
 }
 static FVector WallFigAt(const FVector& From,const FVector& To,double Phase){return FMath::Lerp(From,To,FMath::Clamp(Phase,0.,1.));}
 // Pure: more than 60 s after the shadow, still in the room, not tried yet.
 static bool WallHandleDue(bool bOn,bool bShadowed,bool bTried,bool bInRoom,double SinceS){return bOn&&bShadowed&&!bTried&&bInRoom&&SinceS>WallHandleS;}
 static constexpr int32 Room6Day=22; // the morning after night 21: week three is over (the session's day turns at 08:00)
 // Pure: the shop man has the key for the player today.
 static bool Room6KeyDue(bool bOn,int32 Day,bool bHave){return bOn&&Day>=Room6Day&&!bHave;}
 bool HasRoom6Key() const;
 bool Room6Opened() const;
 // FF-FARM-MISSING-TIME-01 (s47.taken.TownWake, S47TakenWake.h): room 6 may be where a taking in Caliche leaves the player: the room is on
 // and bound in this world with both its ways out (the door to the walk, the bathroom window onto the back road), and the player has
 // opened it (bDev, an F10 line: opened or not, as a developer's walk in leaves nothing kept).
 bool Room6Wakes(bool bDev) const;
 // The shop's counter page: the key while it is due (bManGone: he is away, and it lies on the register for the player). Back: the page again.
 void Room6ShopRows(TArray<TSharedRef<SWidget>>& Rows,bool bManGone,TFunction<void()> Back);
 // The field record the night's lit window at room 6 keeps (FS47Happenings, room6_tv): once the room has been opened, whose room it is.
 static FString Room6WindowRecord(const FString& Clock,bool bOpened);
 // F10: the key now, whatever the day (and in front of room 6's door: WorldSpot "room6").
 void TestRoom6Key();
 static bool Room6SelfTest(TArray<FString>& Lines);
 // "Not yet" on the letter to the next operator, as the button does it.
 void TestNotYet(){NotYet();}
 // Critic round 5: "Not yet" is given once. After it, a further stretch of lost time ends it, as her Monday note says.
 bool OffersNotYet() const{return TakenAtReprieve==0;}
 // Critic round 5: while the array is run up after KEPT OPEN, a dish's own pointing (where it goes back to), for the save; false
 // when it is not one of the run, or there is none under way.
 bool SaluteTarget(int32 I,double& Az,double& El) const;
 void TestTakeBack(){TakeKeysBack();}
 // A topic's or a bark's condition: a thing found, or how far things have gone. Public for the self-test.
 bool Meets(const TCHAR* Needs) const;
 static bool SelfTest(TArray<FString>& Lines);
 // LOOP-R10A (9, the critic: Dale's silence was only met by a player who called him): on the big night's night, once his bench is
 // empty (FS47Happenings::DaleHushAt, 0.75 h before), his channel opens once at the desk with nothing on it, and his due line is not
 // hailed while it is (DaleHissNight keys it by the night, never DaleDay). Pure: at hour H of the night, the big one at BigHour, the player in the SARO building, not yet tonight.
 static bool BigHissDue(double H,double BigHour,bool bAtDesk,int32 HissNight,int32 Night);
 // ---- LOOP-R4A-20261117 (critic, round 4: goals on three horizons, nights 5 to 8 empty) ----
 // Her standing every day, not only on Monday: "DR. WARD / DAY 30: 4 OF 6. MISSING: A CASE FROM THE LAND." (Points, Decide).
 static FString MissingWords(const FTally& T);
 static FString StandingText(int32 AssessDay,const FTally& T);
 FString StandingLine() const;
 // Day 14: her letter at the middle of the month, would or would not keep it on Points; kept, the county's surplus sale (the catalog's
 // third step) opens on day 15, not, on day 22 (LateCatalogDay). Said on the Monday note of week 2. Seen "midterm" (and "midterm-not").
 static constexpr int32 MidDay=14,MidKeptOpens=15,MidNotOpens=22;
 static bool MidKeeps(const FTally& T){return Points(T)>=PointsToStay;}
 static FString MidText(const FString& Dated,bool bKeeps,int32 Points,int32 Needed,const FString& Missing,int32 Today=MidDay);
 // LOOP-R6B-20261116 (sekvenstest 8): due from day 14 on, at the first hour her office is open (pure)
 static bool MidDue(int32 Today,bool bOlderGame,bool bOver,bool bDone){return !bOlderGame&&!bOver&&!bDone&&Today>=MidDay;}
 int32 LateCatalogDay() const{return Seen.Contains(TEXT("midterm-not"))?MidNotOpens:MidKeptOpens;}
 bool MidDone() const{return Seen.Contains(TEXT("midterm"));}
 // Each Monday note asks for the weakest point (as the inspector would: Weakest); brought up by the next Monday it pays OrderPay outside
 // the field allowance and one point of trust (FTally::Trust). Saved under "order" and "ordersKept", optional.
 static constexpr int32 OrderPay=20;
 static int32 Weakest(const FTally& T);
 static int32 OrderMeasure(const FTally& T,int32 Kind);
 static const TCHAR* OrderWords(int32 Kind);
 struct FOrder{int32 Week=0,Kind=-1,Base=0,Due=0;bool bDone=false;};
 const FOrder& WeekOrder() const{return Order;}
 int32 OrdersKept() const{return OrdersDone;}
 FString OrderLine() const; // "WEEK / DR. WARD ASKS FOR ... BY DAY 15. $20 AND HER TRUST."; empty: none open
 void PlaceOrder(int32 Week,const FTally& T,int32 Due);
 bool StepOrder(const FTally& T,int32 Today); // true: delivered now (paid)
 void TestMid(int32 Today){StepMid(Today);}
 static bool HorizonSelfTest(TArray<FString>& Lines);
private:
 FOrder Order;int32 OrdersDone=0;double OrderLook=0;
 void StepMid(int32 Today);
 FString MondayExtra(int32 Week,const FTally& T,int32 Today);
 US47Main* M=nullptr;
 TSharedPtr<uint8> Life;
 TWeakObjectPtr<AS47Web> Scene;
 TSet<FString> Seen,HeardOf;
 TArray<FString> Tray;
 int32 OpensDay=1,AssessDay=FirstAssess,WeekNoted=0,RadioOffDay=-1,NoraState=0,DaleDay=0;
 // M7: the times taken at "Not yet", the day a third taking was noticed, and the day the Stays letter was read.
 int32 TakenAtReprieve=0,GoneNoticed=0,KeptDay=0;
 bool bOutcomeRead=false;
 int32 ReadDay=0; // LOOP-R12A-20261117
 int32 CreditsDay=0; // TOM-1127-23: the day the end credits were seen (saved "creditsDay"; an older save with them seen: the day it loads)
 void CreditsSeen(); // "end-credits" in Seen, and CreditsDay
 TSharedPtr<class SS47Ending> Ending; // LOOP-R12A-20261117: the end credits while they roll (not saved)
 void StepAfterAssess();
 void RollCredits();
 bool bScorePausedByCredits=false; // LOOP-R13B-20261117: the roll paused SIDEBAND and has not let it go yet (Step does, CreditsScoreDue)
 bool bCreditsEnded=false; // set by the roll's own end; the Continue page opens on the next Step (not from inside SS47Ending::Tick)
 bool bContinuePage=false; // LOOP-R12A-20261117: the Continue page after the roll is open (not saved; the month test reads it)
 void AfterCredits();
 // Critic round 5: a save from before M7 has no word of the reprieve or of the letter being read. Settled on the first Step,
 // once the post is loaded (SettleLegacy): its "Not yet" kept, its letter not yet taken out of the box unread, its KEPT OPEN finale.
 bool bLegacyReprieve=false,bLegacyRead=false;
 void SettleLegacy(int32 Taken,bool bAssessmentPosted,int32 Today);
 EOutcome Outcome=EOutcome::None;
 bool bOlder=false,bLeft=false,bTest=false,bPayReturned=false,bClosed=false,bStowed=false;
 int32 CloseDay=0;
 void StepClosing();
 void Close();
 void StepWarnings();
 // M7: after KEPT OPEN. The reverse of Close and StepClosing: the rack clicks over and the whole array is run up and back down from
 // Dale's bench, once, the first quiet time at the station; the second locker gets a name; a reply to the routed pay comes by post.
 void StepKept(double Dt);
 struct FSaluteDish{int32 I=0;double Az=0,El=0;};
 TArray<FSaluteDish> Salute;double SaluteTime=0;int32 SaluteStage=0;
 TWeakObjectPtr<UTextRenderComponent> KeptLabel;
 // M7, weeks three and four (S47PredecessorLate.cpp): the late cases' traces out in the world (FS47FreeformCases' PostLine, MinuteLine
 // and RakedLine), the Sky Watch's bulletin, somebody gone from a post in town when nobody has gone by then, and unit 23's thermos
 // on its way back to Ortiz's family. Saved: the bulletin's postmark, the day the thermos went, the day a post was emptied and the
 // last day somebody was seen gone. Not saved: the sound at a place, which starts again where the player is.
 void StepLate(double Dt);
 void StepLatePost(int32 Today,double Hour);
 void StepLateMinute(int32 Today);
 void StepLateRaked(int32 Today);
 void StepLateRack();
 // M7-SPREAD-20261113: whether the rack prints Line's receiver log for a case not yet open (PostOpenBy, RakedOpenBy). Static, for
 // the tests: Today, how long somebody has been gone (GoneDay, 0: nobody), the military's last three nights and their ground read.
 static bool LateRackDue(int32 Line,int32 Today,int32 GoneDay,bool bMilitaryGone,bool bGroundRead);
 void StepLateThermos(int32 Today);
 // T16-17: what of the notebook comes by post (Reyes's folder, back from the sheriff's office), once its step is open; sent once
 // ("<doc>_sent" among Seen, so a Continue does not post it again).
 void StepBook();
 // The day of the trail: 1 the day it opens (an older save's OpensDay), so a game under way gets its weeks too.
 int32 TrailDay() const;
 // Keeps a late line's trace (its text from the case's seeded reading) with what the player saw or heard. False: kept already.
 bool LateKeep(int32 Line,int32 Clue,const FString& Toast);
 void LateSound(const FString& Name,const FVector& At,float Gain);
 void LateQuiet();
 bool InControlRoom() const;
 FString LateAway() const; // who in Caliche is gone now (FS47Townsfolk), empty: nobody
 int32 LateBulletinDay=0,LateThermosDay=0,LatePostDay=0,LateAwayDay=0;
 // ROOM6-FREEFORM-20261122 (S47PredecessorRoom6.cpp). Not saved: what is saved is in Seen. The room's dressing (the cards moved to the
 // wall and drawn, the snapshot drawn, the thermos made) is done once for each scene (Room6Web), never once a frame.
 void StepRoom6(double Dt=0);
 bool bWallRead=false,bWallModalWas=false,bWallShadowed=false,bWallTried=false;double WallSince=0,WallBack=-1;
 // N-55 (Tom: felt, not a flicker): a body outside the window, hidden in game but casting its shadow (bCastHiddenShadow), and a lamp
 // out there lit only for the sweep; it crosses the opening toward the door in WallSweepS, then both are gone (also on leaving the area).
 TSharedPtr<class FS47Group> WallFig;TWeakObjectPtr<class UPointLightComponent> WallLamp;FVector WallFrom=FVector::ZeroVector,WallTo=FVector::ZeroVector;double WallFigT=-1;
 void WallFigStart();
 void WallFigStep(double Dt);
 void WallFigEnd();
 void BindRoom6();
 void DressRoom6(bool bFull);
 void UndressRoom6();
 void DrawRoom6();
 void BuildRoom6Thermos();
 void PlaceRoom6Cards();
 void BindRoom6Thermos();
 void UseRoom6Door();
 void GiveRoom6Key();
 void Room6Entered();
 void Room6Left();
 void Room6Tv(bool bOn,bool bClick);
 bool bBoundRoom6=false,bRoom6Drawn=false,bRoom6Placed=false,bInRoom6=false,bRoom6Dressed=false;
 TWeakObjectPtr<AS47Web> Room6Web;
 TArray<FS47Obj> Room6Parts; // the thermos's body, band and cap, in Room6Web
 FS47Obj Room6Thermos;
 // F10 (TestLate): the day gates let go, and the printed minute set to a clock of its own. Neither is saved.
 double LateIn=0,LateRackAt=-1,LateMinuteAt=0;
 bool bLateLoop=false,bCairnHeard=false,bLateNow=false;
 FString LateLoopName;
 void OpenKept();
 void NotYet();
 // The day the first assessment was set for: a reprieve never comes back earlier than it.
 int32 FirstAssessDay() const{return bOlder?OpensDay+FirstAssess:FirstAssess;}
 // June 30, 1986, the end of the fiscal year the station is kept through, as a day of this game.
 int32 FiscalEndDay() const;
 // What you leave behind and how far you went into Reyes: OpenLeft's account, shared by the page after KEPT OPEN.
 // bStaying: told to the operator who stays, not the one who goes.
 void Account(TArray<TSharedRef<SWidget>>& Rows,const FTally& C,float Width,bool bStaying=false) const;
 // Ward's word on each thing she reads (M7: no lever she counts goes unsaid).
 FString LeverWords(const FTally& C) const;
 // The title, and what the button says about the save: away from the building nothing is filed (M7-E, S47SaroSave).
 bool AwayFromStation() const;
 FString TitleButton() const; int32 LeftDay=0;double LeftClock=0;
 double NewsIn=8,RingLeft=0,NoraNext=0;
 // bSawTutorial: the first shift ran in this sitting, so the HUD's card comes in with the letter when it is done (critic round 5:
 // the toast said it a third time).
 bool bLetterTold=false,bRinging=false,bRadioLoop=false,bSawTutorial=false;
 bool bRingHeard=false,bRingToasted=false; // TOMTEST-20261125: the ring is heard now; its toast was given (once a ring)
 FString ToastSeen;double ToastAt=0;
 FString BackTo; // reopened on the next tick: not from inside the panel's own closing
 // In the world.
 struct FSpot
 {
  FString Id;double X=0,Z=0;bool bSeated=false;
  TArray<TWeakObjectPtr<USceneComponent>> Parts;TArray<FVector> Local;TArray<FRotator> Turn;FS47Obj Hit;
 };
 TArray<FSpot> Land;
 FSpot WagonSpot;
 TArray<TWeakObjectPtr<USceneComponent>> Shown,Hidden;
 FS47Obj LockerObj,LockerTwoObj,BoardObj;
 TArray<FS47Obj> LockerParts,LockerTwoParts,BoardParts;
 bool bBuiltSaro=false,bBuiltLand=false,bBound=false,bBoundLand=false;
 bool BuildSaro();
 bool BuildLand();
 void Bind();
 void BindOne(const FString& Id,const FS47Obj& Obj,double Range,TFunction<FString()> Label,TFunction<void()> Use);
 double GroundAt(double X,double Z,const FSpot& Spot,bool& bHit) const;
 void Seat(FSpot& Spot);
 void SeatWagon();
 void StepRadio();
 void StepNews(double Dt);
 void StepRing(double Dt);
 // TOMTEST-20261125: the ring loop on while the player is in earshot of the phone, off away from it (s47.phone.RingEarshot > 0)
 void RingSound();
 void Hear(const FString& Id);
 // Dale's next line that is due, if any; marked said by whoever delivers it. D45-20261110 (D45-26): bSecondToday, a second line on the
 // first day: only one that answers something the player went and did (DayOneSecond: the windmill's tag, the locker, the mine).
 const S47PredecessorText::FBark* NextBark(bool bSecondToday=false) const;
 static bool DayOneSecond(const TCHAR* Id);
 // D45-20261110: how many of his lines have been said (or left on the slip) in this game; on the first day, how many today.
 int32 BarksSaid() const;
 // D45-20261110: on the first day he may say two (his hello and one answer), unless he gave up calling today.
 bool SecondBarkToday() const;
 // D45-20261110: his hello is for the walkie: not on the slip by the phone in the first shift, nor while the set is in hand and he has
 // not given up calling today. After it, his line about his bench (BenchAt, real seconds; -1 none; in memory only).
 bool HelloWaitsForWalkie() const;
 double BenchAt=-1;
 void StepBench();
 void StepDale();
 int32 DaleHissNight=0; // LOOP-R10A: the night his empty channel was heard (not saved: a Continue may hear it once more)
 // The walkie (not saved: after a Continue he simply calls again). How often he has answered today, when he last did, whether
 // a hail of his went unanswered, when he tries again, and which stretch of lost time he has already said something about.
 int32 DaleAnswered=0,DaleAnsweredDay=0,DaleMisses=0,DaleMissDay=0,DaleHoursTold=0;
 double DaleLastClock=-1e9,DaleRetryClock=0;
 bool bDaleMissed=false;
 FDaleAsk Asked; // DALEHINT-20261117
 S47DaleLights::FState Lights; // DALE-ORBHINT-20261124 (not saved, as his answers today; his first word about them is, in Seen)
 int32 NoiseNight=0,NoiseLast=-1;bool bNoiseOwed=false; // WALKIE-NOISE-20261124 (not saved)
 // DALE-PLACES-20261124 (not saved): what was last going on where the player stood and when, the events he has had his word on,
 // the lines said tonight, his last place line and his last ordinary reply's words.
 FString PlaceSeenId,PlaceSeenKey,PlaceLastLine,DaleLastOrdinary;double PlaceSeenClock=-1e9,PlaceSample=0;int32 PlaceNight=0;
 TSet<FString> PlaceKeysSaid,PlaceLinesTonight;
 void SayBark(const FString& Id);
 void MissedHail();
 void Mark(const FString& Id,const FString& Summary);
 FString DateText(int32 Day) const;
 FString LetterText() const;
 FString OutcomeLetter(EOutcome O) const;
 FString OutcomeLetterBody(EOutcome O) const; // CASES-WARD-20261124: the letter as before; OutcomeLetter adds the originals' sentence
 FString AssessKey() const{return FString::Printf(TEXT("ward-assessment-%d"),AssessDay);}
 void Decided();
 void ShowDoc(const FS47Doc& Doc,const FString& Back);
 FS47Doc MakeDoc(const FString& Id) const;
 void ShowTalk(const FString& Who,const FString& TopicId);
 FString Abroad; // NPC-TALK-20261124: the narration of a talk away from the post (TalkAbroad); empty at the post
 // DALE-WIRE-20261109: Dale's own takes on the service line (FS47DaleVoice, "phone"), each line of his that the page shows, one
 // after another; stopped when the receiver goes down (the page closed or put down) or another page of his replaces it. Lines with
 // no take are the page's text, as before. Not saved, and it marks nothing as heard.
 TSharedPtr<FS47DaleVoice> Phone;
 void SpeakPhone(const TArray<FString>& Lines);
 void Leave();
 void TakeKeysBack();
 void ToTitle(bool bNextOperator);
 static TArray<FString> AllText();
};
