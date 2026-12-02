#include "S47TakenGlimpse.h"
#include "S47Aftermath.h"
#include "S47Album.h"
#include "S47Audio.h"
#include "S47FieldCamera.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Image.h"
#include "S47IndoorDread.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Taken.h"
#include "S47Dread30.h"
#include "S47Thoughts.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "SS47AwayOverlay.h"
#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Math/RandomStream.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TakenGlimpse,Log,All);

// HORROR-IDEAS-20261106-10 (S47TakenGlimpse.h): after a taking, one smeared frame on the next film developed, or a smeared picture in the next sleep.
static TAutoConsoleVariable<int32> CVarHorrorGlimpse(TEXT("s47.horror.Glimpse"),1,TEXT("HORROR-IDEAS-10: after a taking, most times, the next film developed at SARO's wet bench has one smeared frame more than was exposed (a light, a shape; never clear, never paid), or the next sleep shows such a picture for two seconds in the dark. 1 on, 0 off, 2 always (and the film whenever the camera is had)."),ECVF_Default);

// DREAD-HOLE-20261202 (S47TakenGlimpse.h): the empty chair.
static TAutoConsoleVariable<int32> CVarDreadEmptyChair(TEXT("s47.dread.EmptyChair"),1,TEXT("DREAD-HOLE-20261202: from week 3, after a minute at a console at SARO, a frame of the control room is taken from outside the north window; it comes out with the next film developed, dated that minute: the room lit, the chair empty. At most two a game. 0 = none."),ECVF_Default);

bool FS47TakenGlimpse::On(){return CVarHorrorGlimpse.GetValueOnAnyThread()!=0;}
bool FS47TakenGlimpse::ChairOn(){return CVarDreadEmptyChair.GetValueOnAnyThread()!=0;}
bool FS47TakenGlimpse::Always(){return CVarHorrorGlimpse.GetValueOnAnyThread()==2;}

namespace S47TakenGlimpseLocal
{
 uint32 Mix(uint32 H){H^=H>>16;H*=0x7feb352dU;H^=H>>15;H*=0x846ca68bU;H^=H>>16;return H;}
 double Unit(int32 S,uint32 Salt){return double(Mix(uint32(S)*0x9E3779B1U+Salt*0x85EBCA77U+0x2F1U))/4294967296.;}
 // A separable box blur of radius Rad along x (bAlongX) or y, in place (Tmp is scratch of the same size).
 void Box(TArray<float>& L,TArray<float>& Tmp,int32 W,int32 H,int32 Rad,bool bAlongX)
 {
  if(Rad<=0)return;
  const int32 Lines=bAlongX?H:W,Len=bAlongX?W:H;
  for(int32 A=0;A<Lines;++A)
  {
   const auto At=[&](int32 K){return bAlongX?A*W+K:K*W+A;};
   double Sum=0;int32 Count=0;
   for(int32 K=0;K<=FMath::Min(Rad,Len-1);++K){Sum+=L[At(K)];++Count;}
   for(int32 K=0;K<Len;++K)
   {
    Tmp[At(K)]=float(Sum/FMath::Max(1,Count));
    const int32 Out=K-Rad,In=K+Rad+1;
    if(Out>=0){Sum-=L[At(Out)];--Count;}
    if(In<Len){Sum+=L[At(In)];++Count;}
   }
  }
  Swap(L,Tmp);
 }
 void Blob(TArray<float>& L,int32 W,int32 H,double Cx,double Cy,double Sig,double Amp)
 {
  if(Sig<=0)return;
  const int32 X0=FMath::Max(0,int32(Cx-3*Sig)),X1=FMath::Min(W-1,int32(Cx+3*Sig)),Y0=FMath::Max(0,int32(Cy-3*Sig)),Y1=FMath::Min(H-1,int32(Cy+3*Sig));
  const double K=1./(2.*Sig*Sig);
  for(int32 Y=Y0;Y<=Y1;++Y)for(int32 X=X0;X<=X1;++X)L[Y*W+X]+=float(Amp*FMath::Exp(-(FMath::Square(X-Cx)+FMath::Square(Y-Cy))*K));
 }
}

FS47TakenGlimpse::~FS47TakenGlimpse()
{
 if(!IsEngineExitRequested())EndFlash(true);
}

// ---------------------------------------------------------------- the pure rules
FS47TakenGlimpse::EWay FS47TakenGlimpse::WayFor(double RollAny,double RollFilm,bool bCamera,bool bAlways)
{
 if(!bAlways&&RollAny>=Share)return EWay::None;
 if(bCamera&&(bAlways||RollFilm<FilmShare))return EWay::Film;
 return EWay::Dream;
}

double FS47TakenGlimpse::FlashAlpha(double T,bool bCalmFlash)
{
 if(!FMath::IsFinite(T)||T<=0||T>=FlashSecs)return 0;
 const double Peak=bCalmFlash?.4:.55,In=.35,OutFrom=1.45;
 double A=T<In?Peak*FMath::SmoothStep(0.,In,T):T<OutFrom?Peak:Peak*(1.-FMath::SmoothStep(OutFrom,FlashSecs,T));
 // twice it comes up hard for a breath, once it nearly goes: a picture that will not hold still
 if(!bCalmFlash){if((T>=.62&&T<.68)||(T>=1.06&&T<1.11))A=.85;else if(T>=.9&&T<.95)A*=.3;}
 return FMath::Clamp(A,0.,1.);
}

