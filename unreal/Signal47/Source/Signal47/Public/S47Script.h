#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47NightTiers.h"
#include "S47Tension.h"

// DIRECTOR-TOOL-20261109 (Tom, 9 November: "en regissør-mulighet i spillet så jeg/vi kan lage skriptede hendelser"). A scripted event
// is one JSON file in Content/Director/scripted/<id>.json: when it may start (its trigger) and what then happens on a timeline of
// seconds from its start (its actions). This file is the data and the rules only: reading and writing the JSON, whether a trigger
// holds for a given moment (FS47ScriptNow, filled from the world by FS47ScriptPlayer or by hand in the tests), and the lint that
// keeps a script inside Freeform's limits. Nothing here touches the world.
//
// The fixed rules, the same as for the night's own events (DECISIONS, Freeform):
//   - the night's tiers (S47NightTiers, Tom 9 November): a script with a figure is a full meeting and starts from two in the morning (one
//     in the fourth week), a glimpse ("tier": "glimpse", every figure vanishing when looked at) from midnight (23:00 in the fourth week),
//     both until AlienUntil; "early": true, set on purpose, lets an authored one start from AlienEarlyFrom. A script without a figure
//     keeps the tier its file sets (CRIT6-20261109), and one with a formation in the sky is a glimpse at least; with neither it is a
//     hint, at any hour its trigger allows;
//   - never while another big event holds the night (the Director's event, being taken, a night happening on the ground, the light
//     over the highway, another script): FS47ScriptNow::bBigEvent;
//   - the spoiler limits: never the 47 seconds, the 1947 photograph, C, the cable, Tomás, the third silhouette, how anyone was taken,
//     or 8.15. LintText refuses any text that says them; a script with such text is neither saved nor played.
//
// Points are road-local metres (x east, z south), the land's one frame (S47OpenLand, S47EventPlaces), so a script works whichever
// area the player is in. Up is metres above the ground there.

enum class ES47ScriptAct : uint8 { Figure, Sky, Sound, Dish, Fault, Line, Toast, Note, Evidence, Look, Wait, Shot, Count };
enum class ES47ScriptRepeat : uint8 { Once, Nightly, Always };
// DIRECTOR-MODE-01 (slice 3): a trigger's volume, as the HPL editor's script areas: its ground shape, and what the player does with it.
enum class ES47ScriptShape : uint8 { Circle, Box };
enum class ES47ScriptMode : uint8 { Enter, Look, Leave };

struct FS47ScriptPoint
{
 double X=0,Z=0,Up=0;
 bool bSet=false;
 FVector2D Road() const{return FVector2D(X,Z);}
};

struct FS47ScriptCond
{
 // finding, no_finding (Arg: a finding id, "*" at the end matches a prefix); case_open, case_closed, case_none (Num: the case line);
 // weather (Arg: clear, cloudy, windy, calm, dust, shower, storm); moon_min, moon_max (Num: the lit fraction 0 to 1); moon_up;
 // indoors, outdoors, in_truck, on_foot; near, far (Arg: a place id from S47EventPlaces, Num: metres); story_flag, no_story_flag (Arg:
 // the flag; DIRECTOR-MODE-01: without a Story night's director no story flag is set).
 // TRIGGERS-20261201 (s47.tension.Triggers, S47Tension.h): lamp_on, lamp_off; engine_off; still_for (Num: seconds standing still, 1 to
 // 600); looked_away (Num: seconds out of view, at least 2; Arg: a place id to have looked at, empty: the trigger's own middle);
 // door_shut_behind (Arg: a door's id, AS47Web::IsDoor: indoors with that door shut).
 FString If,Arg;
 double Num=0;
};

