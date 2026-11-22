#pragma once
class AS47Web;
class US47Main;
// FIRSTHOUR-20261122: opt-in -S47Freeform -S47FirstHourTest (went out to the barn after the burst) or -S47FirstHourTest=home (stayed at
// SARO). From a new Freeform's first day at 10:30 (developer case 0, an isolated /tmp UserDir, the first shift ended as by
// TestEndFirstShift) to 08:00 on day 2, with s47.loop.FirstHour on: the clock in hops of at most five game minutes (TestAdvance, with the
// hop's x1 seconds added to the night's pace, FS47Happenings::TestPaced), never hopped from 21:55 to 23:30 nor from 00:35 to 00:50, nor at
// dusk (18:25 to 19:10: the Director's dusk orb and the first evening's note run on its own real seconds).
// Every beat of the first hour at its window, the burst at the barn with one Fix ring, the truck's radio and the FLARES hit, the small
// figure on the fence frame that only the enlarger shows, the 00:41 turn heard and seen, the morning's slip, telex, case and NOW rows,
// at most one refusal in the night's summary, and no stretch of more than four real minutes without a heard or seen beat (with enough
// of them: the measure over too few fails). A line per check, pictures at each stop, and last "S47 First Hour: N/M, longest X.X (A→B),
// route". Teleports between stops; not a playtest. (Review, 22 Nov:) the walkie taken by its own interaction where it lies; seen beats
// only with the thing in the picture; more routes: =outside (on foot in the array's field at the burst's hour: the mission the old way
// from 22:30), =radio (at the wheel by the farm at the burst: the burst on the truck's radio, the farm's wake not doubled), =nodrive
// (the drive skipped: not on the slip), =rest (a rest from 20:00: the morning's slip, receipt and case all the same).
namespace S47FirstHourTest
{
 void Update(AS47Web* Web);
 // The service truck parked on the road by the Alderete place (road-local 1.8, 230: about 100 m from its yard), and the player put in it.
 bool ParkByFarm(US47Main* M);
 bool BoardByFarm(US47Main* M);
}
