#include "S47HoofPrints.h"
#include "S47FarmSite.h"
#include "S47OpenLand.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"

// HOOF-PRINTS-20261115 (S47HoofPrints.h)

FColor S47HoofPrints::Texel(double U,double V)
{
 // In metres across (x) and along (y), the toe toward -y. Two claws, each a half oval with its flat side to the cleft, narrowing to
 // the toe and round at the heel bulb; the cleft a narrow gap between them that closes toward the heel.
 const double X=(U-.5)*CardM,Y=(V-.5)*CardM;
 const double Half=HoofLongM*.5;
 double Sd=1e3;
 for(const double Side:{-1.,1.})
 {
  const double Toe=FMath::Clamp(-Y/Half,0.,1.);
  const double Rx=.0205*(1.-.38*Toe),Ry=Half;
  const double Cx=Side*.0215*(1.-.12*Toe); // the toes turned in a little
  const double Dx=X-Cx,Dy=Y-.002;
  const double E=FMath::Sqrt(FMath::Square(Dx/Rx)+FMath::Square(Dy/Ry));
  double D=(E-1.)*FMath::Min(Rx,Ry);
  // the cleft: nothing past the claw's inner edge (wider at the toe, closing at the heel)
  const double Gap=.0018+.0022*Toe;
  D=FMath::Max(D,Gap-Side*X);
  Sd=FMath::Min(Sd,D);
 }
 // Grit at the edge: a cheap hash per texel, not a clean line.
 const uint32 Hh=uint32(U*7919.)*73856093u^uint32(V*6271.)*19349663u;
 Sd+=(double(Hh%1000)/1000.-.5)*.0026;
 const double In=1.-FMath::SmoothStep(-.0035,.0035,Sd);
 // The soil pushed up a little round the print, lighter, strongest at the toe where the weight went.
 const double Rim=FMath::Clamp(1.-FMath::Abs(Sd-.0065)/.004,0.,1.)*(Y<0?.45:.25);
 // The hollow: deepest under the wall of the claw, the near wall lit, the far one in shade.
 const double Deep=FMath::Clamp(-Sd/.008,0.,1.);
 double Shade=In>.02?.80-.14*Deep+.05*FMath::Clamp(X/.03,-1.,1.):1.;
 Shade=FMath::Lerp(Shade,1.,Rim*(1.-In));
 const double A=FMath::Max(In,Rim);
 const uint8 L=uint8(FMath::Clamp(Shade,0.,1.)*255.);
 return FColor(L,L,L,uint8(FMath::Clamp(A,0.,1.)*255.));
}

TArray<S47HoofPrints::FHoof> S47HoofPrints::Layout(int32 Seed)
{
 // Where seven head stood close and shifted their feet: the clearest at the point, then short shuffles of a few steps each way
 // and single prints, some trodden over by the next (half on it, fainter), every one turned its own way.
 FRandomStream R(Seed*2654435+977);
 TArray<FHoof> Out;
 FHoof First;First.Heading=R.FRandRange(-PI,PI);First.Scale=R.FRandRange(1.f,1.08f);First.Fade=.9;Out.Add(First);
 const int32 Shuffles=R.RandRange(3,4);
 // SELFTEST-FIX-20261115: each shuffle faces its own share of the round (a cow at each side of the point, not all one way); with a
 // free heading per shuffle three of them could all face alike (seed 15: headings lined up 0.76, the test wants under 0.75).
 const double Round=R.FRandRange(-PI,PI);
 for(int32 S=0;S<Shuffles;++S)
 {
  const double A=R.FRandRange(-PI,PI),Rd=R.FRandRange(.35f,1.2f);
  FVector2D P(FMath::Cos(A)*Rd,FMath::Sin(A)*Rd);
  double Way=Round+S*2.*PI/Shuffles+R.FRandRange(-.6f,.6f);
  const int32 Steps=R.RandRange(2,4);
  for(int32 K=0;K<Steps;++K)
  {
   Way+=R.FRandRange(-.7f,.7f);
   const FVector2D Fw(FMath::Sin(Way),-FMath::Cos(Way));
   FHoof H;H.At=P+FVector2D(-Fw.Y,Fw.X)*((K%2?1.:-1.)*R.FRandRange(.12f,.2f));
   H.Heading=Way+R.FRandRange(-.35f,.35f);H.Scale=R.FRandRange(.89f,1.11f);H.Fade=R.FRandRange(.45f,.8f);
   Out.Add(H);
   // the hind foot set down on or by the front one
   if(R.FRand()<.4f){FHoof O=H;O.At+=Fw*R.FRandRange(.03f,.07f)+FVector2D(-Fw.Y,Fw.X)*R.FRandRange(-.03f,.03f);O.Heading+=R.FRandRange(-.2f,.2f);O.Fade*=.55;O.Scale=R.FRandRange(.89f,1.11f);Out.Add(O);}
   P+=Fw*R.FRandRange(.22f,.45f);
  }
 }
 const int32 Single=R.RandRange(3,5);
 for(int32 I=0;I<Single;++I)
 {
  const double A=R.FRandRange(-PI,PI),Rd=R.FRandRange(.2f,1.5f);
  FHoof H;H.At=FVector2D(FMath::Cos(A)*Rd,FMath::Sin(A)*Rd);H.Heading=R.FRandRange(-PI,PI);H.Scale=R.FRandRange(.89f,1.11f);H.Fade=R.FRandRange(.3f,.65f);
  Out.Add(H);
 }
 for(FHoof& H:Out){const double L=H.At.Size();if(L>1.7)H.At*=1.7/L;}
 return Out;
}

