#pragma once
#include "CoreMinimal.h"
#include "S47EveningPack.h"
#include "S47Json.h"
class US47Main;
class FS47EveningVisual;
class FS47Takeaway;
class FS47MediaSource;
class FS47GainNode;
class FS47RecordedDialogue;

// Runtime host for the authored pack. Later chapter work supplies real world result gates.
// STORY-OUT-20261123 (slice 5): what is left of this host, and what a Freeform game still touches of it. AS47HUD makes it for every
// session; US47Flow::StartGame stops it (Stop) before a Freeform game and begins it (Begin) only for a Story game, as do the
// motel set's -S47MotelTv=programme-opening sample. So in Freeform Enabled(), Opening(), Commute() and
// MealBusy() are false, Use() and
// PhysicalSpeech() return false at once, Parked() returns, and US47Flow::GameState writes no "evening".
// Freeform's own owners now: Dale's eleven office papers (FS47FreeformSession::OfficePapers, S47OfficePapers.h; FS47Office read
// Pack.FindDocument), the SARO room's things (FS47FreeformSession::SaroRoom, slice 4). FS47Fatigue::AtDiner and FS47Townsfolk::Use,
// Freeform's own, no longer ask Commute() (always false there). StartGame's ValidateServiceRestore and ValidateInvestigationRestore
// run for a Story game only (slice 5; both returned at once in Freeform; STORY-OUT 29 took ValidateServiceRestore).
// What stays, and why:
//  - the constructor's work in every session (the two packs, the wagon's visual, the takeaway, the voices, and the World->OnParked
//    wrapper, which passes every park on outside the opening): a Story game (the self check's prologue) still needs them;
//  - Stop() in StartGame, LeavePlay, ToTitle and the first title: it takes down a Story evening that a Freeform game may follow in the
//    same run, and puts the feeder power, the handset, World->bCommuteVehicle and the parked wagon back;
//  - shared code holding the Story opening and commute, false in Freeform: US47Main (Opening: radio, score, Sideband, night and SARO
//    night steps; Commute: the cab radio, TurnRadio, RadioPower and CabRadioOn; MealBusy in the Story branch of OneAtATime), AS47HUD
//    (the watch, the use fallback after Freeform's own, MealBusy for the walker, the self check's session line), US47Night::OneAtATime,
//    US47Flow (PauseStatus' clock, WriteSave's card clock, the "evening" checkpoint, GameSaveBlock), US47TownLayer (the motel broadcast
//    held through the opening), SS47Widgets (the card's LATE AFTERNOON), (the waitress's speech and her place in the supper scene: S47Waitress, gone with the MetaHuman, METAHUMAN-OUT-20261124);
//  - callers that only a Story game reaches (by the session, the evening timeline or Enabled()): AS47Story (title, tasks, objective
//    toast, logbook), FS47Takeaway (held here), US47World (the Story truck
//    choice, RestoreTransport's wagon pose), FS47SkyVisitors (the Story stage, the early pass), FS47Office (SyncFacts, the Story
//    office's papers), US47Flow (Begin);
//  - (STORY-OUT 28: the night sequence, route 2, with the Caliche feeder outage, the county call and SignalOutage, is gone; a
//    Story game takes the service route; AS47Story::FeederOutage and FeederFaultVisible went with it, ApplyFeederPower is Freeform's.)
//  - (STORY-OUT 29: the -S47Evening, -S47Evening= and -S47EveningRoute= test start with BootstrapTest, the investigation-only mode
//    (BeginInvestigation) and the T01 service route (ServicePending, ServiceObjective, ServiceTasks, ValidateServiceRestore, the
//    shift-folder filing in Use) are gone; a Story game takes the old route, the survey without the Caliche Junction inspection card.)
//  - FS47Substation's T01/T02: Commit only while Enabled(); SyncFacts and SyncFollowupFacts set ctx_* flags on this Pack in any session
//    (nothing reads them in Freeform, and Begin's Reset or Load clears them); the T02 follow-up is never available since the chapters.
// They go with this host when the Story game goes.
class FS47Evening
{
public:
 explicit FS47Evening(US47Main* InM);
 ~FS47Evening();
 void Begin(const S47J::FObj& Saved = nullptr, bool bPastOpening = false);
 void Stop();
 void Step(double Dt);
 bool Opening() const { return bEnabled && !Pack.Flag(TEXT("handover_done")); }
 bool Commute() const { return Opening() && !Pack.Flag(TEXT("intro_arrived")); }
 bool Enabled() const { return bEnabled; }
 bool RadioOn() const { return bRadioOn; } // TRUCK-SWITCHES-20261118: the commute's radio, for the cab's prompt
 bool MealBusy() const;
 // Flow calls after the new case's local controller and routine have both restored.
 void ValidateInvestigationRestore();
 bool CommitWorldScene(const FString& Id);
 FVector PersonalCarPosition() const;
 double PersonalCarHeading() const;
 // STORY-DRIVE-OWN-CAR-20261113: the one wagon's presentation, also driven by a Story night's drive (FS47StoryDrive) while this host is off.
 FS47EveningVisual* VisualHost() const { return Visual.Get(); }
 bool Use(const FString& Id);
 bool Trigger(const FString& Scene);
 void Parked(const FString& Place);
 void ShowDialogue();
 S47J::FObj Save() const;
 FS47EveningPack Pack;
 // The diner waitress speaking now: take id and seconds into it on the audio clock.
 bool PhysicalSpeech(FString& Clip, double& Seconds) const;
 static bool SelfTest(TArray<FString>& Lines);
private:
 US47Main* M = nullptr;
 FS47EveningPack RadioPack;
 TUniquePtr<FS47EveningVisual> Visual;
 TUniquePtr<FS47Takeaway> Takeaway;
 TSharedPtr<FS47RecordedDialogue> Voice;
 TSharedPtr<FS47RecordedDialogue> RadioVoice;
 TSharedPtr<FS47MediaSource> Music;
 TSharedPtr<FS47GainNode> MusicGain;
 bool bResumeRequested = false, bBindings = false;
 bool bEnabled = false, bRing = false, bDialogueOpen = false, bRadioOn = true, bWorkStarted = false;
 bool bRadioRecorded = false;
 bool bRadioCaptionShown = false;
 TSharedPtr<bool> RadioCaptionAlive;
 double VoiceStartedAt = 0, RadioStartedAt = 0;
 double RadioHold = 0, RadioRest = 0, MusicPosition = 0, RingAt = 0;
 FString SpokenLine, RadioSpokenLine;
 void Context();
 void Refile();
 void Changed();
 void AfterDialogue();
 void Answer();
 void StopRing();
 void RadioStep(double Dt);
 void Resume();
};
