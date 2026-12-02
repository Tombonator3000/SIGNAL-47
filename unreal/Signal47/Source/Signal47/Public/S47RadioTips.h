#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Witness.h"
class US47Main;

// Freeform only: what comes over the air in the truck. The CB under the dash, and callers on 1420. Mostly nothing; a few of them
// point at a place on the land, or at what the player has been doing. They never explain anything. Text as the rest of the
// radio is, no recorded voices yet. More people tell more once the county and Caliche know the station (SheriffTrust).
class FS47RadioTips
{
public:
 // M7 (Tom, 9 November): what 1420 pays for a tip it reads. ECON-R3-20261117: small change (FS47FreeformSession::EarnOdd, $3 a day with the souvenir copies), outside the field allowance.
 static constexpr int32 TipPay=5;
 explicit FS47RadioTips(US47Main* Main):M(Main){}
 struct FLine{const TCHAR* Id;const TCHAR* Text;const TCHAR* Place;const TCHAR* Needs;int32 Trust;};
 // Two speakers at most: a caller and Earl. Empty answer: he lets it go.
 struct FCall{const TCHAR* Id;const TCHAR* Who;const TCHAR* Text;const TCHAR* Answer;const TCHAR* Place;const TCHAR* Needs;int32 Trust;};
 static const TArray<FLine>& CbLines();
 // CB-ONLY-REAL-20261116 (Tom, 16 November: «gjerne kom med litt mer CB-tekster så vi kan rullere mer»): everyday talk on 9 and 19
 // that comes round again. Never the same twice running, and none again until most of the others have been heard (TalkWindow);
 // never saved. Said in a CB turn only when no hint has the turn (ChooseTurn).
 static const TArray<const TCHAR*>& CbTalk();
 // RADIO-CONTENT-20261118: the walkie's channel 2 (the district's service band) and channel 3 (nobody's) in words, for the walkie
 // to say when nothing else is on them. Data only: S47FieldRadio decides when (not wired yet).
 static const TArray<const TCHAR*>& ServiceBandTalk();
 static const TArray<const TCHAR*>& NobodysTalk();
 static int32 TalkWindow(int32 Num){return FMath::Clamp(Num*2/3,1,FMath::Max(1,Num-1));}
 // The next line of the talk, from Roll (any number), among those not in Recent: its index.
 static int32 PickTalk(const TArray<int32>& Recent,int32 Num,uint32 Roll);
 // REAL-1986-20261108: a line and its answer may be said on this date (month*100+day; 0: no date). TodayMd: Freeform's date, or 0.
 static bool SayableOn(const TCHAR* Text,const TCHAR* Answer,int32 MonthDay);
 int32 TodayMd() const;
 // A line of the talk heard: kept in Recent, which keeps only the last TalkWindow.
 static void NoteTalk(TArray<int32>& Recent,int32 N,int32 Num);
 // Whose a CB turn is: a hint (Telling) as it always was, with the same odds over the once-said plain lines (and every turn
 // when those are spent); else a plain once-said line or the everyday talk, half and half, and the talk when the plain are spent.
 enum class ECbTurn:uint8{Hint,Once,Talk};
 static ECbTurn ChooseTurn(bool bTelling,bool bOnce,float TellRoll,float TellOdds,float TalkRoll);
 static const TArray<FCall>& AmCalls();
 void Begin(const S47J::FObj& Saved);
 void Step(double Dt);
 S47J::FObj Save() const;
 static bool SelfTest(TArray<FString>& Lines);
 const TSet<FString>& Said() const{return Used;}
 // Developer menu: the next one now, whatever the waiting. False: there is none left that fits.
 bool DevCb();
 bool DevAm();
 // A CB line as said: once, and what it points at heard of. Called when its first word comes over the CB (CB-WALKIE-20261108).
 void MarkSaid(const FString& Id);

