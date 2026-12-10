#include "S47ArrayAlarmLamp.h"
#include "S47FreeformWorld.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Obj.h"
#include "S47Three.h"
#include "S47Web.h"
#include "CollisionQueryParams.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

// ALARM-LAMP-20261124: the pilot lamp on the side of the ARRAY PC's monitor (S47ArrayAlarmLamp.h has the why and the switch).

namespace S47AlarmLampLocal
{
 TAutoConsoleVariable<int32> CvLamp(TEXT("s47.look.ArrayAlarmLamp"),1,TEXT("ALARM-LAMP-20261124: 1 (default) the array alarm is a red panel pilot lamp on a bracket screwed to the right side of the ARRAY PC's monitor, with a small red light on the keyboard; 0 the red box over the PC and its room-wide red light as before. The alarm itself (when it rings, the blink, the tone, acknowledging it) is the same in both."));
 TAutoConsoleVariable<int32> CvTest(TEXT("s47.look.ArrayAlarmLampTest"),0,TEXT("ALARM-LAMP-20261124, for a look: 0 (default) the alarm decides; 1 the lamp (or, with s47.look.ArrayAlarmLamp 0, the red box) blinks as in a live alarm; 2 lit steadily. The look only: no tone, no alarm."));
 TAutoConsoleVariable<float> CvLight(TEXT("s47.look.ArrayAlarmLampLight"),5.f,TEXT("ALARM-LAMP-20261124: the pilot lamp's red point light at full glow, lumens (reach 2.5 m, no shadows). 0: no light."));

 // The monitor as it stands: the terminal's box, its screen's rectangle, the bought terminal's instances (null: the plain monitor
 // of boxes) and the PC's own shown meshes. Three.js terms.
 struct FMonitor
 {
  FBox Body=FBox(ForceInit),Screen=FBox(ForceInit);
  const UPrimitiveComponent* Terminal=nullptr;
  TSet<const UPrimitiveComponent*> Own;
  bool bScreen=false;
 };
 FBox BoxToThree(const FBox& U){return U.IsValid?FBox(FVector(U.Min.X,U.Min.Z,U.Min.Y)/100.,FVector(U.Max.X,U.Max.Z,U.Max.Y)/100.):FBox(ForceInit);}
 bool FindMonitor(AS47Web* W,FMonitor& Out)
 {
  if(!W)return false;
  const FS47Obj Group=W->Obj(TEXT("room.objs.crtLeft"));if(!Group)return false;
  const FVector Home=Group.WorldPosition();
  // the PC's own meshes that are drawn (the screen; the plain monitor's boxes when there is no bought terminal). The pick boxes are
  // hidden in game and a taken-over part has its own flag off.
  double Best=0;FBox Shown(ForceInit);
  Group.Traverse([&](FS47Obj O)
  {
   const auto* N=W->Node(O.I);const UPrimitiveComponent* C=N?Cast<UPrimitiveComponent>(N->Comp.Get()):nullptr;
   if(!C||!N->bVis||C->bHiddenInGame)return;
   const FBox B=BoxToThree(C->Bounds.GetBox());if(!B.IsValid)return;
   Out.Own.Add(C);Shown+=B;
   const FVector S=B.GetSize();
   if(S.Z<.015&&S.X>.1&&S.Y>.1&&S.X*S.Y>Best){Best=S.X*S.Y;Out.Screen=B;Out.bScreen=true;}
  });
  // the bought terminal: one instanced mesh for all four PCs; this PC's is the instance at its place
  if(const FS47Obj Model=Group.Parent().Find(TEXT("lic:crt_terminal")))
   if(const auto* N=W->Node(Model.I))if(const auto* I=Cast<UInstancedStaticMeshComponent>(N->Comp.Get()))if(const UStaticMesh* Mesh=I->GetStaticMesh())
   {
    double Near=.6;
    for(int32 K=0;K<I->GetInstanceCount();++K)
    {
     FTransform T;if(!I->GetInstanceTransform(K,T,true))continue;
     const double D=FVector::Dist(S47Three::ToThree(T.GetLocation()),Home);
     if(D<Near){Near=D;Out.Body=BoxToThree(Mesh->GetBoundingBox().TransformBy(T));Out.Terminal=I;}
    }
   }
  if(!Out.Body.IsValid)Out.Body=Shown.IsValid?Shown:Group.WorldBox();
  if(!Out.Body.IsValid)return false;
  if(!Out.bScreen)
  {
   // no quad found: the glass where the terminal's own screen sits over its foot (ControlRoom.ts crtModel)
   const double Cx=Out.Body.GetCenter().X,Zf=FMath::Min(Home.Z+.224,Out.Body.Max.Z);
   Out.Screen=FBox(FVector(Cx-.18,Out.Body.Min.Y+.256,Zf),FVector(Cx+.18,Out.Body.Min.Y+.539,Zf));
  }
  return Out.Screen.Max.X<Out.Body.Max.X+.02&&Out.Screen.Max.Y<=Out.Body.Max.Y+.05;
 }
 // The housing's right side at a height and a depth: a line from 30 cm outside the box towards the screen's middle, through whatever
 // else stands there (the pick boxes, a taken-over part), to the terminal itself.
 bool SideAt(const AS47Web* W,const FMonitor& Mon,double Y,double Z,double& X)
 {
  UWorld* World=W?W->GetWorld():nullptr;if(!World||!Mon.Body.IsValid||!Mon.Screen.IsValid)return false;
  const FVector From=S47Three::ToUE(FVector(Mon.Body.Max.X+.30,Y,Z)),To=S47Three::ToUE(FVector(Mon.Screen.GetCenter().X,Y,Z));
  FCollisionQueryParams Q(SCENE_QUERY_STAT(S47AlarmLampSide),true);
  for(int32 Try=0;Try<16;++Try)
  {
   FHitResult Hit;if(!World->LineTraceSingleByChannel(Hit,From,To,ECC_Visibility,Q))return false;
   const UPrimitiveComponent* C=Hit.GetComponent();if(!C)return false;
   if(Mon.Terminal?C==Mon.Terminal:Mon.Own.Contains(C))
   {
    X=S47Three::ToThree(Hit.ImpactPoint).X;
    return X<=Mon.Body.Max.X+.01&&X>=Mon.Screen.Max.X-.01; // between the screen's edge and the box's side
   }
   Q.AddIgnoredComponent(C);
  }
  return false;
 }
 const TCHAR* const CableNames[]={TEXT("Cable00"),TEXT("Cable01"),TEXT("Cable02"),TEXT("Cable03"),TEXT("Cable04"),TEXT("Cable05"),TEXT("Cable06"),TEXT("Cable07"),TEXT("Cable08"),TEXT("Cable09"),TEXT("Cable10"),TEXT("Cable11"),
  TEXT("Cable12"),TEXT("Cable13"),TEXT("Cable14"),TEXT("Cable15"),TEXT("Cable16"),TEXT("Cable17"),TEXT("Cable18"),TEXT("Cable19"),TEXT("Cable20"),TEXT("Cable21"),TEXT("Cable22"),TEXT("Cable23")};
 double AxisY(const FBox& Screen){return Screen.Min.Y+(Screen.Max.Y-Screen.Min.Y)*S47AlarmLamp::ScreenUp;}
 double FlangeZ(const FBox& Screen){return Screen.Max.Z-S47AlarmLamp::FlangeBack;}
 constexpr uint32 LensHex=0x4a0304;
 constexpr float LensRough=.10f,LensSpecular=.65f;
 inline FLinearColor LensRestEmissive(){return FLinearColor(.85f,.008f,.012f);}
 inline FLinearColor LensLitEmissive(){return FLinearColor(1.f,.006f,.010f);}
 inline FLinearColor LensPointLight(){return FLinearColor(1.f,.02f,.02f);}
}

