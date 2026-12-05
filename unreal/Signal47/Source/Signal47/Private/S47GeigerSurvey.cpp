#include "S47GeigerSurvey.h"
#include "S47Dossier.h"

// GEIGER-USE-20261114: the counter as a tool (S47GeigerSurvey.h). Every word here is a reading against another, never what it was.

namespace S47GeigerLocal
{
 uint32 Mix(uint32 H)
 {
  H^=H>>16;H*=0x7feb352dU;H^=H>>15;H*=0x846ca68bU;H^=H>>16;
  return H;
 }
 float Corner(int32 Seed,int32 IX,int32 IZ)
 {
  const uint32 H=Mix(uint32(Seed)*0x9E3779B1U^Mix(uint32(IX)*0x85EBCA77U)^Mix(uint32(IZ)*0xC2B2AE3DU));
  return float(H&0xFFFFFF)/float(0x1000000);
 }
 constexpr double Cell=500;
 // Counts in a window that expects Lambda (a Poisson draw; the normal one past thirty).
 int32 Poisson(double Lambda,FRandomStream& Rng)
 {
  if(!(Lambda>0))return 0;
  if(Lambda<30)
  {
   const double L=FMath::Exp(-Lambda);int32 K=0;double Pr=1;
   do{++K;Pr*=Rng.FRand();}while(Pr>L&&K<400);
   return K-1;
  }
  const double U1=FMath::Max(1e-12,double(Rng.FRand())),U2=Rng.FRand();
  const double G=FMath::Sqrt(-2.*FMath::Loge(U1))*FMath::Cos(2.*UE_DOUBLE_PI*U2);
  return FMath::Max(0,FMath::RoundToInt(Lambda+FMath::Sqrt(Lambda)*G));
 }
 int32 Paces(double Metres){int32 P=FMath::Max(5,FMath::RoundToInt(Metres/.8/5.)*5);while(FString::FromInt(P).Contains(TEXT("47")))P+=5;return P;}
 // A count as the notebook writes it: to the nearest five past twenty, and never a number that prints 47.
 int32 Shown(int32 Cpm){int32 N=Cpm<20?FMath::Max(0,Cpm):FMath::RoundToInt(Cpm/5.)*5;while(FString::FromInt(N).Contains(TEXT("47")))++N;return N;}
 const TCHAR* const StationAgainst=TEXT("the background at the station");
 const TCHAR* const HereAgainst=TEXT("the lowest I got here");
 const TCHAR* const Flat=TEXT("no higher in one place than another; the numbers wander with the counting.");
}

