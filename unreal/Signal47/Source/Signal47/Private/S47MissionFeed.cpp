// SCEN-FEEDSTORE-20261121: «The feed store after dark», scenario G (S47MissionFeed.h).
#include "S47MissionFeed.h"
#include "S47MissionAlderete.h"
#include "S47MissionTank.h"
#include "S47MissionMine.h"
#include "S47AlienKinds.h"
#include "S47AlienVoice.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47CreatureClips.h"
#include "S47Dossier.h"
#include "S47EventPlaces.h"
#include "S47FeedStoreTest.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightRhythm.h"
#include "S47OpenLand.h"
#include "S47PaleBody.h"
#include "S47Places.h"
#include "S47Radio.h"
#include "S47Rhythm.h"
#include "S47Script.h"
#include "S47Sneak.h"
#include "S47Taken.h"
#include "S47Tape.h"
#include "S47Three.h"
#include "S47TownRemodel.h"
#include "S47TripoCreature.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MissionFeed,Log,All);

namespace S47MFeed
{
 TAutoConsoleVariable<int32> CvFeed(TEXT("s47.scen.FeedStore"),1,TEXT("Scenario G, the feed store after dark (ALIEN_SCENARIOS_20261121): 1 a planned mission on night 18 to 20 by the seed (to 24), from 20:00 a bearing toward the Feed & Seed (or the sheriff's substation), the loading door looked at, and from 01:00 inside it the Pale One upright comes in through the dock and looks for the player door by door: shut doors give time, a hidden player it passes, the lamp does not stop it, nothing follows outside. Its visit asks the rhythm (one danger a night) and any taking the gate. 0 never opens it."));
 constexpr uint32 SaltPlace=0x46454544u;
 const FString Saro(TEXT("saro"));
 const FVector2D SaroRoad(31,-281);
 double NightHour(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H<12?H+24:H;}
 bool IsNight(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H>=19||H<6;}
 FString Clock(double At)
 {
  const int32 S=int32(FMath::Fmod(FMath::Max(0.,At),86400.));int32 H=S/3600,Mi=(S/60)%60;
  if(Mi==47)Mi=48; // (never a clock that prints 47)
  return FString::Printf(TEXT("%02d:%02d"),H,Mi);
 }
 const TCHAR* const SigKey=TEXT("feed_signature");
 // The two places: the S47TownRemodel building, its room in S47CalicheAccess, its title, the door it comes in at, and its two main rooms (lit).
 struct FCfg{const TCHAR* Id;const TCHAR* Title;const TCHAR* Entry;const TCHAR* Main;const TCHAR* Second;const TCHAR* Look;};
 const FCfg Cfgs[2]={{TEXT("feed"),TEXT("the feed store"),TEXT("E2"),TEXT("shop"),TEXT("bay"),TEXT("D3")},{TEXT("sheriff"),TEXT("the sheriff's substation"),TEXT("E2"),TEXT("reception"),TEXT("corridor"),TEXT("D1")}};
 const FCfg& CfgOf(const FString& P){return P==TEXT("sheriff")?Cfgs[1]:Cfgs[0];}
 // The words, in one place (the self-test reads them all).
 namespace Say
 {
  FString Where(const FString& P){return P==TEXT("sheriff")?FString(TEXT("the sheriff's substation")):FString(TEXT("the Feed & Seed"));}
  FString Door(const FString& P){return P==TEXT("sheriff")?FString(TEXT("the back door")):FString(TEXT("the loading door"));}
  FString Floor(const FString& P){return P==TEXT("sheriff")?FString(TEXT("the back corridor")):FString(TEXT("the loading bay"));}
  FString RowSignal(const FString& P){return FString::Printf(TEXT("A dry rasp on the log, toward %s. Get near it and listen, or wait for the SARO log (no field credit)"),*Where(P));}
  FString RowPlace(const FString& P){return FString::Printf(TEXT("%s: look at %s, any hour"),*Where(P),*Door(P));}
  FString RowWait(const FString& P){return FString::Printf(TEXT("%s: be inside after one, on foot, with the lamp. Two ways out"),*Where(P));}
  const TCHAR* RowWaitUp=TEXT("Something is in the building. Shut a door behind you. Find the other way out");
  const TCHAR* RowReport=TEXT("SARO: hand in the feed store report");
  FString Opens(const FString& P)
  {
   if(P==TEXT("sheriff"))return TEXT("SARO LOG / The substation's log: the back door was found standing open, the lock turned out of its plate from the inside. Nothing gone. A dry rasp on the carrier toward it. Marked on your map.");
   return TEXT("SARO LOG / The Feed & Seed's owner phoned the sheriff's line: the lock on the loading door was broken from the inside. A dry rasp on the carrier toward it. Marked on your map.");
  }
  const TCHAR* DaleOpens=TEXT("That rasp on your log. If you go in for it, go after one, and shut every door you go through. Know two ways out before you stand still. And do not run in the open.");
  FString Follow(const FString& P){return FString::Printf(TEXT("The walkie catches it here: a dry rasp of breath, in and out, a buzz under it like a tube light. The fix closes on %s. Circled on your map."),*Where(P));}
  FString Log(const FString& At,const FString& P){return FString::Printf(TEXT("SARO LOG / %s: the dry rasp again, in and out. The fix closes on %s. Circled on your map. No field credit."),*At,*Where(P));}
  FString DockWords(const FString& P)
  {
   if(P==TEXT("sheriff"))return TEXT("The back door stands open and the lock lies in the corridor, turned out from inside. On the floor, dust and a smear of something dry, and in it prints on all fours, spread wide, the knuckles down. They go in. None come out.");
   return TEXT("The loading door stands open, the bolt pushed out from the inside. Meal is spilled across the dock floor, and in it prints on all fours, spread wide, the knuckles down. They go in. None come out. The mouse traps by the sacks are sprung and empty, every one, and the sacks smell scorched.");
  }
  const TCHAR* DockLater=TEXT(" Come back after one, inside.");
  FString Mice(const FString& P){return P==TEXT("sheriff")?FString(TEXT("Not a mouse dropping in the records room, and the sticky board under the shelf is clean.")):FString(TEXT("Not one mouse in the whole store: the traps are empty, the cheese untouched, the droppings old. They left."));}
  const TCHAR* TubeOn=TEXT("The tube light over the room comes on by itself and buzzes. It dips, comes up, dips, in time with something breathing behind the wall.");
  const TCHAR* Breath=TEXT("Behind the wall: a dry rasp, in and out, slow, close. It is not a person's.");
  const TCHAR* Scorch=TEXT("The air smells of scorched feed. The tube light dips with every breath.");
  FString Entered(const FString& P){return FString::Printf(TEXT("%s: the door moves. Something comes in, upright, into the light."),*Door(P));}
  const TCHAR* Seen=TEXT("It is standing, upright, pale, and it is looking for someone.");
  const TCHAR* Notice=TEXT("It turns its head to you and stops. Then it comes.");
  const TCHAR* Listens=TEXT("It stands at the shut door with its head cocked, listening.");
  const TCHAR* Opens2=TEXT("The handle turns. The door opens.");
  const TCHAR* LampNo=TEXT("The lamp is on it. It does not stop. It does not care.");
  const TCHAR* Passed=TEXT("It stands in the room and turns its head, slowly, and does not see you. It goes on.");
  const TCHAR* Left=TEXT("The rasp fades. Whatever came in is out of the building again, and it did not follow out.");
  const TCHAR* Scare=TEXT("It stops at arm's length. It lowers its head. Then it turns and goes.");
  const TCHAR* Nothing=TEXT("Nothing comes. The tube light steadies and goes out. Tonight it is only a building.");
  const TCHAR* Refused=TEXT("The tube light steadies. The breath behind the wall fades. Whatever it is, it is not coming in tonight.");
  const TCHAR* LeftEarly=TEXT("You leave the building behind. The rasp goes on without you.");
  const TCHAR* Dawn=TEXT("First light. The building is only a building.");
  const TCHAR* Lapsed=TEXT("SARO LOG / The dry rasp toward the town is gone from the log.");
  FString SeenRecord(const FString& At,const FString& P,double Metres)
  {
   return FString::Printf(TEXT("At %s, in %s: something upright and pale, taller than a man, came in through %s and walked the rooms %s off, its head turning, and stopped at every door to listen. It was looking for someone."),*At,*Where(P),*Door(P),
    Metres>=12?TEXT("well"):TEXT("close"));
  }
  const TCHAR* OpensRecord=TEXT(" At a shut door it stood a long moment with its head cocked, then turned the handle.");
  FString LampRecord(const FString& At){return FString::Printf(TEXT("At %s I put the lamp on it. It did not stop, or flinch, or look away. The lamp did nothing."),*At);}
  FString PassedRecord(const FString& At){return FString::Printf(TEXT("At %s I stood still in the dark and it passed within a few metres and did not see me. It listened, and went on."),*At);}
  FString TapeRecord(const FString& At){return FString::Printf(TEXT("At %s, the field recorder running in the building: on the tape a dry rasp of breath, in and out, with the buzz of a tube light under it and no heartbeat."),*At);}
  FString GroundRecord(const FString& P){return DockWords(P);}
  const TCHAR* Prints=TEXT("By daylight, on the floor by the door: prints on all fours in the meal and the dust, wide as a hand and a half, and then a single narrow upright heel, and another. Whatever it was stood up in here.");
  FString Report(int32 Night,bool bFull,const FString& Follow,bool bSeen,bool bLamp,bool bPhoto,bool bPassed,bool bTaken,bool bPrints,const FString& P)
  {
   FString T=FString::Printf(TEXT("FIELD REPORT / %s / NIGHT %d\nSTATUS: %s\n"),*Where(P).ToUpper(),Night,bFull?TEXT("COMPLETE"):TEXT("PROVISIONAL"));
   T+=FString::Printf(TEXT("Signal: a dry rasp on the log, traced to %s. %s\n"),*Where(P),*Follow);
   T+=FString::Printf(TEXT("Place: %s forced from the inside; prints on all fours in the dust and meal; the traps empty.\n"),*Door(P));
   if(bSeen)T+=TEXT("After 01:00, inside: an upright pale figure came in at the dock and searched the rooms, listening at each shut door.\n");
   if(bLamp)T+=TEXT("The lamp on it made no difference.\n");
   if(bPassed)T+=TEXT("The observer stood still in the dark and was passed.\n");
   if(bPhoto)T+=TEXT("Photographed. Register the frame at OPS.\n");
   if(bTaken)T+=TEXT("Contact. Time unaccounted for. The observer came to at SARO.\n");
   if(bPrints)T+=TEXT("By daylight: prints on all fours, then upright heels.\n");
   T+=bFull?TEXT("Filed."):TEXT("Filed provisional. Another night after one would settle it.");
   return T;
  }
  const TCHAR* FiledFull=TEXT("Field report filed: the feed store.");
  const TCHAR* FiledPart=TEXT("Field report filed provisional: the feed store. Another night after one would settle it.");
 }
}

const TCHAR* const FS47MissionFeed::Places[FS47MissionFeed::PlaceCount]={TEXT("feed"),TEXT("sheriff")};

FS47MissionFeed::FS47MissionFeed(US47Main* Main):M(Main)
{
 if(FParse::Param(FCommandLine::Get(),TEXT("S47FeedStoreTest")))Test=MakeUnique<FS47FeedStoreTest>(Main);
}
FS47MissionFeed::~FS47MissionFeed()=default;

