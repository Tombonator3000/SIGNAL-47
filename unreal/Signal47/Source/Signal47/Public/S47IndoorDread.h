#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47RoswellWorld.h"
#include "S47TripoCreature.h"
#include "S47DoorVisit.h"
#include "S47PaleBody.h"
#include "S47TownPeek.h"

class US47Main;
class AS47Web;
class USceneComponent;
struct FS47Cam;
class FS47SaroMoved;
class FS47TakenGlimpse;
class FS47WindowWarn;
class FS47NightOperator;

// Freeform only, and only in their hours (FS47FarmSite::TheirHours): what can happen to a player who is indoors at night.
//
// A small Roswell looks in at a window or round the edge of a door: in the SARO building, control room first, at the
// motel, in town or in the old house. Rare (one
// draw a night), short, no danger. Where it stands is measured from the player's eyes, not listed: the ducked or hidden
// pose must be out of sight behind something real and the raised one in sight, so it comes up from cover, never pops in.
//
// And a room the player got out of the light in can be lit again: days later, on a night's own draw, while they are in
// that room. Always the same way out as the first time (FS47Taken).
class FS47IndoorDread
{
public:
 explicit FS47IndoorDread(US47Main* Main);
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const;

 // FS47Taken: the light went out with the player still here. Three-space feet, where the light first found them.
 void SurvivedFlood(const FVector& At,const FString& Area,int32 Who,const FString& Title);

 // Taken after all: the room's long rest starts over, so one follows the other only after days. HORROR-IDEAS-20261106-10: and a
 // smeared frame on the next film or a picture in the next sleep may be owed (FS47TakenGlimpse).
 void AfterTaken();
 // HORROR-IDEAS-20261106-10: a rest of Seconds was had (FS47FreeformSession::WaitUntil).
 // N-91 (s47.body.Budget): bGlimpse false: the glimpse is left for SleptGlimpse (the waking asks the thin sleep's words between them)
 void Slept(double Seconds,bool bGlimpse=true);
 void SleptGlimpse(double Seconds); // (N-88: and the line about the hair where the head lay, once per taking, in S47FieldSamples.h HairWakeDue)
 int32 HairNightOf() const{return HairNight;}
 void DevHairWake(){HairNight=0;}
 // HORROR-IDEAS-20261106-11: what is not as the player left it in a SARO room (FS47SaroMoved), and -10: the glimpses after a taking
 // (FS47TakenGlimpse). Saved under "moved" and "glimpse".
 FS47SaroMoved* Moved() const{return MovedThings.Get();}
 FS47TakenGlimpse* Glimpse() const{return TakenGlimpse.Get();}
 // FELT-WEEK1-REST-20261114 (7): what stands behind the player shows faintly in the control room's glass (S47WindowWarn.h). Saved under "windowWarn".
 FS47WindowWarn* Warn() const{return WindowWarn.Get();}
 // FELT-0212 slice A (S47NightOperator.h, s47.dread.*): SARO isn't yours: the night operator, the lights failing toward the player and the
 // false relief. Saved under "nightOp".
 FS47NightOperator* NightOp() const{return NightOperator.Get();}
 static constexpr double FloodRestSeconds=3*86400.;
 bool HasFloodRoom() const{return !FloodArea.IsEmpty();}
 double FloodRoomClock() const{return FloodClock;}
 FVector FloodRoomAt() const{return FloodAt;}
 int32 FloodRoomRollDay() const{return FloodRollDay;}
 int32 FloodsSurvived() const{return FloodCount;}

