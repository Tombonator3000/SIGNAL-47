// ARRAY-WORK-20261120: the array's faults, sectors, repair steps, sabotage and alarm in the world (S47ArrayWork.h has the rules).
#include "S47FreeformWorld.h"
#include "S47ArrayWork.h"
#include "S47Freeform.h"
#include "S47FieldRadio.h"
#include "S47Fx.h"
#include "S47Main.h"
#include "S47Audio.h"
#include "S47Web.h"
#include "S47UI.h"
#include "S47Kit.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47World.h"
#include "NiagaraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

using EArrayFault=S47ArrayWork::EFault;
namespace S47ArrayWorkWorldLocal
{
 const TCHAR* const ArwArcSystem=TEXT("/Game/Signal47/FX/NS_S47_ArcSparks.NS_S47_ArcSparks");
 const FLinearColor ArwSparkColor(1.f,.74f,.42f,1.f),ArwFlashColor(.55f,.72f,1.f);
 FString ArwNumbers(const TArray<const TCHAR*>& Dishes){TArray<FString> Out;for(const TCHAR* D:Dishes)Out.Add(D);return FString::Join(Out,TEXT(" "));}
 int32 ArwDishIndex(const AS47Web* W,const FString& Id){if(W)for(int32 I=0;I<W->DishCount();++I)if(W->DishId(I)==Id)return I;return INDEX_NONE;}
 // The item of the Index-th unit a branch takes (its needs in order: the far branch's motor first, then its relay)
 FString ArwUnitItem(const FS47ArrayWear::FBranch& B,int32 Index){for(const auto& N:B.Needs){if(Index<N.Count)return N.Item;Index-=N.Count;}return FString();}
}

FVector FS47FreeformWorld::CabinetPoint(const FString& Dish) const{return InteractionPoint(TEXT("field:")+Dish);}
bool FS47FreeformWorld::TestPower() const{return M&&M->Freeform&&(!M->Freeform->PowerFault()||HasBackupPower());}

