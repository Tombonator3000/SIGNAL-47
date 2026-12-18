#include "S47FreeformTerminal.h"
#include "S47Kit.h"
#include "S47RxLook.h"
#include "S47Crosstalk.h"
#include "S47SignalInstrument.h"
#include "S47Gamepad.h"
#include "SS47Widgets.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include <limits>

namespace S47FreeformTerminal
{
 // Phosphor palette (mockups): bright green text and lines, amber selection/action,
 // near-black ink on filled amber/green, red only for an isolated element.
 // FReelLook swaps these while one panel is built; widgets copy what they need at that moment.
 FLinearColor Green=S47Kit::Css(0x8cffa4),Amber=S47Kit::Css(0xffb84a),Line=S47Kit::Css(0x3f9a5a),Dim=S47Kit::Css(0x1d4a2b),Black=S47Kit::Css(0x020a05);
 // R8A-20261117 (the terminal critic: the grid's red and amber shouted): the antenna grid's isolated red and selected amber, toned down
 const FLinearColor Ink=S47Kit::Css(0x000000),Red=S47Kit::Css(0xc8533a),GridAmber=S47Kit::Css(0xe0a640);
 static bool bReel=false;
 FReelLook::FReelLook()
 {
  bReel=true;Green=S47Kit::Css(0xf1e8cf);Amber=S47Kit::Css(0xf0b040);Line=S47Kit::Css(0xd9d0b4);Dim=S47Kit::Css(0x62664a);Black=S47Kit::Css(0x24271b);
 }
 FReelLook::~FReelLook()
 {
  bReel=false;Green=S47Kit::Css(0x8cffa4);Amber=S47Kit::Css(0xffb84a);Line=S47Kit::Css(0x3f9a5a);Dim=S47Kit::Css(0x1d4a2b);Black=S47Kit::Css(0x020a05);
 }
 namespace
 {
  TFunction<FString()> ClockSource;
  FString StationSource; // CASES-OPS-20261109 (SetStation)
  TSharedPtr<SWidget> HeaderSource; // D81-HEADERS-20261116 (SetHeader)
  TSet<FString> NoTabTitles; // TOM-TRACK-20261117 (HideTitleTab)
  double Now(){return FPlatformTime::Seconds();}
  // FIX-20261110 (Tom: more effects, feedback and sound on the screens; the look stays).
  // The operator's hand on the station: every control reports its kind here and the owner's sink
  // gives it a sound (D45-20261110: the glass no longer flashes for it; Tom kept the sounds).
  TFunction<void(int32)> SoundSink;TFunction<float()> JamSource;
  double KeyAt=-10,HoverAt=-10,PowerAt=-1e9;
  // D45-20261110: the tracking plot's search tone and how near the pointer is to the source (the owner's), and the screen the
  // next frame is for (its hum bar keeps the phase of the idle picture on the same monitor); -1 for none.
  TFunction<void(float)> ProbeSink;TFunction<double(FVector2D)> NearSource;int32 HumScreen=-1;
  double ProbeHold=0,ProbeHoldGap=.11; // TRACK-PEAK-20261124: SetProbeHold
  TFunction<bool()> CalmSource; // RX-TABS-DUE-20261113 (SetCalm)
  void Key(int32 Kind)
  {
   const double T=Now();if(Kind==3&&T-KeyAt<.07)return; // a dragged knob ticks, it does not buzz
   KeyAt=T;if(SoundSink)SoundSink(Kind);
  }
  // FEEL-TIERS-20261117 (the game-feel critic: a grey key swallowed the click without a sound). A press on a key that is off is
  // answered with the station's no (kind 5, 220 Hz) and its reason in the status line for a few seconds; the key stays off.
  // A primary key's chip waits for its action's answer (Answer): kind 7 the chip when it went, kind 6 the low no when it did not.
  double RefusedAt=-10;FString RefusedWhy;int32 Verdict=-1;
  bool bTierSounded=false; // LOOP-R7A-20261117: the action played its own phase or milestone sound (Sounded): no chip on top of it
  TAttribute<FString> NextWhy; // the reason a key with a why-line hands its own button (ButtonLive, Big)
  TAttribute<FString> TakeWhy(){TAttribute<FString> R=NextWhy;NextWhy=TAttribute<FString>();return R;}
  void Act(int32 Kind,const TFunction<void()>& Action)
  {
   Key(Kind);
   if(Kind!=1){if(Action)Action();return;}
   const TFunction<void(int32)> Sink=SoundSink; // (the action may close the terminal and clear the sink)
   Verdict=-1;bTierSounded=false;if(Action)Action();
   if(Sink&&(Verdict==0||!bTierSounded))Sink(Verdict==0?6:7);
   bTierSounded=false;
   Verdict=-1;
  }
  void Refuse(const FString& Why)
  {
   RefusedAt=Now();RefusedWhy=Why.TrimStartAndEnd().ToUpper(); // (empty: RefusalLine says "NOT AVAILABLE NOW")
   Key(5);
  }
  // PT159-INPUT-20261121: the amber key a page's keys start on (S47Kit::DefaultFocus; SS47ScreenView gives the keys to it)
  FW Lead(FW Key,bool bLead){return bLead?S47Kit::Default(Key):Key;}
  // Around a key that can be off: the off key lets the press through to here (SButton answers only when enabled)
  TSharedRef<SWidget> Refusable(TSharedRef<SWidget> Inner,TAttribute<bool> Enabled,TAttribute<FString> Why)
  {
   if(!Enabled.IsBound()&&Enabled.Get())return Inner;
   return SNew(SBorder).BorderImage(FStyleDefaults::GetNoBrush()).Padding(0)
    .OnMouseButtonDown_Lambda([Enabled,Why](const FGeometry&,const FPointerEvent& E)
    {
     if(Enabled.Get()||E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
     Refuse(Why.IsSet()?Why.Get():FString());return FReply::Handled();
    })[Inner];
  }
  void Hover(){const double T=Now();if(T-KeyAt<.2||T-HoverAt<.06)return;HoverAt=T;if(SoundSink)SoundSink(4);}
  float Pulse(double Speed=3.){return .55f+.45f*float(FMath::Sin(Now()*Speed));}
  // R8A-20261117 (the terminal critic: a grey key's own words were near black on black): an off key's label and face on the green
  // look; the reel deck keeps its own dim olive
  FLinearColor OffText(){return bReel?Dim*1.6f:S47Kit::Css(0x2f7a45);}
  FLinearColor OffFace(){return bReel?FLinearColor::Transparent:S47Kit::Css(0x0a2a14);}
  const FSlateBrush* Fill(){static const FSlateColorBrush B(FLinearColor::White);return &B;}
  const FSlateBrush* Outline(){static const FSlateRoundedBoxBrush B(FLinearColor::Transparent,2.f,FLinearColor::White,2.f);return &B;}
  // RX-TABS-DUE-20261113: the due cue's own frame. A rounded box draws its outline in the brush's own colour whatever the tint, so the
  // shared white Outline() showed on every tab; here the outline takes the tint's alpha, and with alpha 0 nothing is drawn.
  const FSlateBrush* DueOutline(){static FSlateRoundedBoxBrush B(FLinearColor::Transparent,2.f,S47Kit::Css(0xffb84a),2.f);B.OutlineSettings.bUseBrushTransparency=true;return &B;}
  const FSlateBrush* Solid(){static const FSlateRoundedBoxBrush B(FLinearColor::White,2.f,FLinearColor::White,2.f);return &B;}
  FButtonStyle MakeStyle(FLinearColor Normal,FLinearColor Hover,FLinearColor Pressed,FLinearColor Edge,float EdgeWidth)
  {
   return FButtonStyle()
    .SetNormal(FSlateRoundedBoxBrush(Normal,2.f,Edge,EdgeWidth)).SetHovered(FSlateRoundedBoxBrush(Hover,2.f,Edge,EdgeWidth)).SetPressed(FSlateRoundedBoxBrush(Pressed,2.f,Edge,EdgeWidth))
    .SetDisabled(FSlateRoundedBoxBrush(OffFace(),2.f,Dim,EdgeWidth)).SetNormalPadding(FMargin(12,8)).SetPressedPadding(FMargin(12,9,12,7));
  }
  const FButtonStyle& ReelOutline(){static const FButtonStyle S=MakeStyle(S47Kit::Css(0x24271b),S47Kit::Css(0x3a3e2b),S47Kit::Css(0x4b5038),S47Kit::Css(0xf1e8cf),2.f);return S;}
  const FButtonStyle& ReelPrimary(){static const FButtonStyle S=MakeStyle(S47Kit::Css(0x24271b),S47Kit::Css(0x423617),S47Kit::Css(0x57471c),S47Kit::Css(0xf0b040),3.f);return S;}
  const FButtonStyle& ReelFilled(){static const FButtonStyle S=MakeStyle(S47Kit::Css(0xa4d890),S47Kit::Css(0xb8e6a6),S47Kit::Css(0x90c67c),S47Kit::Css(0xa4d890),2.f);return S;}
  const FButtonStyle& OutlineStyle(){if(bReel)return ReelOutline();static const FButtonStyle S=MakeStyle(Black,S47Kit::Css(0x0e3519),S47Kit::Css(0x1b5a2c),Green,2.f);return S;}
  const FButtonStyle& PrimaryStyle(){if(bReel)return ReelPrimary();static const FButtonStyle S=MakeStyle(Black,S47Kit::Css(0x2a1c05),S47Kit::Css(0x4a3008),Amber,3.f);return S;}
  // Every style that reads the palette has one copy per look; a single static would keep whichever look asked first for the whole session.
  const FButtonStyle& ReelSelected(){static const FButtonStyle S=MakeStyle(S47Kit::Css(0xf0b040),S47Kit::Css(0xffcc73),S47Kit::Css(0xe09a30),S47Kit::Css(0xf0b040),2.f);return S;}
  const FButtonStyle& FilledStyle(){if(bReel)return ReelFilled();static const FButtonStyle S=MakeStyle(Green,S47Kit::Css(0xb4ffc4),S47Kit::Css(0x6fdc88),Green,2.f);return S;}
  const FButtonStyle& PlainStyle(){static const FButtonStyle S=MakeStyle(FLinearColor::Transparent,S47Kit::Css(0x0e3519),S47Kit::Css(0x1b5a2c),FLinearColor::Transparent,0.f);return S;}
  const FButtonStyle& SelectedStyle(){if(bReel)return ReelSelected();static const FButtonStyle S=MakeStyle(Amber,S47Kit::Css(0xffcc73),S47Kit::Css(0xe09a30),Amber,2.f);return S;}
  FW Rule(FLinearColor C=Line,float H=2){return SNew(SBox).HeightOverride(H)[SNew(SBorder).BorderImage(Fill()).BorderBackgroundColor(C)];}
  FW Label(TAttribute<FString> V,int32 Size,FLinearColor C)
  {return SNew(STextBlock).Text_Lambda([V]{return FText::FromString(V.Get());}).Font(S47Style::Mono(Size)).ColorAndOpacity(C);}
  void Text2(FSlateWindowElementList& Out,int32 L,const FGeometry& G,const FString& S,float X,float Y,int32 Size,FLinearColor C)
  {FSlateDrawElement::MakeText(Out,L,G.ToPaintGeometry(FVector2f(400.f,float(Size)+6),FSlateLayoutTransform(FVector2f(X,Y))),S,S47Style::Mono(Size),ESlateDrawEffect::None,C);}
  void Lines(FSlateWindowElementList& Out,int32 L,const FGeometry& G,const TArray<FVector2f>& P,FLinearColor C,float W=1.5f)
  {FSlateDrawElement::MakeLines(Out,L,G.ToPaintGeometry(),P,ESlateDrawEffect::None,C,true,W);}
  void Dashed(FSlateWindowElementList& Out,int32 L,const FGeometry& G,FVector2f A,FVector2f B,FLinearColor C,float Dash=7,float W=1.5f)
  {
   const float Len=FVector2f::Distance(A,B);if(Len<1)return;const FVector2f D=(B-A)/Len;
   for(float T=0;T<Len;T+=Dash*2)Lines(Out,L,G,{A+D*T,A+D*FMath::Min(Len,T+Dash)},C,W);
  }
  void Rect(FSlateWindowElementList& Out,int32 L,const FGeometry& G,FVector2f At,FVector2f Size,FLinearColor C,bool bSolid)
  {
   if(bSolid){FSlateDrawElement::MakeBox(Out,L,G.ToPaintGeometry(Size,FSlateLayoutTransform(At)),Fill(),ESlateDrawEffect::None,C);return;}
   Lines(Out,L,G,{At,At+FVector2f(Size.X,0),At+Size,At+FVector2f(0,Size.Y),At},C,2.f);
  }
  const FSliderStyle& KnobStyle()
  {
   static const FSliderStyle Style=[]
   {
    FSliderStyle S=FCoreStyle::Get().GetWidgetStyle<FSliderStyle>("Slider");
    const FSlateColorBrush Bar(FLinearColor::White);const FSlateRoundedBoxBrush Thumb(FLinearColor::White,3.f,FVector2f(18,26));
    S.SetNormalBarImage(Bar).SetHoveredBarImage(Bar).SetDisabledBarImage(Bar);
    S.SetNormalThumbImage(Thumb).SetHoveredThumbImage(Thumb).SetDisabledThumbImage(Thumb);
    S.SetBarThickness(3.f);return S;
   }();return Style;
  }
 }

