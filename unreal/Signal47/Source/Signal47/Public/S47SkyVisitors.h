#pragma once

#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Seen.h"
#include "S47OrbAscent.h"
#include "S47Glance.h"

class US47Main;
class FS47StrangeSound;
class UMaterialBillboardComponent;
class FS47FxGlowPool;

// Unreal addition: optional world-space overflights, independent of the comet,
// meteors, star hole and the old three lights along B. No mission or photo quota.
struct FS47SkyVisitorState
{
 bool bEnabled = false;
 int32 Stage = 0;
 double Elapsed = 0, Looking = 0;
 bool Occurred[5] = {}, Observed[5] = {}, Completed[5] = {};
 bool bSecondEarlyPass = false;
 void Begin(const S47J::FObj& Saved, bool bNewNight);
 bool Advance(int32 RequestedStage, double Dt, bool bHeld);
 bool Observe(int32 Visible, double Dt);
 bool OfferEarlyPass();
 S47J::FObj Save() const;
 static double Duration(int32 Stage);
 static int32 Count(int32 Stage);
 static int32 RequiredVisible(int32 Stage);
 static int32 ScheduledStage(double Clock, int32 Chapter, bool bHandoverDone);
 static FVector MapPosition(int32 Stage, int32 Light, double Seconds);
};

// A separate Freeform opportunity: one seeded draw per workday, never a replay
// queue. Absolute session time makes unseen passages and sleep expire naturally.
struct FS47FreeformSkyState
{
 int32 Day=0,Pattern=0,Seed=4701986;
 double Start=0,Elapsed=0,Looking=0;
 bool bChosen=false;
 TArray<FString> ObservedPlaces;
 static constexpr double Duration=240.;
 void Begin(const S47J::FObj& Saved,int32 NewSeed);
 bool Advance(int32 CurrentDay,double Clock);
 bool Active() const { return bChosen&&Elapsed>=0&&Elapsed<Duration; }
 int32 Count() const { return Pattern==2&&Elapsed>100?2:1; }
 FVector Position(int32 Light) const;
 S47J::FObj Save() const;
};

