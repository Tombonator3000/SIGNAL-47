#include "S47Happenings.h"
#include "S47TextFix.h"
#include "S47Audio.h"
#include "S47CB.h"
#include "S47Drive.h"
#include "S47FarmSite.h"
#include "S47FarmAnchors.h"
#include "S47Gaze.h"
#include "S47Glimpses.h"
#include "S47Seen.h"
#include "S47EventPlaces.h"
#include "S47FieldRadio.h"
#include "S47ArrayShot.h"
#include "S47Glance.h"
#include "S47Flow.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Keys.h"
#include "S47LoopWeek1.h"
#include "S47Dossier.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47NightRhythm.h"
#include "S47NightTally.h"
#include "S47Omen.h"
#include "S47OpenLand.h"
#include "S47OutsideLight.h"
#include "S47Places.h"
#include "S47Radio.h"
#include "S47Rhythm.h"
#include "S47SaroNight.h"
#include "S47SaroPower.h"
#include "S47SaroKnows.h"
#include "S47SaroSave.h"
#include "S47ScriptPlayer.h"
#include "S47Story.h"
#include "S47Taken.h"
#include "S47Town.h"
#include "S47TownLayer.h"
#include "S47Trouble.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47SpineWeek1.h"
#include "S47EventsWait.h"
#include "S47World.h"
#include "S47WeekCase.h"
#include "S47SkyVisitors.h"
#include "S47Three.h"
#include "S47FxLift.h"
#include "S47FxPass.h"
#include "NiagaraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "CoreGlobals.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "S47CraftBody.h" // UFO-BODIES-20261203

DEFINE_LOG_CATEGORY_STATIC(LogS47BigNight,Log,All);

// M7, the first big night (Tom, 9 November 2026: «Første uken må ha litt mer innhold. Det må skje noe stort natt to eller tre for å
// gi både pekepinn på hva som kan skje fremover og hekte spillere»). One authored thing, seeded: the night (2 or 3), the hour (after
// two), and one of three shapes out on the land. What the player meets, by the seconds of the event's own age (FS47Happenings::Now):
//    0  the night goes quiet: crickets, a dog far off, the room's hum drops; the gear starts to feel something near (S47Omen)
//    3  a low note comes up, two tones close together that beat, under everything, for half a minute
//    6  every instrument at once: the rack's alarms, relays, the printer, the phone once; the truck's lamps blink, the lamp cuts out
//    8  the power flickers: SARO's lights and the yard's sodium lamps, Caliche's street lamps one by one
//   10  the array turns by itself, every dish on remote together, to one point low on the horizon, the motors loud in the yard
//   27  out there, in that direction, for nine seconds: a column of light stands up off the land and goes down into it ("column"),
//       or a light comes down fast and lights the ground where it goes out ("fall"), or a dozen small lights rise together and go
//       out all at once ("rise"); SARO goes dark under it, the truck's lights die
//   36  the note stops dead; silence. A boom arrives late with the distance (not after the rise: a gust)
//   42  the lights come back, the sodium lamps warming slowly; the printer runs one line by itself; the array stays where it went
//  110  over; the ground is quiet a while (it held the rhythm's ground throughout)
// The day after: the array still pointed there and its record (the night log's instrument line), Dale on the walkie (or his slip by
// the phone), 1420 talking about the lights, the CB in the evening, the Thursday Ledger from the findings, and the mark at the place
// with a lead to somewhere else (the visitors' case). Never 47 seconds, never its hour 02:29, nothing of Story's far side.
namespace S47Hap
{
 FString ClockText(double Clock);
 double Bearing(double Az);
 FString Compass(double Az);
 bool Clean(const FString& Text);
 bool Concluding(const FString& Text);
 double HourOf(double Clock);
}
namespace S47HapOmen
{
 void Forewarn(US47Main* M,const FString& Id,const FVector& Eye,const FVector* At,double Dist,double Severity,double Seconds);
}
namespace S47Big
{
 constexpr double Tone=3,Rack=6,Flick=8,Turn=10,Climax=27,ClimaxEnd=36,Back=42,Record=44,Len=110;
 const TCHAR* const Names[]={TEXT("column"),TEXT("fall"),TEXT("rise")};
 constexpr uint32 SaltNight=0x42494731u,SaltHour=0x42494732u,SaltVar=0x42494733u;
 // CHAIN-4-20261109: the first night of each round's window of four (round 0 is nights 2 to 3), and the salt of its place.
 // M7-SPREAD-20261113 (M7): a fourth window, nights 23 to 26 (off Ward's Monday 22 and 29 and the three nights before the assessment).
 // LOOP-R8B-20261117 (the week-two critic: week two had its one round early, 9 to 12, and nothing of it on 13 and 14, as week one):
 // week two's window is 11 to 14, so that the round or its days after are always on nights 13 and 14; the next round keeps clear
 // of its days after (FS47Happenings::BigRoundNight).
 constexpr int32 RoundFrom[]={2,11,16,23},RoundSpan=4;
 static_assert(UE_ARRAY_COUNT(RoundFrom)==FS47Happenings::BigRounds,"one window for each round");
 constexpr uint32 SaltPlace=0x42494737u;
 double Smooth(double A,double B,double X){const double T=FMath::Clamp((X-A)/FMath::Max(1e-6,B-A),0.,1.);return T*T*(3-2*T);}
 // Level in three's terms (y up): the way along the ground, x and z (FVector::GetSafeNormal2D keeps x and y, which is wrong here).
 FVector Level(const FVector& V){return FVector(V.X,0,V.Z).GetSafeNormal();}
 // The hour as the records write it, never at Story's minute: 02:47 is written 02:48.
 FString Clock(double At){FString T=S47Hap::ClockText(At);if(T.EndsWith(TEXT(":47")))T=T.LeftChop(2)+TEXT("48");return T;}
 // Story's dark minute and the minutes round it: the big night never starts in them, however late it is let go.
 bool StoryWindow(double NightHour){return NightHour>=26.33&&NightHour<26.67;}
 // The words with their places filled in (FString::Printf takes only a literal).
 FString Put(const TCHAR* Text,const FString& Place,const FString& Clock=FString(),const FString& Way=FString(),double Az=0,double El=0)
 {
  return FString(Text).Replace(TEXT("{place}"),*Place).Replace(TEXT("{clock}"),*Clock).Replace(TEXT("{way}"),*Way)
   .Replace(TEXT("{az}"),*FString::Printf(TEXT("%03.0f"),Az)).Replace(TEXT("{el}"),*FString::Printf(TEXT("%.0f"),El));
 }
 // Dale's own words on the walkie: his set's prefix, so that no line of his here names him.
 FString Dale(const FString& Text){return FString(TEXT("DALE"))+TEXT(": ")+Text;}
 // What each shape leaves and how it is told. {place}: the place as spoken; {clock}: the hour; {way}: which way; {az}, {el}: the array.
 struct FWords
 {
  const TCHAR* Seen;      // the record when the player saw it
  const TCHAR* DaleLine;  // his second line
  const TCHAR* Caller;    // 1420
  const TCHAR* Voice;     // the caller's voice
  const TCHAR* Earl;      // the host's answer
  const TCHAR* Cb;        // the CB the next evening
  const TCHAR* Passed;    // the same as Dale passes it on
  const TCHAR* Title;     // the mark's panel
  const TCHAR* Mark;      // what the mark is, looked at
  const TCHAR* Lead;      // the thread out of it: {place} somewhere not heard of yet
  const TCHAR* Found;     // the record at the mark
 };
 const FWords Words[]={
  {TEXT("At {clock} a column of pale light stood up off the land out past {place}, {way}, for a few seconds, and went back down into the ground. The note under everything stopped with it."),
   TEXT("And a boy at the trailer park says a light stood up out past {place} like a fence post a mile high, and the yard lamps went out with it. Boys say things. The lamps I can see."),
   TEXT("Earl, I was up with the baby the other night, after two, and a light stood straight up out past {place}. Like a searchlight with nobody under it. Then every light in the house went."),TEXT("woman"),
   TEXT("You're not the first call about that, ma'am, and nobody's told me what it was. If it was the base, they're not saying."),
   TEXT("Breaker one-nine. Anybody else lose their dash lights last night, after two, out by {place}? Whole truck went dark and the radio sang one note at me."),
   TEXT("A trucker says his lights went out last night by {place}, and the radio sang one note."),
   TEXT("GLASSED GROUND"),
   TEXT("A disc of ground about two yards across has gone to glass: dark, glossy, cracked like a dry pond, still a little warm under the hand. A ring of pale ash around it. In the ash, small bare prints go round the glass twice, close together, and then go off in one line."),
   TEXT(" The line of prints goes off toward {place}. It is on your map."),
   TEXT("Out at {place} a disc of ground gone to glass, still warm, with a ring of ash around it. Small bare prints in the ash go round it twice and then off in one line.")},
  {TEXT("At {clock} a light came down fast out past {place}, {way}, and lit up the ground where it went out. A boom came after it, late."),
   TEXT("The county had three calls before four about something coming down out past {place}. And a boom that woke every dog in Caliche. A boom. Not a plane. I asked them."),
   TEXT("Earl, something came down out past {place} the other night. Lit the whole sky white and then a boom like they used to make at the mine. My windows are still talking about it."),TEXT("man"),
   TEXT("The county says there's no plane missing. That's all I've got, folks. If you find a piece of anything out there, leave it be and call the sheriff."),
   TEXT("Breaker one-nine. Who else heard that boom out by {place} last night? Lit me up like noon in the mirror. I pulled over and waited, and nothing came."),
   TEXT("A trucker says something came down by {place} last night, with a boom, and lit his mirror up."),
   TEXT("THE FURROW"),
   TEXT("A furrow about twenty yards long, a foot deep at its end, the caliche thrown up in a lip on either side and burnt black along the bottom. It starts shallow and goes deeper, and at the deep end there is nothing: no hole, no piece of anything. The brush either side is laid down flat, all pointing away."),
   TEXT(" Sighted along it, the furrow points back the way it came: toward {place}. It is on your map."),
   TEXT("Out at {place} a burnt furrow about twenty yards long, deepest at the end, and nothing at the end of it. The brush either side laid flat, pointing away.")},
  {TEXT("At {clock} a dozen small lights rose together off the land out past {place}, {way}, slowly, keeping together, and went out all at once high up."),
   TEXT("And the ranch out past {place} says the cattle went through two fences before the lights went up. Before! Something told them first."),
   TEXT("Earl, my cows are in my neighbor's yard and his are in mine. Something went up out past {place}, a whole string of lights going up slow, and every animal on the place ran from it."),TEXT("old"),
   TEXT("That's the third one about lights going up. I'm just the radio, folks. I don't know either."),
   TEXT("Breaker one-nine. Anybody see the lights go up out by {place} last night? A string of them, slow. My dog won't come out from under the trailer."),
   TEXT("A trucker says he saw a string of lights go up slow out by {place} last night."),
   TEXT("STONES TURNED OVER"),
   TEXT("In a ring about ten yards across every stone has been turned over, damp side up, as if each one were lifted and put back the wrong way. The middle is swept bare. Cattle tracks run out of the ring in every direction, flat out, the way animals go when they run."),
   TEXT(" One line of tracks runs straight and does not scatter: toward {place}. It is on your map."),
   TEXT("Out at {place} a ring of ground where every stone was turned over, damp side up, and the middle swept bare. Cattle tracks running out of it every way.")},
 };
 static_assert(UE_ARRAY_COUNT(Words)==3,"one set of words for each shape");
 // The same words on every line of Dale's morning, whatever the shape. PT-BIGNIGHT-20261109 (Tom): Dale says "Herrgott", awake or
 // slept through; it is his (DECISIONS: an angry German) and no filter takes it out (S47Hap::Clean, the self test below).
 const TCHAR* const DaleFirst=TEXT("Herrgott. Every dish on remote is looking at {az} this morning, {el} degrees up, like dogs at a door. Not on my log. Not on yours? Good. Then nobody did it.");
 const TCHAR* const DaleSlept=TEXT("Herrgott. You slept through it? Good for you. Every dish on remote is looking at {az} this morning, {el} degrees up, and the yard lamps are full of dead moths. Not on my log.");
 const TCHAR* const DaleLast=TEXT("Leave the array where it is until I have read the encoders myself. And if you go out there, you go by daylight, and you take the walkie. Out.");
 // CRIT6-20261109: his hail as he calls the station (S47FieldRadio's own): never by name. Reyes is the night operator who went missing.
 const TCHAR* const HailFirst=TEXT("SARO, Dale. Pick up.");
 const TCHAR* const HailAgain=TEXT("SARO! The walkie. Now.");
 const TCHAR* const HailGiveUp=TEXT("Fine. I leave it on the slip by the phone.");
 const TCHAR* const Slip=TEXT("A slip by the phone, in a hard square hand: \"Array on remote all at {az} this morning, {el} up. Not me. Not you? Leave it so. If you go out to {place}, go by day. D.\"");
 // BIGNIGHT-SEEN-20261109 (Tom, d37: «mange lysende disker stablet over hverandre», and he nearly missed it): its height waits for
 // the player's eyes. From the moment the power starts to go, a glow stands over the place's horizon, seen from anywhere; the shape
 // itself comes when the player has looked that way, with a clear line, for a few seconds, or at the latest HoldMost later.
 constexpr double HoldAt=Climax-.6,GazeNeed=2.5,HoldMost=40,GazeDeg=24;
 struct FHold{double Held=0,Gaze=0,Since=1e9;bool bReleased=false;};
 // RawAge: the event's own age; the age the night is at comes back (held at HoldAt while it waits).
 double StepHold(FHold& H,double RawAge,double Dt,bool bLooking)
 {
  if(bLooking){H.Gaze+=Dt;H.Since=0;}else{H.Gaze=FMath::Max(0.,H.Gaze-Dt*.35);H.Since+=Dt;}
  double Age=RawAge-H.Held;
  if(!H.bReleased&&Age>HoldAt)
  {
   if((H.Gaze>=GazeNeed&&H.Since<1.5)||H.Held>=HoldMost)H.bReleased=true;
   else{H.Held+=Age-HoldAt;Age=HoldAt;}
  }
  return Age;
 }
 // Its words while it goes on and just after (Dale on the walkie, a stranger on the CB, a caller on 1420), one at a time. {azwords}:
 // the array's bearing digit by digit; {place}: the place as spoken; {way}: which way it is from SARO; {miles}: how far; {from}: where
 // the stranger is. Concrete about where, never about what. Dale's are text only until they are recorded (templates in the manifest).
 const TCHAR* const DaleSee=TEXT("Are you seeing this? Bearing {azwords} from the station, low on the horizon, out past {place}. Every dish on remote just swung round to it by itself. Look that way.");
 const TCHAR* const DaleNudge=TEXT("Get outside and look {way} of the station, over {place}. The sky there is lit like a ballpark. Go and look, before it stops.");
 const TCHAR* const DaleArray=TEXT("Herrgott. The printer ran by itself: all channels over range, nine seconds of it, every one on {azwords}. And the array is still looking there. I did not tell it to.");
 const TCHAR* const DaleGo=TEXT("Out at {place}, {miles} from the station. Put it on your map. Not tonight: by daylight, with the walkie, and you look at the ground before you walk on it.");
 const TCHAR* const DaleWard=TEXT("And write it in the night log while you still have it: the hour, the bearing, what you saw with your own eyes. Ward wants a case carried through, with times in it. Not stories.");
 // DALE-ROUNDS-20261110: Dale's lines by round (BigRound 0, 1, 2): round 0 is the lines above, as they were; rounds 1 and 2 keep the same bearing,
 // place, distance and instruction in other words (he knows it has happened before; then he is worn and looks after the operator). A new text has
 // no recorded take (the bank is found by the whole text), so it plays as text only until it is recorded.
 enum EDale{DSee,DNudge,DArray,DGo,DWard,DFirst,DSlept,DLast,DSlip,DCount};
 const TCHAR* const DaleAlt[3][DCount]={
  {TEXT("Again. Bearing {azwords} from the station, low on the horizon, out past {place}. The dishes went round to it by themselves, same as before. Look that way."),
   TEXT("Look {way} of the station, over {place}. Same sky as last time. Go and look, before it stops."),
   TEXT("Herrgott. The printer ran by itself again: all channels over range, nine seconds, every one on {azwords}. The array is looking there. I did not tell it to. I did not tell it last time either."),
   TEXT("Out at {place}, {miles} from the station. Put it on your map. Daylight only, the walkie on you, and you look at the ground before you walk on it. You know the rule now."),
   TEXT("Write it in the night log now: the hour, the bearing, what you saw. Ward will want the times for the case. Do it while you still have it."),
   TEXT("Herrgott. Again. Every dish on remote is looking at {az} this morning, {el} degrees up. Same as last time. Not on my log. Not on yours?"),
   TEXT("Herrgott. You slept through this one. Every dish on remote is looking at {az} this morning, {el} degrees up, and the yard lamps are full of dead moths again. Not on my log."),
   TEXT("Leave the array where it is until I have read the encoders. Daylight, and you take the walkie. You know the drill. Out."),
   TEXT("A slip by the phone, in a hard square hand: \"Array on remote all at {az} this morning, {el} up. Again. Not me. Not you? Leave it so. If you go out to {place}, go by day. D.\"")},
  {TEXT("Bearing {azwords} from the station, out past {place}, low on the horizon. The dishes are on it already. Again, then. Look that way, and stay close to the door."),
   TEXT("Look {way} of the station, over {place}. I would not ask if I did not have to. Go on, and come straight back in."),
   TEXT("Herrgott. The printer again: all channels over range, nine seconds, every one on {azwords}. I have stopped asking why. The array is still looking there."),
   TEXT("{place}, {miles} from the station. Put it on your map. Not tonight. Daylight, the walkie on you, and look at the ground first. I would rather you did not go at all, but I know better."),
   TEXT("Write it in the night log: the hour, the bearing, what you saw. Ward wants the times. Do it now, and then sit down. You sound like you need it."),
   TEXT("Herrgott. Again. Every dish on remote is looking at {az} this morning, {el} degrees up. I am tired of saying it. Not on my log. Are you all right?"),
   TEXT("Herrgott. You slept through it. Good. Sleep when you can. Every dish on remote is looking at {az} this morning, {el} degrees up. Not on my log."),
   TEXT("Leave the array where it is until I have read the encoders. If you go out there, go by daylight and take the walkie. And call me if anything is wrong. Any hour. Out."),
   TEXT("A slip by the phone, in a hard square hand: \"Array on remote all at {az} this morning, {el} up. Again. Not me. If you go out to {place}, go by day, take the walkie, and come back. D.\"")},
  // LOOP-R11A-20261117 (the month's critic: the last round said round three's words again): round 3, the fourth and last, in his own
  // voice once more: past worn, keeping his own record, and wanting it written down properly; no count said (a round put by without
  // its night is a round that never came). Text only until it is recorded.
  {TEXT("Bearing {azwords} from the station, past {place}, low on the horizon. The dishes did not wait, Mensch. Look that way."),
   TEXT("Look {way} of the station, over {place}. Do not make me say it twice tonight. Look, and then you come back inside."),
   TEXT("Herrgott. Printer: all channels over range, nine seconds, all on {azwords}. Strips are on my bench. The array looks there."),
   TEXT("{place}, {miles} from the station. Put it on your map. Daylight, walkie, ground first. Bring me facts, not a story."),
   TEXT("Write it in the night log now: the hour, the bearing, what you saw. All of it, before Ward reads it somewhere else first. Verstanden?"),
   TEXT("Every dish on remote looks at {az}, {el} degrees up. Another morning. Not on my log. I keep my own."),
   TEXT("Herrgott. Every dish on remote looks at {az}, {el} up, lamps full of moths. Not on my log. You slept."),
   TEXT("Leave the array alone until I have read the encoders. Daylight, the walkie. Tell me first. Write it down. Out."),
   TEXT("A slip by the phone, in a hard square hand: \"Array on remote all at {az} this morning, {el} up. Again. Not me. If you go out to {place}, go by day, take the walkie, write it all down. D.\"")}};
 const TCHAR* const Dale0[DCount]={DaleSee,DaleNudge,DaleArray,DaleGo,DaleWard,DaleFirst,DaleSlept,DaleLast,Slip};
 const TCHAR* DaleFor(int32 Round,int32 K){return Round<=0?Dale0[K]:DaleAlt[FMath::Min(Round,int32(UE_ARRAY_COUNT(DaleAlt)))-1][K];}
 static_assert(UE_ARRAY_COUNT(DaleAlt)==FS47Happenings::BigRounds-1,"his own words for every round after the first");
 // On the CB from somebody else out on the road, as the shape stands: first line, second line, for each shape.
 const TCHAR* const CbLive[3][2]={
  {TEXT("Breaker one-nine, anybody else seeing this? There's a light standing straight up out past {place}. I'm {from} and I can read my map by it."),TEXT("It's just standing there, like a post. And my radio's singing one note at me.")},
  {TEXT("Breaker one-nine! Something just came down out past {place}. I'm {from} and the whole sky went white."),TEXT("Did anybody hear that? Did anybody else hear that?")},
  {TEXT("Breaker one-nine, anybody seeing this? Lights going up out past {place}, slow, a whole string of them. I'm {from}."),TEXT("They're still going up. Lord. They're still going up.")}};
 const TCHAR* const CbFrom[2]={TEXT("parked at the pumps in Caliche"),TEXT("pulled over on the highway up by the motel")};
 // On 1420 while it is up, in the program's own turn (Earl's Night Line is on the air from midnight to four).
 const TCHAR* const RadioLive[3]={
  TEXT("Earl, are you seeing this? I'm at my kitchen window and the whole sky out past {place} is lit up. It's standing there like a searchlight."),
  TEXT("Earl, something just came down out past {place}. The windows shook. Are you seeing this?"),
  TEXT("Earl, there are lights going up out past {place}, right now, while I'm talking to you. Slow. All together.")};
 // MSG-ONE-20261109's danger lane (US47UI::Alert, before any caption): the boom as it starts, and the glow, which way from the player.
 const TCHAR* const AlertBoom=TEXT("A low boom rolls in over the land. Every light you have flickers.");
 const TCHAR* const AlertGlow=TEXT("The sky {way} of you is lit, low, out past {place}.");
 const TCHAR* const RadioHost=TEXT("I see it from the studio window too, ma'am. Everybody stay inside and keep your lights on. I'm not going anywhere.");
 // The bearing as it is said on the air: 175 is "one-seven-five".
 FString AzWords(double Az)
 {
  static const TCHAR* const D[]={TEXT("zero"),TEXT("one"),TEXT("two"),TEXT("three"),TEXT("four"),TEXT("five"),TEXT("six"),TEXT("seven"),TEXT("eight"),TEXT("nine")};
  const FString N=FString::Printf(TEXT("%03.0f"),Az);FString Out;
  for(const TCHAR C:N)if(FChar::IsDigit(C)){if(!Out.IsEmpty())Out+=TEXT("-");Out+=D[C-'0'];}
  return Out;
 }
 // How far, as a man in 1986 New Mexico says it.
 FString Miles(double Metres)
 {
  const double Mi=Metres/1609.34;
  if(Mi<.75)return TEXT("under a mile");
  if(Mi<1.25)return TEXT("about a mile");
  if(Mi<1.75)return TEXT("a mile and a half");
  static const TCHAR* const N[]={TEXT("two"),TEXT("three"),TEXT("four"),TEXT("five"),TEXT("six")};
  const int32 K=FMath::RoundToInt(Mi);
  return K<=6?FString::Printf(TEXT("about %s miles"),N[FMath::Clamp(K,2,6)-2]):FString(TEXT("a good way"));
 }
 FString Fill(const TCHAR* Text,const FString& Place,double Az,const FString& Way=FString(),const FString& Far=FString(),const FString& From=FString())
 {
  return FString(Text).Replace(TEXT("{azwords}"),*AzWords(Az)).Replace(TEXT("{place}"),*Place).Replace(TEXT("{way}"),*Way).Replace(TEXT("{miles}"),*Far).Replace(TEXT("{from}"),*From);
 }
 // CHAIN-4-20261109: where a later round stands, from the event places as the happenings draw them (PickFor): the same open land as
 // the first (BigSite), 900 m to 3600 m from SARO (anywhere when nothing is), by the seed, the night and the round; never one of Before.
 // LOOP-R11A-20261117 (the month's critic: the threads never meet): the last round, once April's bearing is plotted on TRACKING
 // (FS47SaroKnows BearingDay), stands at the place it points to (FS47SaroKnows::BearingPlace, the mine) unless a round stood there
 // already; otherwise as drawn. Never said why: the lights are simply out there, on the line in the file.
 FString RoundPlace(int32 Round,bool bBearing,const TArray<FString>& Before,const FString& Drawn)
 {
  const FString Bearing=FS47SaroKnows::BearingPlace;
  return Round>=FS47Happenings::BigRounds-1&&bBearing&&!Before.Contains(Bearing)?Bearing:Drawn;
 }
 FString PlaceFor(const FS47EventPlaces& E,int32 Seed,int32 Night,int32 Round,const FVector2D& Saro,const TArray<FString>& Before)
 {
  using T=ES47PlaceTrait;
  FS47PlaceNeed N;N.Kind=TEXT("big_night");N.Any=T::Open|T::Wash|T::Far;N.Not=T::Town|T::Saro|T::Indoors|T::Array|T::People|T::Road;N.MinM=900;N.MaxM=3600;N.FarShare=.4f;N.Skip=Before;
  FS47PlacePick P=E.PickFor(N,Seed,Night,Saro,FVector2D::ZeroVector,SaltPlace^uint32(Round));
  if(!P.IsSet()){N.MinM=N.MaxM=0;P=E.PickFor(N,Seed,Night,Saro,FVector2D::ZeroVector,SaltPlace^uint32(Round));}
  return P.Id;
 }
}

