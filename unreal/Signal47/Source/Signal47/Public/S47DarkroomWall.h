#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "UObject/WeakObjectPtr.h"

class US47Main;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UTexture2D;
class UTextRenderComponent;
struct FS47AlbumShot;
class FS47TakenPrint;

// PHOTO-WALL-20261124 (Tom 24 November: «lime bildene jeg tar opp på veggene i mørkerommet hvor jeg vil, ikke i faste rammer, kaotisk men
// gøy»). Any developed print can be stuck up on the photo lab's walls wherever the player aims. From the wet bench's result ("PIN TO THE
// DARKROOM WALL") or from the album with a print open big (T, or the button), the print is held; in the darkroom a click (or Use) on a
// wall sticks it there: a small flat print showing that photograph, at a slight random tilt, overlapping others freely. A faint copy
// shows where it would go while the aim is on a wall it may go on. Esc puts it back in the album. Aim at a pinned print and Use: it comes
// down (it stays in the album). Only the darkroom's walls: a trace from the eye, its face upright, inside the lab, near one of its four
// walls, between knee and the top of the wall; never the floor, the ceiling, the door or over the wet bench. At most Cap prints; past
// that the oldest comes down. A print thrown away from the album comes down with it. No frames and no slots.
//
//   s47.photo.Wall  1: as above; 0: no pinning, nothing on the walls (what was pinned stays in the save, shown again at 1).
//
// Saved under the darkroom's "wall" (FS47Darkroom::Save): each print's frame id, where it is (three-space), the wall's normal and its
// tilt. Optional: an older save has none.
//
// SARO-WALLS-20261127 (Tom 27 Nov: «funksjonen med å lime bilder på veggen hvor som helst vil jeg ha på alle vegger inne i saro ikke
// bare mørkelab, man skal også kunne finne, kjøpe bilder, foto, plakater som man kan henge rundt»):
//
//   s47.saro.PinAnywhere  1: the same pin works on any wall inside the SARO building (the control room, the annex and Dale's office,
//                         the records room, the photo lab, the east wing; S47SaroSave::InStationAt), not just the darkroom. Outside the
//                         lab the wall is checked by SaroWallOk: upright, its room side inside the building (glass is looked past,
//                         so a window is refused), never a door, a frame or anything Use finds (screens, terminals, switches), within
//                         reach and at a height a hand reaches. A
//                         click that is not on a good wall goes to the world as usual (a door still opens with a print in hand). The
//                         darkroom keeps its own rules (WallOk). All of SARO shares the one Cap. Each pin hangs under its room's group
//                         (ParentFor), so it shows and hides with the room. 0: the darkroom only, as before; pins elsewhere stay in the
//                         save, hidden.
//   s47.saro.WallFinds    (FS47RoomDecor::Finds) a poster had (bought or found, FS47RoomDecor's list) can be pinned the same way, from
//                         a frame's list, at its own size ("poster:" and its id in the save, as a frame holds it); one poster, one
//                         place: pinned, it leaves its frame, hung in a frame, it comes off the wall. 0: poster pins hidden, kept.
//   A pinned print or poster looked at (Use) can be taken down or moved: MOVE IT takes it off the wall into the hand again.
class FS47DarkroomWall
{
public:
 explicit FS47DarkroomWall(US47Main* InM):M(InM){}
 ~FS47DarkroomWall();
 static bool On();
 // SARO-WALLS-20261127: s47.saro.PinAnywhere (and the wall itself on)
 static bool Anywhere();
 // (SARO-WALLS-20261127: Group the room group it was pinned under, saved as the optional "g"; empty in an older save: ParentFor)
 struct FPin { FString Id; FVector At=FVector::ZeroVector,N=FVector(1,0,0); double Tilt=0; FString Group; };
 static constexpr int32 Cap=80;
 static constexpr double PrintW=.24,PrintH=.15,MaxTilt=9.,Reach=2.6;
 // The lab inside (three-space; S47RoomDecor's measure): walls x 12.8 .. 19.0, z -5.8 .. 0.8, 3.0 m; its door in the west wall z -1.7 .. -0.7.
 static constexpr double WallMinX=12.8,WallMaxX=19.0,WallMinZ=-5.8,WallMaxZ=.8,WallTop=3.0,DoorMinZ=-1.8,DoorMaxZ=-.6,NearWall=.32,LowY=.25,HighY=2.75;

