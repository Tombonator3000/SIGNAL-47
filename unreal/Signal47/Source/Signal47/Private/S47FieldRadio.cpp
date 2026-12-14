#include "S47FieldRadio.h"
#include "S47EventsWait.h"
#include "S47TextCritic.h"
#include "S47Freeform.h"
#include "S47AlienAgenda.h"
#include "S47NightTiers.h"
#include "S47Tension.h"
#include "S47SkyVisitors.h"
#include "S47GearFlicker.h"
#include "S47Happenings.h"
#include "S47FarmSite.h"
#include "S47IndoorDread.h"
#include "S47Taken.h"
#include "S47Main.h"
#include "S47Audio.h"
#include "S47Inter.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "S47Story.h"
#include "S47World.h"
#include "S47Flow.h"
#include "S47UI.h"
#include "S47Night.h"
#include "S47Glimpses.h"
#include "S47DevEvents.h"
#include "S47Three.h"
#include "S47CB.h"
#include "S47CloseEncounter.h"
#include "S47HudGauges.h"
#include "S47Keys.h"
#include "S47Predecessor.h"
#include "S47TripoNew.h"
#include "S47HeldView.h"
#include "S47Seen.h"
#include "S47Props.h"
#include "S47DaleVoice.h"
#include "S47DoorLoop.h"
#include "S47GreyErrand.h"
#include "S47RadioTips.h"
#include "S47WalkieNoise.h"
#include "S47Cryptid.h"
#include "S47Noise.h"
#include "S47Attention.h"
#include "S47Ambience.h"
#include "S47AlienVoice.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/Parse.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"

namespace { const TCHAR* Pickup=TEXT("saroFieldRadio"); }
// VISIBLE-GEAR-20261114: the set held up in the picture, antenna included, metres
namespace S47FieldRadioLocal { constexpr double HandHeightM=.26; }

// WALKIE-USE-20261108 and CB-WALKIE-20261108: the carried set's own sounds, apart from the CB's horn voice and long hiss tails
// (S47CB.cpp): a two-tone call when Dale hails, a dry key click with a short burst of squelch, and a roger beep at the end of each
// over. Made here from the game's own noise and tones; since CB-SOUND-20261115 the closing squelch, a long open one and a far voice
// are the CB's recorded clips when the build has them (Tools/cbsounds), the made ones softer when it has not.
namespace S47FieldRadioSet
{
 constexpr double HailSeconds=18,HailAgainSeconds=8,MessageSeconds=3.42;
 // CB-SOUND-20261115 (Tom 15 November, the walkie as the CB): the squelch softer and never sharp. The made one in a band of
 // 500 Hz-2.8 kHz (was 900 Hz-3.6 kHz), 25 ms up (was 12 ms) and at under half the gain; a closing one (bTail) is the recorded
 // squelch tail and a long open one (2 s and more) the channel's recorded bed, when the build has them (S47CB::Clip, Tools/cbsounds).
 constexpr double SoftSquelch=.45,TailClipGain=5,BedClipGain=9,FarOverGain=1,FarOverLevel=.7;
 void Squelch(US47Audio* Audio,double After,double Seconds,double Gain,bool bTail=false,bool bCarrier=false)
 {
  if(!Audio||!Audio->Ctx.IsValid()||!Audio->SfxBus.IsValid())return;
  if(S47Cryptid::Quiet())return; // CRYPTID-QUIET-20261203: near a cryptid the squelch does not open (the set has no floor to open on)
  const TSharedPtr<FS47AudioBuffer> Rec=bTail?S47CB::Clip(TEXT("cbtail")):(bCarrier||Seconds>=2)?S47CB::Clip(TEXT("cbbed")):nullptr;
  if(bCarrier&&(!Rec||Seconds<.1))return;
  FS47AudioContext::FBatch Batch(*Audio->Ctx);
  const double From=Audio->Ctx->CurrentTime()+After;
  if(Rec.IsValid()&&Rec->Duration()>.1)
  {
   // (the clips are levelled, -30 to -34 LUFS: a gain of .1 lands them a little under the made squelch's old level)
   const double Len=bTail?Rec->Duration():FMath::Min(Seconds,Rec->Duration()),G=Gain*(bTail?TailClipGain:BedClipGain);
   auto Src=Audio->Ctx->CreateBufferSource();Src->Buffer=Rec;
   auto Amp=Audio->Ctx->CreateGain();
   Amp->Gain.SetValueAtTime(0,From);Amp->Gain.LinearRampToValueAtTime(G,From+.02);Amp->Gain.SetValueAtTime(G,From+FMath::Max(.02,Len-.04));Amp->Gain.LinearRampToValueAtTime(0,From+Len);
   Src->Connect(Amp);Amp->Connect(Audio->SfxBus);
   Src->Start(From,0,Len);Src->Stop(From+Len+.02);
   return;
  }
  const TSharedPtr<FS47AudioBuffer> Hiss=Audio->NoiseBuffer();if(!Hiss.IsValid())return;
  auto Src=Audio->Ctx->CreateBufferSource();Src->Buffer=Hiss;
  auto Hp=Audio->Ctx->CreateBiquadFilter();Hp->SetType(TEXT("highpass"));Hp->Frequency.SetValue(500);
  auto Lp=Audio->Ctx->CreateBiquadFilter();Lp->SetType(TEXT("lowpass"));Lp->Frequency.SetValue(2800);
  auto Amp=Audio->Ctx->CreateGain();
  const double G=Gain*SoftSquelch,Up=FMath::Min(.025,Seconds*.3);
  Amp->Gain.SetValueAtTime(0,From);Amp->Gain.LinearRampToValueAtTime(G,From+Up);Amp->Gain.SetValueAtTime(G,From+FMath::Max(Up,Seconds*.5));Amp->Gain.LinearRampToValueAtTime(0,From+Seconds);
  Src->Connect(Hp);Hp->Connect(Lp);Lp->Connect(Amp);Amp->Connect(Audio->SfxBus);
  Src->Start(From,FMath::FRand()*.5);Src->Stop(From+Seconds+.05);
 }
 // LOOP-R10A: the set on the desk opening on nobody: the made squelch, placed there and muffled as its call is (DeskCall)
 void DeskHiss(US47Audio* Audio,const FVector& At,double Seconds)
 {
  if(!Audio||!Audio->Ctx.IsValid()||!Audio->SfxBus.IsValid()||S47Cryptid::Quiet())return; // (CRYPTID-QUIET-20261203)
  const TSharedPtr<FS47AudioNode> Out=Audio->Spatial(At,1.5f);if(!Out.IsValid())return;
  const TSharedPtr<FS47AudioBuffer> Hiss=Audio->NoiseBuffer();if(!Hiss.IsValid())return;
  FS47AudioContext::FBatch Batch(*Audio->Ctx);
  const double T=Audio->Ctx->CurrentTime()+.05;
  auto Src=Audio->Ctx->CreateBufferSource();Src->Buffer=Hiss;
  auto Hp=Audio->Ctx->CreateBiquadFilter();Hp->SetType(TEXT("highpass"));Hp->Frequency.SetValue(500);
  auto Lp=Audio->Ctx->CreateBiquadFilter();Lp->SetType(TEXT("lowpass"));Lp->Frequency.SetValue(1700);
  auto G=Audio->Ctx->CreateGain();G->Gain.SetValueAtTime(0,T);G->Gain.LinearRampToValueAtTime(.03,T+.025);G->Gain.SetValueAtTime(.03,T+Seconds-.3);G->Gain.LinearRampToValueAtTime(0,T+Seconds);
  Src->Connect(Hp);Hp->Connect(Lp);Lp->Connect(G);G->Connect(Out);Src->Start(T,FMath::FRand()*.5);Src->Stop(T+Seconds+.05);
 }
 // CB-SOUND-20261115: a far voice on the set's channel, as on the CB (S47CB::Over): a soft squelch, a recorded mumble, the tail, then
 // nothing; through the set's own small speaker, under the radios' level. False without the recorded mumble: the set's made
 // chatter (FS47EncounterSound::Message) stands in as before.
 bool FarOver(US47Audio* Audio,double Seconds)
 {
  if(!Audio||!Audio->Ctx.IsValid()||!Audio->SfxBus.IsValid())return false;
  const S47CB::FOverSound Sound=S47CB::Recorded();
  if(Sound.Voice.IsEmpty())return false;
  const TSharedRef<FS47AudioContext> Ctx=Audio->Ctx.ToSharedRef();
  FS47AudioContext::FBatch Batch(*Ctx);
  auto Hp=Ctx->CreateBiquadFilter();Hp->SetType(TEXT("highpass"));Hp->Frequency.SetValue(380);
  auto Lp=Ctx->CreateBiquadFilter();Lp->SetType(TEXT("lowpass"));Lp->Frequency.SetValue(2600);
  auto Amp=Ctx->CreateGain();Amp->Gain.SetValue(FarOverGain*FMath::Clamp(double(Audio->RadioLevel),.35,1.));
  Hp->Connect(Lp);Lp->Connect(Amp);Amp->Connect(Audio->SfxBus);
  TArray<TSharedPtr<FS47BufferSourceNode>> Made;
  S47CB::Over(Ctx,Hp,Sound,S47CB::StaticBed(Audio),FString(),Seconds,Ctx->CurrentTime()+.02,FarOverLevel,Made);
  return true;
 }
 void Call(US47Audio* Audio)
 {
  if(!Audio)return;
  for(const double ToneAt:{0.,.34}){Audio->Beep(1450.f,.07f,.05f,float(ToneAt));Audio->Beep(1900.f,.07f,.05f,float(ToneAt+.1));}
 }
 void Roger(US47Audio* Audio,double After)
 {
  if(!Audio)return;
  Audio->Beep(1750.f,.05f,.04f,float(After),TEXT("sine"));Audio->Beep(1320.f,.06f,.04f,float(After+.06),TEXT("sine"));
 }
 void Click(US47Audio* Audio){if(Audio)Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.3f});}
 // M7-WALKIE-20261109: the same two-tone call from the set lying on the desk, placed there and muffled by its own small speaker
 // face down on the wood, with a breath of squelch after it. Heard through the room's walls as anything placed is.
 void DeskCall(US47Audio* Audio,const FVector& At)
 {
  if(!Audio||!Audio->Ctx.IsValid()||!Audio->SfxBus.IsValid())return;
  const TSharedPtr<FS47AudioNode> Out=Audio->Spatial(At,1.5f);if(!Out.IsValid())return;
  FS47AudioContext::FBatch Batch(*Audio->Ctx);
  const double From=Audio->Ctx->CurrentTime()+.05;
  auto Lp=Audio->Ctx->CreateBiquadFilter();Lp->SetType(TEXT("lowpass"));Lp->Frequency.SetValue(1700);Lp->Connect(Out);
  for(const double ToneAt:{0.,.34})for(const double Hz:{1450.,1900.})
  {
   const double T=From+ToneAt+(Hz>1500?.1:0);
   auto O=Audio->Ctx->CreateOscillator();O->SetType(TEXT("square"));O->Frequency.SetValue(Hz);
   auto G=Audio->Ctx->CreateGain();G->Gain.SetValueAtTime(0,T);G->Gain.LinearRampToValueAtTime(.09,T+.005);G->Gain.SetValueAtTime(.09,T+.07);G->Gain.LinearRampToValueAtTime(0,T+.09);
   O->Connect(G);G->Connect(Lp);O->Start(T);O->Stop(T+.12);
  }
  if(const TSharedPtr<FS47AudioBuffer> Hiss=Audio->NoiseBuffer();Hiss.IsValid())
  {
   const double T=From+.62;
   auto Src=Audio->Ctx->CreateBufferSource();Src->Buffer=Hiss;
   // (CB-SOUND-20261115: softer, as the set's own squelch: a lower band, a slower rise, less of it)
   auto Hp=Audio->Ctx->CreateBiquadFilter();Hp->SetType(TEXT("highpass"));Hp->Frequency.SetValue(500);
   auto G=Audio->Ctx->CreateGain();G->Gain.SetValueAtTime(0,T);G->Gain.LinearRampToValueAtTime(.025,T+.025);G->Gain.SetValueAtTime(.025,T+.25);G->Gain.LinearRampToValueAtTime(0,T+.45);
   Src->Connect(Hp);Hp->Connect(G);G->Connect(Lp);Src->Start(T,FMath::FRand()*.5);Src->Stop(T+.5);
  }
 }
}

double FS47FieldRadio::ChannelMHz(int32 Channel){return 49.830+.015*(FMath::Clamp(Channel,1,Channels)-1);}
FString FS47FieldRadio::Head(int32 Channel,const FString& Who)
{
 const FString SetName=FString::Printf(TEXT("WALKIE %d"),FMath::Clamp(Channel,1,Channels));
 return Who.IsEmpty()?SetName:SetName+TEXT(", ")+Who;
}
FString FS47FieldRadio::ChannelLine() const
{
 const FString Freq=FString::Printf(TEXT("channel %d, %.3f"),Chan,ChannelMHz(Chan));
 if(Chan==1)return Freq+TEXT(". SARO's own, and Dale's.");
 if(Chan==2)return Freq+TEXT(". The district's service band.");
 return Freq+TEXT(". Nobody's.");
}