// ---------------------------------------------------------------- what is drawn (BIGNIGHT-SEEN-20261109)
// Not meshes: soft additive glows (M_WebGlow, the export's own glow sprite), many overlapping so that nothing has an edge: a shaft is
// a row of long soft ellipses along its axis turned to the eye about that axis, a glow over the horizon and one up in the sky are
// big faint ones turned to the eye, and real lights light the ground under it. Laid out here, pure (three's metres from its foot,
// y up), so that the self test can count the parts and measure their shapes.
namespace S47BigFixed
{
 TAutoConsoleVariable<int32> CvFixed(TEXT("s47.story.BigNightFixed"),1,TEXT("TOM-1127-23 (Tom 27 Nov): 1 the big night's rounds 1 to 3 on nights 13, 16 and 25 (the 30-night story), the shape, hour and place from the seed as before; an older save that is already past a round's night keeps that round's old window. 0 = the old windows (nights 11 to 14, 16 to 19, 23 to 26)."));
}
bool FS47Happenings::BigFixedOn(){return S47BigFixed::CvFixed.GetValueOnAnyThread()!=0;}
// TOM-1127-23 (review): the fixed round's night overrides calm, so the round is never held to 04:30 or lost for a calm night.
bool FS47NightRhythm::BigFixedNotCalm(int32 Night)
{
 if(!FS47Happenings::BigFixedOn())return false;
 for(int32 R=1;R<FS47Happenings::BigRounds;++R)if(Night==FS47Happenings::BigFixedNight(R))return true;
 return false;
}
namespace S47BigLook
{
 TAutoConsoleVariable<float> CvGlow(TEXT("s47.bignight.Glow"),1.f,TEXT("The big night's glow: brightness of every soft part, times this. 0 hides them (the lights stay)."));
 TAutoConsoleVariable<float> CvLamp(TEXT("s47.bignight.Lamp"),1.f,TEXT("The big night's glow: strength of the lights on the ground under it, times this."));
 enum ERole:uint8{Horizon=1,Sky,Shaft,Foot,Point,Trail,Head,Flash,Contour}; // Contour: BIGNIGHT-CONTOUR-20261204, the formation over the outline
 struct FSprite{FVector At=FVector::ZeroVector,Axis=FVector::ZeroVector;double W=1,H=1,Bright=0;FLinearColor Colour=FLinearColor::White;int32 Id=0;uint8 Role=0;};
 struct FLamps{double FootK=0,UpK=0;FVector UpAt=FVector::ZeroVector;};
 constexpr int32 MostSprites=40,RisePoints=9;
 // Each segment 2*Hh long, centres Step*Hh apart: three or more over every point of the shaft, so there is no gap and no band.
 constexpr double Step=.6;
 // From Bottom to Top along up, N segments W wide; brighter low (Low) or high (High), each with its own flicker number.
 void AddShaft(TArray<FSprite>& Out,int32 N,double Bottom,double Top,double W,double Bright,double Low,double High,const FLinearColor& C,int32 Id0)
 {
  const double Len=Top-Bottom;
  if(Len<1||Bright<=1e-4||N<1)return;
  const double Hh=Len/(Step*(N-1)+1.5);
  for(int32 I=0;I<N;++I)
  {
   const double Y=Bottom+.75*Hh+I*Step*Hh;
   const double U=N>1?I/double(N-1):.5;
   FSprite S;S.Role=Shaft;S.At=FVector(0,Y,0);S.Axis=FVector(0,1,0);S.W=W;S.H=2*Hh;S.Bright=Bright*FMath::Lerp(Low,High,U);S.Colour=C;S.Id=Id0+I;
   Out.Add(S);
  }
 }
 FSprite Face(uint8 Role,const FVector& At,double W,double H,double Bright,const FLinearColor& C,int32 Id)
 {
  FSprite S;S.Role=Role;S.At=At;S.W=W;S.H=H;S.Bright=Bright;S.Colour=C;S.Id=Id;return S;
 }
 // Var: the shape. T: 0 to 1 over its nine seconds (below 0 before, over 1 after). Pre: 0 to 1, the glow over the horizon before
 // it. Time: seconds, for what moves. Away: level, from the eye toward the place (the fall comes in from behind it).
 void Layout(int32 Var,double T,double Pre,double Time,const FVector& Away,TArray<FSprite>& Out,FLamps& L)
 {
  using S47Big::Smooth;
  Out.Reset();L=FLamps();
  const bool bOn=T>=0&&T<1;
  const double After=T>=1?FMath::Exp(-(T-1)*3.):0.;
  const double Breathe=.86+.14*FMath::Sin(Time*1.3);
  const FLinearColor Pale(.80f,.87f,1.f),White(1.f,1.f,1.f),Warm(1.f,.93f,.80f),Green(.82f,1.f,.90f);
  const FLinearColor Tint=Var==2?FMath::Lerp(Warm,Green,float(.5+.5*FMath::Sin(Time*.45))):FMath::Lerp(Pale,White,float(.5+.5*FMath::Sin(Time*.6)));
  double Up=0;
  if(Var==0)
  {
   // A shaft stands up off the land in a second, holds, and goes back down into it: its top comes down.
   const double Top=900.*Smooth(0,.14,T)*(1-Smooth(.84,1,T));
   if(bOn&&Top>2)
   {
    AddShaft(Out,10,0,Top,7,1.5,1.,.55,White,100);
    AddShaft(Out,8,0,Top,24,.45,1.,.45,Tint,120);
    AddShaft(Out,6,0,Top*1.04,78,.11,1.,.35,Pale,140);
    Out.Add(Face(Foot,FVector(0,9,0),120,32,1.1,White,160));
   }
   Up=bOn?1:0;
   L.FootK=.12*Pre+Up;L.UpAt=FVector(0,FMath::Max(10.,Top*.45),0);L.UpK=.5*Up;
  }
  else if(Var==1)
  {
   // From high and behind the place, at a slant, faster as it comes, a long soft tail behind it; then the ground lit where it goes out.
   const double D=FMath::Clamp(T/.42,0.,1.);
   const FVector From=Away*1500.+FVector(0,1150,0),Ground(0,6,0);
   const FVector HeadAt=Ground+(From-Ground)*(1-D*D);
   const FVector Back=(From-Ground).GetSafeNormal();
   const bool bAir=bOn&&D<1;
   if(bAir)
   {
    Out.Add(Face(S47BigLook::Head,HeadAt,30,30,2.2,White,200));
    Out.Add(Face(S47BigLook::Head,HeadAt,130,130,.22,Tint,201));
    const double Tail=70+260*D;
    for(int32 I=0;I<4;++I)
    {
     FSprite S;S.Role=S47BigLook::Trail;S.Axis=Back;S.At=HeadAt+Back*(Tail*(.45+I*.55));S.W=16-3*I;S.H=Tail*1.3;S.Bright=.7*FMath::Pow(.6,I);S.Colour=I==0?White:Tint;S.Id=210+I;
     Out.Add(S);
    }
   }
   const double Since=T>=.42?(T-.42)*(S47Big::ClimaxEnd-S47Big::Climax):-1;
   const double Flash=Since>=0?FMath::Exp(-Since*.55):0.;
   if(Flash>.01)
   {
    Out.Add(Face(S47BigLook::Flash,FVector(0,22,0),280,95,2.*Flash,White,220));
    Out.Add(Face(Foot,FVector(0,6,0),140,26,1.2*Flash,Tint,221));
   }
   Up=FMath::Max(bAir?.6:0.,Flash);
   L.FootK=.12*Pre+1.3*Flash;L.UpAt=bAir?HeadAt:FVector(0,30,0);L.UpK=bAir?1.:0.;
  }
  else
  {
   // A string of small lights, a loose handful, rising slowly together out of a glow on the ground, with a soft column of light left
   // standing under them; and out all at once, high up. No two of them one over another: each its own place across.
   const double Rise=Smooth(0,.92,T);
   const bool bLit=T>=0&&T<.92;
   const double Yc=8+780.*Rise;
   if(bLit)
   {
    for(int32 I=0;I<RisePoints;++I)
    {
     const double A=I*2.39996+.4,R=6+(I%3)*7+(I%2)*3.5;
     const double Dy=double((I*37)%9-4)*6.+FMath::Sin(Time*.6+I*1.7)*2.;
     const FVector P(FMath::Cos(A)*R+FMath::Sin(Time*.31+I)*.8,Yc+Dy,FMath::Sin(A)*R+FMath::Cos(Time*.27+I)*.8);
     const double Size=6.+(I%4)*1.5;
     Out.Add(Face(Point,P,Size,Size,1.2,I%3?Warm:White,300+I));
    }
    // The column under them, brighter near them; and the ground they came off, glowing until they are well up.
    AddShaft(Out,8,0,FMath::Max(12.,Yc-10),30,.26,.45,1.,Tint,320);
    AddShaft(Out,6,0,FMath::Max(12.,Yc-10),9,.5,.35,1.,White,330);
    Out.Add(Face(Foot,FVector(0,7,0),100,26,.25+.85*(1-Rise),Warm,340));
   }
   Up=bLit?1:0;
   L.FootK=.12*Pre+(bLit?.35+.65*(1-Rise):0.);L.UpAt=FVector(0,Yc,0);L.UpK=bLit?1.:0.;
  }
  // Over the place's horizon, seen from anywhere: before it (Pre), brighter while it stands, fading after. And up on the sky.
  const double Glow=Pre*Breathe+Up+After;
  if(Glow>.005)
  {
   Out.Add(Face(Horizon,FVector(0,150,0),1500,560,.055*Pre*Breathe+.17*Up+.17*After,Tint,10));
   Out.Add(Face(Sky,FVector(0,760,0),2600,1400,.03*Pre*Breathe+.075*Up+.075*After,Pale,11));
  }
 }
 // Where on the land it stands: the horizon's glow is over the foot, so its bearing from SARO is the place's.
 FVector HorizonOffset(int32 Var){TArray<FSprite> S;FLamps L;Layout(Var,.5,1,0,FVector(0,0,-1),S,L);for(const FSprite& P:S)if(P.Role==Horizon)return P.At;return FVector(1e9);}
}

// BIGNIGHT-CONTOUR-20261204 (RANKING N-08; KRITIKK 3 and threshold 2.3: no awe in weeks one and two, the big night "far"). On the big
// night's rounds 1 and 2 (nights 13 and 16, s47.story.BigNightFixed: neither the nights nor the hours are touched), once its height would
// come (HoldAt), the formation first lays itself low along a known outline in front of the player: Lights small lights in a line along
// the skyline, MinM to MaxM off where the player stands, within ConeDeg of the view (the mesa south-west of the Alderete place,
// S47FarmAnchors::MesaCached, or the land out past the night's own place, the one nearest the middle of the view; else straight ahead
// AheadM off), each light UpM over the outline as the eye sees it (the land's height along the line from the eye, and past it, then a
// trace for what the land's sum does not know: the mesa faces). It comes up slowly in view (the far light's rule, S47AnchorActs
// FarLightS: InS), glides a little along the line, a pulse running down it, and holds there until the player has looked at it SeenS
// (S47Gaze: within 15 degrees with a clear line, counted as the watcher counts) or WaitS have gone; then it withdraws: gathers, rises
// and goes toward the night's place over OutS, fading, and the night's own shape comes there as before. One gaze line
// ("bignight:contour") and one log line ("S47: big night: formation over mesa 1.4 km, gaze seen 6.0s"). At the wheel, or with no ground
// in the area shown: as before. s47.bignight.Contour 1: rounds 1 and 2; 2: every round (F10's pictures); 0: exactly as before.
namespace S47BigContour
{
 TAutoConsoleVariable<int32> CvContour(TEXT("s47.bignight.Contour"),1,TEXT("BIGNIGHT-CONTOUR-20261204 (RANKING N-08): 1 on the big night's rounds 1 and 2 (nights 13 and 16) the formation first lies low along a known outline (the mesa, the land out past the night's place, else straight ahead) 1 to 2 km off in front of the player, comes up slowly, and holds until looked at 5 s (S47Gaze) or 40 s pass; then it withdraws toward the place and the shape comes there as before. 2: every round (F10 pictures). 0: exactly as before."));
 TAutoConsoleVariable<int32> CvFirst(TEXT("s47.bignight.ContourFirst"),1,TEXT("BIGNIGHT-CONTOUR-FIRST-20261205 (RANKING N-23): 1 the week-one big night (round 0, night 2 or 3, 02:06 to 03:36) also gets the formation over the outline (s47.bignight.Contour must be 1 or more); it stays 1 to 2 km off, never near contact. 0: round 0 as before (rounds 1 and 2 unchanged)."));
 constexpr double MinM=1000,MaxM=2000,AheadM=1500,ConeDeg=60,UpM=22,SeenS=5,WaitS=40,InS=3,OutS=6;
 constexpr double SpacingM=24,DriftM=12,CoreM=11,HaloM=38,RiseM=150,SlackM=25,NearBlockM=300,RaiseStepM=10,PastM=400;
 constexpr int32 Lights=7,Samples=48,RaiseSteps=25;
 constexpr double GazeBright=.3; // the gaze is counted only once the middle light is this bright
 enum class EPhase:uint8{None,Hold,Out,Done};
 struct FAct{EPhase Phase=EPhase::None;double Held=0,Out=0,Seen=0;};
 struct FCand{FVector At=FVector::ZeroVector;FString Id,Name;};
 bool On(){return CvContour.GetValueOnAnyThread()>0;}
 // This round has it: 1 rounds 1 and 2 (nights 13 and 16 with the fixed nights); 2 every round; 0 none.
 // BIGNIGHT-CONTOUR-FIRST-20261205: First (s47.bignight.ContourFirst) adds round 0, the week-one big night, with Contour 1.
 bool Applies(int32 Cv,int32 Round,int32 First=0){return Cv>=2||(Cv==1&&(Round==1||Round==2||(Round==0&&First>0)));}
 bool Up(const FAct& A){return A.Phase==EPhase::Hold||A.Phase==EPhase::Out;}
 FVector Flat(const FVector& V){return FVector(V.X,0,V.Z);}
 // On the line from the feet toward At, MinM to MaxM off (flat); At's own height kept.
 FVector Keep(const FVector& Feet,const FVector& At)
 {
  const FVector D=Flat(At-Feet);const double L=D.Size();
  if(L<1)return FVector(Feet.X,At.Y,Feet.Z-MinM);
  const double K=FMath::Clamp(L,MinM,MaxM);
  return FVector(Feet.X+D.X/L*K,At.Y,Feet.Z+D.Z/L*K);
 }
 // Degrees between the flat view and the flat line from the feet to At (180 when either has no length).
 double OffView(const FVector& Feet,const FVector& Fwd,const FVector& At)
 {
  const FVector F=Flat(Fwd).GetSafeNormal(),D=Flat(At-Feet).GetSafeNormal();
  if(F.IsNearlyZero()||D.IsNearlyZero())return 180;
  return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(F,D),-1.,1.)));
 }
 // The candidate within ConeDeg of the flat view nearest its middle (the first of equals); INDEX_NONE: none.
 int32 Pick(const FVector& Feet,const FVector& Fwd,TArrayView<const FCand> C)
 {
  int32 Best=INDEX_NONE;double BestOff=ConeDeg+1e-6;
  for(int32 I=0;I<C.Num();++I){const double O=OffView(Feet,Fwd,C[I].At);if(O<BestOff){Best=I;BestOff=O;}}
  return Best;
 }
 // BIGNIGHT-CONTOUR-FIRST-20261205: the preferred candidate (the night's place, whose bearing Dale gives) when it lies within the cone, else the old pick.
 int32 PickPrefer(const FVector& Feet,const FVector& Fwd,TArrayView<const FCand> C,int32 Prefer)
 {
  if(C.IsValidIndex(Prefer)&&OffView(Feet,Fwd,C[Prefer].At)<=ConeDeg)return Prefer;
  return Pick(Feet,Fwd,C);
 }
 FVector Ahead(const FVector& Feet,const FVector& Fwd){FVector F=Flat(Fwd).GetSafeNormal();if(F.IsNearlyZero())F=FVector(0,0,-1);return Feet+F*AheadM;}
 // Over the outline as the eye sees it: the steepest line from the eye over the land (Ground: distance along the line, height there;
 // nearer and farther than the light both), carried to Dist, and UpM more. No land: the eye's height and UpM.
 double SkyY(double EyeY,double Dist,TArrayView<const FVector2D> Ground)
 {
  double Slope=-1e9;
  for(const FVector2D& G:Ground)if(G.X>=1)Slope=FMath::Max(Slope,(G.Y-EyeY)/G.X);
  return (Slope>-1e8?EyeY+Slope*Dist:EyeY)+UpM;
 }
 // The act's clock: holding, it counts Held and takes the gaze's seconds; seen SeenS (and held as long) or WaitS gone: out; out OutS: done.
 void Step(FAct& A,double Dt,double SeenSecs)
 {
  if(A.Phase==EPhase::Hold){A.Held+=Dt;A.Seen=SeenSecs;if((A.Seen>=SeenS&&A.Held>=SeenS)||A.Held>=WaitS)A.Phase=EPhase::Out;}
  else if(A.Phase==EPhase::Out){A.Out+=Dt;if(A.Out>=OutS)A.Phase=EPhase::Done;}
 }
 // Light I of Base (each one's own place over the outline) at Time: where, and how bright (0 to 1). Along: flat, along the line; To:
 // where it withdraws to. Holding: up slowly over InS, gliding along, a pulse down the line. Out: gathers to the middle, rises, goes
 // toward To, fading. Done or none: 0.
 void Light(const FAct& A,int32 I,TArrayView<const FVector> Base,const FVector& Along,const FVector& To,double Time,FVector& Out,double& Bright)
 {
  Out=Base.IsValidIndex(I)?Base[I]:FVector::ZeroVector;Bright=0;
  if(!Up(A)||!Base.IsValidIndex(I))return;
  const FVector Mid=Base[Base.Num()/2];
  const double Drift=FMath::Sin(Time*.21)*DriftM;
  Out+=Along*Drift+FVector(0,FMath::Sin(Time*.9+I*1.3)*1.5,0);
  Bright=S47Big::Smooth(0,InS,A.Held)*(.72+.28*FMath::Max(0.,FMath::Sin(Time*2.2-I*.9)));
  if(A.Phase==EPhase::Out)
  {
   const double U=S47Big::Smooth(0,OutS,A.Out);
   Out=FMath::Lerp(Out,Mid+Along*Drift,.75*U)+(To-Mid)*(U*U)+FVector(0,RiseM*U,0);
   Bright*=1-U;
  }
 }
 // Its soft parts, appended to Out (their places from Ground, as the shape's own): a small bright core and a wide soft glow a light.
 void Sprites(const FAct& A,TArrayView<const FVector> Base,const FVector& Along,const FVector& To,double Time,const FVector& Ground,TArray<S47BigLook::FSprite>& Out)
 {
  const FLinearColor White(1.f,1.f,1.f),Warm(1.f,.93f,.80f),Pale(.80f,.87f,1.f);
  for(int32 I=0;I<Base.Num();++I)
  {
   FVector P;double B=0;Light(A,I,Base,Along,To,Time,P,B);
   if(B<=1e-3)continue;
   Out.Add(S47BigLook::Face(S47BigLook::Contour,P-Ground,CoreM,CoreM,1.6*B,I%3?Warm:White,400+I));
   Out.Add(S47BigLook::Face(S47BigLook::Contour,P-Ground,HaloM,HaloM*.7,.16*B,Pale,420+I));
  }
 }
 // A core (not a halo): the parts the Niagara lift puts its glow on.
 bool Core(const S47BigLook::FSprite& S){return S.Role==S47BigLook::Contour&&S.W<=CoreM+.5;}
}
namespace BC=S47BigContour;

// The big night's own state while it is on and just after, not saved: the wait for the eyes, the words to come, what is drawn.
struct FS47Happenings::FBigNow
{
 S47Big::FHold Hold;double LastAge=0;
 bool bSee=false,bNudge=false,bCb=false,bRadio=false,bAfter=false,bUp=false;
 struct FSay{int32 Kind=0;TArray<FString> Lines;FString Voice;double At=0,Until=0;};
 TArray<FSay> Says;double FreeAt=0;
 TWeakObjectPtr<AS47Web> Web;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Planes;TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Mids;
 TWeakObjectPtr<UPointLightComponent> FootLight,UpLight;
 // FX-LIFT-SKY-20261125 (s47.fx.BigNightLift): NS_S47_Glow on its head, points, foot and flash, a hazed lamp at its foot when near,
 // and NS_S47_Smoke for the dust at its foot (made once, per web)
 TSharedPtr<FS47FxGlowPool> Lift;
 // UFO-BODIES-20261203 (s47.craft.Bodies): the dark body at its head (the fall) or over the rising lights; made the first time it is drawn
 TSharedPtr<FS47CraftBody> Body;
 TWeakObjectPtr<UNiagaraComponent> LiftDust;
 bool bLiftDustTried=false;
 bool bShown=false;
 TArray<uint8> Roles; // LOOP-WEEK1-20261120: each plane's part as last drawn (S47BigLook::ERole), 0 when hidden; for the camera
 // T16-14 (s47.look.OutsideShafts): its light at SARO's windows, seen from inside: the massive light far out that way (DrawBig).
 // ShaftFind: the game time (M->T) before which no new way in is looked for.
 TSharedPtr<FS47OutsideLight> Shafts;
 FVector ShaftFrom=FVector::ZeroVector,ShaftFoundAt=FVector::ZeroVector;
 bool bShaftWay=false,bShaftIn=false;
 double ShaftFind=0,ShaftInAt=-1; // ShaftInAt: when bShaftIn (S47SaroSave::InStation) was last asked, twice a second at most
 // BIGNIGHT-CONTOUR-20261204 (s47.bignight.Contour): the formation over the outline, its gaze, where its lights stand (the scene of
 // ContourArea), the line along, its candidate's id and name and how far off it was put
 S47BigContour::FAct Contour;
 S47Gaze::FWatcher ContourGaze;
 S47Gaze::FSampled ContourSight; // GAZE-RATE-20261205 (s47.perf.GazeRate): its sight drawn 10 times a second, held between
 TArray<FVector> ContourAt;
 FVector ContourAlong=FVector(1,0,0);
 FString ContourId,ContourName,ContourArea;
 double ContourKm=0;
 bool bContourTried=false;
 // Puts it over the outline in front of the player (false: no ground or no player; the night goes on as before)
 bool ContourBegin(FS47Happenings& H,const FVector& Ground);
 void ContourEnd(const TCHAR* Why);
};

