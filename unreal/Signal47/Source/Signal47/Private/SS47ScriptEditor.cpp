#include "SS47ScriptEditor.h"
#include "S47DirectorCam.h"
#include "S47DirectorMarks.h"
#include "S47EventPlaces.h"
#include "S47Freeform.h"
#include "S47FreeformCases.h"
#include "S47HudGauges.h"
#include "S47Main.h"
#include "S47ScriptPlayer.h"
#include "S47Theme.h"
#include "S47UI.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

// DIRECTOR-TOOL-20261109: the director's panel (SS47ScriptEditor.h). Kept simple on purpose: rows of fields and buttons, built again
// when the draft changes shape; typing writes straight into the draft. Drag and drop, copy and paste come later.
// DIRECTOR-MODE-01, step 4: the timeline over the rows (SS47ScriptTimelineStrip below, BuildTimeline): its steps are dragged in time.

DEFINE_LOG_CATEGORY_STATIC(LogS47ScriptEditor,Log,All);

// What is being edited, kept while the panel is closed (one game at a time on this machine). DIRECTOR-MODE-01: declared in the header
// for the director's camera; the old names below stay.
FS47Script& S47ScriptEditor::Draft(){static FS47Script D;return D;}
bool& S47ScriptEditor::HaveDraft(){static bool b=false;return b;}
bool& S47ScriptEditor::Dirty(){static bool b=false;return b;}
namespace S47ScriptEditorLocal
{
 int32& SelectedRaw(){static int32 I=INDEX_NONE;return I;}
 int32& StepRaw(){static int32 I=INDEX_NONE;return I;} // DIRECTOR-MODE-01, step 4
 TAutoConsoleVariable<int32> CvTimeline(TEXT("s47.director.Timeline"),1,
  TEXT("Script editor (developer runs): 1 shows every step of the draft on a timeline over the rows (a click picks a step, a drag moves it in time); 0 the rows alone, as before."));
}
int32 S47ScriptEditor::SelectedShot(){return HaveDraft()?S47DirectorCam::ShotOrNone(Draft().Actions,S47ScriptEditorLocal::SelectedRaw()):INDEX_NONE;}
void S47ScriptEditor::SelectShot(int32 I){S47ScriptEditorLocal::SelectedRaw()=HaveDraft()?S47DirectorCam::ShotOrNone(Draft().Actions,I):INDEX_NONE;}
int32 S47ScriptEditor::SelectedStep(){const int32 I=S47ScriptEditorLocal::StepRaw();return HaveDraft()&&Draft().Actions.IsValidIndex(I)?I:INDEX_NONE;}
void S47ScriptEditor::SelectStep(int32 I){S47ScriptEditorLocal::StepRaw()=HaveDraft()&&Draft().Actions.IsValidIndex(I)?I:INDEX_NONE;}
bool S47ScriptEditor::TimelineOn(){return S47ScriptEditorLocal::CvTimeline.GetValueOnGameThread()!=0;}
double& S47ScriptEditor::Playhead(){static double H=0;return H;} // DIRECTOR-MODE-01, step 5

namespace S47ScriptEditorLocal
{
 using S47ScriptEditor::Draft;
 using S47ScriptEditor::HaveDraft;
 using S47ScriptEditor::Dirty;
 FString NumText(double V){FString S=FString::SanitizeFloat(FMath::RoundToDouble(V*100)/100);if(S.EndsWith(TEXT(".0")))S.LeftChopInline(2);return S;}
 // (DIRECTOR-MODE-01, step 3: a point under the land's line, indoors, shows its minus)
 FString PointText(const FS47ScriptPoint& P){return P.bSet?FString::Printf(TEXT("(%.0f, %.0f%s)"),P.X,P.Z,FMath::Abs(P.Up)>.05?*FString::Printf(TEXT(" %+.1f m"),P.Up):TEXT("")):FString(TEXT("(no point)"));}
 FString CaseOption(int32 L){return FString::Printf(TEXT("%d %s"),L,FS47FreeformCases::Def(L).Title);}
 // SHOT-BEAT-01: LOOK puts a shot's eye at eye height over what is looked at (a roof keeps its height). DIRECTOR-MODE-01, step 3: HERE
 // puts it at the player's own eye, exactly (FS47ScriptPlayer::Stand), on any floor and in room 6.
 constexpr double ShotEyeUp=1.7;
 // DIRECTOR-MODE-01, step 3: one of shot I's points from where the player stands, in the frame they stand in (Room: the land, or room
 // 6): Which 0 or 1 an eye, -1 what it looks at. A shot whose other points are in another frame is not moved into this one. Said: what
 // was done, or why not.
 bool SetShotPoint(int32 I,int32 Which,const FS47ScriptPoint& Pt,const FString& Room,FString& Said)
 {
  if(!Draft().Actions.IsValidIndex(I)){Said=TEXT("no such shot");return false;}
  FS47ScriptAction& A=Draft().Actions[I];
  bool bOthers=Which!=-1&&A.Point.bSet;
  for(int32 K=0;K<A.Path.Num();++K)bOthers|=K!=Which&&A.Path[K].bSet;
  const auto Frame=[](const FString& R){return R.IsEmpty()?FString(TEXT("on the land")):TEXT("in ")+R;};
  if(Room!=A.Room&&bOthers){Said=FString::Printf(TEXT("this shot is %s and you are %s: + SHOT makes one here"),*Frame(A.Room),*Frame(Room));return false;}
  if(Which<0)A.Point=Pt;
  else if(Which>A.Path.Num()){Said=TEXT("a second eye only after a first");return false;}
  else if(Which==A.Path.Num())A.Path.Add(Pt);
  else A.Path[Which]=Pt;
  A.Room=Room;
  Said=FString::Printf(TEXT("%s set %s: (%.0f, %.0f) %+.2f m"),Which<0?TEXT("what it looks at"):Which==0?TEXT("its eye"):TEXT("its second eye"),*Frame(Room),Pt.X,Pt.Z,Pt.Up);
  return true;
 }

 // ---- DIRECTOR-MODE-01, step 4 (Tom 11 November: "tidslinje med alle steg"): the timeline ----

 // A step in words: its number (the row's), its kind, for a shot which one.
 FString StepName(const FS47Script& S,int32 I)
 {
  if(!S.Actions.IsValidIndex(I))return TEXT("no step");
  const FS47ScriptAction& A=S.Actions[I];
  FString Out=FString::Printf(TEXT("step %d (%s"),I+1,S47Script::ActName(A.Do));
  if(A.Do==ES47ScriptAct::Shot)Out+=FString::Printf(TEXT(", shot %d"),S47DirectorCam::ShotNumber(S.Actions,I));
  else if(A.Do==ES47ScriptAct::Figure&&!A.Kind.IsEmpty())Out+=TEXT(", ")+A.Kind;
  return Out+TEXT(")");
 }
 const FS47ScriptSpan* SpanOf(const FS47ScriptTimeline& T,int32 Action){return T.Spans.FindByPredicate([Action](const FS47ScriptSpan& X){return X.Action==Action;});}
 // What the game will do with a step the timeline marks (FS47ScriptSpan::Clash), in words.
 FString ClashText(const FS47Script& S,const FS47ScriptTimeline& T,const FS47ScriptSpan& X)
 {
  const FS47ScriptSpan* By=SpanOf(T,X.Clash);
  if(!By)return FString();
  const bool bShot=X.Do==ES47ScriptAct::Shot;
  return FString::Printf(TEXT("SKIPPED IN PLAY: %s starts at %s s while %s %s until %s s%s"),*StepName(S,X.Action),*NumText(X.Start),*StepName(S,By->Action),
   bShot?TEXT("is still on the screen"):TEXT("has that body out"),*NumText(By->End),bShot?TEXT(": one shot at a time"):TEXT(": one of each body at a time"));
 }
 // A step's moment on the timeline, in words: when it is written and when it plays.
 FString WhenText(const FS47ScriptSpan& X)
 {
  FString Out=FString::Printf(TEXT("written at %s s; plays %s"),*NumText(X.At),*NumText(X.Start));
  if(X.End>X.Start+1e-6)Out+=FString::Printf(TEXT(" to %s s%s"),*NumText(X.End),X.bUpTo?TEXT(" at most (until looked at)"):TEXT(""));
  else Out+=TEXT(" s, at once");
  if(X.Waited>1e-6)Out+=FString::Printf(TEXT(", after %s s of waits"),*NumText(X.Waited));
  return Out;
 }

 using FPickFn=TFunction<void(int32)>;
 using FMoveFn=TFunction<void(int32,double)>;
 using FHeadFn=TFunction<void(double)>; // DIRECTOR-MODE-01, step 5: a click off the steps, the moment it is at

