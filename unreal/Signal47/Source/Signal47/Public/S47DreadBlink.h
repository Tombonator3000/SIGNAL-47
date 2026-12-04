#pragma once
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Templates/SharedPointer.h"

class US47Main;
class SS47AwayOverlay;

// BLACK-MOMENT-20261204 (night shift 4-5 Dec, N-05; horror critique 2, «what is missing altogether», item 1: the player's own body
// lies). s47.dread.Blink (1; 0 = never, exactly as before).
//
// From week 3 (night 15), after 22:00, at most twice a game, and only at a real near moment: the last step of the felt ladder out on
// the land (FS47Attention's place ladder or FS47FarmSite's visit, step 3), or a shape in the control room's north glass of something
// really standing behind the player (FS47WindowWarn). Half a second after it (the glass: a second, the shape seen first), the picture goes fully black for BlackSecs (0.3 s; the
// night's sounds go still with it, S47Felt::Hush, so it never reads as a dropped frame or a sound fault), and when it comes back:
//   * the clock has moved on one to three minutes (Minutes; FS47FreeformSession::SpendTime: only the clock),
//   * the OPS clock stands at the minute before the black until logged on, and the gap is kept as a near gap (FS47Aftermath::KeepBlink)
//     so it is measured as the others are: set beside the watch, it is written in the notebook in its own line (Line),
//   * the hand lamp is not as it was: lit, it comes back dark; dark, it comes back lit.
// While a hunt is on (a farm visit's, the radio's presence hunting, the door loop's chase, a taking) the lamp only ever comes back lit,
// never dark. No text, no thought, no pay. Never while driving, behind a menu or pause, with the field camera raised, in a taking or the tutorial,
// with the OPS clock already standing, on the night of or after a taking, on the authored nights, a big night or the finale (the dread
// ledger's Barred). Drawn through the dread ledger as the beat "Blink" (S47Dread30: its own row, from night 15, once a week, twice a
// game); with s47.dread.Ledger 0 its own gates alone. The camera is never moved (no jerk for the head-motion setting); with
// Settings > calm flashes the black comes and goes over CalmRamp instead of a hard cut. The count is saved with the aftermath
// ("blinks": an older save has none) so a Continue never gives a third.
//
// F10 "Dread sound (T)" > "Dread: the black moment now": forced (any night or hour, the count and the ledger aside), once the menu is shut.
// Log: "S47: dread blink night 17 lost 2 min (window)".
class SIGNAL47_API FS47DreadBlink : public TSharedFromThis<FS47DreadBlink>
{
public:
	enum class EWhy : uint8 { Ladder, Window, Forced };

	explicit FS47DreadBlink(US47Main* Main) : M(Main) {}
	~FS47DreadBlink();
	void Step(double Dt);
	void Stop();

	// A near moment (the hooks call this): the black follows in a moment if every gate holds.
	static void Near(US47Main* M, EWhy Why);
	static FS47DreadBlink* Of(US47Main* M);

	static bool On(); // s47.dread.Blink
	static constexpr int32 FirstNight = 15, Most = 2;
	static constexpr double FromHour = 22., BlackSecs = .3, Delay = .5, WindowDelay = 1., Expire = 8., ForcedExpire = 60., CalmRamp = .08;
	static const TCHAR* const Place; // the near gap's place words (FS47Aftermath::FGap::Place) that mark a black moment
	static constexpr double HushSecs = .9;
	static const TCHAR* const HushId; // its own hush (S47Felt::HushAt), never the ladder's

	// ---- pure (tested) ----
	// Its own gates: the switch, night 15 to 27 (never the finale's 28-30, FinaleFrom), not a big night (whatever s47.dread.BigNights
	// says), from 22:00, and the jump of Mins minutes ending by LastHour (05:54: never past 06:00), under the game's two, the OPS clock
	// not standing.
	static bool Due(bool bOn, int32 Night, double NightHour, int32 Had, bool bClockStuck, bool bBigNight, double Mins);
	static constexpr double LastHour = 29.9, MostMinutes = 3.;
	// The clocks never show the digits 47 (Safe: the OPS clock's minute, starts as Now; Mins: the jump): a 47 at the OPS clock is shown a
	// minute early (the jump then at most two minutes, so the gap stays one to three); a 47 at the waking moves the jump a minute (up if
	// it stays within three, else down). The jump stays one to three minutes.
	static void Avoid47(double Now, double& Safe, double& Mins);
	static bool Shows47(double Clock);
	// Not now: driving, a menu or pause, the field camera raised, a taking under way, the tutorial.
	static bool Busy(bool bDriving, bool bModal, bool bPaused, bool bCameraRaised, bool bTaken, bool bTutorial);
	// One to three minutes, the same for a seed, a night and a which (0 or 1).
	static double Minutes(int32 Seed, int32 Night, int32 Which);
	// The black's opacity At seconds into it (0 outside 0..BlackSecs; calm: up and down over CalmRamp at each end).
	static double BlackAt(double At, bool bCalm);
	// The notebook's line once measured against the OPS clock.
	static FString Line(double Wake, double Shown, int32 Minutes);
	static const TCHAR* WhyName(EWhy Why);
	static bool SelfTest(TArray<FString>& Lines);

private:
	US47Main* M = nullptr;
	bool bPending = false;
	EWhy PendingWhy = EWhy::Ladder;
	double PendingAt = 0, PendingUntil = 0; // wall clock (FPlatformTime::Seconds)
	TSharedPtr<SS47AwayOverlay> Overlay;
	FTSTicker::FDelegateHandle Ticker;
	double BlackFrom = 0;
	bool bCalm = false;
	void Ask(EWhy Why);
	void Fire();
	void EndBlack(bool bRemoveTicker);
	bool BusyNow() const;
	bool HuntOn() const;
	bool BigNight(int32 Night) const;
};
