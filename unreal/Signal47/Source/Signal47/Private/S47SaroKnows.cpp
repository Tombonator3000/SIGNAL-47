// SARO-KNOWS-20261114: what somebody above the station knows (S47SaroKnows.h). The rules are pure (Due) and tested; the rest hands
// each trace to the system it comes through and keeps its loose thread in the notebook.
#include "S47SaroKnows.h"
#include "S47Audio.h"
#include "S47Docs.h"
#include "S47Freeform.h"
#include "S47Ledger.h"
#include "S47Mail.h"
#include "S47Main.h"
#include "S47NightLog.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Predecessor.h"
#include "S47Script.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47WardReport.h"
#include "S47Web.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroKnows, Log, All);

namespace S47SaroKnowsLocal
{
 constexpr int32 NClue=int32(FS47SaroKnows::EClue::Count);
 const TCHAR* const MeridianDoc=TEXT("telex-saro-meridian");
 const TCHAR* const AheadDoc=TEXT("telex-saro-wardahead");
 const TCHAR* const ContractPiece=TEXT("saro:contract");
 const TCHAR* const CheckPiece=TEXT("saro:payment");
 // What Ward can be said to know of before it is sent: a landing, prints on the shoulder, a figure on the rise or on foot.
 bool AheadKey(const FString& K)
 {
  for(const TCHAR* P:{TEXT("landing_seen_d"),TEXT("lights_trace_landing_d"),TEXT("road_tracks_d"),TEXT("horizon_figure_d"),TEXT("figure_near_d")})if(K.StartsWith(P,ESearchCase::CaseSensitive))return true;
  return false;
 }
 bool LandingKey(const FString& K){return K.StartsWith(TEXT("landing_seen_d"),ESearchCase::CaseSensitive)||K.StartsWith(TEXT("lights_trace_landing_d"),ESearchCase::CaseSensitive);}
 // SARO's visitors' lot by the gate, in SARO's own metres (S47Visitors: x -18.2 to -7.8, z 10.5 to 20.5).
 const FVector GateAt(-13.,1.,15.5);
}

const TCHAR* FS47SaroKnows::IdOf(EClue C)
{
 switch(C)
 {
  case EClue::Meridian:return TEXT("meridian");
  case EClue::Contract:return TEXT("contract");
  case EClue::Number:return TEXT("number");
  case EClue::WardAhead:return TEXT("wardahead");
  case EClue::Redacted:return TEXT("redacted");
  case EClue::NoCar:return TEXT("nocar");
  case EClue::Payment:return TEXT("payment");
  case EClue::Codeword:return TEXT("codeword");
  default:return TEXT("");
 }
}

bool FS47SaroKnows::Due(EClue C,const FState& St,const FIn& In)
{
 if(C>=EClue::Count||Fired(St,C))return false;
 const auto MetDay=[&St](EClue X){return St.Met.FindRef(IdOf(X));};
 switch(C)
 {
  // The day after the first job is filed at the earliest: somebody else has the file.
  case EClue::Meridian:return In.Day>=MeridianDay&&In.Filed>=1;
  // The post, a day after MERIDIAN's paper was torn off.
  case EClue::Contract:return In.Day>=ContractDay&&Met(St,EClue::Meridian)&&In.Day>MetDay(EClue::Meridian);
  // The number is on the card by the phone once the contract is out of the box: due, it can be rung (and is fired when it is).
  case EClue::Number:return Met(St,EClue::Contract);
  // Her office, in office hours, the day after a night the player has not sent her.
  case EClue::WardAhead:return In.Day>=AheadDay&&Met(St,EClue::Meridian)&&In.UnsentDay>0&&In.Day>In.UnsentDay&&In.bWardHours;
  // April's file in the records room, once there has been a landing and the contract has named CANDLEWOOD.
  case EClue::Redacted:return In.Day>=RedactedDay&&In.LandingDay>0&&Met(St,EClue::Contract);
  // Late at the station, after the number was rung or the file read.
  case EClue::NoCar:return In.Day>=CarDay&&(Met(St,EClue::Number)||Met(St,EClue::Redacted))&&In.bAtSaro&&In.Hour>=CarFrom&&In.Hour<CarTo;
  case EClue::Payment:return In.Day>=PaymentDay&&In.Filed>=PaymentFiled&&Fired(St,EClue::Contract);
  // The next paper printed after the file was read (LedgerPrinted).
  case EClue::Codeword:return In.Day>=CodewordDay&&Met(St,EClue::Redacted);
  default:return false;
 }
}

