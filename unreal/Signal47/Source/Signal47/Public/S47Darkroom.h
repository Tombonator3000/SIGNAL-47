#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Obj.h"
class US47Main;
class UMaterialInstanceDynamic;

// D45-20261110 (D45-17, Tom: "fremkalle foto: må lukke døra, slå på bryter for rødt lys før man får fremkalle"). Freeform's photo lab
// as a darkroom. One SAFELIGHT changeover switch inside the lab, by the door: up, the white tubes go out and the red safelights and the
// DARKROOM IN USE lamp outside come on; down, white light again. Developing and the fixer need power, the door shut and the safelight
// on (the wet bench and the enlarger ask the same rule here). Light that reaches a print in the developer (the door opened, or the
// switch back to white) ruins that print: it goes back to exposed film, the negative kept, and a new print costs nothing. A power cut
// and a loaded save never ruin anything. Freeform only: Story keeps its own darkroom (US47Chapter1::Darkroom). Saved as
// darkroom.safelight, absent in old saves (white, as before).
class FS47Darkroom
{
public:
 explicit FS47Darkroom(US47Main* InM) : M(InM) {}
 ~FS47Darkroom();
 void Begin(const S47J::FObj& Saved = nullptr);
 S47J::FObj Save() const;
 void Step(double Dt);
 void Stop();
 bool SafelightOn() const { return bSafe; }
 // Empty when developing may go on; else the one plain line to show.
 FString Block() const;
 // A print in the developer (LabStage 1): light now would ruin it.
 bool PrintAtRisk() const;
 // The switch. Tests pass bSilent (no toast, no click), as SetDoorOpen(..., instant); the rule (fog) still holds.
 void SetSafelight(bool bOn, bool bSilent);
 bool Use();
 FString Label() const;
 FVector InteractionPoint() const;
 // This film's last print was ruined by light: the bench offers a new print from the negative.
 bool WasFogged(const FString& Id) const { return Fogged.Contains(Id); }
 void Reprinted(const FString& Id) { Fogged.Remove(Id); }
 static const TCHAR* const SwitchId;
 // ---------- the pure rules (tested) ----------
 static FString BlockFor(bool bPower, bool bDoorOpen, bool bSafeOn);
 static bool FogsOn(bool bWasDoor, bool bDoorNow, bool bWasSafe, bool bSafeNow, bool bAtRisk);
 static bool SelfTest(TArray<FString>& Lines);

