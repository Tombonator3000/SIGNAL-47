// FELT-EVENTS-20261204: see S47FeltEvents.h.
#include "S47FeltEvents.h"
#include "S47Ambience.h"
#include "S47Audio.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Main.h"
#include "S47Omen.h"
#include "S47RoomLights.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Felt, Log, All);

namespace S47FeltLocal
{
	TAutoConsoleVariable<int32> CvFelt(TEXT("s47.events.Felt"), 1,
		TEXT("FELT-EVENTS-20261204 (blind critic d254, «felt, not fired»): SARO's scene events made noticeable. dusk_orb: the low lights nearer, ")
		TEXT("higher in the view, bigger and brighter, the yard lamps near one flicker for a few seconds as it comes, the toast says where the camera is; roof_steps: the ")
		TEXT("steps over the player, louder, dust from the roof, the nearest lamp swings (indoors the room's light jumps); the lamp cutting out puts ")
		TEXT("the near room or yard lamp out for a few seconds; the crickets stopping is a total silence of 20 s; observer: a figure at the edge of a ")
		TEXT("yard lamp's light 40-60 m off, never near before night 5 and 22:00. 0: exactly as before."));

	enum class EFx : uint8 { Out, Swing };
	struct FLampFx { FVector At = FVector::ZeroVector; double Start = 0, Secs = 0, Deg = 0; EFx Kind = EFx::Out; };
	struct FPass { FVector At = FVector::ZeroVector, BornAt = FVector::ZeroVector; double Until = 0, Born = 0; };
	constexpr double PassFlickerSecs = 8, PassMoveM = 15; // a light flickers the lamps for its first seconds near them, again once it has moved on
	struct FRoomFx { FString Room; double Start = 0, Secs = 0; bool bJump = false, bDark = false; int32 Serial = -1; }; // Serial: the room's SetDark count after our last call
	struct FState
	{
		double Now = 0, LampAt = -1e9, HushAt = -1e9;
		double HushUntil = -1; // our held silence ends (S.Now): Release lets it go
		int32 GustHushNight = MIN_int32; // the night an ordinary gust last got the full silence (once a night)
		bool bCalm = false;
		TArray<FLampFx> Lamps;
		TArray<FPass> Pass;
		TArray<FRoomFx> Rooms;
		bool Any() const { return Lamps.Num() > 0 || Pass.Num() > 0 || Rooms.Num() > 0; }
	};
	FState& G() { static FState S; return S; }
	uint32 SeedOf(const FVector& P) { return uint32(FMath::RoundToInt(P.X * 10)) * 73856093u ^ uint32(FMath::RoundToInt(P.Z * 10)) * 19349663u ^ uint32(FMath::RoundToInt(P.Y * 10)) * 83492791u; }
	double Hash01(uint32 X) { X ^= X >> 16; X *= 0x7feb352du; X ^= X >> 15; X *= 0x846ca68bu; X ^= X >> 16; return double(X & 0xffffff) / double(0x1000000); }
	double Level2D(const FVector& A, const FVector& B) { return FVector2D::Distance(FVector2D(A.X, A.Z), FVector2D(B.X, B.Z)); }
}

bool S47FeltEvents::On() { return S47FeltLocal::CvFelt.GetValueOnGameThread() != 0; }

// ---------- the pure rules ----------

FVector S47FeltEvents::OrbPull(const FVector& Drawn, const FVector& Eye, double Age, int32 Index)
{
	const FVector2D D(Drawn.X - Eye.X, Drawn.Z - Eye.Z);
	const double Dist = D.Size();
	if (!FMath::IsFinite(Dist) || Dist < 1e-3) return Drawn;
	const FVector2D Dir = D / Dist, Side(-Dir.Y, Dir.X);
	// pulled in (never pushed out): a share of the way, kept between OrbNearM and OrbFarM
	const double Want = FMath::Min(Dist, FMath::Clamp(Dist * OrbPullShare, OrbNearM, OrbFarM));
	const double Drift = FMath::Sin(Age * .13 + Index * 1.7) * OrbDriftM;
	const FVector2D P = FVector2D(Drawn.X, Drawn.Z) + Dir * (Want - Dist) + Side * Drift;
	// up into the view band: about nine degrees over the eye at its new distance, with a slow bob of its own
	const double Y = FMath::Max(Drawn.Y, Eye.Y + OrbLiftTan * Want) + .4 * FMath::Sin(Age * .7 + Index);
	return FVector(P.X, Y, P.Y);
}

