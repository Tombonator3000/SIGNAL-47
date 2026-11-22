#include "S47TripoFleet.h"
#include "S47Fleet.h"
#include "S47Truck.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47Props.h"
#include "S47CarPaint.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TripoFleet,Log,All);
namespace
{
 // The service truck rebuilt from Tom's own (T16-15, Tools/lived/truck): no maker's lettering, a plain face and square wings, the same hubs and cab.
 FString NewTruckPackage(const TCHAR* Name){return FString(TEXT("/Game/Lived/Truck/"))+Name;}
 UStaticMesh* Asset(const TCHAR* Id,const TCHAR* Name)
 {
  const bool bNew=FPackageName::DoesPackageExist(NewTruckPackage(Name));
  const FString Path=bNew?NewTruckPackage(Name)+TEXT(".")+Name:FString::Printf(TEXT("/Game/Licensed/TripoFleet/%s/%s.%s"),Id,Name,Name);
  UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
  if(!Mesh||Mesh->GetNumLODs()!=3||Mesh->GetNumTriangles(0)>100000)return nullptr;
  for(const FStaticMaterial& M:Mesh->GetStaticMaterials())if(!M.MaterialInterface)return nullptr;
  return Mesh;
 }
 UStaticMeshComponent* Part(AS47Web* W,UStaticMesh* Mesh,int32 Parent,const FString& Name,const FVector& At=FVector::ZeroVector,double Heading=0)
 {
  const FS47WebNode* N=W->Node(Parent);if(!N||!N->Comp.IsValid())return nullptr;
  auto* C=NewObject<UStaticMeshComponent>(W);C->SetStaticMesh(Mesh);C->SetupAttachment(N->Comp.Get());
  C->SetMobility(EComponentMobility::Movable);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(true);C->RegisterComponent();
  double E[16];S47Three::Compose(At,S47Three::Euler(0,Heading,0),FVector::OneVector,E);C->SetRelativeTransform(S47Three::MatToUE(E));
  const int32 Node=W->AdoptNode(C,Parent,Name);
  if(Node<0){C->DestroyComponent();return nullptr;}
  // AdoptNode reads translation; keep its logical frame aligned with the
  // rendered component when a parked vehicle has a nonzero heading.
  W->ObjAt(Node).SetRotation(FVector(0,Heading,0));return C;
 }
 bool Within(AS47Web* W,int32 I,int32 Root)
 {
  for(;I>=0;){if(I==Root)return true;const FS47WebNode* N=W->Node(I);if(!N)return false;I=N->Parent;}return false;
 }
 void AddFoot(AS47Web* W,const TCHAR* Area,const FBox& B,const FString& Id)
 {
  FS47Rect R;R.Id=Id;R.MinX=B.Min.X/100.;R.MaxX=B.Max.X/100.;R.MinZ=B.Min.Y/100.;R.MaxZ=B.Max.Y/100.;
  auto& Rows=W->CollidersMutable(Area);if(!Rows.ContainsByPredicate([&](const FS47Rect& O){return O.Id==Id;}))Rows.Add(R);
 }
 void PreserveSideTruck(AS47Web* W)
 {
  const FS47Obj Parent=W->Obj(TEXT("world.grounds.group"));if(!Parent||Parent.Find(TEXT("tripo:retained-service-truck")))return;
  const TCHAR* Names[]={TEXT("SM_Saro07_Body"),TEXT("SM_Saro07_Shell"),TEXT("SM_Saro07_Glass"),TEXT("SM_Saro07_Cabin"),TEXT("SM_Saro07_Branding"),TEXT("SM_Saro07_HeadLens"),TEXT("SM_Saro07_TailLens"),TEXT("SM_Saro07_WheelFL"),TEXT("SM_Saro07_WheelFR"),TEXT("SM_Saro07_WheelRL"),TEXT("SM_Saro07_WheelRR")};
  TArray<UStaticMesh*> Meshes;
  for(int32 I=0;I<UE_ARRAY_COUNT(Names);++I)
  {
   const bool Own=I>=3&&I<=6;const FString P=FString(Own?TEXT("/Game/SaroFleet/"):TEXT("/Game/Free/ServiceFleet/"))+Names[I]+TEXT(".")+Names[I];
   auto* Mesh=LoadObject<UStaticMesh>(nullptr,*P);if(!Mesh)return;Meshes.Add(Mesh);
  }
  auto* Group=Part(W,nullptr,Parent.I,TEXT("tripo:retained-service-truck"),FVector(39,-.576,9.8));if(!Group)return;
  const int32 Root=W->NodeOf(Group);TArray<UStaticMeshComponent*> Made;
  const FVector Wheels[]={FVector(-.8003,.4198,-1.3427),FVector(.8143,.4237,-1.3394),FVector(-.8058,.3730,1.5063),FVector(.8087,.3767,1.5097)};
  for(int32 I=0;I<Meshes.Num();++I)
  {
   FVector At=I>=7?Wheels[I-7]:FVector::ZeroVector;if(I>=7)At.Y=Meshes[I]->GetBounds().BoxExtent.Z/100.;
   auto* C=Part(W,Meshes[I],Root,FString::Printf(TEXT("tripo:retained-truck:%d"),I),At);
   if(!C){for(auto* P:Made)P->DestroyComponent();Group->DestroyComponent();return;}Made.Add(C);
  }
  FBox Bounds(ForceInit);for(auto* C:Made){C->UpdateBounds();Bounds+=C->Bounds.GetBox();}AddFoot(W,TEXT("saro"),Bounds,TEXT("tripo:retained-service-truck"));
  UE_LOG(LogS47TripoFleet,Display,TEXT("S47: complete original SARO truck retained in east side bay; separate walk/drive footprint"));
 }
}

