#include "S47AimDot.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "HAL/IConsoleManager.h"
#include "Layout/Geometry.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Rendering/DrawElements.h"

namespace
{
	TAutoConsoleVariable<int32> CVarAimDot(TEXT("s47.hud.AimDot"), 1,
		TEXT("AIM-DOT-20261124: the aim point at the screen's centre. 0 = the HUD as before (the old ring on foot, nothing in the cab); ")
		TEXT("1 = a small dot, a ring on something a press would use, also in the cab, hidden in picture runs; 2 = as 1, also in picture runs."));
	TAutoConsoleVariable<float> CVarAimDotSize(TEXT("s47.hud.AimDotSize"), 1.f, TEXT("AIM-DOT-20261124: the aim point's size, times (0.25 to 4)."));
	TAutoConsoleVariable<float> CVarAimDotAlpha(TEXT("s47.hud.AimDotAlpha"), 0.55f, TEXT("AIM-DOT-20261124: the idle aim point's strength, 0 to 1 (the ring is a little stronger)."));

	const TCHAR* const SavedSection = TEXT("S47.Hud");
	const TCHAR* const SavedKey = TEXT("AimDot");

	void LoadSavedOnce()
	{
		static bool bDone = false;
		if (bDone || !GConfig) return;
		bDone = true;
		int32 V = 1;
		if (GConfig->GetInt(SavedSection, SavedKey, V, GGameUserSettingsIni))
			CVarAimDot->Set(V > 0 ? 1 : 0, ECVF_SetByGameSetting); // (the command line and the console still win)
	}

	// eased between paints: K idle 0 to ready 1, Shown 0 to 1
	float EaseK = 0.f, EaseShown = 0.f;
}

S47AimDot::EState S47AimDot::Judge(const FFacts& F)
{
	if (F.Mode <= 0) return EState::Hidden;
	if (F.bPictureRun && F.Mode < 2) return EState::Hidden;
	if (!F.bPlaying || F.bStartup || F.bModal || F.bWorldScreen || F.bViewfinder || F.bInvasion || F.bHeldScene || F.bBlack || F.bCinematic || F.bWalkerOff || F.bCursor)
		return EState::Hidden;
	return (F.bDriving ? F.bCabReady : F.bWalkerReady) ? EState::Ready : EState::Idle;
}

bool S47AimDot::ReadyId(const FString& FocusedId)
{
	return !FocusedId.IsEmpty() && FocusedId != TEXT("ff:carry") && FocusedId != TEXT("phys:put");
}

bool S47AimDot::PictureRun(const FString& CommandLine)
{
	TArray<FString> Tokens;
	CommandLine.ParseIntoArrayWS(Tokens);
	for (FString T : Tokens)
	{
		T.TrimQuotesInline();
		while (T.StartsWith(TEXT("-"))) T.RightChopInline(1);
		if (!T.StartsWith(TEXT("S47"), ESearchCase::IgnoreCase)) continue;
		int32 Eq = INDEX_NONE;
		if (T.FindChar(TEXT('='), Eq)) T.LeftInline(Eq);
		if (T.Contains(TEXT("Shot")) || T.Contains(TEXT("Views")) || T.Contains(TEXT("Stills"))) return true;
	}
	return false;
}

bool S47AimDot::PictureRun()
{
	static const bool bRun = PictureRun(FString(FCommandLine::Get()));
	return bRun;
}

int32 S47AimDot::Mode() { LoadSavedOnce(); return CVarAimDot.GetValueOnGameThread(); }
float S47AimDot::Size() { return FMath::Clamp(CVarAimDotSize.GetValueOnGameThread(), 0.25f, 4.f); }
float S47AimDot::Alpha() { return FMath::Clamp(CVarAimDotAlpha.GetValueOnGameThread(), 0.f, 1.f); }

