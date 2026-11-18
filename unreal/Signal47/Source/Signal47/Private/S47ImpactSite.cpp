#include "S47ImpactSite.h"
#include "S47Flora.h"
#include "S47Three.h"
#include "S47Web.h"
#include "NiagaraComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Impact,Log,All);

// IMPACT-SITE-20261117 (S47ImpactSite.h)

namespace S47ImpactLocal
{
 const TCHAR* const Ball=TEXT("/Engine/BasicShapes/Sphere.Sphere");
 const TCHAR* const Cube=TEXT("/Engine/BasicShapes/Cube.Cube");
 const TCHAR* const Plane=TEXT("/Engine/BasicShapes/Plane.Plane");
 const TCHAR* const Lit=TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
 const TCHAR* const LitTrans=TEXT("/Game/Web/Base/M_Web_Lit_Trans.M_Web_Lit_Trans");
 const TCHAR* const ArcSparks=TEXT("/Game/Signal47/FX/NS_S47_ArcSparks.NS_S47_ArcSparks");
 // Tom's Cosmos chimney smoke (as the scorched ring's nests have it, S47Happenings.cpp): thick at the root of the column.
 const TCHAR* const CosmosSmoke=TEXT("/Game/Rocket/NS1_Smoke/NS_NS1_Smoke_Chimney.NS_NS1_Smoke_Chimney");
 constexpr double CosmosScale=.3;
 // Thrown caliche a shade under the open sand (S47FieldLife's banks are .60 .53 .42), soot, fused sand (trinitite's dull green),
 // and the coals (as the ring's: S47Hap::EmberDull, EmberWarm, EmberBright).
 const FLinearColor PaleCol(.47f,.40f,.30f),DarkCol(.030f,.024f,.019f),GlassCol(.020f,.038f,.028f),AshCol(.21f,.19f,.17f);
 const FLinearColor EmberCol[3]={FLinearColor(.195f,.010f,.002f),FLinearColor(.578f,.068f,.006f),FLinearColor(1.f,.254f,.023f)};
 constexpr float EmberGlow[3]={2.5f,5.f,11.f};
 constexpr float GlowLm=180.f,TrailLm=60.f,FlashLm=520.f;
 constexpr double FlashS=.2;
 const FLinearColor GlowCol(1.f,.36f,.10f),FlashCol(.62f,.78f,1.f),ArcCol(.70f,.85f,1.f,1.f),PopCol(1.f,.55f,.18f,1.f);
 // The gouge's scorch: this many cards end to end from CardFrom, each CardLong by CardWide.
 constexpr int32 FurrowCards=6;
 constexpr double CardFrom=1.2,CardLong=2.9,CardWide=3.2,ScorchWide=12.4;

 double Pick(S47FxPass::ETier T,double Low,double Med,double High){return T==S47FxPass::ETier::Low?Low:T==S47FxPass::ETier::Medium?Med:High;}
 double Smooth(double A,double B,double X){if(A==B)return X<A?0.:1.;const double K=FMath::Clamp((X-A)/(B-A),0.,1.);return K*K*(3-2*K);}
 double Hash(int32 X,int32 Y,int32 S)
 {
  uint32 H=uint32(X)*374761393u+uint32(Y)*668265263u+uint32(S)*2246822519u;
  H=(H^(H>>13))*1274126177u;H^=H>>16;
  return double(H&0xffffffu)/double(0x1000000);
 }
 // Value noise, 0..1.
 double Noise(double X,double Y,int32 S)
 {
  const double Fx=FMath::FloorToDouble(X),Fy=FMath::FloorToDouble(Y);
  const int32 Ix=int32(Fx),Iy=int32(Fy);
  const double Tx=Smooth(0,1,X-Fx),Ty=Smooth(0,1,Y-Fy);
  return FMath::Lerp(FMath::Lerp(Hash(Ix,Iy,S),Hash(Ix+1,Iy,S),Tx),FMath::Lerp(Hash(Ix,Iy+1,S),Hash(Ix+1,Iy+1,S),Tx),Ty);
 }
 FColor Shade(double K,double A)
 {
  const uint8 G=uint8(FMath::Clamp(FMath::RoundToInt(K*255.),0,255));
  return FColor(G,G,G,uint8(FMath::Clamp(FMath::RoundToInt(A*255.),0,255)));
 }
 // The yaw that turns a piece's own +z along (Dx, Dz).
 double Toward(double Dx,double Dz){return FMath::Atan2(Dx,Dz);}
 bool IsEmber(S47ImpactSite::ETone T){return T==S47ImpactSite::ETone::EmberDull||T==S47ImpactSite::ETone::EmberWarm||T==S47ImpactSite::ETone::EmberBright;}
}

// ---------------------------------------------------------------- its age

double S47ImpactSite::AgeOf(double Clock,double Until)
{
 if(!FMath::IsFinite(Clock)||!FMath::IsFinite(Until))return MarkLastS;
 return FMath::Max(0.,Clock-(Until-MarkLastS));
}
S47ImpactSite::EPhase S47ImpactSite::PhaseOf(double AgeS)
{
 if(!FMath::IsFinite(AgeS))return EPhase::Cold;
 const double H=FMath::Max(0.,AgeS)/3600.;
 return H<FreshH?EPhase::Fresh:H<CoolH?EPhase::Cooling:EPhase::Cold;
}
const TCHAR* S47ImpactSite::PhaseName(EPhase P){return P==EPhase::Fresh?TEXT("fresh"):P==EPhase::Cooling?TEXT("cooling"):TEXT("cold");}
S47ImpactSite::FLevels S47ImpactSite::LevelsOf(double AgeS)
{
 FLevels L;
 if(!FMath::IsFinite(AgeS)){L.Glass=.35;L.Scar=.75;return L;}
 const double H=FMath::Max(0.,AgeS)/3600.;
 // The coals: full the first two hours, dying through the night, out by the morning.
 L.Heat=H<2?1.:H<FreshH?FMath::Pow(1.-(H-2.)/(FreshH-2.),1.5):0.;
 // The smoke: a column three hours, thinning to wisps by the morning, the last of them gone the next night.
 L.Smoke=H<3?1.:H<FreshH?FMath::Lerp(1.,.3,(H-3.)/(FreshH-3.)):H<CoolH?.3*(1.-(H-FreshH)/(CoolH-FreshH)):0.;
 // What is buried arcs four hours, less and less, and is dead by the morning.
 L.Sparks=H<4?1.:H<FreshH?1.-(H-4.)/(FreshH-4.):0.;
 // The glass is clean until the wind has had two days at it.
 L.Glass=H<CoolH?1.:FMath::Max(.35,1.-.65*(H-CoolH)/48.);
 L.Scar=H<CoolH?1.:FMath::Max(.75,1.-.25*(H-CoolH)/(MarkLastS/3600.-CoolH));
 return L;
}
bool S47ImpactSite::FxOn(bool bWas,double AwayM){return FMath::IsFinite(AwayM)&&AwayM<(bWas?FarM:NearM);}
S47ImpactSite::FShape S47ImpactSite::ShapeOf(const FString& Variant)
{
 FShape S;
 if(Variant==TEXT("fall")){S.bCrater=true;S.bFurrow=true;S.bHeat=true;}
 else if(Variant==TEXT("column"))S.bHeat=true;
 return S;
}

// ---------------------------------------------------------------- what lies there

