// ROOMTONE-20261120: see the header.
#include "S47RoomTone.h"
#include "S47MesaDinerV2.h"
#include "S47RoomToneSynth.h"
#include "S47IndoorAudio.h"
#include "S47Main.h"
#include "S47Audio.h"
#include "S47Freeform.h"
#include "S47CalicheAccess.h"
#include "S47SoundExport.h"
#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47RoomTone,Log,All);

namespace S47RoomToneLocal
{
 namespace Synth=S47RoomToneSynth;
 using EB=S47RoomTone::EBuilding;
 static_assert(uint8(EB::Count)==uint8(Synth::EBuilding::Count),"S47RoomTone::EBuilding and S47RoomToneSynth::EBuilding are the same list");
 TAutoConsoleVariable<int32> CvRoomTone(TEXT("s47.audio.RoomTone"),1,
  TEXT("ROOMTONE-20261120: 1 (default) each building's own quiet room tone (the diner's fridge, the sheriff's tubes and clock, the motel office's air conditioner...) comes in with the interior (S47IndoorAudio) and goes as you leave; 0: none, as before."));
 Synth::EBuilding ToSynth(EB B){return Synth::EBuilding(uint8(B));}
 const Synth::FRecipe* RecipeOf(EB B){return B==EB::None?nullptr:Synth::Recipe(ToSynth(B));}
 double Sat(double V){return FMath::IsFinite(V)?FMath::Clamp(V,0.,1.):0.;}

 // the made pieces, by rate, building and part; the ones still being made on a worker
 uint64 KeyOf(float Rate,EB B,int32 Part){return (uint64(FMath::RoundToInt32(Rate))<<32)|(uint64(uint8(B))<<16)|uint64(uint16(Part));}
 TMap<uint64,TSharedPtr<FS47AudioBuffer>> GMade;
 TMap<uint64,TFuture<TArray<float>>> GMaking;
 TArray<float> MakePiece(EB B,int32 Part,double Hz)
 {
  TArray<float> Out;
  const Synth::FRecipe* R=RecipeOf(B);
  if(!R)return Out;
  std::vector<double> X;
  if(Part==0||Part==1)X=Synth::Bed(*R,Part==1,Hz);
  else if(Part==2)X=Synth::Cycler(*R,Hz);
  else if(Part==3||Part==4)X=R->Cycle.bHas?Synth::Event(*R,Part==3?-1:-2,Hz):std::vector<double>();
  else if(Part>=10)X=Synth::Event(*R,Part-10,Hz);
  Out.SetNumUninitialized(int32(X.size()));
  for(int32 I=0;I<Out.Num();++I)Out[I]=float(X[size_t(I)]);
  return Out;
 }

 // the live game's
 S47RoomTone::FPlayer GPlayer;
 EB GLast=EB::None,GHeard=EB::None,GLogged=EB::None;
 double GLevel=0,GClock=0;
 bool GWavsDone=false;
 double HourNow(US47Main* M)
 {
  if(M&&M->IsFreeform()&&M->Freeform.IsValid())return FMath::Fmod(FMath::Fmod(M->Freeform->Clock(),86400.)+86400.,86400.)/3600.;
  return 23.; // (Story's rooms have no tone; a night hour for anything else)
 }
}

