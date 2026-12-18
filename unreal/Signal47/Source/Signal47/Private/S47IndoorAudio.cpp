// INDOOR-QUIET-20261120: see the header.
#include "S47IndoorAudio.h"
#include "S47Main.h"
#include "S47Audio.h"
#include "S47Ambience.h"
#include "S47World.h"
#include "S47Web.h"
#include "S47Walker.h"
#include "S47Three.h"
#include "S47CalicheAccess.h"
#include "S47TownRemodel.h"
#include "S47EastWing.h"
#include "S47FarmHouse.h"
#include "S47FarmHouseV2.h"
#include "S47FarmBuildings.h"
#include "S47FarmWorld.h"
#include "S47Props.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Startup.h"
#include "S47UI.h"
#include "S47DevFreeform.h"
#include "S47DevEvents.h"
#include "S47SoundExport.h"
#include "S47RoomTone.h"
#include "S47MesaDinerV2.h"
#include "S47UnderBed.h"
#include "S47Office.h"
#include "S47SaroInterior.h"
#include "S47SaroToilet.h"
#include "S47MidnightStation.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47IndoorAudio,Log,All);

// the self test's way to an offline audio (US47Audio's friend)
struct FS47IndoorAudioTestAccess
{
 static void Unlock(US47Audio* A){A->Unlock(false,false);}
 static TSharedPtr<FS47AudioNode> Bus(const US47Audio* A,const TCHAR* Name){return A->BusNamed(Name);}
};

namespace S47IndoorAudio
{
namespace
{
 TAutoConsoleVariable<int32> CvIndoorQuiet(TEXT("s47.audio.IndoorQuiet"),1,
  TEXT("INDOOR-QUIET-20261120: 1 (default) no outdoor sound (wind, crickets, animals, far-off life) inside a building, an open door lets a little in, low-passed; 0: as before (only SARO's rooms turned the desert down, to about -26 dB)."));
 double Smooth=0,Aim=0,LookIn=0,Applied=-1,AppliedOut=-1;
 TArray<double> Looks; // PT159-INDOOR-HOLD-20261121: the last raw looks, oldest first (Settled)
 int32 LoggedBand=-1;
 FProbe Seen;
 double Sat(double V){return FMath::IsFinite(V)?FMath::Clamp(V,0.,1.):0.;}
 int32 Band(double I){return I<.05?0:I>.95?2:1;}
}

// ---------- the rules ----------

double FromRays(bool bRoof,int32 Walled,int32 Of)
{
 if(!bRoof||Of<=0)return 0.;
 // Under a canopy or a carport most rays get out (under 60 % walled: outdoors). A room stops nearly all of them; each one that
 // gets out through an open door or a wide opening lets a little more in: 11 of 12 walled is 2 %, 10 of 12 is 8 %, 9 of 12 is 21 %.
 const double F=double(FMath::Clamp(Walled,0,Of))/double(Of);
 return FMath::Pow(FMath::Clamp((F-.6)/.3,0.,1.),.35);
}

double DoorLeak(double DistToDoor)
{
 const double D=FMath::IsFinite(DistToDoor)?FMath::Max(0.,DistToDoor):0.;
 return DoorLeakMax*FMath::Clamp(1.25-D/8.,.25,1.); // in the doorway 12 %, at 6 m 6 %, from 8 m on 3 %
}

double EastWing(double Shut)
{
 const double S=Sat(Shut);
 if(S<=0.)return 0.;
 // FS47EastWingSound::Shut is 1 with every door shut and 0.15 with the room's own door wide open ("a wall with a hole in it")
 return 1.-DoorLeakMax*FMath::Clamp((1.-S)/.85,0.,1.);
}

double SaroDoorInterior(bool bExitOpen,double ExitDist,bool bEastOpen,double EastDist,bool bInControl,bool bSouthOpen)
{
 double Near=-1.;
 if(bEastOpen&&(bInControl||bSouthOpen))Near=EastDist;
 if(bExitOpen&&(!bInControl||bSouthOpen))Near=Near<0.||ExitDist<Near?ExitDist:Near;
 return Near<0.?1.:1.-DoorLeak(Near);
}

double GainOf(double Interior){return 1.-Sat(Interior);}
double CutOf(double Interior){return 20000.*FMath::Pow(380./20000.,Sat(Interior));}
double ThunderOf(double Interior){return 1.-.75*Sat(Interior);}
double ShelterWindOf(double Interior){return 1.-.85*Sat(Interior);}
bool Enabled(){return CvIndoorQuiet.GetValueOnGameThread()!=0;}

// ---------- the world ----------

FProbe Traced(UWorld* World,const FVector& Feet,const AActor* Ignore)
{
 FProbe P;
 if(!World){P.Why=TEXT("no world");return P;}
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47IndoorQuiet),true);
 if(Ignore)Q.AddIgnoredActor(Ignore);
 const FVector Head=Feet+FVector(0,1.5,0),Knee=Feet+FVector(0,.45,0);
 FHitResult H;
 P.bRoof=World->LineTraceSingleByChannel(H,S47Three::ToUE(Head),S47Three::ToUE(Head+FVector(0,RoofLen,0)),ECC_Visibility,Q);
 if(!P.bRoof){P.Why=TEXT("open sky");return P;}
 for(int32 I=0;I<Rays;++I)
 {
  const double A=2.*UE_DOUBLE_PI*I/Rays;const FVector Dir(FMath::Cos(A),0,FMath::Sin(A));
  const bool bWall=World->LineTraceSingleByChannel(H,S47Three::ToUE(Head),S47Three::ToUE(Head+Dir*RayLen),ECC_Visibility,Q)
   ||World->LineTraceSingleByChannel(H,S47Three::ToUE(Knee),S47Three::ToUE(Knee+Dir*RayLen),ECC_Visibility,Q);
  P.Walled+=bWall?1:0;
 }
 P.Interior=FromRays(true,P.Walled,Rays);
 P.Why=FString::Printf(TEXT("roof overhead, %d of %d directions walled"),P.Walled,Rays);
 return P;
}

