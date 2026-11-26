// LADDERS-20261126: climbing the ladders that lead somewhere (S47Ladders.h).
#include "S47Ladders.h"

#include "S47Walker.h"
#include "S47Main.h"
#include "S47Web.h"
#include "S47Inter.h"
#include "S47Audio.h"
#include "S47Three.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47CaseFieldTests.h"
#include "S47FarmBuildings.h"
#include "S47FarmWorld.h"
#include "S47Flow.h"
#include "S47World.h"
#include "S47Startup.h"
#include "S47UI.h"
#include "S47Json.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Ladders, Log, All);

static TAutoConsoleVariable<int32> CvLadders(TEXT("s47.play.Ladders"), 1,
	TEXT("LADDERS-20261126 (Tom 26 Nov): 1 the barn's loft ladder and SARO's roof ladder can be climbed (Use or walk into it; Forward/Back, Jump lets go); 0 as before (looked at only)."));

namespace
{
	double LadderSmooth(double X) { X = FMath::Clamp(X, 0., 1.); return X * X * (3 - 2 * X); }
	double LadderTurn(double From, double To, double K) { return From + FMath::UnwindRadians(To - From) * K; }
	FVector2D LadderRight(const FVector2D& Fwd) { return FVector2D(Fwd.Y, -Fwd.X); }
	FVector2D LadderFlat(const FVector& P) { return FVector2D(P.X, P.Z); }
	// barn.py's measures (its own metres: x east, y north, z up over the anchor)
	constexpr double LadderBarnFloor = .11, LadderBarnLoft = 2.81, LadderBarnLadderX = 1.0, LadderBarnLadderY = .595, LadderBarnRails = 3.30;
	// the bay between the plates over the post rows (x -1.2, 4.8, .16 wide) and the tie beams (y 1.35, 3.85, .16 wide)
	constexpr double LadderLoftU0 = -1.12, LadderLoftU1 = 4.72, LadderLoftV0 = 1.43, LadderLoftV1 = 3.77;
	constexpr double LadderEave = 3.9, LadderPitch = .445, LadderMidX = 1.8, LadderHalfW = 6.2, LadderRafter = .18;
	const double LadderPlatesX[] = { -4.4, -1.2, 4.8, 7.83 }, LadderTiesY[] = { -3.65, -1.15, 1.35, 3.85 };
}

bool FS47Ladders::Enabled() { return CvLadders.GetValueOnGameThread() != 0; }

bool FS47Ladders::InDeck(const FDeck& D, double X, double Z, double Radius)
{
	const FVector2D P = FVector2D(X, Z) - D.O;
	const double U = FVector2D::DotProduct(P, D.U), V = FVector2D::DotProduct(P, D.V), E = 1e-6;
	if (U < D.U0 + Radius - E || U > D.U1 - Radius + E || V < D.V0 + Radius - E || V > D.V1 - Radius + E) return false;
	for (const FBox2D& B : D.Blocks)
		if (U > B.Min.X - Radius && U < B.Max.X + Radius && V > B.Min.Y - Radius && V < B.Max.Y + Radius) return false;
	return true;
}

double FS47Ladders::ClimbTo(double Feet, double Up, double Dt, double Bottom, double TopFeetY)
{
	return FMath::Clamp(Feet + FMath::Clamp(Up, -1., 1.) * Speed * Dt, Bottom, FMath::Max(Bottom, TopFeetY));
}

double FS47Ladders::ClampYaw(double Yaw, double Around, double Half)
{
	return Around + FMath::Clamp(FMath::UnwindRadians(Yaw - Around), -Half, Half);
}

bool FS47Ladders::RayHits(const FLadder& L, const FVector& Eye, const FVector& Dir, double ReachM)
{
	// the ladder as a box round its rung line: 60 cm wide, 16 deep, from its foot to the rails' top
	const FVector2D Rt = LadderRight(L.Fwd), P = LadderFlat(Eye) - L.Rung, D2 = LadderFlat(Dir);
	const double Pu = FVector2D::DotProduct(P, Rt), Pv = FVector2D::DotProduct(P, L.Fwd), Py = Eye.Y;
	const double Du = FVector2D::DotProduct(D2, Rt), Dv = FVector2D::DotProduct(D2, L.Fwd), Dy = Dir.Y;
	double Enter = 0, Leave = ReachM + 1.;
	auto Slab = [&](double O, double Dd, double Lo, double Hi)
	{
		if (FMath::Abs(Dd) < 1e-9) return O >= Lo && O <= Hi;
		double A = (Lo - O) / Dd, B = (Hi - O) / Dd;
		if (A > B) Swap(A, B);
		Enter = FMath::Max(Enter, A); Leave = FMath::Min(Leave, B);
		return Enter <= Leave;
	};
	if (!Slab(Pu, Du, -.3, .3) || !Slab(Pv, Dv, -.08, .08) || !Slab(Py, Dy, L.Bottom, L.Top + L.Above)) return false;
	// within reach along the ground from the eye
	const FVector Hit = Eye + Dir * Enter;
	return FVector2D::Distance(LadderFlat(Hit), LadderFlat(Eye)) <= ReachM;
}

void FS47Ladders::Barn(const FVector2D& Origin, double Yaw, double Anchor, FLadder& L, FDeck& D)
{
	// S47FarmBuildings ToRoad: road = (X + x cos - y sin, Z - x sin - y cos)
	const double C = FMath::Cos(Yaw), N = FMath::Sin(Yaw);
	D = FDeck();
	D.Id = TEXT("deck:barnLoft"); D.O = Origin; D.U = FVector2D(C, -N); D.V = FVector2D(-N, -C);
	D.U0 = LadderLoftU0; D.U1 = LadderLoftU1; D.V0 = LadderLoftV0; D.V1 = LadderLoftV1; D.Y = Anchor + LadderBarnLoft;
	// the hay on the loft (ArtSource/Lived/farmyard/yard_props.py barn_dressing): the big stack over the back half (6 x 6 bales round
	// x 4.25, y 3.6) and the one bale by the ladder (x .2, y 1.7, turned .5); the walk is the gangway between them
	D.Blocks.Add(FBox2D(FVector2D(1.46, 2.19), FVector2D(7.04, 5.01)));
	D.Blocks.Add(FBox2D(FVector2D(-.32, 1.27), FVector2D(.72, 2.13)));
	L = FLadder();
	L.Id = TEXT("ladder:barn"); L.Rung = Origin + D.U * LadderBarnLadderX + D.V * LadderBarnLadderY; L.Fwd = D.V;
	L.Bottom = Anchor + LadderBarnFloor; L.Top = D.Y; L.Back = .42; L.Land = 1.16; L.Above = LadderBarnRails - LadderBarnLoft; L.bMetal = false;
}

