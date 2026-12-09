#include "S47FarmSite.h"
#include "S47DreadHaunt.h" // DREAD-SETS-20261202 (s47.horror.SetsQuiet)
#include "S47Hive.h"
#include "S47NightShape.h"
#include "S47NightTally.h"
#include "HAL/IConsoleManager.h"
#include "S47Omen.h"
#include "S47Rumble.h"
#include "S47Stress.h"
#include "S47AlienAgenda.h"
#include "S47WeekCurve.h"
#include "S47EconFollow.h"
#include "S47Arroyo.h"
#include "S47AnimalWarn.h"
#include "S47Animals.h"
#include "S47EventScript.h"
#include "S47Noise.h"
#include "S47EventPlaces.h"
#include "S47Rhythm.h"
#include "S47Taken.h"
#include "S47NightRhythm.h"
#include "S47AlienKinds.h"
#include "S47Openings.h"
#include "S47FieldLife.h"
#include "S47TrailCamera.h"
#include "S47Aftermath.h"
#include "S47PaleBody.h"
#include "S47SmallOne.h"
#include "S47AlienProfile.h"
#include "S47Three.h"
#include "CoreGlobals.h"
#include "UObject/GarbageCollection.h"
#include "S47Story.h"
#include "S47FreeformDirector.h"
#include "S47World.h"
#include "S47Sky.h"
#include "S47Sneak.h"
#include "S47WorldLife.h"
#include "S47Glimpses.h"
#include "S47Night.h"
#include "S47Audio.h"
#include "S47WebAudio.h"
#include "S47FarmWorld.h"
#include "S47Freeform.h"
#include "S47Inter.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47Flashlight.h"
#include "S47Drive.h"
#include "S47FieldRadio.h"
#include "S47Predecessor.h"
#include "S47IndoorDread.h"
#include "S47Ambience.h"
#include "S47Flow.h"
#include "S47OpenLand.h"
#include "S47FarmAnchors.h" // ANCHOR-FARM-20261203
#include "S47Gaze.h"
#include "S47PhotoGaze.h" // PHOTO-GAZE-20261203
#include "S47ForcedGlance.h" // FORCED-GLANCE-20261203
#include "S47Visitors.h"
#include "S47IdleLure.h"
#include "S47NightTiers.h"
#include "S47Attention.h"
#include "S47Truck.h"
#include "S47EngineSound.h"
#include "S47WeekCase.h"
#include "S47Happenings.h"
#include "S47Script.h"
#include "S47NightTiers.h"
#include "S47Weather.h"
#include "S47Noise.h"
#include "S47FieldChaseTest.h"
#include "S47Observe.h"
#include "S47AlienSense.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "S47PlasterCast.h"
#include "S47WeekCasePost.h"
#include "S47Herd.h" // GROUND-SEEN-20261203 (the herd standing at the marks)
#include "S47TownLayer.h"
#include "S47FxPass.h" // GROUND-FX-20261203 (the dust settling, week 4's ember)
#include "S47Seen.h"
#include "Components/DecalComponent.h"
#include "Engine/Texture2D.h"
#include "Math/RandomStream.h"
#include "Materials/Material.h"
#include "NiagaraComponent.h"
#include "S47Atmos.h"
#include "S47DreadBlink.h"

namespace
{
 TAutoConsoleVariable<float> CvFarmHaze(TEXT("s47.look.FarmHaze"),1.f,TEXT("FOG-MORE5: the farm's low night haze, times its designed height density (.2) and s47.fog.PocketMask.Gain while s47.fog.PocketMask is 1. 0: none."));
 // In the pasture, road-local so it rests on the same ground the player walks on.
 constexpr double CentreX=60,CentreZ=240;
 constexpr int32 MarkCount=9;
 FVector Size(double X,double Y,double Z){const FVector V=S47Three::DirToUE(FVector(X,Y,Z));return FVector(FMath::Abs(V.X),FMath::Abs(V.Y),FMath::Abs(V.Z));}
 FVector FarmCentre(){return S47FarmWorld::RoadToArea(TEXT("saro"),FVector(CentreX,S47FarmWorld::FloorRoad(CentreX,CentreZ),CentreZ));}
}

// GROUND-FX-20261203 (s47.hive.GroundFx; S47HiveMark.h): the marks' decals' maps and the dust's puffs
namespace S47GroundFxLocal
{
 // A map made here, N x N, its texels as FColor (B8G8R8A8); clamped at its edges, colour (sRGB) or data (linear)
 UTexture2D* MakeMap(int32 N,const TArray<FColor>& Px,bool bSrgb)
 {
  if(N<=0||Px.Num()<N*N)return nullptr;
  UTexture2D* T=UTexture2D::CreateTransient(N,N,PF_B8G8R8A8);
  if(!T||!T->GetPlatformData()||T->GetPlatformData()->Mips.Num()==0)return nullptr;
  T->SRGB=bSrgb;T->AddressX=TA_Clamp;T->AddressY=TA_Clamp;T->Filter=TF_Bilinear;
  void* Data=T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
  FMemory::Memcpy(Data,Px.GetData(),N*N*sizeof(FColor));
  T->GetPlatformData()->Mips[0].BulkData.Unlock();
  T->UpdateResource();
  return T;
 }
 UTexture2D* Plain(const FColor& C,bool bSrgb){TArray<FColor> Px;Px.Init(C,16);return MakeMap(4,Px,bSrgb);}
 // the dust's own speckle: AO .82-1 in blotches, roughness .97
 UTexture2D* DustOrh()
 {
  constexpr int32 N=32;TArray<FColor> Px;Px.SetNumUninitialized(N*N);
  FRandomStream R(20261203);
  for(FColor& C:Px)C=FColor(uint8(FMath::RoundToInt(255.f*R.FRandRange(.82f,1.f))),247,0,255);
  return MakeMap(N,Px,false);
 }
 // The dust settling on the marks: a few slow puffs low over each in turn, lighter than the ground (lit by the lamp), faint but seen
 // (GROUND-FX2: d247's .12 alpha, 16 cm puffs of the ground's own colour did not show in a still)
 S47FxPass::FSmoke Settle(S47FxPass::ETier T,const S47HiveMark::FGroundFx& Gf)
 {
  S47FxPass::FSmoke S;
  S.Rate=T==S47FxPass::ETier::Low?6.f:T==S47FxPass::ETier::Medium?9.f:12.f;
  S.Velocity=FVector(0,0,-2);S.Rise=12;S.Spread=45;S.Size=22;S.Grow=90;S.Life=3.f;
  S.Color=FLinearColor(Gf.Dust.R,Gf.Dust.G,Gf.Dust.B,Gf.DustAlpha);
  return S;
 }
 uint32 KeyOf(std::initializer_list<double> Vs){uint32 H=0x47u;for(const double V:Vs)H=HashCombine(H,GetTypeHash(int64(FMath::RoundToDouble(V*1000.))));return H|1u;}
}

// The full tier of the first weeks (S47NightTiers) until six: a session's own night (FS47FreeformSession::TheirHoursNow) creeps in the fourth.
// DARK-OUT-20261117: the two-argument form asks the full tier of the clock's own night where the player is (the county's out there).
bool FS47FarmSite::TheirHours(double Clock){return TheirHours(Clock,false);}
bool FS47FarmSite::TheirHours(double Clock,bool bAwayOutdoors)
{
 // (the clock's own night, so that the weeks' edges hold: out there 23:00 in the second week, at SARO 01:00 in the fourth)
 const double Hour=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;
 return S47NightTiers::AllowsAt(ES47Allowed::Full,Hour,FS47FreeformSession::NightOf(Clock),bAwayOutdoors)&&(Hour<FS47NightRhythm::EndHour||Hour>=12.);
}

double FS47FarmSite::VisitDeadline(double StartClock)
{
 constexpr double Day=86400,Dawn=FS47NightRhythm::EndHour*3600;
 const double Start=FMath::Max(0.,StartClock),Days=FMath::FloorToDouble(Start/Day);
 const double NextDawn=Start-Days*Day<Dawn?Days*Day+Dawn:(Days+1)*Day+Dawn;
 return FMath::Min(NextDawn,Start+MaxVisitHours*3600);
}

FString FS47FarmSite::FindingId() const
{
 if(Place==TEXT("field"))return FString::Printf(TEXT("field_night%d"),M&&M->Freeform?M->Freeform->Day():0);
 return Place==TEXT("farm")?FString(TEXT("farm_trace")):TEXT("lights_trace_")+Place;
}
bool FS47FarmSite::OutOnFoot(const FString& Area,double FromStation,bool bDriving,bool bRoof)
{
 if(bDriving||bRoof)return false;
 return Area==TEXT("road")||Area==TEXT("diner")||(Area==TEXT("saro")&&FromStation>=220); // As RecordEvidence tells the station's ground from the rest.
}
float FS47FarmSite::FieldChanceFor(int32 Night,int32 Misses,bool bLit)
{
 if(Night<2)return 0.f;
 return FMath::Min(.9f,FS47NightRhythm::FieldChance(Night)+FieldMissBonus*float(FMath::Max(0,Misses))+(bLit?.25f:0.f));
}
void FS47FarmSite::StepFieldDraw(double Dt)
{
 auto& F=*M->Freeform;
 if(!F.RulesLive()||bField||(Visit>=1&&Visit<=3)||!M->Player||!M->Web||!M->World||!F.Taken)return;
 const double Clock=F.Clock();const int32 Night=FS47FreeformSession::NightOf(Clock);
 // DARK-OUT-20261117: out past the fence their hours are the county's (earlier each week; OutOnFoot below holds the place).
 if(FieldNight==Night||Night<2||!F.TheirHoursNow(Clock,F.AwayOutdoorsNow())||Clock<CalmUntil){FieldDwell=0;return;}
 const auto G=M->Night?M->Night->Glimpses:TSharedPtr<FS47Glimpses>();
 const FVector2D Foot(M->Player->Pos.X,M->Player->Pos.Z);
 const bool bAtMarks=Armed()&&Here()&&FVector2D(Foot.X-Middle.X,Foot.Y-Middle.Z).Size()<140; // Those marks have their own visit.
 const bool bQuiet=G&&F.Director&&F.Director->ActiveEvent().IsEmpty()&&G->Individuals().IsEmpty()&&!F.Taken->Busy()&&!(F.IndoorDread&&F.IndoorDread->DoorActive())&&!FS47WeekCase::WeekCaseNightHolds(M);
 if(bAtMarks||!bQuiet||M->ModalOpen()||!OutOnFoot(M->Web->Area(),Foot.Size(),M->World->bDriving,F.Taken->Indoors())){FieldDwell=0;return;}
 // NIGHT-20261110: not on the big night's own night, and not ahead of the landing tonight's slip is out for: the night's one pointing-out
 // comes first (the visit held the slot from 02:14 to morning and the big night and the pointed landing never came, play n14).
 if(F.Happenings)
 {
  FString LeadEvent,LeadTitle;double LeadX=0,LeadZ=0;bool bLeadAhead=false;
  const bool bBig=F.Happenings->BigOwns(Night);
  if(bBig||(F.Happenings->OutTonight(Night,LeadEvent,LeadTitle,LeadX,LeadZ,bLeadAhead)&&bLeadAhead&&LeadEvent==TEXT("landing")))
  {
   if(FieldHeldNight!=Night){FieldHeldNight=Night;UE_LOG(LogTemp,Display,TEXT("S47: field visit: waits tonight, night %d (%s)"),Night,bBig?TEXT("the big night's own"):TEXT("the landing a slip may point at comes first"));}
   FieldDwell=0;return;
  }
 }
 // Active seconds, as their hours are: F10's natural night at x30 runs the hours by in forty real seconds, and a real-time minute
 // of standing out there never came (krit9field: nine nights in the open, no draw at all).
 FieldDwell+=Dt*(F.Director?F.Director->TestPaceNow():1.);if(FieldDwell<FieldDwellSeconds)return;
 // Before the draw: a night's one is not spent on a moment the rules would not let it come.
 ForcedFor(Night);
 if(M->Rhythm&&!M->Rhythm->Allow(TEXT("field_visit"),NAME_None,bFieldForced))return;
 // One draw a night, the game's own: going indoors and out again does not throw it twice.
 const int32 WasFieldNight=FieldNight;FieldNight=Night;FieldDwell=0;
 const float Roll=FieldRoll>=0?FieldRoll:FS47NightRhythm::Roll(F.Seed(),Night,0x4649454cu);FieldRoll=-1;bFieldForced=false;
 const bool bLit=S47EconFollow::RoofLitTonight(F,Night); // (ECON-FOLLOW-20261122: the roof spotlight, or the work lights, lit in the dark)
 const float Chance=S47AlienAgenda::CrewAway(Night)?0.f:FieldChanceFor(Night,FieldMisses,bLit); // (ALIEN-AGENDA-20261124: none once the crew has gone)
 // LOOP-R13A (11): week one's owed danger reaches the player out on foot too, at its county hour, through this same visit.
 const bool bOwedTonight=M->Rhythm&&M->Rhythm->SlotAtLeast(F.Seed(),Night)>0&&F.Happenings;
 const int32 Owed=!bOwedTonight?0:OwedField(FS47Happenings::NightHour(Clock),F.Happenings->SlotOutTonight(Night),true,
  F.Director&&(F.Director->SlotNight==Night||F.Director->DangerTonight()>0),F.AwayOutdoorsNow(),FS47WeekCase::HoldsFarm(M)||FS47WeekCasePost::HoldsPlace(M));
 if(Roll>=Chance&&Owed==1)
 {
  FieldNight=WasFieldNight;FieldRoll=Roll; // not spent: the same roll when the hour has come
  if(OwedWaitNight!=Night){OwedWaitNight=Night;UE_LOG(LogTemp,Display,TEXT("S47: field visit: the owed danger waits for its hour out here, %s, night %d"),*FString::Printf(TEXT("%.2f h"),FMath::Fmod(F.Happenings->SlotOutTonight(Night),24.)),Night);}
  return;
 }
 M->RequestAutosave();
 if(Roll>=Chance&&Owed==2){UE_LOG(LogTemp,Display,TEXT("S47: field visit: the week's owed danger comes out here at its hour, night %d (roll %.2f of %.2f)"),Night,Roll,Chance);}
 else if(Roll>=Chance){++FieldMisses;UE_LOG(LogTemp,Display,TEXT("S47: field visit: nothing comes tonight, night %d (roll %.2f of %.2f, %d out since the last)"),Night,Roll,Chance,FieldMisses);return;}
 FieldMisses=0;
 if(M->Rhythm)M->Rhythm->Began(TEXT("field_visit"));
 if(OwedTakesSlot(Owed)&&F.Director)F.Director->SlotNight=Night; // LOOP-R13A (11): the owed slot is this (forced or by its own dice), SARO's cannot come too
 Home={Place,Title,AreaId,Middle,Visit};bField=true;
 const FString Area=M->Web->Area();
 Place=TEXT("field");AreaId=Area;Middle=FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 Title=Area==TEXT("saro")?TEXT("the open ground past the SARO fence"):Area==TEXT("diner")?TEXT("the edge of Caliche"):TEXT("the shoulder of the county road");
 // Wherever the player has walked out to: named for the nearest place on the list, which has had something tonight.
 if(F.EventPlaces)
 {
  const FS47EventPlace* Near=F.EventPlaces->Nearest(500);
  if(Near){Title=FString::Printf(TEXT("the open ground near %s"),*Near->Title);F.EventPlaces->Used(Near->Id,TEXT("field_visit"));}
  FS47EventPlaces::LogPick(TEXT("field_visit"),Near,TEXT("where the player is on foot"));
 }
 Visit=1;VisitUntil=0;VisitAge=VisitDwell=0;bVisitSeen=false;bVisitTaken=false;
 VisitWho=PickWho(GroundKind(),FMath::Fmod(Clock,86400.)/3600.,FMath::FRand());
 // D48-20261110 (D46-17): leaned toward the night's own kind (S47AlienKinds), as the take on the receiver sounded it.
 VisitWho=S47AlienKinds::LeanVisit(VisitWho,S47AlienKinds::NightLean(F.Seed(),Night),FMath::Fmod(Clock,86400.)/3600.,FS47NightRhythm::Roll(F.Seed(),Night,0x4c45414eu),S47AlienKinds::LeanShareOn(Night)); // SCEN-ARROYO-20261121: firmer in the shuffled weeks
 UE_LOG(LogTemp,Display,TEXT("S47: field visit begins from the night's own draw, kind %d at %s, night %d"),VisitWho,*Title,Night);
}
void FS47FarmSite::RestoreHome()
{
 if(!bField)return;
 bField=false;Place=Home.Place;Title=Home.Title;AreaId=Home.Area;Middle=Home.Middle;Visit=ClearAt>0?Home.Visit:4;VisitDwell=0;
}
// DARK-OUT-20261117: their hours where the player is (out at the marks, the county's).
bool FS47FarmSite::Hours(double Clock) const{return M&&M->Freeform?M->Freeform->TheirHoursNow(Clock,M->Freeform->AwayOutdoorsNow()):TheirHours(Clock);}
FString FS47FarmSite::SecondCallLine(int32 Index,const FString& About)
{
 // Written as dispatch would pass them on: nobody at the other end knows anything.
 switch(FMath::Clamp(Index,0,SecondCallLines-1))
 {
  case 0:return FString::Printf(TEXT("A second call about %s. The caller says the lights have not gone, and won't go out to look."),*About);
  case 1:return FString::Printf(TEXT("Another call about %s. Same man. He says they are lower now."),*About);
  case 2:return FString::Printf(TEXT("Somebody else called about %s. She wants to know who is working out there at this hour."),*About);
  default:return FString::Printf(TEXT("A call about %s. Could be nothing. The man had been drinking and said so."),*About);
 }
}
void FS47FarmSite::StepEmptyTip()
{
 // A calm night, no marks anywhere, and somebody rings anyway. Drive out and there is nothing there.
 auto& F=*M->Freeform;
 const double Clock=F.Clock();const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(EmptyTipNight==Night||!F.RulesLive()||!F.QuietNight(Night)||!F.NightStarted(Clock))return;
 EmptyTipNight=Night;
 if(FS47NightRhythm::Roll(F.Seed(),Night,0x54495053u)>=.4f)return;
 // About somewhere on the list, by the game's seed and the night: the farm no likelier than a wash out on the land.
 FS47PlaceNeed Need;Need.Kind=TEXT("empty_tip");Need.Any=ES47PlaceTrait::Open|ES47PlaceTrait::Town|ES47PlaceTrait::Farm|ES47PlaceTrait::Lot;Need.MinM=150;Need.FarShare=.5f;
 const FS47PlacePick Pick=F.EventPlaces?F.EventPlaces->Pick(Need):FS47PlacePick();
 const FString About=Pick.IsSet()?F.EventPlaces->TitleOf(Pick.Id):FString(TEXT("the Alderete place"));
 const FString Tip=SecondCallLine(int32(FS47NightRhythm::Roll(F.Seed(),Night,0x4c494e45u)*SecondCallLines)%SecondCallLines,About);
 // DALEHINT-20261117: once Dale has passed it on, called from there he has a word for it
 FS47FieldRadio::Report(M,Tip,FS47Predecessor::WillAsk(M,Pick.IsSet()?FS47Predecessor::AskAt(M,TEXT("empty"),Pick.Id):FS47Predecessor::FDaleAsk())); // CB-WALKIE-20261108: the CB at hand, else Dale passes it on over the walkie
 FS47EventPlaces::LogPick(TEXT("empty_tip"),F.EventPlaces&&Pick.IsSet()?F.EventPlaces->Find(Pick.Id):nullptr,TEXT("a call on a calm night: nothing there"));
 M->RequestAutosave();
}
int32 FS47FarmSite::PickWho(const FString& InPlace,double Hour,float Roll)
{
 const bool bFarm=InPlace==TEXT("farm"),bOpen=InPlace==TEXT("field");
 const float Crab=bOpen?.45f:bFarm?.30f:.12f,Tall=Hour>=3?(bOpen?.25f:bFarm?.20f:.15f):0.f;
 return Roll<Crab?1:Roll<Crab+Tall?2:0;
}

bool FS47FarmSite::Raked() const
{
 const FS47FreeformSession* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 return F&&Armed()&&!bField&&F->Visitors&&F->EventPlaces&&F->Visitors->Cleared(Place,F->EventPlaces->LastNight(Place));
}
const FS47EventPlace* FS47FarmSite::PlaceOnList() const
{
 return M&&M->Freeform&&M->Freeform->EventPlaces?M->Freeform->EventPlaces->Find(Place):nullptr;
}
bool FS47FarmSite::OpenGround() const
{
 if(Place==TEXT("field"))return true;
 const FS47EventPlace* P=PlaceOnList();
 return P&&P->Has(ES47PlaceTrait::Open)&&!P->HasAny(ES47PlaceTrait::Town);
}
FString FS47FarmSite::GroundKind() const
{
 // What the ground is, not which place: far open land is where the crab comes, stock ground next, town least.
 if(Place==TEXT("field"))return TEXT("field");
 const FS47EventPlace* P=PlaceOnList();
 if(!P)return Place;
 if(P->Has(ES47PlaceTrait::Open)&&P->Has(ES47PlaceTrait::Far)&&!P->HasAny(ES47PlaceTrait::Farm|ES47PlaceTrait::Town))return TEXT("field");
 if(P->HasAny(ES47PlaceTrait::Farm)||(P->Has(ES47PlaceTrait::Open)&&!P->HasAny(ES47PlaceTrait::Town)))return TEXT("farm");
 return TEXT("town");
}
bool FS47FarmSite::Here() const{return M&&M->Web&&(M->Web->Area()==AreaId||(AreaId==TEXT("road")&&M->Web->Area()==TEXT("diner"))||(AreaId==TEXT("diner")&&M->Web->Area()==TEXT("road")));}

double FS47FarmSite::GroundAt(double X,double Y,double Z) const
{
 FHitResult Hit;FCollisionQueryParams Query(TEXT("S47FarmSiteGround"),true);
 if(M&&M->Web&&M->Web->GetWorld()&&M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(FVector(X,Y+30,Z)),S47Three::ToUE(FVector(X,Y-30,Z)),ECC_Visibility,Query))return S47Three::ToThree(Hit.ImpactPoint).Y;
 return Y;
}

bool FS47FarmSite::Build()
{
 if(bBuilt)return true;
 if(!M||!IsValid(M->Web))return false;
 const int32 Saro=M->Web->Handle(TEXT("ext.group")),Road=M->Web->Handle(TEXT("world.legs.road.area.group"));if(Saro<0||Road<0)return false;
 auto* Disc=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));if(!Disc||!Base)return false;
 auto Piece=[&](const FString& Name)
 {
  auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web);Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.035,.028,.02));Mat->SetScalarParameterValue(TEXT("Roughness"),.95);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);
  auto* C=NewObject<UStaticMeshComponent>(M->Web,*Name);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());C->SetStaticMesh(Disc);C->SetMaterial(0,Mat);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->RegisterComponent();
  return C;
 };
 for(int32 I=0;I<MarkCount;++I)Marks.Add(Piece(FString::Printf(TEXT("S47FarmMark%d"),I)));
 // GROUND-SEEN-20261203 (s47.hive.GroundReads): each of the first four's core and rim (the same plain disc) and its dust, a see-through
 // disc; hidden until a Hive mark is laid with the switch on (Layout)
 {
  auto* TransBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Trans.M_Web_Lit_Trans"));
  for(int32 I=0;I<4;++I)
  {
   UStaticMeshComponent* Gc=Piece(FString::Printf(TEXT("S47FarmMarkCore%d"),I));UStaticMeshComponent* Gr=Piece(FString::Printf(TEXT("S47FarmMarkRim%d"),I));
   Gc->SetVisibility(false);Gc->SetHiddenInGame(true);Gr->SetVisibility(false);Gr->SetHiddenInGame(true);
   GrCore.Add(Gc);GrRim.Add(Gr);
   UStaticMeshComponent* Gh=nullptr;
   if(TransBase)
   {
    auto* HMat=UMaterialInstanceDynamic::Create(TransBase,M->Web);HMat->SetScalarParameterValue(TEXT("NativeLighting"),1);HMat->SetScalarParameterValue(TEXT("Roughness"),1.f);
    Gh=NewObject<UStaticMeshComponent>(M->Web,*FString::Printf(TEXT("S47FarmMarkDust%d"),I));Gh->SetMobility(EComponentMobility::Movable);Gh->SetupAttachment(M->Web->GetRootComponent());Gh->SetStaticMesh(Disc);Gh->SetMaterial(0,HMat);
    Gh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Gh->SetCastShadow(false);Gh->RegisterComponent();Gh->SetVisibility(false);Gh->SetHiddenInGame(true);
   }
   GrHalo.Add(Gh);
  }
 }
 // GROUND-FX-20261203 (s47.hive.GroundFx): the first four's decals, the imprint and its dust (or char), hidden until a Hive mark is laid
 // with the switch on (Layout); made only when the FAB pack's decal material is in this build (else GroundReads' pieces stay)
 if(S47HiveMark::GroundFxHas(S47HiveMark::GroundFxDecal))
 {
  auto* FxBase=LoadObject<UMaterialInterface>(nullptr,S47HiveMark::GroundFxDecal,nullptr,LOAD_NoWarn|LOAD_Quiet);
  const UMaterial* FxRoot=FxBase?FxBase->GetMaterial():nullptr;
  UTexture2D* FxW1=S47GroundFxLocal::Plain(FColor::White,true);UTexture2D* FxF1=S47GroundFxLocal::Plain(FColor(128,128,255,255),false);UTexture2D* FxO1=S47GroundFxLocal::DustOrh();
  if(FxRoot&&FxRoot->MaterialDomain==MD_DeferredDecal&&FxW1&&FxF1&&FxO1)
  {
   Gfx.FxDecalMat.Reset(FxBase);Gfx.FxWhite.Reset(FxW1);Gfx.FxFlat.Reset(FxF1);Gfx.FxDustOrh.Reset(FxO1);
   Gfx.bFxChar=S47HiveMark::GroundFxHas(S47HiveMark::GroundFxCharColor)&&S47HiveMark::GroundFxHas(S47HiveMark::GroundFxCharNormal)&&S47HiveMark::GroundFxHas(S47HiveMark::GroundFxCharOrh);
   // GROUND-FX2-20261203: the imprint's and the dust's colour a FAB soil scan (the gravel road's fine dirt), its normal and ORH the dust's
   if(S47HiveMark::GroundFxHas(S47HiveMark::GroundFxSoilColor)&&S47HiveMark::GroundFxHas(S47HiveMark::GroundFxSoilNormal)&&S47HiveMark::GroundFxHas(S47HiveMark::GroundFxSoilOrh))
   {
    UTexture* Sc=LoadObject<UTexture>(nullptr,S47HiveMark::GroundFxSoilColor,nullptr,LOAD_NoWarn|LOAD_Quiet);
    UTexture* Sn=LoadObject<UTexture>(nullptr,S47HiveMark::GroundFxSoilNormal,nullptr,LOAD_NoWarn|LOAD_Quiet);
    UTexture* So=LoadObject<UTexture>(nullptr,S47HiveMark::GroundFxSoilOrh,nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(Sc&&Sn&&So){Gfx.FxSoilColor.Reset(Sc);Gfx.FxSoilNormal.Reset(Sn);Gfx.FxSoilOrh.Reset(So);}
   }
   UTexture* FxSoilC=Gfx.Soil()?Cast<UTexture>(Gfx.FxSoilColor.Get()):nullptr;
   const auto FxDecal=[&](const FString& Name,int32 Sort,UMaterialInstanceDynamic*& OutMid)
   {
    OutMid=UMaterialInstanceDynamic::Create(FxBase,M->Web);
    OutMid->SetTextureParameterValue(TEXT("BaseColor"),FxSoilC?FxSoilC:static_cast<UTexture*>(FxW1));OutMid->SetTextureParameterValue(TEXT("Normal"),FxF1);OutMid->SetTextureParameterValue(TEXT("ORH"),FxO1);
    OutMid->SetScalarParameterValue(TEXT("AOStrength"),1.f);OutMid->SetScalarParameterValue(TEXT("RoughnessScale"),1.f);OutMid->SetScalarParameterValue(TEXT("RoughnessAdd"),0.f);
    if(FxSoilC)OutMid->SetForceMipLevelsToBeResident(true,true,-1.f); // (a scan's low mips read paler, S47Fab1123's lots)
    auto* D=NewObject<UDecalComponent>(M->Web,*Name);
    D->SetDecalMaterial(OutMid);D->SortOrder=Sort;D->SetFadeScreenSize(.004f);D->SetCanEverAffectNavigation(false);
    D->SetupAttachment(M->Web->GetRootComponent());D->RegisterComponent();D->SetVisibility(false);D->SetHiddenInGame(true);
    return D;
   };
   for(int32 I=0;I<4;++I)
   {
    UMaterialInstanceDynamic* Pm=nullptr;UMaterialInstanceDynamic* Hm=nullptr;
    // (over every decal of the farm's own ground: its patches -20, its road, ruts and yard 0 and up, S47FarmWorld's 63; GROUND-FX2)
    UDecalComponent* Hd=FxDecal(FString::Printf(TEXT("S47FarmMarkFxDust%d"),I),S47HiveMark::GroundFxSortDust,Hm);
    UDecalComponent* Pd=FxDecal(FString::Printf(TEXT("S47FarmMarkFxPrint%d"),I),S47HiveMark::GroundFxSortDust+1,Pm);
    if(Hm&&Gfx.Soil()){Hm->SetTextureParameterValue(TEXT("Normal"),Cast<UTexture>(Gfx.FxSoilNormal.Get()));Hm->SetTextureParameterValue(TEXT("ORH"),Cast<UTexture>(Gfx.FxSoilOrh.Get()));}
    Gfx.AddMark(Pd,Pm,Hd,Hm);
   }
   UE_LOG(LogTemp,Display,TEXT("S47: farm site: the Hive's ground marks as decals (%s; the soil %s; week 4's char %s)"),S47HiveMark::GroundFxDecal,
    Gfx.Soil()?TEXT("of the gravel road's dirt scan"):TEXT("plain"),Gfx.bFxChar?TEXT("of the cracked mud scan"):TEXT("plain"));
  }
  else UE_LOG(LogTemp,Warning,TEXT("S47: farm site: %s is not a usable deferred decal here: the ground's marks keep GroundReads' pieces"),S47HiveMark::GroundFxDecal);
 }
 // HIVE-NEXT-20261203 (s47.hive.EarTag): the missing Hereford's ear tag, a small yellow plastic tab (the engine's plain cube, tinted)
 if(auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")))
 {
  // dull, matte, weathered plastic: lit only by what lights the ground (no glow of its own)
  auto* TagMat=UMaterialInstanceDynamic::Create(Base,M->Web);TagMat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.36,.27,.045));TagMat->SetScalarParameterValue(TEXT("Roughness"),.9);TagMat->SetScalarParameterValue(TEXT("NativeLighting"),1);
  TagMat->SetScalarParameterValue(TEXT("Emissive"),0.f);TagMat->SetScalarParameterValue(TEXT("Metallic"),0.f);
  auto* T=NewObject<UStaticMeshComponent>(M->Web,TEXT("S47FarmEarTag"));T->SetMobility(EComponentMobility::Movable);T->SetupAttachment(M->Web->GetRootComponent());T->SetStaticMesh(Cube);T->SetMaterial(0,TagMat);
  T->SetCollisionEnabled(ECollisionEnabled::NoCollision);T->SetCastShadow(false);T->SetReceivesDecals(false);T->RegisterComponent();T->SetVisibility(false);T->SetHiddenInGame(true); // (GROUND-FX-20261203: the mark's decal does not paint it)
  EarTag=T;
 }
 // One aim target per exterior root, as the parcel has: the player's ray finds whichever area is shown.
 auto Target=[&](const TCHAR* Name,int32 Parent,FS47Obj& Out)
 {
  auto* C=Piece(Name);C->SetReceivesDecals(false); /* (GROUND-FX-20261203: the marks' decals reach it on a street front) */C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
  Out=M->Web->ObjAt(M->Web->AdoptNode(C,Parent,Name));Spots.Add(C);
 };
 Target(TEXT("ff:farmsite"),Saro,SpotSaro);Target(TEXT("ff:farmsite:road"),Road,SpotRoad);
 auto* Fog=NewObject<ULocalFogVolumeComponent>(M->Web,TEXT("S47FarmHaze"));Fog->SetupAttachment(M->Web->GetRootComponent());Fog->RegisterComponent();
 Fog->SetWorldScale3D(FVector(12,12,1)); // Unit radius is 5 m: low, sixty metres across.
 Fog->SetRadialFogExtinction(S47Atmos::PocketRadialMask(.06f,TEXT("farm haze")));Fog->SetHeightFogExtinction(.2f*(S47Atmos::PocketMaskOn()?S47Atmos::PocketMaskGain()*float(FMath::Max(0.,CvFarmHaze.GetValueOnGameThread())):1.f)); // (FOG-MORE5 s47.fog.PocketMask: .06 * .2 of the two coverages drew about a percent; the radial mode is now an even mask, the height fog's .2 sets it)
 Fog->SetHeightFogFalloff(400.f);Fog->SetFogAlbedo(FLinearColor(.5f,.55f,.62f));Fog->SetFogEmissive(FLinearColor(.012f,.014f,.018f)); // Readable at night without any lamp on it.
 Haze=Fog;
 bBuilt=true;return true;
}