bool S47AlarmLamp::On(){return S47AlarmLampLocal::CvLamp.GetValueOnAnyThread()!=0;}
int32 S47AlarmLamp::Forced(){return FMath::Clamp(S47AlarmLampLocal::CvTest.GetValueOnAnyThread(),0,2);}
float S47AlarmLamp::Lumens(){return FMath::Clamp(S47AlarmLampLocal::CvLight.GetValueOnAnyThread(),0.f,4000.f);}

FBox S47AlarmLamp::FPart::Bounds() const
{
 if(Shape!=EShape::Cylinder)return FBox(At-Size*.5,At+Size*.5);
 // a cylinder's own box: half its length along the axis, half its width across it
 const FVector A=Axis.GetSafeNormal();
 const FVector E=A.GetAbs()*(Size.Y*.5)+FVector(FMath::Sqrt(FMath::Max(0.,1.-A.X*A.X)),FMath::Sqrt(FMath::Max(0.,1.-A.Y*A.Y)),FMath::Sqrt(FMath::Max(0.,1.-A.Z*A.Z)))*(Size.X*.5);
 return FBox(At-E,At+E);
}

S47AlarmLamp::FLayout S47AlarmLamp::Layout(const FBox& Body,const FBox& Screen,double SideX,TFunctionRef<bool(double,double,double&)> Side)
{
 using namespace S47AlarmLampLocal;
 FLayout L;if(!Body.IsValid||!Screen.IsValid)return L;
 // The lamp's axis: in the screen's upper third, 4.5 cm out from the housing's side, pointing at the seat. The flange it sits in
 // stands 3 cm behind the screen's plane, so nothing of the lamp comes in front of the glass.
 const double Yc=AxisY(Screen),Zp=FlangeZ(Screen),Xl=SideX+LampOut,PlateY=Yc-.0125;
 const FVector AxX(1,0,0),AxZ(0,0,1);
 auto Add=[&L](const TCHAR* Name,EShape Shape,EMat Mat,const FVector& At,const FVector& Size,const FVector& Axis=FVector(0,1,0))
 {
  FPart P;P.Name=Name;P.Shape=Shape;P.Mat=Mat;P.At=At;P.Size=Size;P.Axis=Axis;L.Parts.Add(P);
 };
 // the angle bracket: a plate flat on the housing's side (3 mm, 8.5 cm tall, 5 cm deep) and its flange bent out at the front edge
 // (7.5 cm wide), painted equipment grey; two zinc screw heads on the plate, over and under the lamp's body
 Add(TEXT("Plate"),EShape::Box,EMat::Paint,FVector(SideX+PlateThick*.5,PlateY,Zp-PlateDeep*.5),FVector(PlateThick,PlateTall,PlateDeep));
 Add(TEXT("Flange"),EShape::Box,EMat::Paint,FVector(SideX+FlangeWide*.5,PlateY,Zp-PlateThick*.5),FVector(FlangeWide,PlateTall,PlateThick));
 Add(TEXT("ScrewTop"),EShape::Cylinder,EMat::Zinc,FVector(SideX+PlateThick+.001,Yc+.024,Zp-PlateDeep*.5),FVector(.008,.002,0),AxX);
 Add(TEXT("ScrewLow"),EShape::Cylinder,EMat::Zinc,FVector(SideX+PlateThick+.001,Yc-.043,Zp-PlateDeep*.5),FVector(.008,.002,0),AxX);
 // the lamp through the flange: a black body behind it (3.4 cm across, 4.5 cm long), a chrome bezel (5 cm) and a stepped ring
 // (4.4 cm, the knurled one) in front, the red jewel (3.8 cm across) standing 2.4 cm proud of the flange
 Add(TEXT("Body"),EShape::Cylinder,EMat::Bakelite,FVector(Xl,Yc,Zp-PlateThick-BodyLong*.5),FVector(BodyDia,BodyLong,0),AxZ);
 Add(TEXT("Bezel"),EShape::Cylinder,EMat::Chrome,FVector(Xl,Yc,Zp+BezelLong*.5),FVector(BezelDia,BezelLong,0),AxZ);
 Add(TEXT("Knurl"),EShape::Cylinder,EMat::Knurl,FVector(Xl,Yc,Zp+KnurlLong*.5),FVector(KnurlDia,KnurlLong,0),AxZ);
 L.Lens=FVector(Xl,Yc,Zp+.009);
 Add(TEXT("Lens"),EShape::Sphere,EMat::Lens,L.Lens,FVector(LensDia,LensDia,LensDeep));
 // the tape label on the flange under the bezel (4 cm by 1 cm), its text just over it
 Add(TEXT("Tape"),EShape::Box,EMat::Tape,FVector(Xl,Yc-.041,Zp+.0004),FVector(.040,.010,.0008));
 L.Label=FVector(Xl,Yc-.041,Zp+.0012);
 L.Light=FVector(Xl,Yc,Zp+.06);
 L.SideX=SideX;
 // the cable: out of the body's back, onto the housing 3 cm lower, back along the side as far as the side is found (4 cm at a time, at
 // most 32 cm), then down the side as far as it runs on (to where the housing ends or steps out: its foot or the case under it).
 // When the side cannot be felt: 20 cm straight back and straight down to the desk. Two clips hold it.
 TArray<FVector> Way;
 const double Lift=CableDia*.5+.0005,Yr=Yc-.030;
 Way.Add(FVector(Xl,Yc,Zp-PlateThick-BodyLong));
 double X=SideX,Z=Way[0].Z-.037,Got=0;bool bFelt=false;
 if(Side(Yr,Z,Got)&&FMath::Abs(Got-X)<.03){X=Got;bFelt=true;}
 Way.Add(FVector(X+Lift,Yr,Z));
 const double RearZ=Body.Min.Z+.03;
 for(int32 K=0;K<8;++K)
 {
  const double Next=Z-.04;if(Next<RearZ)break;
  if(!Side(Yr,Next,Got)||FMath::Abs(Got-X)>.02)break;
  X=Got;Z=Next;bFelt=true;Way.Add(FVector(X+Lift,Yr,Z));
 }
 if(!bFelt){Z=FMath::Max(RearZ,Z-.20);Way.Add(FVector(X+Lift,Yr,Z));}
 const int32 Turn=Way.Num()-1;
 const double Foot=Body.Min.Y+.004;
 if(!bFelt){if(Foot<Yr-.02)Way.Add(FVector(X+Lift,Foot,Z));}
 else
 {
  double Y=Yr;
  for(int32 K=0;K<12&&Y>Foot+1e-6;++K)
  {
   const double Next=FMath::Max(Foot,Y-.04);
   if(!Side(Next,Z,Got)||FMath::Abs(Got-X)>.02)break;
   X=Got;Y=Next;Way.Add(FVector(X+Lift,Y,Z));
  }
 }
 for(int32 K=0;K+1<Way.Num()&&K<int32(UE_ARRAY_COUNT(CableNames));++K)
 {
  const FVector D=Way[K+1]-Way[K];const double Len=D.Size();if(Len<.002)continue;
  Add(CableNames[K],EShape::Cylinder,EMat::Cable,(Way[K]+Way[K+1])*.5,FVector(CableDia,Len+.003,0),D/Len);++L.CableParts;
 }
 // a clip: a zinc strap over the cable, its back on the side the cable lies on
 const FVector Strap(.004-Lift,0,0);
 Add(TEXT("ClipSide"),EShape::Box,EMat::Zinc,(Turn>=2?(Way[1]+Way[2])*.5:Way[1])+Strap,FVector(.008,.014,.012));
 if(Way.Num()>Turn+1&&Way[Turn].Y-Way[Turn+1].Y>.03)Add(TEXT("ClipDown"),EShape::Box,EMat::Zinc,(Way[Turn]+Way[Turn+1])*.5+Strap,FVector(.008,.012,.014));
 L.bValid=true;return L;
}