 // The strip, painted: the ruler in seconds of the run, a row for each kind (FS47ScriptTimeline::Rows), each step a bar from its
 // Start to its End (what is at once a narrow one), the waits a dark band across every row (the timeline is held there), the picked
 // step edged in the accent, a step the game will refuse edged in the warning colour. It reads the draft itself and builds its
 // timeline again only when the draft's timing has changed (a number typed into a row moves its bar at once; nothing is made anew
 // while it paints). A click picks a step, a drag moves it in tenths of a second; both go to the editor, which builds the rows again.
 class SS47ScriptTimelineStrip:public SLeafWidget
 {
 public:
  SLATE_BEGIN_ARGS(SS47ScriptTimelineStrip):_Main(nullptr){}
   SLATE_ARGUMENT(FPickFn,OnPick)
   SLATE_ARGUMENT(FMoveFn,OnMove)
   SLATE_ARGUMENT(FHeadFn,OnHead)
   SLATE_ARGUMENT(US47Main*,Main)
  SLATE_END_ARGS()
  void Construct(const FArguments& InArgs)
  {
   OnPick=InArgs._OnPick;OnMove=InArgs._OnMove;OnHead=InArgs._OnHead;Main=InArgs._Main;
   Small=S47Theme::Term(15);
   Refresh(true);
  }
  virtual FVector2D ComputeDesiredSize(float) const override
  {
   return FVector2D(S47Theme::Px(560),RulerH()+FMath::Max(1,Cache.Rows.Num())*RowH()+S47Theme::Px(2));
  }
  virtual void Tick(const FGeometry& G,const double Now,const float Dt) override
  {
   if(Refresh(false))Invalidate(EInvalidateWidgetReason::Layout);
   // DIRECTOR-MODE-01, step 5: the playhead's seconds, made again only when it moves
   const double H=S47ScriptEditor::Playhead();
   if(H!=HeadAt||HeadText.IsEmpty()){HeadAt=H;HeadText=NumText(H)+TEXT(" s");}
  }
  virtual int32 OnPaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Cull,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool bParentEnabled) const override
  {
   S47_USING_THEME
   const S47HudGauges::FHudPalette& Pal=S47HudGauges::Palette();
   const FVector2f Sz(G.GetLocalSize());
   const float Top=RulerH(),Rh=RowH();
   Fill(Out,Layer,G,FVector2f(0,0),Sz,Night(.62f));
   // the rows' ground, every other one a shade lighter, and each kind's name on its first row
   for(int32 R=0;R<Cache.Rows.Num();++R)
   {
    if(R%2)Fill(Out,Layer,G,FVector2f(0,Top+R*Rh),FVector2f(Sz.X,Rh),Ink(.4f));
    if(RowNames.IsValidIndex(R)&&!RowNames[R].IsEmpty())Words(Out,Layer+3,G,RowNames[R],FVector2f(Px(4),Top+R*Rh+Px(1)),Mute());
   }
   // the ruler: a mark every Every seconds of the run
   for(int32 N=0;N<Marks.Num();++N)
   {
    const float X=XOf(G,N*Every);
    Fill(Out,Layer+1,G,FVector2f(X,Px(2)),FVector2f(1.f,Sz.Y-Px(2)),Rule(.5f));
    Words(Out,Layer+3,G,Marks[N],FVector2f(X+Px(3),0),Mute());
   }
   // the waits: nothing after them starts while they hold
   for(const FS47ScriptSpan& Sp:Cache.Spans)if(Sp.Do==ES47ScriptAct::Wait&&Sp.End>Sp.Start)
   {
    const float X0=XOf(G,Sp.Start),X1=XOf(G,Sp.End);
    Fill(Out,Layer+1,G,FVector2f(X0,Top),FVector2f(FMath::Max(1.f,X1-X0),Sz.Y-Top),Night(.5f));
   }
   // the steps
   const int32 Picked=S47ScriptEditor::SelectedStep();
   for(int32 K=0;K<Cache.Spans.Num();++K)
   {
    const FS47ScriptSpan& Sp=Cache.Spans[K];
    FVector2f Pos,Size;
    Bar(G,K,Pos,Size);
    const bool bPick=Sp.Action==Picked,bClash=Sp.Clash!=INDEX_NONE;
    FLinearColor C=Colour(Sp.Do,Pal);
    C.A=bPick?1.f:K==Hover?.92f:.74f;
    Fill(Out,Layer+2,G,Pos,Size,C);
    if(Sp.bUpTo)Fill(Out,Layer+3,G,Pos+FVector2f(Size.X*.5f,Size.Y*.5f-Px(1)),FVector2f(Size.X*.5f,Px(2)),Night(.8f)); // at most: it may end sooner
    if(bClash)Edge(Out,Layer+3,G,Pos,Size,Css(Pal.Low,1.f),Px(2));
    if(bPick)Edge(Out,Layer+4,G,Pos-FVector2f(Px(2),Px(2)),Size+FVector2f(Px(4),Px(4)),Css(Pal.Clock,1.f),Px(2));
    if(Numbers.IsValidIndex(K))
    {
     Words(Out,Layer+5,G,Numbers[K],Pos+FVector2f(Px(3)+1.f,1.f),Night(.95f));
     Words(Out,Layer+6,G,Numbers[K],Pos+FVector2f(Px(3),0),Paper());
    }
   }
   // DIRECTOR-MODE-01, step 5: the playhead (where PLAY FROM plays from), its seconds in a flag on the ruler, and while a preview of
   // this draft is under way, where it stands now (a white line)
   if(FS47ScriptPlayer::TransportOn())
   {
    const float Hx=XOf(G,FMath::Clamp(S47ScriptEditor::Playhead(),0.,Axis));
    Fill(Out,Layer+6,G,FVector2f(Hx-Px(1),0),FVector2f(Px(2),Sz.Y),Css(Pal.Clock,.95f));
    Fill(Out,Layer+6,G,FVector2f(Hx+Px(1),0),FVector2f(Px(44),RulerH()-Px(2)),Night(.92f));
    Words(Out,Layer+7,G,HeadText,FVector2f(Hx+Px(4),0),Css(Pal.Clock,1.f));
    const FS47ScriptPlayer* P=Main?FS47ScriptPlayer::Of(Main):nullptr;
    if(P&&S47ScriptEditor::HaveDraft()&&P->PreviewOf(S47ScriptEditor::Draft().Id))
     Fill(Out,Layer+6,G,FVector2f(XOf(G,FMath::Clamp(P->Head(),0.,Axis))-Px(.75f),RulerH()),FVector2f(Px(1.5f),Sz.Y-RulerH()),Paper());
   }
   // a drag: where the step goes, and the moment of the run it starts at
   if(bDrag&&Cache.Spans.IsValidIndex(Pressed))
   {
    const float X=XOf(G,FMath::Max(0.,Cache.Spans[Pressed].Start+DragBy));
    Fill(Out,Layer+7,G,FVector2f(X,0),FVector2f(Px(1.5f),Sz.Y),Css(Pal.Clock,.9f));
    Words(Out,Layer+7,G,DragText,FVector2f(X+Px(4),0),Css(Pal.Clock,1.f));
   }
   return Layer+7;
  }
  virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override
  {
   if(E.GetEffectingButton()!=EKeys::LeftMouseButton)return FReply::Unhandled();
   const FVector2f At(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
   const int32 K=SpanAt(G,At);
   if(K==INDEX_NONE)
   {
    // DIRECTOR-MODE-01, step 5: a click off the steps puts the playhead there (to a tenth, within the timeline); the editor builds its
    // rows again, this strip among them: the call is the last thing done here, from a copy
    if(!FS47ScriptPlayer::TransportOn()||At.X<Gutter())return FReply::Unhandled();
    const double Moment=FMath::Clamp(FMath::RoundToDouble(double(At.X-Gutter())*PerPx(G)*10)/10,0.,FMath::Max(0.,Cache.End));
    const FHeadFn Fn=OnHead;
    if(Fn)Fn(Moment);
    return FReply::Handled();
   }
   Pressed=K;PressX=At.X;bDrag=false;DragBy=0;
   return FReply::Handled().CaptureMouse(SharedThis(this));
  }
  virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override
  {
   const FVector2f At(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
   if(HasMouseCapture()&&Cache.Spans.IsValidIndex(Pressed))
   {
    const float Dx=At.X-PressX;
    if(!bDrag&&FMath::Abs(Dx)>S47Theme::Px(4))bDrag=true;
    if(bDrag)
    {
     const double By=FMath::RoundToDouble(double(Dx)*PerPx(G)*10)/10;
     if(By!=DragBy||DragText.IsEmpty()){DragBy=By;DragText=FString::Printf(TEXT("%s s"),*NumText(FMath::Max(0.,Cache.Spans[Pressed].Start+DragBy)));}
    }
    return FReply::Handled();
   }
   Hover=SpanAt(G,At);
   return FReply::Unhandled();
  }
  virtual FReply OnMouseButtonUp(const FGeometry& G,const FPointerEvent& E) override
  {
   if(E.GetEffectingButton()!=EKeys::LeftMouseButton||!HasMouseCapture())return FReply::Unhandled();
   const int32 K=Pressed;
   const bool bMoved=bDrag&&DragBy!=0;
   const double By=DragBy;
   Pressed=INDEX_NONE;bDrag=false;DragBy=0;DragText.Reset();
   FReply Reply=FReply::Handled().ReleaseMouseCapture();
   if(!Cache.Spans.IsValidIndex(K))return Reply;
   const int32 Action=Cache.Spans[K].Action;
   const double To=FMath::Max(0.,Cache.Spans[K].Start+By);
   // the editor builds its rows again, this strip among them: the call is the last thing done here, from copies
   if(bMoved){const FMoveFn Fn=OnMove;if(Fn)Fn(Action,To);}
   else{const FPickFn Fn=OnPick;if(Fn)Fn(Action);}
   return Reply;
  }
  virtual void OnMouseLeave(const FPointerEvent& E) override{SLeafWidget::OnMouseLeave(E);Hover=INDEX_NONE;}
  virtual void OnMouseCaptureLost(const FCaptureLostEvent& E) override{SLeafWidget::OnMouseCaptureLost(E);Pressed=INDEX_NONE;bDrag=false;DragBy=0;}
  virtual FCursorReply OnCursorQuery(const FGeometry& G,const FPointerEvent& E) const override
  {
   if(bDrag)return FCursorReply::Cursor(S47Theme::GrabCursor(true));
   if(Hover!=INDEX_NONE)return FCursorReply::Cursor(S47Theme::GrabCursor(false));
   return FCursorReply::Unhandled();
  }
 private:
  FPickFn OnPick;
  FMoveFn OnMove;
  FHeadFn OnHead;           // DIRECTOR-MODE-01, step 5
  US47Main* Main=nullptr;   // (the script player, for where a preview stands)
  double HeadAt=-1;FString HeadText;
  FSlateFontInfo Small;
  // the draft's timeline as last built, and what is drawn with it (made when it is built, not while painting)
  FS47ScriptTimeline Cache;
  TArray<FString> Numbers,RowNames,Marks;
  uint32 Key=0;
  double Axis=5,Every=1;
  int32 Hover=INDEX_NONE,Pressed=INDEX_NONE;
  float PressX=0;
  bool bDrag=false;
  double DragBy=0;
  FString DragText;
  static float RowH(){return S47Theme::Px(20);}
  static float RulerH(){return S47Theme::Px(17);}
  static float Gutter(){return S47Theme::Px(78);}
  // What the timeline reads of the draft, as one number: when it changes, the timeline is built again.
  static uint32 KeyOf(const FS47Script& S)
  {
   uint32 K=GetTypeHash(S.Actions.Num());
   for(const FS47ScriptAction& A:S.Actions)
   {
    K=HashCombineFast(K,GetTypeHash(uint8(A.Do)),GetTypeHash(A.At),GetTypeHash(A.Secs),GetTypeHash(A.Speed),GetTypeHash(A.In),GetTypeHash(A.Out));
    K=HashCombineFast(K,GetTypeHash(A.Who),GetTypeHash(A.Kind),GetTypeHash(A.bFlag),GetTypeHash(A.Point.bSet),GetTypeHash(A.Path.Num()));
    for(const FS47ScriptPoint& P:A.Path)K=HashCombineFast(K,GetTypeHash(P.X),GetTypeHash(P.Z));
   }
   return K;
  }
  // True when the number of rows changed (the strip's height).
  bool Refresh(bool bForce)
  {
   const bool bHave=S47ScriptEditor::HaveDraft();
   const uint32 K=bHave?KeyOf(S47ScriptEditor::Draft()):0;
   if(!bForce&&K==Key)return false;
   Key=K;
   const int32 RowsWas=Cache.Rows.Num();
   if(bHave)S47Script::Timeline(S47ScriptEditor::Draft(),Cache);
   else{Cache.Spans.Reset();Cache.Rows.Reset();Cache.End=0;Cache.bInOrder=true;Cache.Clashes=0;}
   Numbers.Reset();
   for(const FS47ScriptSpan& Sp:Cache.Spans)Numbers.Add(FString::FromInt(Sp.Action+1));
   RowNames.Reset();
   for(int32 R=0;R<Cache.Rows.Num();++R)RowNames.Add(R>0&&Cache.Rows[R-1]==Cache.Rows[R]?FString():FString(S47Script::ActName(Cache.Rows[R])).ToUpper());
   Axis=FMath::Max(5.,Cache.End*1.04);
   Every=S47Script::TickEvery(Axis);
   Marks.Reset();
   for(int32 N=0;N*Every<=Axis+1e-6&&N<=64;++N)Marks.Add(N==0?FString(TEXT("0 s")):NumText(N*Every));
   Hover=INDEX_NONE;
   if(!bDrag)Pressed=INDEX_NONE;
   return RowsWas!=Cache.Rows.Num();
  }
  // Seconds of the run per unit across the strip, and the place of a moment on it.
  double PerPx(const FGeometry& G) const{return Axis/FMath::Max(1.,double(G.GetLocalSize().X)-Gutter()-S47Theme::Px(6));}
  float XOf(const FGeometry& G,double T) const{return Gutter()+float(T/PerPx(G));}
  // Step K's bar (where a drag has it while it is dragged); what is at once a narrow one.
  void Bar(const FGeometry& G,int32 K,FVector2f& Pos,FVector2f& Size) const
  {
   const FS47ScriptSpan& Sp=Cache.Spans[K];
   const double By=bDrag&&K==Pressed?DragBy:0.;
   const float X0=XOf(G,FMath::Max(0.,Sp.Start+By)),X1=XOf(G,FMath::Max(0.,Sp.End+By));
   Pos=FVector2f(X0,RulerH()+Sp.Row*RowH()+S47Theme::Px(2));
   Size=FVector2f(FMath::Max(X1-X0,S47Theme::Px(9)),RowH()-S47Theme::Px(4));
  }
  // The step under a point of the strip, the one drawn last first.
  int32 SpanAt(const FGeometry& G,const FVector2f& At) const
  {
   for(int32 K=Cache.Spans.Num()-1;K>=0;--K)
   {
    FVector2f Pos,Size;
    Bar(G,K,Pos,Size);
    if(At.X>=Pos.X-2.f&&At.X<=Pos.X+Size.X+2.f&&At.Y>=Pos.Y&&At.Y<=Pos.Y+Size.Y)return K;
   }
   return INDEX_NONE;
  }
  static FLinearColor Colour(ES47ScriptAct Do,const S47HudGauges::FHudPalette& Pal)
  {
   S47_USING_THEME
   switch(Do)
   {
   case ES47ScriptAct::Shot:return Css(Pal.Clock,1.f);
   case ES47ScriptAct::Figure:return Paper();
   case ES47ScriptAct::Sky:return Phos();
   case ES47ScriptAct::Look:return Osd();
   case ES47ScriptAct::Sound:return Amber();
   case ES47ScriptAct::Line:return AmberDim();
   case ES47ScriptAct::Dish:return Sage();
   case ES47ScriptAct::Fault:return Neon();
   case ES47ScriptAct::Toast:return Body();
   case ES47ScriptAct::Note:return PaperDim();
   case ES47ScriptAct::Evidence:return Head();
   default:return Mute();
   }
  }
  void Words(FSlateWindowElementList& Out,int32 Layer,const FGeometry& G,const FString& Text,const FVector2f& At,const FLinearColor& C) const
  {
   FSlateDrawElement::MakeText(Out,Layer,G.ToPaintGeometry(FVector2f(S47Theme::Px(90),RowH()),FSlateLayoutTransform(At)),Text,Small,ESlateDrawEffect::None,C);
  }
  static void Edge(FSlateWindowElementList& Out,int32 Layer,const FGeometry& G,const FVector2f& Pos,const FVector2f& Size,const FLinearColor& C,float W)
  {
   S47Theme::Fill(Out,Layer,G,Pos,FVector2f(Size.X,W),C);
   S47Theme::Fill(Out,Layer,G,Pos+FVector2f(0,Size.Y-W),FVector2f(Size.X,W),C);
   S47Theme::Fill(Out,Layer,G,Pos,FVector2f(W,Size.Y),C);
   S47Theme::Fill(Out,Layer,G,Pos+FVector2f(Size.X-W,0),FVector2f(W,Size.Y),C);
  }
 };
}

void S47ScriptEditor::Open(US47Main* M)
{
 if(!M||!M->UI)return;
 if(!FS47ScriptPlayer::DevAllowed(M)){M->UI->Toast(TEXT("The script editor is only there in a developer's run, or with -S47Director."),4);return;}
 if(!FS47ScriptPlayer::Of(M)){M->UI->Toast(TEXT("No script player in this session: Freeform only."),4);return;}
 if(M->UI->Modal())M->UI->Close(true);
 TSharedRef<SS47ScriptEditor> W=SNew(SS47ScriptEditor).Main(M);
 M->UI->Open(W);
 FSlateApplication::Get().SetKeyboardFocus(W);
}

FS47ScriptPlayer* SS47ScriptEditor::Player() const{return FS47ScriptPlayer::Of(M);}

void SS47ScriptEditor::Construct(const FArguments& InArgs)
{
 S47_USING_THEME
 M=InArgs._Main;
 using namespace S47ScriptEditorLocal;
 if(!HaveDraft())
 {
  FS47ScriptPlayer* P=Player();
  if(P&&P->Library().Num())Select(P->Library()[0].Id);else NewScript();
 }
 const S47HudGauges::FHudPalette& Pal=S47HudGauges::Palette();
 ChildSlot
 [
  SNew(SBorder).BorderImage(Box(Night(.93f),Css(Pal.Clock,.35f),1.f)).Padding(Pad(40,28,40,22))
  [
   SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight()
   [
    SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(FText::FromString(TEXT("DIRECTOR / SCRIPTED EVENTS"))).Font(Heading(34,2)).ColorAndOpacity(Css(Pal.Clock,Pal.ClockOn))]
    // DIRECTOR-MODE-01: the free camera (S47DirectorCam.h); the panel goes, the draft stays. Not let in: the panel again, and why.
    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(Pad(24,0,0,0))[Btn(TEXT("FLY"),[this]
    {
     US47Main* Main=M;
     CloseIt();
     FString Why;
     if(!S47DirectorCam::Toggle(Main,Why))S47ScriptEditor::Open(Main);
    },true)]
   ]
   +SVerticalBox::Slot().AutoHeight().Padding(Pad(0,4,0,8))
   [
    SNew(STextBlock).AutoWrapText(true).Font(Term(18)).ColorAndOpacity(Mute())
    .Text(FText::FromString(FString::Printf(TEXT("Developer only. Points are road-local metres: walk there, open F10 again and press HERE or LOOK. A shot is set as you see it (+ SHOT, or F10 > Director mode > Shot from where you stand): your eye, your lens, the crosshair, indoors too; in room 6 in the room's own metres.%s Saved to %s. Escape closes; the draft stays."),
     S47ScriptEditor::TimelineOn()?(FS47ScriptPlayer::TransportOn()?TEXT(" The timeline shows every step as it plays: click one to pick it, drag it to move it in time, click off the steps for the playhead and PLAY FROM there; in play 4 pauses, [ goes back."):TEXT(" The timeline shows every step as it plays: click one to pick it, drag it to move it in time.")):TEXT(""),*FS47ScriptPlayer::WriteDir())))
   ]
   +SVerticalBox::Slot().FillHeight(1)
   [
    SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth().Padding(Pad(0,0,18,0))[SNew(SBox).WidthOverride(Px(300))[SNew(SScrollBox)+SScrollBox::Slot()[SAssignNew(ListSlot,SBox)]]]
    // DIRECTOR-MODE-01, step 4: the timeline stays in view over the rows, which scroll under it
    +SHorizontalBox::Slot().FillWidth(1)
    [
     SNew(SVerticalBox)
     +SVerticalBox::Slot().AutoHeight().Padding(S47ScriptEditor::TimelineOn()?Pad(0,0,0,6):FMargin(0))[SAssignNew(TimelineSlot,SBox)]
     +SVerticalBox::Slot().FillHeight(1)[SAssignNew(BodyScroll,SScrollBox)+SScrollBox::Slot()[SAssignNew(BodySlot,SBox)]]
    ]
   ]
   +SVerticalBox::Slot().AutoHeight().Padding(Pad(0,10,0,0))[BuildBar()]
  ]
 ];
 Rebuild();
 if(S47ScriptEditor::TimelineOn()&&HaveDraft())
  UE_LOG(LogS47ScriptEditor,Display,TEXT("S47: director timeline %s: %d steps, %.1f s as played, rows %s, %d skipped in play"),*Draft().Id,Draft().Actions.Num(),Timed.End,
   Timed.bInOrder?TEXT("in the order they play"):TEXT("not in the order they play"),Timed.Clashes);
}

