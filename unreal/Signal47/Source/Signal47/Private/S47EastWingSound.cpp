#include "S47EastWingSound.h"
#include "S47Audio.h"
#include "S47Ambience.h"
#include "S47Noise.h"
#include "S47SoundExport.h"
#include "S47Three.h"
#include "S47EastWing.h"

// EASTWING-SOUND-20261120: see the header.
DEFINE_LOG_CATEGORY_STATIC(LogS47EastWingSound,Log,All);

double FS47EastWingSound::Shut(int32 Room,double Leaf0,double Leaf1,double Door)
{
 if(Room<0||Room>3)return 0.;
 const double L0=FMath::Clamp(Leaf0,0.,1.),L1=FMath::Clamp(Leaf1,0.,1.),D=FMath::Clamp(Door,0.,1.);
 // What of the outside reaches the room: its own doors whole, the others' through the inner doorways (which have no leaves)
 const double Garage=FMath::Max(D,.6*L1);
 const double Open=Room==0?FMath::Max(L0,.35*Garage):Room==3?FMath::Max(Garage,.35*L0):.5*FMath::Max(L0,Garage);
 return 1.-.85*Open; // a doorway wide open is still a wall with a hole in it
}

FS47EastWingSound::FVerb FS47EastWingSound::Verb(int32 Room,double Door)
{
 switch(Room)
 {
  case 0:return{.14f,0.f};                 // the lab: sheet vinyl, cabinets, shelves of things: nearly dry
  case 1:case 2:return{.42f,0.f};          // storage and calibration: bare block and slab a few metres across: short and hard
  case 3:return{.12f,float(.45*(1.-.4*FMath::Clamp(Door,0.,1.)))}; // the garage: the long one, less of it with the big door up
  default:return{0.f,0.f};
 }
}

const TCHAR* FS47EastWingSound::Surface(int32 Room){return Room==0?TEXT("vinyl"):TEXT("concrete");}

float FS47EastWingSound::TubeHum(float K,bool bInside)
{
 if(!FMath::IsFinite(K)||K<=1e-4f)return 0.f;
 return TubeHumFull*FMath::Clamp(K,0.f,1.f)*(bInside?1.f:OutsideK);
}

bool FS47EastWingSound::FridgeRuns(double Now,bool bPowered){return bPowered&&FMath::Fmod(FMath::Max(0.,Now),FridgePeriod)<FridgeOn;}

void FS47EastWingSound::Stop(US47Audio* A)
{
 if(A){for(int32 I=0;I<KWas.Num();++I)A->HumGainTo(FString::Printf(TEXT("eastwing-tube-%d"),I),0.f,.2f);A->HumGainTo(TEXT("eastwing-fridge"),0.f,.2f);A->SetEnclosure(0.f);A->SetRoomVerb(0.f,0.f);}
 bFridge=false;
}

