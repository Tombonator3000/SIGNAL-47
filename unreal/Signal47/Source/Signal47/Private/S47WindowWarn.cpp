#include "S47WindowWarn.h"
#include "S47Audio.h"
#include "S47FarmSite.h"
#include "S47Figures.h"
#include "S47Freeform.h"
#include "S47Glance.h"
#include "S47Glimpses.h"
#include "S47HighwayUfo.h"
#include "S47Image.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Raster.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47Seen.h"
#include "S47Sky.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WorldLife.h"
#include "Engine/Texture2D.h"
#include "HAL/IConsoleManager.h"
#include "S47DreadBlink.h"
#include "Materials/MaterialInstanceDynamic.h"

static TAutoConsoleVariable<int32> CVarHorrorWindowWarn(TEXT("s47.horror.WindowWarn"),1,TEXT("FELT-WEEK1-REST-20261114 (7): in SARO's lit control room at night, when one of the game's bodies really stands behind the player (in the room, in clear sight, within 10 m, out of view) and he faces the north glass, its pale shape shows faintly in the pane where its reflection would be and a board gives behind him; at most twice a night, 40 game minutes apart. 1 on, 0 as before."),ECVF_Default);

namespace
{
 // S47SaroRooms' WindowX: the six panes of the control room's north glass.
 constexpr double WwPaneX[]={-4.5,-2.7,-.9,.9,2.7,4.5};
 // The painted outline (S47Figures' card): 1.36 m high, 0.68 wide, the feet 7.4 per cent up, the head's middle 1.1 m over them.
 constexpr double WwCardH=1.36,WwCardW=.68,WwCardFeet=.074*WwCardH,WwCardHead=1.1;
 constexpr double WwLookEvery=.25; // seconds between two searches while nothing shows
 FVector WwLevel(const FVector& V){return FVector(V.X,0,V.Z);}
}

bool FS47WindowWarn::On(){return CVarHorrorWindowWarn.GetValueOnGameThread()!=0;}

FS47WindowWarn::FS47WindowWarn(US47Main* Main):M(Main){}
FS47WindowWarn::~FS47WindowWarn()=default;

bool FS47WindowWarn::Behind(const FVector& Eye,const FVector& Fwd,const FVector& Body)
{
 const FVector To=WwLevel(Body-Eye),F=WwLevel(Fwd).GetSafeNormal();
 const double D=To.Size();
 if(!FMath::IsFinite(D)||D<NearM||D>ReachM||F.IsNearlyZero())return false;
 return FVector::DotProduct(To/D,F)<BehindDot;
}

TOptional<FVector> FS47WindowWarn::OnGlass(const FVector& Eye,const FVector& Image)
{
 if(!(Eye.Z>GlassZ)||!(Image.Z<GlassZ))return {};
 const double T=(GlassZ-Eye.Z)/(Image.Z-Eye.Z);
 if(!FMath::IsFinite(T)||T<=0||T>=1)return {};
 FVector P=Eye+(Image-Eye)*T;P.Z=GlassZ;
 return P;
}

int32 FS47WindowWarn::PaneAt(const FVector& P)
{
 if(!FMath::IsFinite(P.X)||!FMath::IsFinite(P.Y)||P.Y<PaneLowY||P.Y>PaneHighY)return INDEX_NONE;
 for(int32 I=0;I<int32(UE_ARRAY_COUNT(WwPaneX));++I)if(FMath::Abs(P.X-WwPaneX[I])<=PaneHalfW)return I;
 return INDEX_NONE;
}

bool FS47WindowWarn::Reflects(const FVector& Eye,const FVector& Fwd,const FVector& Body,FVector& OutImage,const TCHAR** Why)
{
 const auto No=[Why](const TCHAR* W){if(Why)*Why=W;return false;};
 if(!(Eye.Z>GlassZ)||!(Body.Z>GlassZ))return No(TEXT("not both inside the glass"));
 if(Eye.Z-GlassZ>GlassFarM)return No(TEXT("too far from the glass"));
 if(!Behind(Eye,Fwd,Body))return No(TEXT("not behind him within reach"));
 const FVector Image=Mirror(Body);
 const TOptional<FVector> P=OnGlass(Eye,Image);
 if(!P)return No(TEXT("its image is not through the glass"));
 if(PaneAt(*P)==INDEX_NONE)return No(TEXT("its image falls on the wall between the panes"));
 const FVector To=(*P-Eye).GetSafeNormal();
 if(FVector::DotProduct(To,Fwd.GetSafeNormal())<FacingDot)return No(TEXT("he does not face that pane"));
 OutImage=Image;
 if(Why)*Why=TEXT("");
 return true;
}

