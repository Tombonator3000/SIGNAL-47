#include "S47FieldOutcome.h"
#include "S47Audio.h"
#include "S47Dossier.h"
#include "S47Drive.h"
#include "S47EventPlaces.h"
#include "S47FarmWorld.h"
#include "S47FieldPay.h"
#include "S47FieldQuestions.h"
#include "S47FieldSources.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47PointOut.h"
#include "S47RadioTips.h"
#include "S47RoadShape.h"
#include "S47Rumble.h"
#include "S47Three.h"
#include "S47Townsfolk.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47Witness.h"
#include "S47World.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"

// FELT-0212 slice D: see S47FieldOutcome.h.
namespace S47FieldOutcomeLocal
{
 TAutoConsoleVariable<int32> CvOutcomes(TEXT("s47.field.Outcomes"),1,TEXT("FELT-0212: a field source's night closes into DOCUMENTED, THIN, EXPLAINED, MISSED or TAKEN, and the night's best one leaves one world change on the next return to SARO or Caliche (Earl reads it on 1420, a witness revises their statement, an owner's gate opened and a place pencilled, or the marks raked over at the place), with a notebook record of what caused it; the week cases' ways out A to E each leave one too. 1 on, 0 as before. Read live."));
 TAutoConsoleVariable<int32> CvAwayOnRoad(TEXT("s47.field.AwayOnRoad"),1,TEXT("FELT-GAPS-20261205: the road leg's open land is walked as the diner's area, which counted all of it as home (Caliche), so a field place and the truck both on the road leg were never away and no outcome landed. 1: on that land the player is home only within 300 m of the diner itself or near the town's places; farther out is away. 0 as before. Read live."));
 TAutoConsoleVariable<int32> CvTells(TEXT("s47.field.StandingTells"),1,TEXT("FELT-0212 (audit item 12): town trust rising is felt on the next arrival in Caliche (a lifted hand, a line in their talk) and Dr. Ward's standing rising at SARO (a telex chatter and a stamp: acknowledged, stamped and filed). No numbers. 1 on, 0 silent as before. Read live."));

 using namespace S47FieldOutcome;

 struct FRakePart{TWeakObjectPtr<UStaticMeshComponent> C;};
 struct FRake{FString Id,Area;TArray<FRakePart> Parts;FVector At=FVector::ZeroVector;double LookFor=0;};
 const TCHAR* RakeGroupFor(const FString& Area)
 {
  if(Area==TEXT("saro")||Area==TEXT("motel"))return TEXT("ext.group");
  if(Area==TEXT("road")||Area==TEXT("diner"))return TEXT("world.legs.road.area.group");
  return nullptr;
 }
 bool RakeAreaChanged(const FRake& R,const FString& Area){return R.Area!=Area;}
 struct FState
 {
  TWeakObjectPtr<US47Main> Main;const void* Session=nullptr;
  double AskIn=0,LastAway=-1,GapIn=0;
  int32 Trust=-1,Ward=-1;bool bTrustOwed=false,bWardOwed=false,bTrustRose=false;int32 TrustTurn=0;
  TMap<FString,double> Nudged; // a witness's wave-over said (clock): the next arrival has it said anyway
  TArray<FRake> Rakes;
  TWeakObjectPtr<UMaterialInstanceDynamic> Dark,Light;
 };
 FState& St(){static FState S;return S;}
 bool WorldAlive(){return !IsEngineExitRequested()&&!GExitPurge&&!IsGarbageCollecting();}
 void DropRake(FRake& R){if(WorldAlive())for(FRakePart& P:R.Parts)if(UStaticMeshComponent* C=P.C.Get())C->DestroyComponent();R.Parts.Reset();}
 void Reset(FState& S)
 {
  for(FRake& R:S.Rakes)DropRake(R);
  S.Rakes.Reset();S.Nudged.Reset();S.AskIn=0;S.LastAway=-1;S.GapIn=0;S.Trust=-1;S.Ward=-1;S.bTrustOwed=S.bWardOwed=S.bTrustRose=false;S.TrustTurn=0;S.Dark.Reset();S.Light.Reset();
 }
 uint32 Salt(const FString& Id){return FCrc::StrCrc32(*Id);}
 FString Fill(const TCHAR* Text,const FString& Place){return FString(Text).Replace(TEXT("{place}"),*Place);}
 FString PlaceTitle(const FS47FreeformSession& F,const FString& Id){return F.EventPlaces?F.EventPlaces->TitleOf(Id):FString(TEXT("somewhere out there"));}
 // FELT-GAPS-20261205: within DinerHomeM of the diner building (road-local)
 // (pure) on the diner's area: home as before with the switch off or the player's place unknown, else only near the diner
 bool DinerLandHome(bool bSwitch,bool bKnown,double X,double Z)
 {
  return !bSwitch||!bKnown||FVector2D::Distance(FVector2D(X,Z),FVector2D(S47RoadShape::DINER().X,S47RoadShape::DINER().Z))<=DinerHomeM;
 }
 // The player's road-local place on the land they are in (false: not known).
 bool PlayerRoad(const US47Main* M,double& OutX,double& OutZ,FVector& OutPos)
 {
  if(!M||!M->Player||!IsValid(M->Web.Get()))return false;
  const FS47DriveController* D=M->World&&M->World->bDriving?M->World->CabDrive():nullptr;
  OutPos=D?D->Pos:M->Player->Pos;
  return S47OpenLand::RoadOf(M->Web->Area(),OutPos.X,OutPos.Z,OutX,OutZ);
 }
 bool InTown(const US47Main* M,const FS47FreeformSession& F)
 {
  if(!M||!IsValid(M->Web.Get()))return false;
  double X=0,Z=0;FVector P;
  if(M->Web->Area()==TEXT("diner"))
  {
   // FELT-GAPS-20261205 (s47.field.AwayOnRoad): the road leg's land is the diner's area too; home only near the diner itself
   const bool bSwitch=CvAwayOnRoad.GetValueOnAnyThread()!=0;
   const bool bKnown=bSwitch&&PlayerRoad(M,X,Z,P); // (own statement: X and Z are read below, and argument order is unspecified)
   if(DinerLandHome(bSwitch,bKnown,X,Z))return true; // (farther out: home only near the town's places, below)
  }
  return F.EventPlaces&&PlayerRoad(M,X,Z,P)&&F.EventPlaces->NearestTo(FVector2D(X,Z),TownM,ES47PlaceTrait::Town)!=nullptr;
 }
 // The first of Caliche's people who is about (not gone), turned by Turn.
 FString Somebody(const FS47FreeformSession& F,uint32 Turn)
 {
  const TArray<FString>& All=FS47Townsfolk::People();
  for(int32 I=0;I<All.Num();++I){const FString& Who=All[(int32(Turn%uint32(FMath::Max(1,All.Num())))+I)%All.Num()];if(!F.Townsfolk||!F.Townsfolk->Away(Who))return Who;}
  return All.IsEmpty()?FString():All[0];
 }
 void Paper(US47Main* M,float Gain=.32f){if(M&&IsValid(M->Audio)){FS47Sound P;P.Gain=Gain;M->Audio->Sfx(TEXT("paper1"),P);}}
 void Phone(US47Main* M){if(M&&IsValid(M->Audio)){FS47Sound P;P.Gain=.35f;M->Audio->Sfx(TEXT("phoneRing"),P);}}
 void Stamp(US47Main* M){if(M&&IsValid(M->Audio)){FS47Sound T;T.Gain=.25f;T.Rate=.8f;M->Audio->Sfx(TEXT("printer"),T);FS47Sound S;S.Gain=.6f;S.When=.9f;M->Audio->Sfx(TEXT("thudSoft"),S);Paper(M,.3f);}}

