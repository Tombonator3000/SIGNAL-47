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
class FS47DarkroomWall
{
public:
 explicit FS47DarkroomWall(US47Main* InM):M(InM){}
 ~FS47DarkroomWall();
 static bool On();
 struct FPin { FString Id; FVector At=FVector::ZeroVector,N=FVector(1,0,0); double Tilt=0; };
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
 struct FSlot { TWeakObjectPtr<UStaticMeshComponent> Pic, Proxy; TWeakObjectPtr<UMaterialInstanceDynamic> Mat; TWeakObjectPtr<UTextRenderComponent> Word; FString Shown, Url; bool bPhoto=false, bWord=false, bSafeLook=false; };
 US47Main* M=nullptr;
 TSharedPtr<uint8> Life=MakeShared<uint8>(0);
 TArray<FPin> Wall;
 TArray<FSlot> Slots;
 FSlot Ghost;
 TSet<FString> Seen, ToldNoPixels;
 FString Held;
 int32 Serial=0;
 bool bActive=false,bKeys=false,bItem=false,bDirty=true,bWasShown=false,bToldWhere=false,bRestoreTold=true,bSafeNow=false;
 bool Click();
 bool InLab() const;
 bool Aim(FVector& OutAt,FVector& OutN,FString& Why) const;
 bool Place();
 void TakeDown(const FString& Id);
 // PHOTO-WALL-FIX2-20261124: Use on a pinned print opens it large (the wet bench's print panel); TAKE IT DOWN is there, deliberate.
 void Look(int32 I);
 FString LookId;
 bool bLooking=false;
 uint64 LookFrame=0;
 int32 PinAimed() const;
 bool MakeSlot(FSlot& S,bool bProxy,const FString& Name);
 UTexture2D* TextureOf(const FString& ShotId,FString& Why) const;
 void Face(FSlot& S,const FString& Id);
 void Light(FSlot& S) const;
 bool SafeNow() const;
 void Put(FSlot& S,const FPin& P,int32 Layer,bool bShow,bool bCollide);
 void Refresh();
 bool Shown() const;
};
