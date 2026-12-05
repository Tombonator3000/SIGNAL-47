#pragma once
#include "CoreMinimal.h"
#include "S47Gaze.h"
#include "S47HoofPrints.h"
#include "S47Json.h"

class US47Main;
namespace S47Cast{struct FGround;}

// MISSED-PRINTS-20261205 (RANKING-5 N-46, FELT-0212 «skjer, men merkes ikke»). What the player did not see left prints. When one of
// the anchors' acts with a body ends missed (S47Gaze::Records: Kind "figure", verdict missed, still missed PhotoAfterS after its end,
// so a photograph just after can still make it seen), a line of bare, long prints runs from where it stood (its Stage) toward where
// the player stood while it was up (its Seat). No text: the player who comes there with a lamp finds them, and can pour a cast in them
// (S47PlasterCast: the long narrow print, as the road's tall prints).
// The acts: road:cairn_rise (S47AnchorActs RiseFigure), road:wagon23 (WagonLights: the tall one walking into the headlights), the town's
// doorway figure (S47TownAnchors DoorFigure) and farm:lamp_edge (FS47FarmSite's Pale One at the edge of the lamp). Where it stood and
// where the player was are followed each frame while the act is shown (S47AnchorActs::ShownAct, S47TownAnchors::ShownAt, the farm
// site's body while the farm:lamp_edge watcher is open), road-local. S47Gaze is only read.
// The prints are S47HoofPrints' cards (FS47HoofPrintCards, ELook::Bare: S47GreyErrand's bare print drawn long), 6 to 10 by the seed
// (fewer when Stage and Seat are near), none on hard ground (S47HoofPrints::OnHard) nor where no ground is found. Drawn while the
// player is within DrawM of the line, in the road's scenes (as S47CowTracks). They stand until the morning after (UntilOf: noon after
// the night), at most MaxTrails at once (the oldest goes), saved with the Director ("missedPrints"), so they survive a Continue.
// Called once a frame from FS47WeekCase::Step. s47.anchor.MissedPrints (1): 0 and nothing is made, drawn, offered or saved: as before.
namespace S47MissedPrints
{
 SIGNAL47_API bool On();
 inline constexpr int32 MaxTrails=4,MinPrints=6,MaxPrints=10;
 inline constexpr double DrawM=25,OfferM=8;
 inline constexpr double SettleS=S47Gaze::PhotoAfterS+1.; // a missed line waits this long (a photograph may still make it seen)
 inline constexpr double UntilHour=12;                     // gone at this hour of the morning after the night
 inline constexpr double NearSeatM=1.5;                    // the front print stops at least this short of the Seat

 // One trail, road-local: where it stood, where the player was, its night, its seed.
 struct FTrail{FString Id;int32 Night=0;FVector2D Stage=FVector2D::ZeroVector,Seat=FVector2D::ZeroVector;int32 Seed=0;};

 // ---- pure ----
 SIGNAL47_API bool Leaves(const FString& Id,const FString& Kind,S47Gaze::EVerdict V); // a body of one of the four acts, missed
 SIGNAL47_API bool Tracked(const FString& Id);  // one of the four acts' ids
 SIGNAL47_API int32 CountFor(int32 Seed,double DistM); // 6 to 10 by the seed, fewer only when the Seat is too near for them
 SIGNAL47_API int32 SeedOf(const FString& Id,int32 Night,int32 GameSeed);
 SIGNAL47_API double UntilOf(int32 Night);       // the clock it is gone by
 // The trail's prints (local, as BareTrail) and where they lie: OutFront (road-local, the front print's place, toward the Seat) and
 // OutYaw (S47Three::Euler(0, Yaw, 0) turns the layout's +z, where it came from, toward the Stage).
 SIGNAL47_API TArray<S47HoofPrints::FHoof> Layout(const FTrail& T,FVector2D& OutFront,double& OutYaw);
 SIGNAL47_API FVector2D RoadOfPrint(const FVector2D& Front,double Yaw,const FVector2D& Local);
 // Into the list: once an id a night; at most MaxTrails (the oldest goes). False when it was there already.
 SIGNAL47_API bool AddTo(TArray<FTrail>& List,const FTrail& T);
 SIGNAL47_API void ExpireIn(TArray<FTrail>& List,double Clock);
 SIGNAL47_API FString PlaceOf(const FString& Id); // the cast's place words
 SIGNAL47_API FString Ref(const FTrail& T);       // "missed_prints_cairn_rise_d28"
 SIGNAL47_API S47J::FObj SaveList(const TArray<FTrail>& List);
 SIGNAL47_API TArray<FTrail> LoadList(const S47J::FObj& O);

 // ---- play ----
 SIGNAL47_API void Step(US47Main* M,double Dt);   // once a frame (FS47WeekCase::Step)
 SIGNAL47_API void CastGround(US47Main* M,TArray<S47Cast::FGround>& Out); // S47PlasterCast::GroundHere
 SIGNAL47_API void Hide();
 SIGNAL47_API int32 Shown();                      // cards laid now
 SIGNAL47_API const TArray<FTrail>& Trails();
 SIGNAL47_API void ResetSession();                // session start and Continue (before Load)
 SIGNAL47_API S47J::FObj Save();
 SIGNAL47_API void Load(const S47J::FObj& O);
 // F10 (pictures): a trail laid now from 14 m ahead of the player to where the player stands (id "dev:missed"). False and why.
 SIGNAL47_API bool DevLay(US47Main* M,FString& OutWhy);
 SIGNAL47_API FString Readout(); // "missed prints: 2 (road:cairn_rise d28, farm:lamp_edge d27)"

 // Lines "PASS/FAIL missed prints: ..." (missed figure gives a trail, seen and lights none; on the line Stage to Seat; at most four;
 // they survive a save and Continue; the switch).
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