 // ---- what a waiting consequence is about: a source or a case, one view of both ----
 struct FEntry
 {
  FString Id;bool bCase=false;int32 Night=0,CaseOutcome=0;EOut Out=EOut::None;ECq Cq=ECq::None;int32 State=0;double At=-1;
  FString PlaceId,Place;
 };
 TArray<FEntry> Entries(const FS47FreeformSession& F)
 {
  TArray<FEntry> Out;
  for(const FS47FieldSources::FSource& S:F.FieldSources.All())
  {
   if(S.Out.IsEmpty())continue;
   FEntry E;E.Id=S.Id;E.Night=S.Night;E.Out=OutOf(S.Out);E.Cq=CqOf(S.Cq);E.State=S.CqState;E.At=S.CqAt;E.PlaceId=S.Place;E.Place=PlaceTitle(F,S.Place);
   Out.Add(E);
  }
  for(const FS47FieldSources::FCaseOut& C:F.FieldSources.CaseOuts())
  {
   FEntry E;E.Id=C.Id();E.bCase=true;E.Night=C.Night;E.CaseOutcome=C.Outcome;E.Cq=CqOf(C.Cq);E.State=C.CqState;E.At=C.CqAt;E.Place=C.Place;
   Out.Add(E);
  }
  return Out;
 }
 bool FindEntry(const FS47FreeformSession& F,const FString& Id,FEntry& Out)
 {
  for(const FEntry& E:Entries(F))if(E.Id==Id){Out=E;return true;}
  return false;
 }
 void SetState(FS47FreeformSession& F,const FString& Id,int32 State,double At=-2)
 {
  if(FS47FieldSources::FSource* S=F.FieldSources.Edit(Id)){S->CqState=State;if(At>-2)S->CqAt=At;return;}
  if(FS47FieldSources::FCaseOut* C=F.FieldSources.EditCase(Id)){C->CqState=State;if(At>-2)C->CqAt=At;}
 }
 FString BecauseOf(const FEntry& E,const FString& Extra=FString())
 {
  return E.bCase?CaseBecause(E.CaseOutcome,E.Place)+(Extra.IsEmpty()?FString():TEXT(" ")+Extra):Because(E.Cq,E.Out,E.Place,Extra);
 }
 void Keep(US47Main* M,const FEntry& E,const FString& Text)
 {
  if(!M||!M->Freeform)return;
  const FString Key=(TEXT("fo-because.")+E.Id).Left(80);
  if(!M->Freeform->HasFinding(Key))M->Freeform->RecordEvidence(Key,Text);
 }

 // ---- the witness: the record at the place (if any) and the words a townsperson says ----
 FString WitnessLine(const FS47FreeformSession& F,const FEntry& E,FString* OutRecId=nullptr,FString* OutRevised=nullptr)
 {
  if(E.bCase)return CaseTownLine(E.CaseOutcome,E.Place);
  const FS47Witness::FRec* R=F.Tips?F.Tips->Witness().About(E.PlaceId,E.Id):nullptr;
  if(R)
  {
   const FString Rev=R->Revised.IsEmpty()?Revision(E.Out,E.Place,Salt(E.Id)):R->Revised;
   if(OutRecId)*OutRecId=R->Id;
   if(OutRevised)*OutRevised=Rev;
   return RelayLine(R->Who,E.Place,Rev);
  }
  return FirstHandLine(E.Out,E.Place,Salt(E.Id));
 }
 void LandWitness(US47Main* M,const FEntry& E,const FString& Who,bool bSaid)
 {
  FS47FreeformSession& F=*M->Freeform;
  FString RecId,Rev;const FString Line=WitnessLine(F,E,&RecId,&Rev);
  if(!RecId.IsEmpty()&&F.Tips)F.Tips->Witness().Revise(RecId,Rev);
  Keep(M,E,BecauseOf(E,FString::Printf(TEXT("%s: \"%s\""),*FS47Townsfolk::Called(Who),*Line)));
  if(!bSaid&&M->UI)M->UI->Toast(FS47Townsfolk::Speaker(Who)+TEXT(": ")+Line,9.f);
  Paper(M);
  SetState(F,E.Id,StateLanded);
  UE_LOG(LogTemp,Display,TEXT("S47: field outcome %s landed: %s tells it%s%s"),*E.Id,*Who,bSaid?TEXT(" in talk"):TEXT(" (said anyway)"),RecId.IsEmpty()?TEXT(""):*(TEXT(", statement revised ")+RecId));
  M->RequestAutosave();
 }