namespace S47RoomTone
{
using namespace S47RoomToneLocal;

// ---------- the rules ----------

EBuilding ForRoom(const FString& Room)
{
 if(Room.IsEmpty())return EBuilding::None;
 struct FMap{const TCHAR* Room;EBuilding B;};
 static const FMap Map[]={
  {TEXT("Sheriff"),EBuilding::Sheriff},{TEXT("Laundry"),EBuilding::Laundry},{TEXT("Feed"),EBuilding::FeedStore},{TEXT("Cinema"),EBuilding::Cinema},
  {TEXT("Church"),EBuilding::Church},{TEXT("Souvenir"),EBuilding::Souvenir},{TEXT("Radio"),EBuilding::Radio},
  {TEXT("H01"),EBuilding::House},{TEXT("H02"),EBuilding::House},{TEXT("H03"),EBuilding::House},{TEXT("H04"),EBuilding::House},{TEXT("H05"),EBuilding::House},
  {TEXT("H06"),EBuilding::House},{TEXT("H07"),EBuilding::House},
  {TEXT("diner"),EBuilding::Diner},{TEXT("gas_shop"),EBuilding::GasShop},{TEXT("motel_office"),EBuilding::MotelOffice},{TEXT("alderete"),EBuilding::Alderete},
  {TEXT("barn"),EBuilding::Barn},{TEXT("shedA"),EBuilding::Shed},{TEXT("shedB"),EBuilding::Shed}};
 for(const FMap& E:Map)if(Room==E.Room)return E.B;
 // (a Caliche room named by its use or access:id: the same door as one of the ids above)
 for(const FMap& E:Map)if(FCString::Strlen(E.Room)>0&&FChar::IsUpper(E.Room[0])&&S47CalicheAccess::SameDoor(Room,E.Room))return E.B;
 return EBuilding::None;
}

const TCHAR* IdOf(EBuilding B)
{
 static TMap<uint8,FString> Ids;
 if(Ids.IsEmpty())for(const Synth::FRecipe& R:Synth::Recipes())Ids.Add(uint8(R.B),FString(ANSI_TO_TCHAR(R.Id)));
 const FString* Id=Ids.Find(uint8(B));
 return Id?**Id:TEXT("");
}

double ToneOf(double Interior)
{
 // Nothing until well inside (an open door's sill is still the street's), then up to full shut in: an open door 4 m off (interior
 // 0.92) gives 0.78, in the doorway (0.88) 0.65, at the far end of the room (0.97) 0.91.
 const double I=Sat(Interior);
 return I<=.5?0.:FMath::Pow((I-.5)/.5,1.6);
}

bool OpenAt(EBuilding B,double Hour){const Synth::FRecipe* R=RecipeOf(B);return R&&Synth::OpenAt(*R,Hour);}

bool Electric(EBuilding B)
{
 switch(B)
 {
  case EBuilding::Church:case EBuilding::Barn:case EBuilding::Shed:case EBuilding::None:case EBuilding::Count:return false;
  default:return true;
 }
}

double LevelFor(bool bOn,EBuilding B,double Interior,double Power)
{
 if(!bOn||B==EBuilding::None||!RecipeOf(B))return 0.;
 return ToneOf(Interior)*(Electric(B)?Sat(Power):1.);
}

bool Enabled(){return CvRoomTone.GetValueOnGameThread()!=0;}

FString LandmarkAt(const FString& Area,const FVector& Feet,const FVector& DinerOrigin)
{
 if(Area!=TEXT("road"))return FString();
 // The gas station's shop: FS47StationLook's box (S47StationLook.cpp, SSL::Pivot + X0..X1, Z0..Z1, road-local; copied, keep in step),
 // in the road area's frame (x = road-local + 8000).
 {
  constexpr double PX=-16.655942535400392,PZ=2064.9074993133545,X0=-10.144,X1=-.544,Z0=1.2925,Z1=12.8725;
  const double X=Feet.X-8000.-PX,Z=Feet.Z-PZ;
  if(X>=X0&&X<=X1&&Z>=Z0&&Z<=Z1)return TEXT("gas_shop");
 }
 // The Mesa hall, kitchen and toilet use the live V2 root (translation only, yaw zero).
 {
  const double X=Feet.X-DinerOrigin.X,Z=Feet.Z-DinerOrigin.Z;
  if(X>=-8.&&X<=2.&&Z>=-9.&&Z<=9.)return TEXT("diner");
 }
 return FString();
}

// ---------- the pieces ----------

TSharedPtr<FS47AudioBuffer> Piece(US47Audio* A,EBuilding B,int32 Part,bool bSync)
{
 if(!A||!A->Ctx.IsValid()||B==EBuilding::None)return nullptr;
 const float Rate=A->Ctx->SampleRate;
 const uint64 Key=KeyOf(Rate,B,Part);
 if(const TSharedPtr<FS47AudioBuffer>* Have=GMade.Find(Key))return *Have;
 TArray<float> Pcm;
 if(TFuture<TArray<float>>* F=GMaking.Find(Key))
 {
  if(!bSync&&!F->IsReady())return nullptr;
  Pcm=F->Get();
  GMaking.Remove(Key);
 }
 else if(bSync)Pcm=MakePiece(B,Part,double(Rate));
 else
 {
  GMaking.Add(Key,Async(EAsyncExecution::ThreadPool,[B,Part,Rate]{return MakePiece(B,Part,double(Rate));}));
  return nullptr;
 }
 TSharedPtr<FS47AudioBuffer> Buf;
 if(Pcm.Num()>0)
 {
  Buf=A->Ctx->CreateBuffer(1,Pcm.Num(),Rate);
  FMemory::Memcpy(Buf->GetChannelData(0),Pcm.GetData(),Pcm.Num()*sizeof(float));
 }
 GMade.Add(Key,Buf);
 return Buf;
}

// ---------- the player ----------

double FPlayer::LevelOf(EBuilding B) const
{
 double L=-1;
 for(const FGraph& G:Live)if(G.B==B&&G.Out.IsValid())L=FMath::Max(L,G.Want);
 return L;
}

void FPlayer::Build(US47Audio* A,FGraph& G)
{
 const Synth::FRecipe* R=RecipeOf(G.B);
 if(!R)return;
 bool bBed=false;
 for(const Synth::FLayerUse& U:R->Layers)bBed|=Synth::Uses(U.When,G.bOpen);
 const TSharedPtr<FS47AudioBuffer> BedBuf=bBed?Piece(A,G.B,G.bOpen?1:0,bSync):nullptr;
 const TSharedPtr<FS47AudioBuffer> CycBuf=R->Cycle.bHas?Piece(A,G.B,2,bSync):nullptr;
 // the one-shots asked for now, so that they are there when their time comes
 for(int32 K=0;K<int32(R->Events.size());++K)Piece(A,G.B,10+K,bSync);
 if(R->Cycle.bHas){Piece(A,G.B,3,bSync);Piece(A,G.B,4,bSync);}
 if((bBed&&!BedBuf.IsValid())||(R->Cycle.bHas&&!CycBuf.IsValid()))return; // still being made
 const double T=A->Ctx->CurrentTime();
 G.Out=A->Ctx->CreateGain();G.Out->Gain.SetValue(0.);G.Out->Connect(A->SafeAmb.IsValid()?A->SafeAmb:A->Amb); // (SOUND-SPACE-20261202: the safety bed a deep hush takes)
 if(BedBuf.IsValid())
 {
  G.Bed=A->Ctx->CreateBufferSource();G.Bed->Buffer=BedBuf;G.Bed->bLoop=true;G.Bed->Connect(G.Out);
  G.Bed->Start(T,FMath::FRandRange(0.,BedBuf->Duration()*.999)); // (somewhere in the loop: two rooms never start alike)
 }
 if(CycBuf.IsValid())
 {
  G.CycGain=A->Ctx->CreateGain();G.CycGain->Gain.SetValue(0.);G.CycGain->Connect(G.Out);
  G.Cyc=A->Ctx->CreateBufferSource();G.Cyc->Buffer=CycBuf;G.Cyc->bLoop=true;G.Cyc->Connect(G.CycGain);G.Cyc->Start(T);
 }
 G.Want=-1;G.QuietFor=0;G.bCycOn=false;G.bCycBegun=false;
 G.CycPhase=R->Cycle.bHas?double(FMath::FRand())*R->Cycle.Period:0.;
}

void FPlayer::OneShot(US47Audio* A,FGraph& G,int32 Part,float Gain,float Rate)
{
 const TSharedPtr<FS47AudioBuffer> Buf=Piece(A,G.B,Part,bSync);
 if(!Buf.IsValid()||!G.Out.IsValid())return;
 const TSharedRef<FS47BufferSourceNode> Src=A->Ctx->CreateBufferSource();
 const TSharedRef<FS47GainNode> Gn=A->Ctx->CreateGain();
 Src->Buffer=Buf;Src->PlaybackRate.SetValue(Rate);Gn->Gain.SetValue(Gain);
 Src->Connect(Gn);Gn->Connect(G.Out);Src->Start(A->Ctx->CurrentTime());
 if(Part==3||Part==4)++Knocks;else ++Events;
}

void FPlayer::Step(US47Audio* A,EBuilding B,bool bOpen,bool bNight,double InLevel,double Dt,double Now)
{
 if(!A||!A->Ctx.IsValid()||!A->Amb.IsValid())return;
 if(For.Get()!=A){Live.Reset();For=A;} // another audio (a new context): its graphs went with the old one
 const Synth::FRecipe* Want=RecipeOf(B);
 if(Want&&!Synth::HasVariants(*Want))bOpen=true; // one bed for every hour
 const double L=Want?Sat(InLevel):0.;
 if(Want&&L>0.&&!Live.ContainsByPredicate([B,bOpen](const FGraph& G){return G.B==B&&G.bOpen==bOpen;}))
 {FGraph G;G.B=B;G.bOpen=bOpen;Live.Add(MoveTemp(G));}
 FS47AudioContext::FBatch Batch(*A->Ctx);
 const double T=A->Ctx->CurrentTime();
 for(int32 Ix=Live.Num()-1;Ix>=0;--Ix)
 {
  FGraph& G=Live[Ix];
  const bool bHere=G.B==B&&G.bOpen==bOpen,bOtherBed=!bHere&&G.B==B;
  const double W=bHere?L:0.;
  if(!G.Out.IsValid())
  {
   if(W<=0.){Live.RemoveAt(Ix);continue;}
   Build(A,G);
   if(!G.Out.IsValid())continue; // still being made: it comes in when it is there
  }
  // the level: the interior is already followed (0.13 s), so a short glide; one bed for another of the same room, slowly
  if(G.Want<0.||FMath::Abs(W-G.Want)>.002||(W!=G.Want&&(W==0.||W==1.)))
  {G.Out->Gain.CancelAndHoldAtTime(T);G.Out->Gain.SetTargetAtTime(W,T,bOtherBed?1.5:.12);G.Want=W;}
  if(W<=1e-4)
  {
   G.QuietFor+=Dt;
   if(G.QuietFor>(bOtherBed?8.:1.5))
   {
    if(G.Bed.IsValid())G.Bed->Stop(T);
    if(G.Cyc.IsValid())G.Cyc->Stop(T);
    G.Out->Disconnect();Live.RemoveAt(Ix);continue;
   }
  }
  else G.QuietFor=0.;
  const Synth::FRecipe* R=RecipeOf(G.B);
  if(!R)continue;
  // the compressor on its cycle: on with a knock, off with a shudder (heard only when the room is)
  if(G.Cyc.IsValid()&&G.CycGain.IsValid())
  {
   if(bShowcase&&!G.bCycBegun)G.CycPhase=R->Cycle.Period-1.5-FMath::Fmod(FMath::Max(0.,Now),R->Cycle.Period); // (comes on 1.5 s in)
   const bool bRun=Synth::CycleRuns(Now+G.CycPhase,R->Cycle);
   if(bRun!=G.bCycOn||!G.bCycBegun)
   {
    G.CycGain->Gain.CancelAndHoldAtTime(T);G.CycGain->Gain.SetTargetAtTime(bRun?1.:0.,T,bRun?.4:.2);
    if(G.bCycBegun&&W>.02)OneShot(A,G,bRun?3:4,1.f,FMath::FRandRange(.95f,1.05f));
    G.bCycOn=bRun;G.bCycBegun=true;
   }
  }
  // the things now and then
  if(G.Next.Num()!=int32(R->Events.size()))
  {
   G.Next.SetNum(int32(R->Events.size()));
   for(int32 K=0;K<G.Next.Num();++K)
    G.Next[K]=Now+(bShowcase?2.5+3.*K:Synth::NextGap(R->Events[size_t(K)],bNight,FMath::FRand())*FMath::FRandRange(.25f,1.f));
  }
  for(int32 K=0;K<G.Next.Num();++K)
  {
   if(Now<G.Next[K])continue;
   G.Next[K]=Now+Synth::NextGap(R->Events[size_t(K)],bNight,FMath::FRand());
   if(W>.02)OneShot(A,G,10+K,FMath::FRandRange(.6f,1.f),FMath::FRandRange(.88f,1.12f));
  }
 }
}

void FPlayer::Stop(US47Audio* A,float Fade)
{
 if(A&&A->Ctx.IsValid()&&For.Get()==A)
 {
  FS47AudioContext::FBatch Batch(*A->Ctx);
  const double T=A->Ctx->CurrentTime();
  for(FGraph& G:Live)
  {
   if(!G.Out.IsValid())continue;
   G.Out->Gain.CancelAndHoldAtTime(T);G.Out->Gain.SetTargetAtTime(0.,T,FMath::Max(.01f,Fade));
   if(G.Bed.IsValid())G.Bed->Stop(T+Fade*6.);
   if(G.Cyc.IsValid())G.Cyc->Stop(T+Fade*6.);
  }
 }
 Live.Reset();
}

// ---------- the game ----------

void Step(US47Main* M,double Dt)
{
 RenderWavs(M);
 if(!M||!M->Audio||!M->Audio->Ctx.IsValid()||!M->Audio->bReady||M->Mode!=US47Main::EMode::Play)return;
 GClock+=FMath::Max(0.,Dt);
 const double Interior=S47IndoorAudio::Current();
 const EBuilding Here=ForRoom(S47IndoorAudio::LastProbe().Room);
 // the building stays the one last stood in while the interior falls to 0 on the way out (the probe says "open sky" at once)
 if(Here!=EBuilding::None||Interior<=0.)GLast=Here;
 const double Hour=HourNow(M);
 const bool bTown=GLast!=EBuilding::MotelOffice&&GLast!=EBuilding::Alderete;
 const double Power=bTown?FMath::Clamp(S47CalicheAccess::TownLampLevel(),0.,1.):1.;
 GLevel=LevelFor(Enabled(),GLast,Interior,Power);
 GPlayer.Step(M->Audio,GLast,OpenAt(GLast,Hour),S47RoomToneSynth::NightAt(Hour),GLevel,Dt,GClock);
 GHeard=GLevel>0.?GLast:EBuilding::None;
 if(GHeard!=GLogged)
 {
  GLogged=GHeard;
  UE_LOG(LogS47RoomTone,Display,TEXT("S47: room tone: %s (%s, %02d:%02d), level %.2f (interior %.2f, power %.2f)"),GHeard==EBuilding::None?TEXT("none"):IdOf(GHeard),
   OpenAt(GLast,Hour)?TEXT("open"):TEXT("closed"),int32(Hour),int32(FMath::Fmod(Hour,1.)*60.),GLevel,Interior,Power);
 }
}

EBuilding Hearing(){return GHeard;}
double HeardLevel(){return GHeard==EBuilding::None?0.:GLevel;}

// ---------- the self test ----------

bool SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool bPass,const FString& Why){Lines.Add(FString::Printf(TEXT("%s room tone: %s"),bPass?TEXT("PASS"):TEXT("FAIL"),*Why));bAll&=bPass;};
 {
  const FVector Base=S47MesaDinerV2::RootOrigin(),Moved=Base+FVector(0.,0.,.10);
  const FVector Low(Base.X-2.,Base.Y,1991.),High(Base.X-2.,Base.Y,2009.);
  Check(LandmarkAt(TEXT("road"),Low,Base)==TEXT("diner")&&LandmarkAt(TEXT("road"),Low,Moved).IsEmpty()
      &&LandmarkAt(TEXT("road"),High,Base).IsEmpty()&&LandmarkAt(TEXT("road"),High,Moved)==TEXT("diner"),
      TEXT("both edges of the diner tone follow the translated building"));
  Check(LandmarkAt(TEXT("saro"),High,Moved).IsEmpty()
      &&LandmarkAt(TEXT("road"),FVector(7979.,0.,2070.),Moved)==TEXT("gas_shop"),
      TEXT("moving the diner preserves area and gas shop boundaries"));
 }
 // every room the interior names has a tone; SARO's, the east wing's and Story's have none
 {
  const TCHAR* const Rooms[]={TEXT("Sheriff"),TEXT("Laundry"),TEXT("Feed"),TEXT("Cinema"),TEXT("Church"),TEXT("Souvenir"),TEXT("Radio"),TEXT("H01"),TEXT("H02"),TEXT("H03"),
   TEXT("H04"),TEXT("H05"),TEXT("H06"),TEXT("H07"),TEXT("diner"),TEXT("gas_shop"),TEXT("motel_office"),TEXT("alderete"),TEXT("barn"),TEXT("shedA"),TEXT("shedB")};
  bool bMapped=true;FString Missing;TSet<FString> Ids;
  for(const TCHAR* Room:Rooms)
  {
   const EBuilding B=ForRoom(Room);const S47RoomToneSynth::FRecipe* R=RecipeOf(B);
   const bool bOk=B!=EBuilding::None&&R&&(!R->Layers.empty()||R->Cycle.bHas)&&FCString::Strlen(IdOf(B))>0;
   if(!bOk)Missing+=FString(TEXT(" "))+Room;
   bMapped&=bOk;Ids.Add(IdOf(B));
  }
  Check(bMapped&&Ids.Num()==14,FString::Printf(TEXT("each of the 21 rooms (14 Caliche rooms, the diner, the gas shop, the motel office, the Alderete house, the barn, two sheds) maps to one of 14 tones%s"),
   Missing.IsEmpty()?TEXT(""):*(TEXT(": missing")+Missing)));
  bool bNone=true;
  for(const TCHAR* Room:{TEXT(""),TEXT("saro"),TEXT("eastwing"),TEXT("room6"),TEXT("station01"),TEXT("nowhere")})bNone&=ForRoom(Room)==EBuilding::None;
  Check(bNone&&RecipeOf(EBuilding::None)==nullptr,TEXT("SARO's rooms, the east wing, Story's rooms and the open air have no tone (SARO keeps its own sounds)"));
  int32 Recipes=0;for(uint8 K=1;K<uint8(EBuilding::Count);++K)Recipes+=RecipeOf(EBuilding(K))?1:0;
  Check(Recipes==int32(EBuilding::Count)-1&&int32(S47RoomToneSynth::Recipes().size())==Recipes,TEXT("every building has its recipe, once"));
 }
 // the level follows the interior: nothing outdoors, full shut in, an open door in between; and it never plays out in the open
 {
  bool bMono=true;double Was=-1;
  for(double I=0;I<=1.0001;I+=.01){const double V=ToneOf(I);bMono&=V>=Was-1e-12;Was=V;}
  const double Door=ToneOf(1.-S47IndoorAudio::DoorLeak(0.)),DoorFar=ToneOf(1.-S47IndoorAudio::DoorLeak(20.));
  Check(ToneOf(0.)==0.&&ToneOf(.5)==0.&&ToneOf(1.)==1.&&bMono&&Door>.3&&Door<.9&&DoorFar>Door&&DoorFar<1.&&ToneOf(std::numeric_limits<double>::quiet_NaN())==0.,
   FString::Printf(TEXT("tone level 0 outdoors (interior 0 .. 0.5), 1 shut in, rising between; an open door's sill %.2f, the far end of the room %.2f; NaN is 0"),Door,DoorFar));
  Check(LevelFor(true,EBuilding::Sheriff,0.,1.)==0.&&LevelFor(true,EBuilding::None,1.,1.)==0.&&LevelFor(false,EBuilding::Sheriff,1.,1.)==0.&&LevelFor(true,EBuilding::Sheriff,1.,1.)==1.
   &&LevelFor(true,EBuilding::Sheriff,1.,0.)==0.&&LevelFor(true,EBuilding::Church,1.,0.)==1.,
   TEXT("never outdoors, never without a building, never with s47.audio.RoomTone 0; a blackout stops the mains hums (the sheriff's) but not the church's air and creaks"));
 }
 // the hours
 {
  const S47RoomToneSynth::FRecipe* Diner=RecipeOf(EBuilding::Diner);
  bool bFridgeOnly=Diner&&Diner->Cycle.bHas;
  if(Diner)for(const S47RoomToneSynth::FLayerUse& U:Diner->Layers)bFridgeOnly&=!S47RoomToneSynth::Uses(U.When,false);
  Check(OpenAt(EBuilding::Diner,12.)&&!OpenAt(EBuilding::Diner,2.)&&!OpenAt(EBuilding::Diner,23.)&&bFridgeOnly&&OpenAt(EBuilding::Cinema,20.)&&!OpenAt(EBuilding::Cinema,2.)
   &&OpenAt(EBuilding::Sheriff,3.)&&OpenAt(EBuilding::Sheriff,15.)&&S47RoomToneSynth::NightAt(23.)&&!S47RoomToneSynth::NightAt(12.),
   TEXT("the diner open 06-21, closed at night with its fridge alone; the cinema's fan while a show runs (18-24); the sheriff's office round the clock"));
 }
 // the made sounds: every bed and one-shot is there, finite, quiet, and the loops do not click at their seam (16 kHz, to be quick)
 {
  constexpr double Hz=16000.;
  bool bGood=true;FString Said;
  for(const S47RoomToneSynth::FRecipe& R:S47RoomToneSynth::Recipes())
  {
   const int32 Beds=S47RoomToneSynth::HasVariants(R)?2:1;
   for(int32 V=0;V<Beds;++V)
   {
    const bool bOpen=Beds==1||V==0;
    std::vector<double> X=S47RoomToneSynth::Bed(R,bOpen,Hz);
    if(X.empty())X=S47RoomToneSynth::Cycler(R,Hz);
    double Step=0;bool bFinite=!X.empty();
    for(size_t I=1;I<X.size();++I){Step+=FMath::Abs(X[I]-X[I-1]);bFinite&=FMath::IsFinite(X[I]);}
    Step/=FMath::Max(1.,double(X.size())-1.);
    const double Rms=20.*FMath::LogX(10.,FMath::Max(S47RoomToneSynth::Rms(X),1e-12)),Pk=20.*FMath::LogX(10.,FMath::Max(S47RoomToneSynth::Peak(X),1e-12));
    const double Seam=X.empty()?1e9:FMath::Abs(X.front()-X.back())/FMath::Max(Step,1e-12);
    const bool bOk=bFinite&&Rms>-66.&&Rms<-40.&&Pk<-24.&&Seam<8.&&X.size()==S47RoomToneSynth::LoopLength(Hz);
    bGood&=bOk;
    if(!bOk)Said+=FString::Printf(TEXT(" %s%s rms %.1f peak %.1f seam %.1f;"),ANSI_TO_TCHAR(R.Id),bOpen?TEXT(""):TEXT(" closed"),Rms,Pk,Seam);
   }
   for(int32 K=-2;K<int32(R.Events.size());++K)
   {
    if(K<0&&!R.Cycle.bHas)continue;
    const std::vector<double> E=S47RoomToneSynth::Event(R,K,Hz);
    const double Pk=20.*FMath::LogX(10.,FMath::Max(S47RoomToneSynth::Peak(E),1e-12));
    const bool bOk=E.size()>size_t(.1*Hz)&&E.size()<size_t(6.*Hz)&&Pk<-28.&&Pk>-60.;
    bGood&=bOk;
    if(!bOk)Said+=FString::Printf(TEXT(" %s event %d peak %.1f, %.2f s;"),ANSI_TO_TCHAR(R.Id),K,Pk,double(E.size())/Hz);
   }
  }
  Check(bGood,TEXT("every building's bed (open and closed), compressor and one-shots made: finite, -66..-40 dBFS RMS, peaks under -24 dBFS, the loops seamless")+Said);
 }
 // the sounding, on an audio with no speaker: the sheriff's office shut in, by its open door, then out again; the diner closed
 if(US47Audio* A=S47IndoorAudio::NewTestAudio())
 {
  FPlayer P;P.bSync=true;P.bShowcase=true;
  TArray<float> Pcm;Pcm.SetNumZeroed(4800*2);double Now=0;
  const auto Run=[&](EBuilding B,bool bOpen,double L,double Secs,double& OutRms)
  {
   double Sum=0;int64 N=0;
   for(double T=0;T<Secs;T+=.1)
   {
    P.Step(A,B,bOpen,true,L,.1,Now);Now+=.1;
    A->Ctx->Render(Pcm.GetData(),4800,2);A->Ctx->Tick(.1);
    if(T>=Secs-.6)for(const float V:Pcm){Sum+=double(V)*V;++N;}
   }
   OutRms=N?FMath::Sqrt(Sum/double(N)):0.;
  };
  double In=0,Door=0,Out=0,None=0,Closed=0;
  Run(EBuilding::Sheriff,true,1.,4.,In);
  const double InLevel=P.LevelOf(EBuilding::Sheriff);const int32 InGraphs=P.Graphs(),Shots=P.Events;
  Run(EBuilding::Sheriff,true,ToneOf(1.-S47IndoorAudio::DoorLeak(1.)),1.,Door);
  const double DoorLevel=P.LevelOf(EBuilding::Sheriff);
  Run(EBuilding::None,true,0.,3.,Out);
  const int32 OutGraphs=P.Graphs();
  Run(EBuilding::None,true,1.,1.,None);
  const int32 NoneGraphs=P.Graphs();
  Check(InGraphs==1&&FMath::IsNearlyEqual(InLevel,1.)&&In>1e-4&&In<.03&&Shots>=1,FString::Printf(TEXT("the sheriff's office shut in: one tone at full (%.1f dBFS RMS through the game's graph, the radio's murmur once)"),20.*FMath::LogX(10.,FMath::Max(In,1e-12))));
  Check(DoorLevel>.3&&DoorLevel<.95&&Door>0.&&Door<In,FString::Printf(TEXT("by its open door the tone is part way (%.2f)"),DoorLevel));
  Check(OutGraphs==0&&Out<1e-6&&NoneGraphs==0&&None<1e-6,TEXT("out in the open the tone is gone within 1.5 s and its graph let go; without a building nothing plays whatever the level"));
  P.Events=0;P.Knocks=0;
  Run(EBuilding::Diner,false,1.,4.,Closed);
  Check(P.Graphs()==1&&Closed>1e-5&&P.Knocks>=1,TEXT("the diner closed: its fridge alone, coming on with its knock"));
  P.Stop(A,.01f);A->Ctx->Close();
 }
 else Check(false,TEXT("no audio to sound on"));
 return bAll;
}
}

