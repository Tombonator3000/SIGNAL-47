#pragma once

#include "S47Happenings.h"
#include "S47FieldTicker.h"
#include "S47HiveFieldManifest.h"
#include "S47NightTally.h"
#include "S47Ordinary.h"
#include "S47FieldQuestions.h"
#include "S47CaseTokens.h"
#include "S47EventsWait.h"
#include "S47SpineWeek1.h"
#include "S47ReadableFar.h"
#include "S47AlienAgenda.h"
#include "S47Attention.h"
#include "S47PhotoLoop.h"
#include "S47PhotoOwn.h"
#include "S47AlienVoice.h"
#include "S47HeldView.h"
#include "S47Album.h"
#include "S47SaroCot.h"
#include "S47AnimalWarn.h"
#include "S47Ambience.h"
#include "S47ArrayShot.h"
#include "S47Glance.h"
#include "S47Audio.h"
#include "S47ArrayWork.h"
#include "S47ArrayWear.h"
#include "S47FreeformWorld.h"
#include "S47Calm.h"
#include "S47CB.h"
#include "S47Docs.h"
#include "S47Drive.h"
#include "S47EyeGlint.h"
#include "S47EventPlaces.h"
#include "S47Mission.h"
#include "S47MissionAlderete.h"
#include "S47MissionMine.h"
#include "S47EventScript.h"
#include "S47Visitors.h"
#include "S47FarmLights.h"
#include "S47FarmSite.h"
#include "S47HiveMark.h"
#include "S47FieldCamera.h"
#include "S47FieldRadio.h"
#include "S47Predecessor.h"
#include "S47Fx.h"
#include "S47FxPass.h"
#include "S47Flashlight.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Crosstalk.h"
#include "S47Cryptid.h"
#include "S47HiveAuthor.h"
#include "S47NightShape.h"
#include "S47Hive.h"
#include "S47Flow.h"
#include "S47Glimpses.h"
#include "S47Herd.h"
#include "S47Inter.h"
#include "S47Keys.h"
#include "S47Kit.h"
#include "S47Legs.h"
#include "S47Main.h"
#include "S47MessageQueue.h"
#include "S47Night.h"
#include "S47NightRhythm.h"
#include "S47Omen.h"
#include "S47OpenLand.h"
#include "S47Places.h"
#include "S47GearEdge.h"
#include "SS47FieldMap.h"
#include "S47LandPlaceFixes.h"
#include "S47Radio.h"
#include "S47Rhythm.h"
#include "S47Tension.h"
#include "S47SmallHints.h"
#include "S47WeekCase.h"
#include "S47WeekCasePost.h"
#include "S47RoadGlimpse.h"
#include "S47RoadAnchors.h"
#include "S47RoadTerrain.h"
#include "S47Seen.h"
#include "S47SoundExport.h"
#include "S47SkyVisitors.h"
#include "S47Taken.h"
#include "S47Three.h"
#include "S47Town.h"
#include "S47TownRemodel.h"
#include "S47TownLayer.h"
#include "S47TripoNew.h"
#include "S47Tripo1115.h"
#include "S47Truck.h"
#include "S47SaroSave.h"
#include "S47UI.h"
#include "S47Thoughts.h"
#include "S47Animals.h"
#include "S47Walker.h"
#include "S47Sneak.h"
#include "S47StrikeField.h"
#include "S47Weather.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47WorldLife.h"
#include "S47Story.h"
#include "S47Theme.h"
#include "S47TvProgramme.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Components/LocalFogVolumeComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CoreGlobals.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"
#include "S47Image.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "UObject/GarbageCollection.h"
#include "UObject/UObjectGlobals.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NiagaraComponent.h"
#include "S47PlasterCast.h"
#include "S47Unlocks.h"
#include "S47WeekCurve.h"
#include "S47Tape.h"
#include "S47CloseEncounter.h"
#include "S47Openings.h"
#include "S47FigureRig.h"
#include "S47NightLog.h"
#include "S47UfoClose.h"
#include "S47Gaze.h"
#include "S47CraftBody.h"
#include "Components/MaterialBillboardComponent.h"
#include "S47Atmos.h"

DECLARE_LOG_CATEGORY_EXTERN(LogS47Happen,Log,All);

// What is drawn for one kind in one area: built once and kept, shown and posed as the night needs it.
struct FS47Happenings::FProp
{
 FString Kind,Area,UseId;
 struct FPart{TWeakObjectPtr<UStaticMeshComponent> C;FVector At=FVector::ZeroVector,Size=FVector(1);double Yaw=0,Pitch=0,Roll=0;bool bHit=false;bool Glow=false;};
 TArray<FPart> Parts;
 struct FLamp{TWeakObjectPtr<UPointLightComponent> L;FVector At=FVector::ZeroVector;float Lumens=0;FLinearColor Base=FLinearColor::White;};
 TArray<FLamp> Lamps;
 double GlowK=1; // UFO-TWINKLE-20261110: the size factor now on the posed glow balls (PoseProp resets it with the pose)
 // A road glimpse's body: the truck's lights at its distance, on lighting channel 1 that only the body is on (FS47Happenings::FarBeam).
 TWeakObjectPtr<USpotLightComponent> FarBeam;
 // SCEN-READABLE-20261121: an added unlit pale over the body (FS47Happenings::PropSheen), made the first time it is asked for.
 TWeakObjectPtr<UMaterialInstanceDynamic> Sheen;float SheenNow=0;
 TArray<FS47Obj> Hits;
 // The dot in each big black eye, on a part whose mesh has its eyes measured (Zet, S47EyeGlint): children of that part, so that they
 // move and hide with it (ShowProp sets its children too).
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Glints;
 // PT-NORDIC-COSMIC-20261109: the Cosmic one's light on a part that is its body (S47TripoNew::AddCosmicGlow), stepped while shown.
 TArray<S47TripoNew::FCosmicGlow> Cosmic;
 // RIG-NORDIC-COSMIC-20261122: the Nordic's or the Cosmic one's own rig and clips over its static body (Parts[0], undrawn under it:
 // S47FigureRig.h), stepped while shown; null without them in this build (the static body drawn as before).
 TSharedPtr<FS47FigureRig> Rig;
 // UFO-BODIES-20261203 (s47.craft.Bodies): the lander's dark body over its three glow balls; made the first time it is shown with it 1
 TSharedPtr<FS47CraftBody> Craft;uint32 CraftSeed=0;
 // Its rig is not made yet: the prop was built with s47.alien.RigNordicCosmic 0 (nothing of the rig loaded for the static look), and
 // ShowProp makes it the first time the figure comes into view with it 1. Tried once.
 bool bRigLater=false;
 // D37-LAST-20261109: the dust devil's air (S47Hap::DevilPuff), real volumetric fog in place of stacked discs; posed and shown with it.
 TArray<TWeakObjectPtr<ULocalFogVolumeComponent>> Air;
 // D45-20261110: a ring's coals ("embers"): their three materials, each with its own glow and flicker (StepEmbers), and the smoke over
 // the nests, Tom's Cosmos smoke when this build has it (else Air holds the wisps' puffs, S47Hap::Wisp).
 struct FCoal{TWeakObjectPtr<UMaterialInstanceDynamic> Mat;FLinearColor Col=FLinearColor::Black;float Glow=0;double Phase=0;};
 TArray<FCoal> Coals;
 TArray<TWeakObjectPtr<UNiagaraComponent>> Smoke;
 // NIAGARA-PASS-20261116: the dust devil's turning dust (NS_S47_DustDevil, over its volumetric air), and for a figure's body the cold
 // rift it comes and goes by (NS_S47_Rift, fired by ShowProp). Empty without the assets: then the props are as they were.
 TWeakObjectPtr<UNiagaraComponent> Devil,Rift;
 FQuat Tilt=FQuat::Identity;
 FVector Foot=FVector::ZeroVector;double Yaw=0;bool bShown=false,bPosed=false;
 bool bRoom6Card=false; // M1-ROOM6SEEN: Parts[0] is room 6's glow card (set once where the prop is built; Room6Card poses it alone)
 bool bLife=false;      // FIGURE-LIFE-20261122: posed last by PoseLife (its breath in it): the next PoseProp poses it again from scratch
};



