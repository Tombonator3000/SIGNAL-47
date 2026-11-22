#include "S47FigureLife.h"
#include "HAL/IConsoleManager.h"

// FIGURE-LIFE-20261122: the pure part (S47FigureLife.h). The drawing is the scenarios' own and FS47Happenings::PoseLife.
namespace S47FigureLifeLocal
{
 TAutoConsoleVariable<int32> CvLife(TEXT("s47.scen.Life"),1,TEXT("Tom's five Tripo figures in scenarios J to N (the grade, the pump, the siege, the red light, the haul road) given life by code (S47FigureLife): 1 a breath (a scale pulse of half a percent to a percent and a half, three to five seconds, no two in step), a slow sway about the feet, the turn to what it watches never faster than its own rate, the hovering one's slow bob, a glide with a lean where one moves between two points, the visor's glint, the red face and the eyeshine swelling and blinking; only while shown and within 120 m, at most 30 times a second. 0 the still figures exactly as before."));
 constexpr double TwoPi=2.*UE_DOUBLE_PI;
 double Rad(double Deg){return FMath::DegreesToRadians(Deg);}
 // A repeatable 0..1 from a seed and a salt.
 double R01(uint32 Seed,uint32 Salt)
 {
  uint32 H=Seed^(Salt*0x9e3779b9u);
  H^=H>>16;H*=0x7feb352du;H^=H>>15;H*=0x846ca68bu;H^=H>>16;
  return double(H>>8)/16777216.;
 }
 // The breath's wave: in quicker than out (the phase hurried on the rise), never past 1 either way.
 double Wave(double Theta){return FMath::Sin(Theta+.35*FMath::Sin(Theta));}
 S47FigureLife::FTune Make(double SwayDeg,double SwayS,double WanderDeg,double WanderS,double TurnDegPerS,bool bHover,double GlideW,double CutM,double LeanPer,double LeanMax,double BreathUp)
 {
  S47FigureLife::FTune T;
  T.SwayDeg=SwayDeg;T.SwayS=SwayS;T.WanderDeg=WanderDeg;T.WanderS=WanderS;T.TurnDegPerS=TurnDegPerS;T.bHover=bHover;
  T.GlideW=GlideW;T.CutM=CutM;T.LeanDegPerMps=LeanPer;T.LeanMaxDeg=LeanMax;T.BreathUp=BreathUp;
  return T;
 }
 // The five (S47Tripo5's order of the scenarios: J K L M N).
 //  Quarouble   short and broad in its suit: stiff, little height in its breath; its turn is the grade's own (FS47Grade::TurnDegPerSec,
 //              24 a second), followed here at twice that so the life never lags it; it does not move.
 //  Pascagoula  compact and heavy, slow to turn (it turns from the player to the truck over a couple of seconds); its step in a cut of the
 //              lamp glides, a lunge of half a second leaning in; the cut to the truck's side is drawn at once.
 //  Kelly       small, the ears up: quick to turn to the eye at the glass, more sway; every move from one opening to another is a cut.
 //  Flatwoods   tall and hovering: the slow bob over the scenario's own float, a slow sway; the turn cap is high (its sweeps turn in a
 //              second: FS47RedHill::SweepTurn) and only takes the jump out of the blend of its two ways; a little lean into its round.
 //  Petare      low and quick: it turns at once, glides into its dash and out of it, leaning hard, never popping.
 const S47FigureLife::FTune Tunes[int32(S47FigureLife::EKind::Count)]={
  Make(.55,8.5,1.2,12.,48.,false,0.,1.,0.,0.,.3),
  Make(.45,9.5,1.0,13.,60.,false,9.,3.5,1.4,7.,.35),
  Make(1.1,5.5,2.5,8.,90.,false,0.,.5,0.,0.,.45),
  Make(.9,10.,1.0,14.,200.,true,0.,2.,1.2,3.,.5),
  Make(.8,4.6,2.0,9.,300.,false,14.,2.5,1.6,11.,.4),
 };
}