void FS47TakenGlimpse::Picture(int32 PicSeed,int32 W,int32 H,TArray<FColor>& Out)
{
 using namespace S47TakenGlimpseLocal;
 W=FMath::Clamp(W,16,1280);H=FMath::Clamp(H,10,800);
 FRandomStream R(PicSeed&0x7fffffff);
 const double Sc=W/640.;
 TArray<float> L,Tmp;L.SetNumUninitialized(W*H);Tmp.SetNumUninitialized(W*H);
 const int32 Kind=R.RandRange(0,2);
 // The night: near black, the ground's edge some way down and a shade over the sky, mottled (nothing in it that reads as a thing).
 const double Hz=H*R.FRandRange(.60f,.74f);
 constexpr int32 GX=10,GY=6;
 double Coarse[(GX+1)*(GY+1)];
 for(double& C:Coarse)C=R.FRand();
 for(int32 Y=0;Y<H;++Y)for(int32 X=0;X<W;++X)
 {
  double V=5.+3.*Y/H;
  if(Y>Hz)
  {
   const double Fx=double(X)/W*GX,Fy=double(Y)/H*GY;
   const int32 Ix=FMath::Min(int32(Fx),GX-1),Iy=FMath::Min(int32(Fy),GY-1);
   const double Tx=Fx-Ix,Ty=Fy-Iy;
   const double A=FMath::Lerp(Coarse[Iy*(GX+1)+Ix],Coarse[Iy*(GX+1)+Ix+1],Tx),B=FMath::Lerp(Coarse[(Iy+1)*(GX+1)+Ix],Coarse[(Iy+1)*(GX+1)+Ix+1],Tx);
   V=8.+7.*FMath::Lerp(A,B,Ty);
  }
  L[Y*W+X]=float(V);
 }
 const double Cx=W*R.FRandRange(.30f,.70f);
 int32 BlurX=FMath::RoundToInt(3*Sc),BlurY=FMath::RoundToInt(3*Sc);
 if(Kind==0)
 {
  // a light, dragged across the frame as the camera moved: a bright head, a tail that thins, a wide soft glow and a ghost of it
  const double Ph=R.FRandRange(0.f,6.28f),Cy=Hz-H*R.FRandRange(.12f,.35f),Ang=R.FRandRange(-.9f,.9f)+(R.FRand()<.5f?0.:PI),Ls=W*R.FRandRange(.08f,.22f);
  constexpr int32 Steps=28;
  for(int32 K=0;K<Steps;++K)
  {
   // the hand not steady: the drag wanders a little and the light swells and thins along it
   const double T=double(K)/(Steps-1),Wob=FMath::Sin(T*PI*2.3+Ph)*3.5*Sc;
   Blob(L,W,H,Cx+FMath::Cos(Ang)*Ls*T-FMath::Sin(Ang)*Wob,Cy+FMath::Sin(Ang)*Ls*T+FMath::Cos(Ang)*Wob,4.*Sc*(1.+.9*T),180.*(1.-.65*T)*(.75+.25*FMath::Sin(T*9.+Ph)));
  }
  Blob(L,W,H,Cx,Cy,38.*Sc,26.);
  Blob(L,W,H,W-Cx*.9,H-Cy*.9,10.*Sc,14.);
  BlurX=FMath::RoundToInt(5*Sc);BlurY=FMath::RoundToInt(4*Sc);
 }
 else if(Kind==1)
 {
  // a glow, and in front of it something upright and darker, many times taller than it is wide, no head and no limbs; smeared sideways
  const double Base=Hz+H*R.FRandRange(.01f,.05f),Tall=H*R.FRandRange(.28f,.40f),Half=Sc*R.FRandRange(9.f,13.f),Top=Base-Tall;
  Blob(L,W,H,Cx+Half*1.2,Top+Tall*.3,34.*Sc,110.);
  Blob(L,W,H,Cx+Half*1.2,Top+Tall*.3,80.*Sc,24.);
  for(int32 Y=FMath::Max(0,int32(Top-Half));Y<=FMath::Min(H-1,int32(Base));++Y)for(int32 X=FMath::Max(0,int32(Cx-2*Half));X<=FMath::Min(W-1,int32(Cx+2*Half));++X)
  {
   const double Dx=FMath::Abs(X-Cx)/Half,Dy=Y<Top?(Top-Y)/Half:0.;
   const double In=1.-FMath::SmoothStep(.7,1.3,FMath::Sqrt(Dx*Dx+Dy*Dy));
   L[Y*W+X]*=float(1.-.85*In);
  }
  BlurX=FMath::RoundToInt(9*Sc);BlurY=FMath::RoundToInt(2*Sc);
 }
 else
 {
  // light coming down in a cone onto the ground, a pool of it, and something dark standing in the pool
  const double Pool=Hz+H*R.FRandRange(.06f,.14f);
  for(int32 Y=0;Y<=FMath::Min(H-1,int32(Pool));++Y)
  {
   const double K=Y/FMath::Max(1.,Pool),Half=FMath::Lerp(6.*Sc,60.*Sc,K),I=FMath::Lerp(12.,70.,K);
   for(int32 X=FMath::Max(0,int32(Cx-Half*1.6));X<=FMath::Min(W-1,int32(Cx+Half*1.6));++X)
    L[Y*W+X]+=float(I*(1.-FMath::SmoothStep(.4,1.6,FMath::Abs(X-Cx)/Half)));
  }
  for(int32 Y=FMath::Max(0,int32(Pool-14*Sc));Y<=FMath::Min(H-1,int32(Pool+14*Sc));++Y)for(int32 X=FMath::Max(0,int32(Cx-70*Sc));X<=FMath::Min(W-1,int32(Cx+70*Sc));++X)
  {
   const double E=FMath::Sqrt(FMath::Square((X-Cx)/(70*Sc))+FMath::Square((Y-Pool)/(14*Sc)));
   L[Y*W+X]+=float(90.*(1.-FMath::SmoothStep(.4,1.,E)));
  }
  const double Half=6.*Sc,Tall=46.*Sc,Off=R.FRandRange(-20.f,20.f)*Sc;
  for(int32 Y=FMath::Max(0,int32(Pool-Tall));Y<=FMath::Min(H-1,int32(Pool));++Y)for(int32 X=FMath::Max(0,int32(Cx+Off-2*Half));X<=FMath::Min(W-1,int32(Cx+Off+2*Half));++X)
   L[Y*W+X]*=float(1.-.75*(1.-FMath::SmoothStep(.6,1.4,FMath::Abs(X-Cx-Off)/Half)));
  BlurX=FMath::RoundToInt(8*Sc);BlurY=FMath::RoundToInt(8*Sc);
 }
 // smeared: three box passes each way are near enough a soft drag
 for(int32 Pass=0;Pass<3;++Pass){Box(L,Tmp,W,H,BlurX,true);Box(L,Tmp,W,H,BlurY,false);}
 Out.SetNumUninitialized(W*H);
 for(int32 I=0;I<W*H;++I)
 {
  const double V=FMath::Clamp(double(L[I]),0.,255.);
  Out[I]=FColor(uint8(FMath::Min(255.,V*.93)),uint8(FMath::Min(255.,V*.98)),uint8(V),255);
 }
 US47FieldCamera::FilmLook(Out,W,H,double(PicSeed&0xffff)+.5);
}

