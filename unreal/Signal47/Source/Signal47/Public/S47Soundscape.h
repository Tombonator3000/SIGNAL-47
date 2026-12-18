#pragma once

#include "CoreMinimal.h"
#include "Templates/SharedPointer.h"

class US47Main;
class FS47AudioBuffer;

// SOUNDSCAPE-20261108 (Tom, 8 November): the night as heard, Freeform only. Far, clear sounds from real places, by the place
// and the hour, all through the night's own path (FS47Ambience), so that walls muffle them and a hush stops them:
//
//   the windmills    the farm's and the one on the Baca lease creak as their heads turn, and the pump rod knocks in the tower
//   the wires        the wind in the power line along the highway and its spurs, a low moan and a thin whistle, loudest under them
//   cattle           lowing from the farm's pen, most at dusk: on the farm and a few hundred metres round it, nowhere else; at SARO
//                    only very faintly, and only while the herd is uneasy (CATTLE-FARM-ONLY-20261113)
//   coyotes          from the washes and the open land, never at noon, most in the hour before dawn
//   a train          on the line to Roswell, always from the east, miles off
//   owls             where there are barns and trees: the farm, the town, the station
//
// Dogs are FS47Animals' (a dog lives somewhere, and stops). The Story's night is untouched.
//
// A sudden silence is the warning (GAME_BIBLE, Lydens roller): when something real begins to come near (FS47Omen: the first
// sign of a figure, the steps before the light, the quiet before a visit, a craft on its approach), everything out here stops at
// once, seconds before it is there, and stays stopped while it is near. After, the crickets come back one at a time. But the
// crickets stop for a gust too (FS47Omen's ordinary causes), now and then the night misses what comes (FS47Omen::Misses), and the
// night's own lulls are left in: a silence is a reason to listen, never a sure answer.
class SIGNAL47_API FS47Soundscape : public TSharedFromThis<FS47Soundscape>
{
public:
	explicit FS47Soundscape(US47Main* Main) : M(Main) {}

	/** Every frame after FS47Omen. */
	void Step(double Dt);
	/** Out of Freeform: the night is the Story's again. */
	void Reset();

	bool Hushed() const { return bHush; }
	int32 Hushes() const { return HushCount; }
	/** Of those, the ones with something real behind them (the rest were the wind). */
	int32 RealHushes() const { return RealHushCount; }
	int32 Played(const FString& Kind) const { return Counts.FindRef(Kind); }

	/** F10: one of them now, from where it would come from here: windmill, wires, cattle, coyote, train, owl. Why: what stopped it. */
	bool DevPlay(const FString& Kind, FString& Why);
	/** F10: the night goes quiet now, as before something comes, for this long; then it comes back. */
	void DevHush(double Seconds) { DevHushLeft = FMath::Max(0.0, Seconds); }

	// ---------- the pure rules (tested) ----------
	/** How busy a kind is at this hour of the day, 0 for none. */
	static double Activity(const FString& Kind, double Hour);
	/** How far the hush reaches for a source of this reach (the same as FS47Omen's onset). */
	static double HushReach(double SourceReach);
	/** The nearest point of the power line and its spurs, road-local. False beyond Within. */
	static bool NearestWire(const FVector2D& Road, double Within, FVector2D& OutRoad, double& OutDist);
	/** Where the horn comes from on the line to Roswell, road-local: always east of the land. */
	static FVector2D TrainFrom(const FVector2D& Road, float Roll);
	/** The windmills and the cattle, road-local. */
	static const TArray<FVector2D>& Mills();
	static const TArray<FVector2D>& Cattle();
	/** CATTLE-FARM-ONLY-20261113 (Tom, 13 November: the cows were heard over the whole game): how loud the far lowing is for one
	 *  standing here (road-local), 0..1 of its full gain, 0 for not at all. Round the farm's pen it fades out by CattleFar; at SARO's
	 *  site a very faint one, only while bHerdUneasy (the herd's alarm: a visit at the farm, a taking, lights over it, something
	 *  near the herd, FS47FarmNight::StepCattle); anywhere else nothing. */
	static double CattleHeard(const FVector2D& Road, bool bHerdUneasy);
	static bool SelfTest(TArray<FString>& Lines);