const S47FigureLife::FTune& S47FigureLife::TuneOf(EKind K)
{
 using namespace S47FigureLifeLocal;
 return Tunes[FMath::Clamp(int32(K),0,int32(EKind::Count)-1)];
}
bool S47FigureLife::Enabled(){return S47FigureLifeLocal::CvLife.GetValueOnGameThread()!=0;}
uint32 S47FigureLife::SeedFor(int32 GameSeed,EKind K,int32 Slot)
{
 uint32 H=(uint32(GameSeed)*0x9e3779b1u)^((uint32(K)+1u)*0x85ebca77u)^((uint32(Slot)+7u)*0xc2b2ae3du);
 H^=H>>15;H*=0x2c1b3c6du;H^=H>>12;H*=0x297a2d39u;H^=H>>15;
 return H;
}
double S47FigureLife::TurnToward(double Yaw,double Want,double Dt,double DegPerS)
{
 if(!FMath::IsFinite(Yaw))return FMath::IsFinite(Want)?Want:0.;
 if(!FMath::IsFinite(Want))return Yaw;
 const double D=FMath::UnwindRadians(Want-Yaw);
 const double Step=FMath::DegreesToRadians(FMath::Max(0.,DegPerS))*(FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,StepMax):0.);
 return FMath::UnwindRadians(Yaw+FMath::Clamp(D,-Step,Step));
}

void S47FigureLife::FLife::Use(EKind K,uint32 InSeed)
{
 using namespace S47FigureLifeLocal;
 if(bSet&&K==Kind&&InSeed==Seed)return;
 Kind=K;Seed=InSeed;bSet=true;T=TuneOf(K);bInit=false;Last=0;
 BAmp=FMath::Lerp(BreathMin,BreathMax,R01(Seed,1));
 BPer=FMath::Lerp(BreathMinS,BreathMaxS,R01(Seed,2));
 BPh=TwoPi*R01(Seed,3);
 SPer=FMath::Max(.5,T.SwayS)*FMath::Lerp(.8,1.25,R01(Seed,4));SPh=TwoPi*R01(Seed,5);SPh2=TwoPi*R01(Seed,6);
 WPer=FMath::Max(.5,T.WanderS)*FMath::Lerp(.8,1.25,R01(Seed,7));WPh=TwoPi*R01(Seed,8);
 HAmp=T.bHover?FMath::Lerp(HoverMin,HoverMax,R01(Seed,9)):0.;
 HPer=FMath::Max(.5,T.HoverS)*FMath::Lerp(.85,1.2,R01(Seed,10));HPh=TwoPi*R01(Seed,11);
}

void S47FigureLife::FLife::Compose(const FVector& Feet)
{
 using namespace S47FigureLifeLocal;
 Out.Foot=Feet+FVector(0,HoverNow,0);
 Out.Yaw=FMath::UnwindRadians(YawNow+WanderNow);
 // The sway in its own frame: fore and aft about its side, side to side about its front (three-space, y up; +z its face at yaw 0).
 const double Y=Out.Yaw;
 const FVector Side(FMath::Cos(Y),0,-FMath::Sin(Y)),Front(FMath::Sin(Y),0,FMath::Cos(Y));
 FQuat Q=FQuat(Side,PitchNow)*FQuat(Front,RollNow);
 // The lean into the way it goes: about up × the way, so that its top goes that way.
 const double Sp=FMath::Sqrt(Vel.X*Vel.X+Vel.Z*Vel.Z);
 if(LeanNow>1e-3&&Sp>1e-3)Q=FQuat(FVector(Vel.Z/Sp,0,-Vel.X/Sp),Rad(LeanNow))*Q;
 Out.Tilt=BaseTilt*Q;
 Out.Scale=FVector(1.+BAmp*BreathNow,1.+BAmp*T.BreathUp*BreathNow,1.+BAmp*BreathNow);
 Out.Breath=BreathNow;Out.Clock=Clock;
}