 // TOWN-USE-20261108: a tip the player gives 1420 AM, in the station's lobby or on the phone from SARO (S47TownUse). Earl reads it
 // on the air in his own turn on the programme, and a day or more after that somebody calls back about it: as often as not about
 // somewhere else, a place the player has not been told of, which is then heard of (a pencil question mark on the map). Heard on
 // the truck's radio when it is on 1420; otherwise Earl leaves a note at the lobby. One tip a day, each place once.
 struct FGiven{FString Place;int32 Day=0;int32 Stage=0;int32 ReadDay=0;FString Back,BackPlace;};
 bool CanGive() const;
 bool Gave(const FString& Place) const{return Tipped.ContainsByPredicate([&Place](const FGiven& G){return G.Place==Place;});}
 bool Give(const FString& Place);
 const TArray<FGiven>& Given() const{return Tipped;}
 // What came back while nobody was listening, as Earl's note at the lobby; the place it points at is heard of as it is read. Empty: none.
 FString TakeNotes();
 // TOWN-USE-20261123: whether TakeNotes has something waiting (the lobby board says so; nothing is taken).
 bool NotesWaiting() const;
 // Earl's words for a tip, and what a caller says back (a place the player has not heard of, by the game's seed; else nobody saw a thing).
 static FString OnAirLine(const FString& Title);
 // OutVoice: whose voice says it ("woman", "man", "old"), bound to the words (a woman's husband, the baby, "ma'am").
 FString CallBack(const FGiven& G,FString& OutPlace,FString& OutAnswer,FString* OutVoice=nullptr) const;
 // F10: the next waiting tip read now, or its call-back now, whatever the hour and the radio. What was said; empty: nothing waiting.
 FString DevNext();
 // N1110 PHOTO-03: what callers and the CB said they saw, kept for the notebook and paid against the player's own photograph (S47Witness.h).
 FS47Witness& Witness(){return Wit;}
 const FS47Witness& Witness() const{return Wit;}
 // PLAN-CHECK-5 / P3 (S47PointOut.h, s47.case.PointOut): a statement given on 1420 that a registered photograph backed up, waiting for
 // Earl (its witness id and the clock it was queued; once each, at most MaxConfirm waiting), and how many he has said: on the air in his
 // turn with a recording he has, or, once NoteAfter has gone by with no turn of his, in his note at the lobby. Saved as "confirm" (id and
 // clock) and "confirmed", each only when there is any; an older save has neither.
 static constexpr int32 MaxConfirm=8;
 static constexpr double NoteAfter=3600.;
 struct FConfirm{FString Id;double At=0;};
 bool Confirm(const FString& StatementId);
 // FELT-0212 slice D (S47FieldOutcome): a waiting one taken off the queue unsaid (its note is given at SARO instead). False: not waiting.
 bool Withdraw(const FString& StatementId);
 int32 Confirmed() const{return ConfirmedCount;}
 const TArray<FConfirm>& ConfirmWaiting() const{return ToConfirm;}
 // Pure: takes the first waiting one queued at least MinWait before Now off the queue (its id copied out). False: none yet.
 static bool PopConfirm(TArray<FConfirm>& Queue,double Now,double MinWait,FString& OutId);
private:
 TArray<FConfirm> ToConfirm;int32 ConfirmedCount=0;
 bool bTellNext=false; // the next 1420 turn after a confirmation: a caller who points somewhere, when there is one (not saved)
 bool StepConfirm(class FS47Station& Station);
 // Said (already off the queue): on the air (bHeard), or written in Earl's note; the toast and the record, the trust, the sooner turn.
 void SaidConfirm(FString StatementId,bool bHeard);
 FS47Witness Wit;
 // Keeps one statement: who said it, the place it names, the words as said.
 void KeepStatement(const FString& Id,const FString& Who,const FString& Place,const FString& Text);
 US47Main* M=nullptr;
 TSet<FString> Used;
 TArray<int32> TalkRecent;
 TArray<FGiven> Tipped;
 // The next tip's turn on 1420 (StepAm), when there is one waiting: true if it took the slot.
 bool StepTipped(class FS47Station& Station);
 FString TitleOf(const FString& Place) const;
 // Its turn has come, said on the air or not: the call-back's place heard of.
 void Back(FGiven& G);
 double CbIn=40,AmIn=60;
 // LOOP-R7B-20261116 (the tempo critic: the drives are dead air): after a minute at the wheel the cab radio comes on, now and then,
 // with a faint line from another channel, always under its caption (CbTalk's words; Tom 15 Nov: CB sound only with real CB text,
 // never mumbling without words, no static), and goes quiet the moment something is coming (the silence before).
 double DriveFor=0,CabGap=0,CabLeft=0;bool bCabOn=false;
 void StepCab(double Dt);
 void CabOff();
 bool CabHush() const;
public:
 enum class ECabTurn:uint8{Off,Wait,Say};
 static constexpr double CabAfter=60,CabHushHold=90;
 // Pure: whether the far channel says something now. Off: hushed or not a minute yet (the radio goes off); Say needs words.
 static ECabTurn CabTurn(double DriveFor,bool bHush,bool bBusy,bool bOn,double Gap,bool bHaveText);
 static double CabSecs(const FString& Text){return FMath::Clamp(2.+Text.Len()/16.,4.,10.);}
private:
 bool Ready(const TCHAR* Needs,int32 Trust) const;
 void StepCb();
 void StepAm();
};