TArray<S47ImpactSite::FPiece> S47ImpactSite::Layout(int32 Seed,const FShape& Sh)
{
 using namespace S47ImpactLocal;
 TArray<FPiece> Out;
 if(!Sh.bHeat)return Out;
 FRandomStream R(Seed*7919+1986);
 const auto U=[&R](double A,double B){return double(R.FRandRange(float(A),float(B)));};
 const auto Put=[&Out](ETone Tone,bool bCube,const FVector& At,const FVector& Size,double Yaw,double Pitch)
 {
  FPiece P;P.Tone=Tone;P.bCube=bCube;P.At=At;P.Size=Size;P.Yaw=Yaw;P.Pitch=Pitch;Out.Add(P);
 };
 const auto Coal=[&](const FVector& At,int32 I)
 {
  const double S=U(.04,.075)*(I%3==2?1.25:1.);
  Put(I%3==0?ETone::EmberDull:I%3==1?ETone::EmberWarm:ETone::EmberBright,false,At,FVector(S,S*.55,S*U(.7,1.2)),U(0,6.28),0);
 };
 // Brush the heat went over: a charred stub and its stems laid flat on the ground, pointing the way the blast or the thing went.
 const auto Brush=[&](double X,double Z,double Dx,double Dz)
 {
  Put(ETone::Dark,false,FVector(X,.05,Z),FVector(U(.18,.3),U(.1,.16),U(.18,.3)),U(0,6.28),0);
  const double Way=FMath::Atan2(Dz,Dx);
  for(int32 I=0;I<6;++I)
  {
   const double A=Way+U(-.6,.6),Len=U(.55,1.2);
   Put(ETone::Dark,true,FVector(X+FMath::Cos(A)*Len*.5,.035+U(0,.05),Z+FMath::Sin(A)*Len*.5),FVector(U(.018,.034),U(.016,.028),Len),Toward(FMath::Cos(A),FMath::Sin(A)),U(-.1,.02));
  }
 };
 if(Sh.bCrater)
 {
  // The rim: mounds of thrown caliche shoulder to shoulder, highest ahead of where the thing stopped (-z), open where it came in (+z).
  const int32 Mounds=28;
  for(int32 I=0;I<Mounds;++I)
  {
   const double A=I*2.*UE_DOUBLE_PI/Mounds+U(-.07,.07),Cx=FMath::Cos(A),Cz=FMath::Sin(A);
   const double Rr=PitM+U(-.18,.22),Ahead=.5-.5*Cz,H=(.26+.30*Ahead)*U(.8,1.25),Wide=U(.75,1.05),Long=U(1.2,1.7);
   if(Cz>.85)continue;
   Put(ETone::Pale,false,FVector(Cx*Rr,H*.12,Cz*Rr),FVector(Wide,H,Long),Toward(-Cz,Cx),0);
  }
  // Cracked: plates of the crust heaved up along it, their inner edges lifted.
  for(int32 I=0;I<24;++I)
  {
   const double A=U(0,2.*UE_DOUBLE_PI),Cx=FMath::Cos(A),Cz=FMath::Sin(A);
   const double Rr=PitM+U(-.45,.5),Ahead=.5-.5*Cz,Up=U(.12,.26)+.1*Ahead,Wide=U(.45,.9),Thick=U(.05,.1),Deep=U(.35,.65),Turn=U(-.3,.3),Tip=U(.2,.6);
   if(Cz>.88)continue;
   Put(ETone::Pale,true,FVector(Cx*Rr,Up,Cz*Rr),FVector(Wide,Thick,Deep),Toward(Cx,Cz)+Turn,Tip);
  }
  // Clods thrown out past it, thinning with distance, further ahead than behind.
  for(int32 I=0;I<46;++I)
  {
   const double A=U(0,2.*UE_DOUBLE_PI),Cx=FMath::Cos(A),Cz=FMath::Sin(A),Ahead=.5-.5*Cz;
   const double Rr=3.3+FMath::Pow(U(0,1),1.6)*(2.6+2.2*Ahead),S=U(.07,.26),Flat=U(.55,.8),Long=U(.8,1.4),Turn=U(0,6.28),Tip=U(-.4,.4);
   if(Cz>0&&FMath::Abs(Cx*Rr)<1.4)continue; // (not in the gouge)
   Put(ETone::Pale,I%3==0,FVector(Cx*Rr,S*.3,Cz*Rr),FVector(S,S*Flat,S*Long),Turn,Tip);
  }
  // Inside: burnt clods, fused glass in flat runs, and the coals in four nests at the rim's foot and a few in the middle.
  for(int32 I=0;I<16;++I)
  {
   const double A=U(0,2.*UE_DOUBLE_PI),Rr=U(.3,2.1),S=U(.14,.42),Turn=U(0,6.28),Tip=U(-.3,.3);
   Put(ETone::Dark,I%2==0,FVector(FMath::Cos(A)*Rr,.04,FMath::Sin(A)*Rr),FVector(S,S*.45,S),Turn,Tip);
  }
  for(int32 I=0;I<10;++I)
  {
   const double A=U(0,2.*UE_DOUBLE_PI),Rr=U(.2,1.9),Wide=U(.28,.75),Thick=U(.035,.06),Long=U(.2,.5);
   Put(ETone::Glass,false,FVector(FMath::Cos(A)*Rr,.035,FMath::Sin(A)*Rr),FVector(Wide,Thick,Long),U(0,6.28),0);
  }
  for(int32 N=0;N<4;++N)
  {
   const double A=N*1.45+.6+U(-.2,.2),Rr=U(1.0,1.95);
   for(int32 I=0;I<8;++I){const double B=U(0,6.28),D=U(.04,.32);Coal(FVector(FMath::Cos(A)*Rr+FMath::Cos(B)*D,.05+U(0,.03),FMath::Sin(A)*Rr+FMath::Sin(B)*D),I);}
  }
  for(int32 I=0;I<8;++I){const double B=U(0,6.28),D=U(.05,.7);Coal(FVector(.45+FMath::Cos(B)*D,.05,-.6+FMath::Sin(B)*D),I);}
  // The brush round it, blackened and blown flat away from the middle. None in the middle.
  for(int32 I=0;I<8;++I)
  {
   const double A=I*2.*UE_DOUBLE_PI/8.+U(-.25,.25),Cx=FMath::Cos(A),Cz=FMath::Sin(A),Rb=U(3.6,5.2);
   if(Cz>.8)continue;
   Brush(Cx*Rb,Cz*Rb,Cx,Cz);
  }
 }
 if(Sh.bFurrow)
 {
  // The gouge: a berm either side, low where it first touched and high at the hollow, slabs tipped out of it, clods flung wide.
  for(int32 Side=-1;Side<=1;Side+=2)
  {
   for(double Z=2.7;Z<FurrowM;Z+=U(.65,.95))
   {
    const double K=1.-Z/FurrowM,W=.38+.40*K,H=(.14+.30*K)*U(.85,1.15);
    const double Off=U(-.1,.1),Wide=U(.6,.85),Long=U(1.0,1.5),Turn=U(-.18,.18);
    Put(ETone::Pale,false,FVector(Side*(W+.38+Off),H*.1,Z),FVector(Wide,H,Long),Turn,0);
    if(R.FRand()<.55f)
    {
     const double Out2=U(0,.4),Up=.08+.2*K*U(.5,1.),Dz=U(-.3,.3),Sw=U(.4,.8),St=U(.045,.085),Sd=U(.35,.7),Sy=U(-.35,.35),Sp=U(.2,.55);
     Put(ETone::Pale,true,FVector(Side*(W+.25+Out2),Up,Z+Dz),FVector(Sw,St,Sd),Toward(Side,0)+Sy,Sp);
    }
    if(R.FRand()<.7f)
    {
     const double Far=U(1.0,2.6),S=U(.06,.2),Dz=U(-.4,.4),Flat=U(.55,.8),Turn2=U(0,6.28),Tip=U(-.4,.4);
     Put(ETone::Pale,R.FRand()<.35f,FVector(Side*(W+Far),S*.3,Z+Dz),FVector(S,S*Flat,S*1.2),Turn2,Tip);
    }
   }
   // The brush beside it laid over, the way the thing went and a little outward.
   for(int32 I=0;I<4;++I){const double Z=3.2+I*3.6+U(-.6,.6),X=Side*U(2.0,3.0);Brush(X,Z,Side*.5,-1.);}
  }
  // Along its bottom: burnt clods, glass drawn out in streaks where it was hottest (near the hollow), and coals.
  for(int32 I=0;I<12;++I)
  {
   const double Z=U(1.5,FurrowM-2.),X=U(-.3,.3),S=U(.1,.26),Turn=U(0,6.28);
   Put(ETone::Dark,I%2==0,FVector(X,.035,Z),FVector(S,S*.45,S),Turn,0);
  }
  for(int32 I=0;I<5;++I)
  {
   const double Z=U(1.,7.),X=U(-.25,.25),Wide=U(.15,.3),Long=U(.5,1.1),Turn=U(-.15,.15);
   Put(ETone::Glass,false,FVector(X,.03,Z),FVector(Wide,.035,Long),Turn,0);
  }
  for(int32 I=0;I<14;++I){const double Z=U(.8,8.),X=U(-.4,.4);Coal(FVector(X,.045,Z),I);}
 }
 if(!Sh.bCrater&&!Sh.bFurrow)
 {
  // The column's glassed ground: shards of the glass broken up on it, and coals in the ash round it.
  for(int32 I=0;I<9;++I)
  {
   const double A=U(0,2.*UE_DOUBLE_PI),Rr=U(.25,1.0),Wide=U(.2,.5),Long=U(.15,.4),Turn=U(0,6.28),Tip=U(-.25,.25);
   Put(ETone::Glass,true,FVector(FMath::Cos(A)*Rr,.035,FMath::Sin(A)*Rr),FVector(Wide,.025,Long),Turn,Tip);
  }
  for(int32 I=0;I<22;++I){const double A=U(0,2.*UE_DOUBLE_PI),Rr=U(1.2,3.1);Coal(FVector(FMath::Cos(A)*Rr,.03,FMath::Sin(A)*Rr),I);}
 }
 return Out;
}

