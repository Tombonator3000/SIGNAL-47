#include "S47Happenings.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47Cryptid.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Glimpses.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Rhythm.h"
#include "S47Seen.h"
#include "S47ShadowMan.h"
#include "S47Rumble.h"
#include "S47Sneak.h"
#include "S47Taken.h"
#include "S47TownRemodel.h"
#include "S47Walker.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47Web.h"
#include "S47World.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47ShadowMan,Log,All);

// SCEN-SHADOWMAN-20261121 (S47ShadowMan.h): scenario I in the world. What FS47ShadowMan says is drawn with what the game has: the Plaza's own
// contract (the hall, in S47TownRemodel's frame), the town module's hooks (the projector run by itself, the flicker, the blackout), the
// `shade` body (Tom's Tripo figure, as the horizon figure and the beam figure use it), the camera's one view (observed is the view cone with
// a clear line: the finder and zoom are the same view), the lamp, the night's danger count and FS47Taken (the Shade taker, asked through its
// gate). The records go the way the cairn man's do.
namespace S47Hap
{
 FString ClockText(double Clock);
 double HourOf(double Clock);
}
namespace S47ShadowManPlayLocal
{
 const TCHAR* const Body=TEXT("shade");
 const TCHAR* const Building=TEXT("cinema");
 const TCHAR* const LoopKey=TEXT("shadowProjector");
 FString Key(const TCHAR* What,int32 Night){return FString::Printf(TEXT("shadow_%s_d%d"),What,Night);}
}

bool FS47Happenings::ShadowRoot(FVector& OutRoot) const
{
 S47TownRemodel::FAccessRoom R;
 if(!S47TownRemodel::AccessRoom(S47ShadowManPlayLocal::Building,R))return false;
 OutRoot=R.Root;return true;
}
FVector FS47Happenings::ShadowWorld(const FVector& Root,const FVector2D& Local) const
{
 // The contract's frame B: world = root + (bx, bz, -by); the hall's floor is the contract's 0.
 double Y=Root.Y;
 S47TownRemodel::FloorAt(Root.X+Local.X,Root.Z-Local.Y,Root.Y,Y);
 return FVector(Root.X+Local.X,Y,Root.Z-Local.Y);
}
bool FS47Happenings::ShadowFigure(FVector& Out) const
{
 FVector Root;
 if(!SMan.Up()||!ShadowRoot(Root))return false;
 Out=ShadowWorld(Root,SMan.Pos());return true;
}

