// ARRAY-WORK-20261120: the array's faults, sectors, repair steps, sabotage and alarm in the world (S47ArrayWork.h has the rules).
#include "S47FreeformWorld.h"
#include "S47AlienAgenda.h"
#include "S47ArrayWork.h"
#include "S47ArrayAlarmLamp.h"
#include "S47DreadArray.h"
#include "S47WeekCaseField.h"
#include "S47FreeformDirector.h"
#include "S47Freeform.h"
#include "S47FieldRadio.h"
#include "S47Fx.h"
#include "S47FxPass.h"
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
 if(S47DreadArray::Faced(Dish))return EArrayFault::Skewed; // DREAD-ARRAY-20261202: aimed at the station with no command; lost until reset by hand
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
 // SCEN-ARRAYORBS-20261121: S-02 or S-03 dropping out for a second while the lights are over them (S47ArrayOrbs.h); no fault, nothing kept
 if(K==EArrayFault::None&&M&&M->Freeform&&M->Freeform->Director&&M->Freeform->Director->ArrayOrbsDropout(Dish))return TEXT("NO SIGNAL");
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
 if(bSkew){const FVector2D S=S47ArrayWork::SkewOf(M->Web->DishId(Dish),PreAz,PreEl);M->Web->PointDish(Dish,S.X,S.Y,1.1,true);}
 else{const FVector2D Aim=ArrayAim();const double DAz=Aim.X-M->Web->DishAz(Dish),DEl=Aim.Y-M->Web->DishEl(Dish);M->Web->PointDish(Dish,Aim.X,Aim.Y,FS47ArrayWear::RepairSlew(DAz,DEl),true);}
}
void FS47FreeformWorld::ServiceMended()
{
 if(ServiceKind==EArrayFault::Skewed)ApplySkew(ServiceDishIndex(),false);
 Repaired.AddUnique(ServiceTarget);
 ArrayBackSound({ServiceTarget}); // ARRAY-SOUND2-20261124: it reports back in service where it stands
 // PT160 (playtest d160: S-05 signed off at 18:25 day 2 and the day's fault took S-05 again the same second, so NOW, OPS and the
 // ARRAY PC kept the old order's words): the day a dish is mended has had its fault; the next one drops off on another day. The kind
 // is kept for the order's sign-off (OrderFaultKind).
 MendedKind=ServiceKind;
 if(M&&M->Freeform)LastFaultDay=M->Freeform->Day();
 if(bSabotaged)UE_LOG(LogTemp,Display,TEXT("S47: array work: sabotaged %s mended"),*ServiceTarget);
 ServiceKind=EArrayFault::None;bSabotaged=false;SabTrace=0;bMiniSpliced=false;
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
 // ALIEN-AGENDA-20261124: in Listener and Retrieve the hand goes to the dish the player mended last (the last fault's dish, mended), when
 // the station's round would pick for it; a worn branch or a dish asked for by name as before (S47AlienAgenda::SabotageMended; 0 as before)
 if(Dish.IsEmpty()&&M&&M->Freeform&&!ServiceTarget.IsEmpty()&&Repaired.Contains(ServiceTarget)&&!Wear.BranchOfDish(ServiceTarget)&&S47AlienAgenda::SabotageMended(FS47FreeformSession::NightOf(M->Freeform->Clock())))
 {
  const FString Mended=ServiceTarget;
  UE_LOG(LogTemp,Display,TEXT("S47: array work: the hand goes to %s, mended last"),*Mended);
  if(SabotageDish(Mended))return true;
 }
 if(!S47ArrayWork::Sabotage())return TriggerServiceFault(false,Dish); // as before: a plain relay fault
 const int32 Day=M->Freeform->Day();
 return TriggerServiceFault(false,Dish,S47ArrayWork::DrawSabotage(uint32(M->Freeform->Seed()),Day,OrdinaryServiceSerial),true);
}