bool S47ImpactSite::Burnt(const FShape& S,double X,double Z)
{
 if(!S.bHeat)return false;
 if(S.bCrater&&X*X+Z*Z<FMath::Square(PitM+2.1))return true;
 if(S.bFurrow&&FMath::Abs(X)<2.3&&Z>=0&&Z<FurrowM+1.)return true;
 return !S.bCrater&&!S.bFurrow&&X*X+Z*Z<FMath::Square(3.3);
}
TArray<FVector> S47ImpactSite::BurnSquares(const FShape& S)
{
 TArray<FVector> Out;
 if(!S.bHeat)return Out;
 if(S.bCrater)Out.Add(FVector(0,0,PitM+2.1));
 if(S.bFurrow)for(double Z=3.5;Z<FurrowM+1.;Z+=3.5)Out.Add(FVector(0,Z,2.4));
 if(!S.bCrater&&!S.bFurrow)Out.Add(FVector(0,0,3.3));
 return Out;
}

// ---------------------------------------------------------------- smoke, sparks, glow

S47FxPass::FSmoke S47ImpactSite::Column(const FLevels& L,const FVector& WindUE,S47FxPass::ETier T)
{
 S47FxPass::FSmoke S;
 const double K=FMath::Clamp(L.Smoke,0.,1.);
 if(K<=.01)return S;
 S.Rate=float(S47ImpactLocal::Pick(T,4,7,11)*(.1+.9*K));
 S.Life=float(5.+5.*K);S.Rise=float(55.+65.*K);S.Spread=float(22.+22.*K);S.Size=float(38.+40.*K);S.Grow=float(320.+330.*K);
 // It leans with the wind, at less than the wind's own speed so that it still stands as a column.
 S.Velocity=(WindUE*.4).GetClampedToMaxSize(260.);
 // Wisps are pale and thin; the column is dark and thick, and the glow under it lights its foot (the material is lit).
 S.Color=FMath::Lerp(FLinearColor(.30f,.29f,.28f,.14f),FLinearColor(.085f,.08f,.075f,.42f),float(K));
 return S;
}
S47FxPass::FSmoke S47ImpactSite::Trail(const FLevels& L,const FVector& WindUE,S47FxPass::ETier T)
{
 S47FxPass::FSmoke S;
 const double K=FMath::Clamp(L.Smoke,0.,1.);
 if(K<=.01)return S;
 S.Rate=float(S47ImpactLocal::Pick(T,1.5,2.5,4)*(.2+.8*K));
 S.Life=5.f;S.Rise=40.f;S.Spread=30.f;S.Size=26.f;S.Grow=240.f;
 S.Velocity=(WindUE*.4).GetClampedToMaxSize(260.);
 S.Color=FLinearColor(.26f,.25f,.24f,float(.12+.1*K));
 return S;
}
double S47ImpactSite::SparkGap(double Level,double U)
{
 if(!(Level>.02))return -1;
 return FMath::Lerp(16.,4.,FMath::Clamp(Level,0.,1.))*(.5+1.25*FMath::Clamp(U,0.,1.));
}
int32 S47ImpactSite::SparkCount(S47FxPass::ETier T,bool bArc,bool bCalm)
{
 const int32 N=int32(bArc?S47ImpactLocal::Pick(T,8,13,20):S47ImpactLocal::Pick(T,3,4,6));
 return FMath::Min(MaxSparks,bCalm?FMath::Max(2,N/2):N);
}
float S47ImpactSite::GlowLumens(double Heat,double T)
{
 const double K=FMath::Clamp(Heat,0.,1.);
 return float(S47ImpactLocal::GlowLm*K*(.8+.14*FMath::Sin(T*1.9)+.06*FMath::Sin(T*5.3)));
}

// ---------------------------------------------------------------- the maps

FColor S47ImpactSite::ScorchTexel(double U,double V)
{
 using namespace S47ImpactLocal;
 const double X=(U-.5)*2.,Y=(V-.5)*2.,Rr=FMath::Sqrt(X*X+Y*Y),A=FMath::Atan2(Y,X);
 // Rays: noise read round a circle, so that it closes on itself.
 const double Ray=Noise(FMath::Cos(A)*2.6+7.,FMath::Sin(A)*2.6+7.,11),Fine=Noise(FMath::Cos(A)*9.+20.,FMath::Sin(A)*9.+20.,12);
 const double N1=Noise(X*3.+9.,Y*3.+9.,13),N2=Noise(X*11.+30.,Y*11.+30.,14);
 const double Edge=.46+.32*Ray+.09*Fine+.06*N1;
 double Al=Smooth(Edge,Edge*.5,Rr)*(.84+.16*N2);
 Al*=Smooth(.99,.9,Rr);
 // Black in the middle, soot further out, and a ring of pale ash between.
 double K=FMath::Lerp(.10,.46,Smooth(.12,.5,Rr))+.34*FMath::Exp(-FMath::Square((Rr-.40)/.06))*(.4+.6*N1)+.08*(N2-.5);
 return Shade(K,Al);
}
FColor S47ImpactSite::FurrowTexel(double U,double V)
{
 using namespace S47ImpactLocal;
 const double X=FMath::Abs(U-.5)*2.,A=V*2.*UE_DOUBLE_PI;
 // Along it the edge wanders; read round a circle so that a card's end meets the next card's start.
 const double Wander=Noise(FMath::Cos(A)*1.8+5.,FMath::Sin(A)*1.8+5.+(U<.5?0.:3.),21),Fine=Noise(X*5.,FMath::Cos(A)*7.+15.,22),Streak=Noise(X*14.,FMath::Sin(A)*1.2+4.,23);
 const double Edge=.52+.26*Wander+.08*Fine;
 double Al=Smooth(Edge,Edge*.42,X)*(.8+.2*Streak);
 Al*=Smooth(.99,.88,X);
 const double K=FMath::Lerp(.11,.5,Smooth(.1,.6,X))+.1*(Streak-.5);
 return Shade(K,Al);
}

// ---------------------------------------------------------------- drawn

UTexture2D* FS47ImpactSiteFx::MapFor(bool bFurrow)
{
 using namespace S47ImpactSite;
 TWeakObjectPtr<UTexture2D>& Slot=bFurrow?FurrowMap:ScorchMap;
 if(UTexture2D* Have=Slot.Get())return Have;
 UTexture2D* T=UTexture2D::CreateTransient(MapW,MapH,PF_B8G8R8A8);
 if(!T)return nullptr;
 T->SRGB=false;T->Filter=TF_Bilinear;T->AddressX=TA_Clamp;T->AddressY=TA_Clamp;
 TArray<FColor> Px;Px.SetNumUninitialized(MapW*MapH);
 for(int32 Yp=0;Yp<MapH;++Yp)for(int32 Xp=0;Xp<MapW;++Xp)Px[Yp*MapW+Xp]=bFurrow?FurrowTexel((Xp+.5)/MapW,(Yp+.5)/MapH):ScorchTexel((Xp+.5)/MapW,(Yp+.5)/MapH);
 void* Data=T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
 FMemory::Memcpy(Data,Px.GetData(),Px.Num()*sizeof(FColor));
 T->GetPlatformData()->Mips[0].BulkData.Unlock();
 T->UpdateResource();
 Slot=T;return T;
}
UStaticMeshComponent* FS47ImpactSiteFx::Card(AS47Web* W,int32 I,bool bFurrow)
{
 while(Cards.Num()<=I)Cards.Add(nullptr);
 if(UStaticMeshComponent* C=Cards[I].Get())return C;
 auto* Mesh=LoadObject<UStaticMesh>(nullptr,S47ImpactLocal::Plane);
 auto* Base=LoadObject<UMaterialInterface>(nullptr,S47ImpactLocal::LitTrans);
 UTexture2D* Tex=MapFor(bFurrow);
 if(!Mesh||!Base||!Tex||!W||!W->GetRootComponent())return nullptr;
 // As S47HoofPrints' cards: the map linear (its rgb a shade of Color), the plane's u along +X and v along +Y.
 auto* Mid=UMaterialInstanceDynamic::Create(Base,W);
 Mid->SetScalarParameterValue(TEXT("NativeLighting"),1);Mid->SetScalarParameterValue(TEXT("Roughness"),.97f);Mid->SetScalarParameterValue(TEXT("Specular"),.1f);
 Mid->SetScalarParameterValue(TEXT("MapIsLinear"),1);Mid->SetTextureParameterValue(TEXT("MapLinear"),Tex);Mid->SetScalarParameterValue(TEXT("UseMap"),1);
 Mid->SetVectorParameterValue(TEXT("MapU"),FLinearColor(1,0,0,0));Mid->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,1,0,0));
 Mid->SetVectorParameterValue(TEXT("Color"),S47ImpactLocal::AshCol);
 auto* C=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(*FString::Printf(TEXT("S47ImpactScorch%d"),I))));
 C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(W->GetRootComponent());C->SetStaticMesh(Mesh);C->SetMaterial(0,Mid);
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->SetCanEverAffectNavigation(false);C->RegisterComponent();
 Cards[I]=C;return C;
}

