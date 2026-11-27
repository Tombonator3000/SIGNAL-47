#include "S47ArrayMini.h"
#include "S47TextCritic.h"
#include "S47ArrayWear.h"
#include "S47Audio.h"
#include "S47SoundExport.h"
#include "S47ArrayWork.h"
#include "HAL/IConsoleManager.h"

// ARRAY-MINI-20261120: see the header.
namespace S47ArrayMiniLocal
{
 TAutoConsoleVariable<int32> CvArmMiniLook(TEXT("s47.array.MiniLook"),1,TEXT("Array repair by hand, how the open box is shown: 1 a 1986 photograph of the cabinet with the parts on it (flashlight, dust, the arc); 0 the drawn box of round 1."));
#include "S47ArrayMiniAtlas.inl"
 TAutoConsoleVariable<int32> CvArmMiniGames(TEXT("s47.array.MiniGames"),1,TEXT("Array repair by hand: 1 the fuses, relays, splice, drive motor and the peaking after the movement test are small jobs done in the open junction box (20 to 60 s each); 0 the timed buttons as before."));
 uint32 ArmMix(uint32 H){H^=H>>16;H*=0x7feb352du;H^=H>>15;H*=0x846ca68bu;H^=H>>16;return H;}
 FBox2D ArmBox(double X0,double Y0,double X1,double Y1){return FBox2D(FVector2D(X0,Y0),FVector2D(X1,Y1));}
 double ArmEndY(int32 I){return 105.+I*78.;}
 const FVector2D ArmBolts[4]={FVector2D(285,95),FVector2D(615,95),FVector2D(615,385),FVector2D(285,385)};
 constexpr double ArmTrack0=150,ArmTrack1=750;
 // the photo look: where the parts are on the photograph (its pixels)
 const FVector2D ArmPhotoBolts[4]={FVector2D(362,592),FVector2D(522,580),FVector2D(524,734),FVector2D(364,728)};
 constexpr double ArmLowerX[4]={742,812,884,954},ArmUpperX[4]={773,854,931,1013};
 void ArmNormalise(TArray<float>& S,float To)
 {
  float Top=0;for(const float V:S)Top=FMath::Max(Top,FMath::Abs(V));
  if(Top>1e-6f)for(float& V:S)V*=To/Top;
 }
}
using namespace S47ArrayMiniLocal;

bool S47ArrayMini::On(){return CvArmMiniGames.GetValueOnGameThread()!=0;}
bool S47ArrayMini::Photo(){return CvArmMiniLook.GetValueOnGameThread()!=0;}
FBox2D S47ArrayMini::PhotoView(EGame G)
{
 // each as wide as it is, CanvasH / CanvasW as high
 const auto V=[](double X0,double Y0,double W){return ArmBox(X0,Y0,X0+W,Y0+W*CanvasH/CanvasW);};
 switch(G)
 {
 case EGame::Fuse:return V(43,105,1000);
 case EGame::Relay:return V(610,60,860);
 case EGame::Splice:return V(240,165,1240);
 case EGame::Motor:return V(110,425,860);
 default:return V(0,(ArmBoxH-ArmBoxW*CanvasH/CanvasW)*.5,ArmBoxW);
 }
}
S47ArrayMini::EGame S47ArrayMini::GameFor(const FString& Item)
{
 return Item==TEXT("fuse")?EGame::Fuse:Item==TEXT("relay")?EGame::Relay:Item==TEXT("splice_kit")?EGame::Splice:Item==TEXT("drive_motor")?EGame::Motor:EGame::None;
}
const TCHAR* S47ArrayMini::Title(EGame G)
{
 return G==EGame::Fuse?TEXT("CONTROL FUSES"):G==EGame::Relay?TEXT("COMMAND RELAYS"):G==EGame::Splice?TEXT("FEED CABLE SPLICE"):G==EGame::Motor?TEXT("DRIVE MOTOR"):G==EGame::Peak?TEXT("PEAK THE DISH"):TEXT("");
}
const TCHAR* S47ArrayMini::Keys(EGame G)
{
 return G==EGame::Peak?TEXT("MOUSE: drag the trim.  KEYS: left / right trim (tap for a hair), Esc leaves the job as it is.")
  :G==EGame::Relay?TEXT("MOUSE: click a part; wheel or R turns the relay in your hand.  KEYS: left / right choose, Space does it, Esc leaves.")
  :G==EGame::Motor?TEXT("MOUSE: click a bolt or the motor; hold the crank to turn it.  KEYS: left / right choose, Space does it (hold on the crank), Esc leaves.")
  :TEXT("MOUSE: click a part or a tool.  KEYS: left / right choose, Space does it, Esc leaves the job as it is.");
}

double S47ArrayMini::FGame::Rand(){Rng=ArmMix(Rng+0x9e3779b9u);return double(Rng&0xffffff)/double(0x1000000);}
int32 S47ArrayMini::FGame::RandInt(int32 N){return N<=1?0:FMath::Min(N-1,int32(Rand()*N));}
FLinearColor S47ArrayMini::FGame::ColourOf(int32 Wire,bool& bStripe)
{
 static const FLinearColor Base[6]={FLinearColor(.62f,.05f,.04f),FLinearColor(.62f,.05f,.04f),FLinearColor(.04f,.12f,.55f),FLinearColor(.04f,.12f,.55f),FLinearColor(.05f,.36f,.08f),FLinearColor(.72f,.55f,.04f)};
 const int32 W=FMath::Clamp(Wire,0,5);bStripe=W==1||W==3;return Base[W];
}
bool S47ArrayMini::FGame::CrossOk(const int32* Order,int32 Count)
{
 // a,b,c,d is a cross order when b is opposite a and d opposite c
 if(Count>=2&&Order[1]!=(Order[0]+2)%4)return false;
 if(Count>=4&&Order[3]!=(Order[2]+2)%4)return false;
 return true;
}
double S47ArrayMini::FGame::Signal() const{const double D=(Trim-Peak)/.11;return FMath::Exp(-D*D);}
bool S47ArrayMini::FGame::InBand() const{return FMath::Abs(Trim-Peak)<=PeakBand;}

void S47ArrayMini::FGame::Begin(EGame InGame,int32 InUnits,uint32 InSeed,bool bPart,bool bLoose,bool bInPhoto)
{
 TFunction<bool()> Keep=MoveTemp(TakePart);*this=FGame();TakePart=MoveTemp(Keep);
 bPhoto=bInPhoto;Game=InGame;Rng=ArmMix(InSeed^0x41524d31u)|1u;bNeedsPart=bPart;
 Units=Game==EGame::Fuse?FMath::Clamp(InUnits,1,4):Game==EGame::Relay?FMath::Clamp(InUnits,1,3):Game==EGame::Peak?0:1;
 switch(Game)
 {
 case EGame::Fuse:
  for(int32 N=0;N<Units;){const int32 I=RandInt(6);if(Fuse[I]==0){Fuse[I]=1;++N;}}
  Tool=1;Sel=0;
  Say(Units>1?TEXT("Six control fuses, and some are dead. Touch each with the tester: the lamp lights on a good one. Pull the dead ones by hand, push new ones in.")
   :TEXT("Six control fuses, and one is dead. Touch each with the tester: the lamp lights on a good one. Pull the dead one by hand, push a new one in."));
  break;
 case EGame::Relay:
  for(int32 I=0;I<Units;++I){Sock[I]=bLoose?1:0;SockKey[I]=uint8(RandInt(4));}
  Say(TEXT("Throw the branch breaker OFF before you touch a socket. Then unclip the burnt relay, pull it, and seat a new one with its key notch lined up."));
  break;
 case EGame::Splice:
 {
  // one base colour with its striped twin, and two more; the right side in another order
  const bool bRed=Rand()<.5;TArray<int32> Rest=bRed?TArray<int32>{2,3,4,5}:TArray<int32>{0,1,4,5};
  TArray<int32> Pick={bRed?0:2,bRed?1:3};
  for(int32 N=0;N<2;++N){const int32 I=RandInt(Rest.Num());Pick.Add(Rest[I]);Rest.RemoveAt(I);}
  for(int32 I=3;I>0;--I)Pick.Swap(I,RandInt(I+1));
  TArray<int32> Right=Pick;
  int32 Same=4;
  for(int32 Try=0;Try<16&&Same>1;++Try){for(int32 I=3;I>0;--I)Right.Swap(I,RandInt(I+1));Same=0;for(int32 I=0;I<4;++I)Same+=Right[I]==Pick[I]?1:0;}
  if(Same>1)for(int32 I=0;I<4;++I)Right[I]=Pick[(I+1)%4]; // never the same order straight across
  for(int32 I=0;I<4;++I){WireL[I]=uint8(Pick[I]);WireR[I]=uint8(Right[I]);}
  Say(S47TextCritic::T(TEXT("Twist each wire end to the one of its own color on the other side, and mind the stripes. Crimp every joint, then power on."),TEXT("Twist each wire end to the one of its own colour on the other side, and mind the stripes. Crimp every joint, then power on.")));
  break;
 }
 case EGame::Motor:
  Shaft=110.+Rand()*150.;
  Say(TEXT("Undo the four bolts in cross order: after one, the one opposite it. Then lift the seized motor out."));
  break;
 case EGame::Peak:
  Peak=Rand()<.5?.12+Rand()*.22:.66+Rand()*.22;Trim=.5;
  Say(TEXT("Drag the azimuth trim until the needle and the tone peak, then hold it in the green for two seconds."));
  break;
 default:break;
 }
}

