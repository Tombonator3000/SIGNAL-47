#include "S47Happenings.h"
#include "S47DevWaves.h"
#include "S47MessageQueue.h"
#include "S47TextFix.h"
#include "S47Tension.h"
#include "S47PhotoOwn.h"
#include "S47Audio.h"
#include "S47CB.h"
#include "S47FieldRadio.h"
#include "S47ArrayShot.h"
#include "S47Glance.h"
#include "S47Walker.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Keys.h"
#include "S47Main.h"
#include "S47Office.h"
#include "S47OfficeTv.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47Predecessor.h"
#include "S47SmallHints.h"
#include "S47TvProgramme.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47Album.h"
#include "S47ArrayWear.h"
#include "S47ArrayWork.h"
#include "S47FieldCamera.h"
#include "S47FirstOut.h"
#include "S47FreeformWorld.h"
#include "S47Night.h"
#include "S47AlienInPlay.h"
#include "S47MissionAlderete.h"
#include "S47FreeformDirector.h"
#include "S47FreeformCases.h"
#include "S47LoopLedger.h"
#include "S47Glow.h"
#include "S47Story.h"
#include "S47WebAudio.h"
#include "S47Three.h"
#include "Components/MaterialBillboardComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "S47PlaylogFixes.h"
#include "S47SkyVisitors.h"
#include "S47SaroAnchors.h"
#include "S47Taken.h"
#include "S47NightShape.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47FirstDay,Log,All);

// D46-20261110 (D46-3, Tom 10 November: «Natt 1: må ha litt mer action/hendelser første døgnet ... Må lage ett solid første døgnet
// script for å fenge spiller»). The first day and night as a script (scratchpad d46/FIRSTDAY.md), on top of what D45-26 put in (Dale's
// hello and his bench, the noon slip toward the night's line, the dusk orb at 18:30, the nine o'clock appointment, the burst between
// 22:00 and 23:15 and the unease beside it). Game clock, and about where an unheld clock has the player in real minutes:
//   13:00-17:45  (12-21) at the wheel out on the land: a whistle on the CB, and a stranger who heard it too and blames the dishes
//   16:30-18:10  (19-23) if the whistle did not come: Dale's set in OPS tears and goes to snow, or with it off the phone rings twice
//   20:06-20:51  (30-33) at SARO: a dog far off toward the night's line barks a while, and then the crickets stop
//   the burst    (38-43) Dale's set goes to snow with it (S47Happenings.cpp, array_burst)
//   00:24-00:39  (46-48) at SARO: three clicks from the rack, or an antenna creaking in the yard
//   00:41        (49)    every dish on remote turns together to the night's line, four degrees up, and the printer runs one line
//   01:25-02:10  (52-55) in the building: the phone rings three times and stops
//   02:00-02:20  (55-56) LOOP-R7B-20261116: the night's last word, Dale on the walkie or the OPS line: quiet from here, rest until
//                        morning (and NOW says REST UNTIL MORNING from 02:00, FS47FreeformSession::FirstNightRest). Never on a Story
//                        night (its 02:20 to 02:40 is its own; LOOP-R7B fix 17 Nov), and done by 02:20 as every beat past midnight.
//   03:00-03:30  (59-61) LOOP-R7B-20261116: for whoever stays up after being told: something walks slowly across the roof, or taps
//                        along the yard fence and stops. Nothing more. (Tom: «spenning og skummelt slår faste regler»; it bends
//                        "nothing past two", which kept the beats clear of a Story night's 02:20 to 02:40: not on a Story night.)
// Before midnight each can be explained away; after it, machinery and sound only (the glimpse tier, nothing alive). Nothing here is a
// Director event: no budget, no pointing-out; no finding but the turn's own record, unless s47.loop.Night1 (below: a notebook line each).
namespace S47Hap
{
 FString ClockText(double Clock);
 bool Clean(const FString& Text);
}
namespace
{
 FString FdClock(double Clock){FString T=S47Hap::ClockText(Clock);if(T.EndsWith(TEXT(":47")))T=T.LeftChop(2)+TEXT("48");return T;}
 int32 FdIndex(const TCHAR* Id){for(int32 I=0;I<FS47Happenings::UneaseCount();++I)if(FCString::Strcmp(FS47Happenings::UneaseId(I),Id)==0)return I;return -1;}
 // LOOP-R7B-20261116: the late beats, after the rest of the script's "nothing past two"
 bool FdLate(const TCHAR* Id){return FCString::Strcmp(Id,TEXT("late_stir"))==0;}
 const TCHAR* const FdNightOver=TEXT("DALE: That's the night, near as I can tell. Nothing due till the morning cards. Go get some sleep.");
 const TCHAR* const FdNightOverOps=TEXT("OPS / NIGHT LOG: Nothing scheduled before 08:00. The night is quiet from here. REST UNTIL MORNING at OPS.");
 // NIGHT1-VISIBLE-20261204 (blind critic d255: Dale's 02:00 "Go get some sleep" on the walkie, out in the dark, called the night off while
 // its shape still ran; no new Dale lines). 1: the walkie line waits for the night's Afterglow (S47NightShape: the player home on SARO's
 // ground after the Peak, or 04:00) and is never said out on the land before it; in the building the OPS line says the same as before.
 TAutoConsoleVariable<int32> CvSleepLineLate(TEXT("s47.dale.SleepLineLate"),1,
  TEXT("NIGHT1-VISIBLE-20261204: 1 (default) Dale's first-night walkie line \"That's the night ... Go get some sleep\" (02:00-02:20) is said only once the night's shape is in its Afterglow ")
  TEXT("(S47NightShape on); before that, out on the land it is left unsaid and in the SARO building the OPS night-log line says it instead. 0 as before. Read live."));
 bool SleepLineLateOn(){return CvSleepLineLate.GetValueOnGameThread()!=0&&S47NightShape::On();}
 const TCHAR* const FdWhistle=TEXT("Breaker one-nine. Anybody else catch that whistle on the channel just now? Loud as a kettle, and then gone. Must be those big dishes acting up again.");
}

// NIGHT1-PACE-20261120 (s47.loop.Night1; Tom: «be unreasonably ambitious» about the loops; the tempo critic: night 1 was 60% waiting,
// twelve-minute stretches indoors with nothing, and nothing by 02:00 but REST UNTIL MORNING). The script above, and between its beats
// the first day's lessons (n1_*), each about 3.7 real minutes from the last sure moment, each teaching one thing of what the game has
// and handing over to the next: the generator, the noon slip's bearing, the west branch's fuses (the junction box by hand where
// ARRAY-MINI is in), the camera and the photo lab, the truck toward the night's line in daylight; after dark the plan on the printer,
// a first easy fault through the array's own fault trigger, the receiver before the burst, the burst's follow-up, Dale's rule for after
// midnight (write the time), the night log and the array's remote log for tomorrow. Every beat leaves a line in the notebook
// ("night1-<beat>"); the chores pay a few dollars of field money once done (StepNight1Chores). Lessons already done ahead are said
// short (a returning hand is not lectured). Only words, machinery and small sounds: no danger, nothing near, nothing that takes.
//   game   real  beat              teaches
//   11:15   7.5  n1_generator      the standby generator, started once in daylight (chore $3)
//   12:50  11.2  n1_slip           the noon slip is a bearing; it goes on the map
//   14:25  14.8  n1_west           the west branch: blown fuses in the S-13 junction box (chore $4)
//   16:00  18.5  n1_camera         the camera from the photo lab, one frame, developed (chore $3; s47.loop.NoArrayPhoto: below)
//   17:35  22.1  n1_drive          the truck down the county road toward the windmill in daylight (chore $2)
//   19:55  29.1  n1_plan           tonight on the printer (the lights at nine, the loud hour); NOW has the rest
//   20:40  32.2  n1_fault          a dish drops off remote: ARRAY PC, the dish, a fuse (chore $3)
//   21:35  36.0  n1_burst_cue      the main beam's hiss: be near the receiver
//   22:25  39.4  n1_burst_word     the burst came: its bearing to the map; or wait at the receiver
//   23:20  43.1  n1_dale_off       Dale off at midnight: anything that moves by itself, write the time
//   23:55  45.5  n1_signoff        (the first hour's only, d177) Dale signs off; his set stays on by the bed; the station is yours
//   00:15  46.9  n1_log            the night log on the printer (what tonight has, film to develop)
//   01:10  50.6  n1_array_log      the array's remote log: tomorrow's repairs
namespace
{
 TAutoConsoleVariable<int32> CvFn1Night1(TEXT("s47.loop.Night1"),1,TEXT("Night 1 paced: 1 the first day's lessons between the script's beats (nothing longer than about four real minutes without something), a notebook line for every beat and small pay for the chores; 0 the first-day script as before."));
 // FIRSTHOUR-20261122 (Tom 22 Nov, «Ta nr 1»): night 1 as one line (FS47Happenings::FirstHourOn, S47Happenings.h). Needs s47.loop.Night1.
 TAutoConsoleVariable<int32> CvFoundQuiet(TEXT("s47.loop.FoundQuiet"),1,TEXT("First night: 1 a turn of the dishes found after the fact (missed at 00:41) shows itself by the look at the dishes from the yard or the control room window (the red lamps, the strip in the printer), not by a toast the moment the player is anywhere at SARO; 0 the toast at once, as before."));
 TAutoConsoleVariable<int32> CvTurnAgain(TEXT("s47.loop.TurnAgain"),1,TEXT("Night 2: 1 at 00:38, when night 1's turn was found and not seen, the dishes on remote swing 20 degrees out and back once, only while the player has them in view from the yard or the control room window (never text); 0 nothing."));
 TAutoConsoleVariable<int32> CvFirstHour(TEXT("s47.loop.FirstHour"),1,TEXT("Night 1 on one line: 1 the burst between 22:00 and 22:15 at the receiver or on the truck's radio points at the Alderete barn and opens the mission there, the radio wakes by the farm and the barn answers, a small figure only the enlarger finds, the 00:41 turn heard and seen from the control room, and at 08:00 the chores' pay slip, Ward's telex receipt and THE REPEATED INTERVAL; 0 night 1 exactly as before."));
 // the morning's record (a finding: the case is open, its NOW rows may show; FS47FreeformSession::FirstHourCaseRows). (Review:) kept once
 // the case has opened, no longer before the receipt and the case went (a Continue between lost both); the steps are FhMorning's
 const FString FhMorningKey(TEXT("firsthour-morning"));
 const FString FhTelexId(TEXT("telex-firsthour-1"));
 // A lesson's words with the first hour's addition: before Dale's "Out.", or after the line
 FString Fn1Before(const TCHAR* Line,const TCHAR* Add)
 {
  const FString L=Line?Line:TEXT("");
  if(L.IsEmpty())return L;
  return L.EndsWith(TEXT(" Out."))?L.LeftChop(5)+TEXT(" ")+Add+TEXT(" Out."):L+TEXT(" ")+Add;
 }
 // FIRSTHOUR-20261122: the west branch's repair narrows tonight's line (FirstHourSpread); the drive looks at what stands by the road.
 // (Review:) no place named past the windmill: the map's circle names nothing either, and the chore's own check (NearFarm) is the farm.
 const TCHAR* Fn1FirstHourAdd(const FString& Beat)
 {
  if(Beat==TEXT("n1_west"))return TEXT("Every branch back narrows tonight's line.");
  if(Beat==TEXT("n1_drive"))return TEXT("Look at what stands along the road, too.");
  return nullptr;
 }
 constexpr double Fn1Spacing=75; // Paced seconds after any beat before a lesson (lessons queued behind a long first shift come apart)
 constexpr double Fn1DayUntil=18.+55./60.; // the day's lessons wait for a long first shift until 18:55, in their order
 constexpr double FirstSignoffFrom=23.+55./60.,FirstSignoffUntil=24.+10./60.; // FIRSTHOUR-20261122 (d177): n1_signoff's window
 struct FFn1Lesson
 {
  const TCHAR* Beat;    // the beat's id in FirstBeatsFor(true)
  const TCHAR* Teaches; // the timeline's words
  const TCHAR* Note;    // the notebook's line ({at}: the clock)
  const TCHAR* Dale;    // on the walkie (none: a machine's beat)
  const TCHAR* Ops;     // in the building, without the walkie on his channel
  const TCHAR* List;    // anywhere else: his list for the first day
  const TCHAR* Ahead;   // on the walkie instead, when it is in hand already (Night1Ahead)
  const TCHAR* Chore;   // on the walkie once the chore is done (none: no chore)
  int32 Pay;            // field pay for the chore
  const TCHAR* Level;   // "hint" before midnight, "machine" after; never a danger
 };
 const TArray<FFn1Lesson>& Fn1Lessons()
 {
  static const TArray<FFn1Lesson> L={
   {TEXT("n1_generator"),TEXT("the standby generator"),TEXT("{at} First chore of a new hand: start the standby generator once in daylight, so I know it starts before I need it."),
    TEXT("New hands start the standby generator once, in daylight. It is in the yard. Start it, hear it catch, then shut it off. The tank keeps what is left. I will not have you learning it in the dark. Out."),
    TEXT("OPS / NIGHT LOG: New operator, first chore: start the standby generator in the yard once in daylight, hear it catch, then shut it down. The tank keeps what is left."),
    TEXT("FIRST DAY LIST / Start the standby generator in the yard once in daylight, hear it catch, then shut it down. The tank keeps what is left."),
    TEXT("I hear the generator went already. Good. Somebody listens. If she is still running, shut her down. Fuel is money. Out."),
    TEXT("That is her. Shut her down now and save the fuel. Out."),3,TEXT("hint")},
   {TEXT("n1_slip"),TEXT("the noon slip is a bearing"),TEXT("{at} The slip the printer gave at noon is a bearing, not scrap. It goes on the map: where its line runs out is where to look."),
    TEXT("The printer gave you a slip at noon? That is a bearing, not scrap. Open the map, see where the line runs out. Tonight it matters. Out."),
    TEXT("OPS / The noon slip on the printer is a bearing. Put it on the field map and see where its line runs out."),
    TEXT("FIRST DAY LIST / The printer's slips are bearings. Put them on the map and see where the line runs out."),
    nullptr,nullptr,0,TEXT("hint")},
   {TEXT("n1_west"),TEXT("a branch repair by hand"),TEXT("{at} West branch, S-13 junction box: blown control fuses. Three dishes come back with it. Fuses are in the pouch."),
    TEXT("West branch has been dead since spring. Three dishes on one junction box, S-13. Blown control fuses, nothing worse. You have fuses in the pouch. Open the box, find the dead ones, put good ones in. Out."),
    TEXT("OPS / MAINTENANCE: WEST BRANCH out since spring. S-13 junction box, blown control fuses. Fuses are in your service pouch."),
    TEXT("FIRST DAY LIST / West branch: blown control fuses in the S-13 junction box. Fuses are in the pouch."),
    TEXT("West branch is up already. I saw it come back on my bench. Not bad for a first day. Out."),
    TEXT("Three more dishes on my bench. You see? Hands, not buttons. Out."),4,TEXT("hint")},
   {TEXT("n1_camera"),TEXT("the camera and the photo lab"),TEXT("{at} The camera lives in the photo lab, loaded. One frame of the dishes in daylight, then the tanks in the lab, to learn them before it counts."),
    TEXT("Camera is in the photo lab, loaded. Take it. One frame of the dishes while there is light, then develop it in the lab. Learn the tanks now, not at three in the morning. Out."),
    TEXT("OPS / The field camera is in the photo lab, loaded. Take one frame of the dishes in daylight and develop it in the lab."),
    TEXT("FIRST DAY LIST / Camera from the photo lab. One frame of the dishes in daylight, developed in the lab."),
    TEXT("You have the camera already. One frame of the dishes before dark, then the lab. Learn the tanks in daylight. Out."),
    TEXT("One frame. Now the lab: the tank, the fixer, hang it up. That is the whole trick. Out."),3,TEXT("hint")},
   {TEXT("n1_drive"),TEXT("the truck and the land in daylight"),TEXT("{at} Before dark: the truck down the county road once, toward the windmill on the noon line. In the dark everything is far."),
    TEXT("Before the light goes, take the truck down the county road once. Look at the windmill on your noon line while you can see it. In the dark everything is far. Out."),
    TEXT("OPS / Before dark, drive the county road once toward the windmill on the noon line. The truck is in the yard."),
    TEXT("FIRST DAY LIST / Before dark, drive the county road once toward the windmill on the noon line."),
    TEXT("On the road already? Good. Look at the windmill on the noon line while there is light. Out."),
    TEXT("Fuel goes on the station account. Do not run her dry out there. Out."),2,TEXT("hint")},
   // FIRSTHOUR-20261122 (review): only in the first hour's schedule (FirstBeatsFirstHour), where the 19:45 opening was
   {TEXT("n1_watch"),TEXT("the night watch on the printer"),TEXT("{at} The printer opened the night watch: the dishes on remote, nothing off the main beam yet. A burst prints there with its bearing."),
    nullptr,nullptr,nullptr,nullptr,nullptr,0,TEXT("hint")},
   {TEXT("n1_plan"),TEXT("tonight's plan on the printer"),TEXT("{at} Tonight's plan off the printer: lights reported over the dishes around nine, the big dishes loud between ten and a quarter past eleven. NOW has the rest."),
    nullptr,nullptr,nullptr,nullptr,nullptr,0,TEXT("hint")},
   {TEXT("n1_fault"),TEXT("a dish off remote: the ARRAY PC, the dish, a fuse"),TEXT("{at} A dish dropped off remote. The ARRAY PC says which, the dish itself says why. Most nights one does."),
    TEXT("Hear that? One just dropped off remote. Most nights one does. The ARRAY PC tells you which, the dish tells you why. Go and fix it. Out."),
    TEXT("ARRAY / A dish has dropped off remote. The ARRAY PC lists it; the dish itself shows what failed."),
    TEXT("FIRST DAY LIST / Most nights one dish drops off remote. The ARRAY PC says which, the dish says why."),
    TEXT("Still out there? When you are back, look at the ARRAY PC first thing. Most nights one dish drops off remote by morning. Out."),
    TEXT("Back on my bench. That is the job, most nights. Out."),3,TEXT("hint")},
   {TEXT("n1_burst_cue"),TEXT("the receiver before the burst"),TEXT("{at} The hiss on the main beam came up and fell back, slow. Some nights the big dishes go loud before eleven: be near the receiver."),
    TEXT("Hear the hiss come up on the main beam? Some nights the big dishes go loud before eleven. Be near the receiver. Make coffee. Out."),
    TEXT("RECEIVER / The hiss on the main beam comes up and falls back, slow. The chart pen twitches once. Stay near the receiver tonight."),
    TEXT("FIRST DAY LIST / Some nights the big dishes go loud before eleven. Be near the receiver."),
    nullptr,nullptr,0,TEXT("hint")},
   {TEXT("n1_burst_word"),TEXT("the burst's follow-up"),TEXT("{at} After the burst: its bearing off the printer goes on the map, beside the noon line. Where they agree is the place."),
    TEXT("Nothing yet? It comes when it comes. Stay near the receiver, keep the coffee hot. Out."),
    TEXT("RECEIVER / Nothing on the main beam yet. The big dishes run loud until a quarter past eleven some nights. Stay near the receiver."),
    TEXT("FIRST DAY LIST / A burst's bearing goes on the map beside the noon line. Where they agree is the place."),
    TEXT("That burst. The printer has its bearing. Lay it on the map beside your noon line. Where they agree, that is the place. Tomorrow in daylight, or tonight if you want it. Out."),
    nullptr,0,TEXT("hint")},
   {TEXT("n1_dale_off"),TEXT("after midnight: write the time"),TEXT("{at} The rule for after midnight: anything that moves by itself, write the time. Times are what the office reads."),
    TEXT("I go off at midnight. After that it is machines talking to machines. Anything moves by itself, you write the time. Times are what Ward reads. Out."),
    TEXT("OPS / NIGHT LOG: After midnight, anything that moves by itself goes in the log with its time."),
    TEXT("FIRST DAY LIST / After midnight, anything that moves by itself: write the time."),
    nullptr,nullptr,0,TEXT("hint")},
   // FIRSTHOUR-20261122 (d177 pacing: 23:20 to 00:41 was 5.5 real minutes with nothing heard when the night log was late): only in the
   // first hour's schedule (FirstBeatsFirstHour). He keeps his word of 23:20 and goes off; his set stays on by the bed (his 02:00 line).
   {TEXT("n1_signoff"),TEXT("the station is yours"),TEXT("{at} Signed off on the walkie at midnight, near enough. His set stays on, low, by the bed. The station is mine until the morning cards."),
    TEXT("That is me off. Midnight, near enough. I leave my set on, low, by the bed. The station is yours till the morning cards. Out."),
    TEXT("OPS / NIGHT LOG: Day operator off at midnight. The station is the night hand's until the morning cards."),
    TEXT("FIRST DAY LIST / Midnight: the station is yours until the morning cards."),
    nullptr,nullptr,0,TEXT("hint")},
   {TEXT("n1_log"),TEXT("the night log"),TEXT("{at} The night log printed by itself, what the night has had so far. Film still in the camera goes through the lab before sleep."),
    nullptr,nullptr,nullptr,nullptr,nullptr,0,TEXT("machine")},
   {TEXT("n1_array_log"),TEXT("the array's remote log: tomorrow's repairs"),TEXT("{at} The ARRAY PC printed its remote log: which branches are still out and what they need. Tomorrow's work."),
    nullptr,nullptr,nullptr,nullptr,nullptr,0,TEXT("machine")},
   // the script's own beats: a line in the notebook each (they say nothing more)
   {TEXT("cb_whistle"),TEXT("the CB"),TEXT("{at} A whistle on the CB, loud as a kettle, and a trucker who heard it too and blamed the big dishes."),nullptr,nullptr,nullptr,nullptr,nullptr,0,TEXT("hint")},
   {TEXT("office_set"),TEXT("the OPS set and the phone"),TEXT("{at} In OPS the old set went to snow and came back, or the phone rang twice and stopped. Nothing on the log for it."),nullptr,nullptr,nullptr,nullptr,nullptr,0,TEXT("hint")},
   {TEXT("dog_off"),TEXT("listening outside"),TEXT("{at} A dog barked a long way off, out the way the noon line runs, and then the crickets stopped."),nullptr,nullptr,nullptr,nullptr,nullptr,0,TEXT("hint")},
   {TEXT("brakes"),TEXT("the rack"),TEXT("{at} Relays clicked in the rack, or an antenna creaked in the yard. Nobody at the console."),nullptr,nullptr,nullptr,nullptr,nullptr,0,TEXT("machine")},
   {TEXT("array_turn"),TEXT("the array turned"),TEXT("{at} The array turned by itself (its own record)."),nullptr,nullptr,nullptr,nullptr,nullptr,0,TEXT("machine")},
   {TEXT("phone_nobody"),TEXT("the phone"),TEXT("{at} The phone rang three times and stopped before anyone could reach it."),nullptr,nullptr,nullptr,nullptr,nullptr,0,TEXT("machine")},
   {TEXT("night_over"),TEXT("rest until morning"),TEXT("{at} The night log closed: nothing scheduled before 08:00. Rest until morning."),nullptr,nullptr,nullptr,nullptr,nullptr,0,TEXT("machine")},
   {TEXT("late_stir"),TEXT("the late stir"),TEXT("{at} Something slow across the roof, or along the yard fence, and then nothing."),nullptr,nullptr,nullptr,nullptr,nullptr,0,TEXT("machine")},
  };
  return L;
 }
 const FFn1Lesson* Fn1Find(const FString& Beat){return Fn1Lessons().FindByPredicate([&](const FFn1Lesson& L){return Beat==L.Beat;});}
 FString Fn1Key(const FString& Beat){return TEXT("night1-")+(Beat.StartsWith(TEXT("n1_"))?Beat.Mid(3):Beat).Replace(TEXT("_"),TEXT("-"));}
 const TCHAR* const Fn1FaultDish=TEXT("night1-fault-dish"); // the lesson's fault came at SARO (the chore is its repair)
 // NO-ARRAY-PHOTO-20261124 (Tom 24 Nov, day 1: «we drop that you must take a picture of the array.. seems a bit unnecessary»). At 1 the
 // camera lesson at 16:00 only says where the camera is (no frame of the dishes asked for; its slot stays, so the day keeps its pace),
 // and its chore is done, paid ($3, on the 08:00 slip with the first hour) and the photo lab introduced (his chore line, "One frame. Now
 // the lab: ...") the first time the player has an exposed frame waiting for the tanks, any subject, the lesson heard or not. A save with
 // the old errand pending is done by that frame too; one with it done keeps it. The array stays an ordinary landmark (S47PhotoLoop).
 // These lessons are caption-only on the walkie (no take in Dale's bank for any of them): the words are the old lines' own, cut short.
 TAutoConsoleVariable<int32> CvNoArrayPhoto(TEXT("s47.loop.NoArrayPhoto"),1,TEXT("First day: 1 no frame of the dishes asked for; the 16:00 lesson says where the camera is, and the camera chore (its pay, the photo lab's introduction) comes with the first exposed frame of anything; 0 the array-photo errand as before."));
 bool NapOn(){return CvNoArrayPhoto.GetValueOnGameThread()!=0;}
 const TCHAR* const NapNote=TEXT("{at} The camera lives in the photo lab, loaded.");
 const TCHAR* const NapDale=TEXT("Camera is in the photo lab, loaded. Take it. Out.");
 const TCHAR* const NapOps=TEXT("OPS / The field camera is in the photo lab, loaded.");
 const TCHAR* const NapList=TEXT("FIRST DAY LIST / Camera from the photo lab.");
 const TCHAR* const NapAhead=TEXT("You have the camera already. Out.");
 // an exposed frame of the player's own waiting for the tanks at SARO (not away at the town lab, not in a trail camera, not an extra frame)
 bool NapFrameWaits(const TArray<FS47AlbumShot>& Shots)
 {
  return Shots.ContainsByPredicate([](const FS47AlbumShot& S){return S.LabStage==0&&!S.bUnavailable&&!S.Url.IsEmpty()&&!S.IsAway()&&!S.bInTrail&&!S.bExtraFrame;});
 }
}

