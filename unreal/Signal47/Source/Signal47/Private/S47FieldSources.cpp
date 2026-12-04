#include "S47FieldSources.h"
#include "S47Freeform.h" // (the self-test: the cause the game uses, FS47FreeformSession::PulseCauseRule)
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CvTellsOwed(TEXT("s47.save.TellsOwed"),1,TEXT("N-26: the town's trust (and Dr. Ward's standing) that rose from field work and has not been felt yet is saved and comes back after Continue. 1 on, 0 as before (lost on a save). Read live."));
bool FS47FieldSources::TellsKept(){return CvTellsOwed.GetValueOnAnyThread()!=0;}

// FIELD-SOURCES-20261114 trinn 1: the register, its save and its pure tests. See S47FieldSources.h. Trinn 2: the extra pulse's causes.

const TCHAR* FS47FieldSources::CauseName(ECause C)
{
 switch(C){case ECause::Equipment:return TEXT("equipment");case ECause::Transmitter:return TEXT("transmitter");case ECause::Unknown:return TEXT("unknown");default:return TEXT("");}
}
FS47FieldSources::ECause FS47FieldSources::CauseOf(const FString& Name)
{
 for(const ECause C:{ECause::Equipment,ECause::Transmitter,ECause::Unknown})if(Name.Equals(CauseName(C),ESearchCase::IgnoreCase))return C;
 return ECause::None;
}
namespace S47CauseBag
{
 using ECause=FS47FieldSources::ECause;
 constexpr int32 N=FS47FieldSources::BagNights;
 // explicit integer mixing (no hash implementation dependency): the same seed, week and try, the same order, in any Continue
 uint32 Mix(int32 Seed,int32 Wk,int32 Try,int32 K)
 {
  uint32 V=uint32(Seed)*0x9E3779B1u^(uint32(Wk)*0x7FEB352Du+uint32(Try)*0x27D4EB2Fu+uint32(K)+0x50554c53u)*0x85EBCA77u;
  V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;V^=V>>16;return V;
 }
 // LOOP-R2-BAG-20261116: a week's order is good when no cause comes three nights running (counting the last two of the week before),
 // and in the first week the first night is the transmitter's, the station's cable not before night 3, and the unknown by night 4.
 bool Good(const ECause (&W)[N],int32 Wk,ECause Two,ECause One)
 {
  ECause P2=Two,P1=One;
  for(int32 I=0;I<N;++I){if(W[I]==P1&&W[I]==P2)return false;P2=P1;P1=W[I];}
  if(Wk>0)return true;
  bool bUnknown=false;for(int32 I=0;I<FS47FieldSources::UnknownBy;++I)bUnknown|=W[I]==ECause::Unknown;
  return W[0]==ECause::Transmitter&&W[1]!=ECause::Equipment&&bUnknown;
 }
 void Week(int32 Seed,int32 Wk,ECause Two,ECause One,ECause (&Out)[N])
 {
  static const ECause Sack[N]={ECause::Transmitter,ECause::Transmitter,ECause::Equipment,ECause::Unknown,ECause::Transmitter,ECause::Unknown,ECause::Equipment};
  // LOOP-R4A-20261117 (critic, round 4: the middle weeks go flat): from week 2 one of the transmitters is an unknown instead
  // (FS47FieldSources::SackUnknowns); Dr. Ward's Monday note of week 2 says so
  for(int32 Try=0;Try<64;++Try)
  {
   for(int32 I=0;I<N;++I)Out[I]=Sack[I];
   if(Wk>0)Out[0]=ECause::Unknown;
   for(int32 I=N-1;I>0;--I)Swap(Out[I],Out[int32(Mix(Seed,Wk,Try,I)%uint32(I+1))]); // Fisher-Yates
   if(Good(Out,Wk,Two,One))return;
  }
  // (hardly ever reached: the first rotation of a fixed good order that fits the week before)
  static const ECause Fixed[N]={ECause::Transmitter,ECause::Unknown,ECause::Equipment,ECause::Transmitter,ECause::Unknown,ECause::Equipment,ECause::Transmitter};
  static const ECause FixedLate[N]={ECause::Unknown,ECause::Transmitter,ECause::Equipment,ECause::Unknown,ECause::Transmitter,ECause::Equipment,ECause::Unknown};
  for(int32 R=0;R<N;++R)
  {
   for(int32 I=0;I<N;++I)Out[I]=(Wk>0?FixedLate:Fixed)[(I+R)%N];
   if(Good(Out,Wk,Two,One))return;
  }
 }
}
FS47FieldSources::ECause FS47FieldSources::DrawCause(int32 Seed,int32 Night)
{
 // LOOP-R2-BAG-20261116 (critic, round 2: «DrawCause trekker uavhengig hver natt»): a seeded sack a week, three transmitters, two of the
 // station's cable and two unknowns, shuffled under rules (S47CauseBag::Good). Each week's order follows from the one before, so the
 // same seed and night give the same cause in any Continue; nothing is saved.
 using namespace S47CauseBag;
 const int32 Idx=FMath::Clamp(Night,1,100000)-1,Last=Idx/N;
 ECause W[N];ECause Two=ECause::None,One=ECause::None;
 for(int32 Wk=0;Wk<=Last;++Wk){Week(Seed,Wk,Two,One,W);Two=W[N-2];One=W[N-1];}
 return W[Idx%N];
}
FS47FieldSources::ECause FS47FieldSources::ParseForced(const TCHAR* CommandLine)
{
 FString Word;
 if(!CommandLine||!FParse::Value(CommandLine,TEXT("S47PulseCause="),Word))return ECause::None;
 return CauseOf(Word.TrimStartAndEnd());
}
FS47FieldSources::ECause FS47FieldSources::ForcedCause()
{
#if !UE_BUILD_SHIPPING
 return ParseForced(FCommandLine::Get()); // a developer's and a playtest's flag (the Development package has it)
#else
 return ECause::None;
#endif
}
bool FS47FieldSources::Stands(const FSource& S,int32 Night)
{
 return S.Kind==PulseKind&&Local(CauseOf(S.Cause))&&S.Settled<0&&Night>=S.Night&&Night<=S.Night+StandNights;
}
bool FS47FieldSources::SetCause(const FString& Id,ECause C)
{
 FSource* S=FindMut(Id);if(!S||C==ECause::None)return false;
 S->Cause=CauseName(C);return true;
}
bool FS47FieldSources::SetSignature(const FString& Id,const FString& Sig)
{
 FSource* S=FindMut(Id);if(!S)return false;
 S->Signature=Sig.Left(64);return true;
}
bool FS47FieldSources::Settle(const FString& Id,double At)
{
 FSource* S=FindMut(Id);if(!S||S->Settled>=0)return false;
 S->Settled=FMath::IsFinite(At)&&At>=0?At:0;return true;
}
bool FS47FieldSources::Pointed(const FString& Id) const
{
 const FSource* S=Find(Id);
 return S&&S->Links.ContainsByPredicate([](const FLink& L){return L.What==TEXT("bearing");});
}
bool FS47FieldSources::Looked(const FSource& S)
{
 return S.Links.ContainsByPredicate([](const FLink& L){return L.What==TEXT("photo")||L.What==TEXT("observation")||L.What==TEXT("trace");});
}
bool FS47FieldSources::HoldsFieldWork(const FSource& S,int32 Night,double Metres,bool bAway)
{
 if(S.Night!=Night||S.Settled>=0||CauseOf(S.Cause)==ECause::Equipment||!FMath::IsFinite(Metres)||Metres<0)return false;
 if(Metres<=HoldAtM)return true;
 const bool bPointed=S.Links.ContainsByPredicate([](const FLink& L){return L.What==TEXT("bearing");});
 return bPointed&&bAway&&Metres<=HoldWayM&&!Looked(S);
}