FVector2D S47ArrayMini::FGame::TrackPoint(double T) const
{
 if(bPhoto){const double S=MeterH/ArmMeterH;return FVector2D(MeterX+FMath::Lerp(ArmSlotX0,ArmSlotX1,T)*S,MeterY+ArmSlotY*S);}
 return FVector2D(FMath::Lerp(ArmTrack0,ArmTrack1,T),380);
}
FBox2D S47ArrayMini::FGame::BoxOf(int32 Id) const
{
 if(bPhoto)
 {
  // on the photograph: its pixels through the job's view on to the canvas
  const FBox2D V=PhotoView(Game);const double K=CanvasW/(V.Max.X-V.Min.X);
  const auto Ph=[&V,K](double X0,double Y0,double X1,double Y1){return ArmBox((X0-V.Min.X)*K,(Y0-V.Min.Y)*K,(X1-V.Min.X)*K,(Y1-V.Min.Y)*K);};
  const FBox2D Breaker=Ph(1195,170,1372,385);
  switch(Game)
  {
  case EGame::Fuse:
   if(Id>=0&&Id<6)return Ph(ArmFuseX[Id]-42,142,ArmFuseX[Id]+42,368);
   if(Id==FuseTester)return ArmBox(228,322,358,478); // on the tool roll, across the bottom
   if(Id==FuseHand)return ArmBox(385,288,525,478);
   if(Id==FuseNew)return ArmBox(560,322,665,465);
   break;
  case EGame::Relay:
   if(Id==RelayBreaker)return Breaker;
   if(Id>=1&&Id<=FMath::Min(Units,2))return Ph(ArmRelayX[Id-1]-69,112,ArmRelayX[Id-1]+69,350);
   if(Id==RelayTray)return ArmBox(30,350,250,460);
   break;
  case EGame::Splice:
   if(Id>=0&&Id<4)return Ph(ArmLowerX[Id]-34,678,ArmLowerX[Id]+34,742);   // the feed's ends, up out of the gland
   if(Id>=4&&Id<8)return Ph(ArmUpperX[Id-4]-36,532,ArmUpperX[Id-4]+36,634); // the tails under the terminal strip
   if(Id>=SpliceJoint&&Id<SpliceJoint+4&&Join[Id-SpliceJoint]>=0){const double X=ArmUpperX[Join[Id-SpliceJoint]];return Ph(X-32,634,X+32,678);}
   if(Id==SplicePower)return Breaker;
   break;
  case EGame::Motor:
   if(Id>=0&&Id<4)return Ph(ArmPhotoBolts[Id].X-34,ArmPhotoBolts[Id].Y-34,ArmPhotoBolts[Id].X+34,ArmPhotoBolts[Id].Y+34);
   if(Id==MotorBody)return Ph(388,614,500,740);
   if(Id==MotorCrank)return Ph(232,684,340,792);
   break;
  case EGame::Peak:
   if(Id==PeakTrack){const FVector2D A=TrackPoint(0),B=TrackPoint(1);return ArmBox(A.X-20,A.Y-32,B.X+20,B.Y+32);}
   break;
  default:break;
  }
  return FBox2D(ForceInit);
 }
 switch(Game)
 {
 case EGame::Fuse:
  if(Id>=0&&Id<6)return ArmBox(105.+Id*118.,115,189.+Id*118.,290);
  if(Id>=FuseTester&&Id<=FuseNew){const double X=120.+(Id-FuseTester)*225.;return ArmBox(X,355,X+210,450);}
  break;
 case EGame::Relay:
  if(Id==RelayBreaker)return ArmBox(60,110,200,360);
  if(Id>=1&&Id<=Units){const double Cx=520.+(double(Id-1)-double(Units-1)*.5)*240.;return ArmBox(Cx-90,100,Cx+90,290);}
  if(Id==RelayTray)return ArmBox(430,335,650,455);
  break;
 case EGame::Splice:
  if(Id>=0&&Id<4)return ArmBox(60,ArmEndY(Id)-25,250,ArmEndY(Id)+25);
  if(Id>=4&&Id<8)return ArmBox(650,ArmEndY(Id-4)-25,840,ArmEndY(Id-4)+25);
  if(Id>=SpliceJoint&&Id<SpliceJoint+4&&Join[Id-SpliceJoint]>=0){const double Yl=ArmEndY(Id-SpliceJoint),Yr=ArmEndY(Join[Id-SpliceJoint]),Y=Yl+(Yr-Yl)*.3;return ArmBox(340,Y-22,400,Y+22);}
  if(Id==SplicePower)return ArmBox(385,405,515,465);
  break;
 case EGame::Motor:
  if(Id>=0&&Id<4)return ArmBox(ArmBolts[Id].X-32,ArmBolts[Id].Y-32,ArmBolts[Id].X+32,ArmBolts[Id].Y+32);
  if(Id==MotorBody)return ArmBox(350,140,550,340);
  if(Id==MotorCrank)return ArmBox(700,170,850,320);
  break;
 case EGame::Peak:
  if(Id==PeakTrack)return ArmBox(ArmTrack0-20,345,ArmTrack1+20,415);
  break;
 default:break;
 }
 return FBox2D(ForceInit);
}
// ---- QUICK-REPAIR-20261124: the short job (see the header) ----
namespace S47ArrayMiniLocal
{
 const TCHAR* ArmPartOf(S47ArrayMini::EGame G){using S47ArrayMini::EGame;return G==EGame::Motor?TEXT("drive_motor"):G==EGame::Fuse?TEXT("fuse"):G==EGame::Splice?TEXT("splice_kit"):TEXT("relay");}
}
int32 S47ArrayMini::FGame::ShortPhase(int32 Step) const{return S47ArrayWork::HandIndex(FMath::Clamp(Step,0,FMath::Max(1,Steps)-1),FMath::Max(1,Steps));}
TArray<int32> S47ArrayMini::FGame::ShortSpots() const
{
 TArray<int32> Out;if(Steps<=0||ShortAll())return Out;
 const int32 K=ShortPhase(StepsDone);
 switch(Game)
 {
 case EGame::Motor:if(K==1||K==2)Out.Add(MotorBody);else for(int32 I=0;I<4;++I)Out.Add(I);break;
 case EGame::Fuse:
  if(K==0||K==3)Out.Add(FuseTester);
  else if(K==1){Out.Add(FuseHand);for(int32 I=0;I<6;++I)if(Fuse[I]==1)Out.Add(I);}
  else{Out.Add(FuseNew);for(int32 I=0;I<6;++I)if(Fuse[I]==2)Out.Add(I);}
  break;
 case EGame::Relay:
  if(K==0||K==3)Out.Add(RelayBreaker);
  else{if(K==2)Out.Add(RelayTray);for(int32 I=1;I<=Units;++I)Out.Add(I);}
  break;
 case EGame::Splice:
  if(K==0)for(int32 I=0;I<4;++I)Out.Add(I);
  else if(K==1)for(int32 I=4;I<8;++I)Out.Add(I);
  else if(K==2)for(int32 I=0;I<4;++I)Out.Add(SpliceJoint+I);
  else Out.Add(SplicePower);
  break;
 default:break;
 }
 Out.RemoveAll([this](int32 Id){return !BoxOf(Id).bIsValid;});
 return Out;
}
void S47ArrayMini::FGame::ShortState(int32 Real)
{
 switch(Game)
 {
 case EGame::Motor:
  if(Real==0){Phase=0;for(int32 I=0;I<4;++I)Bolt[I]=true;BoltCount=4;}
  else if(Real==1){Phase=2;for(int32 I=0;I<4;++I){Bolt[I]=false;BoltOrder[I]=-1;}BoltCount=0;Shaft=0;}
  else if(Real==2){Phase=3;for(int32 I=0;I<4;++I)Bolt[I]=false;BoltCount=0;}
  else{Phase=3;for(int32 I=0;I<4;++I)Bolt[I]=true;BoltCount=4;}
  break;
 case EGame::Fuse:
  if(Real==0){for(int32 I=0;I<6;++I)Known[I]=Fuse[I]==1?2:1;Tool=1;LampAt=-1;}
  else if(Real==1){for(int32 I=0;I<6;++I)if(Fuse[I]==1){Fuse[I]=2;Known[I]=0;}Tool=0;}
  else if(Real==2){for(int32 I=0;I<6;++I)if(Fuse[I]==2||Fuse[I]==1){Fuse[I]=3;Known[I]=1;}Tool=2;}
  else{for(int32 I=0;I<6;++I){if(Fuse[I]!=0)Fuse[I]=3;Known[I]=1;}Tool=1;LampAt=0;Lamp=1.3;bLampLit=true;}
  break;
 case EGame::Relay:
  if(Real==0)bBreaker=false;
  else if(Real==1){for(int32 I=0;I<Units;++I)if(Sock[I]<2)Sock[I]=2;}
  else if(Real==2){for(int32 I=0;I<Units;++I)Sock[I]=4;bHand=false;}
  else{bBreaker=true;for(int32 I=0;I<Units;++I)Sock[I]=3;}
  break;
 case EGame::Splice:
  if(Real==0)PickL=-1;
  else if(Real==1){for(int32 L=0;L<4;++L)for(int32 R=0;R<4;++R)if(WireR[R]==WireL[L])Join[L]=R;}
  else if(Real==2){for(int32 L=0;L<4;++L)if(Join[L]<0)for(int32 R=0;R<4;++R)if(WireR[R]==WireL[L])Join[L]=R;for(int32 L=0;L<4;++L)Crimp[L]=true;}
  break;
 default:break;
 }
}
FString S47ArrayMini::FGame::ShortPrompt() const
{
 if(Steps<=0)return FString();
 const int32 K=ShortPhase(StepsDone);
 FString What=S47ArrayWork::HandStep(ArmPartOf(Game),StepsDone,Steps);if(!What.IsEmpty())What[0]=FChar::ToUpper(What[0]);
 static const TCHAR* const Where[4][4]={
  {TEXT("Click a bolt."),TEXT("Click the motor."),TEXT("Click the motor."),TEXT("Click a bolt.")},
  {TEXT("Click the tester."),TEXT("Click a dead fuse."),TEXT("Click the new fuses."),TEXT("Click the tester.")},
  {TEXT("Click the breaker."),TEXT("Click the relay."),TEXT("Click the relay."),TEXT("Click the breaker.")},
  {TEXT("Click a wire end on the left."),TEXT("Click the ends on the right."),TEXT("Click a joint."),TEXT("Click the power switch.")}};
 const int32 G=Game==EGame::Motor?0:Game==EGame::Fuse?1:Game==EGame::Relay?2:3;
 return Steps>1?FString::Printf(TEXT("Step %d of %d: %s. %s"),StepsDone+1,Steps,*What,Where[G][K]):FString::Printf(TEXT("%s. %s"),*What,Where[G][K]);
}
void S47ArrayMini::FGame::BeginShort(int32 InSteps,int32 Done)
{
 Steps=FMath::Clamp(InSteps,1,12);StepsDone=FMath::Clamp(Done,0,Steps);bWorking=false;WorkK=0;Lock=0;
 // the box as the steps already done left it (and, ahead of the next step, the real steps it passes over)
 const int32 Upto=ShortAll()?3:ShortPhase(StepsDone)-1;
 for(int32 K=0;K<=Upto;++K)ShortState(K);
 Say(ShortAll()?FString(TEXT("Done. The box closes up.")):ShortPrompt());
}
void S47ArrayMini::FGame::ActShort(int32 Id)
{
 if(bWorking||ShortAll()||Lock>0)return; // the hands are still at the last step
 if(!ShortSpots().Contains(Id)){Say(ShortPrompt());return;}
 const int32 K=ShortPhase(StepsDone);
 Sound(S47ArrayWork::PressSound(ArmPartOf(Game),StepsDone,Steps),.9f,float(.96+.08*Rand()));
 ++StepsDone;
 // this step's real work, and any real steps the next press passes over
 const int32 Next=ShortAll()?4:ShortPhase(StepsDone);
 for(int32 J=K;J<Next;++J)ShortState(J);
 if(Game==EGame::Relay&&K==3)Sound(TEXT("clack"),1.f);
 FEvent E;E.Kind=EEvent::Step;Events.Add(E);
 bWorking=true;WorkK=0; // (the world holds it there until the step's share of the swap time has run)
}

