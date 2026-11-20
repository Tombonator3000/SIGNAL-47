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
 double Smooth=0,Aim=0,LookIn=0,Applied=-1;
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
 if(M->Space==TEXT("room")||M->Space==TEXT("lab")){P.Interior=1;P.Why=FString::Printf(TEXT("SARO/Story room (space %s)"),*M->Space);return P;}
 if(M->Audio&&M->Audio->Night.IsValid())
  if(const double Shut=M->Audio->Night->Enclosure();Shut>0.)
  {P.Interior=EastWing(Shut);P.Why=FString::Printf(TEXT("east wing, shut %.2f"),Shut);return P;}
 if(M->World&&M->World->Indoors(Feet)){P.Interior=1;P.Why=TEXT("US47World::Indoors");return P;}
 const FString Area=M->Web?M->Web->Area():FString();
 if(Area==TEXT("road"))
 {
  FString Id;
  if(S47CalicheAccess::RoomAt(Feet,Id))
  {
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
   P.Interior=Near<0?1.:1.-DoorLeak(Near);
   P.Why=Near<0?FString(TEXT("Alderete house, outer doors shut")):FString::Printf(TEXT("Alderete house, an outer door open %.1f m off"),Near);
   return P;
  }
 }
 P=Traced(M->Web?M->Web->GetWorld():nullptr,Feet,M->Player);
 return P;
}

void Apply(US47Audio* A,double Interior,double Tau)
{
 if(!A||!A->Ctx.IsValid())return;
 const double I=Sat(Interior);
 if(A->Night.IsValid())A->Night->SetIndoor(I,Tau); // (its own check for a change worth sending; a night started later gets it at once)
 if(Applied>=0&&FMath::Abs(I-Applied)<.002&&!(I!=Applied&&(I==0.||I==1.)))return;
 Applied=I;
 FS47AudioContext::FBatch Batch(*A->Ctx);
 const double At=A->Ctx->CurrentTime();
 if(A->OutdoorBus.IsValid())A->OutdoorBus->Gain.SetTargetAtTime(GainOf(I),At,Tau);
 if(A->OutdoorLp.IsValid())A->OutdoorLp->Frequency.SetTargetAtTime(CutOf(I),At,Tau);
 if(A->ThunderIndoor.IsValid())A->ThunderIndoor->Gain.SetTargetAtTime(ThunderOf(I),At,Tau);
}

double Current(){return Smooth;}
double OutdoorGain(){return GainOf(Smooth);}
const FProbe& LastProbe(){return Seen;}

void Step(US47Main* M,double Dt)
{
 LiveTest(M,Dt);
 if(!M||!M->Audio||!M->Player||M->Mode!=US47Main::EMode::Play)return;
 if(!Enabled())
 {
  Aim=Smooth=0;Seen=FProbe();Seen.Why=TEXT("s47.audio.IndoorQuiet 0");
  Apply(M->Audio,0.,.2);LoggedBand=-1;return;
 }
 LookIn-=Dt;
 if(LookIn<=0.)
 {
  LookIn=.1;
  Seen=Interior01(M,FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z));Aim=Seen.Interior;
 }
 if(Dt>0.)Smooth+=(Aim-Smooth)*(1.-FMath::Exp(-Dt/.13));
 if(FMath::Abs(Aim-Smooth)<.001)Smooth=Aim;
 Apply(M->Audio,Smooth,.03);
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
 Check(GainOf(1)==0.&&GainOf(0)==1.&&CutOf(0)>=19999.&&CutOf(1)<=381.&&CutOf(1.-DoorLeakMax)<900.,
  TEXT("shut in: the outdoor level is silent; an open door's share is low-passed under 900 Hz; outdoors untouched"));
 Check(ThunderOf(1)>.2&&ThunderOf(1)<.3&&ShelterWindOf(1)<=.15+1e-9&&ShelterWindOf(0)==1.,TEXT("thunder stays faint indoors (-12 dB); the storm's wind on the building at -16 dB under its own already low shelter level"));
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
 return bAll;
}

// ---------- -S47IndoorQuietTest ----------

namespace
{
 enum class EWant:uint8{In,Leak,InOrLeak,Out,Off,Any};
 struct FPoint{FString Label,Area;FVector Feet=FVector::ZeroVector;EWant Want=EWant::Any;TFunction<void()> Before,After;TFunction<bool(FVector&)> Where;};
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
  if(S47FarmBuildings::Sites().Num()>0){const FVector2D B=S47FarmBuildings::LocalToRoad(S47FarmBuildings::Sites()[0],1.3,-4.6);Add(TEXT("barn aisle by the door"),TEXT("saro"),S47FarmWorld::RoadToArea(TEXT("saro"),FVector(B.X,0,B.Y)),EWant::Any);}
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
  if(!FMath::IsFinite(W->FloorY)&&P.Feet.Y!=0.)W->FloorY=P.Feet.Y;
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
  const bool bGood=Judge(P.Want,I);
  const TCHAR* Verdict=P.Want==EWant::Any?TEXT("INFO"):bGood?TEXT("PASS"):TEXT("FAIL");
  if(P.Want==EWant::Any)++TS.Info;else if(bGood)++TS.Pass;else ++TS.Fail;
  UE_LOG(LogS47IndoorAudio,Display,TEXT("S47 IndoorQuiet %s %s (ventet %s): interior %.3f (%s, roof %d, walled %d/%d), ambience gate %.3f, ambience through %.4f, outdoor bus %.3f, low-pass %.0f Hz, thunder %.2f, at (x %.2f, z %.2f, floor %.2f) space %s"),
   *P.Label,Verdict,WantName(P.Want),I,*LastProbe().Why,LastProbe().bRoof?1:0,LastProbe().Walled,Rays,Ig,Through,Bus,Cut,Th,W->Pos.X,W->Pos.Z,W->FloorY,*M->Space);
  if(P.After)P.After();
  ++TS.Ix;TS.Stage=0;TS.At=Clock;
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
  Tell(true,FString::Printf(TEXT("Indoor quiet %s: interior %.2f (%s), the outdoor sounds at %.0f %%."),S47IndoorAudio::Enabled()?TEXT("on"):TEXT("off"),
   S47IndoorAudio::Current(),*P.Why,100.*S47IndoorAudio::OutdoorGain()),9);
 };
 E.AddFreeform(Group,TEXT("Indoor quiet: on/off"),TEXT("s47.audio.IndoorQuiet: 1 no outdoor sound inside buildings (default), 0 as before"),[Say]
 {
  IConsoleVariable* V=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.audio.IndoorQuiet"));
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