double FS47Ladders::LoftHeadroom(double X, double Y)
{
	// barn.py: the rafters' under side over the main aisle, the plates (EAVE - .4) and the ties (EAVE - .22), a body's half width round them
	constexpr double Body = .27;
	double Over = LadderEave + LadderPitch * (LadderHalfW - FMath::Abs(X - LadderMidX)) - LadderRafter;
	for (const double Px : LadderPlatesX) if (FMath::Abs(X - Px) < .08 + Body - 1e-3) Over = FMath::Min(Over, LadderEave - .4);
	for (const double Ty : LadderTiesY) if (FMath::Abs(Y - Ty) < .08 + Body - 1e-3) Over = FMath::Min(Over, LadderEave - .22);
	return Over - LadderBarnLoft;
}

void FS47Ladders::Saro(double Ground, FLadder& L, FDeck& D)
{
	// S47SaroClip: the control room's walls x -6.3..6.3, z -4.8..4.8; its flat roof (FS47CaseFieldTests' RoofY)
	D = FDeck();
	D.Id = TEXT("deck:saroRoof"); D.O = FVector2D::ZeroVector; D.U = FVector2D(1, 0); D.V = FVector2D(0, 1);
	D.U0 = -6.3; D.U1 = 6.3; D.V0 = -4.8; D.V1 = 4.8; D.Y = FS47CaseFieldTests::RoofTop();
	L = FLadder();
	L.Id = TEXT("ladder:saro"); L.Rung = FS47CaseFieldTests::RoofLadder(); L.Fwd = FVector2D(0, 1);
	L.Bottom = Ground; L.Top = D.Y; L.Back = .42; L.Land = .62; L.Above = 1.0; L.bMetal = true; L.bOutdoors = true;
}

void FS47Ladders::Refresh(const AS47Walker& W)
{
	const double Now = FPlatformTime::Seconds();
	const FString Area = W.Web.IsValid() ? W.Web->Area() : FString();
	// on a ladder or deck of another area (moved there without Place): let go of both
	if (Engaged() && Area != Cur.Area)
	{
		UE_LOG(LogS47Ladders, Display, TEXT("S47: ladder %s: the walker is now in %s, not %s: let go"), *Cur.Id, *Area, *Cur.Area);
		Release();
	}
	if (!Enabled() && !Engaged()) { List.Reset(); DeckList.Reset(); ListArea.Reset(); return; }
	if (Area == ListArea && Now - ListAt < 2.0) return;
	ListArea = Area; ListAt = Now;
	List.Reset(); DeckList.Reset();
	// the ladder the player is on, or whose deck they stand on, stays listed while they are up there (a case test ended, the farm's
	// buildings not shown for a moment): the way down is never taken away
	ON_SCOPE_EXIT
	{
		if (Engaged() && !List.ContainsByPredicate([this](const FLadder& X) { return X.Id == Cur.Id; }))
		{
			FLadder Keep = Cur; Keep.Deck = DeckList.Add(Deck); Cur.Deck = Keep.Deck; List.Add(Keep);
		}
	};
	const US47Main* M = US47Main::Get(&W);
	if (!M || !M->IsFreeform() || Area.IsEmpty()) return;
	if (Area == TEXT("saro") && M->Freeform && M->Freeform->CaseField && M->Freeform->CaseField->LadderShown())
	{
		FLadder L; FDeck D; Saro(0, L, D);
		const FVector2D S = StandPoint(L);
		L.Bottom = W.GroundAt(S.X, S.Y, L.Top + .3); L.Area = Area;
		L.Deck = DeckList.Add(D); List.Add(L);
	}
	if ((Area == TEXT("saro") || Area == TEXT("road") || Area == TEXT("diner")) && S47FarmBuildings::Available() && S47FarmWorld::BuildingsShown(M))
	{
		for (const S47FarmBuildings::FSite& Site : S47FarmBuildings::Sites())
		{
			if (FCString::Strcmp(Site.Name, TEXT("barn")) != 0) continue;
			const FVector Origin = S47FarmWorld::RoadToArea(Area, FVector(Site.X, 0, Site.Z));
			const FVector Anchor = S47FarmWorld::RoadToArea(Area, S47FarmBuildings::Anchor(Site));
			FLadder L; FDeck D; Barn(FVector2D(Origin.X, Origin.Z), Site.Yaw, Anchor.Y, L, D); L.Area = Area;
			L.Deck = DeckList.Add(D); List.Add(L);
			break;
		}
	}
}

bool FS47Ladders::DeckWalkable(double X, double Z, double Radius) const { return OnDeck() && InDeck(Deck, X, Z, Radius); }

bool FS47Ladders::DeckFloor(double X, double Z, double& OutY) const
{
	if (!OnDeck() || !InDeck(Deck, X, Z, 0)) return false;
	OutY = Deck.Y;
	return true;
}

FString FS47Ladders::Aim(const AS47Walker& W, const FVector& Eye, const FVector& Dir) const
{
	if (Attached()) return FString();
	for (const FLadder& L : List)
	{
		const double V = FVector2D::DotProduct(LadderFlat(Eye) - L.Rung, L.Fwd);
		if (OnDeck())
		{
			if (!DeckList.IsValidIndex(L.Deck) || DeckList[L.Deck].Id != Deck.Id || FMath::Abs(W.FloorY - L.Top) > .35 || V < .05) continue;
		}
		else if (!Enabled() || FMath::Abs(W.FloorY - L.Bottom) > .7 || V > -.05) continue;
		if (RayHits(L, Eye, Dir, Reach)) return L.Id;
	}
	return FString();
}

bool FS47Ladders::FootSpot(const AS47Walker& W, const FLadder& L, FVector2D& Out)
{
	const FVector2D S = StandPoint(L), Rt = LadderRight(L.Fwd);
	for (double Back = 0; Back <= 1.5 + 1e-9; Back += .05)
		for (const double Side : { 0., -.15, .15, -.3, .3 })
		{
			const FVector2D P = S - L.Fwd * Back + Rt * Side;
			if (W.Walkable(P.X, P.Y)) { Out = P; return true; }
		}
	return false;
}