// BIGNIGHT-CONTOUR-20261204: over the outline in front of the player (S47BigContour above). The mesa's Stage and the night's own place
// are read only (S47FarmAnchors::MesaCached, WorldOf); each light's height from the land along the line from the eye (S47RoadTerrain's
// sum through WorldOf), then raised by a trace (S47Gaze::ClearToWhy) while something past NearBlockM from the eye hides the middle one.
bool FS47Happenings::FBigNow::ContourBegin(FS47Happenings& H,const FVector& Ground)
{
 US47Main* Mn=H.M;
 if(!Mn||!Mn->Night||!Mn->Web||!Mn->Player)return false;
 const double T0=FPlatformTime::Seconds(); // N-47 (s47.perf.ActStart): the cost of this start, logged with -S47TimeLog
 const FS47Cam Cam=Mn->Night->GlimpseIn(true).Cam;
 const FVector Feet(Mn->Player->Pos.X,Mn->Player->FloorY,Mn->Player->Pos.Z);
 TArray<BC::FCand> C;
 const S47FarmAnchors::FAnchor& Mesa=S47FarmAnchors::MesaCached();
 FVector MesaAt;
 if(Mesa.bStage&&H.WorldOf(Mesa.StageX,Mesa.StageZ,MesaAt))C.Add({MesaAt,TEXT("mesa"),TEXT("the mesa")});
 C.Add({Ground,TEXT("place"),H.BigSpoken()});
 // Round 0 (the first big night): Dale gives the place's bearing, so the lights go there when it is in view (else the old pick).
 const int32 I=H.BigRound==0?BC::PickPrefer(Feet,Cam.Forward,C,C.Num()-1):BC::Pick(Feet,Cam.Forward,C);
 const FVector Far=I!=INDEX_NONE?C[I].At:BC::Ahead(Feet,Cam.Forward);
 const FVector Mid=BC::Keep(Feet,Far);
 const FVector Dir=BC::Flat(Mid-Feet).GetSafeNormal();
 if(Dir.IsNearlyZero())return false;
 ContourId=I!=INDEX_NONE?C[I].Id:FString(TEXT("ahead"));
 ContourName=I!=INDEX_NONE?C[I].Name:FString(TEXT("the land ahead"));
 ContourAlong=FVector(-Dir.Z,0,Dir.X);
 const double Reach=FMath::Max(BC::Flat(Far-Feet).Size(),BC::Flat(Mid-Feet).Size())+BC::PastM;
 ContourAt.Reset();
 for(int32 K=0;K<BC::Lights;++K)
 {
  const FVector P=Mid+ContourAlong*((K-(BC::Lights-1)*.5)*BC::SpacingM);
  const FVector Line=BC::Flat(P-Cam.Pos);
  const FVector U=Line.GetSafeNormal();
  TArray<FVector2D,TInlineAllocator<BC::Samples>> Land;
  for(int32 J=1;J<=BC::Samples;++J)
  {
   const double S=Reach*J/BC::Samples;
   double Rx=0,Rz=0;FVector W;
   // (the land only: what is nearer than NearBlockM is the yard, its roofs and the player's own floor, never the outline)
   if(S>=BC::NearBlockM&&H.RoadOfWorld(Cam.Pos+U*S,Rx,Rz)&&H.WorldOf(Rx,Rz,W))Land.Add(FVector2D(S,W.Y));
  }
  ContourAt.Add(FVector(P.X,BC::SkyY(Cam.Pos.Y,Line.Size(),Land),P.Z));
 }
 // What the land's sum does not know (a mesa's face, a hill made as a mesh): raised while it hides the middle light from the eye.
 // Never cleared in RaiseSteps (something that is not land, all the way up): left where the land put it.
 double Raise=0;bool bCleared=false;
 for(int32 K=0;K<=BC::RaiseSteps&&!bCleared;++K)
 {
  S47Gaze::FBlock Why;
  Why.bNoText=S47Gaze::ActStartOn(); // (N-47: only bBlocked and FromEyeM are read here: the part's name is not built for each of up to 26 blocked lines)
  const FVector At=ContourAt[BC::Lights/2]+FVector(0,K*BC::RaiseStepM,0);
  if(S47Gaze::ClearToWhy(Mn->Web.Get(),S47Three::ToUE(Cam.Pos),S47Three::ToUE(At),TArrayView<UPrimitiveComponent* const>(),BC::SlackM*100.,&Why)||!Why.bBlocked||Why.FromEyeM<BC::NearBlockM){bCleared=true;Raise=K*BC::RaiseStepM;}
 }
 for(FVector& P:ContourAt)P.Y+=Raise;
 ContourArea=Mn->Web->Area();
 ContourKm=BC::Flat(Mid-Feet).Size()/1000.;
 Contour=BC::FAct();Contour.Phase=BC::EPhase::Hold;
 ContourGaze.Begin(TEXT("bignight:contour"),TEXT("big_night"),ContourId,H.BigNight);ContourSight.Reset(); // (GAZE-RATE-20261205: drawn afresh)
 S47Gaze::LogActStart(TEXT("bignight"),(FPlatformTime::Seconds()-T0)*1000.);
 UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: formation shows over %s (%s), %.1f km off, %.0f m over the eye (raised %.0f m for the outline), %.0f degrees off the view"),
  *ContourId,*ContourName,ContourKm,ContourAt[BC::Lights/2].Y-Cam.Pos.Y,Raise,BC::OffView(Feet,Cam.Forward,Mid));
 return true;
}
void FS47Happenings::FBigNow::ContourEnd(const TCHAR* Why)
{
 if(ContourGaze.bActive)ContourGaze.End();
 if(S47BigContour::Up(Contour))
 {
  Contour.Phase=S47BigContour::EPhase::Done;
  UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: formation over %s put away (%s)"),*ContourId,Why);
 }
}
bool FS47Happenings::BigContourAt(FVector& Out) const
{
 if(!BigNow||!S47BigContour::Up(BigNow->Contour)||BigNow->ContourAt.Num()==0)return false;
 Out=BigNow->ContourAt[BigNow->ContourAt.Num()/2];
 return true;
}
FString FS47Happenings::BigContourState() const
{
 const int32 Cv=S47BigContour::CvContour.GetValueOnGameThread();
 if(!BigNow||!BigNow->bContourTried)return FString::Printf(TEXT("contour: not tried (s47.bignight.Contour %d, round %d)"),Cv,BigRound);
 const FBigNow& B=*BigNow;
 using S47BigContour::EPhase;
 const TCHAR* Ph=B.Contour.Phase==EPhase::Hold?TEXT("holding"):B.Contour.Phase==EPhase::Out?TEXT("withdrawing"):B.Contour.Phase==EPhase::Done?TEXT("done"):TEXT("none (no ground)");
 const double Secs=B.ContourGaze.Secs;
 return FString::Printf(TEXT("contour: over %s %.1f km, %s, gaze %s %.1fs, held %.1fs (s47.bignight.Contour %d, round %d)"),*B.ContourId,B.ContourKm,Ph,
  Secs>=S47BigContour::SeenS?TEXT("seen"):TEXT("short of"),Secs,B.Contour.Held,Cv,BigRound);
}

// ---------------------------------------------------------------- the plan
FS47Happenings::FBigPlan FS47Happenings::BigPlanFor(int32 Seed)
{
 FBigPlan P;
 P.Night=FS47NightRhythm::Roll(Seed,0,S47Big::SaltNight)<.5f?2:3;
 // After two, before four; never the 02:20s to the 02:40s, where Story's own minute is.
 P.Hour=26.1+1.5*double(FS47NightRhythm::Roll(Seed,0,S47Big::SaltHour));
 if(P.Hour>=26.33&&P.Hour<26.67)P.Hour+=.5;
 P.Variant=FMath::Clamp(int32(FS47NightRhythm::Roll(Seed,0,S47Big::SaltVar)*3.f),0,2);
 return P;
}
FS47Happenings::FBigPlan FS47Happenings::BigPlanAt(int32 Seed,int32 Round,const TArray<int32>& Had,bool bFixed)
{
 if(Round<=0)return BigPlanFor(Seed);
 // CHAIN-4-20261109: weeks two and three, after two as the first (fully met, an authored night), on a night of its window.
 const int32 R=FMath::Min(Round,BigRounds-1);
 FBigPlan P;
 P.Night=S47Big::RoundFrom[R]+FMath::Clamp(int32(FS47NightRhythm::Roll(Seed,R,S47Big::SaltNight)*S47Big::RoundSpan),0,S47Big::RoundSpan-1);
 if(bFixed)P.Night=BigFixedNight(R); // TOM-1127-23: Tom's nights (the roll above is still drawn, so the hour and shape are the same)
 P.Hour=26.1+1.5*double(FS47NightRhythm::Roll(Seed,R,S47Big::SaltHour));
 if(P.Hour>=26.33&&P.Hour<26.67)P.Hour+=.5;
 // A shape not had yet; all had (F10 ran one twice), any but the last.
 TArray<int32> Left;for(int32 V=0;V<3;++V)if(!Had.Contains(V))Left.Add(V);
 if(Left.IsEmpty())for(int32 V=0;V<3;++V)if(V!=Had.Last())Left.Add(V);
 P.Variant=Left[FMath::Clamp(int32(FS47NightRhythm::Roll(Seed,R,S47Big::SaltVar)*Left.Num()),0,Left.Num()-1)];
 return P;
}
int32 FS47Happenings::BigDaysAfterFor(int32 Round,int32 Night,bool bFixed)
{
 if(!bFixed||Round+1>=BigRounds||Night<=0)return BigDaysAfter;
 return FMath::Clamp(BigFixedNight(Round+1)-Night-1,0,BigDaysAfter);
}
int32 FS47Happenings::BigRoundNight(int32 Planned,int32 Round,int32 PrevNight,bool bFixed)
{
 if(bFixed&&Round>0)return BigFixedNight(FMath::Min(Round,BigRounds-1)); // TOM-1127-23
 if(Round<=0||PrevNight<=0)return Planned;
 const int32 From=S47Big::RoundFrom[FMath::Min(Round,BigRounds-1)],Hi=From+S47Big::RoundSpan-1;
 // StepBigDue puts the last round by on the fourth day after it: the next comes on that day's night at the earliest.
 const int32 Lo=FMath::Max(From,PrevNight+BigDaysAfter+1);
 return Lo>Hi?Lo:FMath::Clamp(Planned,Lo,Hi);
}
const TCHAR* FS47Happenings::BigVariantName(int32 Variant){return S47Big::Names[FMath::Clamp(Variant,0,2)];}
int32 FS47Happenings::BigVariantOf(const FString& Name){for(int32 I=0;I<3;++I)if(Name==S47Big::Names[I])return I;return -1;}
FS47Happenings::FBigPlan FS47Happenings::BigPlan() const
{
 auto* F=M?M->Freeform.Get():nullptr;
 // CHAIN-4-20261109: a later round, from the shapes that came; a calm night in its window gives way to the next one that is not.
 if(const int32 Round=FMath::Max(BigAhead(),BigRound);Round>0)
 {
  TArray<int32> Had;for(const FBigPast& Was:BigPast)if(Was.Night>0)Had.Add(Was.Var);
  if(BigNight>0&&Round>BigRound)Had.Add(BigVar);
  // TOM-1127-23 (s47.story.BigNightFixed): Tom's night, as it is (not moved off a calm night or the last one's days after, which
  // BigDaysAfterFor keeps short of it); a session that came in after it with the round still to come keeps the old window.
  if(BigFixedOn()&&BigFixedLate!=Round)return BigPlanAt(F?F->Seed():47,Round,Had,true);
  FBigPlan Q=BigPlanAt(F?F->Seed():47,Round,Had,false);
  // LOOP-R8B-20261117: never inside the last round's days after (the one that came, or the one put by).
  const int32 Prev=BigNight>0&&Round>BigRound?BigNight:!BigPast.IsEmpty()?BigPast.Last().Night:0;
  const int32 From=S47Big::RoundFrom[FMath::Min(Round,BigRounds-1)],Hi=From+S47Big::RoundSpan-1;
  const int32 Lo=BigRoundNight(From,Round,Prev,false),Span=Lo>Hi?1:Hi-Lo+1;
  Q.Night=BigRoundNight(Q.Night,Round,Prev,false);
  for(int32 K=0;K<Span-1&&F&&F->QuietNight(Q.Night);++K)Q.Night=Lo+(Q.Night-Lo+1)%Span;
  return Q;
 }
 FBigPlan P=BigPlanFor(F?F->Seed():47);
 // A calm night has no lights: the other of the two, when that one is not calm. Both calm, it comes anyway.
 if(F&&F->QuietNight(P.Night)&&!F->QuietNight(P.Night==2?3:2))P.Night=P.Night==2?3:2;
 return P;
}
bool FS47Happenings::BigWakes(int32 Night) const
{
 return BigAhead()>=0&&M&&M->Freeform&&!M->Freeform->InTutorial()&&!(M->Flow&&M->Flow->bDevRun&&!bBigDevNatural)&&BigPlan().Night==Night;
}
bool FS47Happenings::DaleHushedForBig() const
{
 // LOOP-R4C: from three quarters of an hour before, his bench is empty: the walkie hisses and nobody comes back. Once it is on, his
 // own words of it go out as before (BigDaleLines).
 if(!M||!M->Freeform||BigLive()||BigNight!=0)return false;
 const int32 Night=FS47FreeformSession::NightOf(M->Freeform->Clock());
 if(!BigWakes(Night))return false;
 const double H=HourOfNight(M->Freeform->Clock());
 return DaleHushAt(H,BigPlan().Hour);
}
double FS47Happenings::MinutesToComing() const
{
 if(!M||!M->Freeform)return -1;
 const double Clock=M->Freeform->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const double H=HourOfNight(Clock);
 double Best=-1;
 const auto Take=[&Best,H](double At){if(At>0&&At>=H&&(Best<0||(At-H)*60.<Best))Best=(At-H)*60.;};
 // LOOP-R13A (3): the slot where the player is, as the leads have it (StepLeadsWhere keeps bLeadAway): the county's sooner hour out there.
 if(PlanNight==Night)Take(bLeadsMove?LeadWhere(DangerAt,LeadOutAt,bLeadAway):DangerAt);
 if(BigNight==0&&!BigLive()&&BigWakes(Night))Take(BigPlan().Hour);
 return Best;
}
bool FS47Happenings::BigOwns(int32 Night) const
{
 if(!M||!M->Freeform||M->Freeform->InTutorial())return false;
 const bool bWaits=!(M->Flow&&M->Flow->bDevRun&&!bBigDevNatural);
 // CHAIN-4-20261109: the round that came owns its night, and the next one its own before it comes.
 return BigOwnsNight(Night,BigPlan().Night,BigNight,bWaits)||(BigNight!=0&&BigAhead()>0&&bWaits&&Night>0&&Night==BigPlan().Night);
}
FString FS47Happenings::BigSpoken() const{return Spoken(BigTitle.IsEmpty()?FString(TEXT("the flat")):BigTitle);}

// ---------------------------------------------------------------- saving
void FS47Happenings::ResetBig()
{
 BigNight=0;BigVar=-1;BigSerial=0;BigDaleAt=0;BigClock=0;BigAz=0;BigEl=3;BigX=BigZ=0;BigTry=BigFollowTry=BigFlick=BigDaleIn=0;
 BigPlace.Empty();BigTitle.Empty();BigFollow.Reset();BigDaleLines.Reset();BigRound=0;BigPast.Reset();BigFixedAsked=BigFixedLate=-1;
 if(BigNow){BigNow->Says.Reset();BigNow->Hold=S47Big::FHold();BigNow->LastAge=0;
  BigNow->Contour=S47BigContour::FAct();BigNow->ContourGaze=S47Gaze::FWatcher();BigNow->ContourSight.Reset();BigNow->bContourTried=false;BigNow->ContourAt.Reset();BigNow->ContourKm=0;} // BIGNIGHT-CONTOUR-20261204 (dropped quietly)
 bBigSawNight=false;bBigPower=false;bBigMotors=false;bBigDimmed=false;bBigToneOn=false;bBigDevNatural=false;bBigSlept=false;BigSoon=-1;BigLastClock=-1;
}
void FS47Happenings::LoadBig(const S47J::FObj& O)
{
 if(!O.IsValid())return;
 BigNight=FMath::Clamp(S47J::Int(O,TEXT("night")),-1,100000);BigVar=FMath::Clamp(S47J::Int(O,TEXT("variant"),-1),-1,2);
 BigClock=S47J::Num(O,TEXT("clock"));BigAz=FMath::Fmod(FMath::Max(0.,S47J::Num(O,TEXT("az"))),360.);BigEl=FMath::Clamp(S47J::Num(O,TEXT("el"),3),0.,20.);
 BigX=S47J::Num(O,TEXT("x"));BigZ=S47J::Num(O,TEXT("z"));
 if(!FMath::IsFinite(BigX)||!FMath::IsFinite(BigZ)||FMath::Abs(BigX)>1e5||FMath::Abs(BigZ)>1e5){BigX=BigZ=0;}
 BigPlace=S47J::Str(O,TEXT("place")).Left(64);BigTitle=S47J::Str(O,TEXT("title")).Left(120);
 bBigSawNight=S47J::Bool(O,TEXT("saw"));
 static const TCHAR* const Known[]={TEXT("array"),TEXT("dale"),TEXT("slip"),TEXT("hail"),TEXT("missed"),TEXT("radio"),TEXT("cb"),TEXT("seen"),TEXT("felt"),TEXT("trace"),TEXT("unseen"),TEXT("forced"),TEXT("turned"),
  TEXT("rx"),TEXT("rxslip"),TEXT("photo"), // LOOP-WEEK1-20261120: the receiver's take, its slip printed, a frame of it on the roll
  TEXT("afterslip")}; // TOM-1127-22 (s47.spine.Week1b): the slip about the marks missed, read
 for(const FString& W:S47J::Strs(O,TEXT("follow")))for(const TCHAR* K:Known)if(W==K)BigFollow.Add(W);
 // A hail out when it was saved is not out any more.
 BigFollow.Remove(TEXT("hail"));
 if(BigNight>0&&BigVar<0)BigVar=0;
 // CHAIN-4-20261109: the rounds put by, if any (a save from before has none: it is in the first, and the next two are to come).
 const TArray<double> Ns=S47J::Nums(O,TEXT("past_night")),Vs=S47J::Nums(O,TEXT("past_variant"));
 const TArray<FString> Ps=S47J::Strs(O,TEXT("past_place")),Ts=S47J::Strs(O,TEXT("past_title"));
 for(int32 I=0;I<FMath::Min3(Ns.Num(),FMath::Clamp(S47J::Int(O,TEXT("round")),0,BigRounds-1),BigRounds-1);++I)
 {
  FBigPast Was;Was.Night=FMath::Clamp(int32(Ns[I]),-1,100000);Was.Var=Vs.IsValidIndex(I)?FMath::Clamp(int32(Vs[I]),-1,2):-1;
  Was.Place=Ps.IsValidIndex(I)?Ps[I].Left(64):FString();Was.Title=Ts.IsValidIndex(I)?Ts[I].Left(120):FString();BigPast.Add(Was);
 }
 BigRound=BigPast.Num();
}
S47J::FObj FS47Happenings::SaveBig() const
{
 if(BigNight==0&&!bBigSawNight&&BigPast.IsEmpty())return nullptr;
 auto O=S47J::New();
 S47J::Set(O,TEXT("night"),BigNight);S47J::Set(O,TEXT("variant"),BigVar);S47J::Set(O,TEXT("clock"),BigClock);S47J::Set(O,TEXT("az"),BigAz);S47J::Set(O,TEXT("el"),BigEl);
 S47J::Set(O,TEXT("x"),BigX);S47J::Set(O,TEXT("z"),BigZ);
 if(!BigPlace.IsEmpty())S47J::Set(O,TEXT("place"),BigPlace);
 if(!BigTitle.IsEmpty())S47J::Set(O,TEXT("title"),BigTitle);
 if(bBigSawNight)S47J::Set(O,TEXT("saw"),true);
 if(!BigFollow.IsEmpty())S47J::Set(O,TEXT("follow"),BigFollow.Array());
 if(!BigPast.IsEmpty())
 {
  TArray<double> Ns,Vs;TArray<FString> Ps,Ts;
  for(const FBigPast& Was:BigPast){Ns.Add(Was.Night);Vs.Add(Was.Var);Ps.Add(Was.Place);Ts.Add(Was.Title);}
  S47J::Set(O,TEXT("round"),BigRound);S47J::Set(O,TEXT("past_night"),Ns);S47J::Set(O,TEXT("past_variant"),Vs);S47J::Set(O,TEXT("past_place"),Ps);S47J::Set(O,TEXT("past_title"),Ts);
 }
 return O;
}
// CHAIN-4-20261109: the round that came (or never could) is put by once its days after are over; the next waits for its own night.
// Its mark stays where it is until the next one is made (BigSite) or its week is out.
void FS47Happenings::BigNextRound()
{
 FBigPast Was;Was.Night=BigNight;Was.Var=BigNight>0?BigVar:-1;Was.Place=BigPlace;Was.Title=BigTitle;BigPast.Add(Was);
 BigRound=BigPast.Num();
 BigNight=0;BigVar=-1;BigClock=0;BigTry=BigFollowTry=BigDaleIn=0;BigFollow.Reset();BigDaleLines.Reset();
 bBigSawNight=false;bBigSlept=false;BigSoon=-1;
 UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: round %d put by (night %d, %s at %s); round %d of %d next"),BigRound-1,Was.Night,Was.Var>=0?BigVariantName(Was.Var):TEXT("none"),*Was.Title,BigRound,BigRounds);
}

// ---------------------------------------------------------------- the place
bool FS47Happenings::BigSite(int32 Night,double Clock)
{
 auto* F=M->Freeform.Get();
 using T=ES47PlaceTrait;
 // Open land out past the low ground, far enough to be a light on the horizon from SARO and near enough to walk to the next day.
 const uint32 Any=uint32(T::Open)|uint32(T::Wash)|uint32(T::Far),Not=uint32(T::Town)|uint32(T::Saro)|uint32(T::Indoors)|uint32(T::Array)|uint32(T::People)|uint32(T::Road);
 FSpot S;
 // CHAIN-4-20261109: a later round from SARO by the seed (it is a light on SARO's horizon), never where a round stood before.
 TArray<FString> Before;for(const FBigPast& Was:BigPast)if(!Was.Place.IsEmpty())Before.Add(Was.Place);
 if(BigRound>0&&F->EventPlaces)
 {
  double Sx=0,Sz=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,Sx,Sz);
  const bool bBearing=F->SaroKnows&&F->SaroKnows->State().BearingDay>0;
  const FString Id=S47Big::RoundPlace(BigRound,bBearing,Before,S47Big::PlaceFor(*F->EventPlaces,F->Seed(),Night,BigRound,FVector2D(Sx,Sz),Before));
  if(const FS47EventPlace* E=Id.IsEmpty()?nullptr:F->EventPlaces->Find(Id)){S.Place=E->Id;S.Title=E->Title;S.X=E->X;S.Z=E->Z;S.bSet=true;}
 }
 const auto Again=[&](const FSpot& Got){return Got.bSet&&BigPast.ContainsByPredicate([&](const FBigPast& Was){return Was.Title==Got.Title;});};
 for(uint32 K=0;K<3&&(!S.bSet||Again(S));++K)S=Where(TEXT("big_night"),0,Any,Not,900,3600,.4f,(0x42494734u^uint32(Night))+K*0x101u);
 if(!S.bSet)S=Where(TEXT("big_night"),0,Any,Not,0,0,1.f,0x42494735u^uint32(Night));
 if(!S.bSet)return false;
 // Off the place's own point, on open ground.
 const double A=FS47NightRhythm::Roll(F->Seed(),Night,0x42494736u)*2*UE_DOUBLE_PI;
 BigX=S.X+FMath::Cos(A)*55;BigZ=S.Z+FMath::Sin(A)*55;BigPlace=S.Place;BigTitle=S.Title;
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 BigAz=S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,BigX,BigZ));
 const double Far=FVector2D::Distance(FVector2D(SaroX,SaroZ),FVector2D(BigX,BigZ));
 BigEl=FMath::RoundToDouble(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(260.,FMath::Max(300.,Far))),2.,9.));
 Sites.RemoveAll([](const FSite& Old){return Old.Kind==TEXT("bigmark");});
 FSite R;R.Kind=TEXT("bigmark");R.Variant=BigVariantName(BigVar);R.Place=BigPlace;R.Title=BigTitle;R.Night=Night;R.Serial=Serial+1;R.X=BigX;R.Z=BigZ;R.Yaw=A;
 R.Az=BigAz;R.Spread=6;R.bKnown=false;R.Until=Clock+7*86400.;
 Sites.Add(R);UsedPlace(BigPlace,TEXT("big_night"));
 UE_LOG(LogS47BigNight,Display,TEXT("S47: big night %s at %s (%s), %.0f m from SARO, bearing %.0f, %.0f up"),BigVariantName(BigVar),*BigTitle,*BigPlace,Far,BigAz,BigEl);
 return true;
}