// ---------- the WAVs ----------

// ROOMTONE-20261120 (dev, -S47ExportSounds and -S47RoomToneWavs): every building's tone as the game sounds it, offline on a shadow of
// the audio, at full interior from walking in (10 s; each one-shot shown once, the compressor coming on 1.5 s in), and a walk into
// the sheriff's office at 23:00: the street, the door open, shut in, and out again, the outdoor night and the room tone trading places.
void S47SoundExport::RoomToneClips(const US47Audio& Live,TArray<FClip>& Out)
{
 using S47RoomTone::FPlayer;
 using S47RoomTone::EBuilding;
 for(const S47RoomToneSynth::FRecipe& R:S47RoomToneSynth::Recipes())
 {
  const int32 Beds=S47RoomToneSynth::HasVariants(R)?2:1;
  for(int32 V=0;V<Beds;++V)
  {
   const bool bOpen=Beds==1||V==0;
   FRun Run(Live);US47Audio* Au=Run.Audio();
   if(!Au||!Au->Ctx.IsValid())continue;
   FPlayer P;P.bSync=true;P.bShowcase=true;
   const EBuilding B=EBuilding(uint8(R.B));
   double Now=0;
   for(int32 F=0;F<600;++F){P.Step(Au,B,bOpen,!bOpen,1.,1./60,Now);Now+=1./60;Run.Go(1./60);}
   P.Stop(Au,.01f);
   const FString File=FString(TEXT("roomtone_"))+ANSI_TO_TCHAR(R.Id)+(Beds==1?TEXT(""):bOpen?TEXT("_open"):TEXT("_closed"));
   Out.Add({File,FString::Printf(TEXT("ROOMTONE: %s%s. Shut in (interior 1) from walking in, 10 s, unplaced on the ambience bus; each thing now and then shown once (in the game every so often), the compressor (if any) on at 1.5 s."),
    ANSI_TO_TCHAR(R.Say),Beds==1?TEXT(""):bOpen?TEXT(" [open]"):TEXT(" [closed]")),MoveTemp(Run.Pcm)});
  }
 }
 { // the walk: 2 s on the street, 2 s by the open door, 4 s shut in, 2 s out again (the outdoor night by S47IndoorAudio::Apply)
  FRun Run(Live);US47Audio* Au=Run.Audio();
  if(Au&&Au->Ctx.IsValid())
  {
   FMath::RandInit(1420);FMath::SRandInit(1420);
   Au->StartNight();Au->SetSpace(TEXT("yard"));
   const FVector Ear(0,1.6,0);Au->Listener(Ear,FVector(0,0,-1),FVector(0,1,0));
   FPlayer P;P.bSync=true;P.bShowcase=true;
   double NightClock=23.*3600.,Now=0,Interior=0;
   S47IndoorAudio::ForgetApplied();
   for(int32 F=0;F<600;++F)
   {
    const double T=F/60.,Aim=T<2.?0.:T<4.?1.-S47IndoorAudio::DoorLeak(1.):T<8.?1.:0.;
    Interior+=(Aim-Interior)*(1.-FMath::Exp(-(1./60)/.13));
    S47IndoorAudio::Apply(Au,Interior,.03);
    P.Step(Au,EBuilding::Sheriff,true,true,S47RoomTone::ToneOf(Interior),1./60,Now);
    Au->NightLife(1.f/60,Ear,NightClock);NightClock+=1./60;Now+=1./60;Run.Go(1./60);
   }
   S47IndoorAudio::ForgetApplied();
   P.Stop(Au,.01f);
   Out.Add({TEXT("roomtone_walk_sheriff_2300"),TEXT("ROOMTONE with INDOOR-QUIET: the sheriff's office at 23:00. 0-2 s on the street (the night), 2-4 s just inside by the open door (a little of the night, dulled; the room's tone part way), 4-8 s shut in (no night; the tubes, the clock, the radio's murmur), 8-10 s out again (the tone goes, the night comes back)."),MoveTemp(Run.Pcm)});
  }
 }
}

