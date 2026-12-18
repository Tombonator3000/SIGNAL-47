#pragma once

#include "CoreMinimal.h"
#include "S47WebAudio.h"

class US47Main;
class FS47MediaSource;
class FS47CosmicAmbient;
class FS47ScoreStems;

// core/score.ts: the pieces, and what each place plays. Empty cue means TypeScript's null.
struct FS47ScoreTrack
{
	FString File, Title, By;
	double Gain = 0;
	// MUSIC-20261113: a piece whose file is never in Git (a free download, Tom's own, a mix of the bought loops, all staged
	// by Tools/music/build_music.py). It is picked only when its file is there; without it the pool plays the rest.
	bool bOptional = false;
};
namespace S47Score
{
	extern SIGNAL47_API const TMap<FString, FS47ScoreTrack> TRACKS;
	extern SIGNAL47_API const TMap<FString, TArray<FString>> CUES;
	inline constexpr bool bScoreOn = true; // Unreal has files beside the game, unlike the web single-file build.
	// MUSIC-20261113 (Tom, 13 Nov: "ta med Intro Drive"): Tom's own "Signal 47 - Track 1 - Intro Drive", never in Git, there only
	// when Tools/music/build_music.py has staged it (as the menu's lic:signal47_menu is). IntroDriveId is its key in TRACKS (the
	// drive's pool); IntroDriveFile opens the same recording with FS47MediaSource::Open, IntroDriveRadioFile a mono copy narrowed
	// to AM like the radio's records. A caller with a fallback: MediaOr(IntroDriveFile, TEXT("radio/bama_country.mp3")).
	inline const TCHAR* const IntroDriveId = TEXT("signal47_intro_drive");
	inline const TCHAR* const IntroDriveFile = TEXT("music/signal47_intro_drive.mp3");
	inline const TCHAR* const IntroDriveRadioFile = TEXT("radio/signal47_intro_drive.mp3");
	// TOMTEST-20261125 (Tom, 0.9.208: "the song playing now must ONLY be played on the radio"): s47.score.IntroDriveRadioOnly 1, Intro
	// Drive is never picked for the score (it stays in TRACKS and the drive's pool for 0) and is one of the far station's records.
	SIGNAL47_API bool IntroDriveRadioOnly();
	// MUSIC-SNEAK (Tom 15 November): the pool for keeping low where something may be, and its two pieces (both optional)
	inline const TCHAR* const SneakCue = TEXT("sneak");
	inline const TCHAR* const SneakStill = TEXT("stilleBakLaven");  // holding one's breath
	inline const TCHAR* const SneakNear = TEXT("noeVedVindmolla");  // something is near: picked while something is heard
	inline const TCHAR* const SneakBreath = TEXT("ambPustIMorket"); // AMBIENT2-20261116: breathing in the dark, in turn with SneakStill
	// INVASION-MUSIC-20261116 (Tom 16 Nov: «lage skremmende ambient-musikk til INVASION»): INVASION's own pool, apart from CUES (no
	// place of the night asks for it; only FS47InvasionStage plays it, through Own). Its cues, each with its own piece first (optional,
	// staged by Tools/music/build_music.py invasion, D sharp minor) and pieces in Git after it. A cue's TRACKS piece plays as
	// InvasionCuePrefix + cue (CueOf).
	extern SIGNAL47_API const TMap<FString, TArray<FString>> INVASION;
	inline const TCHAR* const InvasionCuePrefix = TEXT("invasion_");
	inline const TCHAR* const InvBetween = TEXT("between");    // the still bed between the waves
	inline const TCHAR* const InvWavesLow = TEXT("waves_low");  // waves 1-3
	inline const TCHAR* const InvWavesHigh = TEXT("waves_high"); // wave 4 and on
	inline const TCHAR* const InvBoss = TEXT("boss");           // the boss wave
	inline const TCHAR* const InvTaken = TEXT("taken");         // after going down
	inline const TCHAR* const InvMenu = TEXT("menu");           // INVASION's menu and records (none plays it yet)

	// WebName as FS47MediaSource::Open takes it (music/<file>.mp3, radio/<file>.mp3): its staged recording is on this machine.
	SIGNAL47_API bool MediaPresent(const FString& WebName);
	SIGNAL47_API FString MediaOr(const FString& WebName, const FString& Fallback);
}

// core/score.ts: a quiet bed chosen by place, out of the way of voices, scenes and the radio.
class SIGNAL47_API FS47Score
{
public:
	FS47Score(US47Main* InM, const TSharedRef<FS47AudioContext>& InCtx, const TSharedPtr<FS47AudioNode>& InDest);
	~FS47Score();