bool S47FeltEvents::NearContactAllowed(int32 Night, double NightHour)
{
	return Night >= 5 && NightHour >= 22.0;
}

bool S47FeltEvents::ObserverKeptFar(int32 Night) { return Night < 5; }

void S47FeltEvents::FigureSpots(const FVector& Eye, const FVector& Fwd, const TArray<FVector>& Lamps, TArray<FVector>& Out, TArray<bool>& OutAtLamp)
{
	Out.Reset(); OutAtLamp.Reset();
	const FVector2D F2(Fwd.X, Fwd.Z);
	if (F2.SizeSquared() < 1e-8) return;
	const FVector2D F = F2.GetSafeNormal(), E(Eye.X, Eye.Z);
	TArray<TPair<double, int32>> ByCos;
	for (int32 I = 0; I < Lamps.Num(); ++I)
	{
		const FVector2D T = FVector2D(Lamps[I].X, Lamps[I].Z) - E;
		const double D = T.Size();
		if (D < FigNearM + FigLampBack || D > FigFarM + FigLampBack) continue;
		const double C = FVector2D::DotProduct(F, T / D);
		if (C >= FMath::Cos(FMath::DegreesToRadians(FigHalfDeg - 4))) ByCos.Add({ C, I });
	}
	ByCos.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key > B.Key; });
	for (const TPair<double, int32>& L : ByCos)
	{
		const FVector2D T = FVector2D(Lamps[L.Value].X, Lamps[L.Value].Z) - E;
		const FVector2D P = E + T.GetSafeNormal() * (T.Size() - FigLampBack);
		Out.Add(FVector(P.X, Eye.Y - 1.6, P.Y)); OutAtLamp.Add(true);
	}
	for (const double Deg : { 0., 12., -12., 24., -24. })
	{
		const FVector2D Dir = F.GetRotated(Deg);
		const FVector2D P = E + Dir * ((FigNearM + FigFarM) * .5);
		Out.Add(FVector(P.X, Eye.Y - 1.6, P.Y)); OutAtLamp.Add(false);
	}
}

bool S47FeltEvents::InViewBand(const FVector& Eye, const FVector& Fwd, const FVector& At, double HalfDeg)
{
	const FVector2D F(Fwd.X, Fwd.Z), T(At.X - Eye.X, At.Z - Eye.Z);
	if (F.SizeSquared() < 1e-8 || T.SizeSquared() < 1e-8) return false;
	return FVector2D::DotProduct(F.GetSafeNormal(), T.GetSafeNormal()) >= FMath::Cos(FMath::DegreesToRadians(HalfDeg));
}

int32 S47FeltEvents::NearestLamp(const FVector& At, const TArray<FVector>& Lamps, double MaxM)
{
	int32 Best = INDEX_NONE; double BestD = MaxM;
	for (int32 I = 0; I < Lamps.Num(); ++I)
	{
		const double D = S47FeltLocal::Level2D(At, Lamps[I]);
		if (D <= BestD) { BestD = D; Best = I; }
	}
	return Best;
}

