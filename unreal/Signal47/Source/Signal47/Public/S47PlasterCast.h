#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Dossier.h"

class US47Main;
class FS47FreeformWorld;

// PLASTER-CAST-20261114 (Tom, 14 November: «Gipsavstøpning funksjon»). See Docs/Design/World/FreeformFieldResearch/KRITIKK_20261114.md
// («Gipsavstøpning – slik det er kodet»). Freeform only, under its own rules (FS47FreeformSession::SourcesLive): never a Story night.
//
// At a fresh print or mark out there (the small ones' prints round SARO, S47GreyErrand; the prints off the highway's shoulder, a
// landing's pressed feet and the cattle's hoof prints, FS47Happenings; the farm's nine marks and the prints among them, FS47FarmSite:
// each one's CastGround) the player with casting plaster pours a cast ("pour a cast", the use key on the ground). The plaster sets
// for twenty minutes of the game's clock, white in the print; then it is lifted and goes in the field case with the jars (no hands:
// the hands hold one parcel at a time, FS47FreeformWorld). At SARO it goes on the galvanised shelving in parts storage in the east
// wing, and stays there (saved). It is evidence: where, when and of what (the field source of trinn 1, made for it if there was none),
// a notebook line of its shape (never an answer, never the words Freeform keeps out, S47Dossier::LintWords), an entry row under its
// source in the file (S47Dossier::ERow::Cast), and pay once a source and the kind "cast" (FS47FreeformSession::EarnFieldFor) when it
// is put on the shelf.
//
// Rain or time takes prints: not on concrete, not after the place has had rain since the night it was made (the day's weather,
// S47Weather::Now, and any shower on the world now), not after the print is gone (its own clock); rain on the plaster before it has
// set spoils the cast, and so does the print going (raked, cleared) before it has set.
//
// Plaster: the stock id "plaster" (TOWN-SHOPS-20261114: Caliche Feed & Seed sells a bag for two casts), one unit a cast:
// FS47FreeformWorld::InventoryCount counts the casts in stock and UseFieldSupply takes one (and logs its cost in the week's line).
//
// Saved as "casts": { "rain"?, "list": [ { "n", "shape", "ref", "src"?, "kind", "place", "tag"?, "who"?, "area", "x", "y", "z",
// "rx", "rz", "night", "at", "until", "stage", "lift"?, "shelf"?, "slot"?, "paid"? } ] }. Optional: a save without it has none.
namespace S47Cast
{
 // What the cast shows: the small narrow bare foot, one of the prints in fours, the long narrow one, a pressed mark (a landing's
 // foot, a farm mark), a cow's hoof. COW-TRACKS-20261122: a clawed print (the claw trail up out of the arroyo, the grooves in the mud
 // at scenario K's water), saved by its id "claw" (an older save has none).
 enum class EShape : int32 { Small=0, Low, Tall, Pad, Hoof, Claw, Count, None=-1 };
 // One place a cast can be poured, as a hook offers it. Ref: the print's own id, once a night ("grey_errand_d3", "road_tracks_d4");
 // Kind: what left it, as a field source's kind; Place: its title; TagKey, Who: the dossier's find of it, if it is one, and its kind
 // (the cast files it there with its source); At: where the cast lies, three-space in the scene now; Night; Until: the clock it is
 // gone by (-1 not known); bHard: on concrete or the slab.
 struct FGround
 {
  FString Ref,Kind,Place,TagKey;
  S47Dossier::EKind Who=S47Dossier::EKind::None;
  EShape Shape=EShape::None;
  FVector At=FVector::ZeroVector;
  int32 Night=0;
  double Until=-1;
  bool bHard=false;
 };
 inline constexpr double CureSeconds=20*60.;  // the game's clock
 inline constexpr double ReachM=2.6;          // how near the print the player pours and lifts
 inline constexpr double RainWash=.2;         // rain this hard takes a print, and spoils plaster that has not set
 inline constexpr double MadeFrom=20*3600.;   // a night's prints are made from 20:00 of it (for the rain since)
 inline constexpr int32 Pay=6,Carry=4,ShelfSlots=8;
 inline constexpr double LostAfter=2*86400.; // a set cast never lifted is lost this long after it set
 inline const TCHAR* const PayType=TEXT("cast");
 inline const TCHAR* const PlasterId=TEXT("plaster");
 // Stage: setting in the print, spoilt there, lifted into the field case, brought in to SARO, on the shelf.
 enum class EStage : int32 { Setting=0, Spoilt, Carried, AtSaro, Shelved, Count };
 SIGNAL47_API const TCHAR* ShapeId(EShape Shape);
 SIGNAL47_API EShape ShapeOfId(const FString& Id);
 SIGNAL47_API const TCHAR* StageId(EStage Stage);
 SIGNAL47_API EStage StageOfId(const FString& Id);
 // The clock a night's prints are made from: 20:00 of it.
 SIGNAL47_API double MadeAt(int32 Night);
 // The first clock in (From, To] the day's weather rains RainWash or harder (S47Weather::Now, sampled every ten minutes; at most
 // four days looked through); -1 none.
 SIGNAL47_API double RainBetween(int32 Seed,double From,double To);
 // The label on the cast ("small narrow print") and the notebook's lines for it: lifted (where, when, its shape: Variant picks the
 // wording) and put on the shelf (Paid: what it paid, -1 paid before for that place and night, -2 the week's allowance used up).
 SIGNAL47_API FString Label(EShape Shape);
 SIGNAL47_API FString Reading(EShape Shape,int32 Variant);
 SIGNAL47_API FString CastLine(int32 N,EShape Shape,const FString& Place,double PouredAt,double LiftedAt,int32 Variant);
 SIGNAL47_API FString ShelfLine(int32 N,EShape Shape,const FString& Place,int32 Paid);
 // The use key's prompt on the ground: what it is and what can be done ("Small narrow prints / pour a cast").
 SIGNAL47_API FString GroundPrompt(EShape Shape);
 SIGNAL47_API FString SettingPrompt(double MinutesLeft);
 SIGNAL47_API FString SetPrompt();
 SIGNAL47_API FString SpoiltPrompt();
 SIGNAL47_API FString ShelfPrompt(int32 N);
 SIGNAL47_API FString ShelfLook(int32 OnShelf);
 // The toasts.
 SIGNAL47_API FString PouredToast(EShape Shape);
 SIGNAL47_API FString LiftedToast(int32 N,EShape Shape);
 SIGNAL47_API FString ShelvedToast(int32 N,EShape Shape,int32 Paid);
 SIGNAL47_API FString NoPlasterToast();
 SIGNAL47_API FString ConcreteToast();
 SIGNAL47_API FString WashedToast();
 SIGNAL47_API FString GoneToast();
 SIGNAL47_API FString HadToast();
 SIGNAL47_API FString FullToast();
 SIGNAL47_API FString NotYetToast(double MinutesLeft);
 SIGNAL47_API FString SpoiltRainToast();
 SIGNAL47_API FString SpoiltGoneToast();
 SIGNAL47_API FString ShelfFullToast();
 SIGNAL47_API FString NoneToShelveToast();
 SIGNAL47_API FString DiscardPrompt();
 SIGNAL47_API FString DiscardToast(int32 N,EShape Shape);
 SIGNAL47_API FString LostToast(int32 N);
 SIGNAL47_API FString RainComing(); // after the ground's prompt when rain is due before the plaster would set
 // FELT-0212 (s47.field.CastFeel): how deep the print stands up off the lifted plaster, by its shape (said after the lifted toast);
 // the setting plaster's colour, wet grey drying to white over the cure (K 0..1), as 0xRRGGBB; the lifted cast's relief (metres).
 SIGNAL47_API FString DepthLine(EShape Shape);
 SIGNAL47_API FString SetToast(int32 N);
 SIGNAL47_API uint32 SettingHex(double K);
 SIGNAL47_API double DepthOf(EShape Shape);
 // COW-TRACKS-20261122 (s47.cast.CowTracks): a hoof cast is filed as ordinary livestock, the control (said after its notebook line and
 // its toast, and on its row in the file's entry); a clawed cast is filed with the unknown whose find it is (FS47FreeformSession::
 // LiftCast tags that find when it has not been yet, so that the cast goes in its file).
 SIGNAL47_API bool Controls(EShape Shape);   // the hoof, with the cvar on
 SIGNAL47_API bool FilesUnknown(EShape Shape); // the clawed print, with the cvar on
 SIGNAL47_API FString ControlNote();         // " Filed with ordinary livestock: a control. Not one of the unknowns."
 SIGNAL47_API FString ControlRow();          // "ORDINARY LIVESTOCK, A CONTROL"
 SIGNAL47_API FString ClawFiledToast();      // after the lifted toast of a clawed cast filed now
 // When a spoilt cast's puddle is gone (and its row with it): the print's own clock, at most twelve hours after it was poured.
 SIGNAL47_API double SpoiltGoneAt(double PouredAt,double Until);
 SIGNAL47_API TArray<FString> Words(); // every word the casts can show (S47Dossier::LintWords checks them)
 // Where the shelf is: the galvanised shelving in parts storage (S47EastWingProps: x 30.86, z -0.98, turned 90°, five tiers; its
 // crates on the second and third), the casts on the empty fourth tier and then the top, front to back along it. SARO's frame.
 SIGNAL47_API FVector ShelfSlot(int32 Slot);
 SIGNAL47_API FVector ShelfFront();
}

