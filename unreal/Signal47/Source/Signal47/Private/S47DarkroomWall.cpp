#include "S47DarkroomWall.h"
#include "S47Album.h"
#include "S47Audio.h"
#include "S47FieldCamera.h"
#include "S47Image.h"
#include "S47Inter.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Yard.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "CoreGlobals.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/GarbageCollection.h"

// PHOTO-WALL-20261124: prints stuck up anywhere on the darkroom's walls. See S47DarkroomWall.h.
namespace S47DarkroomWallLocal
{
 TAutoConsoleVariable<int32> CvPhotoWall(TEXT("s47.photo.Wall"),1,TEXT("PHOTO-WALL-20261124: 1 any developed print can be stuck up on the darkroom's walls where the player aims (from the wet bench's result or the album, T), tilted a little, overlapping freely; Use on one takes it down; up to 80, the oldest coming down past that; 0 no pinning and nothing shown (what was pinned stays in the save)."));
 const TCHAR* const WlId=TEXT("darkroom:wall");
 const TCHAR* const WlParent=TEXT("yard.occluders[2]"); // the lab group, as the darkroom switch
 const TCHAR* const WlCube=TEXT("/Engine/BasicShapes/Cube.Cube");
 const TCHAR* const WlBase=TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
 // The cinema posters' own plane (S47RoomDecor): 100 x 100 cm, face +Z, u along its x, v along its y.
 const TCHAR* const WlPlane=TEXT("/Game/Signal47/Art/CinemaPosters/SM_CinemaPosterPlane.SM_CinemaPosterPlane");
 // Off the wall's face: the first print a few millimetres out, each later one a little more, so overlaps never flicker.
 constexpr double WlOff=.004,WlLayer=.00035;
 uint32 WlHash(uint32 X){X^=X>>16;X*=0x7feb352dU;X^=X>>15;X*=0x846ca68bU;X^=X>>16;return X;}
}
using namespace S47DarkroomWallLocal;

FS47DarkroomWall::~FS47DarkroomWall(){Life.Reset();}
bool FS47DarkroomWall::On(){return CvPhotoWall.GetValueOnAnyThread()!=0;}

// ---------- the pure rules ----------