// Everything below keeps three's terms (metres, y up, z south) as the rest of the game does; road-local is the land's one frame
// (S47OpenLand), and a site is drawn in whichever area the player is in.
namespace S47Hap
{
 inline const TCHAR* const Cube=TEXT("/Engine/BasicShapes/Cube.Cube");
 inline const TCHAR* const Cyl=TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
 inline const TCHAR* const Ball=TEXT("/Engine/BasicShapes/Sphere.Sphere");
 inline const TCHAR* const Plane=TEXT("/Engine/BasicShapes/Plane.Plane");
 inline const TCHAR* const Cone=TEXT("/Engine/BasicShapes/Cone.Cone");
 inline const TCHAR* const BaseMaterial=TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
 inline const TCHAR* const CowBody=TEXT("/Game/Signal47/Art/Cows/SM_Cow_Alive_Body.SM_Cow_Alive_Body");
 inline const TCHAR* const CowHead=TEXT("/Game/Signal47/Art/Cows/SM_Cow_Alive_Head.SM_Cow_Alive_Head");
 // Tom's own Tripo models (TRIPO-NEW-20261108), not downloaded yet: each its one path here, and what stands in for it meanwhile.
 // Change a path when the model is in /Game/Licensed; nothing else has to move. A humorous one with neither skips itself.
 inline const TCHAR* const RvModel=TEXT("/Game/Licensed/TripoNew/SM_Tripo_Motorhome.SM_Tripo_Motorhome"); // stand-in: basic shapes (RvParts)
 inline const TCHAR* const ConvertibleModel=TEXT("/Game/Licensed/TripoNew/SM_Tripo_PinkConvertible.SM_Tripo_PinkConvertible");
 inline const TCHAR* const ConvertibleStandIn=TEXT("/Game/Free/Vehicles/el_alamo_78/StaticMeshes/el_alamo_78.el_alamo_78"); // painted pink
 inline const TCHAR* const SingerModel=TEXT("/Game/Licensed/TripoNew/SM_Tripo_Singer.SM_Tripo_Singer");
 inline const TCHAR* const SingerStandIn=TEXT("/Game/Licensed/TripoNPC/SM_Tripo_souvenir_man.SM_Tripo_souvenir_man"); // in white
 inline const TCHAR* const HairyModel=TEXT("/Game/Licensed/TripoNew/SM_Tripo_Bigfoot.SM_Tripo_Bigfoot");
 // N1110 (SOUNDSCAPE): the eyes and the figure wait this long after the night's sound stops (the script's silence beat), so the quiet comes first.
 constexpr double SilenceLead=3.;
 inline const TCHAR* const HairyStandIn=TEXT("/Game/Licensed/TripoNPC/SM_Tripo_shadow_man.SM_Tripo_shadow_man"); // brown, a head taller
 inline const TCHAR* const ZetModel=TEXT("/Game/Licensed/TripoNew/SM_Tripo_Zet.SM_Tripo_Zet"); // stand-in: basic shapes (ZetParts)
 // Standing, in one muted tone in the headlights (the radio woman sits, so she would not do).
 inline const TCHAR* const HitcherModel=TEXT("/Game/Licensed/TripoNPC/SM_Tripo_waitress.SM_Tripo_waitress");
 inline const TCHAR* const DriverModel=TEXT("/Game/Licensed/TripoNPC/SM_Tripo_patron.SM_Tripo_patron");
 inline const TCHAR* const RigModel=TEXT("/Game/Licensed/TripoFleet/heavy_truck/SM_TripoFleet_HeavyTruck.SM_TripoFleet_HeavyTruck");
 inline const TCHAR* const RigStandIn=TEXT("/Game/Free/Vehicles/muteki_taiga/StaticMeshes/muteki_taiga.muteki_taiga");