// JEEP2-20261117 (Tom: "Lag nye Jeep"): the truck modelled to his four-view and dashboard references
// (Tools/tripofleet/jeep2_cab.py, jeep2_body.py; imported by import_jeep2.py into /Game/Licensed/TripoFleet/jeep2).
// Pivots are the delivery's anchors.json, r8 of 18 Nov (truck metres: x, up, -nose). Bound only when every mesh is there; -S47OldJeep
// or any missing part leaves the previous Jeep exactly as it was.
namespace
{
 struct FJeep2Part{const TCHAR* Name;FVector At;};
 const FJeep2Part JEEP2[]={
  {TEXT("SM_Jeep2_Cab"),FVector(0,0,0)},
  {TEXT("SM_Jeep2_CabFloor"),FVector(0,0,0)},
  {TEXT("SM_Jeep2_Seats"),FVector(0,0,0)},
  {TEXT("SM_Jeep2_Steering"),FVector(-0.41,1.29,0.08)},
  {TEXT("SM_Jeep2_SpeedFace"),FVector(0,0,0)},
  {TEXT("SM_Jeep2_FuelFace"),FVector(0,0,0)},
  {TEXT("SM_Jeep2_TempFace"),FVector(0,0,0)},
  {TEXT("SM_Jeep2_RadioFace"),FVector(0,0,0)},
  {TEXT("SM_Jeep2_IgnitionKey"),FVector(-0.104,1.172,-0.121)},
  {TEXT("SM_Jeep2_Toggle0"),FVector(-0.013,1.19,-0.123)},
  {TEXT("SM_Jeep2_Toggle1"),FVector(0.054,1.19,-0.123)},
  {TEXT("SM_Jeep2_Toggle2"),FVector(0.117,1.19,-0.123)},
  {TEXT("SM_Jeep2_Toggle3"),FVector(0.177,1.19,-0.123)},
  {TEXT("SM_Jeep2_SwitchLights"),FVector(-0.708,1.305,-0.121)},
  {TEXT("SM_Jeep2_KnobPull"),FVector(-0.708,1.2,-0.127)},
  {TEXT("SM_Jeep2_RadioKnobVolume"),FVector(0.28832,1.3202,-0.116)},
  {TEXT("SM_Jeep2_RadioKnobTune"),FVector(0.59042,1.3202,-0.116)},
  {TEXT("SM_Jeep2_CBKnobSquelch"),FVector(0.51252,1.19288,-0.116)},
  {TEXT("SM_Jeep2_CBMic"),FVector(0.7,1.262,-0.1)},
  {TEXT("SM_Jeep2_CBCord"),FVector(0,0,0)},
  {TEXT("SM_Jeep2_TurnStalk"),FVector(-0.44,1.23104,-0.00688)},
  {TEXT("SM_Jeep2_PedalClutch"),FVector(-0.6,1.05,-0.27)},
  {TEXT("SM_Jeep2_PedalBrake"),FVector(-0.46,1.05,-0.27)},
  {TEXT("SM_Jeep2_PedalGas"),FVector(-0.3,0.615,-0.03)},
  {TEXT("SM_Jeep2_GearLever"),FVector(-0.02,0.77,0.2)},
  {TEXT("SM_Jeep2_TransferLever"),FVector(0.15,0.755,0.1)},
  {TEXT("SM_Jeep2_WiperL"),FVector(-0.39,1.449,-0.3682)},
  {TEXT("SM_Jeep2_WiperR"),FVector(0.18,1.449,-0.3682)},
  {TEXT("SM_Jeep2_SpareWheel"),FVector(0.33,1.13,2.075)}};
 // The four-view's 2.2 m wheelbase: the front axle 0.41 m further back than the Tripo body's, the rear where it was; hubs symmetric.
 const TCHAR* JEEP2_WHEELS[]={TEXT("SM_Jeep2_WheelFL"),TEXT("SM_Jeep2_WheelFR"),TEXT("SM_Jeep2_WheelRL"),TEXT("SM_Jeep2_WheelRR")};
 const FVector JEEP2_HUBS[]={FVector(-.75,.445,-.95),FVector(.75,.445,-.95),FVector(-.75,.445,1.249),FVector(.75,.445,1.249)};
 const double JEEP2_RADIUS=.445;
 // JEEP2-LAMPS-20261118: the lamps money can buy, parts of their own (FS47Fleet::AuxRoofBar, AuxDriving). At = the middle of the
 // set's lenses (anchors.json body.aux_lamps), where its beam starts.
 const FJeep2Part JEEP2_AUX[]={{TEXT("SM_Jeep2_RoofBar"),FVector(0,2.246,1.14)},{TEXT("SM_Jeep2_DrivingLamps"),FVector(0,.89,-1.77)}};
 UStaticMesh* Jeep2Asset(const TCHAR* Name){return Asset(TEXT("jeep2"),Name);}
}
TUniquePtr<FS47Fleet> FS47TripoFleet::InstallJeep2(AS47Web* W,FS47Truck& T)
{
 {
  if(FParse::Param(FCommandLine::Get(),TEXT("S47OldJeep"))||!T.Group||!T.Body||!T.Cab)return {};
  UStaticMesh* BodyMesh=Jeep2Asset(TEXT("SM_Jeep2_Body"));if(!BodyMesh)return {};
  TArray<UStaticMesh*> Cab,Wheels;
  for(const FJeep2Part& P:JEEP2)Cab.Add(Jeep2Asset(P.Name));
  for(const TCHAR* Name:JEEP2_WHEELS)Wheels.Add(Jeep2Asset(Name));
  UMaterialInterface* LiveGauge=W->SharedMid(W->Material(T.Path+TEXT(".m.gauge")).Id);
  if(!LiveGauge||Cab.Contains(nullptr)||Wheels.Contains(nullptr))return {};
  // The live needles, keys and compass card stay (S47Truck places them on the new dash); every other old mesh is retired.
  TSet<int32> Keep;
  for(const TCHAR* Key:{TEXT("needles"),TEXT("keys"),TEXT("compass.card")})
  {
   const FS47Obj O=W->Obj(T.Path+TEXT(".")+Key);if(!O)return {};
   Keep.Add(FString(Key)==TEXT("needles")||FString(Key)==TEXT("compass.card")?O.Parent().I:O.I);
  }
  TArray<int32> Old;
  for(FS47Obj R:{T.Body,T.Shell,T.Cab,W->Obj(T.Path+TEXT(".wheels"))})R.Traverse([&](FS47Obj O)
  {
   const auto* N=W->Node(O.I);if(!N||!N->Comp.IsValid()||!N->Comp->IsA<UStaticMeshComponent>())return;
   bool Retain=false;for(int32 K:Keep)Retain|=Within(W,O.I,K);if(!Retain)Old.AddUnique(O.I);
  });
  auto F=MakeUnique<FS47Fleet>();F->Web=W;F->RetiredNodes=Old;F->bTripoJeep=true;F->bJeep2=true;
  // JEEP2-ROUND2-20261122: which body this is, from its own size (FS47Fleet::Jeep2Reach): its farthest point along the ground from the
  // truck's centre, whichever way the import laid the mesh. r14's spare clamp stood at 2.23 m, past the truck's 2.12; r15's tail ends at 2.11.
  {const FBox B=BodyMesh->GetBoundingBox();F->Jeep2ReachM=FMath::Max(FMath::Max(FMath::Abs(B.Min.X),FMath::Abs(B.Max.X)),FMath::Max(FMath::Abs(B.Min.Y),FMath::Abs(B.Max.Y)))/100.;}
  auto Fail=[&](){for(auto& Made:F->NativeParts)if(Made.IsValid())Made->DestroyComponent();return TUniquePtr<FS47Fleet>();};
  auto* C=Part(W,BodyMesh,T.Body.I,TEXT("jeep2:body:")+T.Path);if(!C)return {};
  F->NativeParts.Add(C);
  for(int32 I=0;I<4;++I)
  {
   auto* P=Part(W,Wheels[I],T.Body.I,FString::Printf(TEXT("jeep2:wheel:%s:%d"),*T.Path,I),JEEP2_HUBS[I]);if(!P)return Fail();
   F->NativeParts.Add(P);F->WheelParts.Add(P);F->WheelAt.Add(JEEP2_HUBS[I]);F->WheelRadius.Add(JEEP2_RADIUS);F->ExpectedWheels.Add(P->GetRelativeTransform());
  }
  F->bJeepWheels=true;
  for(int32 I=0;I<UE_ARRAY_COUNT(JEEP2);++I)
  {
   auto* P=Part(W,Cab[I],T.Body.I,FString::Printf(TEXT("jeep2:cab:%s:%d"),*T.Path,I),JEEP2[I].At);if(!P)return Fail();
   const FString Name=JEEP2[I].Name;
   // the four live faces crop the truck's own dash canvas, as the previous cab's did
   if(Name.EndsWith(TEXT("Face")))for(int32 K=0;K<P->GetNumMaterials();++K)P->SetMaterial(K,LiveGauge);
   if(Name==TEXT("SM_Jeep2_Steering"))F->JeepSteering=W->ObjAt(W->NodeOf(P));
   F->NativeParts.Add(P);
  }
  F->bJeepCab=true;
  // head and tail lenses are their own slots (M_Jeep2_HeadLens, M_Jeep2_TailRed), switched by the same two parameters
  FMaterialParameterInfo Head(TEXT("S47Headlamp"));
  for(int32 I=0;I<C->GetNumMaterials();++I)
  {
   UMaterialInterface* Material=C->GetMaterial(I);FLinearColor MaskDefault;
   if(Material&&Material->GetVectorParameterValue(Head,MaskDefault))if(auto* Mid=C->CreateDynamicMaterialInstance(I))F->HeadMids.Add(Mid);
  }
  if(F->HeadMids.IsEmpty())return Fail();
  // JEEP2-LAMPS-20261118: the bought lamp sets ride along hidden until they are owned (FS47Fleet::SetAuxLamps, FS47Truck::SetAuxLamps).
  // They are not among the 34 parts the Jeep needs: an import from before r9 has none and installs as it did.
  for(int32 I=0;I<FS47Fleet::AuxSets;++I)
  {
   UStaticMesh* Mesh=Jeep2Asset(JEEP2_AUX[I].Name);
   auto* P=Mesh?Part(W,Mesh,T.Body.I,FString::Printf(TEXT("jeep2:aux:%s:%d"),*T.Path,I)):nullptr;if(!P)continue;
   F->AuxParts[I]=P;F->AuxAt[I]=JEEP2_AUX[I].At;
   for(int32 K=0;K<P->GetNumMaterials();++K)
   {
    UMaterialInterface* Material=P->GetMaterial(K);FLinearColor MaskDefault;
    if(Material&&Material->GetVectorParameterValue(Head,MaskDefault))if(auto* Mid=P->CreateDynamicMaterialInstance(K))F->AuxMids[I].Add(Mid);
   }
   const int32 Node=W->NodeOf(P);if(Node>=0)W->ObjAt(Node).SetVisible(false);
  }
  for(int32 I:Old)W->ObjAt(I).SetVisible(false);
  T.DriverEye=FVector(-.41,1.70,.65);
  F->JeepHeadlamps[0]=FVector(-.555,.955,-1.67);F->JeepHeadlamps[1]=FVector(.555,.955,-1.67);
  T.FitJeepCab(true);F->Steer(0);
  F->bReady=true;
  if(T.Path==TEXT("world.saroTruck"))PreserveSideTruck(W);
  UE_LOG(LogS47TripoFleet,Display,TEXT("S47: Jeep 2 installed %s: modelled cab and dashboard, body, four wheels on the 2.2 m wheelbase; %d legacy meshes retired; bought lamp sets fitted roof=%d driving=%d (hidden until owned); body reach %.3f m (%s)"),*T.Path,Old.Num(),F->AuxLampsFitted(FS47Fleet::AuxRoofBar)?1:0,F->AuxLampsFitted(FS47Fleet::AuxDriving)?1:0,F->Jeep2ReachM,F->IsJeep2R15()?TEXT("r15: low bonnet, the tail within 2.12"):TEXT("r14 or older"));
  return F;
 }
}