FProbe Interior01(US47Main* M,const FVector& Feet)
{
 FProbe P;
 if(!M||!M->Player){P.Why=TEXT("no player");return P;}
 if(M->World&&M->World->bDriving){P.Why=TEXT("driving (the cab keeps its own treatment)");return P;}
 // CALICHE-SOUNDS-20261208 (s47.caliche.Sounds): Night Shift sets M->Space from this very probe (S47Main: room above 0.7), so the
 // "room" answer below held the clerk indoors for good after the first look in the shop (wind, crickets and birds shut out on the
 // forecourt and in the yard too). There the probe's own answer is not taken from M->Space: the chain below (east wing, Caliche rooms,
 // traced walls) finds the shop the way it did before the first "room".
 const bool bNightShiftOpen=M->Midnight.IsValid()&&FS47MidnightStation::SoundsOn();
 if(!bNightShiftOpen&&(M->Space==TEXT("room")||M->Space==TEXT("lab")))
 {
  P.Interior=1;P.Why=FString::Printf(TEXT("SARO/Story room (space %s)"),*M->Space);
  // (US47Main's spaces: the motel's office is one; Story's areas, the diner among them, say "room" indoors too)
  P.Room=M->World&&M->World->Area!=TEXT("saro")&&!M->World->Area.IsEmpty()?M->World->Area
   :M->Web&&M->Web->Rect(TEXT("world.motel.zones[2]")).Contains(Feet)?FString(TEXT("motel_office")):FString(TEXT("saro"));
  if(M->Space==TEXT("room")&&P.Room==TEXT("saro")&&M->Web)
  {
   const bool bExitOpen=M->Web->IsDoorOpen(TEXT("exitDoor"));
   const bool bEastOpen=M->Web->IsDoorOpen(TEXT("doorEast"));
   if(bExitOpen||bEastOpen)
   {
    auto DoorDist=[&](const TCHAR* DoorId,double FallbackX,double FallbackZ)
    {
     const TArray<FS47Rect> Zs=M->Web->DoorZoneRects(DoorId);
     if(Zs.Num()>0)
     {
      FVector2D Sum=FVector2D::ZeroVector;
      for(const FS47Rect& R:Zs)Sum+=FVector2D(.5*(R.MinX+R.MaxX),.5*(R.MinZ+R.MaxZ));
      return FVector2D::Distance(Sum/double(Zs.Num()),FVector2D(Feet.X,Feet.Z));
     }
     return FVector2D::Distance(FVector2D(FallbackX,FallbackZ),FVector2D(Feet.X,Feet.Z));
    };
    const double ExitDist=bExitOpen?DoorDist(TEXT("exit"),-5.875,5.70):0.;
    const double EastDist=bEastOpen?DoorDist(TEXT("east"),6.06,1.60):0.;
    const bool bInControl=M->Web->Rect(TEXT("room.bounds")).Contains(Feet);
    const bool bSouthOpen=M->Web->IsDoorOpen(TEXT("doorSouth"));
    P.Interior=SaroDoorInterior(bExitOpen,ExitDist,bEastOpen,EastDist,bInControl,bSouthOpen);
    if(P.Interior<1.)
    {
     const double NearDist=(bEastOpen&&(bInControl||bSouthOpen)&&(!bExitOpen||!(!bInControl||bSouthOpen)||EastDist<=ExitDist))?EastDist:ExitDist;
     P.Why=FString::Printf(TEXT("SARO room, exterior door open %.1f m off"),NearDist);
    }
   }
  }
  return P;
 }
 if(M->Audio&&M->Audio->Night.IsValid())
  if(const double Shut=M->Audio->Night->Enclosure();Shut>0.)
  {P.Interior=EastWing(Shut);P.Why=FString::Printf(TEXT("east wing, shut %.2f"),Shut);P.Room=TEXT("eastwing");return P;}
 if(M->World&&M->World->Indoors(Feet)){P.Interior=1;P.Why=TEXT("US47World::Indoors");P.Room=M->World->Area;return P;}
 const FString Area=M->Web?M->Web->Area():FString();
 if(Area==TEXT("road"))
 {
  FString Id;
  if(S47CalicheAccess::RoomAt(Feet,Id))
  {
   P.Room=Id;
   if(!S47CalicheAccess::IsOpen(Id)){P.Interior=1;P.Why=FString::Printf(TEXT("Caliche room %s, door shut"),*Id);return P;}
   FVector Mid,Normal;double D=0;
   if(S47CalicheAccess::DoorAt(Id,Mid,Normal))D=FVector2D::Distance(FVector2D(Mid.X,Mid.Z),FVector2D(Feet.X,Feet.Z));
   P.Interior=1.-DoorLeak(D);P.Why=FString::Printf(TEXT("Caliche room %s, door open %.1f m off"),*Id,D);return P;
  }
 }
 if(Area==TEXT("saro")&&S47FarmHouseV2::Has()&&S47FarmHouseV2::TruckBoxes().Num()>0)
 {
  // the Alderete house (V2): its shell has no collision a ray meets, so its own footprint (road-local, the house without T2) and its
  // outer doors (D01, D02, D03, D07) as they stand
  const FVector Road=Feet-S47FarmWorld::RoadToArea(TEXT("saro"),FVector::ZeroVector);
  if(S47FarmHouseV2::TruckBoxes()[0].IsInside(FVector2D(Road.X,Road.Z)))
  {
   double Near=-1;
   if(const FS47FarmHouseDoors* D=M->Freeform?M->Freeform->HouseDoors.Get():nullptr)
    for(int32 K=0;K<D->Num();++K)if(D->IsOpen(K)&&S47FarmHouseV2::IsOuter(D->NameOf(K)))
    {const FVector Mid=D->Middle(K);const double Dist=FVector2D::Distance(FVector2D(Mid.X,Mid.Z),FVector2D(Feet.X,Feet.Z));if(Near<0||Dist<Near)Near=Dist;}
   P.Interior=Near<0?1.:1.-DoorLeak(Near);P.Room=TEXT("alderete");
   P.Why=Near<0?FString(TEXT("Alderete house, outer doors shut")):FString::Printf(TEXT("Alderete house, an outer door open %.1f m off"),Near);
   return P;
  }
 }
 if(Area==TEXT("saro"))
 {
  // the barn and the two sheds (S47FarmBuildings, road-local plots with their overhangs, taken in by 0.8 m): inside a building. The barn's
  // big door and the machine shed's open front stand open: as an open door 4 m off (9 %). The feed shed by its own door.
  const FVector Road=Feet-S47FarmWorld::RoadToArea(TEXT("saro"),FVector::ZeroVector);
  const FVector2D At2(Road.X,Road.Z);
  const TArray<S47FarmBuildings::FSite>& Sites=S47FarmBuildings::Sites();
  const TArray<FBox2D>& Plots=S47FarmBuildings::Plots();
  for(int32 K=0;K<Sites.Num()&&K<Plots.Num();++K)
  {
   const FString Name=Sites[K].Name;
   if(Name.StartsWith(TEXT("house")))continue; // (the Alderete house above)
   const bool bShed=Name==TEXT("shedB");
   if(bShed?!S47FarmBuildings::InShed(Road.X,Road.Z,0.):!Plots[K].ExpandBy(-.8).IsInside(At2))continue;
   P.Room=Name;
   if(bShed)
   {
    if(S47FarmBuildings::ShedDoorShut()){P.Interior=1;P.Why=TEXT("feed shed, door shut");return P;}
    const double D=FVector2D::Distance(S47FarmBuildings::ShedDoorway().GetCenter(),At2);
    P.Interior=1.-DoorLeak(D);P.Why=FString::Printf(TEXT("feed shed, door open %.1f m off"),D);return P;
   }
   P.Interior=1.-DoorLeak(4.);P.Why=FString::Printf(TEXT("farm %s, its big door open"),*Name);return P;
  }
 }
 P=Traced(M->Web?M->Web->GetWorld():nullptr,Feet,M->Player);
 if(P.Interior>0.&&Area==TEXT("road")&&M->Web)
 {
  const FS47Obj Diner=M->Web->Obj(TEXT("world.diner.group"));
  P.Room=S47RoomTone::LandmarkAt(Area,Feet,Diner?Diner.WorldPosition():S47MesaDinerV2::RootOrigin());
 }
 return P;
}