	/** SOUND-MOOD-20261203 (s47.audio.DeadAir, sound audit 5): silence as a beat by itself. Once or twice a week from week 2 (night 8),
	 *  at a seed-drawn hour between 22:30 and 03:30 (FS47Happenings::NightHour terms, 22.5 to 27.5), everything drops to nothing for
	 *  6 to 15 s (US47Audio::DeadAir) and nothing comes of it. Not on a night the dread ledger bars (S47Dread30::FLedger::Barred: the
	 *  authored nights, a taking and the night after, the big nights, the finale), not while anything real is near or the night is
	 *  hushed, under speech, in the truck, while a dread beat is playing out, or within DeadAirLate hours of its planned hour (then it
	 *  is lost for that night). While it holds it keeps the ledger's slot (no signature beat lands in it or the half minute after);
	 *  anything real arriving, speech or the receiver breaks it off at once. Only armed when its hour is crossed in play (a Continue
	 *  loaded past it never replays it). Slots: 0 or 1 within the week. Pure: the plan for a seed. */
	struct FDeadAirSlot { int32 Night = 0; double Hour = 0, Seconds = 0; };
	static TArray<FDeadAirSlot> DeadAirWeek(int32 Seed, int32 Week);
	static TOptional<FDeadAirSlot> DeadAirOn(int32 Seed, int32 Night);
	static constexpr double DeadAirLate = 2.0, DeadAirAfter = 30.0;
	bool InDeadAir() const { return DeadAirLeft > 0; }
	int32 DeadAirs() const { return DeadAirCount; }
	static bool DeadAirSelfTest(TArray<FString>& Lines);
	/** HORROR-CRIT3-20261203 (s47.audio.DeadAirBeat, default 1; horror critique 3 change 9): from week 3 a dead air that runs its course
	 *  ends with one beat, the Hive's motif's fourth (S47HiveMark::Beats: a quarter tone low), a soft thud DeadAirBeatM behind the
	 *  player, DeadAirBeatLead s before the world comes back: the Hive's silence answers, the crypt ids' quiet never does. Week 2 as
	 *  before (nothing after); broken off by something real: nothing. 0: as before. */
	static bool DeadAirBeatOn();
	static bool DeadAirBeatNow(bool bOn, int32 Week, double LeftBefore, double LeftAfter);
	static FVector BehindOf(const FVector& Ear, const FVector& Forward, double Metres); // three.js, y up: on the ground plane, behind
	static float DeadAirBeatRate(); // the motif's fourth as a playback rate
	static constexpr double DeadAirBeatLead = .5, DeadAirBeatM = 3.;

private:
	US47Main* M = nullptr;
	bool bHooked = false, bHush = false, bLog = false, bLogChecked = false;
	double HushHold = 0, HushAgain = 0, AfterHush = 0, DevHushLeft = 0, DevWiresLeft = 0;
	int32 HushCount = 0, RealHushCount = 0;
	TMap<FString, double> Due;
	TMap<FString, int32> Counts;
	TArray<TSharedPtr<FS47AudioBuffer>> Moos;
	bool bMoosTried = false;
	void Hook();
	void Unhook();
	/** The Ambience's own far-off ones, placed. bForce: past the hour (F10). */
	bool Place(const FString& Kind, const FVector& Listener, FVector& Out, bool bForce) const;
	bool Road(FVector2D& Out) const;
	FVector Here(const FVector2D& RoadAt, double Up) const;
	double HourNow() const;
	void StepHush(double Dt);
	// SOUND-MOOD-20261203: the dead air (seconds left of it, and of the ledger's hold after), the nights it has come on
	double DeadAirLeft = 0, DeadAirHold = 0;
	int32 DeadAirWk = 0; // HORROR-CRIT3-20261203: the week of the dead air now running
	int32 DeadAirCount = 0;
	TSet<int32> DeadAirDone, DeadAirArmed; // (armed: its hour seen ahead in play, so a Continue past it never replays it)
	void StepDeadAir(double Dt);
	void StepVoices(double Dt, double Hour);
	bool Moo(const FVector& Listener, const FVector& Where, double Gain);
};
