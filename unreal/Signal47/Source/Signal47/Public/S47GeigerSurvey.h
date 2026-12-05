#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47FieldSamples.h"

// GEIGER-USE-20261114 (Tom, 14 November): the counter as a tool, never an answer, always a little noise. See
// Docs/Design/World/FreeformFieldResearch/KRITIKK_20261114.md («Geigertelleren – slik det er kodet»). Pure: no world, no session.
// Owned by FS47Happenings (the counter's own state, beside Dose and the dial); its part in the world is in S47Happenings.cpp
// (StepGeiger, DoseAt) and the TEST LAB bench (FS47FreeformWorld::AddCounterRows).
//
// 1. A survey: held up and walked, the counter logs a reading every StepM metres at a place (road-local, as the event places have it).
//    Walked off, put away or full, a survey with enough readings gives the notebook one short line: where it read highest, by a
//    landmark or toward one (never coordinates), and against what; and, when it climbed clearly, a hotspot. A jar taken within HotM
//    of a hotspot reads more plainly at the bench.
// 2. The causes are never named: the ground's own background is low and seeded per stretch of land; a source with the unknown cause
//    (FS47FieldSources trinn 2) is over it and halves every HalfLifeH; a transmitter's place is the land's own background, and the
//    equipment's cause has nothing outside at all.
// 3. Held up in the SARO yard it gives the background at the station, and what is read out there is told against that.
// 4. At the TEST LAB bench the counter held to a jar or the fragment: falling with the days for what the unknown left, flat for the rest.
// 5. The first hour after coming to from being taken, the clothes read over background; held to the sleeve, a jar of it can be taken.
//    N-64 (s47.geiger.BodyKeeps, default 1): the sleeve reads over background for three nights instead of one hour, halving every
//    HalfLifeH (BodyDose); after the first hour only when the counter is held still to the body (never over the whole land), and
//    the OPS chair and the cot read over the station the same way, the morning after a taking. 0: SleeveDose, the hour, as before.
// 6. A carcass: a little over (S47Happenings' own Add).
// 7. N-70 (s47.hive.SurveyCopy, default 1): a survey kept ("walks", at most MaxWalkPlaces places, MaxWalkPts points each, to 0.1 m) is what
//    S47Hive's SignSurvey lays out in small stones on a later night; held over one the counter ticks a little (StoneDose, within StoneReachM).
//    Those ticks are the counter's sound and nothing else: a survey point, the station background, a hotspot, a level or a payment reads
//    the dose without them (FS47Happenings::StoneTick, as without the body's excess). 0: no walk kept, no stone, no tick.
//
// Saved as FS47Happenings' "geiger": { "station"?, "stationAt"?, "hots"?: [ { "key","place","title","night","x","z","cpm" } ],
//   "sleeveFrom"?, "sleeveKey"?, "sleeveAt"?, "frag"?, "fragFrom"? }. Optional: a save without it has no survey kept.
namespace S47Geiger
{
 inline constexpr double StepM=3,HotM=3,PlaceM=150,HalfLifeH=48,SleeveFor=3600,SleeveKeep=8*3600,BodyFor=78*3600,BodyTaper=12*3600,StationHoldS=8,SleeveHoldS=3;
 inline constexpr int32 MinReadings=6,MaxReadings=40;
 inline constexpr int32 MaxWalkPlaces=6,MaxWalkPts=40; // N-70
 inline constexpr double StoneReachM=.6;inline constexpr float StoneTickMax=.05f;
 // N-70: what the counter ticks over a stone laid on a measured point, DistM from it: a little over background, nothing at StoneReachM.
 SIGNAL47_API float StoneDose(double DistM);
 // Counts a second at a dose (the sound's and the dial's: S47Hap::GeigerCps is this).
 SIGNAL47_API double Cps(float Dose);
 // A count over CountS seconds told as counts a minute: a Poisson draw, so never twice the same.
 SIGNAL47_API int32 Cpm(float Dose,FRandomStream& Rng,double CountS);
 // The land's own background, low and smooth over a few hundred metres, from the game's seed (road-local metres): .010 to .028.
 SIGNAL47_API float Background(int32 Seed,double RoadX,double RoadZ);
 // What a field source's cause (trinn 2) adds at its place HoursSince it began: the unknown over the ground and halving every
 // HalfLifeH; a transmitter's and the equipment's nothing.
 SIGNAL47_API float CauseDose(const FString& Cause,double HoursSince);
 inline float Decay(double Hours){return float(FMath::Pow(.5,FMath::Max(0.,Hours)/HalfLifeH));}
 // A jar held to the counter at the bench, HoursSince what it came from (the source's start, or the jar's own clock), over the
 // bench's own: what the unknown left falls with the days, the rest is flat. bHot: taken within HotM of a hotspot.
 SIGNAL47_API float JarDose(S47Samples::EKind Kind,S47Samples::ETrace Trace,double HoursSince,bool bHot);
 // The sleeve, Since seconds after coming to: over background, gone within the hour.
 SIGNAL47_API float SleeveDose(double Since);
 // N-64: the body, Since seconds after coming to: SleeveDose's start, halving every HalfLifeH, tapering to nothing at BodyFor
 // (about three nights). bOn false: exactly SleeveDose.
 SIGNAL47_API float BodyDose(double Since,bool bOn);
 // N-64: the clothes' reading (the hour everywhere; the rest only bHeld still to the body), and what of a dose is the body's excess
 // over what s47.geiger.BodyKeeps 0 would read (that excess plus Places: the chair and the cot). No survey point, station background
 // or hotspot may hold it: they are read as Dose - Excess.
 SIGNAL47_API float BodyReadAt(double Since,bool bHeld,bool bOn);
 SIGNAL47_API float Excess(double Since,bool bHeld,bool bOn,float Places);
 SIGNAL47_API bool BodyKeeps(); // s47.geiger.BodyKeeps
 inline double BodyWindow(bool bOn){return bOn?BodyFor:SleeveFor;}
 // "about twice", "a little over", ... a reading against another, never a number of its own.
 SIGNAL47_API FString Ratio(double Cpm,double Against);
 SIGNAL47_API FString Clock(double At);
 // The notebook's lines and the toasts.
 SIGNAL47_API FString StationLine(int32 Day,double At,int32 Cpm);
 SIGNAL47_API FString BenchLine(const FString& What,int32 Day,double At,int32 Cpm,int32 BenchCpm);
 SIGNAL47_API FString SleeveLine(int32 Cpm,int32 Against,bool bStation);
 SIGNAL47_API FString HotJarLine(int32 Jar,const FString& Title,bool bClear);
 SIGNAL47_API TArray<FString> Words(); // every fixed word here (S47Dossier::LintWords checks them)
}