 // ---- the rake on the ground ----
 UMaterialInstanceDynamic* RakeMat(US47Main* M,bool bLight)
 {
  FState& S=St();
  TWeakObjectPtr<UMaterialInstanceDynamic>& Have=bLight?S.Light:S.Dark;
  if(UMaterialInstanceDynamic* X=Have.Get())return X;
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Trans.M_Web_Lit_Trans"));
  if(!Base||!IsValid(M->Web.Get()))return nullptr;
  UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(Base,M->Web.Get());
  Mid->SetScalarParameterValue(TEXT("NativeLighting"),1);Mid->SetScalarParameterValue(TEXT("UseMap"),0);
  Mid->SetScalarParameterValue(TEXT("Roughness"),.95f);Mid->SetScalarParameterValue(TEXT("Specular"),.1f);
  Mid->SetVectorParameterValue(TEXT("Color"),bLight?FLinearColor(.62,.53,.40):FLinearColor(.14,.10,.07));
  Mid->SetScalarParameterValue(TEXT("Opacity"),bLight?.38f:.55f);
  Have=Mid;return Mid;
 }
 double GroundAt(US47Main* M,const FVector& At)
 {
  UWorld* W=M->Web->GetWorld();
  if(!W)return At.Y;
  FHitResult Hit;FCollisionQueryParams Q(TEXT("S47FieldOutcomeRake"),true);if(M->Player)Q.AddIgnoredActor(M->Player.Get());
  if(W->LineTraceSingleByChannel(Hit,S47Three::ToUE(FVector(At.X,At.Y+3.,At.Z)),S47Three::ToUE(FVector(At.X,At.Y-6.,At.Z)),ECC_Visibility,Q))return S47Three::ToThree(Hit.ImpactPoint).Y;
  return At.Y;
 }
 void LayRake(US47Main* M,FRake& R,double X,double Z,uint32 Seed)
 {
  AS47Web* W=M->Web.Get();
  auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
  if(!W||!Plane)return;
  const FString Area=W->Area();
  R.Area=Area;
  const TCHAR* Group=RakeGroupFor(Area);
  const int32 Root=Group?W->Handle(Group):-1;
  FRandomStream Rs{int32(Seed)};
  const double Yaw=Rs.FRandRange(0.f,360.f);
  const FVector2D Along(FMath::Sin(FMath::DegreesToRadians(Yaw)),FMath::Cos(FMath::DegreesToRadians(Yaw))),Across(Along.Y,-Along.X);
  // a patch about three metres by four, raked one way: dark grooves and the light ridges between them, a few short strokes at the edge
  constexpr int32 Grooves=14;
  for(int32 I=0;I<Grooves*2;++I)
  {
   const bool bLight=I%2==1;
   const double Off=(I-Grooves)*.11+Rs.FRandRange(-.01f,.01f);
   const double Len=(I<3||I>Grooves*2-4)?Rs.FRandRange(1.2f,2.f):Rs.FRandRange(3.4f,4.1f);
   const FVector2D C=FVector2D(X,Z)+Across*Off+Along*Rs.FRandRange(-.25f,.25f);
   FVector At=S47OpenLand::FromRoad(Area,C.X,C.Y);At.Y=S47FarmWorld::FloorRoad(C.X,C.Y);At.Y=GroundAt(M,At);
   auto* Comp=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(TEXT("S47FieldOutcomeRake"))));
   Comp->SetMobility(EComponentMobility::Movable);Comp->SetupAttachment(W->GetRootComponent());Comp->SetStaticMesh(Plane);
   if(UMaterialInstanceDynamic* Mat=RakeMat(M,bLight))Comp->SetMaterial(0,Mat);
   Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);Comp->SetCastShadow(false);
   Comp->SetWorldLocationAndRotation(S47Three::ToUE(At+FVector(0,bLight?.014:.012,0)),FRotator(0,-Yaw,0));
   Comp->SetWorldScale3D(FVector(bLight?.05:.035,Len,1.));
   Comp->RegisterComponent();
   if(Root>=0)W->AdoptNode(Comp,Root,Comp->GetName());
   FRakePart P;P.C=Comp;R.Parts.Add(P);
   if(I==Grooves)R.At=At;
  }
  UE_LOG(LogTemp,Display,TEXT("S47: field outcome %s: the raked ground laid at %.0f %.0f (%d strokes)"),*R.Id,X,Z,R.Parts.Num());
 }
 void StepRakes(US47Main* M,FS47FreeformSession& F,double Dt)
 {
  FState& S=St();
  const int32 Night=FS47FreeformSession::NightOf(F.Clock());
  double Px=0,Pz=0;FVector Pos;
  const FString Area=IsValid(M->Web.Get())?M->Web->Area():FString();
  const bool bWhere=RakeGroupFor(Area)!=nullptr&&PlayerRoad(M,Px,Pz,Pos);
  for(int32 I=S.Rakes.Num()-1;I>=0;--I)if(!bWhere||RakeAreaChanged(S.Rakes[I],Area)){DropRake(S.Rakes[I]);S.Rakes.RemoveAt(I);}
  TSet<FString> Want;
  if(bWhere)for(const FS47FieldSources::FSource& Src:F.FieldSources.All())
  {
   // (review S6) only once the miss has been told on a return, or from the night after next: never before the player can know
   if(CqOf(Src.Cq)!=ECq::Rake||Night>Src.Night+KeepNights||Night<=Src.Night||(Src.CqState!=StateLanded&&Night<=Src.Night+1))continue;
   if(FVector2D::Distance(FVector2D(Src.X,Src.Z),FVector2D(Px,Pz))>RakeDrawM)continue;
   Want.Add(Src.Id);
   if(!S.Rakes.ContainsByPredicate([&Src](const FRake& R){return R.Id==Src.Id;})){FRake R;R.Id=Src.Id;LayRake(M,R,Src.X+2.5,Src.Z-1.5,Salt(Src.Id)^uint32(F.Seed()));S.Rakes.Add(MoveTemp(R));}
  }
  for(int32 I=S.Rakes.Num()-1;I>=0;--I)if(!Want.Contains(S.Rakes[I].Id)){DropRake(S.Rakes[I]);S.Rakes.RemoveAt(I);}
  // seen: near and looking at it a moment, by day or by the lamp: a thought, a sound of wind, a record
  for(FRake& R:S.Rakes)
  {
   const FString Key=(TEXT("fo-rake-seen.")+R.Id).Left(80);
   if(F.HasFinding(Key)||R.Parts.IsEmpty()||F.Held()||M->ModalOpen())continue;
   const FVector2D To(R.At.X-Pos.X,R.At.Z-Pos.Z);const double Dist=To.Size();
   bool bLook=Dist<RakeSeenM;
   if(bLook&&Dist>1.5)
   {
    FVector2D View(-FMath::Sin(M->Player->Yaw),-FMath::Cos(M->Player->Yaw));
    const APlayerController* PC=M->Web->GetWorld()?M->Web->GetWorld()->GetFirstPlayerController():nullptr;
    if(PC&&PC->PlayerCameraManager){const FVector V=PC->PlayerCameraManager->GetCameraRotation().Vector();if(!FVector2D(V.X,V.Y).IsNearlyZero())View=FVector2D(V.X,V.Y).GetSafeNormal();}
    bLook=FVector2D::DotProduct(View,To/Dist)>.5;
   }
   R.LookFor=bLook?R.LookFor+Dt:0;
   if(R.LookFor<RakeSeenSecs)continue;
   const FS47FieldSources::FSource* Src=F.FieldSources.Find(R.Id);
   if(M->UI)M->UI->Thought(RakeThought(),5.f);
   if(IsValid(M->Audio)){FS47Sound G;G.Gain=.35f;G.At=R.At;M->Audio->Sfx(TEXT("gust"),G);}
   S47Rumble::Pulse(M,.25f,.12f,S47Rumble::Tick);
   F.RecordEvidence(Key,RakeRecord(Src?PlaceTitle(F,Src->Place):FString(TEXT("the place"))));
   UE_LOG(LogTemp,Display,TEXT("S47: field outcome %s: the raked ground seen"),*R.Id);
   M->RequestAutosave();
  }
 }

 // ---- night closes: classify the night's sources, one consequence for the night ----
 // What a source came to, from what the game kept (pure but the session's reads).
 EOut OutcomeOf(const FS47FreeformSession& F,const FS47FieldSources::FSource& S,ECq& OutCq)
 {
  FFacts Fx;
  Fx.bSkip=S.Kind==FS47FieldSources::PulseKind||S.Kind==TEXT("ordinary_like");
  Fx.bOrdinary=S.Kind==TEXT("ordinary");
  Fx.bExplained=Fx.bOrdinary&&S.Settled>=0;
  Fx.Questions=S47FieldQuestions::Count(S47FieldQuestions::Answered(F.FieldPay.All(),S.Id));
  Fx.bLooked=FS47FieldSources::Looked(S);
  Fx.bKnown=!S.Links.IsEmpty()||(F.Places&&(F.Places->Found(S.Place)||F.Places->Heard(S.Place)));
  for(const TPair<FString,int32>& K:F.FindingDayMap())if(K.Value==S.Night&&K.Key.StartsWith(TEXT("taken-"))){Fx.bTaken=Fx.bKnown||Fx.bLooked;break;}
  const EOut O=Classify(Fx);
  OutCq=ConsequenceOf(O,Fx.bKnown);
  if(Fx.bOrdinary&&O!=EOut::Explained)OutCq=ECq::None; // an ordinary thing nobody went to leaves nothing behind
  return O;
 }
 void ClassifyNights(FS47FreeformSession& F,int32 Night,double Now)
 {
  TMap<int32,TArray<FString>> ByNight;
  for(const FS47FieldSources::FSource& S:F.FieldSources.All())if(S.Out.IsEmpty()&&S.Night<Night)ByNight.FindOrAdd(S.Night).Add(S.Id);
  for(const TPair<int32,TArray<FString>>& N:ByNight)
  {
   FString Best;int32 BestP=-1;
   TMap<FString,TPair<EOut,ECq>> Got;
   for(const FString& Id:N.Value)
   {
    const FS47FieldSources::FSource* S=F.FieldSources.Find(Id);if(!S)continue;
    ECq C=ECq::None;const EOut O=OutcomeOf(F,*S,C);
    Got.Add(Id,TPair<EOut,ECq>(O,C));
    if(C!=ECq::None&&Priority(O)>BestP){BestP=Priority(O);Best=Id;}
   }
   const bool bOld=N.Key<Night-OldNights;
   for(const TPair<FString,TPair<EOut,ECq>>& G:Got)
   {
    FS47FieldSources::FSource* S=F.FieldSources.Edit(G.Key);if(!S)continue;
    const bool bCarries=!bOld&&G.Key==Best;
    S->Out=OutName(G.Value.Key);S->Cq=CqName(bCarries?G.Value.Value:ECq::None);
    S->CqState=bCarries?StateWaiting:StateNone;S->CqAt=Now;
    UE_LOG(LogTemp,Display,TEXT("S47: field outcome: %s (%s at %s, night %d) is %s%s"),*S->Id,*S->Kind,*S->Place,S->Night,*S->Out,bCarries?*FString::Printf(TEXT(", carries %s"),*S->Cq):TEXT(""));
   }
  }
  // what came in after the night closed (a print developed the next day, a statement backed up at OPS): a consequence still waiting
  // is lifted to the better outcome, never lowered
  for(const FS47FieldSources::FSource& Src:F.FieldSources.All())
  {
   if(Src.CqState!=StateWaiting)continue;
   ECq C=ECq::None;const EOut O=OutcomeOf(F,Src,C);
   if(C==ECq::None||Priority(O)<=Priority(OutOf(Src.Out)))continue;
   if(FS47FieldSources::FSource* S=F.FieldSources.Edit(Src.Id))
   {
    UE_LOG(LogTemp,Display,TEXT("S47: field outcome: %s lifted from %s to %s (carries %s)"),*S->Id,*S->Out,OutName(O),CqName(C));
    S->Out=OutName(O);S->Cq=CqName(C);
   }
  }
 }

 // ---- a consequence lands ----
 // True when it did something (said, queued, landed): the next waits a few seconds.
 bool Deliver(US47Main* M,FS47FreeformSession& F,const FEntry& E,bool bSaro,bool bTown,double Now)
 {
  FState& S=St();
  switch(E.Cq)
  {
  case ECq::Earl:
  {
   const FString Id=FString(EarlPrefix)+E.Id;
   if(F.Tips&&F.Tips->Confirm(Id))
   {
    SetState(F,E.Id,StateWithEarl,Now);
    if(M->UI)M->UI->Toast(EarlPhoneToast(bTown),7.f);
    Phone(M);
    UE_LOG(LogTemp,Display,TEXT("S47: field outcome %s: queued for Earl on 1420"),*E.Id);
    M->RequestAutosave();
    return true;
   }
   else{EarlSaid(M,Id,false);if(M->UI)M->UI->Toast(EarlNoteText(E.Place,bSaro),9.f);Phone(M);} // (no 1420 queue: his note, at once)
   return true;
  }
  case ECq::Witness:
  {
   const FString Who=Somebody(F,Salt(E.Id));
   if(bTown)
   {
    const double* Waved=S.Nudged.Find(E.Id);
    if(!Waved)
    {
     S.Nudged.Add(E.Id,Now);
     if(M->UI)M->UI->Toast(NudgeToast(FS47Townsfolk::Called(Who),E.Place),7.f);
     Paper(M,.2f);
     UE_LOG(LogTemp,Display,TEXT("S47: field outcome %s: %s waves the player over"),*E.Id,*Who);
     return true;
    }
    if(S.LastAway>*Waved){LandWitness(M,E,Who,false);return true;} // a second arrival: said across the lot
    return false;
   }
   if(bSaro&&Now-E.At>=WitnessAfter){Phone(M);LandWitness(M,E,Who,false);return true;} // too long without Caliche: they call the station
   return false;
  }
  case ECq::Access:
  {
   FString New;
   if(F.Places)for(int32 Try=0;Try<6&&New.IsEmpty();++Try)New=F.Places->NextUnknown(int32((Salt(E.Id)+uint32(Try)*7919u)%100000u));
   FString NewTitle=New.IsEmpty()?E.Place:FString(FS47Places::Def(New)?FS47Places::Def(New)->Title:*PlaceTitle(F,New));
   if(!New.IsEmpty())F.Places->Hear(New);
   if(M->UI)M->UI->Toast(AccessToast(NewTitle,E.bCase,bTown),9.f);
   Keep(M,E,BecauseOf(E,New.IsEmpty()?FString():FString::Printf(TEXT("%s is pencilled on your map."),*NewTitle)));
   Paper(M);S47Rumble::Pulse(M,.2f,.1f,S47Rumble::Tick);
   SetState(F,E.Id,StateLanded);
   UE_LOG(LogTemp,Display,TEXT("S47: field outcome %s landed: access, %s heard of"),*E.Id,New.IsEmpty()?TEXT("no new place"):*New);
   M->RequestAutosave();
   return true;
  }
  case ECq::Rake:
  {
   if(M->UI)M->UI->Toast(RakeToast(E.Place),7.f);
   Keep(M,E,BecauseOf(E));
   Paper(M,.25f);
   SetState(F,E.Id,StateLanded);
   UE_LOG(LogTemp,Display,TEXT("S47: field outcome %s landed: missed, the ground raked over"),*E.Id);
   M->RequestAutosave();
   return true;
  }
  default:SetState(F,E.Id,StateLanded);return false;
  }
 }
 // N-26: what is owed, mirrored to the register that is saved (nothing kept: as before)
 void KeepTells(FS47FreeformSession& F)
 {
  const FState& S=St();FS47FieldSources::FTells& K=F.FieldSources.Tells;
  K.Trust=S.Trust;K.Ward=S.Ward;K.Turn=S.TrustTurn;K.bTrustOwed=S.bTrustOwed;K.bWardOwed=S.bWardOwed;
 }
 void StepTells(US47Main* M,FS47FreeformSession& F,bool bSaro,bool bTown)
 {
  FState& S=St();
  const int32 Trust=F.TownTrust();
  const int32 Ward=FS47FreeformSession::EvidenceStanding()?F.StandingCounted()/5:0;
  if(S.Trust<0){S.Trust=Trust;S.Ward=Ward;return;} // the game as loaded: nothing to tell yet
  if(Trust>S.Trust){S.bTrustOwed=S.bTrustRose=true;S.TrustTurn=Trust;}
  if(Ward>S.Ward)S.bWardOwed=true;
  S.Trust=FMath::Max(S.Trust,Trust);S.Ward=FMath::Max(S.Ward,Ward);
  if(!TellsOn())S.bTrustOwed=S.bWardOwed=false;
  KeepTells(F);
  if(!TellsOn())return;
  if(S.bWardOwed&&bSaro)
  {
   S.bWardOwed=false;
   if(M->UI)M->UI->Toast(WardToast(),6.f);
   Stamp(M);S47Rumble::Pulse(M,.3f,.15f,S47Rumble::Tick);
   UE_LOG(LogTemp,Display,TEXT("S47: standing tell: Dr. Ward's point %d acknowledged at SARO"),S.Ward);
   S.GapIn=6;
   KeepTells(F);
   return;
  }
  if(S.bTrustOwed&&bTown)
  {
   // the toast now; their line in the next talk (TownLinesFor) until it is said
   const FString Who=Somebody(F,uint32(S.TrustTurn)*2654435761u);
   if(M->UI)M->UI->Toast(TrustToast(FS47Townsfolk::Called(Who)),6.f);
   Paper(M,.15f);
   UE_LOG(LogTemp,Display,TEXT("S47: standing tell: town trust %d felt in Caliche (%s)"),S.Trust,*Who);
   S.bTrustOwed=false;S.GapIn=6;
   KeepTells(F);
  }
 }
}