bool FS47Happenings::Night1On(){return CvFn1Night1.GetValueOnGameThread()!=0;}
bool FS47Happenings::FoundQuietOn(){return CvFoundQuiet.GetValueOnGameThread()!=0;}
bool FS47Happenings::TurnAgainOn(){return CvTurnAgain.GetValueOnGameThread()!=0;}
bool FS47Happenings::FirstHourOn(){return CvFirstHour.GetValueOnGameThread()!=0&&Night1On();}
const TArray<FS47Happenings::FFirstBeat>& FS47Happenings::FirstBeats(){return FirstHourOn()?FirstBeatsFirstHour():FirstBeatsFor(Night1On());}
const TArray<FS47Happenings::FFirstBeat>& FS47Happenings::FirstBeatsFirstHour()
{
 // FIRSTHOUR-20261122 (review): the paced night as it is, and the night watch's line where the 19:45 opening was (the burst opens the
 // mission now): 19:00 to 19:55 had nothing sure for a player who stays in
 static const TArray<FFirstBeat> Table=[]
 {
  TArray<FFirstBeat> T=FirstBeatsFor(true);
  const int32 At=T.IndexOfByPredicate([](const FFirstBeat& B){return FCString::Strcmp(B.Id,TEXT("n1_plan"))==0;});
  T.Insert({TEXT("n1_watch"),19.+25./60.,19.+50./60.,true,true},At==INDEX_NONE?T.Num():At);
  // (d177) and his sign-off on the walkie at five to midnight, between his rule at 23:20 and the night log at 00:15
  const int32 Log=T.IndexOfByPredicate([](const FFirstBeat& B){return FCString::Strcmp(B.Id,TEXT("n1_log"))==0;});
  T.Insert({TEXT("n1_signoff"),FirstSignoffFrom,FirstSignoffUntil,true,true},Log==INDEX_NONE?T.Num():Log);
  return T;
 }();
 return Table;
}
const TArray<FS47Happenings::FFirstBeat>& FS47Happenings::FirstBeatsFor(bool bNight1)
{
 static const TArray<FFirstBeat> Table={
  {TEXT("cb_whistle"),13.,17.75,true},
  {TEXT("office_set"),16.5,18.17,true},
  {TEXT("dog_off"),20.1,20.85,true},
  {TEXT("brakes"),24.4,24.65,false},
  {TEXT("array_turn"),FirstTurnHour,FirstTurnLive,false},
  {TEXT("phone_nobody"),25.42,26.17,false},
  {TEXT("night_over"),26.,26.33,false}, // LOOP-R7B-20261116 (by 02:20: clear of a Story night's dark minute)
  {TEXT("late_stir"),27.,27.5,false}, // LOOP-R7B-20261116
 };
 // NIGHT1-PACE-20261120: the same and the lessons between (bSure: said wherever the player is, the walkie, the OPS line or the list)
 static const TArray<FFirstBeat> Paced1={
  {TEXT("n1_generator"),11.25,Fn1DayUntil,true,true},
  {TEXT("n1_slip"),12.+50./60.,Fn1DayUntil,true,true},
  {TEXT("cb_whistle"),13.,17.75,true},
  {TEXT("n1_west"),14.+25./60.,Fn1DayUntil,true,true},
  {TEXT("n1_camera"),16.,Fn1DayUntil,true,true},
  {TEXT("office_set"),16.5,18.17,true},
  {TEXT("n1_drive"),17.+35./60.,Fn1DayUntil,true,true},
  {TEXT("n1_plan"),19.+55./60.,20.+35./60.,true,true},
  {TEXT("dog_off"),20.1,20.85,true},
  {TEXT("n1_fault"),20.+40./60.,21.5,true,true},
  {TEXT("n1_burst_cue"),21.+35./60.,22.+20./60.,true,true},
  {TEXT("n1_burst_word"),22.+25./60.,23.25,true,true},
  {TEXT("n1_dale_off"),23.+20./60.,23.+55./60.,true,true},
  {TEXT("n1_log"),24.25,24.6,false,true},
  {TEXT("brakes"),24.4,24.65,false},
  {TEXT("array_turn"),FirstTurnHour,FirstTurnLive,false},
  {TEXT("n1_array_log"),25.+10./60.,25.4,false,true},
  {TEXT("phone_nobody"),25.42,26.17,false},
  {TEXT("night_over"),26.,26.33,false},
  {TEXT("late_stir"),27.,27.5,false},
 };
 return bNight1?Paced1:Table;
}

double FS47Happenings::Night1LongestGap(const TArray<FFirstBeat>& Beats,double Start,double End,bool bMission1945)
{
 // the anchors every first night has: the first shift over (Start), FIRST SHIFT / 19:00 with the first evening's appointment on the
 // note, the planned mission's log and Dale's line at 19:45 (FS47FirstOut::UntilHour; not with the first hour), and the night's last word (End)
 TArray<double> At={Start,FS47FreeformSession::FirstShiftEndHour,End};
 if(bMission1945)At.Add(FS47FirstOut::UntilHour);
 for(const FFirstBeat& B:Beats)if(B.bSure&&B.From>=Start&&B.From<=End)At.Add(B.From);
 At.Sort();double Gap=0;
 for(int32 I=1;I<At.Num();++I)Gap=FMath::Max(Gap,FirstRealMinutes(At[I])-FirstRealMinutes(At[I-1]));
 return Gap;
}

double FS47Happenings::FirstRealMinutes(double Hour)
{
 // S47Freeform.cpp's clock: 06 to 19 is thirteen hours in thirty real minutes, 19 to 06 eleven hours in forty-five.
 double Real=0;
 for(double H=8.;H<Hour-1e-9;H+=1./60.)
 {
  const double Of=FMath::Fmod(H,24.),Step=FMath::Min(1./60.,Hour-H);
  Real+=Step*(Of>=6.&&Of<19.?30./13.:45./11.);
 }
 return Real;
}

FS47Happenings::EFirstTurn FS47Happenings::FirstTurnFate(double Hour,bool bAtSaro,bool bPowered,bool bMissed,bool bBusy)
{
 if(!FMath::IsFinite(Hour)||Hour<FirstTurnHour)return EFirstTurn::Wait;
 if(Hour>=FirstFoundUntil)return EFirstTurn::Never;
 // The dishes move only with power, and only where the player can see them or find them.
 if(!bAtSaro||!bPowered)return EFirstTurn::Wait;
 if(bMissed||Hour>=FirstTurnLive)return EFirstTurn::Found;
 return bBusy?EFirstTurn::Wait:EFirstTurn::Live;
}

double FS47Happenings::FirstBearing() const
{
 // The burst's own bearing when it has come; else the same line it would have had (FS47Places::ArcBearing, never 47 in it).
 for(const FSite& S:Sites)if(S.Kind==TEXT("burst")&&S.Night==1&&S.Az>=0)return S.Az;
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->Places)return -1;
 const FString Arc=FS47Places::ArcPlace(F->Seed());double ToX=0,ToZ=0;
 if(Arc.IsEmpty()||!F->Places->Spot(Arc,ToX,ToZ))return -1;
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 return FS47Places::ArcBearing(F->Seed(),SaroX,SaroZ,ToX,ToZ,18.);
}

void FS47Happenings::EndFirstDay()
{
 if(FirstDay.bMotors&&IsValid(M)&&IsValid(M->Audio)&&!IsEngineExitRequested())M->Audio->StopMotors(TEXT("firstDay"));
 FirstDay.bMotors=false;FirstDay.Later.Reset();
 if(!IsEngineExitRequested())ReturnAgain(); // FOUND-QUIET-20261205
 if(!IsEngineExitRequested())FirstHourBeaconsBack(); // FIRSTHOUR-20261122
}

void FS47Happenings::FirstPick(const TArray<FFirstBeat>& Beats,const TSet<FString>& Done,const FFirstTick& T,TArray<int32>& Try,TArray<int32>& Over)
{
 Try.Reset();Over.Reset();
 if(T.bJumped)return; // (what the jump passed is looked at the next tick)
 if(T.bTutorial&&!T.bNight1)return; // the script as before: nothing in the first shift
 for(int32 I=0;I<Beats.Num();++I)
 {
  const FFirstBeat& B=Beats[I];
  if(FCString::Strcmp(B.Id,TEXT("array_turn"))==0||Done.Contains(B.Id)||T.Hour<B.From)continue;
  // WAKE-FOR-BEAT-20261127: woken for the turn, the array's log is not let go to a second sleep: it prints late, until the evening after
  const bool bLate=T.bWokeForBeat&&FCString::Strcmp(B.Id,TEXT("n1_array_log"))==0&&T.Hour<FirstFoundUntil;
  // NIGHT1-VISIBLE-20261204 (s47.dale.SleepLineLate): the night's last word held for the Afterglow keeps its window to 04:30
  const double Until=T.bSleepLate&&FCString::Strcmp(B.Id,TEXT("night_over"))==0?FMath::Max(B.Until,SleepLateUntil):B.Until;
  if(T.Hour>=Until&&!bLate){Over.Add(I);continue;}
  const bool bLesson=T.bNight1&&FString(B.Id).StartsWith(TEXT("n1_"));
  // something else on: the script waits; a sure lesson only so long, and never through anything dangerous
  if(T.bBusy&&!(bLesson&&B.bSure&&!T.bHardBusy&&T.BusyFor>=BusyWaitFor))continue;
  // NIGHT1-PACE-20261120: a lesson comes a little after any beat, never on top of one
  if(bLesson&&T.Paced-T.LastBeatAt<Fn1Spacing)continue;
  Try.Add(I);
 }
}

void FS47Happenings::FirstPrime(const TArray<FFirstBeat>& Beats,double Hour,bool bLoaded,const TFunctionRef<bool(const FString&)> Heard,TSet<FString>& Done)
{
 for(const FFirstBeat& B:Beats)
 {
  const FString Id=B.Id;
  if(Id.StartsWith(TEXT("n1_"))){if(Heard(Id))Done.Add(Id);}
  else if(bLoaded&&Hour>=B.From&&Id!=TEXT("array_turn"))Done.Add(Id);
 }
}

