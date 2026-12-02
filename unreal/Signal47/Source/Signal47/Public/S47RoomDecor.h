#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Obj.h"
#include "S47Bobblehead.h"
#include "S47DarkroomWall.h"
class US47Main;
class AS47Web;
class SWidget;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UTexture2D;

// Freeform only: frames on the control room's bare west wall that hold the player's own developed prints.
//
// ROOM-DECOR-20261106-03 (s47.room.Decor, default 1; 0: the four frames on the west wall only, as before): personal walls and rooms.
//  - The same frames in the other rooms: two in the photo lab (its south wall), two in Dale's office (its east wall), one in the
//    records room (its east wall) and one over the field cot (the wall it stands along). Each is measured on its wall's real face once
//    its room is drawn, at the middle and the four corners (nothing standing out in front of it); a slot without a clear wall gets none.
//  - Posters for them: the Plaza's two one-sheets at the souvenir shop, the comet poster at the Feed & Seed, and the observatory's own
//    poster found in the back room of the old house. Bought or found, it is had for good; E on any frame hangs it (one poster, one
//    frame), and the frame takes the poster's shape. The pictures stand on the cinema posters' plane (its UVs are known).
//  - A shelf for things kept: over the filing cabinets on the control room's west wall (else at the head of the field cot), three
//    places on it: a stone off the land (from the hand or the pocket, FS47Handling), a nodding spaceman from the souvenir shop (his
//    head on FS47BobbleSpring: E flicks it, and he nods when you come near) and a positive poured off one of the casts on the parts
//    shelf (one cast's worth of plaster, FS47PlasterCasts).
// WALL-PINS-20261202 (s47.room.WallPins, default 1; Tom 2 Dec: «man kan henge opp bilder/plakater etc sånn som på mørkerommet i alle rom
// på SARO, direkte på veggene», not empty frames in every room): no frame is built in any SARO room, the west wall's four included; the
// shelf stays. A save whose frame holds a print or a poster has it pinned once (FS47DarkroomWall) at the frame's middle on its wall, in
// its room's group, against the one Cap; the frame's entry stays in the save, so 0 shows it in its frame again (and the pin made from
// it is then hidden: one place). "pinned" in the save lists what was moved ("<frame id>|<what>"), so a pin taken down never comes back.
// The posters had are pinned from the album's YOUR POSTERS and the shelf's list. 0: the frames as before.
// Saved under "decor": "frames" (the west wall's four, as before) and the optional "rooms" (slot key to what it holds), "posters",
// "keep" and "shelf". An older save has none of them: nothing had, nothing hung. With the cvar at 0 they are kept as they were.
class FS47RoomDecor
{
public:
 explicit FS47RoomDecor(US47Main* Main):M(Main){}
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt=0);
 S47J::FObj Save() const;
 bool Use(const FString& Id);
 FString Label(const FString& Id) const;
 bool Hang(int32 Slot,const FString& PhotoId);
 void TakeDown(int32 Slot);
 bool HoldsPhoto(const FString& PhotoId) const;
 FString SlotPhoto(int32 Slot) const{return Frames.IsValidIndex(Slot)?Frames[Slot].PhotoId:FString();}
 static constexpr int32 SlotCount=4;

 // ---------- ROOM-DECOR-20261106-03 ----------
 static bool On(); // s47.room.Decor
 // In a frame, a poster's id is "poster:" and its own; a print's is the album's.
 static constexpr const TCHAR* PosterTag=TEXT("poster:");
 // Counter: the town counter that sells it (FS47TownUse's ids), Found: the place it is found at (FS47Places' ids); Asset: a cooked
 // texture, else Art: a picture shipped in Content/WebData/art.
 // bWallFind: SARO-WALLS-20261127, one of the pictures s47.saro.WallFinds adds (not sold or found at 0).
 struct FPoster{const TCHAR* Id;const TCHAR* Name;const TCHAR* Asset;const TCHAR* Art;const TCHAR* Counter;const TCHAR* Found;int32 Price;const TCHAR* Sale;const TCHAR* Look;bool bWallFind=false;};
 static const TArray<FPoster>& Posters();
 static const FPoster* PosterOf(const FString& Id);
 // SARO-WALLS-20261127 (s47.saro.WallFinds, default 1): more pictures to find and buy, and every poster had can also be pinned
 // straight on a wall at SARO (FS47DarkroomWall) as well as hung in a frame; 0: the six posters, in frames only, as before.
 static bool Finds();
 // Whether a poster is on offer now (its bWallFind ones only with Finds()).
 static bool Offered(const FPoster& P);
 // The poster's picture (a cooked texture or the web version's art), or null.
 static UTexture2D* PosterTexture(const FString& PosterId);
 // One poster, one place: out of any frame that holds it (the wall pin took it). PhotoId as a frame holds it ("poster:" and its id).
 void LeaveFrames(const FString& PhotoId);
 bool HasPoster(const FString& Id) const{return Owned.Contains(Id);}
 // The counters' rows (FS47TownUse: "souvenir", "feed") and a place's (FS47Places' panel: the back room's poster).
 void ShopRows(const FString& Counter,TArray<TSharedRef<SWidget>>& Rows,TFunction<void()> Reopen);
 void PlaceRows(const FString& Place,TArray<TSharedRef<SWidget>>& Rows);
 bool BuyPoster(const FString& Id);
 bool TakePoster(const FString& Id);
 bool BuyBobble();
 static constexpr int32 BobblePrice=3;
 // The shelf: what is had for it ("stone", "bobble", "cast:<shape>") and what stands where.
 static constexpr int32 ShelfSpots=3;
 bool SetOnShelf(int32 Spot,const FString& Keep);
 void TakeOffShelf(int32 Spot);
 FString ShelfAt(int32 Spot) const{return Spot>=0&&Spot<ShelfSpots?Shelf[Spot]:FString();}
 bool HasKeep(const FString& Keep) const{return Keeps.Contains(Keep);}
 static FString KeepName(const FString& Keep);
 int32 FrameCount() const{return Frames.Num();}
 int32 PlacedCount() const;
 bool ShelfUp() const{return Rig.bPlaced;}
 static bool SelfTest(TArray<FString>& Lines);
 // ---------- WALL-PINS-20261202 ----------
 static bool Pins(); // s47.room.WallPins, and only while s47.saro.PinAnywhere and s47.saro.WallFinds are on (PinsWanted)
 static bool PinsWanted(bool bCvar,bool bAnywhere,bool bFinds);
 // Whether frames are built in the rooms (not with s47.room.WallPins).
 static bool FramesOn(bool bWallPins){return !bWallPins;}
 // Whether a poster is had to pin (and posters may be pinned); the list of them, each with its pin button.
 bool AnyPosterToPin() const;
 void OpenPosters();
 // With s47.room.WallPins at 0: Id was pinned from a frame that still holds it, so the frame shows it and the pin stays hidden.
 bool Framed(const FString& Id) const;
 // The pure step: Key ("<frame id>|<what>") pinned once. False (nothing added) when Key was moved before or the same thing is already
 // on the wall; Done gets Key either way.
 static bool PinOnce(TArray<FS47DarkroomWall::FPin>& Pins,TArray<FString>& Done,const FString& Key,const FS47DarkroomWall::FPin& P);