void FS47Ladders::Attach(AS47Walker& W, const FLadder& L, bool bTop)
{
	const FVector2D S = StandPoint(L), P = LadderFlat(W.Pos);
	if (bTop)
	{
		// the foot must be ground the walker can walk away from
		const int32 Was = DeckOn; DeckOn = -1;
		// (the climber's stand point can be just off the walk zones, SARO's against its north wall: the nearest walkable ground back
		// from it is where the feet go when they step off)
		FVector2D Foot;
		if (!FootSpot(W, L, Foot)) { DeckOn = Was; UE_LOG(LogS47Ladders, Display, TEXT("S47: ladder %s: no walkable ground within 1.5 m of its foot %.2f %.2f; staying on the deck"), *L.Id, S.X, S.Y); return; }
		Cur = L; FeetFrom = W.FloorY; FeetTo = TopFeet(L); Dur = .8; Entry = Foot;
	}
	else
	{
		Cur = L; Cur.Bottom = FMath::Abs(W.FloorY - L.Bottom) < .7 ? W.FloorY : L.Bottom; // the floor the feet are on
		FeetFrom = FeetTo = Cur.Bottom; Dur = .45; DeckOn = -1;
		// where the feet go back to (step off, let go, a save): where they came from when that is walk-zone ground, else the nearest
		// walkable ground behind the stand point (SARO's ground by its north wall is off the yard's zones for the last metre)
		Entry = P;
		if (FVector2D Foot; !W.Walkable(P.X, P.Y) && FootSpot(W, L, Foot)) Entry = Foot;
	}
	if (DeckList.IsValidIndex(L.Deck)) Deck = DeckList[L.Deck];
	From = P; To = S; YawFrom = W.Yaw; YawTo = YawOf(L.Fwd); T = 0; Moved = 0; FeetY = FeetFrom; bFromTop = bTop; bWaitUp = bTop;
	Phase = EPhase::Mount;
	UE_LOG(LogS47Ladders, Display, TEXT("S47: ladder %s: taken hold of from the %s at %.2f %.2f, feet %.2f (foot %.2f, top %.2f)"), *L.Id, bTop ? TEXT("top") : TEXT("foot"), P.X, P.Y, FeetY, Cur.Bottom, Cur.Top);
}

bool FS47Ladders::Use(AS47Walker& W, const FString& Id)
{
	if (Attached()) return false;
	for (const FLadder& L : List)
	{
		if (L.Id != Id) continue;
		if (OnDeck()) { if (DeckList.IsValidIndex(L.Deck) && DeckList[L.Deck].Id == Deck.Id) { Attach(W, L, true); return Attached(); } return false; }
		if (!Enabled() || W.InAir()) return false;
		Attach(W, L, false);
		return Attached();
	}
	return false;
}

void FS47Ladders::WalkInto(AS47Walker& W, double Mx, double Mz)
{
	if (Attached() || W.InAir() || Mz > -.5 || FMath::Abs(Mx) > .6) return;
	for (const FLadder& L : List)
	{
		const FVector2D P = LadderFlat(W.Pos) - L.Rung;
		const double U = FVector2D::DotProduct(P, LadderRight(L.Fwd)), V = FVector2D::DotProduct(P, L.Fwd);
		if (FMath::Abs(U) > .35) continue;
		if (OnDeck())
		{
			if (!DeckList.IsValidIndex(L.Deck) || DeckList[L.Deck].Id != Deck.Id) continue;
			if (FMath::Abs(FMath::UnwindRadians(W.Yaw - YawOf(L.Fwd) - UE_DOUBLE_PI)) < .7 && V < L.Land + .12) { Attach(W, L, true); return; }
		}
		else if (Enabled() && FMath::Abs(FMath::UnwindRadians(W.Yaw - YawOf(L.Fwd))) < .6 && V > -L.Back - .3 && V < .1 && FMath::Abs(W.FloorY - L.Bottom) < .7)
		{
			Attach(W, L, false); return;
		}
	}
}

void FS47Ladders::RungSound(AS47Walker& W)
{
	US47Main* M = US47Main::Get(&W);
	if (!M || !M->Audio) return;
	bHand = !bHand;
	const FVector At = S47Three::ToUE(Cur.Rung.X, FeetY + (bHand ? 1.5 : .1), Cur.Rung.Y);
	if (Cur.bMetal) M->Audio->Play(TEXT("door_metal"), bHand ? .07f : .12f, At, bHand ? 2.1f : 1.6f); // the case climb's knock on steel
	else
	{
		// a boot or a hand on a wooden rung: the walker's own wood step, softer for the hand
		const float Was = M->Audio->StepScale;
		M->Audio->StepScale = bHand ? .45f : .85f;
		M->Audio->Step(TEXT("wood"));
		M->Audio->StepScale = Was;
	}
}