bool S47AlarmLamp::SelfTest(TArray<FString>& Lines)
{
 using namespace S47AlarmLampLocal;
 bool Good=true;auto C=[&](bool Ok,const FString& Text){Lines.Add(FString(Ok?TEXT("PASS "):TEXT("FAIL "))+TEXT("alarm lamp: ")+Text);Good&=Ok;};
 // the ARRAY PC as the export has it: the terminal (monitor, case and keyboard) and its screen's quad
 const FBox Body(FVector(-2.46,.78,-4.17),FVector(-1.825,1.37,-3.47)),Screen(FVector(-2.3103,1.0357,-3.7762),FVector(-1.9553,1.3192,-3.7762));
 const double Neighbour=-.31; // the RECEIVER PC's left side
 auto None=[](double,double,double&){return false;};
 // a housing narrower than the box, its side at x -1.90 by the front and drawing in 25 cm a metre towards the back
 auto Taper=[](double Y,double Z,double& X){if(Y<.98||Y>1.36||Z<-4.15||Z>-3.76)return false;X=-1.90-.25*FMath::Max(0.,-3.95-Z);return true;};
 auto Sound=[&](const FLayout& L,double SideX,const TCHAR* What)
 {
  bool bSide=true,bGlass=true,bFoot=true,bNext=true;const FPart* Plate=nullptr;
  for(const FPart& P:L.Parts)
  {
   const FBox B=P.Bounds();
   if(FCString::Strcmp(P.Name,TEXT("Plate"))==0)Plate=&P;
   if(P.Mat!=EMat::Cable&&!FString(P.Name).StartsWith(TEXT("Clip"))&&B.Min.X<SideX-1e-6)bSide=false; // nothing but the cable and its clips (which follow the side back) inside the side face
   if(B.Max.Z>Screen.Max.Z-1e-6)bGlass=false;              // nothing in front of the screen's plane
   if(B.Min.Y<Body.Min.Y-1e-6)bFoot=false;
   if(B.Max.X>Neighbour-1.)bNext=false;
  }
  C(L.bValid&&Plate&&FMath::Abs(Plate->Bounds().Min.X-SideX)<1e-6&&Plate->Bounds().Max.X-SideX<.0031,FString::Printf(TEXT("%s: the bracket's plate lies flat on the monitor's side face (its inner face on it, 3 mm thick)"),What));
  C(bSide&&bGlass&&bFoot&&bNext,FString::Printf(TEXT("%s: nothing inside the side face, in front of the screen's plane, under the desk top or within a metre of the RECEIVER PC"),What));
  C(L.Lens.X-LensDia*.5>SideX+.02&&L.Lens.X-LensDia*.5>Screen.Max.X&&L.Lens.Y>Screen.Min.Y+(Screen.Max.Y-Screen.Min.Y)*2./3.&&L.Lens.Y<Screen.Max.Y,
   FString::Printf(TEXT("%s: the lens is outside the screen's rectangle, clear of the housing, at the height of the screen's upper third"),What));
 };
 const FLayout Flat=Layout(Body,Screen,Body.Max.X,None);
 Sound(Flat,Body.Max.X,TEXT("from the box"));
 C(Flat.CableParts==3,TEXT("with no side to feel the cable runs 20 cm straight back and down to the foot"));
 const FLayout Felt=Layout(Body,Screen,-1.90,Taper);
 Sound(Felt,-1.90,TEXT("from a traced side"));
 {
  bool bFollows=Felt.CableParts>=5;
  for(const FPart& P:Felt.Parts)if(P.Mat==EMat::Cable&&FMath::Abs(P.Axis.Z)>.9)
  {double X=0;if(!Taper(P.At.Y,P.At.Z,X)||FMath::Abs(P.At.X-X)>.012)bFollows=false;}
  C(bFollows,TEXT("the cable follows a housing that draws in towards the back (within 12 mm of its side)"));
 }
 {
  // the desk and the monitor moved: the lamp goes with them, part for part
  const FVector Move(1.3,.1,-.4);
  const FLayout Moved=Layout(Body.ShiftBy(Move),Screen.ShiftBy(Move),Body.Max.X+Move.X,None);
  bool bSame=Moved.Parts.Num()==Flat.Parts.Num()&&Moved.Lens.Equals(Flat.Lens+Move,1e-6)&&Moved.Light.Equals(Flat.Light+Move,1e-6);
  for(int32 K=0;bSame&&K<Flat.Parts.Num();++K)bSame=Moved.Parts[K].At.Equals(Flat.Parts[K].At+Move,1e-6)&&Moved.Parts[K].Size.Equals(Flat.Parts[K].Size,1e-6);
  C(bSame,TEXT("placed from the monitor's box and screen alone: a moved desk takes the lamp with it"));
 }
 C(BezelDia<=.05&&LensDia>=.035&&LensDia<BezelDia&&KnurlDia<BezelDia&&BodyDia<KnurlDia&&LampOut-BezelDia*.5>=.015,TEXT("a 5 cm pilot lamp: lens inside ring inside bezel, the bezel 2 cm clear of the housing"));
 C(!Layout(FBox(ForceInit),Screen,0,None).bValid&&!Layout(Body,FBox(ForceInit),0,None).bValid,TEXT("no monitor, no lamp (the red box stays)"));
 {
  IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.look.ArrayAlarmLamp"));
  C(V&&On()==(V->GetInt()!=0)&&Forced()>=0&&Forced()<=2,TEXT("s47.look.ArrayAlarmLamp is the switch: 0 hands the alarm back to the red box, anything else to the lamp"));
 }
 {
  const FLinearColor Base=S47Three::Hex(LensHex),Rest=LensRestEmissive(),Lit=LensLitEmissive(),Point=LensPointLight();
  auto RedDominant=[](const FLinearColor& Col){return Col.R>0.f&&Col.R>=40.f*Col.G&&Col.R>=40.f*Col.B;};
  C(RedDominant(Base)&&RedDominant(Rest)&&RedDominant(Lit)&&RedDominant(Point)&&Lit.B>Lit.G&&Rest.B>Rest.G,
   TEXT("the lens base, rest/lit emissive and point light stay strongly red-dominated (R >> G) under ACES"));
 }
 return Good;
}