struct FS47ScriptTrigger
{
 int32 DayFrom=0,DayTo=0;     // the shift day, inclusive; 0: any
 int32 NightFrom=0,NightTo=0; // the night (FS47FreeformSession::NightOf), inclusive; 0: any
 double HourFrom=-1,HourTo=-1; // clock hours; From > To runs past midnight; negative: any time
 FString Place;               // an S47EventPlaces id; empty: none
 FS47ScriptPoint Point;       // or a point of its own (bSet)
 double Radius=40;            // metres from the place or the point
 TArray<FS47ScriptCond> Conds;
 // DIRECTOR-MODE-01 (slice 3): the volume around the place or the point. The defaults are a circle of Radius entered at any height,
 // at once: what every trigger did before, and what a file without these fields reads as (they are written only when not these).
 ES47ScriptShape Shape=ES47ScriptShape::Circle;
 double HalfX=5,HalfZ=5;      // box: half its size, metres, along its own x and z
 double Yaw=0;                // box: radians about up, turning its own x from east towards south (road-local)
 double Height=0;             // 0: any height; above 0 the player's height over the ground is within [Point.Up, Point.Up+Height]
 ES47ScriptMode Mode=ES47ScriptMode::Enter; // enter: inside it; look: its middle in view; leave: was inside, now outside
 double Degrees=12,LookRange=60; // look: within Degrees of the middle of the view, from at most LookRange metres
 double Dwell=0;              // seconds the mode's test must have held, continuously, before it starts
 bool HasWhere() const{return !Place.IsEmpty()||Point.bSet;}
 // Anything of the volume that is not the plain circle entered at once: the player watches it more closely (FS47ScriptPlayer).
 bool HasVolume() const{return Shape!=ES47ScriptShape::Circle||Height!=0||Mode!=ES47ScriptMode::Enter||Dwell!=0;}
 // TRIGGERS-20261201: a looked_away condition is watched as a volume is (asked every 0.25 s, its look kept between asks).
 bool LooksAway() const{for(const FS47ScriptCond& C:Conds)if(C.If==TEXT("looked_away"))return true;return false;}
 bool Watches() const{return HasVolume()||LooksAway();}
};

struct FS47ScriptAction
{
 ES47ScriptAct Do=ES47ScriptAct::Toast;
 double At=0;                 // seconds from the script's start
 // What each kind reads (the rest is ignored and not written):
 //   figure    Kind body (pale, tall, crab); Path; Speed m/s; Secs it stands at the end; bFlag vanishes when looked at
 //   sky       Kind form (v, line, triangle, circle, scatter, high_track); Who pace (slow, fast, out)
 //   sound     Text the recording's name (thudSoft, lic:door_heavy ...); Who where (here, placed, radio, cb, walkie); Point; Gain
 //   dish      Az, El degrees; Slew; Secs held before the array goes back (0: it stays); Index one antenna (0 to 26), -1 all
 //   fault     Kind (omen, power, contact); Gain severity 0 to 1; Point (unset: the player); Secs
 //   line      Who (dale, radio, cb, voice); Text
 //   toast     Text; Secs
 //   note      Title; Text
 //   evidence  Kind the finding id; Text
 //   look      Point; Secs the turn takes
 //   wait      Secs; bFlag: until the player looks at Point instead, at most Secs
 //   shot      SHOT-BEAT-01 (S47Shot.h): Path[0] the eye, Path[1] a second eye it moves to (optional); Point what it looks at; Fov
 //             degrees, Fov2 at the end (0: the same); Secs held, In and Out the ease from and back onto the player's view; Room
 //             (DIRECTOR-MODE-01, step 3) a room of its own its eyes and point are in (S47Script::Rooms), empty: on the land
 FString Kind,Who,Text,Title;
 // DIRECTOR-MODE-01, step 3 (a shot set where one stands and looks, indoors too): a shot's room of its own, an area that is not on the
 // land (S47Script::Rooms: room 6 at the motor court), its eyes and point then in that room's own scene metres (x east, z south, Up the
 // height in the room's scene, whose floor is at 0). Empty: on the land, road-local as every other point. Written ("room") only when set
 // and only for a shot: every older file reads and writes as before.
 FString Room;
 TArray<FS47ScriptPoint> Path;
 FS47ScriptPoint Point;
 double Secs=0,Speed=1,Gain=1,Az=26,El=40,Slew=9;
 double Fov=60,Fov2=0,In=.6,Out=.8; // the shot's (SHOT-BEAT-01); not written for any other kind
 bool bFlag=false;
 int32 Index=-1;
};