 void Begin(const S47J::FObj& Saved);
 // Null when nothing is pinned (an older save's shape).
 S47J::FObj Save() const;
 void Step(double Dt);
 void Stop();
 // Take a developed print in hand to pin it (true: it is held now). CanPin: whether it may be (developed, a picture, the setting on).
 bool CanPin(const FString& ShotId) const;
 bool Hold(const FString& ShotId);
 bool Holding() const { return !Held.IsEmpty(); }
 void Cancel(bool bSay);
 const TArray<FPin>& Pins() const { return Wall; }
 // SARO-WALLS-20261127: off the wall without a word (a poster hung in a frame instead). True when one came down.
 bool Unpin(const FString& Id);
 // WALL-PINS-20261202: a frame's print or poster put up where the frame was (FS47RoomDecor's move of a save); false when that one is
 // already on the wall.
 bool TakeMigrated(const FPin& P);
 bool IsPinned(const FString& Id) const { return Wall.ContainsByPredicate([&Id](const FPin& X){return X.Id==Id;}); }
 // PRINT-TAKEN-20261205 (s47.dread.PrintTaken, S47TakenPrint.h): a print taken off the wall leaves a pale square and its pin where it
 // hung (Patches, saved as "patches"); TakeOff takes the pin down that way (false: not on the wall, or a poster). The print stays in the
 // album. Taken(): the game's taking (its state saved as "taken"); PinInLab: the pin hangs in the darkroom.
 bool TakeOff(const FString& Id);
 const TArray<FPin>& Patched() const { return Patches; }
 bool PinInLab(const FPin& P) const;
 bool ShownPin(const FPin& P) const { return PinShown(P); }
 // REVIEW-20261205: the pale square's paint: the wall's own (bRead), PatchLighter lighter; a plain wall guess when it could not be read
 static constexpr float PatchLighter=1.12f;
 static FLinearColor PatchTone(const FLinearColor& Paint,bool bRead);
 FS47TakenPrint* Taken() const { return Taker.Get(); }