// ---------------------------------------------------------------- the game
FS47TakenGlimpse* FS47TakenGlimpse::Of(US47Main* M)
{
 return M&&M->IsFreeform()&&M->Freeform&&M->Freeform->IndoorDread?M->Freeform->IndoorDread->Glimpse():nullptr;
}

void FS47TakenGlimpse::Begin(const S47J::FObj& Saved)
{
 Stop();
 Way=EWay::None;OwedNight=Seed=Given=0;FrameClock=0;Place.Empty();Frames.Reset();
 ChairClock=ChairSat=0;ChairNight=Chairs=ChairSeed=0; // DREAD-HOLE-20261202
 if(!Saved.IsValid())return;
 Given=FMath::Max(0,S47J::Int(Saved,TEXT("given")));
 for(const FString& Id:S47J::Strs(Saved,TEXT("frames")))if(!Id.IsEmpty()&&Id.Len()<64&&Frames.Num()<8)Frames.Add(Id);
 // DREAD-HOLE-20261202: the empty chair owed, and how many there have been (an older save: none)
 ChairClock=S47J::Num(Saved,TEXT("chairClock"));if(!FMath::IsFinite(ChairClock)||ChairClock<0)ChairClock=0;
 ChairNight=FMath::Clamp(S47J::Int(Saved,TEXT("chairNight")),0,1000);Chairs=FMath::Clamp(S47J::Int(Saved,TEXT("chairs")),0,ChairMost);ChairSeed=S47J::Int(Saved,TEXT("chairSeed"));
 const FString Word=S47J::Str(Saved,TEXT("way"));
 const EWay Got=Word==TEXT("film")?EWay::Film:Word==TEXT("dream")?EWay::Dream:EWay::None;
 if(Got==EWay::None)return;
 Way=Got;OwedNight=FMath::Max(1,S47J::Int(Saved,TEXT("night")));Seed=S47J::Int(Saved,TEXT("seed"));
 FrameClock=FMath::Max(0.,S47J::Num(Saved,TEXT("clock")));Place=S47J::Str(Saved,TEXT("place")).Left(80);
}

void FS47TakenGlimpse::Stop()
{
 if(!IsEngineExitRequested())EndFlash(true);
}

S47J::FObj FS47TakenGlimpse::Save() const
{
 const auto O=S47J::New();
 if(Given>0)S47J::Set(O,TEXT("given"),Given);
 if(!Frames.IsEmpty())S47J::Set(O,TEXT("frames"),Frames);
 // DREAD-HOLE-20261202 (optional)
 if(ChairClock>0){S47J::Set(O,TEXT("chairClock"),ChairClock);S47J::Set(O,TEXT("chairSeed"),ChairSeed);}
 if(Chairs>0){S47J::Set(O,TEXT("chairs"),Chairs);S47J::Set(O,TEXT("chairNight"),ChairNight);}
 if(Way==EWay::None)return O;
 S47J::Set(O,TEXT("way"),Way==EWay::Film?TEXT("film"):TEXT("dream"));
 S47J::Set(O,TEXT("night"),OwedNight);S47J::Set(O,TEXT("seed"),Seed);S47J::Set(O,TEXT("clock"),FrameClock);
 if(!Place.IsEmpty())S47J::Set(O,TEXT("place"),Place);
 return O;
}

