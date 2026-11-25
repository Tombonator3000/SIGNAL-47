#include "S47Freeform.h"
#include "S47Audio.h"
#include "S47Dossier.h"
#include "S47FieldRadio.h"
#include "S47Flow.h"
#include "S47FreeformTerminal.h"
#include "S47FreeformWorld.h"
#include "S47Gamepad.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Observing.h"
#include "S47RxLook.h"
#include "S47RxSearch.h"
#include "S47Script.h"
#include "S47SkyAcquire.h"
#include "S47SkySphere.h"
#include "S47Story.h"
#include "S47World.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47WebAudio.h"
#include "SS47RxLook.h"
#include "SS47ScreenView.h"
#include "SS47SkyChart.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Widgets/Layout/SBox.h"

// RX-ACQUIRE-SKY-20261113 (-> M3, Tom 13 November: "ACQUIRE og TUNE er nesten identisk ... da virker det mer som et reelt søk blant
// stjernene"): the session's part of the receiver's ACQUIRE page. The rule is FS47SkyAcquire (S47SkyAcquire.h), the picture is
// SS47SkyChart; here is what joins them to the job: what the array is doing, when a job's source counts as acquired, the hand-over
// to TUNE, the sounds, and the way through for bots and scripts (AcquireSky).
//
// One job, one fix. A job's fix is held from the lock on (FJob::bSky, saved while the job is Pointed) and is asked for once: taking
// the array elsewhere and back, or coming back to the job, does not ask again. A job back at the start (never pointed, or its
// pointing thrown away) starts over. Recording needs the fix where the rule is live (SkyRuleLive: a real game; a developer run
// keeps the old three conditions unless a test asks with TestSkyRule), so every fixture that points, tunes and records still does.
namespace
{
	namespace SkyT = S47FreeformTerminal;
	const TCHAR* const S47SkySoundNames[] = { TEXT("sweep_tick"), TEXT("converge"), TEXT("line_lock"), TEXT("lock_ring"), TEXT("lock_confirm"), TEXT("lock_confirm_open"), TEXT("blurt"), TEXT("key_blip"), TEXT("hint") };
	const TCHAR* const S47SkySoundDir = TEXT("RxAcquire/Audio");
	FString S47SkySoundKey(const TCHAR* Name) { return FString(TEXT("rxa:")) + Name; }
	// ACQUIRE-GATE-20261124 (Tom 24 Nov on d198: "the array receiver search skips that you must use ACQUIRE and goes straight to
	// tuning"): PT159-S6 carried a source found on TRACKING over as the receiver's fix. TRACKING's POINT ARRAY is only offered once the
	// source is found there, so every live card skipped the sky chart. 0 (default): ACQUIRE is always asked for on the receiver.
	// 1: the PT159-S6 carry-over as before.
	TAutoConsoleVariable<int32> CVarSkyTrackingCarries(TEXT("s47.rx.TrackingCarriesFix"), 0,
		TEXT("ACQUIRE-GATE-20261124: 0 (default, Tom 24 Nov): the receiver asks for the ACQUIRE sky-chart fix on every card. 1: a source found on TRACKING carries over as the fix (PT159-S6, d160-d198)."));
	bool S47SkyTrackingCarries() { return CVarSkyTrackingCarries.GetValueOnGameThread() != 0; }
	// FIND-ONCE-20261124 (Tom 24 Nov, morning: "the source is found ONCE, on the receiver"): TRACKING without a search of its own.
	// TRACK-REQUIRED-20261124 (Tom 24 Nov, later: "the player MUST carry out TRACKING, with louder sound when the point is reached,
	// then POINT ARRAY, THEN acquire the right point on the sky, THEN tune"): 0 by default again. TUNE waits for the ACQUIRE fix
	// either way (TuneOpens).
	TAutoConsoleVariable<int32> CVarFindOnReceiver(TEXT("s47.rx.FindOnReceiver"), 0,
		TEXT("FIND-ONCE-20261124: 0 (default, Tom 24 Nov: TRACKING is required): the source is found by ear on TRACKING before POINT ARRAY is offered, then on the receiver's ACQUIRE sky chart (hand fix: clean bonus; assist after 6 s: none), then TUNE. 1: TRACKING shows the card's figures and POINT ARRAY at once; the source is found only on the ACQUIRE chart. TUNE waits for the ACQUIRE fix either way."));
	// (a self-test's own value for the switch, -1: the console's)
	int32 S47FindOnReceiverTest = -1;
}

bool FS47FreeformSession::FindOnReceiver() { return S47FindOnReceiverTest >= 0 ? S47FindOnReceiverTest != 0 : CVarFindOnReceiver.GetValueOnGameThread() != 0; }

bool FS47FreeformSession::PointOffered()
{
	AimAzEl();
	const FJob* PointJob = CurrentJob();
	return PointJob && PointOffers(FindOnReceiver(), PointJob->Stage <= EJobStage::Pointed, AimOnTarget(), EveningGated(*PointJob));
}

bool FS47FreeformSession::TuneOpen() const
{
	// (the big night's take is kept from TUNE's key, whatever the card: the array is on the night by itself, S47BigNight.cpp)
	// TRACK-REQUIRED-20261124: whatever s47.rx.FindOnReceiver says (SkyAcquired holds where the rule is not live: a developer run)
	return CurrentJob() && TuneOpens(SkyAcquired(), BigTakeOpen());
}

int32 FS47FreeformSession::ReceiverTabFor(int32 Want) const
{
	return Want == RxTune && !TuneOpen() ? int32(RxAcquire) : Want;
}

void FS47FreeformSession::PickReceiverTab(int32 Want)
{
	const int32 Tab = ReceiverTabFor(Want);
	if (Tab != Want)
	{
		Feedback = TEXT("RECEIVER (centre PC): ACQUIRE first. Find the source on the sky chart; TUNE opens once the fix is held.");
		Changed(Feedback);
	}
	ReceiverTab = Tab;
	OpenReceiver();
}

namespace
{
	// RX-LOOK gjennomgang 14 Nov: the receiver chart's sidereal time: the card's own (S47SkySphere::CardLst) for the job in hand, else
	// the station's (from the game's clock). It never touches the real sky.
	double S47SkyChartSidereal(const FS47SkyAcquire* Chart, double Station)
	{
		const double Card = Chart && Chart->CardRun() >= 0 ? S47SkySphere::CardLst(Chart->CardRun()) : -1.;
		return Card >= 0 ? Card : Station;
	}
}

bool FS47FreeformSession::SkyRuleLive() const { return bTestSky || LiveFlow(); }

bool FS47FreeformSession::SkyAcquired() const
{
	const FJob* SkyJob = CurrentJob();
	return SkyJob && (SkyJob->bSky || SkyJob->Stage > EJobStage::Pointed || !SkyRuleLive());
}

void FS47FreeformSession::SyncSkyFix()
{
	const FJob* SkyJob = CurrentJob();
	// (The model object is kept for the session's life once made: an open chart draws the same one the session steps.)
	if (!SkyJob) { SkyFixJob.Empty(); return; }
	if (!SkyFix.IsValid()) { SkyFix = MakeShared<FS47SkyAcquire>(); SkyFixJob.Empty(); }
	const bool bFixHeld = SkyJob->bSky || SkyJob->Stage > EJobStage::Pointed;
	const FVector2D CardPlace(TargetAz(), TargetEl());
	// One search a job. A new job, a job whose card has moved (the day's third card swapped), or a job back at the start with a
	// chart that still shows a fix: the search begins again.
	if (SkyFixJob != SkyJob->Id || !SkyFix->CardAt().Equals(FS47SkyAcquire::ClampToChart(CardPlace), 1e-6) || (SkyFix->Locked() && SkyJob->Stage == EJobStage::New))
	{
		SkyFixJob = SkyJob->Id;
		SkyFix->Begin(HashCombine(GetTypeHash(SkyJob->Id), GetTypeHash(JobSeed)), CardPlace, SkyJob->Source, SkyOdd());
	}
	// What the array is doing: each antenna on remote, where it points and where it stands (metres east and north of the station).
	TArray<FS47SkyAcquire::FDish> Antennas;
	const bool bCommanded = SkyJob->Stage >= EJobStage::Pointed && HasPower();
	if (M && M->Web)
	{
		for (int32 I = 0; I < M->Web->DishCount() && I < FS47SkyAcquire::DishCount; ++I)
		{
			FS47SkyAcquire::FDish D;
			D.bOn = M->Web->DishRemoteAvailable(I); D.Point = FVector2D(M->Web->DishAz(I), M->Web->DishEl(I)); D.Ground = FVector2D(M->Web->DishX(I), -M->Web->DishZ(I));
			Antennas.Add(D);
		}
	}
	SkyFix->SetOdd(SkyOdd());
	SkyFix->SetArray(Antennas, bCommanded && PointReady() && Settle >= 1, bCommanded);
	if (bFixHeld && !SkyFix->Locked()) SkyFix->ForceLocked();
}

