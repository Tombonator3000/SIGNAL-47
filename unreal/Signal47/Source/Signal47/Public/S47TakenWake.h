#pragma once
#include "CoreMinimal.h"

class US47Main;
enum class ES47Taker : uint8;

// FF-FARM-MISSING-TIME-01 (TODO: «Gjenstår: rommene i byen og lyden ..., og balanse av varighet og oppvåkningssted»). Freeform only. What
// FS47Taken::Apply asks once when the time goes: how long it is, where in Caliche the player comes to, and what is heard as they do.
// Woven from what the game has: the four rebuilt buildings' rooms (S47TownRemodel, each contract held to the rule of routes: every room
// used here reaches a second way out with the street door blocked), San Isidro's cemetery behind the church (S47TownSites, three ways
// through its fence), room 6 at the Sierra Motor Court (FS47Predecessor: its door to the walk and its bathroom window onto the back
// road), the night's own hush (FS47Ambience), the scenario pack's heartbeat, the wind's gust and the audio graph's own oscillators.
// No new sound file. No save field: the waking is decided inside Apply, which runs once and is saved whole with its note.
//
// s47.taken.TownWake (1 by default). A taking in Caliche (on the town's ground, within 60 m of one of its places, on foot) by the small
// ones (whose own terms leave the player where they stood) or the crab (out on open ground) ends somewhere else in town, by the week
// of the night it began:
//   week 1   mostly where they stood, now and then on the floor of the nearest of the four
//   week 2   mostly on the floor of the nearest of the four (its front room: the auditorium, the shop, the front office)
//   week 3   mostly a back room of one of the four (behind the Plaza's screen, the feed store's packing room, the tape archive ...)
//   week 4+  a back room, the cemetery behind the church, or room 6 at the Sierra Motor Court once the player has opened it, with the
//            truck in the court's lot (as the tall one leaves it on its pad at SARO)
//  The crab keeps to open ground: in town that is the cemetery, the lamp off. The tall one still takes them home to SARO. A scenario's
//  own taker (the shadow man in the Plaza: where they stood), its own terms (FS47Taken::NextTerms, the pump) and its own waking place
//  (the siege's porch) stand. Coming to on a floor or among the
//  graves is seen: the eye low on the ground, the world on its side or the sky overhead, getting up over three seconds (the view
//  only; nothing can be done in it). 2: the same without room 6. 0: where they stood, as before.
// s47.taken.WeekLength (1 by default). The time gone grows with the week: the small ones, the crab and the tall one are gone 0.6 of
//  their written span in week 1, 0.7 in week 2, the span as written in week 3 (35-70, 120-240, 300-420 minutes) and 1.25 of it from
//  week 4. The others (the shadow man, the grade, the ridge: their scenarios' own spans) and a scenario's own terms are as written.
//  0: as written, every week.
// s47.taken.WakeSound (1 by default). Coming to is heard: from the dark a high ringing in the ears, held, then fading over ten
//  seconds; the heart, fast and slowing; the night silent all that while, then the wind back, a gust first. 0: as before.
//  Wanted, if ever made (none is needed): a real tinnitus recording, a close heartbeat with breath, a waking gasp.
//
// SHOT LIST for Claude (F10 group "Taken: waking in town"; -S47DevSweep=/tmp/<dir> "-S47DevSweepGroup=Taken: waking in town" takes a
//  picture of each, about three seconds after the screen comes back): each line stands on the street in front of the Plaza at 03:12,
//  is taken there (forced past the gate) and counts the night as the line says.
//   town-wake-floor     night 10, the small ones: the floor of the nearest of the four (the Plaza's auditorium or foyer), the eye
//                       low and the room on its side, getting up (is the floor there under the eye, nothing inside a seat?)
//   town-wake-back      night 17: a back room of one of the four, dark, the lamp as it was (does the room read as a back room?)
//   town-wake-cemetery  night 24: among the graves, on the back, the sky overhead (the star sky as it always is), getting up
//   town-wake-room6     night 24: room 6 at the Sierra, the set on, the truck in the court's lot outside
//   town-wake-crab      night 12, the crab: the cemetery, the lamp off
//  Each line's log has "S47: taken: comes to ..." with the place, and "taken away for N minutes" with the week's length.
//  Listen (sound tests to Tom): render the come-to (the ring, the heart, the gust) with the game's offline audio and send it.
namespace S47TakenWake
{
 int32 TownMode();   // s47.taken.TownWake: 0, 1 or 2
 bool LengthOn();    // s47.taken.WeekLength
 bool SoundOn();     // s47.taken.WakeSound