// ---------------------------------------------------------------- starting it
bool FS47Happenings::BeginBig(const FString& Variant,bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 if(!bForced&&BigNight!=0){Why=TEXT("once in a game");return false;}
 if(!bForced&&!MayStart(TEXT("big_night"))&&HourOfNight(F->Clock())<28.5){Why=TEXT("the rhythm says not now");return false;}
 const int32 Asked=BigVariantOf(Variant);
 const int32 Night=F->Day();
 const int32 WasVar=BigVar;
 BigVar=Asked>=0?Asked:BigPlan().Variant;
 if(!BigSite(Night,F->Clock())){BigVar=WasVar;Why=TEXT("no open ground for it");return false;}
 // F10's run is a run: the day after follows it, as in play, but it says it was F10's.
 if(bForced){BigFollow.Reset();BigDaleLines.Reset();BigFollow.Add(TEXT("forced"));}
 BigNight=Night;BigClock=F->Clock();bBigSawNight=true;
 Now=FActive();Now.Id=TEXT("big_night");Now.Variant=BigVariantName(BigVar);Now.Place=BigPlace;Now.Title=BigTitle;Now.X=BigX;Now.Z=BigZ;Now.Yaw=BigAz;
 Now.Len=S47Big::Len;Now.bForced=bForced;Now.Serial=Serial+1;Now.Clock=F->Clock();
 BigFlick=0;
 // Etappe 4D: milepælsnetter (BigNight 13/16/25) reserverer S47NightTally eksklusivt.
 if(!bForced)
 {
  S47LoudSlots::TookOwn(S47LoudSlots::ESys::Spine,Night,TEXT("big_night"));
  S47NightTally::Keep(S47LoudSlots::ESys::Spine,Night,TEXT("big_night"),true,S47Big::Len+120.);
 }
 // The night goes quiet first, from the place's direction: crickets, birds, the gear starting to feel it.
 FVector Ground;const bool bHere=WorldOf(BigX,BigZ,Ground);
 S47HapOmen::Forewarn(M,TEXT("happen:big_night"),Eye(),bHere?&Ground:nullptr,180,.55,40);
 // BIGNIGHT-SEEN-20261109: what stands out there is soft light drawn where the player is (DrawBig), not a prop built per area; its
 // wait for the eyes and its words start afresh.
 {FBigNow& B=BigState();B.Hold=S47Big::FHold();B.LastAge=0;B.bSee=B.bNudge=B.bCb=B.bRadio=B.bAfter=B.bUp=false;B.Says.Reset();B.FreeAt=0;
  B.ContourEnd(TEXT("a new night"));B.Contour=S47BigContour::FAct();B.bContourTried=false;B.ContourAt.Reset();B.ContourKm=0;} // BIGNIGHT-CONTOUR-20261204
 if(US47Audio* A=M->Audio.Get())
 {
  A->HoldRoomTone(.25f,.6f);bBigToneOn=true;
  if(bHere)A->Far(TEXT("dog1"),Eye()+S47Big::Level(Ground-Eye())*120.+FVector(0,2,0),.3f,.9f);
 }
 Noticed(TEXT("big_night"),-1,TEXT("here"),Serial+1);
 // PT-FEEDER-20261109 (d37): the big night owns its night and points at its own place. Marks some lights left tonight stay what they
 // are, a record to find, but nothing more comes to them and no second call sends the player there; and it is the night's one
 // pointing-out (FS47FreeformDirector::MayPointOut), so no bearing slip sends the player anywhere else after it.
 if(F->FarmSite)F->FarmSite->YieldTo(TEXT("big_night"));
 if(!bForced&&F->Director)F->Director->FillPointOuts(Night); // FIELD-SOURCES-20261114 trinn 2: the whole cap, not one of it
 UE_LOG(LogS47BigNight,Display,TEXT("S47: big night begins day %d %s, %s, in %s%s"),Night,*S47Hap::ClockText(F->Clock()),BigVariantName(BigVar),*M->Web->Area(),bForced?TEXT(", F10"):TEXT(""));
 return true;
}

// The array: every dish on remote to the one point, together. bSnap: it is found there (it turned while the player was away).
void FS47Happenings::BigTurnArray(bool bSnap)
{
 AS47Web* W=M&&M->Web?M->Web.Get():nullptr;
 if(!W||W->Area()!=TEXT("saro")||W->DishCount()<=0)return;
 int32 Turned=0;
 for(int32 I=0;I<W->DishCount();++I)
 {
  if(!W->DishRemoteAvailable(I))continue;
  if(bSnap)W->SnapDish(I,BigAz,BigEl);
  if(W->PointDish(I,BigAz,BigEl,bSnap?9.:3.5))++Turned;
 }
 if(!bSnap&&Turned>0&&M->Audio&&!bBigMotors){M->Audio->StartMotors(TEXT("bigNight"));bBigMotors=true;}
 // GLANCE-20261130 (TOM-1127-21, s47.cam.Glance): the big night's turn seen happen: the view to the array (by now mostly the cue: taught
 // on the first night's turn); from inside away from the control room's windows the cue only.
 if(!bSnap&&Turned>0&&M->Player)
  FS47Glance::Of(M).Request(FS47ArrayShot::TARGET,ES47GlanceKind::ArrayTurn,TEXT("the big night's array turn"),!FS47FieldRadio::InSaroBuilding(M)||FS47ArrayShot::InControlRoom(M->Player->Pos));
 if(Turned>0)BigFollow.Add(TEXT("turned"));
 UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: %d dishes on remote %s %.0f, %.0f up"),Turned,bSnap?TEXT("found at"):TEXT("turn to"),BigAz,BigEl);
}
void FS47Happenings::BigRecordArray(bool bWasThere)
{
 auto* F=M->Freeform.Get();
 if(BigFollow.Contains(TEXT("array")))return;
 BigFollow.Add(TEXT("array"));
 if(!BigFollow.Contains(TEXT("turned")))BigTurnArray(true);
 if(FSite* S=SiteOf(TEXT("bigmark")))S->bKnown=true;
 const FString Key=FString::Printf(TEXT("array_burst_d%d_turn"),BigNight);
 if(!F->HasFinding(Key))
  F->RecordEvidence(Key,FString::Printf(TEXT("At %s every antenna on remote turned by itself, all together, to about %03.0f degrees and %.0f up, low on the horizon, and stayed there. Nothing on the command log. The printer ran one line by itself: ALL CHANNELS OVER RANGE."),*S47Big::Clock(BigClock),BigAz,BigEl));
 if(M->UI)M->UI->Toast(bWasThere?FString::Printf(TEXT("ARRAY / Every antenna on remote has turned by itself to %03.0f, %.0f up. Nothing on the command log. The bearing is on your map (%s)."),BigAz,BigEl,*S47Keys::MapSaid())
  :S47Manus1On()?FString::Printf(TEXT("ARRAY / Every antenna on remote is pointed at %03.0f, %.0f up. Nothing on the command log. On the printer's strip, one line by itself at %s: ALL CHANNELS OVER RANGE. The bearing is on your map (%s)."),BigAz,BigEl,*S47Big::Clock(BigClock),*S47Keys::MapSaid()) // MANUS-20261129: the command log said plainly, not who did it
  :FString::Printf(TEXT("ARRAY / Every antenna on remote is pointed at %03.0f, %.0f up. Nobody commanded it. On the printer's strip, one line by itself at %s: ALL CHANNELS OVER RANGE. The bearing is on your map (%s)."),BigAz,BigEl,*S47Big::Clock(BigClock),*S47Keys::MapSaid()),8);
 UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: the array's record kept (%s)"),bWasThere?TEXT("there when it turned"):TEXT("found the morning after"));
 M->RequestAutosave();
}
void FS47Happenings::EndBigEffects()
{
 if(S47NightTally::Owns(S47LoudSlots::ESys::Spine,TEXT("big_night")))S47NightTally::End(S47LoudSlots::ESys::Spine,TEXT("big_night"),TEXT("big night over"));
 if(IsEngineExitRequested()||GExitPurge||!IsValid(M)){bBigPower=bBigMotors=bBigDimmed=bBigToneOn=false;return;}
 if(bBigPower&&IsValid(M->SaroNight)&&M->SaroNight->Power)M->SaroNight->Power->Restore();
 if(bBigMotors&&IsValid(M->Audio))M->Audio->StopMotors(TEXT("bigNight"));
 if(bBigDimmed&&IsValid(M->World))M->World->Trouble.Dim=1;
 if(bBigToneOn&&IsValid(M->Audio)){M->Audio->HoldRoomTone(1.f,.8f);M->Audio->Stop(TEXT("hapBigTone"),.3f);}
 bBigPower=bBigMotors=bBigDimmed=bBigToneOn=false;
 if(BigNow)BigNow->ContourEnd(TEXT("the night's end")); // BIGNIGHT-CONTOUR-20261204: its gaze line, if it still held
 if(IsValid(M->Web.Get())&&!IsGarbageCollecting())
 {
  HideBigLook();
  // (props from a build before BIGNIGHT-SEEN-20261109 are never made now; put away all the same)
  for(const TCHAR* K:{TEXT("bigglow_column"),TEXT("bigglow_fall"),TEXT("bigglow_rise"),TEXT("bigflash")})ShowBig(K,FVector::ZeroVector,0,FVector(1),0,false);
 }
}

// ---------------------------------------------------------------- the night itself
void FS47Happenings::StepBig(double Dt)
{
 using namespace S47Big;
 auto* F=M->Freeform.Get();
 US47Audio* A=M->Audio.Get();
 FBigNow& B=BigState();
 const FString Area=M->Web->Area();
 const bool bSaro=Area==TEXT("saro"),bDrive=Driving(),bOut=Outdoors()&&!bDrive;
 FVector Ground;const bool bHere=WorldOf(BigX,BigZ,Ground);
 // BIGNIGHT-SEEN-20261109: its height waits for the player's eyes (StepHold). Looking: toward the sky over the place, within a
 // narrow cone and with nothing solid between (SeenLit, stricter than the old 48 degrees), from the time the glow is up over it.
 const FVector Over=Ground+FVector(0,160,0);
 const bool bLooking=bHere&&!B.Hold.bReleased&&B.LastAge>=Flick&&SeenLit(Over,16000,GazeDeg,LitOwn,nullptr);
 const bool bWasHeld=!B.Hold.bReleased;
 // BIGNIGHT-CONTOUR-20261204 (s47.bignight.Contour): on rounds 1 and 2, as its height would come, the formation lies over the outline in
 // front of the player first; the night's own age waits at HoldAt (as for the eyes) until it has been looked at SeenS or WaitS went,
 // and has withdrawn; then its height comes. Away from the area, or none put there: the wait for the eyes as before. Not begun once the
 // wait for the eyes has already run HoldMost (a late arrival: its height comes as before, never a second long wait on top).
 if(!B.bContourTried&&bWasHeld&&B.Hold.Held<HoldMost&&Now.Age-B.Hold.Held>=HoldAt&&bHere&&!bDrive&&S47BigContour::Applies(S47BigContour::CvContour.GetValueOnGameThread(),BigRound,S47BigContour::CvFirst.GetValueOnGameThread()))
 {
  B.bContourTried=true;
  if(!B.ContourBegin(*this,Ground))UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: no formation over an outline (no player or ground), the wait for the eyes as before"));
 }
 if(S47BigContour::Up(B.Contour)&&(!bHere||Area!=B.ContourArea))B.ContourEnd(TEXT("the player left the area"));
 double ContourAge=-1;
 if(S47BigContour::Up(B.Contour))
 {
  using S47BigContour::EPhase;
  // Into the truck while it holds: the hold ends there and it withdraws (never a fixed light paced by the cab)
  if(B.Contour.Phase==EPhase::Hold&&bDrive)B.Contour.Phase=EPhase::Out;
  if(B.Contour.Phase==EPhase::Hold&&M->Night)
  {
   const FS47Cam Cam=M->Night->GlimpseIn(true).Cam;
   TArray<FVector,TInlineAllocator<3>> Pts;
   double MidBright=0;
   for(const int32 K:{S47BigContour::Lights/2,0,S47BigContour::Lights-1}){FVector P;double Br=0;S47BigContour::Light(B.Contour,K,B.ContourAt,B.ContourAlong,Over,M->T,P,Br);Pts.Add(P);if(K==S47BigContour::Lights/2)MidBright=Br;}
   const AS47Web* Wb=M->Web.Get();
   // (counted only once it is bright enough to be seen: the slow coming up is not looked at)
   if(MidBright>S47BigContour::GazeBright){
   // GAZE-RATE-20261205 (s47.perf.GazeRate): the 2 km traces drawn 10 times a second, the seconds counted every frame
   if(B.ContourSight.Due(Dt))B.ContourSight.Keep(S47Gaze::Sees(Cam.Pos,Cam.Forward,Pts,S47Gaze::GlanceDeg,S47BigContour::MaxM+S47BigContour::PastM+500.,
    [Wb](const FVector& From,const FVector& To){return S47Gaze::ClearTo(Wb,S47Three::ToUE(From),S47Three::ToUE(To),TArrayView<UPrimitiveComponent* const>(),S47BigContour::SlackM*100.);}));
   B.ContourGaze.Tick(Dt,B.ContourSight.Last);
   }
   else B.ContourSight.Reset();
  }
  else B.ContourSight.Reset();
  S47BigContour::Step(B.Contour,Dt,B.ContourGaze.Secs);
  if(B.ContourGaze.bActive&&B.Contour.Phase==EPhase::Out)
  {
   const double Secs=B.ContourGaze.Secs;
   B.ContourGaze.End();
   UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: formation over %s %.1f km, gaze %s %.1fs, held %.1fs%s: withdraws toward %s"),*B.ContourId,B.ContourKm,
    Secs>=S47BigContour::SeenS?TEXT("seen"):TEXT("not seen"),Secs,B.Contour.Held,bDrive?TEXT(", into the truck"):TEXT(""),*BigTitle);
  }
  ContourAge=Now.Age-B.Hold.Held;
  if(ContourAge>HoldAt){B.Hold.Held+=ContourAge-HoldAt;ContourAge=HoldAt;}
  if(B.Contour.Phase==EPhase::Done)B.Hold.bReleased=true;
 }
 const double Age=ContourAge>=0?ContourAge:StepHold(B.Hold,Now.Age,Dt,bLooking),Was=B.LastAge;
 B.LastAge=Age;
 Now.Len=S47Big::Len+B.Hold.Held;
 if(bWasHeld&&B.Hold.bReleased)UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: its height comes, %s after %.1f s of waiting (looked at it %.1f s)"),B.Hold.Held>=HoldMost?TEXT("unlooked for"):TEXT("looked for"),B.Hold.Held,B.Hold.Gaze);
 const auto Crossed=[&](double T){return Was<T&&Age>=T;};
 const FString Place=BigSpoken();
 // The gear feels it from the start: a source at the player, strong enough for the lamp, the walkie, the truck and the watch (and the
 // car radio drifting, S47GearFlicker); stronger than before, since Tom nearly missed it.
 if(M->Omen&&Age<Back)
 {
  FS47OmenSource S;S.Id=TEXT("night:big_night");S.At=Eye()+(bHere?S47Big::Level(Ground-Eye())*25.:FVector(25,0,0));S.Severity=Age<Climax?.55:.75;S.Reach=320;S.bComing=Age<Flick;
  M->Omen->Post(S,1.);
 }
 // The first second: a low boom over the whole land, the truck's lamps and the hand lamp blink (the night has gone quiet already).
 if(Crossed(.4))
 {
  if(A)A->Boom(.32f);
  if(M->UI)M->UI->Alert(AlertBoom,5);
  if(bDrive){FS47TroubleOpts O;O.Count=3.;O.Per=.35;M->World->Trouble.Start(ES47Trouble::Blink,O);}
  if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn)M->Night->Flashlight->Flicker(1.2,TEXT("big_night"));
 }
 if(Crossed(Tone)&&A)
 {
  // Two low tones close together, beating, with one above: under everything, until the light out there goes.
  FS47Sound O;O.Gain=.62f;O.bLoop=true;A->LoopSfx(TEXT("hapBigTone"),Synth(TEXT("lowtone")),O);
  A->HoldRoomTone(.1f,1.5f);bBigToneOn=true;
 }
 if(Crossed(Rack))
 {
  if(bSaro&&A)
  {
   // Every instrument at once: the rack's alarms, relays going, the printer, the phone once.
   for(int32 K=0;K<10;++K)A->Beep(K%2?1180.f:1460.f,.07f,.06f,.11f*K,TEXT("square"));
   A->Sfx(TEXT("rack_switch"),FS47Sound{.Gain=.7f});
   for(int32 K=0;K<7;++K){FS47Sound C;C.Gain=.35f;C.Rate=FMath::FRandRange(.85f,1.25f);C.When=.2f+.23f*K;A->Sfx(TEXT("click"),C);}
   {FS47Sound P;P.At=FVector(-4,1,2);P.Gain=.32f;P.When=.6f;const FS47Play Line=A->Sfx(TEXT("printer"),P);if(Line&&A->Ctx.IsValid())Line.Src->Stop(A->Ctx->CurrentTime()+5.);}
   {FS47Sound R;R.Gain=.35f;R.When=1.4f;R.Dur=1.1f;A->Sfx(TEXT("phoneRing"),R);}
  }
  if(bDrive){FS47TroubleOpts O;O.Count=4.;O.Per=.5;M->World->Trouble.Start(ES47Trouble::Blink,O);}
  if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn)M->Night->Flashlight->FlickerOut(.9);
 }
 if(Crossed(Flick))
 {
  if(bSaro&&IsValid(M->SaroNight)&&M->SaroNight->Power&&!M->SaroNight->Power->Out()){M->SaroNight->Power->Cut();bBigPower=true;}
  // Caliche's street lamps go out one after another down the street.
  double X=0,Z=0;
  if((Area==TEXT("road")||Area==TEXT("diner"))&&PlayerRoad(X,Z)&&Z>1800&&Z<2450&&FMath::Abs(X)<320)if(FS47Town* T=M->TownLayer?M->TownLayer->Town.Get():nullptr)T->LampWave(M->T);
 }
 // The power: flickering, a dim steady, dark under it, then back with the sodium lamps warming.
 if(bBigPower&&IsValid(M->SaroNight)&&M->SaroNight->Power)
 {
  FS47SaroPower& P=*M->SaroNight->Power;
  if(Age<Turn+6){if(M->T>=BigFlick){BigFlick=M->T+FMath::FRandRange(.06f,.24f);P.Set(FMath::FRand()<.35f?.05:FMath::FRandRange(.5f,1.f),FMath::FRandRange(0.f,.7f));}}
  else if(Age<Climax)P.Set(.38,.18);
  else if(Age<Back)P.Set(0,0);
  else if(Age<Back+8)P.Set(1,Smooth(Back,Back+8,Age)*.8);
  else{P.Restore();bBigPower=false;}
 }
 // Out on foot or in the truck, the lamps go on blinking while it builds (and while it waits for the eyes).
 if(!bSaro&&bOut&&Age>=Flick&&Age<Climax&&M->T>=BigFlick&&M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn){BigFlick=M->T+FMath::FRandRange(.6f,1.4f);M->Night->Flashlight->Flicker(.8,TEXT("big_night"));}
 if(bDrive&&Age>=Turn&&Age<Climax&&M->T>=BigFlick){BigFlick=M->T+FMath::FRandRange(3.f,6.f);FS47TroubleOpts O;O.Count=2.;O.Per=.3;M->World->Trouble.Start(ES47Trouble::Blink,O);}
 if(Crossed(Flick+1.5)&&bHere&&M->UI)M->UI->Alert(Fill(AlertGlow,Place,BigAz,DirectionFrom(Eye(),Ground)),6);
 if(Crossed(Turn))BigTurnArray(false);
 // LOOP-WEEK1-20261120 (s47.loop.Week1): the choice, said as the array turns: the receiver's take at SARO, the camera's frame outside
 if(Crossed(Turn+4)&&S47LoopWeek1::On()&&M->UI)M->UI->Toast(S47LoopWeek1::BigPrompt(bSaro),8);
 if(bBigMotors&&Age>Turn+3&&M->Web&&!M->Web->DishesMoving()){if(A)A->StopMotors(TEXT("bigNight"));bBigMotors=false;}
 // Dale, as the array turns: where to look. Then, while it waits for the eyes and nobody looks, once more.
 if(Crossed(Turn+2.5)&&!B.bSee){B.bSee=true;QueueBig(0,{Dale(Fill(DaleFor(BigRound,DSee),Place,BigAz))},FString(),0,25);}
 if(!B.Hold.bReleased&&!B.bNudge&&B.Hold.Held>=14&&!bLooking&&B.Contour.Phase==S47BigContour::EPhase::None){B.bNudge=true;QueueBig(0,{Dale(Fill(DaleFor(BigRound,DNudge),Place,BigAz,S47Hap::Compass(BigAz)))},FString(),0,20);}
 if(Crossed(Climax))
 {
  B.bUp=true;
  if(bDrive){M->World->Trouble.Dim=.04;bBigDimmed=true;}
  if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn)M->Night->Flashlight->FlickerOut(ClimaxEnd-Climax);
  if(A)A->Boom(.22f);
  // A stranger on the CB who sees it from somewhere else, and a caller on 1420 if the truck's radio is on it.
  if(!B.bCb&&CanHearCb())
  {
   B.bCb=true;double X=0,Z=0;const bool bTown=PlayerRoad(X,Z)&&Z>1700;
   const int32 V=FMath::Clamp(BigVar,0,2);
   QueueBig(1,{Fill(CbLive[V][0],Place,BigAz,FString(),FString(),CbFrom[bTown?1:0]),FString(CbLive[V][1])},BigVar==2?TEXT("old"):TEXT("man"),2,20);
  }
  if(!B.bRadio&&M->CarRadio&&M->CarRadio->Live()&&M->CarRadio->Station==TEXT("caliche"))
  {
   B.bRadio=true;QueueBig(2,{Fill(RadioLive[FMath::Clamp(BigVar,0,2)],Place,BigAz),FString(RadioHost)},TEXT("woman"),14,40);
  }
 }
 // Out there, in that direction: the shape of tonight, in soft light, and the glow over its horizon before it (DrawBig).
 if(BigNight>0&&!Now.bForced)S47NightTally::Keep(S47LoudSlots::ESys::Spine,BigNight,TEXT("big_night"),true,FMath::Max(60.,S47Big::Len-Age+60.));
 DrawBig(Age,Ground,bHere);
 if(bHere&&Age>=Climax&&Age<ClimaxEnd&&!BigFollow.Contains(TEXT("seen")))
 {
  // Seen: looked at with a clear line, as for the wait, at where the shape is now.
  TArray<S47BigLook::FSprite> Spr;S47BigLook::FLamps L;
  S47BigLook::Layout(FMath::Clamp(BigVar,0,2),(Age-Climax)/(ClimaxEnd-Climax),0,M->T,S47Big::Level(Ground-Eye()),Spr,L);
  const FVector Look=BigVar==0?Ground+FVector(0,250,0):Ground+L.UpAt;
  if(SeenLit(Look,16000,30,LitOwn,nullptr)||SeenLit(Over,16000,GazeDeg,LitOwn,nullptr))
  {
   BigFollow.Add(TEXT("seen"));
   Noticed(TEXT("big_night"),AwayFrom(Ground),TEXT("sight"),Now.Serial);
   UE_LOG(LogS47BigNight,Display,TEXT("S47: big night %s seen, %.0f m off"),BigVariantName(BigVar),FVector::Dist(Eye(),Look));
  }
 }
 if(Crossed(ClimaxEnd))
 {
  if(A)A->Stop(TEXT("hapBigTone"),.04f);
  UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: the note stops, %s"),BigFollow.Contains(TEXT("seen"))?TEXT("seen"):TEXT("not seen"));
 }
 // The sound of it arrives late, with the distance.
 {
  const double Dist=bHere?FVector::Dist(Eye(),Ground):2500.;
  const double Late=ClimaxEnd+FMath::Clamp(Dist/340.,1.5,8.)-(BigVar==1?6.:0.);
  if(Crossed(Late)&&A)
  {
   if(BigVar==2){FS47Sound G;G.Gain=.4f;G.Rate=.7f;G.Dest=TEXT("outdoor");A->Sfx(TEXT("gust"),G);} // (INDOOR-QUIET-20261120)
   else
   {
    A->Boom(BigVar==1?.85f:.5f);
    if(bSaro&&!Outdoors())for(int32 K=0;K<3;++K){FS47Sound O;O.Gain=.18f;O.Rate=1.3f;O.When=.15f*K;O.Lp=1800;A->Sfx(TEXT("thudSoft"),O);}
   }
  }
 }
 if(Crossed(Back))
 {
  if(bBigDimmed&&M->World){M->World->Trouble.Dim=1;bBigDimmed=false;}
  if(A)A->HoldRoomTone(1.f,2.f);
  bBigToneOn=false;
  if(bSaro&&A){FS47Sound P;P.At=FVector(-4,1,2);P.Gain=.3f;P.When=1.2f;const FS47Play Line=A->Sfx(TEXT("printer"),P);if(Line&&A->Ctx.IsValid())Line.Src->Stop(A->Ctx->CurrentTime()+2.5);}
 }
 if(Crossed(Record))
 {
  HideBigLook();
  const FString Clock=S47Big::Clock(BigClock);
  if(bSaro){BigRecordArray(true);B.FreeAt=FMath::Max(B.FreeAt,Paced+9);}
  if(BigFollow.Contains(TEXT("seen")))
  {
   const FString Way=FString::Printf(TEXT("about %03.0f degrees from SARO"),BigAz);
   F->RecordEvidence(FString::Printf(TEXT("landing_seen_d%d_wide"),BigNight),S47Big::Put(S47Big::Words[BigVar].Seen,BigTitle,Clock,Way));
   Deed(FString::Printf(TEXT("You watched the light out past %s the night the array turned."),*BigTitle));
  }
  else
  {
   BigFelt();
  }
  // Just after: Dale says what the array kept, where to go and what Ward will want, one line at a time.
  if(!B.bAfter)
  {
   B.bAfter=true;
   double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
   const FString Far=Miles(FVector2D::Distance(FVector2D(SaroX,SaroZ),FVector2D(BigX,BigZ)));
   QueueBig(0,{Dale(Fill(DaleFor(BigRound,DArray),Place,BigAz))},FString(),6,60);
   QueueBig(0,{Dale(Fill(DaleFor(BigRound,DGo),Place,BigAz,FString(),Far))},FString(),7,80);
   QueueBig(0,{Dale(Fill(DaleFor(BigRound,DWard),Place,BigAz))},FString(),8,100);
   if(FSite* S=SiteOf(TEXT("bigmark")))S->bKnown=true;
  }
  BigOutcomes(); // LOOP-WEEK1-20261120: the take kept at the receiver and its slip, the frame on the roll noted
  M->RequestAutosave();
 }
 if(Age>=S47Big::Len)
 {
  EndBigEffects();
  UE_LOG(LogS47BigNight,Display,TEXT("S47: big night over, %s"),BigFollow.Contains(TEXT("seen"))?TEXT("seen"):TEXT("felt"));
  EndEvent(true);
 }
}

