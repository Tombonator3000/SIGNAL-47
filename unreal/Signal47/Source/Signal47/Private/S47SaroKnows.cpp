// SARO-KNOWS-20261114: what somebody above the station knows (S47SaroKnows.h). The rules are pure (Due) and tested; the rest hands
// each trace to the system it comes through and keeps its loose thread in the notebook.
#include "S47SaroKnows.h"
#include "S47Audio.h"
#include "S47Docs.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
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
#include "S47Walker.h"
#include "S47WardReport.h"
#include "S47Web.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47SaroKnows, Log, All);

namespace S47SaroKnowsLocal
{
 constexpr int32 NClue=int32(FS47SaroKnows::EClue::Count);
 const TCHAR* const MeridianDoc=TEXT("telex-saro-meridian");
 const TCHAR* const AheadDoc=TEXT("telex-saro-wardahead");
 const TCHAR* const AheadAgainDoc=TEXT("telex-saro-wardahead-big"); // LOOP-R11A-20261117
 const TCHAR* const ContractPiece=TEXT("saro:contract");
 const TCHAR* const CheckPiece=TEXT("saro:payment");
 const TCHAR* const GatePiece=TEXT("saro:gate"); // LOOP-R5A-20261117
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
 // LOOP-R5A-20261117 (all optional; a save without them is one from before)
 if(St.BearingSeen>0)S47J::Set(O,TEXT("bearingSeen"),St.BearingSeen);
 if(St.Calls>0){S47J::Set(O,TEXT("calls"),St.Calls);S47J::Set(O,TEXT("callDay"),St.CallDay);}
 if(St.GateDay>0)S47J::Set(O,TEXT("gate"),St.GateDay);
 if(St.GateMet>0)S47J::Set(O,TEXT("gateMet"),St.GateMet);
 if(St.MineDay>0)S47J::Set(O,TEXT("mine"),St.MineDay);
 if(St.AheadRound>0)S47J::Set(O,TEXT("aheadRound"),St.AheadRound); // LOOP-R11A-20261117 (optional)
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
 // LOOP-R5A-20261117: a save from before has no bearingSeen: a bearing already circled was read that day; no "calls" with the number
 // rung: it was rung once (the first answer heard); the rest absent, none yet
 St.BearingSeen=FMath::Clamp(S47J::Int(O,TEXT("bearingSeen")),0,36500);if(St.BearingDay>0&&St.BearingSeen<=0)St.BearingSeen=St.BearingDay;
 if(!Met(St,EClue::Codeword))St.BearingSeen=St.BearingDay=0;
 const bool bRung=St.Met.Contains(IdOf(EClue::Number));
 St.Calls=bRung?FMath::Clamp(O->HasField(TEXT("calls"))?S47J::Int(O,TEXT("calls")):1,0,3):0;
 St.CallDay=bRung?FMath::Clamp(O->HasField(TEXT("callDay"))?S47J::Int(O,TEXT("callDay")):St.Met.FindRef(IdOf(EClue::Number)),0,36500):0;
 St.GateDay=Fired(St,EClue::NoCar)?FMath::Clamp(S47J::Int(O,TEXT("gate")),0,36500):0;
 St.GateMet=St.GateDay>0?FMath::Clamp(S47J::Int(O,TEXT("gateMet")),0,36500):0;
 St.MineDay=St.BearingDay>0?FMath::Clamp(S47J::Int(O,TEXT("mine")),0,36500):0;
 St.AheadRound=FMath::Clamp(S47J::Int(O,TEXT("aheadRound")),0,FS47Happenings::BigRounds); // LOOP-R11A-20261117: absent, not yet
 return St;
}