void FS47EastWingSound::Step(US47Audio* A,const FIn& In)
{
 if(!A||!A->Ctx.IsValid())return;
 const bool bIn=In.bShown&&In.Room>=0;
 // the room: the desert through the doors as they stand, and the walls' echo; out in the yard both let go
 A->SetEnclosure(bIn?float(Shut(In.Room,In.Leaf[0],In.Leaf[1],In.Door)):0.f,.35f);
 const FVerb V=bIn?Verb(In.Room,In.Door):FVerb{0.f,0.f};
 A->SetRoomVerb(V.Short,V.Long,.25f);
 if((bIn?In.Room:-1)!=RoomWas)
 {
  RoomWas=bIn?In.Room:-1;
  static const TCHAR* const Names[]={TEXT("the yard"),TEXT("lab"),TEXT("parts storage"),TEXT("calibration"),TEXT("garage")};
  UE_LOG(LogS47EastWingSound,Display,TEXT("S47: east wing sound: listener in %s: shut in %.2f (leaves %.2f %.2f, roll-up %.2f), echo short %.2f long %.2f, steps on %s"),
   Names[RoomWas+1],bIn?Shut(In.Room,In.Leaf[0],In.Leaf[1],In.Door):0.,In.Leaf[0],In.Leaf[1],In.Door,V.Short,V.Long,bIn?Surface(In.Room):TEXT("the yard's own"));
 }
 // The room's own small sounds are not the tape's business nor anyone's ears but the player's (no S47Noise, no Tap)
 const auto Small=[A](const TCHAR* Name,const FVector& At,float Gain,float Rate,float Lp)
 {
  auto Tap=MoveTemp(A->Tap);A->Tap=nullptr;
  FS47Sound S;S.At=At;S.Gain=Gain;S.Rate=Rate;S.Lp=Lp;A->Sfx(Name,S);
  A->Tap=MoveTemp(Tap);
 };
 // each tube: its hum at its level, the starter's tick as it strikes
 KWas.SetNumZeroed(In.TubeK.Num());StruckAt.SetNumZeroed(In.TubeK.Num());
 for(int32 I=0;I<In.TubeK.Num()&&I<In.TubeAt.Num();++I)
 {
  const FString Key=FString::Printf(TEXT("eastwing-tube-%d"),I);
  const float K=In.bShown?In.TubeK[I]:0.f,G=TubeHum(K,bIn);
  if(G>0.f&&A->HumGainOf(Key)<0.f)A->Hum(Key,In.TubeAt[I],0.f,120.f);
  A->HumGainTo(Key,G,.03f);
  if(bBegun&&bIn&&K>.02f&&KWas[I]<=.02f&&In.Now-StruckAt[I]>.12){StruckAt[I]=In.Now;++Strikes;Small(TEXT("click"),In.TubeAt[I],.05f,1.7f+.2f*FMath::FRand(),0.f);}
  KWas[I]=K;
 }
 // the lab fridge: the compressor comes on with a knock, runs, and stops with a shudder
 {
  const bool bRun=In.bShown&&FridgeRuns(In.Now,In.bPowered);
  if(bRun&&A->HumGainOf(TEXT("eastwing-fridge"))<0.f)A->Hum(TEXT("eastwing-fridge"),FridgeAt(),0.f,60.f);
  A->HumGainTo(TEXT("eastwing-fridge"),bRun?FridgeHum*(bIn?1.f:OutsideK):0.f,bRun?.5f:.25f);
  if(bBegun&&bRun!=bFridge&&bIn)Small(TEXT("thudSoft"),FridgeAt(),bRun?.05f:.07f,bRun?1.3f:.75f,900.f);
  bFridge=bRun;
 }
 // the wall clock, each second, for someone in the lab or just through its doorway
 if(NextTick-In.Now>1.5)NextTick=0.;
 if(bIn&&FVector::Dist(In.Eye,ClockAt())<ClockReach&&In.Now>=NextTick)
 {
  NextTick=FMath::FloorToDouble(In.Now)+1.;
  Small(TEXT("click"),ClockAt(),ClockTick,(Ticks++%2)?2.3f:2.05f,5000.f);
 }
 // the roof and the big door's metal giving as the night cools them: now and then, somewhere overhead
 if(bIn&&In.bNight)
 {
  if(NextCreak<=0.||NextCreak-In.Now>60.)NextCreak=In.Now+FMath::FRandRange(6.,20.);
  if(In.Now>=NextCreak)
  {
   NextCreak=In.Now+FMath::FRandRange(9.,34.);++Creaks;
   const FVector At(FMath::FRandRange(21.,38.),3.5,FMath::FRandRange(-5.,5.));
   Small(FMath::FRand()<.5f?TEXT("click"):TEXT("thudSoft"),At,FMath::FRandRange(.1f,.2f),FMath::FRandRange(.55f,.95f),2400.f);
  }
 }
 // The leaf doors. Opening: the latch lets go and the hinges take the leaf. Shutting: the leaf swings on its closer, and meets the
 // frame with the heavy sound and the latch falling in. A leaf that is simply there (a load, INVASION's hold) says nothing.
 for(int32 I=0;I<2;++I)
 {
  const double Was=LeafWas[I],Is=In.Leaf[I];LeafWas[I]=Is;
  if(!bBegun||!In.bShown||FMath::Abs(Is-Was)>.5||Is==Was)continue;
  const FVector At=S47Three::ToUE(LeafAt(I));
  if((Is>Was&&Was<=0.)||(Is<Was&&(Was>=1.||Is<=0.)))UE_LOG(LogS47EastWingSound,Display,TEXT("S47: east wing sound: %s door %s"),I==0?TEXT("personnel"):TEXT("service"),Is>Was?TEXT("opens (latch, hinges)"):Was>=1.?TEXT("starts to shut"):TEXT("shut (frame, latch)"));
  if(Is>Was&&Was<=0.){++DoorSounds;FS47Sound S;S.At=LeafAt(I);S.Gain=.1f;S.Rate=1.25f;A->Sfx(A->Or(TEXT("small_switch"),TEXT("switch")),S);A->Play(TEXT("door_metal"),.28f,At,1.15f);}
  else if(Is<Was&&Was>=1.){++DoorSounds;A->Play(TEXT("door_metal"),.14f,At,.8f);}
  else if(Is<Was&&Is<=0.){++DoorSounds;A->Play(TEXT("door_heavy"),.3f,At,1.2f);FS47Sound S;S.At=LeafAt(I);S.Gain=.12f;S.Rate=.92f;S.When=.06f;A->Sfx(A->Or(TEXT("small_switch"),TEXT("switch")),S);}
 }
 bBegun=true;
}