TArray<S47ArrayMini::FHot> S47ArrayMini::FGame::Hots() const
{
 TArray<FHot> Out;const auto Add=[&](int32 Id,bool bHold=false){const FBox2D B=BoxOf(Id);if(B.bIsValid)Out.Add({B,Id,bHold});};
 if(Steps>0){for(const int32 Id:ShortSpots())Add(Id);return Out;} // QUICK-REPAIR: only where the next step is done
 switch(Game)
 {
 case EGame::Fuse:for(int32 I=0;I<6;++I)Add(I);Add(FuseTester);Add(FuseHand);Add(FuseNew);break;
 case EGame::Relay:Add(RelayBreaker);for(int32 I=1;I<=Units;++I)Add(I);Add(RelayTray);break;
 case EGame::Splice:for(int32 I=0;I<8;++I)Add(I);for(int32 I=0;I<4;++I)Add(SpliceJoint+I);Add(SplicePower);break;
 case EGame::Motor:for(int32 I=0;I<4;++I)Add(I);Add(MotorBody);Add(MotorCrank,true);break;
 case EGame::Peak:Add(PeakTrack,true);break;
 default:break;
 }
 return Out;
}

void S47ArrayMini::FGame::Fail(bool bLoud,double LockFor,const FString& Text,const FVector2D& At)
{
 ++Fails;Lock=LockFor;Say(Text,-1);Held=-1;
 FEvent E;E.Kind=EEvent::Fail;E.bLoud=bLoud;E.Seconds=LockFor;Events.Add(E);
 if(bLoud)
 {
  Flash=1;Shake=.7;FailAt=At;
  for(int32 N=0;N<46;++N){FSpark S;const double A=Rand()*2*UE_DOUBLE_PI,V=90.+Rand()*330.;S.At=At;S.Vel=FVector2D(FMath::Cos(A)*V,FMath::Sin(A)*V-140.);S.Life=.35+Rand()*.9;Sparks.Add(S);}
 }
}
void S47ArrayMini::FGame::Finish(const FString& Text)
{
 if(bDone)return;
 bDone=true;Held=-1;Say(Text,1);FEvent E;E.Kind=EEvent::Done;Events.Add(E);
}
bool S47ArrayMini::FGame::Take()
{
 if(bNeedsPart&&TakePart&&!TakePart()){bNoPart=true;Say(TEXT("There is no more of that part in your pouch. What is fitted stays fitted; come back with the rest."),-1);Sound(TEXT("clunk"),.6f);return false;}
 ++Fitted;FEvent E;E.Kind=EEvent::Fit;Events.Add(E);return true;
}

