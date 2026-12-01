#include "S47ScriptPlayer.h"
#include "SS47ScriptEditor.h"
#include "S47Audio.h"
#include "S47DevEvents.h"
#include "S47DirectorCam.h"
#include "S47Docs.h"
#include "S47EventPlaces.h"
#include "S47EventScript.h"
#include "S47FarmWorld.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47HighwayUfo.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Omen.h"
#include "S47OpenLand.h"
#include "S47PaleBody.h"
#include "S47Radio.h"
#include "S47Shot.h"
#include "S47ScriptVolumeDev.h"
#include "S47Sky.h"
#include "S47SkyVisitors.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47TripoCreature.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Weather.h"
#include "S47Web.h"
#include "S47World.h"
#include "CoreGlobals.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Script,Log,All);

// DIRECTOR-TOOL-20261109: the scripted events' player (S47ScriptPlayer.h).

struct FS47ScriptPlayer::FBodies
{
 // pale, tall, crab (S47Script::Bodies), each built once on the root and hidden when not in use.
 FS47PaleBody Body[3];
 bool bInUse[3]={false,false,false};
};

namespace S47ScriptPlayerLocal
{
 TMap<const US47Main*,FS47ScriptPlayer*>& Registry(){static TMap<const US47Main*,FS47ScriptPlayer*> R;return R;}
 constexpr double CheckEvery=2.,LookDegrees=14.,SeenSeconds=.3,SafetySeconds=180.;
 // DIRECTOR-MODE-01 (slice 3): how often a volume trigger is asked (FS47ScriptTrigger::HasVolume), only while one is switched on.
 constexpr double VolumeEvery=.25;
 FString Clean(const FString& Path){FString P=Path;FPaths::NormalizeDirectoryName(P);FPaths::CollapseRelativeDirectories(P);return P;}
 ES47SkyForm FormOf(const FString& Name)
 {
  if(Name==TEXT("line"))return ES47SkyForm::Line;
  if(Name==TEXT("triangle"))return ES47SkyForm::Triangle;
  if(Name==TEXT("circle"))return ES47SkyForm::Circle;
  if(Name==TEXT("scatter"))return ES47SkyForm::Scatter;
  return ES47SkyForm::V;
 }
 // DIRECTOR-MODE-01, step 5 (S47ScriptPlayer.h: PreviewFrom, SetPaused, Back).
 TAutoConsoleVariable<int32> CvTransport(TEXT("s47.director.Transport"),1,
  TEXT("Director previews (developer runs): 1 plays a preview from a moment of its timeline (the script editor's playhead, a picked step, PREVIEW FROM HERE) with what is under way there joined part way, and while one plays 4 pauses it (the night waits with it), [ takes it back 5 s and Backspace back to where it was played from; 0 as before step 5: from the top, or from a shot's written At with what comes before it left out, and nothing to pause."));
 // The transport's held line on the screen (paused) is there while this stands where it was when the line went up.
 int32& LineGen(){static int32 G=0;return G;}
 FString SecsText(double V){FString S=FString::SanitizeFloat(FMath::RoundToDouble(V*10)/10);if(S.EndsWith(TEXT(".0")))S.LeftChopInline(2);return S;}
}

FS47ScriptPlayer::FS47ScriptPlayer(US47Main* Main):M(Main),Bodies(MakeUnique<FBodies>())
{
 S47ScriptPlayerLocal::Registry().Add(Main,this);
 Beats=MakeUnique<FS47EventBeats>(Main); // D46-20261110
}

FS47ScriptPlayer::~FS47ScriptPlayer()
{
 S47DirectorCam::Leave(M); // DIRECTOR-MODE-01: the camera given back and the holds let go with the session
 auto& R=S47ScriptPlayerLocal::Registry();
 if(R.FindRef(M)==this)R.Remove(M);
}

FS47ScriptPlayer* FS47ScriptPlayer::Of(const US47Main* InM){return InM?S47ScriptPlayerLocal::Registry().FindRef(InM):nullptr;}
bool FS47ScriptPlayer::Busy(const US47Main* InM){const FS47ScriptPlayer* P=Of(InM);return P&&P->Running();}
TSet<FString>& FS47ScriptPlayer::Holders(){static TSet<FString> H;return H;}
void FS47ScriptPlayer::Hold(const FString& Who,bool bOn){if(bOn)Holders().Add(Who);else Holders().Remove(Who);}

bool FS47ScriptPlayer::DevAllowed(const US47Main* InM)
{
#if UE_BUILD_SHIPPING
 return false;
#else
 return (InM&&InM->Flow&&InM->Flow->bDevRun)||FParse::Param(FCommandLine::Get(),TEXT("S47Director"));
#endif
}

TArray<FString> FS47ScriptPlayer::ReadDirs()
{
 TArray<FString> Dirs={FPaths::ProjectContentDir()/TEXT("Director/scripted"),FPaths::ProjectSavedDir()/TEXT("Director/scripted")};
 FString Own;
 if(FParse::Value(FCommandLine::Get(),TEXT("S47ScriptDir="),Own)&&!Own.IsEmpty())Dirs.Add(Own);
 for(FString& D:Dirs)D=S47ScriptPlayerLocal::Clean(D);
 TArray<FString> Out;for(const FString& D:Dirs)Out.AddUnique(D);
 return Out;
}

FString FS47ScriptPlayer::WriteDir()
{
 FString Own;
 if(FParse::Value(FCommandLine::Get(),TEXT("S47ScriptDir="),Own)&&!Own.IsEmpty())return S47ScriptPlayerLocal::Clean(Own);
 // A packaged game's Content is in its pak: what is written there would never be read over it.
 return S47ScriptPlayerLocal::Clean(GIsEditor?FPaths::ProjectContentDir()/TEXT("Director/scripted"):FPaths::ProjectSavedDir()/TEXT("Director/scripted"));
}

FS47FreeformSession* FS47ScriptPlayer::Session() const{return M&&M->IsFreeform()&&M->Freeform&&M->Freeform->Active()?M->Freeform.Get():nullptr;}

void FS47ScriptPlayer::Begin(const S47J::FObj& Saved)
{
 StopRun();
 if(Beats)Beats->Stop();
 S47EventScript::Reload(); // D46-20261110: the event scripts, read again with each session
 Memory.Load(S47J::Obj(Saved,TEXT("played")));
 Reload();
 CheckIn=4;
 Watch.Reset();SincePoll=0; // DIRECTOR-MODE-01: the volume watches start fresh
 AddDevLines();
}

void FS47ScriptPlayer::Stop()
{
 S47DirectorCam::Leave(M); // DIRECTOR-MODE-01
 StopRun();
 if(Beats)Beats->Stop();
 if(Bodies)for(int32 K=0;K<3;++K)if(Bodies->Body[K].bBuilt)Bodies->Body[K].Apply(false,FVector::ZeroVector,0,0,0,0,0,FS47PaleBody::EPose::Walk);
}

S47J::FObj FS47ScriptPlayer::Save() const
{
 const S47J::FObj O=S47J::New();
 if(Memory.Count.Num())S47J::Set(O,TEXT("played"),Memory.Save());
 return O;
}

void FS47ScriptPlayer::Reload()
{
 TMap<FString,FS47Script> ById;
 Bad.Reset();
 for(const FString& Dir:ReadDirs())
 {
  TArray<FString> Files;
  IFileManager::Get().FindFiles(Files,*(Dir/TEXT("*.json")),true,false);
  Files.Sort();
  for(const FString& Name:Files)
  {
   const FString Path=Dir/Name;
   FString Text,Why;FS47Script S;
   if(!FFileHelper::LoadFileToString(Text,*Path)){Bad.Add(Path,TEXT("could not be read"));continue;}
   if(!S47Script::Read(Text,S,Why)){Bad.Add(Path,Why);UE_LOG(LogS47Script,Warning,TEXT("S47: script %s refused: %s"),*Path,*Why);continue;}
   S.File=Path;
   const TArray<FString> Errors=S47Script::Lint(S);
   if(Errors.Num()){Bad.Add(S.Id,Errors[0]);UE_LOG(LogS47Script,Warning,TEXT("S47: script %s will not play: %s"),*S.Id,*Errors[0]);}
   else Bad.Remove(S.Id);
   ById.Add(S.Id,S);
  }
 }
 Scripts.Reset();
 for(auto& P:ById)Scripts.Add(P.Value);
 Scripts.Sort([](const FS47Script& A,const FS47Script& B){return A.Id<B.Id;});
 int32 On=0;for(const FS47Script& S:Scripts)On+=S.bEnabled&&!Bad.Contains(S.Id);
 UE_LOG(LogS47Script,Display,TEXT("S47: scripts read: %d, %d switched on and clean, %d refused"),Scripts.Num(),On,Bad.Num());
}

const FS47Script* FS47ScriptPlayer::Find(const FString& Id) const
{
 return Scripts.FindByPredicate([&Id](const FS47Script& S){return S.Id==Id;});
}

