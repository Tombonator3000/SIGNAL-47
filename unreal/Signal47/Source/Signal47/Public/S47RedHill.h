#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47EarlyJN.h"

// SCEN-REDHILL-20261122 (ALIEN_SCENARIOS_20261121, scenario M «Åsen med det røde lyset»; DECISIONS, Tom 21 November: one scenario for
// each of them, J to N after night 30, the player unarmed). The tall hovering figure with the rust-red face, the leaf collar and the wide
// green skirt (Tom's Tripo figure: the static prop glimpse_flatwoods, S47Tripo5), on the high ground east of the Baca lease (the bench
// under the east rim; on some games Saucer Rock or the cairn on the rise), nights 35 to 45, from ten at night to three. A random site
// visit on the seed's nights, built of what is there: the happenings' props and their lamps (a red glow at its face, a red point on the
// ridge, a stripe of dead grass), two local fog volumes, the camera's own grade, the strain's breath and dark edge (FS47Stress), the
// legs' weight (AS47Walker::MoveScale), the flashlight's sag, the counter (FS47Happenings::DoseAt), the night's danger count, FS47Taken
// (the Ridge taker: lifted in a red light, an hour and a half to two and a half) asked through its gate, the night log and the attention.
// What the player meets, in order:
//   1 forewarning  from night 35 Dale on the walkie: something red on the ridge. From SARO's yard, the road or anywhere out of doors a
//                  red point on the high ground, pulsing like a heartbeat (lub-dub, two seconds apart): the far point (FarApparent).
//   2 the trace    from ten on its night a straight stripe of dead grass and dead insects runs up the slope to the top (StripeSegAt):
//                  found with the lamp by night or plainly by day for two days after (GROUND).
//   3 the meeting  within AppearM of the top it is there: the figure going slowly round the top (OrbitFor) without touching the ground,
//                  its red face lighting the mist, the mist thicker the nearer the player comes. Every SweepEvery seconds it stops and
//                  turns its collar and its light to the player; while it looks at them the colour goes out of the picture.
//   4 choices      go on up: in the mist the sickness rises (the picture yellows and greys, the breath, the edges, heavy legs, the pulse
//                  quicker), the collar close in the finder (SHAPE); out of it within FaintSeconds or they go down (a 1.5 s warning:
//                  the light holds, a low tone), 20 to 40 minutes gone, counted as the night's danger. Stop at the foot and photograph:
//                  the outline only (SHAPE). The counter held up near the top: it climbs slowly and evenly (GEIGER). The lamp in the
//                  mist sags; only the red light is left (LAMP). Go down: the mist does not follow, the sickness passes. Stand in the
//                  mist's middle (CoreM) for CoreSeconds: a 1.5 s warning, then taken (FS47Taken::Gate and the night's danger
//                  permitting; otherwise it goes on round).
//   5 consequences the night's records (redhill_*_d<N>), the night log's lines, the attention (into the mist, the faint), the lost time,
//                  FS47Taken's own record; the counter reads the top for a day and a half after (SourceK); the stripe by daylight.
// SCEN-DOSSIER-JN-20261122: the evidence boxes are records here (their keys name the box) and go in the dossier's own kind for it, the
// tall one in the red mist (S47Dossier::EKind::RedMist: SHAPE, GROUND, LAMP, GEIGER; the camera's claim is strange.redmist).
// SCEN-JN-EARLY-20261122 (Tom 22 November, s47.scen.EarlyJN 1): also two or three of week two's nights (8 to 14), the seed's, shared with
// J's and never where one of A to I is (the cairn man's nights when it is at the cairn: S47EarlyJN.h). There it is harmless but for what it
// always is (the colour going while it looks, the mist's sickness and the faint as the night's one danger); the middle never takes anybody
// before night 22 (it goes on round). After night 30 as before.
// s47.scen.RedHill (1): 0 the scenario never runs, exactly as before. s47.scen.RedHillNausea (1): 0 no sickness filter on the picture,
// the breath and dark edges (the warnings' too: they keep the held light and the low tone) or the legs; the colour going while it
// looks at the player is its look and stays (the rule and its time still run). Pure: no world. FS47Happenings (S47RedHillPlay.cpp)
// measures, draws and keeps; -S47RedHillTest (S47RedHillTest.cpp) forces night 36 and walks it with pictures.
class SIGNAL47_API FS47RedHill
{
public:
 static constexpr int32 FirstNight=35,LastNight=45;
 static constexpr double FromHour=22.,UntilHour=27.;        // night hours (FS47Happenings::NightHour: 24 is midnight): 22:00 to 03:00
 static constexpr float NightShare=.4f;                     // of the open nights, about this many are its (and one of 35 to 37 always)
 static constexpr double AppearM=600,LeaveM=690;            // the meeting within this of the top; it goes past LeaveM (no flicker)
 static constexpr double FarMinM=600,FarMaxM=900;           // the far point drawn no further off than FarMaxM, on the top's bearing
 static constexpr double TopUpM=7;                          // the far point this high over the top
 static constexpr double FogM=36,CoreM=5;                   // the mist's reach round the top, and its middle
 static constexpr double FaintSeconds=40,WarnSeconds=1.5,RecoverRate=2; // in the mist this long: down; the warning before; out of it
 static constexpr double CoreSeconds=9;                     // in the middle this long: the warning, then taken (gate permitting)
 static constexpr double PulseSeconds=2,PulseFastSeconds=.9;// the light's beat, calm and at the worst of the sickness
 static constexpr double OrbitSeconds=46,SweepEvery=12,SweepTurn=1.1,SweepHold=3.4,FirstSweep=4;
 static constexpr double ColourM=90,FootM=60,CloseM=16,SeenM=600;
 static constexpr double ShapeSeconds=1,LampSeconds=3,GeigerSeconds=3,GeigerNearM=30,GeigerReads=.08,GeigerR0=14,FarSeenSeconds=1.5;
 static constexpr double FaintMinMinutes=20,FaintMaxMinutes=40;
 static constexpr double StripeFromM=12,StripeSegM=10,StripeDays=2;
 static constexpr int32 StripeSegs=6;
 static constexpr double HoverM=.35,BobM=.22;               // over the ground (the model's own hem is S47Tripo5::HoverM over its pivot)
 // What is drawn (S47Happenings' props rh_glow, rh_far, rh_stripe<n>).
 static constexpr uint32 RedHex=0xff2a12;
 static constexpr double GlowBallM=.32,FarBallM=2.2,FaceUpM=2.55,FaceOutM=.45;
 static constexpr float GlowPower=70.f,FarPower=140.f,LampLumens=42000.f,LampRadiusCm=3600.f;
 static const TCHAR* const Places[3];
 static bool Enabled(); // s47.scen.RedHill
 static bool Nausea();  // s47.scen.RedHillNausea
 static FString PlaceFor(int32 Seed);
 static double OrbitFor(const FString& PlaceId); // the radius it goes round at: clear of the rock's cap and the cairn's stones
 // Its nights' window: FirstNight to LastNight, and with s47.scen.EarlyJN week two as well (bEarly: either mode, for the self-test).
 static bool NightOpen(int32 Night){return NightOpen(Night,S47EarlyJN::Early());}
 static bool NightOpen(int32 Night,bool bEarly){return (Night>=FirstNight&&Night<=LastNight)||(bEarly&&S47EarlyJN::InWeek(ES47Jn::RedHill,Night));}
 static bool HourOpen(double NightHour){return NightHour>=FromHour&&NightHour<UntilHour;}
 // The seed's NightShare of 35 to 45, always one of 35 to 37; in week two (bEarly) S47EarlyJN's of it.
 static bool ItsNight(int32 Seed,int32 Night){return ItsNight(Seed,Night,S47EarlyJN::Early());}
 static bool ItsNight(int32 Seed,int32 Night,bool bEarly);
 // The heartbeat: a strong beat and a weaker one after it, Phase 0 to 1 of the period; never quite dark (.12).
 static double PulseK(double Phase);
 static double Period(double Sick){return FMath::Lerp(PulseSeconds,PulseFastSeconds,FMath::Clamp(Sick,0.,1.));}
 // The far point: on the line from the player to the top, the top itself when nearer than FarMaxM; Frac the share of the real distance.
 static FVector2D FarApparent(const FVector2D& Player,const FVector2D& Top,double& OutFrac);
 // The stripe: a straight line from the top down toward the way the player comes (SARO's side, the seed's few degrees off it).
 static FVector2D StripeDir(int32 Seed,const FVector2D& Top);
 static FVector2D StripeSegAt(int32 Seed,const FVector2D& Top,int32 Seg);
 static bool StripeShown(int32 StripeNight,int32 Night,double Hour);
 // The tilt that lays a segment on its slope: turns the level way From to To (three-space, y up) up or down to the way itself.
 static FQuat SlopeTilt(const FVector& From,const FVector& To);
 // The counter's source at the top: rising slowly and evenly while it is there, then what it left, halving every 12 hours, none after 36.
 static float SourceK(bool bUpNow,double UpFor,int32 MetNight,int32 Night,double Hour);
 // Where it is, round the top (road-local offset), at an angle; and a little up and down as it hovers.
 static FVector2D OrbitAt(double Angle,double Radius){return FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*Radius;}
 static double BobAt(double T){return HoverM+BobM*FMath::Sin(T*1.3);}
 // A patch of the stripe (local to its segment: x across, z along it, y up), for S47Happenings' builder.
 struct FPatch{FVector At=FVector::ZeroVector;FVector Size=FVector(1);double Yaw=0;uint32 Colour=0;bool bBall=false;};
 static TArray<FPatch> StripeParts(int32 Seg);