void FS47Happenings::StepFirstDay()
{
 auto* F=M?M->Freeform.Get():nullptr;
 // PT159-NIGHT1-FIX-20261121: the paced day goes on through the first shift (FirstPick); the script as before waits for its end
 if(!F||!F->RulesLive()||(F->InTutorial()&&!Night1On())||!M->Web)return;
 const double Hour=F->Clock()/3600.;
 // What a beat does a few seconds on.
 for(int32 I=0;I<FirstDay.Later.Num();)
 {
  if(Paced<FirstDay.Later[I].Key){++I;continue;}
  TFunction<void()> Fn=MoveTemp(FirstDay.Later[I].Value);FirstDay.Later.RemoveAt(I);
  if(Fn)Fn();
 }
 if(FirstDay.bMotors&&Paced-FirstDay.MotorsAt>3&&!M->Web->DishesMoving()){if(M->Audio)M->Audio->StopMotors(TEXT("firstDay"));FirstDay.bMotors=false;}
 StepFirstHourWatch(); // FIRSTHOUR-20261122 (review): a Seen beat once it is in the picture
 StepFirstMorning(); // FIRSTHOUR-20261122: 08:00 on day 2
 StepTurnAgain(); // FOUND-QUIET-20261205 (N-15): night 2 at 00:38 (before the return below: that is day 2's night)
 if(FirstDay.bFoundWait&&!F->HasFinding(FirstTurnKey))StepFoundQuiet(); // (also before the 43:00 edge: it must end by then)
 if(Hour>=FirstFoundUntil+1.)return;
 // The clock went on a long way at once (a rest, a wait, a trip): what it passed was slept through.
 const bool bJumped=FirstDay.LastHour>=0&&Hour-FirstDay.LastHour>.5;
 FirstDay.LastHour=Hour;
 if(!FirstDay.bPrimed)
 {
  FirstDay.bPrimed=true;
  // (NIGHT1-PACE-20261120: a lesson's once-flag is its note, so a Continue still gets the ones not heard, in their order, while their windows last)
  // (PT159-NIGHT1-FIX-20261121: a lesson heard before the save is done by its note, not "not met" when its window is over)
  FirstPrime(FirstBeats(),Hour,FirstDay.bLoaded,[F](const FString& Id){return F->HasFinding(Fn1Key(Id));},FirstDay.Done);
 }
 // FIRSTHOUR-20261122 (10c): a scene of the planned mission under way (the barn's series) holds the script as a danger would: no lesson over it
 const bool bMissionHolds=FirstHourOn()&&F->Director&&F->Director->Mission()&&F->Director->Mission()->HoldsSlot();
 const bool bBusy=M->OneAtATime()||!Now.Id.IsEmpty()||Uneasy.I>=0||BigLive()||bMissionHolds;
 const bool bHardBusy=Now.bDanger||Uneasy.I>=0||BigLive()||S47AlienInPlay::Live(M)||bMissionHolds;
 if(!bBusy)FirstDay.BusySince=-1;else if(FirstDay.BusySince<0)FirstDay.BusySince=Paced;
 const bool bNight1=Night1On();
 if(bNight1)StepNight1Chores(); // NIGHT1-PACE-20261120: a chore done is paid whatever else goes on
 // The cliffhanger: its record is its once-flag.
 if(!F->HasFinding(FirstTurnKey)&&!FirstDay.Done.Contains(TEXT("array_turn"))&&!FirstDay.bFoundWait)
 {
  const bool bAtSaro=M->Web->Area()==TEXT("saro")&&M->Web->IsLoaded()&&M->Web->DishCount()>0;
  if(Hour>=FirstTurnHour&&(!bAtSaro||bJumped))FirstDay.bMissed=true;
  // SELF-TURN-SIGN-20261124 (s47.array.SelfTurnSign): away from SARO at the turn's hour (on the road, in the truck), the light that answers
  // it is seen low in the sky on its bearing all the same; the dishes are found turned when he is back, as before. At SARO the live turn
  // starts it (TurnFirstArray). Far off (an interior with no sky), the next morning's strip and Dale keep it.
  if(!bAtSaro&&!BigOwns(1)&&S47SelfTurnSign::Due(S47SelfTurnSign::On(),Hour,FirstTurnHour,FirstDay.bSignDone,bJumped,bBusy))
  {
   FirstDay.bSignDone=true;
   const double SignAz=FirstBearing();
   if(SignAz>=0&&M->SkyVisitors)M->SkyVisitors->StartSelfTurnSign(SignAz,4.,F->Taken&&F->Taken->Indoors());
  }
  const EFirstTurn Fate=BigOwns(1)?EFirstTurn::Never:FirstTurnFate(Hour,bAtSaro,F->HasPowerForReactiveLight(),FirstDay.bMissed,bBusy);
  if(Fate==EFirstTurn::Never){FirstDay.Done.Add(TEXT("array_turn"));UE_LOG(LogS47FirstDay,Display,TEXT("S47: first day: the array's turn was never looked at by the evening after"));}
  // ANCHOR-SARO-MORE-20261203 (s47.anchor.Saro): the live turn, with the player on the control room's Seat and the dishes out of view,
  // waits for the view (S47SaroAnchors::HoldDishAct, at most 20 s); found later, or anywhere else, exactly as before
  else if(Fate!=EFirstTurn::Wait&&!(Fate==EFirstTurn::Live&&S47SaroAnchors::HoldDishAct(M,S47SaroAnchors::EDishAct::FirstTurn)))TurnFirstArray(Fate==EFirstTurn::Found);
 }
 const TArray<FFirstBeat>& Beats=bNight1?FirstBeats():FirstBeatsFor(false); // (FIRSTHOUR-20261122: with the first hour, its schedule)
 FFirstTick T;T.Hour=Hour;T.Paced=Paced;T.LastBeatAt=FirstDay.LastBeatAt;T.BusyFor=FirstDay.BusySince<0?0.:Paced-FirstDay.BusySince;
 T.bNight1=bNight1;T.bTutorial=F->InTutorial();T.bBusy=bBusy;T.bHardBusy=bHardBusy;T.bJumped=bJumped;T.bWokeForBeat=FirstDay.bWokeForBeat&&S47Tension::WakeForBeatOn();
 T.bSleepLate=SleepLineLateOn();
 TArray<int32> Try,Over;FirstPick(Beats,FirstDay.Done,T,Try,Over);
 for(const int32 I:Over){FirstDay.Done.Add(Beats[I].Id);UE_LOG(LogS47FirstDay,Display,TEXT("S47: first day: %s not met (window over)"),Beats[I].Id);}
 for(const int32 I:Try)
 {
  const FString Id=Beats[I].Id;
  FhHow=EFirstHow::Heard; // FIRSTHOUR-20261122: what the beat is, heard unless it is only words (Night1Tell, the printer away say so)
  if(FirstBeat(Id)){FirstDay.Done.Add(Id);FirstDay.LastBeatAt=Paced;FirstHourBeat(Beats[I].Id,FhHow);UE_LOG(LogS47FirstDay,Display,TEXT("S47: first day: %s at %s%s"),*Id,*S47Hap::ClockText(F->Clock()),T.bTutorial?TEXT(" (in the first shift)"):bBusy?TEXT(" (past what holds the ground)"):TEXT(""));break;}
 }
}

bool FS47Happenings::FirstBeat(const FString& Id)
{
 auto* F=M->Freeform.Get();
 US47Audio* A=M->Audio.Get();
 if(!A)return false;
 const bool bAtSaro=M->Web->Area()==TEXT("saro");
 const bool bInside=FS47FieldRadio::InSaroBuilding(M);
 const TWeakPtr<uint8> Guard=Alive;
 if(Id.StartsWith(TEXT("n1_")))return Night1Beat(Id); // NIGHT1-PACE-20261120
 if(Id==TEXT("cb_whistle"))
 {
  // At the wheel out on the land, the CB under the dash quiet: a whistle, and a stranger who heard it too.
  if(!Driving()||bAtSaro||!CanHearCb()||(M->CB.IsValid()&&M->CB->bBusy)||FS47FieldRadio::DaleOnAir(M))return false;
  A->Beep(1850.f,1.6f,.03f,0.f,TEXT("sine"));A->Beep(1790.f,.7f,.02f,1.6f,TEXT("sine"));
  FirstDay.Later.Emplace(Paced+3.2,[this,Guard]{if(Guard.IsValid()&&CanHearCb())Cb({FString(FdWhistle)},TEXT("old"),false);});
  FirstDay.Done.Add(TEXT("office_set"));
  Night1Note(Id,FString());
  return true;
 }
 if(Id==TEXT("office_set"))
 {
  // In the building in the late afternoon: Dale's set breaks up and comes back; switched off, the phone rings twice and stops.
  if(!bInside||M->World->bDriving)return false;
  const FS47OfficeTv* Tv=M->Office?M->Office->Television():nullptr;
  const bool bSet=Tv&&!Tv->State().StartsWith(TEXT("off"));
  if(!bSet&&F->Predecessor&&F->Predecessor->Ringing())return false;
  FirstDay.Done.Add(TEXT("cb_whistle"));
  if(bSet){FS47TvProgramme::JamFor(.85,3.5);S47SmallHints::Play(M,TEXT("rack_click"),S47SmallHints::AnchorOf(M,TEXT("rack_click")));Night1Note(Id,FString());return true;}
  const FVector Phone=S47SmallHints::AnchorOf(M,TEXT("phone_one_ring"));
  S47SmallHints::Play(M,TEXT("phone_one_ring"),Phone);
  FirstDay.Later.Emplace(Paced+3.,[this,Guard,Phone]{if(Guard.IsValid()&&M)S47SmallHints::Play(M,TEXT("phone_one_ring"),Phone);});
  Night1Note(Id,FString());
  return true;
 }
 if(Id==TEXT("dog_off"))
 {
  // At SARO after dark: a dog a long way off, out the way the night's line runs, and then the crickets go quiet.
  if(!bAtSaro||M->World->bDriving)return false;
  // (toward the night's line where it lies on the land, as the big night places its dog; else off to one side)
  FVector Way(1,0,0);
  double ToX=0,ToZ=0;FVector Ground;
  if(F->Places&&F->Places->Spot(FS47Places::ArcPlace(F->Seed()),ToX,ToZ)&&WorldOf(ToX,ToZ,Ground)){FVector D=Ground-Eye();D.Y=0;if(D.Normalize())Way=D;}
  A->Far(TEXT("dog1"),Eye()+Way*340.+FVector(0,2,0),bInside?.16f:.32f,.9f);
  FirstDay.Later.Emplace(Paced+5.5,[this,Guard]{if(Guard.IsValid()&&M&&Outdoors())S47SmallHints::Play(M,TEXT("night_hush"),FVector::ZeroVector);});
  Night1Note(Id,FString());
  return true;
 }
 if(Id==TEXT("brakes"))
 {
  // The array about to move: relays in the rack, or out in the yard an antenna giving.
  if(!bAtSaro||M->World->bDriving||F->HasFinding(FirstTurnKey))return false;
  const TCHAR* Hint=bInside?TEXT("rack_click"):TEXT("antenna_creak");
  S47SmallHints::Play(M,Hint,S47SmallHints::AnchorOf(M,Hint));
  Night1Note(Id,FString());
  return true;
 }
 if(Id==TEXT("night_over"))
 {
  // LOOP-R7B-20261116: the night's last word. Dale on the walkie when it is in hand on his channel; else the OPS line in the building.
  // NIGHT1-VISIBLE-20261204 s47.dale.SleepLineLate: not on the walkie while the night's shape still runs (before its Afterglow)
  // (review) the window runs to 04:30 then (FirstPick, SleepLateUntil); past the old one (02:20) it is said only on SARO's ground or in the
  // building: the player has come home and the night is over
  const bool bSleepLate=SleepLineLateOn();
  const bool bSleepWaits=bSleepLate&&S47NightShape::Now()!=S47NightShape::EPhase::Afterglow;
  const bool bPastOld=bSleepLate&&F&&S47NightShape::HourOf(F->Clock())>=26.33;
  const bool bOnSaroGround=bAtSaro&&M->Player&&FVector2D(M->Player->Pos.X,M->Player->Pos.Z).Size()<S47NightShape::SaroM;
  if((bSleepWaits||(bPastOld&&!bOnSaroGround))&&!bInside)
  {
   static double LoggedAt=-1e9; // (once a game hour, not each frame it is asked)
   if(F&&FMath::Abs(F->Clock()-LoggedAt)>=3600.){LoggedAt=F->Clock();UE_LOG(LogS47FirstDay,Display,TEXT("S47: first day: night_over held off the walkie until the Afterglow on SARO's ground (s47.dale.SleepLineLate): %s"),*S47NightShape::Line());}
   return false;
  }
  if(!bSleepWaits&&M->FieldRadio&&M->FieldRadio->HearsDale()&&!M->FieldRadio->DaleSpeaking()&&!M->FieldRadio->Hailing()&&M->FieldRadio->Message(FdNightOver)){Night1Note(Id,FString());return true;}
  if(!bInside)return false;
  // FIRSTHOUR-20261122: the printer's two square beeps first, as every OPS line of the first night
  if(FirstHourOn()){A->Beep(1320.f,.08f,.02f,0.f,TEXT("square"));A->Beep(1320.f,.08f,.02f,.18f,TEXT("square"));}else FhHow=EFirstHow::Text;
  Say(FdNightOverOps,FirstHourOn()?.5:0,9);
  Night1Note(Id,FString());
  return true;
 }
 if(Id==TEXT("late_stir"))
 {
  // LOOP-R7B-20261116: for the one who stays up: inside, slow steps across the roof, three and then nothing; outside, the fence.
  if(!bAtSaro||M->World->bDriving)return false;
  const TCHAR* Hint=bInside?TEXT("roof_tick"):TEXT("fence_tap");
  const FVector At=S47SmallHints::AnchorOf(M,Hint);
  S47SmallHints::Play(M,Hint,At);
  for(int32 Step=1;Step<3;++Step)FirstDay.Later.Emplace(Paced+4.5*Step+.8*(Step-1),[this,Guard,Hint,At]{if(Guard.IsValid()&&M)S47SmallHints::Play(M,Hint,At);});
  Night1Note(Id,FString());
  return true;
 }
 if(Id==TEXT("phone_nobody"))
 {
  // Half past one: the phone, three rings, and it stops before anyone could get to it. Roof ticks if tonight's unease was the phone.
  if(!bInside||M->World->bDriving)return false;
  if(F->Predecessor&&F->Predecessor->Ringing())return false;
  const int32 PhoneUnease=FdIndex(TEXT("phone_breath"));
  if(PhoneUnease>=0&&UneaseDone.Contains(PhoneUnease)){S47SmallHints::Play(M,TEXT("roof_tick"),S47SmallHints::AnchorOf(M,TEXT("roof_tick")));Night1Note(Id,TEXT("{at} Slow ticks across the roof at half past one, where the phone would have rung. Nothing on the log for it."));return true;}
  const FVector Phone=S47SmallHints::AnchorOf(M,TEXT("phone_one_ring"));
  S47SmallHints::Play(M,TEXT("phone_one_ring"),Phone);
  for(int32 Ring=1;Ring<3;++Ring)FirstDay.Later.Emplace(Paced+3.*Ring,[this,Guard,Phone]{if(Guard.IsValid()&&M)S47SmallHints::Play(M,TEXT("phone_one_ring"),Phone);});
  Night1Note(Id,FString());
  return true;
 }
 return false;
}

bool FS47Happenings::DishesInSight() const
{
 AS47Web* W=M?M->Web.Get():nullptr;
 if(!W||!M->Player||W->Area()!=TEXT("saro")||W->DishCount()<=0)return false;
 // from the yard, or in the building only at the control room's windows (no line through a wall)
 if(FS47FieldRadio::InSaroBuilding(M)&&!FS47ArrayShot::InControlRoom(M->Player->Pos))return false;
 for(int32 I=0;I<W->DishCount();++I)
 {
  if(!W->DishRemoteAvailable(I))continue;
  if(FMath::Square(W->DishX(I)-M->Player->Pos.X)+FMath::Square(W->DishZ(I)-M->Player->Pos.Z)>450.*450.)continue; // (the array runs 40 to 421 m out)
  if(FirstHourInView(M,S47Three::ToUE(FVector(W->DishX(I),9.,W->DishZ(I)))))return true;
 }
 return false;
}
// FOUND-QUIET-20261205 (N-15): the seconds the dishes were in view since the last call (one stamp for the two counters).
static double FqDt(double Paced,double& Stamp){const double Dt=Stamp<0?0.:FMath::Clamp(Paced-Stamp,0.,.5);Stamp=Paced;return Dt;}
void FS47Happenings::StepFoundQuiet()
{
 auto* F=M->Freeform.Get();
 const bool bAtSaro=M->Web->Area()==TEXT("saro")&&M->Web->IsLoaded()&&M->Web->DishCount()>0;
 const double Hour=F->Clock()/3600.;
 // the edges as before: no quiet wait from 42:00 (the old Never); the finding is kept silently so the key is not left missing
 if(Hour>=FirstFoundUntil){FirstDay.bFoundWait=false;SilentFound();return;}
 // after a load the dishes are on their own bearing again: put them back on the line (idempotent)
 if(FirstDay.FoundStamp<0&&bAtSaro)
 {
  const double Az0=FirstBearing();
  if(Az0>=0)for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishRemoteAvailable(I))M->Web->SnapDish(I,Az0,4.);
 }
 const double Dt=FqDt(Paced,FirstDay.FoundStamp);
 if(bAtSaro&&DishesInSight())FirstDay.FoundSeenS+=Dt;
 if(FoundQuietHolds(true,Hour,FirstDay.FoundSeenS)||!bAtSaro)return;
 const double Seen=FirstDay.FoundSeenS;
 FirstDay.bFoundWait=false;
 UE_LOG(LogS47FirstDay,Display,TEXT("S47: first day: dishes found in view from the yard (seen %.1fs), strip waiting at the printer"),Seen);
 TurnFirstArray(true,true);
}
void FS47Happenings::SilentFound()
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||F->HasFinding(FirstTurnKey))return;
 FirstDay.Done.Add(TEXT("array_turn"));
 const double Az=FirstBearing();
 const FString At=FdClock(FirstTurnHour*3600.);
 const FString Strip=FString::Printf(TEXT("%s  ARRAY ON REMOTE  SLEW %03.0f  EL 4  OPERATOR: NONE"),*At,FMath::Max(Az,0.));
 const bool bQuiet=S47UiQuiet::Enabled()&&!(M&&M->Midnight)&&!FS47DevWaves::On(M);
 if(bQuiet&&M&&M->Story)
 {
  FS47Doc Doc;
  Doc.Id=TEXT("first-array-turn-strip");
  Doc.Title=TEXT("Printer strip, 00:41");
  Doc.Kind=TEXT("printout");
  Doc.Stamp=TEXT("OPERATOR: NONE");
  Doc.Page=FString::Printf(TEXT("SARO ARRAY TELEMETRY STRIP\n\n%s\n\nBEARING: %03.0f DEG\nELEVATION: 4 DEG\nCOMMAND LOG: NO ENTRY\nOPERATOR: NONE"),*Strip,FMath::Max(Az,0.));
  Doc.Transcript=Doc.Page;
  M->Story->AddDoc(Doc);
 }
 F->RecordEvidence(FirstTurnKey,FString::Printf(TEXT("At %s every antenna on remote turned by itself, all together, to about %03.0f degrees and 4 up, and stayed there. Nothing on the command log. I found it that way; I did not see it move."),*At,FMath::Max(Az,0.)));
 UE_LOG(LogS47FirstDay,Display,TEXT("S47: first day: the turn found, never looked at: recorded silently"));
}
// Each dish back on its own bearing from before the swing (never left out: StepTurnAgain, EndFirstDay).
void FS47Happenings::ReturnAgain()
{
 if(!FirstDay.bAgainOut)return;
 FirstDay.bAgainOut=false;
 AS47Web* W=M?M->Web.Get():nullptr;
 if(!W)return;
 for(int32 I=0;I<W->DishCount()&&I<FirstDay.AgainAz.Num();++I)if(W->DishRemoteAvailable(I))W->PointDish(I,FirstDay.AgainAz[I],FirstDay.AgainEl[I],6.);
 UE_LOG(LogS47FirstDay,Display,TEXT("S47: first day: again 00:38, the dishes back on their own bearings"));
}
// FOUND-QUIET-20261205 (N-15): night 2, 00:38: the turn that was found and not seen comes again where the player stands to see it.
void FS47Happenings::StepTurnAgain()
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(FirstDay.bAgainOut){if(Paced>=FirstDay.AgainReturnAt||!F)ReturnAgain();return;}
 if(FirstDay.Again!=1||!F||!M->Web||!F->RulesLive())return;
 const double Hour=F->Clock()/3600.;
 if(!TurnAgainOn()||Hour<AgainHour)return;
 const bool bBig=BigOwns(2);
 if(bBig||Hour>=AgainUntil){FirstDay.Again=2;UE_LOG(LogS47FirstDay,Display,TEXT("S47: first day: again 00:38 lapsed (%s)"),bBig?TEXT("the night is a big one's"):TEXT("not in view by 01:10"));return;}
 const double Dt=FqDt(Paced,FirstDay.AgainStamp);
 // held off (the look does not count either) while something else has the dishes: a danger or another beat, an array job or alarm, dishes moving
 const bool bBusy=M->OneAtATime()||!Now.Id.IsEmpty()||Uneasy.I>=0||BigLive()||(F->Field&&(F->Field->HasArrayFault()||F->Field->AlarmLive()))||M->Web->DishesMoving();
 if(bBusy)return;
 if(M->Web->Area()==TEXT("saro")&&M->Web->IsLoaded()&&DishesInSight())FirstDay.AgainSeenS+=Dt;
 if(!AgainDue(true,FirstDay.Again,Hour,bBig,FirstDay.AgainSeenS))return;
 const double Az=FirstBearing(),El=4.;
 FirstDay.Again=2;
 if(Az<0)return;
 AS47Web* W=M->Web.Get();int32 N=0;
 FirstDay.AgainAz.Reset();FirstDay.AgainEl.Reset();
 for(int32 I=0;I<W->DishCount();++I)
 {
  FirstDay.AgainAz.Add(W->DishAz(I));FirstDay.AgainEl.Add(W->DishEl(I));
  if(W->DishRemoteAvailable(I)){W->PointDish(I,W->DishAz(I)+AgainSwingDeg,W->DishEl(I),6.); /* fra egen retning, uten wrap: Web slewer lineært, så +20 er alltid kort vei */++N;}
 }
 FirstDay.bAgainOut=N>0;FirstDay.AgainReturnAt=Paced+4.;
 UE_LOG(LogS47FirstDay,Display,TEXT("S47: first day: again 00:38, %d dishes swing %.0f and back (seen %.1fs)"),N,AgainSwingDeg,FirstDay.AgainSeenS);
 M->RequestAutosave();
}

