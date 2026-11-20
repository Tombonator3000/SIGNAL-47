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
#include "Widgets/SLeafWidget.h"
#include "Widgets/Layout/SBox.h"
#include "Rendering/DrawElements.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Containers/Ticker.h"

namespace S47ArrayMiniWorldLocal
{
 using S47ArrayMini::FGame;
 using S47ArrayMini::EGame;
 constexpr float ArmScale=1.25f; // the panels' own scale (S47Kit's PX)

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
}

// The open box: drawn, and the hand's way in. The pointer and the keys go to the game; what it asks back goes to the world (Sink).
class SS47ArrayMini : public SLeafWidget
{
public:
 SLATE_BEGIN_ARGS(SS47ArrayMini){}
 SLATE_END_ARGS()
 void Construct(const FArguments&,TSharedPtr<S47ArrayMini::FGame> InGame,TFunction<void(const S47ArrayMini::FEvent&)> InSink,TFunction<void()> InLeave,TFunction<void(double)> InStep)
 {
  Game=InGame;Sink=MoveTemp(InSink);Leave=MoveTemp(InLeave);Stepped=MoveTemp(InStep);
 }
 virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(S47ArrayMini::CanvasW,S47ArrayMini::CanvasH)*S47ArrayMiniWorldLocal::ArmScale;}
 virtual bool SupportsKeyboardFocus() const override{return true;}
 FVector2D Canvas(const FGeometry& G,const FPointerEvent& E) const
 {
  const float S=FMath::Max(.01f,float(G.GetLocalSize().X/S47ArrayMini::CanvasW));const FVector2D L=G.AbsoluteToLocal(E.GetScreenSpacePosition());
  return L/S;
 }
 void Flush(const TSharedPtr<S47ArrayMini::FGame>& G) const
 {
  if(!G.IsValid()||G->Events.IsEmpty())return;
  const TArray<S47ArrayMini::FEvent> Take=MoveTemp(G->Events);G->Events.Reset();
  if(Sink)for(const S47ArrayMini::FEvent& E:Take)Sink(E);
 }
 virtual void Tick(const FGeometry&,const double,const float Dt) override
 {
  const TSharedPtr<S47ArrayMini::FGame> G=Game.Pin();if(!G.IsValid())return;
  // the keys come here from the first frame (the panel's border is what the HUD gave the focus to)
  if(!bFocused&&FSlateApplication::IsInitialized()){bFocused=true;FSlateApplication::Get().SetAllUserFocus(AsShared(),EFocusCause::SetDirectly);}
  G->Tick(Dt);Flush(G);
  if(Stepped)Stepped(Dt); // the world stands while a panel is up (FS47FreeformSession::Held): what the job set going out there goes on from here
 }
 virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
 {
  const TSharedPtr<S47ArrayMini::FGame> Gm=Game.Pin();if(!Gm.IsValid()||E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Handled();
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
  if(const TSharedPtr<S47ArrayMini::FGame> Gm=Game.Pin()){Gm->Move(Canvas(G,E));Flush(Gm);}
  return FReply::Handled();
 }
 virtual void OnMouseLeave(const FPointerEvent&) override{if(const TSharedPtr<S47ArrayMini::FGame> Gm=Game.Pin())if(Gm->Held<0)Gm->Hover=-1;}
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
 TWeakPtr<S47ArrayMini::FGame> Game;
 TFunction<void(const S47ArrayMini::FEvent&)> Sink;
 TFunction<void()> Leave;
 TFunction<void(double)> Stepped;
 bool bFocused=false;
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
bool FS47FreeformWorld::OpenMini(int32 For,S47ArrayMini::EGame Game,int32 Units,const FString& Title,const FString& Part,const FString& BranchId,bool bPart,bool bLoose)
{
 if(!Ready()||!M->UI||!M->Hud||Game==S47ArrayMini::EGame::None)return false;
 const TSharedRef<S47ArrayMini::FGame> G=MakeShared<S47ArrayMini::FGame>();
 G->TakePart=[this]{return MiniTakePart();};
 const uint32 Seed=uint32(M->Freeform->Seed())*2654435761u^uint32(M->Freeform->Day())*40503u^GetTypeHash(BranchId+Part)^(++MiniSerial*0x9e3779b9u)^uint32(FPlatformTime::Cycles64());
 G->Begin(Game,Units,Seed,bPart,bLoose);
 const TWeakPtr<S47ArrayMini::FGame> Weak=G;const TWeakObjectPtr<US47UI> UI=M->UI;
 const TSharedRef<SS47ArrayMini> Drawn=SNew(SS47ArrayMini,G.ToSharedPtr(),[this,Weak](const S47ArrayMini::FEvent& E){if(Weak.IsValid())MiniEvent(E);},[UI]{if(UI.IsValid())UI->Close();},[this,Weak](double Dt){if(Weak.IsValid())MiniTick(Dt);});
 // the line of what the hand just learned keeps its height, so the box does not move under the pointer
 const S47Kit::FW Said=SNew(SBox).MinDesiredHeight(84.f*S47ArrayMiniWorldLocal::ArmScale).VAlign(VAlign_Center)
  [S47Kit::Text(TAttribute<FString>::CreateLambda([Weak]{const TSharedPtr<S47ArrayMini::FGame> P=Weak.Pin();return P.IsValid()?P->Line:FString();}),TAttribute<int32>::CreateLambda([Weak]{const TSharedPtr<S47ArrayMini::FGame> P=Weak.Pin();return P.IsValid()?P->Tone:0;}))];
 const S47Kit::FW Shown=S47Kit::Shell(M->UI,Title,S47Kit::Col({Said,Drawn,S47Kit::Small(S47ArrayMini::Keys(Game))}),S47ArrayMini::CanvasW+48);
 M->UI->Open(Shown);
 Mini=G;MiniFor=For;MiniBranch=BranchId;MiniPart=Part;MiniPanel=Shown;MiniCanvas=Drawn;bMiniEnding=false;
 UE_LOG(LogTemp,Display,TEXT("S47: array mini: %s opened (%d), %d to fit, at %s"),S47ArrayMini::Title(Game),For,G->Units,BranchId.IsEmpty()?*ServiceTarget:*BranchId);
 return true;
}
bool FS47FreeformWorld::ServiceMini()
{
 // a work order's part by hand in the open hatch; a sabotaged feed (cut through, the ends touched) is twisted back first, then its fuse
 const FString Part=ServicePart();const S47ArrayMini::EGame G=S47ArrayMini::GameFor(Part);
 if(!Ready()||Service!=4||G==S47ArrayMini::EGame::None||InventoryCount(Part)<=0)return false;
 const bool bSab=bSabotaged&&S47ArrayWork::Sabotage();
 if(bSab&&ServiceKind==S47ArrayWork::EFault::NoPower&&!bMiniSpliced)
  return OpenMini(4,S47ArrayMini::EGame::Splice,1,ServiceTarget+TEXT(" DRIVE CABINET / THE CUT FEED"),FString(),FString(),false);
 return OpenMini(3,G,1,ServiceTarget+TEXT(" DRIVE CABINET / ")+S47ArrayMini::Title(G),Part,FString(),true,bSab&&ServiceKind==S47ArrayWork::EFault::Skewed);
}
bool FS47FreeformWorld::MiniTakePart()
{
 if(!Ready()||MiniPart.IsEmpty())return false;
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
 const double S=G.GetLocalSize().X/S47ArrayMini::CanvasW;const FVector2D At=G.LocalToAbsolute(CanvasPoint*S);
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