bool S47FeltEvents::FigureSpot(const FVector& Eye, const FVector& Fwd, const TArray<FVector>& Lamps, FVector& Out, bool* bOutAtLamp)
{
	if (bOutAtLamp) *bOutAtLamp = false;
	const FVector2D F2(Fwd.X, Fwd.Z);
	if (F2.SizeSquared() < 1e-8) return false;
	const FVector2D F = F2.GetSafeNormal(), E(Eye.X, Eye.Z);
	// a lamp 45 to 65 m off in the band: the figure FigLampBack in front of it, on the line from the eye, its light behind
	int32 Best = INDEX_NONE; double BestCos = -2;
	for (int32 I = 0; I < Lamps.Num(); ++I)
	{
		const FVector2D T = FVector2D(Lamps[I].X, Lamps[I].Z) - E;
		const double D = T.Size();
		if (D < FigNearM + FigLampBack || D > FigFarM + FigLampBack) continue;
		const double C = FVector2D::DotProduct(F, T / D);
		if (C < FMath::Cos(FMath::DegreesToRadians(FigHalfDeg - 4)) || C <= BestCos) continue;
		BestCos = C; Best = I;
	}
	FVector2D P;
	if (Best != INDEX_NONE)
	{
		const FVector2D T = FVector2D(Lamps[Best].X, Lamps[Best].Z) - E;
		P = E + T.GetSafeNormal() * (T.Size() - FigLampBack);
		if (bOutAtLamp) *bOutAtLamp = true;
	}
	else P = E + F * ((FigNearM + FigFarM) * .5);
	Out = FVector(P.X, Eye.Y - 1.6, P.Y);
	return true;
}

float S47FeltEvents::PassFlicker(double T, uint32 Seed, bool bCalm)
{
	if (bCalm) return float(.55 + .45 * (.5 + .5 * FMath::Cos(T * 1.3)));
	// slots of a third of a second: at most one dip in each, so never more than three a second
	constexpr double Slot = .34;
	const int64 N = int64(FMath::FloorToDouble(T / Slot));
	const double In = T - N * Slot;
	const double H = S47FeltLocal::Hash01(Seed ^ uint32(N * 2654435761u));
	if (H < .45 && In < .11) return float(.15 + .25 * S47FeltLocal::Hash01(Seed + uint32(N)));
	return float(.75 + .25 * H);
}

float S47FeltEvents::OutLevel(double T, double Secs, bool bCalm)
{
	if (T < 0 || T >= Secs || Secs <= 0) return 1.f;
	constexpr double In = .3, Back = .8;
	if (T < In) return bCalm ? float(1 - T / In) : (FMath::Fmod(T, .1) < .05 ? 0.f : .7f);
	if (T < Secs - Back) return 0.f;
	const double K = (T - (Secs - Back)) / Back;
	return float(K * K);
}

double S47FeltEvents::SwayDeg(double T, double Secs, double Deg)
{
	if (T < 0 || T >= Secs || Secs <= 0) return 0;
	return Deg * FMath::Pow(1 - T / Secs, 1.5) * FMath::Sin(2 * UE_DOUBLE_PI * .75 * T);
}

// ---------- the game ----------

float S47FeltEvents::LampFactor(const FVector& LampUE)
{
	using namespace S47FeltLocal;
	FState& S = G();
	if (!S.Any() || !On()) return 1.f;
	const FVector P = S47Three::ToThree(LampUE);
	float K = 1.f;
	for (const FLampFx& L : S.Lamps)
		if (L.Kind == EFx::Out && FVector::Dist(P, L.At) < 1.0) K = FMath::Min(K, OutLevel(S.Now - L.Start, L.Secs, S.bCalm));
	for (const FPass& O : S.Pass)
		if (S.Now - O.Born < PassFlickerSecs && Level2D(P, O.At) < OrbLampReach) { K = FMath::Min(K, PassFlicker(S.Now, SeedOf(P), S.bCalm)); break; }
	return K;
}

FRotator S47FeltEvents::LampSway(const FVector& LampUE)
{
	using namespace S47FeltLocal;
	FState& S = G();
	if (S.Lamps.IsEmpty() || !On()) return FRotator::ZeroRotator;
	const FVector P = S47Three::ToThree(LampUE);
	for (const FLampFx& L : S.Lamps)
		if (L.Kind == EFx::Swing && FVector::Dist(P, L.At) < 1.0)
		{
			const double T = S.Now - L.Start;
			return FRotator(SwayDeg(T, L.Secs, L.Deg), SwayDeg(T + .33, L.Secs, L.Deg * .6), 0);
		}
	return FRotator::ZeroRotator;
}