 bool PeekActive() const{return Stage!=EStage::None;}
 // For the field radio: where it is, while it is there.
 TOptional<FVector> PeekEye() const;
 // Tests: read only.
 bool PeekIsWindow() const{return bWindow;}
 double PeekClock() const{return T;}
 double PeekExposure() const{return ExposureNow;}
 FVector PeekHiddenHead() const; // the point of it that shows first, in the pose it starts from
 FVector PeekRaisedHead() const;
 int32 PeekRollDayOf() const{return PeekRollDay;}
 bool PeekDrawnTonight() const{return bPeekTonight;}
 int32 Peeks() const{return PeekCount;}
 int32 SearchesEmpty() const{return EmptyRings;}
 bool PlayerInPeekPlace() const;
 // Developer menu: skip the draw and the wait. The search and every physical rule still apply.
 bool DevPeek();
 // Developer menu: whatever is at a window or a door now is over, at once.
 void DevCancel();
 // ROSWELL-TOWNPEEK-20261124 (S47TownPeek.h, s47.roswell.TownPeek): the same peek at the feed store, the church, the gas station and the
 // motel, at their authored windows (the player inside) and corners (the player outside near it), a glimpse in its own night's draw.
 // Saved: the night the last one came (townPeekNight); a peek under way is not saved, as the indoor one is not.
 int32 TownPeekNightOf() const{return TownPeekNight;}
 // ALIEN-GOALS-20261124 (review): a small one that showed itself at one of the town's places tonight takes the place's glimpse: the town
 // peek waits for another night (and a town peek tonight keeps them from showing: FS47SmallOne::MayShow reads TownPeekNightOf).
 void NoteTownGlimpse(int32 Night){if(Night>TownPeekNight)TownPeekNight=Night;}
 bool TownPeekActive() const{return Stage!=EStage::None&&bTownPeek;}
 const FString& TownPeekSpot() const{return TownSpotId;}
 // F10: at that place (S47TownPeek's id: "feed", "church", "gas", "motel") within the next few seconds, past the night, the hour, the
 // draw and once a night; the player has to be there, and the ground, the quiet and the world's measures still hold. False: Why.
 bool DevTownPeek(const FString& Place,FString& Why);
 // What last held a town peek back, for F10 (S47TownPeek::WhyName, or a spot that the world did not bear out, with each spot's reason).
 // PEEK-SPOTS-20261124: once F10's wait has given up, the reason it gave up on (what the next look says after it, the gates of a natural
 // peek, such as "not a live Freeform night" in a developer's night, is not why F10 found nothing), until the next F10 asks again.
 const FString& TownPeekWhy() const{return TownWant.IsEmpty()&&!TownDevWhy.IsEmpty()?TownDevWhy:TownWhy;}
 static bool SelfTest(TArray<FString>& Lines);

 // SCREEN-TALL-20261117 (Tom, 17 November: «we SHOULD put in a tall one to scare players at random when they look at the PC
 // screen»). At a SARO screen (any terminal on the glass), at night, rarely: the tall one stands at the left edge of the view, in
 // the room behind the desk or out at the window, still, looking at the player. When the player steps back from the screen it is
 // gone, and nothing says it was there (no night log, no record, no sting). ALIEN-VOICES-20261118 (review): a warning hum, the
 // Tall One's own (S47AlienVoice): it comes up ScreenTallLead seconds before the body stands there, from where it will stand, and
 // is gone within about a second after it. A glimpse (the tiers' Glimpse at SARO), not near
 // contact: no chase, no taking, not the night's danger slot. Never night 1, at most once a night, about one night in eight
 // (by the game's seed), only after 20 s at the screen, never during a danger, a scripted scene or the big night's night.
 struct FScreenTallIn
 {
  int32 Seed=0,Night=1,ShownNight=0;
  double Hour=12,AtScreenFor=0; // hour of the day (0 to 24); seconds at the glass this sitting
  bool bAtScreen=false,bQuiet=true,bDanger=false,bBig=false;
 };
 static constexpr float ScreenTallShare=.125f;
 static constexpr double ScreenTallAfter=20.;
 static constexpr double ScreenTallFrom=22.; // night hour it may come from (weeks 1 to 3; the fourth: from dark)
 // Whether tonight is one of its nights (pure, by the seed; never night 1).
 static bool ScreenTallTonight(int32 Seed,int32 Night);
 // Whether it may stand there now (pure): every rule above but where it can stand.
 static bool ScreenTallMay(const FScreenTallIn& In);
 bool ScreenTallShown() const{return bScreenTall;}
 // ALIEN-VOICES-20261118: its chest while it stands there, and through the lead before it does (where it will stand); unset else.
 TOptional<FVector> ScreenTallChest() const;
 static constexpr double ScreenTallLead=1.8;
 bool ScreenTallComing() const{return ScreenLeadLeft>=0;}
 int32 ScreenTallNightOf() const{return ScreenTallNight;}
 // Developer menu: the next sitting at a SARO screen shows it after a few seconds, whatever the night (where it stands still measured).
 void DevScreenTall(){bScreenTallDev=true;ScreenSitFor=0;ScreenSitWait=3;}