void FS47FarmSite::Layout()
{
 if(!bBuilt)return;
 // Wide on open ground, as in a pasture; tighter where the open ground is a street front.
 const bool bWide=OpenGround();const double Ring=bWide?4.5:2.4,K=bWide?1.:.6;
 const bool bHiveMk=CurMk.bShow&&S47HiveMark::WorldOn();
 // GROUND-SEEN-20261203 (s47.hive.GroundReads): the Hive's four as pressed imprints in the mark's own straight line, its middle on the
 // ring's chord over the first four places, the fourth toward the ring's middle; the whole ring turned (in its own steps) clear of
 // the herd standing here. 0, or not the Hive's mark: Gl is the old disc and nothing moves.
 const S47HiveMark::FGroundLook Gl=S47HiveMark::GroundLook(bHiveMk&&S47HiveMark::GroundReadsOn(),CurMk.Stage);
 const bool bGrLine=Gl.bReads&&Gl.StepM>0.;
 // GROUND-FX-20261203 (s47.hive.GroundFx): the four as decals when the switch is on and they were made; else GroundReads' pieces
 const bool bFxPath=S47HiveMark::GroundPath(S47HiveMark::GroundReadsOn(),S47HiveMark::GroundFxOn(),Gl.bReads,Gfx.FxDecalMat.IsValid()&&Gfx.Whole())==S47HiveMark::EGroundPath::Fx;
 const double GrK=bWide?1.:.75,GrStep=Gl.StepM*GrK,GrMidR=.55*Ring,GrA0=2*PI*1.5/MarkCount;
 const bool bGrOwn=CurMk.bOnPlayer&&bCurOwn&&FVector2D(CurOwn.X-Middle.X,CurOwn.Z-Middle.Z).Size()<60.; // (week 4: the fourth at the truck or the player)
 const auto GrAt=[&](int32 I,double Turn,FVector2D& Out,bool& bGap)
 {
  FVector2D Lp;
  if(!S47HiveMark::GroundLine(CurMk.Stage,I,Lp,bGap))return false;
  const double Ac=GrA0+Turn;const FVector2D Rh(FMath::Cos(Ac),FMath::Sin(Ac)),Tg(-FMath::Sin(Ac),FMath::Cos(Ac));
  Out=Rh*GrMidR+Tg*(Lp.X*GrStep)+Rh*(Lp.Y*GrStep);
  return true;
 };
 // the turn is chosen once for the night's marks at this place and kept (a later arming, a Continue: the marks the player saw stay put)
 const int32 GrNight=SiteNight();
 const bool bGrKept=bGrLine&&GrTurnK>=0&&GrTurnNight==GrNight&&FVector2D(GrTurnAt.X-Middle.X,GrTurnAt.Z-Middle.Z).Size()<1.;
 if(bGrLine&&!bGrKept)
 {
  TArray<FVector2D> GrMarks,GrRest,GrCows;
  for(int32 I=0;I<4;++I){FVector2D O;bool bGap=false;if(GrAt(I,0.,O,bGap)&&!bGap&&!(I==3&&bGrOwn))GrMarks.Add(O);}
  for(int32 I=4;I<MarkCount;++I){const double Ar=2*PI*I/MarkCount;GrRest.Add(FVector2D(FMath::Cos(Ar),FMath::Sin(Ar))*Ring);}
  // the herd of this ground: the diner's is the road's (as the pasture maps it)
  const FString GrHerdArea=AreaId==TEXT("diner")?FString(TEXT("road")):AreaId;
  if(M&&M->TownLayer)for(const auto& H:M->TownLayer->Herds)if(H&&H->Area==GrHerdArea)for(int32 Cw=0;Cw<H->Count();++Cw)
  {
   FVector At;if(H->CowAt(Cw,At))GrCows.Add(FVector2D(At.X-Middle.X,At.Z-Middle.Z));
  }
  GrTurnK=S47HiveMark::GroundTurn(GrMarks,GrRest,GrCows,MarkCount,S47HiveMark::GroundCowClearM);GrTurnNight=GrNight;GrTurnAt=Middle;
 }
 const double GrTurn=bGrLine&&GrTurnK>0?2*PI*GrTurnK/MarkCount:0.;
 for(int32 I=0;I<Marks.Num();++I)if(auto* C=Marks[I].Get())
 {
  // HIVE-MARK2-20261203 (2.4 G): the first four as the Hive's mark; week 4 the fourth at the truck or the player when near
  double HmSteps=I,HmRadK=1.;bool bHmGap=false;
  const bool bHmShaped=bHiveMk&&S47HiveMark::GroundSlot(CurMk.Stage,I,MarkCount,HmSteps,HmRadK,bHmGap);
  double A=2*PI*HmSteps/MarkCount+GrTurn;
  double X=Middle.X+FMath::Cos(A)*Ring*HmRadK,Z=Middle.Z+FMath::Sin(A)*Ring*HmRadK;
  FVector2D GrO;bool bGrGap=false;
  const bool bGrShaped=bGrLine&&bHmShaped&&GrAt(I,GrTurn,GrO,bGrGap);
  if(bGrShaped){X=Middle.X+GrO.X;Z=Middle.Z+GrO.Y;A=GrA0+GrTurn;bHmGap=bGrGap;}
  if(bHmShaped&&I==3&&bGrOwn){X=CurOwn.X;Z=CurOwn.Z;}
  const double Gy=GroundAt(X,Middle.Y,Z);
  C->SetWorldLocation(S47Three::ToUE(FVector(X,Gy+.015,Z)));C->SetWorldRotation(FRotator(0,-FMath::RadiansToDegrees(A),0));
  if(bGrShaped)C->SetWorldScale3D(bHmGap?FVector(.001):Size(Gl.W*GrK,.02,Gl.D*GrK));
  else C->SetWorldScale3D(bHmGap?FVector(.001):Size(1.5*K,.02,.8*K)); // (the gap: the fourth's place with nothing in it)
  if(I<4)
  {
   // GROUND-SEEN-20261203: the wall matte (roughness 1; M_Web_Lit_Opaque/Trans have no Specular parameter) and dark when it reads; put back to the old disc's material when it no longer does
   UMaterialInstanceDynamic* GrWall=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0));
   if(GrWall&&bGrShaped){GrWall->SetVectorParameterValue(TEXT("Color"),Gl.Wall);GrWall->SetScalarParameterValue(TEXT("Roughness"),Gl.WallRough);bGrPainted[I]=true;}
   else if(GrWall&&bGrPainted[I]){GrWall->ClearParameterValues();GrWall->SetVectorParameterValue(TEXT("Color"),FLinearColor(.035,.028,.02));GrWall->SetScalarParameterValue(TEXT("Roughness"),.95);GrWall->SetScalarParameterValue(TEXT("NativeLighting"),1);bGrPainted[I]=false;}
   // the core a little above the wall, the rim a little below it (showing round it), the dust lowest and widest
   bGrUsed[I]=bGrShaped&&!bHmGap;
   Gfx.bFxUsed[I]=bGrUsed[I]&&bFxPath;
   // GROUND-FX-20261203: drawn as decals: the wall's cylinder hidden (it stays laid: the noticing and the tag go by it)
   if(bShown){const bool bWallOn=!Gfx.bFxUsed[I];C->SetVisibility(bWallOn);C->SetHiddenInGame(!bWallOn);}
   LayGroundFx(I,X,Gy,Z,A,Gl,GrK);
   const FRotator Gr(0,-FMath::RadiansToDegrees(A),0);
   const auto Lay=[&](UStaticMeshComponent* P,double K2,double Lift,double Thk,const FLinearColor& Col,float Rough,float Opacity)
   {
    if(!P)return;
    const bool bOn=bGrUsed[I]&&!Gfx.bFxUsed[I]&&K2>0.;
    P->SetVisibility(bOn&&bShown);P->SetHiddenInGame(!(bOn&&bShown));
    if(!bOn)return;
    P->SetWorldLocation(S47Three::ToUE(FVector(X,Gy+Lift,Z)));P->SetWorldRotation(Gr);P->SetWorldScale3D(Size(Gl.W*K2*GrK,Thk,Gl.D*K2*GrK));
    if(UMaterialInstanceDynamic* GrMat=Cast<UMaterialInstanceDynamic>(P->GetMaterial(0)))
    {
     GrMat->SetVectorParameterValue(TEXT("Color"),Col);GrMat->SetScalarParameterValue(TEXT("Roughness"),Rough);
     if(Opacity>=0.f)GrMat->SetScalarParameterValue(TEXT("Opacity"),Opacity);
    }
   };
   if(GrCore.IsValidIndex(I))Lay(GrCore[I].Get(),Gl.CoreK,.018,.02,Gl.Core,1.f,-1.f);   // top .028 over the ground
   if(GrRim.IsValidIndex(I))Lay(GrRim[I].Get(),Gl.RimK,.011,.02,Gl.Rim,1.f,-1.f);       // top .021
   if(GrHalo.IsValidIndex(I))Lay(GrHalo[I].Get(),Gl.HaloK,.01,.01,Gl.Halo,1.f,Gl.HaloOpacity); // top .015, see-through
  }
  // HIVE-NEXT-20261203 (s47.hive.EarTag): the tag lies in the fourth mark, a little in from its middle, turned as it fell
  if(I==3&&bHmShaped)if(auto* T=EarTag.Get())
  {
   // (GROUND-SEEN-20261203: in the line, a little back along it toward the third, so it stays on the fourth's smaller imprint)
   const double Tx=bGrShaped?X+FMath::Sin(A)*.2:X-FMath::Cos(A)*.25,Tz=bGrShaped?Z-FMath::Cos(A)*.2:Z-FMath::Sin(A)*.25;
   // on top of the mark's pressed disc (its top is .025 over the ground), a flat tab about 4 x 3.5 x .3 cm, tipped a little as it fell
   T->SetWorldLocation(S47Three::ToUE(FVector(Tx,GroundAt(Tx,Middle.Y,Tz)+(Gfx.bFxUsed[3]?.006:.034),Tz)));T->SetWorldRotation(FRotator(4.,-FMath::RadiansToDegrees(A)+37.,-7.)); // (GROUND-FX-20261203: on the ground itself when the mark is a decal)
   T->SetWorldScale3D(Size(.04,.003,.035));
  }
 }
 for(const auto& S:Spots)if(auto* C=S.Get())
 {
  C->SetWorldLocation(S47Three::ToUE(FVector(Middle.X,GroundAt(Middle.X,Middle.Y,Middle.Z)+.05,Middle.Z)));C->SetWorldRotation(FRotator(0,18,0));C->SetWorldScale3D(Size(1.6*K,.06,1.2*K));
 }
 if(auto* F=Haze.Get())F->SetWorldLocation(S47Three::ToUE(Middle+FVector(0,1,0)));
}

void FS47FarmSite::Show(bool bShow)
{
 bShown=bShow;
 for(int32 I=0;I<Marks.Num();++I)if(UStaticMeshComponent* C=Marks[I].Get()){const bool bMkOn=bShow&&!(I<4&&Gfx.bFxUsed[I]);C->SetVisibility(bMkOn);C->SetHiddenInGame(!bMkOn);} // (GROUND-FX-20261203: not the wall of a mark drawn as decals)
 // GROUND-SEEN-20261203 (s47.hive.GroundReads): the core, rim and dust only with a mark that reads (Layout)
 for(const TArray<TWeakObjectPtr<UStaticMeshComponent>>* Gs:{&GrCore,&GrRim,&GrHalo})for(int32 I=0;I<Gs->Num();++I)if(UStaticMeshComponent* Gp=(*Gs)[I].Get()){const bool bGrOn=bShow&&I<4&&bGrUsed[I]&&!Gfx.bFxUsed[I];Gp->SetVisibility(bGrOn);Gp->SetHiddenInGame(!bGrOn);}
 // GROUND-FX-20261203 (s47.hive.GroundFx): the decals only with a mark drawn so (Layout); hidden, no dust and no ember
 for(const TArray<TWeakObjectPtr<UDecalComponent>>* Fs:{&Gfx.FxPrint,&Gfx.FxHalo})for(int32 I=0;I<Fs->Num();++I)if(UDecalComponent* Fd=(*Fs)[I].Get()){const bool bFxOn=bShow&&I<4&&Gfx.bFxUsed[I];Fd->SetVisibility(bFxOn);Fd->SetHiddenInGame(!bFxOn);}
 if(!bShow)StopGroundFx();
 if(auto* T=EarTag.Get()){const bool bTag=bShow&&EarHere();T->SetVisibility(bTag);T->SetHiddenInGame(!bTag);} // HIVE-NEXT-20261203
 for(const auto& C:Spots)if(C.IsValid()){C->SetVisibility(bShow);C->SetHiddenInGame(!bShow);C->SetCollisionEnabled(bShow?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);}
 if(auto* F=Haze.Get()){F->SetVisibility(bShow);F->SetHiddenInGame(!bShow);}
 ShowHooves(bShow);
}
// GROUND-FX-20261203 (s47.hive.GroundFx): one of the four laid as decals at FxX, FxY, FxZ (the mark's middle on the ground, three-space),
// its W axis turned as the cylinder's (yaw -FxA); hidden when it is not drawn so
void FS47FarmSite::LayGroundFx(int32 FxI,double FxX,double FxY,double FxZ,double FxA,const S47HiveMark::FGroundLook& FxGl,double FxK)
{
 if(FxI<0||FxI>=4)return;
 UDecalComponent* Fp=Gfx.FxPrint.IsValidIndex(FxI)?Gfx.FxPrint[FxI].Get():nullptr;
 UDecalComponent* Fh=Gfx.FxHalo.IsValidIndex(FxI)?Gfx.FxHalo[FxI].Get():nullptr;
 const bool bFxOn=Gfx.bFxUsed[FxI]&&bShown;
 for(UDecalComponent* Fd:{Fp,Fh})if(Fd){Fd->SetVisibility(bFxOn);Fd->SetHiddenInGame(!bFxOn);}
 UMaterialInstanceDynamic* Pm=Gfx.FxPrintMid.IsValidIndex(FxI)?Gfx.FxPrintMid[FxI].Get():nullptr;
 UMaterialInstanceDynamic* Hm=Gfx.FxHaloMid.IsValidIndex(FxI)?Gfx.FxHaloMid[FxI].Get():nullptr;
 if(!Gfx.bFxUsed[FxI]||!Fp||!Fh||!Pm||!Hm)return;
 const S47HiveMark::FGroundFx Gf=S47HiveMark::GroundFxLook(FxGl,FxK,S47HiveMark::GroundFx3On()); // (GROUND-FX3-20261204: s47.hive.GroundFx3 0: GROUND-FX2's look)
 const double FxTurn=-FxA; // (the engine's yaw of the old cylinder: its W axis from world X toward world Y)
 const FVector FxAt=S47Three::ToUE(FVector(FxX,FxY,FxZ));
 const FVector2D FxM(FxAt.X*.01,FxAt.Y*.01); // the engine's world X, Y in metres: what the decal material reads
 // the boxes square to the world (the maps carry the turn), projected straight down, deep enough for the ground's rise and fall under them
 Fp->DecalSize=FVector(Gf.DepthCm,Gf.PrintHalfM*100.,Gf.PrintHalfM*100.);
 Fh->DecalSize=FVector(Gf.DepthCm,Gf.HaloHalfM*100.,Gf.HaloHalfM*100.);
 for(UDecalComponent* Fd:{Fp,Fh}){Fd->SetFadeScreenSize(Gf.FadeScreen);Fd->SetWorldLocationAndRotation(FxAt,FRotator(-90.,0.,0.));Fd->MarkRenderStateDirty();}
 // the imprint: the bowl, the rim and the dark of the wall and core in its own maps, remade only when its look or its turn changes
 const uint32 FxKeyNow=S47GroundFxLocal::KeyOf({double(FxI),Gf.PrintRX,Gf.PrintRY,Gf.WallFrac,Gf.CoreFrac,Gf.BowlM,Gf.RimUpM,double(Gf.WallAO),double(Gf.CoreAO),FxTurn,Gf.bFx3?1.:0.,double(Gf.Pebbles)});
 if(FxKeyNow!=Gfx.FxKey[FxI])
 {
  TArray<FColor> FxNrm,FxOrh;
  S47HiveMark::GroundFxMaps(Gf,FxTurn,uint32(FxI)*7919u+0x4d4bu,FxNrm,FxOrh);
  UTexture2D* FxTn=S47GroundFxLocal::MakeMap(Gf.MapSize,FxNrm,false);UTexture2D* FxTo=S47GroundFxLocal::MakeMap(Gf.MapSize,FxOrh,false);
  if(FxTn&&FxTo){Pm->SetTextureParameterValue(TEXT("Normal"),FxTn);Pm->SetTextureParameterValue(TEXT("ORH"),FxTo);Gfx.FxKey[FxI]=FxKeyNow;}
 }
 const double PrMin=FMath::Max(FMath::Min(Gf.PrintRX,Gf.PrintRY),.05);
 Pm->SetVectorParameterValue(TEXT("Origin"),FLinearColor(float(FxM.X-Gf.PrintHalfM),float(FxM.Y-Gf.PrintHalfM),0.f,0.f));
 Pm->SetScalarParameterValue(TEXT("SpanM"),float(2.*Gf.PrintHalfM)); // (one tile of the maps over the box)
 Pm->SetVectorParameterValue(TEXT("Region"),FLinearColor(float(Gf.PrintHalfM),float(Gf.PrintHalfM),float(Gf.PrintRX),float(Gf.PrintRY)));
 // GROUND-FX2: the rim's outer slope feathers into the ground, its edge torn crumbly; the colour the soil scan tinted to the rim's
 Pm->SetScalarParameterValue(TEXT("Turn"),float(FxTurn));Pm->SetScalarParameterValue(TEXT("Fade"),float(FMath::Min(Gf.FadeM,.5*PrMin)));
 Pm->SetScalarParameterValue(TEXT("Tear"),float(Gf.TearM));Pm->SetScalarParameterValue(TEXT("TearSpan"),1.f);
 Pm->SetVectorParameterValue(TEXT("Tint"),S47HiveMark::GroundFxTint(Gf.Tint,Gfx.Soil()?S47HiveMark::GroundFxSoilMean:nullptr));
 Pm->SetScalarParameterValue(TEXT("Opacity"),1.f);Pm->SetScalarParameterValue(TEXT("NormalStrength"),1.f);
 // the dust pushed out round it; week 4 a char of the pack's cracked mud, brought dark (when the pack's maps are in this build)
 const bool bFxCharNow=Gf.bScorch&&Gfx.bFxChar;
 if(bFxCharNow&&!Gfx.bFxScorchLaid[FxI])
 {
  UTexture* Cc=LoadObject<UTexture>(nullptr,S47HiveMark::GroundFxCharColor,nullptr,LOAD_NoWarn|LOAD_Quiet);
  UTexture* Cn=LoadObject<UTexture>(nullptr,S47HiveMark::GroundFxCharNormal,nullptr,LOAD_NoWarn|LOAD_Quiet);
  UTexture* Co=LoadObject<UTexture>(nullptr,S47HiveMark::GroundFxCharOrh,nullptr,LOAD_NoWarn|LOAD_Quiet);
  if(Cc&&Cn&&Co)
  {
   Hm->SetTextureParameterValue(TEXT("BaseColor"),Cc);Hm->SetTextureParameterValue(TEXT("Normal"),Cn);Hm->SetTextureParameterValue(TEXT("ORH"),Co);
   Hm->SetForceMipLevelsToBeResident(true,true,-1.f); // (a scan's low mips read paler, S47Fab1123's lots)
   Gfx.bFxScorchLaid[FxI]=true;
  }
  else Gfx.bFxChar=false;
 }
 else if(!bFxCharNow&&Gfx.bFxScorchLaid[FxI])
 {
  // back to the dust: the soil scan's maps (GROUND-FX2), or the plain ones
  const bool bFxS=Gfx.Soil();
  Hm->SetTextureParameterValue(TEXT("BaseColor"),Cast<UTexture>(bFxS?Gfx.FxSoilColor.Get():Gfx.FxWhite.Get()));
  Hm->SetTextureParameterValue(TEXT("Normal"),Cast<UTexture>(bFxS?Gfx.FxSoilNormal.Get():Gfx.FxFlat.Get()));
  Hm->SetTextureParameterValue(TEXT("ORH"),Cast<UTexture>(bFxS?Gfx.FxSoilOrh.Get():Gfx.FxDustOrh.Get()));
  Gfx.bFxScorchLaid[FxI]=false;
 }
 const double HaMin=FMath::Max(FMath::Min(Gf.HaloRX,Gf.HaloRY),.05);
 if(Gfx.bFxScorchLaid[FxI])
 {
  // the scan at its own grain on the world (1.1 m), its middle given in the world's metres
  Hm->SetVectorParameterValue(TEXT("Origin"),FLinearColor(0.f,0.f,0.f,0.f));Hm->SetScalarParameterValue(TEXT("SpanM"),1.1f);
  Hm->SetVectorParameterValue(TEXT("Region"),FLinearColor(float(FxM.X),float(FxM.Y),float(Gf.HaloRX),float(Gf.HaloRY)));
  // (GROUND-FX2: the scan tinted to the char's colour, dark but not black; d247's flat x3.3 read as one lighter disc)
  Hm->SetVectorParameterValue(TEXT("Tint"),S47HiveMark::GroundFxTint(Gf.Halo,S47HiveMark::GroundFxCharMean));
  Hm->SetScalarParameterValue(TEXT("NormalStrength"),.9f);Hm->SetScalarParameterValue(TEXT("RoughnessAdd"),.1f);Hm->SetScalarParameterValue(TEXT("AOStrength"),.8f);
 }
 else
 {
  // the dust pushed out: the soil scan at its own size on the ground, lighter than the ground and rougher (or the plain maps, the same colour)
  const bool bFxS=Gfx.Soil();
  Hm->SetVectorParameterValue(TEXT("Origin"),FLinearColor(float(FxM.X-Gf.HaloHalfM),float(FxM.Y-Gf.HaloHalfM),0.f,0.f));
  Hm->SetScalarParameterValue(TEXT("SpanM"),float(bFxS?S47HiveMark::GroundFxSoilSpanM:2.*Gf.HaloHalfM));
  Hm->SetVectorParameterValue(TEXT("Region"),FLinearColor(float(Gf.HaloHalfM),float(Gf.HaloHalfM),float(Gf.HaloRX),float(Gf.HaloRY)));
  Hm->SetVectorParameterValue(TEXT("Tint"),S47HiveMark::GroundFxTint(Gf.Halo,bFxS?S47HiveMark::GroundFxSoilMean:nullptr));
  Hm->SetScalarParameterValue(TEXT("NormalStrength"),bFxS?.9f:0.f);Hm->SetScalarParameterValue(TEXT("RoughnessAdd"),bFxS?.06f:0.f);Hm->SetScalarParameterValue(TEXT("AOStrength"),bFxS?.5f:1.f);
 }
 // (the dust strongest out to about two thirds of its reach, then thinning into the ground; its edge torn)
 Hm->SetScalarParameterValue(TEXT("Turn"),float(FxTurn));Hm->SetScalarParameterValue(TEXT("Fade"),float(.35*HaMin));
 Hm->SetScalarParameterValue(TEXT("Tear"),float(.1*HaMin));Hm->SetScalarParameterValue(TEXT("TearSpan"),1.f);Hm->SetScalarParameterValue(TEXT("Opacity"),Gf.HaloOpacity);
}
// GROUND-FX-20261203: the dust settling once a night a place when the lamp first falls on the marks (a few puffs low over each in turn,
// NS_S47_Smoke), and week 4's ember at the fourth (NS_S47_Glow: a point a few centimetres across, dim, breathing; a mote now and then)
void FS47FarmSite::StepGroundFx(double Dt)
{
 const bool bFxAny=bShown&&(Gfx.bFxUsed[0]||Gfx.bFxUsed[1]||Gfx.bFxUsed[2]||Gfx.bFxUsed[3]);
 AS47Web* FxW=M?M->Web.Get():nullptr;
 if(!bFxAny||!FxW||!M->Player||!M->World||!M->Night){StopGroundFx();return;}
 if(!Gfx.bFxNiagaraTried)
 {
  Gfx.bFxNiagaraTried=true;
  Gfx.FxDust=S47FxPass::Make(FxW,FxW->GetRootComponent(),S47FxPass::Smoke,TEXT("S47FarmMarkSettle"));
  Gfx.FxEmber=S47FxPass::Make(FxW,FxW->GetRootComponent(),S47FxPass::Glow,TEXT("S47FarmMarkEmber"));
  UE_LOG(LogTemp,Display,TEXT("S47: farm site: the marks' dust %s, week 4's ember %s"),Gfx.FxDust.IsValid()?TEXT("NS_S47_Smoke"):TEXT("none"),Gfx.FxEmber.IsValid()?TEXT("NS_S47_Glow"):TEXT("none"));
 }
 const auto MarkUE=[this](int32 Fi,FVector& Out){const UStaticMeshComponent* Mc=Marks.IsValidIndex(Fi)?Marks[Fi].Get():nullptr;if(!Mc)return false;Out=Mc->GetComponentLocation();return true;};
 // 1. the dust: the lamp on one of them, on foot, near (S47HiveMark::GroundFxLit), the first time tonight at this place
 const int32 FxNight=SiteNight();
 FxLookIn-=Dt;
 if(FxDustAge<0.&&(FxDustNight!=FxNight||FxDustPlace!=Place)&&Gfx.FxDust.IsValid()&&FxLookIn<=0.)
 {
  FxLookIn=.1; // (ten times a second is enough for a one-shot)
  const bool bFxLamp=M->Night->Flashlight&&M->Night->Flashlight->Intensity()>0;
  const FS47Cam FxCam=M->Night->GlimpseIn(true).Cam; // (the view, as the visit reads it)
  for(int32 Fi=0;Fi<4;++Fi)
  {
   FVector FxAtUE;if(!Gfx.bFxUsed[Fi]||!MarkUE(Fi,FxAtUE))continue;
   const FVector FxP=S47Three::ToThree(FxAtUE),FxTo=FxP-FxCam.Pos;
   const double FxDist=FVector2D(M->Player->Pos.X-FxP.X,M->Player->Pos.Z-FxP.Z).Size();
   const double FxCos=FxTo.SizeSquared()>1e-6?FVector::DotProduct(FxCam.Forward.GetSafeNormal(),FxTo.GetSafeNormal()):-1.;
   if(S47HiveMark::GroundFxLit(bFxLamp,!M->World->bDriving,FxDist,FxCos))
   {
    FxDustAge=0.;FxDustNight=FxNight;FxDustPlace=Place;FxDustMark=-1;
    UE_LOG(LogTemp,Display,TEXT("S47: farm site: the marks' dust settles (the lamp on mark %d, %.1f m, cos %.2f)"),Fi,FxDist,FxCos);
    break;
   }
  }
 }
 if(FxDustAge>=0.)
 {
  FxDustAge+=Dt;
  UNiagaraComponent* Fd=Gfx.FxDust.Get();
  const int32 FxStep=FMath::FloorToInt(FxDustAge/S47HiveMark::GroundFxDustS);
  if(Fd&&FxStep!=FxDustMark)
  {
   FxDustMark=FxStep;
   FVector FxAtUE;
   S47FxPass::FSmoke Sm=S47GroundFxLocal::Settle(S47FxPass::Tier(M),S47HiveMark::FGroundFx());
   if(FxStep<4&&Gfx.bFxUsed[FxStep]&&MarkUE(FxStep,FxAtUE)){Fd->SetWorldLocation(FxAtUE+FVector(0,0,6));if(!Fd->IsActive())Fd->Activate(true);}
   else Sm.Rate=0.f;
   S47FxPass::Apply(Fd,S47FxPass::SmokeFrame(Sm));
  }
  if(FxDustAge>S47HiveMark::GroundFxDustS*4.+4.){if(Fd&&Fd->IsActive())Fd->Deactivate();FxDustAge=-1.;}
 }
 // 2. week 4's ember at the fourth, while the player is within GroundFxEmberM of it (its week asked once a night)
 if(FxEmberNight!=FxNight){FxEmberNight=FxNight;bFxEmberWeek=S47HiveMark::GroundLook(true,CurMk.Stage).bScorch;}
 UNiagaraComponent* Fe=Gfx.FxEmber.Get();
 FVector FxEmberUE;
 const bool bFxEmber=Fe&&Gfx.bFxUsed[3]&&bFxEmberWeek&&MarkUE(3,FxEmberUE)
  &&FVector2D(M->Player->Pos.X-FxEmberUE.X*.01,M->Player->Pos.Z-FxEmberUE.Y*.01).Size()<S47HiveMark::GroundFxEmberM;
 if(bFxEmber)
 {
  FxEmberClock+=Dt;
  // the fixed ones once as it comes on (and its place); then only its breath: an ember's own slow swell and a flicker over it
  if(!bFxEmberSet||!Fe->IsActive())
  {
   Fe->SetWorldLocation(FxEmberUE+FVector(9,-6,3)); // (a hand's width off the middle, just over the ground)
   Fe->SetVariableLinearColor(TEXT("User.OrbColor"),FLinearColor(1.f,.34f,.07f));
   Fe->SetVariableFloat(TEXT("User.Size"),3.f);Fe->SetVariableFloat(TEXT("User.Rays"),0.f);Fe->SetVariableFloat(TEXT("User.Glint"),0.f);
   Fe->SetVariableFloat(TEXT("User.Motes"),float(.5*S47FxPass::Share(S47FxPass::Tier(M))));
   bFxEmberSet=true;
   if(!Fe->IsActive())Fe->Activate(true);
  }
  const double Br=S47HiveMark::GroundFxEmberBright*(.55+.45*FMath::Square(FMath::Sin(FxEmberClock*.9)))*(.85+.15*FMath::Sin(FxEmberClock*7.3+1.1));
  Fe->SetVariableFloat(TEXT("User.Brightness"),float(Br));Fe->SetVariableFloat(TEXT("User.Phase"),float(FMath::Fmod(FxEmberClock,3600.)));
 }
 else if(Fe&&Fe->IsActive()){Fe->Deactivate();bFxEmberSet=false;}
}
// GROUND-FX2-20261203 (-S47MarkWorldShots only): the dust's settling started now, as the lamp's first fall on the marks starts it
bool FS47FarmSite::TestGroundDust()
{
 if(!bShown||!Gfx.FxDust.IsValid()||!(Gfx.bFxUsed[0]||Gfx.bFxUsed[1]||Gfx.bFxUsed[2]||Gfx.bFxUsed[3]))return false;
 FxDustAge=0.;FxDustNight=SiteNight();FxDustPlace=Place;FxDustMark=-1;
 UE_LOG(LogTemp,Display,TEXT("S47: farm site: the marks' dust settles (asked by the test)"));
 return true;
}
void FS47FarmSite::StopGroundFx()
{
 for(UNiagaraComponent* Fn:{Gfx.FxDust.Get(),Gfx.FxEmber.Get()})if(Fn&&Fn->IsActive())Fn->DeactivateImmediate();
 FxDustAge=-1.;FxDustMark=-1;bFxEmberSet=false;
}
// GROUND-FX-20261203: the parts' bookkeeping (FS47GroundFxParts; the self test runs it without a world)
void FS47GroundFxParts::Reset()
{
 FxPrint.Reset();FxHalo.Reset();FxPrintMid.Reset();FxHaloMid.Reset();
 FxDecalMat.Reset();FxWhite.Reset();FxFlat.Reset();FxDustOrh.Reset();FxSoilColor.Reset();FxSoilNormal.Reset();FxSoilOrh.Reset();bFxChar=false;
 for(int32 I=0;I<4;++I){FxKey[I]=0;bFxUsed[I]=false;bFxScorchLaid[I]=false;}
 FxDust.Reset();FxEmber.Reset();bFxNiagaraTried=false;
}
void FS47GroundFxParts::AddMark(UDecalComponent* Print,UMaterialInstanceDynamic* PrintMid,UDecalComponent* Halo,UMaterialInstanceDynamic* HaloMid)
{
 FxPrint.Add(Print);FxPrintMid.Add(PrintMid);FxHalo.Add(Halo);FxHaloMid.Add(HaloMid);
}
bool FS47GroundFxParts::Whole() const{return FxPrint.Num()==4&&FxHalo.Num()==4&&FxPrintMid.Num()==4&&FxHaloMid.Num()==4;}
void FS47FarmSite::ShowHooves(bool bShow)
{
 // FARM-HOOVES-20261118: the cattle's prints beside the farm's ring, laid on the measured ground, the same patch for the night
 if(!bShow||!HoovesFor(Place,bField,Raked())||!M||!IsValid(M->Web.Get())){Hooves.Hide();return;}
 const int32 Night=SiteNight();
 Hooves.Show(M->Web.Get(),HoofRef(FindingId(),Night),HoofSpot(Middle),.6,Night*173+29,[this](double X,double Z){return GroundAt(X,Middle.Y,Z);},true);
}