void S47ArrayMini::FGame::ActFuse(int32 Id)
{
 if(Id>=FuseTester&&Id<=FuseNew)
 {
  Tool=Id==FuseTester?1:Id==FuseHand?0:2;Sound(TEXT("clip"),.35f,Tool==1?1.2f:.9f);
  Say(Tool==1?TEXT("The continuity tester. Touch a fuse: the lamp lights if it is whole."):Tool==0?TEXT("Bare hand. Pull only a fuse you know is dead: a good one is live."):TEXT("A new control fuse between your fingers. Push it into an empty holder."));
  return;
 }
 if(Id<0||Id>=6)return;
 const FVector2D At=BoxOf(Id).GetCenter();
 if(Tool==1)
 {
  LampAt=Id;Lamp=1.3;bLampLit=Fuse[Id]==0||Fuse[Id]==3;
  if(Fuse[Id]==2){Lamp=0;Say(TEXT("An empty holder. It wants a new fuse."));return;}
  Known[Id]=bLampLit?1:2;
  if(bLampLit){Sound(TEXT("tester"),.7f);Say(FString::Printf(TEXT("F%d: the lamp lights. That one is good."),Id+1));}
  else{Sound(TEXT("dead"),.8f);Say(FString::Printf(TEXT("F%d: the lamp stays dark. Dead. Pull it by hand."),Id+1),1);}
  return;
 }
 if(Tool==0)
 {
  if(Fuse[Id]==1){Fuse[Id]=2;Known[Id]=0;Sound(TEXT("pull"),.8f);Say(FString::Printf(TEXT("F%d is out, its wire burnt through. Push a new fuse into the holder."),Id+1),1);return;}
  if(Fuse[Id]==0){Fail(true,ArcLock,FString::Printf(TEXT("F%d was good, and live: it arcs across your fingers as it comes away. Test before you pull."),Id+1),At);return;}
  if(Fuse[Id]==3){Say(TEXT("That one is the new fuse. Leave it."));return;}
  Say(TEXT("An empty holder. It wants a new fuse."));return;
 }
 if(Fuse[Id]!=2){Sound(TEXT("clunk"),.5f);Say(TEXT("There is a fuse in that holder already. Pull the dead one first."));return;}
 if(!Take())return;
 Fuse[Id]=3;Known[Id]=1;Sound(TEXT("push"),.9f);
 if(Fitted>=Units){Sound(TEXT("clack"),1.f);Finish(TEXT("The new fuse is home and the control lamp comes up. Close the box."));}
 else Say(FString::Printf(TEXT("F%d fitted. %d more dead in the row."),Id+1,Units-Fitted),1);
}
void S47ArrayMini::FGame::ActRelay(int32 Id)
{
 if(Id==RelayBreaker)
 {
  bBreaker=!bBreaker;Sound(TEXT("breaker"),1.f,bBreaker?1.f:.92f);
  if(!bBreaker){Say(TEXT("Breaker OFF. The sockets are dead: safe to work."),1);return;}
  // a seated relay counts (and its part is spent) only now, as it pulls in: seated with the breaker off and left there, it is nothing yet
  int32 Pulled=0;
  for(int32 I=0;I<Units;++I)if(Sock[I]==4)
  {
   if(!Take()){Sock[I]=2;return;} // (no relay left in the pouch after all: the socket is empty again, Take has said so)
   Sock[I]=3;++Pulled;FEvent E;E.Kind=EEvent::Sound;E.Name=TEXT("clack");E.Gain=1.1f;E.Rate=1.f-.06f*I;Events.Add(E);
  }
  bool bAll=true;for(int32 I=0;I<Units;++I)bAll&=Sock[I]==3;
  if(bAll)Finish(TEXT("Breaker ON. The relays pull in with a clack. Close the box."));
  else if(Pulled>0)Say(TEXT("Breaker ON: that relay pulls in with a clack. The other socket still wants one, and it is live again: breaker OFF before you touch it."),1);
  else Say(TEXT("Breaker ON, and the branch stays dead: the relay is not in. Mind your fingers, the sockets are live again."),-1);
  return;
 }
 if(Id==RelayTray)
 {
  if(!bHand){bHand=true;HandRot=RandInt(4);Sound(TEXT("clip"),.4f);Say(TEXT("A new drive relay in your hand. Turn it (click it, R or the wheel) until its key notch faces the socket's."));}
  else{HandRot=(HandRot+1)%4;Sound(TEXT("crank"),.5f,1.3f);}
  return;
 }
 if(Id<1||Id>Units)return;
 const int32 S=Id-1;const FVector2D At=BoxOf(Id).GetCenter();
 if(Sock[S]>=3){Say(Sock[S]==3?TEXT("That relay is new and seated."):TEXT("That relay is new and seated. It pulls in when the breaker goes ON."));return;}
 if(bBreaker){Fail(true,ArcLock,TEXT("The socket is live! An arc jumps to the clip and the jolt throws your hand back. Breaker OFF first."),At);return;}
 if(Sock[S]==0){Sock[S]=1;Sound(TEXT("clip"),.8f);Say(TEXT("The retaining clip springs back. Pull the burnt relay out."));return;}
 if(Sock[S]==1){Sock[S]=2;Sound(TEXT("pull"),.9f);Say(TEXT("Out it comes, its case scorched brown. Take a new relay."),1);return;}
 if(!bHand){Say(TEXT("An empty socket. Take a new relay from the tray."));return;}
 if(HandRot!=int32(SockKey[S])){++Fails;Lock=ClunkLock*.5;Sound(TEXT("clunk"),.8f);Say(TEXT("It will not seat: the key notch is off. Turn the relay until the notch faces the socket's key."),-1);FEvent E;E.Kind=EEvent::Fail;E.Seconds=ClunkLock*.5;Events.Add(E);return;}
 Sock[S]=4;bHand=false;Sound(TEXT("push"),1.f);Sound(TEXT("clip"),.6f,1.1f);
 bool bAll=true;for(int32 I=0;I<Units;++I)bAll&=Sock[I]>=3;
 Say(bAll?TEXT("Seated and clipped. Throw the breaker ON."):TEXT("Seated and clipped. The other socket next."),1);
}
void S47ArrayMini::FGame::ActSplice(int32 Id)
{
 if(Id>=0&&Id<4)
 {
  if(Crimp[Id]){Say(TEXT("That joint is crimped. Only the power will tell if it is right."));return;}
  if(Join[Id]>=0){Join[Id]=-1;PickL=Id;Sound(TEXT("twist"),.5f,.85f);Say(TEXT("Untwisted. Choose the end it belongs to."));return;}
  PickL=Id;Sound(TEXT("clip"),.3f);Say(S47TextCritic::T(TEXT("That end is in your hand. Now the end of the same color on the other side."),TEXT("That end is in your hand. Now the end of the same colour on the other side.")));return;
 }
 if(Id>=4&&Id<8)
 {
  const int32 R=Id-4;
  for(int32 I=0;I<4;++I)if(Join[I]==R)
  {
   if(Crimp[I]){Say(TEXT("That joint is crimped. Only the power will tell if it is right."));return;}
   Join[I]=-1;Sound(TEXT("twist"),.5f,.85f);Say(TEXT("Untwisted."));if(PickL<0)return;
  }
  if(PickL<0){Say(TEXT("Take a wire end on the left first."));return;}
  Join[PickL]=R;PickL=-1;Sound(TEXT("twist"),.8f);Say(TEXT("Twisted together. Crimp the joint (click it) when you are sure of the colours."));return;
 }
 if(Id>=SpliceJoint&&Id<SpliceJoint+4)
 {
  const int32 L=Id-SpliceJoint;if(Join[L]<0)return;
  if(Crimp[L]){Say(TEXT("That joint is crimped already."));return;}
  Crimp[L]=true;Sound(TEXT("crimp"),.9f);
  int32 Left=0;for(int32 I=0;I<4;++I)Left+=Crimp[I]?0:1;
  Say(Left?FString::Printf(TEXT("Crimped. %d to go."),Left):FString(TEXT("All four crimped. Power on and see.")),1);return;
 }
 if(Id!=SplicePower)return;
 for(int32 I=0;I<4;++I)if(!Crimp[I]){Sound(TEXT("clunk"),.5f);Say(TEXT("Not yet: every joint twisted and crimped first."));return;}
 Sound(TEXT("breaker"),1.f);
 int32 Wrong=0;for(int32 I=0;I<4;++I)if(WireR[Join[I]]!=WireL[I])++Wrong;
 if(Wrong==0)
 {
  if(!Take())return;
  Sound(TEXT("clack"),1.f);Finish(TEXT("Power on: the feed holds and the dish answers the right way. Tape the splice and close the box."));return;
 }
 FVector2D At=BoxOf(SplicePower).GetCenter();for(int32 I=0;I<4;++I)if(WireR[Join[I]]!=WireL[I]){At=BoxOf(SpliceJoint+I).GetCenter();break;}
 for(int32 I=0;I<4;++I)if(WireR[Join[I]]!=WireL[I]){Join[I]=-1;Crimp[I]=false;}
 Fail(true,SpliceLock,FString::Printf(TEXT("Power on: sparks pour off the splice and the dish judders the wrong way. %d wrong; cut out. Look at the stripes and join them again."),Wrong),At);
 FEvent E;E.Kind=EEvent::Judder;Events.Add(E);Judder=1.4;
}
void S47ArrayMini::FGame::ActMotor(int32 Id)
{
 if(Id>=0&&Id<4)
 {
  if(Phase!=0&&Phase!=3){Say(Phase==1?TEXT("The bolts are out. Lift the seized motor off its studs."):TEXT("Seat the new motor before the bolts."));return;}
  if(Bolt[Id]){Say(Phase==0?TEXT("That bolt is out already."):TEXT("That bolt is tight already."));return;}
  BoltOrder[BoltCount++]=Id;Bolt[Id]=true;
  if(!CrossOk(BoltOrder,BoltCount))
  {
   for(int32 I=0;I<4;++I){Bolt[I]=false;BoltOrder[I]=-1;}BoltCount=0;Bind=1;
   Sound(TEXT("bind"),1.f);
   Fail(false,BindLock,Phase==0?TEXT("Wrong order: the motor cocks on its studs and binds. The bolts go back in. Cross order: after one, the one opposite it.")
    :TEXT("Wrong order: the flange pulls down crooked and binds. Back them off. Cross order: after one, the one opposite it."),BoxOf(Id).GetCenter());
   return;
  }
  Sound(TEXT("ratchet"),.9f,Phase==0?1.f:1.12f);
  if(BoltCount<4){Say(BoltCount==1?TEXT("One. Now the one opposite it."):BoltCount==2?TEXT("Two. Either of the last pair."):TEXT("Three. The last one."));return;}
  if(Phase==0){Phase=1;for(int32 I=0;I<4;++I){Bolt[I]=false;BoltOrder[I]=-1;}BoltCount=0;Say(TEXT("All four out. Lift the seized motor off its studs (click it)."),1);return;}
  if(!Take()){for(int32 I=0;I<4;++I){Bolt[I]=false;BoltOrder[I]=-1;}BoltCount=0;return;} // the motor counts as fitted when it is bolted down, not before
  Sound(TEXT("clack"),1.f);Finish(TEXT("Bolted down square. The drive turns free under your hand. Close the box."));return;
 }
 if(Id==MotorBody)
 {
  if(Phase==0){Say(TEXT("It is bolted down. The four bolts first, in cross order."));return;}
  if(Phase==1){Phase=2;Sound(TEXT("heave"),1.f);Say(TEXT("The old motor is out. Turn the hand crank until the shaft key stands at the slot, then set the new motor on (click it)."),1);return;}
  if(Phase==3){Say(TEXT("It is seated. Bolt it down in cross order."));return;}
  const double Off=FMath::Min(Shaft,360.-Shaft);
  if(Off>KeyWindow){++Fails;Lock=ClunkLock;Sound(TEXT("clunk"),1.f);Say(TEXT("It will not go down: the key rides up on the shaft. Crank until the key stands at the slot."),-1);FEvent E;E.Kind=EEvent::Fail;E.Seconds=ClunkLock;Events.Add(E);return;}
  Phase=3;Sound(TEXT("push"),1.f,.8f);Say(TEXT("The key slides home and the motor sits down on its studs. Bolt it down in cross order."),1);return;
 }
 if(Id==MotorCrank&&Phase!=2)Say(Phase<2?TEXT("The crank turns the shaft once the old motor is out."):TEXT("Leave the crank: the key is home."));
}
void S47ArrayMini::FGame::Act(int32 Id)
{
 if(Steps>0){ActShort(Id);return;}
 switch(Game)
 {
 case EGame::Fuse:ActFuse(Id);break;
 case EGame::Relay:ActRelay(Id);break;
 case EGame::Splice:ActSplice(Id);break;
 case EGame::Motor:ActMotor(Id);break;
 default:break;
 }
}
void S47ArrayMini::FGame::TrimTo(double X){const double X0=TrackPoint(0).X,X1=TrackPoint(1).X;Trim=FMath::Clamp((X-X0)/(X1-X0),0.,1.);}

void S47ArrayMini::FGame::Down(const FVector2D& P)
{
 if(bDone||Game==EGame::None)return;
 const TArray<FHot> All=Hots();int32 Hit=-1;
 // of the spots under the point, the one whose middle is nearest (two splice joints can lie over each other)
 double Near=1e9;for(int32 I=0;I<All.Num();++I)if(All[I].Box.IsInside(P)){const double Ds=FVector2D::DistSquared(All[I].Box.GetCenter(),P);if(Ds<Near){Near=Ds;Hit=I;}}
 if(Hit<0)return;
 Sel=Hit;
 if(Lock>0)return;
 const FHot& H=All[Hit];
 if(H.bHold)
 {
  Held=H.Id;
  if(Game==EGame::Peak)TrimTo(P.X);
  else if(Game==EGame::Motor&&Phase==2){Shaft=FMath::Fmod(Shaft+CrankTap,360.);Sound(TEXT("crank"),.6f);}
  else Act(H.Id);
  return;
 }
 Act(H.Id);
}
void S47ArrayMini::FGame::Move(const FVector2D& P)
{
 Hover=-1;for(const FHot& H:Hots())if(H.Box.IsInside(P))Hover=H.Id;
 if(Game==EGame::Peak&&Held==PeakTrack&&!bDone)TrimTo(P.X);
}
void S47ArrayMini::FGame::Up(){Held=-1;}
void S47ArrayMini::FGame::Key(EKey K,bool bDown)
{
 if(bDone||Game==EGame::None)return;
 if(Game==EGame::Peak)
 {
  if(K==EKey::Left||K==EKey::Right){const int32 Dir=K==EKey::Left?-1:1;if(bDown){Nudge=Dir;Trim=FMath::Clamp(Trim+Dir*.004,0.,1.);}else if(Nudge==Dir)Nudge=0;}
  return;
 }
 const TArray<FHot> All=Hots();if(All.IsEmpty())return;
 Sel=FMath::Clamp(Sel,0,All.Num()-1);
 if(K==EKey::Left||K==EKey::Right){if(bDown){Sel=(Sel+(K==EKey::Left?All.Num()-1:1))%All.Num();Hover=All[Sel].Id;}return;}
 if(K==EKey::Turn){if(bDown&&Game==EGame::Relay&&bHand&&Lock<=0){HandRot=(HandRot+1)%4;Sound(TEXT("crank"),.5f,1.3f);}return;}
 if(K==EKey::Act){if(bDown)Down(All[Sel].Box.GetCenter());else Up();}
}
void S47ArrayMini::FGame::Tick(double Dt)
{
 const double D=FMath::Clamp(Dt,0.,.1);
 Age+=D;Lock=FMath::Max(0.,Lock-D);Flash=FMath::Max(0.,Flash-D*1.6);Shake=FMath::Max(0.,Shake-D);Lamp=FMath::Max(0.,Lamp-D);Judder=FMath::Max(0.,Judder-D);Bind=FMath::Max(0.,Bind-D*.7);
 for(int32 I=Sparks.Num()-1;I>=0;--I){FSpark& S=Sparks[I];S.Life-=D;S.Vel.Y+=620.*D;S.At+=S.Vel*D;if(S.Life<=0)Sparks.RemoveAtSwap(I);}
 if(bDone){DoneFor+=D;return;}
 if(Steps>0)
 {
  // QUICK-REPAIR: what the hands are doing, and how far, or the next step
  if(bWorking){FString What=S47ArrayWork::HandStep(ArmPartOf(Game),FMath::Max(0,StepsDone-1),Steps);if(!What.IsEmpty())What[0]=FChar::ToUpper(What[0]);Say(FString::Printf(TEXT("%s... %d%%"),*What,FMath::Clamp(FMath::FloorToInt32(100*WorkK),0,99)));}
  else Say(ShortAll()?FString(TEXT("Done. The box closes up.")):ShortPrompt(),ShortAll()?1:0);
  return;
 }
 if(Game==EGame::Motor&&Phase==2&&Held==MotorCrank&&Lock<=0)
 {
  const double Was=Shaft;Shaft=FMath::Fmod(Shaft+CrankRate*D,360.);
  if(int32(Was/30.)!=int32(Shaft/30.))Sound(TEXT("crank"),.6f);
 }
 if(Game==EGame::Peak)
 {
  if(Nudge!=0)Trim=FMath::Clamp(Trim+Nudge*.16*D,0.,1.);
  Wobble=.012*FMath::Sin(Age*23.)+.008*FMath::Sin(Age*7.3+1.);
  HoldFor=InBand()?HoldFor+D:0;
  ToneIn-=D;
  if(ToneIn<=0){FEvent E;E.Kind=EEvent::Tone;E.Rate=float(Signal());Events.Add(E);ToneIn=FMath::Lerp(.42,.09,Signal());}
  if(HoldFor>=PeakHold){Sound(TEXT("lock"),1.f);Finish(TEXT("Peaked and locked. The branch is on the sky again."));}
 }
}