void FS47FreeformSession::LoadSkySounds()
{
	if (bSkySoundsTried || !M || !IsValid(M->Audio) || !M->Audio->Ctx.IsValid()) return;
	bSkySoundsTried = true;
	// Synthesized by Tools/rxacquire/make_sounds.py into Content/RxAcquire/Audio, read from disk as the other raw recordings are
	// (staged with the build, DefaultGame.ini). A file that is not there leaves its sound to the terminal's own beeps (SkySound).
	const FString Folder = FPaths::ProjectContentDir() / S47SkySoundDir;
	int32 Loaded = 0;
	for (const TCHAR* Name : S47SkySoundNames)
	{
		const FString BufKey = S47SkySoundKey(Name);
		if (M->Audio->Buf.Contains(BufKey)) { ++Loaded; continue; }
		TArray<uint8> Bytes;
		TSharedPtr<FS47AudioBuffer> Decoded;
		if (FFileHelper::LoadFileToArray(Bytes, *((Folder / Name) + TEXT(".wav")), FILEREAD_Silent)) Decoded = S47Wa::DecodeWav(Bytes);
		if (Decoded.IsValid()) { M->Audio->Buf.Add(BufKey, Decoded); ++Loaded; }
	}
	UE_LOG(LogTemp, Display, TEXT("S47: receiver sky chart: %d of %d sounds from Content/%s (any other falls back to the terminal's beeps)"), Loaded, int32(UE_ARRAY_COUNT(S47SkySoundNames)), S47SkySoundDir);
}

void FS47FreeformSession::SkySound(uint32 Events, int32 Blip)
{
	if ((!Events && Blip < 0) || !M || !IsValid(M->Audio) || !SkyFix.IsValid()) return;
	LoadSkySounds();
	US47Audio* Speaker = M->Audio;
	// Each sound from its file when it is there, else the terminal's own beep in its place. All of it quiet: heard every job.
	auto Play = [Speaker](const TCHAR* Name, float Gain, float Rate, TFunctionRef<void()> Else)
	{
		const FString BufKey = S47SkySoundKey(Name);
		if (Speaker->Buf.Contains(BufKey)) { FS47Sound O; O.Gain = Gain; O.Rate = Rate; Speaker->Sfx(BufKey, O); }
		else Else();
	};
	using FSky = FS47SkyAcquire;
	const float Near = float(SkyFix->Closeness());
	if (Blip == 0) Play(TEXT("key_blip"), .5f, 1.f, [&] { Speaker->Beep(1480.f, .016f, .030f, 0, TEXT("square")); });
	if (Blip == 1 || (Events & FSky::EvBlurt)) Play(TEXT("blurt"), .55f, 1.f, [&] { Speaker->Beep(196.f, .16f, .045f, 0, TEXT("sawtooth")); Speaker->Beep(185.f, .16f, .045f, 0, TEXT("sawtooth")); });
	if (Events & FSky::EvSweep)
	{
		// the search tick, and under it, close in, the convergence tone that rises as the triangle shuts
		Play(TEXT("sweep_tick"), FMath::Lerp(.30f, .50f, Near), FMath::Lerp(.80f, 1.35f, Near * Near), [&] { Speaker->Beep(FMath::Lerp(420.f, 1350.f, Near), .016f, FMath::Lerp(.016f, .028f, Near), 0, TEXT("square")); });
		const float Close = FMath::Clamp((Near - .55f) / .45f, 0.f, 1.f);
		if (Close > 0) Play(TEXT("converge"), .16f + .34f * Close, FMath::Lerp(.75f, 1.6f, Close * Close), [&] { Speaker->Beep(FMath::Lerp(330.f, 990.f, Close * Close), .07f, .012f + .020f * Close, 0, TEXT("sine")); });
	}
	if (Events & FSky::EvLine)
	{
		const float Step = 1.f + .122f * FMath::Clamp(SkyFix->LastArm(), 0, FSky::ArmCount - 1);
		Play(TEXT("line_lock"), .55f, Step, [&] { Speaker->Beep(880.f * Step, .030f, .036f, 0, TEXT("square")); Speaker->Beep(1320.f * Step, .050f, .034f, .045f, TEXT("square")); });
	}
	if (Events & FSky::EvLineLost) Play(TEXT("key_blip"), .30f, .70f, [&] { Speaker->Beep(520.f, .030f, .020f, 0, TEXT("square")); });
	if (Events & FSky::EvHint) Play(TEXT("hint"), .50f, 1.f, [&] { Speaker->Beep(990.f, .05f, .030f, 0, TEXT("sine")); Speaker->Beep(990.f, .05f, .030f, .14f, TEXT("sine")); });
	if (Events & FSky::EvLockStart) Play(TEXT("key_blip"), .50f, 1.26f, [&] { Speaker->Beep(1760.f, .022f, .030f, 0, TEXT("square")); });
	if (Events & FSky::EvRing)
	{
		const float Step = FMath::Pow(1.122f, float(FMath::Clamp(SkyFix->RingsClosed() - 1, 0, FSky::ArmCount - 1)) * 2.f);
		Play(TEXT("lock_ring"), .50f, Step, [&] { Speaker->Beep(660.f * Step, .060f, .034f, 0, TEXT("sine")); });
	}
	if (Events & FSky::EvLocked)
	{
		// the unusual kind ends on its own cadence, one that does not come home; no word of it anywhere
		if (SkyFix->Odd()) Play(TEXT("lock_confirm_open"), .60f, 1.f, [&] { Speaker->Beep(1320.f, .10f, .040f, 0, TEXT("sine")); Speaker->Beep(1397.f, .22f, .036f, .12f, TEXT("sine")); });
		else Play(TEXT("lock_confirm"), .60f, 1.f, [&] { Speaker->Beep(1320.f, .10f, .040f, 0, TEXT("sine")); Speaker->Beep(1760.f, .22f, .040f, .12f, TEXT("sine")); });
	}
}

void FS47FreeformSession::StepRxSearch(double Dt)
{
	// RX-SEARCH-SOUND-20261113 (S47RxSearch.h): heard where the receiver's monitor is heard (at the centre PC on the glass, at SARO,
	// powered, not held), on ACQUIRE while the bearings are steady and the fix is not yet held, on TUNE once the fix is held. Any other
	// page, a closed terminal, the pause: it fades out. Under speech, the phone and a recording it ducks.
	if (!M || !IsValid(M->Audio)) return;
	using EUse = S47RxSearch::EUse;
	FS47RxSearch::FIn In;
	const FJob* SearchJob = CurrentJob();
	const bool bHeard = SearchJob && HasPower() && M->Story && M->Story->Rx.bPowered && !Held() && TerminalOnGlass() && ActiveTerminal == 1
		&& M->World && M->World->Area == TEXT("saro");
	if (bHeard && ReceiverTab == 0 && SearchJob->Stage == EJobStage::Pointed && SkyFix.IsValid() && SkyFixJob == SearchJob->Id)
	{
		using EP = FS47SkyAcquire::EPhase;
		const EP Now = SkyFix->State();
		if ((Now == EP::Search && SkyFix->Steady()) || Now == EP::Locking || Now == EP::Locked)
		{
			// taking the fix (the rings closing) is the closest the search gets; the held fix fades it into the lock confirm
			In.Use = EUse::Acquire; In.Closeness = Now == EP::Search ? SkyFix->Closeness() : 1.; In.bLocked = Now == EP::Locked;
		}
	}
	else if (bHeard && ReceiverTab == 1 && (SearchJob->Stage == EJobStage::Pointed || SearchJob->Stage == EJobStage::Integrating) && SkyAcquired() && PointReady() && Settle >= 1)
	{
		const FS47Profile P = EffectiveProfile(*SearchJob);
		In.Use = EUse::Tune; In.Closeness = M->Story->Rx.Quality(P); In.bLocked = M->Story->Rx.Pass(P);
	}
	// CROSSTALK-20261125 (S47Crosstalk.h): an unscheduled carrier on the air: on TUNE the layer follows the dial onto it too (the nearer of the two)
	{
		double XtClose = 0; bool bXtLocked = false;
		if (bHeard && ReceiverTab == 1 && CrosstalkTune(XtClose, bXtLocked) && XtClose > (In.Use == EUse::Tune ? In.Closeness : 0.))
		{ In.Use = EUse::Tune; In.Closeness = XtClose; In.bLocked = bXtLocked; }
	}
	In.bDuck = bAudioPlaying || M->Audio->PhonePlaying() || (M->FieldRadio.IsValid() && M->FieldRadio->DaleSpeaking());
	In.bCalm = M->Flow && M->Flow->bCalmFlash;
	if (In.Use == EUse::Off && !RxSearch.IsValid()) return; // nothing heard yet: nothing loaded
	if (!RxSearch.IsValid()) RxSearch = MakeShared<FS47RxSearch>();
	RxSearch->Frame(M->Audio, In, Dt);
}

void FS47FreeformSession::SkyChartStep(double Dt)
{
	// Called by the chart once a painted frame (SS47SkyChart::OnPaint): only the model and its sounds. What a lock means for the job
	// (the record, the toast, the page) waits for the session's own step (StepSkyFix), outside the painting.
	SyncSkyFix();
	if (!SkyFix.IsValid()) return;
	SkySound(SkyFix->Step(Dt), -1);
}

