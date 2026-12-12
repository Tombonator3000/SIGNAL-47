#include "S47CalicheAccess.h"
#include "S47Startup.h"
#include "S47GasBayDoor.h"
#include "S47Convent.h"
#include "S47CemeteryV2.h"
#include "S47CalicheNewHomes.h"
#include "S47TownRemodel.h"
#include "S47TownDay.h"
#include <limits>
#include "S47Main.h"
#include "S47Web.h"
#include "S47TownLevel.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47Inter.h"
#include "S47Three.h"
#include "S47Audio.h"
#include "S47Freeform.h"
#include "S47DoorLoop.h"
#include "S47IndoorDread.h"
#include "S47Props.h"
#include "S47UI.h"
#include "S47RoadTerrain.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace S47CalicheAccess
{
namespace
{
 TWeakObjectPtr<US47Main> Main;
 struct FRoom {FString Id,Use;FVector Root,Hinge;double X0,X1,Y0,Y1,Floor,Front,DoorY,Width,Height,StepGround=0;int32 Steps=1;bool bOpen=true;bool bRemodel=false; /* TOWN-REMODEL-20261118: the building is S47TownRemodel's; the room, its door key, state, lamp switch and place stay here */TWeakObjectPtr<UStaticMeshComponent> Leaf;TWeakObjectPtr<UPointLightComponent> Lamp;};
 TArray<FRoom> Rooms;
 TArray<TWeakObjectPtr<UPrimitiveComponent>> Retired;
 int32 OldChurch=0; // CHURCH-COLONIAL-20261113: parts of the white board church stood up in this world (none while the mission church stands)
 TArray<TWeakObjectPtr<UPointLightComponent>> Lamps;
 // NPC-DAY: the whole town's level (SetLampLevel: a blackout, a flicker) times each room's own (SetRoomLamp: whether anyone is home).
 double LampK=1;TMap<FString,double> RoomK;
 // CALICHE-HOMES: a home's lamp that is not a room's (the trailer, S47CalicheNewHomes), under the same switches.
 struct FExtraLamp {FString Id;TWeakObjectPtr<UPointLightComponent> L;double Lumens=650;};
 TArray<FExtraLamp> ExtraLamps;
 bool HasExtraLamp(const FString& Id){return ExtraLamps.ContainsByPredicate([&](const FExtraLamp& E){return E.Id==Id;});}
 void ApplyLamps();
 struct FExteriorGlow {TWeakObjectPtr<UMaterialInstanceDynamic> Mid;FLinearColor Base;};
 TArray<FExteriorGlow> ExteriorGlows;float LastExteriorMask=-1.f;
 void BindExterior(UStaticMeshComponent* C,const FString& Name,FS47TownLevel* Town=nullptr)
 {
  // Active CalicheAccess replacements, reviewed against the actual 31-Oct imported FBX.
  // Preserve original constant emission; the retired TB2 family's clock driver does not own these parts.
  struct FEntry {const TCHAR* Part;int32 Slot;const TCHAR* Material;};
  const FEntry Entries[]={
   {TEXT("SM_Access_Laundry_Fixtures"),10,TEXT("M_Town_WarmGlow")},
   {TEXT("SM_Access_Feed_Fixtures"),10,TEXT("M_Town_WarmGlow")},
   {TEXT("SM_Access_Church_Fixtures"),6,TEXT("M_Town_ChurchPorchGlow")},
   {TEXT("SM_Access_Cinema_Fixtures"),4,TEXT("M_Town_CinemaBulb")},
   {TEXT("SM_Access_Cinema_Fixtures"),7,TEXT("M_Town_CinemaReaderGlow")},
   {TEXT("SM_Access_Cinema_Fixtures"),6,TEXT("M_Town_CinemaNeonRed")}};
  if(!C||!C->GetStaticMesh()||C->GetStaticMesh()->GetPathName()!=TEXT("/Game/CalicheAccess/")+Name+TEXT(".")+Name)return;
  for(const auto& E:Entries)if(Name==E.Part)
  {
   const auto& Slots=C->GetStaticMesh()->GetStaticMaterials();auto* Material=C->GetMaterial(E.Slot);FLinearColor Base;
   if(!Slots.IsValidIndex(E.Slot)||Slots[E.Slot].MaterialSlotName.ToString()!=E.Material||!Material||Material->GetPathName()!=FString(TEXT("/Game/TownBuildings/Materials/"))+E.Material+TEXT(".")+E.Material||!Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveFactor")),Base))
   {UE_LOG(LogTemp,Error,TEXT("S47 LIGHT01 active Access rejected exact exterior binding %s slot%d %s"),*Name,E.Slot,E.Material);continue;}
   if(auto* Mid=Town?Town->UseMid(C,E.Slot):C->CreateDynamicMaterialInstance(E.Slot))
   {ExteriorGlows.Add({Mid,Base});UE_LOG(LogTemp,Display,TEXT("S47 LIGHT01 active Access exterior %s slot%d %s: original constant base retained, ordinary town daylight mask"),*Name,E.Slot,E.Material);}
  }
 }
 FVector Vec(const TArray<TSharedPtr<FJsonValue>>& A){return FVector(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber());}
 FS47Rect Rect(double X0,double X1,double Z0,double Z1,const FString& Id){FS47Rect R;R.MinX=FMath::Min(X0,X1);R.MaxX=FMath::Max(X0,X1);R.MinZ=FMath::Min(Z0,Z1);R.MaxZ=FMath::Max(Z0,Z1);R.Id=Id;return R;}
 void Retire(UPrimitiveComponent* C){if(C){C->SetHiddenInGame(true,false);C->SetVisibility(false,false);C->SetCastShadow(false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}}
 FRoom* Find(const FString& Id){return Rooms.FindByPredicate([&](const FRoom& R){return R.Id==Id||R.Use==Id||TEXT("town:")+R.Use==Id||TEXT("access:")+R.Id==Id;});}
 void Sync(FRoom& R)
 {
  if(R.bRemodel)S47TownRemodel::PoseMainDoor(R.Id,R.bOpen?1.:0.);
  if(auto* C=R.Leaf.Get())
  {
   const double A=R.bOpen?1.67*R.Front:0.;const FVector Closed=R.Root+FVector(R.Hinge.X,0,-R.Hinge.Y);
   C->SetWorldLocation(S47Three::ToUE(Closed));C->SetWorldRotation(FRotator(0,-FMath::RadiansToDegrees(A),0));
  }
  if(!Main.IsValid()||!Main->Web)return;
  for(const TCHAR* Area:{TEXT("road"),TEXT("diner")})for(auto& C:Main->Web->CollidersMutable(Area))if(C.Id==TEXT("access:door:")+R.Id)C.bEnabled=!R.bOpen;
 }
}
// -S47AccessAudit: exercise Sync in one frame without UseDoor/SetOpenQuietly (both request saves).
bool AuditDoors(US47Main* Owner,TArray<FString>& Lines)
{
 if(!Owner||Main.Get()!=Owner||!Owner->Web||Owner->Web->Area()!=TEXT("diner"))
 {Lines.Add(TEXT("FAIL access audit: town not active"));return false;}
 TSet<FString> Expected={TEXT("Sheriff"),TEXT("Cinema"),TEXT("Feed"),TEXT("Radio"),TEXT("Church"),TEXT("Laundry"),TEXT("Souvenir"),
                        TEXT("H01"),TEXT("H02"),TEXT("H03"),TEXT("H04"),TEXT("H05"),TEXT("H06"),TEXT("H07")};
 TSet<UStaticMeshComponent*> Seen;
 int32 Passed=0;
 for(FRoom& R:Rooms)
 {
  TArray<UStaticMeshComponent*> Leaves;
  double Swing=0;
  bool Ok=Expected.Remove(R.Id)==1;
  if(R.bRemodel)Ok&=S47TownRemodel::AuditMainLeaves(R.Id,Leaves,Swing);
  else Leaves.Add(R.Leaf.Get());
  TArray<FTransform> Before;
  for(auto* C:Leaves)
  {
   if(!IsValid(C)||!C->IsRegistered()||!C->GetStaticMesh()||!C->IsVisible()||C->bHiddenInGame||Seen.Contains(C)
      ||C->GetCollisionEnabled()!=ECollisionEnabled::QueryOnly||C->GetCollisionResponseToChannel(ECC_GameTraceChannel1)!=ECR_Block
      ||C->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block){Ok=false;continue;}
   Seen.Add(C);Before.Add(C->GetComponentTransform());
  }
  TArray<FS47Rect*> Boxes;
  for(const TCHAR* Area:{TEXT("road"),TEXT("diner")})
  {
   const int32 Count=Boxes.Num();
   for(auto& Box:Owner->Web->CollidersMutable(Area))if(Box.Id==TEXT("access:door:")+R.Id)Boxes.Add(&Box);
   Ok&=Boxes.Num()==Count+1;
  }
  if(Ok)
  {
   // The latch, both walk frames and a hand-held pose can disagree. Restore them independently.
   const bool WasOpen=R.bOpen, Road=Boxes[0]->bEnabled, Diner=Boxes[1]->bEnabled;
   for(bool Open:{false,true,false})
   {
    R.bOpen=Open;Sync(R);
    if(Open&&Leaves.Num()==2)
     Ok&=Leaves[0]->GetComponentRotation().Yaw*Leaves[1]->GetComponentRotation().Yaw<0;
    Ok&=IsOpen(R.Id)==Open&&Boxes[0]->bEnabled!=Open&&Boxes[1]->bEnabled!=Open;
    for(int32 I=0;I<Leaves.Num();++I)
    {
     const FTransform Now=Leaves[I]->GetComponentTransform();
     const double Angle=FMath::Abs(Now.Rotator().Yaw);
     Ok&=Now.GetLocation().Equals(Before[I].GetLocation(),.1)&&Now.GetScale3D().Equals(Before[I].GetScale3D(),.001)
        &&(Open?Angle>90.&&Angle<100.:Angle<.01);
    }
   }
   R.bOpen=WasOpen;
   if(R.bRemodel)S47TownRemodel::PoseMainDoor(R.Id,Swing);
   Boxes[0]->bEnabled=Road;Boxes[1]->bEnabled=Diner;
   for(int32 I=0;I<Leaves.Num();++I)
   {
    Leaves[I]->SetWorldTransform(Before[I]);
    Ok&=Leaves[I]->GetComponentTransform().Equals(Before[I],.001);
   }
   Ok&=IsOpen(R.Id)==WasOpen&&Boxes[0]->bEnabled==Road&&Boxes[1]->bEnabled==Diner;
  }
  Passed+=Ok?1:0;
  Lines.Add(FString::Printf(TEXT("%s access door %s leaves=%d blockers=%d"),Ok?TEXT("PASS"):TEXT("FAIL"),*R.Id,Leaves.Num(),Boxes.Num()));
 }
 const bool All=Expected.IsEmpty()&&Rooms.Num()==14&&Passed==14&&Seen.Num()==18;
 Lines.Add(FString::Printf(TEXT("%s access audit rooms=%d/14 leaves=%d/18"),All?TEXT("PASS"):TEXT("FAIL"),Passed,Seen.Num()));
 if (FParse::Param(FCommandLine::Get(), TEXT("S47ConventAudit")))
 {
  const bool Back = S47Convent::AuditAccess(Owner, Lines);
  Lines.Add(Back ? TEXT("PASS convent audit") : TEXT("FAIL convent audit"));
  return All && Back;
 }
 return All;
}

bool MoveNearestDoor(const FVector& At,double Range)
{
 FRoom* Best=nullptr;double Near=Range;
 for(FRoom& R:Rooms)if(auto* C=R.Leaf.Get();(C||R.bRemodel)&&!R.bOpen)
 {
  // (TOWN-REMODEL-20261118: a rebuilt building's main door has its leaves in S47TownRemodel: the middle of its opening)
  FVector P,Normal;if(C)P=S47Three::ToThree(C->GetComponentLocation());else if(!DoorAt(R.Id,P,Normal))continue;
  const double D=FVector2D::Distance(FVector2D(P.X,P.Z),FVector2D(At.X,At.Z));
  if(D<Near&&D>1.4){Near=D;Best=&R;}
 }
 // CHURCH-CEMETERY-20261113 (s47.place.CemeteryGateByItself): the cemetery's gate is one of the town's doors here too: shut, within reach
 // and nearer than any room's, it swings open by itself, slowly
 FVector Gate;
 if(S47CemeteryV2::GateShut(Gate))
 {
  const double D=FVector2D::Distance(FVector2D(Gate.X,Gate.Z),FVector2D(At.X,At.Z));
  if(D<Near&&D>1.4){S47CemeteryV2::OpenByItself();return true;}
 }
 return Best&&UseDoor(Best->Id);
}
namespace{void ApplyLamps()
{
 for(const FRoom& R:Rooms)if(auto* P=R.Lamp.Get())P->SetIntensity(float(650.*FMath::Clamp(LampK,0.,1.5)*FMath::Clamp(RoomK.FindRef(R.Id,1.),0.,1.)));
 for(const FExtraLamp& E:ExtraLamps)if(auto* P=E.L.Get())P->SetIntensity(float(E.Lumens*FMath::Clamp(LampK,0.,1.5)*FMath::Clamp(RoomK.FindRef(E.Id,1.),0.,1.)));
}}
void SetLampLevel(double K)
{
 LampK=K;ApplyLamps();
}
void SetRoomLamp(const FString& Id,double K)
{
 const FRoom* R=Find(Id);if(!R&&!HasExtraLamp(Id))return;
 const FString Key=R?R->Id:Id;
 if(FMath::Clamp(K,0.,1.)==1.)RoomK.Remove(Key);else RoomK.Add(Key,FMath::Clamp(K,0.,1.));
 ApplyLamps();
}
void AddLamp(const FString& Id,UPointLightComponent* Light,double Lumens)
{
 if(!Light||Id.IsEmpty())return;
 ExtraLamps.RemoveAll([&](const FExtraLamp& E){return E.Id==Id;});ExtraLamps.Add({Id,Light,Lumens});ApplyLamps();
}
double TownLampLevel() { return FMath::Clamp(LampK,0.,1.5); }
double LampLevel(const FString& Id)
{
 const FRoom* R=Find(Id);if(!R&&!HasExtraLamp(Id))return 0;
 return FMath::Clamp(LampK,0.,1.5)*FMath::Clamp(RoomK.FindRef(R?R->Id:Id,1.),0.,1.);
}
bool RoomMiddle(const FString& Id,FVector& Out)
{
 const FRoom* R=Find(Id);if(!R)return false;
 Out=R->Root+FVector((R->X0+R->X1)*.5,R->Floor,-(R->Y0+R->Y1)*.5);
 return true;
}
bool RoomAt(const FVector& At,FString& OutId)
{
 for(const FRoom& R:Rooms)
 {
  const double LX=At.X-R.Root.X,LY=R.Root.Z-At.Z;
  if(LX>=R.X0&&LX<=R.X1&&LY>=R.Y0&&LY<=R.Y1){OutId=R.Id;return true;}
 }
 return false;
}
bool DoorAt(const FString& Id,FVector& OutMiddle,FVector& OutNormal)
{
 const FRoom* R=Find(Id);if(!R)return false;
 OutMiddle=FVector(R->Root.X+(R->Front>0?R->X1:R->X0),R->Root.Y+R->Floor,R->Root.Z-R->DoorY);
 OutNormal=FVector(R->Front>0?1:-1,0,0);
 return true;
}
TArray<FVector> OutsideWalls(const FString& Id,double Out,double Step)
{
 TArray<FVector> Spots;const FRoom* R=Find(Id);if(!R||Step<=.05)return Spots;
 // TOWN-REMODEL-20261118: a rebuilt building says itself where its windows can be looked in at.
 if(R->bRemodel){Spots=S47TownRemodel::PeekSpots(R->Id);if(Spots.Num())return Spots;}
 const double Y=R->Root.Y+R->Floor;
 // Room-local x runs east, y runs north (Root.Z minus world z), as in RoomAt.
 const auto At=[&](double LX,double LY){Spots.Add(FVector(R->Root.X+LX,Y,R->Root.Z-LY));};
 for(double LY=R->Y0+Step*.5;LY<R->Y1;LY+=Step){At(R->X0-Out,LY);At(R->X1+Out,LY);}
 for(double LX=R->X0+Step*.5;LX<R->X1;LX+=Step){At(LX,R->Y0-Out);At(LX,R->Y1+Out);}
 return Spots;
}
void PoseDoor(const FString& Id,double K)
{
 FRoom* R=Find(Id);if(!R)return;
 if(K<0){Sync(*R);return;}
 if(R->bRemodel){S47TownRemodel::PoseMainDoor(R->Id,K);return;}
 if(auto* C=R->Leaf.Get())
 {
  const double A=K*1.67*R->Front;
  C->SetWorldLocation(S47Three::ToUE(R->Root+FVector(R->Hinge.X,0,-R->Hinge.Y)));C->SetWorldRotation(FRotator(0,-FMath::RadiansToDegrees(A),0));
 }
}
void SetOpenQuietly(const FString& Id,bool bOpen)
{
 FRoom* R=Find(Id);if(!R)return;
 R->bOpen=bOpen;
 // The collider goes with the state; the leaf stays where the hand has it until it is let go.
 if(Main.IsValid()&&Main->Web)for(const TCHAR* Area:{TEXT("road"),TEXT("diner")})for(auto& C:Main->Web->CollidersMutable(Area))if(C.Id==TEXT("access:door:")+R->Id)C.bEnabled=!R->bOpen;
 if(Main.IsValid())Main->RequestAutosave(false);
}
bool HasDoor(const FString& Id){return Find(Id)!=nullptr;}
bool OldChurchStands(bool bConventPresent){return !bConventPresent;}
int32 OldChurchParts(){return OldChurch;}
bool SameDoor(const FString& A,const FString& B){const auto* R=Find(A);return R&&R==Find(B);}
bool IsOpen(const FString& Id){const auto* R=Find(Id);return R&&R->bOpen;}
bool UseDoor(const FString& Id)
{
 FRoom* R=Find(Id);if(!R)return false;
 // TOWN-REMODEL-20261118: a rebuilt building outside its hours: locked from outside (never from inside, never its closed_entry).
 if(R->bRemodel&&!R->bOpen&&S47TownRemodel::MainDoorLocked(R->Id)){if(Main.IsValid()&&Main->UI)Main->UI->Toast(TEXT("Locked."),3);return true;}
 // Ordinary close only: do not enable the closed blocker around its on-foot user.
 // Use the same inflated rectangle/contact tolerance as Walker; Restore/Sync stay authoritative.
 if(R->bOpen&&Main.IsValid()&&Main->Player&&Main->World&&Main->Web&&!Main->World->bDriving
    &&(Main->World->Area==TEXT("road")||Main->World->Area==TEXT("diner")))
 {
  const auto* P=Main->Player.Get();const double Radius=P->Radius,E=1e-8;
  for(const auto& C:Main->Web->CollidersMutable(Main->World->Area))if(C.Id==TEXT("access:door:")+R->Id
     &&P->Pos.X+Radius>C.MinX+E&&P->Pos.X-Radius<C.MaxX-E
     &&P->Pos.Z+Radius>C.MinZ+E&&P->Pos.Z-Radius<C.MaxZ-E)
  {
   if(Main->UI)Main->UI->Toast(TEXT("Step clear of the doorway before closing it."),3);
   return true;
  }
 }
 R->bOpen=!R->bOpen;Sync(*R);if(Main.IsValid())Main->RequestAutosave(false);
 if(Main.IsValid()&&Main->Audio)Main->Audio->Sfx(Main->Audio->Or(TEXT("door_latch"),TEXT("switch")),FS47Sound());
 return true;
}
void Init(US47Main* M)
{
 Main=M;Rooms.Reset();Retired.Reset();OldChurch=0;Lamps.Reset();ExtraLamps.Reset();LampK=1;RoomK.Reset();ExteriorGlows.Reset();LastExteriorMask=-1.f;if(!M||!M->Web||!M->Inter)return;
 // TOWN-REMODEL-20261118: the rebuilt buildings first (those asked for and whole): what they take the place of is left out below.
 S47Startup::Mark(TEXT("caliche access before town remodel")); // LAG-STARTUP-20261126 (log only)
 S47TownRemodel::Init(M);
 AS47Web* W=M->Web;FString Text;TSharedPtr<FJsonObject> J;
 // A room's door to use: its prompt, the door visit's and the door loop's say in it. (The rebuilt buildings' main doors too.)
 const auto AddDoorUse=[M](AS47Web* Web,const FString& Id,int32 Node)
 {
  FS47Interactable It;It.Id=TEXT("access:")+Id;It.Object=FS47Obj(Web,Node);It.Range=2.7;
  It.Label=[Id]
  {
   const FString Visit=Main.IsValid()&&Main->Freeform&&Main->Freeform->IndoorDread?Main->Freeform->IndoorDread->DoorLabel(TEXT("access:")+Id):FString();
   // NPC-DAY-FOLLOW-20261123 (s47.town.DeputyEvening): a house whose owner is in and up answers a knock (S47TownDay::DoorLabel)
   FString Day;if(Visit.IsEmpty()&&S47TownDay::DoorLabel(Id,Day))return Day;
   return !Visit.IsEmpty()?Visit:IsOpen(Id)?FString(TEXT("Close door")):S47TownRemodel::MainDoorLocked(Id)?FString(TEXT("Locked")):FString(TEXT("Open door"));
  };
  It.Use=[Id]
  {
   // Something on the other side of this one just now: E is about that, not the door as such.
   if(Main.IsValid()&&Main->Freeform&&Main->Freeform->IndoorDread&&Main->Freeform->IndoorDread->DoorPressed(TEXT("access:")+Id))return;
   // N1110 (N1110-7): a room's door while something is after the player, or the door loop's chase running: it leads back inside.
   if(Main.IsValid()&&Main->Freeform&&Main->Freeform->DoorLoop&&Main->Freeform->DoorLoop->Use(TEXT("access:")+Id))return;
   if(S47TownDay::DoorUse(Id))return; // NPC-DAY-FOLLOW-20261123: knocked at, and answered
   UseDoor(Id);
  };
  M->Inter->Add(It);
 };
 // A rebuilt building's room: where it stands, its footprint and its main door, from its contract.
 const auto TakeRemodel=[](FRoom& R)
 {
  S47TownRemodel::FAccessRoom Re;if(!S47TownRemodel::AccessRoom(R.Id,Re))return -2;
  R.bRemodel=true;R.Root=Re.Root;R.X0=Re.X0;R.X1=Re.X1;R.Y0=Re.Y0;R.Y1=Re.Y1;R.Floor=0;R.Front=Re.Front;R.DoorY=Re.DoorY;R.Width=Re.Width;R.Height=Re.Height;R.bOpen=Re.bOpen;R.Hinge=FVector::ZeroVector;
  if(R.Use.IsEmpty())R.Use=Re.Use;
  return Re.DoorNode;
 };
 if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("CalicheAccess/assembly.json")))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),J)||!J)return;
 if(J->GetStringField(TEXT("status"))!=TEXT("NATIVE_READY"))return;
 const int32 Parent=W->Handle(TEXT("world.town.group"));const auto* PN=W->Node(Parent);if(!PN||!PN->Comp.IsValid())return;const TWeakObjectPtr<USceneComponent> ParentComp=PN->Comp;
 const auto Parts=J->GetObjectField(TEXT("parts"));TMap<FString,UStaticMesh*> Meshes;
 // CALICHE-HOMES: an optional part (the new homes', from other houses' models) that will not load leaves its own building out, not the town.
 TSet<FString> Unbuilt;int32 Bound=0;
 for(const auto& Pair:Parts->Values)
 {
  const auto R=Pair.Value->AsObject();auto* Mesh=LoadObject<UStaticMesh>(nullptr,*R->GetStringField(TEXT("asset")));
  bool bOptional=false;R->TryGetBoolField(TEXT("optional"),bOptional);
  if((!Mesh||Mesh->GetNumLODs()!=3)&&bOptional){Unbuilt.Add(R->GetStringField(TEXT("family")));continue;}
  if(!Mesh||Mesh->GetNumLODs()!=3)return;Meshes.Add(FString(Pair.Key.ToView()),Mesh);
 }
 for(const auto& V:J->GetArrayField(TEXT("buildings")))
 {
  const auto B=V->AsObject();FRoom R;R.Id=B->GetStringField(TEXT("id"));B->TryGetStringField(TEXT("interact"),R.Use);if(R.Use==TEXT("laundro"))R.Use=TEXT("laundromat");R.Root=Vec(B->GetArrayField(TEXT("root")));R.Hinge=Vec(B->GetArrayField(TEXT("hinge")));
  const auto& F=B->GetArrayField(TEXT("footprint"));R.X0=F[0]->AsNumber();R.X1=F[1]->AsNumber();R.Y0=F[2]->AsNumber();R.Y1=F[3]->AsNumber();R.Floor=B->GetNumberField(TEXT("floor"));R.Front=B->GetNumberField(TEXT("front"));
  const auto& D=B->GetArrayField(TEXT("door"));R.DoorY=D[1]->AsNumber();R.Width=D[2]->AsNumber();R.Height=D[3]->AsNumber();
  // CHURCH-COLONIAL-20261113 (Tom: "bytt til kolonikirka"): with the bought pack here San Isidro is the mission church (S47Convent).
  // The room, its root, floor, door, lamp and place for events stay; the old shell, glass, interior and fixtures, their walls and
  // furniture are left out (never both), and the door leaf is made to fit the arch (hung on the same jamb).
  const bool bConvent=!OldChurchStands(S47Convent::Present())&&R.Id==TEXT("Church");
  if(bConvent){R.Width=S47Convent::Plan().DoorWidth;R.Height=S47Convent::Plan().DoorHeight;R.Hinge.Y=-R.Width*.5;}
  const int32 RemodelDoor=TakeRemodel(R);const bool bRemodel=R.bRemodel;
  if(!bRemodel&&Unbuilt.Contains(R.Id)){UE_LOG(LogTemp,Warning,TEXT("S47: Caliche access: %s left out, a part of it did not load"),*R.Id);continue;}
  // CALICHE-HOMES: a house set down on another's model sits on the land where it stands (its highest corner, so no floor is under
  // the ground; the shell's foundation reaches a metre down), and every part of it with it.
  double Lift=0;bool bSeat=false;B->TryGetBoolField(TEXT("ground_seat"),bSeat);
  if(bSeat)
  {
   const FVector O=W->Obj(TEXT("world.town.group")).WorldPosition();double Seat=-1e9;
   for(const double LX:{R.X0,(R.X0+R.X1)*.5,R.X1})for(const double LY:{R.Y0,(R.Y0+R.Y1)*.5,R.Y1})Seat=FMath::Max(Seat,O.Y+S47RoadTerrain::SurfaceY(R.Root.X+LX-O.X,R.Root.Z-LY-O.Z));
   Lift=Seat-R.Root.Y;R.Root.Y=Seat;
  }
  FString OldPrefix;B->TryGetStringField(TEXT("old_prefix"),OldPrefix);
  if(!OldPrefix.IsEmpty())for(int32 I=0;W->Node(I);++I)if(const auto* N=W->Node(I);N->Name.StartsWith(TEXT("town-production:")+OldPrefix))if(auto* C=Cast<UPrimitiveComponent>(N->Comp.Get())){Retired.Add(C);Retire(C);}
  const TArray<TSharedPtr<FJsonValue>>* RetireProps=nullptr;
  if(B->TryGetArrayField(TEXT("retire_props"),RetireProps))for(const auto& P:*RetireProps)
   for(int32 I=0;W->Node(I);++I)if(const auto* N=W->Node(I);N->Name==P->AsString())if(auto* C=Cast<UPrimitiveComponent>(N->Comp.Get())){Retired.Add(C);Retire(C);}
  double Legacy=-1;if(B->TryGetNumberField(TEXT("legacy_door_holder"),Legacy))if(const auto* N=W->Node(int32(Legacy)))
   for(int32 I:N->Children)if(const auto* Child=W->Node(I))if(auto* C=Cast<UPrimitiveComponent>(Child->Comp.Get())){Retired.Add(C);Retire(C);}
  for(const auto& Pair:Parts->Values)
  {
   const auto P=Pair.Value->AsObject();if(P->GetStringField(TEXT("family"))!=R.Id)continue;
   const FString Name(Pair.Key.ToView());const bool Door=P->GetStringField(TEXT("role"))==TEXT("door");
   if(bRemodel)continue; // (its shell, glass, interior, fixtures and door are the rebuilt building's own)
   if(bConvent&&!Door)continue;
   if(R.Id==TEXT("Church")&&!Door)++OldChurch;
   const FVector At=S47Three::ToUE(Vec(P->GetArrayField(TEXT("root")))+FVector(0,Lift,0));
   const bool Fixed=!Door&&P->GetStringField(TEXT("role"))==TEXT("static");
   const FName Key=Fixed?FS47TownLevel::RemodelKey(TEXT("access"),Name):NAME_None;
   if(Fixed&&W->TownLevel)
   {
    // Keep seated rooms aligned with their live floors, steps and door leaves.
    const FTransform Plan(FQuat::Identity,At);
    if(auto* Part=W->TownLevel->Claim(Key,&Plan,Meshes[Name],FS47TownLevel::EProp::Access))
    {
     W->AdoptNode(Part,Parent,TEXT("caliche-access:")+Name);
     BindExterior(Part,Name,W->TownLevel.Get());++Bound;
     continue;
    }
   }
   auto* C=NewObject<UStaticMeshComponent>(W);C->SetupAttachment(ParentComp.Get());C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Meshes[Name]);
   if(Fixed)C->ComponentTags.AddUnique(Key);
   // CALICHE-HOMES: another colour of the same house, by its slot's name (the shells' own MI_Homes_ instances).
   const TSharedPtr<FJsonObject>* Over=nullptr;
   if(P->TryGetObjectField(TEXT("material_overrides"),Over)&&Over&&Over->IsValid())for(const auto& O:(*Over)->Values)
   {
    const int32 Slot=C->GetMaterialIndex(FName(*FString(O.Key.ToView())));FString Path;
    if(Slot!=INDEX_NONE&&O.Value->TryGetString(Path))if(auto* Mat=LoadObject<UMaterialInterface>(nullptr,*Path))C->SetMaterial(Slot,Mat);
   }
   const bool Glass=Name.EndsWith(TEXT("Glass"));C->SetCollisionEnabled(Glass?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,Glass?ECR_Ignore:ECR_Block);C->SetCastShadow(!Glass);if(Door)C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);C->RegisterComponent();C->SetWorldLocation(At);
   if(bConvent&&Door){const FVector Size=Meshes[Name]->GetBounds().BoxExtent*2.;C->SetWorldScale3D(FVector(1,Size.Y>1?R.Width*100./Size.Y:1.,Size.Z>1?R.Height*100./Size.Z:1.));}
   const int32 Node=W->AdoptNode(C,Parent,TEXT("caliche-access:")+Name);
   BindExterior(C,Name);
   if(Door)
   {
    R.Leaf=C;AddDoorUse(W,R.Id,Node);
   }
  }
  if(bRemodel&&RemodelDoor>=0)AddDoorUse(W,R.Id,RemodelDoor);
  if(bConvent)S47Convent::Build(M,R.Root+FVector(0,R.Floor,0),ParentComp.Get(),Parent,Meshes.FindRef(TEXT("SM_Access_Church_Door")));
  else if(R.Id==TEXT("Church"))S47Convent::LevelGround(M,R.Root+FVector(0,R.Floor,0)); // (the ground mesh is level there whichever church stands)
  // Replace the former solid building rectangle with actual perimeter walls and an opening.
  const FS47Rect Foot=Rect(R.Root.X+R.X0,R.Root.X+R.X1,R.Root.Z-R.Y1,R.Root.Z-R.Y0,TEXT("access:room:")+R.Id);
  const double FX=R.Root.X+(R.Front>0?R.X1:R.X0),DZ=R.Root.Z-R.DoorY;
  if(!bRemodel)for(const TCHAR* Area:{TEXT("road"),TEXT("diner")})
  {
   auto& Cs=W->CollidersMutable(Area);
   for(auto& C:Cs)if(C.MinX>=Foot.MinX-.3&&C.MaxX<=Foot.MaxX+1.0&&C.MinZ>=Foot.MinZ-.3&&C.MaxZ<=Foot.MaxZ+.3&&C.MaxX-C.MinX>2&&C.MaxZ-C.MinZ>2){C.bEnabled=false;C.MinX=C.MinZ=1e9;C.MaxX=C.MaxZ=1e9+.01;}
   // Former solid door stoop/blockers must no longer seal the actual aperture.
   for(auto& C:Cs)if(C.MinX>FX-1.1&&C.MaxX<FX+3.5&&C.MinZ<DZ&&C.MaxZ>DZ&&C.MaxZ-C.MinZ<FMath::Max(R.Width+1.2,12.)){C.bEnabled=false;C.MinX=C.MinZ=1e9;C.MaxX=C.MaxZ=1e9+.01;}
   const FString Prefix=TEXT("access:wall:")+R.Id;const double Back=R.Front>0?Foot.MinX:Foot.MaxX;
   // (the mission church has its own walls and furniture, S47Convent; the door's piece is this room's as ever)
   if(!bConvent){Cs.Add(Rect(Back-.12,Back+.12,Foot.MinZ,Foot.MaxZ,Prefix));Cs.Add(Rect(Foot.MinX,Foot.MaxX,Foot.MinZ-.12,Foot.MinZ+.12,Prefix));Cs.Add(Rect(Foot.MinX,Foot.MaxX,Foot.MaxZ-.12,Foot.MaxZ+.12,Prefix));
   Cs.Add(Rect(FX-.12,FX+.12,Foot.MinZ,DZ-R.Width/2,Prefix));Cs.Add(Rect(FX-.12,FX+.12,DZ+R.Width/2,Foot.MaxZ,Prefix));}
   Cs.Add(Rect(FX-.11,FX+.11,DZ-R.Width/2+.04,DZ+R.Width/2-.04,TEXT("access:door:")+R.Id));
   if(!bConvent)for(const auto& CV:B->GetArrayField(TEXT("furniture"))){const auto& A=CV->AsArray();Cs.Add(Rect(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber(),A[3]->AsNumber(),TEXT("access:furniture:")+R.Id));}
   W->ZonesMutable(Area).Add(Foot);
   W->ZonesMutable(Area).Add(Rect(FX-1.5,FX+1.5,DZ-R.Width/2-.4,DZ+R.Width/2+.4,TEXT("access:entry:")+R.Id));
  }
  // Actual continuous entry apron/plinth; root and interior stay fixed to retained story anchors.
  auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
  if(Cube&&Mat&&!bRemodel)
  {
   const double Platform=R.Root.Y+R.Floor;
   const FVector O=W->Obj(TEXT("world.town.group")).WorldPosition();
   const double Ground=O.Y+S47RoadTerrain::SurfaceY(FX-O.X+R.Front*3.,DZ-O.Z);
   const double Low=FMath::Min(Ground-.3,Platform-.4),High=R.Root.Y+R.Floor-.015;
   R.StepGround=Ground;R.Steps=FMath::Clamp(FMath::CeilToInt(FMath::Abs(Platform-Ground)/.15),1,16);
   // (the mission church's yard is level with its floor where the ground has been made so: no plinth, no step)
   const bool bLevel=bConvent&&FMath::Abs(Platform-Ground)<.08;
   if(!bLevel){
   auto* C=NewObject<UStaticMeshComponent>(W);C->SetupAttachment(ParentComp.Get());C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Cube);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->RegisterComponent();C->SetWorldLocation(S47Three::ToUE(FX+R.Front*.65,(Low+High)/2,DZ));C->SetWorldScale3D(FVector(1.5,R.Width+.7,High-Low));
   auto* Mid=UMaterialInstanceDynamic::Create(Mat,W);Mid->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(0x777366));Mid->SetScalarParameterValue(TEXT("Roughness"),.95f);C->SetMaterial(0,Mid);W->AdoptNode(C,Parent,TEXT("caliche-access:entry-plinth:")+R.Id);
   for(int32 K=1;K<=R.Steps;++K)
   {
    const double Top=FMath::Lerp(Platform,Ground,double(K)/R.Steps),Bottom=FMath::Min(Ground-.2,Top-.18),At=(R.Id==TEXT("Sheriff")?1.63:1.4)+.32*(K-.5);
    auto* Step=NewObject<UStaticMeshComponent>(W);Step->SetupAttachment(ParentComp.Get());Step->SetMobility(EComponentMobility::Movable);Step->SetStaticMesh(Cube);Step->SetMaterial(0,Mid);Step->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Step->SetCollisionResponseToAllChannels(ECR_Ignore);Step->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);Step->RegisterComponent();Step->SetWorldLocation(S47Three::ToUE(FX+R.Front*At,(Top+Bottom)/2,DZ));Step->SetWorldScale3D(FVector(.32,R.Width+.7,Top-Bottom));W->AdoptNode(Step,Parent,TEXT("caliche-access:entry-step:")+R.Id);
   }
   }
  }
  if(!bRemodel){auto* L=NewObject<UPointLightComponent>(W);L->SetupAttachment(ParentComp.Get());L->SetMobility(EComponentMobility::Movable);L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(650);L->SetLightColor(FLinearColor(1,.84,.63));L->SetAttenuationRadius(800);L->SetMaxDrawDistance(9500.f);L->SetCastShadows(true);L->RegisterComponent();L->SetWorldLocation(S47Three::ToUE(R.Root+FVector((R.X0+R.X1)/2,2.6,-(R.Y0+R.Y1)/2)));Lamps.Add(L);R.Lamp=L;}
  Rooms.Add(R);Sync(Rooms.Last());
 }
 // TOWN-REMODEL-20261118: the rebuilt 1420 AM has a room here too (the old station is S47Props' and has none): its door key, state
 // and place for events, as the other rebuilt buildings'.
 if(const FString Extra=S47TownRemodel::ExtraAccessRoom();!Extra.IsEmpty())
 {
  FRoom R;R.Id=Extra;R.Hinge=FVector::ZeroVector;R.Floor=0;const int32 Node=TakeRemodel(R);
  if(R.bRemodel){if(Node>=0)AddDoorUse(W,R.Id,Node);Rooms.Add(R);Sync(Rooms.Last());}
 }
 // (TOWN-REMODEL-20261118: not while the rebuilt station stands: the old lobby's door is retired with the old station)
 if(S47TownRemodel::ExtraAccessRoom().IsEmpty())for(int32 I=0;W->Node(I);++I)if(const auto* N=W->Node(I);N->Name==TEXT("prop:radioStationDoor"))
 {
  FS47Interactable It;It.Id=TEXT("access:radioLobbyDoor");It.Object=FS47Obj(W,I);It.Range=2.7;
  It.Label=[]{return AS47Props::IsDoorOpen(TEXT("radioLobbyDoor"))?FString(TEXT("Close studio lobby door")):FString(TEXT("Open studio lobby door"));};It.Use=[]{AS47Props::UseDoor(TEXT("radioLobbyDoor"));};M->Inter->Add(It);
 }
 for(const TCHAR* Door:{TEXT("gasDoor"),TEXT("radioLobbyDoor")})if(!AS47Props::IsDoorOpen(Door))AS47Props::UseDoor(Door);
 UE_LOG(LogTemp,Display,TEXT("S47: Caliche playtest access ready, %d physical rooms and movable entry doors; %d exact exterior daylight bindings"),Rooms.Num(),ExteriorGlows.Num());
 UE_LOG(LogTemp,Display,TEXT("S47 Town: Caliche access bound %d"),Bound);
 S47CalicheNewHomes::Build(M);
 Update();
}
void Update()
{
 for(const auto& C:Retired)Retire(C.Get());
 if(!Main.IsValid()||!Main->Web)return;
 S47CalicheNewHomes::Update(Main.Get());
 S47GasBayDoor::Update(Main.Get()); // GAS-BAY-DOOR-20261113: the bay's roll-up door, by hand
 S47Convent::Update(Main.Get()); // CHURCH-COLONIAL-20261113: the sacristy's back door, the night lamps
 S47TownRemodel::Update(Main.Get()); // TOWN-REMODEL-20261118: the rebuilt buildings' lights, the truck's boxes
 const FString Area=Main->Web->Area();
 const bool bTownArea=Area==TEXT("road")||Area==TEXT("diner");
 for(const FRoom& R:Rooms)if(UPointLightComponent* L=R.Lamp.Get())
 {
  const double D2=!Main->Player?0.0:FVector::DistSquared(Main->Player->Pos,S47Three::ToThree(L->GetComponentLocation()));
  const bool bVis=bTownArea&&(!Main->Player||D2<=95.0*95.0);
  const bool bNear=!Main->Player||D2<=35.0*35.0;
  const bool bWant=bVis&&bNear;
  if(L->IsVisible()!=bVis)L->SetVisibility(bVis);
  if((L->CastShadows!=0)!=bWant)L->SetCastShadows(bWant);
 }
 const float Mask=Main->Web->ExteriorDaylightMask(Main->Web->FloodSet(TEXT("town")),1);
 if(Mask==LastExteriorMask)return;LastExteriorMask=Mask;
 for(const auto& G:ExteriorGlows)if(auto* Mid=G.Mid.Get())Mid->SetVectorParameterValue(TEXT("EmissiveFactor"),G.Base*Mask);
}
void Save(const S47J::FObj& State)
{
 if(!State)return;auto Doors=S47J::New();for(const FRoom& R:Rooms)S47J::Set(Doors,*R.Id,R.bOpen);for(const TCHAR* Door:{TEXT("gasDoor"),TEXT("radioLobbyDoor")})S47J::Set(Doors,Door,Find(Door)?IsOpen(Door):AS47Props::IsDoorOpen(Door)); /* (TOWN-REMODEL-20261118: the rebuilt station's room answers for radioLobbyDoor while it stands, so a save made with it does not shut the old lobby) */S47J::Set(Doors,TEXT("gasBay"),S47GasBayDoor::IsOpen());S47J::Set(Doors,TEXT("churchBack"),S47Convent::BackOpen());S47J::Set(Doors,TEXT("cemeteryGate"),S47CemeteryV2::GateOpen());S47J::Set(State,TEXT("calicheAccessDoors"),Doors);
 S47TownRemodel::Save(State); // TOWN-REMODEL-20261118: the rebuilt buildings' other doors
}
void Restore(const S47J::FObj& State)
{
 const auto Doors=S47J::Obj(State,TEXT("calicheAccessDoors"));for(FRoom& R:Rooms){R.bOpen=S47J::Bool(Doors,*R.Id,R.bRemodel?R.bOpen:true);Sync(R);} // (a rebuilt building's main door: as its contract starts it when the save has none)
 for(const TCHAR* Door:{TEXT("gasDoor"),TEXT("radioLobbyDoor")})if(AS47Props::IsDoorOpen(Door)!=S47J::Bool(Doors,Door,true))AS47Props::UseDoor(Door);
 S47GasBayDoor::SetOpen(S47J::Bool(Doors,TEXT("gasBay"),false),true); // (a new game's, and an old save's: shut)
 S47Convent::RestoreBack(Doors); // (CHURCH-COLONIAL-20261113: the sacristy's back door, shut in a new game)
 S47CemeteryV2::SetGateOpen(S47J::Bool(Doors,TEXT("cemeteryGate"),false),true); // (CHURCH-CEMETERY-20261113: the cemetery's gate, shut in a new game and in an older save)
 S47TownRemodel::Restore(State);
}