 FW Text(TAttribute<FString> Value,TAttribute<int32> Tone)
 {return SNew(STextBlock).Text_Lambda([Value]{return FText::FromString(Value.Get());}).Font(S47Style::Mono(24)).ColorAndOpacity_Lambda([Tone,AmberNow=Amber,GreenNow=Green]{return FSlateColor(Tone.Get()<0?AmberNow:GreenNow);}).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()).Margin(FMargin(0,5));}
 FW Text(const FString& Value,int32 Tone){return Text(TAttribute<FString>(Value),TAttribute<int32>(Tone));}
 FW Paper(const FString& Value){return Text(Value);}
 FW Small(const FString& Value){return SNew(STextBlock).Text(FText::FromString(Value)).Font(S47Style::Mono(20)).ColorAndOpacity(Green*.8f).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()).Margin(FMargin(0,6));}
 FW SmallTyping(const FString& Whole,TFunction<int32()> Shown)
 {
  struct FTyped{int32 N=-1;FText Text;};
  const TSharedRef<FTyped> Cache=MakeShared<FTyped>();
  const auto Typed=[Whole,Shown,Cache]
  {
   const int32 N=Shown?FMath::Clamp(Shown(),0,Whole.Len()):Whole.Len();
   if(N!=Cache->N){Cache->N=N;Cache->Text=FText::FromString(N>=Whole.Len()?Whole:N<=0?FString():Whole.Left(N)+TEXT("_"));}
   return Cache->Text;
  };
  return SNew(SOverlay)
   +SOverlay::Slot()[SNew(STextBlock).Text(FText::FromString(Whole)).Font(S47Style::Mono(20)).ColorAndOpacity(FLinearColor::Transparent).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()).Margin(FMargin(0,6))]
   +SOverlay::Slot()[SNew(STextBlock).Text_Lambda(Typed).Font(S47Style::Mono(20)).ColorAndOpacity(Green*.8f).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>()).Margin(FMargin(0,6))];
 }
 // WHY-GREY-20261115: the reason line in the workstation's own look: the small mono size, amber frame on focus. R8A-20261117 (the
 // terminal critic: the reason under a grey key read as dim noise): it says what to do next, so it is the next action's amber.
 FW Why(FW Inner,TAttribute<bool> Enabled,TAttribute<FString> Reason){return S47Kit::WhyStyled(Inner,Enabled,Reason,S47Style::Mono(20),Amber,Amber);}
 FW ButtonLive(TAttribute<FString> Text,TFunction<void()> Action,bool Primary,TAttribute<bool> Enabled,TAttribute<FString> WhyGrey)
 {
  if(WhyGrey.IsSet()){NextWhy=WhyGrey;const FW Inner=ButtonLive(Text,Action,Primary,Enabled);return Why(Inner,Enabled,WhyGrey);}
  const TAttribute<FString> Reason=TakeWhy();
  return Refusable(Lead(SNew(SButton).ButtonStyle(Primary?&PrimaryStyle():&OutlineStyle()).ContentPadding(FMargin(12,7)).IsEnabled(Enabled).OnHovered_Lambda([]{Hover();}).OnClicked_Lambda([Action,Primary]{Act(Primary?1:0,Action);return FReply::Handled();})
  [SNew(STextBlock).Text_Lambda([Text]{return FText::FromString(Text.Get());}).Font(S47Style::Mono(24)).ColorAndOpacity_Lambda([Primary,Enabled,AmberNow=Amber,GreenNow=Green,OffNow=OffText()]{return FSlateColor(!Enabled.Get()?OffNow:Primary?AmberNow:GreenNow);}).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>())],Primary),Enabled,Reason);
 }
 FW Toggle(const FString& Text,TAttribute<bool> On,TFunction<void()> Action,TAttribute<bool> Enabled)
 {
  const TAttribute<EVisibility> Off=TAttribute<EVisibility>::CreateLambda([On]{return On.Get()?EVisibility::Collapsed:EVisibility::Visible;});
  const TAttribute<EVisibility> Lit=TAttribute<EVisibility>::CreateLambda([On]{return On.Get()?EVisibility::Visible:EVisibility::Collapsed;});
  return SNew(SOverlay)
   +SOverlay::Slot()[SNew(SBox).Visibility(Off)[Button(Text,Action,false,Enabled)]]
   +SOverlay::Slot()[SNew(SBox).Visibility(Lit)
    [Refusable(SNew(SButton).ButtonStyle(bReel?&ReelFilled():&FilledStyle()).ContentPadding(FMargin(12,7)).IsEnabled(Enabled).OnHovered_Lambda([]{Hover();}).OnClicked_Lambda([Action]{Key(0);if(Action)Action();return FReply::Handled();})
     [SNew(STextBlock).Text(FText::FromString(Text)).Font(S47Style::Mono(24)).ColorAndOpacity(Ink)],Enabled,TAttribute<FString>())]];
 }
 FW Filled(const FString& Text,TFunction<void()> Action,TAttribute<bool> Enabled)
 {
  return Refusable(Lead(SNew(SButton).ButtonStyle(&SelectedStyle()).ContentPadding(FMargin(12,7)).HAlign(HAlign_Center).IsEnabled(Enabled).OnHovered_Lambda([]{Hover();}).OnClicked_Lambda([Action]{Act(1,Action);return FReply::Handled();})
   [SNew(STextBlock).Text(FText::FromString(Text)).Font(S47Style::Mono(26)).ColorAndOpacity_Lambda([Enabled,OffNow=OffText()]{return FSlateColor(Enabled.Get()?Ink:OffNow);})],true),Enabled,TAttribute<FString>());
 }
 FW Button(const FString& Text,TFunction<void()> Action,bool Primary,TAttribute<bool> Enabled,TAttribute<FString> WhyGrey){return ButtonLive(TAttribute<FString>(Text),Action,Primary,Enabled,WhyGrey);}
 FW Pair(FW Left,FW Right)
 {return SNew(SHorizontalBox)+SHorizontalBox::Slot().FillWidth(1).Padding(0,0,12,0)[Left]+SHorizontalBox::Slot().FillWidth(1)[Right];}
 FW Control(const FString& Name,TAttribute<FString> Shown,float Min,float Max,float Step,TAttribute<float> Value,TFunction<void(float)> OnChange)
 {
  auto Nudge=[Value,OnChange,Min,Max](float By){Key(3);if(OnChange)OnChange(FMath::Clamp(Value.Get()+By,Min,Max));return FReply::Handled();};
  auto Glyph=[](const TCHAR* Glyph){return SNew(STextBlock).Text(FText::FromString(Glyph)).Font(S47Style::Mono(30)).ColorAndOpacity(Green).Justification(ETextJustify::Center);};
  // One SVerticalBox per control holding its name and one slider: the evidence journey
  // locates the real receiver controls by exactly this structure.
  return SNew(SBorder).BorderImage(Outline()).BorderBackgroundColor(Line).Padding(FMargin(12,5))
  [SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()
    [SNew(SHorizontalBox)
     +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(FText::FromString(Name)).Font(S47Style::Mono(26)).ColorAndOpacity(Green)]
     +SHorizontalBox::Slot().AutoWidth().Padding(10,0,0,0)[SNew(STextBlock).Text_Lambda([Shown]{return FText::FromString(Shown.Get());}).Font(S47Style::Mono(28)).ColorAndOpacity(Amber)]]
   +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,1)
    [SNew(SHorizontalBox)
     +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(44).HeightOverride(40)[SNew(SButton).ButtonStyle(&OutlineStyle()).ContentPadding(0).HAlign(HAlign_Center).VAlign(VAlign_Center).OnClicked_Lambda([Nudge,Step]{return Nudge(-Step);})[Glyph(TEXT("-"))]]]
     +SHorizontalBox::Slot().FillWidth(1).Padding(10,0)
      [SNew(SBox).HeightOverride(40).VAlign(VAlign_Fill)
       [SNew(SSlider).Style(&KnobStyle()).MinValue(Min).MaxValue(Max).StepSize_Lambda([Step]
        {
         const bool bCoarse=S47Gamepad::UsingGamepad()&&S47Gamepad::Down(EKeys::Gamepad_FaceButton_Left);
         return bCoarse?Step*10.f:Step;
        }).MouseUsesStep(true).Value(Value)
        .SliderBarColor(Line).SliderHandleColor(Amber).OnValueChanged_Lambda([OnChange](float V){Key(3);if(OnChange)OnChange(V);})]]
     +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(44).HeightOverride(40)[SNew(SButton).ButtonStyle(&OutlineStyle()).ContentPadding(0).HAlign(HAlign_Center).VAlign(VAlign_Center).OnClicked_Lambda([Nudge,Step]{return Nudge(Step);})[Glyph(TEXT("+"))]]]]];
 }
 FW Knob(const FString& Name,TAttribute<FString> Shown,float Min,float Max,float Step,TAttribute<float> Value,TFunction<void(float)> OnChange)
 {return Control(Name,Shown,Min,Max,Step,Value,OnChange);}
 void SetClock(TFunction<FString()> Clock){ClockSource=MoveTemp(Clock);}
 void SetStation(const FString& Station){StationSource=Station;}
 void SetHeader(TSharedPtr<SWidget> Header){HeaderSource=MoveTemp(Header);}
 void HideTitleTab(const FString& Title){NoTabTitles.Add(Title);}
 void SetSound(TFunction<void(int32)> Sink){SoundSink=MoveTemp(Sink);RefusedAt=-10;} // LOOP-R7A-20261117: a terminal opening or closing drops the last refusal
 // FEEL-TIERS-20261117: a primary key's answer (Act), and the refusal line of a key pressed while off (Refuse)
 void Answer(bool bOk){Verdict=bOk?1:0;}
 void Sounded(){bTierSounded=true;}
 bool RefusalShown(){return Now()-RefusedAt<4.;}
 FString RefusalLine(){return RefusedWhy.IsEmpty()?FString(TEXT("NOT AVAILABLE NOW")):TEXT("NOT NOW: ")+RefusedWhy;}
 bool RefusalSelfTest(TArray<FString>& Lines)
 {
  const TFunction<void(int32)> Was=SoundSink;TArray<int32> Heard;SoundSink=[&Heard](int32 K){Heard.Add(K);};KeyAt=-10;
  RefusedAt=-10;Refuse(TEXT("Accept a job at OPS first"));
  const bool bWhy=RefusalShown()&&RefusalLine()==TEXT("NOT NOW: ACCEPT A JOB AT OPS FIRST")&&Heard==TArray<int32>({5});
  KeyAt=-10;Refuse(FString());const bool bPlain=RefusalLine()==TEXT("NOT AVAILABLE NOW");
  Heard.Reset();KeyAt=-10;Act(1,[]{Answer(false);});const bool bNo=Heard==TArray<int32>({1,6});
  Heard.Reset();KeyAt=-10;Act(1,[]{Answer(true);});const bool bYes=Heard==TArray<int32>({1,7});
  Heard.Reset();KeyAt=-10;Act(1,[]{});const bool bUnsaid=Heard==TArray<int32>({1,7});
  Heard.Reset();KeyAt=-10;Act(1,[]{Sounded();});const bool bOwn=Heard==TArray<int32>({1}); // LOOP-R7A-20261117: the phase sound alone
  RefusedAt=-10;Refuse(TEXT("x"));SetSound(SoundSink);const bool bDropped=!RefusalShown();
  SoundSink=Was;RefusedAt=-10;bTierSounded=false;
  Lines.Add(FString(bWhy&&bPlain?TEXT("PASS"):TEXT("FAIL"))+TEXT(" FEEL-TIERS: a press on a key that is off says no (220 Hz) and its reason in the status line"));
  Lines.Add(FString(bNo&&bYes&&bUnsaid?TEXT("PASS"):TEXT("FAIL"))+TEXT(" FEEL-TIERS: a primary key's chip waits for the action: 220 Hz when it refused, the chip when it went"));
  Lines.Add(FString(bOwn&&bDropped?TEXT("PASS"):TEXT("FAIL"))+TEXT(" FEEL-TIERS: no chip on top of the action's own phase sound; a terminal opening or closing drops the refusal line"));
  return bWhy&&bPlain&&bNo&&bYes&&bUnsaid&&bOwn&&bDropped;
 }
 void SetInterference(TFunction<float()> Level){JamSource=MoveTemp(Level);}
 void PowerOn(){PowerAt=Now();}
 double PowerAge(){return Now()-PowerAt;}
 void SetHumScreen(int32 Screen){HumScreen=Screen;}
 void SetProbeSound(TFunction<void(float)> Sink){ProbeSink=MoveTemp(Sink);}
 void SetNearness(TFunction<double(FVector2D)> Near){NearSource=MoveTemp(Near);}
 void SetProbeHold(double Seconds,double Gap){ProbeHold=FMath::IsFinite(Seconds)?FMath::Clamp(Seconds,0.,10.):0.;ProbeHoldGap=FMath::IsFinite(Gap)?FMath::Clamp(Gap,.05,1.):.11;}
 void Probe(float Near){if(ProbeSink)ProbeSink(FMath::Clamp(Near,0.f,1.f));}
 float Interference(){return JamSource?FMath::Clamp(JamSource(),0.f,1.f):0.f;}
 // D45-20261110 (Tom: the band was too big and always there, and the picture jumped on every menu; a real CRT does not). A real
 // 1986 set holds a still picture. Now and then a hum bar, the mains beating against the field rate, drifts up the tube: soft,
 // wide and barely there, with no edge and no line. One chance in each 90 seconds per screen, taken two times in five, so
 // a pass every four minutes or so, eleven seconds long, fading in and out. Tune here by eye: Slot, Chance, Peak.
 FHum HumBar(double T,int32 Seed,float ScreenH)
 {
  constexpr double Slot=90,Pass=11,Chance=.4;constexpr float Peak=.05f; // D45 critic: .028 summed to about .02 on the glass, which nobody sees
  if(!FMath::IsFinite(T)||!(ScreenH>0))return FHum();
  auto Rnd=[](double X){const double V=FMath::Sin(X*12.9898)*43758.5453;return V-FMath::FloorToDouble(V);};
  const int32 Sd=FMath::Max(0,Seed);const double At=T+Sd*.37*Slot,N=FMath::FloorToDouble(At/Slot);
  if(Rnd(N*1.7+Sd*3.1)>Chance)return FHum();
  const double In=At-N*Slot-Rnd(N+Sd*5.3)*(Slot-Pass);
  if(In<0||In>Pass)return FHum();
  const double U=In/Pass;FHum B;
  B.Y=ScreenH*float(1.1-1.3*U);B.H=ScreenH*.22f;B.A=Peak*float(FMath::Sin(UE_DOUBLE_PI*U)); // up the tube, in and out with no pop
  return B;
 }
 void PaintHum(FSlateWindowElementList& Out,int32 Layer,const FGeometry& G,const FVector2f& Size,int32 Seed,const FLinearColor& Phosphor)
 {
  const FHum B=HumBar(Now(),Seed,Size.Y);if(B.A<=0)return;
  constexpr int32 Bands=12; // thin strips, strongest in the middle and nothing at the rims: no edge to see
  for(int32 K=0;K<Bands;++K)
  {
   FLinearColor C=Phosphor;C.A=B.A*FMath::Sin(UE_PI*(K+.5f)/Bands);
   FSlateDrawElement::MakeBox(Out,Layer,G.ToPaintGeometry(FVector2f(Size.X,B.H/Bands),FSlateLayoutTransform(FVector2f(0,B.Y-B.H*.5f+B.H*K/Bands))),Fill(),ESlateDrawEffect::None,C);
  }
 }
 // The set coming on (PowerOn, only when the supply comes back): a line across the middle that opens into the picture.
 void PaintPowerOn(FSlateWindowElementList& Out,int32 Layer,const FGeometry& G,const FVector2f& Size,const FLinearColor& Phosphor)
 {
  const double On=PowerAge();if(On<0||On>=.55)return;
  auto Box=[&](FVector2f At,FVector2f Wh,FLinearColor C,int32 Lr){if(Wh.X>0&&Wh.Y>0)FSlateDrawElement::MakeBox(Out,Lr,G.ToPaintGeometry(Wh,FSlateLayoutTransform(At)),Fill(),ESlateDrawEffect::None,C);};
  FLinearColor Beam=Phosphor;Beam.A=.95f;FLinearColor Glow=Phosphor;Glow.A=.10f*float(1-On/.55);
  const float Open=float(FMath::Clamp((On-.12)/.3,0.,1.));const float Half=Size.Y*.5f*Open*Open*(3-2*Open),Mid=Size.Y*.5f;
  Box({0.f,0.f},{Size.X,Mid-Half-1},FLinearColor::Black,Layer);Box({0.f,Mid+Half+1},{Size.X,Size.Y-Mid-Half-1},FLinearColor::Black,Layer);
  const float Wd=Size.X*float(FMath::Clamp(On/.12,0.,1.));
  if(Open<1)Box({(Size.X-Wd)*.5f,Mid-Half-2},{Wd,3.f},Beam,Layer+1);
  if(Open>0&&Open<1)Box({0.f,Mid+Half-1},{Size.X,3.f},Beam,Layer+1);
  Box({0.f,0.f},Size,Glow,Layer+1);
 }
 void SetCalm(TFunction<bool()> Calm){CalmSource=MoveTemp(Calm);}
 bool CalmNow(){return CalmSource&&CalmSource();}
 float DueLevel(double Seconds,bool bCalm)
 {
  if(bCalm||!FMath::IsFinite(Seconds))return 1.f;
  return .5f-.5f*float(FMath::Cos(Seconds*2.*UE_DOUBLE_PI)); // 1 Hz, soft at both ends
 }
 FW DueRing(FW Inner,TFunction<bool()> Due)
 {
  const FLinearColor AmberNow=Amber;
  auto Level=[Due]{return Due&&Due()?DueLevel(Now(),CalmNow()):-1.f;};
  return SNew(SOverlay)
   +SOverlay::Slot()[Inner]
   +SOverlay::Slot()[SNew(SBorder).Visibility(EVisibility::HitTestInvisible).BorderImage(Fill()).BorderBackgroundColor_Lambda([Level,AmberNow]{const float L=Level();FLinearColor C=AmberNow;C.A=L<0?0.f:.16f*L;return FSlateColor(C);})]
   +SOverlay::Slot()[SNew(SBorder).Visibility(EVisibility::HitTestInvisible).BorderImage(DueOutline()).BorderBackgroundColor_Lambda([Level,AmberNow]{const float L=Level();FLinearColor C=FMath::Lerp(AmberNow,S47Kit::Css(0xffe2b0),L<0?0.f:L);C.A=L<0?0.f:.35f+.65f*L;return FSlateColor(C);})];
 }
 FW HoldRoom(FW Key,int32 WhyLines)
 {
  // the stand-in: Big's label line (Mono 28, ContentPadding 16,9, the style's frame) and the why-line's lines (Mono 20 in WhyStyled's
  // 6,2 border, 2 above): the same fonts, so the room scales as the key does
  FString Lines(TEXT("X"));for(int32 I=1;I<FMath::Max(1,WhyLines);++I)Lines+=TEXT("\nX");
  const FW Room=SNew(SVerticalBox).Visibility(EVisibility::Hidden)
   +SVerticalBox::Slot().AutoHeight().Padding(0,2)[SNew(SBox).Padding(FMargin(16,9))[SNew(STextBlock).Text(FText::FromString(TEXT("X"))).Font(S47Style::Mono(28))]]
   +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)[SNew(SBox).Padding(FMargin(6,2))[SNew(STextBlock).Text(FText::FromString(Lines)).Font(S47Style::Mono(20))]];
  return SNew(SOverlay)+SOverlay::Slot()[Room]+SOverlay::Slot().VAlign(VAlign_Top)[Key];
 }
 static bool PadControlsSelfTest(TArray<FString>& Report);
 bool SelfTest(TArray<FString>& Report)
 {
  bool bDueOk=true;
  { // RX-TABS-DUE-20261113: the due cue breathes at 1 Hz, softly, never more than three changes a second; calm holds it lit
   float Lo=1,Hi=0,Step=0,Was=DueLevel(100.,false);int32 Turns=0,Dir=0;bool bCalm=true;
   for(int32 I=1;I<=1200;++I)
   {
    const double T=100.+I/120.;const float L=DueLevel(T,false);Lo=FMath::Min(Lo,L);Hi=FMath::Max(Hi,L);Step=FMath::Max(Step,FMath::Abs(L-Was));
    const int32 D=L>Was?1:L<Was?-1:Dir;if(Dir!=0&&D!=Dir)++Turns;Dir=D;Was=L;bCalm&=DueLevel(T,true)==1.f;
   }
   const bool bBreath=Lo<.02f&&Hi>.98f&&Step<.03f&&Turns<=3*10&&Turns>=15;
   Report.Add(FString::Printf(TEXT("%s freeform terminal: the due tab breathes 0..1 (%.2f..%.2f), largest step %.3f at 120 Hz, %d turns in 10 s (at most 3 a second)"),bBreath?TEXT("ok"):TEXT("FAIL"),Lo,Hi,Step,Turns));
   const bool bHeld=bCalm&&DueLevel(std::numeric_limits<double>::quiet_NaN(),false)==1.f;
   Report.Add(FString::Printf(TEXT("%s freeform terminal: with calm flash the due tab does not pulse, it is held lit with its marker"),bHeld?TEXT("ok"):TEXT("FAIL")));
   bDueOk=bBreath&&bHeld;
  }
  // D45-20261110: the hum bar is rare, faint and smooth on every screen, and it does come now and then
  bool bOk=true;
  for(int32 Sd=0;Sd<4;++Sd)
  {
   int32 Off=0,Steps=0,Seen=0;float Most=0,Jump=0,Was=HumBar(1000,Sd,900).A;
   for(int32 I=0;I<6000;++I,++Steps){const float A=HumBar(1000+I*.1,Sd,900).A;Off+=A<=0?1:0;Most=FMath::Max(Most,A);Jump=FMath::Max(Jump,FMath::Abs(A-Was));Was=A;}
   for(int32 I=0;I<3600;++I)Seen+=HumBar(5000+I,Sd,900).A>0?1:0;
   const bool bScreen=Off*2>=Steps&&Most<=.06f&&Jump<.008f&&Seen>0&&Seen*2<3600;
   Report.Add(FString::Printf(TEXT("%s freeform terminal: screen %d hum bar off %d of %d steps, strongest %.3f, largest step %.4f, on %d s of an hour"),bScreen?TEXT("ok"):TEXT("FAIL"),Sd,Off,Steps,Most,Jump,Seen));
   bOk&=bScreen;
  }
  const bool bSafe=HumBar(std::numeric_limits<double>::quiet_NaN(),0,900).A==0&&HumBar(1000,0,0).A==0;
  Report.Add(FString::Printf(TEXT("%s freeform terminal: no hum bar for a clock that is not a number or a screen with no height"),bSafe?TEXT("ok"):TEXT("FAIL")));
  // OPS-RECORDS-20261115: a cell too narrow ends at a whole word with "...", never inside one (one character a unit here)
  const auto Len=[](const FString& S){return float(S.Len());};
  const FString Walkie=TEXT("At 09:47 the walkie went to hiss, out on the open land");
  const FString Cut=FitWords(Walkie,30,Len),Whole=FitWords(Walkie,200,Len),Word=FitWords(TEXT("ALDERETE"),6,Len);
  const bool bFit=Cut==TEXT("At 09:47 the walkie went to...")&&Whole==Walkie&&Word==TEXT("ALD...")&&FitWords(Walkie,0,Len).IsEmpty();
  Report.Add(FString::Printf(TEXT("%s freeform terminal: a record's title ends at a word (\"%s\"), whole when it fits"),bFit?TEXT("ok"):TEXT("FAIL"),*Cut));
  // PT160 (playtest d160, 382->383): a held key keeps its height whether its grey reason shows or not (the TUNE page's START RECORDING)
  bool bHold=true;
  if(FSlateApplication::IsInitialized())
  {
   const TSharedRef<bool> bOn=MakeShared<bool>(false);
   const TAttribute<bool> Lit=TAttribute<bool>::CreateLambda([bOn]{return *bOn;});
   const TSharedRef<SBox> Box=SNew(SBox).WidthOverride(260)[HoldRoom(Big(FString(TEXT("START RECORDING")),nullptr,1,Lit,FString(TEXT("NOT ON THE CARD YET: TUNE FREQUENCY, GAIN AND BANDWIDTH."))))];
   Box->SlatePrepass(1.f);const float Grey=float(Box->GetDesiredSize().Y);
   *bOn=true;Box->SlatePrepass(1.f);const float Locked=float(Box->GetDesiredSize().Y);
   const TSharedRef<SBox> Bare=SNew(SBox).WidthOverride(260)[Big(FString(TEXT("START RECORDING")),nullptr,1,true)];
   Bare->SlatePrepass(1.f);const float Key=float(Bare->GetDesiredSize().Y);
   bHold=Grey>0&&FMath::Abs(Grey-Locked)<.5f&&Locked>Key;
   Report.Add(FString::Printf(TEXT("%s freeform terminal: a held key is %.0f high with its grey reason and %.0f lit (the key alone %.0f): the page does not move at the lock"),bHold?TEXT("ok"):TEXT("FAIL"),Grey,Locked,Key));
  }
  const bool bPad=!FSlateApplication::IsInitialized()||PadControlsSelfTest(Report);
  return bOk&&bSafe&&bDueOk&&bFit&&bHold&&bPad;
 }
 // What a tube does that a drawing of one does not: the picture opens from a line when the set comes on, a faint hum bar drifts
 // through it now and then, and what is on the air tonight tears lines out of it. A page change is just the new page, as on a real
 // terminal (D45-20261110: no wipe, no whole-tube flash on a key; the key's own sound and the button's pressed look answer it).
 // Drawn over the page and under the glass's own scan lines; it takes no clicks and moves no layout.
 class SGlassFx:public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SGlassFx){} SLATE_END_ARGS()
  int32 Seed=7;TFunction<float()> Jam;FLinearColor GreenNow,AmberNow,BlackNow;
  void Construct(const FArguments&){GreenNow=Green;AmberNow=Amber;BlackNow=Black;ForceVolatile(true);SetVisibility(EVisibility::HitTestInvisible);}
  virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(1,1);}
  static float Hash(double X){const double V=FMath::Sin(X*12.9898)*43758.5453;return float(V-FMath::FloorToDouble(V));}
  virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle&,bool)const override
  {
   const FVector2f S(G.GetLocalSize());const double T=Now();
   auto Box=[&](float Y,float H,FLinearColor C,int32 Layer){if(H>0)FSlateDrawElement::MakeBox(Out,Layer,G.ToPaintGeometry(FVector2f(S.X,H),FSlateLayoutTransform(FVector2f(0,Y))),Fill(),ESlateDrawEffect::None,C);};
   auto Tint=[](FLinearColor C,float A){C.A=A;return C;};
   PaintHum(Out,L,G,S,Seed,GreenNow);
   // On the air: lines drop out, a band of snow crosses, the frame dims on a bad beat.
   if(const float J=Jam?FMath::Clamp(Jam(),0.f,1.f):0.f;J>.03f)
   {
    const double Beat=FMath::FloorToDouble(T*17);
    const int32 Bars=1+int32(J*9);
    for(int32 I=0;I<Bars;++I)
    {
     if(Hash(Beat+I*7.31)>J*.9f)continue;
     const float Y=S.Y*Hash(Beat*1.7+I*3.1),H=2+26*Hash(Beat*.37+I)*J;
     Box(Y,H,Hash(Beat+I)<.6f?Tint(BlackNow,.85f):Tint(GreenNow,.10f+.25f*J),L+4);
    }
    const float Snow=S.Y*float(FMath::Fmod(T*.61,1.));
    for(int32 I=0;I<int32(60*J);++I)
    {
     const float X=S.X*Hash(Beat*2.3+I*1.37),Y=Snow+60*Hash(Beat+I*5.9)-30;
     FSlateDrawElement::MakeBox(Out,L+4,G.ToPaintGeometry(FVector2f(6+18*Hash(I+Beat),2),FSlateLayoutTransform(FVector2f(X,Y))),Fill(),ESlateDrawEffect::None,Tint(GreenNow,.25f+.5f*J));
    }
    // RX-LOOK gjennomgang 14 Nov: the whole frame's dark beat by the flash rule (S47RxLook::TearDark: none when calm, at most three a second)
    if(const float Veil=S47RxLook::TearDark(T,J,CalmNow());Veil>0)Box(0,S.Y,Tint(FLinearColor::Black,Veil),L+4);
   }
   PaintPowerOn(Out,L+5,G,S,GreenNow);
   return L+7;
  }
 };
 FW Frame(const FString& Title,FW Body,TSharedPtr<SWidget> Footer)
 {
  // One header row as in the mockups: station | screen title | day and clock.
  const TFunction<FString()> Clock=ClockSource;
  const FString Station=StationSource.IsEmpty()?FString(TEXT("SARO / LOCAL WORKSTATION")):StationSource;
  auto Bar=[]{return SNew(STextBlock).Text(FText::FromString(TEXT("|"))).Font(S47Style::Mono(26)).ColorAndOpacity(Green);};
  // The glass is 1200 wide; the frame's padding takes 24 of it (FS47WrapMark).
  S47Kit::FirstFrameWrap(Body,1176.f);
  const auto Fx=SNew(SGlassFx);Fx->Seed=HumScreen>=0?HumScreen:7;Fx->Jam=JamSource;
  // D45-20261110: the same page built again (a tab, a pick, a live refresh) stays where the operator had scrolled it
  static TWeakPtr<SScrollBox> LastScroll;static FString LastScrollTitle;
  const TSharedPtr<SScrollBox> Was=LastScroll.Pin();const float Keep=Was.IsValid()&&Title==LastScrollTitle?Was->GetScrollOffset():0.f;
  const TSharedRef<SScrollBox> Scroll=SNew(SScrollBox);Scroll->AddSlot()[Body];if(Keep>0)Scroll->SetScrollOffset(Keep);
  LastScroll=Scroll;LastScrollTitle=Title;
  const TFunction<float()> Jam=bReel?TFunction<float()>():JamSource; // the reel deck is a panel of lamps, not a tube
  // On a bad beat the whole picture loses its hold and jumps sideways a few lines' worth. RX-LOOK gjennomgang 14 Nov: by the flash
  // rule (S47RxLook::TearShift: never when calm, at most three a second; it could jump some five times a second).
  const auto Tear=TAttribute<TOptional<FSlateRenderTransform>>::CreateLambda([Jam]
  {
   const float Shift=S47RxLook::TearShift(Now(),Jam?FMath::Clamp(Jam(),0.f,1.f):0.f,CalmNow());
   return Shift!=0.f?TOptional<FSlateRenderTransform>(FSlateRenderTransform(FVector2f(Shift,0))):TOptional<FSlateRenderTransform>();
  });
  // A slow block cursor: the station is live even while nothing is selected.
  auto Cursor=[]{return SNew(STextBlock).Text(FText::FromString(TEXT("_"))).Font(S47Style::Mono(30)).ColorAndOpacity_Lambda([AmberNow=Amber]{return FSlateColor(AmberNow*(FMath::Fmod(Now(),1.1)<.6?1.f:0.f));});};
  // D81-HEADERS-20261116: the receiver's painted header, then the page's title in its amber box (SRxFrame's tab row)
  const bool bTab=!NoTabTitles.Contains(Title); // TOM-TRACK-20261117 (HideTitleTab)
  const TSharedRef<SWidget> Head=HeaderSource.IsValid()
   ?S47Kit::FW(SNew(SVerticalBox)
    +SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(68)[HeaderSource.ToSharedRef()]]
    +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)
     [!bTab?S47Kit::FW(SNullWidget::NullWidget):S47Kit::FW(SNew(SHorizontalBox)
      +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBorder).BorderImage(Outline()).BorderBackgroundColor(Amber).Padding(FMargin(10,1))[Label(Title,26,Amber)]]
      +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6,0,0,0)[Cursor()])])
   :S47Kit::FW(SNullWidget::NullWidget);
  return SNew(SOverlay)
  +SOverlay::Slot()
  [SNew(SBorder).BorderImage(Fill()).BorderBackgroundColor(Black).Padding(FMargin(12,6)).RenderTransform(Tear)
  [SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()[Head]
   +SVerticalBox::Slot().AutoHeight()
    [HeaderSource.IsValid()?S47Kit::FW(SNullWidget::NullWidget):S47Kit::FW(SNew(SHorizontalBox)
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(Station,22,Green)]
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14,0)[Bar()]
     +SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Center).VAlign(VAlign_Center)
      [SNew(SHorizontalBox)
       +SHorizontalBox::Slot().AutoWidth()[Label(Title,30,Amber)]
       +SHorizontalBox::Slot().AutoWidth().Padding(4,0,0,0)[Cursor()]]
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14,0)[Bar()]
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(TAttribute<FString>::CreateLambda([Clock]{return Clock?Clock():FString(TEXT("SIGNAL / 47"));}),24,Green)])]
   +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,8)[Rule(Green)]
   +SVerticalBox::Slot().FillHeight(1)[Scroll]
   // FEEL-TIERS-20261117: the status line: why a key that is off did not go, for a few seconds after it was pressed
   +SVerticalBox::Slot().AutoHeight().Padding(0,6,0,0)
    [SNew(STextBlock).Visibility_Lambda([]{return RefusalShown()?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
     .Text_Lambda([]{return FText::FromString(RefusalLine());}).Font(S47Style::Mono(22)).ColorAndOpacity(Amber).WrapTextAt(1150.f)]
   // Below the scroll area, so the way out stays in view however long the page is.
   +SVerticalBox::Slot().AutoHeight().Padding(0,8,0,0)[Footer.IsValid()?Footer.ToSharedRef():SNullWidget::NullWidget]]]
  +SOverlay::Slot()[bReel?S47Kit::FW(SNullWidget::NullWidget):S47Kit::FW(Fx)];
 }
 FW Nav(const TArray<FNav>& Items)
 {
  TSharedRef<SVerticalBox> Box=SNew(SVerticalBox);
  for(const FNav& I:Items)
  {
   const bool Sel=I.bSelected,Attention=I.bAttention;const TFunction<void()> Act=I.Action;
   Box->AddSlot().AutoHeight()
    [SNew(SButton).ButtonStyle(Sel?&SelectedStyle():&PlainStyle()).ContentPadding(FMargin(12,8)).OnHovered_Lambda([]{Hover();}).OnClicked_Lambda([Act]{Key(2);if(Act)Act();return FReply::Handled();})
     [SNew(SHorizontalBox)
      +SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(FText::FromString(I.Label)).Font(S47Style::Mono(26)).ColorAndOpacity(Sel?Ink:Green)]
      +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(FText::FromString(Attention?TEXT("*"):TEXT(""))).Font(S47Style::Mono(26)).ColorAndOpacity_Lambda([Sel]{return FSlateColor((Sel?Ink:Amber)*(CalmNow()?1.f:Pulse(5)));})]]]; // RX-TABS-DUE-20261113: held when calm
   Box->AddSlot().AutoHeight().Padding(8,0)[Rule(Dim)];
  }
  return Box;
 }
 FW Tabs(const TArray<FNav>& Items)
 {
  // Preserve the native buttons and their order when the larger type needs another line.
  TSharedRef<SWrapBox> Box=SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(10,4));
  for(const FNav& I:Items)
  {
   const bool Sel=I.bSelected;const TFunction<void()> Act=I.Action;
   // RX-TABS-DUE-20261113: the due tab (never the selected one). The marker has its own text block and a fixed place, so the label
   // reads as before (the tests find tabs by it) and nothing moves when a tab becomes due.
   const TFunction<bool()> Due=Sel?TFunction<bool()>():I.Due;
   auto Level=[Due]{return Due&&Due()?DueLevel(Now(),CalmNow()):-1.f;};
   const FLinearColor GreenNow=Green,AmberNow=Amber;
   const TSharedRef<SWidget> TabKey=SNew(SButton).ButtonStyle(Sel?&FilledStyle():&PlainStyle()).ContentPadding(FMargin(0,2,16,2)).OnHovered_Lambda([]{Hover();}).OnClicked_Lambda([Act]{Key(2);if(Act)Act();return FReply::Handled();})
     [SNew(SHorizontalBox)
      +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(FMath::Max(16.f,S47Style::TextPx(26)*.48f))[SNew(STextBlock).Text_Lambda([Level]{return FText::FromString(Level()<0?TEXT(""):TEXT("*"));}).Font(S47Style::Mono(26)).ColorAndOpacity(AmberNow)]]
      +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(I.Label)).Font(S47Style::Mono(26))
       .ColorAndOpacity_Lambda([Sel,Level,GreenNow,AmberNow]{if(Sel)return FSlateColor(Ink);const float L=Level();return FSlateColor(L<0?GreenNow:FMath::Lerp(GreenNow,AmberNow,.35f+.65f*L));})]];
   Box->AddSlot()
    [SNew(SOverlay)
     +SOverlay::Slot()[TabKey]
     +SOverlay::Slot()[SNew(SBorder).Visibility(EVisibility::HitTestInvisible).BorderImage(DueOutline()).BorderBackgroundColor_Lambda([Level,AmberNow]{const float L=Level();FLinearColor C=AmberNow;C.A=L<0?0.f:.25f+.75f*L;return FSlateColor(C);})]];
  }
  return SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight()[Box]+SVerticalBox::Slot().AutoHeight().Padding(0,3,0,6)[Rule()];
 }
 // ---- RX-LOOK-20261113 (-> M3, M6): the receiver PC's own frame (see the header) ----
 namespace
 {
  // Round 2: the smallest letters of the receiver's frame are the next step's (S47RxLook::TextFloor).
  constexpr int32 RxSmall=S47RxLook::TextFloor;
  FButtonStyle RxStyle(FLinearColor Normal,FLinearColor Hover,FLinearColor Pressed,FLinearColor Edge,float EdgeWidth,float PadX,float PadY)
  {FButtonStyle B=MakeStyle(Normal,Hover,Pressed,Edge,EdgeWidth);B.SetNormalPadding(FMargin(PadX,PadY)).SetPressedPadding(FMargin(PadX,PadY+1,PadX,PadY-1));return B;}
  const FButtonStyle& RxTabPlain(){static const FButtonStyle S=RxStyle(FLinearColor::Transparent,S47Kit::Css(0x0e3519),S47Kit::Css(0x1b5a2c),FLinearColor::Transparent,0.f,8,3);return S;}
  const FButtonStyle& RxTabFilled(){static const FButtonStyle S=RxStyle(S47Kit::Css(0x8cffa4),S47Kit::Css(0xb4ffc4),S47Kit::Css(0x6fdc88),S47Kit::Css(0x8cffa4),2.f,8,3);return S;}
  const FButtonStyle& RxKeyOutline(){static const FButtonStyle S=RxStyle(S47Kit::Css(0x020a05),S47Kit::Css(0x0e3519),S47Kit::Css(0x1b5a2c),S47Kit::Css(0x8cffa4),2.f,6,3);return S;}
  const FButtonStyle& RxKeyPrimary(){static const FButtonStyle S=RxStyle(S47Kit::Css(0x020a05),S47Kit::Css(0x2a1c05),S47Kit::Css(0x4a3008),S47Kit::Css(0xffb84a),3.f,6,3);return S;}
 }
 // The panel's thin double line; the title's own black box lies over it.
 class SRxPanelFrame:public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SRxPanelFrame){} SLATE_END_ARGS()
  float Top=11;FLinearColor LineNow,DimNow;
  void Construct(const FArguments&){LineNow=Line;DimNow=Dim;SetVisibility(EVisibility::HitTestInvisible);}
  virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(1,1);}
  virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle&,bool)const override
  {
   const FVector2f S(G.GetLocalSize());
   Lines(Out,L,G,{{1.f,Top},{S.X-1,Top},{S.X-1,S.Y-1},{1.f,S.Y-1},{1.f,Top}},LineNow,1.5f);
   Lines(Out,L,G,{{4.f,Top+3},{S.X-4,Top+3},{S.X-4,S.Y-4},{4.f,S.Y-4},{4.f,Top+3}},DimNow,1.f);
   return L+1;
  }
 };
 FW RxPanel(const FString& Title,FW Body,TAttribute<FString> Right)
 {
  // Round 2 (13 November, the first look in the engine: the titles' notes did not read): the title and its note are the next
  // step's size, and the frame's top line stands half a letter down for them.
  const TSharedRef<SRxPanelFrame> Edge=SNew(SRxPanelFrame);Edge->Top=Title.IsEmpty()?1.f:11.f;
  const TSharedRef<SOverlay> O=SNew(SOverlay)
   +SOverlay::Slot()[Edge]
   +SOverlay::Slot().Padding(FMargin(8,Title.IsEmpty()?8:21,8,8))[Body];
  auto Set=[](FW Inner){return SNew(SBorder).BorderImage(Fill()).BorderBackgroundColor(Black).Padding(FMargin(6,0))[Inner];};
  if(!Title.IsEmpty())O->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(FMargin(14,0,0,0))[Set(SNew(STextBlock).Text(FText::FromString(Title)).Font(S47Style::Mono(RxSmall)).ColorAndOpacity(Green))];
  if(Right.IsBound()||!Right.Get().IsEmpty())O->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(FMargin(0,0,14,0))
   [Set(SNew(STextBlock).Text_Lambda([Right]{return FText::FromString(Right.Get());}).Font(S47Style::Mono(RxSmall)).ColorAndOpacity(Green*.85f))];
  return O;
 }
 FW RxKey(const FString& Text,TFunction<void()> Action,bool Primary,TAttribute<bool> Enabled,int32 Size,bool bFocusable)
 {
  return Refusable(SNew(SButton).ButtonStyle(Primary?&RxKeyPrimary():&RxKeyOutline()).ContentPadding(FMargin(2,0)).HAlign(HAlign_Center).VAlign(VAlign_Center).IsEnabled(Enabled).IsFocusable(bFocusable).OnHovered_Lambda([]{Hover();}).OnClicked_Lambda([Action,Primary]{Act(Primary?1:0,Action);return FReply::Handled();})
   [SNew(STextBlock).Text(FText::FromString(Text)).Font(S47Style::Mono(Size)).ColorAndOpacity_Lambda([Primary,Enabled,AmberNow=Amber,GreenNow=Green,OffNow=OffText()]{return FSlateColor(!Enabled.Get()?OffNow:Primary?AmberNow:GreenNow);})],Enabled,TAttribute<FString>());
 }
 class SRxFrame:public SCompoundWidget
 {
 public:
  SLATE_BEGIN_ARGS(SRxFrame){} SLATE_END_ARGS()
  // What the frame's own rows take of the glass's height (units); the body has the rest.
  // (round 2: the header has three lines of the next step's size, and the key row is written in it)
  static constexpr float HeadTall=68,TabsTall=36,BannerTall=50,PromptTall=52,KeysTall=26;
  static constexpr float Chrome=4+HeadTall+4+TabsTall+4+BannerTall+6+4+PromptTall+4+KeysTall+4;
  void Construct(const FArguments&,const FRxFrame& In)
  {
   KeyFn=In.OnKey;Height=In.BodyHeight;
   const FLinearColor GreenNow=Green,AmberNow=Amber,LineNow=Line;
   // The tab row: the page's title in an amber box, then the tabs. A tab is Tabs' own: the same label (the tests find tabs by it),
   // filled green when selected, and the due cue (RX-TABS-DUE-20261113): an amber "*" beside the label while label and frame breathe.
   const TSharedRef<SHorizontalBox> Row=SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,12,0)
     [SNew(SBorder).BorderImage(Outline()).BorderBackgroundColor(AmberNow).Padding(FMargin(10,1))[Label(In.Title,24,AmberNow)]];
   for(int32 I=0;I<In.Tabs.Num();++I)
   {
    const FNav& Item=In.Tabs[I];
    const bool Sel=Item.bSelected;const TFunction<void()> Act=Item.Action;
    const TFunction<bool()> Due=Sel?TFunction<bool()>():Item.Due;
    auto Level=[Due]{return Due&&Due()?DueLevel(Now(),CalmNow()):-1.f;};
    const TSharedRef<SWidget> TabKey=SNew(SButton).ButtonStyle(Sel?&RxTabFilled():&RxTabPlain()).ContentPadding(FMargin(0,0,6,0)).OnHovered_Lambda([]{Hover();}).OnClicked_Lambda([Act]{Key(2);if(Act)Act();return FReply::Handled();})
      [SNew(SHorizontalBox)
       +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(14)[SNew(STextBlock).Text_Lambda([Level]{return FText::FromString(Level()<0?TEXT(""):TEXT("*"));}).Font(S47Style::Mono(26)).ColorAndOpacity(AmberNow)]]
       +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(Item.Label)).Font(S47Style::Mono(26))
        .ColorAndOpacity_Lambda([Sel,Level,GreenNow,AmberNow]{if(Sel)return FSlateColor(Ink);const float Lv=Level();return FSlateColor(Lv<0?GreenNow:FMath::Lerp(GreenNow,AmberNow,.35f+.65f*Lv));})]];
    if(I)Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(3,0)[Label(FString(TEXT("|")),22,LineNow)];
    Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
     [SNew(SOverlay)
      +SOverlay::Slot()[TabKey]
      +SOverlay::Slot()[SNew(SBorder).Visibility(EVisibility::HitTestInvisible).BorderImage(DueOutline()).BorderBackgroundColor_Lambda([Level,AmberNow]{const float Lv=Level();FLinearColor C=AmberNow;C.A=Lv<0?0.f:.25f+.75f*Lv;return FSlateColor(C);})]];
   }
   const FW Page=In.Body.IsValid()?In.Body.ToSharedRef():FW(SNullWidget::NullWidget);
   // The glass is 1200 wide; the picture's margin and the frame's padding take about 120 of it (FS47WrapMark).
   S47Kit::FirstFrameWrap(Page,1075.f);
   Scroll=SNew(SScrollBox);Scroll->AddSlot()[Page];
   // The next step in words, one or two lines, in an amber frame that breathes while it is urgent (never with Calm flashes). The
   // body's height is read here too, once a frame, for whoever sizes a page to it.
   const TAttribute<FString> Prompt=In.Prompt;const TAttribute<bool> Urgent=In.Urgent;
   const TWeakPtr<SScrollBox> Area=Scroll;const TSharedPtr<float> Tall=Height;
   const FW Say=SNew(SBorder).BorderImage(Outline()).BorderBackgroundColor_Lambda([Urgent,AmberNow]{return FSlateColor(AmberNow*(Urgent.Get()&&!CalmNow()?Pulse(4):1.f));}).Padding(FMargin(12,0)).VAlign(VAlign_Center)
    [SNew(STextBlock).Text_Lambda([Prompt,Area,Tall]
     {
      if(const TSharedPtr<SScrollBox> Box=Area.Pin();Box.IsValid()&&Tall.IsValid()){const float H=float(Box->GetTickSpaceGeometry().GetLocalSize().Y);if(H>50.f)*Tall=H;}
      return FText::FromString(RefusalShown()?RefusalLine():Prompt.Get()); // FEEL-TIERS-20261117: a refused key says why here
     }).Font(S47Style::Mono(RxSmall)).ColorAndOpacity(AmberNow).Justification(ETextJustify::Center).WrapTextAt(1040.f)];
   // The key row: the keys that work on this terminal, and nothing else.
   const auto BuildKeys=[&](const TArray<FString>& Names)
   {
    const auto Keys=SNew(SHorizontalBox);
    for(int32 I=0;I<Names.Num();++I)
    {
     if(I)Keys->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8,0)[Label(FString(TEXT("|")),RxSmall,LineNow)];
     Keys->AddSlot().AutoWidth().VAlign(VAlign_Center)[Label(Names[I],RxSmall,GreenNow*.85f)];
    }
    return Keys;
   };
   const auto KeyboardKeys=BuildKeys(In.Keys),PadKeys=BuildKeys(In.PadKeys);
   if(!In.PadKeys.IsEmpty())
   {
    KeyboardKeys->SetVisibility(TAttribute<EVisibility>::CreateLambda([]{return S47Gamepad::UsingGamepad()?EVisibility::Collapsed:EVisibility::Visible;}));
    PadKeys->SetVisibility(TAttribute<EVisibility>::CreateLambda([]{return S47Gamepad::UsingGamepad()?EVisibility::Visible:EVisibility::Collapsed;}));
   }
   const auto Fx=SNew(SGlassFx);Fx->Seed=HumScreen>=0?HumScreen:7;Fx->Jam=JamSource;
   const TFunction<float()> Jam=JamSource;
   // On a bad beat the whole picture loses its hold and jumps sideways a few lines' worth (as Frame: by the flash rule, never when calm).
   const auto Tear=TAttribute<TOptional<FSlateRenderTransform>>::CreateLambda([Jam]
   {
    const float Shift=S47RxLook::TearShift(Now(),Jam?FMath::Clamp(Jam(),0.f,1.f):0.f,CalmNow());
    return Shift!=0.f?TOptional<FSlateRenderTransform>(FSlateRenderTransform(FVector2f(Shift,0))):TOptional<FSlateRenderTransform>();
   });
   const FW Head=In.Header.IsValid()?In.Header.ToSharedRef():FW(SNullWidget::NullWidget),State=In.Banner.IsValid()?In.Banner.ToSharedRef():FW(SNullWidget::NullWidget);
   ChildSlot
   [SNew(SOverlay)
    +SOverlay::Slot()
    [SNew(SBorder).BorderImage(Fill()).BorderBackgroundColor(Black).Padding(FMargin(10,4)).RenderTransform(Tear)
    [SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(HeadTall)[Head]]
     +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[SNew(SBox).HeightOverride(TabsTall).VAlign(VAlign_Center)[Row]]
     +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[SNew(SBox).HeightOverride(BannerTall)[State]]
     +SVerticalBox::Slot().FillHeight(1).Padding(0,6,0,0)[Scroll.ToSharedRef()]
     +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[SNew(SBox).HeightOverride(PromptTall)[Say]]
     +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[SNew(SBox).HeightOverride(KeysTall).Clipping(EWidgetClipping::ClipToBounds)
      [SNew(SBorder).BorderImage(Outline()).BorderBackgroundColor(LineNow).Padding(FMargin(10,0)).VAlign(VAlign_Center)
       [SNew(SOverlay)+SOverlay::Slot()[KeyboardKeys]+SOverlay::Slot()[PadKeys]]]]]]
    +SOverlay::Slot()[Fx]];
  }
  virtual bool SupportsKeyboardFocus()const override{return true;}
  virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& E)override
  {
   if(E.IsRepeat()&&(E.GetKey()==EKeys::Gamepad_LeftShoulder||E.GetKey()==EKeys::Gamepad_RightShoulder))return FReply::Handled();
   // (the handler may build the screen again; nothing of this widget is touched after it)
   const TFunction<bool(const FKey&)> Fn=KeyFn;
   if(Fn&&Fn(E.GetKey())){Key(2);return FReply::Handled();}
   return FReply::Unhandled();
  }
  virtual void Tick(const FGeometry& G,const double InNow,const float InDt)override
  {
   SCompoundWidget::Tick(G,InNow,InDt);
   if(Height.IsValid()&&Scroll.IsValid()){const float H=float(Scroll->GetTickSpaceGeometry().GetLocalSize().Y);if(H>50.f)*Height=H;}
  }
 private:
  TSharedPtr<SScrollBox> Scroll;TSharedPtr<float> Height;TFunction<bool(const FKey&)> KeyFn;
 };
 FW RxFrame(const FRxFrame& In){return SNew(SRxFrame,In);}
 float RxBodyRoom(float High){return High-SRxFrame::Chrome;}
 FW Panel(const FString& Title,FW Body,bool bFilledHeader)
 {
  TSharedRef<SVerticalBox> Box=SNew(SVerticalBox);
  if(!Title.IsEmpty())
  {
   if(bFilledHeader)Box->AddSlot().AutoHeight()[SNew(SBorder).BorderImage(Fill()).BorderBackgroundColor(Green).Padding(FMargin(10,2))[SNew(STextBlock).Text(FText::FromString(Title)).Font(S47Style::Mono(26)).ColorAndOpacity(Ink)]];
   else
   {
    Box->AddSlot().AutoHeight().Padding(10,6,10,4)[SNew(STextBlock).Text(FText::FromString(Title)).Font(S47Style::Mono(30)).ColorAndOpacity(Green)];
    Box->AddSlot().AutoHeight().Padding(10,0)[Rule()];
   }
  }
  Box->AddSlot().AutoHeight().Padding(12,8)[Body];
  return SNew(SBorder).BorderImage(Outline()).BorderBackgroundColor(Line).Padding(2)[Box];
 }
 FW Heading(const FString& V,int32 Size){return SNew(STextBlock).Text(FText::FromString(V)).Font(S47Style::Mono(Size)).ColorAndOpacity(Amber).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>());}
 FW Banner(TAttribute<FString> V,TAttribute<bool> Urgent)
 {
  return SNew(SBorder).BorderImage(Outline()).BorderBackgroundColor_Lambda([Urgent]{return FSlateColor(Amber*(Urgent.Get()?Pulse(4):1.f));}).Padding(FMargin(14,8))
   [SNew(STextBlock).Text_Lambda([V]{return FText::FromString(V.Get());}).Font(S47Style::Mono(28)).ColorAndOpacity(Amber).Justification(ETextJustify::Center).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>())];
 }
 FW Big(TAttribute<FString> V,TFunction<void()> Action,int32 Kind,TAttribute<bool> Enabled,TAttribute<FString> WhyGrey)
 {
  if(WhyGrey.IsSet()){NextWhy=WhyGrey;const FW Inner=Big(V,Action,Kind,Enabled);return Why(Inner,Enabled,WhyGrey);}
  const FButtonStyle* S=Kind==2?&FilledStyle():Kind==1?&PrimaryStyle():&OutlineStyle();
  const TAttribute<FString> Reason=TakeWhy();
  return Refusable(Lead(SNew(SButton).ButtonStyle(S).ContentPadding(FMargin(16,9)).HAlign(HAlign_Center).IsEnabled(Enabled).OnHovered_Lambda([]{Hover();}).OnClicked_Lambda([Action,Kind]{Act(Kind?1:0,Action);return FReply::Handled();})
   [SNew(STextBlock).Text_Lambda([V]{return FText::FromString(V.Get());}).Font(S47Style::Mono(28)).Justification(ETextJustify::Center).AutoWrapText(true).AddMetaData(MakeShared<FS47WrapMark>())
    .ColorAndOpacity_Lambda([Kind,Enabled,OffNow=OffText(),AmberNow=Amber,GreenNow=Green]{return FSlateColor(!Enabled.Get()?OffNow:Kind==2?Ink:Kind==1?AmberNow:GreenNow);})],Kind==1),Enabled,Reason);
 }
 FW Picture(UTexture2D* Image,float Width,const FString& Caption,bool bSelected,TFunction<void()> Action,bool bDue)
 {
  const TSharedPtr<FSlateBrush> B=S47Kit::BrushFor(Image);
  const float H=B.IsValid()?Width*B->ImageSize.Y/FMath::Max(1.,B->ImageSize.X):Width*.72f;
  const FW Face=B.IsValid()?FW(SNew(SImage).Image(B.Get()).ColorAndOpacity(FLinearColor(.46f,1.f,.60f)))
   :FW(SNew(SBorder).BorderImage(Outline()).BorderBackgroundColor(Dim*1.6f).HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(TEXT("NO IMAGE"))).Font(S47Style::Mono(Width>200?24:16)).ColorAndOpacity(Dim*2.2f)]);
  TSharedRef<SVerticalBox> Col=SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(SBox).WidthOverride(Width).HeightOverride(H)[Face]];
  if(!Caption.IsEmpty())Col->AddSlot().AutoHeight().Padding(0,2,0,0)[SNew(STextBlock).Text(FText::FromString(Caption)).Font(S47Style::Mono(18)).ColorAndOpacity(bDue||bSelected?Amber:Green).Justification(ETextJustify::Center)];
  if(!Action)return Col;
  return SNew(SButton).ButtonStyle(bSelected?&PrimaryStyle():&OutlineStyle()).ContentPadding(FMargin(4,4)).HAlign(HAlign_Center).OnHovered_Lambda([]{Hover();}).OnClicked_Lambda([Action]{Key(2);Action();return FReply::Handled();})[Col];
 }
 FW Table(const TArray<FString>& Head,const TArray<float>& Widths,const TArray<FRow>& Rows,int32 Size)
 {
  auto Cells=[&Widths](const TArray<FString>& Values,FLinearColor C,int32 Size,const FString& Badge)
  {
   TSharedRef<SHorizontalBox> H=SNew(SHorizontalBox);
   for(int32 I=0;I<Values.Num();++I)H->AddSlot().FillWidth(Widths.IsValidIndex(I)?Widths[I]:1.f).Padding(6,0)[SNew(STextBlock).Text(FText::FromString(Values[I])).Font(S47Style::Mono(Size)).ColorAndOpacity(C)];
   if(!Badge.IsEmpty())H->AddSlot().AutoWidth().Padding(6,0)[SNew(SBorder).BorderImage(Outline()).BorderBackgroundColor(C).Padding(FMargin(6,0))[SNew(STextBlock).Text(FText::FromString(Badge)).Font(S47Style::Mono(Size-4)).ColorAndOpacity(C)]];
   return H;
  };
  TSharedRef<SVerticalBox> Box=SNew(SVerticalBox);
  if(!Head.IsEmpty()){Box->AddSlot().AutoHeight().Padding(12,6)[Cells(Head,Green,22,FString())];Box->AddSlot().AutoHeight()[Rule()];} // D48-20261110
  for(const FRow& R:Rows)
  {
   const TFunction<void()> Act=R.Action;
   Box->AddSlot().AutoHeight().Padding(0,2)
    [SNew(SButton).ButtonStyle(R.bSelected?&SelectedStyle():&PlainStyle()).ContentPadding(FMargin(6,7)).OnHovered_Lambda([]{Hover();}).OnClicked_Lambda([Act]{Key(2);if(Act)Act();return FReply::Handled();})[Cells(R.Cells,R.bSelected?Ink:Green,Size,R.Badge)]];
   Box->AddSlot().AutoHeight()[Rule(Dim)];
  }
  return SNew(SBorder).BorderImage(Outline()).BorderBackgroundColor(Line).Padding(2)[Box];
 }
 FW Value(const FString& Name,TAttribute<FString> Shown,bool bAmber)
 {
  return SNew(SHorizontalBox)
   // FEEL-TIERS-20261117 (the critic's OPS at 16:9: "NEXT RE DAY 8"): the name keeps its width; a long value wraps under itself
   // at the right instead of pushing the name off the column
   +SHorizontalBox::Slot().AutoWidth().Padding(0,3)[SNew(STextBlock).Text(FText::FromString(Name)).Font(S47Style::Mono(26)).ColorAndOpacity(Green)]
   +SHorizontalBox::Slot().FillWidth(1).Padding(12,3,0,3)[SNew(STextBlock).Text_Lambda([Shown]{return FText::FromString(Shown.Get());}).Font(S47Style::Mono(26)).ColorAndOpacity(bAmber?Amber:Green).Justification(ETextJustify::Right).AutoWrapText(true)];
 }
 class SBar:public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SBar){} SLATE_ATTRIBUTE(float,Amount) SLATE_END_ARGS()
  void Construct(const FArguments& A){Amount=A._Amount;LineNow=Line;DoneNow=bReel?S47Kit::Css(0xa4d890):Green;ActiveNow=Amber;ForceVolatile(true);}
  virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(200,12);}
  virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle&,bool)const override
  {
   const float V=Amount.Get();if(V<0)return L;const FVector2f S(G.GetLocalSize());
   Rect(Out,L,G,FVector2f(0,0),S,LineNow,false);Rect(Out,L+1,G,FVector2f(2,2),FVector2f((S.X-4)*FMath::Clamp(V,0.f,1.f),S.Y-4),V>=.999f?DoneNow:ActiveNow,true);return L+2;
  }
 private:TAttribute<float> Amount;FLinearColor LineNow,DoneNow,ActiveNow; // copied when built, so a reel deck keeps its own colours
 };
 FW Meter(const FString& Name,TAttribute<FString> Shown,TAttribute<float> FillAmount)
 {
  return SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()
    [SNew(SHorizontalBox)
     +SHorizontalBox::Slot().FillWidth(1)[Label(Name,24,Green)]
     +SHorizontalBox::Slot().AutoWidth().Padding(12,0,0,0)[Label(Shown,24,Amber)]]
   +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,6)[SNew(SBar).Amount(FillAmount)];
 }
 FW Display(const FString& Name,TAttribute<FString> Value,TAttribute<FString> State)
 {
  return SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()
    [SNew(SHorizontalBox)
     +SHorizontalBox::Slot().FillWidth(1)[Label(Name,26,Green)]
     +SHorizontalBox::Slot().AutoWidth().Padding(12,0,0,0)[Label(State,26,Amber)]]
   +SVerticalBox::Slot().AutoHeight()[Label(Value,44,Amber)];
 }
 FW Readout(const FString& Name,TAttribute<FString> Shown,TAttribute<float> FillAmount)
 {
  return SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Name)).Font(S47Style::Mono(26)).ColorAndOpacity(Green)]
   +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(STextBlock).Text_Lambda([Shown]{return FText::FromString(Shown.Get());}).Font(S47Style::Mono(34)).ColorAndOpacity(Amber)]
   +SVerticalBox::Slot().AutoHeight().Padding(0,2)[SNew(SBar).Amount(FillAmount)];
 }
 FW Columns(const TArray<TPair<float,FW>>& Cols,float Gap)
 {
  TSharedRef<SHorizontalBox> H=SNew(SHorizontalBox);
  float Sum=0;for(const auto& C:Cols)Sum+=FMath::Max(0.f,C.Key);
  for(int32 I=0;I<Cols.Num();++I)H->AddSlot().FillWidth(Cols[I].Key).Padding(I?Gap*.5f:0.f,0,I+1<Cols.Num()?Gap*.5f:0.f,0)[S47Kit::Share(Cols[I].Value,Sum>0?Cols[I].Key/Sum:1.f)];
  return H;
 }

 FW Split(const TArray<TPair<float,FW>>& Cols)
 {
  TSharedRef<SHorizontalBox> H=SNew(SHorizontalBox);
  float Sum=0;for(const auto& C:Cols)Sum+=FMath::Max(0.f,C.Key);
  for(int32 I=0;I<Cols.Num();++I)
  {
   if(I)H->AddSlot().AutoWidth()[SNew(SBox).WidthOverride(2)[SNew(SBorder).BorderImage(Fill()).BorderBackgroundColor(Line)]];
   H->AddSlot().FillWidth(Cols[I].Key).Padding(14,6).VAlign(VAlign_Center)[S47Kit::Share(Cols[I].Value,Sum>0?Cols[I].Key/Sum:1.f)];
  }
  return SNew(SBorder).BorderImage(Outline()).BorderBackgroundColor(Line).Padding(2)[H];
 }
 FW TitleRow(const FString& Left,TAttribute<FString> Right)
 {
  return SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(Left)).Font(S47Style::Mono(26)).ColorAndOpacity(Green)]
   +SHorizontalBox::Slot().FillWidth(1)
   +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text_Lambda([Right]{return FText::FromString(Right.Get());}).Font(S47Style::Mono(20)).ColorAndOpacity(Green)];
 }
 // --- Live plots ---
 class SSpectrum:public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SSpectrum){} SLATE_END_ARGS()
  TFunction<FS47Rx()> Rx;TFunction<FS47Profile()> Card;TFunction<double()> Q;
  void Construct(const FArguments&){ForceVolatile(true);}
  virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(1100,250);}
  virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle&,bool)const override
  {
   const FVector2f S(G.GetLocalSize());const float X0=66,Y0=42,W=S.X-X0-10,H=S.Y-Y0-28;
   const FS47Rx R=Rx?Rx():FS47Rx();const FS47Profile P=Card?Card():R.Profile();const double Quality=R.bPowered&&Q?FMath::Clamp(Q(),0.,1.):0.;
   auto Fx=[&](double F){return X0+float((F-S47Signal::FMin)/(S47Signal::FMax-S47Signal::FMin))*W;};
   // dB grid and labels, frequency ticks every 0.1 MHz, labels every 0.2 MHz.
   for(int32 I=0;I<=4;++I){const float Y=Y0+H*I/4;Lines(Out,L,G,{{X0,Y},{X0+W,Y}},Dim,1);Text2(Out,L,G,FString::Printf(TEXT("%d"),-110-5*I),4,Y-11,20,Green*.85f);}
   Text2(Out,L,G,TEXT("dB"),18,Y0-34,20,Green*.85f);
   for(int32 I=0;I<=12;++I)
   {
    const float X=X0+W*I/12;Lines(Out,L,G,{{X,Y0},{X,Y0+H}},Dim,1);
    if(I%2==0)Text2(Out,L,G,FString::Printf(TEXT("%.3f"),S47Signal::FMin+.1*I),X-(I==12?62:30),Y0+H+5,16,Green*.85f);
   }
   Lines(Out,L,G,{{X0,Y0},{X0,Y0+H},{X0+W,Y0+H}},Line,1.5f);
   if(!R.bPowered){Text2(Out,L+2,G,TEXT("NO POWER / RECEIVER OFF"),X0+W*.36f,Y0+H*.4f,28,Amber);return L+3;}
   const double T=FPlatformTime::Seconds();const float Tune=Fx(R.Frequency),Peak=Fx(P.F);
   const float Half=FMath::Max(2.f,float(R.Bandwidth/1000/(S47Signal::FMax-S47Signal::FMin)*W*.5));
   const float B0=FMath::Max(X0,Tune-Half),B1=FMath::Min(X0+W,Tune+Half);
   if(B1>B0)FSlateDrawElement::MakeBox(Out,L+1,G.ToPaintGeometry(FVector2f(B1-B0,H),FSlateLayoutTransform(FVector2f(B0,Y0))),Fill(),ESlateDrawEffect::None,FLinearColor(.1f,.5f,.2f,.12f));
   TArray<FVector2f> Trace;Trace.Reserve(361);
   for(int32 I=0;I<=360;++I)
   {
    const double X=X0+W*I/360.,Noise=(FMath::Sin(X*.17+T*4)*2+FMath::Sin(X*.71+T*7)*3+FMath::Sin(I*12.9898+T*11)*1.5)*(R.Bandwidth/35+.2)*H/220;
    const double Amp=(10+120*Quality*R.Gain/100)*H/200;
    const double Y=Y0+H*.80-Noise-Amp*FMath::Exp(-FMath::Square((X-Peak)/FMath::Max(1.,6*W/512.)))-10*H/200*FMath::Exp(-FMath::Square((X-Fx(1420.406))/FMath::Max(1.,40*W/512.)));
    Trace.Add(FVector2f(float(X),FMath::Clamp(float(Y),Y0+2,Y0+H-2)));
   }
   Lines(Out,L+1,G,Trace,FLinearColor(.25f,.8f,.35f,.18f),4);Lines(Out,L+2,G,Trace,Green,1.6f);
   const bool Close=FMath::Abs(Tune-Peak)<150;
   if(Peak>=X0&&Peak<=X0+W)
   {
    Dashed(Out,L+2,G,{Peak,Y0},{Peak,Y0+H},Green,6,2);
    const float LX=Close&&Peak<Tune?Peak-110:Peak+8;
    Text2(Out,L+2,G,TEXT("TARGET"),LX,Y0-42,20,Green);Text2(Out,L+2,G,FString::Printf(TEXT("%.3f"),P.F),LX,Y0-22,20,Green);
   }
   if(Tune>=X0&&Tune<=X0+W)
   {
    Lines(Out,L+3,G,{{Tune,Y0},{Tune,Y0+H}},Amber,2.5f);
    const float LX=Close&&Peak>=Tune?Tune-110:Tune+8;
    Text2(Out,L+3,G,TEXT("TUNED"),LX,Y0-42,20,Amber);Text2(Out,L+3,G,FString::Printf(TEXT("%.3f"),R.Frequency),LX,Y0-22,20,Amber);
   }
   return L+4;
  }
 };
 FW Spectrum(TFunction<FS47Rx()> Receiver,TFunction<FS47Profile()> Card,TFunction<double()> Quality)
 {const auto W=SNew(SSpectrum);W->Rx=Receiver;W->Card=Card;W->Q=Quality;return SNew(SBox).HeightOverride(170)[W];}


 // D48-20261110 (D46-14, Tom: TUNE must have something to do): the spectrum zoomed on the target. The window is a few times the card's
 // tolerance wide, so turning the frequency dial one step moves the amber marker visibly; the peak rises as the carrier lock does.
 class STuneZoom:public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(STuneZoom){} SLATE_END_ARGS()
  TFunction<FS47Rx()> Rx;TFunction<FS47Profile()> Card;TFunction<double()> Q;TFunction<FTuneLook()> Look;
  void Construct(const FArguments&){ForceVolatile(true);}
  virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(1100,190);}
  virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle&,bool)const override
  {
   const FVector2f S(G.GetLocalSize());const float X0=60,Y0=26,W=S.X-X0-10,H=S.Y-Y0-28;
   const FS47Rx R=Rx?Rx():FS47Rx();const FS47Profile P=Card?Card():R.Profile();const double Quality=R.bPowered&&Q?FMath::Clamp(Q(),0.,1.):0.;
   // TUNE-VARIETY-20261124: the job's own look; the window is shifted so the target stands at its own place in it
   const FTuneLook V=Look?Look():FTuneLook();
   const double Half=FMath::Max(.04,P.FTol*5),Lo=P.F-Half-(V.bOn?double(V.Place)*Half:0.);
   auto Fx=[&](double F){return X0+float((F-Lo)/(2*Half))*W;};
   for(int32 I=0;I<=3;++I){const float Y=Y0+H*I/3;Lines(Out,L,G,{{X0,Y},{X0+W,Y}},Dim,1);}
   for(int32 I=0;I<=8;++I)
   {
    const float X=X0+W*I/8;Lines(Out,L,G,{{X,Y0},{X,Y0+H}},I==4&&!V.bOn?Line:Dim,1); // (a varied window has no bright centre line: the target is not there)
    // (round 2, 13 November: the receiver's small words did not read on the glass; these are the next step's size now)
    if(I%2==0){const float Wide=S47RxLook::TextWide(8,RxSmall);Text2(Out,L,G,S47RxLook::Num(Lo+2*Half*I/8,3),X-(I==8?Wide:I==0?0.f:Wide*.5f),Y0+H+3,RxSmall,Green*.85f);}
   }
   Lines(Out,L,G,{{X0,Y0},{X0,Y0+H},{X0+W,Y0+H}},Line,1.5f);
   Text2(Out,L,G,TEXT("ZOOM"),6,Y0-9,RxSmall,Green*.85f);
   if(!R.bPowered){Text2(Out,L+2,G,TEXT("NO POWER / RECEIVER OFF"),X0+W*.36f,Y0+H*.4f,28,Amber);return L+3;}
   // (RX-LOOK gjennomgang 14 Nov: with Calm flashes the noise stands, as the receiver's other traces do)
   const double T=CalmNow()?0.:FPlatformTime::Seconds();const float Peak=Fx(P.F),Tune=Fx(R.Frequency);
   const float Sigma=FMath::Max(3.f,float(P.FTol/(2*Half)*W*.8));
   const float Bw=FMath::Clamp(float(R.Bandwidth/1000./(2*Half)*W),2.f,W);
   const float B0=FMath::Clamp(Tune-Bw*.5f,X0,X0+W),B1=FMath::Clamp(Tune+Bw*.5f,X0,X0+W);
   if(B1>B0)FSlateDrawElement::MakeBox(Out,L+1,G.ToPaintGeometry(FVector2f(B1-B0,H),FSlateLayoutTransform(FVector2f(B0,Y0))),Fill(),ESlateDrawEffect::None,FLinearColor(.1f,.5f,.2f,.12f));
   // SIGNAL-EXT-05 (S47SignalInstrument.h): the neighbour station at its own frequency, a narrow spike while it keys on the monitor's
   // clock (the same marks the monitor plays when the band reaches it); with Calm flashes it stands down, as the rest does
   S47SignalInstrument::FNow Heard;
   const bool bKey=!CalmNow()&&S47SignalInstrument::On()&&S47SignalInstrument::HeardNow(Heard)&&S47SignalInstrument::NeighbourKeyed(Heard.Audio)>0.f;
   const double KeyX=bKey?Fx(Heard.NeighbourMhz):-1e9,KeyAmp=bKey?70.*H/200.:0.,KeySigma=FMath::Max(2.5,double(Sigma)*.35);
   // CROSSTALK-20261125 (S47Crosstalk.h): an unscheduled carrier on the air, a spike of its own while it keys, as tall as it is strong
   S47Crosstalk::FLive Xt;
   const bool bXtLive=!CalmNow()&&S47Crosstalk::LiveNow(Xt);
   // HIVE-MARK-20261203 (s47.hive.Mark; TOTAL-PAKKE.md 2.4 A): the Hive's carrier carries its mark in the sidebands. Week 1 three faint
   // spurs on the low side, only with the GAIN over 70. Week 2 (the lures) a fourth on the other side, too near and lower: a mirrored
   // sideband with one line that no real set makes; each spur lifts on its beat of the mark. Week 3 the spike and the spurs rise 0.6 s
   // before the monitor keys, mirrored, and the noise goes ruler-flat around the carrier (too clean). Week 4 the fourth stands on the
   // amber TUNED line. Nights 28-29 three, and a gap in the grid where the fourth was. Only the CROSSTALK carrier, never the card's.
   using S47HiveMark::EStage;
   const S47HiveMark::FMark Mk=bXtLive&&Xt.bHive?Xt.Mark:S47HiveMark::FMark();
   const bool bMk=Mk.bShow;
   const bool bAhead=bMk&&(Mk.Stage==EStage::FourthFirst||Mk.Stage==EStage::FourthIsYou);
   const bool bXt=bXtLive&&(bAhead?Xt.bKeyedSoon:Xt.bKeyed);
   // HORROR-CRIT3-20261203 (s47.hive.MarkPlain): with the mark shown in week 2 or 4 the carrier is a clear narrow peak while it is in the
   // window, half height between its keys; week 1, week 3 (too clean), 28-30 and the mark off exactly as before
   const bool bPlainMk=S47HiveMark::PlainStage(S47HiveMark::PlainOn(),Mk);
   // HORROR-CRIT4-20261203 (s47.hive.CleanReads; horror critique 4, change 1): nights 28-29 the carrier and its three in the plain sizes,
   // so the three read and the gap after them reads as a gap (0: the old sizes, as before)
   const bool bCleanReads=S47HiveMark::CleanReadsOn();
   const bool bMissPlain=S47HiveMark::MissingPlain(bCleanReads,Mk);
   const bool bPlainLook=bPlainMk||bMissPlain;
   const S47HiveMark::FCarrierLook XtLook=S47HiveMark::CarrierLook(bPlainLook,double(Xt.Level),double(H),bXtLive,bXt,KeySigma);
   const double XtFull=XtLook.Full;
   const double XtX=XtLook.bDraw?Fx(Xt.Mhz):-1e9,XtAmp=XtLook.Amp,XtSigma=XtLook.Sigma;
   const double XtAt=bXtLive?double(Fx(Xt.Mhz)):-1e9,Delta=FMath::Max(double(Fx(Lo+.0008)-Fx(Lo)),KeySigma*1.7);
   double MarkX[4]={-1e9,-1e9,-1e9,-1e9},MarkH[4]={0,0,0,0},GapX=-1e9;
   // HORROR-CRIT4-20261203 (s47.hive.CleanReads): week 3's too-clean zone wide, ruler-flat and hard-edged; week 4 and 0 the old soft zone
   const S47HiveMark::FCleanZone CleanZ=S47HiveMark::CleanZone(bCleanReads,Mk,bAhead,Delta,double(W));
   // HORROR-CRIT3-20261203 (s47.hive.MarkBigOnce; horror critique 3, change 2): the first lure night it shows here, plain: wider and
   // taller spurs that read on the glass without the GAIN; every later night as subtle as before
   const bool bBigMk=bMk&&S47HiveMark::BigNight(S47HiveMark::BigOnceOn(),Mk,Xt.Night,S47HiveMark::FirstShownFrom(S47HiveMark::EChannel::TuneZoom,8));
   // HORROR-CRIT3-20261203 (s47.hive.MarkRising): week 4 never weaker than week 2: its spurs at least the plain once's, the fourth on the
   // dial wide enough to show beside the amber TUNED line drawn over it (0: week 2's ordinary plain sizes, as before)
   const bool bRiseMk=S47HiveMark::RisingStage(S47HiveMark::RisingOn(),bPlainMk,Mk);
   const double SpurW=bBigMk?S47HiveMark::BigSpurPx:bRiseMk?S47HiveMark::RisingSpurPx:bPlainLook?S47HiveMark::PlainSpurPx:S47HiveMark::SpurPx;
   double MarkW[4]={SpurW,SpurW,SpurW,SpurW};
   if(bMk)
   {
    const double Full=XtFull;
    const int32 Beat=S47HiveMark::BeatAt(Mk,Xt.KeyT+(bAhead?.6:0.)),Fourth=S47HiveMark::FourthOf(Mk.Stage);
    const double Side=Mk.bMirror?1.:-1.; // the three on the low side; mirrored in week 3
    // (week 4's fourth on the TUNED line only with the dial well off the card's own peak: never a spur on the target)
    const double PeakWide=double(Sigma)*(!V.bOn?1.:V.Kind==1?.6:V.Kind==2?2.4:.85)*(V.bOn?double(V.Width):1.);
    const bool bTuneIn=Tune>=X0&&Tune<=X0+W&&FMath::Abs(double(Tune)-double(Peak))>2.*PeakWide;
    double BeatT[4];float Cents[4],Lens[4];int32 N=0;S47HiveMark::Beats(Mk.Stage,1.,BeatT,Cents,Lens,N);
    int32 Nth=0;
    for(int32 I=0;I<N;++I)
    {
     const bool bFourth=I==Fourth;
     MarkX[I]=bFourth?(Mk.bOnPlayer&&bTuneIn?double(Tune):XtAt-Side*.62*Delta):XtAt+Side*Delta*double(++Nth);
     if(Mk.Stage==EStage::Three)MarkH[I]=R.Gain>70?Full*.15:0.; // (week 1 as before: barely, with the GAIN; Full is the old height there)
     else MarkH[I]=Full*S47HiveMark::SpurHeightRising(bRiseMk,bPlainLook,bBigMk,bFourth,Beat==I);
     if(CleanZ.bDeadBetween&&Beat!=I)MarkH[I]=0.; // (HORROR-CRIT4-20261203: week 3 ruler-flat between its beats)
     if(bRiseMk&&bFourth)MarkW[I]=S47HiveMark::RisingFourthPx;
    }
    if(Mk.Stage==EStage::Missing)GapX=XtAt-Side*.62*Delta;
   }
   if(GapX>X0&&GapX<X0+W)Rect(Out,L+1,G,FVector2f(float(GapX)-1.5f,Y0),FVector2f(3.f,H),Black,true); // (the empty place: a break in the grid)
   // HORROR-CRIT3-20261203 (s47.hive.HonestNotice): the mark really drawn in the window this frame (the Hive's noticing on TUNE)
   {
    bool bDrawnMk=false;for(int32 K=0;K<4;++K)bDrawnMk|=MarkH[K]>0&&MarkX[K]>X0&&MarkX[K]<X0+W;
    if(bDrawnMk)S47Crosstalk::NoteMarkDrawn();
   }
   TArray<FVector2f> Trace;Trace.Reserve(241);
   // TUNE-VARIETY-20261124: the kind's shape and the job's own figures. The highest point is always the target's: the lobe and the
   // spurs stay well under the locked peak and well away from the hold window, so finding the peak stays the same skill.
   const double Shape=!V.bOn?1.:V.Kind==1?.6:V.Kind==2?2.4:.85;
   const double PeakSigma=double(Sigma)*Shape*(V.bOn?double(V.Width):1.),CoreSigma=double(Sigma)*.7*(V.bOn?double(V.Width):1.);
   const double Sway=V.bOn?.5*FMath::Sin(T*FMath::Abs(double(V.Drift))*1.3):0.;
   const double LobeX=Peak+(double(V.LobeAt)+Sway)*double(Sigma)*FMath::Max(1.,Shape),Run=V.bOn?double(V.Drift)*T*40.:0.;
   for(int32 I=0;I<=240;++I)
   {
    const double X=X0+W*I/240.,Xn=V.bOn?X*double(V.Grain)-Run:X;
    const double Noise=(FMath::Sin(Xn*.31+T*5)*2+FMath::Sin(Xn*.97+T*9)*3+FMath::Sin(I*12.9898+T*13)*1.5)*(R.Bandwidth/35+.2)*H/220*(V.bOn?double(V.Floor):1.);
    // The peak is what the dishes hear, so it follows the lock; a dial far off it hardly shows, one on it stands up.
    const double Amp=(8+130*Quality*(.35+.65*R.Gain/100))*H/200*(V.bOn?double(V.Strength):1.);
    double Signal=Amp*FMath::Exp(-FMath::Square((X-Peak)/PeakSigma));
    if(V.bOn&&V.Kind==2)Signal=Amp*(.55*FMath::Exp(-FMath::Square((X-Peak)/PeakSigma))+.45*FMath::Exp(-FMath::Square((X-Peak)/CoreSigma)));
    if(V.bOn&&V.LobeGain>0)Signal+=Amp*double(V.LobeGain)*FMath::Exp(-FMath::Square((X-LobeX)/(PeakSigma*.8)));
    for(int32 K=0;V.bOn&&K<V.Spurs&&K<2;++K)
    {
     const double SpurX=X0+W*(.5+.5*double(V.SpurAt[K]));
     Signal+=double(V.SpurGain[K])*H/200*(.75+.25*FMath::Sin(T*(7.+3*K)+K))*FMath::Exp(-FMath::Square((X-SpurX)/2.2));
    }
    // HIVE-MARK-20261203: too clean around its carrier from week 3; its sidebands
    const double Clean=S47HiveMark::CleanAt(CleanZ,FMath::Abs(X-XtAt)); // (HORROR-CRIT4-20261203: CleanZone; 0 the old soft ramp exactly)
    double Spurs=0;for(int32 K=0;K<4;++K)if(MarkH[K]>0)Spurs+=MarkH[K]*FMath::Exp(-FMath::Square((X-MarkX[K])/MarkW[K]));
    double Y=Y0+H*.82-Noise*(1.-Clean)-Signal-Spurs-KeyAmp*FMath::Exp(-FMath::Square((X-KeyX)/KeySigma))-XtAmp*FMath::Exp(-FMath::Square((X-XtX)/XtSigma));
    // HORROR-CRIT4-20261203 (s47.hive.CleanReads): nights 28-29, where the fourth should stand the floor drops flat for one beat spacing:
    // no noise and no spur there, but the carrier's own term is kept whole (its flank runs into the gap), so the reading is a clean peak
    // and a flat gap beside it; the card's own peak and the neighbour's key still draw. The gap begins two of the carrier's widths clear
    // of it, so no step falls on the carrier's flank
    if(bMissPlain&&S47HiveMark::InGap(X,GapX,Delta)&&FMath::Abs(X-XtAt)>=2.*XtSigma)Y=Y0+H*(.82+S47HiveMark::GapDipK)-Signal-KeyAmp*FMath::Exp(-FMath::Square((X-KeyX)/KeySigma))-XtAmp*FMath::Exp(-FMath::Square((X-XtX)/XtSigma));
    Trace.Add(FVector2f(float(X),FMath::Clamp(float(Y),Y0+2,Y0+H-2)));
   }
   Lines(Out,L+1,G,Trace,FLinearColor(.25f,.8f,.35f,.18f),4);Lines(Out,L+2,G,Trace,Green,1.6f);
   Dashed(Out,L+2,G,{Peak,Y0},{Peak,Y0+H},Green,6,2);Text2(Out,L+2,G,TEXT("TARGET"),FMath::Min(Peak+8,X0+W-90),Y0-25,RxSmall,Green);
   const bool In=Tune>=X0&&Tune<=X0+W;
   if(In)
   {
    Lines(Out,L+3,G,{{Tune,Y0},{Tune,Y0+H}},Amber,2.5f);
    const float TX=FMath::Clamp(Tune+8,X0,X0+W-140),TY=Y0+H-26;
    // HIVE-MARK-20261203 (TOTAL-PAKKE.md 2.4 C): week 3, the dial held on the Hive's carrier: once a cycle of its mark (7.5 s), for a
    // blink of a few frames (0.07 s), the last digit is a shape that is no digit (a, b, c, d lit, no g: a closed hook) and the point
    // stands one place early
    if(bXtLive&&Xt.bFalseDigit&&FMath::Fmod(FMath::Max(0.,Xt.KeyT),S47HiveMark::CycleS)>=S47HiveMark::CycleS-S47HiveMark::FalseDigitS()) // (HORROR-CRIT3-20261203: 0.3 s with s47.hive.MarkBigOnce)
    {
     FString Fig=S47RxLook::Num(R.Frequency,3);
     const int32 Dot=Fig.Find(TEXT("."));
     if(Dot>0){Fig.RemoveAt(Dot);Fig.InsertAt(Dot-1,TEXT('.'));}
     if(Fig.Len()>0)Fig[Fig.Len()-1]=TEXT(' ');
     Text2(Out,L+3,G,TEXT("TUNED ")+Fig,TX,TY,RxSmall,Amber);
     const float Gx=TX+S47RxLook::TextWide(6+Fig.Len()-1,RxSmall),Gw=S47RxLook::TextWide(1,RxSmall),Gh=float(RxSmall);
     const uint8 Seg=S47HiveMark::FalseDigit();
     const FVector2f A0(Gx+.18f*Gw,TY+.14f*Gh),A1(Gx+.82f*Gw,TY+.14f*Gh),Mid(Gx+.82f*Gw,TY+.5f*Gh),D1(Gx+.82f*Gw,TY+.86f*Gh),D0(Gx+.18f*Gw,TY+.86f*Gh);
     if(Seg&1)Lines(Out,L+4,G,{A0,A1},Amber,2.f);
     if(Seg&2)Lines(Out,L+4,G,{A1,Mid},Amber,2.f);
     if(Seg&4)Lines(Out,L+4,G,{Mid,D1},Amber,2.f);
     if(Seg&8)Lines(Out,L+4,G,{D1,D0},Amber,2.f);
    }
    else Text2(Out,L+3,G,TEXT("TUNED ")+S47RxLook::Num(R.Frequency,3),TX,TY,RxSmall,Amber);
   }
   else
   {
    // R8A-20261117 (the terminal critic: «<< TUNED BELOW THIS WINDOW» did not say which way to turn): the way to turn the dial and how
    // far, on a dark plate at the side the target lies towards (higher frequencies to the right)
    const bool bUp=R.Frequency<Lo;
    const FString Cue=bUp?TEXT("TUNE UP >>  ")+S47RxLook::Num(P.F-R.Frequency,3)+TEXT(" MHz"):TEXT("<< TUNE DOWN  ")+S47RxLook::Num(R.Frequency-P.F,3)+TEXT(" MHz");
    constexpr int32 CueSize=26;const float Wide=S47RxLook::TextWide(Cue.Len(),CueSize);
    const float Cx=bUp?X0+W-Wide-18:X0+18,Cy=Y0+10;
    Rect(Out,L+3,G,FVector2f(Cx-10,Cy-5),FVector2f(Wide+20,float(CueSize)+16),Black,true);
    Rect(Out,L+4,G,FVector2f(Cx-10,Cy-5),FVector2f(Wide+20,float(CueSize)+16),Amber*.8f,false);
    Text2(Out,L+4,G,Cue,Cx,Cy,CueSize,Amber);
   }
   return L+5;
  }
 };
 FW TuneZoom(TFunction<FS47Rx()> Receiver,TFunction<FS47Profile()> Card,TFunction<double()> Quality,float Height,TFunction<FTuneLook()> Look)
 {const auto W=SNew(STuneZoom);W->Rx=Receiver;W->Card=Card;W->Q=Quality;W->Look=Look;return SNew(SBox).HeightOverride(Height)[W];}
 // TUNE-VARIETY-20261124
 int32 TuneKind(int32 Source){return Source==1?1:Source==2?2:0;}
 FTuneLook TuneLook(uint32 Seed,int32 Source,bool bOn)
 {
  FTuneLook V;V.Kind=TuneKind(Source);if(!bOn)return V;
  V.bOn=true;FRandomStream R(int32(Seed^0x5455u));
  const auto Sign=[&R]{return R.FRand()<.5f?-1.f:1.f;};
  V.Place=Sign()*FMath::Lerp(.15f,.6f,R.FRand());
  V.Width=FMath::Lerp(.75f,1.4f,R.FRand());V.Strength=FMath::Lerp(.8f,1.15f,R.FRand());
  if(R.FRand()<.6f){V.LobeAt=Sign()*FMath::Lerp(2.6f,4.2f,R.FRand());V.LobeGain=FMath::Lerp(.18f,.38f,R.FRand());}
  V.Drift=Sign()*FMath::Lerp(.15f,.6f,R.FRand());
  V.Floor=FMath::Lerp(.7f,1.4f,R.FRand());V.Grain=FMath::Lerp(.6f,1.6f,R.FRand());
  // spurs: across the window, but never within a fifth of it of the target (Place is where the target stands)
  V.Spurs=R.RandRange(0,2);
  for(int32 K=0;K<V.Spurs;++K)
  {
   float At=0;for(int32 Try=0;Try<8;++Try){At=FMath::Lerp(-.95f,.95f,R.FRand());if(FMath::Abs(At-V.Place)>=.4f)break;}
   if(FMath::Abs(At-V.Place)<.4f)At=V.Place>0?V.Place-.5f:V.Place+.5f;
   V.SpurAt[K]=FMath::Clamp(At,-.95f,.95f);V.SpurGain[K]=FMath::Lerp(10.f,22.f,R.FRand());
  }
  return V;
 }
 bool FTuneLook::Same(const FTuneLook& O)const
 {
  return bOn==O.bOn&&Kind==O.Kind&&Place==O.Place&&Width==O.Width&&Strength==O.Strength&&LobeAt==O.LobeAt&&LobeGain==O.LobeGain&&Drift==O.Drift
   &&Floor==O.Floor&&Grain==O.Grain&&Spurs==O.Spurs&&SpurAt[0]==O.SpurAt[0]&&SpurAt[1]==O.SpurAt[1]&&SpurGain[0]==O.SpurGain[0]&&SpurGain[1]==O.SpurGain[1];
 }
 float FTuneLook::Apart(const FTuneLook& O)const
 {
  // by eye: the target's place counts most (a fifth of the window is plain), then the width, the lobe, the floor and the spurs
  return FMath::Abs(Place-O.Place)/.2f+FMath::Abs(Width-O.Width)/.25f+FMath::Abs(LobeGain-O.LobeGain)/.15f+FMath::Abs(Floor-O.Floor)/.35f
   +(Spurs!=O.Spurs?1.f:0.f)+(FMath::Sign(Drift)!=FMath::Sign(O.Drift)?.5f:0.f)+(Kind!=O.Kind?2.f:0.f);
 }
 // D48-20261110 (D46-14): a grid of tube-green cells, time across and low frequency at the foot. Brightest cells go amber.
 class SSpectrogram:public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SSpectrogram){} SLATE_END_ARGS()
  TFunction<float(float,float)> Sample;TFunction<bool()> Has;
  void Construct(const FArguments&){ForceVolatile(true);}
  virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(560,120);}
  virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle&,bool)const override
  {
   const FVector2f S(G.GetLocalSize());Rect(Out,L,G,FVector2f(0,0),S,Line,false);
   if(!Has||!Has()||!Sample){Text2(Out,L+1,G,TEXT("NOTHING RECORDED YET"),S.X*.5f-130,S.Y*.5f-12,22,Amber);return L+2;}
   constexpr int32 Cols=56,Rows=12;const float Cw=(S.X-4)/Cols,Ch=(S.Y-4)/Rows;
   for(int32 C=0;C<Cols;++C)for(int32 Rw=0;Rw<Rows;++Rw)
   {
    const float V=FMath::Clamp(Sample((C+.5f)/Cols,1.f-(Rw+.5f)/Rows),0.f,1.f);if(V<.05f)continue;
    const FLinearColor Base=V>.85f?Amber:Green;
    FSlateDrawElement::MakeBox(Out,L+1,G.ToPaintGeometry(FVector2f(Cw+.5f,Ch+.5f),FSlateLayoutTransform(FVector2f(2+C*Cw,2+Rw*Ch))),Fill(),ESlateDrawEffect::None,FLinearColor(Base.R,Base.G,Base.B,.15f+.85f*V));
   }
   return L+2;
  }
 };
 FW Spectrogram(TFunction<float(float,float)> Sample,TFunction<bool()> Has,float Height)
 {const auto W=SNew(SSpectrogram);W->Sample=Sample;W->Has=Has;return SNew(SBox).HeightOverride(Height)[W];}

 class SSkyPlot:public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SSkyPlot){} SLATE_END_ARGS()
  TFunction<FVector2D()> Target,Current;FString Source;
  // Freeform: the marker the player drags. Without these the plot only shows the target.
  TFunction<void(FVector2D)> OnAim;TFunction<bool()> OnTarget;
  TFunction<FVector2D()> SourceAt; // R8A-20261117: the selected source, drawn as a ring (none: not drawn)
  mutable FVector2D Shown=FVector2D(-1,-1);mutable double LastPaint=0;
  // D45-20261110 (Tom: no green flash while hunting with the mouse; a pointer and a sound that say you are getting closer).
  // Over the plot the tube draws its own cursor: a wide, thin frame far from the source that closes into a small bright square
  // as the pointer nears it, amber on it, while a quiet search tick quickens and rises. Freeform only (OnAim set).
  FVector2f HoverLocal=FVector2f::ZeroVector;FVector2D HoverAzEl=FVector2D::ZeroVector;double MovedAt=-10;mutable double NextProbe=0;
  // TRACK-PEAK-20261124: the lock on the source, heard as an even tick for ProbeHold seconds from the moment the marker reaches it
  mutable bool bLockSeen=false,bWasOn=false;mutable double LockAt=-100,NextHold=0;
  bool bPadAim=false,bFineAim=false;
  void Construct(const FArguments&){ForceVolatile(true);}
  virtual bool SupportsKeyboardFocus()const override{return bool(OnAim);}
  virtual void OnFocusLost(const FFocusEvent& E)override
  {
   bPadAim=false;
   SLeafWidget::OnFocusLost(E);
  }
  virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& E)override
  {
   if(!OnAim||!Target)return FReply::Unhandled();
   const FKey K=E.GetKey();
   if(K==EKeys::Gamepad_FaceButton_Bottom)
   {
    if(!E.IsRepeat()){bPadAim=!bPadAim;Key(3);}
    return FReply::Handled();
   }
   if(!bPadAim)return FReply::Unhandled();
   if(K==EKeys::Gamepad_FaceButton_Left)
   {
    if(!E.IsRepeat()){bFineAim=!bFineAim;Key(3);}
    return FReply::Handled();
   }
   FVector2D Direction=FVector2D::ZeroVector;
   if(K==EKeys::Gamepad_DPad_Left)Direction.X=-1;
   if(K==EKeys::Gamepad_DPad_Right)Direction.X=1;
   if(K==EKeys::Gamepad_DPad_Up)Direction.Y=1;
   if(K==EKeys::Gamepad_DPad_Down)Direction.Y=-1;
   if(Direction.IsZero())return FReply::Unhandled();
   // Use the larger step to move away from a marker already snapped to the source.
   const double Step=bFineAim&&!(OnTarget&&OnTarget())?1.:5.;
   const FVector2D Before=Target();
   OnAim(Before+Direction*Step);
   if(NearSource&&Target()!=Before&&!(OnTarget&&OnTarget())&&Now()>=NextProbe)
   {
    Probe(float(NearSource(Target())));
    NextProbe=Now()+.13;
   }
   return FReply::Handled();
  }
  virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(560,360);}
  FVector2D AzElAt(const FGeometry& G,const FVector2D& Screen)const
  {
   const FVector2f S(G.GetLocalSize());const float R=FMath::Min(S.X*.5f-26,S.Y-96);const FVector2f C(S.X*.5f,S.Y-44);
   const FVector2f V=FVector2f(G.AbsoluteToLocal(Screen))-C;const double Rr=FMath::Min(double(V.Size()),double(R));
   const double Th=V.Y>0?(V.X>0?0.:PI):FMath::Atan2(double(-V.Y),double(V.X));
   return FVector2D(180.*(1-Th/PI),90.*(1-Rr/FMath::Max(1.,double(R))));
  }
  void AimFrom(const FGeometry& G,const FVector2D& Screen)const{OnAim(AzElAt(G,Screen));}
  void Track(const FGeometry& G,const FVector2D& Screen){HoverLocal=FVector2f(G.AbsoluteToLocal(Screen));HoverAzEl=AzElAt(G,Screen);MovedAt=Now();}
  float Near()const{return NearSource?FMath::Clamp(float(NearSource(HoverAzEl)),0.f,1.f):0.f;}
  virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)override
  {if(!OnAim||E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();bPadAim=false;Key(3);Track(G,E.GetScreenSpacePosition());AimFrom(G,E.GetScreenSpacePosition());return FReply::Handled();}
  // A drag is heard through the search tick, never flashed and never keyed on every move.
  virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E)override
  {
   if(!OnAim)return FReply::Unhandled();Track(G,E.GetScreenSpacePosition());
   if(!E.IsMouseButtonDown(EKeys::LeftMouseButton))return FReply::Unhandled();AimFrom(G,E.GetScreenSpacePosition());return FReply::Handled();
  }
  // TOM-TRACK-20261117 (Tom, d98: «musepekeren forsvinner når du har funnet det du tracker»): the system pointer was hidden over the
  // plot (EMouseCursor::None) in favour of the drawn frame, and on the source that frame shrinks to an amber square on top of the
  // amber marker and its ring, so the pointer was gone. The system pointer now always shows; the drawn frame stays around it.
  virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle&,bool)const override
  {
   // Half-sky plot: zenith at the centre of the base line, horizon on the rim,
   // azimuth 0 to 180 degrees around the arc, elevation rings at 0, 30 and 60 degrees.
   const FVector2f S(G.GetLocalSize());const float R=FMath::Min(S.X*.5f-26,S.Y-96);const FVector2f C(S.X*.5f,S.Y-44);
   if(OnAim&&S47Gamepad::UsingGamepad())
   {
    const bool bFocus=HasAnyUserFocus().IsSet();
    if(bFocus)Rect(Out,L,G,FVector2f(2,2),S-FVector2f(4,4),Amber,false);
    const FString Hint=bPadAim?FString::Printf(TEXT("D-PAD AIM %d°   X STEP   A DONE"),bFineAim&&!(OnTarget&&OnTarget())?1:5):FString(TEXT("A AIM ARRAY"));
    Text2(Out,L+1,G,Hint,12,S.Y-22,16,bFocus?Amber:Green);
   }
   auto At=[&](FVector2D AzEl){const double Az=FMath::Clamp(AzEl.X,0.,180.),El=FMath::Clamp(AzEl.Y,0.,90.);const double Th=PI*(1-Az/180.),Rr=R*(90-El)/90;return C+FVector2f(float(FMath::Cos(Th)*Rr),float(-FMath::Sin(Th)*Rr));};
   for(const double El:{0.,30.,60.})
   {
    TArray<FVector2f> Arc;for(int32 I=0;I<=60;++I)Arc.Add(At({180.*I/60,El}));Lines(Out,L,G,Arc,El==0?Line:Dim,El==0?2.f:1.f);
    const FVector2f P=At({90,El});Text2(Out,L,G,FString::Printf(TEXT("%d"),int32(El)),P.X+6,P.Y-2,18,Green*.7f);
   }
   for(int32 Az=0;Az<=180;Az+=30)
   {
    const FVector2f P=At({double(Az),0});Lines(Out,L,G,{C,P},Dim,1);const FVector2f D=(P-C).GetSafeNormal();
    Text2(Out,L,G,FString::Printf(TEXT("%d"),Az),P.X+D.X*18-12,P.Y+D.Y*18-10,18,Green*.85f);
   }
   Lines(Out,L,G,{C-FVector2f(R+8,0),C+FVector2f(R+8,0)},Line,2);
   Text2(Out,L,G,TEXT("AZ"),C.X+R-10,C.Y+12,18,Green*.85f);Text2(Out,L,G,TEXT("ZENITH"),C.X-30,C.Y+12,18,Green*.7f);
   const double T=FPlatformTime::Seconds();const double Dt=LastPaint>0?FMath::Clamp(T-LastPaint,0.,.25):.25;LastPaint=T;
   const FVector2D Want=Current?Current():FVector2D(0,0),Aim=Target?Target():FVector2D(0,0);
   if(Shown.X<0)Shown=Want;Shown+=(Want-Shown)*FMath::Min(1.,Dt*8.);
   const FVector2f Tp=At(Aim),Cp=At(Shown);
   auto Circle=[](FVector2f Centre,float Radius){TArray<FVector2f> Ring;for(int32 I=0;I<=40;++I){const float A=2*PI*I/40;Ring.Add(Centre+FVector2f(FMath::Cos(A),FMath::Sin(A))*Radius);}return Ring;};
   if(FVector2D::Distance(Shown,Aim)>.3)Dashed(Out,L+1,G,Cp,Tp,Green*.45f,5,1.5f);
   // R8A-20261117 (the terminal critic: the plot never showed where to drag to): the selected source as a pale amber ring with its
   // name (no guide line, so pointing stays a task)
   const bool bMarkerOn=OnTarget&&OnTarget();
   // TOM-TRACK-20261117 (Tom: the ring made it too easy): SourceAt gives X<0 until the player has found the source by ear
   const FVector2D SrcAzEl=SourceAt?SourceAt():FVector2D(-1,-1);const bool bSrc=SrcAzEl.X>=0;
   if(bSrc)
   {
    const FLinearColor Sun=S47Kit::Css(0xffd060);const FVector2f Sp=At(SrcAzEl);
    Lines(Out,L+1,G,Circle(Sp,18),Sun,2.f);
    Text2(Out,L+1,G,TEXT("SOURCE"),Sp.X+24,Sp.Y-30,18,Sun);
    // no line from the + to the ring: finding the way there stays the player's task (review 17 Nov)
   }
   if(bMarkerOn)Lines(Out,L+2,G,Circle(Tp,22+8*Pulse(3)),Amber,2.f);
   const float Arm=13+3*Pulse(4);
   Lines(Out,L+2,G,{Tp-FVector2f(Arm,0),Tp+FVector2f(Arm,0)},Amber,3.f);Lines(Out,L+2,G,{Tp-FVector2f(0,Arm),Tp+FVector2f(0,Arm)},Amber,3.f);
   Rect(Out,L+2,G,Tp-FVector2f(6,6),FVector2f(12,12),Amber,false);
   Rect(Out,L+3,G,Cp-FVector2f(8,8),FVector2f(16,16),Green,false);Lines(Out,L+3,G,{Cp-FVector2f(5,5),Cp+FVector2f(5,5)},Green,1.5f);
   // D45-20261110: the operator's own cursor and the search tick, while the pointer is on the plot
   if(OnAim&&IsHovered()&&MovedAt>0) // (not before the pointer has moved: HoverLocal is still the corner)
   {
    const float N=Near();const bool bOn=N>=1;const FLinearColor Col=bOn?Amber:Green*FMath::Lerp(.65f,1.f,N);
    const float Gap=FMath::Lerp(34.f,7.f,N*N),Leg=FMath::Lerp(9.f,5.f,N),W=FMath::Lerp(1.5f,2.6f,N);const FVector2f P=HoverLocal;
    for(const FVector2f Q:{FVector2f(-1,-1),FVector2f(1,-1),FVector2f(1,1),FVector2f(-1,1)})
    {const FVector2f K=P+Q*Gap;Lines(Out,L+4,G,{K-FVector2f(Q.X*Leg,0),K,K-FVector2f(0,Q.Y*Leg)},Col,W);}
    Rect(Out,L+4,G,P-FVector2f(1.5f,1.5f),FVector2f(3,3),Col,true);
    // slow ticks far off, a fast chatter close in; only while the hand moves, so a resting pointer is quiet
    if(T>NextProbe+1)NextProbe=T;
    if(T-MovedAt<.6&&ProbeSink&&T>=NextProbe&&!(bMarkerOn&&T-LockAt<ProbeHold)){ProbeSink(N);NextProbe=T+FMath::Lerp(.46,.07,FMath::Pow(double(N),1.6));}
   }
   // TRACK-PEAK-20261124: the lock holds an even tick for a moment, hand moving or not (a page opened on the source is no new lock)
   if(OnAim&&ProbeSink&&ProbeHold>0)
   {
    if(!bLockSeen){bLockSeen=true;bWasOn=bMarkerOn;}
    else if(bMarkerOn&&!bWasOn){LockAt=T;NextHold=T;}
    bWasOn=bMarkerOn;
    if(bMarkerOn&&T-LockAt<ProbeHold&&T>=NextHold){ProbeSink(1.f);NextHold=T+ProbeHoldGap;}
   }
   Lines(Out,L+1,G,{{10,14},{26,14}},Amber,2.5f);Lines(Out,L+1,G,{{18,6},{18,22}},Amber,2.5f);Text2(Out,L+1,G,OnAim?FString(TEXT("YOUR MARKER")):TEXT("TARGET ")+Source.Left(12),34,3,18,Green);
   Rect(Out,L+1,G,FVector2f(12,32),FVector2f(12,12),Green,false);Text2(Out,L+1,G,TEXT("ARRAY (CURRENT)"),34,28,18,Green);
   if(bSrc){const FLinearColor Sun=S47Kit::Css(0xffd060);Lines(Out,L+1,G,Circle(FVector2f(18,62),7),Sun,1.5f);Text2(Out,L+1,G,TEXT("SOURCE"),34,53,18,Sun);}
   return L+5;
  }
 };
 FW SkyPlot(TFunction<FVector2D()> Target,TFunction<FVector2D()> Current,const FString& Source,TFunction<void(FVector2D)> OnAim,TFunction<bool()> OnTarget,TFunction<FVector2D()> SourceAt)
 {const auto W=SNew(SSkyPlot);W->Target=Target;W->Current=Current;W->Source=Source;W->OnAim=OnAim;W->OnTarget=OnTarget;W->SourceAt=SourceAt;return SNew(SBox).HeightOverride(400)[W];}

 class SFivePoint:public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SFivePoint){} SLATE_END_ARGS()
  TFunction<int32()> Done;TFunction<bool()> Running,Required;TFunction<void(int32)> Pick;
  void Construct(const FArguments&){ForceVolatile(true);}
  virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(300,230);}
  // LOOP-DESK-20261120: a click on (or near) a point of the cross is that point's
  virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)override
  {
   if(!Pick||E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
   const FVector2f S(G.GetLocalSize());const FVector2f C(S.X*.5f,S.Y*.5f+4);const float Dx=S.X*.36f,Dy=S.Y*.33f;
   const FVector2f P[5]={C+FVector2f(0,-Dy),C+FVector2f(0,Dy),C+FVector2f(Dx,0),C+FVector2f(-Dx,0),C};
   const FVector2f At(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
   int32 Best=-1;float Closest=40.f;for(int32 I=0;I<5;++I){const float D=FVector2f::Distance(At,P[I]);if(D<Closest){Closest=D;Best=I;}}
   if(Best<0)return FReply::Unhandled();
   Key(0);Pick(Best);return FReply::Handled();
  }
  virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle&,bool)const override
  {
   const FVector2f S(G.GetLocalSize());const FVector2f C(S.X*.5f,S.Y*.5f+4);const float Dx=S.X*.36f,Dy=S.Y*.33f;
   const bool Need=!Required||Required();const int32 N=Done?FMath::Clamp(Done(),0,5):0;const bool Run=Running&&Running();
   // Measurement order of the session's calibration cross: north, south, east, west, centre.
   const FVector2f P[5]={C+FVector2f(0,-Dy),C+FVector2f(0,Dy),C+FVector2f(Dx,0),C+FVector2f(-Dx,0),C};
   const TCHAR* Names[5]={TEXT("NORTH"),TEXT("SOUTH"),TEXT("EAST"),TEXT("WEST"),TEXT("CENTRE")};
   const FLinearColor Base=Need?Green:Dim*1.6f;
   Dashed(Out,L,G,P[3],P[2],Base*.7f,6,1.5f);Dashed(Out,L,G,P[0],P[1],Base*.7f,6,1.5f);
   for(int32 I=0;I<5;++I)
   {
    const bool Filled=I<N,Active=Run&&I==N;const float Sz=Active?16+4*Pulse(6):16;
    Rect(Out,L+1,G,P[I]-FVector2f(Sz*.5f,Sz*.5f),FVector2f(Sz,Sz),Filled||Active?Amber:Base,Filled);
    const float Ly=I==0?P[I].Y-34:P[I].Y+12;const float Lx=P[I].X-float(FCString::Strlen(Names[I]))*5;
    Text2(Out,L+1,G,Names[I],Lx,Ly,18,Base);
   }
   if(!Need)Text2(Out,L+2,G,TEXT("NOT REQUIRED"),C.X-60,2,18,Amber*.8f);
   return L+3;
  }
 };
 FW FivePoint(TFunction<int32()> Done,TFunction<bool()> Running,TFunction<bool()> Required,TFunction<void(int32)> Pick)
 {const auto W=SNew(SFivePoint);W->Done=Done;W->Running=Running;W->Required=Required;W->Pick=Pick;return SNew(SBox).HeightOverride(230)[W];}

 class SAntennaCell:public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SAntennaCell){} SLATE_END_ARGS()
  TFunction<FString()> Label;TFunction<int32()> State;TFunction<void()> Click;
  void Construct(const FArguments&){ForceVolatile(true);}
  virtual bool SupportsKeyboardFocus()const override{return bool(Click);}
  virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& E)override
  {
   const FKey K=E.GetKey();
   if(!Click||(K!=EKeys::Gamepad_FaceButton_Bottom&&K!=EKeys::Enter&&K!=EKeys::SpaceBar))return FReply::Unhandled();
   if(!E.IsRepeat()){Key(0);Click();}
   return FReply::Handled();
  }
  virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(64,64);}
  virtual FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& E)override{if(E.GetEffectingButton()==EKeys::LeftMouseButton&&Click){Key(0);Click();return FReply::Handled();}return FReply::Unhandled();}
  virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle&,bool)const override
  {
   const FVector2f S(G.GetLocalSize());const int32 St=State?State():0;
   const FLinearColor C=St==1?GridAmber:St==2?Red:St==3?Green*Pulse(7):Green;const bool Filled=St==1||St==2;
   Rect(Out,L,G,FVector2f(2,2),S-FVector2f(4,4),C,Filled);if(Filled)Rect(Out,L+1,G,FVector2f(2,2),S-FVector2f(4,4),C,false);
   const FString T=Label?Label():FString();const float Tw=float(T.Len())*12.f;
   Text2(Out,L+2,G,T,(S.X-Tw)*.5f,(S.Y-30)*.5f,26,Filled?Ink:C);
   if(Click&&HasAnyUserFocus().IsSet())Rect(Out,L+3,G,FVector2f(0,0),S,Amber,false);
   return L+4;
  }
 };
 FW AntennaGrid(int32 Count,TFunction<FString(int32)> LabelOf,TFunction<int32(int32)> State,TFunction<void(int32)> Pick)
 {
  TSharedRef<SUniformGridPanel> Grid=SNew(SUniformGridPanel).SlotPadding(FMargin(4));
  for(int32 I=0;I<Count;++I)
  {
   const auto Cell=SNew(SAntennaCell);Cell->Label=[LabelOf,I]{return LabelOf?LabelOf(I):FString::Printf(TEXT("S%02d"),I+1);};Cell->State=[State,I]{return State?State(I):0;};
   if(Pick)Cell->Click=[Pick,I]{Pick(I);};
   Grid->AddSlot(I%9,I/9).HAlign(HAlign_Fill).VAlign(VAlign_Fill)[SNew(SBox).MinDesiredWidth(64).HeightOverride(66)[Cell]];
  }
  return Grid;
 }
 static bool PadControlsSelfTest(TArray<FString>& Report)
 {
  const auto Event=[](FKey K,bool bRepeat=false){return FKeyEvent(K,FModifierKeysState(),0,bRepeat,0,0);};
  const FGeometry Geometry;
  FVector2D Aim(40,40);
  const auto Plot=SNew(SSkyPlot);
  Plot->Target=[&Aim]{return Aim;};
  Plot->OnAim=[&Aim](FVector2D At){Aim=At;};
  const auto PlotKey=[&](FKey K){return Plot->OnKeyDown(Geometry,Event(K)).IsEventHandled();};
  const bool bStartsInNavigation=!PlotKey(EKeys::Gamepad_DPad_Right);
  PlotKey(EKeys::Gamepad_FaceButton_Bottom);
  const bool bCoarse=PlotKey(EKeys::Gamepad_DPad_Right)&&Aim==FVector2D(45,40);
  PlotKey(EKeys::Gamepad_FaceButton_Left);
  const bool bFine=PlotKey(EKeys::Gamepad_DPad_Up)&&Aim==FVector2D(45,41);
  PlotKey(EKeys::Gamepad_FaceButton_Bottom);
  const bool bAim=bStartsInNavigation&&bCoarse&&bFine&&!PlotKey(EKeys::Gamepad_DPad_Up);

  int32 Picks=0;
  const auto Cell=SNew(SAntennaCell);
  const bool bReadOnly=!Cell->SupportsKeyboardFocus();
  Cell->Click=[&Picks]{++Picks;};
  const bool bSelectable=Cell->SupportsKeyboardFocus();
  Cell->OnKeyDown(Geometry,Event(EKeys::Gamepad_FaceButton_Bottom));
  Cell->OnKeyDown(Geometry,Event(EKeys::Gamepad_FaceButton_Bottom,true));
  const bool bGrid=bReadOnly&&bSelectable&&Picks==1;
  Report.Add(bAim?TEXT("ok freeform terminal: A enters and exits array aim; D-pad moves both axes and X changes the step"):TEXT("FAIL freeform terminal: array aim mode, direction or step"));
  Report.Add(bGrid?TEXT("ok freeform terminal: only selectable antennas take focus; A selects once"):TEXT("FAIL freeform terminal: antenna input or focus"));
  return bAim&&bGrid;
 }
 // D45-20261110: the reel deck's faceplate (see the header). The header row is Frame's own, kept apart so that the glass's frame
 // can change without the deck; the body sits in a clipping box of the faceplate's height and never scrolls.
 FW Faceplate(const FString& Title,FW Body,TSharedPtr<SWidget> Footer)
 {
  const TFunction<FString()> Clock=ClockSource;
  const FString Station=StationSource.IsEmpty()?FString(TEXT("SARO / LOCAL WORKSTATION")):StationSource;
  auto Bar=[]{return SNew(STextBlock).Text(FText::FromString(TEXT("|"))).Font(S47Style::Mono(26)).ColorAndOpacity(Green);};
  S47Kit::FirstFrameWrap(Body,1176.f);
  return SNew(SBorder).BorderImage(Fill()).BorderBackgroundColor(Black).Padding(FMargin(12,6))
  [SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()
    [SNew(SHorizontalBox)
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(Station,22,Green)]
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14,0)[Bar()]
     +SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Center).VAlign(VAlign_Center)[Label(Title,30,Amber)]
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14,0)[Bar()]
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(TAttribute<FString>::CreateLambda([Clock]{return Clock?Clock():FString(TEXT("SIGNAL / 47"));}),24,Green)]]
   +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,8)[Rule(Green)]
   +SVerticalBox::Slot().FillHeight(1)[SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[Body]]
   +SVerticalBox::Slot().AutoHeight().Padding(0,8,0,0)[Footer.IsValid()?Footer.ToSharedRef():SNullWidget::NullWidget]];
 }
 FW Lamp(TAttribute<FLinearColor> Lit,float Size)
 {return SNew(SBox).WidthOverride(Size).HeightOverride(Size)[SNew(SBorder).BorderImage(Solid()).BorderBackgroundColor_Lambda([Lit]{return FSlateColor(Lit.Get());})];}
 FW Note(TAttribute<FString> Value,int32 Size,TAttribute<FLinearColor> Colour,bool bWrap)
 {
  const TSharedRef<STextBlock> Block=SNew(STextBlock).Text_Lambda([Value]{return FText::FromString(Value.Get());}).Font(S47Style::Mono(Size)).ColorAndOpacity_Lambda([Colour]{return FSlateColor(Colour.Get());}).AutoWrapText(bWrap);
  if(bWrap)Block->AddMetadata(MakeShared<FS47WrapMark>());
  return Block;
 }
 // ---- OPS-RECORDS-20261115: the records list that fills the glass (see the header) ----------------------------------------------
 FString FitWords(const FString& Text,float Width,TFunctionRef<float(const FString&)> Measure)
 {
  if(Width<=0)return FString();
  if(Measure(Text)<=Width)return Text;
  static const FString Dots=TEXT("...");
  FString Cut=Text;
  for(;;)
  {
   int32 Space=INDEX_NONE;Cut.FindLastChar(TEXT(' '),Space);
   if(Space<=0)break;
   Cut.LeftInline(Space);
   FString Try=Cut;Try.TrimEndInline();
   while(!Try.IsEmpty()&&(Try[Try.Len()-1]==TEXT(',')||Try[Try.Len()-1]==TEXT(';')||Try[Try.Len()-1]==TEXT(':')||Try[Try.Len()-1]==TEXT('/')||Try[Try.Len()-1]==TEXT('-')||Try[Try.Len()-1]==TEXT('.'))){Try.LeftChopInline(1);Try.TrimEndInline();}
   if(!Try.IsEmpty()&&Measure(Try+Dots)<=Width)return Try+Dots;
  }
  // one word longer than the cell
  FString Word=Text;int32 Space=INDEX_NONE;if(Word.FindChar(TEXT(' '),Space))Word.LeftInline(Space);
  while(Word.Len()>1&&Measure(Word+Dots)>Width)Word.LeftChopInline(1);
  return Measure(Word+Dots)<=Width?Word+Dots:FString();
 }
 namespace
 {
  float MeasureX(const FString& S,const FSlateFontInfo& F)
  {
   if(!FSlateApplication::IsInitialized()||!FSlateApplication::Get().GetRenderer())return .4f*F.Size/.75f*S.Len();
   return float(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(S,F).X);
  }
  const FButtonStyle& RowStyle(){static const FButtonStyle S=MakeStyle(FLinearColor::Transparent,S47Kit::Css(0x8cffa4,.10f),S47Kit::Css(0x8cffa4,.18f),FLinearColor::Transparent,0.f).SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));return S;}
  // A line of text that ends at a word when its column is too narrow for it (FitWords), measured again when the column changes.
  class SFitText:public SCompoundWidget
  {
  public:
   SLATE_BEGIN_ARGS(SFitText){} SLATE_ARGUMENT(FString,Value) SLATE_ARGUMENT(FSlateFontInfo,Font) SLATE_ATTRIBUTE(FSlateColor,Colour) SLATE_END_ARGS()
   void Construct(const FArguments& A)
   {
    Full=A._Value;FontNow=A._Font;SetClipping(EWidgetClipping::ClipToBounds);
    ChildSlot[SAssignNew(Block,STextBlock).Text(FText::FromString(Full)).Font(FontNow).ColorAndOpacity(A._Colour)];
   }
   virtual void Tick(const FGeometry& G,const double InNow,const float InDt)override
   {
    SCompoundWidget::Tick(G,InNow,InDt);
    const float W=float(G.GetLocalSize().X);
    if(W<=1.f||FMath::Abs(W-FitW)<.5f)return;
    FitW=W;const FSlateFontInfo F=FontNow;
    Block->SetText(FText::FromString(FitWords(Full,W,[&F](const FString& S){return MeasureX(S,F);})));
   }
   virtual FVector2D ComputeDesiredSize(float Scale)const override{const FVector2D D=SCompoundWidget::ComputeDesiredSize(Scale);return FVector2D(FMath::Min(D.X,24.),D.Y);}
  private:
   FString Full;FSlateFontInfo FontNow;TSharedPtr<STextBlock> Block;float FitW=-1.f;
  };
  class SRecordList:public SCompoundWidget
  {
  public:
   SLATE_BEGIN_ARGS(SRecordList){} SLATE_END_ARGS()
   void Construct(const FArguments&,const FRecordList& InList)
   {
    In=InList;Sel=In.Rows.IsEmpty()?-1:FMath::Clamp(In.Selected,0,In.Rows.Num()-1);
    FontNow=S47Style::Mono(float(In.Size));HeadFont=S47Style::Mono(20.f);
    CharW=FMath::Max(4.f,MeasureX(TEXT("0000000000"),FontNow)/10.f);
    GreenNow=Green;AmberNow=Amber;LineNow=Line;DimNow=Dim;
    // which columns have something to show
    const int32 Cols=In.Head.Num();Shown.Init(false,Cols);Chars.Init(1,Cols);
    for(int32 C=0;C<Cols;++C)
    {
     const float Wd=In.Widths.IsValidIndex(C)?In.Widths[C]:1.f;
     int32 Longest=0;bool bAny=false;
     for(const FRecordRow& R:In.Rows)if(R.Cells.IsValidIndex(C)&&!R.Cells[C].IsEmpty()){bAny=true;Longest=FMath::Max(Longest,R.Cells[C].Len());}
     Shown[C]=bAny||(Wd>0&&In.Rows.IsEmpty());
     Chars[C]=Wd>0?0:FMath::Clamp(FMath::Max(Longest,In.Head[C].Len()),1,FMath::Max(1,FMath::RoundToInt(-Wd)));
    }
    Build(900.f);
   }
   virtual bool SupportsKeyboardFocus()const override{return true;}
   virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& E)override
   {
    const FKey K=E.GetKey();
    const bool Up=K==EKeys::Up||K==EKeys::Gamepad_DPad_Up||K==EKeys::Gamepad_LeftStick_Up;
    const bool Down=K==EKeys::Down||K==EKeys::Gamepad_DPad_Down||K==EKeys::Gamepad_LeftStick_Down;
    const bool Left=K==EKeys::Left||K==EKeys::Gamepad_DPad_Left||K==EKeys::Gamepad_LeftStick_Left;
    const bool Right=K==EKeys::Right||K==EKeys::Gamepad_DPad_Right||K==EKeys::Gamepad_LeftStick_Right;
    const bool Accept=K==EKeys::Enter||K==EKeys::SpaceBar||K==EKeys::Gamepad_FaceButton_Bottom;
    if(K==EKeys::Gamepad_LeftShoulder||K==EKeys::Gamepad_RightShoulder||K==EKeys::Tab)
    {
     if(!In.OnTab)return FReply::Unhandled();
     const int32 Dir=K==EKeys::Gamepad_LeftShoulder||(K==EKeys::Tab&&E.IsShiftDown())?-1:1;
     Key(2);const TFunction<void(int32)> Fn=In.OnTab;Fn(Dir);return FReply::Handled(); // (the owner builds the page again: nothing of this is touched after)
    }
    if(K==EKeys::Gamepad_RightStick_Up||K==EKeys::Gamepad_RightStick_Down){ScrollDetail(K==EKeys::Gamepad_RightStick_Up?-1:1);return FReply::Handled();}
    if(bReading)
    {
     if(Up||Down){ScrollDetail(Up?-1:1);return FReply::Handled();}
     if(K==EKeys::PageUp||K==EKeys::PageDown){ScrollDetail(K==EKeys::PageUp?-6:6);return FReply::Handled();}
     if(Left||Accept){bReading=false;Key(0);return FReply::Handled();}
     return FReply::Unhandled();
    }
    if(Sel<0)return Left?FReply::Unhandled():FReply::Handled(); // nothing to choose; the keys stay here, LEFT goes to the menu
    if(Up||Down){Pick(FMath::Clamp(Sel+(Up?-1:1),0,In.Rows.Num()-1));return FReply::Handled();}
    if(K==EKeys::PageUp||K==EKeys::PageDown||K==EKeys::Gamepad_LeftTrigger||K==EKeys::Gamepad_RightTrigger){Pick(FMath::Clamp(Sel+(K==EKeys::PageUp||K==EKeys::Gamepad_LeftTrigger?-1:1)*PageRows(),0,In.Rows.Num()-1));return FReply::Handled();}
    if(K==EKeys::Home||K==EKeys::End){Pick(K==EKeys::Home?0:In.Rows.Num()-1);return FReply::Handled();}
    if(Accept){Open();return FReply::Handled();}
    if(Right){bReading=true;Key(0);return FReply::Handled();}
    return FReply::Unhandled(); // LEFT: on to the OPS menu
   }
   virtual void Tick(const FGeometry& G,const double InNow,const float InDt)override
   {
    SCompoundWidget::Tick(G,InNow,InDt);
    // The height left on the glass under the list's top: the frame's own scroll box, less what stands above this.
    if(!Outer.IsValid())for(TSharedPtr<SWidget> P=GetParentWidget();P.IsValid();P=P->GetParentWidget())if(P->GetType()==FName(TEXT("SScrollBox"))){Outer=StaticCastSharedPtr<SScrollBox>(P);break;}
    if(const TSharedPtr<SScrollBox> S=Outer.Pin())
    {
     const FGeometry& SG=S->GetTickSpaceGeometry();
     const float Top=float(SG.AbsoluteToLocal(G.GetAbsolutePosition()).Y)+S->GetScrollOffset();
     const float Want=FMath::Max(MinHigh(),float(SG.GetLocalSize().Y)-Top-4.f);
     if(float(SG.GetLocalSize().Y)>50.f&&FMath::Abs(Want-High)>1.f){High=Want;Invalidate(EInvalidateWidgetReason::Layout);}
    }
    const float W=float(G.GetLocalSize().X);
    if(W>50.f&&Side(W)!=bSide)Build(W);
    if(bScrollTo&&List.IsValid()&&RowWidgets.IsValidIndex(Sel)){bScrollTo=false;List->ScrollDescendantIntoView(RowWidgets[Sel],false,EDescendantScrollDestination::IntoView);}
   }
  private:
   FRecordList In;int32 Sel=-1;bool bReading=false,bSide=true,bScrollTo=true;float High=560.f,CharW=10.f;
   FSlateFontInfo FontNow,HeadFont;FLinearColor GreenNow,AmberNow,LineNow,DimNow;
   TArray<bool> Shown;TArray<int32> Chars;TArray<TSharedRef<SWidget>> RowWidgets;
   TSharedPtr<SScrollBox> List,DetailScroll;TSharedPtr<SBox> DetailHolder;TWeakPtr<SScrollBox> Outer;
   float MinHigh()const{return 8*(CharW*2.6f+10.f);}
   float CellPx(int32 C)const{return Chars[C]*CharW+12.f;}
   float FixedPx(bool bDrop)const{float Px=CharW*1.5f+16.f;for(int32 C=0;C<Chars.Num();++C)if(Shown[C]&&Chars[C]>0&&!(bDrop&&Optional(C)))Px+=CellPx(C);return Px;}
   // the columns a narrow list gives up first: those between the first and the title (TIME, PLACE), the detail still says them
   bool Optional(int32 C)const{return C>0&&Chars[C]>0&&C+1<Chars.Num()&&In.Widths.IsValidIndex(C+1)&&(In.Widths[C+1]>0||Optional(C+1));}
   float DetailPx(float W)const{return FMath::Max(28.f*CharW+28.f,.34f*W);}
   bool Side(float W)const{return W-DetailPx(W)-14.f>=FixedPx(false)+20.f*CharW;}
   int32 PageRows()const{const float H=List.IsValid()?float(List->GetTickSpaceGeometry().GetLocalSize().Y):400.f;return FMath::Max(1,int32(H/(CharW*2.6f+10.f))-1);}
   void ScrollDetail(int32 Lines){if(DetailScroll.IsValid())DetailScroll->SetScrollOffset(FMath::Clamp(DetailScroll->GetScrollOffset()+Lines*CharW*2.5f*1.6f,0.f,DetailScroll->GetScrollOffsetOfEnd()));}
   void Pick(int32 I)
   {
    if(I==Sel||!In.Rows.IsValidIndex(I))return;
    Sel=I;bReading=false;bScrollTo=true;Hover();ShowDetail();
    if(In.OnPick){const TFunction<void(int32)> Fn=In.OnPick;Fn(I);} // (last: an owner may build the page again)
   }
   void Open()
   {
    if(!In.Rows.IsValidIndex(Sel))return;
    Key(2);
    if(In.OnOpen){const TFunction<void(int32)> Fn=In.OnOpen;Fn(Sel);return;}
    bReading=!bReading;
   }
   void ShowDetail()
   {
    if(!DetailHolder.IsValid())return;
    if(DetailScroll.IsValid())DetailScroll->SetScrollOffset(0);
    if(!In.Rows.IsValidIndex(Sel)){DetailHolder->SetContent(SNullWidget::NullWidget);return;}
    if(In.Detail){DetailHolder->SetContent(In.Detail(Sel));return;}
    const FRecordRow& R=In.Rows[Sel];
    TSharedRef<SVerticalBox> V=SNew(SVerticalBox);
    auto Wrap=[](const FString& S,FLinearColor C,const FSlateFontInfo& F){return SNew(STextBlock).Text(FText::FromString(S)).Font(F).ColorAndOpacity(C).AutoWrapText(true);};
    if(!R.Head.IsEmpty())V->AddSlot().AutoHeight().Padding(0,0,0,4)[Wrap(R.Head,AmberNow,FontNow)];
    for(const FString& F:R.Facts)if(!F.IsEmpty())V->AddSlot().AutoHeight().Padding(0,1)[Wrap(F,GreenNow*.82f,HeadFont)];
    if(!R.Body.IsEmpty())V->AddSlot().AutoHeight().Padding(0,8,0,0)[Wrap(R.Body,GreenNow,FontNow)];
    DetailHolder->SetContent(V);
   }
   TSharedRef<SWidget> Cells(int32 Index,bool bHead)
   {
    TSharedRef<SHorizontalBox> H=SNew(SHorizontalBox);
    const TAttribute<FSlateColor> Ink2=bHead?TAttribute<FSlateColor>(FSlateColor(GreenNow*.8f)):TAttribute<FSlateColor>::CreateLambda([this,Index]
     {return FSlateColor(Index==Sel&&!bReading?Ink:In.Rows.IsValidIndex(Index)&&In.Rows[Index].bNew?AmberNow:GreenNow);});
    // the marker: always there for the row chosen, so the eye finds it on a TV across the room
    H->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(CharW*1.5f+4.f)
     [SNew(STextBlock).Font(bHead?HeadFont:FontNow).ColorAndOpacity(Ink2).Text_Lambda([this,Index,bHead]{return FText::FromString(!bHead&&Index==Sel?TEXT(">"):TEXT(""));})]];
    for(int32 C=0;C<In.Head.Num();++C)
    {
     if(!Shown[C]||(bCompact&&Optional(C)))continue;
     const FString Value=bHead?In.Head[C]:In.Rows[Index].Cells.IsValidIndex(C)?In.Rows[Index].Cells[C]:FString();
     const TSharedRef<SWidget> Cell=SNew(SFitText).Value(Value).Font(bHead?HeadFont:FontNow).Colour(Ink2);
     if(Chars[C]>0)H->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(6,0)[SNew(SBox).WidthOverride(CellPx(C)-12.f)[Cell]];
     else H->AddSlot().FillWidth(FMath::Max(.1f,In.Widths.IsValidIndex(C)?In.Widths[C]:1.f)).VAlign(VAlign_Center).Padding(6,0)[Cell];
    }
    return H;
   }
   bool bCompact=false;
   void Build(float W)
   {
    bSide=Side(W);
    // below the list, the title column must still have room: give up TIME and PLACE there (the record beside says them)
    bCompact=!bSide&&W-FixedPx(false)<22.f*CharW;
    RowWidgets.Reset();
    TSharedRef<SVerticalBox> Rows=SNew(SVerticalBox);
    for(int32 I=0;I<In.Rows.Num();++I)
    {
     if(I>0&&In.Rows[I].Group!=In.Rows[I-1].Group)Rows->AddSlot().AutoHeight().Padding(CharW*1.5f,3,4,3)[Rule(LineNow,1.f)]; // a thin line between nights
     const TSharedRef<SWidget> Row=SNew(SBorder).BorderImage(Fill()).Padding(0)
      .BorderBackgroundColor_Lambda([this,I]{return FSlateColor(I==Sel?(bReading?LineNow*.7f:AmberNow):FLinearColor::Transparent);})
      [SNew(SButton).ButtonStyle(&RowStyle()).IsFocusable(false).ContentPadding(FMargin(2,4)).OnHovered_Lambda([]{Hover();})
       .OnClicked_Lambda([this,I]{if(I==Sel)Open();else Pick(I);return FReply::Handled();})[Cells(I,false)]];
     RowWidgets.Add(Row);Rows->AddSlot().AutoHeight()[Row];
    }
    if(In.Rows.IsEmpty())Rows->AddSlot().AutoHeight().Padding(10,8)[SNew(STextBlock).Text(FText::FromString(In.Empty)).Font(FontNow).ColorAndOpacity(GreenNow*.8f).AutoWrapText(true)];
    SAssignNew(List,SScrollBox).ScrollBarThickness(FVector2D(5,5))+SScrollBox::Slot()[Rows];
    const TSharedRef<SWidget> Hint=SNew(STextBlock).Font(HeadFont).ColorAndOpacity(GreenNow*.75f).AutoWrapText(true).Text_Lambda([this]
    {
     const bool Pad=S47Gamepad::UsingGamepad();const int32 N=In.Rows.Num();
     const FString Where=N?FString::Printf(TEXT("%d OF %d"),Sel+1,N):FString(TEXT("NONE"));
     const FString OpenWord=In.OnOpen?In.OpenLabel:FString(TEXT("READ"));
     if(bReading)return FText::FromString(Where+(Pad?TEXT("   UP DOWN SCROLL   A LIST"):TEXT("   UP DOWN SCROLL   ENTER LIST")));
     return FText::FromString(Where+(Pad?TEXT("   LB RB TAB   UP DOWN   A "):TEXT("   TAB   UP DOWN   ENTER "))+OpenWord);
    });
    const TSharedRef<SWidget> ListPanel=SNew(SBorder).BorderImage(Outline()).BorderBackgroundColor(LineNow).Padding(2)
     [SNew(SVerticalBox)
      +SVerticalBox::Slot().AutoHeight().Padding(2,4)[Cells(0,true)]
      +SVerticalBox::Slot().AutoHeight()[Rule()]
      +SVerticalBox::Slot().FillHeight(1).Padding(0,2)[List.ToSharedRef()]
      +SVerticalBox::Slot().AutoHeight()[Rule(DimNow)]
      +SVerticalBox::Slot().AutoHeight().Padding(10,3)[Hint]];
    SAssignNew(DetailHolder,SBox);
    SAssignNew(DetailScroll,SScrollBox).ScrollBarThickness(FVector2D(5,5))+SScrollBox::Slot().Padding(12,8)[DetailHolder.ToSharedRef()];
    const TSharedRef<SWidget> DetailPanel=SNew(SBorder).BorderImage(Outline()).Padding(2)
     .BorderBackgroundColor_Lambda([this]{return FSlateColor(bReading?AmberNow:LineNow);})[DetailScroll.ToSharedRef()];
    TSharedRef<SWidget> Body=SNullWidget::NullWidget;
    if(bSide)Body=SNew(SHorizontalBox)
     +SHorizontalBox::Slot().FillWidth(1)[ListPanel]
     +SHorizontalBox::Slot().AutoWidth().Padding(14,0,0,0)[SNew(SBox).WidthOverride(DetailPx(W))[DetailPanel]];
    else Body=SNew(SVerticalBox)
     +SVerticalBox::Slot().FillHeight(.62f)[ListPanel]
     +SVerticalBox::Slot().FillHeight(.38f).Padding(0,10,0,0)[DetailPanel];
    ChildSlot[SNew(SBox).HeightOverride_Lambda([this]{return FOptionalSize(High);})[Body]];
    ShowDetail();bScrollTo=true;
   }
  };
 }
 FW RecordList(const FRecordList& In){return SNew(SRecordList,In);}
}