bool FS47MissionFeed::Enabled(){return S47MFeed::CvFeed.GetValueOnGameThread()!=0;}

FString FS47MissionFeed::PlaceFor(int32 Seed)
{
 // The doc's place first: the Feed & Seed in seven games of ten, the sheriff's substation in three.
 const float R=FS47NightRhythm::Roll(Seed,1,S47MFeed::SaltPlace);
 return Places[R<.7f?0:1];
}
FString FS47MissionFeed::PlaceId() const
{
 if(!DevPlace.IsEmpty())return DevPlace;
 return M&&M->Freeform?PlaceFor(M->Freeform->Seed()):FString(Places[0]);
}
FString FS47MissionFeed::Building() const{return S47MFeed::CfgOf(PlaceId()).Id;}
double FS47MissionFeed::TubeAt(double T)
{
 // A breath every 0.84 s (five to four seconds' worth in the voice's loop), the tube dipping to a third with each, and now and then a dead beat.
 const double Breath=.62+.38*FMath::Sin(2.*PI*T/.84);
 const double Dead=FMath::Fmod(T,3.1)<.13?.04:1.;
 return FMath::Clamp(Breath*Dead,0.,1.);
}

const FS47MissionDef& FS47MissionFeed::Def()
{
 static const FS47MissionDef D=[]
 {
  using namespace S47MFeed::Say;
  FS47MissionDef Out;Out.Id=TEXT("feedstore");Out.Title=TEXT("The feed store after dark");Out.FirstPhase=TEXT("signal");
  Out.Phases={
   {TEXT("signal"),FString(),TEXT("place"),TEXT("listen near here")},
   {TEXT("place"),FString(),TEXT("dock"),TEXT("the lock was broken here")},
   {TEXT("wait"),FString(),TEXT("place"),TEXT("after one, inside")},
   {TEXT("report"),RowReport,TEXT("saro"),TEXT("hand in the report")},
   {TEXT("done"),FString(),FString(),FString()}};
  const auto Add=[&Out](const TCHAR* Id,TArray<FString> Phases,const TCHAR* Anchor,double Radius,double Leave,double Seconds,bool bDramatic,const TCHAR* Then)->FS47MissionScene&
  {FS47MissionScene S;S.Id=Id;S.Phases=MoveTemp(Phases);S.Anchor=Anchor;S.Radius=Radius;S.Leave=Leave;S.Seconds=Seconds;S.bDramatic=bDramatic;S.Then=Then;return Out.Scenes.Add_GetRef(MoveTemp(S));};
  Add(TEXT("followup_field"),{TEXT("signal")},TEXT("place"),FollowM,FollowM+160,6,false,TEXT("place")).bOnce=true;
  Add(TEXT("followup_log"),{TEXT("signal")},TEXT("saro"),60,160,1,false,TEXT("place")).bOnce=true;
  {FS47MissionScene& S=Add(TEXT("dock"),{TEXT("place")},TEXT("dock"),DockM,40,5,false,TEXT("wait"));S.bOnce=true;S.bNightOnly=false;}
  // The wait's forewarning: inside the building after one; its end starts the visit (the owner's, StartVisit).
  Add(TEXT("watch"),{TEXT("wait")},TEXT("place"),WatchM,WatchM*2.4,ForewarnSeconds,true,TEXT(""));
  // By daylight after a visit: the prints in the meal (a record, nothing more).
  {FS47MissionScene& S=Add(TEXT("prints"),{TEXT("wait"),TEXT("report"),TEXT("done")},TEXT("dock"),12,40,3,false,TEXT(""));S.bOnce=true;S.bNightOnly=false;S.Needs={TEXT("visit")};}
  Out.LastPhase=TEXT("done");
  return Out;
 }();
 return D;
}

void FS47MissionFeed::Begin(const S47J::FObj& Saved)
{
 St.Load(Saved,Def());bOn=true;bReportArmed=false;Beat=0;bVisit=false;PendingVisitNight=0;bSig=false;SigAt=0;Stage=EStage::None;bLights=false;TubeK=0;bBodyOut=false;
}
void FS47MissionFeed::Stop()
{
 bOn=false;St.Active.Empty();St.Pending.Empty();Beat=0;bVisit=false;Stage=EStage::None;Signature(false,0,0);
 bLights=false;TubeK=0;
 for(TWeakObjectPtr<UPointLightComponent>& T:Tube)if(UPointLightComponent* L=T.Get()){L->SetIntensity(0);L->SetVisibility(false);}
 if(Body&&bBodyOut)Body->Apply(false,BodyAt,BodyYaw,HeadYaw,0,0,0,FS47PaleBody::EPose::Listen);
 bBodyOut=false;
}

