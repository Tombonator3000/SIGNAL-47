#include "S47Happenings.h"
#include "S47Attention.h"
#include "S47Audio.h"
#include "S47ScenSounds.h"
#include "S47Dossier.h"
#include "S47Drive.h"
#include "S47EventPlaces.h"
#include "S47EyeGlint.h"
#include "S47FarmSite.h"
#include "S47FieldRadio.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Glimpses.h"
#include "S47Haulroad.h"
#include "S47Cryptid.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightTiers.h"
#include "S47OpenLand.h"
#include "S47Rhythm.h"
#include "S47Seen.h"
#include "S47Sneak.h"
#include "S47Taken.h"
#include "S47Tape.h"
#include "S47Three.h"
#include "S47Tripo5.h"
#include "S47Trouble.h"
#include "S47Truck.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47Web.h"
#include "S47World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Haulroad,Log,All);

// SCEN-HAULROAD-20261122 (S47Haulroad.h): scenario N in the world. What FS47Haulroad says is drawn with what the game has: Tom's static Tripo
// figure "petare" (S47Tripo5, no rig yet: each still where it stands, and moved between its spots), two eyeshine dots each (the crawler's
// way: SCEN-READABLE-20261121), the engine's basic shapes for the prints on the shoulder, on the hood and along the trail, the holes in the
// wash's bank and the reflector post with its hair (no new asset), the rabbits prop for the jackrabbits, the CB's crackle and clicks, the
// truck's stall, the thud and the metal tap, the made breath; the records, the dossier's tags, the attention, the danger count, FS47Taken,
// the map. Without the private figure (a build from Git alone) only their eyes are drawn.
namespace S47Hap
{
 FString ClockText(double Clock);
 double HourOf(double Clock);
}
namespace S47HaulroadPlayLocal
{
 const TCHAR* const Ball=TEXT("/Engine/BasicShapes/Sphere.Sphere");
 const TCHAR* const Cyl=TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
 const TCHAR* const BaseMat=TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
 const TCHAR* const PhotoKind=TEXT("glimpse_petare"); // the camera's claim (TRIPO5-20261121's photograph group for it)
 const TCHAR* const TakeTitle=TEXT("The highway pull-off south of Caliche");
 constexpr uint32 EyeTint=0xe6ffb0,PrintTint=0x2c241d,HoodTint=0x5a5044,HoleTint=0x060504,SpoilTint=0x8c7658,PostTint=0xd9d4c6,ReflectorTint=0xc8781e,HairTint=0x2a1d14;
 constexpr int32 StoodPrints=4,HoodPrints=6,DenHoles=3,DenParts=DenHoles*2+2,PostParts=5;
 // SCEN-DOSSIER-JN-20261122: its own dossier kind, the one on the haul road (S47Dossier::EKind::Haul), as the camera's claim of
 // "glimpse_petare" is now (its own S47Tripo5 group). s47.dossier.Later 0: the small ones' file, as before (and the camera's claim theirs).
 S47Dossier::EKind Folder(){return S47Dossier::LaterOwn()?S47Dossier::EKind::Haul:S47Dossier::EKind::Small;}
 constexpr FS47Attention::EKind Mind=FS47Attention::EKind::Small;
 bool Daylight(double Clock){const double H=S47Hap::HourOf(Clock);return H>=6.2&&H<19.6;}
 bool OnRoadGround(const FString& Area){return Area==TEXT("road")||Area==TEXT("diner");}
 FString Key(const TCHAR* What,int32 Night){return FString::Printf(TEXT("haulroad_%s_d%d"),What,Night);}
 const TCHAR* WayWord(double Az)
 {
  static const TCHAR* const Ways[8]={TEXT("north"),TEXT("north-east"),TEXT("east"),TEXT("south-east"),TEXT("south"),TEXT("south-west"),TEXT("west"),TEXT("north-west")};
  return Ways[int32(FMath::Fmod(FMath::Fmod(Az,360.)+360.+22.5,360.)/45.)%8];
 }
 void PoseC(UStaticMeshComponent* C,const FVector& Foot,double Yaw,const FVector& Size)
 {
  if(!C)return;
  double E[16];S47Three::Compose(Foot,S47Three::Euler(0,Yaw,0),Size,E);
  C->SetWorldTransform(S47Three::MatToUE(E));
 }
 // FIGURE-LIFE-20261122: a body where its life has it (the breath, the sway, the lean in its turn), and a speck turned with it (no
 // string made for the turn, as S47Three::Euler would).
 void PoseLifeC(UStaticMeshComponent* C,const S47FigureLife::FPose& L)
 {
  if(!C)return;
  double E[16];S47Three::Compose(L.Foot,L.Turn(),L.Scale,E);
  C->SetWorldTransform(S47Three::MatToUE(E));
 }
 void PoseDotC(UStaticMeshComponent* C,const FVector& At,const FQuat& Turn,double Size)
 {
  if(!C)return;
  double E[16];S47Three::Compose(At,Turn,FVector(Size),E);
  C->SetWorldTransform(S47Three::MatToUE(E));
 }
 void ShowC(UStaticMeshComponent* C,bool bOn){if(C&&C->IsVisible()!=bOn)C->SetVisibility(bOn);}
 // A point On the figure's own frame (x across, y up, z toward its face) at its foot turned Yaw.
 FVector OnFigure(const FVector& Foot,double Yaw,const FVector& On)
 {
  const double C=FMath::Cos(Yaw),S=FMath::Sin(Yaw);
  return Foot+FVector(On.X*C+On.Z*S,On.Y,-On.X*S+On.Z*C);
 }
 // The bonnet's top (truck-local y, the ground 0) at truck-local Z (the nose toward -z): where the boldest crouches, its prints lie and
 // the lamp finds them. (The d173 test, 22 Nov: a flat 1.0 for the Jeeps was a third of a metre under Jeep 2's bonnet: the prints drawn
 // inside it, the figure's feet in the engine, and the find's sight line ending inside the truck, never clear.) Jeep 2: its generator's
 // bonnet (r14: Tools/tripofleet/jeep2_body.py at a0b03cb4e, hood_h from Y0 to Y1: 1.445 m at the cowl, z -0.455, down to 1.22 at the
 // rolled front edge, z -1.582) and the raised centre panel 8 mm over it. The source Tripo Jeep: its hood faces above 1.31 and the
 // grille's top at 1.43 (jeep_lookdev.py). The old exported truck: 1.15, as before. JEEP2-ROUND2-20261122: the round-15 body
 // (FS47Truck::Jeep2R15, told by its own size) has the four-view's lower, flatter bonnet: 1.385 m at the cowl down to 1.285 at the rolled
 // front edge (jeep2_body.py now: HOOD0, HOOD_FALL). Both exports read back (22 Nov) where the game puts things, at the prints' x +-0.1
 // and the foot's x 0.08 over every print's z and the middle: the panel is at this height to 0.1 mm. Only the centre crease, within
 // 1.6 cm of x 0, stands 11 to 14 mm higher, and the find's point (HoodMid with PrintLift, on x 0) is still a millimetre over it.
 constexpr double JeepCowl=.455,JeepNose=1.582;
 double HoodTop(const FS47Truck& T,double Z)
 {
  if(T.Jeep2Cab())
  {
   const double Back=FMath::Clamp(-Z,JeepCowl,JeepNose),K=(Back-JeepCowl)/(JeepNose-JeepCowl);
   return (T.Jeep2R15()?1.385-.10*K:1.445-.225*K)+.008;
  }
  return T.TripoJeep()?1.44:1.15;
 }
 // Where the hood's prints run, truck-local z, the I-th of N from the glass toward the nose (on a Jeep, short of its rolled front edge).
 double HoodPrintZ(const FS47Truck& T,int32 I,int32 N)
 {
  const double From=-.62,To=T.TripoJeep()?-(JeepNose-.1):-.62-(T.HalfLength()-.85);
  return From+(To-From)*I/double(FMath::Max(1,N-1));
 }
 // The middle of the hood, truck-local: where the boldest crouches; the prints lie PrintLift over the paint, where the lamp looks for them.
 FVector HoodMid(const FS47Truck& T){const double Z=-T.HalfLength()*.5;return FVector(0,HoodTop(T,Z),Z);}
 constexpr double PrintLift=.015;
}

