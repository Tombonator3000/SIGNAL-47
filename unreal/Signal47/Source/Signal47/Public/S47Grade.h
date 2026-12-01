#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47EarlyJN.h"

// SCEN-GRADE-20261122 (ALIEN_SCENARIOS_20261121, scenario J «Linja som aldri ble lagt»; Tom 21 November: «Ja til alt», the five Tripo
// figures after night 30, the least danger of them first). The short, broad figure in the dark suit with the big helmet and the dark
// visor (Tom's static Tripo figure, the prop glimpse_quarouble, S47Tripo5) standing beside a dark round thing come down on the old railroad
// grade west of the water tank (the rails were never laid: the grade is the only "line"), or on the flat north of SARO where it can be
// seen from the station. Nights 31 to 40, from ten at night to three. Built of what is there: the land's places (FS47EventPlaces: tank,
// land:flat_north; FS47Places: the stake and the tank on the map), the radio (1420's caller, the CB, Dale's walkie), the made low tone
// (FS47Happenings::Synth "lowtone"), the flashlight's flicker and the car radio's drift, the truck's spotlight (FS47TruckLamp), the camera
// (the album and the Director's own claim), the field recorder (S47Tape), the counter (FS47Happenings::DoseAt), the night's danger count
// (FS47FreeformDirector, the rhythm's week limit), the tiers (S47NightTiers) and FS47Taken (its gate, the Grade taker). What the player
// sees, on the farm's template:
//   1 forewarning  on his nights between half past eight and ten a caller on 1420 (the truck's radio on it) says there is a man standing
//                  out on the old grade, very straight; with no 1420 to hand a stranger on the CB or Dale on the walkie passes it on. The
//                  tank goes on the map. When it comes down (LandHour) with the player at SARO, the SARO LOG has a low steady carrier,
//                  on and off, toward the place.
//   2 signs        within HumM a low even hum that comes in all at once and stops dead (HumAt: in bursts); the flashlight and the car
//                  radio flicker on its beat; the magnetometer's needle will not point north but lies along the grade while it hums.
//                  At the survey stake the hum is in the stake's flagging, loudest along the line its arrow makes read backwards.
//   3 the meeting  a dark round thing standing still on the grade with a soft orange-red light low round it, and the figure beside it,
//                  turning its head (its whole static body, slowly) to the player or the truck. A light on its visor (the spotlight
//                  from the truck within VisorSpotM, or the flashlight within VisorLampM, held on it) throws a flat glint straight back:
//                  the one thing that tells it from the others.
//   4 choices      come nearer on foot (NearM): 1.5 s of warning in light and sound (the hum comes up, the lamp stutters, the thing's
//                  light swells), then the legs will not go on for HeldMin to HeldMax seconds: the head turns, the camera comes up and
//                  takes its frame, the feet do not move. Then it is gone and 15 to 30 minutes have gone with it (a blurred SHAPE if a
//                  frame was taken). This is the night's dangerous meeting (counted when the warning starts; with none left tonight it
//                  goes as the player comes, nothing held). On a night after 22 with their attention at TakeAttention or over, and
//                  FS47Taken::Gate letting it, the time does not come back: the taking (ES47Taker::Grade, 60 to 120 minutes, they
//                  come to on the grade). The taking is the end of that meeting, not another (FS47Happenings::HoldsTaking while
//                  TakeNow runs: the rhythm does not count it again); refused after all, it is the held legs and the minutes (TakeRefused).
//                  photograph it from the truck in the spotlight: the visor's glint on film, a SHAPE (the report files complete).
//                  record the hum (at the stake or near it): TAPE, and the place goes on the map: a bearing back to the grade.
//                  back off and drive: nothing follows. Whatever was done, by the next morning the four holes are there.
//   5 consequences the night records (grade_caller_d<N>, grade_log_d<N>, grade_man_d<N>, grade_visor_d<N>, grade_photo_d<N>,
//                  grade_needle_d<N>, grade_tape_d<N>, grade_held_d<N>, grade_lifted_d<N>, grade_left_d<N>, grade_holes_d<N>,
//                  grade_geiger_d<N>), its own file (grade_file: SHAPE, TAPE, GROUND, GEIGER; MARKS at three kinds from two nights,
//                  where it stops, as the far two's; SCEN-DOSSIER-JN-20261122: and the dossier's own kind for it, the short one with
//                  the visor, S47Dossier::EKind::Visor, the camera's claim strange.visor), the lost minutes on the clock, the
//                  danger count, their attention, the map, and the report at SARO (grade_report_d<N>, ReportPay once with the visor on film).
//   6 morning      four holes in the ground in a square, each as deep as the others, the gravel between them scorched and fused like
//                  glass (GROUND, by day or by the lamp); the counter climbs clearly over them (GEIGER). They lie HolesNights nights.
// It never breaks the rules: nothing before night 31 (the month is over), nothing near before 22:00, the held meeting only with the
// night's danger count not spent (two from night 22), any taking through FS47Taken::Gate.
// SCEN-JN-EARLY-20261122 (Tom 22 November, s47.scen.EarlyJN 1): also two or three of week two's nights (8 to 14), the seed's, shared with
// M's and never where one of A to I is (S47EarlyJN.h); there the held legs are the night's one dangerous meeting and never a taking (MayTake:
// from night 22 only). After night 30 as before.
// s47.scen.Grade (1): 0 never runs it (nothing drawn, heard or kept; the save keeps what it had). Pure: no world. FS47Happenings
// (S47GradePlay.cpp) measures, draws and keeps; -S47GradeTest (S47GradeTest.cpp) forces night 31 and drives the meeting and its choices.
class SIGNAL47_API FS47Grade
{
public:
 static constexpr int32 FirstNight=31,LastNight=40;
 static constexpr double FromHour=22.,UntilHour=27.;        // the night's hours (FS47Happenings::NightHour: 24 is midnight): 22:00 to 03:00
 static constexpr float NightShare=.45f;                    // of the open nights, about this many are his (and one of 31 to 33 always)
 static constexpr double LandFrom=22.2,LandSpan=2.4;        // it comes down at the seed's hour, 22:12 to 00:36
 static constexpr double StandHours=2.;                     // it stands at most this long (and never past UntilHour)
 static constexpr double CallFrom=20.5,CallUntil=22.,TipAfter=21.25; // 1420's caller; the CB or Dale from TipAfter when 1420 was not on
 static constexpr double GradeOffM=75;                      // the tank's place: the spot this far west of the tank, out on the grade
 static constexpr double FigureOffM=4.5;                    // the figure stands this far beside it
 static constexpr double AppearFarM=900;                    // it comes down unseen, or with the player this far off
 static constexpr double HumM=480;                          // the hum is heard within this of it
 static constexpr double StakeHumM=60;                      // at the stake (this near it) the hum is in the flagging too
 static constexpr double NeedleM=320;                       // the magnetometer lies along the grade within this
 static constexpr double NearM=25;                          // nearer than this on foot: the warning, then the legs stop
 // SCEN-SNEAK-20261201 (s47.scen.Sneak): it notices a player crouched with the lamp off nearer (FIn::SeenK of NearM: 15 m), a closer
 // frame of the visor; standing, lit or the rule off, NearM to the bit.
 static double NearFor(double SeenK);
 static constexpr double WarnSeconds=1.5;                   // the warning in light and sound before the legs stop
 static constexpr double HeldMin=6,HeldMax=8;               // how long the legs will not go on
 static constexpr int32 LostMin=15,LostMax=30;              // the minutes the paralysis takes with it
 static constexpr double LeaveM=700;                        // seen, and then this far from it: left
 static constexpr double VisorSpotM=160,VisorLampM=40,VisorDeg=12; // the light on the visor: the truck's spotlight, the flashlight
 static constexpr double TapeSeconds=3;                     // the recorder running this long while it hums, near or at the stake
 static constexpr double TakeAttention=30;                  // FS47Attention::ProvokedAt: their attention this high, a taking may come
 static constexpr int32 TakeFromNight=22;                   // and only on a night from this one
 static constexpr int32 HolesNights=3;                      // the four holes lie this many nights after
 static constexpr double HolesFindM=7,GeigerM=12,GeigerSeconds=3,HoleSide=2.4;
 static constexpr double HolesNearM=700;                    // the holes are drawn and measured with the player this near them (else nothing is done)
 static constexpr double HoldsM=HumM;                       // while it stands no other happening starts with the player this near (where its hum
                                                            //  is heard), nor while the legs are held; farther off the night goes on, and
                                                            //  something else under way ends it only once the player comes this near
 static constexpr double HumCycle=13;                       // the hum's beat: one burst in each of these, 6 to 11 s long
 static constexpr int32 ReportPay=25;
 static constexpr double TurnDegPerSec=24;                  // how fast the figure's head (its body) comes round to the player
 static const TCHAR* const Places[2];
 static bool Enabled(); // s47.scen.Grade
 static FString PlaceFor(int32 Seed);
 static int32 PlaceIndex(int32 Seed); // PlaceFor as the index into Places (no string made)
 // Its nights' window: FirstNight to LastNight, and with s47.scen.EarlyJN week two as well (bEarly: either mode, for the self-test).
 static bool NightOpen(int32 Night){return NightOpen(Night,S47EarlyJN::Early());}
 static bool NightOpen(int32 Night,bool bEarly){return (Night>=FirstNight&&Night<=LastNight)||(bEarly&&S47EarlyJN::InWeek(ES47Jn::Grade,Night));}
 static bool HourOpen(double NightHour){return NightHour>=FromHour&&NightHour<UntilHour;}
 // His nights: the seed's draw, NightShare of the open nights and always one of 31 to 33; in week two (bEarly) S47EarlyJN's of it.
 static bool HisNight(int32 Seed,int32 Night){return HisNight(Seed,Night,S47EarlyJN::Early());}
 static bool HisNight(int32 Seed,int32 Night,bool bEarly);
 // The seed's hour it comes down on a night (night hours), how long the legs are held, the minutes that go with them.
 static double LandHour(int32 Seed,int32 Night);
 static double HeldFor(int32 Seed,int32 Night);
 static int32 LostFor(int32 Seed,int32 Night);
 // The hum's beat (Seconds: any running clock): on in one burst of 6 to 11 s in each HumCycle, off between; it sets in and stops dead.
 static bool HumAt(uint32 Seed,double Seconds);
 // Where it stands (road-local x, z) for the place (the event place's own x, z): out on the grade west of the tank, or the flat itself.
 static FVector2D SpotOf(const FString& PlaceId,const FVector2D& Place);
 // Where the figure stands: FigureOffM beside it, square to the line from the player (the side away from the stake's arrow: +).
 static FVector2D FigureAt(const FVector2D& Spot,const FVector2D& Player);
 // The four holes (road-local), at the corners of a HoleSide square turned Yaw about the spot.
 static FVector2D HoleAt(const FVector2D& Spot,double Yaw,int32 Index);
 // The taking instead of the lost minutes: a night from TakeFromNight, their attention at TakeAttention or over, the gate's yes.
 static bool MayTake(int32 Night,double Attention,bool bGateYes){return Night>=TakeFromNight&&Attention>=TakeAttention&&bGateYes;}
 // The figure's yaw a step toward Want (radians), at TurnDegPerSec.
 static double TurnToward(double Yaw,double Want,double Dt);

