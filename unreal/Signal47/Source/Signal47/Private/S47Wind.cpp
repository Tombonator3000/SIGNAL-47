#include "S47Wind.h"
#include "HAL/PlatformTime.h"

namespace S47Wind
{
FWind& Wind()
{
	static FWind W;
	return W;
}

void WindAt(double T)
{
	FWind& W = Wind();
	W.Time = T;
	W.Strength = 0.07 * (0.75 + 0.2 * FMath::Sin(T * 0.11) + 0.15 * FMath::Sin(T * 0.37 + 1.3));
	const double A = 0.64 + 0.18 * FMath::Sin(T * 0.023);
	W.Dir = FVector2D(FMath::Cos(A), FMath::Sin(A));
}

void Storm(double K, const FVector2D& Dir)
{
	const double S = FMath::Clamp(K, 0.0, 1.0);
	if (S <= 0 || Dir.SizeSquared() < 1e-8) return;
	FWind& W = Wind();
	// harder in the gusts as well as on the whole, so that the brush whips rather than leans
	W.Strength *= 1 + 2.5 * S * (0.85 + 0.15 * FMath::Sin(W.Time * 1.3));
	const FVector2D Blend = W.Dir * (1 - S) + Dir.GetSafeNormal() * S;
	if (Blend.SizeSquared() > 1e-8) W.Dir = Blend.GetSafeNormal();
}

namespace { struct FGustFor { double K = 0, Start = -1, Len = 0; FVector2D Dir = FVector2D::ZeroVector; }; FGustFor& GustNowState() { static FGustFor G; return G; } }

double GustEnvelope(double T, double Seconds)
{
	if (!(Seconds > 0) || !(T >= 0) || T >= Seconds) return 0;
	return FMath::Sin(UE_DOUBLE_PI * T / Seconds);
}

void GustFor(double K, const FVector2D& Dir, double Seconds)
{
	if (!(K > 0) || !(Seconds > 0) || Dir.SizeSquared() < 1e-8) return;
	FGustFor& G = GustNowState();
	G.K = FMath::Clamp(K, 0.0, 1.0); G.Dir = Dir.GetSafeNormal(); G.Start = FPlatformTime::Seconds(); G.Len = Seconds;
}

void Gusting()
{
	FGustFor& G = GustNowState();
	if (G.Start < 0) return;
	const double E = GustEnvelope(FPlatformTime::Seconds() - G.Start, G.Len);
	if (E <= 0) { G.Start = -1; return; }
	Storm(G.K * E, G.Dir);
}
}