void FS47Happenings::TurnFirstArray(bool bFound,bool bSeenNow)
{
 auto* F=M->Freeform.Get();
 AS47Web* W=M->Web.Get();
 const double Az=FirstBearing(),El=4.;
 // FOUND-QUIET-20261205 (N-15, s47.loop.FoundQuiet): found turned and nobody saw it: the dishes stand on the line (as before) and nothing
 // is said; StepFoundQuiet shows it (lamps, strip, toast) when the look has been at the dishes, or at the morning's edge
 if(bFound&&!bSeenNow&&FoundQuietOn()&&Az>=0&&W)
 {
  int32 N=0;
  for(int32 I=0;I<W->DishCount();++I)if(W->DishRemoteAvailable(I)){W->SnapDish(I,Az,El);W->PointDish(I,Az,El,9.);++N;}
  if(N>0)
  {
   FirstDay.bFoundWait=true;FirstDay.FoundSeenS=0;FirstDay.FoundStamp=-1;
   if(FirstDay.Again==0&&TurnAgainOn())FirstDay.Again=1;
   UE_LOG(LogS47FirstDay,Display,TEXT("S47: first day: %d dishes found turned, waiting for the look (no toast)"),N);
   return;
  }
 }
 FirstDay.Done.Add(TEXT("array_turn"));
 if(bFound&&FirstDay.Again==0&&TurnAgainOn())FirstDay.Again=1;
 if(Az<0||!W){UE_LOG(LogS47FirstDay,Display,TEXT("S47: first day: no line for the array to turn to"));return;}
 int32 Turned=0;
 for(int32 I=0;I<W->DishCount();++I)
 {
  if(!W->DishRemoteAvailable(I))continue;
  if(bFound)W->SnapDish(I,Az,El);
  W->PointDish(I,Az,El,bFound?9.:3.5);++Turned;
 }
 if(Turned==0){UE_LOG(LogS47FirstDay,Display,TEXT("S47: first day: no dish on remote to turn"));return;}
 const FString At=FdClock(bFound?FirstTurnHour*3600.:F->Clock());
 const FString Strip=FString::Printf(TEXT("%s  ARRAY ON REMOTE  SLEW %03.0f  EL %.0f  OPERATOR: NONE"),*At,Az,El);
 const bool bBurst=SiteOf(TEXT("burst"))!=nullptr;
 const bool bQuiet=S47UiQuiet::Enabled()&&!(M&&M->Midnight)&&!FS47DevWaves::On(M);
 if(bQuiet&&M&&M->Story)
 {
  FS47Doc Doc;
  Doc.Id=TEXT("first-array-turn-strip");
  Doc.Title=TEXT("Printer strip, 00:41");
  Doc.Kind=TEXT("printout");
  Doc.Stamp=TEXT("OPERATOR: NONE");
  Doc.Page=FString::Printf(TEXT("SARO ARRAY TELEMETRY STRIP\n\n%s\n\nBEARING: %03.0f DEG\nELEVATION: %.0f DEG\nCOMMAND LOG: NO ENTRY\nOPERATOR: NONE"),*Strip,Az,El);
  Doc.Transcript=Doc.Page;
  M->Story->AddDoc(Doc);
 }
 if(!bFound)
 {
  // FIRSTHOUR-20261122 (the judge's risk 2: the stay-home route needs the turn heard and seen from the control room, not only read): in
  // the building the motors' hum is the equipment feedback's own (MotorHeard), no outdoor sound through the walls; the rack's relays,
  // one for each dish that turns (nine at most, 0.15 s apart), and the red lamps on the dishes blinking as one while they swing (12 s).
  const bool bFh=FirstHourOn(),bIn=FS47FieldRadio::InSaroBuilding(M);
  if(bFh)
  {
   const FVector Rack=M->Story?M->Story->RackAt():FVector(-4,1,2);
   const bool bThrough=!(M->Player&&W->Rect(TEXT("room.bounds")).Contains(M->Player->Pos));
   const TWeakPtr<uint8> Guard=Alive;
   for(int32 K=0;K<FMath::Min(Turned,9);++K)FirstDay.Later.Emplace(Paced+.15*K,[this,Guard,Rack,bThrough]{if(Guard.IsValid()&&M&&IsValid(M->Audio)){M->Audio->RelayClack(Rack,bThrough);++FhClacks;}});
   FirstHourBeacons(Turned);
   FirstHourBeat(TEXT("array_turn"),EFirstHow::Heard);
   // (review) the lamps seen when the player has some of them in the picture while they blink as one (12 s), not for being at SARO
   if(W->Area()==TEXT("saro"))
   {
    FVector Lamps[4];int32 N=0;
    if(const FS47GlowPoints* B=W->Glow(TEXT("ext.dishArray.beacons.points")))
     for(int32 K=0;K<FhBlinkN&&N<4;K+=FMath::Max(1,FhBlinkN/4))if(B->Bill.IsValidIndex(FhBlinkDish[K]))if(const UMaterialBillboardComponent* C=B->Bill[FhBlinkDish[K]].Get())Lamps[N++]=C->GetComponentLocation();
    for(int32 I=0;N<4&&I<W->DishCount();I+=FMath::Max(1,W->DishCount()/4))Lamps[N++]=S47Three::ToUE(FVector(W->DishX(I),9.,W->DishZ(I))); // (no lamps drawn: the dishes)
    FirstHourWatch(TEXT("array_beacons"),Lamps,N,12.);
   }
  }
  if(M->Audio&&!FirstDay.bMotors&&!(bFh&&bIn)){M->Audio->StartMotors(TEXT("firstDay"));FirstDay.bMotors=true;FirstDay.MotorsAt=Paced;}
  // GLANCE-20261130 (TOM-1127-21, s47.cam.Glance): at SARO, a second into the swing, the view is taken to the array (the night's beat);
  // from inside the building away from the control room's windows only a small pulse (no turn into a wall).
  if(W->Area()==TEXT("saro"))
  {
   const TWeakPtr<uint8> GlanceGuard=Alive;
   FirstDay.Later.Emplace(Paced+1.,[this,GlanceGuard]
   {
    if(!GlanceGuard.IsValid()||!M||!M->Player)return;
    const bool bSight=!FS47FieldRadio::InSaroBuilding(M)||FS47ArrayShot::InControlRoom(M->Player->Pos);
    FS47Glance::Of(M).Request(FS47ArrayShot::TARGET,ES47GlanceKind::ArrayTurn,TEXT("the array turns by itself"),bSight);
   });
  }
  // SELF-TURN-SIGN-20261124 (s47.array.SelfTurnSign): the dishes turn in sight (PointDish above, all together at 3.5 degrees a second: the
  // array sound's slew and thunk follow them, FS47FreeformWorld::StepArraySound, which hears any dish moving), and a light answers low in
  // the sky on the same bearing; indoors the windows show it and the wall carries its boom. Once.
  if(S47SelfTurnSign::On()&&!FirstDay.bSignDone)
  {
   FirstDay.bSignDone=true;
   if(M->SkyVisitors)M->SkyVisitors->StartSelfTurnSign(Az,El,bIn);
  }
  // Dale's set breaks up while they move; then the printer, one line by itself.
  FS47TvProgramme::JamFor(.6,9.);
  if(M->Audio){FS47Sound P;P.At=FVector(-4,1,2);P.Gain=.3f;P.When=6.f;const FS47Play Line=M->Audio->Sfx(TEXT("printer"),P);if(Line&&M->Audio->Ctx.IsValid())Line.Src->Stop(M->Audio->Ctx->CurrentTime()+8.5);}
  // MANUS-20261129 (s47.text.Manus1): the player is in the room; the printer's strip says OPERATOR: NONE a moment later
  if(!bQuiet)
  {
   Say(S47Manus1On()?FString::Printf(TEXT("ARRAY / The dish motors are running. Every antenna on remote is turning, all together, to about %03.0f and %.0f up."),Az,El)
    :FString::Printf(TEXT("ARRAY / The dish motors are running. Every antenna on remote is turning, all together, to about %03.0f and %.0f up. Nobody is at the console."),Az,El),.5,7);
   Say(FString::Printf(TEXT("PRINTER / One line by itself: %s"),*Strip),7.5,7);
  }
 }
 else
 {
  if(bSeenNow&&FirstHourOn())FirstHourBeacons(Turned); // FOUND-QUIET-20261205: the red lamps blink as one (12 s) for the one who looks
  if(!bQuiet&&M->UI)M->UI->Toast(S47Manus1On()?FString::Printf(TEXT("ARRAY / Every antenna on remote is pointed at %03.0f, %.0f up, all the same way. On the printer's strip, one line by itself: %s"),Az,El,*Strip) // MANUS-20261129: the strip says it
  :FString::Printf(TEXT("ARRAY / Every antenna on remote is pointed at %03.0f, %.0f up, all the same way. Nobody commanded it. On the printer's strip, one line by itself: %s"),Az,El,*Strip),9);
 }
 F->RecordEvidence(FirstTurnKey,FString::Printf(TEXT("At %s every antenna on remote turned by itself, all together, to about %03.0f degrees and %.0f up%s, and stayed there. Nothing on the command log. The printer ran one line by itself: %s.%s"),
  *At,Az,El,bBurst?TEXT(", the same bearing as the burst off the main beam"):TEXT(""),*Strip,bFound?TEXT(" I found it that way; I did not see it move."):TEXT("")));
 // BURST-FOLLOW-20261115 (Tom: «Fikk melding all array moved av seg selv, ingenting skjer videre»): what to do with it, said plainly.
 {
  FString Place,Title;double BurstAt=0;int32 BurstNight=0;
  if(!bQuiet&&BurstLead(F->Clock(),Place,Title,BurstAt,BurstNight))
   Say(S47PhotoOwn::BurstSame(S47Hap::ClockText(BurstAt),Title,S47PhotoOwn::QuietBurst()),bFound?1.:15.,9); // PHOTO-OWN-20261120: the same bearing, not where it points
 }
 UE_LOG(LogS47FirstDay,Display,TEXT("S47: first day: %d dishes on remote %s %.0f, %.0f up"),Turned,bFound?TEXT("found at"):TEXT("turn to"),Az,El);
 M->RequestAutosave();
}