S47J::FObj FS47SaroKnows::SaveState(const FState& St)
{
 auto O=S47J::New(),F=S47J::New(),Mt=S47J::New();
 for(const auto& P:St.Fired)S47J::Set(F,*P.Key,P.Value);
 for(const auto& P:St.Met)S47J::Set(Mt,*P.Key,P.Value);
 S47J::Set(O,TEXT("fired"),F);S47J::Set(O,TEXT("met"),Mt);
 if(St.AdIssue>0)S47J::Set(O,TEXT("ad"),St.AdIssue);
 if(St.WardNight>0)S47J::Set(O,TEXT("wardNight"),St.WardNight);
 // LOOP-R2A-20261116; LOOP-R3C-20261116: always once the check is out (0 undecided), so that a save without it is a d83 one
 if(St.Check>0||St.Fired.Contains(IdOf(EClue::Payment))){S47J::Set(O,TEXT("check"),St.Check);S47J::Set(O,TEXT("checkDay"),St.CheckDay);}
 if(St.CheckAd>0)S47J::Set(O,TEXT("checkAd"),St.CheckAd);
 if(St.BearingDay>0)S47J::Set(O,TEXT("bearing"),St.BearingDay); // LOOP-R2-SARO-OUT-20261116 (optional)
 if(St.ReyesDay>0)S47J::Set(O,TEXT("reyes"),St.ReyesDay); // LOOP-R4A-20261117 (optional)
 return O;
}
FS47SaroKnows::FState FS47SaroKnows::LoadState(const S47J::FObj& O,bool bOldLetterPaid)
{
 FState St;
 if(!O.IsValid())return St;
 TSet<FString> Known;for(int32 I=0;I<S47SaroKnowsLocal::NClue;++I)Known.Add(IdOf(EClue(I)));
 const auto Read=[&Known](const S47J::FObj& From,TMap<FString,int32>& To)
 {
  if(!From.IsValid())return;
  for(const auto& P:From->Values)
  {
   double N=0;
   const FString Key(*P.Key);
   if(Known.Contains(Key)&&P.Value&&P.Value->TryGetNumber(N)&&FMath::IsFinite(N)&&N>=1&&N<=36500&&FMath::FloorToDouble(N)==N)To.Add(Key,int32(N));
  }
 };
 Read(S47J::Obj(O,TEXT("fired")),St.Fired);Read(S47J::Obj(O,TEXT("met")),St.Met);
 // Nothing met that was never fired.
 for(auto It=St.Met.CreateIterator();It;++It)if(!St.Fired.Contains(It->Key))It.RemoveCurrent();
 St.AdIssue=FMath::Clamp(S47J::Int(O,TEXT("ad")),0,1000);
 St.WardNight=FMath::Clamp(S47J::Int(O,TEXT("wardNight")),0,36500);
 // LOOP-R2A-20261116; LOOP-R3C-20261116: the check in hand, no "check" in the save, and the letter paid: a d83 save, whose letter
 // cashed its $40 itself when it was taken out (FS47Mail "dollars"), so it counts as cashed that day, not as a choice still to make
 // (a d84 save without the field and without the letter's money is still undecided)
 const bool bCheckHeld=St.Met.Contains(IdOf(EClue::Payment)),bOldCheck=bCheckHeld&&!O->HasField(TEXT("check"))&&bOldLetterPaid;
 St.Check=bOldCheck?1:bCheckHeld?FMath::Clamp(S47J::Int(O,TEXT("check")),0,3):0;
 St.CheckDay=bOldCheck?St.Met.FindRef(IdOf(EClue::Payment)):FMath::Clamp(S47J::Int(O,TEXT("checkDay")),0,36500);St.CheckAd=FMath::Clamp(S47J::Int(O,TEXT("checkAd")),0,1000);
 St.BearingDay=FMath::Clamp(S47J::Int(O,TEXT("bearing")),0,36500); // an older save has none: not read yet
 St.ReyesDay=MetCount(St)>=int32(EClue::Count)?FMath::Clamp(S47J::Int(O,TEXT("reyes")),0,36500):0; // LOOP-R4A-20261117
 return St;
}