using namespace S47FieldOutcomeLocal;

bool S47FieldOutcome::On(){return CvOutcomes.GetValueOnAnyThread()!=0;}
bool S47FieldOutcome::TellsOn(){return CvTells.GetValueOnAnyThread()!=0;}

S47FieldOutcome::EOut S47FieldOutcome::Classify(const FFacts& F)
{
 if(F.bSkip)return EOut::None;
 if(F.bExplained)return EOut::Explained;
 if(F.bOrdinary)return EOut::Missed;
 if(F.bTaken)return EOut::Taken;
 if(F.Questions>=2)return EOut::Documented;
 if(F.Questions==1||F.bLooked)return EOut::Thin;
 return EOut::Missed;
}
S47FieldOutcome::ECq S47FieldOutcome::ConsequenceOf(EOut O,bool bKnown)
{
 switch(O)
 {
 case EOut::Documented:return ECq::Earl;
 case EOut::Thin:case EOut::Taken:return ECq::Witness;
 case EOut::Explained:return ECq::Access;
 case EOut::Missed:return bKnown?ECq::Rake:ECq::None; // a place the station never heard of: nothing to miss
 default:return ECq::None;
 }
}
int32 S47FieldOutcome::Priority(EOut O)
{
 switch(O){case EOut::Documented:return 5;case EOut::Explained:return 4;case EOut::Taken:return 3;case EOut::Thin:return 2;case EOut::Missed:return 1;default:return 0;}
}
S47FieldOutcome::ECq S47FieldOutcome::CaseConsequence(int32 Outcome)
{
 switch(Outcome){case 1:return ECq::Witness;case 2:return ECq::Earl;case 3:return ECq::Access;case 4:return ECq::Witness;case 5:return ECq::Witness;default:return ECq::None;}
}
const TCHAR* S47FieldOutcome::OutName(EOut O)
{
 switch(O){case EOut::Documented:return TEXT("documented");case EOut::Thin:return TEXT("thin");case EOut::Explained:return TEXT("explained");case EOut::Missed:return TEXT("missed");case EOut::Taken:return TEXT("taken");default:return TEXT("none");}
}
S47FieldOutcome::EOut S47FieldOutcome::OutOf(const FString& Name)
{
 for(const EOut O:{EOut::Documented,EOut::Thin,EOut::Explained,EOut::Missed,EOut::Taken})if(Name==OutName(O))return O;
 return EOut::None;
}
const TCHAR* S47FieldOutcome::CqName(ECq C)
{
 switch(C){case ECq::Earl:return TEXT("earl");case ECq::Witness:return TEXT("witness");case ECq::Access:return TEXT("access");case ECq::Rake:return TEXT("rake");default:return TEXT("none");}
}
S47FieldOutcome::ECq S47FieldOutcome::CqOf(const FString& Name)
{
 for(const ECq C:{ECq::Earl,ECq::Witness,ECq::Access,ECq::Rake})if(Name==CqName(C))return C;
 return ECq::None;
}
bool S47FieldOutcome::Due(double DecidedAt,double LastAway,bool bHome){return bHome&&DecidedAt>=0&&LastAway>DecidedAt;}

