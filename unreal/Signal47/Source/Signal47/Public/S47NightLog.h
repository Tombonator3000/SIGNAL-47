#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;
class SWidget;

// NIGHTLOG-20261108 (Tom, 8 November: "nattens logg kl. 06"). At six in the morning a short typed sheet of the night just gone: what
// the player saw and heard (only what they really met: the field records the night left, the radio traffic that reached them), time
// nobody can account for, gear that failed on them, what went wrong with the night's work, and the money. Plain, in the station's
// words, no conclusions and nothing the player did not notice.
//
// It goes in the notebook (Documents). OPS can telex it to Dr. Ward at any hour; her office initials it in office hours with a line of
// its own, written on the sheet, and the sheets she has had count toward her assessment (FS47Predecessor::Points). Freeform only,
// saved under "nightLog"; an older save starts with none.
class FS47NightLog
{
public:
 explicit FS47NightLog(US47Main* Main):M(Main){if(Main)Live()=this;}
 ~FS47NightLog(){if(Live()==this)Live()=nullptr;}
 static FS47NightLog*& Live(){static FS47NightLog* P=nullptr;return P;} // the session's own, for DarkBefore
 void Begin(const S47J::FObj& Saved);
 void Stop(){}
 void Step(double Dt);
 S47J::FObj Save() const;

 // Night N runs from 19:00 on shift day N to 06:00 the next morning (FS47FreeformSession::NightOf counts from 08:00).
 static double DuskOf(int32 N){return (N-1)*86400.+19*3600.;}
 static double SixOf(int32 N){return (N-1)*86400.+30*3600.;}

 enum class EPart:uint8{Seen,Time,Gear,Work};
 struct FLine{double Clock=0;EPart Part=EPart::Seen;FString At;FString Text;FString Place;}; // D48-20261110: Place, where the player stood when it was noticed (optional in a save)
 // A night as it is typed. Pure: the tests and the developer's menu build one by hand.
 struct FNight
 {
  int32 Night=0;FString From,To; // "MON APR 28"
  int32 CashFrom=0,CashTo=0,In=0,Out=0,Carried=0;
  TArray<FLine> Lines;
  TArray<FString> Work;
  // CHAIN-2-20261109: DELIVERED, the same three lines every morning: the field money tonight (SideLeft: what is left of the week's
  // cap, under 0 not said; bSameNight: a field record paid at the same-night rate), what opened on the stores list tonight, and how
  // tonight counts toward Dr. Ward's assessment (empty: nothing from out on the land).
  int32 Side=0,SideLeft=-1;bool bSameNight=false;
  TArray<FString> Opened;FString Ward;
  FString ReceiptAttachment;
 };
 static FString Type(const FNight& N);
 // What Dr. Ward writes under it when her office has read it: from what is on the sheet, never what it means.
 static FString RemarkFor(const FNight& N);
 // A field record's words, as the sheet has them: the first sentence, no longer than a line, its own time taken off the front.
 static FString Lead(const FString& Record,FString& OutAt);
 // CASES-OPS-20261109: a sheet's line about a case (the WORK line FS47FreeformSession::CaseRecordLine gives it, "THE REPEATED INTERVAL: ...", once "Case 1, ...", or an
 // older sheet's case record under SEEN AND HEARD): the station's own business. The weekly report leaves it off (FS47WardReport).
 static bool CaseLine(const FString& Text);

 // Facts: the sheet's lines as they were typed (the work's too, as Work lines), for the weekly report (FS47WardReport).
 struct FSheet{int32 Night=0;FString Title,Page,Remark;double Typed=0,Sent=-1,Read=-1;TArray<FLine> Facts;};
 const TArray<FSheet>& Sheets() const{return Logs;}
 // Sheets Dr. Ward's office has initialed: what the assessment counts.
 int32 ReadCount() const;
 bool Tonight() const{return Night>0;}
 FString DayThreeReceiverCheck() const;

 // OPS: the sheets not yet sent, each with its telex button, and what has come back.
 void OpsRows(TArray<TSharedRef<SWidget>>& Rows);
 bool Send(int32 N);
 // TELEX-20261109: her office's receipt comes back on the telex in the control room ("telex-nightlog-N"); torn off there, her line
 // goes on the sheet in the notebook too.
 void Received(int32 N);
 static FString ReceiptId(int32 N){return FString::Printf(TEXT("telex-nightlog-%d"),N);}