bool FS47ScriptPlayer::Store(const FS47Script& S,FString& Why)
{
 const TArray<FString> Errors=S47Script::Lint(S);
 if(Errors.Num()){Why=Errors[0];return false;}
 const FString Dir=WriteDir();
 IFileManager::Get().MakeDirectory(*Dir,true);
 const FString Path=Dir/(S.Id+TEXT(".json"));
 if(!FFileHelper::SaveStringToFile(S47Script::Write(S)+TEXT("\n"),*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){Why=TEXT("could not write ")+Path;return false;}
 UE_LOG(LogS47Script,Display,TEXT("S47: script %s saved to %s"),*S.Id,*Path);
 Reload();
 Why=Path;
 return true;
}

void FS47ScriptPlayer::AddDevLines()
{
 // D46-20261110 (D46-11): the event scripts' lines are there in any Freeform night, not only a developer's run.
 if(Beats)Beats->AddDevLines();
 if(bLinesAdded||!M||!M->DevEvents||!DevAllowed(M))return;
 S47Shot::AddDevLine(M); // SHOT-BEAT-01: the F10 group "Director shot" (it looks for itself whether it is there)
 S47ScriptVolumeDev::AddDevLine(M); // DIRECTOR-MODE-01 (slice 3): the F10 group "Director volume", the same way
 S47DirectorCam::AddDevLine(M); // DIRECTOR-MODE-01: the F10 group "Director mode" (the same)
 static const TCHAR* const Group=TEXT("Director scripts");
 bLinesAdded=true;
 // The menu outlives a session: its lines are added once.
 if(M->DevEvents->Events().ContainsByPredicate([](const FS47DevEvents::FEvent& E){return E.Group==Group;}))return;
 US47Main* Main=M;
 M->DevEvents->AddFreeform(Group,TEXT("Script editor"),TEXT("make, try and save scripted events; points where you stand or look"),[Main]{S47ScriptEditor::Open(Main);});
 M->DevEvents->AddFreeform(Group,TEXT("Stop the playing script"),TEXT("everything it started goes"),[Main]
 {
  FS47ScriptPlayer* P=Of(Main);
  if(P)P->StopRun(TEXT("F10"));
  if(Main->UI)Main->UI->Toast(P?TEXT("Developer event: the script is stopped."):TEXT("Developer event: no script player here."),3);
 });
 M->DevEvents->AddFreeform(Group,TEXT("Read the scripts again"),TEXT("from Content/Director/scripted and your own folder"),[Main]
 {
  FS47ScriptPlayer* P=Of(Main);
  if(P)P->Reload();
  if(Main->UI)Main->UI->Toast(P?FString::Printf(TEXT("Developer event: %d scripts read, %d refused."),P->Library().Num(),P->Refused().Num()):FString(TEXT("Developer event: no script player here.")),4);
 });
}

bool FS47ScriptPlayer::BigEvent(const US47Main* InM,FString& Why)
{
 Why.Reset();
 if(!InM)return false;
 if(Holders().Num()){Why=TEXT("held by ")+FString::Join(Holders().Array(),TEXT(", "));return true;}
 if(InM->HighwayUfo&&InM->HighwayUfo->Busy()){Why=TEXT("the light over the highway");return true;}
 const FS47FreeformSession* F=InM->Freeform.Get();
 if(!F)return false;
 if(F->Director&&F->Director->Busy()){Why=TEXT("the Director's event ")+F->Director->ActiveEvent();return true;}
 if(F->Taken&&F->Taken->Busy()){Why=TEXT("being taken");return true;}
 if(F->Happenings&&!F->Happenings->Ground().IsEmpty()){Why=TEXT("the night's ")+F->Happenings->Ground();return true;}
 return false;
}

FS47ScriptNow FS47ScriptPlayer::Now() const
{
 FS47ScriptNow N;
 FS47FreeformSession* F=Session();
 if(!F)return N;
 N.Clock=F->Clock();N.Day=F->Day();N.Night=FS47FreeformSession::NightOf(N.Clock);
 FS47ScriptPoint Here;
 if(HereRoad(Here)){N.bHasRoad=true;N.Road=Here.Road();}
 // DIRECTOR-MODE-01 (slice 3): the feet's height over the ground there, as a point's Up (WorldOf) reads it.
 if(N.bHasRoad&&M->Player)N.FloorUp=M->Player->FloorY-S47FarmWorld::FloorRoad(Here.X,Here.Z);
 if(M->Player&&M->World)N.bIndoors=IndoorsOf(M->World->Indoors(M->Player->Pos),M->Space,M->World->bDriving,M->World->Area); // CALMGATE-20261117
 N.bInTruck=M->World&&M->World->bDriving;
 N.Room=RoomOf(M); // DIRECTOR-MODE-01, step 3: only a script whose shots are in a room reads it
 N.bAwayOutdoors=F->AwayOutdoorsNow(); // DARK-OUT-20261117
 // The weather and the moon as the world shows them now (SkyNow): the calendar day's, not the shift day's.
 SkyNow(F->Seed(),N.Clock,N.Day,F->DateOfDay(CalendarDayOf(N.Clock)),N);
 N.HasFinding=[F](const FString& Id)
 {
  if(!Id.EndsWith(TEXT("*")))return F->HasFinding(Id);
  const FString Head=Id.LeftChop(1);
  for(const FString& K:F->FindingIdsFrom(0))if(K.StartsWith(Head))return true;
  return false;
 };
 N.CaseState=[F](int32 Line)->int32
 {
  const FS47FreeformCases::FCase* C=F->CaseFile().Get(Line);
  return !C?0:C->bConcluded?2:C->bOpen?1:0;
 };
 N.PlaceAt=[F](const FString& Id,FVector2D& At,double& R)
 {
  const FS47EventPlace* P=F->EventPlaces?F->EventPlaces->Find(Id):nullptr;
  if(!P)return false;
  At=FVector2D(P->X,P->Z);R=P->Radius;return true;
 };
 N.bBigEvent=BigEvent(M,N.BigWhy);
 // TRIGGERS-20261201 (slice 5, s47.tension.Triggers): the lamp, the truck's engine, how long the player has stood still, the doors
 N.bTriggers=S47Tension::TriggersOn();
 N.bLampOn=M->Night&&M->Night->Flashlight.IsValid()&&M->Night->Flashlight->bHave&&M->Night->Flashlight->bOn;
 N.bEngineOn=M->World&&M->World->EngineOn();
 N.StillFor=Still.For;
 N.DoorShut=[Main=M](const FString& Door){const AS47Web* W=Main?Main->Web.Get():nullptr;return W&&W->IsDoor(Door)&&!W->IsDoorOpen(Door);};
 // DIRECTOR-MODE-01: story_flag and no_story_flag read the Story night's director; with Story gone (G2-20261119) no story flag is set.
 return N;
}

FS47ScriptNow FS47ScriptPlayer::NowFor(const FS47Script& S,const FS47ScriptNow& Base) const
{
 const FS47ScriptTrigger& T=S.Trigger;
 if(!T.Watches())return Base; // TRIGGERS-20261201: a looked_away is watched too
 FS47ScriptNow N=Base;
 if(const FVolumeWatch* W=Watch.Find(S.Id)){N.Held=W->Held;N.bWasInside=W->bWasInside;N.LookAway=W->Gaze;}
 // The look test: the volume's middle (half way up its height band) within its Degrees of the middle of the view. Not through walls:
 // what stands in between is not asked.
 if(T.Mode==ES47ScriptMode::Look&&T.Point.bSet&&N.bHasRoad)
 {
  FS47ScriptPoint Mid=T.Point;
  if(T.Height>0)Mid.Up+=T.Height*.5;
  N.bLooking=LookingAt(WorldOf(Mid),T.Degrees);
 }
 return N;
}

FS47ScriptNow FS47ScriptPlayer::Watched(const FS47Script& S,const FS47ScriptNow& Base,double Gap)
{
 // DIRECTOR-MODE-01 (slice 3): one ask of a volume trigger. Its test held at the last ask and holds now: it has held Gap longer;
 // otherwise it starts again from 0 (a test first seen holding has held 0 s). Inside now is kept for leave after the test is read.
 FS47ScriptNow N=NowFor(S,Base);
 FVolumeWatch& W=Watch.FindOrAdd(S.Id);
 const bool bHolds=S47Script::ModeHolds(S.Trigger,N);
 W.Held=bHolds&&W.bHolding?W.Held+FMath::Max(0.,Gap):0;
 W.bHolding=bHolds;
 N.Held=W.Held;
 W.bWasInside|=S47Script::InVolume(S.Trigger,N);
 // TRIGGERS-20261201: looked_away's look, stepped by the time since the last ask
 if(S.Trigger.LooksAway()){W.Gaze.Step(LooksAtFor(S,N),FMath::Max(0.,Gap));N.LookAway=W.Gaze;}
 return N;
}

bool FS47ScriptPlayer::LooksAtFor(const FS47Script& S,const FS47ScriptNow& Base) const
{
 // TRIGGERS-20261201: the thing looked_away watches: its Arg place's middle, or the trigger's own middle (its point, or its place's);
 // in view within LookDegrees of the middle of the view and within the trigger's LookRange (or its Radius, if that is larger). Not
 // through walls: what stands in between is not asked, as the look mode.
 if(!Base.bHasRoad)return false;
 const FS47ScriptTrigger& T=S.Trigger;
 FString PlaceId;
 for(const FS47ScriptCond& C:T.Conds)if(C.If==TEXT("looked_away")&&!C.Arg.IsEmpty()){PlaceId=C.Arg;break;}
 if(PlaceId.IsEmpty()&&!T.Point.bSet)PlaceId=T.Place;
 FS47ScriptPoint Mid;
 if(!PlaceId.IsEmpty())
 {
  FVector2D At;double R=0;
  if(!Base.PlaceAt||!Base.PlaceAt(PlaceId,At,R))return false;
  Mid.X=At.X;Mid.Z=At.Y;Mid.Up=1;Mid.bSet=true;
 }
 else
 {
  Mid=T.Point;
  if(T.Height>0)Mid.Up+=T.Height*.5;
 }
 if(FVector2D::Distance(Mid.Road(),Base.Road)>FMath::Max(T.LookRange,T.Radius))return false;
 return LookingAt(WorldOf(Mid),S47ScriptPlayerLocal::LookDegrees);
}

void FS47ScriptPlayer::SkyNow(int32 Seed,double Clock,int32 ShiftDay,const FDateTime& CalendarDate,FS47ScriptNow& N)
{
 // CRIT6-20261109: what FS47WeatherLive puts on the world (S47Weather::Now on the calendar day) and the cover the sky draws with it
 // (FS47Sky::CloudCoverAt and the day's CloudBias, as S47Weather::Day reckons its own); between midnight and eight the shift day is
 // still yesterday, whose morning cover is not tonight's.
 const int32 CalDay=CalendarDayOf(Clock);
 const double Sec=FMath::Fmod(FMath::Max(0.,Clock),86400.),H=Sec/3600.;
 const S47Weather::FNow W=S47Weather::Now(Seed,CalDay,Sec);
 const double Cover=FMath::Clamp(FS47Sky::CloudCoverAt(Sec)+W.CloudBias,0.,.9);
 N.Weather.Reset();
 N.Weather.Add(Cover>=.5?TEXT("cloudy"):TEXT("clear"));
 N.Weather.Add(W.Mph>=18?TEXT("windy"):TEXT("calm"));
 if(W.Dust>.1)N.Weather.Add(TEXT("dust"));
 if(W.Rain>0)N.Weather.Add(TEXT("shower"));
 // The storm is the evening's wind held into the night: the shift day's, which in the small hours is the evening before.
 if(S47Weather::Day(Seed,FMath::Max(1,ShiftDay)).NightStorm>.5f&&(H>=19||H<6))N.Weather.Add(TEXT("storm"));
 const S47Weather::FMoon Mo=S47Weather::Moon(CalendarDate,Sec);
 N.MoonLit=Mo.Lit;N.bMoonUp=Mo.El>0;
}

FString FS47ScriptPlayer::WhyNot(const FS47Script& S) const
{
 FString Why;
 if(!Session())return TEXT("not in Freeform");
 if(bRun)return TEXT("another script is playing");
 return S47Script::Ready(S,Now(),Memory,Why)?FString():Why;
}

bool FS47ScriptPlayer::HereRoad(FS47ScriptPoint& Out) const
{
 if(!M||!M->Player||!M->Web)return false;
 double X=0,Z=0;
 if(!S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,X,Z))return false;
 Out=FS47ScriptPoint();Out.X=X;Out.Z=Z;Out.bSet=true;
 return true;
}