FString S47FieldOutcome::Because(ECq C,EOut O,const FString& Place,const FString& Extra)
{
 FString T;
 switch(C)
 {
 case ECq::Earl:T=Fill(TEXT("Because you documented {place} that night, Earl passed on the county's thanks on 1420. Caliche has heard the station does the work."),Place);break;
 case ECq::Witness:T=O==EOut::Taken?Fill(TEXT("Because you lost hours out by {place}, somebody in Caliche remembers your truck there."),Place)
  :Fill(TEXT("Because you only had a quick look at {place}, somebody went back over what they saw."),Place);break;
 case ECq::Access:T=Fill(TEXT("Because you accounted for what was at {place}, its owner left word: his back gate is open to the station's truck."),Place);break;
 case ECq::Rake:T=Fill(TEXT("Because nobody from the station went to {place} that night, the ground there has been raked over. Whatever it left is gone."),Place);break;
 default:break;
 }
 return Extra.IsEmpty()?T:T+TEXT(" ")+Extra;
}
FString S47FieldOutcome::CaseBecause(int32 Outcome,const FString& Place)
{
 switch(Outcome)
 {
 case 1:return Fill(TEXT("Because nobody from the station was at {place} when it broke out, Caliche talks about it."),Place);
 case 2:return Fill(TEXT("Because the array logged the burst at {place}, Earl passed on the county's thanks on 1420."),Place);
 case 3:return Fill(TEXT("Because you saw it go at {place} with the array logging the same minute, the deputy left word: the county's back gates are open to the station."),Place);
 case 4:return Fill(TEXT("Because you walked home from {place} in the dark, somebody in Caliche saw you on the shoulder."),Place);
 case 5:return Fill(TEXT("Because you lost hours at {place}, somebody in Caliche saw your truck standing empty."),Place);
 default:return FString();
 }
}
FString S47FieldOutcome::Revision(EOut O,const FString& Place,uint32 SaltIn)
{
 if(O==EOut::Taken)return Fill(TEXT("Thinking on it, there was a truck out by {place} that night. Lights on. Nobody in it for a good while."),Place);
 static const TCHAR* const Thin[]={
  TEXT("It was lower than I told it. Low as the fence posts, and no sound to it at all."),
  TEXT("There were two of them, not one. The second one never lit."),
  TEXT("It wasn't moving when I first saw it. It was waiting.")};
 return Thin[SaltIn%3u];
}
FString S47FieldOutcome::RelayLine(const FString& Who,const FString& Place,const FString& Revised)
{
 FString W=Who;
 if(W.StartsWith(TEXT("A ")))W=W.Mid(2);else if(W.StartsWith(TEXT("An ")))W=W.Mid(3);
 if(!W.IsEmpty())W[0]=FChar::ToLower(W[0]);
 return FString::Printf(TEXT("That %s who talked about %s? Came by this morning. Says now: \"%s\""),*W,*Place,*Revised);
}
FString S47FieldOutcome::FirstHandLine(EOut O,const FString& Place,uint32 SaltIn)
{
 if(O==EOut::Taken)return Fill(TEXT("Your truck was out by {place} the other night. Lights on. I went by twice and nobody was in it."),Place);
 return SaltIn%2u==0u?Fill(TEXT("Saw the station's truck out by {place} the other night. Didn't stay long. Whatever it was, it was still there when you left."),Place)
  :Fill(TEXT("My boy says you were out at {place} and gone again in ten minutes. He went back. Says the ground's not right there."),Place);
}
FString S47FieldOutcome::CaseTownLine(int32 Outcome,const FString& Place)
{
 switch(Outcome)
 {
 case 1:return Fill(TEXT("Heard something tore up {place} the other night and nobody from the station came out. Folks noticed."),Place);
 case 4:return Fill(TEXT("Somebody saw a man walking the shoulder in the dark the night of {place}. Said he walked like you."),Place);
 case 5:return Fill(TEXT("Your truck sat on the shoulder near {place} half that night with the lights on. Nobody in it. I wrote it down."),Place);
 default:return FString();
 }
}
FString S47FieldOutcome::NudgeToast(const FString& Called,const FString& Place)
{
 FString C=Called;if(!C.IsEmpty())C[0]=FChar::ToUpper(C[0]);
 return FString::Printf(TEXT("Caliche / %s waves you over. Something about %s."),*C,*Place);
}
FString S47FieldOutcome::EarlPhoneToast(bool bInTown)
{
 return bInTown?FString(TEXT("Caliche / Earl, through the window of his car: he has something about the station for tonight's programme. The truck radio gets 1420."))
  :FString(TEXT("SARO PHONE / 1420 called: Earl has something about the station for tonight's programme. The truck radio gets 1420."));
}
FString S47FieldOutcome::EarlToast(const FString& Place){return FString::Printf(TEXT("1420 / Earl passes on the county's thanks to the station. That was your night at %s."),*Place);}
FString S47FieldOutcome::EarlNoteText(const FString& Place,bool bAtSaro)
{
 const FString Said=FString::Printf(TEXT("\"%s\""),S47PointOut::OnAirText());
 return bAtSaro?FString::Printf(TEXT("SARO PHONE / Earl at 1420: read this on the air while you were out, about %s. %s"),*Place,*Said)
  :FString::Printf(TEXT("Earl's note: read this on the air for you, about %s. %s"),*Place,*Said);
}
FString S47FieldOutcome::AccessToast(const FString& NewPlace,bool bFromCase,bool bInTown)
{
 const TCHAR* Where=bInTown?TEXT("Left at the diner for the station"):TEXT("Folded under SARO's door");
 if(bFromCase)return FString::Printf(TEXT("%s, from the deputy: \"County's back gates are open to your truck. The old track runs out past %s.\" It is pencilled on your map."),Where,*NewPlace);
 return FString::Printf(TEXT("%s: \"Obliged for clearing that off my place. My back gate's open to your truck. The track runs past %s.\" It is pencilled on your map."),Where,*NewPlace);
}
FString S47FieldOutcome::RakeToast(const FString& Place){return FString::Printf(TEXT("Field file / %s: nobody went. Whatever was there will not wait."),*Place);}
FString S47FieldOutcome::RakeThought(){return TEXT("Somebody raked this. Fresh tines, all one way.");}
FString S47FieldOutcome::RakeRecord(const FString& Place){return FString::Printf(TEXT("%s: the ground raked over since the night nobody went out. Tine marks, all one way. Nothing left to cast or photograph."),*Place);}
FString S47FieldOutcome::TrustToast(const FString& Called)
{
 FString C=Called;if(!C.IsEmpty())C[0]=FChar::ToUpper(C[0]);
 return FString::Printf(TEXT("Caliche / %s lifts a hand as the truck goes by. Word is the station does the work."),*C);
}
FString S47FieldOutcome::TrustLine(int32 Turn)
{
 static const TCHAR* const Lines[]={
  TEXT("Heard about the station on 1420. Folks say you actually go out and look."),
  TEXT("You're the one from the dishes who goes out at night. People talk. Mostly good."),
  TEXT("My sister says the station came out when nobody else would. That counts for something here.")};
 return Lines[FMath::Abs(Turn)%3];
}
FString S47FieldOutcome::WardToast(){return TEXT("SARO TELEX / Dr. Ward's office: field work acknowledged, stamped and filed. The station's file is the better for it.");}
TArray<FString> S47FieldOutcome::Words()
{
 TArray<FString> W;
 const FString P=TEXT("the line shack");
 for(const ECq C:{ECq::Earl,ECq::Witness,ECq::Access,ECq::Rake})for(const EOut O:{EOut::Documented,EOut::Thin,EOut::Taken,EOut::Explained,EOut::Missed})W.Add(Because(C,O,P));
 for(int32 O=1;O<=5;++O)W.Add(CaseBecause(O,P));
 for(const int32 O:{1,4,5})W.Add(CaseTownLine(O,P)); // (only the ways out a witness talks about have a town line; 2 and 3 have none by design)
 for(uint32 Sa=0;Sa<3;++Sa){W.Add(Revision(EOut::Thin,P,Sa));W.Add(FirstHandLine(EOut::Thin,P,Sa));W.Add(TrustLine(int32(Sa)));}
 W.Add(Revision(EOut::Taken,P,0));W.Add(FirstHandLine(EOut::Taken,P,0));W.Add(RelayLine(TEXT("A driver on the CB"),P,Revision(EOut::Thin,P,1)));
 W.Add(NudgeToast(TEXT("the waitress at the diner"),P));W.Add(EarlPhoneToast(false));W.Add(EarlPhoneToast(true));W.Add(EarlToast(P).Replace(TEXT("1420"),TEXT("")));
 W.Add(EarlNoteText(P,true).Replace(TEXT("1420"),TEXT("")));W.Add(EarlNoteText(P,false).Replace(TEXT("1420"),TEXT("")));
 for(const bool bCase:{false,true})for(const bool bTown:{false,true})W.Add(AccessToast(P,bCase,bTown));
 W.Add(RakeToast(P));W.Add(RakeThought());W.Add(RakeRecord(P));W.Add(TrustToast(TEXT("the attendant at the gas station")));W.Add(WardToast());
 for(FString& Each:W)Each.ReplaceInline(TEXT("1420"),TEXT(""));
 return W;
}