void FS47FarmSite::Begin(const S47J::FObj& Saved)
{
 Stop();ClearForced();FieldNight=Saved.IsValid()?FMath::Max(0,S47J::Int(Saved,TEXT("fieldNight"))):0;FieldDwell=0;
 FieldMisses=Saved.IsValid()?FMath::Clamp(S47J::Int(Saved,TEXT("fieldMisses")),0,20):0;
 ChaseNight=Saved.IsValid()?FMath::Max(0,S47J::Int(Saved,TEXT("chaseNight"))):0; // FIELD-CHASE-20261114: one chase a night, also across a Continue
 if(!M||!IsValid(M->Web))return;
 if(Scene.Get()!=M->Web){bBuilt=false;bBound=false;Marks.Reset();Spots.Reset();Haze.Reset();EarTag.Reset();GrCore.Reset();GrRim.Reset();GrHalo.Reset();for(int32 I=0;I<4;++I){bGrUsed[I]=bGrPainted[I]=false;}StopGroundFx();Gfx.Reset();FxEmberNight=-1;bFxEmberSet=false;VisitBody.Reset();CrabBody.Reset();TallBody.Reset();bBodyOut=false;SpotSaro={};SpotRoad={};}
 Scene=M->Web;Life=MakeShared<uint8>(0);bActive=true;bBound=false;
 ClearAt=Saved.IsValid()?S47J::Num(Saved,TEXT("clearAt")):0;SoundIn=20;
 Visit=Saved.IsValid()&&Saved->HasField(TEXT("visit"))?S47J::Int(Saved,TEXT("visit")):4;VisitAge=VisitDwell=0;bNudged=S47J::Bool(Saved,TEXT("nudged"));bFalseCall=S47J::Bool(Saved,TEXT("falseCall"));EmptyTipNight=Saved.IsValid()?FMath::Max(0,S47J::Int(Saved,TEXT("emptyTip"))):0;bStallSet=false;HushIn=0;
 bCheckedEmpty=S47J::Bool(Saved,TEXT("checkedEmpty"));bYielded=S47J::Bool(Saved,TEXT("yielded"));bFigureAsked=false;FigureIn=0;
 // EVIDENCE-DOSSIER slice 2: who came to the marks (absent in an older save: nobody known)
 MarksWho=Saved.IsValid()&&Saved->HasField(TEXT("marksBy"))?FMath::Clamp(S47J::Int(Saved,TEXT("marksBy")),-1,2):-1;MarksWhoNight=Saved.IsValid()?FMath::Max(0,S47J::Int(Saved,TEXT("marksByNight"))):0;
 bAnimalsWent=bAnimalsTagged=false;bDogsHushed=true;AnimalsWho=-1;
 Place=Saved.IsValid()?S47J::Str(Saved,TEXT("place")):FString();if(Place.IsEmpty())Place=TEXT("farm");
 Title=Saved.IsValid()?S47J::Str(Saved,TEXT("title")):FString();if(Title.IsEmpty())Title=TEXT("the Alderete place");
 AreaId=Saved.IsValid()?S47J::Str(Saved,TEXT("area")):FString();if(AreaId.IsEmpty())AreaId=TEXT("saro");
 const TArray<double> At=Saved.IsValid()?S47J::Nums(Saved,TEXT("at")):TArray<double>();
 Middle=At.Num()==3?FVector(At[0],At[1],At[2]):FarmCentre();
 // HIVE-MARK2-20261203: the marks lie as they were laid (optional: an older save's lie as before)
 bNextMk=bNextOwn=false;CurMk=S47HiveMark::FMark();bCurOwn=false;
 bHiveFresh=ClearAt>0&&S47J::Bool(Saved,TEXT("hmFresh")); // HIVE-MARK3-20261203 (optional)
 // GROUND-SEEN-20261203 (optional): the turn the marks were laid with, kept for their night at the saved middle
 GrTurnK=Saved.IsValid()&&ClearAt>0&&Saved->HasField(TEXT("hmTurn"))?FMath::Clamp(S47J::Int(Saved,TEXT("hmTurn")),0,MarkCount-1):-1;GrTurnNight=GrTurnK>=0?S47J::Int(Saved,TEXT("hmTurnN")):0;GrTurnAt=Middle;
 EarNight=Saved.IsValid()?FMath::Clamp(S47J::Int(Saved,TEXT("hmEar")),0,99):0; // HIVE-NEXT-20261203 (optional; a new game: none)
 EarPlace=Saved.IsValid()?S47J::Str(Saved,TEXT("hmEarPlace")):FString();
 {const TArray<double> Ea=Saved.IsValid()?S47J::Nums(Saved,TEXT("hmEarAt")):TArray<double>();EarAt=Ea.Num()==3?FVector(Ea[0],Ea[1],Ea[2]):FVector::ZeroVector;}
 if(Saved.IsValid()&&ClearAt>0&&Saved->HasField(TEXT("hiveMk")))
 {
  const int32 MkStage=S47J::Int(Saved,TEXT("hiveMk"));
  if(MkStage>=0&&MkStage<=int32(S47HiveMark::EStage::Complete))
  {
   CurMk.Stage=S47HiveMark::EStage(MkStage);CurMk.bShow=true;CurMk.bMirror=CurMk.Stage==S47HiveMark::EStage::FourthFirst;CurMk.bOnPlayer=CurMk.Stage==S47HiveMark::EStage::FourthIsYou;
   const TArray<double> Own=S47J::Nums(Saved,TEXT("hiveOwn"));
   if(Own.Num()==3){CurOwn=FVector(Own[0],Own[1],Own[2]);bCurOwn=true;}
  }
 }
 if(!Build())return;
 const TWeakPtr<uint8> Guard=Life;
 if(IsValid(M->Inter))
 {
  FS47Interactable I;I.Id=TEXT("ff:farmsite");I.Object=SpotSaro;I.Range=3.2;
  I.Label=[this,Guard]{return Guard.IsValid()&&Here()?Label():FString();};
  I.Use=[this,Guard]{if(Guard.IsValid())Use();};
  I.Examine=I.Label;
  M->Inter->Add(I);M->Web->MarkUsable(SpotSaro.I,TEXT("ff:farmsite"));M->Web->MarkUsable(SpotRoad.I,TEXT("ff:farmsite"));bBound=true;
 }
 Layout();Show(Armed());
}

void FS47FarmSite::Stop()
{
 // Not while the engine or the owner is going away: the scene the body hangs in may already be gone.
 const bool bLive=!IsEngineExitRequested()&&!IsGarbageCollecting()&&IsValid(M)&&!M->HasAnyFlags(RF_BeginDestroyed|RF_FinishDestroyed)&&IsValid(M->Web.Get());
 if(Visit>=2&&Visit<=3&&bLive&&M->Night&&M->Night->Glimpses)M->Night->Glimpses->DevClear();
 if(bLive&&Visit>=1&&Visit<=3&&M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(0,TEXT("visit"));
 if(bLive&&Visit>=1&&Visit<=3)LetAttentionGo();
 if(bLive&&bStallSet&&M->World)M->World->bKeyStall=false;
 bStallSet=false;
 if(bLive)EndLure();
 FrostTruck=nullptr;LureLampTruck=nullptr;Lure.Reset();
 if(bLive)HideBody();
 bBodyOut=false;
 RestoreHome();
 Visit=4;VisitUntil=0;bActive=false;PlanNow=FPlan();bPlanAtSpot=false;Life.Reset();Show(false);
}

S47J::FObj FS47FarmSite::Save() const
{
 const auto O=S47J::New();
 if(EmptyTipNight>0)S47J::Set(O,TEXT("emptyTip"),EmptyTipNight);
 if(bFalseCall&&ClearAt>0)S47J::Set(O,TEXT("falseCall"),true);
 if(FieldNight>0)S47J::Set(O,TEXT("fieldNight"),FieldNight);
 if(FieldMisses>0)S47J::Set(O,TEXT("fieldMisses"),FieldMisses);
 if(ChaseNight>0)S47J::Set(O,TEXT("chaseNight"),ChaseNight);
 // Saved in the middle of a field visit: the marks as they stand, and the visit is over on Continue.
 const FVector SavedAt=bField?Home.Middle:Middle;
 if(ClearAt>0&&bCheckedEmpty)S47J::Set(O,TEXT("checkedEmpty"),true);
 if(ClearAt>0&&bYielded)S47J::Set(O,TEXT("yielded"),true);
 if(ClearAt>0&&MarksWho>=0){S47J::Set(O,TEXT("marksBy"),MarksWho);S47J::Set(O,TEXT("marksByNight"),MarksWhoNight);} // EVIDENCE-DOSSIER slice 2
 if(ClearAt>0&&bHiveFresh&&!bField)S47J::Set(O,TEXT("hmFresh"),true); // HIVE-MARK3-20261203 (optional)
 if(EarNight>0){S47J::Set(O,TEXT("hmEar"),EarNight);S47J::Set(O,TEXT("hmEarPlace"),EarPlace);S47J::Set(O,TEXT("hmEarAt"),TArray<double>{EarAt.X,EarAt.Y,EarAt.Z});} // HIVE-NEXT-20261203 (optional: the game's one tag)
 if(ClearAt>0&&CurMk.bShow&&GrTurnK>=0&&!bField){S47J::Set(O,TEXT("hmTurn"),GrTurnK);S47J::Set(O,TEXT("hmTurnN"),GrTurnNight);} // GROUND-SEEN-20261203 (optional)
 if(ClearAt>0&&CurMk.bShow){S47J::Set(O,TEXT("hiveMk"),int32(CurMk.Stage));if(bCurOwn)S47J::Set(O,TEXT("hiveOwn"),TArray<double>{CurOwn.X,CurOwn.Y,CurOwn.Z});} // HIVE-MARK2-20261203 (optional)
 if(ClearAt>0){S47J::Set(O,TEXT("clearAt"),ClearAt);S47J::Set(O,TEXT("visit"),(bField?Home.Visit:Visit)==0?0:4);S47J::Set(O,TEXT("place"),bField?Home.Place:Place);S47J::Set(O,TEXT("title"),bField?Home.Title:Title);S47J::Set(O,TEXT("area"),bField?Home.Area:AreaId);S47J::Set(O,TEXT("at"),TArray<double>{SavedAt.X,SavedAt.Y,SavedAt.Z});S47J::Set(O,TEXT("nudged"),bNudged);}
 return O;
}

bool FS47FarmSite::PlannedVisit(const FPlan& P,const FString& InTitle,const FVector& Body,bool bForced)
{
 // SCEN-WATERTANK-20261121 (S47FarmSite.h): a field visit the mission asks for, by the rules every field visit keeps.
 if(!bActive||!M||!M->Freeform||!M->Player||!M->Web||!M->World||!M->Freeform->Taken||M->Freeform->Taken->Busy()||bField||(Visit>=1&&Visit<=3)||P.Who<0||P.Who>2)return false;
 if(PlanNow.Who>=0)return false; // SCEN-ARROYO-20261121: one planned visit at a time (another's waits at its marks)
 if(M->Freeform->Clock()<CalmUntil&&!bForced)return false;
 if(M->Rhythm&&!M->Rhythm->Allow(TEXT("field_visit"),NAME_None,bForced))return false;
 if(M->Rhythm)M->Rhythm->Began(TEXT("field_visit"));
 const int32 Night=FS47FreeformSession::NightOf(M->Freeform->Clock());
 FieldNight=Night;FieldDwell=0; // (the night's field draw is this one: no second one on top of it)
 Home={Place,Title,AreaId,Middle,Visit};bField=true;
 Place=TEXT("field");AreaId=M->Web->Area();Title=InTitle;Middle=FVector(Body.X,M->Player->FloorY,Body.Z);
 Visit=1;VisitUntil=0;VisitAge=VisitDwell=0;bVisitSeen=false;bVisitTaken=false;VisitWho=P.Who;
 PlanNow=P;PlanNow.RiseM=P.bSits?FMath::Max(P.RiseM,PlannedRiseMin):P.RiseM;PlanEnd=0;bPlanBegan=true;bPlanHigh=bPlanBroke=false;PlanHighFor=0;
 bPlanAtSpot=true;PlanSpot=Body;
 UE_LOG(LogTemp,Display,TEXT("S47: planned visit begins, kind %d at %s, night %d%s"),VisitWho,*Title,Night,bForced?TEXT(" (forced)"):TEXT(""));
 return true;
}

void FS47FarmSite::ArmFarm(double Clock){Arm(Clock,TEXT("farm"),TEXT("the Alderete place"),TEXT("saro"),FarmCentre());}

bool FS47FarmSite::ArmBarn(double Clock,const FVector& Door)
{
 if(bField||(Visit>=1&&Visit<=3))return false;
 Arm(Clock,TEXT("farm"),TEXT("the Alderete barn"),TEXT("saro"),Door);
 bBarnArmed=true; // LOOP-R13A (10)
 // Not the dice's: the barn was heard, so something is there (site_waiting), as long as a taking is not still fresh.
 if(Clock>=CalmUntil){Visit=0;VisitDwell=0;bFalseCall=false;LampEdgeDrop();} // (ANCHOR-FARM-20261203)
 UE_LOG(LogTemp,Display,TEXT("S47: barn: the marks by the barn door, %s"),Visit==0?TEXT("a site visit waits there"):TEXT("calm after a taking: nothing waits"));
 return true;
}

void FS47FarmSite::Arm(double Clock,const FString& InPlace,const FString& InTitle,const FString& InArea,const FVector& Point)
{
 bSiteForced=false; // NEAR-CONTACT-20261117: a new arming is not the forced one (F10 and the tests force after arming)
 // HIVE-MARK3-20261203: the Hive's fresh marks already here: what lands on them keeps their layout (their middle and their mark)
 const bool bOnFresh=S47HiveMark::FreshKept(bHiveFresh,ClearAt>0&&!bField,Raked(),InPlace==Place);
 const FVector FreshMiddle=Middle;
 bHiveFresh=false;
 // HIVE-MARK2-20261203: the mark asked for by the caller just before (MarkNext), this arming's only
 if(bOnFresh)bNextMk=bNextOwn=false;
 else{CurMk=bNextMk?NextMk:S47HiveMark::FMark();CurOwn=NextOwn;bCurOwn=bNextMk&&bNextOwn;bNextMk=bNextOwn=false;}
 PlanNow=FPlan();PlanEnd=0;bPlanBegan=bPlanHigh=false;PlanHighFor=0; // SCEN-ARROYO-20261121: a plan is for the marks it was made at
 // Gone by the next noon: time for the second look by daylight that the note asks for.
 static constexpr double Day=86400,Morning=12*3600;
 if(Visit>=1&&Visit<=3)EndVisit(false);
 bBarnArmed=false; // LOOP-R13A (10): ArmBarn says so again after
 ClearAt=FMath::FloorToDouble((Clock-Morning)/Day+1)*Day+Morning;
 Place=InPlace;Title=InTitle;AreaId=InArea;Middle=Point;
 bYielded=bCheckedEmpty=bFigureAsked=false;FigureIn=0;
 // Not every night's lights leave something behind that comes back for you.
 const float Comes=M&&M->Freeform?M->Freeform->SiteVisitChance():.6f;
 Visit=FMath::FRand()<Comes&&Clock>=CalmUntil?0:4;VisitDwell=0;
 // A second call means nothing by itself: about half the sites with nothing coming get one too.
 bFalseCall=Visit==4&&M&&M->Freeform&&M->Freeform->RulesLive()&&FMath::FRand()<.5f;
 // Marks made in the evening get word later, when something can come of it; made now, the tip was word enough.
 bNudged=Hours(Clock);
 // Open ground with nothing built on it takes the marks where the place is; anything with a front of its own, out from it.
 const FS47EventPlace* OnList=PlaceOnList();
 const bool bBare=OnList&&OnList->Prop.IsEmpty()&&OnList->Has(ES47PlaceTrait::Open)&&!OnList->HasAny(ES47PlaceTrait::Indoors|ES47PlaceTrait::Town);
 if(!bBare&&M&&M->Web&&M->Web->GetWorld())
 {
  // The longest clear way out from the front, and a few metres along it.
  double Best=-1;FVector Way=FVector::ForwardVector;
  for(int32 I=0;I<12;++I)
  {
   const double A=2*PI*I/12;const FVector Dir(FMath::Cos(A),0,FMath::Sin(A));const FVector From=Point+FVector(0,.3,0);FHitResult Hit;
   FCollisionQueryParams Query(TEXT("S47FarmSiteOpen"),true);
   const bool Blocked=M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(From+Dir*1.2),S47Three::ToUE(From+Dir*16),ECC_Visibility,Query);
   const double Free=Blocked?Hit.Distance/100.:14.8;
   if(Free>Best){Best=Free;Way=Dir;}
  }
  Middle=Point+Way*(1.2+FMath::Clamp(Best-3,0.,7.));
 }
 if(bOnFresh)Middle=FreshMiddle;
 // HIVE-NEXT-20261203 (s47.hive.EarTag): week 2, the first site laid as the mark has the tag; the game's one
 if(!bField&&EarNight<=0&&S47HiveMark::EarTagFits(S47HiveMark::EarTagOn(),CurMk.Stage,CurMk.bShow,EarNight,SiteNight()))
 {EarNight=SiteNight();EarPlace=Place;EarAt=Middle;UE_LOG(LogTemp,Display,TEXT("S47: lights site %s: the missing Hereford's ear tag lies in the fourth mark (night %d)"),*Place,EarNight);}
 SoundIn=15;Layout();Show(true);
 // HIVE-MARK3-20261203 (3C): the mark counts as shown when its marks are laid on the ground (the budget's own: never noticed by this)
 if(CurMk.bShow&&S47HiveMark::WorldOn()&&M&&M->Freeform)S47HiveMark::NoteShown(S47HiveMark::EChannel::Ground,FS47FreeformSession::NightOf(Clock));
 UE_LOG(LogTemp,Display,TEXT("S47: lights site %s armed in %s at %.1f %.1f %.1f until clock %.0f%s"),*Place,*AreaId,Middle.X,Middle.Y,Middle.Z,ClearAt,bOnFresh?TEXT(" (on the Hive's fresh marks, as they lie)"):TEXT(""));
 FS47EventPlaces::LogPick(TEXT("marks"),OnList,Visit==0?TEXT("something may come to them"):TEXT("nothing comes to them"));
}

bool FS47FarmSite::ArmFresh(double Clock,const FString& InPlace,const FString& InTitle,const FString& InArea,const FVector& Point)
{
 if(!S47HiveMark::FreshMayArm(ClearAt>0,bField,Visit>=1&&Visit<=3)){bNextMk=bNextOwn=false;return false;} // (the mark asked for is not carried to another arming)
 Arm(Clock,InPlace,InTitle,InArea,Point);
 // nothing waits at them and no second report: the act is what comes to them
 Visit=4;VisitDwell=0;bFalseCall=false;bNudged=true;bHiveFresh=true;
 UE_LOG(LogTemp,Display,TEXT("S47: lights site %s: the Hive's fresh marks, laid before the act, nothing waiting at them"),*Place);
 return true;
}
bool FS47FarmSite::FreshSpot(FString& OutPlace,FString& OutArea,FVector& OutMiddle) const
{
 if(!bHiveFresh||ClearAt<=0||bField||Raked())return false;
 OutPlace=Place;OutArea=AreaId;OutMiddle=Middle;return true;
}
bool FS47FarmSite::EarHere() const
{
 // the one site of the game: its night, its place and its middle (a second site the same night has none)
 return !bField&&EarNight>0&&Place==EarPlace&&FVector2D::Distance(FVector2D(Middle.X,Middle.Z),FVector2D(EarAt.X,EarAt.Z))<.5
  &&S47HiveMark::EarTagFits(S47HiveMark::EarTagOn(),CurMk.Stage,CurMk.bShow,EarNight,SiteNight());
}
bool FS47FarmSite::FreshClear(double NeedM) const
{
 if(!bHiveFresh||ClearAt<=0)return false;
 if(!M||!M->Web||!M->Web->GetWorld()||M->Web->Area()!=AreaId)return true;
 const FVector From=Middle+FVector(0,.3,0);
 for(int32 I=0;I<12;++I)
 {
  const double Ang=2*PI*I/12;const FVector Dir(FMath::Cos(Ang),0,FMath::Sin(Ang));FHitResult Hit;
  FCollisionQueryParams Query(TEXT("S47FarmSiteOpen"),true);
  if(M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(From),S47Three::ToUE(From+Dir*NeedM),ECC_Visibility,Query))return false;
 }
 return true;
}
bool FS47FarmSite::FreshAt(const FString& InPlace) const{return bHiveFresh&&ClearAt>0&&!bField&&!Raked()&&InPlace==Place;}

bool FS47FarmSite::Plan(const FPlan& P)
{
 // SCEN-ARROYO-20261121: only marks standing, nothing under way; the rhythm, the hours and the gate still decide when it comes
 if(!Armed()||bField||(Visit>=1&&Visit<=3)||P.Who<0||P.Who>2)return false;
 bPlanAtSpot=false; // (a plan at the marks: the body is put as for any site visit, by the plan's ways)
 PlanNow=P;PlanEnd=0;bPlanBegan=bPlanHigh=bPlanBroke=false;PlanHighFor=0;
 Visit=0;VisitDwell=0;bFalseCall=false;LampEdgeDrop(); // (ANCHOR-FARM-20261203)
 UE_LOG(LogTemp,Display,TEXT("S47: site visit planned at %s: kind %d%s%s%s"),*Place,P.Who,P.bBreaksRule?TEXT(", breaks the rule"):TEXT(""),P.bStages?TEXT(", in stages"):TEXT(""),P.bHighSafe?TEXT(", not up high"):TEXT(""));
 return true;
}

void FS47FarmSite::SayNudge()
{
 bNudged=true;
 if(!M)return;
 const FString Tip=SecondCallLine(FMath::RandRange(0,SecondCallLines-1),Title);
 FS47FieldRadio::Report(M,Tip,FS47Predecessor::WillAsk(M,FS47Predecessor::AskAt(M,TEXT("marks"),Place))); // CB-WALKIE-20261108 (DALEHINT-20261117: his word there)
 M->RequestAutosave();
}

bool FS47FarmSite::WakeCall()
{
 if(!M||!M->Freeform||!WillStandAt(M->Freeform->Clock()))return false;
 SayNudge();return true;
}