struct FS47Script
{
 static constexpr int32 Version=1;
 FString Id,Name;
 bool bEnabled=false;
 ES47ScriptRepeat Repeat=ES47ScriptRepeat::Once;
 double CooldownMin=60;       // Always: minutes of the game's clock before it can come again
 ES47Allowed Tier=ES47Allowed::Full; // what its figures are: full, or a glimpse (every figure vanishes when looked at); no figure: a hint
 bool bTierSet=false;         // the file says "tier" (CRIT6-20261109): then it holds for a script without a figure too
 bool bEarly=false;           // an authored exception: its figures may start before their tier's hour, from AlienEarlyFrom
 FS47ScriptTrigger Trigger;
 TArray<FS47ScriptAction> Actions;
 FString File;                // where it was read from; not written
 bool HasFigure() const;
 bool HasSky() const;
 // What it needs of the night's tier: its Tier with a figure or when the file sets one, else a hint; a formation in the sky (Sky)
 // a glimpse at least (CRIT6-20261109).
 ES47Allowed Need() const;
 double Length() const;       // the last action's start plus what it holds for, seconds
};

// DIRECTOR-MODE-01, step 4 (Tom 11 November: "tidslinje med alle steg"): every step of a script on one timeline, as the script player
// plays it (FS47ScriptPlayer::Start sorts the actions by At, the same At keeping the order written; Advance holds everything after a
// wait for its seconds, while what is already under way, a figure walking, a shot, the sky, goes on). S47Script::Timeline fills it.
struct FS47ScriptSpan
{
 int32 Action=INDEX_NONE;      // the step: its index in the script's actions (the editor's row)
 ES47ScriptAct Do=ES47ScriptAct::Toast;
 double At=0;                  // as written
 double Start=0,End=0;         // seconds of the run (as FS47ScriptPlayer::RunAge counts them): At and every wait before it; End is Start and OnFor
 double Waited=0;              // the waits before it: Start less At
 bool bUpTo=false;             // a wait until looked at (bFlag with a point): End is the most it holds
 int32 Row=0;                  // the row it is drawn in (FS47ScriptTimeline::Rows)
 int32 Clash=INDEX_NONE;       // the step it is refused for in play (a shot while that one is still on, the same body that one has out), or none
};
struct FS47ScriptTimeline
{
 TArray<FS47ScriptSpan> Spans; // in the order they play
 TArray<ES47ScriptAct> Rows;   // each row's kind: one for each kind the script has (shots on top), more where its steps overlap
 double End=0;                 // the last End: the run as played, its waits included
 bool bInOrder=true;           // the actions are written in the order they play (the editor's rows read as the timeline does)
 int32 Clashes=0;              // steps with a Clash
};

// DIRECTOR-MODE-01, step 5 (Tom 11 November: "spill av fra valgt punkt, pause og tilbake"): the run as it stands at a moment of its
// timeline, for a preview played from there and for going back (FS47ScriptPlayer::PreviewFrom, Back). S47Script::CueAt fills it. The
// player's own numbers (Next, T, Waited) are for actions in playing order, as FS47ScriptPlayer::Start sorts them.
struct FS47ScriptCue
{
 double At=0;                  // the moment, seconds of the run as played (FS47ScriptSpan::Start's), within 0 and the timeline's End
 int32 Next=0;                 // the first step in playing order still to come (its Start at At or after it)
 double T=0;                   // the player's own clock at At (FS47ScriptPlayer: written seconds, the waits not counted)
 double Waited=0;              // the waits before Next, each at its full seconds
 int32 Wait=INDEX_NONE;        // a wait holding the timeline at At (its action), or none
 double HoldLeft=0,HoldStart=0;// that wait's seconds still to hold, and the moment it began
 // What is under way at At, Into seconds into its own time, and what lasts once it has fired (bLasting: the array turned for good,
 // Secs 0; the feeder cut), in playing order; the wait is not among them. What was said, heard, shown or found before At is not.
 struct FJoin{int32 Action=INDEX_NONE;double Into=0;bool bLasting=false;};
 TArray<FJoin> Join;
};