 // ---------- DARKROOM-LIFE-20261124 (Tom 24 November: «mer må skje i mørkerommet») ----------
 // s47.darkroom.Life 1 (default): the darkroom is a room the night goes on outside of.
 //   time     each bench step takes the night's time (FS47FreeformSession::SpendTime): DevelopMinutes in the developer, FixMinutes in the
 //            fixer, CollectMinutes to wash and hang it; the clock moves while the player stands in the red light.
 //   ruin     a print light got at costs its chemicals again (ReprintChemicals, from the cash, as the enlarger's paper) and its time, not
 //            nothing; with no money the negative waits.
 //   on it    as a print is collected, now and then something on it that was not in the viewfinder (never tagged, never paid, never
 //            explained), beside the negative's small things and the extra frame after a taking (FS47Enlarger::Developed,
 //            FS47TakenGlimpse::Tank): someone standing by a landmark the frame was taken with, out on the land at an hour a meeting could
 //            have come (FigureMay); or a second print out of the fixer with it, of the darkroom itself from the corner (RoomMay).
 //   shut in  once on some nights, while a print is in the developer and the player is shut in (BeatFor): the safelight dips and comes
 //            back; the walkie opens on nobody (FS47FieldRadio::EmptyHiss); after midnight (the tiers' Glimpse at SARO) the lab door's
 //            handle is tried, twice, and steps go off across the gravel. Nothing comes in; opening the door ruins the print. And the
 //            safelight sags with the gear (FS47GearFlicker) when something real is near, as the flashlight does.
 // 0: every step at once and free, a ruined print free again, nothing on the print or at the door, as before. Saved under the
 // darkroom's "life" (the nights of the last beat, figure and room print; optional).
 static bool LifeOn();
 // DARKROOM-BENCH-20261122 (Tom 26 November: «ett trykk»): s47.photo.BenchOnePress 1 (default) the wet bench takes a print from exposed
 // film to the hanging line in one press: the developer, the stop, the fixer and the rinse in one short sequence (the pour, the tray, the
 // paper lifted out), the same night's time (OnePressMinutes), the same rules (door shut, safelight on, a ruined print's chemicals) and
 // the same print at the end. A print left in the developer or the fixer by an older save goes on from there. 0: the three steps.
 static bool OnePressOn();
 // The engine harnesses that walk the three steps one by one (the tank surviving a Continue) set 0 for their run, and say so.
 static void StepsForTest(const TCHAR* Who);
 // ... and the one press back, when StepsForTest set the steps (the darkroom test, chained after them; a harness's end).
 static void OnePressAfterTest(const TCHAR* Who);
 static double OnePressMinutes(int32 FromStage){double S=0;for(int32 St=FMath::Max(0,FromStage);St<3;++St)S+=StepMinutes(St);return S;}
 // The one press's tail for its toast: " Eight minutes at the bench: developer, stop, fixer, rinse." (empty when no time is spent)
 static FString OnePressLine(double Minutes);
 static constexpr double DevelopMinutes=4,FixMinutes=3,CollectMinutes=1;
 static constexpr int32 ReprintChemicals=2;
 static double StepMinutes(int32 StageWas){return StageWas==0?DevelopMinutes:StageWas==1?FixMinutes:StageWas==2?CollectMinutes:0.;}
 // The bench after a step from StageWas: the time spent, and the night's beat may come. The toast's tail ("Four minutes.") or empty.
 FString BenchStep(const FString& Id,int32 StageWas);
 // A new print from a negative light got at: the chemicals again. True: paid, or nothing owed (said when not).
 bool PayReprint(const FString& Id);
 bool ReprintOwed(const FString& Id) const { return LifeOn()&&WasFogged(Id); }
 // The print just collected: what came out on it, a line for the bench (OutExtra: a second print's id, shown with it), or empty.
 FString Surprise(const FString& Id,FString& OutExtra);
 // PHOTO-WALL-20261124 (S47DarkroomWall.h): the prints on the walls.
 class FS47DarkroomWall* Wall() const { return TheWall.Get(); }
 enum class EBeat : uint8 { None, Dip, Hiss, Handle };
 static EBeat BeatFor(int32 Seed,int32 Night,double HourOfDay,int32 LastNight);
 static bool FigureMay(int32 Seed,int32 Night,double ShotHour,bool bLandmark,bool bAway,int32 LastNight);
 static bool RoomMay(int32 Seed,int32 Night,double HourOfDay,int32 LastNight);
 static constexpr int32 RoomEveryNights=7;
 static double SafelightDip(double GearLevel,double T,double DipLeft);
 // Someone standing, feet at U, V of the frame, dark with a pale smear round them, a few grains across (the album's ghost's kind).
 static void PaintFigure(TArray<FColor>& Px,int32 W,int32 H,double U,double V,int32 Seed);
 static double LifeRoll(int32 Seed,int32 Night,int32 Salt);
private:
 int32 BeatNight=0,FigureNight=0,RoomNight=0;
 double DipLeft=0,DipT=0;
 bool bDipping=false;
 TSharedPtr<class FS47DarkroomWall> TheWall;
 bool ShutIn() const;
 void StepLife(double Dt);
 void Beat(EBeat B);
 US47Main* M = nullptr;
 TSharedPtr<uint8> Life = MakeShared<uint8>(0);
 bool bActive = false, bBuilt = false, bSafe = false, bApplied = false, bPendingApply = false, bPrimed = false, bLastDoor = false;
 int32 Shown = -1; // what Refresh last showed: -1 nothing yet, else (visible, safe) packed
 double PrimeWait = 0, Retry = 0;
 TSet<FString> Fogged;
 TArray<FS47Obj> Parts;
 // A Web owns the switch components. Its mount is never serialized into a case.
 TWeakObjectPtr<AS47Web> SwitchWeb;
 FVector SwitchAt = FVector(12.80,1.35,-2.05);
 bool bMountRejected = false;
 FS47Obj Plate, Lever;
 TWeakObjectPtr<UMaterialInstanceDynamic> Pilot;
 bool Build();
 bool Available() const;
 void Apply();
 void Refresh(bool bForce);
 void Fog();
};