FVector FS47ScriptPlayer::EyeNow() const
{
 return M&&M->Player?FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z):FVector::ZeroVector;
}

bool FS47ScriptPlayer::LookRoad(FS47ScriptPoint& Out) const
{
 if(!M||!M->Player||!M->Web||!M->Web->GetWorld())return false;
 const double Yaw=M->Player->Yaw,Pitch=M->Player->Pitch;
 const FVector Dir(-FMath::Sin(Yaw)*FMath::Cos(Pitch),FMath::Sin(Pitch),-FMath::Cos(Yaw)*FMath::Cos(Pitch));
 const FVector Eye=EyeNow();
 FVector Hit=Eye+Dir*400.;
 FHitResult R;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47ScriptLook),true);
 if(M->Web->GetWorld()->LineTraceSingleByChannel(R,S47Three::ToUE(Eye),S47Three::ToUE(Hit),ECC_Visibility,Q))Hit=S47Three::ToThree(R.ImpactPoint);
 else if(Dir.Y<-.02)Hit=Eye+Dir*FMath::Min(400.,M->Player->Eye/-Dir.Y); // no hit: where the view meets the ground's height
 double X=0,Z=0;
 if(!S47OpenLand::RoadOf(M->Web->Area(),Hit.X,Hit.Z,X,Z))return false;
 Out=FS47ScriptPoint();Out.X=X;Out.Z=Z;Out.bSet=true;
 // What is looked at above the ground (a roof, the sky's line) is kept as its height.
 Out.Up=FMath::Max(0.,FMath::RoundToDouble((Hit.Y-S47FarmWorld::FloorRoad(X,Z))*10)/10);
 return true;
}

bool FS47ScriptPlayer::RoadOfWorld(US47Main* InM,const FVector& Three,FS47ScriptPoint& Out)
{
 // DIRECTOR-MODE-01: WorldOf the other way round.
 if(!InM||!InM->Web)return false;
 double X=0,Z=0;
 if(!S47OpenLand::RoadOf(InM->Web->Area(),Three.X,Three.Z,X,Z))return false;
 Out=FS47ScriptPoint();Out.X=X;Out.Z=Z;Out.bSet=true;
 Out.Up=Three.Y-S47FarmWorld::FloorRoad(X,Z);
 return true;
}

bool FS47ScriptPlayer::RayRoad(US47Main* InM,const FVector& Eye,double Yaw,double Pitch,FS47ScriptPoint& Out)
{
 // DIRECTOR-MODE-01: LookRoad's trace, from an eye that need not be the player's.
 if(!InM||!InM->Web||!InM->Web->GetWorld())return false;
 const FVector Dir(-FMath::Sin(Yaw)*FMath::Cos(Pitch),FMath::Sin(Pitch),-FMath::Cos(Yaw)*FMath::Cos(Pitch));
 FVector Hit=FVector::ZeroVector;
 FHitResult R;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47ScriptRay),true);
 if(InM->Web->GetWorld()->LineTraceSingleByChannel(R,S47Three::ToUE(Eye),S47Three::ToUE(Eye+Dir*400.),ECC_Visibility,Q))Hit=S47Three::ToThree(R.ImpactPoint);
 else
 {
  // no hit: where the view meets the ground's height under the eye, looking down
  FS47ScriptPoint Under;
  if(!(Dir.Y<-.02)||!RoadOfWorld(InM,Eye,Under)||!(Under.Up>0))return false;
  Hit=Eye+Dir*FMath::Min(400.,Under.Up/-Dir.Y);
 }
 FS47ScriptPoint P;
 if(!RoadOfWorld(InM,Hit,P))return false;
 P.Up=FMath::Max(0.,FMath::RoundToDouble(P.Up*10)/10);
 Out=P;
 return true;
}

FVector FS47ScriptPlayer::WorldOfRoad(US47Main* InM,const FS47ScriptPoint& P)
{
 // DIRECTOR-MODE-01: as WorldOf.
 if(!InM||!InM->Web)return FVector::ZeroVector;
 FVector At=S47OpenLand::FromRoad(InM->Web->Area(),P.X,P.Z);
 At.Y=S47FarmWorld::FloorRoad(P.X,P.Z)+P.Up;
 return At;
}

// ---- DIRECTOR-MODE-01, step 3: where one stands and looks, as a shot keeps it ----

FString FS47ScriptPlayer::RoomOf(const US47Main* InM)
{
 if(!InM||!InM->Web)return FString();
 // the world's own area (US47World::Area, as IndoorsOf reads it): read, not copied; a copy only when it is a room of its own
 if(InM->World){for(const FString& R:S47Script::Rooms())if(InM->World->Area==R)return R;return FString();}
 const FString Area=InM->Web->Area();
 return S47Script::Rooms().Contains(Area)?Area:FString();
}

bool FS47ScriptPlayer::PointOfWorld(US47Main* InM,const FVector& Three,FS47ScriptPoint& Out,FString& OutRoom)
{
 OutRoom=RoomOf(InM);
 if(!OutRoom.IsEmpty())
 {
  // a room of its own: its own scene metres, its floor at 0 (Config/Props/room6.json stands the bed there)
  Out=FS47ScriptPoint();Out.X=Three.X;Out.Z=Three.Z;Out.Up=Three.Y;Out.bSet=FMath::IsFinite(Three.X)&&FMath::IsFinite(Three.Y)&&FMath::IsFinite(Three.Z);
  return Out.bSet;
 }
 // on the land: as RoadOfWorld, Up as it is (WorldOfRoad gives the same scene point back)
 return RoadOfWorld(InM,Three,Out);
}