void FS47TakenGlimpse::Taken()
{
 using namespace S47TakenGlimpseLocal;
 if(!On()||!M||!M->Freeform)return;
 FS47FreeformSession* F=M->Freeform.Get();
 if(!F->RulesLive()&&!Always())return;
 const double Wake=F->Clock();
 const int32 S=int32(Mix(uint32(F->Seed())*0x9E3779B1U^uint32(FMath::FloorToDouble(FMath::Max(0.,Wake))))&0x7fffffff);
 const bool bCamera=M->FieldCamera&&M->FieldCamera->bHave;
 const EWay W=WayFor(Unit(S,1),Unit(S,2),bCamera,Always());
 if(W==EWay::None){UE_LOG(LogS47TakenGlimpse,Display,TEXT("S47: taken glimpse: none owed for this taking"));return;}
 Way=W;Seed=S;OwedNight=FS47FreeformSession::NightOf(Wake);
 // inside the gap: some twenty to forty minutes before the waking, and never before the last clock the player is sure of (a short
 // gap, Roswell's 35 minutes or a caller's own terms, would otherwise date the frame before the taking began)
 const double Safe=F->Taken?F->Taken->SafeAt():0.;
 FrameClock=FMath::Max(0.,Wake-FrameBack(Unit(S,3),Safe>0&&Safe<Wake?Wake-Safe:0.));
 FString Where=F->Taken?F->Taken->PlaceNow():FString();
 if(Where.IsEmpty())Where=TEXT("out there");
 Where[0]=FChar::ToUpper(Where[0]);
 Place=FString::Printf(TEXT("DAY %d / %s"),F->Day(),*Where.Left(60));
 UE_LOG(LogS47TakenGlimpse,Display,TEXT("S47: taken glimpse: %s owed (night %d, camera %s)"),Way==EWay::Film?TEXT("a frame on the next film"):TEXT("the next sleep"),OwedNight,bCamera?TEXT("had"):TEXT("not had"));
}

bool FS47TakenGlimpse::PutFrame(int32 After,const FString& Text,const FString& Where,double Clock,const TArray<FColor>& Px)
{
 TArray<FS47AlbumShot>& Shots=M->Night->Album->Data.Shots;
 FS47AlbumShot Shot;int32 Num=Shots.Num();
 do{Shot.Id=FString::Printf(TEXT("free%d@%d"),++Num,int32(FMath::FloorToDouble(Clock+.5)));}
 while(Shots.ContainsByPredicate([&Shot](const FS47AlbumShot& S){return S.Id==Shot.Id;}));
 Shot.Url=S47Image::ToDataUrl(Px,PrintW,PrintH,true,62);
 Shot.Clock=Clock;Shot.Place=Where;Shot.Text=Text;
 // in the developer with the frame it came out with: fixed and collected next, like any print
 Shot.LabStage=1;
 // never paid for: no chemicals or film on the weekly sheet (FS47FreeformSession::WeekPrintsIn, BenchChemicals), and its own frame on
 // the books so the roll left in the camera is what it was (as FS47Album's trip and trail frames and enlargements do)
 Shot.bExtraFrame=true;
 M->Night->Album->Data.FilmCapacity+=1;
 Shots.Insert(Shot,FMath::Clamp(After+1,0,Shots.Num()));
 Frames.Add(Shot.Id);
 while(Frames.Num()>8)Frames.RemoveAt(0);
 return true;
}

