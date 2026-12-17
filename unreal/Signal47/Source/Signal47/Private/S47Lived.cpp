#include "S47Lived.h"

#include "S47FarmHouse.h"
#include "S47FarmHouseV2.h"
#include "S47RoadTerrain.h"
#include "S47Fab1116.h"
#include "S47Fab1123.h"
#include "S47Main.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47Sky.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WorldLayer.h"
#include "S47WorldLife.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Dom/JsonObject.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "UObject/WeakObjectPtrTemplates.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Lived,Log,All);

// SARO-SHELL-20261127 (ART_BIBLE: one style, old web models out): SARO's roof decks, the control room's parapet return, scuppers,
// vents, the condenser's curb and conduit, window frames and sills, door frames (ArtSource/Lived/saro/build_saro.py -- shell, FAB
// surfaces at the skin's 1024 px/m). On: SM_Lived_SaroShell drawn and the web's node 23 (ext.house[1], house:roof: the control room's
// slab and both plinths, which the shell draws again) hidden. 0: the web's roof as it was, the shell hidden.
static TAutoConsoleVariable<int32> CVarSaroShell(TEXT("s47.look.SaroShell"),1,
 TEXT("SARO-SHELL-20261127: SARO's roofs, parapets, scuppers, vents, frames and sills as one Blender model on the FAB surfaces (1, the default); ")
 TEXT("0: the web model's roof slab and plinths as before."));