bool S47HoofPrints::OnHard(double RoadX,double RoadZ)
{
 using namespace S47RoadTerrain;
 if(FMath::Abs(RoadX)<=HWY.Shoulder&&RoadZ>=HWY.Z0&&RoadZ<=HWY.Z1)return true;
 return S47OpenLand::InSaroCore(RoadX,RoadZ);
}

namespace
{
 FColor ClawTexel(double U,double V)
 {
  const double X=U-.5,Y=V-.5;
  double Edge=10.;
  for(double Toe:{-1.,0.,1.})
  {
   const double Across=(X-Toe*(.14-.16*Y))/.065;
   const double Along=(Y-.03-.055*FMath::Abs(Toe))/.33;
   Edge=FMath::Min(Edge,FMath::Sqrt(Across*Across+Along*Along)-1.);
  }
  const uint32 Grain=uint32(U*8191.)*73856093u^uint32(V*1279.)*19349663u;
  Edge+=(double(Grain%1000)/1000.-.5)*.18;
  const double Hollow=1.-FMath::SmoothStep(-.09,.12,Edge);
  const double Rim=FMath::Clamp(1.-FMath::Abs(Edge-.2)/.14,0.,1.)*.55;
  const uint8 Shade=uint8(FMath::Lerp(225.,88.,Hollow));
  return FColor(Shade,Shade,Shade,uint8(255.*FMath::Max(Hollow,Rim)));
 }

 TArray<S47HoofPrints::FHoof> ClawTrail()
 {
  TArray<S47HoofPrints::FHoof> Out;
  for(int32 Stride=0;Stride<3;++Stride)
  {
   const double Forward=-1.3*Stride,Lateral=.15*Stride;
   Out.Add({FVector2D(Lateral-.36,Forward+.22),-.16,2.5,.96});
   Out.Add({FVector2D(Lateral+.38,Forward-.12),.15,2.5,.96});
   Out.Add({FVector2D(Lateral-.30,Forward+.68),-.10,2.1,.86});
   Out.Add({FVector2D(Lateral+.33,Forward+.43),.18,2.1,.86});
  }
  return Out;
 }
}