void Apply(US47Audio* A,double Interior,double Tau,double OutdoorInterior)
{
 if(!A||!A->Ctx.IsValid())return;
 const double I=Sat(Interior);
 // SOUND-SPACE-20261202 (s47.audio.CabSpace): the outdoor bus may be told another interior than the ambience (the cab: the desert
 // has the cab's own space in FS47Ambience; the placed sounds outside come through the body at US47Audio::CabInterior)
 const double O=OutdoorInterior>=0.?Sat(OutdoorInterior):I;
 if(A->Night.IsValid())A->Night->SetIndoor(I,Tau); // (its own check for a change worth sending; a night started later gets it at once)
 if(Applied>=0&&AppliedOut>=0&&FMath::Abs(I-Applied)<.002&&!(I!=Applied&&(I==0.||I==1.))&&FMath::Abs(O-AppliedOut)<.002&&!(O!=AppliedOut&&(O==0.||O==1.)))return;
 Applied=I;AppliedOut=O;
 FS47AudioContext::FBatch Batch(*A->Ctx);
 const double At=A->Ctx->CurrentTime();
 if(A->OutdoorBus.IsValid())A->OutdoorBus->Gain.SetTargetAtTime(GainOf(O),At,Tau);
 if(A->OutdoorLp.IsValid())A->OutdoorLp->Frequency.SetTargetAtTime(CutOf(O),At,Tau);
 if(A->ThunderIndoor.IsValid())A->ThunderIndoor->Gain.SetTargetAtTime(ThunderOf(I),At,Tau);
}

double Settled(double Accepted,const TArray<double>& Recent)
{
 if(Recent.IsEmpty())return Sat(Accepted);
 if(Recent.Num()<HoldLooks)return Sat(Recent.Last());
 double Lo=1e9,Hi=-1e9;
 for(int32 I=Recent.Num()-HoldLooks;I<Recent.Num();++I){const double V=Sat(Recent[I]);Lo=FMath::Min(Lo,V);Hi=FMath::Max(Hi,V);}
 return Hi-Lo<=HoldTol?Sat(Recent.Last()):Sat(Accepted);
}

void ForgetApplied(){Applied=-1;AppliedOut=-1;}

FString VerbRoom(US47Main* M,const FProbe& Probe)
{
 // SOUND-SPACE-20261202 (s47.audio.RoomVerb): which room's echo, from where the player stands (the same zones Main finds "room" by)
 if(!M||!M->Player||(M->World&&M->World->bDriving))return FString();
 if(Probe.Room==TEXT("barn")&&Probe.Interior>.5)return TEXT("barn");
 if(M->Space==TEXT("lab"))return TEXT("lab");
 if(M->Space!=TEXT("room")||!M->Web||M->Player->OnRoof())return FString();
 if(M->World&&(M->World->Area==TEXT("station01")||M->World->Area==TEXT("room6")||M->World->Area==TEXT("diner")))return FString();
 AS47Web* W=M->Web;
 const FVector P=M->Player->Pos;
 if(S47SaroToilet::Contains(M,P))return TEXT("toilet");
 if(W->Rect(TEXT("annex.zone.records")).Contains(P)||W->Rect(TEXT("annex.zone.recordsDoor")).Contains(P))return TEXT("records");
 if(W->Rect(TEXT("annex.zone.corridor")).Contains(P)||W->Rect(TEXT("annex.zone.southDoor")).Contains(P)||S47SaroInterior::ContainsPassingBay(W,P))return TEXT("corridor");
 if(W->Rect(TEXT("world.motel.zones[2]")).Contains(P))return TEXT("motel");
 if(M->Office&&M->Office->Contains(P))return TEXT("office");
 if(W->Rect(TEXT("room.bounds")).Contains(P))return TEXT("control");
 return TEXT("saro");
}
US47Audio* NewTestAudio(){US47Audio* A=NewObject<US47Audio>(GetTransientPackage());FS47IndoorAudioTestAccess::Unlock(A);return A->Ctx.IsValid()?A:nullptr;}

double Current(){return Smooth;}
double OutdoorGain(){return GainOf(Smooth);}
const FProbe& LastProbe(){return Seen;}

namespace { void RenderWavs(US47Main* M); } // (below: -S47IndoorQuietWavs)

void Step(US47Main* M,double Dt)
{
 LiveTest(M,Dt);
 RenderWavs(M);
 S47UnderBed::Step(M,Dt); // SOUND-SPACE-20261202: the low bed under dread (s47.audio.UnderBed)
 if(!M||!M->Audio||!M->Player||M->Mode!=US47Main::EMode::Play){S47RoomTone::Step(M,Dt);return;}
 // SOUND-SPACE-20261202 (s47.audio.CabSpace): driving, the outdoor bus is the cab's body
 const double CabOut=M->World&&M->World->bDriving&&US47Audio::CabSpaceOn()?US47Audio::CabInterior:-1.;
 {
  const FS47Truck* Tr=M->World&&M->World->bDriving?M->World->CabTruck():nullptr;
  M->Audio->SetCabCentre(Tr?TOptional<FVector>(Tr->LocalToWorld(FVector(0,1.2,.2))):TOptional<FVector>()); // (the cab's middle: CabNear is from here)
 }
 if(!Enabled())
 {
  Aim=Smooth=0;Seen=FProbe();Seen.Why=TEXT("s47.audio.IndoorQuiet 0");Looks.Reset();
  Apply(M->Audio,0.,.2,CabOut);LoggedBand=-1;
  M->Audio->SetRoomVerbFor(VerbRoom(M,Seen));
  S47RoomTone::Step(M,Dt); // (no interior, so no room tone: as before)
  return;
 }
 LookIn-=Dt;
 if(LookIn<=0.)
 {
  LookIn=.1;
  Seen=Interior01(M,FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z));
  // PT159-INDOOR-HOLD-20261121: a look at a boundary that flips between two answers holds the one already taken (Settled)
  Looks.Add(Seen.Interior);if(Looks.Num()>HoldLooks)Looks.RemoveAt(0,Looks.Num()-HoldLooks);
  Aim=Settled(Aim,Looks);
  M->Audio->SetRoomVerbFor(VerbRoom(M,Seen)); // SOUND-SPACE-20261202 (s47.audio.RoomVerb; off: none, as before), ten times a second
 }
 if(Dt>0.)Smooth+=(Aim-Smooth)*(1.-FMath::Exp(-Dt/.13));
 if(FMath::Abs(Aim-Smooth)<.001)Smooth=Aim;
 Apply(M->Audio,Smooth,CabOut>=0.?.3:.03,CabOut);
 S47RoomTone::Step(M,Dt); // ROOMTONE-20261120: the building's own quiet tone, by the interior just followed
 if(const int32 B=Band(Aim);B!=LoggedBand)
 {
  LoggedBand=B;
  UE_LOG(LogS47IndoorAudio,Display,TEXT("S47: indoor quiet: %s, interior %.2f, outdoor %.3f (area %s, x %.1f z %.1f)"),*Seen.Why,Aim,GainOf(Aim),
   M->Web?*M->Web->Area():TEXT("-"),M->Player->Pos.X,M->Player->Pos.Z);
 }
}