bool FS47DarkroomWall::WallOk(const FVector& P,const FVector& N,double FloorY,bool bDoor,bool bBench,FString& Why)
{
 Why.Empty();
 if(P.ContainsNaN()||N.ContainsNaN()||N.IsNearlyZero()){Why=TEXT("Nothing to stick it to there.");return false;}
 const FVector Nn=N.GetSafeNormal();
 if(FMath::Abs(Nn.Y)>.35){Why=TEXT("Not the floor or the ceiling. A wall of the darkroom.");return false;}
 if(bDoor){Why=TEXT("Not on the door. It has to open.");return false;}
 if(bBench){Why=TEXT("Not over the wet bench. The trays splash.");return false;}
 const double Up=P.Y-FloorY;
 const bool bInside=P.X>=WallMinX-.25&&P.X<=WallMaxX+.25&&P.Z>=WallMinZ-.25&&P.Z<=WallMaxZ+.25;
 const double ToWall=FMath::Min(FMath::Min(FMath::Abs(P.X-WallMinX),FMath::Abs(P.X-WallMaxX)),FMath::Min(FMath::Abs(P.Z-WallMinZ),FMath::Abs(P.Z-WallMaxZ)));
 if(!bInside||ToWall>NearWall){Why=TEXT("Only on the darkroom's walls.");return false;}
 if(Up<LowY||Up>HighY){Why=Up<LowY?TEXT("Too low. Higher on the wall."):TEXT("Too high to reach.");return false;}
 if(P.X<=WallMinX+NearWall&&P.Z>=DoorMinZ&&P.Z<=DoorMaxZ){Why=TEXT("Not on the door. It has to open.");return false;}
 return true;
}
void FS47DarkroomWall::AddPin(TArray<FPin>& Pins,const FPin& P)
{
 Pins.Add(P);
 while(Pins.Num()>Cap)Pins.RemoveAt(0);
}
double FS47DarkroomWall::TiltFor(int32 Seed)
{
 const double R=double(WlHash(uint32(Seed)*2654435761U+17U)&0xffff)/65535.; // 0..1
 return (R*2.-1.)*MaxTilt;
}
S47J::FObj FS47DarkroomWall::SavePins(const TArray<FPin>& Pins)
{
 if(!Pins.Num())return S47J::FObj();
 const S47J::FObj O=S47J::New();
 TArray<TSharedPtr<FJsonValue>> Arr;
 for(const FPin& P:Pins)
 {
  const S47J::FObj J=S47J::New();
  S47J::Set(J,TEXT("id"),P.Id);
  S47J::Set(J,TEXT("at"),TArray<double>{P.At.X,P.At.Y,P.At.Z});
  S47J::Set(J,TEXT("n"),TArray<double>{P.N.X,P.N.Y,P.N.Z});
  S47J::Set(J,TEXT("tilt"),P.Tilt);
  Arr.Add(MakeShared<FJsonValueObject>(J));
 }
 O->SetArrayField(TEXT("pins"),Arr);
 return O;
}
TArray<FS47DarkroomWall::FPin> FS47DarkroomWall::ReadPins(const S47J::FObj& Saved)
{
 TArray<FPin> Out;
 for(const TSharedPtr<FJsonValue>& V:S47J::Arr(Saved,TEXT("pins")))
 {
  const TSharedPtr<FJsonObject>* O=nullptr;
  if(!V.IsValid()||!V->TryGetObject(O)||!O)continue;
  FPin P;P.Id=S47J::Str(*O,TEXT("id")).Left(64);
  const TArray<double> A=S47J::Nums(*O,TEXT("at")),Nv=S47J::Nums(*O,TEXT("n"));
  if(P.Id.IsEmpty()||A.Num()!=3||Nv.Num()!=3)continue;
  P.At=FVector(A[0],A[1],A[2]);P.N=FVector(Nv[0],Nv[1],Nv[2]).GetSafeNormal();
  P.Tilt=FMath::Clamp(S47J::Num(*O,TEXT("tilt")),-MaxTilt,MaxTilt);
  if(P.At.ContainsNaN()||P.N.IsNearlyZero()||P.At.Size()>1e5||!FMath::IsFinite(P.Tilt))continue;
  AddPin(Out,P);
 }
 return Out;
}

// ---------- the session ----------