// Tom, 7 November: they come in different formations at regular intervals through the night. High bright points that pass,
// slowly or fast, and now and then go out where they are. Nothing but lights: no hull, no sound, nothing on the ground, and the
// hours and rules for a body are not touched. The schedule is written out, not drawn, so it survives Continue like the low lights'.
enum class ES47SkyForm : uint8 { V, Line, Triangle, Circle, Scatter, Num };
struct FS47SkyFormationState
{
 static constexpr int32 MaxLights=8;
 static constexpr double LateBy=45*60.; // of the clock: still comes this late for something else to finish, then is gone
 double NextClock=-1;
 int32 Passes=0;
 bool bActive=false,bDev=false,bFast=false,bVanish=false;
 ES47SkyForm Form=ES47SkyForm::V;
 int32 Lights=0;
 double Age=0,From=0,LeaveAt=-1,Heading=0,AnchorX=0,AnchorZ=0,Lateral=2400,Height=1700,Looking=0;
 // In a real game's rules (FS47SkyVisitors::FormationTonight): the night these were counted for, and how many it has shown.
 int32 TonightNight=0,TonightShown=0;
 // HIVE-MARK2-20261203 (s47.hive.MarkWorld; TOTAL-PAKKE.md 2.4 H): a line pass on a Hive night laid as the mark (S47HiveMark::EStage;
 // -1 none): three in a row and the fourth dropping forward and down (week 2), coming first with the three behind it (week 3), standing
 // over the player (week 4), a hole in the row (28-29). Not saved: a pass in a Continue's sky is an ordinary one.
 int32 MarkStage=-1;
 void Begin(const S47J::FObj& Saved);
 S47J::FObj Save() const;
 // True when the schedule moved (something to save). A pass slept through or missed is rescheduled, never made up for.
 bool Update(double Clock);
 bool Due(double Clock) const { return !bActive&&NextClock>=0&&Clock>=NextClock&&Clock<=NextClock+LateBy; }
 void StartNatural(double Clock,double X,double Z);
 void StartDev(ES47SkyForm InForm,int32 Pace,double X,double Z,double InHeading,double InLateral,double InHeight);
 // AGENDA-LEAVE-20261125 (S47AlienAgenda::LeaveShowOn): the crew's leaving (Show 1: gather over the array, a fast line out toward the
 // bearing, wink out one by one far off) and their coming back (Show 2: the same the other way round, slow and as a V). X, Z the array's
 // map point, Y the height of the gathering over it, BearingDeg from north, clockwise. 0 is an ordinary pass.
 int32 Show=0;
 bool bFinale=false; // the actual night-30 departure, which resumes at its saved age
 static constexpr int32 ShowLights=7;
 static constexpr double ShowLeaveSeconds=40.,ShowBackSeconds=125.,ShowOut=1500.,ShowUp=750.,ShowFar=24000.,ShowRise=1300.;
 // The leave's beats (seconds): in, gathered, the streak begins, the first light goes out; the coming back has them the other way round.
 static constexpr double LeaveIn=3.,LeaveGathered=14.,LeaveGo=18.,LeaveWink=30.;
 static constexpr double BackWinked=22.,BackHere=92.,BackHold=106.;
 // Total time from gathered to going. Zero selects the ordinary departure's short hold.
 static constexpr double OrdinaryHold=LeaveGo-LeaveGathered;
 double ShowHold=0;
 double GatheredHold() const{return FMath::Max(OrdinaryHold,ShowHold);}
 double ShowAge() const{return Show==1&&Age>LeaveGathered?FMath::Max(LeaveGathered,Age-(GatheredHold()-OrdinaryHold)):Age;}
 bool DepartureStarted() const{return Show==1&&Age>=LeaveGathered+GatheredHold();}
 void StartShow(int32 InShow,double X,double Y,double Z,double BearingDeg);
 // A light's map point and level in a show at T seconds (pure: the self-test asks them). Heading as MapPosition's (Ahead is sin, cos).
 static FVector ShowAt(int32 InShow,int32 Light,int32 Count,double T,double X,double Y,double Z,double InHeading);
 static double ShowLevel(int32 InShow,int32 Light,int32 Count,double T);
 static double HeadingOf(double BearingDeg){return UE_DOUBLE_PI-FMath::DegreesToRadians(BearingDeg);}
 double Seconds() const { return Show==1?ShowLeaveSeconds+GatheredHold()-OrdinaryHold:Show==2?ShowBackSeconds:bFast?24.:95.; }
 bool Finished() const;
 // Map metres (S47SkyVisitors::WorldPosition): a pure function of the saved pass and its age, never of the view.
 FVector MapPosition(int32 Light) const;
 // 0 to 1: its fades, its going out, the leaving when something else starts, and its shimmer.
 double Level(int32 Light) const;
 static FVector2D Slot(ES47SkyForm InForm,int32 Light,int32 Count,double Seconds);
 static const TCHAR* Name(ES47SkyForm InForm);
 // From about half past nine, and on the first night only after midnight; over by half past five.
 static bool Open(double Clock);
 static double NextOpening(double Clock);
};

// Tom, 9 November: the lights a little larger, and twinkling as a far plane or a bright star does low in the night sky: quick and
// uneven in strength, and now and then a touch red, green or blue (chromatic scintillation), most near the horizon and little high
// up. Only the sprite's colour and size: nothing is lit, nothing saved, the paths, sight and observation rules are as they were.
struct FS47SkyGlint
{
 // On every light's sprite, as against before 9 November. Core: a larger sprite is drawn that much dimmer (SizeScale to the power
 // minus Core), so the bright middle grows less than the glow round it: a light with a halo, not a bigger white ball.
 static double SizeScale,Twinkle,Chroma,Core;
 // F10's comparison: drawn as before 9 November (old size, steady) for a few seconds of real time, then by itself as now again.
 static double PlainUntil;
 static void ShowPlain(double Seconds);
 static bool Plain();
 static constexpr double DefaultSize=1.5,DefaultTwinkle=1.,DefaultChroma=1.,DefaultCore=.8;
 // 0 to 1: how much air the light is seen through, by its height above the horizontal (radians).
 static double Strength(double Elevation);
 // Gains on red, green and blue (one on average; their sum is the brightness), and the sprite's size factor. A pure function of
 // time, the light's own number and its height: two lights, or two moments, never twinkle alike.
 static FVector Gains(double Time,int32 Light,double Elevation,double* Size=nullptr);
 // -S47SkyGlint=size,twinkle,chroma,core in a developer's run, to set them from the command line without a build.
 static void ReadCommandLine();

