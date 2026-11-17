#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
class US47Main;

// PLAYLOG-20261115 (Tom, 15 November: «logge funksjon i spillet som logger alt jeg gjør så lettere å se etter feil og prøving»):
// a play-test log. Every line goes to Saved/Logs/S47Play-<YYYY-MM-DD_HHMM>.log (opened at the first line of the run, appended line
// by line, flushed on close (D76-RECEIVER: no fdatasync per line on the game thread); nothing in the save) and to the ordinary log as "S47 PLAY: ...". Freeform only (a Story night logs nothing
// for now), on in every build, -S47NoPlayLog turns it off.
//   <real time> | dag N HH:MM | <area> (x z) | <KIND> | <text>
// The same line again within 1 s is not written; a toast, a thought, a closer look or an error at most once per text in 10 s.
// The few hooks are one line each (the HUD's key dispatch and Use, the toasts and thoughts in US47UI, the closer look, a save
// loaded); the rest is read here each frame (Step): the panel open, the money, the area, the truck, a rest or lost time, the
// player's death, and the log's own lines for what the Director starts, the time away, saves, purchases and errors.
// F8 (the "mark" action, S47Keys): MARK #n with the whole state and the last five lines, a screenshot to
// Saved/Screenshots/S47Mark-<n>-<time>.png and a short toast "Marked (#n)".
namespace S47PlayLog
{
 // One line, if the play log is on and this is a Freeform night. Kind: a short word in capitals ("USE", "KEY", "CASH" ...).
 void Note(US47Main* M,const TCHAR* Kind,const FString& What);
 // The HUD's key dispatch, after the action's handler took the press (Action none: a fixed key, OnKey).
 void Key(US47Main* M,FName Action,const FKey& Pressed);
 // AS47HUD::Use: what the player used (its id and label, before it is used).
 void Use(US47Main* M,const FString& Id);
 // Every frame (US47Main::Step): the watched state, the log's own lines, the mark key.
 void Step(US47Main* M,double Dt);
 // F8: MARK #n and a screenshot. False outside Freeform.
 bool Mark(US47Main* M);

 // ---------- pure, for the self-test ----------
 FString Line(const FString& Real,int32 Day,double Clock,const FString& Area,double X,double Z,const TCHAR* Kind,const FString& What);
 FString FileName(const FDateTime& At);   // "S47Play-2026-11-15_2314.log"
 bool Allowed(bool bFreeform,bool bActive,bool bStoryNight,bool bTitle,bool bOff);
 // D76-RECEIVER (Tom, d76: the receiver PC stopped now and then while searching): a frame longer than this is a line of its own,
 // HITCH, at most one a second and not while the menu pauses: its length, the panel, garbage collections in it, play-log lines
 // written in it and the last ordinary log lines of it (a save, a sound or a texture loaded ...).
 constexpr double HitchSeconds=.05;
 FString HitchText(double Ms,const FString& Panel,int32 Collections,int32 PlayLines,const TArray<FString>& Logged);
 // the repeats kept out: the same kind and text within 1 s, and a toast, thought, look or error once per text in 10 s
 struct FGate
 {
  TMap<FString,double> Seen;
  bool Pass(const TCHAR* Kind,const FString& What,double NowReal);
 };
 bool SelfTest(TArray<FString>& Lines);
}