void FS47FreeformSession::SkyHeld(FJob& HeldJob, bool bByHand, bool bCarried)
{
	HeldJob.bSky = true;
	// LOOP-CAREFUL-PAYS-20261113 (-> M3, M2): a fix the assist pulled in (it had begun before the lock) earns no clean bonus on this card;
	// the hint's chevrons cost nothing. The programmatic way through (AcquireSky: bots, tests, scripts) counts as a hand fix, so that the
	// economy and the card player pay as before, and a discrepancy it registers narrows its bearing as a hand fix would.
	const bool bAssisted = bByHand && SkyFix.IsValid() && SkyFix->AssistLevel() > 0;
	HeldJob.SkyBy = bAssisted ? 2 : 1;
	// What the chart showed is what the take will be: decided here if the tuned receiver has not said so yet (DecideTake).
	if (HeldJob.TakeDecided < 0 && HeldJob.CaseTest < 0 && Tutorial != 1) DecideTake(HeldJob);
	// By hand the page stays a moment on the held fix, then goes over to TUNE; a script goes at once.
	SkyHandAt = FPlatformTime::Seconds() + (bByHand ? 1.6 : 0.);
	Feedback = bCarried ? TEXT("RECEIVER (centre PC): Fix carried over from TRACKING, where you found the source. Clean bonus kept. Now tune the work card on the TUNE page.")
		: bAssisted ? TEXT("RECEIVER (centre PC): Source acquired by the assist. FIX BY ASSIST / NO CLEAN BONUS on this card. Now tune the work card on the TUNE page.")
		: TEXT("RECEIVER (centre PC): Source acquired. Now tune the work card on the TUNE page.");
	Changed(Feedback);
}

void FS47FreeformSession::StepSkyFix()
{
	// A job back at the start has lost its fix with its pointing.
	for (FJob& Each : Work) if (Each.Stage == EJobStage::New && (Each.bSky || Each.SkyBy != 0)) { Each.bSky = false; Each.SkyBy = 0; }
	FJob* SkyJob = Job();
	// PT159-S6 (playtest d159: "double source search"): a source found by hand on TRACKING is the fix; the receiver's chart is not
	// solved a second time with the assist's 6 s clock running and NO CLEAN BONUS at the end of it.
	if (SkyJob && CarrySkyFix(*SkyJob)) return;
	if (SkyJob && SkyJob->Stage == EJobStage::Pointed && !SkyJob->bSky && SkyFix.IsValid() && SkyFixJob == SkyJob->Id && SkyFix->Locked()) SkyHeld(*SkyJob, true);
	if (SkyHandAt >= 0 && FPlatformTime::Seconds() >= SkyHandAt)
	{
		SkyHandAt = -1;
		// still on the chart, at the receiver: the page goes over to the frequency search
		if (SkyJob && SkyJob->bSky && SkyJob->Stage == EJobStage::Pointed && ActiveTerminal == 1 && ReceiverTab == 0 && TerminalOnGlass()) { ReceiverTab = 1; OpenReceiver(); }
	}
}

bool FS47FreeformSession::CarrySkyFix(FJob& SkyJob)
{
	// Found on TRACKING this job (FoundJobs: the search tick settled on the source, or the array already stood on it), pointed, and
	// the array standing steady on the card: the model's fix is taken at once, as a fix made by hand (SkyBy 1, clean bonus kept). The
	// chart then shows FIX HELD and the page goes over to TUNE. Until the array is steady the model has no bearings to hold; the
	// next step tries again, before the assist's clock (FS47SkyAcquire::AssistAfter) can run out on a steady array.
	if (!S47SkyTrackingCarries()) return false; // ACQUIRE-GATE-20261124: off by default, ACQUIRE is asked for
	if (FindOnReceiver()) return false; // FIND-ONCE-20261124: there is no TRACKING find to carry
	if (SkyJob.Stage != EJobStage::Pointed || SkyJob.bSky || !FoundJobs.Contains(SkyJob.Id)) return false; // (cheap, every step)
	if (!CarriesFix(true, false, true, SkyRuleLive(), HasPower(), PointReady(), Settle >= 1)) return false;
	SyncSkyFix();
	if (!SkyFix.IsValid() || SkyFixJob != SkyJob.Id || !SkyFix->Solve()) return false;
	SkyHeld(SkyJob, false, true);
	SkyHandAt = FPlatformTime::Seconds() + 1.6; // the held fix shows a moment on the chart, as a hand fix does
	return true;
}

bool FS47FreeformSession::AcquireSky()
{
	FJob* SkyJob = Job();
	if (!SkyJob) return false;
	if (SkyJob->bSky || SkyJob->Stage > EJobStage::Pointed) return true;
	if (SkyJob->Stage != EJobStage::Pointed || !HasPower() || !PointReady() || Settle < 1) return false;
	SyncSkyFix();
	if (!SkyFix.IsValid() || !SkyFix->Solve()) return false;
	SkyHeld(*SkyJob, false);
	return true;
}

FString FS47FreeformSession::SkyPrompt() const
{
	const FJob* SkyJob = CurrentJob();
	if (!SkyJob || !SkyFix.IsValid()) return ReceiverNextAction().ToUpper();
	using EP = FS47SkyAcquire::EPhase;
	const EP Now = SkyFix->State();
	// LOOP-CAREFUL-PAYS-20261113: an assisted fix says so, once, plainly, for as long as the chart shows it
	if (Now == EP::Locked && SkyJob->SkyBy == 2 && SkyJob->Stage == EJobStage::Pointed) return TEXT("FIX BY ASSIST / NO CLEAN BONUS ON THIS CARD. NEXT: THE TUNE PAGE.");
	if (Now == EP::Locked) return SkyJob->Stage == EJobStage::Pointed ? FString(TEXT("FIX HELD. NEXT: THE TUNE PAGE, AND THE FREQUENCY ON THE WORK CARD.")) : ReceiverNextAction().ToUpper();
	if (Now == EP::Locking) return TEXT("ON THE CROSSING. HOLD: THE RECEIVER IS TAKING THE FIX.");
	// Not pointed, no power, too few antennas: the receiver's own line says where to go.
	if (Now == EP::NoBearings) return ReceiverNextAction().ToUpper();
	if (!SkyFix->Steady()) return TEXT("THE ARRAY IS STILL TURNING. THE BEARINGS WILL HOLD ONCE IT IS ON TARGET.");
	if (SkyFix->AssistLevel() > 0) return TEXT("ASSIST ON: THE RECEIVER IS CLOSING IN BY ITSELF. YOU CAN STILL STEER.");
	const TCHAR* How = S47Gamepad::UsingGamepad() ? TEXT("RIGHT STICK OR D-PAD") : TEXT("MOUSE OR ARROW KEYS");
	if (SkyFix->HintShown()) return FString::Printf(TEXT("HINT: FOLLOW THE CHEVRONS INTO THE AMBER TRIANGLE AND REST THERE. (%s)"), How);
	return FString::Printf(TEXT("STEER THE RETICLE INTO THE AMBER TRIANGLE, WHERE THE BEARINGS CROSS. (%s)"), How);
}

double FS47FreeformSession::SiderealDeg() const
{
	// RX-LOOK-20261113: the world's own clock and date (WorldClock counts from midnight of the first calendar day), Mountain time,
	// at the valley's longitude: the same sky the game's moon and sun are worked out for (S47Weather).
	return S47SkySphere::LstDeg(DateOfDay(1).GetJulianDay() + (WorldClock + S47SkySphere::UtcBehindHours * 3600.) / 86400.);
}

TSharedRef<FS47RxFeed> FS47FreeformSession::RxFeed() const
{
	return MakeShared<FS47RxFeed>([this] { return RxLive(); });
}