void SS47ScriptEditor::Rebuild()
{
 // DIRECTOR-MODE-01, step 4: the timeline as the rows are built now (their "plays at" and the lines under the strip read it)
 if(S47ScriptEditorLocal::HaveDraft())S47Script::Timeline(S47ScriptEditorLocal::Draft(),Timed);
 else Timed=FS47ScriptTimeline();
 StepRow.Reset();
 if(ListSlot.IsValid())ListSlot->SetContent(BuildList());
 if(TimelineSlot.IsValid())TimelineSlot->SetContent(BuildTimeline());
 if(BodySlot.IsValid())BodySlot->SetContent(BuildBody());
 // a step picked on the timeline: its row into view (once the rows have their places)
 if(bScrollToStep&&StepRow.IsValid()&&BodyScroll.IsValid())BodyScroll->ScrollDescendantIntoView(StepRow,true,EDescendantScrollDestination::Center);
 bScrollToStep=false;
}

TSharedRef<SWidget> SS47ScriptEditor::BuildTimeline()
{
 using namespace S47ScriptEditorLocal;
 if(!S47ScriptEditor::TimelineOn()||!HaveDraft())return SNullWidget::NullWidget;
 const FS47Script& D=Draft();
 TSharedRef<SVerticalBox> V=SNew(SVerticalBox);
 // what it is in all: its steps, how long it runs as played, what the game will skip, whether the rows read in that order
 const FString Sum=FString::Printf(TEXT("%d step%s, %s s as played (waits included)%s%s"),D.Actions.Num(),D.Actions.Num()==1?TEXT(""):TEXT("s"),*NumText(Timed.End),
  Timed.Clashes?*FString::Printf(TEXT(", %d skipped in play"),Timed.Clashes):TEXT(""),Timed.bInOrder?TEXT(""):TEXT("; the rows below are not in that order"));
 TSharedRef<SHorizontalBox> Head=SNew(SHorizontalBox)
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,10,0)[Words(TEXT("TIMELINE"),22,1)]
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Words(Sum,19,Timed.Clashes?3:2)];
 if(!Timed.bInOrder)Head->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(10,0,0,0)[Btn(TEXT("ROWS IN PLAYING ORDER"),[this]{SortByTime();})];
 V->AddSlot().AutoHeight()[Head];
 if(D.Actions.IsEmpty())
 {
  V->AddSlot().AutoHeight().Padding(0,4,0,0)[Words(TEXT("no steps yet: add them under ACTIONS (+ SHOT, + SOUND ...), and they line up here as the game plays them"),18,2)];
  return V;
 }
 V->AddSlot().AutoHeight().Padding(0,4,0,4)[SNew(SS47ScriptTimelineStrip).Main(M).OnPick([this](int32 I){PickStep(I);}).OnMove([this](int32 I,double Start){MoveStep(I,Start);})
  .OnHead([this](double At){SetHead(At);})];
 // the picked step: when it is written and when it plays, moved by a tenth or a second, and its row
 const int32 Pick=S47ScriptEditor::SelectedStep();
 if(const FS47ScriptSpan* X=SpanOf(Timed,Pick))
 {
  TSharedRef<SHorizontalBox> Row=SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,10,0)[Words(FString::Printf(TEXT("> %s: %s"),*StepName(D,Pick).ToUpper(),*WhenText(*X)),19,1)];
  for(const double By:{-1.,-.1,.1,1.})Row->AddSlot().AutoWidth()[Btn(FString::Printf(TEXT("%s%s s"),By>0?TEXT("+"):TEXT(""),*NumText(By)),[this,By]{NudgeStep(By);})];
  Row->AddSlot().AutoWidth().Padding(6,0,0,0)[Btn(TEXT("ITS ROW"),[this]{bScrollToStep=true;Rebuild();})];
  V->AddSlot().AutoHeight()[Row];
 }
 else V->AddSlot().AutoHeight()[Words(TEXT("click a step to pick it, drag it to move it in time; a dark band is a wait, which holds everything after it"),18,2)];
 // what the game will refuse when it plays
 for(const FS47ScriptSpan& X:Timed.Spans)if(X.Clash!=INDEX_NONE)V->AddSlot().AutoHeight()[Words(ClashText(D,Timed,X),18,3)];
 // DIRECTOR-MODE-01, step 5: the playhead, what plays from it, and a preview of this draft as it stands
 if(FS47ScriptPlayer::TransportOn())V->AddSlot().AutoHeight().Padding(0,6,0,0)[BuildTransport()];
 return V;
}