// ---------- the self test ----------

bool SelfTest(TArray<FString>& Lines)
{
 bool bAll=true;
 const auto Check=[&](bool bPass,const TCHAR* Why){Lines.Add(FString::Printf(TEXT("%s indoor quiet: %s"),bPass?TEXT("PASS"):TEXT("FAIL"),Why));bAll&=bPass;};
 Check(FromRays(false,Rays,Rays)==0.&&FromRays(true,Rays,Rays)==1.,TEXT("no roof is outdoors whatever stands about; a roof and walls all round is all the way in"));
 Check(FromRays(true,7,Rays)==0.&&FromRays(true,4,Rays)==0.&&FromRays(true,2,Rays)==0.,TEXT("a canopy or a carport (a roof, a few walls or pumps about) is outdoors"));
 Check(GainOf(FromRays(true,11,Rays))<=.03&&GainOf(FromRays(true,10,Rays))<=DoorLeakMax&&GainOf(FromRays(true,9,Rays))>DoorLeakMax,
  TEXT("a room with one opening lets in at most 3 %, two at most 12 %; three is a porch, not a room"));
 Check(DoorLeak(0)==DoorLeakMax&&DoorLeak(20)>=.03-1e-9&&DoorLeak(20)<DoorLeak(3)&&DoorLeak(3)<=DoorLeakMax,TEXT("an open door lets in at most 12 %, less the further in"));
 Check(EastWing(0)==0.&&EastWing(1)==1.&&FMath::IsNearlyEqual(EastWing(.15),1.-DoorLeakMax)&&EastWing(.6)>EastWing(.15),
  TEXT("the east wing: out in the yard 0, all shut 1, its door wide open lets in 12 %"));
 Check(SaroDoorInterior(false,1.,false,1.,true,false)==1.
  &&FMath::IsNearlyEqual(SaroDoorInterior(false,5.,true,3.,true,false),1.-DoorLeak(3.))
  &&SaroDoorInterior(true,8.,false,1.,true,false)==1.
  &&SaroDoorInterior(true,2.,false,1.,true,true)<SaroDoorInterior(true,5.,false,1.,true,true)
  &&SaroDoorInterior(true,2.,false,1.,false,false)<1.,
  TEXT("SARO exterior door leak: shut 1, open service door leaks indoors, entrance leaks into control only with south door open and decreases closer to doorway"));
 Check(GainOf(1)==0.&&GainOf(0)==1.&&CutOf(0)>=19999.&&CutOf(1)<=381.&&CutOf(1.-DoorLeakMax)<900.,
  TEXT("shut in: the outdoor level is silent; an open door's share is low-passed under 900 Hz; outdoors untouched"));
 Check(ThunderOf(1)>.2&&ThunderOf(1)<.3&&ShelterWindOf(1)<=.15+1e-9&&ShelterWindOf(0)==1.,TEXT("thunder stays faint indoors (-12 dB); the storm's wind on the building at -16 dB under its own already low shelter level"));
 {
  // PT159-INDOOR-HOLD-20261121: the visitor entrance's 0.59 / 0.00 every look holds what was taken; a real step is taken in 0.3 s
  TArray<double> R;double In=0,Out=.59;bool bFlat=true;
  for(int32 I=0;I<12;++I){R.Add(I%2?0.:.59);if(R.Num()>HoldLooks)R.RemoveAt(0);if(I>=HoldLooks){In=Settled(In,R);Out=Settled(Out,R);bFlat&=In==0.&&Out==.59;}}
  TArray<double> S={0.,0.,0.};double A0=0;int32 Took=-1;
  for(int32 I=0;I<6;++I){S.Add(1.);S.RemoveAt(0);A0=Settled(A0,S);if(Took<0&&A0==1.)Took=I+1;}
  TArray<double> D={1.,.12,.08};const double Door=Settled(1.,D);D.Add(.05);D.RemoveAt(0);const double Door2=Settled(Door,D);
  Check(bFlat&&Took==HoldLooks&&Door==1.&&FMath::IsNearlyEqual(Door2,.05),TEXT("PT159 a look that flips at a doorway (8 then 7 of 12 walled) holds the interior already taken; a real step in or out is taken after three steady looks (0.3 s), an open door's slow change follows"));
 }
 Check(GainOf(std::numeric_limits<double>::quiet_NaN())==1.&&FromRays(true,-3,Rays)==0.&&FromRays(true,99,Rays)==1.,TEXT("a NaN or out-of-range input is outdoors or all the way in, never more than either"));
 // the sounding: the ambience's outdoor path, the outdoor bus and the thunder follow the interior; the cvar off is as before
 US47Audio* A=NewObject<US47Audio>(GetTransientPackage());
 FS47IndoorAudioTestAccess::Unlock(A);A->StartNight();A->SetSpace(TEXT("yard"));
 Check(A->OutdoorBus.IsValid()&&A->OutdoorLp.IsValid()&&A->ThunderIndoor.IsValid()&&FS47IndoorAudioTestAccess::Bus(A,TEXT("outdoor"))==A->OutdoorBus,TEXT("US47Audio has the outdoor bus (Dest \"outdoor\") and the thunder's indoor level"));
 if(A->Night.IsValid()&&A->OutdoorBus.IsValid())
 {
  TArray<float> Pcm;Pcm.SetNumZeroed(4800*2);
  const auto Run=[&](double Secs){for(double T=0;T<Secs;T+=.1){A->Ctx->Render(Pcm.GetData(),4800,2);A->Ctx->Tick(.1);}};
  Applied=-1;Apply(A,1.,.03);Run(1.);
  const double InG=A->Night->IndoorGain(),InBus=A->OutdoorBus->Gain.Value(),InCut=A->OutdoorLp->Frequency.Value();
  Applied=-1;Apply(A,1.-DoorLeak(1),.03);Run(1.);
  const double DoorG=A->Night->IndoorGain();
  Applied=-1;Apply(A,0.,.03);Run(1.);
  const double OutG=A->Night->IndoorGain(),OutBus=A->OutdoorBus->Gain.Value();
  Check(InG<.001&&InBus<.001&&InCut<400.,TEXT("shut in, the ambience's outdoor path and the outdoor bus are at 0 and low-passed to 380 Hz within a second"));
  Check(DoorG>.1&&DoorG<=DoorLeakMax+.005,TEXT("by an open door the ambience comes in at 12 %"));
  Check(OutG>.999&&OutBus>.999,TEXT("out again everything is back at full"));
 }
 A->Ctx->Close();Applied=-1;
 bAll&=S47RoomTone::SelfTest(Lines); // ROOMTONE-20261120
 bAll&=S47UnderBed::SelfTest(Lines); // SOUND-SPACE-20261202
 return bAll;
}

// ---------- -S47IndoorQuietTest ----------

