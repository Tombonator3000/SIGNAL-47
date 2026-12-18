#pragma once

#include "CoreMinimal.h"

class US47Audio;

// ORB-ASCENT-20261124 (Tom, 24 November: «når spilleren ser lys droner og de stiger opp i himmelen: kanskje en lyd med et sus og et
// smell på slutten?»). The low lights leave by going straight up: from a person at FleeRange (FS47DuskOrb::FleeRise, FleeSeconds), and,
// with s47.orb.AscentSound 1, at the end of their visit too, where before they only faded where they hung: a short accelerating climb
// (the same rise at LeavePace, LeaveSeconds), shrinking to a point as it dims (FS47DuskOrb::LeaveAge). The away sighting on the land
// (FS47SkyVisitors, S47AlienAgenda::EyesAwayAt) leaves the same way at its end. As one goes up:
//   the whoosh   at the light and up with it (its own panner, scheduled along the climb on the audio clock): the shared noise through a
//                band-pass sweeping up (BandHz) and the "wind" recording pitched up (WindRate), swelling over the first third of
//                the climb and thinning as it climbs out (Envelope). Outdoors only (Dest "outdoor": nothing of it shut in a building).
//   the boom     a moment after the last of them is gone (BoomDelay: a designed DesignMin..DesignMax, plus the sound's way down
//                from where it vanished at SecondsPerKm, at most TravelCap): a low sine falling (felt), the shared brown noise
//                low-passed down (the roll) and the first of the night's thunder recordings slowed (Raw/night/thunder0; without it the
//                made parts alone). Unplaced, from the sky, on the ambience bus. Shut in it is a dull thump: the roll at IndoorRoll,
//                low-passed to IndoorCut, the sine nearly whole (walls pass the lowest).
// Lights that go up within JoinSeconds of each other share one boom. Nothing of this touches danger, attention or a taking: sound
// only (the attention the flight from a person adds stays where it was, FS47FreeformDirector::OrbSawPlayer). One log line per
// boom: "S47: orb ascent: ...". s47.orb.AscentSound 0: today's behaviour (no climb at a visit's end, no whoosh, no boom).
class SIGNAL47_API FS47OrbAscent
{
public:
	static bool On();
	// ---- the climb (pure) ----
	static constexpr double LeavePace = .6, LeaveSeconds = 2.2; // a visit's end: FleeRise at 0.6 of the pace, about 130 m in 2.2 s
	static double Rise(double T, double Pace);                   // metres up after T seconds (FS47DuskOrb::FleeRise at Pace)
	static double Shown(double T, double Secs);                  // 1 at the start of the climb, 0 at its end
	// ---- the whoosh (pure) ----
	static constexpr double WhooshNoise = .8, WhooshWind = 1.6;  // the band of noise and the wind recording, before the envelope
	static constexpr double WhooshRef = 12., WhooshRoll = .6, WhooshMax = 1500.; // its panner: inverse, gentle, far
	static constexpr double WhooshQ = .8, WhooshTail = .25;
	static double Envelope(double U);                            // 0..1 over the climb (U 0..1)
	static double BandHz(double U);                              // the band-pass, 300 Hz up to 2400 Hz
	static double WindRate(double U);                            // the wind's playback rate, 0.7 up to 1.8
	static double SourceRms(double U);                           // estimated RMS of both layers at U, at the panner's reference (the hum's too, HumOn)
	// ---- ORB-HUM-20261127 (Tom 27 Nov, after 0.9.228: «susing fra drone lyd må bedres ... mystisk summing ... gratis ..., nå er det bare
	// støy, og drønnet når den forsvinner må bli litt høyere»). s47.audio.OrbHum 1 (default): the light's own sound is a hum, not air. The
	// recording Raw/night/orbhum0 (Freesound 534846 «PulsingGlow», deerlord, CC0; Scripts/orbbatsounds): a slow pulsing drone of close
	// partials about 100-125 Hz over a body at 53-60 Hz, so it beats by itself. Near a hanging light (FS47OrbBuzz) it is the hum in place of
	// the electrical one, the crackle down to BuzzCrackleK; going up (the whoosh) it rises with the light at HumRate (1 to HumRate1: a
	// power-up, the panner's distance doing the rest), the noise band and the wind kept at AirK as a little air. The boom BoomLouderDb
	// louder in its roll and thunder (the part that is heard), the felt sine SubLouderDb. Without the recording: the old whoosh and hum.
	// 0: exactly as 0.9.228. Read each time.
	static bool HumOn();
	static constexpr double HumRms = .10;                        // orbhum0's RMS as staged (-20 dBFS over the whole loop)
	static constexpr double WhooshHum = 1.3, AirK = .3, HumRate1 = 1.6;
	static constexpr double BuzzHum = 3., BuzzCrackleK = .35;    // FS47OrbBuzz: the hum's gain into its level (the old bank recipe was 0.25 x 0.05 RMS)
	static constexpr double BoomLouderDb = 5., SubLouderDb = 3.;
	static double HumRate(double U);                             // the hum's playback rate going up, 1 to HumRate1
	static double RollK();                                       // the roll and thunder's extra gain now (1 with OrbHum 0)
	static double SubK();
	static double Falloff(double Dist);                          // the panner's distance gain
	// The loudest the whoosh reaches the ear (estimated RMS, before the pan law) for a light Ground metres off along the ground and
	// Up over the ear when it starts: the envelope against the falloff as it climbs. Interior: 0 out .. 1 shut in (the outdoor bus).
	static double HeardWhoosh(double Ground, double Up, double Secs, double Pace, double Interior = 0);
	// ---- the boom (pure) ----
	static constexpr double DesignMin = .8, DesignMax = 1.6, SecondsPerKm = 3., TravelCap = 2.5, JoinSeconds = 1.;
	static constexpr double BoomSub = .25, BoomRumble = .25, BoomRoll = .3; // the falling sine, the brown roll, the thunder recording
	static constexpr double IndoorRoll = .4, IndoorSub = .8, IndoorCut = 150., OutdoorCut = 420.;
	static double Design(uint32 Seed);                           // the designed wait after the light is gone, DesignMin..DesignMax
	static double Travel(double Dist);                           // the sound's way down, SecondsPerKm, at most TravelCap
	static double BoomDelay(double Dist, uint32 Seed);           // seconds from the last light gone to the boom
	static double BoomLevel(double Dist);                        // 1 within 300 m, less far off (an away sighting a kilometre off)
	static double HeardRumble(double Dist, double Interior);     // the roll's estimated RMS at its peak (the part above 60 Hz)
	static double HeardSub(double Dist, double Interior);        // the sine's RMS at its peak (27-58 Hz: felt more than heard)
	static bool Joins(double LastVanish, bool bFired, double Vanish); // one more light into the boom that is coming
	// What the game's own references reach the ear at (estimated RMS): the generator close to, the night's distant thunder.
	static constexpr double GeneratorRms = .033, ThunderRms = .037;
	static constexpr double StormRollRms = .143 * .44;           // ORB-HUM-20261127: one of a storm's recorded rolls at its loudest, full strength (US47Audio::Thunder)