 enum class EPhase : uint8 { Off, Waiting, Far, Up, Done };
 static const TCHAR* PhaseName(EPhase P);
 enum class EEnd : uint8 { None, Hour, Faint, Taken, Spared, Ground, Left, Indoors };
 static const TCHAR* EndName(EEnd E);
 struct FIn
 {
  int32 Seed=0,Night=0;double Hour=0;
  bool bLive=false;          // the night's rules are live (a real game, or the test), not the first shift
  bool bForced=false;        // the test's or F10's: its night whatever the draw and the night's number
  double TopM=1e9;           // road metres from the player to the top
  FVector2D Player=FVector2D(1e9,1e9); // the player, road-local metres from the top
  bool bOutside=false;       // on foot out of doors or in the truck (not under a roof)
  bool bOnFoot=false;        // on foot (the mist is breathed only on foot)
  bool bGroundFree=true;     // nothing else holds the ground (no happening under way, no taking, no week's case)
  bool bTierOk=false;        // the night's tier where the player is allows a full meeting (S47NightTiers::AllowsAt)
  bool bFarSeen=false;       // the far point is seen now (in view, nothing between)
  bool bSeen=false;          // the figure is seen now (in view, its own light, nothing between)
  double FigureM=1e9;        // metres from the player to the figure
  bool bFinder=false;        // the camera is raised to the eye
  bool bLamp=false;          // the flashlight is lit
  bool bGeiger=false;        // the counter is out (held up, or up by itself)
  double GeigerDose=0;       // what it reads (GeigerReads or more counts: it climbs)
  bool bDangerOk=false;      // the night's danger count has room
  bool bTakeOk=false;        // FS47Taken::Gate lets a taking begin now (asked only when it is due: TakeDue)
 double SeenK=1;            // SNEAK-STAGED-20261202: how plainly it makes the player out (S47Sneak::ScenSeen; 1 as before): its look's
                            // reach (ColourFor) and the middle's count (at that pace) take it; the mist's sickness does not
 };
 struct FOut
 {
  bool bStripeLaid=false;    // once a night at ten: the stripe is laid tonight
  bool bFar=false;           // the far point is drawn now; lit (the beat's peaks) when bFarLit
  bool bFarLit=false;
  bool bFarSeenNow=false;    // once a night: the far point seen
  bool bAppear=false;        // once a time: the figure, its light and the mist are there
  bool bSeenNow=false;       // once a night: the figure seen
  bool bShapeFoot=false;     // once a night: the outline through the finder from the foot (FootM or more)
  bool bShapeClose=false;    // once a night: the collar through the finder (within CloseM)
  bool bFogIn=false;         // once a night: into the mist
  bool bLampNow=false;       // once a night: the lamp in the mist (LAMP)
  bool bGeigerNow=false;     // once a night: the counter near the top (GEIGER)
  bool bThump=false;         // a beat of the light now (its sound)
  bool bWarn=false;          // the 1.5 s warning begins (WarnKind 1 the faint, 2 the taking); bWarnOff: walked out of it in time
  int32 WarnKind=0;
  bool bWarnOff=false;
  bool bFaint=false;         // once: they go down (the caller fades, spends FaintMinutes and keeps the record)
  bool bTake=false;          // once: taken (the caller takes with FS47Taken::TakeNow(Ridge), the gate asked)
  bool bLetBe=false;         // once a night: the taking was due and not allowed; it goes on round
  EEnd End=EEnd::None;       // once: the meeting is over, and why
  double Pulse=0;            // the light, 0 to 1 (steady at 1 through a warning)
  double Fog=0;              // the mist's thickness, 0 to 1
  double Sick=0;             // the sickness, 0 to 1 (time in the mist over FaintSeconds)
  double Desat=0;            // the colour gone out of the picture, 0 to 1
 bool bPassedOver=false;    // SNEAK-STAGED-20261202: once a turn: it turned its light to the player and did not make them out (low and dark)
 };
 FOut Step(double Dt,const FIn& In);
 EPhase Phase() const{return P;}
 bool Up() const{return bUp;}
 bool Warning() const{return Warn!=0;}
 int32 WarnKind() const{return Warn;}
 // The taking's gate is asked only now: the warning of the middle is about to end.
 bool TakeDue(double Dt) const{return Warn==2&&WarnLeft-FMath::Max(0.,Dt)<=0;}
 double Angle() const{return Orbit;}
 double OrbitWay() const{return OrbitDir;} // +1 or -1: the way round it goes tonight
 double BeatPhase() const{return Beat;}   // where in its beat the light is (PulseK of it: how lit)
 double ColourGone() const{return Colour;} // the colour out of the picture now, 0 to 1
 double FaceK() const{return Face;}
 double UpFor() const{return UpT;}
 double Dose() const{return SickT;}
 double Age() const{return AgeT;}
 int32 Seen() const{return SeenCount;}
 int32 StripeNight() const{return StripeN;}
 int32 MetNight() const{return MetN;}
 int32 DoneNight() const{return DoneN;}
 int32 FaintNight() const{return FaintN;}
 int32 TakenNight() const{return TakenN;}
 int32 SparedNight() const{return SparedN;}
 int32 FarNight() const{return FarN;}
 // F10 and the test: the stripe laid on this night (as ten o'clock would).
 void LayStripe(int32 Night){StripeN=Night;}
 S47J::FObj Save() const;
 void Load(const S47J::FObj& O);
 void Reset(){*this=FS47RedHill();}
 // What the player keeps (no kind named, nothing explained; the clock as "23:10").
 static FString PlaceWords(const FString& PlaceId);
 static FString DaleLine(const FString& PlaceId);
 static FString FarRecord(const FString& Clock,const FString& PlaceId);
 static FString StripeRecord(const FString& Clock);
 static FString MorningRecord(const FString& Clock);
 static FString SeenRecord(const FString& Clock,const FString& PlaceId);
 static FString ShapeFootRecord(const FString& Clock);
 static FString CollarRecord(const FString& Clock);
 static FString GeigerRecord(const FString& Clock);
 static FString LampRecord(const FString& Clock);
 static FString FaintRecord(const FString& Clock,const FString& WokeClock,int32 Minutes);
 static FString SparedRecord(const FString& Clock);
 static FString LetBeRecord(const FString& Clock);
 static FString NightLogLine(int32 What,const FString& Clock); // 0 the far point, 1 into the mist, 2 the faint, 3 let be
 static bool Plain(const FString& Text);
 // SNEAK-STAGED-20261202: the reach of its colour-draining look by FIn::SeenK (S47Sneak::ScenNearM; 1: ColourM to the bit).
 static double ColourFor(double SeenK);
 static bool SelfTest(TArray<FString>& Lines);
private:
 EPhase P=EPhase::Off;
 int32 StepNight=0,SeenCount=0,StripeN=0,MetN=0,DoneN=0,FaintN=0,TakenN=0,SparedN=0,FarN=0,Warn=0;
 double AgeT=0,UpT=0,SickT=0,CoreT=0,WarnLeft=0,Orbit=0,Face=0,SweepT=0,Colour=0,Beat=0,FarSeenT=0,ShapeFootT=0,ShapeCloseT=0,LampT=0,GeigerT=0;
 bool bPassedTurn=false; // SNEAK-STAGED: told once a turn
 bool bUp=false,bSeenTonight=false,bFootTonight=false,bCloseTonight=false,bFogTonight=false,bLampTonight=false,bGeigerTonight=false,bLetBeTonight=false;
 double OrbitDir=1;
 void Down(FOut& O,EEnd Why);
 void NewNight(int32 Seed,int32 Night);
};