class SIGNAL47_API FS47PlasterCasts
{
public:
 // N: the cast's number as written; Ref, SourceId, Kind, Place, TagKey, Who: from the ground it was poured in and its field source;
 // Area, At: the scene it lies in and where (three-space); RoadX, RoadZ: road-local, for its source; PouredAt, Until: the clock it
 // was poured and the print is gone by; LiftedAt, ShelvedAt (-1 not yet), Slot on the shelf (-1 none), Paid (-1 not yet).
 struct FCast
 {
  int32 N=0;S47Cast::EShape Shape=S47Cast::EShape::None;S47Cast::EStage Stage=S47Cast::EStage::Setting;
  FString Ref,SourceId,Kind,Place,TagKey,Area;S47Dossier::EKind Who=S47Dossier::EKind::None;
  FVector At=FVector::ZeroVector;double RoadX=0,RoadZ=0;int32 Night=0;
  double PouredAt=-1,Until=-1,LiftedAt=-1,ShelvedAt=-1;int32 Slot=-1,Paid=-1;
 };
 static constexpr int32 MaxCasts=64;
 // The last clock rain was seen on the world (-1 never).
 double RainSeen=-1;
 // N-59 DUSK-TRAIL-20261205 (S47CowTracks::DuskTrailOn): where the player last stood near the flat-top rock before night 13's dusk
 // (road-local), the night, and whether it was the truck. WalkedNight 0: never. Saved as "walked" (optional; an older save has none).
 FVector2D WalkedAt=FVector2D::ZeroVector;int32 WalkedNight=0;bool bWalkedTruck=false;
 // Tests: the day's weather is not asked, only RainSeen (a pure session's seed is any); TestPlaster: the casts' plaster in stock
 // for a session with no world (-1: the world's stock). Neither is saved.
 bool bSky=true;
 int32 TestPlaster=-1;

