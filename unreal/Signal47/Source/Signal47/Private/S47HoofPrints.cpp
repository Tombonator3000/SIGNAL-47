#include "S47HoofPrints.h"
#include "S47FarmHouse.h"
#include "S47FarmSite.h"
#include "S47FarmWorld.h"
#include "S47GreyErrand.h"
#include "S47OpenLand.h"
#include "S47RoadTerrain.h"
#include "S47Three.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"
#include "HAL/IConsoleManager.h"
#include "Misc/PackageName.h"

// HOOF-PRINTS-20261115 (S47HoofPrints.h)

namespace S47HoofPrintsLocal
{
 // CODEX-TRACKS-20261122
 TAutoConsoleVariable<int32> CvCodexTracks(TEXT("s47.cast.CodexTracks"),1,TEXT("The cow and claw trails' prints: 1 Codex' photographed sheets when this build has them imported (/Game/CodexArt/Tracks), 0 the drawn maps as before."));
 struct FSheet{bool bAsked=false,bThere=false;TWeakObjectPtr<UTexture2D> Tex;};
 FSheet& Sheet(bool bClaw){static FSheet Hoof,Claw;return bClaw?Claw:Hoof;}
 constexpr int32 MaskW=32;
}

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
 // SARO's core (S47OpenLand::SaroRects) is the scene's land, and it holds the Alderete farm's yard and pen as well (road x 27 to 161,
 // z 150 to 268): that is the herd's dirt, not SARO's slab. On the farm only the house's pad is hard (the barn's floor is dirt).
 // (d179 self-test: the pen's cow trail at the herd, 16 m east of its middle, was "hard", and the plaster refused it as concrete.)
 if(S47FarmWorld::InRoadAccess(RoadX,RoadZ))return S47FarmHouse::OnPad(RoadX,RoadZ);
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

}