void S47AimDot::SetOn(bool bOn)
{
	LoadSavedOnce();
	CVarAimDot->Set(bOn ? 1 : 0, ECVF_SetByGameSetting);
	if (GConfig) { GConfig->SetInt(SavedSection, SavedKey, bOn ? 1 : 0, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
}

S47AimDot::FShape S47AimDot::Shape(float K, float InSize, float InAlpha)
{
	K = FMath::Clamp(K, 0.f, 1.f);
	const float S = FMath::Clamp(InSize, 0.25f, 4.f), A = FMath::Clamp(InAlpha, 0.f, 1.f);
	FShape Out;
	// the light dot, a little smaller inside the ring; its dark edge about a pixel round it (dark night or bright CRT, one of the two reads)
	Out.DotR = FMath::Lerp(1.7f, 1.2f, K) * S;
	Out.EdgeR = Out.DotR + 1.f * S;
	Out.DotA = A;
	Out.EdgeA = A * 0.7f;
	// the open ring: grows out of the dot, a little stronger than the idle dot
	Out.RingR = FMath::Lerp(1.7f, 5.5f, K) * S;
	Out.RingW = 1.3f * S;
	Out.RingA = FMath::Min(1.f, A * 1.45f) * K;
	return Out;
}

void S47AimDot::Paint(const FGeometry& G, FSlateWindowElementList& Out, int32 Layer, EState State, float Dt)
{
	const float Step = FMath::Clamp(Dt, 0.f, 0.1f);
	if (State == EState::Hidden) { EaseShown = 0.f; EaseK = 0.f; return; } // (gone at once: no ghost in a picture or over a panel)
	EaseShown = FMath::Min(1.f, EaseShown + Step / 0.15f);
	const float WantK = State == EState::Ready ? 1.f : 0.f;
	EaseK += (WantK - EaseK) * FMath::Min(1.f, Step * 18.f);
	if (FMath::Abs(WantK - EaseK) < 0.01f) EaseK = WantK;

	const FShape Sh = Shape(EaseK, Size(), Alpha() * EaseShown);
	if (Sh.DotA <= 0.f && Sh.RingA <= 0.f) return;
	static const FSlateRoundedBoxBrush Disk(FLinearColor::White); // (round: the default outline rounds at half the height)
	const FVector2f C = FVector2f(G.GetLocalSize()) * 0.5f;
	const FLinearColor Light = FLinearColor::FromSRGBColor(FColor(0xf4, 0xec, 0xdb)), Dark = FLinearColor::FromSRGBColor(FColor(0x05, 0x07, 0x0d));
	const FLinearColor RingCol = FLinearColor::FromSRGBColor(FColor(0xff, 0xd2, 0x96));
	auto DiskAt = [&](float R, const FLinearColor& Col, int32 L)
	{
		FSlateDrawElement::MakeBox(Out, L, G.ToPaintGeometry(FVector2f(R * 2.f, R * 2.f), FSlateLayoutTransform(C - FVector2f(R, R))), &Disk, ESlateDrawEffect::None, Col);
	};
	if (Sh.RingA > 0.01f)
	{
		TArray<FVector2f> Pts;
		constexpr int32 Segs = 28;
		Pts.Reserve(Segs + 1);
		for (int32 I = 0; I <= Segs; ++I) { const float T = 2.f * UE_PI * I / Segs; Pts.Add(C + FVector2f(FMath::Cos(T), FMath::Sin(T)) * Sh.RingR); }
		FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), Pts, ESlateDrawEffect::None, Dark.CopyWithNewOpacity(Sh.RingA * 0.6f), true, Sh.RingW + 1.6f * Size());
		FSlateDrawElement::MakeLines(Out, Layer + 1, G.ToPaintGeometry(), Pts, ESlateDrawEffect::None, RingCol.CopyWithNewOpacity(Sh.RingA), true, Sh.RingW);
	}
	DiskAt(Sh.EdgeR, Dark.CopyWithNewOpacity(Sh.EdgeA), Layer + 2);
	DiskAt(Sh.DotR, Light.CopyWithNewOpacity(Sh.DotA), Layer + 3);
}

