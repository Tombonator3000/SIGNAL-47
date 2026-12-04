#include "S47TrailCamera.h"
#include "S47Album.h"
#include "S47Animals.h"
#include "S47FieldLife.h"
#include "S47FieldRadio.h"
#include "S47Figures.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Inter.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightRhythm.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47TrailCamera, Log, All);

namespace S47TrailCameraLocal
{
 const TCHAR* const CameraItem=TEXT("trail_camera");
 const TCHAR* const FilmItem=TEXT("trail_film");
 const TCHAR* const UseId=TEXT("ff:trailcam");
 TAutoConsoleVariable<int32> CvTrailWord(TEXT("s47.photo.TrailWord"),1,TEXT("Trail camera (PHOTO-SNEAK-20261130): 1 when one of them sets it off (not a coyote, not a light), Dale says so on the walkie the next morning, naming the camera's place and the hour; once a night. 0 as before."));
 // TRAIL-BEHIND-20261205 (N-21)
 TAutoConsoleVariable<int32> CvTrailBehind(TEXT("s47.photo.TrailBehind"),1,TEXT("Trail camera (N-21): 1 once in a game, from night 15 after 22:00, it takes a frame of the player standing in front of it, and in that frame only the painted outline stands a few metres behind him; the roll has one more frame than its counter, and the next night it lies knocked over. 0 as before."));
 // The way the lens looks (three's terms): the player's yaw, three's -Z at yaw 0.
 FVector Facing(double Yaw){return FVector(-FMath::Sin(Yaw),0,-FMath::Cos(Yaw));}
 // In front of it, within its cone (an infrared trip sees a wedge, not a ring).
 bool InCone(const FVector& Lens,double Yaw,const FVector& P)
 {
  const FVector D(P.X-Lens.X,0,P.Z-Lens.Z);const double L=D.Size();if(L<.5)return true;
  return FVector::DotProduct(D/L,Facing(Yaw))>=FMath::Cos(FMath::DegreesToRadians(55.));
 }
 double YawOf(const S47J::FObj& O)
 {
  const double Y=S47J::Num(O,TEXT("yaw"),0);
  return FMath::IsFinite(Y)?FMath::Clamp(Y,-UE_DOUBLE_TWO_PI,UE_DOUBLE_TWO_PI):0;
 }
 TArray<FString> Strings(const S47J::FObj& O,const TCHAR* Key,int32 Most)
 {
  TArray<FString> Out;
  for(const TSharedPtr<FJsonValue>& V:S47J::Arr(O,Key)){FString S;if(V.IsValid()&&V->TryGetString(S)&&!S.IsEmpty()&&S.Len()<96&&Out.Num()<Most)Out.Add(S);}
  return Out;
 }
}

bool FS47TrailCamera::Owned() const{return M&&M->Freeform&&M->Freeform->InventoryCount(S47TrailCameraLocal::CameraItem)>0;}
FS47Album* FS47TrailCamera::Album() const{return M&&M->Night?M->Night->Album.Get():nullptr;}
FVector FS47TrailCamera::LensAt() const{return At+FVector(0,.95,0)+S47TrailCameraLocal::Facing(Yaw)*.12;}

void FS47TrailCamera::Begin(const S47J::FObj& Saved)
{
 using namespace S47TrailCameraLocal;
 Stop();Life=MakeShared<uint8>(0);
 bOut=false;bKnocked=false;Area.Empty();Title.Empty();At=FVector::ZeroVector;Yaw=0;SetClock=0;LastFrame=-1e9;KnockClock=-1;LookIn=0;Taken.Reset();Fired.Reset();
 WordClock=-1;WordTry=0;WordNight=0;WordPlace.Empty();
 BehindClock=-1;BehindNight=0;BehindId.Empty();bBehindKnocked=false; // TRAIL-BEHIND-20261205 (N-21)
 if(Saved.IsValid())
 {
  const double Bc=S47J::Num(Saved,TEXT("behindClock"),-1);
  if(FMath::IsFinite(Bc)&&Bc>=0)
  {
   BehindClock=Bc;const double Bn=S47J::Num(Saved,TEXT("behindNight"),0);BehindNight=FMath::IsFinite(Bn)?FMath::Clamp(int32(Bn),0,100000):0;
   BehindId=S47J::Str(Saved,TEXT("behindId")).Left(96);bBehindKnocked=S47J::Bool(Saved,TEXT("behindKnocked"));
  }
 }
 // PHOTO-SNEAK-20261130 (6): Dale's word still due (kept whether the camera is out or not; an older save has none)
 if(Saved.IsValid())
 {
  const double Wc=S47J::Num(Saved,TEXT("wordClock"),-1);
  if(FMath::IsFinite(Wc)&&Wc>=0){WordClock=Wc;WordPlace=S47J::Str(Saved,TEXT("wordPlace")).Left(80);}
  const double Wn=S47J::Num(Saved,TEXT("wordNight"),0);WordNight=FMath::IsFinite(Wn)?FMath::Clamp(int32(Wn),0,100000):0;
 }
 // An older save has no trail camera at all: none out.
 if(Saved.IsValid()&&S47J::Bool(Saved,TEXT("out")))
 {
  const auto A=S47J::Nums(Saved,TEXT("at"));const double Clock=S47J::Num(Saved,TEXT("clock"));
  const FString InArea=S47J::Str(Saved,TEXT("area"));
  if(A.Num()==3&&FMath::IsFinite(A[0])&&FMath::IsFinite(A[1])&&FMath::IsFinite(A[2])&&FMath::IsFinite(Clock)&&(InArea==TEXT("saro")||InArea==TEXT("road")))
  {
   bOut=true;Area=InArea;Title=S47J::Str(Saved,TEXT("title")).Left(80);At=FVector(A[0],A[1],A[2]);SetClock=Clock;Yaw=YawOf(Saved);
   Taken=Strings(Saved,TEXT("frames"),Roll);Fired=Strings(Saved,TEXT("fired"),Roll*BodyFrames);
   const double Last=S47J::Num(Saved,TEXT("last"),-1e9);LastFrame=FMath::IsFinite(Last)?Last:-1e9;
   bKnocked=S47J::Bool(Saved,TEXT("knocked"));const double K=S47J::Num(Saved,TEXT("knockClock"),-1);KnockClock=bKnocked&&FMath::IsFinite(K)?K:-1;
  }
 }
 if(M&&IsValid(M->Web.Get())&&Scene.Get()!=M->Web.Get()){bBuilt=false;Saro=FProp();Road=FProp();}
 if(M&&IsValid(M->Web.Get()))Build();
 Layout();
}
void FS47TrailCamera::Stop(){Life.Reset();DropBehindStaged();}
S47J::FObj FS47TrailCamera::Save() const
{
 auto O=S47J::New();
 if(WordClock>=0){S47J::Set(O,TEXT("wordClock"),WordClock);S47J::Set(O,TEXT("wordPlace"),WordPlace);} // PHOTO-SNEAK-20261130 (6)
 if(WordNight>0)S47J::Set(O,TEXT("wordNight"),double(WordNight));
 if(BehindClock>=0) // TRAIL-BEHIND-20261205 (N-21): once in a game, kept whether the camera is out or not
 {
  S47J::Set(O,TEXT("behindClock"),BehindClock);S47J::Set(O,TEXT("behindNight"),double(BehindNight));S47J::Set(O,TEXT("behindId"),BehindId);
  if(bBehindKnocked)S47J::Set(O,TEXT("behindKnocked"),true);
 }
 if(!bOut)return O;
 S47J::Set(O,TEXT("out"),true);S47J::Set(O,TEXT("area"),Area);S47J::Set(O,TEXT("title"),Title);S47J::Set(O,TEXT("clock"),SetClock);
 S47J::Set(O,TEXT("at"),TArray<double>{At.X,At.Y,At.Z});if(Yaw!=0)S47J::Set(O,TEXT("yaw"),Yaw);
 const auto Arr=[](const TArray<FString>& In){TArray<TSharedPtr<FJsonValue>> Out;for(const FString& S:In)Out.Add(MakeShared<FJsonValueString>(S));return Out;};
 if(Taken.Num())O->SetArrayField(TEXT("frames"),Arr(Taken));
 if(Fired.Num())O->SetArrayField(TEXT("fired"),Arr(Fired));
 if(LastFrame>-1e8)S47J::Set(O,TEXT("last"),LastFrame);
 if(bKnocked){S47J::Set(O,TEXT("knocked"),true);S47J::Set(O,TEXT("knockClock"),KnockClock);}
 return O;
}