namespace S47Geiger
{
double Cps(float Dose)
{
 const double D=FMath::Max(0.,double(Dose));
 return FMath::Min(450.,.35+20.*D+260.*D*D);
}
int32 Cpm(float Dose,FRandomStream& Rng,double CountS)
{
 const double S=FMath::Clamp(CountS,1.,600.);
 return FMath::RoundToInt(S47GeigerLocal::Poisson(Cps(Dose)*S,Rng)*60./S);
}
float Background(int32 Seed,double RoadX,double RoadZ)
{
 using namespace S47GeigerLocal;
 if(!FMath::IsFinite(RoadX)||!FMath::IsFinite(RoadZ))return .015f;
 const double GX=RoadX/Cell,GZ=RoadZ/Cell;
 const int32 IX=FMath::FloorToInt32(GX),IZ=FMath::FloorToInt32(GZ);
 const float FX=float(GX-IX),FZ=float(GZ-IZ);
 const float SX=FX*FX*(3-2*FX),SZ=FZ*FZ*(3-2*FZ);
 const float A=FMath::Lerp(Corner(Seed,IX,IZ),Corner(Seed,IX+1,IZ),SX),B=FMath::Lerp(Corner(Seed,IX,IZ+1),Corner(Seed,IX+1,IZ+1),SX);
 return .010f+.018f*FMath::Lerp(A,B,SZ);
}
float CauseDose(const FString& Cause,double HoursSince)
{
 if(Cause!=TEXT("unknown")||!FMath::IsFinite(HoursSince)||HoursSince<0)return 0.f;
 return .30f*Decay(HoursSince);
}
float JarDose(S47Samples::EKind Kind,S47Samples::ETrace Trace,double HoursSince,bool bHot)
{
 using namespace S47Samples;
 float A=0;
 switch(Trace)
 {
  case ETrace::Ring:A=Kind==EKind::Soil?.30f:Kind==EKind::Fluid?.24f:.20f;break;
  case ETrace::Marked:A=Kind==EKind::Soil?.20f:.14f;break;
  case ETrace::Taken:A=Kind==EKind::Blood?.08f:.16f;break;
  case ETrace::Carcass:return .035f; // a little over, and as much next week
  case ETrace::Strike:return Kind==EKind::Soil?.02f:0.f; // STRIKE-FIELD-20261116: lightning glass, a hair over the bench at most
  default:return 0.f;                // the ground's own: nothing over the bench
 }
 return A*Decay(FMath::IsFinite(HoursSince)?HoursSince:0.)*(bHot?1.7f:1.f);
}
float SleeveDose(double Since)
{
 if(!FMath::IsFinite(Since)||Since<0||Since>=SleeveFor)return 0.f;
 return .14f*float(1.-Since/SleeveFor)+.01f;
}
static TAutoConsoleVariable<int32> CVarGeigerBodyKeeps(TEXT("s47.geiger.BodyKeeps"),1,
 TEXT("N-64: after being taken the counter reads you: the sleeve over background for three nights (halving every 48 h), the OPS chair and the cot over the station the morning after. 0: the sleeve for the first hour only, as before."),ECVF_Default);
bool BodyKeeps(){return CVarGeigerBodyKeeps.GetValueOnGameThread()!=0;}
float BodyDose(double Since,bool bOn)
{
 if(!bOn)return SleeveDose(Since);
 if(!FMath::IsFinite(Since)||Since<0||Since>=BodyFor)return 0.f;
 return (.14f*Decay(Since/3600.)+.01f)*float(FMath::Clamp((BodyFor-Since)/BodyTaper,0.,1.));
}
float BodyReadAt(double Since,bool bHeld,bool bOn)
{
 const float Hour=SleeveDose(Since);
 if(!bOn)return Hour;
 return Hour+(bHeld?FMath::Max(0.f,BodyDose(Since,true)-Hour):0.f);
}
float StoneDose(double DistM)
{
 if(!FMath::IsFinite(DistM)||DistM>=StoneReachM)return 0.f;
 const float K=float(1.-FMath::Max(0.,DistM)/StoneReachM);
 return StoneTickMax*K*K;
}
float Excess(double Since,bool bHeld,bool bOn,float Places)
{
 return bOn?BodyReadAt(Since,bHeld,true)-SleeveDose(Since)+FMath::Max(0.f,Places):0.f;
}
FString Ratio(double Cpm,double Against)
{
 const double R=Cpm/FMath::Max(1.,Against);
 return R<1.25?TEXT("about the same as"):R<1.7?TEXT("a little over"):R<2.5?TEXT("about twice"):R<3.5?TEXT("about three times"):R<8?TEXT("several times"):R<30?TEXT("ten times or more over"):TEXT("far over");
}
FString Clock(double At)
{
 if(!FMath::IsFinite(At)||At<0)return TEXT("--:--");
 const int32 Min=int32(FMath::Fmod(At,86400.)/60.);
 return FString::Printf(TEXT("%02d:%02d"),Min/60,Min%60);
}
FString StationLine(int32 Day,double At,int32 Cpm)
{
 return FString::Printf(TEXT("COUNTER / BACKGROUND AT THE STATION / DAY %d, %s. Held up in the yard: about %d counts a minute. What I read out there I read against this."),Day,*Clock(At),S47GeigerLocal::Shown(Cpm));
}
FString BenchLine(const FString& What,int32 Day,double At,int32 Cpm,int32 BenchCpm)
{
 return FString::Printf(TEXT("COUNTER AT THE TEST LAB / DAY %d, %s / %s: about %d counts a minute, the bench by itself about %d."),Day,*Clock(At),*What.ToUpper(),S47GeigerLocal::Shown(Cpm),S47GeigerLocal::Shown(BenchCpm));
}
FString SleeveLine(int32 Cpm,int32 Against,bool bStation)
{
 return FString::Printf(TEXT("COUNTER / Held against my sleeve: about %d counts a minute, %s %s. Held out at arm's length it drops back."),S47GeigerLocal::Shown(Cpm),*Ratio(Cpm,Against).ToLower(),bStation?S47GeigerLocal::StationAgainst:TEXT("the ground under me"));
}
FString HotJarLine(int32 Jar,const FString& Title,bool bClear)
{
 return bClear
  ?FString::Printf(TEXT("JAR %d came from where the counter read highest at %s. Over the jar the bench's counter is plainly clear of the bench's own."),Jar,Title.IsEmpty()?TEXT("the place"):*Title)
  :FString::Printf(TEXT("JAR %d came from where the counter read highest at %s. Over the jar the bench's counter reads the bench's own, plainly."),Jar,Title.IsEmpty()?TEXT("the place"):*Title);
}
TArray<FString> Words()
{
 TArray<FString> W={S47GeigerLocal::StationAgainst,S47GeigerLocal::HereAgainst,S47GeigerLocal::Flat,StationLine(3,7200,40),BenchLine(TEXT("jar 2, soil"),4,50000,300,30),
  SleeveLine(400,40,true),SleeveLine(400,40,false),HotJarLine(2,TEXT("the dry wash"),true),HotJarLine(2,TEXT("the dry wash"),false)};
 for(const double R:{1.,1.5,2.,3.,5.,10.,50.})W.Add(Ratio(R*40,40));
 // the sleeve's jar (S47FieldSamples' tables, the one slot the kit does not take of itself)
 using namespace S47Samples;
 W.Add(Label(EKind::Fluid,ETrace::Taken));W.Add(JarLine(5,EKind::Fluid,ETrace::Taken,TEXT("where I came to"),3*3600.));W.Add(TookToast(5,EKind::Fluid,ETrace::Taken));
 for(int32 V=0;V<4;++V){W.Add(BenchText(5,EKind::Fluid,ETrace::Taken,V));W.Add(BenchShort(EKind::Fluid,ETrace::Taken,V));for(const int32 Paid:{8,0,-1,-2})W.Add(WardText(5,EKind::Fluid,ETrace::Taken,V,Paid));}
 return W;
}
}

