#pragma once
// ROOMTONE-20261120: the buildings' own quiet room tones, made by synthesis (no recordings, no voices). Plain C++ on purpose (no
// Unreal types): S47RoomTone.cpp plays it through the game's audio graph, and the same file renders and checks outside the engine
// (a standalone g++ harness, ~/scratch-bm/indoor-quiet-20261120/roomtone). Everything is deterministic for a seed.
//
// Per building: a BED (a seamless loop of LoopSeconds: the steady things in the room, mixed at their levels, with the room's own
// small echo baked in), at most one CYCLER (a fridge's or a cooler's compressor, its own loop switched on and off on its cycle, with
// a knock as it starts and a shudder as it stops) and a few EVENTS (one-shots now and then: a creak, a police radio's murmur, a
// pigeon's wings, hay settling, a tin roof ticking). Levels are dBFS at the master with the listener shut in (interior 1): RMS for
// the steady layers, peak for the clock's tick and the events. The outdoor night is about -39 dBFS RMS (INDOOR-QUIET's WAVs), so
// a room tone of -44..-52 dBFS RMS sits 5 to 13 dB under it: heard in the quiet, never a feature.
//
// Loops are seamless: every steady partial is a whole number of cycles in LoopSeconds (60 Hz mains and its harmonics, chosen
// motor and fan rates), the noises are filtered round the loop (each filter run twice over it, the second pass kept), the clock
// ticks on whole seconds and the echo is run round the loop the same way.
#include <cmath>
#include <cstdint>
#include <vector>