bool FS47TrailCamera::Build()
{
 using namespace S47TrailCameraLocal;
 if(bBuilt)return true;
 if(!M||!IsValid(M->Web.Get())||!IsValid(M->Inter))return false;
 const int32 SaroRoot=M->Web->Handle(TEXT("ext.group")),RoadRoot=M->Web->Handle(TEXT("world.legs.road.area.group"));if(SaroRoot<0||RoadRoot<0)return false;
 auto* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* Tube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));if(!Box||!Tube||!Base)return false;
 // A greybox, simple and of its size: a weathered fence post, an olive steel box strapped to it, a black lens and flash window.
 const auto Part=[&](int32 Root,const FString& Name,UStaticMesh* Mesh,const FLinearColor& Col,TWeakObjectPtr<UStaticMeshComponent>& Out)->int32
 {
  auto* C=NewObject<UStaticMeshComponent>(M->Web.Get(),*Name);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(M->Web->GetRootComponent());
  auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web.Get());Mat->SetVectorParameterValue(TEXT("Color"),Col);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);
  C->SetStaticMesh(Mesh);C->SetMaterial(0,Mat);C->SetCastShadow(true);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);C->RegisterComponent();
  Out=C;return M->Web->AdoptNode(C,Root,Name);
 };
 const auto Make=[&](int32 Root,const TCHAR* Tag,FProp& P)
 {
  Part(Root,FString::Printf(TEXT("%s:post"),Tag),Tube,FLinearColor(.2f,.16f,.11f),P.Post);
  const int32 BodyNode=Part(Root,FString(Tag),Box,FLinearColor(.16f,.17f,.1f),P.Body);
  Part(Root,FString::Printf(TEXT("%s:lens"),Tag),Tube,FLinearColor(.02f,.02f,.02f),P.Lens);
  P.Obj=M->Web->ObjAt(BodyNode);
 };
 Make(SaroRoot,UseId,Saro);Make(RoadRoot,TEXT("ff:trailcam:road"),Road);
 const TWeakPtr<uint8> Guard=Life;
 FS47Interactable I;I.Id=UseId;I.Object=Saro.Obj;I.Range=2.6;
 I.Label=[this,Guard]
 {
  if(!Guard.IsValid()||!bOut)return FString();
  return bKnocked?FString::Printf(TEXT("Trail camera, knocked over / counter at %d / take it down"),Counter()):FString::Printf(TEXT("Trail camera / counter at %d of %d / take down the roll"),Counter(),Roll);
 };
 I.Use=[this,Guard]{if(Guard.IsValid())Collect();};I.Examine=I.Label;
 M->Inter->Add(I);
 for(const FProp* P:{&Saro,&Road})if(P->Obj)M->Web->MarkUsable(P->Obj.I,UseId);
 Scene=M->Web;bBuilt=true;return true;
}
void FS47TrailCamera::Layout()
{
 if(!bBuilt)return;
 // Standing: the post's foot where it was set, the lens the way the player looked. Knocked: the whole of it flat on its side.
 const FQuat Root=S47Three::Euler(bKnocked?-1.45:0,Yaw,bKnocked?.25:0,TEXT("YXZ"));
 const auto Put=[&](UStaticMeshComponent* C,const FVector& Local,const FQuat& LocalRot,const FVector& Scale)
 {
  double E[16];S47Three::Compose(At+Root.RotateVector(Local),Root*LocalRot,Scale,E);C->SetWorldTransform(S47Three::MatToUE(E));
 };
 const FQuat Lie=S47Three::Euler(UE_HALF_PI,0,0); // a cylinder's axis along the lens's way
 for(FProp* P:{&Saro,&Road})
 {
  const bool bThis=bOut&&(P==&Saro)==(Area==TEXT("saro"));
  for(UStaticMeshComponent* C:{P->Post.Get(),P->Body.Get(),P->Lens.Get()})
  {
   if(!C)continue;
   C->SetVisibility(bThis);C->SetHiddenInGame(!bThis);C->SetCollisionEnabled(bThis&&C==P->Body.Get()?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
  }
  if(!bThis)continue;
  if(auto* C=P->Post.Get())Put(C,FVector(0,.6,.07),FQuat::Identity,FVector(.09,1.2,.09));
  if(auto* C=P->Body.Get())Put(C,FVector(0,.95,0),FQuat::Identity,FVector(.15,.22,.1));
  if(auto* C=P->Lens.Get())Put(C,FVector(0,.97,-.06),Lie,FVector(.055,.04,.055));
 }
}

FString FS47TrailCamera::CannotSet() const
{
 using namespace S47TrailCameraLocal;
 if(!M||!M->Freeform||!M->Player||!M->Web)return TEXT("Not here.");
 if(!Owned())return FString::Printf(TEXT("No trail camera. CALICHE FEED & SEED sells one, $%d."),CameraPrice);
 if(bOut)return FString::Printf(TEXT("The trail camera is already out at %s."),*Title);
 if(M->Freeform->InventoryCount(FilmItem)<=0)return FString::Printf(TEXT("No trail film at SARO. CALICHE FEED & SEED has it, $%d a roll with fresh cells."),FilmPrice);
 if(M->World&&M->World->bDriving)return TEXT("Out of the truck first.");
 if(const FString Here=M->Web->Area();Here!=TEXT("saro")&&Here!=TEXT("road")&&Here!=TEXT("diner"))return TEXT("Not in here: out on the land, at a post.");
 return FString();
}
bool FS47TrailCamera::SetHere(const FString& InTitle)
{
 using namespace S47TrailCameraLocal;
 if(!CannotSet().IsEmpty()||!M->Freeform->Consume(FilmItem))return false;
 if(FS47Album* A=Album();A&&Taken.Num())A->TakeFromTrail(Taken); // (none should be left in it; never lose a frame)
 bOut=true;bKnocked=false;Title=InTitle;SetClock=M->Freeform->Clock();LastFrame=-1e9;KnockClock=-1;Taken.Reset();Fired.Reset();
 Area=M->Web->Area();if(Area==TEXT("diner"))Area=TEXT("road");
 Yaw=FMath::IsFinite(M->Player->Yaw)?FMath::Fmod(M->Player->Yaw,UE_DOUBLE_TWO_PI):0;
 // A step in front of where the player stands, facing out the way the player looks.
 const FVector Ahead=FVector(M->Player->Pos.X,0,M->Player->Pos.Z)+Facing(Yaw)*1.;
 At=FVector(Ahead.X,M->Player->FloorY,Ahead.Z); // (a metre on, the ground the player stands on)
 if(!bBuilt)Build();
 Layout();
 if(M->UI)M->UI->Toast(FString::Printf(TEXT("Trail camera strapped to a post, facing the way you look. %d frames, three nights of cells. Take the roll down here."),Roll),5);
 UE_LOG(LogS47TrailCamera,Display,TEXT("S47: trail camera set at %s (%s)"),*Title,*Area);
 M->RequestAutosave();return true;
}

bool FS47TrailCamera::Watching(double Clock,double SetAt,int32 FramesTaken,bool bDown)
{
 return !bDown&&FramesTaken<Roll&&FMath::IsFinite(Clock)&&Clock>=SetAt&&Clock-SetAt<=BatteryNights*86400.;
}
bool FS47TrailCamera::MayFire(const TArray<FString>& SoFar,const FString& What,int32 Night,double Clock,double Previous)
{
 if(What.IsEmpty()||Clock-Previous<Gap)return false;
 const FString Key=FiredKey(What,Night);int32 N=0;for(const FString& F:SoFar)N+=F==Key?1:0;
 return N<(What.StartsWith(TEXT("body:"))?BodyFrames:1);
}
bool FS47TrailCamera::KnockRoll(int32 Seed,int32 Night,double SetAt)
{
 return FS47NightRhythm::Roll(Seed,Night,0x4b4e4f43u^uint32(int64(FMath::FloorToDouble(FMath::Max(0.,SetAt)))&0xffffff))<.34f;
}
FString FS47TrailCamera::CollectText(const FString& Place,int32 Count,bool bDown,double DownAt,bool bFlat,int32 OnRoll)
{
 FString T=FString::Printf(TEXT("Trail camera at %s. The counter reads %d of %d."),*Place,Count,Roll);
 if(bDown)
 {
  const int32 Secs=DownAt>=0?int32(FMath::Fmod(DownAt,86400.)):0;
  T+=FString::Printf(TEXT(" It was lying on its side in the dirt, the strap torn loose from the post. Its clock stopped at %02d:%02d; nothing on the roll after that."),Secs/3600,(Secs/60)%60);
 }
 else if(bFlat)T+=TEXT(" The cells are flat.");
 if(Count<=0&&OnRoll<=0)T+=TEXT(" Nothing came by that set it off."); // (N-21: a frame on the roll it did not count is still film to develop)
 else T+=TEXT(" The roll is out of it: develop it at the wet bench at SARO, or leave it at the film counter in Caliche Drug.");
 return T;
}
bool FS47TrailCamera::Collect()
{
 if(!bOut||!M||!M->Freeform)return false;
 const double Now=M->Freeform->Clock();
 const bool bFlat=Now-SetClock>BatteryNights*86400.;
 const int32 Released=Album()?Album()->TakeFromTrail(Taken):0;
 const FString Page=CollectText(Title,Counter(),bKnocked,KnockClock,bFlat,Taken.Num());
 UE_LOG(LogS47TrailCamera,Display,TEXT("S47: trail camera at %s taken down: %d frames on the roll, %d released, knocked %d"),*Title,Taken.Num(),Released,bKnocked);
 bOut=false;bKnocked=false;Taken.Reset();Fired.Reset();LastFrame=-1e9;KnockClock=-1;Layout();
 if(M->UI)M->UI->Open(S47Kit::Shell(M->UI,TEXT("TRAIL CAMERA"),S47Kit::Col({S47Kit::Text(Page),S47Kit::Small(FString::Printf(TEXT("Back in your kit. A fresh roll of trail film sets it again (CALICHE FEED & SEED, $%d)."),FilmPrice))}),760));
 M->RequestAutosave();return true;
}

bool FS47TrailCamera::Sees(const FVector& Lens,const FVector& P,const TArray<const UPrimitiveComponent*>* Parts) const
{
 if(!M||!M->Web||!M->Web->GetWorld())return false;
 FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47TrailCamera),true);
 for(const FProp* Pr:{&Saro,&Road})for(const UStaticMeshComponent* C:{Pr->Post.Get(),Pr->Body.Get(),Pr->Lens.Get()})if(C)Q.AddIgnoredComponent(C);
 if(M->Player)Q.AddIgnoredActor(M->Player);
 const FVector A=S47Three::ToUE(Lens),B=S47Three::ToUE(P);
 if(!M->Web->GetWorld()->LineTraceSingleByChannel(Hit,A,B,ECC_Visibility,Q))return true;
 return Hit.Distance>FVector::Dist(A,B)-60.||(Parts&&Parts->Contains(Hit.Component.Get()));
}
void FS47TrailCamera::Watch()
{
 using namespace S47TrailCameraLocal;
 if(!bOut||!M||!M->Freeform||!M->Web||!M->Freeform->RulesLive())return;
 // Only the world it stands in, while that world is going on (as the trip camera): what is not loaded does not pass.
 FString Here=M->Web->Area();if(Here==TEXT("diner"))Here=TEXT("road");
 if(Here!=Area||M->Freeform->Held())return;
 auto& F=*M->Freeform;const double Now=F.Clock();
 const double Hour=FMath::Fmod(Now,86400.)/3600.;
 if(!(Hour>=19||Hour<FS47NightRhythm::EndHour))return;
 if(!Watching(Now,SetClock,Taken.Num(),bKnocked))return;
 const int32 Night=FS47FreeformSession::NightOf(Now);
 const FVector Lens=LensAt();
 const auto Flat=[&Lens](const FVector& P){return FVector2D::Distance(FVector2D(P.X,P.Z),FVector2D(Lens.X,Lens.Z));};
 // What passes, strongest first, the first it may still take a frame of: the night's bodies and lights (the trip camera's rule), a
 // coyote, a drawn subject of the night's happenings. Each only as it really is there now, in front of the lens and in sight.
 FString What,Text;FVector Look=FVector::ZeroVector;bool bBody=false;
 const auto See=[this,&Lens](const FVector& P){return Sees(Lens,P);};
 const TFunction<bool(const FVector&)> Cone=[this,&Lens](const FVector& P){return InCone(Lens,Yaw,P);};
 // Close enough to the post, from any side, and it is knocked flat (now and then): a frame of it first if it is in front, then no more.
 {
  FVector Near=FVector::ZeroVector;FString Who;
  if(!bKnocked&&FS47TripCamera::Passing(M,Lens,KnockReach,0,See,Near,Who,true)==FS47TripCamera::ECatch::Body&&KnockRoll(F.Seed(),Night,SetClock)){bKnocked=true;KnockClock=Now;}
 }
 // The first of what passes in reach that is in front of it (its cone), only as really presented there now.
 FVector Seen=FVector::ZeroVector;FString Passed;
 const FS47TripCamera::ECatch Got=FS47TripCamera::Passing(M,Lens,Reach,LightReach,See,Seen,Passed,true,Cone);
 if(Got==FS47TripCamera::ECatch::Body&&MayFire(Fired,Passed,Night,Now,LastFrame)){What=Passed;Look=Seen;bBody=true;Text=FString::Printf(TEXT("Trail camera, %s. Flash frame: something close in front of the post."),*Title);}
 else if(Got==FS47TripCamera::ECatch::Light&&MayFire(Fired,Passed,Night,Now,LastFrame)){What=Passed;Look=FVector(Seen.X,At.Y+.6,Seen.Z);Text=FString::Printf(TEXT("Trail camera, %s. The cell fired on light: the ground lit hard from above."),*Title);}
 if(What.IsEmpty()&&M->Animals.IsValid())
  if(FVector Coy;M->Animals->CoyoteWhere(Coy)&&Flat(Coy)<Reach&&InCone(Lens,Yaw,Coy)&&Sees(Lens,Coy+FVector(0,.5,0))&&MayFire(Fired,TEXT("coyote"),Night,Now,LastFrame))
  {What=TEXT("coyote");Look=Coy+FVector(0,.4,0);Text=FString::Printf(TEXT("Trail camera, %s. A coyote, its eyes lit by the flash."),*Title);}
 if(What.IsEmpty()&&F.Happenings)
 {
  TArray<FS47Happenings::FPhotoSubject> Drawn;F.Happenings->PhotoSubjects(Drawn);
  for(const FS47Happenings::FPhotoSubject& D:Drawn)
  {
   const FString Key=TEXT("night:")+D.Kind;
   if(!MayFire(Fired,Key,Night,Now,LastFrame))continue;
   TOptional<FVector> Hit;
   if(D.Box.IsValid){const FVector C=S47Three::ToThree(D.Box.GetCenter());if(Flat(C)<Reach&&InCone(Lens,Yaw,C)&&Sees(Lens,C,&D.Parts))Hit=C;}
   for(int32 I=0;!Hit&&I<D.Lights.Num();++I){const FVector L=S47Three::ToThree(D.Lights[I]);if(Flat(L)<LightReach&&InCone(Lens,Yaw,L)&&Sees(Lens,L,&D.Parts))Hit=L;}
   if(!Hit)continue;
   What=Key;Look=*Hit;Text=FString::Printf(TEXT("Trail camera, %s. Something set it off."),*Title);break;
  }
 }
 if(!What.IsEmpty())
 {
  FString Id;
  if(FS47Album* A=Album();A&&A->ExposeTrail(Lens,Look,Text,Title,bBody,Id))
  {
   Taken.Add(Id);Fired.Add(FiredKey(What,Night));LastFrame=Now;
   UE_LOG(LogS47TrailCamera,Display,TEXT("S47: trail camera at %s took %s of %s (%d of %d)"),*Title,*Id,*What,Taken.Num(),Roll);
   // PHOTO-SNEAK-20261130 (6): one of them in front of it: Dale's word in the morning, once a night
   if(NoteWord(bBody,WordNight,Night,TrailWord())){WordNight=Night;WordClock=Now;WordPlace=Title;UE_LOG(LogS47TrailCamera,Display,TEXT("S47: trail camera at %s: Dale's word due in the morning"),*Title);}
  }
  else LastFrame=Now; // nothing rendered: wait as after a frame, not a try every tick
 }
 // TRAIL-BEHIND-20261205 (N-21): nothing else in front of it this time: the player himself, once in a game
 if(What.IsEmpty())TakeBehind(false);
 if(!What.IsEmpty()||bKnocked)
 {
  if(bKnocked&&KnockClock==Now){Layout();UE_LOG(LogS47TrailCamera,Display,TEXT("S47: trail camera at %s knocked over at %.0f"),*Title,Now);}
  M->RequestAutosave();
 }
}
// ---------------------------------------------------------------- TRAIL-BEHIND-20261205 (N-21): the frame of the player
bool FS47TrailCamera::TrailBehind(){return S47TrailCameraLocal::CvTrailBehind.GetValueOnGameThread()!=0;}
int32 FS47TrailCamera::Counter() const{return Taken.Num()-(TrailBehind()&&!BehindId.IsEmpty()&&Taken.Contains(BehindId)?1:0);}
bool FS47TrailCamera::BehindMay(bool bRule,bool bDoneBefore,int32 Night,double Clock,double Previous,bool bOtherNow)
{
 if(!bRule||bDoneBefore||bOtherNow||Night<BehindFromNight||!FMath::IsFinite(Clock)||Clock-Previous<60)return false;
 const double Hour=FMath::Fmod(Clock,86400.)/3600.;
 return Hour>=BehindFromHour||Hour<FS47NightRhythm::EndHour;
}
bool FS47TrailCamera::BehindKnockDue(bool bRule,int32 FrameNight,int32 Night,double Clock,bool bRollIn,bool bDown,bool bDoneBefore)
{
 if(!bRule||FrameNight<=0||bDoneBefore||!bRollIn||bDown||Night<=FrameNight||!FMath::IsFinite(Clock))return false;
 const double Hour=FMath::Fmod(Clock,86400.)/3600.;
 return Hour>=19||Hour<FS47NightRhythm::EndHour;
}
FVector FS47TrailCamera::BehindSpot(const FVector& Lens,const FVector& Feet,double D,double Side)
{
 FVector Way(Feet.X-Lens.X,0,Feet.Z-Lens.Z);
 if(!Way.Normalize())Way=FVector(0,0,-1);
 const FVector Right(-Way.Z,0,Way.X); // (three: y up; the lens looking along Way, this is to its right)
 return FVector(Feet.X,Feet.Y,Feet.Z)+Way*D+Right*Side;
}
bool FS47TrailCamera::TakeBehind(bool bForced)
{
 using namespace S47TrailCameraLocal;
 if(!bOut||!TrailBehind()||!M||!M->Freeform||!M->Web||!M->Player||!M->Web->GetWorld())return false;
 if(M->World&&M->World->bDriving)return false;
 FString Here=M->Web->Area();if(Here==TEXT("diner"))Here=TEXT("road");
 if(Here!=Area)return false;
 auto& F=*M->Freeform;const double Now=F.Clock();const int32 Night=FS47FreeformSession::NightOf(Now);
 if(bKnocked||Taken.Num()>=Roll)return false;
 if(!bForced&&(!Watching(Now,SetClock,Taken.Num(),bKnocked)||!BehindMay(true,BehindClock>=0,Night,Now,LastFrame,false)))return false;
 const FVector Lens=LensAt();
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const FVector Chest=Feet+FVector(0,1.25,0);
 const double Dist=FVector2D::Distance(FVector2D(Feet.X,Feet.Z),FVector2D(Lens.X,Lens.Z));
 if(Dist<.8)return false; // (even forced: a way from the lens to him)
 if(!bForced&&(Dist<BehindMinM||Dist>BehindMaxM||!InCone(Lens,Yaw,Feet)||!Sees(Lens,Chest)))return false;
 // where it stands: on the ground, in the lens's clear sight, BehindNear to BehindFar on past him, a little to one side (the seed's)
 UWorld* World=M->Web->GetWorld();
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47TrailBehind),true);Q.AddIgnoredActor(M->Player);
 for(const FProp* Pr:{&Saro,&Road})for(const UStaticMeshComponent* C:{Pr->Post.Get(),Pr->Body.Get(),Pr->Lens.Get()})if(C)Q.AddIgnoredComponent(C);
 const double Hand=FS47NightRhythm::Roll(F.Seed(),Night,0x42484e44u)<.5f?1.:-1.;
 TOptional<FVector> Spot;double SpotD=0,SpotSide=0;
 for(const double D:{.5*(BehindNear+BehindFar),BehindNear,BehindFar})for(const double S:{Hand,-Hand})
 {
  if(Spot)break;
  FVector P=BehindSpot(Lens,Feet,D,S*BehindSide);
  FHitResult Down;
  if(!World->LineTraceSingleByChannel(Down,S47Three::ToUE(P+FVector(0,2.5,0)),S47Three::ToUE(P-FVector(0,3,0)),ECC_Visibility,Q))continue;
  P.Y=S47Three::ToThree(Down.ImpactPoint).Y;
  if(FMath::Abs(P.Y-Feet.Y)>1.2||!Sees(Lens,P+FVector(0,1.6,0)))continue;
  Spot=P;SpotD=D;SpotSide=S*BehindSide;
 }
 if(!Spot)
 {
  if(bForced){UE_LOG(LogS47TrailCamera,Display,TEXT("S47: trail camera at %s: no ground in clear sight behind the player for the outline"),*Title);}
  else LastFrame=Now; // (review: back off a minute, BehindMay's gap, instead of six traces every look)
  DropBehindStaged();
  return false;
 }
 // Made one look ahead of the render (review): the card's texture uploaded and both proxies in the scene, hidden, before the capture; the
 // render comes at the next look (0.25 s on), the conditions asked again then. The outline: its head tipped, the flash on its edge, about
 // two metres; him in his jacket.
 if(!BehindFig.IsValid()||!BehindFig->G||BehindStagedWeb.Get()!=M->Web.Get())
 {
  DropBehindStaged();
  BehindFig=MakeShared<FS47CardSilhouette>(M->Web.Get(),TEXT("trail:behind"),0x141923u,FS47CardSilhouette::EPose::Bent);
  if(!BehindFig->Painted()||!BehindFig->G)
  {
   UE_LOG(LogS47TrailCamera,Display,TEXT("S47: trail camera at %s: the painted outline is not in this build; no frame of the player"),*Title);
   DropBehindStaged();
   BehindClock=Now;BehindNight=Night;BehindId.Empty();bBehindKnocked=true; // (once in a game all the same: never tried every tick)
   return false;
  }
  BehindFig->Rim(0x5a5248u); // half lit: the flash's warm grey along it, the rest of it dark
  BehindFig->G->RenderOrder(1);BehindFig->G->SetVisible(false);BehindFig->G->AddToScene();
  BehindSelf=MakeShared<FS47JacketWalker>(M->Web.Get(),TEXT("trail:self"));
  if(BehindSelf->G){BehindSelf->Stand();BehindSelf->G->SetVisible(false);BehindSelf->G->AddToScene();}
  BehindStagedWeb=M->Web.Get();BehindStagedFor=0;bBehindForcePending=bForced;
  return false;
 }
 bBehindForcePending=false;
 BehindFig->G->Root().Position=*Spot;BehindFig->G->Root().Scale=FVector(1.5);BehindFig->G->Root().Apply();
 BehindFig->G->SetVisible(true);BehindFig->Face(Lens);
 if(BehindSelf.IsValid()&&BehindSelf->G)
 {
  BehindSelf->G->Root().Position=Feet;BehindSelf->G->Root().Rotation=FVector(0,FMath::IsFinite(M->Player->Yaw)?M->Player->Yaw:0.,0);BehindSelf->G->Root().Apply();
  BehindSelf->G->SetVisible(true);BehindSelf->Shine(1.);
 }
 FString Id;
 const bool bTook=Album()&&Album()->ExposeTrail(Lens,Chest,FString::Printf(TEXT("Trail camera, %s. Something set it off."),*Title),Title,true,Id);
 // taken down in the same frame: nothing of it stands there in the world
 DropBehindStaged();
 LastFrame=Now;
 if(!bTook)return false;
 Taken.Add(Id);Fired.Add(FiredKey(TEXT("player"),Night));
 BehindClock=Now;BehindNight=Night;BehindId=Id;bBehindKnocked=false;
 UE_LOG(LogS47TrailCamera,Display,TEXT("S47: trail camera at %s took %s of the player (one more than fired)%s; the outline %.1f m behind him, %.1f m to the side, %.1f m from the lens"),
  *Title,*Id,bForced?TEXT(" (F10, now)"):TEXT(""),SpotD,SpotSide,Dist+SpotD);
 M->RequestAutosave();
 return true;
}
void FS47TrailCamera::DropBehindStaged()
{
 if(BehindFig.IsValid()&&BehindFig->G&&BehindStagedWeb.IsValid()){BehindFig->G->SetVisible(false);BehindFig->G->RemoveFromScene();}
 if(BehindSelf.IsValid()&&BehindSelf->G&&BehindStagedWeb.IsValid()){BehindSelf->G->SetVisible(false);BehindSelf->G->RemoveFromScene();}
 BehindFig.Reset();BehindSelf.Reset();BehindStagedWeb.Reset();BehindStagedFor=0;bBehindForcePending=false;
}
void FS47TrailCamera::StepBehindKnock()
{
 if(BehindClock<0||bBehindKnocked||!bOut||!M||!M->Freeform||!M->Freeform->RulesLive()||M->Freeform->Held())return;
 const double Now=M->Freeform->Clock();
 if(!BehindKnockDue(TrailBehind(),BehindNight,FS47FreeformSession::NightOf(Now),Now,Taken.Contains(BehindId),bKnocked,bBehindKnocked))return;
 // never while he watches it: away in another world, or out of the way
 FString Here=M->Web?M->Web->Area():FString();if(Here==TEXT("diner"))Here=TEXT("road");
 if(Here==Area&&M->Player&&FVector2D::Distance(FVector2D(M->Player->Pos.X,M->Player->Pos.Z),FVector2D(At.X,At.Z))<BehindUnseenM)return;
 bKnocked=true;KnockClock=Now;bBehindKnocked=true;Layout();
 UE_LOG(LogS47TrailCamera,Display,TEXT("S47: trail camera at %s knocked over at %.0f, the night after it took the player (%s)"),*Title,Now,*BehindId);
 M->RequestAutosave();
}
bool FS47TrailCamera::TrailWord(){return S47TrailCameraLocal::CvTrailWord.GetValueOnGameThread()!=0;}
bool FS47TrailCamera::WordDue(double Now,double FrameClock)
{
 if(!FMath::IsFinite(Now)||!FMath::IsFinite(FrameClock)||FrameClock<0||Now<=FrameClock||Now-FrameClock>WordLapse)return false;
 const double Hour=FMath::Fmod(Now,86400.)/3600.;
 return Hour>=WordFromHour&&Hour<WordToHour;
}
FString FS47TrailCamera::DaleWord(const FString& Place,double FrameClock)
{
 const int32 Hour=FMath::IsFinite(FrameClock)&&FrameClock>=0?int32(FMath::Fmod(FrameClock,86400.)/3600.)%24:0;
 const FString Where=Place.IsEmpty()?FString(TEXT("out there")):TEXT("out at ")+Place;
 return FString::Printf(TEXT("Your trail camera %s went off last night, a little after %02d:00. I saw the flash. That was no coyote. Go pull the roll. Dale out."),*Where,Hour);
}
void FS47TrailCamera::StepWord(double Dt)
{
 if(WordClock<0||!M||!M->Freeform)return;
 if(!TrailWord()){WordClock=-1;return;}
 const double Now=M->Freeform->Clock();
 if(Now<WordClock||Now-WordClock>WordLapse){UE_LOG(LogS47TrailCamera,Display,TEXT("S47: trail camera: Dale's word about %s let go"),*WordPlace);WordClock=-1;return;}
 WordTry-=Dt;if(WordTry>0)return;WordTry=5;
 if(!WordDue(Now,WordClock)||!M->FieldRadio.IsValid()||FS47FieldRadio::DaleOnAir(M)||M->ModalOpen())return;
 if(M->FieldRadio->Message(TEXT("DALE: ")+DaleWord(WordPlace,WordClock),true))
 {
  UE_LOG(LogS47TrailCamera,Display,TEXT("S47: trail camera: Dale's word on the walkie about %s"),*WordPlace);
  WordClock=-1;M->RequestAutosave();
 }
}
void FS47TrailCamera::Step(double Dt)
{
 if(bBuilt&&!Saro.Body.IsValid()){bBuilt=false;Build();Layout();}
 StepWord(Dt); // PHOTO-SNEAK-20261130 (6)
 // A camera that is not out holds no film: anything still marked as in it (a save edited, a lost record) comes out, never lost.
 if(!bOut)if(FS47Album* A=Album();A&&A->InTrail()>0)A->TakeFromTrail({});
 // TRAIL-BEHIND (N-21): the figures made for a render that did not come (he moved off, the night changed) go after two seconds;
 // an F10 frame is rendered at the next step, once they are made
 if(BehindFig.IsValid()){BehindStagedFor+=Dt;if(bBehindForcePending&&BehindStagedFor<=2)TakeBehind(true);else if(BehindStagedFor>2)DropBehindStaged();}
 LookIn-=Dt;if(LookIn>0)return;LookIn=.25;
 Watch();
 StepBehindKnock(); // TRAIL-BEHIND-20261205 (N-21)
}