bool S47AimDot::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s aim dot: %s"), bCond ? TEXT("ok") : TEXT("FAIL"), What)); bOk &= bCond; };
	const FFacts Base;
	Check(Judge(Base) == EState::Idle, TEXT("walking, nothing in reach: the idle dot"));
	{ FFacts F = Base; F.bWalkerReady = true; Check(Judge(F) == EState::Ready, TEXT("on foot, the pick has something: the ring")); }
	{ FFacts F = Base; F.bWalkerReady = true; F.Mode = 0; Check(Judge(F) == EState::Hidden, TEXT("s47.hud.AimDot 0: never drawn (the HUD as before)")); }
	{ FFacts F = Base; F.bDriving = true; F.bWalkerReady = true; Check(Judge(F) == EState::Idle, TEXT("in the cab the walker's stale pick does not count")); }
	{ FFacts F = Base; F.bDriving = true; F.bCabReady = true; Check(Judge(F) == EState::Ready, TEXT("in the cab, on the radio, the key or the CB: the ring")); }
	{ FFacts F = Base; F.bCabReady = true; Check(Judge(F) == EState::Idle, TEXT("on foot the cab's aim does not count")); }
	bool bAllHide = true;
	for (int32 I = 0; I < 12; ++I)
	{
		FFacts F = Base; F.bWalkerReady = true;
		switch (I)
		{
		case 0: F.bPlaying = false; break; case 1: F.bStartup = true; break; case 2: F.bModal = true; break; case 3: F.bWorldScreen = true; break;
		case 4: F.bViewfinder = true; break; case 5: F.bInvasion = true; break; case 6: F.bHeldScene = true; break; case 7: F.bBlack = true; break;
		case 8: F.bCinematic = true; break; case 9: F.bWalkerOff = true; break; case 10: F.bCursor = true; break; default: F.bPictureRun = true; break;
		}
		bAllHide &= Judge(F) == EState::Hidden;
	}
	Check(bAllHide, TEXT("hidden for the title, the tape, a panel, a world screen, the viewfinder, INVASION, a held scene, a fade, a cinematic, a held walker, the cursor and a picture run"));
	{ FFacts F = Base; F.bPictureRun = true; F.Mode = 2; Check(Judge(F) == EState::Idle, TEXT("s47.hud.AimDot 2 shows it in a picture run too")); }
	Check(ReadyId(TEXT("saro:door")) && !ReadyId(FString()) && !ReadyId(TEXT("ff:carry")) && !ReadyId(TEXT("phys:put")), TEXT("a held parcel or thing put down where one looks is no ring"));
	Check(PictureRun(TEXT("-S47SmokeTest -S47Seconds=8 -S47Shot=\"/tmp/a b.png\"")) && PictureRun(TEXT("-S47VehicleViews -windowed")) && PictureRun(TEXT("-s47shotdir=/tmp/x"))
		&& PictureRun(TEXT("-S47ShotStills=a,b")) && !PictureRun(TEXT("-S47SelfTest -S47Case=2 -S47Face=rack")) && !PictureRun(FString()) && !PictureRun(TEXT("-Shot=1")),
		TEXT("the picture runs are told by their -S47 flags (Shot, Views, Stills), the others are not"));
	const FShape Idle = Shape(0.f, 1.f, 0.55f), Ready = Shape(1.f, 1.f, 0.55f), Big = Shape(0.f, 2.f, 0.55f);
	Check(Idle.RingA == 0.f && Idle.DotR > 1.f && Idle.DotR < 2.5f && Idle.EdgeR > Idle.DotR && Idle.DotA == 0.55f && Idle.EdgeA < Idle.DotA,
		TEXT("idle: a dot under three pixels across inside a darker edge, no ring, at the chosen strength"));
	Check(Ready.RingA > Idle.DotA && Ready.RingA <= 1.f && Ready.RingR > Ready.EdgeR + 2.f && Ready.RingR < 8.f && Ready.DotR < Idle.DotR,
		TEXT("ready: an open ring a little stronger, clear of a smaller dot, under sixteen pixels across"));
	Check(FMath::IsNearlyEqual(Big.DotR, Idle.DotR * 2.f) && Shape(0.f, 100.f, 2.f).DotR <= 1.7f * 4.f + 0.001f && Shape(0.f, 1.f, 2.f).DotA == 1.f && Shape(1.f, 1.f, -1.f).RingA == 0.f,
		TEXT("AimDotSize scales it, and size and strength are kept within their ranges"));
	return bOk;
}