EArrayFault FS47FreeformWorld::DishFault(const FString& Dish,bool* bSabotage) const
{
 if(bSabotage)*bSabotage=false;
 if(const FS47ArrayWear::FBranch* B=Wear.BranchOfDish(Dish))return S47ArrayWork::BranchFault(B->Id);
 if(HasArrayFault()&&Dish==ServiceTarget)
 {
  if(bSabotage)*bSabotage=bSabotaged;
  return ServiceKind==EArrayFault::None?EArrayFault::Skewed:ServiceKind; // an old relay order is a relay fault (its dish is not shown skewed)
 }
 return EArrayFault::None;
}
bool FS47FreeformWorld::DishWorking(const FString& Dish) const{return DishFault(Dish)==EArrayFault::None;}
TArray<FString> FS47FreeformWorld::DownDishes() const
{
 TArray<FString> Out;
 for(int32 N=1;N<=27;++N){const FString D=FString::Printf(TEXT("S-%02d"),N);if(!DishWorking(D))Out.Add(D);}
 return Out;
}
FString FS47FreeformWorld::DishStatus(const FString& Dish) const
{
 bool bSab=false;const EArrayFault K=DishFault(Dish,&bSab);
 if(K==EArrayFault::None)return TEXT("OK");
 if(!S47ArrayWork::Faults()||(Dish==ServiceTarget&&HasArrayFault()&&ServiceKind==EArrayFault::None))return Wear.BranchOfDish(Dish)?TEXT("OUT OF SERVICE"):TEXT("OFF REMOTE");
 return S47ArrayWork::StatusWord(K,bSab&&S47ArrayWork::Sabotage());
}
bool FS47FreeformWorld::SectorRule() const{return Wear.bActive&&S47ArrayWork::Sectors();}
bool FS47FreeformWorld::SkyHeard(double Az) const
{
 if(!SectorRule())return true;
 return S47ArrayWork::Covered(Az,[this](const FString& D){return DishWorking(D);});
}
FString FS47FreeformWorld::HeardBy(double Az,uint32 Salt) const
{
 if(!S47ArrayWork::Sectors())return FString();
 // A whole array (an older save, a test's fixture) names a dish of the sector all the same
 return S47ArrayWork::HeardBy(Az,Salt,[this](const FString& D){return DishWorking(D);});
}
FString FS47FreeformWorld::LightsDish(uint32 Salt) const
{
 TArray<FString> Pick;for(const FString& D:Repaired)if(DishWorking(D))Pick.Add(D);
 if(Pick.IsEmpty())for(const FString& D:S47ArrayWork::CoreDishes())if(DishWorking(D))Pick.Add(D);
 return Pick.IsEmpty()?FString():Pick[int32((Salt*2654435761u)%uint32(Pick.Num()))];
}
FVector2D FS47FreeformWorld::ArrayAim() const
{
 FVector2D Aim(180,45);
 if(M&&M->Web)for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishRemoteAvailable(I)){Aim=FVector2D(M->Web->DishAz(I),M->Web->DishEl(I));break;}
 return Aim;
}
void FS47FreeformWorld::ApplySkew(int32 Dish,bool bSkew)
{
 // A burnt relay leaves the drive half way: the dish swings round and sags, slowly, as it lets go
 if(!M||!M->Web||Dish<0||Dish>=M->Web->DishCount())return;
 if(bSkew)M->Web->PointDish(Dish,S47ArrayWork::SkewAz(PreAz),S47ArrayWork::SkewEl,1.1,true);
 else{const FVector2D Aim=ArrayAim();const double DAz=Aim.X-M->Web->DishAz(Dish),DEl=Aim.Y-M->Web->DishEl(Dish);M->Web->PointDish(Dish,Aim.X,Aim.Y,FS47ArrayWear::RepairSlew(DAz,DEl),true);}
}
void FS47FreeformWorld::ServiceMended()
{
 if(ServiceKind==EArrayFault::Skewed)ApplySkew(ServiceDishIndex(),false);
 Repaired.AddUnique(ServiceTarget);
 if(bSabotaged)UE_LOG(LogTemp,Display,TEXT("S47: array work: sabotaged %s mended"),*ServiceTarget);
 ServiceKind=EArrayFault::None;bSabotaged=false;SabTrace=0;
 PlaceTrace();
}
void FS47FreeformWorld::AckAlarm()
{
 if(!Alarm.Live())return;
 UE_LOG(LogTemp,Display,TEXT("S47: array alarm acknowledged (%s)"),*FString::Join(Alarm.Ringing,TEXT(" ")));
 Alarm.Ack();AlarmTold=0;
 if(M&&M->Audio)M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.5f});
 if(M)M->RequestAutosave();
}
bool FS47FreeformWorld::SabotageDish(const FString& Dish)
{
 if(!Ready()||HasArrayFault())return false;
 if(!S47ArrayWork::Sabotage())return TriggerServiceFault(false,Dish); // as before: a plain relay fault
 const int32 Day=M->Freeform->Day();
 return TriggerServiceFault(false,Dish,S47ArrayWork::DrawSabotage(uint32(M->Freeform->Seed()),Day,OrdinaryServiceSerial),true);
}