 // D48-20261110 (D46-19, the notebook's EVENTS page): every happening the player has met, newest first, by date, time, place and a plain
 // kind word; the sheets' SEEN AND HEARD lines (and gear that failed out there) and what the player has logged by hand. Own entries are
 // saved under "own" in this object; an older save has none.
 struct FEvent{double Clock=0;FString When,Place,Kind,Text;bool bOwn=false;bool bHearsay=false;}; // NOTEBOOK-20261118: bHearsay, what a caller or the CB said they saw (FS47Witness), not met by the player
 TArray<FEvent> Events() const;
 static const TArray<FString>& EventKinds();   // lights, sounds, figure, power, animals, signal, other
 static const TArray<FString>& EventPhrases(); // the short notes to choose from
 static FString KindOf(const FString& Text);   // a line's plain kind word, from its words
 FString PlaceNow() const;                     // where the player stands (the save card's place name)
 // "Log something you saw": the kind and the note by their number; the place is where the player stands and the time is now. False: not
 // possible now (no game, a number out of range, the same entry again within the minute).
 bool LogOwn(int32 Kind,int32 Phrase);
 // TASKS-TEN-20261113 (change 7): a line under WORK on tonight's sheet, at the clock now ("Dale asked on the walkie: ..."); nothing outside a night
 void Note(const FString& Text);
 // FELT-WEEK1-REST-20261114 (8), critics 14 Nov: unrest the player really noticed (FS47Happenings::Noticed) leaves one SEEN AND HEARD
 // line, only while tonight's sheet has none, so the sheet never says «Nothing out of the ordinary» after a night that felt otherwise.
 void NoteFelt(const FString& Text);
 int32 OwnCount() const{return Own.Num();}
 // FIX10-9 (→ M3): when each entry logged by hand was made (game clock), oldest first: OPS sets one a night against the array's own log
 // (FS47FreeformSession::AskWhatCameBack, OwnNoteFor).
 TArray<double> OwnClocks() const{TArray<double> Out;for(const FOwn& E:Own)Out.Add(E.Clock);return Out;}
 // F10 and tests: type tonight's sheet now with what it has so far; a stretch of lost time; open the last sheet.
 bool DevTypeNow();
 void DevLostTime(double Minutes);
 bool DevOpenLast() const;
 // SEEN-OUTSIDE-20261205 (N-69, s47.log.SeenFromOutside): from night 15 the 06:00 sheet may carry one more line under SEEN AND HEARD that
 // describes the player's flashlight as it was seen from outside: the longest stand in the open with it lit, 3 min or more and 800 m or
 // more from SARO, with the minute, the distance and the bearing from the station (no place name; never 47 in a minute, a count or a
 // bearing: 47 is written 48, 047 as 048). Week 3 every other night (the seed), week 4 every night with such a stand; never on a night
 // something else already followed or measured the player (S47UfoTropes::Watched). Dr. Ward's written remark on it: "The light at
 // 23:14 was yours, I take it." No voice. The best stand so far is saved under tonight ("seen"); the watched flag is saved with the route book.
 static FString OutsideClock(double Clock);
 static FString OutsideLine(double Clock,int32 Minutes,double Km,double Deg,bool bWentDark);
 static bool OutsideDue(int32 Night,int32 Seed,double StopMin,double DistM,bool bAtSaro);
 static bool SeenOutsideOn();
 static bool SelfLine(const FString& Text); // the sheet's own line about the player's light (kept out of the weekly report)
 // DARK-NIGHT-20261205 (N-76, s47.log.DarkNight): from night 15 a night can be a dark one: out on foot 800 m or more from SARO for 20 min or more
 // after 22:00, the flashlight lit under 60 s in all of it, the work lights never lit. Then the 06:00 sheet has a miss line in place of the light
 // line ("Something on foot without a light, near the 254 line from the station. Lost it." at the longest stand without a light; 47 is written 48),
 // it takes the night's Watched, Dr. Ward's written remark asks whether that was the player as well, and the next night the Hive's land act
 // forgets the player's places (no pencil mark, no place memory, no lure place from yesterday's route). The night is kept with the route book (Continue).
 static bool DarkOn();
 static bool DarkDue(int32 Night,double LitSec,double OutMin,double DistM,bool bWork);
 static FString MissLine(double Deg);
 static bool MissLineIs(const FString& Text);
 static bool DarkBefore(int32 Night); // true when last night was a dark one and the switch is on (the Hive then draws a plain land place)
 bool DevTypeMissed(); // F10: a made-up dark stand (night 16, lamp 12 s, 41 min out, 01:12, 254) on tonight's sheet; neither Watched nor kept
 bool DevTypeSeenOutside(); // F10: a made-up stand (23:14, 11 min, 3.2 km, 254, dark) on tonight's sheet; neither Watched nor the night's gate
 static bool SelfTest(TArray<FString>& Lines);
private:
 US47Main* M=nullptr;
 TArray<FSheet> Logs;
 struct FOwn{double Clock=0;FString Kind,Place,Text;};
 TArray<FOwn> Own; // D48-20261110
 FString WhenOf(double Clock) const;
 // Tonight, as it goes (saved): the night, when it began for the sheet, the money, the lines, the gear's counts.
 int32 Night=0;
 double From=0;
 int32 CashFrom=0,CashIn=0,CashOut=0;
 TArray<FLine> Lines;
 int32 Flickers=0,Drifts=0,Coughs=0,Jumps=0;
 // CHAIN-2-20261109: the field money tonight, and what was on the stores list at dusk (saved, "side" and "open"; an older save has
 // neither: the list is read again on the first step). LastSideLeft: what was left of the week's cap last step (not saved).
 int32 Side=0,LastSideLeft=-1;
 TSet<FString> OpenAtDusk;bool bOpenKnown=false;
 void OpenNow(TSet<FString>& Out) const;
 FString WardLine() const;
 // Watching (not saved: read again from the world on the first step).
 bool bPrimed=false,bDevLost=false;
 double LastClock=0;
 int32 LastCash=0,LastFindings=-1,LastSaid=-1;
 int32 BaseFlickers=0,BaseDrifts=0,BaseCoughs=0,BaseJumps=0;
 bool bLampDead=false,bStuck=false,bFlat=false,bHot=false,bPowerOut=false,bArrayOut=false,bWasTaken=false;
 TSet<FString> Known,SaidKnown;
 // SEEN-OUTSIDE-20261205: the stand the player is making now (not saved) and the best one tonight (saved under "seen").
 struct FSeenStop{bool bHave=false,bDark=false;double Clock=0,Seconds=0,DistM=0,Deg=0;FString Place;};
 FSeenStop Best;
 bool bStand=false,bStandBest=false,bDevSeen=false;
 // DARK-NIGHT-20261205: tonight's count out on foot (saved under "dark"), and the stand without a light that is being made (not saved)
 struct FDarkNote{double LitSec=0,OutSec=0,DistM=0,Deg=0,StopClock=0,StopSec=0;bool bWork=false,bStop=false,bVoid=false;
  double RunSec=0,RunClock=0,RunDeg=0,RunDist=0,FarDist=0,FarDeg=0,FarClock=0;}; // Run: the longest stretch without a light; Far: the point farthest out
 FDarkNote Dk;
 bool bDStand=false,bDBest=false,bDevDark=false;
 double DsX=0,DsZ=0,DsSince=0,DarkLast=0,RunX=0,RunZ=0,RunSince=0,RunBest=0;bool bRun=false;
 bool DarkPick(double& Clock,double& Deg,double& Dist) const; // the miss minute: the stand, else the longest stretch without a light, else the farthest point
 bool DarkNow() const; // tonight, as it stands: a dark night (the same test CloseSeen makes at 06:00; used before it has run)
 void WatchDark(double Now);
 double StandX=0,StandZ=0,StandSince=0,StandLast=0;
 void WatchOutside(double Now);
 void CloseSeen();
 void Prime();
 void Open(int32 N,double At);
 void Close(double Now);
 void Add(double Clock,EPart Part,const FString& Text,const FString& At=FString());
 void Watch(double Now,bool& bOutLost);
 void Receive(double Now);
 FNight Gather() const;
 FSheet* Find(int32 N);
 void File(const FSheet& S) const;
 FString Place() const;
};