// Everything that is made once for an area's actor: the batches (one per tone and shape), the lamps and the effects.
void FS47ImpactSiteFx::Make(AS47Web* W)
{
 using namespace S47ImpactLocal;
 using S47ImpactSite::ETone;
 bMade=true;
 auto* Sphere=LoadObject<UStaticMesh>(nullptr,Ball);auto* Box=LoadObject<UStaticMesh>(nullptr,Cube);auto* Base=LoadObject<UMaterialInterface>(nullptr,Lit);
 USceneComponent* Root=W->GetRootComponent();
 if(!Sphere||!Box||!Base||!Root)return;
 for(int32 T=0;T<int32(ETone::Count);++T)
 {
  const ETone Tone=ETone(T);
  auto* Mid=UMaterialInstanceDynamic::Create(Base,W);
  Mid->SetScalarParameterValue(TEXT("NativeLighting"),1);
  if(IsEmber(Tone))
  {
   const int32 E=T-int32(ETone::EmberDull);
   Mid->SetVectorParameterValue(TEXT("Color"),EmberCol[E]);Mid->SetScalarParameterValue(TEXT("Roughness"),.9f);
   Mid->SetVectorParameterValue(TEXT("Emissive"),EmberCol[E]);Mid->SetScalarParameterValue(TEXT("EmissivePower"),0.f);
  }
  else if(Tone==ETone::Glass){Mid->SetVectorParameterValue(TEXT("Color"),GlassCol);Mid->SetScalarParameterValue(TEXT("Roughness"),.07f);Mid->SetScalarParameterValue(TEXT("Metalness"),.35f);}
  else{Mid->SetVectorParameterValue(TEXT("Color"),Tone==ETone::Pale?PaleCol:DarkCol);Mid->SetScalarParameterValue(TEXT("Roughness"),Tone==ETone::Pale?.96f:.9f);}
  Mat[T]=Mid;
  for(int32 S=0;S<2;++S)
  {
   auto* C=NewObject<UInstancedStaticMeshComponent>(W,MakeUniqueObjectName(W,UInstancedStaticMeshComponent::StaticClass(),FName(*FString::Printf(TEXT("S47Impact_%d_%d"),T,S))));
   C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Root);C->SetStaticMesh(S?Box:Sphere);C->SetMaterial(0,Mid);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);
   // The rim and the clods throw shadows (the low sun is what shows the relief); glass and coals do not.
   C->SetCastShadow(Tone==ETone::Pale||Tone==ETone::Dark);
   C->SetVisibility(false);C->RegisterComponent();
   Ism[T][S]=C;
  }
 }
 const auto Lamp=[W,Root](const TCHAR* Name,const FLinearColor& Col,float RadiusCm)
 {
  auto* L=NewObject<UPointLightComponent>(W,MakeUniqueObjectName(W,UPointLightComponent::StaticClass(),FName(Name)));
  L->SetupAttachment(Root);L->SetMobility(EComponentMobility::Movable);L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(0);
  // Local and low: no shadows, nothing bounced, nothing into the air above it (the sky stays as it is).
  L->SetAttenuationRadius(RadiusCm);L->SetCastShadows(false);L->SetIndirectLightingIntensity(0);L->SetVolumetricScatteringIntensity(0);
  L->SetLightColor(Col);L->SetVisibility(false);L->RegisterComponent();
  return L;
 };
 GlowLamp=Lamp(TEXT("S47ImpactGlow"),GlowCol,900.f);
 TrailLamp=Lamp(TEXT("S47ImpactTrailGlow"),GlowCol,600.f);
 FlashLamp=Lamp(TEXT("S47ImpactFlash"),FlashCol,1400.f);
 const auto Fx=[W,Root](const TCHAR* Path,const TCHAR* Name){return S47FxPass::Make(W,Root,Path,*MakeUniqueObjectName(W,UNiagaraComponent::StaticClass(),FName(Name)).ToString());};
 ColumnFx=Fx(S47FxPass::Smoke,TEXT("S47ImpactColumn"));
 TrailFx=Fx(S47FxPass::Smoke,TEXT("S47ImpactTrail"));
 SparkFx=Fx(ArcSparks,TEXT("S47ImpactSparks"));
 if(!FParse::Param(FCommandLine::Get(),TEXT("S47CosmosSmokeOff")))if(UNiagaraComponent* C=Fx(CosmosSmoke,TEXT("S47ImpactRoot"))){C->SetWorldScale3D(FVector(CosmosScale));RootFx=C;}
 UE_LOG(LogS47Impact,Display,TEXT("S47: impact site made: column %s, trail %s, sparks %s, root smoke %s"),ColumnFx.IsValid()?TEXT("NS_S47_Smoke"):TEXT("none"),TrailFx.IsValid()?TEXT("NS_S47_Smoke"):TEXT("none"),
  SparkFx.IsValid()?TEXT("NS_S47_ArcSparks"):TEXT("none"),RootFx.IsValid()?TEXT("the Cosmos chimney"):TEXT("none"));
}

// The pieces on the ground under themselves, the scorch cards along the ground's own fall, the lamps and the effects where they belong.
void FS47ImpactSiteFx::Lay(const FIn& In)
{
 using namespace S47ImpactLocal;
 using namespace S47ImpactSite;
 AS47Web* W=In.W;
 Shape=ShapeOf(In.Variant);
 const FQuat Turn=S47Three::Euler(0,In.Yaw,0);
 const auto Ground=[&In,&Turn](double X,double Z)
 {
  FVector P=In.Center+Turn.RotateVector(FVector(X,0,Z));
  const double Fl=In.Floor?In.Floor(P.X,P.Z):NAN;
  if(FMath::IsFinite(Fl))P.Y=Fl;
  return P;
 };
 // The ground's normal at a point of the site, three's (straight up where it cannot be read).
 const auto Normal=[&In,&Ground](double X,double Z,double D)
 {
  if(!In.Floor)return In.Tilt.RotateVector(FVector(0,1,0));
  const FVector E=Ground(X+D,Z),Wt=Ground(X-D,Z),S=Ground(X,Z+D),N=Ground(X,Z-D);
  const FVector Ax=E-Wt,Az=S-N;
  const FVector Up=FVector::CrossProduct(Az,Ax).GetSafeNormal();
  return Up.Y>.5?Up:FVector(0,1,0);
 };
 TArray<FTransform> Batch[int32(ETone::Count)][2];
 Coals.Reset();
 const TArray<FPiece> All=Layout(In.Seed,Shape);
 for(const FPiece& P:All)
 {
  FVector At=Ground(P.At.X,P.At.Z);At.Y+=P.At.Y;
  double E[16];S47Three::Compose(At,Turn*S47Three::Euler(P.Pitch,P.Yaw,0,TEXT("YXZ")),P.Size,E);
  Batch[int32(P.Tone)][P.bCube?1:0].Add(S47Three::MatToUE(E));
  if(P.Tone==ETone::EmberBright)Coals.Add(At+FVector(0,.04,0));
 }
 Laid=0;
 for(int32 T=0;T<int32(ETone::Count);++T)for(int32 S=0;S<2;++S)if(UInstancedStaticMeshComponent* C=Ism[T][S].Get())
 {
  C->ClearInstances();
  if(Batch[T][S].Num())C->AddInstances(Batch[T][S],false,true);
  Laid+=Batch[T][S].Num();
 }
 // The scorch: one round card over the hollow, and the gouge's cards end to end, every other one turned so that their edges meet.
 CardsUsed=0;
 const auto Place=[&](bool bFurrow,double X,double Z,double WideM,double LongM,bool bTurned,float Opacity)
 {
  UStaticMeshComponent* C=Card(W,CardsUsed,bFurrow);
  if(!C)return;
  FVector At=Ground(X,Z);At.Y+=bFurrow?.026:.032;
  const FVector Up=bFurrow?Normal(X,Z,LongM*.4):In.Tilt.RotateVector(FVector(0,1,0));
  const FVector Along=Turn.RotateVector(FVector(0,0,bTurned?-1.:1.));
  C->SetWorldLocationAndRotation(S47Three::ToUE(At),FRotationMatrix::MakeFromZY(S47Three::DirToUE(Up),S47Three::DirToUE(Along)).Rotator());
  C->SetWorldScale3D(FVector(WideM,LongM,1.));
  if(auto* Dyn=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))Dyn->SetScalarParameterValue(TEXT("Opacity"),Opacity);
  ++CardsUsed;
 };
 // (The first card is the round one, the rest the gouge's: a card keeps the map it was made with, and only the fall has cards.)
 if(Shape.bCrater)Place(false,0,0,ScorchWide,ScorchWide,false,1.f);
 if(Shape.bFurrow)for(int32 I=0;I<FurrowCards;++I)
 {
  const double K=double(I)/(FurrowCards-1); // 0 at the hollow, 1 where it first touched: narrower and fainter there
  Place(true,0,CardFrom+CardLong*(I+.5),CardWide*(1.-.35*K),CardLong,I%2==1,float(1.-.4*K));
 }
 // What is buried lies a little off the middle, ahead of where it stopped; the trail's smoke and glow a third of the way up the gouge.
 ArcAt=Ground(Shape.bCrater?.45:0.,Shape.bCrater?-.6:0.)+FVector(0,.08,0);
 const FVector Mid=Ground(0,0)+FVector(0,.45,0),Up5=Ground(0,5.5)+FVector(0,.3,0);
 if(UPointLightComponent* L=GlowLamp.Get())L->SetWorldLocation(S47Three::ToUE(Mid));
 if(UPointLightComponent* L=TrailLamp.Get())L->SetWorldLocation(S47Three::ToUE(Up5));
 if(UPointLightComponent* L=FlashLamp.Get())L->SetWorldLocation(S47Three::ToUE(ArcAt+FVector(0,.3,0)));
 if(UNiagaraComponent* C=ColumnFx.Get())C->SetWorldLocation(S47Three::ToUE(Ground(.2,-.3)+FVector(0,.1,0)));
 if(UNiagaraComponent* C=RootFx.Get())C->SetWorldLocation(S47Three::ToUE(Ground(.2,-.3)));
 if(UNiagaraComponent* C=TrailFx.Get())C->SetWorldLocation(S47Three::ToUE(Up5-FVector(0,.2,0)));
 if(UNiagaraComponent* C=SparkFx.Get())C->SetWorldLocation(S47Three::ToUE(ArcAt));
 // A shape with fewer cards than the last one (the key changed while it was drawn): the rest are put away.
 for(int32 I=CardsUsed;I<Cards.Num();++I)if(UStaticMeshComponent* C=Cards[I].Get())C->SetVisibility(false);
 for(int32 I=0;I<CardsUsed;++I)if(UStaticMeshComponent* C=Cards[I].Get())C->SetVisibility(bVisible);
 LaidKey=In.Key;bLaidMeasured=In.bMeasured;NextSpark=-1;GlassWas=ScarWas=-1;
 UE_LOG(LogS47Impact,Display,TEXT("S47: impact site %s laid (%s): %d pieces, %d scorch cards, the ground %s"),*In.Key,*In.Variant,Laid,CardsUsed,In.bMeasured?TEXT("read"):TEXT("not read yet"));
}