void S47FeltEvents::OrbOver(const FVector& At)
{
	using namespace S47FeltLocal;
	if (!On()) return;
	FState& S = G();
	for (FPass& O : S.Pass) if (FVector::Dist(O.At, At) < 3.0)
	{
		O.At = At; O.Until = S.Now + .3;
		if (Level2D(O.BornAt, At) > PassMoveM) { O.Born = S.Now; O.BornAt = At; }
		return;
	}
	if (S.Pass.Num() < 4) { FPass O; O.At = O.BornAt = At; O.Until = S.Now + .3; O.Born = S.Now; S.Pass.Add(O); }
}

void S47FeltEvents::LampOut(const FVector& LampThree, double Secs)
{
	using namespace S47FeltLocal;
	FState& S = G();
	S.Lamps.RemoveAll([&](const FLampFx& L) { return L.Kind == EFx::Out && FVector::Dist(L.At, LampThree) < 1.0; });
	FLampFx L; L.At = LampThree; L.Start = S.Now; L.Secs = Secs; L.Kind = EFx::Out;
	S.Lamps.Add(L);
}

void S47FeltEvents::LampSwing(const FVector& LampThree, double Secs, double Deg)
{
	using namespace S47FeltLocal;
	FState& S = G();
	S.Lamps.RemoveAll([&](const FLampFx& L) { return L.Kind == EFx::Swing && FVector::Dist(L.At, LampThree) < 1.0; });
	FLampFx L; L.At = LampThree; L.Start = S.Now; L.Secs = Secs; L.Deg = Deg; L.Kind = EFx::Swing;
	S.Lamps.Add(L);
}

FString S47FeltEvents::RoomHere(US47Main* M)
{
	if (!M || !M->RoomLights) return FString();
	for (const TCHAR* R : { TEXT("control"), TEXT("corridor"), TEXT("records"), TEXT("office") })
		if (M->RoomLights->PlayerInRoom(R)) return R;
	return FString();
}

bool S47FeltEvents::RoomOut(US47Main* M, const FString& Room, double Secs, bool bJump)
{
	using namespace S47FeltLocal;
	// only a room that is lit and not already put out by another (the night operator's lights failing, a world command): REVIEW F4
	if (!M || !M->RoomLights || Room.IsEmpty() || !M->RoomLights->RoomEnabled(Room) || M->RoomLights->IsDark(Room)) return false;
	FState& S = G();
	if (S.Rooms.ContainsByPredicate([&](const FRoomFx& R) { return R.Room == Room; })) return false;
	FRoomFx R; R.Room = Room; R.Start = S.Now; R.Secs = bJump ? .45 : Secs; R.bJump = bJump; R.Serial = M->RoomLights->DarkSerialOf(Room);
	S.Rooms.Add(R);
	return true;
}

void S47FeltEvents::Lamps(US47Main* M, TArray<FVector>& Out)
{
	Out.Reset();
	if (M && M->Web) M->Web->LitSaroLamps(Out);
}