TArray<S47HoofPrints::FHoof> S47HoofPrints::ClawTrail()
{
 TArray<FHoof> Out;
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

TArray<S47HoofPrints::FHoof> S47HoofPrints::HoofTrail(int32 Seed,bool bBack)
{
 // COW-TRACKS-20261122: one cow walking in toward -z, the newest print at the front (the origin) and the older ones fainter behind
 // her; the line bends a little as a cow's does. Back: she stood at the front, turned on the spot and walked off beside her own line.
 FRandomStream R(int32(uint32(Seed)*7919u+131u)); // (any seed: S47CowTracks::SeedOf spans the whole positive range)
 TArray<FHoof> Out;
 const double Bend=R.FRandRange(-.008f,.008f); // a slow curve: across by this times the square of the metres along
 constexpr int32 Steps=12;
 for(int32 K=0;K<Steps;++K)
 {
  const double Z=K*TrailStepM+(K>0?R.FRandRange(-.03f,.03f):0.);
  const double Side=K%2?1.:-1.;
  FHoof H;
  H.At=FVector2D(K==0?0.:Side*TrailHalfWidthM+Bend*Z*Z+R.FRandRange(-.02f,.02f),Z);
  // the toes turned out a little, each its own way
  H.Heading=-2.*Bend*Z+Side*.08+R.FRandRange(-.1f,.1f);
  H.Scale=K==0?1.04:R.FRandRange(.92f,1.08f);
  H.Fade=FMath::Lerp(.92,.5,double(K)/(Steps-1));
  Out.Add(H);
  // the hind foot set down on or just short of the front one's print (the first stays the one clear print at the front)
  if(K>0&&R.FRand()<.4f){FHoof O=H;O.At+=FVector2D(R.FRandRange(-.02f,.02f),R.FRandRange(.04f,.08f));O.Heading+=R.FRandRange(-.15f,.15f);O.Fade*=.55;O.Scale=R.FRandRange(.92f,1.08f);Out.Add(O);}
 }
 if(bBack)
 {
  // milling where she stopped: three prints turned every way a little ahead and to the side of the front one
  for(int32 I=0;I<3;++I)
  {
   FHoof H;H.At=FVector2D((I-1)*.22+R.FRandRange(-.04f,.04f),-.14+R.FRandRange(-.06f,.06f)+(I==1?-.08:0.));
   H.Heading=(I-1)*1.1+R.FRandRange(-.3f,.3f);H.Scale=R.FRandRange(.92f,1.08f);H.Fade=R.FRandRange(.7f,.82f);
   Out.Add(H);
  }
  // and away the way she came, the toes the other way, beside the line in
  for(int32 K=0;K<10;++K)
  {
   const double Z=.25+K*TrailStepM+R.FRandRange(-.03f,.03f);
   const double Side=K%2?1.:-1.;
   FHoof H;H.At=FVector2D(TrailBackOffM+Side*TrailHalfWidthM+Bend*Z*Z+R.FRandRange(-.02f,.02f),Z);
   H.Heading=PI-2.*Bend*Z-Side*.08+R.FRandRange(-.1f,.1f);H.Scale=R.FRandRange(.92f,1.08f);H.Fade=FMath::Lerp(.8,.45,K/9.);
   Out.Add(H);
  }
 }
 return Out;
}

TArray<S47HoofPrints::FHoof> S47HoofPrints::PrintsOf(ELook Look,int32 Seed,bool bBack)
{
 return Look==ELook::Claw?ClawTrail():Look==ELook::Trail?HoofTrail(Seed,bBack):Look==ELook::Bare?BareTrail(8,Seed):Layout(Seed);
}

// ---------- MISSED-PRINTS-20261205 ----------
TArray<S47HoofPrints::FHoof> S47HoofPrints::BareTrail(int32 Count,int32 Seed)
{
 TArray<FHoof> Out;
 FRandomStream R(Seed);
 const double Side0=R.FRand()<.5?-1.:1.;
 for(int32 I=0;I<FMath::Clamp(Count,0,32);++I)
 {
  FHoof H;
  const double Side=(I%2==0)?Side0:-Side0;
  H.At=FVector2D(Side*BareHalfWidthM+R.FRandRange(-.025,.025),I*BareStepM+R.FRandRange(-.06,.06));
  if(I==0)H.At=FVector2D(Side*BareHalfWidthM,0); // the front one exactly at its place (the one a cast is poured in)
  H.Heading=Side*.05+R.FRandRange(-.07,.07); // the toes a little out, toward -z
  H.Scale=BareLongM/(CardM*BareFootOfCard)*R.FRandRange(.97,1.03);
  H.Fade=I==0?1.:FMath::Clamp(.95-.035*I+R.FRandRange(-.06,.06),.6,1.);
  Out.Add(H);
 }
 return Out;
}
FColor S47HoofPrints::BareTexel(double U,double V)
{
 // the bare print's card is half as wide as it is long: drawn across the middle half of the square card, its length the card's
 const double Ub=.5+(U-.5)*(S47GreyErrand::PrintCardLongM/S47GreyErrand::PrintCardWideM);
 if(Ub<0||Ub>1)return FColor(255,255,255,0);
 return S47GreyErrand::BarePrintTexel(Ub,V);
}

// ---------- CODEX-TRACKS-20261122 ----------
S47HoofPrints::FCrop S47HoofPrints::PhotoPrint(bool bClaw,int32 Index)
{
 // measured on the sheets (Codex 22 November, 2048 square): three prints corner to corner, each upright, the toe toward the top
 static const FCrop Hoof[3]={{.25,.14,.26},{.44,.45,.26},{.70,.80,.26}};
 static const FCrop Claw[3]={{.25,.21,.34},{.49,.51,.34},{.76,.78,.34}};
 const int32 I=((Index%3)+3)%3;
 return bClaw?Claw[I]:Hoof[I];
}
FLinearColor S47HoofPrints::PhotoTint(bool bClaw)
{
 // the land's sand (.47, .34, .24, as the drawn cards' Color) over each sheet's middle ground, linear (hoof .52 .44 .40, claw .43 .37 .29)
 return bClaw?FLinearColor(1.09f,.93f,.82f):FLinearColor(.90f,.77f,.60f);
}
double S47HoofPrints::PhotoMask(double U,double V)
{
 // an oval a little taller than wide, whole to .3 from the middle and gone by .47 (before every edge): the crop's square never shows
 const double R=FMath::Sqrt(FMath::Square((U-.5)*1.08)+FMath::Square(V-.5));
 return 1.-FMath::SmoothStep(.3,.47,R);
}
bool S47HoofPrints::CodexOn(){return S47HoofPrintsLocal::CvCodexTracks.GetValueOnGameThread()!=0;}
bool S47HoofPrints::CodexWanted(ELook Look){return (Look==ELook::Claw||Look==ELook::Trail)&&CodexOn();} // (MISSED-PRINTS: never Bare)
UTexture2D* S47HoofPrints::CodexMap(bool bClaw)
{
 S47HoofPrintsLocal::FSheet& S=S47HoofPrintsLocal::Sheet(bClaw);
 if(UTexture2D* T=S.Tex.Get())return T;
 const TCHAR* const Package=bClaw?CodexClaw:CodexHoof;
 if(!S.bAsked){S.bAsked=true;S.bThere=FPackageName::DoesPackageExist(Package);}
 if(!S.bThere)return nullptr;
 UTexture2D* T=LoadObject<UTexture2D>(nullptr,*(FString(Package)+TEXT(".")+FPackageName::GetShortName(Package)),nullptr,LOAD_NoWarn|LOAD_Quiet);
 if(!T){S.bThere=false;return nullptr;} // (a package of that name that is not a texture: the drawn maps, and not asked again)
 S.Tex=T;return T;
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
  Px[Yp*MapW+Xp]=Look==ELook::Claw?ClawTexel(U,V):Look==ELook::Bare?BareTexel(U,V):Texel(U,V);
 }
 void* Data=T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
 FMemory::Memcpy(Data,Px.GetData(),Px.Num()*sizeof(FColor));
 T->GetPlatformData()->Mips[0].BulkData.Unlock();
 T->UpdateResource();
 Map=T;return T;
}