 // D48-20261110 (D46-26, Tom's photograph): the lights read as flat white paper discs. One M_WebGlow sprite was drawn at four times
 // its colour, so all of it but the rim clipped to white, and the field camera's capture keeps no bloom to soften that. Now every
 // light is four sprites on its billboard: a small hot core, a wide dim halo that never clips (its gradient is in the material, so
 // the photograph has it too), and two faint glare streaks across and up that only the brightest show. Low over the horizon the
 // halo is larger and dimmer (haze); each light breathes slowly at its own pace, drifts slowly in colour about its own kind (pale
 // amber, white, faint blue-green), wanders very slowly and now and then jumps a little. All of it pure functions of time and the
 // light's number: no two in step, nothing saved, the paths, sight and observation rules as they were.
 static constexpr int32 Sprites=4; // the billboard's elements: 0 core, 1 halo, 2 glare across, 3 glare up
 static constexpr double CoreK=.55,HaloBase=2.4,HaloHaze=2.6,HaloGainBase=.09,HaloGainHaze=.07,StreakFrom=2.4,StreakOver=1.6;
 // .75 to 1.2: a slow uneven breath (periods of 3 to 9 s), one on average.
 static double Breath(double Time,int32 Light);
 // Base with a slow tint on it (a cycle of 20 to 40 s): a touch warmer, then cooler, never far from Base, Base on average.
 static FLinearColor Tint(double Time,int32 Light,const FLinearColor& Base);
 // The drawn place against the true one: an offset across and up as a share of the distance. Ordinarily within .0015 (a tenth
 // of a degree), and once in half a minute or so a quick jump to .005 for under half a second. bJump: in a jump now.
 static FVector2D Wander(double Time,int32 Light,bool* bJump=nullptr);
 // The halo's and the streaks' size factors on the core's half-size, and their colour gains on the light's hue, by the air seen
 // through (Haze, Strength(Elevation)) and the core's power (its old colour multiplier, Level x 4 x Boost). The halo's gain times
 // the power stays under one: it never clips, in the eye or in the field camera.
 static void Looks(double Haze,double Power,double& HaloK,double& HaloGain,double& StreakK,double& StreakGain);
};