bool FS47ScriptPlayer::WorldOfPoint(US47Main* InM,const FS47ScriptPoint& P,const FString& Room,FVector& Out)
{
 if(!InM||!InM->Web||!P.bSet)return false;
 if(RoomOf(InM)!=Room)return false;
 if(!Room.IsEmpty()){Out=FVector(P.X,P.Up,P.Z);return true;}
 // on the land only where the area is one of its legs (S47OpenLand::RoadOf knows it)
 double X=0,Z=0;
 if(!S47OpenLand::RoadOf(InM->Web->Area(),0,0,X,Z))return false;
 Out=WorldOfRoad(InM,P);
 return true;
}

bool FS47ScriptPlayer::RayHit(US47Main* InM,const FVector& Eye,double Yaw,double Pitch,FVector& Hit)
{
 if(!InM||!InM->Web||!InM->Web->GetWorld())return false;
 const FVector Dir(-FMath::Sin(Yaw)*FMath::Cos(Pitch),FMath::Sin(Pitch),-FMath::Cos(Yaw)*FMath::Cos(Pitch));
 FHitResult R;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47ScriptStand),true);
 if(InM->Player)Q.AddIgnoredActor(InM->Player.Get());
 if(!InM->Web->GetWorld()->LineTraceSingleByChannel(R,S47Three::ToUE(Eye),S47Three::ToUE(Eye+Dir*400.),ECC_Visibility,Q))return false;
 Hit=S47Three::ToThree(R.ImpactPoint);
 return true;
}

bool FS47ScriptPlayer::Stand(FStand& Out,FString& Why) const
{
 Out=FStand();
 const AS47Walker* W=M?M->Player.Get():nullptr;
 if(!W||!M->Web){Why=TEXT("no player here");return false;}
 if(M->World&&M->World->bDriving){Why=TEXT("at the wheel: step out first");return false;}
 // The eye as it is drawn now (the walker is its own eye on foot: crouched, hiding, on a stair); while something else holds the
 // camera, the standing eye over the floor.
 const FVector Eye=W->bCameraHeld?EyeNow():S47Three::ToThree(W->GetActorLocation());
 const FVector Feet(W->Pos.X,W->FloorY,W->Pos.Z);
 const double Yaw=W->Yaw,Pitch=W->Pitch;
 const FVector Dir(-FMath::Sin(Yaw)*FMath::Cos(Pitch),FMath::Sin(Pitch),-FMath::Cos(Yaw)*FMath::Cos(Pitch));
 FVector Hit=Eye+Dir*NoHitAhead;
 Out.bHit=RayHit(M,Eye,Yaw,Pitch,Hit);
 FString Room;
 const auto NotHere=[this,&Why]{Why=FString::Printf(TEXT("the area here (%s) is neither on the land nor a room of its own"),*M->Web->Area());return false;};
 if(!PointOfWorld(M,Eye,Out.Eye,Out.Room)||!PointOfWorld(M,Feet,Out.Feet,Room))return NotHere();
 // Review of step 3: with nothing hit within 400 m (the sky, land past what has collision) as the free camera's crosshair (AimHere)
 // and RayRoad have it, where the view meets the ground's height or 20 m along it, and never under the land's line: a point 20 m
 // along a view that looks down was left metres under the ground, and one past ShotLeastUp refused the shot.
 if(!Out.bHit)Hit=NoHitLook(Eye,Out.Eye.Up,Dir,!Out.Room.IsEmpty(),Out.bGround);
 if(!PointOfWorld(M,Hit,Out.Look,Room))return NotHere();
 if(!Out.bHit)
 {
  const double Was=Out.Look.Up;
  Out.Look.Up=NoHitUp(Was);
  Hit.Y+=Out.Look.Up-Was; // the scene point the same height up (Up is the height over the line, or over the room's floor)
 }
 Out.LookDist=FVector::Dist(Hit,Eye);
 // to the centimetre: what the file keeps (PointJson writes x and z to the decimetre)
 const auto Cm=[](FS47ScriptPoint& P){P.Up=FMath::RoundToDouble(P.Up*100)/100;};
 Cm(Out.Eye);Cm(Out.Feet);Cm(Out.Look);
 Out.Fov=double(W->Fov*W->FovScale);
 return true;
}

FVector FS47ScriptPlayer::NoHitLook(const FVector& Eye,double EyeUp,const FVector& Dir,bool bRoom,bool& bGround)
{
 // RayRoad's: looking down from over the land's line, where the view meets that height under the eye (within 400 m)
 bGround=!bRoom&&Dir.Y<-.02&&EyeUp>0;
 return bGround?Eye+Dir*FMath::Min(400.,EyeUp/-Dir.Y):Eye+Dir*NoHitAhead;
}

FVector FS47ScriptPlayer::WorldOf(const FS47ScriptPoint& P) const
{
 if(!M||!M->Web)return FVector::ZeroVector;
 FVector At=S47OpenLand::FromRoad(M->Web->Area(),P.X,P.Z);
 At.Y=S47FarmWorld::FloorRoad(P.X,P.Z)+P.Up;
 return At;
}

bool FS47ScriptPlayer::LookingAt(const FVector& At,double Degrees) const
{
 if(!M||!M->Player)return false;
 const FVector D=(At-EyeNow()).GetSafeNormal();
 const double Yaw=M->Player->Yaw,Pitch=M->Player->Pitch;
 const FVector Fwd(-FMath::Sin(Yaw)*FMath::Cos(Pitch),FMath::Sin(Pitch),-FMath::Cos(Yaw)*FMath::Cos(Pitch));
 return FVector::DotProduct(D,Fwd)>=FMath::Cos(FMath::DegreesToRadians(Degrees));
}

bool FS47ScriptPlayer::Preview(const FS47Script& S,FString& Why)
{
 if(!Session()){Why=TEXT("not in Freeform");return false;}
 if(bRun){Why=TEXT("another script is playing: ")+Run.S.Id;return false;}
 if(!S47Script::Ready(S,Now(),Memory,Why,true))return false;
 const FString Said=Why;
 if(!Start(S,true,Why))return false;
 Why=Said;
 if(TransportOn())SayTransport(TEXT("from")); // DIRECTOR-MODE-01, step 5: the keys that pause it and take it back
 return true;
}

bool FS47ScriptPlayer::Start(const FS47Script& S,bool bPreview,FString& Why)
{
 FS47FreeformSession* F=Session();
 if(!F||!M->Web){Why=TEXT("no world");return false;}
 ClearEffects();
 Run=FRun();Run.S=S;Run.bPreview=bPreview;bRun=true;
 // The timeline in order (the editor's draft may not be): the same start keeps the order it was given.
 Run.S.Actions.StableSort([](const FS47ScriptAction& X,const FS47ScriptAction& Y){return X.At<Y.At;});
 // DIRECTOR-MODE-01, step 5: a preview's timeline as played (for its moments on the screen), and the frame it began in
 Run.Began=GFrameCounter;
 if(bPreview&&TransportOn()){FS47ScriptTimeline L;S47Script::Timeline(Run.S,L);Run.End=L.End;}
 if(!bPreview)Memory.Played(S.Id,FS47FreeformSession::NightOf(F->Clock()),F->Clock());
 UE_LOG(LogS47Script,Display,TEXT("S47: script %s starts%s (day %d, %s, %d actions)"),*S.Id,bPreview?TEXT(" as a preview"):TEXT(""),F->Day(),*S47Script::HourText(FMath::Fmod(F->Clock(),86400.)/3600.),S.Actions.Num());
 return true;
}

void FS47ScriptPlayer::StopRun(const FString& Why)
{
 if(bRun)UE_LOG(LogS47Script,Display,TEXT("S47: script %s stopped%s%s"),*Run.S.Id,Why.IsEmpty()?TEXT(""):TEXT(": "),*Why);
 if(Run.bPaused)DropTransportLine(); // DIRECTOR-MODE-01, step 5: a paused preview's line goes with it, and the night is let go
 bRun=false;Run.bPaused=false;
 ClearEffects();
}

void FS47ScriptPlayer::Finish(const FString& Why)
{
 UE_LOG(LogS47Script,Display,TEXT("S47: script %s over (%s) after %.0f s"),*Run.S.Id,*Why,Run.Age);
 bRun=false;Run.bPaused=false;
 ClearEffects();
}

void FS47ScriptPlayer::RestoreDishes()
{
 if(!DishHold.bLive||!M||!IsValid(M->Web))return;
 // CRIT6-20261109: the big night's bearing is the array's now (its toast and its finding say so): a script ending does not undo it.
 const FS47FreeformSession* F=M->Freeform.Get();
 const FS47Happenings* H=F?F->Happenings.Get():nullptr;
 if(H&&(H->BigLive()||(H->BigHas(TEXT("turned"))&&!DishHold.bBigTurned)))
 {
  UE_LOG(LogS47Script,Display,TEXT("S47: script %s: the array is left where the big night turned it"),*Run.S.Id);
  return;
 }
 for(int32 I=0;I<DishHold.Targets.Num();++I)M->Web->PointDish(I,DishHold.Targets[I].X,DishHold.Targets[I].Y,9,true);
}