TUniquePtr<FS47Fleet> FS47TripoFleet::InstallJeep(AS47Web* W,FS47Truck& T)
{
 if(!W||T.Path==TEXT("world.oldTruck"))return {};
 if(auto New=InstallJeep2(W,T))return New;
 const TCHAR* CabNames[]={TEXT("SM_TripoJeep_InteriorBody"),TEXT("SM_TripoJeep_Interior"),TEXT("SM_TripoJeep_Steering"),TEXT("SM_TripoJeep_SpeedFace"),TEXT("SM_TripoJeep_FuelFace"),TEXT("SM_TripoJeep_TempFace"),TEXT("SM_TripoJeep_RadioFace")};
 TArray<UStaticMesh*> CabMeshes;for(const TCHAR* Name:CabNames)CabMeshes.Add(Asset(TEXT("classic_jeep"),Name));
 UMaterialInterface* LiveGauge=W->SharedMid(W->Material(T.Path+TEXT(".m.gauge")).Id);
 const bool CabReady=LiveGauge&&!CabMeshes.Contains(nullptr);
 UStaticMesh* Mesh=CabReady?CabMeshes[0]:Asset(TEXT("classic_jeep"),TEXT("SM_TripoFleet_ClassicJeep"));if(!Mesh||!T.Group||!T.Body||!T.Cab)return {};
 // The wheel-free body and all four hub-relative source wheels form one replacement.
 // A partial import must keep the complete fused body and its existing authored cab.
 const TCHAR* WheelNames[]={TEXT("SM_TripoJeep_WheelBody"),TEXT("SM_TripoJeep_WheelFL"),TEXT("SM_TripoJeep_WheelFR"),TEXT("SM_TripoJeep_WheelRL"),TEXT("SM_TripoJeep_WheelRR")};
 TArray<UStaticMesh*> WheelMeshes;
 if(CabReady)for(const TCHAR* Name:WheelNames)WheelMeshes.Add(Asset(TEXT("classic_jeep"),Name));
 bool WheelsReady=WheelMeshes.Num()==5&&!WheelMeshes.Contains(nullptr);
 // Source has one body atlas. A prepared lens mask is required so switching the
 // headlights can never turn the complete painted Jeep into an emissive object.
 FMaterialParameterInfo Head(TEXT("S47Headlamp"));FLinearColor Value;
 if(!Mesh->GetMaterial(0)->GetVectorParameterValue(Head,Value))return {};
 if(WheelsReady)WheelsReady=WheelMeshes[0]->GetMaterial(0)&&WheelMeshes[0]->GetMaterial(0)->GetVectorParameterValue(Head,Value);
 TSet<int32> Keep;
 for(const TCHAR* Key:{TEXT("needles"),TEXT("keys"),TEXT("compass.card")})
 {
  const FS47Obj O=W->Obj(T.Path+TEXT(".")+Key);if(!O)return {};
  Keep.Add(FString(Key)==TEXT("needles")||FString(Key)==TEXT("compass.card")?O.Parent().I:O.I);
 }
 const int32 Gauge=W->Material(T.Path+TEXT(".m.gauge")).Id;
 if(!CabReady)T.Cab.Traverse([&](FS47Obj O){const auto* N=W->Node(O.I);if(N&&N->Mats.Contains(Gauge))Keep.Add(O.I);});
 TArray<int32> Old;
 for(FS47Obj R:{T.Body,T.Shell,T.Cab,W->Obj(T.Path+TEXT(".wheels"))})R.Traverse([&](FS47Obj O)
 {
  const auto* N=W->Node(O.I);if(!N||!N->Comp.IsValid()||!N->Comp->IsA<UStaticMeshComponent>())return;
  bool Retain=false;for(int32 K:Keep)Retain|=Within(W,O.I,K);if(!Retain)Old.AddUnique(O.I);
 });
 auto* C=Part(W,WheelsReady?WheelMeshes[0]:Mesh,T.Body.I,TEXT("tripo:service-jeep:")+T.Path);if(!C)return {};
 auto F=MakeUnique<FS47Fleet>();F->Web=W;F->RetiredNodes=Old;F->NativeParts.Add(C);F->bTripoJeep=true;
 if(WheelsReady)
 {
  // Exact measured source hubs: retain asymmetric heights and the original wheel
  // orientation. These are not the C10's grounded centres or mirrored wheel copies.
  const FVector At[]={FVector(-.6956192851066589,.44323502155020833,-1.3639821708202362),FVector(.8012761771678925,.4459287308854982,-1.3623809218406677),FVector(-.6950077712535858,.4376322799362242,1.249414473772049),FVector(.8004297316074371,.4430245810071938,1.2492537796497345)};
  const double Radii[]={.442296105902642,.44793655641842634,.44882689183577895,.4421187586267479};

  for(int32 I=0;I<4;++I)
  {
   const FVector Hub=At[I];
   auto* P=Part(W,WheelMeshes[I+1],T.Body.I,FString::Printf(TEXT("tripo:jeep-wheel:%s:%d"),*T.Path,I),Hub);
   if(!P)break;
   F->WheelParts.Add(P);F->WheelAt.Add(Hub);F->WheelRadius.Add(Radii[I]);F->ExpectedWheels.Add(P->GetRelativeTransform());
  }
  F->bJeepWheels=F->WheelParts.Num()==4;
  if(F->bJeepWheels)F->NativeParts.Append(F->WheelParts);
  else
  {
   for(auto& P:F->WheelParts)if(P.IsValid())P->DestroyComponent();
   F->WheelParts.Reset();F->WheelAt.Reset();F->WheelRadius.Reset();F->ExpectedWheels.Reset();C->SetStaticMesh(Mesh);
  }
 }
 if(CabReady)
 {
  for(int32 I=1;I<CabMeshes.Num();++I)
  {
   auto* P=Part(W,CabMeshes[I],T.Body.I,FString::Printf(TEXT("tripo:jeep-cab:%s:%d"),*T.Path,I),I==2?FVector(-.41,1.29,.08):FVector::ZeroVector);
   if(!P){for(auto& Made:F->NativeParts)if(Made.IsValid())Made->DestroyComponent();return {};}
   if(I>=3)for(int32 K=0;K<P->GetNumMaterials();++K)P->SetMaterial(K,LiveGauge);
   if(I==2)F->JeepSteering=W->ObjAt(W->NodeOf(P));
   F->NativeParts.Add(P);
  }
  F->bJeepCab=true;
 }
 for(int32 I=0;I<C->GetNumMaterials();++I)
 {
  UMaterialInterface* Material=C->GetMaterial(I);FLinearColor MaskDefault;
  if(Material&&Material->GetVectorParameterValue(Head,MaskDefault))if(auto* Mid=C->CreateDynamicMaterialInstance(I))F->HeadMids.Add(Mid);
 }
 for(int32 I:Old)W->ObjAt(I).SetVisible(false);
 // These anchors are fitted to the inspected source cabin/lens regions, in
 // existing Truck controller terms (metres, Y up, nose -Z).
 T.DriverEye=FVector(-.41,1.70,.65);
 F->JeepHeadlamps[0]=FVector(-.31,1.18,-1.86);F->JeepHeadlamps[1]=FVector(.41,1.18,-1.86);
 if(WheelsReady&&WheelMeshes[0]->GetPathName().StartsWith(TEXT("/Game/Lived/"))){F->JeepHeadlamps[0]=FVector(-.507,1.135,-1.99);F->JeepHeadlamps[1]=FVector(.613,1.135,-1.99);}
 if(CabReady)
 {
  T.FitJeepCab();F->Steer(0);
  UE_LOG(LogS47TripoFleet,Display,TEXT("S47: authored Jeep cab installed %s; separate steering, circular live dials, radio, pedals and shifters"),*T.Path);
 }
 else for(int32 K:Keep)
 {
  bool Nested=false;for(int32 Other:Keep)if(K!=Other&&Within(W,K,Other)){Nested=true;break;}
  if(!Nested){FS47Obj O=W->ObjAt(K);O.SetPosition(O.Position()+FVector(0,.115,.242));}
 }
 F->bReady=true;
 if(T.Path==TEXT("world.saroTruck"))PreserveSideTruck(W);
 UE_LOG(LogS47TripoFleet,Display,TEXT("S47: source Tripo Jeep bound to %s; original transport/save/entry/exit/instruments retained; %s"),*T.Path,F->bJeepWheels?TEXT("four source wheels roll, steer and follow suspension"):TEXT("complete fused source wheel fallback"));
 return F;
}

