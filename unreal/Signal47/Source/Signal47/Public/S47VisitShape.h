#pragma once
#include "CoreMinimal.h"

// VISIT-SHAPE-20261117 (Tom's d98 play, night 3 at 02:20: «a small grey runs around outside the door and does not disappear; nothing
// happens to it or me»). A small one's visit at SARO (the director's watcher, observer; the feeder's and the array's) has a shape and
// an end: it comes, keeps to cover and peers in at the windows for a bounded while; looked at long or come close to, it runs (from
// night five the stare rule first freezes it, S47Stare; before that, nights two to four, it runs at once and never hunts); once it
// has run, or its time is up, it leaves: away from the player, cover to cover, never back to peek (FS47RoswellBrain::Leave), and it
// is taken away only out of the player's view (Gone). What it leaves is the night log's line and the event's finding (Finish).
// The big night's night is its own (FS47Happenings::BigOwns): no small one's body comes on it, before or after the fall.
// Pure: no world. FS47RoswellGroup and FS47FreeformDirector hold the facts.
namespace S47VisitShape
{
 // Its own seconds (unheld): a visit's body leaves by then whatever happens, if the director has not let it go first (Duration).
 inline constexpr double VisitMax=150.;
 // Seconds a leaving body is kept off the player's screen, in clear sight, before it is taken away (out of all sight: at once).
 inline constexpr double UnseenHold=1.5;
 // On the player's screen: inside this cone (about sixty degrees off the middle) and this reach, with a clear line to its eyes.
 inline constexpr double ScreenDot=.5,ScreenReach=45.;
 // A body the visit owns (bShaped) leaves once it has run from the player, or its time is up.
 inline bool ShouldLeave(bool bShaped,bool bFled,double Age){return bShaped&&(bFled||!(Age<VisitMax));}
 inline bool OnScreen(const FVector& CamPos,const FVector& CamForward,const FVector& Eye,bool bClearSight)
 {
  const FVector D=Eye-CamPos;const double L=D.Size();
  if(!bClearSight||!FMath::IsFinite(L))return false;
  if(L<1e-3)return true;
  return L<ScreenReach&&FVector::DotProduct(CamForward.GetSafeNormal(),D/L)>ScreenDot;
 }
 inline double Unseen(double Was,bool bOnScreen,double Dt){return bOnScreen?0.:Was+(FMath::IsFinite(Dt)?FMath::Max(0.,Dt):0.);}
 // Seconds of leaving after which it goes once off screen whatever the line of sight (LeaveSoft), and goes whatever (LeaveHard: a
 // body with nowhere left to run must not stand in plain sight for ever).
 inline constexpr double LeaveSoft=20.,LeaveHard=40.;
 // A leaving body is taken away off the player's screen: behind something at once, in the open after UnseenHold, after LeaveSoft
 // at once; after LeaveHard whatever.
 inline bool Gone(bool bOnScreen,bool bClearSight,double UnseenFor,double LeaveAge)
 {
  if(!(LeaveAge<LeaveHard))return true;
  return !bOnScreen&&(!bClearSight||UnseenFor>=UnseenHold||!(LeaveAge<LeaveSoft));
 }
 // One body's leaving as FS47RoswellGroup runs it each unheld tick: bBegin (its time spent, or ShouldLeave) starts it (Began: the
 // owner sends its brain off); from then the seconds off screen and of leaving count, and Gone says when to take it away.
 struct FLeave{bool bLeaving=false;double Unseen=0,Age=0;};
 enum class EStep:uint8{Stay,Began,Gone};
 inline EStep Step(FLeave& L,bool bBegin,bool bOnScreen,bool bClearSight,double Dt)
 {
  if(!L.bLeaving){if(!bBegin)return EStep::Stay;L.bLeaving=true;L.Unseen=L.Age=0;return EStep::Began;}
  const double D=FMath::IsFinite(Dt)?FMath::Max(0.,Dt):0.;
  L.Age+=D;L.Unseen=Unseen(L.Unseen,bOnScreen,D);
  return Gone(bOnScreen,bClearSight,L.Unseen,L.Age)?EStep::Gone:EStep::Stay;
 }
 // Whether a small one's body may come to SARO now: not while the big night is on, nor on its night (FS47Happenings::BigOwns).
 inline bool BodyMay(bool bBigLive,bool bBigOwnsNight){return !bBigLive&&!bBigOwnsNight;}
}
