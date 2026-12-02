#pragma once
#include "CoreMinimal.h"
#include "S47Tension.h"
#include "UObject/WeakObjectPtr.h"

class US47Main;

// GLANCE-20261130 (TOM-1127-21, Tom 27 Nov: «nøkkelscener der spillet tar over kamera og viser noe, enten en snapp zoom mot arrays, zoom
// mot omrisset av skygger på sidene av en vegg, etc, som et ledd for at spillere faktisk får med seg ting og kan veldig øke uro»). The one
// owner of the game taking the view to show the player a thing. A beat whose position is known asks (Request: the point, the kind, why);
// the glance decides whether the view is taken now, and how:
//   Take  a short eased turn onto the point and a push of the field of view (the camera moment, FS47CameraMoment, through the event runner's
//         one camera: S47EventScript::CameraSnap), about 1.5 to 2.6 s in all, the view handed back as smoothly. The player keeps walking.
//   Cue   no turn: a small pulse of the field of view only (bNoTurn), well under a second. The sign once learnt is recognised without help.
//   None  nothing.
// The first TeachTakes of each kind are taught (Take); after that a kind only ever gets the Cue. Takes are budgeted: at most TakesPerNight a
// night, TakeCooldown seconds apart (a cue CueCooldown after anything), and in the tension meter's rest or backstage (S47Tension, the night
// already full) a take becomes a cue, except for a beat the player must feel (S47Tension::MustFeel: the array's turn). A point not in sight
// from where the player is (the array from inside the building, out of the control room) gets the cue only. Refused while driving, in a
// menu, a modal or a held night, while Dale speaks on the walkie, while the camera is held by something else (the cab, a screen, a shot) or
// another camera moment is on, with "Camera moments" off, and with "Head motion and bumps" off (the reduced motion: no take, no pulse).
// What has been taught is kept for the session only (a Continue teaches each kind again, once).
// s47.cam.Glance (1): 0 = as before (nothing asks, nothing is taken).
// DREAD-ARRAY-20261202 (s47.dread.ArrayFaces): DishFaces, a dish found aimed at the station: taught once (one take), then cued.
enum class ES47GlanceKind : uint8 { ArrayTurn, Figure, Peek, DishFaces, Count };
enum class ES47GlanceDo : uint8 { None, Take, Cue };
// TURN-LIGHT-20261201: whether a glance could be given now: Free, Wait (a passing refusal: a menu, Dale speaking, the camera held, one
// just given), Never (none here at all: switched off, Camera moments off, reduced motion, driving).
enum class ES47GlanceReady : uint8 { Free, Wait, Never };

namespace S47Glance
{
 SIGNAL47_API bool On(); // s47.cam.Glance
 SIGNAL47_API const TCHAR* KindName(ES47GlanceKind K);
 SIGNAL47_API const TCHAR* DoName(ES47GlanceDo D);

 inline constexpr int32 TeachTakes=2;        // takes of a kind before it is only cued
 SIGNAL47_API int32 TeachFor(ES47GlanceKind K); // DREAD-ARRAY-20261202: TeachTakes; DishFaces 1
 inline constexpr int32 TakesPerNight=3;     // takes a night at most, every kind together
 inline constexpr double TakeCooldown=120;   // real seconds between two takes
 inline constexpr double CueCooldown=20;     // real seconds from anything to a cue
 inline constexpr double LookGrace=.5;       // seconds after a take ends that a look is still the game's, not the player's