void S47ArrayMini::FGame::Press(int32 Id){const FBox2D B=BoxOf(Id);if(B.bIsValid){Down(B.GetCenter());Up();}}
bool S47ArrayMini::FGame::Auto()
{
 if(Steps>0){if(bWorking||ShortAll()||Lock>0)return !ShortAll();const TArray<int32> S=ShortSpots();if(S.IsEmpty())return false;Press(S[0]);return true;} // QUICK-REPAIR
 if(bDone||Game==EGame::None||bNoPart)return false;
 if(Lock>0)return true;
 switch(Game)
 {
 case EGame::Fuse:
  for(int32 I=0;I<6;++I)if(Fuse[I]==2){if(Tool!=2)Press(FuseNew);else Press(I);return true;}
  for(int32 I=0;I<6;++I)if(Fuse[I]==1){if(Tool!=0)Press(FuseHand);else Press(I);return true;}
  return false;
 case EGame::Relay:
 {
  bool bAll=true;for(int32 I=0;I<Units;++I)bAll&=Sock[I]>=3;
  if(bAll){if(!bBreaker)Press(RelayBreaker);return true;}
  if(bBreaker){Press(RelayBreaker);return true;}
  for(int32 I=0;I<Units;++I)if(Sock[I]<3)
  {
   if(Sock[I]<2)Press(1+I);
   else if(!bHand)Press(RelayTray);
   else if(HandRot!=int32(SockKey[I])){Key(EKey::Turn,true);Key(EKey::Turn,false);}
   else Press(1+I);
   return true;
  }
  return true;
 }
 case EGame::Splice:
  for(int32 I=0;I<4;++I)
  {
   if(Join[I]>=0&&!Crimp[I]&&WireR[Join[I]]!=WireL[I]){Press(I);return true;} // a wrong twist, not crimped yet: undone
   if(Join[I]<0)
   {
    if(PickL!=I){Press(I);return true;}
    for(int32 R=0;R<4;++R)if(WireR[R]==WireL[I]){Press(4+R);return true;}
   }
   if(Join[I]>=0&&!Crimp[I]){Press(SpliceJoint+I);return true;}
  }
  Press(SplicePower);return true;
 case EGame::Motor:
  if(Phase==0||Phase==3)
  {
   int32 Next=0;
   if(BoltCount==1||BoltCount==3)Next=(BoltOrder[BoltCount-1]+2)%4;
   else for(int32 I=0;I<4;++I)if(!Bolt[I]){Next=I;break;}
   Press(Next);return true;
  }
  if(Phase==1){Press(MotorBody);return true;}
  {
   const double Off=FMath::Min(Shaft,360.-Shaft),Ahead=FMath::Fmod(360.-Shaft,360.);
   if(Off<=KeyWindow*.6){if(Held>=0)Up();else Press(MotorBody);return true;}
   if(Ahead>50.){if(Held!=MotorCrank)Down(BoxOf(MotorCrank).GetCenter());return true;}
   if(Held>=0){Up();return true;}
   Press(MotorCrank);return true;
  }
 case EGame::Peak:
  if(!InBand()){Down(TrackPoint(Peak));Up();}
  return true;
 default:return false;
 }
}

// ---- the sounds ----
const TArray<const TCHAR*>& S47ArrayMini::SoundNames()
{
 static const TArray<const TCHAR*> Names={TEXT("tester"),TEXT("dead"),TEXT("pull"),TEXT("push"),TEXT("breaker"),TEXT("clack"),TEXT("clip"),TEXT("clunk"),TEXT("twist"),TEXT("crimp"),TEXT("ratchet"),TEXT("bind"),TEXT("crank"),TEXT("heave"),TEXT("lock")};
 return Names;
}
TArray<float> S47ArrayMini::Make(const FString& Name,float Hz)
{
 TArray<float> S;if(!(Hz>1000)||!SoundNames().ContainsByPredicate([&Name](const TCHAR* N){return Name==N;}))return S;
 FRandomStream R(0x41524du+GetTypeHash(Name));
 const auto Alloc=[&S,Hz](double Seconds){S.SetNumZeroed(int32(Hz*Seconds));};
 // a struck thing: a sine at F dying over Decay seconds, from At
 const auto Ping=[&S,Hz](double At,double F,double Decay,double Amp)
 {
  const int32 From=int32(At*Hz);
  for(int32 I=0;From+I<S.Num()&&I<int32(Decay*7*Hz);++I){const double T=I/double(Hz);S[From+I]+=float(FMath::Sin(2*UE_DOUBLE_PI*F*T)*FMath::Exp(-T/Decay)*Amp);}
 };
 // a click or scrape: noise dying over Decay seconds, bright (bHi: only its top) or dull (a one-pole low-pass at Cut)
 const auto Hiss=[&S,Hz,&R](double At,double Decay,double Amp,double Cut,bool bHi)
 {
  const int32 From=int32(At*Hz);double Low=0;const double K=1.-FMath::Exp(-2*UE_DOUBLE_PI*Cut/Hz);
  for(int32 I=0;From+I<S.Num()&&I<int32(Decay*7*Hz);++I){const double T=I/double(Hz),X=R.FRandRange(-1.f,1.f);Low+=K*(X-Low);S[From+I]+=float((bHi?X-Low:Low)*FMath::Exp(-T/Decay)*Amp);}
 };
 float To=.7f;
 if(Name==TEXT("tester"))
 {
  // the continuity tester's buzzer: a small reed at 410 Hz, rasping, .34 s
  Alloc(.36);
  for(int32 I=0;I<S.Num();++I){const double T=I/double(Hz);double V=0;for(int32 K=1;K<=9;K+=2)V+=FMath::Sin(2*UE_DOUBLE_PI*410*K*T+.3*K)/K;V*=1.+.25*FMath::Sin(2*UE_DOUBLE_PI*61*T);S[I]=float(V*FMath::Min(1.,T/.006)*FMath::Min(1.,(.34-T)/.02));if(T>.34)S[I]=0;}
  To=.45f;
 }
 else if(Name==TEXT("dead")){Alloc(.12);Hiss(0,.004,.8,1800,false);Ping(0,190,.02,.5);To=.4f;}
 else if(Name==TEXT("pull")){Alloc(.24);Hiss(0,.035,.5,2400,true);Ping(.07,2300,.012,.6);Hiss(.07,.006,1.,3000,true);Ping(.075,330,.03,.5);To=.6f;}
 else if(Name==TEXT("push")){Alloc(.2);Ping(0,210,.03,.9);Hiss(0,.008,.7,1500,false);Hiss(.045,.004,.9,4000,true);Ping(.045,2900,.008,.4);To=.65f;}
 else if(Name==TEXT("breaker")){Alloc(.4);Ping(0,84,.06,1.);Ping(0,168,.035,.6);Hiss(0,.006,1.,5000,true);Hiss(.012,.02,.5,900,false);Ping(.02,1240,.05,.22);Ping(.02,1790,.035,.14);To=.85f;}
 else if(Name==TEXT("clack")){Alloc(.3);Hiss(0,.003,1.,6000,true);Ping(0,140,.035,.9);Ping(.002,3100,.01,.5);Hiss(.018,.004,.6,5000,true);Ping(.02,640,.04,.25);To=.8f;}
 else if(Name==TEXT("clip")){Alloc(.14);Hiss(0,.002,.8,6000,true);Ping(0,3400,.016,.7);Ping(0,5100,.01,.4);To=.45f;}
 else if(Name==TEXT("clunk")){Alloc(.26);Ping(0,150,.04,1.);Ping(0,96,.05,.7);Hiss(0,.012,.6,700,false);To=.7f;}
 else if(Name==TEXT("twist"))
 {
  Alloc(.34);
  for(int32 N=0;N<7;++N)Hiss(.02+N*.04+R.FRandRange(0.f,.012f),.006,R.FRandRange(.3f,.8f),2600,true);
  To=.35f;
 }
 else if(Name==TEXT("crimp")){Alloc(.3);Hiss(0,.03,.35,1400,false);Ping(.1,2500,.01,.8);Hiss(.1,.004,1.,5000,true);Ping(.104,420,.03,.6);To=.6f;}
 else if(Name==TEXT("ratchet"))
 {
  Alloc(.42);
  for(int32 N=0;N<6;++N){const double At=N*.055+(N>=3?.03:0.);Hiss(At,.003,.9,5000,true);Ping(At,2100+N*40,.008,.5);}
  Ping(.36,260,.03,.5);To=.6f;
 }
 else if(Name==TEXT("bind"))
 {
  // steel creaking as the flange cocks: a low stick-slip groan sliding down, then the knock
  Alloc(.75);double Ph=0;
  for(int32 I=0;I<S.Num();++I){const double T=I/double(Hz),F=FMath::Lerp(230.,150.,FMath::Min(1.,T/.5))*(1.+.04*FMath::Sin(T*90.));Ph+=F/Hz;const double Saw=2*(Ph-FMath::FloorToDouble(Ph))-1;const double Grit=FMath::Max(0.,FMath::Sin(2*UE_DOUBLE_PI*31*T));S[I]=float(Saw*Grit*FMath::Min(1.,T/.03)*FMath::Max(0.,1.-T/.55)*.6);}
  Ping(.55,120,.05,1.);Hiss(.55,.01,.7,900,false);To=.75f;
 }
 else if(Name==TEXT("crank")){Alloc(.07);Hiss(0,.002,.8,4500,true);Ping(0,1500,.006,.5);To=.4f;}
 else if(Name==TEXT("heave")){Alloc(.6);Hiss(0,.09,.5,500,false);Ping(.02,70,.09,.9);Ping(.3,110,.05,.7);Hiss(.3,.02,.6,1200,false);To=.7f;}
 else if(Name==TEXT("lock"))
 {
  Alloc(.6);
  const auto Bell=[&S,Hz](double At,double F){const int32 From=int32(At*Hz);for(int32 I=0;From+I<S.Num()&&I<int32(.3*Hz);++I){const double T=I/double(Hz);S[From+I]+=float((FMath::Sin(2*UE_DOUBLE_PI*F*T)+.3*FMath::Sin(4*UE_DOUBLE_PI*F*T))*FMath::Min(1.,T/.005)*FMath::Exp(-T/.11));}};
  Bell(0,880);Bell(.17,1320);To=.5f;
 }
 ArmNormalise(S,To);
 return S;
}
FString S47ArrayMini::Synth(US47Audio* A,const TCHAR* Name)
{
 const FString Key=FString(TEXT("arm:"))+Name;
 if(!A||!A->Ctx.IsValid()||A->Buf.Contains(Key))return Key;
 const float Hz=A->Ctx->SampleRate;const TArray<float> S=Make(Name,Hz);
 if(S.IsEmpty())return Key;
 TSharedRef<FS47AudioBuffer> B=A->Ctx->CreateBuffer(1,S.Num(),Hz);
 FMemory::Memcpy(B->GetChannelData(0),S.GetData(),S.Num()*sizeof(float));
 A->Buf.Add(Key,B);
 return Key;
}