void FS47FarmSite::Step(double Dt)
{
 S47FieldChaseTest::Step(M,*this,Dt); // FIELD-CHASE-20261114: -S47FieldChaseTest only
 StepFrost(Dt);
 StepAftermath(Dt); // HORROR-LADDER-20261202 (s47.farm.Aftermath)
 // EVIDENCE-DOSSIER slice 3 (REVIEW 14 Nov): the lamp's edge every frame, before anything below returns, for StepAttention's habit
 bHabitLampUp=LampRaised(M&&M->Night&&M->Night->Flashlight&&M->Night->Flashlight->Intensity()>0,bHabitLampWas);
 if(!bActive||!M||!M->Freeform)return;
 // VISIT-DAWN-20261113: by the clock, not by its own seconds. A natural night at speed (or a long stand-off) ran the visit's
 // real-time patience across a whole day: begun 03:52, it still held the ground, and the take came, at 20:19 the next evening.
 if(Visit>=1&&Visit<=3)
 {
  const double Now=M->Freeform->Clock();
  // LOOP-CURVE-20261123 (s47.loop.FieldVisitHours, S47WeekCurve.h): a field visit (where the player walked out to) lets go sooner; in the
  // 30-night proof of 0.9.193 week 4's in Caliche's street held the ground 22:00 to 01:00 and never came to anything. The marks' own as before,
  // and a mission's planned visit (PlannedVisit: the water tank, the arroyo) too, bField as it is: its sitting and rising beats keep the three hours.
  const bool bDrawnField=bField&&!(bPlanBegan&&PlanNow.Who>=0);
  if(VisitUntil<=0)VisitUntil=bDrawnField?S47WeekCurve::FieldVisitUntil(Now,VisitDeadline(Now),S47WeekCurve::FieldVisitHours()):VisitDeadline(Now);
  else if(Now>=VisitUntil)
  {
   const auto Tk=M->Freeform->Taken;
   const bool bTaking=bVisitTaken||(Tk&&(Tk->Stage()==FS47Taken::EStage::Lift||Tk->Stage()==FS47Taken::EStage::Away));
   if(!bTaking)
   {
    UE_LOG(LogTemp,Display,TEXT("S47: %s visit over by the clock at %s, day %d %02d:%02d: it does not outlast the night"),bField?TEXT("field"):TEXT("site"),*Place,M->Freeform->Day(),int32(FMath::Fmod(Now,86400.)/3600.),int32(FMath::Fmod(Now,3600.)/60.));
    EndVisit(false);
   }
  }
 }
 if(ClearAt>0&&M->Freeform->Clock()>=ClearAt){ClearAt=0;if(bField)Home.Visit=4;Show(false);UE_LOG(LogTemp,Display,TEXT("S47: lights site cleared by morning"));return;}
 // MILITARY-20261108: they went over this ground first (S47Visitors): the marks are gone, and the raked circle stands where they were.
 if(Raked())
 {
  if(bShown)
  {
   Show(false);
   double RoadX=0,RoadZ=0;
   if(S47OpenLand::RoadOf(AreaId==TEXT("diner")?FString(TEXT("road")):AreaId,Middle.X,Middle.Z,RoadX,RoadZ))M->Freeform->Visitors->RakeAt(Place,M->Freeform->EventPlaces->LastNight(Place),RoadX,RoadZ);
   UE_LOG(LogTemp,Display,TEXT("S47: lights site %s gone over by the military: marks hidden"),*Place);
  }
  // PT-FEEDER-20261109: come out to it and found it gone over: checked, and empty (the raked circle is its own record).
  if(!bCheckedEmpty&&!bField&&M->Player&&M->World&&!M->World->bDriving&&Here()&&FVector2D(M->Player->Pos.X-Middle.X,M->Player->Pos.Z-Middle.Z).Size()<=ArriveWithin)
  {bCheckedEmpty=true;UE_LOG(LogTemp,Display,TEXT("S47: lights site %s checked: gone over, nothing left"),*Place);M->RequestAutosave();}
  StepFieldDraw(Dt);return;
 }
 // A menu holds all of it: no sound starts, no second counts.
 if(M->bPausedByMenu||M->ModalOpen())return;
 // Evening's marks, and now the hour they can come: a second report of the same place, for whoever went home.
 if(!Armed())StepEmptyTip();
 if(!bField&&(Visit==0||bFalseCall)&&!bNudged&&Armed()&&M->Freeform->NightStarted(M->Freeform->Clock())&&M->Player&&(!Here()||FVector2D(M->Player->Pos.X-Middle.X,M->Player->Pos.Z-Middle.Z).Size()>100))
 {
  SayNudge();
 }
 StepFieldDraw(Dt);
 if(Visit>=1&&Visit<=3&&(!Live()||!M->Web||!Here()||!M->Player)){EndVisit(bVisitTaken||(M->Freeform->Taken&&M->Freeform->Taken->Busy()));return;}
 if(!Live()||!M->Audio||!M->Player||!M->Web||!Here()){StopGroundFx();return;} // (GROUND-FX-20261203: no dust or ember left burning)
 const double Dist=FVector2D(M->Player->Pos.X-Middle.X,M->Player->Pos.Z-Middle.Z).Size();
 StepGroundFx(Dt); // GROUND-FX-20261203
 // HIVE-MARK3-20261203 (s47.hive.MarkRest): the marks laid as the Hive's mark, come up to on foot with the lamp lit (6 m): seen
 if(CurMk.bShow&&bShown&&M->World&&S47HiveMark::RestOn())
 {
  const bool bHmLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->Intensity()>0;
  double HmNear=1e9;
  for(int32 I=0;I<Marks.Num()&&I<4;++I)
  {
   if(CurMk.Stage==S47HiveMark::EStage::Missing&&I==3)continue; // (the gap is nothing to see)
   if(const UStaticMeshComponent* HmC=Marks[I].Get()){const FVector HmP=S47Three::ToThree(HmC->GetComponentLocation());HmNear=FMath::Min(HmNear,FVector2D(M->Player->Pos.X-HmP.X,M->Player->Pos.Z-HmP.Z).Size());}
  }
  if(S47HiveMark::GroundSeen(HmNear,bHmLamp,!M->World->bDriving))S47HiveMark::NoteNoticed(S47HiveMark::EChannel::Ground,FS47FreeformSession::NightOf(M->Freeform->Clock()));
 }
 StepVisit(Dt,Dist);
 StepArrival(Dist);
 StepFigure(Dt,Dist);
 // Everything out here goes quiet first; a stretch at a time, so that it comes back on its own whatever ends this.
 if(VisitHushed())
 {
  HushIn-=Dt;
  if(HushIn<=0&&M->Audio->Night.IsValid()){HushIn=3;M->Audio->Night->Hush(5,.05,.8,3);}
 }
 else HushIn=0;
 // A lamp with a weak contact, while it lasts.
 if(Visit>=1&&Visit<=3&&M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(.25+.3*FMath::Abs(FMath::Sin(VisitAge*1.3)),TEXT("visit"));
 if(Dist>140||bField)return;
 SoundIn-=Dt;if(SoundIn>0)return;
 SoundIn=FMath::FRandRange(22.f,48.f);
 // From the place itself: it gets louder and turns with the listener, it never follows them.
 const float Side=FMath::FRandRange(-6.f,6.f);
 M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.3f,.At=Middle+FVector(Side,1,-Side)});
}

double FS47FarmSite::VisitBodyDistance() const
{
 if(!M||!M->Player)return -1;
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 if(bBodyOut)return FVector::Dist(BodyAt,Feet);
 if(M->Night&&M->Night->Glimpses){const auto V=M->Night->Glimpses->Individuals();if(!V.IsEmpty())return FVector::Dist(V[0].Pos,Feet);}
 return -1;
}

UPrimitiveComponent* FS47FarmSite::VisitPhotoBody() const
{
 // D48-20261110: the crab or the tall one, only while it is out and actually drawn (the small ones are the glimpses' own bodies).
 if(!bBodyOut||!VisitBody||!VisitBody->Rendered())return nullptr;
 return VisitBody->Creature.Mesh.Get();
}
bool FS47FarmSite::HiveMarkAt(int32 I,FVector& OutThree) const
{
 if(I<0||I>=4||!bGrUsed[I]||!Marks.IsValidIndex(I))return false;
 const UStaticMeshComponent* C=Marks[I].Get();
 if(!C||!C->IsRegistered())return false;
 OutThree=S47Three::ToThree(C->GetComponentLocation());
 return true;
}
void FS47FarmSite::PhotoDecalMarks(TArray<FBox>& OutBoxes,TArray<const UPrimitiveComponent*>& OutParts) const
{
 const bool bOn=S47HiveMark::PhotoDecalMarksOn();
 for(int32 I=0;I<4;++I)
 {
  if(!S47HiveMark::PhotoDecalCounts(bOn,bShown,Gfx.bFxUsed[I])||!Marks.IsValidIndex(I)||!Gfx.FxPrint.IsValidIndex(I))continue;
  const UStaticMeshComponent* C=Marks[I].Get();const UDecalComponent* D=Gfx.FxPrint[I].Get();
  if(!C||!D||!D->IsRegistered()||!D->IsVisible())continue;
  OutBoxes.Add(S47HiveMark::PhotoDecalBox(C->GetComponentLocation(),D->DecalSize.Y*.85)); // (the print's rim, inside the decal's box)
  OutParts.Add(C); // (its hidden wall: the decal is no primitive; the sight line may end on it)
 }
}
TArray<UPrimitiveComponent*> FS47FarmSite::PhotoMarks() const
{
 TArray<UPrimitiveComponent*> Out;
 for(const auto& C:Marks)if(UStaticMeshComponent* P=C.Get())if(P->IsRegistered()&&P->IsVisible()&&!P->bHiddenInGame)Out.Add(P);
 return Out;
}

bool FS47FarmSite::PutBody(const FVector& Near)
{
 if(!M||!M->Web||!M->Player)return false;
 const bool bTall=VisitWho==2;
 TSharedPtr<FS47PaleBody>& Own=bTall?TallBody:CrabBody;
 if(!Own)
 {
  Own=MakeShared<FS47PaleBody>();Own->CreatureAsset=bTall?S47KindBody::Tall:S47KindBody::Crab;
  if(bTall)Own->Style=ES47PaleStyle::Tall;
 }
 if(!Own->bBuilt&&!Own->Build(M->Web.Get(),TEXT("#root"),bTall?TEXT("SiteVisitTall"):TEXT("SiteVisitCrab")))return false;
 if(!Own->Creature.Ready())return false;
 // Whatever was out goes first, by its own kind, before this one takes over.
 HideBody();
 VisitBody=Own;BodyKind=VisitWho;
 // SCEN-WATERTANK-20261121: the planned visit's own spot first: once it is out of the player's view (or the warning has run long)
 if(bPlanBegan&&bPlanAtSpot&&PlanNow.Who>=0)
 {
  FVector At=PlanSpot;At.Y=GroundAt(At.X,Near.Y,At.Z);
  const FVector2D Fwd(-FMath::Sin(M->Player->Yaw),-FMath::Cos(M->Player->Yaw)),To2(At.X-Near.X,At.Z-Near.Z);
  const bool bInView=To2.Size()>1&&FVector2D::DotProduct(Fwd,To2/To2.Size())>FMath::Cos(FMath::DegreesToRadians(50.));
  if(bInView&&VisitAge<PlannedPopAfter)return false;
  BodyAt=At;BodyYaw=FMath::Atan2(Near.Z-At.Z,Near.X-At.X);BodyClock=0;bBodyOut=true;
  UE_LOG(LogTemp,Display,TEXT("S47: planned visit: the body is out at its place, %.0f m off%s"),To2.Size(),bInView?TEXT(" (in view: the warning ran long)"):TEXT(""));
  return true;
 }
 // Always out of the view, so nothing pops in, and with a clear line once the player turns. The tall one stands far
 // off in the open, to be seen across the ground; the crab starts nearer, low. As far as the land allows.
 const FVector Eye=Near+FVector(0,1.6,0);
 const double Head=bTall?1.7:.5;
 // SCEN-ARROYO-20261121: the planned low one starts further off and to one side of the view, so it is seen coming (S47Arroyo.h)
 const bool bStaged=PlanNow.bStages&&bPlanBegan&&!bTall;
 const TArray<double> Far=bTall?TArray<double>{58.,44.,30.,18.}:bStaged?TArray<double>{FS47Arroyo::StartM,FS47Arroyo::StartM-6.,FS47Arroyo::StartM-12.,14.}:TArray<double>{20.,14.,10.};
 const TArray<double> Turns=bStaged?TArray<double>{.7,-.7,1.2,-1.2,double(PI)}:TArray<double>{double(PI),2.4,-2.4,1.7,-1.7};
 for(const double Dist:Far)for(const double Turn:Turns)
 {
  const double Yaw=M->Player->Yaw+Turn;
  FVector At=Near+FVector(-FMath::Sin(Yaw)*Dist,0,-FMath::Cos(Yaw)*Dist);
  // On the ground there, not on a roof over it.
  At.Y=GroundAt(At.X,Near.Y,At.Z);
  if(At.Y>Near.Y+3||At.Y<Near.Y-5)continue;
  FHitResult Block;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47SiteBodySight),true);
  if(M->Web->GetWorld()->LineTraceSingleByChannel(Block,S47Three::ToUE(Eye),S47Three::ToUE(At+FVector(0,Head,0)),ECC_Visibility,Q))continue;
  BodyAt=At;BodyYaw=FMath::Atan2(Near.Z-At.Z,Near.X-At.X);BodyClock=0;bBodyOut=true;return true;
 }
 return false;
}

ES47Clip FS47FarmSite::VisitClipNow() const
{
 return bBodyOut&&VisitBody&&VisitBody->Creature.ClipMotion?VisitBody->Creature.ClipMotion->Playing():ES47Clip::Num;
}

double FS47FarmSite::VisitHeadHeight() const
{
 if(!bBodyOut||!VisitBody)return -1;
 auto* Skin=VisitBody->Creature.Mesh.Get();if(!Skin)return -1;
 return S47Three::ToThree(Skin->GetBoneLocationByName(TEXT("head"),EBoneSpaces::WorldSpace)).Y-BodyAt.Y;
}

void FS47FarmSite::StepBody(double Dt,double Speed)
{
 if(!bBodyOut||!VisitBody||!M||!M->Player||!M->Web)return;
 BodyClock+=Dt;
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 // Held by a lamp or a sound: it faces that, and its only way of moving is back from it.
 const bool bHeldNow=Attention.Holding();
 // (IDLE-LURE: at the truck it looks where it goes, or at the truck; FIELD-CHASE-20261114: else where its chase takes it, which is the
 // player only while it sees or hears them)
 const FVector FaceAt=bHeldNow?Attention.LookAt():LureFace?*LureFace:ChaseGoal?*ChaseGoal:Feet;
 if(bHeldNow)Speed=Attention.BackSpeed();
 const double Face=FMath::Atan2(FaceAt.Z-BodyAt.Z,FaceAt.X-BodyAt.X);
 // ANCHOR-FARM-20261203 (S47FarmAnchors.h, s47.anchor.Farm, farm:lamp_edge): begun in StepVisit as the body came out, the Pale One stands
 // at the edge of the lamp's light for LampWaitS, watched or not (Speed 0, its body unturned). Only its head turns, only while the player
 // is not looking (S47Gaze: within 35 degrees, a clear line to its feet, back or head), and only toward what it perceives: the lamp held
 // on it, its owner's reading, its chase's goal (the player only while it sees or hears them), never the player's true place. Then, in
 // a moment it is not looked at, the visit goes on with its own pace (the head blends back, ApplyCrab below). The stillness rule's break
 // ends it at once. Its one gaze line as it lets go (or LampEdgeDrop).
 if(bLampEdgeOn&&(VisitWho!=1||RuleBreak.Active()))LampEdgeDrop();
 if(bLampEdgeOn)
 {
  Speed=0;
  LampEdgeT+=Dt;
  const FVector EdgeEye=M->Player->EyeUE(),EdgeFwd=M->Player->ForwardUE();
  const FVector EdgePts[]={S47Three::ToUE(BodyAt+FVector(0,.15,0)),S47Three::ToUE(BodyAt+FVector(0,.45,0)),S47Three::ToUE(BodyAt+FVector(0,.8,0))}; // its feet, its back, its head (low, on all fours)
  TArray<UPrimitiveComponent*,TInlineAllocator<16>> EdgeIgnore;
  for(const auto& EdgePart:VisitBody->All)if(UStaticMeshComponent* EdgeC=EdgePart.Get())EdgeIgnore.Add(EdgeC);
  if(UPoseableMeshComponent* EdgeSkin=VisitBody->Creature.Mesh.Get())EdgeIgnore.Add(EdgeSkin);
  const AS47Web* EdgeWeb=M->Web;
  S47Gaze::FSight EdgeSight=S47Gaze::Sees(EdgeEye,EdgeFwd,EdgePts,S47Gaze::GlanceDeg,6000.,
   [EdgeWeb,&EdgeIgnore](const FVector& GFrom,const FVector& GTo){return S47Gaze::ClearTo(EdgeWeb,GFrom,GTo,EdgeIgnore,40.);});
  EdgeSight.Dist/=100.; // the log's metres
  const bool bEdgeIndoors=S47FarmAnchors::PlayerIndoors(M);
  if(bEdgeIndoors)EdgeSight.bClear=false; // (ANCHOR-FIX4: an outdoor anchor: not seen from indoors)
  if(S47Gaze::FWatcher* EdgeGaze=S47Gaze::Find(TEXT("farm:lamp_edge")))
  {
   EdgeGaze->Tick(Dt,EdgeSight);
   S47PhotoGaze::Stands(EdgeGaze->Id,EdgeGaze->Night,EdgePts,6000.,40.,EdgeIgnore,bEdgeIndoors); // PHOTO-GAZE-20261203: it stands for the camera too
  }
  // What it perceives, as its face would follow it (FaceAt's rule above, without its last resort, the player's true feet)
  const TOptional<FVector> EdgeSense=bHeldNow?TOptional<FVector>(Attention.LookAt()):PaleOwned()&&PaleKnow.bHas?TOptional<FVector>(PaleKnow.At):ChaseGoal;
  S47FarmAnchors::FLampIn EdgeIn;
  EdgeIn.bWatched=EdgeSight.bClear&&EdgeSight.OffDeg<=S47Gaze::GlanceDeg;
  EdgeIn.bPerceives=EdgeSense.IsSet();
  const S47FarmAnchors::FLampDo EdgeDo=S47FarmAnchors::LampStep(EdgeIn);
  Speed=EdgeDo.Speed;
  if(EdgeDo.bHeadFollows&&EdgeSense)
  {
   const double EdgeTurn=S47FarmAnchors::LampHeadRate*Dt;
   LampEdgeHead+=FMath::Clamp(FMath::UnwindRadians(FMath::Atan2(EdgeSense->Z-BodyAt.Z,EdgeSense->X-BodyAt.X)-LampEdgeHead),-EdgeTurn,EdgeTurn);
  }
  if(LampEdgeT>=S47FarmAnchors::LampWaitS&&!EdgeIn.bWatched)
  {
   UE_LOG(LogTemp,Display,TEXT("S47: anchor farm:lamp_edge: the pale one leaves the lamp's edge after %.0f s, %.0f m off: the visit goes on"),LampEdgeT,FVector::Dist(BodyAt,Feet));
   LampEdgeDrop();LampEdgeBlend=S47FarmAnchors::LampHeadBlendS;
  }
 }
 // (ALIEN-OWNER-20261123: the Pale One listening keeps its body still and turns only its head, below)
 if(!((VisitWho==1||VisitWho==2)&&RuleBreak.Facing())&&!(PaleOwned()&&Pale.Listening())&&!bLampEdgeOn)BodyYaw+=FMath::UnwindRadians(Face-BodyYaw)*FMath::Min(1.,Dt*2.5); // (N1110-6: stopped, it faces away until it turns)
 // EVIDENCE-DOSSIER slice 2: what the lamp does to this one, once in the game, kept beside the two rules and tagged like them. Only
 // when it was seen in the lamp (the attention's Watch, rendered): stopped dead in the first of the light.
 const auto TallFrozeRecord=[this]
 {
  if(!M->Freeform)return;
  if(!M->Freeform->HasFinding(TEXT("rule-tall-froze")))M->Freeform->RecordEvidence(TEXT("rule-tall-froze"),FString::Printf(TEXT("%s. Something tall, out past where I stood. The moment my lamp found it, it stopped dead in the middle of a step, and it stood like that while the light was on it."),*S47Script::PlayerClock(M->Freeform->Clock()))); // REVIEW (dossier slice 2): never a :47
  M->Freeform->TagEvidence(TEXT("rule-tall-froze"),S47Dossier::EKind::Tall,S47Dossier::EType::Lamp);
 };
 if(TallOwned())
 {
  // ALIEN-OWNER-20261123 (S47TallOne.h): the Tall One's waits and holds are its owner's, from what it knows this frame (TallKnow, read
  // in StepVisit): its long turns, its seat, the freeze in the first lamp, the finger in a lamp close by.
  const auto& Clips=VisitBody->Creature.Clips;
  FS47TallOne::FBodyIn In;
  In.Clock=BodyClock;In.Pace=Speed;
  In.bLampOnIt=Attention.Doing()==FS47VisitAttention::EDo::Watch;In.bDrawn=VisitBody->Rendered();
  In.bFreezeClip=Clips&&Clips->Has(ES47Clip::Freeze);In.FreezeSeconds=In.bFreezeClip?Clips->Seconds(ES47Clip::Freeze):0.;
  In.bShhClip=Clips&&Clips->Has(ES47Clip::Shh);In.ShhSeconds=In.bShhClip?Clips->Seconds(ES47Clip::Shh):0.;
  In.bPlannedSit=bPlanBegan&&PlanNow.bSits&&PlanNow.Who>=0;In.RiseM=PlanNow.RiseM; // SCEN-WATERTANK-20261121: a planned sitter's own RiseM
  const FS47TallOne::FBodyDo Do=Tall.StepBody(Dt,TallKnow,In);
  VisitBody->Stand=Do.Stand;Speed=Do.Pace;
  const double TrueM=FVector::Dist(BodyAt,Feet); // (for the log and the player's thought only)
  if(Do.bSits&&!bSatLogged){bSatLogged=true;UE_LOG(LogTemp,Display,TEXT("S47: site visit: the tall one sits, %.0f m off"),TrueM);}
  if(Do.bRose)
  {
   UE_LOG(LogTemp,Display,TEXT("S47: site visit: the tall one gets up, %.0f m off: %s"),TrueM,Do.bRoseKnowing?(TallKnow.bHas?TEXT("it has the player in sight or in its lamp"):TEXT("it heard something near")):TEXT("its wait is over"));
   // Theatrical: up because it noticed the player, it is plain why: its weight shifts (the low sound FS47MissionTank gives a planned
   // sitter's rise, synthesised) and, seen, the player's thought (a planned sitter's rise is the mission's own, FS47MissionTank)
   if(Do.bRoseKnowing&&!In.bPlannedSit&&FS47TallOne::SayOn())
   {
    if(M->Audio){M->Audio->Beep(34.f,1.6f,.26f,0,TEXT("sine"));M->Audio->Beep(51.f,.7f,.10f,.25f,TEXT("sine"));}
    if(M->UI&&VisitBody->Rendered())M->UI->Thought(S47SetsQuiet::Say(TallKnow.bHas?TEXT("It is getting up. It knows I am here."):TEXT("It heard that. It is getting up.")),4.f);
   }
  }
  if(Do.bFroze){UE_LOG(LogTemp,Display,TEXT("S47: site visit: the tall one freezes in the lamp, %.0f m off"),TrueM);TallFrozeRecord();}
  if(Do.bShh)UE_LOG(LogTemp,Display,TEXT("S47: site visit: the tall one puts a finger to its mouth, %.0f m off"),TrueM);
 }
 else if(VisitWho==2)
 {
  // Far off it watches, looks about, and waits, in long turns. Held in a lamp close by, and only when it is really seen, it
  // may once a visit, and not often, put a finger to its mouth. It stands for as long as that takes.
  const double Turn=FMath::Fmod(BodyClock,34.);
  VisitBody->Stand=Turn<13?ES47Clip::Observe:Turn<26?ES47Clip::LookAround:ES47Clip::Idle;
  // Some visits it sits while it lets itself be found, facing the player, too far off for a lamp to show there is nothing
  // under it. Once up it stays up, however far the player then goes.
  // SCEN-WATERTANK-20261121 (d162, Tom: «noe som faktisk synes»): a planned sitter keeps its seat to its own RiseM, inside the lamp's reach
  bSitsFar=bSitsFar&&Speed<=0&&FVector::Dist(BodyAt,Feet)>=(bPlanBegan&&PlanNow.bSits&&PlanNow.Who>=0?PlanNow.RiseM:SitBeyond);
  if(bSitsFar)
  {
   VisitBody->Stand=ES47Clip::Sit;
   if(!bSatLogged){bSatLogged=true;UE_LOG(LogTemp,Display,TEXT("S47: site visit: the tall one sits, %.0f m off"),FVector::Dist(BodyAt,Feet));}
  }
  // The first time a lamp finds it, it stops dead for the length of that, whatever it was doing.
  FreezeLeft=FMath::Max(0.,FreezeLeft-Dt);
  if(!bFreezeTried&&!bSitsFar&&ShhLeft<=0&&Attention.Doing()==FS47VisitAttention::EDo::Watch&&VisitBody->Rendered()&&VisitBody->Creature.Clips&&VisitBody->Creature.Clips->Has(ES47Clip::Freeze))
  {
   bFreezeTried=true;FreezeLeft=VisitBody->Creature.Clips->Seconds(ES47Clip::Freeze);
   UE_LOG(LogTemp,Display,TEXT("S47: site visit: the tall one freezes in the lamp, %.0f m off"),FVector::Dist(BodyAt,Feet));
   TallFrozeRecord();
  }
  ShhLeft=FMath::Max(0.,ShhLeft-Dt);
  if(!bShhTried&&FreezeLeft<=0&&Attention.Doing()==FS47VisitAttention::EDo::Watch&&FVector::Dist(BodyAt,Feet)<ShhWithin&&VisitBody->Rendered()&&VisitBody->Creature.Clips&&VisitBody->Creature.Clips->Has(ES47Clip::Shh))
  {
   bShhTried=true;
   if(FMath::FRand()<.4f)ShhLeft=VisitBody->Creature.Clips->Seconds(ES47Clip::Shh);
  }
  if(ShhLeft>0||FreezeLeft>0)Speed=0;
 }
 // D45-20261110: walking at the player and near, not held back by a lamp: the music hears that as being come at (FS47FieldRadio).
 bBodyComing=Speed>0&&!bHeldNow&&!LureGoal.IsSet()&&FVector::Dist(BodyAt,Feet)<13.&&Chase.Phase()!=FS47FieldChase::EPhase::Lost; // (FIELD-CHASE: not going away)
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47SiteBodyWay),true);
 for(const auto& Part:VisitBody->All)if(auto* C=Part.Get())Q.AddIgnoredComponent(C);
 // Straight for the player, a little round what is in the way. Walls hold it, and doors give time.
 if(Speed>0)for(const double Off:{0.,.8,-.8,1.5,-1.5})
 {
  const double Y=BodyYaw+Off;const FVector Dir=FVector(FMath::Cos(Y),0,FMath::Sin(Y))*(bHeldNow?-1.:1.);
  FHitResult Hit;
  const FVector A=BodyAt+FVector(0,.55,0);
  if(M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(A),S47Three::ToUE(A+Dir*.6),ECC_Visibility,Q))continue;
  BodyAt+=Dir*Speed*Dt;break;
 }
 FHitResult Floor;
 if(M->Web->GetWorld()->LineTraceSingleByChannel(Floor,S47Three::ToUE(BodyAt+FVector(0,1.5,0)),S47Three::ToUE(BodyAt-FVector(0,3,0)),ECC_Visibility,Q))
  BodyAt.Y=FMath::FInterpTo(BodyAt.Y,S47Three::ToThree(Floor.ImpactPoint).Y,Dt,12.);
 VisitBody->Act=TallShhLeft()>0?ES47Clip::Shh:TallFreezeLeft()>0?ES47Clip::Freeze:ES47Clip::Num; // (ALIEN-OWNER-20261123: the owner's, for its Tall One)
 // SCEN-ARROYO-20261121: lowered before each sprint, plainly (FS47Arroyo::StageLow)
 const double Crouch=PlanNow.bStages&&bPlanBegan&&VisitWho==1&&BodyClock>=1.6?FS47Arroyo::StageLow(BodyClock-1.6)*FS47Arroyo::CrouchM:0.;
 // ALIEN-OWNER-20261123 (S47PaleOne.h): listening, its head turns one way and the other off its still body (FS47PaleOne::FBodyDo::HeadOff)
 // (ANCHOR-FARM-20261203: at the lamp's edge its head is LampEdgeHead; let go, it blends back to its usual head over LampHeadBlendS)
 double CrabHead=PaleOwned()&&Pale.Listening()?BodyYaw+PaleDo.HeadOff:Face;
 if(bLampEdgeOn)CrabHead=LampEdgeHead;
 else if(LampEdgeBlend>0)
 {
  LampEdgeBlend=FMath::Max(0.,LampEdgeBlend-Dt);
  CrabHead=LampEdgeHead+FMath::UnwindRadians(CrabHead-LampEdgeHead)*(1.-LampEdgeBlend/S47FarmAnchors::LampHeadBlendS);
 }
 if(VisitWho==1)VisitBody->ApplyCrab(true,BodyAt-FVector(0,Crouch,0),BodyYaw,CrabHead,BodyClock,BodyClock/1.6,Speed>2.);
 else VisitBody->Apply(true,BodyAt,BodyYaw,Face,Speed>0?.85:0.,BodyClock*3,BodyClock,FS47PaleBody::EPose::Walk);
 {const bool bSeenBefore=bVisitSeen;bVisitSeen|=VisitBody->Rendered();if(!bSeenBefore&&bVisitSeen&&!bTestNoticed)FS47Happenings::TellOther(M,TEXT("visit"),Place);} // M1-MEASURE-20261113
}

void FS47FarmSite::HideBody()
{
 if(VisitBody&&VisitBody->bBuilt&&bBodyOut)
 {
  if(BodyKind==1)VisitBody->ApplyCrab(false,BodyAt,BodyYaw,BodyYaw,BodyClock,1,false);
  else VisitBody->Apply(false,BodyAt,BodyYaw,BodyYaw,0,0,BodyClock,FS47PaleBody::EPose::Walk);
 }
 bBodyOut=false;bBodyComing=false;
}

