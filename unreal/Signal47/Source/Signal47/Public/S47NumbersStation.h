#pragma once
#include "CoreMinimal.h"

class US47Audio;
class FS47AudioBuffer;
class FS47BufferSourceNode;
class FS47OscillatorNode;
class FS47GainNode;
class FS47BiquadFilterNode;

// NUMBERS-STATION-20261203 (owner decision 3 Dec: real numbers-station recordings may now and then break in on the array receiver while
// the player tunes; they were common on the air in the 1980s and fit as "something odd"). s47.rx.Numbers (1): on. 0: exactly as before
// (nothing loaded, no graph made, no line logged).
//
// While the TUNE dial sweeps between channels at the array receiver, rarely (seeded per night: at most MaxBreaks a night, mostly after
// dark, none on night 1 before the player has tuned a card normally) a numbers station is on the air at a frequency of its own, well clear
// of the card's window, the neighbour station and a CROSSTALK carrier (ClearKHz, XtClearKHz). Swept into while it is on the air, it fades
// in over SpanKHz of the dial as a carrier with shortwave fading (QSB), a heterodyne whistle that falls as the dial closes on it and band
// noise, all through the receiver's own low-pass (the bandwidth dial, as the monitor's), then fades as the dial moves on. Staying on it
// plays the clip through; the clip ending, or the receiver left, ends the break for the night. It never gives a task, never pays or
// scores, never touches LoudSlots, NightTally, the hive or the card. Once heard a moment, one neutral station line goes in the console
// log (LogLine; that log row is kept with the save as the console's other lines are). Nothing of the station itself is saved: after a
// Continue the night's plan is the same and its breaks are counted afresh.
//
// The recordings are public-domain clips from Wikimedia Commons (Docs/Research/FREE_ASSET_CATALOG.md, "Tillegg 3. desember 2026"),
// in Content/NumbersStation/Audio (Git LFS), staged as UFS (Config/DefaultGame.ini) and read at first use; absent, nothing plays.
namespace S47NumbersStation
{
	SIGNAL47_API bool On();
	SIGNAL47_API void SetOnForTest(int32 On); // -1 gives it back to the switch

	inline constexpr int32 MaxBreaks = 2;
	inline constexpr double SpanKHz = 8.;       // heard over this far either side of its carrier
	inline constexpr double StartNear = .2;     // a sweep has to come this close (Closeness) to bring it in
	inline constexpr double ClearKHz = 200.;    // never this near the card's frequency or the neighbour station
	inline constexpr double XtClearKHz = 40.;   // nor a CROSSTALK carrier on the air
	inline constexpr double EdgeMhz = .03;      // inside the dial's range by this much
	inline constexpr double SweepKHz = 3., SweepTau = 1.5; // the dial moved this much lately: a sweep
	inline constexpr double HeardNear = .45, HeardS = 1.; // this close this long: heard (the log line)
	inline constexpr double LeaveS = 4.;        // the receiver left this long: the break is over
	inline constexpr double WindowH = 1.25;     // a break is on the air this many game hours
	inline constexpr double Level = .50, DuckK = .3;
	inline constexpr int32 ClipCount = 5;

	// One night's plan. StartH on FS47Happenings::NightHour's scale (8 to 32; 19 is 19:00, 26 is 02:00).
	struct FPlan
	{
		int32 Breaks = 0;
		double StartH[MaxBreaks] = {};
		double U[MaxBreaks] = {};      // where on the free dial it sits, 0..1
		int32 Clip[MaxBreaks] = {};
	};
	SIGNAL47_API FPlan Plan(uint32 Seed, int32 Night);
	SIGNAL47_API bool OnAir(const FPlan& P, int32 Break, double NightHour);
	// Its carrier, MHz, for a card at CardF with the neighbour at NeighbourMhz: in the dial's range, ClearKHz from both. 0: no room.
	SIGNAL47_API double StationMhz(double U, double CardF, double NeighbourMhz);
	// Far enough from the card, the neighbour and (bXt) the CROSSTALK carrier at XtMhz to be heard at all.
	SIGNAL47_API bool Clear(double StationAt, double CardF, double NeighbourMhz, bool bXt, double XtMhz);
	SIGNAL47_API double Closeness(double DialMhz, double StationAt); // 1 on it, 0 at SpanKHz and beyond
	SIGNAL47_API double HeterodyneHz(double DialMhz, double StationAt);
	SIGNAL47_API double Qsb(double T, uint32 Seed); // the slow shortwave fading, .08..1
	SIGNAL47_API const TCHAR* ClipName(int32 Index);
	SIGNAL47_API FString LogLine();
}

class SIGNAL47_API FS47NumbersStation
{
public:
	struct FIn
	{
		bool bListen = false;    // the TUNE page heard at the receiver (powered, on the glass, not a take)
		bool bOnCard = false;    // the dials pass the card (FS47Rx::Pass)
		double DialMhz = 0, Bandwidth = 80;
		double CardF = 0, NeighbourMhz = 0;
		static constexpr int32 MaxXt = 16;
		int32 XtCount = 0; double XtMhz[MaxXt] = {}; // the CROSSTALK carriers on the air, MHz
		uint32 Seed = 0; int32 Night = 0; double NightHour = 0;
		bool bDuck = false;
	};
	enum : uint32 { EvStart = 1, EvHeard = 2, EvEnd = 4 };
	~FS47NumbersStation();
	/** Every frame the receiver is stepped. Returns Ev bits. Switch 0: nothing at all (and a running break is let go). */
	uint32 Frame(US47Audio* Audio, const FIn& In, double Dt);
	void Off(US47Audio* Audio);
	bool Active() const { return Break >= 0; }
	int32 Voices() const;
	double Near() const { return NearNow; }
	double StationAt() const { return AtMhz; }
	int32 Used() const;
	/** Tests: these clips in place of the files (fewer than ClipCount: the rest absent). */
	void UseClips(const TArray<TSharedPtr<FS47AudioBuffer>>& In);
	static bool SelfTest(TArray<FString>& Lines);
	static bool GraphSelfTest(US47Audio* A, TArray<FString>& Lines);

private:
	bool LoadClip(US47Audio* Audio, int32 Clip); // one recording, read the first time it is picked
	bool ClearOfAll(const FIn& In, double At) const;
	void Start(US47Audio* Audio, int32 Clip);
	void Release(US47Audio* Audio, double Fade);
	TSharedPtr<FS47AudioBuffer> Clips[S47NumbersStation::ClipCount];
	TSharedPtr<FS47AudioBuffer> NoiseBuf;
	TWeakObjectPtr<US47Audio> Owner; // the context a running break plays on (let go with the object)
	bool bTried = false, bTunedOnce = false; // bTried: any recording was asked for (tests: UseClips)
	bool bClipTried[S47NumbersStation::ClipCount] = {};
	bool bUsedForTest = false; // UseClips: the files are never read
	uint32 PlanSeed = 0; int32 PlanNight = -1;
	S47NumbersStation::FPlan Tonight;
	bool Done[S47NumbersStation::MaxBreaks] = {};
	int32 Break = -1;
	double AtMhz = 0, NearNow = 0, NearFor = 0, AwayFor = 0, EndAt = 0, Swept = 0, LastDial = -1;
	bool bHeard = false;
	TSharedPtr<FS47BufferSourceNode> Src, Noise;
	TSharedPtr<FS47OscillatorNode> Het;
	TSharedPtr<FS47GainNode> VoiceGain, HetGain, NoiseGain, Out;
	TSharedPtr<FS47BiquadFilterNode> Hp, Bp, Lp;
};