// ---------------------------------------------------------------- the session
void S47FieldOutcome::Step(US47Main* M,double Dt)
{
 FS47FreeformSession* F=M?M->Freeform.Get():nullptr;
 FState& S=St();
 if(S.Main.Get()!=M||S.Session!=F||(F&&!F->FieldSources.bTellsBound))
 {
  // (N-26: a session whose register has not been bound yet is a new one, a load or a new game, even at the same address)
  Reset(S);S.Main=M;S.Session=F;
  if(F)
  {
   F->FieldSources.bTellsBound=true;
   const FS47FieldSources::FTells& K=F->FieldSources.Tells;
   if(K.Trust>=0&&(K.bTrustOwed||K.bWardOwed))
   {
    S.Trust=K.Trust;S.Ward=K.Ward;S.bTrustOwed=K.bTrustOwed;S.bTrustRose=K.bTrustOwed;S.bWardOwed=K.bWardOwed;S.TrustTurn=K.Turn;
    UE_LOG(LogTemp,Display,TEXT("S47: field outcome: town trust owed kept over Continue (turn %d)"),K.Turn);
   }
  }
 }
 // (review S1: the tells have their own switch and run whatever s47.field.Outcomes says)
 if(!F||!F->RulesLive()||(!On()&&!TellsOn())){for(FRake& R:S.Rakes)DropRake(R);S.Rakes.Reset();return;}
 const bool bOutcomes=On()&&F->SourcesLive();
 if(bOutcomes)StepRakes(M,*F,Dt);
 else{for(FRake& R:S.Rakes)DropRake(R);S.Rakes.Reset();}
 S.AskIn-=Dt;S.GapIn-=Dt;
 if(S.AskIn>0)return;
 S.AskIn=.5;
 const double Now=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Now);
 const bool bSaro=F->AtSaroNow(),bTown=!bSaro&&InTown(M,*F),bHome=bSaro||bTown;
 if(!bHome)S.LastAway=Now;
 if(bOutcomes)ClassifyNights(*F,Night,Now); // (CloseNights is the same, for the tests)
 if(F->Held()||M->ModalOpen()||!bHome)return;
 StepTells(M,*F,bSaro,bTown);
 if(S.GapIn>0||!bOutcomes)return;
 for(const FEntry& E:Entries(*F))
 {
  if(E.Cq==ECq::None)continue;
  if(E.State==StateWithEarl)
  {
   // (review S5) said already (its record kept) or no longer on his queue with nothing said: not left waiting for ever
   const FString EId=FString(EarlPrefix)+E.Id;
   const bool bQueued=F->Tips&&F->Tips->ConfirmWaiting().ContainsByPredicate([&EId](const FS47RadioTips::FConfirm& X){return X.Id==EId;});
   if(F->HasFinding((TEXT("earl-confirmed.")+EId).Left(80))||(!bQueued&&!(F->Tips&&S47PointOut::On()))){SetState(*F,E.Id,StateLanded);continue;}
   // still waiting for his turn three hours on, back at SARO: his note by the phone, and off his queue
   if(bSaro&&Now-E.At>=EarlNoteAfter&&S.LastAway>E.At){if(F->Tips)F->Tips->Withdraw(FString(EarlPrefix)+E.Id);EarlSaid(M,FString(EarlPrefix)+E.Id,false);if(M->UI)M->UI->Toast(EarlNoteText(E.Place,true),9.f);Phone(M);S.GapIn=8;return;}
   continue;
  }
  if(E.State!=StateWaiting||!Due(E.At,S.LastAway,bHome))continue;
  if(Deliver(M,*F,E,bSaro,bTown,Now)){S.GapIn=8;return;} // one a turn, a few seconds between
 }
}

bool S47FieldOutcome::AddCase(FS47FreeformSession& F,const TCHAR* Key,int32 Night,int32 Outcome,const FString& Place)
{
 if(!On()||!Key)return false;
 FS47FieldSources::FCaseOut C;C.Key=Key;C.Night=Night;C.Outcome=Outcome;C.Place=Place;C.Cq=CqName(CaseConsequence(Outcome));C.CqState=StateWaiting;C.CqAt=F.Clock();
 if(!F.FieldSources.AddCaseOut(C))return false;
 UE_LOG(LogTemp,Display,TEXT("S47: field outcome: week case %s night %d way out %d leaves %s, on the next return"),Key,Night,Outcome,*C.Cq);
 return true;
}
int32 S47FieldOutcome::CloseNights(FS47FreeformSession& F)
{
 if(!On()||!F.SourcesLive())return 0;
 int32 Before=0;for(const FS47FieldSources::FSource& Src:F.FieldSources.All())Before+=Src.Out.IsEmpty()?0:1;
 ClassifyNights(F,FS47FreeformSession::NightOf(F.Clock()),F.Clock());
 int32 After=0;for(const FS47FieldSources::FSource& Src:F.FieldSources.All())After+=Src.Out.IsEmpty()?0:1;
 return After-Before;
}
void S47FieldOutcome::CaseOutcome(US47Main* M,const TCHAR* Key,int32 Night,int32 Outcome,const FString& Place)
{
 if(M&&M->Freeform&&AddCase(*M->Freeform,Key,Night,Outcome,Place))M->RequestAutosave();
}

void S47FieldOutcome::EarlSaid(US47Main* M,const FString& Id,bool bHeard)
{
 if(!M||!M->Freeform)return;
 FS47FreeformSession& F=*M->Freeform;
 FEntry E;
 if(!FindEntry(F,Id.Mid(FCString::Strlen(EarlPrefix)),E))
 {
  // (review S5) its source or case is gone (a register pruned): kept as said, so nothing waits on it
  const FString Gone=(TEXT("earl-confirmed.")+Id).Left(80);
  if(!F.HasFinding(Gone))F.RecordEvidence(Gone,FString::Printf(TEXT("1420, Earl %s: \"%s\""),bHeard?TEXT("on the air"):TEXT("in his note"),S47PointOut::OnAirText()));
  UE_LOG(LogTemp,Display,TEXT("S47: field outcome %s: Earl said it, its entry is gone: dropped"),*Id);
  return;
 }
 const FString Key=(TEXT("earl-confirmed.")+Id).Left(80);
 if(!F.HasFinding(Key))F.RecordEvidence(Key,FString::Printf(TEXT("1420, Earl %s: \"%s\""),bHeard?TEXT("on the air"):TEXT("in his note"),S47PointOut::OnAirText()));
 Keep(M,E,BecauseOf(E));
 if(bHeard&&M->UI)M->UI->Toast(EarlToast(E.Place),8.f);
 if(bHeard)S47Rumble::Pulse(M,.2f,.2f,S47Rumble::Low);
 SetState(F,E.Id,StateLanded);
 UE_LOG(LogTemp,Display,TEXT("S47: field outcome %s landed: Earl %s"),*E.Id,bHeard?TEXT("on the air"):TEXT("in his note"));
 M->RequestAutosave();
}
FString S47FieldOutcome::EarlNote(US47Main* M,const FString& Id)
{
 FEntry E;
 const bool bHave=M&&M->Freeform&&FindEntry(*M->Freeform,Id.Mid(FCString::Strlen(EarlPrefix)),E);
 return EarlNoteText(bHave?E.Place:FString(TEXT("the station's night out")),false);
}