bool S47ArrayMini::SelfTest(TArray<FString>& Lines)
{
 bool Good=true;auto C=[&](bool Ok,const FString& Text){Lines.Add(FString(Ok?TEXT("PASS "):TEXT("FAIL "))+TEXT("array mini: ")+Text);Good&=Ok;};
 const auto Count=[](const FGame& G,EEvent K){int32 N=0;for(const FEvent& E:G.Events)N+=E.Kind==K?1:0;return N;};
 const auto Loud=[](const FGame& G){for(const FEvent& E:G.Events)if(E.Kind==EEvent::Fail&&E.bLoud)return true;return false;};
 // solved by Auto through Down/Up/Key, the clock stepped as the widget steps it; the seconds it took
 const auto Solve=[](FGame& G,double Step=.1){double T=0;for(;T<120&&!G.Done();T+=Step){if(G.Lock<=0)G.Auto();G.Tick(Step);}return T;};
 C(GameFor(TEXT("fuse"))==EGame::Fuse&&GameFor(TEXT("relay"))==EGame::Relay&&GameFor(TEXT("splice_kit"))==EGame::Splice&&GameFor(TEXT("drive_motor"))==EGame::Motor&&GameFor(TEXT("fuel"))==EGame::None,
  TEXT("each part has its job: fuse, relay, splice, drive motor"));
 {
  // FUSE: the tester tells, a dead one pulled and replaced finishes, a good one pulled arcs and costs four seconds
  int32 Pouch=2;FGame G;G.TakePart=[&Pouch]{if(Pouch<=0)return false;--Pouch;return true;};G.Begin(EGame::Fuse,2,11);
  int32 Dead=0,GoodAt=-1,DeadAt=-1;for(int32 I=0;I<6;++I){Dead+=G.Fuse[I]==1?1:0;if(G.Fuse[I]==0&&GoodAt<0)GoodAt=I;if(G.Fuse[I]==1&&DeadAt<0)DeadAt=I;}
  G.Down(G.BoxOf(GoodAt).GetCenter());G.Up();const bool bLit=G.bLampLit&&G.Lamp>0;
  G.Down(G.BoxOf(DeadAt).GetCenter());G.Up();const bool bDark=!G.bLampLit&&G.LampAt==DeadAt&&G.Known[GoodAt]==1&&G.Known[DeadAt]==2;
  G.Down(G.BoxOf(FuseHand).GetCenter());G.Up();G.Events.Reset();
  G.Down(G.BoxOf(GoodAt).GetCenter());G.Up();
  const bool bArc=G.Fails==1&&Loud(G)&&FMath::IsNearlyEqual(G.Lock,ArcLock)&&G.Fuse[GoodAt]==0&&G.Flash>0&&G.Sparks.Num()>20;
  G.Down(G.BoxOf(DeadAt).GetCenter());G.Up();const bool bHeld=G.Fuse[DeadAt]==1; // nothing while the hand is still stinging
  const double Took=Solve(G);
  C(Dead==2&&bLit&&bDark&&bArc&&bHeld&&G.Done()&&G.Fitted==2&&Pouch==0&&Count(G,EEvent::Fit)==2&&Count(G,EEvent::Done)==1,
   FString::Printf(TEXT("FUSE: the tester lights on a good fuse and stays dark on a dead one; a good one pulled arcs (%.0f s lost, nothing else moves); two dead ones replaced finish it and spend two fuses (%.0f s by the solver)"),ArcLock,Took));
  FGame Short;int32 One=1;Short.TakePart=[&One]{if(One<=0)return false;--One;return true;};Short.Begin(EGame::Fuse,2,12);Solve(Short);
  C(!Short.Done()&&Short.Fitted==1&&Short.bNoPart&&One==0,TEXT("FUSE: with one fuse in the pouch for two dead ones, one goes in and the job waits (nothing is given)"));
 }
 {
  // RELAY: a live socket arcs; the notch must match; the breaker back on finishes
  int32 Pouch=2;FGame G;G.TakePart=[&Pouch]{if(Pouch<=0)return false;--Pouch;return true;};G.Begin(EGame::Relay,2,21);
  G.Down(G.BoxOf(1).GetCenter());G.Up();const bool bArc=G.Fails==1&&Loud(G)&&G.Sock[0]==0&&G.Lock>3.9;
  for(int32 I=0;I<50;++I)G.Tick(.1);
  G.Down(G.BoxOf(RelayBreaker).GetCenter());G.Up();G.Down(G.BoxOf(1).GetCenter());G.Up();G.Down(G.BoxOf(1).GetCenter());G.Up();
  const bool bOut=!G.bBreaker&&G.Sock[0]==2;
  G.Down(G.BoxOf(RelayTray).GetCenter());G.Up();G.HandRot=(G.SockKey[0]+1)%4;const int32 Before=G.Fails;
  G.Down(G.BoxOf(1).GetCenter());G.Up();const bool bOff=G.Fails==Before+1&&G.Sock[0]==2&&G.bHand&&Pouch==2;
  for(int32 I=0;I<10;++I)G.Tick(.1);
  G.Down(G.BoxOf(RelayBreaker).GetCenter());G.Up();const bool bDeadOn=G.bBreaker&&!G.Done(); // on with a socket empty: nothing
  // one seated with the breaker off: not counted, not spent; the breaker on counts that one and the job goes on
  G.Down(G.BoxOf(RelayBreaker).GetCenter());G.Up();G.HandRot=G.SockKey[0];G.Down(G.BoxOf(1).GetCenter());G.Up();
  const bool bWaits=!G.bBreaker&&G.Sock[0]==4&&G.Fitted==0&&Pouch==2&&Count(G,EEvent::Fit)==0;
  G.Down(G.BoxOf(RelayBreaker).GetCenter());G.Up();
  const bool bCounts=G.bBreaker&&G.Sock[0]==3&&G.Fitted==1&&Pouch==1&&!G.Done();
  const double Took=Solve(G);
  C(bArc&&bOut&&bOff&&bDeadOn&&G.Done()&&G.bBreaker&&G.Fitted==2&&Pouch==0,FString::Printf(TEXT("RELAY: a live socket arcs, the breaker off makes it safe, a relay with its notch off will not seat, and both seated with the breaker back on finish it (%.0f s by the solver)"),Took));
  C(bWaits&&bCounts,TEXT("RELAY: a relay seated with the breaker off is not counted and not spent; it counts as it pulls in, breaker ON"));
  FGame Dry;Dry.TakePart=[]{return false;};Dry.Begin(EGame::Relay,1,23);Solve(Dry);
  C(!Dry.Done()&&Dry.Fitted==0&&Dry.bNoPart&&Dry.Sock[0]==2,TEXT("RELAY: with no relay in the pouch nothing is counted at the breaker and the socket is empty again"));
  FGame L;L.Begin(EGame::Relay,1,22,true,true);C(L.Sock[0]==1&&L.Units==1,TEXT("RELAY: a relay pulled by a hand hangs unclipped already"));
 }
 {
  // SPLICE: a wrong pair shows at power-on and is cut out; right pairs finish; power needs every joint crimped
  int32 Pouch=1;FGame G;G.TakePart=[&Pouch]{if(Pouch<=0)return false;--Pouch;return true;};G.Begin(EGame::Splice,1,31);
  bool bPerm=true,bTwin=false;for(int32 I=0;I<4;++I){bool bHas=false;for(int32 J=0;J<4;++J){bHas|=G.WireR[J]==G.WireL[I];bTwin|=(G.WireL[I]^1)==G.WireL[J]&&(G.WireL[I]/2)<2&&I!=J;}bPerm&=bHas;}
  G.Down(G.BoxOf(SplicePower).GetCenter());G.Up();const bool bNotYet=!G.Done()&&G.Fails==0;
  // every left end to the right end straight across, crimped: at least two are wrong by construction
  for(int32 I=0;I<4;++I){G.Down(G.BoxOf(I).GetCenter());G.Up();G.Down(G.BoxOf(4+I).GetCenter());G.Up();G.Down(G.BoxOf(SpliceJoint+I).GetCenter());G.Up();}
  int32 Wrong=0;for(int32 I=0;I<4;++I)Wrong+=G.WireR[I]!=G.WireL[I]?1:0;
  G.Down(G.BoxOf(SplicePower).GetCenter());G.Up();
  int32 Open=0;for(int32 I=0;I<4;++I)Open+=G.Join[I]<0?1:0;
  const bool bSparks=Wrong>=2&&G.Fails==1&&Loud(G)&&Count(G,EEvent::Judder)==1&&Open==Wrong&&Pouch==1&&!G.Done()&&FMath::IsNearlyEqual(G.Lock,SpliceLock);
  const double Took=Solve(G);
  C(bPerm&&bTwin&&bNotYet&&bSparks&&G.Done()&&Pouch==0,FString::Printf(TEXT("SPLICE: four colours with a striped twin; power waits for four crimped joints; %d wrong pairs spark, judder the dish and are cut out, the splice kit unspent; joined by colour it holds (%.0f s by the solver)"),Wrong,Took));
  FGame Cut;int32 Asked=0;Cut.TakePart=[&Asked]{++Asked;return false;};Cut.Begin(EGame::Splice,1,32,false);Solve(Cut);
  C(Cut.Done()&&Asked==0,TEXT("SPLICE: a cut feed twisted back takes no part"));
 }
 {
  // MOTOR: the cross order; the wrong order binds and the bolts go back; the key must stand at the slot
  const int32 A[4]={0,2,1,3},B[4]={0,1,-1,-1},D[4]={3,1,0,2},E[4]={1,3,2,3};
  C(FGame::CrossOk(A,4)&&!FGame::CrossOk(B,2)&&FGame::CrossOk(D,4)&&FGame::CrossOk(A,1)&&!FGame::CrossOk(E,4),TEXT("MOTOR: cross order is the bolt opposite next (0-2-1-3 and 3-1-0-2 are; 0-1 is not)"));
  int32 Pouch=1;FGame G;G.TakePart=[&Pouch]{if(Pouch<=0)return false;--Pouch;return true;};G.Begin(EGame::Motor,1,41);
  G.Down(G.BoxOf(0).GetCenter());G.Up();G.Down(G.BoxOf(1).GetCenter());G.Up();
  const bool bBind=G.Fails==1&&!Loud(G)&&G.BoltCount==0&&!G.Bolt[0]&&FMath::IsNearlyEqual(G.Lock,BindLock)&&G.Phase==0;
  for(int32 I=0;I<25;++I)G.Tick(.1);
  for(const int32 I:{0,2,1,3}){G.Down(G.BoxOf(I).GetCenter());G.Up();}
  G.Down(G.BoxOf(MotorBody).GetCenter());G.Up();const bool bOut=G.Phase==2;
  const int32 Before=G.Fails;G.Down(G.BoxOf(MotorBody).GetCenter());G.Up();const bool bRides=G.Fails==Before+1&&G.Phase==2&&Pouch==1;
  const double Was=G.Shaft;for(int32 I=0;I<15;++I)G.Tick(.1);G.Down(G.BoxOf(MotorCrank).GetCenter());for(int32 I=0;I<4;++I)G.Tick(.1);G.Up();
  const bool bTurns=G.Shaft>Was+50&&G.Held<0;
  const double Took=Solve(G,1./30.);
  C(bBind&&bOut&&bRides&&bTurns&&G.Done()&&Pouch==0&&G.Phase==3,FString::Printf(TEXT("MOTOR: the wrong order binds and the bolts go back (%.0f s); the motor will not seat until the crank has the key at the slot; seated and bolted in cross order it is done (%.0f s by the solver)"),BindLock,Took));
 }
 {
  // PEAK: the needle peaks at one trim only; two seconds in the green band, not less; off it the hold starts again
  FGame G;G.Begin(EGame::Peak,0,51);
  const bool bStart=!G.InBand()&&G.Signal()<.5&&FMath::Abs(G.Peak-.5)>=.15;
  double Best=0,BestAt=0;for(double X=0;X<=1.;X+=.002){G.Trim=X;if(G.Signal()>Best){Best=G.Signal();BestAt=X;}}
  G.Trim=G.Peak+PeakBand*.5;for(int32 I=0;I<15;++I)G.Tick(.1);const bool bNotYet=!G.Done()&&G.HoldFor>1.4;
  G.Trim=G.Peak+PeakBand*3;G.Tick(.1);const bool bLost=G.HoldFor==0&&G.Signal()>.6;
  G.Trim=.5;int32 Tones=0;G.Events.Reset();
  G.Key(EKey::Left,true);G.Key(EKey::Left,false);const bool bKey=G.Trim<.5&&G.Trim>.49;
  const double Took=Solve(G);for(const FEvent& Ev:G.Events)Tones+=Ev.Kind==EEvent::Tone?1:0;
  C(bStart&&FMath::Abs(BestAt-G.Peak)<.003&&Best>.99&&bNotYet&&bLost&&bKey&&G.Done()&&Tones>=5,FString::Printf(TEXT("PEAK: one trim peaks the needle; the green band is %.1f%% of the travel either side; %.0f s held there locks it, less does not, and leaving it starts the hold again (%.1f s by the solver, %d ticks of tone)"),100*PeakBand,PeakHold,Took,Tones));
 }
 {
  // the keyboard does what the mouse does: walk the spots, press the chosen one
  int32 Pouch=1;FGame G;G.TakePart=[&Pouch]{if(Pouch<=0)return false;--Pouch;return true;};G.Begin(EGame::Fuse,1,61);
  int32 DeadAt=0;for(int32 I=0;I<6;++I)if(G.Fuse[I]==1)DeadAt=I;
  const auto To=[&G](int32 Id){const TArray<FHot> All=G.Hots();for(int32 N=0;N<All.Num()&&All[FMath::Clamp(G.Sel,0,All.Num()-1)].Id!=Id;++N)G.Key(EKey::Right,true);G.Key(EKey::Act,true);G.Key(EKey::Act,false);};
  To(FuseHand);To(DeadAt);const bool bPulled=G.Fuse[DeadAt]==2;To(FuseNew);To(DeadAt);
  C(bPulled&&G.Done()&&Pouch==0,TEXT("the keyboard alone finishes a job: left and right walk the spots, the action key presses the chosen one"));
  FGame None;None.Begin(EGame::None,1,1);None.Down(FVector2D(100,100));None.Key(EKey::Act,true);None.Tick(.1);C(!None.Auto()&&!None.Done()&&None.Hots().IsEmpty(),TEXT("no job: nothing to press, nothing happens"));
 }
 {
  // every job is short (the solver at three presses a second; a hand also tests the fuses and reads the colours), every spot on the canvas
  bool bSpan=true,bInside=true,bViews=true,bPhotoHots=true;FString Times;
  struct FCase{EGame Game;int32 Units;const TCHAR* Name;};
  for(const FCase& K:{FCase{EGame::Fuse,2,TEXT("fuse x2")},FCase{EGame::Relay,2,TEXT("relay x2")},FCase{EGame::Splice,1,TEXT("splice")},FCase{EGame::Motor,1,TEXT("motor")},FCase{EGame::Peak,0,TEXT("peak")}})
  {
   for(const bool bLook:{false,true})
   {
    FGame G;G.Begin(K.Game,K.Units,77,true,false,bLook);double T=0;
    for(const FHot& H:G.Hots())bInside&=H.Box.bIsValid&&H.Box.Min.X>=0&&H.Box.Min.Y>=0&&H.Box.Max.X<=CanvasW&&H.Box.Max.Y<=CanvasH&&H.Box.GetSize().X>=24&&H.Box.GetSize().Y>=24;
    bPhotoHots&=G.Hots().Num()>0;
    for(;T<200&&!G.Done();T+=1./30.){if(G.Lock<=0&&(G.Held>=0||FMath::Fmod(T,.34)<1./30.))G.Auto();G.Tick(1./30.);}
    bSpan&=G.Done()&&T>=2&&T<=45;if(!bLook)Times+=FString::Printf(TEXT(" %s %.0f s"),K.Name,T);
   }
   const FBox2D V=PhotoView(K.Game);bViews&=V.Min.X>=0&&V.Min.Y>=0&&V.Max.X<=ArmBoxW&&V.Max.Y<=ArmBoxH&&FMath::IsNearlyEqual(V.GetSize().X/V.GetSize().Y,CanvasW/CanvasH,.001);
  }
  C(bSpan&&bInside,TEXT("every job is done in well under a minute by the solver at three presses a second, in the drawn box and on the photograph:")+Times);
  C(bViews&&bPhotoHots,TEXT("the photo look: every job's view lies on the photograph in the canvas's shape, every hot spot on the canvas and big enough to press"));
 }
 {
  // the step after the movement test is kept by a save: the branch waits to be peaked, out of service until then
  FS47ArrayWear Wr;Wr.Start();Wr.Job=TEXT("west");Wr.Step=6;Wr.Swapped=2;FS47ArrayWear Rd;Rd.Load(S47J::Read(S47J::Write(Wr.Save())));
  C(Rd.Job==TEXT("west")&&Rd.Step==6&&Rd.Swapped==2&&!Rd.IsRestored(TEXT("west"))&&Rd.DownCount()==15,TEXT("a branch waiting to be peaked survives Save/Continue (step 6), still out of service"));
 }
 {
  // the sounds are made and are not silent
  bool bAll=true;FString Said;
  for(const TCHAR* Name:SoundNames())
  {
   const TArray<float> S=Make(Name,48000);double Top=0,Sum=0;for(const float V:S){Top=FMath::Max(Top,double(FMath::Abs(V)));Sum+=double(V)*V;}
   const double Rms=S.Num()?FMath::Sqrt(Sum/S.Num()):0;bAll&=S.Num()>2400&&S.Num()<48000&&Top<=.86&&Rms>.01;Said+=FString::Printf(TEXT(" %s %.2f"),Name,S.Num()/48000.);
  }
  C(bAll&&Make(TEXT("nothing"),48000).IsEmpty()&&SoundNames().Num()==15,TEXT("the fifteen hand sounds are made (seconds):")+Said);
 }
{
  // QUICK-REPAIR-20261124: the short job on the drawn box: each part in s47.loop.RepairSteps actions (4: the four real steps), only the
  // next step's spot answers, a step waits while its share of the time runs, nothing is spent here, nothing goes wrong, and the box
  // ends as the full job leaves it; resumed half way it is drawn as it was left
  bool bAll=true;FString Said;
  for(const EGame Gm:{EGame::Motor,EGame::Fuse,EGame::Relay,EGame::Splice})for(const int32 N:{1,2,4,8})
  {
   bool bTook=false;FGame G;G.TakePart=[&bTook]{bTook=true;return true;};G.Begin(Gm,Gm==EGame::Fuse||Gm==EGame::Relay?2:1,77);G.BeginShort(N,0);
   int32 Presses=0,Held=0;
   for(int32 T=0;T<400&&!G.ShortAll();++T)
   {
    const int32 Was=G.StepsDone;
    if(G.bWorking){++Held;if(G.ShortSpots().Num()){G.Down(G.BoxOf(G.ShortSpots()[0]).GetCenter());G.Up();}bAll&=G.StepsDone==Was;G.bWorking=false;G.Tick(.1);continue;} // (a press while the hands are busy does nothing)
    G.Auto();G.Tick(.1);if(G.StepsDone==Was+1)++Presses;
   }
   bool bEnd=G.ShortAll()&&!G.Done()&&!bTook&&G.Fails==0&&Count(G,EEvent::Step)==N&&Count(G,EEvent::Fit)==0&&Presses==N&&Held>=N-1;
   if(Gm==EGame::Motor)bEnd&=G.Phase==3&&G.Bolt[0]&&G.Bolt[3];
   if(Gm==EGame::Fuse){for(int32 I=0;I<6;++I)bEnd&=G.Fuse[I]==0||G.Fuse[I]==3;}
   if(Gm==EGame::Relay)bEnd&=G.bBreaker&&G.Sock[0]==3&&G.Sock[1]==3;
   if(Gm==EGame::Splice){for(int32 I=0;I<4;++I)bEnd&=G.Crimp[I]&&G.Join[I]>=0&&G.WireR[G.Join[I]]==G.WireL[I];}
   bAll&=bEnd;if(!bEnd)Said+=FString::Printf(TEXT(" %s/%d"),Title(Gm),N);
  }
  FGame R;R.Begin(EGame::Motor,1,5);R.BeginShort(4,2);
  const bool bResume=R.Phase==2&&!R.Bolt[0]&&R.ShortSpots()==TArray<int32>{MotorBody}&&R.Line.Contains(TEXT("Step 3 of 4"));
  FGame F;F.Begin(EGame::Fuse,2,9);F.BeginShort(4,0);const TArray<FHot> Only=F.Hots();
  C(bAll&&bResume&&Only.Num()==1&&Only[0].Id==FuseTester,TEXT("QUICK-REPAIR: the short job on the drawn box: motor, fuses, relay and splice in 1, 2, 4 and 8 steps, one spot at a time, held while the time runs, nothing spent or failed, the box left as the full job leaves it; resumed at step 3 it is drawn half done")+Said);
 }
 return Good;
}

