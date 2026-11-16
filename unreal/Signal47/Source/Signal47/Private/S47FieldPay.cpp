#include "S47FieldPay.h"

// FIELD-SOURCES-20261114 trinn 3: field money once a source and a kind of evidence, and what a field week costs (S47FieldPay.h).

bool FS47FieldPay::Has(const FString& Ref,const FString& Type) const
{
 return Paid.ContainsByPredicate([&](const FPaid& P){return P.Ref==Ref&&P.Type==Type;});
}
FS47FieldPay::FWeek& FS47FieldPay::WeekMut(int32 Week)
{
 Week=FMath::Max(1,Week);
 if(FWeek* Have=Weeks.FindByPredicate([Week](const FWeek& W){return W.Week==Week;}))return *Have;
 FWeek One;One.Week=Week;Weeks.Add(One);
 Weeks.Sort([](const FWeek& A,const FWeek& B){return A.Week<B.Week;});
 while(Weeks.Num()>MaxWeeks&&Weeks[0].Week!=Week)Weeks.RemoveAt(0);
 return *Weeks.FindByPredicate([Week](const FWeek& W){return W.Week==Week;});
}
bool FS47FieldPay::Note(const FString& Ref,const FString& Type,const FString& Kind,int32 Offered,int32 PaidNow,int32 Week,double At)
{
 if(!Sound(Ref,Type))return false;
 if(Has(Ref,Type)){Refused(Week);return false;}
 if(Paid.Num()>=MaxPaid)Paid.RemoveAt(0);
 FPaid P;P.Ref=Ref;P.Type=Type;P.Kind=Kind.Left(40);P.Offered=FMath::Max(0,Offered);P.Paid=FMath::Clamp(PaidNow,0,P.Offered);P.Week=FMath::Max(1,Week);P.At=At;
 Paid.Add(P);
 FWeek& W=WeekMut(Week);W.Offered+=P.Offered;W.Paid+=P.Paid;
 return true;
}
void FS47FieldPay::Refused(int32 Week){++WeekMut(Week).Refused;}
void FS47FieldPay::Plain(int32 Week,int32 Offered,int32 PaidNow)
{
 if(Offered<=0)return;
 FWeek& W=WeekMut(Week);W.Offered+=Offered;W.Paid+=FMath::Clamp(PaidNow,0,Offered);
}
void FS47FieldPay::Film(int32 Week,int32 Frames,double Dollars)
{
 if(Frames<=0||!FMath::IsFinite(Dollars))return;
 FWeek& W=WeekMut(Week);W.Frames+=Frames;W.FilmCost+=FMath::Max(0.,Dollars);
}
void FS47FieldPay::Fuel(int32 Week,double Units,double Dollars)
{
 if(!FMath::IsFinite(Units)||!FMath::IsFinite(Dollars)||Units<=0)return;
 FWeek& W=WeekMut(Week);W.Fuel+=Units;W.FuelCost+=FMath::Max(0.,Dollars);
}
void FS47FieldPay::Supply(int32 Week,const FString& Id,int32 Units,double Dollars)
{
 if(Id.IsEmpty()||Id.Len()>MaxType||Units<=0||!FMath::IsFinite(Dollars))return;
 FWeek& W=WeekMut(Week);W.Used.FindOrAdd(Id)+=Units;W.SupplyCost+=FMath::Max(0.,Dollars);
}
const FS47FieldPay::FWeek* FS47FieldPay::WeekRow(int32 Week) const
{
 return Weeks.FindByPredicate([Week](const FWeek& W){return W.Week==Week;});
}
int32 FS47FieldPay::PaidFor(const FString& Ref) const
{
 int32 Sum=0;for(const FPaid& P:Paid)if(P.Ref==Ref)Sum+=P.Paid;
 return Sum;
}
FString FS47FieldPay::SourceLine(const FString& Ref) const
{
 TArray<FString> Parts;
 for(const FPaid& P:Paid)if(P.Ref==Ref)Parts.Add(FString::Printf(TEXT("%s $%d"),*P.Type,P.Paid));
 return Parts.IsEmpty()?FString():FString::Printf(TEXT("%s $%d (%s)"),*Ref,PaidFor(Ref),*FString::Join(Parts,TEXT(", ")));
}
FString FS47FieldPay::WeekLine(int32 Week,int32 Cap,int32 SidePaid) const
{
 const FWeek* W=WeekRow(Week);const FWeek None;
 const FWeek& R=W?*W:None;
 TArray<FString> Refs;
 for(const FPaid& P:Paid)if(P.Week==Week)Refs.AddUnique(P.Ref);
 TArray<FString> Lines;for(const FString& Ref:Refs)Lines.Add(SourceLine(Ref));
 // review: the whole week's field money as EarnSide counted it (the geiger jar, the tips, rewards), where it is known
 const int32 All=SidePaid>=0?FMath::Max(SidePaid,R.Paid):R.Paid;
 const FString Whole=SidePaid>=0?FString::Printf(TEXT(" ($%d field money in all, the rest from records with no source)"),All):FString();
 // TOWN-SHOPS-20261114: the field supplies used, where there were any ("supplies 2 jar, 1 plaster $2.50"); a week without them reads as before
 FString Supplies;
 if(!R.Used.IsEmpty())
 {
  TArray<FString> Ids;R.Used.GetKeys(Ids);Ids.Sort();
  TArray<FString> Parts;for(const FString& Id:Ids)Parts.Add(FString::Printf(TEXT("%d %s"),R.Used.FindRef(Id),*Id));
  Supplies=FString::Printf(TEXT(", supplies %s $%.2f"),*FString::Join(Parts,TEXT(", ")),R.SupplyCost);
 }
 return FString::Printf(TEXT("field week %d: $%d paid of the $%d cap%s ($%d offered by source and record, %d refused as paid before); film %d frames $%.2f, fuel %.2f units $%.2f%s; cost $%.2f against $%d paid; by source: %s"),
  Week,All,Cap,*Whole,R.Offered,R.Refused,R.Frames,R.FilmCost,R.Fuel,R.FuelCost,*Supplies,R.FilmCost+R.FuelCost+R.SupplyCost,All,Lines.IsEmpty()?TEXT("none"):*FString::Join(Lines,TEXT("; ")));
}
S47J::FObj FS47FieldPay::Save() const
{
 if(IsEmpty())return nullptr;
 const S47J::FObj O=S47J::New();
 TArray<TSharedPtr<FJsonValue>> Rows;
 for(const FPaid& P:Paid)
 {
  const S47J::FObj R=S47J::New();
  S47J::Set(R,TEXT("r"),P.Ref);S47J::Set(R,TEXT("t"),P.Type);if(!P.Kind.IsEmpty())S47J::Set(R,TEXT("k"),P.Kind);
  S47J::Set(R,TEXT("o"),P.Offered);S47J::Set(R,TEXT("p"),P.Paid);S47J::Set(R,TEXT("w"),P.Week);S47J::Set(R,TEXT("at"),P.At);
  Rows.Add(MakeShared<FJsonValueObject>(R));
 }
 O->SetArrayField(TEXT("paid"),Rows);
 TArray<TSharedPtr<FJsonValue>> WeekRows;
 for(const FWeek& W:Weeks)
 {
  const S47J::FObj R=S47J::New();
  S47J::Set(R,TEXT("w"),W.Week);S47J::Set(R,TEXT("p"),W.Paid);S47J::Set(R,TEXT("o"),W.Offered);S47J::Set(R,TEXT("x"),W.Refused);
  S47J::Set(R,TEXT("f"),W.Frames);S47J::Set(R,TEXT("fc"),W.FilmCost);S47J::Set(R,TEXT("u"),W.Fuel);S47J::Set(R,TEXT("uc"),W.FuelCost);
  if(!W.Used.IsEmpty()){const S47J::FObj U=S47J::New();for(const auto& Pair:W.Used)S47J::Set(U,*Pair.Key,Pair.Value);S47J::Set(R,TEXT("su"),U);S47J::Set(R,TEXT("sc"),W.SupplyCost);}
  WeekRows.Add(MakeShared<FJsonValueObject>(R));
 }
 O->SetArrayField(TEXT("weeks"),WeekRows);
 if(!Firsts.IsEmpty())S47J::Set(O,TEXT("first"),Firsts); // LOOP-R2A-20261116 (optional)
 return O;
}
void FS47FieldPay::Load(const S47J::FObj& Saved)
{
 Reset();
 if(!Saved.IsValid())return;
 const auto Fin=[](double V,double Lo,double Hi){return FMath::IsFinite(V)?FMath::Clamp(V,Lo,Hi):Lo;};
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(Saved,TEXT("paid")))
 {
  if(!V.IsValid()||V->Type!=EJson::Object||Paid.Num()>=MaxPaid)continue;
  const S47J::FObj R=V->AsObject();if(!R.IsValid())continue;
  FPaid P;P.Ref=S47J::Str(R,TEXT("r"));P.Type=S47J::Str(R,TEXT("t"));P.Kind=S47J::Str(R,TEXT("k")).Left(40);
  if(!Sound(P.Ref,P.Type)||Has(P.Ref,P.Type))continue;
  P.Offered=int32(Fin(S47J::Num(R,TEXT("o")),0,10000));P.Paid=FMath::Min(P.Offered,int32(Fin(S47J::Num(R,TEXT("p")),0,10000)));
  P.Week=int32(Fin(S47J::Num(R,TEXT("w")),1,10000));P.At=Fin(S47J::Num(R,TEXT("at"),-1),-1,1e9);
  Paid.Add(P);
 }
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(Saved,TEXT("weeks")))
 {
  if(!V.IsValid()||V->Type!=EJson::Object)continue;
  const S47J::FObj R=V->AsObject();if(!R.IsValid())continue;
  const double Wk=S47J::Num(R,TEXT("w"));if(!FMath::IsFinite(Wk)||Wk<1||Wk>10000)continue;
  FWeek& W=WeekMut(int32(Wk));
  W.Paid=int32(Fin(S47J::Num(R,TEXT("p")),0,1e6));W.Offered=int32(Fin(S47J::Num(R,TEXT("o")),0,1e6));W.Refused=int32(Fin(S47J::Num(R,TEXT("x")),0,1e6));
  W.Frames=int32(Fin(S47J::Num(R,TEXT("f")),0,1e6));W.FilmCost=Fin(S47J::Num(R,TEXT("fc")),0,1e6);W.Fuel=Fin(S47J::Num(R,TEXT("u")),0,1e6);W.FuelCost=Fin(S47J::Num(R,TEXT("uc")),0,1e6);
  W.SupplyCost=Fin(S47J::Num(R,TEXT("sc")),0,1e6);W.Used.Reset();
  if(const S47J::FObj U=S47J::Obj(R,TEXT("su")))for(const auto& Pair:U->Values)
  {
   double N=0;const FString Id(Pair.Key);
   if(!Id.IsEmpty()&&Id.Len()<=MaxType&&Pair.Value.IsValid()&&Pair.Value->TryGetNumber(N)&&FMath::IsFinite(N)&&N>=1&&N<=1e6)W.Used.Add(Id,int32(N));
  }
 }
 for(const FString& K:S47J::Strs(Saved,TEXT("first")))NoteFirst(K); // LOOP-R2A-20261116: absent in an older save
}
bool FS47FieldPay::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("FIELD-PAY: ")+Name);};
 FS47FieldPay P;
 const bool bOnce=P.Note(TEXT("src.n3.1"),TEXT("photo"),TEXT("photo credit"),24,24,1,100)&&!P.Note(TEXT("src.n3.1"),TEXT("photo"),TEXT("photo credit"),30,30,1,200)
  &&P.Note(TEXT("src.n3.1"),TEXT("sample-ground"),TEXT("sample"),8,8,1,300)&&P.Note(TEXT("src.n4.1"),TEXT("photo"),TEXT("photo credit"),20,3,1,400)
  &&!P.Note(FString(),TEXT("photo"),TEXT("x"),5,5,1,0)&&!P.Note(TEXT("src.n4.1"),FString(),TEXT("x"),5,5,1,0);
 const FWeek* W=P.WeekRow(1);
 Check(bOnce&&W&&W->Paid==35&&W->Offered==52&&W->Refused==1&&P.PaidFor(TEXT("src.n3.1"))==32&&P.SourceLine(TEXT("src.n3.1"))==TEXT("src.n3.1 $32 (photo $24, sample-ground $8)"),
  TEXT("a source and a kind of evidence register once; a second time is refused and counted; the week sums what the cap let through"));
 P.Film(1,12,12*10./36.);P.Fuel(1,2.5,5);P.Fuel(1,-3,-6);P.Film(1,0,99);P.Plain(1,10,0);
 const FString Line=P.WeekLine(1,35);
 Check(P.WeekRow(1)->Frames==12&&FMath::IsNearlyEqual(P.WeekRow(1)->FuelCost,5.)&&P.WeekRow(1)->Offered==62&&Line.Contains(TEXT("field week 1: $35 paid of the $35 cap"))&&Line.Contains(TEXT("film 12 frames $3.33"))
  &&Line.Contains(TEXT("fuel 2.50 units $5.00"))&&Line.Contains(TEXT("src.n4.1 $3 (photo $3)")),TEXT("the week's line: paid against the cap, film and fuel it cost, each source's sum"));
 const S47J::FObj Kept=S47J::Read(S47J::Write(P.Save()));
 FS47FieldPay Back;Back.Load(Kept);
 Check(Back.Has(TEXT("src.n3.1"),TEXT("sample-ground"))&&!Back.Note(TEXT("src.n3.1"),TEXT("photo"),TEXT("x"),5,5,2,0)&&Back.WeekLine(1,35)==Line&&Back.WeekRow(2)&&Back.WeekRow(2)->Refused==1,
  TEXT("what was paid by source and the weeks survive a save; a paid source stays paid"));
 { // TOWN-SHOPS-20261114: the field supplies used go in the week's line and its cost, and survive a save; a week without reads as before
  FS47FieldPay S;S.Fuel(2,1,2);const FString Before=S.WeekLine(2,35);
  S.Supply(2,TEXT("jar"),1,.5);S.Supply(2,TEXT("jar"),1,.5);S.Supply(2,TEXT("plaster"),1,1.5);S.Supply(2,FString(),1,9);S.Supply(2,TEXT("bags"),0,9);
  const FString After=S.WeekLine(2,35);
  FS47FieldPay SB;SB.Load(S47J::Read(S47J::Write(S.Save())));
  Check(!Before.Contains(TEXT("supplies"))&&Before.Contains(TEXT("cost $2.00"))&&After.Contains(TEXT("fuel 1.00 units $2.00, supplies 2 jar, 1 plaster $2.50; cost $4.50"))&&SB.WeekLine(2,35)==After&&SB.WeekRow(2)->Used.FindRef(TEXT("jar"))==2,
   TEXT("TOWN-SHOPS: field supplies used (jars, plaster) are in the week's line and its cost, and survive a save"));
 }
 FS47FieldPay Empty;Empty.Load(nullptr);
 Check(!Empty.Save().IsValid()&&Empty.IsEmpty()&&!FS47FieldPay().Save().IsValid(),TEXT("nothing paid writes nothing, and an older save without it reads as nothing paid"));
 for(int32 Wk=1;Wk<=MaxWeeks+3;++Wk)Empty.Fuel(Wk,1,1);
 Check(!Empty.WeekRow(1)&&Empty.WeekRow(MaxWeeks+3),TEXT("only the last weeks are kept"));
 return bOk;
}