// No bush growing up through it. The ground cover's own patches are told nothing grows there (they make those cells again); Caliche's
// and the route's plants are shrunk to nothing as the town's are under its boxes (FS47TownSites::HidePlants), and put back whenever
// the site is not drawn. Which plants those are is found once for a site and kept (Hidden: each with where it stood), so that the
// mark coming back into view costs a handful of writes; the batches are gone through again only when one of them has changed.
namespace S47ImpactLocal
{
 bool IsPlants(const UInstancedStaticMeshComponent* C){const FString Name=C?C->GetName():FString();return C&&(Name.StartsWith(TEXT("Nature_"))||Name.StartsWith(TEXT("RouteNature_")));}
 void Rebuilt(const TSet<UInstancedStaticMeshComponent*>& Touched)
 {
  for(UInstancedStaticMeshComponent* C:Touched){C->MarkRenderStateDirty();if(auto* Tree=Cast<UHierarchicalInstancedStaticMeshComponent>(C))Tree->BuildTreeIfOutdated(false,true);}
 }
 // The instance of C that stands where Was stood: at Index if the batch is as it was, else looked for (the batch was made again).
 int32 Find(UInstancedStaticMeshComponent* C,int32 Index,const FTransform& Was)
 {
  FTransform T;
  if(Index<C->GetInstanceCount()&&C->GetInstanceTransform(Index,T,true)&&T.GetLocation().Equals(Was.GetLocation(),1.))return Index;
  for(int32 I=0;I<C->GetInstanceCount();++I)if(C->GetInstanceTransform(I,T,true)&&T.GetLocation().Equals(Was.GetLocation(),1.))return I;
  return INDEX_NONE;
 }
}
void FS47ImpactSiteFx::Plants(const FIn& In)
{
 using namespace S47ImpactSite;
 AS47Web* W=In.W;
 const FQuat Turn=S47Three::Euler(0,In.Yaw,0);
 // (The ground cover is told once for a site, also when the site is hidden and shown again: its blocks stay until the patch is made again.)
 if(BurntKey!=In.Key){RestorePlants();Hidden.Reset();Scanned.Reset();BurntFlora.Reset();BurntKey=In.Key;PlantIn=0;}
 if(In.Flora)for(const TSharedPtr<FS47Flora>& F:*In.Flora)
 {
  if(!F||BurntFlora.ContainsByPredicate([&F](const TWeakPtr<FS47Flora>& Was){return Was.Pin()==F;}))continue;
  for(const FVector& Sq:BurnSquares(Shape))F->Burn(In.Center+Turn.RotateVector(FVector(Sq.X,0,Sq.Y)),Sq.Z);
  BurntFlora.Add(F);
 }
 // Every few seconds: are the plant batches the ones that were gone through, each with as many plants as it had? (The scene's
 // batches may come after the site, or be made again.) Then nothing more than putting the kept ones away again if they are out.
 if(In.T<PlantIn)return;
 PlantIn=In.T+4;
 TArray<UInstancedStaticMeshComponent*> All;W->GetComponents<UInstancedStaticMeshComponent>(All);
 All.RemoveAll([](const UInstancedStaticMeshComponent* C){return !S47ImpactLocal::IsPlants(C);});
 bool bSame=All.Num()==Scanned.Num();
 for(int32 I=0;bSame&&I<All.Num();++I){const int32* N=Scanned.Find(All[I]);bSame=N&&*N==All[I]->GetInstanceCount();}
 // (A batch filled again with as many plants as before has them at their own size: the first kept one tells.)
 if(bSame&&bShrunk&&Hidden.Num())
 {
  UInstancedStaticMeshComponent* C=Hidden[0].C.Get();FTransform T;
  bSame=C&&Hidden[0].Index<C->GetInstanceCount()&&C->GetInstanceTransform(Hidden[0].Index,T,true)&&T.GetScale3D().GetMax()<.001&&T.GetLocation().Equals(Hidden[0].Was.GetLocation(),1.);
 }
 if(bSame&&(bShrunk||ShrinkPlants()))return;
 // Changed, or one of the kept plants is no longer where it stood: put back what can be found, and go through them all again.
 RestorePlants();Hidden.Reset();Scanned.Reset();
 TSet<UInstancedStaticMeshComponent*> Touched;
 for(UInstancedStaticMeshComponent* C:All)
 {
  Scanned.Add(C,C->GetInstanceCount());
  for(int32 I=0;I<C->GetInstanceCount();++I)
  {
   FTransform T;
   if(!C->GetInstanceTransform(I,T,true)||T.GetScale3D().GetMax()<.001)continue;
   const FVector L=T.GetLocation();
   const FVector Rel=Turn.UnrotateVector(FVector(L.X/100.-In.Center.X,0,L.Y/100.-In.Center.Z));
   if(!Burnt(Shape,Rel.X,Rel.Z))continue;
   FHidden H;H.C=C;H.Index=I;H.Was=T;Hidden.Add(H);
   FTransform Small=T;Small.SetScale3D(FVector(.0001));
   C->UpdateInstanceTransform(I,Small,true,false,true);Touched.Add(C);
  }
 }
 S47ImpactLocal::Rebuilt(Touched);
 bShrunk=true;
 if(Hidden.Num())UE_LOG(LogS47Impact,Display,TEXT("S47: impact site %s: %d plants on the burnt ground shrunk away (%d plant batches)"),*In.Key,Hidden.Num(),All.Num());
}
// The kept plants put away again. False: one of them is not where it stood (its batch was made again): they must be found anew.
bool FS47ImpactSiteFx::ShrinkPlants()
{
 TSet<UInstancedStaticMeshComponent*> Touched;
 bool bAll=true;
 for(const FHidden& H:Hidden)
 {
  UInstancedStaticMeshComponent* C=H.C.Get();FTransform T;
  if(!C||H.Index>=C->GetInstanceCount()||!C->GetInstanceTransform(H.Index,T,true)||!T.GetLocation().Equals(H.Was.GetLocation(),1.)){bAll=false;break;}
  FTransform Small=H.Was;Small.SetScale3D(FVector(.0001));
  C->UpdateInstanceTransform(H.Index,Small,true,false,true);Touched.Add(C);
 }
 S47ImpactLocal::Rebuilt(Touched);
 bShrunk=true; // (also when one was missing: RestorePlants then puts back the ones that were put away just now)
 return bAll;
}
// Every plant that was put away, back as it stood: found by where it stood, never by its number alone, so that a batch made again or
// in another order gets no plant's transform on another plant. One that is nowhere any more went with its batch, at its own size.
void FS47ImpactSiteFx::RestorePlants()
{
 if(!bShrunk)return;
 TSet<UInstancedStaticMeshComponent*> Touched;
 for(const FHidden& H:Hidden)if(UInstancedStaticMeshComponent* C=H.C.Get())
 {
  const int32 At=S47ImpactLocal::Find(C,H.Index,H.Was);
  if(At!=INDEX_NONE){C->UpdateInstanceTransform(At,H.Was,true,false,true);Touched.Add(C);}
 }
 S47ImpactLocal::Rebuilt(Touched);
 bShrunk=false;
}