private:
 struct FFrame
 {
  FString Id,PhotoId;
  FS47Obj Object;
  TWeakObjectPtr<UStaticMeshComponent> Border,Picture;
  TWeakObjectPtr<UMaterialInstanceDynamic> Material;
  // ROOM-DECOR-20261106-03: Key the save's ("": one of the west wall's four), Room its panel's title, Spec the room slot it is (-1 the
  // west wall, -2 the cot), At and N its wall's face and the way into the room (three), bPlaced once its pieces stand there, bPlane its
  // picture the poster plane (not the cube's face); Tries: measurements of a drawn room that found no clear wall.
  FString Key,Room;
  int32 Spec=-1,Tries=0;
  FVector At=FVector::ZeroVector,N=FVector(1,0,0);
  bool bPlaced=false,bPlane=false,bPosterShape=false;
  bool bMeasured=false; // WALL-PINS-20261202: its place on the wall known (At, N), with or without pieces
 };
 struct FShelfPart{TWeakObjectPtr<UStaticMeshComponent> C;TWeakObjectPtr<UMaterialInstanceDynamic> Mat;};
 static constexpr int32 BitsPerSpot=4;
 // the shelf: its place (Where -1 not placed yet, 0 the control room, 1 the cot), RoomTries the control room's measurements that found
 // no clear wall (MaxTries of them hand it on to the cot, while there is one; without a cot the control room is measured again), Tries
 // the cot's (MaxTries of them: no shelf), the board and brackets, the unseen box E is aimed at, the parts each place shows
 struct FShelfRig
 {
  int32 Where=-1,RoomTries=0,Tries=0;bool bPlaced=false;
  FVector At=FVector::ZeroVector,N=FVector(1,0,0);
  FString Room;
  FS47Obj Pick;
  TWeakObjectPtr<UStaticMeshComponent> Board,PickBox;
  TArray<TWeakObjectPtr<UStaticMeshComponent>> Fixed;
  FShelfPart Bits[ShelfSpots][BitsPerSpot];
 };
 US47Main* M=nullptr;
 TWeakObjectPtr<AS47Web> Scene;
 TSharedPtr<uint8> Life;
 TArray<FFrame> Frames;
 bool bBuilt=false,bActive=false,bApply=false;
 bool bInsideWas=false; // SARO-INSIDE-20261201: the empty frames' card as s47.look.SaroInside had it at the last Apply
 bool Build();
 void Bind();
 void Show(bool bShow);
 void Apply(FFrame& Frame);
 void OpenPanel(int32 Slot);
 const struct FS47AlbumShot* Shot(const FString& PhotoId) const;
 // ---------- ROOM-DECOR-20261106-03 ----------
 bool bOn=false;
 TArray<FString> WallSaved,Owned,Keeps;
 TMap<FString,FString> RoomsSaved;
 FString Shelf[ShelfSpots];
 double PlaceIn=0;
 FShelfRig Rig;
 FS47BobbleSpring Spring;
 bool bWobble=false,bNear=false;
 int32 BobbleSpot=-1;
 FVector BobbleAt=FVector::ZeroVector;   // three
 FVector HeadPivot=FVector::ZeroVector;  // Unreal, cm
 void Read(const S47J::FObj& Saved);
 void Fill();
 void AddRoomSlots();
 void BindFrame(const FFrame& F);
 void BindShelf();
 FString Examine(const FString& Id) const;
 void TryPlace();
 bool PlaceFrame(FFrame& F);
 // WALL-PINS-20261202
 bool bPins=false;
 double MigrateIn=0;
 TArray<FString> Migrated;
 bool MeasureSlot(FFrame& F,int32& OutParent);
 void MigrateHeld();
 FString SlotGroup(const FFrame& F) const;
 void PosterPinRows(TArray<TSharedRef<SWidget>>& Rows,TFunction<void()> After);
 bool MakePieces(FFrame& F,int32 Parent,const FString& Tag);
 bool Measure(const FVector& From,const FVector& Toward,double Reach,double HalfW,double HalfH,FVector& OutAt,FVector& OutN,FString& Why) const;
 bool CotWall(FVector& OutFrom,FVector& OutToward,double& OutReach,FVector& OutAlong) const;
 void Shape(FFrame& F,bool bPoster);
 int32 ParentNode(const TCHAR* Path) const;
 UStaticMeshComponent* Piece(const FString& Name,int32 Parent,UStaticMesh* Mesh,const FLinearColor& Color,float Rough,UMaterialInstanceDynamic*& OutMat);
 bool PlaceShelf();
 void ShowShelf(bool bShow);
 void ApplyShelf();
 void PoseBobble();
 void StepBobble(double Dt);
 void OpenShelf();
 void SetPart(FShelfPart& P,UStaticMesh* Mesh,const FVector& AtUE,const FQuat& Q,const FVector& SizeM,const FLinearColor& Color,float Rough);
 int32 FreeSpot() const;
 int32 SpotOf(const FString& Keep) const;
 bool PourPositive(int32 CastN);
 bool StoneOnShelf(int32 Spot);
 void Knock(const FVector& At3,float Gain,float Rate) const;
};