namespace
{
 UStaticMesh* OptionalMesh(const TCHAR* Package)
 {
  if(!FPackageName::DoesPackageExist(Package))return nullptr;
  return LoadObject<UStaticMesh>(nullptr,*(FString(Package)+TEXT(".")+FPackageName::GetShortName(Package)),nullptr,LOAD_NoWarn|LOAD_Quiet);
 }
 // Small warm things in the dark, in the game's three.js metres. Every one has a thing in the room it comes from. A tube is 36 lumens here.
 struct FLivedLamp{const TCHAR* Name;FVector At;float Lumens,Radius;FLinearColor Colour;bool bDown,bShadow;};
 const FLivedLamp Lamps[]={
  {TEXT("LivedConsoleGooseneck"),FVector(-1.125,1.07,-3.94),9.f,340.f,FLinearColor(1.f,.60f,.28f),true,true},
  {TEXT("LivedStatusWall"),FVector(-4.35,1.75,4.16),.16f,115.f,FLinearColor(.48f,.78f,.48f),false,false},
  {TEXT("LivedHotplate"),FVector(4.38,1.02,4.02),1.1f,190.f,FLinearColor(1.f,.42f,.14f),false,false},
  {TEXT("LivedOldCabinet"),FVector(-5.28,1.84,-4.05),.5f,190.f,FLinearColor(.75f,1.f,.6f),false,false},
  // What the screens and the racks give off at night: faint, so the room reads and stays dark.
  {TEXT("LivedScreenSpillLeft"),FVector(-2.15,1.05,-3.55),0.f,230.f,FLinearColor(.55f,1.f,.7f),false,false},
  {TEXT("LivedScreenSpillMiddle"),FVector(0,1.05,-3.55),0.f,230.f,FLinearColor(.55f,1.f,.7f),false,false},
  {TEXT("LivedScreenSpillRight"),FVector(2.15,1.05,-3.55),0.f,230.f,FLinearColor(.55f,1.f,.7f),false,false},
  {TEXT("LivedRackGlow"),FVector(4.75,1.55,-2.24),12.f,320.f,FLinearColor(1.f,.72f,.42f),false,false},
  {TEXT("LivedConsoleEndGlow"),FVector(3.2,1.0,-4.0),.25f,160.f,FLinearColor(.6f,1.f,.6f),false,false},
  {TEXT("LivedCorridorCrack"),FVector(-2.40,0.14,4.20),5.5f,200.f,FLinearColor(1.f,.76f,.46f),false,false},
 };
 // What the walker cannot go through: only things that stand out in the room.
 struct FLivedSolid{const TCHAR* Id;double X0,X1,Z0,Z1;};
 const FLivedSolid Solids[]={
  {TEXT("lived:oldCabinet"),-6,-5.38,-4.46,-3.64},
  {TEXT("lived:tapeShelf"),-6,-5.48,-2.42,-1.54},
  {TEXT("lived:boxes"),3.52,4.62,-4.5,-3.96},
 };
 struct FState
 {
  TWeakObjectPtr<AS47Web> Web;
  int32 FloorNode=-1,DressNode=-1,OutNode=-1,CorridorNode=-1;
  int32 ShellAudit=-1,ExteriorAudit=-1;
  int32 ShellNode=-1,ShellOldNode=-1; // SARO-SHELL-20261127: the shell, and the web node it stands in for
  bool bShellTried=false,bShellHidOld=false,bShellSaid=false;
  TWeakObjectPtr<UMaterialInstanceDynamic> Green,Amber,Red,Bulb;
  FLinearColor GreenOn=FLinearColor::Black,AmberOn=FLinearColor::Black,RedOn=FLinearColor::Black,BulbOn=FLinearColor::Black;
  TArray<TWeakObjectPtr<ULocalLightComponent>> Lights;
  TArray<TWeakObjectPtr<URectLightComponent>> HouseDay;
  TArray<TWeakObjectPtr<UPointLightComponent>> HouseFill;
  TArray<float> HouseFillScale,HouseDayScale; // per fill and per window light (ALDERETE-V2-POLISH-20261120: V2's storeys differ, see HouseRoomsV2)
  bool bColliders=false,bMissingSaid=false,bTownTried=false;
  double T=0,Retry=0,RedNext=0;float RedLevel=1;
 };
 UMaterialInstanceDynamic* LitMid(UStaticMeshComponent* C,const TCHAR* Slot,FLinearColor& On)
 {
  const int32 I=C?C->GetMaterialIndex(Slot):INDEX_NONE;
  if(I==INDEX_NONE)return nullptr;
  UMaterialInstanceDynamic* D=C->CreateDynamicMaterialInstance(I);
  if(D)D->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")),On);
  return D;
 }
 int32 PlaceRoomMesh(AS47Web* W,int32 Parent,UStaticMesh* Asset,const TCHAR* Name,bool bShadow,UStaticMeshComponent*& Out)
 {
  const FS47WebNode* N=W->Node(Parent);
  if(!N||!N->Comp.IsValid()||!Asset)return -1;
  UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(W,Name);
  C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(N->Comp.Get());C->SetStaticMesh(Asset);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);
  C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);C->SetCastShadow(bShadow);
  W->AddInstanceComponent(C);C->RegisterComponent();C->SetWorldTransform(FTransform::Identity);
  Out=C;
  return W->AdoptNode(C,Parent,Name);
 }
 void BuildControl(FState& S,AS47Web* W)
 {
  const FS47Obj Room=W->Obj(TEXT("room.group"));
  if(!Room)return;
  if(S.FloorNode<0)
  {
   const TCHAR* Name=TEXT("LivedControlFloor");
   if(!W->SaroLayer||!W->SaroLayer->BindSaroPart(W,TEXT("S47SaroPart.control.LivedControlFloor"),Room.I,Name,S.FloorNode,nullptr,nullptr))
    if(UStaticMesh* Floor=OptionalMesh(TEXT("/Game/Lived/Control/SM_Lived_ControlFloor")))
    {
     UStaticMeshComponent* C=nullptr;
     S.FloorNode=PlaceRoomMesh(W,Room.I,Floor,Name,false,C);
    }
  }
  if(S.DressNode<0)if(UStaticMesh* Dress=OptionalMesh(TEXT("/Game/Lived/Control/SM_Lived_ControlDressing")))
  {
   UStaticMeshComponent* C=nullptr;
   S.DressNode=PlaceRoomMesh(W,Room.I,Dress,TEXT("LivedControlDressing"),true,C);
   if(S.DressNode>=0)
   {
    S.Green=LitMid(C,TEXT("M_Lived_LampGreen"),S.GreenOn);S.GreenOn*=0.25f;S.Amber=LitMid(C,TEXT("M_Lived_LampAmber"),S.AmberOn);
    S.Red=LitMid(C,TEXT("M_Lived_LampRed"),S.RedOn);S.Bulb=LitMid(C,TEXT("M_Lived_BulbWarm"),S.BulbOn);
    // PLAYTEST-20261115 (Tom, d74: a flat thing stuck on the chair's back): the jacket in this mesh was draped by cloth over a proxy of
    // the old console chair at 2.07/-2.74 (control_dressing.py cloth_jacket). The chair there is now the Dale chair, turned and shaped
    // otherwise (S47SaroPeriodProps), so the cloth stood in the air through its back. Its slot (M_Lived_Cloth, only the jacket) is
    // masked out, the gas bay's way (S47GasBayDoor); the source no longer makes it, and a reimported mesh has no such slot.
    if(const int32 Cloth=C?C->GetMaterialIndex(TEXT("M_Lived_Cloth")):INDEX_NONE;Cloth!=INDEX_NONE)
     if(UMaterialInterface* Masked=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Masked.M_Web_Lit_Masked")))
     {
      UMaterialInstanceDynamic* Gone=UMaterialInstanceDynamic::Create(Masked,C);Gone->SetScalarParameterValue(TEXT("Opacity"),0.f);C->SetMaterial(Cloth,Gone);
      UE_LOG(LogS47Lived,Display,TEXT("S47: lived-in control room: the old chair's draped jacket (slot %d) masked out"),Cloth);
     }
   }
  }
  // The corridor's own dressing hangs off the annex's inside, so it shows and hides with the corridor, not the room.
  if(S.CorridorNode<0)if(UStaticMesh* Corr=OptionalMesh(TEXT("/Game/Lived/Control/SM_Lived_CorridorDressing")))
  {
   const int32 Annex=W->Handle(TEXT("annex.interior"));
   UStaticMeshComponent* C=nullptr;
   if(Annex>=0)S.CorridorNode=PlaceRoomMesh(W,Annex,Corr,TEXT("LivedCorridorDressing"),true,C);
  }
  if(S.DressNode<0)
  {
   if(!S.bMissingSaid)UE_LOG(LogS47Lived,Display,TEXT("S47: lived-in control room: no assets under /Game/Lived/Control; the room as it was"));
   S.bMissingSaid=true;
   return;
  }
  if(S.Lights.Num()==0)
  {
   const FS47WebNode* N=W->Node(Room.I);
   for(const FLivedLamp& L:Lamps)
   {
    ULocalLightComponent* Made=nullptr;
    if(L.bDown)
    {
     USpotLightComponent* Spot=NewObject<USpotLightComponent>(W,L.Name);
     Spot->SetInnerConeAngle(38.f);Spot->SetOuterConeAngle(68.f);
     Spot->SetupAttachment(N->Comp.Get());Spot->SetWorldRotation(FRotator(-90,0,0));
     Made=Spot;
    }
    else
    {
     UPointLightComponent* Point=NewObject<UPointLightComponent>(W,L.Name);
     Point->SetupAttachment(N->Comp.Get());
     Made=Point;
    }
    Made->SetMobility(EComponentMobility::Movable);Made->SetWorldLocation(S47Three::ToUE(L.At));
    Made->SetIntensityUnits(ELightUnits::Lumens);Made->SetIntensity(0);Made->SetLightColor(L.Colour);Made->SetAttenuationRadius(L.Radius);
    Made->SetCastShadows(L.bShadow);Made->SetVolumetricScatteringIntensity(0);Made->SetVisibility(false);
    W->AddInstanceComponent(Made);Made->RegisterComponent();
    S.Lights.Add(Made);
   }
  }
  if(!S.bColliders)
  {
   S.bColliders=true;
   for(const FLivedSolid& D:Solids)W->CollidersMutable(TEXT("saro")).Add({D.X0,D.X1,D.Z0,D.Z1,FString(D.Id),true});
   UE_LOG(LogS47Lived,Display,TEXT("S47: lived-in control room up: floor %s, dressing %s, %d small lamps, %d solids"),S.FloorNode>=0?TEXT("yes"):TEXT("no"),S.DressNode>=0?TEXT("yes"):TEXT("no"),S.Lights.Num(),int32(UE_ARRAY_COUNT(Solids)));
  }
 }
 // The one farmhouse by day (T16-15): its small deep windows let in too little for Lumen alone, so the sky comes in through each, as the control room's
 // windows do (S47SaroRooms WindowSky). Plan metres (S47FarmHouse.cpp Walls): the opening's middle on the inner face, and which way is in.
 struct FHouseWindow{double PlanX,PlanY,Width;FVector In;};
 const FHouseWindow HouseWindows[]={
  {2.5,.3,1.8,FVector(0,0,-1)},{8.,.3,1.2,FVector(0,0,-1)},{10.9,.3,.8,FVector(0,0,-1)},
  {2.2,8.7,1.8,FVector(0,0,1)},{8.9,8.7,1.8,FVector(0,0,1)},
  {.3,6.45,1.3,FVector(-1,0,0)},{11.7,6.85,1.3,FVector(1,0,0)},
 };
 constexpr float HouseWindowLumens=34.f;
 // What a room's walls and floor give back by day, which Lumen alone misses in rooms this small and closed: one soft fill under each ceiling,
 // the hall's too (it has no window of its own). Plan metres. Keeps the room readable to sunset without lighting it like a shop.
 const FVector2D HouseRooms[]={{2.7,2.35},{2.7,6.6},{6.,2.6},{6.,6.6},{8.35,2.35},{10.8,2.35},{9.3,6.6}};
 constexpr float HouseFillLumens=5.f;
 // ALDERETE-V2-20261119: Alderete V2's rooms, both storeys (plan metres and the fill's height over plan 01's floor, under each ceiling:
 // 2.55 downstairs, 5.25 upstairs). Its windows are S47FarmHouseV2's own (the real ones); v1's above stood in V2's walls.
 // (the ground floor's hall has no window: three along it, ALDERETE-V2-20261119 runde 2)
 // ALDERETE-V2-POLISH-20261120: round 2 made up for the dark boards overhead downstairs with fills at 3 (the hall 4) and windows at 1.5.
 // The ceiling there is plaster now (M_Alderete_PlankClean), and with those the rooms came out 17 to 150 % over the one-storey house's
 // in the same views. Downstairs is back at that house's own: fills 1, the hall's three sharing its two's light, and the windows at 1
 // (at 1.2 the rooms were 9 to 40 % over that house's by day and 13 to 46 % at dusk). The utility room behind the living room (3.7, 6.4) has no window and only doorways to the
 // light: it keeps round 2's 3, or it is a black hole seen from the living room. Upstairs is as it was (1 and 1.5).
 constexpr float FillLowV2=1.f,FillHallV2=.67f,FillInnerV2=3.f,WindowLowV2=1.f,WindowUpV2=1.5f;
 const FVector HouseRoomsV2[]={{2.75,2.25,2.25},{3.7,6.4,2.25},{6.,4.5,2.25},{6.,1.6,2.25},{6.,7.4,2.25},{9.2,2.25,2.25},{9.2,6.5,2.25},{1.25,7.8,2.25},
  {4.05,3.05,5.},{8.9,3.05,5.},{1.15,1.5,5.},{3.5,7.3,5.},{9.,7.3,5.}};
 void BuildHouseDay(FState& S,AS47Web* W)
 {
  if(S.HouseDay.Num()||!S47FarmHouse::HasModel())return;
  const bool bV2=S47FarmHouseV2::Has();
  struct FWin{FVector At,In;double Width,Height;float Scale;};
  TArray<FWin> Wins;
  if(bV2)
  {
   // In the room, 6 cm off the wall's inner face (.30 thick; the glass .108 in from its outer face), facing in.
   S47FarmHouseV2::FWindowSpot Sp;
   for(const FString& N:S47FarmHouseV2::WindowNames())if(S47FarmHouseV2::WindowSpot(N,Sp)&&Sp.bReal)Wins.Add({Sp.Glass-Sp.Outward*.252,-Sp.Outward,Sp.Width,Sp.Height,Sp.Storey==1?WindowLowV2:WindowUpV2});
  }
  else for(const FHouseWindow& H:HouseWindows)Wins.Add({S47FarmHouse::Point(H.PlanX,H.PlanY)+FVector(0,1.5,0)+H.In*.06,H.In,H.Width,1.15,1.f});
  for(int32 I=0;I<Wins.Num();++I)
  {
   const FWin& H=Wins[I];
   // Road-local to the SARO area, as S47FarmHouseDoors puts its leaves.
   const FVector At=H.At+FVector(-24,0,300);
   auto* L=NewObject<URectLightComponent>(W,*FString::Printf(TEXT("LivedHouseDay%d"),I));
   L->SetupAttachment(W->GetRootComponent());L->SetMobility(EComponentMobility::Movable);
   L->SetWorldLocation(S47Three::ToUE(At));L->SetWorldRotation(S47Three::DirToUE(H.In).Rotation());
   L->SetSourceWidth(float(H.Width*100));L->SetSourceHeight(float(H.Height*100));L->SetBarnDoorAngle(70.f);L->SetBarnDoorLength(25.f);
   L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(0);L->SetAttenuationRadius(900.f);L->SetCastShadows(true);L->SetVolumetricScatteringIntensity(0);
   L->SetVisibility(false);W->AddInstanceComponent(L);L->RegisterComponent();
   S.HouseDay.Add(L);S.HouseDayScale.Add(H.Scale);
  }
  TArray<FVector> Fills;
  if(bV2)for(const FVector& R:HouseRoomsV2){Fills.Add(S47FarmHouseV2::Point(R.X,R.Y,R.Z));S.HouseFillScale.Add(R.Z>=2.8?1.f:FMath::IsNearlyEqual(R.X,6.)?FillHallV2:FMath::IsNearlyEqual(R.X,3.7)?FillInnerV2:FillLowV2);}
  else for(const FVector2D& R:HouseRooms){Fills.Add(S47FarmHouse::Point(R.X,R.Y)+FVector(0,2.25,0));S.HouseFillScale.Add(1.f);}
  for(int32 I=0;I<Fills.Num();++I)
  {
   auto* F=NewObject<UPointLightComponent>(W,*FString::Printf(TEXT("LivedHouseFill%d"),I));
   F->SetupAttachment(W->GetRootComponent());F->SetMobility(EComponentMobility::Movable);
   F->SetWorldLocation(S47Three::ToUE(Fills[I]+FVector(-24,0,300)));
   F->SetIntensityUnits(ELightUnits::Lumens);F->SetIntensity(0);F->SetAttenuationRadius(430.f);F->SetSourceRadius(60.f);F->SetSoftSourceRadius(120.f);
   F->SetCastShadows(false);F->SetVolumetricScatteringIntensity(0);F->SetVisibility(false);W->AddInstanceComponent(F);F->RegisterComponent();
   S.HouseFill.Add(F);
  }
 }
 void ShowHouseDay(FState& S,US47Main* M)
 {
  if(!S.HouseDay.Num()&&!S.HouseFill.Num())return;
  const bool bArea=M->Mode==US47Main::EMode::Play&&M->IsFreeform()&&M->World&&M->World->Area==TEXT("saro");
  // Only near the house: seven shadowed rect lights cost nothing when they are off.
  const FVector Middle=S47FarmHouse::Point(6,4.5)+FVector(-24,0,300);
  const bool bNear=bArea&&M->Player&&FVector2D(M->Player->Pos.X-Middle.X,M->Player->Pos.Z-Middle.Z).Size()<45;
  const FS47Sky* Sky=M->Life&&M->Life->Sky.IsValid()?M->Life->Sky.Get():nullptr;
  // Full from morning to the late afternoon, then down with the light outside: Daylight() leans on the low sun, so lift it until it really fades.
  const float Day=Sky?float(FMath::Clamp(FMath::Sqrt(FMath::Clamp(Sky->Daylight(),0.,1.))*1.15,0.,1.)):0.f;
  const FLinearColor Tint=FMath::Lerp(FLinearColor(.92f,.96f,1.f),FLinearColor(1.f,.84f,.66f),Sky?float(Sky->Evening):0.f);
  for(int32 I=0;I<S.HouseDay.Num();++I)if(auto* L=S.HouseDay[I].Get())
  {
   const bool bOn=bNear&&Day>.002f;
   L->SetIntensity(bOn?HouseWindowLumens*Day*(S.HouseDayScale.IsValidIndex(I)?S.HouseDayScale[I]:1.f):0.f);L->SetLightColor(Tint);L->SetVisibility(bOn); // (V2: deep reveals, glass and curtains, ALDERETE-V2-20261119)
  }
  for(int32 I=0;I<S.HouseFill.Num();++I)if(auto* F=S.HouseFill[I].Get())
  {
   const bool bOn=bNear&&Day>.002f;
   F->SetIntensity(bOn?HouseFillLumens*Day*(S.HouseFillScale.IsValidIndex(I)?S.HouseFillScale[I]:1.f):0.f);F->SetLightColor(Tint*FLinearColor(1.f,.93f,.82f));F->SetVisibility(bOn);
  }
 }
 // N1110: a kerb only where pavement meets gravel's neighbour, i.e. beside old asphalt lots, never a house; segments stay between the steps and the shoulder.
 bool KerbWanted(bool bAsphalt,bool bHouse){return bAsphalt&&!bHouse;}
 bool KerbSegmentInside(double Front,double FX,double X,double Edge){const double Out=(X-FX)*Front,Max=(Edge-FX)*Front;return Out>=2.2&&Out<=Max-.1;}
 bool KerbSelfTest()
 {
  return KerbWanted(true,false)&&!KerbWanted(false,false)&&!KerbWanted(true,true)
   &&KerbSegmentInside(1,100,103,110)&&!KerbSegmentInside(1,100,109.95,110)&&KerbSegmentInside(-1,100,97,90)&&!KerbSegmentInside(-1,100,101,90);
 }
 // Caliche (T16-15): each building on the street gets ground in front of it, gravel or old asphalt, from its door out to the highway's
 // shoulder, as a decal on whatever ground the land has there; and a concrete curb down each side of it. Buildings from CalicheAccess/assembly.json.
 void BuildTown(FState& S,AS47Web* W)
 {
  if(S.bTownTried)return;
  UMaterialInterface* Gravel=FPackageName::DoesPackageExist(TEXT("/Game/Lived/Town/Materials/M_Lived_LotGravel"))?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Lived/Town/Materials/M_Lived_LotGravel.M_Lived_LotGravel")):nullptr;
  UMaterialInterface* Asphalt=FPackageName::DoesPackageExist(TEXT("/Game/Lived/Town/Materials/M_Lived_LotAsphalt"))?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Lived/Town/Materials/M_Lived_LotAsphalt.M_Lived_LotAsphalt")):nullptr;
  UMaterialInterface* Concrete=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/FarmBuildings/Materials/M_Farm_Concrete.M_Farm_Concrete"));
  UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
  FString Text;TSharedPtr<FJsonObject> J;
  if(!Gravel||!Asphalt||!Cube||!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("CalicheAccess/assembly.json")))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),J)||!J)return;
  const int32 Town=W->Handle(TEXT("world.town.group"));const FS47WebNode* TN=W->Node(Town);
  if(!TN||!TN->Comp.IsValid())return;
  const FVector O=W->Obj(TEXT("world.town.group")).WorldPosition();
  const auto Ground=[&](double X,double Z){return O.Y+S47RoadTerrain::SurfaceY(X-O.X,Z-O.Z);};
  int32 Lots=0,KerbBad=0;
  for(const auto& V:J->GetArrayField(TEXT("buildings")))
  {
   const auto B=V->AsObject();const FString Id=B->GetStringField(TEXT("id"));
   const auto& Root=B->GetArrayField(TEXT("root"));const auto& Foot=B->GetArrayField(TEXT("footprint"));
   const double RX=Root[0]->AsNumber(),RZ=Root[2]->AsNumber(),Front=B->GetNumberField(TEXT("front"));
   const double X0=Foot[0]->AsNumber(),X1=Foot[1]->AsNumber(),Y0=Foot[2]->AsNumber(),Y1=Foot[3]->AsNumber();
   // The facade, and the shoulder's edge (the highway's centre line is x 8000 in this area, its shoulder 6 m out).
   const double FX=RX+(Front>0?X1:X0),Edge=8000-Front*6.;
   const double Out=(Edge-FX)*Front;if(Out<1.5||Out>40)continue;
   const bool bHouse=Id.StartsWith(TEXT("H"));
   const double ZA=RZ-Y1,ZB=RZ-Y0,Half=(ZB-ZA)*.5*(bHouse?.55:1.),ZM=bHouse?RZ-B->GetArrayField(TEXT("door"))[1]->AsNumber():(ZA+ZB)*.5;
   const double XM=FX+Front*Out*.5;
   UMaterialInterface* Mat=Id==TEXT("Cinema")||Id==TEXT("Laundry")||Id==TEXT("Sheriff")?Asphalt:Gravel;
   auto* D=NewObject<UDecalComponent>(W,*FString::Printf(TEXT("LivedLot_%s"),*Id));
   D->SetupAttachment(TN->Comp.Get());D->SetDecalMaterial(Mat);D->SetFadeScreenSize(0.f);D->SortOrder=-1;
   // Projected straight down; local Y runs along the frontage (three z), local Z out to the road (three x). V of the picture is 0 at the building.
   D->DecalSize=FVector(250.f,float(Half*100+60),float(Out*50+40));
   D->SetWorldLocation(S47Three::ToUE(FVector(XM,Ground(XM,ZM),ZM)));D->SetWorldRotation(FRotator(-90.f,0.f,Front>0?0.f:180.f)); // seen 8 Nov: a quarter turn put the long side across the highway
   W->AddInstanceComponent(D);D->RegisterComponent();++Lots;
   // FAB-WORLD-20261119 (Tom: «bruk fab asfalt så det blir likt over alt med fab»): the asphalt lots take the Megascans scan.
   if(Mat==Asphalt)S47Fab1116::DressLot(W,D);
   else S47Fab1123::DressLot(W,D); // FAB-1123 (s47.look.Fab1123): the gravel lots take the gravel road scan, given here as they are made
   // A concrete curb down each side, from the steps out to the shoulder, sitting on the land a segment at a time.
   // N1110: gravel lots run out into the dirt with no kerb; only the old asphalt lots keep one, and a low, worn one (12 cm).
   const bool bKerb=KerbWanted(Mat==Asphalt,bHouse);
   if(bKerb&&Concrete)for(const double Side:{-1.,1.})
   {
    const double Z=ZM+Side*(Half+.08);
    for(double T=2.2;T<Out-.6;T+=1.)
    {
     const double X=FX+Front*(T+.5);
     if(!KerbSegmentInside(Front,FX,X,Edge))++KerbBad;
     auto* C=NewObject<UStaticMeshComponent>(W);C->SetupAttachment(TN->Comp.Get());C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Cube);C->SetMaterial(0,Concrete);
     C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(true);C->RegisterComponent();
     C->SetWorldLocation(S47Three::ToUE(FVector(X,Ground(X,Z)+.02,Z)));C->SetWorldScale3D(FVector(.98,.15,.12));
    }
   }
  }
  S.bTownTried=true;
  UE_LOG(LogS47Lived,Display,TEXT("S47: Caliche frontages: %d lots; kerb placement self-test (N1110) %s"),Lots,KerbSelfTest()&&KerbBad==0?TEXT("PASS"):TEXT("FAIL"));
 }
 // SARO from outside (T16-15): block joints, coping, downspouts, tray, cooling. Room-origin in the site's terms, nothing of the doors or signs under it.
 void BuildOutside(FState& S,AS47Web* W)
 {
  if(S.OutNode>=0&&S.bShellTried)return;
  const int32 Ext=W->Handle(TEXT("ext.group"));
  if(Ext<0)return;
  if(S.OutNode<0)if(UStaticMesh* Out=OptionalMesh(TEXT("/Game/Lived/Saro/SM_Lived_SaroExterior")))
  {
   UStaticMeshComponent* C=nullptr;
   if(W->SaroLayer)
    C=W->SaroLayer->BindSaroPart(W,TEXT("S47SaroPart.lived.LivedSaroExterior"),Ext,TEXT("LivedSaroExterior"),S.OutNode,Out,&FTransform::Identity);
   if(!C)S.OutNode=PlaceRoomMesh(W,Ext,Out,TEXT("LivedSaroExterior"),true,C);
  }
  // SARO-SHELL-20261127: the shell in the same terms as the skin (room-origin in the ext group's, NoCollision); looked for until it is
  // placed or known not to be there
  if(!S.bShellTried)
  {
   UStaticMesh* ShellMesh=OptionalMesh(TEXT("/Game/Lived/Shell/SM_Lived_SaroShell"));
   if(ShellMesh)
   {
    UStaticMeshComponent* ShellComp=nullptr;
    if(W->SaroLayer)
     ShellComp=W->SaroLayer->BindSaroPart(W,TEXT("S47SaroPart.lived.LivedSaroShell"),Ext,TEXT("LivedSaroShell"),S.ShellNode,ShellMesh,&FTransform::Identity);
    if(!ShellComp)S.ShellNode=PlaceRoomMesh(W,Ext,ShellMesh,TEXT("LivedSaroShell"),true,ShellComp);
    if(S.ShellNode<0)return; // (the ext group's component not there yet: again on the next retry)
   }
   S.bShellTried=true;
   const int32 OldRoof=W->Handle(TEXT("ext.house[1]"));
   const FS47WebNode* OldRoofNode=W->Node(OldRoof);
   S.ShellOldNode=OldRoofNode&&OldRoofNode->Name==TEXT("house:roof")?OldRoof:-1;
   UE_LOG(LogS47Lived,Display,TEXT("S47: SARO shell: %s, the web's roof node %d (%s)"),S.ShellNode>=0?TEXT("SM_Lived_SaroShell placed"):TEXT("/Game/Lived/Shell/SM_Lived_SaroShell not there, the web's roof stays"),
    S.ShellOldNode,S.ShellOldNode>=0?TEXT("house:roof"):TEXT("not the expected house:roof, left alone"));
  }
 }
 void Show(FState& S,US47Main* M,AS47Web* W,double Dt)
 {
  const FS47Obj Room=W->Obj(TEXT("room.group"));
  const bool bVisible=M->Mode==US47Main::EMode::Play&&M->World&&M->World->Area==TEXT("saro")&&Room&&Room.Shown();
  if(S.FloorNode>=0)W->ObjAt(S.FloorNode).SetVisible(bVisible);
  if(S.DressNode>=0)W->ObjAt(S.DressNode).SetVisible(bVisible);
  if(S.CorridorNode>=0)
  {
   const FS47Obj Annex=W->ObjAt(W->Handle(TEXT("annex.interior")));
   W->ObjAt(S.CorridorNode).SetVisible(M->Mode==US47Main::EMode::Play&&M->World&&M->World->Area==TEXT("saro")&&Annex&&Annex.Shown());
  }
  if(S.OutNode>=0)
  {
   const FS47Obj Ext=W->ObjAt(W->Handle(TEXT("ext.group")));
   W->ObjAt(S.OutNode).SetVisible(M->Mode==US47Main::EMode::Play&&M->World&&M->World->Area==TEXT("saro")&&Ext&&Ext.Shown());
  }
  static const bool bAuditExterior=FParse::Param(FCommandLine::Get(),TEXT("S47ExteriorAudit"));
  if(bAuditExterior&&S.OutNode>=0)
  {
   const auto* N=W->Node(S.OutNode);
   auto* C=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;
   if(IsValid(C)&&C->IsRegistered()&&IsValid(C->GetOwner()))
   {
    const bool Shown=C->IsVisible()&&!C->bHiddenInGame&&!C->GetOwner()->IsHidden();
    const int32 Bits=int32(Shown)+2*int32(C->LightingChannels.bChannel2)+4*int32(W->IsVisible(S.OutNode));
    if(Bits!=S.ExteriorAudit)
    {
     if(S.ExteriorAudit<0)for(int32 I=0;I<C->GetNumMaterials();++I)
      UE_LOG(LogS47Lived,Display,TEXT("S47 exterior slot %d %s"),I,*GetPathNameSafe(C->GetMaterial(I)));
     S.ExteriorAudit=Bits;
     UE_LOG(LogS47Lived,Display,TEXT("S47 exterior audit level=%d visible=%d channel2=%d node=%d parent=%d slots=%d shadow=%d"),
      int32(W->SaroLayer&&W->SaroLayer->Borrows(C->GetOwner())),int32(Shown),int32(C->LightingChannels.bChannel2),
      S.OutNode,int32(N->Parent==W->Handle(TEXT("ext.group"))),C->GetNumMaterials(),int32(C->CastShadow));
    }
   }
  }
  // SARO-SHELL-20261127: the shell with the skin; the web's slab and plinths off while it is on (given back once when it goes off)
  if(S.ShellNode>=0)
  {
   const bool bShell=CVarSaroShell.GetValueOnGameThread()!=0;
   const FS47Obj ExtObj=W->ObjAt(W->Handle(TEXT("ext.group")));
   // (review 27 Nov: the web's roof goes only while the shell is really drawn in its place; ext shown in any other case keeps its roof)
   const bool bShellShown=bShell&&M->Mode==US47Main::EMode::Play&&M->World&&M->World->Area==TEXT("saro")&&ExtObj&&ExtObj.Shown();
   W->ObjAt(S.ShellNode).SetVisible(bShellShown);
   if(S.ShellOldNode>=0)
   {
    if(bShellShown&&W->IsVisible(S.ShellOldNode)){W->SetVisible(S.ShellOldNode,false);S.bShellHidOld=true;}
    else if(!bShellShown&&S.bShellHidOld){W->SetVisible(S.ShellOldNode,true);S.bShellHidOld=false;}
   }
   if(!S.bShellSaid&&bShell){S.bShellSaid=true;UE_LOG(LogS47Lived,Display,TEXT("S47: SARO shell on (s47.look.SaroShell 1): web node %d hidden %s"),S.ShellOldNode,S.bShellHidOld?TEXT("yes"):TEXT("no"));}
  }
  static const bool bAuditShell=FParse::Param(FCommandLine::Get(),TEXT("S47ShellAudit"));
  if(bAuditShell&&S.ShellNode>=0&&S.ShellOldNode>=0&&M->World&&M->World->Area==TEXT("saro")&&M->Mode==US47Main::EMode::Play)
  {
   const auto* Node=W->Node(S.ShellNode);
   auto* Part=Node?Cast<UStaticMeshComponent>(Node->Comp.Get()):nullptr;
   const auto* Roof=W->Node(S.ShellOldNode);
   auto* Old=Roof?Cast<UPrimitiveComponent>(Roof->Comp.Get()):nullptr;
   if(Part&&Part->IsRegistered()&&Old&&Old->IsRegistered())
   {
    const int32 Bits=(CVarSaroShell.GetValueOnGameThread()!=0?1:0)|(Part->IsVisible()?2:0)
     |(W->IsVisible(S.ShellOldNode)?4:0)|(Part->LightingChannels.bChannel2?8:0);
    if(S.ShellAudit!=Bits)
    {
     if(S.ShellAudit<0)
      for(int32 I=0;I<Part->GetNumMaterials();++I)
       UE_LOG(LogS47Lived,Display,TEXT("S47 shell slot %d %s"),I,*GetPathNameSafe(Part->GetMaterial(I)));
     S.ShellAudit=Bits;
     const bool bLevel=W->SaroLayer&&W->SaroLayer->Borrows(Part->GetOwner());
     UE_LOG(LogS47Lived,Display,TEXT("S47 shell audit level=%d mode=%d visible=%d old=%d oldVisible=%d channel2=%d node=%d roof=%d slots=%d shadow=%d"),
      int32(bLevel),Bits&1,int32(Part->IsVisible()&&!Part->bHiddenInGame&&!Part->GetOwner()->IsHidden()),
      int32(W->IsVisible(S.ShellOldNode)),int32(Old->IsVisible()&&!Old->bHiddenInGame),int32(Part->LightingChannels.bChannel2),S.ShellNode,S.ShellOldNode,Part->GetNumMaterials(),int32(Part->CastShadow));
    }
   }
  }
  // SARO's own power (S47SaroPower.h): all of this goes with it, and comes back when the inside does.
  const float Power=M->SaroNight&&M->SaroNight->Power?float(FMath::Clamp(M->SaroNight->Power->Inner,0.,1.)):1.f;
  S.T+=Dt;
  // Amber: on, with a long breath out now and then. Red: a drive's busy lamp, so never regular.
  const float Amber=FMath::Fmod(S.T,7.3)<.55?.15f:1.f;
  if(S.T>=S.RedNext){S.RedLevel=FMath::FRand()<.45f?1.f:.08f;S.RedNext=S.T+FMath::FRandRange(.07,.5);}
  if(auto* D=S.Green.Get())D->SetVectorParameterValue(TEXT("EmissiveFactor"),S.GreenOn*Power);
  if(auto* D=S.Amber.Get())D->SetVectorParameterValue(TEXT("EmissiveFactor"),S.AmberOn*Power*Amber);
  if(auto* D=S.Red.Get())D->SetVectorParameterValue(TEXT("EmissiveFactor"),S.RedOn*Power*S.RedLevel);
  if(auto* D=S.Bulb.Get())D->SetVectorParameterValue(TEXT("EmissiveFactor"),S.BulbOn*Power);
  for(int32 I=0;I<S.Lights.Num();++I)if(auto* L=S.Lights[I].Get())
  {
   const float Lm=Lamps[I].Lumens*Power;
   L->SetIntensity(bVisible?Lm:0.f);L->SetVisibility(bVisible&&Lm>.001f);
  }
 }
}