class SIGNAL47_API FS47GeigerSurvey
{
public:
 struct FReading{double X=0,Z=0;int32 Cpm=0;double At=-1;};
 // A landmark a survey's line can name: "the truck", "the door", another event place's title. Road-local.
 struct FMark{FString Name;double X=0,Z=0;};
 // A hotspot kept: the survey's key, the place, the night, where (road-local), its reading.
 struct FHot{FString Key,Place,Title;int32 Night=0;double X=0,Z=0;int32 Cpm=0;};
 static constexpr int32 MaxHots=48;

 // ---- the survey under way ----
 bool Active() const{return !PlaceId.IsEmpty();}
 const FString& Place() const{return PlaceId;}
 int32 Night() const{return SurveyNight;}
 void Start(const FString& Place,const FString& Title,double CX,double CZ,int32 Night);
 // Logged when StepM from the last one (or the first); true when it was.
 bool Log(double X,double Z,int32 Cpm,double At);
 int32 Count() const{return Now.Num();}
 bool Full() const{return Now.Num()>=S47Geiger::MaxReadings;}
 // Enough to say anything: MinReadings over at least four steps of ground.
 bool Ready() const;
 // Over: the notebook's line (empty when not Ready), and the hotspot, when it climbed clearly, kept (OutHot). The survey is cleared.
 // StationCpm: the station's background (<= 0: not known). Marks: what the line may name.
 // bKeepWalk (N-70): a survey that is Ready is kept as a walk (LastWalkPlace/LastWalkNight/EvictedPlace say what changed; read at once).
 FString Close(int32 StationCpm,const TArray<FMark>& Marks,FHot* OutHot,bool bKeepWalk=false);
 void Drop(){PlaceId.Empty();Now.Reset();}
 // The line for a set of readings, pure (Close's words). bOutClimbed: a hotspot clear of the rest.
 static FString Line(const FString& Title,double CX,double CZ,const TArray<FReading>& Readings,int32 StationCpm,const TArray<FMark>& Marks,int32& OutBest,bool& bOutClimbed);

 // ---- kept ----
 // N-70: the walk of a survey at a place: where each reading was taken, road-local, to 0.1 m. One per place (the latest), six places.
 struct FWalk{FString Place,Title;int32 Night=0;TArray<FVector2D> Pts;};
 const FWalk* WalkFor(const FString& Place) const;
 const TArray<FWalk>& Walks() const{return Kept2;}
 FString LastWalkPlace,EvictedPlace;int32 LastWalkNight=0; // set by Close(.., true) (and cleared at its start)
 void KeepWalk(const FWalk& W);
 const FHot* HotNear(double X,double Z,int32 Night,double Within=S47Geiger::HotM) const; // that night or the one before
 const TArray<FHot>& Hots() const{return Kept;}
 void Keep(const FHot& H);
 int32 StationCpm=-1;double StationAt=-1;  // the station's background, and when
 double SleeveFrom=-1;                    // came to from being taken (clock); -1 none
 FString SleeveKey;double SleeveAt=-1;    // the sleeve read (its record), and when
 float FragA=0;double FragFrom=-1;        // the fragment: what it read the first time it was held to it, and when
 double StationHeld=0,SleeveHeld=0;        // seconds held up for these (not saved)

 void Reset();
 S47J::FObj Save() const; // null when there is nothing
 void Load(const S47J::FObj& Saved);
 static bool SelfTest(TArray<FString>& Lines);
private:
 FString PlaceId,Title;double CentreX=0,CentreZ=0;int32 SurveyNight=0;
 TArray<FReading> Now;
 TArray<FHot> Kept;
 TArray<FWalk> Kept2;
};