// ---- sparks, the arc's crackle and the flash at a cabinet ----
void FS47FreeformWorld::FireSparks(const FVector& At,bool bBig)
{
 // three showers: off the top of the drive box's face, out of the hatch, and where the cut feed lies in the dust; hot enough to bloom
 // (the system's size and life are its own, SparkColor is HDR). Fired again and again for two seconds at the failure (StepSabotage).
 USceneComponent* Root=M&&M->Web?M->Web->GetRootComponent():nullptr;if(!Root)return;
 FVector Face=At,Out(0,0,0);
 if(PlacedTarget==ServiceTarget&&!DoorFace.IsNearlyZero()){Face=FVector(DoorFace.X,At.Y,DoorFace.Z);Out=FVector(-FMath::Cos(DoorYaw),0,FMath::Sin(DoorYaw));}
 const FVector Points[3]={Face+FVector(0,1.0,0),Face+Out*.15+FVector(0,.6,0),Face+Out*.7+FVector(0,.08,0)};
 const int32 Fire=bBig?3:2;
 for(int32 K=0;K<Fire;++K)
 {
  if(!SabSparks[K].IsValid())if(UNiagaraComponent* C=S47Fx::Make(M->Web.Get(),Root,S47ArrayWorkWorldLocal::ArwArcSystem,*FString::Printf(TEXT("ArrayWorkSparks%d"),K))){C->SetWorldRotation(FRotator::ZeroRotator);C->SetWorldScale3D(FVector::OneVector);SabSparks[K]=C;}
  UNiagaraComponent* C=SabSparks[K].Get();if(!C)continue;
  C->SetWorldLocation(S47Three::ToUE(Points[K]));
  C->SetVariableInt(TEXT("User.SparkCount"),bBig?140:60);
  C->SetVariableLinearColor(TEXT("User.SparkColor"),FLinearColor(10.f,6.f,2.6f,1.f));
  // always down and a little out of the face (an upward direction threw a burst up into the sky)
  const FVector Spill=S47Three::DirToUE(Out*.35+FVector(FMath::FRandRange(-.2f,.2f),0,FMath::FRandRange(-.2f,.2f)));
  C->SetVariableVec3(TEXT("User.Direction"),FVector(Spill.X,Spill.Y,-1.f));
  C->SetVariableFloat(TEXT("User.GroundZ"),float(S47Three::ToUE(At).Z));
  C->SetRandomSeedOffset(int32(++SabSlot%100000));C->Activate(true);
 }
}
void FS47FreeformWorld::ShortAt(const FVector& At,bool bBig)
{
 // ARRAY-WORK-20261120 (Tom: a little theatrical, so players notice): the failure is a loud crack, two seconds of sparks pouring down the
 // box and onto the ground, a blue-white flash that lights the ground about ten metres round (a light, nothing in the air), smoke that
 // hangs about twenty seconds and the dish's pilot popping out; while it stays broken it spits sparks again every four to eight seconds.
 if(!M||!M->Web||At.IsNearlyZero())return;
 USceneComponent* Root=M->Web->GetRootComponent();
 FireSparks(At,bBig);
 if(bBig){ShowerLeft=2.0;ShowerNext=.3;SabAge=0;}
 if(!SabFlash.IsValid()&&Root)
 {
  UPointLightComponent* L=NewObject<UPointLightComponent>(M->Web.Get(),TEXT("ArrayWorkShortFlash"));
  L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(Root);L->SetIntensityUnits(ELightUnits::Lumens);
  L->SetIntensity(0);L->SetLightColor(S47ArrayWorkWorldLocal::ArwFlashColor);L->SetAttenuationRadius(1100);L->SetSourceRadius(8);
  L->SetCastShadows(false);L->SetVolumetricScatteringIntensity(0);L->SetVisibility(false);L->RegisterComponent();SabFlash=L;
 }
 if(UPointLightComponent* L=SabFlash.Get()){L->SetWorldLocation(S47Three::ToUE(At+FVector(0,1.2,0)));L->SetAttenuationRadius(bBig?1100:650);L->SetVisibility(true);}
 SabFlashLeft=bBig?1.1:.45;SabFlashBig=bBig;
 if(bBig&&Root)
 {
  // the smoke of the burnt-out box, a local puff at the cabinet (FS47FxPass's transformer smoke, thicker), gone in about twenty seconds
  if(!SabSmoke.IsValid())if(UNiagaraComponent* C=S47FxPass::Make(M->Web.Get(),Root,S47FxPass::Smoke,TEXT("ArrayWorkSmoke")))SabSmoke=C;
  if(UNiagaraComponent* C=SabSmoke.Get())
  {
   S47FxPass::FSmoke Sm=S47FxPass::Transformer(true,S47FxPass::Tier(M));Sm.Rate*=2.5f;Sm.Life=7.f;Sm.Size=55;Sm.Grow=420;Sm.Color=FLinearColor(.16f,.16f,.16f,.45f);
   C->SetWorldLocation(S47Three::ToUE(At+FVector(0,1.0,0)));S47FxPass::Apply(C,S47FxPass::SmokeFrame(Sm));if(!C->IsActive())C->Activate(true);SmokeLeft=13.;
  }
 }
 if(M->Audio)
 {
  FS47Sound O;O.At=At+FVector(0,.5,0);O.Gain=bBig?1.4f:.75f;O.Rate=FMath::FRandRange(.92f,1.08f);
  if(TSharedPtr<FS47AudioNode> Far=M->Audio->Spatial(At+FVector(0,.5,0),bBig?14.f:8.f)){O.At.Reset();O.DestNode=Far;} // a crack heard across the field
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
  {Foot+Out*.75-Side*.30+FVector(0,.02,0),Sized(.50,.03,.62),Want>0},          // the hatch's cover wrenched off, flat in the dust
  {Foot+Out*.55+Side*.25+FVector(0,.04,0),Sized(.07,.07,1.0),Want==2},         // a feed cable pulled out and cut,
  {Foot+Out*1.08+Side*.25+FVector(0,.05,0),Sized(.10,.10,.10),Want==2},        // its copper ends bright
  {Foot+Out*1.25+Side*.50+FVector(0,.05,0),Sized(.10,.10,.10),Want==2},
  {Foot+Out*.75-Side*.16,Sized(.15,.02,.28),Want>=2},                           // prints in the dust going away (with the cable too)
  {Foot+Out*1.25+Side*.18,Sized(.15,.02,.28),Want>=2},
  {Foot+Out*1.75-Side*.16,Sized(.15,.02,.28),Want>=2},
  {Foot+Out*2.25+Side*.18,Sized(.15,.02,.28),Want>=2},
  {Foot+Out*2.75-Side*.16,Sized(.15,.02,.28),Want>=2}};
 for(int32 K=0;K<TraceCount&&K<TraceParts.Num();++K)if(FS47Obj O=TraceParts[K])
 {
  // moved on its component, as PlaceServiceDoor moves the panel. Never FS47Obj::SetScale/SetPosition here: AS47Web::SetLocal writes the
  // node's stored local transform back to the component, which put every piece back where Build made it, under the S-03 cabinet.
  O.SetVisible(Puts[K].bOn);
  if(const auto* N=O.W->Node(O.I))if(auto* C=Cast<UPrimitiveComponent>(N->Comp.Get()))
  {
   C->SetWorldLocationAndRotation(S47Three::ToUE(Puts[K].At),FRotator::ZeroRotator);C->SetWorldScale3D(S47Three::DirToUE(Puts[K].Size));
   C->SetVisibility(Puts[K].bOn);C->SetCollisionEnabled(Puts[K].bOn?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
  }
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
 if(Step==EStep::Peaking)
 {
  // ARRAY-MINI-20261120: the dishes are back up; the branch is not in service until it is peaked
  R.Add(S47Kit::Text(TEXT("The movement test passed: the dishes are back up with the array. They still want peaking: trim the azimuth here until the signal meter and the tone peak.")));
  R.Add(S47Kit::Button(TEXT("Peak the branch on the signal meter"),[this,Id]{BranchStep(Id,3);},true,true));
 }
 else if(Step==EStep::Closed)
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
   const int32 Fitted=FMath::Clamp(Wear.Swapped-Unit,0,N.Count);const int32 Have=PartsAtHand(N.Item);const int32 Still=N.Count-Fitted; // PARTS-AT-HAND-20261124: the parcel at hand too
   R.Add(S47Kit::Status(BranchPartTitle(N.Item),Fitted>=N.Count?TEXT("FITTED"):Have>=Still?(S47PartsAtHand::On()?TEXT("AT HAND"):TEXT("IN POUCH")):TEXT("MISSING"),Fitted>=N.Count?1:Have>=Still?0:-1,
    S47PartsAtHand::On()?FString::Printf(TEXT("Fitted %d of %d / %s"),Fitted,N.Count,*PartsHave(N.Item,true)):FString::Printf(TEXT("Fitted %d of %d / in your pouch: %d"),Fitted,N.Count,Have),true));
   Unit+=N.Count;
  }
  if(Wear.Swapped<Units)
  {
   const FString Part=S47ArrayWorkWorldLocal::ArwUnitItem(B,Wear.Swapped);const bool bHave=PartsAtHand(Part)>0; // PARTS-AT-HAND-20261124
   // ARRAY-MINI-20261120: by hand, in the box (the old line is the timed button)
   const S47ArrayMini::EGame Hand=S47ArrayMini::On()?S47ArrayMini::GameFor(Part):S47ArrayMini::EGame::None;
   const FString WorkLabel=Hand==S47ArrayMini::EGame::Fuse?FString(TEXT("Work on the control fuses")):Hand==S47ArrayMini::EGame::Relay?FString(TEXT("Work on the command relays")):Hand==S47ArrayMini::EGame::Splice?FString(TEXT("Splice the feed cable")):Hand==S47ArrayMini::EGame::Motor?FString(TEXT("Change the drive motor"))
    :FString::Printf(TEXT("Swap in a %s (about %.0f s)"),*SupplyTitle(Part),S47ArrayWork::SwapSeconds(Part));
   R.Add(S47Kit::Button(WorkLabel,[this,Id]{BranchStep(Id,1);},true,bHave,
    FString(Part==TEXT("splice_kit")?TEXT("No splice in your pouch: make one up at CALIBRATION / REPAIR from two good antenna leads and foil."):*PartsSource(Part,TEXT("None in your pouch: Caliche sells them; unpack the parcel at GARAGE RECEIVING."),true))));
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
 if(What==3)
 {
  // ARRAY-MINI-20261120: the peaking after the movement test
  if(Wear.Job!=BranchId||Wear.Step!=int32(EStep::Peaking))return false;
  if(!S47ArrayMini::On()){FinishBranch(BranchId);return true;}
  return OpenMini(2,S47ArrayMini::EGame::Peak,0,FString(B->Title)+TEXT(" / PEAK THE DISHES"),FString(),BranchId,false);
 }
 if(Wear.Job!=BranchId||Wear.Step!=int32(EStep::Open))return false;
 if(What==1)
 {
  if(Wear.Swapped>=Wear.NeedUnits(BranchId))return false;
  const FString Part=S47ArrayWorkWorldLocal::ArwUnitItem(*B,Wear.Swapped);
  if(PartsAtHand(Part)<=0){Change(S47PartsAtHand::On()?FString::Printf(TEXT("%s: no %s at hand (%s). %s"),B->Title,*SupplyTitle(Part),*PartsHave(Part,true),*PartsSource(Part,FString(),true)):FString::Printf(TEXT("%s: no %s in your pouch."),B->Title,*SupplyTitle(Part)));return false;} // PARTS-AT-HAND-20261124
  if(Part==TEXT("fuse")&&BranchStrandsFeeder(*B,M->Freeform->PowerFault())){Change(FString(B->Title)+TEXT(": SERVICE BAY FEEDER needs your control fuse first. Restore mains, then repair this branch; the parts stay in your pouch."));return false;}
  if(S47ArrayMini::On()&&S47ArrayMini::GameFor(Part)!=S47ArrayMini::EGame::None)
  {
   // ARRAY-MINI-20261120: the parts of this kind still to fit are one job by hand; each is spent and counted as it goes in (MiniTakePart)
   int32 Left=0,Index=Wear.Swapped;for(const auto& N:B->Needs){if(Index<N.Count){Left=N.Count-Index;break;}Index-=N.Count;}
   {const FString Pulled=PullParts(Part,FMath::Min(Left,PartsAtHand(Part)));if(!Pulled.IsEmpty()&&M->UI)M->UI->Toast(Pulled,4);} // PARTS-AT-HAND-20261124
   if(M->Audio)M->Audio->Sfx(TEXT("metalTap"),Here);
   return OpenMini(1,S47ArrayMini::GameFor(Part),Left,FString(B->Title)+TEXT(" JUNCTION / ")+S47ArrayMini::Title(S47ArrayMini::GameFor(Part)),Part,BranchId);
  }
  const FString Pulled=PullParts(Part,1); // PARTS-AT-HAND-20261124
  Wear.Step=int32(EStep::Swapping);Wear.JobSeconds=0;
  if(M->Audio)M->Audio->Sfx(TEXT("metalTap"),Here);
  if(M->UI)M->UI->Close(true);
  Change(FString::Printf(TEXT("%s%s: swapping in a %s. Stay at the cabinet."),Pulled.IsEmpty()?TEXT(""):*(Pulled+TEXT(" ")),B->Title,*SupplyTitle(Part)));return true;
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
 // QUICK-REPAIR-20261124: no panel between the steps; the open box goes on by itself while the hands are there (case Open)
 const bool bQuick=S47ArrayWork::QuickRepair();
 const auto Reopen=[this,B,bHere,bQuick]{if(!bQuick&&bHere&&M->UI&&!M->UI->Modal())OpenBranchSteps(*B);};
 const auto Say=[this](const FString& Line){if(Line!=StepSaid){StepSaid=Line;if(M->UI)M->UI->Toast(Line,4);}};
 switch(EStep(Wear.Step))
 {
 case EStep::Opening:
  Wear.JobSeconds+=D;
  if(Wear.JobSeconds>=S47ArrayWork::OpenSeconds){Wear.Step=int32(EStep::Open);Wear.JobSeconds=0;StepSaid.Empty();Change();Reopen();}
  break;
 case EStep::Open:
  if(bQuick)QuickBranchNext(*B,bHere);
  break;
 case EStep::Swapping:
 {
  if(!bHere){Say(FString(B->Title)+TEXT(": the part is half in. Go back to the cabinet to finish."));break;}
  const FString Part=S47ArrayWorkWorldLocal::ArwUnitItem(*B,Wear.Swapped);
  // QUICK-REPAIR-20261124: in the short hand job the time runs only as far as the presses so far let it (S47ArrayWork::HandGate)
  if(bQuick&&HandTotal>0)
  {
   if(BranchWaits()){if(!Mini.IsValid())Say(FString::Printf(TEXT("%s: E at the box to carry on: %s."),B->Title,*S47ArrayWork::HandStep(BranchPart(*B),HandPressed%FMath::Max(1,HandSteps),HandSteps)));break;}
   HandDone=FMath::Min(HandGateNow(),HandDone+D);
  }
  Wear.JobSeconds+=D;
  ToolKnock(D,At,Part); // ARRAY-SOUND-20261124: the hand tools at the box
  if(Wear.JobSeconds>=S47ArrayWork::SwapSeconds(Part))
  {
   Wear.Step=int32(EStep::Open);Wear.JobSeconds=0;StepSaid.Empty();
   PullParts(Part,1); // PARTS-AT-HAND-20261124: (normally out of the parcel as the job began)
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
  if((Wear.JobSeconds>1.5&&!bMoving)||Wear.JobSeconds>=S47ArrayWork::TestMaxSeconds)
  {
   // ARRAY-MINI-20261120: the dishes are up; the branch comes into service when it has been peaked at the cabinet
   if(S47ArrayMini::On()&&!bQuick) // QUICK-REPAIR-20261124: no peaking; the passed test puts the branch in service
   {
    Wear.Step=int32(EStep::Peaking);Wear.JobSeconds=0;StepSaid.Empty();
    Change(FString(B->Title)+TEXT(": movement test passed. Now peak the dishes at the junction: trim for the strongest signal."));Reopen();
   }
   else{const FString Done=Wear.Job;FinishBranch(Done);}
  }
  break;
 }
 case EStep::Peaking:
  if(!S47ArrayMini::On()||bQuick){const FString Done=Wear.Job;FinishBranch(Done);} // switched off with a job standing there: as before (QUICK-REPAIR: an older save's peaking)
  break;
 default:break;
 }
}

// ---- the alarm, the sabotage's sparks and the stalled drives ----
void FS47FreeformWorld::StepAlarm(double Dt)
{
 if(!Ready())return;
 TArray<FString> Down=DownDishes();
 Down.RemoveAll([](const FString& D){return S47DreadArray::Faced(D);}); // DREAD-ARRAY-20261202: no fault anyone reported: the alarm does not ring for an aimed dish
 if(!bAlarmBase){Alarm.Baseline(Down);bAlarmBase=true;return;}
 TArray<FString> Fresh;
 if(Alarm.Update(Down,Fresh)&&S47ArrayWork::Alarm())UE_LOG(LogTemp,Display,TEXT("S47: array alarm: %s stopped working"),*FString::Join(Fresh,TEXT(" ")));
 // the red beacon on the array PC turns and flashes while it rings, lighting the control room red (on station power)
 {
  const int32 Look=S47AlarmLamp::Forced(); // ALARM-LAMP-20261124: 0 in play; a developer's look at it lit (no alarm, no tone)
  const bool bOn=(S47ArrayWork::Alarm()&&Alarm.Live()&&M->Freeform->HasPowerForReactiveLight())||Look>0;
  AlarmBlink=bOn?AlarmBlink+Dt:0;const bool bLit=bOn&&(Look==2||FMath::Fmod(AlarmBlink,.8)<.45);
  if(StepAlarmLamp(Dt,bLit)) // ALARM-LAMP-20261124, s47.look.ArrayAlarmLamp 1: the pilot lamp on the monitor's side has it; the red box and its light are put away
  {
   if(AlarmBeacon)AlarmBeacon.SetVisible(false);
   if(UPointLightComponent* L=AlarmLight.Get()){L->SetVisibility(false);L->SetIntensity(0.f);}
  }
  else
  {
   if(AlarmBeacon){AlarmBeacon.SetVisible(true);AlarmBeacon.SetEmissive(S47Three::Hex(0xff2010),bLit?8.f:.25f);}
   if(UPointLightComponent* L=AlarmLight.Get()){L->SetVisibility(bLit);L->SetIntensity(bLit?2600.f:0.f);}
  }
 }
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
   if(M->Audio){FS47Sound O;O.Gain=.85f;const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));if(!P.IsNearlyZero())O.At=P+FVector(0,.3,0);M->Audio->Sfx(S47ArrayWork::Synth(M->Audio.Get(),TEXT("alarm")),O);}
  }
 }
 else AlarmBeepIn=0;
 // out in the yard or the field at SARO: a short line, once for each new one ringing
 if(bAtSaro&&!bInside&&Alarm.Ringing.Num()>AlarmTold&&M->UI)
 {
  AlarmTold=Alarm.Ringing.Num();
  // QUICK-REPAIR-20261124: the line says what it needs and where, so the walk to the PC is not needed
  const FString Quick=Alarm.Ringing.Last()==ServiceTarget?QuickTaskLine():FString();
  M->UI->Toast(Quick.IsEmpty()?FString::Printf(TEXT("ARRAY ALARM / %s stopped working. The array PC has it."),*Alarm.Ringing.Last()):TEXT("ARRAY ALARM / ")+Quick,5);
 }
 if(bInside)AlarmTold=Alarm.Ringing.Num(); // heard: no line for these when stepping out
}
void FS47FreeformWorld::StepSabotage(double Dt)
{
 if(UPointLightComponent* L=SabFlash.Get();L&&SabFlashLeft>0)
 {
  SabFlashLeft-=Dt;
  // a short flickers: bright, gone, bright again, as the arc strikes and breaks
  const float K=SabFlashLeft>0?float(FMath::Clamp(SabFlashLeft/.8,0.,1.))*(FMath::FRand()<.6f?1.f:.08f):0.f;
  L->SetIntensity((SabFlashBig?14000.f:4000.f)*K);
  if(SabFlashLeft<=0)L->SetVisibility(false);
 }
 if(SmokeLeft>0)
 {
  SmokeLeft-=Dt;
  // the puff stops being made after thirteen seconds; what is in the air (seven seconds of life) is gone by about twenty
  if(SmokeLeft<=0)if(UNiagaraComponent* C=SabSmoke.Get()){S47FxPass::FSmoke Sm;Sm.Rate=0;S47FxPass::Apply(C,S47FxPass::SmokeFrame(Sm));C->Deactivate();}
 }
 SabAge+=Dt;
 PlaceTrace();
 if(!S47ArrayWork::Sabotage()||!ServiceSabotaged()||!M||!M->Web||M->Web->Area()!=TEXT("saro"))return;
 const FVector At=CabinetPoint(ServiceTarget);
 if(At.IsNearlyZero())return;
 if(ShowerLeft>0){ShowerLeft-=Dt;ShowerNext-=Dt;if(ShowerNext<=0){ShowerNext=.32;FireSparks(At,true);}} // the first two seconds pour
 if(FVector2D(M->Player->Pos.X-At.X,M->Player->Pos.Z-At.Z).Size()>150)return;
 SabNext-=Dt;
 if(SabNext<=0){SabNext=FMath::FRandRange(4.f,8.f);ShortAt(At,false);} // then it spits every four to eight seconds
}
void FS47FreeformWorld::StepJudder(double Dt)
{
 // A stalled drive (NO DRIVE) tries now and then while someone is near: a grinding hum heard from thirty metres and more, and the dish
 // shudders where it stands, plainly.
 if(!M||!M->Web)return;
 if(JudderDish>=0)
 {
  JudderLeft-=Dt;const int32 I=JudderDish;
  if(JudderLeft<=0||I>=M->Web->DishCount()){if(I<M->Web->DishCount())M->Web->SnapDish(I,JudderBase.X,JudderBase.Y);JudderDish=-1;}
  else{const double T=1.6-JudderLeft,Env=FMath::Sin(FMath::Clamp(T/1.6,0.,1.)*UE_DOUBLE_PI);M->Web->SnapDish(I,JudderBase.X+1.7*FMath::Sin(T*38.)*Env,JudderBase.Y+.7*FMath::Sin(T*27.+.7)*Env);}
  return;
 }
 if(!S47ArrayWork::Faults()||M->Web->Area()!=TEXT("saro")||(M->World&&M->World->bDriving))return;
 HumNext-=Dt;if(HumNext>0)return;
 HumNext=FMath::FRandRange(5.f,8.f);
 int32 Best=-1;double Near2=45;
 for(int32 I=0;I<M->Web->DishCount();++I)
 {
  const FString Id=M->Web->DishId(I);
  if(DishFault(Id)!=EArrayFault::NoDrive||M->Web->DishMoving(I)||(Id==ServiceTarget&&Service>=5))continue; // (a fitted motor under test is left alone)
  const double D=FVector2D(M->Player->Pos.X-M->Web->DishX(I),M->Player->Pos.Z-M->Web->DishZ(I)).Size();
  if(D<Near2){Near2=D;Best=I;}
 }
 if(Best<0)return;
 JudderDish=Best;JudderLeft=1.6;JudderBase=FVector2D(M->Web->DishAz(Best),M->Web->DishEl(Best));
 if(M->Audio)
 {
  const FVector Drive(M->Web->DishX(Best),1.4,M->Web->DishZ(Best));
  FS47Sound O;O.Gain=1.1f;O.Rate=FMath::FRandRange(.96f,1.04f);
  if(TSharedPtr<FS47AudioNode> Far=M->Audio->Spatial(Drive,10.f))O.DestNode=Far;else O.At=Drive; // full within 10 m, still plain at 30
  M->Audio->Sfx(S47ArrayWork::Synth(M->Audio.Get(),TEXT("hum")),O);
 }
}
void FS47FreeformWorld::MakeAlarmBeacon(int32 Parent)
{
 // ARRAY-WORK-20261120: a red alarm beacon on top of the array PC (the left CRT), and the red light it throws round the control room
 if(!M||!M->Web||AlarmBeacon)return;
 const FVector Crt=S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));if(Crt.IsNearlyZero())return;
 AlarmBeacon=Box(TEXT("FreeformArrayAlarmBeacon"),Crt+FVector(0,.36,0),FVector(.08,.10,.08),0x7a1208,Parent);
 Parts.RemoveAll([this](const FS47Obj& P){return P==AlarmBeacon;});
 if(const auto* N=AlarmBeacon?AlarmBeacon.W->Node(AlarmBeacon.I):nullptr)if(auto* C=Cast<UPrimitiveComponent>(N->Comp.Get())){C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);}
 UPointLightComponent* L=NewObject<UPointLightComponent>(M->Web.Get(),TEXT("ArrayWorkAlarmLight"));
 L->SetMobility(EComponentMobility::Movable);L->SetupAttachment(M->Web->GetRootComponent());L->SetIntensityUnits(ELightUnits::Lumens);
 L->SetIntensity(0);L->SetLightColor(FLinearColor(1.f,.08f,.04f));L->SetAttenuationRadius(700);L->SetSourceRadius(4);L->SetCastShadows(false);L->SetVolumetricScatteringIntensity(0);
 L->SetVisibility(false);L->RegisterComponent();L->SetWorldLocation(S47Three::ToUE(Crt+FVector(0,.5,0)));AlarmLight=L;
 // ALARM-LAMP-20261124: the pilot lamp is made under the same parent a few frames into the session (StepAlarmLamp); until then, with
 // the switch on, the red box is not shown at all
 AlarmLamp.Parent=Parent;
 if(S47AlarmLamp::On()){AlarmBeacon.SetVisible(false);if(const auto* N=AlarmBeacon.W->Node(AlarmBeacon.I))if(auto* C=Cast<UPrimitiveComponent>(N->Comp.Get()))C->SetHiddenInGame(true);}
}
void FS47FreeformWorld::StepArrayWork(double Dt)
{
 StepBranchJob(Dt);
 StepMini(); // ARRAY-MINI-20261120
 StepAlarm(Dt);
 StepSabotage(Dt);
 StepJudder(Dt);
 StepQuick(Dt); // QUICK-REPAIR-20261124 (S47ArrayQuick.cpp)
 StepArraySound(Dt); // ARRAY-SOUND-20261124
 // DREAD-ARRAY-20261202 (s47.dread.ArrayFaces, s47.dread.TruckPulse): the array listens back (S47DreadArray.h). What its own work holds is
 // never aimed: a worn branch, the service order's dish, a stalled drive juddering, the week-four field case's dishes.
 if(Ready())
 {
  S47DreadArray::FWorldIn In;In.Aim=ArrayAim();
  In.Busy=[this](const FString& D)
  {
   if(Wear.BranchOfDish(D)||(HasArrayFault()&&D==ServiceTarget))return true;
   if(JudderDish>=0&&M&&M->Web&&M->Web->DishId(JudderDish)==D)return true;
   return D==S47FieldCase::GoalDish||D==S47FieldCase::StandA||D==S47FieldCase::StandB;
  };
  S47DreadArray::Step(M,Dt,In);
 }
}
void FS47FreeformWorld::HideArrayWork()
{
 StopArrayVoices(.2f);bQuickWork=false;
 for(const auto& Sp:SabSparks)if(UNiagaraComponent* C=Sp.Get())C->DeactivateImmediate();
 if(UNiagaraComponent* C=SabSmoke.Get())C->DeactivateImmediate();SmokeLeft=ShowerLeft=0;
 if(AlarmBeacon)AlarmBeacon.SetVisible(false);if(UPointLightComponent* L=AlarmLight.Get())L->SetVisibility(false);
 if(AlarmLamp.State==1)ShowAlarmLamp(false); // ALARM-LAMP-20261124
 if(UPointLightComponent* L=SabFlash.Get()){L->SetIntensity(0);L->SetVisibility(false);}
 SabFlashLeft=0;
 for(FS47Obj O:TraceParts)if(O){O.SetVisible(false);if(const auto* N=O.W->Node(O.I))if(auto* C=Cast<UPrimitiveComponent>(N->Comp.Get()))C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
 TraceShown=-1;
 if(JudderDish>=0&&M&&IsValid(M->Web)&&JudderDish<M->Web->DishCount())M->Web->SnapDish(JudderDish,JudderBase.X,JudderBase.Y);
 JudderDish=-1;
 S47DreadArray::Hide(M); // DREAD-ARRAY-20261202: aimed dishes back on remote where they stand, a pulse stopped
}

// ---- save ----
void FS47FreeformWorld::SaveArrayWork(const S47J::FObj& O) const
{
 // QUICK-REPAIR-20261124: the short hand job in hand, at a dish's cabinet or a branch's box (all optional: an older save has none)
 if(bQuickWork||HandTotal>0)
 {
  auto H=S47J::New();
  if(bQuickWork){S47J::Set(H,TEXT("part"),QuickPart);S47J::Set(H,TEXT("done"),QuickDone);S47J::Set(H,TEXT("steps"),QuickSteps);S47J::Set(H,TEXT("pressed"),QuickPressed);S47J::Set(H,TEXT("twist"),bQuickTwist);}
  if(HandTotal>0){S47J::Set(H,TEXT("branchUnits"),HandUnits);S47J::Set(H,TEXT("branchDone"),HandDone);S47J::Set(H,TEXT("branchSteps"),HandSteps);S47J::Set(H,TEXT("branchPressed"),HandPressed);}
  S47J::Set(O,TEXT("handJob"),H);
 }
 // ARRAY-WORK-20261120: all optional; an older save has none and keeps the old relay order, no trace, no alarm
 S47J::Set(O,TEXT("serviceKind"),S47ArrayWork::FaultId(ServiceKind));S47J::Set(O,TEXT("mendedKind"),S47ArrayWork::FaultId(MendedKind));S47J::Set(O,TEXT("sabotaged"),bSabotaged);S47J::Set(O,TEXT("sabTrace"),SabTrace);S47J::Set(O,TEXT("sabDay"),SabDay);
 S47J::Set(O,TEXT("preAz"),PreAz);S47J::Set(O,TEXT("preEl"),PreEl);S47J::Set(O,TEXT("repairedDishes"),Repaired);S47J::Set(O,TEXT("arrayAlarm"),Alarm.Save());
 if(const S47J::FObj D=S47DreadArray::Save())S47J::Set(O,TEXT("dreadArray"),D); // DREAD-ARRAY-20261202 (optional)
}
void FS47FreeformWorld::LoadArrayWork(const S47J::FObj& O)
{
 Mini.Reset();MiniFor=0;bMiniSpliced=false; // ARRAY-MINI-20261120: a job in hand is not saved
 bQuickWork=false;QuickSaid.Empty();HandTotal=HandDone=0;QuickDone=0;QuickSteps=HandSteps=1;QuickPressed=HandPressed=0;HandUnits.Reset();MiniRun=-1; // QUICK-REPAIR-20261124: the hand job, below
 ServiceKind=MendedKind=EArrayFault::None;bSabotaged=false;SabTrace=SabDay=0;PreAz=PreEl=0;Repaired.Reset();Alarm=S47ArrayWork::FAlarm();bAlarmBase=false;AlarmBeepIn=0;AlarmTold=0;StepSaid.Empty();
 S47DreadArray::Load(O?S47J::Obj(O,TEXT("dreadArray")):S47J::FObj()); // DREAD-ARRAY-20261202: an older save has nothing aimed
 if(!O)return;
 ServiceKind=S47ArrayWork::FaultFrom(S47J::Str(O,TEXT("serviceKind")));MendedKind=S47ArrayWork::FaultFrom(S47J::Str(O,TEXT("mendedKind")));
 bSabotaged=S47J::Bool(O,TEXT("sabotaged"))&&HasArrayFault();SabTrace=bSabotaged?FMath::Clamp(S47J::Int(O,TEXT("sabTrace")),0,3):0;SabDay=FMath::Max(0,S47J::Int(O,TEXT("sabDay")));
 const double Az=S47J::Num(O,TEXT("preAz")),El=S47J::Num(O,TEXT("preEl"));PreAz=FMath::IsFinite(Az)?Az:0;PreEl=FMath::IsFinite(El)?El:0;
 for(const FString& D:S47J::Strs(O,TEXT("repairedDishes")))if(D.Len()==4&&D.StartsWith(TEXT("S-"))&&Repaired.Num()<27)Repaired.AddUnique(D);
 Alarm.Load(S47J::Obj(O,TEXT("arrayAlarm")));
 if(!HasArrayFault())ServiceKind=EArrayFault::None;
 // QUICK-REPAIR-20261124: the hand job carries on where it stood (the hatch open, its part still in the pouch, the next E goes on)
 if(const S47J::FObj H=S47J::Obj(O,TEXT("handJob")))
 {
  const FString Part=S47J::Str(H,TEXT("part"));
  if(!Part.IsEmpty()&&HasArrayFault()&&Service==4&&Part==ServicePart())
  {
   bQuickWork=true;QuickPart=Part;bQuickTwist=S47J::Bool(H,TEXT("twist"));QuickTotal=S47ArrayWork::QuickSeconds(Part,bQuickTwist);
   QuickSteps=FMath::Clamp(S47J::Int(H,TEXT("steps")),1,12);QuickPressed=FMath::Clamp(S47J::Int(H,TEXT("pressed")),0,QuickSteps);
   const double Done=S47J::Num(H,TEXT("done"));QuickDone=FMath::IsFinite(Done)?FMath::Clamp(Done,0.,S47ArrayWork::HandGate(QuickTotal,QuickSteps,QuickPressed)):0.;
  }
  const double Done=S47J::Num(H,TEXT("branchDone"));
  for(const FString& U:S47J::Strs(H,TEXT("branchUnits")))if(S47ArrayMini::GameFor(U)!=S47ArrayMini::EGame::None&&HandUnits.Num()<16)HandUnits.Add(U);
  double Total=0;for(const double T:HandRunTimes())Total+=T;
  if(!Wear.Job.IsEmpty()&&Total>0)
  {
   HandTotal=Total;HandSteps=FMath::Clamp(S47J::Int(H,TEXT("branchSteps")),1,12);HandPressed=FMath::Clamp(S47J::Int(H,TEXT("branchPressed")),0,HandSteps*HandRunTimes().Num());
   HandDone=FMath::IsFinite(Done)?FMath::Clamp(Done,0.,HandGateNow()):0.;
  }
  else HandUnits.Reset();
 }
}