 bool Exists(const TCHAR* Path);
 const TCHAR* Either(const TCHAR* Own,const TCHAR* StandIn);
 double HourOf(double Clock);
 // Due: from its hour until it is gone, and never after six. Stale: in the night's own hours, an hour past its time.
 bool DueAt(double H,double From,double Until);
 // TOM-1127-22: a spine row never met, pencilled missed at its place (FS47Happenings::MissSpineRow; its Variant the map's word).
 inline const TCHAR* const SpineMissKind=TEXT("spinemiss");
 const TCHAR* SpineLeadId(int32 Night);
 bool StaleAt(double H,double From);
 FString ClockText(double Clock);
 FString Compass(double Az);
 uint32 SaltOf(const FString& Id);
 // Where the player is, as an event asks for it (FS47Happenings::SituationNow, NeedMask).
 constexpr uint32 NeedDrive=1,NeedFoot=2,NeedIndoors=4,NeedSaro=8,NeedTown=16,NeedMotel=32,NeedSmall=64;
 // Near: it happens at the player, seen or heard where they stand (the reserve between 23 and 01 takes only these).
 constexpr uint32 NeedNear=128;
 // ANYWHERE-20261108: Dale can be heard on the walkie in hand (not at the wheel, where the CB is): a call from out there reaches the
 // player on foot through him (CallNow).
 constexpr uint32 NeedWalkie=256;
 // Near enough to the player to count as near them, metres (the tally, and the reserve's "something near").
 constexpr double NearByM=400;
 // LEAD-FELT-20261110: a pointed lead (a slip printed toward it) is there to be reached. A landing's own 36 s, and how long one a slip
 // pointed at sits lit on the ground after it, by its distance from SARO: a minute and a half to get out to the truck, then ten metres
 // a second across the land (night 6, 9 November: 36 s at the Alderete barn, 434 m off, and nobody saw it).
 constexpr double LandingLen=36,LeadEarlyM=600;
 double LeadSit(double SaroM);
 // Sitting, it goes as the player comes up to it: far off before midnight (a light out there, nothing more), nearer only later.
 double LeadSitGone(ES47Allowed Tier);
 // Out near its place (not sitting in the station), the player need not wait for its drawn hour: its own hours still hold (the rhythm).
 bool LeadEarly(double AwayM,bool bInSaro,double HourOfNight);
 // Too near its place: put out along the line from the player through it, past the least distance its kind keeps. Still out by that
 // place and never on top of the player, instead of drawn somewhere else (as it was: the slip then pointed at nothing).
 FVector2D LeadOut(const FVector2D& Player,const FVector2D& Place,const FVector2D& Saro,double MinM,double Way=1.);
 // LEAD-FIX-20261110: hours of the night since the clock last counted, while a pointed landing sits and holds a draw back (none at
 // the first count; a minute of the night at most at once, so a skip or a sleep is not counted as held).
 double SitHold(double LastClock,double ClockNow);
 // What does not hold the ground: lasting things out on the land, the clock, a word on the radio.
 bool Background(const FString& Id);
 // The site each lasting one leaves behind it.
 const TCHAR* SiteKindOf(const FString& Id);
 // A bearing in whole degrees, 0 to 359, that never reads as Story's number (47, 147 ...): a degree on is as good a bearing.
 inline constexpr double FreshClearM=4.; // HIVE-NEXT-20261203: a landing sets down on the fresh marks only with this much clear round them
 double Bearing(double Az);
 // FIX10-9 (→ M3): the figure on the rise seen from inside SARO: its way as the record says it, with the bearing from the station, so
 // that the line on the map and the words agree ("east-southeast, about 110 degrees from SARO").
 FString PaneWay(const FString& Way,double Az);
 // Seconds it stands there once seen through the glass, before it is gone (a long look, never the two minutes it waits unseen).
 constexpr double PaneWatchS=20;
 constexpr uint32 Bit(ES47PlaceTrait T){return uint32(T);}
 // ANYWHERE-20261108: what a landing asks of the shared place list: open ground or a dry wash, never in town, at SARO, indoors, on
 // the array or where people live; nearer as the weeks go (NearK). One need for the dusk lead (DrawLead) and the landing itself.
 FS47PlaceNeed LandingNeed(double NearK,bool bForced=false);
 // ANYWHERE-20261108: how a call from out on the land reaches the player tonight. Cb: a stranger's own words on the CB under the dash
 // (only sitting in the truck, CB-TRUCK-20261109); Walkie: Dale passing the gist on over the walkie in hand (CB-WALKIE-20261108);
 // None: it is not heard tonight (what nobody heard of is talked of the next evening, StepSites).
 enum class ECallBy:uint8{None,Cb,Walkie};
 constexpr ECallBy CallBy(bool bCbAtHand,bool bWalkieOwned){return bCbAtHand?ECallBy::Cb:bWalkieOwned?ECallBy::Walkie:ECallBy::None;}
 // One generation of calls a session (FS47Happenings::HeardHook): a call heard after a Continue or a new game is let go.
 uint32 NextCallGen();
 // What the stores and the land call them in the log: never a name, never Story's far side.
 inline const TCHAR* const FarSide[]={TEXT("forty-seven"),TEXT("forty seven"),TEXT("47"),TEXT("tomas"),TEXT("tomás"),TEXT("silhouette"),TEXT("cable"),TEXT("kinski"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("8.15"),TEXT("the event"),TEXT("elvis"),TEXT("bigfoot"),TEXT("sasquatch"),TEXT("heisenberg"),TEXT("cadillac"),TEXT("thermos"),TEXT("cut clean"),TEXT("cleanly cut"),TEXT("this records")};
// As whole words: a name of Story's (Magdalena is a town), makes and brands nobody here names, and British spelling in an American 1986.
inline const TCHAR* const NotSaid[]={TEXT("dale"),TEXT("chevy"),TEXT("chevrolet"),TEXT("ford"),TEXT("dodge"),TEXT("gmc"),TEXT("jeep"),TEXT("winnebago"),TEXT("coke"),TEXT("pepsi"),TEXT("tyre"),TEXT("tyres"),TEXT("windscreen"),TEXT("grey"),TEXT("programme"),TEXT("colour")};
bool WholeWord(const FString& L,const TCHAR* W);
bool Clean(const FString& Text);
// What may carry on after a Continue: it stands where it stood and needs nothing else of the world. The rest can be drawn again.
bool Resumable(const FString& Id,const FString& Variant);
// The records the night's events keep, by the start of their keys (FS47Happenings::IsNightFinding). Pay is not among them (humour's notes now are, M1-REACH).
inline const TCHAR* const NightKeys[]={TEXT("cattle_ring_d"),TEXT("car_dies_d"),TEXT("clock_ahead_d"),TEXT("cb_echo_d"),TEXT("cb_empty_d"),TEXT("cb_wrong_d"),TEXT("landing_seen_d"),TEXT("landing_logged_d"),TEXT("hitcher_d"),TEXT("rv_d"),
 TEXT("carcass_d"),TEXT("house_lit_d"),TEXT("horizon_figure_d"),TEXT("cinema_film_d"),TEXT("room6_tv_d"),TEXT("blackout_d"),TEXT("array_burst_d"),TEXT("hood_warm_d"),TEXT("truck_tracks_d"),
 TEXT("animals_flee_d"),TEXT("car_light_d"),TEXT("dust_devil_d"),TEXT("missing_d"),TEXT("dogs_hush_d"),TEXT("phone_empty_d"),TEXT("geiger_landing_"),TEXT("geiger_trace_"),TEXT("geiger_sample_"),
 TEXT("figure_near_d"),TEXT("lights_trace_bignight_d"),TEXT("big_felt_d"),TEXT("road_glimpse_d"),TEXT("road_tracks_d"),
 TEXT("eyes_window_d"),TEXT("beam_figure_d"),TEXT("dish_lights_d"), // N1110 (N1110-3): the camera moments' findings
 TEXT("windmill_knock_d"),TEXT("school_swing_d"),TEXT("mine_knock_d"),TEXT("bay_door_d"),TEXT("cemetery_lamp_d"),TEXT("shack_lamp_d"),TEXT("road_flare_d"),TEXT("cairn_stones_d"),TEXT("trough_birds_d"), // NIGHT31-PLACES-20261114
 TEXT("arcade_wakes_d"), // ARCADE-WAKES-20261122: the cabinet outside the diner (S47ArcadeWakes::KeyPrefix)
 TEXT("drive_out_d"), // PHOTO-LOOP-20261122: the two lights by a far gate, seen (S47PhotoLoop::RecordKey; its call's note is no night record)
 TEXT("reply_d"),TEXT("lights_back_d"),TEXT("walkie_back_d"), // (WALKIE-CE5-20261118: channel 3's answer) CLOSE-ENCOUNTERS-20261118: CE-5, an answer to the player's own signal (S47CloseEncounter.h)
 TEXT("answer_d"), // LOOP-3-20261109: the answer on the monitor channel (S47Answer) is a night record of OUT ON THE LAND too
 // M1-REACH-20261121: humour's notes (each of its own kind) and the AM caller's are night records too: a note at OPS, a kind for the week's count
 TEXT("humor_car_d"),TEXT("humor_singer_d"),TEXT("humor_crossing_d"),TEXT("humor_pump_d"),TEXT("am_caller_d")};
// M1-REACH-20261121: the keys that are night records only with s47.m1.Reach.
bool ReachKey(const TCHAR* K);
// What a line may not say (the text critic, 8 November): the answer for the player, and the motifs another system owns. One line.
inline const TCHAR* const Concludes[]={TEXT("nobody in it"),TEXT("nobody lives there"),TEXT("nobody with it"),TEXT("it had it right"),TEXT("seemed embarrassed"),TEXT("nothing behind the station"),TEXT("looks like your handwriting"),TEXT("the way the lights came down"),TEXT("as if a film were running"),TEXT("does not seem to have heard"),TEXT("nothing out there for anyone")};
bool Concluding(const FString& Text);

 // A piece of something drawn: three's terms from the thing's own foot, before its yaw. Size: metres for the basic shapes, a scale for
 // a model. Colour 0 keeps a model's own materials.
 struct FPiece{const TCHAR* Mesh;FVector At;FVector Size;double Yaw,Pitch,Roll;uint32 Colour;float Glow;bool bHit;};
 struct FLampDef{FVector At;uint32 Colour;float Lumens;float Radius;};
 // SHADE-NEW-20261203: the shade's one part, for the shade prop and the shadow crossing alike (Prop): the old figure painted near
 // black as before, Tom's V2 in its own matte charcoal (Colour 0 keeps the mesh's material).
 constexpr uint32 OldShadePaint=0x0c0c0eu;
 FPiece ShadePiece(const TCHAR* Path);

 // Seven head standing close in a ring, every one facing -z (the herd's own way round: S47Herd, yaw 0 faces -z).
 TArray<FPiece> CattleParts();
 // Scorched ground about nine yards across, four marks pressed into it, dead beetles and a lizard inside, and the brush burnt brown.
 TArray<FPiece> RingParts();
 // An old camper from basic shapes until Tom's model is in: cream with a brown stripe, its windows lit from inside.
 TArray<FPiece> RvParts();
 // A small gray man in a short-sleeved shirt and a hat, from basic shapes until Tom's Zet is in.
 TArray<FPiece> ZetParts();
 TArray<FPiece> HandsetParts();
 // Unease (URO.md): what a few of them need drawn. Basic shapes; nothing here is a reward or a thing to use.
 TArray<FPiece> ChairParts();
 TArray<FPiece> StareParts();
 // A coyote on its side in the lane.
 TArray<FPiece> CarcassParts();
 // SCEN-CATTLEGUARD-20261121: two coyotes at a run, one behind the other (forward +z), and a fence post with a pale strand caught low
 // on its wire.
 TArray<FPiece> CoyoteParts();
 TArray<FPiece> StrandParts();
 // SCEN-SCHOOLYARD-20261121: the schoolyard's own drawn things. Chalk on the asphalt: four figures holding hands, the heads too big with two dark
 // ovals for eyes, a swing drawn beside them with nobody in it, a sun. Flat on the ground (the pieces .008 m thick, a faint glow so that the chalk
 // reads in the yard lamp's light); local +z toward the viewer.
 TArray<FPiece> YardChalkParts();
 // Small bare prints in sand: a sole and four long toes, in a ring round the middle, going in (FS47SchoolYard::PrintAt).
 TArray<FPiece> YardPrintParts();
 // The seat in the middle of the three, hung from the top bar: the foot is the bar (2.47 m up), the chains and the seat below it.
 TArray<FPiece> YardSwingParts();
 // The school bell: the foot is where it hangs from the post's arm; the bell, its lip, its clapper.
 TArray<FPiece> YardBellParts();
 // The bell's post, at the school's steps: the foot is the ground, the arm out to the bell.
 TArray<FPiece> YardBellPostParts();
 // The yard lamp: a pole with a cobra head, a hot bulb in it (the light itself is the prop's lamp).
 TArray<FPiece> YardLampParts();
 // A lit window far off: warm glass in a dark frame.
 TArray<FPiece> WindowParts();
 // The rest of the 31: what a few of them need drawn.
 TArray<FPiece> PhoneParts();
 // A cow on her side in a ring of flattened grass.
 TArray<FPiece> DeadCowParts();
 // PLAYTEST-D74-20261115 (Tom, d74: «en liten klynge med prikker flygende forbi beina mine»): twelve brown balls in a grid, gliding
 // flat over the ground at 11 m/s past the player's shins, read as dots flying. No hare or rabbit model is in the game (S47Animals has
 // the coyote, the dog and the quail; Content and ~/Assets/signal47-free none), so three jackrabbits drawn as such: a long body and a
 // haunch, a head, the long ears laid back, the pale scut, apart and staggered, each bounding on its own beat (HareHop) a body length
 // up, landing with a soft thump. Forward is +z (PoseProp's yaw).
 constexpr int32 HarePieces=7,Hares=3;
 constexpr double HareRate=3.1,HareLift=.34,HareSpeed=9.;
 TArray<FPiece> RabbitParts();
 // Pure: hare H's height off the ground (m) and its body's tilt at Age, and whether it came down between Prev and Age.
 double HarePhase(double Age,int32 H);
 double HareHop(double Age,int32 H);
 double HareTilt(double Age,int32 H);
 bool HareLanded(double Prev,double Age,int32 H);
 // Dust turning in a column, wider going up. D37-LAST-20261109 (Tom, d37 23:16, "jalla lys"): nine flat beige discs stacked one over
 // another read at night as a tower of lit stripes over the horizon. No meshes now: the dust is the engine's own volumetric air (local
 // fog volumes, DevilAir), soft-edged spheres that overlap into one funnel, lit only by what lights the land (moon, sky, a lamp) and
 // dark against the stars. Each: three's metres from the foot (centre), its radius across and its half height.
 struct FDevilPuff{FVector At;double R,H;};
 constexpr int32 DevilPuffs=4;
 FDevilPuff DevilPuff(int32 I,double Turn);
 TArray<FPiece> DevilParts();
 // NIAGARA-PASS-20261116: the props that are a figure's body (the shade's stand-in and the glimpse bodies), the ones a rift is for.
 bool IsFigureBody(const FString& Kind);
 // D45-20261110 (Tom, d45: "scorched rings must look real: a little smoke, a little crackle, embers on the ground"). What a landing
 // leaves burning at its ring's edge, where the brush stood (RingParts' dry clumps): coals in three nests and a few strays on the burnt
 // band, thin smoke going up from the nests a while, a quiet crackle close to. All of it from the hour it came down (the site's Until
 // is that hour and RingLastS), so a ring found at once smokes and one found next noon is cold.
 constexpr double RingLastS=3*86400.;
 constexpr int32 EmberNests=3,WispPuffs=3;
 // The nests: three of RingParts' brush clumps (I = 0, 2, 4 there), at the foot of each, in three's metres from the ring's foot.
 FVector EmberNest(int32 I);
 // The coals: deep red, orange and a few bright ones (three materials, each glowing and fading on its own: FS47Happenings::StepEmbers).
 inline const uint32 EmberDull=0x7a1a06,EmberWarm=0xc84a12,EmberBright=0xff8a2a;
 TArray<FPiece> EmberParts();
 // How hot the coals are, seconds after it came down: glowing the first twenty minutes, fading over the hours after, gone by seven.
 double EmberHeat(double AfterS);
 // Smoke the first half hour, thinning to nothing by three hours.
 double SmokeOf(double AfterS);
 // One puff of a wisp from nest I at time T: it rises from the coals, widens, leans off with the night air and is gone at the top, so
 // that a wisp is a thread of small soft puffs, never a column. Three's metres from the ring's foot; R across, H its half height (as
 // the dust devil's air, a local fog volume five metres across at scale one); Ext its density, 0 at the bottom and the top.
 struct FWisp{FVector At;double R,H;float Ext;};
 FWisp Wisp(int32 I,int32 J,double T,double Smoke);
 // Tom's Cosmos smoke (his "VFX Smoke" pack, copied in at its own package paths by Tools/cosmossmoke as the Fab packs are, and kept out of
 // Git): its chimney smoke, small, at each nest. Without it (or with -S47CosmosSmokeOff) the wisps are the engine's own volumetric air,
 // as the dust devil is.
 inline const TCHAR* const CosmosSmoke=TEXT("/Game/Rocket/NS1_Smoke/NS_NS1_Smoke_Chimney.NS_NS1_Smoke_Chimney");
 constexpr double CosmosSmokeScale=.12;
 // D45-20261110 (Tom, d45: "the Geiger counter needs a more real Geiger sound"). A Geiger-Muller counter: every count is one sharp
 // tick, the tube's pulse of a few microseconds made into a click by the counter's little speaker, and the counts come when they come
 // (a Poisson process: no beat, bunched and then gaps), the odd one at background, a rattle over burnt ground, a hiss where it pegs.
 // Counts a second at a dose: under one at background, a few as the dial comes up, about two hundred pegged, more in the middle.
 double GeigerCps(float Dose);
 // How many counts fall in a step that expects Lambda of them (U: a uniform draw in [0,1)). Each count of a Poisson process, whatever
 // the rate is, is as likely at any moment as at any other: so many in the step, each at a uniform time within it.
 int32 PoissonCount(double Lambda,TFunctionRef<double()> U);
 // Above this many a second the counts are no longer played one by one: the rest is the loop of a dense train of them (gmroar).
 constexpr double GmSingleTop=40,GmRoarCps=300,GmMeterTau=1.5;
 inline const TCHAR* const GmRoarKey=TEXT("hapGeigerRoar");
 // A count played on the effects bus as the old beep was (US47Audio::Beep), past the tape's microphone (US47Audio::Tap): two hundred
 // a second would fill a tape's list of what it heard and leave no room for what it was there for.
 void GmPlay(US47Audio* A,const FString& Key,float Gain,float Rate,double When);
 // One count into S from sample From (wrapping round the end when bWrap, for a loop): the tube's pulse, a quarter of a millisecond,
 // then the speaker's cone ringing high for a moment and the case under it a little lower. Thirty milliseconds, nearly all of it in
 // the first two: a tick, not a tone.
 void GmCount(TArray<float>& S,int32 From,float Hz,FRandomStream& Rng,double Amp,bool bWrap);
 // Small bare prints in a ring round the truck, stopping.
 TArray<FPiece> TrackParts();
 // GLIMPSE-ROAD-20261109: what crossed the road far ahead leaves prints going off the far shoulder into the brush, along +z from the
 // edge: the tall one's long and narrow, a long stride apart; the low one's small and round, in fours, close together.
 TArray<FPiece> RoadTrackParts(bool bLow);
 // The figure on the rise or on foot: the shade as before, or Tom's Nordic or Cosmic (its Variant, S47RoadGlimpse::FigureFor).
 FString ShadeKind(const FString& Body);
 inline const TCHAR* const PickupModel=TEXT("/Game/Free/Vehicles/pickup_c10_1966/StaticMeshes/pickup_c10_1966.pickup_c10_1966");
 inline const TCHAR* const DarkCarModel=TEXT("/Game/Free/Vehicles/fairheaven_lt80/StaticMeshes/fairheaven_lt80.fairheaven_lt80");
 struct FUneaseDef{const TCHAR* Id;const TCHAR* Title;};
 // In URO.md's order: its number is the index plus one.
 inline const FUneaseDef UneaseDefs[]={
  {TEXT("car_alarm"),TEXT("The truck's alarm goes off")},{TEXT("knock"),TEXT("Three knocks on the door")},{TEXT("name"),TEXT("Your name, behind you")},
  {TEXT("steps"),TEXT("Steps that stop when you stop")},{TEXT("dog_cut"),TEXT("A dog cut off mid-bark")},{TEXT("tap"),TEXT("A tap running")},
  {TEXT("radio_song"),TEXT("The radio finds an old song")},{TEXT("phone_breath"),TEXT("The phone, and breathing")},{TEXT("child"),TEXT("Something like a laugh, far out")},
  {TEXT("hum_stops"),TEXT("The hum stops")},{TEXT("window_out"),TEXT("A far window goes dark")},{TEXT("chair"),TEXT("A chair has moved")},
  {TEXT("car_door"),TEXT("The truck's cab is lit when you come back")},{TEXT("shadow_door"),TEXT("A shadow under the door")},{TEXT("handprint"),TEXT("A handprint inside the windshield")},
  {TEXT("lamp_spot"),TEXT("The lamp flickers at one spot")},{TEXT("clock_stops"),TEXT("The wall clock stands still")},{TEXT("photo_figure"),TEXT("A figure on the next photograph")},
  {TEXT("mirror"),TEXT("The mirror, a moment early")},{TEXT("note"),TEXT("A note in your own hand")},{TEXT("stare"),TEXT("Cattle stand and look at SARO")},
  {TEXT("roadkill"),TEXT("A dead animal on the road, then not")},{TEXT("lamps_out"),TEXT("Caliche's lamps go out one by one")},{TEXT("dark_car"),TEXT("A car without lights behind you")},
  {TEXT("birds"),TEXT("All the birds go up at once")},
 };
 // UNEASE-WARN-20261117: which unease may go ahead of which real event (UneaseDefs' index, -1 none), tried in this order where the
 // player is, so that one of them can be had there (FloorUneaseWhere). Not the animals' own seven seconds (S47AnimalWarn) nor the big
 // night's chain: this comes ten to twenty-five minutes ahead, and only now and then.
 struct FUneaseWarnRow{const TCHAR* Event;int32 Pieces[2];};
 inline const FUneaseWarnRow UneaseWarnRows[]={
  {TEXT("figure_near"),{4,3}},     // something on foot comes near: a dog far off cut off mid-bark; the steps that stop when you stop
  {TEXT("car_light"),{0,6}},       // the light over the truck: its own alarm where it stands; in the cab, the radio finds an old song
  {TEXT("hitchhiker"),{6,-1}},     // the woman by the road: the cab's radio finds an old song, and goes back
  {TEXT("cb_echo"),{6,-1}},        // the voice that says back what you did on the CB: the set wanders to a song first
  {TEXT("cb_stranded"),{7,6}},     // the stuck driver on the CB or Dale's walkie: SARO's phone with only breathing; in the cab, the radio
  {TEXT("eyes_window"),{1,13}},    // the eyes at SARO's window: three knocks and nobody there; a shadow under the door
  {TEXT("dish_lights"),{9,5}},     // the lights over the dishes: SARO's hum stops and the quiet is louder; a tap running in the building
  {TEXT("landing"),{24,9}},        // a landing: all the birds go up at once out there; under a roof, the hum stops
  {TEXT("horizon_figure"),{8,-1}}, // the figure on the rise: something like a laugh far out, where no farm is
 };
 // NIGHT31-PLACES-20261114: eight stones laid on the ground in a ring round the cairn, evenly, each a little different; and fourteen small
 // birds dead round the trough, on their backs, a wing out on some. Both from the thing's own middle, flat on the ground.
 TArray<FPiece> CairnRingParts();
 // SCEN-CE5-20261121: eight head in a ring about nine metres across... nine metres out, every head to the middle (where the player
 // is); twenty-two long narrow prints going round two and a half metres out, each a dark print in a paler scuff; a ring pressed in the
 // dust where somebody stood.
 TArray<FPiece> ExCattleParts();
 TArray<FPiece> ExPrintParts();
 TArray<FPiece> ExRingParts();
 TArray<FPiece> DeadBirdParts();
 // PHOTO-LOOP-20261122 (S47DriveOut.cpp, s47.photo.DriveOut): the harmless thing out by a far gate. A pickup and the slatted stock trailer
 // it backs, of basic shapes (local +z the pickup's nose, the trailer's tail at z -7.3): its headlamps, and the two red lamps the caller saw.
 TArray<FPiece> DriveOutRigParts();
 // PLAY-1126-08 (s47.events.CattleRig2, S47PhotoLoop.h): the same rig of real models. The 1966 C10 pickup (Free/Vehicles, CC BY 4.0,
 // Raphael Baget, in the credits) and the farm's own sixteen-foot stock trailer (Lived/Farmyard, ArtSource/Lived/farmyard/yard_props.py:
 // its tongue to its +x, its gate at x -2.45), on the pickup's ball; both turned so that the nose is the prop's +z, and placed so that the
 // trailer's tail is where the drawn one's was (z -7.3): the gate, the far lamps, the far points and the sounds keep their places.
 // The C10 as imported has its nose to its -x (Tools/sarofleet/design.py: «Prepared C10 has nose -X»); the trailer's tongue is its +x.
 inline const TCHAR* const StockTrailerModel=TEXT("/Game/Lived/Farmyard/SM_Yard_StockTrailer.SM_Yard_StockTrailer");
 constexpr double Rig2PickupZ=S47PhotoLoop::Rig2PickupZ,Rig2TrailerZ=-4.85,Rig2PickupYaw=HALF_PI,Rig2TrailerYaw=-HALF_PI;
 TArray<FPiece> DriveOutRig2Parts();
 // The pipe gate it backs up to (local x across it), its two posts, and the wire of the fence running off either side to the next post.
 TArray<FPiece> DriveOutGateParts();
 // M7, the big night (S47BigNight.cpp). A column of pale light some nine hundred metres high, a brighter core in it, and the ground
 // lit white where it stands; the parts are placed from its foot so that it grows up off the land as its height is scaled.
 TArray<FPiece> BigColumnParts();
 // A dozen small lights close together, at uneven heights, that rise as one.
 TArray<FPiece> BigRiseParts();
 // What it leaves. Glassed ground: a dark disc gone to glass in a ring of pale ash, and small bare prints round it twice and off.
 TArray<FPiece> BigMarkColumn();
 // The furrow: burnt along its bottom, a lip of thrown caliche either side, deepest at its end with nothing there, the brush laid flat.
 // IMPACT-SITE-20261117 (Tom: two tan capsules and flat ovals on a black disc read as a placeholder): the lips, the laid brush, the
 // rim, the scorch and the heat are S47ImpactSite's now, laid on the ground under themselves. Left here: the hollow's floor (the part
 // E finds) and the burnt line along the furrow's bottom, both under the scorch, so that the camera's subject is as long as it was.
 TArray<FPiece> BigMarkFall();
 // Stones turned over: a ring of them dark side up round a middle swept bare, and cattle tracks running out of it every way.
 TArray<FPiece> BigMarkRise();
 // The passing over the truck, and the lights that come down: lamps, each with its own point light.
 TArray<FPiece> GlowParts(double Size,int32 Count,double Spread,uint32 Colour,float Glow);
}


namespace S47Hap
{
 // Sounds the recordings lack, made once from a fixed seed (FS47Happenings::Synth): a whisper of two breaths, a thin far laugh, a flock
 // of wings going up, a two-note truck alarm. Mono, -1 to 1. Each is meant to be heard, not explained.
 struct FReso
 {
  // A two-pole resonator: one formant.
  double A1=0,A2=0,G=0,Y1=0,Y2=0;
  void Set(double Freq,double Width,double Hz){const double Pole=FMath::Exp(-UE_DOUBLE_PI*Width/Hz);A1=2*Pole*FMath::Cos(2*UE_DOUBLE_PI*Freq/Hz);A2=-Pole*Pole;G=1-Pole;}
  double Step(double X){const double Y=G*X+A1*Y1+A2*Y2;Y2=Y1;Y1=Y;return Y;}
 };
 void Normalise(TArray<float>& S,float Peak);
 TArray<float> Make(const FString& Name,float Hz);
}


// CRIT6-20261109: what a happening pays from the field (the pickup's reward, the geiger jar, the stuck rig) goes under the week's cap
// (FS47FreeformSession::EarnSide), and what is said says what came of it: the same words as the photo credit, the souvenir copies,
// 1420's tips and the sky-watch van.
namespace S47HapPay
{
 // Empty when it was paid in full.
 FString Short(int32 Paid,int32 Offered,const TCHAR* What);
 FString ReportCb(int32 Paid,const FString& Named);
 FString ReportFound(int32 Paid,const FString& Title);
 FString JarFound(int32 Paid,const FString& Title);
 FString JarToast(int32 Paid);
 // The start of the stuck rig's page; the lead that follows starts "says ...".
 FString RigPaid(int32 Paid);
 FString RigFound(int32 Paid,const FString& Title);
}
// TOM-BURST-20261117 (Tom, d98: «ARRAY / ... On your map (M).», the map opened twice, nothing to be seen): the burst's place was only a
// small pencil pin and a pale wedge; the sheet opens on the player and frames only a red circle (SS47FieldMap::Construct), and a pin
// off the sheet has no arrow toward it. So whatever the toast promises is a red circle too, round the place, until the noon after:
// framed on the next opening, an arrow at the edge when off it, ticked once its mark is found. Its middle is a step toward SARO, so
// that the place's own question mark is not under the circle's. Pure: false (nothing drawn) outside [At, the noon after) or off the land.
bool S47HapBurstCircle(double SaroX,double SaroZ,double X,double Z,int32 Night,double At,double Now,bool bDone,S47FieldMap::FSlipCircle& Out,double DoneAt=-1);
// MILITARY-20261108: the morning after, they got to a landing's ring first and went over the ground (S47Visitors::Cleared).
bool S47HapRakedSite(const US47Main* M,const FString& Place,int32 Night);

// UFO-BODIES-20261203 (s47.craft.Bodies 1): the lander (the landing, and the craft lights over the car, the dish and the echo that use it)
// carries a dark body over its glow balls: the prop's own Foot and Yaw, so its path, timing and sight points are as before. 0: never made.
namespace S47HapCraft
{
 template<class TProp> void Pose(TProp& P,AS47Web* W,double Seconds)
 {
  if(P.Kind!=TEXT("lander"))return;
  if(!P.bShown||!P.bPosed||!S47CraftBody::On()){if(P.Craft)P.Craft->Hide();return;}
  if(!P.Craft)P.Craft=MakeShared<FS47CraftBody>();
  FS47CraftBody::FFrame F;
  F.CentreUE=S47Three::ToUE(P.Foot);F.ForwardUE=S47Three::DirToUE(S47Three::Euler(0,P.Yaw,0).RotateVector(FVector(0,0,-1)));
  F.SizeM=26;F.Seconds=Seconds;F.Lamp=FLinearColor(1.f,.78f,.5f);
  // its three glow balls as posed (their size with the twinkle's): each under the belly by ClearM or outside the footprint
  for(const auto& Pt:P.Parts)if(Pt.Glow)if(const UStaticMeshComponent* C=Pt.C.Get())F.Lights.Add(FVector4(C->GetComponentLocation(),C->GetComponentScale().GetMax()*50.));
  if(F.Lights.IsEmpty()){F.LiftK=.5;F.LiftM=8;}
  P.Craft->Show(W,P.CraftSeed,F);
 }
}

namespace S47HapOmen
{
 // M2: a forewarning goes through the one owner of the night's signs (FS47Omen::Post), so that the crickets, the animals and the gear
 // answer it as they answer everything else, and each may miss it. Out at Dist metres (in a random way, or at the place given): near
 // enough for the night to go quiet (FS47Soundscape::HushReach), too far for the lamp or the player's strain to feel it yet.
 void Forewarn(US47Main* M,const FString& Id,const FVector& Eye,const FVector* At,double Dist,double Severity,double Seconds);
}

namespace S47HapFloor
{
 // Where (all of these bits of SituationNow) and whether it is heard or felt at the player as it starts (Noticed at once in
 // StartEvent: the truck's electrics, the dogs, the rabbits past, the lamps, the phone, the radio and the CB). Never a danger, the
 // camera moments' scares (eyes at the window, the figure in the beam), humour or the crossing ahead, nor what stands kilometres off.
 struct FFit{const TCHAR* Id;uint32 Where;bool bHeard;bool bReach=false;}; // bReach: only with s47.m1.Reach (M1-REACH-20261121)
 inline const FFit Fits[]={
  {TEXT("car_dies"),S47Hap::NeedDrive,true},{TEXT("cb_stranded"),S47Hap::NeedDrive,true},
  // ANYWHERE-20261108: the stuck driver through Dale on the walkie in hand, on foot or under a roof: not heard at the player as it
  // starts (Dale may be busy and the call wait), so offered after what is.
  {TEXT("cb_stranded"),S47Hap::NeedWalkie,false},
  // M1-FLOOR-20261113: the county's word on the missing man, on the CB in the seat or from Dale over the walkie at SARO (its own
  // gate: nothing to hear it on, no call). The tour's nights 7 and 15: in the truck after four, the CB's stranded driver was past his
  // hours and the passing needs speed, and nothing else the floor had could be heard in a cab.
  {TEXT("missing_person"),S47Hap::NeedDrive,true},{TEXT("missing_person"),S47Hap::NeedSaro,true},
  {TEXT("array_burst"),S47Hap::NeedSaro|S47Hap::NeedIndoors,true},
  {TEXT("animals_flee"),S47Hap::NeedFoot,true},{TEXT("dogs_hush"),S47Hap::NeedFoot,true},
  {TEXT("town_blackout"),S47Hap::NeedTown,true},{TEXT("phone_empty"),S47Hap::NeedTown,true},
  {TEXT("horizon_figure"),S47Hap::NeedFoot,false},{TEXT("horizon_figure"),S47Hap::NeedSaro|S47Hap::NeedIndoors,false},
  {TEXT("cattle_ring"),S47Hap::NeedFoot,false},{TEXT("dish_lights"),S47Hap::NeedSaro,false},
  {TEXT("cinema_film"),S47Hap::NeedTown,false},{TEXT("room6_tv"),S47Hap::NeedMotel,false},
  // NIGHT31-PLACES-20261114: the gas station's bay door going up, heard in Caliche's street (its hours run to three); the knocking in
  // the old mine, heard on foot out there.
  {TEXT("bay_door"),S47Hap::NeedTown,true},{TEXT("mine_knock"),S47Hap::NeedFoot,true},
  // M1-REACH-20261121 (the audit's gap 3: Caliche after three in weeks 1 to 3): the swings at the school, heard in the street.
  {TEXT("school_swing"),S47Hap::NeedTown,true,true},
 };
 // FLOOR-DANGER-20261117: the dangers a night that leans so may have as its floor, each met at the player as it starts (StartEvent's
 // own conditions): the light over the cab (in the truck), the woman on the shoulder ahead (on the highway at speed), the voice
 // on the CB (in the seat, only once it is armed), the figure on the open ground (out on foot).
 inline const FFit DangerFits[]={
  {TEXT("car_light"),S47Hap::NeedDrive,true},{TEXT("hitchhiker"),S47Hap::NeedDrive,false},
  {TEXT("cb_echo"),S47Hap::NeedDrive,true},{TEXT("figure_near"),S47Hap::NeedFoot,false},
 };
}


// ---------------------------------------------------------------- the rest of NATTHENDELSER-31
// 2 dogs, 6 a phone in an empty building, 10 a carcass, 12 a lit window in an empty house, 14 a figure on the rise, 15 the cinema,
// 16 room 6, 17 Caliche's lights, 18 the array's burst, 19 the caller on 1420, 20 the warm hood, 21 tracks round the truck,
// 22 animals running, 24 a light over the truck (a danger), 25 a dust devil, 26 the missing man. Each leaves a record or a lead.
namespace S47HapTiers
{
 // TIERS-20261109: the moment holds a glimpse but not yet a full meeting (S47NightTiers, on the night the clock belongs to).
 // DARK-OUT-20261117: bAway, out in the county (FS47FreeformSession::AwayOutdoorsNow): the county's tiers.
 bool GlimpseOnly(double Clock,bool bAway);
 // How near the player comes before a glimpse on the horizon is gone (a full night's figure waits until 90 m).
 constexpr double GlimpseGoneAt=130.;
 // CHAIN-5B-20261109 (SAMMENFLETTING, dead time at SARO): the way out through the nearest of the control room's windows (the peeker's,
 // FS47Glimpses::SaroWindowSpots), for one standing in the room and looking toward it, within forty degrees. False anywhere else.
 // N1110: as WindowLine, and where that window is (its spot on the floor plan, FS47Glimpses::SaroWindowSpots).
 bool WindowSpot(const US47Main* M,const FVector& Feet,const FVector& Fwd,FVector& Out,FVector2D& Pane);
 bool WindowLine(const US47Main* M,const FVector& Feet,const FVector& Fwd,FVector& Out);
}

// ---------------------------------------------------------------- GEIGER-USE-20261114: the counter as a tool (S47GeigerSurvey.h)
namespace S47HapGeiger
{
 // A fresh draw each time it is asked (the counts are never twice the same), from the seed and the clock.
 FRandomStream Draw(int32 Seed,double Clock,int32 Salt);
}
