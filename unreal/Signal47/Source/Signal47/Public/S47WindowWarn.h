#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "UObject/StrongObjectPtr.h"

class US47Main;
class AS47Web;
class FS47Group;
struct FS47Node;
struct FS47Area;
class UMaterialInstanceDynamic;
class UTexture2D;

// FELT-WEEK1-REST-20261114 (7), the critic round of 14 November: «a faint forewarning from the window when something stands behind
// him». s47.horror.WindowWarn (1; 0 as before).
//
// SARO's control room at night, the room lit and the yard dark: its north glass gives the room back. When one of the bodies the game
// already has (a small one of the night's group, the farm visit's body, the one at the door, the Tall One at the screen) really stands
// behind the player, in the room, in clear sight of his eyes, within ReachM and out of his view, and he faces the window so that its
// mirror image falls on one of the panes, a pale shape of it shows faintly in that pane for a moment, where its reflection would be,
// and a board gives under its weight behind him (the bank's thud_soft, from where it stands). Turning round shows it: it was
// there. Nothing is faked (no body, no shape), nothing is written down, and it is rare: at most TwicePerNight a night, GapSeconds of
// game time apart, never while driving, behind a menu, in the power cut or while something else holds the night.
//
// The shape is the painted outline the game already ships (the art "silhouetteStand", FS47CardSilhouette's picture) made pale and
// mirrored, on a card at the mirror point of the body behind the glass (the virtual image), scaled to its height, turned to the eye.
// Owned and stepped by FS47IndoorDread; its night's count is saved there under "windowWarn".
class SIGNAL47_API FS47WindowWarn
{
public:
 explicit FS47WindowWarn(US47Main* Main);
 ~FS47WindowWarn();
 void Begin(const S47J::FObj& Saved);
 S47J::FObj Save() const;
 void Stop();
 // Each frame from FS47IndoorDread::Step (not behind a menu). Screen tall shown: its body may be the one behind.
 void Step(double Dt,const FVector* ScreenTallChest,const FVector* DoorBodyEye);

 static bool On();

 // ---------- the pure parts (three-space metres: x east, y up, z south) ----------
 // The control room's north glass: its plane (z) and its six panes (S47SaroRooms' WindowX, 1.68 m wide, sill to head).
 static constexpr double GlassZ=-4.75;   // between the sky panes inside (-4.535) and the peek spots outside (-5.25)
 static constexpr double PaneHalfW=.84,PaneLowY=.98,PaneHighY=2.67;
 static constexpr double ReachM=10.,NearM=.8;
 static constexpr double BehindDot=-.17;   // more than about 100 degrees from where he looks, level: out of any view
 static constexpr double FacingDot=.77;    // the pane point within about 40 degrees of the middle of the view
 static constexpr double GlassFarM=6.;     // his eyes no further than this from the glass
 static constexpr int32 TwicePerNight=2;
 static constexpr double GapSeconds=40*60.; // game seconds between two on one night
 static constexpr double ShowSeconds=1.8,FadeIn=.35,FadeOut=.7,PeakOpacity=.2;

 // Behind him: level distance NearM to ReachM, the level bearing more than BehindDot from his level forward.
 static bool Behind(const FVector& Eye,const FVector& Fwd,const FVector& Body);
 // The mirror image of a point in the glass.
 static FVector Mirror(const FVector& P){return FVector(P.X,P.Y,2*GlassZ-P.Z);}
 // Where the line from the eye to the image crosses the glass; unset unless the eye is inside and the image outside.
 static TOptional<FVector> OnGlass(const FVector& Eye,const FVector& Image);
 // The pane a point on the glass falls in (0 to 5), INDEX_NONE for the wall between and around them.
 static int32 PaneAt(const FVector& OnGlassPt);
 // The whole of it for one body (pure): behind him, both inside, his eyes near the glass and facing it, its reflection in a pane
 // in his view. Out: the image (the mirror point of Body). Why: what held it (static text).
 static bool Reflects(const FVector& Eye,const FVector& Fwd,const FVector& Body,FVector& OutImage,const TCHAR** Why=nullptr);
 // Reflects, and only for a body inside the control room (room.bounds; an invalid room holds nothing): one in the yard, the annex or
 // the corridor, seen through a door or a pane, never shows in the glass.
 static bool ReflectsIn(const FS47Area& Room,const FVector& Eye,const FVector& Fwd,const FVector& Body,FVector& OutImage,const TCHAR** Why=nullptr);
 // The budget (pure): at most TwicePerNight on a night, GapSeconds apart; a new night starts afresh.
 static bool BudgetAllows(int32 Night,int32 LastNight,int32 CountThatNight,double Clock,double LastClock);
 // The shape's opacity At seconds into the moment (0 to PeakOpacity, 0 outside it).
 static double OpacityAt(double At);

 int32 Count() const{return Total;}
 bool Showing() const{return ShowFor>=0;}
 static bool SelfTest(TArray<FString>& Lines);

private:
 US47Main* M=nullptr;
 TUniquePtr<FS47Group> G;
 FS47Node* Card=nullptr;
 UMaterialInstanceDynamic* Mat=nullptr;
 TStrongObjectPtr<UTexture2D> Tex;
 TWeakObjectPtr<AS47Web> BuiltFor;
 bool bBuildFailed=false;
 int32 LastNight=0,NightCount=0,Total=0;
 double LastClock=-1e9,Look=0,ShowFor=-1;
 FVector Follow=FVector::ZeroVector; // the head the moment follows (the nearest body to it each frame, within a stride)
 bool bLost=false;                   // it went out of the reflection (turned to, moved): the shape fades from now
 bool Build();
 bool Gate() const;
 void Gather(TArray<FVector>& Heads,const FVector* ScreenTallChest,const FVector* DoorBodyEye) const;
 void Place(const FVector& Eye,const FVector& Head);
 void Hide();
};