void S47FeltEvents::OnOmen(US47Main* M, ES47OmenChannel Channel, const TCHAR* What, bool bReal)
{
	using namespace S47FeltLocal;
	if (!On() || !M || !M->IsFreeform() || !M->Player || !What) return;
	FState& S = G();
	const FString Said(What);
	if (Channel == ES47OmenChannel::Lamp && Said.Contains(TEXT("lamp cut out")) && S.Now - S.LampAt >= LampGap)
	{
		const FString Room = RoomHere(M);
		if (!Room.IsEmpty())
		{
			if (RoomOut(M, Room, LampOutSecs, false))
			{
				S.LampAt = S.Now;
				UE_LOG(LogS47Felt, Display, TEXT("S47: felt lamp: the %s room's light out for %.1f s with the flashlight (%s)"), *Room, LampOutSecs, bReal ? TEXT("something real") : TEXT("ordinary"));
			}
			return;
		}
		TArray<FVector> Lit; Lamps(M, Lit);
		const FVector Eye = S47Three::ToThree(M->Player->EyeUE());
		const int32 I = NearestLamp(Eye, Lit, LampNearM);
		if (I != INDEX_NONE)
		{
			S.LampAt = S.Now;
			LampOut(Lit[I], LampOutSecs);
			UE_LOG(LogS47Felt, Display, TEXT("S47: felt lamp: the yard lamp at %.1f %.1f (%.0f m off) out for %.1f s with the flashlight (%s)"), Lit[I].X, Lit[I].Z, Level2D(Eye, Lit[I]), LampOutSecs, bReal ? TEXT("something real") : TEXT("ordinary"));
		}
		return;
	}
	if (Channel == ES47OmenChannel::Hush && Said.StartsWith(TEXT("the crickets stopped")) && S.Now - S.HushAt >= HushGap && M->Audio && M->Audio->Night.IsValid())
	{
		// REVIEW F6: the full silence follows the crickets really stopping for something; an ordinary yard gust gets it once a night, not every time
		const int32 NightNo = M->Freeform ? FS47FreeformSession::NightOf(M->Freeform->Clock()) : 0;
		if (!bReal && S.GustHushNight == NightNo) return;
		if (!bReal) S.GustHushNight = NightNo;
		S.HushAt = S.Now; S.HushUntil = S.Now + HushSecs;
		FS47Ambience& Night = *M->Audio->Night;
		// at once and to nothing, held HushSecs, then back over a few seconds; an ordinary gust leaves the indoor bed alone, as the soundscape does
		if (bReal) Night.Hush(HushSecs, 0.0, .03, 3.0);
		else { auto Keep = MoveTemp(Night.OnHush); Night.OnHush = nullptr; Night.Hush(HushSecs, 0.0, .03, 3.0); Night.OnHush = MoveTemp(Keep); }
		UE_LOG(LogS47Felt, Display, TEXT("S47: felt crickets: the night's bed to nothing for %.0f s (%s)"), HushSecs, bReal ? TEXT("something real") : TEXT("ordinary"));
	}
}

void S47FeltEvents::Step(US47Main* M, double Dt)
{
	using namespace S47FeltLocal;
	FState& S = G();
	if (!On()) { if (S.Any() || S.HushUntil > S.Now) Release(M); return; }
	if (FMath::IsFinite(Dt) && Dt > 0) S.Now += FMath::Min(Dt, .25);
	S.bCalm = M && M->Flow && M->Flow->bCalmFlash;
	S.Pass.RemoveAll([&](const FPass& O) { return O.Until < S.Now; });
	S.Lamps.RemoveAll([&](const FLampFx& L) { return S.Now - L.Start >= L.Secs; });
	for (int32 I = S.Rooms.Num() - 1; I >= 0; --I)
	{
		FRoomFx& R = S.Rooms[I];
		const double T = S.Now - R.Start;
		// REVIEW F4: another (the night operator, a world command) has put the room out or lit it since our last call: it is theirs now
		if (!M || !M->RoomLights || M->RoomLights->DarkSerialOf(R.Room) != R.Serial) { S.Rooms.RemoveAt(I); continue; }
		// out: dark for its seconds; a jump: dark .12 s, lit .2 s, dark .1 s, lit
		const bool bDark = T < R.Secs && (!R.bJump || T < .12 || (T >= .32 && T < .42));
		if (bDark != R.bDark) { M->RoomLights->SetDark(R.Room, bDark); R.bDark = bDark; R.Serial = M->RoomLights->DarkSerialOf(R.Room); }
		if (T >= R.Secs) { if (R.bDark) M->RoomLights->SetDark(R.Room, false); S.Rooms.RemoveAt(I); }
	}
}