namespace
{
 enum class EWant:uint8{In,Leak,InOrLeak,Out,Off,Any};
 struct FPoint{FString Label,Area;FVector Feet=FVector::ZeroVector;EWant Want=EWant::Any;TFunction<void()> Before,After;TFunction<bool(FVector&)> Where;bool bUpper=false;};
 struct FTest{bool bStarted=false,bDone=false;TArray<FPoint> Pts;int32 Ix=0,Stage=0,Pass=0,Fail=0,Info=0;double Began=0,At=0;} TS;
 const TCHAR* WantName(EWant W){switch(W){case EWant::In:return TEXT("inne");case EWant::Leak:return TEXT("åpen dør");case EWant::InOrLeak:return TEXT("inne/åpen dør");case EWant::Out:return TEXT("ute");case EWant::Off:return TEXT("av (gammel oppførsel)");default:return TEXT("bare målt");}}
 bool Judge(EWant W,double I)
 {
  const double G=GainOf(I);
  switch(W)
  {
   case EWant::In:return I>=.97&&G<=.03;
   case EWant::Leak:return I>=.85&&I<.975&&G<=.15;
   case EWant::InOrLeak:return I>=.85&&G<=.15;
   case EWant::Out:case EWant::Off:return I<=.05;
   default:return true;
  }
 }
 // The highest floor CalicheAccess answers inside a room's box (three-space, the floor's height in Y), when it is 2 m or more over the
 // middle of the room's ground floor.
 bool UpperFloor(const TCHAR* Id,FVector& Out)
 {
  FVector Mid;if(!S47CalicheAccess::RoomMiddle(Id,Mid))return false;
  double Best=Mid.Y+2.;bool bAny=false;
  for(double DX=-14;DX<=14;DX+=.5)for(double DZ=-14;DZ<=14;DZ+=.5)
  {
   const FVector Q(Mid.X+DX,0,Mid.Z+DZ);FString In;
   if(!S47CalicheAccess::RoomAt(Q,In)||!S47CalicheAccess::SameDoor(In,Id))continue;
   const double Y=S47CalicheAccess::FloorAt(Q.X,Q.Z,Mid.Y+40.);
   if(FMath::IsFinite(Y)&&Y>Best+.01){Best=Y;Out=FVector(Q.X,Y,Q.Z);bAny=true;}
  }
  return bAny;
 }
 void Build(US47Main* M)
 {
  TArray<FPoint>& Pts=TS.Pts;
  const auto Add=[&Pts](const FString& Label,const TCHAR* Area,const FVector& Feet,EWant Want,TFunction<void()> Before=nullptr,TFunction<void()> After=nullptr)
  {FPoint P;P.Label=Label;P.Area=Area;P.Feet=Feet;P.Want=Want;P.Before=MoveTemp(Before);P.After=MoveTemp(After);Pts.Add(MoveTemp(P));};
  // Caliche (the road's area, x = road-local + 8000): every room with its door shut and then open, as it was afterwards
  TArray<FString> Rooms={TEXT("Sheriff"),TEXT("Laundry"),TEXT("Feed"),TEXT("Cinema"),TEXT("Church"),TEXT("Souvenir"),TEXT("H01"),TEXT("H02"),TEXT("H03"),TEXT("H04"),TEXT("H05"),TEXT("H06"),TEXT("H07")};
  if(const FString Extra=S47TownRemodel::ExtraAccessRoom();!Extra.IsEmpty())Rooms.Add(Extra);
  for(const FString& Id:Rooms)
  {
   FVector Mid;
   if(!S47CalicheAccess::RoomMiddle(Id,Mid)){UE_LOG(LogS47IndoorAudio,Warning,TEXT("S47 IndoorQuiet %s INFO: no such room in this world"),*Id);continue;}
   const TSharedRef<bool> Was=MakeShared<bool>(S47CalicheAccess::IsOpen(Id));
   Add(Id+TEXT(" door shut"),TEXT("road"),Mid,EWant::In,[Id,Was]{*Was=S47CalicheAccess::IsOpen(Id);S47CalicheAccess::SetOpenQuietly(Id,false);});
   Add(Id+TEXT(" door open"),TEXT("road"),Mid,EWant::Leak,[Id]{S47CalicheAccess::SetOpenQuietly(Id,true);},[Id,Was]{S47CalicheAccess::SetOpenQuietly(Id,*Was);});
  }
  // with the cvar off, in the sheriff's office with the door shut: the old behaviour (nothing turned down)
  if(FVector Mid;S47CalicheAccess::RoomMiddle(TEXT("Sheriff"),Mid))
  {
   const TSharedRef<bool> Was=MakeShared<bool>(false);
   Add(TEXT("Sheriff door shut, s47.audio.IndoorQuiet 0"),TEXT("road"),Mid,EWant::Off,
    [Was]{*Was=S47CalicheAccess::IsOpen(TEXT("Sheriff"));S47CalicheAccess::SetOpenQuietly(TEXT("Sheriff"),false);CvIndoorQuiet->Set(0,ECVF_SetByCode);},
    [Was]{CvIndoorQuiet->Set(1,ECVF_SetByCode);S47CalicheAccess::SetOpenQuietly(TEXT("Sheriff"),*Was);});
  }
  // the street in front of the buildings (S47EventPlaces: on the ground outside, where lights hang)
  struct FStreet{const TCHAR* Name;double X,Z;};
  for(const FStreet& S:{FStreet{TEXT("street before the substation"),-9,2108},FStreet{TEXT("street before the Plaza"),-9,2164},FStreet{TEXT("street before the church"),14,2095.5},
   FStreet{TEXT("street before the souvenir shop"),14,2061},FStreet{TEXT("street before H02"),18,2154},FStreet{TEXT("street before the feed store"),-8,2202}})
   Add(S.Name,TEXT("road"),FVector(8000+S.X,0,S.Z),EWant::Out);
  // under the gas station's canopy (its tubes' mesh, Config/Props/town.json gasCanopyTubes): a roof, not a building
  if(const UStaticMeshComponent* C=AS47Props::PlacedMesh(TEXT("gasCanopyTubes")))
  {const FVector At=S47Three::ToThree(C->Bounds.Origin);Add(TEXT("under the gas station canopy"),TEXT("road"),FVector(At.X,0,At.Z),EWant::Out);}
  else UE_LOG(LogS47IndoorAudio,Warning,TEXT("S47 IndoorQuiet canopy INFO: no gasCanopyTubes in this world"));
  // the gas station's shop, under its own ceiling tubes (town.json gasInsideTubes); the Mesa Diner 4 m in from its door (mesadiner.json
  // mesaDoor, the room west of it); the diner's own area (Story's and Freeform's way in: its "inside" walk zone)
  if(const UStaticMeshComponent* C=AS47Props::PlacedMesh(TEXT("gasInsideTubes")))
  {const FVector At=S47Three::ToThree(C->Bounds.Origin);Add(TEXT("gas station shop"),TEXT("road"),FVector(At.X,0,At.Z),EWant::InOrLeak);}
  else UE_LOG(LogS47IndoorAudio,Warning,TEXT("S47 IndoorQuiet gas shop INFO: no gasInsideTubes in this world"));
  Add(TEXT("Mesa Diner, 4 m in from its door"),TEXT("road"),FVector(7977.8,0,2000.5),EWant::InOrLeak);
  Add(TEXT("diner area, inside"),TEXT("diner"),FVector::ZeroVector,EWant::In);
  TS.Pts.Last().Where=[M](FVector& Out){if(!M->Web)return false;for(const FS47Rect& Z:M->Web->Zones())if(Z.Id==TEXT("inside")){Out=FVector((Z.MinX+Z.MaxX)/2,0,(Z.MinZ+Z.MaxZ)/2);return true;}return false;};
  // SARO: the main room, the corridor, the east wing's lab, the yard; the motel's office; the old house; the barn
  if(M->Web)
  {
   for(const TCHAR* R:{TEXT("room.bounds"),TEXT("annex.zone.corridor")})
   {const FS47Area A=M->Web->Rect(R);if(A.bValid)Add(FString::Printf(TEXT("SARO %s"),R),TEXT("saro"),FVector((A.MinX+A.MaxX)/2,0,(A.MinZ+A.MaxZ)/2),EWant::In);}
  }
  {const FBox2D Lab=FS47EastWing::Room(0);if(Lab.bIsValid)Add(TEXT("SARO east wing lab"),TEXT("saro"),FVector(Lab.GetCenter().X,0,Lab.GetCenter().Y),EWant::InOrLeak);}
  Add(TEXT("SARO yard"),TEXT("saro"),S47FarmWorld::RoadToArea(TEXT("saro"),FVector(12+24,0,-12-300)),EWant::Out);
  Add(TEXT("motel office"),TEXT("saro"),FVector(-44.8,0,674.1),EWant::InOrLeak);
  {const FVector H=S47FarmHouse::Point(7.4,7.0);Add(TEXT("old house (v1 plan) sitting room"),TEXT("saro"),S47FarmWorld::RoadToArea(TEXT("saro"),FVector(H.X,0,H.Z)),EWant::Any);}
  {const FVector K=S47FarmHouseV2::KitchenTable()+FVector(.9,0,.9);Add(TEXT("old house (Alderete V2) kitchen"),TEXT("saro"),S47FarmWorld::RoadToArea(TEXT("saro"),FVector(K.X,0,K.Z)),EWant::InOrLeak);}
  if(S47FarmBuildings::Sites().Num()>0){const FVector2D B=S47FarmBuildings::LocalToRoad(S47FarmBuildings::Sites()[0],1.3,-4.6);Add(TEXT("barn aisle by the door"),TEXT("saro"),S47FarmWorld::RoadToArea(TEXT("saro"),FVector(B.X,0,B.Y)),EWant::Leak);}
  if(S47FarmBuildings::Plots().Num()>3)
  {
   const FVector2D A2=S47FarmBuildings::Plots()[2].GetCenter();Add(TEXT("machine shed"),TEXT("saro"),S47FarmWorld::RoadToArea(TEXT("saro"),FVector(A2.X,0,A2.Y)),EWant::Leak);
   const FVector2D B2=S47FarmBuildings::Plots()[3].GetCenter();
   Add(TEXT("feed shed"),TEXT("saro"),S47FarmWorld::RoadToArea(TEXT("saro"),FVector(B2.X,0,B2.Y)),EWant::InOrLeak);
  }
  // STATION 01's hut, in its own area
  Add(TEXT("STATION 01 hut"),TEXT("station01"),FVector::ZeroVector,EWant::In);
  TS.Pts.Last().Where=[M](FVector& Out){if(!M->Web)return false;const FS47Area A=M->Web->Rect(TEXT("world.site.hutBounds"));if(!A.bValid)return false;Out=FVector((A.MinX+A.MaxX)/2,0,(A.MinZ+A.MaxZ)/2);return true;};
  // the upper storeys of Caliche's rooms: the Plaza's projection room, the church's tower or gallery, the 1420's upper floor; the
  // highest floor CalicheAccess has within the room, stood on (door shut)
  for(const TCHAR* Id:{TEXT("Cinema"),TEXT("Church"),TEXT("Radio")})
  {
   FVector Up;
   if(!UpperFloor(Id,Up)){UE_LOG(LogS47IndoorAudio,Warning,TEXT("S47 IndoorQuiet %s upper floor INFO: no floor over the ground storey in its room"),Id);continue;}
   const FString Room=Id;const TSharedRef<bool> Was=MakeShared<bool>(false);
   Add(FString::Printf(TEXT("%s upper floor (floor y %.1f)"),Id,Up.Y),TEXT("road"),Up,EWant::In,
    [Room,Was]{*Was=S47CalicheAccess::IsOpen(Room);S47CalicheAccess::SetOpenQuietly(Room,false);},[Room,Was]{S47CalicheAccess::SetOpenQuietly(Room,*Was);});
   TS.Pts.Last().bUpper=true;
  }
 }
 void Finish(US47Main* M,const FString& Why)
 {
  TS.bDone=true;
  const bool bAll=TS.Fail==0&&TS.Pass>0;
  UE_LOG(LogS47IndoorAudio,Display,TEXT("S47 IndoorQuiet %s %d/%d (%d bare målt)%s%s"),bAll?TEXT("PASS"):TEXT("FAIL"),TS.Pass,TS.Pass+TS.Fail,TS.Info,Why.IsEmpty()?TEXT(""):TEXT(": "),*Why);
  CvIndoorQuiet->Set(1,ECVF_SetByCode);
  FPlatformMisc::RequestExitWithStatus(false,bAll?0:1);
 }
}

