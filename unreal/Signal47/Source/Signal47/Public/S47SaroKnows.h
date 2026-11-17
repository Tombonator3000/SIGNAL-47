#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;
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
//   payment    the post: a cashier's check from an account with a number and no name (three jobs filed, day 6 on)
//   codeword   the Ledger: CANDLEWOOD, from the contract and the file, in the classifieds (the next Thursday paper, day 7 on)
// Three touch the operator before (hint, never more): the file is April 1 to 13 with the operator's name blacked out, the voice on
// the number says "you're not the one who called in April", and the check is No. 0002 with No. 0001 to this payee never presented.
// Each, once met, is a loose thread in the notebook (a hand page, "saro-thread-<id>") that asks and concludes nothing.
// Saved under "saroKnows" (fired and met with their days, the paper with the ad, the night Ward wrote of); a save from before has none.
class FS47SaroKnows
{
public:
 explicit FS47SaroKnows(US47Main* Main):M(Main){}
 enum class EClue:uint8{Meridian,Contract,Number,WardAhead,Redacted,NoCar,Payment,Codeword,Count};
 static const TCHAR* IdOf(EClue C);
 // What the rules go by, from the running game (Gather) or a test. Hour: 0 to 24 on the world clock. Filed: paid jobs filed.
 // LandingDay: the first day a landing was logged (0 none). UnsentDay: the first night with a landing, prints or a figure that has
 // gone to Ward neither on a night log nor in a weekly report (0 none).
 struct FIn{int32 Day=1,Filed=0,LandingDay=0,UnsentDay=0;double Hour=12;bool bAtSaro=false,bWardHours=false;};
 // Fired: delivered (on the telex, in the box, the number rung, the folder opened, the car heard, the paper printed), with its day.
 // Met: the player has it in hand (torn off, out of the box, read), with its day; then the notebook has its thread.
 // LOOP-R2A-20261116: Check: what was done with the Account 7 check (0 not yet, 1 cashed, 2 kept as evidence, 3 cashed and Meridian
 // has said it knows), CheckDay the day it was decided, CheckAd the Ledger issue that carries the kept check's notice. Saved only when set.
 // BearingDay (LOOP-R2-SARO-OUT-20261116): the day April's file's last line was read as a bearing and its circle pencilled; 0 not yet.
 // ReyesDay (LOOP-R4A-20261117): the day all eight were met and a page of Reyes's turned up behind April's file; 0 not yet.
 struct FState{TMap<FString,int32> Fired,Met;int32 AdIssue=0,WardNight=0,Check=0,CheckDay=0,CheckAd=0,BearingDay=0,ReyesDay=0;};
 // LOOP-R4A-20261117 (critic, round 4: the traces are there but not counted): a notebook sheet "CANDLEWOOD n OF 8" over the threads met;
 // at eight of eight a page in Reyes's hand is filed in the records room, behind April's file, and counts two toward what is known of
 // the operator before (FS47Predecessor::Known). A hint, never an explanation.
 static int32 MetCount(const FState& St){int32 N=0;for(int32 I=0;I<int32(EClue::Count);++I)N+=Met(St,EClue(I))?1:0;return N;}
 static FString CountTitle(int32 N){return FString::Printf(TEXT("CANDLEWOOD %d OF %d"),FMath::Clamp(N,0,int32(EClue::Count)),int32(EClue::Count));}
 static FString CountText(const FState& St);
 static FString ReyesPageText();
 static bool ReyesDue(const FState& St){return St.ReyesDay<=0&&MetCount(St)>=int32(EClue::Count);}
 static int32 KnownBonus(const FState& St){return St.ReyesDay>0?2:0;}
 static bool CountSelfTest(TArray<FString>& Lines);
 static bool Fired(const FState& S,EClue C){return S.Fired.Contains(IdOf(C));}
 static bool Met(const FState& S,EClue C){return S.Met.Contains(IdOf(C));}
 // Pure: whether a clue not yet fired may come now. Never before its own condition, and never twice.
 static bool Due(EClue C,const FState& S,const FIn& In);
 // LOOP-R2-SARO-OUT-20261116 (critic, round 2: «SaroKnows skal sende spilleren UT»): every trace is at SARO, so one of them points out.
 // Once the code word is met, April's file held to the lamp shows one figure through the black of the last line (04/13): a bearing from
 // the station, toward the Esperanza mine, where Reyes's last survey tag is. Opening the file then pencils its circle on the map, once
 // (FS47Places::NoteCircle, NoteFile). A hint, never an explanation: the file never says what the bearing was of.
 static bool BearingDue(const FState& S){return Met(S,EClue::Codeword)&&S.BearingDay<=0;}
 static constexpr const TCHAR* BearingPlace=TEXT("mine");
 static constexpr double BearingSpread=7,BearingLive=3*86400.;
 static S47J::FObj SaveState(const FState& S);
 // bOldLetterPaid: the d83 letter paid its $40 when taken out (FS47Mail::OldCheckPaid): a save with no "check" then counts it cashed.
 static FState LoadState(const S47J::FObj& O,bool bOldLetterPaid=false);
 static constexpr int32 MeridianDay=2,ContractDay=3,AheadDay=4,RedactedDay=4,CarDay=5,PaymentDay=6,PaymentFiled=3,CodewordDay=7,CheckDollars=40;
 static constexpr double CarFrom=.5,CarTo=4.;

 void Begin(const S47J::FObj& Saved);
 void Stop(){bLive=false;}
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
 static const TCHAR* KeptLine(){return TEXT("You put the check with the night file, uncashed. Somebody paid for something, and this is the receipt.");}
 static constexpr int32 PresentedAfter=2;
 void LedgerPrinted(int32 No);
 void Classified(S47Ledger::FIssue& Issue) const;
 void LedgerOpened(int32 No);

 // The papers' words (pure, for the tests). Date: "THURSDAY, MAY 1, 1986".
 static FString MeridianText(const FString& Date);
 static FString ContractText();
 static FString CallText(bool bNight,bool bAgain);
 // Az under 0: the last line blacked out whole; otherwise the figure that reads through (whole degrees, FS47Places::Whole).
 static FString FolderText(double Az=-1);
 static FString BearingToast(double Az);
 static const TCHAR* CodewordThought(){return TEXT("CANDLEWOOD. It was in April's file too. And the last line of it, the one blacked out whole.");}
 static FString AheadText(const FString& Date);
 static FString CheckText();
 static FString ThreadText(EClue C,bool bNight=true);
 static const TCHAR* ThreadTitle(EClue C);
 static const TCHAR* AdHead(){return TEXT("PERSONAL");}
 static const TCHAR* AdBody(){return TEXT("CANDLEWOOD. All accounts closed as of the first of the month. Nothing further to Caliche. R.7");}
 static TArray<FString> AllText();
 static bool SelfTest(TArray<FString>& Lines);
private:
 US47Main* M=nullptr;
 FState S;
 bool bLive=false,bSynced=false,bCallNight=true;
 void NoteCount(int32 Day);
 double Look=0;
 bool Gather(FIn& Out) const;
 void Deliver(EClue C,const FIn& In);
 void Meet(EClue C,int32 Day);
 void Note(EClue C) const;
 FString DateOf(int32 Day) const;
 int32 Today() const;
};