bool FS47TakenGlimpse::Tank(const FString& DevelopedId,FString& OutLine)
{
 const bool bFilm=On()&&Way==EWay::Film;
 const bool bChair=ChairOn()&&ChairClock>0; // DREAD-HOLE-20261202
 if((!bFilm&&!bChair)||!M||!M->Freeform||!M->Night||!M->Night->Album||DevelopedId.IsEmpty()||Frames.Contains(DevelopedId))return false;
 TArray<FS47AlbumShot>& Shots=M->Night->Album->Data.Shots;
 int32 At=Shots.IndexOfByPredicate([&DevelopedId](const FS47AlbumShot& S){return S.Id==DevelopedId;});
 if(At==INDEX_NONE)return false;
 if(bFilm)
 {
  // smeared, and dated by the camera's back on the night of the gap (as every Freeform frame is: S47Night's album Date)
  TArray<FColor> Px;Picture(Seed,PrintW,PrintH,Px);
  const FDateTime Date=M->Freeform->DateOfDay(1)+FTimespan::FromDays(FMath::Clamp(FMath::FloorToDouble(FrameClock/86400.),0.,36500.));
  US47FieldCamera::DataBack(Px,PrintW,PrintH,US47FieldCamera::DataBackText(Date));
  PutFrame(At,Caption(),Place,FrameClock,Px);++At;
  Way=EWay::None;OwedNight=0;++Given;
  UE_LOG(LogS47TakenGlimpse,Display,TEXT("S47: taken glimpse: frame %s put on the strip after %s (dated %s)"),*Frames.Last(),*DevelopedId,*US47FieldCamera::DataBackText(Date));
  // DREAD-HOLE-20261202 (s47.dread.QuietGap): the camera's back is a clock; dated inside a gap not yet measured, it measures it
  if(M->Freeform->Aftermath)M->Freeform->Aftermath->MeasureFrame(FrameClock);
 }
 if(bChair)
 {
  // DREAD-WIRE-20261202: the ledger had the chair on the night it was taken (StepChair); the frame is its payoff
  TArray<FColor> Px;ChairPicture(ChairSeed,PrintW,PrintH,Px);
  const FDateTime Date=M->Freeform->DateOfDay(1)+FTimespan::FromDays(FMath::Clamp(FMath::FloorToDouble(ChairClock/86400.),0.,36500.));
  US47FieldCamera::DataBack(Px,PrintW,PrintH,US47FieldCamera::DataBackText(Date));
  PutFrame(At,ChairCaption(ChairClock),FString::Printf(TEXT("DAY %d / SARO, OUTSIDE THE NORTH WINDOW"),FS47FreeformSession::NightOf(ChairClock)),ChairClock,Px);
  UE_LOG(LogS47TakenGlimpse,Display,TEXT("S47: dread: the empty chair, frame %s put on the strip after %s (dated %s)"),*Frames.Last(),*DevelopedId,*US47FieldCamera::DataBackText(Date));
  ChairClock=0;ChairSeed=0;
 }
 OutLine=bFilm&&bChair?TEXT("PHOTO LAB: Two frames more came out of the tank than you exposed."):TEXT("PHOTO LAB: One frame more came out of the tank than you exposed.");
 M->RequestAutosave();
 return true;
}

FString FS47TakenGlimpse::BenchLine(const FString& Id) const
{
 return Frames.Contains(Id)?FString(TEXT("You don't remember taking this one.")):FString();
}

void FS47TakenGlimpse::Slept(double Seconds)
{
 if(!On()||!M||!M->Freeform)return;
 FS47FreeformSession* F=M->Freeform.Get();
 if(!F->RulesLive()&&!Always())return;
 if(!DreamOnSleep(Way,OwedNight,FS47FreeformSession::NightOf(F->Clock()),Seconds))return;
 UE_LOG(LogS47TakenGlimpse,Display,TEXT("S47: taken glimpse: in the sleep (%s, owed since night %d)"),Way==EWay::Film?TEXT("the film was never developed"):TEXT("a dream"),OwedNight);
 Way=EWay::None;OwedNight=0;++Given;
 Flash();
 M->RequestAutosave();
}

void FS47TakenGlimpse::Flash()
{
 if(Overlay.IsValid()||!M||!GEngine||!GEngine->GameViewport)return;
 TArray<FColor> Px;Picture(Seed^0x1F2E,PicW,PicH,Px);
 UTexture2D* T=S47Image::FromPixels(Px,PicW,PicH);
 if(!T)return;
 Tex=T;
 // over everything, on black, as the time away's frames are shown (the overlay holds the picture)
 Overlay=SNew(SS47AwayOverlay);
 GEngine->GameViewport->AddViewportWidgetContent(Overlay.ToSharedRef(),26);
 Overlay->ShowFrame(T,0.,false);
 bCalm=M->Flow&&M->Flow->bCalmFlash;
 FlashFrom=FPlatformTime::Seconds();
 if(M->Audio){FS47Sound S;S.Gain=.2f;S.Rate=.55f;M->Audio->Sfx(TEXT("alienRadio"),S);}
 const TWeakPtr<uint8> Guard=Life;
 // by the wall clock: it runs its two seconds whatever holds the game
 Ticker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this,Guard](float)->bool
 {
  if(!Guard.IsValid())return false;
  const double Age=FPlatformTime::Seconds()-FlashFrom;
  if(Age>=FlashBlackSecs)
  {
   EndFlash(false);
   if(M)S47Thoughts::ThinkLine(M,TEXT("A light. I was dreaming."),TEXT("glimpse"));
   return false;
  }
  if(Overlay.IsValid())Overlay->ShowFrame(Tex.Get(),FlashAlpha(Age,bCalm),false);
  return true;
 }));
 UE_LOG(LogS47TakenGlimpse,Display,TEXT("S47: taken glimpse: the picture in the dark, %.1f s%s"),FlashSecs,bCalm?TEXT(" (calm flash)"):TEXT(""));
}