TSharedRef<SWidget> SS47ScriptEditor::BuildTransport()
{
 S47_USING_THEME
 using namespace S47ScriptEditorLocal;
 const double At=FMath::Clamp(S47ScriptEditor::Playhead(),0.,FMath::Max(0.,Timed.End));
 TSharedRef<SVerticalBox> V=SNew(SVerticalBox);
 TSharedRef<SHorizontalBox> Row=SNew(SHorizontalBox)
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,10,0)[Words(FString::Printf(TEXT("PLAYHEAD %s s"),*NumText(At)),20,1)];
 Row->AddSlot().AutoWidth()[Btn(TEXT("0 s"),[this]{SetHead(0);})];
 for(const double By:{-1.,1.})Row->AddSlot().AutoWidth()[Btn(FString::Printf(TEXT("%s%s s"),By>0?TEXT("+"):TEXT(""),*NumText(By)),[this,By]{SetHead(S47ScriptEditor::Playhead()+By);})];
 Row->AddSlot().AutoWidth().Padding(8,0,0,0)[Btn(FString::Printf(TEXT("PLAY FROM %s S"),*NumText(At)),[this]{PlayFrom(S47ScriptEditor::Playhead());},true)];
 V->AddSlot().AutoHeight()[Row];
 // A preview of this draft under way (held while this panel is open): where it stands, and the keys it answers in play as buttons.
 const FS47ScriptPlayer* P=Player();
 if(P&&HaveDraft()&&P->PreviewOf(Draft().Id))
 {
  const bool bPaused=P->Paused();
  TSharedRef<SHorizontalBox> Live=SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,10,0)[Words(FString::Printf(TEXT("PREVIEW AT %s s OF %s s, %s, played from %s s"),*NumText(P->Head()),*NumText(P->TimedEnd()),
    bPaused?TEXT("PAUSED"):TEXT("held while this panel is open"),*NumText(P->FromAt())),19,bPaused?1:2)];
  Live->AddSlot().AutoWidth()[Btn(bPaused?TEXT("PLAY ON"):TEXT("PAUSE"),[this,bPaused]
  {
   FS47ScriptPlayer* Q=Player();
   FString Why;
   if(!Q||!Q->SetPaused(!bPaused,Why)){Say(TEXT("not done: ")+(Why.IsEmpty()?FString(TEXT("no preview")):Why),true);Rebuild();return;}
   if(bPaused){CloseIt();return;} // plays on once the panel has gone
   Say(FString::Printf(TEXT("paused at %s s: it stands, and so does the night, until PLAY ON (or 4 in play)"),*NumText(Q->Head())));
   Rebuild();
  },true)];
  const auto Back=[this](bool bToFrom)
  {
   FS47ScriptPlayer* Q=Player();
   FString Why;
   if(!Q||!(bToFrom?Q->BackToFrom(Why):Q->Back(FS47ScriptPlayer::BackSecs,Why))){Say(TEXT("not done: ")+(Why.IsEmpty()?FString(TEXT("no preview")):Why),true);Rebuild();return;}
   Say(FString::Printf(TEXT("taken back to %s s%s"),*NumText(Q->Head()),Q->Paused()?TEXT(", paused"):TEXT(": it plays on once the panel has gone")));
   Rebuild();
  };
  Live->AddSlot().AutoWidth()[Btn(FString::Printf(TEXT("BACK %s S"),*NumText(FS47ScriptPlayer::BackSecs)),[Back]{Back(false);})];
  Live->AddSlot().AutoWidth()[Btn(FString::Printf(TEXT("BACK TO %s S"),*NumText(P->FromAt())),[Back]{Back(true);})];
  Live->AddSlot().AutoWidth()[Btn(TEXT("PLAYHEAD HERE"),[this]{if(const FS47ScriptPlayer* Q=Player())SetHead(Q->Head());})];
  V->AddSlot().AutoHeight().Padding(0,2,0,0)[Live];
 }
 else V->AddSlot().AutoHeight().Padding(0,2,0,0)
 [
  SNew(STextBlock).AutoWrapText(true).Font(Term(18)).ColorAndOpacity(Mute())
  .Text(FText::FromString(FString::Printf(TEXT("PLAY FROM plays the draft from the playhead (a click on the timeline off the steps puts it there, a picked step at its start); what is under way then is joined part way. While it plays: 4 pauses it (the night waits too), [ takes it back %s s, Backspace back to where it was played from."),*NumText(FS47ScriptPlayer::BackSecs))))
 ];
 return V;
}

void SS47ScriptEditor::SetHead(double At)
{
 using namespace S47ScriptEditorLocal;
 S47ScriptEditor::Playhead()=FMath::Clamp(FMath::RoundToDouble((FMath::IsFinite(At)?At:0.)*10)/10,0.,FMath::Max(0.,Timed.End));
 Say(FString::Printf(TEXT("the playhead at %s s: PLAY FROM plays the draft from there"),*NumText(S47ScriptEditor::Playhead())));
 Rebuild();
}

void SS47ScriptEditor::PlayFrom(double At)
{
 using namespace S47ScriptEditorLocal;
 FS47ScriptPlayer* P=Player();
 if(!P||!HaveDraft()){Say(TEXT("no script player"),true);Rebuild();return;}
 // a preview of this draft under way is played again from here (another script playing is not cut off: the player says so)
 if(P->PreviewOf(Draft().Id))P->StopRun(TEXT("played again from the playhead"));
 FString Why;
 if(!P->PreviewFrom(Draft(),At,Why)){Say(TEXT("not played: ")+Why,true);Rebuild();return;}
 UE_LOG(LogS47ScriptEditor,Display,TEXT("S47: director timeline %s: played from %.1f s (the playhead)"),*Draft().Id,At);
 // The game has to run for it to play: the panel goes, the draft stays. (The player's own line says where it plays from.)
 US47Main* Main=M;
 const FString Note=Why.IsEmpty()?FString():TEXT("Preview: ")+Draft().Name+TEXT(" (")+Why+TEXT(")");
 CloseIt();
 if(!Note.IsEmpty()&&Main&&Main->UI)Main->UI->Toast(Note,4);
}

void SS47ScriptEditor::PickStep(int32 I)
{
 using namespace S47ScriptEditorLocal;
 if(!HaveDraft()||!Draft().Actions.IsValidIndex(I))return;
 S47ScriptEditor::SelectStep(I);
 if(Draft().Actions[I].Do==ES47ScriptAct::Shot)S47ScriptEditor::SelectShot(I); // the director's camera works on it (F7)
 const FS47ScriptSpan* X=SpanOf(Timed,I);
 if(X&&FS47ScriptPlayer::TransportOn())S47ScriptEditor::Playhead()=X->Start; // DIRECTOR-MODE-01, step 5: PLAY FROM plays from it
 Say(FString::Printf(TEXT("picked %s: %s"),*StepName(Draft(),I),X?*WhenText(*X):TEXT("")));
 bScrollToStep=true;
 Rebuild();
}

void SS47ScriptEditor::MoveStep(int32 I,double Start)
{
 using namespace S47ScriptEditorLocal;
 if(!HaveDraft()||!Draft().Actions.IsValidIndex(I))return;
 FS47Script& D=Draft();
 const double Was=D.Actions[I].At,To=S47Script::AtForStart(D,I,Start);
 S47ScriptEditor::SelectStep(I);
 if(D.Actions[I].Do==ES47ScriptAct::Shot)S47ScriptEditor::SelectShot(I);
 if(To==Was){Say(FString::Printf(TEXT("%s stays where it was, written at %s s"),*StepName(D,I),*NumText(Was)));Rebuild();return;}
 D.Actions[I].At=To;
 FS47ScriptTimeline After;
 S47Script::Timeline(D,After);
 const FS47ScriptSpan* X=SpanOf(After,I);
 const double Plays=X?X->Start:To;
 Say(FString::Printf(TEXT("%s moved: written at %s s (was %s s), plays at %s s"),*StepName(D,I),*NumText(To),*NumText(Was),*NumText(Plays)));
 UE_LOG(LogS47ScriptEditor,Display,TEXT("S47: director timeline: step %d (%s) moved: at %.1f s (was %.1f s), plays at %.1f s"),I+1,S47Script::ActName(D.Actions[I].Do),To,Was,Plays);
 Changed();
}

void SS47ScriptEditor::NudgeStep(double By)
{
 using namespace S47ScriptEditorLocal;
 const int32 I=S47ScriptEditor::SelectedStep();
 if(I==INDEX_NONE){Say(TEXT("pick a step on the timeline first"),true);Rebuild();return;}
 FS47ScriptAction& A=Draft().Actions[I];
 const double Was=A.At;
 A.At=FMath::Max(0.,FMath::RoundToDouble((A.At+By)*10)/10);
 Say(FString::Printf(TEXT("%s: at %s s (was %s s)"),*StepName(Draft(),I),*NumText(A.At),*NumText(Was)));
 UE_LOG(LogS47ScriptEditor,Display,TEXT("S47: director timeline: step %d (%s) at %.1f s (was %.1f s)"),I+1,S47Script::ActName(A.Do),A.At,Was);
 Changed();
}

void SS47ScriptEditor::SortByTime()
{
 using namespace S47ScriptEditorLocal;
 if(!HaveDraft())return;
 FS47Script& D=Draft();
 FS47ScriptTimeline T;
 S47Script::Timeline(D,T);
 if(T.bInOrder){Say(TEXT("the rows are in the order they play already"));Rebuild();return;}
 // the order the player plays them in already (its sort is stable): what plays does not change, only how the rows read
 const int32 WasShot=S47ScriptEditor::SelectedShot(),WasStep=S47ScriptEditor::SelectedStep();
 int32 NowShot=INDEX_NONE,NowStep=INDEX_NONE;
 TArray<FS47ScriptAction> Sorted;
 Sorted.Reserve(D.Actions.Num());
 for(const FS47ScriptSpan& X:T.Spans)
 {
  if(X.Action==WasShot)NowShot=Sorted.Num();
  if(X.Action==WasStep)NowStep=Sorted.Num();
  Sorted.Add(D.Actions[X.Action]);
 }
 D.Actions=MoveTemp(Sorted);
 S47ScriptEditor::SelectShot(NowShot);
 S47ScriptEditor::SelectStep(NowStep);
 Say(TEXT("the rows are now in the order the steps play"));
 UE_LOG(LogS47ScriptEditor,Display,TEXT("S47: director timeline %s: rows put in the order they play (%d steps)"),*D.Id,D.Actions.Num());
 Changed();
}

void SS47ScriptEditor::Changed(){S47ScriptEditorLocal::Dirty()=true;Rebuild();}

void SS47ScriptEditor::Say(const FString& Text,bool bBad){Status=Text;bStatusBad=bBad;}

TSharedRef<SWidget> SS47ScriptEditor::Words(const FString& Text,float Size,int32 Tone)
{
 S47_USING_THEME
 const S47HudGauges::FHudPalette& Pal=S47HudGauges::Palette();
 const FLinearColor C=Tone==1?Css(Pal.Clock,Pal.ClockOn):Tone==2?Mute():Tone==3?Css(Pal.Low,Pal.LowOn):Body();
 return SNew(STextBlock).Text(FText::FromString(Text)).Font(Term(Size)).ColorAndOpacity(C);
}

TSharedRef<SWidget> SS47ScriptEditor::Btn(const FString& Text,TFunction<void()> Fn,bool bStrong)
{
 S47_USING_THEME
 const S47HudGauges::FHudPalette& Pal=S47HudGauges::Palette();
 const FLinearColor On=Css(Pal.Clock,Pal.ClockOn),Off=Css(Pal.Clock,bStrong?.85f:.6f);
 TSharedRef<STextBlock> T=SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("[%s]"),*Text))).Font(Term(bStrong?22:19));
 TSharedRef<SButton> B=SNew(SButton).ButtonStyle(FCoreStyle::Get(),"NoBorder").ContentPadding(FMargin(4,1))
  .OnClicked_Lambda([Fn]{if(Fn)Fn();return FReply::Handled();})[T];
 T->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([W=TWeakPtr<SButton>(B),On,Off]{const TSharedPtr<SButton> P=W.Pin();return FSlateColor(P.IsValid()&&P->IsHovered()?On:Off);}));
 return B;
}

TSharedRef<SWidget> SS47ScriptEditor::Field(const FString& Hint,const FString& Value,TFunction<void(const FString&)> Set,float Width)
{
 S47_USING_THEME
 return SNew(SBox).MinDesiredWidth(Px(Width))
 [
  SNew(SEditableTextBox).Text(FText::FromString(Value)).HintText(FText::FromString(Hint)).Font(Term(19))
  .ForegroundColor(FSlateColor(Body())).BackgroundColor(FSlateColor(Ink(.9f)))
  .OnTextChanged_Lambda([Set](const FText& T){if(Set)Set(T.ToString());S47ScriptEditorLocal::Dirty()=true;})
 ];
}

TSharedRef<SWidget> SS47ScriptEditor::Num(const FString& Hint,double Value,TFunction<void(double)> Set,float Width)
{
 return Field(Hint,S47ScriptEditorLocal::NumText(Value),[Set](const FString& S){const FString T=S.TrimStartAndEnd();if(Set&&T.IsNumeric())Set(FCString::Atod(*T));},Width);
}

