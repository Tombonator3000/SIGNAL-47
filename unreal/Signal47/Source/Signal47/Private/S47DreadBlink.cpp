// BLACK-MOMENT-20261204: see the header.
#include "S47DreadBlink.h"
#include "S47Aftermath.h"
#include "S47Dread30.h"
#include "S47DoorLoop.h"
#include "S47FarmSite.h"
#include "S47FieldRadio.h"
#include "S47FieldCamera.h"
#include "S47Flashlight.h"
#include "S47Flow.h"
#include "S47Freeform.h"
#include "S47Happenings.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Rumble.h"
#include "S47Taken.h"
#include "S47World.h"
#include "SS47AwayOverlay.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"

namespace S47DreadBlinkLocal
{
	TAutoConsoleVariable<int32> CvBlink(TEXT("s47.dread.Blink"), 1, TEXT("BLACK-MOMENT-20261204 (night shift N-05; horror critique 2, what is missing, 1): from night 15, after 22:00, at most twice a game, at a real near moment (the felt ladder's last step out on the land, or the shape of something behind you in the control room's north glass): the picture goes black for 0.3 s; after it the clock has moved on one to three minutes, the OPS clock stands at the minute before until logged on (measured, a line in the notebook), and the hand lamp is not as it was. Drawn through s47.dread.Ledger as the beat Blink; never driving, in a menu or with the camera raised. 0: never, as before."));
	FString Hm(double Clock)
	{
		const int32 S = int32(FMath::Fmod(FMath::Max(0.0, Clock), 86400.0));
		return FString::Printf(TEXT("%02d:%02d"), S / 3600, (S / 60) % 60);
	}
}

const TCHAR* const FS47DreadBlink::Place = TEXT("blink");
const TCHAR* const FS47DreadBlink::HushId = TEXT("script:blink_hush");

bool FS47DreadBlink::On() { return S47DreadBlinkLocal::CvBlink.GetValueOnAnyThread() > 0; }

bool FS47DreadBlink::Due(bool bOn, int32 Night, double NightHour, int32 Had, bool bClockStuck, bool bBigNight, double Mins)
{
	return bOn && Night >= FirstNight && Night < S47Dread30::FinaleFrom && !bBigNight && NightHour >= FromHour && FMath::IsFinite(Mins)
		&& NightHour + FMath::Max(0., Mins) / 60. <= LastHour && Had < Most && !bClockStuck;
}

bool FS47DreadBlink::Shows47(double Clock)
{
	return S47DreadBlinkLocal::Hm(Clock).Contains(TEXT("47"));
}

void FS47DreadBlink::Avoid47(double Now, double& Safe, double& Mins)
{
	Safe = Now;
	if (Shows47(Safe)) { Safe -= 60.; Mins = FMath::Min(Mins, 2.); }
	if (Shows47(Now + Mins * 60.)) Mins += (Now + (Mins + 1.) * 60. - Safe) / 60. <= MostMinutes && Mins + 1. <= MostMinutes ? 1. : -1.;
}

bool FS47DreadBlink::Busy(bool bDriving, bool bModal, bool bPaused, bool bCameraRaised, bool bTaken, bool bTutorial)
{
	return bDriving || bModal || bPaused || bCameraRaised || bTaken || bTutorial;
}

double FS47DreadBlink::Minutes(int32 Seed, int32 Night, int32 Which)
{
	const uint32 H = HashCombine(GetTypeHash(Seed), GetTypeHash(Night * 7919 + Which * 131 + 0x424c4b));
	return 1. + 2. * double(H % 1000u) / 999.;
}

double FS47DreadBlink::BlackAt(double At, bool bCalm)
{
	if (!(At >= 0) || At > BlackSecs) return 0;
	if (!bCalm) return 1;
	return FMath::Clamp(FMath::Min(At, BlackSecs - At) / CalmRamp, 0.0, 1.0);
}

FString FS47DreadBlink::Line(double Wake, double Shown, int32 Mins)
{
	return FString::Printf(TEXT("The OPS clock stood at %s when I logged on. My watch said %s the next time I looked at it. %d minutes between them, and all I did was blink."),
		*S47DreadBlinkLocal::Hm(Shown), *S47DreadBlinkLocal::Hm(Wake), FMath::Max(1, Mins));
}

const TCHAR* FS47DreadBlink::WhyName(EWhy Why)
{
	switch (Why) { case EWhy::Ladder: return TEXT("ladder"); case EWhy::Window: return TEXT("window"); default: return TEXT("forced"); }
}

FS47DreadBlink::~FS47DreadBlink() { EndBlack(true); }