bool FS47FieldSources::LinkKind(const FString& What)
{
 static const TCHAR* const Kinds[]={TEXT("signal"),TEXT("light"),TEXT("witness"),TEXT("trace"),TEXT("body"),TEXT("bearing"),TEXT("photo"),TEXT("observation")};
 for(const TCHAR* K:Kinds)if(What==K)return true;
 return false;
}
FString FS47FieldSources::Ensure(int32 Night,const FString& Kind,const FString& Place,double X,double Z,double From,double Until,bool* bOutNew)
{
 if(bOutNew)*bOutNew=false;
 if(Night<=0||Night>=100000||Kind.IsEmpty())return FString();
 if(const FSource* Had=FindFor(Night,Kind.Left(32)))return Had->Id;
 // Full: the oldest night goes whole (a month holds far fewer than MaxSources; this only bounds a broken save's growth), so that no
 // night is left with a gap a new id could fall into.
 if(List.Num()>=MaxSources)
 {
  int32 Oldest=List[0].Night;for(const FSource& Each:List)Oldest=FMath::Min(Oldest,Each.Night);
  List.RemoveAll([Oldest](const FSource& Each){return Each.Night==Oldest;});
 }
 // k: one past the night's highest, never one an earlier source of the night had
 int32 K=1;const FString Prefix=FString::Printf(TEXT("src.n%d."),Night);
 for(const FSource& Each:List)if(Each.Night==Night&&Each.Id.StartsWith(Prefix))K=FMath::Max(K,FCString::Atoi(*Each.Id.Mid(Prefix.Len()))+1);
 FSource S;S.Id=IdFor(Night,K);S.Night=Night;S.Kind=Kind.Left(32);S.Place=Place.Left(64);
 S.X=FMath::IsFinite(X)?X:0;S.Z=FMath::IsFinite(Z)?Z:0;
 S.From=FMath::IsFinite(From)&&From>=0?From:-1;S.Until=FMath::IsFinite(Until)&&Until>=0&&(S.From<0||Until>=S.From)?Until:-1;
 List.Add(S);
 if(bOutNew)*bOutNew=true;
 return S.Id;
}
const FS47FieldSources::FSource* FS47FieldSources::Find(const FString& Id) const
{
 return Id.IsEmpty()?nullptr:List.FindByPredicate([&Id](const FSource& S){return S.Id==Id;});
}
const FS47FieldSources::FSource* FS47FieldSources::FindFor(int32 Night,const FString& Kind) const
{
 return List.FindByPredicate([Night,&Kind](const FSource& S){return S.Night==Night&&S.Kind==Kind;});
}
FString FS47FieldSources::Near(int32 Night,double X,double Z,double Reach) const
{
 if(!FMath::IsFinite(X)||!FMath::IsFinite(Z))return FString();
 const FSource* Best=nullptr;double BestD=Reach;
 for(const FSource& S:List)
 {
  if(S.Night!=Night||CauseOf(S.Cause)==ECause::Equipment)continue;
  const double D=FVector2D::Distance(FVector2D(S.X,S.Z),FVector2D(X,Z));
  if(D<=BestD){BestD=D;Best=&S;}
 }
 return Best?Best->Id:FString();
}
bool FS47FieldSources::Link(const FString& Id,const FString& What,const FString& Ref,double At,bool bRealised)
{
 FSource* S=FindMut(Id);
 if(!S||!LinkKind(What)||Ref.IsEmpty())return false;
 const FString R=Ref.Left(160);
 if(S->Links.ContainsByPredicate([&What,&R](const FLink& L){return L.What==What&&L.Ref==R;}))return true;
 if(S->Links.Num()>=MaxLinks)return false;
 FLink L;L.What=What;L.Ref=R;L.At=FMath::IsFinite(At)?At:-1;L.bRealised=bRealised;
 S->Links.Add(L);
 return true;
}
S47J::FObj FS47FieldSources::Save() const
{
 const bool bTells=TellsKept()&&Tells.Trust>=0&&(Tells.bTrustOwed||Tells.bWardOwed);
 if(List.IsEmpty()&&Cases.IsEmpty()&&!bTells)return S47J::FObj();
 auto O=S47J::New();
 if(bTells)
 {
  auto T=S47J::New();S47J::Set(T,TEXT("t"),Tells.Trust);S47J::Set(T,TEXT("w"),Tells.Ward);S47J::Set(T,TEXT("turn"),Tells.Turn);
  S47J::Set(T,TEXT("to"),Tells.bTrustOwed);S47J::Set(T,TEXT("wo"),Tells.bWardOwed);
  S47J::Set(O,TEXT("tells"),T);
 }
 TArray<TSharedPtr<FJsonValue>> Out;
 for(const FSource& S:List)
 {
  auto X=S47J::New();
  S47J::Set(X,TEXT("id"),S.Id);S47J::Set(X,TEXT("night"),S.Night);S47J::Set(X,TEXT("kind"),S.Kind);S47J::Set(X,TEXT("place"),S.Place);
  S47J::Set(X,TEXT("x"),FMath::RoundToDouble(S.X*10)/10);S47J::Set(X,TEXT("z"),FMath::RoundToDouble(S.Z*10)/10);
  if(S.From>=0)S47J::Set(X,TEXT("from"),S.From);
  if(S.Until>=0)S47J::Set(X,TEXT("until"),S.Until);
  if(!S.Cause.IsEmpty())S47J::Set(X,TEXT("cause"),S.Cause);
  if(!S.Signature.IsEmpty())S47J::Set(X,TEXT("sig"),S.Signature);
  if(S.Settled>=0)S47J::Set(X,TEXT("settled"),S.Settled); // trinn 2 (optional)
  if(!S.Links.IsEmpty())
  {
   TArray<TSharedPtr<FJsonValue>> Ls;
   for(const FLink& L:S.Links)
   {
    auto Y=S47J::New();S47J::Set(Y,TEXT("w"),L.What);S47J::Set(Y,TEXT("r"),L.Ref);S47J::Set(Y,TEXT("at"),L.At);
    if(L.bRealised)S47J::Set(Y,TEXT("ok"),true);
    Ls.Add(MakeShared<FJsonValueObject>(Y));
   }
   X->SetArrayField(TEXT("links"),Ls);
  }
  if(!S.Out.IsEmpty())
  {
   // FELT-0212 slice D (optional): what it came to and its one consequence
   auto Y=S47J::New();S47J::Set(Y,TEXT("o"),S.Out);
   if(!S.Cq.IsEmpty())S47J::Set(Y,TEXT("c"),S.Cq);
   if(S.CqState>0)S47J::Set(Y,TEXT("s"),S.CqState);
   if(S.CqAt>=0)S47J::Set(Y,TEXT("at"),S.CqAt);
   S47J::Set(X,TEXT("out"),Y);
  }
  Out.Add(MakeShared<FJsonValueObject>(X));
 }
 if(!Out.IsEmpty())O->SetArrayField(TEXT("list"),Out);
 if(!Cases.IsEmpty())
 {
  TArray<TSharedPtr<FJsonValue>> Cs;
  for(const FCaseOut& C:Cases)
  {
   auto X=S47J::New();S47J::Set(X,TEXT("k"),C.Key);S47J::Set(X,TEXT("n"),C.Night);S47J::Set(X,TEXT("o"),C.Outcome);
   if(!C.Place.IsEmpty())S47J::Set(X,TEXT("p"),C.Place);
   if(!C.Cq.IsEmpty())S47J::Set(X,TEXT("c"),C.Cq);
   S47J::Set(X,TEXT("s"),C.CqState);
   if(C.CqAt>=0)S47J::Set(X,TEXT("at"),C.CqAt);
   Cs.Add(MakeShared<FJsonValueObject>(X));
  }
  O->SetArrayField(TEXT("cases"),Cs);
 }
 return O;
}
bool FS47FieldSources::AddCaseOut(const FCaseOut& In)
{
 if(In.Key.IsEmpty()||In.Key.Len()>16||In.Night<=0||In.Night>=100000||In.Outcome<1||In.Outcome>5)return false;
 const FString Id=In.Id();
 if(Cases.ContainsByPredicate([&Id](const FCaseOut& C){return C.Id()==Id;}))return false;
 if(Cases.Num()>=MaxCaseOuts)Cases.RemoveAt(0);
 FCaseOut C=In;C.Place=C.Place.Left(64);C.Cq=C.Cq.Left(16);C.CqState=FMath::Clamp(C.CqState,0,3);C.CqAt=FMath::IsFinite(C.CqAt)&&C.CqAt>=0?C.CqAt:-1;
 Cases.Add(C);
 return true;
}
void FS47FieldSources::Begin(const S47J::FObj& Saved)
{
 List.Reset();Cases.Reset();Tells=FTells();bTellsBound=false;
 if(!Saved.IsValid())return;
 if(TellsKept())if(const S47J::FObj T=S47J::Obj(Saved,TEXT("tells")))
 {
  // N-26 (optional)
  FTells K;K.Trust=FMath::Clamp(S47J::Int(T,TEXT("t"),-1),-1,1000);K.Ward=FMath::Clamp(S47J::Int(T,TEXT("w"),-1),-1,1000);K.Turn=FMath::Clamp(S47J::Int(T,TEXT("turn")),0,1000);
  K.bTrustOwed=S47J::Bool(T,TEXT("to"));K.bWardOwed=S47J::Bool(T,TEXT("wo"));
  if(K.Trust>=0&&(K.bTrustOwed||K.bWardOwed))Tells=K;
 }
 for(const auto& V:S47J::Arr(Saved,TEXT("cases")))
 {
  // FELT-0212 slice D (optional): the week cases' ways out and their world changes
  if(!V||V->Type!=EJson::Object)continue;
  const auto O=V->AsObject();
  FCaseOut C;C.Key=S47J::Str(O,TEXT("k"));C.Night=S47J::Int(O,TEXT("n"));C.Outcome=S47J::Int(O,TEXT("o"));C.Place=S47J::Str(O,TEXT("p"));
  C.Cq=S47J::Str(O,TEXT("c"));C.CqState=S47J::Int(O,TEXT("s"),1);C.CqAt=S47J::Num(O,TEXT("at"),-1);
  AddCaseOut(C);
 }
 for(const auto& V:S47J::Arr(Saved,TEXT("list")))
 {
  if(!V||V->Type!=EJson::Object||List.Num()>=MaxSources)continue;
  const auto O=V->AsObject();
  FSource S;S.Id=S47J::Str(O,TEXT("id"));S.Night=S47J::Int(O,TEXT("night"));S.Kind=S47J::Str(O,TEXT("kind")).Left(32);S.Place=S47J::Str(O,TEXT("place")).Left(64);
  // Only a well-formed id of its own night, once: "src.n<night>.<k>"
  if(S.Night<=0||S.Night>=100000||S.Kind.IsEmpty()||S.Id.Len()>MaxIdLen||!S.Id.StartsWith(FString::Printf(TEXT("src.n%d."),S.Night))||Find(S.Id)||FindFor(S.Night,S.Kind))continue;
  S.X=S47J::Num(O,TEXT("x"));S.Z=S47J::Num(O,TEXT("z"));if(!FMath::IsFinite(S.X)||!FMath::IsFinite(S.Z)){S.X=0;S.Z=0;}
  S.From=S47J::Num(O,TEXT("from"),-1);S.Until=S47J::Num(O,TEXT("until"),-1);
  if(!FMath::IsFinite(S.From)||S.From<0)S.From=-1;
  if(!FMath::IsFinite(S.Until)||S.Until<0||(S.From>=0&&S.Until<S.From))S.Until=-1;
  S.Cause=S47J::Str(O,TEXT("cause")).Left(32);S.Signature=S47J::Str(O,TEXT("sig")).Left(64);
  if(CauseOf(S.Cause)==ECause::None)S.Cause.Empty(); // trinn 2: only the three words
  S.Settled=S47J::Num(O,TEXT("settled"),-1);if(!FMath::IsFinite(S.Settled)||S.Settled<0)S.Settled=-1;
  for(const auto& LV:S47J::Arr(O,TEXT("links")))
  {
   if(!LV||LV->Type!=EJson::Object||S.Links.Num()>=MaxLinks)continue;
   const auto Lo=LV->AsObject();
   FLink L;L.What=S47J::Str(Lo,TEXT("w"));L.Ref=S47J::Str(Lo,TEXT("r")).Left(160);L.At=S47J::Num(Lo,TEXT("at"),-1);L.bRealised=S47J::Bool(Lo,TEXT("ok"));
   if(!FMath::IsFinite(L.At))L.At=-1;
   if(!LinkKind(L.What)||L.Ref.IsEmpty()||S.Links.ContainsByPredicate([&L](const FLink& H){return H.What==L.What&&H.Ref==L.Ref;}))continue;
   S.Links.Add(L);
  }
  if(const S47J::FObj Y=S47J::Obj(O,TEXT("out")))
  {
   // FELT-0212 slice D (optional)
   S.Out=S47J::Str(Y,TEXT("o")).Left(16);S.Cq=S47J::Str(Y,TEXT("c")).Left(16);
   S.CqState=FMath::Clamp(S47J::Int(Y,TEXT("s")),0,3);S.CqAt=S47J::Num(Y,TEXT("at"),-1);
   if(!FMath::IsFinite(S.CqAt)||S.CqAt<0)S.CqAt=-1;
  }
  List.Add(S);
 }
}