TSharedRef<SWidget> SS47ScriptEditor::Cycle(const FString& Prefix,const TArray<FString>& Options,const FString& Value,TFunction<void(const FString&)> Set)
{
 const int32 I=Options.IndexOfByKey(Value);
 const FString Next=Options.Num()?Options[(I+1)%Options.Num()]:FString();
 return Btn(Prefix+(Value.IsEmpty()?FString(TEXT("-")):Value),[this,Set,Next]{if(Set)Set(Next);Changed();});
}

TSharedRef<SWidget> SS47ScriptEditor::PointRow(const FString& Label,TFunction<FS47ScriptPoint*()> Get)
{
 const FS47ScriptPoint* Now=Get();
 return SNew(SHorizontalBox)
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)[Words(Label+TEXT(" ")+S47ScriptEditorLocal::PointText(Now?*Now:FS47ScriptPoint()),19,2)]
  +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("HERE"),[this,Get]{FS47ScriptPoint P;if(Player()&&Player()->HereRoad(P)){if(FS47ScriptPoint* T=Get())*T=P;Changed();}else Say(TEXT("no player on the land here"),true);})]
  +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("LOOK"),[this,Get]{FS47ScriptPoint P;if(Player()&&Player()->LookRoad(P)){if(FS47ScriptPoint* T=Get())*T=P;Changed();}else Say(TEXT("nothing in view to set a point on"),true);})]
  +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("CLEAR"),[this,Get]{if(FS47ScriptPoint* T=Get())*T=FS47ScriptPoint();Changed();})];
}

TSharedRef<SWidget> SS47ScriptEditor::BuildList()
{
 using namespace S47ScriptEditorLocal;
 TSharedRef<SVerticalBox> V=SNew(SVerticalBox);
 V->AddSlot().AutoHeight().Padding(0,0,0,6)[Words(TEXT("SCRIPTS"),22,1)];
 FS47ScriptPlayer* P=Player();
 if(P)for(const FS47Script& S:P->Library())
 {
  const FString* Why=P->Refused().Find(S.Id);
  const FString Mark=Why?TEXT("!"):S.bEnabled?TEXT("ON "):TEXT("off");
  const bool bHere=S.Id==Draft().Id;
  V->AddSlot().AutoHeight()[Btn(FString::Printf(TEXT("%s %s%s"),*Mark,*S.Name.Left(22),bHere?TEXT(" <"):TEXT("")),[this,Id=S.Id]{Select(Id);Rebuild();})];
 }
 if(P&&P->Library().IsEmpty())V->AddSlot().AutoHeight()[Words(TEXT("none yet"),19,2)];
 V->AddSlot().AutoHeight().Padding(0,10,0,0)[Btn(TEXT("NEW SCRIPT"),[this]{NewScript();Rebuild();},true)];
 if(P&&P->Running())V->AddSlot().AutoHeight().Padding(0,12,0,0)[Words(FString::Printf(TEXT("PLAYING %s, %.0f s"),*P->RunningId(),P->RunAge()),19,1)];
 return V;
}

TSharedRef<SWidget> SS47ScriptEditor::BuildBody()
{
 using namespace S47ScriptEditorLocal;
 FS47Script& D=Draft();
 TSharedRef<SVerticalBox> V=SNew(SVerticalBox);
 // Name, id, on or off, how often.
 V->AddSlot().AutoHeight().Padding(0,0,0,4)
 [
  SNew(SHorizontalBox)
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)[Words(TEXT("NAME"),19,2)]
  +SHorizontalBox::Slot().AutoWidth()[Field(TEXT("what Tom calls it"),D.Name,[](const FString& S){Draft().Name=S;},260)]
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12,0,6,0)[Words(TEXT("ID"),19,2)]
  +SHorizontalBox::Slot().AutoWidth()[Field(TEXT("file name"),D.Id,[](const FString& S){Draft().Id=S47Script::CleanId(S);},200)]
 ];
 V->AddSlot().AutoHeight().Padding(0,0,0,8)
 [
  SNew(SHorizontalBox)
  +SHorizontalBox::Slot().AutoWidth()[Btn(D.bEnabled?TEXT("ON: plays by its trigger"):TEXT("OFF: preview only"),[this]{Draft().bEnabled=!Draft().bEnabled;Changed();})]
  +SHorizontalBox::Slot().AutoWidth()[Cycle(TEXT("REPEAT "),{TEXT("once"),TEXT("nightly"),TEXT("always")},S47Script::RepeatName(D.Repeat),[](const FString& S){Draft().Repeat=S47Script::RepeatFrom(S);})]
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8,0,4,0)[Words(D.Repeat==ES47ScriptRepeat::Always?TEXT("again after min"):TEXT(""),19,2)]
  +SHorizontalBox::Slot().AutoWidth()[D.Repeat==ES47ScriptRepeat::Always?Num(TEXT("min"),D.CooldownMin,[](double X){Draft().CooldownMin=FMath::Max(0.,X);}):SNullWidget::NullWidget]
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12,0,0,0)[Words(D.File.IsEmpty()?FString(TEXT("not saved yet")):FPaths::GetCleanFilename(D.File),18,2)]
 ];
 V->AddSlot().AutoHeight()[BuildTrigger()];
 V->AddSlot().AutoHeight().Padding(0,12,0,4)[Words(S47ScriptEditor::TimelineOn()?TEXT("ACTIONS (AT: seconds from the start, waits not counted; the timeline shows when each plays)"):TEXT("ACTIONS (seconds from the start)"),22,1)];
 for(int32 I=0;I<D.Actions.Num();++I)V->AddSlot().AutoHeight().Padding(0,0,0,6)[BuildAction(I)];
 V->AddSlot().AutoHeight().Padding(0,4,0,0)[BuildAdd()];
 // DIRECTOR-MODE-01, marks (S47DirectorMarks.h): how many were dropped while flying, the last one, and that one as a shot or the trigger.
 {
  const TArray<FS47DirectorMark>& Marks=S47DirectorMarks::Known();
  TSharedRef<SHorizontalBox> Row=SNew(SHorizontalBox);
  Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)[Words(Marks.IsEmpty()?FString(TEXT("MARKS: none yet (7 or 8 while flying)"))
   :FString::Printf(TEXT("MARKS %d, last %d: %s"),Marks.Num(),Marks.Last().N,*S47DirectorMarks::Line(Marks.Last())),19,2)];
  if(Marks.Num())
  {
   Row->AddSlot().AutoWidth()[Btn(TEXT("SHOT FROM LAST MARK"),[this]
   {
    const TArray<FS47DirectorMark>& All=S47DirectorMarks::Known();
    if(All.IsEmpty())return;
    FS47ScriptAction A=S47DirectorMarks::MarkToShot(All.Last());
    if(A.Path.IsEmpty()){Say(TEXT("the last mark is not over the land: no eye for a shot"),true);Rebuild();return;}
    FS47Script& Dr=Draft();
    A.At=Dr.Actions.Num()?FMath::RoundToDouble(Dr.Length()*10)/10:0.;
    Dr.Actions.Add(A);
    S47ScriptEditor::SelectShot(Dr.Actions.Num()-1);
    S47ScriptEditor::SelectStep(Dr.Actions.Num()-1); // DIRECTOR-MODE-01, step 4
    Say(FString::Printf(TEXT("a shot from mark %d at %.1f s (selected)"),All.Last().N,A.At));
    Changed();
   })];
   Row->AddSlot().AutoWidth()[Btn(TEXT("TRIGGER FROM LAST MARK"),[this]
   {
    const TArray<FS47DirectorMark>& All=S47DirectorMarks::Known();
    if(All.IsEmpty())return;
    const FS47ScriptTrigger From=S47DirectorMarks::MarkToTrigger(All.Last());
    if(!From.Point.bSet){Say(TEXT("the last mark is not over the land: no point for the trigger"),true);Rebuild();return;}
    // where and how big from the mark; its days, hours, mode and conditions as they were
    FS47ScriptTrigger& Tr=Draft().Trigger;
    Tr.Place.Reset();Tr.Point=From.Point;Tr.Shape=From.Shape;Tr.Radius=From.Radius;Tr.Height=From.Height;
    Say(FString::Printf(TEXT("the trigger: within %.0f m of (%.0f, %.0f), from mark %d"),Tr.Radius,Tr.Point.X,Tr.Point.Z,All.Last().N));
    Changed();
   })];
  }
  V->AddSlot().AutoHeight().Padding(0,8,0,0)[Row];
 }
 // What is wrong, what holds it back, and whether it would start now.
 TArray<FString> Warn;
 const TArray<FString> Errors=S47Script::Lint(D,&Warn);
 for(const FString& E:Errors)V->AddSlot().AutoHeight()[Words(TEXT("REFUSED: ")+E,19,3)];
 for(const FString& W:Warn)V->AddSlot().AutoHeight()[Words(TEXT("NOTE: ")+W,19,2)];
 if(FS47ScriptPlayer* P=Player())
 {
  const FString Why=P->WhyNot(D);
  V->AddSlot().AutoHeight().Padding(0,6,0,0)[Words(Why.IsEmpty()?FString(TEXT("NOW: its trigger holds; switched on it would start.")):TEXT("NOW: would not start: ")+Why,19,2)];
  V->AddSlot().AutoHeight()[Words(FString::Printf(TEXT("played %d times in this game; about %.0f s long"),P->PlayedCount(D.Id),D.Length()),18,2)];
 }
 return V;
}