UTexture2D* FS47HoofPrintCards::MapFor()
{
 if(UTexture2D* T=Map.Get())return T;
 using namespace S47HoofPrints;
 UTexture2D* T=UTexture2D::CreateTransient(MapW,MapH,PF_B8G8R8A8);
 if(!T)return nullptr;
 T->SRGB=false;T->Filter=TF_Bilinear;T->AddressX=TA_Clamp;T->AddressY=TA_Clamp;
 TArray<FColor> Px;Px.SetNumUninitialized(MapW*MapH);
 for(int32 Yp=0;Yp<MapH;++Yp)for(int32 Xp=0;Xp<MapW;++Xp)
 {
  const double U=(Xp+.5)/MapW,V=(Yp+.5)/MapH;
  Px[Yp*MapW+Xp]=bClawTrail?ClawTexel(U,V):Texel(U,V);
 }
 void* Data=T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
 FMemory::Memcpy(Data,Px.GetData(),Px.Num()*sizeof(FColor));
 T->GetPlatformData()->Mips[0].BulkData.Unlock();
 T->UpdateResource();
 Map=T;return T;
}

UStaticMeshComponent* FS47HoofPrintCards::Card(AActor* Owner,int32 I)
{
 while(Cards.Num()<=I)Cards.Add(nullptr);
 if(UStaticMeshComponent* C=Cards[I].Get())return C;
 auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Trans.M_Web_Lit_Trans"));
 UTexture2D* Tex=MapFor();
 if(!Plane||!Base||!Tex||!Owner||!Owner->GetRootComponent())return nullptr;
 // As S47GreyErrand's prints: the map linear (its rgb a shade), the plane's u along +X and v along +Y, Color the ground's tone.
 auto* Mat=UMaterialInstanceDynamic::Create(Base,Owner);
 Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);Mat->SetScalarParameterValue(TEXT("Roughness"),.95f);Mat->SetScalarParameterValue(TEXT("Specular"),.2f);
 Mat->SetScalarParameterValue(TEXT("MapIsLinear"),1);Mat->SetTextureParameterValue(TEXT("MapLinear"),Tex);
 Mat->SetScalarParameterValue(TEXT("UseMap"),1);
 Mat->SetVectorParameterValue(TEXT("MapU"),FLinearColor(1,0,0,0));Mat->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,1,0,0));
 // FARM-HOOVES-20261118: a unique name, since the cattle ring's and the farm's cards share the area's web actor
 auto* C=NewObject<UStaticMeshComponent>(Owner,MakeUniqueObjectName(Owner,UStaticMeshComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HoofPrint%d"),I))));
 C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Owner->GetRootComponent());C->SetStaticMesh(Plane);C->SetMaterial(0,Mat);
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->RegisterComponent();
 Cards[I]=C;return C;
}

void FS47HoofPrintCards::Show(AActor* Owner,const FString& Key,const FVector& Center,double Yaw,int32 Seed,const TFunction<double(double,double)>& Floor,bool bMeasured)
{
 if(!Owner){Hide();return;}
 bool bAll=For.Get()==Owner&&LaidKey==Key&&(bLaidMeasured||!bMeasured);
 for(int32 I=0;bAll&&I<Used;++I)bAll=Cards.IsValidIndex(I)&&Cards[I].IsValid();
 if(bAll)
 {
  if(!bVisible){for(int32 I=0;I<Used;++I)if(UStaticMeshComponent* C=Cards[I].Get())C->SetVisibility(true);bVisible=true;}
  return;
 }
 if(For.Get()!=Owner){Cards.Reset();Map.Reset();For=Owner;}
 using namespace S47HoofPrints;
 const TArray<FHoof> All=bClawTrail?ClawTrail():Layout(Seed);
 const FQuat Turn=S47Three::Euler(0,Yaw,0);
 // the desert's sand under the cows (S47GreyErrand's tone for SARO's yard sand)
 const FLinearColor Sand(.47f,.34f,.24f);
 Used=0;
 for(const FHoof& H:All)
 {
  UStaticMeshComponent* C=Card(Owner,Used);
  if(!C)break;
  FVector At=Center+Turn.RotateVector(FVector(H.At.X,0,H.At.Y));
  const double Fl=Floor?Floor(At.X,At.Z):NAN;
  At.Y=(FMath::IsFinite(Fl)?Fl:Center.Y)+(bClawTrail?.012:.004);
  FVector Up=FVector::UpVector;
  if(bClawTrail&&Floor&&FMath::IsFinite(Fl))
  {
   const double Across=Floor(At.X+.12,At.Z)-Floor(At.X-.12,At.Z);
   const double Along=Floor(At.X,At.Z+.12)-Floor(At.X,At.Z-.12);
   if(FMath::IsFinite(Across)&&FMath::IsFinite(Along))Up=FVector(-Across,-Along,.24).GetSafeNormal();
  }
  const FVector Way=Turn.RotateVector(FVector(FMath::Sin(H.Heading),0,-FMath::Cos(H.Heading)));
  const FVector Fw=S47Three::DirToUE(Way).GetSafeNormal2D();
  // The card's local -Y is the toe: its +Y points back along the heading.
  C->SetWorldLocationAndRotation(S47Three::ToUE(At),FRotationMatrix::MakeFromZY(Up,-Fw).Rotator());
  C->SetWorldScale3D(FVector(CardM*H.Scale,CardM*H.Scale,1.));
  if(auto* Mid=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0))){Mid->SetVectorParameterValue(TEXT("Color"),Sand);Mid->SetScalarParameterValue(TEXT("Opacity"),float(H.Fade));}
  C->SetVisibility(true);
  ++Used;
 }
 for(int32 I=Used;I<Cards.Num();++I)if(UStaticMeshComponent* C=Cards[I].Get())C->SetVisibility(false);
 LaidKey=Key;bLaidMeasured=bMeasured;bVisible=Used>0;
}