 enum class EPhase : uint8 { Off, Waiting, Standing, Warn, Held, Gone };
 static const TCHAR* PhaseName(EPhase P);
 enum class EGone : uint8 { None, Lifted, Held, Taken, Left, Time, Ground };
 static const TCHAR* GoneName(EGone G);
 // What the night's meeting gave, for the report (bits, kept until it is filed).
 enum EGot : int32 { GotSeen=1, GotVisor=2, GotPhoto=4, GotVisorPhoto=8, GotBlurred=16, GotHeld=32, GotTaken=64, GotTape=128, GotLifted=256 };
 // The report (pure): 2 complete (the visor on film), 1 provisional (anything else seen or got), 0 nothing to file.
 static int32 FileAs(int32 Got){return (Got&GotVisorPhoto)?2:Got!=0?1:0;}
 struct FIn
 {
  int32 Seed=0,Night=0;double Hour=0;
  double Secs=0;              // a running clock for the hum's beat (main's seconds)
  bool bLive=false;           // the night's rules are live (a real game, or the test), not the first shift
  bool bForced=false;         // the test's or F10's night: his whatever the draw, and it comes down now
  double PlaceM=1e9;          // road metres from the player to where it stands (or would)
  double FigureM=1e9;         // to the figure (while it stands)
  double StakeM=1e9;          // to the survey stake
  bool bOnFoot=false;         // on foot out of doors
  bool bDriving=false;        // at the wheel
  bool bGroundFree=true;      // nothing else holds the ground (no happening under way, no taking, no week's case)
  bool bSpotInView=false;     // where it would come down is in the player's view now (it comes down unseen)
  bool bFigureSeen=false;     // the figure is seen now (in view, lit by its light or the lamp, nothing between)
  bool bVisorLit=false;       // a light is held on its visor now (the spotlight from the cab, or the flashlight near)
  bool bVisorSpot=false;      //  and it is the truck's spotlight
  bool bRecording=false;      // the field recorder running
  bool bDangerOk=false;       // the night's danger count has room, the week allows it, the tiers let a full meeting begin
  bool bTakeOk=false;         // FS47Taken::Gate said yes (asked only when it is wanted: WantsTake)
  double Attention=0;         // their attention now
  int32 Shots=0;              // the album's frames so far (a new one while it is seen is a photograph of it)
  bool bInSaro=false;         // in the SARO building
  double SeenK=1;             // SCEN-SNEAK-20261201: how plainly it makes the player out (S47Sneak::ScenSeen; 1 standing, lit, or s47.scen.Sneak 0)
 };
 struct FOut
 {
  bool bLand=false;           // once a night: it stands now (the four holes are under it from now)
  bool bHum=false;            // it hums now
  bool bHumEdge=false;        // the hum set in or stopped dead this step
  double Flicker=0;           // the flashlight's flicker on its beat, 0 to 1
  bool bSaroLog=false;        // once a night: the SARO LOG's carrier toward the place
  bool bSeenNow=false;        // once a night: the figure seen
  bool bVisor=false;          // once a night: the visor's glint seen
  int32 Photo=0;              // a frame of it now: 1 plain, 2 with the visor lit, 3 blurred (the legs held)
  bool bWarn=false;           // once: the warning before the legs stop (and the night's dangerous meeting begins: count it)
  bool bHeld=false;           // once: the legs will not go on
  int32 LostMinutes=0;        // once: the paralysis is over and these minutes went with it
  bool bTake=false;           // once: the taking instead (the caller takes with FS47Taken::TakeNow(Grade))
  bool bTape=false;           // once a night: the hum on the field tape
  bool bTapeStake=false;      //  at the stake
  EGone Gone=EGone::None;     // once: it is gone, and why
  bool bFile=false;           // a box of its file was newly filled this step (the file's record is written again)
 };
 FOut Step(double Dt,const FIn& In);
 EPhase Phase() const{return P;}
 bool Up() const{return bUp;}
 bool Holding() const{return P==EPhase::Warn||P==EPhase::Held;} // the legs (about to be) held: nothing else starts, the camera works
 bool WantsTake() const{return P==EPhase::Held&&HeldT>=HeldLen-.4;}
 double HeldSoFar() const{return P==EPhase::Held?HeldT:0.;}
 double HeldLength() const{return HeldLen;}
 double WarnSoFar() const{return P==EPhase::Warn?WarnT:0.;}
 double LandedAt() const{return LandH;}
 int32 Sightings() const{return SeenCount;}
 int32 DoneNight() const{return DoneN;}
 // Over at once for the night, whatever it was doing (the switch turned off under it): nothing is given or kept for it.
 void Abort(int32 Night){bUp=false;P=EPhase::Gone;DoneN=FMath::Max(DoneN,Night);WarnT=HeldT=0;bHumWas=false;}
 // The figure, where it stands (set by the caller at the landing: FigureAt) and its yaw now.
 FVector2D FigurePos=FVector2D::ZeroVector;double FigureYaw=0,CraftYaw=0;
 // ---- the four holes ----
 bool HolesLie(int32 Night) const{return HolesN>0&&Night>=HolesN&&Night<=HolesN+HolesNights;}
 int32 HolesNight() const{return HolesN;}
 FVector2D HolesAt() const{return FVector2D(HolesX,HolesZ);}
 void LayHoles(int32 Night,const FVector2D& Spot,double Yaw){HolesN=Night;HolesX=Spot.X;HolesZ=Spot.Y;HolesYaw=Yaw;}
 double HolesTurn() const{return HolesYaw;}
 // Found (on foot within HolesFindM, by day or by the lamp, nothing standing on them): true once for the holes of a night.
 bool FindHoles(int32 Night,double Metres,bool bLit,bool bOnFoot);
 // The counter out within GeigerM of them for GeigerSeconds: true once for the holes of a night.
 bool ReadGeiger(int32 Night,double Dt,bool bOut,double Metres);
 // ---- its own file (and the dossier's Visor kind, S47GradePlay.cpp): SHAPE, TAPE, GROUND, GEIGER; MARKS at three kinds from two nights, and no further ----
 enum class EBox : uint8 { Shape, Tape, Ground, Geiger, Count };
 bool Box(EBox B,int32 Night); // true when the box is newly filled
 bool HasBox(EBox B) const{return BoxN[int32(B)]>0;}
 int32 Kinds() const;
 int32 Nights() const{return FileNights.Num();}
 static int32 StageFor(int32 Kinds,int32 Nights){return Kinds>=3&&Nights>=2?2:Kinds>=1?1:0;} // 0 none, 1 OUTLINE, 2 MARKS (it stops there)
 int32 Stage() const{return StageFor(Kinds(),Nights());}
 // ---- the night's word and the report ----
 bool CallerDue(int32 Night) const{return CallerN!=Night;}
 void CallerSaid(int32 Night){CallerN=Night;}
 int32 Got() const{return GotBits;}
 int32 GotOn() const{return GotN;}
 bool ReportDue(bool bInSaro) const{return bInSaro&&!bUp&&GotBits!=0&&GotN>ReportedN;}
 // The taking the step gave (bTake) was refused after all (FS47Taken::TakeNow said no): the held legs and their minutes, not contact.
 void TakeRefused(){if(GotBits&GotTaken)GotBits=(GotBits&~GotTaken)|GotHeld;}
 void Reported(int32 Night){ReportedN=FMath::Max(Night,GotN);GotBits=0;}
 bool Paid() const{return bPaid;}
 void SetPaid(){bPaid=true;}
 S47J::FObj Save() const;
 void Load(const S47J::FObj& O);
 void Reset(){*this=FS47Grade();}
 // What the player keeps (no kind named, nothing explained, the clock as "23:10", never a digit that reads 47).
 static FString PlaceWords(const FString& PlaceId);
 static FString CallerLine();
 static FString EarlLine();
 static FString CbLine();
 static FString DaleLine();
 static FString CallerRecord(const FString& Clock,bool bOn1420);
 static FString LogLine(const FString& PlaceId);
 static FString SeenRecord(const FString& PlaceId,const FString& Clock,int32 Sightings);
 static FString VisorRecord(const FString& Clock,bool bSpot);
 static FString PhotoRecord(const FString& Clock,int32 Photo);
 static FString NeedleToast(const FString& Dir);
 static FString NeedleRecord(const FString& PlaceId,const FString& Clock);
 static FString TapeRecord(const FString& Clock,bool bStake);
 static FString HeldRecord(const FString& Clock,const FString& After,int32 Minutes);
 static FString LiftedRecord(const FString& Clock);
 static FString LeftRecord(const FString& Clock);
 static FString HolesRecord(const FString& PlaceId,const FString& Clock,bool bDay);
 static FString GeigerRecord(const FString& Clock);
 static FString FileText(const bool bBox[4],int32 Stage);
 static FString ReportText(int32 Night,int32 Got,const FString& PlaceId,int32 Paid);
 // What the morning note after the Grade taker says of the player's own body (FS47Taken::Apply): its warm light, the hot ground.
 static const TCHAR* ComeToMark();
 static TArray<FString> Words();
 static bool SelfTest(TArray<FString>& Lines);
private:
 EPhase P=EPhase::Off;
 int32 StepNight=0,SeenCount=0,DoneN=0,TapedN=0,LogN=0,CallerN=0,HolesN=0,GroundN=0,GeigerN=0,GotBits=0,GotN=0,ReportedN=0,ShotsWas=-1;
 int32 BoxN[4]={0,0,0,0};
 TArray<int32> FileNights;
 double LandH=0,WarnT=0,HeldT=0,HeldLen=0,TapeT=0,GeigerT=0,HolesX=0,HolesZ=0,HolesYaw=0;
 bool bUp=false,bSeenTonight=false,bVisorTonight=false,bVisorWas=false,bHumWas=false,bPaid=false;
 void Down(FOut& O,EGone Why,int32 Night);
 void Note(int32 Bits,int32 Night){GotBits|=Bits;GotN=FMath::Max(GotN,Night);}
};