void LiveTest(US47Main* M,double /*Dt*/)
{
 if(TS.bDone||!FParse::Param(FCommandLine::Get(),TEXT("S47IndoorQuietTest")))return;
 if(!M||!M->Flow||!M->World||!M->Player||!M->Web||M->Flow->bStarting||S47Startup::Blocking())return;
 const double Clock=FPlatformTime::Seconds();
 if(!TS.bStarted)
 {
  if(M->World->bBusy||M->Mode!=US47Main::EMode::Play||!M->IsFreeform()||!M->Freeform||!M->Freeform->Active())return;
  TS.bStarted=true;TS.Began=Clock;
  if(M->UI)M->UI->Close(true);
  if(M->Freeform->Director)M->Freeform->Director->Stop();
  if(M->World->bDriving){Finish(M,TEXT("spilleren sitter i bilen ved start"));return;}
  Build(M);
  UE_LOG(LogS47IndoorAudio,Display,TEXT("S47 IndoorQuiet START %d punkter"),TS.Pts.Num());
  if(TS.Pts.IsEmpty()){Finish(M,TEXT("ingen punkter"));return;}
  TS.Ix=0;TS.Stage=0;TS.At=Clock;return;
 }
 if(Clock-TS.Began>600){Finish(M,TEXT("tidsgrense 600 s"));return;}
 if(TS.Ix>=TS.Pts.Num()){Finish(M,FString());return;}
 FPoint& P=TS.Pts[TS.Ix];
 if(TS.Stage==0)
 {
  if(M->World->Area!=P.Area){if(!M->World->bBusy)M->World->Enter(P.Area);TS.At=Clock;TS.Stage=1;return;}
  TS.Stage=2;
 }
 if(TS.Stage==1)
 {
  if(M->World->bBusy||Clock-TS.At<1.)return;
  if(M->World->Area!=P.Area){UE_LOG(LogS47IndoorAudio,Warning,TEXT("S47 IndoorQuiet %s FAIL: kom ikke til området %s"),*P.Label,*P.Area);++TS.Fail;++TS.Ix;TS.Stage=0;return;}
  TS.Stage=2;
 }
 if(TS.Stage==2)
 {
  if(P.Where&&!P.Where(P.Feet)){UE_LOG(LogS47IndoorAudio,Warning,TEXT("S47 IndoorQuiet %s FAIL: fant ikke punktet"),*P.Label);++TS.Fail;++TS.Ix;TS.Stage=0;return;}
  if(P.Before)P.Before();
  AS47Walker* W=M->Player.Get();
  W->Place(P.Feet.X,P.Feet.Z,W->Yaw);W->SettleOnFloor();
  if((P.bUpper||!FMath::IsFinite(W->FloorY))&&P.Feet.Y!=0.)W->FloorY=P.Feet.Y;
  TS.At=Clock;TS.Stage=3;return;
 }
 if(TS.Stage==3)
 {
  if(Clock-TS.At<1.6)return;
  const AS47Walker* W=M->Player.Get();
  const double I=Current();
  US47Audio* A=M->Audio;
  const double Through=A&&A->Night.IsValid()?A->Night->ThroughLevel():-1.,Ig=A&&A->Night.IsValid()?A->Night->IndoorGain():-1.;
  const double Bus=A&&A->OutdoorBus.IsValid()?A->OutdoorBus->Gain.Value():-1.,Cut=A&&A->OutdoorLp.IsValid()?A->OutdoorLp->Frequency.Value():-1.;
  const double Th=A&&A->ThunderIndoor.IsValid()?A->ThunderIndoor->Gain.Value():-1.;
  // ROOMTONE-20261120: out in the open no room tone plays, whatever building was last
  const double Tone=S47RoomTone::HeardLevel();
  const bool bGood=Judge(P.Want,I)&&((P.Want!=EWant::Out&&P.Want!=EWant::Off)||Tone<=.001);
  const TCHAR* Verdict=P.Want==EWant::Any?TEXT("INFO"):bGood?TEXT("PASS"):TEXT("FAIL");
  if(P.Want==EWant::Any)++TS.Info;else if(bGood)++TS.Pass;else ++TS.Fail;
  UE_LOG(LogS47IndoorAudio,Display,TEXT("S47 IndoorQuiet %s %s (ventet %s): interior %.3f (%s, roof %d, walled %d/%d), ambience gate %.3f, ambience through %.4f, outdoor bus %.3f, low-pass %.0f Hz, thunder %.2f, room %s tone %s %.2f, at (x %.2f, z %.2f, floor %.2f) space %s"),
   *P.Label,Verdict,WantName(P.Want),I,*LastProbe().Why,LastProbe().bRoof?1:0,LastProbe().Walled,Rays,Ig,Through,Bus,Cut,Th,LastProbe().Room.IsEmpty()?TEXT("-"):*LastProbe().Room,
   S47RoomTone::Hearing()==S47RoomTone::EBuilding::None?TEXT("none"):S47RoomTone::IdOf(S47RoomTone::Hearing()),Tone,W->Pos.X,W->Pos.Z,W->FloorY,*M->Space);
  if(P.After)P.After();
  ++TS.Ix;TS.Stage=0;TS.At=Clock;
 }
}
}