bool FS47WindowWarn::ReflectsIn(const FS47Area& Room,const FVector& Eye,const FVector& Fwd,const FVector& Body,FVector& OutImage,const TCHAR** Why)
{
 if(!Room.bValid||!Room.Contains(Body)){if(Why)*Why=TEXT("not in the control room");return false;}
 return Reflects(Eye,Fwd,Body,OutImage,Why);
}

bool FS47WindowWarn::BudgetAllows(int32 Night,int32 InLastNight,int32 CountThatNight,double Clock,double InLastClock)
{
 if(Night!=InLastNight)return true;
 return CountThatNight<TwicePerNight&&Clock-InLastClock>=GapSeconds;
}

double FS47WindowWarn::OpacityAt(double At)
{
 if(!(At>=0)||At>=ShowSeconds)return 0;
 if(At<FadeIn)return PeakOpacity*At/FadeIn;
 if(At>ShowSeconds-FadeOut)return PeakOpacity*(ShowSeconds-At)/FadeOut;
 return PeakOpacity;
}

void FS47WindowWarn::Begin(const S47J::FObj& Saved)
{
 Hide();
 LastNight=FMath::Max(0,S47J::Int(Saved,TEXT("night")));NightCount=FMath::Max(0,S47J::Int(Saved,TEXT("count")));
 Total=FMath::Max(0,S47J::Int(Saved,TEXT("total")));
 LastClock=Saved.IsValid()&&Saved->HasField(TEXT("clock"))?S47J::Num(Saved,TEXT("clock")):-1e9;
 Look=0;
}

S47J::FObj FS47WindowWarn::Save() const
{
 const auto O=S47J::New();
 if(LastNight>0)
 {
  S47J::Set(O,TEXT("night"),LastNight);S47J::Set(O,TEXT("count"),NightCount);S47J::Set(O,TEXT("clock"),LastClock);
  S47J::Set(O,TEXT("total"),Total);
 }
 return O;
}

void FS47WindowWarn::Stop(){Hide();}

void FS47WindowWarn::Hide()
{
 if(ShowFor>=0)UE_LOG(LogTemp,Display,TEXT("S47: window warn: the shape in the glass is gone"));
 ShowFor=-1;bLost=false;
 if(G&&BuiltFor.IsValid()){if(Mat)S47Figures::SetOpacity(Mat,0);G->SetVisible(false);}
}

bool FS47WindowWarn::Build()
{
 AS47Web* W=M?M->Web.Get():nullptr;
 if(!IsValid(W))return false;
 if(BuiltFor.Get()!=W){G.Reset();Card=nullptr;Mat=nullptr;bBuildFailed=false;}
 if(G)return true;
 if(bBuildFailed)return false;
 bBuildFailed=true;BuiltFor=W;
 // The painted outline, every pixel pale, its shape the picture's own, mirrored as a reflection is.
 if(!Tex.IsValid())
 {
  FS47Pix Im;
  if(!S47Raster::Art(TEXT("silhouetteStand"),Im)||Im.W<2||Im.H<2||Im.P.Num()<Im.W*Im.H){UE_LOG(LogTemp,Display,TEXT("S47: window warn: no outline picture in this build"));return false;}
  TArray<FColor> Px;Px.SetNumZeroed(Im.W*Im.H);
  for(int32 Y=0;Y<Im.H;++Y)for(int32 X=0;X<Im.W;++X)
  {
   const float A=FMath::Clamp(Im.P[Y*Im.W+(Im.W-1-X)].W,0.f,1.f);
   Px[Y*Im.W+X]=FColor(255,255,255,uint8(FMath::RoundToInt(A*255.f)));
  }
  Tex.Reset(S47Image::FromPixels(Px,Im.W,Im.H));
  if(!Tex.IsValid())return false;
 }
 TUniquePtr<FS47Group> New=MakeUnique<FS47Group>(W,TEXT("windowWarn"));
 // the room's own light on it, given back by the glass: a warm grey, never a glow
 Mat=New->Basic(FLinearColor(.34f,.30f,.25f),TEXT("M_Web_Unlit_Trans_2S"));
 if(!Mat)return false;
 S47Figures::SetMap(Mat,Tex.Get());S47Figures::SetOpacity(Mat,0);
 Card=New->Group(&New->Root());
 New->Plane(Card,WwCardW,WwCardH,Mat,FVector(0,WwCardH/2-WwCardFeet,0));
 New->RenderOrder(2);New->SetVisible(false);New->AddToScene();
 G=MoveTemp(New);bBuildFailed=false;
 return true;
}