bool FS47ScriptPlayer::EffectsLive() const
{
 return (Shot&&Shot->Live())||Look.bLive||DishHold.bLive||SkyLeft>0||OmenLeft>0||Figures.ContainsByPredicate([](const FFigure& F){return F.bLive;});
}

void FS47ScriptPlayer::ClearEffects()
{
 for(FFigure& F:Figures)if(F.bLive&&Bodies)
 {
  FS47PaleBody& B=Bodies->Body[F.Body];
  if(B.bBuilt)B.Apply(false,FVector::ZeroVector,0,0,0,0,0,FS47PaleBody::EPose::Walk);
 }
 Figures.Reset();
 if(Bodies)for(bool& U:Bodies->bInUse)U=false;
 Look=FLook();
 if(Shot)Shot->Stop(); // SHOT-BEAT-01: the camera as it was before the shot, also mid-shot
 RestoreDishes();
 DishHold=FDishHold();
 if(bSkyStarted&&M&&M->SkyVisitors)M->SkyVisitors->DevFormationStop();
 bSkyStarted=false;SkyLeft=0;
 if(bOmenPosted&&M&&M->Omen){FS47OmenSource Gone;Gone.Id=TEXT("script:")+Run.S.Id;M->Omen->Post(Gone,0);}
 bOmenPosted=false;OmenLeft=0;
}

void FS47ScriptPlayer::Step(double Dt)
{
 if(!M)return;
 AddDevLines();
 if(Beats)Beats->TickShot(); // SHOT-BEAT-01: the event scripts' shot beat, the same
 if(Shot)Shot->Tick(); // SHOT-BEAT-01: a shot that is over gives the walker its camera back (outside the walker's frame)
 FS47FreeformSession* F=Session();
 if(!F){if(bRun)StopRun(TEXT("left Freeform"));if(Beats&&Beats->Live())Beats->Stop();return;}
 StepTransport(); // DIRECTOR-MODE-01, step 5: before the hold, which a paused preview is itself
 if(F->Held()||Dt<=0)return; // a menu, a paper, a held scene: the timeline waits where it is
 SincePoll+=Dt; // DIRECTOR-MODE-01: a menu stops the volume watches' time too
 if(M->Player)Still.Step(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),Dt); // TRIGGERS-20261201 (still_for)
 if(Beats)Beats->Step(Dt); // D46-20261110: the beats of the night's events (S47EventScript.h)
 if(bRun)
 {
  Advance(Dt);
  for(FFigure& Fig:Figures)if(Fig.bLive)StepFigure(Fig,Dt);
  StepLook(Dt);
  SkyLeft=FMath::Max(0.,SkyLeft-Dt);OmenLeft=FMath::Max(0.,OmenLeft-Dt);
  if(DishHold.bLive&&(DishHold.Left-=Dt)<=0)
  {
   RestoreDishes();
   DishHold=FDishHold();
  }
  if(bRun&&Run.Next>=Run.S.Actions.Num()&&Run.Hold<=0&&!EffectsLive())Finish(TEXT("done"));
  else if(bRun&&Run.Age>Run.S.Length()+S47ScriptPlayerLocal::SafetySeconds)Finish(TEXT("ran too long"));
  return;
 }
 // CRIT6-20261109: nothing starts in the first shift's tutorial, nor where the night's own rules do not run (a developer's fixtures,
 // the scenario tests); PREVIEW still plays.
 if(F->InTutorial()||!F->RulesLive())return;
 if((CheckIn-=Dt)>0)return;
 CheckIn=S47ScriptPlayerLocal::CheckEvery;
 bool bAnyOn=false;
 for(const FS47Script& S:Scripts)bAnyOn|=S.bEnabled;
 if(!bAnyOn)return;
 // DIRECTOR-MODE-01 (slice 3): with a volume trigger switched on, every script is asked every 0.25 s instead of 2 s, so that a box,
 // a height band, a look or a leave is not missed between two asks (a plain circle crossed in under 2 s still can be: as before).
 // A longer gap than the slow ask (a script played, the tutorial) was not watched: every watch starts again.
 bool bVolumes=false;
 for(const FS47Script& S:Scripts)bVolumes|=S.bEnabled&&S.Trigger.Watches()&&!Bad.Contains(S.Id); // TRIGGERS-20261201: and a looked_away
 if(bVolumes)CheckIn=S47ScriptPlayerLocal::VolumeEvery;
 const double Gap=SincePoll;SincePoll=0;
 if(Gap>S47ScriptPlayerLocal::CheckEvery+.5||!bVolumes)Watch.Reset();
 const FS47ScriptNow N=Now();
 for(const FS47Script& S:Scripts)
 {
  FString Why;
  if(!S.bEnabled||Bad.Contains(S.Id))continue;
  if(S.Trigger.Watches())
  {
   if(!S47Script::Ready(S,Watched(S,N,Gap),Memory,Why))continue;
   Watch.Remove(S.Id);
  }
  else if(!S47Script::Ready(S,N,Memory,Why))continue;
  if(Start(S,false,Why))
  {
   // TRIGGERS-20261201: a script that waited for the player says so, for the night's tension log
   TArray<FString> At;
   for(const FS47ScriptCond& C:S.Trigger.Conds)if(S47Tension::TriggerCond(C.If))At.Add(C.If);
   if(At.Num())UE_LOG(LogS47Script,Display,TEXT("S47: tension night %d: script %s started at the player (%s)"),N.Night,*S.Id,*FString::Join(At,TEXT(", ")));
   break;
  }
 }
}

void FS47ScriptPlayer::Advance(double Dt)
{
 Run.Age+=Dt;
 if(Run.Hold>0)
 {
  Run.Hold-=Dt;
  if(Run.bHoldLook&&Run.HoldAt.bSet&&LookingAt(WorldOf(Run.HoldAt),S47ScriptPlayerLocal::LookDegrees))Run.Hold=0;
  if(Run.Hold>0)return;
  Run.bHoldLook=false;
 }
 Run.T+=Dt;
 while(bRun&&Run.Next<Run.S.Actions.Num()&&Run.S.Actions[Run.Next].At<=Run.T)
 {
  const FS47ScriptAction A=Run.S.Actions[Run.Next++];
  Fire(A);
  if(A.Do==ES47ScriptAct::Wait)break;
 }
}