void FS47FarmSite::StepVisit(double Dt,double Dist)
{
 auto G=M->Night?M->Night->Glimpses:TSharedPtr<FS47Glimpses>();if(!G||!M->World)return;
 auto Tk=M->Freeform->Taken;if(!Tk)return;
 const bool bDriving=M->World->bDriving;
 // In the truck with the engine dead is not away: the visit goes on round it until the key turns. Nothing reaches into
 // the cab, though, so a stalled truck is frightening, and safe.
 const bool bAway=bDriving&&!M->World->Trouble.WantsKey();
 if(Visit==0)
 {
  // Only after dark, on foot and when it has stood about here a while; nothing else may be going on.
  const bool bDark=M->Life&&M->Life->Sky.IsValid()&&M->Life->Sky->DaylightGame<.1;
  // Something at a door indoors counts too: it goes first, and this waits its turn.
  // WEEKLY-CASE-20261109: nor the week's case, from its call at ten to two to its end (an ordinary visit would start on top of it).
  // LOOP-R13B-20261117: either case, from its slip hour on its night (FS47WeekCase::WeekCaseNightHolds).
  const bool bQuiet=M->Freeform->Director&&M->Freeform->Director->ActiveEvent().IsEmpty()&&G->Individuals().IsEmpty()&&!Tk->Busy()&&!(M->Freeform->IndoorDread&&M->Freeform->IndoorDread->DoorActive())&&!FS47WeekCase::WeekCaseNightHolds(M);
  const double Clock=M->Freeform->Clock();
  // Parked with a spotlight on, they know about it from further off.
  const bool bLampOut=bDriving&&M->Freeform->TruckLamp&&M->Freeform->TruckLamp->On()&&M->World->CabDrive()&&FMath::Abs(M->World->CabDrive()->Speed)<.5;
  VisitDwell=(bLampOut?Dist<130:Dist<55&&!bDriving)&&bDark&&bQuiet&&Hours(Clock)&&Clock>=CalmUntil&&!M->ModalOpen()?VisitDwell+Dt:0;
  if(VisitDwell<12)return;
  ForcedFor(FS47FreeformSession::NightOf(Clock));
  if(M->Rhythm&&!M->Rhythm->Allow(TEXT("site_visit"),NAME_None,bSiteForced))return;
  bSiteForced=false;
  if(M->Rhythm)M->Rhythm->Began(TEXT("site_visit"));
  const bool bNaturalWho=TestRoll<0;const float Roll=TestRoll>=0?TestRoll:FMath::FRand();TestRoll=-1;
  Visit=1;VisitUntil=0;VisitAge=0;bVisitSeen=false;bVisitTaken=false;VisitWho=PickWho(GroundKind(),FMath::Fmod(Clock,86400.)/3600.,Roll);
  // D48-20261110 (D46-17): the night's own kind leans on it (S47AlienKinds); a test's set roll keeps the kind it asked for.
  if(PlanNow.Who>=0){VisitWho=PlanNow.Who;bPlanBegan=true;bPlanHigh=bPlanBroke=false;PlanHighFor=0;} // SCEN-ARROYO-20261121: the mission's own
  else if(bNaturalWho){const int32 WhoNight=FS47FreeformSession::NightOf(Clock);VisitWho=S47AlienKinds::LeanVisit(VisitWho,S47AlienKinds::NightLean(M->Freeform->Seed(),WhoNight),FMath::Fmod(Clock,86400.)/3600.,FS47NightRhythm::Roll(M->Freeform->Seed(),WhoNight,0x4c45414eu),S47AlienKinds::LeanShareOn(WhoNight));} // SCEN-ARROYO-20261121
  UE_LOG(LogTemp,Display,TEXT("S47: site visit begins at %s, kind %d"),*Place,VisitWho);
  if(M->Freeform->EventPlaces){M->Freeform->EventPlaces->Used(Place,TEXT("site_visit"));FS47EventPlaces::LogPick(TEXT("site_visit"),PlaceOnList(),FString::Printf(TEXT("kind %d"),VisitWho));}
 }
 if(Visit<1||Visit>3)return;
 if(M->ModalOpen())return;
 if(Here())S47Felt::Claim(M,S47Felt::VisitOwner,HuntFelt); // HORROR-LADDER-20261202 (s47.felt.OneLadder): the visit owns the one ladder here
 const ES47Taker Who=VisitWho==1?ES47Taker::Crab:VisitWho==2?ES47Taker::Tall:ES47Taker::Roswell;
 // FELT-0212 (s47.farm.HuntFelt): the light coming for the player at a visit, the nearest contact there is, hits the hands and the view
 {const bool bTkNow=Tk->Busy();if(bTkNow&&!bTakeFeltWas&&HuntFeltOn()){S47Rumble::Pulse(M,.95f,1.2f,S47Rumble::Thump);S47Felt::Shake(M,.4);}bTakeFeltWas=bTkNow;}
 // Taken: all else waits, and when they are back, it is over.
 if(Tk->Stage()==FS47Taken::EStage::Lift||Tk->Stage()==FS47Taken::EStage::Away){bVisitTaken=true;HideBody();LetAttentionGo();if(!G->Individuals().IsEmpty())G->DevClear();return;}
 if(bVisitTaken){EndVisit(true);return;}
 const bool bFirst=VisitAge<=0;VisitAge+=Dt;
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 // Under a roof it starts overhead, also when they have only just run in there.
 // Twice at most: when the light has given up on one window, it tries another.
 if(bFirst)
 {
  bShhTried=false;ShhLeft=0;bFreezeTried=false;FreezeLeft=0;bSatLogged=false;bFlashHeld=false;
  // ALIEN-OWNER-20261123: the Tall One's owner for the whole visit, or the old reads (s47.alien.TallOwner 0); drawn to where the player
  // stands as the visit begins (what the visit was told), not where they will stand when it comes out
  bTallOwned=VisitWho==2&&FS47TallOne::On();
  const int32 VisitNight=FS47FreeformSession::NightOf(M->Freeform->Clock());
  const int32 VisitSeed=M->Freeform->Seed();
  const int32 PlaceHash=int32(FCrc::StrCrc32(*PlaceId()));
  // (ALIEN-PROFILE-20261123: an owned Tall One's chance to sit is its card's, s47.alien.Profiles; the same .5)
  bSitsFar=(bPlanBegan&&PlanNow.bSits)||(SitRoll>=0?SitRoll:S47NightTally::Draw(VisitNight,S47NightTally::SaltOf(0x46535354u,PlaceHash),VisitSeed))<(bTallOwned?FS47TallOne::Numbers().Tall.SitChance:SitChance);SitRoll=-1; // SCEN-WATERTANK-20261121: the planned one sits first
  Tall.BeginVisit(bSitsFar);TallHolds=false;TallKnow=FS47TallOne::FKnow();TallDrawn=Feet;bTallSaidUnseen=false;
  if(VisitWho==2)UE_LOG(LogTemp,Display,TEXT("S47: site visit: the tall one's decisions are %s"),bTallOwned?TEXT("its owner's (FS47TallOne)"):TEXT("the site's old reads (s47.alien.TallOwner 0)"));
  // ALIEN-OWNER-20261123 (S47PaleOne.h): the Pale One's owner for the whole visit, or the old reads (s47.alien.PaleOwner 0); drawn, as the
  // Tall One is, to where the player stands as the visit begins (what the visit was told)
  bPaleOwned=VisitWho==1&&FS47PaleOne::On();Pale.BeginVisit();PaleKnow=FS47PaleOne::FKnow();PaleDo=FS47PaleOne::FBodyDo();PaleDrawn=Feet;bPaleSaidListen=false;
  if(VisitWho==1)UE_LOG(LogTemp,Display,TEXT("S47: site visit: the pale one's decisions are %s"),bPaleOwned?TEXT("its owner's (FS47PaleOne)"):TEXT("the site's old reads (s47.alien.PaleOwner 0)"));
  // ANCHOR-FARM-20261203 (S47FarmAnchors.h, s47.anchor.Farm): farm:lamp_edge for this visit's Pale One: a visit already let through by
  // its own gates, at a place of the farm's, the player on the anchor's Seat, not a planned visit, the anchor free tonight (StepBody)
  LampEdgeDrop();bLampEdgeStage=false;LampEdgeT=0;LampEdgeBlend=0;
  if(VisitWho==1&&!(bPlanBegan&&PlanNow.Who>=0)&&S47FarmAnchors::On()&&M->Freeform->EventPlaces&&M->Web)
  {
   const FS47EventPlace* EdgePlace=M->Freeform->EventPlaces->Find(PlaceId());
   const S47FarmAnchors::FAnchor EdgeA=S47FarmAnchors::Get(S47FarmAnchors::EAnchor::LampEdge);
   double EdgeRx=0,EdgeRz=0;
   if(EdgePlace&&EdgePlace->Region==TEXT("farm")&&S47OpenLand::RoadOf(M->Web->Area(),Feet.X,Feet.Z,EdgeRx,EdgeRz)&&S47FarmAnchors::OnSeat(EdgeA,EdgeRx,EdgeRz)&&!S47FarmAnchors::PlayerIndoors(M)
    &&S47FarmAnchors::Free(S47FarmAnchors::EAnchor::LampEdge,M->Freeform->Seed(),FS47FreeformSession::NightOf(M->Freeform->Clock())))
   {
    bLampEdge=true;
    if(EdgeA.bStage){bLampEdgeStage=true;const FVector EdgeSt=S47OpenLand::FromRoad(M->Web->Area(),EdgeA.StageX,EdgeA.StageZ);LampEdgeStage=FVector(EdgeSt.X,GroundAt(EdgeSt.X,Feet.Y,EdgeSt.Z),EdgeSt.Z);}
   }
  }
  // ALIEN-PROFILE-20261123 (S47AlienProfile.h): the figure's card, as it is read this visit: its goal, its signature, its leans, its numbers
  if(VisitWho>=0&&VisitWho<=2)UE_LOG(LogTemp,Display,TEXT("S47: site visit: %s"),*S47AlienProfile::Describe(S47AlienProfile::OfVisit(VisitWho)));
  VisitRounds=0;VisitHunt=0;VisitPatience=120;HuntFelt=0;HuntFeltWait=0;HuntHushDue=-1;bHuntedVisit=false;RuleBreak.Reset();StillHeld=0;LetAttentionGo();Attention.Reset();EndLure();Lure.Reset();LureNoiseIn=0;bAttentionFeet=false;bWasDriving=bDriving;bWasRunning=false;bSawTurn=false;bSawSetTurn=false;
  RadioSeen=M->FieldRadio?M->FieldRadio->MessagesHeard():0;
  // FIELD-CHASE-20261114: nothing known yet; the body, when it comes, was drawn to where the player stands now.
  Chase.Reset(VisitWho,Feet);ChaseSignAge=-1e6;ChaseLostFor=0;ChaseSaidAt=-1e6;ChaseGoal.Reset();bSmallHunting=bSmallSearchSaid=bSmallGaveUp=bChaseRefused=false;
  // Sometimes the set speaks up while it is out there, whether the player wants it to or not.
  const float RadioChanceRoll=S47NightTally::Draw(VisitNight,S47NightTally::SaltOf(0x46535243u,PlaceHash),VisitSeed);
  const float RadioTimeRoll=S47NightTally::Draw(VisitNight,S47NightTally::SaltOf(0x46535254u,PlaceHash),VisitSeed);
  RadioIn=!bTestHoldHunt&&RadioChanceRoll<.35f?(10.f+RadioTimeRoll*20.f):-1.;
 }
 // D45-20261110 (Tom, d45: at the feed store the tall one never showed; he had stepped under the dock's roof and the light came for
 // him while it still stood 58 m off). The tall one and the crab must be out, past their first wait, and near before the light comes
 // over a roof: the tall one within 26 m (where it is on its feet), the crab within 14. The small ones come from cover, as before.
 // Shut in where no body can be put in sight at all (18 s of the visit and still none out), the light comes over the roof as it did.
 // ALIEN-OWNER-20261123: the Tall One's owner by where it knew the player last frame (TallKnow), not by the true distance.
 // ALIEN-OWNER-20261123 (S47PaleOne.h): the Pale One's the same way, by its owner (PaleKnow, last frame's).
 const bool bRoofNear=VisitWho==0||(bBodyOut&&BodyClock>=BodyWaitSeconds()&&(TallOwned()?FS47TallOne::RoofNear(TallKnow):PaleOwned()?FS47PaleOne::RoofNear(PaleKnow):FVector::Dist(BodyAt,Feet)<(VisitWho==2?SitBeyond:14.)))
  ||(Visit==1&&!bBodyOut&&VisitAge>=18.);
 // FIELD-CHASE-20261114 (review): a low or tall body out with its chase on brings the light only in a hunt that may take (the sign
 // stood three seconds, the player in sight): never after it looked and went, nor while it searches or goes away.
 const bool bChaseLetsLight=VisitWho==0||!bBodyOut||bTestHoldHunt||bTestNoticed||Chase.MayTake();
 // DARK-OUT-20261117: begun out in the county before SARO's full hour, it does not follow the player inside: going in ends it, nothing
 // taken (a developer's forced visit keeps its own way).
 const double RoofHour=FMath::Fmod(FMath::Max(0.,M->Freeform->Clock()),86400.)/3600.;const int32 RoofNight=FS47FreeformSession::NightOf(M->Freeform->Clock());
 // LOOP-R13A (10): the barn's own roof excepted (ArmBarn's marks: the payoff waits at its door and goes on inside it).
 const bool bInOwnBarn=bBarnArmed&&!bField&&Tk->Indoors()&&FVector2D::Distance(FVector2D(Feet.X,Feet.Z),FVector2D(Middle.X,Middle.Z))<BarnRoofM;
 if(!bTestNoticed&&!bTestHoldHunt&&!bDriving&&!Tk->Busy()&&!S47NightTiers::Allows(ES47Allowed::Full,RoofHour,RoofNight)&&RoofEnds(RoofHour,RoofNight,Tk->Indoors(),bDriving,bInOwnBarn))
 {
  UE_LOG(LogTemp,Display,TEXT("S47: site visit: the player went under a roof before the full hour there, it is over"));EndVisit(false);return;
 }
 const bool bTakeNow=VisitRounds<2&&!bDriving&&!Tk->Busy()&&bRoofNear&&bChaseLetsLight&&!RuleBreak.Active()&&FMath::Fmod(VisitAge,1.)<=Dt&&Tk->Indoors();
 // LOOP-R13A (10): no take under a roof before SARO's full hour, the barn's either: the light comes to its door and goes, nothing taken.
 if(bTakeNow&&!bTestNoticed&&!bTestHoldHunt&&BarnStopsTake(RoofHour,RoofNight,bInOwnBarn))
 {
  UE_LOG(LogTemp,Display,TEXT("S47: site visit: the light stops at the barn's door before the full hour, nothing taken, it is over"));EndVisit(false);return;
 }
 if(bTakeNow&&Tk->Begin(Who,Title))++VisitRounds; // (N1110-6: not while it is breaking the rule: going inside is the way out)
 if(Visit==1)
 {
  // The warning: the sound of the place, now close, and any radio breaking up. Time enough to go.
  if(bFirst)
  {
   M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.55f,.At=FVector(M->Player->Pos.X,M->Player->FloorY+1,M->Player->Pos.Z-8)});
   if(HuntFeltOn())S47Rumble::Pulse(M,.4f,.9f,S47Rumble::Low); // FELT-0212: the visit's arrival in the hands as the place's noise comes close
   // The truck will not start now, the first time it is tried.
   M->World->bKeyStall=true;bStallSet=true;
   WarnAnimals(); // EVIDENCE-DOSSIER slice 2: the animals first, by who comes
  }
  StepAnimals(bAway);
  if(VisitAge<6)return;
  if(bAway||Dist>80){EndVisit(false);return;}
  // Out in the open there may be no cover for the small ones to come from. Something else comes instead.
  if(VisitWho==0&&bField&&VisitAge>12)
  {
   VisitWho=1;UE_LOG(LogTemp,Display,TEXT("S47: field visit: no cover near, the crab instead"));
   // ALIEN-OWNER-20261123: the low one that comes instead is the Pale One's owner's too (drawn where the visit began, PaleDrawn)
   bPaleOwned=FS47PaleOne::On();UE_LOG(LogTemp,Display,TEXT("S47: site visit: the pale one's decisions are %s"),bPaleOwned?TEXT("its owner's (FS47PaleOne)"):TEXT("the site's old reads (s47.alien.PaleOwner 0)"));
  }
  if(VisitWho==0)
  {
   if(FMath::Fmod(VisitAge,1.)>Dt)return; // tried about once a second
   if(G->ControlledSpawn(1,FS47RoswellBrain::EMode::Curious,false)>0){Visit=2;VisitAge=.001;UE_LOG(LogTemp,Display,TEXT("S47: site visit: a body came out of cover"));}
   else if(VisitAge>25){UE_LOG(LogTemp,Display,TEXT("S47: site visit: no cover to come from here"));EndVisit(false);}
   return;
  }
  // The tall one stands off, to be seen; the crab comes along the ground.
  if(FMath::Fmod(VisitAge,1.)>Dt)return;
  if(PutBody(Feet))
  {
   Visit=2;VisitAge=.001;UE_LOG(LogTemp,Display,TEXT("S47: site visit: kind %d is here, %.0f m off"),VisitWho,FVector::Dist(BodyAt,Feet));
   // FIELD-CHASE-20261114: it came for where the player stands; it knows them only once it sees or hears them (a test may say it has).
   // ALIEN-OWNER-20261123: the Tall One came for where the player stood as the visit began (TallDrawn: what it was told), and so did
   // the Pale One (PaleDrawn), but on a planned visit (SCEN-ARROYO's), staged by its mission, told where the player stands as it comes out.
   Chase.Reset(VisitWho,TallOwned()?TallDrawn:PaleOwned()&&!(bPlanBegan&&PlanNow.Who>=0)?PaleDrawn:Feet);
   if(bTestNoticed||(bTestSpotted&&ChaseAllowed()))
   {
    const auto Cue=Chase.Spot(Feet,bTestNoticed);
    if(Cue==FS47FieldChase::ECue::Began){Visit=3;ChaseSignAge=0;bHuntedVisit=true;ChaseNight=FS47FreeformSession::NightOf(M->Freeform->Clock());M->RequestAutosave();SayChase(Cue,FS47FieldChase::EBy::Sight,BodyAt);}
   }
  }
  else if(VisitAge>25){EndVisit(false);}
  return;
 }
 bool bNothingToGoOn=false;
 StepAttention(Dt,bDriving,bNothingToGoOn);
 // IDLE-LURE-20261112: the truck left running near it may draw the body away for a while (S47IdleLure.h).
 StepLure(Dt);
 // A lamp on it buys a moment. A player with the lamp out, standing still, gives it nothing to go on: no hunt comes of
 // that, and it lets go in half the time. Moving, or with the lamp on, it goes as it always has.
 // SNEAK-20261108: low, with the lamp out, it has less to go on while the player moves too (S47Sneak.h): slower, not stopped.
 const bool bLampLit=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->Intensity()>0;
 const double LowK=M->Player?M->Player->Sneak():0.;
 VisitHunt+=Attention.Holding()||bTestHoldHunt||bNothingToGoOn||Lure.Active()?0.:Dt*S47Sneak::HuntPace(LowK,bLampLit);
 VisitPatience-=Dt*(bNothingToGoOn&&!Tk->Busy()?2.:1.);
 if(VisitWho==0)
 {
  // D48-20261110 (D46-17): curious, they keep off and watch longer before they come (S47AlienKinds::FTemper::HuntAfter, was 22 s).
  // FIELD-CHASE-20261114: and only once one of them has really seen or heard the player (its brain's memory), and not a second time
  // tonight: then they keep curious, and lose interest sooner.
  ChaseSignAge+=Dt;
  // FELT-0212 (s47.farm.HuntFelt): their interest heard building, in steps, before the hunt
  if(Visit==2&&!bSmallHunting&&!bChaseRefused)
  {
   const auto V=G->Individuals();
   StepHuntFelt(Dt,VisitHunt/FMath::Max(1.,S47AlienKinds::Temper(ES47AlienKind::Roswell).HuntAfter),V.IsEmpty()?Middle:V[0].Pos,Feet);
  }
  if(Visit==2&&VisitHunt>S47AlienKinds::Temper(ES47AlienKind::Roswell).HuntAfter)
  {
   bool bPerceived=bTestNoticed;
   FVector KnownAt=Feet;
   for(const auto& I:G->Individuals())if(I.bMemory){bPerceived=true;KnownAt=I.Memory;break;}
   if(bPerceived&&(bTestNoticed||ChaseAllowed()))
   {
    const auto& T=FS47FieldChase::Temper(0);
    G->DevMode(FS47RoswellBrain::EMode::Hunt,bTestNoticed?0.:T.SearchSeconds,T.SearchRadius);Visit=3;VisitPatience=FMath::Max(VisitPatience,60.);bSmallHunting=true;
    UE_LOG(LogTemp,Display,TEXT("S47: site visit: it hunts now"));
    if(!bTestNoticed){ChaseSignAge=0;bHuntedVisit=true;ChaseNight=FS47FreeformSession::NightOf(M->Freeform->Clock());M->RequestAutosave();const auto V=G->Individuals();SayChase(FS47FieldChase::ECue::Began,FS47FieldChase::EBy::Sight,V.IsEmpty()?KnownAt:V[0].Pos);}
    else ChaseSignAge=1e6;
   }
   else if(bPerceived&&!bChaseRefused)
   {
    bChaseRefused=true;VisitPatience=FMath::Min(VisitPatience,20.);
    UE_LOG(LogTemp,Display,TEXT("S47: field chase: the small ones do not hunt tonight (night %d had its chase); they keep curious"),ChaseNight);
    WithdrawFelt(KnownAt,Feet); // FELT-0212: something withdraws, and it is felt
   }
  }
  // FIELD-CHASE-20261114: the signs of their hunt, read off their brains: looking where the player was, and letting them go.
  if(bSmallHunting&&!bTestNoticed)
  {
   const auto V=G->Individuals();
   bool bAnySearch=false,bAnyHunt=false,bAnyGaveUp=false;FVector SearchAt=Feet;
   for(const auto& I:V){if(I.Mode!=FS47RoswellBrain::EMode::Hunt)continue;if(I.State==FS47RoswellBrain::EState::Search&&I.bMemory){bAnySearch=true;SearchAt=I.Pos;}if(I.State==FS47RoswellBrain::EState::Hunt)bAnyHunt=true;if(I.GaveUps>0)bAnyGaveUp=true;}
   if(bAnySearch&&!bSmallSearchSaid&&ChaseSignAge>2){bSmallSearchSaid=true;SayChase(FS47FieldChase::ECue::Searching,FS47FieldChase::EBy::Sight,SearchAt);}
   if(bAnyHunt&&bSmallSearchSaid&&VisitAge-ChaseSaidAt>8){bSmallSearchSaid=false;SayChase(FS47FieldChase::ECue::Found,FS47FieldChase::EBy::Sight,V.IsEmpty()?Feet:V[0].Pos);}
   if(bAnyGaveUp&&!bSmallGaveUp&&!bAnyHunt)
   {
    bSmallGaveUp=true;bSmallHunting=false;SayChase(FS47FieldChase::ECue::GaveUp,FS47FieldChase::EBy::Sight,V.IsEmpty()?Feet:V[0].Pos);
    G->DevMode(FS47RoswellBrain::EMode::Curious);Visit=2;VisitHunt=0;VisitPatience=FMath::Min(VisitPatience,8.);HuntFelt=0;
   }
  }
  // N1110 (N1110-6): the rule, taught once: lamp off and still, and the small one loses the player and looks past (the field record is the proof it was learned)
  // ALIEN-OWNER-20261123 (S47SmallOne.h): taught only while none of them sees the player with its own eyes («it is looking past me» is
  // then true); s47.alien.SmallOwner 0: by the player's stillness alone, someone out
  bool bStillPasses=false;
  if(bNothingToGoOn&&Visit==2)
  {
   const auto V=G->Individuals();
   int32 Seeing=0;for(const auto& I:V)Seeing+=I.bSees?1:0;
   bStillPasses=FS47SmallOne::On()?FS47SmallOne::PassesStill(V.Num(),Seeing):!V.IsEmpty();
  }
  StillHeld=bStillPasses?StillHeld+Dt:0.;
  if(StillHeld>=5.&&M->Freeform&&!M->Freeform->HasFinding(TEXT("rule-still-held")))
  {
   if(M->UI)M->UI->Thought(TEXT("It has lost me. The lamp is off, I am standing still, and it is looking past me."),5.f);
   M->Freeform->RecordEvidence(TEXT("rule-still-held"),FString::Printf(TEXT("%s. A small one came near the place I stood. I had the lamp off and I kept still, and it looked past me. Lamp off, stand still, and the small ones pass."),*S47Script::PlayerClock(M->Freeform->Clock())));
   M->Freeform->TagEvidence(TEXT("rule-still-held"),S47Dossier::EKind::Small,S47Dossier::EType::Lamp); // EVIDENCE-DOSSIER: what the lamp does, in its file
   UE_LOG(LogTemp,Display,TEXT("S47: rule taught: lamp off and still, the small one passed"));
  }
  for(const auto& I:G->Individuals())
  {
   {const bool bSeenBefore=bVisitSeen;bVisitSeen|=I.bRendered;if(!bSeenBefore&&bVisitSeen&&!bTestNoticed)FS47Happenings::TellOther(M,TEXT("visit"),Place);} // M1-MEASURE-20261113
   // FIELD-CHASE-20261114: never without the sign first (their hunt's start was shown, a few seconds ago)
   if(I.State==FS47RoswellBrain::EState::Contact&&!bDriving&&ChaseSignAge>=FS47FieldChase::TakeAfterSign){G->DevClear();if(Tk->TakeNow(Who,Title))bVisitTaken=true;else EndVisit(false);return;} // CLOSE-ENCOUNTERS-20261118: refused by the gate, the scare ends there
  }
 }
 else
 {
  const double To=FVector::Dist(BodyAt,Feet);
  bool bArroyoSettling=false;
  // ALIEN-AI-CONTRACT-20261122 (review): what the body's own senses found this frame, read once (ChaseSees) and shared by the arroyo's
  // spot and the chase's step below; a test that counts the player noticed has them seen.
  bool bChaseSeen=bTestNoticed,bChaseSensed=false;TOptional<FVector> ChaseHeard;FS47FieldChase::EBy ChaseBy=FS47FieldChase::EBy::Sight;
  // N1110 (N1110-6): once in the game, from night 4 and after two, the Pale One does not pass the player who has learned to stand still in the dark
  // (S47RuleBreak.h): it stops, turns its head, and comes on at a walk. The record is the log and spends it.
  if((VisitWho==1||VisitWho==2)&&M->Freeform&&!Lure.Active()) // IDLE-LURE: not while it is at the truck. N1110 (pace): the Tall One may break the rule too, not only the crab
  {
   FS47RuleBreak::FIn Rule;
   const double Clock=M->Freeform->Clock();
   Rule.Night=FS47FreeformSession::NightOf(Clock);Rule.Hour=FMath::Fmod(Clock,86400.)/3600.;Rule.bPale=VisitWho==1;Rule.bTall=VisitWho==2;
   Rule.bLearned=M->Freeform->HasFinding(TEXT("rule-still-held"));Rule.bSpent=bRuleBrokenThisSession||M->Freeform->HasFinding(TEXT("rule-pale-broken"));
   if(PlanNow.bBreaksRule&&bPlanBegan){Rule.bLearned=true;Rule.bSpent=bPlanBroke;} // SCEN-ARROYO-20261121: this one never passes (once this visit)
   Rule.bStillDark=bNothingToGoOn;Rule.bInside=Tk->Indoors();Rule.Dist=To;Rule.bAwayOutdoors=M->Freeform->AwayOutdoorsNow(); // DARK-OUT-20261117
   bArroyoSettling=bPlanBegan&&PlanNow.bBreaksRule&&bBodyOut&&Rule.bStillDark&&FS47RuleBreak::Eligible(Rule);
   RuleBreak.Step(Dt,Rule);
   if(RuleBreak.TakeBroke())
   {
    bPlanBroke=true; // SCEN-ARROYO-20261121
    bRuleBrokenThisSession=true; // (spent for the session even if the finding cap refuses the record)
    if(M->UI)M->UI->Thought(TEXT("It has stopped. It is facing away."),3.f);
    // the record says what was done only if it was: still and dark, and the stop is the moment of the break
    if(bNothingToGoOn)M->Freeform->RecordEvidence(TEXT("rule-pale-broken"),FString::Printf(TEXT("%s. I did what had worked: lamp off, standing still. This one was not small like the other. It stopped dead and turned to where I was. It did not pass. Standing still is not enough."),*S47Script::PlayerClock(Clock)));
    // EVIDENCE-DOSSIER: the low one's own answer to standing still. The tall one may break the rule as well (N1110), and that is not its mark.
    if(bNothingToGoOn&&VisitWho==1)M->Freeform->TagEvidence(TEXT("rule-pale-broken"),S47Dossier::EKind::Low,S47Dossier::EType::Lamp);
    UE_LOG(LogTemp,Display,TEXT("S47: rule broken once: the %s stopped %.0f m off and turned (night %d)"),VisitWho==2?TEXT("Tall One"):TEXT("Pale One"),To,Rule.Night);
   }
   if(RuleBreak.TakeTurned()&&M->UI)M->UI->Thought(TEXT("It is looking at me. Move."),4.f);
   // SCEN-ARROYO-20261121: the planned low one does not give up on a player still standing there: it has seen them now, with the
   // chase's sign (the take still waits FS47FieldChase::TakeAfterSign and asks FS47Taken's gate); going inside or up high still ends it.
   // ALIEN-AI-CONTRACT-20261122 (review): within 6 m it has them only where its own eye finds them (FS47FieldChase::Sees: a wall or a
   // crate between, or hidden beyond its few metres, and it comes on as it was, asking again each frame); s47.alien.Contract 0: the true
   // distance alone, as before.
   if(PlanNow.bBreaksRule&&bPlanBegan&&RuleBreak.Part()==FS47RuleBreak::EPart::Coming&&To<6.&&bBodyOut&&Chase.Phase()!=FS47FieldChase::EPhase::Hunt&&ChaseAllowed())
   {
    if(!bTestNoticed&&!bChaseSensed){ChaseSees(Feet,bChaseSeen,ChaseHeard,ChaseBy);bChaseSensed=true;}
    if(bChaseSeen||!S47Observe::Contract())
    {
     const auto Cue=Chase.Spot(Feet,false);
     if(Cue==FS47FieldChase::ECue::Began){Visit=3;ChaseSignAge=0;bHuntedVisit=true;ChaseNight=FS47FreeformSession::NightOf(Clock);M->RequestAutosave();SayChase(Cue,FS47FieldChase::EBy::Sight,BodyAt);UE_LOG(LogTemp,Display,TEXT("S47: arroyo: standing still did not help, it has the player (%.1f m)"),To);}
     RuleBreak.Reset(); // (spent for this visit by bPlanBroke: its walk pace off, the chase's own pace from here)
     bChaseSensed=false; // (alert now, it looks round wider: the chase's step asks its senses again, as it did before)
    }
   }
   if(RuleBreak.Over()&&!(PlanNow.bBreaksRule&&bPlanBegan&&!RuleBreak.EndedInside()))
   {
    if(M->UI&&RuleBreak.EndedInside())M->UI->Thought(TEXT("It stopped at the door. After a while it went."),4.5f);
    else if(M->UI&&RuleBreak.EndedByTime())M->UI->Thought(TEXT("It stopped. After a while it went."),4.5f);
    EndVisit(false);return;
   }
  }
  // The tall one first stands still and lets itself be found, then walks, slower as it nears. Its light goes before it.
  // FIELD-CHASE-20261114: what it saw or heard decides where it goes: the player while it sees them, the last place when it does not,
  // a ring round that place, and away when it gives up (S47FieldChase.h). A test holding the hunt keeps the old straight walk.
  const bool bChaseOn=!bTestHoldHunt&&bBodyOut;
  // ALIEN-OWNER-20261123 (S47TallOne.h): what the Tall One knows this frame, for its owner: its body's senses, read once here and shared
  // with its chase's step below (a test that counts the player noticed has them seen), and the lamp held on it.
  // ALIEN-OWNER-20261123 (S47PaleOne.h): the Pale One's the same way, for its owner (PaleKnow).
  if(TallOwned()||PaleOwned())
  {
   if(bChaseOn&&!bTestNoticed&&!bChaseSensed){ChaseSees(Feet,bChaseSeen,ChaseHeard,ChaseBy);bChaseSensed=true;}
   if(TallOwned())TallKnow=TallKnowNow(Feet,bChaseSeen,ChaseHeard,ChaseBy);
   else PaleKnow=PaleKnowNow(Feet,bChaseSeen,ChaseHeard,ChaseBy);
  }
  double Speed=(VisitWho==1?(BodyClock<1.6?0.:To<13?3.2:1.2):(BodyClock<TallStands?0.:To>30?1.35:.75));
  ChaseGoal.Reset();
  // FELT-0212 (s47.farm.HuntFelt): the low one or the tall one coming on before it hunts: felt nearer and nearer, in steps
  if(bBodyOut&&!bTestHoldHunt&&Chase.Phase()==FS47FieldChase::EPhase::Unaware&&!Lure.Active())StepHuntFelt(Dt,ApproachInterest(To),BodyAt,Feet);
  if(bChaseOn)
  {
   if(!bTestNoticed&&!bChaseSensed)ChaseSees(Feet,bChaseSeen,ChaseHeard,ChaseBy); // (the arroyo's spot may have asked already, this frame)
   const bool bSeen=bChaseSeen;const TOptional<FVector>& Heard=ChaseHeard;const FS47FieldChase::EBy By=ChaseBy;
   const bool bWasHunted=Chase.Hunted();
   Chase.SetAllowHunt(bTestNoticed||bWasHunted||ChaseAllowed());
   // ALIEN-AI-CONTRACT-20261122 (S47Observe.h): the chase is given what its body saw and heard (the feet only where it saw them), not
   // where the player is; s47.alien.Contract 0: the feet handed in, as before (the same answers either way).
   const auto Cue=S47Observe::Contract()?Chase.Step(Dt,FS47FieldChase::Observe(bSeen,Feet,Heard,By),BodyAt):Chase.Step(Dt,bSeen,Heard,By,Feet,BodyAt);
   if(Cue==FS47FieldChase::ECue::Began){Visit=3;bHuntedVisit=true;ChaseNight=FS47FreeformSession::NightOf(M->Freeform->Clock());M->RequestAutosave();}
   if(Cue==FS47FieldChase::ECue::GaveUp||Cue==FS47FieldChase::ECue::Passed)Visit=2; // no longer hunting (FS47DoorLoop::Chased reads 3)
   if(Cue==FS47FieldChase::ECue::Passed)UE_LOG(LogTemp,Display,TEXT("S47: field chase: kind %d looks and goes: tonight's chase was night %d's"),VisitWho,ChaseNight);
   // ALIEN-OWNER-20261123 (S47PaleOne.h): the Pale One's listen where it found nobody; seen to, its thought in place of the chase's line
   const bool bPaleSaid=PaleOwned()&&StepPaleListen(Dt,Cue,true);
   SayChase(Cue,By,BodyAt,!bPaleSaid);
   // ALIEN-GOALS-20261124 (S47AlienProfile.h): what its owner pursues, from its card's goals on what it knows. The scene lets it as its
   // listen (bMay): not the stillness rule's break, the truck's lure, a lamp or sound holding it, nor a planned visit's mission.
   const bool bGoalMay=bBodyOut&&!RuleBreak.Active()&&!Lure.Active()&&!Attention.Holding()&&!(bPlanBegan&&PlanNow.Who>=0);
   if(PaleOwned())
   {
    // The Pale One: as its search begins, a sound newer than its sighting it investigates there; else it finds again, past its sighting.
    const S47AlienProfile::FGoalDo Do=Pale.Pursue(Dt,PaleKnow,Chase,Cue,BodyAt,bGoalMay);
    if(Do.Goal!=S47AlienProfile::EGoal::Num)UE_LOG(LogTemp,Display,TEXT("S47: site visit: the pale one's goal: %s (%s), %.1f m from it"),S47AlienProfile::GoalName(Do.Goal),S47AlienProfile::ActName(Do.Act),FVector::Dist(Do.Where,BodyAt));
   }
   const FVector Goal=Chase.Goal();
   // The tall one stands its first seconds to be found and the low one gathers itself, whatever it knows; then the chase's pace.
   Speed=BodyClock<BodyWaitSeconds()?0.:FVector2D::Distance(FVector2D(BodyAt.X,BodyAt.Z),FVector2D(Goal.X,Goal.Z))<.5?0.:Chase.Speed(TallOwned()?TallKnow.Near:PaleOwned()?FS47PaleOne::RushFrom(PaleKnow):To); // (read only while it sees the player)
   FVector Face=Goal;
   if(TallOwned())
   {
    // The Tall One: seen, it presses on (its chase's own goal and pace); lost, it holds where it lost the player, or beside the truck
    // left idling near there (the scene's place, never the player), facing where it lost them, until its search's time is up.
    const FS47Truck* Idle=M->World?M->World->IdleTruckNow():nullptr;
    // (the truck's hull: its long axis from its heading, as the lure reads it, and its half extents, so it holds outside it)
    S47AlienProfile::FAnchor Anchor;
    if(Idle){Anchor.At=Idle->Position;const double Heading=Idle->Rotation.Y;Anchor.Fwd=FVector(-FMath::Sin(Heading),0,-FMath::Cos(Heading));Anchor.HalfLength=Idle->HalfLength();Anchor.HalfWidth=Idle->HalfWidth();}
    const bool bWasHolding=TallHolds;
    const FS47TallOne::FLegs L=Tall.Pursue(Dt,TallKnow,Chase,BodyAt,Idle?&Anchor:nullptr,Speed,bGoalMay);
    TallHolds=L.bHolds;
    if(L.bHolds){Face=L.Face;Speed=BodyClock<BodyWaitSeconds()?0.:L.Pace;}
    if(L.bHolds&&!bWasHolding)UE_LOG(LogTemp,Display,TEXT("S47: site visit: the tall one's goal: hold (%s), %.1f m off"),Idle&&FVector::Dist(L.Goal,Anchor.At)<5.?TEXT("beside the idling truck"):TEXT("where it lost the player"),FVector::Dist(L.Goal,BodyAt));
   }
   ChaseGoal=Face;
   // The tall one freezes in a lamp: while the beam is on it, it does not come on.
   if(FS47FieldChase::Temper(VisitWho).bFreezesInLamp&&bBeamOnBody&&Chase.Phase()==FS47FieldChase::EPhase::Hunt)Speed=0;
   // Given up: it goes, and the visit is over once it is out of sight (or after a while, wherever it is).
   if(Chase.Phase()==FS47FieldChase::EPhase::Lost)
   {
    ChaseLostFor+=Dt;
    if(ChaseLostFor>12||(ChaseLostFor>4&&!(VisitBody&&VisitBody->Rendered()))){UE_LOG(LogTemp,Display,TEXT("S47: field chase: kind %d is gone, %.0f m off"),VisitWho,To);EndVisit(false);return;}
   }
  }
  else if(PaleOwned())StepPaleListen(Dt,FS47FieldChase::ECue::None,false); // (the chase off: a test's held hunt; its hold still runs out)
  Speed*=S47Sneak::ApproachPace(LowK,bLampLit);
  // SCEN-WATERTANK-20261121: the planned tall one keeps its seat while the player keeps off (StepBody lets it rise once it moves)
  // ALIEN-OWNER-20261123: its owner's: while it does not perceive the player within RiseM, however near they truly are
  if(bPlanBegan&&PlanNow.bSits&&VisitWho==2&&(TallOwned()?Tall.KeepsSeat(TallKnow,PlanNow.RiseM):bSitsFar&&To>PlanNow.RiseM))Speed=0;
  if(VisitWho==1||VisitWho==2)Speed=RuleBreak.Speed(Speed);
  // SCEN-ARROYO-20261121 (S47Arroyo.h): the planned low one comes in short stages (down, a sprint, slow), slower still when it has
  // lost the trail; and a player up high over it is not reached: it stops below within its reach, and after a while it goes.
  if(PlanNow.bStages&&bPlanBegan&&VisitWho==1&&!Lure.Active()&&!RuleBreak.Active()&&BodyClock>=1.6)
   Speed=FS47Arroyo::StageSpeed(BodyClock-1.6,Speed,bChaseOn&&(Chase.Phase()==FS47FieldChase::EPhase::Search||Chase.Phase()==FS47FieldChase::EPhase::Lost));
  // While the player tries the stillness rule, leave time for its stop and turn rather than rushing inside the cue's range.
  if(bArroyoSettling)
   Speed=FMath::Min(Speed,(To-FS47RuleBreak::NearestStart)/FS47RuleBreak::SettleSeconds);
  if(PlanNow.bHighSafe&&bPlanBegan&&VisitWho==1&&!Lure.Active())
  {
   const double Flat=FVector2D::Distance(FVector2D(BodyAt.X,BodyAt.Z),FVector2D(Feet.X,Feet.Z));
   if(FS47Arroyo::UpHigh(Feet.Y,BodyAt.Y)&&Flat<FS47Arroyo::HighReachM)
   {
    Speed=0;
    PlanHighFor+=Dt;
    if(PlanHighFor-Dt<=0&&M->UI)M->UI->Thought(FS47Arroyo::Say::HighThought(),4.f);
    if(PlanHighFor>=FS47Arroyo::HighGiveUpSeconds)
    {
     bPlanHigh=true;if(M->UI)M->UI->Thought(FS47Arroyo::Say::HighGone(),5.f,true);
     UE_LOG(LogTemp,Display,TEXT("S47: arroyo: the player is up high (%.1f m over it), it stood below %.0f s and went"),Feet.Y-BodyAt.Y,PlanHighFor);
     EndVisit(false);return;
    }
   }
   else PlanHighFor=0;
  }
  // IDLE-LURE-20261112: at the truck it walks to where the lure wants it, at a curious walk, and stands there.
  if(Lure.Active())Speed=LureGoal&&FVector2D::Distance(FVector2D(BodyAt.X,BodyAt.Z),FVector2D(LureGoal->X,LureGoal->Z))>FS47IdleLure::Reached*.6?FS47IdleLure::WalkMps*(Lure.Part()==FS47IdleLure::EPart::Drawn?1.4:1.):0.;
  // ALIEN-OWNER-20261123 (S47PaleOne.h): the Pale One's own holds, last before its legs move: still while it listens or a flash holds it
  // (never over the stillness rule's break: the named exception keeps its own pace)
  if(PaleOwned()&&!RuleBreak.Active())Speed=Pale.Pace(Speed);
  // ANCHOR-FARM-20261203 (farm:lamp_edge, chosen as the visit began): begun only as the body comes out; late (out more than LampLateS,
  // so mid-chase) or with the stillness rule's break on, dropped instead. ANCHOR-FIX2-20261203: put at the distance where the lamp's pool
  // really ends (S47FarmAnchors::LampEdgeNow) but outside the view, LampOffViewDeg off it on the side it came out on, and only on a frame
  // where that spot is off the screen (more than LampHiddenDeg off the view): never a pop in sight; the player finds it by sweeping the
  // lamp. Or on its marked Stage unless that is in view now. Its body turned LampBodyOffDeg off the player, so the head's turn reads.
  if(bLampEdge&&!bLampEdgeOn&&bBodyOut&&VisitWho==1)
  {
   if(RuleBreak.Active()||BodyClock>S47FarmAnchors::LampLateS){bLampEdge=false;UE_LOG(LogTemp,Display,TEXT("S47: anchor farm:lamp_edge: dropped (%s)"),RuleBreak.Active()?TEXT("the stillness rule's break"):TEXT("the body out too long"));}
   else
   {
    FVector EdgeAim=FVector(1,0,0);bool bEdgeLit=false;
    const double EdgeM=S47FarmAnchors::LampEdgeNow(M,EdgeAim,bEdgeLit);
    const FVector EdgeEyeUE=M->Player->EyeUE(),EdgeFwdUE=M->Player->ForwardUE();
    const FVector EdgeView=S47Three::ToThree(EdgeEyeUE+EdgeFwdUE*100.)-S47Three::ToThree(EdgeEyeUE);
    const FVector EdgeAcross(-EdgeView.Z,0,EdgeView.X);
    const double EdgeSide=FVector::DotProduct(EdgeAcross,BodyAt-Feet)>=0?1.:-1.; // (the side it came out on)
    TArray<UPrimitiveComponent*,TInlineAllocator<16>> EdgeIgnore;
    if(VisitBody)
    {
     for(const auto& EdgePart:VisitBody->All)if(UStaticMeshComponent* EdgeC=EdgePart.Get())EdgeIgnore.Add(EdgeC);
     if(UPoseableMeshComponent* EdgeSkin=VisitBody->Creature.Mesh.Get())EdgeIgnore.Add(EdgeSkin);
    }
    auto EdgeSpotOk=[&](const FVector& Cand)
    {
     if(S47FarmAnchors::PlayerIndoors(M)||S47FarmAnchors::IndoorsAt(M,Cand))return false;
     const FVector EdgeRayFrom=S47Three::ToUE(Feet+FVector(0,1.1,0)),EdgeRayTo=S47Three::ToUE(Cand+FVector(0,1.1,0));
     return S47Gaze::ClearTo(M->Web,EdgeRayFrom,EdgeRayTo,EdgeIgnore,5.);
    };
    double EdgeUseM=EdgeM,EdgeUseSide=EdgeSide;
    FVector EdgeAt=FVector::ZeroVector;
    double EdgeOffNow=-1;
    bool bEdgeOnStage=false,bEdgeFound=false;
    if(bLampEdgeStage)
    {
     const FVector EdgeStUE=S47Three::ToUE(LampEdgeStage+FVector(0,.45,0));
     const double EdgeOff=S47Gaze::OffDeg(EdgeEyeUE,EdgeFwdUE,EdgeStUE);
     if((EdgeOff<0||EdgeOff>S47Gaze::GlanceDeg+10.||!S47Gaze::ClearTo(M->Web,EdgeEyeUE,EdgeStUE,EdgeIgnore,40.))&&EdgeSpotOk(LampEdgeStage))
     {
      EdgeAt=LampEdgeStage;EdgeAt.Y=GroundAt(EdgeAt.X,Feet.Y,EdgeAt.Z);bEdgeOnStage=true;EdgeOffNow=EdgeOff;bEdgeFound=true;
     }
    }
    if(!bEdgeFound)
    {
     TArray<double,TInlineAllocator<8>> TryDists;
     TryDists.Add(EdgeM);
     for(const double CandDist:{14.,12.,10.,8.})if(CandDist<EdgeM-.25)TryDists.Add(CandDist);
     for(const double CandDist:TryDists)
     {
      for(const double CandSide:{EdgeSide,-EdgeSide})
      {
       FVector Cand=S47FarmAnchors::LampPoolSpot(Feet,S47FarmAnchors::LampOffViewDir(EdgeView,CandSide,S47FarmAnchors::LampOffViewDeg),CandDist,0.,Feet.Y);
       Cand.Y=GroundAt(Cand.X,Feet.Y,Cand.Z);
       const double CandOff=S47Gaze::OffDeg(EdgeEyeUE,EdgeFwdUE,S47Three::ToUE(Cand+FVector(0,.45,0)));
       if((CandOff<0||CandOff>S47FarmAnchors::LampHiddenDeg)&&EdgeSpotOk(Cand))
       {
        EdgeAt=Cand;EdgeUseM=CandDist;EdgeUseSide=CandSide;EdgeOffNow=CandOff;bEdgeFound=true;break;
       }
      }
      if(bEdgeFound)break;
     }
    }
    // (on screen, indoors or blocked this frame: not now; the next frame asks again, until LampLateS drops it)
    if(bEdgeFound)
    {
     BodyAt=EdgeAt;BodyYaw=S47FarmAnchors::LampBodyYaw(BodyAt,Feet,EdgeUseSide);
     bLampEdge=false;bLampEdgeOn=true;LampEdgeT=0;LampEdgeHead=BodyYaw;LampEdgeBlend=0;
     const int32 EdgeNight=FS47FreeformSession::NightOf(M->Freeform->Clock());
     S47FarmAnchors::Use(S47FarmAnchors::EAnchor::LampEdge,M->Freeform->Seed(),EdgeNight);
     S47Gaze::Watch(TEXT("farm:lamp_edge"),TEXT("figure"),PlaceId(),EdgeNight);
     // FORCED-GLANCE-20261203 (S47ForcedGlance.h, s47.gaze.ForcedGlance): at most once a week it sets one foot down audibly as it settles
     // (the visit's own searching step, there), and the view is drawn part of the way toward it for under a second. Refused (the
     // switch 0, this week's spent, the near-contact rule, the comfort options ...): no step, exactly as before.
     if(S47ForcedGlance::Offer(M,TEXT("farm:lamp_edge"),BodyAt+FVector(0,.45,0),S47FarmAnchors::LampWaitS,true)&&M->Audio)
      M->Audio->Sfx(S47Felt::StepSoundForWith(S47Felt::OffAxisOn(),FString(),int32(VisitAge)),FS47Sound{.Gain=.3f,.Rate=.6f,.At=BodyAt});
     UE_LOG(LogTemp,Display,TEXT("S47: anchor farm:lamp_edge: the pale one stands at the edge of the lamp's light, %.1f m off (%s, pool edge %.1f m, lamp %s), %.0f deg off the view, body %.0f deg off facing the player, still for %.0f s"),
      FVector::Dist(BodyAt,Feet),bEdgeOnStage?TEXT("its Stage from the marks"):TEXT("the pool's edge, out of view"),EdgeUseM,bEdgeLit?TEXT("lit"):TEXT("off"),EdgeOffNow,S47FarmAnchors::LampBodyOffDeg,S47FarmAnchors::LampWaitS);
    }
   }
  }
  StepBody(Dt,Speed);
  // ALIEN-OWNER-20261123 (theatrical, s47.alien.TallOwnerSay): sitting, unaware of the player nearer than it would let them come (low,
  // dark and quiet, out of its eye): once a visit the player sees that it stays down. The site's own reading, for the player's thought.
  if(TallOwned()&&Tall.Sitting()&&!bTallSaidUnseen&&bBodyOut&&VisitBody&&VisitBody->Rendered())
  {
   const double Rise=bPlanBegan&&PlanNow.bSits&&PlanNow.Who>=0?PlanNow.RiseM:FS47TallOne::Numbers().Tall.SitBeyond;
   if(To<Rise&&TallKnow.Stir>=Rise)
   {
    bTallSaidUnseen=true;
    UE_LOG(LogTemp,Display,TEXT("S47: site visit: the tall one sits on, %.0f m off: it has not noticed the player (rises nearer than %.0f m once it does)"),To,Rise);
    if(FS47TallOne::SayOn()&&M->UI)M->UI->Thought(S47SetsQuiet::Say(TEXT("It is still sitting there. I don't think it has seen me.")),4.5f);
   }
  }
  // A lamp reaches 25 m. Held on it for the first time it gets to freeze before their light comes on, not under it.
  const bool bLampFirst=VisitWho==2&&!TallFreezeTried()&&M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
  if(TallOwned())
  {
   // ALIEN-OWNER-20261123: its owner's: by where it knows the player (a sighting: its chase lets it only in a hunt with the player in sight)
   FS47TallOne::FReachIn Reach;Reach.Clock=BodyClock;Reach.Rounds=VisitRounds;Reach.bLampOn=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
   Reach.bMayLight=!bDriving&&(!bChaseOn||bTestNoticed||Chase.MayTake())&&!Tk->Busy()&&!RuleBreak.Active();
   if(Tall.Lights(TallKnow,Reach)&&Tk->Begin(Who,Title))++VisitRounds;
  }
  else if(VisitWho==2&&BodyClock>=TallStands&&VisitRounds<2&&!bDriving&&(!bChaseOn||bTestNoticed||Chase.MayTake())&&!Tk->Busy()&&!RuleBreak.Active()&&FreezeLeft<=0&&To<(VisitRounds==0?(bLampFirst?14.:26.):10.)&&Tk->Begin(Who,Title))++VisitRounds;
  // FIELD-CHASE-20261114: only in a hunt whose start was shown a few seconds ago, with the player in its sight: never out of nowhere.
  // ALIEN-OWNER-20261123: the Tall One's reach is its owner's, by where it sees the player (FS47TallOne::Takes); the Pale One's its
  // owner's (FS47PaleOne::Takes, within 1.9 m).
  const bool bMayReach=!bDriving&&(!bChaseOn||bTestNoticed||Chase.MayTake());
  if(TallOwned()?Tall.Takes(TallKnow,bMayReach):PaleOwned()?Pale.Takes(PaleKnow,bMayReach):To<(VisitWho==1?1.9:1.5)&&bMayReach){HideBody();if(Tk->TakeNow(Who,Title))bVisitTaken=true;else EndVisit(false);return;} // CLOSE-ENCOUNTERS-20261118: refused, gone, nobody taken
 }
 // Away from the place, it lets go.
 if(bAway||Dist>80||VisitPatience<=0)EndVisit(false);
}