// ---------- in the game ----------
void FS47SaroKnows::Begin(const S47J::FObj& Saved)
{
 S=LoadState(Saved,M&&M->Freeform&&M->Freeform->Mail&&M->Freeform->Mail->OldCheckPaid());bLive=true; // LOOP-R3C-20261116 (FS47Mail begins first)bSynced=false;Look=0;
 UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: %d of %d traces out, %d met"),S.Fired.Num(),S47SaroKnowsLocal::NClue,S.Met.Num());
}
int32 FS47SaroKnows::Today() const{return M&&M->Freeform?FMath::Max(1,M->Freeform->Day()):1;}
FString FS47SaroKnows::DateOf(int32 Day) const{return M&&M->Freeform?S47Ledger::DateLine(M->Freeform->DateOfDay(FMath::Max(1,Day))):FString(TEXT("THE NIGHT IN QUESTION"));}
bool FS47SaroKnows::Gather(FIn& Out) const
{
 if(!M||!M->Freeform||!M->Freeform->Active())return false;
 const FS47FreeformSession& F=*M->Freeform;
 Out.Day=FMath::Max(1,F.Day());
 Out.Hour=FMath::Fmod(FMath::Max(0.,F.Clock()),86400.)/3600.;
 Out.bWardHours=FS47Predecessor::WardHours(F.Clock());
 Out.bAtSaro=IsValid(M->Web.Get())&&M->Web->Area()==TEXT("saro");
 Out.Filed=0;
 for(const auto& J:F.Jobs())if(J.Stage==FS47FreeformSession::EJobStage::Filed&&!FS47FreeformSession::ReferenceCheck(J))++Out.Filed;
 Out.LandingDay=0;Out.UnsentDay=0;
 for(const auto& P:F.FindingDayMap())
 {
  if(P.Value<1)continue;
  if(S47SaroKnowsLocal::LandingKey(P.Key)&&(Out.LandingDay==0||P.Value<Out.LandingDay))Out.LandingDay=P.Value;
  if(!S47SaroKnowsLocal::AheadKey(P.Key))continue;
  bool bSent=false;
  if(F.NightLog)for(const auto& Sh:F.NightLog->Sheets())bSent|=Sh.Night==P.Value&&Sh.Sent>=0;
  if(F.WardReport)for(const auto& R:F.WardReport->Reports())bSent|=R.Sent>=0&&R.First<=P.Value&&P.Value<=R.Last;
  if(!bSent&&(Out.UnsentDay==0||P.Value<Out.UnsentDay))Out.UnsentDay=P.Value;
 }
 return true;
}
void FS47SaroKnows::Step(double Dt)
{
 using namespace S47SaroKnowsLocal;
 if(!bLive||!M||!M->Freeform)return;
 // After a Continue: every thread met is in the notebook (a page with the same id is replaced, never doubled).
 if(!bSynced&&M->Story){bSynced=true;for(int32 I=0;I<NClue;++I)if(Met(S,EClue(I)))Note(EClue(I));if(MetCount(S)>0)NoteCount(Today());}
 Look-=Dt;if(Look>0)return;Look=2;
 FIn In;if(!Gather(In))return;
 auto& F=*M->Freeform;
 // What came through the telex or the post is met once it is in hand.
 const auto HasDoc=[this](const TCHAR* Id){if(!M->Story)return false;for(const FS47Doc& D:M->Story->Docs())if(D.Id==Id)return true;return false;};
 const auto OutOfBox=[&F](const TCHAR* Id){return F.Mail&&F.Mail->Ever(Id)&&!F.Mail->Holds(Id)&&!F.Mail->Coming(Id);};
 if(Fired(S,EClue::Meridian)&&!Met(S,EClue::Meridian)&&HasDoc(MeridianDoc))Meet(EClue::Meridian,In.Day);
 if(Fired(S,EClue::WardAhead)&&!Met(S,EClue::WardAhead)&&HasDoc(AheadDoc))Meet(EClue::WardAhead,In.Day);
 if(Fired(S,EClue::Contract)&&!Met(S,EClue::Contract)&&OutOfBox(ContractPiece))Meet(EClue::Contract,In.Day);
 if(Fired(S,EClue::Payment)&&!Met(S,EClue::Payment)&&OutOfBox(CheckPiece))Meet(EClue::Payment,In.Day);
 // At most one new trace a day comes by itself, so they spread over the nights.
 for(const auto& P:S.Fired)if(P.Value==In.Day&&P.Key!=IdOf(EClue::Number)&&P.Key!=IdOf(EClue::Redacted)&&P.Key!=IdOf(EClue::Codeword))return;
 // LOOP-R2A-20261116: a cashed check is seen where it went: two days on, Meridian's telex says it was presented
 if(S.Check==1&&In.Day>=S.CheckDay+PresentedAfter&&F.QueueTelex(TEXT("telex-saro-presented"),TEXT("Telex: MERIDIAN / ROUTING 7"),TEXT("MERIDIAN / ROUTING 7"),PresentedText(DateOf(S.CheckDay))))
 {S.Check=3;UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: Meridian has the cashed check"));M->RequestAutosave();}
 for(const EClue C:{EClue::Meridian,EClue::Contract,EClue::WardAhead,EClue::NoCar,EClue::Payment})if(Due(C,S,In)){Deliver(C,In);break;}
}
bool FS47SaroKnows::CashCheck()
{
 if(!CheckUndecided()||!M||!M->Freeform)return false;
 S.Check=1;S.CheckDay=Today();
 M->Freeform->Earn(CheckDollars);
 M->Freeform->RecordEvidence(TEXT("saro-check-cashed"),FString(CashedLine()));
 if(M->UI)M->UI->Toast(CashedLine(),6);
 UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: the Account 7 check cashed, day %d"),S.CheckDay);
 M->RequestAutosave();return true;
}
bool FS47SaroKnows::KeepCheck()
{
 if(!CheckUndecided()||!M||!M->Freeform)return false;
 S.Check=2;S.CheckDay=Today();
 M->Freeform->RecordEvidence(TEXT("saro-check-kept"),FString(KeptLine()));
 if(M->UI)M->UI->Toast(KeptLine(),6);
 UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: the Account 7 check kept as evidence, day %d"),S.CheckDay);
 M->RequestAutosave();return true;
}
FString FS47SaroKnows::PresentedText(const FString& Date)
{
 return FString::Printf(TEXT("ZCZC MRD 0688\nTO   SARO CALICHE / NIGHT DESK\nFM   MERIDIAN / ROUTING 7\n\nLOMA TRUST NO. 0002 PRESENTED %s.\nPAYEE NIGHT OPERATOR SARO. ENDORSEMENT ON FILE.\nACCOUNT 7 NOTES THE ACCEPTANCE.\n\nROUTING 7 ENDS\nNNNN"),*Date);
}
void FS47SaroKnows::Deliver(EClue C,const FIn& In)
{
 using namespace S47SaroKnowsLocal;
 auto& F=*M->Freeform;
 bool bOut=false;
 switch(C)
 {
  case EClue::Meridian:bOut=F.QueueTelex(MeridianDoc,TEXT("Telex: MERIDIAN / ROUTING 7"),TEXT("MERIDIAN / ROUTING 7"),MeridianText(DateOf(In.Day-1)));break;
  case EClue::WardAhead:
   bOut=F.QueueTelex(AheadDoc,TEXT("Telex: Dr. Ward's office"),TEXT("DISTRICT OFFICE / DR. WARD"),AheadText(DateOf(In.UnsentDay)));
   if(bOut)S.WardNight=In.UnsentDay;
   break;
  case EClue::Contract:
  case EClue::Payment:
  {
   if(!F.Mail||!F.Mail->Live())return;
   FS47Mail::FPiece P;P.Kind=TEXT("letter");
   if(C==EClue::Contract){P.Id=ContractPiece;P.Ref=TEXT("A carbon copy, no covering letter");P.Text=ContractText();}
   else{P.Id=CheckPiece;P.Ref=TEXT("An envelope from a bank in Albuquerque");P.Text=CheckText();} // LOOP-R2A-20261116: not cashed by itself any more: a choice (CashCheck, KeepCheck)
   bOut=F.Mail->Post(P);
   break;
  }
  case EClue::NoCar:
  {
   bOut=true;
   if(M->UI)M->UI->Toast(TEXT("An engine idling at the gate, no lights. It pulls away down the service road, still dark. No plate on it that you could see."),6);
   if(IsValid(M->Audio)){FS47Sound O;O.At=GateAt;O.Gain=.5f;M->Audio->Sfx(TEXT("engineIdle"),O);O.When=4.f;O.Gain=.3f;M->Audio->Sfx(TEXT("thudSoft"),O);}
   break;
  }
  default:return;
 }
 if(!bOut)return;
 S.Fired.Add(IdOf(C),In.Day);
 UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: %s out on day %d"),IdOf(C),In.Day);
 if(C==EClue::NoCar)Meet(C,In.Day);
 if(M)M->RequestAutosave();
}
void FS47SaroKnows::Meet(EClue C,int32 Day)
{
 if(!Fired(S,C)||Met(S,C))return;
 S.Met.Add(IdOf(C),FMath::Max(1,Day));
 UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: %s met on day %d, a loose thread in the notebook"),IdOf(C),Day);
 Note(C);
 NoteCount(Day);
 if(M)M->RequestAutosave();
}
FString FS47SaroKnows::CountText(const FState& St)
{
 FString Out=TEXT("The loose threads, counted. Nobody asked me to count them.\n");
 for(int32 I=0;I<int32(EClue::Count);++I)if(Met(St,EClue(I)))Out+=TEXT("\n- ")+FString(ThreadTitle(EClue(I))).Replace(TEXT("Loose thread: "),TEXT(""));
 const int32 N=MetCount(St);
 Out+=N>=int32(EClue::Count)?FString(TEXT("\n\nEight. That's all of them, or all they left out.")):FString::Printf(TEXT("\n\n%d to go, if there are eight. There were eight on the contract's schedule."),int32(EClue::Count)-N);
 return Out;
}
FString FS47SaroKnows::ReyesPageText()
{
 return TEXT("A sheet from a shift pad, folded in four, behind April's file where copy 2 should be. Reyes's hand.\n\n")
  TEXT("\"Eight. Meridian, the carbon, the number, the check, the car with no plates, the file, Ward knowing first, the paper. ")
  TEXT("I wrote them down so I would stop going over them.\n\n")
  TEXT("Whoever has this desk now: you counted too. Don't call the number twice. Keep your originals where you can see them.\"");
}
void FS47SaroKnows::NoteCount(int32 Day)
{
 if(!M||!M->Story)return;
 FS47Doc D;D.Id=TEXT("saro-candlewood");D.Title=CountTitle(MetCount(S));D.Kind=TEXT("hand");D.Page=CountText(S);D.Transcript=D.Page;
 M->Story->AddDoc(D);
 if(ReyesDue(S))
 {
  S.ReyesDay=FMath::Max(1,Day);
  if(M->UI)M->UI->Toast(TEXT("Something was filed behind April's night file in the records room."),6);
  UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: eight of eight, a page of Reyes's in the records room, day %d"),S.ReyesDay);
 }
 if(S.ReyesDay>0)
 {
  FS47Doc P;P.Id=TEXT("saro-reyes-page");P.Title=TEXT("A page in Reyes's hand, behind April's file");P.Kind=TEXT("hand");P.Page=ReyesPageText();P.Transcript=P.Page;
  M->Story->AddDoc(P);
 }
}
bool FS47SaroKnows::CountSelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool bOk,const TCHAR* What){bAll&=bOk;Lines.Add(FString(bOk?TEXT("PASS "):TEXT("FAIL "))+TEXT("LOOP-R4A: 5: ")+What);};
 FState St;
 for(int32 I=0;I<3;++I){St.Fired.Add(IdOf(EClue(I)),2);St.Met.Add(IdOf(EClue(I)),3);}
 const bool bThree=MetCount(St)==3&&CountTitle(MetCount(St))==TEXT("CANDLEWOOD 3 OF 8")&&!ReyesDue(St)&&KnownBonus(St)==0&&CountText(St).Contains(TEXT("5 to go"));
 for(int32 I=0;I<int32(EClue::Count);++I){St.Fired.Add(IdOf(EClue(I)),2);St.Met.Add(IdOf(EClue(I)),4);}
 const bool bDue=ReyesDue(St);St.ReyesDay=9;
 const FState Back=LoadState(S47J::Read(S47J::Write(SaveState(St))));
 FState Old=St;Old.ReyesDay=0;const auto OldSave=SaveState(Old);
 Check(bThree&&CountTitle(8)==TEXT("CANDLEWOOD 8 OF 8"),TEXT("the notebook sheet counts the threads met, CANDLEWOOD n OF 8"));
 Check(bDue&&!ReyesDue(St)&&KnownBonus(St)==2&&Back.ReyesDay==9&&KnownBonus(Back)==2&&!OldSave->HasField(TEXT("reyes"))&&LoadState(OldSave).ReyesDay==0,
  TEXT("at eight of eight a page of Reyes's turns up once, counts two known, and survives a Continue; a save without it has none"));
 Check(S47Script::LintText(ReyesPageText()).IsEmpty()&&S47Script::LintText(CountText(St)).IsEmpty()&&!ReyesPageText().Contains(TEXT("alien"),ESearchCase::IgnoreCase)&&!ReyesPageText().Contains(TEXT("1947")),
  TEXT("the page and the sheet hint and explain nothing (lint-clean)"));
 return bAll;
}
void FS47SaroKnows::Note(EClue C) const
{
 if(!M||!M->Story)return;
 FS47Doc D;D.Id=FString(TEXT("saro-thread-"))+IdOf(C);D.Title=ThreadTitle(C);D.Kind=TEXT("hand");
 D.Page=ThreadText(C,C!=EClue::Number||bCallNight);D.Transcript=D.Page;
 M->Story->AddDoc(D);
}
void FS47SaroKnows::CallNumber()
{
 if(!NumberKnown()||!M||!M->UI||!M->Freeform)return;
 const double H=FMath::Fmod(FMath::Max(0.,M->Freeform->Clock()),86400.)/3600.;
 const bool bAgain=NumberCalled(),bNight=H>=20.||H<6.;
 FS47Doc D;D.Id=TEXT("saro-call");D.Title=TEXT("The number on the back of the contract");D.Kind=TEXT("hand");D.Page=CallText(bNight,bAgain);D.Transcript=D.Page;
 if(!bAgain){bCallNight=bNight;S.Fired.Add(IdOf(EClue::Number),Today());Meet(EClue::Number,Today());}
 M->UI->Document(D);
}
bool FS47SaroKnows::FolderThere() const
{
 FIn In;
 return bLive&&(Fired(S,EClue::Redacted)||(Gather(In)&&Due(EClue::Redacted,S,In)));
}
void FS47SaroKnows::OpenFolder()
{
 if(!FolderThere()||!M||!M->UI)return;
 if(!Fired(S,EClue::Redacted)){S.Fired.Add(IdOf(EClue::Redacted),Today());Meet(EClue::Redacted,Today());}
 // LOOP-R2-SARO-OUT-20261116: after the code word the last line reads through as a bearing toward the mine, and its circle is pencilled once
 double Az=-1;
 if(Met(S,EClue::Codeword)&&M->Freeform)
 {
  const FS47Places::FDef* Where=FS47Places::Def(BearingPlace);
  double X=Where?Where->X:0,Z=Where?Where->Z:0;
  if(M->Freeform->Places)M->Freeform->Places->Spot(BearingPlace,X,Z);
  double Sx=0,Sz=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,Sx,Sz);
  Az=FS47Places::Whole(FS47Places::AzimuthOf(Sx,Sz,X,Z));
  if(BearingDue(S)&&Where&&M->Freeform->Places&&M->Freeform->Places->NoteCircle(FS47Places::NoteFile,BearingPlace,X,Z,M->Freeform->Clock(),Today(),BearingSpread,BearingLive))
  {
   S.BearingDay=Today();
   UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: April's last line read as a bearing, %03.0f toward %s, day %d"),Az,BearingPlace,S.BearingDay);
   M->UI->Toast(BearingToast(Az),8);
   M->RequestAutosave();
  }
 }
 FS47Doc D;D.Id=TEXT("saro-file-april");D.Title=TEXT("April's night file, copy 2");D.Kind=TEXT("typed");D.Stamp=TEXT("COPY 2 OF 2");D.Page=FolderText(Az);D.Transcript=D.Page;
 if(M->Story)M->Story->AddDoc(D);
 M->UI->Document(D);
}
void FS47SaroKnows::LedgerPrinted(int32 No)
{
 FIn In;
 if(bLive&&No>=1&&S.Check==2&&S.CheckAd==0){S.CheckAd=No;UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: the kept check's notice in the Ledger, issue %d"),No);} // LOOP-R2A-20261116
 if(!bLive||No<1||!Gather(In)||!Due(EClue::Codeword,S,In))return;
 S.AdIssue=No;S.Fired.Add(IdOf(EClue::Codeword),In.Day);
 UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: codeword in the Ledger, issue %d"),No);
}
void FS47SaroKnows::Classified(S47Ledger::FIssue& Issue) const
{
 if(S.CheckAd>0&&Issue.No==S.CheckAd){S47Ledger::FNote K;K.Head=CheckAdHead();K.Body=CheckAdBody();Issue.Letters.Add(K);} // LOOP-R2A-20261116
 if(S.AdIssue<1||Issue.No!=S.AdIssue)return;
 S47Ledger::FNote N;N.Head=AdHead();N.Body=AdBody();
 Issue.Letters.Add(N);
}
void FS47SaroKnows::LedgerOpened(int32 No)
{
 if(!bLive||S.AdIssue<1||No!=S.AdIssue||Met(S,EClue::Codeword))return;
 Meet(EClue::Codeword,Today());
 // LOOP-R2-SARO-OUT-20261116: the thought that sends the player back to the file (and from it, out to the mine)
 if(M&&M->UI&&FolderRead())M->UI->Thought(CodewordThought(),6.f);
}

// ---------- the words ----------
FString FS47SaroKnows::MeridianText(const FString& Date)
{
 return FString::Printf(TEXT("ZCZC MRD 0612\nTO   SARO CALICHE / NIGHT DESK\nFM   MERIDIAN / ROUTING 7\n\nYOUR NIGHT FILE OF %s RECEIVED THIS OFFICE.\nCOPY RETAINED. ORIGINAL TO DISTRICT AS USUAL.\nNO ACKNOWLEDGMENT REQUIRED.\nDO NOT ADDRESS THIS OFFICE THROUGH DISTRICT.\n\nROUTING 7 ENDS\nNNNN"),*Date);
}
FString FS47SaroKnows::ContractText()
{
 return TEXT("SERVICES AGREEMENT / CARBON, PAGE 3 OF 3\n\n")
  TEXT("... and the Contractor shall have access to the station's records, tapes and original recordings at any hour, without notice to the night operator, and shall be furnished a copy of each night file as it is made.\n\n")
  TEXT("Schedule B. Collection of originals under CANDLEWOOD.\n\n")
  TEXT("For the District: (signature, illegible)\nFor the Contractor: MERIDIAN SYSTEMS GROUP\n(no address given)\n\n")
  TEXT("Typed on the back, then crossed through in pen:\nOFFICE  505 835-2260");
}
FString FS47SaroKnows::CallText(bool bNight,bool bAgain)
{
 if(bAgain)return TEXT("Three rising tones, then a recording: \"The number you have dialed is not in service. Please check the number and dial again.\"\n\nYou check the number. It is the one on the contract.");
 if(bNight)return TEXT("It rings twice. Somebody picks up and says nothing. A room: a fan, a chair that creaks.\n\nYou say it is the night desk at SARO.\n\nA man, unhurried: \"We know who you are. You're not the one who called in April.\"\n\nA click, and the dial tone.");
 return TEXT("It rings eleven times. Then it is picked up, and nobody is there. Not a breath. A click, and a tone you have never heard on a line before, and then the dial tone.");
}
FString FS47SaroKnows::FolderText(double Az)
{
 const FString Last=Az<0||!FMath::IsFinite(Az)?FString(TEXT("04/13  (the whole entry is blacked out)\n\n"))
  :FString::Printf(TEXT("04/13  XXXXXXXXXXXXXXX BEARING %03.0f XXXXXXXXXXXXXXXXXXXXXXXXXXX\n(Held to the lamp, the marker is thinner where the keys struck hardest. One figure reads through. Nothing else does.)\n\n"),FS47Places::Whole(Az));
 return FString(TEXT("NIGHT FILE / SARO / APRIL 1 TO 13, 1986\nCOPY 2 OF 2.  DISTRIBUTION: DISTRICT (1), ROUTING 7 (2)\n\n"))
  +TEXT("OPERATOR: XXXXXXXXXXXX\n\n")
  +TEXT("04/03  XXXXXXXXXXXXXXXXXX bearing XXX XXXXXXXXXXXX no further action.\n")
  +TEXT("04/07  XXXXXXXXX XXXXX XXXXXXXXXXXXXX CANDLEWOOD XXXXXXX\n")
  +TEXT("04/09  XXXXXXXXXXXXXXXX XXXXXX XXXX operator advised XXXXXXXXX\n")
  +TEXT("04/11  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX\n")
  +Last
  +TEXT("ORIGINALS: COLLECTED 04/15.  SIGNED FOR: XXXX");
}
FString FS47SaroKnows::BearingToast(double Az)
{
 return FString::Printf(TEXT("April's file, the last line: one figure through the black, BEARING %03.0f. From here that runs out toward the west side. Circled on your map."),FS47Places::Whole(Az));
}
FString FS47SaroKnows::AheadText(const FString& Date)
{
 return FString::Printf(TEXT("TO   SARO NIGHT DESK\nFM   DISTRICT OFFICE / DR. WARD\n\nRE YOUR OBSERVATION OF THE NIGHT OF %s.\nNOTED HERE ALREADY. NO NEED TO TELEX IT SEPARATELY.\nKEEP IT IN THE NIGHT LOG AS WRITTEN. NOTHING FURTHER.\n\nWARD"),*Date);
}
FString FS47SaroKnows::CheckText()
{
 return TEXT("LOMA TRUST COMPANY, ALBUQUERQUE\nCASHIER'S CHECK NO. 0002\n\nPAY TO: NIGHT OPERATOR, SARO\nFORTY AND NO/100 DOLLARS ($40.00)\nREMITTER: ACCOUNT 7 (ROUTING)\nMEMO: SERVICES, NIGHT FILE\n\n")
  TEXT("A slip clipped to it, typed: \"No. 0001 to this payee was never presented. It has been voided.\"\n\nNo letter. Cashed, it is forty dollars. Kept, it is a record of who paid.");
}
const TCHAR* FS47SaroKnows::ThreadTitle(EClue C)
{
 switch(C)
 {
  case EClue::Meridian:return TEXT("Loose thread: MERIDIAN / ROUTING 7");
  case EClue::Contract:return TEXT("Loose thread: a contract with no address");
  case EClue::Number:return TEXT("Loose thread: the number on the back");
  case EClue::WardAhead:return TEXT("Loose thread: Ward already knew");
  case EClue::Redacted:return TEXT("Loose thread: April's file, blacked out");
  case EClue::NoCar:return TEXT("Loose thread: a car at the gate");
  case EClue::Payment:return TEXT("Loose thread: forty dollars from Account 7");
  case EClue::Codeword:return TEXT("Loose thread: CANDLEWOOD again");
  default:return TEXT("Loose thread");
 }
}
FString FS47SaroKnows::ThreadText(EClue C,bool bNight)
{
 switch(C)
 {
  case EClue::Meridian:return TEXT("A telex on the machine, not from Ward. MERIDIAN / ROUTING 7. They have a copy of my night file. Who sends it to them? Not through District, they say. Then through who?");
  case EClue::Contract:return TEXT("A carbon of a contract in the post, no envelope sender. MERIDIAN SYSTEMS GROUP. No street, no city. Our records and originals at any hour. Schedule B: CANDLEWOOD. A number on the back, crossed out. Crossed out by who?");
  case EClue::Number:return bNight?FString(TEXT("Called the number. A man said they know who I am, and that I'm not the one who called in April. Who called in April? From this phone?"))
                                  :FString(TEXT("Called the number. It was picked up. Nobody there, then a click. Somebody keeps that line open. For what?"));
  case EClue::WardAhead:return TEXT("Ward's telex about a night I haven't sent her. Not on the log, not in the report. Noted already, she says. Noted by who?");
  case EClue::Redacted:return TEXT("April's night file in records, copy 2. Copy 2 goes to ROUTING 7. The operator's name blacked out. CANDLEWOOD on the 7th. Originals collected on the 15th, signed for by somebody blacked out too.");
  case EClue::NoCar:return TEXT("A car at the gate in the middle of the night, lights off, engine running. No plate. Gone down the service road before I got a look. Nobody comes up here at night. Did they want to be seen?");
  case EClue::Payment:return TEXT("A check for forty dollars. Account 7, Routing. For the night file. No. 0001 went to the night operator here and was never cashed. Paid for what, and by whom?");
  case EClue::Codeword:return TEXT("CANDLEWOOD in the Ledger's classifieds. \"All accounts closed. Nothing further to Caliche.\" Signed R.7. Whose accounts?");
  default:return FString();
 }
}
TArray<FString> FS47SaroKnows::AllText()
{
 TArray<FString> Out={MeridianText(TEXT("MONDAY, APRIL 28, 1986")),ContractText(),CallText(true,false),CallText(false,false),CallText(true,true),FolderText(),FolderText(251.),BearingToast(251.),CodewordThought(),AheadText(TEXT("MONDAY, APRIL 28, 1986")),CheckText(),AdHead(),AdBody(),PresentedText(TEXT("MONDAY, APRIL 28, 1986")),CheckAdHead(),CheckAdBody(),CashedLine(),KeptLine()};
 for(int32 I=0;I<S47SaroKnowsLocal::NClue;++I){Out.Add(ThreadTitle(EClue(I)));Out.Add(ThreadText(EClue(I),true));Out.Add(ThreadText(EClue(I),false));}
 return Out;
}

// ---------- self-test ----------
bool FS47SaroKnows::SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool bOk,const FString& What){bAll&=bOk;Lines.Add(FString(bOk?TEXT("PASS "):TEXT("FAIL "))+TEXT("saro-knows: SARO-KNOWS-20261114 ")+What);};
 constexpr int32 N=S47SaroKnowsLocal::NClue;
 // A player who files a job on the first night, sees a landing on the third and sends nothing to Ward till the weekly report, at the
 // station every night past one and at the desk in Ward's hours; papers in hand the day they come. The order the rules give, by day.
 TArray<FString> Order;TArray<int32> Days;FState St;bool bOnce=true;
 for(int32 Day=1;Day<=10;++Day)for(const double Hour:{1.,10.,22.})
 {
  FIn In;In.Day=Day;In.Hour=Hour;In.Filed=Day>=1?FMath::Min(Day,5):0;In.LandingDay=Day>=3?3:0;In.UnsentDay=Day>=3?3:0;In.bAtSaro=true;In.bWardHours=Hour>=8&&Hour<21;
  // What the player has in hand comes first, as Step meets it.
  for(int32 I=0;I<N;++I){const FString Id=IdOf(EClue(I));if(St.Fired.Contains(Id)&&!St.Met.Contains(Id)&&St.Fired[Id]<Day)St.Met.Add(Id,Day);}
  bool bToday=false;for(const auto& P:St.Fired)bToday|=P.Value==Day&&P.Key!=TEXT("number")&&P.Key!=TEXT("redacted")&&P.Key!=TEXT("codeword");
  for(int32 I=0;I<N;++I)
  {
   const EClue C=EClue(I);
   const bool bByItself=C==EClue::Meridian||C==EClue::Contract||C==EClue::WardAhead||C==EClue::NoCar||C==EClue::Payment;
   if(C==EClue::Codeword||(bByItself&&bToday))continue; // the code word comes with a paper (below)
   if(!Due(C,St,In))continue;
   bOnce&=!St.Fired.Contains(IdOf(C));
   St.Fired.Add(IdOf(C),Day);Order.Add(IdOf(C));Days.Add(Day);
   if(C==EClue::Number||C==EClue::Redacted||C==EClue::NoCar)St.Met.Add(IdOf(C),Day);
   if(bByItself)bToday=true;
  }
  // A Thursday paper on day 9 carries the code word; read that day.
  if(Day==9&&Due(EClue::Codeword,St,In)){St.Fired.Add(TEXT("codeword"),Day);St.Met.Add(TEXT("codeword"),Day);Order.Add(TEXT("codeword"));Days.Add(Day);}
  for(int32 I=0;I<N;++I)bOnce&=!Due(EClue(I),St,In)||!St.Fired.Contains(IdOf(EClue(I)));
 }
 {
  TArray<FString> Seen;bool bDup=false;for(const FString& Id:Order){bDup|=Seen.Contains(Id);Seen.Add(Id);}
  bOnce&=!bDup;
 }
 const int32 IxM=Order.IndexOfByKey(TEXT("meridian")),IxC=Order.IndexOfByKey(TEXT("contract")),IxN=Order.IndexOfByKey(TEXT("number")),IxR=Order.IndexOfByKey(TEXT("redacted")),IxK=Order.IndexOfByKey(TEXT("codeword")),IxA=Order.IndexOfByKey(TEXT("wardahead")),IxP=Order.IndexOfByKey(TEXT("payment")),IxV=Order.IndexOfByKey(TEXT("nocar"));
 const bool bAllIn=Order.Num()==N&&IxM>=0&&IxC>=0&&IxN>=0&&IxR>=0&&IxK>=0&&IxA>=0&&IxP>=0&&IxV>=0;
 Check(bAllIn&&Days.Last()<=10,FString::Printf(TEXT("all %d traces come within the first ten nights for a player who works (%s)"),Order.Num(),*FString::Join(Order,TEXT(" "))));
 Check(bAllIn&&IxM<IxC&&IxC<IxN&&IxC<IxR&&IxR<IxK&&IxM<IxA&&IxC<IxP&&(IxV>IxN||IxV>IxR),TEXT("each comes in its order: MERIDIAN, the contract, then the number and the file, the code word after the file"));
 {
  TSet<int32> Spread;for(int32 I=0;I<Days.Num();++I)if(Order[I]!=TEXT("number")&&Order[I]!=TEXT("redacted")&&Order[I]!=TEXT("codeword"))Spread.Add(Days[I]);
  Check(Spread.Num()==5&&Days[0]>=MeridianDay,TEXT("what comes by itself comes one a day, never on the first day"));
 }
 Check(bOnce,TEXT("each trace comes once"));
 // Never before its condition: everything else true, the one thing missing.
 {
  FIn All;All.Day=10;All.Hour=1;All.Filed=5;All.LandingDay=3;All.UnsentDay=3;All.bAtSaro=true;All.bWardHours=true;
  FState Every;for(int32 I=0;I<N;++I){Every.Fired.Add(IdOf(EClue(I)),1);Every.Met.Add(IdOf(EClue(I)),1);}
  const auto Without=[&](EClue C,std::initializer_list<EClue> Gone){FState X=Every;X.Fired.Remove(IdOf(C));X.Met.Remove(IdOf(C));for(const EClue G:Gone){X.Fired.Remove(IdOf(G));X.Met.Remove(IdOf(G));}return X;};
  const auto In=[&](TFunctionRef<void(FIn&)> Edit){FIn X=All;Edit(X);return X;};
  bool bGate=true;
  for(int32 I=0;I<N;++I)bGate&=Due(EClue(I),Without(EClue(I),{}),All)||EClue(I)==EClue::NoCar;
  bGate&=Due(EClue::NoCar,Without(EClue::NoCar,{}),All);
  bGate&=!Due(EClue::Meridian,Without(EClue::Meridian,{}),In([](FIn& X){X.Filed=0;}))&&!Due(EClue::Meridian,Without(EClue::Meridian,{}),In([](FIn& X){X.Day=1;}));
  bGate&=!Due(EClue::Contract,Without(EClue::Contract,{EClue::Meridian}),All);
  bGate&=!Due(EClue::Number,Without(EClue::Number,{EClue::Contract}),All);
  bGate&=!Due(EClue::WardAhead,Without(EClue::WardAhead,{}),In([](FIn& X){X.UnsentDay=0;}))&&!Due(EClue::WardAhead,Without(EClue::WardAhead,{}),In([](FIn& X){X.bWardHours=false;}))&&!Due(EClue::WardAhead,Without(EClue::WardAhead,{}),In([](FIn& X){X.UnsentDay=X.Day;}));
  bGate&=!Due(EClue::Redacted,Without(EClue::Redacted,{}),In([](FIn& X){X.LandingDay=0;}))&&!Due(EClue::Redacted,Without(EClue::Redacted,{EClue::Contract}),All);
  bGate&=!Due(EClue::NoCar,Without(EClue::NoCar,{}),In([](FIn& X){X.bAtSaro=false;}))&&!Due(EClue::NoCar,Without(EClue::NoCar,{}),In([](FIn& X){X.Hour=12;}))&&!Due(EClue::NoCar,Without(EClue::NoCar,{EClue::Number,EClue::Redacted}),All);
  bGate&=!Due(EClue::Payment,Without(EClue::Payment,{}),In([](FIn& X){X.Filed=2;}))&&!Due(EClue::Payment,Without(EClue::Payment,{EClue::Contract}),All);
  bGate&=!Due(EClue::Codeword,Without(EClue::Codeword,{EClue::Redacted}),All)&&!Due(EClue::Codeword,Without(EClue::Codeword,{}),In([](FIn& X){X.Day=6;}));
  for(int32 I=0;I<N;++I)bGate&=!Due(EClue(I),Every,All);
  Check(bGate,TEXT("none comes before what opens it, and none comes again once it has"));
 }
 // A Continue: the state comes back as it was; an older save has none; nonsense is dropped.
 {
  FState A;A.Fired.Add(TEXT("meridian"),2);A.Fired.Add(TEXT("contract"),3);A.Met.Add(TEXT("meridian"),3);A.AdIssue=2;A.WardNight=3;
  const FState B=LoadState(S47J::Read(S47J::Write(SaveState(A))));
  const FState Old=LoadState(S47J::FObj());
  auto Bad=S47J::New(),F=S47J::New(),Mt=S47J::New();S47J::Set(F,TEXT("meridian"),2.5);S47J::Set(F,TEXT("nonsense"),3);S47J::Set(F,TEXT("contract"),-4);S47J::Set(Mt,TEXT("payment"),5);S47J::Set(Bad,TEXT("fired"),F);S47J::Set(Bad,TEXT("met"),Mt);
  const FState X=LoadState(Bad);
  Check(B.Fired.OrderIndependentCompareEqual(A.Fired)&&B.Met.OrderIndependentCompareEqual(A.Met)&&B.AdIssue==2&&B.WardNight==3&&Old.Fired.IsEmpty()&&Old.Met.IsEmpty()&&Old.AdIssue==0&&X.Fired.IsEmpty()&&X.Met.IsEmpty(),
   TEXT("what has come and what was met survive saving and loading; an older save starts with none; nonsense in a save is dropped"));
  // And the loaded state does not bring a trace back.
  FIn In;In.Day=5;In.Filed=3;In.bWardHours=true;In.UnsentDay=3;
  Check(!Due(EClue::Meridian,B,In)&&!Due(EClue::Contract,B,In),TEXT("after loading, what had come does not come again"));
  // LOOP-R2A-20261116: the check's choice survives a Continue; a save without it (or without the check in hand) has none
  FState C;C.Fired.Add(TEXT("payment"),6);C.Met.Add(TEXT("payment"),6);C.Check=2;C.CheckDay=6;C.CheckAd=3;
  const FState D=LoadState(S47J::Read(S47J::Write(SaveState(C))));
  FState E=C;E.Met.Reset();const FState G=LoadState(S47J::Read(S47J::Write(SaveState(E))));
  Check(D.Check==2&&D.CheckDay==6&&D.CheckAd==3&&G.Check==0&&Old.Check==0&&!SaveState(A)->HasField(TEXT("check"))&&FString(CheckText()).Contains(TEXT("Kept, it is a record"))&&PresentedText(TEXT("X")).Contains(TEXT("NO. 0002 PRESENTED X")),
   TEXT("LOOP-R2A: the $40 check is a choice (cashed, or kept as evidence); the choice and the Ledger issue of its notice survive a Continue"));
  // LOOP-R3C-20261116: a d83 save paid the $40 when the letter was taken out: no second $40 from the choice; a save of now always
  // says the choice, undecided too; the old letter still in the box loses its dollars at loading
  {
   const S47J::FObj D83=SaveState(C);D83->RemoveField(TEXT("check"));D83->RemoveField(TEXT("checkDay"));
   const FState Was=LoadState(S47J::Read(S47J::Write(D83)),true),D84=LoadState(S47J::Read(S47J::Write(D83)),false);
   FState Open;Open.Fired.Add(TEXT("payment"),6);Open.Met.Add(TEXT("payment"),7);
   const S47J::FObj OpenO=SaveState(Open);const FState OpenBack=LoadState(S47J::Read(S47J::Write(OpenO)));
   FState Posted;Posted.Fired.Add(TEXT("payment"),6);const S47J::FObj PostedO=SaveState(Posted);
   FS47Mail::FPiece Letter;Letter.Id=S47SaroKnowsLocal::CheckPiece;Letter.Kind=TEXT("letter");Letter.Goods.Add(TEXT("dollars"),CheckDollars);
   FS47Mail::FPiece Other;Other.Id=TEXT("letter:balloon");Other.Kind=TEXT("letter");Other.Goods.Add(TEXT("dollars"),5);
   const bool bDropped=FS47Mail::DropOldCheckDollars(Letter)&&!Letter.Goods.Contains(TEXT("dollars"))&&!FS47Mail::DropOldCheckDollars(Letter)&&!FS47Mail::DropOldCheckDollars(Other)&&Other.Goods.FindRef(TEXT("dollars"))==5;
   Check(Was.Check==1&&Was.CheckDay==6&&D84.Check==0&&OpenO->HasField(TEXT("check"))&&OpenBack.Check==0&&PostedO->HasField(TEXT("check"))&&LoadState(PostedO).Check==0&&bDropped,
    TEXT("LOOP-R3C: a d83 save whose letter paid its $40 loads as cashed (no second $40), one whose letter did not stays a choice; a save now always says the choice; the old letter's dollars are dropped, others' kept"));
  }
 }
 // LOOP-R2-SARO-OUT-20261116: the last line reads as a bearing only after the code word, its circle once, kept over a save
 {
  FState A;A.Fired.Add(TEXT("redacted"),4);A.Met.Add(TEXT("redacted"),4);
  const bool bBefore=!BearingDue(A);
  A.Fired.Add(TEXT("codeword"),9);A.Met.Add(TEXT("codeword"),9);
  const bool bDue=BearingDue(A);
  A.BearingDay=9;
  const FState B=LoadState(S47J::Read(S47J::Write(SaveState(A))));
  FState Old=A;Old.BearingDay=0;const S47J::FObj OldO=SaveState(Old);
  const bool bText=FolderText().Contains(TEXT("(the whole entry is blacked out)"))&&!FolderText(251.).Contains(TEXT("whole entry"))&&FolderText(251.).Contains(TEXT("BEARING 251"))
   &&FolderText(147.).Contains(TEXT("BEARING 148"))&&FolderText(251.).Contains(TEXT("CANDLEWOOD"))&&!FolderText(251.).Contains(TEXT("mine"),ESearchCase::IgnoreCase);
  Check(bBefore&&bDue&&!BearingDue(A)&&B.BearingDay==9&&!BearingDue(B)&&!OldO->HasField(TEXT("bearing"))&&LoadState(OldO).BearingDay==0&&BearingDue(LoadState(OldO))&&bText,
   TEXT("April's last line reads as a bearing only once the code word is met, opens its circle once (kept over a save; an older save has none and may still), and never says what it was of"));
  const FS47Places::FDef* Mine=FS47Places::Def(BearingPlace);
  Check(Mine&&BearingSpread<=12&&BearingLive>=86400.,TEXT("the bearing points at the Esperanza mine, a narrow circle that stays a while"));
 }
 // The words: Freeform's spoiler limits, the post's words, no name for the operator before, no conclusion.
 {
  bool bLint=true;FString Why;
  for(const FString& T:AllText())
  {
   FString Word;
   if(const FString L=S47Script::LintText(T);!L.IsEmpty()){bLint=false;Why=L;}
   if(!S47Ledger::Clean(T,Word)){bLint=false;Why=Word;}
   for(const TCHAR* W:{TEXT("Reyes"),TEXT("47"),TEXT("government"),TEXT("private firm"),TEXT("CIA"),TEXT("Air Force"),TEXT("taken")})if(T.Contains(W,ESearchCase::CaseSensitive)){bLint=false;Why=W;}
  }
  Check(bLint,Why.IsEmpty()?FString(TEXT("every word keeps to Freeform's limits, names nobody before you, and never says who they are")):TEXT("a word over the line: ")+Why);
  bool bAsk=true;for(int32 I=0;I<N;++I)bAsk&=ThreadText(EClue(I),true).EndsWith(TEXT("?"))||ThreadText(EClue(I),true).Contains(TEXT("blacked out too"));
  Check(bAsk,TEXT("every loose thread ends on a question or an open end, none on an answer"));
 }
 return bAll;
}