// ---- sparks, the arc's crackle and the flash at a cabinet ----
void FS47FreeformWorld::ShortAt(const FVector& At,bool bBig)
{
 if(!M||!M->Web||At.IsNearlyZero())return;
 USceneComponent* Root=M->Web->GetRootComponent();
 if(!SabSparks.IsValid()&&Root)if(UNiagaraComponent* C=S47Fx::Make(M->Web.Get(),Root,S47ArrayWorkWorldLocal::ArwArcSystem,TEXT("ArrayWorkSparks"))){C->SetWorldRotation(FRotator::ZeroRotator);C->SetWorldScale3D(FVector::OneVector);SabSparks=C;}
 if(UNiagaraComponent* C=SabSparks.Get())
 {
  C->SetWorldLocation(S47Three::ToUE(At+FVector(0,.55,0)));
  C->SetVariableInt(TEXT("User.SparkCount"),bBig?28:12);
  C->SetVariableLinearColor(TEXT("User.SparkColor"),S47ArrayWorkWorldLocal::ArwSparkColor);
  C->SetVariableVec3(TEXT("User.Direction"),FVector(FMath::FRandRange(-.4f,.4f),FMath::FRandRange(-.4f,.4f),-1));
  C->SetVariableFloat(TEXT("User.GroundZ"),float(S47Three::ToUE(At).Z));
  C->SetRandomSeedOffset(int32(++SabSlot%100000));C->Activate(true);
 }
 if(!SabFlash.IsValid()&&Root)
 {
  UPointLightComponent* L=NewObject<UPointLightComponent>(M->Web.Get(),TEXT("ArrayWorkShortFlash"));
  L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(Root);L->SetIntensityUnits(ELightUnits::Lumens);
  L->SetIntensity(0);L->SetLightColor(S47ArrayWorkWorldLocal::ArwFlashColor);L->SetAttenuationRadius(900);L->SetSourceRadius(6);
  L->SetCastShadows(false);L->SetVolumetricScatteringIntensity(0);L->SetVisibility(false);L->RegisterComponent();SabFlash=L;
 }
 if(UPointLightComponent* L=SabFlash.Get()){L->SetWorldLocation(S47Three::ToUE(At+FVector(0,.6,0)));L->SetVisibility(true);}
 SabFlashLeft=bBig?.7:.35;
 if(M->Audio)
 {
  FS47Sound O;O.At=At+FVector(0,.5,0);O.Gain=bBig?.9f:.5f;O.Rate=FMath::FRandRange(.92f,1.08f);
  M->Audio->Sfx(S47ArrayWork::Synth(M->Audio.Get(),TEXT("arc")),O);
 }
 UE_LOG(LogTemp,Verbose,TEXT("S47: array work: short at %.1f %.1f (%s)"),At.X,At.Z,bBig?TEXT("the failure"):TEXT("again"));
}
void FS47FreeformWorld::PlaceTrace()
{
 // The hatch forced (the real cabinet door hangs open: StepServiceDoor), its cover dropped by the foot, the latch scraped bright, and by the
 // trace's kind a cut cable with bright copper ends or prints in the dust going away from the cabinet. Only at the sabotaged dish, while
 // it is broken. The boxes are the station's (made hidden in Build, as the S-03 panel is) and moved here: a mesh first made at the moment
 // of the sabotage did not draw in the stills.
 static constexpr int32 TraceCount=10;
 const bool bShow=bActive&&S47ArrayWork::Sabotage()&&ServiceSabotaged()&&SabTrace>0&&M&&M->Web&&TraceParts.Num()==TraceCount;
 const int32 Want=bShow?SabTrace:0;
 if(Want==TraceShown&&(!bShow||TraceDish==ServiceTarget))return;
 TraceShown=Want;TraceDish=bShow?ServiceTarget:FString();
 if(!bShow){for(FS47Obj O:TraceParts)if(O){O.SetVisible(false);if(const auto* N=O.W->Node(O.I))if(auto* C=Cast<UPrimitiveComponent>(N->Comp.Get()))C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}return;}
 PlaceServiceDoor();
 const double Y=DoorYaw;const FVector Out(-FMath::Cos(Y),0,FMath::Sin(Y)),Side(FMath::Sin(Y),0,FMath::Cos(Y));
 // (the door face's height is the S-03 cabinet's; out in the field the ground is where the cabinet's own point stands)
 const FVector Cab=CabinetPoint(ServiceTarget);
 const FVector Face=DoorFace.IsNearlyZero()?Cab:FVector(DoorFace.X,Cab.IsNearlyZero()?DoorFace.Y:Cab.Y,DoorFace.Z);
 const FVector Foot(Face.X,Face.Y+.012,Face.Z);
 const bool bTurned=FMath::Abs(FMath::Sin(Y))>.7; // the boxes stand square to the world: the way out of the door is world X, or world Z when turned
 const auto Sized=[bTurned](double Across,double Up,double Along){return bTurned?FVector(Across,Up,Along):FVector(Along,Up,Across);};
 struct FPut{FVector At,Size;bool bOn;};
 const FPut Puts[TraceCount]={
  {Face+Out*.30+Side*.30+FVector(0,.62,0),Sized(.03,.12,.16),Want>0},          // the latch plate prised bright
  {Foot+Out*.62-Side*.35+FVector(0,.20,0),Sized(.03,.40,.42),Want>0},          // the hatch's cover wrenched off, against the foot
  {Foot+Out*.72+Side*.12+FVector(0,.03,0),Sized(.05,.05,.70),Want==2},         // a feed cable pulled out and cut,
  {Foot+Out*1.08+Side*.12+FVector(0,.03,0),Sized(.07,.07,.07),Want==2},        // its copper ends bright
  {Foot+Out*1.2+Side*.36+FVector(0,.03,0),Sized(.07,.07,.07),Want==2},
  {Foot+Out*.75-Side*.14,Sized(.13,.012,.24),Want==3},                          // prints in the dust going away
  {Foot+Out*1.2+Side*.16,Sized(.13,.012,.24),Want==3},
  {Foot+Out*1.65-Side*.14,Sized(.13,.012,.24),Want==3},
  {Foot+Out*2.1+Side*.16,Sized(.13,.012,.24),Want==3},
  {Foot+Out*2.55-Side*.14,Sized(.13,.012,.24),Want==3}};
 for(int32 K=0;K<TraceCount&&K<TraceParts.Num();++K)if(FS47Obj O=TraceParts[K])
 {
  // moved as PlaceServiceDoor moves the panel; the node's own scale (StageBox's rule)
  if(const auto* N=O.W->Node(O.I))if(auto* C=Cast<UPrimitiveComponent>(N->Comp.Get())){C->SetWorldLocation(S47Three::ToUE(Puts[K].At));C->SetCollisionEnabled(Puts[K].bOn?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);}
  O.SetScale(Puts[K].Size);O.SetVisible(!Puts[K].bOn);O.SetVisible(Puts[K].bOn);
 }
 UE_LOG(LogTemp,Display,TEXT("S47: array work: sabotage trace %d at %s, face %.2f %.2f %.2f, yaw %.2f"),Want,*ServiceTarget,Face.X,Face.Y,Face.Z,Y);
}
bool FS47FreeformWorld::SabotagePhotoBody(FBox& OutBox,TArray<const UPrimitiveComponent*>& OutParts,FString& OutDish) const
{
 OutBox=FBox(ForceInit);OutParts.Reset();OutDish.Empty();
 if(TraceShown<=0||!M||!M->Web)return false;
 for(const FS47Obj& O:TraceParts)if(O)if(const auto* N=O.W->Node(O.I))if(const auto* C=Cast<UPrimitiveComponent>(N->Comp.Get()))if(C->IsVisible()){OutBox+=C->Bounds.GetBox();OutParts.Add(C);}
 // the forced hatch itself is part of what is photographed
 for(const FS47Obj& O:{FieldLid,Lid})if(O)if(const auto* N=O.W->Node(O.I))if(const auto* C=Cast<UPrimitiveComponent>(N->Comp.Get()))if(C->IsVisible()&&FVector::Dist(C->Bounds.Origin,S47Three::ToUE(DoorFace))<200){OutBox+=C->Bounds.GetBox();OutParts.Add(C);}
 OutDish=TraceDish;
 return OutParts.Num()>0;
}

