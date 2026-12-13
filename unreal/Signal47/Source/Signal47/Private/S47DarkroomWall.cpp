#include "S47DarkroomWall.h"
#include "S47Album.h"
#include "S47Audio.h"
#include "S47Darkroom.h"
#include "S47Docs.h"
#include "S47Kit.h"
#include "S47Keys.h"
#include "S47Freeform.h"
#include "S47EastWing.h"
#include "S47Handling.h"
#include "S47Office.h"
#include "S47PhotoLoop.h"
#include "S47PhotoGaze.h"
#include "S47RoomDecor.h"
#include "S47SaroSave.h"
#include "S47TakenPrint.h"
#include "S47FieldCamera.h"
#include "S47Gamepad.h"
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
#include "Components/TextRenderComponent.h"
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
 TAutoConsoleVariable<int32> CvPinAnywhere(TEXT("s47.saro.PinAnywhere"),1,TEXT("SARO-WALLS-20261127 (Tom 27 Nov): 1 a print (or, with s47.saro.WallFinds, a poster had) pins on any wall inside the SARO building, not just the darkroom: upright, never a door, glass, a frame or anything Use finds; a click elsewhere goes to the world as usual; one cap (80) for all of SARO; Use on one: look, take it down or move it. 0 the darkroom only, as before (pins elsewhere stay in the save, hidden)."));
 const TCHAR* const WlId=TEXT("darkroom:wall");
 const TCHAR* const WlParent=TEXT("yard.occluders[2]"); // the lab group, as the darkroom switch
 // SARO-WALLS-20261127: the other rooms' groups (S47RoomDecor's frames hang under the same), so a pin shows and hides with its room
 const TCHAR* const WlRoomGroup=TEXT("room.group");
 const TCHAR* const WlAnnexGroup=TEXT("annex.group");
 const TCHAR* const WlWingGroup=TEXT("ext.group");
 // how far a wall's own face may lie outside its room's box and still be that room's (walls stand on the boxes' edges)
 constexpr double WlRoomMargin=.3;
 const TCHAR* const WlCube=TEXT("/Engine/BasicShapes/Cube.Cube");
 const TCHAR* const WlBase=TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
 // The cinema posters' own plane (S47RoomDecor): 100 x 100 cm, face +Z, u along its x, v along its y.
 const TCHAR* const WlPlane=TEXT("/Game/Signal47/Art/CinemaPosters/SM_CinemaPosterPlane.SM_CinemaPosterPlane");
 // Off the wall's face: the first print a few millimetres out, each later one a little more, so overlaps never flicker.
 constexpr double WlOff=.004,WlLayer=.00035;
 // PHOTO-WALL-FIX-20261124: the back of a print (no pixels to show): photographic paper's white, a little warm
 const FLinearColor WlPaper(.86,.83,.76);
 // PRINT-TAKEN-20261205: where a print hung, the paint the light never reached: paler than the wall round it, a little larger than the
 // print; and the pin left in it (a brass drawing pin)
 // (REVIEW-20261205: the wall's own paint, PatchLighter lighter, read where it hung; this guess for an off-white wall when it cannot be)
 const FLinearColor WlPaintGuess(.72,.7,.64),WlPinBrass(.42,.33,.15);
 constexpr double WlPatchGrow=.012,WlPinSize=.011;
 uint32 WlHash(uint32 X){X^=X>>16;X*=0x7feb352dU;X^=X>>15;X*=0x846ca68bU;X^=X>>16;return X;}
}
using namespace S47DarkroomWallLocal;

FS47DarkroomWall::~FS47DarkroomWall(){Life.Reset();}
bool FS47DarkroomWall::On(){return CvPhotoWall.GetValueOnAnyThread()!=0;}
bool FS47DarkroomWall::Anywhere(){return On()&&CvPinAnywhere.GetValueOnAnyThread()!=0;}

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
bool FS47DarkroomWall::IsPoster(const FString& Id){return Id.StartsWith(FS47RoomDecor::PosterTag);}
FVector2D FS47DarkroomWall::SizeFor(bool bPoster,double Aspect)
{
 if(!bPoster)return FVector2D(PrintW,PrintH);
 const double A=FMath::IsFinite(Aspect)&&Aspect>.2&&Aspect<5.?Aspect:2./3.; // (no picture yet: a one-sheet's 2:3)
 double W=PosterH*A,H=PosterH;
 if(W>PosterMaxW){W=PosterMaxW;H=W/A;}
 return FVector2D(W,H);
}
bool FS47DarkroomWall::SaroWallOk(const FVector& P,const FVector& N,double FloorY,bool bDoor,bool bBlocked,bool bInside,double HalfH,FString& Why)
{
 Why.Empty();
 if(P.ContainsNaN()||N.ContainsNaN()||N.IsNearlyZero()){Why=TEXT("Nothing to pin it to there.");return false;}
 if(FMath::Abs(N.GetSafeNormal().Y)>.35){Why=TEXT("Not the floor or the ceiling. A wall.");return false;}
 if(bDoor){Why=TEXT("Not on the door. It has to open.");return false;}
 if(bBlocked){Why=TEXT("Not there. That has to stay clear.");return false;}
 if(!bInside){Why=TEXT("Only on the walls inside SARO.");return false;}
 const double Up=P.Y-FloorY,H=FMath::Max(0.,HalfH);
 const double Lo=FMath::Max(LowY,ReachLowY+H),Hi=FMath::Min(HighY,ReachHighY-H);
 if(Up<Lo){Why=TEXT("Too low. Higher on the wall.");return false;}
 if(Up>Hi){Why=TEXT("Too high to reach.");return false;}
 return true;
}
FString FS47DarkroomWall::PixelsWhy(const TArray<FS47AlbumShot>& Shots,const FString& Id)
{
 const FS47AlbumShot* S=Id.IsEmpty()?nullptr:Shots.FindByPredicate([&Id](const FS47AlbumShot& X){return X.Id==Id;});
 if(!S)return TEXT("not in the album");
 if(!S->IsDeveloped())return FString::Printf(TEXT("not developed (lab stage %d)"),S->LabStage);
 if(S->bUnavailable)return TEXT("the original is unavailable (a stand-in image)");
 if(S->Url.IsEmpty())return TEXT("no image on the print");
 if(!S->Url.StartsWith(TEXT("data:image/"))||!S->Url.Contains(TEXT(",")))return FString::Printf(TEXT("the image is not a data URL (%s)"),*S->Url.Left(24));
 return FString();
}
FString FS47DarkroomWall::BackWord(const TArray<FS47AlbumShot>& Shots,const FString& Id)
{
 const FS47AlbumShot* S=Id.IsEmpty()?nullptr:Shots.FindByPredicate([&Id](const FS47AlbumShot& X){return X.Id==Id;});
 return S&&S->IsDeveloped()?S47PhotoLoop::GradeWord(S->Grade):FString();
}
bool FS47DarkroomWall::Gone(const TArray<FS47AlbumShot>& Shots,const FString& Id,bool bSeen)
{
 if(Shots.ContainsByPredicate([&Id](const FS47AlbumShot& X){return X.Id==Id;}))return false;
 return Shots.Num()>0||bSeen;
}
FLinearColor FS47DarkroomWall::GlowFor(bool bPhoto,bool bSafelight)
{
 // (a photograph: its own picture as light, as the room's frames show theirs (S47RoomDecor .45); the safelight's red only, so it
 //  reads red as the room does; the plain back a faint glow only, so it is not black in the red)
 if(bPhoto)return bSafelight?FLinearColor(.55f,.09f,.06f):FLinearColor(.3f,.3f,.3f);
 return bSafelight?FLinearColor(.12f,.02f,.014f):FLinearColor(.05f,.05f,.05f);
}

bool FS47DarkroomWall::ClearOfControls(const FVector& P,const TArray<FVector>& Controls,FString& Why)
{
 for(const FVector& C:Controls)if(FVector::Dist(P,C)<ControlMargin){Why=TEXT("Not there. The switch has to stay in reach.");return false;}
 return true;
}
FString FS47DarkroomWall::LookLine(const FS47AlbumShot& S)
{
 FString L=S.Place.IsEmpty()?FString(TEXT("SARO")):S.Place;
 if(FMath::IsFinite(S.Clock))L+=TEXT(", ")+S47Text::ClockText(S.Clock,false);
 if(S.Grade>=0&&S47PhotoLoop::Grade())if(const FString W=S47PhotoLoop::GradeWord(S.Grade);!W.IsEmpty())L+=TEXT(" / ")+W;
 L+=S47PhotoGaze::BackTail(S.GazeSeen); // PHOTO-GAZE-20261203: " / SEEN"
 L+=FS47Album::VeilTail(S.bVeiled); // N-90 FILM-FOG-20261205: " / FOGGED"
 return L;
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
  if(!P.Group.IsEmpty())S47J::Set(J,TEXT("g"),P.Group); // SARO-WALLS-FIX-20261127 (optional)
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
  {
   const FString G=S47J::Str(*O,TEXT("g"));
   if(G==WlParent||G==WlRoomGroup||G==WlAnnexGroup||G==WlWingGroup)P.Group=G; // a known room group only
  }
  if(P.At.ContainsNaN()||P.N.IsNearlyZero()||P.At.Size()>1e5||!FMath::IsFinite(P.Tilt))continue;
  AddPin(Out,P);
 }
 return Out;
}

// ---------- the session ----------