void S47Lived::Update(US47Main* Main,double Dt)
{
 static const bool bOff=FParse::Param(FCommandLine::Get(),TEXT("S47LivedOff"));
 if(bOff||!Main||!Main->Web||!Main->Web->IsLoaded())return;
 static TMap<TWeakObjectPtr<US47Main>,TSharedPtr<FState>> States;
 for(auto It=States.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
 TSharedPtr<FState>& Slot=States.FindOrAdd(TWeakObjectPtr<US47Main>(Main));
 if(!Slot)Slot=MakeShared<FState>();
 FState& S=*Slot;
 AS47Web* W=Main->Web.Get();
 if(S.Web.Get()!=W){S=FState();S.Web=W;}
 S.Retry-=FMath::Max(0.,Dt);
 if(S.Retry<=0)
 {
  if((S.DressNode<0||S.CorridorNode<0||!S.bColliders)&&!S.bMissingSaid)BuildControl(S,W);
  BuildOutside(S,W);
  BuildHouseDay(S,W);
  BuildTown(S,W);
  S.Retry=1;
 }
 Show(S,Main,W,Dt);
 ShowHouseDay(S,Main);
}

#if WITH_EDITOR
// Only reached through the isolated two-Web check. No session, placement or player setters.
bool S47ReuseBuildShell(AS47Web* Web, UStaticMeshComponent* Shell)
{
 FState State;
 State.Web=Web;
 BuildOutside(State,Web);
 if(State.ShellNode<0||State.OutNode<0||State.ShellOldNode!=23)return false;
 const int32 Count=Web->PartCount();
 BuildOutside(State,Web);
 const auto* Node=Web->Node(State.ShellNode);
 return Web->PartCount()==Count&&Node&&Node->Name==TEXT("LivedSaroShell")&&Node->Comp.Get()==Shell
  &&Web->NodeOf(Shell)==State.ShellNode&&Node->Parent==Web->Handle(TEXT("ext.group"))
  &&Node->Parent>=0&&Node->bVis&&Shell->GetVisibleFlag()==Web->ObjAt(State.ShellNode).Shown()
  &&Web->UsableAt(Shell).IsEmpty();
}
#endif