void FS47ScriptPlayer::Fire(const FS47ScriptAction& A)
{
 FS47FreeformSession* F=Session();
 if(!F)return;
 const FString& Id=Run.S.Id;
 const bool bKeeps=!Run.bPreview||(M->Flow&&M->Flow->bDevRun); // a preview in a real game leaves nothing in its save
 const auto Log=[&Id,&A](const FString& What){UE_LOG(LogS47Script,Display,TEXT("S47: script %s at %.1f s: %s %s"),*Id,A.At,S47Script::ActName(A.Do),*What);};
 switch(A.Do)
 {
 case ES47ScriptAct::Figure:
 {
  const int32 K=S47Script::Bodies().IndexOfByKey(A.Kind);
  if(K<0||A.Path.IsEmpty()||!Bodies){Log(TEXT("refused: no body or no path"));break;}
  if(Bodies->bInUse[K]){Log(TEXT("refused: that body is already out in this script"));break;}
  FS47PaleBody& B=Bodies->Body[K];
  if(!B.bBuilt)
  {
   static const TCHAR* const Prefix[3]={TEXT("ScriptPale"),TEXT("ScriptTall"),TEXT("ScriptCrab")};
   B.CreatureAsset=K==1?S47KindBody::Tall:K==2?S47KindBody::Crab:S47KindBody::Pale;
   if(K==1)B.Style=ES47PaleStyle::Tall;
   B.Build(M->Web.Get(),TEXT("#root"),Prefix[K]);
  }
  if(!B.bBuilt||(K>0&&!B.Creature.Ready())){Log(TEXT("refused: the body could not be built here (the private skinned model?)"));break;}
  FFigure Fig;Fig.Body=K;Fig.Path=A.Path;Fig.Speed=FMath::Clamp(A.Speed,.2,6.);Fig.Stand=FMath::Max(0.,A.Secs);Fig.bVanish=A.bFlag;Fig.bLive=true;
  Fig.RoadX=A.Path[0].X;Fig.RoadZ=A.Path[0].Z;Fig.Y=WorldOf(A.Path[0]).Y;Fig.Seg=1;
  if(A.Path.Num()>1){const FVector P0=WorldOf(A.Path[0]),P1=WorldOf(A.Path[1]);Fig.Yaw=FMath::Atan2(P1.Z-P0.Z,P1.X-P0.X);}
  Bodies->bInUse[K]=true;
  Figures.Add(Fig);
  Log(FString::Printf(TEXT("%s, %d points"),*A.Kind,A.Path.Num()));
  break;
 }
 case ES47ScriptAct::Sky:
 {
  if(!M->SkyVisitors){Log(TEXT("refused: no sky"));break;}
  const int32 Pace=FMath::Max(0,S47Script::Paces().IndexOfByKey(A.Who));
  const bool bShown=A.Kind==TEXT("high_track")?M->SkyVisitors->DevHighTrack():M->SkyVisitors->DevFormation(S47ScriptPlayerLocal::FormOf(A.Kind),Pace);
  bSkyStarted|=bShown&&A.Kind!=TEXT("high_track");
  if(bShown&&A.Kind!=TEXT("high_track"))SkyLeft=FMath::Max(SkyLeft,Pace==1?24.:95.);
  Log(bShown?A.Kind:FString(TEXT("refused: not outdoors")));
  break;
 }
 case ES47ScriptAct::Sound:
 {
  if(!M->Audio){Log(TEXT("refused: no sound"));break;}
  FS47Sound O;O.Gain=float(FMath::Clamp(A.Gain,0.,2.));
  if(A.Who==TEXT("placed")&&A.Point.bSet)O.At=WorldOf(A.Point);
  else if(A.Who==TEXT("radio"))O.Dest=TEXT("radio"); // the truck's radio speaker, when it is on
  else if(A.Who==TEXT("cb")){if(!FS47FieldRadio::CbAtHand(M)){Log(TEXT("not heard: no CB at hand"));break;}O.Dest=TEXT("radioBus");O.Lp=2600;}
  else if(A.Who==TEXT("walkie")){if(!M->FieldRadio||!M->FieldRadio->Owned()){Log(TEXT("not heard: no walkie"));break;}O.Lp=2200;O.Gain*=.7f;}
  M->Audio->Sfx(A.Text,O);
  Log(A.Text+TEXT(" ")+A.Who);
  break;
 }
 case ES47ScriptAct::Dish:
 {
  if(!M->Web||F->PowerFault()){Log(TEXT("refused: no power on the array"));break;}
  if(!DishHold.bLive){DishHold.Targets.Reset();for(int32 I=0;I<M->Web->DishCount();++I)DishHold.Targets.Add(FVector2D(M->Web->DishTargetAz(I),M->Web->DishTargetEl(I)));DishHold.bBigTurned=F->Happenings&&F->Happenings->BigHas(TEXT("turned"));}
  if(A.Index>=0&&A.Index<M->Web->DishCount())M->Web->PointDish(A.Index,A.Az,FMath::Clamp(A.El,0.,90.),FMath::Max(.5,A.Slew),true);
  else M->Web->PointDishes(A.Az,FMath::Clamp(A.El,0.,90.),FMath::Max(.5,A.Slew));
  if(A.Secs>0){DishHold.bLive=true;DishHold.Left=A.Secs;}else DishHold=FDishHold();
  Log(FString::Printf(TEXT("%s az %.0f el %.0f"),A.Index>=0?*FString::Printf(TEXT("antenna %d"),A.Index):TEXT("the array"),A.Az,A.El));
  break;
 }
 case ES47ScriptAct::Fault:
 {
  if(A.Kind==TEXT("power"))
  {
   if(bKeeps){Run.bCutFeeder|=!F->PowerFault();F->SetPowerFault(true);Log(TEXT("the feeder"));} // (Seek gives back a cut the run made)
   else Log(TEXT("preview in a real game: the feeder is left alone"));
  }
  else if(M->Omen)
  {
   if(A.Kind==TEXT("contact"))M->Omen->DevOrdinary(ES47Ordinary::Contact,FMath::Max(1.,A.Secs));
   else
   {
    FS47OmenSource Src;Src.Id=TEXT("script:")+Id;
    Src.At=A.Point.bSet?WorldOf(A.Point):(M->Player?FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z):FVector::ZeroVector);
    Src.Severity=FMath::Clamp(A.Gain,0.,1.);Src.Reach=FS47Omen::ReachFor(Src.Severity);
    M->Omen->Post(Src,FMath::Max(1.,A.Secs));bOmenPosted=true;OmenLeft=FMath::Max(OmenLeft,FMath::Max(1.,A.Secs));
   }
   Log(A.Kind);
  }
  break;
 }
 case ES47ScriptAct::Line:
 {
  bool bSaid=false;
  if(A.Who==TEXT("dale"))bSaid=M->FieldRadio&&M->FieldRadio->Message(FString(TEXT("DALE: "))+A.Text);
  else if(A.Who==TEXT("voice"))bSaid=M->FieldRadio&&M->FieldRadio->Message(A.Text);
  else if(A.Who==TEXT("cb"))bSaid=FS47FieldRadio::CbSay(M,{A.Text},TEXT("man"));
  else if(A.Who==TEXT("radio")&&M->Radio)
  {
   const TSharedPtr<FS47Station>* St=M->Radio->Stations.Find(TEXT("caliche"));
   bSaid=St&&St->IsValid()&&(*St)->CutIn({FS47RadioLine(A.Text,TEXT("host"),TEXT("the host"))},FMath::Fmod(F->Clock(),86400.))>0;
  }
  Log(bSaid?A.Who:A.Who+TEXT(": not heard (no set, or busy)"));
  break;
 }
 case ES47ScriptAct::Toast:
  if(M->UI)M->UI->Toast(A.Text,float(A.Secs>0?A.Secs:4));
  Log(TEXT(""));
  break;
 case ES47ScriptAct::Note:
 {
  if(!M->UI)break;
  FS47Doc D;D.Id=TEXT("script:")+Id;D.Title=A.Title;D.Kind=TEXT("hand");D.Page=A.Text;D.Transcript=A.Text;
  M->UI->Document(D);
  Log(A.Title);
  break;
 }
 case ES47ScriptAct::Evidence:
  if(bKeeps){F->RecordEvidence(A.Kind,A.Text);Log(A.Kind);}
  else{if(M->UI)M->UI->Toast(TEXT("(preview: the finding ")+A.Kind+TEXT(" is not kept in a real game)"),3);Log(TEXT("preview: not kept"));}
  break;
 case ES47ScriptAct::Look:
  if(!A.Point.bSet||!M->Player||(M->World&&M->World->bDriving)){Log(TEXT("refused: no point, or at the wheel"));break;}
  Look.Target=WorldOf(A.Point);Look.Total=Look.Left=FMath::Max(.2,A.Secs);Look.FromYaw=M->Player->Yaw;Look.FromPitch=M->Player->Pitch;Look.bLive=true;
  Log(TEXT(""));
  break;
 case ES47ScriptAct::Wait:
  // DIRECTOR-MODE-01, step 5: the moment it began and its seconds (Head reads the hold by them), every wait at its full seconds after
  Run.HoldStart=Run.T+Run.Waited;Run.HoldSecs=FMath::Max(0.,A.Secs);Run.Waited+=Run.HoldSecs;
  Run.Hold=FMath::Max(0.,A.Secs);Run.bHoldLook=A.bFlag&&A.Point.bSet;Run.HoldAt=A.Point;
  Log(FString::Printf(TEXT("%.1f s%s"),A.Secs,Run.bHoldLook?TEXT(", or until looked at"):TEXT("")));
  break;
 case ES47ScriptAct::Shot:
 {
  // SHOT-BEAT-01: the eyes and the point in the area the player is in, each its Up over the ground there (as Look's point); the
  // player is never moved. A refused shot is one line and the timeline goes on. (DIRECTOR-MODE-01, step 5: StartShot, also joined.)
  FString Said;
  if(StartShot(A,0,false,Said))Log(Said);
  else UE_LOG(LogS47Script,Display,TEXT("S47: script shot skipped (%s)"),*Said);
  break;
 }
 default:break;
 }
}

void FS47ScriptPlayer::StepLook(double Dt)
{
 if(!Look.bLive||!M->Player)return;
 Look.Left-=Dt;
 const FVector D=Look.Target-EyeNow();
 const double ToYaw=FMath::Atan2(-D.X,-D.Z),ToPitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
 const double K=FMath::SmoothStep(0.,1.,FMath::Clamp(1.-Look.Left/Look.Total,0.,1.));
 M->Player->Yaw=Look.FromYaw+FMath::UnwindRadians(ToYaw-Look.FromYaw)*K;
 M->Player->Pitch=FMath::Lerp(Look.FromPitch,ToPitch,K);
 if(Look.Left<=0)Look.bLive=false;
}

