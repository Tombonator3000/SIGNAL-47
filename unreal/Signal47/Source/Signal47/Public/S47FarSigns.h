#pragma once
#include "CoreMinimal.h"

// M1-FARSIGNS-20261121 (M1 audit gap 9, Docs/Active/TODO.md «Milepæler for Freeform»: an event must be able to happen where the player is).
// The planned scenarios C (the arroyo), E (the cairn), F (the water tank) and G (the feed store) reach only a player who goes to their
// place; one who stays at SARO got bearings and logs but no sound and no picture. Each now has a FAR SIGN, small and once a night on its
// own nights, that a player at SARO (outdoors: the yard or the roof) can hear or see, and from the road for the feed store:
//   C  arroyo  20:30 to 23:00: coyotes up the wash, a knocking carried up it, two and two, and the coyotes cut off in the middle of a howl.
//   E  cairn   after midnight (the glimpse tier): a pale point standing on the rise toward the cairn for a few seconds, then not.
//   F  tank    after midnight (the glimpse tier): a windmill's vane screeching with no wind, and once a tall dark shape on the sky line.
//   G  feed    21:00 to 23:55: from SARO every dog in town barks at once and stops together; from the road the store's lights flicker.
// Built of what there is: the ambience's far sounds (coyotes, dogs, the mill's creak), the happenings' figure props (the Nordic's pale
// body, the shade) and window lamp, the nights' tiers (S47NightTiers: a figure only from the glimpse hour), the scenarios' own nights
// and cvars. Each writes a finding (the consequence: a field note on the board, a dossier tag) and pencils the place on the field map.
// Never dangerous, never nearer than the player already is, nothing counted as met; the star sky and the weather are not touched.
// s47.m1.FarSigns (1): 0 turns all of them off. Pure here (nights, hours, words); FS47Happenings::StepFarSigns (S47FarSignsPlay.cpp) draws.
class SIGNAL47_API FS47FarSigns
{
public:
 enum class EKind : uint8 { Arroyo, Cairn, Tank, Feed, Num };
 static constexpr int32 Count=int32(EKind::Num);
 static bool Enabled(); // s47.m1.FarSigns
 static const TCHAR* Id(EKind K);
 // The scenario's own night (its cvar on, its nights, the seed's draw): the sign never comes on any other.
 static bool NightOn(EKind K,int32 Seed,int32 Night);
 // The night hours (24 is midnight) the sign may start in, and the one it starts at on this night (the seed's draw inside the window).
 static void Window(EKind K,double& From,double& To);
 static double StartHour(EKind K,int32 Seed,int32 Night);
 // (HourOpen is declared below; the window it implies is checked in the self-test.)
 static bool HourOn(EKind K,int32 Seed,int32 Night,double Hour){return Hour>=StartHour(K,Seed,Night)&&Hour<StartHour(K,Seed,Night)+HourOpen;}
 // A figure is a glimpse, so it holds to the glimpse hour (S47NightTiers); a sound or a far light may come at any hour of its window.
 static bool Figure(EKind K){return K==EKind::Cairn||K==EKind::Tank;}
 // How long a run lasts, in seconds, and its beats (seconds into the run).
 static double Seconds(EKind K,bool bFromRoad);
 static constexpr double KnockAt=2.2,CutAt=6.5;     // C: the knocking, the coyotes cut off
 static constexpr double StandFor=6.5,SeenNeeded=1.2; // E: the point stands this long; seen this long it is a find
 static constexpr double ScreechAt=0,ShapeAt=5.5,ShapeFor=4.5; // F: the vane, then the shape
 static constexpr double BarkAt=0,BarkCutAt=2.6;    // G (SARO): the dogs, cut off together
 static constexpr double FlickerFor=11;             // G (road): the store's lights
 // The apparent source of a far sign: on the line from the player to the place, no further than MaxM from the player (a sign at the
 // place's own bearing, but near enough to hear or see); the place's own point when it is nearer.
 static constexpr double HourOpen=1.;               // a start hour stays open this long (the player may be under a roof when it falls due)
 static constexpr double MaxApparentM=430,FlickerRoadM=1500,MinPlaceM=120;
 // D164 (M1: horror must be seen): a figure drawn 430 m off is four pixels and no light; the pale point reads from about 90 m, the tall shade (with a cold rim) from 140.
 static constexpr double MaxCairnM=90,MaxTankM=140;
 static double MaxFor(EKind K){return K==EKind::Cairn?MaxCairnM:K==EKind::Tank?MaxTankM:MaxApparentM;}
 static FVector2D Apparent(const FVector2D& From,const FVector2D& To,double MaxM=MaxApparentM);
 // The bearing in words, from road-local x (east) and z (south): "north", "south-west", ...
 static FString Compass(const FVector2D& From,const FVector2D& To);
 // The finding's key, and its words: a field note with the clock and the way, no kind of being named, nothing explained.
 static FString Key(EKind K,int32 Night,bool bFromRoad=false);
 // bFull: the second half was seen too (F: the dark shape on the sky line).
 static FString Record(EKind K,const FString& Clock,const FString& Way,bool bFromRoad=false,bool bFull=true);
 static FString Toast(EKind K,bool bFromRoad=false);
 static bool Plain(const FString& Text);
 // What a run keeps while it goes (not saved: a run is over on Continue; the finding is what stays).
 struct FRun
 {
  int32 Done[Count]={0,0,0,0};   // the night each kind last ran
  int32 DoneRoad=0;              // the night the feed store's lights last flickered for the player on the road
  int32 Active=-1;bool bRoad=false;
  double Age=0,SeenFor=0;int32 Beat=0;bool bKept=false;
  FVector2D Where=FVector2D::ZeroVector,Place=FVector2D::ZeroVector;
  void Start(EKind K,bool bFromRoad,const FVector2D& InWhere,const FVector2D& InPlace){Active=int32(K);bRoad=bFromRoad;Age=0;SeenFor=0;Beat=0;bKept=false;Where=InWhere;Place=InPlace;}
  void Stop(){Active=-1;bRoad=false;Age=0;SeenFor=0;Beat=0;bKept=false;}
 };
 static bool SelfTest(TArray<FString>& Lines);
};