// SELF-TURN-SIGN-20261124 (Tom, night 1: «I didn't see the antennas that turned by themselves either; should the light then come down from
// the sky?»; s47.array.SelfTurnSign, 1 on, 0 as before): when the array turns by itself (00:41 on night 1, FS47Happenings::TurnFirstArray)
// a light answers it low in the sky on the same bearing from SARO: Range metres out along the bearing, high enough to stand SkyEl degrees up
// from SARO's yard (seen higher from the road south of the station), faint and pulsing for HangSeconds, then straight up and out with the
// low lights' climb, whoosh and boom (FS47OrbAscent). One light on the first of the nine points; never a word about what it is; nothing
// saved, no attention, no trace, no danger: the danger tiers and the taking gate are untouched. Once per turn. Pure parts here.
namespace S47SelfTurnSign
{
 SIGNAL47_API bool On();
 inline constexpr double Range=3000.,HangSeconds=30.,FadeIn=3.,PulsePeriod=2.4,LateHours=.25;
 // Degrees up from SARO: the dishes' elevation plus two, held between four and eight.
 inline double SkyEl(double DishEl){return FMath::Clamp((FMath::IsFinite(DishEl)?DishEl:4.)+2.,4.,8.);}
 // Road-local metres (x east, z south) Range out from SARO along Az (degrees from north, clockwise).
 inline FVector2D At(double SaroX,double SaroZ,double Az){const double R=FMath::DegreesToRadians(Az);return FVector2D(SaroX+FMath::Sin(R)*Range,SaroZ-FMath::Cos(R)*Range);}
 // Metres over SARO's eye for SkyEl at Range.
 inline double Height(double DishEl){return Range*FMath::Tan(FMath::DegreesToRadians(SkyEl(DishEl)));}
 // 0..1 while it hangs: in over FadeIn, a faint slow pulse (0.6 to 1); 0 before.
 inline double Level(double Age){if(!(Age>=0))return 0.;const double In=FMath::Clamp(Age/FadeIn,0.,1.);return In*(.8+.2*FMath::Sin(2.*UE_DOUBLE_PI*Age/PulsePeriod));}
 // Whether the sign is due now: on, from the turn's hour (night hours: 24.68 is 00:41) for LateHours, not shown yet, not slept through, and
 // nothing else holding the night (a danger, an unease, the big night: Busy).
 inline bool Due(bool bOn,double Hour,double TurnHour,bool bDone,bool bJumped,bool bBusy){return bOn&&FMath::IsFinite(Hour)&&Hour>=TurnHour&&Hour<TurnHour+LateHours&&!bDone&&!bJumped&&!bBusy;}
 // TURN-LIGHT-20261201 (Tom 1 Dec, night 1 of 0.9.234: «Det var bare flaks at jeg så lyset stige opp mot himmelen da alle arrayene snudde
 // første natt»; s47.array.TurnLightShow, 1 on, 0 exactly as before). The light's climb was a 2.2 s rise of some 130 m, three kilometres
 // out, at second 30, on a bearing the player is seldom facing: the glance had shown the dishes at second 1 and was long over. Now the
 // climb waits for the player (the light keeps hanging and pulsing past HangSeconds until it can be seen from where he stands: out in the
 // yard, or inside SARO through a window that faces it, the building being the "saro" area; at most WaitMax more), and while the glance
 // is held back by something passing (a menu, Dale speaking, the camera held, a glance just given: ES47GlanceReady::Wait). Then the glance
 // takes the view to it as the second half of the array's turn (FS47Glance::Request, bFollowUp: no cooldown, teaching or budget makes it
 // a cue, nothing counted, held through the climb: S47Glance::FollowShape), aimed AimAt seconds up its climb, and the climb starts as the
 // view arrives, ClimbK times as long (higher, the same pace), its whoosh and boom as before. Already in the picture, or no glance here at
 // all (switched off, Camera moments off, reduced motion, driving): the climb at once. The sight is traced every SightEvery seconds.
 SIGNAL47_API bool ShowOn();
 inline constexpr double WaitMax=120.,ClimbK=2.,AimAt=1.5,SightEvery=.25;
 // Pure: whether the climb starts now (the hang is over and the light can be seen from here, or the wait is spent). bShow false: at the hang's end.
 inline bool ClimbNow(bool bShow,double Age,bool bSight){return FMath::IsFinite(Age)&&Age>=HangSeconds&&(!bShow||bSight||Age>=HangSeconds+WaitMax);}
 // Pure: what the hanging light does now. Wait (keep hanging), Go (climb now, no glance), Glance (take the view to it, climb as it arrives;
 // a glance that does not start after all is a Wait until the wait is spent). bInPicture: on the screen now with a clear line.
 enum class EClimb : uint8 { Wait, Go, Glance };
 inline EClimb ClimbNext(bool bShow,double Age,bool bSight,bool bInPicture,ES47GlanceReady Ready)
 {
  if(!FMath::IsFinite(Age)||Age<HangSeconds)return EClimb::Wait;
  if(!bShow)return EClimb::Go;
  const bool bSpent=Age>=HangSeconds+WaitMax;
  if(!bSight)return bSpent?EClimb::Go:EClimb::Wait;
  if(bInPicture||Ready==ES47GlanceReady::Never)return EClimb::Go;
  if(Ready==ES47GlanceReady::Wait)return bSpent?EClimb::Go:EClimb::Wait;
  return EClimb::Glance;
 }
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}