void FS47ScriptPlayer::StepFigure(FFigure& Fig,double Dt)
{
 if(!Bodies||!M->Web||!M->Player)return;
 FS47PaleBody& B=Bodies->Body[Fig.Body];
 const bool bCrab=Fig.Body==2;
 Fig.Clock+=Dt;
 FVector At=S47OpenLand::FromRoad(M->Web->Area(),Fig.RoadX,Fig.RoadZ);At.Y=Fig.Y;
 const FVector2D ToPlayer(M->Player->Pos.X-At.X,M->Player->Pos.Z-At.Z);
 const double Face=FMath::Atan2(ToPlayer.Y,ToPlayer.X);
 double Gait=0;
 if(Fig.Seg<Fig.Path.Num())
 {
  const FVector To=WorldOf(Fig.Path[Fig.Seg]);
  const FVector2D Way(To.X-At.X,To.Z-At.Z);
  const double Left=Way.Size(),Step=Fig.Speed*Dt;
  if(Left<=Step){At.X=To.X;At.Z=To.Z;++Fig.Seg;}
  else
  {
   const double Want=FMath::Atan2(Way.Y,Way.X);
   Fig.Yaw+=FMath::UnwindRadians(Want-Fig.Yaw)*FMath::Min(1.,Dt*4.);
   At.X+=Way.X/Left*Step;At.Z+=Way.Y/Left*Step;
  }
  Gait=Fig.Speed>1.6?1.4:.85;
 }
 else
 {
  Fig.Yaw+=FMath::UnwindRadians(Face-Fig.Yaw)*FMath::Min(1.,Dt*1.5);
  Fig.Stand-=Dt;
 }
 // The ground under it, its own parts left out.
 FCollisionQueryParams Under(SCENE_QUERY_STAT(S47ScriptFigureFloor),true);
 for(const auto& Part:B.All)if(const auto* C=Part.Get())Under.AddIgnoredComponent(C);
 FHitResult Floor;
 const double Reach=Fig.bGround?3.:40.;
 if(M->Web->GetWorld()->LineTraceSingleByChannel(Floor,S47Three::ToUE(At.X,At.Y+Reach,At.Z),S47Three::ToUE(At.X,At.Y-Reach,At.Z),ECC_Visibility,Under))
 {
  const double G=S47Three::ToThree(Floor.ImpactPoint).Y;
  At.Y=Fig.bGround?FMath::FInterpTo(At.Y,G,Dt,12.):G;Fig.bGround=true;
 }
 Fig.Y=At.Y;
 double RX=0,RZ=0;
 if(S47OpenLand::RoadOf(M->Web->Area(),At.X,At.Z,RX,RZ)){Fig.RoadX=RX;Fig.RoadZ=RZ;}
 // Gone when looked at, if it should be: a moment in view, then nothing.
 if(Fig.bVanish&&FVector2D(ToPlayer).Size()<150&&LookingAt(At+FVector(0,1.2,0),10.))
 {
  Fig.Seen+=Dt;
  if(Fig.Seen>=S47ScriptPlayerLocal::SeenSeconds){Fig.Stand=0;Fig.Seg=Fig.Path.Num();}
 }
 const bool bShow=Fig.Seg<Fig.Path.Num()||Fig.Stand>0;
 if(bCrab)B.ApplyCrab(bShow,At,Fig.Yaw,Face,Fig.Clock,FMath::Clamp(Fig.Clock/2.5,0.,1.),false);
 else B.Apply(bShow,At,Fig.Yaw,Face,Gait,Fig.Clock*3,Fig.Clock,Gait>0?FS47PaleBody::EPose::Walk:FS47PaleBody::EPose::Listen);
 if(!bShow){Fig.bLive=false;Bodies->bInUse[Fig.Body]=false;}
}

// ---- DIRECTOR-MODE-01, step 5 (Tom 11 November: "spill av fra valgt punkt, pause og tilbake"): from a moment, paused, back ----

bool FS47ScriptPlayer::TransportOn(){return S47ScriptPlayerLocal::CvTransport.GetValueOnAnyThread()!=0;}
bool FS47ScriptPlayer::Paused() const{return bRun&&Run.bPaused&&TransportOn();}
bool FS47ScriptPlayer::PausedIn(const US47Main* InM){const FS47ScriptPlayer* P=Of(InM);return P&&P->Paused();}
void FS47ScriptPlayer::DropTransportLine(){++S47ScriptPlayerLocal::LineGen();}

double FS47ScriptPlayer::Head() const
{
 if(!bRun)return 0;
 // while a wait holds: the moment it began and what it has held; otherwise the player's clock and every wait taken at its full seconds
 // (S47Script::CueAt the other way round), so that what comes after a wait cut short by a look reads where the timeline has it
 return Run.Hold>0?Run.HoldStart+FMath::Max(0.,Run.HoldSecs-Run.Hold):Run.T+Run.Waited;
}

bool FS47ScriptPlayer::PreviewFrom(const FS47Script& S,double From,FString& Why)
{
 // s47.director.Transport 0: as before step 5 (S47DirectorCam::FromTime: what starts before From left out, the rest From earlier)
 if(!TransportOn())return Preview(From>0?S47DirectorCam::FromTime(S,From):S,Why);
 if(!Session()){Why=TEXT("not in Freeform");return false;}
 if(bRun){Why=TEXT("another script is playing: ")+Run.S.Id;return false;}
 if(!S47Script::Ready(S,Now(),Memory,Why,true))return false;
 const FString Said=Why;
 if(!Start(S,true,Why))return false;
 Seek(From);
 Run.From=Cue.At;
 Why=Said;
 UE_LOG(LogS47Script,Display,TEXT("S47: director transport %s: played from %.1f s of %.1f s as played"),*Run.S.Id,Run.From,Run.End);
 SayTransport(TEXT("from"));
 return true;
}

bool FS47ScriptPlayer::CutsFeeder(const FS47Script& S,const FS47ScriptCue& C)
{
 return C.Join.ContainsByPredicate([&S](const FS47ScriptCue::FJoin& J){return S.Actions.IsValidIndex(J.Action)&&S.Actions[J.Action].Do==ES47ScriptAct::Fault&&S.Actions[J.Action].Kind==TEXT("power");});
}

void FS47ScriptPlayer::Seek(double At)
{
 if(!bRun)return;
 // Everything the run had started goes, as when it stops (the camera given back, the array back where it found it, the bodies put
 // away), and the run is put as it stands At: its next step, its clock and waits, a wait holding, and what is under way joined.
 ClearEffects();
 S47Script::CueAt(Run.S,At,Cue); // (Run.S is in playing order: Start sorted it)
 // Review of step 5: the feeder this run cut itself, given back when its cut lies after At (the station's lights return, and the
 // feeder's own "restored" line says so), so that a Dish before it turns the array again; with the cut before At it stays as it is.
 // A cut that was there before the run, or one the player has mended since, is left alone. (A stop or the end leaves it, as before:
 // the feeder cut lasts, as the array turned for good does.)
 if(Run.bCutFeeder&&!CutsFeeder(Run.S,Cue))
 {
  FS47FreeformSession* F=Session();
  if(F&&F->PowerFault())
  {
   F->SetPowerFault(false);
   UE_LOG(LogS47Script,Display,TEXT("S47: director transport %s: the feeder it cut is given back (its cut lies after %.1f s)"),*Run.S.Id,Cue.At);
  }
  Run.bCutFeeder=false;
 }
 Run.Next=Cue.Next;Run.T=Cue.T;Run.Waited=Cue.Waited;Run.Age=Cue.At;
 Run.Hold=0;Run.bHoldLook=false;Run.HoldAt=FS47ScriptPoint();Run.HoldStart=0;Run.HoldSecs=0;
 if(Run.S.Actions.IsValidIndex(Cue.Wait))
 {
  const FS47ScriptAction& Held=Run.S.Actions[Cue.Wait];
  Run.Hold=Cue.HoldLeft;Run.HoldStart=Cue.HoldStart;Run.HoldSecs=FMath::Max(0.,Held.Secs);
  Run.bHoldLook=Held.bFlag&&Held.Point.bSet;Run.HoldAt=Held.Point;
 }
 for(const FS47ScriptCue::FJoin& J:Cue.Join)if(Run.S.Actions.IsValidIndex(J.Action))Join(Run.S.Actions[J.Action],J.Into,J.bLasting);
 // the figures stand where they are at once, also while paused (their step with no time: no walking, the ground found, shown)
 for(FFigure& Fig:Figures)if(Fig.bLive)StepFigure(Fig,0);
 if(Shot)Shot->Hold(Run.bPaused);
 UE_LOG(LogS47Script,Display,TEXT("S47: director transport %s: at %.1f s as played, %d under way or lasting joined%s, next step %d of %d"),*Run.S.Id,Cue.At,Cue.Join.Num(),
  Run.Hold>0?*FString::Printf(TEXT(", a wait holds %.1f s more"),Run.Hold):TEXT(""),FMath::Min(Run.Next+1,Run.S.Actions.Num()),Run.S.Actions.Num());
}