TArray<S47FieldOutcome::FTownLine> S47FieldOutcome::TownLinesFor(const US47Main* M,const FString& Who)
{
 TArray<FTownLine> Out;
 if(!M||!M->Freeform||Who.IsEmpty())return Out;
 const FS47FreeformSession& F=*M->Freeform;
 if(On())for(const FEntry& E:Entries(F))
 {
  if(E.Cq!=ECq::Witness||E.State!=StateWaiting)continue;
  const FString Line=WitnessLine(F,E);
  if(!Line.IsEmpty()){FTownLine L;L.Key=FString(EarlPrefix)+E.Id;L.Text=Line;Out.Add(L);}
 }
 // audit 12: the town's trust in their talk once it has risen this session (the toast on arrival said it first); not saved
 const FState& S=St();
 if(TellsOn()&&S.Main.Get()==M&&S.bTrustRose&&S.Trust>0){FTownLine L;L.Key=FString::Printf(TEXT("fo:trust.%d"),S.Trust);L.Text=TrustLine(S.Trust);Out.Add(L);}
 return Out;
}
void S47FieldOutcome::TownSaid(US47Main* M,const FString& Key,const FString& Who)
{
 if(!M||!M->Freeform||!IsEarlId(Key)||Key.StartsWith(TEXT("fo:trust.")))return;
 FEntry E;if(!FindEntry(*M->Freeform,Key.Mid(FCString::Strlen(EarlPrefix)),E)||E.State!=StateWaiting)return;
 // who said it: whoever was talked to (the panel has said the line; the record and the revision follow)
 LandWitness(M,E,Who.IsEmpty()?Somebody(*M->Freeform,Salt(E.Id)):Who,true);
}
FString S47FieldOutcome::StateText(const US47Main* M)
{
 if(!M||!M->Freeform)return FString();
 TArray<FString> Parts;
 for(const FEntry& E:Entries(*M->Freeform))if(E.Cq!=ECq::None)Parts.Add(FString::Printf(TEXT("%s %s %s %d"),*E.Id,OutName(E.Out),CqName(E.Cq),E.State));
 return FString::Join(Parts,TEXT("; "));
}