// ---------- in the world ----------

bool FS47FreeformWorld::MakeAlarmLamp()
{
 using namespace S47AlarmLampLocal;using namespace S47AlarmLamp;
 if(!M||!M->Web||!AlarmBeacon)return false;
 AS47Web* W=M->Web.Get();
 const auto* Parent=W->Node(AlarmLamp.Parent);if(!Parent||!Parent->Comp.IsValid())return false;
 FMonitor Mon;
 if(!FindMonitor(W,Mon)){UE_LOG(LogTemp,Warning,TEXT("S47: alarm lamp: the ARRAY PC's monitor was not found; the red box stays"));return false;}
 // the side face under the plate: felt at its four corners, the outermost taken so the plate never sinks into the housing
 const double Yc=AxisY(Mon.Screen),Zp=FlangeZ(Mon.Screen);
 double Out=-1e9,In=1e9;int32 Hits=0;
 for(const double Y:{Yc-.050,Yc+.025})for(const double Z:{Zp-.045,Zp-.005})
 {double X=0;if(SideAt(W,Mon,Y,Z,X)){Out=FMath::Max(Out,X);In=FMath::Min(In,X);++Hits;}}
 const bool bTraced=Hits>=2;
 const double SideX=bTraced?Out+.006:Mon.Body.Max.X; // 24 Nov, from the pictures' run: the housing bulges 5 mm at the plate's middle, so the plate sat inside it
 const FLayout L=Layout(Mon.Body,Mon.Screen,SideX,[&](double Y,double Z,double& X){return bTraced&&SideAt(W,Mon,Y,Z,X);});
 if(!L.bValid)return false;
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 UStaticMesh* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 UStaticMesh* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
 if(!Cube||!Cylinder||!Sphere||!Base)return false;
 // the room's own lit material: painted steel, zinc, bakelite, chrome, the knurled ring, the jewel (dark red and glossy when off),
 // the cable, the label's tape
 struct FLook{uint32 Colour;float Rough,Metal,Specular;};
 static const FLook Looks[int32(EMat::Count)]={{0x6f736c,.55f,0.f,.4f},{0xb9b9b1,.35f,.85f,.5f},{0x0d0c0b,.30f,0.f,.5f},{0xd2d2cc,.2f,1.f,.5f},{0x8c8c86,.5f,.9f,.5f},{LensHex,LensRough,0.f,LensSpecular},{0x0b0b0b,.7f,0.f,.3f},{0x0a0a0c,.4f,0.f,.4f}};
 UMaterialInstanceDynamic* Mids[int32(EMat::Count)];
 for(int32 K=0;K<int32(EMat::Count);++K)
 {
  UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(Base,W);
  Mid->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Looks[K].Colour));Mid->SetScalarParameterValue(TEXT("Roughness"),Looks[K].Rough);
  Mid->SetScalarParameterValue(TEXT("Metalness"),Looks[K].Metal);Mid->SetScalarParameterValue(TEXT("Specular"),Looks[K].Specular);
  Mid->SetScalarParameterValue(TEXT("NativeLighting"),1);Mid->SetScalarParameterValue(TEXT("UseMap"),0);
  Mids[K]=Mid;
 }
 AlarmLamp.LensMat=Mids[int32(EMat::Lens)];
 Mids[int32(EMat::Lens)]->SetVectorParameterValue(TEXT("Emissive"),LensRestEmissive()*.04f);
 AlarmLamp.Parts.Reset();
 for(const FPart& P:L.Parts)
 {
  const FString Name=FString(TEXT("FreeformArrayAlarmLamp"))+P.Name;
  auto* C=NewObject<UStaticMeshComponent>(W,*Name);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Parent->Comp.Get());
  C->SetStaticMesh(P.Shape==EShape::Box?Cube:P.Shape==EShape::Cylinder?Cylinder:Sphere);C->SetMaterial(0,Mids[int32(P.Mat)]);
  // seen, never touched: no part of it may stand between the player and the PC's own use
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCastShadow(false);
  C->RegisterComponent();
  C->SetWorldLocation(S47Three::ToUE(P.At));
  if(P.Shape==EShape::Cylinder)
  {
   // the engine's cylinder: 1 m across and long, along its own Z
   C->SetWorldRotation(FRotationMatrix::MakeFromZ(S47Three::DirToUE(P.Axis).GetSafeNormal()).ToQuat());
   C->SetWorldScale3D(FVector(P.Size.X,P.Size.X,P.Size.Y));
  }
  else C->SetWorldScale3D(S47Three::DirToUE(P.Size));
  const FS47Obj O=W->ObjAt(W->AdoptNode(C,AlarmLamp.Parent,Name));
  if(!O)continue;
  AlarmLamp.Parts.Add(O);
  if(FCString::Strcmp(P.Name,TEXT("Plate"))==0)AlarmLamp.Plate=O;
  if(P.Shape==EShape::Sphere)AlarmLamp.Lens=O;
 }
 {
  // ARRAY on the tape, as the room's other labels are written (S47RoomLights): facing the seat
  auto* Text=NewObject<UTextRenderComponent>(W,TEXT("FreeformArrayAlarmLampLabel"));Text->SetupAttachment(Parent->Comp.Get());Text->SetMobility(EComponentMobility::Movable);
  Text->SetText(FText::FromString(TEXT("ARRAY")));Text->SetTextRenderColor(FColor(214,212,196));Text->SetWorldSize(.75f);
  Text->SetHorizontalAlignment(EHTA_Center);Text->SetVerticalAlignment(EVRTA_TextCenter);Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);Text->SetCastShadow(false);
  Text->RegisterComponent();Text->SetWorldLocation(S47Three::ToUE(L.Label));Text->SetWorldRotation(FRotator(0,90,0));
  const FS47Obj O=W->ObjAt(W->AdoptNode(Text,AlarmLamp.Parent,TEXT("FreeformArrayAlarmLampLabel")));
  if(O)AlarmLamp.Parts.Add(O);
 }
 {
  // the pilot's own glow on the keyboard, the bezel and the housing's side: small and cheap
  UPointLightComponent* Light=NewObject<UPointLightComponent>(W,TEXT("ArrayAlarmLampLight"));
  Light->SetMobility(EComponentMobility::Movable);Light->SetupAttachment(W->GetRootComponent());Light->SetIntensityUnits(ELightUnits::Lumens);
  Light->SetIntensity(0);Light->SetLightColor(LensPointLight());Light->SetAttenuationRadius(250);Light->SetSourceRadius(1.5f);
  Light->SetCastShadows(false);Light->SetVolumetricScatteringIntensity(0);
  Light->SetVisibility(false);Light->RegisterComponent();Light->SetWorldLocation(S47Three::ToUE(L.Light));AlarmLamp.Light=Light;
 }
 AlarmLamp.Body=Mon.Body;AlarmLamp.Screen=Mon.Screen;AlarmLamp.SideX=SideX;AlarmLamp.LensAt=L.Lens;AlarmLamp.bTraced=bTraced;AlarmLamp.Level=0;
 AlarmLamp.bShown=true; // made shown; ShowAlarmLamp puts it away when the switch is off
 UE_LOG(LogTemp,Display,TEXT("S47: alarm lamp made: lens at (%.3f %.3f %.3f), the monitor's side x %.3f (%s, %d of 4 corners, %.1f mm between them; the box's side x %.3f), screen x %.3f..%.3f y %.3f..%.3f z %.3f, %s, %d parts, %d of cable"),
  L.Lens.X,L.Lens.Y,L.Lens.Z,SideX,bTraced?TEXT("traced"):TEXT("from the box: nothing was hit"),Hits,Hits>=2?(Out-In)*1000.:0.,Mon.Body.Max.X,
  Mon.Screen.Min.X,Mon.Screen.Max.X,Mon.Screen.Min.Y,Mon.Screen.Max.Y,Mon.Screen.Max.Z,Mon.bScreen?TEXT("the screen's own quad"):TEXT("no screen quad found: its place assumed"),AlarmLamp.Parts.Num(),L.CableParts);
 return AlarmLamp.Parts.Num()>0&&AlarmLamp.Lens;
}