bool FS47WindowWarn::Gate() const
{
 if(!On()||!M||!M->Freeform||!M->Freeform->Active()||M->Freeform->Dead()||M->Freeform->InTutorial()||M->Freeform->Held())return false;
 if(M->Mode!=US47Main::EMode::Play||M->ModalOpen()||!M->World||M->World->bDriving||!M->Player||!M->Web)return false;
 if(M->Web->Area()!=TEXT("saro")||M->Player->OnRoof()||!M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos))return false;
 // night outside, the room lit: no power cut, nothing taking the light
 if(!M->Life||!M->Life->Sky.IsValid()||M->Life->Sky->DaylightGame>=.1)return false;
 if(M->SaroNight&&M->SaroNight->Power&&M->SaroNight->Power->Out()&&M->SaroNight->Power->Inner<.5)return false;
 if(M->Freeform->Taken&&M->Freeform->Taken->Busy())return false;
 if(FS47Glance::Taking())return false; // INTEG-FIX-20261201: not over a glance's taking
 return M->HighwayUfo.IsValid();
}

void FS47WindowWarn::Gather(TArray<FVector>& Heads,const FVector* ScreenTallChest,const FVector* DoorBodyEye) const
{
 // Only bodies that are drawn now: what the set hears but nothing stands for (a warning on a place, the taken) is not here.
 if(M->Night&&M->Night->Glimpses)for(const auto& V:M->Night->Glimpses->Individuals())if(V.bRendered&&!V.bRoof)Heads.Add(V.Eye);
 if(M->Freeform->FarmSite)if(const TOptional<FVector> At=M->Freeform->FarmSite->VisitBodyEye())Heads.Add(*At);
 if(DoorBodyEye)Heads.Add(*DoorBodyEye);
 if(ScreenTallChest)Heads.Add(*ScreenTallChest+FVector(0,.5,0));
}

void FS47WindowWarn::Place(const FVector& Eye,const FVector& Head)
{
 if(!G||!Card)return;
 const double Floor=M->Player->FloorY;
 const double Scale=FMath::Clamp((Head.Y-Floor)/WwCardHead,.5,2.2);
 const FVector Image=Mirror(FVector(Head.X,Floor,Head.Z));
 G->Root().Position=Image;G->Root().Scale=FVector(Scale);G->Root().Apply();
 Card->Rotation=FVector(0,FMath::Atan2(Eye.X-Image.X,Eye.Z-Image.Z),0);Card->Apply();
}

