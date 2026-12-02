#include "SS47FieldInstruments.h"
#include "S47Theme.h"
#include "Brushes/SlateColorBrush.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

// FELT-0212: see SS47FieldInstruments.h.
namespace S47FieldInstrumentsLocal
{
 constexpr double Fresh=.4;
 S47FieldInstruments::FNeedle NeedleNow;double NeedleAt=-1e9;
 S47FieldInstruments::FTape TapeNow;double TapeAt=-1e9;
 TWeakPtr<SWidget> Shown;TWeakObjectPtr<UGameViewportClient> ShownOn;
 bool FreshAt(double At){return FPlatformTime::Seconds()-At<Fresh;}

 class SS47FieldInstruments:public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SS47FieldInstruments){} SLATE_END_ARGS()
  void Construct(const FArguments&){SetVisibility(EVisibility::HitTestInvisible);SetCanTick(false);ForceVolatile(true);}
  virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(1920,1080);}
  virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle&,bool) const override
  {
   const bool bNeedle=FreshAt(NeedleAt),bTape=FreshAt(TapeAt);
   if(!bNeedle&&!bTape)return L;
   const FVector2f Sz(G.GetLocalSize());
   const float S=FMath::Max(.5f,FMath::Min(Sz.X/1920.f,Sz.Y/1080.f)*1.6f); // about the 1080p size, larger on bigger screens
   static const FSlateColorBrush White(FLinearColor::White);
   const auto Box=[&](FVector2f At,FVector2f Size,const FLinearColor& C,int32 Lr){FSlateDrawElement::MakeBox(Out,Lr,G.ToPaintGeometry(Size,FSlateLayoutTransform(At)),&White,ESlateDrawEffect::None,C);};
   const auto Line=[&](TArray<FVector2f> P,const FLinearColor& C,float W,int32 Lr){FSlateDrawElement::MakeLines(Out,Lr,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,C,true,W);};
   const auto Arc=[&](FVector2f C,float R,float From,float To,int32 N,const FLinearColor& Col,float W,int32 Lr)
   { // degrees, 0 up, clockwise
    TArray<FVector2f> P;P.Reserve(N+1);
    for(int32 I=0;I<=N;++I){const float A=FMath::DegreesToRadians(FMath::Lerp(From,To,float(I)/N));P.Add(C+FVector2f(FMath::Sin(A),-FMath::Cos(A))*R);}
    Line(MoveTemp(P),Col,W,Lr);
   };
   const auto Text=[&](const FString& T,FVector2f At,float Px,const FLinearColor& C,int32 Lr)
   {FSlateDrawElement::MakeText(Out,Lr,G.ToPaintGeometry(FVector2f(Px*T.Len(),Px*1.4f),FSlateLayoutTransform(At)),T,S47Theme::Term(Px),ESlateDrawEffect::None,C);};
   const FLinearColor Face(.86f,.82f,.70f,.94f),Ink(.08f,.07f,.06f,1.f),Red(.72f,.10f,.07f,1.f),Case(.10f,.10f,.09f,.92f);
   const double Now=FPlatformTime::Seconds();
   if(bNeedle)
   {
    const S47FieldInstruments::FNeedle& N=NeedleNow;
    const float R=120.f*S;const FVector2f C(Sz.X-R-60.f*S,Sz.Y-R*.55f-50.f*S);
    // the case and the face: a half dial, its scale from -60 to +60 degrees
    Box(C-FVector2f(R*1.12f,R*1.05f),FVector2f(R*2.24f,R*1.45f),Case,L+1);
    Box(C-FVector2f(R*1.02f,R*.95f),FVector2f(R*2.04f,R*1.25f),Face,L+2);
    Arc(C,R*.86f,-60,60,40,Ink,1.6f*S,L+3);
    const int32 Ticks=N.bFine?24:12; // GEAR-EDGE made visible: the finer scale the better needle reads to
    for(int32 I=0;I<=Ticks;++I)
    {
     const float A=FMath::DegreesToRadians(-60.f+120.f*I/Ticks);const bool bMajor=I%(Ticks/4)==0;
     const FVector2f D(FMath::Sin(A),-FMath::Cos(A));
     Line({C+D*R*.86f,C+D*R*(bMajor?.70f:.78f)},Ink,(bMajor?1.6f:1.f)*S,L+3);
    }
    // the band where a fix can be taken: the top of the pull scale (the needle stands hard over there)
    if(N.Band>0)Arc(C,R*.80f,-60.f+120.f*FMath::Clamp(N.Band,0.f,1.f),60.f,16,Red,4.f*S,L+3); // Band: the pull from which a fix is taken
    Text(TEXT("GAMMA"),C+FVector2f(-R*.28f,-R*.52f),16.f*S,Ink,L+3);
    Text(N.bFine?TEXT("x0.8 RANGE"):TEXT("x1 RANGE"),C+FVector2f(-R*.40f,-R*.30f),13.f*S,Ink*.8f,L+3);
    // the needle: its deflection is the pull (rest at the left stop), with a tremble that grows near the source; on Tafoya Flat it wanders
    const float Tremble=N.bWander?18.f*FMath::Sin(float(Now)*1.3f)+6.f*FMath::Sin(float(Now)*4.7f):(1.f+N.Pull*3.f)*FMath::Sin(float(Now)*11.f);
    const float Base=N.bWander?0.f:-60.f+120.f*FMath::Clamp(N.Pull,0.f,1.f);
    const float A=FMath::DegreesToRadians(FMath::Clamp(Base+Tremble*(N.Pull>.01f||N.bWander?1.f:.15f),-62.f,62.f));
    const FVector2f D(FMath::Sin(A),-FMath::Cos(A));
    Line({C,C+D*R*.92f},Red,2.4f*S,L+4);
    Box(C-FVector2f(6,6)*S,FVector2f(12,12)*S,Ink,L+5);
    // the hold: a ring of pencil round the pivot that closes while the player stands still in the band; struck when fixed
    if(N.Lock>0.01f||N.bFixed)Arc(C,R*.18f,0,360.f*(N.bFixed?1.f:FMath::Clamp(N.Lock,0.f,1.f)),24,N.bFixed?Red:Ink,3.f*S,L+5);
    if(N.bFixed)Text(TEXT("FIX"),C+FVector2f(-R*.12f,R*.08f),16.f*S,Red,L+5);
    // which way: an arrow on the case's rim
    const float Way=FMath::DegreesToRadians(FMath::Clamp(N.AngleDeg,-80.f,80.f));
    if(N.Pull>.01f){const FVector2f W(FMath::Sin(Way),-FMath::Cos(Way));S47Theme::Triangle(Out,L+5,G,C+W*R*1.0f,C+W*R*.93f+FVector2f(W.Y,-W.X)*6*S,C+W*R*.93f-FVector2f(W.Y,-W.X)*6*S,Red);}
   }
   if(bTape)
   {
    const S47FieldInstruments::FTape& T=TapeNow;
    const float W=300.f*S,H=110.f*S;const FVector2f O(50.f*S,Sz.Y-H-50.f*S);
    Box(O,FVector2f(W,H),Case,L+1);
    // REC lamp, blinking
    const bool bLamp=FMath::Fmod(Now,1.0)<.65;
    Box(O+FVector2f(12,12)*S,FVector2f(14,14)*S,bLamp?FLinearColor(1.f,.12f,.08f,1.f):FLinearColor(.3f,.05f,.04f,1.f),L+2);
    Text(TEXT("REC"),O+FVector2f(32,6)*S,22.f*S,FLinearColor(.95f,.9f,.8f,1.f),L+2);
    // the counter, as the tape's own three wheels (never a clock)
    int32 Turns=FMath::Clamp(int32(T.Seconds*2.5f),0,999);while(FString::FromInt(Turns).Contains(TEXT("47")))++Turns; // never prints 47
    Text(FString::Printf(TEXT("%03d"),Turns),O+FVector2f(W/S-70,6)*S,22.f*S,FLinearColor(.95f,.9f,.8f,1.f),L+2);
    // two reels turning, the take-up filling
    for(int32 I=0;I<2;++I)
    {
     const FVector2f Rc=O+FVector2f(40.f+I*70.f,72.f)*S;const float Rr=(I==0?24.f-6.f*FMath::Clamp(T.Seconds/120.f,0.f,1.f):18.f+6.f*FMath::Clamp(T.Seconds/120.f,0.f,1.f))*S;
     Arc(Rc,Rr,0,360,20,FLinearColor(.6f,.55f,.48f,1.f),2.f*S,L+2);
     for(int32 K=0;K<3;++K){const float A=float(Now*(I==0?3.2:2.6))+K*2.0944f;Line({Rc,Rc+FVector2f(FMath::Sin(A),-FMath::Cos(A))*Rr*.8f},FLinearColor(.75f,.7f,.62f,1.f),1.6f*S,L+3);}
    }
    // the VU meter: its needle rides the sound; it kicks when the tape takes what the player did not hear
    const FVector2f Mc=O+FVector2f(W/S-75.f,95.f)*S;const float Mr=55.f*S;
    Box(Mc-FVector2f(Mr*1.05f,Mr*.95f),FVector2f(Mr*2.1f,Mr*.95f),Face,L+2);
    Arc(Mc,Mr*.82f,-50,50,20,Ink,1.2f*S,L+3);
    Arc(Mc,Mr*.82f,25,50,8,Red,3.f*S,L+3);
    Text(TEXT("VU"),Mc+FVector2f(-Mr*.12f,-Mr*.55f),13.f*S,Ink,L+3);
    const float Lv=FMath::Clamp(T.Level+T.Kick,0.f,1.1f);
    const float A=FMath::DegreesToRadians(-50.f+100.f*Lv+FMath::Sin(float(Now)*23.f)*2.f*FMath::Min(1.f,Lv*3.f));
    Line({Mc,Mc+FVector2f(FMath::Sin(A),-FMath::Cos(A))*Mr*.88f},Ink,2.f*S,L+4);
    if(T.bCaught)Box(O+FVector2f(W/S-26.f,14.f)*S,FVector2f(8,8)*S,FLinearColor(1.f,.6f,.1f,.6f+.4f*FMath::Abs(FMath::Sin(float(Now)*2.f))),L+3); // the peak lamp stays lit
   }
   return L+6;
  }
 };

 void Ensure()
 {
  if(!GEngine||!GEngine->GameViewport||!FSlateApplication::IsInitialized())return;
  if(Shown.IsValid()&&ShownOn.Get()==GEngine->GameViewport)return;
  const TSharedRef<SWidget> W=SNew(SS47FieldInstruments);
  GEngine->GameViewport->AddViewportWidgetContent(W,24);
  Shown=W;ShownOn=GEngine->GameViewport;
 }
}

void S47FieldInstruments::Needle(const FNeedle& N)
{
 using namespace S47FieldInstrumentsLocal;
 NeedleNow=N;NeedleAt=FPlatformTime::Seconds();
 Ensure();
}
void S47FieldInstruments::Tape(const FTape& T)
{
 using namespace S47FieldInstrumentsLocal;
 TapeNow=T;TapeAt=FPlatformTime::Seconds();
 Ensure();
}
bool S47FieldInstruments::NeedleShown(FNeedle* Out)
{
 using namespace S47FieldInstrumentsLocal;
 if(Out)*Out=NeedleNow;
 return FreshAt(NeedleAt);
}
bool S47FieldInstruments::TapeShown(FTape* Out)
{
 using namespace S47FieldInstrumentsLocal;
 if(Out)*Out=TapeNow;
 return FreshAt(TapeAt);
}