// ---------------------------------------------------------------- the survey
void FS47GeigerSurvey::Start(const FString& Place,const FString& InTitle,double CX,double CZ,int32 InNight)
{
 PlaceId=Place.Left(64);Title=InTitle.Left(80);CentreX=CX;CentreZ=CZ;SurveyNight=InNight;Now.Reset();
}
bool FS47GeigerSurvey::Log(double X,double Z,int32 InCpm,double At)
{
 if(!Active()||Full()||!FMath::IsFinite(X)||!FMath::IsFinite(Z))return false;
 if(!Now.IsEmpty()&&FVector2D::Distance(FVector2D(Now.Last().X,Now.Last().Z),FVector2D(X,Z))<S47Geiger::StepM)return false;
 Now.Add({X,Z,FMath::Max(0,InCpm),At});
 return true;
}
bool FS47GeigerSurvey::Ready() const
{
 if(Now.Num()<S47Geiger::MinReadings)return false;
 double Span=0;for(const FReading& A:Now)for(const FReading& B:Now)Span=FMath::Max(Span,FVector2D::Distance(FVector2D(A.X,A.Z),FVector2D(B.X,B.Z)));
 return Span>=4*S47Geiger::StepM;
}
FString FS47GeigerSurvey::Line(const FString& InTitle,double CX,double CZ,const TArray<FReading>& Readings,int32 Station,const TArray<FMark>& Marks,int32& OutBest,bool& bOutClimbed)
{
 using namespace S47GeigerLocal;
 OutBest=-1;bOutClimbed=false;
 if(Readings.IsEmpty())return FString();
 TArray<int32> Sorted;for(const FReading& R:Readings)Sorted.Add(R.Cpm);Sorted.Sort();
 const int32 Median=Sorted[Sorted.Num()/2],Low=Sorted[Sorted.Num()/4];
 int32 Best=0;for(int32 I=1;I<Readings.Num();++I)if(Readings[I].Cpm>Readings[Best].Cpm)Best=I;
 const FReading& B=Readings[Best];
 // A spot only when it climbs clear of the rest and a reading beside it agrees: one lucky count is no spot.
 bool bBeside=false;
 for(int32 I=0;I<Readings.Num();++I)if(I!=Best&&FVector2D::Distance(FVector2D(Readings[I].X,Readings[I].Z),FVector2D(B.X,B.Z))<=2*S47Geiger::StepM+.5&&Readings[I].Cpm>=1.4*Median)bBeside=true;
 bOutClimbed=bBeside&&B.Cpm>=2*Median&&B.Cpm-Median>=30;
 const FString Head=FString::Printf(TEXT("COUNTER / %s, %d readings walked: "),InTitle.IsEmpty()?TEXT("OUT ON THE LAND"):*InTitle.ToUpper(),Readings.Num());
 const bool bStation=Station>0;
 const FString Against=bStation?StationAgainst:HereAgainst;
 if(!bOutClimbed)
 {
  FString Out=Head+Flat;
  if(bStation)Out+=FString::Printf(TEXT(" All of it %s %s."),*S47Geiger::Ratio(Median,Station).ToLower(),StationAgainst);
  return Out;
 }
 OutBest=Best;
 const FVector2D C(CX,CZ),At(B.X,B.Z),V=At-C;const double D=V.Size();
 FString Where;
 const FMark* By=nullptr;double ByM=8;
 for(const FMark& Mk:Marks){const double M=FVector2D::Distance(FVector2D(Mk.X,Mk.Z),At);if(M<ByM&&!Mk.Name.IsEmpty()){ByM=M;By=&Mk;}}
 if(By)Where=TEXT("by ")+By->Name;
 else if(D<5)Where=TEXT("in the middle of it");
 else
 {
  const FMark* Toward=nullptr;double Cos=0;
  for(const FMark& Mk:Marks)
  {
   const FVector2D U=FVector2D(Mk.X,Mk.Z)-C;if(U.Size()<1||Mk.Name.IsEmpty())continue;
   const double K=FVector2D::DotProduct(U,V)/(U.Size()*D);
   if(FMath::Abs(K)>FMath::Abs(Cos)){Cos=K;Toward=&Mk;}
  }
  if(Toward&&Cos>.7)Where=FString::Printf(TEXT("on the side toward %s, about %d paces from the middle"),*Toward->Name,Paces(D));
  else if(Toward&&Cos<-.7)Where=FString::Printf(TEXT("on the side away from %s, about %d paces from the middle"),*Toward->Name,Paces(D));
  else Where=FString::Printf(TEXT("about %d paces out from the middle"),Paces(D));
 }
 return Head+FString::Printf(TEXT("highest %s. There it reads %s %s."),*Where,*S47Geiger::Ratio(B.Cpm,bStation?Station:FMath::Max(1,Low)).ToLower(),*Against);
}
FString FS47GeigerSurvey::Close(int32 Station,const TArray<FMark>& Marks,FHot* OutHot,bool bKeepWalk)
{
 FString Out;
 LastWalkPlace.Reset();EvictedPlace.Reset();LastWalkNight=0;
 if(Active()&&Ready())
 {
  if(bKeepWalk)
  {
   FWalk W;W.Place=PlaceId;W.Title=Title;W.Night=SurveyNight;
   for(const FReading& R:Now)if(W.Pts.Num()<S47Geiger::MaxWalkPts)W.Pts.Add(FVector2D(FMath::RoundToDouble(R.X*10.)/10.,FMath::RoundToDouble(R.Z*10.)/10.));
   KeepWalk(W);
  }
  int32 Best=-1;bool bClimbed=false;
  Out=Line(Title,CentreX,CentreZ,Now,Station,Marks,Best,bClimbed);
  if(bClimbed&&Best>=0&&OutHot)
  {
   OutHot->Place=PlaceId;OutHot->Title=Title;OutHot->Night=SurveyNight;OutHot->X=Now[Best].X;OutHot->Z=Now[Best].Z;OutHot->Cpm=Now[Best].Cpm;
  }
 }
 Drop();
 return Out;
}
const FS47GeigerSurvey::FWalk* FS47GeigerSurvey::WalkFor(const FString& Place) const
{
 for(const FWalk& W:Kept2)if(W.Place==Place)return &W;
 return nullptr;
}
void FS47GeigerSurvey::KeepWalk(const FWalk& W)
{
 if(W.Place.IsEmpty()||W.Pts.Num()<S47Geiger::MinReadings)return;
 for(int32 I=Kept2.Num()-1;I>=0;--I)if(Kept2[I].Place==W.Place)Kept2.RemoveAt(I);
 Kept2.Add(W);LastWalkPlace=W.Place;LastWalkNight=W.Night;
 while(Kept2.Num()>S47Geiger::MaxWalkPlaces){EvictedPlace=Kept2[0].Place;Kept2.RemoveAt(0);}
}
const FS47GeigerSurvey::FHot* FS47GeigerSurvey::HotNear(double X,double Z,int32 Night,double Within) const
{
 const FHot* Best=nullptr;double BestM=Within;
 for(const FHot& H:Kept)
 {
  if(H.Night!=Night&&H.Night!=Night-1)continue;
  const double M=FVector2D::Distance(FVector2D(H.X,H.Z),FVector2D(X,Z));
  if(M<=BestM){BestM=M;Best=&H;}
 }
 return Best;
}
void FS47GeigerSurvey::Keep(const FHot& H)
{
 if(H.Place.IsEmpty())return;
 Kept.Add(H);
 while(Kept.Num()>MaxHots)Kept.RemoveAt(0);
}
void FS47GeigerSurvey::Reset()
{
 Drop();Kept.Reset();Kept2.Reset();LastWalkPlace.Reset();EvictedPlace.Reset();LastWalkNight=0;StationCpm=-1;StationAt=-1;SleeveFrom=-1;SleeveKey.Empty();SleeveAt=-1;FragA=0;FragFrom=-1;StationHeld=SleeveHeld=0;
}
S47J::FObj FS47GeigerSurvey::Save() const
{
 if(Kept.IsEmpty()&&Kept2.IsEmpty()&&StationCpm<0&&SleeveFrom<0&&SleeveKey.IsEmpty()&&FragFrom<0)return nullptr;
 const S47J::FObj O=S47J::New();
 if(StationCpm>=0){S47J::Set(O,TEXT("station"),StationCpm);S47J::Set(O,TEXT("stationAt"),StationAt);}
 if(SleeveFrom>=0)S47J::Set(O,TEXT("sleeveFrom"),SleeveFrom);
 if(!SleeveKey.IsEmpty()){S47J::Set(O,TEXT("sleeveKey"),SleeveKey);S47J::Set(O,TEXT("sleeveAt"),SleeveAt);}
 if(FragFrom>=0){S47J::Set(O,TEXT("frag"),double(FragA));S47J::Set(O,TEXT("fragFrom"),FragFrom);}
 if(!Kept.IsEmpty())
 {
  TArray<TSharedPtr<FJsonValue>> Rows;
  for(const FHot& H:Kept)
  {
   const S47J::FObj R=S47J::New();
   S47J::Set(R,TEXT("key"),H.Key);S47J::Set(R,TEXT("place"),H.Place);S47J::Set(R,TEXT("title"),H.Title);S47J::Set(R,TEXT("night"),H.Night);
   S47J::Set(R,TEXT("x"),H.X);S47J::Set(R,TEXT("z"),H.Z);S47J::Set(R,TEXT("cpm"),H.Cpm);
   Rows.Add(MakeShared<FJsonValueObject>(R));
  }
  O->SetArrayField(TEXT("hots"),Rows);
 }
 if(!Kept2.IsEmpty()) // N-70 (optional)
 {
  TArray<TSharedPtr<FJsonValue>> Rows;
  for(const FWalk& W:Kept2)
  {
   const S47J::FObj R=S47J::New();
   S47J::Set(R,TEXT("place"),W.Place);S47J::Set(R,TEXT("title"),W.Title);S47J::Set(R,TEXT("night"),W.Night);
   TArray<double> Flat;for(const FVector2D& P:W.Pts){Flat.Add(P.X);Flat.Add(P.Y);}
   S47J::Set(R,TEXT("pts"),Flat);
   Rows.Add(MakeShared<FJsonValueObject>(R));
  }
  O->SetArrayField(TEXT("walks"),Rows);
 }
 return O;
}
void FS47GeigerSurvey::Load(const S47J::FObj& Saved)
{
 Reset();
 if(!Saved.IsValid())return;
 const auto Finite=[](double V,double D){return FMath::IsFinite(V)?V:D;};
 if(S47J::Has(Saved,TEXT("station"))){StationCpm=FMath::Clamp(S47J::Int(Saved,TEXT("station")),0,100000);StationAt=Finite(S47J::Num(Saved,TEXT("stationAt"),-1),-1);}
 SleeveFrom=Finite(S47J::Num(Saved,TEXT("sleeveFrom"),-1),-1);
 SleeveKey=S47J::Str(Saved,TEXT("sleeveKey")).Left(64);SleeveAt=Finite(S47J::Num(Saved,TEXT("sleeveAt"),-1),-1);
 FragFrom=Finite(S47J::Num(Saved,TEXT("fragFrom"),-1),-1);FragA=FMath::Clamp(float(Finite(S47J::Num(Saved,TEXT("frag")),0)),0.f,1.f);
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(Saved,TEXT("hots")))
 {
  const TSharedPtr<FJsonObject>* RO=nullptr;if(!V.IsValid()||!V->TryGetObject(RO)||!RO)continue;
  const S47J::FObj R=*RO;
  FHot H;H.Key=S47J::Str(R,TEXT("key")).Left(96);H.Place=S47J::Str(R,TEXT("place")).Left(64);H.Title=S47J::Str(R,TEXT("title")).Left(80);
  H.Night=FMath::Clamp(S47J::Int(R,TEXT("night")),0,100000);H.X=Finite(S47J::Num(R,TEXT("x")),0);H.Z=Finite(S47J::Num(R,TEXT("z")),0);H.Cpm=FMath::Clamp(S47J::Int(R,TEXT("cpm")),0,1000000);
  Keep(H);
 }
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(Saved,TEXT("walks"))) // N-70 (optional: an older save has none)
 {
  const TSharedPtr<FJsonObject>* RO=nullptr;if(!V.IsValid()||!V->TryGetObject(RO)||!RO)continue;
  const S47J::FObj R=*RO;
  FWalk W;W.Place=S47J::Str(R,TEXT("place")).Left(64);W.Title=S47J::Str(R,TEXT("title")).Left(80);W.Night=FMath::Clamp(S47J::Int(R,TEXT("night")),0,100000);
  const TArray<double> Flat=S47J::Nums(R,TEXT("pts"));
  for(int32 I=0;I+1<Flat.Num()&&W.Pts.Num()<S47Geiger::MaxWalkPts;I+=2)if(FMath::IsFinite(Flat[I])&&FMath::IsFinite(Flat[I+1])&&FMath::Abs(Flat[I])<1e6&&FMath::Abs(Flat[I+1])<1e6)W.Pts.Add(FVector2D(Flat[I],Flat[I+1]));
  KeepWalk(W);
 }
 LastWalkPlace.Reset();EvictedPlace.Reset();LastWalkNight=0;
}