void FS47FreeformWorld::ShowAlarmLamp(bool bOn)
{
 if(AlarmLamp.bShown==bOn)return;
 AlarmLamp.bShown=bOn;
 for(FS47Obj O:AlarmLamp.Parts)if(O)O.SetVisible(bOn);
 if(bOn)return;
 AlarmLamp.Level=0;
 if(UMaterialInstanceDynamic* Mid=AlarmLamp.LensMat.Get())Mid->SetVectorParameterValue(TEXT("Emissive"),S47AlarmLampLocal::LensRestEmissive()*.04f);
 if(UPointLightComponent* L=AlarmLamp.Light.Get()){L->SetIntensity(0);L->SetVisibility(false);}
}

bool FS47FreeformWorld::StepAlarmLamp(double Dt,bool bLit)
{
 const bool bWant=S47AlarmLamp::On()&&AlarmBeacon;
 // made a few frames into the session, when the room's meshes can be felt by a line trace
 if(bWant&&AlarmLamp.State==0&&++AlarmLamp.Wait>=3)AlarmLamp.State=MakeAlarmLamp()?1:2;
 const bool bNew=bWant&&AlarmLamp.State==1,bSoon=bWant&&AlarmLamp.State==0;
 // the red box: really gone while the lamp has the alarm (hidden in game too, whatever shows the room's parts again), back with 0
 if(AlarmBeacon)if(const auto* N=AlarmBeacon.W->Node(AlarmBeacon.I))if(auto* C=Cast<UPrimitiveComponent>(N->Comp.Get()))if(C->bHiddenInGame!=(bNew||bSoon))C->SetHiddenInGame(bNew||bSoon);
 if(!bNew){if(AlarmLamp.State==1)ShowAlarmLamp(false);return bSoon;}
 ShowAlarmLamp(true);
 // the alarm's own blink, with a filament's rise (35 ms) and fall (90 ms) in place of a square edge
 const double Tau=bLit?.035:.09;
 AlarmLamp.Level=FMath::Clamp(AlarmLamp.Level+((bLit?1.:0.)-AlarmLamp.Level)*(1.-FMath::Exp(-FMath::Max(Dt,0.)/Tau)),0.,1.);
 const float Glow=float(AlarmLamp.Level*AlarmLamp.Level);
 if(UMaterialInstanceDynamic* Mid=AlarmLamp.LensMat.Get())Mid->SetVectorParameterValue(TEXT("Emissive"),S47AlarmLampLocal::LensLitEmissive()*FMath::Lerp(.04f,1.35f,Glow));
 if(UPointLightComponent* L=AlarmLamp.Light.Get())
 {
  const bool bGlow=Glow>.01f&&S47AlarmLamp::Lumens()>0&&M->Web->Area()==TEXT("saro");
  L->SetIntensity(bGlow?S47AlarmLamp::Lumens()*Glow:0.f);L->SetVisibility(bGlow);
 }
 return true;
}