 // The week of a night (1 for nights 1 to 7, 2 for 8 to 14, ...). Pure.
 int32 WeekOf(int32 Night);
 // How much of their written span a taker's time is on this night (1 with s47.taken.WeekLength off, or for one not of the three). Pure.
 double LengthScale(ES47Taker Who,int32 Night);
 double LengthScaleFor(int32 Night); // the three's, whatever the switch (the self-test)

 // Where a taking in Caliche ends.
 enum class EPlace : uint8 { Stood, Floor, Back, Cemetery, Motel };
 const TCHAR* PlaceName(EPlace P);
 // The week's draw (Roll 0 to 1): bCrab keeps to open ground; bMotel: room 6 may be drawn. Pure.
 EPlace Pick(int32 Night,float Roll,bool bCrab,bool bMotel);
 // The next nearer place when the one drawn cannot be had here (room 6 to the cemetery, to a back room, to a floor, to where they stood).
 EPlace Nearer(EPlace P);

 // The rooms of the four that a taking may leave the player in: ground storey, never a dead end (each contract's own rule of routes).
 struct FRoomRow { const TCHAR* Building; const TCHAR* Room; bool bBack; const TCHAR* Words; };
 TConstArrayView<FRoomRow> Rooms();

 // Where they come to, decided in the world before anything moves.
 struct FWake
 {
  EPlace Kind=EPlace::Stood;
  FVector Feet=FVector::ZeroVector; // three-space, on the floor; unused for room 6 (its anchor)
  double Yaw=0,Pitch=-.06;
  FString Words;                    // the place: "on the floor of the Plaza's auditorium, in the aisle between the seats" (note and toast)
  FString After;                    // what only the note says after it, in the first person: ". I do not remember going in"
  FString Building;                 // the rebuilt building's id, or empty
  bool bLie=false,bOnBack=false;    // seen coming to on the ground: on the side (a floor) or on the back (the graves)
 };
 // A taking in Caliche at Before (three-space, where they stood) on this night: true with Out set when it ends somewhere else; false:
 // where it always did (not in Caliche, s47.taken.TownWake off, the tall one, the place drawn is where they stood). Seed: the game's.
 // DevPlace: an F10 line's place (bDev: room 6 even if not yet opened). Runs once, at the waking: nothing every frame.
 bool Find(US47Main* M,ES47Taker Who,int32 Night,int32 Seed,double SafeClock,const FVector& Before,TOptional<EPlace> DevPlace,FWake& Out);
 // The player put there (room 6: the truck to the court's lot, the room's area, its anchor). False: nothing moved.
 bool Put(US47Main* M,const FWake& W);
 // The come-to sound, once, from the dark (s47.taken.WakeSound). Feet: where they now are.
 void ComeTo(US47Main* M,const FVector& Feet);

 // N-63 (s47.body.RingBack, 1 by default): the ringing of the waking comes back in silence the next two nights, softer and shorter, at most three
 // times a night (FS47Aftermath::StepRing asks). 0: never.
 constexpr int32 RingBackMost=3;
 bool RingBackOn();
 double RingBackGain(bool bSaroQuiet);
 double RingBackSeconds();
 // Pure: TakenNight (0 never), Night, bQuiet (dead air, a hush, or a quiet SARO night), how many already tonight.
 bool RingBackDue(int32 TakenNight,int32 Night,bool bQuiet,int32 CountTonight);
 // The two tones, as ComeTo has them (Gain 0.04, Seconds 11), now on the effects bus. The same synthesis for the ring back.
 // False (nothing played): no audio graph, or the effects bus is muted or ducked (gain under 0.5).
 bool Ring(US47Main* M,double Gain,double Seconds);

 bool SelfTest(TArray<FString>& Lines);
}