void FS47DreadBlink::Stop()
{
	bPending = false;
	EndBlack(true);
}

FS47DreadBlink* FS47DreadBlink::Of(US47Main* M)
{
	return M && M->Freeform && M->Freeform->Aftermath ? M->Freeform->Aftermath->DreadBlink() : nullptr;
}

void FS47DreadBlink::Near(US47Main* M, EWhy Why)
{
	if (FS47DreadBlink* B = Of(M)) B->Ask(Why);
}

bool FS47DreadBlink::HuntOn() const
{
	if (!M || !M->Freeform) return false;
	const FS47FreeformSession* F = M->Freeform.Get();
	return (F->FarmSite && F->FarmSite->VisitWantsGround()) || (M->FieldRadio && M->FieldRadio->PresenceHunting())
		|| (F->DoorLoop && F->DoorLoop->Chasing()) || (F->Taken && F->Taken->Busy());
}

bool FS47DreadBlink::BigNight(int32 Night) const
{
	return M && M->Freeform && S47Dread30::BigNightsOf(*M->Freeform).Contains(Night);
}

bool FS47DreadBlink::BusyNow() const
{
	if (!M || !M->Freeform) return true;
	const FS47FreeformSession* F = M->Freeform.Get();
	return Busy(M->World && M->World->bDriving, M->ModalOpen(), M->bPausedByMenu, M->FieldCamera && M->FieldCamera->bRaised,
		F->Taken && F->Taken->Busy(), F->InTutorial());
}

void FS47DreadBlink::Ask(EWhy Why)
{
	if (!M || !M->Freeform || !M->Freeform->Active() || !On() || bPending || Overlay.IsValid()) return;
	const double Now = FPlatformTime::Seconds();
	if (Why == EWhy::Forced)
	{
		// F10: any night and hour, the count and the ledger aside; it waits for the menu to shut
		bPending = true; PendingWhy = Why; PendingAt = Now + 1.0; PendingUntil = Now + ForcedExpire;
		UE_LOG(LogTemp, Display, TEXT("S47: dread blink forced: black once the menu is shut"));
		return;
	}
	FS47FreeformSession* F = M->Freeform.Get();
	FS47Aftermath* A = F->Aftermath.Get();
	if (!A || !F->RulesLive() || BusyNow()) return;
	const double Clock = F->Clock();
	const int32 Night = FS47FreeformSession::NightOf(Clock);
	const double Hour = FS47Happenings::NightHour(Clock);
	const FName Beat(TEXT("Blink"));
	// its own gates (and, with the ledger off, the nights the ledger would bar), AND the night's ledger
	const S47Dread30::FIn In = S47Dread30::InFor(*F);
	const bool bOwn = Due(true, Night, Hour, A->BlinksHad(), A->PcStuck(), BigNight(Night), MostMinutes) && !S47Dread30::FLedger::Barred(In, Night, Beat);
	int32 V = -1;
	if (!S47Dread30::Allow(bOwn, S47Dread30::On(), [&] { return S47Dread30::Want(*F, Beat, V); }))
	{
		if (bOwn) UE_LOG(LogTemp, Display, TEXT("S47: dread blink: a near moment (%s) on night %d, not tonight's"), WhyName(Why), Night);
		return;
	}
	bPending = true; PendingWhy = Why; PendingAt = Now + (Why == EWhy::Window ? WindowDelay : Delay); PendingUntil = Now + Expire;
}

void FS47DreadBlink::Step(double Dt)
{
	(void)Dt;
	if (!bPending) return;
	const double Now = FPlatformTime::Seconds();
	if (Now < PendingAt) return;
	if (Now > PendingUntil || !M || !M->Freeform || !M->Freeform->Active() || !On())
	{
		bPending = false;
		UE_LOG(LogTemp, Display, TEXT("S47: dread blink (%s) let go: the moment passed"), WhyName(PendingWhy));
		return;
	}
	if (BusyNow()) return; // waits, within its time
	bPending = false;
	Fire();
}