void FS47FarmSite::LetAttentionGo()
{
 if(!M)return;
 if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(0,TEXT("attention"));
 if(M->Night&&M->Night->Glimpses)M->Night->Glimpses->HoldAttention({},0,false);
}

// ---------------------------------------------------------------- FIELD-CHASE-20261114: what the body out at a visit saw or heard
bool FS47FarmSite::ChaseAllowed() const
{
 // Tom, 14 November: at most one dangerous meeting a night. The visit already holds the night's danger slot (FS47Rhythm); this keeps
 // a second visit the same night (the late weeks allow two) from hunting as well.
 return M&&M->Freeform&&FS47FieldChase::MayHuntTonight(FS47FreeformSession::NightOf(M->Freeform->Clock()),ChaseNight);
}

// ---------------------------------------------------------------- FELT-0212 (s47.farm.HuntFelt): see S47FarmSite.h
namespace S47FarmSiteFelt
{
 TAutoConsoleVariable<int32> CvHuntFelt(TEXT("s47.farm.HuntFelt"),1,TEXT("FELT-0212 (Tom 2 Dec; audit 4 and 15): 1 a visit's interest builds where it is heard and seen, in steps at a quarter, a half and three quarters of the way to its hunt (the night going quiet, a step nearer each time, the lamp browning out, the place's radio noise, the breath, a rumble), the hunt's own cues rumble, shake the view and go first in the queue, and a hunt refused or a look-and-go is felt as something withdrawing. 0: as before (one radio noise and a flicker as the hunt starts)."));
 constexpr double StepGap=3.; // seconds at least between two steps
}
bool FS47FarmSite::HuntFeltOn(){return S47FarmSiteFelt::CvHuntFelt.GetValueOnGameThread()!=0;}
int32 FS47FarmSite::HuntStep(double Interest){return !FMath::IsFinite(Interest)?0:Interest>=.75?3:Interest>=.5?2:Interest>=.25?1:0;}
double FS47FarmSite::ApproachInterest(double Metres){return FMath::IsFinite(Metres)?FMath::Clamp((40.-Metres)/30.,0.,1.):0.;}

void FS47FarmSite::StepHuntFelt(double Dt,double Interest,const FVector& From,const FVector& Feet)
{
 if(!M||!HuntFeltOn())return;
 HuntFeltWait=FMath::Max(0.,HuntFeltWait-Dt);
 // HORROR-LADDER-20261202 (s47.felt.OneLadder): the last step after the night has gone still; dropped if it came due long ago (the
 // hunt began meanwhile and this was not called)
 if(HuntHushDue>=0)
 {
  if(VisitAge<HuntHushDue)return;
  const bool bFresh=VisitAge-HuntHushDue<1.;
  HuntHushDue=-1;
  if(bFresh)HuntFeltTell(3,From,Feet);
  return;
 }
 const int32 Want=HuntStep(Interest);
 if(Want<=HuntFelt||HuntFeltWait>0)return;
 const int32 Step=++HuntFelt;HuntFeltWait=S47FarmSiteFelt::StepGap;
 const int32 Night=M->Freeform?FS47FreeformSession::NightOf(M->Freeform->Clock()):1;
 // tonight's shape (s47.felt.WeekShape): a visit is a real danger, so its warning never stops before its second step (week 1's one
 // step is the place's ladder's); past tonight's last it is counted, not felt
 S47Felt::FPlan Plan=S47Felt::FeltPlanWith(S47Felt::WeekShapeOn(),Night);Plan.MaxStep=FMath::Max(Plan.MaxStep,2);
 if(Step>Plan.MaxStep)return;
 S47Felt::Claim(M,S47Felt::VisitOwner,Step);
 const double Hush=Step==3?S47Felt::HushSecondsWith(S47Felt::OneLadderOn(),S47Felt::BeatSeed(M,Night,0x56485348u)):0.;
 if(Hush>0)
 {
  // the step before lets go of the gear, and the night goes still; then the step
  if(M->Omen){FS47OmenSource Was;Was.Id=TEXT("script:hunt_felt");M->Omen->Post(Was,0.);}
  S47Felt::Hush(M,Hush+.6);HuntHushDue=VisitAge+Hush;
  UE_LOG(LogTemp,Display,TEXT("S47: site visit felt: the night goes still %.1f s before step 3"),Hush);
  return;
 }
 HuntFeltTell(Step,From,Feet);
}

void FS47FarmSite::HuntFeltTell(int32 Step,const FVector& From,const FVector& Feet)
{
 if(Step==3)FS47DreadBlink::Near(M,FS47DreadBlink::EWhy::Ladder); // BLACK-MOMENT-20261204 (s47.dread.Blink): the visit's last step is a near moment
 const int32 Night=M->Freeform?FS47FreeformSession::NightOf(M->Freeform->Clock()):1;
 const S47Felt::FPlan Plan=S47Felt::FeltPlanWith(S47Felt::WeekShapeOn(),Night);
 const bool bOff=S47Felt::OffAxisOn();
 // where the step is heard: between it and the player, nearer each step (40 % of the way, then 60 %, then the place's noise at it)
 const FVector StepAt=From+(Feet-From)*(Step==1?.4:Step==2?.6:0.);
 if(M->Omen)
 {
  // the night goes quiet round the player, the lamp sags: as the sign of something near, stronger each step ("script:": not to stare at)
  FS47OmenSource Src;Src.Id=TEXT("script:hunt_felt");Src.At=From;Src.Severity=Step==1?.18:Step==2?.32:.48;Src.Reach=FS47Omen::ReachFor(Src.Severity);
  M->Omen->Post(Src,Step==3?14.:10.);
 }
 if(M->Audio)
 {
  // (s47.felt.OffAxis: the steps on the land's dirt and gravel, not concrete; week 1 no alien noise at the third, a step instead; the
  // visit's sounds stay where it really is: the player hides by them)
  const int32 V=int32(S47Felt::BeatSeed(M,Night,uint32(Step))&0xff);
  if(Step<3||(!Plan.bAlienSound&&!Plan.bNearBehind))M->Audio->Sfx(S47Felt::StepSoundForWith(bOff,FString(),V),FS47Sound{.Gain=Step==1?.2f:Step==2?.32f:.4f,.Rate=.55f,.At=StepAt});
  else M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.32f,.At=From+FVector(0,1,0)});
  if(Step==2&&Plan.bMovingStep2&&bOff) // (s47.felt.OffAxis 0: no moving sound)
  {
   // week 3: it shifts: a second step off to one side of the first, a little later
   const FVector Side=FVector(-(Feet-From).Z,0,(Feet-From).X).GetSafeNormal()*((V&1)?5.:-5.);
   M->Audio->Sfx(S47Felt::StepSoundForWith(bOff,FString(),V+1),FS47Sound{.Gain=.28f,.Rate=.55f,.At=StepAt+Side,.When=1.1f});
  }
 }
 if(Step>=2&&M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn&&!(M->Flow&&M->Flow->bCalmFlash))M->Night->Flashlight->FlickerOut(Step==2?.25:.45);
 if(Step>=2&&M->Stress)M->Stress->Startle(Step==2?.3:.45);
 S47Rumble::Pulse(M,Step==1?.15f:Step==2?.3f:.5f,Step==1?.3f:Step==2?.45f:.6f,Step==3?S47Rumble::Thump:S47Rumble::Low);
 if(Step==3)S47Felt::Shake(M,.18);
 if(Step==2)S47Felt::DangerThought(M,TEXT("Closer. Something is working its way toward me."),4.f);
 if(Step==3&&Plan.bWords)
 {
  // s47.felt.QuietRules: what it knows, not what to do; the way to hide is said the first time in a save only
  if(!S47Felt::QuietRulesOn())S47Felt::DangerThought(M,TEXT("It knows I'm here. Lamp off, keep low, or go."),4.5f);
  else S47Felt::DangerThought(M,S47Felt::FirstTime(M,TEXT("hunt_rule"))?TEXT("It knows I'm here. Lamp off, keep low, or go."):TEXT("It knows I'm here."),4.5f);
 }
 UE_LOG(LogTemp,Display,TEXT("S47: site visit felt: step %d (kind %d, %.0f m off)"),Step,VisitWho,FVector::Dist(From,Feet));
}

void FS47FarmSite::WithdrawFelt(const FVector& From,const FVector& Feet)
{
 if(!M||!HuntFeltOn())return;
 HuntHushDue=-1;
 const bool bQuiet=S47Felt::QuietRulesOn();
 const int32 Night=M->Freeform?FS47FreeformSession::NightOf(M->Freeform->Clock()):1;
 // the steps go off the other way; the night comes back (the sign taken away) or, quiet, stays a little wrong a while
 if(M->Omen)
 {
  FS47OmenSource Src;Src.Id=TEXT("script:hunt_felt");
  if(bQuiet){Src.At=From;Src.Severity=.15;Src.Reach=FS47Omen::ReachFor(.15);M->Omen->Post(Src,WithdrawLinger(S47Felt::BeatSeed(M,Night,0x57445257u)));}
  else M->Omen->Post(Src,0.);
 }
 const FVector Away=From+(From-Feet).GetSafeNormal()*12.;
 const bool bOff=S47Felt::OffAxisOn();
 if(M->Audio){M->Audio->Sfx(S47Felt::StepSoundForWith(bOff,FString(),1),FS47Sound{.Gain=.18f,.Rate=.5f,.At=Away});M->Audio->Sfx(S47Felt::StepSoundForWith(bOff,FString(),3),FS47Sound{.Gain=.1f,.Rate=.48f,.At=Away+(From-Feet).GetSafeNormal()*6.,.When=.7f});}
 S47Rumble::Pulse(M,.2f,.8f,S47Rumble::Low);
 if(!bQuiet)S47Felt::DangerThought(M,TEXT("It's pulling back. Not tonight."),4.f);
 UE_LOG(LogTemp,Display,TEXT("S47: site visit felt: it withdraws (kind %d)"),VisitWho);
}

// ---------------------------------------------------------------- HORROR-LADDER-20261202 (s47.farm.Aftermath): see S47FarmSite.h
namespace S47FarmSiteAfter
{
 TAutoConsoleVariable<int32> CvAftermath(TEXT("s47.farm.Aftermath"),1,TEXT("HORROR-LADDER-20261202 (horror critique 12): 1 a hunt survived at a visit leaves the place wrong for the rest of the night: the crickets do not come back there, the lamp stutters the next time it is switched on, and the truck's radio carries the place's noise for about twenty seconds on the drive away. 0: nothing after, as before."));
 constexpr double HushReachFrom=250.,RadioSeconds=20.;
}
bool FS47FarmSite::AftermathOn(){return S47FarmSiteAfter::CvAftermath.GetValueOnGameThread()!=0;}
bool FS47FarmSite::AftermathWith(bool bOn,bool bTaken,bool bHunted){return bOn&&!bTaken&&bHunted;}

// the lamp's stutter let go: never left flickering (a lamp gone meanwhile has nothing to let go)
void FS47FarmSite::EndAfterLamp()
{
 if(AfterLampLeft<0)return;
 AfterLampLeft=-1;
 if(FS47Flashlight* L=M&&M->Night?M->Night->Flashlight.Get():nullptr)L->Flicker(0,TEXT("aftermath"));
}