 // ---------- the pure rules (tested) ----------
 // Whether a hit at P (three-space) with face normal N may take a print, the floor's height there FloorY; bDoor: the door was hit;
 // bBench: it is over the wet bench. Why: the plain line when not.
 static bool WallOk(const FVector& P,const FVector& N,double FloorY,bool bDoor,bool bBench,FString& Why);
 // Pins appended, the oldest dropping off past Cap.
 static void AddPin(TArray<FPin>& Pins,const FPin& P);
 // The tilt (degrees) for the Nth print stuck up: random-looking, never more than MaxTilt either way.
 static double TiltFor(int32 Seed);
 static S47J::FObj SavePins(const TArray<FPin>& Pins);
 // PHOTO-WALL-FIX-20261124: what a pinned print shows. Why it has no pixels ("" when it has: developed, the original, a data URL
 // of an image); the face then is the photograph, else the back of a print (plain paper) with the grade word, if any.
 static FString PixelsWhy(const TArray<FS47AlbumShot>& Shots,const FString& Id);
 static FString BackWord(const TArray<FS47AlbumShot>& Shots,const FString& Id);
 // A pin comes off when its print is no longer in the album: thrown away. An empty album takes nothing down unless the print was
 // seen in it this session (on Continue the album may not be restored yet when the wall first looks).
 static bool Gone(const TArray<FS47AlbumShot>& Shots,const FString& Id,bool bSeen);
 // The print's own light (the material's Emissive): a photograph readable on a dim wall, red under the safelight, as the room is.
 static FLinearColor GlowFor(bool bPhoto,bool bSafelight);
 // PHOTO-WALL-FIX2-20261124: never over a control the room is used by (the safelight switch): a print's centre stays ControlMargin
 // clear of each control point (three-space, on the wall). Why: the plain line when not.
 static constexpr double ControlMargin=.3;
 static bool ClearOfControls(const FVector& P,const TArray<FVector>& Controls,FString& Why);
 // ---------- SARO-WALLS-20261127 (pure, tested) ----------
 // A poster's pin id ("poster:" and its id, as FS47RoomDecor's frames hold it).
 static bool IsPoster(const FString& Id);
 // Its size on the wall (metres, width and height): a print as always; a poster by its picture's shape, PosterH high and never wider
 // than PosterMaxW.
 static constexpr double PosterH=.62,PosterMaxW=.75;
 static FVector2D SizeFor(bool bPoster,double Aspect);
 // Any wall inside SARO outside the darkroom: P and N as WallOk's; bDoor a door was hit; bBlocked a frame or anything Use finds was hit
 // (glass and hidden boxes are looked past by the trace); bInside the room side of the hit lies in the building; HalfH half the
 // picture's height. Why: the plain line when not.
 static constexpr double ReachLowY=.15,ReachHighY=2.9;
 static bool SaroWallOk(const FVector& P,const FVector& N,double FloorY,bool bDoor,bool bBlocked,bool bInside,double HalfH,FString& Why);
 // SARO-WALLS-FIX-20261127: the room side of a hit at P (wall face Face) is inside when a point RoomSides out from the face is, so a
 // room whose zone box stops short of its wall face still takes pins.
 static constexpr double RoomSides[3]={.2,.6,1.2};
 static bool RoomSideIn(const FVector& P,const FVector& Face,TFunctionRef<bool(const FVector&)> In);
 // A wall two room groups share: the group of a room the player stands in, else the first that holds the wall ("" when none).
 static FString PickGroup(const TArray<FString>& AtWall,const TArray<FString>& Standing);
 // The line under a print looked at closely on the wall: its place and time, and its grade word as the album writes it.
 static FString LookLine(const FS47AlbumShot& S);
 // The master's parameters set here (/Game/Web/Base/M_Web_Lit_Opaque, as its master_parameters were read on 22 November).
 static constexpr const TCHAR* ParamMap=TEXT("Map");
 static constexpr const TCHAR* ParamUseMap=TEXT("UseMap");
 static constexpr const TCHAR* ParamEmissiveMap=TEXT("EmissiveMap");
 static constexpr const TCHAR* ParamUseEmissiveMap=TEXT("UseEmissiveMap");
 static constexpr const TCHAR* ParamEmissive=TEXT("Emissive");
 static constexpr const TCHAR* ParamColor=TEXT("Color");
 static TArray<FPin> ReadPins(const S47J::FObj& Saved);
 static bool SelfTest(TArray<FString>& Lines);

private:
 // (SARO-WALLS-20261127: Parent the room group it hangs under, Pin the pin it shows (-1 none), W and H its size)
 struct FSlot { TWeakObjectPtr<UStaticMeshComponent> Pic, Proxy; TWeakObjectPtr<UMaterialInstanceDynamic> Mat; TWeakObjectPtr<UTextRenderComponent> Word; FString Shown, Url, Parent; int32 Pin=-1; double W=PrintW,H=PrintH; bool bInLab=true, bPhoto=false, bWord=false, bSafeLook=false; };
 US47Main* M=nullptr;
 TSharedPtr<uint8> Life=MakeShared<uint8>(0);
 TArray<FPin> Wall;
 TArray<FSlot> Slots;
 FSlot Ghost;
 TSet<FString> Seen, ToldNoPixels;
 FString Held;
 int32 Serial=0;
 bool bActive=false,bKeys=false,bItem=false,bDirty=true,bWasShown=false,bToldWhere=false,bRestoreTold=true,bSafeNow=false;
 // SARO-WALLS-20261127: the aim on a good wall this frame (the Use key is the pin's only then, outside the darkroom); the rooms' groups
 // shown, as bits (a change refreshes the wall)
 bool bAimOk=false;
 uint32 ShowBits=0;
 double HeldAspect=PrintW/PrintH;
 // A picture's width over its height: a poster's from its picture (2:3 when none), a print's as printed.
 double AspectOf(const FString& Id) const;
 bool Click();
 bool InLab() const;
 bool AreaUp() const;
 bool InRoom() const;
 bool HereOk() const;
 FString ParentFor(const FVector& P) const;
 TArray<FString> GroupsAt(const FVector& P,double Margin) const;
 FString GroupOf(const FPin& P) const;
 FString GroupForNew(const FVector& At) const;
 FString Resolve(const FString& Path) const;
 bool ParentUp(const FString& Path) const;
 uint32 ShowNow() const;
 bool PinShown(const FPin& P) const;
 void MoveIt(const FString& Id);
 bool Aim(FVector& OutAt,FVector& OutN,FString& Why) const;
 bool Place();
 void TakeDown(const FString& Id);
 // PHOTO-WALL-FIX2-20261124: Use on a pinned print opens it large (the wet bench's print panel); TAKE IT DOWN is there, deliberate.
 void Look(int32 I);
 FString LookId;
 bool bLooking=false;
 uint64 LookFrame=0;
 int32 PinAimed() const;
 bool MakeSlot(FSlot& S,bool bProxy,const FString& Name,const FString& ParentPath);
 UTexture2D* TextureOf(const FString& ShotId,FString& Why) const;
 bool HavePoster(const FString& Id) const;
 void Face(FSlot& S,const FString& Id);
 void Light(FSlot& S) const;
 bool SafeNow() const;
 void Put(FSlot& S,const FPin& P,int32 Layer,bool bShow,bool bCollide);
 void Refresh();
 bool Shown() const;
 // PRINT-TAKEN-20261205
 TArray<FPin> Patches;
 TArray<FSlot> PatchSlots;
 TSharedPtr<FS47TakenPrint> Taker;
 bool MakePatch(FSlot& S,const FString& Name,const FString& ParentPath);
 void PutPatch(FSlot& S,const FPin& P,bool bShow);
};