bool S47FigureLife::FLife::Step(double Dt,const FVector& Foot,double WantYaw,const FQuat& Tilt)
{
 using namespace S47FigureLifeLocal;
 Last=0;
 if(!bSet)Use(EKind::Quarouble,0);
 if(!FMath::IsFinite(Foot.X)||!FMath::IsFinite(Foot.Y)||!FMath::IsFinite(Foot.Z)||!FMath::IsFinite(WantYaw))return false;
 const double D=FMath::IsFinite(Dt)?FMath::Max(0.,Dt):0.;
 if(!bInit)
 {
  // Shown: still where the scenario has it, facing its interest; the life comes up from nothing over WakeS.
  bInit=true;Pos=Base=Foot;Vel=FVector::ZeroVector;BaseTilt=Tilt;YawNow=FMath::UnwindRadians(WantYaw);Acc=0;Clock=0;LeanNow=0;
  HoverNow=WanderNow=BreathNow=PitchNow=RollNow=0;
  Compose(Pos);
  return true;
 }
 Acc+=D;
 // A cut (a jump farther than CutM since the last frame): drawn there at once, facing its interest; its breath and sway go on.
 if(FVector::Dist(Foot,Base)>T.CutM)
 {
  Pos=Base=Foot;Vel=FVector::ZeroVector;BaseTilt=Tilt;YawNow=FMath::UnwindRadians(WantYaw);LeanNow=0;
  Compose(Pos);
  return true;
 }
 const bool bMoved=!Foot.Equals(Base,.001)||!Tilt.Equals(BaseTilt,1e-6);
 Base=Foot;BaseTilt=Tilt;
 // (a nanosecond's grace, so that frames that add up to the period exactly in decimals are not one short in binary)
 if(Acc>=1./Hz-1e-7)
 {
  // A life step: never longer than StepMax, whatever the frame was (a hitch never swings it round or throws it).
  const double H=FMath::Min(Acc,StepMax);Acc=0;Last=H;++Count;Clock+=H;
  if(T.GlideW>0)
  {
   // The drawn feet after the scenario's, critically damped (exact for the step: stable at any length): from still, to rest.
   const double W=T.GlideW,E=FMath::Exp(-W*H);
   const FVector X0=Pos-Foot,J=Vel+X0*W;
   Pos=Foot+(X0+J*H)*E;Vel=(Vel-J*(W*H))*E;
   if(Pos.Equals(Foot,.0005)&&Vel.SizeSquared()<1e-6){Pos=Foot;Vel=FVector::ZeroVector;}
  }
  else
  {
   // Drawn where the scenario has it; the way it went since the last step, smoothed, is only for its lean.
   const FVector V=(Foot-Pos)/FMath::Max(H,1e-3);
   Vel+=(V-Vel)*(1.-FMath::Exp(-H/.3));
   if(Vel.SizeSquared()<1e-8)Vel=FVector::ZeroVector;
   Pos=Foot;
  }
  YawNow=TurnToward(YawNow,WantYaw,H,T.TurnDegPerS);
  const double Wake=FMath::SmoothStep(0.,WakeS,Clock);
  BreathNow=Wake*Wave(TwoPi*Clock/BPer+BPh);
  HoverNow=Wake*HAmp*FMath::Sin(TwoPi*Clock/HPer+HPh);
  WanderNow=Wake*Rad(T.WanderDeg)*FMath::Sin(TwoPi*Clock/WPer+WPh);
  PitchNow=Wake*Rad(T.SwayDeg)*FMath::Sin(TwoPi*Clock/SPer+SPh);
  RollNow=Wake*Rad(T.SwayDeg)*.7*FMath::Sin(TwoPi*Clock/(SPer*1.37)+SPh2);
  const double Sp=FMath::Sqrt(Vel.X*Vel.X+Vel.Z*Vel.Z);
  LeanNow=FMath::Min(T.LeanMaxDeg,T.LeanDegPerMps*Sp);
  Compose(Pos);
  return true;
 }
 // Between life steps: a glide under way is drawn where it has got to by now; a figure the scenario moves (or tilts) is drawn where it
 // has it now, with the life's offsets of the last step (as the scenario drew it each frame before); one that stands is not posed again.
 if(T.GlideW>0&&Vel.SizeSquared()>1e-4){Compose(Pos+Vel*Acc);return true;}
 if(bMoved){Compose(T.GlideW>0?Pos:Foot);return true;}
 return false;
}