void S47RoomTone::RenderWavs(US47Main* M)
{
 FString Dir;
 if(S47RoomToneLocal::GWavsDone||!FParse::Value(FCommandLine::Get(),TEXT("S47RoomToneWavs="),Dir)||Dir.IsEmpty())return;
 if(!M||!M->Audio||!M->Audio->bReady||!M->Audio->Ctx.IsValid()||M->Mode!=US47Main::EMode::Play)return;
 S47RoomToneLocal::GWavsDone=true;
 Dir=FPaths::ConvertRelativePathToFull(Dir);IFileManager::Get().MakeDirectory(*Dir,true);
 TArray<S47SoundExport::FClip> Clips;
 S47SoundExport::RoomToneClips(*M->Audio,Clips);
 FString Order=TEXT("ROOMTONE-20261120: each building's room tone rendered offline by the game's own code (S47RoomTone's player on a shadow of the live audio), 48 kHz stereo, not normalised, master volume as live.\n\n");
 int32 N=0;bool bAll=true;
 for(const S47SoundExport::FClip& C:Clips)
 {
  double Peak=0,Sum=0;for(const float V:C.Pcm){Peak=FMath::Max(Peak,double(FMath::Abs(V)));Sum+=double(V)*V;}
  const double Rms=10.*FMath::LogX(10.,FMath::Max(Sum/FMath::Max(1,C.Pcm.Num()),1e-18)),Pk=20.*FMath::LogX(10.,FMath::Max(Peak,1e-9));
  const FString File=C.File+TEXT(".wav");
  const bool bOk=S47SoundExport::WriteWave(Dir/File,C.Pcm);bAll&=bOk;
  Order+=FString::Printf(TEXT("%d. %s (%s): rms %.1f dBFS, peak %.1f dBFS. %s\n"),++N,*File,bOk?TEXT("written"):TEXT("NOT WRITTEN"),Rms,Pk,*C.Where);
  UE_LOG(LogS47RoomTone,Display,TEXT("S47 RoomTone wav %s %s rms %.1f dBFS peak %.1f dBFS"),*File,bOk?TEXT("OK"):TEXT("FAIL"),Rms,Pk);
 }
 FFileHelper::SaveStringToFile(Order,*(Dir/TEXT("order.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
 UE_LOG(LogS47RoomTone,Display,TEXT("S47 RoomTone wavs %s (%d) in %s"),bAll?TEXT("OK"):TEXT("FAIL"),N,*Dir);
 if(FParse::Param(FCommandLine::Get(),TEXT("S47RoomToneWavsQuit")))FPlatformMisc::RequestExitWithStatus(false,0);
}