void FS47WindowWarn::Step(double Dt,const FVector* ScreenTallChest,const FVector* DoorBodyEye)
{
 if(!M||Dt<=0)return;
 if(!Gate()){if(ShowFor>=0)Hide();return;}
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 const FVector Eye=Cam.Pos,Fwd=Cam.Forward;
 const FS47Area Room=M->Web->Rect(TEXT("room.bounds"));
 if(!Room.bValid){if(ShowFor>=0)Hide();return;}
 if(ShowFor>=0)
 {
  // It follows the one it shows (the nearest body to it, within a stride); turned to, gone or moved out of the glass, it fades.
  TArray<FVector> Heads;Gather(Heads,ScreenTallChest,DoorBodyEye);
  const FVector* Near=nullptr;double Best=1.2;
  for(const FVector& H:Heads){const double D=FVector::Dist(H,Follow);if(D<Best){Best=D;Near=&H;}}
  FVector Image;
  if(Near&&ReflectsIn(Room,Eye,Fwd,*Near,Image)){Follow=*Near;if(!bLost)Place(Eye,Follow);}
  else if(!bLost)
  {
   bLost=true;
   // fade from where it is now, without a jump
   const double Now=OpacityAt(ShowFor);
   ShowFor=FMath::Max(ShowFor,ShowSeconds-FadeOut*(Now/PeakOpacity));
  }
  ShowFor+=Dt;
  if(ShowFor>=ShowSeconds){Hide();return;}
  if(Mat)S47Figures::SetOpacity(Mat,OpacityAt(ShowFor));
  return;
 }
 Look-=Dt;
 if(Look>0)return;
 Look=WwLookEvery;
 const double Clock=M->Freeform->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(!BudgetAllows(Night,LastNight,NightCount,Clock,LastClock))return;
 TArray<FVector> Heads;Gather(Heads,ScreenTallChest,DoorBodyEye);
 for(const FVector& Head:Heads)
 {
  FVector Image;
  if(!ReflectsIn(Room,Eye,Fwd,Head,Image))continue;
  // Fair: it really stands in the room in clear sight of his eyes (turning round shows it), and the pane is glass he sees through.
  const FVector Short=Head+(Eye-Head).GetSafeNormal()*.45;
  if(!M->HighwayUfo->ClearSight(Eye,Short))continue;
  const TOptional<FVector> P=OnGlass(Eye,Image);
  if(!P||!M->HighwayUfo->ClearSight(Eye,*P+(Image-Eye).GetSafeNormal()*.4))continue;
  if(!Build())return;
  if(Night!=LastNight){LastNight=Night;NightCount=0;}
  ++NightCount;++Total;LastClock=Clock;
  Follow=Head;bLost=false;ShowFor=0;
  Place(Eye,Head);S47Figures::SetOpacity(Mat,0);G->SetVisible(true);
  // a board gives under its weight, behind him, where it stands
  if(M->Audio)M->Audio->Play(TEXT("thud_soft"),.22f,S47Three::ToUE(FVector(Head.X,M->Player->FloorY,Head.Z)),.8f);
  UE_LOG(LogTemp,Display,TEXT("S47: window warn: a shape in pane %d, %.1f m behind him (night %d, %d tonight)"),PaneAt(*P),FVector::Dist(WwLevel(Eye),WwLevel(Head)),Night,NightCount);
  FS47DreadBlink::Near(M,FS47DreadBlink::EWhy::Window); // BLACK-MOMENT-20261204 (s47.dread.Blink): a glance at the glass with something really behind
  return;
 }
}