bool FS47FieldSources::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("FIELD-SOURCES: ")+Name);};
 const double From=(4-1)*86400.+26.2*3600.,Until=From+1.5*3600.;
 { // the id
  FS47FieldSources A,B;bool bNewA=false,bNewB=false,bAgain=true;
  const FString Ia=A.Ensure(4,TEXT("landing"),TEXT("wash_north"),812.5,-1440,From,Until,&bNewA);
  const FString Ib=B.Ensure(4,TEXT("landing"),TEXT("wash_north"),812.5,-1440,From,Until,&bNewB);
  const FString Again=A.Ensure(4,TEXT("landing"),TEXT("somewhere_else"),0,0,-1,-1,&bAgain);
  const FString Second=A.Ensure(4,TEXT("carcass"),TEXT("farm_east"),100,100);
  const FString Other=A.Ensure(5,TEXT("landing"),TEXT("wash_north"),812.5,-1440);
  Check(Ia==TEXT("src.n4.1")&&Ia==Ib&&bNewA&&bNewB&&Again==Ia&&!bAgain&&A.Find(Ia)->Place==TEXT("wash_north")&&A.Find(Ia)->X==812.5
   &&Second==TEXT("src.n4.2")&&Other==TEXT("src.n5.1")&&A.All().Num()==3,
   TEXT("the id is src.n<night>.<k>, the same for the same night and order of Ensure calls; Ensure finds a night's kind again and changes nothing about it"));
  Check(A.Ensure(0,TEXT("landing"),TEXT("x"),0,0).IsEmpty()&&A.Ensure(3,FString(),TEXT("x"),0,0).IsEmpty()&&A.All().Num()==3,TEXT("no source without a night or a kind"));
  Check(A.Near(4,850,-1400)==Ia&&A.Near(4,812.5+FS47FieldSources::NearM+5,-1440).IsEmpty()&&A.Near(6,812.5,-1440).IsEmpty()&&A.Near(4,110,90)==Second,
   TEXT("Near: the night's nearest within reach, nothing from another night or too far off"));
 }
 { // links, the save, an older save
  FS47FieldSources A;const FString Id=A.Ensure(4,TEXT("landing"),TEXT("wash_north"),812.5,-1440,From,Until);
  const bool bLinks=A.Link(Id,TEXT("signal"),TEXT("FF-D0004-J2"),From-600)&&A.Link(Id,TEXT("bearing"),TEXT("the dry wash"),From-300)&&A.Link(Id,TEXT("signal"),TEXT("FF-D0004-J2"),From)
   &&!A.Link(Id,TEXT("rumour"),TEXT("x"),0)&&!A.Link(TEXT("src.n9.1"),TEXT("photo"),TEXT("strange.scorch.n9"),0)&&!A.Link(Id,TEXT("photo"),FString(),0)&&A.Find(Id)->Links.Num()==2;
  Check(bLinks,TEXT("a link once a kind and ref; no unknown kind, no source that is not there, no empty ref"));
  FS47FieldSources Back;Back.Begin(S47J::Read(S47J::Write(A.Save())));
  const FSource* S=Back.Find(Id);
  Check(S&&Back.All().Num()==1&&S->Kind==TEXT("landing")&&S->Place==TEXT("wash_north")&&S->X==812.5&&S->Z==-1440&&FMath::IsNearlyEqual(S->From,From,.01)&&FMath::IsNearlyEqual(S->Until,Until,.01)
   &&S->Cause.IsEmpty()&&S->Links.Num()==2&&S->Links[0].What==TEXT("signal")&&S->Links[0].Ref==TEXT("FF-D0004-J2")&&S->Links[0].bRealised&&S->Links[1].What==TEXT("bearing")&&FMath::IsNearlyEqual(S->Links[1].At,From-300,.01),
   TEXT("Save then Begin keeps the sources and their links"));
  bool bNew=true;
  Check(Back.Ensure(4,TEXT("landing"),TEXT("elsewhere"),0,0,-1,-1,&bNew)==Id&&!bNew&&Back.Find(Id)->Place==TEXT("wash_north")&&Back.Ensure(4,TEXT("cattle_ring"),TEXT("farm"),0,0)==TEXT("src.n4.2"),
   TEXT("after a Continue Ensure finds the night's source again and draws nothing anew; the next one counts on"));
  FS47FieldSources Old;Old.Begin(S47J::FObj());FS47FieldSources Empty;
  Check(Old.IsEmpty()&&!Old.Save().IsValid()&&!Empty.Save().IsValid(),TEXT("an older save (no \"sources\") is an empty register, and an empty register writes nothing"));
  auto Bad=S47J::Read(S47J::Write(A.Save()));
  {
   auto L=S47J::Arr(Bad,TEXT("list"));auto Dup=S47J::Clone(L[0]->AsObject());auto Wrong=S47J::Clone(L[0]->AsObject());S47J::Set(Wrong,TEXT("id"),TEXT("src.n7.1"));
   L.Add(MakeShared<FJsonValueObject>(Dup));L.Add(MakeShared<FJsonValueObject>(Wrong));Bad->SetArrayField(TEXT("list"),L);
  }
  FS47FieldSources Read;Read.Begin(Bad);
  Check(Read.All().Num()==1,TEXT("a source twice, or with an id of another night, is not read"));
 }
 { // ids are never reused: k one past the night's highest, a full register drops its oldest night whole
  FS47FieldSources Gap;
  {
   auto O=S47J::New();TArray<TSharedPtr<FJsonValue>> L;
   auto Two=S47J::New();S47J::Set(Two,TEXT("id"),TEXT("src.n4.2"));S47J::Set(Two,TEXT("night"),4);S47J::Set(Two,TEXT("kind"),TEXT("carcass"));S47J::Set(Two,TEXT("place"),TEXT("farm_east"));
   L.Add(MakeShared<FJsonValueObject>(Two));O->SetArrayField(TEXT("list"),L);Gap.Begin(O);
  }
  const bool bPast=Gap.Ensure(4,TEXT("landing"),TEXT("wash_north"),0,0)==TEXT("src.n4.3");
  FS47FieldSources Full;
  for(int32 K=0;K<3;++K)Full.Ensure(1,FString::Printf(TEXT("kind%d"),K),TEXT("p"),0,0);
  for(int32 N=2;Full.All().Num()<FS47FieldSources::MaxSources;++N)Full.Ensure(N,TEXT("landing"),TEXT("p"),0,0);
  const int32 LastNight=Full.All().Last().Night;
  const FString Kept2=Full.All()[3].Id;
  const FString New=Full.Ensure(LastNight,TEXT("carcass"),TEXT("p"),0,0);
  TSet<FString> Ids;for(const FSource& Each:Full.All())Ids.Add(Each.Id);
  Check(bPast&&New==FS47FieldSources::IdFor(LastNight,2)&&!Full.FindFor(1,TEXT("kind0"))&&!Full.FindFor(1,TEXT("kind2"))&&Full.Find(Kept2)&&Full.All().Num()==FS47FieldSources::MaxSources-2&&Ids.Num()==Full.All().Num(),
   TEXT("an id is never given twice: k is one past the night's highest, and a full register lets its oldest night go whole"));
 }
 return bOk;
}