TSharedRef<SWidget> SS47ScriptEditor::BuildTrigger()
{
 using namespace S47ScriptEditorLocal;
 FS47ScriptTrigger& T=Draft().Trigger;
 TSharedRef<SVerticalBox> V=SNew(SVerticalBox);
 V->AddSlot().AutoHeight().Padding(0,4,0,4)[Words(TEXT("TRIGGER (0 or empty: any)"),22,1)];
 V->AddSlot().AutoHeight().Padding(0,0,0,4)
 [
  SNew(SHorizontalBox)
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)[Words(TEXT("DAYS"),19,2)]
  +SHorizontalBox::Slot().AutoWidth()[Num(TEXT("from"),T.DayFrom,[](double X){Draft().Trigger.DayFrom=FMath::Max(0,int32(X));},60)]
  +SHorizontalBox::Slot().AutoWidth()[Num(TEXT("to"),T.DayTo,[](double X){Draft().Trigger.DayTo=FMath::Max(0,int32(X));},60)]
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12,0,6,0)[Words(TEXT("NIGHTS"),19,2)]
  +SHorizontalBox::Slot().AutoWidth()[Num(TEXT("from"),T.NightFrom,[](double X){Draft().Trigger.NightFrom=FMath::Max(0,int32(X));},60)]
  +SHorizontalBox::Slot().AutoWidth()[Num(TEXT("to"),T.NightTo,[](double X){Draft().Trigger.NightTo=FMath::Max(0,int32(X));},60)]
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12,0,6,0)[Words(TEXT("HOURS"),19,2)]
  +SHorizontalBox::Slot().AutoWidth()[Field(TEXT("23:30"),T.HourFrom<0?FString():S47Script::HourText(T.HourFrom),[](const FString& S){Draft().Trigger.HourFrom=S47Script::ParseHour(S);},80)]
  +SHorizontalBox::Slot().AutoWidth()[Field(TEXT("04:00"),T.HourTo<0?FString():S47Script::HourText(T.HourTo),[](const FString& S){Draft().Trigger.HourTo=S47Script::ParseHour(S);},80)]
 ];
 // Where: a place from the list, or a point of its own.
 TArray<FString> Places={TEXT("(anywhere)"),TEXT("(point)")};
 const FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 if(F&&F->EventPlaces)for(const FS47EventPlace& P:F->EventPlaces->All())Places.Add(P.Id);
 const FString Now=!T.Place.IsEmpty()?T.Place:T.Point.bSet?FString(TEXT("(point)")):FString(TEXT("(anywhere)"));
 TSharedRef<SHorizontalBox> Where=SNew(SHorizontalBox);
 Where->AddSlot().AutoWidth()[Cycle(TEXT("WHERE "),Places,Now,[this](const FString& S)
 {
  FS47ScriptTrigger& Tr=Draft().Trigger;
  if(S==TEXT("(anywhere)")){Tr.Place.Reset();Tr.Point=FS47ScriptPoint();}
  else if(S==TEXT("(point)")){Tr.Place.Reset();FS47ScriptPoint Here;if(Player()&&Player()->HereRoad(Here))Tr.Point=Here;Tr.Point.bSet=true;}
  else{Tr.Place=S;Tr.Point=FS47ScriptPoint();}
 })];
 Where->AddSlot().AutoWidth()[Btn(TEXT("NEAREST PLACE"),[this]
 {
  const FS47FreeformSession* Fs=M?M->Freeform.Get():nullptr;
  const FS47EventPlace* P=Fs&&Fs->EventPlaces?Fs->EventPlaces->Nearest(400):nullptr;
  if(!P){Say(TEXT("no place from the list within 400 m"),true);return;}
  Draft().Trigger.Place=P->Id;Draft().Trigger.Point=FS47ScriptPoint();Say(TEXT("place: ")+P->Id+TEXT(", ")+P->Title);Changed();
 })];
 // DIRECTOR-MODE-01, slice 4: one press from any WHERE to a point of its own where the player stands (road-local, on the ground; the
 // volume's shape and size as they were). The POINT row's HERE below does the same once there is a point.
 Where->AddSlot().AutoWidth()[Btn(TEXT("POINT HERE"),[this]
 {
  FS47ScriptPoint Here;
  if(!Player()||!Player()->HereRoad(Here)){Say(TEXT("no player on the land here"),true);return;}
  FS47ScriptTrigger& Tr=Draft().Trigger;
  Tr.Place.Reset();Tr.Point=Here;
  Say(FString::Printf(TEXT("the trigger's point is where you stand: (%.0f, %.0f)"),Here.X,Here.Z));
  Changed();
 })];
 if(Draft().Trigger.HasWhere())
 {
  Where->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(12,0,6,0)[Words(TEXT("WITHIN m"),19,2)];
  Where->AddSlot().AutoWidth()[Num(TEXT("m"),T.Radius,[](double X){Draft().Trigger.Radius=FMath::Max(1.,X);},70)];
 }
 V->AddSlot().AutoHeight().Padding(0,0,0,4)[Where];
 if(T.Place.IsEmpty()&&T.Point.bSet)V->AddSlot().AutoHeight().Padding(0,0,0,4)[PointRow(TEXT("POINT"),[]{return &Draft().Trigger.Point;})];
 // DIRECTOR-MODE-01 (slice 3): the volume around the place or the point: its shape and height band, then what the player does with it
 // and for how long. A box, a look and a leave need a point of their own (the lint says so).
 if(T.HasWhere())
 {
  TSharedRef<SHorizontalBox> ShapeRow=SNew(SHorizontalBox),ModeRow=SNew(SHorizontalBox);
  const auto Put=[](const TSharedRef<SHorizontalBox>& Row,TSharedRef<SWidget> W){Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,4,0)[W];};
  const bool bBox=T.Shape==ES47ScriptShape::Box;
  Put(ShapeRow,Cycle(TEXT("SHAPE "),{TEXT("circle"),TEXT("box")},bBox?TEXT("box"):TEXT("circle"),[](const FString& S){Draft().Trigger.Shape=S==TEXT("box")?ES47ScriptShape::Box:ES47ScriptShape::Circle;}));
  if(bBox)
  {
   Put(ShapeRow,Words(TEXT("HALF x"),19,2));Put(ShapeRow,Num(TEXT("m"),T.HalfX,[](double X){Draft().Trigger.HalfX=X;},60));
   Put(ShapeRow,Words(TEXT("z"),19,2));Put(ShapeRow,Num(TEXT("m"),T.HalfZ,[](double X){Draft().Trigger.HalfZ=X;},60));
   Put(ShapeRow,Words(TEXT("YAW"),19,2));Put(ShapeRow,Num(TEXT("radians"),T.Yaw,[](double X){Draft().Trigger.Yaw=X;},70));
  }
  Put(ShapeRow,Words(TEXT("HEIGHT m (0: any)"),19,2));Put(ShapeRow,Num(TEXT("m"),T.Height,[](double X){Draft().Trigger.Height=X;},60));
  V->AddSlot().AutoHeight().Padding(0,0,0,4)[ShapeRow];
  const TCHAR* const ModeNow=T.Mode==ES47ScriptMode::Look?TEXT("look"):T.Mode==ES47ScriptMode::Leave?TEXT("leave"):TEXT("enter");
  Put(ModeRow,Cycle(TEXT("MODE "),{TEXT("enter"),TEXT("look"),TEXT("leave")},ModeNow,[](const FString& S){Draft().Trigger.Mode=S==TEXT("look")?ES47ScriptMode::Look:S==TEXT("leave")?ES47ScriptMode::Leave:ES47ScriptMode::Enter;}));
  if(T.Mode==ES47ScriptMode::Look)
  {
   Put(ModeRow,Words(TEXT("WITHIN deg"),19,2));Put(ModeRow,Num(TEXT("deg"),T.Degrees,[](double X){Draft().Trigger.Degrees=X;},60));
   Put(ModeRow,Words(TEXT("FROM m"),19,2));Put(ModeRow,Num(TEXT("m"),T.LookRange,[](double X){Draft().Trigger.LookRange=X;},60));
  }
  Put(ModeRow,Words(TEXT("DWELL s"),19,2));Put(ModeRow,Num(TEXT("s"),T.Dwell,[](double X){Draft().Trigger.Dwell=X;},60));
  V->AddSlot().AutoHeight().Padding(0,0,0,4)[ModeRow];
 }
 for(int32 I=0;I<T.Conds.Num();++I)V->AddSlot().AutoHeight().Padding(0,0,0,2)[BuildCond(I)];
 V->AddSlot().AutoHeight()[Btn(TEXT("+ CONDITION"),[this]{FS47ScriptCond C;C.If=TEXT("outdoors");Draft().Trigger.Conds.Add(C);Changed();})];
 return V;
}

TSharedRef<SWidget> SS47ScriptEditor::BuildCond(int32 I)
{
 using namespace S47ScriptEditorLocal;
 FS47ScriptCond& C=Draft().Trigger.Conds[I];
 TSharedRef<SHorizontalBox> H=SNew(SHorizontalBox);
 H->AddSlot().AutoWidth()[Cycle(TEXT("IF "),S47Script::CondKinds(),C.If,[I](const FString& S){FS47ScriptCond& Cc=Draft().Trigger.Conds[I];Cc.If=S;if(S==TEXT("weather")&&!S47Script::WeatherWords().Contains(Cc.Arg))Cc.Arg=TEXT("clear");if(S.StartsWith(TEXT("moon_")))Cc.Num=.5;if(S==TEXT("near")||S==TEXT("far"))Cc.Num=100;if(S==TEXT("still_for"))Cc.Num=10;if(S==TEXT("looked_away"))Cc.Num=0;if(S==TEXT("door_shut_behind")||S==TEXT("looked_away"))Cc.Arg.Reset();})];
 if(C.If==TEXT("finding")||C.If==TEXT("no_finding"))H->AddSlot().AutoWidth()[Field(TEXT("finding id, * at the end for any"),C.Arg,[I](const FString& S){Draft().Trigger.Conds[I].Arg=S.TrimStartAndEnd();},300)];
 else if(C.If.StartsWith(TEXT("case_")))
 {
  TArray<FString> Lines;for(int32 L=0;L<FS47FreeformCases::CaseCount;++L)Lines.Add(CaseOption(L));
  H->AddSlot().AutoWidth()[Cycle(TEXT("CASE "),Lines,CaseOption(FMath::Clamp(int32(C.Num),0,FS47FreeformCases::CaseCount-1)),[I](const FString& S){Draft().Trigger.Conds[I].Num=FCString::Atoi(*S);})];
 }
 else if(C.If==TEXT("weather"))H->AddSlot().AutoWidth()[Cycle(TEXT(""),S47Script::WeatherWords(),C.Arg,[I](const FString& S){Draft().Trigger.Conds[I].Arg=S;})];
 else if(C.If.StartsWith(TEXT("moon_")))H->AddSlot().AutoWidth()[Num(TEXT("lit 0-1"),C.Num,[I](double X){Draft().Trigger.Conds[I].Num=FMath::Clamp(X,0.,1.);})];
 else if(C.If==TEXT("near")||C.If==TEXT("far"))
 {
  H->AddSlot().AutoWidth()[Field(TEXT("place id"),C.Arg,[I](const FString& S){Draft().Trigger.Conds[I].Arg=S.TrimStartAndEnd();},180)];
  H->AddSlot().AutoWidth()[Num(TEXT("m"),C.Num,[I](double X){Draft().Trigger.Conds[I].Num=FMath::Max(0.,X);})];
 }
 else if(C.If==TEXT("story_flag")||C.If==TEXT("no_story_flag")) // DIRECTOR-MODE-01: a story flag's id, as the lint asks
  H->AddSlot().AutoWidth()[Field(TEXT("story flag id"),C.Arg,[I](const FString& S){Draft().Trigger.Conds[I].Arg=S.TrimStartAndEnd();},200)];
 // TRIGGERS-20261201 (slice 5): still_for's seconds; looked_away's seconds away and a place to have looked at (empty: the trigger's own
 // middle); door_shut_behind's door (AS47Web's id, as 'doorSouth')
 else if(C.If==TEXT("still_for"))H->AddSlot().AutoWidth()[Num(TEXT("s still"),C.Num,[I](double X){Draft().Trigger.Conds[I].Num=FMath::Clamp(X,1.,600.);})];
 else if(C.If==TEXT("looked_away"))
 {
  H->AddSlot().AutoWidth()[Num(TEXT("s away"),C.Num,[I](double X){Draft().Trigger.Conds[I].Num=FMath::Clamp(X,0.,600.);})];
  H->AddSlot().AutoWidth()[Field(TEXT("place id (empty: the trigger)"),C.Arg,[I](const FString& S){Draft().Trigger.Conds[I].Arg=S.TrimStartAndEnd();},200)];
 }
 else if(C.If==TEXT("door_shut_behind"))H->AddSlot().AutoWidth()[Field(TEXT("door id"),C.Arg,[I](const FString& S){Draft().Trigger.Conds[I].Arg=S.TrimStartAndEnd();},180)];
 H->AddSlot().AutoWidth().Padding(8,0,0,0)[Btn(TEXT("DEL"),[this,I]{Draft().Trigger.Conds.RemoveAt(I);Changed();})];
 return H;
}