// ---------------------------------------------------------------- self-test
bool FS47GeigerSurvey::SelfTest(TArray<FString>& Lines)
{
 using namespace S47Geiger;
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s GEIGER-USE: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 { // the ground's own background: low, seeded, smooth, never the same two seeds over
  // points far apart (more than a cell between them), so that what is asked is the spread over the land, not one cell's slope
  bool bRange=true,bSmooth=true;double Sum=0,Lo=1,Hi=0,Apart=0;
  for(int32 I=0;I<60;++I)
  {
   const double X=-15000+I*1013.7,Z=9000-I*731.3;const float B=Background(47,X,Z);
   bRange&=B>=.010f&&B<=.028f;bSmooth&=FMath::Abs(B-Background(47,X+3,Z))<.001f;
   Sum+=B;Lo=FMath::Min(Lo,double(B));Hi=FMath::Max(Hi,double(B));Apart=FMath::Max(Apart,double(FMath::Abs(B-Background(48,X,Z))));
  }
  const double Mean=Sum/60;
  Check(bRange&&bSmooth&&Mean>.012&&Mean<.026&&Hi-Lo>.002&&Apart>.001&&Background(47,820,-1440)==Background(47,820,-1440),
   TEXT("background per stretch of land is low (.010-.028), varies over the land, smooth step to step, the seed's own"));
 }
 { // the causes: unknown over and halving in two days; transmitter and equipment nothing
  const float U0=CauseDose(TEXT("unknown"),0),U2=CauseDose(TEXT("unknown"),48),U4=CauseDose(TEXT("unknown"),96);
  Check(U0>.2f&&FMath::IsNearlyEqual(U2,U0*.5f,.001f)&&FMath::IsNearlyEqual(U4,U0*.25f,.001f)&&CauseDose(TEXT("transmitter"),0)==0&&CauseDose(TEXT("equipment"),0)==0&&CauseDose(FString(),0)==0&&CauseDose(TEXT("unknown"),-1)==0,
   TEXT("the unknown cause is over the ground and halves every 48 h; a transmitter and the station's equipment add nothing outside"));
 }
 { // N-64: the body keeps: falling over three nights, gone after; the switch at 0 is the sleeve's hour
  const float B0=BodyDose(60,true),B1=BodyDose(24*3600.,true),B2=BodyDose(48*3600.,true),B3=BodyDose(72*3600.,true),B4=BodyDose(80*3600.,true);
  Check(B0>B1&&B1>B2&&B2>B3&&B3>0.f&&B4==0.f&&BodyDose(-1,true)==0.f&&B2>.03f,TEXT("N-64 the body reads over background and falls: 60 s > 24 h > 48 h > 72 h > 0, gone by 80 h, still well over the ground at two nights"));
  bool bOff=true;for(const double T:{0.,60.,1800.,3599.,3600.,7200.,-5.})bOff&=BodyDose(T,false)==SleeveDose(T);
  Check(bOff&&BodyDose(4*3600.,false)==0.f&&BodyWindow(false)==SleeveFor,TEXT("N-64 s47.geiger.BodyKeeps 0 is exactly the sleeve's hour"));
 }
 { // N-64 (review): a survey point and the station background never hold the body's excess, whatever the body reads at its most
  bool bSame=true;
  for(const double Since:{0.,30.,3000.,20*3600.,60*3600.})
   for(const bool bHeld:{false,true})
   {
    const float Ground=.02f,Places=.12f;
    const float OffDose=Ground+SleeveDose(Since);                                   // the cvar at 0: the hour's clothes only
    const float OnDose=Ground+BodyReadAt(Since,bHeld,true)+Places;                  // the cvar at 1: held still beside the chair or cot
    bSame&=FMath::IsNearlyEqual(FMath::Max(0.f,OnDose-Excess(Since,bHeld,true,Places)),OffDose,1e-5f);
    bSame&=FMath::IsNearlyEqual(FMath::Max(.005f,OnDose-BodyReadAt(Since,bHeld,true)-Places),FMath::Max(.005f,OffDose-SleeveDose(Since)),1e-5f);
    bSame&=FMath::IsNearlyEqual(Excess(Since,bHeld,false,Places),0.f,1e-5f);
   }
  Check(bSame&&Excess(0,true,true,0)>=0.f&&FMath::IsNearlyEqual(Excess(0,true,true,0),BodyDose(0,true)-SleeveDose(0),1e-5f),TEXT("N-64 a survey point and the station background at the body's most equal what the cvar at 0 reads (no excess in either)"));
 }
 { // N-70: the walk kept at a place: to 0.1 m, saved and read back, six places, the latest of a place; stones tick a little within 0.6 m only
  FS47GeigerSurvey S;FRandomStream R(3);
  const auto Walk=[&](const FString& Id,int32 Night,double Off){S.Start(Id,TEXT("t"),0,0,Night);for(int32 I=0;I<9;++I)S.Log(Off+I*3.04+.013,I*.37-.021,50,I);FHot H;return S.Close(40,{},&H,true);};
  Walk(TEXT("a"),3,0);
  const bool bOne=S.Walks().Num()==1&&S.WalkFor(TEXT("a"))&&S.WalkFor(TEXT("a"))->Pts.Num()==9&&S.LastWalkPlace==TEXT("a")&&S.LastWalkNight==3&&FMath::IsNearlyEqual(S.WalkFor(TEXT("a"))->Pts[1].X,3.1,1e-9)&&FMath::IsNearlyEqual(S.WalkFor(TEXT("a"))->Pts[1].Y,.3,1e-9);
  Walk(TEXT("a"),5,1);bool bLatest=S.Walks().Num()==1&&S.WalkFor(TEXT("a"))->Night==5;
  for(int32 I=0;I<7;++I)Walk(FString::Printf(TEXT("p%d"),I),6+I,0);
  const bool bCap=S.Walks().Num()==S47Geiger::MaxWalkPlaces&&!S.WalkFor(TEXT("a"))&&S.WalkFor(TEXT("p6"))&&S.EvictedPlace==TEXT("p0");
  const S47J::FObj Saved=S.Save();FS47GeigerSurvey Back;Back.Load(S47J::Read(S47J::Write(Saved)));
  bool bSame=Back.Walks().Num()==S.Walks().Num();
  for(int32 I=0;bSame&&I<S.Walks().Num();++I){const FWalk& A=S.Walks()[I];const FWalk& B=Back.Walks()[I];bSame&=A.Place==B.Place&&A.Night==B.Night&&A.Pts.Num()==B.Pts.Num();for(int32 K=0;bSame&&K<A.Pts.Num();++K)bSame&=FMath::IsNearlyEqual(A.Pts[K].X,B.Pts[K].X,1e-6)&&FMath::IsNearlyEqual(A.Pts[K].Y,B.Pts[K].Y,1e-6);}
  FS47GeigerSurvey Plain;Plain.Start(TEXT("a"),TEXT("t"),0,0,3);for(int32 I=0;I<9;++I)Plain.Log(I*3.04,0,50,I);FHot H;Plain.Close(40,{},&H);
  Check(bOne&&bLatest&&bCap&&bSame&&Plain.Walks().Num()==0&&FS47GeigerSurvey().Save()==nullptr,TEXT("N-70 a survey is kept as a walk (to 0.1 m, the latest of a place, six places) only when asked, and read back from a save"));
  Check(StoneDose(0)==StoneTickMax&&StoneDose(.3)>0.f&&StoneDose(.3)<StoneDose(.1)&&StoneDose(StoneReachM)==0.f&&StoneDose(1.)==0.f&&StoneDose(-1.)==StoneTickMax&&StoneDose(NAN)==0.f&&StoneTickMax<.07f,
   TEXT("N-70 held over a stone the counter ticks a little over background (below the climbing mark) and nothing 0.6 m off"));
 }
 { // always a little noise, and about right
  FRandomStream R(1114);TSet<int32> Seen;double Sum=0;
  for(int32 I=0;I<200;++I){const int32 C=Cpm(.015f,R,15);Seen.Add(C);Sum+=C;}
  const double Mean=Sum/200,Want=Cps(.015f)*60;
  Check(Seen.Num()>4&&FMath::Abs(Mean-Want)<Want*.12&&Cpm(0.f,R,15)>=0,TEXT("a count is a Poisson draw: never twice the same, right on average"));
 }
 { // a survey over a hot spot finds it, near enough, and names it by a landmark
  FRandomStream R(7);const FVector2D Hot(12,-6);
  FS47GeigerSurvey S;S.Start(TEXT("land:wash"),TEXT("the dry wash"),0,0,3);
  for(int32 I=0;I<12;++I)for(int32 J=0;J<3;++J)
  {
   const FVector2D P(-15+I*3.,-9+J*6.);const double D=FVector2D::Distance(P,Hot);
   S.Log(P.X,P.Y,Cpm(.015f+.3f/float(1.+FMath::Square(D/4.)),R,15),3600.*(I*3+J));
  }
  const bool bReady=S.Ready()&&S.Count()==36;
  TArray<FMark> Marks={{TEXT("the truck"),13,-5},{TEXT("the old house"),300,-150}};
  FHot H;const FString L=S.Close(40,Marks,&H);
  Check(bReady&&!S.Active()&&L.Contains(TEXT("highest by the truck"))&&L.Contains(TEXT("the background at the station"))&&FVector2D::Distance(FVector2D(H.X,H.Z),Hot)<=4.5&&H.Night==3&&H.Place==TEXT("land:wash"),
   FString::Printf(TEXT("a walked survey finds the hot spot within a step or so and the notebook names it by a landmark (%s)"),*L));
  TArray<FMark> Far={{TEXT("the old house"),300,-150}};int32 Best=-1;bool bUp=false;
  TArray<FReading> Rs;FRandomStream R2(7);
  for(int32 I=0;I<12;++I)for(int32 J=0;J<3;++J){const FVector2D P(-15+I*3.,-9+J*6.);Rs.Add({P.X,P.Y,Cpm(.015f+.3f/float(1.+FMath::Square(FVector2D::Distance(P,Hot)/4.)),R2,15),0});}
  const FString L2=Line(TEXT("the dry wash"),0,0,Rs,-1,Far,Best,bUp);
  Check(bUp&&L2.Contains(TEXT("on the side toward the old house"))&&L2.Contains(TEXT("the lowest I got here")),TEXT("without a landmark by it: toward one, in paces, against the lowest there when the station has no background yet"));
  S.Keep([&]{FHot K=H;K.Key=TEXT("geiger-survey.land:wash.n3");return K;}());
  Check(S.HotNear(H.X+2,H.Z,3)&&S.HotNear(H.X,H.Z+2,4)&&!S.HotNear(H.X+4,H.Z,3)&&!S.HotNear(H.X,H.Z,5),TEXT("a jar within 3 m of the hot spot, that night or the next, is taken from it"));
  const S47J::FObj Saved=S.Save();FS47GeigerSurvey Back;Back.Load(S47J::Read(S47J::Write(Saved)));
  Check(Back.Hots().Num()==1&&Back.Hots()[0].Key==TEXT("geiger-survey.land:wash.n3")&&FMath::IsNearlyEqual(Back.Hots()[0].X,H.X)&&FS47GeigerSurvey().Save()==nullptr,TEXT("the hot spots are saved (optional)"));
 }
 { // flat ground: no hot spot, and it says so
  FRandomStream R(9);FS47GeigerSurvey S;S.Start(TEXT("land:mast"),TEXT("the windmill"),0,0,4);
  for(int32 I=0;I<20;++I)S.Log(I*3.,0,Cpm(Background(47,I*3.,0),R,15),I);
  FHot H;const FString L=S.Close(40,{},&H);
  Check(L.Contains(TEXT("no higher in one place than another"))&&H.Place.IsEmpty(),FString::Printf(TEXT("a transmitter's or plain ground gives no hot spot: the numbers only wander (%s)"),*L));
  FS47GeigerSurvey Few;Few.Start(TEXT("p"),TEXT("t"),0,0,1);for(int32 I=0;I<4;++I)Few.Log(I*5.,0,40,I);
  Check(!Few.Ready()&&Few.Close(40,{},&H).IsEmpty()&&!Few.Log(0,0,40,0),TEXT("too few readings say nothing"));
 }
 { // the bench: falling with the days for what the unknown left, flat for the rest
  using namespace S47Samples;
  const float R0=JarDose(EKind::Soil,ETrace::Ring,2,false),R4=JarDose(EKind::Soil,ETrace::Ring,98,false),Hot=JarDose(EKind::Soil,ETrace::Ring,2,true);
  Check(R4<R0*.3f&&Hot>R0*1.5f&&JarDose(EKind::Soil,ETrace::Ordinary,2,true)==0&&JarDose(EKind::Soil,ETrace::Ordinary,98,false)==0&&JarDose(EKind::Hair,ETrace::Carcass,2,false)==JarDose(EKind::Hair,ETrace::Carcass,200,false)
   &&JarDose(EKind::Hair,ETrace::Carcass,2,false)>0&&JarDose(EKind::Soil,ETrace::Marked,98,false)<JarDose(EKind::Soil,ETrace::Marked,2,false),
   TEXT("held to a jar: ring and marked ground fall over the days, a carcass is a little over and flat, plain ground nothing"));
  Check(SleeveDose(60)>.1f&&SleeveDose(3000)<SleeveDose(60)&&SleeveDose(SleeveFor)==0&&SleeveDose(-1)==0,TEXT("the sleeve is over background the first hour after coming to, and then not"));
 }
 Check(Ratio(40,40)==TEXT("about the same as")&&Ratio(85,40)==TEXT("about twice")&&Ratio(2000,40)==TEXT("far over")&&Clock(3600*13+60*5)==TEXT("13:05"),TEXT("readings are told against another, not as a verdict"));
 { // no word Freeform keeps out
  const FString Lint=S47Dossier::LintWords(Words());bool bNo=Lint.IsEmpty();
  for(const FString& W:Words()){const FString L=W.ToLower();bNo&=!L.Contains(TEXT("alien"))&&!L.Contains(TEXT("ufo"));}
  Check(bNo,TEXT("the counter's words pass the word check")+(Lint.IsEmpty()?FString():TEXT(": ")+Lint));
 }
 return OK;
}