// ---------- in the game ----------
void FS47SaroKnows::Begin(const S47J::FObj& Saved)
{
 S=LoadState(Saved,M&&M->Freeform&&M->Freeform->Mail&&M->Freeform->Mail->OldCheckPaid());bLive=true; // LOOP-R3C-20261116 (FS47Mail begins first)
 bSynced=false;Look=0;PlotDial=180;DropCall(); // NUMBER-CALL-20261117: a call on the line ends with the night it was rung in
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
  if(!bSent&&(Out.UnsentDay==0||P.Value<Out.UnsentDay)){Out.UnsentDay=P.Value;Out.UnsentKind=P.Key;}
 }
 // LOOP-R11A-20261117: the big night whose days after are running, and whether it has gone to her
 Out.BigRound=0;Out.BigNight=0;Out.bBigSent=false;
 if(F.Happenings&&F.Happenings->BigLatest()>0)
 {
  Out.BigRound=F.Happenings->BigRoundNow();Out.BigNight=F.Happenings->BigLatest();
  if(F.NightLog)for(const auto& Sh:F.NightLog->Sheets())Out.bBigSent|=Sh.Night==Out.BigNight&&Sh.Sent>=0;
  if(F.WardReport)for(const auto& R:F.WardReport->Reports())Out.bBigSent|=R.Sent>=0&&R.First<=Out.BigNight&&Out.BigNight<=R.Last;
 }
 return true;
}
void FS47SaroKnows::Step(double Dt)
{
 using namespace S47SaroKnowsLocal;
 if(!bLive||!M||!M->Freeform)return;
 // After a Continue: every thread met is in the notebook (a page with the same id is replaced, never doubled).
 if(!bSynced&&M->Story){bSynced=true;for(int32 I=0;I<NClue;++I)if(Met(S,EClue(I)))Note(EClue(I));if(MetCount(S)>0)NoteCount(Today());
  if(S.GateMet>0)NoteExtra(TEXT("saro-thread-gate"),TEXT("Found: left in the box"),GateThread());
  if(S.MineDay>0)NoteExtra(TEXT("saro-thread-mine"),TEXT("Found: pencil on the boards"),MineThread(BackBearing()));}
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
 // LOOP-R5A-20261117: the morning after the car, what it left is in the box; taken out, a loose thread (not one of the eight)
 if(GateDue(S,In)&&F.Mail&&F.Mail->Live())
 {
  FS47Mail::FPiece P;P.Id=GatePiece;P.Kind=TEXT("letter");P.Ref=TEXT("An envelope with no stamp, left in the box");P.Text=GateText(DateOf(S.Fired.FindRef(IdOf(EClue::NoCar))));
  if(F.Mail->Post(P,true)||F.Mail->Ever(GatePiece)){S.GateDay=In.Day;UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: an envelope left in the box after the car, day %d"),In.Day);M->RequestAutosave();}
 }
 if(S.GateDay>0&&S.GateMet<=0&&OutOfBox(GatePiece))
 {
  S.GateMet=In.Day;NoteExtra(TEXT("saro-thread-gate"),TEXT("Found: left in the box"),GateThread());
  UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: the envelope from the gate taken out, day %d"),In.Day);M->RequestAutosave();
 }
 // LOOP-R5A-20261117: the plotted bearing taken out to the mine: the pencil on the boards, once
 if(MineDue(S,AtMine()))
 {
  S.MineDay=In.Day;
  const double Back=BackBearing();
  FS47Doc D;D.Id=TEXT("saro-mine-boards");D.Title=TEXT("Pencil on a board at the Esperanza mine");D.Kind=TEXT("hand");D.Page=MineText(Back);D.Transcript=D.Page;
  if(M->Story)M->Story->AddDoc(D);
  NoteExtra(TEXT("saro-thread-mine"),TEXT("Found: pencil on the boards"),MineThread(Back));
  if(M->UI)M->UI->Document(D);
  F.RecordEvidence(TEXT("saro-mine-boards"),MineThread(Back));
  UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: the pencil on the boards at the mine, day %d (back bearing %03.0f)"),In.Day,Back);
  M->RequestAutosave();
 }
 // At most one new trace a day comes by itself, so they spread over the nights.
 for(const auto& P:S.Fired)if(P.Value==In.Day&&P.Key!=IdOf(EClue::Number)&&P.Key!=IdOf(EClue::Redacted)&&P.Key!=IdOf(EClue::Codeword))return;
 // LOOP-R2A-20261116: a cashed check is seen where it went: two days on, Meridian's telex says it was presented
 if(S.Check==1&&In.Day>=S.CheckDay+PresentedAfter&&F.QueueTelex(TEXT("telex-saro-presented"),TEXT("Telex: MERIDIAN / ROUTING 7"),TEXT("MERIDIAN / ROUTING 7"),PresentedText(DateOf(S.CheckDay))))
 {S.Check=3;UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: Meridian has the cashed check"));M->RequestAutosave();}
 // LOOP-R11A-20261117: weeks three and four: her office has the big night before the player sent it, once
 if(AheadAgainDue(S,In)&&DeliverAgain(In))return;
 for(const EClue C:{EClue::Meridian,EClue::Contract,EClue::WardAhead,EClue::NoCar,EClue::Payment})if(Due(C,S,In)){Deliver(C,In);break;}
}
bool FS47SaroKnows::DeliverAgain(const FIn& In)
{
 if(!M||!M->Freeform||!AheadAgainTo(*M->Freeform,S,In,DateOf(In.BigNight)))return false;
 UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: Ward's office notes the big night of round %d (night %d) before it was sent, day %d"),S.AheadRound,In.BigNight,In.Day);
 M->RequestAutosave();
 return true;
}
bool FS47SaroKnows::AheadAgainTo(FS47FreeformSession& F,FState& St,const FIn& In,const FString& Date)
{
 using namespace S47SaroKnowsLocal;
 // The first note never came: this is it (met as that one is, when its telex is in hand); otherwise a second telex of its own.
 const bool bFirst=!Fired(St,EClue::WardAhead);
 if(!F.QueueTelex(bFirst?AheadDoc:AheadAgainDoc,TEXT("Telex: Dr. Ward's office"),TEXT("DISTRICT OFFICE / DR. WARD"),AheadText(Date,TEXT("big_night"))))return false;
 St.AheadRound=In.BigRound+1;
 if(bFirst){St.Fired.Add(IdOf(EClue::WardAhead),In.Day);St.WardNight=In.BigNight;}
 return true;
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
 return FString::Printf(TEXT("ZCZC MRD 0688\nTO   SARO CALICHE / NIGHT DESK\nFM   MERIDIAN / ROUTING 7\n\nNO. 0002 PRESENTED %s.\n\nNNNN"),*Date);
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
   bOut=F.QueueTelex(AheadDoc,TEXT("Telex: Dr. Ward's office"),TEXT("DISTRICT OFFICE / DR. WARD"),AheadText(DateOf(In.UnsentDay),In.UnsentKind));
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
 return TEXT("A sheet from a shift pad, folded in four, behind April's folder where copy 2 should be. Reyes's hand.\n\n")
  TEXT("\"Eight. Meridian, the carbon, the number, the check, the car with no plates, the copy 2 slip, Ward knowing first, the paper. ")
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
 // LOOP-R11A-20261117 (critic: the night file is April 13's and cannot be on a list written before it): the eighth is the copy 2 slip
 Check(!ReyesPageText().Contains(TEXT("file"))&&ReyesPageText().Contains(TEXT("the copy 2 slip")),TEXT("LOOP-R11A: the page from before names no file, only the copy 2 slip"));
 return bAll;
}
void FS47SaroKnows::Note(EClue C) const
{
 if(!M||!M->Story)return;
 FS47Doc D;D.Id=FString(TEXT("saro-thread-"))+IdOf(C);D.Title=ThreadTitle(C);D.Kind=TEXT("hand");
 D.Page=C==EClue::Number?NumberThread(S.Calls,S.Check):ThreadText(C);D.Transcript=D.Page; // LOOP-R5A-20261117: what the number has said so far
 M->Story->AddDoc(D);
}
void FS47SaroKnows::NoteExtra(const TCHAR* Id,const TCHAR* Title,const FString& Text) const
{
 if(!M||!M->Story)return;
 FS47Doc D;D.Id=Id;D.Title=Title;D.Kind=TEXT("hand");D.Page=Text;D.Transcript=Text;
 M->Story->AddDoc(D);
}
void FS47SaroKnows::CallNumber()
{
 if(!NumberKnown()||!M||!M->UI||!M->Freeform||CallRun)return;
 const double H=FMath::Fmod(FMath::Max(0.,M->Freeform->Clock()),86400.)/3600.;
 const bool bNight=H>=20.||H<6.;const int32 Day=Today();
 // LOOP-R5A-20261117: three answers over several nights (the voice about April; breathing; after the check, another voice), then dead
 const ECall C=CallOutcome(bNight,S.Calls,S.CallDay,Day,S.Check);
 // NUMBER-CALL-20261117: heard first, on the handset (S47NumberCall.cpp); it counts at its Commit beat (CommitCall), the paper after
 BeginCall(C,Day);
}
void FS47SaroKnows::CommitCall(ECall C,int32 Day,int32 Check)
{
 if(C==ECall::April||C==ECall::Breath||C==ECall::Second){++S.Calls;S.CallDay=Day;}
 if(!NumberCalled()){S.Fired.Add(IdOf(EClue::Number),Day);Meet(EClue::Number,Day);}
 else if(C==ECall::April||C==ECall::Breath||C==ECall::Second)Note(EClue::Number);
 UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: the number rung, answer %d, calls %d, day %d (check %d)"),int32(C),S.Calls,Day,Check);
 if(M)M->RequestAutosave();
}
FS47SaroKnows::ECall FS47SaroKnows::CallOutcome(bool bNight,int32 Calls,int32 CallDay,int32 Today,int32 Check)
{
 if(Calls>=3)return ECall::Dead;
 if(!bNight)return ECall::Tone;
 if(Calls<=0)return ECall::April;
 if(Today<=CallDay)return ECall::NoAnswer; // one answer a night
 if(Calls==1)return ECall::Breath;
 return Check!=0?ECall::Second:ECall::NoAnswer;
}
bool FS47SaroKnows::FolderThere() const
{
 FIn In;
 return bLive&&(Fired(S,EClue::Redacted)||(Gather(In)&&Due(EClue::Redacted,S,In)));
}
bool FS47SaroKnows::FileBearing(double& X,double& Z,double& Az) const
{
 const FS47Places::FDef* Where=FS47Places::Def(BearingPlace);
 if(!Where||!M||!M->Freeform)return false;
 X=Where->X;Z=Where->Z;
 if(M->Freeform->Places)M->Freeform->Places->Spot(BearingPlace,X,Z);
 double Sx=0,Sz=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,Sx,Sz);
 Az=FS47Places::Whole(FS47Places::AzimuthOf(Sx,Sz,X,Z));
 return FMath::IsFinite(Az);
}
double FS47SaroKnows::BackBearing() const
{
 double X=0,Z=0,Az=0;
 return FileBearing(X,Z,Az)?FMath::Fmod(Az+180.,360.):71.;
}
bool FS47SaroKnows::AtMine() const
{
 if(!M||!M->Player||!M->Web||!M->Freeform)return false;
 double X=0,Z=0,Az=0,Px=0,Pz=0;
 if(!FileBearing(X,Z,Az)||!S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,Px,Pz))return false;
 return FVector2D::Distance(FVector2D(Px,Pz),FVector2D(X,Z))<=MineNear;
}
void FS47SaroKnows::OpenFolder()
{
 if(!FolderThere()||!M||!M->UI)return;
 if(!Fired(S,EClue::Redacted)){S.Fired.Add(IdOf(EClue::Redacted),Today());Meet(EClue::Redacted,Today());}
 // LOOP-R2-SARO-OUT-20261116; LOOP-R5A-20261117: after the code word the last line shows its figure; nothing is circled for the player
 double Az=-1;
 if(Met(S,EClue::Codeword))
 {
  double X=0,Z=0;
  if(!FileBearing(X,Z,Az))Az=-1;
  else if(BearingDue(S))
  {
   S.BearingSeen=Today();
   UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: April's last line reads BEARING %03.0f, day %d (not plotted)"),Az,S.BearingSeen);
   M->RequestAutosave();
  }
 }
 FS47Doc D;D.Id=TEXT("saro-file-april");D.Title=TEXT("April's night file, copy 2");D.Kind=TEXT("typed");D.Stamp=TEXT("COPY 2 OF 2");D.Page=FolderText(Az);D.Transcript=D.Page;
 if(M->Story)M->Story->AddDoc(D);
 M->UI->Document(D);
}
bool FS47SaroKnows::PlotOn(FState& St,FS47Places* Places,double Plotted,double FileAz,double X,double Z,double Clock,int32 Day)
{
 if(!PlotDue(St)||!PlotHits(Plotted,FileAz))return false;
 if(Places&&!Places->NoteCircle(FS47Places::NoteFile,BearingPlace,X,Z,Clock,Day,BearingSpread,BearingLive))return false;
 St.BearingDay=FMath::Max(1,Day);
 return true;
}
bool FS47SaroKnows::PlotBearing()
{
 if(!PlotOpen()||!M||!M->Freeform||!M->Freeform->Places)return false;
 double X=0,Z=0,Az=0;if(!FileBearing(X,Z,Az))return false;
 const double Plotted=FS47Places::Whole(PlotDial);
 if(!PlotOn(S,M->Freeform->Places.Get(),Plotted,Az,X,Z,M->Freeform->Clock(),Today()))
 {
  if(M->UI)M->UI->Toast(MissToast(Plotted),6);
  UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: a bearing plotted at %03.0f, not the file's"),Plotted);
  return false;
 }
 UE_LOG(LogS47SaroKnows,Display,TEXT("S47: saro knows: April's bearing plotted, %03.0f toward %s, day %d"),Plotted,BearingPlace,S.BearingDay);
 if(M->UI)M->UI->Toast(PlottedToast(Plotted),8);
 M->RequestAutosave();
 return true;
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
  :FString::Printf(TEXT("04/13  XXXXXXXXXXXXXXX BEARING %03.0f XXXXXXXXXXXXXXXXXXXXXXXXXXX\n(Held to the lamp, the marker is thinner where the keys struck hardest. One figure reads through. Nothing else does.)\nStamped across the margin: PLOT FROM STN\n\n"),FS47Places::Whole(Az));
 return FString(TEXT("NIGHT FILE / SARO / APRIL 1 TO 13, 1986\nCOPY 2 OF 2.  DISTRIBUTION: DISTRICT (1), ROUTING 7 (2)\n\n"))
  +TEXT("OPERATOR: XXXXXXXXXXXX\n\n")
  +TEXT("04/03  XXXXXXXXXXXXXXXXXX bearing XXX XXXXXXXXXXXX no further action.\n")
  +TEXT("04/07  XXXXXXXXX XXXXX XXXXXXXXXXXXXX CANDLEWOOD XXXXXXX\n")
  +TEXT("04/09  XXXXXXXXXXXXXXXX XXXXXX XXXX operator advised XXXXXXXXX\n")
  +TEXT("04/11  XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX\n")
  +Last
  +TEXT("ORIGINALS: COLLECTED 04/15.  SIGNED FOR: XXXX");
}
FString FS47SaroKnows::PlottedToast(double Az)
{
 return FString::Printf(TEXT("BEARING %03.0f, pencilled from the station across the land map. It runs out toward the west side. The circle goes where the line meets the hills."),FS47Places::Whole(Az));
}
FString FS47SaroKnows::MissToast(double Az)
{
 return FString::Printf(TEXT("BEARING %03.0f, pencilled from the station. Not the figure on April's last line. You rub it out."),FS47Places::Whole(Az));
}
FString FS47SaroKnows::CallWords(ECall C,int32 Check)
{
 switch(C)
 {
  case ECall::April:return CallText(true,false);
  case ECall::Tone:return CallText(false,false);
  case ECall::Dead:return CallText(true,true);
  case ECall::NoAnswer:return TEXT("It rings and goes on ringing. Nobody picks up tonight.");
  case ECall::Breath:return TEXT("It rings once. Somebody picks up. Breathing, close to the mouthpiece, slow. A click on the line, like a second extension lifted somewhere.\n\nYou say it is the night desk at SARO.\n\nThe line breaks before you have finished.");
  case ECall::Second:return FString(TEXT("It rings twice. A different voice, a woman's, level, as if she had been waiting by it:\n\n"))
   +(Check==2?TEXT("\"You can keep the check. We have the file.\""):TEXT("\"Thank you for the file.\""))+TEXT("\n\nA click, and the dial tone.");
  default:return FString();
 }
}
FString FS47SaroKnows::NumberThread(int32 Calls,int32 Check)
{
 if(Calls<=0)return TEXT("The number on the back of the contract, rung by day. Picked up, nobody on it. A click and a tone.");
 FString T=TEXT("The number on the back of the contract, rung at night. A man: they know who I am. \"You're not the one who called in April.\"");
 if(Calls>=2)T+=TEXT("\nAnother night: breathing on the line, a second click, cut off when I spoke.");
 if(Calls>=3)T+=Check==2?TEXT("\nAfter the check: a woman. \"You can keep the check. We have the file.\""):TEXT("\nAfter the check: a woman. \"Thank you for the file.\"");
 return T;
}
FString FS47SaroKnows::GateText(const FString& Date)
{
 return FString::Printf(TEXT("No stamp, no postmark. The flap is tucked in, not sealed.\n\nInside, an instant print, the kind that comes up in your hand, gone brown at the edges: SARO's front steps at night, from the lot by the gate. The porch light is on. Somebody stands on the steps with a cup in one hand, looking the other way. It is you.\n\nOn the back, in ballpoint: %s. Nothing else."),*Date);
}
FString FS47SaroKnows::MineText(double BackAz)
{
 return FString::Printf(TEXT("On the top board of the stack by the adit, in pencil, in the hand of the survey tags:\n\n4-12  NEEDLE 5 OFF AT THE MOUTH, 20 OFF STANDING BACK. ORE WOULD PULL MORE.\nBACK-BEARING TO STN %03.0f\n\nThe cold air comes past your knees, steady as a fan. Your own needle swings toward the adit and settles there."),FS47Places::Whole(BackAz));
}
FString FS47SaroKnows::MineThread(double BackAz)
{
 return FString::Printf(TEXT("Esperanza mine, on the bearing from the station. Pencil on the top board of the stack, in the hand of the survey tags: April 12, back-bearing to the station %03.0f. The needle off less at the mouth than standing back, less than ore would pull. Cold air out of the adit, steady."),FS47Places::Whole(BackAz));
}
FString FS47SaroKnows::MineReportLine(double BackAz)
{
 return FString::Printf(TEXT("On the stacked boards, in pencil: a back-bearing from the mouth to the station, %03.0f, dated April 12.\n"),FS47Places::Whole(BackAz));
}
bool FS47SaroKnows::SpreadOk(const TArray<int32>& Days,int32 From,int32 To,int32 MaxQuiet)
{
 int32 Quiet=0;
 for(int32 D=From;D<=To;++D){Quiet=Days.Contains(D)?0:Quiet+1;if(Quiet>MaxQuiet)return false;}
 return true;
}
FString FS47SaroKnows::AheadText(const FString& Date,const FString& Kind)
{
 // LOOP-R5A-20261117 (paper test: the words must be the player's own): what the night's finding said, as the night file has it
 const auto Is=[&Kind](const TCHAR* P){return Kind.StartsWith(P,ESearchCase::CaseSensitive);};
 const TCHAR* What=Is(TEXT("landing_seen_d"))||Is(TEXT("lights_trace_landing_d"))?TEXT("THE LIGHTS THAT CAME DOWN ON THE FLAT"):Is(TEXT("road_tracks_d"))?TEXT("THE PRINTS ON THE HIGHWAY SHOULDER")
  :Is(TEXT("horizon_figure_d"))?TEXT("THE FIGURE ON THE RISE"):Is(TEXT("figure_near_d"))?TEXT("THE STEPS IN THE GRAVEL"):Is(TEXT("big_night"))?TEXT("THE ARRAY TURNING BY ITSELF ON REMOTE"):TEXT("YOUR OBSERVATION");
 return FString::Printf(TEXT("TO   SARO NIGHT DESK\nFM   DISTRICT OFFICE / DR. WARD\n\nRE %s, THE NIGHT OF %s.\nNOTED HERE ALREADY. NO NEED TO TELEX IT SEPARATELY.\nKEEP IT IN THE NIGHT FILE AS WRITTEN. NOTHING FURTHER.\n\nWARD"),What,*Date);
}
FString FS47SaroKnows::CheckText()
{
 return TEXT("LOMA TRUST COMPANY, ALBUQUERQUE\nCASHIER'S CHECK NO. 0002\n\nPAY TO: NIGHT OPERATOR, SARO\nFORTY AND NO/100 DOLLARS ($40.00)\nREMITTER: ACCOUNT 7 (ROUTING)\nMEMO: SERVICES, NIGHT FILE\n\n")
  TEXT("A slip clipped to it, typed: \"No. 0001 to this payee, dated April 11, 1986, was never presented. It has been voided.\"\n\nNo letter. Cashed, it is forty dollars. Kept, it is a record of who paid.");
}
const TCHAR* FS47SaroKnows::ThreadTitle(EClue C)
{
 switch(C)
 {
  case EClue::Meridian:return TEXT("Loose thread: MERIDIAN / ROUTING 7");
  case EClue::Contract:return TEXT("Loose thread: a contract with no address");
  case EClue::Number:return TEXT("Loose thread: the number on the back");
  case EClue::WardAhead:return S47Manus1(TEXT("Loose thread: \"Noted here already\""),TEXT("Loose thread: Ward already knew")); // MANUS-20261129: the telex's words, not the conclusion
  case EClue::Redacted:return TEXT("Loose thread: April's file, blacked out");
  case EClue::NoCar:return TEXT("Loose thread: a car at the gate");
  case EClue::Payment:return TEXT("Loose thread: forty dollars from Account 7");
  case EClue::Codeword:return TEXT("Loose thread: CANDLEWOOD again");
  default:return TEXT("Loose thread");
 }
}
// LOOP-R5A-20261117 (paper test: the notebook notes facts, it does not ask the questions): no thread ends on a question
FString FS47SaroKnows::ThreadText(EClue C,bool bNight)
{
 switch(C)
 {
  case EClue::Meridian:return TEXT("Telex copy line: MERIDIAN / ROUTING 7. Not from Ward. A copy of my night file kept there, the original to District as usual. Not to be addressed through District.");
  case EClue::Contract:return TEXT("Carbon of a services agreement, in the post, no sender. Contractor: MERIDIAN SYSTEMS GROUP, no address. Access to our records, tapes and originals at any hour, without notice to me. Schedule B: CANDLEWOOD. On the back: OFFICE 505 835-2260, crossed through in pen.");
  case EClue::Number:return NumberThread(bNight?1:0,0);
  case EClue::WardAhead:return TEXT("Telex from Ward's office about a night I have not sent her. Not in a night file, not in a report. \"Noted here already.\"");
  case EClue::Redacted:return S47Manus1On()?TEXT("April's night file in records, copy 2, the copy for ROUTING 7. The operator's name blacked out. CANDLEWOOD on the 7th. Originals collected on the 15th, signed for by somebody blacked out too."):TEXT("April's night file in records, copy 2. Copy 2 goes to ROUTING 7. The operator's name blacked out. CANDLEWOOD on the 7th. Originals collected on the 15th, signed for by somebody blacked out too.");
  case EClue::NoCar:return TEXT("A car at the gate in the middle of the night, lights off, engine running. No plate that I could see. Gone down the service road, still dark. A soft thud by the road after it.");
  case EClue::Payment:return TEXT("Cashier's check No. 0002, Loma Trust Company, forty dollars to the night operator. Remitter: Account 7 (Routing). Memo: services, night file. Clipped slip: No. 0001 to this payee, dated April 11, never presented, voided.");
  case EClue::Codeword:return TEXT("Ledger classifieds, PERSONAL: CANDLEWOOD. \"All accounts closed as of the first of the month. Nothing further to Caliche.\" Signed R.7.");
  default:return FString();
 }
}
TArray<FString> FS47SaroKnows::AllText()
{
 TArray<FString> Out={MeridianText(TEXT("MONDAY, APRIL 28, 1986")),ContractText(),CallText(true,false),CallText(false,false),CallText(true,true),FolderText(),FolderText(251.),PlottedToast(251.),MissToast(230.),PlotRow(),CodewordThought(),AheadText(TEXT("MONDAY, APRIL 28, 1986")),
  AheadText(TEXT("MONDAY, APRIL 28, 1986"),TEXT("landing_seen_d3")),AheadText(TEXT("MONDAY, APRIL 28, 1986"),TEXT("road_tracks_d3")),AheadText(TEXT("MONDAY, APRIL 28, 1986"),TEXT("horizon_figure_d3")),AheadText(TEXT("MONDAY, APRIL 28, 1986"),TEXT("figure_near_d3")),AheadText(TEXT("MONDAY, APRIL 28, 1986"),TEXT("big_night")),
  GateText(TEXT("THURSDAY, MAY 1, 1986")),GateThread(),MineText(71.),MineThread(71.),MineReportLine(71.),CheckText(),AdHead(),AdBody(),PresentedText(TEXT("MONDAY, APRIL 28, 1986")),CheckAdHead(),CheckAdBody(),CashedLine(),KeptLine()};
 for(int32 I=0;I<S47SaroKnowsLocal::NClue;++I){Out.Add(ThreadTitle(EClue(I)));Out.Add(ThreadText(EClue(I),true));Out.Add(ThreadText(EClue(I),false));}
 for(const ECall C:{ECall::Tone,ECall::April,ECall::Breath,ECall::Second,ECall::NoAnswer,ECall::Dead})for(const int32 Ch:{1,2})Out.Add(CallWords(C,Ch));
 for(int32 Calls=0;Calls<=3;++Calls)for(const int32 Ch:{1,2})Out.Add(NumberThread(Calls,Ch));
 Out.Append(CallPlanText()); // NUMBER-CALL-20261117: the call's captions and the papers of a call hung up early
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
 TArray<FString> Order;TArray<int32> Days;FState St;bool bOnce=true;int32 GateAt=0;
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
  if(GateDue(St,In)){St.GateDay=Day;GateAt=Day;} // LOOP-R5A-20261117: what the car left, the morning after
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
  // LOOP-R5A-20261117 (paper test: «aldri mer enn 2 døgn uten nytt spor mellom dag 2 og 9»)
  TArray<int32> Any=Days;if(GateAt>0)Any.Add(GateAt);
  const bool bRule=!SpreadOk({2,3,4,8},2,9)&&SpreadOk({2,4,6,8,9},2,9)&&!SpreadOk({2,3,4,5,9},2,9);
  Check(bRule&&GateAt>0&&SpreadOk(Any,2,9),FString::Printf(TEXT("LOOP-R5A: from day 2 to 9 never more than two days without a new trace (days %s)"),*FString::JoinBy(Any,TEXT(" "),[](int32 D){return FString::FromInt(D);})));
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
 // LOOP-R2-SARO-OUT-20261116; LOOP-R5A-20261117: the last line shows its figure only after the code word; nothing is circled until the
 // player plots it from the station: a wrong bearing circles nothing, the file's (within 5) circles once, and the plot survives a save
 {
  FState A;A.Fired.Add(TEXT("redacted"),4);A.Met.Add(TEXT("redacted"),4);
  const bool bBefore=!BearingDue(A)&&!PlotDue(A);
  A.Fired.Add(TEXT("codeword"),9);A.Met.Add(TEXT("codeword"),9);
  const bool bDue=BearingDue(A)&&!PlotDue(A);
  A.BearingSeen=9;
  FS47Places P(nullptr);const FS47Places::FDef* Mine=FS47Places::Def(BearingPlace);
  const double MX=Mine?Mine->X:0,MZ=Mine?Mine->Z:0,Now=8*86400.+22*3600.;
  double Sx=0,Sz=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,Sx,Sz);
  const double FileAz=FS47Places::Whole(FS47Places::AzimuthOf(Sx,Sz,MX,MZ));
  FState Unplotted=A;
  const bool bNone=PlotDue(Unplotted)&&Unplotted.BearingDay==0&&P.Bearings().IsEmpty()&&!P.HasNote(FS47Places::NoteFile);
  const bool bWrong=!PlotOn(A,&P,FileAz+20,FileAz,MX,MZ,Now,9)&&!PlotOn(A,&P,FileAz-6,FileAz,MX,MZ,Now,9)&&A.BearingDay==0&&P.Bearings().IsEmpty();
  const bool bRight=Mine&&PlotOn(A,&P,FileAz+4,FileAz,MX,MZ,Now,9)&&A.BearingDay==9&&P.Bearings().Num()==1&&P.HasNote(FS47Places::NoteFile);
  const bool bPlotOnce=!PlotOn(A,&P,FileAz,FileAz,MX,MZ,Now+60,9)&&!PlotOn(A,&P,FileAz,FileAz,MX,MZ,Now+86400,10)&&P.Bearings().Num()==1&&!PlotDue(A);
  const FState B=LoadState(S47J::Read(S47J::Write(SaveState(A))));
  const FState NotYet=LoadState(S47J::Read(S47J::Write(SaveState(Unplotted))));
  FState Older=A;const S47J::FObj OlderO=SaveState(Older);OlderO->RemoveField(TEXT("bearingSeen"));const FState OlderBack=LoadState(OlderO);
  FState Old=A;Old.BearingDay=0;Old.BearingSeen=0;const S47J::FObj OldO=SaveState(Old);
  Check(bBefore&&bDue&&bNone&&bWrong&&bRight&&bPlotOnce,TEXT("LOOP-R5A: April's figure circles nothing by itself; a wrong bearing plotted circles nothing; the file's, within 5, circles once"));
  Check(B.BearingDay==9&&B.BearingSeen==9&&!PlotDue(B)&&NotYet.BearingSeen==9&&NotYet.BearingDay==0&&PlotDue(NotYet)&&OlderBack.BearingSeen==9&&!PlotDue(OlderBack)
   &&!OldO->HasField(TEXT("bearing"))&&!OldO->HasField(TEXT("bearingSeen"))&&BearingDue(LoadState(OldO))&&FString(PlotRow()).Contains(TEXT("TRACKING (right PC) can plot one from the station."))&&FolderText(251.).Contains(TEXT("PLOT FROM STN"))&&!FolderText().Contains(TEXT("PLOT FROM STN"))&&FString(AdBody()).Contains(TEXT("04/13")),
   TEXT("LOOP-R5A: the plot and the unplotted figure survive a Continue; a save from before with its circle counts as plotted, one with none may still read it"));
  const bool bText=FolderText().Contains(TEXT("(the whole entry is blacked out)"))&&!FolderText(251.).Contains(TEXT("whole entry"))&&FolderText(251.).Contains(TEXT("BEARING 251"))
   &&FolderText(147.).Contains(TEXT("BEARING 148"))&&FolderText(251.).Contains(TEXT("CANDLEWOOD"))&&!FolderText(251.).Contains(TEXT("mine"),ESearchCase::IgnoreCase)&&!FString(CodewordThought()).Contains(TEXT("April"))&&!FString(CodewordThought()).Contains(TEXT("blacked"));
  Check(bText,TEXT("the file never says what the bearing was of, and the code word's thought makes no link for the player"));
  {bool bReach=true;for(int32 From=0;From<360&&bReach;From+=7)for(int32 To=0;To<360;++To)if(PlotPresses(From,To)<0||PlotPresses(From,To)>16){bReach=false;break;}
   Check(bReach&&PlotPresses(0,359)==1&&PlotPresses(10,10)==0,TEXT("LOOP-R5A: any bearing 0-359 can be dialled exactly from any start with the 45, 5 and 1 buttons"));}
  Check(Mine&&BearingSpread<=12&&BearingLive>=86400.&&PlotTolerance<=5,TEXT("the bearing points at the Esperanza mine, a narrow circle that stays a while"));
  // LOOP-R5A-20261117: at the mine once plotted, the pencil on the boards: once, counts one known, survives a save
  FState G=B;const bool bNotAway=!MineDue(G,false);const bool bNotUnplotted=!MineDue(NotYet,true);
  const bool bFind=MineDue(G,true);G.MineDay=10;
  const FState GB=LoadState(S47J::Read(S47J::Write(SaveState(G))));
  Check(bNotAway&&bNotUnplotted&&bFind&&!MineDue(G,true)&&GB.MineDay==10&&KnownBonus(GB)==1&&KnownBonus(B)==0&&MineText(71.).Contains(TEXT("BACK-BEARING TO STN 071"))&&MineReportLine(71.).Contains(TEXT("071")),
   TEXT("LOOP-R5A: at the mine after the plotted bearing, a find in the survey tags' hand (once, one more known, a line in the mine's report)"));
 }
 // LOOP-R5A-20261117: the number has three answers over the nights, one a night; by day only the tone; dead after the third
 {
  using EC=ECall;
  bool bCalls=CallOutcome(false,0,0,3,0)==EC::Tone&&CallOutcome(false,1,3,4,0)==EC::Tone&&CallOutcome(false,2,4,8,2)==EC::Tone;
  bCalls&=CallOutcome(true,0,0,3,0)==EC::April&&CallOutcome(true,1,3,3,0)==EC::NoAnswer&&CallOutcome(true,1,3,4,0)==EC::Breath;
  bCalls&=CallOutcome(true,2,4,5,0)==EC::NoAnswer&&CallOutcome(true,2,4,4,1)==EC::NoAnswer&&CallOutcome(true,2,4,8,1)==EC::Second&&CallOutcome(true,3,8,9,1)==EC::Dead&&CallOutcome(false,3,8,9,1)==EC::Dead;
  const bool bWords=CallWords(EC::April,0).Contains(TEXT("called in April"))&&CallWords(EC::Breath,0).Contains(TEXT("line breaks"))&&CallWords(EC::Second,1).Contains(TEXT("Thank you for the file."))
   &&CallWords(EC::Second,2).Contains(TEXT("keep the check"))&&CallWords(EC::Second,1)!=CallWords(EC::Second,2)&&CallWords(EC::Dead,0).Contains(TEXT("not in service"));
  FState C;C.Fired.Add(TEXT("contract"),3);C.Met.Add(TEXT("contract"),3);C.Fired.Add(TEXT("number"),4);C.Met.Add(TEXT("number"),4);C.Calls=2;C.CallDay=6;
  const FState CB=LoadState(S47J::Read(S47J::Write(SaveState(C))));
  const S47J::FObj OldO=SaveState(C);OldO->RemoveField(TEXT("calls"));OldO->RemoveField(TEXT("callDay"));const FState Old=LoadState(OldO);
  Check(bCalls&&bWords&&CB.Calls==2&&CB.CallDay==6&&Old.Calls==1&&Old.CallDay==4&&NumberThread(3,2).Contains(TEXT("keep the check"))&&NumberThread(2,0).Contains(TEXT("breathing")),
   TEXT("LOOP-R5A: the number: the voice about April, another night breathing and the line broken, after the check a second voice by the choice, then dead; by day the tone; kept over a save"));
 }
 // LOOP-R5A-20261117: the thud at the gate: the morning after the car, an envelope in the box, once
 {
  FState V;V.Fired.Add(TEXT("nocar"),5);V.Met.Add(TEXT("nocar"),5);
  FIn Night;Night.Day=5;Night.Hour=1.5;FIn Morning=Night;Morning.Hour=7;FIn Next;Next.Day=6;Next.Hour=2;
  const bool bWhen=!GateDue(V,Night)&&GateDue(V,Morning)&&GateDue(V,Next)&&!GateDue(FState(),Morning);
  V.GateDay=5;const bool bGateOnce=!GateDue(V,Morning);V.GateMet=6;
  const FState VB=LoadState(S47J::Read(S47J::Write(SaveState(V))));
  const FState Before=LoadState(S47J::Read(S47J::Write(SaveState(FState()))));
  Check(bWhen&&bGateOnce&&VB.GateDay==5&&VB.GateMet==6&&Before.GateDay==0&&GateText(TEXT("X")).Contains(TEXT("It is you."))&&FString(GateThread()).Contains(TEXT("box at the road")),
   TEXT("LOOP-R5A: what the car left at the gate is in the box the morning after, once; taken out, a loose thread; kept over a save"));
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
  // LOOP-R5A-20261117 (paper test: the notebook notes facts, it does not ask): no question mark in a notebook line
  TArray<FString> Note;for(int32 I=0;I<N;++I){Note.Add(ThreadText(EClue(I),true));Note.Add(ThreadText(EClue(I),false));}
  for(int32 Calls=0;Calls<=3;++Calls)for(const int32 Ch:{1,2})Note.Add(NumberThread(Calls,Ch));
  Note.Add(GateThread());Note.Add(MineThread(71.));Note.Add(CodewordThought());
  {FState All;for(int32 I=0;I<N;++I){All.Fired.Add(IdOf(EClue(I)),2);All.Met.Add(IdOf(EClue(I)),3);}Note.Add(CountText(All));Note.Add(CountText(FState()));}
  bool bAsk=true;FString Asks;for(const FString& L:Note)if(L.Contains(TEXT("?"))){bAsk=false;Asks=L.Left(40);}
  Check(bAsk&&FString(ThreadText(EClue::Meridian)).StartsWith(TEXT("Telex copy line: MERIDIAN / ROUTING 7.")),Asks.IsEmpty()?FString(TEXT("LOOP-R5A: every notebook line notes a fact and asks nothing")):TEXT("LOOP-R5A: a question in the notebook: ")+Asks);
 }
 // LOOP-R11A-20261117: weeks three and four. Rounds on nights 18 and 24 (3 and 4), nothing sent to Ward, every hour of days 1 to 30
 // looked at as Step does: her office notes the big night once, after day 16, the day after its night, in her hours, never twice;
 // a sent night, a round before the third, or no MERIDIAN yet, never; and the note survives a Continue.
 {
  FState Ag;Ag.Fired.Add(TEXT("meridian"),2);Ag.Met.Add(TEXT("meridian"),3);Ag.Fired.Add(TEXT("wardahead"),5);Ag.Met.Add(TEXT("wardahead"),5);
  int32 Count=0,At=0,Twice=0;
  for(int32 Day=1;Day<=30;++Day)for(int32 Hour=0;Hour<24;++Hour)
  {
   FIn In;In.Day=Day;In.Hour=Hour;In.bWardHours=FS47Predecessor::WardHours(Day*86400.+Hour*3600.);
   // Round 2's days after from 12, round 3's (the third) from 18 to 21, round 4's from 24 to 27
   if(Day>=12&&Day<=15){In.BigRound=1;In.BigNight=12;}else if(Day>=18&&Day<=21){In.BigRound=2;In.BigNight=18;}else if(Day>=24&&Day<=27){In.BigRound=3;In.BigNight=24;}
   if(!AheadAgainDue(Ag,In))continue;
   if(Hour<8||Hour>=21||Day<=AheadAgainAfter||Day<=In.BigNight)++Twice;
   ++Count;At=Day;Ag.AheadRound=In.BigRound+1;
  }
  FIn Sent;Sent.Day=19;Sent.BigRound=2;Sent.BigNight=18;Sent.bWardHours=true;Sent.bBigSent=true;
  FIn Early=Sent;Early.bBigSent=false;Early.BigRound=1;Early.Day=17;Early.BigNight=16;
  FIn Open=Sent;Open.bBigSent=false;
  FState NoMeridian;FState Fresh=Ag;Fresh.AheadRound=0;
  const FState Back=LoadState(S47J::Read(S47J::Write(SaveState(Ag))));
  Check(Count==1&&At==19&&Twice==0&&Ag.AheadRound==3&&!AheadAgainDue(Fresh,Sent)&&!AheadAgainDue(Fresh,Early)&&AheadAgainDue(Fresh,Open)&&!AheadAgainDue(NoMeridian,Open)&&Back.AheadRound==3&&!AheadAgainDue(Back,Open)
   &&!SaveState(Fresh)->HasField(TEXT("aheadRound"))&&AheadText(TEXT("X"),TEXT("big_night")).Contains(TEXT("THE ARRAY TURNING BY ITSELF ON REMOTE")),
   FString::Printf(TEXT("LOOP-R11A: Ward's office notes the third or fourth big night once before it is sent (day %d, %d times), never twice, never at night, kept over a save"),At,Count));
  // The telex full: nothing goes, nothing is marked, so the rest of the day's traces are not held up; with room, it goes once.
  FS47FreeformSession Full(nullptr);Full.Begin(nullptr);
  for(int32 I=0;I<FS47FreeformSession::MostTelex;++I)Full.QueueTelex(FString::Printf(TEXT("telex-fill-%d"),I),TEXT("Fill"),TEXT("TELEX"),TEXT("PAGE"));
  FState Wait=Fresh;const FState WasWait=Wait;
  const bool bHeld=!AheadAgainTo(Full,Wait,Open,TEXT("X"))&&Wait.AheadRound==0&&Wait.Fired.OrderIndependentCompareEqual(WasWait.Fired)&&AheadAgainDue(Wait,Open);
  FS47FreeformSession Room(nullptr);Room.Begin(nullptr);
  FState Go=Fresh;FState None;None.Fired.Add(TEXT("meridian"),2);None.Met.Add(TEXT("meridian"),3);
  const bool bGoes=AheadAgainTo(Room,Go,Open,TEXT("X"))&&Go.AheadRound==3&&!AheadAgainDue(Go,Open)&&Room.OnTelex(S47SaroKnowsLocal::AheadAgainDoc)
   &&AheadAgainTo(Room,None,Open,TEXT("X"))&&Fired(None,EClue::WardAhead)&&None.WardNight==18&&Room.OnTelex(S47SaroKnowsLocal::AheadDoc);
  Check(bHeld&&bGoes,TEXT("LOOP-R11A: with the telex full the note waits and marks nothing; with room it goes once (as the first note, when that never came)"));
  Full.Stop();Room.Stop();
 }
 bAll&=CallPlanSelfTest(Lines); // NUMBER-CALL-20261117: the call's beats in order, its length, a hang-up's paper
 return bAll;
}