bool FS47WindowWarn::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s window warn: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 // He stands 2 m in from the glass, facing north (-z) toward the pane at x .9; eyes at 1.62.
 const FVector Eye(.9,1.62,GlassZ+2.),North(0,0,-1);
 Check(Behind(Eye,North,FVector(.9,1.3,GlassZ+5.))&&Behind(Eye,North,FVector(2.,1.3,GlassZ+4.)),TEXT("one 3 m straight behind him, or a little to the side, is behind"));
 Check(!Behind(Eye,North,FVector(.9,1.3,GlassZ+1.))&&!Behind(Eye,North,FVector(3.9,1.3,GlassZ+2.1)),TEXT("one in front of him or at his side is not"));
 Check(!Behind(Eye,North,FVector(.9,1.3,GlassZ+2.5))&&!Behind(Eye,North,FVector(.9,1.3,GlassZ+2.+ReachM+.5)),TEXT("not nearer than a step nor beyond 10 m"));
 Check(Behind(Eye,FVector(0,-.9,-.2),FVector(.9,1.3,GlassZ+5.)),TEXT("behind is level: looking down at the floor does not change it"));
 const FVector B(.9,1.3,GlassZ+5.);
 Check(Mirror(B).Equals(FVector(.9,1.3,GlassZ-5.))&&Mirror(Mirror(B)).Equals(B),TEXT("the mirror point lies as far beyond the glass as it stands in front, and mirrors back"));
 const TOptional<FVector> P=OnGlass(Eye,Mirror(B));
 Check(P.IsSet()&&FMath::IsNearlyEqual(P->Z,GlassZ)&&FMath::IsNearlyEqual(P->X,.9)&&P->Y>1.3&&P->Y<1.62,TEXT("the image crosses the glass between his eyes and its head, on his line"));
 Check(!OnGlass(FVector(.9,1.6,GlassZ-1.),Mirror(B)).IsSet()&&!OnGlass(Eye,B).IsSet(),TEXT("no crossing from outside, nor to a point on his side"));
 Check(PaneAt(FVector(.9,1.5,GlassZ))==3&&PaneAt(FVector(-4.5,2.,GlassZ))==0&&PaneAt(FVector(1.8,1.5,GlassZ))==INDEX_NONE&&PaneAt(FVector(.9,.5,GlassZ))==INDEX_NONE&&PaneAt(FVector(9.,1.5,GlassZ))==INDEX_NONE,
  TEXT("a pane is found by its span and height; the mullion, the sill's wall and past the end are not glass"));
 FVector Image;const TCHAR* Why=nullptr;
 Check(Reflects(Eye,North,B,Image,&Why)&&Image.Equals(Mirror(B)),TEXT("one behind him, facing the pane: its reflection shows"));
 Check(!Reflects(Eye,FVector(0,0,1),B,Image,&Why),TEXT("facing it, there is nothing in the glass (he sees it)"));
 Check(!Reflects(Eye,FVector(1,0,0),FVector(-3.,1.3,GlassZ+2.),Image,&Why),TEXT("facing along the glass, not into it: nothing"));
 Check(!Reflects(FVector(.9,1.62,GlassZ+GlassFarM+1.),North,FVector(.9,1.3,GlassZ+GlassFarM+4.),Image,&Why),TEXT("from the far end of the room: nothing"));
 Check(!Reflects(Eye,North,FVector(.9,1.3,GlassZ-1.),Image,&Why),TEXT("one outside the glass is not a reflection"));
 Check(!Reflects(FVector(1.8,1.62,GlassZ+2.),North,FVector(1.8,1.3,GlassZ+5.),Image,&Why),TEXT("its image on the mullion between two panes: nothing"));
 Check(!Reflects(Eye,North,FVector(.9,1.3,GlassZ+13.),Image,&Why),TEXT("beyond 10 m: nothing"));
 {
  FS47Area Room;Room.MinX=-6.;Room.MaxX=6.;Room.MinZ=GlassZ;Room.MaxZ=GlassZ+8.;Room.bValid=true;
  const FVector Yard(.9,1.3,GlassZ+9.5); // past the room's south wall, straight behind him, in reach
  bool bOut=Reflects(Eye,North,Yard,Image)&&!ReflectsIn(Room,Eye,North,Yard,Image,&Why)&&!ReflectsIn(Room,Eye,North,FVector(7.,1.3,GlassZ+5.),Image,&Why);
  bOut&=ReflectsIn(Room,Eye,North,B,Image,&Why);
  FS47Area None;bOut&=!ReflectsIn(None,Eye,North,B,Image,&Why);
  Check(bOut,TEXT("a body outside the control room (the yard, the annex, a corridor) never shows in the glass; one inside does"));
 }
 Check(BudgetAllows(5,4,2,100,99)&&BudgetAllows(5,5,0,1000,-1e9)&&BudgetAllows(5,5,1,GapSeconds+10,10)&&!BudgetAllows(5,5,1,GapSeconds+9,10)&&!BudgetAllows(5,5,TwicePerNight,1e9,0),
  TEXT("at most twice a night, 40 game minutes apart; a new night starts afresh"));
 Check(OpacityAt(-.1)==0&&OpacityAt(ShowSeconds)==0&&FMath::IsNearlyEqual(OpacityAt(ShowSeconds/2),PeakOpacity)&&OpacityAt(FadeIn/2)<PeakOpacity&&OpacityAt(ShowSeconds-FadeOut/2)<PeakOpacity&&PeakOpacity<=.25,
  TEXT("faint: up, held, down within two seconds, never more than a quarter"));
 FS47WindowWarn Old(nullptr);Old.Begin(nullptr);
 Check(Old.Save()->Values.Num()==0&&Old.Count()==0&&!Old.Showing(),TEXT("an older save has none and saves none"));
 const auto S=S47J::New();S47J::Set(S,TEXT("night"),7);S47J::Set(S,TEXT("count"),1);S47J::Set(S,TEXT("clock"),500000.);S47J::Set(S,TEXT("total"),3);
 FS47WindowWarn A(nullptr);A.Begin(S47J::Read(S47J::Write(S)));FS47WindowWarn C(nullptr);C.Begin(A.Save());
 Check(A.Count()==3&&S47J::Write(A.Save())==S47J::Write(C.Save())&&S47J::Int(C.Save(),TEXT("count"))==1,TEXT("the night's count survives Continue"));
 return OK;
}