double FloorAt(double X,double Z){return FloorAt(X,Z,std::numeric_limits<double>::quiet_NaN());}
double FloorAt(double X,double Z,double RefY)
{
 for(const FRoom& R:Rooms)
 {
  // TOWN-REMODEL-20261118: a rebuilt building's own floors (its ground storey's, its platforms and descents), nothing of the old room's.
  if(R.bRemodel){double Y=0;if(S47TownRemodel::FloorAt(X,Z,FMath::IsNaN(RefY)?R.Root.Y:RefY,Y))return Y;continue;}
  const double LX=X-R.Root.X,LY=R.Root.Z-Z;
  if(LX>=R.X0&&LX<=R.X1&&LY>=R.Y0&&LY<=R.Y1)return R.Root.Y+R.Floor;
  const double FX=R.Front>0?R.X1:R.X0,D=(LX-FX)*R.Front;
  const bool Apron=R.Id==TEXT("Sheriff")?LY>=R.Y0-.3&&LY<=R.Y1+.3:FMath::Abs(LY-R.DoorY)<R.Width/2+.35;
  const double Start=R.Id==TEXT("Sheriff")?1.63:1.4;
  if(D>=0&&D<=Start&&Apron)return R.Root.Y+R.Floor;
  if(R.Id==TEXT("Feed")&&D>=0&&D<=2.6&&LY>=R.Y0&&LY<=R.Y1)return R.Root.Y+R.Floor;
  if(D>Start&&D<=Start+.32*R.Steps&&FMath::Abs(LY-R.DoorY)<R.Width/2+.35)
  {
   const int32 K=FMath::Clamp(FMath::CeilToInt((D-Start)/.32),1,R.Steps);
   return FMath::Lerp(R.Root.Y+R.Floor,R.StepGround,double(K)/R.Steps);
  }
 }
 return std::numeric_limits<double>::quiet_NaN();
}
}