bool FS47EastWingSound::SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool bOk,const TCHAR* What){bAll&=bOk;Lines.Add(FString::Printf(TEXT("%s / East wing sound: %s"),bOk?TEXT("PASS"):TEXT("FAIL"),What));};
 // the rules
 {
  double L1=0,C1=0,L0=0,C0=0,Lh=0,Ch=0;
  FS47Ambience::Through(TEXT("yard"),1.,L1,C1);FS47Ambience::Through(TEXT("yard"),0.,L0,C0);FS47Ambience::Through(TEXT("yard"),.5,Lh,Ch);
  Check(L0==1.&&C0==9000.&&FMath::IsNearlyEqual(L1,.05)&&FMath::IsNearlyEqual(C1,420.)&&Lh<L0&&Lh>L1&&Ch<C0&&Ch>C1,TEXT("shut in, the desert falls to SARO's room behind its walls (-26 dB, 420 Hz) and half way at half; the open air untouched"));
  bool bMono=true;for(double K=0;K<1.;K+=.1)bMono&=Shut(0,K+.1,0,0)<Shut(0,K,0,0)&&Shut(3,0,0,K+.1)<Shut(3,0,0,K);
  Check(bMono&&Shut(0,0,0,0)==1.&&Shut(3,0,0,0)==1.&&Shut(-1,0,0,0)==0.&&Shut(0,1,0,0)<.2&&Shut(3,0,0,1)<.2&&Shut(0,0,0,1)>Shut(3,0,0,1)+.3&&Shut(1,1,1,1)>Shut(0,1,1,1),
   TEXT("the outside comes in with the door's angle: all shut 1, a room's own door most, another room's door less, the middle rooms least"));
  const FVerb Lab=Verb(0,0),Store=Verb(1,0),Garage=Verb(3,0),GarageUp=Verb(3,1),Out=Verb(-1,0);
  Check(Out.Short==0.f&&Out.Long==0.f&&Lab.Long==0.f&&Store.Long==0.f&&Lab.Short>0.f&&Store.Short>Lab.Short*2.f&&Garage.Long>.2f&&GarageUp.Long<Garage.Long&&GarageUp.Long>0.f,
   TEXT("each room its own echo: the lab nearly dry, storage and calibration short and hard, the garage the long one (less with the big door up), the yard none"));
  Check(FString(Surface(0))==TEXT("vinyl")&&FString(Surface(1))==TEXT("concrete")&&FString(Surface(2))==TEXT("concrete")&&FString(Surface(3))==TEXT("concrete"),TEXT("steps: the lab's vinyl, the slab in the other rooms"));
  Check(TubeHum(0.f,true)==0.f&&TubeHum(1.f,true)==TubeHumFull&&FMath::IsNearlyEqual(TubeHum(.5f,true),TubeHumFull*.5f)&&TubeHum(1.f,false)<TubeHum(1.f,true)&&TubeHumFull<=.03f&&FridgeHum<=.04f&&ClockTick<=.04f,
   TEXT("a tube hums by its level K, a dark one not at all, and every source is quiet (under a step's 0.12)"));
  Check(FridgeRuns(10.,true)&&!FridgeRuns(100.,true)&&!FridgeRuns(10.,false)&&FridgeRuns(FridgePeriod+10.,true),TEXT("the fridge's compressor cycles (55 s in 150) and stops with the power"));
 }
 // the sounding, on an audio with no speaker
 US47Audio* A=NewObject<US47Audio>(GetTransientPackage());
 A->Unlock(false,false);
 A->Buf.Add(TEXT("click"),TSharedPtr<FS47AudioBuffer>(A->Ctx->CreateBuffer(1,2400,24000.f)));
 A->Buf.Add(TEXT("thudSoft"),TSharedPtr<FS47AudioBuffer>(A->Ctx->CreateBuffer(1,2400,24000.f)));
 A->Buf.Add(TEXT("switch"),TSharedPtr<FS47AudioBuffer>(A->Ctx->CreateBuffer(1,2400,24000.f)));
 A->StartNight();A->SetSpace(TEXT("yard"));
 const int32 Noises=S47Noise::Count();
 const US47Audio::FStepPick Vinyl=A->StepPick(TEXT("vinyl")),Slab=A->StepPick(TEXT("concrete"));
 Check(Vinyl.Name.StartsWith(TEXT("stepConcrete"))&&Vinyl.Gain<Slab.Gain&&!Vinyl.Name.Contains(TEXT("Gravel")),TEXT("a step on the vinyl is the slab's, softer; no gravel indoors"));
 FS47EastWingSound S;FIn In;In.Room=0;In.Eye=FVector(24.5,1.6,-1.);In.Leaf[0]=In.Leaf[1]=0.;In.Door=0.;In.bNight=true;In.Now=10.;
 In.TubeAt={FVector(23.4,3.12,-.7),FVector(35.4,3.12,.1)};In.TubeK={1.f,0.f};
 S.Step(A,In);
 Check(FMath::IsNearlyEqual(A->HumGainOf(TEXT("eastwing-tube-0")),TubeHumFull)&&A->HumGainOf(TEXT("eastwing-tube-1"))<=0.f,TEXT("the lit tube hums at its place, the dark one has no hum at all"));
 In.TubeK={.4f,0.f};S.Step(A,In);const float Half=A->HumGainOf(TEXT("eastwing-tube-0"));
 In.TubeK={0.f,0.f};S.Step(A,In);
 Check(FMath::IsNearlyEqual(Half,TubeHumFull*.4f)&&A->HumGainOf(TEXT("eastwing-tube-0"))==0.f,TEXT("the hum follows the tube's K down to silence when it is dark"));
 Check(A->Night.IsValid()&&A->Night->Enclosure()==1.&&FMath::IsNearlyEqual(A->RoomVerbShort(),Verb(0,0).Short)&&FMath::IsNearlyEqual(A->HumGainOf(TEXT("eastwing-fridge")),FridgeHum),
  TEXT("in the lab with every door shut: shut in whole, the lab's echo, the fridge running"));
 // the personnel door opens (0.4 s), stands, and shuts; the clock ticks through it and the roof gives once or twice in two minutes
 const int32 Strikes0=S.Strikes;
 In.TubeK={1.f,0.f};
 for(double T=0;T<120.;T+=.05)
 {
  In.Now=10.+T;In.Leaf[0]=T<1.?0.:T<40.?FMath::Min(1.,(T-1.)*2.5):FMath::Max(0.,1.-(T-40.)*2.5);
  S.Step(A,In);
 }
 Check(S.DoorSounds==3,TEXT("the personnel door: one sound as it opens, one as it starts to shut, one as it meets the frame"));
 Check(S.Ticks>=118&&S.Ticks<=121&&S.Creaks>=2&&S.Creaks<=14&&S.Strikes==Strikes0+1,TEXT("the clock ticks each second, the roof gives now and then at night, a tube strikes once as it lights"));
 Check(!FridgeRuns(In.Now,true)&&A->HumGainOf(TEXT("eastwing-fridge"))==0.f,TEXT("the compressor has stopped by its cycle"));
 In.Leaf[0]=1.;S.Step(A,In);const double OpenShut=A->Night->Enclosure();
 In.Room=-1;S.Step(A,In);
 Check(OpenShut<.2&&A->Night->Enclosure()==0.&&A->RoomVerbShort()==0.f&&A->RoomVerbLong()==0.f&&FMath::IsNearlyEqual(A->HumGainOf(TEXT("eastwing-tube-0")),TubeHumFull*OutsideK),
  TEXT("the door open lets the desert in; out in the yard nothing holds it back, no echo, and the tube's hum is small through the wall"));
 Check(S47Noise::Count()==Noises,TEXT("none of it is posted as a noise the small ones hear (S47Noise untouched: tubes, fridge, clock, roof, doors)"));
 S.Stop(A);A->StopHums();A->Ctx->Close();
 return bAll;
}