namespace S47RoomToneSynth
{
constexpr double TwoPi = 6.283185307179586;
constexpr double LoopSeconds = 8.;

enum class EBuilding : uint8_t { None, Diner, GasShop, Sheriff, Cinema, MotelOffice, Radio, Church, Alderete, Barn, Shed, House, Laundry, FeedStore, Souvenir, Count };
enum class ELayer : uint8_t { TubeHum, Compressor, Cooler, SignBallast, Clock, ProjectorFan, WindowAc, Transmitter, Monitor, Air, Dryer };
enum class EEvent : uint8_t { Creak, TinTick, RadioMurmur, Pigeon, HayRustle, FridgeStart, FridgeStop };
enum class EWhen : uint8_t { Always, Open, Closed };

struct FVerb { double Rt60 = .4, Size = 1., Wet = .12, DampHz = 4000.; };
struct FLayerUse { ELayer Kind; double Db; EWhen When; double Param; };
struct FEventUse { EEvent Kind; double Db; double MinGap, MaxGap; double NightMul; double Param; };
struct FCycle { bool bHas = false; double Db = -60, Param = 58.5, Period = 150, On = 60; ELayer Kind = ELayer::Compressor; };
struct FRecipe
{
	EBuilding B; const char* Id; const char* Say;
	double OpenFrom, OpenTo; // hours of the day it is open (lit, working); 0..24 is always
	FVerb Verb; std::vector<FLayerUse> Layers; FCycle Cycle; std::vector<FEventUse> Events;
};

inline const std::vector<FRecipe>& Recipes()
{
	using B = EBuilding; using L = ELayer; using E = EEvent; using W = EWhen;
	static const std::vector<FRecipe> All = {
		{ B::Diner, "diner", "Mesa Diner: the reach-in fridge's compressor cycling, the ceiling tubes' hum and the wall clock while it is open (06-21); closed, the fridge alone",
			6, 21, { .5, 1.1, .16, 5000. },
			{ { L::TubeHum, -50, W::Open, 0 }, { L::Clock, -36, W::Open, 0 }, { L::Air, -62, W::Open, 0 } },
			{ true, -46, 58.5, 140, 75, L::Compressor }, {} },
		{ B::GasShop, "gas_shop", "Gas station shop: the drinks cooler's fan and compressor, the shop's tubes, and the canopy sign's ballast buzzing through the glass (the station stays lit all night)",
			0, 24, { .4, .9, .14, 6000. },
			{ { L::Cooler, -46, W::Always, 59.5 }, { L::TubeHum, -50, W::Always, 0 }, { L::SignBallast, -51, W::Always, 0 } },
			{}, {} },
		{ B::Sheriff, "sheriff", "Sheriff's office: the fluorescent hum, the wall clock, and now and then the police radio's murmur on the desk (no words); the typewriter silent",
			0, 24, { .45, 1., .14, 4500. },
			{ { L::TubeHum, -48, W::Always, 0 }, { L::Clock, -35, W::Always, 0 }, { L::Air, -62, W::Always, 0 } },
			{}, { { E::RadioMurmur, -41, 25, 70, 1.4, 0 } } },
		{ B::Cinema, "cinema", "The Plaza cinema: carpet-dead quiet, a seat or the old building giving now and then; while a show runs (18-24) the projection room's fan through the port",
			18, 24, { .7, 1.8, .08, 1800. },
			{ { L::Air, -58, W::Always, 0 }, { L::ProjectorFan, -50, W::Open, 47.5 } },
			{}, { { E::Creak, -45, 40, 110, 1., .8 } } },
		{ B::MotelOffice, "motel_office", "Motel office: the window air conditioner running, its loose panel rattling on and off",
			0, 24, { .3, .7, .1, 5000. },
			{ { L::WindowAc, -44, W::Always, 0 } },
			{}, {} },
		{ B::Radio, "radio_1420", "Radio 1420: the transmitter's transformer hum and blower, the studio monitor faint through the wall (05-24, music, no words)",
			5, 24, { .25, .8, .06, 6000. },
			{ { L::Transmitter, -47, W::Always, 0 }, { L::Monitor, -56, W::Open, 0 }, { L::Air, -62, W::Always, 0 } },
			{}, {} },
		{ B::Church, "church", "The church: a big empty room (the air and its long echo), a pew or a beam creaking low now and then",
			0, 24, { 2.6, 3., .5, 3000. },
			{ { L::Air, -56, W::Always, 0 } },
			{}, { { E::Creak, -42, 20, 60, 1., .6 } } },
		{ B::Alderete, "alderete_house", "The Alderete house: the old fridge cycling (it rattles), the kitchen clock, the house settling; no wind",
			0, 24, { .4, .9, .12, 4500. },
			{ { L::Clock, -36, W::Always, 0 }, { L::Air, -62, W::Always, 0 } },
			{ true, -46, 56.5, 180, 80, L::Compressor }, { { E::Creak, -46, 50, 140, 1., 1. } } },
		{ B::Barn, "barn", "The barn: hay settling, the boards and beams giving, a pigeon's wings in the loft now and then (rarer by night); the night through the big door is INDOOR-QUIET's",
			0, 24, { 1.2, 2.2, .3, 3500. },
			{ { L::Air, -57, W::Always, 0 } },
			{}, { { E::HayRustle, -42, 12, 35, 1., 0 }, { E::Creak, -40, 25, 70, 1., .7 }, { E::Pigeon, -38, 90, 240, 3., 0 } } },
		{ B::Shed, "shed", "The machine shed and the feed shed: tin overhead ticking as it cools, the frame creaking",
			0, 24, { .8, 1.5, .25, 5000. },
			{ { L::Air, -60, W::Always, 0 } },
			{}, { { E::TinTick, -42, 15, 50, .8, 0 }, { E::Creak, -44, 40, 100, 1., .9 } } },
		{ B::House, "house", "A Caliche house (H01-H07): the fridge cycling, a clock, the house settling",
			0, 24, { .4, .9, .12, 4500. },
			{ { L::Clock, -38, W::Always, 0 }, { L::Air, -62, W::Always, 0 } },
			{ true, -49, 57.5, 160, 70, L::Compressor }, { { E::Creak, -48, 60, 160, 1., 1.1 } } },
		{ B::Laundry, "laundry", "The laundromat: the tubes hum all night; while it is open (07-22) a dryer tumbling",
			7, 22, { .6, 1.1, .2, 6000. },
			{ { L::TubeHum, -47, W::Always, 0 }, { L::Dryer, -46, W::Open, 0 }, { L::Air, -62, W::Always, 0 } },
			{}, {} },
		{ B::FeedStore, "feed_store", "Feed & Seed: old wood creaking; the tubes hum while it is open (08-18)",
			8, 18, { .7, 1.6, .2, 4000. },
			{ { L::TubeHum, -52, W::Open, 0 }, { L::Air, -60, W::Always, 0 } },
			{}, { { E::Creak, -44, 30, 80, 1., .85 } } },
		{ B::Souvenir, "souvenir", "The souvenir shop: the pop cooler's hum and a clock",
			9, 18, { .4, .9, .12, 5000. },
			{ { L::Cooler, -48, W::Always, 58.25 }, { L::Clock, -38, W::Always, 0 }, { L::Air, -62, W::Always, 0 } },
			{}, {} },
	};
	return All;
}

inline const FRecipe* Recipe(EBuilding B)
{
	for (const FRecipe& R : Recipes()) if (R.B == B) return &R;
	return nullptr;
}
inline bool OpenAt(const FRecipe& R, double Hour)
{
	if (!std::isfinite(Hour)) return false;
	const double H = std::fmod(std::fmod(Hour, 24.) + 24., 24.);
	if (R.OpenFrom <= 0. && R.OpenTo >= 24.) return true;
	return R.OpenFrom <= R.OpenTo ? H >= R.OpenFrom && H < R.OpenTo : H >= R.OpenFrom || H < R.OpenTo;
}
inline bool NightAt(double Hour) { const double H = std::fmod(std::fmod(Hour, 24.) + 24., 24.); return H >= 20. || H < 6.; }
inline bool Uses(EWhen When, bool bOpen) { return When == EWhen::Always || (When == EWhen::Open) == bOpen; }
// whether the bed differs between open and closed (two loops) or not (one)
inline bool HasVariants(const FRecipe& R) { for (const FLayerUse& U : R.Layers) if (U.When != EWhen::Always) return true; return false; }
inline bool CycleRuns(double Now, const FCycle& C)
{
	if (!C.bHas || C.Period <= 0.) return false;
	return std::fmod(std::fmax(0., Now), C.Period) < C.On;
}
inline double DbToLin(double Db) { return std::pow(10., Db / 20.); }

// ---------- the means ----------

struct FRng
{
	uint64_t S;
	explicit FRng(uint64_t Seed) : S(Seed * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull) {}
	uint64_t Next() { uint64_t Z = (S += 0x9E3779B97F4A7C15ull); Z = (Z ^ (Z >> 30)) * 0xBF58476D1CE4E5B9ull; Z = (Z ^ (Z >> 27)) * 0x94D049BB133111EBull; return Z ^ (Z >> 31); }
	double Uni() { return double(Next() >> 11) * (1. / 9007199254740992.); }
	double Sym() { return 2. * Uni() - 1.; }
	double Range(double A, double B) { return A + (B - A) * Uni(); }
};

// RBJ biquad (constant skirt band-pass at 0 dB peak); the frequency held under Nyquist
struct FBiquad
{
	double B0 = 1, B1 = 0, B2 = 0, A1 = 0, A2 = 0, X1 = 0, X2 = 0, Y1 = 0, Y2 = 0;
	enum EKind { Lp, Hp, Bp };
	FBiquad(EKind Kind, double Freq, double Q, double Hz)
	{
		const double F = std::fmin(std::fmax(Freq, 10.), .45 * Hz), W = TwoPi * F / Hz, Cw = std::cos(W), Alpha = std::sin(W) / (2. * std::fmax(Q, .05));
		double N0 = 1, N1 = 0, N2 = 0;
		if (Kind == Lp) { N0 = (1 - Cw) / 2; N1 = 1 - Cw; N2 = (1 - Cw) / 2; }
		else if (Kind == Hp) { N0 = (1 + Cw) / 2; N1 = -(1 + Cw); N2 = (1 + Cw) / 2; }
		else { N0 = Alpha; N1 = 0; N2 = -Alpha; }
		const double D0 = 1 + Alpha;
		B0 = N0 / D0; B1 = N1 / D0; B2 = N2 / D0; A1 = -2 * Cw / D0; A2 = (1 - Alpha) / D0;
	}
	double operator()(double X)
	{
		const double Y = B0 * X + B1 * X1 + B2 * X2 - A1 * Y1 - A2 * Y2;
		X2 = X1; X1 = X; Y2 = Y1; Y1 = Y;
		return Y;
	}
};

// a filter run round a loop: once to settle, the second pass kept (seamless); straight through for a one-shot
template <class FFilter> void Run(std::vector<double>& X, FFilter& F, bool bLoop)
{
	if (bLoop) for (const double V : X) F(V);
	for (double& V : X) V = F(V);
}
inline void Filter(std::vector<double>& X, FBiquad::EKind Kind, double Freq, double Q, double Hz, bool bLoop)
{
	FBiquad F(Kind, Freq, Q, Hz); Run(X, F, bLoop);
}
inline double Rms(const std::vector<double>& X) { double S = 0; for (const double V : X) S += V * V; return X.empty() ? 0. : std::sqrt(S / double(X.size())); }
inline double Peak(const std::vector<double>& X) { double P = 0; for (const double V : X) P = std::fmax(P, std::fabs(V)); return P; }
inline void Scale(std::vector<double>& X, double K) { for (double& V : X) V *= K; }
inline void ToRms(std::vector<double>& X, double To) { const double R = Rms(X); if (R > 1e-12) Scale(X, To / R); }
inline void ToPeak(std::vector<double>& X, double To) { const double P = Peak(X); if (P > 1e-12) Scale(X, To / P); }
inline std::vector<double> White(size_t N, FRng& R) { std::vector<double> X(N); for (double& V : X) V = R.Sym(); return X; }
inline void Add(std::vector<double>& To, const std::vector<double>& From, double K) { for (size_t I = 0; I < To.size() && I < From.size(); ++I) To[I] += K * From[I]; }
inline double Sin(double F, double T, double Ph = 0.) { return std::sin(TwoPi * F * T + Ph); }

// The room's echo: four delay lines (Householder feedback, damped), sized by Size, decaying by Rt60. Round the loop for a bed; for
// a one-shot X must already hold its tail of silence. The wet part is brought to Wet of the dry level and laid over it.
inline void Verb(std::vector<double>& X, const FVerb& V, double Hz, bool bLoop)
{
	if (V.Wet <= 0. || X.empty()) return;
	static const double BaseMs[4] = { 23.3, 29.9, 37.1, 43.7 };
	std::vector<double> Line[4]; size_t Len[4], At[4] = { 0, 0, 0, 0 }; double G[4], Lp[4] = { 0, 0, 0, 0 };
	const double Damp = std::exp(-TwoPi * std::fmin(V.DampHz, .45 * Hz) / Hz);
	for (int K = 0; K < 4; ++K)
	{
		Len[K] = size_t(std::fmax(8., BaseMs[K] * .001 * V.Size * Hz));
		Line[K].assign(Len[K], 0.);
		G[K] = std::pow(10., -3. * double(Len[K]) / (std::fmax(V.Rt60, .05) * Hz));
	}
	std::vector<double> Wet(X.size(), 0.);
	for (int Pass = bLoop ? 0 : 1; Pass < 2; ++Pass)
		for (size_t N = 0; N < X.size(); ++N)
		{
			double O[4], Sum = 0;
			for (int K = 0; K < 4; ++K) { O[K] = Line[K][At[K]]; Sum += O[K]; }
			if (Pass == 1) Wet[N] = .25 * (O[0] - O[1] + O[2] - O[3]);
			const double Half = .5 * Sum;
			for (int K = 0; K < 4; ++K)
			{
				Lp[K] = (1. - Damp) * (O[K] - Half) + Damp * Lp[K];
				Line[K][At[K]] = X[N] * (K % 2 ? -.5 : .5) + G[K] * Lp[K];
				At[K] = (At[K] + 1) % Len[K];
			}
		}
	const double Dry = Rms(X), W = Rms(Wet);
	if (W > 1e-15) for (size_t N = 0; N < X.size(); ++N) X[N] = X[N] * (1. - .5 * V.Wet) + Wet[N] * (V.Wet * Dry / W);
}

// ---------- the steady layers (a loop of N samples at Hz, scaled to RMS 1 or, for the clock, peak 1) ----------

inline std::vector<double> Layer(ELayer Kind, double Param, size_t N, double Hz, uint64_t Seed)
{
	FRng R(Seed);
	std::vector<double> X(N, 0.);
	const auto T = [Hz](size_t I) { return double(I) / Hz; };
	switch (Kind)
	{
	case ELayer::TubeHum: // a magnetic ballast's tube: 120 Hz and its row, the ballast's buzz, a breath of high hiss
	{
		std::vector<double> Buzz(N);
		for (size_t I = 0; I < N; ++I)
		{
			const double S = T(I);
			X[I] = (.55 * Sin(120, S) + .3 * Sin(240, S, .4) + .16 * Sin(360, S, 1.1) + .08 * Sin(480, S, 2.) + .05 * Sin(600, S, .7)) * (1. + .06 * Sin(.5, S));
			Buzz[I] = std::tanh(6. * Sin(120, S, .2));
		}
		Filter(Buzz, FBiquad::Lp, 2600, .7, Hz, true); Filter(Buzz, FBiquad::Hp, 600, .7, Hz, true);
		std::vector<double> Hiss = White(N, R); Filter(Hiss, FBiquad::Bp, 7000, 1., Hz, true);
		ToRms(X, 1.); ToRms(Buzz, .35); ToRms(Hiss, .05); Add(X, Buzz, 1.); Add(X, Hiss, 1.);
		break;
	}
	case ELayer::Compressor: case ELayer::Cooler: // a compressor at Param Hz (whole in the loop), its rumble and rattle; the cooler adds its condenser fan
	{
		const double F = Param > 0. ? Param : 58.5;
		std::vector<double> Rumble = White(N, R), Rattle = White(N, R);
		Filter(Rumble, FBiquad::Lp, 180, .7, Hz, true); Filter(Rumble, FBiquad::Lp, 180, .7, Hz, true);
		Filter(Rattle, FBiquad::Bp, 900, 3., Hz, true);
		for (size_t I = 0; I < N; ++I)
		{
			const double S = T(I);
			X[I] = (.5 * Sin(F, S) + .35 * Sin(2 * F, S, .3) + .2 * Sin(3 * F, S, .8) + .1 * Sin(4 * F, S, 1.9)) * (1. + .05 * Sin(.25, S));
			Rattle[I] *= std::pow(std::fmax(0., Sin(F, S)), 4.);
		}
		ToRms(X, 1.); ToRms(Rumble, .6); ToRms(Rattle, Kind == ELayer::Compressor ? .22 : .12); Add(X, Rumble, 1.); Add(X, Rattle, 1.);
		if (Kind == ELayer::Cooler)
		{
			std::vector<double> Fan = White(N, R); Filter(Fan, FBiquad::Bp, 700, .7, Hz, true);
			for (size_t I = 0; I < N; ++I) Fan[I] *= 1. + .15 * Sin(14.625, T(I));
			std::vector<double> Blade(N); for (size_t I = 0; I < N; ++I) Blade[I] = Sin(87.5, T(I));
			ToRms(X, .6); ToRms(Fan, .75); ToRms(Blade, .18); Add(X, Fan, 1.); Add(X, Blade, 1.);
		}
		break;
	}
	case ELayer::SignBallast: // the canopy sign's ballast through the shop's glass: a hard 120 Hz buzz, dulled
	{
		for (size_t I = 0; I < N; ++I) { const double S = T(I); X[I] = std::tanh(9. * Sin(120, S)) * (1. + .1 * Sin(.375, S)) + .2 * Sin(60, S); }
		Filter(X, FBiquad::Lp, 1400, .7, Hz, true); Filter(X, FBiquad::Lp, 1400, .7, Hz, true); Filter(X, FBiquad::Hp, 90, .7, Hz, true);
		break;
	}
	case ELayer::Clock: // a wall clock: a tick on each whole second, tick and tock a little apart in pitch, with the case's knock
	{
		std::vector<double> Tick(N, 0.), Tock(N, 0.);
		const size_t Len = size_t(.02 * Hz);
		for (int K = 0; K < int(LoopSeconds); ++K)
		{
			std::vector<double>& To = K % 2 ? Tock : Tick;
			const size_t From = size_t((double(K) + .013) * Hz);
			for (size_t J = 0; J < Len; ++J)
			{
				const double U = double(J) / Hz;
				To[(From + J) % N] += R.Sym() * std::exp(-U / .0025) + .4 * std::sin(TwoPi * 950. * U) * std::exp(-U / .004);
			}
		}
		Filter(Tick, FBiquad::Bp, 2800, 6., Hz, true); Filter(Tock, FBiquad::Bp, 2300, 6., Hz, true);
		Add(X, Tick, 1.); Add(X, Tock, 1.);
		Filter(X, FBiquad::Hp, 300, .7, Hz, true);
		ToPeak(X, 1.);
		return X;
	}
	case ELayer::ProjectorFan: // the projection room's cooling fan heard through the port: a blade rate (Param Hz) in a dull rush
	{
		const double F = Param > 0. ? Param : 47.5;
		X = White(N, R); Filter(X, FBiquad::Lp, 1200, .7, Hz, true); Filter(X, FBiquad::Bp, 380, .6, Hz, true);
		for (size_t I = 0; I < N; ++I) { const double S = T(I); X[I] = X[I] * (1. + .25 * Sin(F, S)) + .3 * Sin(F, S) + .12 * Sin(2 * F, S, .5); }
		Filter(X, FBiquad::Lp, 900, .7, Hz, true);
		break;
	}
	case ELayer::WindowAc: // a window unit: its fan's rush, the compressor's 60 and 120, a loose panel rattling on and off
	{
		X = White(N, R); Filter(X, FBiquad::Bp, 500, .6, Hz, true);
		std::vector<double> Hum(N), Rattle = White(N, R);
		Filter(Rattle, FBiquad::Bp, 1900, 4., Hz, true);
		for (size_t I = 0; I < N; ++I)
		{
			const double S = T(I);
			Hum[I] = .3 * Sin(60, S) + .2 * Sin(120, S, .6) + .08 * Sin(180, S, 1.3);
			const double Env = std::fmin(1., std::fmax(0., .35 + .5 * Sin(.375, S) + .3 * Sin(1.125, S, 1.)));
			Rattle[I] *= std::pow(std::fmax(0., Sin(29.5, S)), 6.) * Env * Env;
		}
		ToRms(X, 1.); ToRms(Hum, .5); ToRms(Rattle, .4); Add(X, Hum, 1.); Add(X, Rattle, 1.);
		break;
	}
	case ELayer::Transmitter: // the 1420's transmitter room: transformer hum (120, 180, 240, 360), its buzz, the blower, a faint sizzle
	{
		std::vector<double> Buzz(N), Blower = White(N, R), Sizzle = White(N, R);
		for (size_t I = 0; I < N; ++I)
		{
			const double S = T(I);
			X[I] = (.5 * Sin(120, S) + .3 * Sin(180, S, .9) + .25 * Sin(240, S, .3) + .15 * Sin(360, S, 1.7) + .08 * Sin(60, S)) * (1. + .04 * Sin(.125, S));
			Buzz[I] = std::tanh(3. * Sin(120, S, .4));
		}
		Filter(Buzz, FBiquad::Lp, 1800, .7, Hz, true); Filter(Buzz, FBiquad::Hp, 400, .7, Hz, true);
		Filter(Blower, FBiquad::Lp, 700, .7, Hz, true); Filter(Sizzle, FBiquad::Bp, 5200, 2., Hz, true);
		ToRms(X, 1.); ToRms(Buzz, .25); ToRms(Blower, .55); ToRms(Sizzle, .04);
		Add(X, Buzz, 1.); Add(X, Blower, 1.); Add(X, Sizzle, 1.);
		break;
	}
	case ELayer::Monitor: // the studio monitor through the wall: a slow progression of soft chords, band-limited; music, never words
	{
		static const double Chords[4][3] = { { 261.63, 329.63, 392.00 }, { 220.00, 261.63, 329.63 }, { 174.61, 220.00, 261.63 }, { 196.00, 246.94, 293.66 } };
		const double Each = LoopSeconds / 4.;
		for (size_t I = 0; I < N; ++I)
		{
			const double S = T(I);
			const int C = int(S / Each) % 4; const double U = S - double(C) * Each;
			const double Env = std::fmin(1., U / .15) * std::fmin(1., std::fmax(0., (Each - U) / .35));
			double V = .5 * std::sin(TwoPi * Chords[C][0] * .5 * U);
			for (const double F : Chords[C]) V += std::sin(TwoPi * F * U) + .3 * std::sin(TwoPi * 2. * F * U) + .15 * std::sin(TwoPi * 3. * F * U);
			X[I] = V * Env;
		}
		Filter(X, FBiquad::Hp, 180, .7, Hz, true); Filter(X, FBiquad::Lp, 1600, .7, Hz, true); Filter(X, FBiquad::Lp, 1600, .7, Hz, true);
		break;
	}
	case ELayer::Air: // the room's own air: a low, dark rush, all but nothing
	{
		std::vector<double> Low = White(N, R);
		X = White(N, R);
		Filter(X, FBiquad::Lp, 400, .7, Hz, true); Filter(Low, FBiquad::Lp, 90, .7, Hz, true);
		ToRms(X, .5); ToRms(Low, 1.); Add(X, Low, 1.);
		break;
	}
	case ELayer::Dryer: // a dryer tumbling: the drum's rumble and motor, a load falling over six times in the loop, a button against the drum
	{
		X = White(N, R); Filter(X, FBiquad::Lp, 140, .7, Hz, true); Filter(X, FBiquad::Lp, 140, .7, Hz, true);
		ToRms(X, 1.);
		std::vector<double> Thump(N, 0.), Click(N, 0.);
		for (size_t I = 0; I < N; ++I) { const double S = T(I); X[I] += .35 * Sin(60, S) + .15 * Sin(120, S, .4); }
		for (int K = 0; K < 6; ++K)
		{
			const double At = double(K) * LoopSeconds / 6. + R.Range(0., .12), Amp = R.Range(.7, 1.);
			const size_t From = size_t(At * Hz), Len = size_t(.25 * Hz);
			for (size_t J = 0; J < Len; ++J) { const double U = double(J) / Hz; Thump[(From + J) % N] += Amp * std::sin(TwoPi * 55. * U) * std::exp(-U / .05) + .5 * Amp * R.Sym() * std::exp(-U / .02); }
		}
		for (int K = 0; K < 2; ++K)
		{
			const size_t From = size_t(R.Range(0., LoopSeconds) * Hz), Len = size_t(.01 * Hz);
			for (size_t J = 0; J < Len; ++J) Click[(From + J) % N] += R.Sym() * std::exp(-double(J) / (.002 * Hz));
		}
		Filter(Thump, FBiquad::Lp, 400, .7, Hz, true); Filter(Click, FBiquad::Bp, 3000, 3., Hz, true);
		ToRms(Thump, .7); ToPeak(Click, .5); Add(X, Thump, 1.); Add(X, Click, 1.);
		break;
	}
	}
	ToRms(X, 1.);
	return X;
}

// ---------- the one-shots (at Hz, scaled to peak 1, with room for the echo's tail) ----------

inline std::vector<double> EventSound(EEvent Kind, double Param, double Hz, uint64_t Seed)
{
	FRng R(Seed);
	std::vector<double> X;
	switch (Kind)
	{
	case EEvent::Creak: // wood giving: stick-slip pulses gliding in rate, ringing the board's modes (Param: the pitch, lower for bigger timber)
	{
		const double P = Param > 0. ? Param : 1., Dur = R.Range(.5, .9);
		const size_t N = size_t((Dur + .1) * Hz);
		std::vector<double> Pulses(N, 0.);
		const bool bUp = R.Uni() < .5;
		double At = 0.;
		while (At < Dur)
		{
			const double U = At / Dur, Rate = (bUp ? 35. + 45. * U : 80. - 45. * U) * P;
			const size_t I = size_t(At * Hz);
			if (I < N) Pulses[I] += std::pow(std::sin(3.14159265 * U), .5) * R.Range(.6, 1.);
			At += (1. / Rate) * R.Range(.85, 1.15);
		}
		std::vector<double> A = Pulses, B2 = Pulses, C = Pulses;
		Filter(A, FBiquad::Bp, 430 * P, 14, Hz, false); Filter(B2, FBiquad::Bp, 780 * P, 10, Hz, false); Filter(C, FBiquad::Bp, 1500 * P, 6, Hz, false);
		X.assign(N, 0.); Add(X, A, .6); Add(X, B2, .3); Add(X, C, .15);
		break;
	}
	case EEvent::TinTick: // the tin overhead as it cools: one ping
	{
		const size_t N = size_t(.3 * Hz); X.assign(N, 0.);
		const double F = R.Range(.9, 1.15);
		for (size_t I = 0; I < N; ++I)
		{
			const double U = double(I) / Hz;
			X[I] = .6 * std::sin(TwoPi * 2300 * F * U) * std::exp(-U / .04) + .35 * std::sin(TwoPi * 3700 * F * U) * std::exp(-U / .025) + .2 * std::sin(TwoPi * 5100 * F * U) * std::exp(-U / .015)
				+ (I < size_t(.002 * Hz) ? R.Sym() * .5 : 0.);
		}
		break;
	}
	case EEvent::RadioMurmur: // the desk's police radio, turned low: the squelch opens, a burst of speech-shaped static (no words), the tail and its click
	{
		const double Body = R.Range(1.2, 2.4);
		const size_t Open = size_t(.015 * Hz), BodyN = size_t(Body * Hz), Tail = size_t(.14 * Hz), N = Open + BodyN + Tail + size_t(.01 * Hz);
		std::vector<double> Noise = White(N, R), Talk = Noise, Talk2 = Noise;
		Filter(Talk, FBiquad::Bp, 700, 2., Hz, false); Filter(Talk2, FBiquad::Bp, 1700, 2.5, Hz, false);
		std::vector<double> Env(N, 0.);
		double At = .05;
		while (At < Body - .1)
		{
			const double Len = R.Range(.12, .22), Amp = R.Range(.4, 1.);
			for (size_t J = 0; J < size_t(Len * Hz); ++J) { const size_t I = Open + size_t(At * Hz) + J; if (I < Open + BodyN) Env[I] = std::fmax(Env[I], Amp * std::sin(3.14159265 * double(J) / (Len * Hz))); }
			At += Len * R.Range(.7, 1.3) + (R.Uni() < .15 ? R.Range(.15, .35) : 0.);
		}
		X.assign(N, 0.);
		for (size_t I = 0; I < N; ++I)
		{
			const bool bOpen = I < Open, bTail = I >= Open + BodyN && I < Open + BodyN + Tail;
			X[I] = (Talk[I] + .7 * Talk2[I]) * Env[I] + (bOpen ? Noise[I] * .5 : 0.) + (bTail ? Noise[I] * .25 : 0.) + (I == Open + BodyN + Tail ? .6 : 0.) + .03 * Noise[I] * (I >= Open && I < Open + BodyN ? 1. : 0.);
		}
		Filter(X, FBiquad::Hp, 350, .7, Hz, false); Filter(X, FBiquad::Lp, 2800, .7, Hz, false);
		break;
	}
	case EEvent::Pigeon: // a pigeon shifting in the loft: a short run of wingbeats, then its feet on the beam
	{
		const double Dur = R.Range(.7, 1.1), Rate = R.Range(9., 12.);
		const size_t N = size_t((Dur + .25) * Hz); X.assign(N, 0.);
		for (double At = 0.; At < Dur; At += 1. / Rate)
		{
			const double U = At / Dur, Amp = std::fmin(1., U * 6.) * (1. - .7 * U) * R.Range(.7, 1.);
			const size_t From = size_t(At * Hz);
			for (size_t J = 0; J < size_t(.03 * Hz) && From + J < N; ++J) { const double V = double(J) / Hz; X[From + J] += Amp * R.Sym() * std::fmin(1., V / .003) * std::exp(-V / .008); }
		}
		const size_t Land = size_t(Dur * Hz);
		for (size_t J = 0; J < size_t(.08 * Hz) && Land + J < N; ++J) X[Land + J] += .25 * R.Sym() * std::exp(-double(J) / (.03 * Hz));
		Filter(X, FBiquad::Bp, 1500, .8, Hz, false); Filter(X, FBiquad::Hp, 400, .7, Hz, false);
		break;
	}
	case EEvent::HayRustle: // hay settling: a dry crackle swelling and going
	{
		const double Dur = R.Range(1.2, 2.4);
		const size_t N = size_t(Dur * Hz); X.assign(N, 0.);
		std::vector<double> Bed = White(N, R);
		for (size_t I = 0; I < N; ++I)
		{
			const double U = double(I) / double(N), Env = std::pow(std::sin(3.14159265 * U), 1.5);
			if (R.Uni() < 600. / Hz * Env) X[I] += R.Sym();
			X[I] += .15 * Bed[I] * Env;
		}
		Filter(X, FBiquad::Bp, 3500, .6, Hz, false); Filter(X, FBiquad::Hp, 1500, .7, Hz, false);
		break;
	}
	case EEvent::FridgeStart: case EEvent::FridgeStop: // the compressor coming on (a knock and a rattle) or stopping (a shudder)
	{
		const size_t N = size_t(.6 * Hz); X.assign(N, 0.);
		const int Knocks = Kind == EEvent::FridgeStart ? 1 : 3;
		for (int K = 0; K < Knocks; ++K)
		{
			const size_t From = size_t(double(K) * .06 * Hz); const double Amp = 1. / double(1 + K);
			for (size_t J = 0; From + J < N; ++J) { const double U = double(J) / Hz; X[From + J] += Amp * (std::sin(TwoPi * 48. * U) * std::exp(-U / .08) + .4 * R.Sym() * std::exp(-U / .015)); }
		}
		Filter(X, FBiquad::Lp, 900, .7, Hz, false);
		break;
	}
	}
	ToPeak(X, 1.);
	return X;
}

// ---------- a building's sounds, at their levels, with its echo ----------

inline size_t LoopLength(double Hz) { return size_t(std::llround(LoopSeconds * Hz)); }
inline uint64_t SeedOf(EBuilding B, int Part) { return 0x1420u + uint64_t(B) * 131u + uint64_t(Part) * 7919u; }

// the bed: the recipe's steady layers for open or closed, summed at their levels, echoed round the loop (empty when it has none)
inline std::vector<double> Bed(const FRecipe& R, bool bOpen, double Hz)
{
	const size_t N = LoopLength(Hz);
	std::vector<double> X(N, 0.);
	bool bAny = false;
	int Part = 0;
	for (const FLayerUse& U : R.Layers)
	{
		++Part;
		if (!Uses(U.When, bOpen)) continue;
		bAny = true;
		Add(X, Layer(U.Kind, U.Param, N, Hz, SeedOf(R.B, Part)), DbToLin(U.Db));
	}
	if (!bAny) return {};
	Verb(X, R.Verb, Hz, true);
	return X;
}
// the cycler's loop (the compressor while it runs), echoed (empty when the recipe has none)
inline std::vector<double> Cycler(const FRecipe& R, double Hz)
{
	if (!R.Cycle.bHas) return {};
	std::vector<double> X = Layer(R.Cycle.Kind, R.Cycle.Param, LoopLength(Hz), Hz, SeedOf(R.B, 50));
	Scale(X, DbToLin(R.Cycle.Db));
	Verb(X, R.Verb, Hz, true);
	return X;
}
// one of the recipe's events (Index into Events), or the cycler's start (-1) and stop (-2) knocks, at its level with the echo's tail
inline std::vector<double> Event(const FRecipe& R, int Index, double Hz)
{
	EEvent Kind; double Db, Param = 0;
	if (Index == -1 || Index == -2) { Kind = Index == -1 ? EEvent::FridgeStart : EEvent::FridgeStop; Db = R.Cycle.Db + 8.; }
	else if (Index >= 0 && size_t(Index) < R.Events.size()) { Kind = R.Events[size_t(Index)].Kind; Db = R.Events[size_t(Index)].Db; Param = R.Events[size_t(Index)].Param; }
	else return {};
	std::vector<double> X = EventSound(Kind, Param, Hz, SeedOf(R.B, 100 + Index));
	Scale(X, DbToLin(Db));
	X.resize(X.size() + size_t(std::fmin(3., R.Verb.Rt60) * Hz), 0.);
	Verb(X, R.Verb, Hz, false);
	// trim the tail's silence
	size_t Last = X.size();
	while (Last > 1 && std::fabs(X[Last - 1]) < 1e-7) --Last;
	X.resize(Last);
	return X;
}
// the gap to an event's next time (seconds): between its MinGap and MaxGap, by night times NightMul
inline double NextGap(const FEventUse& E, bool bNight, double Uni01)
{
	const double U = std::fmin(1., std::fmax(0., Uni01));
	return (E.MinGap + (E.MaxGap - E.MinGap) * U) * (bNight ? E.NightMul : 1.);
}
} // namespace S47RoomToneSynth