bool FS47Ladders::Step(AS47Walker& W, double Dt, double Up, bool bLetGo, FVector& OutEye)
{
	Dt = FMath::Clamp(Dt, 0., .1);
	const FVector2D S = StandPoint(Cur);
	FVector2D XZ = S;
	switch (Phase)
	{
	case EPhase::None: return false;
	case EPhase::Mount:
	{
		T += Dt; const double K = LadderSmooth(T / Dur);
		XZ = FMath::Lerp(From, To, K); FeetY = FMath::Lerp(FeetFrom, FeetTo, K); W.Yaw = LadderTurn(YawFrom, YawTo, K);
		if (T >= Dur) Phase = EPhase::Climb;
		break;
	}
	case EPhase::Climb:
	{
		if (bLetGo) { LetGo(W); return false; }
		// taken hold of from the top by walking into it: Forward still held from the walk does not climb straight back up
		if (bWaitUp) { if (Up < .1) bWaitUp = false; else Up = 0; }
		const double Was = FeetY;
		FeetY = ClimbTo(FeetY, Up, Dt, Cur.Bottom, TopFeet(Cur));
		Moved += FMath::Abs(FeetY - Was);
		if (Moved >= RungStep) { Moved -= RungStep; RungSound(W); }
		W.Yaw = ClampYaw(W.Yaw, YawOf(Cur.Fwd), 1.3);
		const FVector2D Land = LandPoint(Cur);
		if (Up > .5 && FeetY >= TopFeet(Cur) - 1e-6 && InDeck(Deck, Land.X, Land.Y, W.Radius))
		{
			Phase = EPhase::OffTop; T = 0; Dur = .8; From = S; To = Land; FeetFrom = FeetY; FeetTo = Cur.Top;
		}
		else if (Up < -.5 && FeetY <= Cur.Bottom + 1e-6)
		{
			const FVector2D Off = S - Cur.Fwd * .12;
			Phase = EPhase::OffBottom; T = 0; Dur = .35; From = S; To = W.Walkable(Off.X, Off.Y) ? Off : W.Walkable(S.X, S.Y) ? S : Entry; FeetFrom = FeetTo = Cur.Bottom;
		}
		break;
	}
	case EPhase::OffTop:
	case EPhase::OffBottom:
	{
		T += Dt; const double K = LadderSmooth(T / Dur);
		XZ = FMath::Lerp(From, To, K);
		FeetY = FMath::Lerp(FeetFrom, FeetTo, K) + (Phase == EPhase::OffTop ? .18 * FMath::Sin(UE_DOUBLE_PI * K) : 0.); // up over the edge
		if (T >= Dur)
		{
			const bool bTop = Phase == EPhase::OffTop;
			Phase = EPhase::None; DeckOn = bTop ? Cur.Deck : -1;
			W.Pos.X = To.X; W.Pos.Z = To.Y; W.FloorY = FeetTo; W.MoveFrom = W.Pos;
			RungSound(W);
			UE_LOG(LogS47Ladders, Display, TEXT("S47: ladder %s: stepped off at the %s, %.2f %.2f, floor %.2f"), *Cur.Id, bTop ? TEXT("top onto the deck") : TEXT("foot"), To.X, To.Y, FeetTo);
			return false;
		}
		break;
	}
	}
	W.Pos.X = XZ.X; W.Pos.Z = XZ.Y; W.MoveFrom = W.Pos; W.FloorY = FeetY;
	// a small give of the eye with each rung, and a little sideways as the weight goes from one hand to the other
	const double Ph = FeetY / RungStep * UE_DOUBLE_PI;
	const double Bob = W.bHeadMotion && Phase == EPhase::Climb ? .012 * FMath::Sin(Ph) : 0., Sway = W.bHeadMotion && Phase == EPhase::Climb ? .008 * FMath::Sin(Ph * .5) : 0.;
	const FVector2D Rt = LadderRight(Cur.Fwd) * Sway;
	OutEye = FVector(XZ.X + Rt.X, FeetY + W.Eye + Bob, XZ.Y + Rt.Y);
	return true;
}

void FS47Ladders::LetGo(AS47Walker& W)
{
	if (!Attached()) return;
	const FVector2D S = StandPoint(Cur), Off = S - Cur.Fwd * .1;
	const double Height = FMath::Max(0., FeetY - Cur.Bottom);
	Phase = EPhase::None; DeckOn = -1;
	const FVector2D At = W.Walkable(Off.X, Off.Y) ? Off : W.Walkable(S.X, S.Y) ? S : Entry;
	W.Pos.X = At.X; W.Pos.Z = At.Y; W.MoveFrom = W.Pos; W.FloorY = Cur.Bottom;
	if (Height > .05) W.Drop(Height);
	if (Height > 1.6) W.Shake = FMath::Max(W.Shake, FMath::Min(.8, .2 * Height)); // a hard landing jars
	UE_LOG(LogS47Ladders, Display, TEXT("S47: ladder %s: let go %.2f m up, down at %.2f %.2f"), *Cur.Id, Height, At.X, At.Y);
}

void FS47Ladders::Register(AS47Walker& W, US47Inter* Inter)
{
	if (!Inter) return;
	if (RegisteredWith.Get() == Inter && Inter->Get(TEXT("ladder:barn")) && Inter->Get(TEXT("ladder:saro"))) return;
	RegisteredWith = Inter;
	const TWeakObjectPtr<AS47Walker> Weak(&W);
	for (const TCHAR* Id : { TEXT("ladder:barn"), TEXT("ladder:saro") })
	{
		const FString Name = Id;
		FS47Interactable I;
		I.Id = Name; I.Range = Reach;
		I.Label = [Weak] { const AS47Walker* P = Weak.Get(); return !P || !P->Ladders ? FString() : FString(P->Ladders->OnDeck() ? TEXT("Climb down the ladder") : TEXT("Climb the ladder")); };
		I.Use = [Weak, Name] { if (AS47Walker* P = Weak.Get(); P && P->Ladders) P->Ladders->Use(*P, Name); };
		Inter->Add(I);
	}
}

bool FS47Ladders::SafeSpot(double& X, double& Z, double& Y) const
{
	if (!Engaged()) return false;
	// the walkable ground at its foot the climb began from or ends on (the stand point itself can be off the walk zones)
	X = Entry.X; Z = Entry.Y; Y = Cur.Bottom;
	return true;
}

