// ARRAY-MINI-20261120: the repair jobs done by hand, drawn as the open junction box and put in the world (S47ArrayMini.h has the rules).
#include "S47FreeformWorld.h"
#include "S47ArrayMini.h"
#include "S47ArrayWork.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Audio.h"
#include "S47UI.h"
#include "S47HUD.h"
#include "S47Kit.h"
#include "S47Theme.h"
#include "SS47Widgets.h"
#include "S47Noise.h"
#include "S47Web.h"
#include "S47Story.h"
#include "S47CabinetZoom.h"
#include "S47Three.h"
#include "Components/PrimitiveComponent.h"
#include "S47Walker.h"
#include "S47World.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Layout/SBox.h"
#include "Rendering/DrawElements.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Containers/Ticker.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SOverlay.h"
#include "Textures/SlateShaderResource.h"

namespace S47ArrayMiniWorldLocal
{
 using S47ArrayMini::FGame;
 using S47ArrayMini::EGame;
 constexpr float ArmScale=1.25f; // the panels' own scale (S47Kit's PX)
#include "S47ArrayMiniAtlas.inl"

 // What the box is drawn with: canvas units in, the widget's own units out; every piece on its own layer, in the order drawn.
 struct FArmPaint
 {
  FSlateWindowElementList& Out;const FGeometry& G;int32 L;float S;FVector2f Off;
  FVector2f P(double X,double Y) const{return FVector2f(float(X)*S,float(Y)*S)+Off;}
  static FLinearColor Css(uint32 Rgb,float A=1.f){return S47Kit::Css(Rgb,A);}
  void Rect(double X0,double Y0,double X1,double Y1,const FLinearColor& C){S47Theme::Fill(Out,++L,G,P(X0,Y0),FVector2f(float(X1-X0)*S,float(Y1-Y0)*S),C);}
  void Rect(const FBox2D& B,const FLinearColor& C){Rect(B.Min.X,B.Min.Y,B.Max.X,B.Max.Y,C);}
  // top to bottom, and the shadow a part throws on the plate (the lamp is over the left shoulder)
  void Grad(double X0,double Y0,double X1,double Y1,const FLinearColor& Top,const FLinearColor& Bottom){S47Theme::Gradient(Out,++L,G,P(X0,Y0),FVector2f(float(X1-X0)*S,float(Y1-Y0)*S),{{0.f,Top},{1.f,Bottom}},false);}
  void Shade(double X0,double Y0,double X1,double Y1,double By=6){Rect(X0+By,Y0+By*1.2,X1+By,Y1+By*1.2,FLinearColor(0,0,0,.4f));}
  void Shade(const FBox2D& B,double By=6){Shade(B.Min.X,B.Min.Y,B.Max.X,B.Max.Y,By);}
  void Line(double X0,double Y0,double X1,double Y1,const FLinearColor& C,double Th=2){FSlateDrawElement::MakeLines(Out,++L,G.ToPaintGeometry(),TArray<FVector2f>{P(X0,Y0),P(X1,Y1)},ESlateDrawEffect::None,C,true,float(Th)*S);}
  void Frame(const FBox2D& B,const FLinearColor& C,double Th=2,double Grow=0)
  {
   const double X0=B.Min.X-Grow,Y0=B.Min.Y-Grow,X1=B.Max.X+Grow,Y1=B.Max.Y+Grow;
   FSlateDrawElement::MakeLines(Out,++L,G.ToPaintGeometry(),TArray<FVector2f>{P(X0,Y0),P(X1,Y0),P(X1,Y1),P(X0,Y1),P(X0,Y0)},ESlateDrawEffect::None,C,true,float(Th)*S);
  }
  // a filled convex shape, as one fan
  void Poly(const TArray<FVector2D>& Pts,const FLinearColor& C)
  {
   if(Pts.Num()<3||!FSlateApplication::IsInitialized())return;
   const FSlateRenderTransform& T=G.GetAccumulatedRenderTransform();const FColor Col=C.ToFColor(true);
   TArray<FSlateVertex> Verts;TArray<SlateIndex> Idx;
   for(const FVector2D& Pt:Pts)Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(T,P(Pt.X,Pt.Y),FVector2f::ZeroVector,Col));
   for(int32 I=1;I+1<Pts.Num();++I){Idx.Add(0);Idx.Add(SlateIndex(I));Idx.Add(SlateIndex(I+1));}
   const FSlateResourceHandle Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")));
   FSlateDrawElement::MakeCustomVerts(Out,++L,Handle,Verts,Idx,nullptr,0,0);
  }
  void Disc(double X,double Y,double R,const FLinearColor& C,int32 Sides=22,double Turn=0)
  {
   TArray<FVector2D> Pts;for(int32 I=0;I<Sides;++I){const double A=Turn+2*UE_DOUBLE_PI*I/Sides;Pts.Add(FVector2D(X+FMath::Cos(A)*R,Y+FMath::Sin(A)*R));}
   Poly(Pts,C);
  }
  void Ring(double X,double Y,double R,const FLinearColor& C,double Th=2,double From=0,double To=2*UE_DOUBLE_PI)
  {
   TArray<FVector2f> Pts;const int32 N=FMath::Max(4,int32(FMath::Abs(To-From)*R/9.));
   for(int32 I=0;I<=N;++I){const double A=FMath::Lerp(From,To,double(I)/N);Pts.Add(P(X+FMath::Cos(A)*R,Y+FMath::Sin(A)*R));}
   FSlateDrawElement::MakeLines(Out,++L,G.ToPaintGeometry(),MoveTemp(Pts),ESlateDrawEffect::None,C,true,float(Th)*S);
  }
  // a turned rectangle: its middle, half sizes, and the turn in radians
  void Turned(double X,double Y,double Hw,double Hh,double A,const FLinearColor& C)
  {
   const double Co=FMath::Cos(A),Si=FMath::Sin(A);TArray<FVector2D> Pts;
   for(const FVector2D& Q:{FVector2D(-Hw,-Hh),FVector2D(Hw,-Hh),FVector2D(Hw,Hh),FVector2D(-Hw,Hh)})Pts.Add(FVector2D(X+Q.X*Co-Q.Y*Si,Y+Q.X*Si+Q.Y*Co));
   Poly(Pts,C);
  }
  void Path(const TArray<FVector2D>& Pts,const FLinearColor& C,double Th,const FVector2D& By=FVector2D::ZeroVector)
  {
   TArray<FVector2f> Q;Q.Reserve(Pts.Num());for(const FVector2D& Pt:Pts)Q.Add(P(Pt.X+By.X,Pt.Y+By.Y));
   FSlateDrawElement::MakeLines(Out,++L,G.ToPaintGeometry(),MoveTemp(Q),ESlateDrawEffect::None,C,true,float(Th)*S);
  }
  // a piece of a texture: its middle and half sizes on the canvas, turned by Turn (radians, clockwise) about Pivot; Uv in 0 to 1
  void Quad(const FSlateResourceHandle& H,const FBox2f& Uv,const FVector2D& Mid,const FVector2D& Half,const FLinearColor& Tint=FLinearColor::White,double Turn=0,const FVector2D* Pivot=nullptr)
  {
   if(!H.IsValid())return;
   const FSlateRenderTransform& T=G.GetAccumulatedRenderTransform();const FColor Col=Tint.ToFColor(true);
   const FSlateShaderResourceProxy* Pr=H.GetResourceProxy();const FVector2f U0=Pr?FVector2f(Pr->StartUV):FVector2f::ZeroVector,Us=Pr?FVector2f(Pr->SizeUV):FVector2f(1.f,1.f);
   const FVector2D Pv=Pivot?*Pivot:Mid;const double Co=FMath::Cos(Turn),Si=FMath::Sin(Turn);
   const FVector2D Cn[4]={FVector2D(-1,-1),FVector2D(1,-1),FVector2D(1,1),FVector2D(-1,1)};
   const FVector2f Uvs[4]={FVector2f(Uv.Min.X,Uv.Min.Y),FVector2f(Uv.Max.X,Uv.Min.Y),FVector2f(Uv.Max.X,Uv.Max.Y),FVector2f(Uv.Min.X,Uv.Max.Y)};
   TArray<FSlateVertex> Verts;TArray<SlateIndex> Idx={0,1,2,0,2,3};
   for(int32 I=0;I<4;++I){const FVector2D Q=Mid+Cn[I]*Half-Pv;const FVector2D R=Pv+FVector2D(Q.X*Co-Q.Y*Si,Q.X*Si+Q.Y*Co);Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(T,P(R.X,R.Y),U0+Uvs[I]*Us,Col));}
   FSlateDrawElement::MakeCustomVerts(Out,++L,H,Verts,Idx,nullptr,0,0);
  }
  // the flashlight: dark over the canvas but for a pool of light round At (one mesh, the dark in its corners)
  void Vignette(const FVector2D& At,double R0,double R1,float Deep)
  {
   if(!FSlateApplication::IsInitialized())return;
   const FSlateRenderTransform& T=G.GetAccumulatedRenderTransform();constexpr int32 Nx=24,Ny=14;
   TArray<FSlateVertex> Verts;TArray<SlateIndex> Idx;Verts.Reserve((Nx+1)*(Ny+1));
   for(int32 Y=0;Y<=Ny;++Y)for(int32 X=0;X<=Nx;++X)
   {
    const FVector2D Q(S47ArrayMini::CanvasW*X/Nx,S47ArrayMini::CanvasH*Y/Ny);const double U=FMath::Clamp((FVector2D::Distance(Q,At)-R0)/(R1-R0),0.,1.);
    Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(T,P(Q.X,Q.Y),FVector2f::ZeroVector,FLinearColor(0,0,0,float(U*U*(3-2*U))*Deep).ToFColor(true)));
   }
   for(int32 Y=0;Y<Ny;++Y)for(int32 X=0;X<Nx;++X){const int32 A=Y*(Nx+1)+X,B=A+1,C2=A+Nx+1,D2=C2+1;for(const int32 V:{A,B,D2,A,D2,C2})Idx.Add(SlateIndex(V));}
   const FSlateResourceHandle Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")));
   FSlateDrawElement::MakeCustomVerts(Out,++L,Handle,Verts,Idx,nullptr,0,0);
  }
  // the corners of a box (where the hand is, on the photograph)
  void Brackets(const FBox2D& B,const FLinearColor& C,double Th=2.5,double Len=13)
  {
   const double X0=B.Min.X,Y0=B.Min.Y,X1=B.Max.X,Y1=B.Max.Y;
   Path({FVector2D(X0,Y0+Len),FVector2D(X0,Y0),FVector2D(X0+Len,Y0)},C,Th);Path({FVector2D(X1-Len,Y0),FVector2D(X1,Y0),FVector2D(X1,Y0+Len)},C,Th);
   Path({FVector2D(X1,Y1-Len),FVector2D(X1,Y1),FVector2D(X1-Len,Y1)},C,Th);Path({FVector2D(X0+Len,Y1),FVector2D(X0,Y1),FVector2D(X0,Y1-Len)},C,Th);
  }
  // an embossed label tape stuck there: centred on X, its top at Y
  void Dymo(const FString& Str,double X,double Y,double Px=13,const FLinearColor& Tape=FLinearColor(.012f,.012f,.014f,.96f),const FLinearColor& Ink=FLinearColor(.84f,.83f,.76f))
  {
   const FSlateFontInfo Font=S47Style::Mono(float(Px)*S);FVector2D M(Px*Str.Len()*.6*S,Px*1.3*S);
   if(FSlateApplication::IsInitialized())M=FVector2D(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Str,Font));
   const double W=M.X/S,H=M.Y/S;
   Rect(X-W*.5-5,Y+2,X+W*.5+9,Y+H+7,FLinearColor(0,0,0,.4f));Rect(X-W*.5-7,Y,X+W*.5+7,Y+H+5,Tape);
   Line(X-W*.5-7,Y+1,X+W*.5+7,Y+1,FLinearColor(1,1,1,.14f),1);
   Text(Str,X,Y+2.5,Px,Ink,1);
  }
  // text with its top left at X,Y; Align 0 left, 1 centred on X, 2 right at X. Px in canvas units (the player's text size and floor apply).
  void Text(const FString& Str,double X,double Y,double Px,const FLinearColor& C,int32 Align=0)
  {
   const FSlateFontInfo Font=S47Style::Mono(float(Px)*S);FVector2f At=P(X,Y);
   if(Align!=0&&FSlateApplication::IsInitialized()){const float W=float(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Str,Font).X);At.X-=Align==1?W*.5f:W;}
   FSlateDrawElement::MakeText(Out,++L,G.ToPaintGeometry(FSlateLayoutTransform(At)),Str,Font,ESlateDrawEffect::None,C);
  }
 };
 const FLinearColor ArmBrass(.42f,.30f,.09f),ArmSteel(.36f,.37f,.36f),ArmDark(.012f,.012f,.011f),ArmPlate(.055f,.062f,.05f),ArmCream(.60f,.56f,.44f),ArmAmber(1.f,.62f,.16f),ArmCopper(.72f,.36f,.14f);

 // a relay seen from above: its case, the eight pin marks, the key notch on side Rot (0 up, 1 right, 2 down, 3 left)
 void ArmRelay(FArmPaint& D,double X,double Y,double Half,int32 Rot,bool bBurnt)
 {
  D.Rect(X-Half,Y-Half,X+Half,Y+Half,bBurnt?FLinearColor(.07f,.045f,.03f):ArmCream);
  D.Frame(FBox2D(FVector2D(X-Half,Y-Half),FVector2D(X+Half,Y+Half)),ArmDark,2);
  if(bBurnt){for(int32 I=0;I<5;++I)D.Line(X-Half+8+I*Half*.36,Y-Half+6,X-Half+2+I*Half*.4,Y+Half*.2+I*5,FLinearColor(.008f,.006f,.005f,.9f),5);D.Text(TEXT("BURNT"),X,Y+Half*.35,15,FLinearColor(.5f,.3f,.2f),1);}
  else{D.Rect(X-Half*.55,Y-Half*.3,X+Half*.55,Y+Half*.3,FLinearColor(.75f,.72f,.6f));D.Text(TEXT("K-24V"),X,Y-10,15,ArmDark,1);}
  static const FVector2D Side[4]={FVector2D(0,-1),FVector2D(1,0),FVector2D(0,1),FVector2D(-1,0)};
  const FVector2D N=Side[Rot&3];const double Nx=X+N.X*(Half-7),Ny=Y+N.Y*(Half-7);
  D.Rect(Nx-(N.X==0?12:7),Ny-(N.Y==0?12:7),Nx+(N.X==0?12:7),Ny+(N.Y==0?12:7),bBurnt?FLinearColor(.2f,.1f,.05f):FLinearColor(.9f,.25f,.1f));
 }
 // a hex bolt head
 void ArmBolt(FArmPaint& D,double X,double Y,bool bIn,bool bBright)
 {
  D.Disc(X,Y,25,FLinearColor(.02f,.02f,.02f));
  if(!bIn){D.Disc(X,Y,11,FLinearColor(.002f,.002f,.002f));D.Ring(X,Y,13,FLinearColor(.12f,.12f,.11f),2);return;}
  D.Disc(X,Y,20,bBright?FLinearColor(.5f,.5f,.47f):FLinearColor(.24f,.22f,.19f),6,.3);
  D.Disc(X,Y,8,bBright?FLinearColor(.3f,.3f,.28f):FLinearColor(.13f,.11f,.09f),6,.3);
 }

 void ArmDrawFuse(FArmPaint& D,const FGame& Gm)
 {
  D.Shade(85,96,800,318,8);D.Grad(85,96,800,318,FLinearColor(.02f,.017f,.014f),FLinearColor(.008f,.007f,.006f));D.Frame(FBox2D(FVector2D(85,96),FVector2D(800,318)),FLinearColor(.1f,.09f,.07f),3);
  D.Text(TEXT("CONTROL FUSES  3AG  2A  250V"),92,70,18,FLinearColor(.5f,.47f,.36f));
  for(int32 I=0;I<6;++I)
  {
   const FBox2D B=Gm.BoxOf(I);const double Cx=B.GetCenter().X;const uint8 St=Gm.Fuse[I];
   D.Rect(B.Min.X+6,B.Min.Y+4,B.Max.X-6,B.Max.Y-22,FLinearColor(.03f,.028f,.024f));
   D.Grad(Cx-28,B.Min.Y+10,Cx+28,B.Min.Y+34,FLinearColor(.55f,.4f,.13f),FLinearColor(.25f,.17f,.05f));D.Grad(Cx-28,B.Max.Y-52,Cx+28,B.Max.Y-28,FLinearColor(.55f,.4f,.13f),FLinearColor(.25f,.17f,.05f));
   if(St!=2)
   {
    const bool bNew=St==3;
    D.Rect(Cx-15,B.Min.Y+30,Cx+15,B.Max.Y-48,bNew?FLinearColor(.78f,.76f,.68f):FLinearColor(.5f,.47f,.38f));
    D.Rect(Cx-17,B.Min.Y+16,Cx+17,B.Min.Y+40,bNew?FLinearColor(.7f,.7f,.68f):ArmSteel);D.Rect(Cx-17,B.Max.Y-58,Cx+17,B.Max.Y-34,bNew?FLinearColor(.7f,.7f,.68f):ArmSteel);
    if(bNew)D.Rect(Cx-15,B.GetCenter().Y-18,Cx+15,B.GetCenter().Y-10,FLinearColor(.05f,.2f,.6f));
    else D.Line(Cx-9,B.Min.Y+48,Cx-9,B.Max.Y-66,FLinearColor(.2f,.18f,.13f,.6f),3); // the glass is sooty with age: nothing shows through
    D.Line(Cx+9,B.Min.Y+46,Cx+9,B.Max.Y-64,FLinearColor(1.f,1.f,.95f,.35f),2);D.Rect(Cx+11,B.Min.Y+30,Cx+15,B.Max.Y-48,FLinearColor(0,0,0,.25f));
   }
   D.Text(FString::Printf(TEXT("F%d"),I+1),Cx,B.Max.Y-20,18,FLinearColor(.6f,.56f,.42f),1);
   // what the tester said of it, chalked beside its number: a tick, or a cross
   if(Gm.Known[I]==1&&St!=3){D.Line(Cx+20,B.Max.Y-10,Cx+25,B.Max.Y-4,FLinearColor(.5f,.95f,.55f),3);D.Line(Cx+25,B.Max.Y-4,Cx+35,B.Max.Y-18,FLinearColor(.5f,.95f,.55f),3);}
   else if(Gm.Known[I]==2){D.Line(Cx+21,B.Max.Y-17,Cx+34,B.Max.Y-4,FLinearColor(1.f,.4f,.3f),3);D.Line(Cx+34,B.Max.Y-17,Cx+21,B.Max.Y-4,FLinearColor(1.f,.4f,.3f),3);}
  }
  // the tester's lamp, and its lead to the fuse it touches
  const bool bOn=Gm.Lamp>0&&Gm.bLampLit;
  if(Gm.Lamp>0&&Gm.LampAt>=0){const FVector2D To=Gm.BoxOf(Gm.LampAt).GetCenter();D.Line(845,150,To.X+18,To.Y-40,FLinearColor(.5f,.03f,.02f),4);D.Line(845,150,To.X+18,To.Y+38,FLinearColor(.01f,.01f,.01f),4);}
  D.Rect(815,105,875,235,FLinearColor(.03f,.03f,.028f));D.Frame(FBox2D(FVector2D(815,105),FVector2D(875,235)),FLinearColor(.2f,.19f,.15f),2);
  if(bOn)D.Disc(845,145,34,FLinearColor(1.f,.8f,.25f,.25f));
  D.Disc(845,145,20,bOn?FLinearColor(1.f,.85f,.35f):FLinearColor(.09f,.06f,.015f));D.Ring(845,145,21,FLinearColor(.3f,.28f,.2f),3);
  D.Text(TEXT("LAMP"),845,180,16,FLinearColor(.6f,.56f,.42f),1);
  static const TCHAR* const Names[3]={TEXT("TESTER"),TEXT("BARE HAND: PULL"),TEXT("NEW FUSE")};
  for(int32 T=0;T<3;++T)
  {
   const FBox2D B=Gm.BoxOf(S47ArrayMini::FuseTester+T);const bool bMine=Gm.Tool==(T==0?1:T==1?0:2);
   D.Shade(B);D.Rect(B,bMine?FLinearColor(.09f,.075f,.03f):FLinearColor(.022f,.024f,.02f));D.Frame(B,bMine?ArmAmber:FLinearColor(.16f,.16f,.13f),bMine?4:2);
   D.Text(Names[T],B.GetCenter().X,B.Min.Y+12,18,bMine?ArmAmber:FLinearColor(.6f,.58f,.48f),1);
   const double Cx=B.GetCenter().X,Cy=B.Max.Y-30;
   if(T==0){D.Rect(Cx-34,Cy-14,Cx+10,Cy+14,FLinearColor(.25f,.05f,.03f));D.Disc(Cx-14,Cy,8,FLinearColor(.5f,.4f,.1f));D.Line(Cx+10,Cy-6,Cx+48,Cy-14,FLinearColor(.5f,.03f,.02f),3);D.Line(Cx+10,Cy+6,Cx+48,Cy+14,FLinearColor(.01f,.01f,.01f),3);}
   else if(T==1){for(int32 F=0;F<4;++F)D.Rect(Cx-26+F*13,Cy-16,Cx-16+F*13,Cy+6,FLinearColor(.5f,.36f,.26f));D.Rect(Cx-28,Cy+2,Cx+24,Cy+18,FLinearColor(.5f,.36f,.26f));}
   else{D.Rect(Cx-30,Cy-8,Cx+30,Cy+8,FLinearColor(.78f,.76f,.68f));D.Rect(Cx-36,Cy-10,Cx-22,Cy+10,FLinearColor(.7f,.7f,.68f));D.Rect(Cx+22,Cy-10,Cx+36,Cy+10,FLinearColor(.7f,.7f,.68f));}
  }
 }
 void ArmDrawRelay(FArmPaint& D,const FGame& Gm)
 {
  // the breaker
  const FBox2D Br=Gm.BoxOf(S47ArrayMini::RelayBreaker);
  D.Shade(Br,8);D.Grad(Br.Min.X,Br.Min.Y,Br.Max.X,Br.Max.Y,FLinearColor(.03f,.03f,.034f),FLinearColor(.008f,.008f,.01f));D.Frame(Br,FLinearColor(.18f,.18f,.16f),3);
  D.Text(TEXT("ON"),Br.GetCenter().X,Br.Min.Y+8,20,Gm.bBreaker?FLinearColor(1.f,.3f,.2f):FLinearColor(.35f,.33f,.28f),1);
  D.Text(TEXT("OFF"),Br.GetCenter().X,Br.Max.Y-32,20,!Gm.bBreaker?FLinearColor(.5f,1.f,.55f):FLinearColor(.35f,.33f,.28f),1);
  D.Rect(Br.GetCenter().X-8,Br.Min.Y+50,Br.GetCenter().X+8,Br.Max.Y-50,FLinearColor(.002f,.002f,.002f));
  {const double Hy=Gm.bBreaker?Br.Min.Y+62:Br.Max.Y-122;D.Rect(Br.GetCenter().X-34,Hy,Br.GetCenter().X+34,Hy+60,Gm.bBreaker?FLinearColor(.5f,.06f,.03f):FLinearColor(.2f,.2f,.19f));D.Rect(Br.GetCenter().X-34,Hy+24,Br.GetCenter().X+34,Hy+34,FLinearColor(.02f,.02f,.02f,.6f));}
  D.Text(TEXT("BRANCH BREAKER"),Br.GetCenter().X,Br.Max.Y+8,17,FLinearColor(.6f,.56f,.42f),1);
  D.Disc(Br.GetCenter().X,Br.Min.Y-22,9,Gm.bBreaker?FLinearColor(1.f,.25f,.1f):FLinearColor(.08f,.02f,.01f));
  for(int32 I=0;I<Gm.Units;++I)
  {
   const FBox2D B=Gm.BoxOf(1+I);const FVector2D C=B.GetCenter();const uint8 St=Gm.Sock[I];
   D.Shade(B,8);D.Grad(B.Min.X,B.Min.Y,B.Max.X,B.Max.Y,FLinearColor(.045f,.047f,.04f),FLinearColor(.018f,.02f,.017f));D.Frame(B,FLinearColor(.14f,.14f,.12f),2);
   D.Rect(C.X-66,C.Y-66,C.X+66,C.Y+66,FLinearColor(.006f,.006f,.006f));
   // the socket's key, on its frame
   static const FVector2D Side[4]={FVector2D(0,-1),FVector2D(1,0),FVector2D(0,1),FVector2D(-1,0)};
   const FVector2D N=Side[Gm.SockKey[I]&3];const double Kx=C.X+N.X*74,Ky=C.Y+N.Y*74;
   D.Rect(Kx-(N.X==0?14:8),Ky-(N.Y==0?14:8),Kx+(N.X==0?14:8),Ky+(N.Y==0?14:8),FLinearColor(.95f,.75f,.1f));
   if(St==2){for(int32 Pn=0;Pn<8;++Pn)D.Disc(C.X-36+(Pn%4)*24,C.Y-14+(Pn/4)*28,6,ArmBrass,10);}
   else ArmRelay(D,C.X,C.Y,58,Gm.SockKey[I],St!=3);
   // the retaining clip: across the relay, or sprung up
   if(St==0||St==3)D.Line(C.X-70,C.Y,C.X+70,C.Y,FLinearColor(.55f,.55f,.52f),5);
   else D.Line(C.X-70,C.Y,C.X-40,C.Y-80,FLinearColor(.55f,.55f,.52f),5);
   D.Text(FString::Printf(TEXT("K%d"),I+1),C.X,B.Max.Y-24,18,FLinearColor(.6f,.56f,.42f),1);
  }
  const FBox2D Tr=Gm.BoxOf(S47ArrayMini::RelayTray);
  D.Shade(Tr);D.Rect(Tr,Gm.bHand?FLinearColor(.09f,.075f,.03f):FLinearColor(.022f,.024f,.02f));D.Frame(Tr,Gm.bHand?ArmAmber:FLinearColor(.16f,.16f,.13f),Gm.bHand?4:2);
  ArmRelay(D,Tr.Min.X+62,Tr.GetCenter().Y,44,Gm.bHand?Gm.HandRot:0,false);
  D.Text(Gm.bHand?TEXT("IN YOUR HAND"):TEXT("NEW RELAY"),Tr.Min.X+120,Tr.Min.Y+22,17,Gm.bHand?ArmAmber:FLinearColor(.6f,.58f,.48f));
  D.Text(Gm.bHand?TEXT("TURN IT"):TEXT("TAKE ONE"),Tr.Min.X+120,Tr.Min.Y+56,17,FLinearColor(.5f,.48f,.4f));
 }
 void ArmWire(FArmPaint& D,double X0,double Y0,double X1,double Y1,int32 Wire,double Th=11)
 {
  bool bStripe=false;const FLinearColor C=FGame::ColourOf(Wire,bStripe);
  D.Line(X0+2,Y0+4,X1+2,Y1+4,FLinearColor(0,0,0,.35f),Th);D.Line(X0,Y0,X1,Y1,FLinearColor(C.R*.4f,C.G*.4f,C.B*.4f),Th+3);D.Line(X0,Y0,X1,Y1,C,Th-1);
  if(bStripe){const double Len=FVector2D(X1-X0,Y1-Y0).Size();const int32 N=FMath::Max(1,int32(Len/26.));for(int32 I=0;I<N;++I){const double A=(I+.25)/N,B=(I+.6)/N;D.Line(FMath::Lerp(X0,X1,A),FMath::Lerp(Y0,Y1,A),FMath::Lerp(X0,X1,B),FMath::Lerp(Y0,Y1,B),FLinearColor(.85f,.85f,.8f),Th*.36);}}
 }
 void ArmDrawSplice(FArmPaint& D,const FGame& Gm)
 {
  D.Rect(20,60,62,380,FLinearColor(.008f,.008f,.008f));D.Rect(838,60,880,380,FLinearColor(.008f,.008f,.008f));
  D.Text(TEXT("FEED IN"),66,52,16,FLinearColor(.5f,.47f,.36f));D.Text(TEXT("TO THE DRIVES"),834,52,16,FLinearColor(.5f,.47f,.36f),2);
  for(int32 I=0;I<4;++I)
  {
   const FBox2D Lb=Gm.BoxOf(I),Rb=Gm.BoxOf(4+I);const double Yl=Lb.GetCenter().Y;
   ArmWire(D,62,Yl,238,Yl,Gm.WireL[I]);D.Rect(238,Yl-4,254,Yl+4,ArmCopper);
   ArmWire(D,662,Yl,838,Yl,Gm.WireR[I]);D.Rect(646,Yl-4,662,Yl+4,ArmCopper);
   if(Gm.PickL==I)D.Frame(Lb,ArmAmber,4);
   (void)Rb;
  }
  for(int32 I=0;I<4;++I)if(Gm.Join[I]>=0)
  {
   const double Yl=Gm.BoxOf(I).GetCenter().Y,Yr=Gm.BoxOf(4+Gm.Join[I]).GetCenter().Y;const FVector2D Jc=Gm.BoxOf(S47ArrayMini::SpliceJoint+I).GetCenter();
   ArmWire(D,250,Yl,Jc.X,Jc.Y,Gm.WireL[I],8);ArmWire(D,Jc.X,Jc.Y,650,Yr,Gm.WireR[Gm.Join[I]],8);
   if(Gm.Crimp[I]){D.Rect(Jc.X-24,Jc.Y-10,Jc.X+24,Jc.Y+10,FLinearColor(.42f,.43f,.42f));D.Line(Jc.X-10,Jc.Y-10,Jc.X-10,Jc.Y+10,FLinearColor(.1f,.1f,.1f),3);D.Line(Jc.X+10,Jc.Y-10,Jc.X+10,Jc.Y+10,FLinearColor(.1f,.1f,.1f),3);}
   else{D.Disc(Jc.X,Jc.Y,11,ArmCopper,10);for(int32 K=0;K<3;++K)D.Line(Jc.X-9+K*7,Jc.Y-9,Jc.X-3+K*7,Jc.Y+9,FLinearColor(.3f,.14f,.05f),2);}
  }
  const FBox2D Pw=Gm.BoxOf(S47ArrayMini::SplicePower);
  D.Rect(Pw,FLinearColor(.25f,.03f,.02f));D.Frame(Pw,FLinearColor(.02f,.02f,.02f),3);D.Text(TEXT("POWER ON"),Pw.GetCenter().X,Pw.Min.Y+18,18,FLinearColor(.95f,.9f,.8f),1);
  // the dish this feed drives, small, in the corner: it jerks the wrong way on a wrong pair
  D.Text(TEXT("DISH"),770,446,15,FLinearColor(.5f,.47f,.36f),1);
  {
   const double Cx=770,Cy=416,A=-.5+(Gm.Judder>0?-FMath::Sin(Gm.Age*46.)*.5*FMath::Min(1.,Gm.Judder):0.);
   D.Line(Cx,Cy+26,Cx,Cy+2,FLinearColor(.5f,.5f,.47f),4);D.Ring(Cx,Cy,24,Gm.Judder>0?FLinearColor(1.f,.4f,.2f):FLinearColor(.7f,.7f,.66f),4,A-1.1+UE_DOUBLE_PI,A+1.1+UE_DOUBLE_PI);
  }
 }
 void ArmDrawMotor(FArmPaint& D,const FGame& Gm)
 {
  static const FVector2D Bolts[4]={FVector2D(285,95),FVector2D(615,95),FVector2D(615,385),FVector2D(285,385)};
  const double Tilt=Gm.Bind>0?4.*FMath::Sin(Gm.Age*30.)*Gm.Bind:0;
  D.Shade(245,55,655,425,8);D.Grad(245,55,655,425,FLinearColor(.1f,.105f,.09f),FLinearColor(.04f,.043f,.037f));D.Frame(FBox2D(FVector2D(245,55),FVector2D(655,425)),FLinearColor(.02f,.02f,.018f),3);
  D.Line(Bolts[0].X,Bolts[0].Y,Bolts[2].X,Bolts[2].Y,FLinearColor(.5f,.47f,.3f,.1f),2);D.Line(Bolts[1].X,Bolts[1].Y,Bolts[3].X,Bolts[3].Y,FLinearColor(.5f,.47f,.3f,.1f),2);
  const double Mx=450+Tilt,My=240-Tilt*.6;
  if(Gm.Phase==2)
  {
   // the bare shaft: its key turned by the crank, and the slot the new motor's coupling has, straight up
   D.Disc(450,240,96,FLinearColor(.012f,.012f,.012f),30);D.Ring(450,240,96,FLinearColor(.2f,.2f,.18f),3);
   const bool bAt=FMath::Min(Gm.Shaft,360.-Gm.Shaft)<=S47ArrayMini::KeyWindow;
   D.Line(450-13,240-92,450-13,240-56,bAt?FLinearColor(.3f,1.f,.4f):FLinearColor(.9f,.75f,.1f),4);D.Line(450+13,240-92,450+13,240-56,bAt?FLinearColor(.3f,1.f,.4f):FLinearColor(.9f,.75f,.1f),4);
   D.Text(TEXT("SLOT"),450,112,15,bAt?FLinearColor(.3f,1.f,.4f):FLinearColor(.9f,.75f,.1f),1);
   D.Disc(450,240,34,FLinearColor(.45f,.45f,.43f),24);D.Disc(450,240,8,FLinearColor(.1f,.1f,.1f),10);
   const double A=FMath::DegreesToRadians(Gm.Shaft);
   D.Turned(450+FMath::Sin(A)*52,240-FMath::Cos(A)*52,9,22,A,bAt?FLinearColor(.3f,1.f,.4f):FLinearColor(.85f,.85f,.8f));
   D.Text(TEXT("NEW MOTOR: SET IT ON WHEN THE KEY STANDS AT THE SLOT"),450,348,16,FLinearColor(.6f,.58f,.48f),1);
  }
  else
  {
   const bool bNew=Gm.Phase==3;const FLinearColor Body=bNew?FLinearColor(.2f,.26f,.2f):FLinearColor(.075f,.04f,.025f);
   D.Disc(Mx,My,100,Body,30);D.Ring(Mx,My,100,FLinearColor(.02f,.02f,.02f),3);
   for(int32 I=-4;I<=4;++I)D.Line(Mx-86,My+I*19,Mx+86,My+I*19,bNew?FLinearColor(.12f,.16f,.12f):FLinearColor(.03f,.015f,.01f),5);
   D.Rect(Mx-52,My-16,Mx+52,My+16,bNew?FLinearColor(.75f,.72f,.6f):FLinearColor(.3f,.2f,.12f));
   D.Text(bNew?TEXT("RECOND."):TEXT("SEIZED"),Mx,My-11,18,ArmDark,1);
  }
  for(int32 I=0;I<4;++I)
  {
   const bool bIn=Gm.Phase==0?!Gm.Bolt[I]:Gm.Phase==3?Gm.Bolt[I]:false;
   ArmBolt(D,Bolts[I].X+(bIn?Tilt*.3:0),Bolts[I].Y,bIn,Gm.Phase==3);
   const int32 At=Gm.Bolt[I]?[&Gm,I]{for(int32 K=0;K<Gm.BoltCount;++K)if(Gm.BoltOrder[K]==I)return K+1;return 0;}():0;
   if(At>0)D.Text(FString::FromInt(At),Bolts[I].X+34,Bolts[I].Y-34,18,ArmAmber);
  }
  // the hand crank
  const FBox2D Cr=Gm.BoxOf(S47ArrayMini::MotorCrank);const FVector2D Cc=Cr.GetCenter();const bool bLive=Gm.Phase==2;
  D.Ring(Cc.X,Cc.Y,58,bLive?FLinearColor(.5f,.5f,.47f):FLinearColor(.16f,.16f,.15f),7);D.Disc(Cc.X,Cc.Y,13,bLive?FLinearColor(.4f,.4f,.38f):FLinearColor(.14f,.14f,.13f),12);
  {const double A=FMath::DegreesToRadians(Gm.Shaft*3.);const double Hx=Cc.X+FMath::Sin(A)*58,Hy=Cc.Y-FMath::Cos(A)*58;D.Line(Cc.X,Cc.Y,Hx,Hy,bLive?FLinearColor(.5f,.5f,.47f):FLinearColor(.16f,.16f,.15f),7);D.Disc(Hx,Hy,13,bLive?(Gm.Held==S47ArrayMini::MotorCrank?ArmAmber:FLinearColor(.5f,.1f,.05f)):FLinearColor(.14f,.06f,.04f),12);}
  D.Text(TEXT("HAND CRANK"),Cc.X,Cr.Max.Y+6,17,bLive?FLinearColor(.75f,.72f,.6f):FLinearColor(.35f,.33f,.28f),1);
  D.Text(TEXT("HOLD TO TURN"),Cc.X,Cr.Max.Y+30,15,bLive?FLinearColor(.6f,.58f,.48f):FLinearColor(.25f,.24f,.2f),1);
  static const TCHAR* const Phases[4]={TEXT("1  BOLTS OUT, CROSS ORDER"),TEXT("2  OLD MOTOR OUT"),TEXT("3  KEY TO SLOT, MOTOR ON"),TEXT("4  BOLTS IN, CROSS ORDER")};
  for(int32 I=0;I<4;++I)D.Text(Phases[I],28,150+I*34,15,I==Gm.Phase?ArmAmber:I<Gm.Phase?FLinearColor(.3f,.55f,.32f):FLinearColor(.4f,.38f,.32f));
 }
 void ArmDrawPeak(FArmPaint& D,const FGame& Gm)
 {
  // the meter: a cream face, the scale an arc, the green band narrow at the top of it
  D.Shade(240,34,660,292,8);D.Rect(240,34,660,292,FLinearColor(.012f,.012f,.012f));D.Grad(252,46,648,280,FLinearColor(.7f,.66f,.5f),FLinearColor(.48f,.44f,.32f));
  const double Px=450,Py=268,R=178,A0=-UE_DOUBLE_PI/2-1.05,A1=-UE_DOUBLE_PI/2+1.05;
  D.Ring(Px,Py,R,ArmDark,3,A0,A1);
  for(int32 I=0;I<=10;++I){const double A=FMath::Lerp(A0,A1,I/10.);D.Line(Px+FMath::Cos(A)*R,Py+FMath::Sin(A)*R,Px+FMath::Cos(A)*(R-(I%5==0?20:11)),Py+FMath::Sin(A)*(R-(I%5==0?20:11)),ArmDark,I%5==0?3:2);}
  const double Edge=FMath::Exp(-FMath::Square(S47ArrayMini::PeakBand/.11));
  D.Ring(Px,Py,R+9,FLinearColor(.05f,.5f,.1f),9,FMath::Lerp(A0,A1,Edge),A1);
  D.Text(TEXT("SIGNAL"),Px,214,18,ArmDark,1);D.Text(TEXT("0"),282,196,15,ArmDark);D.Text(TEXT("PEAK"),590,196,15,FLinearColor(.03f,.3f,.06f));
  const double Sg=FMath::Clamp(Gm.Signal()+(Gm.bDone?0.:Gm.Wobble),0.,1.02),Na=FMath::Lerp(A0,A1,Sg);
  D.Line(Px,Py,Px+FMath::Cos(Na)*(R-6),Py+FMath::Sin(Na)*(R-6),FLinearColor(.5f,.02f,.01f),3);D.Disc(Px,Py,9,ArmDark,12);
  // the hold, filling
  D.Rect(350,300,550,314,FLinearColor(.02f,.02f,.02f));D.Rect(350,300,350+200*FMath::Clamp(Gm.bDone?1.:Gm.HoldFor/S47ArrayMini::PeakHold,0.,1.),314,FLinearColor(.2f,.9f,.3f));
  D.Text(Gm.bDone?TEXT("LOCKED"):Gm.InBand()?TEXT("HOLD IT"):TEXT("HOLD 2 S IN THE GREEN"),450,318,16,Gm.InBand()||Gm.bDone?FLinearColor(.3f,1.f,.4f):FLinearColor(.6f,.58f,.48f),1);
  // the trim
  const FBox2D Tr=Gm.BoxOf(S47ArrayMini::PeakTrack);
  D.Rect(150,372,750,386,FLinearColor(.004f,.004f,.004f));
  for(int32 I=0;I<=20;++I)D.Line(150+I*30,I%5==0?356:362,150+I*30,370,FLinearColor(.5f,.47f,.36f),2);
  const double Kx=150+Gm.Trim*600;
  D.Rect(Kx-15,352,Kx+15,408,Gm.Held==S47ArrayMini::PeakTrack?ArmAmber:FLinearColor(.4f,.4f,.38f));for(int32 I=-2;I<=2;++I)D.Line(Kx+I*5,356,Kx+I*5,404,FLinearColor(.08f,.08f,.08f),2);
  D.Text(FString::Printf(TEXT("AZIMUTH TRIM  %+.2f"),(Gm.Trim-.5)*4.),450,Tr.Max.Y+10,18,FLinearColor(.75f,.72f,.6f),1);
 }

 // ---- round 2: the same jobs on a photograph of the open cabinet (s47.array.MiniLook 1) ----
 // What the photo look is drawn from: the widget holds the textures and moves the light, the breaker's handle and the relay in the hand.
 struct FArmLook
 {
  FSlateResourceHandle Box,Parts,Meter,Roll;
  FVector2D Light=FVector2D(450,240);double Knob=0,Hand=0,Time=0;
 };
 const FLinearColor ArmChalk(.80f,.80f,.74f,.85f),ArmChalkGreen(.45f,.95f,.5f,.9f),ArmChalkRed(1.f,.42f,.32f,.9f);
 // The photograph's pixels on to the canvas, through the job's view of it.
 struct FArmPhoto
 {
  FArmPaint& D;const FArmLook& Lk;FBox2D V;double K;
  FVector2D C(double X,double Y) const{return FVector2D((X-V.Min.X)*K,(Y-V.Min.Y)*K);}
  FVector2D C(const FVector2D& Q) const{return C(Q.X,Q.Y);}
  static FBox2f Uv(const FArmPart& A){return FBox2f(FVector2f(float(A.X/ArmAtlasW),float(A.Y/ArmAtlasH)),FVector2f(float((A.X+A.W)/ArmAtlasW),float((A.Y+A.H)/ArmAtlasH)));}
  // a part with its middle at a point of the photo, at the photo's own size times Scale, turned about Pivot (the photo's pixels)
  void Part(const FArmPart& A,const FVector2D& Mid,double Scale=1,double Turn=0,const FLinearColor& Tint=FLinearColor::White,const FVector2D* Pivot=nullptr) const
  {
   if(Turn==0&&!Pivot)
   {
    // (not turned: only what the view holds of it, so nothing hangs out of the picture)
    const FBox2D Full(Mid-FVector2D(A.W,A.H)*.5*Scale,Mid+FVector2D(A.W,A.H)*.5*Scale);
    const FBox2D In(FVector2D::Max(Full.Min,V.Min),FVector2D::Min(Full.Max,V.Max));if(In.Max.X<=In.Min.X||In.Max.Y<=In.Min.Y)return;
    const FVector2D F0=(In.Min-Full.Min)/Full.GetSize(),F1=(In.Max-Full.Min)/Full.GetSize();const FBox2f U=Uv(A);const FVector2f Us=U.Max-U.Min;
    D.Quad(Lk.Parts,FBox2f(U.Min+FVector2f(float(F0.X),float(F0.Y))*Us,U.Min+FVector2f(float(F1.X),float(F1.Y))*Us),C(In.GetCenter()),In.GetSize()*.5*K,Tint);
    return;
   }
   const FVector2D M=C(Mid),Pv=Pivot?C(*Pivot):M;
   D.Quad(Lk.Parts,Uv(A),M,FVector2D(A.W,A.H)*.5*K*Scale,Tint,Turn,&Pv);
  }
  void Placed(const FArmPart& A,const FLinearColor& Tint=FLinearColor::White) const{Part(A,FVector2D(A.Px+A.W*.5,A.Py+A.H*.5),1,0,Tint);}
  // a part by canvas units (the tool roll, the meter's knob)
  void OnCanvas(const FArmPart& A,const FVector2D& Mid,const FVector2D& Half,double Turn=0,const FLinearColor& Tint=FLinearColor::White) const{D.Quad(Lk.Parts,Uv(A),Mid,Half,Tint,Turn);}
  void Glow(const FVector2D& CanvasAt,double Half,const FLinearColor& Tint) const{OnCanvas(ArmPart_glow,CanvasAt,FVector2D(Half,Half),0,Tint);}
  TArray<FVector2D> Pts(const TArray<FVector2D>& Px) const{TArray<FVector2D> Q;for(const FVector2D& P:Px)Q.Add(C(P));return Q;}
  static TArray<FVector2D> Bez(const FVector2D& A,const FVector2D& B,const FVector2D& C2,const FVector2D& E,int32 N=14)
  {
   TArray<FVector2D> Q;for(int32 I=0;I<=N;++I){const double T=double(I)/N,U=1-T;Q.Add(A*(U*U*U)+B*(3*U*U*T)+C2*(3*U*T*T)+E*(T*T*T));}return Q;
  }
  static FLinearColor Worn(int32 Wire,bool& bStripe){const FLinearColor B=FGame::ColourOf(Wire,bStripe);const float Grey=(B.R+B.G+B.B)/3.f;return FLinearColor(FMath::Lerp(B.R,Grey,.42f)*.6f+.06f,FMath::Lerp(B.G,Grey,.42f)*.6f+.05f,FMath::Lerp(B.B,Grey,.42f)*.55f+.03f);} // faded and dusty, as the photograph's own wires
  // an insulated wire along a path (the photo's pixels), Th thick: its shadow on the wall, its dark edge, its colour, the lamp's line along it, the stripe
  void Wire(const TArray<FVector2D>& Px,int32 Colour,double Th=17) const
  {
   bool bStripe=false;const FLinearColor Col=Worn(Colour,bStripe);const TArray<FVector2D> Q=Pts(Px);const double T=Th*K;
   D.Path(Q,FLinearColor(0,0,0,.38f),T+1,FVector2D(T*.28,T*.36));
   D.Path(Q,FLinearColor(Col.R*.3f,Col.G*.3f,Col.B*.3f),T+2.2);D.Path(Q,Col,T-.6);
   D.Path(Q,FLinearColor(1.f,.92f,.75f,.22f),T*.2,FVector2D(-T*.2,-T*.16));
   if(bStripe)
   {
    double Run=0;
    for(int32 I=0;I+1<Q.Num();++I){const double Len=FVector2D::Distance(Q[I],Q[I+1]);if(FMath::Fmod(Run,T*2.1)<T*1.1)D.Line(Q[I].X,Q[I].Y,Q[I+1].X,Q[I+1].Y,FLinearColor(.8f,.78f,.68f),T*.36);Run+=Len;}
   }
  }
  void Copper(const FVector2D& A,const FVector2D& B,double Th=9) const
  {
   const FVector2D P0=C(A),P1=C(B);D.Line(P0.X,P0.Y,P1.X,P1.Y,FLinearColor(.2f,.09f,.03f),Th*K+1.5);D.Line(P0.X,P0.Y,P1.X,P1.Y,ArmCopper,Th*K-.5);
   D.Line(P0.X-Th*K*.2,P0.Y,P1.X-Th*K*.2,P1.Y,FLinearColor(1.f,.8f,.55f,.5f),Th*K*.22);
  }
  void Chalk(const TArray<FVector2D>& Px,const FLinearColor& Col=ArmChalk,double Th=2.6) const{const TArray<FVector2D> Q=Pts(Px);D.Path(Q,FLinearColor(Col.R,Col.G,Col.B,Col.A*.35f),Th*1.9);D.Path(Q,Col,Th);}
 };

 void ArmPhotoFuse(FArmPhoto& Ph,const FGame& Gm)
 {
  FArmPaint& D=Ph.D;
  for(int32 I=0;I<6;++I)
  {
   const double Cx=ArmFuseX[I];const uint8 St=Gm.Fuse[I];
   if(St==2||St==3)Ph.Part(ArmPart_fuse_empty,FVector2D(Cx,260));
   if(St==3)Ph.Part(ArmPart_fuse_new,FVector2D(Cx,259));
   // a blown one: its glass blackened inside (faint until the tester has said so: look closely)
   if(St==1)Ph.Part(ArmPart_soot,FVector2D(Cx,260),.56,0,FLinearColor(1,1,1,Gm.Known[I]==2?.96f:.2f));
   // what the tester said of it, chalked on the steel above its holder
   if(Gm.Known[I]==1&&St!=3)Ph.Chalk({FVector2D(Cx-11,119),FVector2D(Cx-3,128),FVector2D(Cx+13,108)},ArmChalkGreen);
   else if(Gm.Known[I]==2){Ph.Chalk({FVector2D(Cx-10,108),FVector2D(Cx+10,128)},ArmChalkRed);Ph.Chalk({FVector2D(Cx+10,108),FVector2D(Cx-10,128)},ArmChalkRed);}
  }
  // the tool roll across the bottom, as much of it as the picture holds
  constexpr double Rx=190,Ry=262,Rw=520;const double Rh=Rw*ArmRollH/ArmRollW,Rk=Rw/1672.,Cut=FMath::Min(1.,(S47ArrayMini::CanvasH-Ry)/Rh);
  const auto Rc=[&](double X,double Y){return FVector2D(Rx+X*Rk,Ry+Y*Rk);}; // a point of the roll's own picture (1672 wide)
  D.Rect(Rx-4,Ry-3,Rx+Rw+8,S47ArrayMini::CanvasH,FLinearColor(0,0,0,.5f));
  D.Quad(Ph.Lk.Roll,FBox2f(FVector2f(0,0),FVector2f(1.f,float(Cut))),FVector2D(Rx+Rw*.5,Ry+Rh*Cut*.5),FVector2D(Rw*.5,Rh*Cut*.5));
  static const TCHAR* const Names[3]={TEXT("TESTER"),TEXT("HAND: PULL"),TEXT("NEW FUSE")};
  for(int32 T=0;T<3;++T)
  {
   const FBox2D B=Gm.BoxOf(S47ArrayMini::FuseTester+T);const bool bMine=Gm.Tool==(T==0?1:T==1?0:2);
   if(bMine)D.Brackets(B,ArmAmber,3,16);
   D.Dymo(Names[T],B.GetCenter().X,T==1?Ry+5:Ry+30,12,bMine?FLinearColor(.5f,.05f,.03f,.97f):FLinearColor(.012f,.012f,.014f,.96f),bMine?FLinearColor(1.f,.95f,.85f):FLinearColor(.7f,.69f,.63f));
  }
  // the tester's leads to the fuse it touches, and its lamp
  const FVector2D Lamp=Rc(245,325);
  if(Gm.Lamp>0&&Gm.LampAt>=0)
  {
   const double Fx=ArmFuseX[Gm.LampAt];const FVector2D Top=Ph.C(Fx+6,196),Bot=Ph.C(Fx+6,322),A=Rc(215,235),B=Rc(288,235);
   const TArray<FVector2D> Red=FArmPhoto::Bez(A,A+FVector2D(-30,-60),Top+FVector2D(30,60),Top),Black=FArmPhoto::Bez(B,B+FVector2D(20,-30),Bot+FVector2D(40,40),Bot);
   D.Path(Red,FLinearColor(0,0,0,.4f),4.5,FVector2D(2,3));D.Path(Red,FLinearColor(.45f,.04f,.03f),3.2);
   D.Path(Black,FLinearColor(0,0,0,.4f),4.5,FVector2D(2,3));D.Path(Black,FLinearColor(.015f,.015f,.015f),3.2);
   D.Disc(Top.X,Top.Y,2.6,FLinearColor(.7f,.7f,.66f),8);D.Disc(Bot.X,Bot.Y,2.6,FLinearColor(.7f,.7f,.66f),8);
   if(Gm.bLampLit){const float F=float(FMath::Clamp(Gm.Lamp/.4,0.,1.));Ph.Glow(Lamp,46,FLinearColor(1.f,.62f,.14f,.75f*F));Ph.Glow(Lamp,17,FLinearColor(1.f,.9f,.6f,F));}
  }
 }
 void ArmPhotoRelay(FArmPhoto& Ph,const FGame& Gm)
 {
  FArmPaint& D=Ph.D;
  static const FArmPart* const Gone[2]={&ArmPart_relay_gone0,&ArmPart_relay_gone1};
  for(int32 I=0;I<FMath::Min(Gm.Units,2);++I)
  {
   const double Cx=ArmRelayX[I];const uint8 St=Gm.Sock[I];
   if(St<=1){Ph.Part(ArmPart_soot,FVector2D(Cx,208),1.08,0,FLinearColor(1,1,1,.95f));Ph.Part(ArmPart_soot,FVector2D(Cx+4,190),.8,UE_DOUBLE_PI,FLinearColor(1.f,.75f,.5f,.7f));} // burnt: its glass smoked brown-black
   else
   {
    Ph.Placed(*Gone[I]);
    if(St==2)Ph.Part(ArmPart_socket,FVector2D(Cx,292),.86,Gm.SockKey[I]*UE_DOUBLE_PI*.5); // the empty socket, looked down into: its keyway and the paint dab at it
    else Ph.Part(ArmPart_relay,FVector2D(Cx+1,110+120));
   }
   // the retaining clip: a spring wire over the glass, or sprung off and hanging
   const bool bShut=St==0||St>=3;
   TArray<FVector2D> Bail;
   if(bShut){Bail.Add(FVector2D(Cx-63,300));Bail.Add(FVector2D(Cx-63,170));Bail.Append(FArmPhoto::Bez(FVector2D(Cx-63,170),FVector2D(Cx-63,96),FVector2D(Cx+63,96),FVector2D(Cx+63,170),18));Bail.Add(FVector2D(Cx+63,300));}
   else Bail=FArmPhoto::Bez(FVector2D(Cx-63,300),FVector2D(Cx-58,410),FVector2D(Cx+58,410),FVector2D(Cx+63,300),18);
   const TArray<FVector2D> Q=Ph.Pts(Bail);
   D.Path(Q,FLinearColor(0,0,0,.4f),2.2,FVector2D(1.5,2.5));D.Path(Q,FLinearColor(.13f,.125f,.115f),1.9);D.Path(Q,FLinearColor(.95f,.9f,.75f,.3f),.7,FVector2D(-.5,-.5));
  }
  // live: the pilot lamp under the breaker
  const FVector2D Pilot=Ph.C(1250,411);
  if(Gm.bBreaker){const float F=.8f+.2f*float(FMath::Sin(Ph.Lk.Time*9.));Ph.Glow(Pilot,26,FLinearColor(1.f,.12f,.05f,.7f*F));Ph.Glow(Pilot,9,FLinearColor(1.f,.6f,.45f,1.f));}
  D.Dymo(Gm.bBreaker?TEXT("LIVE"):TEXT("ISOLATED"),Ph.C(1283,0).X,Ph.C(0,104).Y,12,Gm.bBreaker?FLinearColor(.5f,.05f,.03f,.97f):FLinearColor(.02f,.16f,.05f,.97f),FLinearColor(1.f,.96f,.88f));
  // the new relays on their piece of canvas; the one in the hand seen from its pins, turned
  const FBox2D Tr=Gm.BoxOf(S47ArrayMini::RelayTray);
  D.Rect(Tr.Min.X+4,Tr.Min.Y+5,Tr.Max.X+5,Tr.Max.Y+6,FLinearColor(0,0,0,.5f));
  Ph.OnCanvas(ArmPart_tray,Tr.GetCenter(),Tr.GetSize()*.5);
  if(Gm.bHand)
  {
   const FVector2D At(Tr.Max.X+62,Tr.GetCenter().Y-6);
   Ph.Glow(At+FVector2D(4,6),70,FLinearColor(0,0,0,.5f));
   Ph.OnCanvas(ArmPart_base,At,FVector2D(52,52),Ph.Lk.Hand);
   D.Brackets(FBox2D(At-FVector2D(58,58),At+FVector2D(58,58)),ArmAmber,2.5,14);
   D.Dymo(TEXT("IN YOUR HAND: TURN IT"),At.X,At.Y+64,11,FLinearColor(.5f,.05f,.03f,.97f),FLinearColor(1.f,.95f,.85f));
  }
  D.Dymo(TEXT("NEW RELAYS"),Tr.GetCenter().X,Tr.Min.Y-20,11);
 }
 void ArmPhotoSplice(FArmPhoto& Ph,const FGame& Gm)
 {
  FArmPaint& D=Ph.D;
  constexpr double LowerX[4]={742,812,884,954},UpperX[4]={773,854,931,1013},JointY=656,StripY=606;
  Ph.Placed(ArmPart_splice);
  const auto Root=[](int32 I){return FVector2D(848+(I-1.5)*13,746);};
  int32 Joined[4]={-1,-1,-1,-1};for(int32 I=0;I<4;++I)if(Gm.Join[I]>=0)Joined[Gm.Join[I]]=I;
  // the tails under the terminal strip
  for(int32 J=0;J<4;++J)
  {
   const double X=UpperX[J];
   if(Joined[J]<0){Ph.Wire({FVector2D(X,StripY),FVector2D(X,629)},Gm.WireR[J]);Ph.Copper(FVector2D(X,629),FVector2D(X,643));}
   else Ph.Wire({FVector2D(X,StripY),FVector2D(X,JointY-8)},Gm.WireR[J]);
  }
  // the feed's ends up out of the gland: loose, in the hand, or bent over to the tail they are twisted to
  for(int32 I=0;I<4;++I)
  {
   const FVector2D R=Root(I);
   if(Gm.Join[I]<0)
   {
    const FVector2D T(LowerX[I],Gm.PickL==I?676:690);
    Ph.Wire(FArmPhoto::Bez(R,R+FVector2D(0,-26),T+FVector2D(0,34),T+FVector2D(0,10)),Gm.WireL[I]);Ph.Copper(T+FVector2D(0,10),T+FVector2D(0,-3));
    if(Gm.PickL==I)D.Brackets(Gm.BoxOf(I),ArmAmber,3,14);
    continue;
   }
   const FVector2D Jc(UpperX[Gm.Join[I]],JointY);
   Ph.Wire(FArmPhoto::Bez(R,R+FVector2D(0,-34),Jc+FVector2D(0,52),Jc+FVector2D(0,8)),Gm.WireL[I]);
   if(Gm.Crimp[I])
   {
    // the crimped sleeve
    const FVector2D A=Ph.C(Jc+FVector2D(0,-12)),B=Ph.C(Jc+FVector2D(0,12));const double W=15*Ph.K;
    D.Line(A.X+1.5,A.Y+2,B.X+1.5,B.Y+2,FLinearColor(0,0,0,.45f),W+2);D.Line(A.X,A.Y,B.X,B.Y,FLinearColor(.2f,.2f,.19f),W+1.5);D.Line(A.X,A.Y,B.X,B.Y,FLinearColor(.46f,.45f,.41f),W-.5);
    D.Line(A.X-W*.22,A.Y,B.X-W*.22,B.Y,FLinearColor(1.f,.95f,.8f,.4f),W*.16);
    for(const double F:{.3,.7}){const double Y=FMath::Lerp(A.Y,B.Y,F);D.Line(A.X-W*.5,Y,A.X+W*.5,Y,FLinearColor(.08f,.08f,.08f),1.6);}
   }
   else
   {
    Ph.Copper(Jc+FVector2D(-2,-9),Jc+FVector2D(2,9),12);
    for(int32 Tw=0;Tw<3;++Tw){const FVector2D A=Ph.C(Jc+FVector2D(-6,-7+Tw*6)),B=Ph.C(Jc+FVector2D(6,-3+Tw*6));D.Line(A.X,A.Y,B.X,B.Y,FLinearColor(.28f,.12f,.04f),1.4);}
   }
  }
  const bool bPower=Gm.bDone||Gm.Flash>0||Gm.Judder>0;
  D.Dymo(bPower?TEXT("POWER ON"):TEXT("POWER: TURN TO TEST"),Ph.C(1283,0).X,Ph.C(0,112).Y,11,bPower?FLinearColor(.5f,.05f,.03f,.97f):FLinearColor(.012f,.012f,.014f,.96f));
  if(bPower){const FVector2D Pilot=Ph.C(1250,411);Ph.Glow(Pilot,20,FLinearColor(1.f,.12f,.05f,.7f));Ph.Glow(Pilot,7,FLinearColor(1.f,.6f,.45f,1.f));}
  D.Dymo(TEXT("TO THE DRIVES"),Ph.C(1120,0).X,Ph.C(0,640).Y,10);D.Dymo(TEXT("FEED IN"),Ph.C(700,0).X,Ph.C(0,760).Y,10);
 }
 void ArmPhotoMotor(FArmPhoto& Ph,const FGame& Gm)
 {
  FArmPaint& D=Ph.D;
  static const FVector2D Bolts[4]={FVector2D(362,592),FVector2D(522,580),FVector2D(524,734),FVector2D(364,728)};
  const FVector2D Mid(438,673);const double Tilt=Gm.Bind>0?FMath::Sin(Gm.Age*30.)*Gm.Bind:0;
  if(Gm.Phase==2)
  {
   // the old motor is out: the bare shaft in the dark, its key turned by the crank, and the slot the new motor's coupling has (chalked, straight up)
   Ph.Placed(ArmPart_motor_gone);
   {const FVector2D A=Ph.C(350,580),B=Ph.C(526,766);D.Grad(A.X,A.Y,B.X,B.Y,FLinearColor(.004f,.004f,.004f,.9f),FLinearColor(.02f,.016f,.01f,.75f));} // deep in there, the lamp only reaches the floor of it
   const bool bAt=FMath::Min(Gm.Shaft,360.-Gm.Shaft)<=S47ArrayMini::KeyWindow;const FLinearColor Mark=bAt?ArmChalkGreen:ArmChalk;
   Ph.Part(ArmPart_shaft,Mid,1.15,FMath::DegreesToRadians(Gm.Shaft));
   Ph.Chalk({FVector2D(Mid.X-13,Mid.Y-98),FVector2D(Mid.X-13,Mid.Y-72)},Mark,3);Ph.Chalk({FVector2D(Mid.X+13,Mid.Y-98),FVector2D(Mid.X+13,Mid.Y-72)},Mark,3);
   const FVector2D Lb=Ph.C(Mid.X,Mid.Y-140);D.Text(TEXT("SLOT"),Lb.X,Lb.Y,13,Mark,1);
   if(bAt)Ph.Glow(Ph.C(Mid.X,Mid.Y-60),30,FLinearColor(.4f,1.f,.5f,.35f));
  }
  else if(Gm.Phase==3)Ph.Placed(ArmPart_motor_new,FLinearColor(1.f,.92f,.74f)); // the reconditioned one: fresh grey-green paint in the lamp's warm light
  else if(Tilt!=0)Ph.Part(ArmPart_motor_old,FVector2D(ArmPart_motor_old.Px+ArmPart_motor_old.W*.5,ArmPart_motor_old.Py+ArmPart_motor_old.H*.5),1.01,Tilt*.045);
  for(int32 I=0;I<4;++I)
  {
   const bool bIn=Gm.Phase==0?!Gm.Bolt[I]:Gm.Phase==3?Gm.Bolt[I]:false;const FVector2D At=Bolts[I]+FVector2D(bIn?Tilt*3:0,0);
   Ph.Part(bIn?ArmPart_bolt:ArmPart_bolt_hole,At,1.05);
   // the mechanic's chalk: a ring round each of the four, and the order they were done in
   const FVector2D Cc=Ph.C(Bolts[I]);D.Ring(Cc.X,Cc.Y,25*Ph.K,FLinearColor(ArmChalk.R,ArmChalk.G,ArmChalk.B,.5f),1.8);
   const int32 Nth=Gm.Bolt[I]?[&Gm,I]{for(int32 N=0;N<Gm.BoltCount;++N)if(Gm.BoltOrder[N]==I)return N+1;return 0;}():0;
   if(Nth>0)D.Text(FString::FromInt(Nth),Cc.X+(I==0||I==3?-34:22)*Ph.K*1.4,Cc.Y-30*Ph.K,15,ArmChalk);
  }
  // the hand crank on the motor's tail shaft
  const FVector2D Hub(286,738);const bool bLive=Gm.Phase==2;const bool bHeld=Gm.Held==S47ArrayMini::MotorCrank;
  const FVector2D CrankMid=Hub+FVector2D(40,0);
  Ph.Part(ArmPart_crank,CrankMid+FVector2D(3,4),1,FMath::DegreesToRadians(Gm.Shaft*3.),FLinearColor(0,0,0,.45f),&Hub);
  Ph.Part(ArmPart_crank,CrankMid,1,FMath::DegreesToRadians(Gm.Shaft*3.),bHeld?FLinearColor(1.f,.86f,.62f):bLive?FLinearColor::White:FLinearColor(.55f,.55f,.55f),&Hub);
  D.Dymo(bLive?TEXT("HAND CRANK: HOLD"):TEXT("HAND CRANK"),Ph.C(Hub).X,Ph.C(0,812).Y,10,bLive?FLinearColor(.5f,.05f,.03f,.97f):FLinearColor(.012f,.012f,.014f,.96f));
  static const TCHAR* const Phases[4]={TEXT("1 BOLTS OUT, CROSSWISE"),TEXT("2 OLD MOTOR OUT"),TEXT("3 KEY TO SLOT, MOTOR ON"),TEXT("4 BOLTS IN, CROSSWISE")};
  for(int32 I=0;I<4;++I)D.Dymo(Phases[I],Ph.C(775,0).X,Ph.C(0,640+I*40).Y,10,I==Gm.Phase?FLinearColor(.5f,.05f,.03f,.97f):I<Gm.Phase?FLinearColor(.02f,.16f,.05f,.97f):FLinearColor(.012f,.012f,.014f,.96f),I==Gm.Phase?FLinearColor(1.f,.96f,.88f):FLinearColor(.66f,.65f,.6f));
 }
 void ArmPhotoPeak(FArmPhoto& Ph,const FGame& Gm)
 {
  using namespace S47ArrayMini;
  FArmPaint& D=Ph.D;
  D.Rect(0,0,CanvasW,CanvasH,FLinearColor(0,0,0,.66f)); // the box behind, out of the light: the meter is in the hand
  const double Sc=MeterH/ArmMeterH,W=ArmMeterW*Sc;
  Ph.Glow(FVector2D(MeterX+W*.5+8,MeterY+MeterH*.5+14),W*.62,FLinearColor(0,0,0,.8f));
  D.Quad(Ph.Lk.Meter,FBox2f(FVector2f(0,0),FVector2f(1,1)),FVector2D(MeterX+W*.5,MeterY+MeterH*.5),FVector2D(W*.5,MeterH*.5));
  const FVector2D Pv(MeterX+ArmPivotX*Sc,MeterY+ArmPivotY*Sc);
  const double Sg=FMath::Clamp(Gm.Signal()+(Gm.bDone?0.:Gm.Wobble),0.,1.02),A=-UE_DOUBLE_PI*.5-ArmSweep+2*ArmSweep*Sg,R0=184*Sc,R1=(ArmNeedleR+18)*Sc;
  const FVector2D N0=Pv+FVector2D(FMath::Cos(A),FMath::Sin(A))*R0,N1=Pv+FVector2D(FMath::Cos(A),FMath::Sin(A))*R1;
  D.Line(N0.X+3,N0.Y+4,N1.X+3,N1.Y+4,FLinearColor(0,0,0,.28f),2.6);D.Line(N0.X,N0.Y,N1.X,N1.Y,FLinearColor(.2f,.02f,.012f),2.2);
  // the lock lamp filling as the hold does
  const FVector2D Lp(MeterX+ArmLampX*Sc,MeterY+ArmLampY*Sc);const float F=float(Gm.bDone?1.:FMath::Clamp(Gm.HoldFor/PeakHold,0.,1.));
  if(F>0){Ph.Glow(Lp,34*F+8,FLinearColor(.3f,1.f,.4f,.55f*F+.15f));Ph.Glow(Lp,12,FLinearColor(.7f,1.f,.75f,.35f+.65f*F));}
  else if(Gm.InBand())Ph.Glow(Lp,12,FLinearColor(1.f,.7f,.2f,.5f));
  const FVector2D Tp=Gm.TrackPoint(Gm.Trim);
  Ph.OnCanvas(ArmPart_trim,Tp+FVector2D(1.5,2.5),FVector2D(33,63)*Sc*1.08,0,Gm.Held==PeakTrack?FLinearColor(1.f,.86f,.62f):FLinearColor::White);
  D.Dymo(Gm.bDone?TEXT("LOCKED"):Gm.InBand()?TEXT("HOLD IT"):TEXT("PEAK THE NEEDLE, HOLD 2 S"),MeterX+W*.5,MeterY+MeterH+2,11,Gm.InBand()||Gm.bDone?FLinearColor(.02f,.16f,.05f,.97f):FLinearColor(.012f,.012f,.014f,.96f));
 }
 // The whole canvas of the photo look, but for the widget's own frame, flash and words.
 void ArmDrawPhoto(FArmPaint& D,const FGame& Gm,const FArmLook& Lk)
 {
  using namespace S47ArrayMini;
  const FBox2D V=PhotoView(Gm.Game);const double K=CanvasW/V.GetSize().X;FArmPhoto Ph{D,Lk,V,K};
  D.Quad(Lk.Box,FBox2f(FVector2f(float(V.Min.X/ArmBoxW),float(V.Min.Y/ArmBoxH)),FVector2f(float(V.Max.X/ArmBoxW),float(V.Max.Y/ArmBoxH))),FVector2D(CanvasW*.5,CanvasH*.5),FVector2D(CanvasW*.5,CanvasH*.5));
  // the breaker's handle (it was taken off the photograph): where the job has it
  if(Gm.Game==EGame::Relay||Gm.Game==EGame::Splice||Gm.Game==EGame::Peak)Ph.Part(ArmPart_knob,FVector2D(ArmKnobX,ArmKnobY),1,Lk.Knob);
  switch(Gm.Game)
  {
  case EGame::Fuse:ArmPhotoFuse(Ph,Gm);break;
  case EGame::Relay:ArmPhotoRelay(Ph,Gm);break;
  case EGame::Splice:ArmPhotoSplice(Ph,Gm);break;
  case EGame::Motor:ArmPhotoMotor(Ph,Gm);break;
  case EGame::Peak:ArmPhotoPeak(Ph,Gm);break;
  default:break;
  }
  // the flashlight's pool, a little unsteady in the hand, and the dust in its beam
  const double Breath=1.+.012*FMath::Sin(Lk.Time*13.)+.008*FMath::Sin(Lk.Time*31.+1.);
  D.Vignette(Lk.Light,(Gm.Game==EGame::Peak?250.:225.)*Breath,(Gm.Game==EGame::Peak?800.:780.)*Breath,.84f);
  for(int32 N=0;N<30;++N)
  {
   const double U=FMath::Frac(FMath::Sin(N*12.9898)*43758.5453),W=FMath::Frac(FMath::Sin(N*78.233)*12543.123);
   const FVector2D At(FMath::Fmod(U*CanvasW+FMath::Sin(Lk.Time*.23+N)*26.+Lk.Time*(3.+U*4.),CanvasW),FMath::Fmod(W*CanvasH+FMath::Cos(Lk.Time*.31+N*2.)*14.+CanvasH-FMath::Fmod(Lk.Time*(2.+W*5.),CanvasH),CanvasH));
   const double Near=FMath::Clamp(1.-FVector2D::Distance(At,Lk.Light)/420.,0.,1.);
   if(Near>.05)Ph.Glow(At,2.2+2.6*U,FLinearColor(1.f,.92f,.72f,float(Near*(.25+.35*W)*(.6+.4*FMath::Sin(Lk.Time*(1.+U*2.)+N)))));
  }
 }
}