TSharedRef<SWidget> SS47ScriptEditor::BuildAction(int32 I)
{
 using namespace S47ScriptEditorLocal;
 FS47ScriptAction& A=Draft().Actions[I];
 const auto Act=[I]()->FS47ScriptAction*{return Draft().Actions.IsValidIndex(I)?&Draft().Actions[I]:nullptr;};
 TSharedRef<SVerticalBox> V=SNew(SVerticalBox);
 if(S47ScriptEditor::SelectedStep()==I)StepRow=V; // DIRECTOR-MODE-01, step 4: scrolled into view after a pick on the timeline
 // DIRECTOR-MODE-01, slice 4: a shot's row is also the shot list: which shot it is, its timing and lens at a glance, SELECT (the one
 // the director's camera works on, drawn yellow there) and PREVIEW FROM HERE. The selection follows the rows as they move or go.
 const bool bShot=A.Do==ES47ScriptAct::Shot;
 const bool bPicked=bShot&&S47ScriptEditor::SelectedShot()==I;
 // DIRECTOR-MODE-01, step 4: the step picked on the timeline is marked as the selected shot is, and the selections follow the rows
 // as they move or go (S47DirectorCam::AfterSwap, StepAfterRemove)
 const bool bStep=S47ScriptEditor::TimelineOn()&&S47ScriptEditor::SelectedStep()==I;
 TSharedRef<SHorizontalBox> Head=SNew(SHorizontalBox)
  +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)[Words(FString::Printf(TEXT("%s%d %s AT"),bPicked||bStep?TEXT("> "):TEXT(""),I+1,*FString(S47Script::ActName(A.Do)).ToUpper()),20,1)]
  +SHorizontalBox::Slot().AutoWidth()[Num(TEXT("s"),A.At,[Act](double X){if(auto* P=Act())P->At=FMath::Max(0.,X);},70)]
  +SHorizontalBox::Slot().AutoWidth().Padding(8,0,0,0)[Btn(TEXT("UP"),[this,I]{if(I>0){const int32 Was=S47ScriptEditor::SelectedShot(),WasStep=S47ScriptEditor::SelectedStep();Draft().Actions.Swap(I,I-1);S47ScriptEditor::SelectShot(S47DirectorCam::AfterSwap(Was,I,I-1));S47ScriptEditor::SelectStep(S47DirectorCam::AfterSwap(WasStep,I,I-1));Changed();}})]
  +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("DOWN"),[this,I]{if(I+1<Draft().Actions.Num()){const int32 Was=S47ScriptEditor::SelectedShot(),WasStep=S47ScriptEditor::SelectedStep();Draft().Actions.Swap(I,I+1);S47ScriptEditor::SelectShot(S47DirectorCam::AfterSwap(Was,I,I+1));S47ScriptEditor::SelectStep(S47DirectorCam::AfterSwap(WasStep,I,I+1));Changed();}})]
  +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("DEL"),[this,I]
  {
   if(!Draft().Actions.IsValidIndex(I))return;
   const int32 Was=S47ScriptEditor::SelectedShot(),WasStep=S47ScriptEditor::SelectedStep();
   Draft().Actions.RemoveAt(I);
   S47ScriptEditor::SelectShot(S47DirectorCam::AfterRemove(Draft().Actions,Was,I));
   S47ScriptEditor::SelectStep(S47DirectorCam::StepAfterRemove(WasStep,I));
   Changed();
  })];
 // DIRECTOR-MODE-01, step 4: when it plays, where that is not when it is written (a wait before it), and a step the game will skip
 if(S47ScriptEditor::TimelineOn())if(const FS47ScriptSpan* X=SpanOf(Timed,I))
 {
  if(X->Waited>1e-6)Head->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8,0,0,0)[Words(FString::Printf(TEXT("plays at %s s"),*NumText(X->Start)),18,2)];
  if(X->Clash!=INDEX_NONE)Head->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8,0,0,0)[Words(TEXT("SKIPPED IN PLAY (see the timeline)"),18,3)];
 }
 if(bShot)
 {
  const FString Lens=A.Fov2>0&&A.Fov2!=A.Fov?FString::Printf(TEXT("fov %s to %s"),*NumText(A.Fov),*NumText(A.Fov2)):FString::Printf(TEXT("fov %s"),*NumText(A.Fov));
  const FString Sum=FString::Printf(TEXT("shot %d: from %s s for %s s, %s, %s%s"),S47DirectorCam::ShotNumber(Draft().Actions,I),*NumText(A.At),*NumText(A.Secs),*Lens,A.Path.Num()>1?TEXT("moves to eye 2"):TEXT("one eye"),
   A.Room.IsEmpty()?TEXT(""):*(TEXT(", in ")+A.Room)); // DIRECTOR-MODE-01, step 3: a room of its own
  Head->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(12,0,6,0)[Words(Sum,19,bPicked?1:2)];
  Head->AddSlot().AutoWidth()[Btn(bPicked?TEXT("SELECTED"):TEXT("SELECT"),[this,I]{S47ScriptEditor::SelectShot(I);S47ScriptEditor::SelectStep(I);Say(TEXT("selected: the director's camera works on this shot (F7)"));Rebuild();})];
  Head->AddSlot().AutoWidth()[Btn(TEXT("PREVIEW FROM HERE"),[this,I]
  {
   if(!Draft().Actions.IsValidIndex(I))return;
   S47ScriptEditor::SelectShot(I);
   // DIRECTOR-MODE-01, step 5: from the moment it plays (the waits before it included), what is under way then joined part way;
   // s47.director.Transport 0: from its written At with what comes before it left out, as before
   if(FS47ScriptPlayer::TransportOn())
   {
    S47ScriptEditor::SelectStep(I);
    FS47ScriptTimeline Played; // (as the draft is now: a number typed into a row does not build the rows again)
    S47Script::Timeline(Draft(),Played);
    const FS47ScriptSpan* X=SpanOf(Played,I);
    S47ScriptEditor::Playhead()=X?X->Start:Draft().Actions[I].At;
    PlayFrom(S47ScriptEditor::Playhead());
    return;
   }
   PreviewIt(Draft().Actions[I].At);
  })];
 }
 V->AddSlot().AutoHeight()[Head];
 TSharedRef<SHorizontalBox> H=SNew(SHorizontalBox);
 const auto Add=[&H](TSharedRef<SWidget> W){H->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,4,0)[W];};
 const auto Text=[this,&Add,Act](const FString& Hint,const FString& Value,float W){Add(Field(Hint,Value,[Act](const FString& S){if(auto* P=Act())P->Text=S;},W));};
 const auto Secs=[this,&Add,Act](const FString& Hint,double Value){Add(Words(Hint,19,2));Add(Num(TEXT("s"),Value,[Act](double X){if(auto* P=Act())P->Secs=FMath::Max(0.,X);},60));};
 const auto Point=[this,&V,I](const FString& Label){V->AddSlot().AutoHeight().Padding(24,0,0,0)[PointRow(Label,[I]{return Draft().Actions.IsValidIndex(I)?&Draft().Actions[I].Point:nullptr;})];};
 switch(A.Do)
 {
 case ES47ScriptAct::Figure:
  Add(Cycle(TEXT("BODY "),S47Script::Bodies(),A.Kind,[Act](const FString& S){if(auto* P=Act())P->Kind=S;}));
  Add(Words(TEXT("m/s"),19,2));Add(Num(TEXT("m/s"),A.Speed,[Act](double X){if(auto* P=Act())P->Speed=FMath::Clamp(X,.2,6.);},60));
  Secs(TEXT("stands"),A.Secs);
  Add(Btn(A.bFlag?TEXT("GONE WHEN SEEN"):TEXT("STAYS WHEN SEEN"),[this,Act]{if(auto* P=Act())P->bFlag=!P->bFlag;Changed();}));
  V->AddSlot().AutoHeight().Padding(24,0,0,0)[H];
  V->AddSlot().AutoHeight().Padding(24,0,0,0)
  [
   SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)[Words(FString::Printf(TEXT("PATH %d points %s"),A.Path.Num(),A.Path.Num()?*PointText(A.Path.Last()):TEXT("")),19,2)]
   +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("+ HERE"),[this,Act]{FS47ScriptPoint P;if(Player()&&Player()->HereRoad(P)){if(auto* X=Act())X->Path.Add(P);Changed();}else Say(TEXT("no player on the land here"),true);})]
   +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("+ LOOK"),[this,Act]{FS47ScriptPoint P;if(Player()&&Player()->LookRoad(P)){P.Up=0;if(auto* X=Act())X->Path.Add(P);Changed();}else Say(TEXT("nothing in view to set a point on"),true);})]
   +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("- LAST"),[this,Act]{if(auto* X=Act())if(X->Path.Num())X->Path.Pop();Changed();})]
  ];
  return V;
 case ES47ScriptAct::Sky:
  Add(Cycle(TEXT("FORM "),S47Script::Forms(),A.Kind,[Act](const FString& S){if(auto* P=Act())P->Kind=S;}));
  if(A.Kind!=TEXT("high_track"))Add(Cycle(TEXT("PACE "),S47Script::Paces(),A.Who,[Act](const FString& S){if(auto* P=Act())P->Who=S;}));
  Add(Words(TEXT("ahead of the player, outdoors"),18,2));
  break;
 case ES47ScriptAct::Sound:
  Text(TEXT("recording, e.g. thudSoft"),A.Text,200);
  Add(Cycle(TEXT(""),S47Script::SoundPresets(),A.Text,[Act](const FString& S){if(auto* P=Act())P->Text=S;}));
  Add(Cycle(TEXT("ON "),S47Script::SoundWhere(),A.Who,[Act](const FString& S){if(auto* P=Act())P->Who=S;}));
  Add(Words(TEXT("gain"),19,2));Add(Num(TEXT("gain"),A.Gain,[Act](double X){if(auto* P=Act())P->Gain=FMath::Clamp(X,0.,2.);},60));
  V->AddSlot().AutoHeight().Padding(24,0,0,0)[H];
  if(A.Who==TEXT("placed"))Point(TEXT("FROM"));
  return V;
 case ES47ScriptAct::Dish:
  Add(Words(TEXT("az"),19,2));Add(Num(TEXT("az"),A.Az,[Act](double X){if(auto* P=Act())P->Az=FMath::Fmod(X+360.,360.);},60));
  Add(Words(TEXT("el"),19,2));Add(Num(TEXT("el"),A.El,[Act](double X){if(auto* P=Act())P->El=FMath::Clamp(X,0.,90.);},60));
  Add(Words(TEXT("slew"),19,2));Add(Num(TEXT("slew"),A.Slew,[Act](double X){if(auto* P=Act())P->Slew=FMath::Max(.5,X);},60));
  Secs(TEXT("back after (0 stays)"),A.Secs);
  Add(Words(TEXT("antenna (-1 all)"),19,2));Add(Num(TEXT("-1"),A.Index,[Act](double X){if(auto* P=Act())P->Index=FMath::Clamp(int32(X),-1,26);},50));
  break;
 case ES47ScriptAct::Fault:
  Add(Cycle(TEXT("KIND "),S47Script::FaultKinds(),A.Kind,[Act](const FString& S){if(auto* P=Act())P->Kind=S;}));
  if(A.Kind==TEXT("omen")){Add(Words(TEXT("severity"),19,2));Add(Num(TEXT("0-1"),A.Gain,[Act](double X){if(auto* P=Act())P->Gain=FMath::Clamp(X,0.,1.);},60));}
  if(A.Kind!=TEXT("power"))Secs(TEXT("for"),A.Secs);
  else Add(Words(TEXT("the feeder fails until mended"),18,2));
  V->AddSlot().AutoHeight().Padding(24,0,0,0)[H];
  if(A.Kind==TEXT("omen"))Point(TEXT("AT (none: the player)"));
  return V;
 case ES47ScriptAct::Line:
  Add(Cycle(TEXT("WHO "),S47Script::Voices(),A.Who,[Act](const FString& S){if(auto* P=Act())P->Who=S;}));
  Text(TEXT("the words, in English"),A.Text,420);
  break;
 case ES47ScriptAct::Toast:
  Text(TEXT("on the screen"),A.Text,420);Secs(TEXT("for"),A.Secs);
  break;
 case ES47ScriptAct::Note:
  Add(Field(TEXT("title"),A.Title,[Act](const FString& S){if(auto* P=Act())P->Title=S;},160));
  Text(TEXT("the note, by hand"),A.Text,380);
  break;
 case ES47ScriptAct::Evidence:
  Add(Field(TEXT("finding id"),A.Kind,[Act](const FString& S){if(auto* P=Act())P->Kind=S.TrimStartAndEnd();},200));
  Text(TEXT("what is kept"),A.Text,360);
  break;
 case ES47ScriptAct::Look:
  Secs(TEXT("turn takes"),A.Secs);
  V->AddSlot().AutoHeight().Padding(24,0,0,0)[H];
  Point(TEXT("AT"));
  return V;
 case ES47ScriptAct::Wait:
  Secs(A.bFlag?TEXT("at most"):TEXT("for"),A.Secs);
  Add(Btn(A.bFlag?TEXT("UNTIL LOOKED AT"):TEXT("PLAIN WAIT"),[this,Act]{if(auto* P=Act())P->bFlag=!P->bFlag;Changed();}));
  V->AddSlot().AutoHeight().Padding(24,0,0,0)[H];
  if(A.bFlag)Point(TEXT("AT"));
  return V;
 case ES47ScriptAct::Shot:
 {
  // SHOT-BEAT-01: the lens (and the one it ends on, 0: the same), the hold, the ease in and out; then the eyes and what it looks at.
  Add(Words(TEXT("fov"),19,2));Add(Num(TEXT("deg"),A.Fov,[Act](double X){if(auto* P=Act())P->Fov=FMath::Clamp(X,20.,90.);},60));
  Add(Words(TEXT("to (0 same)"),19,2));Add(Num(TEXT("deg"),A.Fov2,[Act](double X){if(auto* P=Act())P->Fov2=X<=0?0.:FMath::Clamp(X,20.,90.);},60));
  Secs(TEXT("held"),A.Secs);
  Add(Words(TEXT("in"),19,2));Add(Num(TEXT("s"),A.In,[Act](double X){if(auto* P=Act())P->In=FMath::Clamp(X,.3,3.);},50));
  Add(Words(TEXT("out"),19,2));Add(Num(TEXT("s"),A.Out,[Act](double X){if(auto* P=Act())P->Out=FMath::Clamp(X,.3,3.);},50));
  V->AddSlot().AutoHeight().Padding(24,0,0,0)[H];
  // DIRECTOR-MODE-01, step 3: each point from where you stand and look, exactly and in the frame you stand in (FS47ScriptPlayer::Stand):
  // HERE your eye (on any floor, crouched as you are), LOOK what the crosshair is on (an eye there at eye height over it); and what it
  // looks at: HERE your feet, LOOK the crosshair.
  const auto Stood=[this](FS47ScriptPlayer::FStand& St)->bool
  {
   FString Why;
   if(Player()&&Player()->Stand(St,Why))return true;
   Say(TEXT("not set: ")+(Why.IsEmpty()?FString(TEXT("no script player")):Why),true);Rebuild();
   return false;
  };
  const auto Put=[this,I](int32 Which,const FS47ScriptPoint& Pt,const FString& Room)
  {
   FString Said;
   const bool bOk=SetShotPoint(I,Which,Pt,Room,Said);
   Say(Said,!bOk);
   if(bOk)Changed();else Rebuild();
  };
  for(int32 Which=0;Which<2;++Which)
  {
   const bool bHas=A.Path.IsValidIndex(Which);
   if(Which==1&&A.Path.IsEmpty())break; // a second eye only after a first
   V->AddSlot().AutoHeight().Padding(24,0,0,0)
   [
    SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)[Words((Which==0?FString(TEXT("EYE ")):FString(TEXT("EYE 2, moves there (optional) ")))+PointText(bHas?A.Path[Which]:FS47ScriptPoint()),19,2)]
    +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("HERE"),[Stood,Put,Which]{FS47ScriptPlayer::FStand St;if(Stood(St))Put(Which,St.Eye,St.Room);})]
    +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("LOOK"),[Stood,Put,Which]{FS47ScriptPlayer::FStand St;if(Stood(St)){FS47ScriptPoint Pt=St.Look;Pt.Up+=ShotEyeUp;Put(Which,Pt,St.Room);}})]
    +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("CLEAR"),[this,I,Which]{if(Draft().Actions.IsValidIndex(I)&&Draft().Actions[I].Path.IsValidIndex(Which))Draft().Actions[I].Path.RemoveAt(Which);Changed();})]
   ];
  }
  V->AddSlot().AutoHeight().Padding(24,0,0,0)
  [
   SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)[Words(TEXT("LOOKS AT ")+PointText(A.Point),19,2)]
   +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("HERE"),[Stood,Put]{FS47ScriptPlayer::FStand St;if(Stood(St))Put(-1,St.Feet,St.Room);})]
   +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("LOOK"),[Stood,Put]{FS47ScriptPlayer::FStand St;if(Stood(St))Put(-1,St.Look,St.Room);})]
   +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("CLEAR"),[this,I]{if(Draft().Actions.IsValidIndex(I))Draft().Actions[I].Point=FS47ScriptPoint();Changed();})]
  ];
  return V;
 }
 default:break;
 }
 V->AddSlot().AutoHeight().Padding(24,0,0,0)[H];
 return V;
}