bool FS47Ladders::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const FString& What) { Lines.Add(FString::Printf(TEXT("%s ladders: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), *What)); bOk &= bCond; };
	// the barn where it stands (S47FarmBuildings: road 136, 170, turned .12), its anchor at 1.0 for the sums
	FLadder B; FDeck BD; Barn(FVector2D(136, 170), .12, 1.0, B, BD);
	const FVector2D BS = StandPoint(B), BL = LandPoint(B);
	auto Local = [&](const FVector2D& P) { const FVector2D D = P - BD.O; return FVector2D(FVector2D::DotProduct(D, BD.U), FVector2D::DotProduct(D, BD.V)); };
	Check(Local(B.Rung).Equals(FVector2D(1.0, .595), 1e-6) && FVector2D::Distance(B.Rung, FVector2D(136.921, 169.285)) < .02,
		TEXT("the barn's ladder in the barn's metres (x 1.0, y .6) is the dressing list's loft ladder at road 136.92, 169.29"));
	Check(FMath::IsNearlyEqual(B.Bottom, 1.11) && FMath::IsNearlyEqual(B.Top, 3.81) && Local(BS).Y < .3 && Local(BS).Y > 0,
		TEXT("barn: from the dirt floor (.11) up to the loft boards (2.81); the climber stands in the aisle in front of it"));
	Check(InDeck(BD, BL.X, BL.Y, .27) && !InDeck(BD, BS.X, BS.Y, 0), TEXT("barn: the landing is on the loft, the foot is not"));
	{
		auto At = [&](double X, double Y) { return BD.O + BD.U * X + BD.V * Y; };
		const FVector2D Edge = At(1.0, 1.1), Tie = At(1.0, 1.35), Plate = At(4.8, 2.5), Low = At(-3.5, 3.0), Back = At(2.0, 4.5), Bay = At(.5, 3.0), Stack = At(3.0, 3.0);
		Check(!InDeck(BD, Edge.X, Edge.Y, .27) && !InDeck(BD, Tie.X, Tie.Y, .27) && !InDeck(BD, Plate.X, Plate.Y, .27) && !InDeck(BD, Low.X, Low.Y, .27)
			&& !InDeck(BD, Back.X, Back.Y, .27) && !InDeck(BD, Stack.X, Stack.Y, .27) && InDeck(BD, Bay.X, Bay.Y, .27),
			TEXT("barn loft: its open edge, the tie beams, the plates over the post rows, the low roof and the hay stacked up there hold the walker; the gangway between them is walked"));
		// every point the walker can stand on up there has a man's height clear over it (barn.py's roof, plates and ties)
		double Least = 1e9;
		for (double X = -4.4; X <= 7.9; X += .05) for (double Y = .95; Y <= 5.4; Y += .05)
		{
			const FVector2D P = At(X, Y);
			if (InDeck(BD, P.X, P.Y, .27)) Least = FMath::Min(Least, LoftHeadroom(X, Y));
		}
		Check(Least >= 1.75 && Least < 9 && LoftHeadroom(1.0, 1.35) < 1.0 && LoftHeadroom(-1.2, 2.5) < 1.0,
			FString::Printf(TEXT("barn loft: at least %.2f m clear overhead wherever it is walked (1.75 asked); the ties and plates are 0.87 and 0.69 m over the boards"), Least));
	}
	Check(FMath::IsNearlyEqual(YawOf(B.Fwd), .12, 1e-9) && FVector2D(-FMath::Sin(YawOf(B.Fwd)), -FMath::Cos(YawOf(B.Fwd))).Equals(B.Fwd, 1e-9),
		TEXT("the climber's yaw faces the ladder (the walker's forward is -sin, -cos)"));
	// SARO's roof ladder on the yard's ground (-.6)
	FLadder S; FDeck SD; Saro(-.6, S, SD);
	const FVector2D SS = StandPoint(S), SL = LandPoint(S);
	Check(SS.Y < -4.8 - .27 && InDeck(SD, SL.X, SL.Y, .27) && SL.Y > -4.8 && FMath::Abs(FMath::UnwindRadians(YawOf(S.Fwd) - UE_DOUBLE_PI)) < 1e-6,
		TEXT("SARO: the climber stands north of the wall's face (z -4.8), faces it, and lands on the control room's roof"));
	Check(!InDeck(SD, 6.2, 0, .27) && !InDeck(SD, 0, -4.7, .27) && InDeck(SD, 0, 0, .27) && !InDeck(SD, 0, 5.2, .27),
		TEXT("SARO roof: its edges hold (east, north, the annex side), its middle is walked"));
	// the climb: 1.2 m/s, held at both ends
	{
		double F = S.Bottom; int32 Rungs = 0; double Acc = 0, Time = 0;
		while (F < TopFeet(S) - 1e-9 && Time < 30) { const double Was = F; F = ClimbTo(F, 1, 1. / 60, S.Bottom, TopFeet(S)); Acc += F - Was; if (Acc >= RungStep) { Acc -= RungStep; ++Rungs; } Time += 1. / 60; }
		const double Span = TopFeet(S) - S.Bottom;
		Check(FMath::IsNearlyEqual(Time, Span / Speed, 1. / 30) && Rungs == int32(Span / RungStep + 1e-6) && FMath::IsNearlyEqual(F, TopFeet(S)),
			FString::Printf(TEXT("SARO: %.2f m up in %.2f s (%.1f m/s), %d rungs heard, held a quarter metre under the roof until the step off"), Span, Time, Speed, Rungs));
		Check(ClimbTo(S.Bottom, -1, .5, S.Bottom, TopFeet(S)) == S.Bottom && ClimbTo(1.0, 0, 1, S.Bottom, TopFeet(S)) == 1.0 && FMath::IsNearlyEqual(ClimbTo(1.0, -1, .5, S.Bottom, TopFeet(S)), .4),
			TEXT("down stops at the foot, nothing held keeps still, Back climbs down at the same pace"));
	}
	// the aim: from in front within reach, not from behind the wall, not from across the yard
	{
		const FVector Eye(SS.X, S.Bottom + 1.62, SS.Y - .4), Look = (FVector(S.Rung.X, S.Bottom + 1.2, S.Rung.Y) - Eye).GetSafeNormal();
		const FVector Far(SS.X, S.Bottom + 1.62, SS.Y - 2.5), LookFar = (FVector(S.Rung.X, S.Bottom + 1.2, S.Rung.Y) - Far).GetSafeNormal();
		const FVector Away = FVector(0, 0, -1);
		Check(RayHits(S, Eye, Look, Reach) && !RayHits(S, Far, LookFar, Reach) && !RayHits(S, Eye, Away, Reach),
			TEXT("Use reaches the ladder from within 1.2 m looking at it, not from 3 m, not looking away"));
		const FVector Top(SL.X, S.Top + 1.62, SL.Y), Down = (FVector(S.Rung.X, S.Top + .3, S.Rung.Y) - Top).GetSafeNormal();
		Check(RayHits(S, Top, Down, Reach), TEXT("from the roof, looking down at the ladder's top, it is in reach"));
	}
	Check(FMath::IsNearlyEqual(ClampYaw(UE_DOUBLE_PI + 2, UE_DOUBLE_PI, 1.3), UE_DOUBLE_PI + 1.3) && FMath::IsNearlyEqual(ClampYaw(UE_DOUBLE_PI - .4, UE_DOUBLE_PI, 1.3), UE_DOUBLE_PI - .4),
		TEXT("on the ladder the head turns at most 75 degrees from it"));
	// the saved place: a save while climbing or up on the deck puts Continue at the ladder's foot
	{
		FS47Ladders L; L.Cur = S; L.Entry = SS; L.Phase = EPhase::Climb; L.FeetY = 2.0;
		double X = 0, Z = 0, Y = 0;
		const bool bClimb = L.SafeSpot(X, Z, Y) && FMath::IsNearlyEqual(X, SS.X) && FMath::IsNearlyEqual(Z, SS.Y) && Y == S.Bottom;
		L.Phase = EPhase::None; L.DeckOn = 0;
		const bool bDeck = L.SafeSpot(X, Z, Y) && Y == S.Bottom;
		L.Release();
		Check(bClimb && bDeck && !L.SafeSpot(X, Z, Y) && !L.Engaged(), TEXT("not saved: on the ladder or its deck a save holds the ladder's foot; let go (Place), nothing"));
	}
	return bOk;
}

// ---------------------------------------------------------------- -S47LadderTest=<dir>

namespace
{
	struct FLadderRunState
	{
		bool bStarted = false, bDone = false, bMidShot = false, bMoved = false;
		int32 Stage = 0, Index = 0, Sub = 0, Passed = 0, Total = 0, Shots = 0;
		double Began = 0, At = 0, ShotAt = 0, Hold = 0;
		FString Dir;
		TArray<FString> Pending, Shot, Results;
		FS47Ladders::FLadder Cur;
	} LadderRun;

	void LadderPhoto(const FString& Name)
	{
		FString Clean; for (const TCHAR C : Name) Clean.AppendChar(FChar::IsAlnum(C) ? C : TEXT('-'));
		if (LadderRun.Pending.IsEmpty()) LadderRun.ShotAt = FPlatformTime::Seconds();
		LadderRun.Pending.Add(FString::Printf(TEXT("%02d-%s"), ++LadderRun.Shots, *Clean));
	}
	void LadderNote(bool bGood, const FString& What)
	{
		++LadderRun.Total; if (bGood) ++LadderRun.Passed;
		const FString Line = FString::Printf(TEXT("S47 LadderTest %s: %s"), bGood ? TEXT("PASS") : TEXT("FAIL"), *What);
		UE_LOG(LogS47Ladders, Display, TEXT("%s"), *Line); LadderRun.Results.Add(Line);
	}
	void LadderFinish(US47Main* M, const FString& Why)
	{
		if (LadderRun.bDone) return; LadderRun.bDone = true;
		if (M && M->Player) { M->Player->TestMove.Reset(); if (M->Player->Ladders) M->Player->Ladders->Release(); }
		const bool bAll = Why.IsEmpty() && LadderRun.Total > 0 && LadderRun.Passed == LadderRun.Total;
		const S47J::FObj O = S47J::New();
		S47J::Set(O, TEXT("status"), bAll ? TEXT("PASS") : TEXT("FAIL"));
		S47J::Set(O, TEXT("passed"), LadderRun.Passed); S47J::Set(O, TEXT("total"), LadderRun.Total); S47J::Set(O, TEXT("reason"), Why);
		S47J::Set(O, TEXT("seconds"), FPlatformTime::Seconds() - LadderRun.Began); S47J::Set(O, TEXT("results"), LadderRun.Results); S47J::Set(O, TEXT("shots"), LadderRun.Shot);
		S47J::Set(O, TEXT("method"), TEXT("Walker TestMove (Forward/Back) through AS47Walker's climb branch; Use by the eye's aim (FS47Ladders::Aim) and US47Inter::UseId; the top by walking into the deck's edge; let-go by FS47Ladders::LetGo (the Jump key's path); the save point by US47Flow::GameState."));
		S47J::Set(O, TEXT("limits"), TEXT("API-driven input, not a human playtest; Place only at each ladder's start; no aliens; the pictures need a look."));
		if (!LadderRun.Dir.IsEmpty()) FFileHelper::SaveStringToFile(S47J::Write(O, true), *(LadderRun.Dir / TEXT("result.json")));
		UE_LOG(LogS47Ladders, Display, TEXT("S47 LadderTest %s %d/%d %s (%s)"), bAll ? TEXT("PASS") : TEXT("FAIL"), LadderRun.Passed, LadderRun.Total, *Why, *LadderRun.Dir);
		FPlatformMisc::RequestExitWithStatus(false, bAll ? 0 : 1);
	}
	void LadderAimAt(AS47Walker* P, const FVector& Target)
	{
		const FVector D = Target - S47Three::ToThree(P->EyeUE());
		P->Yaw = FMath::Atan2(-D.X, -D.Z); P->Pitch = FMath::Atan2(D.Y, FVector2D(D.X, D.Z).Size());
	}
	FVector LadderDirThree(const FVector& U) { return FVector(U.X, U.Z, U.Y); }
}

void S47LadderTest::Update(AS47Web* Web)
{
	FString Dir;
	if (LadderRun.bDone || !FParse::Value(FCommandLine::Get(), TEXT("S47LadderTest="), Dir)) return;
	US47Main* M = Web ? US47Main::Get(Web) : nullptr; if (!M) return;
	const double Now = FPlatformTime::Seconds();
	if (!LadderRun.bStarted)
	{
		LadderRun.bStarted = true; LadderRun.Began = Now; LadderRun.At = Now;
		LadderRun.Dir = FPaths::ConvertRelativePathToFull(Dir); IFileManager::Get().MakeDirectory(*LadderRun.Dir, true);
		UE_LOG(LogS47Ladders, Display, TEXT("S47 LadderTest: pictures and result.json into %s"), *LadderRun.Dir);
	}
	if (Now - LadderRun.Began > 600) { LadderFinish(M, TEXT("time limit 600 s")); return; }
	if (!M->Flow || !M->World || !M->Player || !M->Inter || !M->Web || M->Flow->bStarting || S47Startup::Blocking() || M->World->bBusy) return;
	AS47Walker* P = M->Player.Get();
	if (!P->Ladders) return;
	if (!LadderRun.Pending.IsEmpty())
	{
		// the settled view, one picture at a time; the climb holds meanwhile
		P->TestMove.Reset();
		if (Now - LadderRun.ShotAt < .5) return;
		FScreenshotRequest::RequestScreenshot(LadderRun.Dir / (LadderRun.Pending[0] + TEXT(".png")), true, false);
		LadderRun.Shot.Add(LadderRun.Pending[0]); LadderRun.Pending.RemoveAt(0); LadderRun.ShotAt = Now; LadderRun.Hold = Now + .3; return;
	}
	if (Now < LadderRun.Hold) return;
	FS47Ladders& L = *P->Ladders;
	static const TCHAR* const Want[] = { TEXT("ladder:saro"), TEXT("ladder:barn") };
	if (LadderRun.Stage == 0)
	{
		// Freeform on foot at SARO
		if (M->Mode != US47Main::EMode::Play || !M->IsFreeform() || M->World->bDriving || M->Web->Area() != TEXT("saro")) { if (Now - LadderRun.At > 240) LadderFinish(M, TEXT("needs Freeform on foot at SARO (-S47Freeform)")); return; }
		if (M->UI) M->UI->Close(true);
		if (M->Freeform && M->Freeform->Director) M->Freeform->Director->Stop();
		LadderRun.Stage = 1; LadderRun.Index = 0; LadderRun.Sub = 0; LadderRun.At = Now; return;
	}
	if (LadderRun.Index >= int32(UE_ARRAY_COUNT(Want))) { LadderFinish(M, FString()); return; }
	const FString Id = Want[LadderRun.Index];
	const FString Tag = Id.Replace(TEXT("ladder:"), TEXT(""));
	auto Next = [&](bool bFailed)
	{
		P->TestMove.Reset();
		if (bFailed) L.Release();
		LadderRun.Index++; LadderRun.Sub = 0; LadderRun.bMidShot = false; LadderRun.At = Now;
	};
	if (LadderRun.Sub == 0)
	{
		// find it (the barn's is listed where the farm's buildings show: go there first)
		L.Invalidate(); L.Refresh(*P);
		const FS47Ladders::FLadder* Found = L.Ladders().FindByPredicate([&](const FS47Ladders::FLadder& X) { return X.Id == Id; });
		if (!Found)
		{
			if (Id == TEXT("ladder:barn") && !LadderRun.bMoved)
			{
				for (const S47FarmBuildings::FSite& Site : S47FarmBuildings::Sites()) if (FCString::Strcmp(Site.Name, TEXT("barn")) == 0)
				{
					const FVector O = S47FarmWorld::RoadToArea(M->Web->Area(), FVector(Site.X, 0, Site.Z));
					FS47Ladders::FLadder B; FS47Ladders::FDeck D; FS47Ladders::Barn(FVector2D(O.X, O.Z), Site.Yaw, 0, B, D);
					const FVector2D At = FS47Ladders::StandPoint(B) - B.Fwd * .9;
					P->Place(At.X, At.Y, FS47Ladders::YawOf(B.Fwd));
				}
				LadderRun.bMoved = true; LadderRun.At = Now;
			}
			if (Now - LadderRun.At < 30) { LadderRun.Hold = Now + 1; return; }
			LadderNote(false, FString::Printf(TEXT("%s is not there to climb (s47.play.Ladders %d, Freeform %d)"), *Tag, FS47Ladders::Enabled() ? 1 : 0, M->IsFreeform() ? 1 : 0));
			Next(true); return;
		}
		LadderNote(true, FString::Printf(TEXT("%s is there: rungs at %.2f %.2f, foot %.2f, top %.2f"), *Tag, Found->Rung.X, Found->Rung.Y, Found->Bottom, Found->Top));
		LadderRun.Cur = *Found;
		// a metre in front of the ladder, facing it
		L.Release();
		const FVector2D Start = FS47Ladders::StandPoint(LadderRun.Cur) - LadderRun.Cur.Fwd * .9;
		P->Place(Start.X, Start.Y, FS47Ladders::YawOf(LadderRun.Cur.Fwd)); P->Pitch = .1;
		LadderRun.Sub = 1; LadderRun.At = Now; LadderRun.Hold = Now + 1.5; return;
	}
	const FS47Ladders::FLadder& Ld = LadderRun.Cur;
	const FVector2D Stand = FS47Ladders::StandPoint(Ld);
	switch (LadderRun.Sub)
	{
	case 1:
	{
		LadderPhoto(Tag + TEXT("-foot"));
		LadderRun.Sub = 2; return;
	}
	case 2:
	{
		// a step in
		const FVector2D In = Stand - Ld.Fwd * .3; P->Pos.X = In.X; P->Pos.Z = In.Y; P->MoveFrom = P->Pos;
		LadderRun.Sub = 3; LadderRun.Hold = Now + .3; return;
	}
	case 3:
	{
		// look at the ladder at chest height
		LadderAimAt(P, FVector(Ld.Rung.X, Ld.Bottom + 1.2, Ld.Rung.Y));
		LadderRun.Sub = 4; LadderRun.Hold = Now + .2; return;
	}
	case 4:
	{
		const FString Got = L.Aim(*P, S47Three::ToThree(P->EyeUE()), LadderDirThree(P->ForwardUE()));
		LadderNote(Got == Ld.Id, FString::Printf(TEXT("%s: looking at it from %.2f m the aim gives '%s' (focused '%s')"), *Tag, FVector2D::Distance(FVector2D(P->Pos.X, P->Pos.Z), Ld.Rung), *Got, *P->FocusedId()));
		M->Inter->UseId(Ld.Id);
		LadderNote(L.Attached(), FString::Printf(TEXT("%s: Use takes hold"), *Tag));
		if (!L.Attached()) { Next(true); return; }
		LadderRun.Sub = 5; LadderRun.At = Now; P->TestMove = FVector2D(0, -1); return;
	}
	case 5:
	{
		// Forward climbs; halfway a picture and the save point
		P->TestMove = FVector2D(0, -1);
		if (!LadderRun.bMidShot && L.Attached() && L.Feet() > (L.Current().Bottom + Ld.Top) * .5)
		{
			LadderRun.bMidShot = true;
			const S47J::FObj Pose = S47J::Obj(M->Flow->GameState(), TEXT("pose"));
			const double X = S47J::Num(Pose, TEXT("x")), Z = S47J::Num(Pose, TEXT("z")), Y = S47J::Num(Pose, TEXT("y"));
			LadderNote(FVector2D::Distance(FVector2D(X, Z), Stand) < 1.6 && P->Walkable(X, Z) && FMath::Abs(Y - L.Current().Bottom) < .05,
				FString::Printf(TEXT("%s: a save taken halfway up holds walkable ground at the ladder's foot (%.2f %.2f, y %.2f)"), *Tag, X, Z, Y));
			LadderPhoto(Tag + TEXT("-halfway"));
			return;
		}
		if (L.OnDeck())
		{
			LadderNote(FMath::Abs(P->FloorY - Ld.Top) < .05, FString::Printf(TEXT("%s: up and onto the deck in %.1f s, floor %.2f (deck %.2f)"), *Tag, Now - LadderRun.At, P->FloorY, Ld.Top));
			P->TestMove.Reset(); P->Pitch = -.05; LadderPhoto(Tag + TEXT("-top"));
			LadderRun.Sub = 6; LadderRun.At = Now; return;
		}
		if (Now - LadderRun.At > 20) { LadderNote(false, FString::Printf(TEXT("%s: did not reach the deck in 20 s (feet %.2f)"), *Tag, L.Feet())); Next(true); }
		return;
	}
	case 6:
	{
		// backwards to the edge the ladder is at: the edge holds
		P->TestMove = FVector2D(0, 1);
		if (Now - LadderRun.At < 1.5) return;
		P->TestMove.Reset();
		LadderNote(L.OnDeck() && L.DeckWalkable(P->Pos.X, P->Pos.Z, P->Radius - .01) && FMath::Abs(P->FloorY - Ld.Top) < .05,
			FString::Printf(TEXT("%s: walking back to the edge, the deck holds (at %.2f %.2f, floor %.2f)"), *Tag, P->Pos.X, P->Pos.Z, P->FloorY));
		// face out over the ladder and look down at its top
		P->Yaw = FS47Ladders::YawOf(Ld.Fwd) + UE_DOUBLE_PI;
		LadderRun.Sub = 7; LadderRun.Hold = Now + .2; return;
	}
	case 7:
	{
		LadderAimAt(P, FVector(Ld.Rung.X, Ld.Top + .2, Ld.Rung.Y));
		LadderRun.Sub = 8; LadderRun.Hold = Now + .2; return;
	}
	case 8:
	{
		const FString Got = L.Aim(*P, S47Three::ToThree(P->EyeUE()), LadderDirThree(P->ForwardUE()));
		LadderNote(Got == Ld.Id, FString::Printf(TEXT("%s: from the deck, looking down at the ladder's top, the aim gives '%s'"), *Tag, *Got));
		LadderPhoto(Tag + TEXT("-top-looking-down"));
		LadderRun.Sub = 9; LadderRun.At = Now; return;
	}
	case 9:
	{
		// walk forward into the edge at the ladder: it takes hold from the top
		P->Yaw = FS47Ladders::YawOf(Ld.Fwd) + UE_DOUBLE_PI;
		P->TestMove = FVector2D(0, -1);
		if (L.Attached()) { LadderNote(true, FString::Printf(TEXT("%s: walking into the edge at the ladder takes hold from the top"), *Tag)); LadderRun.Sub = 10; LadderRun.At = Now; return; }
		if (Now - LadderRun.At > 4)
		{
			LadderNote(false, FString::Printf(TEXT("%s: walking into the edge did not take hold (at %.2f %.2f)"), *Tag, P->Pos.X, P->Pos.Z));
			M->Inter->UseId(Ld.Id);
			if (!L.Attached()) { Next(true); return; }
			LadderRun.Sub = 10; LadderRun.At = Now;
		}
		return;
	}
	case 10:
	{
		// still holding Forward: it waits on the ladder rather than climbing back up
		if (Now - LadderRun.At < 1.4) return;
		LadderNote(L.Attached() && L.PhaseNow() == FS47Ladders::EPhase::Climb && L.Feet() > Ld.Top - .5, FString::Printf(TEXT("%s: Forward still held from the walk in does not climb back up (feet %.2f)"), *Tag, L.Feet()));
		P->TestMove = FVector2D(0, 1);
		LadderRun.Sub = 11; LadderRun.At = Now; return;
	}
	case 11:
	{
		// Back climbs down and steps off at the foot
		P->TestMove = FVector2D(0, 1);
		if (!L.Engaged())
		{
			P->TestMove.Reset();
			LadderNote(FMath::Abs(P->FloorY - L.Current().Bottom) < .1 && FVector2D::Distance(FVector2D(P->Pos.X, P->Pos.Z), Stand) < 1.6 && P->Walkable(P->Pos.X, P->Pos.Z),
				FString::Printf(TEXT("%s: down and off at the foot in %.1f s (%.2f %.2f, floor %.2f)"), *Tag, Now - LadderRun.At, P->Pos.X, P->Pos.Z, P->FloorY));
			P->Yaw = FS47Ladders::YawOf(Ld.Fwd) + UE_DOUBLE_PI; P->Pitch = .05; LadderPhoto(Tag + TEXT("-down-again"));
			LadderRun.Sub = 12; LadderRun.At = Now; return;
		}
		if (Now - LadderRun.At > 20) { LadderNote(false, FString::Printf(TEXT("%s: did not get down in 20 s (feet %.2f)"), *Tag, L.Feet())); Next(true); }
		return;
	}
	case 12:
	{
		// up a little way again and let go: a drop onto the floor at its foot
		P->Yaw = FS47Ladders::YawOf(Ld.Fwd);
		M->Inter->UseId(Ld.Id);
		if (!L.Attached()) { LadderNote(false, FString::Printf(TEXT("%s: could not take hold again for the let-go"), *Tag)); Next(true); return; }
		LadderRun.Sub = 13; LadderRun.At = Now; P->TestMove = FVector2D(0, -1); return;
	}
	case 13:
	{
		P->TestMove = FVector2D(0, -1);
		if (Now - LadderRun.At < 1.6) return;
		P->TestMove.Reset();
		const double Up = L.Feet() - L.Current().Bottom;
		L.LetGo(*P);
		LadderNote(!L.Engaged() && P->InAir() && Up > .5, FString::Printf(TEXT("%s: let go %.2f m up: off the ladder and falling"), *Tag, Up));
		LadderRun.Sub = 14; LadderRun.At = Now; return;
	}
	case 14:
	{
		if (P->InAir() && Now - LadderRun.At < 4) return;
		LadderNote(!P->InAir() && FMath::Abs(P->FloorY - L.Current().Bottom) < .15, FString::Printf(TEXT("%s: landed at its foot (floor %.2f)"), *Tag, P->FloorY));
		Next(false); return;
	}
	default: Next(true); return;
	}
}