// the drive away's noise stopped at once (out of the cab, the night over): faded in a tenth of a second, the sources ended
void FS47FarmSite::StopAfterRadio()
{
 AfterRadioLeft=-1;
 if(M&&M->Audio&&M->Audio->Ctx.IsValid()&&(AfterRadioSrc.Num()||AfterRadioGain.Num()))
 {
  FS47AudioContext::FBatch Batch(*M->Audio->Ctx);const double Now=M->Audio->Ctx->CurrentTime();
  for(const TSharedPtr<FS47GainNode>& G:AfterRadioGain)if(G){G->Gain.CancelAndHoldAtTime(Now);G->Gain.SetTargetAtTime(0,Now,.03);}
  for(const TSharedPtr<FS47BufferSourceNode>& S:AfterRadioSrc)if(S)S->Stop(Now+.15);
 }
 AfterRadioSrc.Reset();AfterRadioGain.Reset();
}
double FS47FarmSite::WithdrawLinger(uint32 Seed){return 20.+20.*double(HashCombine(Seed,0x4c494e47u)%1000u)/999.;}

void FS47FarmSite::StepAftermath(double Dt)
{
 // the lamp's stutter runs out whatever else happens (no lamp left flickering)
 if(AfterLampLeft>=0&&(AfterLampLeft-=Dt)<0)EndAfterLamp();
 const bool bDrive=M&&M->World&&M->World->bDriving;
 // the radio's noise: twenty seconds, or until the player is out of the cab
 if(AfterRadioLeft>=0&&((AfterRadioLeft-=Dt)<0||!bDrive))StopAfterRadio();
 if(AfterNight<=0)return;
 if(!M||!M->Freeform||!AftermathOn()||FS47FreeformSession::NightOf(M->Freeform->Clock())!=AfterNight){AfterNight=0;bAfterLamp=bAfterRadio=false;EndAfterLamp();StopAfterRadio();return;}
 // the crickets: a hush round the place's middle, kept up while the player is anywhere near it (nothing on the gear: S47Felt::HushAt)
 if((AfterPostIn-=Dt)<=0&&M->Player&&M->Web&&M->Web->Area()==AfterArea)
 {
  AfterPostIn=1.;
  const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
  if(FVector::Dist2D(FVector(Feet.X,Feet.Z,0),FVector(AfterAt.X,AfterAt.Z,0))<S47FarmSiteAfter::HushReachFrom)S47Felt::HushAt(M,AfterAt,1.6,TEXT("script:aftermath"));
 }
 // the lamp: the next time it is switched on, the contact goes for a moment and comes back
 FS47Flashlight* L=M->Night?M->Night->Flashlight.Get():nullptr;
 if(bAfterLamp&&L)
 {
  if(L->bOn&&!bAfterLampWas&&!(M->Flow&&M->Flow->bCalmFlash))
  {
   bAfterLamp=false;L->Flicker(.6,TEXT("aftermath"));L->FlickerOut(.4);AfterLampLeft=1.4;
   S47Rumble::Pulse(M,.2f,.1f,S47Rumble::Tick);
   UE_LOG(LogTemp,Display,TEXT("S47: site visit aftermath: the lamp stutters as it comes on"));
  }
  bAfterLampWas=L->bOn;
 }
 // the drive away: the truck's radio picks up the place's noise, about twenty seconds, through its own speaker
 if(bAfterRadio&&bDrive&&!bAfterDroveWas&&M->Audio)
 {
  bAfterRadio=false;
  for(int32 I=0;I<3;++I)
  {
   const FS47Play P1=M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=I==0?.26f:.18f-.04f*float(I-1),.Rate=.85f-.05f*float(I),.When=float(I)*6.5f,.Dest=TEXT("radio"),.Lp=2200.f,.Dur=7.f});
   const FS47Play P2=M->Audio->Sfx(M->Audio->Or(TEXT("radio_crackle_long"),TEXT("click")),FS47Sound{.Gain=.2f,.Rate=.9f,.When=2.f+float(I)*6.5f,.Dest=TEXT("radio")});
   for(const FS47Play* P:{&P1,&P2}){if(P->Src)AfterRadioSrc.Add(P->Src);if(P->Gain)AfterRadioGain.Add(P->Gain);}
  }
  AfterRadioLeft=S47FarmSiteAfter::RadioSeconds;
  UE_LOG(LogTemp,Display,TEXT("S47: site visit aftermath: the truck's radio carries the place's noise on the drive away (%.0f s)"),S47FarmSiteAfter::RadioSeconds);
 }
 bAfterDroveWas=bDrive;
}

void FS47FarmSite::SayChase(FS47FieldChase::ECue Cue,FS47FieldChase::EBy By,const FVector& At,bool bThought)
{
 using ECue=FS47FieldChase::ECue;
 if(Cue==ECue::None||!M)return;
 ChaseSaidAt=VisitAge;
 // (bThought false, ALIEN-OWNER-20261123: the Pale One's listen said its own line for this cue; the sound and the log are as always)
 const FString Line=bThought?S47SetsQuiet::Say(FS47FieldChase::CueThought(Cue,VisitWho,By)):FString(); // DREAD-SETS-20261202 (s47.horror.SetsQuiet): what it does, perceived, once a session
 // FELT-0212 (s47.farm.HuntFelt): the hunt's own cues go first in the queue (s47.ui.DangerPriority) and are felt in the hands and the view
 const bool bFelt=HuntFeltOn();
 if(bFelt&&!Line.IsEmpty()&&(Cue==ECue::Began||Cue==ECue::Found||Cue==ECue::Searching))S47Felt::DangerThought(M,Line,4.f);
 else if(M->UI&&!Line.IsEmpty())M->UI->Thought(Line,Cue==ECue::GaveUp||Cue==ECue::Passed?5.f:4.f);
 if(bFelt)
 {
  if(Cue==ECue::Began){S47Rumble::Pulse(M,.85f,.7f,S47Rumble::Thump);S47Felt::Shake(M,.32);if(M->Stress)M->Stress->Startle(.6);}
  else if(Cue==ECue::Found){S47Rumble::Pulse(M,.7f,.5f,S47Rumble::Thump);S47Felt::Shake(M,.22);if(M->Stress)M->Stress->Startle(.55);}
  else if(Cue==ECue::Searching)S47Rumble::Pulse(M,.25f,.25f,S47Rumble::Tick);
  else if(Cue==ECue::GaveUp||Cue==ECue::Passed)S47Rumble::Pulse(M,.15f,.6f,S47Rumble::Low);
 }
 if(Cue==ECue::GaveUp)
 {
  S47SetsQuiet::AllClear(M,At,false,false); // DREAD-SETS-20261202: the all-clear heard (its steps going off, the crickets back), not said
 }
 // HORROR-LADDER-20261202 (horror critique 12): the hunt let go of a player lying low and dark: where they hid is known here, for the
 // Hive's ledger (its "Hid" field, and the next night's memory sign round it)
 if((Cue==ECue::GaveUp||Cue==ECue::Passed)&&M->Player&&M->Stress&&M->Stress->Hidden()>=.5)
 {
  bHidKnown=true;HidAt=FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
  S47Hive::NoteHid(M,M->Player->Pos.X,M->Player->Pos.Z); // HORROR batch 3: the hiding spot goes into the Hive ledger
 }
 if(M->Audio)
 {
  // The start: the place's own radio noise from it, and the lamp's weak contact gives for a moment. The search: a step from where it
  // looks. Found again: the noise again, nearer. Gone: nothing, and the night comes back by itself.
  if(Cue==ECue::Began||Cue==ECue::Found)M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=Cue==ECue::Began?.55f:.4f,.At=At+FVector(0,1,0)});
  if(Cue==ECue::Searching)M->Audio->Sfx(S47Felt::StepSoundForWith(S47Felt::OffAxisOn(),FString(),int32(VisitAge)),FS47Sound{.Gain=.25f,.Rate=.6f,.At=At}); // HORROR-LADDER-20261202: the ground it walks on
 }
 if(Cue==ECue::Began&&M->Night&&M->Night->Flashlight&&!(M->Flow&&M->Flow->bCalmFlash))M->Night->Flashlight->FlickerOut(.4);
 static const TCHAR* ByName[]={TEXT("sight"),TEXT("sound"),TEXT("light")};
 UE_LOG(LogTemp,Display,TEXT("S47: field chase: %s (kind %d, by %s, at %.1f %.1f %.1f, last known %.1f %.1f %.1f)"),FS47FieldChase::CueName(Cue),VisitWho,ByName[FMath::Clamp(int32(By),0,2)],At.X,At.Y,At.Z,Chase.LastKnown().X,Chase.LastKnown().Y,Chase.LastKnown().Z);
}

bool FS47FarmSite::ChaseSees(const FVector& Feet,bool& bSeen,TOptional<FVector>& Heard,FS47FieldChase::EBy& By)
{
 bSeen=false;Heard.Reset();By=FS47FieldChase::EBy::Sight;
 const TOptional<FVector> Eye=VisitBodyEye();
 if(!Eye||!M||!M->Web||!M->Web->GetWorld()||!M->Night||!M->Player)return false;
 UWorld* W=M->Web->GetWorld();
 // Real lines of sight, as the floors and walls answer them (ECC_Visibility): walls, the ground, buildings, the truck. Not its own body.
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47FieldChaseSight),true);
 if(VisitBody)for(const auto& Part:VisitBody->All)if(auto* C=Part.Get())Q.AddIgnoredComponent(C);
 // In the truck the player's eye is inside the cab: the truck itself at the far end of the line is not something in the way.
 const bool bInCab=M->World&&M->World->bDriving;
 const auto Clear=[W,&Q,bInCab](const FVector& A,const FVector& B)
 {
  FHitResult Hit;
  if(!W->LineTraceSingleByChannel(Hit,S47Three::ToUE(A),S47Three::ToUE(B),ECC_Visibility,Q))return true;
  return bInCab&&FVector::Dist(S47Three::ToThree(Hit.ImpactPoint),B)<2.5;
 };
 FS47FieldChase::FSense S;
 S.BodyEye=*Eye;S.BodyForward=FVector(FMath::Cos(BodyYaw),0,FMath::Sin(BodyYaw));
 const auto In=M->Night->GlimpseIn(true);
 S.PlayerEye=In.Cam.Pos;S.PlayerFeet=Feet;S.PlayerSpeed=ChasePace;S.Lowness=M->Player->Sneak();
 S.bLampOn=(M->Night->Flashlight&&M->Night->Flashlight->Intensity()>0)||S47EconFollow::StandsLit(M,Feet);S.bLampRaised=bHabitLampUp; // (ECON-FOLLOW-20261122: in the work lights, plain to see)
 S.bDriving=M->World&&M->World->bDriving;S.bDriveStarted=bChaseDriveStart;
 // The night: the moon on the land and blowing sand (as the small ones see, FS47RoswellGroup), the wind over the steps.
 const S47Weather::FLive& Wx=S47Weather::Live();
 const double Daylight=M->Life&&M->Life->Sky.IsValid()?M->Life->Sky->Daylight():0.;
 S.SightScale=S47Weather::SightScale(M->Web->MoonLightNow(),Wx.bOn?Wx.Dust:0.,Daylight,S.bLampOn);
 S.SightScale=FS47YardAlarm::SightWith(M,Feet,S.SightScale); // C4A-SECURITY-LIGHTS-20261122: in a lit flood's throw at SARO
 S.HearScale=Wx.bOn?1.-.5*FMath::Clamp(Wx.Wind,0.,1.):1.;
 // FIELD-HEAR-20261120: every fresh one, not the loudest at its source: a can it can hear is not lost under a crate behind a wall.
 for(const S47Noise::FNoise& Fell:S47Noise::Fresh(.4))if(Fell.What!=FS47IdleLure::NoiseName)S.Noises.Add({Fell.At,Fell.Loudness});
 // ALIEN-SENSE-20261123 (S47AlienSense.h): the shared perception tick senses for the body (its card's senses by the legs' rules, the same
 // lines in the same order) and keeps what it knows in the figures' one table; s47.alien.SharedSense 0: its legs' own senses, as before.
 if(S47AlienSense::On())
 {
  const S47AlienSense::FLegsSensed Got=S47AlienSense::Legs(VisitWho,S,Clear,Chase.Alert(),&S47AlienSense::Live(),this);
  bSeen=Got.bSeen;Heard=Got.Heard;By=Got.By;
  return true;
 }
 bSeen=FS47FieldChase::Sees(VisitWho,S,Clear,Chase.Alert());
 Heard=FS47FieldChase::Hears(VisitWho,S,Clear,By);
 if(bSeen&&By!=FS47FieldChase::EBy::Light)By=FS47FieldChase::EBy::Sight;
 return true;
}

// ALIEN-OWNER-20261123 (S47TallOne.h): what the Tall One knows this frame, for its owner. Its body's senses as clues (FieldChase::Observe:
// the feet only where it saw them, a sound where it heard it) and the lamp held on it (the attention's Watch: the lamp is where the
// player is, shining at it); s47.alien.Contract 0: the true reading, as the contract's own old read.
FS47TallOne::FKnow FS47FarmSite::TallKnowNow(const FVector& Feet,bool bSeen,const TOptional<FVector>& Heard,FS47FieldChase::EBy By) const
{
 if(!S47Observe::Contract())return FS47TallOne::TrueReading(Feet,BodyAt);
 FS47Observed O=FS47FieldChase::Observe(bSeen,Feet,Heard,By);
 if(Attention.Doing()==FS47VisitAttention::EDo::Watch)
 {
  const FVector Lamp=Attention.LookAt();
  O.Held=S47Observe::Clue(ES47From::Lamp,Lamp-FVector(0,1.5,0),0,&Lamp);O.bLampOnMe=true;
 }
 return FS47TallOne::Know(O,BodyAt);
}

// ALIEN-OWNER-20261123 (S47PaleOne.h): what the Pale One knows this frame, for its owner, as the Tall One's (TallKnowNow): its body's senses
// as clues and the lamp held on it; s47.alien.Contract 0: the true reading, as the contract's own old read.
FS47PaleOne::FKnow FS47FarmSite::PaleKnowNow(const FVector& Feet,bool bSeen,const TOptional<FVector>& Heard,FS47FieldChase::EBy By) const
{
 if(!S47Observe::Contract())return FS47PaleOne::TrueReading(Feet,BodyAt);
 FS47Observed O=FS47FieldChase::Observe(bSeen,Feet,Heard,By);
 if(Attention.Doing()==FS47VisitAttention::EDo::Watch)
 {
  const FVector Lamp=Attention.LookAt();
  O.Held=S47Observe::Clue(ES47From::Lamp,Lamp-FVector(0,1.5,0),0,&Lamp);O.bLampOnMe=true;
 }
 return FS47PaleOne::Know(O,BodyAt);
}

// ALIEN-OWNER-20261123 (S47PaleOne.h): the Pale One's listen, once a frame. Come to the place it went for and nobody there (the chase's
// Searching cue), it stops dead, holds its breath (VisitBodyHoldsBreath: FS47FieldRadio gives it no voice while) and turns its head, then
// searches; seen, heard or held, it stops listening at once. Theatrical (s47.alien.PaleOwnerSay): the first time a visit, seen by the
// player, their thought says it; true then, so that the chase's own line for that cue is not said over it.
bool FS47FarmSite::StepPaleListen(double Dt,FS47FieldChase::ECue Cue,bool bChaseOn)
{
 FS47PaleOne::FBodyIn In;
 In.bArrived=bChaseOn&&Cue==FS47FieldChase::ECue::Searching;
 In.bSearching=bChaseOn&&Chase.Phase()==FS47FieldChase::EPhase::Search;
 In.bMay=bBodyOut&&!RuleBreak.Active()&&!Lure.Active()&&!Attention.Holding()&&!(bPlanBegan&&PlanNow.Who>=0); // (a planned visit keeps its mission's pace)
 In.bListenOn=FS47PaleOne::ListenOn();
 PaleDo=Pale.StepBody(Dt,PaleKnow,In);
 if(!M)return false;
 const FVector Feet=M->Player?FVector(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z):BodyAt;
 const double TrueM=FVector::Dist(BodyAt,Feet); // (for the log only)
 if(PaleDo.bEnded)UE_LOG(LogTemp,Display,TEXT("S47: site visit: the pale one stops listening, %.0f m off: %s"),TrueM,PaleDo.bEndedKnowing?(PaleKnow.bHas?TEXT("it has the player in sight or in its lamp"):TEXT("it heard something")):Chase.Phase()==FS47FieldChase::EPhase::Search?TEXT("it searches now"):TEXT("its chase went on"));
 if(!PaleDo.bBegan)return false;
 const bool bSeenBy=VisitBody&&VisitBody->Rendered();
 UE_LOG(LogTemp,Display,TEXT("S47: site visit: the pale one stops where it lost the player and listens, its breath held (%d of %d, %.0f m off, seen %d)"),Pale.Listens(),FS47PaleOne::Numbers().Pale.PerVisit,TrueM,bSeenBy?1:0);
 if(bPaleSaidListen||!bSeenBy||!FS47PaleOne::SayOn()||!M->UI)return false;
 bPaleSaidListen=true;
 M->UI->Thought(TEXT("It has stopped where I was. It has gone quiet. It is listening."),4.5f);
 return true;
}

void FS47FarmSite::StepAttention(double Dt,bool bDriving,bool& bNothingToGoOn)
{
 auto G=M->Night?M->Night->Glimpses:TSharedPtr<FS47Glimpses>();auto Lamp=M->Night?M->Night->Flashlight:TSharedPtr<FS47Flashlight>();
 if(!G||!Lamp)return;
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 double Pace=bAttentionFeet&&Dt>0?FVector::Dist(Feet,AttentionFeet)/Dt:0.;
 if(Pace>12)Pace=0; // Put somewhere, not walking there.
 AttentionFeet=Feet;bAttentionFeet=true;
 ChasePace=Pace;bBeamOnBody=false;bChaseDriveStart=bDriving&&!bWasDriving; // FIELD-CHASE-20261114: for ChaseSees, this frame
 const auto In=M->Night->GlimpseIn(true);
 const bool bLampOn=Lamp->Intensity()>0;
 bNothingToGoOn=!bTestNoticed&&!bLampOn&&Pace<.3&&!bDriving;
 // The body out now: the small one's own, or the moved one's.
 TOptional<FVector> Eye=VisitBodyEye();
 if(VisitWho==0){const auto V=G->Individuals();if(V.IsEmpty())Eye.Reset();else Eye=V[0].Eye;}
 // EVIDENCE-DOSSIER slice 3: the lamp raised near one: a file at HABITS that holds its answer to the lamp comes to mind (once a night)
 if(bHabitLampUp&&Eye.IsSet()&&FVector::Dist(*Eye,Feet)<=S47Dossier::HabitLampNearM&&M->Freeform)M->Freeform->DossierHabitLamp(S47Dossier::KindOfVisit(VisitWho));
 // No body now, nothing to hold: the lamp is not left flickering for it.
 if(!Eye.IsSet()){LetAttentionGo();return;}
 const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
 FS47VisitAttention::FIn See;
 See.bCalm=bCalm;
 See.bLampOn=bLampOn;See.Lamp=In.Cam.Pos;See.BodyDist=FVector::Dist(*Eye,Feet);
 const FVector ToBody=*Eye-In.Cam.Pos;const double Reach=ToBody.Size();
 if(bLampOn&&Reach<FS47VisitAttention::BeamReach&&Reach>.1&&FVector::DotProduct(In.Cam.Forward,ToBody/Reach)>.9&&M->Web&&M->Web->GetWorld())
 {
  // The body itself takes no trace; anything real in between stops the beam.
  FHitResult Block;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47AttentionBeam),true);
  See.bBeam=!M->Web->GetWorld()->LineTraceSingleByChannel(Block,S47Three::ToUE(In.Cam.Pos),S47Three::ToUE(*Eye),ECC_Visibility,Q)||FVector::Dist(S47Three::ToThree(Block.ImpactPoint),*Eye)<1.;
  bBeamOnBody=See.bBeam;
 }
 // What it can hear, as it begins: running feet, the truck's door and starter, a voice on the set.
 const bool bRunning=Pace>2.4;
 const int32 RadioNow=M->FieldRadio?M->FieldRadio->MessagesHeard():0;
 if(bRunning&&!bWasRunning&&See.BodyDist<40){See.bNoise=true;See.Sound=Feet;}
 if(bDriving&&!bWasDriving&&See.BodyDist<60){See.bNoise=true;See.Sound=Feet;}
 // WEEKLY-CASE-20261109, patch 3: the starter turning over in a dead truck is heard as getting in is, each turn once.
 {static int32 TurnsSeen=0;const int32 Turns=M->World&&M->World->Trouble.Kind()==ES47Trouble::Stall?M->World->Trouble.Turns:0;if(bDriving&&Turns>TurnsSeen&&See.BodyDist<60){See.bNoise=true;See.Sound=Feet;}TurnsSeen=Turns;}
 // The set is the player's to carry, but not their noise: nobody chose that voice.
 const bool bSetSpoke=RadioNow!=RadioSeen&&See.BodyDist<30;
 if(bSetSpoke){See.bNoise=true;See.Sound=In.Cam.Pos-FVector(0,.4,0);}
 // PHYSICS-20261108: something thrown or dropped that it can hear (S47Noise), each one once: it turns to where it fell
 {static uint32 NoiseSeen=0;if(const auto Fell=S47Noise::Latest(.4);Fell&&Fell->Serial!=NoiseSeen&&Fell->What!=FS47IdleLure::NoiseName&&FVector::Dist(Fell->At,*Eye)<=S47Noise::Reach(Fell->Loudness)*1.5){NoiseSeen=Fell->Serial;See.bNoise=true;See.Sound=Fell->At;}}
 bWasRunning=bRunning;bWasDriving=bDriving;RadioSeen=RadioNow;
 const auto Before=Attention.Doing();
 // Frozen, it is still only looking: what comes after the look waits until it can move again.
 if(HoldLeftNow()<=0)Attention.Step(Dt,See,AttentionRoll>=0?AttentionRoll:FMath::FRand()); // (ALIEN-OWNER-20261123: the owner's freeze, for its Tall One; the flash's hold, for its Pale One)
 Lamp->Flicker(Attention.BlinkLevel(bCalm),TEXT("attention"));
 if(Attention.Doing()!=Before)
 {
  UE_LOG(LogTemp,Display,TEXT("S47: attention: %s, %.1f m off, lamp %d"),FS47VisitAttention::Name(Attention.Doing()),See.BodyDist,bLampOn);
  // Something for the ear when it stops: one small step, from where it is.
  if(Before==FS47VisitAttention::EDo::None&&M->Audio)M->Audio->Sfx(TEXT("stepConcrete0"),FS47Sound{.Gain=.2f,.Rate=.7f,.At=*Eye-FVector(0,1,0)});
  // The lamp's weak contact gives way altogether, for most of the moment. Calm flashes: it only unsettles it.
  if(Attention.Doing()==FS47VisitAttention::EDo::Blink&&!bCalm)Lamp->FlickerOut(.75);
  // A turn is only for the record if it was there to be seen. A lamp on it has been aimed at it, so that needs no asking.
  if(Attention.Doing()==FS47VisitAttention::EDo::Turn)
  {
   bool bRendered=bBodyOut&&VisitBody&&VisitBody->Rendered();
   if(VisitWho==0){const auto V=G->Individuals();bRendered=!V.IsEmpty()&&V[0].bRendered;}
   if(bSetSpoke)bSawSetTurn|=bRendered;else bSawTurn|=bRendered;
  }
 }
 if(VisitWho==0)
 {
  // A lamp is on the one it found; a noise is for all of them to hear.
  const auto Bodies=G->Individuals();
  if(Attention.Holding())G->HoldAttention(Attention.LookAt(),Attention.BackSpeed(),Attention.Heard(),Attention.Heard()||Bodies.IsEmpty()?int32(INDEX_NONE):Bodies[0].Id);
  else if(Before!=FS47VisitAttention::EDo::None)G->HoldAttention({},0,false);
 }
 // The set speaks up by itself; what that does is above, next time round.
 if(RadioIn>0&&M->FieldRadio&&M->FieldRadio->Owned()){RadioIn-=Dt;if(RadioIn<=0)M->FieldRadio->Message(TEXT("A voice on the set, too broken to make out."));}
}

// ANCHOR-FARM-20261203 (farm:lamp_edge): the hold let go and the choice dropped; its gaze line if it was holding.
void FS47FarmSite::LampEdgeDrop()
{
 if(bLampEdgeOn)S47Gaze::Close(TEXT("farm:lamp_edge"));
 if(bLampEdgeOn)S47ForcedGlance::Cancel(TEXT("farm:lamp_edge")); // FORCED-GLANCE-20261203: gone from the edge: no glance toward where it was
 bLampEdge=bLampEdgeOn=false;
}