void FS47ScriptPlayer::Join(const FS47ScriptAction& A,double Into,bool bLasting)
{
 const auto Said=[this,&A,Into](const FString& What){UE_LOG(LogS47Script,Display,TEXT("S47: script %s joins its %s at %.1f s, %.1f s into it: %s"),*Run.S.Id,S47Script::ActName(A.Do),A.At,Into,*What);};
 if(bLasting){Fire(A);Said(TEXT("it lasts once done, put as it is"));return;}
 const double Left=FMath::Max(0.,S47Script::OnFor(A)-Into);
 switch(A.Do)
 {
 case ES47ScriptAct::Figure:
 {
  // where it would be on its path by now, at its speed, or standing at its end for what it has left (S47Script::FigureAt)
  const int32 Had=Figures.Num();
  Fire(A);
  if(Figures.Num()==Had)break; // refused (Fire said why)
  FFigure& Fig=Figures.Last();
  FS47ScriptPoint On;int32 Seg=1;double StandLeft=0;
  S47Script::FigureAt(A,Into,On,Seg,StandLeft);
  Fig.RoadX=On.X;Fig.RoadZ=On.Z;Fig.Y=WorldOf(On).Y;Fig.Seg=Seg;Fig.Stand=StandLeft;Fig.Clock=Into;
  if(Seg>0&&Fig.Path.IsValidIndex(Seg)){const FVector P0=WorldOf(Fig.Path[Seg-1]),P1=WorldOf(Fig.Path[Seg]);Fig.Yaw=FMath::Atan2(P1.Z-P0.Z,P1.X-P0.X);}
  Said(Seg<Fig.Path.Num()?FString::Printf(TEXT("on its way to point %d of %d"),Seg+1,Fig.Path.Num()):FString::Printf(TEXT("standing at its path's end, %.1f s left"),StandLeft));
  break;
 }
 case ES47ScriptAct::Shot:
 {
  // on its way back onto the player's view already: left out (it would only come in to go out again)
  if(Into>=A.In+A.Secs){Said(TEXT("left out, on its way back to the player's view"));break;}
  FString What;
  if(StartShot(A,Into,Run.bPaused,What))Said(What+(Run.bPaused?TEXT(", at once (paused)"):TEXT(", eased in from the live view")));
  else Said(TEXT("shot skipped (")+What+TEXT(")"));
  break;
 }
 case ES47ScriptAct::Sky:
  // the sky's formation cannot be joined part way: it flies from its own beginning, its whole course
  Fire(A);
  Said(TEXT("the formation from its own beginning (it cannot be joined part way)"));
  break;
 case ES47ScriptAct::Dish:case ES47ScriptAct::Fault:case ES47ScriptAct::Look:case ES47ScriptAct::Toast:
 {
  // for the seconds it has left: the array turns from where it stands, a turn of the view from where the player looks
  FS47ScriptAction Rest=A;
  Rest.Secs=A.Do==ES47ScriptAct::Toast?FMath::Max(Left,.5):Left;
  Fire(Rest);
  Said(FString::Printf(TEXT("for the %.1f s it has left"),Rest.Secs));
  break;
 }
 default: // (a sound, a line, a note, a finding are at once: never under way)
  Fire(A);
  break;
 }
}

bool FS47ScriptPlayer::StartShot(const FS47ScriptAction& A,double Skip,bool bCut,FString& Said)
{
 if(A.Path.IsEmpty()||!A.Point.bSet){Said=TEXT("no eye or no point");return false;}
 FS47ShotSpec Spec;
 if(!A.Room.IsEmpty())
 {
  // DIRECTOR-MODE-01, step 3: a shot set in a room of its own (room 6) is that room's own scene metres, seen only from in there.
  const FString Here=RoomOf(M);
  if(Here!=A.Room){Said=FString::Printf(TEXT("it is in %s, the player is %s"),*A.Room,Here.IsEmpty()?TEXT("on the land"):*(TEXT("in ")+Here));return false;}
  const auto In=[](const FS47ScriptPoint& P){return FVector(P.X,P.Up,P.Z);};
  Spec.EyeA=In(A.Path[0]);Spec.EyeB=A.Path.Num()>1?In(A.Path[1]):Spec.EyeA;Spec.Target=In(A.Point);
 }
 else{Spec.EyeA=WorldOf(A.Path[0]);Spec.EyeB=A.Path.Num()>1?WorldOf(A.Path[1]):Spec.EyeA;Spec.Target=WorldOf(A.Point);}
 Spec.FovA=A.Fov;Spec.FovB=A.Fov2>0?A.Fov2:A.Fov;
 Spec.Secs=A.Secs;Spec.In=A.In;Spec.Out=A.Out;
 Spec.bMove=A.Path.Num()>1||Spec.FovB!=Spec.FovA;
 if(!Shot)Shot=MakeShared<FS47ShotCamera>(M);
 if(!Shot->Start(Spec,Said,Skip,bCut))return false;
 Said=FString::Printf(TEXT("%d eye%s, %.0f to %.0f degrees, %.1f s"),A.Path.Num(),A.Path.Num()>1?TEXT("s"):TEXT(""),Spec.FovA,Spec.FovB,Spec.Secs);
 return true;
}

bool FS47ScriptPlayer::SetPaused(bool bOn,FString& Why)
{
 Why.Reset();
 if(!TransportOn()){Why=TEXT("s47.director.Transport is 0");return false;}
 if(!bRun||!Run.bPreview){Why=TEXT("no preview is playing");return false;}
 if(Run.bPaused==bOn)return true;
 Run.bPaused=bOn;
 if(Shot)Shot->Hold(bOn);
 UE_LOG(LogS47Script,Display,TEXT("S47: director transport %s: %s at %.1f s of %.1f s as played"),*Run.S.Id,bOn?TEXT("paused"):TEXT("plays on"),Head(),Run.End);
 // a tape deck's key, heard: down for the pause, up again to play on (the game's own click)
 if(M&&M->Audio)M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.55f,.Rate=bOn?.72f:1.15f});
 SayTransport(TEXT("plays on from"));
 return true;
}

bool FS47ScriptPlayer::Back(double By,FString& Why)
{
 Why.Reset();
 if(!TransportOn()){Why=TEXT("s47.director.Transport is 0");return false;}
 if(!bRun||!Run.bPreview){Why=TEXT("no preview is playing");return false;}
 const double Was=Head();
 Seek(FMath::Max(0.,Was-FMath::Max(0.,By)));
 UE_LOG(LogS47Script,Display,TEXT("S47: director transport %s: back from %.1f s to %.1f s%s"),*Run.S.Id,Was,Head(),Run.bPaused?TEXT(", paused"):TEXT(""));
 if(M&&M->Audio)M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.5f,.Rate=.9f});
 SayTransport(TEXT("back to"));
 return true;
}

bool FS47ScriptPlayer::BackToFrom(FString& Why)
{
 Why.Reset();
 if(!TransportOn()){Why=TEXT("s47.director.Transport is 0");return false;}
 if(!bRun||!Run.bPreview){Why=TEXT("no preview is playing");return false;}
 const double Was=Head();
 Seek(Run.From);
 UE_LOG(LogS47Script,Display,TEXT("S47: director transport %s: back from %.1f s to %.1f s, where it was played from%s"),*Run.S.Id,Was,Head(),Run.bPaused?TEXT(", paused"):TEXT(""));
 if(M&&M->Audio)M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.5f,.Rate=.8f});
 SayTransport(TEXT("back to"));
 return true;
}

void FS47ScriptPlayer::StepTransport()
{
 if(!bRun||!Run.bPreview)return;
 // s47.director.Transport set to 0 meanwhile: nothing is held any more
 if(!TransportOn()){if(Run.bPaused){Run.bPaused=false;if(Shot)Shot->Hold(false);DropTransportLine();}return;}
 // (a key pressed in the frame the preview began started it: director mode's 4)
 if(!M||!DevAllowed(M)||GFrameCounter==Run.Began)return;
 // a panel has the keys (the script editor has buttons of its own), and so does the director's camera
 if(M->ModalOpen()||M->bPausedByMenu||S47DirectorCam::On(M))return;
 const AS47Walker* W=M->Player.Get();
 const APlayerController* PC=W?Cast<APlayerController>(W->GetController()):nullptr;
 if(!PC)return;
 // 4, [ and Backspace, straight off the keyboard: no row in the key table has them (director mode reads 4 and [ the same way)
 FString Why;
 bool bAsked=true,bDone=false;
 if(PC->WasInputKeyJustPressed(EKeys::Four))bDone=SetPaused(!Run.bPaused,Why);
 else if(PC->WasInputKeyJustPressed(EKeys::LeftBracket))bDone=Back(BackSecs,Why);
 else if(PC->WasInputKeyJustPressed(EKeys::BackSpace))bDone=BackToFrom(Why);
 else bAsked=false;
 if(bAsked&&!bDone)UE_LOG(LogS47Script,Display,TEXT("S47: director transport: nothing done: %s"),*Why);
}

void FS47ScriptPlayer::SayTransport(const TCHAR* What)
{
 using namespace S47ScriptPlayerLocal;
 if(!bRun||!M||!M->UI)return;
 DropTransportLine(); // the held line before goes
 const FString Name=Run.S.Name.IsEmpty()?Run.S.Id:Run.S.Name;
 const FString Keys=FString::Printf(TEXT("4 %s, [ back %s s, Backspace back to %s s"),Run.bPaused?TEXT("plays on"):TEXT("pauses"),*SecsText(BackSecs),*SecsText(Run.From));
 if(Run.bPaused)
 {
  // held on the screen while it stands (in a caption's place, as director mode's: the night sends nothing meanwhile), gone once it
  // plays on, is taken back or stops
  const int32 Gen=LineGen();
  M->UI->Toast(FString::Printf(TEXT("DIRECTOR PREVIEW PAUSED at %s s of %s s: %s. The night and the script wait; look about. %s. F10 > Director scripts > Script editor shows it on the timeline."),
   *SecsText(Head()),*SecsText(Run.End),*Name,*Keys),3600.f,[Gen]{return S47ScriptPlayerLocal::LineGen()==Gen?0.:1e9;});
 }
 else M->UI->Toast(FString::Printf(TEXT("Director preview %s %s s of %s s: %s. %s."),What,*SecsText(Head()),*SecsText(Run.End),*Name,*Keys),5.f);
}