// ---- the branch job in steps at its junction cabinet ----
FString FS47FreeformWorld::BranchPartTitle(const FString& Part) const{FString T=SupplyTitle(Part);if(!T.IsEmpty())T[0]=FChar::ToUpper(T[0]);return T;}
void FS47FreeformWorld::OpenBranchSteps(const FS47ArrayWear::FBranch& B)
{
 if(!Ready()||!M->UI)return;
 using S47ArrayWork::EStep;
 const FString Id(B.Id);const bool bMine=Wear.Job==Id;const EStep Step=bMine?EStep(Wear.Step):EStep::Closed;
 const EArrayFault K=S47ArrayWork::BranchFault(Id);const int32 Units=Wear.NeedUnits(Id);
 TArray<S47Kit::FW> R;
 R.Add(S47Kit::Banner(TEXT("BRANCH STATUS"),FString::Printf(TEXT("%d antennas out of service: %s"),B.Dishes.Num(),*S47ArrayWorkWorldLocal::ArwNumbers(B.Dishes)),
  FString::Printf(TEXT("From here you can see it on each of them: %s."),*S47ArrayWork::Reading(K)),S47ArrayWork::StatusWord(K,false),-1));
 if(Step==EStep::Closed)
 {
  const bool bFree=Wear.Job.IsEmpty();
  R.Add(S47Kit::Text(TEXT("The junction box is shut. Open it to see what has failed.")));
  R.Add(S47Kit::Button(TEXT("Open the junction box"),[this,Id]{BranchStep(Id,0);},true,bFree,FString(TEXT("Another branch's box is open: finish that one first."))));
 }
 else if(Step==EStep::Opening||Step==EStep::Swapping||Step==EStep::Closing||Step==EStep::Testing)
  R.Add(S47Kit::Text(Step==EStep::Testing?TEXT("Test running: the drives are turning the dishes back up to the array."):Step==EStep::Closing?TEXT("Closing the box."):Step==EStep::Opening?TEXT("Opening the box."):TEXT("Swapping the part.")));
 else
 {
  R.Add(S47Kit::Text(S47ArrayWork::Inside(K,false)));
  // each part in the order it goes in, fitted ones ticked off
  int32 Unit=0;
  for(const auto& N:B.Needs)
  {
   const int32 Fitted=FMath::Clamp(Wear.Swapped-Unit,0,N.Count);const int32 Have=InventoryCount(N.Item);const int32 Still=N.Count-Fitted;
   R.Add(S47Kit::Status(BranchPartTitle(N.Item),Fitted>=N.Count?TEXT("FITTED"):Have>=Still?TEXT("IN POUCH"):TEXT("MISSING"),Fitted>=N.Count?1:Have>=Still?0:-1,FString::Printf(TEXT("Fitted %d of %d / in your pouch: %d"),Fitted,N.Count,Have),true));
   Unit+=N.Count;
  }
  if(Wear.Swapped<Units)
  {
   const FString Part=S47ArrayWorkWorldLocal::ArwUnitItem(B,Wear.Swapped);const bool bHave=InventoryCount(Part)>0;
   R.Add(S47Kit::Button(FString::Printf(TEXT("Swap in a %s (about %.0f s)"),*SupplyTitle(Part),S47ArrayWork::SwapSeconds(Part)),[this,Id]{BranchStep(Id,1);},true,bHave,
    FString(Part==TEXT("splice_kit")?TEXT("No splice in your pouch: make one up at CALIBRATION / REPAIR from two good antenna leads and foil."):TEXT("None in your pouch: Caliche sells them; unpack the parcel at GARAGE RECEIVING."))));
  }
  else
  {
   R.Add(S47Kit::Button(TEXT("Close the box and run the movement test"),[this,Id]{BranchStep(Id,2);},true,true));
   if(!TestPower())R.Add(S47Kit::Small(TEXT("NO POWER: the movement test needs mains or the backup generator running behind the control room.")));
  }
 }
 if(!TestPower()&&Step!=EStep::Open)R.Add(S47Kit::Small(TEXT("NO POWER at SARO: the movement test after a repair needs mains or the backup generator.")));
 M->UI->Open(S47Kit::Shell(M->UI,FString(B.Title)+TEXT(" JUNCTION / ")+B.Junction,S47Kit::Col(R),760));
}
bool FS47FreeformWorld::BranchStep(const FString& BranchId,int32 What)
{
 using S47ArrayWork::EStep;
 const FS47ArrayWear::FBranch* B=FS47ArrayWear::Branch(BranchId);
 if(!Ready()||!B||!Wear.bActive||Wear.IsRestored(BranchId))return false;
 const FVector At=CabinetPoint(B->Junction);
 if(!Near(At,S47ArrayWork::StepReach)){Change(FString::Printf(TEXT("%s: work at its junction beside %s."),B->Title,B->Junction));return false;}
 FS47Sound Here;Here.At=At+FVector(0,.5,0);Here.Gain=.7f;
 if(What==0)
 {
  if(!Wear.Job.IsEmpty())return false;
  Wear.Job=BranchId;Wear.Step=int32(EStep::Opening);Wear.JobSeconds=0;Wear.Swapped=0;StepSaid.Empty();
  if(M->Audio)M->Audio->Sfx(TEXT("doorMetal"),Here);
  if(M->UI)M->UI->Close(true);
  Change(FString(B->Title)+TEXT(": opening the junction box."));return true;
 }
 if(Wear.Job!=BranchId||Wear.Step!=int32(EStep::Open))return false;
 if(What==1)
 {
  if(Wear.Swapped>=Wear.NeedUnits(BranchId))return false;
  const FString Part=S47ArrayWorkWorldLocal::ArwUnitItem(*B,Wear.Swapped);
  if(InventoryCount(Part)<=0){Change(FString::Printf(TEXT("%s: no %s in your pouch."),B->Title,*SupplyTitle(Part)));return false;}
  if(Part==TEXT("fuse")&&BranchStrandsFeeder(*B,M->Freeform->PowerFault())){Change(FString(B->Title)+TEXT(": SERVICE BAY FEEDER needs your control fuse first. Restore mains, then repair this branch; the parts stay in your pouch."));return false;}
  Wear.Step=int32(EStep::Swapping);Wear.JobSeconds=0;
  if(M->Audio)M->Audio->Sfx(TEXT("metalTap"),Here);
  if(M->UI)M->UI->Close(true);
  Change(FString::Printf(TEXT("%s: swapping in a %s. Stay at the cabinet."),B->Title,*SupplyTitle(Part)));return true;
 }
 if(What==2)
 {
  if(Wear.Swapped<Wear.NeedUnits(BranchId))return false;
  Wear.Step=int32(EStep::Closing);Wear.JobSeconds=0;
  if(M->Audio)M->Audio->Sfx(TEXT("doorClose"),Here);
  if(M->UI)M->UI->Close(true);
  Change(FString(B->Title)+TEXT(": box closed, running the movement test."));return true;
 }
 return false;
}
void FS47FreeformWorld::StepBranchJob(double Dt)
{
 using S47ArrayWork::EStep;
 if(!S47ArrayWork::Steps()||Wear.Job.IsEmpty())return;
 const FS47ArrayWear::FBranch* B=FS47ArrayWear::Branch(Wear.Job);if(!B){Wear.Job.Empty();return;}
 const FVector At=CabinetPoint(B->Junction);const bool bHere=Near(At,S47ArrayWork::StepReach+1.5);
 const double D=FMath::Min(Dt,.1);
 const auto Reopen=[this,B,bHere]{if(bHere&&M->UI&&!M->UI->Modal())OpenBranchSteps(*B);};
 const auto Say=[this](const FString& Line){if(Line!=StepSaid){StepSaid=Line;if(M->UI)M->UI->Toast(Line,4);}};
 switch(EStep(Wear.Step))
 {
 case EStep::Opening:
  Wear.JobSeconds+=D;
  if(Wear.JobSeconds>=S47ArrayWork::OpenSeconds){Wear.Step=int32(EStep::Open);Wear.JobSeconds=0;StepSaid.Empty();Change();Reopen();}
  break;
 case EStep::Swapping:
 {
  if(!bHere){Say(FString(B->Title)+TEXT(": the part is half in. Go back to the cabinet to finish."));break;}
  const FString Part=S47ArrayWorkWorldLocal::ArwUnitItem(*B,Wear.Swapped);
  Wear.JobSeconds+=D;
  if(Wear.JobSeconds>=S47ArrayWork::SwapSeconds(Part))
  {
   Wear.Step=int32(EStep::Open);Wear.JobSeconds=0;StepSaid.Empty();
   if(!Consume(Part)){Change(FString::Printf(TEXT("%s: the %s is no longer in your pouch."),B->Title,*SupplyTitle(Part)));break;}
   ++Wear.Swapped;
   if(M->Audio){FS47Sound O;O.At=At+FVector(0,.5,0);O.Gain=.6f;M->Audio->Sfx(TEXT("click"),O);}
   Change(FString::Printf(TEXT("%s: %s fitted (%d of %d)."),B->Title,*BranchPartTitle(Part),Wear.Swapped,Wear.NeedUnits(B->Id)));Reopen();
  }
  break;
 }
 case EStep::Closing:
  Wear.JobSeconds=FMath::Min(Wear.JobSeconds+D,S47ArrayWork::CloseSeconds);
  if(Wear.JobSeconds>=S47ArrayWork::CloseSeconds)
  {
   if(!TestPower()){Say(FString(B->Title)+TEXT(": NO POWER for the movement test. Restore mains, or start the backup generator behind the control room."));break;}
   // the test: the branch's drives take the dishes back up to the array, as a repaired dish is seen to come back
   const FVector2D Aim=ArrayAim();
   for(const TCHAR* Dish:B->Dishes){const int32 I=S47ArrayWorkWorldLocal::ArwDishIndex(M->Web.Get(),Dish);if(I<0)continue;const double DAz=Aim.X-M->Web->DishAz(I),DEl=Aim.Y-M->Web->DishEl(I);M->Web->PointDish(I,Aim.X,Aim.Y,FS47ArrayWear::RepairSlew(DAz,DEl),true);}
   Wear.Step=int32(EStep::Testing);Wear.JobSeconds=0;StepSaid.Empty();
   if(M->Audio){FS47Sound O;O.At=At+FVector(0,.5,0);O.Gain=.6f;M->Audio->Sfx(TEXT("rack_switch"),O);}
   Change(FString(B->Title)+TEXT(": test running. Watch the dishes come back up to the array."));
  }
  break;
 case EStep::Testing:
 {
  if(!TestPower()){Say(FString(B->Title)+TEXT(": the test stopped: NO POWER. Restore mains or start the generator; it goes on."));break;}
  Wear.JobSeconds+=D;bool bMoving=false;
  for(const TCHAR* Dish:B->Dishes){const int32 I=S47ArrayWorkWorldLocal::ArwDishIndex(M->Web.Get(),Dish);if(I>=0)bMoving|=M->Web->DishMoving(I);}
  if((Wear.JobSeconds>1.5&&!bMoving)||Wear.JobSeconds>=S47ArrayWork::TestMaxSeconds){const FString Done=Wear.Job;FinishBranch(Done);}
  break;
 }
 default:break;
 }
}