	FString Playing, Track;
	void Update(double Dt, const FString& Want, bool bHeld);
	FString Pick(const FString& Cue) const;
	// MUSIC-20261113: the piece can be played: it is in the table, and an optional one's file is there.
	bool Present(const FString& InTrack) const;
	void Start(const FString& Cue, const FString& InTrack = FString());
	void Fade(double Secs, double Quiet);
	void Stop();
	void Pause(bool bOn);
	// Unreal adaptive score. Requests describe perceived play, never hidden enemy state.
	// Consumed by Update: callers repeat a request while its cause remains observable.
	void RequestMood(const FString& Cue, double Severity = 0);
	struct FTrackTiming { double Bpm = 0; int32 BeatsPerBar = 4, PhraseBars = 4; };
	bool SetTrackTiming(const FString& InTrack, double Bpm, int32 BeatsPerBar = 4, int32 PhraseBars = 4);
	bool HasAudio() const { return El.IsValid() || Outgoing.IsValid() || Cosmic.IsValid(); }
	int32 ActiveDecks() const { return int32(El.IsValid()) + int32(Outgoing.IsValid()); }
	FString PendingCue() const { return Pending; }

	// main.ts musicWant/musicHeld: the state already ported is read through the deps. The night's
	// other modules supply these exact properties when ported, rather than duplicating their state.
	FString MusicWant() const;
	bool MusicHeld() const;
	// Below 1 while the score stays audible under something the player is listening to.
	double MusicDuck() const;
	// INVASION-20261116: how loud the score stands while INVASION runs (FS47InvasionStage: still before a wave, building in it); 1 otherwise.
	static double InvasionDuck;
	void SetDuck(double Level);
	// D76-RECEIVER (Tom, d76): at the receiver PC the music is lowered a good deal, not cut: -12 dB, score and texture alike,
	// faint under the search sound and the signal, which stay well over it.
	static constexpr double ReceiverDuckDb = -12.;
	static double ReceiverDuck() { return FMath::Pow(10., ReceiverDuckDb / 20.); }
	// D45-20261110 (Tom, d45: the town's saxophone went on under the horror bed at the feed store). How far the score stands back, 0 to
	// 1, for the bought ground (Dread, FS47FieldRadio::DreadNow) and, in Freeform, for something the set hears coming (Heard). A
	// place's own piece (town, dawn, the motel, the drive) goes all but under, to about a twentieth; the adaptive cues keep a third.
	static double DreadDuck(bool bPlacePiece, double Dread, double Heard = 0);
	static bool PlaceCue(const FString& Cue);
	// The piece playing now, or the one still fading out under it, is a place's own.
	bool PlacePieceSounding() const;
	// D45-20261110: in Freeform the take's flood and lift hold the score; only the ground and the light are heard then.
	// Stage is FS47Taken::EStage as a number.
	static bool TakenHolds(bool bFree, int32 Stage);
	// MUSIC-SNEAK: where keeping low (AS47Walker::Sneak() 0.5 or more) asks for the sneak pool. Hour 0 to 24; bHeard: the set
	// hears something coming (the eerie mood). Seconds low before it comes in, and up before it goes, with the cue's own wait.
	static bool SneakPlace(bool bDriving, const FString& Area, const FString& Space, bool bAtMotel, double Hour, bool bHeard);
	static constexpr double SneakIn = 3.0, SneakOut = 6.0;
	TFunction<double()> LowNow; // the self-test's stand-in for the player's lowness; unset: M->Player->Sneak()
	// LOOP-R4C (the horror critic, 16 November: the pieces came at random and the big things came cold). The quiet after a piece:
	// 4 to 15 s, or 60 to 120 s when what comes tonight (the danger's slot, the big night) is under HushBeforeMinutes away; that long
	// quiet ends the moment something shows (an event on the ground, the danger asked of the score, something heard coming).
	static constexpr double HushBeforeMinutes = 20.;
	static double QuietAfterPiece(double MinutesToComing, double Roll);
	// LOOP-R10A (6, the critic: the quiet came only when a piece happened to end): once a night's coming drops under
	// HushBeforeMinutes, a piece still playing is faded out (2 s) into that long quiet, once for each coming. Armed: not yet for
	// this one; it is armed again when nothing is under the window. Pure.
	static bool HushNow(double MinutesToComing, bool& bArmed);
	// Which of a pool's pieces may play now: «Mellom bølgene» only at dawn after a take or the big night (and INVASION's own, the menu),
	// «Vuggevise» seldom, and only at the motel or after three in the night.
	static void FitPool(TArray<FString>& List, const FString& Cue, bool bAfterNight, double Hour, bool bAtMotel, double Roll);
	static constexpr double LullabyKeep = .5; // of the picks the lullaby could be in, the share it stays in (on top of SpareRare)
	// Stand-ins for the self-test; unset: the game (FS47Happenings::MinutesToComing and its event, the night just over, the hour, the motel)
	TFunction<double()> ComingNow, HourNow;
	TFunction<bool()> ShownNow, AfterNightNow, AtMotelNow;
	bool LongHush() const { return bLongHush; }
	double RestLeft() const { return Rest; }
	void TestPieceEnded() { PieceEnded(); }
	void TestPlaying(const FString& Cue) { Playing = Cue; }
	struct FHeldHooks
	{
		TFunction<bool()> RoadsideSilent, MotelTvHeard, AbductionBusy, RecWalkBusy;
		TFunction<double()> FaceQuiet, NinthQuiet;
		TFunction<bool()> RoofStepsBusy, ReelTapeBusy, SaroDarkBusy, OfficePhoneBusy;
		TFunction<bool()> ArchiveBusy, ArrayBackBusy, TruckBRacing, MorningBusy;
	} Held;
	// SIDEBAND-20261113: every deck passes Mix on its way to the bus. What is put in here (In ... Out: the colour bus, S47Sideband.h)
	// sits between the decks and the bus, so a duck on the bus takes it too; the texture under the score does not pass it.
	void Insert(const TSharedPtr<FS47AudioNode>& In, const TSharedPtr<FS47AudioNode>& Out);
	bool Inserted() const { return InsertIn.IsValid(); }
	// The file of the piece that plays (empty: none), for what is set per piece.
	FString PlayingFile() const;
	// MUSIC-20261113: the piece heard now as the credits name it, "Floating Cities (Kevin MacLeod)"; empty: none
	FString NowPlaying() const;
	// SIDEBAND-20261113, channels: whether an own mix may play as its stems (S47ScoreStems.h), and the tension that lets them in
	// and out (0 to 1). Off: the mix file, as before. A piece that is playing keeps the form it started in.
	void SetStems(bool bOn, double InTension);
	// SIDEBAND-20261113 (d69: a render of the scene had no music for its first 8 s and lost it at 58 s): a developer render owns the
	// score. Own(piece): that piece (a TRACKS key, "coldDish", or its file's name, "s47_cold_dish") starts now, in a twentieth of a
	// second, through the stems when they may play, and keeps playing: what the night wants, a listening hold, a fade, a pause or a
	// stop asked by anything else is held off (and logged) until Own(empty) lets go. False: no such piece, or it cannot play.
	// INVASION-MUSIC-20261116: FadeSeconds, the crossfade into it (a cut by default, as a render wants; INVASION fades out of a wave).
	bool Own(const FString& Piece, double FadeSeconds = .05);
	// INVASION-MUSIC-20261116: the first piece of an INVASION cue (S47Score::INVASION) that can play here; empty: none (unknown cue).
	FString PickInvasion(const FString& Cue) const;
	bool Owned() const { return !OwnTrack.IsEmpty(); }
	// The TRACKS key for a key or a file's name; empty: none. The first pool (cue) that has it.
	static FString TrackOf(const FString& Piece);
	static FString CueOf(const FString& InTrack);
	static bool SelfTest(TArray<FString>& Lines);
	static bool RenderTour(const FString& Path, TArray<FString>& Lines);

private:
	US47Main* M = nullptr;
	TSharedRef<FS47AudioContext> Ctx;
	TSharedPtr<FS47AudioNode> Dest;
	TSharedPtr<FS47GainNode> Bus; // every deck passes this, so a duck leaves deck fades alone
	TSharedPtr<FS47GainNode> Mix; // the decks' sum, before the bus (SIDEBAND-20261113)
	TSharedPtr<FS47AudioNode> InsertIn, InsertOut;
	TSharedPtr<FS47ScoreStems> Stems, OutgoingStems; // the decks El and Outgoing lead, when the piece plays as stems
	bool bStemsOn = false;
	double Tension = 0;
	TSharedPtr<FS47CosmicAmbient> Cosmic;
	TSharedPtr<FS47MediaSource> El;
	TSharedPtr<FS47GainNode> Gain;
	TSharedPtr<FS47MediaSource> Outgoing;
	TSharedPtr<FS47GainNode> OutgoingGain;
	TMap<FString, FTrackTiming> Timings; // Empty until a track has verified timing metadata.
	FString RequestedMood, Candidate, Pending;
	FString OutgoingCue; // D45-20261110: the cue of the deck fading out, for PlacePieceSounding
	double RequestedSeverity = 0, CandidateSince = 0, PendingAt = 0;
	double ActionUntil = 0, RecoveryUntil = 0, OutgoingUntil = 0, RampUntil = 0, TargetGain = 0;
	double PauseAt = 0, PausedRampLeft = 0, PausedOutgoingLeft = 0, FadeQuiet = 4;
	bool bRecovering = false, bPaused = false, bHeldNow = false, bSneakNear = false;
	uint64 Generation = 0;
	double Rest = 0, T = 0;
	TMap<FString, double> Last;
	bool bFading = false;
	TSharedRef<bool> bAlive = MakeShared<bool>(true);
	TFunction<bool(const FS47ScoreTrack&)> HasFile; // the self-test's stand-in for the files on disk; unset: MediaPresent
	void Done(double Quiet);
	bool bLongHush = false;
	// LOOP-R10A: the active hush (HushNow): armed for the next coming, the quiet it holds once the fade is done, the next look at it
	bool bHushArmed = true; double HushQuiet = -1, HushLook = 0;
	void StepHush();
	double Coming() const;
	bool Shown() const;
	bool AfterNight() const;
	void PieceEnded();
	void StopNow();
	FString OwnTrack, OwnCue; bool bOwnStemsTried = false;
	void RetireOutgoing();
	void Begin(const FString& Cue, const FString& InTrack, double FadeSeconds);
	double TransitionAt(bool bUrgent) const;
};