 bool Has(const FString& Ref) const; // a cast of that print, spoilt ones not counted (the print may be cast again)
 int32 InHand() const;                   // setting out there, or lifted and not yet at SARO (what the field case is busy with)
 bool Cured(const FCast& C,double Clock) const{return C.Stage==S47Cast::EStage::Setting&&Clock>=C.PouredAt+S47Cast::CureSeconds;}
 double MinutesLeft(const FCast& C,double Clock) const{return FMath::Max(0.,(C.PouredAt+S47Cast::CureSeconds-Clock)/60.);}
 // Poured: its number; 0 when the ground is not sound, it is had already or the case is full.
 int32 Pour(const S47Cast::FGround& G,const FString& SourceId,const FString& Area,double RoadX,double RoadZ,double Clock);
 // A setting cast spoilt by rain (RainAt the clock it came, -1 none) or by the print going; true when it was spoilt now.
 bool Spoil(FCast& C,double Clock,double RainAt);
 bool Lift(int32 N,double Clock);        // set: into the field case
 int32 BringIn();                        // every lifted cast is at SARO now; how many
 FCast* NextToShelve();
 int32 FreeSlot() const;                 // -1 the shelf is full
 bool Shelve(int32 N,double Clock);
 int32 OnShelf() const;
 FCast* Find(int32 N);
 const FCast* Find(int32 N) const;
 FCast* SettingNear(const FString& Area,const FVector& At,double Reach);
 const TArray<FCast>& All() const{return List;}
 TArray<FCast>& Mutable(){return List;}
 TArray<const FCast*> OfSource(const FString& SourceId) const;
 bool IsEmpty() const{return List.IsEmpty()&&RainSeen<0&&WalkedNight<=0;}
 void Reset(){List.Reset();RainSeen=-1;WalkedAt=FVector2D::ZeroVector;WalkedNight=0;bWalkedTruck=false;}
 S47J::FObj Save() const; // null when there is nothing
 void Load(const S47J::FObj& Saved);
 static bool SelfTest(TArray<FString>& Lines);
private:
 TArray<FCast> List;
};

// The world's part (S47PlasterCast.cpp): the white plaster in the print while it sets, the use key on the ground and at the shelf,
// the casts on the shelf at SARO. Each frame of a Freeform game, from FS47FreeformSession::FieldEvidenceStep.
// Dev: -S47PlasterCastTest in a Freeform game pours a cast at the player's feet, lets it set on the clock, lifts it, brings it in,
// shelves it, checks the pay once, the notebook line with its source and a save round trip, logs "S47: plaster cast test PASS|FAIL"
// per step and exits.
namespace S47PlasterCast
{
 SIGNAL47_API void Update(US47Main* M);
 // The ground the hooks offer here now (the nearest first).
 SIGNAL47_API void GroundHere(US47Main* M,TArray<S47Cast::FGround>& Out);
}