 // Something at a shut door (FS47DoorVisit), which shares the body and goes in turn with the rest of this.
 FS47DoorVisit& Door(){return *DoorVisit;}
 bool DoorPressed(const FString& DoorKey){return DoorVisit->Pressed(DoorKey);}
 FString DoorLabel(const FString& DoorKey) const{return DoorVisit->LabelFor(DoorKey);}
 FString DoorKeyOf(const FString& Usable) const{return DoorVisit->DoorKeyOf(Usable);}
 bool DoorQuiet() const{return Quiet();}
 bool DoorActive() const{return DoorVisit->Active();}
 // Act: what a body with clips does there. Without the Pale One the small one stands at the door, as before.
 void ShowDoorBody(const FVector& Feet,double Yaw,bool bWalk,double Clock,ES47Clip Act=ES47Clip::Num);
 bool DoorBodyHasClips() const{return DoorPale.Clips.IsValid();}
 void HideDoorBody();
 bool DoorBodyRendered() const;
private:
 enum class EStage : uint8 { None, Up, Leaving };
 struct FCandidate
 {
  bool bFound=false,bIsWindow=false,bInView=false;
  FVector Feet=FVector::ZeroVector,Cover=FVector::ZeroVector;
  double Score=-10;
 };
 US47Main* M=nullptr;
 TWeakObjectPtr<AS47Web> Scene;
 TWeakObjectPtr<USceneComponent> Root;
 FS47TripoCreature Body,DoorPale;
 bool bDoorPaleTried=false;
 FS47RoswellWorld Sight;
 bool bBodyFailed=false;
 TSharedPtr<FS47DoorVisit> DoorVisit;
 TSharedPtr<FS47SaroMoved> MovedThings;     // HORROR-IDEAS-20261106-11
 TSharedPtr<FS47TakenGlimpse> TakenGlimpse; // HORROR-IDEAS-20261106-10
 TSharedPtr<FS47WindowWarn> WindowWarn;       // FELT-WEEK1-REST-20261114 (7): the shape in the control room's glass (S47WindowWarn.h)
 TSharedPtr<FS47NightOperator> NightOperator; // FELT-0212 slice A (S47NightOperator.h)

 // The peek under way.
 EStage Stage=EStage::None;
 FString PeekArea;
 FVector BasePos=FVector::ZeroVector,Cover=FVector::ZeroVector;
 bool bWindow=false,bSeen=false,bDuckSound=false;
 bool bGlanced=false; // GLANCE-20261130: the glance asked for once this peek (S47Glance.h)
 double Facing=0,T=0,Noticed=0,Withdraw=-1,ExposureNow=0,LeftAt=0;

 // The night's draw for it.
 int32 PeekRollDay=0,PeekCount=0,EmptyRings=0;
 bool bPeekTonight=false,bDevWanted=false;
 double InsideFor=0,PeekWait=0;
 int32 ProbeAt=0,SearchRings=0,EmptyRun=0;
 double RingPause=0;
 // Several empty rounds from one spot: no more searching until the player has moved.
 bool bSearchStopped=false;
 FVector StoppedAt=FVector::ZeroVector;
 FCandidate Best;

 // The room that was lit.
 FString FloodArea,FloodTitle;
 FVector FloodAt=FVector::ZeroVector;
 double FloodClock=0,FloodFor=0;
 int32 FloodWho=0,FloodRollDay=0,FloodCount=0;