// N1110 / EASTWING-SOUND-20261120 (dev, -S47ExportSounds): the wing as the game sounds it, offline on a shadow of the audio.
void S47SoundExport::EastWingClips(const US47Audio& Live,TArray<FClip>& Out)
{
 using FSnd=FS47EastWingSound;
 const auto Add=[&Out](const TCHAR* File,const TCHAR* Where,FRun& Run){Out.Add({File,Where,MoveTemp(Run.Pcm)});};
 const FVector TubeLab(23.4,3.12,-.7),TubeStore(28.75,3.12,-2.1),TubeCal(28.85,3.12,3.1),TubeGarage(35.4,3.12,.1);
 const auto Base=[&](int32 Room,const FVector& Eye)
 {
  FSnd::FIn In;In.Room=Room;In.Eye=Eye;In.Leaf[0]=In.Leaf[1]=0.;In.Door=0.;In.Now=60.;In.TubeAt={TubeLab,TubeStore,TubeCal,TubeGarage};In.TubeK={0.f,0.f,0.f,0.f};return In;
 };
 const auto Hear=[](US47Audio* Au,const FVector& Eye,const FVector& Fwd){Au->Listener(Eye,Fwd,FVector(0,1,0));};
 // steps in each room: the surface and the room's echo
 for(int32 Room:{0,1,3})
 {
  FRun R(Live);FSnd S;FSnd::FIn In=Base(Room,Room==0?FVector(23.5,1.6,2.):Room==1?FVector(28.5,1.6,-3.5):FVector(35.,1.6,-2.));
  Hear(R.Audio(),In.Eye,FVector(0,0,-1));
  for(int32 I=0;I<8;++I){S.Step(R.Audio(),In);R.Audio()->Step(FSnd::Surface(Room));R.Go(.55);}
  R.Go(1.5);
  Add(Room==0?TEXT("eastwing_steps_lab_vinyl"):Room==1?TEXT("eastwing_steps_storage_concrete"):TEXT("eastwing_steps_garage_concrete"),
   Room==0?TEXT("East wing, test lab: eight walking steps on the sheet vinyl (surface 'vinyl': the concrete takes at 0.12, low-pass 2.6 kHz) with the lab's nearly dry echo (short tank, send 0.14). Doors shut, tubes off.")
   :Room==1?TEXT("East wing, parts storage (calibration is the same): eight steps on the slab (surface 'concrete', 0.18) with the short hard echo of a bare block room (short tank, send 0.42). Doors shut, tubes off.")
   :TEXT("East wing, garage: eight steps on the slab (0.18) with the long echo (long tank, send 0.45, about a second) and a little of the short one. Roll-up door down, tubes off."),R);
 }
 { // a tube switched on, struck, held, switched off: the listener standing under it in the lab
  FRun R(Live);FSnd S;FSnd::FIn In=Base(0,FVector(23.4,1.6,-.2));Hear(R.Audio(),In.Eye,FVector(0,0,-1));
  S.Step(R.Audio(),In);R.Go(1.);
  for(double T=0;T<9.;T+=.02)
  {
   // the ballast's strike as S47TubeFlicker draws it, in short: three stutters in the first 0.7 s, then steady; off at 7 s
   const float K=T<.7?(FMath::Fmod(T,.23)<.09?.6f:0.f):T<7.?1.f:0.f;
   In.Now=60.+T;In.TubeK[0]=K;S.Step(R.Audio(),In);R.Go(.02);
  }
  Add(TEXT("eastwing_tube_strike_hum"),TEXT("East wing, the lab's ceiling tube, heard from under it (1.5 m): switched on at 1 s (the starter ticks as it stutters, 'click' at 0.05), the hum at the tube's level K (US47Audio::Hum at 0.022 x K, at the fixture), switched off at 8 s: silent when dark. The wall clock ticks 2.5 m away."),R);
 }
 { // the fridge: comes on, runs, stops
  FRun R(Live);FSnd S;FSnd::FIn In=Base(0,FVector(22.6,1.6,-4.));Hear(R.Audio(),In.Eye,FVector(-1,0,-.5).GetSafeNormal());
  for(double T=0;T<16.;T+=.05){In.Now=T<9.?FSnd::FridgePeriod-2.+T:FSnd::FridgeOn-5.+(T-9.);S.Step(R.Audio(),In);R.Go(.05);}
  Add(TEXT("eastwing_fridge_cycle"),TEXT("East wing, the lab fridge from 1.4 m: the compressor comes on with a knock at 2 s (hum at 0.03, at the fridge), runs, and stops with a shudder at 14 s. In the game it runs 55 s in every 150 while there is power."),R);
 }
 { // the wall clock from close by
  FRun R(Live);FSnd S;FSnd::FIn In=Base(0,FVector(24.6,1.7,-1.));Hear(R.Audio(),In.Eye,FVector(1,0,0));
  for(double T=0;T<8.;T+=.05){In.Now=260.+T;S.Step(R.Audio(),In);R.Go(.05);}
  Add(TEXT("eastwing_wall_clock"),TEXT("East wing, the wall clock on the lab's east wall from 1.3 m: a tick each second ('click' at 0.035, two pitches, at the clock). Heard within 7 m, indoors only. Fridge off, tubes off."),R);
 }
 { // the personnel door from inside, the desert outside coming in and going out with the leaf
  FRun R(Live);FSnd S;FSnd::FIn In=Base(0,FVector(22.,1.6,3.6));Hear(R.Audio(),In.Eye,FVector(0,0,1));In.Now=200.;
  US47Audio* Au=R.Audio();Au->StartNight();Au->SetSpace(TEXT("yard"));
  double Clock=23.*3600.;
  for(double T=0;T<20.;T+=1./60)
  {
   In.Now=220.+T;In.Leaf[0]=T<4.?0.:T<12.?FMath::Min(1.,(T-4.)*2.5):FMath::Max(0.,1.-(T-12.)*2.5);
   S.Step(Au,In);Au->NightLife(1.f/60,In.Eye,Clock);Clock+=1./60;R.Go(1./60);
  }
  Add(TEXT("eastwing_personnel_door_inside"),TEXT("East wing, the personnel door heard from inside the lab (2 m), 23:00: shut for 4 s (the desert at -26 dB through the wall), opened (latch and hinges; the night comes in over 0.4 s with the leaf), shut again at 12 s (the leaf starts, then meets the frame with the heavy sound and the latch), and the night goes out."),R);
 }
 { // the roof cooling at night, in the garage, everything shut and dark: four minutes' worth in 40 s is not the game's pace, so this is the real pace
  FRun R(Live);FSnd S;FSnd::FIn In=Base(3,FVector(35.,1.6,0.));Hear(R.Audio(),In.Eye,FVector(0,0,1));In.bNight=true;In.bPowered=false;
  for(double T=0;T<45.;T+=.05){In.Now=300.+T;S.Step(R.Audio(),In);R.Go(.05);}
  Add(TEXT("eastwing_garage_night_roof"),TEXT("East wing, the garage at night, doors shut, tubes off, power off: 45 s at the game's own pace. Silence, and the roof and the big door's metal giving as they cool (a quiet 'click' or 'thudSoft' at 0.1 to 0.2, pitched down, somewhere overhead, every 9 to 34 s) in the garage's long echo."),R);
 }
 { // one walk of the route, 80 s: the yard, in by the personnel door, lab (tubes on), storage, calibration, garage, the roll-up door up, out, and it comes down behind
  FRun R(Live);FSnd S;US47Audio* Au=R.Audio();Au->StartNight();Au->SetSpace(TEXT("yard"));
  struct FLeg{FVector2D To;double Wait;};
  const FVector2D Start(21.85,13.);
  const FLeg Legs[]={{{21.85,6.3},1.6},{{21.85,4.2},1.2},{{23.2,4.6},2.5},{{23.4,-.5},3.},{{22.6,-3.8},3.},{{25.,-1.},2.},{{27.,-2.},0.},{{28.6,-3.2},2.5},{{28.6,2.8},2.5},{{31.,1.5},0.},{{34.5,-1.},3.},{{35.4,4.2},5.5},{{35.4,10.},3.}};
  FSnd::FIn In=Base(-1,FVector(Start.X,1.6,Start.Y));In.bNight=true;
  double Clock=23.5*3600.,Now=400.,Door=0.,DoorWant=0.,LeafWant=0.,TubesAt=-1.;
  FVector2D P=Start;
  const auto Frame=[&](const FVector2D& Fwd)
  {
   const double D=1./60;Now+=D;Clock+=D;
   In.Now=Now;In.Leaf[0]=FMath::FInterpConstantTo(In.Leaf[0],LeafWant,D,2.5);Door=FMath::FInterpConstantTo(Door,DoorWant,D,1./4.5);In.Door=Door;
   In.Room=FS47EastWing::RoomAt(P.X,P.Y);In.Eye=FVector(P.X,1.6,P.Y);
   if(TubesAt>=0.){const double T=Now-TubesAt;const float K=T<.7?(FMath::Fmod(T,.23)<.09?.6f:0.f):1.f;In.TubeK[0]=K;In.TubeK[1]=T>.25?K:0.f;In.TubeK[2]=T>.4?K:0.f;}
   Au->Listener(In.Eye,FVector(Fwd.X,0,Fwd.Y),FVector(0,1,0));
   S.Step(Au,In);Au->NightLife(float(D),In.Eye,Clock);R.Go(D);
  };
  In.Leaf[0]=0.;
  int32 Leg=0;
  for(const FLeg& L:Legs)
  {
   const FVector2D Dir=(L.To-P).GetSafeNormal();double Since=0.;
   while(FVector2D::Distance(P,L.To)>.03)
   {
    P+=Dir*FMath::Min(1.35/60,FVector2D::Distance(P,L.To));Since+=1./60;
    if(Since>=.52){Since=0.;const int32 Room=FS47EastWing::RoomAt(P.X,P.Y);Au->Step(Room>=0?FSnd::Surface(Room):P.Y>7.5?TEXT("dirt"):TEXT("concrete"));}
    Frame(Dir);
   }
   // what the player does at the end of each leg
   if(Leg==0)LeafWant=1.;                       // at the personnel door: open it
   if(Leg==1)LeafWant=0.;                       // inside: shut it behind
   if(Leg==2){TubesAt=Now+1.;FS47Sound Sw;Sw.At=FVector(22.9,1.3,5.25);Sw.Gain=.45f;Au->Sfx(Au->Or(TEXT("small_switch"),TEXT("switch")),Sw);} // the lab's light switch
   if(Leg==11){DoorWant=1.;Au->Play(TEXT("door_metal"),.55f,S47Three::ToUE(FVector(35.4,2.6,5.5)),.7f);}     // the roll-up door's station (the motor itself is not in this render)
   if(Leg==12)DoorWant=0.;
   for(double W=0;W<L.Wait;W+=1./60)Frame(Dir);
   ++Leg;
  }
  for(double W=0;W<5.;W+=1./60)Frame(FVector2D(0,-1));
  Add(TEXT("eastwing_walk_route"),TEXT("One walk of the east wing's route at 23:30, rendered offline by the game's own code (not a recording of the game's output): the yard's gravel then the concrete apron, the personnel door opened and shut behind (the night goes out), the lab on vinyl, the tubes switched on (strike, hum), to the fridge and past the clock, parts storage and calibration (short hard echo), the garage (long echo), the roll-up door raised (the night comes in as it rises; the door's motor loop is not in this render), out onto the apron, and the door down again. The fridge's compressor comes on about 50 s in."),R);
 }
}