void FS47HoofPrintCards::Hide()
{
 if(!bVisible)return;
 for(auto& W:Cards)if(UStaticMeshComponent* C=W.Get())C->SetVisibility(false);
 bVisible=false;
}

bool S47HoofPrints::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s hoof prints: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // The map: two claws and the cleft between them, a shade darker than the ground, a soft edge, nothing off the hoof.
 {
  const auto At=[](double X,double Y){return Texel(X/CardM+.5,Y/CardM+.5);}; // metres across and along, toe at -y
  const FColor L=At(-.02,0),Rt=At(.02,0),Cleft=At(0,-.03),Off=At(.055,0),Heel=At(-.018,.035);
  FColor Ahead(0,0,0,0);for(int32 K=0;K<16;++K){const FColor C=At(-.017,-.05-K*.001);if(C.A>Ahead.A)Ahead=C;}
  int32 Soft=0;for(int32 K=0;K<40;++K){const FColor C=At(-.03-K*.0005,0);Soft+=C.A>20&&C.A<235?1:0;}
  int32 Long=0;for(int32 K=-60;K<=60;++K)Long+=At(-.02,K*.001).A>128?1:0;
  Check(L.A>200&&Rt.A>200&&Heel.A>160&&Cleft.A<110&&Off.A<10&&L.R<230&&L.R>150&&Soft>=2&&Long>=72&&Long<=96,
   FString::Printf(TEXT("a cloven hoof: claws %d and %d, the cleft open (%d), nothing off it (%d), %d mm long, a hollow a shade dark (%d), a soft edge (%d texels)"),L.A,Rt.A,Cleft.A,Off.A,Long,L.R,Soft));
  Check(Ahead.A>15&&Ahead.R>L.R,FString::Printf(TEXT("soil pushed up a little ahead of the toe, lighter than the hollow (alpha %d, shade %d)"),Ahead.A,Ahead.R));
 }
 // The layout: a dozen or more, 8 to 10 cm, every which way, not in a line or a grid, the clearest at the hook's point; the same for a seed.
 {
  bool bSize=true,bNear=true,bSame=true,bOdd=true,bCount=true,bFirst=true;
  for(int32 Seed=1;Seed<=40;++Seed)
  {
   const TArray<FHoof> A=Layout(Seed),B=Layout(Seed);
   bCount&=A.Num()>=10&&A.Num()<=40;
   bFirst&=A.Num()>0&&A[0].At.IsNearlyZero()&&!A.ContainsByPredicate([&A](const FHoof& H){return H.Fade>A[0].Fade;});
   double Sx=0,Sy=0;TArray<double> Gaps;
   for(int32 I=0;I<A.Num();++I)
   {
    const double Len=HoofLongM*A[I].Scale;bSize&=Len>=.08-1e-9&&Len<=.10+1e-9;
    bNear&=A[I].At.Size()<=1.7+1e-6;
    bSame&=B.IsValidIndex(I)&&B[I].At.Equals(A[I].At)&&B[I].Heading==A[I].Heading;
    Sx+=FMath::Cos(A[I].Heading);Sy+=FMath::Sin(A[I].Heading);
    double Best=1e9;for(int32 J=0;J<A.Num();++J)if(J!=I)Best=FMath::Min(Best,FVector2D::Distance(A[I].At,A[J].At));Gaps.Add(Best);
   }
   // headings spread (not all one way), and the gaps between neighbours uneven
   const double Lined=FMath::Sqrt(Sx*Sx+Sy*Sy)/FMath::Max(1,A.Num());
   double Mean=0;for(double G:Gaps)Mean+=G;Mean/=FMath::Max(1,Gaps.Num());
   double Var=0;for(double G:Gaps)Var+=FMath::Square(G-Mean);Var/=FMath::Max(1,Gaps.Num());
   bOdd&=Lined<.75&&FMath::Sqrt(Var)>.15*Mean;
  }
  Check(bCount&&bFirst&&bSize&&bNear&&bSame&&bOdd,TEXT("trodden round the hook's point: a dozen or more within 1.7 m, 8 to 10 cm, turned every way and unevenly spaced, the clearest at the point, the same for a seed"));
 }
 // Only where the hook is live, and not on hard ground.
 {
  const bool bLive=Drawn(TEXT("cattle"),false,5000,4000,false)&&Drawn(TEXT("cattle"),false,0,4000,false);
  const bool bNot=!Drawn(TEXT("cattle"),true,5000,4000,false)&&!Drawn(TEXT("cattle"),false,5000,5000,false)&&!Drawn(TEXT("cattle"),false,5000,4000,true)&&!Drawn(TEXT("landing"),false,5000,4000,false);
  const bool bHard=OnHard(0,500)&&OnHard(S47RoadTerrain::HWY.Paved*.5,1200)&&!OnHard(S47RoadTerrain::HWY.Shoulder+40,1800);
  Check(bLive&&bNot&&bHard,TEXT("laid only while the cattle ring's cast hook is live (not done, not past its clock), never on the highway or its shoulders"));
 }
 // FARM-HOOVES-20261118: the farm's cattle leave prints beside the ring, a cast's own ground, only at the farm while the marks stand
 {
  const FVector Mid(120,4,-80);
  const double Off=FVector2D::Distance(FVector2D(FS47FarmSite::HoofSpot(Mid).X,FS47FarmSite::HoofSpot(Mid).Z),FVector2D(Mid.X,Mid.Z));
  const bool bWhere=FS47FarmSite::HoovesFor(TEXT("farm"),false,false)&&!FS47FarmSite::HoovesFor(TEXT("school"),false,false)&&!FS47FarmSite::HoovesFor(TEXT("farm"),true,false)
   &&!FS47FarmSite::HoovesFor(TEXT("farm"),false,true);
  // outside the ring of marks (4.5 m, each 0.75 m from its centre) with the patch's whole 1.7 m, and near enough to see from it
  const bool bOut=Off-1.7>4.5+.75-1e-6&&Off<9.;
  const FString Ref=FS47FarmSite::HoofRef(TEXT("farm_trace"),4);
  const bool bOwn=Ref==TEXT("farm_trace_hooves_d4")&&Ref!=TEXT("farm_trace_mark_d4")&&Ref!=TEXT("farm_trace_prints_d4")&&FS47FarmSite::HoofRef(TEXT("farm_trace"),5)!=Ref;
  Check(bWhere&&bOut&&bOwn,FString::Printf(TEXT("the farm's cattle prints lie %.1f m from the ring's middle, outside the marks, only at the farm (not a field visit, not raked), a cast's own ground each night"),Off));
 }
 // Without a world nothing is drawn and nothing breaks.
 {
  FS47HoofPrintCards Cards;Cards.Show(nullptr,TEXT("t"),FVector::ZeroVector,0,1,TFunction<double(double,double)>(),false);
  Check(Cards.Shown()==0,TEXT("without an area to lay them in, none are drawn"));
 }
 return OK;
}