// The open box: drawn, and the hand's way in. The pointer and the keys go to the game; what it asks back goes to the world (Sink).
class SS47ArrayMini : public SLeafWidget
{
public:
 SLATE_BEGIN_ARGS(SS47ArrayMini){}
 SLATE_END_ARGS()
 struct FArt{FString Title;UTexture2D* Tex[4]={nullptr,nullptr,nullptr,nullptr};}; // the job's name, and the photo look's four pictures (box, parts, meter, roll)
 void Construct(const FArguments&,TSharedPtr<S47ArrayMini::FGame> InGame,TFunction<void(const S47ArrayMini::FEvent&)> InSink,TFunction<void()> InLeave,TFunction<void(double)> InStep,const FArt& InArt)
 {
  const FString& InTitle=InArt.Title;UTexture2D* const InBox=InArt.Tex[0];UTexture2D* const InParts=InArt.Tex[1];UTexture2D* const InMeter=InArt.Tex[2];UTexture2D* const InRoll=InArt.Tex[3];
  Game=InGame;Sink=MoveTemp(InSink);Leave=MoveTemp(InLeave);Stepped=MoveTemp(InStep);Title=InTitle;
  // the photo look, when the game was begun for it and all four pictures are there (the world falls back to the drawn box otherwise)
  bPhoto=InGame.IsValid()&&InGame->bPhoto&&InBox&&InParts&&InMeter&&InRoll;
  if(bPhoto)
  {
   UTexture2D* const Tex[4]={InBox,InParts,InMeter,InRoll};
   for(int32 I=0;I<4;++I){Held[I].Reset(Tex[I]);Brush[I].SetResourceObject(Tex[I]);Brush[I].ImageSize=FVector2D(Tex[I]->GetSizeX(),Tex[I]->GetSizeY());Brush[I].DrawAs=ESlateBrushDrawType::Image;}
   Look.Light=Focus(InGame->Game);
  }
 }
 // the photo look takes the whole screen (the dark, the picture at four fifths of its height, the flash); the drawn box its own size
 virtual FVector2D ComputeDesiredSize(float) const override{return bPhoto?FVector2D(1920,1080):FVector2D(S47ArrayMini::CanvasW,S47ArrayMini::CanvasH)*S47ArrayMiniWorldLocal::ArmScale;}
 virtual bool SupportsKeyboardFocus() const override{return true;}
 bool PhotoLook() const{return bPhoto;}
 // CABINET-ZOOM-20261127 (S47CabinetZoom.h): the photograph laid on the cabinet's face where the camera sees it (the widget covers the
 // view: no dark over the field); false while the camera is on its way in or back, when nothing is drawn and a press does nothing
 void SetFace(TFunction<bool(const FGeometry&,FBox2D&)> InFace){Face=MoveTemp(InFace);}
 // where the canvas lies in the widget (its own units)
 FBox2D Panel(const FGeometry& G) const
 {
  const FVector2D Sz(G.GetLocalSize());
  if(bPhoto&&Face){FBox2D OnFace(ForceInit);if(Face(G,OnFace))return OnFace;}
  if(!bPhoto)return FBox2D(FVector2D::ZeroVector,FVector2D(Sz.X,Sz.X*S47ArrayMini::CanvasH/S47ArrayMini::CanvasW));
  double H=Sz.Y*.80,W=H*S47ArrayMini::CanvasW/S47ArrayMini::CanvasH;if(W>Sz.X*.95){W=Sz.X*.95;H=W*S47ArrayMini::CanvasH/S47ArrayMini::CanvasW;}
  const FVector2D Min((Sz.X-W)*.5,Sz.Y*.04);return FBox2D(Min,Min+FVector2D(W,H));
 }
 FVector2D CanvasToLocal(const FGeometry& G,const FVector2D& CanvasPoint) const{const FBox2D R=Panel(G);return R.Min+CanvasPoint*(R.GetSize().X/S47ArrayMini::CanvasW);}
 FVector2D Canvas(const FGeometry& G,const FPointerEvent& E) const
 {
  const FBox2D R=Panel(G);const double S=FMath::Max(.01,R.GetSize().X/S47ArrayMini::CanvasW);const FVector2D L=G.AbsoluteToLocal(E.GetScreenSpacePosition());
  return (L-R.Min)/S;
 }
 // where the lamp rests in each job
 static FVector2D Focus(S47ArrayMini::EGame G)
 {
  using S47ArrayMini::EGame;
  return G==EGame::Fuse?FVector2D(430,170):G==EGame::Relay?FVector2D(400,235):G==EGame::Splice?FVector2D(470,330):G==EGame::Motor?FVector2D(360,250):FVector2D(450,225);
 }
 void Flush(const TSharedPtr<S47ArrayMini::FGame>& G)
 {
  if(!G.IsValid()||G->Events.IsEmpty())return;
  const TArray<S47ArrayMini::FEvent> Take=MoveTemp(G->Events);G->Events.Reset();
  for(const S47ArrayMini::FEvent& E:Take)if(E.Kind==S47ArrayMini::EEvent::Sound&&E.Name==TEXT("clack"))Clack=.22; // a relay pulling in knocks the box: the view jumps two pixels
  if(Sink)for(const S47ArrayMini::FEvent& E:Take)Sink(E);
 }
 virtual void Tick(const FGeometry&,const double,const float Dt) override
 {
  const TSharedPtr<S47ArrayMini::FGame> G=Game.Pin();if(!G.IsValid())return;
  // the keys come here from the first frame (the panel's border is what the HUD gave the focus to)
  if(!bFocused&&FSlateApplication::IsInitialized()){bFocused=true;FSlateApplication::Get().SetAllUserFocus(AsShared(),EFocusCause::SetDirectly);}
  if(bPhoto)
  {
   using S47ArrayMini::EGame;
   Look.Time+=Dt;Clack=FMath::Max(0.,Clack-Dt);
   // the lamp follows the hand a little
   const FVector2D Rest=Focus(G->Game),Want=bMouse?Rest+(Mouse.ClampAxes(-200,1100)-Rest)*.38:Rest;
   Look.Light+=(Want-Look.Light)*FMath::Clamp(Dt*5.,0.,1.);
   // the breaker's handle: as photographed is ON; a quarter turn back is OFF
   const bool bOn=G->Game==EGame::Relay?G->bBreaker:G->Game==EGame::Splice?(G->bDone||G->Flash>0||G->Judder>0):true;
   Look.Knob=FMath::FInterpTo(Look.Knob,bOn?0.:-UE_DOUBLE_PI*.5,Dt,14.);
   // the relay in the hand turns on, never back
   if(G->bHand){if(!bHadHand){HandTo=G->HandRot*UE_DOUBLE_PI*.5;Look.Hand=HandTo;LastRot=G->HandRot;}else if(G->HandRot!=LastRot){HandTo+=((G->HandRot-LastRot+4)%4)*UE_DOUBLE_PI*.5;LastRot=G->HandRot;}}
   bHadHand=G->bHand;Look.Hand=FMath::FInterpTo(Look.Hand,HandTo,Dt,18.);
  }
  G->Tick(Dt);Flush(G);
  if(Stepped)Stepped(Dt); // the world stands while a panel is up (FS47FreeformSession::Held): what the job set going out there goes on from here
 }
 virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
 {
  const TSharedPtr<S47ArrayMini::FGame> Gm=Game.Pin();if(!Gm.IsValid()||E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Handled();
  // CABINET-ZOOM-20261127: nothing is pressed while the camera is on its way
  if(bPhoto&&Face){FBox2D OnFace(ForceInit);if(!Face(G,OnFace))return FReply::Handled();}
  // (photo look) a press on the dark beside the picture leaves the job, as a press beside a panel closes it
  if(bPhoto&&!Panel(G).ExpandBy(6).IsInside(FVector2D(G.AbsoluteToLocal(E.GetScreenSpacePosition())))){if(Leave)Leave();return FReply::Handled();}
  ++Presses;Gm->Move(Canvas(G,E));Gm->Down(Canvas(G,E));Flush(Gm);
  return FReply::Handled().CaptureMouse(AsShared()).SetUserFocus(AsShared(),EFocusCause::Mouse);
 }
 virtual FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& E) override
 {
  const TSharedPtr<S47ArrayMini::FGame> Gm=Game.Pin();if(Gm.IsValid()&&E.GetEffectingButton()==EKeys::LeftMouseButton){Gm->Up();Flush(Gm);}
  return FReply::Handled().ReleaseMouseCapture();
 }
 virtual FReply OnMouseButtonDoubleClick(const FGeometry& G,const FPointerEvent& E) override{return OnMouseButtonDown(G,E);} // a quick second press is a press
 virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override
 {
  if(const TSharedPtr<S47ArrayMini::FGame> Gm=Game.Pin()){Mouse=Canvas(G,E);bMouse=true;Gm->Move(Mouse);Flush(Gm);}
  return FReply::Handled();
 }
 virtual void OnMouseLeave(const FPointerEvent&) override{bMouse=false;if(const TSharedPtr<S47ArrayMini::FGame> Gm=Game.Pin())if(Gm->Held<0)Gm->Hover=-1;}
 virtual FReply OnMouseWheel(const FGeometry&,const FPointerEvent&) override
 {
  if(const TSharedPtr<S47ArrayMini::FGame> Gm=Game.Pin()){Gm->Key(S47ArrayMini::EKey::Turn,true);Gm->Key(S47ArrayMini::EKey::Turn,false);Flush(Gm);}
  return FReply::Handled();
 }
 static bool Map(const FKey& K,S47ArrayMini::EKey& Out)
 {
  using S47ArrayMini::EKey;
  if(K==EKeys::Left||K==EKeys::A||K==EKeys::Up||K==EKeys::W||K==EKeys::Gamepad_DPad_Left||K==EKeys::Gamepad_DPad_Up){Out=EKey::Left;return true;}
  if(K==EKeys::Right||K==EKeys::D||K==EKeys::Down||K==EKeys::S||K==EKeys::Gamepad_DPad_Right||K==EKeys::Gamepad_DPad_Down){Out=EKey::Right;return true;}
  if(K==EKeys::SpaceBar||K==EKeys::Enter||K==EKeys::E||K==EKeys::Gamepad_FaceButton_Bottom){Out=EKey::Act;return true;}
  if(K==EKeys::R||K==EKeys::Gamepad_FaceButton_Left){Out=EKey::Turn;return true;}
  return false;
 }
 virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& E) override
 {
  const TSharedPtr<S47ArrayMini::FGame> Gm=Game.Pin();if(!Gm.IsValid())return FReply::Unhandled();
  if(E.GetKey()==EKeys::Escape){if(Leave)Leave();return FReply::Handled();}
  S47ArrayMini::EKey K;if(!Map(E.GetKey(),K))return FReply::Unhandled();
  // a held key is one press (the game itself goes on while it is down: the crank, the trim); the E that opened the panel is not a press here
  if(E.IsRepeat()||(K==S47ArrayMini::EKey::Act&&Gm->Age<.3))return FReply::Handled();
  Gm->Key(K,true);Flush(Gm);
  return FReply::Handled();
 }
 virtual FReply OnKeyUp(const FGeometry&,const FKeyEvent& E) override
 {
  const TSharedPtr<S47ArrayMini::FGame> Gm=Game.Pin();S47ArrayMini::EKey K;
  if(Gm.IsValid()&&Map(E.GetKey(),K)){Gm->Key(K,false);Flush(Gm);return FReply::Handled();}
  return FReply::Unhandled();
 }
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
 {
  using namespace S47ArrayMiniWorldLocal;
  const TSharedPtr<S47ArrayMini::FGame> Gm=Game.Pin();
  if(bPhoto&&Gm.IsValid()&&FSlateApplication::IsInitialized())return PaintPhoto(G,Out,Layer,*Gm);
  const float S=float(G.GetLocalSize().X/S47ArrayMini::CanvasW);
  FArmPaint D{Out,G,Layer,S,FVector2f::ZeroVector};
  // the box itself never shakes; what is in it does
  D.Rect(0,0,S47ArrayMini::CanvasW,S47ArrayMini::CanvasH,FLinearColor(.006f,.007f,.006f));
  if(!Gm.IsValid())return D.L+1;
  if(Gm->Shake>0)D.Off=FVector2f(FMath::FRandRange(-1.f,1.f),FMath::FRandRange(-1.f,1.f))*float(Gm->Shake)*9.f*S;
  D.Grad(12,12,S47ArrayMini::CanvasW-12,S47ArrayMini::CanvasH-12,FLinearColor(.075f,.082f,.066f),FLinearColor(.028f,.032f,.026f));
  for(int32 Sc=0;Sc<7;++Sc)D.Line(40+Sc*131,60+((Sc*53)%300),90+Sc*127,64+((Sc*53)%300),FLinearColor(.01f,.01f,.01f,.25f),1); // scratches in the paint
  D.Frame(FBox2D(FVector2D(12,12),FVector2D(S47ArrayMini::CanvasW-12,S47ArrayMini::CanvasH-12)),FLinearColor(.2f,.21f,.18f),4);
  for(const FVector2D& Rv:{FVector2D(28,28),FVector2D(872,28),FVector2D(872,452),FVector2D(28,452)})D.Disc(Rv.X,Rv.Y,6,FLinearColor(.2f,.2f,.18f),8);
  D.Text(TEXT("SARO  FIELD JUNCTION  /  ISOLATE BEFORE SERVICE"),450,18,15,FLinearColor(.42f,.4f,.3f),1);
  switch(Gm->Game)
  {
  case EGame::Fuse:ArmDrawFuse(D,*Gm);break;
  case EGame::Relay:ArmDrawRelay(D,*Gm);break;
  case EGame::Splice:ArmDrawSplice(D,*Gm);break;
  case EGame::Motor:ArmDrawMotor(D,*Gm);break;
  case EGame::Peak:ArmDrawPeak(D,*Gm);break;
  default:break;
  }
  // where the hand is: the spot under the pointer, or the one the keys chose
  if(!Gm->bDone&&Gm->Hover>=0){const FBox2D B=Gm->BoxOf(Gm->Hover);if(B.bIsValid)D.Frame(B,FLinearColor(1.f,.62f,.16f,Gm->Lock>0?.25f:.85f),3,4);}
  // sparks, the arc's flash, the sting counting down, the job done
  D.Off=FVector2f::ZeroVector;
  for(const S47ArrayMini::FSpark& Sp:Gm->Sparks){const FVector2D Tail=Sp.At-Sp.Vel*.035;D.Line(Tail.X,Tail.Y,Sp.At.X,Sp.At.Y,FLinearColor(1.f,.75f,.3f,float(FMath::Clamp(Sp.Life*2.5,0.,1.))),3);}
  if(Gm->Flash>0)D.Rect(0,0,S47ArrayMini::CanvasW,S47ArrayMini::CanvasH,FLinearColor(.75f,.86f,1.f,float(FMath::Clamp(Gm->Flash,0.,1.))*.9f));
  if(Gm->Lock>0&&!Gm->bDone){D.Rect(300,42,600,52,FLinearColor(.02f,.02f,.02f,.8f));D.Rect(300,42,300+300*FMath::Clamp(Gm->Lock/S47ArrayMini::ArcLock,0.,1.),52,FLinearColor(.9f,.2f,.1f));}
  if(Gm->bDone){D.Rect(330,205,570,275,FLinearColor(.01f,.05f,.015f,.92f));D.Frame(FBox2D(FVector2D(330,205),FVector2D(570,275)),FLinearColor(.3f,1.f,.4f),3);D.Text(TEXT("DONE"),450,222,34,FLinearColor(.3f,1.f,.4f),1);}
  return D.L+1;
 }