void FS47Happenings::StepShadowMan(double Dt)
{
 using namespace S47ShadowManPlayLocal;
 auto* F=M->Freeform.Get();
 if(!F||!M->World||!M->Web||!M->Player)return;
 const double Clock=F->Clock(),H=HourOfNight(Clock);
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const bool bLive=bShadowTest||(F->RulesLive()&&!F->InTutorial());
 // The projectionist's word, said once on his nights in the evening before (the CB's stranger or Dale's walkie, whoever is heard).
 if(bLive&&FS47ShadowMan::Enabled()&&ShadowTipNight!=Night&&FS47ShadowMan::HisNight(F->Seed(),Night)&&H>=21.5&&H<25.&&Now.Id.IsEmpty()&&!bShadowTest)
 {
  ShadowTipNight=Night;
  Tip({FS47ShadowMan::TipLine()},TEXT("man"),FS47ShadowMan::TipJournal());
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man: the projectionist's word, night %d"),Night);
 }
 FS47ShadowMan::FIn In;In.Seed=F->Seed();In.Night=Night;In.Hour=H;In.bForced=bShadowTest;In.bLive=bLive;
 FVector Root=FVector::ZeroVector;
 const bool bStands=ShadowRoot(Root);
 const bool bTown=M->Web->Area()==TEXT("diner")&&!Driving();
 In.bPlace=bStands&&bTown;
 FVector2D Local(1e9,1e9);
 if(In.bPlace){Local=FVector2D(M->Player->Pos.X-Root.X,Root.Z-M->Player->Pos.Z);In.Player=Local;In.PlaceM=Local.Size();}
 In.bInHall=In.bPlace&&FS47ShadowMan::InHall(Local);
 // At the hall's back door: in the foyer's end, within three and a half metres of it, in the doorway's line.
 In.bNearHall=In.bInHall||(In.bPlace&&Local.X>FS47ShadowMan::HallBackX&&Local.X<-6.2&&FMath::Abs(Local.Y)<3.5);
 In.bGroundFree=Now.Id.IsEmpty()&&!FS47WeekCase::HoldsFarm(M)&&!FS47WeekCasePost::HoldsPlace(M)&&!(F->Taken&&F->Taken->Busy());
 // The night's danger count: the chase and the lost time are the night's dangerous meeting, and the week may allow two.
 {
  int32 Limit=1;
  // (with the shift's day and the assessment's, as FS47Rhythm::ReadNow has them: the Director's FillRhythm sets neither)
  if(F->Director&&M->Rhythm){const FS47RhythmData& Rd=M->Rhythm->Data();Limit=Rd.DangerLimit(F->Day(),Rd.AssessNow());}
  const int32 Tonight=F->Director?F->Director->DangerTonight():0;
  In.bDangerOk=Limit<0||Tonight<Limit;
 }
 // SNEAK-PLAZA-20261201 (s47.scen.Sneak and s47.scen.SneakPlaza): how low the player is and whether the lamp shows them; FS47ShadowMan
 // measures the creep itself. In the cab nothing is low (the place is not his then anyway).
 In.bSneakRule=S47Sneak::ScenOn()&&FS47ShadowMan::SneakOn();
 In.bHideRule=In.bSneakRule&&S47Sneak::StagedOn(); // SNEAK-STAGED-20261202: hiding among the rows in the chase counts
 if(In.bPlace)
 {
  In.Lowness=M->Player->Sneak();
  const FS47Flashlight* Held=M->Night?M->Night->Flashlight.Get():nullptr;
  In.bLampOn=Held&&Held->bOn&&!Held->Dead();
 }
 FVector FigAt=FVector::ZeroVector;
 bool bFig=SMan.Up()&&ShadowFigure(FigAt);
 FS47Cam Cam;bool bCam=false;
 if(M->Night){Cam=M->Night->GlimpseIn(true).Cam;bCam=true;}
 if(bFig&&bCam)
 {
  // Observed: in the view (its edge too: 75 degrees is more than the view reaches, the screen's edge is the limit), a clear line to him.
  In.bObserved=SeenLit(FigAt+FVector(0,1.5,0),40,75,LitOwn,Body);
  // The lamp on him: lit, near, held within LightDeg of the view's middle, and seen (a clear line).
  const FS47Flashlight* Lamp=M->Night->Flashlight.Get();
  if(Lamp&&Lamp->bOn&&!Lamp->Dead()&&In.bObserved)
  {
   const FVector To=FigAt+FVector(0,1.2,0)-Cam.Pos;
   const double Off=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Cam.Forward.GetSafeNormal(),To.GetSafeNormal()),-1.,1.)));
   In.bLit=To.Size()<=FS47ShadowMan::LightM&&Off<=FS47ShadowMan::LightDeg;
  }
 }
 // The taking is asked only when it is wanted: the time is about to go (the gate logs each refusal).
 if(SMan.Up()&&SMan.WatchedFor()>=FS47ShadowMan::WatchSeconds-.6&&F->Taken)In.bTakeOk=F->Taken->Gate(false);
 const FS47ShadowMan::EPhase Was=SMan.Phase();
 const FS47ShadowMan::FOut O=SMan.Step(Dt,In);
 if(SMan.Phase()!=Was)
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man phase %s -> %s, night %d %s, the player %.0f m from the Plaza%s"),FS47ShadowMan::PhaseName(Was),FS47ShadowMan::PhaseName(SMan.Phase()),Night,*S47Hap::ClockText(Clock),In.PlaceM,
   In.bPlace?TEXT(""):TEXT(" (not in the town)"));
 bFig=SMan.Up()&&ShadowFigure(FigAt); // (where he stands after this step: a step, the chase, the appearing)
 // CRYPTID-QUIET-20261203 (S47Cryptid): from the projector's first run to his going, the quiet round the Plaza, and the crew keeps off it
 {
  const FS47ShadowMan::EPhase CqPh=SMan.Phase();
  if(bStands&&In.bPlace&&CqPh!=FS47ShadowMan::EPhase::Off&&CqPh!=FS47ShadowMan::EPhase::Waiting&&CqPh!=FS47ShadowMan::EPhase::Done)
   S47Cryptid::Hold(TEXT("shadow_man"),bFig?FigAt:ShadowWorld(Root,FVector2D(FS47ShadowMan::ScreenX+2.,0.)),bFig?uint8(S47Cryptid::FBody|S47Cryptid::FYield):uint8(S47Cryptid::FYield));
  // (s47.cryptid.Arc) night 29: the Plaza is the refuge from one in the morning, before he stands in it at three
  else if(bStands&&In.bPlace&&In.PlaceM<FS47ShadowMan::OmenM&&S47Cryptid::ShadowStandOnly(Night)&&FS47ShadowMan::HourOpen(H))
   S47Cryptid::Hold(TEXT("plaza_refuge"),ShadowWorld(Root,FVector2D(FS47ShadowMan::ScreenX+2.,0.)),uint8(S47Cryptid::FYield));
 }
 US47Audio* A=M->Audio?M->Audio.Get():nullptr;
 const FString Clk=S47Hap::ClockText(Clock);
 // ---- 1 the forewarning ----
 if(O.bProjector!=bShadowProj)
 {
  bShadowProj=O.bProjector;
  S47TownRemodel::SetShowForced(Building,O.bProjector);
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man: the projector %s by itself%s"),O.bProjector?TEXT("starts"):TEXT("stops"),bStands?TEXT(""):TEXT(" (no Plaza standing in this world: nothing to run)"));
 }
 if(A&&bStands)
 {
  if(O.bProjector&&!bShadowLoop)
  {
   FS47Sound S;S.At=ShadowWorld(Root,FVector2D(-9.2,-1.5))+FVector(0,4.2,0);S.Gain=.5f;S.Lp=3000;S.bLoop=true;
   A->LoopSfx(LoopKey,Synth(TEXT("projector")),S);bShadowLoop=true;
  }
  else if(!O.bProjector&&bShadowLoop){A->Stop(LoopKey,.5f);bShadowLoop=false;}
 }
 if(O.bMarquee)
 {
  S47TownRemodel::SetGroupFlicker(Building,TEXT("sign"),TEXT("neon"),4.5);
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man: the marquee's tubes stutter (night %d %s)"),Night,*Clk);
 }
 if(O.Creak>=0&&A)
 {
  // A row of seats, one after the other, as if somebody walked along it.
  FS47Sound S;S.At=ShadowWorld(Root,FS47ShadowMan::CreakAt(O.Creak))+FVector(0,.5,0);S.Gain=.55f;S.Rate=1.35f+.1f*float(O.Creak%3);S.Lp=2600;
  A->Sfx(O.Creak%2?TEXT("doorCreak1"):TEXT("doorCreak0"),S);
 }
 // ---- 2 the figure ----
 if(O.bAppear)
 {
  S47TownRemodel::SetGroupFlicker(Building,TEXT("show"),TEXT("dying"),1.1); // the beam goes out and comes back, and he is there
  const bool bBody=Prop(Body)!=nullptr;
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man stands at %.1f %.1f (local), %.1f m from the player (step %d)%s"),SMan.Pos().X,SMan.Pos().Y,(SMan.Pos()-In.Player).Size(),SMan.StepNow(),
   bBody?TEXT(""):TEXT(": no body for him in this build, nothing is drawn"));
 }
 if(FProp* P=FindProp(Body))
 {
  if(SMan.Up()&&bFig)
  {
   // SNEAK-PLAZA-20261201: his head the way FS47ShadowMan has it (on the player, low and dark not turning after them, coming round at a
   // finite pace); local (x, y) is world (x, -z). The rule off: on the player, as before.
   const FVector To=PlayerAt()-FigAt;const FVector2D Face=SMan.Facing();
   const double Yaw=In.bSneakRule&&SMan.FacingSet()?FMath::Atan2(Face.X,-Face.Y):FMath::Atan2(To.X,To.Z);
   PoseProp(*P,FigAt,Yaw);ShowProp(*P,true);
   bShadowShown=true;
  }
  else if(bShadowShown)
  {
   bShadowShown=false;
   if(!SMan.Up())ShowProp(*P,false);
  }
 }
 if(O.bSeenNow&&F)
 {
  F->RecordEvidence(Key(TEXT("man"),Night),FS47ShadowMan::SeenRecord(Clk));
  Deed(TEXT("You saw somebody standing in the Plaza's front row."));
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man seen at %.1f m (night %d %s)"),(SMan.Pos()-In.Player).Size(),Night,*Clk);
  M->RequestAutosave();
 }
 if(O.bStep)
 {
  const FString K=Key(TEXT("near"),Night);
  if(!F->HasFinding(K))F->RecordEvidence(K,FS47ShadowMan::NearRecord(Clk,SMan.StepNow()));
  else F->AppendFinding(K,FString::Printf(TEXT(" At %s, nearer."),*Clk));
  // Heard, never seen: a seat gives where he is now.
  if(A&&bStands){FS47Sound S;S.At=FigAt+FVector(0,.6,0);S.Gain=.4f;S.Rate=1.1f;S.Lp=2400;A->Sfx(TEXT("doorCreak0"),S);}
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man: one row nearer (step %d), %.1f m from the player"),SMan.StepNow(),(SMan.Pos()-In.Player).Size());
 }
 if(O.bHush&&bFig)
 {
  // SNEAK-PLAZA-20261201: low and dark, he has not found the player where a standing one would have been found: he holds, a breath
  // drawn at his own place in the front rows, his head not turned after them.
  if(A){FS47Sound S;S.At=FigAt+FVector(0,1.5,0);S.Gain=.35f;S.Rate=.6f;S.Lp=1400;A->Sfx(Synth(TEXT("whisper")),S);}
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man: held, the player low and dark (seen share %.2f, lowness %.2f), %.1f m"),SMan.SeenShare(),In.Lowness,(SMan.Pos()-In.Player).Size());
 }
 // ---- 3 the choices ----
 if(O.bRagged&&bStands)
 {
  S47TownRemodel::SetGroupFlicker(Building,TEXT("show"),TEXT("tube"),6.);
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man: the beam goes ragged (watched for %.1f s)"),SMan.WatchedFor());
 }
 if(O.bBreath&&A&&bCam)
 {
  // A breath that is not yours, close behind.
  FS47Sound S;S.At=PlayerAt()-Cam.Forward.GetSafeNormal()*.9+FVector(0,1.4,0);S.Gain=.8f;S.Rate=.72f;S.Lp=1800;
  A->Sfx(Synth(TEXT("whisper")),S);
 }
 if(O.bChase)
 {
  if(F->Director)F->Director->NoteDanger(); // the night's dangerous meeting
  if(F->Attention)F->Attention->Add(2.,TEXT("shadow man chase"));
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man: the chase, counted as tonight's dangerous meeting (%d tonight)"),F->Director?F->Director->DangerTonight():0);
 }
 if(O.bBack)
 {
  F->RecordEvidence(Key(TEXT("light"),Night),FS47ShadowMan::LightRecord(Clk));
  Deed(TEXT("You put the lamp on the Plaza's front row."));
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man: the lamp on him, he steps back into the dark (night %d %s)"),Night,*Clk);
  M->RequestAutosave();
 }
 // SNEAK-STAGED-20261202: hidden in the chase, felt: each second he is near and has not found the player a heartbeat; lost, a thought
 static double ShadowBeat=0; // (the heartbeat's wait; one Plaza, one game: kept here, not saved)
 if(SMan.Phase()==FS47ShadowMan::EPhase::Chase&&In.bHideRule&&SMan.SeenShare()<1.&&In.bInHall)
 {
  ShadowBeat-=Dt;
  const double Near=(SMan.Pos()-In.Player).Size();
  if(ShadowBeat<=0&&Near<7.){ShadowBeat=FMath::Lerp(.55,1.2,FMath::Clamp(Near/7.,0.,1.));S47Rumble::Pulse(M,float(FMath::Lerp(.75,.3,FMath::Clamp(Near/7.,0.,1.))),.4f,S47Rumble::Heartbeat);}
 }
 else ShadowBeat=0;
 if(O.bLostTrack)
 {
  S47Felt::DangerThought(M,TEXT("He stopped where I was. He can't see me down here."));
  S47Rumble::Pulse(M,.35f,.7f,S47Rumble::Low);
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man: lost the player hidden low and dark among the rows, %.1f m off; he steps back into the dark"),(SMan.Pos()-In.Player).Size());
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: scen I seen late (low, dark): lost in the chase (s47.scen.SneakStaged)")); // SNEAK-REST-20261204: the shared line for N-14's test
 }
 if(O.bCaught)
 {
  if(bStands)S47TownRemodel::Blackout(Building,9.);
  if(A&&bCam){FS47Sound S;S.At=PlayerAt()-Cam.Forward.GetSafeNormal()*.7+FVector(0,1.4,0);S.Gain=.9f;S.Rate=.65f;S.Lp=1600;A->Sfx(Synth(TEXT("whisper")),S);}
  if(F->Attention)F->Attention->Add(1.,TEXT("shadow man caught up"));
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man: caught up, the lights go for nine seconds"));
 }
 if(O.bTake)
 {
  F->RecordEvidence(Key(TEXT("lost"),Night),FS47ShadowMan::LostRecord(Clk));
  if(bStands)S47TownRemodel::Blackout(Building,2.);
  const int32 DangerBefore=F->Director?F->Director->DangerTonight():0;
  const bool bTook=F->Taken&&F->Taken->TakeNow(ES47Taker::Shade,TEXT("The Plaza, the auditorium"),false);
  if(bTook&&F->Director&&F->Director->DangerTonight()==DangerBefore)F->Director->NoteDanger(); // (TakeNow counts it through the rhythm; if that did not, it is counted here)
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man: the time goes (%s) at night %d %s"),bTook?TEXT("FS47Taken::TakeNow(Shade)"):TEXT("the taking was refused: nothing taken"),Night,*Clk);
  M->RequestAutosave();
 }
 if(O.Gone!=FS47ShadowMan::EGone::None)
 {
  UE_LOG(LogS47ShadowMan,Display,TEXT("S47: shadow man gone (%s), night %d %s"),FS47ShadowMan::GoneName(O.Gone),Night,*Clk);
  if(O.Gone==FS47ShadowMan::EGone::Hidden)
  {
   F->RecordEvidence(Key(TEXT("chase"),Night),FS47ShadowMan::HiddenRecord(Clk));
   Deed(TEXT("You hid between the Plaza's seats until it gave up."));
   M->RequestAutosave();
  }
  if(O.Gone==FS47ShadowMan::EGone::Escaped||O.Gone==FS47ShadowMan::EGone::Caught)
  {
   F->RecordEvidence(Key(TEXT("chase"),Night),FS47ShadowMan::ChaseRecord(Clk,O.Gone==FS47ShadowMan::EGone::Caught));
   Deed(TEXT("You ran from the Plaza's front row."));
   M->RequestAutosave();
  }
  // Out of the world with the projector: he is gone, the house is empty again, and it is quiet.
  if(bStands&&O.Gone!=FS47ShadowMan::EGone::Ground&&O.Gone!=FS47ShadowMan::EGone::Left)S47TownRemodel::SetGroupFlicker(Building,TEXT("show"),TEXT("dying"),1.4);
 }
}