void FS47ImpactSiteFx::StopFx()
{
 for(TWeakObjectPtr<UNiagaraComponent>* P:{&ColumnFx,&TrailFx,&RootFx,&SparkFx})if(UNiagaraComponent* C=P->Get())if(C->IsActive())C->Deactivate();
 for(TWeakObjectPtr<UPointLightComponent>* P:{&GlowLamp,&TrailLamp,&FlashLamp})if(UPointLightComponent* L=P->Get()){L->SetIntensity(0);L->SetVisibility(false);}
 bFx=false;bFlashOn=false;bSmokeSet[0]=bSmokeSet[1]=false;NextSpark=-1;SlowAt=-1e9;
}

void FS47ImpactSiteFx::Show(const FIn& In,FOut& Out)
{
 using namespace S47ImpactLocal;
 using namespace S47ImpactSite;
 Out=FOut();
 AS47Web* W=In.W;
 if(!W||!W->GetRootComponent()||!ShapeOf(In.Variant).bHeat){Hide();return;}
 if(For.Get()!=W)
 {
  // A new area's actor: what was made went with the old one. Its plants first, back as they stood, if it is still there.
  RestorePlants();Scanned.Reset();GlassWas=ScarWas=-1;bFlashOn=false;bSmokeSet[0]=bSmokeSet[1]=false;
  for(auto& Row:Ism)for(auto& C:Row)C.Reset();
  for(auto& M:Mat)M.Reset();
  Cards.Reset();ScorchMap.Reset();FurrowMap.Reset();Hidden.Reset();BurntFlora.Reset();BurntKey.Reset();LaidKey.Reset();CardsUsed=0;
  GlowLamp.Reset();TrailLamp.Reset();FlashLamp.Reset();ColumnFx.Reset();TrailFx.Reset();RootFx.Reset();SparkFx.Reset();
  For=W;bMade=false;bVisible=false;bFx=false;
 }
 if(!bMade)Make(W);
 if(LaidKey!=In.Key||(In.bMeasured&&!bLaidMeasured))Lay(In);
 const FLevels L=LevelsOf(In.AgeS);
 Last=L;LastAge=In.AgeS;
 const bool bHot=L.Heat>.02;
 if(!bVisible)
 {
  for(int32 I=0;I<CardsUsed;++I)if(UStaticMeshComponent* C=Cards.IsValidIndex(I)?Cards[I].Get():nullptr)C->SetVisibility(true);
  bVisible=true;
 }
 for(int32 T=0;T<int32(ETone::Count);++T)for(int32 S=0;S<2;++S)if(UInstancedStaticMeshComponent* C=Ism[T][S].Get())
 {
  const bool bOn=C->GetInstanceCount()>0&&(!IsEmber(ETone(T))||bHot);
  if(C->IsVisible()!=bOn)C->SetVisibility(bOn);
 }
 Plants(In);
 // The glass dusts over, the scorch greys: written when they have changed (over hours), so a cold mark is written once.
 if(FMath::Abs(L.Glass-GlassWas)>.004)
 {
  GlassWas=L.Glass;
  if(UMaterialInstanceDynamic* G=Mat[int32(ETone::Glass)].Get())
  {
   G->SetScalarParameterValue(TEXT("Roughness"),float(FMath::Lerp(.42,.07,L.Glass)));
   G->SetVectorParameterValue(TEXT("Color"),FMath::Lerp(PaleCol*.35f,GlassCol,float(L.Glass)));
  }
 }
 if(FMath::Abs(L.Scar-ScarWas)>.004)
 {
  ScarWas=L.Scar;
  for(int32 I=0;I<CardsUsed;++I)if(UStaticMeshComponent* C=Cards.IsValidIndex(I)?Cards[I].Get():nullptr)if(auto* Mid=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))
   Mid->SetVectorParameterValue(TEXT("Color"),FMath::Lerp(PaleCol*.6f,AshCol,float((L.Scar-.75)/.25)));
 }
 // The coals and their glow breathe slowly: twenty times a second is as smooth as every frame.
 const bool bSlow=In.T-SlowAt>=.05||In.T<SlowAt;
 if(bSlow)SlowAt=In.T;
 // The coals: each tone glowing and fading out of step with the others, duller red as they cool (as the ring's, StepEmbers).
 if(bHot&&bSlow)for(int32 E=0;E<3;++E)if(UMaterialInstanceDynamic* Mid=Mat[int32(ETone::EmberDull)+E].Get())
 {
  const double Flick=.72+.18*FMath::Sin(In.T*1.7+E*2.3)+.1*FMath::Sin(In.T*4.3+E*4.4);
  Mid->SetScalarParameterValue(TEXT("EmissivePower"),EmberGlow[E]*float(FMath::Clamp(L.Heat*Flick,0.,1.2)));
  Mid->SetVectorParameterValue(TEXT("Emissive"),FMath::Lerp(EmberCol[0]*.6f,EmberCol[E],float(L.Heat)));
 }
 // The effects, only from near enough.
 const bool bNear=FxOn(bFx,In.AwayM)&&(L.Heat>.02||L.Smoke>.01||L.Sparks>.02);
 if(!bNear){if(bFx)StopFx();return;}
 bFx=true;
 const auto SetLamp=[](UPointLightComponent* Lc,float Lm){if(!Lc)return;Lc->SetIntensity(Lm);const bool bOn=Lm>.5f;if(Lc->IsVisible()!=bOn)Lc->SetVisibility(bOn);};
 if(bSlow)
 {
  SetLamp(GlowLamp.Get(),GlowLumens(L.Heat,In.T));
  SetLamp(TrailLamp.Get(),Shape.bFurrow?float(TrailLm*L.Heat*(.8+.2*FMath::Sin(In.T*2.3+1.))):0.f);
 }
 // The smoke's parameters go to its system only when they have changed (the heat over hours, the wind over minutes), or it starts.
 const auto Smoke=[this](int32 Which,UNiagaraComponent* C,const S47FxPass::FSmoke& S)
 {
  if(!C)return;
  if(S.Rate<=0){if(C->IsActive())C->Deactivate();bSmokeSet[Which]=false;return;}
  const S47FxPass::FSmoke& Was=SmokeWas[Which];
  const bool bSame=bSmokeSet[Which]&&C->IsActive()&&FMath::Abs(S.Rate-Was.Rate)<.05f&&S.Velocity.Equals(Was.Velocity,3.)&&FMath::Abs(S.Rise-Was.Rise)<.5f&&FMath::Abs(S.Spread-Was.Spread)<.5f
   &&FMath::Abs(S.Size-Was.Size)<.5f&&FMath::Abs(S.Grow-Was.Grow)<2.f&&FMath::Abs(S.Life-Was.Life)<.05f&&S.Color.Equals(Was.Color,.004f);
  if(bSame)return;
  S47FxPass::Apply(C,S47FxPass::SmokeFrame(S));
  SmokeWas[Which]=S;bSmokeSet[Which]=true;
  if(!C->IsActive()){C->SetVisibility(true);C->Activate(true);}
 };
 Smoke(0,ColumnFx.Get(),Column(L,In.WindUE,In.Tier));
 Smoke(1,TrailFx.Get(),Shape.bFurrow?Trail(L,In.WindUE,In.Tier):S47FxPass::FSmoke{});
 if(UNiagaraComponent* C=RootFx.Get())
 {
  // Tom's chimney smoke at the column's root while it is a column (not for the next day's wisps).
  const bool bOn=L.Smoke>.5&&In.Tier!=S47FxPass::ETier::Low;
  if(bOn&&!C->IsActive()){C->SetVisibility(true);C->Activate(true);}
  else if(!bOn&&C->IsActive())C->Deactivate();
 }
 // Now and then it arcs from what is buried (blue-white, a flash on the ground, a crackle), or a coal pops.
 float Flash=0;
 if(In.T-FlashAt<FlashS&&!In.bCalm)Flash=FlashLm*float(FMath::Square(1.-(In.T-FlashAt)/FlashS))*(FMath::Fmod(In.T*31.,1.)<.3?.4f:1.f);
 if(Flash>0||bFlashOn){SetLamp(FlashLamp.Get(),Flash);bFlashOn=Flash>0;}
 if(L.Sparks<=.02){NextSpark=-1;return;}
 if(NextSpark<0||NextSpark>In.T+40)NextSpark=In.T+SparkGap(L.Sparks,FMath::FRand())*.5;
 if(In.T<NextSpark)return;
 NextSpark=In.T+SparkGap(L.Sparks,FMath::FRand());
 const bool bArc=Coals.IsEmpty()||FMath::FRand()<.65f;
 const FVector At=bArc?ArcAt:Coals[FMath::RandHelper(Coals.Num())];
 if(UNiagaraComponent* C=SparkFx.Get())
 {
  // Thrown up and a little downwind; they fall back and bounce on the ground they came out of (its own height: 0, a hand under).
  const FVector Lean=In.WindUE.GetSafeNormal2D()*.35;
  C->SetWorldLocation(S47Three::ToUE(At));
  C->SetVariableInt(TEXT("User.SparkCount"),SparkCount(In.Tier,bArc,In.bCalm));
  C->SetVariableLinearColor(TEXT("User.SparkColor"),bArc?ArcCol:PopCol);
  C->SetVariableVec3(TEXT("User.Direction"),FVector(Lean.X+FMath::FRandRange(-.3f,.3f),Lean.Y+FMath::FRandRange(-.3f,.3f),1.));
  C->SetVariableFloat(TEXT("User.GroundZ"),-8.f);
  C->SetRandomSeedOffset(++Fired*7919);C->SetVisibility(true);C->Activate(true);
 }
 if(bArc)FlashAt=In.T;
 Out.bSpark=true;Out.bArc=bArc;Out.At=At;
}