// What a trigger is asked against. Filled from the game (FS47ScriptPlayer::Now) or by a test.
struct FS47ScriptNow
{
 int32 Day=1,Night=1;
 double Clock=8*3600.;         // the session's world clock (seconds since the first day's midnight)
 bool bHasRoad=false;FVector2D Road=FVector2D::ZeroVector; // the player, road-local
 bool bIndoors=false,bInTruck=false;
 bool bAwayOutdoors=false;     // DARK-OUT-20261117: out in the county (FS47FreeformSession::AwayOutdoorsNow): an event script's tier gate is the county's
 TArray<FString> Weather;      // the words that hold now: clear or cloudy, windy or calm, dust, shower, storm
 double MoonLit=.5;bool bMoonUp=false;
 bool bBigEvent=false;FString BigWhy;
 TFunction<bool(const FString&)> HasFinding;
 TFunction<int32(int32)> CaseState; // 0 none, 1 open, 2 closed
 TFunction<bool(const FString&,FVector2D&,double&)> PlaceAt; // id: road-local middle and radius
 // DIRECTOR-MODE-01 (slice 3): what a trigger volume reads. FloorUp is filled by Now; the rest is this one script's, filled by the
 // player for a script whose trigger HasVolume (FS47ScriptPlayer::NowFor). The defaults are what every trigger read before.
 double FloorUp=0;             // the player's height over the ground where they stand (as a point's Up)
 bool bLooking=false;          // look: the volume's middle is within its Degrees of the middle of the view
 double Held=0;                // seconds the mode's test has held, continuously, up to now
 bool bWasInside=false;        // leave: the player has been inside the volume since it was last watched from the start
 TFunction<bool(const FString&)> HasStoryFlag; // story_flag, no_story_flag; unset: no Story night's director (no flag is set)
 // DIRECTOR-MODE-01, step 3: the room of its own the player is in (S47Script::Rooms; FS47ScriptPlayer::RoomOf), empty on the land. A
 // script whose shots are in a room starts only there (Ready); nothing else reads it.
 FString Room;
 // TRIGGERS-20261201 (slice 5, S47Tension.h): what the six player conditions read. bTriggers: s47.tension.Triggers (off: none of them
 // holds). LookAway is this one script's watch (FS47ScriptPlayer::NowFor), the rest the moment's. The defaults hold nothing new.
 bool bTriggers=false;
 bool bLampOn=false,bEngineOn=false;
 double StillFor=0;
 S47Tension::FLookAway LookAway;
 TFunction<bool(const FString&)> DoorShut; // a door's id: a door there and shut
 double Hour() const{return FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;}
};

// What has been played, saved with the session.
struct FS47ScriptMemory
{
 TMap<FString,int32> Count,LastNight;
 TMap<FString,double> LastClock;
 void Played(const FString& Id,int32 Night,double Clock){Count.FindOrAdd(Id)++;LastNight.Add(Id,Night);LastClock.Add(Id,Clock);}
 S47J::FObj Save() const;
 void Load(const S47J::FObj& O);
};

namespace S47Script
{
 // Until first light: a script with a figure starts from its tier's hour (S47NightTiers::FromClockHour) until AlienUntil, or, set
 // early on purpose, from AlienEarlyFrom. AlienFrom: the full tier's hour in the first three weeks, for the texts.
 constexpr double AlienFrom=2.,AlienUntil=6.,AlienEarlyFrom=19.;
 // The clock hour this script's figures may start from on that night.
 SIGNAL47_API double FigureFrom(const FS47Script& S,int32 Night);
 SIGNAL47_API const TCHAR* ActName(ES47ScriptAct A);
 SIGNAL47_API ES47ScriptAct ActFrom(const FString& Name);
 SIGNAL47_API const TCHAR* RepeatName(ES47ScriptRepeat R);
 SIGNAL47_API ES47ScriptRepeat RepeatFrom(const FString& Name);
 // The choices each kind offers, for the editor's menus and the lint.
 SIGNAL47_API const TArray<FString>& Bodies();
 SIGNAL47_API const TArray<FString>& Forms();
 SIGNAL47_API const TArray<FString>& Paces();
 SIGNAL47_API const TArray<FString>& SoundWhere();
 SIGNAL47_API const TArray<FString>& FaultKinds();
 SIGNAL47_API const TArray<FString>& Voices();
 SIGNAL47_API const TArray<FString>& CondKinds();
 SIGNAL47_API const TArray<FString>& WeatherWords();
 // A few recordings the game has, for the editor's sound menu (any name the game's sound knows works).
 SIGNAL47_API const TArray<FString>& SoundPresets();
 // DIRECTOR-MODE-01, step 3: the rooms of their own a shot can be in (FS47ScriptAction::Room): areas the player stands in in Freeform
 // that are not on the land (S47OpenLand::RoadOf does not know them). Only "room6" (ROOM6-FREEFORM-20261122) today.
 SIGNAL47_API const TArray<FString>& Rooms();
 // The room a script's shots are in (the first shot that has one), empty when they are all on the land. Pure.
 SIGNAL47_API FString ShotRoom(const FS47Script& S);
 // How far a shot's eyes and point may be over or under the land's ground (S47FarmWorld::FloorRoad), metres. Indoors a floor can lie
 // under that line (SARO's own ground is up to 2.4 m off the road's; a cellar; a room dug into the slope), so a little under it is let
 // through; the director's camera lets an eye under the line only over a floor of its own (S47DirectorCam). In a room of its own the
 // same numbers hold its scene height.
 inline constexpr double ShotLeastUp=-10,ShotMostUp=300;