private:
 // The photo look: the night dark over the whole screen, the photograph at four fifths of its height with the job on it, the lamp's
 // pool and the dust, where the hand is, the arc (sparks from the part itself, the whole screen blue-white), the job's name on a tape.
 int32 PaintPhoto(const FGeometry& G,FSlateWindowElementList& Out,int32 Layer,const S47ArrayMini::FGame& Gm) const
 {
  using namespace S47ArrayMiniWorldLocal;
  using namespace S47ArrayMini;
  const FVector2f Sz(G.GetLocalSize());
  // CABINET-ZOOM-20261127: on the cabinet's face, the field round it as the camera sees it (no dark over it); nothing on the way in or back
  if(Face){FBox2D OnFace(ForceInit);if(!Face(G,OnFace))return Layer;}
  const FBox2D R=Panel(G);const float S=float(R.GetSize().X/CanvasW);
  if(!Face)S47Theme::Fill(Out,++Layer,G,FVector2f::ZeroVector,Sz,FLinearColor(.003f,.004f,.006f,.9f));
  FArmPaint D{Out,G,Layer,S,FVector2f(R.Min)};
  FSlateRenderer* Rn=FSlateApplication::Get().GetRenderer();
  FArmLook Lk=Look;Lk.Box=Rn->GetResourceHandle(Brush[0]);Lk.Parts=Rn->GetResourceHandle(Brush[1]);Lk.Meter=Rn->GetResourceHandle(Brush[2]);Lk.Roll=Rn->GetResourceHandle(Brush[3]);
  if(Gm.Shake>0)D.Off+=FVector2f(FMath::FRandRange(-1.f,1.f),FMath::FRandRange(-1.f,1.f))*float(Gm.Shake)*11.f*S;
  if(Clack>0)D.Off+=FVector2f(0.f,(int32(Clack*50.)%2?2.f:-2.f)/FMath::Max(.5f,G.Scale));
  if(Gm.Judder>0)D.Off+=FVector2f(float(FMath::Sin(Gm.Age*46.)*5.*FMath::Min(1.,Gm.Judder))*S,0.f);
  D.Rect(-5,-5,CanvasW+5,CanvasH+5,FLinearColor(0,0,0,.9f));
  ArmDrawPhoto(D,Gm,Lk);
  D.Frame(FBox2D(FVector2D::ZeroVector,FVector2D(CanvasW,CanvasH)),FLinearColor(.0f,.0f,.0f,.95f),3,1);
  FArmPhoto Ph{D,Lk,PhotoView(Gm.Game),CanvasW/PhotoView(Gm.Game).GetSize().X};
  // where the hand is
  if(!Gm.bDone&&Gm.Hover>=0){const FBox2D B=Gm.BoxOf(Gm.Hover);if(B.bIsValid)D.Brackets(B,FLinearColor(1.f,.72f,.3f,Gm.Lock>0?.25f:.9f),2.2,11);}
  D.Dymo(Title,CanvasW*.5,7,12);
  if(Gm.Lock>0&&!Gm.bDone)D.Rect(0,CanvasH-5,CanvasW*FMath::Clamp(Gm.Lock/ArcLock,0.,1.),CanvasH,FLinearColor(.9f,.16f,.08f,.85f)); // the sting wearing off
  if(Gm.bDone)D.Dymo(TEXT("DONE"),CanvasW*.5,CanvasH*.5-34,34,FLinearColor(.02f,.2f,.06f,.96f),FLinearColor(.8f,1.f,.84f));
  // the arc: a blue-white tree from the part, its glare there, sparks in arcs out of it, and the whole screen for an instant
  D.Off=FVector2f(R.Min);
  if(Gm.Flash>.25)
  {
   const float F=float(FMath::Clamp(Gm.Flash,0.,1.));
   Ph.Glow(Gm.FailAt,90+140*F,FLinearColor(.7f,.85f,1.f,.8f*F));Ph.Glow(Gm.FailAt,36+40*F,FLinearColor(1.f,1.f,1.f,F));
   for(int32 Br=0;Br<3;++Br)
   {
    TArray<FVector2D> Bolt;FVector2D At=Gm.FailAt;const double A=FMath::FRandRange(0.,2*UE_DOUBLE_PI);Bolt.Add(At);
    for(int32 N=0;N<6;++N){At+=FVector2D(FMath::Cos(A),FMath::Sin(A))*FMath::FRandRange(14.,34.)+FVector2D(FMath::FRandRange(-16.,16.),FMath::FRandRange(-16.,16.));Bolt.Add(At);}
    D.Path(Bolt,FLinearColor(.55f,.75f,1.f,.6f*F),6);D.Path(Bolt,FLinearColor(1.f,1.f,1.f,F),2);
   }
  }
  for(const FSpark& Sp:Gm.Sparks)
  {
   const FVector2D Tail=Sp.At-Sp.Vel*.045;const float A=float(FMath::Clamp(Sp.Life*2.5,0.,1.));
   D.Line(Tail.X,Tail.Y,Sp.At.X,Sp.At.Y,FLinearColor(1.f,.5f,.12f,A*.45f),7);D.Line(Tail.X,Tail.Y,Sp.At.X,Sp.At.Y,FLinearColor(1.f,.93f,.7f,A),2.4);
  }
  Layer=D.L;
  if(Gm.Flash>0)S47Theme::Fill(Out,++Layer,G,FVector2f::ZeroVector,Sz,FLinearColor(.78f,.88f,1.f,float(FMath::Clamp(Gm.Flash,0.,1.))*.92f));
  return Layer+1;
 }
 TWeakPtr<S47ArrayMini::FGame> Game;
 TFunction<void(const S47ArrayMini::FEvent&)> Sink;
 TFunction<void()> Leave;
 TFunction<void(double)> Stepped;
 TFunction<bool(const FGeometry&,FBox2D&)> Face;
 bool bFocused=false,bPhoto=false,bMouse=false,bHadHand=false;
 FString Title;
 TStrongObjectPtr<UTexture2D> Held[4];FSlateBrush Brush[4];
 S47ArrayMiniWorldLocal::FArmLook Look;
 FVector2D Mouse=FVector2D::ZeroVector;double Clack=0,HandTo=0;int32 LastRot=0;