void FS47TakenGlimpse::EndFlash(bool bRemoveTicker)
{
 if(bRemoveTicker&&Ticker.IsValid())FTSTicker::RemoveTicker(Ticker);
 Ticker.Reset();
 if(Overlay.IsValid()&&GEngine&&GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
 Overlay.Reset();Tex.Reset();
}

// ---------------------------------------------------------------- DREAD-HOLE-20261202: the empty chair
bool FS47TakenGlimpse::ChairDue(bool bOn,int32 Night,double SatSecs,int32 Taken,int32 LastNight)
{
 return bOn&&Night>=ChairFirstNight&&SatSecs>=ChairSitSecs&&Taken<ChairMost&&(LastNight<=0||Night>=LastNight+ChairApart);
}

FString FS47TakenGlimpse::ChairCaption(double Clock)
{
 const int32 S=int32(FMath::Fmod(FMath::Max(0.,Clock),86400.));
 return FString::Printf(TEXT("I don't remember taking this. The control room from outside the north window at %02d:%02d: the lamps on, the chair empty. I was sitting in it then."),S/3600,(S/60)%60);
}

void FS47TakenGlimpse::ChairPicture(int32 PicSeed,int32 W,int32 H,TArray<FColor>& Out)
{
 using namespace S47TakenGlimpseLocal;
 W=FMath::Clamp(W,16,1280);H=FMath::Clamp(H,10,800);
 FRandomStream R(PicSeed&0x7fffffff);
 const double Sc=W/320.;
 TArray<float> L,Tmp;L.SetNumUninitialized(W*H);Tmp.SetNumUninitialized(W*H);
 // the window, a little off square to the lens (taken from out in the dark, not quite level)
 const double WX0=W*R.FRandRange(.18f,.24f),WX1=W*R.FRandRange(.76f,.82f),WY0=H*R.FRandRange(.14f,.20f),WY1=H*R.FRandRange(.78f,.84f);
 const double WW=WX1-WX0,WH=WY1-WY0;
 const double Desk=WY0+WH*.62,DeskTop=WY0+WH*.56;
 const double ChairX=WX0+WW*R.FRandRange(.42f,.58f),Turn=R.FRandRange(-.25f,.25f);
 for(int32 Y=0;Y<H;++Y)for(int32 X=0;X<W;++X)
 {
  double V;
  const bool bIn=X>=WX0&&X<WX1&&Y>=WY0&&Y<WY1;
  if(!bIn)
  {
   // the wall outside, only where the window's spill reaches it; the night beyond
   const double Dx=FMath::Max(0.,FMath::Max(WX0-X,X-WX1)),Dy=FMath::Max(0.,FMath::Max(WY0-Y,Y-WY1));
   V=4.+16.*FMath::Exp(-(Dx+Dy*1.4)/(22.*Sc));
  }
  else
  {
   // the room under the tubes: brightest at the ceiling, the back wall, the console's dark band, the floor
   const double U=(Y-WY0)/WH;
   V=U<.08?205.:U<.56?FMath::Lerp(185.,150.,(U-.08)/.48):U<.62?150.:FMath::Lerp(120.,95.,(U-.62)/.38);
   // the console: a dark band, three screens over it
   if(Y>=DeskTop&&Y<Desk+WH*.12)V=62.;
   for(int32 K=0;K<3;++K)
   {
    const double Sx=WX0+WW*(.16+.27*K),Sy=WY0+WH*.38;
    if(X>=Sx&&X<Sx+WW*.14&&Y>=Sy&&Y<Sy+WH*.17)V=X<Sx+WW*.012||X>Sx+WW*.128||Y<Sy+WH*.02||Y>Sy+WH*.15?48.:120.+30.*FMath::Sin((Y-Sy)*1.9);
   }
  }
  L[Y*W+X]=float(V);
 }
 // the chair in front of the console, empty: its back, its seat, the post and the base, darker than anything else in the room
 const auto Rect=[&](double X0,double Y0,double X1,double Y1,double V){for(int32 Y=FMath::Max(0,int32(Y0));Y<=FMath::Min(H-1,int32(Y1));++Y)for(int32 X=FMath::Max(0,int32(X0));X<=FMath::Min(W-1,int32(X1));++X)L[Y*W+X]=float(V);};
 const double BackW=WW*.075*(1.-FMath::Abs(Turn)),SeatW=WW*.10;
 Rect(ChairX-BackW*.5+Turn*WW*.03,WY0+WH*.50,ChairX+BackW*.5+Turn*WW*.03,WY0+WH*.66,28.);
 Rect(ChairX-SeatW*.5,WY0+WH*.66,ChairX+SeatW*.5,WY0+WH*.70,24.);
 Rect(ChairX-1.2*Sc,WY0+WH*.70,ChairX+1.2*Sc,WY0+WH*.80,30.);
 Rect(ChairX-SeatW*.6,WY0+WH*.80,ChairX+SeatW*.6,WY0+WH*.82,30.);
 // the window's own frame and its bars, black against the room
 const double Bar=FMath::Max(2.,4.*Sc);
 Rect(WX0,WY0,WX1,WY0+Bar,8.);Rect(WX0,WY1-Bar,WX1,WY1,8.);Rect(WX0,WY0,WX0+Bar,WY1,8.);Rect(WX1-Bar,WY0,WX1,WY1,8.);
 for(const double F:{1./3.,2./3.})Rect(WX0+WW*F-Bar*.5,WY0,WX0+WW*F+Bar*.5,WY1,10.);
 Rect(WX0,WY0+WH*.42-Bar*.5,WX1,WY0+WH*.42+Bar*.5,10.);
 // the glass: a faint smear of the night across it
 Blob(L,W,H,WX0+WW*R.FRandRange(.1f,.9f),WY0+WH*.3,24.*Sc,10.);
 for(int32 Pass=0;Pass<2;++Pass){Box(L,Tmp,W,H,FMath::Max(1,FMath::RoundToInt(1*Sc)),true);Box(L,Tmp,W,H,FMath::Max(1,FMath::RoundToInt(1*Sc)),false);}
 Out.SetNumUninitialized(W*H);
 for(int32 I=0;I<W*H;++I)
 {
  const double V=FMath::Clamp(double(L[I]),0.,255.);
  Out[I]=FColor(uint8(V*.90),uint8(V),uint8(V*.92),255); // the tubes' green
 }
 US47FieldCamera::FilmLook(Out,W,H,double(PicSeed&0xffff)+.25);
}

void FS47TakenGlimpse::StepChair(double Dt)
{
 if(!ChairOn()||!M||!M->Freeform||!M->Web||!M->Player||ChairClock>0||Chairs>=ChairMost||Dt<=0)return;
 FS47FreeformSession* F=M->Freeform.Get();
 if(!F->RulesLive()||F->InTutorial()){ChairSat=0;return;}
 if(M->bPausedByMenu)return;
 const bool bAt=M->Web->Area()==TEXT("saro")&&F->TerminalOnGlass();
 ChairSat=bAt?ChairSat+Dt:0.;
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 if(!ChairDue(true,Night,ChairSat,Chairs,ChairNight))return;
 // DREAD-WIRE-20261202 (s47.dread.Ledger): its own gates AND the night's ledger; the shutter is the night's beat (variant: which of two)
 int32 DreadV=-1;
 if(!S47Dread30::Allow(true,S47Dread30::On(),[&]{return S47Dread30::Want(*F,FName(TEXT("EmptyChair")),DreadV);}))return;
 if(S47Dread30::On())S47Dread30::Did(FName(TEXT("EmptyChair")),FMath::Clamp(Chairs,0,1));
 ChairClock=F->Clock();ChairNight=Night;++Chairs;ChairSat=0;
 ChairSeed=int32(S47TakenGlimpseLocal::Mix(uint32(F->Seed())*0x9E3779B1U^uint32(FMath::FloorToDouble(ChairClock)))&0x7fffffff);
 // a shutter, once, out in the dark past the north glass; nothing else
 if(M->Audio){FS47Sound S;S.Gain=.14f;S.Rate=.82f;S.At=FVector(M->Player->Pos.X,M->Player->FloorY+1.5,M->Player->Pos.Z-6.);M->Audio->Sfx(TEXT("click"),S);}
 UE_LOG(LogS47TakenGlimpse,Display,TEXT("S47: dread: the empty chair taken from outside the north window (night %d, clock %.0f, %d of %d)"),Night,ChairClock,Chairs,ChairMost);
 M->RequestAutosave();
}

// ---------------------------------------------------------------- self-test
bool FS47TakenGlimpse::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s taken glimpse: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 Check(WayFor(.9,.1,true,false)==EWay::None&&WayFor(.1,.1,true,false)==EWay::Film&&WayFor(.1,.9,true,false)==EWay::Dream&&WayFor(.1,.1,false,false)==EWay::Dream
  &&WayFor(.99,.99,true,true)==EWay::Film&&WayFor(.99,.1,false,true)==EWay::Dream,TEXT("four takings in five owe one: the film with the camera (three in five), else the sleep; always with 2"));
 int32 Owed=0,Films=0;
 for(int32 S=0;S<2000;++S){const EWay W=WayFor(S47TakenGlimpseLocal::Unit(S,1),S47TakenGlimpseLocal::Unit(S,2),true,false);Owed+=W!=EWay::None?1:0;Films+=W==EWay::Film?1:0;}
 Check(Owed>1450&&Owed<1750&&Films>800&&Films<1120,FString::Printf(TEXT("by the seed: %d of 2000 owed, %d of them on film"),Owed,Films));
 Check(DreamOnSleep(EWay::Dream,5,5,3600)&&!DreamOnSleep(EWay::Dream,5,5,600)&&!DreamOnSleep(EWay::Film,5,6,3600)&&DreamOnSleep(EWay::Film,5,8,3600)&&!DreamOnSleep(EWay::None,5,9,3600),
  TEXT("the dream at the next real sleep; a film not developed in three nights comes as the dream"));
 {
  bool bGap=true;
  for(int32 K=0;K<=20;++K)
  {
   const double U=K/20.*.9999,Long=FrameBack(U,300*60.),Short=FrameBack(U,35*60.),Unknown=FrameBack(U,0);
   bGap&=Long>=18*60.-1e-6&&Long<=40*60.+1e-6&&Unknown==Long&&Short>0&&Short<=GapInside*35*60.+1e-6;
  }
  Check(bGap,TEXT("the frame is dated 18 to 40 minutes before the waking, and inside the gap even for a short one (35 minutes)"));
 }
 bool bShape=FlashAlpha(0,false)==0&&FlashAlpha(FlashSecs,false)==0&&FlashAlpha(-1,false)==0&&FlashAlpha(.8,false)>.3,bCalmOk=true;
 double Last=0;
 for(double T=0;T<FlashSecs+.1;T+=.01){const double A=FlashAlpha(T,true);bCalmOk&=A<=.41&&FMath::Abs(A-Last)<.08;Last=A;}
 Check(bShape&&bCalmOk,TEXT("the picture comes up out of the dark and goes within two seconds; with the calm flash no jolt and never more than 0.4"));
 bool bDark=true,bSome=true,bSame=true,bSize=true;
 for(int32 S=0;S<9;++S)
 {
  TArray<FColor> A,B;Picture(S*977+3,PrintW,PrintH,A);Picture(S*977+3,PrintW,PrintH,B);
  bSize&=A.Num()==PrintW*PrintH;
  double Sum=0;int32 Most=0;
  for(const FColor& C:A){const int32 Lum=(C.R*3+C.G*6+C.B)/10;Sum+=Lum;Most=FMath::Max(Most,Lum);}
  const double Mean=Sum/FMath::Max(1,A.Num());
  bDark&=Mean>6&&Mean<70;bSome&=Most>=90;bSame&=A==B;
 }
 {TArray<FColor> Big;Picture(5,PicW,PicH,Big);bSize&=Big.Num()==PicW*PicH;}
 Check(bSize&&bDark&&bSome&&bSame,TEXT("the frame is a dark night frame with one bright smear in it, the same every time for its seed"));
 Check(FCString::Strlen(Caption())<=60&&!FString(Caption()).Contains(TEXT("alien")),TEXT("its caption says only that it was not taken"));
 FS47TakenGlimpse Old(nullptr);Old.Begin(nullptr);
 Check(Old.Save()->Values.Num()==0&&Old.Owed()==EWay::None,TEXT("an older save owes nothing and saves nothing"));
 {
  const auto S=S47J::New();
  S47J::Set(S,TEXT("way"),TEXT("film"));S47J::Set(S,TEXT("night"),9);S47J::Set(S,TEXT("seed"),4711);S47J::Set(S,TEXT("clock"),700000.);S47J::Set(S,TEXT("place"),TEXT("DAY 9 / The yard"));
  S47J::Set(S,TEXT("given"),2);S47J::Set(S,TEXT("frames"),TArray<FString>{TEXT("free7@612000")});
  FS47TakenGlimpse A(nullptr);A.Begin(S47J::Read(S47J::Write(S)));FS47TakenGlimpse B(nullptr);B.Begin(A.Save());
  Check(A.Owed()==EWay::Film&&A.OwedSince()==9&&A.GivenCount()==2&&!A.BenchLine(TEXT("free7@612000")).IsEmpty()&&A.BenchLine(TEXT("free8@1")).IsEmpty()&&S47J::Write(A.Save())==S47J::Write(B.Save()),
   TEXT("what is owed and the frames it put on a strip survive a Continue"));
  FString Line;Check(!A.Tank(TEXT("free7@612000"),Line)&&Line.IsEmpty(),TEXT("no game: nothing is put on a strip (and never after one of its own frames)"));
 }
 // DREAD-HOLE-20261202: the empty chair
 {
  Check(!ChairDue(true,14,90,0,0)&&ChairDue(true,15,60,0,0)&&!ChairDue(true,15,59,0,0)&&!ChairDue(true,20,90,1,17)&&ChairDue(true,22,90,1,17)&&!ChairDue(true,29,90,ChairMost,22)&&!ChairDue(false,20,900,0,0),
   TEXT("DREAD-HOLE: the empty chair from week three, after a minute at the console, at most twice and nights apart; never with s47.dread.EmptyChair 0"));
  TArray<FColor> A,B;ChairPicture(77,PrintW,PrintH,A);ChairPicture(77,PrintW,PrintH,B);
  const auto Lum=[&A](int32 X,int32 Y){const FColor& C=A[FMath::Clamp(Y,0,PrintH-1)*PrintW+FMath::Clamp(X,0,PrintW-1)];return (C.R*3+C.G*6+C.B)/10;};
  // the ceiling of the room through the glass, the night in the corner, the back of the chair (somewhere across the middle of the window)
  int32 Chair=255;for(int32 X=int32(PrintW*.30);X<int32(PrintW*.70);X+=2)Chair=FMath::Min(Chair,Lum(X,int32(PrintH*(.16+.66*.58))));
  const int32 Room=Lum(PrintW/2,int32(PrintH*.27)),Night=Lum(4,4);
  Check(A.Num()==PrintW*PrintH&&A==B&&Room>Night*2+30&&Chair<Room/2,FString::Printf(TEXT("DREAD-HOLE: the frame is the lit room in a dark wall with the chair darker than the room (room %d, night %d, chair %d), the same every time for its seed"),Room,Night,Chair));
  const FString Cap=ChairCaption(16*86400.+1*3600.+12*60.);
  Check(Cap.Contains(TEXT("01:12"))&&Cap.Contains(TEXT("chair empty"))&&!Cap.ToLower().Contains(TEXT("alien")),TEXT("DREAD-HOLE: its caption gives the minute and says the chair was empty while the player sat in it"));
  const auto S=S47J::New();S47J::Set(S,TEXT("chairClock"),1386720.);S47J::Set(S,TEXT("chairSeed"),12);S47J::Set(S,TEXT("chairs"),1);S47J::Set(S,TEXT("chairNight"),16);
  FS47TakenGlimpse C(nullptr);C.Begin(S47J::Read(S47J::Write(S)));FS47TakenGlimpse D(nullptr);D.Begin(C.Save());
  Check(C.ChairOwed()&&D.ChairOwed()&&C.Owed()==EWay::None&&S47J::Write(C.Save())==S47J::Write(D.Save()),TEXT("DREAD-HOLE: an empty chair owed survives a Continue"));
 }
 return OK;
}