 SIGNAL47_API S47J::FObj ToJson(const FS47Script& S);
 // False with Why when it is not a script of this version; what it does not know is left out.
 SIGNAL47_API bool FromJson(const S47J::FObj& O,FS47Script& Out,FString& Why);
 SIGNAL47_API FString Write(const FS47Script& S);
 SIGNAL47_API bool Read(const FString& Text,FS47Script& Out,FString& Why);
 // "23:30", "23.5" or "23" as hours; negative when it is none of them.
 SIGNAL47_API double ParseHour(const FString& Text);
 SIGNAL47_API FString HourText(double Hour);
 // A file name's id: lower case, a to z, 0 to 9 and _, at most 48.
 SIGNAL47_API FString CleanId(const FString& Text);

 // Empty when the words keep to Freeform's limits; otherwise what they touch, for the editor ("the 47 seconds are Story's").
 // NO47-GUARD-20261127 (Tom 27 Nov, «Fjern 47 vern», TOM-1127-01): with s47.story.No47Guard 1 (the default) the guard against 47 and
 // 1947 (the 47 seconds, forty-seven, 1947, '47, a clock ending :47) is gone, so that the title and the crew's 1947 agenda can be paid
 // off; every other limit stands. 0: the guard stands, exactly as before. LintTextWith asks it with the guard as given (the self-test).
 SIGNAL47_API bool No47Guard();
 SIGNAL47_API FString LintText(const FString& Text);
 SIGNAL47_API FString LintTextWith(const FString& Text,bool bGuard47);
 // REVIEW-20261113: tape seconds as player text ("4.6", "14.8"), Decimals 0 to 2, never digits that read 47 (4.7, 14.7, 0.47 with
 // the point taken out: FS47Places::TieLine's rule). bRunning: a counter going up shows the value before (4.6, then 4.8); otherwise
 // (a mark) the shown value moves a step down, or up when that is clean. Only what is shown changes: the stored value never does.
 // bPad: a leading zero under ten ("04.6", the deck's counter windows).
 SIGNAL47_API FString TapeSeconds(double Seconds, int32 Decimals = 1, bool bRunning = false, bool bPad = false);
 SIGNAL47_API bool SaysFortySeven(const FString& Shown);
 // REVIEW (dossier slice 2, 14 Nov): a clock in player text, "HH:MM" from seconds after midnight (wraps at 24 h), never a minute or
 // digits that read 47 and never 08:15 or 20:15 (FS47Places::SlipClock's rule): a minute on (03:47 shows 03:48). And a tape
 // counter, "M:SS" from seconds, the same way a second on (0:47 shows 0:48; never 8:15). Only what is shown moves.
 SIGNAL47_API FString PlayerClock(double Clock);
 SIGNAL47_API FString PlayerCounter(double Seconds);
 // Everything wrong with a script: its words (LintText), and fields it cannot play with. Warnings: what will hold it back but is
 // not wrong (a figure in hours that never reach two in the morning).
 SIGNAL47_API TArray<FString> Lint(const FS47Script& S,TArray<FString>* Warnings=nullptr);

 // Whether the clock hour is in [From, To), From > To running past midnight.
 SIGNAL47_API bool InHours(double Hour,double From,double To);
 // Whether this script may start now. Why: what holds it back. bPreview leaves out the trigger and the history (the editor's
 // play-now), never the lint; the clock rule and the lock are then reported in Why but do not stop it.
 SIGNAL47_API bool Ready(const FS47Script& S,const FS47ScriptNow& Now,const FS47ScriptMemory& Mem,FString& Why,bool bPreview=false);
 SIGNAL47_API bool CondHolds(const FS47ScriptCond& C,const FS47ScriptNow& Now);