void FS47ImpactSiteFx::Hide()
{
 if(bFx)StopFx();
 RestorePlants(); // (kept in Hidden: put away again, without going through the batches, when it is drawn again)
 PlantIn=0;
 if(!bVisible)return;
 for(auto& Row:Ism)for(auto& W:Row)if(UInstancedStaticMeshComponent* C=W.Get())C->SetVisibility(false);
 for(auto& W:Cards)if(UStaticMeshComponent* C=W.Get())C->SetVisibility(false);
 bVisible=false;
}

FString FS47ImpactSiteFx::Report() const
{
 using namespace S47ImpactSite;
 if(!bVisible)return TEXT("impact site: not drawn");
 const auto On=[](const TWeakObjectPtr<UNiagaraComponent>& C){return C.IsValid()&&C->IsActive();};
 return FString::Printf(TEXT("impact site %s, %.1f h old (%s): %d pieces, %d scorch cards, heat %.2f, smoke %.2f, sparks %.2f, glass %.2f; effects %s (column %s, trail %s, root %s, %d bursts), %d plants shrunk away"),
  *LaidKey,LastAge/3600.,PhaseName(PhaseOf(LastAge)),Laid,CardsUsed,Last.Heat,Last.Smoke,Last.Sparks,Last.Glass,bFx?TEXT("on"):TEXT("off (far, or cold)"),
  On(ColumnFx)?TEXT("on"):TEXT("off"),On(TrailFx)?TEXT("on"):TEXT("off"),On(RootFx)?TEXT("on"):TEXT("off"),Fired,Hidden.Num());
}

// ---------------------------------------------------------------- the self-test