// ---------------------------------------------------------------- self-test
bool S47FieldOutcome::SelfTest(TArray<FString>& Lines)
{
 bool bOk=true;
 const auto Check=[&bOk,&Lines](bool bGood,const TCHAR* Name){bOk&=bGood;Lines.Add(FString(bGood?TEXT("PASS "):TEXT("FAIL "))+TEXT("FIELD-OUTCOME: ")+Name);};
 {
  FFacts F;Check(Classify(F)==EOut::Missed&&ConsequenceOf(EOut::Missed,false)==ECq::None&&ConsequenceOf(EOut::Missed,true)==ECq::Rake,TEXT("nobody went: missed, raked over only where the station knew of it"));
  F.bLooked=true;Check(Classify(F)==EOut::Thin&&ConsequenceOf(EOut::Thin,true)==ECq::Witness,TEXT("only looked at: thin, a witness revises"));
  F.Questions=1;Check(Classify(F)==EOut::Thin,TEXT("one question: thin"));
  F.Questions=2;Check(Classify(F)==EOut::Documented&&ConsequenceOf(EOut::Documented,true)==ECq::Earl,TEXT("two questions: documented, Earl on 1420"));
  F.bTaken=true;Check(Classify(F)==EOut::Taken&&ConsequenceOf(EOut::Taken,true)==ECq::Witness,TEXT("hours lost there: taken, before documented"));
  FFacts O;O.bOrdinary=true;Check(Classify(O)==EOut::Missed,TEXT("an ordinary thing nobody accounted for: missed"));
  O.bExplained=true;O.bTaken=true;Check(Classify(O)==EOut::Explained&&ConsequenceOf(EOut::Explained,false)==ECq::Access,TEXT("an ordinary thing accounted for: explained, an owner's gate"));
  FFacts K;K.bSkip=true;K.Questions=4;Check(Classify(K)==EOut::None,TEXT("the pulse's own causes and the look-alikes are never classified"));
  Check(Priority(EOut::Documented)>Priority(EOut::Explained)&&Priority(EOut::Explained)>Priority(EOut::Taken)&&Priority(EOut::Taken)>Priority(EOut::Thin)&&Priority(EOut::Thin)>Priority(EOut::Missed)&&Priority(EOut::None)==0,
   TEXT("the night's one consequence goes to the best outcome"));
 }
 {
  bool bNames=true;
  for(const EOut O:{EOut::Documented,EOut::Thin,EOut::Explained,EOut::Missed,EOut::Taken})bNames&=OutOf(OutName(O))==O;
  for(const ECq C:{ECq::Earl,ECq::Witness,ECq::Access,ECq::Rake})bNames&=CqOf(CqName(C))==C;
  bNames&=OutOf(TEXT("x"))==EOut::None&&CqOf(FString())==ECq::None;
  bool bCases=true;for(int32 I=1;I<=5;++I)bCases&=CaseConsequence(I)!=ECq::None&&!CaseBecause(I,TEXT("x")).IsEmpty();
  bCases&=CaseConsequence(0)==ECq::None&&CaseConsequence(2)==ECq::Earl&&CaseConsequence(3)==ECq::Access;
  for(const int32 I:{1,4,5})bCases&=CaseConsequence(I)==ECq::Witness&&!CaseTownLine(I,TEXT("x")).IsEmpty();
  Check(bNames&&bCases,TEXT("the words saved read back; each week case's way out A to E has one world change and a reason"));
  Check(!Due(100,50,true)&&!Due(100,150,false)&&Due(100,150,true)&&!Due(-1,150,true),TEXT("a consequence lands on the next return home, having been away since it was decided"));
  { // FELT-GAPS-20261205 gap 3 (s47.field.AwayOnRoad)
   const double Dx=S47RoadShape::DINER().X,Dz=S47RoadShape::DINER().Z;
   Check(DinerLandHome(true,true,Dx,Dz)&&DinerLandHome(true,true,Dx+40,Dz+250)&&!DinerLandHome(true,true,Dx,Dz-DinerHomeM-50)&&!DinerLandHome(true,true,Dx+900,Dz),
    TEXT("gap 3a: on the road leg's land the player is home only within 300 m of the diner; a place out on the road leg is away"));
   Check(DinerLandHome(false,true,Dx,Dz-2000)&&DinerLandHome(true,false,Dx,Dz-2000),TEXT("gap 3b: s47.field.AwayOnRoad 0 (or the player's place unknown): the whole area is home, as before"));
   Check(!Due(100,50,DinerLandHome(true,true,Dx,Dz-1500))&&Due(100,150,DinerLandHome(true,true,Dx,Dz)),TEXT("gap 3c: away out on the road leg after it was decided, it lands back at the diner"));
  }
 }
 {
  // the save: optional keys on the source and the cases; an older save has none and writes none
  FS47FieldSources A;const FString Id=A.Ensure(4,TEXT("landing"),TEXT("wash_north"),812.5,-1440);
  FS47FieldSources::FSource* S=A.Edit(Id);S->Out=OutName(EOut::Documented);S->Cq=CqName(ECq::Earl);S->CqState=StateWithEarl;S->CqAt=1234;
  FS47FieldSources::FCaseOut C;C.Key=TEXT("shed");C.Night=5;C.Outcome=3;C.Place=TEXT("the feed shed");C.Cq=CqName(ECq::Access);C.CqAt=99;
  const bool bAdd=A.AddCaseOut(C)&&!A.AddCaseOut(C);
  FS47FieldSources B;B.Begin(S47J::Read(S47J::Write(A.Save())));
  const FS47FieldSources::FSource* Bs=B.Find(Id);
  Check(bAdd&&Bs&&Bs->Out==TEXT("documented")&&Bs->Cq==TEXT("earl")&&Bs->CqState==StateWithEarl&&FMath::IsNearlyEqual(Bs->CqAt,1234.,.01)&&B.CaseOuts().Num()==1&&B.CaseOuts()[0].Outcome==3&&B.CaseOuts()[0].Id()==TEXT("case.shed.5")
   &&B.CaseOuts()[0].Cq==TEXT("access")&&B.CaseOuts()[0].CqState==StateWaiting,TEXT("the outcome and its consequence survive a Continue, on the source and the case"));
  FS47FieldSources Plain;const FString P=Plain.Ensure(4,TEXT("landing"),TEXT("wash_north"),812.5,-1440);
  const FString Text=S47J::Write(Plain.Save());
  FS47FieldSources OnlyCases;OnlyCases.AddCaseOut(C);
  FS47FieldSources OnlyBack;OnlyBack.Begin(S47J::Read(S47J::Write(OnlyCases.Save())));
  Check(!P.IsEmpty()&&!Text.Contains(TEXT("\"out\""))&&!Text.Contains(TEXT("\"cases\""))&&OnlyCases.Save().IsValid()&&OnlyBack.CaseOuts().Num()==1&&OnlyBack.All().IsEmpty(),
   TEXT("a source never classified saves as before (no \"out\", no \"cases\"); cases alone are kept"));
 }
 {
  const TArray<FString> W=Words();
  bool bAll=true;for(const FString& Each:W)bAll&=!Each.IsEmpty();
  const FString Lint=S47Dossier::LintWords(W);
  bool bNoNumbers=!WardToast().Contains(TEXT("point"));
  // (1420 is the radio station's name, not a score: left out of the digit check as Words() leaves it out of the lint; TrustLine(0) says it)
  for(const TCHAR Ch:(TrustToast(TEXT("x"))+WardToast()+TrustLine(0)+TrustLine(1)+TrustLine(2)).Replace(TEXT("1420"),TEXT("")))bNoNumbers&=!FChar::IsDigit(Ch);
  Check(bAll&&Lint.IsEmpty()&&bNoNumbers&&Because(ECq::Earl,EOut::Documented,TEXT("X")).StartsWith(TEXT("Because you documented X"))&&RelayLine(TEXT("A man calling 1420"),TEXT("X"),TEXT("y")).StartsWith(TEXT("That man calling 1420 who")),
   TEXT("the words: plain, say what caused it, no number for trust or standing, no word the happenings keep out"));
  if(!Lint.IsEmpty())Lines.Add(TEXT("FAIL FIELD-OUTCOME lint: ")+Lint.Left(300));
 }
 {
  // the switch, on a real session (no world): 0 classifies nothing and queues no case; 1 does both
  IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.field.Outcomes"));
  const int32 Was=Cv?Cv->GetInt():1;
  const auto Run=[](int32& OutClosed,int32& OutCases,FString& OutSave)
  {
   FS47FreeformSession T(nullptr);T.Begin(nullptr);T.TestLiveRules();
   T.FieldSources.Ensure(1,TEXT("landing"),TEXT("wash_north"),812.5,-1440);
   OutClosed=CloseNights(T); // the game's clock is past night 1's morning once a day has gone; on day 1 nothing closes either way
   OutCases=AddCase(T,TEXT("shed"),5,2,TEXT("the feed shed"))?1:0;
   const S47J::FObj Saved=T.FieldSources.Save();OutSave=Saved.IsValid()?S47J::Write(Saved):FString();
   T.Stop();
  };
  int32 OffClosed=0,OffCases=0,OnClosed=0,OnCases=0;FString OffSave,OnSave;
  if(Cv)Cv->Set(0,ECVF_SetByCode);
  Run(OffClosed,OffCases,OffSave);
  if(Cv)Cv->Set(1,ECVF_SetByCode);
  Run(OnClosed,OnCases,OnSave);
  if(Cv)Cv->Set(Was,ECVF_SetByCode);
  Check(Cv&&OffClosed==0&&OffCases==0&&!OffSave.Contains(TEXT("\"cases\""))&&!OffSave.Contains(TEXT("\"out\""))&&OnCases==1&&OnSave.Contains(TEXT("\"cases\"")),
   TEXT("s47.field.Outcomes 0 on a session: no case queued, nothing classified, its save as before; 1 queues the case"));
 }
 {
  // N-26: the town's trust owed survives a save and a load; a load of a save without the key, and a new register, forget it
  FS47FieldSources A;A.Tells.Trust=3;A.Tells.Ward=1;A.Tells.Turn=3;A.Tells.bTrustOwed=true;A.bTellsBound=true;
  const FString Text=S47J::Write(A.Save());
  FS47FieldSources B;B.Begin(S47J::Read(Text));
  const bool bKept=B.Tells.Trust==3&&B.Tells.Ward==1&&B.Tells.Turn==3&&B.Tells.bTrustOwed&&!B.Tells.bWardOwed&&!B.bTellsBound;
  FS47FieldSources Told;Told.Tells.Trust=3;Told.Tells.Turn=3; // told already: nothing owed, nothing written
  FS47FieldSources Old;Old.Ensure(4,TEXT("landing"),TEXT("wash_north"),1,1);
  FS47FieldSources OldBack;OldBack.Begin(S47J::Read(S47J::Write(Old.Save())));
  FS47FieldSources Loaded;Loaded.Tells.Trust=5;Loaded.Tells.bTrustOwed=true;Loaded.Begin(S47J::Obj(S47J::Read(S47J::Write(Old.Save())),TEXT("x")));
  IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.save.TellsOwed"));
  const int32 Was=Cv?Cv->GetInt():1;
  if(Cv)Cv->Set(0,ECVF_SetByCode);
  const bool bOffNone=!A.Save().IsValid();
  if(Cv)Cv->Set(Was,ECVF_SetByCode);
  Check(Cv&&bKept&&!Told.Save().IsValid()&&OldBack.Tells.Trust<0&&Loaded.Tells.Trust<0&&bOffNone,
   TEXT("s47.save.TellsOwed: town trust owed is kept over Continue; an older save, a told one and a new game keep nothing; 0 saves nothing"));
 }
 {
  FRake R;R.Id=TEXT("src.n3.1");R.Area=TEXT("saro");
  const bool bGroups=FString(RakeGroupFor(TEXT("saro")))==TEXT("ext.group")&&FString(RakeGroupFor(TEXT("motel")))==TEXT("ext.group")
   &&FString(RakeGroupFor(TEXT("road")))==TEXT("world.legs.road.area.group")&&FString(RakeGroupFor(TEXT("diner")))==TEXT("world.legs.road.area.group")
   &&RakeGroupFor(TEXT("station01"))==nullptr&&RakeGroupFor(TEXT("roswell"))==nullptr;
  const bool bChange=!RakeAreaChanged(R,TEXT("saro"))&&RakeAreaChanged(R,TEXT("road"));
  const FVector AtSaro=S47OpenLand::FromRoad(TEXT("saro"),60.,240.),AtRoad=S47OpenLand::FromRoad(TEXT("road"),60.,240.);
  double RxS=0,RzS=0,RxR=0,RzR=0;
  const bool bCoords=S47OpenLand::RoadOf(TEXT("saro"),AtSaro.X,AtSaro.Z,RxS,RzS)&&S47OpenLand::RoadOf(TEXT("road"),AtRoad.X,AtRoad.Z,RxR,RzR)
   &&FMath::IsNearlyEqual(RxS,60.,1e-6)&&FMath::IsNearlyEqual(RzS,240.,1e-6)&&FMath::IsNearlyEqual(RxR,60.,1e-6)&&FMath::IsNearlyEqual(RzR,240.,1e-6);
  Check(bGroups&&bChange&&bCoords,TEXT("FRake SARO/motel vs road group selection, area-change re-lay, and road-local round-trip"));
 }
 return bOk;
}