class FS47SkyVisitors
{
public:
 explicit FS47SkyVisitors(US47Main* InM);
 ~FS47SkyVisitors();
 void Begin(const S47J::FObj& Saved = nullptr, bool bNewNight = false);
 void Step(double Dt);
 void BeginFreeform(const S47J::FObj& Saved);
 bool StepFinaleTest(); // true on the frame that changes the session through OpenSave
 void StopFreeform();
 S47J::FObj SaveFreeform() const;
 S47J::FObj Save() const { return State.Save(); }
 const FS47SkyVisitorState& Data() const { return State; }
 static FVector WorldPosition(const FVector& MapPoint, const FString& Area);
 // Export meshes use a dedicated visibility trace. Transparent glass and hidden
 // area copies do not conceal a light; an opaque roof, wall or mesa does.
 bool ClearLine(const FVector& Eye, const FVector& At) const;
 static bool SelfTest(TArray<FString>& Lines);
 // F10 is an ephemeral visual preview, separate from the CLI natural-state contract.
 // Repeating a stage restarts only the preview; zero returns to the natural sky.
 void DevStage(int32 Stage);
 // F10 too: one formation now, ahead of the player and high enough to read. Pace 0 slow, 1 fast, 2 slow and it goes out.
 // Nothing saved, no observation, the night's own schedule untouched. False: nowhere to show it from here.
 // Lateral and Height (map metres) place it lower or higher in the view: the default is about twenty degrees up.
 bool DevFormation(ES47SkyForm Form,int32 Pace,double Lateral=2600.,double Height=950.);
 void DevFormationStop();
 // AGENDA-LEAVE-20261125 (S47AlienAgenda::LeaveShowOn): the crew's leaving (S47AlienAgenda::EShow::Leave) or coming back (Back) over SARO's
 // array now, from SARO or the road. bDev (F10): whatever the night and the switches, nothing kept; else the night's own, kept once
 // (LeftNight, ReturnedNight, saved). False: not out where it can be seen from (the area), or a show already up. OutAim: the first light.
 bool StartAgendaShow(int32 InShow,bool bDev,FVector* OutAim=nullptr);
 double LeaveBearingNow(bool bFreeze=true); // bFreeze false (F10): chosen the same way but not kept
 // The lone high track, the night's 22 percent, now and from where you stand. Only time is asked of it. False: not outdoors in Freeform.
 bool DevHighTrack();
 bool HighTrackOn() const { return FreeformState.Active(); }
 // AGENDA2-EYES-AWAY-20261124 (F10 "Low lights (orbs)"): one of the crew's eyes out on the land now, at the nearest place that fits
 // within sight of the player (S47AlienAgenda::EyesAwayFits), sweeping. Nothing saved, no trace, the night's own untouched. False:
 // not in Freeform out of doors.
 bool DevEyesAway();
 // ORB-FLASH-20261124 (F10 "Going up now, with its bang and flash"): the same, three seconds before it climbs out (s47.orb.AscentSound,
 // AscentFlash): the whoosh, the boom and the flash at the nearest place in sight, for pictures.
 bool DevEyesAwayLeave();
 bool EyesAwayOn() const { return Away.bOn; }
 // ORB-PHOTO-20261125 (S47OrbPhoto, s47.orb.PhotoClaim): the eyes away as the camera's subject: where its point is drawn now (three's
 // metres), whether it is closing on the player (S47OrbPhoto::Coming) and the clock it came at (one claim a sighting). False: none
 // shown now, or an F10 one (nothing of those is kept).
 bool AwayPhoto(FVector& OutAt, bool& bOutComing, double& OutStart) const;
 // SELF-TURN-SIGN-20261124: the light that answers the array's own turn, on Az (from SARO) with the dishes at El. Indoors: the player was
 // in a building when it began (for the log). False: switched off, not in Freeform, or nowhere it could be drawn from here (the log says so).
 bool StartSelfTurnSign(double Az,double El,bool bIndoors);
 bool SelfTurnSignOn() const { return Sign.bOn; }
 const FS47SkyFormationState& FormationData() const { return Formation; }
 int32 AgendaLeftNight() const { return LeftNight; } // FINALE-20261201: the night the crew's leaving was shown (saved)
 // What is actually drawn: the registered, visible points' places, in three's metres.
 TArray<FVector> ShownPoints() const;
 // The same points' sprite colours as drawn this frame, for F10's measurements.
 TArray<FLinearColor> ShownColors() const;
 void TestFormationAge(double Age) { Formation.Age=Age; }
 void TestFormationQuiet(double Clock) { if(!Formation.bDev)Formation.bActive=false; Formation.NextClock=Clock+20*3600.; HidePoints(); }
 static FVector MapPoint(const FVector& World, const FString& Area);
private:
 US47Main* M = nullptr;
 FS47SkyVisitorState State;
 FS47FreeformSkyState FreeformState;
 bool bFreeform=false;
 void StepFreeform(double Dt);
 FS47SkyVisitorState Preview;
 FString PreviewArea;
 FVector PreviewShift=FVector::ZeroVector; // Freeform: the preview's track, moved to where this player can see it
 FS47SkyFormationState Formation;
 int32 FinaleWaitSaid=0; // FINALE-20261201: the night the leaving was last said to wait for the player at SARO (the log, once)
 int32 LeftNight=0; // ALIEN-AGENDA-20261124: the night the lights left on (StepFormation), once a night
 int32 ReturnedNight=0; // AGENDA2-20261124: the night the lights came back on (StepFormation: 36, 64, ...), once a night
 // AGENDA-LEAVE-20261125: both saved ("agendaLeft", "agendaBack") so each show is once a save; the receiver's burst once a show
 bool bShowBurst=false,bRestoreFinaleDishes=false;
 // N-79 (s47.tension.LeaveYours): the leaving's bearing, chosen at the first use and kept (saved "leaveDeg"; -1 none yet), so that Continue and
 // the coming back (night 36) go the same way. LeaveBearingNow reads the cvar and the follow log; StartAgendaShow and the finale use it.
 double LeaveDeg=-1.;
 // (public: F10 reads what the show used)
 int32 PlainLeftNight=0,PlainReturnedNight=0; // s47.alien.AgendaLeaveShow 0: AGENDA2-20261124's plain passes, once a session, not saved
 // AGENDA2-EYES-AWAY-20261124: one of the low lights seen away from SARO (S47AlienAgenda::EyesAwayNight), on the first of the nine points.
 // Saved: the night one was last shown and the night one is owed to ("eyesShown", "eyesOwed"); the sighting itself is not.
 struct FAway
 {
  bool bOn=false,bDev=false,bSeen=false;
  double Age=0,Flee=-1,Looking=0,Wait=0,X=0,Z=0,Heading=0;
  int32 Night=0,ShownNight=0,OwedNight=0,CheckedNight=0;
  FString Place;
  // ORB-PHOTO-20261125: the clock it came at, how fast it closes on the player (m/s, smoothed), going up or fleeing, drawn this frame
  double StartClock=0,PrevDist=-1,Closing=0;
  bool bLeaving=false,bDrawn=false;
 } Away;
 TUniquePtr<FS47StrangeSound> AwaySound;
 // ORB-ASCENT-20261124: its going up heard (startled, or at its end: a climb in place of the fade)
 FS47OrbAscent AwayAscent;
 bool bAwayAscending=false;
 bool StepEyesAway(double Dt,const FString& Area,bool bOutdoor);
 // SELF-TURN-SIGN-20261124: the sign's light while it is up (the first point, the eyes away wait), and its own climb
 // (ClimbAt: the age its climb starts at, -1 while it still waits for the player; SightAt, bSight: the last sight trace's age and answer,
 // TURN-LIGHT-20261201)
 struct FSign{bool bOn=false,bSeen=false,bAscending=false,bIndoors=false;double Age=0,Looking=0,X=0,Z=0,Y=0,Az=0,El=0,FromSaro=0,ClimbAt=-1,SightAt=-1;bool bSight=false;};
 FSign Sign;
 FS47OrbAscent SignAscent;
 bool StepSign(double Dt,const FString& Area,bool bOutdoor);
 void EndSign();
 bool StartEyesAway(bool bDev);
 void EndEyesAway();
 void StepFormation(double Dt);
 bool FormationTonight(double Clock);
 void DrawFormation(double Dt,const FString& Area);
 bool FormationQuiet() const;
 double DevBoost() const;
 // One stage's track on the points. Fade and Count for the observation that follows it in Story.
 void DrawTrack(const FS47SkyVisitorState& Track,const FVector& Shift,double Boost,double& Fade,int32& Count);
 TArray<TWeakObjectPtr<UMaterialBillboardComponent>> Points;
 // FX-LIFT-SKY-20261125 (s47.fx.SkyGlow, S47FxLift.h): an NS_S47_Glow on each point as drawn this frame, read back from its sprite
 // at the end of Step (whatever drew it), and the sprite's halo and glare colours as the lift last wrote them (so they are lowered once)
 TUniquePtr<FS47FxGlowPool> Lift;
 TArray<FLinearColor> LiftWrote;
 void LiftSync();
 // SKY-FX-20261115: the formation's low drone, heard only when it passes low enough (S47StrangeLight, Sky).
 TUniquePtr<FS47StrangeSound> FormationSound;
 bool bBuilt = false;
 double ObservationStep = 0;
 int32 TestStage = 0;
 bool bContract = false, bContractDone = false;
 int32 ContractPhase = 0, ContractChecks = 0;
 double ContractTime = 0, ContractSince = 0, HeldTime = 0;
 FString ContractRoot;
 void Build();
 const FS47SkyVisitorState& ActiveState() const { return Preview.bEnabled ? Preview : State; }
 void HidePoints();
 void ClearPreview();
 void Hide();
 int32 RequestedStage() const;
 void RecordObservation(int32 Visible);
 void ControlTest(double Dt);
 bool Check(bool Good, const FString& What);
};