void FS47FarmSite::EndVisit(bool bTaken)
{
 ClearForced(); // NEAR-CONTACT-20261117
 LampEdgeDrop(); // ANCHOR-FARM-20261203: its gaze line, the visit over while it stood at the lamp's edge
 if(bPlanBegan&&PlanNow.Who>=0){PlanEnd=bTaken?2:bPlanHigh?3:Visit>=2?1:4;PlanNow=FPlan();} // SCEN-ARROYO-20261121: how the planned visit ended (4: before it showed)
 if(M&&M->Rhythm)M->Rhythm->Ended(bField?TEXT("field_visit"):TEXT("site_visit"));
 const bool bWas=Visit>=2;
 // HORROR-LADDER-20261202: the one ladder let go; a hunt survived leaves the place wrong for the rest of the night (s47.farm.Aftermath)
 S47Felt::Release(S47Felt::VisitOwner);HuntHushDue=-1;
 const bool bHunted=bHuntedVisit;bHuntedVisit=false;
 if(M&&M->Freeform&&M->Player&&AftermathWith(AftermathOn(),bTaken,bHunted))
 {
  EndAfterLamp();StopAfterRadio();
  AfterNight=FS47FreeformSession::NightOf(M->Freeform->Clock());AfterAt=Middle;AfterArea=AreaId;AfterPostIn=0;
  const FS47Flashlight* AL=M->Night?M->Night->Flashlight.Get():nullptr;
  bAfterLamp=true;bAfterLampWas=AL&&AL->bOn;bAfterRadio=true;bAfterDroveWas=M->World&&M->World->bDriving;
  UE_LOG(LogTemp,Display,TEXT("S47: site visit aftermath at %s (night %d): no crickets there tonight, the lamp's next switching on, the drive away"),*Place,AfterNight);
 }
 Visit=4;VisitDwell=0;VisitUntil=0;bVisitTaken=false;bPlanAtSpot=false; // SCEN-WATERTANK-20261121
 LetAttentionGo();
 EndLure();
 // Over: the lamp steadies, and a truck not yet tried starts again.
 if(M&&M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(0,TEXT("visit"));
 if(bStallSet&&M&&M->World)M->World->bKeyStall=false;
 bStallSet=false;
 if(M&&M->Freeform&&M->Freeform->Taken&&!bTaken)M->Freeform->Taken->GiveUp();
 HideBody();
 if(M&&M->Night&&M->Night->Glimpses&&bWas)M->Night->Glimpses->DevClear();
 if(!M||!M->Freeform){RestoreHome();return;}
 UE_LOG(LogTemp,Display,TEXT("S47: site visit over at %s, taken %d, seen %d"),*Place,bTaken,bVisitSeen);
 // EVIDENCE-DOSSIER slice 2: a body was out at these marks: by daylight its prints are among them, and the counter reads by it
 if(bWas&&!bField&&Armed()){MarksWho=VisitWho;MarksWhoNight=FS47FreeformSession::NightOf(M->Freeform->Clock());}
 // Something really came, at the farm: the herd may be one short in the morning.
 if((bWas||bTaken)&&Place==TEXT("farm")&&M->Freeform->Aftermath)M->Freeform->Aftermath->AfterFarmVisit(M->Freeform->Clock());
 if(bVisitSeen&&!bTaken&&!M->Freeform->HasFinding(FindingId()+TEXT("_visit")))
 {
  // Only what the lamp and the noise really did, and only if it was seen at all (bVisitSeen).
  FString Did;
  if(Attention.bDidBack)Did+=TEXT(" It stopped when my lamp found it, looked back along the beam and drew away.");
  if(Attention.bDidBlink)Did+=TEXT(" My lamp went out for a moment while it looked at me.");
  if(bSawTurn)Did+=TEXT(" It turned toward a noise I made.");
  if(bSawSetTurn)Did+=TEXT(" It turned toward my field set when a voice came over it.");
  if(Lure.bDidStrike)Did+=TEXT(" It went to my truck, where I had left it running with the lights on, and struck the hood. The engine died.");
  else if(Lure.bDidTouch)Did+=TEXT(" It went to my truck, where I had left it running with the lights on, and put its hand on the hood. The lights stuttered.");
  FString Page=FString::Printf(TEXT("%s, after dark%s. Something came toward me.%s Then it was gone."),*Title,bField?TEXT(""):TEXT(", the night of the lights"),*Did);Page[0]=FChar::ToUpper(Page[0]);
  M->Freeform->RecordEvidence(FindingId()+TEXT("_visit"),Page);
  // EVIDENCE-DOSSIER: it was seen (bVisitSeen), and the visit knows which one came: its shape, in its file.
  M->Freeform->TagEvidence(FindingId()+TEXT("_visit"),S47Dossier::KindOfVisit(VisitWho),S47Dossier::EType::Shape);
 }
 RestoreHome();
 M->RequestAutosave();
}

bool FS47FarmSite::ByDaylight(double Clock){const double H=FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;return H>=6&&H<19;}
int32 FS47FarmSite::DaylightRead(int32 Seed,const FString& InPlace,int32 Day)
{
 const float R=FS47NightRhythm::Roll(Seed,Day,FCrc::StrCrc32(*InPlace));
 return R<.4f?0:R<.75f?1:2;
}
void FS47FarmSite::CastGround(TArray<S47Cast::FGround>& Out) const
{
 if(!bShown||!Armed()||bField||Raked()||!M||!M->Freeform)return;
 const int32 Night=SiteNight();
 S47Cast::FGround G;G.Night=Night;G.Until=ClearAt;G.Place=Title;G.Kind=TEXT("marks");
 // the mark nearest the player (Layout lays them on the ground)
 const FVector Me=M->Player?M->Player->Pos:Middle;
 double Best=1e9;
 for(const auto& C:Marks)if(const UStaticMeshComponent* P=C.Get())
 {
  const FVector At=S47Three::ToThree(P->GetComponentLocation());
  const double D=FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Me.X,Me.Z));
  if(D<Best){Best=D;G.At=FVector(At.X,At.Y-.015,At.Z);}
 }
 if(Best<1e9){G.Ref=FindingId()+FString::Printf(TEXT("_mark_d%d"),Night);G.Shape=S47Cast::EShape::Pad;Out.Add(G);}
 // FARM-HOOVES-20261118: the cattle's clearest print, at the patch's point (S47HoofPrints::Layout lays the clearest there)
 if(HoovesFor(Place,bField,Raked()))
 {
  S47Cast::FGround H;H.Night=Night;H.Until=ClearAt;H.Place=Title;H.Kind=TEXT("marks");H.Ref=HoofRef(FindingId(),Night);H.Shape=S47Cast::EShape::Hoof;
  const FVector Spot=HoofSpot(Middle);H.At=FVector(Spot.X,GroundAt(Spot.X,Middle.Y,Spot.Z),Spot.Z);
  Out.Add(H);
 }
 const int32 Who=MarksBy();
 if(Who<0)return;
 G.Ref=FindingId()+FString::Printf(TEXT("_prints_d%d"),Night);G.TagKey=DaylightId()+TEXT("_prints");G.Who=S47Dossier::KindOfVisit(Who);
 G.Shape=Who==1?S47Cast::EShape::Low:Who==2?S47Cast::EShape::Tall:S47Cast::EShape::Small;
 G.At=FVector(Middle.X+.9,GroundAt(Middle.X+.9,Middle.Y,Middle.Z),Middle.Z);
 Out.Add(G);
}
FString FS47FarmSite::DaylightId() const{return FString::Printf(TEXT("%s_daylight_d%d"),*FindingId(),M&&M->Freeform?M->Freeform->Day():0);}
FString FS47FarmSite::DaylightText(int32 Read,bool bFarm)
{
 if(bFarm)switch(Read)
 {
  case 0:return TEXT("Pasture at the Alderete place, by daylight. Hoof prints through most of the ring, and a length of baling wire dragged across it. Cattle would do this. All nine marks still lie the same way around.");
  case 1:return TEXT("Pasture at the Alderete place, by daylight. Nine shallow saucers, the same depth to a finger, the dirt pressed rather than dug. No tracks lead up to the ring, and there are plenty beside it.");
  default:return TEXT("Pasture at the Alderete place, by daylight. The soil in each mark has a thin crust that glitters like sugar. Under the middle one, a sliver of something, light as foil and cold. Kept for the test bench.");
 }
 switch(Read)
 {
  case 0:return TEXT("The marks by daylight. Oil and a tire scuff in two of them. The other seven are only dark.");
  case 1:return TEXT("The marks by daylight. No fainter than they were in the night, and the edges still sharp.");
  default:return TEXT("The marks by daylight. The surface in each has gone glassy and lifts in flakes. One flake is thinner than the rest, light as foil and cold. Kept for the test bench.");
 }
}
int32 FS47FarmSite::MarksBy() const
{
 // These marks: laid no later than the night it came (SiteNight), and not a field visit's open ground
 return MarksWho>=0&&Armed()&&!bField&&MarksWhoNight>=SiteNight()?MarksWho:-1;
}
FString FS47FarmSite::PrintsText(int32 Who)
{
 // EVIDENCE-DOSSIER slice 2: the table's GROUND column, by daylight. The low one's and the tall one's as their prints on the road's
 // shoulder are drawn (S47Hap::RoadTrackParts: fours a hand apart, about two and a half feet between them; single prints 1.15 m apart).
 switch(Who)
 {
  case 0:return TEXT(" Between the marks, small bare prints, narrow, and here and there a stone turned over with its damp side up.");
  case 1:return TEXT(" Across the ring, small prints in fours, close together, a hand apart, and at the edge they go off at a run.");
  case 2:return TEXT(" Going away from the ring, long narrow prints, a long stride apart, nearly four feet.");
  default:return FString();
 }
}
void FS47FarmSite::WarnAnimals()
{
 // EVIDENCE-DOSSIER slice 2: the animals the game has, by who comes (FS47AnimalWarn::ForVisit): a covey goes up ahead of the tall one,
 // a coyote stands and stares and then runs ahead of the crab, and ahead of the small ones the dogs bark and then all stop. Out on
 // foot only, as the warnings for the night's events are; the coyote's and the covey's own scripts say what is thought and kept.
 bAnimalsWent=false;bAnimalsTagged=false;bDogsHushed=true;AnimalsWho=VisitWho;
 if(!M||!M->Player||!M->World||M->World->bDriving||!M->Freeform)return;
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 FVector Way=Middle-Feet;Way.Y=0;
 if(Way.SizeSquared()<4.)Way=FVector(FMath::FRandRange(-1.f,1.f),0,FMath::FRandRange(-1.f,1.f));
 const FVector Threat=Feet+Way.GetSafeNormal()*60.;
 const FS47AnimalWarn::EKind Ahead=FS47AnimalWarn::ForVisit(VisitWho);
 FString Why;
 if(Ahead!=FS47AnimalWarn::EKind::None)
 {
  if(!M->Animals||!M->Animals->Warn(Ahead==FS47AnimalWarn::EKind::Birds,Threat,FS47AnimalWarn::Lead,Why)){UE_LOG(LogTemp,Display,TEXT("S47: site visit: no animals ahead of it here (%s)"),*Why);return;}
  FS47EventCtx Ctx;S47EventScript::Play(M,FS47AnimalWarn::ScriptOf(Ahead),Ctx);
 }
 else if(M->Audio)
 {
  // the dogs off that way: a few barks, then nothing (StepAnimals stops them and the night with them)
  for(int32 K=0;K<4;++K){FS47Sound O;O.At=Threat+FVector(FMath::FRandRange(-30.f,30.f),2,FMath::FRandRange(-30.f,30.f));O.Gain=.3f;O.Rate=FMath::FRandRange(.9f,1.1f);O.When=.5f*K;M->Audio->Sfx(K%2?TEXT("dog1"):TEXT("dog0"),O);}
  bDogsHushed=false;
 }
 else return;
 bAnimalsWent=true;
 FS47Happenings::TellOther(M,TEXT("animal warning"),Place); // M1-MEASURE-20261113: put near the player, heard or seen
 UE_LOG(LogTemp,Display,TEXT("S47: site visit: the animals first (%s)"),Ahead==FS47AnimalWarn::EKind::Birds?TEXT("a covey goes up"):Ahead==FS47AnimalWarn::EKind::Coyote?TEXT("a coyote stands and stares"):TEXT("the dogs bark, then stop"));
}
void FS47FarmSite::StepAnimals(bool bAway)
{
 if(!bAnimalsWent||!M||!M->Freeform)return;
 if(!bDogsHushed&&VisitAge>=2.2)
 {
  bDogsHushed=true;
  if(M->Audio&&M->Audio->Night)M->Audio->Night->Hush(25,.03,.15,4.);
  if(M->UI)M->UI->Thought(TEXT("Even the dogs went quiet."),4.f);
 }
 // Seen or heard by now, still there: it is the file's, by who came
 if(!bAnimalsTagged&&VisitAge>=3.&&!bAway)
 {
  bAnimalsTagged=true;
  M->Freeform->TagEvidence(FindingId()+FString::Printf(TEXT("_animals_d%d"),FS47FreeformSession::NightOf(M->Freeform->Clock())),S47Dossier::KindOfVisit(AnimalsWho),S47Dossier::EType::Animals);
 }
}
FString FS47FarmSite::Label() const
{
 if(!bActive||!Armed()||bField||Raked())return FString();
 if(M&&M->Freeform&&ByDaylight(M->Freeform->Clock()))return M->Freeform->HasFinding(DaylightId())?TEXT("Pressed ground / already looked at by daylight"):TEXT("Pressed ground / look again by daylight");
 return M&&M->Freeform&&M->Freeform->HasFinding(FindingId())?TEXT("Pressed ground / already noted"):TEXT("Pressed ground / look closer");
}

bool FS47FarmSite::Use()
{
 if(!bActive||!Armed()||bField||Raked()||!M||!M->UI||!M->Freeform)return false;
 const bool bNew=!M->Freeform->HasFinding(FindingId());
 const bool bFarm=Place==TEXT("farm");
 if(ByDaylight(M->Freeform->Clock()))
 {
  const FString Id=DaylightId();const int32 Read=DaylightRead(M->Freeform->Seed(),Place,M->Freeform->Day());
  // EVIDENCE-DOSSIER slice 2: what came to the marks left its prints among them; read on the page, they are its file's GROUND
  const int32 Who=MarksBy();
  const bool bFirst=!M->Freeform->HasFinding(Id);const FString Page=DaylightText(Read,bFarm)+PrintsText(Who);
  if(Who>=0)M->Freeform->TagEvidence(Id+TEXT("_prints"),S47Dossier::KindOfVisit(Who),S47Dossier::EType::Ground,MarksWhoNight);
  if(bFirst)
  {
   M->Freeform->RecordEvidence(Id,Page);
   if(Read==2)M->Freeform->AddItem(TEXT("fragment"),1);
   UE_LOG(LogTemp,Display,TEXT("S47: daylight look at %s: reading %d"),*Place,Read);
   M->RequestAutosave();
  }
  M->UI->Open(S47Kit::Shell(M->UI,Title.ToUpper(),S47Kit::Col({S47Kit::Text(Page),S47Kit::Small(bFirst?TEXT("Kept as a field record. The marks won't last past noon."):TEXT("Already in your field records."))}),760)); // D45-20261110: plain words
  return true;
 }
 if(bNew)M->Freeform->RecordEvidence(FindingId(),bFarm
  ?FString(TEXT("Pasture at the Alderete place, the night of the lights. Nine pressed marks in a ring about thirty feet across, the grass darkened and laid flat. Cattle could do it, or a truck, or kids. Worth a second look by daylight."))
  :FString::Printf(TEXT("Open ground %s %s, the night of the lights. Nine dark marks in a ring about %s feet across. A truck could have stood here, or something got spilled. Worth a second look by daylight."),OpenGround()?TEXT("at"):TEXT("outside"),*Title,OpenGround()?TEXT("thirty"):TEXT("fifteen")));
 TArray<S47Kit::FW> Rows={
  S47Kit::Text(bFarm?TEXT("Nine marks in a ring, about thirty feet across. The grass is laid flat and darkened, and it is dry here when the ground beside it is not."):OpenGround()?TEXT("Nine dark marks in a ring, about thirty feet across. The dirt in each is pressed down smooth and flat."):TEXT("Nine dark marks in a ring, about fifteen feet across. Each one is pressed smooth into the ground.")),
  S47Kit::Small(bNew?TEXT("Kept as a field record."):TEXT("Already in your field records."))};
 if(M->Freeform->TripCamera&&M->Freeform->TripCamera->CanSet())
 {
  const FString Where=Title;
  Rows.Add(S47Kit::Button(TEXT("Leave the trip camera by the marks until morning"),[this,Where]{M->Freeform->TripCamera->SetHere(Where,true);if(M->UI)M->UI->Close(true);}));
 }
 if(const TSharedPtr<FS47TrailCamera> Trail=M->Freeform->TrailCamera;Trail&&Trail->Owned()&&!Trail->Out()) // TRAIL-CAM-20261114
 {
  const FString Where=Title;const FString Why=Trail->CannotSet();
  Rows.Add(S47Kit::Button(TEXT("Strap the trail camera to a post by the marks, facing the way you look"),[this,Trail,Where]{if(Trail->SetHere(Where)&&M->UI)M->UI->Close(true);},false,Why.IsEmpty(),Why));
 }
 M->UI->Open(S47Kit::Shell(M->UI,Title.ToUpper(),S47Kit::Col(Rows),760));
 if(bNew)M->RequestAutosave();
 return true;
}

// ---------------------------------------------------------------- PT-FEEDER-20261109: what a reported place gives
int32 FS47FarmSite::SiteNight() const{return ClearAt>0?FS47FreeformSession::NightOf(ClearAt)-1:0;}
bool FS47FarmSite::CheckedIn(const FS47FreeformSession& F,const FString& InPlace,int32 Night,bool bEmpty)
{
 if(bEmpty||F.HasFinding(ArrivalKey(InPlace,Night)))return true;
 // The marks looked at, at night or by daylight (the morning after is still the marks' night until eight).
 const FString Marks=InPlace==TEXT("farm")?FString(TEXT("farm_trace")):TEXT("lights_trace_")+InPlace;
 return F.HasFinding(Marks)||F.HasFinding(FString::Printf(TEXT("%s_daylight_d%d"),*Marks,Night))||F.HasFinding(FString::Printf(TEXT("%s_daylight_d%d"),*Marks,Night+1));
}
bool FS47FarmSite::Checked() const
{
 if(bField||!Armed()||!M||!M->Freeform)return false;
 return CheckedIn(*M->Freeform,Place,SiteNight(),bCheckedEmpty);
}
void FS47FarmSite::YieldTo(const TCHAR* Why)
{
 // A meeting already under way is not cut off: the rhythm keeps the big night from starting on top of one anyway.
 if(bField||ClearAt<=0||(Visit>=1&&Visit<=3))return;
 const bool bHad=Visit==0||bFalseCall||!bNudged;
 Visit=4;bFalseCall=false;bNudged=true;bYielded=true;
 if(bHad)UE_LOG(LogTemp,Display,TEXT("S47: lights site %s yields to %s: the marks stay, nothing comes to them tonight"),*Place,Why);
 if(M)M->RequestAutosave();
}
// The time words, from the clock: at dusk to eight, after dark to ten, late in the evening to midnight, past midnight to two, the small
// hours to six, and by day the morning (to noon) or by daylight. A night tier at dusk has nothing to do with the clock's word (CRIT9).
FString FS47FarmSite::ArrivalWhen(int32 Tier,double Hour)
{
 if(Hour<0)
 {
  static const TCHAR* const ByTier[ArrivalTiers]={TEXT(", after dark"),TEXT(", past midnight"),TEXT(", in the small hours"),TEXT(", in the morning")};
  return ByTier[FMath::Clamp(Tier,0,ArrivalTiers-1)];
 }
 const double H=FMath::Fmod(Hour,24.);
 if(H>=6&&H<19)return H<12?TEXT(", in the morning"):TEXT(", by daylight");
 if(H>=19&&H<20)return TEXT(", at dusk");
 if(H>=20&&H<22)return TEXT(", after dark");
 if(H>=22)return TEXT(", late in the evening");
 return H<2?TEXT(", past midnight"):TEXT(", in the small hours");
}
FString FS47FarmSite::ArrivalText(int32 Tier,int32 Pick,const FString& InTitle,double Hour)
{
 // Written as the player would note it: what is there, never what it means. The night's hour decides how much is there.
 static const TCHAR* const Lines[ArrivalTiers][ArrivalPicks]={
  {TEXT("{t}{when}. A few steps off, nine dark patches in the dirt, and the air over them smells of hot dust and struck matches, like a fuse gone. Somebody's truck, maybe."),
   TEXT("{t}{when}. A ring of dark patches in the dirt a few steps off, and a smell like a blown transformer, stronger inside the ring than out of it.")},
  {TEXT("{t}{when}. Round the dark patches in the dirt the grass is singed brown at the tips, every blade on the side toward the middle. No fire ring, no ash, no bottles."),
   TEXT("{t}{when}. The brush beside the dark patches in the dirt is scorched on one side only, as if something hot had stood low over them. The ground in the ring is dry, the ground beside it damp.")},
  {TEXT("{t}{when}. A jackrabbit lies at the edge of the dark patches in the dirt, on its side with its eyes open, not a mark on it. The ground under it is still warm."),
   TEXT("{t}{when}. Three sparrows lie at the edge of the dark patches in the dirt, side by side, not a mark on them. Nothing has been at them. The air in the ring smells of struck matches.")},
  {TEXT("{t}{when}. Nine dark patches in the dirt, the grass round them singed brown at the tips. A jackrabbit lies dead at the edge of them, not a mark on it."),
   TEXT("{t}{when}. Nine dark patches in the dirt. The brush beside them is scorched on one side only, and dead moths lie all over the ring.")}};
 FString Page=FString(Lines[FMath::Clamp(Tier,0,ArrivalTiers-1)][FMath::Clamp(Pick,0,ArrivalPicks-1)]).Replace(TEXT("{t}"),*InTitle).Replace(TEXT("{when}"),*ArrivalWhen(Tier,Hour));
 if(!Page.IsEmpty())Page[0]=FChar::ToUpper(Page[0]);
 return Page;
}
FString FS47FarmSite::ArrivalToast(int32 Tier)
{
 static const TCHAR* const Says[ArrivalTiers]={
  TEXT("FIELD / A smell of struck matches, and dark patches in the dirt a few steps off. Kept in your notebook; look closer at the marks."),
  TEXT("FIELD / Singed grass round dark patches in the dirt a few steps off. Kept in your notebook; look closer at the marks."),
  TEXT("FIELD / Something dead at the edge of dark patches in the dirt a few steps off. Kept in your notebook; look closer at the marks."),
  TEXT("FIELD / The marks by daylight, a few steps off, and what the night left by them. Kept in your notebook.")};
 return Says[FMath::Clamp(Tier,0,ArrivalTiers-1)];
}
void FS47FarmSite::StepArrival(double Dist)
{
 if(bField||!Armed()||Raked()||!M||!M->Freeform||!M->World||M->World->bDriving||Dist>ArriveWithin)return;
 auto& F=*M->Freeform;
 const int32 Night=SiteNight();const FString Key=ArrivalKey(Place,Night);
 S47NightShape::Arrived(Night,F.Clock(),FString::Printf(TEXT("the field site %s"),*Place)); // NIGHT-SHAPE-20261203: tonight's site reached (only its own night counts)
 if(F.HasFinding(Key))return;
 const double Clock=F.Clock();
 const int32 Tier=ByDaylight(Clock)?3:int32(S47NightTiers::AtClockPlace(Clock,FS47FreeformSession::NightOf(Clock),F.AwayOutdoorsNow())); // DARK-OUT-20261117
 const int32 Pick=FMath::Clamp(int32(FS47NightRhythm::Roll(F.Seed(),Night,FCrc::StrCrc32(*Place)^0x41525256u)*ArrivalPicks),0,ArrivalPicks-1);
 F.RecordEvidence(Key,ArrivalText(Tier,Pick,Title,FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.));
 if(M->UI)M->UI->Toast(ArrivalToast(Tier),7);
 UE_LOG(LogTemp,Display,TEXT("S47: lights site %s: arrival record kept (tier %d, pick %d, %.0f m from the marks), visit %d"),*Place,Tier,Pick,Dist,Visit);
 M->RequestAutosave();
}
void FS47FarmSite::StepFigure(double Dt,double Dist)
{
 // Nothing is coming to these marks (the dice said so), and the hour allows a glimpse: a while after the player has found them, a
 // figure may stand far off past them (FS47Happenings' horizon_figure, asked as the night asks it: the rhythm, the tier, on foot).
 // Once for these marks. Not when the big night has the night (YieldTo).
 if(bFigureAsked||bField||bYielded||Visit!=4||!Armed()||Raked()||!M||!M->Freeform||!M->World||M->World->bDriving||Dist>60)return;
 auto& F=*M->Freeform;const double Clock=F.Clock();
 if(ByDaylight(Clock)||!S47NightTiers::AllowsAt(ES47Allowed::Glimpse,FMath::Fmod(Clock,86400.)/3600.,FS47FreeformSession::NightOf(Clock),F.AwayOutdoorsNow()))return; // DARK-OUT-20261117
 if(!F.HasFinding(ArrivalKey(Place,SiteNight()))){FigureIn=0;return;}
 FigureIn+=Dt;if(FigureIn<20)return;
 bFigureAsked=true;
 FString Why;const bool bCame=F.Happenings&&F.Happenings->Request(TEXT("horizon_figure"),Why);
 UE_LOG(LogTemp,Display,TEXT("S47: lights site %s: a figure far off past the marks: %s"),*Place,bCame?TEXT("it stands there"):*(TEXT("not tonight, ")+Why));
}

// IDLE-LURE-20261112 (Tom, 12 Nov): the truck left idling near a visit (US47World::IdleTruckNow) draws the body out now to it for a
// while: round it, into its lamps, a hand on the hood (the lamps falter, the engine coughs, a hand in the frost), and left alone
// there some visits it strikes the hood and the engine stalls. FS47IdleLure decides; this measures and carries it out.
void FS47FarmSite::StepLure(double Dt)
{
 LureGoal.Reset();LureFace.Reset();
 if(!M||!M->World||!M->Player||!M->Freeform||Lure.Over()){if(bLureLamp)RestoreLureLamp();return;}
 auto G=M->Night?M->Night->Glimpses:TSharedPtr<FS47Glimpses>();
 FS47Truck* Truck=M->World->IdleTruckNow();
 // The body out now: the small one's own brain, or the moved one.
 TOptional<FVector> Body;int32 SmallId=INDEX_NONE;bool bHunting=false;
 if(VisitWho==0){if(G){const auto V=G->Individuals();if(!V.IsEmpty()){Body=V[0].Pos;SmallId=V[0].Id;bHunting=V[0].Mode==FS47RoswellBrain::EMode::Hunt;}}}
 else if(bBodyOut)Body=BodyAt;
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const auto Flat=[](const FVector& From,const FVector& To){return FVector2D::Distance(FVector2D(From.X,From.Z),FVector2D(To.X,To.Z));};
 const double Clock=M->Freeform->Clock();
 FVector Mid=FVector::ZeroVector,Fwd(0,0,-1),Lamps=FVector::ZeroVector;
 if(Truck)
 {
  // (the drive's heading: forward is -sin, -cos, as FS47DriveController moves it)
  Mid=Truck->Position;const double Heading=Truck->Rotation.Y;Fwd=FVector(-FMath::Sin(Heading),0,-FMath::Cos(Heading));
  LureHood=Mid+Fwd*(Truck->HalfLength()+.55);Lamps=Mid+Fwd*(Truck->HalfLength()+3.2);
 }
 using EL=FS47IdleLure::EPart;
 const auto GoalOf=[&](EL Part)->TOptional<FVector>
 {
  if(!Truck||!Body)return {};
  switch(Part)
  {
  case EL::Drawn:{FVector Side=FVector(Body->X-Mid.X,0,Body->Z-Mid.Z).GetSafeNormal();if(Side.IsNearlyZero())Side=-Fwd;return Mid+Side*FS47IdleLure::RingRadius;}
  case EL::Circle:{const double Round=LureRingFrom+Lure.RingTurn();return Mid+FVector(FMath::Cos(Round),0,FMath::Sin(Round))*FS47IdleLure::RingRadius;}
  case EL::Beam:return Lamps;
  case EL::Touch:case EL::Wait:case EL::Irked:return LureHood;
  default:return {};
  }
 };
 FS47IdleLure::FIn In;
 In.bIdling=Truck!=nullptr;
 // Inside a visit already in their hours; this says so again by the tiers (a developer's test visit is let through).
 In.bHours=bTestNoticed||S47NightTiers::AllowsAt(ES47Allowed::Full,FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.,FS47FreeformSession::NightOf(Clock),M->Freeform->AwayOutdoorsNow()); // DARK-OUT-20261117
 In.bFree=Body.IsSet()&&Visit==2&&!bHunting&&!RuleBreak.Active()&&(VisitWho==0||BodyClock>=BodyWaitSeconds());
 In.bPlayerNear=M->World->bDriving||(Truck&&Flat(Feet,Mid)<FS47IdleLure::PlayerNear);
 In.BodyToTruck=Truck&&Body?Flat(*Body,Mid):100.;
 {const TOptional<FVector> Now=GoalOf(Lure.Part());In.ToGoal=Now&&Body?Flat(*Body,*Now):100.;}
 const EL Was=Lure.Part();
 Lure.Step(Dt,In,LureRoll>=0?LureRoll:FMath::FRand());
 if(Lure.Part()!=Was)
 {
  if(Was==EL::None)LureRoll=-1;
  if(Lure.Part()==EL::Circle&&Body)LureRingFrom=FMath::Atan2(Body->Z-Mid.Z,Body->X-Mid.X);
  UE_LOG(LogTemp,Display,TEXT("S47: idle lure: part %d, kind %d, %.1f m from the truck, player %.1f m from it"),int32(Lure.Part()),VisitWho,In.BodyToTruck,Truck?Flat(Feet,Mid):-1.);
 }
 // The hand on the hood: a handprint in the frost on the glass, the engine coughs twice, the lamps falter (below), a soft knock.
 if(Lure.TakeTouched()&&Truck)
 {
  Truck->SetFrost(FMath::Max(Truck->Frosted(),.6));Truck->SetFrostHand(true);FrostTruck=Truck;FrostDriven=0;
  if(FS47EngineSound* Eng=M->World->EngineSound())Eng->Cough(.9);
  LureCoughIn=1.4;
  if(M->Audio)M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.3f,.Rate=.6f,.At=LureHood+FVector(0,1,0)});
  if(M->Freeform->Attention)M->Freeform->Attention->Add(3,TEXT("a visit's body at the idling truck"));
  if(M->UI&&Flat(Feet,Mid)<90)M->UI->Thought(TEXT("Something is at the truck. The lights just stuttered."),4.f);
  if(Flat(Feet,Mid)<90&&!bTestNoticed)FS47Happenings::TellOther(M,TEXT("idle lure"),Place); // M1-MEASURE-20261113: told by the same thought
  UE_LOG(LogTemp,Display,TEXT("S47: idle lure: a hand on the hood, frost hand, the lamps falter"));
 }
 if(LureCoughIn>0)
 {
  LureCoughIn-=Dt;
  if(LureCoughIn<=0&&Truck)if(FS47EngineSound* Eng=M->World->EngineSound())Eng->Cough(.6);
 }
 const bool bCalm=M->Flow&&M->Flow->bCalmFlash;
 if(Truck&&Lure.Part()==EL::Touch)
 {
  if(LureLampTruck&&LureLampTruck!=Truck)RestoreLureLamp();
  Truck->SetLightLevel(Lure.LampLevel(bCalm));bLureLamp=true;LureLampTruck=Truck;
 }
 else if(bLureLamp)RestoreLureLamp();
 // Left alone at it: a heavy bang, a dent, and the engine stalls, dark. The key starts it again, not the first time (bKeyStall,
 // kept past the visit's end: bStallSet no longer clears it). Never more than that.
 if(Lure.TakeStruck()&&Truck)
 {
  if(M->Audio)
  {
   const FVector Bang=LureHood+FVector(0,.9,0);
   M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.95f,.Rate=.55f,.At=Bang});
   M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.5f,.Rate=.45f,.At=Bang,.When=.04f});
   M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.8f,.Rate=.5f,.At=Bang,.When=.32f});
  }
  if(bLureLamp)RestoreLureLamp();
  M->World->bKeyStall=true;bStallSet=false;
  M->World->EndIdle(true);
  if(M->Freeform->Attention)M->Freeform->Attention->Add(6,TEXT("a visit's body struck the idling truck"));
  if(M->UI&&Flat(Feet,Mid)<90)M->UI->Thought(TEXT("A bang from the truck. The engine has stopped, and the lights with it."),5.f);
  if(Flat(Feet,Mid)<90&&!bTestNoticed)FS47Happenings::TellOther(M,TEXT("idle lure"),Place); // M1-MEASURE-20261113
  M->Freeform->RecordEvidence(FindingId()+TEXT("_dent"),FString::Printf(TEXT("%s, %s. I had left the truck running with the lights on. Something came to it, went round it and stood in the lights, then struck the hood. The engine died. There is a dent in the hood the size of a hand, and a handprint in the frost on the glass."),*S47Script::PlayerClock(Clock),*Title));
  UE_LOG(LogTemp,Display,TEXT("S47: idle lure: it struck the hood, the engine stalled (the key wants turning)"));
 }
 if(Lure.TakeLetGo()){EndLure();UE_LOG(LogTemp,Display,TEXT("S47: idle lure: over, touched %d, struck %d"),Lure.bDidTouch,Lure.bDidStrike);return;}
 if(!Lure.Active()||!Body)return;
 const TOptional<FVector> Goal=GoalOf(Lure.Part());
 if(VisitWho!=0)
 {
  // The moved body: StepBody walks it there and turns it (it looks where it goes, then at the truck).
  if(Goal){LureGoal=*Goal;LureFace=Flat(*Body,*Goal)>FS47IdleLure::Reached*.6?*Goal:(Lure.Part()==EL::Beam?LureHood:Mid);}
  else{LureGoal=*Body;LureFace=LureHood;}
  return;
 }
 if(!G)return;
 // The small one has its own brain: it hears the engine (S47Noise) and goes to look, a stretch at a time; there, it stands and faces
 // the truck as if it heard something in it.
 const double Far=Goal?Flat(*Body,*Goal):0.;
 if(Goal&&Far>FS47IdleLure::Reached)
 {
  if(bLureHeld){bLureHeld=false;G->HoldAttention({},0,false);}
  LureNoiseIn-=Dt;
  if(LureNoiseIn<=0)
  {
   LureNoiseIn=1.;
   FVector Crumb=*Goal;
   if(Far>14)Crumb=*Body+FVector(Goal->X-Body->X,0,Goal->Z-Body->Z)/Far*14.;
   Crumb.Y=GroundAt(Crumb.X,Mid.Y,Crumb.Z);
   S47Noise::Make(Crumb+FVector(0,.3,0),2.,FS47IdleLure::NoiseName);
  }
 }
 else if(!Attention.Holding())
 {
  G->HoldAttention((Lure.Part()==EL::Beam?LureHood:Mid)+FVector(0,.9,0),0,true,SmallId);bLureHeld=true;
 }
}

void FS47FarmSite::EndLure()
{
 if(bLureLamp)RestoreLureLamp();
 if(bLureHeld){bLureHeld=false;if(M&&M->Night&&M->Night->Glimpses)M->Night->Glimpses->HoldAttention({},0,false);}
 LureGoal.Reset();LureFace.Reset();LureCoughIn=-1;
}

FS47Truck* FS47FarmSite::LiveTruck(FS47Truck* T) const
{
 return T&&M&&IsValid(M->World)&&M->World->OwnsTruck(T)?T:nullptr;
}

void FS47FarmSite::RestoreLureLamp()
{
 // On the truck that was dimmed, not on whatever idles now: got into, or died dark, IdleTruckNow is null (critic 12 Nov).
 bLureLamp=false;
 if(FS47Truck* T=LiveTruck(LureLampTruck))T->SetLightLevel(1);
 LureLampTruck=nullptr;
}

// The hand stays in the frost until the truck is driven again; then the defroster takes it in a few seconds.
void FS47FarmSite::StepFrost(double Dt)
{
 if(!FrostTruck||!M||!IsValid(M->World)||!M->World->bDriving)return;
 // Critic 12 Nov: a truck that is no longer the world's is let go, never touched.
 if(!LiveTruck(FrostTruck)){FrostTruck=nullptr;return;}
 FrostDriven+=Dt;
 const double K=FMath::Clamp(.6*(1.-(FrostDriven-4.)/6.),0.,.6);
 if(M->World->CabTruck()==FrostTruck)FrostTruck->SetFrost(K);
 if(K<=0){FrostTruck->SetFrost(0);FrostTruck->SetFrostHand(false);FrostTruck=nullptr;}
}
