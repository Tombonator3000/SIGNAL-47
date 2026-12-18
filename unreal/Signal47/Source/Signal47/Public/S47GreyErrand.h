#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

class US47Main;
class UPrimitiveComponent;
namespace S47Cast{struct FGround;}

// GREY-ERRAND-20261114 (Tom, 14 November, DECISIONS «feltundersøkelser med kilder» 2 and FORBEDRINGSFORSLAG «Jakt i feltet og
// nattlige besøk på SARO»): the small grey Roswell ones on errands of their own. Some nights, whatever the player has scanned or
// stirred up (S47Attention is not read and not moved), one to three of them come in off the edge of the antenna field and walk a
// round of SARO: an antenna, the gate in the fence, the control room's windows, the pickup, the garage door. At each they stop and
// look, bend, put a hand on it. Then they go. The player may watch them or take their picture.
//
// Not a dangerous meeting: director.json's "grey_errand" is an observation (it never takes the night's danger slot, FS47Rhythm::Began)
// and nothing here can take the player. Seen in a lamp or nearer than 12 m they stop, look, and draw back at a walk the way they
// came; a lamp held on them, the player running at them or coming within 5 m, and they run. Any dangerous thing that starts
// (a site visit, the door, being taken, the big night) has them gone at once. Rule bent on purpose (Tom 14 Nov, «spenning slår
// faste regler»): the tier is "hint" so that they may come from 21:00, the decision's «de små grå ... kommer i tillegg».
//
// They leave something behind at one place they reached (prints by the pickup, at the garage door, the gate or an antenna's
// base; small smudges low on a control-room window), there until noon, a find when the player looks at it. GREY-TRACES-20261115:
// what they left is kept in the session's save ("greyTraces", optional: an older save has none and reads as before), so a Continue
// in the morning has the prints, the find and the plaster cast's ground (CastGround) as they were; the round itself is not kept.
//
// Bodies: the same small Roswell body and clips as the glimpses and the site visits (S47KindBody::Roswell, the old one in its place
// in a build without it); with neither, the round runs without bodies: the steps on the gravel, the touch on metal, the trace.
//
// Dev: -S47GreyErrand=1 forces the round at 21:00 the next evening to come (no chance, no pause, no day). -S47GreyErrandShots=<dir>
// in a Freeform run: four pictures (from inside the control room at the east window, from the north apron, the pickup from the
// yard, the prints by the pickup the next morning), logged as "S47: grey errand shots".
namespace S47GreyErrand
{
 // What they look at. X, Z: where the one in front stands (scene metres, SARO's frame); Look: what it looks at.
 enum class EPoi : uint8 { AntennaS02, AntennaS03, Fence, WindowWest, WindowEast, Car, Garage, Num };
 struct FPoi
 {
  EPoi Id;
  const TCHAR* Name;
  double X,Z;
  FVector Look;
  bool bMetal;   // a touch on it is the metal sound
  bool bWindow;  // looked in at, up on its toes, rather than bent over
  const TCHAR* Words; // "the pickup", for the record
 };
 SIGNAL47_API const FPoi& Poi(EPoi Id);
 // director.json's own numbers (the self-test holds the file to them).
 inline const TCHAR* const EventId=TEXT("grey_errand");
 inline constexpr int32 FromDay=2,CoolMin=2,CoolMax=4;
 inline constexpr float Chance=.2f;
 // Night hours (past midnight over 24): it may start from 21:00 to 03:30 and is over by 04:30.
 inline constexpr double StartFrom=21.,StartTo=27.5,OverBy=28.5;
 // Seeing the player: nearer than this, or a lamp.
 inline constexpr double SeeWithin=12.,LampSeen=30.,BeamReach=25.,RunWithin=5.,BeamRunSeconds=4.;

 struct FPlan
 {
  int32 Night=0;
  bool bOn=false,bForced=false;
  int32 Count=1;
  double StartHour=StartFrom; // night hours
  int32 Entry=0,Exit=0;       // graph nodes (Route)
  TArray<EPoi> Pois;          // in the order walked, three to five
  EPoi Trace=EPoi::Car;       // where something is left, if they get there
 };
 // Whether the round comes on this night: from day 2, the night's chance (ChanceOn: FS47Rhythm::PerNight, the curve and the moon in
 // it), and two to four nights' pause after one (FS47Rhythm::CoolDays). The same answer every time for a game's seed.
 SIGNAL47_API bool DrawnOn(int32 Seed,int32 Night,TFunctionRef<float(int32)> ChanceOn);
 // The night's round. ForcedNight: -S47GreyErrand=1's night (on, at 21:00), 0 none.
 SIGNAL47_API FPlan PlanFor(int32 Seed,int32 Night,TFunctionRef<float(int32)> ChanceOn,int32 ForcedNight=0);
 // The way walked: along the yard's own lanes (a small graph round the buildings, through the gate in the field's fence).
 struct FStop{FVector2D At=FVector2D::ZeroVector;int32 Poi=-1;};
 SIGNAL47_API TArray<FStop> Route(const FPlan& P);
 // SARO's buildings and parked things as boxes (x0,x1,z0,z1, scene metres), and the ground the round keeps to.
 SIGNAL47_API bool InBuilding(double X,double Z,double Pad);
 SIGNAL47_API bool OnSite(double X,double Z);

