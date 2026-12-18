#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47TextFix.h"
class US47Main;
class US47Audio;
class FS47AudioNode;
class FS47ScheduledSourceNode;
struct FS47Doc;
namespace S47Ledger{struct FIssue;}

// SARO-KNOWS-20261114 (Tom, 14 November: «legge inn hint om at SARO vet mye mer enn de sier, er det private firma eller regjering?»).
// Freeform only. Eight scattered traces that somebody above the station knows more than it says, never explained and never settled:
// a private firm or the government, the game does not say. Each comes through a system that is there already, once, and only after
// what the player has done opens it:
//   meridian   the telex: a paper from MERIDIAN / ROUTING 7, not Dr. Ward, the day after the first job is filed (day 2 at the earliest)
//   contract   the post: a carbon of a services contract, a firm's name and no address, a number typed on the back (after meridian)
//   number     the operations phone: that number, once the contract is out of the box. By night somebody answers; by day only a click
//   wardahead  the telex: Dr. Ward's office notes a night the player has not sent yet (a landing, prints or a figure; day 4 on)
//   redacted   the records room: April's night file in a folder of its own, blacked out, copy 2 to ROUTING 7 (after a landing)
//   nocar      the gate: an engine idling with no lights and no plates, gone down the service road (late at night, day 5 on)
//   payment    the post: a cashier's check from an account with a number and no name (three jobs filed, day 7 on)
//   codeword   the Ledger: CANDLEWOOD, from the contract and the file, in the classifieds (the next Thursday paper, day 7 on)
// Three touch the operator before (hint, never more): the file is April 1 to 13 with the operator's name blacked out, the voice on
// the number says "you're not the one who called in April", and the check is No. 0002 with No. 0001 to this payee never presented.
// Each, once met, is a loose thread in the notebook (a hand page, "saro-thread-<id>") that notes facts, asks nothing and concludes nothing (LOOP-R5A-20261117).
// Saved under "saroKnows" (fired and met with their days, the paper with the ad, the night Ward wrote of); a save from before has none.
class FS47SaroKnows
{
public:
 explicit FS47SaroKnows(US47Main* Main):M(Main){}
 enum class EClue:uint8{Meridian,Contract,Number,WardAhead,Redacted,NoCar,Payment,Codeword,Count};
 static const TCHAR* IdOf(EClue C);
 // What the rules go by, from the running game (Gather) or a test. Hour: 0 to 24 on the world clock. Filed: paid jobs filed.
 // LandingDay: the first day a landing was logged (0 none). UnsentDay: the first night with a landing, prints or a figure that has
 // gone to Ward neither in a night file nor in a weekly report (0 none).
 // UnsentKind (LOOP-R5A-20261117): the finding's key of that night, so that Ward's telex names it in the player's own words.
 // LOOP-R11A-20261117: BigRound, BigNight: the big night's round and its night while its days after run (0 none); bBigSent: that
 // night has gone to Ward (a night file or a weekly report).
 struct FIn{int32 Day=1,Filed=0,LandingDay=0,UnsentDay=0,BigRound=0,BigNight=0;double Hour=12;bool bAtSaro=false,bWardHours=false,bBigSent=false;FString UnsentKind;};
 // Fired: delivered (on the telex, in the box, the number rung, the folder opened, the car heard, the paper printed), with its day.
 // Met: the player has it in hand (torn off, out of the box, read), with its day; then the notebook has its thread.
 // LOOP-R2A-20261116: Check: what was done with the Account 7 check (0 not yet, 1 cashed, 2 kept as evidence, 3 cashed and Meridian
 // has said it knows), CheckDay the day it was decided, CheckAd the Ledger issue that carries the kept check's notice. Saved only when set.
 // BearingDay (LOOP-R2-SARO-OUT-20261116): the day April's file's last line was read as a bearing and its circle pencilled; 0 not yet.
 // ReyesDay (LOOP-R4A-20261117): the day all eight were met and a page of Reyes's turned up behind April's file; 0 not yet.
 // LOOP-R5A-20261117 (paper test, round 5): BearingSeen, the day the figure was first read through the black (the player plots it on
 // TRACKING; BearingDay is then the day it was plotted and circled). Calls/CallDay: how far the number has gone (0 none at night, 1 the
 // voice about April, 2 the breathing, 3 the second voice) and the day of the last; GateDay/GateMet: the envelope left in the box the
 // morning after the car; MineDay: the pencil on the boards at the mine, found after the plotted bearing. All saved only when set.
 // LOOP-R11A-20261117: AheadRound, the big round (counted from 1) whose night Ward's office noted before it was sent; 0 not yet. Saved
 // only when set ("aheadRound").
 struct FState{TMap<FString,int32> Fired,Met;int32 AdIssue=0,WardNight=0,Check=0,CheckDay=0,CheckAd=0,BearingDay=0,ReyesDay=0,BearingSeen=0,Calls=0,CallDay=0,GateDay=0,GateMet=0,MineDay=0,AheadRound=0;};
 // LOOP-R4A-20261117 (critic, round 4: the traces are there but not counted): a notebook sheet "CANDLEWOOD n OF 8" over the threads met;
 // at eight of eight a page in Reyes's hand is filed in the records room, behind April's file, and counts two toward what is known of
 // the operator before (FS47Predecessor::Known). A hint, never an explanation.
 static int32 MetCount(const FState& St){int32 N=0;for(int32 I=0;I<int32(EClue::Count);++I)N+=Met(St,EClue(I))?1:0;return N;}
 static FString CountTitle(int32 N){return FString::Printf(TEXT("CANDLEWOOD %d OF %d"),FMath::Clamp(N,0,int32(EClue::Count)),int32(EClue::Count));}
 static FString CountText(const FState& St);
 static FString ReyesPageText();
 static bool ReyesDue(const FState& St){return St.ReyesDay<=0&&MetCount(St)>=int32(EClue::Count);}
 static int32 KnownBonus(const FState& St){return (St.ReyesDay>0?2:0)+(St.MineDay>0?1:0);} // LOOP-R5A: the boards at the mine count one
 static bool CountSelfTest(TArray<FString>& Lines);
 static bool Fired(const FState& S,EClue C){return S.Fired.Contains(IdOf(C));}
 static bool Met(const FState& S,EClue C){return S.Met.Contains(IdOf(C));}
 // Pure: whether a clue not yet fired may come now. Never before its own condition, and never twice.
 static bool Due(EClue C,const FState& S,const FIn& In);
 // LOOP-R11A-20261117 (the month's critic: weeks three and four have no beat of theirs): Ward's office notes once more a night not
 // sent her, the big night of round three or four, the day after it in her hours, after AheadAgainAfter; once in a game (the first
 // note too, when it never came: then it is that one).
 static constexpr int32 AheadAgainAfter=16;
 // AheadAgainTo: puts it on F's telex; false (and nothing changed) when it does not go (the telex full): the rest is not held up.
 static bool AheadAgainTo(class FS47FreeformSession& F,FState& S,const FIn& In,const FString& Date);
 static bool AheadAgainDue(const FState& S,const FIn& In){return S.AheadRound<=0&&Met(S,EClue::Meridian)&&In.Day>AheadAgainAfter&&In.BigRound>=2&&In.BigNight>0&&In.Day>In.BigNight&&!In.bBigSent&&In.bWardHours;}
 // LOOP-R2-SARO-OUT-20261116 (critic, round 2: «SaroKnows skal sende spilleren UT»): every trace is at SARO, so one of them points out.
 // Once the code word is met, April's file held to the lamp shows one figure through the black of the last line (04/13): a bearing from
 // the station, toward the Esperanza mine, where Reyes's last survey tag is. Opening the file then pencils its circle on the map, once
 // (FS47Places::NoteCircle, NoteFile). A hint, never an explanation: the file never says what the bearing was of.
 // LOOP-R5A-20261117 (paper test: «oppdagelsen gjøres for spilleren»): the file only shows the figure; nothing is circled until the
 // player plots it from the station on TRACKING (right PC): within PlotTolerance of the file's bearing, the circle, once. Till then
 // NOW says only PlotRow.
 static bool BearingDue(const FState& S){return Met(S,EClue::Codeword)&&S.BearingSeen<=0;}
 static bool PlotDue(const FState& S){return S.BearingSeen>0&&S.BearingDay<=0;}
 static bool PlotHits(double Plotted,double FileAz){return FMath::IsFinite(Plotted)&&FMath::IsFinite(FileAz)&&FMath::Abs(FMath::FindDeltaAngleDegrees(Plotted,FileAz))<=PlotTolerance;}
 // Pure but Places: the plot of Plotted against the file's FileAz toward (X, Z); true when it hit and the circle was pencilled (Places
 // null: only the state). Never before the figure was read, never twice.
 static bool PlotOn(FState& S,class FS47Places* Places,double Plotted,double FileAz,double X,double Z,double Clock,int32 Day);
 static constexpr const TCHAR* BearingPlace=TEXT("mine");
 static constexpr double BearingSpread=7,BearingLive=3*86400.,PlotTolerance=5;
 static const TCHAR* PlotRow(){return TEXT("An unfiled bearing in the April file. TRACKING (right PC) can plot one from the station.");}
 // The dial's buttons (45, 5, 1 either way): the presses it takes from Start to reach Target exactly (a self-test: any 0-359 from any 0-359)
 static int32 PlotPresses(double Start,double Target){double D=FMath::Abs(FMath::FindDeltaAngleDegrees(Start,Target));int32 N=0;for(const double Step:{45.,5.,1.}){const int32 K=int32(FMath::FloorToDouble(D/Step+1e-9));N+=K;D-=K*Step;}return FMath::Abs(D)<1e-6?N:-1;}
 bool PlotOpen() const{return bLive&&PlotDue(S);}
 double Dial() const{return PlotDial;}
 void TurnDial(double By){PlotDial=FMath::Fmod(FMath::Fmod(PlotDial+By,360.)+360.,360.);}
 bool PlotBearing();
 FString TaskLine() const{return PlotOpen()?FString(PlotRow()):FString();}
 static FString PlottedToast(double Az);
 static FString MissToast(double Az);
 // LOOP-R5A-20261117: the number has three answers over several nights, and a dead line after; by day only the tone.
 enum class ECall:uint8{Tone,April,Breath,Second,NoAnswer,Dead};
 static ECall CallOutcome(bool bNight,int32 Calls,int32 CallDay,int32 Today,int32 Check);
 static FString CallWords(ECall C,int32 Check);
 static FString NumberThread(int32 Calls,int32 Check);
 // NUMBER-CALL-20261117 (Tom, 17 November: «Dette bør først være lyd, f.eks. med ringing etc., så teksten»): the number is heard first,
 // on the handset, in real time, with the line's panel open (S47NumberCall.cpp): the dial tone and the touch-tone digits, the
 // ringback (US47Audio::Dial and Ringback, into the handset's band, US47Audio::PhoneLine), then the answer's own beats, each with its
 // caption on the panel. The paper of what happened (CallWords) comes after, or when the player hangs up past the Whole beat; hung up
 // before it, the paper has only what was heard (HeardWords). The answer counts (CommitCall: what CallNumber did at once before, the
 // same rules and the same save) from the Commit beat on, so a hang-up while it still rings leaves the number as it was.
 enum class EBeat:uint8{Dial,Ring,Pickup,Silence,Room,Words,Voice,Breath,Extension,Click,Cut,Strange,Sit,Recording,DialTone};
 struct FBeat{EBeat Kind=EBeat::Silence;double At=0,Dur=0;FString Caption,Heard;};
 struct FCallPlan{TArray<FBeat> Beats;double Length=0;int32 Commit=0,Whole=0,Rings=0;};
 static constexpr const TCHAR* NumberDialled=TEXT("505 835-2260");
 static constexpr double DialToneLead=.7,Connect=.9,RingPeriod=3.2,RingOn=1.6,PickGap=.55,StrangeSecs=3.2,DialToneSecs=3;
 static double DialSecs(const FString& Digits); // as US47Audio::Dial counts it: .25 s, .16 s a digit, .2 s for anything else
 static FCallPlan CallPlan(ECall C,int32 Check);
 static int32 BeatAt(const FCallPlan& P,double T); // the last beat begun by T (-1 before the first)
 static bool Counted(const FCallPlan& P,double T){return P.Beats.IsValidIndex(P.Commit)&&T>=P.Beats[P.Commit].At;}
 static bool HeardWhole(const FCallPlan& P,double T){return !P.Beats.IsValidIndex(P.Whole)||T>=P.Beats[P.Whole].At;}
 static FString HeardWords(const FCallPlan& P,ECall C,int32 Check,double T);
 // The plan's sounds from now on A's clock, into one handset line; every source and node made goes into Sources and Nodes (a hang-up stops them).
 static void PlayPlan(US47Audio* A,const FCallPlan& P,TArray<TSharedPtr<FS47ScheduledSourceNode>>& Sources,TArray<TSharedPtr<FS47AudioNode>>& Nodes,double From=0);
 static TArray<FString> CallPlanText();
 static bool CallPlanSelfTest(TArray<FString>& Lines);
 static bool CallRunSelfTest(TArray<FString>& Lines); // through StartRun, StepCall, HangUp, EndCall and CommitCall
 bool OnCall() const{return CallRun.IsValid();}
 void StepCall(double Dt); // every frame, panels open or not (FS47FreeformSession::Step)
 void HangUp();
 // LOOP-R5A-20261117: the thud at the gate was something left: the morning after the car, an envelope in the box at the road.
 static bool GateDue(const FState& S,const FIn& In){return Fired(S,EClue::NoCar)&&S.GateDay<=0&&(In.Day>S.Fired.FindRef(IdOf(EClue::NoCar))||In.Hour>=GateHour);}
 static constexpr double GateHour=6;
 static FString GateText(const FString& Date);
 static const TCHAR* GateThread(){return TEXT("The morning after the car, an envelope in the box at the road. No stamp, no postmark, the flap tucked in. An instant print of the front steps at night, from the lot: somebody on the steps with a cup. Me. On the back, the date of that night.");}
 // LOOP-R5A-20261117: at the mine, once the bearing is plotted: the pencil on the boards (counts one known, a line in the mine's report).
 static bool MineDue(const FState& S,bool bAtMine){return S.BearingDay>0&&S.MineDay<=0&&bAtMine;}
 static constexpr double MineNear=35;
 static FString MineText(double BackAz);
 static FString MineThread(double BackAz);
 static FString MineReportLine(double BackAz);
 static bool SpreadOk(const TArray<int32>& Days,int32 From,int32 To,int32 MaxQuiet=2);
 static S47J::FObj SaveState(const FState& S);
 // bOldLetterPaid: the d83 letter paid its $40 when taken out (FS47Mail::OldCheckPaid): a save with no "check" then counts it cashed.
 static FState LoadState(const S47J::FObj& O,bool bOldLetterPaid=false);
 // LOOP-R5A-20261117: the check from day 7 (was 6), so that nights 6 to 9 are not one quiet stretch after a run of one a day
 static constexpr int32 MeridianDay=2,ContractDay=3,AheadDay=4,RedactedDay=4,CarDay=5,PaymentDay=7,PaymentFiled=3,CodewordDay=7,CheckDollars=40;
 static constexpr double CarFrom=.5,CarTo=4.;