FS47FieldRadio::~FS47FieldRadio()
{
 Sound.Reset();
 for(auto C:Copies) if(C.IsValid()) C->DestroyComponent();
 for(auto C:HandParts) if(C.IsValid()) C->DestroyComponent();
 if(Hit.IsValid()) Hit->DestroyComponent();
}
void FS47FieldRadio::Begin(const S47J::FObj& Saved)
{
 Stop();
 bUnsupported=Saved && S47J::Num(Saved,TEXT("v"))!=1;
 Unknown=bUnsupported?S47J::Clone(Saved):nullptr;
 bOwned=!bUnsupported && S47J::Bool(Saved,TEXT("owned"));
 bLeftOut=!bUnsupported && S47J::Bool(Saved,TEXT("leftOut"));
 // The channel it was left on (WALKIE-USE-20261108); 1 for a save from before there were others.
 Chan=Saved && !bUnsupported?FMath::Clamp(S47J::Int(Saved,TEXT("ch"),1),1,Channels):1;
 // WALKIE-CHANNELS-20261118: what channels 2 and 3 have said tonight and this game.
 NobodyHeard.Reset();Air=AirFrom(Saved && !bUnsupported?S47J::Str(Saved,TEXT("air")):FString(),NobodyHeard);
 bAvailable=true;
}
void FS47FieldRadio::Stop()
{
 Sound.Reset(); LastLevel=QuietFor=SeenFor=ThreatFor=LastRadio=CrackleIn=GearNoise=OrdHiss=OrdCrackle=RealNear=0; MusicNow=EMusicTier::Place; LastCue=-1; StrengthNow=StrengthWant=1; StrengthIn=0; SinceNoise=SinceCrackle=1e9; CrackleRun=0; bAvailable=false; LastSeen=LastHunt=false; SinceMessage=1e9;
 // Nothing half said carries over to another game or the title.
 if(Voice)Voice->Stop(); bCaption=false;CaptionHeard=nullptr;
 HailLeft=HailAgainIn=TxLeft=0; ThenIn=-1; HailCount=0; Ch3Keys=0; Ch3Idle=0; Then=nullptr; HailAnswer=nullptr; HailMissed=nullptr; SinceLoud=SinceTouch=1e9; HeldTips.Reset(); bBandPending=false; Queued.Reset(); CallsNight=CallsCount=0; LastCallClock=-1e9; QueueLook=0; bTaskWasOpen=false; // (EVENTS-WAIT-20261127)
 if(Root) Root.SetVisible(false);
 if(Hit.IsValid()) Hit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
S47J::FObj FS47FieldRadio::Save() const
{
 if(bUnsupported) return S47J::Clone(Unknown);
 auto O=S47J::New(); S47J::Set(O,TEXT("v"),1); S47J::Set(O,TEXT("owned"),bOwned); if(bLeftOut) S47J::Set(O,TEXT("leftOut"),true);
 if(Chan!=1) S47J::Set(O,TEXT("ch"),Chan);
 if(Air.Night>0||!NobodyHeard.IsEmpty()) S47J::Set(O,TEXT("air"),AirText(Air,NobodyHeard)); // WALKIE-CHANNELS-20261118
 return O;
}
bool FS47FieldRadio::Build()
{
 if(Root) return true;
 if(!M || !M->Web || !M->Web->IsLoaded() || !M->Inter) return false;
 AS47Web* W=M->Web.Get();
 const FS47Obj Room=W->Obj(TEXT("room.group")), Source=W->Obj(TEXT("world.room6.objs.walkie"));
 if(!Room || !Source) return false;
 const FS47WebNode* Parent=W->Node(Room.I);
 const FS47WebNode* Original=W->Node(Source.I);
 if(!Parent || !Original || !Parent->Comp.IsValid() || !Original->Comp.IsValid()) return false;
 const auto SourceChildren=Original->Children;
 // The three already-exported own meshes are shared, not moved or edited.
 TArray<UStaticMeshComponent*> Parts;
 for(int32 Id:SourceChildren)
  if(const auto* N=W->Node(Id);N && N->Comp.IsValid())
   if(auto* C=Cast<UStaticMeshComponent>(N->Comp.Get());C && C->GetStaticMesh()) Parts.Add(C);
 if(Parts.Num()!=3) return false;
 auto* Box=NewObject<UBoxComponent>(W,TEXT("SaroFieldRadio"));
 Box->SetupAttachment(Parent->Comp.Get()); Box->SetMobility(EComponentMobility::Movable);
 Box->SetBoxExtent(FVector(6,18,6)); Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 Box->SetCollisionResponseToAllChannels(ECR_Ignore); Box->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
 Box->SetGenerateOverlapEvents(false); Box->SetCanEverAffectNavigation(false);
 W->AddInstanceComponent(Box); Box->RegisterComponent();
 Root=W->ObjAt(W->AdoptNode(Box,Room.I,TEXT("saro:fieldRadio"))); Hit=Box;
 Root.SetPosition(FVector(3.18,.840,2.70)); Root.SetRotation(FVector(0,.2,0));
 // TRIPO-NEW (Tom's walkie of 9 November): his own model on the desk when this build has it, standing on its foot with its face to
 // the room (-Z); else the three web parts as before. -S47TripoNewOff keeps the old one, for a picture to compare.
 // PT-WALKIE-20261109 (Tom): the one on the desk is his better walkie (S47TripoNew::DeskWalkie, SM_Tripo_Walkie), as it was first;
 // "pakke tripo3d-1" is a Geiger counter (S47Happenings' "geiger"). Prepared standing .34 m with its face toward -Y in Blender (Three
 // +Z): turned half round to face the room, at its own height from its bounds.
 bTripoWalkie=false;
 if(const S47TripoNew::FModel* Own=S47TripoNew::DeskWalkie();Own&&S47TripoNew::Exists(Own->Path)&&!FParse::Param(FCommandLine::Get(),TEXT("S47TripoNewOff")))
  if(UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,Own->Path))
  {
   const double TallCm=Mesh->GetBounds().BoxExtent.Z*2.;
   const double Scale=TallCm>1.?FMath::Clamp(S47TripoNew::DeskWalkieHeightM*100./TallCm,.2,2.):1.;
   auto* C=NewObject<UStaticMeshComponent>(W,TEXT("SaroFieldRadioTripo"));
   C->SetupAttachment(Box); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
   C->SetCanEverAffectNavigation(false); C->SetCastShadow(true);
   W->AddInstanceComponent(C); C->RegisterComponent();
   FS47Obj Copy=W->ObjAt(W->AdoptNode(C,Root.I,TEXT("saro:fieldRadio:tripo")));
   Copy.SetPosition(FVector(0,-.06,0)); Copy.SetRotation(FVector(0,PI,0)); Copy.SetScale(FVector(Scale));
   Copies.Add(C); bTripoWalkie=true;
   UE_LOG(LogTemp,Display,TEXT("S47: field radio: Tom's Tripo walkie on the desk (%s, %.0f cm as made, scale %.2f)"),Own->Path,TallCm,Scale);
   BuildHand(W,{},Mesh,FTransform::Identity);
  }
 if(!bTripoWalkie)BuildHand(W,Parts,nullptr,Original->Comp->GetComponentTransform());
 for(int32 I=0;I<Parts.Num()&&!bTripoWalkie;++I)
 {
  auto* C=NewObject<UStaticMeshComponent>(W,*FString::Printf(TEXT("SaroFieldRadioPart%d"),I));
  C->SetupAttachment(Box); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Parts[I]->GetStaticMesh());
  for(int32 K=0;K<Parts[I]->GetNumMaterials();++K) C->SetMaterial(K,Parts[I]->GetMaterial(K));
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
  C->SetCanEverAffectNavigation(false); C->SetCastShadow(true);
  W->AddInstanceComponent(C); C->RegisterComponent();
  // AdoptNode composes identity rotation/scale: restore the complete source pose afterwards.
  const int32 Id=W->AdoptNode(C,Root.I,FString::Printf(TEXT("saro:fieldRadio:%d"),I));
  const FS47Obj Old=W->ObjAt(SourceChildren[I]); FS47Obj Copy=W->ObjAt(Id);
  Copy.SetPosition(Old.Position()+FVector(0,-.06,0)); Copy.SetQuaternion(Old.Quaternion()); Copy.SetScale(Old.Scale());
  Copies.Add(C);
 }
 TWeakObjectPtr<US47Main> Weak=M;
 FS47Interactable It; It.Id=Pickup; It.Object=Root; It.Range=2.2;
 It.Label=[Weak]{return Weak.IsValid() && Weak->FieldRadio && !Weak->FieldRadio->Owned() && !Weak->FieldRadio->LeftOut()?TEXT("TAKE FIELD RADIO"):FString();};
 It.Use=[Weak]{if(Weak.IsValid() && Weak->FieldRadio) Weak->FieldRadio->Take();};
 It.Examine=[] {return TEXT("SARO field set. Battery in, channel marked. Small enough to keep on me.");};
 M->Inter->Add(It);
 for(auto C:Copies) if(C.IsValid()) C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 return true;
}
// FIX-20261110 (Tom, point 8): where the set lies when nobody carries it. Looked for once a second (the props are placed after
// the web, and a Story game after a Freeform one has it back on the desk); the place is the dresser's own top, from its bounds.
void FS47FieldRadio::Rest(double Dt)
{
 HallRetry-=Dt;if(!Root||HallRetry>0||!M)return;
 HallRetry=1;
 const UStaticMeshComponent* Dresser=M->IsFreeform()?AS47Props::PlacedMesh(TEXT("hallDresser")):nullptr;
 const bool bWant=Dresser!=nullptr;
 if(bWant==bHall)return;
 bHall=bWant;
 if(bHall)
 {
  const FBox B=Dresser->Bounds.GetBox();const FVector C=S47Three::ToThree(B.GetCenter());
  Root.SetPosition(FVector(C.X+.34,B.Max.Z/100.+.06,C.Z-.03));Root.SetRotation(FVector(0,PI-.25,0)); // its face to the corridor (+Z)
  UE_LOG(LogTemp,Display,TEXT("S47: field radio: on the hall dresser (%.2f %.2f %.2f)"),C.X+.34,B.Max.Z/100.+.06,C.Z-.03);
 }
 else{Root.SetPosition(FVector(3.18,.840,2.70));Root.SetRotation(FVector(0,.2,0));}
}
bool FS47FieldRadio::DaleSilent() const
{
 if(!M||!M->IsFreeform()||!M->Freeform)return false;
 if(M->Freeform->Happenings&&M->Freeform->Happenings->DaleHushedForBig())return true;
 // FINALE-20261201 (s47.tension.Finale): his bench is empty on night 30 from 23:00 to dawn while the crew's leaving is to come or under
 // way, as before the big night (only his chatter: HearsDaleNow; the missions' lines go through Message as before)
 const double Clock=M->Freeform->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const bool bOver=M->SkyVisitors&&M->SkyVisitors->AgendaLeftNight()==Night&&!M->SkyVisitors->FormationData().bActive;
 return S47Tension::FinaleSilent(S47Tension::FinaleOn(),S47AlienAgenda::LeaveShowOn(),Night,bOver,S47NightTiers::NightHour(FMath::Fmod(Clock,86400.)/3600.));
}
bool FS47FieldRadio::Message(const FString& Text,bool bDeskToo,TFunction<void()> OnHeard)
{
 // NIGHT-20261110: a set never taken off the SARO desk is still on, and is heard in the building (the big night's Dale, play n18).
 if(!M||bLeftOut||(!bOwned&&!(bDeskToo&&OnDesk()&&InSaroBuilding(M))))return false;
 // CB-WALKIE-20261108: the walkie is Dale's. His come on channel 1 only, under the set's own caption head; a voice that is too
 // broken to make out comes on whatever channel it is on.
 FString Who,Said=Text;
 if(Text.StartsWith(TEXT("DALE: "))){if(Chan!=1)return false;Who=TEXT("DALE");Said=Text.Mid(6);if(M->Freeform)LastDale=M->Freeform->Clock();}
 ++MessageCount; SinceMessage=0; SinceLoud=0;
 // DALE-WIRE-20261109: what he said, whole, is what his takes are looked up by.
 const FString Whole=Said;
 // Record a lead with its delivery, including the sentences it adds to the night's notebook.
 if(!Who.IsEmpty()&&M->IsFreeform()&&M->Freeform)
 {
  if(OnHeard)
  {
   const TWeakObjectPtr<US47Main> Main=M;
   OnHeard=[Main,Whole,After=MoveTemp(OnHeard)]
   {
    if(Main.IsValid()&&Main->Freeform)Main->Freeform->DaleSaid(Whole);
    After();
   };
  }
  else M->Freeform->DaleSaid(Whole);
 }
 // WALKIE-NOISE-20261124: his voice squawks out of the carried set (not the one on the desk)
 if(!Who.IsEmpty()&&bOwned)WalkieNoise(S47WalkieNoise::ReplyLoud,false);
 // GEAR-FLICKER-20261108: near something, words of his are lost in the noise, and the set crackles over them.
 if(!Who.IsEmpty()&&M->IsFreeform()&&M->Gear.IsValid())
 {
  Said=M->Gear->Broken(Said,MessageCount);
  if(Said!=Whole&&M->Audio&&Sound.Crackle(M->Audio,FMath::Max(.4,GearNoise)))++Crackled;
 }
 // DALE-WIRE-20261109: his own voice when the bank has a take for it (or for each of his parts of it, one after another; a part with
 // a place or a bearing in it stays text). The set's synthetic chatter only when nothing of his is played. The crackle above lies
 // over his words where they break up; the squelch opens and shuts round him and the roger beep comes after his last take.
 bool bVoiced=false;
 FS47DaleVoice::FPlan Plan;
 if(!Who.IsEmpty()&&M->IsFreeform()&&M->Audio)
 {
  if(!Voice)Voice=MakeShared<FS47DaleVoice>(M->Audio,TEXT("walkie"));
  // A caption of his still waiting for its first word is not lost under this one.
  if(bCaption){Voice->Stop();StepCaption();}
  Plan=Voice->PlanWalkie(Whole);
  bVoiced=Plan.Voiced()>0&&Voice->Play(Plan);
 }
 // D76-RECEIVER (Tom, d76: "CB-mumling kom på walkien der Dales stemme manglet"): CB-SOUND-20261115 put a far over (a stranger's
 // recorded mumble) under a line of his without a take, so Dale sounded like somebody else. Now a line of his without a take is
 // his words in the caption with the set's squelch opening and shutting round them; the mumble, or the set's own made chatter
 // when the build has no clips, is only for a voice that is nobody's (too broken to make out).
 const bool bDale=!Who.IsEmpty();
 const bool bQuietDale=bDale&&!bVoiced&&M->Audio;
 const bool bHeard=bVoiced||bQuietDale||(M->Audio&&!bDale&&(S47FieldRadioSet::FarOver(M->Audio,S47FieldRadioSet::MessageSeconds-.2)||Sound.Message(M->Audio)));
 if(bVoiced)
 {
  S47FieldRadioSet::Squelch(M->Audio,0,.16,.08);
  S47FieldRadioSet::Squelch(M->Audio,.08,Plan.Seconds,.035,false,true);
  S47FieldRadioSet::Squelch(M->Audio,Plan.Seconds+.02,.22,.1,true);
 }
 else if(bQuietDale){S47FieldRadioSet::Squelch(M->Audio,0,.16,.08);S47FieldRadioSet::Squelch(M->Audio,S47FieldRadioSet::MessageSeconds+.02,.22,.1,true);}
 if(bHeard)S47FieldRadioSet::Roger(M->Audio,bVoiced?Plan.Seconds+.05:S47FieldRadioSet::MessageSeconds);
 // Anything but Dale is the set itself breaking up: it is only heard (the broken voice and the squelch), never told in words.
 // A caption is for words somebody says.
 if(M->UI&&!Who.IsEmpty())
 {
  const FString Line=Head(Chan,Who)+TEXT(": ")+Said;
  const float Reading=FMath::Clamp(3.f+Said.Len()/18.f,6.f,11.f);
  // With his voice: up at his first word, down at his last (takes.json), on the sound's clock. Words of it that are only text
  // (a report he passes on) keep the time to read them.
  if(bVoiced)
  {
   bCaption=true;bCaptionAll=Plan.All();CaptionLine=Line;CaptionStart=Plan.SpeechStart;CaptionEnd=Plan.SpeechEnd;CaptionReading=Reading;
   CaptionHeard=MoveTemp(OnHeard);StepCaption();
  }
  else
  {
   bCaption=false;
   M->UI->Toast(Line,Reading);
   if(OnHeard)OnHeard();
  }
 }
 UE_LOG(LogTemp,Display,TEXT("S47: walkie message on channel %d, sound %d, voice %d of %d: %s"),Chan,bHeard,bVoiced?Plan.Voiced():0,Plan.Parts.Num(),*Text);
 return true;
}
bool FS47FieldRadio::DaleSpeaking() const{return Voice&&Voice->Playing();}
bool FS47FieldRadio::DaleOnAir(const US47Main* M){return M&&M->FieldRadio.IsValid()&&M->FieldRadio->DaleSpeaking();}
void FS47FieldRadio::StepCaption()
{
 if(!bCaption)return;
 if(!M||!M->UI){bCaption=false;CaptionHeard=nullptr;return;}
 const double At=Voice?Voice->Clock():-1.;
 // A lead cut off before the first word may be tried again by its source.
 if(CaptionHeard&&(At<0||Chan!=1||!CarriedOrDesk(M))){bCaption=false;CaptionHeard=nullptr;return;}
 if(At>=0&&At<CaptionStart)return;
 bCaption=false;
 const TFunction<double()> Clock=Voice&&At>=0?Voice->CaptionClock():TFunction<double()>();
 const double For=!Clock?CaptionReading:FMath::Max(.01,FMath::Max(CaptionEnd-At,bCaptionAll?0.:CaptionReading-(At-CaptionStart)));
 M->UI->Toast(CaptionLine,float(For),Clock);
 if(TFunction<void()> Heard=MoveTemp(CaptionHeard))Heard();
}