 // SCREEN-TALL-20261117: the tall one at the screen's edge.
 TSharedPtr<FS47PaleBody> ScreenTallBody;
 TWeakObjectPtr<AS47Web> ScreenTallScene;
 bool bScreenTall=false,bScreenTallDev=false,bScreenTallFailed=false,bWasAtScreen=false;
 int32 ScreenTallNight=0,ScreenTallTries=0;
 double ScreenSitFor=0,ScreenSitWait=0,ScreenTallClock=0,ScreenTallYaw=0,ScreenTallRetry=0;
 FVector ScreenTallFeet=FVector::ZeroVector;
 double ScreenLeadLeft=-1; // ALIEN-VOICES-20261118: the hum's lead before it stands (seconds left; -1: none under way)
 bool AtSaroScreen() const;
 bool ScreenTallDanger() const;
 bool ScreenTallMustGo() const;
 bool PlaceScreenTall(const FS47Cam& Cam,FVector& OutFeet) const;
 void StepScreenTall(double Dt);
 void ShowScreenTall();
 void HideScreenTall(const TCHAR* Why);
 bool Quiet() const;
 bool BuildBody();
 void StepPeek(double Dt);
 void StepPeekDraw(double Dt);
 void StepFloodRoom(double Dt);
 // ROSWELL-TOWNPEEK-20261124: the town's places (S47TownPeek), after the indoor draw; and the corner's own measure (the head seen at the
 // spot, the body hidden at one of its covers from the eyes now, the step between clear, the ground level between them).
 void StepTownPeek(double Dt);
 // bShoulders (PEEK-SPOTS-20261124, Fit): the head and shoulders in sight at the spot, not the head and the knees. Why: the last reason a
 // measure refused it (static text), for the log.
 bool TryTownCorner(const FS47Cam& Cam,const FVector& At,TConstArrayView<FVector> Covers,FCandidate& Out,bool bShoulders=false,const TCHAR** Why=nullptr) const;
 // PEEK-SPOTS-20261124 (Fit): a window stepped into from beside it: the head and the face seen through it at the spot, the body hidden
 // behind the wall beside it (head, crouched head and middle) a step along the wall (Sides), the step clear and the ground level. A
 // corner's lean, by the window.
 bool TryWindowSide(const FS47Cam& Cam,const FVector& At,TConstArrayView<FVector> Sides,FCandidate& Out,const TCHAR** Why=nullptr) const;
 // A town spot measured in the world now: its table point by the old rules; with Fit, fitted round it as S47TownPeek::FitOn says. The
 // candidate is hidden from the eyes in the pose it starts from (StillHidden). Why: the table point's own reason when it fails.
 bool TownFit(const FS47Cam& Cam,const S47TownPeek::FSpot& S,FCandidate& Out,FString& Why) const;
 // PEEK-SPOTS-20261124 round 2: what the player's eyes see, by the Glimpses/SC03 policy (FS47HighwayUfo::ClearSight): a hidden mesh, a
 // "proxy" node (an interaction box in a doorway), clear glass, what is out of the area and the peek's own body do not stop the line;
 // anything drawn does. Used for a window stepped into from beside it (Fit) and for a town peek under way with Fit on. By: what stopped it.
 bool SeenLine(const FVector& Eye,const FVector& At,FString* By=nullptr) const;
 // The peek under way: SeenLine for a town peek with Fit, else the walker's sight (Sight.ClearSight), as before.
 bool PeekSight(const FVector& Eye,const FVector& At) const;
 FString TownFails,TownDevWhy;        // this search's refusals, spot by spot (the log, F10); why F10's last wait gave up
 bool bTownInside=false;              // the peek under way is at a window spot (the player inside): the notebook says window
 bool bTownPeek=false;                // the peek under way is a town one
 S47TownPeek::EPlace TownPlace=S47TownPeek::EPlace::Num;
 FString TownSpotId,TownWant,TownWhy;   // the spot under way; F10's place; what last held it
 int32 TownPeekNight=0,TownTries=0;
 int32 HairNight=0; // N-88: the taking (its night) the wake-up line about the hair was said for; saved "hairNight"
 double TownNearFor=0,TownRetry=0,TownWantLeft=0,TownHold=0;
 TOptional<S47TownPeek::EPlace> TownAt;
 // The search spread over steps: the spots in order (indices into S47TownPeek::Spots), the next to try, the night it was made on; how long
 // since the place was last looked at (four times a second); what last held it (S47TownPeek::EWhy, 255 none), so it is said only on change.
 TArray<int32> TownOrder;
 int32 TownNext=0,TownSearchNight=0;
 double TownLook=0;
 uint8 TownWhyCode=255;
 void TownTrySpot(bool bForced);
 void SearchStep(const FS47Cam& Cam);
 bool TryWindow(const FS47Cam& Cam,const FVector& At,FCandidate& Out,bool bKnownWindow=false,const TCHAR** Why=nullptr) const;
 bool InSaroBuilding() const;
 bool TryCorner(const FS47Cam& Cam,const FVector& At,FCandidate& Out) const;
 void ScoreOf(const FS47Cam& Cam,FCandidate& C) const;
 TOptional<double> GroundUnder(double X,double Z,double FromY,double ToY) const;
 bool StillHidden(const FS47Cam& Cam,const FCandidate& C) const;
 void StartPeek(const FS47Cam& Cam,const FCandidate& C);
 void Draw();
 void EndPeek();
};