void FS47DarkroomWall::Begin(const S47J::FObj& Saved)
{
 bActive=true;Wall=ReadPins(Saved);Held.Empty();Serial=Wall.Num();bDirty=true;bToldWhere=false;
 Seen.Reset();ToldNoPixels.Reset();bRestoreTold=Wall.Num()==0;bAimOk=false;ShowBits=0;
 for(FSlot& S:Slots){S.Shown.Empty();S.Pin=-1;}Ghost.Shown.Empty();
 // PRINT-TAKEN-20261205 (optional keys: an older save has neither)
 Patches=ReadPins(S47J::Obj(Saved,TEXT("patches")));
 for(FSlot& S:PatchSlots)S.Pin=-1;
 if(!Taker)Taker=MakeShared<FS47TakenPrint>(M,this);
 Taker->Begin(S47J::Obj(Saved,TEXT("taken")));
 if(!bKeys&&M)
 {
  bKeys=true;
  const TWeakPtr<uint8> Guard=Life;
  // First in the list, so a held print takes the click before anything else that would; nothing is taken when nothing is held.
  auto Use=[this,Guard]{return Guard.IsValid()&&Click();};
  M->Keys.Insert(US47Main::FKeyHandler{FKey(),Use,false,FName(TEXT("use"))},0);
  M->Keys.Insert(US47Main::FKeyHandler{EKeys::LeftMouseButton,Use,false,NAME_None},0);
  M->Keys.Insert(US47Main::FKeyHandler{FKey(),[this,Guard]{if(!Guard.IsValid()||!Holding())return false;Cancel(true);return true;},false,FName(TEXT("pause"))},0);
  // PHOTO-WALL-FIX2-20261124: the print looked at closely: Use closes it (not in the frame the same press opened it), X takes it down
  M->Keys.Insert(US47Main::FKeyHandler{FKey(),[this,Guard]{if(!Guard.IsValid()||!bLooking||GFrameCounter==LookFrame||!M->UI)return false;M->UI->Close();return true;},true,FName(TEXT("use"))},0);
  M->Keys.Insert(US47Main::FKeyHandler{EKeys::X,[this,Guard]{if(!Guard.IsValid()||!bLooking||!M->UI)return false;const FString Id=LookId;M->UI->Close();TakeDown(Id);return true;},true,NAME_None},0);
 }
}
S47J::FObj FS47DarkroomWall::Save() const
{
 S47J::FObj O=SavePins(Wall);
 // PRINT-TAKEN-20261205: the pale squares and the taking, only when there are any (an untouched game saves as before)
 const S47J::FObj P=SavePins(Patches),T=Taker?Taker->Save():S47J::FObj();
 if((P.IsValid()||T.IsValid())&&!O.IsValid())O=S47J::New();
 if(P.IsValid())S47J::Set(O,TEXT("patches"),P);
 if(T.IsValid())S47J::Set(O,TEXT("taken"),T);
 return O;
}
bool FS47DarkroomWall::TakeOff(const FString& Id)
{
 const int32 I=Wall.IndexOfByPredicate([&Id](const FPin& P){return P.Id==Id;});
 if(!Wall.IsValidIndex(I)||IsPoster(Id))return false;
 FPin P=Wall[I];
 if(P.Group.IsEmpty()&&M)P.Group=GroupOf(P); // (the patch stays with the room it was in)
 Wall.RemoveAt(I);
 Patches.RemoveAll([&P](const FPin& X){return FVector::Dist(X.At,P.At)<.01;});
 AddPin(Patches,P);
 bDirty=true;
 return true;
}
FLinearColor FS47DarkroomWall::PatchTone(const FLinearColor& Paint,bool bRead)
{
 const FLinearColor B=bRead?Paint:WlPaintGuess;
 return FLinearColor(FMath::Min(1.f,B.R*PatchLighter),FMath::Min(1.f,B.G*PatchLighter),FMath::Min(1.f,B.B*PatchLighter),1.f);
}
bool FS47DarkroomWall::PinInLab(const FPin& P) const
{
 if(!P.Group.IsEmpty())return P.Group==WlParent;
 return P.At.X>=WallMinX-WlRoomMargin&&P.At.X<=WallMaxX+WlRoomMargin&&P.At.Z>=WallMinZ-WlRoomMargin&&P.At.Z<=WallMaxZ+WlRoomMargin;
}
void FS47DarkroomWall::Stop()
{
 bActive=false;Held.Empty();
 if(Taker)Taker->Stop(); // PRINT-TAKEN-20261205
 if(IsEngineExitRequested()||IsGarbageCollecting()||!IsValid(M))return;
 for(FSlot& S:Slots)Put(S,FPin(),0,false,false);
 for(FSlot& S:PatchSlots)PutPatch(S,FPin(),false);
 Put(Ghost,FPin(),0,false,false);
}
bool FS47DarkroomWall::HavePoster(const FString& Id) const
{
 const FS47RoomDecor* D=M&&M->Freeform?M->Freeform->Decor.Get():nullptr;
 return IsPoster(Id)&&D&&D->HasPoster(Id.Mid(FCString::Strlen(FS47RoomDecor::PosterTag)));
}
double FS47DarkroomWall::AspectOf(const FString& Id) const
{
 if(!IsPoster(Id))return PrintW/PrintH;
 const UTexture2D* T=FS47RoomDecor::PosterTexture(Id.Mid(FCString::Strlen(FS47RoomDecor::PosterTag)));
 return T&&T->GetSizeX()>0&&T->GetSizeY()>0?double(T->GetSizeX())/double(T->GetSizeY()):2./3.;
}
bool FS47DarkroomWall::CanPin(const FString& ShotId) const
{
 // SARO-WALLS-20261127 (s47.saro.WallFinds): a poster had pins as a print does
 if(IsPoster(ShotId))return On()&&FS47RoomDecor::Finds()&&M&&M->IsFreeform()&&HavePoster(ShotId)&&FS47RoomDecor::PosterTexture(ShotId.Mid(FCString::Strlen(FS47RoomDecor::PosterTag)))!=nullptr;
 if(!On()||!M||!M->IsFreeform()||!M->Night||!M->Night->Album||ShotId.IsEmpty())return false;
 if(Taker&&Taker->Away(ShotId))return false; // PRINT-TAKEN-20261205: it is out at the rock, not in hand
 const FS47AlbumShot* S=M->Night->Album->Shots().FindByPredicate([&ShotId](const FS47AlbumShot& X){return X.Id==ShotId;});
 return S&&S->IsDeveloped()&&!S->bUnavailable&&!S->Url.IsEmpty();
}
bool FS47DarkroomWall::Hold(const FString& ShotId)
{
 if(!CanPin(ShotId))return false;
 Held=ShotId;bToldWhere=false;bAimOk=false;HeldAspect=AspectOf(ShotId);
 if(!M->UI)return true;
 // SARO-WALLS-20261127: anywhere inside SARO
 if(Anywhere())
 {
  const bool bPoster=IsPoster(ShotId);
  // PAD-ALDERETE-20261202 (FELT-0212): the words for the keys in use (S47Gamepad::Hint: on a pad with s47.input.PadAll A and Menu; else
  // "click" and "Esc", the same lines as before)
  const FString Click=S47Gamepad::Hint(TEXT("click"),TEXT("press A")),Esc=S47Gamepad::Hint(TEXT("Esc"),TEXT("Menu"));
  M->UI->Toast(InRoom()?(bPoster?FString::Printf(TEXT("Aim at any wall inside SARO and %s to pin the poster there. %s rolls it up again."),*Click,*Esc)
   :FString::Printf(TEXT("Aim at any wall inside SARO and %s to pin the print there. %s keeps it in the album."),*Click,*Esc))
   :(bPoster?FString::Printf(TEXT("The poster goes up on a wall inside SARO. Take it in, aim at a wall and %s. %s rolls it up again."),*Click,*Esc)
   :FString::Printf(TEXT("The print goes up on a wall inside SARO. Take it in, aim at a wall and %s. %s keeps it in the album."),*Click,*Esc)),4.5f);
  return true;
 }
 // (SARO-WALLS-FIX-20261127: a poster is called a poster here too)
 const bool bPoster=IsPoster(ShotId);
 const FString Click=S47Gamepad::Hint(TEXT("click"),TEXT("press A")),Esc=S47Gamepad::Hint(TEXT("Esc"),TEXT("Menu")); // PAD-ALDERETE-20261202
 M->UI->Toast(InLab()?(bPoster?FString::Printf(TEXT("Aim at a wall of the darkroom and %s to pin the poster there. %s rolls it up again."),*Click,*Esc)
   :FString::Printf(TEXT("Aim at a wall of the darkroom and %s to stick the print there. %s keeps it in the album."),*Click,*Esc))
  :(bPoster?FString::Printf(TEXT("The poster goes up on the darkroom's walls. Take it in there, aim at a wall and %s. %s rolls it up again."),*Click,*Esc)
   :FString::Printf(TEXT("The print goes up on the darkroom's walls. Take it in there, aim at a wall and %s. %s keeps it in the album."),*Click,*Esc)),4.5f);
 return true;
}
void FS47DarkroomWall::Cancel(bool bSay)
{
 if(!Holding())return;
 const bool bPoster=IsPoster(Held);
 Held.Empty();bAimOk=false;Put(Ghost,FPin(),0,false,false);
 if(bSay&&M&&M->UI)M->UI->Toast(bPoster?TEXT("The poster stays rolled up."):TEXT("The print stays in the album."),2.5f);
}
bool FS47DarkroomWall::AreaUp() const
{
 return bActive&&On()&&M&&M->IsFreeform()&&M->Web&&M->Web->IsLoaded()&&M->World&&M->World->Area==TEXT("saro");
}
bool FS47DarkroomWall::Shown() const
{
 return AreaUp()&&ParentUp(WlParent);
}
bool FS47DarkroomWall::ParentUp(const FString& Path) const
{
 if(!M||!M->Web||Path.IsEmpty())return false;
 const FS47Obj Parent=M->Web->Obj(Path);
 return Parent&&Parent.Shown();
}
// SARO-WALLS-20261127: the room group a pin at P hangs under: the lab's (its old pins always), the control room's, the annex's (the
// corridor, the records room and Dale's office), the east wing's; the control room's when none says
TArray<FString> FS47DarkroomWall::GroupsAt(const FVector& P,double G) const
{
 // every room group whose room holds P (within G), in the order ParentFor has always asked them
 TArray<FString> Out;
 if(P.X>=WallMinX-G&&P.X<=WallMaxX+G&&P.Z>=WallMinZ-G&&P.Z<=WallMaxZ+G)Out.AddUnique(WlParent);
 if(!M||!M->Web)return Out;
 if(M->Web->Rect(TEXT("yard.zone.lab")).Contains(P,G))Out.AddUnique(WlParent);
 if(M->Web->Rect(TEXT("room.bounds")).Contains(P,G))Out.AddUnique(WlRoomGroup);
 for(const TCHAR* Zone:{TEXT("annex.zone.southDoor"),TEXT("annex.zone.corridor"),TEXT("annex.zone.recordsDoor"),TEXT("annex.zone.records")})if(M->Web->Rect(Zone).Contains(P,G))Out.AddUnique(WlAnnexGroup);
 if(M->Office&&(M->Office->Contains(P)||M->Office->Contains(P+FVector(G,0,0))||M->Office->Contains(P-FVector(G,0,0))||M->Office->Contains(P+FVector(0,0,G))||M->Office->Contains(P-FVector(0,0,G))))Out.AddUnique(WlAnnexGroup);
 if(M->EastWing&&M->EastWing->Built())for(int32 I=0;I<4;++I)if(FS47EastWing::Room(I).ExpandBy(G).IsInside(FVector2D(P.X,P.Z)))Out.AddUnique(WlWingGroup);
 return Out;
}
FString FS47DarkroomWall::ParentFor(const FVector& P) const
{
 const TArray<FString> G=GroupsAt(P,WlRoomMargin);
 return G.Num()?G[0]:FString(WlRoomGroup);
}
FString FS47DarkroomWall::PickGroup(const TArray<FString>& AtWall,const TArray<FString>& Standing)
{
 for(const FString& G:AtWall)if(Standing.Contains(G))return G;
 return AtWall.Num()?AtWall[0]:FString();
}
FString FS47DarkroomWall::GroupOf(const FPin& P) const
{
 return P.Group.IsEmpty()?ParentFor(P.At):P.Group;
}
FString FS47DarkroomWall::GroupForNew(const FVector& At) const
{
 // SARO-WALLS-FIX-20261127: a wall two rooms share goes with the room the player stands in
 const FString G=PickGroup(GroupsAt(At,WlRoomMargin),M&&M->Player?GroupsAt(M->Player->Pos,0):TArray<FString>());
 return G.IsEmpty()?FString(WlRoomGroup):G;
}
bool FS47DarkroomWall::RoomSideIn(const FVector& P,const FVector& Face,TFunctionRef<bool(const FVector&)> In)
{
 const FVector F=FVector(Face.X,0,Face.Z).GetSafeNormal();
 if(F.IsNearlyZero())return false;
 for(const double D:RoomSides)if(In(P+F*D))return true;
 return false;
}
FString FS47DarkroomWall::Resolve(const FString& Path) const
{
 if(!M||!M->Web)return FString();
 for(const FString& Try:{Path,FString(WlRoomGroup),FString(WlParent)})
 {
  const FS47Obj O=Try.IsEmpty()?FS47Obj():M->Web->Obj(Try);
  const FS47WebNode* Node=O?M->Web->Node(O.I):nullptr;
  if(Node&&Node->Comp.IsValid())return Try;
 }
 return FString();
}
uint32 FS47DarkroomWall::ShowNow() const
{
 if(!AreaUp())return 0;
 uint32 B=1;int32 Bit=1;
 for(const TCHAR* P:{WlParent,WlRoomGroup,WlAnnexGroup,WlWingGroup}){B|=ParentUp(P)?1u<<Bit:0u;++Bit;}
 return B|(Anywhere()?1u<<8:0u)|(FS47RoomDecor::Finds()?1u<<9:0u);
}
bool FS47DarkroomWall::PinShown(const FPin& P) const
{
 // a poster only while posters may be pinned; outside the lab only while pins go anywhere (else kept in the save, hidden)
 if(IsPoster(P.Id)&&!FS47RoomDecor::Finds())return false;
 // WALL-PINS-20261202 (s47.room.WallPins 0): one pinned from a frame that holds it again shows in the frame only
 if(M&&M->Freeform&&M->Freeform->Decor&&M->Freeform->Decor->Framed(P.Id))return false;
 return Anywhere()||GroupOf(P)==WlParent;
}
bool FS47DarkroomWall::InRoom() const
{
 if(!AreaUp()||!M->Player||M->World->bDriving)return false;
 return S47SaroSave::InStation(M)||InLab();
}
bool FS47DarkroomWall::HereOk() const
{
 return InLab()||(Anywhere()&&InRoom());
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
 if(InLab()){Place();return true;} // in the darkroom the click is the wall's while a print is held, wherever it lands
 if(!Anywhere())
 {
  if(!bToldWhere&&M->UI){bToldWhere=true;const FString Esc=S47Gamepad::Hint(TEXT("Esc"),TEXT("Menu"));M->UI->Toast(IsPoster(Held)?FString::Printf(TEXT("The poster goes up on the darkroom's walls. %s rolls it up again."),*Esc):FString::Printf(TEXT("The print goes up on the darkroom's walls. %s keeps it in the album."),*Esc),3.f);}
  return false; // the click is the world's as usual; the print stays in hand
 }
 // SARO-WALLS-20261127: anywhere inside SARO: a good wall takes it; a door or anything to use takes the click as usual; elsewhere the why
 if(!InRoom())
 {
  if(!bToldWhere&&M->UI){bToldWhere=true;M->UI->Toast(TEXT("It goes up on a wall inside SARO. Esc keeps it."),3.f);}
  return false;
 }
 FVector At,N;FString Why;
 if(Aim(At,N,Why)){Place();return true;}
 if(M->Inter&&M->Player&&!M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE().GetSafeNormal(),Reach).IsEmpty())return false;
 if(M->UI)M->UI->Toast(Why,2.6f);
 return true;
}
bool FS47DarkroomWall::Aim(FVector& OutAt,FVector& OutN,FString& Why) const
{
 // SARO-WALLS-20261127: the darkroom's own rules while the player is in it (or the pin goes nowhere else); any wall inside SARO else
 const bool bLab=!Anywhere()||InLab();
 Why=bLab?TEXT("Only on the darkroom's walls."):TEXT("Only on the walls inside SARO.");
 if(!M||!M->Player||!M->Web||!M->Web->GetWorld())return false;
 const FVector Eye=M->Player->EyeUE(),Dir=M->Player->ForwardUE().GetSafeNormal();
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47DarkroomWall),true);
 Q.AddIgnoredActor(M->Player);
 for(const FSlot& S:Slots){if(S.Proxy.IsValid())Q.AddIgnoredComponent(S.Proxy.Get());if(S.Pic.IsValid())Q.AddIgnoredComponent(S.Pic.Get());}
 if(Ghost.Pic.IsValid())Q.AddIgnoredComponent(Ghost.Pic.Get());
 FHitResult Hit;
 // SARO-WALLS-20261127: outside the darkroom the first drawn, solid thing (FS47Handling::Solid, as S47RoomDecor measures its frames):
 // a hidden wall box or a light's shaft is looked past, and glass too, so a trace through a window lands outside (and is refused)
 bool bHit=false;
 for(int32 Pass=0;Pass<6;++Pass)
 {
  bHit=M->Web->GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Dir*Reach*100.,ECC_Visibility,Q);
  if(!bHit||bLab||FS47Handling::Solid(Hit.GetComponent()))break;
  Q.AddIgnoredComponent(Hit.GetComponent());bHit=false;
 }
 if(!bHit){Why=TEXT("Closer to the wall.");return false;}
 const FVector P=S47Three::ToThree(Hit.ImpactPoint),N=S47Three::ToThree(Hit.ImpactNormal).GetSafeNormal();
 const FString Usable=M->Web->UsableAt(Hit.GetComponent());
 // the print faces the room: the normal as the wall's, turned toward the eye if the trace met a back face
 FVector Face=FVector(N.X,0,N.Z);
 const FVector EyeT=S47Three::ToThree(Eye);
 if(FVector::DotProduct(Face,EyeT-P)<0)Face=-Face;
 const double HalfH=SizeFor(IsPoster(Held),HeldAspect).Y*.5;
 if(bLab)
 {
  const bool bDoor=Usable==TEXT("labDoor");
  bool bBench=Usable==TEXT("wetBench");
  if(!bBench&&M->Yard)if(const FS47Obj B=M->Yard->Obj(TEXT("wetBench")))
  {
   const FVector At=B.WorldPosition();
   bBench=FVector::Dist2D(FVector(P.X,P.Z,0),FVector(At.X,At.Z,0))<1.15&&P.Y-M->Player->FloorY<1.45;
  }
  if(!WallOk(P,FVector(Face.X,N.Y,Face.Z),M->Player->FloorY,bDoor,bBench,Why))return false;
  // SARO-WALLS-20261127: a poster is taller than a print; all of it within reach of the floor and under the ceiling
  if(IsPoster(Held)&&!SaroWallOk(P,FVector(Face.X,N.Y,Face.Z),M->Player->FloorY,false,false,true,HalfH,Why))return false;
  // PHOTO-WALL-FIX2-20261124: not over what the room is used by: the safelight switch with a margin, and whatever else Use would find there
  TArray<FVector> Controls;
  if(M->Freeform&&M->Freeform->Darkroom)Controls.Add(M->Freeform->Darkroom->InteractionPoint());
  if(!ClearOfControls(P,Controls,Why))return false;
 }
 else
 {
  // SARO-WALLS-20261127: a door by what it is called; a frame or anything Use finds by its mark; the room side of the hit inside the
  // building (a trace out through an open door or a window lands outside)
  const UPrimitiveComponent* C=Hit.GetComponent();
  const bool bDoor=Usable.Contains(TEXT("door"),ESearchCase::IgnoreCase)||(C&&C->GetName().Contains(TEXT("door"),ESearchCase::IgnoreCase));
  const bool bBlocked=!Usable.IsEmpty()&&Usable!=WlId;
  const US47Main* Main=M;
  const bool bInside=RoomSideIn(P,Face,[Main](const FVector& X){return S47SaroSave::InStationAt(Main,X);});
  if(!SaroWallOk(P,FVector(Face.X,N.Y,Face.Z),M->Player->FloorY,bDoor,bBlocked,bInside,HalfH,Why))return false;
 }
 if(M->Inter)if(const FString Other=M->Inter->Pick(Eye,Dir,Reach);!Other.IsEmpty()&&Other!=WlId){Why=TEXT("Not there. That has to stay in reach.");return false;}
 OutAt=P;OutN=Face.GetSafeNormal();
 return !OutN.IsNearlyZero();
}
bool FS47DarkroomWall::Place()
{
 FVector At,N;FString Why;
 if(!Aim(At,N,Why)){if(M->UI)M->UI->Toast(Why,2.6f);return false;}
 FPin P;P.Id=Held;P.At=At;P.N=N;P.Tilt=TiltFor(Serial++ +int32(WlHash(GetTypeHash(Held))&1023));
 P.Group=Anywhere()?GroupForNew(At):FString(); // (the darkroom only: as before, by where it is)
 // SARO-WALLS-20261127: one poster, one place: from where it was pinned before, and out of its frame
 if(IsPoster(Held))
 {
  Wall.RemoveAll([this](const FPin& X){return X.Id==Held;});
  if(M->Freeform&&M->Freeform->Decor)M->Freeform->Decor->LeaveFrames(Held);
 }
 const bool bFull=Wall.Num()>=Cap;
 const bool bOldPoster=bFull&&Wall.Num()>0&&IsPoster(Wall[0].Id);
 AddPin(Wall,P);Held.Empty();bDirty=true;bAimOk=false;
 {
  FString NoPix;const bool bPix=TextureOf(P.Id,NoPix)!=nullptr;
  UE_LOG(LogTemp,Display,TEXT("S47: wall: %s pinned at (%.2f %.2f %.2f) facing (%.2f %.2f), tilt %.1f, %d on the wall, %s"),*P.Id,At.X,At.Y,At.Z,N.X,N.Z,P.Tilt,Wall.Num(),
   bPix?TEXT("its photograph"):*(TEXT("the back of the print: ")+NoPix));
 }
 Put(Ghost,FPin(),0,false,false);
 if(M->Audio){FS47Sound S;S.At=At;S.Gain=.35f;S.Rate=1.25f;M->Audio->Sfx(TEXT("paper1"),S);FS47Sound T;T.At=At;T.Gain=.25f;T.Rate=1.6f;T.When=.12f;M->Audio->Sfx(TEXT("metalTap"),T);}
 if(M->UI)M->UI->Toast(!bFull?TEXT("Up on the wall."):bOldPoster?TEXT("Up on the wall. The oldest one up came down to make room; it is rolled up at SARO.")
  :TEXT("Up on the wall. The oldest one there came down to make room; it is still in the album."),2.4f);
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
 // (SARO-WALLS-20261127: each slot says which pin it shows)
 for(const FHitResult& H:Hits)for(const FSlot& S:Slots)
 {
  const int32 I=S.Pin;
  if(Wall.IsValidIndex(I)&&S.Proxy.Get()==H.GetComponent()&&(H.Distance<BestD-.5||(FMath::Abs(H.Distance-BestD)<=.5&&I>Best))){Best=I;BestD=H.Distance;}
 }
 return Best;
}
void FS47DarkroomWall::TakeDown(const FString& Id)
{
 const int32 I=Wall.IndexOfByPredicate([&Id](const FPin& P){return P.Id==Id;});
 if(!Wall.IsValidIndex(I)||!M)return;
 const FVector At=Wall[I].At;
 Wall.RemoveAt(I);bDirty=true;
 if(M->Audio){FS47Sound S;S.At=At;S.Gain=.35f;S.Rate=.9f;M->Audio->Sfx(TEXT("paper0"),S);}
 // (SARO-WALLS-20261127: the player's words never say "taken")
 if(M->UI)M->UI->Toast(IsPoster(Id)?(FS47RoomDecor::Pins()?TEXT("Down off the wall and rolled up. Pin it again from YOUR POSTERS in the album."):TEXT("Down off the wall and rolled up. Hang it again from any frame's list.")):TEXT("Down off the wall. It is still in the album."),2.4f);
 UE_LOG(LogTemp,Display,TEXT("S47: wall: %s taken down, %d on the wall"),*Id,Wall.Num());
 M->RequestAutosave();
}
bool FS47DarkroomWall::TakeMigrated(const FPin& P)
{
 // WALL-PINS-20261202: never the same one twice
 if(P.Id.IsEmpty()||IsPinned(P.Id))return false;
 AddPin(Wall,P);bDirty=true;
 return true;
}
bool FS47DarkroomWall::Unpin(const FString& Id)
{
 const int32 Was=Wall.Num();
 Wall.RemoveAll([&Id](const FPin& P){return P.Id==Id;});
 if(Wall.Num()==Was)return false;
 bDirty=true;
 UE_LOG(LogTemp,Display,TEXT("S47: wall: %s off the wall (it went in a frame), %d on the wall"),*Id,Wall.Num());
 if(M)M->RequestAutosave();
 return true;
}
void FS47DarkroomWall::MoveIt(const FString& Id)
{
 // SARO-WALLS-20261127: off the wall and into the hand again, to go up somewhere else
 if(!M||!Wall.ContainsByPredicate([&Id](const FPin& P){return P.Id==Id;}))return;
 const FVector At=Wall[Wall.IndexOfByPredicate([&Id](const FPin& P){return P.Id==Id;})].At;
 Wall.RemoveAll([&Id](const FPin& P){return P.Id==Id;});bDirty=true;
 if(M->Audio){FS47Sound S;S.At=At;S.Gain=.35f;S.Rate=.9f;M->Audio->Sfx(TEXT("paper0"),S);}
 UE_LOG(LogTemp,Display,TEXT("S47: wall: %s off the wall to move it, %d on the wall"),*Id,Wall.Num());
 M->RequestAutosave();
 Hold(Id);
}
void FS47DarkroomWall::Look(int32 I)
{
 if(!Wall.IsValidIndex(I)||!M||!M->UI)return;
 const FString Id=Wall[I].Id;
 TArray<S47Kit::FW> Rows;
 FString Why;
 if(IsPoster(Id))
 {
  // SARO-WALLS-20261127: a poster: its picture, its name and what it shows (FS47RoomDecor's words)
  const FS47RoomDecor::FPoster* P=FS47RoomDecor::PosterOf(Id.Mid(FCString::Strlen(FS47RoomDecor::PosterTag)));
  if(!P)return;
  if(UTexture2D* T=TextureOf(Id,Why))Rows.Add(SNew(SBox).HAlign(HAlign_Center)[S47Kit::Image(T,420.f)]);
  Rows.Add(S47Kit::Small(P->Name));
  Rows.Add(S47Kit::Text(P->Look));
 }
 else
 {
  if(!M->Night||!M->Night->Album)return;
  const FS47AlbumShot* S=M->Night->Album->Shots().FindByPredicate([&Id](const FS47AlbumShot& X){return X.Id==Id;});
  if(!S)return;
  // as the wet bench shows a print just collected (S47PhotoLab): the picture, its line, the grade on its back
  if(UTexture2D* T=TextureOf(Id,Why))Rows.Add(SNew(SBox).HAlign(HAlign_Center)[S47Kit::Image(T,560.f)]);
  else Rows.Add(S47Kit::Text(TEXT("Only the back of the print shows. The picture will not come.")));
  Rows.Add(S47Kit::Small(LookLine(*S)));
  if(!S->Text.IsEmpty())Rows.Add(S47Kit::Text(S47PhotoGaze::PrintCaption(*S)));
  if(S->Grade>=0&&S47PhotoLoop::Grade())Rows.Add(S47Kit::Text(S47PhotoLoop::GradeBackLine(S->Grade)));
  if(const FString Gz=S47PhotoGaze::SeenBackLine(S->GazeSeen);!Gz.IsEmpty())Rows.Add(S47Kit::Text(Gz)); // PHOTO-GAZE-20261203
  if(const FString Vl=FS47Album::VeilLine(S->bVeiled);!Vl.IsEmpty())Rows.Add(S47Kit::Text(Vl)); // N-90 FILM-FOG-20261205
  if(const FString Fd=Taker&&FS47TakenPrint::On()?Taker->FoundLineFor(Id):FString();!Fd.IsEmpty())Rows.Add(S47Kit::Text(Fd)); // PRINT-TAKEN-20261205
 }
 const TWeakPtr<uint8> Guard=Life;
 TArray<S47Kit::FW> Keys{S47Kit::Button(TEXT("X  TAKE IT DOWN"),[this,Guard,Id]{if(!Guard.IsValid()||!M||!M->UI)return;M->UI->Close();TakeDown(Id);})};
 // SARO-WALLS-20261127 (s47.saro.PinAnywhere): off the wall and into the hand, to go up somewhere else
 if(Anywhere()&&CanPin(Id))Keys.Add(S47Kit::Button(TEXT("MOVE IT"),[this,Guard,Id]{if(!Guard.IsValid()||!M||!M->UI)return;M->UI->Close();MoveIt(Id);}));
 Keys.Add(S47Kit::Button(S47Keys::Said(TEXT("use"))+TEXT(" / ESC  LEAVE IT UP"),[this,Guard]{if(Guard.IsValid()&&M&&M->UI)M->UI->Close();},true));
 Rows.Add(S47Kit::Row(Keys));
 LookId=Id;bLooking=true;LookFrame=GFrameCounter;
 M->UI->Open(S47Kit::Shell(M->UI,Anywhere()?TEXT("SARO / ON THE WALL"):TEXT("DARKROOM WALL"),S47Kit::Col(Rows),760),[this,Guard]{if(Guard.IsValid()){bLooking=false;LookId.Empty();}});
}
bool FS47DarkroomWall::MakeSlot(FSlot& S,bool bProxy,const FString& Name,const FString& ParentPath)
{
 // SARO-WALLS-20261127: under the room's group (the lab's, as before, for the darkroom's pins)
 const FString Path=Resolve(ParentPath);
 if(Path.IsEmpty())return false;
 const FS47Obj Parent=M->Web->Obj(Path);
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
 Mat->SetVectorParameterValue(ParamColor,FLinearColor::White);Mat->SetScalarParameterValue(TEXT("Roughness"),.55f);
 Mat->SetScalarParameterValue(TEXT("MapIsLinear"),0.f);
 Mat->SetVectorParameterValue(TEXT("MapU"),FLinearColor(1,0,0,0));Mat->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,1,0,0));
 Mat->SetVectorParameterValue(TEXT("EmU"),FLinearColor(1,0,0,0));Mat->SetVectorParameterValue(TEXT("EmV"),FLinearColor(0,1,0,0));
 Pic->SetMaterial(0,Mat);
 S.Pic=Pic;S.Mat=Mat;S.Shown.Empty();S.Url.Empty();S.Parent=Path;S.Pin=-1;
 // the grade word in grease pencil on the back of a print that has no picture to show (hidden otherwise)
 {
  auto* W=NewObject<UTextRenderComponent>(M->Web,MakeUniqueObjectName(M->Web,UTextRenderComponent::StaticClass(),FName(*(Name+TEXT("Word")))));
  W->SetupAttachment(Node->Comp.Get());W->SetMobility(EComponentMobility::Movable);W->SetTextRenderColor(FColor(40,32,30));W->SetWorldSize(3.4f);
  W->SetHorizontalAlignment(EHTA_Center);W->SetVerticalAlignment(EVRTA_TextCenter);W->SetCollisionEnabled(ECollisionEnabled::NoCollision);W->SetCastShadow(false);
  W->SetVisibility(false);W->RegisterComponent();
  S.Word=W;
 }
 if(bProxy)
 {
  // A thin box over the print for the use ray (the plane has no collision of its own); never drawn.
  UStaticMeshComponent* Box=Make(Name+TEXT("Pick"),Cube);
  // PHOTO-WALL-FIX-20261124 (Tom 24 Nov, 0.9.201: «bildene vises ikke, bare en plassholder»): hidden in game, as every other pick box
  // (S47RoomDecor's shelf, S47MailBox). SetVisibility(false) alone did not hold: AdoptNode below runs the Web's ApplyVisibility, which
  // sets a node visible under a shown parent, so this 2 cm engine cube (its grey default material) stood drawn over the print.
  Box->SetHiddenInGame(true);
  Box->SetCollisionResponseToAllChannels(ECR_Ignore);Box->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
  const FS47Obj O=M->Web->ObjAt(M->Web->AdoptNode(Box,Parent.I,Name+TEXT(":pick")));
  M->Web->MarkUsable(O.I,WlId);
  S.Proxy=Box;
 }
 return true;
}
UTexture2D* FS47DarkroomWall::TextureOf(const FString& ShotId,FString& Why) const
{
 Why.Empty();
 // SARO-WALLS-20261127: a poster's own picture (FS47RoomDecor's)
 if(IsPoster(ShotId))
 {
  UTexture2D* P=FS47RoomDecor::PosterTexture(ShotId.Mid(FCString::Strlen(FS47RoomDecor::PosterTag)));
  if(!P)Why=TEXT("the poster's picture is missing");
  return P;
 }
 if(!M||!M->Night||!M->Night->Album){Why=TEXT("no album");return nullptr;}
 const TArray<FS47AlbumShot>& Shots=M->Night->Album->Shots();
 Why=PixelsWhy(Shots,ShotId);
 if(!Why.IsEmpty())return nullptr;
 // the same call the wet bench's result, the enlarger and the room's frames show a print with (cached by the image there)
 const FS47AlbumShot* S=Shots.FindByPredicate([&ShotId](const FS47AlbumShot& X){return X.Id==ShotId;});
 UTexture2D* T=S?S47Image::FromDataUrl(S->Url):nullptr;
 if(!T)Why=TEXT("the image does not decode");
 return T;
}
bool FS47DarkroomWall::SafeNow() const
{
 return M&&M->Freeform&&M->Freeform->Darkroom&&M->Freeform->Darkroom->SafelightOn();
}
void FS47DarkroomWall::Light(FSlot& S) const
{
 S.bSafeLook=SafeNow()&&S.bInLab; // (SARO-WALLS-20261127: the safelight reddens the lab's pins only)
 if(UMaterialInstanceDynamic* Mat=S.Mat.Get())Mat->SetVectorParameterValue(ParamEmissive,GlowFor(S.bPhoto,S.bSafeLook));
 if(UTextRenderComponent* W=S.Word.Get())W->SetTextRenderColor(S.bSafeLook?FColor(30,6,5):FColor(40,32,30));
}
void FS47DarkroomWall::Face(FSlot& S,const FString& Id)
{
 FString Why;
 UTexture2D* T=TextureOf(Id,Why);
 S.Shown=Id;S.bPhoto=T!=nullptr;
 {
  const FVector2D Size=SizeFor(IsPoster(Id),T&&T->GetSizeY()>0?double(T->GetSizeX())/double(T->GetSizeY()):AspectOf(Id));
  S.W=Size.X;S.H=Size.Y;
 }
 if(const FS47AlbumShot* Sh=M&&M->Night&&M->Night->Album?M->Night->Album->Shots().FindByPredicate([&Id](const FS47AlbumShot& X){return X.Id==Id;}):nullptr)S.Url=Sh->Url;else S.Url.Empty();
 if(UMaterialInstanceDynamic* Mat=S.Mat.Get())
 {
  // the photograph as its map and as its own light (as the room's frames show a print, S47RoomDecor), or the plain back of the paper
  Mat->SetVectorParameterValue(ParamColor,T?FLinearColor::White:WlPaper);
  Mat->SetScalarParameterValue(ParamUseMap,T?1.f:0.f);Mat->SetScalarParameterValue(ParamUseEmissiveMap,T?1.f:0.f);
  if(T){Mat->SetTextureParameterValue(ParamMap,T);Mat->SetTextureParameterValue(ParamEmissiveMap,T);}
 }
 const FString Word=T||IsPoster(Id)||!M||!M->Night||!M->Night->Album?FString():BackWord(M->Night->Album->Shots(),Id);
 S.bWord=!Word.IsEmpty();
 if(UTextRenderComponent* W=S.Word.Get())W->SetText(FText::FromString(Word));
 Light(S);
 if(!T&&!Id.IsEmpty()&&!ToldNoPixels.Contains(Id))
 {
  ToldNoPixels.Add(Id);
  UE_LOG(LogTemp,Warning,TEXT("S47: wall: frame %s has no pixels: %s; the back of the print is shown%s"),*Id,*Why,Word.IsEmpty()?TEXT(""):*(TEXT(" (")+Word+TEXT(")")));
 }
}
void FS47DarkroomWall::Put(FSlot& S,const FPin& P,int32 Layer,bool bShow,bool bCollide)
{
 UStaticMeshComponent* Pic=S.Pic.Get();UStaticMeshComponent* Box=S.Proxy.Get();
 UTextRenderComponent* Word=S.Word.Get();
 if(!bShow)
 {
  if(Pic){Pic->SetVisibility(false);Pic->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
  if(Box)Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  if(Word)Word->SetVisibility(false);
  return;
 }
 if(!Pic)return;
 const bool bLabNow=GroupOf(P)==WlParent;
 if(S.Shown!=P.Id){S.bInLab=bLabNow;Face(S,P.Id);}
 else if(S.bInLab!=bLabNow||S.bSafeLook!=(SafeNow()&&bLabNow)){S.bInLab=bLabNow;Light(S);}
 const FVector NU=S47Three::DirToUE(P.N).GetSafeNormal();
 const FQuat Tilt(NU,FMath::DegreesToRadians(P.Tilt));
 const FVector Down=Tilt.RotateVector(FVector(0,0,-1)),Right=FVector::CrossProduct(Down,NU);
 const FVector At=S47Three::ToUE(P.At+P.N*(WlOff+WlLayer*Layer));
 const bool bPlane=Pic->GetStaticMesh()&&Pic->GetStaticMesh()->GetName()==TEXT("SM_CinemaPosterPlane");
 if(bPlane){Pic->SetWorldLocationAndRotation(At,FRotationMatrix::MakeFromXY(Right,Down).ToQuat());Pic->SetWorldScale3D(FVector(S.W,S.H,1));}
 else{Pic->SetWorldLocationAndRotation(At,FRotationMatrix::MakeFromXZ(NU,-Down).ToQuat());Pic->SetWorldScale3D(FVector(.004,S.W,S.H));}
 Pic->SetVisibility(true);
 if(Word)
 {
  Word->SetWorldLocationAndRotation(S47Three::ToUE(P.At+P.N*(WlOff+WlLayer*Layer+.0015)),FRotationMatrix::MakeFromXZ(NU,-Down).ToQuat());
  Word->SetVisibility(!S.bPhoto&&S.bWord);
 }
 if(Box)
 {
  Box->SetWorldLocationAndRotation(At,FRotationMatrix::MakeFromXZ(NU,-Down).ToQuat());Box->SetWorldScale3D(FVector(.02,S.W,S.H));
  Box->SetCollisionEnabled(bCollide?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
 }
}
void FS47DarkroomWall::Refresh()
{
 bDirty=false;
 const bool bArea=AreaUp();
 // a print thrown away from the album comes down with it (one that is there but cannot be shown stays up, its back to the room); a
 // poster is had for good (SARO-WALLS-20261127)
 if(M&&M->Night&&M->Night->Album)
 {
  const TArray<FS47AlbumShot>& Shots=M->Night->Album->Shots();
  for(const FPin& P:Wall)if(Shots.ContainsByPredicate([&P](const FS47AlbumShot& S){return S.Id==P.Id;}))Seen.Add(P.Id);
  const int32 Was=Wall.Num();
  Wall.RemoveAll([this,&Shots](const FPin& P){return !IsPoster(P.Id)&&Gone(Shots,P.Id,Seen.Contains(P.Id));});
  if(Wall.Num()!=Was){UE_LOG(LogTemp,Display,TEXT("S47: wall: %d print(s) came down, thrown away from the album"),Was-Wall.Num());M->RequestAutosave();}
  if(!bRestoreTold&&bArea)
  {
   bRestoreTold=true;
   int32 Found=0,Posters=0;for(const FPin& P:Wall){Found+=PixelsWhy(Shots,P.Id).IsEmpty()?1:0;Posters+=IsPoster(P.Id)?1:0;}
   UE_LOG(LogTemp,Display,TEXT("S47: wall: %d pin(s) restored, %d found their photo, %d poster(s), %d came off (album %d prints)"),Was,Found,Posters,Was-Wall.Num(),Shots.Num());
  }
 }
 // a print shown as its back is looked for again (Face) each time the wall is refreshed
 for(FSlot& S:Slots){if(!S.bPhoto)S.Shown.Empty();S.Pin=-1;}
 // SARO-WALLS-20261127: each pin in a free slot under its room's group, made when none is free there; shown while that room is
 if(bArea)for(int32 I=0;I<Wall.Num();++I)
 {
  if(!PinShown(Wall[I]))continue;
  const FString Path=Resolve(GroupOf(Wall[I]));
  if(Path.IsEmpty()||!ParentUp(Path))continue;
  int32 Free=Slots.IndexOfByPredicate([&Path](const FSlot& S){return S.Pin<0&&S.Parent==Path;});
  if(Free==INDEX_NONE)
  {
   FSlot S;if(!MakeSlot(S,true,FString::Printf(TEXT("DarkroomWallPrint%d"),Slots.Num()),Path))continue;
   Free=Slots.Add(S);
  }
  Slots[Free].Pin=I;
 }
 for(FSlot& S:Slots)Put(S,Wall.IsValidIndex(S.Pin)?Wall[S.Pin]:FPin(),FMath::Max(S.Pin,0),Wall.IsValidIndex(S.Pin),true);
 // PRINT-TAKEN-20261205 (s47.dread.PrintTaken): the pale squares, each under its room's group as a pin is; none with the switch at 0
 for(FSlot& S:PatchSlots)S.Pin=-1;
 if(bArea&&FS47TakenPrint::On())for(int32 I=0;I<Patches.Num();++I)
 {
  if(!Anywhere()&&GroupOf(Patches[I])!=WlParent)continue;
  const FString Path=Resolve(GroupOf(Patches[I]));
  if(Path.IsEmpty()||!ParentUp(Path))continue;
  int32 Free=PatchSlots.IndexOfByPredicate([&Path](const FSlot& S){return S.Pin<0&&S.Parent==Path;});
  if(Free==INDEX_NONE)
  {
   FSlot S;if(!MakePatch(S,FString::Printf(TEXT("DarkroomWallPatch%d"),PatchSlots.Num()),Path))continue;
   Free=PatchSlots.Add(S);
  }
  PatchSlots[Free].Pin=I;
 }
 for(FSlot& S:PatchSlots)PutPatch(S,Patches.IsValidIndex(S.Pin)?Patches[S.Pin]:FPin(),Patches.IsValidIndex(S.Pin));
}
bool FS47DarkroomWall::MakePatch(FSlot& S,const FString& Name,const FString& ParentPath)
{
 // PRINT-TAKEN-20261205: a paler square of paint (the plane the prints use, the room's material, no picture) and the pin (a small box)
 const FString Path=Resolve(ParentPath);
 if(Path.IsEmpty())return false;
 const FS47Obj Parent=M->Web->Obj(Path);
 const FS47WebNode* Node=Parent?M->Web->Node(Parent.I):nullptr;
 if(!Node||!Node->Comp.IsValid())return false;
 UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,WlCube);
 UStaticMesh* Plane=LoadObject<UStaticMesh>(nullptr,WlPlane,nullptr,LOAD_NoWarn|LOAD_Quiet);
 UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,WlBase);
 if(!Cube||!Base)return false;
 auto Make=[&](const FString& N,UStaticMesh* Mesh,const FLinearColor& Col,float Rough)
 {
  auto* C=NewObject<UStaticMeshComponent>(M->Web,MakeUniqueObjectName(M->Web,UStaticMeshComponent::StaticClass(),FName(*N)));
  C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(Node->Comp.Get());C->SetStaticMesh(Mesh);C->SetCastShadow(false);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetVisibility(false);C->RegisterComponent();
  auto* Mat=UMaterialInstanceDynamic::Create(Base,M->Web);
  Mat->SetVectorParameterValue(ParamColor,Col);Mat->SetScalarParameterValue(TEXT("Roughness"),Rough);Mat->SetScalarParameterValue(ParamUseMap,0.f);Mat->SetScalarParameterValue(ParamUseEmissiveMap,0.f);
  C->SetMaterial(0,Mat);
  return TPair<UStaticMeshComponent*,UMaterialInstanceDynamic*>(C,Mat);
 };
 const auto Pic=Make(Name,Plane?Plane:Cube,PatchTone(WlPaintGuess,false),.8f);
 const auto Tack=Make(Name+TEXT("Pin"),Cube,WlPinBrass,.35f);
 S.Pic=Pic.Key;S.Mat=Pic.Value;S.Proxy=Tack.Key;S.Parent=Path;S.Pin=-1;S.Shown.Empty();S.bPhoto=false;
 return true;
}
void FS47DarkroomWall::PutPatch(FSlot& S,const FPin& P,bool bShow)
{
 UStaticMeshComponent* Pic=S.Pic.Get();UStaticMeshComponent* Tack=S.Proxy.Get();
 if(!bShow){if(Pic)Pic->SetVisibility(false);if(Tack)Tack->SetVisibility(false);return;}
 if(!Pic)return;
 const FVector NU=S47Three::DirToUE(P.N).GetSafeNormal();
 const FQuat Tilt(NU,FMath::DegreesToRadians(P.Tilt));
 const FVector Down=Tilt.RotateVector(FVector(0,0,-1)),Right=FVector::CrossProduct(Down,NU);
 const double W=PrintW+WlPatchGrow,H=PrintH+WlPatchGrow;
 // (under any print pinned over it later: half the first print's offset)
 const FVector At=S47Three::ToUE(P.At+P.N*(WlOff*.5));
 const bool bPlane=Pic->GetStaticMesh()&&Pic->GetStaticMesh()->GetName()==TEXT("SM_CinemaPosterPlane");
 if(bPlane){Pic->SetWorldLocationAndRotation(At,FRotationMatrix::MakeFromXY(Right,Down).ToQuat());Pic->SetWorldScale3D(FVector(W,H,1));}
 else{Pic->SetWorldLocationAndRotation(At,FRotationMatrix::MakeFromXZ(NU,-Down).ToQuat());Pic->SetWorldScale3D(FVector(.002,W,H));}
 // REVIEW-20261205: the paint where it hung, read off the wall behind it (its material's Color, when it has no picture map), a little
 // lighter; a weaker light of its own than a print's plain back, red under the lab's safelight
 FLinearColor Paint=WlPaintGuess;bool bRead=false;
 if(M&&M->Web&&M->Web->GetWorld())
 {
  FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47DarkroomWallPaint),true);
  if(M->Player)Q.AddIgnoredActor(M->Player);
  for(const TArray<FSlot>* L:{&Slots,&PatchSlots})for(const FSlot& X:*L){if(X.Pic.IsValid())Q.AddIgnoredComponent(X.Pic.Get());if(X.Proxy.IsValid())Q.AddIgnoredComponent(X.Proxy.Get());}
  if(M->Web->GetWorld()->LineTraceSingleByChannel(Hit,S47Three::ToUE(P.At+P.N*.3),S47Three::ToUE(P.At-P.N*.1),ECC_Visibility,Q))
   if(const UPrimitiveComponent* Hc=Hit.GetComponent())if(const UMaterialInterface* Mi=Hc->GetMaterial(0))
   {
    FLinearColor C;float UseMap=0;
    const bool bMap=Mi->GetScalarParameterValue(FMaterialParameterInfo(FName(ParamUseMap)),UseMap)&&UseMap>.5f;
    if(!bMap&&Mi->GetVectorParameterValue(FMaterialParameterInfo(FName(ParamColor)),C)&&C.GetLuminance()>.05f&&C.GetLuminance()<.95f){Paint=C;bRead=true;}
   }
 }
 const bool bLab=GroupOf(P)==WlParent;
 if(UMaterialInstanceDynamic* Mat=S.Mat.Get())
 {
  Mat->SetVectorParameterValue(ParamColor,PatchTone(Paint,bRead));
  Mat->SetVectorParameterValue(ParamEmissive,GlowFor(false,SafeNow()&&bLab)*.5f);
 }
 Pic->SetVisibility(true);
 if(Tack)
 {
  // the pin where the print's top edge was pinned: a little below the top, in the middle
  const FVector PinAt=S47Three::ToUE(P.At+P.N*(WlOff+WlPinSize*.5))+(-Down)*(H*.5-.022)*100.;
  Tack->SetWorldLocationAndRotation(PinAt,FRotationMatrix::MakeFromXZ(NU,-Down).ToQuat());Tack->SetWorldScale3D(FVector(WlPinSize,WlPinSize,WlPinSize)*.9);
  Tack->SetVisibility(true);
 }
}
void FS47DarkroomWall::Step(double /*Dt*/)
{
 if(!bActive||!M)return;
 if(!bItem&&M->Inter)
 {
  bItem=true;
  const TWeakPtr<uint8> Guard=Life;
  FS47Interactable It;It.Id=WlId;It.Range=Reach;
  It.Label=[this,Guard]
  {
   if(!Guard.IsValid()||!On()||Holding()||!HereOk())return FString();
   const int32 I=PinAimed();
   return FString(Wall.IsValidIndex(I)&&IsPoster(Wall[I].Id)?TEXT("Poster: look closer"):TEXT("Print: look closer"));
  };
  It.Use=[this,Guard]{if(Guard.IsValid()&&On()&&!Holding()&&HereOk())Look(PinAimed());};
  It.Examine=[this,Guard]
  {
   if(!Guard.IsValid()||!On())return FString();
   const int32 I=PinAimed();
   if(Wall.IsValidIndex(I)&&IsPoster(Wall[I].Id))if(const FS47RoomDecor::FPoster* P=FS47RoomDecor::PosterOf(Wall[I].Id.Mid(FCString::Strlen(FS47RoomDecor::PosterTag))))return FString(P->Name)+TEXT(". ")+P->Look;
   return FString(Anywhere()?TEXT("One of your prints, pinned on the wall."):TEXT("One of your prints, stuck up on the darkroom wall."));
  };
  M->Inter->Add(It);
  // PHOTO-WALL-FIX2-20261124 (0.9.201, 15:18:30: one press switched the safelight and pinned the print): with a print in hand in the
  // darkroom the Use key is the pin's, as it is the shutter's while the field camera is raised (S47PhotoLab's hold): nothing in the
  // room is picked or offered until the print is up or Esc puts it back.
  // SARO-WALLS-20261127: elsewhere in SARO only while the aim is on a wall it may go on, so a door or a switch works as ever otherwise.
  M->Inter->Holds.Add([this,Guard]{return Guard.IsValid()&&On()&&Holding()&&(InLab()||(Anywhere()&&bAimOk&&InRoom()));});
 }
 const uint32 Bits=ShowNow();
 if(Bits!=ShowBits){ShowBits=Bits;bDirty=true;}
 if(Bits&&SafeNow()!=bSafeNow){bSafeNow=SafeNow();for(FSlot& S:Slots)if(S.Mat.IsValid())Light(S);if(Ghost.Mat.IsValid())Light(Ghost);}
 if(bDirty)Refresh();
 if(!On()&&Holding())Held.Empty();
 // the held print (or poster): a faint copy where it would go
 if(Holding()&&Bits&&HereOk()&&!(M->FieldCamera&&M->FieldCamera->bRaised)&&!M->ModalOpen())
 {
  FVector At,N;FString Why;
  bAimOk=Aim(At,N,Why);
  // SARO-WALLS-FIX-20261127: the preview hangs under the room group the pin would go to, as the pin will
  const FString Group=bAimOk?(Anywhere()?GroupForNew(At):ParentFor(At)):FString(WlParent);
  if(!Ghost.Pic.IsValid())MakeSlot(Ghost,false,TEXT("DarkroomWallHeld"),Group);
  else if(const FString Path=Resolve(Group);!Path.IsEmpty()&&Path!=Ghost.Parent)
  {
   const FS47Obj O=M->Web?M->Web->Obj(Path):FS47Obj();
   const FS47WebNode* Node=O?M->Web->Node(O.I):nullptr;
   if(Node&&Node->Comp.IsValid())
   {
    Ghost.Pic->AttachToComponent(Node->Comp.Get(),FAttachmentTransformRules::KeepWorldTransform);
    if(UTextRenderComponent* W=Ghost.Word.Get())W->AttachToComponent(Node->Comp.Get(),FAttachmentTransformRules::KeepWorldTransform);
    Ghost.Parent=Path;
   }
  }
  if(Ghost.Pic.IsValid()&&bAimOk){FPin P;P.Id=Held;P.At=At;P.N=N;P.Tilt=0;P.Group=Group;Put(Ghost,P,Wall.Num()+2,true,false);}
  else Put(Ghost,FPin(),0,false,false);
 }
 else
 {
  bAimOk=false;
  if(Ghost.Pic.IsValid()&&Ghost.Pic->IsVisible())Put(Ghost,FPin(),0,false,false);
 }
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
 // PHOTO-WALL-FIX-20261124: what a pinned print shows, found by its frame id
 {
  auto Shot=[](const TCHAR* Id,int32 Stage,const TCHAR* Url,bool bUn,int32 Grade){FS47AlbumShot S;S.Id=Id;S.LabStage=Stage;S.Url=Url;S.bUnavailable=bUn;S.Grade=Grade;return S;};
  const TCHAR* Jpeg=TEXT("data:image/jpeg;base64,/9j/4AAQ");
  const TArray<FS47AlbumShot> Shots{Shot(TEXT("free1@10"),3,Jpeg,false,2),Shot(TEXT("free2@20"),1,Jpeg,false,1),Shot(TEXT("free3@30"),3,Jpeg,true,3),
   Shot(TEXT("free4@40"),3,TEXT(""),false,-1),Shot(TEXT("free5@50"),-1,Jpeg,false,-1),Shot(TEXT("free6@60"),3,TEXT("blob:xyz"),false,0)};
  Check(PixelsWhy(Shots,TEXT("free1@10")).IsEmpty()&&PixelsWhy(Shots,TEXT("free5@50")).IsEmpty(),TEXT("a developed original's frame id finds its pixels (a data URL of an image), an old instant print's too"));
  Check(PixelsWhy(Shots,TEXT("free9@90")).Contains(TEXT("not in the album"))&&PixelsWhy(Shots,TEXT("free2@20")).Contains(TEXT("not developed"))
   &&PixelsWhy(Shots,TEXT("free3@30")).Contains(TEXT("unavailable"))&&PixelsWhy(Shots,TEXT("free4@40")).Contains(TEXT("no image"))&&PixelsWhy(Shots,TEXT("free6@60")).Contains(TEXT("not a data URL"))&&!PixelsWhy(Shots,FString()).IsEmpty(),
   TEXT("each frame without pixels says why (the log line \"wall: frame X has no pixels\")"));
  Check(BackWord(Shots,TEXT("free3@30"))==TEXT("CLOSE")&&BackWord(Shots,TEXT("free4@40")).IsEmpty()&&BackWord(Shots,TEXT("free6@60"))==TEXT("FAINT")&&BackWord(Shots,TEXT("free2@20")).IsEmpty(),
   TEXT("the back of a print that cannot be shown: the grade word in grease pencil when graded, plain paper when not, nothing before it is developed"));
  Check(!Gone(Shots,TEXT("free3@30"),true)&&Gone(Shots,TEXT("free9@90"),false)&&!Gone(TArray<FS47AlbumShot>(),TEXT("free1@10"),false)&&Gone(TArray<FS47AlbumShot>(),TEXT("free1@10"),true),
   TEXT("a pin comes off when its print is thrown away; one that cannot be shown stays up; an album not yet restored takes nothing down"));
  const FLinearColor Red=GlowFor(true,true),White=GlowFor(true,false),PaperRed=GlowFor(false,true);
  Check(Red.R>.4f&&Red.R>Red.G*4&&Red.R>Red.B*4&&FMath::IsNearlyEqual(White.R,White.G)&&FMath::IsNearlyEqual(White.G,White.B)&&White.R>=.25f&&PaperRed.R<Red.R*.5f&&GlowFor(false,false).R<White.R,
   TEXT("a print reads red under the safelight and as itself in white light; the plain back glows less"));
  // the master's texture, scalar and vector parameters (M_Web_Lit_Opaque, master_parameters as read 22 Nov): a wrong name leaves its default
  const TArray<FString> Master{TEXT("Map"),TEXT("EmissiveMap"),TEXT("UseMap"),TEXT("UseEmissiveMap"),TEXT("MapIsLinear"),TEXT("Roughness"),TEXT("Color"),TEXT("Emissive"),TEXT("MapU"),TEXT("MapV"),TEXT("EmU"),TEXT("EmV")};
  bool bNames=true;for(const TCHAR* N:{ParamMap,ParamUseMap,ParamEmissiveMap,ParamUseEmissiveMap,ParamEmissive,ParamColor})bNames&=Master.Contains(FString(N));
  Check(bNames&&FString(ParamMap)==TEXT("Map")&&FString(ParamEmissiveMap)==TEXT("EmissiveMap"),TEXT("the print's parameter names are the master material's (Map, EmissiveMap, UseMap, UseEmissiveMap, Color, Emissive)"));
 }
 {
  const FVector Switch(12.80+.028,1.35,-2.05);
  Check(!ClearOfControls(FVector(12.8,1.4,-2.2),{Switch},Why)&&Why.StartsWith(TEXT("Not there"))&&ClearOfControls(FVector(12.8,1.4,-2.6),{Switch},Why)&&ClearOfControls(South,TArray<FVector>(),Why),
   TEXT("never over the safelight switch or within 30 cm of it; clear of it, anywhere"));
  FS47AlbumShot S;S.Place=TEXT("Baca lease");S.Clock=3600.*25+12*60;S.Grade=-1;
  const FString Plain=LookLine(S);S.Grade=2;const FString Graded=LookLine(S);S.Place.Empty();
  {// N-90 FILM-FOG-20261205: a veiled print says so on the wall; the switch at 0 is the plain line
   FS47AlbumShot V=S;V.bVeiled=true;
   IConsoleVariable* Fog=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.body.FilmFog"));const int32 FogWas=Fog?Fog->GetInt():1;
   const FString Said=LookLine(V);
   bool bOff=true;if(Fog){Fog->Set(0,ECVF_SetByCode);bOff=LookLine(V)==LookLine(S);Fog->Set(FogWas,ECVF_SetByCode);}
   Check((!FS47Album::FogOn()||(Said.EndsWith(TEXT(" / FOGGED"))&&Said.StartsWith(LookLine(S))&&!FS47Album::VeilLine(true).IsEmpty()))&&bOff&&FS47Album::VeilLine(false).IsEmpty(),TEXT("N-90: a veiled print says FOGGED on the wall, and the line under it; unveiled or switched off, the line is as before"));
  }
  Check(Plain.StartsWith(TEXT("Baca lease, "))&&Plain.Contains(TEXT("01:12"))&&(!S47PhotoLoop::Grade()||Graded.EndsWith(TEXT(" / CLEAR")))&&LookLine(S).StartsWith(TEXT("SARO, ")),
   TEXT("a print looked at on the wall says where, when and its grade, as the album does"));
 }
 // ---------- SARO-WALLS-20261127 ----------
 Check(Anywhere()&&FS47RoomDecor::Finds(),TEXT("s47.saro.PinAnywhere and s47.saro.WallFinds are 1 as shipped (Tom 27 Nov)"));
 {
  // the control room's west wall (x -6.0), the records room's east wall, a corridor wall: upright, inside, at a hand's height
  const FVector Ctl(-5.99,1.5,-1.),CtlN(1,0,0),Rec(-1.02,1.6,9.),RecN(-1,0,0);
  Check(SaroWallOk(Ctl,CtlN,0,false,false,true,PrintH*.5,Why)&&SaroWallOk(Rec,RecN,0,false,false,true,PrintH*.5,Why)&&SaroWallOk(Ctl,CtlN,0,false,false,true,PosterH*.5,Why),
   TEXT("a print or a poster pins on any upright wall inside SARO"));
  Check(!SaroWallOk(FVector(-3,0,0),FVector(0,1,0),0,false,false,true,PrintH*.5,Why)&&Why.Contains(TEXT("floor"))&&!SaroWallOk(FVector(-3,2.7,0),FVector(0,-1,0),0,false,false,true,PrintH*.5,Why)
   &&!SaroWallOk(Ctl,FVector(.5,.8,0),0,false,false,true,PrintH*.5,Why),TEXT("never the floor, the ceiling or a slope"));
  Check(!SaroWallOk(Ctl,CtlN,0,true,false,true,PrintH*.5,Why)&&Why.Contains(TEXT("door")),TEXT("never on a door"));
  Check(!SaroWallOk(Ctl,CtlN,0,false,true,true,PrintH*.5,Why)&&Why.StartsWith(TEXT("Not there")),TEXT("never on glass, a frame, a screen, a terminal or anything else Use finds"));
  Check(!SaroWallOk(Ctl,CtlN,0,false,false,false,PrintH*.5,Why)&&Why.Contains(TEXT("inside SARO")),TEXT("never outside the building (a wall's outer face, a trace out through a window)"));
  Check(!SaroWallOk(FVector(-5.99,.2,-1),CtlN,0,false,false,true,PrintH*.5,Why)&&Why.StartsWith(TEXT("Too low"))&&!SaroWallOk(FVector(-5.99,2.85,-1),CtlN,0,false,false,true,PrintH*.5,Why)&&Why.StartsWith(TEXT("Too high"))
   &&SaroWallOk(FVector(-5.99,1.2,-1),CtlN,.3,false,false,true,PrintH*.5,Why)&&!SaroWallOk(FVector(-5.99,.5,-1),CtlN,.3,false,false,true,PrintH*.5,Why),
   TEXT("a print between knee and reach over the floor where the player stands, as in the darkroom"));
  Check(!SaroWallOk(FVector(-5.99,.4,-1),CtlN,0,false,false,true,PosterH*.5,Why)&&!SaroWallOk(FVector(-5.99,2.7,-1),CtlN,0,false,false,true,PosterH*.5,Why)&&SaroWallOk(FVector(-5.99,.4,-1),CtlN,0,false,false,true,PrintH*.5,Why),
   TEXT("a poster's whole height clear of the floor and under reach"));
  const FVector2D Pr=SizeFor(false,3.),Tall=SizeFor(true,2./3.),Wide=SizeFor(true,1.5),Odd=SizeFor(true,0.);
  Check(Pr.Equals(FVector2D(PrintW,PrintH))&&FMath::IsNearlyEqual(Tall.Y,PosterH)&&FMath::IsNearlyEqual(Tall.X,PosterH*2./3.)&&FMath::IsNearlyEqual(Wide.X,PosterMaxW)&&FMath::IsNearlyEqual(Wide.Y,PosterMaxW/1.5)&&Odd.Equals(Tall),
   TEXT("a print its own size; a poster by its picture's shape, 62 cm high, never wider than 75 cm"));
  Check(IsPoster(TEXT("poster:roadmap"))&&!IsPoster(TEXT("free1@1"))&&!IsPoster(FString()),TEXT("a poster's pin is named as a frame names it"));
  // the save: prints and posters together, all over SARO, under the one cap
  TArray<FPin> Mixed;
  for(int32 I=0;I<Cap+3;++I){FPin P;P.Id=I%3==0?FString::Printf(TEXT("poster:p%d"),I):FString::Printf(TEXT("free%d@%d"),I,I);P.At=I%2?Ctl:South;P.N=I%2?CtlN:SouthN;P.Tilt=TiltFor(I);AddPin(Mixed,P);}
  const TArray<FPin> Again=ReadPins(S47J::Read(S47J::Write(SavePins(Mixed))));
  bool bSame=Again.Num()==Cap;for(int32 I=0;bSame&&I<Cap;++I)bSame&=Again[I].Id==Mixed[I].Id&&Again[I].At.Equals(Mixed[I].At,1e-6)&&Again[I].N.Equals(Mixed[I].N,1e-6);
  Check(bSame&&Mixed[0].Id==TEXT("poster:p3"),TEXT("one cap of 80 for all of SARO, the oldest down first; prints and posters, in any room, survive JSON Continue"));
  // SARO-WALLS-FIX-20261127: a room whose zone box stops 0.5 m short of its wall face still takes pins; 1.5 m short, or the face
  // turned out of the room, does not
  {
   FS47Area Zone;Zone.bValid=true;Zone.MinX=-5.5;Zone.MaxX=-1.;Zone.MinZ=-3.;Zone.MaxZ=3.;
   FS47Area Far=Zone;Far.MinX=-4.5;
   const auto InZone=[&Zone](const FVector& X){return Zone.Contains(X);};
   const auto InFar=[&Far](const FVector& X){return Far.Contains(X);};
   Check(RoomSideIn(Ctl,CtlN,InZone)&&!Zone.Contains(Ctl+CtlN*RoomSides[0])&&!RoomSideIn(Ctl,CtlN,InFar)&&!RoomSideIn(Ctl,-CtlN,InZone),
    TEXT("the room side is looked for 0.2, 0.6 and 1.2 m out from the wall: a zone 0.5 m short of the face takes the pin, 1.5 m short or behind it does not"));
  }
  {
   const FString Lab(WlParent),Room(WlRoomGroup),Annex(WlAnnexGroup);
   Check(PickGroup({Room,Annex},{Annex})==Annex&&PickGroup({Room,Annex},{Room})==Room&&PickGroup({Room,Annex},{Lab})==Room&&PickGroup({Room},{})==Room&&PickGroup({},{Annex}).IsEmpty(),
    TEXT("a wall two rooms share goes with the room the player stands in, else the first room that holds it"));
   TArray<FPin> G1;FPin P;P.Id=TEXT("free1@1");P.At=Ctl;P.N=CtlN;P.Group=Annex;AddPin(G1,P);P.Id=TEXT("free2@2");P.Group.Empty();AddPin(G1,P);
   const S47J::FObj Saved=SavePins(G1);
   const TArray<FPin> G2=ReadPins(S47J::Read(S47J::Write(Saved)));
   Check(G2.Num()==2&&G2[0].Group==Annex&&G2[1].Group.IsEmpty()&&ReadPins(S47J::Read(TEXT("{\"pins\":[{\"id\":\"x\",\"at\":[1,2,3],\"n\":[1,0,0],\"g\":\"nowhere\"}]}")))[0].Group.IsEmpty(),
    TEXT("each pin keeps its room group through Continue; an older pin has none (found by where it is); an unknown group is dropped"));
  }
  FS47DarkroomWall U(nullptr);U.Begin(SavePins(Mixed));
  const int32 Had=U.Pins().Num();
  Check(Had==Cap&&U.Unpin(TEXT("poster:p3"))&&U.Pins().Num()==Had-1&&!U.Unpin(TEXT("poster:p3"))&&!U.CanPin(TEXT("poster:halley")),TEXT("a poster hung in a frame comes off the wall, once; without a game no poster can be pinned"));
  U.Stop();
 }
 // ---------- PRINT-TAKEN-20261205 (s47.dread.PrintTaken) ----------
 {
  FS47DarkroomWall T(nullptr);T.Begin(SavePins(Two));
  const bool bOff=T.TakeOff(TEXT("free3@900"))&&!T.TakeOff(TEXT("free3@900"))&&!T.TakeOff(TEXT("poster:roadmap"))&&T.Pins().Num()==1&&T.Patched().Num()==1&&T.Patched()[0].At.Equals(East,1e-6)
   &&FMath::IsNearlyEqual(T.Patched()[0].Tilt,-4.5);
  Check(bOff,TEXT("PRINT-TAKEN: a print taken off the wall leaves its pale square and pin where it hung, at its tilt; once; never a poster"));
  bool bKept=false,bFound=false;
  if(FS47TakenPrint* Tk=T.Taken())
  {
   FS47TakenPrint::FState& S=Tk->StateMutable();S.Id=TEXT("free3@900");S.Night=23;S.FindNight=24;S.LayFrom=FS47TakenPrint::LayClock(24);
   FS47DarkroomWall T2(nullptr);T2.Begin(S47J::Read(S47J::Write(T.Save())));
   const FS47TakenPrint* K=T2.Taken();
   bKept=K&&T2.Pins().Num()==1&&!T2.IsPinned(TEXT("free3@900"))&&T2.Patched().Num()==1&&T2.Patched()[0].At.Equals(East,1e-6)&&K->Away(TEXT("free3@900"))&&!K->Away(TEXT("enl1@900"))&&K->FoundLineFor(TEXT("free3@900")).IsEmpty();
   if(FS47TakenPrint* K2=T2.Taken())
   {
    K2->StateMutable().FoundNight=24;bFound=!K2->Away(TEXT("free3@900"))&&K2->FoundLineFor(TEXT("free3@900")).Contains(TEXT("night 24"))&&K2->FoundLineFor(TEXT("enl1@900")).IsEmpty();
    K2->StateMutable().bReleased=true;bFound&=!K2->Away(TEXT("free3@900"))&&K2->FoundLineFor(TEXT("free3@900")).IsEmpty(); // REVIEW: released, no found line
   }
   T2.Stop();
  }
  Check(bKept,TEXT("PRINT-TAKEN: over Continue the pin stays down, the pale square stays, the print is away (not pinned again by itself)"));
  Check(bFound,TEXT("PRINT-TAKEN: picked up at the rock it is no longer away, and its back says where it was found"));
  {
   const FLinearColor A=PatchTone(FLinearColor(.5f,.4f,.3f),true),G=PatchTone(FLinearColor::Black,false),Top=PatchTone(FLinearColor(.95f,.95f,.95f),true);
   Check(FMath::IsNearlyEqual(A.R,.56f,1e-4f)&&FMath::IsNearlyEqual(A.B,.336f,1e-4f)&&G.R>.75f&&G.R<.85f&&Top.R<=1.f,
    TEXT("PRINT-TAKEN: the pale square is the wall's own paint about 12% lighter (a plain guess when the paint cannot be read), never past white"));
  }
  T.Stop();
  OK&=FS47TakenPrint::SelfTest(Lines);
 }
 FS47DarkroomWall W(nullptr);W.Begin(S47J::FObj());
 Check(!W.CanPin(TEXT("free1@1"))&&!W.Hold(TEXT("free1@1"))&&!W.Holding()&&!W.Save().IsValid(),TEXT("without a game nothing can be pinned"));
 W.Stop();
 return OK;
}