// ---------- the player's own hand on it (WALKIE-USE-20261108) ----------
void FS47FieldRadio::BindKeys()
{
 if(!M)return;
 bKeysBound=true;
 TWeakObjectPtr<US47Main> WeakMain=M;
 M->OnAction(TEXT("walkie"),[WeakMain]{return WeakMain.IsValid()&&WeakMain->FieldRadio.IsValid()&&WeakMain->FieldRadio->PressTalk();});
 M->OnAction(TEXT("channel"),[WeakMain]
 {
  if(!WeakMain.IsValid()||!WeakMain->FieldRadio.IsValid()||WeakMain->Mode!=US47Main::EMode::Play||WeakMain->ModalOpen())return false;
  WeakMain->FieldRadio->NextChannel();return true;
 });
}
void FS47FieldRadio::NextChannel()
{
 if(!bOwned||bLeftOut){if(M&&M->UI)M->UI->Toast(TEXT("No walkie on you to turn."),3);return;}
 Chan=Chan%Channels+1;SinceTouch=0;
 // DALE-WIRE-20261109: his voice is on channel 1, and goes with the turn of the knob.
 if(Voice)Voice->Stop();
 // A look at the service band still to come goes with the turn of the knob; an answer still to come does not.
 if(bBandPending){Then=nullptr;ThenIn=-1;bBandPending=false;}
 if(!M)return;
 if(M->Audio){S47FieldRadioSet::Click(M->Audio);S47FieldRadioSet::Squelch(M->Audio,.05,.18,.08);}
 if(M->UI)M->UI->Toast(Head(Chan)+TEXT(": ")+ChannelLine(),4);
 UE_LOG(LogTemp,Display,TEXT("S47: walkie turned to channel %d"),Chan);
 // WALKIE-CHANNELS-20261118: the wait for what comes on 2 or 3 by itself starts over with the knob.
 OffIdle=0;OffNext=FMath::FRandRange(35.f,70.f);
 // The service band: anything on it, out here? A moment, as the squelch settles. The wagon's carrier first; else, now and then,
 // the district's own traffic.
 if(Chan==2&&ThenIn<0&&M->IsFreeform()&&M->Freeform)
 {
  Then=[this]
  {
   if(!M||Chan!=2||!M->Freeform)return;
   const FString OnBand=M->Freeform->Predecessor?M->Freeform->Predecessor->ServiceBand():FString();
   if(!OnBand.IsEmpty())Carrier(OnBand);
   else if(FMath::FRand()<.5f)TryBand();
  };
  ThenIn=1.4;bBandPending=true;
 }
 // Nobody's channel: rarely, something almost a voice as the squelch settles.
 else if(Chan==3&&ThenIn<0&&M->IsFreeform()&&M->Freeform)
 {
  Then=[this]{TryNobodys(true);};
  ThenIn=1.6;bBandPending=true;
 }
}
void FS47FieldRadio::KeyUp(const FString& Says)
{
 TxLeft=1.5;SinceTouch=0;SinceLoud=0;++MessageCount;
 if(M&&M->Audio){S47FieldRadioSet::Click(M->Audio);S47FieldRadioSet::Squelch(M->Audio,1.36,.22,.12,true);S47FieldRadioSet::Roger(M->Audio,1.3);}
 if(M&&M->UI)M->UI->Toast(FString(TEXT("YOU: "))+Says,2.6f);
 UE_LOG(LogTemp,Display,TEXT("S47: walkie keyed on channel %d"),Chan);
 WalkieNoise(S47WalkieNoise::CallLoud,true); // WALKIE-NOISE-20261124
}
void FS47FieldRadio::WalkieNoise(double Loud,bool bCall)
{
 if(!S47WalkieNoise::On()||!M||!M->IsFreeform()||!M->Freeform||!M->Player||!bOwned||bLeftOut||M->Freeform->InTutorial())return;
 const FVector Eye=S47Three::ToThree(M->Player->EyeUE());
 // On the world's noise channel, as the flash: whatever hears noises hears it by its own rules (S47Noise.h)
 S47Noise::Make(Eye,Loud,bCall?TEXT("the walkie keyed"):TEXT("Dale's voice from the walkie"),true);
 const bool bIn=M->Freeform->Taken&&M->Freeform->Taken->Indoors();
 double Best=TNumericLimits<double>::Max();ES47Appearance Who=ES47Appearance::Num;
 for(const FPresence& P:Nearby()){if(!P.bActive||P.Who==ES47Appearance::Taken)continue;const double D=FVector::Distance(Eye,P.At);if(D<Best){Best=D;Who=P.Who;}}
 // Fair play: nothing near enough, nothing more
 if(!S47WalkieNoise::Heard(Best,Loud,bIn,true))return;
 const double Points=bCall?S47WalkieNoise::CallAttention:S47WalkieNoise::ReplyAttention;
 if(M->Freeform->RulesLive()&&M->Freeform->Attention)M->Freeform->Attention->Add(Points,bCall?TEXT("the walkie keyed with something near"):TEXT("Dale's voice on the walkie with something near"));
 // What the player hears: the set's hiss breaks open after the over, the crackle over it, the night's small life goes still a moment
 SinceLoud=0;
 if(M->Audio)
 {
  S47FieldRadioSet::Squelch(M->Audio,bCall?1.6:.1,.9,.14);
  if(Sound.Crackle(M->Audio,1.))++Crackled;
  if(M->Audio->Night&&M->Audio->Ctx.IsValid()&&!M->Audio->Night->IsStill())
  {
   M->Audio->Night->Still();
   const TWeakObjectPtr<US47Audio> W=M->Audio;
   M->Audio->Ctx->SetTimeout(8.,[W]{if(W.IsValid()&&W->Night&&W->Night->IsStill())W->Night->Back(3.);});
  }
 }
 if(!bNoiseThought&&M->UI){bNoiseThought=true;M->UI->Thought(S47WalkieNoise::Thought(),4.f,true);} // (once: the queue keeps it until it is shown, REVIEW2-20261124)
 if(bCall&&M->Freeform->Predecessor)M->Freeform->Predecessor->WalkieCarried(FS47FreeformSession::NightOf(M->Freeform->Clock()));
 UE_LOG(LogTemp,Display,TEXT("S47: walkie noise: heard by %s at %.0f m (%s, loudness %.1f, range %.0f m%s), attention +%.1f, night %d"),
  Who==ES47Appearance::Num?TEXT("a visit"):S47AlienVoice::Name(Who),Best,bCall?TEXT("the call"):TEXT("Dale's voice"),Loud,S47WalkieNoise::Range(Loud,bIn),bIn?TEXT(", through walls"):TEXT(""),Points,FS47FreeformSession::NightOf(M->Freeform->Clock()));
}
bool FS47FieldRadio::PressTalk()
{
 if(!M||M->Mode!=US47Main::EMode::Play||M->bPausedByMenu||M->ModalOpen())return false;
 if(M->Story&&(M->Story->IsPaused()||M->Story->IsCinematic()))return false;
 if(!bOwned||bLeftOut)
 {
  if(M->UI)M->UI->Toast(bLeftOut?TEXT("The walkie isn't on you. It's out there somewhere."):*FString::Printf(TEXT("No walkie on you. SARO's field set is %s."),Where()),4);
  return true;
 }
 if(HailLeft>0){Answer();return true;}
 // (keyed before the look at the service band: the call itself listens there)
 if(bBandPending){Then=nullptr;ThenIn=-1;bBandPending=false;}
 // WALKIE-CE5-20261118: channel 3 at their lights: each press one key of the player's pattern, until a pause ends it (EndKeys).
 if(Chan==3&&(Ch3Keys>0||(TxLeft<=0&&ThenIn<0&&Ce5Listens())))
 {
  ++Ch3Keys;Ch3Idle=0;TxLeft=FMath::Max(TxLeft,.25);SinceTouch=0;SinceLoud=0;++MessageCount;
  if(M->Audio){S47FieldRadioSet::Click(M->Audio);S47FieldRadioSet::Squelch(M->Audio,0,.14,.1);}
  if(Ch3Keys==1&&M->UI)M->UI->Toast(TEXT("YOU: (keying the set on nobody's channel)"),2.6f);
  if(Ch3Keys==1)WalkieNoise(S47WalkieNoise::CallLoud,true); // WALKIE-NOISE-20261124: once a pattern
  UE_LOG(LogTemp,Display,TEXT("S47: walkie keyed on channel 3 at their lights (%d)"),Ch3Keys);
  return true;
 }
 // Already on the air, or waiting for what comes back.
 if(TxLeft>0||ThenIn>=0)return true;
 KeyUp(Chan==1?TEXT("SARO night to Dale. Come in."):TEXT("Anybody on this channel?"));
 Then=[this]{Reply();};ThenIn=FMath::FRandRange(1.9f,3.f);
 return true;
}
FS47FieldRadio::EBack FS47FieldRadio::BackFor(bool bSomethingNear,float Roll)
{
 // Neither is sure: a far car on 49 MHz sounds like something under the hiss, and something near does not always answer.
 const float Voice=bSomethingNear?.7f:.2f;
 return FMath::Clamp(Roll,0.f,1.f)<Voice?EBack::Voice:EBack::Squelch;
}
bool FS47FieldRadio::Ce5Listens(FString* Place,bool* bLights) const
{
 if(!M||!M->IsFreeform()||!M->Freeform)return false;
 const bool bL=M->Freeform->Happenings.IsValid()&&M->Freeform->Happenings->LightsSignal(Place);
 if(bLights)*bLights=bL;
 return M->Freeform->WalkieListens(bL);
}
void FS47FieldRadio::EndKeys()
{
 const int32 N=Ch3Keys;Ch3Keys=0;Ch3Idle=0;
 using EBackNow=FS47FreeformSession::EWalkieBack;
 FString Place;bool bLights=false;EBackNow Back=EBackNow::NotNow;
 if(Ce5Listens(&Place,&bLights))Back=M->Freeform->AnswerWalkie(N,Place,bLights);
 if(Back==EBackNow::Answer||Back==EBackNow::Echo){Then=[this,N]{Pattern(N);};ThenIn=FMath::FRandRange(1.4f,2.4f);}
 else if(Back==EBackNow::Silence){Then=[this]{SinceTouch=0;if(M&&M->Audio)S47FieldRadioSet::Squelch(M->Audio,0,.5,.1,true);};ThenIn=1.6;}
 else{Then=[this]{Reply();};ThenIn=FMath::FRandRange(1.9f,3.f);}
 UE_LOG(LogTemp,Display,TEXT("S47: walkie channel 3: %d keys, %s"),N,Back==EBackNow::Answer?TEXT("answered (CE-5)"):Back==EBackNow::Echo?TEXT("the calibration line's answer again"):Back==EBackNow::Silence?TEXT("nothing came back (CE-5 tried)"):TEXT("an ordinary call"));
}
void FS47FieldRadio::Pattern(int32 Keys)
{
 // A carrier comes up on nobody's channel (as Carrier's: the squelch held open, a thin steady whine), the player's count of clicks
 // in it at an even spacing, then something like a voice in the hiss (the set's own broken message), and it drops.
 if(!M||!bOwned||bLeftOut||Chan!=3)return;
 const int32 N=FMath::Clamp(Keys,S47CloseEncounter::SignalMin,S47CloseEncounter::SignalMax);
 constexpr double Lead=.6,Gap=.42;
 const double ClicksEnd=Lead+N*Gap,Len=ClicksEnd+2.2;
 ++MessageCount;SinceLoud=0;SinceTouch=0;SinceMessage=0;
 if(M->Audio)
 {
  S47FieldRadioSet::Squelch(M->Audio,0,Len,.05);
  M->Audio->Beep(1020.f,float(Len-.1),.010f,.05f,TEXT("sine"));
  for(int32 I=0;I<N;++I)M->Audio->Beep(1850.f,.018f,.09f,float(Lead+I*Gap),TEXT("square"));
  S47FieldRadioSet::Squelch(M->Audio,Len,.3,.1,true);
 }
 // ALIEN-VOICES-20261118 (CE-5): the voice under the hiss is the almost-voice in the set's band; without audio, as before
 Then=[this]{if(M&&M->Audio&&bOwned&&!bLeftOut&&Chan==3&&!S47AlienVoice::Moment(M->Audio,ES47Appearance::WalkieAnswer)&&!Sound.Message(M->Audio))S47FieldRadioSet::FarOver(M->Audio,1.6);};ThenIn=ClicksEnd+.15;
 if(M->UI)M->UI->Toast(Head(3)+FString::Printf(TEXT(": a carrier comes up, and %d clicks in it, spaced as yours. Then something like a voice under the hiss."),N),6);
 UE_LOG(LogTemp,Display,TEXT("S47: walkie channel 3: a carrier clicks the player's %d keys back"),N);
}
void FS47FieldRadio::Carrier(const FString& OnBand)
{
 // An open carrier: the squelch held open, a thin steady whine under it. What the player makes of it is the band's own reading.
 if(M&&M->Audio){S47FieldRadioSet::Squelch(M->Audio,0,2.4,.05);M->Audio->Beep(1020.f,2.2f,.010f,.05f,TEXT("sine"));}
 if(M&&M->UI)M->UI->Toast(Head(2)+TEXT(": ")+OnBand,8);
 SinceTouch=0;
}
bool FS47FieldRadio::OpenBurst(double Seconds)
{
 // OUT-AIRS-20261204: the squelch breaks open on whatever channel it is on, held for the burst, and closes on its tail; the set comes
 // up into view as if just touched (S47Crosstalk::OutAir keys the motif in it)
 if(!M||!bOwned||bLeftOut||!FMath::IsFinite(Seconds)||Seconds<=0)return false;
 const double S=FMath::Clamp(Seconds,.5,8.);
 if(M->Audio){S47FieldRadioSet::Squelch(M->Audio,0,S,.08);S47FieldRadioSet::Squelch(M->Audio,S,.3,.1,true);}
 SinceLoud=0;SinceTouch=0;HoldUp=FMath::Max(HoldUp,S+HeldUpAfterTouch);
 return true;
}
// ---------- what else is on channels 2 and 3 (WALKIE-CHANNELS-20261118) ----------
namespace
{
 // The service band's exchanges, as runs of FS47RadioTips::ServiceBandTalk: a call and its answer go together. After: an exchange
 // that follows up another (the cows found, after the cows called in), heard only once that one has been. The self-test holds the
 // runs to the list: every line in one run, in order.
 struct FBandRun{int32 From,Num,After;};
 constexpr FBandRun BandRuns[]={{0,2,-1},{2,1,-1},{3,2,-1},{5,1,-1},{6,1,-1},{7,1,-1},{8,1,-1},{9,3,-1},{12,1,-1},{13,1,-1},{14,1,2},
  {15,1,-1},{16,1,-1},{17,1,-1},{18,1,-1},{19,1,-1},{20,1,-1},{21,1,-1},{22,2,-1}};
}
int32 FS47FieldRadio::BandExchanges(){return UE_ARRAY_COUNT(BandRuns);}
TArray<int32> FS47FieldRadio::BandExchange(int32 Group)
{
 TArray<int32> Out;
 if(Group<0||Group>=BandExchanges())return Out;
 for(int32 I=0;I<BandRuns[Group].Num;++I)Out.Add(BandRuns[Group].From+I);
 return Out;
}
int32 FS47FieldRadio::NextBand(const TArray<int32>& Heard,uint32 Roll)
{
 const int32 Lines=FS47RadioTips::ServiceBandTalk().Num();
 TArray<int32> Free;
 for(int32 G=0;G<BandExchanges();++G)
  if(!Heard.Contains(G)&&BandRuns[G].From+BandRuns[G].Num<=Lines&&(BandRuns[G].After<0||Heard.Contains(BandRuns[G].After)))Free.Add(G);
 return Free.IsEmpty()?INDEX_NONE:Free[int32(Roll%uint32(Free.Num()))];
}
FString FS47FieldRadio::AirText(const FAir& In,const TArray<int32>& Nobody)
{
 // "night|band,band|0 or 1|nobody,nobody"
 const auto Join=[](const TArray<int32>& L){FString S;for(int32 I=0;I<L.Num();++I){if(I)S+=TEXT(",");S+=FString::FromInt(L[I]);}return S;};
 return FString::Printf(TEXT("%d|%s|%d|%s"),In.Night,*Join(In.Band),In.bNobody?1:0,*Join(Nobody));
}
FS47FieldRadio::FAir FS47FieldRadio::AirFrom(const FString& Text,TArray<int32>& Nobody)
{
 FAir Out;Nobody.Reset();
 TArray<FString> Parts;Text.ParseIntoArray(Parts,TEXT("|"),false);
 if(Parts.Num()!=4||!Parts[0].IsNumeric())return Out;
 const auto Split=[](const FString& S,int32 Below,TArray<int32>& Into){TArray<FString> E;S.ParseIntoArray(E,TEXT(","));for(const FString& X:E){if(!X.IsNumeric())continue;const int32 N=FCString::Atoi(*X);if(N>=0&&N<Below&&!Into.Contains(N))Into.Add(N);}};
 Out.Night=FCString::Atoi(*Parts[0]);Out.bNobody=Parts[2]==TEXT("1");
 Split(Parts[1],BandExchanges(),Out.Band);Split(Parts[3],FS47RadioTips::NobodysTalk().Num(),Nobody);
 return Out;
}
bool FS47FieldRadio::OffAirFree() const
{
 return !DaleSpeaking()&&HailLeft<=0&&!bCaption&&!(M&&M->CB.IsValid()&&M->CB->bBusy);
}
double FS47FieldRadio::NobodysChance(int32 Night){return Night>=5?.3:.06;}
bool FS47FieldRadio::NobodysMay(int32 Night,bool bHeardTonight,bool bCe5,bool bDaleOn,float Roll)
{
 return !bHeardTonight&&!bCe5&&!bDaleOn&&Roll<NobodysChance(Night);
}
bool FS47FieldRadio::TryBand()
{
 if(!M||!bOwned||bLeftOut||Chan!=2||!M->IsFreeform()||!M->Freeform||!OffAirFree())return false;
 Air.Tonight(FS47FreeformSession::NightOf(M->Freeform->Clock()));
 const int32 G=NextBand(Air.Band,uint32(FMath::Rand()));
 if(G==INDEX_NONE)return false;
 Air.Band.Add(G);Band(G,0);
 return true;
}
void FS47FieldRadio::Band(int32 Group,int32 Part)
{
 // Somebody else's set on the band: the squelch opens on a far voice (the recorded mumble, or the set's own made chatter), the words
 // are the walkie's line, and it shuts. No roger beep: that is SARO's set's own.
 // (Not over Dale or a CB call: an answer still to come is let go.)
 if(!M||!bOwned||bLeftOut||Chan!=2||!OffAirFree())return;
 const TArray<int32> Run=BandExchange(Group);
 const TArray<const TCHAR*>& Talk=FS47RadioTips::ServiceBandTalk();
 if(!Run.IsValidIndex(Part)||!Talk.IsValidIndex(Run[Part]))return;
 const FString Said=Talk[Run[Part]];
 ++MessageCount;SinceMessage=0;SinceLoud=0;SinceTouch=0;
 const double Secs=FMath::Clamp(Said.Len()/15.,1.6,5.5);
 if(M->Audio)
 {
  S47FieldRadioSet::Squelch(M->Audio,0,.16,.08);
  if(!S47FieldRadioSet::FarOver(M->Audio,Secs))Sound.Message(M->Audio);
  S47FieldRadioSet::Squelch(M->Audio,Secs+.02,.22,.1,true);
 }
 const float Reading=FMath::Clamp(3.f+Said.Len()/18.f,5.f,10.f);
 if(M->UI)M->UI->Toast(Head(2)+TEXT(": ")+Said,Reading);
 UE_LOG(LogTemp,Display,TEXT("S47: walkie channel 2, the service band (%d.%d): %s"),Group,Part,*Said);
 // The answer after the call, once the call is read; it goes with the knob or a key, as the look at the band does.
 if(Part+1<Run.Num()){Then=[this,Group,Part]{Band(Group,Part+1);};ThenIn=Secs+FMath::FRandRange(1.2f,2.4f);bBandPending=true;}
}
bool FS47FieldRadio::TryNobodys(bool bTurned)
{
 if(!M||!bOwned||bLeftOut||Chan!=3||!M->IsFreeform()||!M->Freeform)return false;
 Air.Tonight(FS47FreeformSession::NightOf(M->Freeform->Clock()));
 const bool bCe5=Ch3Keys>0||Ce5Listens();
 const bool bDaleOn=!OffAirFree();
 if(!NobodysMay(Air.Night,Air.bNobody,bCe5,bDaleOn,FMath::FRand()))return false;
 const TArray<const TCHAR*>& Talk=FS47RadioTips::NobodysTalk();
 if(NobodyHeard.Num()>=Talk.Num())NobodyHeard.Reset();
 const int32 N=FS47RadioTips::PickTalk(NobodyHeard,Talk.Num(),uint32(FMath::Rand()));
 if(!Talk.IsValidIndex(N))return false;
 NobodyHeard.Add(N);Air.bNobody=true;
 ++MessageCount;SinceMessage=0;SinceLoud=0;SinceTouch=0;
 if(M->Audio)
 {
  // The almost-voice in the set's band, as the CE-5 answer has it; without that, the set's own broken voice.
  S47FieldRadioSet::Squelch(M->Audio,0,2.6,.05);
  if(!S47AlienVoice::Moment(M->Audio,ES47Appearance::WalkieAnswer)&&!Sound.Message(M->Audio))S47FieldRadioSet::FarOver(M->Audio,1.8);
  S47FieldRadioSet::Squelch(M->Audio,2.6,.3,.1,true);
 }
 if(M->UI)M->UI->Toast(Head(3)+TEXT(": ")+Talk[N],6);
 UE_LOG(LogTemp,Display,TEXT("S47: walkie channel 3, nobody's (%s, night %d): %s"),bTurned?TEXT("on the turn"):TEXT("left on it"),Air.Night,Talk[N]);
 return true;
}
void FS47FieldRadio::StepOffChannels(double Dt)
{
 // Left on 2 or 3 with nothing else on the set: now and then the band's traffic, or a roll for nobody's.
 if(!bOwned||bLeftOut||(Chan!=2&&Chan!=3)||!M||!M->IsFreeform()||!M->Freeform)return;
 if(TxLeft>0||ThenIn>=0||Ch3Keys>0||!OffAirFree()||SinceMessage<8.||SinceTouch<4.)return;
 OffIdle+=Dt;
 if(OffIdle<OffNext)return;
 OffIdle=0;
 if(Chan==2)
 {
  // Near the wagon its carrier and the band's traffic take turns (the carrier when the band has nothing left tonight).
  const bool bCarrierTurn=bIdleCarrier;bIdleCarrier=!bIdleCarrier;
  const FString OnBand=bCarrierTurn&&M->Freeform->Predecessor?M->Freeform->Predecessor->ServiceBand():FString();
  if(!OnBand.IsEmpty())Carrier(OnBand);
  else if(!TryBand()&&!bCarrierTurn&&M->Freeform->Predecessor){const FString Again=M->Freeform->Predecessor->ServiceBand();if(!Again.IsEmpty())Carrier(Again);}
  OffNext=FMath::FRandRange(60.f,120.f);
 }
 else{TryNobodys(false);OffNext=FMath::FRandRange(80.f,150.f);}
}
void FS47FieldRadio::Reply()
{
 if(!M||!bOwned||bLeftOut)return;
 SinceTouch=0;
 // Something near is breaking up the set: what comes back is not Dale. Only heard, never told; and not always.
 if(RealNear>.05)
 {
  if(BackFor(true,FMath::FRand())==EBack::Voice)
  {
   ++MessageCount;SinceLoud=0;
   if(M->Audio)Sound.Message(M->Audio);
  }
  else if(M->Audio)S47FieldRadioSet::Squelch(M->Audio,0,.5,.1,true);
  UE_LOG(LogTemp,Display,TEXT("S47: walkie called on channel %d with a presence near: not Dale"),Chan);
  return;
 }
 FS47Predecessor* Dale=M->IsFreeform()&&M->Freeform?M->Freeform->Predecessor.Get():nullptr;
 if(Chan==1&&Dale)
 {
  const FString Back=Dale->AnswerWalkie();
  if(!Back.IsEmpty()&&Message(Back))return;
 }
 if(Chan==2&&Dale)
 {
  const FString OnBand=Dale->ServiceBand();
  if(!OnBand.IsEmpty()){Carrier(OnBand);return;}
 }
 // Nobody: the squelch opens on nothing and shuts again; now and then a far voice on the channel that is nobody's business.
 if(BackFor(false,FMath::FRand())==EBack::Voice&&M->Audio&&(S47FieldRadioSet::FarOver(M->Audio,FMath::FRandRange(1.5f,3.5f))||Sound.Message(M->Audio))){++MessageCount;SinceLoud=0;}
 else if(M->Audio)S47FieldRadioSet::Squelch(M->Audio,0,.5,.1,true);
 UE_LOG(LogTemp,Display,TEXT("S47: walkie called on channel %d: nobody"),Chan);
}
bool FS47FieldRadio::Hail(const FHail& Words,TFunction<void()> OnAnswer,TFunction<void()> OnMissed)
{
 if(!bOwned){DeskCall(Words);return false;}
 // Not while the player is on the air, or waiting for what comes back: that call gets its answer first.
 // (Nor over his own voice still on the set, DALE-WIRE-20261109: he finishes first.)
 if(!M||!bOwned||bLeftOut||Chan!=1||HailLeft>0||TxLeft>0||ThenIn>=0||DaleSpeaking()||Words.First.IsEmpty())return false;
 HailWords=Words;HailAnswer=MoveTemp(OnAnswer);HailMissed=MoveTemp(OnMissed);
 HailLeft=S47FieldRadioSet::HailSeconds;HailAgainIn=S47FieldRadioSet::HailAgainSeconds;HailCount=1;SinceTouch=0;
 if(M->Audio)S47FieldRadioSet::Call(M->Audio);
 Message(FString(TEXT("DALE: "))+Words.First);
 // The first few times, what answers it.
 if(HintsShown<3&&M->UI){++HintsShown;M->UI->Toast(FString::Printf(TEXT("%s answers the walkie."),*S47Keys::Label(TEXT("walkie"))),5);}
 UE_LOG(LogTemp,Display,TEXT("S47: walkie: Dale hails on channel 1"));
 return true;
}
bool FS47FieldRadio::EmptyHiss()
{
 if(!M||!M->Audio||bLeftOut)return false;
 if(bOwned)
 {
  if(Chan!=1||HailLeft>0||TxLeft>0||ThenIn>=0||DaleSpeaking())return false;
  S47FieldRadioSet::Squelch(M->Audio,0,2.6,.6);S47FieldRadioSet::Squelch(M->Audio,2.6,.5,.6,true);
  SinceLoud=0;
  UE_LOG(LogTemp,Display,TEXT("S47: walkie: channel 1 opens on nobody (the set in hand)"));
  return true;
 }
 if(!Root||!M->Player)return false;
 const FVector At=Root.WorldPosition();
 if(FVector::Distance(S47Three::ToThree(M->Player->EyeUE()),At)>DeskHearing)return false;
 S47FieldRadioSet::DeskHiss(M->Audio,At,2.6);
 UE_LOG(LogTemp,Display,TEXT("S47: walkie: channel 1 opens on nobody (the set %s)"),Where());
 return true;
}
void FS47FieldRadio::DeskCall(const FHail& Words)
{
 // Nothing on the desk to call from: the set is out where the player was taken, or there is no hail at all.
 if(bLeftOut||Words.First.IsEmpty())return;
 const int32 Day=M&&M->IsFreeform()&&M->Freeform?M->Freeform->Day():0;
 if(DeskDay==Day)return;
 if(M)
 {
  // Only where it can be heard: the set is built on the desk and the player is within earshot of it.
  if(!Root||!M->Player)return;
  const FVector At=Root.WorldPosition();
  if(FVector::Distance(S47Three::ToThree(M->Player->EyeUE()),At)>DeskHearing)return;
  if(M->Audio)S47FieldRadioSet::DeskCall(M->Audio,At);
  if(DeskHints<3&&M->UI){++DeskHints;M->UI->Toast(bHall?TEXT("Something on the hall dresser gives two beeps and a hiss."):TEXT("Something on the control room desk gives two beeps and a hiss."),5);}
 }
 DeskDay=Day;++DeskCallCount;
 UE_LOG(LogTemp,Display,TEXT("S47: walkie: Dale's hail heard from the desk, day %d"),Day);
}
void FS47FieldRadio::Answer()
{
 const TFunction<void()> Said=MoveTemp(HailAnswer);
 HailLeft=HailAgainIn=0;HailAnswer=nullptr;HailMissed=nullptr;
 KeyUp(TEXT("Go ahead, Dale."));
 Then=Said;ThenIn=1.6;
 UE_LOG(LogTemp,Display,TEXT("S47: walkie: Dale's hail answered"));
}
void FS47FieldRadio::EndHail(bool bHeardGiveUp)
{
 const TFunction<void()> Missed=MoveTemp(HailMissed);
 HailLeft=HailAgainIn=0;HailAnswer=nullptr;HailMissed=nullptr;
 if(bHeardGiveUp&&!HailWords.GiveUp.IsEmpty())Message(FString(TEXT("DALE: "))+HailWords.GiveUp);
 UE_LOG(LogTemp,Display,TEXT("S47: walkie: Dale's hail %s"),bHeardGiveUp?TEXT("went unanswered"):TEXT("was not heard"));
 if(Missed)Missed();
}
void FS47FieldRadio::StepHand(double Dt)
{
 SinceLoud+=Dt;SinceTouch+=Dt;TxLeft=FMath::Max(0.,TxLeft-Dt);
 if(!bKeysBound)BindKeys();
 if(HailLeft>0)
 {
  // The set gone from hand, or turned off his channel: he is not heard, and he does not know why.
  if(!bOwned||bLeftOut||Chan!=1)EndHail(false);
  else
  {
   HailLeft-=Dt;HailAgainIn-=Dt;
   if(HailCount<2&&HailAgainIn<=0&&!HailWords.Again.IsEmpty()){++HailCount;if(M&&M->Audio)S47FieldRadioSet::Call(M->Audio);Message(FString(TEXT("DALE: "))+HailWords.Again);}
   if(HailLeft<=0)EndHail(true);
  }
 }
 // WALKIE-CE5-20261118: the player's keys on channel 3 end at a pause (or go with the set or the knob)
 if(Ch3Keys>0)
 {
  Ch3Idle+=Dt;
  if(!bOwned||bLeftOut||Chan!=3){Ch3Keys=0;Ch3Idle=0;}
  else if(Ch3Idle>S47CloseEncounter::SignalGap)EndKeys();
 }
 if(ThenIn>=0)
 {
  ThenIn-=Dt;
  if(ThenIn<0){const TFunction<void()> Do=MoveTemp(Then);Then=nullptr;bBandPending=false;if(Do)Do();}
 }
 StepOffChannels(Dt); // WALKIE-CHANNELS-20261118
 // A report that waited: said by Dale on the walkie once he is free and the set is on his channel, or let go after a while.
 for(FHeldTip& Held:HeldTips)Held.Age+=Dt;
 HeldTips.RemoveAll([](const FHeldTip& Held){return Held.Age>HeldTipSeconds;});
 if(!HeldTips.IsEmpty()&&ThenIn<0&&TxLeft<=0&&Deliver(HeldTips[0].Tip)){const TFunction<void()> Heard=MoveTemp(HeldTips[0].OnHeard);HeldTips.RemoveAt(0);if(Heard)Heard();}
 StepQueue(Dt); // EVENTS-WAIT-20261127
}