void S47FeltEvents::Release(US47Main* M)
{
	using namespace S47FeltLocal;
	FState& S = G();
	// rooms relit only where the darkness is still ours (REVIEW F4)
	for (const FRoomFx& R : S.Rooms) if (R.bDark && M && M->RoomLights && M->RoomLights->DarkSerialOf(R.Room) == R.Serial) M->RoomLights->SetDark(R.Room, false);
	S.Rooms.Reset(); S.Lamps.Reset(); S.Pass.Reset();
	// a held silence let go (REVIEW F6): the night's bed back at once
	if (S.HushUntil > S.Now && M && IsValid(M->Audio) && M->Audio->Night.IsValid()) M->Audio->Night->Hush(0, 1, .3, .3);
	S.HushUntil = -1; S.GustHushNight = MIN_int32;
	// the Director's far figure hidden and its felt state let go (REVIEW F3)
	if (M && M->Freeform && M->Freeform->Director) M->Freeform->Director->ResetFelt();
}

// ---------- self test ----------

bool S47FeltEvents::SelfTest(TArray<FString>& Lines)
{
	using namespace S47FeltLocal;
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s felt events: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };

	// dusk_orb: in from 49 m (the d254 yard) to about 29, from 120 to 42, never pushed out from 20; up in the view band; the same bearing
	const FVector Eye(12, 1.62, 0);
	auto Dist = [&](const FVector& P) { return Level2D(P, Eye); };
	auto Elev = [&](const FVector& P) { return FMath::RadiansToDegrees(FMath::Atan2(P.Y - Eye.Y, Dist(P))); };
	const FVector Home(-3.25, 2.2, -47);
	bool bIn = true, bBand = true, bBearing = true;
	for (double Age = 0; Age < 300; Age += 7)
	{
		const FVector P = OrbPull(Home, Eye, Age, 0);
		bIn &= Dist(P) >= OrbNearM - OrbDriftM - .01 && Dist(P) <= OrbFarM + OrbDriftM + .01;
		bBand &= Elev(P) >= 6 && Elev(P) <= 14;
		bBearing &= InViewBand(Eye, Home - Eye, P, 10);
	}
	Check(bIn && bBand && bBearing, TEXT("dusk_orb: the light from 49 m comes in to 28-42 m, 6 to 14 degrees over the eye, on the same bearing (within 10 degrees) all visit"));
	const FVector Far = OrbPull(FVector(12, 2.2, -120), Eye, 0, 0), Near = OrbPull(FVector(12, 2.2, -20), Eye, 0, 0);
	Check(FMath::Abs(Dist(Far) - OrbFarM) < OrbDriftM + .01 && FMath::Abs(Dist(Near) - 20) < OrbDriftM + .01 && Near.Y >= 2.2,
		TEXT("dusk_orb: from 120 m to 42; from 20 m it stays at 20 (never pushed away) and is never lowered"));

	// observer: near contact only from night 5 and 22:00; the figure 40-60 m off in the band, in front of a lamp when one is there
	Check(!NearContactAllowed(1, 28.4) && !NearContactAllowed(4, 23) && !NearContactAllowed(5, 21.5) && NearContactAllowed(5, 22) && NearContactAllowed(9, 28.4),
		TEXT("observer: night 1 at 04:24 keeps far; night 5 from 22:00 may come near"));
	const FVector Fwd(0, -.1, -1);
	TArray<FVector> Lit = { FVector(14, 4, -55), FVector(12, 4, 30), FVector(60, 4, -10) };
	FVector Spot; bool bLamp = false;
	const bool bSpot = FigureSpot(Eye, Fwd, Lit, Spot, &bLamp);
	Check(bSpot && bLamp && Dist(Spot) >= FigNearM && Dist(Spot) <= FigFarM && InViewBand(Eye, Fwd, Spot, FigHalfDeg) && Level2D(Spot, Lit[0]) < FigLampBack + .01,
		TEXT("observer: in front of the lamp 55 m ahead, at the edge of its light, 40-60 m off and in the view band (not the one behind nor the one off to the side)"));
	TArray<FVector> Spots; TArray<bool> AtLamp;
	FigureSpots(Eye, Fwd, Lit, Spots, AtLamp);
	bool bSpotsOk = Spots.Num() == 6 && AtLamp.Num() == 6 && AtLamp[0] && !AtLamp[1];
	for (const FVector& P : Spots) bSpotsOk &= Dist(P) >= FigNearM && Dist(P) <= FigFarM && InViewBand(Eye, Fwd, P, FigHalfDeg);
	Check(bSpotsOk && ObserverKeptFar(1) && ObserverKeptFar(4) && !ObserverKeptFar(5),
		TEXT("observer: the places to try, the lamp's first then five out in the dark, all 40-60 m and in the band; kept far before night 5 only"));
	TArray<FVector> None;
	const bool bAhead = FigureSpot(Eye, Fwd, None, Spot, &bLamp);
	Check(bAhead && !bLamp && FMath::Abs(Dist(Spot) - 50) < .01 && InViewBand(Eye, Fwd, Spot, 1) && !FigureSpot(Eye, FVector(0, 1, 0), None, Spot),
		TEXT("observer: no lamp in the band: 50 m straight ahead; looking straight up: no spot"));

	// the lamps: a pass never dips more than three times a second; out is out and comes back; a swing dies away
	int32 Dips = 0; bool bWas = false, bRate = true; double First = -1;
	for (double T = 0; T < 30; T += .01)
	{
		const bool bDip = PassFlicker(T, 1234u, false) < .5f;
		if (bDip && !bWas) { ++Dips; if (First >= 0 && T - First < .3) bRate = false; First = T; }
		bWas = bDip;
	}
	bool bCalm = true;
	for (double T = 0; T < 10; T += .05) bCalm &= PassFlicker(T, 1234u, true) >= .55f - 1e-4f;
	Check(Dips > 10 && bRate && bCalm, FString::Printf(TEXT("a light passing: %d dips in 30 s, never two within 0.3 s; with calm flashes a slow sag, never below 0.55"), Dips));
	Check(OutLevel(-.1, 3.5, false) == 1.f && OutLevel(1.5, 3.5, false) == 0.f && OutLevel(3.5, 3.5, false) == 1.f && OutLevel(3.3, 3.5, false) > 0.f && OutLevel(3.3, 3.5, false) < 1.f
		&& SwayDeg(0, 4, 7) == 0 && FMath::Abs(SwayDeg(.33, 4, 7)) > 3 && SwayDeg(4, 4, 7) == 0 && FMath::Abs(SwayDeg(3.6, 4, 7)) < 1,
		TEXT("a lamp out: dark in the middle, striking back at the end, itself again after; a swing big at first, dying away"));

	// the switch: 0 leaves every lamp exactly as it is; 1 takes the lamp put out
	IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.events.Felt"));
	FState Keep = G(); G() = FState();
	const FVector LampThree(5, 4, -9);
	LampOut(LampThree, 3.5); LampSwing(LampThree, 4, 7);
	G().Now += 1.5;
	// the on half with the switch forced on (REVIEW F8), the off half with it 0, then it is put back as it was
	const int32 Was = Var ? Var->GetInt() : 1;
	if (Var) Var->Set(1, ECVF_SetByCode);
	const bool bOnTaken = On();
	const float KOn = bOnTaken ? LampFactor(S47Three::ToUE(LampThree)) : 0.f, KOther = bOnTaken ? LampFactor(S47Three::ToUE(FVector(40, 4, -9))) : 1.f;
	const FRotator SwOn = bOnTaken ? LampSway(S47Three::ToUE(LampThree)) : FRotator(1, 0, 0);
	if (Var) Var->Set(0, ECVF_SetByCode);
	const bool bOffTaken = !On(); // (a console setting outranks the code's: then the off half is not asked)
	const float KOff = bOffTaken ? LampFactor(S47Three::ToUE(LampThree)) : 1.f;
	const FRotator SwOff = bOffTaken ? LampSway(S47Three::ToUE(LampThree)) : FRotator::ZeroRotator;
	if (Var) Var->Set(Was, ECVF_SetByCode);
	G() = Keep;
	Check(Var && KOn == 0.f && KOther == 1.f && !SwOn.IsNearlyZero() && KOff == 1.f && SwOff.IsNearlyZero(),
		TEXT("s47.events.Felt 0: a lamp put out and swung stays exactly as its owner has it (factor 1, no swing); 1: out, and only that lamp"));
	return bOk;
}