bool FS47FieldSources::CauseSelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("FIELD-SOURCES trinn 2: ")+Name);};
 { // the draw: deterministic, all three come, words both ways
  bool bSame=true;int32 Seen[4]={0,0,0,0};
  for(int32 Seed=1;Seed<=60;++Seed)for(int32 Night=1;Night<=20;++Night){const ECause C=DrawCause(Seed,Night);bSame&=C==DrawCause(Seed,Night)&&C!=ECause::None;++Seen[int32(C)];}
  const bool bWords=CauseOf(TEXT("equipment"))==ECause::Equipment&&CauseOf(TEXT("Transmitter"))==ECause::Transmitter&&CauseOf(TEXT("unknown"))==ECause::Unknown&&CauseOf(TEXT("aliens"))==ECause::None&&CauseOf(FString())==ECause::None;
  bool bCase=true;for(int32 T=0;T<3;++T)bCase&=CaseTruthOf(CauseFromCase(T))==T;
  Check(bSame&&Seen[1]>300&&Seen[2]>300&&Seen[3]>300&&bWords&&bCase,TEXT("the cause is drawn from the seed and the night, the same every time, each of the three often; the case's hidden cause maps both ways"));
 }
 { // LOOP-R2-BAG-20261116: the week's sack over many seeds
  // LOOP-R3C-20261116: measured on the cause the game gives the night's pulse (FS47FreeformSession::PulseCauseFor: the drawn one
  // under PulseCauseRule, the first pulse on night 1), not on the draw alone
  const auto Game=[](int32 Seed,int32 Night,int32 FirstNight){return FS47FreeformSession::PulseCauseRule(DrawCause(Seed,Night),Night,Night==FirstNight);};
  bool bRuns=true,bFirst=true,bUnknown=true,bSack=true,bCable=true,bLate=true;int32 Count[4]={0,0,0,0};
  for(int32 Seed=-200;Seed<=800;++Seed)
  {
   ECause P2=ECause::None,P1=ECause::None;bool bU=false;
   // a first pulse later than night 1 (a slow start): still the transmitter's, the rest as drawn, no cable before night 3
   for(int32 First=2;First<=5;++First)for(int32 Night=1;Night<=8;++Night)
   {
    const ECause C=Game(Seed,Night,First);
    bLate&=(Night!=First||C==ECause::Transmitter)&&(Night<FS47FreeformSession::EquipmentFromNight?C!=ECause::Equipment:Night==First||C==DrawCause(Seed,Night));
   }
   for(int32 Night=1;Night<=35;++Night)
   {
    const ECause C=Game(Seed,Night,1);++Count[int32(C)];
    bRuns&=!(C==P1&&C==P2);P2=P1;P1=C;
    if(Night<=UnknownBy)bU|=C==ECause::Unknown;
    if(Night<=2)bCable&=C!=ECause::Equipment;
   }
   bFirst&=Game(Seed,1,1)==ECause::Transmitter&&DrawCause(Seed,1)==ECause::Transmitter;bUnknown&=bU;
   for(int32 Wk=0;Wk<5;++Wk)
   {
    int32 T=0,E=0,U=0;
    for(int32 I=1;I<=BagNights;++I){const ECause C=Game(Seed,Wk*BagNights+I,1);T+=C==ECause::Transmitter;E+=C==ECause::Equipment;U+=C==ECause::Unknown;}
    bSack&=Wk==0?T==3&&E==2&&U==2:T==2&&E==2&&U==3&&U==SackUnknowns(Wk+1); // LOOP-R4A-20261117: one more unknown from week 2
   }
  }
  Check(bRuns&&bFirst&&bUnknown&&bSack&&bCable&&bLate&&Count[0]==0,*FString::Printf(TEXT("the week's sack as the game's pulses have it (1001 seeds, five weeks; a later first pulse too): three transmitters, two cables, two unknowns in week 1, from week 2 one transmitter an unknown (LOOP-R4A); never one cause three nights running, across weeks too; night 1 the transmitter's, no cable before night 3, the unknown by night %d (T %d, E %d, U %d)"),UnknownBy,Count[2],Count[1],Count[3]));
 }
 { // the flag
  Check(ParseForced(TEXT("-game -S47PulseCause=transmitter -log"))==ECause::Transmitter&&ParseForced(TEXT("-S47PulseCause=equipment"))==ECause::Equipment&&ParseForced(TEXT("-S47PulseCause=unknown"))==ECause::Unknown
   &&ParseForced(TEXT("-S47PulseCause=nonsense"))==ECause::None&&ParseForced(TEXT("-game -log"))==ECause::None&&ParseForced(nullptr)==ECause::None,
   TEXT("-S47PulseCause=equipment|transmitter|unknown forces the cause; without it, or with another word, nothing is forced"));
 }
 { // standing, settled, saved; one bearing per source; Near never the equipment's
  FS47FieldSources A;
  const FString Eq=A.Ensure(4,PulseKind,TEXT("saro_rack"),10,10,4*86400.);A.SetCause(Eq,ECause::Equipment);
  const FString Tx=A.Ensure(5,PulseKind,TEXT("shack"),440,930,5*86400.);A.SetCause(Tx,ECause::Transmitter);
  const FString Un=A.Ensure(6,PulseKind,TEXT("windmill"),170,720,6*86400.);A.SetCause(Un,ECause::Unknown);
  const bool bStand=Stands(*A.Find(Eq),4)&&Stands(*A.Find(Eq),6)&&!Stands(*A.Find(Eq),7)&&!Stands(*A.Find(Eq),3)&&Stands(*A.Find(Tx),5)&&!Stands(*A.Find(Un),6);
  const bool bNear=A.Near(4,10,10).IsEmpty()&&A.Near(5,450,930)==Tx;
  A.Settle(Tx,5*86400.+600);
  const bool bSettled=!Stands(*A.Find(Tx),5)&&!A.Settle(Tx,0);
  const bool bOnce=!A.Pointed(Un)&&A.Link(Un,TEXT("bearing"),TEXT("the windmill"),6*86400.)&&A.Pointed(Un);
  FS47FieldSources Back;Back.Begin(S47J::Read(S47J::Write(A.Save())));
  const bool bSave=Back.Find(Tx)&&Back.Find(Tx)->Settled>=0&&Back.Find(Eq)&&Back.Find(Eq)->Cause==TEXT("equipment")&&Back.Find(Eq)->Settled<0&&Back.Pointed(Un)&&!Back.Pointed(Eq);
  Check(bStand&&bNear&&bSettled&&bOnce&&bSave,TEXT("a local cause stands two nights after its own until settled, the unknown never; Near never names the equipment's; a bearing link is the source's one; all kept over a save"));
 }
 { // the late card's collision: when and only when
  FS47FieldSources A;
  const FString Tx=A.Ensure(5,PulseKind,TEXT("shack"),440,930,5*86400.);A.SetCause(Tx,ECause::Transmitter);
  const FString Eq=A.Ensure(5,TEXT("extra_pulse_rack"),TEXT("saro_rack"),0,0);A.SetCause(Eq,ECause::Equipment);
  const bool bNear=HoldsFieldWork(*A.Find(Tx),5,100,true)&&HoldsFieldWork(*A.Find(Tx),5,100,false)&&!HoldsFieldWork(*A.Find(Tx),5,-1,true);
  const bool bNotPointed=!HoldsFieldWork(*A.Find(Tx),5,1000,true);
  A.Link(Tx,TEXT("bearing"),TEXT("the line shack"),5*86400.);
  const bool bPointedAway=HoldsFieldWork(*A.Find(Tx),5,1000,true)&&!HoldsFieldWork(*A.Find(Tx),5,1000,false)&&!HoldsFieldWork(*A.Find(Tx),5,3000,true)&&!HoldsFieldWork(*A.Find(Tx),6,100,true);
  const bool bEquip=!HoldsFieldWork(*A.Find(Eq),5,10,true);
  A.Link(Tx,TEXT("trace"),TEXT("rig"),5*86400.+60);
  const bool bLooked=!HoldsFieldWork(*A.Find(Tx),5,1000,true)&&HoldsFieldWork(*A.Find(Tx),5,100,true);
  A.Settle(Tx,5*86400.+120);
  const bool bDone=!HoldsFieldWork(*A.Find(Tx),5,100,true);
  Check(bNear&&bNotPointed&&bPointedAway&&bEquip&&bLooked&&bDone,TEXT("field work holds the late card when the player is out at a fresh source (500 m), or on the way to it (away, within 1.5 km, its bearing in hand, not looked into); never far off with a slip in the pocket, the equipment's, another night's, or a settled one"));
 }
 return bOk;
}