// ---------- the CB and the walkie apart (CB-WALKIE-20261108) ----------
bool FS47FieldRadio::CbAtHand(const US47Main* M)
{
 // CB-TRUCK-20261109: under the dash, and only with the player in the seat. TRUCK-SWITCHES-20261118: and only with the set on
 // (US47World::bCbOn): switched off, nothing on 19 is heard and the callers try again later, as when it is busy.
 return M&&CbHeardAt(M->World&&M->World->bDriving&&M->World->bCbOn,false,false);
}
void FS47FieldRadio::CbSwitchSound(US47Main* M,bool bOn)
{
 // The set's switch: a click; coming on, the squelch opens for a breath and closes (its recorded tail when the build has it).
 if(!M||!M->Audio)return;
 S47FieldRadioSet::Click(M->Audio);
 if(bOn){S47FieldRadioSet::Squelch(M->Audio,.04,.16,.12);S47FieldRadioSet::Squelch(M->Audio,.2,.3,.1,true);}
}
bool FS47FieldRadio::InSaroBuilding(const US47Main* M)
{
 if(!M||(M->World&&M->World->bDriving))return false;
 if(!M->Web||!M->Player||M->Web->Area()!=TEXT("saro")||M->Player->OnRoof())return false; // (LADDERS-20261126: the roof is outside)
 for(const TCHAR* ZoneName:{TEXT("room.bounds"),TEXT("annex.zone.southDoor"),TEXT("annex.zone.corridor"),TEXT("annex.zone.recordsDoor"),TEXT("annex.zone.records")})
  if(M->Web->Rect(ZoneName).Contains(M->Player->Pos))return true;
 return false;
}
bool FS47FieldRadio::CbSay(US47Main* M,const TArray<FString>& Lines,const FString& Voice,TFunction<void()> OnBegun)
{
 // CB-TRUCK-20261109: nothing is heard on a CB the player is not sitting at.
 if(!M||Lines.IsEmpty()||!CbAtHand(M))return false;
 if(!M->CB.IsValid()&&IsValid(M->Audio))M->CB=MakeShared<FS47CB>(M->Audio);
 if(!M->CB.IsValid()||M->CB->bBusy)return false;
 // MSG-ONE-20261109: not over Dale's voice on the walkie; the caller tries again (as when the CB is busy).
 if(DaleOnAir(M))return false;
 TArray<FS47CBLine> Call;
 for(const FString& Said:Lines){FS47CBLine Each;Each.Text=Said;Each.Who=Voice;Each.By=TEXT("CB, a caller");Call.Add(Each);}
 // In the cab, from the set under the dash (FS47CB::Call: unset is in the cab with the player).
 TOptional<FVector> From;
 TWeakObjectPtr<US47Main> WeakMain=M;
 const TSharedRef<bool> bFirst=MakeShared<bool>(true);
 const double Took=M->CB->Call(Call,From,[WeakMain,OnBegun,bFirst](const FS47CBLine& Line,double Secs)
 {
  if(!WeakMain.IsValid()||!CbAtHand(WeakMain.Get()))return;
  if(*bFirst){*bFirst=false;if(OnBegun)OnBegun();}
  if(WeakMain->UI)WeakMain->UI->Toast(TEXT("CB: ")+Line.Text,float(Secs)+1.5f);
 });
 return Took>0;
}
// EVENTS-WAIT-20261127 (S47EventsWait.h): Dale's last task is still out (and the player's place read for it).
bool FS47FieldRadio::TaskOpenNow()
{
 FS47Predecessor* Dale=M&&M->IsFreeform()&&M->Freeform?M->Freeform->Predecessor.Get():nullptr;
 return Dale&&Dale->TaskOpen(M->Freeform->Clock());
}
void FS47FieldRadio::CountCallNight(double Clock)
{
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(CallsNight!=Night){CallsNight=Night;CallsCount=0;}
}
bool FS47FieldRadio::CallWouldWait()
{
 if(!S47EventsWait::On()||!M||!M->IsFreeform()||!M->Freeform)return false;
 const double Clock=M->Freeform->Clock();
 CountCallNight(Clock);
 return S47EventsWait::CallFate(true,TaskOpenNow(),!HeldTips.IsEmpty()||!Queued.IsEmpty(),Clock-LastCallClock,CallsCount)!=S47EventsWait::ECall::Now;
}
void FS47FieldRadio::StepQueue(double Dt)
{
 if(!S47EventsWait::On()||!M||!M->IsFreeform()||!M->Freeform){Queued.Reset();return;}
 QueueLook-=Dt;
 if(QueueLook>0)return;
 QueueLook=1;
 const double Clock=M->Freeform->Clock();
 CountCallNight(Clock);
 // Read every second, so that a place passed on the way is reached even with nothing waiting.
 const bool bOpen=TaskOpenNow();
 if(bOpen!=bTaskWasOpen){bTaskWasOpen=bOpen;if(!bOpen&&!Queued.IsEmpty())UE_LOG(LogTemp,Display,TEXT("S47: events wait: Dale's task is over, %d call-through(s) waiting"),Queued.Num());}
 // What waited too long (45 game minutes), came in on another night or is past its dawn is let go, silently.
 Queued.RemoveAll([Clock](const FQueuedCall& Q)
 {
  const bool bOld=S47EventsWait::QueuedStale(Q.Clock,Clock);
  if(bOld)UE_LOG(LogTemp,Display,TEXT("S47: events wait: a waiting call-through let go, too old to pass on: %s"),*Q.Tip);
  return bOld;
 });
 if(Queued.IsEmpty()||!HeldTips.IsEmpty()||ThenIn>=0||TxLeft>0)return;
 const S47EventsWait::ECall Fate=S47EventsWait::CallFate(true,bOpen,false,Clock-LastCallClock,CallsCount);
 if(Fate==S47EventsWait::ECall::Queue)return;
 FQueuedCall Q=MoveTemp(Queued[0]);Queued.RemoveAt(0);
 if(Fate==S47EventsWait::ECall::Drop){UE_LOG(LogTemp,Display,TEXT("S47: events wait: %d call-throughs tonight already, let go: %s"),CallsCount,*Q.Tip);return;}
 UE_LOG(LogTemp,Display,TEXT("S47: events wait: a waiting call-through goes to Dale now (%d still waiting): %s"),Queued.Num(),*Q.Tip);
 if(Deliver(Q.Tip)){if(Q.OnHeard)Q.OnHeard();return;}
 HeldTips.Add({Q.Tip,0.,MoveTemp(Q.OnHeard)});
}
void FS47FieldRadio::Report(US47Main* M,const FString& Tip,TFunction<void()> OnHeard)
{
 if(!M||Tip.IsEmpty())return;
 // EVENTS-WAIT-20261127: one Dale task at a time; a gap between call-throughs; a few a night.
 if(S47EventsWait::On()&&M->FieldRadio.IsValid()&&M->IsFreeform()&&M->Freeform)
 {
  FS47FieldRadio& R=*M->FieldRadio;
  const double Clock=M->Freeform->Clock();
  R.CountCallNight(Clock);
  const S47EventsWait::ECall Fate=S47EventsWait::CallFate(true,R.TaskOpenNow(),!R.HeldTips.IsEmpty()||!R.Queued.IsEmpty(),Clock-R.LastCallClock,R.CallsCount);
  if(Fate==S47EventsWait::ECall::Drop){UE_LOG(LogTemp,Display,TEXT("S47: events wait: %d call-throughs tonight already, let go: %s"),R.CallsCount,*Tip);return;}
  if(Fate==S47EventsWait::ECall::Queue)
  {
   if(R.Queued.Num()>=S47EventsWait::MostQueued)R.Queued.RemoveAt(0);
   R.Queued.Add({Tip,MoveTemp(OnHeard),Clock});
   UE_LOG(LogTemp,Display,TEXT("S47: events wait: a call-through waits for Dale's last task (%d waiting): %s"),R.Queued.Num(),*Tip);
   return;
  }
 }
 if(M->FieldRadio.IsValid()&&M->FieldRadio->Deliver(Tip)){if(OnHeard)OnHeard();return;}
 // Nobody to hear it on yet: it waits for Dale on the walkie, free and on his channel.
 if(!M->FieldRadio.IsValid())return;
 auto& Held=M->FieldRadio->HeldTips;
 if(Held.Num()>=3)Held.RemoveAt(0);
 Held.Add({Tip,0.,MoveTemp(OnHeard)});
 UE_LOG(LogTemp,Display,TEXT("S47: report waits for a CB or the walkie: %s"),*Tip);
}
bool FS47FieldRadio::CanDeliverLead() const
{
 return M&&M->Freeform&&M->UI&&!M->ModalOpen()&&!DaleSilent()&&OffAirFree()&&ThenIn<0&&TxLeft<=0&&HeldTips.IsEmpty();
}
bool FS47FieldRadio::TryLeadMessage(const FString& Text,TFunction<void()> OnHeard)
{
 return CanDeliverLead()&&Message(Text,true,MoveTemp(OnHeard));
}
bool FS47FieldRadio::TryReportLead(const FString& Tip,TFunction<void()> OnHeard)
{
 if(!CanDeliverLead())return false;
 if(S47EventsWait::On())
 {
  const double Clock=M->Freeform->Clock();
  CountCallNight(Clock);
  // A competing lead can be heard and marked as optional while the current task is still open.
  if(S47EventsWait::CallFate(true,false,false,Clock-LastCallClock,CallsCount)!=S47EventsWait::ECall::Now)return false;
 }
 return Deliver(Tip,MoveTemp(OnHeard));
}
void FS47FieldRadio::CountDeliveredCall()
{
 if(!S47EventsWait::On()||!M->IsFreeform()||!M->Freeform)return;
 const double Clock=M->Freeform->Clock();
 CountCallNight(Clock);++CallsCount;LastCallClock=Clock;
}
bool FS47FieldRadio::Deliver(const FString& Tip,TFunction<void()> OnHeard)
{
 if(!M||M->ModalOpen())return false;
 // The county has rung it through to Dale's bench, and he passes it on in his own words, on his channel. A summary like that is
 // never read out on the CB (the CB is the callers' own voices, FS47Happenings::Cb): while Dale is busy or the walkie is off his
 // channel, it waits for him.
 FS47Predecessor* Dale=M->IsFreeform()&&M->Freeform?M->Freeform->Predecessor.Get():nullptr;
 const FString Relay=Dale?Dale->RelayLine(Tip):FString();
 // (Nor over his own voice still on the set: DALE-WIRE-20261109.)
 if(Relay.IsEmpty()||HailLeft>0||DaleSpeaking())return false;
 if(OnHeard)
 {
  return Message(Relay,true,[this,Tip,After=MoveTemp(OnHeard)]
  {
   CountDeliveredCall();
   UE_LOG(LogTemp,Display,TEXT("S47: report passed on by Dale over the walkie: %s"),*Tip);
   After();
  });
 }
 if(!Message(Relay,true))return false; // FELT-WEEK1-REST (5): the desk set in SARO too
 CountDeliveredCall();
 UE_LOG(LogTemp,Display,TEXT("S47: report passed on by Dale over the walkie: %s"),*Tip);
 return true;
}