TSharedRef<SWidget> SS47ScriptEditor::BuildAdd()
{
 TSharedRef<SWrapBox> W=SNew(SWrapBox).UseAllottedSize(true);
 W->AddSlot()[Words(TEXT("ADD "),20,1)];
 for(int32 K=0;K<int32(ES47ScriptAct::Count);++K)
  W->AddSlot()[Btn(FString(TEXT("+ "))+FString(S47Script::ActName(ES47ScriptAct(K))).ToUpper(),[this,K]
  {
   FS47Script& D=S47ScriptEditorLocal::Draft();
   FS47ScriptAction A;A.Do=ES47ScriptAct(K);
   A.At=D.Actions.Num()?D.Actions.Last().At+2:0;
   switch(A.Do)
   {
   case ES47ScriptAct::Figure:A.Kind=TEXT("pale");A.Secs=6;A.bFlag=true;break;
   case ES47ScriptAct::Sky:A.Kind=TEXT("v");A.Who=TEXT("slow");break;
   case ES47ScriptAct::Sound:A.Text=TEXT("thudSoft");A.Who=TEXT("here");break;
   case ES47ScriptAct::Dish:A.Secs=30;break;
   case ES47ScriptAct::Fault:A.Kind=TEXT("omen");A.Gain=.6;A.Secs=15;break;
   case ES47ScriptAct::Line:A.Who=TEXT("dale");break;
   case ES47ScriptAct::Toast:A.Secs=4;break;
   case ES47ScriptAct::Evidence:A.Kind=TEXT("script_")+D.Id;break;
   case ES47ScriptAct::Look:A.Secs=1.5;if(Player())Player()->LookRoad(A.Point);break;
   case ES47ScriptAct::Wait:A.Secs=5;break;
   case ES47ScriptAct::Shot: // SHOT-BEAT-01: from where the player stands onto what they look at
   {
    // DIRECTOR-MODE-01, step 3: exactly as they see it (S47DirectorCam::StandShotNow): their own eye on whatever floor they stand,
    // what the crosshair is on, their own lens, and room 6 as well. Not there: a bare shot to fill in, and why.
    A.Secs=6;
    FS47ScriptAction Seen;FString Why,Looks;
    if(S47DirectorCam::StandShotNow(M,A.At,A.Secs,Seen,Why,&Looks))
    {
     A=Seen;
     Say(FString::Printf(TEXT("a shot from where you stand, through your lens (%.0f degrees), onto %s%s"),A.Fov,*Looks,A.Room.IsEmpty()?TEXT(""):*(TEXT(", in ")+A.Room)));
    }
    else Say(TEXT("a shot to fill in: not from where you stand, ")+Why,true);
    break;
   }
   default:break;
   }
   D.Actions.Add(A);
   if(A.Do==ES47ScriptAct::Shot)S47ScriptEditor::SelectShot(D.Actions.Num()-1); // DIRECTOR-MODE-01: a new shot is the selected one
   S47ScriptEditor::SelectStep(D.Actions.Num()-1); // step 4: and any new step the one picked on the timeline
   Changed();
  })];
 return W;
}

TSharedRef<SWidget> SS47ScriptEditor::BuildBar()
{
 const auto Line=[this]()->FText
 {
  const FString Mark=S47ScriptEditorLocal::Dirty()?TEXT("UNSAVED  "):TEXT("");
  return FText::FromString(Mark+Status);
 };
 S47_USING_THEME
 const S47HudGauges::FHudPalette& Pal=S47HudGauges::Palette();
 const FLinearColor Ok=Css(Pal.Clock,Pal.ClockOn),Bad=Css(Pal.Low,Pal.LowOn);
 return SNew(SVerticalBox)
  +SVerticalBox::Slot().AutoHeight()
  [
   SNew(SHorizontalBox)
   +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("SAVE"),[this]{SaveIt();},true)]
   +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("PREVIEW (play now)"),[this]{PreviewIt();},true)]
   +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("STOP"),[this]{StopIt();},true)]
   +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("READ AGAIN"),[this]{if(Player())Player()->Reload();Say(TEXT("read the scripts again"));Rebuild();})]
   +SHorizontalBox::Slot().AutoWidth()[Btn(TEXT("CLOSE"),[this]{CloseIt();},true)]
  ]
  +SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)
  [
   SNew(STextBlock).Font(Term(19)).AutoWrapText(true).Text_Lambda(Line)
   .ColorAndOpacity_Lambda([this,Ok,Bad]{return FSlateColor(bStatusBad?Bad:Ok);})
  ];
}

void SS47ScriptEditor::Select(const FString& Id)
{
 using namespace S47ScriptEditorLocal;
 const FS47ScriptPlayer* P=Player();
 const FS47Script* S=P?P->Find(Id):nullptr;
 if(!S)return;
 Draft()=*S;HaveDraft()=true;Dirty()=false;
 S47ScriptEditor::SelectShot(INDEX_NONE);
 S47ScriptEditor::SelectStep(INDEX_NONE); // DIRECTOR-MODE-01, step 4
 S47ScriptEditor::Playhead()=0; // step 5
 const FString* Why=P->Refused().Find(Id);
 Say(Why?TEXT("this one will not play: ")+*Why:TEXT("opened ")+Id,Why!=nullptr);
}

void SS47ScriptEditor::NewScript()
{
 using namespace S47ScriptEditorLocal;
 FS47Script S;
 S.Id=FString::Printf(TEXT("script_%s"),*FDateTime::Now().ToString(TEXT("%m%d_%H%M%S")));
 S.Name=TEXT("New script");
 S.bEnabled=false;
 S.Trigger.HourFrom=23;S.Trigger.HourTo=4;
 Draft()=S;HaveDraft()=true;Dirty()=true;
 S47ScriptEditor::SelectShot(INDEX_NONE);
 S47ScriptEditor::SelectStep(INDEX_NONE); // DIRECTOR-MODE-01, step 4
 S47ScriptEditor::Playhead()=0; // step 5
 Say(TEXT("a new script: give it a name, a trigger and actions, then SAVE"));
}

void SS47ScriptEditor::SaveIt()
{
 using namespace S47ScriptEditorLocal;
 FS47ScriptPlayer* P=Player();
 if(!P){Say(TEXT("no script player"),true);return;}
 FString Why;
 if(P->Store(Draft(),Why)){Dirty()=false;if(const FS47Script* S=P->Find(Draft().Id))Draft().File=S->File;Say(TEXT("saved: ")+Why);}
 else Say(TEXT("not saved: ")+Why,true);
 Rebuild();
}

void SS47ScriptEditor::PreviewIt(double From)
{
 FS47ScriptPlayer* P=Player();
 if(!P){Say(TEXT("no script player"),true);return;}
 FString Why;
 // DIRECTOR-MODE-01, slice 4: from a shot's start, the actions before it left out (S47DirectorCam::FromTime); 0: the whole draft.
 if(!P->Preview(From>0?S47DirectorCam::FromTime(S47ScriptEditorLocal::Draft(),From):S47ScriptEditorLocal::Draft(),Why)){Say(TEXT("not played: ")+Why,true);Rebuild();return;}
 // The game has to run for it to play: the panel goes, the draft stays.
 US47Main* Main=M;
 const FString Name=S47ScriptEditorLocal::Draft().Name+(From>0?FString::Printf(TEXT(", from %s s"),*S47ScriptEditorLocal::NumText(From)):FString());
 CloseIt();
 if(Main&&Main->UI)Main->UI->Toast(TEXT("Preview: ")+Name+(Why.IsEmpty()?FString():TEXT(" (")+Why+TEXT(")")),4);
}

void SS47ScriptEditor::StopIt()
{
 if(FS47ScriptPlayer* P=Player()){P->StopRun(TEXT("the editor"));Say(TEXT("stopped"));}
 Rebuild();
}

void SS47ScriptEditor::CloseIt()
{
 if(M&&M->UI)M->UI->Close();
}

FReply SS47ScriptEditor::OnKeyDown(const FGeometry& G,const FKeyEvent& E)
{
 if(E.GetKey()==EKeys::Escape||E.GetKey()==EKeys::F10){CloseIt();return FReply::Handled();}
 return FReply::Unhandled();
}