 void Begin(const S47J::FObj& Saved);
 void Stop(){bLive=false;DropCall();}
 void Step(double Dt);
 S47J::FObj Save() const{return SaveState(S);}
 const FState& State() const{return S;}

 // The operations phone (FS47Predecessor::UsePhone): the number is on the card once the contract is out of the box.
 bool NumberKnown() const{return bLive&&Met(S,EClue::Contract);}
 bool NumberCalled() const{return Fired(S,EClue::Number);}
 void CallNumber();
 // The records room (FS47Predecessor::OpenGap): April's night file, once there has been a landing and the contract is read.
 bool FolderThere() const;
 bool FolderRead() const{return Met(S,EClue::Redacted);}
 void OpenFolder();
 // The Ledger (FS47Mail): a paper printed (No) carries the classified when it is due; an issue's page gets it; read, it is met.
 // LOOP-R2A-20261116: the $40 check in hand is a choice (the mailbox offers it): cashed, the money, and two days on a Meridian telex
 // that says it was presented; kept, it stays with the night file, uncashed, and the next Ledger carries a notice about it.
 bool CheckUndecided() const{return bLive&&Met(S,EClue::Payment)&&S.Check==0;}
 bool CashCheck();
 bool KeepCheck();
 static FString PresentedText(const FString& Date);
 static const TCHAR* CheckAdHead(){return TEXT("LOST");}
 static const TCHAR* CheckAdBody(){return TEXT("Cashier's check No. 0002, Loma Trust Company, payee night operator. Finder to return it uncashed. Box 7, Albuquerque. No questions.");}
 static const TCHAR* CashedLine(){return TEXT("You sign the back of the check and send it in with the next money order. Forty dollars to the station's budget.");}
 // MANUS-20261129 (s47.text.Manus1): the check's own letter says what keeping it means (CheckText, "Kept, it is a record")
 static const TCHAR* KeptLine(){return S47Manus1(TEXT("You put the check with the night file, uncashed."),TEXT("You put the check with the night file, uncashed. Somebody paid for something, and this is the receipt."));}
 static constexpr int32 PresentedAfter=2;
 void LedgerPrinted(int32 No);
 void Classified(S47Ledger::FIssue& Issue) const;
 void LedgerOpened(int32 No);