struct FS47HaulWorld
{
 using FC=TWeakObjectPtr<UStaticMeshComponent>;
 static constexpr int32 NF=FS47Haulroad::MaxFigures;
 FString Area;
 bool bBuilt=false,bBody=false;
 double BodyH=.9;
 FC Body[NF];
 FC Eye[NF][2];
 TWeakObjectPtr<UMaterialInstanceDynamic> EyeMat[NF];
 double EyePower[NF]={-1,-1,-1};
 FC Stood[NF*S47HaulroadPlayLocal::StoodPrints];
 FC Trail[FS47Haulroad::TrailPrints];
 FC Hood[S47HaulroadPlayLocal::HoodPrints];
 FC Den[S47HaulroadPlayLocal::DenParts];
 FC Post[S47HaulroadPlayLocal::PostParts];
 // Where the leavings were posed (world, Three), so that the finds need no lookup each frame; and for which night.
 FVector StoodAt[NF]={FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector};
 FVector TrailEnd=FVector::ZeroVector,DenAt=FVector::ZeroVector,HairAt=FVector::ZeroVector,TrailFrom=FVector::ZeroVector,PostBase=FVector::ZeroVector;
 int32 StoodPosed=-1,TrailPosed=-1;bool bDenPosed=false,bPostPosed=false,bStoodNear=false,bTrailNear=false,bDenNear=false,bPostNear=false;
 // The catalogue's two places, found once by name (its list is fixed once built and its pointers stay good: S47EventPlaces.h); found
 // again only if that list is another. Not cleared with the parts.
 const FS47EventPlace* PlacePl=nullptr;const FS47EventPlace* DenPl=nullptr;const FS47EventPlace* PlacesData=nullptr;int32 PlacesNum=-1;
 // The night's room for a danger, read twice a second while they are out (not each frame), and the last answer said in the log.
 double RoomIn=0;bool bRoom=false;int8 RoomSaid=-1;
 FVector2D Was[NF]={FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector};
 double Yaw[NF]={0,0,0};
 double TipTry=0,CbNext=0,ClawNext=0,RabbitAge=-1;
 FVector2D RabbitFrom=FVector2D::ZeroVector,RabbitDir=FVector2D(-1,0);
 bool bLift=false;double EyeWas=1.62,MoveWas=1;
 // The hood's find near and not made (seconds), and the night its reason was last said in the log (SCEN-N-FIX2-20261122).
 double HoodTry=0;int32 HoodSaid=-1;
 // FIGURE-LIFE-20261122 (S47FigureLife, s47.scen.Life): each one's breath and sway, its capped turn, the glide into and out of its dash with
 // a lean, the blink of its eyeshine. Not saved: shown again it starts still.
 S47FigureLife::FLife Life[NF];
 void ForAll(TFunctionRef<void(FC&)> Fn)
 {
  for(FC& C:Body)Fn(C);
  for(auto& Pair:Eye)for(FC& C:Pair)Fn(C);
  for(FC& C:Stood)Fn(C);
  for(FC& C:Trail)Fn(C);
  for(FC& C:Hood)Fn(C);
  for(FC& C:Den)Fn(C);
  for(FC& C:Post)Fn(C);
 }
 void Clear()
 {
  const bool bMay=!IsEngineExitRequested()&&!IsGarbageCollecting();
  ForAll([bMay](FC& C){if(bMay)if(UStaticMeshComponent* Cc=C.Get())Cc->DestroyComponent();C.Reset();});
  for(int32 I=0;I<NF;++I){EyeMat[I].Reset();EyePower[I]=-1;}
  bBuilt=bBody=false;Area.Empty();StoodPosed=TrailPosed=-1;bDenPosed=bPostPosed=bStoodNear=bTrailNear=bDenNear=bPostNear=false;
 }
 void HideAll(){ForAll([](FC& C){S47HaulroadPlayLocal::ShowC(C.Get(),false);});for(S47FigureLife::FLife& Lf:Life)Lf.Reset();}
 ~FS47HaulWorld(){Clear();}
 void Build(AS47Web* W)
 {
  using namespace S47HaulroadPlayLocal;
  Clear();
  if(!W||!W->IsLoaded())return;
  UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,BaseMat,nullptr,LOAD_NoWarn|LOAD_Quiet);
  UStaticMesh* BallM=LoadObject<UStaticMesh>(nullptr,Ball,nullptr,LOAD_NoWarn|LOAD_Quiet);
  UStaticMesh* CylM=LoadObject<UStaticMesh>(nullptr,Cyl,nullptr,LOAD_NoWarn|LOAD_Quiet);
  const S47Tripo5::FModel* Mo=S47Tripo5::Find(TEXT("petare"));
  UStaticMesh* BodyM=Mo&&FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Mo->Path)))?LoadObject<UStaticMesh>(nullptr,Mo->Path,nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
  if(!Base||!BallM||!CylM)return;
  const auto Paint=[W,Base](uint32 Tint,float Glow)
  {
   UMaterialInstanceDynamic* D=UMaterialInstanceDynamic::Create(Base,W);
   D->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Tint));D->SetScalarParameterValue(TEXT("Roughness"),.9f);D->SetScalarParameterValue(TEXT("NativeLighting"),1);
   D->SetVectorParameterValue(TEXT("Emissive"),S47Three::Hex(Tint));D->SetScalarParameterValue(TEXT("EmissivePower"),Glow);
   return D;
  };
  const auto Make=[W](UStaticMesh* Mesh,UMaterialInterface* Mat,const TCHAR* Tag,int32 N,bool bShadow)
  {
   auto* C=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(*FString::Printf(TEXT("S47Haul_%s_%d"),Tag,N))));
   C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(W->GetRootComponent());C->SetStaticMesh(Mesh);
   if(Mat)for(int32 I=0;I<FMath::Max(1,C->GetNumMaterials());++I)C->SetMaterial(I,Mat);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);
   C->SetCastShadow(bShadow);C->SetVisibility(false);C->RegisterComponent();
   return C;
  };
  if(BodyM)
  {
   bBody=true;
   const double H=BodyM->GetBoundingBox().Max.Z/100.;
   BodyH=H>.5&&H<1.6?H:Mo->HeightM;
   for(int32 I=0;I<NF;++I)
   {
    UStaticMeshComponent* C=Make(BodyM,nullptr,TEXT("Body"),I,true);
    // A figure is seen far off on purpose (as the happenings' figure bodies: SCEN-READABLE-20261121).
    C->bNeverDistanceCull=true;C->LDMaxDrawDistance=0.f;C->SetCachedMaxDrawDistance(0.f);
    Body[I]=C;
   }
  }
  else BodyH=Mo?Mo->HeightM:.9;
  for(int32 I=0;I<NF;++I)
  {
   // Their eyeshine: a speck, not a lamp (no light on anything round it), its own brightness for each of them.
   UMaterialInstanceDynamic* Shine=Paint(EyeTint,0.f);EyeMat[I]=Shine;
   for(int32 K=0;K<2;++K)
   {
    UStaticMeshComponent* C=Make(BallM,Shine,TEXT("Eye"),I*2+K,false);
    C->bAffectDynamicIndirectLighting=false;C->bAffectDistanceFieldLighting=false;C->bVisibleInReflectionCaptures=false;C->bVisibleInRealTimeSkyCaptures=false;C->bReceivesDecals=false;
    C->bNeverDistanceCull=true;C->LDMaxDrawDistance=0.f;C->SetCachedMaxDrawDistance(0.f);
    Eye[I][K]=C;
   }
  }
  UMaterialInstanceDynamic* PrintM=Paint(PrintTint,0.f);
  for(int32 I=0;I<NF*StoodPrints;++I)Stood[I]=Make(BallM,PrintM,TEXT("Stood"),I,false);
  for(int32 I=0;I<FS47Haulroad::TrailPrints;++I)Trail[I]=Make(BallM,PrintM,TEXT("Trail"),I,false);
  UMaterialInstanceDynamic* HoodM=Paint(HoodTint,0.f);
  for(int32 I=0;I<HoodPrints;++I)Hood[I]=Make(BallM,HoodM,TEXT("Hood"),I,false);
  UMaterialInstanceDynamic* HoleM=Paint(HoleTint,0.f);UMaterialInstanceDynamic* SpoilM=Paint(SpoilTint,0.f);UMaterialInstanceDynamic* HairM=Paint(HairTint,0.f);
  for(int32 I=0;I<DenHoles;++I){Den[I]=Make(BallM,HoleM,TEXT("Hole"),I,false);Den[DenHoles+I]=Make(BallM,SpoilM,TEXT("Spoil"),I,true);}
  for(int32 I=DenHoles*2;I<DenParts;++I)Den[I]=Make(CylM,HairM,TEXT("DenHair"),I,false);
  Post[0]=Make(CylM,Paint(PostTint,0.f),TEXT("Post"),0,true);
  Post[1]=Make(CylM,Paint(ReflectorTint,.4f),TEXT("Reflector"),0,false);
  for(int32 I=2;I<PostParts;++I)Post[I]=Make(CylM,HairM,TEXT("PostHair"),I,false);
  Area=W->Area();bBuilt=true;
  UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad parts made in %s: %s, eyes, prints, the holes, the post"),*Area,bBody?*FString::Printf(TEXT("Tom's figure %.2f m"),BodyH):TEXT("no figure in this build (only their eyes)"));
 }
};