void FS47DreadBlink::Fire()
{
	FS47FreeformSession* F = M->Freeform.Get();
	FS47Aftermath* A = F->Aftermath.Get();
	if (!A || !GEngine || !GEngine->GameViewport) return;
	const bool bForced = PendingWhy == EWhy::Forced;
	const double Now = F->Clock();
	const int32 Night = FS47FreeformSession::NightOf(Now);
	// the jump (one to three minutes), never showing 47 on either clock; judged again now, before anything moves
	double Mins = Minutes(F->Seed(), Night, FMath::Clamp(A->BlinksHad(), 0, 1)), Safe = Now;
	Avoid47(Now, Safe, Mins);
	const TCHAR* Why = BusyNow() ? TEXT("busy") : A->PcStuck() ? TEXT("the OPS clock already stands")
		: !bForced && !Due(On(), Night, FS47Happenings::NightHour(Now), A->BlinksHad(), false, BigNight(Night), Mins) ? TEXT("past its gates") : nullptr;
	if (Why)
	{
		UE_LOG(LogTemp, Display, TEXT("S47: dread blink (%s) let go at the moment: %s"), WhyName(PendingWhy), Why);
		return;
	}
	// the picture and the night's sounds go together (never a frame held, never a sound cut alone)
	Overlay = SNew(SS47AwayOverlay);
	GEngine->GameViewport->AddViewportWidgetContent(Overlay.ToSharedRef(), 27);
	bCalm = M->Flow && M->Flow->bCalmFlash;
	Overlay->SetBlack(BlackAt(0, bCalm));
	if (M->Player) S47Felt::HushAt(M, FVector(M->Player->Pos.X, M->Player->FloorY, M->Player->Pos.Z), HushSecs, HushId);
	BlackFrom = FPlatformTime::Seconds();
	// the clock moves on (only the clock), and the OPS clock stands at the minute before
	F->SpendTime(Mins * 60.);
	const double Wake = F->Clock();
	A->KeepBlink(Safe, Wake);
	// the hand lamp is not as it was
	FString Lamp(TEXT("no lamp"));
	// (fair: while something hunts the player, never dark; only dark to lit)
	if (FS47Flashlight* L = M->Night ? M->Night->Flashlight.Get() : nullptr; L && L->bHave && !L->Swapping() && !L->Dead())
	{
		if (L->bOn && HuntOn()) Lamp = TEXT("lamp left lit (a hunt is on)");
		else { L->bOn = !L->bOn; Lamp = L->bOn ? TEXT("lamp came back lit") : TEXT("lamp came back dark"); }
	}
	if (!bForced && S47Dread30::On()) S47Dread30::Did(FName(TEXT("Blink")), FMath::Clamp(A->BlinksHad(), 0, 1), false);
	A->NoteBlink();
	M->RequestAutosave();
	UE_LOG(LogTemp, Display, TEXT("S47: dread blink night %d lost %d min (%s), %s to %s, %s (%d of %d)"), Night, FMath::RoundToInt32(Mins), WhyName(PendingWhy),
		*S47DreadBlinkLocal::Hm(Safe), *S47DreadBlinkLocal::Hm(Wake), *Lamp, A->BlinksHad(), Most);
	// by the wall clock: its 0.3 s whatever holds the game
	const TWeakPtr<FS47DreadBlink> Weak = AsShared();
	Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak](float) -> bool
	{
		const TSharedPtr<FS47DreadBlink> Me = Weak.Pin();
		if (!Me.IsValid()) return false;
		const double Age = FPlatformTime::Seconds() - Me->BlackFrom;
		if (Age >= BlackSecs) { Me->EndBlack(false); return false; }
		if (Me->Overlay.IsValid()) Me->Overlay->SetBlack(BlackAt(Age, Me->bCalm));
		return true;
	}));
}

void FS47DreadBlink::EndBlack(bool bRemoveTicker)
{
	if (Overlay.IsValid() || Ticker.IsValid()) S47Dread30::End(FName(TEXT("Blink")), TEXT("blink finished"));
	if (bRemoveTicker && Ticker.IsValid()) FTSTicker::GetCoreTicker().RemoveTicker(Ticker);
	Ticker.Reset();
	if (Overlay.IsValid() && GEngine && GEngine->GameViewport) GEngine->GameViewport->RemoveViewportWidgetContent(Overlay.ToSharedRef());
	Overlay.Reset();
}