 // DIRECTOR-MODE-01 (slice 3): the trigger volume. Pure.
 // Whether P (road-local, P.Up the player's height over the ground) is inside T's volume around T.Point: the circle (Radius) or the
 // turned box (HalfX, HalfZ, Yaw), and with Height above 0 the height band [Point.Up, Point.Up+Height] (HeightSlack either side).
 inline constexpr double HeightSlack=.3;
 SIGNAL47_API bool Inside(const FS47ScriptTrigger& T,const FS47ScriptPoint& P);
 // The volume's outline on the ground around T.Point, road-local at T.Point.Up, closed: Segments points (at least 4, a box at least
 // 5), the last the first again. A circle's points are at Radius; a box has its four corners and the rest along its edges. For the
 // in-world drawing.
 SIGNAL47_API TArray<FS47ScriptPoint> Outline(const FS47ScriptTrigger& T,int32 Segments=24);
 // The player is inside the volume now (around its place's middle for a place); false with no player on the land or no place.
 SIGNAL47_API bool InVolume(const FS47ScriptTrigger& T,const FS47ScriptNow& Now);
 // The mode's test now, without the dwell: enter inside it; look within LookRange of its middle with bLooking; leave bWasInside and
 // outside it. Why: what does not hold. True for a trigger with no place and no point.
 SIGNAL47_API bool ModeHolds(const FS47ScriptTrigger& T,const FS47ScriptNow& Now,FString* Why=nullptr);

 // DIRECTOR-MODE-01, step 4: the timeline (FS47ScriptTimeline). Pure.
 // OnFor: the seconds an action is on once it fires, the numbers Length has always used: a figure's walk at its speed and its stand,
 // the sky's formation (24 s fast, else 95), a fault's, the array's, a look's and a toast's Secs, a shot's ease in, hold and ease out,
 // and a wait the Secs it holds what comes after it; 0 for what is at once (a sound, a line, a note, a finding).
 SIGNAL47_API double OnFor(const FS47ScriptAction& A);
 // The timeline of S into Out (its arrays reused): every action, in the order it plays, at its Start and on to its End, in its row,
 // and the steps the game will refuse because of another one (Clash).
 SIGNAL47_API void Timeline(const FS47Script& S,FS47ScriptTimeline& Out);
 // The At that makes action I start at Start seconds of the run (dragged on the timeline): the waits before that moment taken off (its
 // own, if it is a wait, left out); a moment inside a wait, when nothing can start, goes to just before the wait or just after it,
 // whichever is nearer. A tenth of a second, never below 0; 0 for no such action.
 SIGNAL47_API double AtForStart(const FS47Script& S,int32 I,double Start);
 // The ruler's step for a timeline Secs long: the first of 0.5, 1, 2, 5, 10, 15, 30, 60, 120, 300, 600 s that gives at most ten.
 SIGNAL47_API double TickEvery(double Secs);

 // DIRECTOR-MODE-01, step 5: playing from a moment (FS47ScriptCue). Pure.
 // CueAt: S as it stands At seconds into its run as played (held within 0 and its timeline's End): the next step to come, the player's
 // clock and waits, a wait holding the timeline then, and what is under way or lasts (Out's arrays reused). At 0: nothing joined, the
 // player's start as it always was.
 SIGNAL47_API void CueAt(const FS47Script& S,double At,FS47ScriptCue& Out);
 // Whether an action's effect lasts once it has fired, so that a preview played from after it puts it as it then is: the array turned
 // with no seconds to hold it (it stays), the feeder cut.
 SIGNAL47_API bool Lasting(const FS47ScriptAction& A);
 // Where a figure is Into seconds after it starts, as FS47ScriptPlayer::StepFigure walks it (its speed held within 0.2 to 6 m/s, along
 // its path in road metres, then standing its Secs): At on the path (Up between the two points it walks between), Seg the point it
 // walks to next (the path's count once at its end), StandLeft the seconds it still stands there.
 SIGNAL47_API void FigureAt(const FS47ScriptAction& A,double Into,FS47ScriptPoint& At,int32& Seg,double& StandLeft);

 // HUD's self-test: the JSON both ways, the triggers, the night's tiers and the lint (S47ScriptTest.cpp).
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