bool FS47TrailCamera::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s trail camera: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 // Save and Continue
 FS47TrailCamera None(nullptr);None.Begin(nullptr);Check(None.Save()->Values.Num()==0&&!None.Out()&&None.Frames()==0,TEXT("an older save has none out and writes none"));
 auto O=S47J::New();S47J::Set(O,TEXT("out"),true);S47J::Set(O,TEXT("area"),TEXT("road"));S47J::Set(O,TEXT("title"),TEXT("the windmill"));S47J::Set(O,TEXT("clock"),90000.);
 S47J::Set(O,TEXT("at"),TArray<double>{12,3,-40});S47J::Set(O,TEXT("yaw"),1.25);
 O->SetArrayField(TEXT("frames"),{MakeShared<FJsonValueString>(TEXT("trail3@93000")),MakeShared<FJsonValueString>(TEXT("trail4@93100"))});
 O->SetArrayField(TEXT("fired"),{MakeShared<FJsonValueString>(TEXT("n2:body:glimpse1")),MakeShared<FJsonValueString>(TEXT("n2:coyote"))});
 S47J::Set(O,TEXT("last"),93100.);S47J::Set(O,TEXT("knocked"),true);S47J::Set(O,TEXT("knockClock"),93120.);
 FS47TrailCamera Kept(nullptr);Kept.Begin(S47J::Read(S47J::Write(O)));
 Check(Kept.Out()&&Kept.Frames()==2&&Kept.Knocked()&&Kept.At.Equals(FVector(12,3,-40))&&FMath::IsNearlyEqual(Kept.Yaw,1.25)&&Kept.Area==TEXT("road")&&Kept.Fired.Num()==2,
  TEXT("the post's place, the way it faces, its frames, what it fired on and that it was knocked over survive a Continue"));
 Check(S47J::Write(Kept.Save())==S47J::Write(S47J::Read(S47J::Write(O))),TEXT("and it is written as it came"));
 S47J::Set(O,TEXT("area"),TEXT("moon"));
 FS47TrailCamera Odd(nullptr);Odd.Begin(S47J::Read(S47J::Write(O)));Check(!Odd.Out(),TEXT("a record with no place it can stand in is none out"));
 // Its limits: the roll, the cells, knocked over
 Check(Watching(90000+3600,90000,0,false)&&!Watching(90000+3600,90000,Roll,false)&&!Watching(90000+3600,90000,1,true)&&!Watching(90000+BatteryNights*86400.+1,90000,1,false)&&!Watching(89000,90000,0,false),
  TEXT("it takes frames until the roll of twelve is used, the cells are flat after three nights, or it is knocked over; never before it was set"));
 // What it fires on: only what passed, one thing not the whole roll
 TArray<FString> Shot;
 Check(!MayFire(Shot,FString(),2,100000,-1e9),TEXT("nothing passing is no frame"));
 Check(MayFire(Shot,TEXT("coyote"),2,100000,-1e9)&&!MayFire(Shot,TEXT("coyote"),2,100000,100000-Gap+1),TEXT("a frame, then none until the flash has charged"));
 Shot.Add(FiredKey(TEXT("coyote"),2));
 Check(!MayFire(Shot,TEXT("coyote"),2,101000,100000)&&MayFire(Shot,TEXT("coyote"),3,190000,100000),TEXT("one coyote frame a night"));
 Shot.Add(FiredKey(TEXT("body:glimpse1"),2));Shot.Add(FiredKey(TEXT("body:glimpse1"),2));
 Check(MayFire(Shot,TEXT("body:glimpse1"),2,101000,100000),TEXT("a body that stays in front of it is taken again"));
 Shot.Add(FiredKey(TEXT("body:glimpse1"),2));
 Check(!MayFire(Shot,TEXT("body:glimpse1"),2,102000,100000)&&MayFire(Shot,TEXT("body:glimpse2"),2,102000,100000),TEXT("three frames of one body a night, and another body is its own"));
 int32 Knocks=0;for(int32 N=1;N<=60;++N)Knocks+=KnockRoll(47,N,N*86400.+72000)?1:0;
 Check(Knocks>=8&&Knocks<=35,TEXT("it is knocked over now and then by what comes close, not every time"));
 // The words: where, how many, what to do; never what it was
 bool bWords=true;
 for(int32 K=0;K<4;++K){const FString T=CollectText(TEXT("the mine"),K==0?0:5,K==2,93600.+7*60,K==3);bWords&=T.Contains(TEXT("the mine"))&&!T.ToLower().Contains(TEXT("alien"));if(K!=0)bWords&=T.Contains(TEXT("develop"))&&T.Contains(TEXT("5 of 12"));if(K==2)bWords&=T.Contains(TEXT("02:07"))&&T.Contains(TEXT("on its side"));if(K==3)bWords&=T.Contains(TEXT("flat"));}
 Check(bWords,TEXT("the roll's page says where, how many frames, how to develop them, knocked over or flat, and not what it was"));
 // PHOTO-SNEAK-20261130 (6): Dale's word the morning after one of them set it off
 {
  const double Frame=2*86400.+2*3600.+20*60.; // 02:20 on the second night
  const FString W=DaleWord(TEXT("the windmill"),Frame),Low=W.ToLower();int32 Dash=INDEX_NONE;
  Check(TrailWord(),TEXT("PHOTO-SNEAK: s47.photo.TrailWord is 1 as shipped (Tom 30 Nov)"));
  Check(W.Contains(TEXT("out at the windmill"))&&W.Contains(TEXT("02:00"))&&W.Contains(TEXT("roll"))&&W.EndsWith(TEXT("Dale out."))&&!Low.Contains(TEXT("alien"))&&!Low.Contains(TEXT("ufo"))&&!W.FindChar(TCHAR(0x2014),Dash)&&!W.Contains(TEXT("--"))
   &&DaleWord(FString(),Frame).Contains(TEXT("out there")),TEXT("PHOTO-SNEAK (6): Dale's word names the camera's place and the hour, plainly, and not what it was"));
  Check(!WordDue(Frame+600,Frame)&&WordDue(2*86400.+6*3600.+60,Frame)&&WordDue(2*86400.+10*3600.,Frame)&&!WordDue(2*86400.+19*3600.+60,Frame)
   &&WordDue(3*86400.+7*3600.,Frame)&&!WordDue(Frame+WordLapse+1,Frame)&&!WordDue(Frame-10,Frame)&&!WordDue(2*86400.+8*3600.,-1),
   TEXT("PHOTO-SNEAK (6): it is said the next morning, from six to dusk, and let go after a day and a half"));
  Check(NoteWord(true,0,2,true)&&!NoteWord(true,2,2,true)&&NoteWord(true,2,3,true)&&!NoteWord(false,0,2,true)&&!NoteWord(true,0,2,false),
   TEXT("PHOTO-SNEAK (6): once a night, only for a body (not a coyote or a light); TrailWord 0 never"));
  FS47TrailCamera Worded(nullptr);Worded.Begin(nullptr);Worded.WordClock=Frame;Worded.WordNight=2;Worded.WordPlace=TEXT("the windmill");
  FS47TrailCamera Back(nullptr);Back.Begin(S47J::Read(S47J::Write(Worded.Save())));
  Check(!Back.Out()&&FMath::IsNearlyEqual(Back.WordClock,Frame)&&Back.WordNight==2&&Back.WordPlace==TEXT("the windmill"),TEXT("PHOTO-SNEAK (6): a word still due survives a Continue, with the camera taken down or not"));
 }
 // Its frames in the album: in the camera until collected, then exposed film like any; never developed by being collected
 {
  FS47Album A{FS47AlbumDeps()};
  FS47AlbumShot In;In.Id=TEXT("trail1@93000");In.Url=TEXT("data:image/jpeg;base64,AA");In.LabStage=0;In.bInTrail=true;In.Text=TEXT("Trail camera, the mine.");
  FS47AlbumShot Own;Own.Id=TEXT("free2@93500");Own.Url=TEXT("data:image/jpeg;base64,AA");Own.LabStage=0;
  A.Data.Shots={In,Own};
  const FS47AlbumShot* P=A.PendingLabPhoto();
  Check(P&&P->Id==Own.Id&&A.TownLabReadyToSend()==1&&!A.AdvanceLabPhoto(In.Id,0)&&A.View(100000).Shots.Num()==1,TEXT("a frame still in the camera is not at the wet bench, not for the town lab and not in the notebook"));
  FS47Album B{FS47AlbumDeps()};B.Restore(S47J::Read(S47J::Write(A.SaveData())));
  Check(B.InTrail()==1&&B.Shots()[0].bInTrail&&!B.Shots()[1].bInTrail,TEXT("still in the camera after a Continue"));
  auto Old=A.SaveData();S47J::Arr(Old,TEXT("shots"))[0]->AsObject()->RemoveField(TEXT("trailCam"));
  FS47Album C{FS47AlbumDeps()};C.Restore(Old);Check(C.InTrail()==0,TEXT("an older save's frames are not in any camera"));
  Check(B.TakeFromTrail({In.Id})==1&&B.TakeFromTrail({In.Id})==0&&B.InTrail()==0&&B.Shots()[0].LabStage==0&&!B.Shots()[0].IsDeveloped()&&B.TownLabReadyToSend()==2,
   TEXT("collected once, its frames are exposed film to develop (OPS pays only a developed print), and nothing comes out twice"));
 }
 // TRAIL-BEHIND-20261205 (N-21): the frame of the player, once in a game, and the camera knocked over the night after
 {
  const double D15=14*86400.+8*3600.; // night 15 begins (08:00 of its day)
  const double At2230=14*86400.+22.5*3600.,At0300=15*86400.+3*3600.,At2130=14*86400.+21.5*3600.;
  Check(TrailBehind(),TEXT("TRAIL-BEHIND (N-21): s47.photo.TrailBehind is 1 as shipped"));
  Check(FS47FreeformSession::NightOf(At2230)==15&&FS47FreeformSession::NightOf(At0300)==15&&D15>0,TEXT("TRAIL-BEHIND (N-21) part 1: 22:30 and 03:00 after it are both night 15"));
  Check(BehindMay(true,false,15,At2230,-1e9,false)&&BehindMay(true,false,15,At0300,-1e9,false)&&BehindMay(true,false,22,22*86400.+23*3600.,-1e9,false),
   TEXT("TRAIL-BEHIND (N-21) part 2: from night 15, 22:00 to the night's end"));
  Check(!BehindMay(true,false,14,13*86400.+23*3600.,-1e9,false)&&!BehindMay(true,false,15,At2130,-1e9,false)&&!BehindMay(true,false,15,14*86400.+12*3600.,-1e9,false),
   TEXT("TRAIL-BEHIND (N-21) part 3: never before night 15, before 22:00 or by day"));
  Check(!BehindMay(true,true,15,At2230,-1e9,false)&&!BehindMay(false,false,15,At2230,-1e9,false),TEXT("TRAIL-BEHIND (N-21) part 4: once in a game; the rule off never"));
  Check(!BehindMay(true,false,15,At2230,At2230-30,false)&&!BehindMay(true,false,15,At2230,-1e9,true)&&BehindMay(true,false,15,At2230,At2230-61,false),
   TEXT("TRAIL-BEHIND (N-21) part 5: not when a body (or anything) fired the same minute, nor in the same look as another frame"));
  Check(BehindKnockDue(true,15,16,15*86400.+19.5*3600.,true,false,false)&&BehindKnockDue(true,15,16,16*86400.+2*3600.,true,false,false)
   &&!BehindKnockDue(true,15,15,15*86400.+2*3600.,true,false,false)&&!BehindKnockDue(true,15,16,15*86400.+12*3600.,true,false,false),
   TEXT("TRAIL-BEHIND (N-21) part 6: knocked over the night after, after dusk; not the same night, not by day"));
  Check(!BehindKnockDue(true,15,16,15*86400.+20*3600.,false,false,false)&&!BehindKnockDue(true,15,16,15*86400.+20*3600.,true,true,false)
   &&!BehindKnockDue(true,15,16,15*86400.+20*3600.,true,false,true)&&!BehindKnockDue(false,15,16,15*86400.+20*3600.,true,false,false)&&!BehindKnockDue(true,0,16,15*86400.+20*3600.,true,false,false),
   TEXT("TRAIL-BEHIND (N-21) part 7: only with that roll still in it, not already down, once, never with the rule off or without the frame"));
  const FVector Lens(0,.95,0),Feet(0,0,-5);
  const FVector B=BehindSpot(Lens,Feet,3,.7),B2=BehindSpot(FVector(10,1,10),FVector(13,0,14),2.5,-.7);
  const double Back=FVector2D::Distance(FVector2D(B.X,B.Z),FVector2D(Feet.X,Feet.Z));
  Check(B.Z<Feet.Z-2.9&&FMath::IsNearlyEqual(FMath::Abs(B.X),.7,1e-6)&&Back>2.5&&Back<3.5&&FMath::IsNearlyEqual(FVector2D::Distance(FVector2D(B2.X,B2.Z),FVector2D(13,14)),FMath::Sqrt(2.5*2.5+.49),1e-6)
   &&FVector2D::Distance(FVector2D(B2.X,B2.Z),FVector2D(10,10))>5,
   TEXT("TRAIL-BEHIND (N-21) part 8: the outline stands 2.5 to 3.5 m on past him from the lens, a little to one side"));
  // saved, and the counter one short of the roll
  FS47TrailCamera Was(nullptr);Was.Begin(nullptr);Was.bOut=true;Was.Area=TEXT("saro");Was.Title=TEXT("the mine");Was.SetClock=At2230-3600;
  Was.Taken={TEXT("trail2@300000"),TEXT("trail3@301250")};Was.BehindClock=At2230;Was.BehindNight=15;Was.BehindId=TEXT("trail3@301250");
  FS47TrailCamera Re(nullptr);Re.Begin(S47J::Read(S47J::Write(Was.Save())));
  Check(Re.Out()&&FMath::IsNearlyEqual(Re.BehindClock,At2230)&&Re.BehindNight==15&&Re.BehindId==Was.BehindId&&!Re.bBehindKnocked&&Re.Frames()==2&&Re.Counter()==1,
   TEXT("TRAIL-BEHIND (N-21) part 9: the frame of the player survives a Continue, and the counter shows one frame fewer than the roll"));
  Re.bBehindKnocked=true;Re.bOut=false;Re.Taken.Reset();
  FS47TrailCamera Re2(nullptr);Re2.Begin(S47J::Read(S47J::Write(Re.Save())));
  Check(!Re2.Out()&&Re2.BehindClock>=0&&Re2.bBehindKnocked&&Re2.Counter()==0,TEXT("TRAIL-BEHIND (N-21) part 10: once is once, with the camera taken down too"));
  const FString T0=CollectText(TEXT("the mine"),0,true,At2230+7200,false,1),T1=CollectText(TEXT("the mine"),0,false,-1,false);
  Check(T0.Contains(TEXT("0 of 12"))&&T0.Contains(TEXT("develop"))&&!T0.Contains(TEXT("Nothing came by"))&&T1.Contains(TEXT("Nothing came by"))&&!T0.ToLower().Contains(TEXT("silhouette")),
   TEXT("TRAIL-BEHIND (N-21) part 11: a roll whose counter reads 0 with the frame on it is still film to develop, and says nothing of it"));
 }
 return OK;
}
