#include "S47FieldSources.h"

// FIELD-SOURCES-20261114 trinn 1: the register, its save and its pure tests. See S47FieldSources.h.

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
  if(S.Night!=Night)continue;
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
 if(List.IsEmpty())return S47J::FObj();
 auto O=S47J::New();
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
  Out.Add(MakeShared<FJsonValueObject>(X));
 }
 O->SetArrayField(TEXT("list"),Out);
 return O;
}
void FS47FieldSources::Begin(const S47J::FObj& Saved)
{
 List.Reset();
 if(!Saved.IsValid())return;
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
  for(const auto& LV:S47J::Arr(O,TEXT("links")))
  {
   if(!LV||LV->Type!=EJson::Object||S.Links.Num()>=MaxLinks)continue;
   const auto Lo=LV->AsObject();
   FLink L;L.What=S47J::Str(Lo,TEXT("w"));L.Ref=S47J::Str(Lo,TEXT("r")).Left(160);L.At=S47J::Num(Lo,TEXT("at"),-1);L.bRealised=S47J::Bool(Lo,TEXT("ok"));
   if(!FMath::IsFinite(L.At))L.At=-1;
   if(!LinkKind(L.What)||L.Ref.IsEmpty()||S.Links.ContainsByPredicate([&L](const FLink& H){return H.What==L.What&&H.Ref==L.Ref;}))continue;
   S.Links.Add(L);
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