// ---- the alarm, the sabotage's sparks and the stalled drives ----
void FS47FreeformWorld::StepAlarm(double Dt)
{
 if(!Ready())return;
 const TArray<FString> Down=DownDishes();
 if(!bAlarmBase){Alarm.Baseline(Down);bAlarmBase=true;return;}
 TArray<FString> Fresh;
 if(Alarm.Update(Down,Fresh)&&S47ArrayWork::Alarm())UE_LOG(LogTemp,Display,TEXT("S47: array alarm: %s stopped working"),*FString::Join(Fresh,TEXT(" ")));
 if(!S47ArrayWork::Alarm()||!Alarm.Live()){AlarmBeepIn=0;return;}
 const bool bAtSaro=M->Web->Area()==TEXT("saro")&&!(M->World&&M->World->bDriving);
 const bool bInside=bAtSaro&&FS47FieldRadio::InSaroBuilding(M);
 const bool bPowered=M->Freeform->HasPowerForReactiveLight();
 if(bInside&&bPowered)
 {
  AlarmBeepIn-=Dt;
  if(AlarmBeepIn<=0)
  {
   AlarmBeepIn=1.25;
   if(M->Audio){FS47Sound O;O.Gain=.42f;const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));if(!P.IsNearlyZero())O.At=P+FVector(0,.3,0);M->Audio->Sfx(S47ArrayWork::Synth(M->Audio.Get(),TEXT("alarm")),O);}
  }
 }
 else AlarmBeepIn=0;
 // out in the yard or the field at SARO: a short line, once for each new one ringing
 if(bAtSaro&&!bInside&&Alarm.Ringing.Num()>AlarmTold&&M->UI)
 {
  AlarmTold=Alarm.Ringing.Num();
  M->UI->Toast(FString::Printf(TEXT("ARRAY ALARM / %s stopped working. The array PC has it."),*Alarm.Ringing.Last()),5);
 }
 if(bInside)AlarmTold=Alarm.Ringing.Num(); // heard: no line for these when stepping out
}
void FS47FreeformWorld::StepSabotage(double Dt)
{
 if(UPointLightComponent* L=SabFlash.Get();L&&SabFlashLeft>0)
 {
  SabFlashLeft-=Dt;
  // a short flickers: bright, gone, bright again, as the arc strikes and breaks
  const float K=SabFlashLeft>0?float(FMath::Clamp(SabFlashLeft/.7,0.,1.))*(FMath::FRand()<.6f?1.f:.08f):0.f;
  L->SetIntensity(9000.f*K);if(SabFlashLeft<=0)L->SetVisibility(false);
 }
 PlaceTrace();
 if(!S47ArrayWork::Sabotage()||!ServiceSabotaged()||!M||!M->Web||M->Web->Area()!=TEXT("saro"))return;
 const FVector At=CabinetPoint(ServiceTarget);
 if(At.IsNearlyZero()||FVector2D(M->Player->Pos.X-At.X,M->Player->Pos.Z-At.Z).Size()>150)return;
 SabNext-=Dt;
 if(SabNext<=0){SabNext=FMath::FRandRange(4.f,11.f);ShortAt(At,false);}
}
void FS47FreeformWorld::StepJudder(double Dt)
{
 // A stalled drive (NO DRIVE) tries now and then while someone is near: the hum, and the dish shudders a little where it stands.
 if(!M||!M->Web)return;
 if(JudderDish>=0)
 {
  JudderLeft-=Dt;const int32 I=JudderDish;
  if(JudderLeft<=0||I>=M->Web->DishCount()){if(I<M->Web->DishCount())M->Web->SnapDish(I,JudderBase.X,JudderBase.Y);JudderDish=-1;}
  else{const double T=1.5-JudderLeft,Env=FMath::Sin(FMath::Clamp(T/1.5,0.,1.)*UE_DOUBLE_PI);M->Web->SnapDish(I,JudderBase.X+.55*FMath::Sin(T*47.)*Env,JudderBase.Y+.22*FMath::Sin(T*31.+.7)*Env);}
  return;
 }
 if(!S47ArrayWork::Faults()||M->Web->Area()!=TEXT("saro")||(M->World&&M->World->bDriving))return;
 HumNext-=Dt;if(HumNext>0)return;
 HumNext=FMath::FRandRange(5.f,8.f);
 int32 Best=-1;double Near2=40;
 for(int32 I=0;I<M->Web->DishCount();++I)
 {
  const FString Id=M->Web->DishId(I);
  if(DishFault(Id)!=EArrayFault::NoDrive||M->Web->DishMoving(I)||(Id==ServiceTarget&&Service>=5))continue; // (a fitted motor under test is left alone)
  const double D=FVector2D(M->Player->Pos.X-M->Web->DishX(I),M->Player->Pos.Z-M->Web->DishZ(I)).Size();
  if(D<Near2){Near2=D;Best=I;}
 }
 if(Best<0)return;
 JudderDish=Best;JudderLeft=1.5;JudderBase=FVector2D(M->Web->DishAz(Best),M->Web->DishEl(Best));
 if(M->Audio){FS47Sound O;O.At=FVector(M->Web->DishX(Best),1.4,M->Web->DishZ(Best));O.Gain=.75f;O.Rate=FMath::FRandRange(.96f,1.04f);M->Audio->Sfx(S47ArrayWork::Synth(M->Audio.Get(),TEXT("hum")),O);}
}
void FS47FreeformWorld::StepArrayWork(double Dt)
{
 StepBranchJob(Dt);
 StepAlarm(Dt);
 StepSabotage(Dt);
 StepJudder(Dt);
}
void FS47FreeformWorld::HideArrayWork()
{
 if(UNiagaraComponent* C=SabSparks.Get())C->DeactivateImmediate();
 if(UPointLightComponent* L=SabFlash.Get()){L->SetIntensity(0);L->SetVisibility(false);}
 SabFlashLeft=0;
 for(FS47Obj O:TraceParts)if(O){O.SetVisible(false);if(const auto* N=O.W->Node(O.I))if(auto* C=Cast<UPrimitiveComponent>(N->Comp.Get()))C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
 TraceShown=-1;
 if(JudderDish>=0&&M&&IsValid(M->Web)&&JudderDish<M->Web->DishCount())M->Web->SnapDish(JudderDish,JudderBase.X,JudderBase.Y);
 JudderDish=-1;
}

// ---- save ----
void FS47FreeformWorld::SaveArrayWork(const S47J::FObj& O) const
{
 // ARRAY-WORK-20261120: all optional; an older save has none and keeps the old relay order, no trace, no alarm
 S47J::Set(O,TEXT("serviceKind"),S47ArrayWork::FaultId(ServiceKind));S47J::Set(O,TEXT("sabotaged"),bSabotaged);S47J::Set(O,TEXT("sabTrace"),SabTrace);S47J::Set(O,TEXT("sabDay"),SabDay);
 S47J::Set(O,TEXT("preAz"),PreAz);S47J::Set(O,TEXT("preEl"),PreEl);S47J::Set(O,TEXT("repairedDishes"),Repaired);S47J::Set(O,TEXT("arrayAlarm"),Alarm.Save());
}
void FS47FreeformWorld::LoadArrayWork(const S47J::FObj& O)
{
 ServiceKind=EArrayFault::None;bSabotaged=false;SabTrace=SabDay=0;PreAz=PreEl=0;Repaired.Reset();Alarm=S47ArrayWork::FAlarm();bAlarmBase=false;AlarmBeepIn=0;AlarmTold=0;StepSaid.Empty();
 if(!O)return;
 ServiceKind=S47ArrayWork::FaultFrom(S47J::Str(O,TEXT("serviceKind")));
 bSabotaged=S47J::Bool(O,TEXT("sabotaged"))&&HasArrayFault();SabTrace=bSabotaged?FMath::Clamp(S47J::Int(O,TEXT("sabTrace")),0,3):0;SabDay=FMath::Max(0,S47J::Int(O,TEXT("sabDay")));
 const double Az=S47J::Num(O,TEXT("preAz")),El=S47J::Num(O,TEXT("preEl"));PreAz=FMath::IsFinite(Az)?Az:0;PreEl=FMath::IsFinite(El)?El:0;
 for(const FString& D:S47J::Strs(O,TEXT("repairedDishes")))if(D.Len()==4&&D.StartsWith(TEXT("S-"))&&Repaired.Num()<27)Repaired.AddUnique(D);
 Alarm.Load(S47J::Obj(O,TEXT("arrayAlarm")));
 if(!HasArrayFault())ServiceKind=EArrayFault::None;
}