UTexture2D* FS47HoofPrintCards::MaskFor()
{
 // CODEX-TRACKS-20261122: the soft oval a photographed print is seen through (its green is the alpha), once for these cards
 if(UTexture2D* T=Mask.Get())return T;
 using namespace S47HoofPrintsLocal;
 UTexture2D* T=UTexture2D::CreateTransient(MaskW,MaskW,PF_B8G8R8A8);
 if(!T)return nullptr;
 T->SRGB=false;T->Filter=TF_Bilinear;T->AddressX=TA_Clamp;T->AddressY=TA_Clamp;
 TArray<FColor> Px;Px.SetNumUninitialized(MaskW*MaskW);
 for(int32 Yp=0;Yp<MaskW;++Yp)for(int32 Xp=0;Xp<MaskW;++Xp)
 {
  const uint8 A=uint8(FMath::Clamp(S47HoofPrints::PhotoMask((Xp+.5)/MaskW,(Yp+.5)/MaskW),0.,1.)*255.);
  Px[Yp*MaskW+Xp]=FColor(A,A,A,255);
 }
 void* Data=T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
 FMemory::Memcpy(Data,Px.GetData(),Px.Num()*sizeof(FColor));
 T->GetPlatformData()->Mips[0].BulkData.Unlock();
 T->UpdateResource();
 Mask=T;return T;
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

void FS47HoofPrintCards::Show(AActor* Owner,const FString& Key,const FVector& Center,double Yaw,int32 Seed,const TFunction<double(double,double)>& Floor,bool bMeasured,bool bBack)
{
 if(!Owner){Hide();return;}
 using namespace S47HoofPrints;
 // CODEX-TRACKS-20261122: the photographed sheet when it is wanted and this build has it (no string made unless it is loaded now)
 const bool bClaw=Look==ELook::Claw;
 UTexture2D* Photo=CodexWanted(Look)?CodexMap(bClaw):nullptr;
 const bool bPhoto=Photo!=nullptr;
 bool bAll=For.Get()==Owner&&LaidKey==Key&&(bLaidMeasured||!bMeasured)&&bLaidPhoto==bPhoto;
 for(int32 I=0;bAll&&I<Used;++I)bAll=Cards.IsValidIndex(I)&&Cards[I].IsValid();
 if(bAll)
 {
  if(!bVisible){for(int32 I=0;I<Used;++I)if(UStaticMeshComponent* C=Cards[I].Get())C->SetVisibility(true);bVisible=true;}
  return;
 }
 if(For.Get()!=Owner){Cards.Reset();Map.Reset();Mask.Reset();For=Owner;}
 const TArray<FHoof> All=Look==ELook::Bare?Own:PrintsOf(Look,Seed,bBack);
 const FQuat Turn=S47Three::Euler(0,Yaw,0);
 // the desert's sand under the cows (S47GreyErrand's tone for SARO's yard sand)
 const FLinearColor Sand(.47f,.34f,.24f);
 const bool bTrail=Look!=ELook::Herd; // (the d163 claw trail's way: laid on the ground's fall, a little over it)
 UTexture2D* Drawn=bPhoto?nullptr:MapFor();
 UTexture2D* Soft=bPhoto?MaskFor():nullptr;
 Used=0;LaidFade.Reset();
 for(const FHoof& H:All)
 {
  FVector At=Center+Turn.RotateVector(FVector(H.At.X,0,H.At.Y));
  const double Fl=Floor?Floor(At.X,At.Z):NAN;
  if(Look==ELook::Bare&&!FMath::IsFinite(Fl))continue; // MISSED-PRINTS-20261205: no ground under it, no print
  UStaticMeshComponent* C=Card(Owner,Used);
  if(!C)break;
  At.Y=(FMath::IsFinite(Fl)?Fl:Center.Y)+(bTrail?.012:.004);
  FVector Up=FVector::UpVector;
  if(bTrail&&Floor&&FMath::IsFinite(Fl))
  {
   const double Across=Floor(At.X+.12,At.Z)-Floor(At.X-.12,At.Z);
   const double Along=Floor(At.X,At.Z+.12)-Floor(At.X,At.Z-.12);
   if(FMath::IsFinite(Across)&&FMath::IsFinite(Along))Up=FVector(-Across,-Along,.24).GetSafeNormal();
  }
  const FVector Way=Turn.RotateVector(FVector(FMath::Sin(H.Heading),0,-FMath::Cos(H.Heading)));
  const FVector Fw=S47Three::DirToUE(Way).GetSafeNormal2D();
  // The card's local -Y is the toe: its +Y points back along the heading.
  C->SetWorldLocationAndRotation(S47Three::ToUE(At),FRotationMatrix::MakeFromZY(Up,-Fw).Rotator());
  const double Side=CardM*H.Scale*(bPhoto?PhotoCardK(bClaw):1.);
  C->SetWorldScale3D(FVector(Side,Side,1.));
  if(auto* Mid=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))
  {
   if(bPhoto)
   {
    // one print of the sheet, its own each card in turn (the same for a seed), seen through the soft oval
    const FCrop Cr=PhotoPrint(bClaw,Used*7+Seed);
    Mid->SetTextureParameterValue(TEXT("Map"),Photo);Mid->SetScalarParameterValue(TEXT("MapIsLinear"),0);
    Mid->SetVectorParameterValue(TEXT("MapU"),FLinearColor(float(Cr.Size),0,float(Cr.U-Cr.Size*.5),0));
    Mid->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,float(Cr.Size),float(Cr.V-Cr.Size*.5),0));
    if(Soft){Mid->SetTextureParameterValue(TEXT("AlphaMapTex"),Soft);Mid->SetScalarParameterValue(TEXT("UseAlphaMap"),1);}
    Mid->SetVectorParameterValue(TEXT("Color"),PhotoTint(bClaw));
   }
   else
   {
    // as before (and back to it when the sheet goes or the cvar is set to 0)
    if(Drawn)Mid->SetTextureParameterValue(TEXT("MapLinear"),Drawn);
    Mid->SetScalarParameterValue(TEXT("MapIsLinear"),1);Mid->SetScalarParameterValue(TEXT("UseAlphaMap"),0);
    Mid->SetVectorParameterValue(TEXT("MapU"),FLinearColor(1,0,0,0));Mid->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,1,0,0));
    Mid->SetVectorParameterValue(TEXT("Color"),Sand);
   }
   Mid->SetScalarParameterValue(TEXT("Opacity"),float(H.Fade));
  }
  C->SetVisibility(true);
  LaidFade.Add(float(H.Fade));
  ++Used;
 }
 for(int32 I=Used;I<Cards.Num();++I)if(UStaticMeshComponent* C=Cards[I].Get())C->SetVisibility(false);
 LaidKey=Key;bLaidMeasured=bMeasured;bLaidPhoto=bPhoto;bVisible=Used>0;
}