bool S47ImpactSite::SelfTest(TArray<FString>& Lines)
{
 using namespace S47ImpactLocal;
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s impact site: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 const double Hr=3600.;
 // The phases by age.
 {
  const bool bPhase=PhaseOf(0)==EPhase::Fresh&&PhaseOf(1*Hr)==EPhase::Fresh&&PhaseOf(7.9*Hr)==EPhase::Fresh&&PhaseOf(8*Hr)==EPhase::Cooling&&PhaseOf(14*Hr)==EPhase::Cooling
   &&PhaseOf(29.9*Hr)==EPhase::Cooling&&PhaseOf(30*Hr)==EPhase::Cold&&PhaseOf(3*86400.)==EPhase::Cold&&PhaseOf(-5)==EPhase::Fresh&&PhaseOf(NAN)==EPhase::Cold;
  Check(bPhase,TEXT("fresh the night it came down (to 8 h), cooling the next day and evening (to 30 h), cold after; a clock that cannot be read is cold"));
  const FLevels New=LevelsOf(0),Hour=LevelsOf(1*Hr),Late=LevelsOf(6*Hr),Morning=LevelsOf(10*Hr),Evening=LevelsOf(22*Hr),Days=LevelsOf(3*86400.),Week=LevelsOf(MarkLastS);
  Check(New.Heat==1&&New.Smoke==1&&New.Sparks==1&&New.Glass==1&&Hour.Heat==1&&Hour.Sparks==1&&Late.Heat>0&&Late.Heat<.5&&Late.Sparks>0&&Late.Sparks<1&&Late.Smoke>.3,
   FString::Printf(TEXT("fresh: coals, a column, arcs and clean glass; six hours on the coals are low (%.2f), it arcs less (%.2f) and still smokes (%.2f)"),Late.Heat,Late.Sparks,Late.Smoke));
  Check(Morning.Heat==0&&Morning.Sparks==0&&Morning.Smoke>0&&Morning.Smoke<=.3&&Evening.Smoke>0&&Evening.Smoke<Morning.Smoke&&Morning.Glass==1&&Evening.Glass==1,
   FString::Printf(TEXT("cooling: the coals out, no arcs, wisps only (%.2f in the morning, %.2f by the evening), the glass still clean"),Morning.Smoke,Evening.Smoke));
  Check(Days.Heat==0&&Days.Smoke==0&&Days.Sparks==0&&Days.Glass>=.35&&Days.Glass<1&&Days.Scar>=.75&&Week.Scar>=.75&&Week.Scar<=Days.Scar,
   FString::Printf(TEXT("cold: only the scar and the marks, the glass dusted over (%.2f), the scorch greyed a little (%.2f, %.2f at a week)"),Days.Glass,Days.Scar,Week.Scar));
  bool bDown=true;FLevels Was=LevelsOf(0);
  for(double H=.25;H<=170;H+=.25){const FLevels L=LevelsOf(H*Hr);bDown&=L.Heat<=Was.Heat+1e-9&&L.Smoke<=Was.Smoke+1e-9&&L.Sparks<=Was.Sparks+1e-9&&L.Glass<=Was.Glass+1e-9&&L.Scar<=Was.Scar+1e-9;Was=L;}
  Check(bDown,TEXT("nothing comes back: every level only falls with the hours"));
  Check(FMath::IsNearlyEqual(AgeOf(5000+2*Hr,5000+MarkLastS),2*Hr)&&AgeOf(4000,5000+MarkLastS)==0&&PhaseOf(AgeOf(NAN,1))==EPhase::Cold,
   TEXT("its age is read off the site's own clock (it lies seven days from when it came down), never negative"));
 }
 // The shapes, and what is laid.
 {
  const FShape Fall=ShapeOf(TEXT("fall")),Col=ShapeOf(TEXT("column")),Rise=ShapeOf(TEXT("rise"));
  Check(Fall.bCrater&&Fall.bFurrow&&Fall.bHeat&&!Col.bCrater&&!Col.bFurrow&&Col.bHeat&&!Rise.bHeat&&Layout(3,Rise).IsEmpty()&&!Burnt(Rise,0,0),
   TEXT("the fall has the hollow and the gouge, the column only its heat, the rise (stones turned over) is left as it was"));
  bool bCount=true,bSame=true,bRim=true,bOpen=true,bBerm=true,bClear=true,bCoals=true,bGlass=true,bLow=true;
  for(int32 Seed=1;Seed<=30;++Seed)
  {
   const TArray<FPiece> A=Layout(Seed,Fall),B=Layout(Seed,Fall);
   bCount&=A.Num()>=220&&A.Num()<=MaxPieces&&Layout(Seed,Col).Num()>=20&&Layout(Seed,Col).Num()<=60;
   int32 Ahead=0,Mouth=0,Left=0,Right=0,Embers=0,Glass=0;double RimTop=0,BermNear=0,BermFar=0;
   for(int32 I=0;I<A.Num();++I)
   {
    const FPiece& P=A[I];
    bSame&=B.IsValidIndex(I)&&B[I].At.Equals(P.At)&&B[I].Size.Equals(P.Size)&&B[I].Tone==P.Tone;
    const double Rr=FMath::Sqrt(P.At.X*P.At.X+P.At.Z*P.At.Z);
    const bool bMound=P.Tone==ETone::Pale&&!P.bCube&&P.Size.Z>=1.;
    if(bMound&&Rr<PitM+.5&&P.At.Z<-1.){++Ahead;RimTop=FMath::Max(RimTop,P.At.Y+P.Size.Y*.5);}
    if(bMound&&Rr<PitM+.5&&P.At.Z>2.45&&FMath::Abs(P.At.X)<.8)++Mouth;
    if(bMound&&P.At.Z>3&&FMath::Abs(P.At.X)<2){(P.At.X<0?Left:Right)++;if(P.At.Z<7)BermNear=FMath::Max(BermNear,P.Size.Y);else if(P.At.Z>13)BermFar=FMath::Max(BermFar,P.Size.Y);}
    // nothing pale in the middle of the hollow or down the middle of the gouge: they are burnt bare
    if(P.Tone==ETone::Pale)bClear&=Rr>PitM-.6&&!(P.At.Z>3&&FMath::Abs(P.At.X)<.3);
    if(IsEmber(P.Tone)){++Embers;bLow&=P.Size.GetMax()<=.12&&P.At.Y<.12;}
    if(P.Tone==ETone::Glass){++Glass;bLow&=P.Size.Y<=.07;}
    bLow&=P.At.Y+P.Size.GetMax()*.5<1.3; // nothing stands up: it is ground
   }
   bRim&=Ahead>=8&&RimTop>=.2&&RimTop<=.75;bOpen&=Mouth==0;bBerm&=Left>=12&&Right>=12&&BermFar>0&&BermNear>BermFar;
   bCoals&=Embers>=30&&Embers<=80;bGlass&=Glass>=10&&Glass<=20;
  }
  Check(bCount&&bSame,FString::Printf(TEXT("a few hundred pieces and never over %d, the same every time for a seed"),MaxPieces));
  Check(bRim&&bOpen,TEXT("the hollow has a raised rim of thrown caliche (20 to 75 cm) ahead of where the thing stopped, and is open where the gouge comes in"));
  Check(bBerm&&bClear,TEXT("the gouge has a berm either side, higher toward the hollow, and nothing pale lies in the burnt middle of either"));
  Check(bCoals&&bGlass&&bLow,TEXT("coals (30 to 80, small) and fused glass (flat) lie in it, and nothing stands up off the ground"));
  // burnt bare: the middle (where the creosote stood), the whole gouge, not the land beside it; and the squares cover it any way round
  bool bBare=Burnt(Fall,0,0)&&Burnt(Fall,3.5,-2.5)&&Burnt(Fall,1.5,12)&&Burnt(Fall,0,FurrowM)&&!Burnt(Fall,6,10)&&!Burnt(Fall,0,-6)&&!Burnt(Fall,0,FurrowM+3)&&Burnt(Col,2,2)&&!Burnt(Col,4,0);
  bool bSquares=true;
  for(const double Rot:{0.,.5,UE_DOUBLE_PI/4.,1.2})for(double Z=0;Z<=FurrowM;Z+=.5)for(double X=-1.4;X<=1.4;X+=.7)
  {
   bool bIn=false;
   for(const FVector& Sq:BurnSquares(Fall))
   {
    const double Dx=X-Sq.X,Dz=Z-Sq.Y,Lx=Dx*FMath::Cos(Rot)+Dz*FMath::Sin(Rot),Lz=-Dx*FMath::Sin(Rot)+Dz*FMath::Cos(Rot);
    bIn|=FMath::Abs(Lx)<=Sq.Z&&FMath::Abs(Lz)<=Sq.Z;
   }
   bSquares&=bIn;
  }
  Check(bBare&&bSquares,TEXT("no bush in it: the hollow, its rim and the whole gouge are burnt bare (the land beside them is not), and the ground cover's squares cover that whichever way they are turned"));
 }
 // Smoke, sparks and glow: capped, off when cold or far, leaning with the wind.
 {
  using S47FxPass::ETier;
  const FVector Wind(360,0,0);
  const FLevels New=LevelsOf(0),Morning=LevelsOf(10*Hr),Days=LevelsOf(3*86400.);
  const S47FxPass::FSmoke C0=Column(New,Wind,ETier::High),C1=Column(Morning,Wind,ETier::High),C2=Column(Days,Wind,ETier::High),CLow=Column(New,Wind,ETier::Low),T0=Trail(New,Wind,ETier::High),Still=Column(New,FVector::ZeroVector,ETier::High);
  const double Puffs=C0.Rate*C0.Life+T0.Rate*T0.Life;
  Check(C0.Rate>0&&C1.Rate>0&&C1.Rate<C0.Rate*.5&&C1.Color.A<C0.Color.A*.6&&C2.Rate==0&&Trail(Days,Wind,ETier::High).Rate==0&&CLow.Rate<C0.Rate&&Puffs<=MaxPuffs,
   FString::Printf(TEXT("a column when fresh (%.0f puffs alive at most, under %d), thin pale wisps the next day (%.1f a second against %.1f), none when cold; fewer on Low"),Puffs,MaxPuffs,C1.Rate,C0.Rate));
  Check(C0.Velocity.X>100&&C0.Velocity.X<C0.Rise*3&&FMath::IsNearlyZero(C0.Velocity.Y)&&Still.Velocity.IsNearlyZero()&&Column(New,FVector(9000,0,0),ETier::High).Velocity.Size()<=260.1,
   TEXT("the smoke leans the way the wind goes, slower than the wind, straight up in still air, never laid flat by a gale"));
  bool bGap=SparkGap(0,.5)<0&&SparkGap(.01,.5)<0;
  for(double Uu=0;Uu<=1;Uu+=.1){const double Full=SparkGap(1,Uu),Dying=SparkGap(.1,Uu);bGap&=Full>=2&&Full<=7&&Dying>Full&&Dying<=27;}
  Check(bGap&&SparkCount(ETier::High,true,false)<=MaxSparks&&SparkCount(ETier::Low,true,false)<SparkCount(ETier::High,true,false)&&SparkCount(ETier::High,false,false)<SparkCount(ETier::High,true,false)
   &&SparkCount(ETier::High,true,true)<SparkCount(ETier::High,true,false)&&SparkCount(ETier::Low,false,true)>=2,
   FString::Printf(TEXT("it arcs every 2 to 7 s at full heat and slower as it dies, never when cold; %d sparks at most, fewer on Low, for a coal's pop and in calm mode"),MaxSparks));
  double Peak=0;for(double T=0;T<20;T+=.05)Peak=FMath::Max(Peak,double(GlowLumens(1,T)));
  Check(Peak<=GlowLm+.01&&Peak>GlowLm*.8&&GlowLumens(0,3)==0&&GlowLumens(.5,3)<GlowLumens(1,3)&&FlashLm<=600,
   FString::Printf(TEXT("the glow is low and local (%.0f lumens at most, the arc's flash %.0f, no shadows; the ring's coal lamps are 40) and goes out with the coals"),Peak,double(FlashLm)));
  Check(FxOn(false,250)&&!FxOn(false,320)&&FxOn(true,320)&&!FxOn(true,345)&&!FxOn(true,NAN),TEXT("the effects start within 300 m and stop past 340 m: none for a site nobody is near"));
 }
 // The maps.
 {
  const FColor Mid=ScorchTexel(.5,.5),Ring=ScorchTexel(.5+.2,.5),Corner=ScorchTexel(.02,.02);
  bool bEdge=true;int32 Soft=0;double Lo=1,Hi=0;
  for(int32 I=0;I<MapW;++I){bEdge&=ScorchTexel((I+.5)/MapW,.5/MapH).A==0&&ScorchTexel(.5/MapW,(I+.5)/MapH).A==0&&FurrowTexel(.5/MapW,(I+.5)/MapH).A==0&&FurrowTexel(1-.5/MapW,(I+.5)/MapH).A==0;}
  // ragged: the radius at which it has faded to half differs round it
  for(int32 K=0;K<48;++K)
  {
   const double A=K*2.*UE_DOUBLE_PI/48.;double Half=0;
   for(double Rr=0;Rr<1;Rr+=.01){const FColor C=ScorchTexel(.5+.5*Rr*FMath::Cos(A),.5+.5*Rr*FMath::Sin(A));if(C.A>127)Half=Rr;if(C.A>20&&C.A<235)++Soft;}
   Lo=FMath::Min(Lo,Half);Hi=FMath::Max(Hi,Half);
  }
  Check(Mid.A>200&&Mid.R<45&&Ring.R>Mid.R+25&&Corner.A==0&&bEdge&&Hi-Lo>.06&&Lo>.25&&Soft>48*6,
   FString::Printf(TEXT("the scorch: black in the middle (%d), an ash ring in it (%d), a soft ragged rayed edge (half strength at %.2f to %.2f of the card), nothing at the card's edge"),Mid.R,Ring.R,Lo,Hi));
  bool bJoin=true,bBand=true;
  for(int32 I=0;I<MapW;++I)
  {
   const double Uu=(I+.5)/MapW;const FColor A=FurrowTexel(Uu,0),B=FurrowTexel(Uu,1);
   bJoin&=FMath::Abs(int32(A.A)-int32(B.A))<=2&&FMath::Abs(int32(A.R)-int32(B.R))<=2;
  }
  for(int32 J=0;J<MapH;++J)bBand&=FurrowTexel(.5,(J+.5)/MapH).A>170;
  Check(bJoin&&bBand,TEXT("the gouge's scorch is a band along the card that meets itself end to end, so that the cards join"));
 }
 // Without a world nothing is drawn and nothing breaks.
 {
  FS47ImpactSiteFx Fx;FS47ImpactSiteFx::FIn In;FS47ImpactSiteFx::FOut Out;In.Key=TEXT("t");In.Variant=TEXT("fall");
  Fx.Show(In,Out);Fx.Hide();
  Check(Fx.Pieces()==0&&!Out.bSpark,TEXT("without an area to lay it in, nothing is drawn"));
 }
 return OK;
}
