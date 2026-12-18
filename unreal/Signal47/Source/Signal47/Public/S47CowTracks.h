#pragma once
#include "CoreMinimal.h"
#include "S47FxPass.h"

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

 // N-59 DUSK-TRAIL-20261205 (NETTENE natt 13: «Sporene ved Saucer Rock i skumringen» and «vinden tar sporene. Den som ikke støpte, har
 // bare bildet»; Tom 5 Dec: the phenomenon begins investigating you). On night 13, from dark (19:00) to the big night's own hour
 // (FS47Happenings::BigPlan().Hour; 02:00 when the big night is not that night), the d163 claw trail's cards (ELook::Claw) lie at the
 // flat-top rock west of town (the places' "saucer_rock"). Where the player has stood near the rock before (on foot, or the truck:
 // FS47PlasterCasts' Walked*, saved with the casts, noted on any visit before the window opens), the prints go round that spot in a
 // ring, wider round where the truck stood: something walked the player's route. Never been there: one line of them up to the rock.
 // In the last WindHours before the hour the wind takes the ring piece by piece; at the hour none are left. (Review: the spot kept is
 // the nearest to the rock of any visit, the ring drawn in within RingCapM of it; a piece taken in front of the player fades over
 // FadeS with a gust heard (FS47Ambience::GustNow), the brush whipped (S47Wind::GustFor) and sand lifted off it (WindDust).) A cast poured in them is
 // filed with the unknown (EShape::Claw, the low one's, as the arroyo's) and holds once set; one still setting when the wind comes is
 // spoilt (its Until). No words: nothing says where they are. Logs "S47: cow tracks: claw trail at Saucer Rock (night 13, until hh:mm)"
 // and "... taken by the wind". s47.cast.DuskTrail (1): 0 none of it, nothing noted, as before; s47.cast.CowTracks 0: none either.
 SIGNAL47_API bool DuskTrailOn();
 inline constexpr int32 DuskNight=13;
 inline constexpr double DuskFrom=19,DuskFallbackEnd=26;         // night hours (FS47Happenings::NightHour: 00-08 as 24-32)
 inline constexpr double WindHours=.4;                           // the wind takes the ring over this long before the hour
 inline constexpr int32 RingPieces=6,LinePieces=3;               // ClawTrail layouts laid round the spot, or in a line to the rock
 inline constexpr double RingFootM=4.5,RingTruckM=6.5;           // round where the player stood, round where the truck stood
 inline constexpr double NoteM=70;                               // a visit this near the rock is noted (road metres)
 inline constexpr double LineShortM=9,LineStepM=4.2,LineAz=225;  // the line: up from the southwest, its front this far short of the rock
 inline constexpr double RingCapM=25;                            // the ring's middle never farther than this from the rock
 inline constexpr double FadeS=1.5,GustS=5,GustK=.85,DustS=1.1;  // a piece taken: its fade, the brush whipped, the sand lifted (real s)
 inline const TCHAR* const RockId=TEXT("saucer_rock");
 // Pure: the claw trail lies now (Night, Hour: NightHour of now; BigNight, BigHour: the big round's plan; bBigCame: it came tonight).
 SIGNAL47_API bool DuskTrailUp(int32 Night,double Hour,int32 BigNight,double BigHour,bool bBigCame=false);
 SIGNAL47_API double DuskTrailEnd(int32 BigNight,double BigHour); // the night hour they are gone by
 // Pure: how many of Pieces are still lying at Hour (all until the wind's start, none at End).
 SIGNAL47_API int32 PiecesLeft(int32 Pieces,double Hour,double End);
 // Pure: may a visit at this night and hour be noted as the player's route (any time before the window opens on the trail's night).
 SIGNAL47_API bool MayNote(int32 Night,double Hour);
 // Pure: Me is nearer the rock than the spot noted so far (none noted: WalkedNight 0), so it is the one kept.
 SIGNAL47_API bool NearerNote(const FVector2D& Rock,const FVector2D& Me,int32 WalkedNight,const FVector2D& WalkedAt);
 // Pure: the pieces' layouts (road-local centre of each ClawTrail and its yaw, S47Three::Euler(0, Yaw, 0)): round At (bWalked) or in
 // a line up to Rock; the first is the one the wind takes last.
 struct FPiece{FVector2D Road=FVector2D::ZeroVector;double Yaw=0;};
 SIGNAL47_API TArray<FPiece> DuskPieces(const FVector2D& Rock,bool bWalked,const FVector2D& At,bool bTruck);
 SIGNAL47_API FString DuskRef(int32 Night);
 // Pure: the sand a piece's gust lifts, blown toward Away (road x, z).
 SIGNAL47_API S47FxPass::FSmoke WindDust(const FVector2D& Away,S47FxPass::ETier T);                      // "dusk_claws_d13": its ground once a night
}