bool S47FigureLife::SelfTest(TArray<FString>& Lines)
{
 using namespace S47FigureLifeLocal;
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bPass,const FString& Why){bOk&=bPass;Lines.Add(FString::Printf(TEXT("%s figure life: %s"),bPass?TEXT("PASS"):TEXT("FAIL"),*Why));};
 const auto Angle=[](const FQuat& Q){return FMath::RadiansToDegrees(2.*FMath::Acos(FMath::Clamp(FMath::Abs(Q.W),0.,1.)));};
 const TCHAR* const Names[]={TEXT("Quarouble"),TEXT("Pascagoula"),TEXT("Kelly"),TEXT("Flatwoods"),TEXT("Petare")};
 // A simulated minute for each of the five, three of each: at 60 frames a second, with a fifth-of-a-second hitch and a three-second one
 // in it; it stands. The breath, the sway, the drift of its look and the hover stay in their bounds and are there; at most 30 steps a
 // second, none longer than half a second; the breath's period is its own.
 {
  bool bBounds=true,bAlive=true,bRate=true,bPeriod=true,bHover=true;FString Bad;
  for(int32 Ki=0;Ki<int32(EKind::Count);++Ki)for(int32 Slot=0;Slot<3;++Slot)
  {
   const EKind K=EKind(Ki);const FTune& Tn=TuneOf(K);
   FLife L;L.Use(K,SeedFor(4711,K,Slot));
   const FVector Feet(12,3,-40);const double Want=.7;
   double MaxSx=0,MaxSy=0,MaxTilt=0,MaxDy=0,MaxWander=0,MaxStep=0,Was=0;int32 Cross=0,Frames=0;
   double Tm=0;
   while(Tm<60.)
   {
    const double Dt=Frames==600?.2:Frames==1800?3.:1./60.;
    ++Frames;Tm+=Dt;
    L.Step(Dt,Feet,Want);
    const FPose& P=L.Pose();
    MaxStep=FMath::Max(MaxStep,L.Stepped());
    if(Tm<WakeS+.1)continue;
    MaxSx=FMath::Max(MaxSx,FMath::Abs(P.Scale.X-1.));MaxSy=FMath::Max(MaxSy,FMath::Abs(P.Scale.Y-1.));
    MaxTilt=FMath::Max(MaxTilt,Angle(P.Tilt));MaxDy=FMath::Max(MaxDy,FMath::Abs(P.Foot.Y-Feet.Y));
    MaxWander=FMath::Max(MaxWander,FMath::Abs(FMath::RadiansToDegrees(FMath::UnwindRadians(P.Yaw-Want))));
    if(L.Stepped()>0){if(Was!=0&&(P.Breath>0)!=(Was>0))++Cross;Was=P.Breath;}
   }
   const double Amp=L.BreathAmp();
   const bool bB=Amp>=BreathMin-1e-9&&Amp<=BreathMax+1e-9&&MaxSx<=Amp+1e-9&&MaxSy<=Amp*Tn.BreathUp+1e-9&&MaxTilt<=Tn.SwayDeg*1.25+.01&&MaxWander<=Tn.WanderDeg+.01
    &&FMath::Abs(L.Pose().Foot.X-Feet.X)<1e-9&&FMath::Abs(L.Pose().Foot.Z-Feet.Z)<1e-9;
   const bool bA=MaxSx>=Amp*.9&&MaxTilt>=Tn.SwayDeg*.5&&MaxWander>=Tn.WanderDeg*.3;
   // (60 s at 30 a second, the two hitches one step each)
   const bool bR=L.Steps()<=int32(60.*Hz)+4&&L.Steps()>=int32(55.*Hz)-4&&MaxStep<=StepMax+1e-9;
   const double Per=L.BreathPeriod(),Expect=2.*(60.-WakeS)/Per;
   const bool bP=Per>=BreathMinS-1e-9&&Per<=BreathMaxS+1e-9&&FMath::Abs(Cross-Expect)<=4.;
   const bool bH=Tn.bHover?(L.HoverAmp()>=HoverMin-1e-9&&L.HoverAmp()<=HoverMax+1e-9&&MaxDy<=L.HoverAmp()+1e-9&&MaxDy>=L.HoverAmp()*.9):(L.HoverAmp()==0&&MaxDy<1e-9);
   if(!(bB&&bA&&bR&&bP&&bH)&&Bad.IsEmpty())
    Bad=FString::Printf(TEXT(" (%s %d: breath %.4f of %.4f, height %.4f, sway %.2f of %.2f deg, look %.2f deg, hover %.3f of %.3f m, %d steps, longest %.2f s, period %.2f s with %d turns of %.0f)"),
     Names[Ki],Slot,MaxSx,Amp,MaxSy,MaxTilt,Tn.SwayDeg,MaxWander,MaxDy,L.HoverAmp(),L.Steps(),MaxStep,Per,Cross,Expect);
   bBounds&=bB;bAlive&=bA;bRate&=bR;bPeriod&=bP;bHover&=bH;
  }
  Check(bBounds,TEXT("over a simulated minute (with a 0.2 s and a 3 s hitch) the breath stays within 0.5 to 1.5 % (each figure's own), the sway within its degree, the look's drift within its own, the feet where the scenario has them")+Bad);
  Check(bAlive,TEXT("and it is there: the breath reaches its amplitude, the sway and the look move"));
  Check(bRate,TEXT("at most 30 life steps a second, none covering more than half a second (the d173 clamp)"));
  Check(bPeriod,TEXT("each breath takes 3 to 5 s (its own period: as many turns of the wave as a minute holds)"));
  Check(bHover,TEXT("only the hovering one (Flatwoods) bobs, 3 to 6 cm each way and no more; the others keep their feet"));
 }
 // No two in step: the seed's amplitude, period and phase differ between slots and kinds; the two at the siege are not alike at one moment.
 {
  bool bApart=true;
  TArray<FVector> Seen;
  for(int32 Ki=0;Ki<int32(EKind::Count);++Ki)for(int32 Slot=0;Slot<3;++Slot)
  {
   FLife L;L.Use(EKind(Ki),SeedFor(99,EKind(Ki),Slot));
   const FVector Me(L.BreathPeriod(),L.BreathAmp(),L.BreathPhase());
   for(const FVector& O:Seen)bApart&=FMath::Abs(O.X-Me.X)>.005||FMath::Abs(O.Y-Me.Y)>.0001||FMath::Abs(O.Z-Me.Z)>.05;
   Seen.Add(Me);
  }
  FLife A,B;A.Use(EKind::Kelly,SeedFor(99,EKind::Kelly,0));B.Use(EKind::Kelly,SeedFor(99,EKind::Kelly,1));
  double Diff=0;
  for(int32 I=0;I<1800;++I){A.Step(1./60.,FVector::ZeroVector,0);B.Step(1./60.,FVector(2,0,0),0);Diff=FMath::Max(Diff,FMath::Abs(A.Pose().Breath-B.Pose().Breath));}
  Check(bApart&&Diff>.3,FString::Printf(TEXT("no two figures breathe in step (fifteen seeds apart; the siege's two differ by up to %.2f of the wave in 30 s)"),Diff));
 }
 // Off: s47.scen.Life 0, hidden, or the eye past NearM, and the caller draws the scenario's own pose (FLife is not stepped at all); shown
 // again it starts still where it is, facing its interest, and comes up over WakeS (no pop).
 {
  const bool bGate=!Live(false,true,10.)&&!Live(true,false,10.)&&!Live(true,true,NearM+1.)&&!Live(true,true,1e9)&&Live(true,true,NearM-1.);
  // A minute with the switch off, as a scenario's tick asks it: nothing stepped, the drawn pose the scenario's own each frame.
  FLife L;L.Use(EKind::Flatwoods,SeedFor(3,EKind::Flatwoods,0));
  bool bStill=true;
  const FVector Feet(1,2,3);
  for(int32 I=0;I<3600;++I)
  {
   const bool bOn=Live(false,true,20.);
   FVector Drawn=Feet;double Yaw=.4;FVector Scale(1);FQuat Tilt=FQuat::Identity;
   if(bOn){L.Step(1./60.,Feet,.4);Drawn=L.Pose().Foot;Yaw=L.Pose().Yaw;Scale=L.Pose().Scale;Tilt=L.Pose().Tilt;}else L.Reset();
   bStill&=Drawn==Feet&&Yaw==.4&&Scale==FVector(1)&&Tilt.Equals(FQuat::Identity,0.);
  }
  bStill&=L.Steps()==0;
  // Shown: the first pose is the scenario's exactly; a tenth of a second on it has hardly begun.
  L.Reset();L.Step(1./60.,Feet,.4);
  const FPose First=L.Pose();
  for(int32 I=0;I<6;++I)L.Step(1./60.,Feet,.4);
  const bool bFirst=First.Foot==Feet&&First.Yaw==.4&&First.Scale==FVector(1)&&Angle(First.Tilt)<1e-9;
  const bool bSoft=FMath::Abs(L.Pose().Scale.X-1.)<L.BreathAmp()*.05&&Angle(L.Pose().Tilt)<TuneOf(EKind::Flatwoods).SwayDeg*.05&&FMath::Abs(L.Pose().Foot.Y-Feet.Y)<L.HoverAmp()*.05;
  Check(bGate&&bStill&&bFirst&&bSoft,TEXT("s47.scen.Life 0 (or hidden, or past 120 m): no step and no motion over a minute, the scenario's own pose; shown again it starts from that pose exactly and wakes slowly"));
 }
 // The turn: capped at its rate, and a hitch of three seconds turns it half a second's worth, no more.
 {
  FLife L;L.Use(EKind::Pascagoula,SeedFor(5,EKind::Pascagoula,0));
  L.Step(1./60.,FVector::ZeroVector,0);
  const double Rate=TuneOf(EKind::Pascagoula).TurnDegPerS;
  L.Step(3.,FVector::ZeroVector,UE_DOUBLE_PI-.1);
  const double AfterHitch=FMath::RadiansToDegrees(FMath::Abs(L.Yaw()));
  for(int32 I=0;I<30;++I)L.Step(1./60.,FVector::ZeroVector,UE_DOUBLE_PI-.1);
  const double AfterHalf=FMath::RadiansToDegrees(FMath::Abs(L.Yaw()));
  // The short way round: from a yaw of many turns' worth it still goes the near way.
  const double Y=TurnToward(40.*UE_DOUBLE_PI+.1,0.,.5,Rate);
  Check(AfterHitch<=Rate*StepMax+1e-6&&AfterHitch>=Rate*StepMax*.99&&FMath::Abs(AfterHalf-AfterHitch-Rate*.5)<Rate*.05&&FMath::Abs(Y)<.1&&FMath::Abs(Y)<FMath::Abs(FMath::UnwindRadians(40.*UE_DOUBLE_PI+.1))+1e-9,
   FString::Printf(TEXT("the turn to its interest is held to %.0f deg/s: after a 3 s hitch %.1f deg (half a second's worth), after another half second %.1f; always the short way"),Rate,AfterHitch,AfterHalf));
 }
 // The glide: Pascagoula's step of 2.4 m in a cut of the lamp. It sets off from still, never jumps a frame, comes to rest at the new
 // spot within a second, leaning into it on the way and upright at rest. A jump of 30 m (to the truck's side) is a cut: there at once.
 {
  FLife L;L.Use(EKind::Pascagoula,SeedFor(8,EKind::Pascagoula,0));
  const FTune& Tn=TuneOf(EKind::Pascagoula);
  for(int32 I=0;I<120;++I)L.Step(1./60.,FVector::ZeroVector,0);
  const FVector To(0,0,2.4);
  double MaxFrame=0,FirstCover=-1,FirstSpeed=-1,PeakSpeed=0,MaxLean=0,At1=1e9,SpeedAt12=1e9;FVector Was=L.Pose().Foot;
  for(int32 I=1;I<=90;++I)
  {
   L.Step(1./60.,To,0);
   const FVector Now(L.Pose().Foot.X,0,L.Pose().Foot.Z);const FVector Prev(Was.X,0,Was.Z);
   const double Moved=FVector::Dist(Now,Prev);
   // (from still: by its first life step it has covered a few hundredths of the step, at well under its top speed)
   if(FirstCover<0&&L.Stepped()>0){FirstCover=FVector::Dist(Now,FVector::ZeroVector);FirstSpeed=L.Speed();}
   PeakSpeed=FMath::Max(PeakSpeed,L.Speed());
   MaxFrame=FMath::Max(MaxFrame,Moved);MaxLean=FMath::Max(MaxLean,L.Lean());
   if(I==60)At1=FVector::Dist(Now,To);
   if(I==72)SpeedAt12=L.Speed();
   Was=L.Pose().Foot;
  }
  for(int32 I=0;I<120;++I)L.Step(1./60.,To,0);
  const double LeanRest=L.Lean();
  FLife C=L;
  C.Step(1./60.,FVector(30,0,2.4),1.);
  const bool bCut=FMath::Abs(C.Pose().Foot.X-30.)<1e-9&&FMath::Abs(C.Pose().Foot.Z-2.4)<1e-9&&FMath::Abs(C.Yaw()-1.)<1e-9;
  Check(FirstCover>=0&&FirstCover<2.4*.05&&FirstSpeed<PeakSpeed*.75&&MaxFrame<.2&&At1<.03&&SpeedAt12<.08&&MaxLean>1.&&MaxLean<=Tn.LeanMaxDeg+1e-9&&LeanRest<.2&&bCut,
   FString::Printf(TEXT("a 2.4 m step glides: %.3f m by its first step at %.1f of a top %.1f m/s, at most %.3f m a frame, %.3f m short after a second, %.3f m/s at 1.2 s; it leans up to %.1f deg (cap %.0f), %.2f at rest; a 30 m jump is a cut, drawn there at once"),
    FirstCover,FirstSpeed,PeakSpeed,MaxFrame,At1,SpeedAt12,MaxLean,Tn.LeanMaxDeg,LeanRest));
 }
 // Petare's dash for the brush at 6.5 m/s for a second and then still: from still into it, never more than a metre and a half behind,
 // leaning no more than its cap, at rest half a second after the scenario's own stop.
 {
  FLife L;L.Use(EKind::Petare,SeedFor(8,EKind::Petare,1));
  const FTune& Tn=TuneOf(EKind::Petare);
  for(int32 I=0;I<60;++I)L.Step(1./60.,FVector::ZeroVector,0);
  double MaxBehind=0,MaxLean=0,FirstSpeed=-1,MaxFrame=0;FVector Was=L.Pose().Foot;
  FVector Feet=FVector::ZeroVector;
  for(int32 I=1;I<=60;++I)
  {
   Feet.X+=6.5/60.;L.Step(1./60.,Feet,UE_DOUBLE_PI*.5);
   const FVector Now(L.Pose().Foot.X,0,L.Pose().Foot.Z);
   if(FirstSpeed<0&&L.Stepped()>0)FirstSpeed=L.Speed();
   MaxBehind=FMath::Max(MaxBehind,FMath::Abs(Feet.X-Now.X));MaxLean=FMath::Max(MaxLean,L.Lean());
   MaxFrame=FMath::Max(MaxFrame,FVector::Dist(Now,FVector(Was.X,0,Was.Z)));Was=L.Pose().Foot;
  }
  for(int32 I=0;I<30;++I)L.Step(1./60.,Feet,UE_DOUBLE_PI*.5);
  const double Rest=FMath::Abs(Feet.X-L.Pose().Foot.X);
  Check(FirstSpeed>=0&&FirstSpeed<2.5&&MaxBehind<1.5&&MaxLean>3.&&MaxLean<=Tn.LeanMaxDeg+1e-9&&Rest<.05&&MaxFrame<.25,
   FString::Printf(TEXT("a dash at 6.5 m/s: %.2f m/s at the first step, at most %.2f m behind, a lean up to %.1f deg (cap %.0f), %.3f m short half a second after the stop"),FirstSpeed,MaxBehind,MaxLean,Tn.LeanMaxDeg,Rest));
 }
 // A figure that stands is not posed again between life steps (at 240 frames a second: posed 30 times, not 240); one the scenario moves is.
 {
  FLife L;L.Use(EKind::Quarouble,SeedFor(1,EKind::Quarouble,0));
  L.Step(1./240.,FVector::ZeroVector,0);
  int32 Posed=0;
  for(int32 I=0;I<240;++I)Posed+=L.Step(1./240.,FVector::ZeroVector,0)?1:0;
  FLife Mv;Mv.Use(EKind::Flatwoods,SeedFor(1,EKind::Flatwoods,0));
  Mv.Step(1./240.,FVector::ZeroVector,0);
  int32 Moved=0;
  for(int32 I=0;I<240;++I)Moved+=Mv.Step(1./240.,FVector((I+1)*.006,0,0),0)?1:0;
  Check(Posed>=29&&Posed<=31&&Moved==240&&Mv.Steps()<=31,FString::Printf(TEXT("standing, posed %d times in a second at 240 frames; moved by its scenario, drawn every frame as before (%d) with %d life steps"),Posed,Moved,Mv.Steps()));
 }
 return bOk;
}
