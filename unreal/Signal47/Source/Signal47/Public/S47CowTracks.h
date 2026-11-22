#pragma once
#include "CoreMinimal.h"

class US47Main;
namespace S47Cast{struct FGround;}

// COW-TRACKS-20261122 (TODO PLASTER-CAST-20261114 «Mangler: kuspor å støpe i»). Ordinary cattle leave ordinary tracks, and the plaster
// can be poured in them: a hoof cast is filed as ordinary livestock, the control that closes one explanation (S47Cast's hoof reading),
// against the clawed prints out there, which are filed with the unknown that left them (S47PlasterCast: EShape::Claw).
// Where (Freeform only, under the casts' own rules, FS47FreeformSession::SourcesLive; a fresh trail each night, the same for a seed):
//   the pen    a cow's line out of the Alderete herd toward the farm yard (FS47Herd::Middle, PenOffX and PenOffZ off it, road metres)
//   the trough the salt lick's trough where it stands today (FS47Places::Spot): the cows came in from the northwest, stopped about ten
//              feet short, milled and went back the way they came (the place's own words: «The hoof prints all stop about ten feet short
//              of the trough, and go back the way they came»)
//   the tank   the stock tank on the old grade: the same, well short of the rim (its words: «nothing drinks here: no prints at the rim»)
// The trails are the d163 claw trail's cards (FS47HoofPrintCards, S47HoofPrints::ELook::Trail: laid on the ground's fall), with Codex'
// photographed hoof sheet when it is imported (s47.cast.CodexTracks). The water's trails are scenario K's ground too (S47Pump: the
// trough and the tank): a hoof cast there beside the claw grooves in the mud is the "not it" control in the same entry of the file.
// s47.cast.CowTracks (1): 0 and none are drawn, none is offered to the plaster, the clawed prints are not offered either, and no cast
// is filed as livestock or with an unknown: as before.
namespace S47CowTracks
{
 SIGNAL47_API bool Enabled();
 enum class EWhere : uint8 { Pen=0, Trough, Tank, Count };
 // Road-local: where the front print lies (the clearest, the one a cast goes in), the yaw that turns the layout's +z (where the cow
 // came from) onto the land (S47Three::Euler(0, Yaw, 0)), whether she turned back there, and the layout's seed.
 struct FTrail{EWhere Where=EWhere::Pen;FVector2D Road=FVector2D::ZeroVector;double Yaw=0;bool bBack=false;int32 Seed=0;};
 inline constexpr double PenOffX=16,PenOffZ=-4;                 // off the herd's middle toward the farm yard (east)
 inline constexpr double TroughHalfM=1.6,TroughShortM=3.05;     // the trough's half length; ten feet short of its end
 inline constexpr double TankRadiusM=3.5,TankShortM=8.5;        // the tank's rim; this far short of it
 inline constexpr double TroughAz=319,TankAz=18;                // compass degrees from the water the trail runs off to (the trough's
                                                                // lore: back toward the fence to the northwest; the tank: the farm's way)
 inline constexpr double DrawM=45;                              // drawn while the player is this near the front print
 inline constexpr double OfferM=8;                              // what the plaster is offered within (nothing made farther off)
 SIGNAL47_API const TCHAR* IdOf(EWhere W);                      // "pen", "trough", "tank"
 SIGNAL47_API FVector2D Compass(double Az);                     // road x, z of a bearing: north -z, east +x
 SIGNAL47_API FVector2D Turned(double Yaw,const FVector2D& Local); // the layout's x, z onto the land
 SIGNAL47_API int32 SeedOf(EWhere W,int32 GameSeed,int32 Night);
 SIGNAL47_API FTrail PenTrail(const FVector2D& HerdMiddle,int32 GameSeed,int32 Night);
 SIGNAL47_API FTrail WaterTrail(EWhere W,const FVector2D& Water,int32 GameSeed,int32 Night);
 SIGNAL47_API FString Ref(EWhere W,int32 Night);                // "cow_trail_trough_d4": a cast's own ground, once a night
 SIGNAL47_API FString PlaceOf(EWhere W);                        // the source's title (the places' own for the waters)
 // The trails of the scene now (road-local), and the cast's ground of the one the player stands at.
 SIGNAL47_API void Here(US47Main* M,TArray<FTrail>& Out);
 SIGNAL47_API void CastGround(US47Main* M,TArray<S47Cast::FGround>& Out);
 // Each frame of a Freeform game (S47PlasterCast::Update): the trails near the player laid, the rest hidden; four times a second.
 SIGNAL47_API void Update(US47Main* M);
 SIGNAL47_API void Hide();
 SIGNAL47_API int32 Shown(); // cards laid now, all trails
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