// NIGHT1-PACE-20261120: the first day's lessons (see FirstBeatsFor).
void FS47Happenings::Night1Note(const FString& Beat,const FString& Text)
{
 auto* F=M?M->Freeform.Get():nullptr;
 const FFn1Lesson* L=Fn1Find(Beat);
 if(!Night1On()||!F||(!L&&Text.IsEmpty()))return;
 const FString Key=Fn1Key(Beat);
 if(F->HasFinding(Key))return;
 F->RecordEvidence(Key,TEXT("FIRST NIGHT / ")+(Text.IsEmpty()?FString(L->Note):Text).Replace(TEXT("{at}"),*FdClock(F->Clock())));
}
bool FS47Happenings::Night1Tell(const FString& Dale,const FString& Ops,const FString& List)
{
 // Dale on the walkie when it is in hand on his channel (and waits while he is on it); else the OPS line in the building; else his list
 if(!Dale.IsEmpty()&&M->FieldRadio&&M->FieldRadio->HearsDale())
 {
  if(M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing()||FS47FieldRadio::DaleOnAir(M))return false;
  if(M->FieldRadio->Message(TEXT("DALE: ")+Dale)){FhHow=EFirstHow::Heard;return true;}
 }
 if(!Ops.IsEmpty()&&FS47FieldRadio::InSaroBuilding(M))
 {
  // FIRSTHOUR-20261122: the printer's two square beeps before the OPS line, so that it is heard before it is read
  const bool bBeeps=FirstHourOn()&&M->Audio;
  if(bBeeps){M->Audio->Beep(1320.f,.08f,.02f,0.f,TEXT("square"));M->Audio->Beep(1320.f,.08f,.02f,.18f,TEXT("square"));}
  Say(Ops,bBeeps?.5:0,9);FhHow=bBeeps?EFirstHow::Heard:EFirstHow::Text;return true;
 }
 if(!List.IsEmpty()){Say(List,0,9);FhHow=EFirstHow::Text;return true;}
 return false;
}
bool FS47Happenings::Night1Ahead(const FString& Beat)
{
 auto* F=M->Freeform.Get();
 const FS47FreeformWorld* W=F?F->Field.Get():nullptr;
 if(Beat==TEXT("n1_generator"))return W&&W->GeneratorEverStarted(); // PT159: a daytime start counts, run or since shut down
 if(Beat==TEXT("n1_west"))return W&&(!W->ArrayWear().bActive||W->ArrayWear().IsRestored(TEXT("west")));
 if(Beat==TEXT("n1_camera"))return M->FieldCamera&&M->FieldCamera->bHave;
 if(Beat==TEXT("n1_drive"))return M->World&&M->World->bDriving;
 if(Beat==TEXT("n1_burst_word")){for(const FSite& S:Sites)if(S.Kind==TEXT("burst")&&S.Night==1)return true;return false;}
 return false;
}
bool FS47Happenings::Night1ChoreDone(const FString& Beat)
{
 auto* F=M->Freeform.Get();
 const FS47FreeformWorld* W=F?F->Field.Get():nullptr;
 if(Beat==TEXT("n1_camera")&&NapOn())
 {
  // NO-ARRAY-PHOTO-20261124: the first exposed frame waiting for the tanks, whatever it shows
  const FS47Album* Album=M->Night?M->Night->Album.Get():nullptr;
  return Album&&NapFrameWaits(Album->Shots());
 }
 if(Beat==TEXT("n1_camera"))
 {
  // a frame more on the album than when the lesson was said (after a load: than at the first look)
  const FS47Album* Album=M->Night?M->Night->Album.Get():nullptr;
  if(!Album)return false;
  const int32 N=Album->Shots().Num();
  if(FirstDay.ShotsAt<0||N<FirstDay.ShotsAt){FirstDay.ShotsAt=N;return false;}
  return N>FirstDay.ShotsAt&&!Album->Shots().Last().bUnavailable;
 }
 if(Beat==TEXT("n1_fault"))return W&&F->HasFinding(Fn1FaultDish)&&!W->HasArrayFault();
 // FIRSTHOUR-20261122: the drive is done by the Alderete place (within 150 m of its yard), so that the barn is seen in daylight
 if(Beat==TEXT("n1_drive"))return M->World&&M->World->bDriving&&(!FirstHourOn()||(F&&F->Director&&F->Director->Mission()&&F->Director->Mission()->NearFarm(150.)));
 return Night1Ahead(Beat);
}
void FS47Happenings::StepNight1Chores()
{
 auto* F=M->Freeform.Get();
 for(const FFn1Lesson& L:Fn1Lessons())
 {
  if(!L.Chore)continue;
  const FString Key=Fn1Key(L.Beat),Done=Key+TEXT("-done");
  // (NO-ARRAY-PHOTO-20261124: the camera's chore without its lesson first: the photo lab comes with the first frame, whenever)
  const bool bAnyTime=NapOn()&&FCString::Strcmp(L.Beat,TEXT("n1_camera"))==0;
  if((!bAnyTime&&!F->HasFinding(Key))||F->HasFinding(Done)||!Night1ChoreDone(L.Beat))continue;
  F->RecordEvidence(Done,FString::Printf(TEXT("FIRST NIGHT / %s Done: %s."),*FdClock(F->Clock()),L.Teaches));
  // FIRSTHOUR-20261122: the pay waits for the morning's slip, every chore on it (StepFirstMorning); after that morning, at once as before.
  // (Review:) held by name (FhHeld, saved), so that what an older build or the cvar at 0 paid at once is not paid again on the slip
  const bool bHeld=L.Pay>0&&FirstHourHolds();
  if(bHeld)FhHeld.AddUnique(L.Beat);else if(L.Pay>0)F->EarnSide(L.Pay,TEXT("first-night chore"));
  Night1Tell(L.Chore,FString(),FString()); // (on the walkie when he can be heard; else the pay's own line says it)
  // (review) held, the pay's toast was the chore's one sure word: a short one without money, the walkie or not
  if(bHeld&&M->UI)M->UI->Toast(FString::Printf(TEXT("Done: %s. %s"),L.Teaches,*S47PlaylogFix::SlipLine(F->Clock())),4); // (PLAYLOG-20261124: tomorrow's slip)
  UE_LOG(LogS47FirstDay,Display,TEXT("S47: first night: chore %s done, $%d%s"),L.Beat,L.Pay,bHeld?TEXT(" held for the morning's slip"):TEXT(""));
  return; // one a step
 }
}
bool FS47Happenings::Night1Beat(const FString& Id)
{
 auto* F=M->Freeform.Get();
 US47Audio* A=M->Audio.Get();
 const FFn1Lesson* L=Fn1Find(Id);
 if(!L||!F||!A)return false;
 const FString Key=Fn1Key(Id);
 if(F->HasFinding(Key))return true; // once a game: its note is its flag
 const bool bAtSaro=M->Web->Area()==TEXT("saro");
 const bool bInside=FS47FieldRadio::InSaroBuilding(M);
 const bool bDriving=M->World&&M->World->bDriving;
 const TWeakPtr<uint8> Guard=Alive;
 // The printer's beats: one line by itself on the printer at SARO, heard and read there; away, a thought of it.
 const auto Printer=[&](const FString& Text,const FString& Away)
 {
  if(bAtSaro&&!bDriving)
  {
   FS47Sound P;P.At=FVector(-4,1,2);P.Gain=bInside?.34f:.14f;P.When=.2f;
   const FS47Play Line=A->Sfx(TEXT("printer"),P);if(Line&&A->Ctx.IsValid())Line.Src->Stop(A->Ctx->CurrentTime()+6.5);
   A->Beep(1320.f,.08f,.02f,0.f,TEXT("square"));A->Beep(1320.f,.08f,.02f,.18f,TEXT("square"));
   Say(Text,1.,10);FhHow=EFirstHow::Heard;
  }
  else{if(M->UI)M->UI->Thought(Away,6);FhHow=EFirstHow::Text;}
 };
 if(Id==TEXT("n1_watch"))
 {
  // FIRSTHOUR-20261122 (review): in the hour the 19:45 opening filled before, the printer opens the night watch: how many dishes are on
  // remote (what the west branch's fuses decided) and that a burst prints here with its bearing (the burst at ten is where it says)
  const FString Text=FString::Printf(TEXT("PRINTER / NIGHT WATCH OPEN %s / ARRAY %d OF 27 ON REMOTE / NOTHING OFF THE MAIN BEAM. A burst prints here with its bearing."),*FdClock(F->Clock()),F->AvailableDishCount());
  Printer(Text,TEXT("The night watch will be open on the printer back at SARO by now."));
  Night1Note(Id,FString(TEXT("{at} The printer opened the night watch: "))+Text.Mid(10));
  return true;
 }
 if(Id==TEXT("n1_plan"))
 {
  Printer(TEXT("PRINTER / TONIGHT AT SARO: lights reported over the dishes around 21:00, watch from the yard. 22:00 to 23:15 the big dishes run loud: be near the receiver. The rest is on NOW."),
   TEXT("Tonight's plan will be on the printer back at SARO by now. NOW has it too."));
  Night1Note(Id,FString());
  return true;
 }
 if(Id==TEXT("n1_log"))
 {
  FString Place,Title;double BurstAt=0;int32 BurstNight=0;
  const bool bBurst=BurstLead(F->Clock(),Place,Title,BurstAt,BurstNight);
  const double Az=FirstBearing();
  const FString Burst=bBurst&&Az>=0?FString::Printf(TEXT("BURST OFF THE MAIN BEAM %s, BEARING %03.0f"),*S47Hap::ClockText(BurstAt),Az):FString(TEXT("NO BURST LOGGED"));
  // MANUS-20261129 (s47.text.Manus1): the printer's own clipped words, and the notebook line below says it once
  const bool bManus=S47Manus1On();
  const FString Text=bManus?FString::Printf(TEXT("PRINTER / NIGHT LOG %s / ARRAY %d OF 27 ON REMOTE / %s / FILM IN THE CAMERA: DEVELOP IT IN THE PHOTO LAB BEFORE YOU SLEEP. COT: EAST WING TEST LAB."),*FdClock(F->Clock()),F->AvailableDishCount(),*Burst)
   :FString::Printf(TEXT("PRINTER / NIGHT LOG %s / ARRAY %d OF 27 ON REMOTE / %s / FILM IN THE CAMERA: THROUGH THE PHOTO LAB BEFORE YOU SLEEP ON THE COT IN THE EAST WING TEST LAB."),*FdClock(F->Clock()),F->AvailableDishCount(),*Burst);
  Printer(Text,TEXT("Past midnight. The night log will be on the printer back at SARO."));
  Night1Note(Id,FString(TEXT("{at} The night log printed by itself: "))+Text.Mid(10)+(bManus?TEXT(""):TEXT(" Film still in the camera goes through the lab before sleep.")));
  return true;
 }
 if(Id==TEXT("n1_array_log"))
 {
  const FS47FreeformWorld* W=F->Field.Get();
  TArray<FString> Rows;
  if(W&&W->ArrayWear().bActive)for(const FS47ArrayWear::FBranch& B:FS47ArrayWear::Branches())Rows.Add(FString::Printf(TEXT("%s: %s"),B.Title,W->ArrayWear().IsRestored(B.Id)?TEXT("IN SERVICE"):B.Fault));
  if(W&&W->HasArrayFault())Rows.Add(FString::Printf(TEXT("%s: OFF REMOTE"),*W->ServiceDishId()));
  if(Rows.IsEmpty())Rows.Add(TEXT("ALL BRANCHES IN SERVICE"));
  const FString Text=FString::Printf(TEXT("ARRAY PC / REMOTE LOG %s / %s / Parts at GARAGE RECEIVING and in Caliche."),*FdClock(F->Clock()),*FString::Join(Rows,TEXT(" / ")));
  if(bAtSaro&&!bDriving)
  {
   S47SmallHints::Play(M,TEXT("rack_click"),S47SmallHints::AnchorOf(M,TEXT("rack_click")));
   A->Beep(880.f,.12f,.025f,.4f,TEXT("square"));A->Beep(880.f,.12f,.025f,.7f,TEXT("square"));
   Say(Text,1.2,11);FhHow=EFirstHow::Heard;
  }
  else{if(M->UI)M->UI->Thought(TEXT("The array's remote log prints about now, back at SARO: tomorrow's repairs."),6);FhHow=EFirstHow::Text;}
  Night1Note(Id,FString(TEXT("{at} The ARRAY PC printed its remote log: "))+Text.Mid(12));
  return true;
 }
 if(Id==TEXT("n1_fault"))
 {
  // The array's own fault trigger (FS47FreeformWorld::TriggerServiceFault): an easy one, NO POWER at a working dish (a control fuse,
  // as the west branch taught), only at SARO with power and nothing else wrong with the array; else the words for later.
  FS47FreeformWorld* W=F->Field.Get();
  FString Dish;bool bFault=false;
  if(bAtSaro&&!bDriving&&W&&S47ArrayWork::Faults()&&!W->HasArrayFault()&&!F->PowerFault())
  {
   Dish=W->NextServiceDish();
   bFault=!Dish.IsEmpty()&&W->TriggerServiceFault(false,Dish,S47ArrayWork::EFault::NoPower,false);
  }
  if(bFault)
  {
   // a relay's bang in the rack, the set breaking up, and Dale a moment after
   S47SmallHints::Play(M,TEXT("rack_click"),S47SmallHints::AnchorOf(M,TEXT("rack_click")));
   A->Beep(140.f,.25f,.05f,0.f,TEXT("square"));FS47TvProgramme::JamFor(.5,2.);
   const FString Dale=L->Dale,Ops=L->Ops,List=L->List;
   FirstDay.Later.Emplace(Paced+2.5,[this,Guard,Dale,Ops,List]{if(Guard.IsValid()&&M)Night1Tell(Dale,Ops,List);});
   F->RecordEvidence(Fn1FaultDish,FString::Printf(TEXT("FIRST NIGHT / %s %s dropped off remote: NO POWER at the dish."),*FdClock(F->Clock()),*Dish));
   Night1Note(Id,FString());
   return true;
  }
  // (away: Dale's word for when the player is back; at SARO with the array already in trouble or without power: his list)
  // FIRSTHOUR-20261122 (d176, stayed home: the day's S-05 fault still open at 20:42, the lesson was words only and 19:56 to 21:38 had
  // nothing heard, 7.0 real minutes): with the first hour, a dish already off remote is the OPS line in the building, the printer's two
  // beeps before it (Night1Tell), heard before it is read; without power, or out in the yard, his list as before.
  const bool bFhOps=FirstHourOn()&&bAtSaro&&W&&W->HasArrayFault();
  if(!(bAtSaro?Night1Tell(FString(),bFhOps?FString(L->Ops):FString(),L->List):Night1Tell(L->Ahead,FString(),L->List)))return false;
  Night1Note(Id,TEXT("{at} Most nights one dish drops off remote. The ARRAY PC says which, the dish itself says why."));
  return true;
 }
 if(Id==TEXT("n1_burst_cue"))
 {
  // the hiss on the main beam comes up and falls back: heard at SARO (the set breaks up a little with it)
  if(bAtSaro&&!bDriving){A->Beep(210.f,3.2f,.018f,0.f,TEXT("sine"));A->Beep(231.f,2.4f,.012f,.8f,TEXT("sine"));FS47TvProgramme::JamFor(.3,4.);}
  if(!Night1Tell(L->Dale,L->Ops,L->List))return false;
  if(bAtSaro&&!bDriving)FhHow=EFirstHow::Heard; // (the hiss itself)
  Night1Note(Id,FString());
  return true;
 }
 if(Id==TEXT("n1_burst_word"))
 {
  const bool bCame=Night1Ahead(Id);
  if(!Night1Tell(bCame?L->Ahead:L->Dale,bCame?FString(TEXT("OPS / The burst's bearing is on the printer. Lay it on the field map beside the noon line; where they agree is the place.")):FString(L->Ops),L->List))return false;
  Night1Note(Id,bCame?FString():FString(TEXT("{at} Nothing on the main beam yet. The big dishes run loud until a quarter past eleven some nights: stay near the receiver.")));
  return true;
 }
 if(Id==TEXT("n1_camera")&&NapOn())
 {
  // NO-ARRAY-PHOTO-20261124: where the camera is, nothing asked of it; with the first frame through already (its chore), only the note
  if(F->HasFinding(Key+TEXT("-done"))){FhHow=EFirstHow::Text;Night1Note(Id,NapNote);return true;}
  if(!Night1Tell(Night1Ahead(Id)?NapAhead:NapDale,NapOps,NapList))return false;
  Night1Note(Id,NapNote);
  return true;
 }
 // Dale's lessons: in his words, shorter when it is in hand already; a returning hand who did it ahead is paid for the chore at once
 const bool bAhead=L->Ahead&&Night1Ahead(Id);
 // FIRSTHOUR-20261122: the west branch's and the drive's words say what they do for tonight's line (Fn1FirstHourAdd)
 const TCHAR* Add=FirstHourOn()?Fn1FirstHourAdd(Id):nullptr;
 const TCHAR* const Said=bAhead?L->Ahead:L->Dale;
 if(!(Add?Night1Tell(Fn1Before(Said,Add),Fn1Before(L->Ops,Add),Fn1Before(L->List,Add)):Night1Tell(Said,L->Ops,L->List)))return false;
 Night1Note(Id,FString());
 if(Id==TEXT("n1_camera")){FirstDay.ShotsAt=-1;Night1ChoreDone(Id);} // (the album's frames now: the chore is a frame more)
 else if(bAhead&&L->Chore&&Night1ChoreDone(Id))
 {
  // done ahead: paid now, and nothing more said about it (FIRSTHOUR-20261122: the pay held for the morning's slip, by name, with its toast)
  F->RecordEvidence(Key+TEXT("-done"),FString::Printf(TEXT("FIRST NIGHT / %s Done ahead: %s."),*FdClock(F->Clock()),L->Teaches));
  if(L->Pay>0&&FirstHourHolds()){FhHeld.AddUnique(L->Beat);if(M->UI)M->UI->Toast(FString::Printf(TEXT("Done: %s. %s"),L->Teaches,*S47PlaylogFix::SlipLine(F->Clock())),4);}
  else if(L->Pay>0)F->EarnSide(L->Pay,TEXT("first-night chore"));
 }
 return true;
}