 // What the group does about the player. Pure: no state but this.
 enum class EAct : uint8 { Round, Watch, Withdraw, Flee, Gone };
 struct FSense
 {
  bool bPlayerHere=false; // at SARO, on foot or not
  double Dist=1e9;        // nearest of them to the player
  bool bClear=false;      // a clear line between them
  bool bLampOn=false;
  double BeamHeld=0;      // seconds a lit lamp has been on one of them, lately
  double Closing=0;       // m/s the player comes at them
  bool bDanger=false;     // something dangerous has the night now
  bool bLate=false;       // past 04:30
 };
 SIGNAL47_API EAct NextAct(EAct Now,const FSense& In,double WatchedFor);
 // Whether a round may go on (or be drawn) this frame. Drop: not this game's or not this kind of night (a Story night, no Freeform
 // session, a new seed): it is put away with no record and no rhythm end. End: its night is over (another night by the clock, or
 // daylight, as after a rest), and it ends as any round does.
 enum class EKeep : uint8 { Run, End, Drop };
 SIGNAL47_API EKeep ShouldRun(bool bSession,bool bSeedChanged,int32 NightNow,int32 PlanNight,bool bDaylight);

 SIGNAL47_API FString SeenRecord(const FPlan& P,const FString& Clock,int32 Seen,bool bDrewBack,bool bRan,bool bFromInside);
 SIGNAL47_API FString TraceRecord(EPoi Where,const FString& Clock,bool bDay);

 // Main's step (Freeform only).
 SIGNAL47_API void Update(US47Main* M,double Dt);
 // On the ground now, for FS47FreeformDirector's photo claims: each body drawn, its eye and its mesh.
 SIGNAL47_API void PhotoBodies(const US47Main* M,TArray<TPair<FVector,UPrimitiveComponent*>>& Out);
 SIGNAL47_API bool Active(const US47Main* M);
 // PLASTER-CAST-20261114 (S47PlasterCast.h): the prints left this night, while they are on the ground and drawn, as ground a cast can be
 // poured in: the clearest one in the sand, or (only dusty ones on the slab) the place itself, on concrete. Never the smudges on glass.
 SIGNAL47_API void CastGround(const US47Main* M,TArray<S47Cast::FGround>& Out);
 // GREY-TRACES-20261115: what was left, as the session keeps it (FS47FreeformSession::GreyTraces): the place, the night, when it is
 // gone (ClearAt, the game clock), whether it was found, and the way they went on from it (the prints' layout is drawn from these).
 // The kind (prints in the dust, smudges on glass) follows from the place and is written too; a row whose kind and place disagree is
 // not read. SaveTraces: null when there is none. LoadTraces: an absent or null object is none.
 enum class ETraceKind : uint8 { Prints, Smudges };
 struct FKeptTrace
 {
  int32 Night=0;
  EPoi Where=EPoi::Car;
  double ClearAt=0;
  bool bFound=false;
  FVector2D Away=FVector2D(1,0);
  ETraceKind Kind() const{return Poi(Where).bWindow?ETraceKind::Smudges:ETraceKind::Prints;}
 };
 inline constexpr int32 MaxKeptTraces=4;
 SIGNAL47_API S47J::FObj SaveTraces(const TArray<FKeptTrace>& In);
 SIGNAL47_API TArray<FKeptTrace> LoadTraces(const S47J::FObj& Saved);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
 // HORROR-IDEAS-20261106-11 (S47SaroMoved): the same small bare print, shared with the dusty prints indoors at SARO. The map is
 // PrintMapW x PrintMapH texels over a card PrintCardWideM x PrintCardLongM, the toes toward -v; rgb a shade (1 the ground), alpha the print.
 inline constexpr int32 PrintMapW=48,PrintMapH=96;
 inline constexpr double PrintCardWideM=.10,PrintCardLongM=.20;
 SIGNAL47_API FColor BarePrintTexel(double U,double V);
}