 // The papers' words (pure, for the tests). Date: "THURSDAY, MAY 1, 1986".
 static FString MeridianText(const FString& Date);
 static FString ContractText();
 static FString CallText(bool bNight,bool bAgain);
 bool MineFound() const{return S.MineDay>0;}
 double BackBearing() const;
 // Az under 0: the last line blacked out whole; otherwise the figure that reads through (whole degrees, FS47Places::Whole).
 static FString FolderText(double Az=-1);
 // LOOP-R5A-20261117: an observation, no link made for the player
 static const TCHAR* CodewordThought(){return TEXT("CANDLEWOOD, in the classifieds. Signed R.7.");}
 // Kind: the finding's key of the night (FIn::UnsentKind); it is named as the player wrote it down; empty, "your observation".
 // LOOP-R11A-20261117: Kind "big_night": the array turning by itself (AheadAgainDue).
 static FString AheadText(const FString& Date,const FString& Kind=FString());
 static FString CheckText();
 static FString ThreadText(EClue C,bool bNight=true);
 static const TCHAR* ThreadTitle(EClue C);
 static const TCHAR* AdHead(){return TEXT("PERSONAL");}
 static const TCHAR* AdBody(){return TEXT("CANDLEWOOD, ref. 04/13. All accounts closed as of the first of the month. Nothing further to Caliche. R.7");}
 static TArray<FString> AllText();
 static bool SelfTest(TArray<FString>& Lines);
private:
 US47Main* M=nullptr;
 FState S;
 bool bLive=false,bSynced=false;
 double PlotDial=180;
 // NUMBER-CALL-20261117: the call on the line now (S47NumberCall.cpp), and the paper of it waiting for the panel to be gone
 struct FCallRun;
 TSharedPtr<FCallRun> CallRun;
 TSharedPtr<FS47Doc> CallPaper;
 void OpenCallPanel();
 void EndCall(bool bHungUp);
 void DropCall();
 int32 LastCommits=0; // (the self-test) how often the last call counted
 void StartRun(ECall C,int32 Day); // the call and its sound, no panel
 void PlayRun(double From);
 double CallElapsed() const;
 void BeginCall(ECall C,int32 Day);
 void CommitCall(ECall C,int32 Day,int32 Check);
 bool FileBearing(double& X,double& Z,double& Az) const;
 bool AtMine() const;
 void NoteExtra(const TCHAR* Id,const TCHAR* Title,const FString& Text) const;
 void NoteCount(int32 Day);
 double Look=0;
 bool Gather(FIn& Out) const;
 void Deliver(EClue C,const FIn& In);
 bool DeliverAgain(const FIn& In);
 void Meet(EClue C,int32 Day);
 void Note(EClue C) const;
 FString DateOf(int32 Day) const;
 int32 Today() const;
};