// ---------- -S47IndoorQuietWavs=<dir> ----------

namespace S47IndoorAudio
{
namespace
{
 bool bWavsDone=false;
 constexpr int32 WavRate=48000;
 bool WriteWav16(const FString& Path,const TArray<float>& Stereo)
 {
  TArray<uint8> Wav;const uint32 Bytes=uint32(Stereo.Num())*2u;
  const auto Tag=[&Wav](const char* Text){for(int32 I=0;I<4;++I)Wav.Add(uint8(Text[I]));};
  const auto U32=[&Wav](uint32 V){for(int32 I=0;I<4;++I)Wav.Add(uint8((V>>(8*I))&0xff));};
  const auto U16=[&Wav](uint16 V){Wav.Add(uint8(V&0xff));Wav.Add(uint8(V>>8));};
  Wav.Reserve(44+int32(Bytes));
  Tag("RIFF");U32(36u+Bytes);Tag("WAVE");Tag("fmt ");U32(16);U16(1);U16(2);U32(WavRate);U32(WavRate*4);U16(4);U16(16);Tag("data");U32(Bytes);
  for(const float V:Stereo)U16(uint16(int16(FMath::RoundToInt32(FMath::Clamp(FMath::IsFinite(V)?V:0.f,-1.f,1.f)*32767.f))));
  return FFileHelper::SaveArrayToFile(Wav,*Path);
 }
 // The night at 23:00 heard from one place, 12 s after 8 s to settle: the same seed and the same frames each time, so the same
 // gusts, crickets and far-off calls; only the building the listener is in differs (the interior the live test measures there).
 TArray<float> NightAt(const US47Audio& Live,double Interior,bool bOff)
 {
  IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.audio.IndoorQuiet"));
  const int32 Was=V?V->GetInt():1;
  if(V&&bOff)V->Set(0,ECVF_SetByCode);
  FMath::RandInit(1420);FMath::SRandInit(1420);
  S47SoundExport::FRun R(Live);US47Audio* Au=R.Audio();
  TArray<float> Out;
  if(!Au||!Au->Ctx.IsValid()){if(V)V->Set(Was,ECVF_SetByCode);return Out;}
  Au->StartNight();Au->SetSpace(TEXT("yard"));
  const FVector Ear(0,1.6,0);Au->Listener(Ear,FVector(0,0,-1),FVector(0,1,0));
  Applied=-1;Apply(Au,bOff?0.:Interior,.03);
  double Clock=23.*3600.;
  for(double T=0;T<20.;T+=1./60){Au->NightLife(1.f/60,Ear,Clock);Clock+=1./60;R.Go(1./60);}
  const int32 Skip=FMath::Min(R.Pcm.Num(),8*WavRate*2);
  Out.Append(R.Pcm.GetData()+Skip,R.Pcm.Num()-Skip);
  Out.SetNum(FMath::Min(Out.Num(),12*WavRate*2));
  Applied=-1;
  if(V)V->Set(Was,ECVF_SetByCode);
  return Out;
 }
 void RenderWavs(US47Main* M)
 {
  FString Dir;
  if(bWavsDone||!FParse::Value(FCommandLine::Get(),TEXT("S47IndoorQuietWavs="),Dir)||Dir.IsEmpty())return;
  if(!M||!M->Audio||!M->Audio->bReady||!M->Audio->Ctx.IsValid()||M->Mode!=US47Main::EMode::Play)return;
  bWavsDone=true;
  Dir=FPaths::ConvertRelativePathToFull(Dir);IFileManager::Get().MakeDirectory(*Dir,true);
  struct FCase{const TCHAR* File;const TCHAR* Say;double Interior;bool bOff;};
  const FCase Cases[]={
   {TEXT("a_caliche_street"),TEXT("Caliche, on the street before the substation: the night as it is outdoors (interior 0)"),0.,false},
   {TEXT("b_sheriff_door_shut"),TEXT("the sheriff's office, door shut: nothing of the outdoor night (interior 1)"),1.,false},
   {TEXT("c_sheriff_door_open_3m"),TEXT("the sheriff's office, door open, 3 m from it: a little of the night, low-passed (interior 1 - DoorLeak(3))"),1.-DoorLeak(3.),false},
   {TEXT("d_gas_canopy"),TEXT("under the gas station's canopy: a roof, no walls, outdoors (interior 0)"),0.,false},
   {TEXT("e_sheriff_old_behaviour"),TEXT("the sheriff's office with s47.audio.IndoorQuiet 0: the old behaviour, the full night indoors"),1.,true}};
  TArray<float> All;FString Order=TEXT("INDOOR-QUIET-20261120: the same 12 s of the night at 23:00 (same seed, same frames), 48 kHz stereo, not normalised.\n");
  Order+=TEXT("Rendered offline by the game's own code (FS47Ambience on a shadow of the live audio); only the building differs.\n\n");
  int32 N=0;
  for(const FCase& C:Cases)
  {
   const TArray<float> Pcm=NightAt(*M->Audio,C.Interior,C.bOff);
   double Peak=0,Sum=0;for(const float V:Pcm){Peak=FMath::Max(Peak,double(FMath::Abs(V)));Sum+=double(V)*V;}
   const double Rms=10.*FMath::LogX(10.,FMath::Max(Sum/FMath::Max(1,Pcm.Num()),1e-18));
   const FString File=FString(C.File)+TEXT(".wav");
   const bool bOk=WriteWav16(Dir/File,Pcm);
   Order+=FString::Printf(TEXT("%d. %s (%s): %s; peak %.1f dBFS, rms %.1f dBFS\n"),++N,*File,bOk?TEXT("written"):TEXT("NOT WRITTEN"),C.Say,20.*FMath::LogX(10.,FMath::Max(Peak,1e-9)),Rms);
   UE_LOG(LogS47IndoorAudio,Display,TEXT("S47 IndoorQuiet wav %s %s rms %.1f dBFS peak %.1f dBFS"),*File,bOk?TEXT("OK"):TEXT("FAIL"),Rms,20.*FMath::LogX(10.,FMath::Max(Peak,1e-9)));
   All.Append(Pcm);All.AddZeroed(WavRate*2); // 1 s of silence after each
  }
  const bool bAll=WriteWav16(Dir/TEXT("ab_all_in_order.wav"),All);
  Order+=TEXT("\nab_all_in_order.wav: 1 to 5 in that order, 1 s of silence after each.\n");
  FFileHelper::SaveStringToFile(Order,*(Dir/TEXT("order.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  UE_LOG(LogS47IndoorAudio,Display,TEXT("S47 IndoorQuiet wavs %s in %s"),bAll?TEXT("OK"):TEXT("FAIL"),*Dir);
  if(FParse::Param(FCommandLine::Get(),TEXT("S47IndoorQuietWavsQuit")))FPlatformMisc::RequestExitWithStatus(false,0);
 }
}
}

// ---------- F10 ----------

// F10, "Indoor quiet (T)" (INDOOR-QUIET-20261120): the switch, what the listener's place counts as now, and three places to hear it at
// 23:00: the sheriff's office with its door shut and open, and under the gas station's canopy.
void FS47DevFreeform::AddIndoorQuiet(FS47DevEvents& E)
{
 static const TCHAR* const Group=TEXT("Indoor quiet (T)");
 const auto Say=[this]
 {
  const S47IndoorAudio::FProbe& P=S47IndoorAudio::LastProbe();
  Tell(true,FString::Printf(TEXT("Indoor quiet %s: interior %.2f (%s), the outdoor sounds at %.0f %%. Room tone %s: %s at %.0f %%."),S47IndoorAudio::Enabled()?TEXT("on"):TEXT("off"),
   S47IndoorAudio::Current(),*P.Why,100.*S47IndoorAudio::OutdoorGain(),S47RoomTone::Enabled()?TEXT("on"):TEXT("off"),
   S47RoomTone::Hearing()==S47RoomTone::EBuilding::None?TEXT("none"):S47RoomTone::IdOf(S47RoomTone::Hearing()),100.*S47RoomTone::HeardLevel()),9);
 };
 E.AddFreeform(Group,TEXT("Indoor quiet: on/off"),TEXT("s47.audio.IndoorQuiet: 1 no outdoor sound inside buildings (default), 0 as before"),[Say]
 {
  IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.audio.IndoorQuiet"));
  if(V)V->Set(V->GetInt()!=0?0:1,ECVF_SetByConsole);
  Say();
 });
 E.AddFreeform(Group,TEXT("Room tone: on/off"),TEXT("s47.audio.RoomTone: 1 each building's own quiet room tone (default), 0 none"),[Say]
 {
  IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.audio.RoomTone"));
  if(V)V->Set(V->GetInt()!=0?0:1,ECVF_SetByConsole);
  Say();
 });
 E.AddFreeform(Group,TEXT("Indoor quiet: what this place is"),TEXT("the interior where you stand (0 open air .. 1 shut in) and why"),[Say]{Say();});
 const auto Sheriff=[this,Say](bool bOpen)
 {
  FVector Mid;
  if(!S47CalicheAccess::RoomMiddle(TEXT("Sheriff"),Mid)){Tell(false,TEXT("no sheriff's office in this world"));return;}
  FStage S;S.From=23;S.To=4.5;S.Area=TEXT("road");S.Where=[Mid]{return FVector2D(Mid.X,Mid.Z);};
  Go(S,[this,Say,bOpen]{S47CalicheAccess::SetOpenQuietly(TEXT("Sheriff"),bOpen);After(1.5,[Say]{Say();});});
 };
 E.AddFreeform(Group,TEXT("Sheriff's office, door shut (23:00)"),TEXT("inside: no wind, no crickets"),[Sheriff]{Sheriff(false);});
 E.AddFreeform(Group,TEXT("Sheriff's office, door open (23:00)"),TEXT("inside: a little of the night through the door, dull"),[Sheriff]{Sheriff(true);});
 E.AddFreeform(Group,TEXT("Under the gas station canopy (23:00)"),TEXT("a roof but no walls: the night as outdoors"),[this,Say]
 {
  const UStaticMeshComponent* C=AS47Props::PlacedMesh(TEXT("gasCanopyTubes"));
  if(!C){Tell(false,TEXT("no canopy in this world"));return;}
  const FVector At=S47Three::ToThree(C->Bounds.Origin);
  FStage S;S.From=23;S.To=4.5;S.Area=TEXT("road");S.Where=[At]{return FVector2D(At.X,At.Z);};
  Go(S,[this,Say]{After(1.5,[Say]{Say();});});
 });
}