// ARRAY-MINI-20261120 (dev, -S47ExportSounds): each job's sounds in the order a hand makes them, unplaced, at their gains in the game.
void S47SoundExport::ArrayMiniClips(const US47Audio& Live,TArray<FClip>& Out)
{
 struct FHit{const TCHAR* Name;float When,Gain,Rate;};
 const auto Clip=[&Live,&Out](const TCHAR* File,const TCHAR* Where,const TArray<FHit>& Hits,double Seconds,TFunction<void(US47Audio*)> More=nullptr)
 {
  FRun R(Live);US47Audio* Au=R.Audio();if(!Au)return;
  for(const FHit& H:Hits){FS47Sound O;O.Gain=H.Gain;O.Rate=H.Rate;O.When=H.When;Au->Sfx(S47ArrayMini::Synth(Au,H.Name),O);}
  if(More)More(Au);
  R.Go(Seconds);Out.Add({File,Where,MoveTemp(R.Pcm)});
 };
 Clip(TEXT("arraymini_fuse"),TEXT("ARRAY-MINI FUSE: the tester picked up, its buzz on two good fuses, the dull click on the dead one, the hand, the dead fuse pulled, a new fuse taken and pushed home, the control relay's clack. (A good fuse pulled live plays the array's arc, array_sabotage_short, at gain 1.2 with the flash.)"),
  {{TEXT("clip"),0.f,.35f,1.2f},{TEXT("tester"),.6f,.7f,1.f},{TEXT("tester"),1.3f,.7f,1.f},{TEXT("dead"),2.0f,.8f,1.f},{TEXT("clip"),2.8f,.35f,.9f},{TEXT("pull"),3.4f,.8f,1.f},{TEXT("clip"),4.2f,.35f,.9f},{TEXT("push"),4.9f,.9f,1.f},{TEXT("clack"),5.0f,1.f,1.f}},6.2);
 Clip(TEXT("arraymini_relay"),TEXT("ARRAY-MINI RELAY: breaker off, the clip sprung, the burnt relay pulled, a new one taken and turned three clicks, one try that will not seat, turned once more, pushed home and clipped, breaker on, the relay's clack."),
  {{TEXT("breaker"),0.f,1.f,.92f},{TEXT("clip"),.9f,.8f,1.f},{TEXT("pull"),1.6f,.9f,1.f},{TEXT("clip"),2.4f,.4f,1.f},{TEXT("crank"),2.9f,.5f,1.3f},{TEXT("crank"),3.2f,.5f,1.3f},{TEXT("crank"),3.5f,.5f,1.3f},{TEXT("clunk"),4.1f,.8f,1.f},{TEXT("crank"),4.9f,.5f,1.3f},{TEXT("push"),5.5f,1.f,1.f},{TEXT("clip"),5.5f,.6f,1.1f},{TEXT("breaker"),6.4f,1.f,1.f},{TEXT("clack"),6.45f,1.1f,1.f}},7.6);
 Clip(TEXT("arraymini_splice"),TEXT("ARRAY-MINI SPLICE: an end taken, twisted to its pair and crimped, four times; the power lever and the clack as the feed holds. (A wrong pair at power-on plays the array's arc at gain 1.2 with the spark shower.)"),
  {{TEXT("clip"),0.f,.3f,1.f},{TEXT("twist"),.5f,.8f,1.f},{TEXT("crimp"),1.1f,.9f,1.f},{TEXT("clip"),1.8f,.3f,1.f},{TEXT("twist"),2.3f,.8f,1.f},{TEXT("crimp"),2.9f,.9f,1.f},{TEXT("clip"),3.6f,.3f,1.f},{TEXT("twist"),4.1f,.8f,1.f},{TEXT("crimp"),4.7f,.9f,1.f},{TEXT("clip"),5.4f,.3f,1.f},{TEXT("twist"),5.9f,.8f,1.f},{TEXT("crimp"),6.5f,.9f,1.f},{TEXT("breaker"),7.5f,1.f,1.f},{TEXT("clack"),7.6f,1.f,1.f}},8.8);
 Clip(TEXT("arraymini_motor"),TEXT("ARRAY-MINI MOTOR: two bolts in the wrong order and the motor binding on its studs; then four on the ratchet in cross order, the old motor heaved out, the hand crank turned, a try that rides up on the key, three more clicks, the new motor seated, four bolts tightened, the clack."),
  {{TEXT("ratchet"),0.f,.9f,1.f},{TEXT("bind"),.7f,1.f,1.f},{TEXT("ratchet"),2.9f,.9f,1.f},{TEXT("ratchet"),3.6f,.9f,1.f},{TEXT("ratchet"),4.3f,.9f,1.f},{TEXT("ratchet"),5.0f,.9f,1.f},{TEXT("heave"),5.9f,1.f,1.f},
   {TEXT("crank"),7.0f,.6f,1.f},{TEXT("crank"),7.2f,.6f,1.f},{TEXT("crank"),7.4f,.6f,1.f},{TEXT("crank"),7.6f,.6f,1.f},{TEXT("crank"),7.8f,.6f,1.f},{TEXT("clunk"),8.4f,1.f,1.f},{TEXT("crank"),9.6f,.6f,1.f},{TEXT("crank"),9.9f,.6f,1.f},{TEXT("crank"),10.2f,.6f,1.f},
   {TEXT("push"),10.9f,1.f,.8f},{TEXT("ratchet"),11.7f,.9f,1.12f},{TEXT("ratchet"),12.4f,.9f,1.12f},{TEXT("ratchet"),13.1f,.9f,1.12f},{TEXT("ratchet"),13.8f,.9f,1.12f},{TEXT("clack"),14.2f,1.f,1.f}},15.4);
 Clip(TEXT("arraymini_peak"),TEXT("ARRAY-MINI PEAK: the tone as the trim is dragged from far off the peak onto it (slow and low to quick and high), a little past and back, two seconds held in the green, the lock's two tones."),
  {{TEXT("lock"),8.6f,1.f,1.f}},9.6,[](US47Audio* Au)
  {
   // as FS47FreeformWorld plays EEvent::Tone (S47ArrayMiniWorld.cpp: copied, keep in step)
   double T=0;
   while(T<8.5)
   {
    const double S=T<4.?T/4.:T<5.?1.-(T-4.)*.5:T<6.?.5+(T-5.)*.5:1.;
    Au->Beep(float(FMath::Lerp(380.,1480.,S)),.03f,float(FMath::Lerp(.035,.06,S)),float(T),TEXT("square"));
    T+=FMath::Lerp(.42,.09,S);
   }
  });
}