 // What the world is like now: filled by FS47Glance::Request from the game, by the self test by hand.
 struct FIn
 {
  bool bOn=true;          // s47.cam.Glance
  bool bMoments=true;     // "Camera moments"
  bool bReduced=false;    // "Head motion and bumps" off
  bool bDriving=false;
  bool bMenu=false;       // a menu, a modal, a held night (FS47FreeformSession::Held)
  bool bDialogue=false;   // Dale on the walkie
  bool bHeld=false;       // the walker's camera held by something else, or a camera moment on
  bool bInSight=true;     // the point can be seen from where the player is (a turn to it shows it)
  bool bMustFeel=false;   // the night's beat the player must not miss (S47Tension::MustFeel)
  // TURN-LIGHT-20261201 (s47.array.TurnLightShow): the second half of a beat already taken (the light that answers the array's turn,
  // going up half a minute after the dishes swung): neither the take's cooldown, the teaching, tonight's budget nor the meter's rest
  // makes it a cue, and it is not counted; every refusal and the cue's cooldown stand. Its take holds longer (FollowShape).
  bool bFollowUp=false;
  // DREAD-ARRAY-20261202: the caller knows the sign is already learnt (kept in its own save): the cue at most, never a take.
  bool bCueOnly=false;
  int32 Night=1;
  double Now=0;           // real seconds
  S47Tension::EPhase Phase=S47Tension::EPhase::Build;
 };
 // What has been given: tonight's takes, the last take and cue, the takes of each kind so far.
 struct FBook
 {
  int32 Night=-1,TakesTonight=0;
  double LastTake=-1e9,LastAny=-1e9;
 double TakeUntil=-1e9;  // real seconds: the last take's end plus LookGrace (Taking)
  int32 Taught[int32(ES47GlanceKind::Count)]={};
 };
 // Pure: what to do for a glance of kind K now. Why: the reason when it is less than a take (static text).
 SIGNAL47_API ES47GlanceDo Decide(ES47GlanceKind K,const FIn& In,const FBook& B,const TCHAR*& Why);
 // Pure: the book after D was given (a new night clears tonight's count first).
 SIGNAL47_API void Note(ES47GlanceKind K,ES47GlanceDo D,const FIn& In,FBook& B);
 // The shot's numbers for a kind (seconds in, hold, out; field of view as a share of the player's). Pure.
 SIGNAL47_API void TakeShape(ES47GlanceKind K,double& In,double& Hold,double& Out,double& FovK);
 SIGNAL47_API void CueShape(double& In,double& Hold,double& Out,double& FovK);
 // TURN-LIGHT-20261201: a second half's take: the kind's own, held FollowHold (the light's whole climb, within the camera moment's 5 s)
 inline constexpr double FollowHold=3.2;
 SIGNAL47_API void FollowShape(ES47GlanceKind K,double& In,double& Hold,double& Out,double& FovK);
 // TURN-LIGHT-20261201, pure: whether a glance could be given now (Why: the refusal's reason, static text).
 SIGNAL47_API ES47GlanceReady Ready(const FIn& In,const FBook& B,const TCHAR*& Why);
 // Pure: a take is on (or ended under LookGrace ago): the view is the game's, so a look now is not the player's looking.
 SIGNAL47_API bool Taking(const FBook& B,double Now);
 // Pure: a look timer's next value; while the game holds the view it stays where it was (neither rises nor falls).
 inline double HoldLook(double Was,double Next,bool bTaking){return bTaking?Was:Next;}
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

class SIGNAL47_API FS47Glance
{
public:
 // The one glance of this game (made when first asked for; a new game object makes a new one).
 static FS47Glance& Of(US47Main* M);
 // A beat with a known point (three-space metres, as the walker's) asks for the view. bInSight: false when the point is behind walls
 // from where the player is (cue only). The result is what was given (None when refused or when the camera would not start).
 // bFollowUp: the second half of a beat already taken (S47Glance::FIn::bFollowUp).
 // bCueOnly (DREAD-ARRAY-20261202): the cue at most (S47Glance::FIn::bCueOnly).
 ES47GlanceDo Request(const FVector& Target,ES47GlanceKind Kind,const TCHAR* Reason,bool bInSight=true,bool bFollowUp=false,bool bCueOnly=false);
 // TURN-LIGHT-20261201: whether a Request now could be given (S47Glance::Ready on the game as it is). Never with s47.cam.Glance 0.
 ES47GlanceReady Ready(ES47GlanceKind Kind,bool bFollowUp,const TCHAR*& Why) const;
 const S47Glance::FBook& Book() const{return Bk;}
 // A new game or a Continue (FS47FreeformSession::Begin): nothing taught, no takes tonight.
 void Reset(){Bk=S47Glance::FBook();}
 // The game's glance holds the view now (S47Glance::Taking on the one glance, the real clock): the looked-at timers of figure_near, the
 // peek at a window or a door edge and the small ones' glimpse do not advance (GLANCE-20261130, the coordinator's fix: the forced look
 // must not count as the player looking). False with s47.cam.Glance 0 or before any take.
 static bool Taking();
private:
 S47Glance::FIn Gather(ES47GlanceKind Kind,bool bInSight,bool bFollowUp) const;
 TWeakObjectPtr<US47Main> M;
 S47Glance::FBook Bk;
};