FS47RxLive FS47FreeformSession::RxLive() const
{
	// RX-LOOK-20261113: see S47Freeform.h. Read every frame by the receiver's frame; nothing is decided or changed here.
	FS47RxLive Look;
	// (RX-LOOK gjennomgang 14 Nov: the clock by the rule for a clock in player text, S47RxLook::ClockLine; the other terminals keep theirs)
	Look.Clock = S47RxLook::ClockLine(TerminalClock());
	// "SARO OPS V4.2  TERM 3  OPR NIGHT", less the name the header draws large
	Look.Term = TerminalStation(1);
	Look.Name = TerminalName(1);
	Look.Term.RemoveFromStart(Look.Name + TEXT(" "));
	Look.bCalm = M && M->Flow && M->Flow->bCalmFlash;
	// RX-LOOK gjennomgang 14 Nov: the chart's sidereal time, held at the card's (S47SkySphere::CardLst), so that the card's label, the
	// readout and the stars agree whenever the player looks; with no card the station's own. The real sky outside is not this.
	Look.LstDeg = S47SkyChartSidereal(SkyFix.Get(), SiderealDeg());
	Look.Dishes = AvailableDishCount(); Look.Rate = ArrayMeasurementRate();
	const bool bWornArray = Field && Field->ArrayWear().bActive;
	// (the idle picture's own words for it, TerminalLines)
	Look.RateWord = Look.Dishes < (bWornArray ? FS47ArrayWear::MinDishes : 24) ? TEXT("BLOCKED") : Look.Dishes < 27 ? (bWornArray && Field->ArrayWear().DownCount() > 0 ? TEXT("WORN") : TEXT("DEGRADED")) : TEXT("FULL");
	const bool bPowerNow = HasPower();
	// where the array really points: the mean of the antennas on remote (the azimuth as a direction, so that 359 and 1 are north)
	if (M && M->Web && bPowerNow)
	{
		double SumSin = 0, SumCos = 0, SumEl = 0; int32 Answering = 0;
		for (int32 I = 0; I < M->Web->DishCount(); ++I)
		{
			if (!M->Web->DishRemoteAvailable(I)) continue;
			const double DishAzRad = FMath::DegreesToRadians(M->Web->DishAz(I));
			SumSin += FMath::Sin(DishAzRad); SumCos += FMath::Cos(DishAzRad); SumEl += M->Web->DishEl(I); ++Answering;
		}
		if (Answering > 0)
		{
			Look.bPointing = true; Look.El = SumEl / Answering;
			Look.Az = S47SkySphere::Wrap360(FMath::RadiansToDegrees(FMath::Atan2(SumSin, SumCos)));
		}
	}
	Look.Scope.bPowered = bPowerNow && M && M->Story && M->Story->Rx.bPowered;
	if (M && M->Story) { Look.Scope.Tuned = M->Story->Rx.Frequency; Look.Scope.Gain = M->Story->Rx.Gain; Look.Scope.Bandwidth = M->Story->Rx.Bandwidth; }
	S47RxLook::FStateIn In;
	In.bPower = bPowerNow;
	if (const FJob* LookJob = CurrentJob())
	{
		const FS47Profile LookCard = EffectiveProfile(*LookJob);
		Look.bJob = true; Look.CardMhz = LookCard.F;
		Look.Source = FS47Observing::Runs().IsValidIndex(LookJob->Source) ? FString(FS47Observing::Runs()[LookJob->Source].Source).ToUpper() : FString();
		Look.Scope.Card = LookCard.F; Look.Scope.FTol = LookCard.FTol; Look.Scope.Seed = GetTypeHash(LookJob->Id);
		const bool bTunedNow = M && M->Story && M->Story->Rx.Pass(LookCard);
		const bool bFixNow = SkyAcquired();
		const bool bChartLive = SkyFix.IsValid() && SkyFixJob == LookJob->Id;
		// What of the source reaches the tube: the carrier quality for the card, the array on target (as the receiver's monitor
		// lets it grow over the slew, ReceiverApproach), and the fix: before it the array is not phased up and the line is
		// faint, a little less so the nearer the reticle stands to the crossing.
		double Phased = bFixNow ? 1. : .15;
		if (!bFixNow && bChartLive && SkyFix->HasBearings()) Phased = .2 + .5 * SkyFix->Closeness();
		Look.Scope.Strength = (M && M->Story ? M->Story->Rx.Quality(LookCard) : 0.) * ReceiverApproach() * Phased;
		In.bJob = true; In.Stage = int32(LookJob->Stage); In.bNotUp = EveningGated(*LookJob);
		In.bBlocked = M && M->Web && LookJob->Stage <= EJobStage::Integrating && ArrayBlocked();
		In.bPointReady = PointReady(); In.bSettled = Settle >= 1; In.bSky = bFixNow; In.bTuned = bTunedNow;
		In.bSkyLocking = bChartLive && SkyFix->State() == FS47SkyAcquire::EPhase::Locking;
		// (the idle picture's own two conditions for ANOMALY DETECTED, TerminalLines: never earlier, never longer)
		// (Tom 15 Nov: the banner says it only from the reveal on, and blinks with the glass: AnomalyShow)
		const bool bRevealed = AnomalyShow() >= EAnomalyShow::BlinkOn && AnomalyShow() != EAnomalyShow::BlinkOff;
		In.bAnomalyAhead = bRevealed && LookJob->Stage == EJobStage::Pointed && ReceiverReady() && AnomalyAhead();
		In.bPlainOnTape = bRevealed && PlainAnomaly(*LookJob) && LookJob->Stage >= EJobStage::Integrating && LookJob->Stage <= EJobStage::Recorded && !LookJob->bAudioReviewed;
		In.bReference = LookJob->bControl && LookJob->ControlAt < 8 && LookJob->Phenomenon != TEXT("wrong_source");
		In.Elapsed = LookJob->Elapsed; In.Seconds = SourceSeconds(); In.ReferenceAt = LookJob->ControlAt;
		// (RX-LOOK gjennomgang 14 Nov: ReceiverNextAction's two other conditions)
		In.bCaseWaits = LookJob->CaseTest >= 0 && LookJob->Stage <= EJobStage::Pointed && !CasePrecondition(*LookJob).IsEmpty();
		In.bCrossRunning = bCrossRunning;
		// the waterfall marks a tick only as the tape passes it, while the take is being written (as the tape strip shows it)
		Look.bRecording = LookJob->Stage == EJobStage::Integrating && bTunedNow && In.bPointReady && In.bSettled;
		Look.Elapsed = LookJob->Elapsed; Look.Seconds = SourceSeconds();
		if (LookJob->Stage == EJobStage::Integrating) Look.Ticks = LookJob->TraceTicks;
	}
	Look.State = S47RxLook::StateOf(In);
	// (D45-20261110: while the array comes round the receiver says how far it has to go, as its old line beside the tabs did)
	if (Look.State.Id == S47RxLook::EState::Slewing) Look.State.Text = S47RxLook::SlewWords(ArrayErrorDeg());
	return Look;
}

TSharedRef<SWidget> FS47FreeformSession::SkyPage(TSharedPtr<SWidget>& KeysTo, TSharedRef<FS47RxFeed> Feed, TSharedPtr<float> BodyHigh)
{
	SyncSkyFix();
	const FJob* SkyJob = CurrentJob();
	const FString Name = SkyJob && FS47Observing::Runs().IsValidIndex(SkyJob->Source) ? FString(FS47Observing::Runs()[SkyJob->Source].Source).ToUpper() : FString(TEXT("SOURCE"));
	const TSharedRef<SS47SkyChart> Chart = SNew(SS47SkyChart).Model(SkyFix)
		.OnStep([this](double Dt) { SkyChartStep(Dt); })
		.OnKey([this](int32 Kind) { SkySound(0, Kind); })
		.Calm([this] { return M && M->Flow && M->Flow->bCalmFlash; })
		.Sidereal([this] { return S47SkyChartSidereal(SkyFix.Get(), SiderealDeg()); })
		.Source(Name)
		.CardShown([this] { return SourceFound(); }); // TOM-TRACK-20261117: the card's place unmarked until found by ear
	// The chart has the keys first while there is a search to steer (the arrow keys, the walk keys, a d-pad).
	if (SkyFix.IsValid() && !SkyFix->Locked()) KeysTo = Chart;
	// Without a pointer: five-degree steps, the way the key points on the glass, always land near enough to be eased in
	// (FS47SkyAcquire::CaptureRadius). RX-LOOK gjennomgang 14 Nov: the step keys take no keyboard focus, so a click on one leaves the
	// arrow keys with the chart. (The tabs and TUNE > build the page again, and the screen gives the keys to the new page's target;
	// on TUNE there is nothing to steer, and the arrows walking between its dial keys is the screen's ordinary way round it.)
	auto Nudge = [this, Chart](double Across, double Up) { return [this, Chart, Across, Up] { SyncSkyFix(); if (SkyFix.IsValid()) SkyFix->Nudge(Chart->SkyStep(FVector2D(Across, Up)) * 5.); }; };
	const TAttribute<bool> CanSteer = TAttribute<bool>::CreateLambda([this] { return SkyFix.IsValid() && SkyFix->State() == FS47SkyAcquire::EPhase::Search; });
	// RX-LOOK-20261113 (Tom's reference): the sphere as the main panel, the waterfall, the spectrum and the tracking readouts in a
	// column to its right, the I and Q strips under them with the step keys and the way on. The main row takes what the frame's
	// body has left over the strip, so the page fills the glass and never asks to be scrolled.
	// (round 2: the strip is four units higher and the step keys a little wider, for letters of the next step's size)
	constexpr float StripHigh = 64.f, RightWide = 338.f;
	const TAttribute<FOptionalSize> MainHigh = TAttribute<FOptionalSize>::CreateLambda([BodyHigh] { return FOptionalSize(FMath::Max(240.f, (BodyHigh.IsValid() ? *BodyHigh : 520.f) - StripHigh - 8.f)); });
	const TSharedRef<SWidget> SkyMain = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)
		[
			SkyT::RxPanel(TEXT("EQUATORIAL CELESTIAL SPHERE"), SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[Chart],
				TAttribute<FString>::CreateLambda([this] { return SourceFound() ? FString::Printf(TEXT("CARD AZ %s  EL %s"), *S47RxLook::Num(TargetAz(), 1), *S47RxLook::Num(TargetEl(), 1)) : FString(TEXT("CARD AZ ---  EL ---")); })) // TOM-TRACK-20261117
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox).WidthOverride(RightWide)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().FillHeight(.27f).Padding(0, 0, 0, 6)
				[SkyT::RxPanel(TEXT("SIGNAL WATERFALL"), SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[SNew(SS47RxFall).Feed(Feed)],
					TAttribute<FString>::CreateLambda([Feed] { return FString::Printf(TEXT("+/- %s kHz"), *S47RxLook::Num(1000. * S47RxLook::HalfSpan(Feed->Now().Scope.FTol))); }))]
				+ SVerticalBox::Slot().FillHeight(.30f).Padding(0, 0, 0, 6)
				[SkyT::RxPanel(TEXT("FFT SPECTRUM"), SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[SNew(SS47RxFft).Feed(Feed)],
					TAttribute<FString>::CreateLambda([Feed] { return FString::Printf(TEXT("BW %s kHz"), *S47RxLook::Num(Feed->Now().Scope.Bandwidth)); }))]
				+ SVerticalBox::Slot().FillHeight(.43f)
				[SkyT::RxPanel(TEXT("ACQUISITION / TRACKING"), SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[SNew(SS47RxTrack).Feed(Feed).Model(SkyFix).View([Weak = TWeakPtr<SS47SkyChart>(Chart)] { const TSharedPtr<SS47SkyChart> Pinned = Weak.Pin(); return Pinned.IsValid() ? Pinned->OpenView() : SS47SkyChart::PlotFor(FVector2f(716, 440)).View; })])]
			]
		];
	const TSharedRef<SWidget> SkyStrip = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)
		[SkyT::RxPanel(TEXT("I (IN-PHASE)"), SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[SNew(SS47RxIq).Feed(Feed)],
			TAttribute<FString>::CreateLambda([Feed] { return FString::Printf(TEXT("LOCK %s %%"), *S47RxLook::Num(100. * FMath::Clamp(Feed->Now().Scope.Strength, 0., 1.))); }))]
		+ SHorizontalBox::Slot().FillWidth(1).Padding(0, 0, 8, 0)
		[SkyT::RxPanel(TEXT("Q (QUADRATURE)"), SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[SNew(SS47RxIq).Feed(Feed).bQuadrature(true)])]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox).WidthOverride(270)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().FillHeight(1).Padding(0, 0, 0, 4)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1)
					+ SHorizontalBox::Slot().FillWidth(1).Padding(3, 0)[SkyT::RxKey(TEXT("UP 5\u00b0"), Nudge(0, 1), false, CanSteer, 22, false)]
					+ SHorizontalBox::Slot().FillWidth(1)
				]
				+ SVerticalBox::Slot().FillHeight(1)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1)[SkyT::RxKey(TEXT("LEFT 5\u00b0"), Nudge(-1, 0), false, CanSteer, 22, false)]
					+ SHorizontalBox::Slot().FillWidth(1).Padding(3, 0)[SkyT::RxKey(TEXT("DOWN 5\u00b0"), Nudge(0, -1), false, CanSteer, 22, false)]
					+ SHorizontalBox::Slot().FillWidth(1)[SkyT::RxKey(TEXT("RIGHT 5\u00b0"), Nudge(1, 0), false, CanSteer, 22, false)]
				]
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(8, 0, 0, 0)
		[
			SNew(SBox).WidthOverride(96)[SkyT::RxKey(TEXT("TUNE >"), [this] { ReceiverTab = 1; OpenReceiver(); }, true, TAttribute<bool>::CreateLambda([this] { return SkyAcquired(); }), 24)]
		];
	return S47Kit::Col({ SNew(SBox).HeightOverride(MainHigh)[SkyMain], SNew(SBox).HeightOverride(StripHigh)[SkyStrip] }, 6.f);
}