bool FS47DreadBlink::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const TCHAR* What) { Lines.Add(FString::Printf(TEXT("%s dread blink: %s"), b ? TEXT("ok") : TEXT("FAIL"), What)); bOk &= b; };
	Check(On(), TEXT("s47.dread.Blink is 1 as shipped"));
	Check(!Due(true, 14, 23, 0, false, false, 2) && Due(true, 15, 22, 0, false, false, 2) && !Due(true, 17, 21.9, 0, false, false, 2) && Due(true, 20, 29.5, 1, false, false, 2)
		&& !Due(true, 20, 30, 0, false, false, 1) && !Due(true, 20, 23, Most, false, false, 2) && !Due(true, 20, 23, 0, true, false, 2) && !Due(false, 20, 23, 0, false, false, 2),
		TEXT("from night 15 after 22:00, twice a game at most, never over an OPS clock already standing; the switch 0 never"));
	// review (1): the jump never carries the clock past 05:54 (06:00 never reached)
	Check(!Due(true, 20, 29.89, 0, false, false, 1) && !Due(true, 20, 29.86, 0, false, false, 3.) && Due(true, 20, 29.84, 0, false, false, .3)
		&& Due(true, 20, LastHour - .06, 0, false, false, MostMinutes) && !Due(true, 20, LastHour - .04, 0, false, false, MostMinutes) && !Due(true, 20, 29.95, 0, false, false, 0),
		TEXT("the jump ends by 05:54 at the latest: a jump that would carry the clock past it is not given"));
	// review (4): never on the finale's nights 28-30 or a big night, whatever the ledger's switches
	Check(Due(true, 27, 23, 0, false, false, 2) && !Due(true, 28, 23, 0, false, false, 2) && !Due(true, 30, 23, 0, false, false, 2) && !Due(true, 18, 23, 0, false, true, 2),
		TEXT("never on nights 28-30 or a big night (by its own gate, s47.dread.BigNights aside)"));
	// review (6): neither clock in the notebook's line shows 47; the jump stays one to three minutes, the gap one to three
	{
		bool bNo47 = true, bJump = true, bHit = false;
		for (int32 Mn = 0; Mn < 24 * 60; ++Mn)
			for (const double Base : { 1., 1.5, 2., 2.5, 3. })
			{
				const double Now = 17 * 86400. + Mn * 60. + 17.;
				double Safe = Now, Mins = Base;
				Avoid47(Now, Safe, Mins);
				const double Wake = Now + Mins * 60.;
				bHit |= Shows47(Now) || Shows47(Now + Base * 60.);
				bNo47 &= !Shows47(Safe) && !Shows47(Wake) && !Line(Wake, Safe, FS47Aftermath::GapMinutes(Safe, Wake)).Contains(TEXT("47"));
				bJump &= Mins >= 1. && Mins <= 3. && (Wake - Safe) / 60. >= 1. && (Wake - Safe) / 60. <= 3. + 1e-9 && Safe <= Now;
			}
		Check(bHit && bNo47 && bJump, TEXT("no 47 on the OPS clock or the watch in the line; the jump and the gap stay one to three minutes"));
	}
	Check(!Busy(false, false, false, false, false, false) && Busy(true, false, false, false, false, false) && Busy(false, true, false, false, false, false)
		&& Busy(false, false, true, false, false, false) && Busy(false, false, false, true, false, false) && Busy(false, false, false, false, true, false)
		&& Busy(false, false, false, false, false, true),
		TEXT("never driving, in a menu or pause, with the camera raised, in a taking or the tutorial"));
	bool bSpan = true, bDiffer = false;
	for (int32 S = 1; S < 300; ++S)
	{
		const double A = Minutes(S * 7, 15 + S % 14, S % 2);
		bSpan &= A >= 1. && A <= 3. && A == Minutes(S * 7, 15 + S % 14, S % 2);
		bDiffer |= FMath::Abs(A - Minutes(S * 7, 15 + S % 14, 1 - S % 2)) > .2;
	}
	Check(bSpan && bDiffer, TEXT("one to three minutes, the same for a seed and a night, the second not the first's"));
	Check(BlackAt(0, false) == 1 && BlackAt(.15, false) == 1 && BlackAt(.29, false) == 1 && BlackAt(.31, false) == 0 && BlackAt(-.01, false) == 0
		&& BlackAt(0, true) == 0 && BlackAt(.15, true) == 1 && BlackAt(.04, true) > .4 && BlackAt(.04, true) < .6 && BlackAt(.31, true) == 0,
		TEXT("0.3 s of full black; with calm flashes it comes and goes over 0.08 s"));
	const double Safe = 17 * 86400. + 23 * 3600. + 12 * 60., Wake = Safe + 2 * 60.;
	const FString L = Line(Wake, Safe, FS47Aftermath::GapMinutes(Safe, Wake));
	bool bPlain = L.Contains(TEXT("23:12")) && L.Contains(TEXT("23:14")) && L.Contains(TEXT("2 minutes"));
	for (const TCHAR* W : { TEXT("alien"), TEXT("ufo"), TEXT("taken"), TEXT("abduct"), TEXT("47"), TEXT("grey"), TEXT("dale") }) bPlain &= !L.ToLower().Contains(W);
	Check(bPlain, TEXT("the notebook's line gives both clocks and the minutes, and names nothing"));
	return bOk;
}