public:
 int32 Presses=0; // pointer presses that reached the box (MiniClick tells the tests which way its press went in)
};

bool FS47FreeformWorld::DevMini(S47ArrayMini::EGame Game)
{
 return OpenMini(0,Game,Game==S47ArrayMini::EGame::Fuse||Game==S47ArrayMini::EGame::Relay?2:1,FString(TEXT("PRACTICE / "))+S47ArrayMini::Title(Game),FString(),FString(),false);
}
FVector FS47FreeformWorld::MiniAt() const
{
 if(MiniFor==0)return FVector::ZeroVector; // (F10 practice: nothing in the world)
 if(MiniFor==1||MiniFor==2){if(const auto* B=FS47ArrayWear::Branch(MiniBranch))return CabinetPoint(B->Junction);return FVector::ZeroVector;}
 return CabinetPoint(ServiceTarget);
}
bool FS47FreeformWorld::OpenMini(int32 For,S47ArrayMini::EGame Game,int32 Units,const FString& Title,const FString& Part,const FString& BranchId,bool bPart,bool bLoose,bool bShort)
{
 if(!Ready()||!M->UI||!M->Hud||Game==S47ArrayMini::EGame::None)return false;
 const TSharedRef<S47ArrayMini::FGame> G=MakeShared<S47ArrayMini::FGame>();
 G->TakePart=[this]{return MiniTakePart();};
 // Round 2: on the photograph (s47.array.MiniLook 1), when its four pictures load; the drawn box otherwise (and for a third relay
 // socket, which the photographed cabinet does not have)
 UTexture2D* Art[4]={nullptr,nullptr,nullptr,nullptr};bool bLook=S47ArrayMini::Photo()&&!(Game==S47ArrayMini::EGame::Relay&&Units>2);
 if(bLook)
 {
  static const TCHAR* const Paths[4]={TEXT("/Game/Signal47/ArrayMini/T_ArrayMini_Box.T_ArrayMini_Box"),TEXT("/Game/Signal47/ArrayMini/T_ArrayMini_Parts.T_ArrayMini_Parts"),TEXT("/Game/Signal47/ArrayMini/T_ArrayMini_Meter.T_ArrayMini_Meter"),TEXT("/Game/Signal47/ArrayMini/T_ArrayMini_Roll.T_ArrayMini_Roll")};
  for(int32 I=0;I<4;++I){Art[I]=LoadObject<UTexture2D>(nullptr,Paths[I]);bLook&=Art[I]!=nullptr;}
  if(!bLook)UE_LOG(LogTemp,Warning,TEXT("S47: array mini: the photo look's pictures did not load (/Game/Signal47/ArrayMini); the drawn box instead"));
 }
 const uint32 Seed=uint32(M->Freeform->Seed())*2654435761u^uint32(M->Freeform->Day())*40503u^GetTypeHash(BranchId+Part)^(++MiniSerial*0x9e3779b9u)^uint32(FPlatformTime::Cycles64());
 G->Begin(Game,Units,Seed,bPart,bLoose,bLook);
 const TWeakPtr<S47ArrayMini::FGame> Weak=G;const TWeakObjectPtr<US47UI> UI=M->UI;
 SS47ArrayMini::FArt Pictures;Pictures.Title=Title.ToUpper();for(int32 I=0;I<4;++I)Pictures.Tex[I]=Art[I];
 const TSharedRef<SS47ArrayMini> Drawn=SNew(SS47ArrayMini,G.ToSharedPtr(),[this,Weak](const S47ArrayMini::FEvent& E){if(Weak.IsValid())MiniEvent(E);},[this,Weak,UI]{if(Weak.IsValid()&&CabinetZoomBack())return;if(UI.IsValid())UI->Close();},[this,Weak](double Dt){if(Weak.IsValid())MiniTick(Dt);},Pictures);
 // the line of what the hand just learned keeps its height, so the box does not move under the pointer
 const S47Kit::FW Said=SNew(SBox).MinDesiredHeight((Drawn->PhotoLook()?52.f:84.f)*S47ArrayMiniWorldLocal::ArmScale).VAlign(VAlign_Center)
  [S47Kit::Text(TAttribute<FString>::CreateLambda([Weak]{const TSharedPtr<S47ArrayMini::FGame> P=Weak.Pin();return P.IsValid()?P->Line:FString();}),TAttribute<int32>::CreateLambda([Weak]{const TSharedPtr<S47ArrayMini::FGame> P=Weak.Pin();return P.IsValid()?P->Tone:0;}))];
 // CABINET-ZOOM-20261127 (TOM-1127-11): the photo look's job at a cabinet out there (not the F10 practice, never from the truck): the
 // camera in to the cabinet's open face as at a SARO PC, the photograph on that face, the step and the keys in a strip under it
 bMiniZoom=false;
 if(Drawn->PhotoLook()&&For!=0&&FS47CabinetZoom::On()&&M->Player&&!(M->World&&M->World->bDriving))
 {
  const FS47ArrayWear::FBranch* Br=For==1||For==2?FS47ArrayWear::Branch(BranchId):nullptr;
  FS47CabinetFace Face;FString Why=TEXT("no cabinet face for it");
  if(CabinetFace(Br?FString(Br->Junction):ServiceTarget,Face))
  {
   if(!CabinetZoom.IsValid())CabinetZoom=MakeShared<FS47CabinetZoom>();
   bMiniZoom=CabinetZoom->Start(M->Player.Get(),Face,
    [this]{return M&&M->Hud&&MiniPanel.IsValid()&&M->Hud->ModalWidget()==MiniPanel.Pin();},
    [this]{if(bMiniZoom&&M&&M->UI&&M->Hud&&MiniPanel.IsValid()&&M->Hud->ModalWidget()==MiniPanel.Pin())M->UI->Close();},Why);
  }
  if(!bMiniZoom)UE_LOG(LogTemp,Display,TEXT("S47: array mini: no cabinet zoom (%s); the framed box"),*Why);
 }
 if(bMiniZoom)
 {
  const TWeakPtr<FS47CabinetZoom> Zoom=CabinetZoom;
  Drawn->SetFace([Zoom](const FGeometry& At,FBox2D& Out){const TSharedPtr<FS47CabinetZoom> Z=Zoom.Pin();return Z.IsValid()&&Z->Rect(At,Out);});
 }
 // the drawn box in a panel; the photograph over the whole screen, what the hand learned and the keys in the dark under it
 TSharedPtr<SWidget> Root;
 if(bMiniZoom)
 {
  // the strip as the SARO screens give their keys (SS47ScreenView: the night's dark, phosphor mono), shown once the photograph is on
  const TWeakPtr<FS47CabinetZoom> Zoom=CabinetZoom;
  const FString KeyLine=bShort?FString(TEXT("CLICK / THE STEP ON THE PART     LEFT RIGHT SPACE / THE SAME BY KEYS     ESC / STEP BACK, THE JOB STAYS")):FString(S47ArrayMini::Keys(Game)).ToUpper();
  Root=SNew(SOverlay)
   +SOverlay::Slot()[Drawn]
   +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(12.f,0.f,12.f,14.f)
   [SNew(SBox).WidthOverride(1180.f).Visibility(TAttribute<EVisibility>::CreateLambda([Zoom]{const TSharedPtr<FS47CabinetZoom> Z=Zoom.Pin();return Z.IsValid()&&Z->Shown()?EVisibility::HitTestInvisible:EVisibility::Hidden;}))
    [SNew(SBorder).BorderImage(S47Theme::White()).BorderBackgroundColor(S47Kit::Css(0x020306,.72f)).Padding(FMargin(16.f,6.f,16.f,8.f))
     [S47Kit::Col({Said,SNew(STextBlock).Text(FText::FromString(KeyLine)).Font(S47Style::Mono(20)).ColorAndOpacity(S47Kit::Css(0x8cffa4,1.f)).AutoWrapText(true)})]]];
 }
 else if(Drawn->PhotoLook())
 {
  const TSharedRef<SOverlay> Over=SNew(SOverlay)
   +SOverlay::Slot()[Drawn]
   +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(12.f,0.f,12.f,6.f)
   [SNew(SBox).WidthOverride(1180.f).Visibility(EVisibility::HitTestInvisible)[S47Kit::Col({Said,S47Kit::Small(bShort?TEXT("Mouse: the step on the part. Left/Right and Space: the same by keys. Esc: step back; the job stays as it is."):S47ArrayMini::Keys(Game))})]];
  Root=Over;
  // QUICK-REPAIR-20261124: the short job's photograph is a framed box low in the view, not the whole screen: the field round it stays
  // live (the night goes on: MiniRunsClock), its edges and what moves in them still in sight
  if(bShort)Root=SNew(SOverlay)+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f,0.f,0.f,40.f)[SNew(SBox).WidthOverride(1060.f).HeightOverride(640.f)[Over]];
 }
 else Root=S47Kit::Shell(M->UI,Title,S47Kit::Col({Said,Drawn,S47Kit::Small(S47ArrayMini::Keys(Game))}),S47ArrayMini::CanvasW+48);
 const S47Kit::FW Shown=Root.ToSharedRef();
 M->UI->Open(Shown);
 if(bShort&&M->Story)M->Story->SetPaused(false); // QUICK-REPAIR-20261124: the panel holds nothing (AS47HUD::SetModal pauses the story's own clock)
 Mini=G;MiniFor=For;MiniBranch=BranchId;MiniPart=Part;MiniPanel=Shown;MiniCanvas=Drawn;bMiniEnding=false;
 const TCHAR* const LookName=Drawn->PhotoLook()?TEXT("photo look"):TEXT("drawn box");
 UE_LOG(LogTemp,Display,TEXT("S47: array mini: %s opened (%d), %d to fit, at %s, %s"),S47ArrayMini::Title(Game),For,G->Units,BranchId.IsEmpty()?*ServiceTarget:*BranchId,LookName);
 return true;
}
bool FS47FreeformWorld::CabinetZoomBack()
{
 // (a second Esc while the camera is already on its way back closes the panel at once; the camera goes on back by itself)
 if(!bMiniZoom||!CabinetZoom.IsValid()||!CabinetZoom->Live()||CabinetZoom->Leaving())return false;
 CabinetZoom->Leave();return true;
}
bool FS47FreeformWorld::MiniSettled() const{return Mini.IsValid()&&(!bMiniZoom||(CabinetZoom.IsValid()&&CabinetZoom->Shown()));}
bool FS47FreeformWorld::CabinetFace(const FString& Dish,FS47CabinetFace& Out)
{
 // CABINET-ZOOM-20261127: the face the job's photograph goes on. At the work order's dish the service panel stands in the open hatch
 // (PlaceServiceDoor: on S-03 back in its own cabinet, elsewhere on the drive box's face turned from the antenna): on it. At another
 // junction, the face of its drive box turned from its antenna, as PlaceServiceDoor finds it.
 if(!M||!M->Web||Dish.IsEmpty())return false;
 Out=FS47CabinetFace();Out.Dish=Dish;
 const bool bS03=Dish==TEXT("S-03");
 if(Dish==ServiceTarget)PlaceServiceDoor();
 if(Dish==PlacedTarget&&Panel)if(const auto* N=Panel.W->Node(Panel.I))if(const auto* C=Cast<UPrimitiveComponent>(N->Comp.Get()))
 {
  const FBoxSphereBounds& Bd=C->Bounds;
  Out.Out=FVector(-FMath::Cos(DoorYaw),0,FMath::Sin(DoorYaw));
  Out.Centre=S47Three::ToThree(Bd.Origin);
  Out.Width=2*FMath::Max(Bd.BoxExtent.X,Bd.BoxExtent.Y)/100;Out.Height=2*Bd.BoxExtent.Z/100;
  Out.MinDist=bS03?.40:.15; // (S-03's panel stands .32 back from its door: the eye stays out of the box)
  if(Out.Width>.1&&Out.Height>.1&&!Out.Centre.ContainsNaN())return true;
 }
 if(bS03){Out.Out=FVector(-1,0,0);Out.Centre=FVector(4.647+.32,-.01,-39.4);
  Out.Centre+=M->Web->Vec(TEXT("s47.web.s03.delta"));
  Out.Width=.54;Out.Height=.80;Out.MinDist=.40;return true;} // (the panel as made: InstallServiceCabinet)
 const FS47WebItem* I=M->Web->Item(TEXT("field:")+Dish);int32 D=INDEX_NONE;
 for(int32 K=0;K<M->Web->DishCount();++K)if(M->Web->DishId(K)==Dish){D=K;break;}
 if(!I||D==INDEX_NONE)return false;
 const FVector Mid=(I->Min+I->Max)*.5,Size=I->Max-I->Min;
 if(Size.Y<.2||FMath::Max(Size.X,Size.Z)<.2)return false;
 const bool bThinX=Size.X<Size.Z;
 const FVector2D Way=bThinX?FVector2D(FMath::Sign(Mid.X-M->Web->DishX(D)),0):FVector2D(0,FMath::Sign(Mid.Z-M->Web->DishZ(D)));
 if(Way.IsNearlyZero())return false;
 Out.Out=FVector(Way.X,0,Way.Y);Out.Centre=Mid+Out.Out*((bThinX?Size.X:Size.Z)*.5+.01);
 Out.Width=bThinX?Size.Z:Size.X;Out.Height=Size.Y;Out.MinDist=.15;
 return true;
}
bool FS47FreeformWorld::ServiceMini()
{
 // a work order's part by hand in the open hatch; a sabotaged feed (cut through, the ends touched) is twisted back first, then its fuse
 const FString Part=ServicePart();const S47ArrayMini::EGame G=S47ArrayMini::GameFor(Part);
 if(!Ready()||Service!=4||G==S47ArrayMini::EGame::None||PartsAtHand(Part)<=0)return false; // PARTS-AT-HAND-20261124: the parcel at hand too
 const bool bSab=bSabotaged&&S47ArrayWork::Sabotage();
 if(bSab&&ServiceKind==S47ArrayWork::EFault::NoPower&&!bMiniSpliced)
  return OpenMini(4,S47ArrayMini::EGame::Splice,1,ServiceTarget+TEXT(" DRIVE CABINET / THE CUT FEED"),FString(),FString(),false);
 return OpenMini(3,G,1,ServiceTarget+TEXT(" DRIVE CABINET / ")+S47ArrayMini::Title(G),Part,FString(),true,bSab&&ServiceKind==S47ArrayWork::EFault::Skewed);
}
bool FS47FreeformWorld::MiniTakePart()
{
 if(!Ready()||MiniPart.IsEmpty())return false;
 if(MiniFor==1||MiniFor==3)if(const FString Out=PullParts(MiniPart,1);!Out.IsEmpty()&&M->UI)M->UI->Toast(Out,4); // PARTS-AT-HAND-20261124: a part still in the parcel at hand comes out of it as it goes in
 if(MiniFor==1)
 {
  const FS47ArrayWear::FBranch* B=FS47ArrayWear::Branch(MiniBranch);
  if(!B||Wear.Job!=MiniBranch||Wear.Step!=int32(S47ArrayWork::EStep::Open)||Wear.Swapped>=Wear.NeedUnits(MiniBranch)||!Consume(MiniPart))return false;
  ++Wear.Swapped;
  UE_LOG(LogTemp,Display,TEXT("S47: array mini: %s fitted at %s (%d of %d)"),*MiniPart,*MiniBranch,Wear.Swapped,Wear.NeedUnits(MiniBranch));
  Change();return true; // (saved with the part spent, as the timed step saved it)
 }
 if(MiniFor==3)
 {
  if(Service!=4||!Consume(MiniPart))return false;
  Service=5;
  UE_LOG(LogTemp,Display,TEXT("S47: array mini: %s fitted at %s"),*MiniPart,*ServiceTarget);
  Change();return true;
 }
 return false;
}
void FS47FreeformWorld::MiniEvent(const S47ArrayMini::FEvent& E)
{
 using EE=S47ArrayMini::EEvent;
 if(!M)return;
 switch(E.Kind)
 {
 case EE::Sound:
  if(M->Audio){FS47Sound O;O.Gain=E.Gain;O.Rate=E.Rate;M->Audio->Sfx(S47ArrayMini::Synth(M->Audio.Get(),*E.Name),O);}
  break;
 case EE::Tone: // (S47SoundExport::ArrayMiniClips copies these numbers: keep in step)
  if(M->Audio)M->Audio->Beep(float(FMath::Lerp(380.,1480.,double(E.Rate))),.03f,float(FMath::Lerp(.035,.06,double(E.Rate))),0.f,TEXT("square"));
  break;
 case EE::Fail:
  // Round 2: a slip costs the night's clock too (the world stands while the box is open, so the seconds lost are put on it here, at the
  // rate the clock runs at this hour). Not in the F10 practice.
  if(MiniFor!=0&&E.Seconds>0&&M->Freeform&&M->Freeform->Active())
  {
   const double Now=M->Freeform->Clock(),Cost=FS47FreeformSession::AdvanceClock(Now,E.Seconds)-Now;
   if(Cost>0&&M->Freeform->SpendTime(Cost))UE_LOG(LogTemp,Display,TEXT("S47: array mini: a slip, %.1f s lost: %.0f s on the night's clock"),E.Seconds,Cost);
  }
  if(E.bLoud)
  {
   // Tom: a little theatrical, loud enough to notice. The arc is the array's own (S47ArrayWork): at the head, and at the cabinet with its
   // sparks and blue-white flash on the ground round it; and it is a sound out there that something can hear (S47Noise).
   const FVector At=MiniAt();
   if(M->Audio){FS47Sound O;O.Gain=1.2f;O.Rate=FMath::FRandRange(.95f,1.06f);M->Audio->Sfx(S47ArrayWork::Synth(M->Audio.Get(),TEXT("arc")),O);}
   if(!At.IsNearlyZero()){ShortAt(At,false);S47Noise::Make(At+FVector(0,.6,0),2.,TEXT("an arc at an array junction"),true);}
   UE_LOG(LogTemp,Display,TEXT("S47: array mini: an arc (%s)"),Mini.IsValid()?S47ArrayMini::Title(Mini->Game):TEXT("-"));
  }
  break;
 case EE::Step:
  // QUICK-REPAIR-20261124: a step of the short job done in the box: its share of the swap time may run now
  if(MiniFor==3&&bQuickWork)QuickPressed=FMath::Min(QuickPressed+1,QuickSteps);
  else if(MiniFor==1&&HandTotal>0)HandPressed=FMath::Min(HandPressed+1,HandSteps*FMath::Max(1,HandRunTimes().Num()));
  if(M->Freeform)M->RequestAutosave();
  break;
 case EE::Judder:
  // the wrong pair drives the junction's dish the wrong way for a moment (StepJudder shakes it and puts it back)
  if(M->Web&&JudderDish<0&&MiniFor!=0)
  {
   const FS47ArrayWear::FBranch* B=FS47ArrayWear::Branch(MiniBranch);const FString Dish=B?FString(B->Junction):ServiceTarget;
   for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishId(I)==Dish&&!M->Web->DishMoving(I)){JudderDish=I;JudderLeft=1.6;JudderBase=FVector2D(M->Web->DishAz(I),M->Web->DishEl(I));}
  }
  break;
 default:break;
 }
}
void FS47FreeformWorld::MiniTick(double Dt)
{
 // From the drawn box's own tick. A panel holds the night (FS47FreeformSession::Held), and Step leaves before StepArrayWork then: the
 // arc's flash at the cabinet, the sparks' two seconds and the dish's judder are stepped from here meanwhile, and the end of the job.
 if(!Mini.IsValid()||!M||!M->Freeform)return;
 if(MiniFor!=0&&M->Freeform->Held()){StepSabotage(Dt);StepJudder(Dt);}
 if(Mini->Done()&&Mini->DoneFor>=1.&&!bMiniEnding)
 {
  // (a frame later, outside Slate's own pass over the panel this closes)
  bMiniEnding=true;const TWeakPtr<S47ArrayMini::FGame> Weak=Mini;
  FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this,Weak](float){if(Weak.IsValid()){bMiniEnding=false;StepMini();}return false;}),0.f);
 }
}
void FS47FreeformWorld::StepMini()
{
 if(!Mini.IsValid())return;
 // closed by the player (Close, Esc, a click outside) or by another panel: the job in hand is dropped; what was fitted stays fitted
 if(!M||!M->Hud||!M->UI||M->Hud->ModalWidget()!=MiniPanel.Pin()||!MiniPanel.IsValid())
 {
  UE_LOG(LogTemp,Display,TEXT("S47: array mini: left %s"),Mini->Done()?TEXT("done"):TEXT("unfinished"));
  if(!Mini->Done()){Mini.Reset();MiniFor=0;return;}
 }
 else if(!Mini->Done()||Mini->DoneFor<1.0)return;
 const int32 For=MiniFor;const FString Id=MiniBranch,Part=MiniPart;const S47ArrayMini::EGame Was=Mini->Game;const int32 Fails=Mini->Fails;
 const bool bUp=M&&M->Hud&&MiniPanel.IsValid()&&M->Hud->ModalWidget()==MiniPanel.Pin();
 Mini.Reset();MiniFor=0;
 if(bUp)M->UI->Close(true);
 UE_LOG(LogTemp,Display,TEXT("S47: array mini: %s done (%d), %d slips"),S47ArrayMini::Title(Was),For,Fails);
 if(For==1){if(const FS47ArrayWear::FBranch* B=FS47ArrayWear::Branch(Id))if(Near(CabinetPoint(B->Junction),S47ArrayWork::StepReach+1.5))OpenBranchSteps(*B);}
 else if(For==2){if(Wear.Job==Id&&Wear.Step==int32(S47ArrayWork::EStep::Peaking))FinishBranch(Id);}
 else if(For==3)Change(FString::Printf(TEXT("S-03 CABLE JUNCTION: The %s is fitted. Close the cover and run the movement test."),*SupplyTitle(Part)));
 else if(For==4){bMiniSpliced=true;if(!ServiceMini())Change(TEXT("S-03 CABLE JUNCTION: The cut feed is twisted back and taped. It still needs its control fuse."));}
}
bool FS47FreeformWorld::MiniClick(const FVector2D& CanvasPoint)
{
 const TSharedPtr<SWidget> W=MiniCanvas.Pin();if(!W.IsValid()||!Mini.IsValid()||!FSlateApplication::IsInitialized())return false;
 SS47ArrayMini& Drawn=static_cast<SS47ArrayMini&>(*W);
 const FGeometry& G=W->GetTickSpaceGeometry();if(G.GetLocalSize().X<=1)return false;
 const FVector2D At=G.LocalToAbsolute(Drawn.CanvasToLocal(G,CanvasPoint));
 // through Slate's own hit testing, as a mouse (S47Keys.cpp does the same for its test); if the window is not where the pointer can
 // reach it (covered, unfocused), straight into the box's handlers, and the log says which
 FSlateApplication& App=FSlateApplication::Get();const TSet<FKey> None,Left={EKeys::LeftMouseButton};const int32 Was=Drawn.Presses;
 App.ProcessMouseMoveEvent(FPointerEvent(0,At,At-FVector2D(1,0),None,EKeys::Invalid,0.f,App.GetModifierKeys()));
 App.ProcessMouseButtonDownEvent(nullptr,FPointerEvent(0,At,At,Left,EKeys::LeftMouseButton,0.f,App.GetModifierKeys()));
 App.ProcessMouseButtonUpEvent(FPointerEvent(0,At,At,None,EKeys::LeftMouseButton,0.f,App.GetModifierKeys()));
 if(Drawn.Presses!=Was)return true;
 UE_LOG(LogTemp,Display,TEXT("S47: array mini: test press at %.0f %.0f did not hit through the window; given to the box directly"),CanvasPoint.X,CanvasPoint.Y);
 const FPointerEvent E(0,At,At,Left,EKeys::LeftMouseButton,0.f,FModifierKeysState());
 W->OnMouseButtonDown(G,E);W->OnMouseButtonUp(G,E);
 return true;
}