	// A light starts its climb: From where it hung (three-space, before any rise), Ear the listener, the climb's length and pace,
	// Elapsed of it already gone (a player who came into the area mid-climb). False: switched off, no audio, or nothing left of it.
	bool Begin(US47Audio* Audio, const FVector& From, const FVector& Ear, double Secs, double Pace, double Elapsed, uint32 Seed);
	// The export (-S47ExportSounds) and tests: the listener's interior to use instead of S47IndoorAudio::Current().
	double InteriorOverride = -1;
	int32 Started() const { return Count; }
	static bool SelfTest(TArray<FString>& Lines);

	// ORB-FLASH-20261124 (Tom: «det bør være et lysglimt fra himmelen i det øyeblikket det smeller»; s47.orb.AscentFlash 1): with the boom,
	// at the same moment (the bang the player hears, its designed wait and distance delay included), a flash high where the light
	// vanished: the sky's own lightning flash on the dome and the land (FS47Sky Flash/FlashDir, as the Tafoya storm and INVASION put
	// theirs: FS47WorldLife takes the larger), so nothing of the stars is touched and indoors it is only what the moon's light through
	// the windows lets in. A main pulse of about 150 ms (FlashRise up, FlashFall falling) and one weaker after-flicker; at most
	// FlashMax (a storm's own strike is 1), less far off. Once a boom. One log line "S47: orb flash: ...".
	static bool FlashOn();
	static constexpr double FlashRise = .015, FlashFall = .045, FlashAfterAt = .24, FlashAfterWidth = .03, FlashAfter = .35, FlashEnd = .4, FlashMax = .6;
	static double FlashEnvelope(double T);                       // 0..1, T seconds after the bang
	static double FlashPeak(double Dist);                        // FlashMax within 300 m, down to a third of it far off
	static double FlashNow(double PlatformNow, FVector& OutDir); // what the sky shows now (FS47WorldLife, each frame)
	static void StartFlash(const FVector& Top, const FVector& Ear, double Dist, double Interior, double PlatformNow);
	struct FGroup { int32 Lights = 0; double LastVanish = 0, Due = 0, Dist = 1e9, Whoosh = 0, Interior = -1, AirK = 1; bool bFired = false, bHum = false; uint32 Seed = 0; FVector Top = FVector::ZeroVector, Ear = FVector::ZeroVector; };
private:
	TSharedPtr<FGroup> Group;
	int32 Count = 0;
};
