#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "S47Script.h"
class US47Main;
class SBox;
class SScrollBox;
class FS47ScriptPlayer;

// DIRECTOR-TOOL-20261109: the director's panel, behind F10 > Director scripts > Script editor, in a developer's run only
// (FS47ScriptPlayer::DevAllowed). The scripts on the left; on the right the one being edited: its name, on or off, how often, the
// trigger (days, nights, hours, a place from the list or a point where you stand or look, conditions) and the actions on their
// timeline, added from a row of buttons. SAVE writes it (after the lint), PREVIEW plays it now, STOP ends it. What is being edited
// stays when the panel is closed, so one can walk to the next point and open it again. HUD D's colours (S47HudGauges::Palette).
// DIRECTOR-MODE-01, step 4 (Tom 11 November: "tidslinje med alle steg"): over the rows, every step of the draft on one timeline as
// the game plays it (S47Script::Timeline): a row for each kind, the waits holding what comes after them, the steps the game will
// refuse marked; a click picks a step (its row is shown, a shot is selected for the camera), a drag moves it in time.
// DIRECTOR-MODE-01, step 5 ("spill av fra valgt punkt, pause og tilbake"): on the timeline a playhead to play the draft from, and while a
// preview of it is under way where it stands, with PAUSE / PLAY ON, BACK 5 S and BACK TO its start (FS47ScriptPlayer::PreviewFrom).
namespace S47ScriptEditor
{
 void Open(US47Main* M);
 // DIRECTOR-MODE-01: what is being edited, kept while the panel is closed (one game at a time on this machine); the director's camera
 // places into it (S47DirectorCam.h). HaveDraft: there is one; Dirty: changed since it was opened or saved.
 FS47Script& Draft();
 bool& HaveDraft();
 bool& Dirty();
 // DIRECTOR-MODE-01, slice 4: the selected shot, shared by the editor's rows and the director's camera: an index into Draft().Actions,
 // checked on every ask (INDEX_NONE without a draft, or when it is not a shot action there). SelectShot keeps it only if it is one.
 int32 SelectedShot();
 void SelectShot(int32 I);
 // DIRECTOR-MODE-01, step 4: the step picked on the timeline, any kind: an index into Draft().Actions, checked on every ask
 // (INDEX_NONE without a draft or past its end). Picking a shot also selects it (SelectShot).
 int32 SelectedStep();
 void SelectStep(int32 I);
 // The timeline over the actions: on unless s47.director.Timeline is 0 (the editor as it was before step 4).
 bool TimelineOn();
 // DIRECTOR-MODE-01, step 5 (Tom 11 November: "spill av fra valgt punkt, pause og tilbake"): the playhead, seconds of the draft's run
 // as played (S47Script::Timeline's), where PLAY FROM plays it from: a click on the timeline off the steps puts it there, a picked
 // step at its start. Kept with the draft while the panel is closed; 0 for a draft opened or made. Only with s47.director.Transport on
 // (FS47ScriptPlayer::TransportOn).
 double& Playhead();
}

class SS47ScriptEditor : public SCompoundWidget
{
public:
 SLATE_BEGIN_ARGS(SS47ScriptEditor) : _Main(nullptr) {}
  SLATE_ARGUMENT(US47Main*, Main)
 SLATE_END_ARGS()
 void Construct(const FArguments& InArgs);
 virtual bool SupportsKeyboardFocus() const override { return true; }
 virtual FReply OnKeyDown(const FGeometry& G, const FKeyEvent& E) override;
private:
 US47Main* M = nullptr;
 TSharedPtr<SBox> ListSlot, BodySlot;
 FString Status;
 bool bStatusBad = false;
 // DIRECTOR-MODE-01, step 4: the timeline over the rows (BuildTimeline), the draft's timeline as the rows were last built (Timed), the
 // rows' scroll, and the picked step's row, scrolled to once after a pick on the timeline.
 TSharedPtr<SBox> TimelineSlot;
 TSharedPtr<SScrollBox> BodyScroll;
 TSharedPtr<SWidget> StepRow;
 bool bScrollToStep = false;
 FS47ScriptTimeline Timed;
 TSharedRef<SWidget> BuildTimeline();
 void PickStep(int32 I);
 // DIRECTOR-MODE-01, step 5: the playhead put (to a tenth, within the timeline), the draft played from a moment (the panel goes; a
 // preview of it under way is played again from there), and the playhead's row with a preview's own buttons under the timeline.
 void SetHead(double At);
 void PlayFrom(double At);
 TSharedRef<SWidget> BuildTransport();
 void MoveStep(int32 I, double Start);
 void NudgeStep(double By);
 void SortByTime();
 FS47ScriptPlayer* Player() const;
 void Rebuild();
 TSharedRef<SWidget> BuildList();
 TSharedRef<SWidget> BuildBody();
 TSharedRef<SWidget> BuildTrigger();
 TSharedRef<SWidget> BuildCond(int32 I);
 TSharedRef<SWidget> BuildAction(int32 I);
 TSharedRef<SWidget> BuildAdd();
 TSharedRef<SWidget> BuildBar();
 // The pieces, in HUD D's colours.
 TSharedRef<SWidget> Btn(const FString& Text, TFunction<void()> Fn, bool bStrong = false);
 TSharedRef<SWidget> Words(const FString& Text, float Size = 20, int32 Tone = 0); // 0 body, 1 accent, 2 dim, 3 warning
 TSharedRef<SWidget> Field(const FString& Hint, const FString& Value, TFunction<void(const FString&)> Set, float Width = 160);
 TSharedRef<SWidget> Num(const FString& Hint, double Value, TFunction<void(double)> Set, float Width = 70);
 TSharedRef<SWidget> Cycle(const FString& Prefix, const TArray<FString>& Options, const FString& Value, TFunction<void(const FString&)> Set);
 // A point's buttons: where I stand, where I look, and what it is now.
 TSharedRef<SWidget> PointRow(const FString& Label, TFunction<FS47ScriptPoint*()> Get);
 void Select(const FString& Id);
 void NewScript();
 void SaveIt();
 // From: seconds into the draft's timeline (PREVIEW FROM HERE on a shot); 0 from the top, as before.
 void PreviewIt(double From = 0);
 void StopIt();
 void CloseIt();
 void Say(const FString& Text, bool bBad = false);
 void Changed(); // the draft has changed in shape: build again
};