void FS47HoofPrintCards::SetFade(float K)
{
 if(!bVisible)return;
 const float Kc=FMath::Clamp(K,0.f,1.f);
 for(int32 I=0;I<Used&&I<LaidFade.Num()&&I<Cards.Num();++I)
  if(UStaticMeshComponent* C=Cards[I].Get())if(auto* Mid=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))Mid->SetScalarParameterValue(TEXT("Opacity"),LaidFade[I]*Kc);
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
  // (the farm inside SARO's scene: the pen's dirt soft, the house's pad and SARO's own ground hard)
  const bool bFarm=!OnHard(71,236)&&!OnHard(55,240)&&OnHard(98,220)&&OnHard(24,-300);
  Check(bLive&&bNot&&bHard&&bFarm,TEXT("laid only while the cattle ring's cast hook is live (not done, not past its clock), never on the highway or its shoulders or SARO's ground; the farm's pen is soft, its house's pad hard"));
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
 // COW-TRACKS-20261122: a cow's walking line, and the turn back at the water
 {
  bool bFront=true,bBand=true,bSize=true,bSame=true,bSides=true,bWay=true,bBackWay=true,bCount=true,bFirst=true;
  for(int32 Seed=1;Seed<=40;++Seed)for(const bool bBack:{false,true})
  {
   const TArray<FHoof> A=HoofTrail(Seed,bBack),B=HoofTrail(Seed,bBack);
   bCount&=A.Num()>=(bBack?24:12)&&A.Num()<=40;
   bFront&=A.Num()>0&&A[0].At.IsNearlyZero()&&!A.ContainsByPredicate([&A](const FHoof& H){return H.Fade>A[0].Fade+1e-9;});
   int32 Left=0,Right=0;
   for(int32 I=0;I<A.Num();++I)
   {
    const FHoof& H=A[I];
    const double Len=HoofLongM*H.Scale;bSize&=Len>=.08-1e-9&&Len<=.10+1e-9;
    bBand&=H.At.Y>=-.35&&H.At.Y<=4.5&&FMath::Abs(H.At.X)<=TrailBackOffM+TrailHalfWidthM+.3;
    bSame&=B.IsValidIndex(I)&&B[I].At.Equals(H.At)&&B[I].Heading==H.Heading;
    // the line in: toes toward -z (the front); the line back: toes toward +z
    if(H.At.X>TrailBackOffM*.5&&bBack)bBackWay&=FMath::Cos(H.Heading)<-.8;
    else if(H.At.Y>.2)bWay&=FMath::Cos(H.Heading)>.8;
    if(I>0&&H.At.Y>.2&&H.At.X<TrailBackOffM*.5){Left+=H.At.X<0;Right+=H.At.X>0;}
   }
   bSides&=Left>=4&&Right>=4;
   bFirst&=PrintsOf(ELook::Trail,Seed,bBack)[0].At.IsNearlyZero()&&PrintsOf(ELook::Claw,Seed)[0].At.Equals(ClawTrail()[0].At)&&PrintsOf(ELook::Herd,Seed)[0].At.IsNearlyZero();
  }
  Check(bCount&&bFront&&bBand&&bSize&&bSame&&bSides&&bWay&&bBackWay&&bFirst,
   TEXT("a cow's trail: left and right feet a track apart, toes toward the front, the clearest print at the front where a cast goes, the line back beside it toes the other way, 8 to 10 cm, the same for a seed"));
 }
 // CODEX-TRACKS-20261122: each sheet's three prints inside it, the oval whole at the print and gone at the crop's edge, and the
 // sheets asked for by path (here not imported: the drawn maps)
 {
  bool bIn=true;
  for(const bool bC:{false,true})for(int32 I=-3;I<6;++I){const FCrop Cr=PhotoPrint(bC,I);bIn&=Cr.U-Cr.Size*.5>=0&&Cr.U+Cr.Size*.5<=1&&Cr.V-Cr.Size*.5>=0&&Cr.V+Cr.Size*.5<=1&&Cr.Size>.2;}
  const bool bRound=PhotoPrint(false,4).U==PhotoPrint(false,1).U&&PhotoPrint(true,-1).V==PhotoPrint(true,2).V;
  const bool bMask=PhotoMask(.5,.5)==1&&PhotoMask(.5,.62)>.95&&PhotoMask(0,.5)==0&&PhotoMask(.5,1)==0&&PhotoMask(1,.5)==0&&PhotoMask(.02,.02)==0&&PhotoMask(.5,.85)>0&&PhotoMask(.5,.85)<1;
  const bool bNamed=FPackageName::IsValidLongPackageName(CodexHoof)&&FPackageName::IsValidLongPackageName(CodexClaw)&&FString(CodexHoof).StartsWith(TEXT("/Game/CodexArt/Tracks/"));
  const bool bLooks=!CodexWanted(ELook::Herd)&&CodexWanted(ELook::Claw)==CodexOn()&&CodexWanted(ELook::Trail)==CodexOn();
  const bool bTint=PhotoTint(false).G<PhotoTint(false).R&&PhotoTint(true).B<PhotoTint(true).R;
  Check(bIn&&bRound&&bMask&&bNamed&&bLooks&&bTint,FString::Printf(TEXT("Codex' track sheets: each print cropped inside its sheet, a soft oval round it, the ring's milling prints keep the drawn map; imported now: hoof %s, claw %s"),
   CodexMap(false)?TEXT("yes"):TEXT("no (drawn)"),CodexMap(true)?TEXT("yes"):TEXT("no (drawn)")));
 }
 // Without a world nothing is drawn and nothing breaks.
 {
  FS47HoofPrintCards Cards;Cards.Show(nullptr,TEXT("t"),FVector::ZeroVector,0,1,TFunction<double(double,double)>(),false);
  FS47HoofPrintCards Trail(ELook::Trail);Trail.Show(nullptr,TEXT("t"),FVector::ZeroVector,0,1,TFunction<double(double,double)>(),false,true);
  Check(Cards.Shown()==0&&Trail.Shown()==0&&!Trail.PhotoShown()&&Trail.LookOf()==ELook::Trail&&FS47HoofPrintCards(true).LookOf()==ELook::Claw,TEXT("without an area to lay them in, none are drawn"));
 }
 return OK;
}