void FS47DarkroomWall::Begin(const S47J::FObj& Saved)
{
 bActive=true;Wall=ReadPins(Saved);Held.Empty();Serial=Wall.Num();bDirty=true;bToldWhere=false;
 if(!bKeys&&M)
 {
  bKeys=true;
  const TWeakPtr<uint8> Guard=Life;
  // First in the list, so a held print takes the click before anything else that would; nothing is taken when nothing is held.
  auto Use=[this,Guard]{return Guard.IsValid()&&Click();};
  M->Keys.Insert(US47Main::FKeyHandler{FKey(),Use,false,FName(TEXT("use"))},0);
  M->Keys.Insert(US47Main::FKeyHandler{EKeys::LeftMouseButton,Use,false,NAME_None},0);
  M->Keys.Insert(US47Main::FKeyHandler{FKey(),[this,Guard]{if(!Guard.IsValid()||!Holding())return false;Cancel(true);return true;},false,FName(TEXT("pause"))},0);
 }
}
S47J::FObj FS47DarkroomWall::Save() const{return SavePins(Wall);}
void FS47DarkroomWall::Stop()
{
 bActive=false;Held.Empty();
 if(IsEngineExitRequested()||IsGarbageCollecting()||!IsValid(M))return;
 for(FSlot& S:Slots)Put(S,FPin(),0,false,false);
 Put(Ghost,FPin(),0,false,false);
}
bool FS47DarkroomWall::CanPin(const FString& ShotId) const
{
 if(!On()||!M||!M->IsFreeform()||!M->Night||!M->Night->Album||ShotId.IsEmpty())return false;
 const FS47AlbumShot* S=M->Night->Album->Shots().FindByPredicate([&ShotId](const FS47AlbumShot& X){return X.Id==ShotId;});
 return S&&S->IsDeveloped()&&!S->bUnavailable&&!S->Url.IsEmpty();
}
bool FS47DarkroomWall::Hold(const FString& ShotId)
{
 if(!CanPin(ShotId))return false;
 Held=ShotId;bToldWhere=false;
 if(M->UI)M->UI->Toast(InLab()?TEXT("Aim at a wall of the darkroom and click to stick the print there. Esc keeps it in the album.")
  :TEXT("The print goes up on the darkroom's walls. Take it in there, aim at a wall and click. Esc keeps it in the album."),4.5f);
 return true;
}
void FS47DarkroomWall::Cancel(bool bSay)
{
 if(!Holding())return;
 Held.Empty();Put(Ghost,FPin(),0,false,false);
 if(bSay&&M&&M->UI)M->UI->Toast(TEXT("The print stays in the album."),2.5f);
}
bool FS47DarkroomWall::Shown() const
{
 if(!bActive||!On()||!M||!M->IsFreeform()||!M->Web||!M->Web->IsLoaded()||!M->World||M->World->Area!=TEXT("saro"))return false;
 const FS47Obj Parent=M->Web->Obj(WlParent);
 return Parent&&Parent.Shown();
}
bool FS47DarkroomWall::InLab() const
{
 if(!Shown()||!M->Player||M->World->bDriving)return false;
 const FVector P=M->Player->Pos;
 const FS47Area Zone=M->Web->Rect(TEXT("yard.zone.lab"));
 return Zone.bValid?Zone.Contains(P):(P.X>WallMinX&&P.X<WallMaxX&&P.Z>WallMinZ&&P.Z<WallMaxZ);
}
bool FS47DarkroomWall::Click()
{
 if(!Holding()||!On())return false;
 if(M->FieldCamera&&M->FieldCamera->bRaised)return false; // the shutter's
 if(M->bPausedByMenu||M->ModalOpen())return false;
 if(!InLab())
 {
  if(!bToldWhere&&M->UI){bToldWhere=true;M->UI->Toast(TEXT("The print goes up on the darkroom's walls. Esc keeps it in the album."),3.f);}
  return false; // the click is the world's as usual; the print stays in hand
 }
 Place();return true; // in the darkroom the click is the wall's while a print is held, wherever it lands
}
bool FS47DarkroomWall::Aim(FVector& OutAt,FVector& OutN,FString& Why) const
{
 Why=TEXT("Only on the darkroom's walls.");
 if(!M||!M->Player||!M->Web||!M->Web->GetWorld())return false;
 const FVector Eye=M->Player->EyeUE(),Dir=M->Player->ForwardUE().GetSafeNormal();
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47DarkroomWall),true);
 Q.AddIgnoredActor(M->Player);
 for(const FSlot& S:Slots){if(S.Proxy.IsValid())Q.AddIgnoredComponent(S.Proxy.Get());if(S.Pic.IsValid())Q.AddIgnoredComponent(S.Pic.Get());}
 if(Ghost.Pic.IsValid())Q.AddIgnoredComponent(Ghost.Pic.Get());
 FHitResult Hit;
 if(!M->Web->GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Dir*Reach*100.,ECC_Visibility,Q)){Why=TEXT("Closer to the wall.");return false;}
 const FVector P=S47Three::ToThree(Hit.ImpactPoint),N=S47Three::ToThree(Hit.ImpactNormal).GetSafeNormal();
 const FString Usable=M->Web->UsableAt(Hit.GetComponent());
 const bool bDoor=Usable==TEXT("labDoor");
 bool bBench=Usable==TEXT("wetBench");
 if(!bBench&&M->Yard)if(const FS47Obj B=M->Yard->Obj(TEXT("wetBench")))
 {
  const FVector At=B.WorldPosition();
  bBench=FVector::Dist2D(FVector(P.X,P.Z,0),FVector(At.X,At.Z,0))<1.15&&P.Y-M->Player->FloorY<1.45;
 }
 // the print faces the room: the normal as the wall's, turned toward the eye if the trace met a back face
 FVector Face=FVector(N.X,0,N.Z);
 const FVector EyeT=S47Three::ToThree(Eye);
 if(FVector::DotProduct(Face,EyeT-P)<0)Face=-Face;
 if(!WallOk(P,FVector(Face.X,N.Y,Face.Z),M->Player->FloorY,bDoor,bBench,Why))return false;
 OutAt=P;OutN=Face.GetSafeNormal();
 return !OutN.IsNearlyZero();
}
bool FS47DarkroomWall::Place()
{
 FVector At,N;FString Why;
 if(!Aim(At,N,Why)){if(M->UI)M->UI->Toast(Why,2.6f);return false;}
 FPin P;P.Id=Held;P.At=At;P.N=N;P.Tilt=TiltFor(Serial++ +int32(WlHash(GetTypeHash(Held))&1023));
 const bool bFull=Wall.Num()>=Cap;
 AddPin(Wall,P);Held.Empty();bDirty=true;
 Put(Ghost,FPin(),0,false,false);
 if(M->Audio){FS47Sound S;S.At=At;S.Gain=.35f;S.Rate=1.25f;M->Audio->Sfx(TEXT("paper1"),S);FS47Sound T;T.At=At;T.Gain=.25f;T.Rate=1.6f;T.When=.12f;M->Audio->Sfx(TEXT("metalTap"),T);}
 if(M->UI)M->UI->Toast(bFull?TEXT("Up on the wall. The oldest one there came down to make room; it is still in the album."):TEXT("Up on the wall."),2.4f);
 M->RequestAutosave();
 return true;
}
int32 FS47DarkroomWall::PinAimed() const
{
 if(!M||!M->Player||!M->Web||!M->Web->GetWorld())return INDEX_NONE;
 const FVector Eye=M->Player->EyeUE(),Dir=M->Player->ForwardUE().GetSafeNormal();
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47DarkroomWallPick),true);Q.AddIgnoredActor(M->Player);
 TArray<FHitResult> Hits;
 M->Web->GetWorld()->LineTraceMultiByChannel(Hits,Eye,Eye+Dir*Reach*100.,ECC_GameTraceChannel1,Q);
 // the nearest pinned print on the line; of overlapping ones the one on top (the later)
 int32 Best=INDEX_NONE;double BestD=1e30;
 for(const FHitResult& H:Hits)for(int32 I=0;I<Slots.Num()&&I<Wall.Num();++I)
  if(Slots[I].Proxy.Get()==H.GetComponent()&&(H.Distance<BestD-.5||(FMath::Abs(H.Distance-BestD)<=.5&&I>Best))){Best=I;BestD=H.Distance;}
 return Best;
}
void FS47DarkroomWall::TakeDown()
{
 const int32 I=PinAimed();
 if(!Wall.IsValidIndex(I))return;
 const FVector At=Wall[I].At;
 Wall.RemoveAt(I);bDirty=true;
 if(M->Audio){FS47Sound S;S.At=At;S.Gain=.35f;S.Rate=.9f;M->Audio->Sfx(TEXT("paper0"),S);}
 if(M->UI)M->UI->Toast(TEXT("Taken down. It is still in the album."),2.4f);
 M->RequestAutosave();
}
bool FS47DarkroomWall::MakeSlot(FSlot& S,bool bProxy,const FString& Name)
{
 const FS47Obj Parent=M->Web->Obj(WlParent);
 const FS47WebNode* Node=Parent?M->Web->Node(Parent.I):nullptr;
 if(!Node||!Node->Comp.IsValid())return false;
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,WlCube);
 UStaticMesh* Plane=LoadObject<UStaticMesh>(nullptr,WlPlane,nullptr,LOAD_NoWarn|LOAD_Quiet);
 UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,WlBase);
 if(!Cube||!Base)return false;
 auto Make=[&](const FString& N,UStaticMesh* Mesh)
 {
  auto* C=NewObject<UStaticMeshComponent>(M->Web,MakeUniqueObjectName(M->Web,UStaticMeshComponent::StaticClass(),FName(*N)));
  C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Node->Comp.Get());C->SetStaticMesh(Mesh);C->SetCastShadow(false);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetVisibility(false);C->RegisterComponent();
  return C;
 };
 UStaticMeshComponent* Pic=Make(Name,Plane?Plane:Cube);
 auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web);
 Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::White);Mat->SetScalarParameterValue(TEXT("Roughness"),.55f);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);
 Pic->SetMaterial(0,Mat);
 S.Pic=Pic;S.Mat=Mat;S.Shown.Empty();
 if(bProxy)
 {
  // A thin box over the print for the use ray (the plane has no collision of its own); never drawn.
  UStaticMeshComponent* Box=Make(Name+TEXT("Pick"),Cube);
  Box->SetCollisionResponseToAllChannels(ECR_Ignore);Box->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
  const FS47Obj O=M->Web->ObjAt(M->Web->AdoptNode(Box,Parent.I,Name+TEXT(":pick")));
  M->Web->MarkUsable(O.I,WlId);
  S.Proxy=Box;
 }
 return true;
}
UTexture2D* FS47DarkroomWall::TextureOf(const FString& ShotId)
{
 if(const TWeakObjectPtr<UTexture2D>* T=Tex.Find(ShotId);T&&T->IsValid())return T->Get();
 if(!M||!M->Night||!M->Night->Album)return nullptr;
 const FS47AlbumShot* S=M->Night->Album->Shots().FindByPredicate([&ShotId](const FS47AlbumShot& X){return X.Id==ShotId;});
 UTexture2D* Made=S&&S->IsDeveloped()&&!S->bUnavailable&&!S->Url.IsEmpty()?S47Image::FromDataUrl(S->Url):nullptr;
 if(Made)Tex.Add(ShotId,Made);
 return Made;
}
void FS47DarkroomWall::Put(FSlot& S,const FPin& P,int32 Layer,bool bShow,bool bCollide)
{
 UStaticMeshComponent* Pic=S.Pic.Get();UStaticMeshComponent* Box=S.Proxy.Get();
 if(!bShow)
 {
  if(Pic){Pic->SetVisibility(false);Pic->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
  if(Box)Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  return;
 }
 if(!Pic)return;
 if(S.Shown!=P.Id)
 {
  UTexture2D* T=TextureOf(P.Id);
  if(UMaterialInstanceDynamic* Mat=S.Mat.Get())
  {
   // as the room's frames show a print (S47RoomDecor): the map, and a little of its own light so a night print reads on a dim wall
   Mat->SetScalarParameterValue(TEXT("UseMap"),T?1.f:0.f);Mat->SetScalarParameterValue(TEXT("MapIsLinear"),0.f);
   Mat->SetVectorParameterValue(TEXT("MapU"),FLinearColor(1,0,0,0));Mat->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,1,0,0));
   Mat->SetScalarParameterValue(TEXT("UseEmissiveMap"),T?1.f:0.f);
   if(T){Mat->SetTextureParameterValue(TEXT("Map"),T);Mat->SetTextureParameterValue(TEXT("EmissiveMap"),T);Mat->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(.3f,.3f,.3f));Mat->SetVectorParameterValue(TEXT("EmU"),FLinearColor(1,0,0,0));Mat->SetVectorParameterValue(TEXT("EmV"),FLinearColor(0,1,0,0));}
   else Mat->SetVectorParameterValue(TEXT("Emissive"),FLinearColor::Black);
  }
  S.Shown=P.Id;
 }
 const FVector NU=S47Three::DirToUE(P.N).GetSafeNormal();
 const FQuat Tilt(NU,FMath::DegreesToRadians(P.Tilt));
 const FVector Down=Tilt.RotateVector(FVector(0,0,-1)),Right=FVector::CrossProduct(Down,NU);
 const FVector At=S47Three::ToUE(P.At+P.N*(WlOff+WlLayer*Layer));
 const bool bPlane=Pic->GetStaticMesh()&&Pic->GetStaticMesh()->GetName()==TEXT("SM_CinemaPosterPlane");
 if(bPlane){Pic->SetWorldLocationAndRotation(At,FRotationMatrix::MakeFromXY(Right,Down).ToQuat());Pic->SetWorldScale3D(FVector(PrintW,PrintH,1));}
 else{Pic->SetWorldLocationAndRotation(At,FRotationMatrix::MakeFromXZ(NU,-Down).ToQuat());Pic->SetWorldScale3D(FVector(.004,PrintW,PrintH));}
 Pic->SetVisibility(true);
 if(Box)
 {
  Box->SetWorldLocationAndRotation(At,FRotationMatrix::MakeFromXZ(NU,-Down).ToQuat());Box->SetWorldScale3D(FVector(.02,PrintW,PrintH));
  Box->SetCollisionEnabled(bCollide?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
 }
}
void FS47DarkroomWall::Refresh()
{
 bDirty=false;
 const bool bShow=Shown();
 // a print thrown away from the album comes down with it
 if(M&&M->Night&&M->Night->Album)
 {
  const int32 Was=Wall.Num();
  Wall.RemoveAll([this](const FPin& P){return !M->Night->Album->Shots().ContainsByPredicate([&P](const FS47AlbumShot& S){return S.Id==P.Id&&!S.bUnavailable&&S.IsDeveloped();});});
  if(Wall.Num()!=Was)M->RequestAutosave();
 }
 if(bShow)while(Slots.Num()<Wall.Num())
 {
  FSlot S;if(!MakeSlot(S,true,FString::Printf(TEXT("DarkroomWallPrint%d"),Slots.Num())))break;
  Slots.Add(S);
 }
 for(int32 I=0;I<Slots.Num();++I)Put(Slots[I],Wall.IsValidIndex(I)?Wall[I]:FPin(),I,bShow&&Wall.IsValidIndex(I),true);
}
void FS47DarkroomWall::Step(double /*Dt*/)
{
 if(!bActive||!M)return;
 if(!bItem&&M->Inter)
 {
  bItem=true;
  const TWeakPtr<uint8> Guard=Life;
  FS47Interactable It;It.Id=WlId;It.Range=Reach;
  It.Label=[this,Guard]{return Guard.IsValid()&&On()&&!Holding()&&InLab()?FString(TEXT("Print on the wall / take it down")):FString();};
  It.Use=[this,Guard]{if(Guard.IsValid()&&On()&&!Holding()&&InLab())TakeDown();};
  It.Examine=[this,Guard]{return Guard.IsValid()&&On()?FString(TEXT("One of your prints, stuck up on the darkroom wall.")):FString();};
  M->Inter->Add(It);
 }
 const bool bShow=Shown();
 if(bShow!=bWasShown){bWasShown=bShow;bDirty=true;}
 if(bDirty)Refresh();
 if(!On()&&Holding())Held.Empty();
 // the held print: a faint copy where it would go
 if(Holding()&&bShow&&InLab()&&!(M->FieldCamera&&M->FieldCamera->bRaised)&&!M->ModalOpen())
 {
  if(!Ghost.Pic.IsValid())MakeSlot(Ghost,false,TEXT("DarkroomWallHeld"));
  FVector At,N;FString Why;
  if(Ghost.Pic.IsValid()&&Aim(At,N,Why)){FPin P;P.Id=Held;P.At=At;P.N=N;P.Tilt=0;Put(Ghost,P,Wall.Num()+2,true,false);}
  else Put(Ghost,FPin(),0,false,false);
 }
 else if(Ghost.Pic.IsValid()&&Ghost.Pic->IsVisible())Put(Ghost,FPin(),0,false,false);
}