bool FS47FreeformWorld::AlarmLampCheck(bool bNew,TArray<FString>& Lines)
{
 using namespace S47AlarmLampLocal;
 bool Good=true;auto C=[&](bool Ok,const FString& Text){Lines.Add(FString(Ok?TEXT("PASS "):TEXT("FAIL "))+Text);Good&=Ok;};
 if(!M||!M->Web){C(false,TEXT("no world"));return false;}
 AS47Web* W=M->Web.Get();
 const auto* BoxNode=AlarmBeacon?W->Node(AlarmBeacon.I):nullptr;const UPrimitiveComponent* BoxComp=BoxNode?Cast<UPrimitiveComponent>(BoxNode->Comp.Get()):nullptr;
 const FVector Crt=S47Three::ToThree(W->PropLocation(TEXT("crtLeft")));
 if(!bNew)
 {
  C(BoxComp&&AlarmBeacon.Visible()&&!BoxComp->bHiddenInGame,TEXT("switch 0: the red box is shown again"));
  C(BoxComp&&S47Three::ToThree(BoxComp->GetComponentLocation()).Equals(Crt+FVector(0,.36,0),.001)&&BoxComp->GetComponentScale().Equals(FVector(.08,.08,.10),.0005),
   FString::Printf(TEXT("switch 0: the red box where it was, 36 cm over the PC's middle, 8 by 10 by 8 cm (%s)"),BoxComp?*S47Three::ToThree(BoxComp->GetComponentLocation()).ToString():TEXT("none")));
  bool bAway=!AlarmLamp.bShown;for(FS47Obj O:AlarmLamp.Parts)if(O&&O.Visible())bAway=false;
  const UPointLightComponent* L=AlarmLamp.Light.Get();
  C(bAway&&(!L||(!L->IsVisible()&&L->Intensity<=0)),TEXT("switch 0: every part of the lamp and its light are put away"));
  return Good;
 }
 C(AlarmLamp.State==1&&AlarmLamp.Parts.Num()>=12&&AlarmLamp.Plate&&AlarmLamp.Lens,FString::Printf(TEXT("switch 1: the lamp is made (%d parts, state %d)"),AlarmLamp.Parts.Num(),AlarmLamp.State));
 if(AlarmLamp.State!=1)return false;
 C(BoxComp&&!AlarmBeacon.Visible()&&BoxComp->bHiddenInGame&&!BoxComp->IsVisible(),TEXT("switch 1: the red box is gone, not covered (its own flag off, hidden in game, not drawn)"));
 bool bShown=AlarmLamp.bShown;for(FS47Obj O:AlarmLamp.Parts)if(!O||!O.Visible())bShown=false;
 C(bShown,TEXT("switch 1: every part of the lamp has its flag on"));
 // the monitor as it stands now, against where the lamp was put
 FMonitor Mon;const bool bMon=FindMonitor(W,Mon);
 C(bMon&&Mon.Body.Min.Equals(AlarmLamp.Body.Min,.002)&&Mon.Body.Max.Equals(AlarmLamp.Body.Max,.002)&&Mon.Screen.Max.Equals(AlarmLamp.Screen.Max,.002),TEXT("the monitor stands where the lamp was made for it"));
 if(!bMon)return false;
 const FBox Plate=AlarmLamp.Plate.WorldBox();
 const double Yc=AxisY(Mon.Screen),Zp=FlangeZ(Mon.Screen);
 double Felt=0;const bool bFelt=SideAt(W,Mon,Yc-.0125,Zp-.025,Felt);
 C(Plate.IsValid&&FMath::Abs(Plate.Min.X-AlarmLamp.SideX)<.002,FString::Printf(TEXT("the plate's inner face is on the side face it was given (plate x %.4f, side x %.4f)"),Plate.Min.X,AlarmLamp.SideX));
 if(AlarmLamp.bTraced&&bFelt)
  C(Plate.IsValid&&Plate.Min.X>=Felt-.002&&Plate.Min.X-Felt<.03,FString::Printf(TEXT("the plate is within 3 cm of the monitor's side as a line trace finds it at the plate's middle, and not inside it (gap %.1f mm; the box's side x %.3f)"),Plate.IsValid?(Plate.Min.X-Felt)*1000.:-1.,Mon.Body.Max.X));
 else // not a failure of the lamp, but the pictures must be looked at: the box's side may stand off the housing at this height
  Lines.Add(FString::Printf(TEXT("WARN no line trace found the monitor's side (made %s, now %s): the lamp hangs on the terminal's box side x %.3f; look for a gap between the plate and the housing"),AlarmLamp.bTraced?TEXT("traced"):TEXT("untraced"),bFelt?TEXT("found"):TEXT("not found"),Mon.Body.Max.X));
 const FBox Lens=AlarmLamp.Lens.WorldBox();
 C(Lens.IsValid&&Lens.Min.X>Mon.Screen.Max.X&&Lens.Min.X>AlarmLamp.SideX+.02&&Lens.Max.Z<Mon.Screen.Max.Z&&Lens.GetCenter().Y>Mon.Screen.Min.Y+(Mon.Screen.Max.Y-Mon.Screen.Min.Y)*2./3.&&Lens.GetCenter().Y<Mon.Screen.Max.Y,
  FString::Printf(TEXT("the lens is outside the screen's rectangle, 2 cm clear of the side, behind the glass's plane, level with the screen's upper third (lens %s)"),*Lens.GetCenter().ToString()));
 FBox All(ForceInit);for(FS47Obj O:AlarmLamp.Parts)if(O)All+=O.WorldBox();
 const FBox Next=W->Obj(TEXT("room.objs.crtCenter")).WorldBox();
 C(All.IsValid&&Next.IsValid&&All.Max.X<Next.Min.X-.5&&All.Min.Y>=Mon.Body.Min.Y-.002&&All.Max.Y<Mon.Body.Max.Y+.05,
  FString::Printf(TEXT("the lamp, cable and label keep half a metre from the RECEIVER PC, over the desk top and under the monitor's top (x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f)"),All.Min.X,All.Max.X,All.Min.Y,All.Max.Y,All.Min.Z,All.Max.Z));
 return Good;
}