// ---------------------------------------------------------------- where things are
bool FS47MissionFeed::Standing() const
{
 return M&&M->Web&&M->Player&&S47TownRemodel::On(Building())&&(M->Web->Area()==TEXT("road")||M->Web->Area()==TEXT("diner"));
}
bool FS47MissionFeed::InBuilding() const
{
 if(!Standing())return false;
 S47TownRemodel::FAccessRoom R;
 if(!S47TownRemodel::AccessRoom(Building()==TEXT("sheriff")?TEXT("Sheriff"):TEXT("Feed"),R))return false;
 const double X=M->Player->Pos.X,Z=M->Player->Pos.Z;
 return X>R.Root.X+R.X0+.1&&X<R.Root.X+R.X1-.1&&Z>R.Root.Z-R.Y1+.1&&Z<R.Root.Z-R.Y0-.1;
}
bool FS47MissionFeed::DockPoint(FVector& Out) const
{
 // just inside the door it comes in at (the contract's node on the room's side)
 TArray<S47TownRemodel::FDayNode> Ns;TArray<S47TownRemodel::FDayEdge> Es;FString MainIn;
 if(!S47TownRemodel::DayGraph(Building(),Ns,Es,MainIn))return false;
 const FString Want=FString::Printf(TEXT("%s:%s:a"),*Building(),S47MFeed::CfgOf(PlaceId()).Entry);
 for(const auto& N:Ns)if(N.Id==Want){Out=FVector(N.X,FloorAtXZ(N.X,N.Z),N.Z);return true;}
 return false;
}
bool FS47MissionFeed::DockOutside(FVector& Out) const
{
 TArray<S47TownRemodel::FDayNode> Ns;TArray<S47TownRemodel::FDayEdge> Es;FString MainIn;
 if(!S47TownRemodel::DayGraph(Building(),Ns,Es,MainIn))return false;
 const FString Door=S47MFeed::CfgOf(PlaceId()).Entry;
 const S47TownRemodel::FDayNode* A=Ns.FindByPredicate([&](const S47TownRemodel::FDayNode& N){return N.Id==FString::Printf(TEXT("%s:%s:a"),*Building(),*Door);});
 const S47TownRemodel::FDayNode* B=Ns.FindByPredicate([&](const S47TownRemodel::FDayNode& N){return N.Id==FString::Printf(TEXT("%s:%s:b"),*Building(),*Door);});
 if(!A||!B)return false;
 FVector2D Dir(B->X-A->X,B->Z-A->Z);if(Dir.Size()<.01)return false;Dir.Normalize();
 const double X=B->X+Dir.X*3,Z=B->Z+Dir.Y*3;
 Out=FVector(X,FloorAtXZ(X,Z),Z);return true;
}
bool FS47MissionFeed::RoomMid(const FString& Room,FVector& Out) const
{
 TArray<S47TownRemodel::FDayNode> Ns;TArray<S47TownRemodel::FDayEdge> Es;FString MainIn;
 if(!S47TownRemodel::DayGraph(Building(),Ns,Es,MainIn))return false;
 const FString Want=FString::Printf(TEXT("%s:%s:mid"),*Building(),*Room);
 for(const auto& N:Ns)if(N.Id==Want){Out=FVector(N.X,FloorAtXZ(N.X,N.Z),N.Z);return true;}
 FVector Spot; // no middle node (a counter stands on it): the nearest clear spot
 if(S47TownRemodel::RoomSpot(Building(),Room,Spot)){Out=FVector(Spot.X,FloorAtXZ(Spot.X,Spot.Z),Spot.Z);return true;}
 return false;
}
bool FS47MissionFeed::BackDoor(FVector& OutOutside) const
{
 // the way out that is not the way it came in: the building's other exterior doors, the one furthest from its entry
 FVector Entry;if(!DockOutside(Entry))return false;
 const TCHAR* const Ids[]={TEXT("E3"),TEXT("E1")};
 double Best=-1;bool bAny=false;
 for(const TCHAR* Id:Ids)
 {
  FVector At;if(!S47TownRemodel::DoorMiddle(Building(),Id,At))continue;
  const double D=FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Entry.X,Entry.Z));
  if(D>Best){Best=D;bAny=true;OutOutside=At;}
 }
 return bAny;
}
bool FS47MissionFeed::WatchSpot(FVector& Stand,FVector& Look) const
{
 const S47MFeed::FCfg& C=S47MFeed::CfgOf(PlaceId());
 return RoomMid(C.Second,Stand)&&S47TownRemodel::DoorMiddle(Building(),C.Entry,Look); // in the second room, looking at the door it comes in by (the fixture's framing: it cannot be missed there)
}
bool FS47MissionFeed::BodyEyeNow(FVector& Out) const
{
 if(!bVisit||!bBodyOut||!Body||!Body->Rendered())return false;
 Out=BodyAt+FVector(0,1.9,0);return true;
}
bool FS47MissionFeed::BodyClearLine() const
{
 if(!BodyShown()||!M||!M->Player)return false;
 const FVector Eye(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
 return Clear(Eye,BodyAt+FVector(0,1.4,0));
}
bool FS47MissionFeed::BodyShown() const{return bVisit&&bBodyOut&&Body&&Body->Rendered();}
double FS47MissionFeed::BodyMetres() const
{
 if(!bVisit||!bBodyOut||!M||!M->Player)return -1;
 return FVector2D::Distance(FVector2D(BodyAt.X,BodyAt.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
}
bool FS47MissionFeed::PhotoBody(FVector& OutEye,const UPrimitiveComponent*& OutMesh) const
{
 if(!bVisit||!bBodyOut||!Body||!Body->Rendered())return false;
 OutMesh=Body->Creature.Mesh.Get();if(!OutMesh)return false;
 OutEye=BodyAt+FVector(0,1.9,0);return true;
}
const TCHAR* FS47MissionFeed::NameOf(EStage S)
{
 switch(S)
 {
 case EStage::Entering:return TEXT("entering");
 case EStage::Search:return TEXT("search");
 case EStage::AtDoor:return TEXT("door");
 case EStage::Notice:return TEXT("notice");
 case EStage::Hunt:return TEXT("hunt");
 case EStage::Leaving:return TEXT("leaving");
 case EStage::Gone:return TEXT("gone");
 default:return TEXT("none");
 }
}
FString FS47MissionFeed::StageName() const{return NameOf(Stage);}
double FS47MissionFeed::FloorAtXZ(double X,double Z) const
{
 double Y=0;
 if(M&&M->Player&&S47TownRemodel::FloorAt(X,Z,M->Player->FloorY,Y))return Y;
 if(M&&M->Player&&M->Player->Floor){const double F=M->Player->Floor(X,Z);if(FMath::IsFinite(F))return F;}
 return M&&M->Player?M->Player->FloorY:0.;
}

bool FS47MissionFeed::AnchorAt(const FString& A,FVector2D& Out) const
{
 if(A==TEXT("saro")){Out=S47MFeed::SaroRoad;return true;}
 if(A==TEXT("dock"))
 {
  FVector D;
  if(DockPoint(D)){double X=0,Z=0;if(S47OpenLand::RoadOf(TEXT("road"),D.X,D.Z,X,Z)){Out=FVector2D(X,Z);return true;}}
  // (before the town stands: the event place's own door)
 }
 if(A!=TEXT("place")&&A!=TEXT("dock"))return false;
 if(M&&M->Freeform&&M->Freeform->EventPlaces)if(const FS47EventPlace* P=M->Freeform->EventPlaces->Find(PlaceId())){Out=FVector2D(P->X,P->Z);return true;}
 return false;
}
bool FS47MissionFeed::RoadPos(FVector2D& Out) const
{
 if(!M||!M->Player||!M->Web)return false;double X=0,Z=0;
 if(!S47OpenLand::RoadOf(M->Web->Area(),M->Player->Pos.X,M->Player->Pos.Z,X,Z))return false;
 Out=FVector2D(X,Z);return true;
}
bool FS47MissionFeed::Near(const FString& A,double R) const
{
 FVector2D P,At;if(!RoadPos(P)||!AnchorAt(A,At))return false;
 if(A==TEXT("saro")&&M->Web->Area()!=S47MFeed::Saro)return false;
 return FVector2D::Distance(P,At)<=R;
}
bool FS47MissionFeed::InSaroRoom() const
{
 return M&&M->Web&&M->Player&&M->Web->Area()==S47MFeed::Saro&&M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos);
}
bool FS47MissionFeed::Daylight() const
{
 if(!M||!M->Freeform)return false;const double H=FMath::Fmod(FMath::Max(0.,M->Freeform->Clock()),86400.)/3600.;return H>=6.3&&H<19.;
}

// ---------------------------------------------------------------- the step
void FS47MissionFeed::Step(double Dt)
{
 if(Test)Test->Step(Dt); // (the game test's own guards: only -S47FeedStoreTest, and only in a Freeform run)
 if(!bOn||!M||!M->Freeform||!M->Freeform->Active()||!FMath::IsFinite(Dt)||Dt<0)return;
 // s47.scen.FeedStore 0: it never opens, and one already open lies still (no rows, no mark, no scene)
 if(!Enabled()&&!bDevForced){Signature(false,0,0);return;}
 auto& Fs=*M->Freeform;
 const double Now=Fs.Clock();const double NH=S47MFeed::NightHour(Now);
 FS47MissionFacts F;F.Clock=Now;F.Night=FS47FreeformSession::NightOf(Now);F.bNight=S47MFeed::IsNight(Now);
 F.bDriving=M->World&&M->World->bDriving;
 F.bOpen=bDevForced||(Enabled()&&!Fs.InTutorial()&&Fs.RulesLive()&&Opens(Fs.Seed(),F.Night,NH));
 F.bBusy=Fs.Director&&Fs.Director->OtherDramaticHere(); // MISSION-WAIT-PLACE-20261117
 F.Near=[this](const FString& A,double R){return Near(A,R);};
 F.Gate=[this,NH,Night=F.Night](const FS47MissionScene& Sc)->bool
 {
  if(Sc.Id==TEXT("followup_log"))return LogGate(NH,Night,int32(St.Var(TEXT("openNight"),Night)));
  if(Sc.Id==TEXT("watch"))return (bDevForced||(Night>=FirstNight&&Night<=LastNight))&&WaitHour(NH,Night)&&InBuilding()&&!bVisit&&PendingVisitNight!=Night&&St.Var(TEXT("refused"))!=Night;
  if(Sc.Id==TEXT("prints"))return Daylight();
  return true;
 };
 // The nights run out: closed as it stands (a report still to hand in waits for it).
 if(!bDevForced&&!St.Phase.IsEmpty()&&F.Night>LastNight&&(St.Phase==TEXT("signal")||St.Phase==TEXT("place")||St.Phase==TEXT("wait"))&&!bVisit&&St.Active.IsEmpty())
 {
  UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: the nights are over at phase %s (night %d), closed"),*St.Phase,F.Night);
  St.Phase=TEXT("done");St.Vars.Add(TEXT("lapsed"),F.Night);Toast(S47MFeed::Say::Lapsed,6);M->RequestAutosave();
 }
 const FString PhaseWas=St.Phase;
 FString Sc;const ES47MissionStep R=S47Mission::Step(Def(),St,F,Dt,Sc);
 if(PhaseWas.IsEmpty()&&!St.Phase.IsEmpty())
 {
  St.Vars.Add(TEXT("openNight"),F.Night);
  UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: opens (night %d, %s) at %s"),F.Night,*S47MFeed::Clock(Now),*PlaceId());
  Toast(S47MFeed::Say::Opens(PlaceId()),9);
  if(M->Audio)for(int32 I=0;I<3;++I)M->Audio->Beep(61.f,.9f,.12f,float(I)*1.5f,TEXT("sine"));
  FVector2D At;
  if(M->FieldRadio&&M->FieldRadio->HearsDale()&&AnchorAt(TEXT("place"),At))M->FieldRadio->Message(FString(TEXT("DALE: "))+S47MFeed::Say::DaleOpens);
  if(Fs.Places&&FS47Places::Def(PlaceId()))Fs.Places->Hear(PlaceId());
 }
 switch(R)
 {
 case ES47MissionStep::Started:Begun(Sc);break;
 case ES47MissionStep::Ended:Ended(Sc,true);break;
 case ES47MissionStep::Interrupted:
  if(Sc==TEXT("watch"))Toast(F.bNight?S47MFeed::Say::LeftEarly:S47MFeed::Say::Dawn,5);
  Ended(Sc,false);break;
 default:break;
 }
 if(St.Active==TEXT("watch"))Forewarn(Dt);
 KeepDockOpen(Dt);
 // The signature on the walkie and the car radio near the place, while the signal leads there and the wait holds it.
 {
  FVector2D P,At;const bool bWhere=RoadPos(P)&&AnchorAt(TEXT("place"),At);const double D=bWhere?FVector2D::Distance(P,At):1e9;
  const bool bLead=St.Phase==TEXT("signal")||(St.Phase==TEXT("wait")&&WaitHour(NH,F.Night));
  const bool bHear=bLead&&D<FollowM&&((M->FieldRadio&&M->FieldRadio->HearsDale())||(F.bDriving&&M->CarRadio&&M->CarRadio->Live()));
  Signature(bHear||St.Active==TEXT("watch"),Dt,St.Active==TEXT("watch")?.6f:float(FMath::Clamp(.25+.5*(FollowM-D)/FollowM,.25,.75)));
 }
 // A completed warning can wait for another event's ground slot or rest without replaying.
 if(PendingVisitNight)
 {
  if(PendingVisitNight!=F.Night||!WaitHour(NH,F.Night)||F.bDriving||!InBuilding())PendingVisitNight=0;
  else if(!M->ModalOpen())StartVisit();
 }
 if(bVisit)StepVisit(Dt);
 // The tubes stay on through the warning, the pending visit and the visit; they go out after.
 Lights(bVisit||St.Active==TEXT("watch")||PendingVisitNight!=0,Dt);
 Voice(Dt,bVisit||St.Active==TEXT("watch"));
 Signs();
 Report();
 if(St.Phase!=PhaseWas){UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: phase %s -> %s"),*PhaseWas,*St.Phase);M->RequestAutosave();}
}

void FS47MissionFeed::KeepDockOpen(double Dt)
{
 // From the night it opens, the loading door stands open (the lock was broken from inside; the hour that closes the house would shut it).
 DockIn-=Dt;if(DockIn>0)return;DockIn=2.5;
 if(St.Phase.IsEmpty()||St.Phase==TEXT("signal")||St.Phase==TEXT("done"))return;
 if(!Standing())return;
 bool bOpen=true;const FString Door=S47MFeed::CfgOf(PlaceId()).Entry;
 if(S47TownRemodel::DoorOpen(Building(),Door,bOpen)&&!bOpen&&!(bVisit&&Stage==EStage::AtDoor))
 {
  // never shut-then-open under the player in the doorway: opening has no such risk
  S47TownRemodel::SetDoor(Building(),Door,true);
  UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: the %s door stands open again"),*Door);
 }
}

void FS47MissionFeed::Signature(bool bOnNow,double Dt,float Level)
{
 if(!bOnNow||!M||!M->Audio||!M->Freeform)
 {
  if(bSig){bSig=false;S47AlienKinds::Hush(S47MFeed::SigKey);SigAt=0;}
  return;
 }
 if(SigAt<S47AlienKinds::SignalFrom||SigAt>=S47AlienKinds::SignalFrom+S47AlienKinds::SignalSeconds-.1)SigAt=S47AlienKinds::SignalFrom;
 S47AlienKinds::Follow(M->Audio,S47MFeed::SigKey,true,SigAt,ES47AlienKind::Pale,uint32(M->Freeform->Seed())^0x50414c45u,Level>.5f?.6f:.4f);
 SigAt+=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.25):0.;
 if(!bSig){bSig=true;UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: the signature on the radio (level %.2f)"),Level);}
}

void FS47MissionFeed::Begun(const FString& Sc)
{
 UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: scene %s starts at %s"),*Sc,*S47MFeed::Clock(M->Freeform->Clock()));
 Beat=0;bTaped=false;
 if(Sc==TEXT("followup_log")&&M->Audio)for(int32 I=0;I<3;++I)M->Audio->Beep(66.f,.8f,.08f,.3f+I*1.3f,TEXT("sine"));
 if(Sc==TEXT("watch")){FVector D;if(DockOutside(D))WarnAt=FVector2D(D.X,D.Z);}
 M->RequestAutosave();
}
void FS47MissionFeed::Ended(const FString& Sc,bool bWhole)
{
 auto& Fs=*M->Freeform;
 const double Now=Fs.Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: scene %s %s at %s (phase %s)"),*Sc,bWhole?TEXT("ends"):TEXT("interrupted"),*S47MFeed::Clock(Now),*St.Phase);
 if(!bWhole){Beat=0;return;}
 const FString P=PlaceId();
 if(Sc==TEXT("followup_field")||Sc==TEXT("followup_log"))
 {
  const bool bField=Sc==TEXT("followup_field");
  FS47MissionEvidence E;E.Id=TEXT("followup");E.Kind=bField?TEXT("field"):TEXT("log");E.Night=Night;E.Clock=Now;E.Where=bField?P:FString(TEXT("saro"));St.Note(E);
  const FString Words=bField?S47MFeed::Say::Follow(P):S47MFeed::Say::Log(S47MFeed::Clock(Now),P);
  Toast(Words,8);Record(TEXT("feedstore-followup"),Words);
  if(Fs.Places&&FS47Places::Def(P))Fs.Places->Hear(P);
 }
 if(Sc==TEXT("dock"))
 {
  const bool bLater=!WaitHour(S47MFeed::NightHour(Now),Night);
  const FString Words=S47MFeed::Say::DockWords(P)+(bLater?S47MFeed::Say::DockLater:TEXT(""));
  Toast(Words,10);
  if(Record(TEXT("feedstore-dock"),S47MFeed::Say::GroundRecord(P)))Fs.TagEvidence(TEXT("feedstore-dock"),S47Dossier::EKind::Low,S47Dossier::EType::Ground,Night);
 }
 if(Sc==TEXT("watch"))PendingVisitNight=Night;
 if(Sc==TEXT("prints"))
 {
  if(Record(TEXT("feedstore-prints"),S47MFeed::Say::Prints))
  {
   Fs.TagEvidence(TEXT("feedstore-prints"),S47Dossier::EKind::Low,S47Dossier::EType::Ground,Night);
   Toast(S47MFeed::Say::Prints,8);
  }
 }
 Beat=0;M->RequestAutosave();
}

// ---------------------------------------------------------------- the forewarning
void FS47MissionFeed::Forewarn(double Dt)
{
 // Theatrical and plain: the tube light comes on by itself and buzzes, a dry breath behind the wall in time with it, the smell of
 // scorched feed. Then the visit (Ended: StartVisit).
 (void)Dt;
 const double T=St.ActiveAge;
 if(Beat<1&&T>=.2)
 {
  Beat=1;
  if(M->Audio){M->Audio->Beep(100.f,1.6f,.05f,0,TEXT("square"));M->Audio->Beep(50.f,2.4f,.16f,.1f,TEXT("sine"));}
  Toast(S47MFeed::Say::TubeOn,6);
  S47TownRemodel::SetGroupFlicker(Building(),TEXT("night"),TEXT("tube"),ForewarnSeconds+2);
  UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: forewarning, the tube light comes on by itself"));
 }
 if(Beat<2&&T>=3.6)
 {
  Beat=2;
  Toast(S47MFeed::Say::Breath,6);
  UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: forewarning, the breath behind the wall"));
 }
 if(Beat<3&&T>=7.0)
 {
  Beat=3;Toast(S47MFeed::Say::Scorch,5);
  if(M->Audio&&M->Audio->Night.IsValid())M->Audio->Night->Hush(5,.05,.8,2.5);
  // ANIMALS: the mice are gone (its file's box), found with the nose and the traps
  if(Record(TEXT("feedstore-mice"),FString::Printf(TEXT("At %s, in %s: %s"),*S47MFeed::Clock(M->Freeform->Clock()),*S47MFeed::Say::Where(PlaceId()),*S47MFeed::Say::Mice(PlaceId()))))
   M->Freeform->TagEvidence(TEXT("feedstore-mice"),S47Dossier::EKind::Low,S47Dossier::EType::Animals,FS47FreeformSession::NightOf(M->Freeform->Clock()));
 }
 // The recorder running through it keeps the breath (TAPE), once.
 if(!bTaped&&M->Freeform->Tape&&M->Freeform->Tape->Recording()&&T>=3.6)
 {
  bTaped=true;const FString K=TEXT("feedstore-tape");
  if(Record(K,S47MFeed::Say::TapeRecord(S47MFeed::Clock(M->Freeform->Clock()))))M->Freeform->TagEvidence(K,S47Dossier::EKind::Low,S47Dossier::EType::Tape,FS47FreeformSession::NightOf(M->Freeform->Clock()));
 }
}

// ---------------------------------------------------------------- the light and the voice
void FS47MissionFeed::Lights(bool bOnNow,double Dt)
{
 if(!M||!M->Web||!Standing()){TubeK=0;for(TWeakObjectPtr<UPointLightComponent>& T:Tube)if(UPointLightComponent* L=T.Get()){L->SetIntensity(0);L->SetVisibility(false);}return;}
 const double Want=bOnNow?1.:0.;
 const double Rate=bOnNow?1.6:.9;
 TubeK=Want>TubeK?FMath::Min(Want,TubeK+Rate*Dt):FMath::Max(Want,TubeK-Rate*Dt);
 if(TubeK<=.005&&!bOnNow){for(TWeakObjectPtr<UPointLightComponent>& T:Tube)if(UPointLightComponent* L=T.Get()){L->SetIntensity(0);L->SetVisibility(false);}bLights=false;return;}
 TubeT+=FMath::Clamp(Dt,0.,.25);
 const TCHAR* Rooms[2]={S47MFeed::CfgOf(PlaceId()).Main,S47MFeed::CfgOf(PlaceId()).Second};
 const double Dip=TubeAt(TubeT);
 for(int32 I=0;I<2;++I)
 {
  FVector Mid;if(!RoomMid(Rooms[I],Mid))continue;
  UPointLightComponent* L=Tube[I].Get();
  if(!L)
  {
   L=NewObject<UPointLightComponent>(M->Web.Get(),*FString::Printf(TEXT("S47FeedTube%d"),I));
   L->SetupAttachment(M->Web->GetRootComponent());L->SetMobility(EComponentMobility::Movable);L->RegisterComponent();
   L->SetIntensityUnits(ELightUnits::Candelas);L->SetCastShadows(true);L->SetAttenuationRadius(1150.f);L->SetLightColor(FLinearColor(.80f,.95f,.88f));
   L->SetVolumetricScatteringIntensity(2.f);
   Tube[I]=L;
  }
  L->SetWorldLocation(S47Three::ToUE(Mid+FVector(0,2.8,0)));
  // the bay's tube is the dimmer; both flare when it notices
  const double Base=I==0?70.:48.;
  L->SetIntensity(float(Base*TubeK*Dip*(1.+FlareK*1.6)));L->SetVisibility(true);
 }
 FlareK=FMath::Max(0.,FlareK-Dt*2.2);
 if(!bLights){bLights=true;UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: the tube lights come on in the %s and the %s"),Rooms[0],Rooms[1]);}
 // the buzz under it: a mains hum in short beeps, in time with the breath's dips
 BuzzIn-=Dt;
 if(BuzzIn<=0&&M->Audio&&TubeK>.3){BuzzIn=.55;M->Audio->Beep(100.f,.6f,float(.022*Dip),0,TEXT("square"));}
}
void FS47MissionFeed::Flare(){FlareK=1;}

void FS47MissionFeed::Voice(double Dt,bool bBodies)
{
 if(!M||!M->Audio||!M->Player)return;
 if(!bBodies&&!bVoiceOn)return;
 if(!Voices)Voices=MakeUnique<FS47AlienVoices>();
 TArray<FS47AlienVoices::FBody> List;
 if(bBodies)
 {
  FS47AlienVoices::FBody B;B.Who=ES47Appearance::Hunter;
  if(bVisit&&bBodyOut&&Stage!=EStage::Gone){B.At=BodyAt+FVector(0,1.2,0);B.bHunting=Stage==EStage::Hunt||Stage==EStage::Notice;List.Add(B);}
  else if(!bVisit){B.At=FVector(WarnAt.X,M->Player->FloorY+1.2,WarnAt.Y);List.Add(B);}
 }
 bVoiceOn=List.Num()>0;
 const FVector Eye(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
 Voices->Step(M->Audio.Get(),Eye,List,Dt,M->ModalOpen());
}

void FS47MissionFeed::Sound(const TCHAR* Id,const TCHAR* Old,const FVector& At,float Gain) const
{
 if(!M||!M->Audio)return;
 FS47Sound S;S.Gain=Gain;S.At=At;
 M->Audio->Sfx(M->Audio->Or(Id,Old),S);
}

// ---------------------------------------------------------------- the walk
bool FS47MissionFeed::BuildGraph()
{
 Nodes.Reset();Adj.Reset();
 TArray<S47TownRemodel::FDayNode> Ns;TArray<S47TownRemodel::FDayEdge> Es;FString MainIn;
 if(!S47TownRemodel::DayGraph(Building(),Ns,Es,MainIn)||Ns.Num()<4)return false;
 TMap<FString,int32> Index;
 for(const auto& N:Ns)
 {
  FNode K;K.Id=N.Id;K.P=FVector2D(N.X,N.Z);
  TArray<FString> Parts;N.Id.ParseIntoArray(Parts,TEXT(":"));
  if(Parts.Num()>=3){K.bMid=Parts[2]==TEXT("mid");K.bDoor=!K.bMid;if(K.bMid)K.Room=Parts[1];else K.Door=Parts[1];}
  Index.Add(N.Id,Nodes.Add(K));
 }
 Adj.SetNum(Nodes.Num());
 for(const auto& E:Es)
 {
  const int32* A=Index.Find(E.A);const int32* B=Index.Find(E.B);
  if(!A||!B||*A==*B)continue;
  Adj[*A].AddUnique(*B);Adj[*B].AddUnique(*A);
 }
 return true;
}
int32 FS47MissionFeed::NearestNode(const FVector2D& P,bool bMidOnly) const
{
 int32 Best=INDEX_NONE;double D=1e18;
 for(int32 I=0;I<Nodes.Num();++I)
 {
  if(bMidOnly&&!Nodes[I].bMid)continue;
  const double K=FVector2D::DistSquared(P,Nodes[I].P);
  if(K<D){D=K;Best=I;}
 }
 return Best;
}
bool FS47MissionFeed::Route(int32 From,int32 To,TArray<int32>& Out) const
{
 Out.Reset();
 if(!Nodes.IsValidIndex(From)||!Nodes.IsValidIndex(To))return false;
 TArray<double> Dist;Dist.Init(1e18,Nodes.Num());TArray<int32> Prev;Prev.Init(INDEX_NONE,Nodes.Num());TArray<bool> Done;Done.Init(false,Nodes.Num());
 Dist[From]=0;
 for(int32 Round=0;Round<Nodes.Num();++Round)
 {
  int32 U=INDEX_NONE;double Best=1e18;
  for(int32 I=0;I<Nodes.Num();++I)if(!Done[I]&&Dist[I]<Best){Best=Dist[I];U=I;}
  if(U==INDEX_NONE)break;
  Done[U]=true;if(U==To)break;
  for(const int32 V:Adj[U])
  {
   const double W=Dist[U]+FVector2D::Distance(Nodes[U].P,Nodes[V].P);
   if(W<Dist[V]){Dist[V]=W;Prev[V]=U;}
  }
 }
 if(Dist[To]>=1e17)return false;
 for(int32 At=To;At!=INDEX_NONE;At=Prev[At])Out.Insert(At,0);
 return Out.Num()>0&&Out[0]==From;
}
bool FS47MissionFeed::DoorBetween(int32 A,int32 B,FString& DoorId) const
{
 if(!Nodes.IsValidIndex(A)||!Nodes.IsValidIndex(B))return false;
 if(!Nodes[A].bDoor||!Nodes[B].bDoor||Nodes[A].Door!=Nodes[B].Door)return false;
 DoorId=Nodes[A].Door;return true;
}
void FS47MissionFeed::RepathTo(int32 ToNode)
{
 if(!Nodes.IsValidIndex(ToNode))return;
 // From the node it is heading for (it keeps going to it first), else the nearest.
 const int32 From=Path.IsValidIndex(PathAt)?Path[PathAt]:NearestNode(FVector2D(BodyAt.X,BodyAt.Z));
 TArray<int32> New;
 if(!Route(From,ToNode,New))return;
 Path=New;PathAt=0;bEdgeChecked=false;
}
int32 FS47MissionFeed::NextRoomTarget() const
{
 // The nearest room of the building it has not yet looked in, by the way there.
 const int32 From=Path.Num()>0?Path.Last():NearestNode(FVector2D(BodyAt.X,BodyAt.Z));
 int32 Best=INDEX_NONE;double BestLen=1e18;
 for(int32 I=0;I<Nodes.Num();++I)
 {
  if(!Nodes[I].bMid||Visited.Contains(Nodes[I].Room))continue;
  TArray<int32> P;if(!Route(From,I,P))continue;
  double Len=0;for(int32 K=1;K<P.Num();++K)Len+=FVector2D::Distance(Nodes[P[K-1]].P,Nodes[P[K]].P);
  if(Len<BestLen){BestLen=Len;Best=I;}
 }
 return Best;
}

bool FS47MissionFeed::Clear(const FVector& A,const FVector& B) const
{
 if(!M||!M->Web||!M->Web->GetWorld())return true;
 FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47FeedSight),true);
 return !M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(A),S47Three::ToUE(B),ECC_Visibility,Q);
}
bool FS47MissionFeed::Sees(double& OutDist) const
{
 OutDist=1e9;
 if(!bBodyOut||!M||!M->Player)return false;
 const FVector Eye(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
 const FVector Head=BodyAt+FVector(0,1.75,0);
 const double DX=Eye.X-BodyAt.X,DZ=Eye.Z-BodyAt.Z;OutDist=FMath::Sqrt(DX*DX+DZ*DZ);
 // in front of it: within 85 degrees of the way it faces (its head turns on its own; reach is all round)
 const double Ang=FMath::Abs(FMath::UnwindRadians(FMath::Atan2(DZ,DX)-HeadYaw));
 if(OutDist>ReachM+.6&&Ang>FMath::DegreesToRadians(85.))return false;
 // lit: the lamp is on, or the player stands under one of the tubes it has lit
 const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
 bool bTube=false;
 if(TubeK>.3)for(const TCHAR* R:{S47MFeed::CfgOf(PlaceId()).Main,S47MFeed::CfgOf(PlaceId()).Second})
 {FVector Mid;if(RoomMid(R,Mid)&&FVector2D::Distance(FVector2D(Mid.X,Mid.Z),FVector2D(Eye.X,Eye.Z))<4.5)bTube=true;}
 // SCEN-SNEAK-20261201 (s47.scen.Sneak): a dark body low at a creep it makes out from nearer (SightFor); lit, as before
 const bool bLitNow=bLamp||bTube;
 if(OutDist>SightFor(bLitNow,S47Sneak::ScenSeen(M->Player->Sneak(),bLitNow,PlayerSpeed,S47Sneak::ScenOn())))return false;
 return Clear(Head,Eye);
}
bool FS47MissionFeed::Hears() const
{
 if(!bBodyOut||!M||!M->Player)return false;
 const double D=FVector2D::Distance(FVector2D(BodyAt.X,BodyAt.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
 // SCEN-SNEAK-20261201 (s47.scen.Sneak): softer feet low (HearFor, the shared ears' share); standing or the rule off as before
 const double HeardK=S47Sneak::ScenHeard(M->Player->Sneak(),PlayerSpeed,S47Sneak::ScenOn());
 return (D<HearFor(HearM,HeardK)&&PlayerSpeed>2.6)||(D<HearFor(StepHearM,HeardK)&&PlayerSpeed>StepHearMps);
}

void FS47MissionFeed::SetStage(EStage S)
{
 if(Stage==S)return;
 UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: stage %s -> %s at %.1f s (the body %.1f m from the player)"),NameOf(Stage),NameOf(S),VisitT,BodyMetres());
 Stage=S;StageT=0;
}
void FS47MissionFeed::Face(double Dt,const FVector2D& Toward,double Rate)
{
 const double Want=FMath::Atan2(Toward.Y-BodyAt.Z,Toward.X-BodyAt.X);
 const double Dif=FMath::UnwindRadians(Want-BodyYaw);
 BodyYaw=FMath::UnwindRadians(BodyYaw+FMath::Clamp(Dif,-Rate*Dt,Rate*Dt));
}
void FS47MissionFeed::Walk(double Dt,double Mps)
{
 Speed=0;
 if(!Path.IsValidIndex(PathAt))return;
 // The edge it is about to walk: a shut door on it stops it there (it listens, then it opens it).
 if(!bEdgeChecked&&PathAt>0)
 {
  bEdgeChecked=true;FString Door;
  if(DoorBetween(Path[PathAt-1],Path[PathAt],Door))
  {
   bool bOpen=true;
   if(S47TownRemodel::DoorOpen(Building(),Door,bOpen)&&!bOpen)
   {
    DoorHeld=Door;DoorHold=Stage==EStage::Hunt?DoorHuntSeconds:DoorSearchSeconds;StageBeforeDoor=Stage;bDoorOpened=false;
    SetStage(EStage::AtDoor);
    FVector At;if(S47TownRemodel::DoorMiddle(Building(),Door,At)){Sound(TEXT("door_latch"),TEXT("switch"),At,.7f);}
    return;
   }
  }
 }
 else if(PathAt==0)bEdgeChecked=true;
 const FNode& N=Nodes[Path[PathAt]];
 const FVector2D Cur(BodyAt.X,BodyAt.Z);
 const FVector2D To=N.P-Cur;const double D=To.Size();
 if(D<.18){++PathAt;bEdgeChecked=false;return;}
 Face(Dt,N.P,3.4);
 // it walks the way it faces, once it faces near enough that no one sees it slide
 if(FMath::Abs(FMath::UnwindRadians(FMath::Atan2(To.Y,To.X)-BodyYaw))>1.1)return;
 const double Step=FMath::Min(D,Mps*Dt);
 const FVector2D Dir=To/D;
 BodyAt.X+=Dir.X*Step;BodyAt.Z+=Dir.Y*Step;BodyAt.Y=FloorAtXZ(BodyAt.X,BodyAt.Z);
 Speed=Mps;Walked+=Step;
 HeadYaw=BodyYaw;
}

bool FS47MissionFeed::BuildBody()
{
 if(!M||!M->Web)return false;
 if(Body&&Body->bBuilt&&!Body->RootComp.IsValid())Body.Reset(); // its world went
 if(!Body)
 {
  Body=MakeShared<FS47PaleBody>();Body->CreatureAsset=S47KindBody::Pale;Body->bCollide=false;
 }
 if(!Body->bBuilt&&!Body->Build(M->Web.Get(),TEXT("#root"),TEXT("FeedPale")))return false;
 return Body->Creature.Ready();
}
void FS47MissionFeed::HideBody()
{
 if(Body&&Body->bBuilt)Body->Apply(false,BodyAt,BodyYaw,HeadYaw,0,0,0,FS47PaleBody::EPose::Listen);
 bBodyOut=false;
}
void FS47MissionFeed::Apply(double Dt)
{
 (void)Dt;
 if(!Body||!Body->bBuilt)return;
 const bool bMoving=Speed>.05;
 Body->Act=Stage==EStage::Notice?ES47Clip::Angry:Stage==EStage::AtDoor&&DoorHold>0?ES47Clip::Frustrated:ES47Clip::Num;
 Body->Stand=ES47Clip::Num;
 const FS47PaleBody::EPose Pose=!bMoving?FS47PaleBody::EPose::Listen:Stage==EStage::Hunt?FS47PaleBody::EPose::Chase:FS47PaleBody::EPose::Walk;
 Body->Apply(bBodyOut&&Stage!=EStage::Gone,BodyAt,BodyYaw,HeadYaw,bMoving?(Stage==EStage::Hunt?1.0:.8):0.,VisitT*3,VisitT,Pose);
}

// ---------------------------------------------------------------- the visit
void FS47MissionFeed::StartVisit()
{
 auto& Fs=*M->Freeform;
 const int32 Night=FS47FreeformSession::NightOf(Fs.Clock());
 if(!M->Player||!Standing()||!InBuilding()){PendingVisitNight=0;UE_LOG(LogS47MissionFeed,Warning,TEXT("S47 mission feedstore: no visit (the building does not stand, or the player is not in it)"));return;}
 if(M->Rhythm&&Fs.RulesLive())
 {
  FS47RhythmNow Rhythm=M->Rhythm->ReadNow();Rhythm.bNearForced=bDevForced;
  const FS47Verdict Verdict=M->Rhythm->May(TEXT("field_visit"),Rhythm);
  if(!Verdict.bMay&&(Verdict.Why==TEXT("rest")||Verdict.Why==TEXT("spacing")||Verdict.Why.ToString().StartsWith(TEXT("slot_taken:"))||(Verdict.Why==TEXT("outside_hours")&&Verdict.Detail.Contains(TEXT("not yet")))))return; // (their hours open later than one: the wait goes on, it is not a refusal)
 }
 PendingVisitNight=0;
 // Refused tonight by the rhythm (a danger had tonight, or a taking under way), or no body to show: the wait comes again another night.
 const auto Refuse=[&](const TCHAR* Why)
 {
  St.Vars.Add(TEXT("refused"),Night);Toast(S47MFeed::Say::Refused,6);
  UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: the visit is refused tonight (night %d): %s"),Night,Why);
 };
 if(!Fs.Taken||Fs.Taken->Busy()||!BuildBody()||!BuildGraph()){Refuse(TEXT("no body, no walk, or a taking under way"));return;}
 if(M->Rhythm&&!M->Rhythm->Allow(TEXT("field_visit"),NAME_None,bDevForced)){Refuse(TEXT("the rhythm"));return;}
 if(M->Rhythm)M->Rhythm->Began(TEXT("field_visit"));
 // Where it comes in: outside the door, three metres off.
 FVector Out;
 if(!DockOutside(Out)){if(M->Rhythm)M->Rhythm->Ended(TEXT("field_visit"));Refuse(TEXT("no door to come in at"));return;}
 BodyAt=Out;BodyYaw=0;HeadYaw=0;Speed=0;Walked=0;bBodyOut=true;
 const FString Entry=S47MFeed::CfgOf(PlaceId()).Entry;
 const int32 B=Nodes.IndexOfByPredicate([&](const FNode& K){return K.Id==FString::Printf(TEXT("%s:%s:b"),*Building(),*Entry);});
 const int32 A=Nodes.IndexOfByPredicate([&](const FNode& K){return K.Id==FString::Printf(TEXT("%s:%s:a"),*Building(),*Entry);});
 if(B==INDEX_NONE||A==INDEX_NONE){if(M->Rhythm)M->Rhythm->Ended(TEXT("field_visit"));bBodyOut=false;Refuse(TEXT("no door node"));return;}
 // Facing in, toward the node inside.
 BodyYaw=HeadYaw=FMath::Atan2(Nodes[A].P.Y-BodyAt.Z,Nodes[A].P.X-BodyAt.X);
 LastKnown=FVector2D(M->Player->Pos.X,M->Player->Pos.Z);
 Visited.Reset();RoomsLooked=0;Path.Reset();PathAt=0;bEdgeChecked=false;
 // Its way: out-node, in-node, then toward where the player was sure to be.
 const int32 Dest=NearestNode(LastKnown);
 TArray<int32> Inside;Route(A,Dest,Inside);
 Path.Add(B);Path.Append(Inside.Num()>0?Inside:TArray<int32>{A});
 bVisit=true;Stage=EStage::Entering;StageT=0;VisitT=0;LastSensed=0;FlareK=0;
 bSeenNow=bLampTold=bNoticed=bTookNow=bPlayerWas=false;bTaped=false;DoorHold=0;DoorHeld.Empty();LostFor=0;
 VisitNight=Night;St.Vars.Add(TEXT("visitNight"),Night);
 Note(TEXT("visit"),TEXT("field"),PlaceId());
 Toast(S47MFeed::Say::Entered(PlaceId()),6);
 Sound(TEXT("door_latch"),TEXT("switch"),FVector(Out.X,Out.Y+1,Out.Z),.8f);
 UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: the visit begins, the body comes in at %s from %.1f m, to look near %.0f %.0f (night %d)"),*Entry,BodyMetres(),LastKnown.X,LastKnown.Y,Night);
 M->RequestAutosave();
}

void FS47MissionFeed::StepVisit(double Dt)
{
 auto& Fs=*M->Freeform;
 if(!M->Player||!M->Web||!Body||!Body->RootComp.IsValid()||!Standing()||Nodes.Num()<4){VisitOver(false);return;}
 const double NH=S47MFeed::NightHour(Fs.Clock());
 VisitT+=Dt;StageT+=Dt;
 // What the player does: how fast they move (a placement is not a run), where they stand.
 const FVector Pl(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 {
  double V=bPlayerWas&&Dt>1e-4?FVector2D::Distance(FVector2D(Pl.X,Pl.Z),FVector2D(PlayerWas.X,PlayerWas.Z))/Dt:0.;
  if(V>12)V=0;
  PlayerSpeed=V;PlayerWas=Pl;bPlayerWas=true;
 }
 const bool bInside=InBuilding();
 const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
 const auto Tk=Fs.Taken;
 if(Tk&&(Tk->Stage()==FS47Taken::EStage::Lift||Tk->Stage()==FS47Taken::EStage::Away)&&!bTookNow){bTookNow=true;}
 if(bTookNow){VisitOver(true);return;}
 if(Tk&&Tk->Busy()&&Stage!=EStage::Gone){VisitOver(false);return;} // another meeting's taking: this one gives way
 double Dist=0;
 const bool bSees=Stage!=EStage::Gone&&Sees(Dist);
 const bool bHears=!bSees&&Hears();
 if(bSees||bHears){LastKnown=FVector2D(Pl.X,Pl.Z);LastSensed=VisitT;LostFor=0;}else LostFor+=Dt;
 const FString Now=S47MFeed::Clock(Fs.Clock());
 const FString Key=FString::Printf(TEXT("feedstore-seen_d%d"),VisitNight);
 // Seen by the player: drawn, in front of them, in the clear, near enough to read (the sign).
 if(!bSeenNow&&Body->Rendered()&&bBodyOut)
 {
  const FVector Eye(Pl.X,Pl.Y+M->Player->Eye,Pl.Z);
  const double DX=BodyAt.X-Eye.X,DZ=BodyAt.Z-Eye.Z;const double D2=FMath::Sqrt(DX*DX+DZ*DZ);
  const double Ang=FMath::Abs(FMath::UnwindRadians(FMath::Atan2(-DX,-DZ)-M->Player->Yaw));
  if(D2<=22&&Ang<FMath::DegreesToRadians(48.)&&Clear(Eye,BodyAt+FVector(0,1.4,0)))
  {
   bSeenNow=true;Note(TEXT("seen"),TEXT("field"),PlaceId());
   Thought(S47MFeed::Say::Seen,5);
   if(Record(Key,S47MFeed::Say::SeenRecord(Now,PlaceId(),D2)))Fs.TagEvidence(Key,S47Dossier::EKind::Low,S47Dossier::EType::Shape,VisitNight);
   UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: seen, %.1f m off, stage %s"),D2,*StageName());
  }
 }
 // The lamp on it: it does not stop (its file's LAMP box).
 if(bLamp&&bSeenNow&&!bLampTold&&Dist<20&&(Stage==EStage::Hunt||Stage==EStage::Notice||Stage==EStage::Search))
 {
  const double Ang=FMath::Abs(FMath::UnwindRadians(FMath::Atan2(-(BodyAt.X-Pl.X),-(BodyAt.Z-Pl.Z))-M->Player->Yaw));
  if(Ang<FMath::DegreesToRadians(24.)&&Body->Rendered())
  {
   bLampTold=true;Thought(S47MFeed::Say::LampNo,5,true);Note(TEXT("lamp"),TEXT("field"),PlaceId());
   if(Record(TEXT("feedstore-lamp"),S47MFeed::Say::LampRecord(Now)))Fs.TagEvidence(TEXT("feedstore-lamp"),S47Dossier::EKind::Low,S47Dossier::EType::Lamp,VisitNight);
  }
 }
 // The visit ends of itself: too long, dawn, or the player outside the roof a while (nothing follows outside).
 if(Stage!=EStage::Leaving&&Stage!=EStage::Gone)
 {
  if(VisitT>VisitMaxSeconds||NH>=UntilHour)SetStage(EStage::Leaving);
  else if(!bInside){OutsideFor+=Dt;if(OutsideFor>2.5)SetStage(EStage::Leaving);}
  else OutsideFor=0;
 }
 switch(Stage)
 {
 case EStage::Entering:
 case EStage::Search:
 {
  if(bSees&&Stage!=EStage::Gone)
  {
   if(!bNoticed){bNoticed=true;Flare();SetStage(EStage::Notice);Toast(S47MFeed::Say::Notice,4);Sound(TEXT("thudSoft"),TEXT("switch"),BodyAt+FVector(0,1,0),.7f);break;}
   SetStage(EStage::Hunt);RepathIn=0;break;
  }
  if(bHears&&Stage==EStage::Search){RepathTo(NearestNode(LastKnown));}
  if(Stage==EStage::Entering&&PathAt>=2)SetStage(EStage::Search);
  // Standing and listening in a room, head turning slowly
  if(ScanLeft>0)
  {
   ScanLeft-=Dt;Speed=0;HeadYaw=BodyYaw+FMath::Sin(VisitT*1.4)*.95;
   if(ScanLeft<=0){const int32 T=NextRoomTarget();if(T!=INDEX_NONE)RepathTo(T);else SetStage(EStage::Leaving);}
   break;
  }
  Walk(Dt,WalkMps);
  if(Stage==EStage::AtDoor)break;
  if(Stage==EStage::Search&&!Path.IsValidIndex(PathAt))
  {
   // arrived: it looks round this room, listening, before it chooses the next
   const int32 Here=NearestNode(FVector2D(BodyAt.X,BodyAt.Z),true);
   if(Nodes.IsValidIndex(Here))Visited.Add(Nodes[Here].Room);
   ++RoomsLooked;ScanLeft=ScanSeconds;
   if(RoomsLooked>=MaxRooms||(VisitT-LastSensed>GiveUpSeconds&&RoomsLooked>=2))SetStage(EStage::Leaving);
  }
  break;
 }
 case EStage::AtDoor:
 {
  Speed=0;DoorHold-=Dt;
  // it stands at the shut door facing it, head cocked, and listens; then the handle turns
  FVector At;if(S47TownRemodel::DoorMiddle(Building(),DoorHeld,At))Face(Dt,FVector2D(At.X,At.Z),3.4);
  HeadYaw=BodyYaw+FMath::Sin(VisitT*2.1)*.35;
  if(!bDoorOpened&&DoorHold<=0)
  {
   bDoorOpened=true;S47TownRemodel::SetDoor(Building(),DoorHeld,true);
   if(S47TownRemodel::DoorMiddle(Building(),DoorHeld,At))Sound(TEXT("door_latch"),TEXT("switch"),At,.9f);
   Thought(S47MFeed::Say::Opens2,3);
   if(St.Has(TEXT("seen")))Fs.AppendFinding(Key,S47MFeed::Say::OpensRecord);
   SetStage(StageBeforeDoor==EStage::AtDoor?EStage::Search:StageBeforeDoor);
   bEdgeChecked=true;
  }
  else if(DoorHold>0&&DoorHold<DoorSearchSeconds-.2&&!bDoorTold&&S47TownRemodel::DoorMiddle(Building(),DoorHeld,At)){bDoorTold=true;Toast(S47MFeed::Say::Listens,4);}
  break;
 }
 case EStage::Notice:
 {
  Speed=0;Face(Dt,LastKnown,6.);HeadYaw=FMath::Atan2(LastKnown.Y-BodyAt.Z,LastKnown.X-BodyAt.X);
  if(StageT>=NoticeSeconds){SetStage(EStage::Hunt);RepathIn=0;}
  break;
 }
 case EStage::Hunt:
 {
  // To the player, door by door. Lost for a while: back to looking where it last knew.
  if(LostFor>3.5){SetStage(EStage::Search);RepathTo(NearestNode(LastKnown));break;}
  RepathIn-=Dt;
  if(RepathIn<=0){RepathIn=.55;RepathTo(NearestNode(LastKnown));}
  const double D2=FVector2D::Distance(FVector2D(BodyAt.X,BodyAt.Z),FVector2D(Pl.X,Pl.Z));
  if(bSees&&D2<=ReachM)
  {
   // Reached: the taking asks the gate (TakeNow), or it is a scare and nobody is taken.
   Speed=0;
   bool bTook=false;
   if(!bNoTake&&Tk&&!Tk->Busy())bTook=Tk->TakeNow(ES47Taker::Crab,S47MFeed::CfgOf(PlaceId()).Title,bDevForced);
   if(bTook){bTookNow=true;Note(TEXT("taken"),TEXT("field"),PlaceId());HideBody();VisitOver(true);return;}
   Toast(S47MFeed::Say::Scare,5);Note(TEXT("scare"),TEXT("field"),PlaceId());
   SetStage(EStage::Leaving);break;
  }
  // The last two metres straight at the player when nothing stands in the way, else the graph.
  if(bSees&&D2<2.6&&!S47TownRemodel::Held(Pl.X,Pl.Z,.1))
  {
   Face(Dt,FVector2D(Pl.X,Pl.Z),5.);
   const FVector2D To=FVector2D(Pl.X,Pl.Z)-FVector2D(BodyAt.X,BodyAt.Z);
   if(To.Size()>.05){const FVector2D Dir=To/To.Size();const double Step=FMath::Min(To.Size(),HuntMps*Dt);BodyAt.X+=Dir.X*Step;BodyAt.Z+=Dir.Y*Step;BodyAt.Y=FloorAtXZ(BodyAt.X,BodyAt.Z);Speed=HuntMps;HeadYaw=BodyYaw;}
  }
  else Walk(Dt,HuntMps);
  break;
 }
 case EStage::Leaving:
 {
  // Out the way it came (the nearest exterior door), and it stays out; nothing follows the player outside.
  if(!bLeaveSet)
  {
   bLeaveSet=true;
   const FString Entry=S47MFeed::CfgOf(PlaceId()).Entry;
   const int32 Out=Nodes.IndexOfByPredicate([&](const FNode& K){return K.Id==FString::Printf(TEXT("%s:%s:b"),*Building(),*Entry);});
   if(Out!=INDEX_NONE){RepathTo(Out);if(Path.Num()==0){Path.Add(Out);PathAt=0;}}
   else{SetStage(EStage::Gone);}
  }
  Walk(Dt,WalkMps*1.25);
  if(Stage==EStage::AtDoor)break;
  if(!Path.IsValidIndex(PathAt))SetStage(EStage::Gone);
  break;
 }
 case EStage::Gone:
 {
  HideBody();VisitOver(false);return;
 }
 default:break;
 }
 Apply(Dt);
}

void FS47MissionFeed::VisitOver(bool bTaken)
{
 auto& Fs=*M->Freeform;
 const bool bWasOn=bVisit;
 bVisit=false;HideBody();Stage=EStage::None;bLeaveSet=false;ScanLeft=0;bDoorTold=false;OutsideFor=0;
 if(!bWasOn)return;
 if(M->Rhythm)M->Rhythm->Ended(TEXT("field_visit"));
 const bool bSeen=bSeenNow; // this visit's own (the saved evidence carries over from earlier nights)
 // Survived the night with it seen: it was got out of (hidden from, shut out, left behind at the door).
 if(bSeen&&!bTaken){Note(TEXT("gotout"),TEXT("field"),PlaceId());Toast(S47MFeed::Say::Left,6);}
 if(bTaken)Note(TEXT("taken"),TEXT("field"),PlaceId());
 else if(bSeen&&!bLampTold&&RoomsLooked>=1&&!bNoticed&&Fs.HasFinding(FString::Printf(TEXT("feedstore-seen_d%d"),VisitNight)))
 {
  // seen, never seen back: it passed
  const FString K=TEXT("feedstore-passed");
  if(Record(K,S47MFeed::Say::PassedRecord(S47MFeed::Clock(Fs.Clock()))))Fs.TagEvidence(K,S47Dossier::EKind::Low,S47Dossier::EType::Shape,VisitNight);
  Toast(S47MFeed::Say::Passed,5);
 }
 const bool bPhoto=Photographed(VisitNight);
 if(bPhoto)Note(TEXT("photo"),TEXT("photo"),PlaceId());
 const int32 Level=FileAs(bPhoto,bSeen,bSeen&&!bTaken,bTaken);
 UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: the visit is over (seen %d, noticed %d, lamp %d, photo %d, taken %d, rooms %d, %.0f s): files as %d"),bSeen,bNoticed,bLampTold,bPhoto,bTaken,RoomsLooked,VisitT,Level);
 if(Level>0&&St.Phase==TEXT("wait"))St.Phase=TEXT("report");
 else if(Level==0&&!bTaken)Toast(S47MFeed::Say::Nothing,6);
 M->RequestAutosave();
}

bool FS47MissionFeed::Photographed(int32 FromNight) const
{
 // The camera's claim on the pale figure's body (FS47FreeformDirector: strange.pale.n<night>), on a night this mission had a visit.
 if(!M||!M->Freeform||!M->Freeform->Director||FromNight<=0)return false;
 for(const auto& C:M->Freeform->Director->PhotoClaims())
  for(int32 N=FromNight;N<=FromNight+1;++N)if(C.Id==FString::Printf(TEXT("strange.pale.n%d"),N))return true;
 return false;
}

void FS47MissionFeed::Signs()
{
 // GROUND/ANIMALS found with the nose and the feet inside, once the place is known: the mice are gone (the forewarning keeps it as well).
 auto& Fs=*M->Freeform;
 if(St.Phase.IsEmpty()||St.Phase==TEXT("signal")||Fs.HasFinding(TEXT("feedstore-mice"))||St.Active==TEXT("watch")||bVisit)return;
 if(!InBuilding())return;
 if(Record(TEXT("feedstore-mice"),FString::Printf(TEXT("At %s, in %s: %s"),*S47MFeed::Clock(Fs.Clock()),*S47MFeed::Say::Where(PlaceId()),*S47MFeed::Say::Mice(PlaceId()))))
 {
  Fs.TagEvidence(TEXT("feedstore-mice"),S47Dossier::EKind::Low,S47Dossier::EType::Animals,FS47FreeformSession::NightOf(Fs.Clock()));
  Toast(S47MFeed::Say::Mice(PlaceId()),6);
 }
}

void FS47MissionFeed::Report()
{
 if(!InSaroRoom()){bReportArmed=true;return;} // as Alderete's: coming back in files it, being loaded in does not
 if(!bReportArmed||!St.Active.IsEmpty()||St.Phase!=TEXT("report")||bVisit)return;
 auto& Fs=*M->Freeform;
 const double Now=Fs.Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 if(!St.Has(TEXT("photo"))&&Photographed(int32(St.Var(TEXT("visitNight")))))Note(TEXT("photo"),TEXT("photo"),PlaceId());
 const int32 Level=FileAs(St.Has(TEXT("photo")),St.Has(TEXT("seen")),St.Has(TEXT("gotout")),St.Has(TEXT("taken")));
 const FS47MissionEvidence* Fo=St.Find(TEXT("followup"));
 const FString Follow=!Fo?FString(TEXT("No fix on file.")):Fo->Kind==TEXT("field")?FString::Printf(TEXT("Fix measured in the field, %s."),*S47MFeed::Clock(Fo->Clock))
  :FString::Printf(TEXT("Fix in the SARO log, %s. No field credit."),*S47MFeed::Clock(Fo->Clock));
 const bool bFull=Level>=2;
 const FString Text=S47MFeed::Say::Report(Night,bFull,Follow,St.Has(TEXT("seen")),St.Has(TEXT("lamp")),St.Has(TEXT("photo")),Fs.HasFinding(TEXT("feedstore-passed")),St.Has(TEXT("taken")),Fs.HasFinding(TEXT("feedstore-prints")),PlaceId());
 const FString Key=bFull?FString(TEXT("feedstore-report")):FString(TEXT("feedstore-report-provisional"));
 {const bool bNew=!Fs.HasFinding(Key);Record(Key,Text);if(bNew&&bFull)Fs.MissionFiled(TEXT("The feed store report"));}
 St.ReportLevel=FMath::Max(St.ReportLevel,bFull?2:1);St.ReportNight=Night;
 FString Pay;
 if(bFull)
 {
  St.Phase=TEXT("done");
  if(St.Credit(TEXT("mission.feedstore.report")))
  {
   FS47FreeformSession::EFieldPay Why=FS47FreeformSession::EFieldPay::Paid;
   const int32 Paid=Fs.EarnFieldFor(ReportPay,TEXT("field report"),TEXT("mission.feedstore"),TEXT("report"),&Why);
   Pay=TEXT(" ")+FS47FreeformSession::FieldPayLine(Paid,Why);
  }
  Toast(FString(S47MFeed::Say::FiledFull)+Pay,7);
 }
 else
 {
  // Provisional: the wait comes again the next night while the nights last; after them it is filed as it stands.
  St.Phase=Night<LastNight||bDevForced?TEXT("wait"):TEXT("done");St.Vars.Add(TEXT("provisional"),Night);
  Toast(S47MFeed::Say::FiledPart,7);
 }
 UE_LOG(LogS47MissionFeed,Display,TEXT("S47 mission feedstore: report filed, night %d, %s%s"),Night,bFull?TEXT("complete"):TEXT("provisional"),*Pay);
 M->RequestAutosave();
}

bool FS47MissionFeed::HoldsSlot() const
{
 if(!bOn||!M||!M->Freeform)return false;
 if(bVisit||PendingVisitNight!=0)return true;
 if(St.Active.IsEmpty())return false;
 FS47MissionFacts F;F.bDriving=M->World&&M->World->bDriving;F.Near=[this](const FString& A,double R){return Near(A,R);};
 return S47Mission::HoldsSlot(Def(),St,F);
}
void FS47MissionFeed::EndForRest()
{
 PendingVisitNight=0;
 if(bVisit)VisitOver(false);
 if(St.Active.IsEmpty()||!M||!M->Freeform)return;
 const FString Was=St.Active;S47Mission::End(Def(),St,false,FS47FreeformSession::NightOf(M->Freeform->Clock()));Ended(Was,false);
}
TArray<TPair<FString,bool>> FS47MissionFeed::Rows() const
{
 TArray<TPair<FString,bool>> Out;
 if(!bOn||St.Phase.IsEmpty()||St.Phase==TEXT("done")||(!Enabled()&&!bDevForced))return Out;
 const FString P=PlaceId();
 if(bVisit||St.Active==TEXT("watch")){Out.Add({S47MFeed::Say::RowWaitUp,false});return Out;}
 if(St.Phase==TEXT("signal"))Out.Add({S47MFeed::Say::RowSignal(P),false});
 else if(St.Phase==TEXT("place"))Out.Add({S47MFeed::Say::RowPlace(P),false});
 else if(St.Phase==TEXT("wait"))Out.Add({S47MFeed::Say::RowWait(P),false});
 else if(St.Phase==TEXT("report"))Out.Add({S47MFeed::Say::RowReport,false});
 return Out;
}
FString FS47MissionFeed::Gives() const
{
 if(!bOn||St.Phase.IsEmpty()||St.Phase==TEXT("done")||St.Credited.Contains(TEXT("mission.feedstore.report")))return FString();
 return FString::Printf(TEXT("$%d for the full report"),ReportPay);
}
bool FS47MissionFeed::Mark(double& X,double& Z,FString& Text) const
{
 if(!bOn||St.Phase.IsEmpty()||(!Enabled()&&!bDevForced))return false;
 const FS47MissionPhase* P=Def().Phase(St.Phase);if(!P||P->Mark.IsEmpty())return false;
 FVector2D At;if(!AnchorAt(P->Mark,At))return false;
 X=At.X;Z=At.Y;Text=P->MarkText;return true;
}
TArray<FString> FS47MissionFeed::HeldPlaces(int32 Night) const
{
 // MISSION-PLACES-20261116: its place is held from random events while it is open, and the night it was there after.
 TArray<FString> Out;if(!bOn||St.Phase.IsEmpty())return Out;
 const bool bOpen=St.Phase!=Def().LastPhase;
 const int32* Dock=St.Seen.Find(TEXT("dock"));const int32* Watch=St.Seen.Find(TEXT("watch"));
 if(bOpen||(Dock&&*Dock==Night)||(Watch&&*Watch==Night))Out.Add(PlaceId());
 return Out;
}
void FS47MissionFeed::Toast(const FString& Text,double Secs) const{if(M&&M->UI)M->UI->Toast(Text,float(Secs));}
void FS47MissionFeed::Thought(const FString& Text,double Secs,bool bOnce) const{if(M&&M->UI)M->UI->Thought(Text,float(Secs),bOnce);}
bool FS47MissionFeed::Record(const FString& Key,const FString& Text) const
{
 if(!M||!M->Freeform||M->Freeform->HasFinding(Key))return false;
 M->Freeform->RecordEvidence(Key,Text);return M->Freeform->HasFinding(Key);
}
void FS47MissionFeed::Note(const TCHAR* Id,const TCHAR* Kind,const FString& Where)
{
 if(!M||!M->Freeform)return;
 FS47MissionEvidence E;E.Id=Id;E.Kind=Kind;E.Night=FS47FreeformSession::NightOf(M->Freeform->Clock());E.Clock=M->Freeform->Clock();E.Where=Where.Left(32);St.Note(E);
}

// ---------------------------------------------------------------- the self-test
bool FS47MissionFeed::SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool b,const FString& What){bAll&=b;Lines.Add(FString::Printf(TEXT("%s S47MissionFeed: SCEN-FEEDSTORE-20261121 %s"),b?TEXT("PASS"):TEXT("FAIL"),*What));};
 const FS47MissionDef& D=Def();
 {
  bool bLinks=D.Phase(D.FirstPhase)!=nullptr&&D.Phase(D.LastPhase)!=nullptr;
  for(const FS47MissionScene& S:D.Scenes){for(const FString& P:S.Phases)bLinks&=D.Phase(P)!=nullptr;bLinks&=S.Then.IsEmpty()||D.Phase(S.Then)!=nullptr;}
  const bool bPlaces=true; // (the town's places are event places, not land places; their catalogue is the world's)
  Check(bLinks&&bPlaces&&D.Id!=FS47Missions::Def().Id&&D.Id!=FS47MissionMine::Def().Id&&D.Id!=FS47MissionTank::Def().Id,TEXT("its own name; every scene's phases are its own; no other mission's"));
 }
 { // the place is the seed's: the store the most, the substation the rest
  int32 F=0,S=0;bool bSame=true;
  for(int32 Seed=1;Seed<=500;++Seed){const FString P=PlaceFor(Seed);F+=P==Places[0];S+=P==Places[1];bSame&=P==PlaceFor(Seed);}
  Check(F>S&&S>80&&F+S==500&&bSame,FString::Printf(TEXT("the place is the seed's: the Feed & Seed %d, the sheriff's substation %d of 500"),F,S));
 }
 { // weeks three and four: opens night 18 to 20 by the seed, from 20:00, never after 24; the wait from 01:00 (00:00 from night 22), to dawn
  bool bGate=true,bRange=true;
  for(int32 Seed=-30;Seed<=30;++Seed)
  {
   const int32 N0=OpenNight(Seed);bRange&=N0>=18&&N0<=20;
   bGate&=!Opens(Seed,N0-1,22)&&Opens(Seed,N0,22)&&Opens(Seed,N0+1,25)&&!Opens(Seed,N0,19.5)&&!Opens(Seed,N0,30.5)&&!Opens(Seed,LastNight+1,22);
   for(int32 N=1;N<FirstNight;++N)bGate&=!Opens(Seed,N,22);
  }
  bool bHours=true;for(double H=18;H<32;H+=.05)bHours&=WaitHour(H,19)==(H>=25&&H<UntilHour)&&WaitHour(H,22)==(H>=24&&H<UntilHour)&&WaitHour(H,24)==WaitHour(H,23);
  Check(bGate&&bRange&&bHours,TEXT("it opens on night 18 to 20 by the seed from 20:00 (never before night 18, never after 24); the wait is from 01:00 (00:00 from night 22) to dawn"));
 }
 { // a whole run on the data, in order: closed, opened, the fix near the place, the dock, the wait (interrupted, then whole)
  FS47MissionState S;FS47MissionFacts F;F.bOpen=false;F.bNight=true;F.Night=19;FString Where=TEXT("road");
  F.Near=[&Where](const FString& A,double){return A==Where;};
  FString Sc;
  S47Mission::Step(D,S,F,.1,Sc);bool b=S.Phase.IsEmpty();
  F.bOpen=true;S47Mission::Step(D,S,F,.1,Sc);b&=S.Phase==TEXT("signal");
  Where=TEXT("place");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("followup_field");S47Mission::Step(D,S,F,7,Sc);b&=S.Phase==TEXT("place");
  Where=TEXT("dock");S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("dock");S47Mission::Step(D,S,F,6,Sc);b&=S.Phase==TEXT("wait");
  Where=TEXT("place");
  F.bBusy=true;b&=S47Mission::Step(D,S,F,.1,Sc)==ES47MissionStep::Waiting;F.bBusy=false;
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("watch");
  F.bDriving=true;b&=S47Mission::Step(D,S,F,.1,Sc)==ES47MissionStep::Interrupted&&S.Phase==TEXT("wait")&&!S.Has(TEXT("watch"));F.bDriving=false;
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("watch");b&=S47Mission::Step(D,S,F,ForewarnSeconds+1,Sc)==ES47MissionStep::Ended&&S.Phase==TEXT("wait");
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Active.IsEmpty(); // once a night
  F.Night=20;S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("watch");
  FS47MissionState Back;Back.Load(S47J::Read(S47J::Write(S.Save())),D);b&=Back.Phase==TEXT("wait")&&Back.Active.IsEmpty()&&Back.Has(TEXT("dock"));
  Check(b,TEXT("in order only: opens, the fix near the place, the dock, then the wait's forewarning (it waits for a dramatic event, driving off interrupts it, once a night); kept over a save, never what was under way"));
 }
 { // the prints only after a visit; the log's fix from 23:00 the night it opened, 21:00 later
  FS47MissionState S;S.Phase=TEXT("wait");FS47MissionFacts F;F.bNight=false;F.Night=19;F.Near=[](const FString& A,double){return A==TEXT("dock");};
  FString Sc;S47Mission::Step(D,S,F,.1,Sc);bool b=S.Active.IsEmpty();
  FS47MissionEvidence E;E.Id=TEXT("visit");E.Kind=TEXT("field");E.Night=18;E.Clock=18*86400.+3.5*3600;S.Note(E);
  S47Mission::Step(D,S,F,.1,Sc);b&=S.Active==TEXT("prints");
  const bool bLog=!LogGate(22.9,18,18)&&LogGate(23.1,18,18)&&!LogGate(20.9,19,18)&&LogGate(21.1,19,18);
  Check(b&&bLog,TEXT("by daylight the prints come only after a visit; the SARO log's fix from 23:00 the night it opened, from 21:00 after"));
 }
 { // what the report files
  const bool bFile=FileAs(true,false,false,false)==2&&FileAs(false,true,true,false)==2&&FileAs(false,true,false,false)==1&&FileAs(false,false,false,true)==1&&FileAs(false,false,true,false)==0&&FileAs(false,false,false,false)==0;
  Check(bFile,TEXT("complete with a photograph, or seen and got out; provisional with only a sight of it or a taking; nothing to file otherwise"));
 }
 { // the senses: a lit player is seen from 16 m, a dark one from 5 m; it walks (never runs) slower than the player's walk
  const bool bSense=SightM(true)==SightLitM&&SightM(false)==SightDarkM&&SightLitM>SightDarkM*3&&SightLitM<=20&&ReachM<2.1&&HuntMps<1.9&&WalkMps<HuntMps&&HearM>SightDarkM;
  Check(bSense,TEXT("it sees a lit player from 16 m and a dark one only from 5 m; it hears a runner from 11; it walks (1.55 m/s at the most) while the player walks at 1.9"));
 }
 { // SCEN-SNEAK-20261201 (s47.scen.Sneak): dark and low at a creep it sees and hears the player from nearer; lit, standing or the rule off as before
  const double Low=S47Sneak::ScenSeen(1,false,.95,true),Lit=S47Sneak::ScenSeen(1,true,.95,true),Off=S47Sneak::ScenSeen(1,false,.95,false);
  const double Soft=S47Sneak::ScenHeard(1,.95,true),Loud=S47Sneak::ScenHeard(0,.95,true),SoftOff=S47Sneak::ScenHeard(1,.95,false);
  Check(SightFor(false,Low)<SightDarkM-1.5&&SightFor(false,Low)>=SightDarkM*.5&&SightFor(true,Lit)==SightLitM&&SightFor(false,Off)==SightDarkM&&SightFor(false,1.)==SightDarkM
   &&HearFor(StepHearM,Soft)<StepHearM*.5&&HearFor(StepHearM,Loud)==StepHearM&&HearFor(StepHearM,SoftOff)==StepHearM&&HearFor(HearM,1.)==HearM,
   FString::Printf(TEXT("SCEN-SNEAK: a dark player crouched at a creep is seen from %.1f m (%.0f standing), the walk heard from %.1f m (%.1f); lit it is %.0f m, and s47.scen.Sneak 0 as before"),SightFor(false,Low),SightDarkM,HearFor(StepHearM,Soft),StepHearM,SightFor(true,Lit)));
 }
 { // the tube follows the breath: a dip every 0.84 s, a dead beat now and then, never above 1
  double Lo=1,Hi=0;int32 Dead=0;
  for(double T=0;T<20;T+=.01){const double K=TubeAt(T);Lo=FMath::Min(Lo,K);Hi=FMath::Max(Hi,K);Dead+=K<.1;}
  Check(Lo<.1&&Hi<=1.0001&&Hi>.9&&Dead>20&&TubeAt(.21)>TubeAt(.63),FString::Printf(TEXT("the tube light dips with the breath (%.2f to %.2f over 20 s, %d dead beats of 2000)"),Lo,Hi,Dead));
 }
 { // the words
  namespace Sy=S47MFeed::Say;
  TArray<FString> All;
  for(const TCHAR* P:Places)
  {
   All.Add(Sy::RowSignal(P));All.Add(Sy::RowPlace(P));All.Add(Sy::RowWait(P));All.Add(Sy::Opens(P));All.Add(Sy::Follow(P));All.Add(Sy::Log(TEXT("23:10"),P));All.Add(Sy::DockWords(P));All.Add(Sy::Mice(P));All.Add(Sy::Entered(P));All.Add(Sy::SeenRecord(TEXT("01:20"),P,8));
   All.Add(Sy::Report(19,true,TEXT("Fix."),true,true,true,true,false,true,P));All.Add(Sy::Report(19,false,TEXT("Fix."),true,false,false,false,true,false,P));
  }
  for(const TCHAR* W:{Sy::RowWaitUp,Sy::RowReport,Sy::DaleOpens,Sy::DockLater,Sy::TubeOn,Sy::Breath,Sy::Scorch,Sy::Seen,Sy::Notice,Sy::Listens,Sy::Opens2,Sy::LampNo,Sy::Passed,Sy::Left,Sy::Scare,Sy::Nothing,Sy::Refused,Sy::LeftEarly,Sy::Dawn,Sy::Lapsed,Sy::OpensRecord,Sy::Prints,Sy::FiledFull,Sy::FiledPart})All.Add(W);
  All.Add(Sy::LampRecord(TEXT("01:24")));All.Add(Sy::PassedRecord(TEXT("01:30")));All.Add(Sy::TapeRecord(TEXT("01:12")));
  bool bLint=true;FString Why;
  for(const FString& T:All)
  {
   if(const FString L=S47Script::LintText(T);!L.IsEmpty()){bLint=false;Why=L;}
   const FString Low=T.ToLower();
   for(const TCHAR* W:{TEXT("reyes"),TEXT("47"),TEXT("alien"),TEXT("ufo"),TEXT("taken"),TEXT("government"),TEXT("creature"),TEXT("visitor"),TEXT("abduct"),TEXT("pale one"),TEXT("tall one")})if(Low.Contains(W)){bLint=false;Why=W;}
  }
  if(!S47Dossier::LintWords(All).IsEmpty()){bLint=false;Why=S47Dossier::LintWords(All);}
  Check(bLint&&FString(Sy::Opens2)==TEXT("The handle turns. The door opens."),
   Why.IsEmpty()?FString(TEXT("every word keeps to Freeform's limits (no name for it, no 47, nothing said of what it is)")):TEXT("a word over the line: ")+Why);
  Check(S47MFeed::Clock(1*3600.+47*60.)==TEXT("01:48"),TEXT("a clock never prints 47"));
 }
 return bAll;
}