// ---------------------------------------------------------------- BIGNIGHT-SEEN-20261109: drawn, and its words
FS47Happenings::FBigNow& FS47Happenings::BigState(){if(!BigNow)BigNow=MakeShared<FBigNow>();return *BigNow;}
double FS47Happenings::BigHeldFor() const{return BigNow?BigNow->Hold.Held:0.;}
bool FS47Happenings::BigCameUp() const{return BigNow&&BigNow->bUp;}
void FS47Happenings::HideBigLook()
{
 if(!BigNow)return;
 // T16-14: its light at SARO's windows goes with it (and what that held of the renderer comes back)
 if(BigNow->Shafts&&BigNow->Shafts->Shown()&&!IsEngineExitRequested()&&!GExitPurge&&!IsGarbageCollecting()){BigNow->Shafts->Hide();BigNow->Shafts->SetAir(0,FVector::ZeroVector,FLinearColor::White,true);}
 BigNow->bShaftWay=false;BigNow->bShaftIn=false;BigNow->ShaftInAt=-1;
 // FX-LIFT-SKY-20261125: its glows and dust go with it
 if(!IsEngineExitRequested()&&!GExitPurge&&!IsGarbageCollecting())
 {
  if(BigNow->Lift)BigNow->Lift->Hide();
  if(UNiagaraComponent* D=BigNow->LiftDust.Get())if(D->IsActive())D->DeactivateImmediate();
  if(BigNow->Body)BigNow->Body->Hide(); // UFO-BODIES-20261203
 }
 if(!BigNow->bShown)return;
 BigNow->bShown=false;
 if(IsEngineExitRequested()||GExitPurge||IsGarbageCollecting())return;
 for(const TWeakObjectPtr<UStaticMeshComponent>& C:BigNow->Planes)if(UStaticMeshComponent* P=C.Get())P->SetVisibility(false);
 for(UPointLightComponent* L:{BigNow->FootLight.Get(),BigNow->UpLight.Get()})if(L){L->SetIntensity(0);L->SetVisibility(false);}
}
// One set of soft parts and two lights for every area, placed each frame at the place in the area the player is in (WorldOf): never
// a copy left in another area, and nothing built per area (before 9 November one prop was built in road and another in diner).
void FS47Happenings::DrawBig(double Age,const FVector& Ground,bool bHere)
{
 using namespace S47Big;
 FBigNow& B=BigState();
 AS47Web* W=M&&M->Web?M->Web.Get():nullptr;
 if(!bHere||!IsValid(W)||!W->IsLoaded()||IsEngineExitRequested()||IsGarbageCollecting()||Age<Flick||Age>=ClimaxEnd+8){HideBigLook();return;}
 if(B.Web.Get()!=W){B.Planes.Reset();B.Mids.Reset();B.Roles.Reset();B.FootLight.Reset();B.UpLight.Reset();B.Web=W;B.bShown=false;B.Lift.Reset();B.LiftDust.Reset();B.bLiftDustTried=false;}
 const double T=(Age-Climax)/(ClimaxEnd-Climax);
 const double Pre=Smooth(Flick,HoldAt,Age)*(1-Smooth(Climax,ClimaxEnd,Age));
 const FVector EyeAt=Eye();
 const int32 Var=FMath::Clamp(BigVar,0,2);
 TArray<S47BigLook::FSprite> Spr;S47BigLook::FLamps L;
 S47BigLook::Layout(Var,T,Pre,M->T,S47Big::Level(Ground-EyeAt),Spr,L);
 // BIGNIGHT-CONTOUR-20261204: the formation over the outline, while it holds and withdraws (none otherwise: as before)
 if(S47BigContour::Up(B.Contour))S47BigContour::Sprites(B.Contour,B.ContourAt,B.ContourAlong,Ground+FVector(0,160,0),M->T,Ground,Spr);
 const int32 Want=FMath::Min(Spr.Num(),S47BigLook::MostSprites);
 if(B.Planes.Num()<Want)
 {
  auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_WebGlow.M_WebGlow"));
  auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
  if(!Mat||!Plane){UE_LOG(LogS47BigNight,Warning,TEXT("S47: big night: no glow material or plane to draw it with"));HideBigLook();return;}
  while(B.Planes.Num()<Want)
  {
   auto* C=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(TEXT("S47BigGlow"))));
   C->SetupAttachment(W->GetRootComponent());C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Plane);
   auto* Mid=UMaterialInstanceDynamic::Create(Mat,W);Mid->SetScalarParameterValue(TEXT("Brightness"),0.f);C->SetMaterial(0,Mid);
   C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);
   C->SetCastShadow(false);C->bAffectDistanceFieldLighting=false;C->bVisibleInReflectionCaptures=false;C->bVisibleInRealTimeSkyCaptures=false;
   C->SetVisibility(false);C->RegisterComponent();
   B.Planes.Add(C);B.Mids.Add(Mid);
  }
  UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: %d soft parts to draw it with, in %s"),B.Planes.Num(),*W->Area());
 }
 for(TWeakObjectPtr<UPointLightComponent>* Slot:{&B.FootLight,&B.UpLight})if(!Slot->IsValid())
 {
  auto* Lc=NewObject<UPointLightComponent>(W,MakeUniqueObjectName(W,UPointLightComponent::StaticClass(),FName(TEXT("S47BigGlowLamp"))));
  Lc->SetupAttachment(W->GetRootComponent());Lc->SetMobility(EComponentMobility::Movable);Lc->SetIntensityUnits(ELightUnits::Lumens);Lc->SetIntensity(0);
  Lc->SetAttenuationRadius(Slot==&B.FootLight?250000.f:150000.f);Lc->SetCastShadows(false);Lc->SetVolumetricScatteringIntensity(Slot==&B.FootLight?.35f:.2f);
  Lc->SetVisibility(false);Lc->RegisterComponent();*Slot=Lc;
 }
 B.bShown=true;
 const float K=FMath::Max(0.f,S47BigLook::CvGlow.GetValueOnGameThread());
 const FVector EyeUE=S47Three::ToUE(EyeAt);
 if(B.Roles.Num()!=B.Planes.Num())B.Roles.SetNumZeroed(B.Planes.Num());
 for(int32 I=0;I<B.Planes.Num();++I)
 {
  B.Roles[I]=0;
  UStaticMeshComponent* C=B.Planes[I].Get();UMaterialInstanceDynamic* Mid=B.Mids.IsValidIndex(I)?B.Mids[I].Get():nullptr;
  if(!C||!Mid)continue;
  if(I>=Want||K<=0||Spr[I].Bright<=1e-4){C->SetVisibility(false);continue;}
  const S47BigLook::FSprite& S=Spr[I];
  const FVector At=Ground+S.At,AtUE=S47Three::ToUE(At);
  FVector ToEye=(EyeUE-AtUE).GetSafeNormal();if(ToEye.IsNearlyZero())ToEye=FVector::ForwardVector;
  FMatrix R;
  if(S.Axis.IsNearlyZero())R=FMath::Abs(ToEye.Z)>.999?FRotationMatrix::MakeFromZ(ToEye):FRotationMatrix::MakeFromZX(ToEye,FVector::UpVector);
  else{const FVector Ax=S47Three::DirToUE(S.Axis).GetSafeNormal();R=FMath::Abs(FVector::DotProduct(Ax,ToEye))>.999?FRotationMatrix::MakeFromX(Ax):FRotationMatrix::MakeFromXZ(Ax,ToEye);}
  // The engine's plane is a metre square across its local x and y, its face along z: x along the long way.
  C->SetWorldLocationAndRotation(AtUE,R.Rotator());C->SetWorldScale3D(FVector(S.H,S.W,1));
  // A little of the sky lights' twinkle and colour (FS47SkyGlint), less on the big glows, so it is never quite still.
  const double Elev=FMath::Atan2(At.Y-EyeAt.Y,FMath::Max(1.,FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(EyeAt.X,EyeAt.Z))));
  const FVector G=FMath::Lerp(FVector::OneVector,FS47SkyGlint::Gains(M->T,S.Id,Elev),S.Role==S47BigLook::Horizon||S.Role==S47BigLook::Sky?.25:.5);
  Mid->SetVectorParameterValue(TEXT("Color"),FLinearColor(float(S.Colour.R*G.X),float(S.Colour.G*G.Y),float(S.Colour.B*G.Z),1.f));
  Mid->SetScalarParameterValue(TEXT("Brightness"),float(S.Bright*K));
  C->SetVisibility(true);
  B.Roles[I]=S.Role;
 }
 // The ground under it and the land round it lit: the light's own colour, unsteady.
 const float LK=FMath::Max(0.f,S47BigLook::CvLamp.GetValueOnGameThread());
 const double Flick2=.85+.15*FMath::Sin(M->T*9.1)*FMath::Sin(M->T*3.7);
 const FLinearColor Col=Var==2?S47Three::Hex(0xfff0d2):S47Three::Hex(0xdfe8ff);
 const float FootLm=Var==1?120000000.f:Var==0?80000000.f:30000000.f;
 if(UPointLightComponent* Lc=B.FootLight.Get()){Lc->SetWorldLocation(S47Three::ToUE(Ground+FVector(0,30,0)));Lc->SetLightColor(Col);Lc->SetIntensity(float(FootLm*FMath::Clamp(L.FootK,0.,1.5)*Flick2*LK));Lc->SetVisibility(L.FootK>.001);}
 if(UPointLightComponent* Lc=B.UpLight.Get()){Lc->SetWorldLocation(S47Three::ToUE(Ground+L.UpAt));Lc->SetLightColor(Col);Lc->SetIntensity(float(20000000.f*FMath::Clamp(L.UpK,0.,1.)*Flick2*LK));Lc->SetVisibility(L.UpK>.001);}
 // UFO-BODIES-20261203 (s47.craft.Bodies 1): the fall's head (variant 1) leads with a dark body, its glow at the belly, along the way
 // it comes; the rising lights (variant 2) go up under one, thirty metres over their middle. The shaft (variant 0) has none. The
 // sprites, lamps, times and the eyes' wait are as before. 0: no body.
 {
  const S47BigLook::FSprite* Head=nullptr;bool bPoints=false;
  for(const S47BigLook::FSprite& S:Spr){if(!Head&&S.Role==S47BigLook::Head)Head=&S;bPoints|=S.Role==S47BigLook::Point;}
  if(S47CraftBody::On()&&K>0&&((Var==1&&Head)||(Var==2&&bPoints)))
  {
   if(!B.Body)B.Body=MakeShared<FS47CraftBody>();
   FS47CraftBody::FFrame Bf;Bf.SizeM=40;Bf.Seconds=M->T;Bf.Lamp=Var==2?S47Three::Hex(0xfff0d2):S47Three::Hex(0xdfe8ff);
   FVector Fwd(1,0,0);
   // (the lights it must keep clear of: the head's bright 30 m core, or every rising point at its sprite's half width; the faint
   // 130 m tint round the head is air, not a light)
   if(Var==1)
   {
    Bf.CentreUE=S47Three::ToUE(Ground+Head->At);
    if(!Head->Axis.IsNearlyZero())Fwd=-Head->Axis;else for(const S47BigLook::FSprite& S:Spr)if(S.Role==S47BigLook::Trail){Fwd=-S.Axis;break;}
    Bf.BankDeg=8;
    for(const S47BigLook::FSprite& S:Spr)if(S.Role==S47BigLook::Head&&S.W<=60)Bf.Lights.Add(FVector4(S47Three::ToUE(Ground+S.At),FMath::Max(S.W,S.H)*50.));
   }
   else
   {
    Bf.CentreUE=S47Three::ToUE(Ground+L.UpAt);
    for(const S47BigLook::FSprite& S:Spr)if(S.Role==S47BigLook::Point)Bf.Lights.Add(FVector4(S47Three::ToUE(Ground+S.At),FMath::Max(S.W,S.H)*50.));
   }
   Bf.ClearM=1.;
   Bf.ForwardUE=S47Three::DirToUE(Fwd);
   B.Body->Show(W,uint32(BigVar*7919+BigNight*31+BigSerial),Bf);
  }
  else if(B.Body)B.Body->Hide();
 }
 // FX-LIFT-SKY-20261125 (s47.fx.BigNightLift; 0 exactly as before): the drone lights' look on its bright parts. Its soft planes stay (they
 // are the shaft and the glow over the horizon); a glow on each head, point, foot and flash (at most twelve), sized from the part; within
 // 300 m of its foot a lamp with volumetric scattering (the fog asked to reach it), within 900 m its dust (NS_S47_Smoke).
 if(S47FxLift::BigNightLiftOn()&&K>0)
 {
  if(!B.Lift)B.Lift=MakeShared<FS47FxGlowPool>();
  const bool bLowFx=W->GetGraphicsSettings().Effects==0,bCalm=M->Flow&&M->Flow->bCalmFlash;
  const double FootDist=FVector::Dist(S47Three::ToUE(Ground),EyeUE)/100.;
  if(B.Lift->Build(W,S47FxLift::MaxGlows,1,TEXT("S47BigGlowFx")))
  {
   B.Lift->Begin();
   int32 Slot=0;bool bLamp=false;
   for(const S47BigLook::FSprite& S:Spr)
   {
    if(Slot>=B.Lift->Num())break;
    if(S.Bright<=1e-3||(S.Role!=S47BigLook::Head&&S.Role!=S47BigLook::Point&&S.Role!=S47BigLook::Foot&&S.Role!=S47BigLook::Flash&&!S47BigContour::Core(S)))continue;
    const FVector AtUE=S47Three::ToUE(Ground+S.At);
    const double Dist=FVector::Dist(AtUE,EyeUE)/100.;
    S47FxLift::FGlow G;
    G.SizeCm=FMath::Min(S.W,S.H)*100.*.45;
    G.Brightness=FMath::Clamp(S.Bright*K*.6,0.,1.6);
    G.Rays=S.Role==S47BigLook::Head||S.Role==S47BigLook::Point||S47BigContour::Core(S)?3.:0.;
    G.Motes=Dist<S47FxLift::MotesM?8.:0.;
    // the foot's lamp: one, by the ground it lights (its candela many times a sky light's: this is the massive light)
    const double LampK=!bLamp&&S.Role==S47BigLook::Foot?20.*S47FxLift::NearK(FootDist)*FMath::Clamp(L.FootK,0.,1.):0.;
    bLamp|=LampK>0;
    B.Lift->Put(Slot++,AtUE,S.Colour,G,S.Id*1.7+(bCalm?0.:M->T*.35),Dist,LampK,bLowFx,bCalm);
   }
   B.Lift->End();
  }
  if(!B.bLiftDustTried){B.bLiftDustTried=true;B.LiftDust=S47FxPass::Make(W,W->GetRootComponent(),S47FxPass::Smoke,TEXT("S47BigFootDust"));}
  if(UNiagaraComponent* D=B.LiftDust.Get())
  {
   const S47FxPass::FSmoke Sm=S47FxLift::BigDust(1.-FMath::Clamp((FootDist-500.)/400.,0.,1.),L.FootK,S47FxPass::Tier(M),Col);
   if(Sm.Rate>.01f){D->SetWorldLocation(S47Three::ToUE(Ground+FVector(0,2,0)));S47FxPass::Apply(D,S47FxPass::SmokeFrame(Sm));if(!D->IsActive())D->Activate(true);}
   else if(D->IsActive())D->DeactivateImmediate();
  }
 }
 else
 {
  if(B.Lift)B.Lift->Hide();
  if(UNiagaraComponent* D=B.LiftDust.Get())if(D->IsActive())D->DeactivateImmediate();
 }
 // T16-14 (s47.look.OutsideShafts): seen from inside SARO, the light of it comes in at the windows that face it, near level across the
 // rooms and through their haze, while SARO's own lamps are out under it: the massive light outside (FS47OutsideLight, the 7 November
 // rig) far out that way, with nothing drawn out there, its strength the ground light's own (the horizon's faint glow while it waits
 // for the eyes, which is also which way to look). Its own power runs its own course: the rig puts out no lamp and cuts nothing.
 {
  constexpr double ShaftFar=60;
  const float ShaftK=FS47OutsideLight::OutsideShafts();
  const bool bMine=B.Shafts.IsValid()&&B.Shafts->Shown();
  // (inside SARO, asked twice a second: the station's zones are looked up by name)
  if(ShaftK>0.f&&L.FootK>0.&&(B.ShaftInAt<0||M->T-B.ShaftInAt>=.5||M->T<B.ShaftInAt)){B.ShaftInAt=M->T;B.bShaftIn=S47SaroSave::InStation(M);}
  const bool bIn=ShaftK>0.f&&M->Player&&B.bShaftIn&&(bMine||!FS47OutsideLight::AnyShown());
  const double Way=bIn?FMath::Clamp(L.FootK*(Var==2?.7:1.),0.,1.3)*ShaftK*Flick2:0.;
  const FVector Chest=M->Player?FVector(M->Player->Pos.X,M->Player->FloorY+1.25,M->Player->Pos.Z):FVector::ZeroVector;
  if(Way>.004&&(!B.bShaftWay||FVector::Dist(Chest,B.ShaftFoundAt)>5.)&&M->T>=B.ShaftFind)
  {
   // The windows that face it, nearest its bearing first; a new look no oftener than every two seconds as they walk.
   B.ShaftFind=M->T+2.;
   FVector From;
   if(FS47OutsideLight::FindWayInToward(M,Chest,S47Big::Level(Ground-EyeAt),70.,ShaftFar,From)){B.ShaftFrom=From;B.ShaftFoundAt=Chest;B.bShaftWay=true;}
  }
  if(Way>.004&&B.bShaftWay)
  {
   if(!B.Shafts)B.Shafts=MakeShared<FS47OutsideLight>(M);
   FS47OutsideLight::FFrame Frame;
   Frame.Aim=Chest;Frame.From=B.ShaftFrom;Frame.Color=Col;Frame.Seconds=Age;Frame.bKeepLamps=true;Frame.bNoCore=true;
   // As bright at the glass from out there as the rig is from 20 m (s47.flood.Candelas is for 20).
   Frame.K=Way*FMath::Square(FVector::Dist(B.ShaftFrom,Chest)/20.);
   B.Shafts->Show(Frame);
   B.Shafts->SetAir(FMath::Clamp(L.FootK*4.,0.,1.)*FMath::Min(1.f,ShaftK),Chest-FVector(0,.15,0),FLinearColor(.9f,.9f,.92f),true);
  }
  else if(bMine){B.Shafts->Hide();B.Shafts->SetAir(0,FVector::ZeroVector,FLinearColor::White,true);}
 }
}
void FS47Happenings::QueueBig(int32 Kind,const TArray<FString>& Lines,const FString& Voice,double In,double Within)
{
 if(Lines.IsEmpty())return;
 FBigNow& B=BigState();
 FBigNow::FSay S;S.Kind=Kind;S.Lines=Lines;S.Voice=Voice;S.At=Paced+In;S.Until=S.At+Within;B.Says.Add(S);
}
// Its words go out one at a time, in step with the night and never over a hail or a line of Dale's still being said: the walkie
// (0, Dale's), the CB (1, a stranger's, only in the truck), 1420 (2, a caller, only with the truck's radio on it). What cannot be
// heard where the player is now goes: the morning (his hail or his slip) still has the same news.
void FS47Happenings::SayBig()
{
 if(!BigNow||BigNow->Says.IsEmpty()||!M)return;
 FBigNow& B=*BigNow;
 const FBigNow::FSay S=B.Says[0];
 const auto Drop=[&](const TCHAR* Why){UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: a line let go (%s): %s"),Why,*S.Lines[0].Left(60));B.Says.RemoveAt(0);};
 if(Paced>S.Until){Drop(TEXT("too late"));return;}
 if(Paced<S.At||Paced<B.FreeAt||M->ModalOpen())return;
 FS47FieldRadio* R=M->FieldRadio.IsValid()?M->FieldRadio.Get():nullptr;
 if(R&&(R->Hailing()||R->DaleSpeaking()))return;
 double Secs=0;bool bSaid=false;
 if(S.Kind==0)
 {
  if(!R||!(R->Owned()||(R->OnDesk()&&FS47FieldRadio::InSaroBuilding(M)))){Drop(TEXT("no walkie"));return;}
  bSaid=R->Message(S.Lines[0],true);Secs=4.+S.Lines[0].Len()/15.;
 }
 else if(S.Kind==1)
 {
  if(!CanHearCb()){Drop(TEXT("not at the CB"));return;}
  if(M->CB.IsValid()&&M->CB->bBusy)return;
  bSaid=FS47FieldRadio::CbSay(M,S.Lines,S.Voice);
  for(const FString& Ln:S.Lines)Secs+=S47CB::SecsOf(Ln)+.6;
 }
 else
 {
  if(!(M->CarRadio&&M->CarRadio->Live()&&M->CarRadio->Station==TEXT("caliche")&&M->Radio&&M->Story)){Drop(TEXT("1420 not on"));return;}
  const auto* St=M->Radio->Stations.Find(TEXT("caliche"));
  if(St&&St->IsValid())
  {
   TArray<FS47RadioLine> Ls;Ls.Add(FS47RadioLine(S.Lines[0],S.Voice,TEXT("a caller")));
   if(S.Lines.Num()>1)Ls.Add(FS47RadioLine(S.Lines[1],TEXT("host")));
   bSaid=(*St)->Slot(Ls,M->Story->Clock()).IsValid();
  }
  Secs=16;
 }
 if(!bSaid){B.Says[0].At=Paced+2;return;}
 UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: said on the %s: %s"),S.Kind==0?TEXT("walkie"):S.Kind==1?TEXT("CB"):TEXT("1420"),*S.Lines[0].Left(70));
 // (the shared queue, FS47MessageQueue, shows them one at a time; this only keeps them from all coming in at once)
 B.FreeAt=Paced+FMath::Max(4.,Secs*.6);
 B.Says.RemoveAt(0);
}

// Slept through, or kept from it until five: it happened all the same, and the morning finds what it left. bSlept: the player slept
// through it (Dale's words say so); otherwise they were awake and only felt it, and that is what is kept.
void FS47Happenings::BigUnseen(int32 Night,bool bSlept)
{
 auto* F=M->Freeform.Get();
 const FBigPlan P=BigPlan();
 BigVar=P.Variant;
 // Its own hour on its own night, for the records.
 BigClock=(double(Night)-1.)*86400.+8*3600.+(P.Hour-8.)*3600.;
 if(!BigSite(Night,F->Clock())){BigNight=-1;UE_LOG(LogS47BigNight,Display,TEXT("S47: big night on night %d, and no ground for it"),Night);return;}
 BigNight=Night;
 if(bSlept)BigFollow.Add(TEXT("unseen"));else BigFelt();
 UE_LOG(LogS47BigNight,Display,TEXT("S47: big night %s on night %d (%s): the morning finds what it left"),bSlept?TEXT("slept through"):TEXT("kept off until five"),Night,BigVariantName(BigVar));
 M->RequestAutosave();
}
// Felt and not seen: the lights going and the note, under a key of its own (a lead for the visitors' case, not Caliche's outage).
void FS47Happenings::BigFelt()
{
 auto* F=M->Freeform.Get();
 BigFollow.Add(TEXT("felt"));
 const FString Key=FString::Printf(TEXT("big_felt_d%d"),BigNight);
 if(F&&!F->HasFinding(Key))F->RecordEvidence(Key,FString::Printf(TEXT("At %s every light went down and came back, and a low note came up out of the ground for half a minute and stopped all at once."),*S47Big::Clock(BigClock)));
}

// Due at its hour on its night, by the rhythm; past five, it happened without the player. Asked in the night's own rules only, and
// in the first shift too, so that a long first shift or a long sleep never loses it.
void FS47Happenings::StepBigDue()
{
 auto* F=M->Freeform.Get();
 const double Was=BigLastClock;BigLastClock=F->Clock();
 // CHAIN-4-20261109: after the last round, or while one is on, nothing more to plan.
 if(BigNight!=0&&(BigAhead()<0||BigLive()))return;
 // A developer run (the scenario tests among them) has none of its own unless F10's natural line asks: the tests built on other
 // nights stay as they were. A real game, and -S47NormalJourney, have it.
 if(M->Flow&&M->Flow->bDevRun&&!bBigDevNatural)return;
 // CHAIN-4: the round that came waits out its three days after (1420 talks of it to the third); one that never could, at once.
 if(BigNight!=0){if(BigNight>0&&F->Day()<=BigNight+BigDaysAfterFor(BigRound,BigNight))return;BigNextRound();} // TOM-1127-23: short of the next fixed night
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 // TOM-1127-23: the first time this session asks about a round, whether it came in after that round's fixed night (an older save
 // from the old windows): then that round keeps its old window, so nothing is had as slept through that this game never planned.
 if(BigRound>0&&BigFixedAsked!=BigRound)
 {
  BigFixedAsked=BigRound;
  BigFixedLate=BigFixedOn()&&Night>BigFixedNight(BigRound)?BigRound:-1;
  if(BigFixedLate>=0)UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: round %d's night %d (s47.story.BigNightFixed) is past at night %d with the round still to come: an older game, its old window kept"),BigRound,BigFixedNight(BigRound),Night);
 }
 const FBigPlan P=BigPlan();
 const double H=HourOfNight(F->Clock());
 // Seen in this game before its night is over: from now on it cannot be lost, only slept through.
 if(Night<P.Night){bBigSawNight=true;return;}
 // The clock went on a long way at once: a rest, a wait or a trip. Over its night, it was slept through.
 const bool bJump=Was>0&&F->Clock()-Was>1800;
 if(Night>P.Night)
 {
  if(bBigSawNight)BigUnseen(P.Night,true);
  else{BigNight=-1;UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: this game came in after its night %d; not made up for"),P.Night);}
  return;
 }
 if(!bBigSawNight){bBigSawNight=true;UE_LOG(LogS47BigNight,Display,TEXT("S47: big night tonight, night %d, from %s, %s"),P.Night,*S47Hap::ClockText(FMath::Fmod(P.Hour,24.)*3600.),BigVariantName(P.Variant));}
 // Woken on its night (FS47FreeformDirector::DrawForNight) after one: it comes soon after the waking, not at an hour slept through again.
 if(bJump&&H>=25.&&H<28.5){BigSoon=FMath::Max(26.05,H+.04);UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: awake at %s on its night, so it comes soon"),*S47Hap::ClockText(F->Clock()));}
 if(bJump)bBigSlept=true;else if(H>=25.)bBigSlept=false;
 if(H>=BigCloseHour){BigUnseen(P.Night,bBigSlept);return;}
 double From=P.Hour;if(BigSoon>0)From=FMath::Min(From,BigSoon);
 if(S47Big::StoryWindow(From))From=26.67;
 // (CRIT6-20261109: nor on top of a director script; it waits for the script's end)
 if(H<From||S47Big::StoryWindow(H)||Paced<BigTry||!Now.Id.IsEmpty()||M->ModalOpen()||F->InTutorial()||FS47ScriptPlayer::Busy(M)||FS47WeekCase::Holds(M))return;
 // Late in the night the rhythm's rest no longer holds it back, but nothing else on the ground and nobody being taken.
 if(H>=28.5)
 {
  const bool bBusy=(M->Rhythm&&!M->Rhythm->ReadNow().Busy.IsNone())||(F->Taken&&F->Taken->Busy())||(F->Director&&F->Director->Busy())||FS47WeekCase::Holds(M);
  if(bBusy){BigTry=Paced+5;return;}
 }
 BigTry=Paced+5;
 FString Why;
 if(StartEvent(TEXT("big_night"),FString(),false,Why))return;
 Refused(TEXT("big_night"),Why);
}

// ---------------------------------------------------------------- the day after
void FS47Happenings::StepBigAfter()
{
 // Its words from the night itself, one at a time, during it and just after (BIGNIGHT-SEEN-20261109).
 SayBig();
 StepAftermath(); // TOM-1127-22 (s47.spine.Week1b)
 if(BigNight<=0||!M||!M->Freeform||BigLive())return;
 auto* F=M->Freeform.Get();
 // Cut short by a Continue before its records: it was felt at least.
 if(!BigFollow.Contains(TEXT("seen"))&&!BigFollow.Contains(TEXT("felt"))&&!BigFollow.Contains(TEXT("unseen")))BigFelt();
 const int32 Day=F->Day();
 const double Hour=S47Hap::HourOf(F->Clock());
 const double NightH=HourOfNight(F->Clock());
 const bool bSaro=M->Web&&M->Web->Area()==TEXT("saro");
 const bool bMorning=Day==BigNight+1;
 const S47Big::FWords& W=S47Big::Words[FMath::Clamp(BigVar,0,2)];
 // Dale's lines, one at a time, as he says them.
 if(!BigDaleLines.IsEmpty()&&Paced>=BigDaleIn&&M->FieldRadio.IsValid()&&!M->ModalOpen())
 {
  // CRIT9-20261109: not over his own voice or a hail, and the set's own reading time before the next line.
  if(M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing())BigDaleIn=Paced+.5;
  else if(const FString Line=BigDaleLines[0];M->FieldRadio->Message(Line)){BigDaleLines.RemoveAt(0);BigDaleIn=Paced+FMath::Clamp(3.+double(Line.Len()-6)/18.,6.,11.)+.5;}
  else BigDaleIn=Paced+3;
 }
 if(Paced<BigFollowTry)return;
 BigFollowTry=Paced+2;
 // LOOP-WEEK1-20261120: a take begun and cut short by a Continue before the printer ran still prints; a frame of it is noted
 BigOutcomes();
 // The array where it went: found there on the first visit to SARO before the evening after, if nobody saw it turn.
 if(!BigFollow.Contains(TEXT("array")))
 {
  if(Day>BigNight+1||(bMorning&&Hour>=19&&Hour<24)){BigFollow.Add(TEXT("array"));UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: the array was never looked at by the evening after"));}
  else if(bSaro&&M->Web->DishCount()>0&&M->Web->IsLoaded()){BigTurnArray(true);BigRecordArray(false);}
 }
 // Dale, from half past eight the morning after: a hail on the walkie; his slip by the phone if nobody answers or has the set.
 if(bMorning&&!BigFollow.Contains(TEXT("dale"))&&!BigFollow.Contains(TEXT("slip")))
 {
  const FString Place=BigSpoken();
  if(Hour>=8.5&&Hour<18&&!BigFollow.Contains(TEXT("hail"))&&!BigFollow.Contains(TEXT("missed"))&&M->FieldRadio.IsValid()&&M->FieldRadio->Owned()&&!M->ModalOpen())
  {
   const TWeakPtr<uint8> Guard=Alive;
   FS47FieldRadio::FHail Words{S47Big::HailFirst,S47Big::HailAgain,S47Big::HailGiveUp};
   const bool bSlept=BigFollow.Contains(TEXT("unseen"));
   if(M->FieldRadio->Hail(Words,[this,Guard,Place,bSlept]
    {
     if(!Guard.IsValid())return;
     const S47Big::FWords& Wd=S47Big::Words[FMath::Clamp(BigVar,0,2)];
     BigDaleLines.Reset();
     BigDaleLines.Add(S47Big::Dale(S47Big::Put(S47Big::DaleFor(BigRound,bSlept?S47Big::DSlept:S47Big::DFirst),Place,FString(),FString(),BigAz,BigEl)));
     BigDaleLines.Add(S47Big::Dale(S47Big::Put(Wd.DaleLine,Place)));
     BigDaleLines.Add(S47Big::Dale(S47Big::DaleFor(BigRound,S47Big::DLast)));
     BigDaleIn=Paced+1.5;
     BigFollow.Add(TEXT("dale"));
     if(FSite* S=SiteOf(TEXT("bigmark")))S->bKnown=true;
     UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: Dale on the walkie, answered"));
     if(M)M->RequestAutosave();
    },[this,Guard]{if(Guard.IsValid()){BigFollow.Remove(TEXT("hail"));BigFollow.Add(TEXT("missed"));UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: Dale's hail not answered: his slip by the phone"));}}))
   {BigFollow.Add(TEXT("hail"));UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: Dale hails on the walkie"));}
   else if(Hour>=10.5){BigFollow.Add(TEXT("missed"));UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: the walkie would not take Dale's hail (another channel, or left out): his slip by the phone"));}
  }
  // No set, or no answer: the slip, read at the station indoors.
  const bool bNoSet=!M->FieldRadio.IsValid()||!M->FieldRadio->Owned();
  if((bNoSet||BigFollow.Contains(TEXT("missed")))&&Hour>=8.5&&bSaro&&!Outdoors()&&!M->ModalOpen()&&M->UI)
  {
   M->UI->Toast(S47Big::Put(S47Big::DaleFor(BigRound,S47Big::DSlip),Place,FString(),FString(),BigAz,BigEl),11);
   BigFollow.Add(TEXT("slip"));
   if(FSite* S=SiteOf(TEXT("bigmark")))S->bKnown=true;
   UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: Dale's slip by the phone read"));
   M->RequestAutosave();
  }
 }
 // 1420, in the program's own turn with the truck's radio on it: Freeform's 1420 is on the air from midnight to four, so the nights
 // after (from the next one to the third).
 const bool bListeningCaliche=(M->CarRadio&&M->CarRadio->Live()&&M->CarRadio->Station==TEXT("caliche"))
  ||(M->Radio&&M->Radio->Receivers.ContainsByPredicate([](const TSharedPtr<FS47Receiver>& R){return R&&R->Live()&&R->Station==TEXT("caliche");}));
 if(!BigFollow.Contains(TEXT("radio"))&&Day>BigNight&&Day<=BigNight+3&&bListeningCaliche&&M->Radio&&M->Story)
 {
  const auto* St=M->Radio->Stations.Find(TEXT("caliche"));
  if(St&&St->IsValid())
  {
   TArray<FS47RadioLine> Lines;
   Lines.Add(FS47RadioLine(S47Big::Put(W.Caller,BigSpoken()),FString(W.Voice),TEXT("a caller")));
   Lines.Add(FS47RadioLine(FString(W.Earl),TEXT("host")));
   if((*St)->Slot(Lines,M->Story->Clock()))
   {
    BigFollow.Add(TEXT("radio"));
    if(FSite* S=SiteOf(TEXT("bigmark")))S->bKnown=true;
    UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: 1420 has a caller about it"));
    M->RequestAutosave();
   }
  }
 }
 // The CB the evening after, from someone out on the road that night.
 if(!BigFollow.Contains(TEXT("cb"))&&bMorning&&NightH>=20&&NightH<23&&Now.Id.IsEmpty()&&Uneasy.I<0&&(CanHearCb()||(M->FieldRadio.IsValid()&&M->FieldRadio->Owned())))
 {
  const FString Place=BigSpoken();
  Tip({S47Big::Put(W.Cb,Place)},BigVar==2?TEXT("old"):TEXT("man"),S47Big::Put(W.Passed,Place));
  BigFollow.Add(TEXT("cb"));
  UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: talked of on the CB the evening after"));
  M->RequestAutosave();
 }
}
void FS47Happenings::DevBigNatural()
{
 if(BigLive())EndEvent(false);
 EndBigEffects();
 ResetBig();bBigDevNatural=true;
}
bool FS47Happenings::DevBigSlept(const FString& Variant,FString& Why)
{
 auto* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()){Why=TEXT("Freeform only");return false;}
 if(BigLive())EndEvent(false);
 const int32 V=BigVariantOf(Variant);
 const int32 WasVar=BigVar;
 BigVar=V>=0?V:BigPlan().Variant;
 BigFollow.Reset();BigDaleLines.Reset();
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 BigClock=F->Clock();
 if(!BigSite(Night,BigClock)){BigVar=WasVar;Why=TEXT("no open ground for it from here");return false;}
 BigNight=Night;bBigSawNight=true;BigFollow.Add(TEXT("unseen"));BigFollow.Add(TEXT("forced"));
 UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: F10, slept through on night %d (%s)"),Night,BigVariantName(BigVar));
 return true;
}
void FS47Happenings::DevBigMorning()
{
 if(BigNight<=0||!M||!M->Freeform)return;
 // As the morning after would find it: what has not come yet comes at the next look.
 BigFollow.Remove(TEXT("hail"));BigFollow.Remove(TEXT("missed"));BigFollowTry=0;
 if(M->FieldRadio.IsValid()&&!M->FieldRadio->Owned())M->FieldRadio->TestOwn();
}

// ---------------------------------------------------------------- the mark, looked at
void FS47Happenings::UseBig()
{
 FSite* S=SiteOf(TEXT("bigmark"));if(!S||!M->UI||!M->Freeform)return;
 auto* F=M->Freeform.Get();
 const int32 V=FMath::Max(0,BigVariantOf(S->Variant));
 const S47Big::FWords& W=S47Big::Words[V];
 // TOM-1127-22 (s47.spine.Week1b): missed at the aftermath's dawn, the cattle have been over it: nothing to record, no lead out of it.
 if(S->MissedAt>=0&&S47SpineWeek1::On())
 {
  TArray<S47Kit::FW> Trodden;
  Trodden.Add(S47Kit::Text(S47SpineWeek1::AftermathTrodden()));
  Deed(FString::Printf(TEXT("You walked out to the trodden ground past %s."),*S->Title));
  UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: the mark looked at after it was missed: trodden in"));
  M->UI->Open(S47Kit::Shell(M->UI,W.Title,S47Kit::Col(Trodden),760));
  return;
 }
 const bool bFirst=!S->bFound;S->bFound=true;S->bKnown=true;
 FString Page=W.Mark;
 // The thread out of it: somewhere nobody has told the player of yet.
 if(bFirst&&F->Places)
 {
  const FString Next=F->Places->NextUnknown(S->Night*7+3);
  if(const FS47Places::FDef* D=Next.IsEmpty()?nullptr:FS47Places::Def(Next)){F->Places->Hear(Next);Page+=S47Big::Put(W.Lead,FString(D->Title));}
 }
 TArray<S47Kit::FW> Rows;
 Rows.Add(S47Kit::Text(Page));
 if(GeigerBuilt())Rows.Add(S47Kit::Text(TEXT("COUNTER / Over background all through it, highest in the middle.")));
 const FString Key=FString::Printf(TEXT("lights_trace_bignight_d%d"),S->Night);
 if(!F->HasFinding(Key))F->RecordEvidence(Key,S47Big::Put(W.Found,S->Title));
 {double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);S->Az=S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,S->X,S->Z));S->Spread=3;}
 BigFollow.Add(TEXT("trace"));
 Deed(FString::Printf(TEXT("You walked out to the marked ground past %s."),*S->Title));
 Rows.Add(S47Kit::Small(bFirst?TEXT("Kept as a field record."):TEXT("Already in your field records.")));
 UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: the mark (%s) looked at%s"),*S->Variant,bFirst?TEXT(", first time"):TEXT(""));
 M->UI->Open(S47Kit::Shell(M->UI,W.Title,S47Kit::Col(Rows),760));
 M->RequestAutosave();
}

// ---------------------------------------------------------------- TOM-1127-22 (s47.spine.Week1b, S47SpineWeek1.h): the aftermath
// The night after the first big night (3, or 4 when it came on 3) its marks are the night's lead: a written row points there
// (AftermathRow, TONIGHT/NOW) and they wait (they last a week anyway). Not looked at by that night's dawn, they are missed, as a
// reported place is (S47EventsWait): pencilled "marks, missed" on the map until the next evening, the ground trodden in when the
// player does go (UseBig), and the next morning a slip by the phone at SARO says so.
FString FS47Happenings::AftermathRow(double Clock) const
{
 const FSite* S=SiteOf(TEXT("bigmark"));
 const int32 First=BigHappened();
 if(!S||First<=0||S->Night!=First||!M||!M->Freeform||!M->Freeform->RulesLive()||M->Freeform->InTutorial())return FString();
 if(!S47SpineWeek1::AftermathOpen(S47SpineWeek1::On(),S->Night,FS47FreeformSession::NightOf(Clock),S->bFound,S->MissedAt>=0))return FString();
 return S47SpineWeek1::AftermathRow(S->Title);
}
void FS47Happenings::StepAftermath()
{
 if(!S47SpineWeek1::On()||!M||!M->Freeform||BigRound!=0)return;
 auto* F=M->Freeform.Get();
 if(!F->RulesLive()||F->InTutorial())return;
 FSite* S=SiteOf(TEXT("bigmark"));
 const int32 First=BigHappened();
 if(!S||First<=0||S->Night!=First)return;
 const double Clock=F->Clock();
 if(S->MissedAt<0&&S47SpineWeek1::AftermathMissed(true,S->Night,Clock,S->bFound))
 {
  S->MissedAt=Clock;S->bDone=true;S->Until=Clock+S47EventsWait::MissedKeepS;
  UE_LOG(LogS47BigNight,Display,TEXT("S47: spine night %d: the big night's marks at %s not looked at by dawn: missed, trodden in"),S47SpineWeek1::AftermathNight(S->Night),*S->Title);
  M->RequestAutosave();
 }
 // The morning after: the slip by the phone, read at the station indoors, while the marks are still pencilled on the map.
 if(S->MissedAt<0||BigFollow.Contains(TEXT("afterslip"))||Clock>=S->Until||S47Hap::HourOf(Clock)<S47SpineWeek1::SlipHour)return;
 if(!M->UI||M->ModalOpen()||!M->Web||M->Web->Area()!=TEXT("saro")||Outdoors())return;
 // TOM-1127-22 review: after the week case's hook of the day (story day 4), and never over Dale on the set
 if(F->WeekCase&&(F->WeekCase->HookPending()||F->WeekCase->DaleTalking()))return;
 if(!BigDaleLines.IsEmpty()||(M->FieldRadio.IsValid()&&(M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing())))return;
 M->UI->Toast(S47SpineWeek1::AftermathMissSlip(S->Title),11);
 BigFollow.Add(TEXT("afterslip"));
 UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: the slip about the missed marks read"));
 M->RequestAutosave();
}

// ---------------------------------------------------------------- LOOP-WEEK1-20261120: what the player did while it stood
bool FS47Happenings::BigTakeWindow(double Age,bool bTaken,bool bAtSaro)
{
 // From the array's turn (it is on the thing by itself) until the lights come back; once a night; only at the station.
 return bAtSaro&&!bTaken&&FMath::IsFinite(Age)&&Age>=S47Big::Turn&&Age<S47Big::Back;
}
bool FS47Happenings::BigPhotoRole(uint8 Role)
{
 // The shape itself, never the wide glows over the horizon and up the sky (any frame that way would have them).
 namespace L=S47BigLook;
 return Role==L::Shaft||Role==L::Foot||Role==L::Point||Role==L::Trail||Role==L::Head||Role==L::Flash;
}
bool FS47Happenings::BigPhotoClaim(const FString& ClaimId,int32 Night)
{
 if(Night<=0)return false;
 const FString Key=FString::Printf(TEXT("strange.bigglow.n%d"),Night);
 return ClaimId==Key||ClaimId.StartsWith(Key+TEXT("."));
}
bool FS47Happenings::BigTakeOpen() const
{
 if(!S47LoopWeek1::On()||!BigLive()||!BigNow||!M||!IsValid(M->Web.Get()))return false;
 return BigTakeWindow(BigNow->LastAge,BigFollow.Contains(TEXT("rx")),M->Web->Area()==TEXT("saro"));
}
bool FS47Happenings::BigTakeNow(FString& Said)
{
 if(!BigTakeOpen())return false;
 BigFollow.Add(TEXT("rx"));
 if(US47Audio* A=M->Audio.Get())
 {
  // the receiver's relays and its record tone, under the night's own noise
  for(int32 K=0;K<4;++K)A->Beep(K%2?980.f:1320.f,.06f,.08f,.09f*K,TEXT("square"));
  A->Sfx(TEXT("rack_switch"),FS47Sound{.Gain=.6f});
 }
 Said=FString::Printf(TEXT("RECEIVER / RECORDING WHAT THE ARRAY HEARS. Every dish on remote is on %03.0f by itself. The take runs until the lights come back, and its bearing prints with it."),BigAz);
 UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: the receiver keeps a take of it (age %.1f)"),BigNow?BigNow->LastAge:0.);
 if(M)M->RequestAutosave();
 return true;
}
bool FS47Happenings::BigPhotoSubject(FBox& OutBox,TArray<const UPrimitiveComponent*>& OutParts) const
{
 OutBox=FBox(ForceInit);OutParts.Reset();
 if(!S47LoopWeek1::On()||!BigLive()||!BigNow||!BigNow->bShown||!BigNow->bUp)return false;
 if(BigNow->LastAge<S47Big::Climax||BigNow->LastAge>=S47Big::ClimaxEnd)return false;
 for(int32 I=0;I<BigNow->Planes.Num();++I)
 {
  const UStaticMeshComponent* C=BigNow->Planes[I].Get();
  if(!IsValid(C)||!C->IsRegistered()||!C->IsVisible()||!BigNow->Roles.IsValidIndex(I)||!BigPhotoRole(BigNow->Roles[I]))continue;
  OutBox+=C->Bounds.GetBox();OutParts.Add(C);
 }
 return OutBox.IsValid&&OutParts.Num()>0;
}
bool FS47Happenings::BigPhotoKept() const
{
 if(BigFollow.Contains(TEXT("photo")))return true;
 const FS47FreeformDirector* D=M&&M->Freeform?M->Freeform->Director.Get():nullptr;
 if(!D||BigNight<=0)return false;
 for(const FS47FreeformDirector::FPhotoClaim& C:D->PhotoClaims())if(BigPhotoClaim(C.Id,BigNight))return true;
 return false;
}
void FS47Happenings::BigOutcomes()
{
 if(!S47LoopWeek1::On()||!M||!M->Freeform||BigNight<=0)return;
 auto* F=M->Freeform.Get();
 if(!BigFollow.Contains(TEXT("photo"))&&BigPhotoKept())
 {
  BigFollow.Add(TEXT("photo"));
  UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: a frame of it is on the roll (night %d)"),BigNight);
 }
 if(!BigFollow.Contains(TEXT("rx"))||BigFollow.Contains(TEXT("rxslip")))return;
 BigFollow.Add(TEXT("rxslip"));
 const FString Key=FString::Printf(TEXT("big_take_d%d"),BigNight);
 if(!F->HasFinding(Key))
  F->RecordEvidence(Key,FString::Printf(TEXT("At %s the receiver kept a take with every dish on remote turned by itself to about %03.0f degrees, %.0f up: every channel over range for nine seconds, and under it a line that matches no source on the list. On the reel."),*S47Big::Clock(BigClock),BigAz,BigEl));
 // field money for the take, once a night of it, under the week's allowance (EarnSide's own toast says the sum)
 const int32 Paid=F->EarnFieldFor(S47LoopWeek1::BigTakePay,TEXT("array take"),FString::Printf(TEXT("big.n%d"),BigNight),TEXT("take"));
 const bool bSlip=F->Places.IsValid()&&F->Places->BigTakeFix(BigX,BigZ,BigTitle);
 if(M->UI)M->UI->Toast(bSlip?FString(TEXT("RECEIVER / The take is on the reel. Its bearing slip is on the OPS printer, as narrow as the array makes it: the circle on your map is small."))
  :FString(TEXT("RECEIVER / The take is on the reel.")),8);
 UE_LOG(LogS47BigNight,Display,TEXT("S47: big night: the take kept, $%d paid, slip %d"),Paid,bSlip?1:0);
 M->RequestAutosave();
}
FString FS47Happenings::BigSheet(int32 Night) const
{
 if(!S47LoopWeek1::On()||BigNight<=0||Night!=BigNight)return FString();
 return S47LoopWeek1::BigSheetText(BigFollow.Contains(TEXT("rx")),BigPhotoKept(),BigFollow.Contains(TEXT("seen")),BigFollow.Contains(TEXT("unseen")));
}
bool FS47Happenings::BigOutcomeSelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s LOOP-WEEK1 big night: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 {
  // the receiver's window: from the turn to the lights coming back, at SARO, once
  namespace Bg=S47Big;
  const bool bIn=BigTakeWindow(Bg::Turn,false,true)&&BigTakeWindow(Bg::Climax,false,true)&&BigTakeWindow(Bg::Back-.01,false,true);
  const bool bOut=!BigTakeWindow(Bg::Turn-.01,false,true)&&!BigTakeWindow(Bg::Back,false,true)&&!BigTakeWindow(Bg::Climax,true,true)&&!BigTakeWindow(Bg::Climax,false,false)&&!BigTakeWindow(FMath::Sqrt(-1.),false,true);
  Check(bIn&&bOut,TEXT("RECORD keeps a take from the array's turn until the lights come back, at SARO only, once"));
 }
 {
  // the camera: the shape, never the glows; its claim by the night
  namespace L=S47BigLook;
  const bool bRoles=BigPhotoRole(L::Shaft)&&BigPhotoRole(L::Point)&&BigPhotoRole(L::Head)&&BigPhotoRole(L::Flash)&&BigPhotoRole(L::Foot)&&BigPhotoRole(L::Trail)&&!BigPhotoRole(L::Horizon)&&!BigPhotoRole(L::Sky)&&!BigPhotoRole(0);
  const bool bClaim=BigPhotoClaim(TEXT("strange.bigglow.n3"),3)&&!BigPhotoClaim(TEXT("strange.bigglow.n3"),2)&&!BigPhotoClaim(TEXT("strange.bigglow.n31"),3)&&!BigPhotoClaim(TEXT("strange.bigmark.n3"),3)&&!BigPhotoClaim(TEXT("strange.bigglow.n0"),0);
  const bool bPays=FS47FreeformDirector::StrangeGroupOf(TEXT("bigglow_column"))==TEXT("bigglow")&&FS47FreeformDirector::PhotoReward(TEXT("strange.bigglow.n3"),.3)>0;
  Check(bRoles&&bClaim&&bPays,TEXT("a frame of the shape while it stands (not the glow over the horizon) is the night's big light claim, paid at OPS"));
 }
 {
  // what followed survives a Continue: the take, its slip, the frame
  FS47Happenings H(nullptr);H.ResetBig();
  H.BigNight=3;H.BigVar=0;H.BigAz=112;H.BigEl=4;H.BigTitle=TEXT("the dry lake");H.bBigSawNight=true;
  for(const TCHAR* K:{TEXT("rx"),TEXT("rxslip"),TEXT("photo"),TEXT("seen")})H.BigFollow.Add(K);
  FS47Happenings L(nullptr);L.ResetBig();L.LoadBig(H.SaveBig());
  FS47Happenings Old(nullptr);Old.ResetBig();
  {auto O=H.SaveBig();O->RemoveField(TEXT("follow"));Old.LoadBig(O);}
  Check(L.BigHas(TEXT("rx"))&&L.BigHas(TEXT("rxslip"))&&L.BigHas(TEXT("photo"))&&L.BigHas(TEXT("seen"))&&!Old.BigHas(TEXT("rx"))&&!Old.BigHas(TEXT("photo")),
   TEXT("the take, its slip and the frame are saved with what followed; an older save has none of them"));
  // the morning sheet, with the switch as it stands (on by default)
  const FString Sheet=L.BigSheet(3);
  Check(L.BigSheet(2).IsEmpty()&&(S47LoopWeek1::On()?Sheet.Contains(TEXT("take"))&&Sheet.Contains(TEXT("frame")):Sheet.IsEmpty()),TEXT("the morning sheet names the big night's outcome on its own night only"));
 }
 {
  // the four outcomes in words: which it was, and what the other would have given
  const FString Take=S47LoopWeek1::BigSheetText(true,false,true,false),Photo=S47LoopWeek1::BigSheetText(false,true,true,false);
  const FString Both=S47LoopWeek1::BigSheetText(true,true,true,false),Seen=S47LoopWeek1::BigSheetText(false,false,true,false);
  const FString Felt=S47LoopWeek1::BigSheetText(false,false,false,false),Slept=S47LoopWeek1::BigSheetText(false,false,false,true);
  const bool bWhich=Take.Contains(TEXT("kept a take"))&&Take.Contains(TEXT("camera"))&&Photo.Contains(TEXT("frame of it"))&&Photo.Contains(TEXT("The receiver was idle when it peaked."))
   &&Both.Contains(TEXT("Both"))&&Seen.Contains(TEXT("seen with your own eyes"))&&Seen.Contains(TEXT("The receiver was idle when it peaked"))&&Seen.Contains(TEXT("frame"))
   &&Felt.Contains(TEXT("felt"))&&Slept.Contains(TEXT("slept"));
  TArray<FString> All={Take,Photo,Both,Seen,Felt,Slept,S47LoopWeek1::BigPrompt(true),S47LoopWeek1::BigPrompt(false)};
  bool bClean=true;for(const FString& T:All)bClean&=S47Hap::Clean(T)&&!T.Contains(TEXT("47"));
  Check(bWhich&&bClean&&S47Dossier::LintWords(All).IsEmpty(),TEXT("the sheet says which (take, frame, both, seen, felt, slept) and what the other would have given, in plain words"));
 }
 return OK;
}

// ---------------------------------------------------------------- self-test
bool FS47Happenings::BigSelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s big night: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 // The plan: always the second or third night, after two and before four, never in Story's minute, and the three shapes all come.
 {
  int32 Two=0,Three=0,Bad=0,Var[3]={0,0,0};double Lo=99,Hi=0;bool bSame=true;
  for(int32 Seed=1;Seed<=2000;++Seed)
  {
   const FBigPlan P=BigPlanFor(Seed);
   Two+=P.Night==2;Three+=P.Night==3;
   if(P.Night<2||P.Night>3||P.Hour<26.||P.Hour>=28.||(P.Hour>=26.33&&P.Hour<26.67)||P.Variant<0||P.Variant>2)++Bad;
   else ++Var[P.Variant];
   Lo=FMath::Min(Lo,P.Hour);Hi=FMath::Max(Hi,P.Hour);
   const FBigPlan Q=BigPlanFor(Seed);bSame&=Q.Night==P.Night&&Q.Hour==P.Hour&&Q.Variant==P.Variant;
  }
  Check(Bad==0&&Two>700&&Three>700,FString::Printf(TEXT("always night 2 or 3 (%d and %d of 2000 games), none outside"),Two,Three));
  Check(Bad==0&&Lo>=26.&&Hi<28.,FString::Printf(TEXT("always after two and before four: from %s to %s"),*S47Hap::ClockText(FMath::Fmod(Lo,24.)*3600.),*S47Hap::ClockText(FMath::Fmod(Hi,24.)*3600.)));
  Check(Bad==0,TEXT("never between 02:20 and 02:40, where Story's dark minute is"));
  Check(Var[0]>450&&Var[1]>450&&Var[2]>450,FString::Printf(TEXT("all three shapes come: column %d, fall %d, rise %d"),Var[0],Var[1],Var[2]));
  Check(bSame,TEXT("the same seed draws the same night, hour and shape"));
 }
 // LOOP-R4C: it does not come cold. The dogs at 1.1 h before, Dale off the walkie from 0.75 h, the animals at 0.55 h, in that order,
 // all on its night (after eight), and the lead beats what the night drew for them.
 {
  bool bLead=true;
  for(int32 Seed=1;Seed<=200;++Seed)
  {
   const FBigPlan P=BigPlanFor(Seed);
   TMap<FString,double> Pl;Pl.Add(TEXT("dogs_hush"),21.);
   BigLead(Pl,P.Hour);
   const double Dogs=Pl.FindRef(TEXT("dogs_hush")),Animals=Pl.FindRef(TEXT("animals_flee"));
   const double DaleFrom=P.Hour-BigDaleLead;
   bLead&=FMath::IsNearlyEqual(P.Hour-Dogs,1.1,1e-6)&&FMath::IsNearlyEqual(P.Hour-Animals,.55,1e-6)&&Dogs<DaleFrom&&DaleFrom<Animals&&Animals<P.Hour&&Dogs>20.;
   bLead&=!DaleHushAt(DaleFrom-.05,P.Hour)&&DaleHushAt(DaleFrom+.01,P.Hour)&&DaleHushAt(P.Hour,P.Hour)&&!DaleHushAt(29.5,P.Hour);
  }
  Check(bLead,TEXT("the big night's lead: dogs quiet at -1:06, Dale silent from -0:45, the animals at -0:33, then it"));
 }
 // Once: what is saved says it came, and a load does not bring it again.
 {
  FS47Happenings H(nullptr);H.ResetBig();
  H.BigNight=2;H.BigVar=1;H.BigAz=132;H.BigEl=4;H.BigTitle=TEXT("the dry lake");H.BigFollow.Add(TEXT("array"));H.BigFollow.Add(TEXT("hail"));H.bBigSawNight=true;
  const S47J::FObj O=H.SaveBig();
  FS47Happenings L(nullptr);L.ResetBig();L.LoadBig(O);
  Check(L.BigNight==2&&L.BigVar==1&&FMath::IsNearlyEqual(L.BigAz,132.)&&L.BigHas(TEXT("array"))&&!L.BigHas(TEXT("hail"))&&L.bBigSawNight,TEXT("saved once it has come: a load keeps its night, its shape, the bearing and what followed, and lets a hail that was out go"));
  FS47Happenings E(nullptr);E.ResetBig();
  Check(E.SaveBig()==nullptr&&E.BigHappened()==0,TEXT("a game that has not reached it saves nothing of it"));
 }
 // CHAIN-4-20261109: three big nights in a month, one a week for three weeks, in three shapes and at three places.
 // M7-SPREAD-20261113 (M7): and a fourth in week four, nights 23 to 26, in a shape the third was not, at a fourth place.
 {
  int32 Bad=0,Close=0,Same=0,Var1[3]={0,0,0},Var2[3]={0,0,0},Var4[3]={0,0,0},B13=0,Hit=0,Spaced=0;bool bSameSeed=true;
  for(int32 Seed=1;Seed<=2000;++Seed)
  {
   // (TOM-1127-23: the old windows, s47.story.BigNightFixed 0; the fixed nights below)
   const FBigPlan A=BigPlanFor(Seed),B=BigPlanAt(Seed,1,{A.Variant},false);
   FBigPlan C=BigPlanAt(Seed,2,{A.Variant,B.Variant},false);C.Night=BigRoundNight(C.Night,2,B.Night,false);
   FBigPlan Fourth=BigPlanAt(Seed,3,{A.Variant,B.Variant,C.Variant},false);Fourth.Night=BigRoundNight(Fourth.Night,3,C.Night,false);
   // LOOP-R8B-20261117: week two's round on 13 or 14, or its days after reaching them.
   // R8D-20261117 (review): counted, not assumed: the round's night or one of its days after on 13 or 14, and the third round only
   // after those days are over
   B13+=B.Night>=13?1:0;
   bool bHits=false;for(int32 N=B.Night;N<=B.Night+BigDaysAfter;++N)bHits|=N==13||N==14;
   Hit+=bHits?1:0;Spaced+=C.Night>B.Night+BigDaysAfter?1:0;
   for(const FBigPlan& P:{B,C,Fourth})
   {
    // Its window, after two and never in Story's minute; never a Monday (Ward's sheet, FS47FreeformSession::NextReviewDay: 8, 15,
    // 22), the week's case (two nights after the first) or the finale's nights before the assessment (day 30 less three).
    const bool bWindow=(P.Night>=11&&P.Night<=14)||(P.Night>=16&&P.Night<=19)||(P.Night>=23&&P.Night<=26);
    if(!bWindow||P.Hour<26.||P.Hour>=28.||(P.Hour>=26.33&&P.Hour<26.67)||P.Night%7==1||P.Night==FS47WeekCase::CaseNightFor(A.Night)||P.Night>=27)++Bad;
   }
   if(B.Night<11||B.Night>14||C.Night<16||C.Night>19||Fourth.Night<23)++Bad;
   // The days after (1420 to the third) are over before the next.
   if(B.Night<=A.Night+3||C.Night<=B.Night+3||Fourth.Night<=C.Night+3)++Close;
   if(A.Variant==B.Variant||A.Variant==C.Variant||B.Variant==C.Variant||Fourth.Variant==C.Variant)++Same;
   ++Var1[FMath::Clamp(B.Variant,0,2)];++Var2[FMath::Clamp(C.Variant,0,2)];++Var4[FMath::Clamp(Fourth.Variant,0,2)];
   const FBigPlan D=BigPlanAt(Seed,1,{A.Variant},false);bSameSeed&=D.Night==B.Night&&D.Hour==B.Hour&&D.Variant==B.Variant;
  }
  Check(Bad==0&&Close==0&&bSameSeed,TEXT("CHAIN-4: four big nights a month: nights 2 to 3, 11 to 14 (LOOP-R8B), 16 to 19 and 23 to 26 (M7), after two, apart by more than their days after, never on Ward's Monday, the week's case or the finale"));
  Check(Hit==2000&&Spaced==2000&&B13>700&&B13<1300,FString::Printf(TEXT("LOOP-R8B: week two's round comes on night 13 or 14 in %d of 2000 games; it or its days after are on 13 or 14 in %d, and the next round waits them out in %d"),B13,Hit,Spaced));
  // Moved out of the last one's days after, and never out of its window while there is room in it.
  Check(BigRoundNight(16,2,14,false)==18&&BigRoundNight(19,2,14,false)==19&&BigRoundNight(16,2,12,false)==16&&BigRoundNight(12,1,3,false)==12&&BigRoundNight(17,2,0,false)==17&&BigRoundNight(2,0,0,false)==2,TEXT("LOOP-R8B: a round planned inside the last one's days after waits them out, inside its own window"));
  // TOM-1127-23 (s47.story.BigNightFixed 1): rounds 1 to 3 on nights 13, 16 and 25 for every seed, the hour and shape as the old
  // windows draw them; never on a week's case (5, 12, 18, 26; the seed's own CaseNightFor), night 17, Ward's Monday or the finale's
  // nights; each round put by before the next one's night (round 1's days after two, so round 2 can come on 16); never moved.
  {
   int32 BadFixed=0;
   for(int32 Seed=1;Seed<=2000;++Seed)
   {
    const FBigPlan A=BigPlanFor(Seed);
    const FBigPlan Bo=BigPlanAt(Seed,1,{A.Variant},false),Bf=BigPlanAt(Seed,1,{A.Variant},true);
    const FBigPlan Co=BigPlanAt(Seed,2,{A.Variant,Bo.Variant},false),Cf=BigPlanAt(Seed,2,{A.Variant,Bf.Variant},true);
    const FBigPlan Do=BigPlanAt(Seed,3,{A.Variant,Bo.Variant,Co.Variant},false),Df=BigPlanAt(Seed,3,{A.Variant,Bf.Variant,Cf.Variant},true);
    if(Bf.Night!=13||Cf.Night!=16||Df.Night!=25)++BadFixed;
    if(Bf.Hour!=Bo.Hour||Bf.Variant!=Bo.Variant||Cf.Hour!=Co.Hour||Cf.Variant!=Co.Variant||Df.Hour!=Do.Hour||Df.Variant!=Do.Variant)++BadFixed;
    if(BigRoundNight(Bo.Night,1,A.Night,true)!=13||BigRoundNight(Co.Night,2,13,true)!=16||BigRoundNight(Do.Night,3,16,true)!=25||BigRoundNight(A.Night,0,0,true)!=A.Night)++BadFixed;
    for(const FBigPlan& P:{Bf,Cf,Df})
     if(P.Night==5||P.Night==12||P.Night==18||P.Night==26||P.Night==17||P.Night==FS47WeekCase::CaseNightFor(A.Night)||P.Night%7==1||P.Night>=27||P.Hour<26.||P.Hour>=28.)++BadFixed;
    if(A.Night+BigDaysAfterFor(0,A.Night,true)>=13||13+BigDaysAfterFor(1,13,true)>=16||16+BigDaysAfterFor(2,16,true)>=25)++BadFixed;
   }
   const bool bAfter=BigDaysAfterFor(1,13,true)==2&&BigDaysAfterFor(2,16,true)==3&&BigDaysAfterFor(0,3,true)==3&&BigDaysAfterFor(3,25,true)==3&&BigDaysAfterFor(1,13,false)==3&&BigDaysAfterFor(1,14,true)==1;
   Check(BadFixed==0&&bAfter&&BigFixedNight(1)==13&&BigFixedNight(2)==16&&BigFixedNight(3)==25&&BigFixedNight(0)==0,
    FString::Printf(TEXT("TOM-1127-23: s47.story.BigNightFixed: rounds 1 to 3 on nights 13, 16 and 25 (2000 seeds, %d wrong), off the week's cases, night 17, Mondays and the finale; round 1's days after two, so round 2 comes on 16; 0 = the old windows"),BadFixed));
   // In a game: the plan follows the switch; a session that came in after the round's fixed night (an older save) keeps the old window.
   if(BigFixedOn())
   {
    S47J::FObj Had=S47J::New();S47J::Set(Had,TEXT("night"),2);S47J::Set(Had,TEXT("variant"),1);S47J::Set(Had,TEXT("saw"),true);
    FS47Happenings G(nullptr);G.ResetBig();G.LoadBig(Had);G.BigNextRound();
    const int32 Fixed=G.BigPlan().Night;
    G.BigFixedLate=1;const int32 Old=G.BigPlan().Night;
    G.ResetBig();
    // review: a fixed round's night is never calm (FS47NightRhythm::Quiet, so FS47FreeformSession::QuietNight and the rhythm's calm
    // refusals agree), though the seed's raw roll would have made some of them calm; the nights around keep their own roll.
    int32 CalmFixed=0,RawCalm=0;
    // (the seed's raw roll as FS47NightRhythm::RawQuiet draws it: HORROR-MORE-20261130, RawQuietWith with s47.horror.Calm's share)
    const auto Raw=[](int32 Sd,int32 N){return FS47NightRhythm::RawQuietWith(FS47NightRhythm::FewerCalm(),Sd,N);};
    for(int32 Seed=1;Seed<=2000;++Seed)for(int32 R=1;R<BigRounds;++R)
    {
     const int32 N=BigFixedNight(R);
     CalmFixed+=FS47NightRhythm::Quiet(Seed,N)?1:0;
     RawCalm+=Raw(Seed,N)&&!Raw(Seed,N-1)?1:0;
    }
    Check(CalmFixed==0&&RawCalm>0&&FS47NightRhythm::BigFixedNotCalm(13)&&FS47NightRhythm::BigFixedNotCalm(16)&&FS47NightRhythm::BigFixedNotCalm(25)&&!FS47NightRhythm::BigFixedNotCalm(14)&&!FS47NightRhythm::BigFixedNotCalm(2),
     FString::Printf(TEXT("TOM-1127-23 (review): no fixed big night is calm or refused for calm (2000 seeds: %d calm; %d would have been by the roll alone)"),CalmFixed,RawCalm));
    Check(Fixed==13&&Old>=11&&Old<=14&&G.BigFixedLate==-1&&G.BigFixedAsked==-1,FString::Printf(TEXT("TOM-1127-23: in a game round 1 is planned on night 13; an older game already past it keeps its old window (night %d)"),Old));
   }
  }
  Check(Same==0&&Var1[0]>300&&Var1[1]>300&&Var1[2]>300&&Var2[0]>300&&Var2[1]>300&&Var2[2]>300&&Var4[0]>300&&Var4[1]>300&&Var4[2]>300,FString::Printf(TEXT("CHAIN-4: three shapes, never one twice in the first three, the fourth never the third's (week two column %d fall %d rise %d, week three %d %d %d, week four %d %d %d of 2000)"),Var1[0],Var1[1],Var1[2],Var2[0],Var2[1],Var2[2],Var4[0],Var4[1],Var4[2]));
  // The places: from SARO by the seed, the event places' own draw, never one already used.
  FS47EventPlaces E(nullptr);double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
  int32 Missing=0,Twice=0;
  for(int32 Seed=1;Seed<=300;++Seed)
  {
   const FBigPlan A=BigPlanFor(Seed),B=BigPlanAt(Seed,1,{A.Variant});FBigPlan C=BigPlanAt(Seed,2,{A.Variant,B.Variant});C.Night=BigRoundNight(C.Night,2,B.Night);
   const FString P0=S47Big::PlaceFor(E,Seed,A.Night,0,FVector2D(SaroX,SaroZ),{});
   const FString P1=S47Big::PlaceFor(E,Seed,B.Night,1,FVector2D(SaroX,SaroZ),{P0});
   const FString P2=S47Big::PlaceFor(E,Seed,C.Night,2,FVector2D(SaroX,SaroZ),{P0,P1});
   const FBigPlan Fourth=BigPlanAt(Seed,3,{A.Variant,B.Variant,C.Variant});
   const FString P3=S47Big::PlaceFor(E,Seed,Fourth.Night,3,FVector2D(SaroX,SaroZ),{P0,P1,P2});
   Missing+=(P0.IsEmpty()||P1.IsEmpty()||P2.IsEmpty()||P3.IsEmpty())?1:0;Twice+=(P0==P1||P0==P2||P1==P2||P3==P0||P3==P1||P3==P2)?1:0;
  }
  Check(Missing==0&&Twice==0,FString::Printf(TEXT("CHAIN-4: four places, never one twice (300 games: %d without a place, %d with one twice)"),Missing,Twice));
  // LOOP-R11A-20261117: with April's bearing plotted, the fourth round stands at the place it points to (unless a round stood there),
  // the earlier rounds and an unplotted game as drawn; and that place is one the rounds can stand at.
  {
   const FString Mine=FS47SaroKnows::BearingPlace;
   const FS47EventPlace* At=E.Find(Mine);
   bool bMeet=At&&At->Id==Mine&&At->Has(ES47PlaceTrait::Open);
   // BigSite puts the mark 55 m off the place's point, any way round: from SARO it stays in the rounds' own range (PlaceFor, 900 to
   // 3600 m), and on the open land region
   double Near=1e9,Far=0;
   if(At)for(int32 Q=0;Q<72;++Q){const double A=Q*2*UE_DOUBLE_PI/72;const double D=FVector2D::Distance(FVector2D(SaroX,SaroZ),FVector2D(At->X+FMath::Cos(A)*55,At->Z+FMath::Sin(A)*55));Near=FMath::Min(Near,D);Far=FMath::Max(Far,D);}
   bMeet&=Near>=900&&Far<=3600&&At&&At->Region==TEXT("land")&&!At->HasAny(ES47PlaceTrait::Town|ES47PlaceTrait::Saro|ES47PlaceTrait::Indoors|ES47PlaceTrait::Array|ES47PlaceTrait::People|ES47PlaceTrait::Road);
   for(int32 Seed=1;Seed<=60;++Seed)
   {
    const FBigPlan A=BigPlanFor(Seed),Fourth=BigPlanAt(Seed,3,{A.Variant,(A.Variant+1)%3,(A.Variant+2)%3});
    const FString Drawn=S47Big::PlaceFor(E,Seed,Fourth.Night,3,FVector2D(SaroX,SaroZ),{});
    bMeet&=S47Big::RoundPlace(3,true,{},Drawn)==Mine&&S47Big::RoundPlace(3,false,{},Drawn)==Drawn&&S47Big::RoundPlace(2,true,{},Drawn)==Drawn
     &&S47Big::RoundPlace(3,true,{Mine},Drawn)==Drawn&&S47Big::RoundPlace(0,true,{},Drawn)==Drawn;
   }
   Check(bMeet,*FString::Printf(TEXT("LOOP-R11A: with the April bearing plotted, the fourth round stands at its place, %.0f to %.0f m from the station on open land; otherwise, or once a round stood there, as drawn"),Near,Far));
  }
  // An older save that has had the first: it gets the next two, and the first is still the first (the week's case is planned on it).
  S47J::FObj Old=S47J::New();S47J::Set(Old,TEXT("night"),2);S47J::Set(Old,TEXT("variant"),1);S47J::Set(Old,TEXT("saw"),true);S47J::Set(Old,TEXT("title"),FString(TEXT("the dry lake")));S47J::Set(Old,TEXT("place"),FString(TEXT("land:dry_lake")));
  FS47Happenings H(nullptr);H.ResetBig();H.LoadBig(Old);
  const FBigPlan Next=H.BigPlan();
  bool bOld=H.BigRound==0&&H.BigPast.IsEmpty()&&H.BigHappened()==2&&H.BigAhead()==1&&Next.Night>=11&&Next.Night<=14&&Next.Variant!=1;
  H.BigNextRound();
  const FBigPlan After=H.BigPlan();
  bOld&=H.BigRound==1&&H.BigNight==0&&H.BigHappened()==2&&H.BigLatest()==0&&H.BigAhead()==1&&After.Night==Next.Night&&After.Variant==Next.Variant;
  // Its week-two night came: saved and read back, the round and what was put by come with it; then the third, and no more.
  H.BigNight=After.Night;H.BigVar=After.Variant;H.BigTitle=TEXT("the salt lick");H.BigPlace=TEXT("land:salt_lick");
  const FBigPlan Third=H.BigPlan();
  bOld&=H.BigAhead()==2&&Third.Night>=16&&Third.Night<=19&&Third.Variant!=1&&Third.Variant!=After.Variant;
  H.BigNextRound();
  FS47Happenings L(nullptr);L.ResetBig();L.LoadBig(S47J::Read(S47J::Write(H.SaveBig())));
  bOld&=L.BigRound==2&&L.BigPast.Num()==2&&L.BigPast[0].Night==2&&L.BigPast[0].Var==1&&L.BigPast[1].Title==TEXT("the salt lick")&&L.BigHappened()==2&&L.BigPlan().Night==Third.Night&&L.BigPlan().Variant==Third.Variant;
  L.BigNight=Third.Night;L.BigVar=Third.Variant;
  // M7-SPREAD-20261113: then the fourth, nights 23 to 26, not in the third's shape; and no more.
  const FBigPlan Last=L.BigPlan();
  bOld&=L.BigAhead()==3&&L.BigHappened()==2&&L.BigLatest()==Third.Night&&Last.Night>=23&&Last.Night<=26&&Last.Variant!=Third.Variant;
  L.BigNextRound();L.BigNight=Last.Night;L.BigVar=Last.Variant;
  bOld&=L.BigAhead()<0&&L.BigRound==3&&L.BigPast.Num()==3;
  // One that came in after the first's nights (never): the next two all the same.
  S47J::FObj Never=S47J::New();S47J::Set(Never,TEXT("night"),-1);
  FS47Happenings N(nullptr);N.ResetBig();N.LoadBig(Never);
  bOld&=N.BigAhead()==1&&N.BigHappened()==-1;
  N.BigNextRound();bOld&=N.BigHappened()==-1&&N.BigAhead()==1&&N.BigPast[0].Var==-1;
  Check(bOld,TEXT("CHAIN-4: an older save that had the first gets the next three, the second and third in shapes it has not had; the first stays the first; the rounds survive a save"));
 }
 // The rhythm's file has it, after two, on the night system, never a danger.
 {
  FS47RhythmData D;FString Why;FString Text;
  if(FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Director/director.json")))&&FS47Rhythm::Parse(Text,D,Why))
  {
   const FS47RhythmEvent* E=D.Find(TEXT("big_night"));
   Check(E&&E->System==TEXT("night")&&E->Level!=ES47RhythmLevel::Danger&&E->FromDay==2&&E->bGround&&E->Hours==ES47RhythmHours::Window&&E->From>=2&&E->To<=5,TEXT("director.json: on the night system, on the ground, no danger, from day 2, in a window after two"));
  }
  else Lines.Add(TEXT("PASS big night: no director.json beside this build to read"));
 }
 // The words: nothing of Story's far side, no names or brands, nothing that tells the answer, and the numbers never Story's.
 {
  TArray<FString> All;
  for(const S47Big::FWords& W:S47Big::Words)for(const TCHAR* T:{W.Seen,W.DaleLine,W.Caller,W.Earl,W.Cb,W.Passed,W.Title,W.Mark,W.Lead,W.Found})All.Add(T);
  for(const TCHAR* T:{S47Big::DaleFirst,S47Big::DaleSlept,S47Big::DaleLast,S47Big::Slip})All.Add(T);
  // (his hail names him as a call sign does, "SARO, Dale.", as S47FieldRadio's own; Clean keeps "Dale" out of every other line)
  for(const TCHAR* T:{S47Big::HailFirst,S47Big::HailAgain,S47Big::HailGiveUp})All.Add(FString(T).Replace(TEXT("SARO, Dale."),TEXT("SARO.")));
  FString Bad;for(const FString& T:All)if(!S47Hap::Clean(T)&&Bad.Len()<200)Bad+=T.Left(50)+TEXT(" / ");
  Check(Bad.IsEmpty(),TEXT("every line is clean of Story's far side, names and brands ")+Bad);
  Check(FString(S47Big::DaleFirst).StartsWith(TEXT("Herrgott."))&&FString(S47Big::DaleSlept).StartsWith(TEXT("Herrgott."))&&S47Hap::Clean(S47Big::DaleFirst)
   &&S47Big::Dale(S47Big::Put(S47Big::DaleSlept,TEXT("the dry lake"),FString(),FString(),132,4)).Contains(TEXT("DALE: Herrgott.")),
   TEXT("his morning starts \"Herrgott.\" whether the night was seen or slept through, and nothing takes it out"));
  // CRIT6-20261109: Dale never calls the player Reyes (the one who went missing), in any line of his here.
  FString Named;
  for(const TCHAR* T:{S47Big::DaleFirst,S47Big::DaleSlept,S47Big::DaleLast,S47Big::Slip,S47Big::HailFirst,S47Big::HailAgain,S47Big::HailGiveUp})if(FString(T).Contains(TEXT("Reyes")))Named+=FString(T).Left(40)+TEXT(" / ");
  for(const S47Big::FWords& W:S47Big::Words)if(FString(W.DaleLine).Contains(TEXT("Reyes")))Named+=FString(W.DaleLine).Left(40)+TEXT(" / ");
  Check(Named.IsEmpty(),TEXT("CRIT6: no line of Dale's in the big night says Reyes ")+Named);
  bool bNum=true;for(int32 Az=0;Az<360;++Az){const FString S=FString::Printf(TEXT("%03.0f"),S47Hap::Bearing(Az));bNum&=!S.Contains(TEXT("47"));}
  Check(bNum,TEXT("no bearing it gives reads as Story's number"));
  Check(S47Big::ClimaxEnd-S47Big::Tone!=47&&S47Big::Len!=47&&S47Big::Back-S47Big::Flick!=47,TEXT("nothing in it lasts Story's number of seconds"));
 }
 // BIGNIGHT-SEEN-20261109 (Tom, d37): what is drawn is soft light and not a stack of discs; the glow over the horizon stands over the
 // place; its height waits for the eyes, or comes at the latest HoldMost later; and every new line passes the same filters.
 {
  using namespace S47BigLook;
  bool bSoft=true,bCount=true,bShaft=true,bApart=true,bFinite=true;int32 Most=0,PointsSeen=0;
  for(int32 V=0;V<3;++V)for(int32 K=-2;K<=12;++K)
  {
   const double T=K/10.;TArray<FSprite> S;FLamps L;Layout(V,T,K<0?1.:0.,K*.37,FVector(0,0,-1),S,L);
   Most=FMath::Max(Most,S.Num());bCount&=S.Num()<=MostSprites;
   TArray<const FSprite*> Pts;TMap<int32,TArray<const FSprite*>> Shafts;
   for(const FSprite& P:S)
   {
    bFinite&=FMath::IsFinite(P.W)&&FMath::IsFinite(P.H)&&P.W>0&&P.H>0&&!P.At.ContainsNaN()&&FMath::IsFinite(P.Bright)&&P.Bright>=0;
    bSoft&=P.Role>=Horizon&&P.Role<=S47BigLook::Flash;
    if(P.Role==Point){Pts.Add(&P);bSoft&=P.W<=12&&FMath::IsNearlyEqual(P.W,P.H);}
    if(P.Role==Shaft)Shafts.FindOrAdd(P.Id/10).Add(&P);
   }
   for(int32 I=0;I<Pts.Num();++I)for(int32 J=I+1;J<Pts.Num();++J)if(FVector2D::Distance(FVector2D(Pts[I]->At.X,Pts[I]->At.Z),FVector2D(Pts[J]->At.X,Pts[J]->At.Z))<3.)bApart=false;
   if(V==2&&T>=0&&T<.92)PointsSeen=FMath::Max(PointsSeen,Pts.Num());
   for(const auto& It:Shafts)
   {
    const TArray<const FSprite*>& Sg=It.Value;
    for(int32 I=0;I<Sg.Num();++I){bShaft&=Sg[I]->Axis.Equals(FVector(0,1,0));if(I>0){const double Gap=Sg[I]->At.Y-Sg[I-1]->At.Y;bShaft&=Gap>0&&Gap<=.65*Sg[I]->H*.5+1e-6;}}
   }
  }
  Check(bSoft&&bFinite&&bCount,FString::Printf(TEXT("BIGNIGHT-SEEN: drawn only in soft glows, at most %d parts at once (%d at the most), none of them a solid shape"),MostSprites,Most));
  Check(bApart&&PointsSeen==RisePoints,FString::Printf(TEXT("BIGNIGHT-SEEN: the rise is %d small round lights, none of them over another (not a stack of discs)"),PointsSeen));
  Check(bShaft,TEXT("BIGNIGHT-SEEN: every shaft is soft parts along up, each overlapping the next, with no gap or band"));
  bool bDir=true;
  for(int32 V=0;V<3;++V){const FVector O=HorizonOffset(V);bDir&=FVector2D(O.X,O.Z).Size()<.5&&O.Y>0&&O.Y<1000;}
  double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
  const FVector O=HorizonOffset(2);
  for(int32 I=0;I<24;++I)
  {
   const double A=FMath::DegreesToRadians(I*15.+3.),X=SaroX+FMath::Sin(A)*2000.,Z=SaroZ-FMath::Cos(A)*2000.;
   const double Got=S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,X+O.X,Z+O.Z)),Want=S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,X,Z));
   bDir&=FMath::Abs(Got-Want)<1.01||FMath::Abs(Got-Want)>358.9;
  }
  Check(bDir,TEXT("BIGNIGHT-SEEN: the glow over the horizon stands over the place itself, so its bearing from SARO is the place's (the array's) every way round"));
 }
 {
  using namespace S47Big;
  const auto Run=[](double LookFrom,double& At)
  {
   FHold H;double Raw=0,Was=0;At=-1;
   for(int32 I=0;I<2000&&At<0;++I){Raw+=.1;const double Age=StepHold(H,Raw,.1,Raw>=LookFrom&&Was>=Flick);if(Age>=Climax)At=Raw;Was=Age;}
  };
  double Never=0,Always=0,Late=0;Run(1e9,Never);Run(0,Always);Run(50,Late);
  Check(FMath::Abs(Never-(Climax+HoldMost))<1.,FString::Printf(TEXT("BIGNIGHT-SEEN: never looked at, its height comes at the latest %.0f s later (at %.1f s)"),HoldMost,Never));
  Check(Always>0&&Always<Climax+.5,FString::Printf(TEXT("BIGNIGHT-SEEN: looked at as it builds, its height comes on time (at %.1f s)"),Always));
  Check(Late>50+GazeNeed-.2&&Late<50+GazeNeed+1.5,FString::Printf(TEXT("BIGNIGHT-SEEN: looked at from 50 s on, it waits for %.1f s of looking and comes then (at %.1f s)"),GazeNeed,Late));
 }
 {
  // DALE-ROUNDS-20261110: three rounds, three wordings; each keeps the bearing, place, distance and way, and none says what it must not.
  using namespace S47Big;
  bool bFilled=true,bClean=true;FString Why;
  for(int32 K=0;K<DCount;++K)for(int32 Rd=0;Rd<FS47Happenings::BigRounds;++Rd)
  {
   const FString F=Fill(DaleFor(Rd,K),TEXT("the salt lick"),175,TEXT("south"),Miles(2018));
   const FString P=Put(DaleFor(Rd,K),TEXT("the salt lick"),FString(),FString(),175,4);
   const bool bBear=K==DSee||K==DArray?F.Contains(TEXT("one-seven-five")):(K==DFirst||K==DSlept||K==DSlip)?P.Contains(TEXT("175")):true;
   const bool bPlace=K==DSee||K==DNudge||K==DGo?F.Contains(TEXT("the salt lick")):K==DSlip?P.Contains(TEXT("the salt lick")):true;
   const bool bFar=K==DGo?F.Contains(TEXT("a mile and a half")):K==DNudge?F.Contains(TEXT("south")):true;
   bFilled&=bBear&&bPlace&&bFar&&!F.Contains(TEXT("{azwords}"))&&!F.Contains(TEXT("{miles}"))&&!F.Contains(TEXT("{way}"))&&!P.Contains(TEXT("{az}"))&&!P.Contains(TEXT("{el}"))&&!P.Contains(TEXT("{place}"));
   for(const TCHAR* Not:{TEXT("47"),TEXT("1947"),TEXT("8.15"),TEXT("cable"),TEXT("Tom"),TEXT("silhouette"),TEXT("taken"),TEXT("alien"),TEXT("UFO"),TEXT("saucer"),TEXT("Reyes")})if(F.Contains(Not)||P.Contains(Not)){bClean=false;Why=F.Left(40);}
   if(!S47Hap::Clean(F)||S47Hap::Concluding(F)){bClean=false;Why=F.Left(40);}
   if(Rd>0&&FString(DaleFor(Rd,K))==FString(DaleFor(0,K))){bFilled=false;Why=F.Left(40);}
   // LOOP-R11A-20261117: no round says another round's words
   for(int32 Was=1;Was<Rd;++Was)if(FString(DaleFor(Rd,K))==FString(DaleFor(Was,K))){bFilled=false;Why=F.Left(40);}
  }
  bool bFourth=true;for(int32 K=0;K<DCount;++K)bFourth&=FString(DaleFor(3,K))!=FString(DaleFor(2,K))&&FString(DaleFor(9,K))==FString(DaleFor(3,K));
  Check(bFourth,TEXT("LOOP-R11A: the fourth round has its own words for every line on the walkie, never the third's, and later rounds keep the fourth's"));
  Check(bFilled&&bClean&&FString(DaleFor(0,DSee))==FString(DaleSee)&&FString(DaleFor(1,DSee))!=FString(DaleFor(2,DSee))&&FString(DaleFor(0,DSee))!=FString(DaleFor(1,DSee))&&DaleFor(5,DGo)==DaleFor(3,DGo)&&DaleFor(-1,DGo)==DaleGo,
   TEXT("BIG-ROUNDS: round 0 is as it was, rounds 2, 3 and 4 have their own wording for every line on the walkie, all with bearing, place, distance and way filled, none saying what it must not ")+Why);
 }
 {
  using namespace S47Big;
  TArray<FString> All;
  for(const TCHAR* T:{DaleSee,DaleNudge,DaleArray,DaleGo,DaleWard,RadioHost,CbFrom[0],CbFrom[1],AlertBoom,AlertGlow})All.Add(T);
  for(int32 V=0;V<3;++V){All.Add(CbLive[V][0]);All.Add(CbLive[V][1]);All.Add(RadioLive[V]);}
  FString Bad;
  for(const FString& T:All)
  {
   const FString Filled=Fill(*T,TEXT("the salt lick"),175,TEXT("south"),Miles(2018),CbFrom[0]);
   if((!S47Hap::Clean(Filled)||S47Hap::Concluding(Filled)||Filled.Contains(TEXT("Reyes"))||Filled.Contains(TEXT("{")))&&Bad.Len()<200)Bad+=Filled.Left(50)+TEXT(" / ");
  }
  Check(Bad.IsEmpty(),TEXT("BIGNIGHT-SEEN: every new line passes the filters (Story's far side, names, brands, telling the answer, Reyes) ")+Bad);
  bool bSaid=AzWords(175)==TEXT("one-seven-five")&&AzWords(8)==TEXT("zero-zero-eight")&&Miles(1500)==TEXT("about a mile")&&Miles(2018)==TEXT("a mile and a half")&&Miles(3300)==TEXT("about two miles");
  for(int32 Az=0;Az<360;++Az)bSaid&=!AzWords(S47Hap::Bearing(Az)).Contains(TEXT("four-seven"));
  Check(bSaid,TEXT("BIGNIGHT-SEEN: the bearing is said digit by digit (175: one-seven-five), never as Story's number, and the distance in miles"));
 }
 {
  // BIGNIGHT-CONTOUR-20261204 (s47.bignight.Contour): the formation over the outline, in named parts
   Check(BC::Applies(1,1)&&BC::Applies(1,2)&&!BC::Applies(1,0)&&!BC::Applies(1,3)&&BC::Applies(1,0,1)&&!BC::Applies(1,0,0)&&!BC::Applies(1,3,1)&&!BC::Applies(0,0,1)&&BC::Applies(1,1,0)&&!BC::Applies(0,1)&&!BC::Applies(0,2)&&BC::Applies(2,0)&&BC::Applies(2,3)&&BigFixedNight(1)==13&&BigFixedNight(2)==16&&!BC::Up(BC::FAct()),
   TEXT("BIGNIGHT-CONTOUR rounds: 1 on rounds 1 and 2 (nights 13 and 16), round 0 only with ContourFirst 1, not round 3; 2 every round; 0 none (the wait for the eyes as before)"));
  const FVector Feet(100,5,200);
  {
   const TArray<BC::FCand> Cs={{Feet+FVector(0,0,-1500),TEXT("a"),TEXT("a")},{Feet+FVector(1500,0,0),TEXT("b"),TEXT("b")}};
   const FVector Fwd(0,0,-1); // the first is dead ahead, the second 90 degrees off
   Check(BC::PickPrefer(Feet,Fwd,Cs,1)==BC::Pick(Feet,Fwd,Cs)&&BC::PickPrefer(Feet,Fwd,Cs,1)==0&&BC::PickPrefer(Feet,FVector(1,0,-1),Cs,1)==1&&BC::PickPrefer(Feet,FVector(1,0,-1),Cs,0)==0,
    TEXT("BIGNIGHT-CONTOUR-FIRST pick: round 0 prefers the night's place when in the cone, else the old pick"));
  }
  const FVector Near=BC::Keep(Feet,Feet+FVector(400,0,0)),Far=BC::Keep(Feet,Feet+FVector(0,0,-5000)),Mid=BC::Keep(Feet,Feet+FVector(900,0,1200));
  Check(FMath::IsNearlyEqual(BC::Flat(Near-Feet).Size(),BC::MinM,.01)&&FMath::IsNearlyEqual(BC::Flat(Far-Feet).Size(),BC::MaxM,.01)&&FMath::IsNearlyEqual(BC::Flat(Mid-Feet).Size(),1500.,.01)&&Near.X>Feet.X&&Far.Z<Feet.Z,
   TEXT("BIGNIGHT-CONTOUR distance: put 1 to 2 km from the player on the line to the outline, its way kept"));
  const FVector Fwd(0,0,-1);
  TArray<BC::FCand> C;C.Add({Feet+FVector(0,0,1500),TEXT("behind"),FString()});C.Add({Feet+FVector(1200,0,-1200),TEXT("side"),FString()});C.Add({Feet+FVector(-300,0,-1800),TEXT("front"),FString()});
  TArray<BC::FCand> Back;Back.Add(C[0]);
  Check(BC::Pick(Feet,Fwd,C)==2&&BC::Pick(Feet,Fwd,Back)==INDEX_NONE&&BC::Pick(Feet,FVector(1,0,-1),C)==1&&FMath::IsNearlyEqual(BC::Flat(BC::Ahead(Feet,Fwd)-Feet).Size(),BC::AheadM,.01)&&BC::OffView(Feet,Fwd,BC::Ahead(Feet,Fwd))<.01,
   TEXT("BIGNIGHT-CONTOUR pick: the outline nearest the middle of the view within 60 degrees, never one behind; none: straight ahead 1.5 km"));
  TArray<FVector2D> Flatland;for(int32 J=1;J<=40;++J)Flatland.Add(FVector2D(J*50.,0));
  TArray<FVector2D> Ridge=Flatland;Ridge[15].Y=60; // 800 m off, 60 m up
  const double YF=BC::SkyY(1.7,1500,Flatland),YR=BC::SkyY(1.7,1500,Ridge),OverRidge=1.7+(60-1.7)/800.*1500.;
  Check(YF>=BC::UpM&&YF<BC::UpM+2&&FMath::IsNearlyEqual(YR,OverRidge+BC::UpM,.01)&&FMath::IsNearlyEqual(BC::SkyY(1.7,1500,TArray<FVector2D>()),1.7+BC::UpM,1e-6),
   FString::Printf(TEXT("BIGNIGHT-CONTOUR height: %.0f m over the outline as the eye sees it: over flat land just over the ground (%.1f m), behind a ridge over the ridge's line (%.1f m)"),BC::UpM,YF,YR));
  const auto Run=[](double LookFrom,double& OutAt,double& DoneAt)
  {
   BC::FAct A;A.Phase=BC::EPhase::Hold;double T=0,Seen=0;OutAt=DoneAt=-1;
   for(int32 I=0;I<2000&&DoneAt<0;++I){T+=.1;if(T>=LookFrom)Seen+=.1;const BC::EPhase W=A.Phase;BC::Step(A,.1,Seen);if(W==BC::EPhase::Hold&&A.Phase==BC::EPhase::Out)OutAt=T;if(A.Phase==BC::EPhase::Done)DoneAt=T;}
  };
  double O1=0,D1=0,O2=0,D2=0,O3=0,D3=0;Run(0,O1,D1);Run(1e9,O2,D2);Run(12,O3,D3);
  Check(O1>=BC::SeenS-.05&&O1<BC::SeenS+.35&&O3>=12+BC::SeenS-.05&&O3<12+BC::SeenS+.35&&FMath::Abs(O2-BC::WaitS)<.25&&FMath::Abs(D1-O1-BC::OutS)<.25&&D2>O2&&D3>O3,
   FString::Printf(TEXT("BIGNIGHT-CONTOUR hold: looked at from the start it holds %.0f s and withdraws (at %.1f s); looked at from 12 s, %.0f s after (at %.1f s); never: %.0f s (%.1f); withdrawing %.0f s"),BC::SeenS,O1,BC::SeenS,O3,BC::WaitS,O2,BC::OutS));
  TArray<FVector> Base;for(int32 K=0;K<BC::Lights;++K)Base.Add(FVector(1000+(K-BC::Lights/2)*BC::SpacingM,40,-1500));
  const FVector Along(1,0,0),To(3000,160,-3000),Ground(3000,0,-3000);
  BC::FAct A;A.Phase=BC::EPhase::Hold;
  TArray<S47BigLook::FSprite> S0,S1,S2,S3,S4;
  BC::Sprites(A,Base,Along,To,0,Ground,S0);
  A.Held=BC::InS;BC::Sprites(A,Base,Along,To,0,Ground,S1);
  A.Phase=BC::EPhase::Out;A.Out=BC::OutS*.5;BC::Sprites(A,Base,Along,To,0,Ground,S2);
  A.Out=BC::OutS;BC::Sprites(A,Base,Along,To,0,Ground,S3);
  A.Phase=BC::EPhase::Done;BC::Sprites(A,Base,Along,To,0,Ground,S4);
  bool bLine=S1.Num()==2*BC::Lights,bGoes=S2.Num()==2*BC::Lights;double MinX=1e9,MaxX=-1e9;int32 Cores=0;
  for(const S47BigLook::FSprite& S:S1){const FVector P=S.At+Ground;bLine&=FMath::Abs(P.Y-40)<2.5&&FMath::Abs(P.Z+1500)<1e-6&&S.Role==S47BigLook::Contour&&S.Bright>0;MinX=FMath::Min(MinX,P.X);MaxX=FMath::Max(MaxX,P.X);Cores+=BC::Core(S);}
  for(const S47BigLook::FSprite& S:S2)bGoes&=(S.At+Ground).Y>40+BC::RiseM*.3;
  const double Wide=FMath::RadiansToDegrees(FMath::Atan2((BC::Lights-1)*BC::SpacingM,BC::MaxM)),Dot=FMath::RadiansToDegrees(FMath::Atan2(BC::CoreM,BC::MaxM)),Halo=FMath::RadiansToDegrees(FMath::Atan2(BC::HaloM,BC::MaxM));
  Check(S0.Num()==0&&bLine&&Cores==BC::Lights&&MaxX-MinX>=(BC::Lights-1)*BC::SpacingM-1&&bGoes&&S3.Num()==0&&S4.Num()==0&&Wide>=3.&&Dot>=.25&&2*BC::Lights+2<=S47BigLook::MostSprites&&BC::Lights<=S47FxLift::MaxGlows,
   FString::Printf(TEXT("BIGNIGHT-CONTOUR look: %d lights in a line along the outline, %.1f degrees wide at 2 km (each core %.2f, its glow %.2f degrees); up slowly in view (the far light's rule), rising and going as it withdraws, gone after"),BC::Lights,Wide,Dot,Halo));
 }
 return OK;
}