bool FS47FreeformSession::SkySelfTest(TArray<FString>& Lines)
{
	bool bOk = FS47SkyAcquire::SelfTest(Lines) & SS47SkyChart::SelfTest(Lines);
	// RX-LOOK-20261113: the sphere's arithmetic and star table, the frame's words, effects and scopes, and the painted parts' own rules
	bOk &= S47SkySphere::SelfTest(Lines);
	bOk &= S47RxLook::SelfTest(Lines);
	bOk &= S47RxLookPaint::SelfTest(Lines);
	auto Check = [&](bool bPass, const TCHAR* What) { bOk &= bPass; Lines.Add(FString(bPass ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("sky acquire: ") + What); };
	// The session's side, as far as it goes without a station round it (no array to settle: the model's own tests cover the lock).
	FS47FreeformSession S(nullptr); S.Begin(nullptr);
	const bool bJobs = S.Work.Num() >= 2 && S.CurrentJob() != nullptr;
	if (!bJobs) { Check(false, TEXT("a fresh session has jobs to test with")); S.Stop(); return false; }
	Check(!S.SkyRuleLive() && S.SkyAcquired() && !S.Work[0].bSky, TEXT("a developer run keeps the old rule: recording does not wait for the sky fix"));
	S.TestSkyRule();
	Check(S.SkyRuleLive() && !S.SkyAcquired() && !S.AcquireSky(), TEXT("where the rule is live a job that is not pointed has no fix, and the programmatic path gives none"));
	S.Work[0].Stage = EJobStage::Pointed;
	Check(!S.SkyAcquired() && !S.AcquireSky() && !S.Work[0].bSky, TEXT("a pointed job with no settled array: still no fix by the programmatic path"));
	// Review, 13 November: this check used to set the job's flag itself and then ask for it, which could not fail. Now the fix is
	// made the way the chart makes it: the session's own model for this job (SyncSkyFix), an array standing on the card and
	// steady (the self-test has no station to ask, so the model is told so directly), the model's way through (Solve), and the
	// session's step (StepSkyFix), which is what turns the model's lock into the job's fix and says how it was made.
	const double Tick = 1. / 60.;
	auto Standing = [](FVector2D Toward)
	{
		TArray<FS47SkyAcquire::FDish> Dishes;
		for (int32 I = 0; I < FS47SkyAcquire::DishCount; ++I)
		{
			FS47SkyAcquire::FDish D; D.bOn = true; D.Point = Toward;
			const double Arm = FMath::DegreesToRadians(120. * FS47SkyAcquire::ArmOf(I)), Reach = 40. * (1 + I % (FS47SkyAcquire::DishCount / FS47SkyAcquire::ArmCount));
			D.Ground = FVector2D(FMath::Sin(Arm) * Reach, FMath::Cos(Arm) * Reach);
			Dishes.Add(D);
		}
		return Dishes;
	};
	const FVector2D OnCard(S.TargetAz(), S.TargetEl());
	S.SyncSkyFix();
	const bool bModel = S.Job() == &S.Work[0] && S.SkyFix.IsValid() && S.SkyFixJob == S.Work[0].Id && !S.SkyFix->HasBearings() && !S.SkyFix->Locked() && !S.SkyFix->Solve();
	S.StepSkyFix();
	const bool bNoneYet = !S.Work[0].bSky && S.Work[0].SkyBy == 0 && !S.SkyAcquired();
	if (S.SkyFix.IsValid()) S.SkyFix->SetArray(Standing(OnCard), true, true);
	const bool bSolved = S.SkyFix.IsValid() && S.SkyFix->Solve() && S.SkyFix->Locked();
	const bool bNotByItself = !S.Work[0].bSky && !S.SkyAcquired(); // the model's lock alone is not yet the job's fix
	S.StepSkyFix();
	Check(bModel && bNoneYet && bSolved && bNotByItself && S.Work[0].bSky && S.Work[0].SkyBy == 1 && S.SkyAcquired() && S.AcquireSky(),
		*FString::Printf(TEXT("a fix made on the chart: no bearings, no fix; the model locked and the session's step taken, the job's fix is held and counted as made by hand (how it was made: %d)"), S.Work[0].SkyBy));
	S.SkyHandAt = -1; // (by hand the page would go over to TUNE a moment later: there is no page here)
	S.Work[1].Stage = EJobStage::New; S.Work[1].bSky = true; // (cannot happen in play: a fix needs a pointed array; the save must not keep it)
	const auto Kept = S47J::Read(S47J::Write(S.Save()));
	FS47FreeformSession Again(nullptr); Again.Begin(Kept);
	Check(Again.Work.Num() == S.Work.Num() && Again.Work[0].Stage == EJobStage::Pointed && Again.Work[0].bSky && Again.Work[0].SkyBy == 1 && !Again.Work[1].bSky, TEXT("a pointed job's fix and how it was made survive a Continue; a job that is not pointed has none to keep"));
	{
		// the same job back at the start and pointed again, and this time nobody touches the chart: the fix is dropped with the
		// pointing, the search begins again, the assist brings the reticle in, and the fix is counted as assisted
		S.Work[0].Stage = EJobStage::New; S.StepSkyFix(); S.SyncSkyFix();
		const bool bDropped = !S.Work[0].bSky && S.Work[0].SkyBy == 0 && S.SkyFix.IsValid() && !S.SkyFix->Locked();
		S.Work[0].Stage = EJobStage::Pointed;
		double Waited = 0;
		for (; S.SkyFix.IsValid() && Waited < 60. && !S.SkyFix->Locked(); Waited += Tick) { S.SkyFix->SetArray(Standing(OnCard), true, true); S.SkyFix->Step(Tick); }
		const bool bLockedAlone = S.SkyFix.IsValid() && S.SkyFix->Locked() && !S.Work[0].bSky;
		S.StepSkyFix();
		Check(bDropped && bLockedAlone && Waited > FS47SkyAcquire::AssistAfter && S.Work[0].bSky && S.Work[0].SkyBy == 2,
			*FString::Printf(TEXT("back at the start the fix is dropped; pointed again and left alone, the assist takes the fix after %.1f s and it is counted as assisted (how it was made: %d)"), Waited, S.Work[0].SkyBy));
		S.SkyHandAt = -1; // (by hand the page would go over to TUNE a moment later: there is no page here)
	}
	{
		// PT159-S6: a source found by hand on TRACKING carries over to the receiver: no second search, no assist, the clean bonus kept
		Check(CarriesFix(true, false, true, true, true, true, true) && !CarriesFix(true, false, false, true, true, true, true)
			&& !CarriesFix(true, true, true, true, true, true, true) && !CarriesFix(false, false, true, true, true, true, true)
			&& !CarriesFix(true, false, true, true, true, false, true) && !CarriesFix(true, false, true, true, true, true, false),
			TEXT("the tracking fix carries over only for a job found on TRACKING, pointed, its array on target and settled, and not held yet"));
		FS47FreeformSession C(nullptr); C.Begin(nullptr);
		if (C.Work.Num() > 0)
		{
			C.TestSkyRule(); C.Work[0].Stage = EJobStage::Pointed;
			C.SyncSkyFix();
			const bool bCarryModel = C.SkyFix.IsValid() && !C.SkyFix->HasBearings();
			if (C.SkyFix.IsValid()) C.SkyFix->SetArray(Standing(FVector2D(C.TargetAz(), C.TargetEl())), true, true);
			const bool bCarrySolved = C.SkyFix.IsValid() && C.SkyFix->Solve();
			C.SkyHeld(C.Work[0], false, true); C.SkyHandAt = -1;
			Check(bCarryModel && bCarrySolved && C.Work[0].bSky && C.Work[0].SkyBy == 1 && CleanBonusFor(C.Work[0]) && C.SkyAcquired()
				&& C.Feedback.Contains(TEXT("carried over from TRACKING")) && !C.Feedback.Contains(TEXT("NO CLEAN BONUS")),
				*FString::Printf(TEXT("a carried tracking fix is held as a hand fix (how it was made: %d), keeps the clean bonus and says so"), C.Work[0].SkyBy));
		}
		else Check(false, TEXT("a fresh session has a job to carry a tracking fix for"));
		C.Stop();
	}
	{
		// ACQUIRE-GATE-20261124 (Tom 24 Nov): TUNE cannot begin until the source is acquired on the sky chart, on every card kind, even
		// with the source found on TRACKING (POINT ARRAY is only offered then, so every live card has it) and the job pointed
		const IConsoleVariable* Carry = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.rx.TrackingCarriesFix"));
		const bool bDefault = Carry && (uint32(Carry->GetFlags()) & uint32(ECVF_SetByMask)) == uint32(ECVF_SetByConstructor);
		Check(Carry && (!bDefault || !S47SkyTrackingCarries()), TEXT("at its default s47.rx.TrackingCarriesFix carries no TRACKING fix over: ACQUIRE is asked for"));
		FS47FreeformSession G(nullptr); G.Begin(nullptr);
		int32 Kinds = 0;
		FString Skipped;
		if (G.Work.Num() > 0)
		{
			G.TestSkyRule();
			for (int32 Src = 0; Src < FS47Observing::Runs().Num(); ++Src)
			{
				FJob& GJob = G.Work[0];
				GJob.Stage = EJobStage::New; G.StepSkyFix(); // (any fix from the kind before is dropped with the pointing)
				GJob.Source = Src; GJob.Stage = EJobStage::Pointed; G.FoundJobs.Add(GJob.Id);
				G.SyncSkyFix(); G.StepSkyFix(); G.SkyHandAt = -1;
				++Kinds;
				if (bDefault && (GJob.bSky || G.SkyAcquired())) Skipped += FString::Printf(TEXT(" %d"), Src);
			}
		}
		Check(Kinds > 0 && Skipped.IsEmpty(), *FString::Printf(TEXT("on every card kind (%d), pointed and found on TRACKING, TUNE waits for the ACQUIRE fix%s"), Kinds, Skipped.IsEmpty() ? TEXT("") : *(TEXT(": NOT for sources") + Skipped)));
		G.Stop();
	}
	{
		// FIND-ONCE-20261124 / TRACK-REQUIRED-20261124 (Tom 24 Nov: "the player MUST carry out TRACKING ... then POINT ARRAY, THEN
		// acquire the right point on the sky, THEN tune"). s47.rx.FindOnReceiver is 0 by default; both values are tried here by the
		// test's own value (and the live default once more): at 0 POINT ARRAY waits for the find by ear on TRACKING, at 1 it is offered
		// at once, and at either TUNE does not open on any card kind until ACQUIRE has been done on the receiver.
		auto AtDefault = [](const TCHAR* Name) { const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name); return V && (uint32(V->GetFlags()) & uint32(ECVF_SetByMask)) == uint32(ECVF_SetByConstructor); };
		const bool bDefaults = AtDefault(TEXT("s47.rx.FindOnReceiver")) && AtDefault(TEXT("s47.rx.TrackingCarriesFix"));
		Check(!bDefaults || !FindOnReceiver(), TEXT("TRACK-REQUIRED: at its default s47.rx.FindOnReceiver is 0: TRACKING is required"));
		Check(PointOffers(true, true, false, false) && !PointOffers(false, true, false, false) && PointOffers(false, true, true, false)
			&& !PointOffers(true, false, false, false) && !PointOffers(true, true, true, true),
			TEXT("FIND-ONCE: POINT ARRAY is offered without a search where the receiver finds the source; with the switch at 0 only on the source; never past the pointing or before the card's window"));
		Check(!TuneOpens(false, false) && TuneOpens(true, false) && TuneOpens(false, true),
			TEXT("TRACK-REQUIRED: TUNE waits for the ACQUIRE fix whatever s47.rx.FindOnReceiver says (the big night's take excepted)"));
		const bool bCarryOff = AtDefault(TEXT("s47.rx.TrackingCarriesFix")) && !S47SkyTrackingCarries();
		for (const int32 Value : { -1, 0, 1 })
		{
			if (Value < 0 && !bDefaults) continue; // (the live default only where nobody has set the switches)
			S47FindOnReceiverTest = Value;
			const bool bFind = FindOnReceiver();
			FS47FreeformSession P(nullptr); P.Begin(nullptr);
			int32 Kinds = 0;
			FString Failed;
			if (P.Work.Num() > 0 && bCarryOff)
			{
				P.TestSkyRule();
				for (int32 Src = 0; Src < FS47Observing::Runs().Num(); ++Src)
				{
					FJob& PJob = P.Work[0];
					PJob.Stage = EJobStage::New; P.StepSkyFix(); P.SyncSkyFix();
					PJob.Source = Src; P.FoundJobs.Remove(PJob.Id); P.AimJob.Empty(); P.bAimLocked = false; P.TestEndFirstShift();
					// on TRACKING, nothing aimed and nothing found: at 0 no POINT ARRAY, no figures, the reason says BY EAR; at 1 both at once
					const bool bBefore = bFind ? (P.PointOffered() && P.SourceFound() && !P.PointWhy().Contains(TEXT("BY EAR")))
						: (!P.PointOffered() && !P.SourceFound() && P.PointWhy().Contains(TEXT("BY EAR")) && P.JobNextAction(PJob).Contains(TEXT("BY EAR")));
					const bool bNewShut = !P.TuneOpen() && P.ReceiverTabFor(RxTune) == RxAcquire;
					// the find by ear: the + on the source (as SetAim leaves it there)
					P.AimJob = PJob.Id; P.Aim = FVector2D(FMath::Clamp(P.TargetAz(), 0., 180.), FMath::Clamp(P.TargetEl(), 0., 90.));
					const bool bFound = P.AimOnTarget() && P.PointOffered() && P.SourceFound() && !P.PointWhy().Contains(TEXT("BY EAR")) && !P.TuneOpen();
					// pointed, with the TRACKING find on record: TUNE stays shut until the chart's fix
					PJob.Stage = EJobStage::Pointed; P.FoundJobs.Add(PJob.Id);
					P.SyncSkyFix(); P.StepSkyFix(); P.SkyHandAt = -1;
					const bool bPointedShut = !PJob.bSky && !P.TuneOpen() && P.ReceiverTabFor(RxTune) == RxAcquire && P.ReceiverTabFor(RxArray) == RxArray;
					if (P.SkyFix.IsValid()) P.SkyFix->SetArray(Standing(FVector2D(P.TargetAz(), P.TargetEl())), true, true);
					const bool bFixMade = P.SkyFix.IsValid() && P.SkyFix->Solve();
					P.StepSkyFix(); P.SkyHandAt = -1;
					const bool bOpen = bFixMade && PJob.bSky && PJob.SkyBy == 1 && P.TuneOpen() && P.ReceiverTabFor(RxTune) == RxTune;
					++Kinds;
					if (!(bBefore && bNewShut && bFound && bPointedShut && bOpen)) Failed += FString::Printf(TEXT(" %d(%d%d%d%d%d)"), Src, bBefore ? 1 : 0, bNewShut ? 1 : 0, bFound ? 1 : 0, bPointedShut ? 1 : 0, bOpen ? 1 : 0);
				}
			}
			S47FindOnReceiverTest = -1;
			P.Stop();
			const TCHAR* Which = Value < 0 ? TEXT("the defaults") : Value == 0 ? TEXT("s47.rx.FindOnReceiver 0") : TEXT("s47.rx.FindOnReceiver 1");
			const TCHAR* Rule = bFind ? TEXT("POINT ARRAY is offered without a search") : TEXT("POINT ARRAY is not enabled before the find by ear on TRACKING");
			Check(!bCarryOff || (Kinds > 0 && Failed.IsEmpty()), *FString::Printf(TEXT("TRACK-REQUIRED: with %s, on every card kind (%d) %s, and TUNE cannot open before ACQUIRE on the receiver; the hand fix opens it%s"), Which, Kinds, Rule, Failed.IsEmpty() ? TEXT("") : *(TEXT(": NOT for sources") + Failed)));
		}
		// the texts: the four steps in order, none said to be skipped
		const FString Accept = TutorialAcceptLine(TEXT("FF-D0001-J1"), 20, 4, true), Track = TutorialAcceptLine(TEXT("FF-D0001-J1"), 20, 4, true, true);
		const FString Steps = JobSteps(true, true), StepsOne = JobSteps(false, true);
		const auto InOrder = [](const FString& Text, std::initializer_list<const TCHAR*> Words) { int32 From = -1; for (const TCHAR* W : Words) { const int32 At = Text.Find(W, ESearchCase::IgnoreCase, ESearchDir::FromStart, From + 1); if (At <= From) return false; From = At; } return true; };
		Check(Accept.Contains(TEXT("sky chart (ACQUIRE)")) && !Accept.Contains(TEXT("TRACKING")) && InOrder(Track, { TEXT("by ear at TRACKING"), TEXT("point the array"), TEXT("(ACQUIRE)"), TEXT("tune") })
			&& InOrder(Steps, { TEXT("1 TRACKING: FIND THE SOURCE BY EAR"), TEXT("2 POINT ARRAY"), TEXT("3 RECEIVER: ACQUIRE"), TEXT("4 TUNE") }) && InOrder(StepsOne, { TEXT("1 TRACKING: POINT ARRAY"), TEXT("2 RECEIVER: ACQUIRE"), TEXT("3 TUNE") })
			&& SlewLine(true, 0, true).EndsWith(TEXT("THEN ACQUIRE")) && SlewLine(true, 0).EndsWith(TEXT("THEN TUNE")),
			TEXT("TRACK-REQUIRED: the first job's acceptance, the work card's steps and the settling line name TRACKING, POINT ARRAY, ACQUIRE and TUNE in that order"));
		const FString Lint = S47Dossier::LintWords({ Accept, Track, Steps, StepsOne, JobSteps(true, false), TEXT("SEARCHING: FIND THE SOURCE BY EAR"), TEXT("ON SOURCE / LOCKED: POINT ARRAY"), TEXT(">> ON SOURCE / LOCKED <<"),
			TEXT("FIND THE SOURCE BY EAR: MOVE THE YELLOW + (DRAG, OR AZ / EL KEYS). THE TICK GROWS LOUD AND LOCKS ON IT."), TEXT("TRACKING (right PC): FIND PSR B1133+16 BY EAR, THEN POINT THE ARRAY") });
		Check(Lint.IsEmpty(), *FString::Printf(TEXT("TRACK-REQUIRED: the new lines pass the word check%s"), *Lint.Left(200)));
	}
	{
		// TRACK-PEAK-20261124 (Tom 24 Nov: "louder sound when the point is reached"): the search tick at s47.rx.TrackPeak 1 climbs with
		// the cube of the nearness (flat far off, steep near), its hiss thins and is gone on the source, and on the source it is clearly
		// louder and longer; well under a clip. At 0 the tick's figures are those of d45-d203 exactly.
		const IConsoleVariable* Peak = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.rx.TrackPeak"));
		const bool bPeakDefault = Peak && (uint32(Peak->GetFlags()) & uint32(ECVF_SetByMask)) == uint32(ECVF_SetByConstructor);
		Check(Peak && (!bPeakDefault || TrackPeak()), TEXT("TRACK-PEAK: at its default s47.rx.TrackPeak is on"));
		const FProbeLevel Far = ProbeLevel(0, true), Half = ProbeLevel(.5f, true), Close = ProbeLevel(.9f, true), On = ProbeLevel(1, true);
		const bool bSteep = Far.Gain < Half.Gain && Half.Gain < Close.Gain && Close.Gain < On.Gain && (Close.Gain - Half.Gain) > 3.f * (Half.Gain - Far.Gain)
			&& On.Gain >= 1.8f * Close.Gain && On.Gain >= 2.5f * ProbeLevel(1, false).Gain && On.Gain <= .1f && On.Dur > Close.Dur;
		const bool bHiss = Far.Hiss > Close.Hiss && Close.Hiss > 0.f && On.Hiss == 0.f;
		const FProbeLevel Old0 = ProbeLevel(0, false), Old5 = ProbeLevel(.5f, false), Old1 = ProbeLevel(1, false);
		const bool bOld = Old0.Gain == .016f && Old0.Freq == 420.f && Old0.Hiss == 0.f && FMath::IsNearlyEqual(Old5.Gain, .022f) && Old1.Gain == .030f && Old1.Freq == 1480.f && Old1.Dur == .022f && Old1.Gap == .07;
		Check(bSteep && bHiss && bOld, *FString::Printf(TEXT("TRACK-PEAK: the tick climbs steeply to the source (gain %.3f far, %.3f half, %.3f close, %.3f on), its hiss thins (%.3f, %.3f, none on it); at 0 as before"), Far.Gain, Half.Gain, Close.Gain, On.Gain, Far.Hiss, Close.Hiss));
	}
	{
		// TUNE-VARIETY-20261124 (Tom 24 Nov: "make the tuning signals look different every time"): the TUNE zoom's own look per job.
		const IConsoleVariable* Variety = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.rx.TuneVariety"));
		const bool bVarietyDefault = Variety && (uint32(Variety->GetFlags()) & uint32(ECVF_SetByMask)) == uint32(ECVF_SetByConstructor);
		Check(Variety && (!bVarietyDefault || FS47FreeformJobs::TuneVariety()), TEXT("TUNE-VARIETY: at its default s47.rx.TuneVariety is on"));
		FS47FreeformSession V(nullptr); V.Begin(nullptr);
		int32 Pairs = 0, Plain = 0, LookKept = 0, Shown = 0;
		bool bFair = true, bKinds = true, bOff = true;
		for (int32 Src = 0; Src < 4; ++Src)
		{
			float Lo = 9, Hi = -9;
			S47FreeformTerminal::FTuneLook Was;
			for (int32 Day = 2; Day <= 17; ++Day)
			{
				FJob Each; Each.Id = FString::Printf(TEXT("FF-D%04d-J%d"), Day, Src < 2 ? Src + 1 : 3); Each.Day = Day; Each.Source = Src;
				const auto Look = S47FreeformTerminal::TuneLook(V.TuneSeed(Each), Src, true), LookAgain = S47FreeformTerminal::TuneLook(V.TuneSeed(Each), Src, true);
				LookKept += Look.Same(LookAgain) ? 1 : 0; ++Shown;
				bKinds &= Look.Kind == S47FreeformTerminal::TuneKind(Src);
				// fair: the target off the centre but inside the window, the lobe past the hold window and weaker, the spurs clear of it
				bFair &= FMath::Abs(Look.Place) >= .15f && FMath::Abs(Look.Place) <= .6f && Look.Width >= .75f && (Look.LobeGain == 0.f || (FMath::Abs(Look.LobeAt) >= 2.6f && Look.LobeGain <= .38f));
				for (int32 K = 0; K < Look.Spurs; ++K) bFair &= FMath::Abs(Look.SpurAt[K] - Look.Place) >= .4f - 1e-4f && Look.SpurGain[K] <= 22.f;
				const auto Off = S47FreeformTerminal::TuneLook(V.TuneSeed(Each), Src, false);
				bOff &= !Off.bOn && Off.Place == 0.f && Off.Spurs == 0 && Off.LobeGain == 0.f;
				if (Day > 2) { ++Pairs; Plain += Look.Apart(Was) >= 1.f && !Look.Same(Was) ? 1 : 0; }
				Was = Look; Lo = FMath::Min(Lo, Look.Place); Hi = FMath::Max(Hi, Look.Place);
			}
			bFair &= Hi - Lo >= .6f; // the target stands in many places across the kind's jobs
		}
		bKinds &= S47FreeformTerminal::TuneKind(0) == 0 && S47FreeformTerminal::TuneKind(1) == 1 && S47FreeformTerminal::TuneKind(2) == 2 && S47FreeformTerminal::TuneKind(3) == 0;
		// a Continue keeps every job's look: the seed comes from saved figures only
		FS47FreeformSession Back(nullptr); Back.Begin(S47J::Read(S47J::Write(V.Save())));
		bool bContinue = Back.Work.Num() == V.Work.Num() && V.Work.Num() > 0;
		for (int32 I = 0; bContinue && I < V.Work.Num(); ++I) bContinue &= Back.TuneSeed(Back.Work[I]) == V.TuneSeed(V.Work[I]);
		Back.Stop(); V.Stop();
		Check(LookKept == Shown && Pairs > 0 && Plain * 20 >= Pairs * 19 && bFair && bKinds && bOff && bContinue,
			*FString::Printf(TEXT("TUNE-VARIETY: two different jobs of the same kind get visibly different tune looks (%d of %d), the same job the same one twice (%d of %d) and after a Continue (%d); the kind keeps its shape; the peak stays findable (%d); at 0 the look as before (%d)"),
				Plain, Pairs, LookKept, Shown, bContinue ? 1 : 0, bFair ? 1 : 0, bOff ? 1 : 0));
	}
	// a save from before the sky chart: no field, no fix, and none written back for it
	auto Old = S.Save();
	for (const auto& V : S47J::Arr(Old, TEXT("jobs"))) if (V && V->Type == EJson::Object) V->AsObject()->RemoveField(TEXT("sky"));
	FS47FreeformSession Before(nullptr); Before.Begin(S47J::Read(S47J::Write(Old)));
	bool bNone = Before.Work.Num() == S.Work.Num();
	for (const FJob& Each : Before.Work) bNone &= !Each.bSky;
	const auto Rewritten = Before.Save();
	for (const auto& V : S47J::Arr(Rewritten, TEXT("jobs"))) bNone &= V && V->Type == EJson::Object && !V->AsObject()->HasField(TEXT("sky"));
	Check(bNone, TEXT("a save from before the sky chart reads as it did: no fix held, none written"));
	// past recording the fix is no longer asked for; back at the start it is dropped
	S.Work[0].bSky = false; S.Work[0].Stage = EJobStage::Integrating;
	const bool bPast = S.SkyAcquired() && S.AcquireSky();
	S.Work[0].Stage = EJobStage::New; S.Work[0].bSky = true; S.StepSkyFix();
	Check(bPast && !S.Work[0].bSky && !S.Work[1].bSky && !S.SkyAcquired(), TEXT("a job past recording asks for no fix; a job back at the start has lost it"));
	Check(!S.SkyPrompt().IsEmpty() && !S.SkyOdd(), TEXT("the page has a line to say with no chart open, and an ordinary card is ordinary"));
	{ // RX-LOOK-20261113: the frame's reading, as far as it goes without a station round it
		const FS47RxLive Bare = S.RxLive();
		// RX-LOOK gjennomgang 14 Nov: the header's clock as the frame draws it, at a minute that would read 47 and one that would not
		// (it used to be compared with the terminal's own clock, which it was a copy of)
		const double ClockWas = S.WorldClock;
		S.WorldClock = FMath::FloorToDouble(ClockWas / 86400.) * 86400. + 23. * 3600. + 47. * 60. + 12.;
		const FString At47 = S.RxLive().Clock, Terminal47 = S.TerminalClock();
		S.WorldClock = FMath::FloorToDouble(ClockWas / 86400.) * 86400. + 21. * 3600. + 14. * 60.;
		const FString At14 = S.RxLive().Clock, Terminal14 = S.TerminalClock();
		S.WorldClock = ClockWas;
		const bool bClock = Terminal47.EndsWith(TEXT("23:47")) && At47 == Terminal47.LeftChop(5) + TEXT("23:48") && !S47Script::SaysFortySeven(At47) && At14 == Terminal14 && At14.EndsWith(TEXT("21:14"))
			&& S47RxLook::ClockLine(TEXT("28-APR-86 08:15")) == TEXT("28-APR-86 08:16") && S47RxLook::ClockLine(TEXT("NO CLOCK")) == TEXT("NO CLOCK");
		// RX-LOOK gjennomgang 14 Nov: the chart's sidereal time is the card's and does not follow the clock
		S.SyncSkyFix();
		const double ChartAt = S.RxLive().LstDeg;
		S.WorldClock = ClockWas + 3. * 3600.;
		const double ChartLater = S.RxLive().LstDeg, StationLater = S.SiderealDeg();
		S.WorldClock = ClockWas;
		const bool bHeld = S.SkyFix.IsValid() && S.SkyFix->CardRun() >= 0 && ChartAt == S47SkySphere::CardLst(S.SkyFix->CardRun()) && ChartLater == ChartAt && FMath::Abs(S47SkySphere::Wrap180(StationLater - S.SiderealDeg())) > 40.;
		Check(bHeld, *FString::Printf(TEXT("the receiver's chart stands at the card's sidereal time (%.2f h) whatever the clock; the station's own moves on (%.2f h three hours later)"), ChartAt / 15., StationLater / 15.));
		Check(bClock, *FString::Printf(TEXT("the receiver's header clock never reads 47: the terminal's %s is drawn %s, its %s as it is"), *Terminal47, *At47, *Terminal14));
		const bool bSky = FMath::IsFinite(S.SiderealDeg()) && S.SiderealDeg() >= 0 && S.SiderealDeg() < 360;
		// the first morning at 08:00, the session's own first date (28 April 1986: a little after 22 h 18 min of sidereal time)
		FS47FreeformSession Fresh(nullptr); Fresh.Begin(nullptr);
		const FDateTime FirstDate = Fresh.DateOfDay(1);
		const double Morning = Fresh.SiderealDeg() / 15., Almanac = S47SkySphere::LstOf(FirstDate.GetYear(), FirstDate.GetMonth(), FirstDate.GetDay(), Fresh.Clock()) / 15.;
		Fresh.Stop();
		Check(Bare.bJob && Bare.CardMhz > 1419. && Bare.CardMhz < 1421. && !Bare.Source.IsEmpty() && Bare.Clock == S47RxLook::ClockLine(S.TerminalClock()) && Bare.Term.StartsWith(TEXT("V4.2")) && !Bare.bPointing && !Bare.bRecording && Bare.Ticks.IsEmpty() && Bare.Scope.Strength == 0.,
			TEXT("the receiver's frame reads the job's card, the terminal's clock and name; with no station round it there is no pointing, no source on the scopes and nothing recorded"));
		Check(bSky && FMath::Abs(Morning - Almanac) < 1e-6 && Morning > 21. && Morning < 23., *FString::Printf(TEXT("the station's sidereal time follows the world's clock and date (the first morning: %.2f h)"), Morning));
		// the frame on the glass: with its own row of keys the screen has no second one, and what the frame's rows leave is the
		// body every tab has to fit (the sky chart fills it; TUNE, RECORD and DATA are lower)
		const float Glass = SS47ScreenView::ContentHigh(true), Body = SkyT::RxBodyRoom(Glass);
		Check(Glass > SS47ScreenView::ContentHigh(false) + 20.f && Body >= 560.f && Body < Glass - 200.f, *FString::Printf(TEXT("the receiver's frame leaves %.0f of the glass's %.0f units for the page"), Body, Glass));
		// the banner never says more than the receiver's own line: with the job back at the start it asks for the pointing
		Check(Bare.State.Id == S47RxLook::EState::Point || Bare.State.Id == S47RxLook::EState::NotUp || Bare.State.Id == S47RxLook::EState::NoPower, TEXT("a job that is not pointed: the banner asks for the array, or says why not"));
		{
			// RX-LOOK gjennomgang 14 Nov: the banner and the receiver's own line agree over every stage of the job, with the power on
			// and off and the reference scan running or not (S47RxLook::Agrees); the job and the session as they were after
			const EJobStage StageWas = S.Work[0].Stage;
			const bool bFaultWas = S.bPowerFault, bCrossWas = S.bCrossRunning;
			int32 Pairs = 0;
			FString Disagree;
			for (int32 Stage = 0; Stage <= int32(EJobStage::Filed); ++Stage) for (const bool bFault : { false, true }) for (const bool bCross : { false, true })
			{
				S.Work[0].Stage = EJobStage(Stage); S.bPowerFault = bFault; S.bCrossRunning = bCross;
				const S47RxLook::FState Shown = S.RxLive().State;
				const FString Line = S.ReceiverNextAction();
				++Pairs;
				if (Disagree.IsEmpty() && !S47RxLook::Agrees(Shown.Id, Line)) Disagree = FString::Printf(TEXT("stage %d%s%s: %s / %s"), Stage, bFault ? TEXT(", no power") : TEXT(""), bCross ? TEXT(", scan") : TEXT(""), *Shown.Text, *Line);
			}
			S.Work[0].Stage = StageWas; S.bPowerFault = bFaultWas; S.bCrossRunning = bCrossWas;
			Check(Disagree.IsEmpty(), *FString::Printf(TEXT("the banner and the receiver's own line agree at every stage of a job, with the power on and off and the scan running or not (%d pairs)%s"), Pairs, Disagree.IsEmpty() ? TEXT("") : *(TEXT(": NOT ") + Disagree)));
		}
	}
	Before.Stop(); Again.Stop(); S.Stop();
	return bOk;
}