bool FS47Happenings::FirstDaySelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s first day: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // BURST-FOLLOW-20261115: the burst's lead lasts until the noon after it (22:58 -> next noon; 01:00 -> that noon), and its mark has words.
 Check(BurstNoon(3*86400.+82680.)==4*86400.+43200.&&BurstNoon(3*86400.+3600.)==3*86400.+43200.&&BurstMarkKey(2)==TEXT("place_burst_d2")&&S47Hap::Clean(BurstMark(173.))&&BurstMark(173.).Contains(TEXT("353 degrees")),
  TEXT("the burst's place is worth the drive until the noon after it, with a fresh mark there in plain words"));
 for(const bool bN1:{false,true})
 {
  // NIGHT1-PACE-20261120: the script as before and the paced first night, each by the same rules
  const TArray<FFirstBeat>& Beats=FirstBeatsFor(bN1);const FString Tag=bN1?TEXT(" (paced night 1)"):TEXT("");
  bool bOrder=true,bTier=true,bClock=true;TSet<FString> Seen;double Last=0;
  for(const FFirstBeat& B:Beats)
  {
   bOrder&=B.From<B.Until&&B.From>=8.&&B.Until<=32.&&B.From>=Last&&!Seen.Contains(B.Id);Last=B.From;Seen.Add(B.Id);
   // Before midnight only what can be explained away; from midnight to two machinery and sound (no beat here is a body).
   bTier&=(B.From<24.)==B.bHint&&(B.Until<=26.33||FdLate(B.Id));
   for(const double H:{B.From,B.Until}){const FString T=S47Hap::ClockText(H*3600.);bClock&=!T.EndsWith(TEXT(":47"))&&T!=TEXT("08:15")&&T!=TEXT("20:15");}
  }
  Check(bOrder&&Seen.Num()==Beats.Num(),FString(TEXT("the script's beats are in order, each once, each window inside night 1"))+Tag);
  Check(bTier,FString(TEXT("before midnight only hints; nothing past 02:20 but the late stir (LOOP-R7B, never on a Story night), clear of Story's 02:20 to 02:40"))+Tag);
  // LOOP-R7B-20261116: the night's last word once, from 02:00 to 02:30, when NOW starts saying REST UNTIL MORNING; the stir at 03:00
  int32 Over=0,Stir=0;
  for(const FFirstBeat& B:Beats){if(FCString::Strcmp(B.Id,TEXT("night_over"))==0&&B.From==FS47FreeformSession::FirstNightRestHour&&B.Until<=26.33&&!B.bHint)++Over;if(FCString::Strcmp(B.Id,TEXT("late_stir"))==0&&B.From>=27.&&B.Until<=27.5&&!B.bHint)++Stir;}
  Check(Over==1&&Stir==1,FString(TEXT("LOOP-R7B the night's last word once on night 1 (02:00 to 02:20, the hour NOW's rest begins), and one late stir 03:00 to 03:30"))+Tag);
  Check(S47Hap::Clean(FString(FdNightOver).Mid(6))&&S47Hap::Clean(FdNightOverOps)&&FString(FdNightOver).StartsWith(TEXT("DALE: "))&&FString(FdNightOverOps).Contains(TEXT("REST UNTIL MORNING"))&&!FString(FdNightOver).Contains(TEXT("47")),
   FString(TEXT("LOOP-R7B the night's last word in plain words, the walkie's on his channel, the OPS line with REST UNTIL MORNING"))+Tag); // no name in a test line the word check reads
  Check(bClock,FString(TEXT("no beat opens or closes at a :47, at 08:15 or 20:15"))+Tag);
  Check(S47Hap::ClockText(FirstTurnHour*3600.)==TEXT("00:41")&&FirstTurnHour>FirstBurstFrom+FirstBurstSpan&&FirstTurnLive<=FirstBurstUntil&&FirstFoundUntil==42.,
   FString(TEXT("the array turns at 00:41, after the burst's window; live until 01:30, found until 18:00 on day 2"))+Tag);
 }
 {
  // From the noon slip to the TV's sign-off nothing leaves a player who keeps to the building more than twelve real minutes with
  // nothing (an unheld clock): D45-26's fixed beats (his hello, the slip, the orbs, the appointment, the burst at the latest of its
  // window, the sign-off) and these as they open; the whistle needs the truck, so the set in OPS stands for the afternoon.
  TArray<double> At={10.5,12.47,18.5,19.,21.25,FirstBurstFrom+FirstBurstSpan,26.};
  for(const FFirstBeat& B:FirstBeatsFor(false))if(FCString::Strcmp(B.Id,TEXT("cb_whistle"))!=0)At.Add(B.From);
  At.Sort();double Gap=0;
  for(int32 I=1;I<At.Num();++I)Gap=FMath::Max(Gap,FirstRealMinutes(At[I])-FirstRealMinutes(At[I-1]));
  Check(Gap<=12.,FString::Printf(TEXT("the first day has something every twelve real minutes or less from the noon slip to the sign-off (longest %.1f)"),Gap));
  Check(FMath::Abs(FirstRealMinutes(18.5)-24.2)<.3&&FMath::Abs(FirstRealMinutes(FirstTurnHour)-48.7)<.4&&FirstRealMinutes(8.)==0,TEXT("real minutes as DAY1_now has them: the dusk orb at 24, the turn at 49"));
 }
 {
  const double T=FirstTurnHour+.01;
  Check(FirstTurnFate(FirstTurnHour-.01,true,true,false,false)==EFirstTurn::Wait&&FirstTurnFate(T,true,true,false,false)==EFirstTurn::Live
   &&FirstTurnFate(T,true,true,false,true)==EFirstTurn::Wait&&FirstTurnFate(T,true,true,true,false)==EFirstTurn::Found
   &&FirstTurnFate(T,false,true,true,false)==EFirstTurn::Wait&&FirstTurnFate(T,true,false,false,false)==EFirstTurn::Wait
   &&FirstTurnFate(FirstTurnLive,true,true,false,false)==EFirstTurn::Found&&FirstTurnFate(31.,true,true,true,false)==EFirstTurn::Found
   &&FirstTurnFate(FirstFoundUntil,true,true,true,false)==EFirstTurn::Never&&FirstTurnFate(FirstTurnHour,true,true,false,false)==EFirstTurn::Live,
   TEXT("the turn: live at SARO awake, waits while something else holds the ground or without power, found when slept through or away, never after the evening after"));
 }
 {
  // NIGHT1-PACE-20261120: the paced first night against the script as before
  const TArray<FFirstBeat>& Old=FirstBeatsFor(false);const TArray<FFirstBeat>& New=FirstBeatsFor(true);
  bool bKeeps=true,bOldPlain=true,bSure=true;int32 Lessons=0;
  for(const FFirstBeat& B:Old){bOldPlain&=!FString(B.Id).StartsWith(TEXT("n1_"))&&!B.bSure;bKeeps&=New.ContainsByPredicate([&](const FFirstBeat& N){return FCString::Strcmp(N.Id,B.Id)==0&&N.From==B.From&&N.Until==B.Until&&N.bHint==B.bHint&&!N.bSure;});}
  for(const FFirstBeat& B:New)if(FString(B.Id).StartsWith(TEXT("n1_"))){++Lessons;bSure&=B.bSure;}
  Check(bKeeps&&bOldPlain&&bSure&&Lessons==12&&New.Num()==Old.Num()+Lessons,TEXT("NIGHT1-PACE s47.loop.Night1 0 is the script as before; 1 keeps every beat of it where it was and adds twelve sure lessons between"));
  // (FIRSTHOUR-20261122 review: with the first hour on, its schedule as it plays, and no 19:45 opening among the anchors: the burst has it)
  const bool bAt1945=!FirstHourOn();const TArray<FFirstBeat>& Live=bAt1945?New:FirstBeatsFirstHour();
  const double Gap=Night1LongestGap(Live,10.5,FS47FreeformSession::FirstNightRestHour,bAt1945),OldGap=Night1LongestGap(Old,10.5,FS47FreeformSession::FirstNightRestHour);
  Check(Gap<=4.&&OldGap>8.,FString::Printf(TEXT("NIGHT1-PACE from the first shift's end (10:30) to the night's last word (02:00) nothing longer than four real minutes without a sure moment (longest %.1f%s; the script as before %.1f)"),Gap,bAt1945?TEXT(""):TEXT(", the first hour's schedule"),OldGap));
  // Simulated on an unheld clock: the first shift over at End; each lesson when its window opens, or Fn1Spacing after the one before
  // (the lessons a long first shift held back come one after another, in their order), its window permitting; the anchors as above.
  const auto Simulate=[&](double End,double& OutGap,int32& OutLost)
  {
   TArray<double> Fired={FirstRealMinutes(End),FirstRealMinutes(FS47FreeformSession::FirstShiftEndHour),FirstRealMinutes(FS47FreeformSession::FirstNightRestHour)};
   if(bAt1945)Fired.Add(FirstRealMinutes(FS47FirstOut::UntilHour));
   double Last=FirstRealMinutes(End);OutLost=0;
   for(const FFirstBeat& B:Live)
   {
    if(!B.bSure)continue;
    const double At=FMath::Max(FMath::Max(FirstRealMinutes(B.From),FirstRealMinutes(End)),Last+Fn1Spacing/60.);
    if(At>=FirstRealMinutes(B.Until)){++OutLost;continue;}
    Fired.Add(At);Last=At;
   }
   Fired.Sort();OutGap=0;
   for(int32 I=1;I<Fired.Num();++I)if(Fired[I]>=FirstRealMinutes(End))OutGap=FMath::Max(OutGap,Fired[I]-FMath::Max(Fired[I-1],FirstRealMinutes(End)));
  };
  double Early=0,Late=0;int32 LostEarly=0,LostLate=0;Simulate(10.5,Early,LostEarly);Simulate(15.,Late,LostLate);
  Check(Early<=4.&&LostEarly==0&&Late<=4.&&LostLate==0,FString::Printf(TEXT("NIGHT1-PACE simulated night 1: the first shift over at 10:30, longest %.1f real minutes, %d lessons lost; over at 15:00 (the day's lessons queued), longest %.1f, %d lost"),Early,LostEarly,Late,LostLate));
  // every beat of the paced night has a consequence: a notebook line; every lesson something said (or printed); chores pay a little
  bool bNoted=true,bSaid=true,bWords=true,bLevel=true,bChores=true;int32 Pay=0;TSet<FString> Keys;
  for(const FFirstBeat& B:New)
  {
   const FFn1Lesson* L=Fn1Find(B.Id);
   if(!L){bNoted=false;continue;}
   const FString Key=Fn1Key(B.Id);
   bNoted&=FString(L->Note).StartsWith(TEXT("{at} "))&&Key.StartsWith(TEXT("night1-"))&&!Keys.Contains(Key);Keys.Add(Key);
   const bool bLesson=FString(B.Id).StartsWith(TEXT("n1_"));
   const bool bPrinted=FCString::Strcmp(B.Id,TEXT("n1_plan"))==0||FCString::Strcmp(B.Id,TEXT("n1_log"))==0||FCString::Strcmp(B.Id,TEXT("n1_array_log"))==0;
   if(bLesson)bSaid&=bPrinted?!L->Dale&&!L->Chore:(L->Dale&&L->Ops&&L->List&&FString(L->Dale).EndsWith(TEXT("Out."))&&FString(L->Ops).Contains(TEXT(" / "))&&FString(L->List).StartsWith(TEXT("FIRST DAY LIST / ")));
   for(const TCHAR* W:{L->Note,L->Dale,L->Ops,L->List,L->Ahead,L->Chore})if(W)bWords&=S47Hap::Clean(W)&&!FString(W).Contains(TEXT("47"))&&FCString::Strlen(W)<260;
   // before midnight only what can be explained away (a voice, a sheet, a sound); after it machinery; never a danger
   bLevel&=FCString::Strcmp(L->Level,B.From<24.?TEXT("hint"):TEXT("machine"))==0;
   if(L->Chore){bChores&=bLesson&&L->Pay>=1&&L->Pay<=5;Pay+=L->Pay;}else bChores&=L->Pay==0;
  }
  Check(bNoted,TEXT("NIGHT1-PACE every beat of the paced first night leaves its own line in the notebook (night1-...), once"));
  Check(bSaid,TEXT("NIGHT1-PACE every lesson is said where the player is (walkie, the OPS line or the first day's list), or printed at SARO"));
  Check(bWords,TEXT("NIGHT1-PACE the lessons' words are plain (the word check), name nobody and fit the walkie line"));
  Check(bLevel,TEXT("NIGHT1-PACE nothing dangerous: hints before midnight, machinery after, as the script's own tiers"));
  Check(bChores&&Pay>0&&Pay<=FS47FreeformSession::SideCap/4,FString::Printf(TEXT("NIGHT1-PACE the chores pay a little field money once (all of them $%d, a quarter of the week's allowance at most)"),Pay));
  Check(S47ArrayWork::PartFor(S47ArrayWork::EFault::NoPower)==FString(TEXT("fuse"))&&FS47ArrayWear::Branch(TEXT("west"))&&FS47ArrayWear::Branch(TEXT("west"))->Needs.Num()==1&&FCString::Strcmp(FS47ArrayWear::Branch(TEXT("west"))->Needs[0].Item,TEXT("fuse"))==0,
   TEXT("NIGHT1-PACE the lessons' repairs are the easy ones: the west branch's fuses and a dish with NO POWER (a fuse)"));
 }
 {
  // PT159-NIGHT1-FIX-20261121: the tick path itself (FirstPrime and FirstPick, as StepFirstDay calls them, a quarter second a tick
  // on the game's own clock) for a player who starts at the mailbox at 08:00 and does the first shift: once in a normal morning
  // (the training card filed at 10:30), once as the d159 playtest had it (the card open until 19:00, the generator started at
  // 09:07, the dusk orb holding the ground 21:15 to 22:28, a Continue at 23:50 of the 23:34 save). Every lesson is said in its
  // window (a lesson always has somewhere to be said: the walkie, the OPS line or the list), once; the whistle needs the truck.
  const bool bAt1945=!FirstHourOn();const TArray<FFirstBeat>& Beats=bAt1945?FirstBeatsFor(true):FirstBeatsFirstHour(); // (FIRSTHOUR-20261122 review: the schedule that plays)
  struct FWalk{TMap<FString,double> At;TMap<FString,int32> Times;TArray<FString> Lost;double Gap=0;};
  const auto Walk=[&](double ShiftEnd,bool bPlaytest)
  {
   FWalk R;TSet<FString> Done;double Hour=8.,Paced=0,LastBeat=-1e9,BusySince=-1,LastHour=-1;bool bPrimed=false,bLoaded=false,bReloaded=false;
   const auto Heard=[&](const FString& Id){return R.At.Contains(Id);};
   while(Hour<26.5)
   {
    if(bPlaytest&&!bReloaded&&Hour>=23.+50./60.)
    {
     // the Continue: the 23:34 save's notebook, the session's first-day state new (FFirstDayNow), the clock back
     bReloaded=true;Hour=23.+34./60.;LastHour=-1;bPrimed=false;bLoaded=true;Done.Reset();LastBeat=-1e9;BusySince=-1;
     for(auto It=R.At.CreateIterator();It;++It)if(It.Value()>Hour){R.Times.FindOrAdd(It.Key())--;It.RemoveCurrent();} // (not heard in this timeline)
    }
    const bool bJumped=LastHour>=0&&Hour-LastHour>.5;LastHour=Hour;
    if(!bPrimed){bPrimed=true;FirstPrime(Beats,Hour,bLoaded,Heard,Done);}
    const bool bBusy=bPlaytest&&Hour>=21.25&&Hour<22.+28./60.;
    if(!bBusy)BusySince=-1;else if(BusySince<0)BusySince=Paced;
    FFirstTick T;T.Hour=Hour;T.Paced=Paced;T.LastBeatAt=LastBeat;T.BusyFor=BusySince<0?0.:Paced-BusySince;T.bNight1=true;T.bTutorial=Hour<ShiftEnd;T.bBusy=bBusy;T.bJumped=bJumped;
    TArray<int32> Try,Over;FirstPick(Beats,Done,T,Try,Over);
    for(const int32 I:Over){Done.Add(Beats[I].Id);R.Lost.Add(Beats[I].Id);}
    for(const int32 I:Try)
    {
     const FString Id=Beats[I].Id;
     if(Id==TEXT("cb_whistle"))continue; // (on foot: no CB)
     Done.Add(Id);LastBeat=Paced;R.At.Add(Id,Hour);R.Times.FindOrAdd(Id)++;break;
    }
    const double Of=FMath::Fmod(Hour,24.);
    Hour+=.25*(Of>=6.&&Of<19.?13./1800.:11./2700.);Paced+=.25;
   }
   // the longest stretch of real minutes without a sure moment from the first shift's end to the night's last word
   TArray<double> Sure={FirstRealMinutes(10.5),FirstRealMinutes(FS47FreeformSession::FirstShiftEndHour),FirstRealMinutes(FS47FreeformSession::FirstNightRestHour)};
   if(bAt1945)Sure.Add(FirstRealMinutes(FS47FirstOut::UntilHour));
   for(const FFirstBeat& B:Beats)if(B.bSure)if(const double* H=R.At.Find(B.Id))Sure.Add(FirstRealMinutes(*H));
   Sure.Sort();for(int32 I=1;I<Sure.Num();++I)if(Sure[I]>FirstRealMinutes(10.5))R.Gap=FMath::Max(R.Gap,Sure[I]-FMath::Max(Sure[I-1],FirstRealMinutes(10.5)));
   return R;
  };
  for(const bool bPlay:{false,true})
  {
   const FWalk R=Walk(bPlay?FS47FreeformSession::FirstShiftEndHour:10.5,bPlay);
   bool bAll=true;FString Miss;
   for(const FFirstBeat& B:Beats)
   {
    if(!FString(B.Id).StartsWith(TEXT("n1_")))continue;
    const double* H=R.At.Find(B.Id);
    const bool bIn=H&&*H>=B.From&&*H<B.Until&&R.Times.FindRef(B.Id)==1&&!R.Lost.Contains(B.Id);
    if(!bIn){bAll=false;Miss+=FString(Miss.IsEmpty()?TEXT(""):TEXT(", "))+B.Id+(H?FString::Printf(TEXT(" at %s"),*S47Hap::ClockText(*H*3600.)):FString(TEXT(" never")));}
   }
   const double* Gen=R.At.Find(TEXT("n1_generator"));
   const bool bGenAhead=!bPlay||(Gen&&*Gen>9.+7./60.); // (the playtest's start at 09:07 is before the lesson: it is said short, and paid)
   Check(bAll&&bGenAhead&&R.Gap<=4.,FString::Printf(TEXT("PT159 the tick path, %s: every day and night lesson in its window, once%s; longest %.1f real minutes without a sure moment%s%s"),
    bPlay?TEXT("the first shift open until 19:00, the dusk orb 21:15 to 22:28, a Continue at 23:50"):TEXT("the first shift over at 10:30"),
    bPlay?TEXT(", the generator started ahead at 09:07"):TEXT(""),R.Gap,Miss.IsEmpty()?TEXT(""):TEXT("; missed: "),*Miss));
  }
  // the script as before (s47.loop.Night1 0) waits for the first shift's end, as it did
  FFirstTick Old;Old.Hour=13.5;Old.bNight1=false;Old.bTutorial=true;TArray<int32> Try,Over;FirstPick(FirstBeatsFor(false),TSet<FString>(),Old,Try,Over);
  FFirstTick Hard;Hard.Hour=21.7;Hard.Paced=1000;Hard.BusyFor=500;Hard.bBusy=Hard.bHardBusy=true;TArray<int32> HTry,HOver;FirstPick(Beats,TSet<FString>(),Hard,HTry,HOver);
  Check(Try.IsEmpty()&&Over.IsEmpty()&&HTry.IsEmpty(),TEXT("PT159 the script as before still waits for the first shift; no lesson is said through a danger, a big night or an encounter"));
 }
 Check(S47Hap::Clean(FdWhistle)&&!FString(FdWhistle).Contains(TEXT("47"))&&FString(FdWhistle).Len()<190,TEXT("the stranger's words name nobody and fit the CB line"));

 // FOUND-QUIET-20261205 (N-15): the quiet find holds until the look (1 s) or the morning's edge; night 2's swing is due only when owed,
 // in its window, on no big night, and seen; the clock is the game's (00:38 on night 2 is 48.63 h)
 Check(S47Hap::ClockText(AgainHour*3600.)==TEXT("00:38")&&AgainHour>FirstFoundUntil&&AgainUntil>AgainHour,TEXT("N-15 night 2's swing opens at 00:38, after night 1's finding is over"));
 Check(FoundQuietHolds(true,FirstTurnHour+.5,0.)&&FoundQuietHolds(true,FirstTurnHour+.5,.9)&&!FoundQuietHolds(true,FirstTurnHour+.5,FoundSeenNeed)
  &&!FoundQuietHolds(true,FoundQuietUntil,0.)&&!FoundQuietHolds(false,FirstTurnHour+.5,0.),TEXT("N-15 away at 00:41: no toast before the look; seen 1 s shows it; the morning's edge and the switch off show it as before"));
 Check(AgainDue(true,1,AgainHour+.01,false,1.2)&&!AgainDue(true,1,AgainHour+.01,false,.5)&&!AgainDue(true,1,AgainHour+.01,true,2.)&&!AgainDue(true,0,AgainHour+.01,false,2.)
  &&!AgainDue(true,2,AgainHour+.01,false,2.)&&!AgainDue(true,1,AgainHour-.01,false,2.)&&!AgainDue(true,1,AgainUntil,false,2.)&&!AgainDue(false,1,AgainHour+.01,false,2.),
  TEXT("N-15 night 2 at 00:38: the swing only when owed, in the window, not on a big night, with the dishes seen 1 s, never twice, and never with the switch off"));
 OK&=FirstHourSelfTest(Lines); // FIRSTHOUR-20261122
 return OK;
}