void FS47FieldRadio::Talk(const FVector& At){if(M&&M->Audio)Sound.Talk(M->Audio,At);}

void FS47FieldRadio::Take()
{
 if(bOwned || bLeftOut || !bAvailable || bUnsupported || !Root || !Root.Shown() || !M || !M->Player) return;
 if(FVector::Distance(M->Player->Pos,Root.WorldPosition())>2.4) return;
 bOwned=true; Root.SetVisible(false);
 if(Hit.IsValid()) Hit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 if(M->UI) M->UI->Toast(FString::Printf(TEXT("FIELD RADIO %s // I'll keep it with me. %s talks on it, %s turns the channel."),S47TextCritic::T(TEXT("IN HAND"),TEXT("TAKEN")),*S47Keys::Label(TEXT("walkie")),*S47Keys::Label(TEXT("channel"))),5);
 M->RequestAutosave();
}
double FS47FieldRadio::Proximity(const FVector& Eye,const FPresence& In,double Reach)
{
 if(!In.bActive) return 0;
 const double D=FVector::Distance(Eye,In.At);
 // Broad, smooth uncertainty, not a rangefinder. Full three metres off, quiet at its reach.
 const double K=FMath::Clamp((Reach-D)/(Reach-3.),0.,1.);
 return K*K*(3.-2.*K);
}
bool FS47FieldRadio::InView(const FVector& At) const
{
 if(!M || !M->Player || !M->Web) return false;
 const FVector From=M->Player->EyeUE(), To=S47Three::ToUE(At);
 auto* PC=M->Web->GetWorld()->GetFirstPlayerController(); FVector2D Screen; int32 Width=0,Height=0;
 if(!PC || !PC->ProjectWorldLocationToScreen(To,Screen)) return false;
 PC->GetViewportSize(Width,Height);
 if(Width<=0 || Height<=0 || Screen.X<0 || Screen.Y<0 || Screen.X>Width || Screen.Y>Height) return false;
 FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(S47FieldRadioSight),true);
 // A hit at the creature itself is allowed; a nearer opaque wall is not.
 return !M->Web->GetWorld()->LineTraceSingleByChannel(H,From,To,ECC_Visibility,Q) || H.Distance>FVector::Distance(From,To)-45.;
}
TArray<FS47FieldRadio::FPresence> FS47FieldRadio::Nearby() const
{
 TArray<FPresence> Out;
 auto Add=[&](const FVector& At,bool Hunt,bool Shown=true,ES47Appearance Who=ES47Appearance::Num){Out.Add({At,true,Shown && InView(At),Hunt,Who});};
 if(M->Night && M->Night->Glimpses)
 {
  const auto G=M->Night->Glimpses;
  for(const auto& A:G->Individuals())
   Add(A.Eye,A.State==FS47RoswellBrain::EState::Hunt || A.State==FS47RoswellBrain::EState::Contact,A.bRendered,ES47Appearance::Glimpse);
  if(G->Visible() && G->Individuals().IsEmpty()) Add(G->Position()+FVector(0,.85,0),false,true,ES47Appearance::Glimpse);
 }
 if(M->DevEvents) if(auto At=M->DevEvents->PalePresence()) Add(*At,false,true,ES47Appearance::Hunter);
 // D45-20261110: F10's look-only walks are heard as any body is (they never moved the music before).
 if(M->DevEvents) for(const FVector& GaitHead:M->DevEvents->GaitPresence()) Add(GaitHead,false);
 if(M->IsFreeform()&&M->Freeform)
 {
  if(M->Freeform->FarmSite)
  {
   // D45-20261110: hunting only while it walks at the player near by; standing off it was the chase's music at 34 m.
   // ALIEN-VOICES-20261118: the visit's kind (0 the small ones, 1 the crab, 2 the Tall One) is its voice
   const int32 Kind=M->Freeform->FarmSite->VisitKind();
   const ES47Appearance Who=Kind==1?ES47Appearance::FarmPale:Kind==2?ES47Appearance::FarmTall:ES47Appearance::FarmRoswell;
   // ALIEN-OWNER-20261123 (S47PaleOne.h): the Pale One holding its breath while it listens is there for the set and the music, not
   // heard breathing (no voice for that while: its rasp fades out and comes back)
   if(auto At=M->Freeform->FarmSite->VisitBodyEye()) Add(*At,M->Freeform->FarmSite->VisitBodyComing(),true,M->Freeform->FarmSite->VisitBodyHoldsBreath()?ES47Appearance::Num:Who);
   // No body yet: it breaks up on the place itself. Heard, never seen.
   if(auto At=M->Freeform->FarmSite->VisitWarningAt()) Add(*At,false,false,Who);
  }
  if(M->Freeform->Taken) if(auto At=M->Freeform->Taken->RadioAt()) Add(*At,false,false,ES47Appearance::Taken);
  if(M->Freeform->IndoorDread) if(auto At=M->Freeform->IndoorDread->PeekEye()) Add(*At,false,true,ES47Appearance::IndoorPeek);
 }
 return Out;
}
TArray<FS47AlienVoices::FBody> FS47FieldRadio::AlienBodies(const TArray<FPresence>& Near) const
{
 TArray<FS47AlienVoices::FBody> Out;
 for(const FPresence& P:Near)if(P.bActive&&P.Who!=ES47Appearance::Num)Out.Add({P.At,P.Who,P.bHunting});
 if(!M||!M->IsFreeform()||!M->Freeform)return Out;
 if(FS47IndoorDread* D=M->Freeform->IndoorDread.Get())
 {
  // at the door: behind it while it tries the handle and waits (heard through it), then where it stands
  const FS47DoorVisit& V=D->Door();
  if(const TOptional<FVector> Eye=V.BodyEye())Out.Add({*Eye,ES47Appearance::DoorVisit,false});
  else if(V.StageNow()==FS47DoorVisit::EStage::Trying||V.StageNow()==FS47DoorVisit::EStage::Waiting||V.StageNow()==FS47DoorVisit::EStage::Holding)
   Out.Add({V.DoorMiddle()+V.DoorOutward()*.6+FVector(0,1.,0),ES47Appearance::DoorVisit,false});
  if(const TOptional<FVector> Chest=D->ScreenTallChest())Out.Add({*Chest,ES47Appearance::ScreenTall,false});
 }
 if(M->Freeform->DoorLoop)if(const TOptional<FVector> At=M->Freeform->DoorLoop->OutsideAt())
 {
  const ES47Taker W=M->Freeform->DoorLoop->OutsideWho();
  Out.Add({*At,W==ES47Taker::Tall?ES47Appearance::FarmTall:W==ES47Taker::Crab?ES47Appearance::FarmPale:ES47Appearance::DoorLoop,true});
 }
 if(S47GreyErrand::Active(M))
 {
  TArray<TPair<FVector,UPrimitiveComponent*>> Heads;S47GreyErrand::PhotoBodies(M,Heads);
  for(const auto& H:Heads)Out.Add({H.Key,ES47Appearance::GreyErrand,false});
 }
 return Out;
}
double FS47FieldRadio::ObservedThreat(const FVector& Eye,const TArray<FPresence>& Visible)
{
 double Level=0;
 for(const auto& A:Visible)
  if(A.bActive && A.bVisible && !A.At.ContainsNaN() && FVector::Distance(Eye,A.At)<35)
   Level=FMath::Max(Level,A.bHunting?1.:.55);
 return Level;
}
double FS47FieldRadio::ObservedThreat() const
{
 return M && M->Player?ObservedThreat(S47Three::ToThree(M->Player->EyeUE()),Nearby()):0;
}
FS47FieldRadio::EMusicTier FS47FieldRadio::MusicTierFor(double Heard,double Level,double Seen,bool bHunt,bool bWasNear)
{
 // D45-20261110: what the player can tell, in order: coming at them, in view or close, heard on the set, nothing.
 if(Seen>=1 || bHunt) return EMusicTier::Action;
 if(Seen>0 || Level>.04) return EMusicTier::Tension;
 return Heard>=(bWasNear?ApproachOut:ApproachIn)?EMusicTier::Eerie:EMusicTier::Place;
}
const TCHAR* FS47FieldRadio::MoodOf(EMusicTier In)
{
 return In==EMusicTier::Action?TEXT("action"):In==EMusicTier::Tension?TEXT("tension"):In==EMusicTier::Eerie?TEXT("eerie"):TEXT("");
}
FString FS47FieldRadio::MusicMood(double& Severity) const
{
 // D45-20261110: steps on the roof and the lamp failing: the take owns the room, the place's piece goes in two seconds (urgent).
 if(M && M->IsFreeform() && M->Freeform && M->Freeform->Taken && M->Freeform->Taken->Stage()==FS47Taken::EStage::Dread)
 {Severity=1; return TEXT("tension");}
 // Eerie stays under the Score's urgent .75: it crossfades in four seconds, never cuts.
 Severity=MusicNow==EMusicTier::Action?1.:MusicNow==EMusicTier::Tension?.55:MusicNow==EMusicTier::Eerie?FMath::Clamp(RealNear,.1,.7):0.;
 return MoodOf(MusicNow);
}
bool FS47FieldRadio::Scare(int32 Kind,double Strength,bool bAudition,bool bVacuum)
{
 return M && M->Audio && Kind>=0 && Kind<4 && Sound.Scare(M->Audio,FS47EncounterSound::EScare(Kind),Strength,bAudition,bVacuum);
}
// VISIBLE-GEAR-20261114: the set in the picture, made with the desk's (the same model, never moved off the desk: copies).
void FS47FieldRadio::BuildHand(AS47Web* W,const TArray<UStaticMeshComponent*>& WebParts,UStaticMesh* Tripo,const FTransform& SourceFrame)
{
 if(!W||!HandParts.IsEmpty())return;
 auto Make=[&](UStaticMesh* Mesh,const UStaticMeshComponent* From,const FTransform& Rel)
 {
  auto* C=NewObject<UStaticMeshComponent>(W,*FString::Printf(TEXT("SaroFieldRadioHand%d"),HandParts.Num()));
  C->SetupAttachment(W->GetRootComponent()); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(Mesh);
  if(From)for(int32 K=0;K<From->GetNumMaterials();++K)C->SetMaterial(K,From->GetMaterial(K));
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCollisionResponseToAllChannels(ECR_Ignore);
  C->SetCanEverAffectNavigation(false); C->SetCastShadow(false); C->SetVisibility(false);
  W->AddInstanceComponent(C); C->RegisterComponent();
  HandParts.Add(C); HandRel.Add(Rel);
 };
 if(Tripo)
 {
  // Tom's walkie, standing, its face toward three +Z of its own (the eye, when the held set's frame is the camera's), sized to a
  // hand-held set of about a quarter metre with its antenna, its middle at the held set's middle
  const FBoxSphereBounds B=Tripo->GetBounds();
  const double S=B.BoxExtent.Z>.5?FMath::Clamp(S47FieldRadioLocal::HandHeightM*100./(B.BoxExtent.Z*2.),.05,2.):1.;
  Make(Tripo,nullptr,FTransform(FQuat::Identity,-B.Origin*S,FVector(S)));
 }
 else
 {
  // the web's three parts as they stand against the desk set's own frame
  for(const UStaticMeshComponent* P:WebParts)if(P&&P->GetStaticMesh())Make(P->GetStaticMesh(),P,P->GetComponentTransform().GetRelativeTransform(SourceFrame));
 }
}
bool FS47FieldRadio::UpInView() const
{
 if(!M||!M->IsFreeform()||!bOwned||bLeftOut||bUnsupported)return false;
 return TxLeft>0||DaleSpeaking()||bCaption||SinceTouch<HeldUpAfterTouch||SinceMessage<HeldUpAfterLine||HoldUp>0;
}
void FS47FieldRadio::StepHandView(double Dt)
{
 if(HoldUp>0)HoldUp=FMath::Max(0.,HoldUp-Dt);
 if(HandParts.IsEmpty()||!M)return;
 const bool bPlay=M->Mode==US47Main::EMode::Play&&M->Player&&!(M->Story&&M->Story->IsCinematic());
 bool bShow=bPlay&&S47HeldView::Resolve(S47HeldView::Gather(M)).bWalkie;
 if(bShow)
 {
  const FS47Cam Cam=FS47Cam::Of(M->Player);
  // near a wall it comes back toward the eye, and with no room it is not drawn (S47HeldView::Fit)
  FVector At=S47HeldView::At(Cam,S47HeldView::EGear::Walkie,S47HeldView::ESlot::Left);
  if(S47HeldView::Fit(M,Cam,At))
  {
   double E[16];
   S47Three::Compose(At,S47HeldView::Turn(Cam,S47HeldView::EGear::Walkie,S47HeldView::ESlot::Left),FVector(1),E);
   const FTransform Frame=S47Three::MatToUE(E);
   for(int32 I=0;I<HandParts.Num();++I)if(UStaticMeshComponent* C=HandParts[I].Get())C->SetWorldTransform(HandRel[I]*Frame);
  }
  else bShow=false;
 }
 if(bShow!=bHandShown)
 {
  bHandShown=bShow;
  for(const auto& C:HandParts)if(C.IsValid())C->SetVisibility(bShow);
 }
}
void FS47FieldRadio::Step(double Dt)
{
 if(!M) return;
 SinceMessage+=Dt;
 StepCaption();
 Build();Rest(Dt);
 StepHandView(Dt);
 const bool Play=bAvailable && !bUnsupported && M->Mode==US47Main::EMode::Play;
 const bool Shown=Play && !bOwned && !bLeftOut && M->Web && M->Web->Area()==TEXT("saro");
 if(Root) Root.SetVisible(Shown);
 if(Hit.IsValid()) Hit->SetCollisionEnabled(Shown?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
 const bool Held=!Play || M->bPausedByMenu || (M->ModalOpen() && !(M->Audio && M->Audio->ReceiverMonitorOn())) || !M->Story || M->Story->IsPaused() || M->Story->IsCinematic();
 Sound.Hold(Held);
 // ALIEN-VOICES-20261118: held, the bodies' voices go down at once (their own fade) and start nothing
 if(Held || !M->Player) { if(M->Audio) AlienVoices.Step(M->Audio,FVector::ZeroVector,{},Dt,true); return; }
 // CB-ONLY-REAL-20261116 (Tom): the CB under the dash no longer keeps a channel of its own; it sounds only with a caller's words
 // (CbSay: the hints and the everyday talk of FS47RadioTips, the scripts, the happenings)
 StepHand(Dt);
 const FVector Eye=S47Three::ToThree(M->Player->EyeUE());
 double Level=0,Heard=0; bool Visible=false,Hunting=false;
 // The cues and the music keep to the short range. In Freeform the set itself hears them from further off.
 const double Reach=M->IsFreeform()?FreeformReach:18.;
 const TArray<FPresence> Near=Nearby();
 // ALIEN-VOICES-20261118: each body breathes, hums or rasps where it stands, heard before it is seen (S47AlienVoice)
 // HIVE-MARK2-20261203 (s47.hive.MarkWorld; TOTAL-PAKKE.md W9): their voices carry the mark by the week (the sound channel's budget)
 AlienVoices.Mark=S47HiveMark::FMark();
 int32 VoiceNight=0;
 if(M->IsFreeform()&&M->Freeform&&S47HiveMark::WorldOn())
 {
  VoiceNight=FS47FreeformSession::NightOf(M->Freeform->Clock());
  AlienVoices.Mark=S47HiveMark::ForAct(S47HiveMark::EChannel::Sound,VoiceNight,M->Freeform->Seed(),true);
 }
 const auto Bodies=AlienBodies(Near);
 AlienVoices.Step(M->Audio,Eye,Bodies,Dt,M->ModalOpen());
 if(AlienVoices.MarkPlayed()&&AlienVoices.Mark.Stage!=S47HiveMark::EStage::Three&&AlienVoices.Mark.Stage!=S47HiveMark::EStage::Missing)S47HiveMark::NoteShown(S47HiveMark::EChannel::Sound,VoiceNight);
 for(const auto& A:Near)
 {
  const double K=Proximity(Eye,A); Level=FMath::Max(Level,K);
  Heard=FMath::Max(Heard,Proximity(Eye,A,Reach));
  Visible|=K>.04 && A.bVisible; Hunting|=K>.04 && A.bHunting;
 }
 // Freeform: the set hears everything near the way it hears a body (GEAR-FLICKER-20261108), not only the bodies above; and what
 // any set hears out here (a spell of open squelch), so that the hiss alone says nothing sure.
 if(M->IsFreeform()) Heard=FMath::Max(Heard,GearNoise);
 RealNear=Heard;
 if(M->IsFreeform()) Heard=FMath::Max(Heard,OrdHiss);
 LastLevel=Level; LastSeen=Visible; LastHunt=Hunting;
 // Require stable changes and a genuine quiet gap before another presence cue.
 QuietFor=Level<.015?QuietFor+Dt:0;
 SeenFor=Visible?SeenFor+Dt:0; ThreatFor=Level>.04?ThreatFor+Dt:0;
 if(QuietFor>8) LastCue=-1;
 int32 Want=Hunting?2:SeenFor>.25?1:ThreatFor>1.1?0:-1;
 if(!M->ModalOpen() && Want>LastCue && Want>=0 && Sound.Cue(M->Audio,FS47EncounterSound::EKind(Want),{},FMath::Max(.3,Level))) LastCue=Want;
 // DREAD-20261110: the ground under a meeting. Near (the cues' 18 m) it comes up with the nearness; one in view further off
 // (35 m, as the music counts it) has it too. It sinks away by itself when they are gone.
 {
  const double Far=ObservedThreat(Eye,Near);
  // D45-20261110: in Freeform the ground starts early, with what the set hears (to .45 of it), before the cues' 18 m.
  double Low=0,High=0; FS47EncounterSound::DreadFor(Level,Visible||Far>0,Hunting||Far>=1,Low,High,M->IsFreeform()?RealNear:0.);
  MusicNow=MusicTierFor(M->IsFreeform()?RealNear:0.,Level,Far,Hunting,MusicNow!=EMusicTier::Place);
  if(AuditionFor>0){AuditionFor-=Dt;Low=FMath::Max(Low,AuditionLow);High=FMath::Max(High,AuditionHigh);}
  Sound.Dread(M->Audio,Low,High);
 }
 // One shared interference voice: carried set, active monitor or powered AM set.
 // The historical Room 6 radio and its authored 4/7 sequence are untouched.
 TOptional<FVector> Speaker;
 bool Listening=bOwned || (M->Audio && M->Audio->ReceiverMonitorOn());
 if(!Listening && M->Audio && M->Audio->RadioOn())
 { Listening=true; Speaker=M->Audio->AmRadioPosition(); }
 // Only a present body can speak. The farm's advance warning, wind and weak equipment still crackle.
 const bool bHandset=M->IsFreeform()&&M->Freeform&&bOwned&&!bLeftOut;
 double BodySignal=0.;
 if(bHandset&&Chan==1&&TxLeft<=0&&!S47Cryptid::Quiet()&&!M->ModalOpen())
 {
  const TOptional<FVector> Warning=M->Freeform->FarmSite?M->Freeform->FarmSite->VisitWarningAt():TOptional<FVector>();
  for(const auto& Body:Bodies)
  {
   if(Body.At.ContainsNaN() || (Warning && Body.At.Equals(*Warning)))continue;
   BodySignal=FMath::Max(BodySignal,Proximity(Eye,FPresence{Body.At,true},Reach));
  }
 }
 LastRadio=Listening?FMath::Max(Heard,BodySignal):0;
 Sound.SetNight(M->IsFreeform()&&M->Freeform?FS47FreeformSession::NightOf(M->Freeform->Clock()):0);
 Sound.UpdateRadio(M->Audio,LastRadio,Speaker,false);
 // ALIEN-VOICES-20261118: from near contact's night, one near enough is heard on the set itself now and then, the almost-voice
 // breaking up in its band (Freeform; the set must be listening; seldom, so that it stays a warning)
 Sound.DeadAir(BodySignal,DaleSpeaking());
 if(!bHandset&&M->IsFreeform()&&M->Freeform&&Listening&&AlienVoices.Nearest()>.3&&FS47FreeformSession::NightOf(M->Freeform->Clock())>=S47AlienVoice::BleedFromNight)
 {
  if((BleedIn-=Dt)<=0&&Sound.Bleed(M->Audio,AlienVoices.Nearest()))BleedIn=FMath::FRandRange(40.f,90.f);
 }
 else BleedIn=FMath::Max(BleedIn,12.);
 // Freeform: it crackles, seldom at the edge of its reach, near enough all the time close by; and of itself, now and then, far
 // from the mast, in low ground, in the wind or with a far car keyed up on the channel.
 const double Ordinary=Listening&&M->IsFreeform()?OrdCrackle:0.;
 bool bCrackled=false;
 if(M->IsFreeform()&&(LastRadio>.01||Ordinary>.01))
 {
  CrackleIn-=Dt;
  if(CrackleIn<=0)
  {
   const double RealGap=LastRadio>.01?FMath::Lerp(2.6,.09,FMath::Sqrt(LastRadio)):1e9;
   const double OrdinaryGap=Ordinary>.01?FMath::Lerp(14.,2.,FMath::Clamp(Ordinary/.7,0.,1.)):1e9;
   CrackleIn=FMath::Min(RealGap,OrdinaryGap)*FMath::FRandRange(.55f,1.45f);
   if(Sound.Crackle(M->Audio,FMath::Max(LastRadio,Ordinary*.6))){++Crackled;bCrackled=true;}
  }
 }
 else CrackleIn=0;
 // A spell of breaking up, for the night's log and the notebook: the hiss up, or the crackle coming thick (three in a few seconds;
 // a crackle now and then far from the mast is not one). What comes within eight seconds of the last is the same spell.
 SinceNoise+=Dt;SinceCrackle+=Dt;
 if(bCrackled){if(SinceCrackle>6)CrackleRun=0;++CrackleRun;SinceCrackle=0;}
 if(bOwned&&!bLeftOut&&(LastRadio>.25||CrackleRun>=3))
 {
  if(SinceNoise>8)++DropCount;
  SinceNoise=0;
  if(CrackleRun>=3&&SinceCrackle>6)CrackleRun=0;
 }
 // The HUD's wave, when the line is up of its own accord: what the set hears now, wandering a little, never a steady reading.
 if((StrengthIn-=Dt)<=0)
 {
  StrengthIn=FMath::FRandRange(.6f,2.4f);
  StrengthWant=FMath::Clamp(1.-.6*LastRadio-.5*Ordinary-FMath::FRandRange(0.f,.25f),.15,1.);
 }
 StrengthNow+=(StrengthWant-StrengthNow)*FMath::Min(1.,Dt*2.5);
 ControlTest(Dt);
}
void FS47FieldRadio::ControlTest(double Dt)
{
 if(!FParse::Param(FCommandLine::Get(),TEXT("S47FieldRadioContract")) || TestStage<0) return;
 TestT+=Dt;
 if(TestT<2 || !Ready()) return;
 auto Check=[&](bool B,const TCHAR* Text){UE_LOG(LogTemp,Display,TEXT("S47: field radio %s: %s"),B?TEXT("PASS"):TEXT("FAIL"),Text);if(!B){TestStage=-1;FPlatformMisc::RequestExitWithStatus(false,1);}return B;};
 if(TestStage==0)
 {
  if(!Check(!Owned() && (Copies.Num()==3||(bTripoWalkie&&Copies.Num()==1)) && Root.Shown(),TEXT("three source-mesh copies, or Tom's Tripo walkie, are on the SARO desk"))) return;
  const auto* Old=M->Web->Node(M->Web->Obj(TEXT("world.room6.objs.walkie")).I);
  if(!Check(Old && Old->Children.Num()==3,TEXT("Room 6 original remains separate and complete")))return;
  if(!Check(LastLevel==0,TEXT("quiet room does not warn about dormant or future enemies")))return;
  {const FVector R=Root.WorldPosition();M->Player->Place(R.X,R.Z+1.,0);} M->Player->Pitch=-.65; // the desk, or the hall dresser (FIX-20261110)
  FString Shot;
  if(FParse::Value(FCommandLine::Get(),TEXT("S47FieldRadioShot="),Shot))
   FScreenshotRequest::RequestScreenshot(Shot,true,false);
  TestStage=1; TestT=0; return;
 }
 if(TestStage==1)
 {
  if(TestT<3) return;
  const FString Pick=M->Inter->Pick(M->Player->EyeUE(),(S47Three::ToUE(Root.WorldPosition())-M->Player->EyeUE()).GetSafeNormal());
  if(!Check(Pick==Pickup,TEXT("ordinary interaction trace reaches the desk radio")))return;
  M->Inter->UseId(Pick);
  if(!Check(Owned() && !Root.Shown() && Hit->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("normal pickup removes visible body and query collision")))return;
  const auto Saved=M->Flow->GameState();
  if(!Check(S47J::Bool(S47J::Obj(Saved,TEXT("fieldRadio")),TEXT("owned")),TEXT("normal Flow snapshot contains ownership")))return;
  Begin(S47J::Obj(Saved,TEXT("fieldRadio")));
  if(!Check(Owned(),TEXT("Continue restores ownership without respawning a second radio")))return;
  Begin(nullptr);
  if(!Check(!Owned(),TEXT("older case without radio field can still collect the radio")))return;
  Begin(S47J::Obj(Saved,TEXT("fieldRadio")));
  if(!Check(M->Night && M->Night->Glimpses && M->Night->Glimpses->DevSpawn(1,FS47RoswellBrain::EMode::Stand)==1,TEXT("explicit fixture creates one actual nearby Roswell")))return;
  M->Player->Yaw+=PI; M->Player->Pitch=0;
  TestStage=2;TestT=0;return;
 }
 if(TestStage==2)
 {
  if(TestT<2) return;
  const auto Actors=Nearby();
  if(!Check(Actors.Num()>0 && LastLevel>.04,TEXT("active creature behind the player produces carried interference")))return;
  bool Seen=false;for(const auto& A:Actors)Seen|=A.bVisible;
  if(!Check(!Seen,TEXT("off-screen presence is not mislabelled as visual discovery")))return;
  M->Night->Glimpses->DevClear(); TestStage=3;TestT=0;return;
 }
 if(TestStage==3)
 {
  if(TestT<1) return;
  if(!Check(LastLevel==0,TEXT("clearing the actual creature returns radio interference to zero")))return;
  FString Tour;
  if(FParse::Value(FCommandLine::Get(),TEXT("S47EncounterTour="),Tour))
   if(!Check(FS47EncounterSound::RenderTour(Tour),TEXT("six-second original sound preview written")))return;
  UE_LOG(LogTemp,Display,TEXT("S47: field radio PASS complete")); TestStage=-1; FPlatformMisc::RequestExitWithStatus(false,0);
 }
}
bool FS47FieldRadio::SelfTest(TArray<FString>& Lines)
{
 bool Ok=true;
 auto C=[&](bool B,const TCHAR* Text){Lines.Add(FString::Printf(TEXT("%s field radio: %s"),B?TEXT("ok"):TEXT("FAIL"),Text));Ok&=B;};
 FPresence A; A.At=FVector(0,0,4);
 C(Proximity(FVector::ZeroVector,A)==0,TEXT("dormant/future creatures never trigger interference"));
 A.bActive=true;
 const double Near=Proximity(FVector::ZeroVector,A); A.At.Z=12;
 C(Near>Proximity(FVector::ZeroVector,A) && Near<1,TEXT("smooth proximity strengthens towards a real creature"));
 A.At.Z=19; C(Proximity(FVector::ZeroVector,A)==0,TEXT("distant presence is silent"));
 C(Proximity(FVector::ZeroVector,A,FreeformReach)>0,TEXT("the Freeform set hears it from further off"));
 {
  double Last=-1;bool Rising=true;
  for(double D=FreeformReach;D>=3;D-=3){A.At.Z=D;const double K=Proximity(FVector::ZeroVector,A,FreeformReach);Rising&=K>=Last;Last=K;}
  C(Rising&&Last==1,TEXT("stronger all the way in, and full close by"));
  A.At.Z=FreeformReach;C(Proximity(FVector::ZeroVector,A,FreeformReach)==0,TEXT("silent at its reach"));
 }
 A.At.Z=4; A.bHunting=true;
 C(ObservedThreat(FVector::ZeroVector,{A})==0,TEXT("off-screen threat does not reveal itself through music"));
 A.bVisible=true;
 C(ObservedThreat(FVector::ZeroVector,{A})==1,TEXT("observed nearby chase requests action music"));
 A.bHunting=false;
 C(ObservedThreat(FVector::ZeroVector,{A})==.55,TEXT("observed presence requests tension rather than action"));
 {
  // D45-20261110: the music's four tiers, from what the player can tell only.
  FPresence T; T.bActive=true; T.At=FVector(0,0,40);
  const double At40=Proximity(FVector::ZeroVector,T,FreeformReach); T.At.Z=58;
  const double At58=Proximity(FVector::ZeroVector,T,FreeformReach); T.At.Z=40;
  C(MusicTierFor(0,0,0,false,false)==EMusicTier::Place && MoodOf(EMusicTier::Place)[0]==0,TEXT("nothing near: the place's own music"));
  C(At58==0 && MusicTierFor(At58,0,0,false,false)==EMusicTier::Place,TEXT("the tall one 58 m off, past the set's reach, changes nothing"));
  C(MusicTierFor(At40,Proximity(FVector::ZeroVector,T),0,false,false)==EMusicTier::Eerie && FCString::Strcmp(MoodOf(EMusicTier::Eerie),TEXT("eerie"))==0,
   TEXT("something heard on the set 40 m off takes the town's piece to eerie"));
  C(MusicTierFor(.04,0,0,false,true)==EMusicTier::Eerie && MusicTierFor(.04,0,0,false,false)==EMusicTier::Place && MusicTierFor(.02,0,0,false,true)==EMusicTier::Place,
   TEXT("in at .05, out only under .025: no chatter at the edge"));
  T.bHunting=true;
  C(ObservedThreat(FVector::ZeroVector,{T})==0 && MusicTierFor(At40,0,ObservedThreat(FVector::ZeroVector,{T}),false,false)==EMusicTier::Eerie,
   TEXT("one hunting unseen 40 m off is only heard: eerie, never the chase"));
  T.bHunting=false; T.bVisible=true; T.At.Z=34;
  C(MusicTierFor(.3,0,ObservedThreat(FVector::ZeroVector,{T}),false,true)==EMusicTier::Tension && FCString::Strcmp(MoodOf(EMusicTier::Tension),TEXT("tension"))==0,
   TEXT("one standing in view 34 m off is tension, not the chase"));
  C(MusicTierFor(.6,.3,0,false,true)==EMusicTier::Tension,TEXT("close enough for the cues, unseen: tension"));
  T.bHunting=true;
  C(MusicTierFor(.3,0,ObservedThreat(FVector::ZeroVector,{T}),false,true)==EMusicTier::Action && MusicTierFor(.9,.5,0,true,true)==EMusicTier::Action
   && FCString::Strcmp(MoodOf(EMusicTier::Action),TEXT("action"))==0,TEXT("one coming at them, seen or close by: action"));
  FS47FieldRadio Q(nullptr); double Sev=-1;
  C(Q.MusicMood(Sev).IsEmpty() && Sev==0 && Q.Approach()==0,TEXT("outside a game the set asks nothing of the music"));
 }
 FS47FieldRadio R(nullptr); R.Begin(nullptr); C(!R.Owned(),TEXT("old and new cases leave pickup available"));
 auto S=R.Save();S47J::Set(S,TEXT("owned"),true);R.Begin(S);C(R.Owned(),TEXT("ownership survives serialize/restore"));
 S47J::Set(S,TEXT("v"),99); R.Begin(S); C(!R.Owned() && S47J::Write(R.Save())==S47J::Write(S),TEXT("unknown future version is preserved and inactive"));
 {
  FS47FieldRadio Q(nullptr); Q.TestOwn();
  C(!Q.InUse() && Q.Strength()==1 && Q.PresenceLevel()==0 && !Q.PresenceSeen() && !Q.PresenceHunting(),TEXT("a carried set that has heard nothing is not in use on the HUD, at full strength"));
  // M2: breaking up never puts the line on the HUD; only words, a call or the player's own hand do.
  Q.SetGearNoise(1);Q.SetOrdinaryNoise(1,1);Q.LastRadio=1;
  C(!Q.InUse()&&Q.OrdinaryNoiseNow()==1&&Q.GearNoiseNow()==1,TEXT("a set breaking up with something near is heard, not shown: no HUD line for it"));
 }
 {
  int32 NearVoice=0,NobodyVoice=0;
  for(int32 I=0;I<100;++I){NearVoice+=BackFor(true,I/100.f)==EBack::Voice?1:0;NobodyVoice+=BackFor(false,I/100.f)==EBack::Voice?1:0;}
  C(NearVoice>50&&NearVoice<100&&NobodyVoice>0&&NobodyVoice<40,TEXT("what comes back is not sure either way: mostly a voice under the hiss with something near, now and then with nobody"));
 }
 {
  // WALKIE-USE-20261108: the channels, what the set is on, and what it says it is.
  FS47FieldRadio W(nullptr);W.Begin(nullptr);
  C(W.Channel()==1&&FMath::IsNearlyEqual(ChannelMHz(1),49.830)&&FMath::IsNearlyEqual(ChannelMHz(2),49.845)&&FMath::IsNearlyEqual(ChannelMHz(3),49.860),TEXT("three channels, 1 first: 49.830, 49.845, 49.860"));
  W.NextChannel();C(W.Channel()==1,TEXT("no set in hand: nothing to turn"));
  W.TestOwn();W.NextChannel();
  C(W.Channel()==2&&W.InUse()&&S47J::Int(W.Save(),TEXT("ch"))==2,TEXT("turned to 2: it shows on the HUD and is saved"));
  FS47FieldRadio Back(nullptr);Back.Begin(W.Save());C(Back.Channel()==2&&Back.Owned(),TEXT("the channel survives a Continue"));
  W.NextChannel();W.NextChannel();C(W.Channel()==1&&!W.Save()->HasField(TEXT("ch")),TEXT("round to 1 again, and the save is as it was before channels"));
  C(!W.Message(TEXT("DALE: Dale out."))&&!W.Hail(FHail{TEXT("Come in."),TEXT(""),TEXT("")},nullptr,nullptr)&&!W.LoudNow()&&!W.Hailing(),TEXT("nothing to say it with outside a game: no hail, no message, no noise"));
  C(Head(1,TEXT("DALE"))==TEXT("WALKIE 1, DALE")&&Head(3)==TEXT("WALKIE 3")&&Head(9)==TEXT("WALKIE 3"),TEXT("the caption's head names the set, its channel and who speaks"));
  {
   // M7-WALKIE-20261109: no set in hand yet: the hail is heard from the desk once, and is still no hail
   FS47FieldRadio D(nullptr);D.Begin(nullptr);
   const FHail Words{TEXT("SARO, Dale. Pick up."),TEXT(""),TEXT("")};
   const bool bFirst=D.Hail(Words,nullptr,nullptr);const bool bSecond=D.Hail(Words,nullptr,nullptr);
   C(!bFirst&&!bSecond&&D.DeskCalls()==1&&!D.Hailing(),TEXT("a hail with the walkie still on the desk is heard from the desk once, and the line waits for the slip"));
   FS47FieldRadio L(nullptr);L.Begin(nullptr);L.Lose();L.Hail(Words,nullptr,nullptr);
   FS47FieldRadio H(nullptr);H.Begin(nullptr);H.TestOwn();H.Hail(Words,nullptr,nullptr);
   C(L.DeskCalls()==0&&H.DeskCalls()==0,TEXT("nothing from the desk once the set is out in the field, or in the player's hand"));
  }
  Report(nullptr,TEXT("A rancher reports lights."));
  C(!CbAtHand(nullptr)&&!CbSay(nullptr,{TEXT("Breaker.")},TEXT("man"))&&W.TipsWaiting()==0,TEXT("no game: no CB at hand, and nothing held for one"));
  // CB-TRUCK-20261109 (Tom, 9 November): the CB is the truck's, under the dash: heard and used only sitting in it.
  C(CbHeardAt(true,false,false)&&CbHeardAt(true,false,true)&&!CbHeardAt(false,true,false)&&!CbHeardAt(false,true,true)&&!CbHeardAt(false,false,true)&&!CbHeardAt(false,false,false),
   TEXT("the CB works only in the truck: not in the SARO building, not on foot, not with the walkie in hand"));
  C(S47HudGauges::RadioKind(true,CbHeardAt(false,true,false),false,false,false,0)!=1&&S47HudGauges::RadioKind(true,CbHeardAt(true,false,false),false,false,false,0)==1,
   TEXT("the HUD's CB 19 line shows a call only in the truck"));
 }
 // WALKIE-CHANNELS-20261118: channel 2's exchanges are the whole service band list, each line in one, in order; a night goes through
 // them all with none twice and then has nothing more; the follow-up only after what it follows; a new night starts over. Channel 3:
 // never twice a night, never while the CE-5 pattern is listened for or with Dale on, rare before night 5; every line reachable.
 {
  const int32 BandLines=FS47RadioTips::ServiceBandTalk().Num();
  TArray<int32> Covered;bool bOrdered=true;
  for(int32 G=0;G<BandExchanges();++G){const TArray<int32> Run=BandExchange(G);for(int32 I=0;I<Run.Num();++I){Covered.Add(Run[I]);bOrdered&=I==0||Run[I]==Run[I-1]+1;}}
  bool bEach=Covered.Num()==BandLines&&BandLines>=20;for(int32 I=0;I<BandLines;++I)bEach&=Covered.Contains(I);
  C(bEach&&bOrdered&&BandExchange(-1).IsEmpty()&&BandExchange(BandExchanges()).IsEmpty(),TEXT("WALKIE-CHANNELS: the service band's exchanges are every line of channel 2, each once, a call before its answer"));
  bool bNoRepeat=true,bAfter=true,bAll=true;
  int32 CowsCalled=INDEX_NONE,CowsFound=INDEX_NONE;
  for(int32 G=0;G<BandExchanges();++G){const TArray<int32> Run=BandExchange(G);if(Run.Contains(3))CowsCalled=G;if(Run.Num()==1&&FString(FS47RadioTips::ServiceBandTalk()[Run[0]]).Contains(TEXT("Found the cows")))CowsFound=G;}
  for(const uint32 Roll:{0u,1u,7u,12345u,0xffffffffu})
  {
   TArray<int32> Heard;
   for(int32 Step=0;Step<BandExchanges();++Step)
   {
    const int32 G=NextBand(Heard,Roll*2654435761u+uint32(Step)*40503u);
    if(G==INDEX_NONE){bAll=false;break;}
    bNoRepeat&=!Heard.Contains(G);
    if(G==CowsFound)bAfter&=Heard.Contains(CowsCalled);
    Heard.Add(G);
   }
   bAll&=Heard.Num()==BandExchanges()&&NextBand(Heard,Roll)==INDEX_NONE;
  }
  FAir Night;Night.Tonight(3);Night.Band={0,1};Night.bNobody=true;Night.Tonight(3);const bool bKept=Night.Band.Num()==2&&Night.bNobody;Night.Tonight(4);
  C(bAll&&bNoRepeat&&bAfter&&CowsCalled!=INDEX_NONE&&CowsFound!=INDEX_NONE&&bKept&&Night.Band.IsEmpty()&&!Night.bNobody,
   TEXT("WALKIE-CHANNELS: a night hears every exchange once and then no more, the cows found only after the cows called in, and the next night starts over"));
  C(NobodysMay(5,false,false,false,0.f)&&!NobodysMay(5,true,false,false,0.f)&&!NobodysMay(9,false,true,false,0.f)&&!NobodysMay(9,false,false,true,0.f)
   &&NobodysChance(1)<.1&&NobodysChance(4)<.1&&NobodysChance(5)>NobodysChance(4)*3&&NobodysChance(5)<.5&&!NobodysMay(1,false,false,false,.5f),
   TEXT("WALKIE-CHANNELS: nobody's channel at most once a night, never in a CE-5 window or with Dale on, rare before night 5 and likelier from it"));
  const int32 Nobody=FS47RadioTips::NobodysTalk().Num();TArray<int32> Said;bool bReach=Nobody>=10;
  for(int32 I=0;I<Nobody;++I){const int32 N=FS47RadioTips::PickTalk(Said,Nobody,uint32(I)*2654435761u);bReach&=N>=0&&N<Nobody&&!Said.Contains(N);Said.Add(N);}
  C(bReach,TEXT("WALKIE-CHANNELS: every almost-voice of channel 3 comes before any comes again"));
  // Continue mid-night: what was said tonight comes back with the set, so nothing repeats and nobody's does not speak twice; an older
  // save (no "air") and a spoilt one load as nothing heard.
  FS47FieldRadio Was(nullptr);Was.Begin(nullptr);Was.TestOwn();
  const bool bClean=!Was.Save()->HasField(TEXT("air"));
  Was.Air.Night=7;Was.Air.Band={0,10,2};Was.Air.bNobody=true;Was.NobodyHeard={3,11};
  FS47FieldRadio Back2(nullptr);Back2.Begin(Was.Save());
  FS47FieldRadio Old(nullptr);S47J::FObj OldSave=S47J::New();S47J::Set(OldSave,TEXT("v"),1);S47J::Set(OldSave,TEXT("owned"),true);Old.Begin(OldSave);
  TArray<int32> Junk;const FAir Bad=AirFrom(TEXT("7|0,x,99|1"),Junk),Torn=AirFrom(TEXT("seven|0|1|2"),Junk);
  C(bClean&&Back2.Air.Night==7&&Back2.Air.Band==TArray<int32>({0,10,2})&&Back2.Air.bNobody&&Back2.NobodyHeard==TArray<int32>({3,11})&&Back2.Owned()
   &&Old.Air.Night==-1&&Old.Air.Band.IsEmpty()&&!Old.Air.bNobody&&Old.NobodyHeard.IsEmpty()&&Bad.Night==-1&&Torn.Night==-1&&Junk.IsEmpty()
   &&AirFrom(TEXT("7|0,x,99|1|"),Junk).Band==TArray<int32>({0}),
   TEXT("WALKIE-CHANNELS: tonight's band and nobody's are kept with the set through a Continue; an older or spoilt save loads as nothing heard"));
  // Never over Dale or a CB call: his voice, his hail or his caption still to show keep 2 and 3 quiet.
  FS47FieldRadio Free(nullptr);const bool bFreeNow=Free.OffAirFree();
  Free.HailLeft=5;const bool bHail=Free.OffAirFree();Free.HailLeft=0;Free.bCaption=true;const bool bCap=Free.OffAirFree();
  C(bFreeNow&&!bHail&&!bCap,TEXT("WALKIE-CHANNELS: the other channels wait while Dale hails or his caption is up"));
 }
 // LOOP-R13B-20261117: Dale's chatter waits while his bench is empty before the big night (HearsDaleNow); mission lines go through
 C(!FS47FieldRadio(nullptr).DaleSilent()&&!FS47FieldRadio(nullptr).HearsDaleNow(),TEXT("LOOP-R13B: Dale's silence before the big night: with no game, nothing silent and nothing heard"));
 return Ok;
}