// ---------------------------------------------------------------- what the rest of the game asks
bool FS47Happenings::HaulHolds() const{return bHaulTest||Haul.Active();}

void FS47Happenings::DevHaulroad(bool bOn,bool bMet)
{
 bHaulTest=bOn;Haul.Reset();
 if(bMet&&M&&M->Freeform)Haul.DevMet(FS47FreeformSession::NightOf(M->Freeform->Clock()));
 if(HaulW.IsValid())
 {
  FS47HaulWorld& Hw=*HaulW;
  if(Hw.bLift&&M&&M->Player){M->Player->Eye=Hw.EyeWas;M->Player->MoveScale=Hw.MoveWas;}
  Hw.bLift=false;Hw.RabbitAge=-1;Hw.TipTry=Hw.CbNext=Hw.ClawNext=0;Hw.StoodPosed=Hw.TrailPosed=-1;Hw.bDenPosed=Hw.bPostPosed=false;Hw.HideAll();
 }
 UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad %s (the scenario's state reset)"),bOn?TEXT("forced on its open nights (test or F10)"):TEXT("back to its own draw"));
}

bool FS47Happenings::HaulroadAt(int32 Which,FVector2D& Out) const
{
 if(!M||!M->Freeform||!M->Freeform->EventPlaces)return false;
 const FS47EventPlace* Pl=M->Freeform->EventPlaces->Find(FS47Haulroad::Places[0]);
 const FS47EventPlace* Dn=M->Freeform->EventPlaces->Find(FS47Haulroad::Places[2]);
 if(!Pl)return false;
 const FVector2D Place(Pl->X,Pl->Z),Den=Dn?FVector2D(Dn->X,Dn->Z):FVector2D(750,1100);
 switch(Which)
 {
 case 0:Out=Place;return true;
 case 1:Out=Den;return true;
 case 2:if(Haul.TrailNight()<=0)return false;Out=FS47Haulroad::TrailPoint(Haul.TrailStart(),Den,FS47Haulroad::TrailPrints-1);return true;
 case 3:Out=FS47Haulroad::PostFor(Place);return true;
 default:break;
 }
 if(Which>=4&&Which<4+Haul.Stood()){Out=Haul.StoodAt(Which-4);return true;}
 if(Which>=10&&Which<10+Haul.Count()&&(Haul.Up(Which-10)||Haul.InCover(Which-10))){Out=Haul.Pos(Which-10);return true;}
 return false;
}

bool FS47Happenings::HaulroadFigure(int32 I,FVector& Out) const
{
 if(!M||!M->World||!(Haul.Up(I)||Haul.InCover(I)))return false;
 if(Haul.OnHood(I))
 {
  const FS47Truck* T=M->World->bDriving?M->World->CabTruck():M->World->TruckHere();
  if(!T)return false;
  Out=T->LocalToWorld(S47HaulroadPlayLocal::HoodMid(*T)+FVector(.08,0,0));return true;
 }
 const FVector2D P=Haul.Pos(I);
 return WorldOf(P.X,P.Y,Out);
}

bool FS47Happenings::HaulroadHood(FVector& Out) const
{
 // The truck here, out of it (as the find has it): the middle of the hood's prints, where the lamp looks for them.
 const FS47Truck* T=M&&M->World&&!M->World->bDriving?M->World->TruckHere():nullptr;
 if(!T)return false;
 Out=T->LocalToWorld(S47HaulroadPlayLocal::HoodMid(*T)+FVector(0,S47HaulroadPlayLocal::PrintLift,0));return true;
}

void FS47Happenings::FillHaulroadMap(FS47MapView& View) const
{
 // The trail followed: a bearing from where it was lost sight of, along it (toward the wash); the holes found: a pin on them.
 if(!M||!M->Freeform||!M->Freeform->EventPlaces||(Haul.TrailFound<=0&&Haul.DenFound<=0))return;
 FVector2D Den(750,1100);
 if(const FS47EventPlace* Dn=M->Freeform->EventPlaces->Find(FS47Haulroad::Places[2]))Den=FVector2D(Dn->X,Dn->Z);
 if(Haul.TrailFound>0&&Haul.DenFound<=0&&Haul.TrailNight()>0)
 {
  const FVector2D End=FS47Haulroad::TrailPoint(Haul.TrailStart(),Den,FS47Haulroad::TrailPrints-1);
  FS47MapSector S;S.Az=FS47Haulroad::Az(End,Den);S.Spread=8;S.Label=FString::Printf(TEXT("N%d prints"),Haul.TrailFound);S.bFrom=true;S.FromX=End.X;S.FromZ=End.Y;
  View.Sectors.Add(S);
 }
 if(Haul.DenFound>0)
 {
  double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
  FS47MapPin P;P.East=Den.X;P.South=Den.Y-SaroZ;P.Label=TEXT("holes");View.Pins.Add(P);
 }
}

void FS47Happenings::HaulroadPhotoSubjects(TArray<FPhotoSubject>& Out) const
{
 if(!HaulW.IsValid()||!M||!IsValid(M->Web.Get()))return;
 FPhotoSubject S;S.Kind=S47HaulroadPlayLocal::PhotoKind;
 for(const auto& B:HaulW->Body)
  if(const UStaticMeshComponent* C=B.Get())if(IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame){S.Box+=C->Bounds.GetBox();S.Parts.Add(C);}
 if(S.Box.IsValid&&S.Parts.Num())Out.Add(MoveTemp(S));
}

// ---------------------------------------------------------------- the step
void FS47Happenings::StepHaulroad(double Dt)
{
 using namespace S47HaulroadPlayLocal;
 auto* F=M->Freeform.Get();
 if(!F||!F->EventPlaces||!M->World||!M->Web||!M->Player||!M->Web->IsLoaded())return;
 const double Clock=F->Clock(),Hr=HourOfNight(Clock);
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const bool bOn=FS47Haulroad::Enabled();
 // Review 22 Nov: what it measures (the camera, the road's frame, the truck, the CB, the night's room, the gate) only in its hours on
 // its own nights (or the test's and F10's), in the trucker's evening until he is heard, in a meeting, or while the lift or the jackrabbits
 // run; what it draws only while its leavings are (the den for good once met). Without either nothing more is read off the world this
 // frame: every other night and day of a game. (Its Step, not asked between, takes up a new night when next asked: S47Haulroad.cpp.)
 const bool bRunning=HaulW.IsValid()&&(HaulW->bLift||HaulW->RabbitAge>=0);
 const bool bTheirs=bOn&&FS47Haulroad::NightOpen(Night)&&(bHaulTest||FS47Haulroad::TheirNight(F->Seed(),Night));
 const bool bMeasure=Haul.Active()||bRunning||(bTheirs&&FS47Haulroad::HourOpen(Hr))||(bOn&&Haul.TipDue(Night,Hr));
 const bool bLeft=bOn&&(Haul.StoodNow(Clock)||Haul.TrailNow(Clock)||Haul.HoodNow(Clock)||Haul.DenThere());
 if(!bMeasure&&!bLeft)
 {
  if(HaulW.IsValid()&&HaulW->bBuilt)HaulW->Clear(); // nothing of it wanted now (switched off, or F10's reset): its parts go
  return;
 }
 if(!HaulW.IsValid())HaulW=MakeShared<FS47HaulWorld>();
 FS47HaulWorld& Hw=*HaulW;
 {
  const TArray<FS47EventPlace>& Listed=F->EventPlaces->All();
  if(Hw.PlacesData!=Listed.GetData()||Hw.PlacesNum!=Listed.Num())
  {
   Hw.PlacesData=Listed.GetData();Hw.PlacesNum=Listed.Num();
   Hw.PlacePl=F->EventPlaces->Find(FS47Haulroad::Places[0]);Hw.DenPl=F->EventPlaces->Find(FS47Haulroad::Places[2]);
  }
 }
 const FS47EventPlace* Pl=Hw.PlacePl;
 if(!Pl)return;
 const FS47EventPlace* DenPl=Hw.DenPl;
 const FVector2D Place(Pl->X,Pl->Z),Den=DenPl?FVector2D(DenPl->X,DenPl->Z):FVector2D(750,1100);
 const bool bLive=bHaulTest||(F->RulesLive()&&!F->InTutorial());
 // (the area as FS47Happenings::Step has just read it, LastArea, rather than another copy of it each frame)
 const FString& Here=LastArea;
 const bool bGround=OnRoadGround(Here);
 if(Hw.bBuilt&&Hw.Area!=Here)Hw.Clear(); // another area: its parts go, and are made again where they are wanted
 const bool bDay=Daylight(Clock);
 US47Audio* A=M->Audio?M->Audio.Get():nullptr;
 // The camera once (as GlimpseIn has it, without the copies it makes), for the lamp, the CB's place and every SeenLit of this step.
 const bool bCam=M->Night!=nullptr;
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 // The truck: the cab's or the one here (for the hood and its prints).
 FS47Truck* Truck=bMeasure||Haul.HoodNow(Clock)?(Driving()?M->World->CabTruck():M->World->TruckHere()):nullptr;
 const double HoodZ=Truck?-Truck->HalfLength()*.5:-1.2,HoodY=Truck?HoodTop(*Truck,HoodZ):1.15; // (on the bonnet's top: HoodTop)
 const auto FigureFoot=[&](int32 I,FVector& Out)
 {
  if(Haul.OnHood(I)&&Truck){Out=Truck->LocalToWorld(FVector(.08,HoodY,HoodZ));return true;}
  const FVector2D P=Haul.Pos(I);return WorldOf(P.X,P.Y,Out);
 };
 FS47Haulroad::FIn In;
 FS47Haulroad::FOut O;
 if(bMeasure)
 {
  // ---- 1 the trucker's word on nineteen, the evenings of the open nights, once a game (Dale passes the gist on away from a CB) ----
  if(bLive&&bOn&&!bHaulTest&&Haul.TipDue(Night,Hr)&&Paced>=Hw.TipTry&&Now.Id.IsEmpty())
  {
   Hw.TipTry=Paced+900;
   const TWeakPtr<uint8> Guard=Alive;
   Tip({FS47Haulroad::TipLine()},TEXT("man"),FS47Haulroad::TipPassed(),[this,Guard,Night]{if(Guard.IsValid()){Haul.TipHeard(Night);UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the trucker's word heard, night %d"),Night);}});
   UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the trucker's word on nineteen, night %d"),Night);
  }
  // ---- what the scenario measures ----
  In.Seed=F->Seed();In.Night=Night;In.Hour=Hr;In.bLive=bLive;In.bForced=bHaulTest;In.Place=Place;In.Den=Den;
  {double Px=0,Pz=0;In.bWhere=PlayerRoad(Px,Pz);In.Player=FVector2D(Px,Pz);}
  In.bInTruck=Driving();
  const FS47DriveController* Cab=In.bInTruck?M->World->CabDrive():nullptr;
  In.TruckMps=Cab?Cab->Speed:0.;
  In.bOutside=In.bWhere&&(In.bInTruck||(Outdoors()&&!FS47FieldRadio::InSaroBuilding(M)));
  In.bGroundFree=Now.Id.IsEmpty()&&!FS47WeekCase::HoldsFarm(M)&&!FS47WeekCasePost::HoldsPlace(M)&&!(F->Taken&&F->Taken->Busy())&&!SMan.Up()&&!CMan.Up()
   &&!(F->FarmSite&&F->FarmSite->VisitWantsGround());
  if(In.bInTruck&&Truck){double Hx=0,Hz=0;if(RoadOfWorld(Truck->LocalToWorld(FVector(0,0,HoodZ)),Hx,Hz)){In.bHood=true;In.Hood=FVector2D(Hx,Hz);}}
  {
   // Seen (in view, lit, a clear line) and the lamp held on one, near.
   const FS47Flashlight* Lamp=M->Night?M->Night->Flashlight.Get():nullptr;
   const bool bLampOn=Lamp&&Lamp->bOn&&!Lamp->Dead()&&!In.bInTruck;
   // SCEN-SNEAK-20261201 (s47.scen.Sneak): what they take in of the body on foot (FS47Haulroad::MoveNearFor, ScareFor)
   In.Lowness=!In.bInTruck&&M->Player?M->Player->Sneak():0.;In.bLampLit=bLampOn;In.bSneak=S47Sneak::ScenOn();
   double Best=1e9;
   for(int32 I=0;I<Haul.Count()&&bGround;++I)
   {
    FVector Foot;if(!Haul.Up(I)||!FigureFoot(I,Foot))continue;
    const FVector Chest=Foot+FVector(0,Hw.BodyH*.6,0);
    if(Haul.OnHood(I)||SeenLit(Cam,Chest,140,34,0))In.SeenMask|=uint8(1u<<I);
    if(bLampOn&&bCam)
    {
     const FVector To=Chest-Cam.Pos;const double D=To.Size();
     const double Off=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Cam.Forward.GetSafeNormal(),To.GetSafeNormal()),-1.,1.)));
     if(D<=FS47Haulroad::LampM&&Off<=12&&D<Best&&SeenLit(Cam,Chest,FS47Haulroad::LampM+2,14,0)){Best=D;In.LitFig=I;}
    }
   }
  }
  // The night's room for a danger: its count against the week's limit (today's row: from night 22, two), close contact allowed here and
  // now (the tiers), and the rhythm's own rules for a danger (review 22 Nov): no rest running after the last meeting or a taking (rest_after),
  // and not on a night something humorous came. Read while they are out (it is read only then), twice a second.
  if(Haul.Active())
  {
   Hw.RoomIn-=FMath::IsFinite(Dt)?FMath::Max(0.,Dt):0.;
   if(Hw.RoomIn<=0)
   {
    Hw.RoomIn=.5;
    int32 Limit=1;double Rest=0;
    if(F->Director&&M->Rhythm)
    {
     FS47RhythmNow Rn;Rn.Day=F->Day();Rn.AssessDay=M->Rhythm->Data().AssessNow();F->Director->FillRhythm(Rn);
     Limit=M->Rhythm->Data().DangerLimit(Rn.Day,Rn.AssessDay);Rest=Rn.RestLeft;
    }
    const int32 Tonight=F->Director?F->Director->DangerTonight():0;
    const bool bTier=S47NightTiers::AllowsAt(ES47Allowed::Full,FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.,Night,F->AwayOutdoorsNow());
    const bool bHumor=HumorTonight();
    Hw.bRoom=(Limit<0||Tonight<Limit)&&bTier&&Rest<=0&&!bHumor;
    if(int8(Hw.bRoom)!=Hw.RoomSaid)
    {
     Hw.RoomSaid=int8(Hw.bRoom);
     UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the night's room for a danger %s (%d of %d tonight, close contact %s, the rhythm's rest %.0f s%s)"),Hw.bRoom?TEXT("open"):TEXT("shut"),
      Tonight,Limit,bTier?TEXT("allowed"):TEXT("not yet"),Rest,bHumor?TEXT(", a humorous night"):TEXT(""));
    }
   }
   In.bDangerOk=Hw.bRoom;
  }
  else{Hw.RoomIn=0;Hw.RoomSaid=-1;}
  In.bProvoked=F->Attention&&F->Attention->Score()>=FS47Attention::ProvokedAt+FS47Attention::LiveLift(); // HORROR-MORE-20261130: above the raised floor's own part
  // The taking asked only now (each logs a refusal): FS47Taken's gate, and the rhythm's "taken" as FS47Taken::Begin asks it (review 22 Nov:
  // TakeNow from nothing does not): its ground, its rest after a taking or a danger, the night's limit.
  if(Haul.TakeWanted()&&F->Taken)In.bTakeOk=F->Taken->Gate(false)&&(!M->Rhythm||M->Rhythm->Allow(TEXT("taken")));
  In.bRecording=F->Tape&&F->Tape->Recording()&&(In.bInTruck||(Truck&&AwayFrom(Truck->Position)<6));
  In.bCbNear=CanHearCb();
  const FS47Haulroad::EPhase Was=Haul.Phase();
  O=Haul.Step(Dt,In);
  // CRYPTID-QUIET-20261203 (S47Cryptid): the quiet round the pull-off while it is on, and the crew keeps off it
  {
   const FS47Haulroad::EPhase CqPh=Haul.Phase();
   FVector CqAt;
   if(In.bWhere&&FVector2D::Distance(In.Player,Place)<600&&CqPh!=FS47Haulroad::EPhase::Off&&CqPh!=FS47Haulroad::EPhase::Waiting&&CqPh!=FS47Haulroad::EPhase::Done&&WorldOf(Place.X,Place.Y,CqAt))
    S47Cryptid::Hold(TEXT("haulroad"),CqAt,uint8(S47Cryptid::FYield));
  }
  if(Haul.Phase()!=Was)
   UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad phase %s -> %s, night %d %s, the player %.0f m from the pull-off%s%s"),FS47Haulroad::PhaseName(Was),FS47Haulroad::PhaseName(Haul.Phase()),Night,*S47Hap::ClockText(Clock),
    In.bWhere?FVector2D::Distance(In.Player,Place):-1.,In.bInTruck?TEXT(", in the truck"):TEXT(", on foot"),In.bDangerOk?TEXT(", the night has room for a danger"):TEXT(""));
 }
 const auto Clk=[Clock]{return S47Hap::ClockText(Clock);};
 const auto Tag=[F,Night](const FString& K,S47Dossier::EType Type){F->TagEvidence(K,Folder(),Type,Night);};
 // ---- 1 the way there: the CB's dead keying, the stall, the jackrabbits ----
 if(O.Cb>0&&A&&bCam&&Paced>=Hw.CbNext)
 {
  // Short broken presses, five or six at a time, under the dash; nearer, closer together.
  const int32 Clicks=5+(int32(Paced*7.)%2);
  FS47Sound S;S.At=Cam.Pos+Cam.Forward.GetSafeNormal()*.45-FVector(0,.35,0);S.Lp=3400;
  // SCEN-SOUNDS-20261122: its own dead keying (a click, the carrier's hiss, the release and the squelch, no voice) once a press, louder and
  // oftener the nearer; s47.scen.OwnSounds 0: the short broken clicks as before.
  const FString OwnKey=S47ScenSounds::Own(A,TEXT("scenCbKeyup"));
  if(!OwnKey.IsEmpty())
  {
   S.Gain=float(.35+.5*O.Cb);S.Rate=1.f;
   A->Sfx(OwnKey,S);
   Hw.CbNext=Paced+2.6+FMath::Lerp(3.,1.,FMath::Clamp(O.Cb,0.,1.)); // (the cue's own 2.6 s, then a pause)
  }
  else
  {
  const FString Click=A->Or(TEXT("radio_crackle_short"),TEXT("click"));
  for(int32 K=0;K<Clicks;++K){S.When=float(K*.09+(K%2)*.025);S.Gain=float(.16+.3*O.Cb);S.Rate=float(1.2+.12*(K%3));A->Sfx(Click,S);}
  Hw.CbNext=Paced+FMath::Lerp(3.4,1.1,FMath::Clamp(O.Cb,0.,1.));
  }
  if(O.Cb>.4&&!F->HasFinding(Key(TEXT("cb"),Night)))
  {
   F->RecordEvidence(Key(TEXT("cb"),Night),FS47Haulroad::CbRecord(Clk()));
   OtherNoticed(TEXT("haulroad_cb"),Key(TEXT("cb"),Night));
   UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the CB keys by itself (%.2f), %.0f m from the pull-off"),O.Cb,FVector2D::Distance(In.Player,Place));
  }
 }
 if(O.bTape)
 {
  F->RecordEvidence(Key(TEXT("tape"),Night),FS47Haulroad::TapeRecord(Clk()));Tag(Key(TEXT("tape"),Night),S47Dossier::EType::Tape);
  UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the CB's keying on the field recorder (night %d)"),Night);
  M->RequestAutosave();
 }
 if(O.bStall&&Driving()&&M->World->Trouble.Kind()==ES47Trouble::None)
 {
  FS47TroubleOpts T;T.Tries=1.;
  if(M->World->Trouble.Start(ES47Trouble::Stall,T))
  {
   F->RecordEvidence(Key(TEXT("engine"),Night),FS47Haulroad::EngineRecord(Clk()));
   UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the engine quits at %.0f m/s and catches again, %.0f m from the pull-off"),In.TruckMps,FVector2D::Distance(In.Player,Place));
  }
 }
 if(O.bFlee&&bGround&&Now.Id.IsEmpty())
 {
  // Off the shoulder ahead, on the pull-off's side, flat out across the road away from it.
  const double Side=FS47Haulroad::SideOf(Place);
  const FVector2D Ahead=FS47Haulroad::Toward(In.Player,Place,FMath::Min(55.,FVector2D::Distance(In.Player,Place)*.5));
  Hw.RabbitFrom=FVector2D(Side*7.,Ahead.Y);Hw.RabbitDir=FVector2D(-Side,0);Hw.RabbitAge=0;
  UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: jackrabbits off the shoulder %.0f m ahead"),FVector2D::Distance(In.Player,Hw.RabbitFrom));
 }
 if(Hw.RabbitAge>=0)
 {
  Hw.RabbitAge+=FMath::IsFinite(Dt)?FMath::Clamp(Dt,0.,.25):0.;
  const bool bRun=Hw.RabbitAge<2.6&&Now.Id.IsEmpty();
  FProp* R=bGround&&bRun?Prop(TEXT("rabbits")):FindProp(TEXT("rabbits"));
  const FVector2D P2=Hw.RabbitFrom+Hw.RabbitDir*(12.*Hw.RabbitAge);
  FVector Foot;const bool bAt=bGround&&WorldOf(P2.X,P2.Y,Foot);
  if(R)
  {
   if(bAt)PoseProp(*R,Foot+FVector(0,.22*FMath::Abs(FMath::Sin(Hw.RabbitAge*9.)),0),FMath::Atan2(Hw.RabbitDir.X,Hw.RabbitDir.Y));
   if(bRun||Now.Id.IsEmpty())ShowProp(*R,bRun&&bAt);
  }
  if(R&&bRun&&bAt&&!F->HasFinding(Key(TEXT("animals"),Night))&&SeenLit(Cam,Foot+FVector(0,.3,0),130,40,LitGround,TEXT("rabbits")))
  {
   F->RecordEvidence(Key(TEXT("animals"),Night),FS47Haulroad::AnimalsRecord(Clk()));Tag(Key(TEXT("animals"),Night),S47Dossier::EType::Animals);
   Deed(TEXT("You saw jackrabbits bolt off the shoulder below Caliche."));
   UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the jackrabbits seen at %.0f m"),AwayFrom(Foot));
  }
  if(!bRun)Hw.RabbitAge=-1;
 }
 // ---- 2 the meeting ----
 if(O.bAppear)
 {
  if(!Hw.bBuilt&&bGround)Hw.Build(M->Web.Get());
  for(int32 I=0;I<FS47Haulroad::MaxFigures;++I){Hw.Was[I]=Haul.Pos(I);Hw.Yaw[I]=0;}
  UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: %d of them on the shoulder at the pull-off, night %d %s, the player %.0f m off %s%s"),Haul.Count(),Night,*Clk(),FVector2D::Distance(In.Player,Place),
   In.bInTruck?TEXT("in the truck"):TEXT("on foot"),Hw.bBody?TEXT(""):TEXT(" (no figure in this build: their eyes only)"));
 }
 if(O.bSeen)
 {
  const FString K=Key(TEXT("seen"),Night);
  F->RecordEvidence(K,FS47Haulroad::SeenRecord(Clk(),Haul.Count(),In.bInTruck));Tag(K,S47Dossier::EType::Shape);
  OtherNoticed(TEXT("haulroad"),K);
  Deed(TEXT("You saw small figures on the shoulder at the pull-off south of Caliche."));
  UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: seen (mask %d), night %d"),In.SeenMask,Night);
  M->RequestAutosave();
 }
 if(O.Face>=0)
 {
  const FString K=Key(TEXT("face"),Night);
  F->RecordEvidence(K,FS47Haulroad::FaceRecord(Clk()));Tag(K,S47Dossier::EType::Shape);
  Deed(TEXT("You put the lamp on one of them close."));
  UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the lamp on figure %d close: its face"),O.Face);
  M->RequestAutosave();
 }
 // Their feet in the gravel, quick and light, when they go for the brush or come out of it, and all at once when they run.
 if((O.bHide||O.bComeOut||O.bBolt)&&A)
 {
  for(int32 I=0;I<Haul.Count();++I)
  {
   FVector Foot;if(!(Haul.Up(I)||Haul.InCover(I))||!FigureFoot(I,Foot))continue;
   const int32 Steps=O.bBolt?5:3;
   for(int32 K=0;K<Steps;++K){FS47Sound S;S.At=Foot+FVector(0,.1,0);S.Gain=O.bBolt?.42f:.3f;S.Rate=1.55f+.1f*float((I+K)%3);S.When=float(K*.11+I*.05);S.Lp=2600;A->Sfx((K+I)%2?TEXT("stepGravel1"):TEXT("stepGravel3"),S);}
  }
 }
 if(O.bHoodUp)
 {
  if(A&&Truck)
  {
   const FVector Hood=Truck->LocalToWorld(FVector(0,HoodY,HoodZ));
   FS47Sound S;S.At=Hood;S.Gain=.75f;S.Rate=.85f;S.Lp=1800;A->Sfx(TEXT("thudSoft"),S);
   for(int32 K=0;K<3;++K){FS47Sound T;T.At=Hood;T.Gain=.32f;T.Rate=1.3f+.1f*K;T.When=.25f+.17f*K;A->Sfx(TEXT("metalTap"),T);}
  }
  Hw.ClawNext=Paced+1.6;
  UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the boldest up on the hood, its eyes at the glass (night %d %s)"),Night,*Clk());
 }
 if(Haul.Phase()==FS47Haulroad::EPhase::Hood&&A&&Truck&&Paced>=Hw.ClawNext)
 {
  // Claws shifting on the metal, a breath at the glass.
  const FVector Glass=Truck->LocalToWorld(FVector(0,HoodY+.5,HoodZ*.6));
  // SCEN-SOUNDS-20261122: the claws drag on the hood's tin (a piece of the tin cue, another each time); s47.scen.OwnSounds 0: the tap as before.
  const FString OwnTin=S47ScenSounds::Own(A,TEXT("scenTinScrape"));
  FS47Sound S;S.At=Glass;S.Gain=.25f;S.Rate=1.2f;
  if(!OwnTin.IsEmpty()){S.Gain=.5f;S.Rate=1.f;S.From=float(.15*(int32(Paced)%4));S.Dur=.45f;A->Sfx(OwnTin,S);}
  else A->Sfx(TEXT("metalTap"),S);
  if(int32(Paced)%2){FS47Sound B;B.At=Glass;B.Gain=.22f;B.Rate=.55f;B.Lp=1500;A->Sfx(Synth(TEXT("whisper")),B);}
  Hw.ClawNext=Paced+1.4+.5*FMath::Abs(FMath::Sin(Paced));
 }
 if(O.bHoodOff)
 {
  if(A&&Truck){FS47Sound S;S.At=Truck->LocalToWorld(FVector(0,.3,-Truck->HalfLength()-.4));S.Gain=.55f;S.Rate=1.1f;A->Sfx(TEXT("thudSoft"),S);}
  const FString K=Key(TEXT("hood"),Night);
  if(!F->HasFinding(K)){F->RecordEvidence(K,FS47Haulroad::HoodRecord(Clk()));Tag(K,S47Dossier::EType::Shape);Deed(TEXT("You sat in the truck while one of them crouched on the hood."));}
  UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: off the hood; prints left on it (night %d)"),Night);
  M->RequestAutosave();
 }
 // ---- 3 the lift, the lunge, the taking: the night's dangerous meeting, counted ----
 if(O.bGrab||O.bLunge)
 {
  if(F->Director)F->Director->NoteDanger();
  if(F->Attention)F->Attention->Add(O.bLunge?FS47Haulroad::LungeAttention:FS47Haulroad::GrabAttention,O.bLunge?TEXT("went for one of them on the road"):TEXT("one of them on the road took hold"),Mind);
  if(!Hw.bLift){Hw.bLift=true;Hw.EyeWas=M->Player->Eye;Hw.MoveWas=M->Player->MoveScale;}
  if(M->Player->bHeadMotion)M->Player->Shake=FMath::Max(M->Player->Shake,.6);
  if(A){FS47Sound S;S.At=PlayerAt()+FVector(0,.5,0);S.Gain=.6f;S.Rate=.55f;S.Lp=1400;A->Sfx(Synth(TEXT("whisper")),S);}
  UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: %s, counted as tonight's dangerous meeting (%d tonight), attention %.1f"),O.bLunge?TEXT("went for one: it heaves the player up"):TEXT("the boldest takes hold of the leg and lifts"),
   F->Director?F->Director->DangerTonight():0,F->Attention?F->Attention->Score():0.);
 }
 if(Hw.bLift)
 {
  if(Haul.Held())
  {
   M->Player->Eye=Hw.EyeWas+Haul.LiftK()*Haul.LiftEye();M->Player->MoveScale=0;
   // The jerk at the top of the lift.
   if(Haul.LiftK()>.98&&M->Player->bHeadMotion)M->Player->Shake=FMath::Max(M->Player->Shake,.25);
  }
  else{M->Player->Eye=Hw.EyeWas;M->Player->MoveScale=Hw.MoveWas;Hw.bLift=false;UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the player on his feet again"));}
 }
 if(O.bLetGo)
 {
  if(A){FS47Sound S;S.At=PlayerAt();S.Gain=.85f;S.Rate=.7f;A->Sfx(TEXT("thudSoft"),S);}
  if(M->Player->bHeadMotion)M->Player->Shake=FMath::Max(M->Player->Shake,.7);
  const bool bLunge=Haul.LungeNight()==Night&&Haul.LiftNight()!=Night;
  const FString K=Key(bLunge?TEXT("grabbed"):TEXT("lifted"),Night);
  F->RecordEvidence(K,bLunge?FS47Haulroad::LungeRecord(Clk()):FS47Haulroad::LiftRecord(Clk()));
  Deed(bLunge?TEXT("You went for one of them on the road south of Caliche."):TEXT("One of them on the road south of Caliche took hold of you."));
  // The rest after a danger met, for everyone after it (as FS47Rhythm::Ended gives a danger: the scenario has no row of its own in the
  // rhythm's file to be begun and ended by; its count is the NoteDanger above).
  if(F->Director&&F->RulesLive())F->Director->RestFor((M->Rhythm?M->Rhythm->Data().RestDanger:170.)*(ExposedNow()?FS47Exposed::RestScale:1.));
  UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: let go, the player down (%s)"),bLunge?TEXT("the lunge"):TEXT("the lift"));
  M->RequestAutosave();
 }
 if(O.bTake)
 {
  const int32 DangerBefore=F->Director?F->Director->DangerTonight():0;
  const bool bTook=F->Taken&&F->Taken->TakeNow(ES47Taker::Roswell,TakeTitle,false);
  if(bTook&&F->Director&&F->Director->DangerTonight()==DangerBefore)F->Director->NoteDanger(); // (TakeNow counts it through the rhythm; if not, here)
  UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the lift does not let go (%s), night %d %s"),bTook?TEXT("FS47Taken::TakeNow, the small ones' terms"):TEXT("the taking was refused: nothing taken"),Night,*Clk());
  M->RequestAutosave();
 }
 if(O.bBolt)UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: they all run, toward the east wash (their prints from %.0f %.0f)%s"),Haul.BoltFrom().X,Haul.BoltFrom().Y,Haul.BoltScared()?TEXT(", sent by the player going at them"):TEXT(""));
 if(O.End!=FS47Haulroad::EEnd::None)
 {
  UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: over (%s), night %d %s"),FS47Haulroad::EndName(O.End),Night,*Clk());
  M->RequestAutosave();
 }
 // ---- the drawing: the figures and their eyes ----
 // (s47.scen.Haulroad 0: nothing of it is drawn, not even what an older save remembers.)
 if(!bOn){if(Hw.bBuilt)Hw.HideAll();return;}
 const bool bWanted=bGround&&(Haul.Active()||Haul.StoodNow(Clock)||Haul.TrailNow(Clock)||Haul.HoodNow(Clock)||Haul.DenThere());
 if(bWanted&&!Hw.bBuilt)Hw.Build(M->Web.Get());
 if(!Hw.bBuilt)return;
 const double EyesK=FS47Haulroad::Eyes();
 const bool bLifeOn=S47FigureLife::Enabled(); // (FIGURE-LIFE-20261122: read once a frame)
 for(int32 I=0;I<FS47Haulroad::MaxFigures;++I)
 {
  UStaticMeshComponent* B=Hw.Body[I].Get();
  const bool bUp=bGround&&I<Haul.Count()&&Haul.Up(I);
  const bool bCov=bGround&&I<Haul.Count()&&Haul.InCover(I);
  FVector Foot=FVector::ZeroVector;
  const bool bAt=(bUp||bCov)&&FigureFoot(I,Foot);
  if(bAt)
  {
   // Turned the way it goes while it moves; else to the player (on the hood: to the driver's eye).
   const FVector2D P=Haul.Pos(I),Step=P-Hw.Was[I];
   if(Step.Size()>.01&&!Haul.OnHood(I))Hw.Yaw[I]=FMath::Atan2(Step.X,Step.Y);
   else
   {
    const FVector To=(Haul.OnHood(I)&&Truck?Truck->LocalToWorld(Truck->DriverEye):PlayerAt())-Foot;
    Hw.Yaw[I]=FMath::Atan2(To.X,To.Z);
   }
   Hw.Was[I]=P;
  }
  // FIGURE-LIFE-20261122: with the eye near (and s47.scen.Life), its breath and sway, the turn held to its rate (quick: it turns at once
  // when it bolts, but never in one frame), the dash for the brush glided from still to still with a lean into it (the hood and the leg,
  // where it is put at once, are cuts), and its eyes on its face where the face is drawn, blinking as S47EyeGlint's dots do. The body is
  // posed when its life stepped (it moves each frame while it runs, as before). Otherwise exactly as before.
  S47FigureLife::FLife& Lf=Hw.Life[I];
  const uint32 LifeSeed=S47FigureLife::SeedFor(F->Seed(),S47FigureLife::EKind::Petare,I);
  const bool bLife=bAt&&S47FigureLife::Live(bLifeOn,true,FVector::Distance(PlayerAt(),Foot));
  bool bLifePose=false;
  if(bLife){Lf.Use(S47FigureLife::EKind::Petare,LifeSeed);bLifePose=Lf.Step(Dt,Foot,Hw.Yaw[I]);}
  else Lf.Reset();
  const bool bBodyWasHidden=B&&!B->IsVisible();
  ShowC(B,bUp&&bAt);
  if(B&&bUp&&bAt)
  {
   if(bLife){if(bLifePose||bBodyWasHidden)PoseLifeC(B,Lf.Pose());}
   else PoseC(B,Foot,Hw.Yaw[I],FVector(1));
  }
  // The eyes: bright where a beam is on them (or on the hood, at the glass in the dash's glow), faint near, never by day.
  double Level=0;
  FVector Mid=FVector::ZeroVector;
  if(bAt&&!bDay&&EyesK>0)
  {
   const double H=Hw.BodyH;
   const double EyeUp=H*.8-(bCov?FS47Haulroad::CoverSink:0.);
   Mid=bLife?Lf.Pose().On(FVector(0,EyeUp,H*.13)):OnFigure(Foot,Hw.Yaw[I],FVector(0,EyeUp,H*.13));
   const double D=bCam?FVector::Distance(Cam.Pos,Mid):1e9;
   const bool bLit=Haul.OnHood(I)||SeenLit(Cam,Mid,160,45,0);
   Level=EyesK*(bLit?(Haul.OnHood(I)?.8:1.):bUp&&D<16?.12:0.);
   if(bLife)Level*=S47EyeGlint::BlinkK(LifeSeed,Lf.Pose().Clock);
   const double Size=FMath::Clamp(D*.0011,.022,.1);
   for(int32 K=0;K<2;++K)if(UStaticMeshComponent* E=Hw.Eye[I][K].Get())
   {
    const FVector DotAt((K?1.:-1.)*H*.06,EyeUp,H*.13+.01);
    if(bLife)PoseDotC(E,Lf.Pose().On(DotAt),Lf.Pose().Turn(),Size);
    else PoseC(E,OnFigure(Foot,Hw.Yaw[I],DotAt),Hw.Yaw[I],FVector(Size));
   }
  }
  for(int32 K=0;K<2;++K)ShowC(Hw.Eye[I][K].Get(),Level>.01);
  if(UMaterialInstanceDynamic* Mat=Hw.EyeMat[I].Get())
  {
   const double Power=25.+220.*FMath::Min(Level,2.);
   if(Level>.01&&FMath::Abs(Power-Hw.EyePower[I])>4.){Mat->SetScalarParameterValue(TEXT("EmissivePower"),float(Power));Hw.EyePower[I]=Power;}
  }
 }
 // ---- 4 what they leave: the prints where they stood, the trail, the hood, the post and its hair, the holes in the wash ----
 // Each is posed where it is wanted, and again once the player first comes near (the ground under them measured then); between, where it
 // was posed is where it is near, so that the ground is not looked up each frame (review 22 Nov).
 const auto Lay=[this](const FVector2D& At2,FVector& Out){return WorldOf(At2.X,At2.Y,Out);};
 const FVector Me=PlayerAt();
 const auto Near=[&Me](const FVector& P,double M2){return FVector2D::Distance(FVector2D(Me.X,Me.Z),FVector2D(P.X,P.Z))<M2;};
 {
  const bool bShow=bGround&&Haul.StoodNow(Clock);
  const bool bPosed=Hw.StoodPosed==Haul.StoodNight();
  const bool bClose=bShow&&bPosed&&Near(Hw.StoodAt[0],300);
  if(bShow&&(!bPosed||(bClose&&!Hw.bStoodNear)))
  {
   Hw.StoodPosed=Haul.StoodNight();
   for(int32 S=0;S<FS47HaulWorld::NF;++S)
   {
    const bool bHas=S<Haul.Stood();FVector C0;
    if(bHas&&Lay(Haul.StoodAt(S),C0))Hw.StoodAt[S]=C0;
    // Broad bare feet, two and two, turned off the road (toward the brush they went into).
    const double Yw=FMath::Atan2(FS47Haulroad::SideOf(Place),0.);
    for(int32 K=0;K<StoodPrints;++K)
    {
     UStaticMeshComponent* C=Hw.Stood[S*StoodPrints+K].Get();if(!C)continue;
     if(!bHas){ShowC(C,false);continue;}
     const FVector P=OnFigure(Hw.StoodAt[S],Yw,FVector(K%2?.13:-.13,.005,K<2?0.:.55));
     PoseC(C,P,Yw+(K%2?.12:-.12),FVector(.12,.018,.19));
    }
   }
   Hw.bStoodNear=Near(Hw.StoodAt[0],300);
  }
  for(int32 I=0;I<FS47HaulWorld::NF*StoodPrints;++I)ShowC(Hw.Stood[I].Get(),bShow&&I/StoodPrints<Haul.Stood());
  // Found close by the lamp or by day, on foot.
  if(bShow&&!Driving()&&Haul.PrintsFound<Haul.StoodNight())
   for(int32 S=0;S<Haul.Stood();++S)if(Near(Hw.StoodAt[S],FS47Haulroad::FoundM)&&SeenLit(Cam,Hw.StoodAt[S]+FVector(0,.05,0),FS47Haulroad::FoundM+2,50,LitGround))
   {
    Haul.PrintsFound=Haul.StoodNight();const FString K=Key(TEXT("prints"),Haul.StoodNight());
    F->RecordEvidence(K,FS47Haulroad::PrintsRecord(Clk(),bDay));F->TagEvidence(K,Folder(),S47Dossier::EType::Ground,Haul.StoodNight());
    Deed(TEXT("You found small broad bare prints on the shoulder below Caliche."));
    UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: their prints where they stood found (night %d), %s"),Haul.StoodNight(),bDay?TEXT("by day"):TEXT("by the lamp"));
    M->RequestAutosave();break;
   }
 }
 {
  const bool bShow=bGround&&Haul.TrailNow(Clock);
  const bool bPosed=Hw.TrailPosed==Haul.TrailNight();
  const bool bClose=bShow&&bPosed&&Near(Hw.TrailFrom,300);
  if(bShow&&(!bPosed||(bClose&&!Hw.bTrailNear)))
  {
   Hw.TrailPosed=Haul.TrailNight();
   if(!Lay(Haul.TrailStart(),Hw.TrailFrom))Hw.TrailFrom=FVector::ZeroVector;
   for(int32 I=0;I<FS47Haulroad::TrailPrints;++I)
   {
    double Yw=0;const FVector2D P2=FS47Haulroad::TrailPoint(Haul.TrailStart(),Den,I,&Yw);
    FVector P;if(!Lay(P2,P))continue;
    if(I==FS47Haulroad::TrailPrints-1)Hw.TrailEnd=P;
    PoseC(Hw.Trail[I].Get(),P+FVector(0,.005,0),Yw,FVector(.12,.018,.19));
   }
   Hw.bTrailNear=Near(Hw.TrailFrom,300);
  }
  for(int32 I=0;I<FS47Haulroad::TrailPrints;++I)ShowC(Hw.Trail[I].Get(),bShow);
  if(bShow&&!Driving()&&Haul.TrailFound<Haul.TrailNight()&&!Hw.TrailEnd.IsZero()&&Near(Hw.TrailEnd,FS47Haulroad::TrailFoundM)&&SeenLit(Cam,Hw.TrailEnd+FVector(0,.05,0),FS47Haulroad::TrailFoundM+3,50,LitGround))
  {
   Haul.TrailFound=Haul.TrailNight();const FString K=Key(TEXT("trail"),Haul.TrailNight());
   F->RecordEvidence(K,FS47Haulroad::TrailRecord(Clk(),WayWord(FS47Haulroad::Az(Haul.TrailStart(),Den)),bDay));F->TagEvidence(K,Folder(),S47Dossier::EType::Ground,Haul.TrailNight());
   Deed(TEXT("You followed their prints off the pull-off, toward the washes."));
   UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the trail followed (night %d): a bearing %.0f toward the east wash on the map"),Haul.TrailNight(),FS47Haulroad::Az(Haul.TrailStart(),Den));
   M->RequestAutosave();
  }
 }
 {
  // The hood's prints, on the truck wherever it stands now, until the next evening.
  const bool bShow=Truck&&Haul.HoodNow(Clock);
  for(int32 I=0;I<HoodPrints;++I)
  {
   UStaticMeshComponent* C=Hw.Hood[I].Get();
   ShowC(C,bShow);
   if(bShow&&C)
   {
    // On the paint along the bonnet (its fall to the nose followed print by print), not in it.
    const double Z=HoodPrintZ(*Truck,I,HoodPrints);
    PoseC(C,Truck->LocalToWorld(FVector(I%2?.1:-.1,HoodTop(*Truck,Z)+PrintLift,Z)),Truck->Rotation.Y+(I%2?.1:-.1),FVector(.075,.012,.12));
   }
  }
  if(bShow&&!Driving()&&Haul.HoodFound<Haul.HoodNight())
  {
   // Seen on the hood's paint by the lamp; the truck they are on is not in the way of them (its old body, retired under the Jeep and
   // hidden, still stops a line of sight; and its hidden boarding box round it, which SeenLit looks past with OwnObj), anything else is.
   const FVector Mid=Truck->LocalToWorld(HoodMid(*Truck)+FVector(0,PrintLift,0));
   const bool bNear=Near(Mid,3.);
   const bool bFound=bNear&&SeenLit(Cam,Mid,5,55,LitGround,nullptr,&Truck->Group);
   // SCEN-N-FIX2-20261122: two seconds beside the hood without the find, once a night: why (in view, the lamp on it; what stops the
   // line SeenLit names itself, the first times).
   Hw.HoodTry=bNear&&!bFound?Hw.HoodTry+(FMath::IsFinite(Dt)?FMath::Max(0.,Dt):0.):0.;
   if(Hw.HoodTry>2.&&Hw.HoodSaid!=Haul.HoodNight())
   {
    Hw.HoodSaid=Haul.HoodNight();
    const FS47Flashlight* Lamp=M->Night?M->Night->Flashlight.Get():nullptr;const FVector To=Mid-Cam.Pos;
    const double Off=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Cam.Forward.GetSafeNormal(),To.GetSafeNormal()),-1.,1.)));
    UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: by the hood %.1f s and its prints not found: %.2f m off, %.0f deg from the view (%s), the lamp %s, %s, the eye %.2f m over them"),
     Hw.HoodTry,To.Size(),Off,S47Facing(Cam,Mid,5,55)?TEXT("in view"):TEXT("NOT in view"),Lamp&&Lamp->bOn&&!Lamp->Dead()?TEXT("on"):TEXT("OFF"),bDay?TEXT("by day"):TEXT("at night"),-To.Y);
   }
   if(bFound)
   {
    Haul.HoodFound=Haul.HoodNight();const FString K=Key(TEXT("hoodprints"),Haul.HoodNight());
    F->RecordEvidence(K,FS47Haulroad::HoodPrintsRecord(Clk(),bDay));F->TagEvidence(K,Folder(),S47Dossier::EType::Ground,Haul.HoodNight());
    Deed(TEXT("You found small bare prints on the hood of the truck."));
    UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the prints on the hood found (night %d)"),Haul.HoodNight());
    M->RequestAutosave();
   }
  }
 }
 {
  // The reflector post at the pull-off's edge, a tuft of their hair on its bolt at knee height, once they have been met.
  const bool bShow=bGround&&Haul.Met()>0;
  const bool bClose=bShow&&Hw.bPostPosed&&Near(Hw.PostBase,300);
  FVector Base;
  if(bShow&&(!Hw.bPostPosed||(bClose&&!Hw.bPostNear))&&Lay(FS47Haulroad::PostFor(Place),Base))
  {
   Hw.bPostPosed=true;Hw.PostBase=Base;Hw.bPostNear=Near(Base,300);
   PoseC(Hw.Post[0].Get(),Base+FVector(0,.55,0),0,FVector(.06,.55,.06));
   PoseC(Hw.Post[1].Get(),Base+FVector(0,1.0,.035),0,FVector(.05,.07,.012));
   Hw.HairAt=Base+FVector(0,.45,.04);
   for(int32 I=2;I<PostParts;++I)PoseC(Hw.Post[I].Get(),Hw.HairAt+FVector((I-3)*.018,-.02*(I%2),0),.4*(I-3),FVector(.012,.07,.012));
  }
  for(int32 I=0;I<PostParts;++I)ShowC(Hw.Post[I].Get(),bShow&&Hw.bPostPosed);
  if(bShow&&Hw.bPostPosed&&!Driving()&&Haul.HairFound==0&&Near(Hw.HairAt,3.5)&&SeenLit(Cam,Hw.HairAt,5,45,LitGround))
  {
   Haul.HairFound=Night;const FString K=Key(TEXT("hair"),Night);
   F->RecordEvidence(K,FS47Haulroad::HairRecord(Clk()));Tag(K,S47Dossier::EType::Ground);
   Deed(TEXT("You found coarse dark hair caught on the reflector post below Caliche."));
   UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the hair on the post found"));
   M->RequestAutosave();
  }
 }
 {
  // The holes in the east wash's cut bank where their prints lead: there for good once they have been met.
  const bool bShow=bGround&&Haul.DenThere();
  const bool bClose=bShow&&Hw.bDenPosed&&Near(Hw.DenAt,300);
  FVector Mid;
  if(bShow&&(!Hw.bDenPosed||(bClose&&!Hw.bDenNear))&&Lay(Den,Mid))
  {
   Hw.bDenPosed=true;Hw.DenAt=Mid;Hw.bDenNear=Near(Mid,300);
   // In a row across the way they came (their faces to the pull-off), each a dark mouth low in the bank with its dirt fanned out.
   const double Yw=FMath::Atan2(Place.X-Den.X,Place.Y-Den.Y);
   for(int32 I=0;I<DenHoles;++I)
   {
    const FVector At3=OnFigure(Mid,Yw,FVector((I-1)*1.7,0,(I%2)*.4));
    PoseC(Hw.Den[I].Get(),At3+FVector(0,.08,0),Yw,FVector(.62,.42,.5));
    PoseC(Hw.Den[DenHoles+I].Get(),OnFigure(At3,Yw,FVector(0,-.02,.75)),Yw,FVector(1.,.14,.8));
   }
   for(int32 I=DenHoles*2;I<DenParts;++I)PoseC(Hw.Den[I].Get(),OnFigure(Mid,Yw,FVector(-.18+.36*(I-DenHoles*2),.3,.28)),.5*I,FVector(.012,.08,.012));
  }
  for(int32 I=0;I<DenParts;++I)ShowC(Hw.Den[I].Get(),bShow&&Hw.bDenPosed);
  if(bShow&&Hw.bDenPosed&&!Driving()&&Haul.DenFound==0&&Near(Hw.DenAt,FS47Haulroad::DenFoundM)&&SeenLit(Cam,Hw.DenAt+FVector(0,.3,0),FS47Haulroad::DenFoundM+4,45,LitGround))
  {
   Haul.DenFound=Night;
   F->RecordEvidence(TEXT("haulroad_den"),FS47Haulroad::DenRecord(Clk()));F->TagEvidence(TEXT("haulroad_den"),Folder(),S47Dossier::EType::Ground,Night);
   Deed(TEXT("You found holes in the bank of the dry wash past the line shack."));
   UE_LOG(LogS47Haulroad,Display,TEXT("S47: haulroad: the holes in the east wash found (night %d): a pin on the map"),Night);
   M->RequestAutosave();
  }
 }
}