// ---------------------------------------------------------------- FIRSTHOUR-20261122: night 1 on one line (s47.loop.FirstHour)
// From the noon slip to the morning (S47Happenings.h, FirstHourOn). What each piece does, and where:
//   12:28  the noon slip's bearing (S47Places)                         17:35 the drive by the Alderete barn (the chore needs the farm)
//   14:25  Dale: every branch back narrows tonight's line              19:00 the first evening's note, heard at the OPS printer (Director)
//   19:25  the night watch on the printer (n1_watch, FirstBeatsFirstHour: where the 19:45 opening was)
//   22:00-22:15  the burst at the receiver, or on the truck's radio: the mission's three pulses twice; its place is the barn, and the
//          mission opens there (S47Happenings, array_burst; FS47Missions::OpenFromBurst), its Fix ring on the map, NOW the red circle;
//          a player out on foot then: from 22:30 the mission opens the old way (FS47Missions::HoldForBurst)
//   by the farm, that night in the dark: the truck's radio (on foot the walkie) wakes with the pulses, the barn answers in threes, the
//          night's one FLARES hit (FS47Missions::FirstHourRadio)
//   at the fence: the barn's series and a small figure in the hay door only the enlarger finds (FS47FreeformDirector, FS47Enlarger)
//   23:55  Dale signs off on the walkie, his set left on by the bed (n1_signoff, FirstBeatsFirstHour; d177: 23:20 to 00:41 had nothing
//          heard but the night log, and that waits behind a piece of unease)
//   00:41  the rack's relays, the dishes' red lamps blinking as one while they swing (TurnFirstArray)
//   08:00  the chores' pay slip, Ward's receipt on the telex, THE REPEATED INTERVAL open with its two tests on NOW (StepFirstMorning),
//          each step with its own saved flag (FhMorning); the held pay by name (FhHeld), paid all the same if the morning is missed
// Every hook asks FirstHourOn(); with s47.loop.FirstHour 0 none of it is there. Seen beats need the thing in the picture (FirstHourWatch).
void FS47Happenings::FirstHourBeat(const TCHAR* Id,EFirstHow How)
{
 if(!Id||!FirstHourOn()||!M||!M->Freeform)return;
 const double Clock=M->Freeform->Clock();
 if(FirstHourLog.Num()<64){FFirstHourRec& R=FirstHourLog.AddDefaulted_GetRef();R.Id=Id;R.Clock=Clock;R.How=How;}
 UE_LOG(LogS47FirstDay,Display,TEXT("S47: first hour: %s at %s %s"),Id,*S47Hap::ClockText(Clock),FirstHowWord(How));
}
void FS47Happenings::TellFirstHour(US47Main* Main,const TCHAR* Id,EFirstHow How)
{
 if(Main&&Main->Freeform&&Main->Freeform->Happenings)Main->Freeform->Happenings->FirstHourBeat(Id,How);
}
double FS47Happenings::FirstHourSpread(int32 Branches){return FS47Places::SpreadFor(FMath::Max(0,Branches)+1);}
int32 FS47Happenings::FirstHourBurstVia(bool bForced,bool bInBuilding,bool bDriving,bool bFirstHourNight1)
{
 if(bDriving&&bFirstHourNight1)return 2;      // at the wheel: through the truck's radio
 if(bForced||(bInBuilding&&!bDriving))return 1; // at the monitor (or F10's anywhere)
 return 0;                                      // the yard, on foot: it waits (until 01:30)
}
const TArray<FS47Happenings::FFirstHourWant>& FS47Happenings::FirstHourWants()
{
 // Hours from midnight before day 1 (night 1 is 8 to 32). Routes: 1 went out to the barn after the burst, 2 stayed at SARO, 3 both.
 static const TArray<FFirstHourWant> W={
  {TEXT("noon_slip"),12.,13.5,3},
  {TEXT("n1_slip"),12.+50./60.,Fn1DayUntil,3},
  {TEXT("n1_west"),14.+25./60.,Fn1DayUntil,3},
  {TEXT("n1_camera"),16.,Fn1DayUntil,3},
  {TEXT("n1_drive"),17.+35./60.,Fn1DayUntil,3},
  {TEXT("evening_note"),19.,19.5,3},
  {TEXT("n1_watch"),19.+25./60.,19.+50./60.,3}, // (review: the night watch's line, FirstBeatsFirstHour)
  {TEXT("n1_plan"),19.+55./60.,20.+35./60.,3},
  {TEXT("n1_fault"),20.+40./60.,21.5,3},
  {TEXT("n1_burst_cue"),21.+35./60.,22.+20./60.,3},
  {TEXT("burst"),FirstBurstFrom,FirstBurstFrom+.5,3},
  {TEXT("n1_burst_word"),22.+25./60.,23.25,3},
  {TEXT("truck_radio"),FirstBurstFrom,23.5,1},
  {TEXT("radio_dial"),FirstBurstFrom,23.5,1},
  {TEXT("barn_answer"),FirstBurstFrom,23.5,1},
  {TEXT("barn_series"),FirstBurstFrom,23.5,1},
  {TEXT("shutter"),FirstBurstFrom,23.5,1},
  {TEXT("report"),FirstBurstFrom,24.,1},
  {TEXT("n1_dale_off"),23.+20./60.,23.+55./60.,3},
  {TEXT("n1_signoff"),FirstSignoffFrom,FirstSignoffUntil,3}, // (d177: FirstBeatsFirstHour)
  {TEXT("n1_log"),24.25,24.6,3},
  {TEXT("array_turn"),FirstTurnHour,FirstTurnLive,3},
  {TEXT("array_beacons"),FirstTurnHour,FirstTurnLive,3},
  {TEXT("n1_array_log"),25.+10./60.,25.4,3},
  {TEXT("night_over"),26.,26.33,3},
  {TEXT("lab_print"),FirstBurstFrom,32.,1},
  {TEXT("morning_slip"),32.,33.,3},
  {TEXT("telex"),32.,33.,3},
  {TEXT("case_open"),32.,33.,3},
 };
 return W;
}
TArray<TPair<double,FString>> FS47Happenings::FirstHourHome()
{
 // (review) the stay-home route's beats up to the night's last word (each at its window's opening, the burst at seed 1's hour), the first
 // hour's schedule as a player in the building has it (not the CB's whistle: the truck), and the dusk orb at 18:30 (the Director's)
 TArray<TPair<double,FString>> Out;
 const auto Add=[&Out](double H,const TCHAR* Id){if(!Out.ContainsByPredicate([Id](const TPair<double,FString>& P){return P.Value==Id;}))Out.Add({H,FString(Id)});};
 const double Last=FS47FreeformSession::FirstNightRestHour;
 for(const FFirstHourWant& W:FirstHourWants())if((W.Routes&2)&&W.From>=12.&&W.From<=Last)Add(FCString::Strcmp(W.Id,TEXT("burst"))==0?FirstBurstHourFor(1,true):W.From,W.Id);
 for(const FFirstBeat& B:FirstBeatsFirstHour())if(B.From>=12.&&B.From<=Last&&FCString::Strcmp(B.Id,TEXT("cb_whistle"))!=0)Add(B.From,B.Id);
 Add(18.5,TEXT("dusk_orb"));
 return Out;
}
double FS47Happenings::FirstHourLongest(const TArray<TPair<double,FString>>& Beats,FString& OutFrom,FString& OutTo)
{
 OutFrom.Reset();OutTo.Reset();
 TArray<TPair<double,FString>> B=Beats;B.StableSort([](const TPair<double,FString>& A,const TPair<double,FString>& C){return A.Key<C.Key;});
 double Gap=0;
 for(int32 I=1;I<B.Num();++I)
 {
  const double G=FirstRealMinutes(B[I].Key)-FirstRealMinutes(B[I-1].Key);
  if(G>Gap){Gap=G;OutFrom=B[I-1].Value;OutTo=B[I].Value;}
 }
 return Gap;
}
FString FS47Happenings::FirstHourTelex(const FString& BurstClock,double BurstAz,const FString& SlewText,const FString& Frame,const FString& FrameClock)
{
 // A receipt: what came in and what is filed, nothing said of what it shows, nothing paid (PHOTO-OWN-20261120: Ward's reading is Tom's)
 FString P=TEXT("SARO / FIRST NIGHT / RECEIVED\n");
 P+=BurstClock.IsEmpty()||BurstAz<0?FString(TEXT("NO BURST LOGGED\n")):FString::Printf(TEXT("BURST OFF THE MAIN BEAM %s, BEARING %03.0f\n"),*BurstClock,BurstAz);
 P+=SlewText.IsEmpty()?FString(TEXT("NO SLEW LOGGED\n")):SlewText+TEXT("\n");
 P+=Frame.IsEmpty()?FString(TEXT("PRINTER STRIP 00:41 FILED WITH THE CASE\n")):FString::Printf(TEXT("FRAME %s %s FILED WITH THE CASE\n"),*Frame,*FrameClock);
 P+=TEXT("THE CASE IS OPEN AT OPS. NOTHING FURTHER.");
 return P;
}
FString FS47Happenings::FirstHourCaseRow(int32 Test)
{
 const FS47FreeformCases::FCaseDef& D=FS47FreeformCases::Def(0);
 if(!FS47FreeformCases::Offered(0,Test))return FString();
 const TCHAR* How=D.Tests[Test].Condition==FS47FreeformCases::ECondition::Generator?TEXT("record the pulsar on the standby generator"):TEXT("record it with the array a little beside the source");
 return FString::Printf(TEXT("CASE / %s: %s, %s (OPS case board)"),D.Title,*FString(D.Tests[Test].Name).ToLower(),How);
}
bool FS47Happenings::FirstHourSite() const
{
 for(const FSite& S:Sites)if(S.Kind==TEXT("burst")&&S.Night==1&&S.Variant==TEXT("firsthour"))return true;
 return false;
}
bool FS47Happenings::FirstHourKeepsWedge(int32 SlipDay,double Clock) const
{
 if(SlipDay!=1||!FirstHourOn())return false;
 // (d177: the burst's clock back out of Until, four days on, comes back rounded, a hair over the clock it was taken at; a map made on the
 // burst's own clock, before the clock steps again, lost the noon wedge. A second's slack.)
 for(const FSite& S:Sites)if(S.Kind==TEXT("burst")&&S.Night==1&&S.Variant==TEXT("firsthour")){const double At=S.Until-4*86400.;return Clock>=At-1.&&Clock<BurstNoon(At);}
 return false;
}
void FS47Happenings::FirstHourPrintCollected(const FString& ShotId)
{
 if(!FirstHourOn()||!M||!M->Night||!M->Night->Album||!M->UI)return;
 const FS47AlbumShot* Shot=M->Night->Album->Shots().FindByPredicate([&ShotId](const FS47AlbumShot& X){return X.Id==ShotId;});
 if(!Shot||!Shot->Targets.ContainsByPredicate([](const TPair<FString,FVector2D>& T){return T.Key.StartsWith(FS47FreeformDirector::SmallPrefix)&&T.Key.EndsWith(FirstHourBarnTail);}))return;
 // On the print it is nothing anyone could name; the enlarger at the bench says what it is (FS47Enlarger, ClaimEnlargement)
 M->UI->Thought(TEXT("Something small in the hay door."),6);
 FirstHourBeat(TEXT("lab_print"),EFirstHow::Seen);
}
void FS47Happenings::FirstHourBeacons(int32 Turned)
{
 AS47Web* W=M?M->Web.Get():nullptr;
 FS47GlowPoints* B=W?W->Glow(TEXT("ext.dishArray.beacons.points")):nullptr;
 if(!B||B->Num()==0||Turned<=0)return;
 FirstHourBeaconsBack();
 // every dish that turns, at one rate and in one phase (the first one's own rate): their red lamps blink together while they swing
 double Rate=0;
 for(int32 I=0;I<W->DishCount()&&I<B->Num()&&FhBlinkN<FhBeaconMax;++I)
 {
  if(!W->DishRemoteAvailable(I)||!B->Blink.IsValidIndex(I))continue;
  FhBlinkDish[FhBlinkN]=I;FhBlinkWas[FhBlinkN]=B->Blink[I];++FhBlinkN;
  if(Rate<=0&&B->Blink[I].X>0)Rate=B->Blink[I].X;
 }
 if(Rate<=0)Rate=2.;
 for(int32 K=0;K<FhBlinkN;++K)B->SetBlink(FhBlinkDish[K],FVector2D(Rate,0.));
 const TWeakPtr<uint8> Guard=Alive;
 FirstDay.Later.Emplace(Paced+12.,[this,Guard]{if(Guard.IsValid())FirstHourBeaconsBack();});
 UE_LOG(LogS47FirstDay,Display,TEXT("S47: first hour: %d beacons held as one at %.2f for 12 s"),FhBlinkN,Rate);
}
void FS47Happenings::FirstHourBeaconsBack()
{
 if(FhBlinkN<=0)return;
 AS47Web* W=IsValid(M)&&IsValid(M->Web.Get())?M->Web.Get():nullptr;
 if(FS47GlowPoints* B=W?W->Glow(TEXT("ext.dishArray.beacons.points")):nullptr)for(int32 K=0;K<FhBlinkN;++K)if(B->Blink.IsValidIndex(FhBlinkDish[K]))B->SetBlink(FhBlinkDish[K],FhBlinkWas[K]);
 FhBlinkN=0;
}
void FS47Happenings::FirstHourPulses(US47Main* Main,float After,bool bRadio)
{
 US47Audio* A=Main?Main->Audio.Get():nullptr;if(!A)return;
 if(!bRadio||!A->Ctx.IsValid()){FS47Missions::Pulses(A,After);return;}
 // the set needs a moment to come up: its crackle, then the pulses through its own speaker (the effects bus if it has none)
 A->Ctx->SetTimeout(.3,[W=TWeakObjectPtr<US47Audio>(A),After]
 {
  US47Audio* Au=W.Get();if(!Au)return;
  FS47Sound C;C.Dest=TEXT("radio");C.Gain=.3f;Au->Sfx(Au->Or(TEXT("radio_crackle_short"),TEXT("alienRadio")),C);
  FS47Missions::Pulses(Au,FMath::Max(.05f,After-.3f),Au->RadioIn());
 });
}
bool FS47Happenings::FirstHourHolds() const{return FirstHourOn()&&!(FhMorning&FhMorningSlip);}
int32 FS47Happenings::FirstHourPayHeld(bool& bOutSlip)
{
 // the held chores on one slip, each by what it taught, in the lessons' order, stamped FIRST NIGHT (FS47FreeformSession::OpenSlip, CloseSlip)
 bOutSlip=false;
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F)return 0;
 bOutSlip=F->OpenSlip();int32 Paid=0;
 for(const FFn1Lesson& L:Fn1Lessons())if(L.Chore&&L.Pay>0&&FhHeld.Contains(L.Beat))Paid+=F->EarnSide(L.Pay,L.Teaches);
 FhHeld.Reset();
 if(bOutSlip)F->CloseSlip(TEXT("FIRST NIGHT"),F->StandbyNetLine(Paid)); // PLAY-1127-C: $7 on the slip, $4 standby off the cash, $3 to cash, said
 return Paid;
}
void FS47Happenings::StepFirstMorning()
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(bFhMorningOver||!F||!M->World)return;
 bool bSlip=false;
 // (review) the first hour switched off with pay still held: paid now, as night 1 had it before
 if(!FirstHourOn())
 {
  if(FhHeld.Num()>0){const int32 N=FhHeld.Num(),Paid=FirstHourPayHeld(bSlip);UE_LOG(LogS47FirstDay,Display,TEXT("S47: first hour off: %d held chores paid, $%d"),N,Paid);}
  return;
 }
 const double Hour=F->Clock()/3600.;
 if(Hour<32.)return; // (cheap first: nothing below before 08:00 on day 2)
 // (a save of this line's first build has the record with the slip paid, and maybe neither the receipt nor the case: those below)
 if(!(FhMorning&FhMorningSlip)&&F->HasFinding(FhMorningKey))FhMorning|=FhMorningSlip;
 if(!(FhMorning&FhMorningSlip))
 {
  if(Hour>=FirstFoundUntil+1.)
  {
   // (review) never at SARO from 08:00 to the evening after: the held pay all the same, on its slip; no receipt and no case then
   const int32 N=FhHeld.Num(),Paid=N>0?FirstHourPayHeld(bSlip):0;
   FhMorning=FhMorningSlip|FhMorningTelex|FhMorningCase;bFhMorningOver=true;
   UE_LOG(LogS47FirstDay,Display,TEXT("S47: first hour: the first morning was never at SARO; %d held chores paid, $%d"),N,Paid);
   return;
  }
  if(!FirstMorningDue(Hour,M->World->Area==TEXT("saro"),false))return;
  // a. the chores' pay on one slip, each by what it taught, stamped FIRST NIGHT
  const int32 Chores=FhHeld.Num(),Paid=FirstHourPayHeld(bSlip);
  FhMorning|=FhMorningSlip;FhMorningAt=Paced;FhTelexTry=Paced+3.;
  if(Chores>0)FirstHourBeat(TEXT("morning_slip"),bSlip?EFirstHow::Heard:EFirstHow::Text);
  UE_LOG(LogS47FirstDay,Display,TEXT("S47: first hour: morning, %d chores on the slip, $%d"),Chores,Paid);
 }
 // b. Ward's receipt (from 3 s on, again every 5 s while the machine is full) and c. the case (from 9 s on), each with its own flag and
 // made from what is saved (the burst's site, the turn's record, the mission's frame), so that a Continue between them loses neither
 const bool bTelexDue=!(FhMorning&FhMorningTelex)&&Paced>=FhTelexTry;
 const bool bCaseDue=!(FhMorning&FhMorningCase)&&Paced>=FhMorningAt+9.;
 if(bTelexDue||bCaseDue)
 {
  FString BurstClock;double BurstAz=-1;
  for(const FSite& S:Sites)if(S.Kind==TEXT("burst")&&S.Night==1&&S.Az>=0){BurstClock=FdClock(S.Until-4*86400.);BurstAz=S.Az;}
  const bool bTurned=F->HasFinding(FirstTurnKey);
  const FS47Missions* Mis=F->Director?F->Director->Mission():nullptr;
  const FS47MissionEvidence* Photo=Mis?Mis->State().Find(TEXT("photo")):nullptr;
  if(BurstClock.IsEmpty()&&!bTurned)
  {
   // nothing came and nothing turned: the slip was the morning
   FhMorning|=FhMorningTelex|FhMorningCase;
   if(!F->HasFinding(FhMorningKey))F->RecordEvidence(FhMorningKey,FString::Printf(TEXT("FIRST NIGHT / %s The night's pay slip. Nothing on the log for the office."),*FdClock(F->Clock())));
  }
  if(bTelexDue&&!(FhMorning&FhMorningTelex))
  {
   if(F->OnTelex(FhTelexId)||F->InTelexTray(FhTelexId))FhMorning|=FhMorningTelex;
   else
   {
    const double TurnAz=FirstBearing();
    const FString Slew=bTurned&&TurnAz>=0?FString::Printf(TEXT("ARRAY ON REMOTE 00:41, SLEW %03.0f, EL 4, OPERATOR NONE"),TurnAz):FString();
    const FString Frame=Photo?Photo->PhotoId:FString(),FrameAt=Photo?FdClock(Photo->Clock):FString();
    if(F->QueueTelex(FhTelexId,TEXT("First night: receipt"),TEXT("DISTRICT OFFICE / DR. WARD"),FirstHourTelex(BurstClock,BurstAz,Slew,Frame,FrameAt))){FhMorning|=FhMorningTelex;FirstHourBeat(TEXT("telex"),EFirstHow::Heard);}
    else FhTelexTry=Paced+5.;
   }
  }
  if(bCaseDue&&!(FhMorning&FhMorningCase))
  {
   // THE REPEATED INTERVAL opens on it, its source the frame (or the turn), the barn's observation a lead; its tests on NOW (Tasks)
   const auto* C=F->CaseFile().Get(0);
   if(!(C&&C->bOpen))
   {
    const bool bWent=Photo||(Mis&&Mis->State().Seen.Contains(TEXT("barn")));
    const double RefClock=Photo&&Photo->Clock>0?Photo->Clock:FirstTurnHour*3600.;
    if(F->OpenFirstHourCase(RefClock,bWent?FString(TEXT("alderete.barn.n1")):FString()))FirstHourBeat(TEXT("case_open"),EFirstHow::Heard);
   }
   FhMorning|=FhMorningCase;
   if(!F->HasFinding(FhMorningKey))F->RecordEvidence(FhMorningKey,FString::Printf(TEXT("FIRST NIGHT / %s The night's pay slip, the office's receipt on the telex, and the first case opened at OPS."),*FdClock(F->Clock())));
  }
 }
 if((FhMorning&(FhMorningSlip|FhMorningTelex|FhMorningCase))==(FhMorningSlip|FhMorningTelex|FhMorningCase))bFhMorningOver=true;
}
void FS47Happenings::LoadFirstHour(const S47J::FObj& Saved)
{
 FhHeld.Reset();FhMorning=0;FhMorningAt=FhTelexTry=0;bFhMorningOver=false;
 for(FFhWatch& W:FhWatch)W=FFhWatch();
 if(!Saved.IsValid())return;
 for(const FString& B:S47J::Strs(Saved,TEXT("fhHeld")))if(const FFn1Lesson* L=Fn1Find(B);L&&L->Chore&&L->Pay>0)FhHeld.AddUnique(B);
 FhMorning=FMath::Clamp(S47J::Int(Saved,TEXT("fhMorning")),0,FhMorningSlip|FhMorningTelex|FhMorningCase);
 FirstDay.Again=FMath::Clamp(S47J::Int(Saved,TEXT("fhAgain")),0,2);
 FirstDay.bFoundWait=S47J::Int(Saved,TEXT("fhFoundWait"))!=0; // (the wait goes on after a Continue; the live show is not replayed) // FOUND-QUIET-20261205 (optional: an older save has none)
}
void FS47Happenings::SaveFirstHour(const S47J::FObj& O) const
{
 if(!O.IsValid())return;
 if(!FhHeld.IsEmpty())S47J::Set(O,TEXT("fhHeld"),FhHeld);
 if(FhMorning>0)S47J::Set(O,TEXT("fhMorning"),FhMorning);
 if(FirstDay.Again>0)S47J::Set(O,TEXT("fhAgain"),FirstDay.Again);
 if(FirstDay.bFoundWait)S47J::Set(O,TEXT("fhFoundWait"),1);
}
bool FS47Happenings::FirstHourInView(const US47Main* Main,const FVector& AtUE)
{
 const AS47Web* W=Main?Main->Web.Get():nullptr;
 UWorld* World=IsValid(W)?W->GetWorld():nullptr;
 const APlayerController* PC=World?World->GetFirstPlayerController():nullptr;
 FVector2D Screen;int32 Wide=0,High=0;
 if(!PC||!PC->ProjectWorldLocationToScreen(AtUE,Screen))return false;
 PC->GetViewportSize(Wide,High);
 // in the middle of the picture, not caught at its edge
 return Wide>0&&High>0&&Screen.X>=Wide*.2&&Screen.X<=Wide*.8&&Screen.Y>=High*.2&&Screen.Y<=High*.8;
}
void FS47Happenings::FirstHourWatch(const TCHAR* Id,const FVector* AtUE,int32 N,double Seconds)
{
 if(!Id||!AtUE||N<=0||!FirstHourOn()||!FMath::IsFinite(Seconds))return;
 FFhWatch* Slot=nullptr;
 for(FFhWatch& W:FhWatch)if(!W.Id||FCString::Strcmp(W.Id,Id)==0){Slot=&W;break;}
 if(!Slot){UE_LOG(LogS47FirstDay,Display,TEXT("S47: first hour: no room to watch %s"),Id);return;}
 Slot->Id=Id;Slot->N=FMath::Min(N,4);Slot->Until=Paced+FMath::Max(1.,Seconds);
 for(int32 K=0;K<Slot->N;++K)Slot->At[K]=AtUE[K];
}
void FS47Happenings::WatchFirstHour(US47Main* Main,const TCHAR* Id,const FVector& AtUE,double Seconds)
{
 if(Main&&Main->Freeform&&Main->Freeform->Happenings)Main->Freeform->Happenings->FirstHourWatch(Id,&AtUE,1,Seconds);
}
void FS47Happenings::StepFirstHourWatch()
{
 for(FFhWatch& W:FhWatch)
 {
  if(!W.Id)continue;
  bool bSeen=false;
  for(int32 K=0;K<W.N&&!bSeen;++K)bSeen=FirstHourInView(M,W.At[K]);
  if(bSeen){FirstHourBeat(W.Id,EFirstHow::Seen);W.Id=nullptr;continue;}
  if(Paced>=W.Until){UE_LOG(LogS47FirstDay,Display,TEXT("S47: first hour: %s was never in the picture (not a seen beat)"),W.Id);W.Id=nullptr;}
 }
}
bool FS47Happenings::FirstHourSelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s first hour: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 {
  // the burst between 22:00 and 22:15 (the same roll as before, a quarter of the span), before the burst's word at 22:25 and after the hiss
  bool bIn=true,bOld=true;
  for(int32 Seed=1;Seed<=400;++Seed)
  {
   const double H=FirstBurstHourFor(Seed,true),Old=FirstBurstHourFor(Seed,false);
   bIn&=H>=FirstBurstFrom&&H<=FirstBurstFrom+.25&&H<22.+25./60.&&H>21.+35./60.;
   bOld&=Old>=FirstBurstFrom&&Old<FirstBurstFrom+FirstBurstSpan&&H<=Old+1e-9;
  }
  Check(bIn&&bOld,TEXT("the first night's burst comes between 22:00 and 22:15 with the first hour (22:00 to 23:15 without), after the hiss and before the burst's word"));
 }
 Check(FirstHourSpread(0)==20.&&FirstHourSpread(1)==12.&&FirstHourSpread(2)<FirstHourSpread(1)&&FirstHourSpread(-3)==20.,TEXT("every branch back narrows the night's line: 20 degrees with none, 12 with the west branch"));
 Check(FirstHourBurstVia(false,true,false,true)==1&&FirstHourBurstVia(false,false,true,true)==2&&FirstHourBurstVia(false,false,false,true)==0&&FirstHourBurstVia(false,false,true,false)==0
  &&FirstHourBurstVia(false,true,false,false)==1&&FirstHourBurstVia(true,false,false,false)==1&&FirstHourBurstVia(true,false,true,true)==2,
  TEXT("the burst at the receiver in the building, on the truck's radio at the wheel (the first night with the first hour), else it waits; F10 anywhere"));
 {
  // the beats each route is held to: inside night 1 and its morning, each once, the lessons where their table opens them
  bool bWin=true,bLessons=true;TSet<FString> Seen;
  for(const FFirstHourWant& W:FirstHourWants())
  {
   bWin&=W.From<W.Until&&W.From>=12.&&W.Until<=33.&&W.Routes>=1&&W.Routes<=3&&!Seen.Contains(W.Id);Seen.Add(W.Id);
   if(FString(W.Id).StartsWith(TEXT("n1_")))bLessons&=FirstBeatsFirstHour().ContainsByPredicate([&W](const FFirstBeat& B){return FCString::Strcmp(B.Id,W.Id)==0&&FMath::IsNearlyEqual(B.From,W.From,1e-6);});
  }
  Check(bWin&&bLessons,TEXT("the first hour's beats are inside night 1 and its morning, each once, and the lessons open where the first hour's schedule has them"));
 }
 {
  // (review) the first hour's schedule: the paced night as it is, and the night watch's line between 19:00 and 19:55, where the 19:45
  // opening was; its gaps counted without that opening (the burst has it)
  const TArray<FFirstBeat>& Fh=FirstBeatsFirstHour();const TArray<FFirstBeat>& Paced=FirstBeatsFor(true);
  bool bKeeps=Fh.Num()==Paced.Num()+2,bOrder=true;double Last=0; // (the night watch's line and, d177, the sign-off)
  for(const FFirstBeat& B:Paced)bKeeps&=Fh.ContainsByPredicate([&B](const FFirstBeat& X){return FCString::Strcmp(X.Id,B.Id)==0&&X.From==B.From&&X.Until==B.Until&&X.bSure==B.bSure;});
  for(const FFirstBeat& B:Fh){bOrder&=B.From>=Last;Last=B.From;}
  const FFirstBeat* Watch=Fh.FindByPredicate([](const FFirstBeat& B){return FCString::Strcmp(B.Id,TEXT("n1_watch"))==0;});
  const FFn1Lesson* L=Fn1Find(TEXT("n1_watch"));
  const bool bWatch=Watch&&Watch->bSure&&Watch->bHint&&Watch->From>FS47FreeformSession::FirstShiftEndHour&&Watch->Until<19.+55./60.&&L&&FString(L->Note).StartsWith(TEXT("{at} "))&&S47Hap::Clean(L->Note)
   &&!FString(L->Note).Contains(TEXT("47"))&&!L->Dale&&!L->Chore&&L->Pay==0&&FCString::Strcmp(L->Level,TEXT("hint"))==0;
  const double Gap=Night1LongestGap(Fh,10.5,FS47FreeformSession::FirstNightRestHour,false),Evening=Night1LongestGap(Fh,19.,20.,false),Before=Night1LongestGap(Paced,19.,20.,false);
  Check(bKeeps&&bOrder&&bWatch&&Gap<=4.&&Evening<=2.5&&Before>Evening,FString::Printf(TEXT("the first hour's schedule keeps the paced night and adds the night watch's line at 19:25; without the 19:45 opening the longest stretch is %.1f real minutes, 19:00 to 20:00 %.1f (%.1f without the line)"),Gap,Evening,Before));
  // (d177) the sign-off: sure, said wherever the player is (the walkie, the OPS line, the list), after his rule at 23:20 and over soon
  // enough that the night log still has its window after the lessons' spacing; plain words, nobody named, no chore; 23:20 to 00:41 shorter
  const FFirstBeat* Off=Fh.FindByPredicate([](const FFirstBeat& B){return FCString::Strcmp(B.Id,TEXT("n1_signoff"))==0;});
  const FFirstBeat* Rule=Fh.FindByPredicate([](const FFirstBeat& B){return FCString::Strcmp(B.Id,TEXT("n1_dale_off"))==0;});
  const FFirstBeat* NightLog=Fh.FindByPredicate([](const FFirstBeat& B){return FCString::Strcmp(B.Id,TEXT("n1_log"))==0;});
  const FFn1Lesson* SL=Fn1Find(TEXT("n1_signoff"));
  bool bOffWords=SL&&SL->Dale&&SL->Ops&&SL->List&&FString(SL->Dale).EndsWith(TEXT("Out."))&&FString(SL->Ops).Contains(TEXT(" / "))&&FString(SL->List).StartsWith(TEXT("FIRST DAY LIST / "))&&FString(SL->Note).StartsWith(TEXT("{at} "))
   &&!SL->Ahead&&!SL->Chore&&SL->Pay==0&&FCString::Strcmp(SL->Level,TEXT("hint"))==0;
  if(SL)for(const TCHAR* W:{SL->Note,SL->Dale,SL->Ops,SL->List})bOffWords&=W&&S47Hap::Clean(W)&&!FString(W).Contains(TEXT("47"))&&FCString::Strlen(W)<260;
  const bool bOff=Off&&Rule&&NightLog&&Off->bSure&&Off->bHint&&Off->From<24.&&Off->From>Rule->From&&Off->Until<=NightLog->From&&FirstRealMinutes(NightLog->Until)-FirstRealMinutes(Off->Until)>Fn1Spacing/60.
   &&FirstHourWants().ContainsByPredicate([Off](const FFirstHourWant& W){return FCString::Strcmp(W.Id,TEXT("n1_signoff"))==0&&W.From==Off->From&&W.Until==Off->Until&&W.Routes==3;});
  // (the sure moments from 23:00 to the turn, the turn itself the last: Night1LongestGap's anchors start at 19:00. The night log is not
  // sure, so the sign-off's 23:55 to the turn's 00:41 is the longest: 46 game minutes at 45/11 real minutes an hour, 3.14 real minutes,
  // 5.52 without it from the rule at 23:20; 3.2 holds that, well inside the four-minute rule)
  const auto LateGap=[](const TArray<FFirstBeat>& Bs)
  {
   TArray<double> At={FirstTurnHour};
   for(const FFirstBeat& B:Bs)if(B.bSure&&B.From>=23.&&B.From<FirstTurnHour)At.Add(B.From);
   At.Sort();double G=0;
   for(int32 I=1;I<At.Num();++I)G=FMath::Max(G,FirstRealMinutes(At[I])-FirstRealMinutes(At[I-1]));
   return G;
  };
  const double Late=LateGap(Fh),LateBefore=LateGap(Paced);
  Check(bOff&&bOffWords&&Late<LateBefore&&Late<=3.2,FString::Printf(TEXT("the first hour's sign-off on the walkie at 23:55 (or the OPS line), between the rule at 23:20 and the night log, in plain words: 23:00 to 00:41 longest %.1f real minutes (%.1f without it)"),Late,LateBefore));
 }
 {
  // a player who stays at SARO, on an unheld clock: no stretch of more than four real minutes without something heard or seen. (Review:)
  // the list is made from the tables (FirstHourHome), so that a window moved in them moves the measure; with too few beats it fails
  const TArray<TPair<double,FString>> Home=FirstHourHome();
  FString From,To;const double Gap=FirstHourLongest(Home,From,To);
  FString F2,T2;const double Two=FirstHourLongest({{20.,TEXT("a")},{19.,TEXT("b")},{19.25,TEXT("c")}},F2,T2);
  const bool bHas=Home.ContainsByPredicate([](const TPair<double,FString>& P){return P.Value==TEXT("n1_watch");})&&Home.ContainsByPredicate([](const TPair<double,FString>& P){return P.Value==TEXT("burst");})
   &&!Home.ContainsByPredicate([](const TPair<double,FString>& P){return P.Value==TEXT("cb_whistle")||P.Value==TEXT("truck_radio")||P.Value==TEXT("late_stir");});
  Check(Home.Num()>=20&&bHas&&Gap<=4.&&Gap>0&&FMath::IsNearlyEqual(Two,FirstRealMinutes(20.)-FirstRealMinutes(19.25),1e-9)&&F2==TEXT("c")&&T2==TEXT("a"),
   FString::Printf(TEXT("staying at SARO the first night has something heard or seen every four real minutes or less (%d beats from the tables, longest %.1f, %s to %s); the measure sorts by the clock"),Home.Num(),Gap,*From,*To));
 }
 {
  const FString Out=FirstHourTelex(TEXT("22:07"),172.,TEXT("ARRAY ON REMOTE 00:41, SLEW 172, EL 4, OPERATOR NONE"),TEXT("album7"),TEXT("22:38"));
  const FString Home=FirstHourTelex(TEXT("22:07"),172.,TEXT("ARRAY ON REMOTE 00:41, SLEW 172, EL 4, OPERATOR NONE"),FString(),FString());
  Check(Out.Contains(TEXT("FRAME album7 22:38 FILED WITH THE CASE"))&&Out.Contains(TEXT("BURST OFF THE MAIN BEAM 22:07, BEARING 172"))&&Out.Contains(TEXT("00:41"))&&Home.Contains(TEXT("PRINTER STRIP 00:41 FILED WITH THE CASE"))
   &&!Home.Contains(TEXT("FRAME "))&&!Out.Contains(TEXT("$"))&&!Out.Contains(TEXT(":47"))&&Out.Len()<600&&FirstHourTelex(FString(),-1,FString(),FString(),FString()).Contains(TEXT("NO BURST LOGGED")),
   TEXT("Ward's receipt names the burst, the slew and the barn's frame (or the printer's strip), and pays and judges nothing"));
 }
 {
  int32 Rows=0;bool bWords=true;
  for(int32 T=0;T<FS47FreeformCases::TestCount;++T){const FString R=FirstHourCaseRow(T);if(R.IsEmpty())continue;++Rows;bWords&=R.StartsWith(TEXT("CASE / THE REPEATED INTERVAL: "))&&R.Len()<140;}
  Check(Rows==2&&bWords&&FirstHourCaseRow(2).IsEmpty(),TEXT("the first case's NOW rows: one for each test it offers (the generator, beside the source), none for the withdrawn repeat"));
 }
 Check(!FirstMorningDue(31.99,true,false)&&FirstMorningDue(32.,true,false)&&!FirstMorningDue(32.5,false,false)&&!FirstMorningDue(32.5,true,true)&&!FirstMorningDue(FirstFoundUntil+1.,true,false),
  TEXT("the first morning comes once, from 08:00 on day 2, at SARO, until the evening after"));
 Check(FString(Fn1FirstHourAdd(TEXT("n1_west"))).Contains(TEXT("narrows"))&&FString(Fn1FirstHourAdd(TEXT("n1_drive"))).Contains(TEXT("road"))&&!FString(Fn1FirstHourAdd(TEXT("n1_drive"))).Contains(TEXT("Alderete"))
  &&!FString(Fn1FirstHourAdd(TEXT("n1_drive"))).Contains(TEXT("barn"))&&!Fn1FirstHourAdd(TEXT("n1_camera"))
  &&Fn1Before(TEXT("Go. Out."),TEXT("Now."))==TEXT("Go. Now. Out.")&&Fn1Before(TEXT("OPS / Go."),TEXT("Now."))==TEXT("OPS / Go. Now.")&&Fn1Before(nullptr,TEXT("Now.")).IsEmpty()
  &&Fn1Before(Fn1Find(TEXT("n1_west"))->Dale,Fn1FirstHourAdd(TEXT("n1_west"))).Len()<260,
  TEXT("Dale's west-branch and drive lessons say what they do for tonight's line, before his Out., within the walkie's line; the drive names no place past the windmill"));
 {
  // NO-ARRAY-PHOTO-20261124: the camera lesson's words without the errand, each in its place's form and plain; the lab's introduction is
  // the chore line already there (no new words for it), and the chore pays as before
  const FFn1Lesson* Cam=Fn1Find(TEXT("n1_camera"));
  bool bWords=Cam&&Cam->Chore&&FString(Cam->Chore).Contains(TEXT("Now the lab"))&&Cam->Pay==3&&FString(NapDale).EndsWith(TEXT(" Out."))&&FString(NapAhead).EndsWith(TEXT(" Out."))
   &&FString(NapOps).StartsWith(TEXT("OPS / "))&&FString(NapList).StartsWith(TEXT("FIRST DAY LIST / "))&&FString(NapNote).StartsWith(TEXT("{at} "));
  for(const TCHAR* W:{NapNote,NapDale,NapOps,NapList,NapAhead}){const FString S=W;bWords&=S47Hap::Clean(S)&&!S.Contains(TEXT("47"))&&!S.Contains(TEXT("dish"))&&!S.Contains(TEXT("frame"))&&!S.Contains(TEXT("array"))&&S.Len()<120;}
  Check(bWords,TEXT("NO-ARRAY-PHOTO the 16:00 camera lesson asks for no frame of the dishes, in plain words; the photo lab comes in Dale's existing chore line, the chore still $3"));
 }
 {
  // NO-ARRAY-PHOTO-20261124: what does the camera's chore: an exposed frame of the player's own waiting at SARO, nothing else
  FS47AlbumShot Ok;Ok.Url=TEXT("data:x");Ok.LabStage=0;
  FS47AlbumShot Gone=Ok;Gone.bUnavailable=true;FS47AlbumShot Away=Ok;Away.TownUntil=100.;FS47AlbumShot Trail=Ok;Trail.bInTrail=true;
  FS47AlbumShot Extra=Ok;Extra.bExtraFrame=true;FS47AlbumShot Collected=Ok;Collected.LabStage=3;FS47AlbumShot Instant=Ok;Instant.LabStage=-1;
  Check(NapFrameWaits({Ok})&&NapFrameWaits({Collected,Ok})&&!NapFrameWaits({})&&!NapFrameWaits({Gone,Away,Trail,Extra,Collected,Instant}),
   TEXT("NO-ARRAY-PHOTO the camera's chore comes with the first exposed frame waiting for the tanks (not one away, in a trail camera, extra, unavailable or through already)"));
 }
 Check(!FirstHourOn()||Night1On(),TEXT("the first hour only with the paced first night (s47.loop.Night1)"));
 return OK;
}