// ---------- tests ----------

bool FS47DarkroomWall::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;auto Check=[&](bool Good,const TCHAR* Message){OK&=Good;Lines.Add(FString(Good?TEXT("PASS "):TEXT("FAIL "))+TEXT("darkroom wall: ")+Message);};
 FString Why;
 const FVector South(16.,1.6,WallMinZ+.02),SouthN(0,0,1),East(WallMaxX-.03,1.4,-3.),EastN(-1,0,0),North(15.,1.5,WallMaxZ-.02),NorthN(0,0,-1);
 Check(On(),TEXT("s47.photo.Wall is 1 as shipped (Tom 24 Nov)"));
 Check(WallOk(South,SouthN,0,false,false,Why)&&WallOk(East,EastN,0,false,false,Why)&&WallOk(North,NorthN,0,false,false,Why),TEXT("a print goes up anywhere on the darkroom's walls"));
 Check(!WallOk(FVector(16,0,-3),FVector(0,1,0),0,false,false,Why)&&Why.Contains(TEXT("floor"))&&!WallOk(FVector(16,2.99,-3),FVector(0,-1,0),0,false,false,Why),TEXT("never on the floor or the ceiling"));
 Check(!WallOk(FVector(WallMinX+.02,1.5,-1.2),FVector(1,0,0),0,false,false,Why)&&Why.Contains(TEXT("door"))&&!WallOk(South,SouthN,0,true,false,Why),TEXT("never on the door, by where it is or by what was hit"));
 Check(!WallOk(South,SouthN,0,false,true,Why)&&Why.Contains(TEXT("bench")),TEXT("never over the wet bench"));
 Check(!WallOk(FVector(16,1.5,-3),FVector(1,0,0),0,false,false,Why)&&!WallOk(FVector(25,1.5,-3),FVector(-1,0,0),0,false,false,Why)&&!WallOk(FVector(16,.1,WallMinZ+.02),SouthN,0,false,false,Why),
  TEXT("not in the middle of the room, not outside it, not down at the skirting"));
 TArray<FPin> Pins;for(int32 I=0;I<Cap+5;++I){FPin P;P.Id=FString::Printf(TEXT("free%d@%d"),I+1,1000+I);P.At=South;P.N=SouthN;P.Tilt=TiltFor(I);AddPin(Pins,P);}
 Check(Pins.Num()==Cap&&Pins[0].Id==TEXT("free6@1005")&&Pins.Last().Id==FString::Printf(TEXT("free%d@%d"),Cap+5,1000+Cap+4),TEXT("at most 80 prints; past that the oldest comes down"));
 bool bTilt=true,bVaries=false;for(int32 I=0;I<200;++I){const double T=TiltFor(I);bTilt&=FMath::Abs(T)<=MaxTilt+1e-9;bVaries|=FMath::Abs(T-TiltFor(0))>1;}
 Check(bTilt&&bVaries&&TiltFor(7)==TiltFor(7),TEXT("each print a slight tilt of its own, never more than 9 degrees, the same every time it is asked"));
 TArray<FPin> Two;{FPin P;P.Id=TEXT("free3@900");P.At=East;P.N=EastN;P.Tilt=-4.5;AddPin(Two,P);P.Id=TEXT("enl1@900");P.At=South;P.N=SouthN;P.Tilt=6;AddPin(Two,P);}
 const TArray<FPin> Back=ReadPins(S47J::Read(S47J::Write(SavePins(Two))));
 Check(Back.Num()==2&&Back[0].Id==TEXT("free3@900")&&Back[0].At.Equals(East,1e-6)&&Back[0].N.Equals(EastN,1e-6)&&FMath::IsNearlyEqual(Back[0].Tilt,-4.5)&&Back[1].Id==TEXT("enl1@900")&&FMath::IsNearlyEqual(Back[1].Tilt,6.),
  TEXT("the wall survives JSON Continue: which print, where, its wall and its tilt"));
 Check(!SavePins(TArray<FPin>()).IsValid()&&ReadPins(S47J::FObj()).Num()==0&&ReadPins(S47J::Read(TEXT("{\"pins\":[{\"id\":\"x\",\"at\":[1,2]},{\"at\":[1,2,3],\"n\":[1,0,0]}]}"))).Num()==0,
  TEXT("an empty wall writes nothing; an older save has none; a broken entry is dropped"));
 FS47DarkroomWall W(nullptr);W.Begin(S47J::FObj());
 Check(!W.CanPin(TEXT("free1@1"))&&!W.Hold(TEXT("free1@1"))&&!W.Holding()&&!W.Save().IsValid(),TEXT("without a game nothing can be pinned"));
 W.Stop();
 return OK;
}