void FS47TripoFleet::InstallWorld(AS47Web* W)
{
 if(!W)return;
 auto* Police=Asset(TEXT("police_car"),TEXT("SM_TripoFleet_PoliceCar"));
 auto* Door=Asset(TEXT("police_car"),TEXT("SM_TripoFleet_PoliceCarDoor"));
 // SHERIFF-CAR (Tom 9 November): the county's car is the Fairheaven LT '80 in the sheriff's tan and white (star and SHERIFF on the
 // doors, Tools/freemodels/repaint.py). The Tripo car is a black and white STATE POLICE car: only with -S47TripoPatrol.
 if(Police&&Door&&S47CarPaint::TripoPatrol())AS47Props::RetargetPatrolCar(Police,Door,FVector(-.99,.83,-1.00));
 const FS47Obj Diner=W->Obj(TEXT("world.diner.group"));if(!Diner||Diner.Find(TEXT("tripo:mesa-tractor")))return;
 UStaticMesh* Tractor=Asset(TEXT("heavy_truck"),TEXT("SM_TripoFleet_HeavyTruck"));
 const FS47Obj Original=Diner.Find(TEXT("prop:mesaTruck"));
 if(Tractor&&Original)
 {
  auto* C=Part(W,Tractor,Diner.I,TEXT("tripo:mesa-tractor"),FVector(9.28,0,-14.15),-UE_DOUBLE_PI/2);
  if(C)
  {
   if(const auto* N=W->Node(Original.I))if(auto* Old=Cast<UStaticMeshComponent>(N->Comp.Get())){Old->SetHiddenInGame(true);Old->SetCastShadow(false);}
   C->UpdateBounds();const FBox Bounds=C->Bounds.GetBox();
   for(const TCHAR* Walk:{TEXT("road"),TEXT("diner")})
   {
    for(auto& R:W->CollidersMutable(Walk))if(FMath::IsNearlyEqual(R.MinX,7983.65,.001)&&FMath::IsNearlyEqual(R.MaxX,7994.8,.001)&&FMath::IsNearlyEqual(R.MinZ,1984.4,.001)&&FMath::IsNearlyEqual(R.MaxZ,1987.2,.001))R.bEnabled=false;
    AddFoot(W,Walk,Bounds,TEXT("tripo:mesa-tractor"));
   }
   UE_LOG(LogS47TripoFleet,Display,TEXT("S47: actual Tripo road tractor replaces independent diner rig; rig story proxy preserved; player Jeep stays distinct"));
  }
 }
}
