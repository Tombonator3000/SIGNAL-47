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
#include "S47FreeformWorld.h"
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
#include "HAL/IConsoleManager.h"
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
#include "S47NightLog.h" // FELT-WEEK1-REST (8)
#include "S47UfoClose.h" // UFO-CLOSE-20261203
#include "S47Gaze.h" // GAZE-20261203
#include "S47CraftBody.h" // UFO-BODIES-20261203
#include "Components/MaterialBillboardComponent.h"
#include "S47Atmos.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Happen,Log,All);

// Everything below keeps three's terms (metres, y up, z south) as the rest of the game does; road-local is the land's one frame
// (S47OpenLand), and a site is drawn in whichever area the player is in.
namespace S47Hap
{
 const TCHAR* const Cube=TEXT("/Engine/BasicShapes/Cube.Cube");
 const TCHAR* const Cyl=TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
 const TCHAR* const Ball=TEXT("/Engine/BasicShapes/Sphere.Sphere");
 const TCHAR* const Plane=TEXT("/Engine/BasicShapes/Plane.Plane");
 const TCHAR* const Cone=TEXT("/Engine/BasicShapes/Cone.Cone");
 const TCHAR* const BaseMaterial=TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
 const TCHAR* const CowBody=TEXT("/Game/Signal47/Art/Cows/SM_Cow_Alive_Body.SM_Cow_Alive_Body");
 const TCHAR* const CowHead=TEXT("/Game/Signal47/Art/Cows/SM_Cow_Alive_Head.SM_Cow_Alive_Head");
 // Tom's own Tripo models (TRIPO-NEW-20261108), not downloaded yet: each its one path here, and what stands in for it meanwhile.
 // Change a path when the model is in /Game/Licensed; nothing else has to move. A humorous one with neither skips itself.
 const TCHAR* const RvModel=TEXT("/Game/Licensed/TripoNew/SM_Tripo_Motorhome.SM_Tripo_Motorhome"); // stand-in: basic shapes (RvParts)
 const TCHAR* const ConvertibleModel=TEXT("/Game/Licensed/TripoNew/SM_Tripo_PinkConvertible.SM_Tripo_PinkConvertible");
 const TCHAR* const ConvertibleStandIn=TEXT("/Game/Free/Vehicles/el_alamo_78/StaticMeshes/el_alamo_78.el_alamo_78"); // painted pink
 const TCHAR* const SingerModel=TEXT("/Game/Licensed/TripoNew/SM_Tripo_Singer.SM_Tripo_Singer");
 const TCHAR* const SingerStandIn=TEXT("/Game/Licensed/TripoNPC/SM_Tripo_souvenir_man.SM_Tripo_souvenir_man"); // in white
 const TCHAR* const HairyModel=TEXT("/Game/Licensed/TripoNew/SM_Tripo_Bigfoot.SM_Tripo_Bigfoot");
 // N1110 (SOUNDSCAPE): the eyes and the figure wait this long after the night's sound stops (the script's silence beat), so the quiet comes first.
 constexpr double SilenceLead=3.;
 const TCHAR* const HairyStandIn=TEXT("/Game/Licensed/TripoNPC/SM_Tripo_shadow_man.SM_Tripo_shadow_man"); // brown, a head taller
 const TCHAR* const ZetModel=TEXT("/Game/Licensed/TripoNew/SM_Tripo_Zet.SM_Tripo_Zet"); // stand-in: basic shapes (ZetParts)
 // Standing, in one muted tone in the headlights (the radio woman sits, so she would not do).
 const TCHAR* const HitcherModel=TEXT("/Game/Licensed/TripoNPC/SM_Tripo_waitress.SM_Tripo_waitress");
 const TCHAR* const DriverModel=TEXT("/Game/Licensed/TripoNPC/SM_Tripo_patron.SM_Tripo_patron");
 const TCHAR* const RigModel=TEXT("/Game/Licensed/TripoFleet/heavy_truck/SM_TripoFleet_HeavyTruck.SM_TripoFleet_HeavyTruck");
 const TCHAR* const RigStandIn=TEXT("/Game/Free/Vehicles/muteki_taiga/StaticMeshes/muteki_taiga.muteki_taiga");

 bool Exists(const TCHAR* Path){return Path&&*Path&&FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(Path)));}
 const TCHAR* Either(const TCHAR* Own,const TCHAR* StandIn){return Exists(Own)?Own:Exists(StandIn)?StandIn:nullptr;}
 double HourOf(double Clock){return FMath::Fmod(FMath::Max(0.,Clock),86400.)/3600.;}
 // Due: from its hour until it is gone, and never after six. Stale: in the night's own hours, an hour past its time.
 bool DueAt(double H,double From,double Until){return H>=From&&H<FMath::Min(30.,Until);}
 // TOM-1127-22: a spine row never met, pencilled missed at its place (FS47Happenings::MissSpineRow; its Variant the map's word).
 const TCHAR* const SpineMissKind=TEXT("spinemiss");
 const TCHAR* SpineLeadId(int32 Night)
 {
  if(!S47Tension::NightSpineOn())return nullptr;
  return Night==6?TEXT("landing"):Night==7?TEXT("road_glimpse"):nullptr;
 }
 bool StaleAt(double H,double From){return H>=19&&H<29.5&&H>=From+1.;}
 FString ClockText(double Clock){const int32 S=int32(FMath::Fmod(FMath::Max(0.,Clock),86400.));return FString::Printf(TEXT("%02d:%02d"),S/3600,(S/60)%60);}
 FString Compass(double Az)
 {
  static const TCHAR* const Names[]={TEXT("north"),TEXT("north-east"),TEXT("east"),TEXT("south-east"),TEXT("south"),TEXT("south-west"),TEXT("west"),TEXT("north-west")};
  return Names[int32(FMath::FloorToDouble((FMath::Fmod(Az+360.,360.)+22.5)/45.))%8];
 }
 uint32 SaltOf(const FString& Id){return FCrc::StrCrc32(*Id);}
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
 double LeadSit(double SaroM){return FMath::Clamp(90.+FMath::Max(0.,SaroM)/10.,180.,360.);}
 // Sitting, it goes as the player comes up to it: far off before midnight (a light out there, nothing more), nearer only later.
 double LeadSitGone(ES47Allowed Tier){return Tier==ES47Allowed::Full?120.:Tier==ES47Allowed::Glimpse?200.:300.;}
 // Out near its place (not sitting in the station), the player need not wait for its drawn hour: its own hours still hold (the rhythm).
 bool LeadEarly(double AwayM,bool bInSaro,double HourOfNight){return !bInSaro&&HourOfNight>=19&&AwayM>=0&&AwayM<=LeadEarlyM;}
 // Too near its place: put out along the line from the player through it, past the least distance its kind keeps. Still out by that
 // place and never on top of the player, instead of drawn somewhere else (as it was: the slip then pointed at nothing).
 FVector2D LeadOut(const FVector2D& Player,const FVector2D& Place,const FVector2D& Saro,double MinM,double Way=1.)
 {
  const FVector2D To=Place-Player;const double D=To.Size();
  if(D>=MinM)return Place;
  // LEAD-FIX-20261110: out along SARO's own line through the place, past it, to the first point the least distance and fifty metres
  // from the player: the bearing the slip printed then still holds (moved sideways from the player it could fall outside the slip's
  // ±N, and so could the ring's logged bearing). The slip says which way, not how far. Way -1: on the same line, back toward SARO.
  const FVector2D Ray=(Place-Saro).GetSafeNormal();
  if(!Ray.IsNearlyZero()){const double Along=FVector2D::DotProduct(To,Ray),R=MinM+50.;return Place+Ray*(-Along+Way*FMath::Sqrt(FMath::Max(0.,Along*Along-(D*D-R*R))));}
  FVector2D Dir=D>1.?To/D:FVector2D(1,0);
  return Player+Dir*(MinM+50.);
 }
 // LEAD-FIX-20261110: hours of the night since the clock last counted, while a pointed landing sits and holds a draw back (none at
 // the first count; a minute of the night at most at once, so a skip or a sleep is not counted as held).
 double SitHold(double LastClock,double ClockNow){return LastClock<0?0.:FMath::Clamp(ClockNow-LastClock,0.,60.)/3600.;}
 // What does not hold the ground: lasting things out on the land, the clock, a word on the radio.
 bool Background(const FString& Id)
 {
  static const TCHAR* const L[]={TEXT("clock_ahead"),TEXT("cattle_ring"),TEXT("stranded_rv"),TEXT("carcass"),TEXT("house_lit"),TEXT("cinema_film"),TEXT("missing_person"),TEXT("truck_tracks"),TEXT("hood_warm"),TEXT("am_caller"),
   TEXT("cairn_stones"),TEXT("trough_birds")}; // (NIGHT31-PLACES-20261114: the marks left out there)
  for(const TCHAR* X:L)if(Id==X)return true;
  return false;
 }
 // The site each lasting one leaves behind it.
 const TCHAR* SiteKindOf(const FString& Id)
 {
  return Id==TEXT("cattle_ring")?TEXT("cattle"):Id==TEXT("stranded_rv")?TEXT("rv"):Id==TEXT("carcass")?TEXT("carcass"):Id==TEXT("house_lit")?TEXT("houselit")
   :Id==TEXT("cinema_film")?TEXT("cinema"):Id==TEXT("missing_person")?TEXT("missing"):Id==TEXT("truck_tracks")?TEXT("tracks")
   :Id==TEXT("cairn_stones")?TEXT("cairnring"):Id==TEXT("trough_birds")?TEXT("deadbirds"):TEXT("");
 }
 // A bearing in whole degrees, 0 to 359, that never reads as Story's number (47, 147 ...): a degree on is as good a bearing.
 inline constexpr double FreshClearM=4.; // HIVE-NEXT-20261203: a landing sets down on the fresh marks only with this much clear round them
 double Bearing(double Az)
 {
  int32 D=FMath::RoundToInt(FMath::Fmod(FMath::Fmod(Az,360.)+360.,360.))%360;
  if(FString::FromInt(D).Contains(TEXT("47")))D=(D+1)%360;
  return double(D);
 }
 // FIX10-9 (→ M3): the figure on the rise seen from inside SARO: its way as the record says it, with the bearing from the station, so
 // that the line on the map and the words agree ("east-southeast, about 110 degrees from SARO").
 FString PaneWay(const FString& Way,double Az){return FString::Printf(TEXT("%s, about %.0f degrees from SARO"),*Way,Bearing(Az));}
 // Seconds it stands there once seen through the glass, before it is gone (a long look, never the two minutes it waits unseen).
 constexpr double PaneWatchS=20;
 constexpr uint32 Bit(ES47PlaceTrait T){return uint32(T);}
 // ANYWHERE-20261108: what a landing asks of the shared place list: open ground or a dry wash, never in town, at SARO, indoors, on
 // the array or where people live; nearer as the weeks go (NearK). One need for the dusk lead (DrawLead) and the landing itself.
 FS47PlaceNeed LandingNeed(double NearK,bool bForced=false)
 {
  FS47PlaceNeed N;N.Kind=TEXT("landing");
  N.Any=ES47PlaceTrait(Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Wash));
  N.Not=ES47PlaceTrait(Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::Indoors)|Bit(ES47PlaceTrait::Array)|Bit(ES47PlaceTrait::People));
  N.MinM=bForced?250.:FMath::Max(180.,350.*NearK);N.MaxM=FMath::Max(900.,2800.*NearK);N.FarShare=.3f*float(NearK);
  return N;
 }
 // ANYWHERE-20261108: how a call from out on the land reaches the player tonight. Cb: a stranger's own words on the CB under the dash
 // (only sitting in the truck, CB-TRUCK-20261109); Walkie: Dale passing the gist on over the walkie in hand (CB-WALKIE-20261108);
 // None: it is not heard tonight (what nobody heard of is talked of the next evening, StepSites).
 enum class ECallBy:uint8{None,Cb,Walkie};
 constexpr ECallBy CallBy(bool bCbAtHand,bool bWalkieOwned){return bCbAtHand?ECallBy::Cb:bWalkieOwned?ECallBy::Walkie:ECallBy::None;}
 // One generation of calls a session (FS47Happenings::HeardHook): a call heard after a Continue or a new game is let go.
 uint32 NextCallGen(){static uint32 Gen=0;return ++Gen;}
 // What the stores and the land call them in the log: never a name, never Story's far side.
 const TCHAR* const FarSide[]={TEXT("forty-seven"),TEXT("forty seven"),TEXT("47"),TEXT("tomas"),TEXT("tomás"),TEXT("silhouette"),TEXT("cable"),TEXT("kinski"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("8.15"),TEXT("the event"),TEXT("elvis"),TEXT("bigfoot"),TEXT("sasquatch"),TEXT("heisenberg"),TEXT("cadillac"),TEXT("thermos"),TEXT("cut clean"),TEXT("cleanly cut"),TEXT("this records")};
// As whole words: a name of Story's (Magdalena is a town), makes and brands nobody here names, and British spelling in an American 1986.
const TCHAR* const NotSaid[]={TEXT("dale"),TEXT("chevy"),TEXT("chevrolet"),TEXT("ford"),TEXT("dodge"),TEXT("gmc"),TEXT("jeep"),TEXT("winnebago"),TEXT("coke"),TEXT("pepsi"),TEXT("tyre"),TEXT("tyres"),TEXT("windscreen"),TEXT("grey"),TEXT("programme"),TEXT("colour")};
bool WholeWord(const FString& L,const TCHAR* W)
{
 const int32 N=FCString::Strlen(W);
 for(int32 At=L.Find(W,ESearchCase::CaseSensitive);At!=INDEX_NONE;At=L.Find(W,ESearchCase::CaseSensitive,ESearchDir::FromStart,At+1))
 {
  const bool bBefore=At>0&&FChar::IsAlpha(L[At-1]),bAfter=At+N<L.Len()&&FChar::IsAlpha(L[At+N]);
  if(!bBefore&&!bAfter)return true;
 }
 return false;
}
bool Clean(const FString& Text)
{
 const FString L=Text.ToLower();
 for(const TCHAR* W:FarSide)if(L.Contains(W))return false;
 for(const TCHAR* W:NotSaid)if(WholeWord(L,W))return false;
 return true;
}
// What may carry on after a Continue: it stands where it stood and needs nothing else of the world. The rest can be drawn again.
bool Resumable(const FString& Id,const FString& Variant)
{
 return Id==TEXT("landing")||Id==TEXT("horizon_figure")||Id==TEXT("dust_devil")||Id==TEXT("room6_tv")||Id==TEXT("phone_empty")||(Id==TEXT("humor")&&Variant!=TEXT("crossing"));
}
// The records the night's events keep, by the start of their keys (FS47Happenings::IsNightFinding). Pay is not among them (humour's notes now are, M1-REACH).
const TCHAR* const NightKeys[]={TEXT("cattle_ring_d"),TEXT("car_dies_d"),TEXT("clock_ahead_d"),TEXT("cb_echo_d"),TEXT("cb_empty_d"),TEXT("cb_wrong_d"),TEXT("landing_seen_d"),TEXT("landing_logged_d"),TEXT("hitcher_d"),TEXT("rv_d"),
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
bool ReachKey(const TCHAR* K){return FCString::Strncmp(K,TEXT("humor_"),6)==0||FCString::Strncmp(K,TEXT("am_caller_"),10)==0;}
// What a line may not say (the text critic, 8 November): the answer for the player, and the motifs another system owns. One line.
const TCHAR* const Concludes[]={TEXT("nobody in it"),TEXT("nobody lives there"),TEXT("nobody with it"),TEXT("it had it right"),TEXT("seemed embarrassed"),TEXT("nothing behind the station"),TEXT("looks like your handwriting"),TEXT("the way the lights came down"),TEXT("as if a film were running"),TEXT("does not seem to have heard"),TEXT("nothing out there for anyone")};
bool Concluding(const FString& Text){const FString L=Text.ToLower();for(const TCHAR* W:Concludes)if(L.Contains(W))return true;return false;}

 // A piece of something drawn: three's terms from the thing's own foot, before its yaw. Size: metres for the basic shapes, a scale for
 // a model. Colour 0 keeps a model's own materials.
 struct FPiece{const TCHAR* Mesh;FVector At;FVector Size;double Yaw,Pitch,Roll;uint32 Colour;float Glow;bool bHit;};
 struct FLampDef{FVector At;uint32 Colour;float Lumens;float Radius;};
 // SHADE-NEW-20261203: the shade's one part, for the shade prop and the shadow crossing alike (Prop): the old figure painted near
 // black as before, Tom's V2 in its own matte charcoal (Colour 0 keeps the mesh's material).
 constexpr uint32 OldShadePaint=0x0c0c0eu;
 FPiece ShadePiece(const TCHAR* Path){return {Path,FVector::ZeroVector,FVector(1),0,0,0,S47RoadGlimpse::IsOldShade(Path)?OldShadePaint:0u,0,false};}

 // Seven head standing close in a ring, every one facing -z (the herd's own way round: S47Herd, yaw 0 faces -z).
 TArray<FPiece> CattleParts()
 {
  TArray<FPiece> Out;
  for(int32 I=0;I<7;++I)
  {
   const double A=I*2.*UE_DOUBLE_PI/7.+.3,R=4.6+.5*FMath::Sin(I*2.3);
   const FVector C(FMath::Cos(A)*R,0,FMath::Sin(A)*R);
   const double Lean=.05*FMath::Sin(I*1.7);
   Out.Add({CowBody,C,FVector(1),Lean,0,0,0,0,true});
   Out.Add({CowHead,C+S47Herd::NECK,FVector(1),Lean,.07,0,0,0,true});
  }
  return Out;
 }
 // Scorched ground about nine yards across, four marks pressed into it, dead beetles and a lizard inside, and the brush burnt brown.
 TArray<FPiece> RingParts()
 {
  // Seen 8 November: a pale inner disc read as a white platform and the brush as traffic cones. Ground tones, and brush as low clumps.
  const uint32 Burnt=0x15110e,Ash=0x332f2b,Pale=0x6a604f,Bug=0x16140f,Dry=0x3a2e22;
  TArray<FPiece> Out={
   {Cyl,FVector(0,.012,0),FVector(8.6,.02,8.6),0,0,0,Burnt,0,true},
   {Cyl,FVector(0,.018,0),FVector(6.4,.02,6.4),0,0,0,Pale,0,true},
   {Cyl,FVector(.3,.022,-.2),FVector(2.2,.015,2.2),0,0,0,Ash,0,false},
  };
  const FVector Feet[4]={FVector(-2.1,0,-1.8),FVector(2.1,0,-1.9),FVector(2.2,0,2.0),FVector(-2.0,0,2.1)};
  for(int32 I=0;I<4;++I)Out.Add({Cube,Feet[I]+FVector(0,.02,0),FVector(.55,.03,.75),.15*I,0,0,Burnt,0,true});
  for(int32 I=0;I<9;++I){const double A=I*.83+.4,R=.9+(I%4)*.55;Out.Add({Ball,FVector(FMath::Cos(A)*R,.03,FMath::Sin(A)*R),FVector(.045,.025,.06),A,0,0,Bug,0,false});}
  Out.Add({Cube,FVector(1.3,.03,.6),FVector(.05,.03,.22),.7,0,0,Bug,0,false});
  for(int32 I=0;I<6;++I){const double A=I*1.05+.2,R=3.3+(I%2)*.4;Out.Add({Ball,FVector(FMath::Cos(A)*R,.12,FMath::Sin(A)*R),FVector(.8,.3,.7),A,0,0,Dry,0,false});}
  return Out;
 }
 // An old camper from basic shapes until Tom's model is in: cream with a brown stripe, its windows lit from inside.
 TArray<FPiece> RvParts()
 {
  const uint32 Cream=0xd8ccb0,Brown=0x6a4a2e,Dark=0x1c1a18,Lit=0xffd59a,Chrome=0x9a9890;
  return {
   {Cube,FVector(0,1.75,.4),FVector(2.4,2.5,6.2),0,0,0,Cream,0,true},
   {Cube,FVector(0,1.05,-3.25),FVector(2.3,1.5,1.5),0,0,0,Cream,0,true},
   {Cube,FVector(0,.95,-3.95),FVector(2.2,.55,.12),0,0,0,Chrome,0,false},
   {Cube,FVector(0,1.65,-3.62),FVector(2.0,.6,.6),0,-.5,0,Dark,0,false},
   {Cube,FVector(0,1.45,.4),FVector(2.42,.22,6.22),0,0,0,Brown,0,false},
   {Cube,FVector(1.21,2.15,-.9),FVector(.02,.55,1.1),0,0,0,Lit,3.5f,false},
   {Cube,FVector(1.21,2.15,1.6),FVector(.02,.55,1.0),0,0,0,Lit,3.5f,false},
   {Cube,FVector(-1.21,2.15,.2),FVector(.02,.55,1.6),0,0,0,Lit,3.5f,false},
   {Cube,FVector(1.215,1.4,.45),FVector(.02,1.8,.7),0,0,0,Brown,0,true},
   {Cube,FVector(1.22,1.95,.45),FVector(.02,.35,.4),0,0,0,Lit,2.5f,false},
   {Cyl,FVector(1.0,.42,-2.9),FVector(.84,.3,.84),0,0,UE_DOUBLE_PI/2,Dark,0,false},
   {Cyl,FVector(-1.0,.42,-2.9),FVector(.84,.3,.84),0,0,UE_DOUBLE_PI/2,Dark,0,false},
   {Cyl,FVector(1.0,.42,2.1),FVector(.84,.3,.84),0,0,UE_DOUBLE_PI/2,Dark,0,false},
   {Cyl,FVector(-1.0,.42,2.1),FVector(.84,.3,.84),0,0,UE_DOUBLE_PI/2,Dark,0,false},
  };
 }
 // A small gray man in a short-sleeved shirt and a hat, from basic shapes until Tom's Zet is in.
 TArray<FPiece> ZetParts()
 {
  const uint32 Grey=0x8c938d,Shirt=0xc8743a,Trousers=0x3a3d44,Black=0x050505,Straw=0xc9b27a;
  return {
   {Cyl,FVector(-.09,.3,0),FVector(.1,.6,.1),0,0,0,Trousers,0,true},
   {Cyl,FVector(.09,.3,0),FVector(.1,.6,.1),0,0,0,Trousers,0,true},
   {Cube,FVector(0,.78,0),FVector(.36,.38,.22),0,0,0,Shirt,0,true},
   {Cyl,FVector(-.24,.74,0),FVector(.07,.42,.07),0,0,.15,Grey,0,false},
   {Cyl,FVector(.24,.74,0),FVector(.07,.42,.07),0,0,-.15,Grey,0,false},
   {Ball,FVector(0,1.14,0),FVector(.34,.42,.34),0,0,0,Grey,0,true},
   {Ball,FVector(-.075,1.16,.15),FVector(.09,.05,.04),0,0,-.3,Black,0,false},
   {Ball,FVector(.075,1.16,.15),FVector(.09,.05,.04),0,0,.3,Black,0,false},
   {Cyl,FVector(0,1.36,0),FVector(.44,.02,.44),0,0,0,Straw,0,false},
   {Cyl,FVector(0,1.42,0),FVector(.26,.12,.26),0,0,0,Straw,0,false},
  };
 }
 TArray<FPiece> HandsetParts()
 {
  const uint32 Wood=0x5b4733,Black=0x101010;
  return {
   {Cube,FVector(0,.75,0),FVector(.12,1.5,.12),0,0,0,Wood,0,true},
   {Cube,FVector(.1,1.42,0),FVector(.04,.02,.02),0,0,0,Black,0,false},
   {Cube,FVector(.13,1.2,0),FVector(.012,.4,.012),0,0,0,Black,0,false},
   {Cube,FVector(.13,.98,0),FVector(.06,.11,.035),0,0,0,Black,0,true},
  };
 }
 // Unease (URO.md): what a few of them need drawn. Basic shapes; nothing here is a reward or a thing to use.
 TArray<FPiece> ChairParts()
 {
  const uint32 Wood=0x4a3a2a;
  TArray<FPiece> Out={{Cube,FVector(0,.45,0),FVector(.44,.04,.42),0,0,0,Wood,0,false},{Cube,FVector(0,.72,.2),FVector(.44,.5,.04),0,-.08,0,Wood,0,false}};
  for(const FVector2D L:{FVector2D(-.19,-.18),FVector2D(.19,-.18),FVector2D(-.19,.18),FVector2D(.19,.18)})Out.Add({Cube,FVector(L.X,.22,L.Y),FVector(.035,.44,.035),0,0,0,Wood,0,false});
  return Out;
 }
 TArray<FPiece> StareParts()
 {
  TArray<FPiece> Out;
  const FVector At[4]={FVector(-3.2,0,.4),FVector(-.9,0,-.6),FVector(1.6,0,.3),FVector(3.8,0,-.4)};
  for(const FVector& C:At){Out.Add({CowBody,C,FVector(1),0,0,0,0,0,false});Out.Add({CowHead,C+S47Herd::NECK,FVector(1),0,.08,0,0,0,false});}
  return Out;
 }
 // A coyote on its side in the lane.
 TArray<FPiece> CarcassParts()
 {
  const uint32 Fur=0x6b5a44,Dark=0x2a231c;
  return {{Ball,FVector(0,.16,0),FVector(.34,.3,.95),0,0,1.4,Fur,0,false},{Ball,FVector(0,.14,-.58),FVector(.22,.2,.3),0,0,1.2,Fur,0,false},
   {Cone,FVector(.05,.2,-.72),FVector(.06,.12,.06),0,0,0,Dark,0,false},{Cube,FVector(.1,.08,.62),FVector(.07,.07,.45),0,.3,0,Fur,0,false},
   {Cube,FVector(.22,.06,.15),FVector(.05,.05,.42),0,0,.9,Dark,0,false},{Cube,FVector(.22,.06,-.25),FVector(.05,.05,.4),0,0,.9,Dark,0,false}};
 }
 // SCEN-CATTLEGUARD-20261121: two coyotes at a run, one behind the other (forward +z), and a fence post with a pale strand caught low
 // on its wire.
 TArray<FPiece> CoyoteParts()
 {
  const uint32 Fur=0x7a6a52,Dark=0x2a231c;
  TArray<FPiece> Out;
  for(const FVector O:{FVector(0,0,0),FVector(-.9,0,-2.4)})
  {
   Out.Add({Ball,O+FVector(0,.5,0),FVector(.26,.26,.62),0,-.05,0,Fur,0,false});
   Out.Add({Ball,O+FVector(0,.62,.52),FVector(.16,.15,.2),0,.1,0,Fur,0,false});
   Out.Add({Cone,O+FVector(0,.6,.72),FVector(.06,.14,.06),0,UE_DOUBLE_PI/2,0,Dark,0,false});
   Out.Add({Cube,O+FVector(0,.52,-.62),FVector(.07,.07,.4),0,-.5,0,Fur,0,false});
   for(const FVector2D L:{FVector2D(-.1,.3),FVector2D(.1,.36),FVector2D(-.1,-.32),FVector2D(.1,-.26)})Out.Add({Cube,O+FVector(L.X,.22,L.Y),FVector(.05,.44,.05),0,L.Y>0?.5:-.5,0,Dark,0,false});
  }
  return Out;
 }
 TArray<FPiece> StrandParts()
 {
  return {{Cube,FVector(0,.6,0),FVector(.1,1.2,.1),0,0,0,0x5b4a36,0,false},{Cube,FVector(0,.32,.9),FVector(.012,.012,1.8),0,0,0,0x4a4a4a,0,false},{Cube,FVector(0,.8,.9),FVector(.012,.012,1.8),0,0,0,0x4a4a4a,0,false},
   {Cube,FVector(.02,.3,.55),FVector(.02,.16,.32),0,.4,.2,0xe9e6dc,1.5f,false}};
 }
 // SCEN-SCHOOLYARD-20261121: the schoolyard's own drawn things. Chalk on the asphalt: four figures holding hands, the heads too big with two dark
 // ovals for eyes, a swing drawn beside them with nobody in it, a sun. Flat on the ground (the pieces .008 m thick, a faint glow so that the chalk
 // reads in the yard lamp's light); local +z toward the viewer.
 TArray<FPiece> YardChalkParts()
 {
  const uint32 White=0xe9e6d8,Yellow=0xe3cf74,Dark=0x161616;
  TArray<FPiece> Out;
  const auto Line=[&Out](double X,double Z,double W,double D,uint32 C,double Yaw=0.){Out.Add({Cube,FVector(X,.006,Z),FVector(W,.008,D),Yaw,0,0,C,.12f,false});};
  for(int32 I=0;I<4;++I)
  {
   const double X=-1.5+I*1.;
   Out.Add({Ball,FVector(X,.006,-.5),FVector(.42,.008,.34),0,0,0,White,.12f,false});            // the head, too big
   for(const double Sx:{-1.,1.})Out.Add({Ball,FVector(X+Sx*.09,.0075,-.5),FVector(.09,.009,.07),0,0,0,Dark,0,false}); // two dark ovals
   Line(X,-.04,.05,.6,White);                                                                      // the body
   Line(X-.1,.38,.05,.42,White,.3);Line(X+.1,.38,.05,.42,White,-.3);                              // the legs
   if(I<3)Line(X+.5,-.2,1.,.05,White);                                                             // holding hands
  }
  Line(3.2,-.7,1.25,.05,Yellow);Line(2.6,0,.05,1.4,Yellow);Line(3.8,0,.05,1.4,Yellow);          // the swing drawn: the bar and the frame
  Line(3.05,0,.03,.9,White);Line(3.35,0,.03,.9,White);Line(3.2,.5,.4,.06,Yellow);               // its ropes and its seat, empty
  Out.Add({Ball,FVector(-3.3,.006,-.3),FVector(.5,.008,.5),0,0,0,Yellow,.12f,false});           // a sun
  for(int32 I=0;I<4;++I)Line(-3.3,-.3,.9,.04,Yellow,I*UE_DOUBLE_PI/4.);
  return Out;
 }
 // Small bare prints in sand: a sole and four long toes, in a ring round the middle, going in (FS47SchoolYard::PrintAt).
 TArray<FPiece> YardPrintParts()
 {
  const uint32 Sand=0x4d4232;
  TArray<FPiece> Out;
  for(int32 I=0;I<FS47SchoolYard::PrintCount;++I)
  {
   double Yaw=0;const FVector2D A=FS47SchoolYard::PrintAt(I,&Yaw);
   const FVector2D Fwd(FMath::Sin(Yaw),FMath::Cos(Yaw)),Side(Fwd.Y,-Fwd.X);
   Out.Add({Ball,FVector(A.X,.004,A.Y),FVector(.075,.012,.17),Yaw,0,0,Sand,0,false});
   for(int32 K=0;K<4;++K){const FVector2D T=A+Fwd*.15+Side*((K-1.5)*.032);Out.Add({Ball,FVector(T.X,.004,T.Y),FVector(.02,.012,.07),Yaw,0,0,Sand,0,false});}
  }
  return Out;
 }
 // The seat in the middle of the three, hung from the top bar: the foot is the bar (2.47 m up), the chains and the seat below it.
 TArray<FPiece> YardSwingParts()
 {
  const uint32 Galv=0x9a9d99,Rubber=0x2a2a2a;
  return {{Cube,FVector(0,-.995,-.2),FVector(.03,1.85,.03),0,0,0,Galv,0,false},{Cube,FVector(0,-.995,.2),FVector(.03,1.85,.03),0,0,0,Galv,0,false},
   {Cube,FVector(0,-1.97,0),FVector(.5,.05,.22),0,0,0,Rubber,0,false}};
 }
 // The school bell: the foot is where it hangs from the post's arm; the bell, its lip, its clapper.
 TArray<FPiece> YardBellParts()
 {
  const uint32 Brass=0x9a7b3a,Iron=0x2a2a28;
  return {{Cube,FVector(0,.06,0),FVector(.03,.12,.03),0,0,0,Iron,0,false},{Ball,FVector(0,-.06,0),FVector(.3,.2,.3),0,0,0,Brass,0,false},
   {Cyl,FVector(0,-.2,0),FVector(.3,.26,.3),0,0,0,Brass,0,false},{Cyl,FVector(0,-.34,0),FVector(.35,.03,.35),0,0,0,Brass,0,false},{Ball,FVector(0,-.38,0),FVector(.07),0,0,0,Iron,0,false}};
 }
 // The bell's post, at the school's steps: the foot is the ground, the arm out to the bell.
 TArray<FPiece> YardBellPostParts()
 {
  const uint32 Wood=0x5a4a3a;
  return {{Cube,FVector(0,1.15,0),FVector(.1,2.3,.1),0,0,0,Wood,0,false},{Cube,FVector(.25,2.2,0),FVector(.6,.07,.07),0,0,0,Wood,0,false}};
 }
 // The yard lamp: a pole with a cobra head, a hot bulb in it (the light itself is the prop's lamp).
 TArray<FPiece> YardLampParts()
 {
  const uint32 Pole=0x2d2f2d,Head=0x3a3a3a;
  return {{Cyl,FVector(0,2.3,0),FVector(.1,4.6,.1),0,0,0,Pole,0,false},{Cube,FVector(.45,4.55,0),FVector(.9,.06,.06),0,0,0,Pole,0,false},
   {Cube,FVector(.9,4.5,0),FVector(.4,.08,.24),0,0,0,Head,0,false},{Cube,FVector(.9,4.45,0),FVector(.3,.02,.18),0,0,0,0xffd9a0,6.f,false}};
 }
 // A lit window far off: warm glass in a dark frame.
 TArray<FPiece> WindowParts()
 {
  return {{Cube,FVector(0,0,0),FVector(1.1,.9,.05),0,0,0,0xffc27a,9.f,false},{Cube,FVector(0,0,-.03),FVector(1.25,1.05,.04),0,0,0,0x1a1612,0,false}};
 }
 // The rest of the 31: what a few of them need drawn.
 TArray<FPiece> PhoneParts(){return {{Cube,FVector(0,0,0),FVector(.22,.3,.12),0,0,0,0x2b2b2b,0,true},{Cube,FVector(0,.05,.07),FVector(.06,.2,.05),0,0,0,0x101010,0,true}};}
 // A cow on her side in a ring of flattened grass.
 TArray<FPiece> DeadCowParts()
 {
  return {{Cyl,FVector(0,.01,0),FVector(7,.02,7),0,0,0,0x4f4535,0,false},{CowBody,FVector(0,.42,0),FVector(1),0,0,1.5,0,0,true},{CowHead,FVector(0,.42,0)+FVector(0,-.3,-.74),FVector(1),0,0,1.5,0,0,true}};
 }
 // PLAYTEST-D74-20261115 (Tom, d74: «en liten klynge med prikker flygende forbi beina mine»): twelve brown balls in a grid, gliding
 // flat over the ground at 11 m/s past the player's shins, read as dots flying. No hare or rabbit model is in the game (S47Animals has
 // the coyote, the dog and the quail; Content and ~/Assets/signal47-free none), so three jackrabbits drawn as such: a long body and a
 // haunch, a head, the long ears laid back, the pale scut, apart and staggered, each bounding on its own beat (HareHop) a body length
 // up, landing with a soft thump. Forward is +z (PoseProp's yaw).
 constexpr int32 HarePieces=7,Hares=3;
 constexpr double HareRate=3.1,HareLift=.34,HareSpeed=9.;
 TArray<FPiece> RabbitParts()
 {
  TArray<FPiece> Out;
  const uint32 Coat=0x6e604c,Pale=0xcfc6b4,Ear=0x5a4c3c;
  const FVector Where[Hares]={FVector(0,0,0),FVector(-1.4,0,-2.7),FVector(1.2,0,-4.6)};
  for(int32 H=0;H<Hares;++H)
  {
   const FVector O=Where[H];
   Out.Add({Ball,O+FVector(0,.2,.02),FVector(.19,.2,.44),0,-.12,0,Coat,0,false});      // body
   Out.Add({Ball,O+FVector(0,.18,-.13),FVector(.23,.22,.25),0,0,0,Coat,0,false});      // haunch
   Out.Add({Ball,O+FVector(0,.29,.25),FVector(.11,.12,.16),0,.15,0,Coat,0,false});     // head
   Out.Add({Cube,O+FVector(-.03,.38,.18),FVector(.025,.05,.2),0,.55,0,Ear,0,false});   // ears, laid back as it runs
   Out.Add({Cube,O+FVector(.03,.38,.18),FVector(.025,.05,.2),0,.55,0,Ear,0,false});
   Out.Add({Ball,O+FVector(0,.25,-.27),FVector(.08),0,0,0,Pale,0,false});              // the scut
   Out.Add({Ball,O+FVector(0,.1,.17),FVector(.06,.12,.06),0,0,0,Ear,0,false});         // the forelegs tucked
  }
  return Out;
 }
 // Pure: hare H's height off the ground (m) and its body's tilt at Age, and whether it came down between Prev and Age.
 double HarePhase(double Age,int32 H){return FMath::Max(0.,Age)*HareRate+H*.37;}
 double HareHop(double Age,int32 H){const double F=FMath::Frac(HarePhase(Age,H));return HareLift*FMath::Sin(UE_DOUBLE_PI*F);}
 double HareTilt(double Age,int32 H){const double F=FMath::Frac(HarePhase(Age,H));return .3*FMath::Cos(UE_DOUBLE_PI*F);}
 bool HareLanded(double Prev,double Age,int32 H){return Age>Prev&&Prev>=0&&FMath::FloorToDouble(HarePhase(Prev,H))!=FMath::FloorToDouble(HarePhase(Age,H));}
 // Dust turning in a column, wider going up. D37-LAST-20261109 (Tom, d37 23:16, "jalla lys"): nine flat beige discs stacked one over
 // another read at night as a tower of lit stripes over the horizon. No meshes now: the dust is the engine's own volumetric air (local
 // fog volumes, DevilAir), soft-edged spheres that overlap into one funnel, lit only by what lights the land (moon, sky, a lamp) and
 // dark against the stars. Each: three's metres from the foot (centre), its radius across and its half height.
 struct FDevilPuff{FVector At;double R,H;};
 constexpr int32 DevilPuffs=4;
 FDevilPuff DevilPuff(int32 I,double Turn)
 {
  const double Y=1.6+I*2.9,R=1.1+I*.75;
  return {FVector(FMath::Sin(Turn*.35+I*1.1)*(.25+.18*I),Y,FMath::Cos(Turn*.31+I*1.1)*(.25+.18*I)),R,2.2+.35*I};
 }
 TArray<FPiece> DevilParts(){return {};}
 // NIAGARA-PASS-20261116: the props that are a figure's body (the shade's stand-in and the glimpse bodies), the ones a rift is for.
 bool IsFigureBody(const FString& Kind){return Kind==TEXT("shade")||Kind.StartsWith(TEXT("glimpse_"));}
 // D45-20261110 (Tom, d45: "scorched rings must look real: a little smoke, a little crackle, embers on the ground"). What a landing
 // leaves burning at its ring's edge, where the brush stood (RingParts' dry clumps): coals in three nests and a few strays on the burnt
 // band, thin smoke going up from the nests a while, a quiet crackle close to. All of it from the hour it came down (the site's Until
 // is that hour and RingLastS), so a ring found at once smokes and one found next noon is cold.
 constexpr double RingLastS=3*86400.;
 constexpr int32 EmberNests=3,WispPuffs=3;
 // The nests: three of RingParts' brush clumps (I = 0, 2, 4 there), at the foot of each, in three's metres from the ring's foot.
 FVector EmberNest(int32 I)
 {
  const int32 K=FMath::Clamp(I,0,EmberNests-1)*2;const double A=K*1.05+.2,R=3.3+(K%2)*.4;
  return FVector(FMath::Cos(A)*R,.02,FMath::Sin(A)*R);
 }
 // The coals: deep red, orange and a few bright ones (three materials, each glowing and fading on its own: FS47Happenings::StepEmbers).
 const uint32 EmberDull=0x7a1a06,EmberWarm=0xc84a12,EmberBright=0xff8a2a;
 TArray<FPiece> EmberParts()
 {
  TArray<FPiece> Out;
  for(int32 N=0;N<EmberNests;++N)for(int32 I=0;I<7;++I)
  {
   const double A=I*2.4+N*1.3,R=.12+.09*(I%4);
   const uint32 Col=I%3==0?EmberBright:I%3==1?EmberWarm:EmberDull;
   Out.Add({Ball,EmberNest(N)+FVector(FMath::Cos(A)*R,.012*(I%2),FMath::Sin(A)*R),FVector(.05+.02*(I%3),.022,.035+.025*((I+N)%3)),A,0,0,Col,I%3==0?9.f:I%3==1?5.f:2.5f,false});
  }
  // A few strays on the burnt band, dull, as brush that went out.
  for(int32 I=0;I<6;++I){const double A=I*1.07+.75,R=3.55+.25*(I%3);Out.Add({Ball,FVector(FMath::Cos(A)*R,.015,FMath::Sin(A)*R),FVector(.04,.018,.03),A,0,0,I%2?EmberDull:EmberWarm,I%2?2.5f:5.f,false});}
  return Out;
 }
 // How hot the coals are, seconds after it came down: glowing the first twenty minutes, fading over the hours after, gone by seven.
 double EmberHeat(double AfterS)
 {
  if(!FMath::IsFinite(AfterS)||AfterS<0)return 0;
  const double H=AfterS/3600.;
  if(H<1./3)return 1;
  const double K=FMath::Exp(-(H-1./3)/1.8);
  return H>=7?0.:FMath::Max(0.,K-.03*(H/7.));
 }
 // Smoke the first half hour, thinning to nothing by three hours.
 double SmokeOf(double AfterS)
 {
  if(!FMath::IsFinite(AfterS)||AfterS<0)return 0;
  const double H=AfterS/3600.;
  return H<.5?1.:H>=3?0.:FMath::Square(1.-(H-.5)/2.5);
 }
 // One puff of a wisp from nest I at time T: it rises from the coals, widens, leans off with the night air and is gone at the top, so
 // that a wisp is a thread of small soft puffs, never a column. Three's metres from the ring's foot; R across, H its half height (as
 // the dust devil's air, a local fog volume five metres across at scale one); Ext its density, 0 at the bottom and the top.
 struct FWisp{FVector At;double R,H;float Ext;};
 FWisp Wisp(int32 I,int32 J,double T,double Smoke)
 {
  const double Period=5.5+.9*I;
  const double Ph=FMath::Frac(T/Period+double(J)/WispPuffs+.37*I);
  const double Lean=.9*Ph*Ph,Wob=.07*FMath::Sin(T*1.3+I*2.1+J);
  const FVector At=EmberNest(I)+FVector(Lean+Wob,.25+2.4*Ph,.35*Lean-Wob*.5);
  const double Ext=FMath::Clamp(Smoke,0.,1.)*2.2*FMath::Pow(FMath::Sin(UE_DOUBLE_PI*Ph),1.5)*(1.-.5*Ph);
  return {At,.12+.32*Ph,.22+.35*Ph,float(Ext)};
 }
 // Tom's Cosmos smoke (his "VFX Smoke" pack, copied in at its own package paths by Tools/cosmossmoke as the Fab packs are, and kept out of
 // Git): its chimney smoke, small, at each nest. Without it (or with -S47CosmosSmokeOff) the wisps are the engine's own volumetric air,
 // as the dust devil is.
 const TCHAR* const CosmosSmoke=TEXT("/Game/Rocket/NS1_Smoke/NS_NS1_Smoke_Chimney.NS_NS1_Smoke_Chimney");
 constexpr double CosmosSmokeScale=.12;
 // D45-20261110 (Tom, d45: "the Geiger counter needs a more real Geiger sound"). A Geiger-Muller counter: every count is one sharp
 // tick, the tube's pulse of a few microseconds made into a click by the counter's little speaker, and the counts come when they come
 // (a Poisson process: no beat, bunched and then gaps), the odd one at background, a rattle over burnt ground, a hiss where it pegs.
 // Counts a second at a dose: under one at background, a few as the dial comes up, about two hundred pegged, more in the middle.
 double GeigerCps(float Dose)
 {
  return S47Geiger::Cps(Dose); // GEIGER-USE-20261114: one curve for the sound, the dial and the notebook's counts
 }
 // How many counts fall in a step that expects Lambda of them (U: a uniform draw in [0,1)). Each count of a Poisson process, whatever
 // the rate is, is as likely at any moment as at any other: so many in the step, each at a uniform time within it.
 int32 PoissonCount(double Lambda,TFunctionRef<double()> U)
 {
  if(!(Lambda>0))return 0;
  if(Lambda<30)
  {
   const double L=FMath::Exp(-Lambda);int32 K=0;double Pr=1;
   do{++K;Pr*=U();}while(Pr>L&&K<200);
   return K-1;
  }
  const double U1=FMath::Max(1e-12,U()),U2=U();
  const double G=FMath::Sqrt(-2.*FMath::Loge(U1))*FMath::Cos(2.*UE_DOUBLE_PI*U2);
  return FMath::Max(0,FMath::RoundToInt(Lambda+FMath::Sqrt(Lambda)*G));
 }
 // Above this many a second the counts are no longer played one by one: the rest is the loop of a dense train of them (gmroar).
 constexpr double GmSingleTop=40,GmRoarCps=300,GmMeterTau=1.5;
 const TCHAR* const GmRoarKey=TEXT("hapGeigerRoar");
 // A count played on the effects bus as the old beep was (US47Audio::Beep), past the tape's microphone (US47Audio::Tap): two hundred
 // a second would fill a tape's list of what it heard and leave no room for what it was there for.
 void GmPlay(US47Audio* A,const FString& Key,float Gain,float Rate,double When)
 {
  if(!A||!A->Ctx.IsValid()||!A->SfxBus.IsValid())return;
  const TSharedPtr<FS47AudioBuffer> B=A->Buf.FindRef(Key);
  if(!B.IsValid())return;
  FS47AudioContext::FBatch Batch(*A->Ctx);
  const TSharedRef<FS47BufferSourceNode> Src=A->Ctx->CreateBufferSource();Src->Buffer=B;Src->PlaybackRate.SetValue(Rate);
  const TSharedRef<FS47GainNode> G=A->Ctx->CreateGain();G->Gain.SetValue(Gain);
  Src->Connect(G);G->Connect(A->SfxBus);Src->Start(A->Ctx->CurrentTime()+FMath::Max(0.,When));
 }
 // One count into S from sample From (wrapping round the end when bWrap, for a loop): the tube's pulse, a quarter of a millisecond,
 // then the speaker's cone ringing high for a moment and the case under it a little lower. Thirty milliseconds, nearly all of it in
 // the first two: a tick, not a tone.
 void GmCount(TArray<float>& S,int32 From,float Hz,FRandomStream& Rng,double Amp,bool bWrap)
 {
  if(S.IsEmpty())return;
  const double F1=Rng.FRandRange(3400.f,4600.f),F2=Rng.FRandRange(1300.f,1900.f),F3=FMath::Min(double(Rng.FRandRange(7000.f,8500.f)),.4*Hz);
  const int32 Len=int32(Hz*.03);double Hp=0,Prev=0;
  for(int32 I=0;I<Len;++I)
  {
   int32 Into=From+I;
   if(Into>=S.Num()){if(!bWrap)break;Into%=S.Num();}
   const double T=I/double(Hz);
   const double Pulse=T<.00025?1.-T/.00025:0.;
   const double V=Pulse*.9+FMath::Sin(2*UE_DOUBLE_PI*F1*T)*FMath::Exp(-T*1400.)*.55+FMath::Sin(2*UE_DOUBLE_PI*F2*T)*FMath::Exp(-T*450.)*.25
    +FMath::Sin(2*UE_DOUBLE_PI*F3*T)*FMath::Exp(-T*3000.)*.2+Rng.FRandRange(-1.f,1.f)*FMath::Exp(-T*4000.)*.3;
   // A speaker that small moves no air at DC: the pulse's own step is taken out.
   Hp=.995*(Hp+V-Prev);Prev=V;
   S[Into]+=float(Hp*Amp);
  }
 }
 // Small bare prints in a ring round the truck, stopping.
 TArray<FPiece> TrackParts()
 {
  TArray<FPiece> Out;
  for(int32 I=0;I<22;++I){const double A=I*2.*UE_DOUBLE_PI/26.,R=3.7+(I%2)*.25;Out.Add({Ball,FVector(FMath::Cos(A)*R,.015,FMath::Sin(A)*R),FVector(.11,.02,.24),-A,0,0,0x2a241c,0,false});}
  return Out;
 }
 // GLIMPSE-ROAD-20261109: what crossed the road far ahead leaves prints going off the far shoulder into the brush, along +z from the
 // edge: the tall one's long and narrow, a long stride apart; the low one's small and round, in fours, close together.
 TArray<FPiece> RoadTrackParts(bool bLow)
 {
  TArray<FPiece> Out;const uint32 Print=0x2a241c;
  if(bLow){for(int32 I=0;I<7;++I)for(int32 K=0;K<4;++K)Out.Add({Ball,FVector((K%2)*.2-.1,.015,.2+I*.75+(K/2)*.28),FVector(.08,.02,.09),0,0,0,Print,0,false});}
  else for(int32 I=0;I<6;++I)Out.Add({Ball,FVector((I%2)*.26-.13,.015,.3+I*1.15),FVector(.1,.02,.32),0,0,0,Print,0,false});
  return Out;
 }
 // The figure on the rise or on foot: the shade as before, or Tom's Nordic or Cosmic (its Variant, S47RoadGlimpse::FigureFor).
 FString ShadeKind(const FString& Body){return Body.IsEmpty()?FString(TEXT("shade")):TEXT("glimpse_")+Body;}
 const TCHAR* const PickupModel=TEXT("/Game/Free/Vehicles/pickup_c10_1966/StaticMeshes/pickup_c10_1966.pickup_c10_1966");
 const TCHAR* const DarkCarModel=TEXT("/Game/Free/Vehicles/fairheaven_lt80/StaticMeshes/fairheaven_lt80.fairheaven_lt80");
 struct FUneaseDef{const TCHAR* Id;const TCHAR* Title;};
 // In URO.md's order: its number is the index plus one.
 const FUneaseDef UneaseDefs[]={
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
 const FUneaseWarnRow UneaseWarnRows[]={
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
 TArray<FPiece> CairnRingParts()
 {
  TArray<FPiece> Out;
  for(int32 I=0;I<8;++I)
  {
   const double A=I*2.*UE_DOUBLE_PI/8.,R=2.6;
   const double Sz=.22+.05*FMath::Sin(I*2.1);
   Out.Add({Ball,FVector(FMath::Cos(A)*R,Sz*.32,FMath::Sin(A)*R),FVector(Sz*1.2,Sz*.7,Sz),A*.7,0,0,I%2?0x77716au:0x6a645cu,0,false});
  }
  return Out;
 }
 // SCEN-CE5-20261121: eight head in a ring about nine metres across... nine metres out, every head to the middle (where the player
 // is); twenty-two long narrow prints going round two and a half metres out, each a dark print in a paler scuff; a ring pressed in the
 // dust where somebody stood.
 TArray<FPiece> ExCattleParts()
 {
  TArray<FPiece> Out;
  for(int32 I=0;I<8;++I)
  {
   const double A=I*2.*UE_DOUBLE_PI/8.+.2,R=9.+.7*FMath::Sin(I*2.1);
   const FVector C(FMath::Cos(A)*R,0,FMath::Sin(A)*R);
   const double Yaw=FMath::Atan2(C.X,C.Z); // yaw 0 faces -z: this one faces -C, the middle
   Out.Add({CowBody,C,FVector(1),Yaw,0,0,0,0,false});
   Out.Add({CowHead,C+S47Three::Euler(0,Yaw,0).RotateVector(S47Herd::NECK),FVector(1),Yaw,.05,0,0,0,false});
  }
  return Out;
 }
 TArray<FPiece> ExPrintParts()
 {
  TArray<FPiece> Out;
  for(int32 I=0;I<22;++I)
  {
   const double A=I*2.*UE_DOUBLE_PI/22.,R=2.3+(I%2)*.28;
   const FVector C(FMath::Cos(A)*R,0,FMath::Sin(A)*R);
   Out.Add({Ball,C+FVector(0,.010,0),FVector(.22,.02,.42),-A,0,0,0x9a8a70u,0,false});
   Out.Add({Ball,C+FVector(0,.016,0),FVector(.13,.02,.33),-A,0,0,0x1c1712u,0,false});
  }
  return Out;
 }
 TArray<FPiece> ExRingParts()
 {
  return {{Cyl,FVector(0,.010,0),FVector(3.2,.02,3.2),0,0,0,0x2e261du,0,false},{Cyl,FVector(0,.016,0),FVector(2.5,.02,2.5),0,0,0,0x8f7f66u,0,false},
   {Cube,FVector(0,.02,1.05),FVector(.18,.02,.3),0,0,0,0x2e261du,0,false},{Cube,FVector(.95,.02,-.5),FVector(.18,.02,.3),1.1,0,0,0x2e261du,0,false},{Cube,FVector(-.95,.02,-.5),FVector(.18,.02,.3),-1.1,0,0,0x2e261du,0,false}};
 }
 TArray<FPiece> DeadBirdParts()
 {
  TArray<FPiece> Out;const uint32 Body=0x3d342b,Belly=0x8a7a63,Wing=0x2c2620;
  for(int32 I=0;I<14;++I)
  {
   const double A=I*2.*UE_DOUBLE_PI/14.+.4*FMath::Sin(I*1.3),R=2.3+.9*FMath::Abs(FMath::Sin(I*2.7));
   const FVector C(FMath::Cos(A)*R,.035,FMath::Sin(A)*R);const double Yaw=I*1.9;
   Out.Add({Ball,C,FVector(.07,.045,.12),Yaw,0,0,Belly,0,false});
   Out.Add({Ball,C+FVector(0,.012,.07*FMath::Cos(Yaw)),FVector(.045,.04,.045),Yaw,0,0,Body,0,false});
   if(I%3==0)Out.Add({Cube,C+FVector(.07,-.02,0),FVector(.13,.006,.05),Yaw+.6,0,0,Wing,0,false});
  }
  return Out;
 }
 // PHOTO-LOOP-20261122 (S47DriveOut.cpp, s47.photo.DriveOut): the harmless thing out by a far gate. A pickup and the slatted stock trailer
 // it backs, of basic shapes (local +z the pickup's nose, the trailer's tail at z -7.3): its headlamps, and the two red lamps the caller saw.
 TArray<FPiece> DriveOutRigParts()
 {
  TArray<FPiece> Out;const uint32 Body=0x2c4a7au,Under=0x1a1b1du,Tire=0x101012u,Alu=0x8b8e8fu,Slat=0x34363au,Chrome=0xb8bcbeu,Glass=0x1c262eu;
  Out.Add({Cube,FVector(0,.52,.45),FVector(1.86,.26,5.2),0,0,0,Under,0,true});    // the frame under it all
  Out.Add({Cube,FVector(0,.98,2.3),FVector(1.86,.62,1.5),0,0,0,Body,0,true});      // the hood
  Out.Add({Cube,FVector(0,1.32,.95),FVector(1.86,1.24,1.25),0,0,0,Body,0,true});   // the cab
  Out.Add({Cube,FVector(0,1.66,1.585),FVector(1.7,.5,.02),0,0,0,Glass,0,false});   // the windshield
  Out.Add({Cube,FVector(0,.98,-1.0),FVector(1.86,.7,2.4),0,0,0,Body,0,true});      // the bed
  Out.Add({Cube,FVector(0,.68,3.08),FVector(1.9,.22,.12),0,0,0,Chrome,0,false});   // the bumper
  for(const double Wx:{-.93,.93})for(const double Wz:{2.0,-1.3})Out.Add({Cyl,FVector(Wx,.38,Wz),FVector(.76,.24,.76),0,0,HALF_PI,Tire,0,false});
  Out.Add({Cube,FVector(0,.5,-2.55),FVector(.14,.12,1.1),0,0,0,Under,0,true});     // the trailer's tongue
  Out.Add({Cube,FVector(0,1.33,-5.0),FVector(2.0,1.66,4.6),0,0,0,Alu,0,true});      // the stock trailer
  for(const double Sy:{1.05,1.45,1.85})for(const double Sx:{-1.012,1.012})Out.Add({Cube,FVector(Sx,Sy,-5.0),FVector(.02,.1,4.4),0,0,0,Slat,0,false});
  for(const double Wx:{-1.02,1.02})for(const double Wz:{-4.55,-5.45})Out.Add({Cyl,FVector(Wx,.36,Wz),FVector(.72,.22,.72),0,0,HALF_PI,Tire,0,false});
  for(const double Lx:{-.85,.85})Out.Add({Ball,FVector(Lx,.95,-7.32),FVector(.16),0,0,0,0xff2a18u,60.f,false}); // the two red lamps
  for(const double Lx:{-.62,.62})Out.Add({Ball,FVector(Lx,1.0,3.06),FVector(.17),0,0,0,0xfff0d2u,50.f,false}); // the headlamps
  return Out;
 }
 // PLAY-1126-08 (s47.events.CattleRig2, S47PhotoLoop.h): the same rig of real models. The 1966 C10 pickup (Free/Vehicles, CC BY 4.0,
 // Raphael Baget, in the credits) and the farm's own sixteen-foot stock trailer (Lived/Farmyard, ArtSource/Lived/farmyard/yard_props.py:
 // its tongue to its +x, its gate at x -2.45), on the pickup's ball; both turned so that the nose is the prop's +z, and placed so that the
 // trailer's tail is where the drawn one's was (z -7.3): the gate, the far lamps, the far points and the sounds keep their places.
 // The C10 as imported has its nose to its -x (Tools/sarofleet/design.py: «Prepared C10 has nose -X»); the trailer's tongue is its +x.
 const TCHAR* const StockTrailerModel=TEXT("/Game/Lived/Farmyard/SM_Yard_StockTrailer.SM_Yard_StockTrailer");
 constexpr double Rig2PickupZ=S47PhotoLoop::Rig2PickupZ,Rig2TrailerZ=-4.85,Rig2PickupYaw=HALF_PI,Rig2TrailerYaw=-HALF_PI;
 TArray<FPiece> DriveOutRig2Parts()
 {
  TArray<FPiece> Out;
  if(!Exists(PickupModel)||!Exists(StockTrailerModel))return Out;
  Out.Add({PickupModel,FVector(0,0,Rig2PickupZ),FVector(1),Rig2PickupYaw,0,0,0,0,true});
  Out.Add({StockTrailerModel,FVector(0,0,Rig2TrailerZ),FVector(1),Rig2TrailerYaw,0,0,0,0,true});
  // lit glass over the lamps of both (the models' own lenses are not lit): the C10's two round headlamps, the trailer's two red tail lamps
  for(const double Lx:{-.68,.68})Out.Add({Ball,FVector(Lx,.95,Rig2PickupZ+2.42),FVector(.16),0,0,0,0xfff0d2u,50.f,false});
  for(const double Lx:{-.82,.82})Out.Add({Ball,FVector(Lx,.78,-7.33),FVector(.13),0,0,0,0xff2a18u,60.f,false});
  return Out;
 }
 // The pipe gate it backs up to (local x across it), its two posts, and the wire of the fence running off either side to the next post.
 TArray<FPiece> DriveOutGateParts()
 {
  TArray<FPiece> Out;const uint32 Post=0x4e4234u,Pipe=0x8f918cu,Wire=0x3a3a38u;
  for(const double Px:{-2.45,2.45})Out.Add({Cyl,FVector(Px,.75,0),FVector(.16,1.5,.16),0,0,0,Post,0,true});
  for(const double Ry:{.42,.78,1.14})Out.Add({Cube,FVector(0,Ry,0),FVector(4.7,.06,.06),0,0,0,Pipe,0,false});
  for(const double Side:{-1.,1.})
  {
   for(const double Wy:{.55,.95,1.3})Out.Add({Cube,FVector(Side*8.45,Wy,0),FVector(12.,.02,.02),0,0,0,Wire,0,false});
   Out.Add({Cyl,FVector(Side*14.45,.6,0),FVector(.1,1.2,.1),0,0,0,Post,0,false});
  }
  return Out;
 }
 // M7, the big night (S47BigNight.cpp). A column of pale light some nine hundred metres high, a brighter core in it, and the ground
 // lit white where it stands; the parts are placed from its foot so that it grows up off the land as its height is scaled.
 TArray<FPiece> BigColumnParts()
 {
  return {{Cyl,FVector(0,450,0),FVector(44,900,44),0,0,0,0xcfdcf4,22.f,false},{Cyl,FVector(0,450,0),FVector(14,900,14),0,0,0,0xffffff,80.f,false},
   {Cyl,FVector(0,.6,0),FVector(70,1.2,70),0,0,0,0xe6eeff,18.f,false}};
 }
 // A dozen small lights close together, at uneven heights, that rise as one.
 TArray<FPiece> BigRiseParts()
 {
  TArray<FPiece> Out;
  for(int32 I=0;I<12;++I){const double A=I*2.4+.3,R=22.+(I%4)*14.;Out.Add({Ball,FVector(FMath::Cos(A)*R,(I%3)*12.-12.,FMath::Sin(A)*R),FVector(16),0,0,0,0xfff2d8,80.f,false});}
  return Out;
 }
 // What it leaves. Glassed ground: a dark disc gone to glass in a ring of pale ash, and small bare prints round it twice and off.
 TArray<FPiece> BigMarkColumn()
 {
  const uint32 Ash=0x4e483e,Glass=0x08090a,Crack=0x2a2824,Print=0x2b251d;
  TArray<FPiece> Out={{Cyl,FVector(0,.006,0),FVector(6.6,.01,6.6),0,0,0,Ash,0,true},{Cyl,FVector(0,.012,0),FVector(2.1,.012,2.1),0,0,0,Glass,0,true}};
  for(int32 I=0;I<5;++I)Out.Add({Cube,FVector(0,.02,0),FVector(.025,.004,1.9-.2*I),I*.63,0,0,Crack,0,false});
  for(int32 I=0;I<26;++I){const double A=I*2.*UE_DOUBLE_PI/13.,R=2.55+(I/13)*.32;Out.Add({Ball,FVector(FMath::Cos(A)*R,.02,FMath::Sin(A)*R),FVector(.1,.02,.22),-A,0,0,Print,0,false});}
  for(int32 I=0;I<10;++I)Out.Add({Ball,FVector((I%2)*.28-.14,.02,-3.4-I*.8),FVector(.1,.02,.22),0,0,0,Print,0,false});
  return Out;
 }
 // The furrow: burnt along its bottom, a lip of thrown caliche either side, deepest at its end with nothing there, the brush laid flat.
 // IMPACT-SITE-20261117 (Tom: two tan capsules and flat ovals on a black disc read as a placeholder): the lips, the laid brush, the
 // rim, the scorch and the heat are S47ImpactSite's now, laid on the ground under themselves. Left here: the hollow's floor (the part
 // E finds) and the burnt line along the furrow's bottom, both under the scorch, so that the camera's subject is as long as it was.
 TArray<FPiece> BigMarkFall()
 {
  const uint32 Floor=0x16120e,Pit=0x0c0a09;
  return {{Cube,FVector(0,.008,9),FVector(.5,.016,18),0,0,0,Floor,0,false},{Cyl,FVector(0,.01,0),FVector(2.6,.014,2.6),0,0,0,Pit,0,true}};
 }
 // Stones turned over: a ring of them dark side up round a middle swept bare, and cattle tracks running out of it every way.
 TArray<FPiece> BigMarkRise()
 {
  const uint32 Bare=0x5e5444,Stone=0x231e18,Track=0x2a241c;
  TArray<FPiece> Out={{Cyl,FVector(0,.006,0),FVector(6.2,.008,6.2),0,0,0,Bare,0,true}};
  for(int32 I=0;I<28;++I){const double A=I*.9+.2,R=3.3+(I%5)*.45;Out.Add({Ball,FVector(FMath::Cos(A)*R,.02,FMath::Sin(A)*R),FVector(.28,.08,.22),A,0,0,Stone,0,false});}
  for(int32 D=0;D<8;++D)for(int32 I=0;I<5;++I){const double A=D*UE_DOUBLE_PI/4.+.2,R=5.8+I*.9;Out.Add({Ball,FVector(FMath::Cos(A)*R,.02,FMath::Sin(A)*R),FVector(.16,.02,.2),-A,0,0,Track,0,false});}
  return Out;
 }
 // The passing over the truck, and the lights that come down: lamps, each with its own point light.
 TArray<FPiece> GlowParts(double Size,int32 Count,double Spread,uint32 Colour,float Glow)
 {
  TArray<FPiece> Out;
  for(int32 I=0;I<Count;++I)
  {
   const double A=I*2.*UE_DOUBLE_PI/FMath::Max(1,Count);
   Out.Add({Ball,Count>1?FVector(FMath::Cos(A)*Spread,0,FMath::Sin(A)*Spread):FVector::ZeroVector,FVector(Size),0,0,0,Colour,Glow,false});
  }
  return Out;
 }
}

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
 void Normalise(TArray<float>& S,float Peak)
 {
  float Top=0;for(const float V:S)Top=FMath::Max(Top,FMath::Abs(V));
  if(Top>1e-6f)for(float& V:S)V*=Peak/Top;
 }
 TArray<float> Make(const FString& Name,float Hz)
 {
  TArray<float> S;
  if(Hz<8000)return S;
  FRandomStream Rng(int32(FCrc::StrCrc32(*Name)));
  const auto Noise=[&Rng]{return Rng.FRandRange(-1.f,1.f);};
  if(Name==TEXT("whisper"))
  {
   // Two unvoiced syllables, the first falling, the second round, with a little hiss between: a word, or not.
   const int32 Count=int32(Hz*.8);S.SetNumZeroed(Count);
   FReso F1,F2,F3;double Hp=0,Prev=0;
   for(int32 I=0;I<Count;++I)
   {
    const double T=I/double(Hz);
    const bool bSecond=T>=.36;
    const double In=bSecond?(T-.36)/.32:(T-.04)/.28;
    const double Env=In<0||In>1?0.:FMath::Sin(UE_DOUBLE_PI*FMath::Pow(In,.7));
    F1.Set(bSecond?480:FMath::Lerp(720.,520.,FMath::Clamp(In,0.,1.)),180,Hz);F2.Set(bSecond?950:FMath::Lerp(1850.,1500.,FMath::Clamp(In,0.,1.)),240,Hz);F3.Set(2600,400,Hz);
    const double X=Noise();
    double V=(F1.Step(X)*1.0+F2.Step(X)*.8+F3.Step(X)*.35)*Env;
    // The hiss between them.
    const double Sh=T>.31&&T<.39?FMath::Sin(UE_DOUBLE_PI*(T-.31)/.08):0.;
    Hp=.92*(Hp+X-Prev);Prev=X;V+=Hp*Sh*.18;
    S[I]=float(V);
   }
   Normalise(S,.6f);
  }
  else if(Name==TEXT("laugh"))
  {
   // Five short "ha"s, high and thin, each a breath then a voice, falling a little; far off it is a laugh, a bird, or wind.
   const int32 Count=int32(Hz*1.25);S.SetNumZeroed(Count);
   FReso F1,F2,F3;F1.Set(980,160,Hz);F2.Set(1650,200,Hz);F3.Set(2900,300,Hz);
   double Phase=0;
   for(int32 I=0;I<Count;++I)
   {
    const double T=I/double(Hz);
    const int32 K=FMath::Min(4,int32(T/.19));const double In=(T-K*.19)/.19;
    const double Amp=FMath::Pow(.82,K);
    const double Pitch=FMath::Lerp(390.,330.,T/1.25)*(1+.02*FMath::Sin(T*31.));
    Phase+=Pitch/Hz;Phase-=FMath::FloorToDouble(Phase);
    const double Voice=In>.12&&In<.62?FMath::Sin(UE_DOUBLE_PI*(In-.12)/.5):0.;
    const double Breath=In<.16?FMath::Sin(UE_DOUBLE_PI*In/.16):0.;
    const double Src=(2*Phase-1)*Voice*.9+Noise()*(Breath*.6+Voice*.08);
    S[I]=float((F1.Step(Src)+F2.Step(Src)*.7+F3.Step(Src)*.3)*Amp);
   }
   Normalise(S,.6f);
  }
  else if(Name==TEXT("wings"))
  {
   // A dozen birds off the ground at once: each a run of wingbeats, quick and fading, all of it in the air's hiss.
   const int32 Count=int32(Hz*1.9);S.SetNumZeroed(Count);
   for(int32 B=0;B<12;++B)
   {
    const double T0=Rng.FRandRange(0.f,.28f),Beat=Rng.FRandRange(9.f,16.f),Len=Rng.FRandRange(.7f,1.5f),Gain=Rng.FRandRange(.5f,1.f);
    double Lo=0,Hi=0,Prev=0;const double ALo=1-FMath::Exp(-2*UE_DOUBLE_PI*Rng.FRandRange(2500.f,4200.f)/Hz);
    for(int32 I=int32(T0*Hz);I<Count&&I<int32((T0+Len)*Hz);++I)
    {
     const double T=I/double(Hz)-T0;
     const double Flap=FMath::Pow(FMath::Abs(FMath::Sin(UE_DOUBLE_PI*Beat*T)),4.);
     const double Fade=FMath::Exp(-2.2*T/Len);
     const double X=Noise();Lo+=ALo*(X-Lo);Hi=.95*(Hi+Lo-Prev);Prev=Lo;
     S[I]+=float(Hi*Flap*Fade*Gain);
    }
   }
   Normalise(S,.7f);
  }
  else if(Name==TEXT("alarm"))
  {
   // Two notes, over and over: a horn's square, softened, one loop of both.
   const int32 Count=int32(Hz*.84);S.SetNumZeroed(Count);
   double Phase=0,Lo=0;const double A=1-FMath::Exp(-2*UE_DOUBLE_PI*2200./Hz);
   for(int32 I=0;I<Count;++I)
   {
    const double T=I/double(Hz);
    Phase+=(T<.42?440.:540.)/Hz;Phase-=FMath::FloorToDouble(Phase);
    const double Sq=Phase<.5?1.:-1.;Lo+=A*(Sq-Lo);
    const double Ramp=FMath::Min(1.,FMath::Min(FMath::Fmod(T,.42),.42-FMath::Fmod(T,.42))/.006);
    S[I]=float(Lo*1.6/(1.+FMath::Abs(Lo*1.6))*Ramp);
   }
   Normalise(S,.55f);
  }
  else if(Name==TEXT("low"))
  {
   // A cow's low, far off: a voice that rises and falls through two formants, an open "m" closing at the end.
   const int32 Count=int32(Hz*1.7);S.SetNumZeroed(Count);
   FReso F1,F2,F3;double Phase=0;
   for(int32 I=0;I<Count;++I)
   {
    const double T=I/double(Hz),In=T/1.7;
    const double Pitch=In<.35?FMath::Lerp(105.,148.,In/.35):FMath::Lerp(148.,96.,(In-.35)/.65);
    Phase+=Pitch/Hz;Phase-=FMath::FloorToDouble(Phase);
    const double Open=FMath::Sin(UE_DOUBLE_PI*FMath::Clamp(In*1.15,0.,1.));
    F1.Set(FMath::Lerp(320.,620.,Open),140,Hz);F2.Set(FMath::Lerp(820.,1050.,Open),180,Hz);F3.Set(2350,300,Hz);
    const double Env=FMath::Min(1.,T/.16)*FMath::Min(1.,(1.7-T)/.42);
    const double Src=(2*Phase-1)*.9+Noise()*.12;
    S[I]=float((F1.Step(Src)+F2.Step(Src)*.55+F3.Step(Src)*.12)*Env);
   }
   Normalise(S,.6f);
  }
  else if(Name==TEXT("bell"))
  {
   // A cowbell knocked twice as she shifts: a dull clank, the partials of a bent sheet of iron, gone quickly.
   const int32 Count=int32(Hz*1.3);S.SetNumZeroed(Count);
   const double Parts[5][2]={{540,1.},{812,.7},{1271,.45},{1718,.3},{2390,.18}};
   for(const double Strike:{0.,.42})
   {
    const double Gain=Strike>0?.6:1.;
    for(int32 I=int32(Strike*Hz);I<Count;++I)
    {
     const double T=I/double(Hz)-Strike;
     double V=0;for(const auto& P:Parts)V+=P[1]*FMath::Sin(2*UE_DOUBLE_PI*P[0]*T)*FMath::Exp(-T*(6.+P[0]/400.));
     if(T<.012)V+=Noise()*(1.-T/.012)*.8;
     S[I]+=float(V*Gain);
    }
   }
   Normalise(S,.5f);
  }
  else if(Name==TEXT("projector"))
  {
   // A projector through a wall: the claw at twenty-four a second, the motor's hum, the fan. One second, to loop.
   const int32 Count=int32(Hz);S.SetNumZeroed(Count);
   double Lo=0,Band=0,Prev=0;const double ALo=1-FMath::Exp(-2*UE_DOUBLE_PI*1800./Hz);
   for(int32 I=0;I<Count;++I)
   {
    const double T=I/double(Hz);
    const double Claw=FMath::Fmod(T*24.,1.);
    const double X=Noise();Lo+=ALo*(X-Lo);Band=.9*(Band+Lo-Prev);Prev=Lo;
    S[I]=float((Claw<.08?Band*(1.-Claw/.08)*1.4:0.)+FMath::Sin(2*UE_DOUBLE_PI*120.*T)*.12+FMath::Sin(2*UE_DOUBLE_PI*240.*T)*.05+Band*.18);
   }
   Normalise(S,.45f);
  }
  else if(Name==TEXT("croon"))
  {
   // A man humming low and slow by an empty pool: six notes with a slide between, a little vibrato, no words.
   const int32 Count=int32(Hz*3.6);S.SetNumZeroed(Count);
   const double Notes[]={196.,246.9,293.7,246.9,220.,196.};
   FReso F1,F2,F3;F1.Set(330,120,Hz);F2.Set(820,160,Hz);F3.Set(2500,350,Hz);
   double Phase=0;
   for(int32 I=0;I<Count;++I)
   {
    const double T=I/double(Hz);
    const int32 K=FMath::Min(5,int32(T/.6));const double In=(T-K*.6)/.6;
    const double From=Notes[FMath::Max(0,K-1)],To=Notes[K];
    const double Pitch=FMath::Lerp(From,To,FMath::Min(1.,In/.18))*(1+.012*FMath::Sin(2*UE_DOUBLE_PI*5.4*T));
    Phase+=Pitch/Hz;Phase-=FMath::FloorToDouble(Phase);
    const double Env=FMath::Min(1.,T/.25)*FMath::Min(1.,(3.6-T)/.5);
    const double Src=(2*Phase-1)*.8+Noise()*.03;
    S[I]=float((F1.Step(Src)+F2.Step(Src)*.4+F3.Step(Src)*.08)*Env);
   }
   Normalise(S,.5f);
  }
  else if(Name==TEXT("tick"))
  {
   // Metal cooling: a few small ticks, uneven, a ring to each.
   const int32 Count=int32(Hz*2.4);S.SetNumZeroed(Count);
   for(const double At:{.05,.61,.83,1.52,2.1})
   {
    const double F=Rng.FRandRange(2600.f,3900.f);
    for(int32 I=int32(At*Hz);I<Count&&I<int32((At+.09)*Hz);++I){const double T=I/double(Hz)-At;S[I]+=float(FMath::Sin(2*UE_DOUBLE_PI*F*T)*FMath::Exp(-T*70.)+(T<.002?Noise()*.6:0.));}
   }
   Normalise(S,.5f);
  }
  else if(Name==TEXT("lowtone"))
  {
   // M7, the big night: a low note up out of the ground, two tones three cycles apart that beat, and one an octave over. One
   // second, whole cycles of each, to loop without a seam.
   const int32 Count=int32(Hz);S.SetNumZeroed(Count);
   for(int32 I=0;I<Count;++I)
   {
    const double T=I/double(Hz);
    S[I]=float(FMath::Sin(2*UE_DOUBLE_PI*52.*T)*1.+FMath::Sin(2*UE_DOUBLE_PI*55.*T)*.8+FMath::Sin(2*UE_DOUBLE_PI*104.*T)*.3);
   }
   Normalise(S,.7f);
  }
  else if(Name.StartsWith(TEXT("gmclick")))
  {
   // D45-20261110: one Geiger count (gmclick0 to gmclick3, each its own seed, so that no two counts in a row are quite alike).
   S.SetNumZeroed(int32(Hz*.032));GmCount(S,0,Hz,Rng,1.,false);
   Normalise(S,.8f);
  }
  else if(Name==TEXT("gmroar"))
  {
   // D45-20261110: where it pegs, more counts than can be played one by one: two seconds of them at GmRoarCps, at random (exponential
   // gaps), each wrapping into the start so that it loops with no seam. Heard as the counter's hiss far over its scale.
   const int32 Count=int32(Hz*2.);S.SetNumZeroed(Count);
   double At=Rng.FRand()*.004;
   while(At<2.){GmCount(S,int32(At*Hz),Hz,Rng,Rng.FRandRange(.85f,1.15f),true);At+=-FMath::Loge(FMath::Max(1e-9,double(Rng.FRand())))/GmRoarCps;}
   Normalise(S,.8f);
  }
  else if(Name==TEXT("crackle"))
  {
   // D45-20261110: coals at a ring's edge, close to. A faint hiss of smoulder, small pops at random (most of them tiny, some in pairs),
   // now and then the snap of a twig going. Four seconds; the pops wrap into the start and the hiss is faded round, to loop.
   const int32 Count=int32(Hz*4.),Fade=int32(Hz*.05);S.SetNumZeroed(Count);
   TArray<float> Bed;Bed.SetNumZeroed(Count+Fade);
   double Lo=0,Band=0,Prev=0;const double ALo=1-FMath::Exp(-2*UE_DOUBLE_PI*900./Hz);
   for(int32 I=0;I<Bed.Num();++I){const double X=Noise();Lo+=ALo*(X-Lo);Band=.97*(Band+Lo-Prev);Prev=Lo;Bed[I]=float(Band*.06);}
   for(int32 I=0;I<Count;++I)S[I]=I<Fade?Bed[I]*float(I)/Fade+Bed[Count+I]*(1.f-float(I)/Fade):Bed[I];
   const auto Pop=[&S,&Rng,Hz,Count](double When,double Len,double Amp,double Body)
   {
    double Hi=0,Was=0;FReso Res;if(Body>0)Res.Set(Body,Body*.25,Hz);
    const int32 Start=int32(When*Hz),Most=int32((Len+.01)*Hz);
    for(int32 I=0;I<Most;++I)
    {
     const double T=I/double(Hz);
     const double X=T<Len?Rng.FRandRange(-1.f,1.f)*FMath::Exp(-T/(Len*.35)):0.;
     Hi=.6*(Hi+X-Was);Was=X;
     S[(Start+I)%Count]+=float((Hi+(Body>0?Res.Step(X)*6.:0.))*Amp);
    }
   };
   double At=Rng.FRand()*.1;
   while(At<4.)
   {
    const float Roll=Rng.FRand();
    if(Roll<.07f)Pop(At,Rng.FRandRange(.006f,.014f),Rng.FRandRange(.7f,1.f),Rng.FRandRange(550.f,900.f));
    else
    {
     const double Amp=.12+.88*FMath::Pow(double(Rng.FRand()),4.);
     Pop(At,Rng.FRandRange(.0004f,.003f),Amp,0);
     if(Rng.FRand()<.25f)Pop(At+Rng.FRandRange(.005f,.03f),.0008,Amp*.6,0);
    }
    At+=-FMath::Loge(FMath::Max(1e-9,double(Rng.FRand())))/5.;
   }
   Normalise(S,.6f);
  }
  return S;
 }
}

FS47Happenings::FS47Happenings(US47Main* Main):M(Main){}
FString FS47Happenings::Synth(const TCHAR* Name)
{
 const FString Key=FString(TEXT("hap:"))+Name;
 US47Audio* A=M&&IsValid(M->Audio)?M->Audio.Get():nullptr;
 if(!A||!A->Ctx.IsValid()||A->Buf.Contains(Key))return Key;
 // FREE-SFX-20261117: a recording where this build has one (Content/Audio/Raw/night, CC0, Docs/Research/Assets/FREE_SFX_20261117.md), none
 // louder than the made sound: the truck's alarm (caralarm0, Freesound 513942), the Geiger counter's four counts and its pegged roar (gmclick0-3,
 // geigerroar0: a Lionel 6B civil defence counter, Freesound 417424). Otherwise, and in the tests (S47Hap::Make), the sound is made.
 {
  const FString Nm(Name);
  TSharedPtr<FS47AudioBuffer> Rec;
  if(Nm==TEXT("alarm"))Rec=FS47Ambience::NightClip(TEXT("caralarm"));
  else if(Nm==TEXT("gmroar"))Rec=FS47Ambience::NightClip(TEXT("geigerroar"));
  else if(Nm.StartsWith(TEXT("gmclick")))Rec=FS47Ambience::NightClipAt(TEXT("gmclick"),FCString::Atoi(*Nm.RightChop(7)));
  if(Rec.IsValid()){A->Buf.Add(Key,Rec);UE_LOG(LogS47Happen,Display,TEXT("S47: happening sound %s recorded, %.2f s"),*Key,Rec->Duration());return Key;}
 }
 const float Hz=A->Ctx->SampleRate;
 const TArray<float> S=S47Hap::Make(Name,Hz);
 if(S.IsEmpty())return Key;
 TSharedRef<FS47AudioBuffer> B=A->Ctx->CreateBuffer(1,S.Num(),Hz);
 FMemory::Memcpy(B->GetChannelData(0),S.GetData(),S.Num()*sizeof(float));
 A->Buf.Add(Key,B);
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening sound %s made, %.2f s"),*Key,S.Num()/Hz);
 return Key;
}
// N1110 (dev, -S47ExportSounds): the Geiger counter and the coals' crackle as the game plays them, offline on a shadow of the audio. The counter's
// loop is FS47Happenings' own (the same Poisson counts, the singles played one by one up to GmSingleTop a second, the rest as the roar loop).
void S47SoundExport::HappeningClips(const US47Audio& Live,TArray<FClip>& Out)
{
 const auto Put=[](US47Audio* Au,const TCHAR* Name)
 {
  const float Hz=Au->Ctx->SampleRate;const TArray<float> S=S47Hap::Make(Name,Hz);
  if(S.IsEmpty())return FString();
  const FString Key=FString(TEXT("hap:"))+Name;
  TSharedRef<FS47AudioBuffer> B=Au->Ctx->CreateBuffer(1,S.Num(),Hz);FMemory::Memcpy(B->GetChannelData(0),S.GetData(),S.Num()*sizeof(float));
  Au->Buf.Add(Key,B);return Key;
 };
 const auto Geiger=[&](float Dose,double Secs,const TCHAR* File,const TCHAR* Where)
 {
  FRun R(Live);US47Audio* Au=R.Audio();
  FString Ticks[4];for(int32 I=0;I<4;++I)Ticks[I]=Put(Au,*FString::Printf(TEXT("gmclick%d"),I));
  const FString RoarSound=Put(Au,TEXT("gmroar"));
  const double Cps=S47Hap::GeigerCps(Dose),Dt=1./60.,Keep=FMath::Min(1.,S47Hap::GmSingleTop/FMath::Max(1e-6,Cps));
  const float Roar=float(FMath::Clamp((Cps-S47Hap::GmSingleTop)/S47Hap::GmRoarCps,0.,1.));
  FRandomStream Rs(1110+int32(Dose*100.f));bool bRoar=false;
  for(int32 F=0;F<int32(Secs/Dt+.5);++F)
  {
   const int32 Counts=S47Hap::PoissonCount(Cps*Dt,[&Rs]{return double(Rs.FRand());});
   int32 Played=0;
   for(int32 I=0;I<Counts&&Played<24;++I)if(Keep>=1.||Rs.FRand()<Keep)
   {
    ++Played;FS47Sound O;O.Gain=.16f*Rs.FRandRange(.8f,1.15f);O.Rate=Rs.FRandRange(.95f,1.05f);O.When=float(Rs.FRand()*Dt);
    Au->Sfx(Ticks[Rs.RandRange(0,3)],O);
   }
   if(Roar>.01f)
   {
    if(!bRoar){FS47Sound O;O.Gain=0;O.bLoop=true;bRoar=Au->LoopSfx(S47Hap::GmRoarKey,RoarSound,O).IsValid();}
    if(bRoar)Au->LoopLevel(S47Hap::GmRoarKey,.22f*Roar,1.f);
   }
   R.Go(Dt);
  }
  Out.Add({File,Where,MoveTemp(R.Pcm)});
 };
 Geiger(.1f,8.,TEXT("geiger_low"),TEXT("Geiger counter (the Freeform field kit) on near-background ground, dose 0.10: about 5 counts a second, every one played as its own tick."));
 Geiger(.5f,8.,TEXT("geiger_high"),TEXT("Geiger counter over hot ground, dose 0.50: about 75 counts a second, 40 a second played as ticks and a quiet roar under them."));
 {
  FRun R(Live);US47Audio* Au=R.Audio();const FString Key=Put(Au,TEXT("crackle"));
  if(!Key.IsEmpty())
  {
   FS47Sound O;O.Gain=.28f;O.bLoop=true;Au->LoopSfx(TEXT("n1110Crackle"),Key,O);R.Go(8.);
   Out.Add({TEXT("scorch_crackle"),TEXT("A fresh scorched landing ring, close to (within 22 m): the coals' faint crackle at full heat (gain .28 unplaced; the panner's falloff takes it down with distance, and it dies away with the heat). One 4 s loop, played twice."),MoveTemp(R.Pcm)});
  }
 }
 Geiger(.9f,6.,TEXT("geiger_pegged"),TEXT("Geiger counter pegged, dose 0.90: 229 counts a second, the ticks and the roar of the dense train at its loudest."));
}

// CRIT6-20261109: what a happening pays from the field (the pickup's reward, the geiger jar, the stuck rig) goes under the week's cap
// (FS47FreeformSession::EarnSide), and what is said says what came of it: the same words as the photo credit, the souvenir copies,
// 1420's tips and the sky-watch van.
namespace S47HapPay
{
 // Empty when it was paid in full.
 FString Short(int32 Paid,int32 Offered,const TCHAR* What)
 {
  if(Paid>=Offered)return FString();
  return Paid>0?FString::Printf(TEXT("FIELD ALLOWANCE / $%d of the $%d for %s: with that, this week's field allowance is used up."),Paid,Offered,What)
   :FString::Printf(TEXT("FIELD ALLOWANCE / Nothing for %s: this week's field allowance is used up."),What);
 }
 FString ReportCb(int32 Paid,const FString& Named)
 {
  return FString::Printf(TEXT("County copies, the blue half-ton by %s. I'll send a unit when I've got one. His family put up twenty dollars for word of that truck%s"),*Named,
   Paid>0?TEXT("; it'll come through your station."):TEXT("."));
 }
 FString ReportFound(int32 Paid,const FString& Title)
 {
  const FString Head=FString::Printf(TEXT("Called in the missing man's pickup out by %s to the county. They are sending a unit. "),*Title);
  return Head+(Paid>=20?FString(TEXT("His family's twenty dollars for word of it came through the station."))
   :Paid>0?FString::Printf(TEXT("$%d of his family's twenty dollars came through the station; this week's field allowance took no more."),Paid)
   :FString(TEXT("His family's twenty dollars stayed with them: this week's field allowance was used up.")));
 }
 FString JarFound(int32 Paid,const FString& Title)
 {
  return FString::Printf(TEXT("A jar of soil from the middle of the scorched ring out by %s, where the counter pegged. Sent to Dr. Ward; %s"),*Title,
   *(Paid>0?FString::Printf(TEXT("$%d for it on the sheet."),Paid):FString(TEXT("this week's field allowance is used up: no payment."))));
 }
 FString JarToast(int32 Paid)
 {
  return Paid>0?FString::Printf(TEXT("COUNTER / Pegged. A jar of the soil goes in the kit: Dr. Ward pays $%d for it."),Paid)
   :FString(TEXT("COUNTER / Pegged. A jar of the soil goes in the kit for Dr. Ward. This week's field allowance is used up: no payment."));
 }
 // The start of the stuck rig's page; the lead that follows starts "says ...".
 FString RigPaid(int32 Paid)
 {
  return Paid>=15?FString(TEXT("He counts fifteen dollars into your hand, and "))
   :Paid>0?FString::Printf(TEXT("He counts fifteen dollars into your hand. This week's field allowance has room for $%d of it, and you give him the rest back. He "),Paid)
   :FString(TEXT("He holds out fifteen dollars. This week's field allowance is used up, so you wave it off. He "));
 }
 FString RigFound(int32 Paid,const FString& Title)
 {
  return FString::Printf(TEXT("Helped a driver dig his rig out of the sand by %s, after his call on the CB. %s"),*Title,
   *(Paid>0?FString::Printf(TEXT("Paid $%d for the trouble."),Paid):FString(TEXT("Nothing paid: this week's field allowance was used up."))));
 }
}
// The missing man's pickup, noted, is called in at the next CB or the station's phone: the county sends a unit, and his people's
// twenty dollars for word of it comes through the station (FS47FreeformSession::SheriffTrust counts it), inside the week's cap.
void FS47Happenings::StepReport()
{
 if(!Now.Id.IsEmpty()||!M->Freeform||M->ModalOpen())return;
 FSite* S=nullptr;for(FSite& X:Sites)if(X.Kind==TEXT("missing")&&X.Variant==TEXT("noted"))S=&X;
 if(!S||!CanHearCb()||(M->CB.IsValid()&&M->CB->bBusy))return;
 auto* F=M->Freeform.Get();
 S->Variant=TEXT("reported");S->bDone=true;
 const FString Named=Spoken(S->Title);
 if(M->UI)M->UI->Toast(FString::Printf(TEXT("You call it in on channel nine: the blue pickup by %s."),*Named),5);
 const int32 Paid=F->EarnSide(20,TEXT("pickup reward"));
 Cb({S47HapPay::ReportCb(Paid,Named)},TEXT("woman"),false);
 if(M->UI){const FString Cap=S47HapPay::Short(Paid,20,TEXT("word of the pickup"));if(!Cap.IsEmpty())M->UI->Toast(Cap,5);}
 F->RecordEvidence(FString::Printf(TEXT("missing_reported_d%d"),S->Night),S47HapPay::ReportFound(Paid,S->Title));
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening missing_person: called in to the county, $%d"),Paid);
 M->RequestAutosave();
}
// The scene owns what was drawn, and may be gone already: nothing in the world is touched here.
FS47Happenings::~FS47Happenings(){Life.Reset();Alive.Reset();SpineFencePale.Body.Reset();SpineFencePale.Web.Reset();SpineFencePale.bActive=false;}

const TArray<FString>& FS47Happenings::Ids()
{
 static const TArray<FString> L={TEXT("car_dies"),TEXT("clock_ahead"),TEXT("cattle_ring"),TEXT("cb_stranded"),TEXT("cb_echo"),TEXT("landing"),TEXT("hitchhiker"),TEXT("stranded_rv"),TEXT("humor"),
  // The rest of NATTHENDELSER-31 (2, 6, 10, 12, 14 to 22, 24 to 26): Tom 8 November, all 31.
  TEXT("dogs_hush"),TEXT("phone_empty"),TEXT("carcass"),TEXT("house_lit"),TEXT("horizon_figure"),TEXT("cinema_film"),TEXT("room6_tv"),TEXT("town_blackout"),
  TEXT("array_burst"),TEXT("am_caller"),TEXT("hood_warm"),TEXT("truck_tracks"),TEXT("animals_flee"),TEXT("car_light"),TEXT("dust_devil"),TEXT("missing_person"),
  // On foot, a danger (Tom's critics, 8 November: M1 had none for a player on foot).
  TEXT("figure_near"),
  // N1110 (N1110-3): the three camera moments (their scripts: eyes_window, beam_figure, dish_lights in Content/Director/Events).
  TEXT("eyes_window"),TEXT("beam_figure"),TEXT("dish_lights"),
  // GLIMPSE-ROAD-20261109: at the wheel, something crosses the road far ahead in the lights (S47RoadGlimpse).
  TEXT("road_glimpse"),
  // M7: the first big night, once in a game on night 2 or 3 (S47BigNight.cpp).
  TEXT("big_night"),
  // NIGHT31-PLACES-20261114: the nine at their places beyond the farm (S47NightPlaces.cpp).
  TEXT("windmill_knock"),TEXT("school_swing"),TEXT("mine_knock"),TEXT("bay_door"),TEXT("cemetery_lamp"),TEXT("shack_lamp"),TEXT("road_flare"),TEXT("cairn_stones"),TEXT("trough_birds"),
  // ARCADE-WAKES-20261122: the cabinet outside the Mesa Diner wakes (S47ArcadeWakes.cpp).
  S47ArcadeWakes::Id};
 return L;
}
double FS47Happenings::LastFalseAlarmAt() const{return Calm.IsValid()?Calm->LastAlarmAt():-1e9;}
bool FS47Happenings::LiveHere(double Radius,FString& OutId,FString& OutKey) const
{
 if(!Now.Id.IsEmpty()&&!Now.bDone)
 {
  double X=0,Z=0;
  if(Now.bSeen||(PlayerRoad(X,Z)&&FVector2D::Distance(FVector2D(X,Z),FVector2D(Now.X,Now.Z))<=Radius))
  {OutId=Now.Id;OutKey=FString::Printf(TEXT("%s#%d@%.0f"),*Now.Id,Now.Serial,Now.Clock);return true;}
 }
 if(Uneasy.I>=0){if(const TCHAR* U=UneaseId(Uneasy.I)){OutId=U;OutKey=FString::Printf(TEXT("%s@%.0f"),U,Uneasy.Clock);return true;}}
 return false;
}
bool FS47Happenings::IsDanger(const FString& Id){return Id==TEXT("cb_echo")||Id==TEXT("hitchhiker")||Id==TEXT("car_light")||Id==TEXT("figure_near");}

// ---------------------------------------------------------------- saving
void FS47Happenings::Begin(const S47J::FObj& Saved)
{
 Stop();Life=MakeShared<uint8>(0);
 Now=FActive();Sites.Reset();Past.Reset();LastDays.Reset();Deeds.Reset();Plan.Reset();Says.Reset();GeigerNoted.Reset();TryAt.Reset();LateTryClock=0;
 SitHeld.Reset();SitHeldClock=-1; // LEAD-FIX-20261110
 LeadNow=FLead();WordNight=0;WordTry=0; // CHAIN-5B-20261109
 PlaceWordNight.Reset(); // NIGHT31-PLACES review
 FloorNight=NoticedNight=FloorNoneNight=0;FloorTryClock=0;bFloorTry=false;FloorWarned.Empty(); // M1-FLOOR-20261112
 HoodNight=0;Uneasy=FUneasy();UneaseOnce.Reset();UneaseDone.Reset();UneasePool.Reset();UneaseAt.Reset();UneaseNight=UneaseWant=DangerSeen=0;DangerClock=-1e9;UneaseTry=0;UneaseClock=-1e9;UneaseWarn=FUneaseWarn();UneaseWarnTry=0;bWarnTry=false;UneaseWarnedNight=0;WarnFollowEvent.Reset();WarnFollowAt=-1;WarnFollowTry=0;WarnFollowNight=0;OutsideSince=TruckAwaySince=-1;bWasDriving=bWasIndoors=bChairUp=false;
 Serial=0;HumorNight=-100;EchoFrom=0;LateNight=0;PlanNight=0;AheadNight=0;AheadSeconds=0;bLate=false;bEchoArmed=false;HumorKind.Empty();LastArea.Empty();
 MetTotal=0;HumorSeen.Reset();GhostNight=0;UneaseLast.Reset();Cues.Reset();LateAt=24.5;bLateHush=false;ReturnedAt=-1e9;ReturnedAway=0;
 Glimpse=S47RoadGlimpse::FPlan();Paced=0;NearK=1;DangerAt=-1;Tally=FTally();NoticedSerials.Reset();RefusedSaid.Reset();LateDrawSaid.Reset();LoopsOn.Reset();SoundNext=0;HeldTips.Reset();ReachAsked.Reset();ReachDueAt.Reset();ReachToldTonight=0;ReachNight=0;ReachTryAt=0;AmWordNight=0;CallsDue.Reset();CallGen=S47Hap::NextCallGen();FigureSeen.Reset();FigureSeenFor=0;SwapTry=0;RumorTry=0;RedrawNight=RedrawCount=0;FigureNudgeAt=0;SiteRefused.Reset(); // M1-WHEREIAM-20261122
 LullNight=0;LullCount=0;LullBaseH=-1;LullLastNight=0;LullLastH=-1;LullTryClock=0;LullHoldH=-1; // M1-LULL-20261122
 TapeLullNight=TapeLullDone=0;TapeFromH=-1; // TAPE-LULL-20261124
 DimLeft=0;bDimmed=false;Dose=0;Needle=0;GmMeter=0;GeigerUpFor=0;GeigerNoteIn=0;bGeigerUp=false;bGeigerHeld=false;bDevGeiger=false;bGeigerAway=false;bGmRoar=false;GeigerLevel=GeigerSaid=0;
 Survey.Reset();TakenSeen=-1;bSleeveSaid=false; // GEIGER-USE-20261114
 QGrade.Reset();GradeRelease();bGradeForce=bGradeAlone=false;GradeDevPlace.Empty();bGradeShown=bGradeVisorShown=bGradeHolesShown=false;GradeFileKinds=GradeNeedleNight=0;GradeCallTry=GradeNeedleIn=0;GradeNearM=1e9;bGradeTaking=false; // SCEN-GRADE-20261122
 CGuard.Reset();bGuardStart=bGuardLive=bGuardHiss=false;GuardBeatAt=GuardTry=GuardCallTry=0;CoyAge=-1;GuardRefusedNight=0; // SCEN-CATTLEGUARD-20261121
 SiegeS.Load(S47J::Obj(Saved,TEXT("siege")));bSiegeTaking=false; // SCEN-SIEGE-20261122 (optional: an older save, or none, starts it afresh)
 SiegeReset(); // SCEN-SIEGE-20261122: its try-timers run on Paced, begun again at 0 above
 PumpStop();PumpS.Reset();PumpW.Reset(); // SCEN-PUMP-20261122
 CMan.Reset();bCairnShown=bCairnChord=false;CairnAtX=CairnAtZ=CairnChordAt=0; // SCEN-CAIRN-20261121
 SYard.Reset();bYardEnded=YardSawBody=false;YardGroupNight=YardGroupCount=YardSwingDir=YardSwingBeat=0;YardUp=0;YardCallTry=YardSwingAge=YardSwingPrev=YardBellKick=0; // SCEN-SCHOOLYARD-20261121
 SMan.Reset();bShadowShown=bShadowLoop=bShadowProj=false;ShadowTipNight=0;ShadowRaggedNext=0; // SCEN-SHADOWMAN-20261121
 Haul.Reset();bHaulTest=false;HaulW.Reset(); // SCEN-HAULROAD-20261122
 Ce5L.Reset();ExN.Reset();bCe5Shown=false;Ce5Blink=0;Ce5Pip=0;ExShown=ExPhase=ExTimes=ExBlink=ExDish=ExVariant=0;ExArea.Empty();bExTruckLit=bExCattle=bExPrints=bExMorning=false;ExNoteClock=0; // SCEN-CE5-20261121
 RedHillStop();RHill.Reset(); // SCEN-REDHILL-20261122
 ResetBig();
 SpineDone.Reset();SpineSlipsRead.Reset();SpineMissed.Reset();SpineOpen.Reset();SpineBigKeyNight=-1; // TOM-1127-22
 SpineBeats=S47SpineBeats::FState();SpineSeesFor=SpineDrownTry=SpineVisitTry=0;SpineCacheNight=-1;SpineLiveBits=SpineRefusedBits=0;SpineCacheAt=-1;SpinePaleSaid=false;StopSpineFencePale();N3AwayPrevClock=-1.; // TOM-1127-22 (s47.spine.Weeks24b): a new game has none
 PlaceWaits.Reset();WaitsLoaded.Reset();WaitsLoadedNight=0; // INTEG-FIX-20261201
 FirstDay=FFirstDayNow();FirstDay.bLoaded=Saved.IsValid(); // D46-20261110 (D46-3)
 FirstHourLog.Reset();FirstHourLog.Reserve(64);FhBlinkN=FhClacks=0;bFhFigure=false;FhHow=EFirstHow::Heard; // FIRSTHOUR-20261122
 LoadFirstHour(Saved); // FIRSTHOUR-20261122 (review): the held chores' pay and the morning's steps (optional: an older save has neither)
 if(Saved.IsValid())
 {
  Survey.Load(S47J::Obj(Saved,TEXT("geiger"))); // GEIGER-USE-20261114 (optional)
  QGrade.Load(S47J::Obj(Saved,TEXT("grade")));GradeFileKinds=QGrade.Kinds(); // SCEN-GRADE-20261122 (optional: an older save has none)
  CGuard.Load(S47J::Obj(Saved,TEXT("cguard"))); // SCEN-CATTLEGUARD-20261121 (optional: an older save has none)
  PumpS.Load(S47J::Obj(Saved,TEXT("pump"))); // SCEN-PUMP-20261122 (optional: an older save has none)
  CMan.Load(S47J::Obj(Saved,TEXT("cairnman"))); // SCEN-CAIRN-20261121 (optional: an older save has none)
  SYard.Load(S47J::Obj(Saved,TEXT("schoolyard"))); // SCEN-SCHOOLYARD-20261121 (optional)
  SMan.Load(S47J::Obj(Saved,TEXT("shadowman"))); // SCEN-SHADOWMAN-20261121 (optional)
  Haul.Load(S47J::Obj(Saved,TEXT("haulroad"))); // SCEN-HAULROAD-20261122 (optional)
  Ce5L.Load(S47J::Obj(Saved,TEXT("ce5")));ExN.Load(S47J::Obj(Saved,TEXT("exposed"))); // SCEN-CE5-20261121 (optional)
  RHill.Load(S47J::Obj(Saved,TEXT("redhill"))); // SCEN-REDHILL-20261122 (optional)
  LoadBig(S47J::Obj(Saved,TEXT("big")));
  // TOM-1127-22: the spine's own rows (optional: an older save has none)
  for(const double D:S47J::Nums(Saved,TEXT("spineDone")))if(D>=1&&D<=30)SpineDone.Add(int32(D));
  for(const double D:S47J::Nums(Saved,TEXT("spineSlips")))if(D>=1&&D<=30)SpineSlipsRead.Add(int32(D));
  for(const double D:S47J::Nums(Saved,TEXT("spineOpen")))if(D>=1&&D<=30)SpineOpen.Add(int32(D));
  {
   const TArray<double> MissN=S47J::Nums(Saved,TEXT("spineMissN"));const TArray<FString> MissT=S47J::Strs(Saved,TEXT("spineMissT"));
   for(int32 I=0;I<MissN.Num();++I)if(MissN[I]>=1&&MissN[I]<=30)SpineMissed.Add(int32(MissN[I]),MissT.IsValidIndex(I)?MissT[I].Left(120):FString());
  }
  SpineBeats=S47SpineBeats::Load(S47J::Obj(Saved,TEXT("spineBeats"))); // TOM-1127-22 (s47.spine.Weeks24b; optional: an older save has none)
  // INTEG-FIX-20261201 (s47.tension.Triggers): tonight's offers waiting at their place (optional)
  WaitsLoadedNight=FMath::Clamp(S47J::Int(Saved,TEXT("placeWaitsNight")),0,100000);
  for(const FString& W:S47J::Strs(Saved,TEXT("placeWaits")))if(Ids().Contains(W)&&WaitsLoaded.Num()<32)WaitsLoaded.AddUnique(W);
  const S47J::FObj Last=S47J::Obj(Saved,TEXT("last"));
  for(const FString& Id:Ids()){const int32 D=S47J::Int(Last,*Id,0);if(D>=1&&D<100000)LastDays.Add(Id,D);}
  Serial=FMath::Clamp(S47J::Int(Saved,TEXT("serial")),0,1000000);
  HumorNight=S47J::Int(Saved,TEXT("humor"),-100);
  bEchoArmed=S47J::Bool(Saved,TEXT("echo"));EchoFrom=FMath::Max(0,S47J::Int(Saved,TEXT("echoFrom")));
  AheadNight=FMath::Max(0,S47J::Int(Saved,TEXT("aheadNight")));AheadSeconds=FMath::Clamp(S47J::Num(Saved,TEXT("ahead")),0.,7200.);
  for(const FString& D:S47J::Strs(Saved,TEXT("deeds")))if(!D.IsEmpty()&&D.Len()<200&&Deeds.Num()<6)Deeds.Add(D);
  for(const FString& U:S47J::Strs(Saved,TEXT("uneaseOnce")))if(U==TEXT("name")||U==TEXT("note"))UneaseOnce.AddUnique(U);
  UneaseNight=FMath::Max(0,S47J::Int(Saved,TEXT("uneaseNight")));
  // UNEASE-20261114: when the last piece came, for the gap between two; an older save has none (the gap holds from now on).
  {const double Uc=S47J::Num(Saved,TEXT("uneaseClock"),-1e9);UneaseClock=FMath::IsFinite(Uc)&&Uc>=0&&Uc<1e8?Uc:-1e9;}
  UneaseWarnedNight=FMath::Clamp(S47J::Int(Saved,TEXT("uneaseWarned")),0,100000); // UNEASE-WARN-20261117
  LateNight=FMath::Max(0,S47J::Int(Saved,TEXT("lateNight")));bLate=S47J::Bool(Saved,TEXT("late"));
  MetTotal=FMath::Clamp(S47J::Int(Saved,TEXT("met")),0,10000);GhostNight=FMath::Max(0,S47J::Int(Saved,TEXT("ghostNight")));
  for(const FString& H:S47J::Strs(Saved,TEXT("humorSeen")))if((H==TEXT("car")||H==TEXT("singer")||H==TEXT("crossing")||H==TEXT("pump"))&&!HumorSeen.Contains(H))HumorSeen.Add(H);
  {
   const S47J::FObj U=S47J::Obj(Saved,TEXT("uneaseLast"));
   if(U.IsValid())for(const auto& KV:U->Values){const int32 I=FCString::Atoi(*KV.Key);double N=0;if(I>=0&&I<UneaseCount()&&KV.Value.IsValid()&&KV.Value->TryGetNumber(N)&&N>0&&N<100000)UneaseLast.Add(I,int32(N));}
  }
  for(const double U:S47J::Nums(Saved,TEXT("uneaseDone")))if(U>=0&&U<UneaseCount()&&UneaseDone.Num()<4)UneaseDone.AddUnique(int32(U));
  // CHAIN-1-20261109: tonight's lead as it was drawn, so that a Continue does not move it. An older save has none: drawn again.
  {
   const S47J::FObj L=S47J::Obj(Saved,TEXT("lead"));
   if(L.IsValid())
   {
    FLead T;T.Night=S47J::Int(L,TEXT("night"));T.Kind=S47J::Str(L,TEXT("kind")).Left(32);T.Place=S47J::Str(L,TEXT("place")).Left(64);T.bPointed=S47J::Bool(L,TEXT("pointed"));
    TMap<FString,double> One;One.Add(T.Kind,0.);
    if(T.IsSet()&&T.Night<100000&&LeadKindOf(One)==T.Kind)LeadNow=T;
   }
  }
  WordNight=FMath::Clamp(S47J::Int(Saved,TEXT("wordNight")),0,100000); // CHAIN-5B-20261109: an older save has none (0)
  // M1-FLOOR-20261112: an older save has neither (0): the floor may come tonight, as before it would have been asked.
  FloorNight=FMath::Clamp(S47J::Int(Saved,TEXT("floorNight")),0,100000);NoticedNight=FMath::Clamp(S47J::Int(Saved,TEXT("noticedNight")),0,100000);
  // LOOP-4-20261109: what stood out there and has gone, x, z and night in threes.
  {const TArray<double> P=S47J::Nums(Saved,TEXT("past"));for(int32 I=0;I+2<P.Num()&&Past.Num()<MostPast;I+=3)if(FMath::IsFinite(P[I])&&FMath::IsFinite(P[I+1])&&FMath::Abs(P[I])<1e5&&FMath::Abs(P[I+1])<1e5&&P[I+2]>=1&&P[I+2]<100000)Past.Add({P[I],P[I+1],int32(P[I+2])});}
  for(const auto& V:S47J::Arr(Saved,TEXT("sites")))
  {
   if(!V.IsValid()||V->Type!=EJson::Object)continue;
   const S47J::FObj O=V->AsObject();
   FSite S;S.Kind=S47J::Str(O,TEXT("kind"));S.Variant=S47J::Str(O,TEXT("variant"));S.Place=S47J::Str(O,TEXT("place"));S.Title=S47J::Str(O,TEXT("title"));
   S.Night=S47J::Int(O,TEXT("night"));S.Serial=S47J::Int(O,TEXT("serial"));S.X=S47J::Num(O,TEXT("x"));S.Z=S47J::Num(O,TEXT("z"));S.Yaw=S47J::Num(O,TEXT("yaw"));
   S.Az=S47J::Num(O,TEXT("az"),-1);S.Spread=S47J::Num(O,TEXT("spread"));S.Until=S47J::Num(O,TEXT("until"));
   S.bFound=S47J::Bool(O,TEXT("found"));S.bDone=S47J::Bool(O,TEXT("done"));S.bHeard=S47J::Bool(O,TEXT("heard"));
   // Before a landing's bearing was set as it came down, a bearing on it meant it was known.
   S.bKnown=O->HasField(TEXT("known"))?S47J::Bool(O,TEXT("known")):S.Az>=0;
   // MAP-DONE-CIRCLES-20261124: when its mark was found; an older save's found mark takes the clock it is loaded at
   {const double Mk=S47J::Num(O,TEXT("markAt"),-1);S.MarkAt=FMath::IsFinite(Mk)&&Mk>=0?Mk:-1;}
   if(S.MarkAt<0&&S.Kind==TEXT("burst")&&M&&M->Freeform&&M->Freeform->HasFinding(BurstMarkKey(S.Night)))S.MarkAt=M->Freeform->Clock();
   {const double Ms=S47J::Num(O,TEXT("missedAt"),-1);S.MissedAt=FMath::IsFinite(Ms)&&Ms>=0?Ms:-1;} // EVENTS-WAIT-20261127
   const bool bKind=S.Kind==TEXT("landing")||S.Kind==TEXT("truck")||S.Kind==TEXT("rv")||S.Kind==TEXT("cattle")||S.Kind==TEXT("carcass")||S.Kind==TEXT("houselit")||S.Kind==TEXT("cinema")||S.Kind==TEXT("missing")||S.Kind==TEXT("tracks")||S.Kind==TEXT("burst")||S.Kind==TEXT("bigmark")||S.Kind==TEXT("roadtracks")
    ||S.Kind==TEXT("cairnring")||S.Kind==TEXT("deadbirds") // NIGHT31-PLACES-20261114
    ||(S.Kind==S47Hap::SpineMissKind&&S.MissedAt>=0); // TOM-1127-22: a spine row's miss, pencilled
   S.bRumored=S.bHeard&&S47J::Bool(O,TEXT("rumored"));
   if(bKind&&S.Night>0&&FMath::IsFinite(S.X)&&FMath::IsFinite(S.Z)&&FMath::Abs(S.X)<1e5&&FMath::Abs(S.Z)<1e5&&FMath::IsFinite(S.Until)&&Sites.Num()<16)Sites.Add(S);
  }
  // What was on when it was saved, if it can carry on (S47Hap::Resumable): otherwise it may be drawn again.
  const S47J::FObj Was=S47J::Obj(Saved,TEXT("now"));
  if(Was.IsValid())
  {
   FActive A;A.Id=S47J::Str(Was,TEXT("id"));A.Variant=S47J::Str(Was,TEXT("variant"));A.Place=S47J::Str(Was,TEXT("place")).Left(64);A.Title=S47J::Str(Was,TEXT("title")).Left(120);
   A.Stage=FMath::Clamp(S47J::Int(Was,TEXT("stage")),0,9);A.Serial=S47J::Int(Was,TEXT("serial"));
   A.Age=S47J::Num(Was,TEXT("age"));A.Len=S47J::Num(Was,TEXT("len"));A.X=S47J::Num(Was,TEXT("x"));A.Z=S47J::Num(Was,TEXT("z"));A.Yaw=S47J::Num(Was,TEXT("yaw"));A.Clock=S47J::Num(Was,TEXT("clock"));
   A.At=FVector(S47J::Num(Was,TEXT("ax")),S47J::Num(Was,TEXT("ay")),S47J::Num(Was,TEXT("az")));A.bSeen=S47J::Bool(Was,TEXT("seen"));A.bMet=S47J::Bool(Was,TEXT("met"));A.bDanger=IsDanger(A.Id);
   A.bInside=S47J::Bool(Was,TEXT("inside")); // FIX10-9 (→ M3): an older save has none (false)
   const bool bFinite=FMath::IsFinite(A.Age)&&FMath::IsFinite(A.Len)&&FMath::IsFinite(A.X)&&FMath::IsFinite(A.Z)&&!A.At.ContainsNaN()&&A.Len>0&&A.Len<86400&&FMath::Abs(A.X)<1e5&&FMath::Abs(A.Z)<1e5;
   // A figure on the rise saved with Tom's Nordic or Cosmic, loaded in a build without them (the private TripoNew models are kept
   // out of Git): the shade stands there instead, as a new one would be drawn (FigureFor); without the shade's body either, it is
   // not carried on at all, so that nothing unseen is seen (critic round 7).
   bool bBody=true;
   if(A.Id==TEXT("horizon_figure"))
   {
    if(!A.Variant.IsEmpty()){const TCHAR* P=S47RoadGlimpse::PathOf(A.Variant);if(!P||!S47Hap::Exists(P))A.Variant.Reset();}
    bBody=S47Hap::Exists(S47RoadGlimpse::ShadePath())||!A.Variant.IsEmpty(); // SHADE-NEW-20261203: the shade's body, new or old
   }
   if(Ids().Contains(A.Id)&&S47Hap::Resumable(A.Id,A.Variant)&&bFinite&&bBody){A.Age=FMath::Clamp(A.Age,0.,A.Len);Now=A;}
  }
 }
 if(M&&IsValid(M->Web.Get())&&Scene.Get()!=M->Web.Get()){Props.Reset();Scene=M->Web;}
 if(M)Sight.Init(M);
 // The room's television, carried on: its sound again.
 if(Now.Id==TEXT("room6_tv")&&M&&IsValid(M->Audio)&&!IsEngineExitRequested())M->Audio->TvHiss(Now.At);
 // The counter's own key (S47Keys "counter"), once: through the session, so that a new one finds it too.
 if(M&&!M->Keys.ContainsByPredicate([](const US47Main::FKeyHandler& K){return K.Action==FName(TEXT("counter"));}))
 {
  US47Main* Owner=M;
  M->OnAction(TEXT("counter"),[Owner]{return IsValid(Owner)&&Owner->IsFreeform()&&Owner->Freeform&&Owner->Freeform->Happenings&&Owner->Freeform->Happenings->ToggleCounter();});
 }
}

S47J::FObj FS47Happenings::Save() const
{
 auto O=S47J::New();
 if(!LastDays.IsEmpty()){auto L=S47J::New();for(const auto& KV:LastDays)S47J::Set(L,*KV.Key,KV.Value);S47J::Set(O,TEXT("last"),L);}
 if(Serial>0)S47J::Set(O,TEXT("serial"),Serial);
 if(HumorNight>0)S47J::Set(O,TEXT("humor"),HumorNight);
 if(bEchoArmed){S47J::Set(O,TEXT("echo"),true);S47J::Set(O,TEXT("echoFrom"),EchoFrom);}
 if(AheadSeconds>0){S47J::Set(O,TEXT("aheadNight"),AheadNight);S47J::Set(O,TEXT("ahead"),AheadSeconds);}
 if(!Deeds.IsEmpty())S47J::Set(O,TEXT("deeds"),Deeds);
 if(!UneaseOnce.IsEmpty())S47J::Set(O,TEXT("uneaseOnce"),UneaseOnce);
 if(!UneaseDone.IsEmpty()){TArray<double> Done;for(const int32 U:UneaseDone)Done.Add(U);S47J::Set(O,TEXT("uneaseNight"),UneaseNight);S47J::Set(O,TEXT("uneaseDone"),Done);}
 if(UneaseClock>=0)S47J::Set(O,TEXT("uneaseClock"),UneaseClock); // UNEASE-20261114
 if(UneaseWarnedNight>0)S47J::Set(O,TEXT("uneaseWarned"),UneaseWarnedNight); // UNEASE-WARN-20261117: the night tonight's forewarning came
 if(!UneaseLast.IsEmpty()){auto U=S47J::New();for(const auto& KV:UneaseLast)S47J::Set(U,*FString::FromInt(KV.Key),KV.Value);S47J::Set(O,TEXT("uneaseLast"),U);}
 if(LateNight>0){S47J::Set(O,TEXT("lateNight"),LateNight);if(bLate)S47J::Set(O,TEXT("late"),true);}
 if(MetTotal>0)S47J::Set(O,TEXT("met"),MetTotal);
 if(GhostNight>0)S47J::Set(O,TEXT("ghostNight"),GhostNight);
 if(!HumorSeen.IsEmpty())S47J::Set(O,TEXT("humorSeen"),HumorSeen);
 if(const S47J::FObj Big=SaveBig())S47J::Set(O,TEXT("big"),Big);
 // TOM-1127-22: the spine's own rows
 if(!SpineDone.IsEmpty()){TArray<double> D;for(const int32 N:SpineDone)D.Add(N);S47J::Set(O,TEXT("spineDone"),D);}
 if(!SpineSlipsRead.IsEmpty()){TArray<double> D;for(const int32 N:SpineSlipsRead)D.Add(N);S47J::Set(O,TEXT("spineSlips"),D);}
 if(!SpineOpen.IsEmpty()){TArray<double> D;for(const int32 N:SpineOpen)D.Add(N);S47J::Set(O,TEXT("spineOpen"),D);}
 if(!SpineMissed.IsEmpty()){TArray<double> MissN;TArray<FString> MissT;for(const TPair<int32,FString>& Miss:SpineMissed){MissN.Add(Miss.Key);MissT.Add(Miss.Value);}S47J::Set(O,TEXT("spineMissN"),MissN);S47J::Set(O,TEXT("spineMissT"),MissT);}
 if(const S47J::FObj Beats=S47SpineBeats::Save(SpineBeats))S47J::Set(O,TEXT("spineBeats"),Beats); // TOM-1127-22 (s47.spine.Weeks24b)
 // INTEG-FIX-20261201 (s47.tension.Triggers): tonight's offers waiting at their place, with their night
 if(!PlaceWaits.IsEmpty()&&PlanNight>0){S47J::Set(O,TEXT("placeWaitsNight"),PlanNight);S47J::Set(O,TEXT("placeWaits"),PlaceWaits.Array());}
 else if(!WaitsLoaded.IsEmpty()&&WaitsLoadedNight>0){S47J::Set(O,TEXT("placeWaitsNight"),WaitsLoadedNight);S47J::Set(O,TEXT("placeWaits"),WaitsLoaded);} // (saved again before tonight's plan)
 if(LeadNow.IsSet()){auto L=S47J::New();S47J::Set(L,TEXT("night"),LeadNow.Night);S47J::Set(L,TEXT("kind"),LeadNow.Kind);S47J::Set(L,TEXT("place"),LeadNow.Place);if(LeadNow.bPointed)S47J::Set(L,TEXT("pointed"),true);S47J::Set(O,TEXT("lead"),L);} // CHAIN-1-20261109
 if(WordNight>0)S47J::Set(O,TEXT("wordNight"),WordNight); // CHAIN-5B-20261109
 if(FloorNight>0)S47J::Set(O,TEXT("floorNight"),FloorNight); // M1-FLOOR-20261112
 if(NoticedNight>0)S47J::Set(O,TEXT("noticedNight"),NoticedNight);
 if(!Past.IsEmpty()){TArray<double> P;for(const FStir& X:Past){P.Add(FMath::RoundToDouble(X.X*10)/10);P.Add(FMath::RoundToDouble(X.Z*10)/10);P.Add(X.Night);}S47J::Set(O,TEXT("past"),P);} // LOOP-4-20261109
 if(!Now.Id.IsEmpty()&&!Now.bForced&&S47Hap::Resumable(Now.Id,Now.Variant))
 {
  auto N=S47J::New();
  S47J::Set(N,TEXT("id"),Now.Id);if(!Now.Variant.IsEmpty())S47J::Set(N,TEXT("variant"),Now.Variant);if(!Now.Place.IsEmpty())S47J::Set(N,TEXT("place"),Now.Place);if(!Now.Title.IsEmpty())S47J::Set(N,TEXT("title"),Now.Title);
  S47J::Set(N,TEXT("stage"),Now.Stage);S47J::Set(N,TEXT("serial"),Now.Serial);S47J::Set(N,TEXT("age"),Now.Age);S47J::Set(N,TEXT("len"),Now.Len);
  S47J::Set(N,TEXT("x"),Now.X);S47J::Set(N,TEXT("z"),Now.Z);S47J::Set(N,TEXT("yaw"),Now.Yaw);S47J::Set(N,TEXT("clock"),Now.Clock);
  S47J::Set(N,TEXT("ax"),Now.At.X);S47J::Set(N,TEXT("ay"),Now.At.Y);S47J::Set(N,TEXT("az"),Now.At.Z);
  if(Now.bSeen)S47J::Set(N,TEXT("seen"),true);if(Now.bMet)S47J::Set(N,TEXT("met"),true);
  if(Now.bInside)S47J::Set(N,TEXT("inside"),true); // FIX10-9 (→ M3)
  S47J::Set(O,TEXT("now"),N);
 }
 if(!Sites.IsEmpty())
 {
  TArray<TSharedPtr<FJsonValue>> List;
  for(const FSite& S:Sites)
  {
   auto X=S47J::New();S47J::Set(X,TEXT("kind"),S.Kind);if(!S.Variant.IsEmpty())S47J::Set(X,TEXT("variant"),S.Variant);if(!S.Place.IsEmpty())S47J::Set(X,TEXT("place"),S.Place);S47J::Set(X,TEXT("title"),S.Title);
   S47J::Set(X,TEXT("night"),S.Night);S47J::Set(X,TEXT("serial"),S.Serial);S47J::Set(X,TEXT("x"),S.X);S47J::Set(X,TEXT("z"),S.Z);S47J::Set(X,TEXT("yaw"),S.Yaw);
   S47J::Set(X,TEXT("az"),S.Az);S47J::Set(X,TEXT("spread"),S.Spread);S47J::Set(X,TEXT("until"),S.Until);
   if(S.bFound)S47J::Set(X,TEXT("found"),true);if(S.bDone)S47J::Set(X,TEXT("done"),true);if(S.bHeard)S47J::Set(X,TEXT("heard"),true);
   if(S.bRumored)S47J::Set(X,TEXT("rumored"),true);
   S47J::Set(X,TEXT("known"),S.bKnown);
   if(S.MarkAt>=0)S47J::Set(X,TEXT("markAt"),S.MarkAt); // MAP-DONE-CIRCLES-20261124
   if(S.MissedAt>=0)S47J::Set(X,TEXT("missedAt"),S.MissedAt); // EVENTS-WAIT-20261127
   List.Add(MakeShared<FJsonValueObject>(X));
  }
  O->SetArrayField(TEXT("sites"),List);
 }
 if(const S47J::FObj G=Survey.Save();G.IsValid())S47J::Set(O,TEXT("geiger"),G); // GEIGER-USE-20261114
 if(const S47J::FObj G=QGrade.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("grade"),G); // SCEN-GRADE-20261122
 if(const S47J::FObj G=CGuard.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("cguard"),G); // SCEN-CATTLEGUARD-20261121
 if(const S47J::FObj G=SiegeS.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("siege"),G); // SCEN-SIEGE-20261122
 if(const S47J::FObj G=PumpS.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("pump"),G); // SCEN-PUMP-20261122
 if(const S47J::FObj G=CMan.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("cairnman"),G); // SCEN-CAIRN-20261121
 if(const S47J::FObj G=SYard.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("schoolyard"),G); // SCEN-SCHOOLYARD-20261121
 if(const S47J::FObj G=SMan.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("shadowman"),G); // SCEN-SHADOWMAN-20261121
 if(const S47J::FObj G=Haul.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("haulroad"),G); // SCEN-HAULROAD-20261122
 if(const S47J::FObj G=Ce5L.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("ce5"),G); // SCEN-CE5-20261121
 if(const S47J::FObj G=ExN.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("exposed"),G);
 if(const S47J::FObj G=RHill.Save();G.IsValid()&&G->Values.Num()>0)S47J::Set(O,TEXT("redhill"),G); // SCEN-REDHILL-20261122
 SaveFirstHour(O); // FIRSTHOUR-20261122 (review)
 return O;
}

void FS47Happenings::Stop()
{
 CallGen=S47Hap::NextCallGen(); // ANYWHERE-20261108: no call still on its way is heard by what follows
 Life.Reset();
 PumpStop(); // SCEN-PUMP-20261122: the lift's hold on the view and the hum do not outlive the run
 // SCEN-SHADOWMAN: a forewarning under way (the projector's loop, the Plaza's forced show) does not outlive the run that began it.
 if(!IsEngineExitRequested()&&!GExitPurge){if(bShadowLoop&&IsValid(M)&&IsValid(M->Audio))M->Audio->Stop(TEXT("shadowProjector"),.3f);if(bShadowProj)S47TownRemodel::SetShowForced(TEXT("cinema"),false);bShadowLoop=bShadowProj=false;}
 SiegeStop(); // SCEN-SIEGE-20261122: its own bodies and lamps (nothing at process exit)
 RedHillStop(); // SCEN-REDHILL-20261122: its mist, the camera's grade, the lamp's sag and the legs do not outlive the run (it asks for the engine's exit itself)
 // The big night's hold on SARO's power, the truck's lamps and the motors is let go first, whatever else is.
 EndBigEffects();
 // At process exit the object array may already be gone: IsValid(M) itself faults there (seen in the Reyes and journey runs
 // after the test passed). Only plain state is reset then.
 if(IsEngineExitRequested()||GExitPurge){S47Gaze::ClosePrefix(TEXT("place:"),true);StopSpineFencePale();N3AwayPrevClock=-1.;DriveOutIdleSrc.Reset();DriveOutIdleGain.Reset();DriveOutIdlePan.Reset();bDriveOutIdle=bDriveOutIdleTried=false;Uneasy=FUneasy();bChairUp=false;bDimmed=false;DimLeft=0;LoopsOn.Reset();bGmRoar=false;Now=FActive();Says.Reset();FirstDay.bMotors=false;FirstDay.Later.Reset();return;}
 if(IsValid(M))GradeRelease(); // SCEN-GRADE-20261122: the held legs, the hum and the lamp's flicker given back
 if(bDimmed&&IsValid(M)&&IsValid(M->World)&&!IsEngineExitRequested()){M->World->Trouble.Dim=1;}
 if(!Now.Id.IsEmpty()&&IsValid(M)&&IsValid(M->Audio)&&!IsEngineExitRequested())M->Audio->Stop(TEXT("hapEngine"),.2f);
 if(Uneasy.I>=0&&IsValid(M)&&!IsEngineExitRequested()&&!IsGarbageCollecting())EndUneasy();
 Uneasy=FUneasy();bChairUp=false;
 bDimmed=false;DimLeft=0;
 if(IsValid(M)&&IsValid(M->Audio)&&!IsEngineExitRequested())for(const FString& K:LoopsOn)M->Audio->Stop(K,.3f);
 LoopsOn.Reset();
 // D45-20261110: the counter's hiss where it pegs is its own loop (StepGeiger), not one of a site's.
 if(bGmRoar&&IsValid(M)&&IsValid(M->Audio)&&!IsEngineExitRequested())M->Audio->Stop(S47Hap::GmRoarKey,.1f);
 bGmRoar=false;
 // PLAY-1126-08: the drive-out's idling pickup does not outlive the session (Continue, the menu); it starts over when next drawn
 StopDriveOutIdle(.2);DriveOutAge=-1;DriveOutNearFor=0;DriveOutSightAsks=0;bDriveOutDev=false;
 if(!Now.Id.IsEmpty()&&IsValid(M)&&!IsEngineExitRequested()&&!IsGarbageCollecting())PutAway(Now.Id);
 EndFirstDay(); // D46-20261110: the first day's motors and what its beats had still to do
 S47Gaze::ClosePrefix(TEXT("place:")); // GAZE-20261203: a place still holding the ground as the session goes (Continue, the menu): its gaze line
 StopSpineFencePale();N3AwayPrevClock=-1.;
 Now=FActive();Says.Reset();
 if(!IsEngineExitRequested()&&!IsGarbageCollecting())HideAll();
}

// ---------------------------------------------------------------- what the rhythm reads
bool FS47Happenings::Live(const FString& Id) const
{
 if(!Now.Id.IsEmpty()&&Now.Id==Id)return true;
 const int32 Tonight=M&&M->Freeform?FS47FreeformSession::NightOf(M->Freeform->Clock()):0;
 if(Id==TEXT("clock_ahead"))return AheadSeconds>0&&AheadNight==Tonight;
 if(const TCHAR* Kind=S47Hap::SiteKindOf(Id);*Kind)return SiteOf(Kind)!=nullptr;
 return false;
}
const FString& FS47Happenings::Ground() const{return Now.Id;}
const FString& FS47Happenings::LiveVariant() const{return Now.Variant;}
bool FS47Happenings::HumorTonight() const{return M&&M->Freeform&&HumorNight==FS47FreeformSession::NightOf(M->Freeform->Clock());}
void FS47Happenings::FillRhythm(FS47RhythmNow& Out) const
{
 for(const auto& KV:LastDays)Out.LastDays.Add(FName(*KV.Key),KV.Value);
 // Something humorous at a lot holds nobody else back: it waits for the player, harmless, and goes.
 if(!Now.Id.IsEmpty()&&Now.Id!=TEXT("humor")&&Out.Busy.IsNone())Out.Busy=FName(*Now.Id);
 Out.bHumorTonight=HumorTonight();
}
double FS47Happenings::DashAhead() const{return M&&M->Freeform&&AheadNight==FS47FreeformSession::NightOf(M->Freeform->Clock())?AheadSeconds:0.;}
FString FS47Happenings::DashClock(const US47Main* Main,const FString& Usual)
{
 if(!Main||!Main->IsFreeform()||!Main->Freeform||!Main->Freeform->Active()||!Main->Freeform->Happenings||Usual.IsEmpty())return Usual;
 const double Ahead=Main->Freeform->Happenings->DashAhead();
 return Ahead>0?S47Text::ClockText(FMath::Fmod(Main->Freeform->Clock()+Ahead,86400.),false):Usual;
}
const FS47Happenings::FSite* FS47Happenings::SiteOf(const FString& Kind) const
{
 for(int32 I=Sites.Num()-1;I>=0;--I)if(Sites[I].Kind==Kind)return &Sites[I];
 return nullptr;
}
FS47Happenings::FSite* FS47Happenings::SiteOf(const FString& Kind)
{
 for(int32 I=Sites.Num()-1;I>=0;--I)if(Sites[I].Kind==Kind)return &Sites[I];
 return nullptr;
}
bool FS47Happenings::HasSite(const FString& Kind) const{return SiteOf(Kind)!=nullptr;}
bool FS47Happenings::SiteHere(const FString& Kind,FVector& Out) const
{
 const FSite* S=SiteOf(Kind);
 return S&&WorldOf(S->X,S->Z,Out);
}

bool FS47Happenings::BurstLead(double At0,FString& OutPlace,FString& OutTitle,double& OutClock,int32& OutNight) const
{
 const FSite* S=SiteOf(TEXT("burst"));if(!S||S->Az<0||S->Place.IsEmpty())return false;
 const double At=S->Until-4*86400.; // the burst sets its Until four days on (ArrayBurst)
 if(At0<At||At0>=BurstNoon(At))return false;
 OutPlace=S->Place;OutClock=At;OutNight=S->Night;
 const FS47Places::FDef* D=FS47Places::Def(S->Place);OutTitle=D?FString(D->Title):S->Title;
 return true;
}
FString FS47Happenings::BurstRow(double At0,bool& bOutDone) const
{
 FString Place,Title;double At=0;int32 Night=0;bOutDone=false;
 if(!BurstLead(At0,Place,Title,At,Night))return FString();
 bOutDone=M&&M->Freeform&&M->Freeform->HasFinding(BurstMarkKey(Night));
 const FSite* S=SiteOf(TEXT("burst"));
 // PHOTO-OWN-20261120: no row while the burst keeps its answer to itself (s47.photo.QuietBurst 1); the bearing is in the finding and on the map
 return S47PhotoOwn::BurstRow(S47Hap::ClockText(At),S?S->Az:0.,Title,S47PhotoOwn::QuietBurst());
}
void FS47Happenings::BurstMarkFound(int32 Night,double Clock)
{
 for(FSite& S:Sites)if(S.Kind==TEXT("burst")&&S.Night==Night&&S.MarkAt<0&&FMath::IsFinite(Clock))S.MarkAt=Clock;
}
FString FS47Happenings::BurstMark(double Az)
{
 return FString::Printf(TEXT("Fresh since the burst: the brush is pressed flat in a ring a few yards across, the dust inside it smooth as if swept, and three small holes at its edge, evenly spaced. Standing in it, SARO's dishes are about %.0f degrees behind you, every one of them facing this way."),S47Hap::Bearing(Az+180.));
}

// TOM-BURST-20261117 (Tom, d98: «ARRAY / ... On your map (M).», the map opened twice, nothing to be seen): the burst's place was only a
// small pencil pin and a pale wedge; the sheet opens on the player and frames only a red circle (SS47FieldMap::Construct), and a pin
// off the sheet has no arrow toward it. So whatever the toast promises is a red circle too, round the place, until the noon after:
// framed on the next opening, an arrow at the edge when off it, ticked once its mark is found. Its middle is a step toward SARO, so
// that the place's own question mark is not under the circle's. Pure: false (nothing drawn) outside [At, the noon after) or off the land.
static bool S47HapBurstCircle(double SaroX,double SaroZ,double X,double Z,int32 Night,double At,double Now,bool bDone,S47FieldMap::FSlipCircle& Out,double DoneAt=-1)
{
 Out=S47FieldMap::FSlipCircle();
 if(!FMath::IsFinite(X)||!FMath::IsFinite(Z)||!FMath::IsFinite(Now)||Now<At)return false;
 // MAP-DONE-CIRCLES-20261124 (s47.map.DoneCircles): its mark found (DoneAt; unknown: the burst's own clock), a grey ring (drawn by the
 // sheet) to the 08:00 after it was found, past the burst's noon if need be, then none; not found, red until the noon after
 if(bDone&&S47FieldMap::DoneCirclesOn()){if(S47FieldMap::CircleState(true,DoneAt>=At?DoneAt:At,Now,FS47Happenings::BurstNoon(At))==S47FieldMap::ECircleState::Gone)return false;}
 else if(Now>=FS47Happenings::BurstNoon(At))return false;
 constexpr double BurstRingR=140.; // the narrowest slip's circle (FS47Places::RingFor): the place itself is known
 const FVector2D BurstTo(X,Z),BurstFrom(SaroX,SaroZ);
 const FVector2D BurstMid=BurstTo+(BurstFrom-BurstTo).GetSafeNormal()*FMath::Min(BurstRingR*.4,FVector2D::Distance(BurstFrom,BurstTo));
 FS47Places::FBearing B;B.bTo=B.bRing=true;B.ToX=X;B.ToZ=Z;B.RingX=BurstMid.X;B.RingZ=BurstMid.Y;B.RingR=BurstRingR;
 Out.X=BurstMid.X;Out.Z=BurstMid.Y;Out.R=BurstRingR;Out.bChecked=bDone;Out.Where=FS47Places::SlipWhere(B);
 Out.Label=FString::Printf(TEXT("Night %d array, %s"),Night,*S47Hap::ClockText(At));
 return true;
}

void FS47Happenings::FillMap(FS47MapView& View) const
{
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 const auto* Session=M?M->Freeform.Get():nullptr;
 const auto* Ask=Session&&Session->Predecessor?Session->Predecessor->ActiveAsk(Session->Clock()):nullptr;
 for(const FSite& S:Sites)
 {
  // EVENTS-WAIT-20261127: told of, waited for until dawn, and nobody came: in pencil where it was, missed.
  if(S.MissedAt>=0)
  {
   FS47MapPin P;P.East=S.X;P.South=S.Z-SaroZ;
   const FString What=S.Kind==TEXT("cattle")?TEXT("cattle"):S.Kind==TEXT("houselit")?TEXT("lit window"):S.Kind==TEXT("cinema")?TEXT("Plaza"):S.Kind==TEXT("cairnring")?TEXT("stones"):S.Kind==TEXT("deadbirds")?TEXT("birds"):S.Kind==TEXT("rv")?TEXT("camper"):S.Kind==TEXT("carcass")?TEXT("cow"):S.Kind==TEXT("bigmark")?TEXT("marks"):S.Kind==S47Hap::SpineMissKind?S.Variant:S.Kind; // (TOM-1127-22: the big night's, the spine's rows)
   P.Label=What+TEXT(", missed");P.bHeard=true;View.Pins.Add(P);
   continue;
  }
  if(S.Kind==TEXT("landing")&&S.Az>=0&&S.bKnown)
  {
   FS47MapSector Sec;Sec.Az=S.Az;Sec.Spread=S.Spread;Sec.Label=FString::Printf(TEXT("L%d"),S.Night);
   if(Session&&S.bRumored&&!S.bFound&&!S.bDone&&(S.Until<=0||Session->Clock()<S.Until))
   {
    const bool bMain=Ask&&Ask->Kind==S.Kind&&Ask->X==S.X&&Ask->Z==S.Z;
    Sec.Label+=(bMain?TEXT(" main lead: "):TEXT(" side lead: "))+Spoken(S.Title);
   }
   View.Sectors.Add(Sec);
   if(S.bFound){FS47MapPin P;P.East=S.X;P.South=S.Z-SaroZ;P.Label=TEXT("ring");View.Pins.Add(P);}
  }
  else if((S.Kind==TEXT("truck")||S.Kind==TEXT("rv")||S.Kind==TEXT("carcass")||S.Kind==TEXT("missing"))&&(S.bHeard||S.bFound)&&!S.bDone)
  {
   FS47MapPin P;P.East=S.X;P.South=S.Z-SaroZ;P.Label=S.Kind==TEXT("truck")?TEXT("CB"):S.Kind==TEXT("rv")?TEXT("camper"):S.Kind==TEXT("carcass")?TEXT("cow"):TEXT("pickup");P.bHeard=!S.bFound;View.Pins.Add(P);
  }
  // The big night's mark: the array's bearing to it once known, and the place in pencil until it is found.
  else if(S.Kind==TEXT("bigmark")&&(S.bKnown||S.bFound))
  {
   if(S.Az>=0){FS47MapSector Sec;Sec.Az=S.Az;Sec.Spread=S.Spread;Sec.Label=FString::Printf(TEXT("N%d"),S.Night);View.Sectors.Add(Sec);}
   FS47MapPin P;P.East=S.X;P.South=S.Z-SaroZ;P.Label=TEXT("mark");P.bHeard=!S.bFound;View.Pins.Add(P);
  }
  else if(S.Kind==TEXT("burst")&&S.Az>=0)
  {
   FS47MapSector Sec;Sec.Az=S.Az;Sec.Spread=S.Spread;Sec.Label=FString::Printf(TEXT("B%d"),S.Night);View.Sectors.Add(Sec);
   // BURST-FOLLOW-20261115 (Tom's map: nothing new after the burst): a pencil cross at its place, «array, 22:58», until the noon after.
   const double At=S.Until-4*86400.;
   if(M&&M->Freeform&&M->Freeform->Clock()<BurstNoon(At)){FS47MapPin P;P.East=S.X;P.South=S.Z-SaroZ;P.Label=TEXT("array, ")+S47Hap::ClockText(At);P.bInSector=true;View.Pins.Add(P);}
   S47FieldMap::FSlipCircle Ring;
   const bool bFhRing=S.Variant==TEXT("firsthour")&&FirstHourOn(); // FIRSTHOUR-20261122: the mission's own Fix circle is the ring (FS47Missions::Circle)
   if(!bFhRing&&M&&M->Freeform&&S47HapBurstCircle(SaroX,SaroZ,S.X,S.Z,S.Night,At,M->Freeform->Clock(),M->Freeform->HasFinding(BurstMarkKey(S.Night)),Ring,S.MarkAt))S47FieldMap::AddSlipCircle(View,Ring); // TOM-BURST-20261117
  }
  // The cattle seen in a ring: where they stood and which way their heads were turned, in the player's pencil. The map can be
  // laid against a landing's bearing; nothing says they agree.
  else if(S.Kind==TEXT("cattle")&&S.bFound)
  {
   FS47MapPin P;P.East=S.X;P.South=S.Z-SaroZ;P.Label=FString::Printf(TEXT("cattle %.0f"),S.Az);View.Pins.Add(P);
  }
  // M1-REACH-20261121: told of on the radio, not yet found: a pencil mark where it was said to be.
  else if(S47M1::Reach()&&(S.Kind==TEXT("cattle")||S.Kind==TEXT("houselit")||S.Kind==TEXT("cinema")||S.Kind==TEXT("cairnring")||S.Kind==TEXT("deadbirds"))&&S.bKnown&&!S.bFound&&!S.bDone)
  {
   FS47MapPin P;P.East=S.X;P.South=S.Z-SaroZ;
   P.Label=S.Kind==TEXT("cattle")?TEXT("cattle?"):S.Kind==TEXT("houselit")?TEXT("lit window"):S.Kind==TEXT("cinema")?TEXT("Plaza"):S.Kind==TEXT("cairnring")?TEXT("stones"):TEXT("birds");
   P.bHeard=true;View.Pins.Add(P);
  }
 }
 FillHaulroadMap(View); // SCEN-HAULROAD-20261122: the trail's bearing, the holes
}

// ---------------------------------------------------------------- the world
bool FS47Happenings::Driving() const{return M&&M->World&&M->World->bDriving;}
bool FS47Happenings::Outdoors() const{return M&&M->Freeform&&!(M->Freeform->Taken&&M->Freeform->Taken->Indoors());}
bool FS47Happenings::RoadOfWorld(const FVector& W,double& X,double& Z) const
{
 return M&&M->Web&&S47OpenLand::RoadOf(M->Web->Area(),W.X,W.Z,X,Z);
}
bool FS47Happenings::PlayerRoad(double& X,double& Z) const
{
 if(!M||!M->Player)return false;
 const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr;
 return RoadOfWorld(D?D->Pos:M->Player->Pos,X,Z);
}
bool FS47Happenings::WorldOf(double RoadX,double RoadZ,FVector& Out) const
{
 if(!M||!M->Web)return false;
 const FString Leg=M->Web->Area();
 if(Leg.IsEmpty()||Leg==TEXT("roswell"))return false;
 Out=S47OpenLand::FromRoad(Leg,RoadX,RoadZ);
 const FVector Road=S47Legs::ORIGINS(TEXT("road"));
 double Y=Road.Y+S47RoadTerrain::SurfaceY(RoadX,RoadZ);
 if((Leg==TEXT("saro")||Leg==TEXT("motel"))&&S47OpenLand::InSaroCore(RoadX,RoadZ))Y=S47Legs::SaroFloorAt(Out.X,Out.Z);
 // What the player will stand on, once near enough for it to be measured (as FS47Places seats its props).
 if(M->Player&&M->Player->Floor&&FVector2D::Distance(FVector2D(Out.X,Out.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z))<350)
 {
  const double Fl=M->Player->Floor(Out.X,Out.Z);
  if(FMath::IsFinite(Fl))Y=Fl;
 }
 Out.Y=Y;return true;
}
bool FS47Happenings::OnHighway(double& RoadX,double& RoadZ,double& TruckSpeed) const
{
 if(!Driving())return false;
 const FS47DriveController* D=M->World->CabDrive();if(!D)return false;
 TruckSpeed=D->Speed;
 return RoadOfWorld(D->Pos,RoadX,RoadZ)&&FMath::Abs(RoadX)<9&&RoadZ>-2400&&RoadZ<4200;
}
bool FS47Happenings::CanHearCb() const{return FS47FieldRadio::CbAtHand(M);}
FVector FS47Happenings::Eye() const{return M&&M->Night?M->Night->GlimpseIn(true).Cam.Pos:FVector::ZeroVector;}
bool FS47Happenings::Seen(const FVector& At,double Range,double Deg) const
{
 if(!M||!M->Night)return false;
 return S47Facing(M->Night->GlimpseIn(true).Cam,At,Range,Deg);
}
bool FS47Happenings::LitBy(const FLightOn& L)
{
 if(L.bOwn)return true;
 // Daylight and dusk: the land is lit.
 if(L.Hour>=6.2&&L.Hour<19.6)return true;
 // The lamp's beam, within its reach and its cone (FS47VisitAttention::BeamReach is 25 m).
 if(L.bLamp&&L.LampM<=28&&L.LampDeg<=20)return true;
 // The truck's lights, ahead of it and within their throw.
 if(L.bHeadlights&&L.CarM<=80&&L.CarDeg<=24)return true;
 // Caliche's street lamps.
 if(L.bTown&&L.TownM<=45)return true;
 // Against the sky: what stands with its top above the eye, dark on the stars.
 return L.bSky;
}
// M1-ROOM6SEEN-20261122: room 6's glow card (FProp's only part with s47.m1.Room6Seen on), for the window variant: turned to the player, set a little
// toward them off the wall, grown with the distance (about 1.2 m of glow per 100 m of it, up to 5 times its size), flickering as a screen does
// (two swells a second at most), gone under 35 m where the lit window is plain to see. No searches, no allocations: one part and one material.
void FS47Happenings::Room6Card(FProp& P,bool bWindow)
{
 UStaticMeshComponent* C=P.Parts[0].C.Get();if(!IsValid(C)||!M||!M->Player)return;
 const bool bOn=bWindow&&P.bRoom6Card&&S47M1::Room6Seen();
 const double Dx=M->Player->Pos.X-Now.At.X,Dz=M->Player->Pos.Z-Now.At.Z,Dist=FMath::Sqrt(Dx*Dx+Dz*Dz);
 const bool bShow=bOn&&Dist>35.&&P.bShown;
 if(C->IsVisible()!=bShow)C->SetVisibility(bShow);
 if(!bShow)return;
 const double K=FMath::Clamp(Dist/120.,1.,5.);
 P.Parts[0].Size=FVector(8.*K,1,4.*K);P.Parts[0].At=FVector(0,1.6+1.2*K,0);
 const double Face=Dist>1.?FMath::Atan2(Dx,Dz):0.;
 const double Toward=FMath::Min(6.,Dist*.1)/FMath::Max(1.,Dist);
 // The card alone is posed (toward the player, turned to them); the prop's foot and its lamp stay at the wall, as PoseProp left them.
 const FVector CardFoot(Now.At.X+Dx*Toward,Now.At.Y,Now.At.Z+Dz*Toward);const FProp::FPart& Pt=P.Parts[0];
 const FQuat Turn=S47Three::Euler(0,Face,0);
 double E[16];S47Three::Compose(CardFoot+Turn.RotateVector(Pt.At),Turn*S47Three::Euler(Pt.Pitch,Pt.Yaw,Pt.Roll,TEXT("YXZ")),Pt.Size,E);
 C->SetWorldTransform(S47Three::MatToUE(E));
 const float Swell=float(1.3+.45*FMath::Sin(Now.Age*2.3)+.25*FMath::Sin(Now.Age*5.1+1.)+.15*FMath::Sin(Now.Age*11.3));
 if(UMaterialInstanceDynamic* D=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))D->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(0x8fa8ff)*FMath::Clamp(Swell,.4f,2.f));
}
bool FS47Happenings::SeenLit(const FVector& At,double Range,double Deg,uint32 How,const TCHAR* Own,const TCHAR* Own2) const
{
 return M&&M->Night&&SeenLit(M->Night->GlimpseIn(true).Cam,At,Range,Deg,How,Own,nullptr,Own2);
}
// SCEN-HAULROAD-20261122 (review): the same with the camera the caller has read once (GlimpseIn copies the area and makes its ground each time).
bool FS47Happenings::SeenLit(const FS47Cam& Cam,const FVector& At,double Range,double Deg,uint32 How,const TCHAR* Own,const FS47Obj* OwnObj,const TCHAR* Own2) const
{
 if(!M||!M->Night||!M->Freeform||!M->World||!S47Facing(Cam,At,Range,Deg))return false;
 FLightOn L;L.Hour=S47Hap::HourOf(M->Freeform->Clock());L.bOwn=(How&LitOwn)!=0;
 const FVector To=At-Cam.Pos;const double Dist=To.Size();
 const auto Off=[](const FVector& Dir,const FVector& V){return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Dir.GetSafeNormal(),V.GetSafeNormal()),-1.,1.)));};
 if(!L.bOwn)
 {
  const FS47Flashlight* Lamp=M->Night->Flashlight.Get();
  L.bLamp=Lamp&&Lamp->bOn&&!Lamp->Dead()&&!Driving();L.LampM=Dist;L.LampDeg=Off(Cam.Forward,To);
  if(const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr)
  {
   const FVector Ahead(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading)),Flat(At.X-D->Pos.X,0,At.Z-D->Pos.Z);
   L.bHeadlights=M->World->Trouble.Dim>.5;L.CarM=Flat.Size();L.CarDeg=Off(Ahead,Flat);
  }
  L.bTown=(SituationNow()&S47Hap::NeedTown)!=0;L.TownM=Dist;
  L.bSky=(How&LitSky)!=0&&At.Y>Cam.Pos.Y+.4&&Dist<320;
 }
 if(!LitBy(L))return false;
 // Nothing solid between: the thing itself is not in its own way. From the cab the line starts past the glass and the pillars.
 Sight.IgnoredComponents.Reset();
 if(Own)if(const FProp* P=FindProp(Own))for(const FProp::FPart& Pt:P->Parts)if(Pt.C.IsValid())Sight.IgnoredComponents.Emplace(Pt.C.Get());
 if(Own2)if(const FProp* P=FindProp(Own2))for(const FProp::FPart& Pt:P->Parts)if(Pt.C.IsValid())Sight.IgnoredComponents.Emplace(Pt.C.Get()); // (PLAY-1126-08: the drive-out's driver in its cab)
 // (SCEN-HAULROAD-20261122, the d173 test: the web object the thing is on, every node under it, hidden ones too: the hood's prints are
 // on the truck, whose old exported body, hidden under the Jeep, still stops a line.)
 if(OwnObj&&M->Web)OwnObj->Traverse([this](FS47Obj O){if(const FS47WebNode* N=M->Web->Node(O.I))if(UPrimitiveComponent* C=Cast<UPrimitiveComponent>(N->Comp.Get()))Sight.IgnoredComponents.Emplace(C);});
 // The line ends a little short of the point, on the near side of the wall a window or a door is set in.
 const FVector From=Driving()?Cam.Pos+Cam.Forward*3.:Cam.Pos,End=At-(At-From).GetSafeNormal()*FMath::Min(1.2,Dist*.05);
 // SCEN-N-FIX2-20261122 (the d173 test, stage 5, after the first fix): nor is a hidden helper the point lies inside. The parked truck
 // has its boarding box round it (World.dinerTruckProxy on the pull-off and the diner's lot, yard.objs.truck at SARO, the station's
 // truckSpot: US47World::ParkAt sets it on the truck 0.95 m up; a hidden box about 2.2 x 1.9 x 5.4 m from the ground, mesh g988),
 // and as every web mesh it blocks Visibility (AS47Web: QueryOnly, Visibility blocked, only hidden in game). It holds the whole
 // bonnet, so from any eye beside the truck the line to the hood's prints stopped on its side 0.8 m short of the paint, and no
 // player could find them. It is no node of the truck's, so OwnObj did not cover it. Only with OwnObj, the one thing on another.
 UPrimitiveComponent* Stop=nullptr;
 if(OwnObj&&M->Web)if(UWorld* Wd=M->Web->GetWorld())
 {
  FCollisionQueryParams Q(SCENE_QUERY_STAT(S47SeenOwn),true);Q.bFindInitialOverlaps=true;
  for(const TWeakObjectPtr<UPrimitiveComponent>& Ig:Sight.IgnoredComponents)if(const UPrimitiveComponent* C=Ig.Get())Q.AddIgnoredComponent(C);
  const FVector AtUE=S47Three::ToUE(At);
  for(int32 K=0;K<12;++K)
  {
   FHitResult H;
   if(!Wd->LineTraceSingleByChannel(H,S47Three::ToUE(From),S47Three::ToUE(End),ECC_Visibility,Q))break;
   UPrimitiveComponent* C=H.GetComponent();if(!C)break;
   Q.AddIgnoredComponent(C);
   // (SCEN-K-FIX3-20261122: a part of an area not shown now ClearSight looks past as well: AS47Web::OutOfArea)
   if(M->Web->OutOfArea(C))continue;
   if((!C->IsVisible()||C->bHiddenInGame)&&C->Bounds.GetBox().ExpandBy(5.).IsInside(AtUE)){Sight.IgnoredComponents.Emplace(C);continue;}
   // (glass and haze ClearSight looks through itself; anything else stops the line, kept for the note below)
   const UMaterialInterface* Mat=C->GetMaterial(FMath::Max<int32>(0,H.ElementIndex));float Op=1;if(Mat)Mat->GetScalarParameterValue(TEXT("Opacity"),Op);
   if(Mat&&(Mat->GetBlendMode()==BLEND_Additive||(Mat->GetBlendMode()==BLEND_Translucent&&Op<.5f)))continue;
   Stop=C;break;
  }
 }
 const bool bClear=Sight.ClearSight(From,End);
 Sight.IgnoredComponents.Reset();
 // The first three times a run: what still stops a line to a thing on another (the hood's prints), by name, so a failed find says why.
 static int32 Told=0;
 if(!bClear&&OwnObj&&Told<3)
 {
  ++Told;const int32 Node=Stop&&M->Web?M->Web->NodeOf(Stop):-1;const FS47WebNode* N=Node>=0?M->Web->Node(Node):nullptr;
  UE_LOG(LogS47Happen,Display,TEXT("S47: seen on %s: the line from %.2f %.2f %.2f to %.2f %.2f %.2f stopped by %s (node %d %s, %s, owner %s)"),
   *OwnObj->Name(),From.X,From.Y,From.Z,At.X,At.Y,At.Z,Stop?*Stop->GetName():TEXT("nothing named (ClearSight's own rule)"),Node,N?*N->Name:TEXT("-"),
   Stop?(Stop->IsVisible()&&!Stop->bHiddenInGame?TEXT("shown"):TEXT("hidden")):TEXT("-"),Stop&&Stop->GetOwner()?*Stop->GetOwner()->GetName():TEXT("-"));
 }
 return bClear;
}
// SCHOOLYARD-APRON-20261122 (the d178 test: the chalk seen, never seen lit, from six sides, and nothing said what was in the way): SeenLit's
// line again (the eye GlimpseIn gives, past the glass from the cab, ending short of the point as there) with ClearSight's rules (the prop Own
// looked past, additive and thin translucent stuff looked through, a part of an area not shown looked past), and the first thing that stops it
// named: component, owner, web node, shown or hidden, where it was hit. Empty: the line is clear (then the light is what is wanting).
FString FS47Happenings::SightStop(const FVector& At,const TCHAR* Own) const
{
 if(!M||!M->Night||!M->Web)return FString();
 UWorld* Wd=M->Web->GetWorld();if(!Wd)return FString();
 const FS47GlimpsesIn G=M->Night->GlimpseIn(true);const FS47Cam& Cam=G.Cam;
 const double Dist=(At-Cam.Pos).Size();
 const FVector From=Driving()?Cam.Pos+Cam.Forward*3.:Cam.Pos,End=At-(At-From).GetSafeNormal()*FMath::Min(1.2,Dist*.05);
 FCollisionQueryParams Q(SCENE_QUERY_STAT(S47SightStop),true);Q.bFindInitialOverlaps=true;
 if(Own)if(const FProp* P=FindProp(Own))for(const FProp::FPart& Pt:P->Parts)if(const UPrimitiveComponent* PC=Pt.C.Get())Q.AddIgnoredComponent(PC);
 for(int32 K=0;K<16;++K)
 {
  FHitResult H;
  if(!Wd->LineTraceSingleByChannel(H,S47Three::ToUE(From),S47Three::ToUE(End),ECC_Visibility,Q))return FString();
  UPrimitiveComponent* C=H.GetComponent();
  if(!C)return FString::Printf(TEXT("a hit with no component (the line from %.2f %.2f %.2f to %.2f %.2f %.2f)"),From.X,From.Y,From.Z,End.X,End.Y,End.Z);
  Q.AddIgnoredComponent(C);
  const UMaterialInterface* Mat=C->GetMaterial(FMath::Max<int32>(0,H.ElementIndex));float Op=1;if(Mat)Mat->GetScalarParameterValue(TEXT("Opacity"),Op);
  if(Mat&&(Mat->GetBlendMode()==BLEND_Additive||(Mat->GetBlendMode()==BLEND_Translucent&&Op<.5f)))continue;
  if(M->Web->OutOfArea(C))continue;
  const int32 Node=M->Web->NodeOf(C);const FS47WebNode* N=Node>=0?M->Web->Node(Node):nullptr;
  const FVector Hit=S47Three::ToThree(H.ImpactPoint);
  return FString::Printf(TEXT("%s (owner %s, node %d %s, %s%s, hit at %.2f %.2f %.2f; the line from %.2f %.2f %.2f to %.2f %.2f %.2f)"),*C->GetName(),C->GetOwner()?*C->GetOwner()->GetName():TEXT("-"),
   Node,N?*N->Name:TEXT("-"),C->IsVisible()&&!C->bHiddenInGame?TEXT("shown"):TEXT("hidden"),H.bStartPenetrating?TEXT(", the line starts inside it"):TEXT(""),Hit.X,Hit.Y,Hit.Z,From.X,From.Y,From.Z,End.X,End.Y,End.Z);
 }
 return TEXT("more than sixteen things on the line");
}
FString FS47Happenings::DirectionFrom(const FVector& From,const FVector& To) const
{
 return S47Hap::Compass(FMath::RadiansToDegrees(FMath::Atan2(To.X-From.X,-(To.Z-From.Z))));
}
int32 FS47Happenings::Branches() const
{
 if(!M||!M->Freeform||!M->Freeform->Field)return 0;
 const auto& Wear=M->Freeform->Field->ArrayWear();
 return Wear.bActive?Wear.Restored.Num():0;
}

// The one door to where a night's thing happens (TODO ANYWHERE-20261108): the place catalogue when it is there, otherwise the land's own
// places. Same seed, night, kind and salt: the same answer.
FS47Happenings::FSpot FS47Happenings::Where(const FString& Kind,uint32 All,uint32 Any,uint32 Not,double MinM,double MaxM,float FarShare,uint32 Salt,bool bSameArea,const TArray<FString>* Skip) const
{
 FSpot S;
 auto* F=M?M->Freeform.Get():nullptr;if(!F)return S;
 // CHAIN-1-20261109: tonight's lead starts where it was drawn at dusk, when that still fits where the player is.
 if(const FSpot L=LeadSpot(Kind,MinM,MaxM);L.bSet&&!(Skip&&Skip->Contains(L.Place)))return L; // (s47.spine.HoldPlace: never a held place)
 // HIVE-PLACES-20261201: one the hive's circle promised starts where it was circled.
 if(const FSpot Hs=HiveSpot(Kind,All,Any,Not,MinM,MaxM,bSameArea);Hs.bSet&&!(Skip&&Skip->Contains(Hs.Place)))return Hs;
 if(F->EventPlaces)
 {
  FS47PlaceNeed N;N.Kind=Kind;N.All=ES47PlaceTrait(All);N.Any=ES47PlaceTrait(Any);N.Not=ES47PlaceTrait(Not);N.MinM=MinM;N.MaxM=MaxM;N.FarShare=FarShare;N.bSameArea=bSameArea;
  if(Skip)N.Skip.Append(*Skip);
  const FS47PlacePick P=F->EventPlaces->Pick(N,Salt);
  if(P.IsSet())if(const FS47EventPlace* E=F->EventPlaces->Find(P.Id))
  {
   S.Place=E->Id;S.Title=E->Title;S.X=E->X;S.Z=E->Z;S.bSet=true;
   UE_LOG(LogS47Happen,Verbose,TEXT("S47: happening %s: place %s (%s), %.0f m, roll %.3f%s"),*Kind,*E->Id,*E->Title,P.DistanceM,P.Roll,P.bFar?TEXT(", far"):TEXT(""));
   return S;
  }
 }
 // Until the catalogue answers: open land only, from FS47Places (never the motel), as near the need as it allows.
 const uint32 Land=S47Hap::Bit(ES47PlaceTrait::Open)|S47Hap::Bit(ES47PlaceTrait::Far)|S47Hap::Bit(ES47PlaceTrait::Wash)|S47Hap::Bit(ES47PlaceTrait::Farm);
 if(((All|Any)&Land)==0||!F->Places)return S;
 double Px=0,Pz=0;const bool bPlayer=PlayerRoad(Px,Pz);
 TArray<const FS47Places::FDef*> Fit;
 TArray<FString> Held=F->Director?F->Director->MissionPlaces(FS47FreeformSession::NightOf(F->Clock())):TArray<FString>(); // MISSION-PLACES-20261116
 if(Skip)Held.Append(*Skip);
 Held.Append(S47CaseTokens::HeldTonight(*F)); // CASE-TOKENS-20261202: a recovery team held a day is still to come there
 for(const FS47Places::FDef& D:FS47Places::Defs())
 {
  if(FString(D.Kind)==TEXT("motel")||Held.Contains(FString(D.Id)))continue;
  double X=D.X,Z=D.Z;F->Places->Spot(D.Id,X,Z);
  const double Far=bPlayer?FVector2D::Distance(FVector2D(X,Z),FVector2D(Px,Pz)):1000.;
  if((MinM>0&&Far<MinM)||(MaxM>0&&Far>MaxM))continue;
  Fit.Add(&D);
 }
 if(Fit.IsEmpty())return S;
 const FS47Places::FDef* D=Fit[int32(FS47NightRhythm::Roll(F->Seed(),FS47FreeformSession::NightOf(F->Clock()),S47Hap::SaltOf(Kind)^Salt)*Fit.Num())%Fit.Num()];
 S.Place=FString();S.Title=D->Title;S.X=D->X;S.Z=D->Z;F->Places->Spot(D->Id,S.X,S.Z);S.bSet=true;
 UE_LOG(LogS47Happen,Verbose,TEXT("S47: happening %s: no catalogue answer, the land's own place %s"),*Kind,D->Id);
 return S;
}
// ---------------------------------------------------------------- CHAIN-1-20261109: tonight's lead
FString FS47Happenings::LeadKindOf(const TMap<FString,double>& Drawn)
{
 for(const TCHAR* Id:{TEXT("landing"),TEXT("carcass"),TEXT("missing_person"),TEXT("stranded_rv"),TEXT("cb_stranded")})if(Drawn.Contains(Id))return FString(Id);
 return FString();
}
bool FS47Happenings::LeadFits(double Away,double MinM,double MaxM,bool bPointed)
{
 if(Away<0)return true;
 if(MinM>0&&Away<MinM)return false;
 return bPointed||MaxM<=0||Away<=MaxM;
}
// Drawn once the night's plan is known (from 08:00, so long before the evening's cards): each kind's own need, as its Begin asks it,
// measured from SARO, where the cards are run and the array looks from. No fitting place: no lead, and everything is as before.
void FS47Happenings::DrawLead(int32 Night)
{
 auto* F=M?M->Freeform.Get():nullptr;
 // Loaded with tonight's: kept as it was drawn (a slip may have pointed there already).
 if(LeadNow.IsSet()&&LeadNow.Night==Night&&F&&F->EventPlaces&&F->EventPlaces->Find(LeadNow.Place)&&(LeadNow.bPointed||Plan.Contains(LeadNow.Kind)))return;
 LeadNow=FLead();
 if(Night==6&&SpineLeadOf(Night))
 {
  const FSpot Spot=SpineLandingSpot();
  if(Spot.bSet){LeadNow.Night=Night;LeadNow.Kind=TEXT("landing");LeadNow.Place=Spot.Place;return;}
 }
 // NIGHT-20261110: a kind still in its cooldown (or too early in the month) cannot start tonight, so it is no lead: 8 of 11 leads
 // in the 17-night run pointed at something the rhythm then never let begin.
 TMap<FString,double> Can=Plan;
 if(M&&M->Rhythm&&F&&F->RulesLive())for(auto It=Can.CreateIterator();It;++It)
 {
  // Asked for the hour it is drawn for, with nothing on the ground and no rest: only what holds all night counts here.
  FS47RhythmNow At=M->Rhythm->ReadNow();At.Day=Night;At.Clock=(Night-1)*86400.+It.Value()*3600.;At.Busy=NAME_None;At.RestLeft=0;At.SinceStart=1e9;
  // DARK-OUT-20261117: a lead is out on the land, and where the player will be at its hour is not known now: asked as out there (as MayPointAt).
  At.bAwayOutdoors=true;At.bTheirHoursAway=F->TheirHoursNow(At.Clock,true);
  const FS47Verdict V=M->Rhythm->May(FName(*It.Key()),At);
  if(!V.bMay&&(V.Why==TEXT("cooldown")||V.Why==TEXT("too_early_day")||V.Why==TEXT("off")||V.Why==TEXT("outside_hours")||V.Why==TEXT("tier"))){if(!LeadKindOf(TMap<FString,double>{{It.Key(),0.}}).IsEmpty())UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: %s is no lead tonight (%s %s)"),Night,*It.Key(),*V.Why.ToString(),*V.Detail);It.RemoveCurrent();}
 }
 const FString Kind=LeadKindOf(Can);
 if(Kind.IsEmpty()||!F||!F->EventPlaces||F->InTutorial())return;
 using S47Hap::Bit;
 FS47PlaceNeed N;N.Kind=Kind;
 const uint32 Away=Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro);
 if(Kind==TEXT("landing"))N=S47Hap::LandingNeed(NearK); // (as BeginLanding asks it)
 else if(Kind==TEXT("carcass")){N.Any=ES47PlaceTrait(Bit(ES47PlaceTrait::Farm)|Bit(ES47PlaceTrait::Open));N.Not=ES47PlaceTrait(Away|Bit(ES47PlaceTrait::Indoors));N.MinM=FMath::Max(100.,250.*NearK);N.FarShare=.5f*float(NearK);}
 else if(Kind==TEXT("missing_person")){N.All=ES47PlaceTrait::Far;N.Any=ES47PlaceTrait(Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Road)|Bit(ES47PlaceTrait::Wash));N.Not=ES47PlaceTrait(Away);N.MinM=FMath::Max(250.,500.*NearK);N.FarShare=1.f;}
 else if(Kind==TEXT("stranded_rv")){N.All=ES47PlaceTrait::Far;N.Any=ES47PlaceTrait(Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Wash));N.Not=ES47PlaceTrait(Away|Bit(ES47PlaceTrait::People)|Bit(ES47PlaceTrait::Indoors));N.MinM=FMath::Max(250.,600.*NearK);N.FarShare=1.f;}
 else{N.All=ES47PlaceTrait::Far;N.Any=ES47PlaceTrait(Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Road)|Bit(ES47PlaceTrait::Wash));N.Not=ES47PlaceTrait(Away|Bit(ES47PlaceTrait::Indoors));N.MinM=450;N.FarShare=1.f;}
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 const FS47PlacePick P=F->EventPlaces->PickFor(N,F->Seed(),Night,FVector2D(SaroX,SaroZ),FVector2D::ZeroVector,0x4c454144u);
 if(!P.IsSet()){UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d lead %s: no place fits from SARO, drawn when it starts as before"),Night,*Kind);return;}
 LeadNow.Night=Night;LeadNow.Kind=Kind;LeadNow.Place=P.Id;
 const double* At=Plan.Find(Kind);
 UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d lead: %s at %s, %.0f m from SARO, from %s"),Night,*Kind,*P.Id,P.DistanceM,At?*S47Hap::ClockText(FMath::Fmod(*At,24.)*3600.):TEXT("no hour"));
 // FELT-0212 slice C (S47Ordinary.h, s47.field.Ordinary): about one lead night in four from night 3 the lead is something ordinary at its
 // place (its own field source); the lead is let go, and its happening draws its own place when it starts, as one with no place does.
 // Never the big night's or a spine beat's. A Continue draws the same again (both draws are the seed's).
 if(S47Ordinary::OnLead(M,Night,LeadNow.Kind,LeadNow.Place,BigOwns(Night)||SpineLeadOf(Night)!=nullptr))
 {
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: the lead at %s is an ordinary thing tonight; %s is let go"),Night,*LeadNow.Place,*LeadNow.Kind);
  LeadNow=FLead();
 }
}
// FIELD-SOURCES-20261114 trinn 1: the lead, as drawn (or kept from the save), is the night's first field source, written now. A
// Continue finds it in the register (FS47FieldSources::Ensure); nothing about the lead or the night is changed by it.
void FS47Happenings::LeadSource(int32 Night)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->SourcesLive()||!LeadNow.IsSet()||LeadNow.Night!=Night||!F->EventPlaces)return;
 const FS47EventPlace* E=F->EventPlaces->Find(LeadNow.Place);if(!E)return;
 const double* At=Plan.Find(LeadNow.Kind);
 const TCHAR* Lead=SpineLeadOf(Night);
 const bool bScheduled=Lead&&LeadNow.Kind==Lead;
 const double From=At?(Night-1)*86400.+*At*3600.:-1.;
 const double Until=At?(Night-1)*86400.+(bScheduled?SpineLeadUntil(Night):*At+DrawWindow())*3600.:-1.;
 bool bNew=false;
 const FString Id=F->FieldSources.Ensure(Night,LeadNow.Kind,LeadNow.Place,E->X,E->Z,From,Until,&bNew);
 if(bNew)UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d lead %s at %s is field source %s"),Night,*LeadNow.Kind,*LeadNow.Place,*Id);
}
FS47Happenings::FSpot FS47Happenings::LeadSpot(const FString& Kind,double MinM,double MaxM) const
{
 FSpot S;
 auto* F=M?M->Freeform.Get():nullptr;
 // F10 asks with no least distance (a forced one, wanted where the player is): left as it was.
 if(!F||!F->EventPlaces||MinM<=0||!LeadNow.IsSet()||LeadNow.Kind!=Kind||LeadNow.Night!=FS47FreeformSession::NightOf(F->Clock()))return S;
 const FS47EventPlace* E=F->EventPlaces->Find(LeadNow.Place);if(!E)return S;
 // MISSION-PLACES-20261116: a lead drawn where the planned mission is tonight is drawn again (Where), away from it.
 if(F->Director&&F->Director->MissionHolds(E->Id,LeadNow.Night))return S;
 double Px=0,Pz=0;
 const double Away=PlayerRoad(Px,Pz)?FVector2D::Distance(FVector2D(E->X,E->Z),FVector2D(Px,Pz)):-1.;
 if(!LeadNow.bPointed&&!LeadFits(Away,MinM,MaxM,false)){UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s: tonight's lead place %s does not fit from here (%.0f m), drawn as before"),*Kind,*E->Id,Away);return S;}
 S.Place=E->Id;S.Title=E->Title;S.X=E->X;S.Z=E->Z;S.bSet=true;
 // LEAD-FELT-20261110: pointed at, and the player stands too near it: out past them by that place (S47Hap::LeadOut), not elsewhere.
 if(LeadNow.bPointed&&Away>=0&&Away<MinM){double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);FVector2D Out=S47Hap::LeadOut(FVector2D(Px,Pz),FVector2D(E->X,E->Z),FVector2D(SaroX,SaroZ),MinM);
  // LEAD-FIX-20261110: past the place it would leave the land: on the same bearing back toward SARO instead, never past SARO.
  if(!S47OpenLand::InRim(Out.X,Out.Y,50)){const FVector2D Back=S47Hap::LeadOut(FVector2D(Px,Pz),FVector2D(E->X,E->Z),FVector2D(SaroX,SaroZ),MinM,-1.);if(S47OpenLand::InRim(Back.X,Back.Y,50)&&FVector2D::DotProduct(Back-FVector2D(SaroX,SaroZ),FVector2D(E->X-SaroX,E->Z-SaroZ))>0)Out=Back;else Out=FVector2D(E->X,E->Z);}
  S.X=Out.X;S.Z=Out.Y;}
 // Asked on every try while the rhythm holds it back: said once for each night's place.
 static FString SaidLead;const FString Key=FString::Printf(TEXT("%d/%s/%d"),LeadNow.Night,*E->Id,LeadNow.bPointed?1:0);
 if(SaidLead!=Key){SaidLead=Key;UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s: at tonight's lead place %s (%s), %.0f m%s"),*Kind,*E->Id,*E->Title,Away,LeadNow.bPointed?TEXT(", a slip pointed there"):TEXT(""));}
 return S;
}
const TCHAR* FS47Happenings::FixedPlaceOf(const FString& Id)
{
 if(const FPlaceDef* D=PlaceDef(Id);D&&D->Place&&*D->Place)return D->Place; // (road_flare has none: it is set ahead of the truck)
 if(Id==TEXT("cinema_film"))return TEXT("cinema");
 if(Id==TEXT("room6_tv"))return TEXT("motel");
 return nullptr;
}
bool FS47Happenings::HivePlace(const FString& Id,int32 Night,FString& OutPlace,double& OutX,double& OutZ) const
{
 OutPlace.Empty();OutX=OutZ=0;
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->EventPlaces||Id.IsEmpty())return false;
 const TCHAR* Fixed=FixedPlaceOf(Id);
 FString Want=Fixed?FString(Fixed):FString();
 if(Want.IsEmpty()&&LeadNow.IsSet()&&LeadNow.Night==Night&&LeadNow.Kind==Id)Want=LeadNow.Place;
 if(Want.IsEmpty())return false;
 const FS47EventPlace* P=F->EventPlaces->Find(Want);if(!P)return false;
 OutPlace=P->Id;OutX=P->X;OutZ=P->Z;
 return true;
}
bool FS47Happenings::HiveNeed(const FString& Kind,uint32& OutAll,uint32& OutAny,uint32& OutNot) const
{
 using S47Hap::Bit;
 OutAll=OutAny=OutNot=0;
 const uint32 Away=Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro);
 if(Kind==TEXT("landing")){const FS47PlaceNeed N=S47Hap::LandingNeed(NearK);OutAll=uint32(N.All);OutAny=uint32(N.Any);OutNot=uint32(N.Not);return true;}
 if(Kind==TEXT("cattle_ring")||Kind==TEXT("unease_stare")){OutAny=Bit(ES47PlaceTrait::Farm)|Bit(ES47PlaceTrait::Open);OutNot=Away|Bit(ES47PlaceTrait::Indoors)|Bit(ES47PlaceTrait::Array);return true;}
 if(Kind==TEXT("carcass")){OutAny=Bit(ES47PlaceTrait::Farm)|Bit(ES47PlaceTrait::Open);OutNot=Away|Bit(ES47PlaceTrait::Indoors);return true;}
 if(Kind==TEXT("cb_stranded")){OutAll=Bit(ES47PlaceTrait::Far);OutAny=Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Road)|Bit(ES47PlaceTrait::Wash);OutNot=Away|Bit(ES47PlaceTrait::Indoors);return true;}
 if(Kind==TEXT("stranded_rv")){OutAll=Bit(ES47PlaceTrait::Far);OutAny=Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Wash);OutNot=Away|Bit(ES47PlaceTrait::People)|Bit(ES47PlaceTrait::Indoors);return true;}
 if(Kind==TEXT("missing_person")){OutAll=Bit(ES47PlaceTrait::Far);OutAny=Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Road)|Bit(ES47PlaceTrait::Wash);OutNot=Away;return true;}
 if(Kind==TEXT("array_burst")){OutAll=Bit(ES47PlaceTrait::Far);return true;}
 return false;
}
bool FS47Happenings::HiveSpotFits(uint32 Traits,uint32 All,uint32 Any,uint32 Not,double Away,double MaxM,double Now,double Until)
{
 if((Traits&All)!=All||(Any!=0&&(Traits&Any)==0)||(Traits&Not)!=0)return false;
 if(MaxM>0&&Away>MaxM)return false;
 return FMath::IsFinite(Now)&&FMath::IsFinite(Until)&&Now<=Until;
}
FS47Happenings::FSpot FS47Happenings::HiveSpot(const FString& Kind,uint32 All,uint32 Any,uint32 Not,double MinM,double MaxM,bool bSameArea) const
{
 FSpot S;
 auto* F=M?M->Freeform.Get():nullptr;
 // F10 asks with no least distance (a forced one, wanted where the player is): left as it was.
 if(!F||!F->EventPlaces||MinM<=0||Kind.IsEmpty()||!S47Crosstalk::RealPlacesOn())return S;
 const double ClockNow=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(ClockNow);
 FString PlaceId;double Until=-1;
 for(const FS47HiveEmission& Em:S47Hive::TonightEmissions())
  if(Em.Night==Night&&!Em.ActId.IsNone()&&Em.bBearing&&(Em.Heard==ES47HiveHeard::Caught||Em.Heard==ES47HiveHeard::Followed)&&Em.PlaceId.StartsWith(TEXT("place:"))&&Em.ActId.ToString()==Kind)
  {PlaceId=Em.PlaceId.Mid(6);Until=S47Tension::PromiseUntil(Em.ActClock,S47Crosstalk::FollowAfterS,S47EventsWait::DawnOf(Em.StartClock));break;}
 const FS47EventPlace* E=PlaceId.IsEmpty()?nullptr:F->EventPlaces->Find(PlaceId);
 if(!E||(F->Director&&F->Director->MissionHolds(E->Id,Night)))return S;
 if(SpineHeldPlaces(Night).Contains(E->Id))return S; // (s47.spine.HoldPlace: a spine beat holds it tonight)
 if(S47CaseTokens::HeldTonight(*F).Contains(E->Id))return S; // (CASE-TOKENS-20261202: a recovery team held a day is due there)
 // only where this draw could have gone (its needs, its reach, its area) and while the circle's promise is open; else as before
 if(bSameArea&&(!M->Web||FS47EventPlaces::AreaOf(*E)!=M->Web->Area()))return S;
 double Px=0,Pz=0;
 const double Away=PlayerRoad(Px,Pz)?FVector2D::Distance(FVector2D(E->X,E->Z),FVector2D(Px,Pz)):-1.;
 if(!HiveSpotFits(uint32(E->Traits),All,Any,Not,Away,MaxM,ClockNow,Until))return S;
 S.Place=E->Id;S.Title=E->Title;S.X=E->X;S.Z=E->Z;S.bSet=true;
 // the player too near it: out past them by that place, as a pointed lead (LeadSpot), never past SARO
 if(Away>=0&&Away<MinM)
 {
  double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
  FVector2D Out=S47Hap::LeadOut(FVector2D(Px,Pz),FVector2D(E->X,E->Z),FVector2D(SaroX,SaroZ),MinM);
  if(!S47OpenLand::InRim(Out.X,Out.Y,50)){const FVector2D Back=S47Hap::LeadOut(FVector2D(Px,Pz),FVector2D(E->X,E->Z),FVector2D(SaroX,SaroZ),MinM,-1.);Out=S47OpenLand::InRim(Back.X,Back.Y,50)&&FVector2D::DotProduct(Back-FVector2D(SaroX,SaroZ),FVector2D(E->X-SaroX,E->Z-SaroZ))>0?Back:FVector2D(E->X,E->Z);}
  S.X=Out.X;S.Z=Out.Y;
 }
 static FString SaidHive;const FString Key=FString::Printf(TEXT("%d/%s/%s"),Night,*Kind,*E->Id);
 if(SaidHive!=Key){SaidHive=Key;UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s: at the place its CROSSTALK circle gave, %s (%s), %.0f m"),*Kind,*E->Id,*E->Title,Away);}
 return S;
}
bool FS47Happenings::OutTonight(int32 Night,FString& Event,FString& Title,double& X,double& Z,bool& bAhead) const
{
 bAhead=false;
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||Night<=0)return false;
 // What has come already tonight and nobody has been out to: where it really stands (a landing seen or logged has its own bearing).
 static const TCHAR* const Left[][2]={{TEXT("landing"),TEXT("landing")},{TEXT("carcass"),TEXT("carcass")},{TEXT("missing"),TEXT("missing_person")},{TEXT("rv"),TEXT("stranded_rv")},{TEXT("truck"),TEXT("cb_stranded")},{TEXT("cattle"),TEXT("cattle_ring")}};
 for(const auto& K:Left)
 {
  const FSite* S=SiteOf(FString(K[0]));
  if(!S||S->Night!=Night||S->bFound||S->bDone||S->bKnown)continue;
  Event=K[1];Title=S->Title;X=S->X;Z=S->Z;return true;
 }
 // The one still to come, while it still can: its hour and a half, or the rest of the night once a slip has pointed there (Due).
 if(!LeadNow.IsSet()||LeadNow.Night!=Night||PlanNight!=Night)return false;
 const double* From=Plan.Find(LeadNow.Kind);if(!From)return false;
 if(const int32* Last=LastDays.Find(LeadNow.Kind);Last&&*Last==F->Day())return false;
 // It has come (and was found, or it would have been pointed at above): nothing more to say about it.
 for(const auto& K:Left)if(LeadNow.Kind==K[1]){const FSite* S=SiteOf(FString(K[0]));if(S&&S->Night==Night)return false;}
 const TCHAR* Lead=SpineLeadOf(Night);
 const double Until=Lead&&LeadNow.Kind==Lead?SpineLeadUntil(Night):FMath::Min(30.,LeadNow.bPointed?DangerUntil:*From+DrawWindow());
 if(HourOfNight(F->Clock())>=Until)return false;
 const FS47EventPlace* E=F->EventPlaces?F->EventPlaces->Find(LeadNow.Place):nullptr;if(!E)return false;
 Event=LeadNow.Kind;Title=E->Title;X=E->X;Z=E->Z;bAhead=true;
 return true;
}
void FS47Happenings::PointedTonight(int32 Night)
{
 if(!LeadNow.IsSet()||LeadNow.Night!=Night||LeadNow.bPointed)return;
 LeadNow.bPointed=true;
 UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d lead %s at %s: a slip points there, held to its place until morning"),Night,*LeadNow.Kind,*LeadNow.Place);
}
// CHAIN-5B-20261109: the word of tonight (S47Happenings.h). What a voice can explain away: a thing seen, and roughly which way from SARO.
FString FS47Happenings::WordLine(const FString& Who,const FString& Kind,const FString& Way,bool bAhead)
{
 const TCHAR* Thing=Kind==TEXT("landing")?TEXT("lights coming down slow"):Kind==TEXT("carcass")?TEXT("a cow down and the rest standing off from her")
  :Kind==TEXT("cattle_ring")?TEXT("cattle bunched up in a ring and not grazing"):Kind==TEXT("missing_person")?TEXT("a blue pickup sitting with its door open")
  :Kind==TEXT("stranded_rv")?TEXT("a camper with every light burning"):Kind==TEXT("cb_stranded")?TEXT("a rig on the shoulder with its flashers going"):nullptr;
 if(!Thing)return FString();
 const bool bWay=!Way.IsEmpty();
 if(Who==TEXT("earl"))return bAhead
  ?FString::Printf(TEXT("Then, still chewing: \"Third rancher tonight to call and say his dogs won't come out from under the porch%s. I tell them it's the weather. There isn't any weather.\""),bWay?*FString::Printf(TEXT(", every one of them out to the %s of you people"),*Way):TEXT(""))
  :FString::Printf(TEXT("Then, still chewing: \"Had a woman call in just now about %s, %s. I told her it's the county. She said the county's in bed. She's not wrong.\""),Thing,bWay?*FString::Printf(TEXT("out to the %s of you people"),*Way):TEXT("out past your dishes somewhere"));
 if(Who==TEXT("cb"))return bAhead
  ?FString::Printf(TEXT("Breaker one-nine. Anybody else getting hash on this channel tonight%s? Like somebody keying up and not saying anything."),bWay?*FString::Printf(TEXT(", worst with my nose pointed %s"),*Way):TEXT(""))
  :FString::Printf(TEXT("Breaker one-nine. Anybody else seeing %s, %s? Never mind. Probably the county."),Thing,bWay?*FString::Printf(TEXT("out %s of the dishes"),*Way):TEXT("out past the dishes"));
 if(Who==TEXT("printer"))
 {
  const FString Aim=bWay?TEXT(", BEARING ROUGHLY ")+Way.ToUpper():FString();
  return bAhead?FString::Printf(TEXT("PRINTER / A line by itself under the chart, from the array log: SIDELOBE HASH, LOW ON THE HORIZON%s. PROBABLY TRAFFIC."),*Aim)
   :FString::Printf(TEXT("PRINTER / A line by itself under the chart, from the array log: LOW HORIZON NOISE, INTERMITTENT%s. LOGGED, NOT CLEARED."),*Aim);
 }
 return FString();
}
FString FS47Happenings::WordOfTonight(const FString& Who)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->RulesLive()||F->InTutorial())return FString();
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 const double H=HourOfNight(F->Clock());
 if(Night<=0||WordNight==Night||H<(Who==TEXT("printer")?19.:20.)||H>=29.5)return FString(); // (NIGHT-20261110: the chart comes off before 20, and its line with it)
 FString Event,Title;double X=0,Z=0;bool bAhead=false;
 if(!OutTonight(Night,Event,Title,X,Z,bAhead))return FString();
 // Which way only for what has come, or for what a slip has pointed at already: no word points anywhere the night has not.
 FString Way;
 if(!bAhead||(LeadNow.bPointed&&LeadNow.Night==Night)){double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);Way=S47Hap::Compass(FS47Places::AzimuthOf(SaroX,SaroZ,X,Z));}
 const FString Said=WordLine(Who,Event,Way,bAhead);
 if(Said.IsEmpty())return Said;
 WordNight=Night;
 UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: the word of tonight (%s) from the %s, %s%s"),Night,*Event,*Who,bAhead?TEXT("still to come"):TEXT("come already"),Way.IsEmpty()?TEXT(", no way said"):*FString::Printf(TEXT(", to the %s"),*Way));
 return Said;
}
// MILITARY-20261108: the morning after, they got to a landing's ring first and went over the ground (S47Visitors::Cleared).
static bool S47HapRakedSite(const US47Main* M,const FString& Place,int32 Night)
{
 return M&&M->Freeform&&M->Freeform->Visitors&&!Place.IsEmpty()&&M->Freeform->Visitors->Cleared(Place,Night);
}
void FS47Happenings::UsedPlace(const FString& Place,const FString& Kind) const
{
 if(!Place.IsEmpty()&&M&&M->Freeform&&M->Freeform->EventPlaces)M->Freeform->EventPlaces->Used(Place,Kind);
}

// ---------------------------------------------------------------- what is drawn
FS47Happenings::FProp* FS47Happenings::FindProp(const FString& Kind) const
{
 const FString Here=M&&M->Web?M->Web->Area():FString();
 for(const auto& P:Props)if(P->Kind==Kind&&P->Area==Here)return P.Get();
 return nullptr;
}
void FS47Happenings::PropParts(const FProp* PartsOf,TArray<UPrimitiveComponent*,TInlineAllocator<16>>& OutParts) const
{
 if(PartsOf)for(const FProp::FPart& PpPart:PartsOf->Parts)if(UStaticMeshComponent* PpC=PpPart.C.Get())if(OutParts.Num()<16)OutParts.Add(PpC);
}
// M1-SOFTGLOW-20261122: the town's glow as light in the air. A 128 px elliptical gradient (the way the dish haze and the projector shaft are
// made: S47Image::FromPixels, the web's unlit additive two-sided material, colour in Color), full at the middle, (1-t)^2.4 smoothed, exactly
// nothing at the rim, so the card has no edge. Sodium orange, low: a glow over the roofs, not a lamp. Null when the material is not here.
static UMaterialInstanceDynamic* MakeTownDome(UObject* Outer,uint32 Tint=0xffb878,float Gain=.22f)
{
 UMaterialInterface* Add=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Unlit_Add_2S.M_Web_Unlit_Add_2S"),nullptr,LOAD_NoWarn|LOAD_Quiet);
 if(!Add||!Outer)return nullptr;
 constexpr int32 N=128;
 TArray<FColor> Px;Px.SetNumUninitialized(N*N);
 for(int32 Y=0;Y<N;++Y)for(int32 X=0;X<N;++X)
 {
  const double Dx=(X+.5)/N*2-1,Dy=(Y+.5)/N*2-1,T=FMath::Min(1.,FMath::Sqrt(Dx*Dx+Dy*Dy));
  const double K=1-T,V=K*K*FMath::Pow(K,.4)*(3-2*K);
  const uint8 G=uint8(FMath::RoundToInt(255*FMath::Pow(V,1/2.2)));   // sRGB: decodes to V
  Px[Y*N+X]=FColor(G,G,G,uint8(FMath::RoundToInt(255*V)));
 }
 UTexture2D* Tex=S47Image::FromPixels(Px,N,N);if(!Tex)return nullptr;
 UMaterialInstanceDynamic* D=UMaterialInstanceDynamic::Create(Add,Outer);
 D->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Tint)*Gain);
 D->SetVectorParameterValue(TEXT("MapU"),FLinearColor(1,0,0,0));D->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,1,0,0));
 D->SetScalarParameterValue(TEXT("UseMap"),1.f);D->SetTextureParameterValue(TEXT("Map"),Tex);D->SetScalarParameterValue(TEXT("UseInstanceColor"),0.f);
 return D;
}
// CODEXART-20261122: the school yard's chalk as Codex's four drawings (T_Chalk_1..4, chalk on a transparent square) on flat cards in the yard,
// in place of the grey 6 mm parts; each loaded softly, and if one is missing the parts are as they were. The turn is in quarter turns (0..3), for
// a drawing that lies the wrong way up when first seen (the plane's u is along +x and v along +z in the prop's frame, the drawing's top toward -z).
// TOMTEST-20261125: the running tap (unease 6) this many seconds, ended on the sound's own clock too (no loop through a pause); 0 = old (22 s of the night's clock only)
static TAutoConsoleVariable<float> CvUneaseTapSeconds(TEXT("s47.unease.TapSeconds"),10.f,TEXT("TOMTEST-20261125: the running tap (unease 6, the pour recording on a loop) lasts this many seconds (at most 22) and is stopped on the audio clock as well, so a pause or a lost focus cannot keep it running; 0 = old: 22 s of the night's clock, looping through any pause."),ECVF_Default);
static TAutoConsoleVariable<int32> CvSchoolChalkDecals(TEXT("s47.school.ChalkDecals"),1,TEXT("1: the school yard's chalk drawings are Codex's four chalk pictures (/Game/CodexArt/Chalk) when they are in the build; 0: the drawn grey parts, as before. Read when the prop is first made."),ECVF_Default);
static TAutoConsoleVariable<int32> CvSchoolChalkTurn(TEXT("s47.school.ChalkDecalsTurn"),0,TEXT("Quarter turns (0 to 3) of each chalk picture about its middle, when it lies the wrong way up; read with s47.school.ChalkDecals."),ECVF_Default);
FS47Happenings::FProp* FS47Happenings::Prop(const FString& Kind)
{
 if(FProp* Have=FindProp(Kind))return Have;
 if(!M||!IsValid(M->Web.Get())||!M->Web->IsLoaded()||!IsValid(M->Inter)||IsEngineExitRequested()||IsGarbageCollecting())return nullptr;
 AS47Web* W=M->Web.Get();const FString Here=W->Area();
 using S47Hap::FPiece;using S47Hap::FLampDef;using S47Hap::Exists;using S47Hap::Either;using S47Hap::Cube;using S47Hap::Cyl;using S47Hap::BaseMaterial;
 using S47Hap::RvModel;using S47Hap::RigModel;using S47Hap::RigStandIn;using S47Hap::DriverModel;using S47Hap::HitcherModel;using S47Hap::ConvertibleModel;using S47Hap::ConvertibleStandIn;
 using S47Hap::SingerModel;using S47Hap::SingerStandIn;using S47Hap::HairyModel;using S47Hap::HairyStandIn;using S47Hap::ZetModel;
 using S47Hap::CattleParts;using S47Hap::RingParts;using S47Hap::RvParts;using S47Hap::HandsetParts;using S47Hap::GlowParts;using S47Hap::ZetParts;
 TArray<FPiece> Spec;TArray<FLampDef> Lamps;FString UseId;UMaterialInstanceDynamic* SoftDome=nullptr;TArray<UMaterialInstanceDynamic*> ChalkMats;
 if(Kind==TEXT("cattle")){Spec=CattleParts();UseId=TEXT("ff:hap:cattle");}
 else if(Kind==TEXT("ring")){Spec=RingParts();UseId=TEXT("ff:hap:ring");}
 // D45-20261110: the ring's coals, apart from the ring (they go out long before it weathers away), a dim warm light low over each nest.
 else if(Kind==TEXT("embers")){Spec=S47Hap::EmberParts();for(int32 I=0;I<S47Hap::EmberNests;++I)Lamps.Add({S47Hap::EmberNest(I)+FVector(0,.3,0),0xff6a22,40.f,240.f});}
 else if(Kind==TEXT("rv"))
 {
  if(Exists(RvModel))Spec.Add({RvModel,FVector::ZeroVector,FVector(1),0,0,0,0,0,true});else Spec=RvParts();
  Lamps.Add({FVector(0,2.1,.3),0xffcf8a,9000.f,1400.f});UseId=TEXT("ff:hap:rv");
 }
 else if(Kind==TEXT("rig"))
 {
  if(const TCHAR* Rig=Either(RigModel,RigStandIn))Spec.Add({Rig,FVector::ZeroVector,FVector(1),0,0,0,0,0,true});
  else Spec.Add({Cube,FVector(0,1.6,0),FVector(2.5,3.2,8.5),0,0,0,0x7a2c22,0,true});
  Lamps.Add({FVector(1.3,1.1,-3.2),0xffa23a,2500.f,700.f});Lamps.Add({FVector(-1.3,1.1,-3.2),0xffa23a,2500.f,700.f});
  UseId=TEXT("ff:hap:truck");
 }
 else if(Kind==TEXT("driver")){if(!Exists(DriverModel))return nullptr;Spec.Add({DriverModel,FVector::ZeroVector,FVector(1),0,0,0,0,0,true});UseId=TEXT("ff:hap:truck");}
 else if(Kind==TEXT("handset")){Spec=HandsetParts();UseId=TEXT("ff:hap:truck");}
 else if(Kind==TEXT("hitcher")){if(!Exists(HitcherModel))return nullptr;Spec.Add({HitcherModel,FVector::ZeroVector,FVector(1),0,0,0,0x6a6672u,0,true});UseId=TEXT("ff:hap:hitcher");}
 else if(Kind==TEXT("passer")){Spec=GlowParts(3.2*FS47SkyGlint::DefaultSize,1,0,0xe8f4ea,40.f);Spec.Add({Cyl,FVector(0,-.4,0),FVector(9,.35,9),0,0,0,0x2a2d2e,0,false});Lamps.Add({FVector(0,-3,0),0xd9f2e4,1500000.f,16000.f});}
 else if(Kind==TEXT("lander")){Spec=GlowParts(7*FS47SkyGlint::DefaultSize,3,7,0xfff1d6,60.f);Lamps.Add({FVector(0,-2,0),0xffe6c2,3000000.f,30000.f});}
 else if(Kind==TEXT("car"))
 {
  const TCHAR* Car=Either(ConvertibleModel,ConvertibleStandIn);if(!Car)return nullptr;
  Spec.Add({Car,FVector::ZeroVector,FVector(1),0,0,0,Car==ConvertibleModel?0u:0xe58fb4u,0,true});UseId=TEXT("ff:hap:humor");
 }
 else if(Kind==TEXT("singer"))
 {
  const TCHAR* Man=Either(SingerModel,SingerStandIn);if(!Man)return nullptr;
  Spec.Add({Man,FVector::ZeroVector,FVector(1),0,0,0,Man==SingerModel?0u:0xb9b2a4u,0,true});UseId=TEXT("ff:hap:humor");
 }
 else if(Kind==TEXT("hairy"))
 {
  const TCHAR* Big=Either(HairyModel,HairyStandIn);if(!Big)return nullptr;
  Spec.Add({Big,FVector::ZeroVector,Big==HairyModel?FVector(1):FVector(1.3),0,0,0,Big==HairyModel?0u:0x3d2b1cu,0,false});
 }
 else if(Kind==TEXT("phone")){Spec=S47Hap::PhoneParts();UseId=TEXT("ff:hap:phone");}
 else if(Kind==TEXT("deadcow")){Spec=S47Hap::DeadCowParts();UseId=TEXT("ff:hap:carcass");}
 // TRIPO-1115: Tom's Angus or Charolais (Tools/tripo20261115), pivot on the ground under her middle, head to -z as the drawn one's,
 // in the same ring of flattened grass. Only when the model is here and whole; the caller falls back to the drawn cow.
 else if(Kind==TEXT("deadcow_angus")||Kind==TEXT("deadcow_charolais"))
 {
  const TCHAR* Cow=S47Tripo1115::CowPath(Kind==TEXT("deadcow_angus")?S47Tripo1115::ECow::Angus:S47Tripo1115::ECow::Charolais);
  if(!S47Tripo1115::Load(Cow))return nullptr;
  Spec.Add(S47Hap::DeadCowParts()[0]);Spec.Add({Cow,FVector::ZeroVector,FVector(1),0,0,0,0,0,true});UseId=TEXT("ff:hap:carcass");
 }
 else if(Kind==TEXT("litwin")){Spec=S47Hap::WindowParts();Lamps.Add({FVector(0,0,.6),0xffc27a,2500.f,900.f});}
 else if(Kind==TEXT("cinemalight"))Lamps.Add({FVector(0,1.5,0),0xc8d4ff,6000.f,1600.f});
 else if(Kind==TEXT("tvlight"))
 {
  Lamps.Add({FVector(0,0,0),0x9fb4ff,1500.f,700.f});
  // M1-ROOM6SEEN-20261122: (cvar s47.m1.Room6Seen) the window as light in the air too: one upright card of blue additive light (the town glow's
  // gradient), 8 m by 4 m at the window and made larger with the distance by StepEvent, so that a lit window is a small bright patch from the road.
  SoftDome=S47M1::Room6Seen()?MakeTownDome(M->Web.Get(),0x8fa8ff,1.f):nullptr;
  if(SoftDome)Spec.Add({S47Hap::Plane,FVector(0,2,0),FVector(8,1,4),0,HALF_PI,0,0,0,false});
 }
 // M1-REACH-20261121: the town's glow seen from SARO (BeginGlowOut): a low flat dome of warm light on the horizon, no lamp, no fog, never the sky.
 else if(Kind==TEXT("townglow"))
 {
  // M1-SOFTGLOW-20261122: (cvar s47.m1.SoftGlow) not a ball but one upright card of additive light, 900 m wide and 360 m high, centred on the
  // horizon (its lower half is under the ground), with a gradient that is brightest at the middle and gone at the rim: light in the air.
  // Plane's spread is x by z in the prop's y-up frame; pitched a quarter turn it stands up, z becoming the height.
  SoftDome=S47M1::SoftGlow()?MakeTownDome(M->Web.Get()):nullptr;
  if(SoftDome)Spec.Add({S47Hap::Plane,FVector::ZeroVector,FVector(900,1,360),0,HALF_PI,0,0,0,false});
  else Spec.Add({S47Hap::Ball,FVector::ZeroVector,FVector(320,48,320),0,0,0,0xffb878u,1.8f,false});
 }
 // M1-SHADESEEN-20261122: (cvar s47.m1.ShadeSeen) the far tall shade's back light: one soft additive card of cold light 9 m wide and 8 m high,
 // behind the figure (local -z; +z is the player's side), so that the dark shape stands against something paler at 140 m. Same card as the town's glow.
 else if(Kind==TEXT("shadeglow"))
 {
  SoftDome=MakeTownDome(M->Web.Get(),0xa8bcff,.7f);
  if(!SoftDome)return nullptr;
  Spec.Add({S47Hap::Plane,FVector(0,2.2,-.8),FVector(9,1,8),0,HALF_PI,0,0,0,false});
 }
 else if(Kind==TEXT("dome"))Lamps.Add({FVector(0,0,0),0xffd9a0,900.f,260.f});
 else if(Kind==TEXT("strip")){Spec.Add({Cube,FVector(0,.008,0),FVector(.88,.016,.03),0,0,0,0xffe2b0,30.f,false});Lamps.Add({FVector(0,.05,.12),0xffd9a8,140.f,130.f});}
 // SHADE-NEW-20261203 (s47.cryptid.NewShade): Tom's V2 Shadow Man in its own matte charcoal when the build has it; else the old figure
 // painted near black, as before. The hairy one's stand-in above keeps the old figure.
 else if(Kind==TEXT("shade"))
 {
  const TCHAR* Shade=S47RoadGlimpse::ShadePath();
  if(!Exists(Shade))return nullptr;
  Spec.Add(S47Hap::ShadePiece(Shade));
 }
 // N1110 (N1110-3): the eyes at the window (eyes_window): two big dark glossy eyes with a faint wet glint each, in the suggestion of a
 // pale grey face, mostly dark. Local +z is the side turned to the player (PoseProp's yaw, as the figures'). The glints are faint
 // emissive specks and no lamp, as S47EyeGlint's dots: no light on anything round them (Tom, 6 November).
 else if(Kind==TEXT("eyes"))
 {
  Spec.Add({S47Hap::Ball,FVector(0,0,0),FVector(.36,.46,.17),0,0,0,0x1c1d20u,0,false});
  for(const double Sx:{-1.,1.})
  {
   Spec.Add({S47Hap::Ball,FVector(Sx*.095,.03,.08),FVector(.15,.095,.075),0,0,0,0x030304u,0,false});
   Spec.Add({S47Hap::Ball,FVector(Sx*.075,.055,.115),FVector(.014),0,0,0,0xffffffu,2.5f,false});
  }
 }
 // SCEN-GRADE-20261122 (S47GradePlay.cpp): scenario J's dark round thing on the old grade, its soft orange-red light low round it, on four
 // short legs at the corners of its holes (FS47Grade::HoleSide); the four holes and the gravel fused between them; the glint on the visor.
 else if(Kind==TEXT("gr_craft"))
 {
  for(int32 Gi=0;Gi<4;++Gi)Spec.Add({Cyl,FVector((Gi&1)?1.2:-1.2,.45,(Gi&2)?1.2:-1.2),FVector(.14,.9,.14),0,0,0,0x1b1b1du,0,false});
  Spec.Add({S47Hap::Ball,FVector(0,1.85,0),FVector(4.,2.4,4.),0,0,0,0x131417u,0,false});
  Spec.Add({S47Hap::Ball,FVector(0,1.15,0),FVector(4.3,.26,4.3),0,0,0,0xff5a2eu,6.f,false});
  Spec.Add({S47Hap::Ball,FVector(0,.62,0),FVector(2.4,.1,2.4),0,0,0,0xff7a40u,3.f,false});
  Lamps.Add({FVector(0,.6,0),0xff6a36,20000.f,2600.f}); // (at .65 of it while it stands: S47GradePlay.cpp, PropLamps)
 }
 else if(Kind==TEXT("gr_holes"))
 {
  Spec.Add({Cyl,FVector(0,.008,0),FVector(3.6,.016,3.6),0,0,0,0x1c1712u,0,false});
  Spec.Add({Cyl,FVector(0,.014,0),FVector(2.3,.012,2.3),0,0,0,0x2e2b26u,.18f,false});
  for(int32 Gi=0;Gi<4;++Gi)Spec.Add({Cyl,FVector((Gi&1)?1.2:-1.2,.02,(Gi&2)?1.2:-1.2),FVector(.24,.03,.24),0,0,0,0x040303u,0,false});
  for(int32 Gi=0;Gi<9;++Gi){const double Ga=Gi*2.39996,Gr=.25+.8*FMath::Frac(Gi*.618);Spec.Add({S47Hap::Ball,FVector(FMath::Cos(Ga)*Gr,.022,FMath::Sin(Ga)*Gr),FVector(.035),0,0,0,0xcfe2dcu,.9f,false});}
 }
 else if(Kind==TEXT("gr_visor"))Spec.Add({S47Hap::Ball,FVector::ZeroVector,FVector(.08,.05,.03),0,0,0,0xf4f8ffu,40.f,false});
 else if(Kind==TEXT("rabbits"))Spec=S47Hap::RabbitParts();
 else if(Kind==TEXT("devil"))Spec=S47Hap::DevilParts();
 else if(Kind==TEXT("tracks"))Spec=S47Hap::TrackParts();
 // PHOTO-LOOP-20261122 (S47DriveOut.cpp): the rig with its headlamps and the two red lamps (they light the ground under them), the white
 // reverse lamps apart (lit only while it backs), the gate apart (it stays where it is while the rig moves)
 else if(Kind==S47PhotoLoop::RigKind){Spec=S47Hap::DriveOutRigParts();Lamps.Add({FVector(0,.9,4.6),0xfff0d2,5200.f,2600.f});for(const double Lx:{-.85,.85})Lamps.Add({FVector(Lx,.95,-7.7),0xff2412,1100.f,650.f});}
 else if(Kind==S47PhotoLoop::ReverseKind){for(const double Lx:{-.55,.55})Spec.Add({S47Hap::Ball,FVector(Lx,.95,-7.34),FVector(.09),0,0,0,0xfff6e8u,30.f,false});Lamps.Add({FVector(0,.9,-8.),0xfff2e0,900.f,700.f});}
 else if(Kind==S47PhotoLoop::GateKind)Spec=S47Hap::DriveOutGateParts();
 // PLAY-1126-08 (s47.events.CattleRig2): the rig of real models with the same lamps (the tail lamps light the ground behind the trailer),
 // its white reverse lamps apart and brighter (they throw the light the driver is seen in), and the driver apart in his cab lamp (a low
 // warm light in front of his face: the dash; brighter while it backs, PropLamps). Nothing is built without the models: the caller keeps
 // the old rig then.
 else if(Kind==S47PhotoLoop::Rig2Kind)
 {
  Spec=S47Hap::DriveOutRig2Parts();if(Spec.IsEmpty())return nullptr;
  Lamps.Add({FVector(0,.9,S47Hap::Rig2PickupZ+3.1),0xfff0d2,5200.f,2600.f});for(const double Lx:{-.82,.82})Lamps.Add({FVector(Lx,.8,-7.7),0xff2412,1100.f,650.f});
 }
 else if(Kind==S47PhotoLoop::Reverse2Kind){for(const double Lx:{-.5,.5})Spec.Add({S47Hap::Ball,FVector(Lx,.78,-7.34),FVector(.11),0,0,0,0xfff6e8u,40.f,false});Lamps.Add({FVector(0,1.,-8.2),0xfff2e0,2600.f,1400.f});}
 else if(Kind==S47PhotoLoop::DriverKind)
 {
  if(!Exists(S47Hap::DriverModel))return nullptr;
  Spec.Add({S47Hap::DriverModel,FVector::ZeroVector,FVector(1),0,0,0,0,0,false});
  Lamps.Add({FVector(-.05,1.05,.55),0xffd9a8,120.f,220.f});
 }
 else if(Kind==TEXT("pickup")){if(!Exists(S47Hap::PickupModel))return nullptr;Spec.Add({S47Hap::PickupModel,FVector::ZeroVector,FVector(1),0,0,0,0x2c4a7au,0,true});UseId=TEXT("ff:hap:missing");}
 else if(Kind==TEXT("chair"))Spec=S47Hap::ChairParts();
 // M7, the big night (S47BigNight.cpp): what stands out there for a few seconds, and what it leaves.
 else if(Kind==TEXT("bigglow_column")){Spec=S47Hap::BigColumnParts();Lamps.Add({FVector(0,40,0),0xdfe8ff,80000000.f,250000.f});}
 else if(Kind==TEXT("bigglow_fall")){Spec=S47Hap::GlowParts(24*FS47SkyGlint::DefaultSize,1,0,0xf4fff2,90.f);Lamps.Add({FVector(0,0,0),0xe8f6ff,40000000.f,200000.f});}
 else if(Kind==TEXT("bigglow_rise")){Spec=S47Hap::BigRiseParts();Lamps.Add({FVector(0,0,0),0xfff0d2,20000000.f,150000.f});}
 else if(Kind==TEXT("bigflash"))Lamps.Add({FVector(0,0,0),0xeaf4ff,120000000.f,300000.f});
 else if(Kind==TEXT("bigmark_column")){Spec=S47Hap::BigMarkColumn();UseId=TEXT("ff:hap:bigmark");}
 else if(Kind==TEXT("bigmark_fall")){Spec=S47Hap::BigMarkFall();UseId=TEXT("ff:hap:bigmark");}
 else if(Kind==TEXT("bigmark_rise")){Spec=S47Hap::BigMarkRise();UseId=TEXT("ff:hap:bigmark");}
 else if(Kind==TEXT("stare"))Spec=S47Hap::StareParts();
 else if(Kind==TEXT("carcass")||Kind==TEXT("cg_carcass"))Spec=S47Hap::CarcassParts(); // (SCEN-CATTLEGUARD-20261121: the cattle guard's own, apart)
 else if(Kind==TEXT("cg_cows"))Spec=S47Hap::StareParts(); // SCEN-CATTLEGUARD-20261121: along the fence, every head to the road
 else if(Kind==TEXT("cg_coyotes"))Spec=S47Hap::CoyoteParts();
 else if(Kind==TEXT("cg_strand"))Spec=S47Hap::StrandParts();
 // SCEN-PUMP-20261122 (S47Pump.h): the bucket, the hand on the rim, the rings on the water, the mud where it stood, the can at the bay.
 else if(Kind.StartsWith(TEXT("pump_"))){for(const FS47Pump::FPart& Pt:FS47Pump::PartsOf(Kind))Spec.Add({Pt.Shape==1?Cyl:Pt.Shape==2?S47Hap::Ball:Cube,Pt.At,Pt.Size,Pt.Yaw,Pt.Pitch,Pt.Roll,Pt.Colour,Pt.Glow,false});if(Spec.IsEmpty())return nullptr;}
 // SCEN-SCHOOLYARD-20261121 (S47SchoolYard.h): the chalk drawings, the prints in the sand, the swing, the bell and its post, the yard lamp.
 else if(Kind==TEXT("sy_chalk"))
 {
  Spec=S47Hap::YardChalkParts();
  // The pictures, four cards in a row where the drawn figures were, each 2 m across, a hair over the asphalt (the sight point and the find logic are the prop's, unchanged).
  if(CvSchoolChalkDecals.GetValueOnGameThread()!=0&&Exists(S47Hap::Plane))
  {
   UMaterialInterface* Trans=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Trans.M_Web_Lit_Trans"),nullptr,LOAD_NoWarn|LOAD_Quiet);
   TArray<UMaterialInstanceDynamic*> Made;
   for(int32 I=0;Trans&&I<4;++I)
   {
    const FString Pkg=FString::Printf(TEXT("/Game/CodexArt/Chalk/T_Chalk_%d"),I+1);
    if(!FPackageName::DoesPackageExist(Pkg))break;
    UTexture2D* Tex=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("%s.T_Chalk_%d"),*Pkg,I+1),nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Tex)break;
    UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(Trans,W);
    Mid->SetScalarParameterValue(TEXT("NativeLighting"),1);Mid->SetScalarParameterValue(TEXT("Roughness"),.95f);Mid->SetScalarParameterValue(TEXT("Specular"),.1f);
    Mid->SetScalarParameterValue(TEXT("UseMap"),1);Mid->SetTextureParameterValue(TEXT("Map"),Tex);Mid->SetScalarParameterValue(TEXT("MapIsLinear"),0);
    Mid->SetVectorParameterValue(TEXT("MapU"),FLinearColor(1,0,0,0));Mid->SetVectorParameterValue(TEXT("MapV"),FLinearColor(0,1,0,0));
    Mid->SetVectorParameterValue(TEXT("Color"),FLinearColor::White);Mid->SetScalarParameterValue(TEXT("Opacity"),1.f);
    Made.Add(Mid);
   }
   if(Made.Num()==4)
   {
    Spec.Reset();ChalkMats=Made;
    const double Turn=HALF_PI*double(FMath::Clamp(CvSchoolChalkTurn.GetValueOnGameThread(),0,3));
    for(int32 I=0;I<4;++I)Spec.Add({S47Hap::Plane,FVector(-3.6+2.4*I,.012,0),FVector(2,1,2),Turn,0,0,0,0,false});
   }
  }
 }
 else if(Kind==TEXT("sy_prints"))Spec=S47Hap::YardPrintParts();
 else if(Kind==TEXT("sy_swing"))Spec=S47Hap::YardSwingParts();
 else if(Kind==TEXT("sy_bell"))Spec=S47Hap::YardBellParts();
 else if(Kind==TEXT("sy_bellpost"))Spec=S47Hap::YardBellPostParts();
 else if(Kind==TEXT("sy_lamp")){Spec=S47Hap::YardLampParts();Lamps.Add({FVector(.9,4.3,0),0xffc27a,4500.f,1700.f});}
 else if(Kind==TEXT("window")){Spec=S47Hap::WindowParts();Lamps.Add({FVector(0,0,.6),0xffc27a,1800.f,700.f});}
 else if(Kind==TEXT("darkcar")){if(!Exists(S47Hap::DarkCarModel))return nullptr;Spec.Add({S47Hap::DarkCarModel,FVector::ZeroVector,FVector(1),0,0,0,0x17171au,0,false});}
 // GLIMPSE-ROAD-20261109: the bodies a glimpse or a figure may have (S47RoadGlimpse::PathOf), each its own prop; the shade's stand-in
 // in its near-black, the rest as they come. Tom's Nordic and Cosmic have no eye's dot (S47EyeGlint::ForStatic); the Cosmic one shines
 // all over, with stars in it (S47TripoNew::AddCosmicGlow, below where the parts are made).
 else if(Kind.StartsWith(TEXT("glimpse_")))
 {
  const TCHAR* Body=S47RoadGlimpse::PathOf(Kind.Mid(8));if(!Body||!Exists(Body))return nullptr;
  if(Kind==TEXT("glimpse_shadow"))Spec.Add(S47Hap::ShadePiece(Body)); // (SHADE-NEW-20261203: the old one painted, the new one its own)
  else Spec.Add({Body,FVector::ZeroVector,FVector(1),0,0,0,0u,0,false});
 }
 else if(Kind==TEXT("roadtracks_low")||Kind==TEXT("roadtracks_tall"))Spec=S47Hap::RoadTrackParts(Kind==TEXT("roadtracks_low"));
 // NIGHT31-PLACES-20261114 (S47NightPlaces.cpp): a lamp carried low among the graves, a lamp in the line shack's window (as the lit
 // window's, its own so that the houses' does not hide it), a road flare on the shoulder, the cairn's ring of stones, the dead birds.
 else if(Kind==TEXT("lantern")){Spec.Add({S47Hap::Ball,FVector(0,0,0),FVector(.11,.15,.11),0,0,0,0xffc77au,18.f,false});Lamps.Add({FVector(0,.05,0),0xffb466,320.f,45.f});}
 else if(Kind==TEXT("shacklamp")){Spec=S47Hap::WindowParts();Lamps.Add({FVector(0,0,.6),0xffc27a,1600.f,600.f});}
 else if(Kind==TEXT("flare")){Spec.Add({Cyl,FVector(0,.04,0),FVector(.035,.3,.035),0,0,1.45,0xff3a22u,30.f,false});Spec.Add({S47Hap::Ball,FVector(.14,.05,0),FVector(.07),0,0,0,0xff6a3au,45.f,false});Lamps.Add({FVector(.14,.3,0),0xff4a26,1600.f,110.f});}
 else if(Kind==TEXT("cairnring"))Spec=S47Hap::CairnRingParts();
 // SCEN-CE5-20261121 (S47ExposedPlay.cpp): the one who shines' three small lights (they count), a bulb lit in a dark room or a cab, cattle
 // in a ring every head to its middle, fresh prints round where the player stands (laid one by one, PropPartsUpTo), a ring pressed in
 // the dust, and a cold light behind a figure on a roof (its outline on the roof's edge, never the sky's).
 else if(Kind==TEXT("ex_glow")){Spec=S47Hap::GlowParts(.17,3,.5,0xa8fff0,45.f);Lamps.Add({FVector(0,-1.2,0),0x9ff5e6,9000.f,1600.f});}
 else if(Kind==TEXT("ex_lamp")){Spec.Add({S47Hap::Ball,FVector::ZeroVector,FVector(.13),0,0,0,0xfff0c8u,35.f,false});Lamps.Add({FVector(0,-.1,0),0xffe2b0,2600.f,700.f});}
 else if(Kind==TEXT("ex_cattle"))Spec=S47Hap::ExCattleParts();
 else if(Kind==TEXT("ex_prints"))Spec=S47Hap::ExPrintParts();
 else if(Kind==TEXT("ex_ring"))Spec=S47Hap::ExRingParts();
 else if(Kind==TEXT("ex_back"))Lamps.Add({FVector::ZeroVector,0xa6bcff,1400.f,600.f});
 else if(Kind==TEXT("deadbirds"))Spec=S47Hap::DeadBirdParts();
 // SCEN-REDHILL-20261122 (S47RedHill.h): the red glow at its face with its pulsing lamp, the red point on the ridge seen from far off, and the
 // stripe of dead grass and dead insects up the slope in segments (each laid on its own slope).
 else if(Kind==TEXT("rh_glow")){Spec=S47Hap::GlowParts(FS47RedHill::GlowBallM,1,0,FS47RedHill::RedHex,FS47RedHill::GlowPower);Lamps.Add({FVector::ZeroVector,FS47RedHill::RedHex,FS47RedHill::LampLumens,FS47RedHill::LampRadiusCm});}
 else if(Kind==TEXT("rh_far"))Spec=S47Hap::GlowParts(FS47RedHill::FarBallM,1,0,FS47RedHill::RedHex,FS47RedHill::FarPower);
 else if(Kind.StartsWith(TEXT("rh_stripe"))){for(const FS47RedHill::FPatch& Pa:FS47RedHill::StripeParts(FCString::Atoi(*Kind.Mid(9))))Spec.Add({Pa.bBall?S47Hap::Ball:Cube,Pa.At,Pa.Size,Pa.Yaw,0,0,Pa.Colour,0,false});}
 else if(Kind==TEXT("geiger"))
 {
  // Local to the instrument: x right, y up, z toward the eye. The needle is last (PoseGeiger turns it about its At, its pivot).
  const uint32 Olive=0x3c4636,Face=0xe6dfc4,Red=0xa8322a,Black=0x101010,Probe=0x2a2a2a;
  // PT-WALKIE-20261109 (Tom): his prototype ("pakke tripo3d-1", S47TripoNew::Geiger) is the case when this build has it, standing up
  // with its face to the eye and the dial on that face; else the drawn case with its probe, as before. -S47TripoNewOff: the drawn one.
  const S47TripoNew::FModel* Own=S47TripoNew::Geiger();
  UStaticMesh* Case=Own&&Exists(Own->Path)&&!FParse::Param(FCommandLine::Get(),TEXT("S47TripoNewOff"))?LoadObject<UStaticMesh>(nullptr,Own->Path,nullptr,LOAD_NoWarn|LOAD_Quiet):nullptr;
  // The middle of the case's face, where the dial goes, and the dial's size against the drawn case's.
  FVector Front(0,0,.035);double Dial=1;
  if(Case)
  {
   // Its bounds in its own centimetres (x out of its back, y across, z up, the face toward -x), at a hand-held height and turned a
   // quarter about up so that the face looks at the eye: the face's upper middle, where the dial goes, at the instrument's middle.
   const FBox B=Case->GetBoundingBox();const FVector C=B.GetCenter(),E=B.GetExtent();
   const double S=S47TripoNew::GeigerHeightM*100./FMath::Max(1.,E.Z*2.),K=S/100.,Up=E.Z*.22;
   Spec.Add({Own->Path,FVector(-K*C.Y,-K*(C.Z+Up),K*C.X),FVector(S),UE_DOUBLE_PI/2,0,0,Olive,0,false});
   Front=FVector(0,0,K*E.X);Dial=FMath::Clamp(K*E.Y*2.*.6/.112,.35,1.);
  }
  else
  {
   Spec.Add({Cube,FVector(0,0,0),FVector(.15,.09,.07),0,0,0,Olive,0,false});
   Spec.Add({Cyl,FVector(-.1,-.02,0),FVector(.026,.13,.026),0,0,UE_DOUBLE_PI/2,Probe,0,false});
  }
  // The dial as the drawn case has it, Dial of its size: the cream face, its red end, five ticks, the pivot, and the needle last.
  const auto On=[&Front,Dial](double X,double Y,double Z){return Front+FVector(X*Dial,Y*Dial,Z);};
  Spec.Add({Cube,On(0,.008,.0012),FVector(.112*Dial,.058*Dial,.003),0,0,0,Face,.6f,false});
  Spec.Add({Cube,On(.036,.03,.0028),FVector(.026*Dial,.007*Dial,.002),0,0,-.7,Red,.4f,false});
  for(int32 I=0;I<5;++I){const double A=FMath::Lerp(1.05,-1.05,I/4.);Spec.Add({Cube,On(-FMath::Sin(A)*.043,-.018+FMath::Cos(A)*.043,.0028),FVector(.002,.007*Dial,.002),0,0,A,Black,0,false});}
  Spec.Add({Cyl,On(0,-.018,.004),FVector(.008*Dial,.004,.008*Dial),0,UE_DOUBLE_PI/2,0,Black,0,false});
  Spec.Add({Cube,On(0,-.018,.0042),FVector(.0025,.042*Dial,.002),0,0,0,Black,0,false});
 }
 else if(Kind==TEXT("zet"))
 {
  if(Exists(ZetModel))Spec.Add({ZetModel,FVector::ZeroVector,FVector(1),0,0,0,0,0,true});else Spec=ZetParts();
  UseId=TEXT("ff:hap:humor");
 }
 else return nullptr;
 // (M1-SOFTGLOW-20261122: SoftDome is set by the townglow branch above.)
 auto* Base=LoadObject<UMaterialInterface>(nullptr,BaseMaterial);
 const int32 Parent=Here==TEXT("saro")||Here==TEXT("motel")?W->Handle(TEXT("ext.group")):Here==TEXT("road")||Here==TEXT("diner")?W->Handle(TEXT("world.legs.road.area.group")):-1;
 auto Made=MakeUnique<FProp>();FProp& P=*Made;P.Kind=Kind;P.Area=Here;P.UseId=UseId;
 TMap<uint64,UMaterialInstanceDynamic*> Paint;
 // RIG-NORDIC-COSMIC-20261122 (S47FigureRig): the Nordic and the Cosmic one on their own rig when this build has it; the Cosmic one's
 // light then goes on the rig, and on the static body only if the rig cannot be made (or when s47.alien.RigNordicCosmic shows it).
 // Made now only when s47.alien.RigNordicCosmic asks for it: at 0 its skin, clips and stars are not loaded for a look that hides them
 // (the static body keeps its own light), and ShowProp makes the rig if a later showing asks for it (FProp::bRigLater).
 const bool bRigWanted=S47FigureRig::Wants(Kind,[](const TCHAR* Path){return S47Hap::Exists(Path);});
 const bool bRigNow=bRigWanted&&S47FigureRig::On();
 P.bRigLater=bRigWanted&&!bRigNow;
 for(const FPiece& Pc:Spec)
 {
  if(!Exists(Pc.Mesh))continue;
  auto* Mesh=LoadObject<UStaticMesh>(nullptr,Pc.Mesh,nullptr,LOAD_NoWarn|LOAD_Quiet);if(!Mesh)continue;
  const FName Name=MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(*FString::Printf(TEXT("S47Hap_%s_%s_%d"),*Kind,*Here,P.Parts.Num())));
  auto* C=NewObject<UStaticMeshComponent>(W,Name);C->SetMobility(EComponentMobility::Movable);C->SetupAttachment(W->GetRootComponent());C->SetStaticMesh(Mesh);
  C->SetCastShadow(Pc.Glow<=0&&Kind!=TEXT("geiger"));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCollisionResponseToAllChannels(ECR_Ignore);C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);
  if(SoftDome&&Pc.Mesh==S47Hap::Plane){C->SetCastShadow(false);for(int32 I=0;I<FMath::Max(1,C->GetNumMaterials());++I)C->SetMaterial(I,SoftDome);}
  else if(ChalkMats.IsValidIndex(P.Parts.Num())&&Pc.Mesh==S47Hap::Plane){C->SetCastShadow(false);for(int32 I=0;I<FMath::Max(1,C->GetNumMaterials());++I)C->SetMaterial(I,ChalkMats[P.Parts.Num()]);}
  else if((Pc.Colour!=0||Pc.Glow>0)&&Base)
  {
   const uint64 Key=(uint64(Pc.Colour)<<32)|uint64(FMath::RoundToInt(Pc.Glow*100.f));
   UMaterialInstanceDynamic* Mat=Paint.FindRef(Key);
   if(!Mat)
   {
    Mat=UMaterialInstanceDynamic::Create(Base,W);
    Mat->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Pc.Colour));Mat->SetScalarParameterValue(TEXT("Roughness"),Kind==TEXT("car")?.35f:.88f);Mat->SetScalarParameterValue(TEXT("NativeLighting"),1);
    Mat->SetVectorParameterValue(TEXT("Emissive"),S47Three::Hex(Pc.Colour));Mat->SetScalarParameterValue(TEXT("EmissivePower"),Pc.Glow);
    Paint.Add(Key,Mat);
   }
   for(int32 I=0;I<FMath::Max(1,C->GetNumMaterials());++I)C->SetMaterial(I,Mat);
  }
  // SCEN-READABLE-20261121: a figure is seen far off on purpose (the cairn man at 75 m was culled by distance and never drawn).
  if(S47Hap::IsFigureBody(Kind)){C->bNeverDistanceCull=true;C->LDMaxDrawDistance=0.f;C->SetCachedMaxDrawDistance(0.f);}
  if(Kind==TEXT("rh_far")||Kind==TEXT("rh_glow")){C->bNeverDistanceCull=true;C->LDMaxDrawDistance=0.f;C->SetCachedMaxDrawDistance(0.f);} // SCEN-REDHILL-20261122: seen from far off on purpose
  C->SetVisibility(false);C->RegisterComponent();
  // Zet's dots (Tom, 9 November): any part whose mesh has its eyes measured gets them, hidden until the part is shown.
  S47EyeGlint::AddStaticIfKnown(W,C,P.Glints);
  // SCEN-READABLE-20261121 (Tom: «eyes/sheen catch the light»): the crawler's eyeshine, two small pale-green dots at the front of its
  // head, children of its body (hidden and shown with it). Its eyes are not measured: from the mesh's bounds (its face is +Y, as Zet's).
  if(Kind==TEXT("glimpse_crawler")&&Base)
   if(auto* Dot=LoadObject<UStaticMesh>(nullptr,S47Hap::Ball,nullptr,LOAD_NoWarn|LOAD_Quiet))
   {
    const FBox B=Mesh->GetBoundingBox();const FVector Sz=B.GetSize();
    UMaterialInstanceDynamic* Shine=UMaterialInstanceDynamic::Create(Base,W);
    Shine->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(0xe4ffd2));Shine->SetScalarParameterValue(TEXT("NativeLighting"),1);
    Shine->SetVectorParameterValue(TEXT("Emissive"),S47Three::Hex(0xe4ffd2));Shine->SetScalarParameterValue(TEXT("EmissivePower"),120.f);
    for(const double Side:{-1.,1.})
    {
     auto* E=NewObject<UStaticMeshComponent>(W,MakeUniqueObjectName(W,UStaticMeshComponent::StaticClass(),FName(*FString::Printf(TEXT("S47Hap_%s_%s_shine"),*Kind,*Here))));
     E->SetMobility(EComponentMobility::Movable);E->SetupAttachment(C);E->SetStaticMesh(Dot);E->SetMaterial(0,Shine);E->SetCastShadow(false);
     E->SetCollisionEnabled(ECollisionEnabled::NoCollision);E->SetGenerateOverlapEvents(false);E->SetCanEverAffectNavigation(false);
     E->SetRelativeLocation(FVector(B.GetCenter().X+Side*Sz.X*.07,B.Max.Y-Sz.Y*.05,B.Min.Z+Sz.Z*.62));E->SetAbsolute(false,false,true);E->SetRelativeScale3D(FVector(.055));
     E->SetVisibility(false);E->RegisterComponent();
    }
    UE_LOG(LogS47Happen,Display,TEXT("S47: crawler eyeshine from its bounds %s .. %s"),*B.Min.ToString(),*B.Max.ToString());
   }
  // The Cosmic one's light and stars (PT-NORDIC-COSMIC-20261109), children of its body: hidden with it until it is shown.
  if(S47TripoNew::IsCosmic(Mesh->GetName())&&!bRigNow){S47TripoNew::FCosmicGlow Glow;if(S47TripoNew::AddCosmicGlow(W,C,Glow))P.Cosmic.Add(Glow);}
  FProp::FPart Part;Part.C=C;Part.At=Pc.At;Part.Size=Pc.Size;Part.Yaw=Pc.Yaw;Part.Pitch=Pc.Pitch;Part.Roll=Pc.Roll;Part.bHit=Pc.bHit&&!UseId.IsEmpty();Part.Glow=Pc.Glow>0&&Pc.Size.X==Pc.Size.Y&&Pc.Size.Y==Pc.Size.Z;
  if(Part.bHit&&Parent>=0)
  {
   C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
   const FS47Obj Hit=W->ObjAt(W->AdoptNode(C,Parent,Name.ToString()));
   if(Hit){W->MarkUsable(Hit.I,UseId);W->SetVisible(Hit.I,false);P.Hits.Add(Hit);}
  }
  P.Parts.Add(Part);
 }
 P.bRoom6Card=Kind==TEXT("tvlight")&&SoftDome&&P.Parts.Num()==1;
 for(const FLampDef& L:Lamps)
 {
  auto* Lc=NewObject<UPointLightComponent>(W,MakeUniqueObjectName(W,UPointLightComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HapLamp_%s_%s"),*Kind,*Here)))) ;
  Lc->SetupAttachment(W->GetRootComponent());Lc->SetMobility(EComponentMobility::Movable);Lc->SetIntensityUnits(ELightUnits::Lumens);Lc->SetIntensity(0);
  Lc->SetAttenuationRadius(L.Radius);Lc->SetCastShadows(false);Lc->SetLightColor(S47Three::Hex(L.Colour));Lc->SetVisibility(false);Lc->RegisterComponent();
  FProp::FLamp La;La.L=Lc;La.At=L.At;La.Lumens=L.Lumens;La.Base=S47Three::Hex(L.Colour);P.Lamps.Add(La);
 }
 // Critic round 7: the truck's spots end at 45 m (S47Truck, attenuation 4500), a road glimpse crosses at 60 to 120 m. A body that can
 // be lit (not the shade's near-black) is also on lighting channel 1, and its own spot there, from the truck's lamps, gives it what
 // their beam would give at that distance (FarBeam): the figure shows pale in the far throw, the road and land around it stay dark.
 if(Kind.StartsWith(TEXT("glimpse_"))&&Kind!=TEXT("glimpse_shadow")&&!P.Parts.IsEmpty())
 {
  for(FProp::FPart& Pt:P.Parts)if(UStaticMeshComponent* C=Pt.C.Get())C->SetLightingChannels(true,true,false);
  auto* Sp=NewObject<USpotLightComponent>(W,MakeUniqueObjectName(W,USpotLightComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HapFarBeam_%s_%s"),*Kind,*Here))));
  Sp->SetupAttachment(W->GetRootComponent());Sp->SetMobility(EComponentMobility::Movable);Sp->SetIntensityUnits(ELightUnits::Candelas);Sp->SetIntensity(0);
  Sp->SetLightingChannels(false,true,false);Sp->SetCastShadows(false);Sp->SetIndirectLightingIntensity(0);Sp->SetVolumetricScatteringIntensity(0);
  Sp->SetAffectTranslucentLighting(false);Sp->SetLightColor(FLinearColor(1.f,.9f,.72f));Sp->SetVisibility(false);Sp->RegisterComponent();
  P.FarBeam=Sp;
 }
 // RIG-NORDIC-COSMIC-20261122: the rig over the static body, made now that the body has its light channels (the far beam lights both).
 if(bRigNow&&!P.Parts.IsEmpty())if(UStaticMeshComponent* Fig=P.Parts[0].C.Get())
 {
  P.Rig=FS47FigureRig::Make(W,Fig,Kind);
  if(!P.Rig&&S47TripoNew::IsCosmic(Fig->GetStaticMesh()->GetName())){S47TripoNew::FCosmicGlow Glow;if(S47TripoNew::AddCosmicGlow(W,Fig,Glow))P.Cosmic.Add(Glow);}
 }
 // D37-LAST-20261109: the dust devil is air, not discs. Dust coloured, dense in the middle and soft at the rim, no height fog (so the
 // puffs keep their own shape), a faint glow of their own like the farm's ground fog so that it reads against the land without a lamp.
 if(Kind==TEXT("devil"))for(int32 I=0;I<S47Hap::DevilPuffs;++I)
 {
  auto* F=NewObject<ULocalFogVolumeComponent>(W,MakeUniqueObjectName(W,ULocalFogVolumeComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HapAir_%s_%s"),*Kind,*Here))));
  F->SetupAttachment(W->GetRootComponent());F->SetMobility(EComponentMobility::Movable);
  F->SetRadialFogExtinction((1.1f-.15f*I)*S47Atmos::PocketMaskGain());F->SetFogPhaseG(.35f);
 // FOG-MORE5 (s47.fog.PocketMask): a height mode of 0 made the engine's product of coverages 0 and the volume drew nothing; the height mode is now an even mask.
 {float He,Fo;S47Atmos::PocketHeightMask(0.f,1000.f,He,Fo,TEXT("dust devil"));F->SetHeightFogExtinction(He);F->SetHeightFogFalloff(Fo);}
  F->SetFogAlbedo(FLinearColor(.56f,.47f,.35f));F->SetFogEmissive(FLinearColor(.006f,.005f,.0035f));
  F->SetVisibility(false);F->RegisterComponent();P.Air.Add(F);
 }
 // D45-20261110: the coals' materials, each to glow and fade on its own (StepEmbers); and the smoke over the nests. Tom's Cosmos chimney
 // smoke, small, when it is in this build (Tools/cosmossmoke); otherwise thin wisps of the engine's volumetric air, puff by puff.
 if(Kind==TEXT("embers"))
 {
  for(const TPair<uint64,UMaterialInstanceDynamic*>& Pair:Paint)
  {
   FProp::FCoal Coal;Coal.Mat=Pair.Value;Coal.Col=S47Three::Hex(uint32(Pair.Key>>32));Coal.Glow=float(Pair.Key&0xffffffffu)/100.f;Coal.Phase=P.Coals.Num()*2.3;
   P.Coals.Add(Coal);
  }
  const bool bCosmos=S47Hap::Exists(S47Hap::CosmosSmoke)&&!FParse::Param(FCommandLine::Get(),TEXT("S47CosmosSmokeOff"));
  if(bCosmos)for(int32 I=0;I<S47Hap::EmberNests;++I)
  {
   if(UNiagaraComponent* Fx=S47Fx::Make(W,W->GetRootComponent(),S47Hap::CosmosSmoke,*MakeUniqueObjectName(W,UNiagaraComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HapSmoke_%s_%d"),*Here,I))).ToString()))
   {Fx->SetWorldRotation(FRotator::ZeroRotator);Fx->SetWorldScale3D(FVector(S47Hap::CosmosSmokeScale));Fx->SetVisibility(false);P.Smoke.Add(Fx);}
  }
  if(P.Smoke.IsEmpty())for(int32 I=0;I<S47Hap::EmberNests*S47Hap::WispPuffs;++I)
  {
   auto* Fog=NewObject<ULocalFogVolumeComponent>(W,MakeUniqueObjectName(W,ULocalFogVolumeComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HapWisp_%s"),*Here))));
   Fog->SetupAttachment(W->GetRootComponent());Fog->SetMobility(EComponentMobility::Movable);
   Fog->SetRadialFogExtinction(0.f);Fog->SetFogPhaseG(.45f);
   // FOG-MORE5 (s47.fog.PocketMask): a height mode of 0 made the engine's product of coverages 0 and the volume drew nothing; the height mode is now an even mask.
   {float He,Fo;S47Atmos::PocketHeightMask(0.f,1000.f,He,Fo,TEXT("ember smoke wisps"));Fog->SetHeightFogExtinction(He);Fog->SetHeightFogFalloff(Fo);}
   Fog->SetFogAlbedo(FLinearColor(.5f,.49f,.47f));Fog->SetFogEmissive(FLinearColor::Black);
   Fog->SetVisibility(false);Fog->RegisterComponent();P.Air.Add(Fog);
  }
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening embers in %s: %d coal materials, smoke %s"),*Here,P.Coals.Num(),P.Smoke.IsEmpty()?TEXT("as volumetric wisps"):TEXT("from the Cosmos pack"));
 }
 if(Kind==TEXT("devil"))P.Devil=S47FxPass::Make(W,W->GetRootComponent(),S47FxPass::DustDevil,*MakeUniqueObjectName(W,UNiagaraComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HapDevilFx_%s"),*Here))).ToString());
 if(S47Hap::IsFigureBody(Kind)&&!P.Parts.IsEmpty())P.Rift=S47FxPass::Make(W,W->GetRootComponent(),S47FxPass::Rift,*MakeUniqueObjectName(W,UNiagaraComponent::StaticClass(),FName(*FString::Printf(TEXT("S47HapRiftFx_%s_%s"),*Kind,*Here))).ToString());
 if(P.Parts.IsEmpty()&&P.Lamps.IsEmpty()&&P.Air.IsEmpty()){UE_LOG(LogS47Happen,Warning,TEXT("S47: happening prop %s: nothing could be loaded"),*Kind);return nullptr;}
 if(!UseId.IsEmpty()&&!P.Hits.IsEmpty())
 {
  const TWeakPtr<uint8> Guard=Alive;
  FS47Interactable I;I.Id=UseId;I.Object=P.Hits[0];I.Range=UseId==TEXT("ff:hap:truck")||UseId==TEXT("ff:hap:rv")||UseId==TEXT("ff:hap:missing")?4.5:UseId==TEXT("ff:hap:carcass")?4.:UseId==TEXT("ff:hap:bigmark")?6.:3.2;
  I.Label=[this,Guard,UseId]()->FString
  {
   if(!Guard.IsValid()||!M||!M->Freeform)return FString();
   if(UseId==TEXT("ff:hap:ring"))return SiteOf(TEXT("landing"))?TEXT("Scorched ground / look closer"):FString();
   if(UseId==TEXT("ff:hap:rv"))return SiteOf(TEXT("rv"))?TEXT("Camper / knock"):FString();
   if(UseId==TEXT("ff:hap:cattle"))return SiteOf(TEXT("cattle"))?TEXT("The cattle / look closer"):FString();
   if(UseId==TEXT("ff:hap:hitcher"))return Now.Id==TEXT("hitchhiker")&&Now.Stage<=1?TEXT("The woman / ask where she's going"):FString();
   if(UseId==TEXT("ff:hap:humor"))return Now.Id!=TEXT("humor")?FString():Now.Variant==TEXT("car")?TEXT("Pink convertible / look"):Now.Variant==TEXT("singer")?TEXT("The singer / listen"):Now.Variant==TEXT("pump")?TEXT("The small man / talk"):FString();
   if(UseId==TEXT("ff:hap:phone"))return Now.Id==TEXT("phone_empty")&&Now.Stage==0?TEXT("The phone / answer it"):FString();
   if(UseId==TEXT("ff:hap:carcass"))return SiteOf(TEXT("carcass"))?TEXT("Dead cow / look closer"):FString();
   if(UseId==TEXT("ff:hap:bigmark"))return SiteOf(TEXT("bigmark"))?TEXT("Marked ground / look closer"):FString();
   if(UseId==TEXT("ff:hap:missing")){const FSite* S=SiteOf(TEXT("missing"));return S&&!S->bDone?TEXT("Blue pickup / look inside"):FString();}
   if(UseId==TEXT("ff:hap:truck"))
   {
    const FSite* S=SiteOf(TEXT("truck"));if(!S||S->bDone)return FString();
    return S->Variant==TEXT("wrong")?TEXT("Handset on a fence post / look"):S->Variant==TEXT("empty")?TEXT("Stuck rig / look in the cab"):TEXT("Stuck rig / help dig him out (half an hour)");
   }
   return FString();
  };
  I.Use=[this,Guard,UseId]
  {
   if(!Guard.IsValid())return;
   if(UseId==TEXT("ff:hap:ring"))UseSite(TEXT("landing"));
   else if(UseId==TEXT("ff:hap:rv"))UseSite(TEXT("rv"));
   else if(UseId==TEXT("ff:hap:truck"))UseSite(TEXT("truck"));
   else if(UseId==TEXT("ff:hap:cattle"))UseCattle();
   else if(UseId==TEXT("ff:hap:hitcher"))UseHitcher();
   else if(UseId==TEXT("ff:hap:humor"))UseHumor();
   else if(UseId==TEXT("ff:hap:phone"))UsePhone();
   else if(UseId==TEXT("ff:hap:carcass"))UseSite(TEXT("carcass"));
   else if(UseId==TEXT("ff:hap:missing"))UseSite(TEXT("missing"));
   else if(UseId==TEXT("ff:hap:bigmark"))UseBig();
  };
  I.Examine=I.Label;
  M->Inter->Add(I);
 }
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening prop %s built in %s: %d parts, %d lamps%s"),*Kind,*Here,P.Parts.Num(),P.Lamps.Num(),Parent<0&&!UseId.IsEmpty()?TEXT(", nothing to use in this area"):TEXT(""));
 Props.Add(MoveTemp(Made));
 return Props.Last().Get();
}
// PLAY-1126-08 (S47DriveOut.cpp): the new rig's models are in this build (asked of the packages: a prop that could not be made while the
// area loads says nothing about the build).
bool FS47Happenings::DriveOutModelsHere(bool bDriver){return bDriver?S47Hap::Exists(S47Hap::DriverModel):S47Hap::Exists(S47Hap::PickupModel)&&S47Hap::Exists(S47Hap::StockTrailerModel);}
// PLAY-1126-08 (-S47CattleRigShots, S47DriveOut.cpp): what the drive-out's rig is doing (FProp is whole only here).
bool FS47Happenings::DevDriveOutRig(FVector& RigAt,double& Yaw,double& Age,bool& bNew) const
{
 const FProp* P=FindProp(FString(bDriveOutNew?S47PhotoLoop::Rig2Kind:S47PhotoLoop::RigKind));
 if(!bDriveOutShown||!P||!P->bShown)return false;
 RigAt=P->Foot;Yaw=P->Yaw;Age=DriveOutAge;bNew=bDriveOutNew;
 return true;
}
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
void FS47Happenings::PoseProp(FProp& P,const FVector& Foot,double Yaw,const FQuat& Tilt)
{
 if(P.bPosed&&!P.bLife&&P.Foot.Equals(Foot,.01)&&FMath::IsNearlyEqual(P.Yaw,Yaw,.001)&&Tilt.Equals(FQuat::Identity,1e-4))return;
 P.Foot=Foot;P.Yaw=Yaw;P.Tilt=Tilt;P.bPosed=true; // (D45-20261110: the tilt kept for the coals' wisps, StepEmbers)
 P.bLife=false; // (FIGURE-LIFE-20261122: a body PoseLife breathed in is posed whole again here, as it was)
 const FQuat Turn=Tilt*S47Three::Euler(0,Yaw,0);
 for(FProp::FPart& Pt:P.Parts)
 {
  UStaticMeshComponent* C=Pt.C.Get();if(!IsValid(C))continue;
  const FQuat Q=Turn*S47Three::Euler(Pt.Pitch,Pt.Yaw,Pt.Roll,TEXT("YXZ"));
  double E[16];S47Three::Compose(Foot+Turn.RotateVector(Pt.At),Q,Pt.Glow?Pt.Size*P.GlowK:Pt.Size,E); // (UFO-TWINKLE-20261110: the glow balls at the twinkle's size)
  C->SetWorldTransform(S47Three::MatToUE(E));
 }
 for(FProp::FLamp& L:P.Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetWorldLocation(S47Three::ToUE(Foot+Turn.RotateVector(L.At)));
 // The dust devil's air: each puff on its own slow orbit as the column turns (Yaw), a sphere of 5 m at scale 1 (the engine's unit).
 // (D45-20261110: only the devil's; the coals' wisps rise on their own clock, StepEmbers. Their Cosmos smoke stands on the nests.)
 for(int32 I=0;I<P.Smoke.Num();++I)if(UNiagaraComponent* Fx=P.Smoke[I].Get())Fx->SetWorldLocation(S47Three::ToUE(Foot+Turn.RotateVector(S47Hap::EmberNest(I))));
 if(UNiagaraComponent* Fx=P.Devil.Get())Fx->SetWorldLocation(S47Three::ToUE(Foot));
 if(UNiagaraComponent* Fx=P.Rift.Get())Fx->SetWorldLocation(S47Three::ToUE(Foot));
 if(P.Kind==TEXT("devil"))for(int32 I=0;I<P.Air.Num();++I)if(ULocalFogVolumeComponent* F=P.Air[I].Get())
 {
  const S47Hap::FDevilPuff D=S47Hap::DevilPuff(I,Yaw);
  F->SetWorldLocation(S47Three::ToUE(Foot+Tilt.RotateVector(D.At)));F->SetWorldScale3D(FVector(D.R/5.,D.R/5.,D.H/5.));
 }
 if(P.Kind==TEXT("lander")){P.CraftSeed=uint32(Now.Serial);S47HapCraft::Pose(P,M?M->Web.Get():nullptr,M?M->T:0.);} // UFO-BODIES-20261203: by the act's serial
}
// FIGURE-LIFE-20261122 (S47FigureLife): a figure body posed with its life: Tilt about its feet (the sway, the lean, the scenario's own),
// Scale its breath in the figure's own frame (y up: the parts' places and sizes about the feet). Always posed: the caller asks only when the
// life's pose changed (at most S47FigureLife::Hz while it stands). No string is made (three's YXZ turn of a part is built from three axes).
// The next PoseProp poses it whole again (bLife): a body another event takes over, or one drawn still again (s47.scen.Life 0, far off),
// has no breath left in it.
void FS47Happenings::PoseLife(FProp& P,const FVector& Foot,double Yaw,const FQuat& Tilt,const FVector& Scale)
{
 P.Foot=Foot;P.Yaw=Yaw;P.Tilt=Tilt;P.bPosed=true;P.bLife=true;
 const FQuat Turn=Tilt*S47FigureLife::Ry(Yaw);
 for(FProp::FPart& Pt:P.Parts)
 {
  UStaticMeshComponent* C=Pt.C.Get();if(!IsValid(C))continue;
  const bool bTurned=Pt.Pitch!=0||Pt.Yaw!=0||Pt.Roll!=0;
  const FQuat Q=bTurned?Turn*(S47FigureLife::Ry(Pt.Yaw)*FQuat(FVector(1,0,0),Pt.Pitch)*FQuat(FVector(0,0,1),Pt.Roll)):Turn;
  double E[16];S47Three::Compose(Foot+Turn.RotateVector(Pt.At*Scale),Q,(Pt.Glow?Pt.Size*P.GlowK:Pt.Size)*Scale,E);
  C->SetWorldTransform(S47Three::MatToUE(E));
 }
 for(FProp::FLamp& L:P.Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetWorldLocation(S47Three::ToUE(Foot+Turn.RotateVector(L.At*Scale)));
 if(UNiagaraComponent* Fx=P.Rift.Get())Fx->SetWorldLocation(S47Three::ToUE(Foot));
}
void FS47Happenings::CastGround(TArray<S47Cast::FGround>& Out) const
{
 // PLASTER-CAST-20261114: each site's ground where a print or a mark is laid (RoadTrackParts' prints, RingParts' feet; by the cows
 // of CattleParts), turned with the site as PoseProp turns it
 if(!M||!M->Freeform||!M->Web)return;
 const double Clock=M->Freeform->Clock();
 for(const FSite& S:Sites)
 {
  if(!S47HoofPrints::Live(S.bDone,S.Until,Clock))continue; // HOOF-PRINTS-20261115: the same test as the prints drawn (PlaceSites)
  FVector At;if(!WorldOf(S.X,S.Z,At))continue;
  const FQuat Turn=S47Three::Euler(0,S.Yaw,0);
  S47Cast::FGround G;G.Night=S.Night;G.Until=S.Until>0?S.Until:-1;G.Place=S.Title;
  if(S.Kind==TEXT("roadtracks"))
  {
   const bool bLow=S.Variant==TEXT("low");
   G.Ref=FString::Printf(TEXT("road_tracks_d%d"),S.Night);G.Kind=TEXT("road_glimpse");G.TagKey=G.Ref;
   G.Who=bLow?S47Dossier::EKind::Low:S47Dossier::EKind::Tall;G.Shape=bLow?S47Cast::EShape::Low:S47Cast::EShape::Tall;
   G.At=At+Turn.RotateVector(bLow?FVector(-.1,0,1.7):FVector(.13,0,1.45));
  }
  else if(S.Kind==TEXT("landing"))
  {
   if(S47HapRakedSite(M,S.Place,S.Night))continue;
   // the nearest of the ring's four pressed feet (RingParts' Feet)
   const FVector Feet[4]={FVector(-2.1,0,-1.8),FVector(2.1,0,-1.9),FVector(2.2,0,2.0),FVector(-2.0,0,2.1)};
   const FVector Me=M->Player?M->Player->Pos:At;
   FVector Best=At+Turn.RotateVector(Feet[0]);
   for(const FVector& F:Feet){const FVector W=At+Turn.RotateVector(F);if(FVector2D::Distance(FVector2D(W.X,W.Z),FVector2D(Me.X,Me.Z))<FVector2D::Distance(FVector2D(Best.X,Best.Z),FVector2D(Me.X,Me.Z)))Best=W;}
   G.Ref=FString::Printf(TEXT("landing_d%d"),S.Night);G.Kind=TEXT("landing");G.Shape=S47Cast::EShape::Pad;G.At=Best;
  }
  else if(S.Kind==TEXT("cattle"))
  {
   // their hoof prints in the trampled ground just outside the ring of cows (CattleParts stand at about 4.6 m; the prints have no prop)
   G.Ref=FString::Printf(TEXT("cattle_ring_d%d"),S.Night);G.Kind=TEXT("cattle_ring");G.Shape=S47Cast::EShape::Hoof;
   // HOOF-PRINTS-20261115: drawn there now (CattleHoofAt, PlaceSites); on hard ground there is no print to pour into
   CattleHoofAt(S,At,G.At,G.bHard);
  }
  else continue;
  Out.Add(G);
 }
 PumpCastGround(Out); // COW-TRACKS-20261122
}
void FS47Happenings::PhotoSubjects(TArray<FPhotoSubject>& Out) const
{
 // D48-20261110: the props that are drawn in the area the player is in, with the box round their drawn parts.
 if(!M||!IsValid(M->Web.Get()))return;
 for(const auto& P:Props)
 {
  if(!P||!P->bShown||P->Area!=M->Web->Area())continue;
  if(P->Kind==TEXT("shadeglow"))continue; // only a backlight card for the far shade, never a subject of its own (trail camera)
  FPhotoSubject S;S.Kind=P->Kind;
  for(const FProp::FPart& Pt:P->Parts)
  {
   const UStaticMeshComponent* C=Pt.C.Get();
   if(!IsValid(C)||!C->IsRegistered()||!C->IsVisible()||C->bHiddenInGame)continue;
   S.Box+=C->Bounds.GetBox();S.Parts.Add(C);
  }
  // TOM-PHOTOCLAIM-20261117: a lamp-only prop (the TV's light, the cinema's) is in the photograph by its light
  for(const FProp::FLamp& L:P->Lamps)if(const UPointLightComponent* Lit=L.L.Get())if(Lit->IsRegistered()&&Lit->IsVisible()&&Lit->Intensity>0)S.Lights.Add(Lit->GetComponentLocation());
  if((S.Box.IsValid&&S.Parts.Num())||S.Lights.Num())Out.Add(MoveTemp(S));
 }
 HaulroadPhotoSubjects(Out); // SCEN-HAULROAD-20261122: the figures on the road south of Caliche (glimpse_petare)
}
// FIRSTHOUR-20261122 (S47FirstDay.cpp, FS47Missions::FirstHourFigure): the small figure in the Alderete barn's hay door, the first night's
// one strange thing on film, too small for the print from the pasture fence (the enlarger's: FS47FreeformDirector::TagPhoto). A faint
// pale of its own so that it reads on the negative; no light that lifts the barn or the ground.
bool FS47Happenings::FirstHourFigure(bool bShow,const FVector& Foot,double Yaw)
{
 static const FString Kind(TEXT("glimpse_quarouble"));
 if(!bShow)
 {
  if(bFhFigure)if(FProp* P=FindProp(Kind)){PropSheen(*P,0,0.f);ShowProp(*P,false);}
  bFhFigure=false;return false;
 }
 FProp* P=FindProp(Kind);
 if(!P)P=Prop(Kind);
 if(!P){UE_LOG(LogS47Happen,Display,TEXT("S47: first hour: no figure model in this build for the hay door"));return false;}
 PoseProp(*P,Foot,Yaw);ShowProp(*P,true);PropSheen(*P,0xc4ccd8,.16f);
 bFhFigure=P->bShown;
 return bFhFigure;
}
bool FS47Happenings::FirstHourFigureSubject(FBox& OutBox,TArray<const UPrimitiveComponent*>& OutParts) const
{
 OutBox=FBox(ForceInit);OutParts.Reset();
 if(!bFhFigure)return false;
 static const FString Kind(TEXT("glimpse_quarouble"));
 const FProp* P=FindProp(Kind);if(!P||!P->bShown)return false;
 for(const FProp::FPart& Pt:P->Parts)
 {
  const UStaticMeshComponent* C=Pt.C.Get();
  if(!IsValid(C)||!C->IsRegistered()||!C->IsVisible()||C->bHiddenInGame)continue;
  OutBox+=C->Bounds.GetBox();OutParts.Add(C);
 }
 return OutBox.IsValid&&OutParts.Num()>0;
}
void FS47Happenings::ShowProp(FProp& P,bool bOn)
{
 if(!M||!IsValid(M->Web.Get()))return;
 const bool bHere=bOn&&M->Web->Area()==P.Area;
 if(P.bShown==bHere)return;
 P.bShown=bHere;
 // NIAGARA-PASS-20261116: the devil's dust turns while it is shown; a figure comes in out of a cold shimmer and goes back into one,
 // only where the player is (a body hidden because the area changed has nobody to see it go)
 if(UNiagaraComponent* Fx=P.Devil.Get()){if(bHere){if(!Fx->IsActive())Fx->Activate(true);}else if(Fx->IsActive())Fx->Deactivate();}
 if(UNiagaraComponent* Fx=P.Rift.Get();Fx&&P.bPosed&&M->Web->Area()==P.Area)
 {
  Fx->SetWorldLocation(S47Three::ToUE(P.Foot));
  S47FxPass::Apply(Fx,S47FxPass::RiftFire(bHere,P.Kind.Contains(TEXT("tall"))?300.:240.,S47FxPass::Tier(M),M->Flow&&M->Flow->bCalmFlash));
  Fx->Activate(true);
 }
 for(const FS47Obj& H:P.Hits)if(H.W==M->Web.Get()&&H)M->Web->SetVisible(H.I,bHere);
 // RIG-NORDIC-COSMIC-20261122: a figure built with s47.alien.RigNordicCosmic 0 gets its rig the first time it comes into view with it 1
 // (once: if it cannot be made, the static body stays drawn with the light it was built with). Before its parts are shown, so that the
 // rig's skin is shown with them as when it is made with the prop.
 if(bHere&&P.bRigLater&&S47FigureRig::On())
 {
  P.bRigLater=false;
  if(!P.Parts.IsEmpty())if(UStaticMeshComponent* Fig=P.Parts[0].C.Get())P.Rig=FS47FigureRig::Make(M->Web.Get(),Fig,P.Kind);
 }
 for(FProp::FPart& Pt:P.Parts)if(UStaticMeshComponent* C=Pt.C.Get())
 {
  // With its children: the eye's dots on it (P.Glints) show and hide with the body, and S47EyeGlint::Step reads that.
  C->SetVisibility(bHere,true);
  C->SetCollisionEnabled(bHere&&Pt.bHit?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
 }
 for(FProp::FLamp& L:P.Lamps)if(UPointLightComponent* Lc=L.L.Get()){Lc->SetVisibility(bHere);Lc->SetIntensity(bHere?L.Lumens:0.f);}
 for(TWeakObjectPtr<ULocalFogVolumeComponent>& F:P.Air)if(ULocalFogVolumeComponent* C=F.Get())C->SetVisibility(bHere);
 // D45-20261110: the coals' smoke is started by StepEmbers while it has smoke to give; hidden, it stops at once.
 if(!bHere)for(TWeakObjectPtr<UNiagaraComponent>& Fx:P.Smoke)if(UNiagaraComponent* C=Fx.Get()){C->DeactivateImmediate();C->SetVisibility(false);}
 // A hidden figure can be reused by another event. Remove the previous event's light and sheen.
 if(!bHere)
 {
  PropBeam(P,FVector::ZeroVector,FVector::ZeroVector,0.,0.);
  PropSheen(P,0,0.f);
 }
 // RIG-NORDIC-COSMIC-20261122 (S47FigureRig): a figure on its own rig comes in the look s47.alien.RigNordicCosmic asks for now, posed
 // before it is drawn (never a frame in its rest pose); put away, it comes fresh the next time. The static body's own light is made
 // when the static body is the one drawn, and its stars are hidden under the rig.
 if(P.Rig)
 {
  if(bHere)
  {
   const bool bRig=S47FigureRig::On();
   P.Rig->Use(bRig);
   if(!bRig&&P.Cosmic.IsEmpty()&&!P.Parts.IsEmpty())if(UStaticMeshComponent* Fig=P.Parts[0].C.Get()){S47TripoNew::FCosmicGlow Glow;if(S47TripoNew::AddCosmicGlow(M->Web.Get(),Fig,Glow))P.Cosmic.Add(Glow);}
   for(const S47TripoNew::FCosmicGlow& G:P.Cosmic)for(const TWeakObjectPtr<UMaterialBillboardComponent>& Star:G.Stars)if(UMaterialBillboardComponent* B=Star.Get())B->SetHiddenInGame(bRig);
   if(bRig)P.Rig->Step(0.,P.Yaw,P.Foot,FS47Cam::Of(M->Player).Pos,true);
  }
  else P.Rig->Hide();
 }
 if(P.Kind==TEXT("lander"))S47HapCraft::Pose(P,M->Web.Get(),M->T); // UFO-BODIES-20261203: shown and hidden with the prop
}
void FS47Happenings::PropBeam(FProp& P,const FVector& From,const FVector& Aim,double Cd,double Radius)
{
 USpotLightComponent* Sp=P.FarBeam.Get();if(!Sp)return;
 const bool bLit=P.bShown&&Cd>1.&&FMath::IsFinite(Cd);
 if(bLit)
 {
  const double Dist=FMath::Max(1.,(Aim-From).Size());
  const float Cone=float(FMath::RadiansToDegrees(FMath::Atan(FMath::Max(.3,Radius)/Dist)))+1.f;
  Sp->SetWorldLocationAndRotation(S47Three::ToUE(From),(S47Three::ToUE(Aim)-S47Three::ToUE(From)).Rotation());
  Sp->SetOuterConeAngle(Cone);Sp->SetInnerConeAngle(Cone*.75f);Sp->SetAttenuationRadius(float(Dist*200.));Sp->SetIntensity(float(Cd));
 }
 else Sp->SetIntensity(0);
 if(Sp->IsVisible()!=bLit)Sp->SetVisibility(bLit);
}
void FS47Happenings::PropSheen(FProp& P,uint32 Colour,float Brightness)
{
 const float B=FMath::IsFinite(Brightness)?FMath::Clamp(Brightness,0.f,4.f):0.f;
 // RIG-NORDIC-COSMIC-20261122: on a figure's own rig the pale goes onto its skin's emissive (the overlay is not made for a skin).
 if(P.Rig)P.Rig->SetSheen(Colour,B);
 if(B<=.001f&&P.SheenNow<=.001f)return;
 UMaterialInstanceDynamic* D=P.Sheen.Get();
 if(!D&&B>.001f)
 {
  UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Unlit_Add.M_Web_Unlit_Add"),nullptr,LOAD_NoWarn|LOAD_Quiet);
  if(!Base||!M||!M->Web)return;
  D=UMaterialInstanceDynamic::Create(Base,M->Web.Get());
  D->SetScalarParameterValue(TEXT("UseMap"),0.f);D->SetScalarParameterValue(TEXT("Opacity"),1.f);
  P.Sheen=D;
 }
 if(D){D->SetVectorParameterValue(TEXT("Color"),S47Three::Hex(Colour));D->SetScalarParameterValue(TEXT("Brightness"),B);}
 const bool bOn=B>.001f,bWas=P.SheenNow>.001f;P.SheenNow=B;
 if(bOn!=bWas)for(FProp::FPart& Pt:P.Parts)if(UStaticMeshComponent* C=Pt.C.Get())C->SetOverlayMaterial(bOn?D:nullptr);
}
FString FS47Happenings::PropWhere(const FString& Kind) const
{
 const FProp* P=FindProp(Kind);if(!P)return TEXT("no prop ")+Kind;
 FString Out=FString::Printf(TEXT("%s in %s shown %d foot %s:"),*Kind,*P->Area,P->bShown?1:0,*P->Foot.ToString());
 for(const FProp::FPart& Pt:P->Parts)if(const UStaticMeshComponent* C=Pt.C.Get())
  {
   // What stands between the player's eye and the body's head (the world's own trace, the visibility channel).
   if(M&&M->Player)if(UWorld* Wd=C->GetWorld())
   {
    const FVector Eye=M->Player->EyeUE(),Head=C->Bounds.Origin+FVector(0,0,C->Bounds.BoxExtent.Z*.8);
    FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PropWhere),true);Q.AddIgnoredActor(M->Player);
    const bool bHit=Wd->LineTraceSingleByChannel(Hit,Eye,Head,ECC_Visibility,Q);
    Out+=FString::Printf(TEXT(" [eye %s to head %.1f m: %s]"),*Eye.ToString(),FVector::Dist(Eye,Head)/100.,bHit?*FString::Printf(TEXT("blocked by %s at %.1f m"),Hit.GetComponent()?*Hit.GetComponent()->GetName():TEXT("?"),Hit.Distance/100.):TEXT("clear"));
   }
   Out+=FString::Printf(TEXT(" [vis %d hidden %d at %s box %s scale %s ch1 %d]"),C->IsVisible()?1:0,C->bHiddenInGame?1:0,*C->GetComponentLocation().ToString(),*C->Bounds.BoxExtent.ToString(),*C->GetComponentScale().ToString(),C->LightingChannels.bChannel1?1:0);
   for(const USceneComponent* K:C->GetAttachChildren())if(K)Out+=FString::Printf(TEXT(" {child %s vis %d at %s}"),*K->GetName(),K->IsVisible()?1:0,*K->GetComponentLocation().ToString());
  }
 if(const USpotLightComponent* Sp=P->FarBeam.Get())Out+=FString::Printf(TEXT(" beam vis %d %.0f cd at %s"),Sp->IsVisible()?1:0,Sp->Intensity,*Sp->GetComponentLocation().ToString());
 if(P->Rig)Out+=TEXT(" ")+P->Rig->Describe(); // RIG-NORDIC-COSMIC-20261122
 return Out;
}
// NIGHT31-PLACES-20261114: a prop's lamps at K of their strength (a lamp that sways, a flare that sputters), while it is shown.
void FS47Happenings::PropLamps(FProp& P,float K)
{
 if(!P.bShown)return;
 for(FProp::FLamp& L:P.Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetIntensity(L.Lumens*FMath::Clamp(K,0.f,1.5f));
}
// SCEN-CE5-20261121: the first N parts of a shown prop shown, the rest hidden (the prints coming one by one).
void FS47Happenings::PropPartsUpTo(FProp& P,int32 N)
{
 if(!P.bShown)return;
 for(int32 I=0;I<P.Parts.Num();++I)if(UStaticMeshComponent* C=P.Parts[I].C.Get())C->SetVisibility(I<N,true);
}
// SCEN-CE5-20261121: a figure's far beam (its own light channel, FProp::FarBeam) from From (three's world) onto its body, Cd candelas
// (0 off): what the lamp or the truck's lights give it at its distance, so that what is close and lit reads, and nothing else is lit.
void FS47Happenings::PropBeamFrom(FProp& P,const FVector& From,double Cd,double Head)
{
 USpotLightComponent* Sp=P.FarBeam.Get();if(!Sp)return;
 const bool bLit=Cd>1.&&P.bShown;
 if(bLit)
 {
  const FVector Aim=P.Foot+FVector(0,Head*.6,0);const double Dist=FMath::Max(1.,(Aim-From).Size());
  const float Cone=float(FMath::RadiansToDegrees(FMath::Atan(2.4/Dist)))+1.f;
  Sp->SetWorldLocationAndRotation(S47Three::ToUE(From),(S47Three::ToUE(Aim)-S47Three::ToUE(From)).Rotation());
  Sp->SetOuterConeAngle(Cone);Sp->SetInnerConeAngle(Cone*.75f);Sp->SetAttenuationRadius(float(Dist*200.));Sp->SetIntensity(float(Cd));
 }
 else Sp->SetIntensity(0);
 if(Sp->IsVisible()!=bLit)Sp->SetVisibility(bLit);
}
// The big night's drawn things: posed with each part's place and size times Scale (a column that grows up off the ground), the
// lamps at LampK of their strength. Not PoseProp's pose: its next call poses it again from scratch.
bool FS47Happenings::ShowBig(const FString& Kind,const FVector& Foot,double Yaw,const FVector& Scale,float LampK,bool bOn)
{
 FProp* P=bOn?Prop(Kind):FindProp(Kind);
 if(!P)return false;
 if(!bOn){ShowProp(*P,false);return true;}
 const FQuat Turn=S47Three::Euler(0,Yaw,0);
 for(FProp::FPart& Pt:P->Parts)
 {
  UStaticMeshComponent* C=Pt.C.Get();if(!IsValid(C))continue;
  const FQuat Q=Turn*S47Three::Euler(Pt.Pitch,Pt.Yaw,Pt.Roll,TEXT("YXZ"));
  double E[16];S47Three::Compose(Foot+Turn.RotateVector(Pt.At*Scale),Q,Pt.Size*Scale,E);
  C->SetWorldTransform(S47Three::MatToUE(E));
 }
 for(FProp::FLamp& L:P->Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetWorldLocation(S47Three::ToUE(Foot+Turn.RotateVector(L.At*Scale)));
 P->bPosed=false;
 ShowProp(*P,true);
 for(FProp::FLamp& L:P->Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetIntensity(L.Lumens*FMath::Clamp(LampK,0.f,1.f));
 return true;
}
void FS47Happenings::HideAll()
{
 if(!M||!IsValid(M->Web.Get()))return;
 for(const auto& P:Props)if(P){P->bShown=true;ShowProp(*P,false);}
 Hooves.Hide(); // HOOF-PRINTS-20261115
 Impact.Hide(); // IMPACT-SITE-20261117
}
// HOOF-PRINTS-20261115: where the cattle ring's hoof prints are (just outside the ring of cows, CattleParts stand at about 4.6 m),
// on the ground there once it can be measured, and whether that is hard ground (the highway, SARO's own, the town's streets)
bool FS47Happenings::CattleHoofAt(const FSite& S,const FVector& At,FVector& Out,bool& bHard) const
{
 Out=At+S47Three::Euler(0,S.Yaw,0).RotateVector(FVector(6.2,0,1.3));
 if(M&&M->Player&&M->Player->Floor&&FVector2D::Distance(FVector2D(Out.X,Out.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z))<350)
 {
  const double Fl=M->Player->Floor(Out.X,Out.Z);
  if(FMath::IsFinite(Fl))Out.Y=Fl;
 }
 bHard=S47HoofPrints::OnHard(S.X,S.Z)||(M&&M->Web&&M->Web->Area()==TEXT("diner")&&M->TownLayer&&M->TownLayer->Town&&M->TownLayer->Town->InTown(Out.X,Out.Z));
 return true;
}

// ---------------------------------------------------------------- the night
// From eight in the morning, when the night is drawn (NightOf turns there), to eight the next: before the evening the hour is
// under nineteen, after midnight over twenty-four. Until 8 November this counted from noon, and every draw redrawn in the morning
// was given an hour of 32 to 36 that never came (critics: all 22 morning swaps in m1cfield, none of them started).
double FS47Happenings::NightHour(double Clock){const double H=S47Hap::HourOf(Clock);return H<8?H+24:H;}
double FS47Happenings::HourOfNight(double Clock) const{return NightHour(Clock);}
double FS47Happenings::NightPace() const{return M&&M->Freeform&&M->Freeform->Director?FMath::Max(1.,M->Freeform->Director->TestPaceNow()):1.;}
void FS47Happenings::LogLapsed()
{
 if(!S47Tension::SubstituteOn()||PlanNight<=0)return;
 for(const auto& KV:Plan)
 {
  if(LastDays.FindRef(KV.Key)==PlanNight||(Now.Id==KV.Key))continue;
  const FString* No=LastNo.Find(KV.Key);
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s lapsed night %d: drawn for %s, never started (%s)"),*KV.Key,PlanNight,*S47Hap::ClockText(KV.Value*3600.),
   No?**No:TEXT("never due while the player was there and awake: slept through, away, or the clock passed it"));
 }
}
FString FS47Happenings::PickStandIn(const TArray<FString>& Order,uint32 Sit,const TFunctionRef<bool(const FString&)> Skip,const TFunctionRef<FString(const FString&)> Why)
{
 for(const FString& Alt:Order)
 {
  if(!(NeedMask(Alt)&Sit)||Skip(Alt))continue;
  if(S47Tension::SubstituteFits(Why(Alt)))return Alt;
 }
 return FString();
}
// HORROR-MORE-20261130 (Tom 30 Nov 23:00: "too boring, more aliens"; Docs/Research/Gameplay/SKREKK_FREKVENS_FOTO_SNIK_2026-11-30.md, ports 1).
static TAutoConsoleVariable<int32> CVarHorrorDrawWindow(TEXT("s47.horror.DrawWindow"),1,TEXT("HORROR-MORE-20261130 (port 1): 1 a night's draw keeps its window three hours from its time (was an hour and a half), so one drawn while the player is elsewhere is still there when they come. 0 = an hour and a half, as before."),ECVF_Default);
static TAutoConsoleVariable<int32> CVarHorrorStandInPlace(TEXT("s47.horror.StandInPlace"),1,TEXT("HORROR-MORE-20261130 (port 1): 1 a stand-in for a draw that cannot happen where the player is (StepSwap, and the place redraw) is only one whose own start would not refuse this place (driving, at speed, on foot, in the SARO building, the lamp, the CB or walkie: StartEvent's place checks, dry), so the slot is not spent on one refused the same way. 0 = as before (the coarse place bits only)."),ECVF_Default);
double FS47Happenings::DrawWindow(){return DrawWindowWith(CVarHorrorDrawWindow.GetValueOnAnyThread()!=0);}
bool FS47Happenings::StandInPlace(){return CVarHorrorStandInPlace.GetValueOnAnyThread()!=0;}
FS47Happenings::FPlaceNow FS47Happenings::PlaceNow() const
{
 FPlaceNow P;
 if(!M||!M->Web||!M->Player)return P;
 P.bDrive=Driving();P.bOutdoors=Outdoors();
 const FString Area=M->Web->Area();
 P.bSaroArea=Area==TEXT("saro");
 P.bSaroBuilding=FS47FieldRadio::InSaroBuilding(M);
 if(P.bDrive&&M->World)if(const FS47DriveController* D=M->World->CabDrive())P.bSpeed=FMath::Abs(D->Speed)>=6&&D->bEngine;
 P.bLand=Area==TEXT("road")||Area==TEXT("diner")||(P.bSaroArea&&FS47FarmSite::OutOnFoot(Area,FVector2D(M->Player->Pos.X,M->Player->Pos.Z).Size(),P.bDrive,!P.bOutdoors));
 P.bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
 P.bCb=CanHearCb();
 P.bCall=S47Hap::ECallBy(CallNow())!=S47Hap::ECallBy::None;
 P.bCounty=P.bCb||(M->FieldRadio.IsValid()&&M->FieldRadio->Owned());
 P.bRadio1420=M->CarRadio&&M->CarRadio->Live()&&M->CarRadio->Station==TEXT("caliche");
 const bool bFirstHour=FirstHourOn()&&M->Freeform&&FS47FreeformSession::NightOf(M->Freeform->Clock())==1;
 P.bBurstVia=FirstHourBurstVia(false,P.bSaroBuilding,P.bDrive,bFirstHour)!=0;
 return P;
}
FString FS47Happenings::PlaceGate(const FString& Id,const FPlaceNow& P)
{
 // As each Begin asks it first (BeginCar, BeginCattle, BeginStranded, BeginEcho, BeginLanding, BeginHitcher, BeginFigure, BeginMore,
 // BeginPlace's heard ones), and in its words, so the log reads the same as a real refusal.
 const bool bOut=P.bOutdoors&&!P.bDrive,bIn=!P.bOutdoors&&!P.bDrive,bPane=bIn&&P.bSaroBuilding;
 if(Id==TEXT("car_dies"))return !P.bDrive?TEXT("not driving"):!P.bSpeed?TEXT("not at speed"):TEXT("");
 if(Id==TEXT("hitchhiker"))return !P.bDrive?TEXT("not on the highway"):!P.bSpeed?TEXT("not at speed"):TEXT("");
 if(Id==TEXT("car_light"))return !P.bDrive?TEXT("not in the truck"):TEXT("");
 if(Id==TEXT("am_caller"))return !P.bDrive?TEXT("not in the truck"):!P.bRadio1420?TEXT("the radio is not on 1420"):TEXT("");
 if(Id==TEXT("cattle_ring"))return !P.bLand?TEXT("not out on the land"):!P.bOutdoors?TEXT("indoors"):TEXT("");
 if(Id==TEXT("dogs_hush"))return !bOut?TEXT("not outside"):TEXT("");
 if(Id==TEXT("animals_flee")||Id==TEXT("dust_devil")||Id==TEXT("figure_near")||Id==TEXT("windmill_knock")||Id==TEXT("mine_knock")||Id==TEXT("school_swing")||Id==TEXT("bay_door"))
  return !bOut?TEXT("not out on foot"):TEXT("");
 if(Id==TEXT("beam_figure"))return !(bOut&&P.bLamp)?TEXT("not out on foot with the flashlight on"):TEXT("");
 if(Id==TEXT("horizon_figure"))return !bOut&&!bPane?TEXT("not out on foot or at a SARO window"):TEXT("");
 if(Id==TEXT("house_lit"))return !bOut&&!P.bDrive&&!bPane?TEXT("indoors, not at a SARO window"):TEXT("");
 if(Id==TEXT("eyes_window"))return !bPane?TEXT("not looking out of a SARO window"):TEXT("");
 if(Id==TEXT("dish_lights"))return !(P.bSaroArea&&(bOut||bPane))?TEXT("not at SARO with a view of the dishes"):TEXT("");
 if(Id==TEXT("phone_empty"))return P.bDrive?TEXT("in the truck"):TEXT("");
 if(Id==TEXT("array_burst"))return !P.bBurstVia?TEXT("not in the SARO building"):TEXT("");
 if(Id==TEXT("missing_person"))return !P.bCounty?TEXT("nothing to hear the county on"):TEXT("");
 if(Id==TEXT("cb_stranded"))return !P.bCall?TEXT("nothing to hear it on: the CB in the truck or the walkie"):TEXT("");
 if(Id==TEXT("cb_echo"))return !P.bCb?TEXT("no CB to hear it on: only sitting in the truck"):TEXT("");
 if(Id==TEXT("landing"))return !P.bOutdoors&&!P.bSaroArea&&!P.bCall?TEXT("indoors, away from the array, and nothing to hear it called in on"):TEXT("");
 return FString();
}
void FS47Happenings::PlanTonight(int32 Night)
{
 if(PlanNight==Night-1)LeaveMissedSpineTrace(PlanNight);
 LogLapsed(); // SUBSTITUTE-20261127: what last night drew and never started, and why
 LastNo.Reset();SwapSaid.Reset();PlaceWaits.Reset(); // (TRIGGERS-20261201)
 // INTEG-FIX-20261201: a Continue on the night they were saved keeps tonight's waiting offers (once: a later night draws afresh)
 if(WaitsLoadedNight==Night)for(const FString& W:WaitsLoaded)PlaceWaits.Add(W);
 WaitsLoaded.Reset();WaitsLoadedNight=0;
 SpineBigKeyNight=-1; // TOM-1127-22 review: the big night's planned night asked again
 CloseTally(Night);
 Plan.Reset();Leads.Reset();PlanNight=Night;bLate=false;HumorKind.Empty();DangerAt=-1;LeadAt=-1;DangerOutAt=-1;LeadOutAt=-1;bLeadsMove=false;RefusedSaid.Reset();LateDrawSaid.Reset();
 FloorWarned.Empty();FloorTryClock=0; // M1-FLOOR-20261112
 SitHeld.Reset();SitHeldClock=-1; // LEAD-FIX-20261110
 auto* F=M?M->Freeform.Get():nullptr;if(!F)return;
 const int32 Seed=F->Seed();
 // This week's row of the curve: how much each level is worth, how near things come, how likely the night's danger is.
 const FS47RhythmWeek Week=M->Rhythm?M->Rhythm->Data().Week(Night):FS47RhythmWeek();
 NearK=FMath::Clamp(Week.Near,.2,1.5);
 // Tonight's hour for the reserve between 23 and 01 (StepLate), and whether it is a hush instead.
 LateAt=23.5+1.33*FS47NightRhythm::Roll(Seed,Night,0x4c415445u);bLateHush=FS47NightRhythm::Roll(Seed,Night,0x48555348u)<.25f;
 // What unease left in the room or on the film is not carried into another night.
 if(bChairUp){if(FProp* P=FindProp(TEXT("chair")))ShowProp(*P,false);bChairUp=false;}
 if(GhostNight>0&&GhostNight<Night){if(M->Night&&M->Night->Album)M->Night->Album->bForceGhost=false;GhostNight=0;}
 // A first landing is all but sure by the fourth night, so that the counter has something to find.
 // Until one has been noticed: a landing nobody saw does not count.
 const bool bNoLanding=!Sites.ContainsByPredicate([](const FSite& S){return S.Kind==TEXT("landing")&&(S.bKnown||S.bFound);});
 // A calm night has no lights, no bodies and no calls that lead anywhere (FS47NightRhythm::Quiet).
 const bool bCalm=F->QuietNight(Night);
 DrawPlain(M->Rhythm.Get(),Seed,Night,bCalm,bNoLanding,Plan); // CLOSE-ENCOUNTERS-20261118: the draws by themselves (DrawPlain), as before
 if(const TCHAR* Lead=SpineLeadOf(Night))
  Plan.Add(Lead,SpineLeadFrom(Night));
 // The night's one danger of these (Tom's critics, 8 November: none of M1's was ever met, and none on foot): a slot at an hour in
 // their hours, kept until five, and taken by the first of them that fits where the player is then. How likely the slot is grows
 // week by week (curve "danger"); which shapes it may take tonight is each one's own per_night. M7: the same slot is the indoor
 // systems' too (FS47Rhythm::DangerSlotOpen): a player who keeps inside meets it at a door, at the window, or in the yard.
 // LOOP-R10A (5): week one owes one by night seven (FS47Rhythm::SlotOwed), through the slot's own roll.
 DangerAt=FS47Rhythm::DangerSlotHour(Seed,Night,Week.Danger,F->BodyStartHour(Night),bCalm,M->Rhythm?M->Rhythm->SlotAtLeast(Seed,Night):0.f);
 // DARK-OUT-20261117 (Tom, 17 November): the four shapes are met out in the county (on foot outdoors, in the truck, on its CB), where their
 // hours start as much earlier as the full tier does there (S47NightTiers::AwayStartHour): the same slot, by the same dice, from that
 // start. It waits until five as before; at SARO the rhythm still holds it to SARO's tiers. The indoor systems keep the slot's SARO
 // hour (DangerAt); the leads and the cues lead to the sooner of the two when an outdoor shape is planned (LeadHour).
 // LOOP-R13A (11): one owed is never before the full hour where it is met: out there the county's.
 const double DangerOut=FS47Rhythm::DangerSlotHour(Seed,Night,Week.Danger,S47NightTiers::AwayStartHour(F->BodyStartHour(Night),Night)-24.,bCalm,M->Rhythm?M->Rhythm->SlotAtLeast(Seed,Night):0.f,
  S47NightTiers::CountyOpen(Night)?FMath::Min(26.,S47NightTiers::AwayFullHour(Night)):26.);
 if(DangerAt>0)
 {
  const bool bEcho=bEchoArmed&&Night>EchoFrom&&Night<=EchoFrom+3;
  // LOOP-R13A (6): on the big night its own chain owns the dogs and the animals (BigLead, below): the four shapes wait for another
  // night rather than come with no lead of their own.
  const bool bBigTonight=BigNight==0&&BigWakes(Night);
  double ShapeAt=DangerOut;
  const bool bOutShape=!bBigTonight&&DrawShapes(M->Rhythm.Get(),Seed,Night,DangerAt,DangerOut,bEcho,Plan,&ShapeAt); // CLOSE-ENCOUNTERS-20261118
  // The night leads up to it, closer each time: the dogs go quiet, then the animals run past (a chain on one night, as the critics
  // asked). Where the player cannot hear them they give their place to what fits (StepSwap).
  // CLOSE-ENCOUNTERS-20261118: to the hour the shapes were really planned at (a CE-3/CE-4 shape is held to 22:00), not the county's raw one.
  LeadAt=LeadHour(DangerAt,ShapeAt,bOutShape);
  // LOOP-R13A (3): drawn at the slot's SARO hour; StepLeadsWhere moves them to the county's sooner one while the player is out there.
  DangerOutAt=DangerOut;LeadOutAt=bOutShape?ShapeAt:-1;bLeadAway=false;
  DangerLead(Plan,Leads,DangerAt,Night);
  bLeadsMove=Leads.Num()>0&&!bBigTonight;
 }
 // LOOP-R4C (the horror critic: the big night came cold): on its night the same chain leads up to it, at its own hour and before
 // anything else drawn for them (the dogs, then Dale's silence on the walkie, DaleHushedForBig, then the animals).
 if(BigNight==0&&BigWakes(Night))
 {
  BigLead(Plan,BigPlan().Hour);
  Leads.Add(TEXT("dogs_hush"));Leads.Add(TEXT("animals_flee"));
 }
 // FIRSTHOUR-20261122 (10a; the d165 critic's night 1: 0 started, 5 refusals: windmill_knock "the planned mission holds its place
 // tonight", car_dies, cairn_stones and trough_birds where the player was not): the first night's one slot is the burst's.
 if(Night==1&&FirstHourOn())
 {
  TArray<FString> Dropped;
  for(auto It=Plan.CreateIterator();It;++It)if(It.Key()!=TEXT("array_burst")){Dropped.Add(It.Key());Leads.Remove(It.Key());It.RemoveCurrent();}
  bLeadsMove=bLeadsMove&&Leads.Num()>0;
  UE_LOG(LogS47Happen,Display,TEXT("S47: first hour: night 1 keeps only array_burst%s%s"),Dropped.IsEmpty()?TEXT(""):TEXT("; dropped "),*FString::Join(Dropped,TEXT(", ")));
  FirstHourLog.Reset();
 }
 TArray<FString> Parts;for(const auto& KV:Plan)Parts.Add(FString::Printf(TEXT("%s %s"),*KV.Key,*S47Hap::ClockText(FMath::Fmod(KV.Value,24.)*3600.)));
 UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d drawn: %s; reserve %s%s; week from day %d: danger %.2f, near %.2f%s"),Night,Parts.IsEmpty()?TEXT("none"):*FString::Join(Parts,TEXT(", ")),*S47Hap::ClockText(FMath::Fmod(LateAt,24.)*3600.),bLateHush?TEXT(" (a hush)"):TEXT(""),Week.FromDay,Week.Danger,NearK,DangerAt>0?*FString::Printf(TEXT(", the danger's slot %s"),*S47Hap::ClockText(FMath::Fmod(DangerAt,24.)*3600.)):TEXT(""));
 DrawLead(Night); // CHAIN-1-20261109
 LeadSource(Night); // FIELD-SOURCES-20261114 trinn 1
 PlanUnease(Night);
 PlanCues(Night);
}
static TAutoConsoleVariable<int32> CVarS47HumorLate(TEXT("s47.happen.HumorLate"),1,TEXT("HUMOR-LATE-20261203 (TOTAL-PAKKE.md 5, cut 8): 1 the humorous ones (the pink convertible, the singer, something tall and hairy, the small man at the pump) only in week one and after the thirty nights: never on nights 8 to 30, and never on the week's case's night. 0: as before (from night 7, once a week, the case's night excepted)."),ECVF_Default);
bool S47HumorLate::On(){return CVarS47HumorLate.GetValueOnGameThread()!=0;}
bool S47HumorLate::AllowedWith(bool bOn,int32 Night){return !bOn||Night<=WeekOneLast||Night>MonthLast;}
bool S47HumorLate::Allowed(int32 Night){return AllowedWith(On(),Night);}
void FS47Happenings::DrawPlain(const FS47Rhythm* R,int32 Seed,int32 Night,bool bCalm,bool bNoLanding,TMap<FString,double>& Out)
{
 // The night's chance from director.json (per_night, times this week's worth of its level) and its hours (draw.at), so that they can
 // be set without a build; these numbers when it has none. The hours climb through the night: small things in the evening,
 // what can be seen from eleven, what comes near after midnight, toward their hours.
 const auto Draw=[&](const TCHAR* Id,uint32 Salt,int32 FirstNight,float Usual,double From,double Span,float AtLeast=0.f)
 {
  double At=0;if(DrawOne(R,Seed,Night,Id,Salt,FirstNight,Usual,From,Span,AtLeast,At))Out.Add(Id,At);
 };
 // Numbers for feel, from TODO NIGHT31-20261108 (Tom, 8 November): something most nights, the dangerous ones rare.
 Draw(TEXT("car_dies"),0x43415244u,1,.45f,21.,5.5);
 Draw(TEXT("cattle_ring"),0x4341544cu,2,.32f,22.,5.);
 // Humour at the end of the night, from five, when nothing more is coming anyway: a relief, never a sign (krit, 8 November).
 Draw(TEXT("humor"),0x48554d52u,7,.5f,29.,.8);
 // M1-REACH-20261121 (audit gap 6): most weeks' humour comes in the evening instead, 22:30 to 01:30, for the singer or the car where the
 // player stands by one (BeginHumor holds the others to five); the rest still at the end of the night.
 if(S47M1::Reach())if(double* HumorAt=Out.Find(TEXT("humor")))if(FS47NightRhythm::Roll(Seed,Night,0x4d314855u)<.65f)*HumorAt=22.5+3.*FS47NightRhythm::Roll(Seed,Night,0x4d314856u);
 // HUMOR-LATE-20261203 (s47.happen.HumorLate): none on nights 8 to 30 (the dice above are rolled as before, so the rest are not moved)
 if(!S47HumorLate::Allowed(Night))Out.Remove(TEXT("humor"));
 Draw(TEXT("dogs_hush"),0x444f4753u,1,.3f,20.5,5.);
 Draw(TEXT("phone_empty"),0x50484f4eu,2,.2f,21.,4.);
 Draw(TEXT("animals_flee"),0x414e494du,1,.25f,21.,5.);
 Draw(TEXT("am_caller"),0x414d4341u,2,.25f,20.,6.);
 Draw(TEXT("town_blackout"),0x424c4b4fu,2,.12f,22.,2.5);
 Draw(TEXT("dust_devil"),0x44555354u,2,.15f,20.,3.5);
 Draw(TEXT("hood_warm"),0x484f4f44u,2,.3f,22.,6.);
 if(!bCalm)
 {
  Draw(TEXT("carcass"),0x43415243u,3,.12f,20.,6.);
  Draw(TEXT("house_lit"),0x484f5553u,2,.25f,21.5,5.5);
  Draw(TEXT("horizon_figure"),SaltHorizon,2,.2f,24.5,4.);
  // N1110 (N1110-3): the camera moments, each seldom and at most once a night (director.json: eyes_window from two, the others from midnight and one).
  // M7-SPREAD-20261113: director.json holds them, and room6_tv, town_blackout and carcass, to later weeks (PerNight is 0 before from_day).
  Draw(TEXT("eyes_window"),0x45594553u,2,.22f,26.,2.5);
  Draw(TEXT("beam_figure"),0x4245414du,2,.25f,24.,4.);
  Draw(TEXT("dish_lights"),SaltDishes,2,.2f,25.,3.5);
  // GLIMPSE-ROAD-20261109: something across the road far ahead, in the glimpse tier's hours (out there from dark, round 12d), from the
  // second night and at most once a night (director.json; TUNE-20261117: was every third night from the third).
  Draw(TEXT("road_glimpse"),0x52474c4du,2,.3f,24.,1.75);
  Draw(TEXT("cinema_film"),0x43494e45u,2,.15f,22.,3.);
  Draw(TEXT("room6_tv"),0x524f4f4du,3,.1f,23.,4.);
  // D45-20261110 (D45-26): from the first night (director.json and S47RhythmDefaults.inl from_day 1), and on it for sure, between
  // 22:00 and 23:15 (FirstBurstHour): the one thing an operator who stays in the building is sure to meet before midnight.
  Draw(TEXT("array_burst"),0x42555253u,1,.25f,21.5,6.5,Night==1?1.f:0.f);
  if(Night==1)if(double* First=Out.Find(TEXT("array_burst")))*First=FirstBurstHour(Seed);
  Draw(TEXT("truck_tracks"),0x5452434bu,3,.15f,23.,5.);
  Draw(TEXT("missing_person"),0x4d495353u,4,.1f,20.,4.);
  Draw(TEXT("cb_stranded"),0x43425354u,2,.28f,20.,4.5);
  Draw(TEXT("landing"),0x4c414e44u,2,.24f,22.5,5.,bNoLanding&&Night>=5?.6f:0.f);
  Draw(TEXT("stranded_rv"),0x52564e54u,3,.14f,19.5,3.);
  // ARCADE-WAKES-20261122 (S47ArcadeWakes.h): the cabinet outside the Mesa Diner wakes, on the seed's one night of the week from night 3,
  // between 01:00 and 03:15 (its rhythm row in code until director.json has one). A light, so never on a calm night.
  if(S47ArcadeWakes::On()&&S47ArcadeWakes::WeekNight(Seed,Night)==Night)Draw(S47ArcadeWakes::Id,S47ArcadeWakes::Salt,S47ArcadeWakes::FromNight,S47ArcadeWakes::Usual,S47ArcadeWakes::DrawFrom,S47ArcadeWakes::DrawSpan);
 }
 // NIGHT31-PLACES-20261114 (S47NightPlaces.cpp): the nine at their places, each by its own chance and hours (director.json); a calm
 // night keeps to the ones that are only heard (no lights, no marks left out there).
 for(const FPlaceDef& Def:PlaceDefs())if(!bCalm||Def.bCalm)Draw(Def.Id,PlaceSalt(Def.Id),Def.FromDay,Def.Usual,Def.From,Def.Span);
}
bool FS47Happenings::DrawShapes(const FS47Rhythm* R,int32 Seed,int32 Night,double At,double Out,bool bEcho,TMap<FString,double>& Into,double* FirstAt)
{
 if(At<=0)return false;
 bool bOutShape=false;
 for(const TCHAR* Id:{TEXT("figure_near"),TEXT("hitchhiker"),TEXT("car_light"),TEXT("cb_echo")})
 {
  if(FString(Id)==TEXT("cb_echo")&&!bEcho)continue;
  // M7-SPREAD-20261113: a shape the file holds back to a later week (director.json from_day) is not drawn before it.
  if(R)if(const FS47RhythmEvent* Shp=R->Data().Find(FName(Id)))if(Night<Shp->FromDay)continue;
  // The shape's own number, not the curve's: the slot's chance has the week's danger in it already.
  const float Shape=R?R->PerNight(FName(Id),.6f,-1):.6f;
  if(FS47NightRhythm::Roll(Seed,Night,S47Hap::SaltOf(Id)^0x53484150u)<Shape)
  {
   double H=Out>0?Out:At;
   // CLOSE-ENCOUNTERS-20261118: what can show one of them (CE-3) or take the player (CE-4) is never planned before 22:00 nor before
   // night 5 (S47CloseEncounter::KindMay); the slot itself has no danger before night 5 (director.json's curve).
   const S47CloseEncounter::EKind K=S47CloseEncounter::OfEvent(Id);
   if(K>=S47CloseEncounter::EKind::CE3||S47CloseEncounter::CanTake(Id))
   {
    if(Night<S47CloseEncounter::LateNight)continue;
    H=FMath::Max(H,S47CloseEncounter::LateHour);
   }
   if(FirstAt&&(!bOutShape||H<*FirstAt))*FirstAt=H;
   Into.Add(Id,H);bOutShape=true;
  }
 }
 return bOutShape;
}
bool FS47Happenings::DrawOne(const FS47Rhythm* R,int32 Seed,int32 Night,const TCHAR* Id,uint32 Salt,int32 FirstNight,float Usual,double From,double Span,float AtLeast,double& OutHour)
{
 if(Night<FirstNight)return false;
 const float Chance=FMath::Max(AtLeast,R?R->PerNight(FName(Id),Usual,Night):Usual);
 double A=From,B=From+Span;if(R)R->DrawHours(FName(Id),A,B);
 if(!(Chance>0&&FS47NightRhythm::Roll(Seed,Night,Salt)<Chance))return false;
 OutHour=A+(B-A)*FS47NightRhythm::Roll(Seed,Night,Salt+1);
 return true;
}
void FS47Happenings::MoveLeads(TMap<FString,double>& InPlan,const TSet<FString>& InLeads,TArray<FCue>& InCues,double H,double To)
{
 // What has come (its hour gone by) stays where it was; what is still ahead goes to the hour here, never into the past.
 for(const TCHAR* Lead:{TEXT("dogs_hush"),TEXT("animals_flee")})
  if(double* At=InLeads.Contains(Lead)?InPlan.Find(Lead):nullptr)
   if(*At>H)*At=FMath::Max(H,To-(FCString::Strcmp(Lead,TEXT("dogs_hush"))==0?BigDogsLead:BigAnimalsLead));
 for(FCue& C:InCues)if(!C.bDone&&C.Before>0&&C.Hour>H)C.Hour=FMath::Max(H,To-C.Before);
 InCues.Sort([](const FCue& A,const FCue& B){return A.Hour<B.Hour;});
}
void FS47Happenings::StepLeadsWhere(double H)
{
 if(!bLeadsMove||DangerAt<=0||!M||!M->Freeform)return;
 const bool bAway=LeadOutAt>0&&M->Freeform->AwayOutdoorsNow();
 if(bAway==bLeadAway)return;
 bLeadAway=bAway;
 const double To=LeadWhere(DangerAt,LeadOutAt,bAway);
 MoveLeads(Plan,Leads,Cues,H,To);
 UE_LOG(LogS47Happen,Display,TEXT("S47: happenings: the build-up leads to %s now (%s)"),*S47Hap::ClockText(FMath::Fmod(To,24.)*3600.),bAway?TEXT("out in the county"):TEXT("SARO's hour"));
}
void FS47Happenings::DangerLead(TMap<FString,double>& InPlan,TSet<FString>& InLeads,double InDangerAt,int32 Night)
{
 if(InDangerAt<=0)return;
 if(!InPlan.Contains(TEXT("dogs_hush"))){InPlan.Add(TEXT("dogs_hush"),InDangerAt-BigDogsLead);InLeads.Add(TEXT("dogs_hush"));}
 if(!InPlan.Contains(TEXT("animals_flee"))&&Night>=4){InPlan.Add(TEXT("animals_flee"),InDangerAt-BigAnimalsLead);InLeads.Add(TEXT("animals_flee"));}
}
// Before each danger drawn tonight, one or two small things twenty to forty minutes ahead of it, the second closer; before what can
// be seen or comes near, now and then one far off. On some other nights the same with nothing after, so that they promise nothing.
void FS47Happenings::PlanCues(int32 Night)
{
 Cues.Reset();
 auto* F=M->Freeform.Get();const int32 Seed=F->Seed();
 bool bAny=false;
 if(DangerAt>0)
 {
  const double Lead=(20.+20.*FS47NightRhythm::Roll(Seed,Night,0x43554531u))/60.;
  // LOOP-R13A (3): from the slot's own hour where the player is (StepLeadsWhere moves them as the leads move).
  const double Here=LeadWhere(DangerAt,LeadOutAt,bLeadAway);
  FCue Far;Far.Hour=Here-Lead;Far.Kind=0;Far.Before=Lead;Cues.Add(Far);
  if(FS47NightRhythm::Roll(Seed,Night,0x43554532u)<.6f){FCue Close;Close.Hour=Here-Lead*.4;Close.Kind=1;Close.Before=Lead*.4;Cues.Add(Close);}
  bAny=true;
 }
 for(const auto& KV:Plan)
 {
  const FS47RhythmEvent* E=M->Rhythm?M->Rhythm->Data().Find(FName(*KV.Key)):nullptr;
  if(!E||IsDanger(KV.Key)||(E->Level!=ES47RhythmLevel::Observation&&E->Level!=ES47RhythmLevel::Presence))continue;
  if(FS47NightRhythm::Roll(Seed,Night,S47Hap::SaltOf(KV.Key)^0x43554536u)>=.45f)continue;
  FCue Far;Far.Hour=KV.Value-(10.+15.*FS47NightRhythm::Roll(Seed,Night,S47Hap::SaltOf(KV.Key)^0x43554537u))/60.;Far.Kind=0;
  Far.bCounty=!S47NightTiers::Allows(E->Tier,FMath::Fmod(KV.Value,24.),Night,E->bEarly);Cues.Add(Far);
 }
 if(!bAny&&FS47NightRhythm::Roll(Seed,Night,0x43554533u)<.3f)
 {
  const double At=24.+4.*FS47NightRhythm::Roll(Seed,Night,0x43554534u);
  FCue Far;Far.Hour=At;Cues.Add(Far);
  if(FS47NightRhythm::Roll(Seed,Night,0x43554535u)<.5f){FCue Close;Close.Hour=At+.25;Close.Kind=1;Cues.Add(Close);}
 }
 Cues.Sort([](const FCue& A,const FCue& B){return A.Hour<B.Hour;});
}
namespace S47HapOmen
{
 // M2: a forewarning goes through the one owner of the night's signs (FS47Omen::Post), so that the crickets, the animals and the gear
 // answer it as they answer everything else, and each may miss it. Out at Dist metres (in a random way, or at the place given): near
 // enough for the night to go quiet (FS47Soundscape::HushReach), too far for the lamp or the player's strain to feel it yet.
 void Forewarn(US47Main* M,const FString& Id,const FVector& Eye,const FVector* At,double Dist,double Severity,double Seconds)
 {
  if(!M||!M->Omen)return;
  FS47OmenSource S;S.Id=Id;S.Severity=Severity;S.bComing=true;
  if(At)S.At=*At;
  else{const double A=FMath::FRand()*2*UE_DOUBLE_PI;S.At=Eye+FVector(FMath::Cos(A)*Dist,0,FMath::Sin(A)*Dist);}
  S.Reach=FMath::Max(1.,FVector2D::Distance(FVector2D(Eye.X,Eye.Z),FVector2D(S.At.X,S.At.Z))*.8);
  M->Omen->Post(S,Seconds);
 }
}
void FS47Happenings::StepCues()
{
 US47Audio* A=M->Audio.Get();
 // What a cue dipped comes back.
 if(ToneBack>=0&&M->T>=ToneBack)
 {
  ToneBack=-1;
  if(A&&Uneasy.I!=9&&Uneasy.I!=16)A->HoldRoomTone(1.f,.8f);
  if(M->Night&&M->Night->Flashlight&&Uneasy.I!=15)M->Night->Flashlight->Flicker(0,TEXT("cue"));
 }
 const double H=HourOfNight(M->Freeform->Clock());
 for(FCue& C:Cues)
 {
  if(C.bDone||H<C.Hour)continue;
  C.bDone=true;
  // Slept through, or something else had the night: gone, not made up for. Round 12d: one before a glimpse of the county's dark is not
  // heard at SARO or under a roof, where that glimpse does not come.
  if(H>C.Hour+.5||!Now.Id.IsEmpty()||(C.bCounty&&!M->Freeform->AwayOutdoorsNow()))continue;
  if(C.Kind==0)
  {
   // Far off first: the crickets go quiet a while.
   S47HapOmen::Forewarn(M,TEXT("happen:cue_far"),Eye(),nullptr,130,.45,45);
  }
  else if(Driving())M->World->Trouble.Start(ES47Trouble::Flicker,[]{FS47TroubleOpts O;O.Len=.6;return O;}());
  else if(!Outdoors()){if(A){FS47Sound O;O.Gain=.12f;O.Rate=.8f;A->Sfx(TEXT("switch"),O);A->HoldRoomTone(.2f,.15f);}ToneBack=M->T+1.4;}
  else if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn){M->Night->Flashlight->Flicker(.7,TEXT("cue"));ToneBack=M->T+1.1;}
  else S47HapOmen::Forewarn(M,TEXT("happen:cue_near"),Eye(),nullptr,70,.45,20);
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings cue %s at %s"),C.Kind==0?TEXT("far"):TEXT("near"),*S47Hap::ClockText(M->Freeform->Clock()));
 }
}
bool FS47Happenings::Due(const FString& Id) const
{
 const double* From=Plan.Find(Id);if(!From||!M||!M->Freeform)return false;
 // An hour the night never reaches is a fault, said once, not a draw that quietly never comes.
 if(*From>=30){if(!LateDrawSaid.Contains(Id)){LateDrawSaid.Add(Id);UE_LOG(LogS47Happen,Warning,TEXT("S47: happening %s drawn for an hour the night never reaches (%.2f): it cannot start"),*Id,*From);}return false;}
 const double H=HourOfNight(M->Freeform->Clock());
 if(const TCHAR* Lead=SpineLeadOf(PlanNight);Lead&&Id==Lead)
  return S47Hap::DueAt(H,SpineLeadFrom(PlanNight),SpineLeadUntil(PlanNight))&&!SpineLeadStarted(PlanNight);
 const int32* Last=LastDays.Find(Id);
 // The night's danger waits in its slot until five for something that fits; the rest have an hour and a half.
 // CHAIN-1-20261109: the lead a slip has pointed at waits as long, so that what the slip said is out there comes to be there.
 const bool bPromised=LeadNow.bPointed&&LeadNow.Night==PlanNight&&LeadNow.Kind==Id;
 // LEAD-FELT-20261110: and from now, once the player is out near its place (S47Hap::LeadEarly): who went at once does not stand waiting.
 double Start=*From;
 // DARK-OUT-20261117: a landing's lit ground is a glimpse: from midnight, or from dark for one out there at its place (S47NightTiers::AtPlace).
 bool bOutAtIt=false;
 if(bPromised&&H<Start&&M->Freeform->EventPlaces)if(const FS47EventPlace* E=M->Freeform->EventPlaces->Find(LeadNow.Place))
 {
  double Px=0,Pz=0;
  const bool bNear=PlayerRoad(Px,Pz)&&S47Hap::LeadEarly(FVector2D::Distance(FVector2D(E->X,E->Z),FVector2D(Px,Pz)),FS47FieldRadio::InSaroBuilding(M),H);
  bOutAtIt=bNear&&M->Freeform->AwayOutdoorsNow();
  if(bNear&&(LeadNow.Kind!=TEXT("landing")||H>=(bOutAtIt?S47NightTiers::AwayGlimpseHour(PlanNight):24.)))Start=H; // (a landing never before its glimpse: the evening at SARO has hints only)
 }
 // NIGHT-20261110: the landing a slip pointed at sits lit on the ground; drawn for the evening it waits for midnight (hints only before).
 if(bPromised&&LeadNow.Kind==TEXT("landing"))Start=FMath::Max(Start,bOutAtIt?S47NightTiers::AwayGlimpseHour(PlanNight):24.);
 // LEAD-FIX-20261110: and as long again as a pointed landing sitting on the ground held it back (SitHeld): it comes after, not never.
 // D45-20261110 (D45-26): the first night's burst waits for the player in the building until half past one (FirstBurstUntil).
 // TRIGGERS-20261201 (s47.tension.Triggers): a draw turned away tonight for where the player was waits at its place as an offer, on to
 // DangerUntil; it still starts only when MayStart and its own place checks let it (OfferUntil).
 const double Window=S47Tension::OfferUntil(S47Tension::TriggersOn(),PlaceWaits.Contains(Id),IsDanger(Id)||bPromised?DangerUntil:*From+DrawWindow(),DangerUntil);
 const double Gone=Id==TEXT("array_burst")&&PlanNight==1?FMath::Max(Window,FirstBurstUntil):Window;
 return S47Hap::DueAt(H,Start,Gone+SitHeld.FindRef(Id))&&!(Last&&*Last==M->Freeform->Day());
}
bool FS47Happenings::SpineLeadStarted(int32 Night) const
{
 const TCHAR* Lead=SpineLeadOf(Night);
 if(!Lead)return false;
 if(Now.Id==Lead&&!Now.bForced&&FS47FreeformSession::NightOf(Now.Clock)==Night)return true;
 if(LastDays.FindRef(Lead)==Night)return true;
 // TOM-1127-22: the spine's own rows: begun tonight (StartEvent), or already given up as missed
 if(SpineDone.Contains(Night)||SpineMissed.Contains(Night))return true;
 if(Night!=6&&Night!=7)return false;
 return Sites.ContainsByPredicate([Night](const FSite& Site)
 {
  return Site.Night==Night&&Site.Kind==(Night==6?TEXT("landing"):TEXT("roadtracks"));
 });
}
// ---------------------------------------------------------------- TOM-1127-22: the spine's own rows (S47SpineWeek1.h)
double FS47Happenings::SpineLeadFrom(int32 Night)
{
 if(Night==6||Night==7)return Night==6?23.:24.25;
 const S47SpineWeek1::FRow* R=S47SpineWeek1::RowOf(Night);
 return R?R->From:-1.;
}
double FS47Happenings::SpineLeadUntil(int32 Night)
{
 if(Night==6||Night==7)return Night==6?27.5:26.;
 const S47SpineWeek1::FRow* R=S47SpineWeek1::RowOf(Night);
 return R?R->Until:-1.;
}
int32 FS47Happenings::SpineBigNight() const
{
 const int32 Had=BigHappened();
 if(Had>0)return Had;
 return M&&M->Freeform?BigPlanFor(M->Freeform->Seed()).Night:0;
}
const S47SpineWeek1::FRow* FS47Happenings::SpineRowOf(int32 Night) const
{
 if(!S47Tension::NightSpineOn()||Night==6||Night==7)return nullptr;
 const S47SpineWeek1::FRow* R=S47SpineWeek1::Scheduled(Night,SpineBigNight(),S47SpineWeek1::On(),S47SpineWeek1::WeeksOn());
 // TOM-1127-22 (slice 2 rest): a Weeks24 row never on a big night's night (planned now, or one that came on it)
 if(R&&!R->bWeek1b)
 {
  int32 Came=BigNight==Night?Night:0;
  for(const FBigPast& Was:BigPast)if(Was.Night==Night)Came=Night;
  // (review: BigPlan cached per night, round, past rounds and first night; cleared in PlanTonight)
  if(SpineBigKeyNight!=Night||SpineBigKeyRound!=BigRound||SpineBigKeyPast!=BigPast.Num()||SpineBigKeyFirst!=BigNight)
  {
   SpineBigKeyNight=Night;SpineBigKeyRound=BigRound;SpineBigKeyPast=BigPast.Num();SpineBigKeyFirst=BigNight;SpineBigPlanned=BigPlan().Night;
  }
  if(S47SpineWeek1::BigHolds(Night,SpineBigPlanned,Came))return nullptr;
 }
 // Review (1 Dec): the night's planned mission at the row's place takes the night from it (any row with a place)
 const auto* F=M?M->Freeform.Get():nullptr;
 if(R&&F&&F->Director&&S47SpineWeek1::MissionTakes(*R,F->Director->MissionPlaces(Night)))return nullptr;
 return R;
}
const TCHAR* FS47Happenings::SpineLeadOf(int32 Night) const
{
 if(const TCHAR* Old=S47Hap::SpineLeadId(Night))return Old;
 const S47SpineWeek1::FRow* R=SpineRowOf(Night);
 return R?R->Happening:nullptr;
}
bool FS47Happenings::SpineLeadWakes(int32 Night) const
{
 if(!SpineLeadOf(Night)||SpineLeadStarted(Night))return false;
 // The cow lies there until dawn and room 6 is past the station's rest nights (14): only the windmill's hour is short enough to wake for.
 return Night==6||Night==7||Night==2;
}
FString FS47Happenings::SpineRowText(double Clock) const
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->RulesLive()||F->InTutorial())return FString();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const S47SpineWeek1::FRow* R=SpineRowOf(Night);
 if(!R)return FString();
 const double Hour=NightHour(Clock);
 if(SpineMissed.Contains(Night)||Clock>=S47SpineWeek1::MissAt(Night))return FString();
 if(R->Place)
 {
  // Out at its place: from 18:00 until it has begun or its hours are over (then the miss is pencilled at dawn).
  return Hour>=18.&&Hour<R->Until&&!SpineLeadStarted(Night)?S47SpineWeek1::RowText(*R,FString()):FString();
 }
 // What it leaves (the cow): once she is down, until she is looked at.
 const TCHAR* Kind=S47Hap::SiteKindOf(R->Happening);
 const FSite* S=SpineDone.Contains(Night)&&*Kind?SiteOf(Kind):nullptr;
 if(!S||S->bFound||S->MissedAt>=0)return FString();
 return S47SpineWeek1::RowText(*R,S->Title);
}
bool FS47Happenings::SpineVoicesBusy() const
{
 const auto* F=M?M->Freeform.Get():nullptr;
 if(F&&F->WeekCase&&(F->WeekCase->HookPending()||F->WeekCase->DaleTalking()))return true;
 return !BigDaleLines.IsEmpty()||(M&&M->FieldRadio.IsValid()&&(M->FieldRadio->DaleSpeaking()||M->FieldRadio->Hailing()));
}
bool FS47Happenings::SpineSabHeld(int32 Night,double ClockHour) const
{
 if(BigLive())return true;
 const FBigPlan P=BigPlan();
 return S47SpineWeek1::SabHeldForBig(Night,P.Night,P.Hour,ClockHour);
}
void FS47Happenings::MissSpineRow(const S47SpineWeek1::FRow& R,int32 Night)
{
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 FString Title;
 // Pencilled at its place on the survey sheet, "<pin>, missed", as a reported place missed at dawn (S47EventsWait, FillMap).
 if(const FS47EventPlace* E=R.Place&&F->EventPlaces?F->EventPlaces->Find(R.Place):nullptr)
 {
  Title=E->Title;
  FSite P;P.Kind=S47Hap::SpineMissKind;P.Variant=R.Pin?R.Pin:TEXT("lead");P.Place=E->Id;P.Title=E->Title;P.Night=Night;P.Serial=++Serial;P.X=E->X;P.Z=E->Z;
  P.MissedAt=Clock;P.bDone=true;P.Until=Clock+S47EventsWait::MissedKeepS;
  Sites.Add(P);
  S47HiveAuthor::DebtNoteSpineMissed(Night,E->X,E->Z); // SPINE-DEBT-20261205 (s47.hive.SpineDebt): the place never gone to comes back
 }
 SpineMissed.Add(Night,Title);
 // A row of what it leaves (the cow) that never came down: nothing lies out there, so no slip says it does.
 if(!R.Place)SpineSlipsRead.Add(Night);
 if(R.Happening)LastDays.Add(R.Happening,Night);
 UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s (%s) not met by dawn: missed, pencilled at '%s'"),Night,R.Lead?R.Lead:TEXT(""),R.Happening?R.Happening:TEXT(""),*Title);
 M->RequestAutosave();
}
S47SpineWeek1::FHeldBy FS47Happenings::SpineHeldBy(const S47SpineWeek1::FRow& R,int32 Night) const
{
 S47SpineWeek1::FHeldBy H;
 H.bScenario=ScenarioHolds();
 H.bBig=BigLive();
 const auto* F=M?M->Freeform.Get():nullptr;
 H.bMission=F&&F->Director&&S47SpineWeek1::MissionTakes(R,F->Director->MissionPlaces(Night));
 H.bCase=M&&(FS47WeekCase::HoldsFarm(M)||FS47WeekCasePost::HoldsPlace(M));
 H.bOtherOn=!Now.Id.IsEmpty()&&(!R.Happening||Now.Id!=R.Happening)&&!S47Hap::Background(Now.Id);
 return H;
}
void FS47Happenings::StepSpineRows()
{
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const int32 Tonight=FS47FreeformSession::NightOf(Clock);
 // HOOK-WAITS-20261203 (s47.hive.HookWaits): one night, one place: tonight's row, not yet begun, yields to a lure caught tonight whose hook met the player (skipped,
 // the spine has no later night for it: given up as a row held by others is, no pencil, no slip; saved as such)
 // (review: only once the hook has met the player, and only with the rules live, as the lapse at dawn asks)
 if(S47Crosstalk::HookWaitsOn()&&F->RulesLive()&&!F->InTutorial())if(const S47SpineWeek1::FRow* Y=SpineRowOf(Tonight);Y&&!SpineLeadStarted(Tonight))
 {
  FName LureHook;FString LurePlace;bool bLureCaught=false,bLureOpen=false,bLureMet=false;
  const bool bLure=F->CrosstalkLureTonight(Tonight,LureHook,LurePlace,bLureCaught,bLureOpen,&bLureMet)&&bLureCaught;
  if(S47SpineWeek1::YieldsToLure(true,Y,bLure,bLureMet,false))
  {
   SpineMissed.Add(Tonight,FString());SpineSlipsRead.Add(Tonight);
   UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s yields to tonight's caught lure (%s): skipped, not missed"),Tonight,Y->Lead?Y->Lead:TEXT(""),LurePlace.IsEmpty()?TEXT("a point on the land"):*LurePlace);
   M->RequestAutosave();
  }
 }
 // Review (1 Dec): tonight's row open at this moment (only the player's absence keeps it back): a miss at dawn is then fair
 if(!SpineOpen.Contains(Tonight))if(const S47SpineWeek1::FRow* Open=SpineRowOf(Tonight))
  if(S47SpineWeek1::OpenNow(*Open,NightHour(Clock),SpineLeadStarted(Tonight),SpineHeldBy(*Open,Tonight)))
  {
   SpineOpen.Add(Tonight);
   UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s open for the player"),Tonight,Open->Lead?Open->Lead:TEXT(""));
  }
 // The cow (or any row whose happening leaves a site): begun, and not looked at by the dawn ending its night.
 for(const int32 N:{Tonight,Tonight-1})
 {
  const S47SpineWeek1::FRow* R=SpineRowOf(N);
  if(!R||R->Place||!SpineDone.Contains(N)||SpineMissed.Contains(N)||Clock<S47SpineWeek1::MissAt(N))continue;
  const TCHAR* Kind=S47Hap::SiteKindOf(R->Happening);
  FSite* S=*Kind?SiteOf(Kind):nullptr;
  if(!S||S->bFound||S->MissedAt>=0||S->Night<N||S->Night>N+1)continue;
  S->MissedAt=Clock;S->bDone=true;S->Until=Clock+S47EventsWait::MissedKeepS;
  SpineMissed.Add(N,S->Title);
  UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s at %s not looked at by dawn: missed"),N,R->Lead,*S->Title);
  M->RequestAutosave();
 }
 // The slip by the phone the morning after, read at the station indoors, with nobody talking (as the big night's aftermath has it).
 for(const TPair<int32,FString>& Miss:SpineMissed)
 {
  if(SpineSlipsRead.Contains(Miss.Key)||!S47SpineWeek1::SlipDue(Miss.Key,Clock))continue;
  const S47SpineWeek1::FRow* R=S47SpineWeek1::RowOf(Miss.Key);
  if(!R&&Miss.Key!=6&&Miss.Key!=7)continue;
  if(!R&&Sites.ContainsByPredicate([&Miss](const FSite& S){return S.Night==Miss.Key&&S.bFound&&(S.Kind==(Miss.Key==6?TEXT("landing"):TEXT("roadtracks")));})){SpineSlipsRead.Add(Miss.Key);continue;}
  if(!M->UI||M->ModalOpen()||!M->Web||M->Web->Area()!=TEXT("saro")||Outdoors()||SpineVoicesBusy())return;
  // (review: only into a quiet line, so that it is seen when it is marked read)
  if(!M->UI->ToastsQuiet())return;
  FString SlipText;
  if(R)SlipText=S47SpineWeek1::SlipText(*R,Miss.Value);
  else if(Miss.Key==6)SlipText=FString::Printf(TEXT("By the phone: last night's marks out by %s. Go look before dusk."),Miss.Value.IsEmpty()?TEXT("the windmill"):*Miss.Value);
  else SlipText=FString::Printf(TEXT("By the phone: tracks across the gravel near %s. Go look before dusk."),Miss.Value.IsEmpty()?TEXT("the highway turnoff"):*Miss.Value);
  M->UI->Toast(SlipText,11);
  SpineSlipsRead.Add(Miss.Key);
  UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: the slip about the miss read"),Miss.Key);
  M->RequestAutosave();
  return;
 }
}
bool FS47Happenings::ScenarioHolds() const
{
 return GradeHolds() // SCEN-GRADE-20261122: nothing starts on top of it (or in its test)
  ||SMan.Up()        // SCEN-SHADOWMAN-20261121: nothing starts on top of him
  ||SiegeS.Holds()   // SCEN-SIEGE-20261122: nor on top of the siege
  ||RHill.Up()       // SCEN-REDHILL-20261122: nor on top of the red light's meeting
  ||HaulHolds();     // SCEN-HAULROAD-20261122: nothing starts on top of them, nor in its test's night
}
bool FS47Happenings::PlayPromised(const FString& Id,FString& Why)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->Active()){Why=TEXT("no game");return false;}
 const bool bOn=Now.Id==Id;
 const int32* Last=LastDays.Find(Id);
 // (on already, where the player is: kept, nothing new started; MayStart last, so that it is asked only for a start)
 const TCHAR* No=S47Tension::PlayRefusal(bOn,!bOn&&Last&&*Last==F->Day(),IsDanger(Id),Plan.Contains(Id),!bOn&&Now.bDanger&&!Now.Id.IsEmpty(),true);
 if(!No&&!bOn&&!MayStart(Id))No=S47Tension::PlayRefusal(false,false,false,false,false,false);
 if(No){Why=No;return false;}
 if(bOn)return true;
 S47Cryptid::ExemptNext(true); // CRYPTID-QUIET-20261203: a circled promise is kept whatever the quiet
 const bool bPlayed=StartEvent(Id,FString(),false,Why);
 S47Cryptid::ExemptNext(false);
 return bPlayed;
}
double FS47Happenings::MustFeelBetween(double From,double To,FString& OutId) const
{
 OutId.Empty();
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F)return -1.;
 double Best=-1.;
 const auto Take=[&](double At,const TCHAR* Id){if(At>From&&At<To&&S47Tension::MustFeel(Id)&&(Best<0||At<Best)){Best=At;OutId=Id;}};
 // night 1's turn (S47FirstDay.cpp: hours from the first day's midnight), still to come
 if(Night1On()&&!FirstDay.Done.Contains(TEXT("array_turn"))&&!F->HasFinding(FirstTurnKey)&&!BigOwns(1))Take(FirstTurnHour*3600.,TEXT("array_turn"));
 // tonight's drawn burst, not come today (its hour is the night's: past midnight over 24, from its day's midnight)
 if(const double* At=Plan.Find(TEXT("array_burst"));At&&PlanNight>0&&*At<30)
 {
  const double Clock=double(PlanNight-1)*86400.+*At*3600.;
  const int32* Last=LastDays.Find(TEXT("array_burst"));
  if(!(Last&&*Last==FS47FreeformSession::NightOf(Clock)))Take(Clock,TEXT("array_burst"));
 }
 return Best;
}
double FS47Happenings::PromiseOwnEnd(const FString& Id) const
{
 if(IsDanger(Id))return DangerUntil;
 const double* From=Plan.Find(Id);
 return From?S47Tension::OfferUntil(S47Tension::TriggersOn(),PlaceWaits.Contains(Id),*From+DrawWindow(),DangerUntil)+SitHeld.FindRef(Id):-1.; // (TRIGGERS-20261201, as Due)
}
bool FS47Happenings::MayStart(const FString& Id)
{
 if(ScenarioHolds())return false; // SCEN-N-FIX3-20261122: the same list FS47Calm asks
 // TENSION-20261127 slice 2: an act a CROSSTALK circle promised waits for the player there (not started elsewhere while it is open).
 if(M&&M->Freeform&&M->Freeform->CrosstalkHolds(Id,PromiseOwnEnd(Id)))return false;
 if(!M||!M->Rhythm)return true;
 // M1-FLOOR-20261112: the night's floor asks it loosened (FS47Rhythm::Loosens), only while it tries.
 // A scheduled lead may outlive a random draw's cooldown. The rhythm still owns the ground, rest and tiers.
 const TCHAR* Lead=SpineLeadOf(PlanNight);
 return bFloorTry||(Lead&&Id==Lead)?M->Rhythm->AllowFloor(FName(*Id)):M->Rhythm->Allow(FName(*Id));
}
void FS47Happenings::Say(const FString& Text,double In,float Secs){FSay S;S.Text=Text;S.In=In;S.Secs=Secs;Says.Add(S);}
void FS47Happenings::StepSays(double Dt)
{
 if(Says.IsEmpty())return;
 Says[0].In-=Dt;
 if(Says[0].In>0)return;
 const FSay S=Says[0];Says.RemoveAt(0);
 if(M&&M->UI)M->UI->Toast(S.Text,S.Secs);
}
void FS47Happenings::Deed(const FString& Text,bool bEcho)
{
 // Humour and F10 are never said back (cb_echo): only what the player really did.
 if(!bEcho||Now.bForced)return;
 Deeds.Remove(Text);Deeds.Add(Text);
 while(Deeds.Num()>5)Deeds.RemoveAt(0);
}
void FS47Happenings::Cb(const TArray<FString>& Lines,const FString& Voice,bool bWrong,TFunction<void()> OnHeard)
{
 if(!M||Lines.IsEmpty())return;
 static_cast<void>(bWrong);
 // ANYWHERE-20261108: OnHeard goes with the call wherever it waits, and is called once its first line is really heard; a call let
 // go unheard never calls it (S47Hap::CallMarks: nothing goes on the map for what nobody heard).
 const auto Hold=[this,&Lines,&Voice](TFunction<void()> Then){FHeldTip Held;Held.Lines=Lines;Held.Voice=Voice;Held.Until=Paced+240;Held.OnHeard=MoveTemp(Then);if(HeldTips.Num()>=3)HeldTips.RemoveAt(0);HeldTips.Add(MoveTemp(Held));};
 // CB-TRUCK-20261109: the CB is under the truck's dash and nowhere else. Away from it, a call waits a while for the player to sit in
 // the truck (StepTips), as a stranger's tip does; it is never put on the screen as a CB line out of the truck.
 if(!CanHearCb()){Hold(MoveTemp(OnHeard));return;}
 // The set's own sound and its HUD line, from the dash.
 if(FS47FieldRadio::CbSay(M,Lines,Voice,OnHeard))return;
 // MSG-ONE-20261109: Dale's voice on the walkie: the call waits for him (StepTips), as one away from the CB does, not as text over him.
 if(FS47FieldRadio::DaleOnAir(M)){Hold(MoveTemp(OnHeard));return;}
 // Busy, or no sound to play it with: the words, one after another.
 double In=0;for(const FString& L:Lines){Say(TEXT("CB: ")+L,In,float(S47CB::SecsOf(L))+1.5f);In+=S47CB::SecsOf(L)+.6;}
 if(OnHeard)OnHeard();
}
// DALEHINT-20261117: what is called once Dale has passed a report on (Report's OnHeard): the call's own, then his ask.
static TFunction<void()> S47HapByDale(TFunction<void()> OnHeard,TFunction<void()> OnDale)
{
 if(!OnDale)return OnHeard;
 if(!OnHeard)return OnDale;
 return [OnHeard,OnDale]{OnHeard();OnDale();};
}
void FS47Happenings::Tip(const TArray<FString>& Lines,const FString& Voice,const FString& Passed,TFunction<void()> OnHeard,TFunction<void()> OnDale)
{
 // CB-WALKIE: on the CB a stranger says it himself, in his own words; away from any CB Dale passes the gist on over the walkie.
 // With neither, it waits a while here for one of them: the gist is never read out over the CB in a driver's voice (the text critic).
 if(CanHearCb()){Cb(Lines,Voice,false,MoveTemp(OnHeard));return;}
 if(M&&M->FieldRadio.IsValid()&&M->FieldRadio->CarriedOrDesk(M)&&!Passed.IsEmpty()){FS47FieldRadio::Report(M,Passed,S47HapByDale(MoveTemp(OnHeard),MoveTemp(OnDale)));return;}
 FHeldTip H;H.Lines=Lines;H.Voice=Voice;H.Passed=Passed;H.Until=Paced+240;H.OnHeard=MoveTemp(OnHeard);H.OnDale=MoveTemp(OnDale);
 if(HeldTips.Num()>=3)HeldTips.RemoveAt(0);
 HeldTips.Add(MoveTemp(H));
}
void FS47Happenings::StepTips()
{
 if(HeldTips.IsEmpty()||!M||M->ModalOpen())return;
 if(HeldTips[0].Until<Paced){HeldTips.RemoveAt(0);return;}
 if(CanHearCb()&&!(M->CB.IsValid()&&M->CB->bBusy)&&!FS47FieldRadio::DaleOnAir(M)){FHeldTip H=MoveTemp(HeldTips[0]);HeldTips.RemoveAt(0);Cb(H.Lines,H.Voice,false,MoveTemp(H.OnHeard));}
 else if(M->FieldRadio.IsValid()&&M->FieldRadio->CarriedOrDesk(M)&&!HeldTips[0].Passed.IsEmpty()){FHeldTip H=MoveTemp(HeldTips[0]);HeldTips.RemoveAt(0);FS47FieldRadio::Report(M,H.Passed,S47HapByDale(MoveTemp(H.OnHeard),MoveTemp(H.OnDale)));}
}
FString FS47Happenings::Spoken(const FString& Title)
{
 // A sign's capitals are not what a driver calls a place (STATION 01 in the catalogue).
 if(Title.Contains(TEXT("STATION")))return TEXT("the old survey station up the track");
 bool bCaps=Title.Len()>3;for(const TCHAR C:Title)if(FChar::IsLower(C)){bCaps=false;break;}
 if(bCaps)return Title.ToLower();
 // Nobody on nineteen says the whole of "the salt lick and trough": the first of it does (the text critic, 8 November).
 FString Short=Title;int32 And=Short.Find(TEXT(" and "));
 if(And>4)Short=Short.Left(And);
 return Short;
}
void FS47Happenings::Noticed(const FString& Id,double Dist,const TCHAR* How,int32 Ser)
{
 if(!M||!M->Freeform)return;
 const bool bNear=Dist<0||Dist<S47Hap::NearByM;
 const double H=HourOfNight(M->Freeform->Clock());
 // Between eleven and one only what came near counts: a light far off or a word on the radio does not (StepLate).
 if(H>=23&&H<25&&bNear)bLate=true;
 const int32 Key=Ser>0?Ser:Now.Serial;
 if(Key<=0||NoticedSerials.Contains(Key))return;
 NoticedSerials.Add(Key);
 // DREAD-20261110: what is first seen out there is felt too (a bought hit; nothing without the files, and never twice for one thing).
 if(How&&FCString::Strstr(How,TEXT("sight"))&&M->FieldRadio)
 {
  const int32 Scare=FS47EncounterSound::ScareFor(Id.IsEmpty()?Now.Id:Id,Dist);
  if(Scare>=0)M->FieldRadio->Scare(Scare,Dist<0?1.:FMath::Clamp(1.-Dist/600.,.3,1.));
 }
 const bool bForced=Ser<=0&&Now.bForced;
 if(!bForced){++Tally.NNoticed;NoticedNight=FS47FreeformSession::NightOf(M->Freeform->Clock());if(bNear)++Tally.NNear;if(Dist<1e5)Tally.Nearest=FMath::Min(Tally.Nearest,FMath::Max(0.,Dist));LullNoticed();} // M1-LULL-20261122
 // FELT-WEEK1-REST-20261114 (8): what he took in leaves one plain line on tonight's sheet (FS47NightLog::NoteFelt keeps it to one)
 if(!bForced&&M->Freeform->NightLog)
 {
  const FString Kind=How?FString(How):FString();
  M->Freeform->NightLog->NoteFelt(Kind.Contains(TEXT("sight"))?TEXT("Something out there caught my eye. I could not say what it was.")
   :Kind.Contains(TEXT("radio"))?TEXT("Something on the radio I could not place.")
   :TEXT("Heard something out there I could not place."));
 }
 if(!bForced&&M->Rhythm)M->Rhythm->TensionFelt(Id.IsEmpty()?Now.Id:Id,Dist,How?FString(How):FString(TEXT("here"))); // TENSION-20261127 slice 1: felt, not fired
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s noticed day %d %s %s by %s%s"),Id.IsEmpty()?*Now.Id:*Id,M->Freeform->Day(),*S47Hap::ClockText(M->Freeform->Clock()),Dist<0?TEXT("at the player"):Dist>=1e5?TEXT("far off"):*FString::Printf(TEXT("at %.0f m"),Dist),How?How:TEXT("here"),bForced?TEXT(", F10"):TEXT(""));
}
void FS47Happenings::CloseTally(int32 NewNight)
{
 if(Tally.Night>0&&Tally.Night!=NewNight)
 {
  UE_LOG(LogS47Happen,Display,TEXT("%s"),*SummaryText());
 }
 if(Tally.Night!=NewNight){Tally=FTally();Tally.Night=NewNight;NoticedSerials.Reset();}
}
// The tour greps "summary: N started, N noticed": those first fields keep their meaning (happenings alone); what the other
// systems met follows them (M1-MEASURE-20261113), then the two together.
FString FS47Happenings::SummaryText() const
{
 FString Line=FString::Printf(TEXT("S47: happenings night %d summary: %d started, %d noticed, %d of them near (under %.0f m), %d dangers met, nearest %s, %d refusals"),Tally.Night,Tally.NStarted,Tally.NNoticed,Tally.NNear,S47Hap::NearByM,Tally.NMet,Tally.Nearest<1e8?*FString::Printf(TEXT("%.0f m"),Tally.Nearest):TEXT("none"),Tally.NRefused);
 Line+=FString::Printf(TEXT(", other noticed: %d"),Tally.NOther);
 if(Tally.Other.Num())
 {
  TArray<FString> Parts;for(const TPair<FString,int32>& O:Tally.Other)Parts.Add(FString::Printf(TEXT("%s %d"),*O.Key,O.Value));
  Line+=TEXT(" (")+FString::Join(Parts,TEXT(", "))+TEXT(")");
 }
 Line+=FString::Printf(TEXT(", all noticed: %d"),Tally.NNoticed+Tally.NOther);
 return Line;
}
void FS47Happenings::OtherNoticed(const TCHAR* Kind,const FString& Key)
{
 if(!Kind||!*Kind)return;
 const FString Once=FString(Kind)+TEXT("|")+Key;
 if(Tally.OtherKeys.Contains(Once))return;
 Tally.OtherKeys.Add(Once);++Tally.NOther;LullNoticed(); // M1-LULL-20261122
 const FString KindText(Kind);
 if(M&&M->Rhythm)M->Rhythm->TensionOther(KindText); // TENSION-20261127 slice 1
 Tally.LastOther=KindText; // SAVE-VHS-20261122: the last kind noticed (a repeated kind moves no row), for the save sleeve
 TPair<FString,int32>* Row=Tally.Other.FindByPredicate([&KindText](const TPair<FString,int32>& O){return O.Key==KindText;});
 if(Row)++Row->Value;
 else Tally.Other.Emplace(KindText,1);
 UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: other noticed, %s (%s)"),Tally.Night,Kind,Key.IsEmpty()?TEXT("-"):*Key);
}
void FS47Happenings::TellOther(US47Main* Main,const TCHAR* Kind,const FString& Key)
{
 if(Main&&Main->IsFreeform()&&Main->Freeform&&Main->Freeform->Happenings)Main->Freeform->Happenings->OtherNoticed(Kind,Key);
}
void FS47Happenings::Refused(const FString& Id,const FString& InWhy)
{
 // TRIGGERS-20261201 (s47.tension.Triggers): turned away for where the player is, a draw becomes an offer that waits at its place (Due)
 if(S47Tension::TriggersOn()&&PlaceRefusal(InWhy)&&Plan.Contains(Id)&&!PlaceWaits.Contains(Id))
 {
  PlaceWaits.Add(Id);
  UE_LOG(LogS47Happen,Display,TEXT("S47: tension night %d: offer %s waits at its place until %s (%s)"),PlanNight,*Id,*S47Hap::ClockText(FMath::Fmod(DangerUntil,24.)*3600.),*InWhy);
 }
 // SUBSTITUTE-20261127: "the rhythm says not now" names the rhythm's own reason, and the last refusal is kept for the night's end
 FString Why=InWhy;
 if(S47Tension::SubstituteOn())
 {
  if(Why==TEXT("the rhythm says not now")&&M&&M->Rhythm)
  {
   const FS47Verdict V=M->Rhythm->May(FName(*Id),M->Rhythm->ReadNow());
   if(!V.bMay)Why+=FString::Printf(TEXT(" (%s)"),*V.Why.ToString());else if(ScenarioHolds())Why+=TEXT(" (a scenario holds the night)");else if(M->Freeform&&M->Freeform->CrosstalkHolds(Id,PromiseOwnEnd(Id)))Why+=TEXT(" (held for a CROSSTALK promise)");
  }
  LastNo.Add(Id,Why);
 }
 // Each reason a draw is turned away for, once a night, so that a draw never dies without the log saying why.
 const FString Key=Id+TEXT("|")+Why;
 if(RefusedSaid.Contains(Key))return;
 RefusedSaid.Add(Key,Why);++Tally.NRefused;
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s refused day %d %s: %s"),*Id,M&&M->Freeform?M->Freeform->Day():0,M&&M->Freeform?*S47Hap::ClockText(M->Freeform->Clock()):TEXT("--:--"),*Why);
}
FVector FS47Happenings::PlayerAt() const
{
 if(!M||!M->Player)return FVector::ZeroVector;
 if(const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr)return D->Pos;
 return M->Player->Pos;
}
double FS47Happenings::AwayFrom(const FVector& At) const{const FVector P=PlayerAt();return FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(P.X,P.Z));}
double FS47Happenings::AwayNow(const FString& Id) const
{
 FVector At;
 if(Now.Id==Id&&LiveAt(At))return AwayFrom(At);
 if(const TCHAR* Kind=S47Hap::SiteKindOf(Id);*Kind)
 {
  const FSite* S=SiteOf(Kind);if(!S)return -1;
  if(WorldOf(S->X,S->Z,At))return AwayFrom(At);
  // On another ground: road-local, as far as the land goes.
  double Px=0,Pz=0;if(PlayerRoad(Px,Pz))return FVector2D::Distance(FVector2D(S->X,S->Z),FVector2D(Px,Pz));
 }
 return -1;
}
bool FS47Happenings::TakePointOut(FS47FreeformDirector* Director,int32 Night)
{
 if(!Director)return true;
 if(!Director->MayPointOut(Night))return false;
 Director->NotePointOut(Night);return true;
}
// D45-20261110 (D45-26): the first night's burst and unease, from the seed, the same in any Continue.
double FS47Happenings::FirstBurstHour(int32 Seed){return FirstBurstHourFor(Seed,FirstHourOn());}
// FIRSTHOUR-20261122: with the first hour, 22:00 to 22:15 (the same roll), so that it comes before the hiss's lesson is forgotten
double FS47Happenings::FirstBurstHourFor(int32 Seed,bool bFirstHour){return FirstBurstFrom+(bFirstHour?.25:FirstBurstSpan)*FS47NightRhythm::Roll(Seed,1,0x42555253u+1u);}
double FS47Happenings::FirstUneaseHour(int32 Seed)
{
 const double Burst=FirstBurstHour(Seed),Own=FirstBurstFrom+FirstBurstSpan*FS47NightRhythm::Roll(Seed,1,0x55415400u);
 // Not on top of the burst: half an hour off it, still inside the same window.
 if(FMath::Abs(Own-Burst)>=.4)return Own;
 return Burst<FirstBurstFrom+FirstBurstSpan*.5?Burst+.5:Burst-.5;
}
bool FS47Happenings::FirstBurstOwed(int32 Night) const
{
 static const FString BurstId(TEXT("array_burst")); // (FIRSTHOUR-20261122: asked each frame by the mission on the first night: no string made)
 if(Night!=1||PlanNight!=1||!Plan.Contains(BurstId)||LastDays.Contains(BurstId)||Now.Id==BurstId||!M||!M->Freeform)return false;
 return HourOfNight(M->Freeform->Clock())<FirstBurstUntil;
}
bool FS47Happenings::Stirred(const TArray<FStir>& Near,double X,double Z,int32 Day)
{
 for(const FStir& S:Near)if(S.Night<=Day&&S.Night>=Day-StirNights&&FVector2D::Distance(FVector2D(S.X,S.Z),FVector2D(X,Z))<=StirReach)return true;
 return false;
}
bool FS47Happenings::StirredNear(double X,double Z) const
{
 if(!M||!M->Freeform)return false;
 TArray<FStir> Near=Past;
 for(const FSite& S:Sites)Near.Add({S.X,S.Z,S.Night});
 return Stirred(Near,X,Z,M->Freeform->Day());
}
bool FS47Happenings::IsNightFinding(const FString& Id)
{
 for(const TCHAR* K:S47Hap::NightKeys)if(Id.StartsWith(K)&&(S47M1::Reach()||!S47Hap::ReachKey(K)))return true;
 return false;
}
TArray<FString> FS47Happenings::NightFindingKinds()
{
 TArray<FString> Out;
 for(const TCHAR* K:S47Hap::NightKeys){FString Kind=K;Kind.RemoveFromEnd(TEXT("_d"));Kind.RemoveFromEnd(TEXT("_"));Out.AddUnique(Kind);}
 return Out;
}
FString FS47Happenings::NightFindingKind(const FString& Id)
{
 for(const TCHAR* K:S47Hap::NightKeys)if(Id.StartsWith(K)&&(S47M1::Reach()||!S47Hap::ReachKey(K))){FString Kind=K;Kind.RemoveFromEnd(TEXT("_d"));Kind.RemoveFromEnd(TEXT("_"));return Kind;}
 return FString();
}
FString FS47Happenings::RestBlock() const
{
 if(Now.Id==TEXT("big_night"))return TEXT("Not now. Not with every light in the place doing that.");
 if(!Now.bDanger||!Now.bMet)return FString();
 if(Now.Id==TEXT("car_light"))return TEXT("Not with that light still over the truck.");
 if(Now.Id==TEXT("hitchhiker"))return TEXT("Not with her out there.");
 if(Now.Id==TEXT("figure_near"))return TEXT("Not with that out there in the dark.");
 return TEXT("Not with that voice on the set.");
}
bool FS47Happenings::HoldsTaking() const{return (!Now.Id.IsEmpty()&&Now.bDanger&&Now.Watch>Now.Age)||bSiegeTaking||bGradeTaking;} // (SCEN-SIEGE-20261122: the siege's own taking is the siege's meeting) (SCEN-GRADE-20261122: and the grade's held legs)
void FS47Happenings::MeetDanger()
{
 if(Now.bMet||!Now.bDanger||Now.Id.IsEmpty())return;
 Now.bMet=true;
 if(!Now.bForced){++MetTotal;++Tally.NMet;}
 if(M&&M->Rhythm)M->Rhythm->Began(FName(*Now.Id));
 const double Away=AwayNow(Now.Id);
 Noticed(Now.Id,Away,TEXT("meeting it"));
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s met after %.0f s, %s: the night's danger"),*Now.Id,Now.Age,Away<0?TEXT("at the player"):*FString::Printf(TEXT("%.0f m from the player"),Away));
}
// Out on foot while it watches: the light comes down over the player, and that is this meeting (S47Taken::RulesAllow, SameMeeting).
void FS47Happenings::StepWatch()
{
 if(Now.Id.IsEmpty()||Now.Watch<=Now.Age||Now.Stage>=7||!M->Freeform)return;
 auto* F=M->Freeform.Get();
 if(Driving()||!Outdoors()||!F->Taken||F->Taken->Busy()||!M->Player)return;
 // The light over the figure comes down where it stood: run far enough from there and it does not reach (StepFigure ends it).
 if(Now.Id==TEXT("figure_near")&&AwayFrom(Now.At)>75)return;
 const FVector Above(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 MeetDanger();
 // CLOSE-ENCOUNTERS-20261118 (CE-4, the rarest): the light takes only on a taking night, or when they have been provoked (their attention
 // at its visit level, an answer tonight); otherwise it goes up and away, as when the rules would not have it.
 const bool bTakes=Now.bForced||S47CloseEncounter::LightTakes(F->Seed(),FS47FreeformSession::NightOf(F->Clock()),NightHour(F->Clock()),F->Provoked(),F->Taken->CaseTakeHere(F)); // WEEKCASE-E-20261127: the case's own place
 if(bTakes&&F->Taken->BeginOver(ES47Taker::Roswell,Now.Title.IsEmpty()?FString(TEXT("the road")):Now.Title,Above,Now.bForced))
 {
  Now.Stage=8;
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s: out on foot under it, the light comes down"),*Now.Id);
 }
 else
 {
  // The rules would not have it (or it could not be): the light goes up and away instead.
  Now.Stage=7;Now.Watch=-1;
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s: out on foot under it, and it goes up"),*Now.Id);
 }
}
void FS47Happenings::PutAway(const FString& Id)
{
 static const TCHAR* const What[][2]={{TEXT("car_dies"),TEXT("passer")},{TEXT("landing"),TEXT("lander")},{TEXT("car_light"),TEXT("lander")},{TEXT("cb_echo"),TEXT("lander")},{TEXT("hitchhiker"),TEXT("hitcher")},
  {TEXT("humor"),TEXT("car")},{TEXT("humor"),TEXT("singer")},{TEXT("humor"),TEXT("hairy")},{TEXT("humor"),TEXT("zet")},{TEXT("phone_empty"),TEXT("phone")},{TEXT("horizon_figure"),TEXT("shade")},
  {TEXT("room6_tv"),TEXT("tvlight")},{TEXT("town_blackout"),TEXT("townglow")},{TEXT("animals_flee"),TEXT("rabbits")},{TEXT("dust_devil"),TEXT("devil")},{TEXT("figure_near"),TEXT("shade")},{TEXT("figure_near"),TEXT("lander")},
  {TEXT("big_night"),TEXT("bigglow_column")},{TEXT("big_night"),TEXT("bigglow_fall")},{TEXT("big_night"),TEXT("bigglow_rise")},{TEXT("big_night"),TEXT("bigflash")},
  {TEXT("eyes_window"),TEXT("eyes")},{TEXT("beam_figure"),TEXT("shade")},{TEXT("dish_lights"),TEXT("lander")}, // (N1110: the camera moments')
  {TEXT("cemetery_lamp"),TEXT("lantern")},{TEXT("shack_lamp"),TEXT("shacklamp")},{TEXT("road_flare"),TEXT("flare")}}; // NIGHT31-PLACES-20261114
 if(M&&IsValid(M->Web.Get()))for(const auto& W:What)if(Id==W[0])for(const auto& P:Props)if(P&&P->Kind==W[1])ShowProp(*P,false);
 // The body a figure or a glimpse was given (glimpse_*), whichever it was.
 if((Id==TEXT("horizon_figure")||Id==TEXT("figure_near")||Id==TEXT("road_glimpse")||Id==TEXT("beam_figure"))&&M&&IsValid(M->Web.Get()))for(const auto& P:Props)if(P&&P->Kind.StartsWith(TEXT("glimpse_")))ShowProp(*P,false);
 if(Id==TEXT("room6_tv")&&M&&IsValid(M->Audio))M->Audio->TvHiss({});
 if(Id==S47ArcadeWakes::Id)PutAwayArcade(); // ARCADE-WAKES-20261122: the tune stopped, the cabinet let go
}

bool FS47Happenings::StartEvent(const FString& Id,const FString& Variant,bool bForced,FString& Why)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()){Why=TEXT("Freeform only");return false;}
 if(!bForced&&F->InTutorial()){Why=TEXT("the first shift");return false;}
 // UFO-CLOSE-20261203: a craft pass or the light at SARO's windows holds the night (and every stall these events start)
 if(!bForced&&S47UfoClose::CraftNow()){Why=TEXT("a craft holds the night");return false;}
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 const TCHAR* SpineLead=SpineLeadOf(Night);
 const bool bSpine=!bForced&&SpineLead&&Id==SpineLead;
 if(bSpine&&!Due(Id)){Why=TEXT("outside the lead's window or already played");return false;}
 // CRYPTID-QUIET-20261203 (S47Cryptid): in a cryptid's quiet none of the crew's things start (the Hive keeps off; no clock runs ahead),
 // and with s47.cryptid.Arc the woman by the road only on her one night of week three. Never the spine's lead, a big night or a promise kept.
 if(!bForced&&!bSpine&&S47Cryptid::Refuses(Id,F->Seed(),Night,S47Cryptid::Yields()?1.:S47Cryptid::Here(),Why))return false;
 // LOUD-SLOTS-20261203 (s47.hive.LoudSlots, review A): the Hive's hook act only with room in the night's loud budget (counted when shown)
 if(!bForced&&!bSpine&&!S47HiveAuthor::HookMay(Id,Night,NightHour(F->Clock()))){Why=S47NightShape::Holds(S47LoudSlots::ESys::Hook,Night,NightHour(F->Clock()),false,Id)?TEXT("waiting for the night's peak"):TEXT("no loud slot left tonight");return false;} // (NIGHT-SHAPE-20261203)
 const bool bGround=!S47Hap::Background(Id);
 if(Id==TEXT("big_night")&&!bForced)
 {
  FS47FieldTicker::CancelForTest();
  FS47HiveFieldManifest::CancelForTest();
 }
 if(bGround&&!Now.Id.IsEmpty()){Why=FString::Printf(TEXT("%s is on"),*Now.Id);return false;}
 if(!bForced&&bGround&&Id!=TEXT("big_night")&&S47NightTally::Busy()){Why=TEXT("another loud act is under way");return false;}
 // CRIT9-20261109: from ten to two the night is the week's case's (FS47WeekCase::HoldsFarm): nothing on the ground but the humor.
 const bool bRoadToCase=bSpine&&Night==7&&F->WeekCase&&!F->WeekCase->HoldsGround();
 // HUMOR-LATE-20261203 (s47.happen.HumorLate): the humour's exception is gone; the week's case holds its night from it too
 if(!bForced&&bGround&&(Id!=TEXT("humor")||S47HumorLate::On())&&((!bRoadToCase&&FS47WeekCase::HoldsFarm(M))||FS47WeekCasePost::HoldsPlace(M))){Why=TEXT("the week's case has the night");return false;}
 // D46-20261110 (D46-11): the event's script may hold it back by its gates (Content/Director/Events/<id>.json); never an F10 start.
 if(!bForced&&!S47EventScript::Allows(M,Id,Why))return false;
 // N1110 (ANIMALS-20261108): out on foot, the animals go first (a covey up all at once, a coyote stopped and staring) and the event follows
 // a few seconds later (FS47AnimalWarn, its scripts animals_warn_*.json); once a night at most, and only when the event is likely to come.
 if(!bForced&&FS47AnimalWarn::Warned(Id))
 {
  if(!AnimalWarn)AnimalWarn=MakeShared<FS47AnimalWarn>(M);
  const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
  const bool bFit=(SituationNow()&S47Hap::NeedFoot)&&(Id!=TEXT("beam_figure")||bLamp)&&(Id!=TEXT("dish_lights")||M->Web->Area()==TEXT("saro"));
  // M1-FLOOR-20261113: the rhythm first (loosened as the floor asks it), so that the animals never go up for what may not follow. The
  // tour's night 12: the floor's figure was held for the animals during a rest at 03:00, and came back refused at 03:23.
  if(bFit&&AnimalWarn->WouldAsk(Id,FS47FreeformSession::NightOf(F->Clock()))&&!MayStart(Id)){Why=TEXT("the rhythm says not now");return false;}
  if(!AnimalWarn->Hold(Id,Variant,bFit,Why))return false;
 }
 bool bOk=false;const int32 SitesBefore=Sites.Num();
 if(Id==TEXT("car_dies"))bOk=BeginCar(bForced,Why);
 else if(Id==TEXT("clock_ahead"))bOk=BeginAhead(bForced,Why);
 else if(Id==TEXT("cattle_ring"))bOk=BeginCattle(bForced,Why);
 else if(Id==TEXT("cb_stranded"))bOk=BeginStranded(Variant,bForced,Why);
 else if(Id==TEXT("cb_echo"))bOk=BeginEcho(bForced,Why);
 else if(Id==TEXT("landing"))bOk=BeginLanding(bForced,Why);
 else if(Id==TEXT("hitchhiker"))bOk=BeginHitcher(bForced,Why);
 else if(Id==TEXT("stranded_rv"))bOk=BeginRv(bForced,Why);
 else if(Id==TEXT("humor"))bOk=BeginHumor(Variant,bForced,Why);
 else if(Id==TEXT("figure_near"))bOk=BeginFigure(Variant,bForced,Why);
 else if(Id==TEXT("big_night"))bOk=BeginBig(Variant,bForced,Why);
 else bOk=BeginMore(Id,Variant,bForced,Why);
 if(!bOk)return false;
 if(bSpine&&Night!=6&&Night!=7){SpineDone.Add(Night);UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s begins, the night's lead"),Night,*Id);} // TOM-1127-22
 ++Serial;TryAt.Remove(Id);
 // Its start on the night's clock, for what is measured in the night's minutes.
 if(Now.Id==Id&&Now.Clock<=0)Now.Clock=F->Clock();
 if(!bForced)++Tally.NStarted;
 // What stays out on the land is saved from now, so its day is too. What holds the ground counts its day when it is over
 // (EndEvent): one cut short by a Continue may be drawn again (or carries on, S47Hap::Resumable).
 const FSite* Made=Sites.Num()>SitesBefore?&Sites.Last():nullptr;
 if(Now.Id!=Id||bForced)LastDays.Add(Id,F->Day());
 // A danger is counted when the player meets it (MeetDanger), not when it is drawn.
 // NIGHT31-PLACES review: one of the places' that holds the ground is counted when the player notices it (S47NightPlaces.cpp), so that
 // one never noticed spends neither the night's start nor its cooldown.
 // ARCADE-WAKES-20261122: so is the cabinet outside the diner (S47ArcadeWakes.cpp), counted as it is seen or heard.
 if(M->Rhythm&&!IsDanger(Id)&&!(PlaceDef(Id)&&!S47Hap::Background(Id))&&Id!=S47ArcadeWakes::Id)M->Rhythm->Began(FName(*Id));
 // Between 23 and 01 only what was noticed near counts (StepLate): these are heard or felt as they start, the others when seen.
 // A word on the radio is noticed, but far: it does not count as something near.
 const double Away=AwayNow(Id);
 static const TCHAR* const AtOnce[]={TEXT("car_dies"),TEXT("clock_ahead"),TEXT("dogs_hush"),TEXT("town_blackout"),TEXT("hood_warm"),TEXT("truck_tracks"),TEXT("animals_flee")};
 for(const TCHAR* A:AtOnce)if(Id==A&&!(Id==TEXT("town_blackout")&&Now.Id==Id&&Now.Variant==TEXT("horizon")))Noticed(Id,Id==TEXT("dogs_hush")?Away:-1.,Id==TEXT("dogs_hush")?TEXT("sound"):TEXT("here"),Serial);
 // (ANYWHERE-20261108: a stuck driver passed on by Dale is noticed when Dale has said it, CallHeard; his truck is not heard of till then.)
 const FSite* Rig=Id==TEXT("cb_stranded")?SiteOf(TEXT("truck")):nullptr;
 if((Id==TEXT("cb_stranded")&&!(Rig&&!Rig->bHeard))||Id==TEXT("array_burst")||Id==TEXT("am_caller"))Noticed(Id,1e6,TEXT("the radio"),Serial);
 if(Made&&Made->bHeard)Noticed(Id,1e6,TEXT("the radio"),Made->Serial);
 if(Id==TEXT("phone_empty")&&Away>=0&&Away<60)Noticed(Id,Away,TEXT("sound"),Serial);
 // Where it is: the place it stands at or was heard of, for the log (the catalogue logs its own draws).
 const FString AtTitle=Made?FString::Printf(TEXT("%s (%s)"),*Made->Title,*Made->Place):Now.Id==Id&&!Now.Title.IsEmpty()?FString::Printf(TEXT("%s (%s)"),*Now.Title,*Now.Place):FString(TEXT("where the player is"));
 const FString& PlaceId=Made?Made->Place:Now.Place;
 if(!PlaceId.IsEmpty()&&F->EventPlaces)FS47EventPlaces::LogPick(Id,F->EventPlaces->Find(PlaceId),TEXT("night event"));
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening start %s%s day %d %s in %s at %s, %s%s"),*Id,Now.Id==Id&&!Now.Variant.IsEmpty()?*FString::Printf(TEXT(" (%s)"),*Now.Variant):TEXT(""),F->Day(),*S47Hap::ClockText(F->Clock()),*M->Web->Area(),*AtTitle,Away<0?TEXT("no distance"):*FString::Printf(TEXT("%.0f m from the player"),Away),bForced?TEXT(", F10"):TEXT(""));
 // D46-5-20261110: the player's own thought as it starts (S47Thoughts: its own pool, one in 90 real seconds, through the one queue).
 // PLAYTEST-D74-20261115 (Tom: the text came before anything was seen): the rabbits' thought comes once they have gone by (StepMore).
 // ANCHOR-ROAD-20261203: a crossing the bend holds out of sight thinks when it shows (StepMore), not now.
 if(Id!=TEXT("animals_flee")&&!(Id==TEXT("road_glimpse")&&Now.Id==Id&&S47RoadAnchors::GlimpseWaiting(Now.Serial)))S47Thoughts::Think(M,Id);
 M->RequestAutosave();
 return true;
}
void FS47Happenings::EndEvent(bool bEvidence)
{
 if(Now.Id.IsEmpty())return;
 const FString Id=Now.Id;const bool bDanger=Now.bDanger,bMet=Now.bMet,bForced=Now.bForced;
 const double Away=AwayNow(Id);const bool bNoticed=NoticedSerials.Contains(Now.Serial);
 if(Id==TEXT("road_glimpse")&&bGuardLive){bGuardLive=false;GuardCrossed(Now.bSeen);} // SCEN-CATTLEGUARD-20261121
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening end %s after %.0f s (%.0f min of the night)%s%s, %s, %s"),*Id,Now.Age,M&&M->Freeform&&Now.Clock>0?(M->Freeform->Clock()-Now.Clock)/60.:0.,bEvidence?TEXT(", kept"):TEXT(""),bDanger?(bMet?TEXT(", met"):TEXT(", never met")):TEXT(""),bNoticed?TEXT("noticed"):TEXT("not noticed"),Away<0?TEXT("no distance"):*FString::Printf(TEXT("%.0f m from the player"),Away));
 PutAway(Id);
 if(Id==TEXT("big_night"))EndBigEffects();
 if(M&&M->Audio)M->Audio->Stop(TEXT("hapEngine"),.6f);
 // The truck's lights are never left out by an event cut short.
 if(bDimmed&&M&&M->World){M->World->Trouble.Dim=1;bDimmed=false;}
 if(M&&M->Freeform&&!bForced)LastDays.Add(Id,M->Freeform->Day());
 // The voice is spent once it has been heard; unheard, it may still come.
 if(Id==TEXT("cb_echo")&&bMet)bEchoArmed=false;
 if(PlaceDef(Id))S47Gaze::ClosePrefix(TEXT("place:")); // GAZE-20261203: a place ended by any way: its gaze line (EndPlace's already closed it)
 S47RoadAnchors::CloseAct(Id); // ANCHOR-ROAD-20261203: ended by any way: the bend's or the mirror's hold dropped, its gaze line written
 Now=FActive();
 // A danger nobody met is followed by the short rest, not the long one.
 if(M&&M->Rhythm)M->Rhythm->Ended(FName(*Id),!bDanger||bMet);
 if(M)M->RequestAutosave();
}

void FS47Happenings::Step(double Dt)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()||!M->Web||!M->Player||!M->World||!Life.IsValid())return;
 S47Unlocks::Watch(M,BigRound,BigNight,BigLive(),BigHas(TEXT("unseen")),BigHas(TEXT("forced"))); // INVASION-UNLOCK-20261116 (the rule behind its switch)
 if(Scene.Get()!=M->Web.Get()){Props.Reset();Scene=M->Web;Sight.Init(M);if(M->Audio)for(const FString& K:LoopsOn)M->Audio->Stop(K,.3f);LoopsOn.Reset();} // (AFTER-TAKEN-20261109: a new scene stops what was looping, the projector or the generator, instead of forgetting it still plays)
 // The Cosmic one breathes and its stars drift while it is out there.
 for(const auto& P:Props)if(P&&P->bShown)for(S47TripoNew::FCosmicGlow& G:P->Cosmic)S47TripoNew::StepCosmicGlow(G,Dt);
 // UFO-TWINKLE-20261110: the glow of passer / lander / bigglow_fall twinkles as the sky lights do (FS47SkyGlint at a quarter pace, one phase per
 // lamp): a slow size drift on the glow balls of passer and lander, and colour on the point lights. Calm flashes damp it.
 if(!FS47SkyGlint::Plain())for(int32 Pi=0;Pi<Props.Num();++Pi)if(const auto& P=Props[Pi];P&&P->bShown&&(P->Kind==TEXT("passer")||P->Kind==TEXT("lander")||P->Kind==TEXT("bigglow_fall")))
 {
  const double Damp=M->Flow&&M->Flow->bCalmFlash?.2:1.;
  if(P->Kind!=TEXT("bigglow_fall")&&!P->Lamps.IsEmpty())
  {
   double Swell=1.;FS47SkyGlint::Gains(M->T*.25,200+Pi*4,FMath::DegreesToRadians(20.),&Swell);
   P->GlowK=1.+Damp*(Swell-1.);P->bPosed=false; // posed again at this size (PoseProp)
  }
  for(int32 Li=0;Li<P->Lamps.Num();++Li)if(UPointLightComponent* Lc=P->Lamps[Li].L.Get())
  {
   const FVector Gain=FS47SkyGlint::Gains(M->T*.25,200+Pi*4+Li,FMath::DegreesToRadians(20.));
   const double Mean=(Gain.X+Gain.Y+Gain.Z)/3.;
   Lc->SetLightColor(P->Lamps[Li].Base*FLinearColor(float(1.+Damp*(Gain.X/Mean-1.)),float(1.+Damp*(Gain.Y/Mean-1.)),float(1.+Damp*(Gain.Z/Mean-1.))));
  }
 }
 // Tom 12 Nov (d60): a running tap does not run on while the night is held (the reel deck, a console): its 22 s are night seconds,
 // so it was heard for as long as the hold lasted. It stops with the hold.
 if(F->Held()){if(Uneasy.I==5)EndUneasy();StepGeiger(0);StopDriveOutIdle(.3);return;} // (PLAY-1126-08: the drive-out's idle is not held on; it comes back with the step)
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 if(Night!=PlanNight)PlanTonight(Night);
 // What lasts is measured at the night's pace (NightPace): at x1 in play nothing changes.
 const double Pc=NightPace();Paced+=Dt*Pc;
 if(AheadSeconds>0&&AheadNight!=Night){AheadSeconds=0;UE_LOG(LogS47Happen,Display,TEXT("S47: happening clock_ahead over: the dash agrees again"));}
 const FString Area=M->Web->Area();
 if(Area!=LastArea){LastArea=Area;HideAll();for(const auto& P:Props)if(P)P->bPosed=false;}
 StepSays(Dt);
 if(!Now.Id.IsEmpty())StepEvent(Dt*Pc);
 StepSignal(); // CLOSE-ENCOUNTERS-20261118 (CE-5)
 StepSites(Dt);
 SiteSounds();
 StepTips();
 StepCalls(); // ANYWHERE-20261108
 StepReach(); // M1-REACH-20261121 (S47M1Reach.cpp): what lies out on the land, told of to a player under a roof
 StepAmWord(); // and 1420's caller, said again by Dale at SARO
 StepGrade(Dt); // SCEN-GRADE-20261122 (S47GradePlay.cpp): its own nights (31 to 40) and hours; its held legs are the night's danger and ask for it
 StepCattleGuard(Dt); // SCEN-CATTLEGUARD-20261121 (S47CattleGuardPlay.cpp): it keeps to its own nights, hours and rules
 StepSiege(Dt); // SCEN-SIEGE-20261122 (S47SiegePlay.cpp): scenario L, nights 34 to 45; the siege is the night's danger and asks for it, a taking the gate
 StepFarSigns(Dt); // M1-FARSIGNS-20261121 (S47FarSignsPlay.cpp): the far signs of C, E, F and G for the player at SARO or on the road
 StepDriveOut(Dt); // PHOTO-LOOP-20261122 (S47DriveOut.cpp): once in four nights, two lights by a far gate, called in; harmless
 StepFigureBack(); // PHOTO-SNEAK-20261130 (4): figure_near's second look, once a night
 StepPump(Dt); // SCEN-PUMP-20261122 (S47PumpPlay.cpp): its own nights (33 to 42), hours and tiers; its coming at the player is the night's danger and asks for it
 StepCairn(Dt); // SCEN-CAIRN-20261121 (S47CairnPlay.cpp): it keeps to its own nights, hours and rules, and is never a danger
 StepSchoolYard(Dt); // SCEN-SCHOOLYARD-20261121 (S47SchoolYardPlay.cpp): its forewarnings are never a danger; its visit asks the rhythm for the night's one
 StepShadowMan(Dt); // SCEN-SHADOWMAN-20261121 (S47ShadowManPlay.cpp): its own nights (22 to 30), hours and rules; the chase and the lost time are the night's danger and ask for it
 StepHaulroad(Dt); // SCEN-HAULROAD-20261122 (S47HaulroadPlay.cpp): scenario N, nights 36 to 46 from 22:00; the lift and the lunge are the night's danger and ask for it
 StepCe5(Dt); // SCEN-CE5-20261121 (S47ExposedPlay.cpp): scenario H, its own nights and hours; its answer makes the night exposed
 StepExposed(Dt); // the exposed night and its dread ladder, until the morning's traces
 StepRedHill(Dt); // SCEN-REDHILL-20261122 (S47RedHillPlay.cpp): scenario M, nights 35 to 45, 22:00 to 03:00; its faint and its taking are the night's danger and ask for it
 StepBigAfter();
 // The night by its own rules: only where a real game is played (or a test asks for them), never in the first shift.
 // The first big night asks for itself in the first shift too (it waits for the shift to end, and is never lost to it).
 if(F->RulesLive()||bBigDevNatural)StepBigDue();
 // (SCEN-CATTLEGUARD-20261121: the cattle guard's game test keeps the night to its scenario alone.)
 // (SCEN-CAIRN-20261121: the cairn's game test keeps the night to its scenario alone.)
 // (SCEN-SCHOOLYARD-20261121: so does the schoolyard's.)
 // (SCEN-SHADOWMAN-20261121: so does the shadow man's.)
 // (SCEN-CE5-20261121: so does the exposed night's.)
 // (SCEN-REDHILL-20261122: and the red light's.)
 if(F->RulesLive()&&!F->InTutorial()&&!bGuardTest&&!bCairnTest&&!bYardTest&&!bCe5Test&&!bShadowTest&&!bRedHillTest)
 {
  LeaveMissedSpineTrace(Night);
  StepSpineRows(); // TOM-1127-22: the cow not looked at by dawn, the slip the morning after a miss
  StepSpineBeats(Dt); // TOM-1127-22 (s47.spine.Weeks24b): the chain's beats on nights 10, 19, 21 and 25, their misses and slips
  StepSwap();
  // LEAD-FIX-20261110: a landing a slip pointed at, sitting (StartLanding gave it more than a landing's own length): what it holds back
  // below is held for that long more (SitHeld, Due), one at a time and right after, never two on the ground at once.
  const bool bSitHolds=Now.Id==TEXT("landing")&&!Now.bForced&&Now.Len>S47Hap::LandingLen;
  const double SitDt=bSitHolds?S47Hap::SitHold(SitHeldClock,F->Clock()):0.;
  SitHeldClock=bSitHolds?F->Clock():-1.;
  static const TCHAR* const Order[]={TEXT("figure_near"),TEXT("hitchhiker"),TEXT("cb_echo"),TEXT("car_light"),TEXT("car_dies"),TEXT("road_glimpse"),TEXT("cb_stranded"),TEXT("landing"),TEXT("humor"),TEXT("array_burst"),
   TEXT("dogs_hush"),TEXT("phone_empty"),TEXT("horizon_figure"),TEXT("eyes_window"),TEXT("beam_figure"),TEXT("dish_lights"),TEXT("room6_tv"),TEXT("town_blackout"),TEXT("animals_flee"),TEXT("dust_devil"),
   TEXT("cattle_ring"),TEXT("stranded_rv"),TEXT("carcass"),TEXT("house_lit"),TEXT("cinema_film"),TEXT("missing_person"),TEXT("truck_tracks"),TEXT("hood_warm"),TEXT("am_caller"),
   // NIGHT31-PLACES-20261114
   TEXT("road_flare"),TEXT("bay_door"),TEXT("school_swing"),TEXT("windmill_knock"),TEXT("mine_knock"),TEXT("cemetery_lamp"),TEXT("shack_lamp"),TEXT("cairn_stones"),TEXT("trough_birds"),
   S47ArcadeWakes::Id}; // ARCADE-WAKES-20261122
  for(const TCHAR* Id:Order)
  {
   if(!Due(Id)||Paced<TryAt.FindRef(Id))continue;
   if(FString(Id)==TEXT("school_swing")&&SchoolYardHolds(F->Seed(),Night))continue; // SCEN-SCHOOLYARD-20261121: the scenario's own swing moves on its nights
   const bool bGround=!S47Hap::Background(FString(Id));
   if(bGround&&PumpS.Up())continue; // SCEN-PUMP-20261122: nothing else takes the ground while it stands at the water
   // Nothing else, not even a word on the CB, while a danger holds the ground.
   if((bGround||Now.bDanger)&&!Now.Id.IsEmpty()){if(bGround&&SitDt>0&&Now.Id!=Id)SitHeld.FindOrAdd(FString(Id))+=SitDt;continue;}
   FString Why;
   if(StartEvent(Id,FString(),false,Why))break;
   // Not here, not now: said once for each reason, and asked again in a few seconds of the night's pace, not every frame.
   Refused(Id,Why);
   TryAt.Add(Id,Paced+3.);
   if(RedrawForPlace(Id,Why))break; // M1-WHEREIAM-20261122
  }
  StepLate();
  StepFloor(); // M1-FLOOR-20261112
  StepLull(); // M1-LULL-20261122
  StepCues();
  // CHAIN-5B-20261109: the word of tonight on the CB (WordOfTonight), now and then while the player sits at it and the channel is quiet.
  if(CanHearCb()&&Now.Id.IsEmpty()&&HeldTips.IsEmpty()&&WordNight!=Night&&Paced>=WordTry&&!(M->CB.IsValid()&&M->CB->bBusy)&&!FS47FieldRadio::DaleOnAir(M))
  {
   WordTry=Paced+120;
   if(FS47NightRhythm::Roll(F->Seed(),int32(F->Clock()/600.),0x574f5244u)<.35f){const FString Said=WordOfTonight(TEXT("cb"));if(!Said.IsEmpty())Cb({Said},TEXT("man"),false);}
  }
 }
 StepWatch();
 StepReport();
 StepUnease(Dt);
 StepGeiger(Dt);
 StepFirstDay(); // D46-20261110 (D46-3): the first day's script (S47FirstDay.cpp)
 // N1110 (ANIMALS-20261108): an event the animals went ahead of, its few seconds up
 // M1-FLOOR-20261112: the one the floor offered is let through as loosened as it was asked.
 if(AnimalWarn){FString WId,WVar;while(AnimalWarn->Due(WId,WVar)){FString WWhy;bFloorTry=!FloorWarned.IsEmpty()&&WId==FloorWarned;if(bFloorTry)FloorWarned.Empty();const bool bFloorIt=bFloorTry;const bool bWent=StartEvent(WId,WVar,false,WWhy);bFloorTry=false;if(!bWent)Refused(WId,WWhy);else if(bFloorIt){FloorStarted(FS47FreeformSession::NightOf(M->Freeform->Clock()));LeaveFloorTrace(WId);}}}
 // N1110 (rhythm): a false alarm in the evening, the ease eight to ten minutes after a danger
 if(!Calm)Calm=MakeShared<FS47Calm>(M);
 Calm->Step(Dt);
 // RIG-NORDIC-COSMIC-20261122: the Nordic and the Cosmic one on their own clips while shown (S47FigureRig), last, after every scenario
 // has posed its props this frame: turned to where the prop is turned, the head first, walking or running only when it really goes.
 {
  bool bEye=false;FVector EyeAt=FVector::ZeroVector;
  for(const auto& P:Props)if(P&&P->bShown&&P->Rig&&P->Rig->Drawn())
  {
   if(!bEye){bEye=true;EyeAt=FS47Cam::Of(M->Player).Pos;}
   P->Rig->Step(Dt,P->Yaw,P->Foot,EyeAt,false);
  }
 }
}

// Tom, 8 November: something every night, also between eleven and one. If nothing has come by half past twelve, the best of these that
// fits where the player is now comes, still asking the rhythm.
void FS47Happenings::StepLate()
{
 auto* F=M->Freeform.Get();
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 const double H=HourOfNight(F->Clock());
 if(H<23||H>=25||LateNight==Night)return;
 // Something near the ground between eleven and one, of this or any other system, or a piece of unease. Lights in the sky or far
 // off do not count (Tom's coordinator, 8 November): the watch is for what comes close.
 if(!bLate)
 {
  static const TCHAR* const Sky[]={TEXT("flyover"),TEXT("response_lights"),TEXT("farm_lights"),TEXT("town_lights"),TEXT("dusk_orb"),TEXT("sky_formation"),TEXT("sky_high")};
  FName Busy=NAME_None;if(M->Rhythm)Busy=M->Rhythm->ReadNow().Busy;
  // Our own are counted only once noticed (Noticed), not because they hold the ground.
  if(!Now.Id.IsEmpty()&&Busy==FName(*Now.Id))Busy=NAME_None;
  if(F->Director&&F->Director->Busy()&&Busy.IsNone())Busy=FName(*F->Director->ActiveEvent());
  bool bSky=false;for(const TCHAR* S:Sky)bSky|=Busy==FName(S);
  bLate=!Busy.IsNone()&&!bSky;
 }
 if(bLate){LateNight=Night;return;}
 // From tonight's hour (half past eleven to ten to one), the first that fits where the player is now, in tonight's order, tried
 // again every ten minutes until one. Some nights it is a hush instead: the crickets stop, and nothing comes.
 if(H<LateAt||F->Clock()<LateTryClock)return;
 LateTryClock=F->Clock()+600;
 if(bLateHush)
 {
  S47HapOmen::Forewarn(M,TEXT("happen:late_hush"),Eye(),nullptr,150,.45,150);
  LateNight=Night;
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings: between 23:00 and 01:00 on night %d, a hush"),Night);
  return;
 }
 // A calm night (FS47NightRhythm::Quiet) has no lights and no calls that lead anywhere: only the small ones then.
 // Only what happens at the player, seen or heard where they stand (NeedNear): never a camper or a cinema kilometres off (critics).
 const bool bQuiet=F->QuietNight(Night);
 const uint32 Sit=SituationNow();
 for(const FString& Id:SwapOrder(Night))
 {
  if(LastDays.FindRef(Id)==F->Day()||!(NeedMask(Id)&Sit)||!(NeedMask(Id)&S47Hap::NeedNear))continue;
  if(bQuiet&&!(NeedMask(Id)&S47Hap::NeedSmall))continue;
  FString Why;
  if(StartEvent(Id,FString(),false,Why))
  {
   const double Away=AwayNow(Id);
   LateNight=Night;UE_LOG(LogS47Happen,Display,TEXT("S47: happenings: nothing near between 23:00 and 00:30 on night %d, so %s, %s"),Night,*Id,Away<0?TEXT("where the player is"):*FString::Printf(TEXT("%.0f m from the player"),Away));
   return;
  }
 }
 // Or a piece of unease, which needs no more than the player being somewhere.
 if(Uneasy.I<0&&!UneasePool.IsEmpty())for(const int32 I:UneasePool)
 {
  if(UneaseDone.Contains(I)||I==11||I==12||I==14||I==2||I==19)continue;
  FString Why;
  if(FireUnease(I,false,Why)){LateNight=Night;UE_LOG(LogS47Happen,Display,TEXT("S47: happenings: nothing near between 23:00 and 00:30 on night %d, so unease %d"),Night,I+1);return;}
 }
 if(H>=24.8)UE_LOG(LogS47Happen,Display,TEXT("S47: happenings: nothing between 23:00 and 01:00 on night %d, and nothing fits here"),Night);
}
// M1-FLOOR-20261112 (TODO «Milepæler for Freeform», M1). The 12 November natural tour of 24 nights: nights 7 and 12 started nothing,
// nights 4 and 11 nothing the player noticed. By two (until 13 Nov: three), a night that has had nothing noticed is given one small thing where the player
// is, by the event's own conditions; the rhythm gives way only on its cooldowns, budgets and draws (FS47Rhythm::Loosens).
bool FS47Happenings::FloorOpen(double Hour,int32 Night,bool bNoticedTonight,int32 FloorDone,bool bAuthored)
{
 return !bAuthored&&Night>=S47WeekCurve::FloorFirstNight()&&FloorDone!=Night&&!bNoticedTonight&&Hour>=FloorFrom&&Hour<FloorUntil; // (WEEK-CURVE-20261122: the first night too)
}
namespace S47HapFloor
{
 // Where (all of these bits of SituationNow) and whether it is heard or felt at the player as it starts (Noticed at once in
 // StartEvent: the truck's electrics, the dogs, the rabbits past, the lamps, the phone, the radio and the CB). Never a danger, the
 // camera moments' scares (eyes at the window, the figure in the beam), humour or the crossing ahead, nor what stands kilometres off.
 struct FFit{const TCHAR* Id;uint32 Where;bool bHeard;bool bReach=false;}; // bReach: only with s47.m1.Reach (M1-REACH-20261121)
 const FFit Fits[]={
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
 const FFit DangerFits[]={
  {TEXT("car_light"),S47Hap::NeedDrive,true},{TEXT("hitchhiker"),S47Hap::NeedDrive,false},
  {TEXT("cb_echo"),S47Hap::NeedDrive,true},{TEXT("figure_near"),S47Hap::NeedFoot,false},
 };
}
// M1-LULL-20261122 (critic d165, night 2, the player at the SARO desk: nothing noticed 02:44-05:48, and 00:00-02:00 but one instrument fault).
// The floor (StepFloor) only opens once a night and only while nothing at all has been noticed; this is its sibling for the stretches in
// between: 75 game minutes with nothing noticed (since the last notice, or since the night's own hours were first seen), between 19:00
// and 05:30, nothing on the ground, and ONE small thing that fits where the player is, at most two a night. Same skips as RedrawForPlace:
// the night's tier and the rhythm's own say (MayStart, asked last), a calm night only the small, not twice in a day, never a danger.
bool FS47Happenings::LullDue(double Hour,double LastNoticedHour,int32 Done,double Minutes,int32 Most)
{
 return Hour>=19.&&Hour<FloorUntil&&Done<Most&&LastNoticedHour>=0&&Hour>=LastNoticedHour&&(Hour-LastNoticedHour)*60.>=Minutes;
}
void FS47Happenings::LullNoticed()
{
 if(!M||!M->Freeform)return;
 const double Clock=M->Freeform->Clock();
 LullLastNight=FS47FreeformSession::NightOf(Clock);LullLastH=HourOfNight(Clock);
}
void FS47Happenings::StepLull()
{
 if(!S47M1::Lull()||!M||!M->Freeform||!M->Web)return;
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const double H=HourOfNight(Clock);
 // TAPE-LULL-20261124 (s47.loop.TapeLull): the tape's twelve minutes count from the running take's own start (FS47Tape::RecordingSince),
 // not from when this step first saw it, so a stop and a new start while this step was held back count from the new take.
 const bool bTapeRuns=TapeLullOn()&&F->Tape.IsValid()&&F->Tape->Recording()&&F->Tape->RecordingSince()>=0;
 TapeFromH=bTapeRuns?FMath::Min(HourOfNight(F->Tape->RecordingSince()),H):-1.;
 if(Clock<LullTryClock)return;
 if(H<19.||H>=FloorUntil||Night<2)return;
 // The night's first look (also after a Continue): the quiet is counted from the last notice tonight, else from here, never from before.
 if(LullNight!=Night){LullNight=Night;LullCount=0;LullBaseH=H;LullHoldH=-1;}
 if(TapeLullNight!=Night){TapeLullNight=Night;TapeLullDone=0;}
 double Last=LullBaseH;
 if(LullLastNight==Night&&LullLastH>Last)Last=LullLastH;
 if(LullHoldH>Last)Last=LullHoldH; // a fill's own 75 minutes, whether it was noticed or only to be seen
 const int32 Most=S47WeekCurve::LullMaxFor(Night,LullMax);
 const bool bLullDue=LullDue(H,Last,LullCount,S47WeekCurve::LullMinutesFor(Night,LullMinutes),Most); // (LOOP-CURVE-20261123: sooner and more often in weeks 3-4)
 // TAPE-LULL-20261124: or the tape's own, sooner, while it runs (only what is heard at the player below, so it is on the tape).
 const bool bTape=!bLullDue&&bTapeRuns&&TapeLullDue(Night,H,Last,TapeFromH,LullCount,Most,TapeLullDone,FS47NightRhythm::Roll(F->Seed(),Night,SaltTapeLull));
 if(!bLullDue&&!bTape)return;
 LullTryClock=Clock+90;
 const FBigPlan BigTonight=BigPlan();
 if(FloorBigHolds(BigOwns(Night),BigLive(),H,BigTonight.Night==Night?BigTonight.Hour:0.))return; // the big night's own night is authored
 if(!Now.Id.IsEmpty()||Uneasy.I>=0||!FloorWarned.IsEmpty()||!Says.IsEmpty()||!HeldTips.IsEmpty())return; // one at a time
 if(M->Rhythm&&!M->Rhythm->ReadNow().Busy.IsNone())return;
 const uint32 Sit=SituationNow();
 const bool bAway=F->AwayOutdoorsNow();
 const int32 Mins=int32((H-Last)*60.+.5);
 const FString Place=M->Web->Area();
 const auto Done=[&](const FString& Id)
 {
  ++LullCount;LullHoldH=H;if(bTape)++TapeLullDone;
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s fill %s after %d min with nothing noticed, %s"),bTape?TEXT("tape"):TEXT("lull"),*Id,Mins,*Place);
 };
 // M1 proof 22 Nov (s47.m1.LullHeard): what is heard at the player here (the floor's own table, S47HapFloor::Fits), then unease, then
 // what is only to be seen; before, tonight's order took cattle 228 m out in the street, and nobody heard or saw it.
 const bool bHeardFirst=S47M1::LullHeard();
 const auto HeardHere=[Sit](const FString& Id)
 {
  for(const S47HapFloor::FFit& Fit:S47HapFloor::Fits)if(Id==Fit.Id&&(Sit&Fit.Where)==Fit.Where&&Fit.bHeard&&(!Fit.bReach||S47M1::Reach()))return true;
  return false;
 };
 // A small event that fits here (SwapOrder's tonight order), by the rules of RedrawForPlace. (Small covers a calm night's rule.)
 // LOOP-CURVE-20261123 (s47.loop.WeekRise, pass 3): from week 3 a stronger thing at the player first: not a small one, never a danger, one
 // that is at the player by its own need (NeedNear: the phone in an empty building, room 6, the mine's knock, the flare) or by sight
 // from where one stands (the eyes at a SARO window, the lights over the dishes, the figure in the beam, the one on the horizon).
 const auto Strong=[](const FString& Id,uint32 Need)
 {
  return !(Need&S47Hap::NeedSmall)&&((Need&S47Hap::NeedNear)||Id==TEXT("eyes_window")||Id==TEXT("dish_lights")||Id==TEXT("beam_figure")||Id==TEXT("horizon_figure"));
 };
 const auto TrySmall=[&](int32 Pass)->bool // 0: all (as before), 1: heard here, 2: the rest, 3: a stronger one (LOOP-CURVE-20261123)
 {
  for(const FString& Id:SwapOrder(Night))
  {
   const uint32 Need=NeedMask(Id);
   const bool bKind=Pass==3?Strong(Id,Need):((Need&S47Hap::NeedSmall)&&(Need&S47Hap::NeedNear));
   if(!(Need&Sit)||!bKind||IsDanger(Id)||Plan.Contains(Id)||Leads.Contains(Id)||LastDays.FindRef(Id)==F->Day())continue;
   if((Pass==1||Pass==2)&&HeardHere(Id)!=(Pass==1))continue;
   if(!bAway&&M->Rhythm)if(const FS47RhythmEvent* Ev=M->Rhythm->Data().Find(FName(*Id)))if(!S47NightTiers::Allows(Ev->Tier,FMath::Fmod(H,24.),Night,Ev->bEarly))continue;
   if(!MayStart(Id))continue; // asked last
   FString Why;
   if(StartEvent(Id,FString(),false,Why)){Done(Id);return true;}
  }
  return false;
 };
 if(!bTape&&S47WeekCurve::LullStrongFirst(Night,F->QuietNight(Night))&&TrySmall(3))return; // LOOP-CURVE-20261123 (not the tape's: it is heard only)
 if(TrySmall(bTape||bHeardFirst?1:0))return; // TAPE-LULL-20261124: the tape's fill takes only what is heard here
 // Or a piece of unease at the player (the printer line, the phone, a knock or tap on the wall, the radio): small, heard where one sits.
 for(const int32 I:UneasePool)
 {
  if(UneaseDone.Contains(I)||I==2||I==19||!(FloorUneaseWhere(I)&Sit))continue;
  if(bTape&&!UneaseHeard(I))continue; // TAPE-LULL-20261124 review: the tape's fill only by ear, so it is on the cassette
  FString Why;
  if(FireUnease(I,false,Why)){Noticed(UneaseId(I),-1,TEXT("unease"),S47M1::UneaseNoticed()?UneaseSerial:++Serial);Done(UneaseId(I));return;}
 }
 if(bHeardFirst&&!bTape)TrySmall(2); // (the tape's: nothing only to be seen)
}
// TAPE-LULL-20261124 (S47Happenings.h): the tape's fill.
static TAutoConsoleVariable<int32> CVarS47TapeLull(TEXT("s47.loop.TapeLull"),1,
 TEXT("T16-17 (15) TAPE-LULL-20261124: while the field recorder runs, the lull fill may come after 12 game minutes of tape with nothing noticed, once a night on a draw (0.5 week 1, 0.7 week 2, 0.85 from week 3), one over the night's lull count, only what is heard at the player. 0 = as before."),ECVF_Default);
bool FS47Happenings::UneaseHeard(int32 I)
{
 switch(I){case 0:case 1:case 3:case 4:case 5:case 6:case 7:case 8:case 9:return true;default:return false;}
}
bool FS47Happenings::TapeLullOn(){return CVarS47TapeLull.GetValueOnAnyThread()!=0;}
bool FS47Happenings::TapeLullDue(int32 Night,double Hour,double LastNoticedHour,double RecFromH,int32 Done,int32 Most,int32 TapeDone,float Roll)
{
 if(Night<2||RecFromH<0||TapeDone>=TapeLullMost||Roll>=TapeLullChance(Night)||Hour<RecFromH)return false;
 // the same window and the same "nothing noticed" as the lull, counted from the later of the last notice and the recording's start
 return LullDue(Hour,FMath::Max(LastNoticedHour,RecFromH),Done,TapeLullMinutes,Most+TapeLullMost);
}
bool FS47Happenings::FloorHeard(const FString& Id)
{
 for(const S47HapFloor::FFit& Fit:S47HapFloor::Fits)if(Id==Fit.Id)return Fit.bHeard;
 for(const S47HapFloor::FFit& Fit:S47HapFloor::DangerFits)if(Id==Fit.Id)return Fit.bHeard;
 return false;
}
TArray<FString> FS47Happenings::FloorOrder(uint32 Sit,bool bQuiet,int32 Seed,int32 Night,bool bDangerFirst,bool bEcho)
{
 TArray<FString> Dangers,ByEar,ByEye;
 if(bDangerFirst&&!bQuiet)for(const S47HapFloor::FFit& Fit:S47HapFloor::DangerFits)
 {
  if((Sit&Fit.Where)!=Fit.Where||(!bEcho&&FString(Fit.Id)==TEXT("cb_echo")))continue;
  Dangers.AddUnique(Fit.Id);
 }
 for(const S47HapFloor::FFit& Fit:S47HapFloor::Fits)
 {
  const FString Id=Fit.Id;
  if((Sit&Fit.Where)!=Fit.Where||IsDanger(Id)||(Fit.bReach&&!S47M1::Reach()))continue;
  // A calm night has no lights, no bodies and no calls that lead anywhere: only the small ones (as StepSwap and StepLate).
  if(bQuiet&&!(NeedMask(Id)&S47Hap::NeedSmall))continue;
  if(Fit.bHeard)ByEar.AddUnique(Id);else ByEye.AddUnique(Id);
 }
 const auto ByNight=[Seed,Night](const FString& A,const FString& B){return FS47NightRhythm::Roll(Seed,Night,S47Hap::SaltOf(A)^0x464c4f52u)<FS47NightRhythm::Roll(Seed,Night,S47Hap::SaltOf(B)^0x464c4f52u);};
 Dangers.Sort(ByNight);ByEar.Sort(ByNight);ByEye.Sort(ByNight);
 Dangers.Append(ByEar);Dangers.Append(ByEye);
 return Dangers;
}
// WARNING-KEPT-20261124 (S47Happenings.h)
static TAutoConsoleVariable<int32> CVarS47WarningKept(TEXT("s47.loop.WarningKept"),1,
 TEXT("WARNING-KEPT-20261124: 1 on a night Dale's read says stay in after an hour, from night 8, the player out in the county after it with no danger met yet gets one danger-first try of the floor (the rhythm, the danger limit, rest, tiers and FS47Taken::Gate still asked; nothing if none fits); 0 = as before."),ECVF_Default);
bool FS47Happenings::WarningKeptOn(){return CVarS47WarningKept.GetValueOnAnyThread()!=0;}
bool FS47Happenings::WarningKeptDue(bool bStayIn,int32 Night,double Hour,double StayInClockHour,bool bAway,bool bDangerMet,int32 KeptNight)
{
 if(!bStayIn||Night<WarningKeptFrom||KeptNight==Night||!bAway||bDangerMet||!FMath::IsFinite(StayInClockHour))return false;
 const double From=24.+FMath::Clamp(StayInClockHour,0.,6.);
 return Hour>=From&&Hour<FloorUntil;
}
bool FS47Happenings::FloorLeansDanger(float WeekDanger,bool bQuiet,int32 Seed,int32 Night)
{
 return !bQuiet&&WeekDanger>0.f&&FS47NightRhythm::Roll(Seed,Night,0x464c4447u)<WeekDanger;
}
const TCHAR* FS47Happenings::FloorKind(const FString& Id){return IsDanger(Id)?TEXT("dangerous"):TEXT("calm");}
bool FS47Happenings::FloorLeansTonight(const FS47RhythmData& Rules,bool bQuiet,int32 Seed,int32 Night)
{
 return FloorLeansDanger(Rules.Week(Night).Danger,bQuiet,Seed,Night);
}
double FS47Happenings::FloorWakeAt(double SleptFrom,double Target,double Midnight,int32 Night,bool bWants,int32 Seed,double FromHour)
{
 if(!bWants||Night<2||!FMath::IsFinite(FromHour))return -1;
 const double Off=20.*60.*FS47NightRhythm::Roll(Seed,Night,0x464c5741u);
 double At=Midnight+(FMath::Max(FromHour,FloorFrom)-24.)*3600.+Off;
 if(At<=SleptFrom)At=SleptFrom+600.+Off;
 const double Latest=Midnight+(FloorUntil-24.)*3600.-15.*60.;
 return At>Latest||At>=Target?-1.:At;
}
double FS47Happenings::FloorWakeRule(bool bRulesLive,bool bTutorial,bool bNoticed,int32 Night,int32 FloorDone,bool bBigOwns,bool bBigLive,double BigHour,bool bQuiet)
{
 // CALM-SLEEP-20261117: a calm night is left in peace; nobody is woken for its floor.
 if(!bRulesLive||bTutorial||bQuiet||bBigLive||Night<2||!FloorOpen(FloorFrom,Night,bNoticed,FloorDone,false))return -1; // (WEEK-CURVE-20261122: the first night's floor wakes nobody)
 // FLOOR-BIG-20261117 (review): the big night's own night opens to the floor at its cut, as StepFloor has it; asleep, from then.
 return bBigOwns?FMath::Max(FloorFrom,FloorBigCut(BigHour)):FloorFrom;
}
double FS47Happenings::FloorWakeFrom(int32 Night) const
{
 if(!M||!M->Freeform)return -1;
 const FBigPlan Big=BigPlan();
 const bool bNoticed=NoticedNight==Night||(Tally.Night==Night&&Tally.NNoticed>0);
 return FloorWakeRule(M->Freeform->RulesLive(),M->Freeform->InTutorial(),bNoticed,Night,FloorNight,BigOwns(Night),BigLive(),Big.Night==Night?Big.Hour:0.,M->Freeform->QuietNight(Night));
}
double FS47Happenings::FloorBigCut(double BigHour){return BigHour>0?FMath::Min(BigHour+1.,28.5):27.5;}
bool FS47Happenings::FloorBigHolds(bool bBigOwns,bool bBigLive,double Hour,double BigHour){return bBigLive||(bBigOwns&&Hour<FloorBigCut(BigHour));}
bool FS47Happenings::FloorUneaseFits(int32 I){return FloorUneaseWhere(I)!=0;}
uint32 FS47Happenings::FloorUneaseWhere(int32 I)
{
 // The truck's alarm, knocks, steps, the dog cut off, the tap, the radio's song, the phone's breathing, the laugh far out, the hum
 // stopping, the shadow under the door, Caliche's lamps, the birds: each at the player, by ear or in plain sight. Where each can be
 // had, as FireUnease asks it (out on foot, under a roof, in the seat, in SARO, in Caliche's street).
 using S47Hap::NeedDrive;using S47Hap::NeedFoot;using S47Hap::NeedIndoors;using S47Hap::NeedSaro;using S47Hap::NeedTown;
 switch(I)
 {
 case 0:case 3:case 4:case 8:case 24:return NeedFoot;
 case 1:case 5:case 9:case 13:return NeedIndoors;
 case 6:return NeedDrive;
 case 7:return NeedIndoors|NeedSaro;
 case 22:return NeedTown;
 default:return 0;
 }
}
void FS47Happenings::FloorStarted(int32 Night)
{
 FloorNight=Night;
 if(M)M->RequestAutosave();
}
void FS47Happenings::StepFloor()
{
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const double H=HourOfNight(Clock);
 // A Story night, the big night's own night and the first night are authored: left as they are.
 // FLOOR-BIG-20261117: the big night's own night only until it has had its chance (FloorBigCut); not come by then, the floor may open.
 const FBigPlan BigTonight=BigPlan();
 const bool bAuthored=FloorBigHolds(BigOwns(Night),BigLive(),H,BigTonight.Night==Night?BigTonight.Hour:0.);
 const bool bNoticed=NoticedNight==Night||(Tally.Night==Night&&Tally.NNoticed>0);
 // WEEK-CURVE-20261122 (S47WeekCurve.h): in the first week one thing noticed is not yet enough: a second, calm offer, 45 minutes after
 // the last notice or piece of unease (a calm night keeps its one; sleep is still broken only for a night with nothing, FloorWakeRule)
 const bool bSecond=bNoticed&&S47WeekCurve::FloorSecond(Night,F->QuietNight(Night),Tally.Night==Night?Tally.NNoticed+Tally.NOther:1,
  FMath::Min(LullLastNight==Night?H-LullLastH:99.,(Clock-UneaseClock)/3600.));
 if(Clock<FloorTryClock)return;
 // WARNING-KEPT-20261124: the floor shut (something noticed, or its offer had), and the read said stay in: the dangers only, if one fits
 bool bKept=false;
 const bool bFloor=FloorOpen(H,Night,bNoticed&&!bSecond,FloorNight,bAuthored);
 if(!bFloor&&!bAuthored&&WarningKeptOn()&&FS47FreeformSession::DirectionOn()&&F->RulesLive()&&!F->InTutorial())
 {
  // review: the cheap conditions first (the floor is shut most of the night and this runs every frame): the night, the hour, none
  // kept or met tonight; the night read and the place only then
  if(Night>=WarningKeptFrom&&KeptNight!=Night&&H>=24.&&H<FloorUntil)
  {
   const bool bMet=(Tally.Night==Night&&Tally.NMet>0)||(F->Director&&F->Director->DangerTonight()>0);
   if(!bMet&&F->AwayOutdoorsNow())
   {
    double StayH=2;
    const bool bStayIn=F->NightReadTonight(nullptr,&StayH)==FS47FreeformSession::ENightRead::StayIn;
    bKept=WarningKeptDue(bStayIn,Night,H,StayH,true,false,KeptNight);
   }
  }
 }
 if(!bFloor&&!bKept)return;
 // Asked again every minute and a half of the clock: what holds the ground now, or a rest, may let go.
 FloorTryClock=Clock+90;
 // Critic 12 Nov: the one the animals went ahead of is no longer waiting (a load, a reset): the floor may offer again.
 if(!FloorWarned.IsEmpty()&&!(AnimalWarn&&AnimalWarn->Waiting()))FloorWarned.Empty();
 if(!Now.Id.IsEmpty()||Uneasy.I>=0||!FloorWarned.IsEmpty())return;
 // Critic 12 Nov: nor on top of what holds the ground elsewhere: a visit at the farm or the field, a director script, a capture, the
 // week's case, a door visit, the highway's lights (FS47Rhythm::ReadNow says who).
 if(M->Rhythm)
 {
  const FName Holder=M->Rhythm->ReadNow().Busy;
  if(!Holder.IsNone())return;
 }
 const uint32 Sit=SituationNow();
 // FLOOR-DANGER-20261117: some nights, by the week's danger, the floor first asks the dangers that fit here; refused, the calm order.
 const bool bQuiet=F->QuietNight(Night);
 const bool bDangerFirst=bKept||(!bSecond&&M->Rhythm&&FloorLeansTonight(M->Rhythm->Data(),bQuiet,F->Seed(),Night));
 const bool bEcho=bEchoArmed&&Night>EchoFrom&&Night<=EchoFrom+3;
 const TArray<FString> Order=FloorOrder(Sit,bQuiet,F->Seed(),Night,bDangerFirst,bEcho);
 TArray<FString> Tried;
 // Critic 12 Nov: the night has had its floor only once something has started. The one the animals go ahead of is marked when it
 // comes (Step, FloorStarted); refused then, or lost to a Continue during the lead, the floor offers again.
 const auto Offer=[&](const FString& What,const TCHAR* How,bool bStarted,const TCHAR* Kind)
 {
  if(bStarted)FloorStarted(Night);
  if(bKept){if(bStarted)KeptNight=Night;UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: the read said stay in, the player is out at %s: the warning is kept, %s (%s, day %d in %s), %s"),Night,*S47Hap::ClockText(Clock),*What,How,F->Day(),*M->Web->Area(),Kind);return;}
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: quiet so far, the floor offers %s (%s, day %d %s in %s), %s%s"),Night,*What,How,F->Day(),*S47Hap::ClockText(Clock),*M->Web->Area(),Kind,
   bDangerFirst?TEXT(", tonight leans dangerous"):TEXT(""));
 };
 const auto TryEvent=[&](const FString& Id)
 {
  if(LastDays.FindRef(Id)==F->Day()){Tried.Add(Id+TEXT(": today already"));return false;}
  // M7-SPREAD-20261113: one held back to a later week is simply not offered yet (the rhythm would say too_early_day).
  if(M->Rhythm)if(const FS47RhythmEvent* Ev=M->Rhythm->Data().Find(FName(*Id)))if(F->Day()<Ev->FromDay){Tried.Add(FString::Printf(TEXT("%s: from day %d"),*Id,Ev->FromDay));return false;}
  FString Why;
  bFloorTry=true;const bool bWent=StartEvent(Id,FString(),false,Why);bFloorTry=false;
  if(bWent){Offer(Id,FloorHeard(Id)?TEXT("heard at the player"):TEXT("to be seen"),true,FloorKind(Id));LeaveFloorTrace(Id);return true;}
  // The animals go first (S47AnimalWarn): that is the thing noticed, and the event follows, let through as loosened (Step).
  if(Why==TEXT("the animals first")){FloorWarned=Id;Offer(Id,TEXT("the animals first"),false,FloorKind(Id));return true;}
  Tried.Add(Id+TEXT(": ")+Why);return false;
 };
 int32 K=0;
 for(;K<Order.Num()&&IsDanger(Order[K]);++K)if(TryEvent(Order[K]))return;
 // WARNING-KEPT-20261124: the kept warning is a danger or nothing; said once a night, with why each could not
 if(bKept)
 {
  if(KeptNoneNight!=Night){KeptNoneNight=Night;UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: the read said stay in, the player is out at %s, and no danger fits here yet: %s"),Night,*S47Hap::ClockText(Clock),Tried.IsEmpty()?TEXT("none for this place"):*FString::Join(Tried,TEXT("; ")));}
  return;
 }
 for(;K<Order.Num()&&FloorHeard(Order[K]);++K)if(TryEvent(Order[K]))return;
 // Then a piece of unease at the player, in tonight's order. Unease is not counted by the tally of its own (it has no serial):
 // the floor's is, so that the night's summary says what the player met.
 // UNEASE-WARN-20261117: the floor always wins: a forewarning's hold never keeps its unease from an open floor on an unnoticed night
 // (FloorUneaseHeld; the floor is only here when that is so, the hold is for nights where something has been noticed).
 const bool bWarnHolds=FloorUneaseHeld(UneaseWarnHeld(UneaseWarnNow(Clock)),true,bNoticed);
 if(bWarnHolds)Tried.Add(FString::Printf(TEXT("unease held for the forewarning of %s"),*UneaseWarn.Event));
 if(!bWarnHolds)for(const int32 I:UneasePool)
 {
  if(UneaseDone.Contains(I)||!FloorUneaseFits(I))continue;
  FString Why;
  bFloorTry=true;const bool bWent=FireUnease(I,false,Why);bFloorTry=false;
  if(bWent){Noticed(UneaseId(I),-1,TEXT("unease"),S47M1::UneaseNoticed()?UneaseSerial:++Serial);Offer(FString::Printf(TEXT("unease %d %s"),I+1,UneaseId(I)),TEXT("at the player"),true,TEXT("unsettling"));LeaveFloorTrace(UneaseId(I));return;}
  Tried.Add(FString::Printf(TEXT("unease %d: %s"),I+1,*Why));
 }
 for(;K<Order.Num();++K)if(TryEvent(Order[K]))return;
 // Said once a night: what was asked and why each could not.
 if(FloorNoneNight!=Night)
 {
  FloorNoneNight=Night;
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: quiet so far, and nothing the floor has fits here yet (%s): %s"),Night,*S47Hap::ClockText(Clock),Tried.IsEmpty()?TEXT("nothing for this place"):*FString::Join(Tried,TEXT("; ")));
 }
}
// Where the player is, as the events ask for it: at the wheel, on foot outside, under a roof, at SARO, in Caliche, at the motel.
uint32 FS47Happenings::SituationNow() const
{
 using S47Hap::NeedDrive;using S47Hap::NeedFoot;using S47Hap::NeedIndoors;using S47Hap::NeedSaro;using S47Hap::NeedTown;using S47Hap::NeedMotel;using S47Hap::NeedSmall;
 uint32 Sit=0;
 if(Driving())Sit|=NeedDrive;else if(Outdoors())Sit|=NeedFoot;else Sit|=NeedIndoors;
 if(!Driving()&&M&&M->FieldRadio.IsValid()&&M->FieldRadio->HearsDaleNow())Sit|=S47Hap::NeedWalkie; // ANYWHERE-20261108
 const FString Area=M&&M->Web?M->Web->Area():FString();
 if(Area==TEXT("saro"))Sit|=NeedSaro;
 double X=0,Z=0;
 if(PlayerRoad(X,Z))
 {
  if((Area==TEXT("road")||Area==TEXT("diner"))&&Z>1800&&Z<2450&&FMath::Abs(X)<320&&!Driving())Sit|=NeedTown;
  if(M->Freeform&&M->Freeform->EventPlaces)if(const FS47EventPlace* Mo=M->Freeform->EventPlaces->Find(TEXT("motel")))if(FVector2D::Distance(FVector2D(Mo->X,Mo->Z),FVector2D(X,Z))<160&&!Driving())Sit|=NeedMotel;
 }
 return Sit;
}
// What each of them needs of where the player is (SituationNow), any one of these bits. Small: it may come on a calm night.
uint32 FS47Happenings::NeedMask(const FString& Id)
{
 using S47Hap::NeedDrive;using S47Hap::NeedFoot;using S47Hap::NeedIndoors;using S47Hap::NeedSaro;using S47Hap::NeedTown;using S47Hap::NeedMotel;using S47Hap::NeedSmall;
 using S47Hap::NeedNear;
 if(Id==TEXT("car_dies")||Id==TEXT("hitchhiker")||Id==TEXT("car_light")||Id==TEXT("am_caller"))return NeedDrive|(Id==TEXT("car_dies")?NeedSmall|NeedNear:0u);
 if(Id==TEXT("cattle_ring")||Id==TEXT("animals_flee")||Id==TEXT("dust_devil"))return NeedFoot|NeedSmall|NeedNear;
 if(Id==TEXT("dogs_hush"))return NeedFoot|NeedTown|NeedSmall|NeedNear;
 if(Id==TEXT("horizon_figure")||Id==TEXT("figure_near"))return NeedFoot;
 // N1110 (N1110-3): the eyes at a SARO window, the figure in the beam on foot, the lights over the dishes from SARO's room or its yard.
 if(Id==TEXT("eyes_window"))return NeedIndoors|NeedSaro;
 if(Id==TEXT("beam_figure"))return NeedFoot;
 if(Id==TEXT("dish_lights"))return NeedFoot|NeedIndoors|NeedSaro;
 // ANYWHERE-20261108: under a roof away from SARO a landing can still come when Dale can call it in (CallInLanding).
 if(Id==TEXT("landing"))return NeedFoot|NeedDrive|NeedSaro|S47Hap::NeedWalkie;
 // CB-TRUCK-20261109: the stuck driver and the voice come over the CB, and the CB is in the truck only. The missing man's word can
 // also come from Dale over the walkie at SARO.
 if(Id==TEXT("missing_person"))return NeedDrive|NeedSaro;
 // ANYWHERE-20261108: the stuck driver also reaches one on foot through Dale on the walkie; the voice is the CB's own.
 if(Id==TEXT("cb_stranded"))return NeedDrive|S47Hap::NeedWalkie;
 if(Id==TEXT("cb_echo"))return NeedDrive;
 if(Id==TEXT("stranded_rv")||Id==TEXT("carcass")||Id==TEXT("cinema_film"))return NeedFoot|NeedDrive|NeedIndoors|NeedSaro|NeedTown;
 if(Id==TEXT("house_lit"))return NeedFoot|NeedDrive|NeedTown;
 // M1-REACH-20261121: the blackout also from SARO (the town's glow going out), room 6's window also from the road or on foot near the motel.
 if(Id==TEXT("phone_empty")||Id==TEXT("town_blackout"))return NeedTown|NeedNear|(Id==TEXT("town_blackout")?NeedSmall:0u)|(Id==TEXT("town_blackout")&&S47M1::Reach()?NeedSaro:0u);
 if(Id==TEXT("room6_tv"))return NeedMotel|NeedNear|(S47M1::Reach()?NeedDrive|NeedFoot:0u);
 if(Id==TEXT("array_burst"))return NeedSaro;
 if(Id==TEXT("humor"))return NeedTown|NeedMotel|NeedDrive;
 if(Id==TEXT("road_glimpse"))return NeedDrive;
 // NIGHT31-PLACES-20261114: heard at the player near its place (small: a calm night may have them), seen from off, or left out there.
 if(Id==TEXT("windmill_knock"))return NeedFoot|NeedSmall|NeedNear;
 if(Id==TEXT("mine_knock"))return NeedFoot|NeedNear;
 if(Id==TEXT("school_swing")||Id==TEXT("bay_door"))return NeedTown|NeedSmall|NeedNear;
 if(Id==TEXT("cemetery_lamp"))return NeedTown;
 if(Id==TEXT("shack_lamp"))return NeedFoot|NeedDrive;
 if(Id==TEXT("road_flare"))return NeedDrive|NeedNear;
 if(Id==TEXT("cairn_stones")||Id==TEXT("trough_birds"))return NeedFoot|NeedDrive|NeedIndoors|NeedSaro|NeedTown;
 // ARCADE-WAKES-20261122: the cabinet outside the diner, seen or heard in Caliche's street (S47ArcadeWakes.cpp); a light, never a calm night's.
 if(Id==S47ArcadeWakes::Id)return NeedTown|NeedNear;
 // What follows from something else (the clock, the hood, the tracks) is never drawn in another's place.
 return 0;
}
// Tonight's order for whatever stands in for a draw that cannot happen where the player is: from the seed, the same in any Continue.
TArray<FString> FS47Happenings::SwapOrder(int32 Night) const
{
 TArray<FString> Out;
 // Humour and the crossing far ahead are rare by the week, from the seed: never drawn in another's place. ARCADE-WAKES-20261122: nor the
 // diner's cabinet (the seed's one night a week), so neither the late reserve, the lull nor a redraw puts it on another night.
 for(const FString& Id:Ids())if(NeedMask(Id)!=0&&!IsDanger(Id)&&Id!=TEXT("humor")&&Id!=TEXT("road_glimpse")&&Id!=S47ArcadeWakes::Id)Out.Add(Id);
 const int32 Seed=M&&M->Freeform?M->Freeform->Seed():47;
 Out.Sort([Seed,Night](const FString& A,const FString& B){return FS47NightRhythm::Roll(Seed,Night,S47Hap::SaltOf(A)^0x53574150u)<FS47NightRhythm::Roll(Seed,Night,S47Hap::SaltOf(B)^0x53574150u);});
 return Out;
}
// A draw that cannot happen where the player is waits for its own turn; one that has waited an hour past its time, with the player
// still somewhere it cannot happen, gives its place to one that can. Same number of things in the night either way.
void FS47Happenings::StepSwap()
{
 auto* F=M->Freeform.Get();
 if(Paced<SwapTry)return;
 SwapTry=Paced+5;
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 const double H=HourOfNight(F->Clock());
 // Only in the night's own hours: in the morning, when the night is drawn, nothing is stale yet (S47Hap::StaleAt).
 if(H<19||H>=29.5)return;
 StepLeadsWhere(H); // LOOP-R13A (3)
 const uint32 Sit=SituationNow();
 if(StepLeadIndoors(H,Sit,Night,F->Day()))return;
 FString Stale;double StaleFrom=H;
 // DARK-OUT-20261117, round 12d: a glimpse drawn for the county's dark (before SARO's own glimpse hour, director.json draw.at) is not
 // handed on at SARO or under a roof: there it does not come at all, so that SARO's evening is what it was.
 const bool bAway=F->AwayOutdoorsNow();
 for(const auto& KV:Plan)
 {
  const uint32 Need=NeedMask(KV.Key);
  if(Need==0||IsDanger(KV.Key)||LastDays.FindRef(KV.Key)==F->Day()||!S47Hap::StaleAt(H,KV.Value)||(Need&Sit))continue;
  if(Night==1&&KV.Key==TEXT("array_burst"))continue; // D45-20261110: the first night's burst waits at SARO (Due), never given away
  if(const TCHAR* Lead=SpineLeadOf(Night);Lead&&KV.Key==Lead)continue;
  if(!bAway&&M->Rhythm)if(const FS47RhythmEvent* Ev=M->Rhythm->Data().Find(FName(*KV.Key)))if(!S47NightTiers::Allows(Ev->Tier,FMath::Fmod(KV.Value,24.),Night,Ev->bEarly))continue;
  Stale=KV.Key;StaleFrom=KV.Value;break;
 }
 if(Stale.IsEmpty())return;
 const bool bQuiet=F->QuietNight(Night);
 if(S47Tension::SubstituteOn()&&M->Rhythm)
 {
  // SUBSTITUTE-20261127 (PLAY-1127-A): only a stand-in the rhythm would let start now, or after a moment's wait; with none the draw
  // keeps its place and waits for the player (its own window), and that is said once.
  const FS47RhythmNow RNow=M->Rhythm->ReadNow();
  TMap<FString,FString> Said;
  // HORROR-MORE-20261130 (s47.horror.StandInPlace): and not one its own start would turn away here (PlaceGate), said with the rest.
  const bool bGate=StandInPlace();const FPlaceNow PNow=bGate?PlaceNow():FPlaceNow();
  const auto Skip=[&](const FString& Alt)
  {
   if(Plan.Contains(Alt)||LastDays.FindRef(Alt)==F->Day()||(bQuiet&&!(NeedMask(Alt)&S47Hap::NeedSmall))||ScenarioHolds())return true;
   if(!bGate)return false;
   const FString Gate=PlaceGate(Alt,PNow);
   if(Gate.IsEmpty())return false;
   Said.Add(Alt,Gate);
   return true;
  };
  const auto Why=[&](const FString& Alt)
  {
   const FS47Verdict V=M->Rhythm->May(FName(*Alt),RNow);
   const FString W=V.bMay?FString():V.Why.ToString();
   Said.Add(Alt,W);
   return W;
  };
  const FString Alt=PickStandIn(SwapOrder(Night),Sit,Skip,Why);
  if(Alt.IsEmpty())
  {
   if(!SwapSaid.Contains(Stale))
   {
    SwapSaid.Add(Stale);
    TArray<FString> Parts;for(const TPair<FString,FString>& P:Said)if(Parts.Num()<4)Parts.Add(FString::Printf(TEXT("%s %s"),*P.Key,*P.Value));
    UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: %s cannot happen where the player is, and nothing that may come now stands in (%s): it waits for its own place"),Night,*Stale,Parts.IsEmpty()?TEXT("nothing fits here"):*FString::Join(Parts,TEXT(", ")));
   }
   return;
  }
  Plan.Remove(Stale);Plan.Add(Alt,FMath::Max(H,StaleFrom));TryAt.Remove(Alt);
  LastNo.Remove(Alt);
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: %s cannot happen where the player is, so %s instead, from %s (the rhythm: %s)"),Night,*Stale,*Alt,*S47Hap::ClockText(F->Clock()),Said.FindRef(Alt).IsEmpty()?TEXT("may start"):*Said.FindRef(Alt));
  return;
 }
 const bool bGateOld=StandInPlace();const FPlaceNow PNowOld=bGateOld?PlaceNow():FPlaceNow(); // HORROR-MORE-20261130
 for(const FString& Alt:SwapOrder(Night))
 {
  if(Plan.Contains(Alt)||LastDays.FindRef(Alt)==F->Day()||!(NeedMask(Alt)&Sit))continue;
  if(bQuiet&&!(NeedMask(Alt)&S47Hap::NeedSmall))continue;
  if(bGateOld&&!PlaceGate(Alt,PNowOld).IsEmpty())continue;
  // From now, never from an hour gone by: it may start at once, and has its own hour and a half.
  Plan.Remove(Stale);Plan.Add(Alt,FMath::Max(H,StaleFrom));
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: %s cannot happen where the player is, so %s instead, from %s"),Night,*Stale,*Alt,*S47Hap::ClockText(F->Clock()));
  return;
 }
}

// M1-WHEREIAM-20261122 (critic d165, night 1: five refusals and nothing started while the player sat in the SARO yard and control room):
// the refusals that are about WHERE the player is. The rhythm's, the day's and the tier's are not in this list: they stand.
bool FS47Happenings::PlaceRefusal(const FString& Why)
{
 static const TCHAR* const Starts[]={TEXT("not driving"),TEXT("not in the truck"),TEXT("not in the SARO building"),TEXT("not in SARO"),TEXT("not outside"),TEXT("not indoors"),
  TEXT("not out on foot"),TEXT("not out on the land"),TEXT("not on the highway"),TEXT("not at speed"),TEXT("not at SARO"),TEXT("not looking out of a SARO window"),
  TEXT("no ground there"),TEXT("no open ground"),TEXT("no town here"),TEXT("no door near"),TEXT("no empty house in sight"),TEXT("no phone in an empty building near"),
  TEXT("no CB to hear it"),TEXT("nothing to hear it on"),TEXT("indoors"),TEXT("in the truck")};
 for(const TCHAR* S:Starts)if(Why.StartsWith(S))return true;
 return false;
}
// The refusals that say this place has nothing of the happening's own (a house, a phone, ground, a door), not that the moment is wrong.
bool FS47Happenings::SiteMissing(const FString& Why)
{
 static const TCHAR* const Starts[]={TEXT("no empty house in sight"),TEXT("no phone in an empty building near"),TEXT("no ground there"),TEXT("no open ground"),TEXT("no door near")};
 for(const TCHAR* S:Starts)if(Why.StartsWith(S))return true;
 return false;
}
FString FS47Happenings::PickRedraw(const TArray<FString>& Order,uint32 Sit,const TSet<FString>& Skip)
{
 for(const FString& Alt:Order)if(!Skip.Contains(Alt)&&(NeedMask(Alt)&Sit))return Alt;
 return FString();
}
bool FS47Happenings::RedrawForPlace(const FString& Id,const FString& Why)
{
 if(!S47M1::WhereIAm()||!PlaceRefusal(Why)||!M||!M->Freeform||!Plan.Contains(Id)||IsDanger(Id))return false;
 auto* F=M->Freeform.Get();
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 if(Night==1&&Id==TEXT("array_burst"))return false; // D45-20261110: the first night's burst waits at SARO, never given away
 if(const TCHAR* Lead=SpineLeadOf(Night);Lead&&Id==Lead)return false;
 // The danger's forewarning lead (dogs_hush, animals_flee, or a slip-promised event) keeps its own indoor path (StepLeadIndoors, LOOP-R10A): not stolen here.
 if(Leads.Contains(Id)||(LeadNow.IsSet()&&LeadNow.Night==Night&&LeadNow.Kind==Id))return false; // M1-WHEREIAM-20261122 review
 const double H=HourOfNight(F->Clock());
 if(H<19||H>=29.5)return false;
 if(RedrawNight!=Night){RedrawNight=Night;RedrawCount=0;SiteRefused.Reset();}
 if(RedrawCount>=3)return false; // bounded: three a night
 const uint32 Sit=SituationNow();
 // the player is where it fits: the refusal is something finer than the place, it stands; but not a site that is not there at all
 // (M1 proof 22 Nov: house_lit in Caliche's street, "no empty house in sight", planned and refused all night, nights 6-8)
 const bool bSite=S47M1::RedrawSite()&&SiteMissing(Why);
 if((NeedMask(Id)&Sit)&&!bSite)return false;
 // Review: house_lit -> phone_empty -> house_lit in the street spent the night's three redraws on sites that are not there.
 if(bSite)SiteRefused.Add(Id);
 const bool bQuiet=F->QuietNight(Night),bAway=F->AwayOutdoorsNow();
 const bool bGate=StandInPlace();const FPlaceNow PNow=bGate?PlaceNow():FPlaceNow(); // HORROR-MORE-20261130 (s47.horror.StandInPlace)
 TSet<FString> Skip;
 for(const FString& Alt:SwapOrder(Night))
 {
  if(!(NeedMask(Alt)&Sit))continue; // only what fits here is asked: MayStart logs and keeps the rhythm's last answer (lead review)
  bool bNo=Plan.Contains(Alt)||SiteRefused.Contains(Alt)||LastDays.FindRef(Alt)==F->Day()||(bQuiet&&!(NeedMask(Alt)&S47Hap::NeedSmall));
  if(!bNo&&bGate)bNo=!PlaceGate(Alt,PNow).IsEmpty();
  if(!bNo&&!bAway&&M->Rhythm)if(const FS47RhythmEvent* Ev=M->Rhythm->Data().Find(FName(*Alt)))bNo=!S47NightTiers::Allows(Ev->Tier,FMath::Fmod(H,24.),Night,Ev->bEarly);
  if(!bNo)bNo=!MayStart(Alt);
  if(bNo)Skip.Add(Alt);else break; // the first that fits and may start is PickRedraw's answer
 }
 const FString Alt=PickRedraw(SwapOrder(Night),Sit,Skip);
 if(Alt.IsEmpty())return false;
 Plan.Remove(Id);Plan.Add(Alt,H);++RedrawCount;TryAt.Remove(Alt);
 PlaceWaits.Remove(Id);PlaceWaits.Remove(Alt); // TRIGGERS-20261201: the offer went with its draw; the stand-in keeps its own window
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening redraw %s -> %s: %s"),*Id,*Alt,*Why);
 return true;
}

const TCHAR* FS47Happenings::LeadIndoorAlt(const FString& Id,double H,double At,uint32 Sit)
{
 using S47Hap::NeedIndoors;using S47Hap::NeedSaro;
 // Its own hour has come (and not gone by: an hour past it the old swap has it, StaleAt), and the player is under a roof, where
 // neither the dogs nor the animals are heard (NeedMask: out on foot).
 if(At<19||H<At||H>=At+1.||!(Sit&NeedIndoors)||(NeedMask(Id)&Sit))return nullptr;
 if(Id==TEXT("dogs_hush"))return TEXT("night_hush");
 if(Id==TEXT("animals_flee"))return (Sit&NeedSaro)?TEXT("fence_tap"):TEXT("roof_tick");
 return nullptr;
}
bool FS47Happenings::StepLeadIndoors(double H,uint32 Sit,int32 Night,int32 Day,FString* OutAlt,FString* OutLead)
{
 for(const TCHAR* Lead:{TEXT("dogs_hush"),TEXT("animals_flee")})
 {
  const double* At=Leads.Contains(Lead)?Plan.Find(Lead):nullptr;
  const TCHAR* Alt=At?LeadIndoorAlt(Lead,H,*At,Sit):nullptr;
  if(!Alt||LastDays.FindRef(Lead)==Day)continue;
  const double Planned=*At;
  Plan.Remove(Lead);Leads.Remove(Lead);
  // Spent for today, as StartEvent spends what starts: the plan is drawn again on a Continue, its lead with it.
  LastDays.Add(Lead,Day);
  if(OutAlt)*OutAlt=Alt;
  if(OutLead)*OutLead=Lead;
  auto* F=M?M->Freeform.Get():nullptr;
  if(!F)return true;
  const FVector Anchor=S47SmallHints::AnchorOf(M,Alt);
  S47SmallHints::Play(M,Alt,Anchor);
  // The night's signs answer it as they answer every forewarning (the crickets, the animals, the gear), each in its own way.
  const bool bHush=FCString::Strcmp(Alt,TEXT("night_hush"))==0;
  S47HapOmen::Forewarn(M,FString(TEXT("happen:lead_"))+Alt,Eye(),bHush?nullptr:&Anchor,bHush?130:60,.45,bHush?60:30);
  Noticed(Lead,-1,TEXT("sound"),++Serial);
  UE_LOG(LogS47Happen,Display,TEXT("S47: happenings night %d: the lead %s (%s) cannot be heard indoors, so %s at its own hour, %s"),Night,Lead,*S47Hap::ClockText(FMath::Fmod(Planned,24.)*3600.),Alt,*S47Hap::ClockText(F->Clock()));
  M->RequestAutosave();
  return true;
 }
 return false;
}

void FS47Happenings::StepEvent(double Dt)
{
 Now.Age+=Dt;
 if(Now.Id==TEXT("car_dies"))StepCar(Dt);
 else if(Now.Id==TEXT("landing"))StepLanding(Dt);
 else if(Now.Id==TEXT("hitchhiker"))StepHitcher(Dt);
 else if(Now.Id==TEXT("humor"))StepHumor(Dt);
 else if(Now.Id==TEXT("figure_near"))StepFigure(Dt);
 else if(Now.Id==TEXT("big_night"))StepBig(Dt);
 else if(Now.Id==TEXT("cb_stranded"))
 {
  if(Now.Age>=Now.Len)EndEvent(true);
 }
 else if(Now.Id==TEXT("cb_echo"))
 {
  // Heard, it is the night's danger. When the voice stops the set goes dead and for a while it is out there: in the truck the engine
  // and the lights die (CB-TRUCK-20261109: the CB is only in the truck). Out of the cab by then the night goes quiet, and at SARO
  // something knocks. Out on foot in that while, the light comes down.
  if(!Now.bMet&&Now.Age>1.2&&CanHearCb())MeetDanger();
  if(Now.Stage==0&&Now.Age>=Now.Yaw)
  {
   Now.Stage=1;Now.Watch=Now.Age+24;Now.Len=Now.Age+26;
   if(Driving()){FS47TroubleOpts O;O.bKey=true;M->World->Trouble.Start(ES47Trouble::Stall,O);M->World->Trouble.Dim=.05;bDimmed=true;}
   else if(US47Audio* A=M->Audio.Get())
   {
    if(A->Night)A->Night->Hush(40,.02,.2,3.);
    const FS47Obj EastDoor=M->Web->Area()==TEXT("saro")?M->Web->Obj(TEXT("room.objs.doorEast")):FS47Obj();
    if(EastDoor)for(int32 K=0;K<3;++K){FS47Sound O;O.At=EastDoor.WorldPosition()+FVector(0,1.3,0);O.Gain=.75f;O.Rate=1.1f;O.When=2.f+.42f*K;O.Lp=2200;A->Sfx(TEXT("thudSoft"),O);}
   }
  }
  if(Now.Stage==1&&bDimmed&&Now.Age>Now.Len-5){M->World->Trouble.Dim=1;bDimmed=false;}
  if(Now.Age>=Now.Len)EndEvent(true);
 }
 else if(!StepMore(Dt))EndEvent(false);
}

bool FS47Happenings::SiteTold(const FSite& S)
{
 const EReach K=ReachKindOf(S.Kind);
 if(K==EReach::No)return false;
 return (K==EReach::Rv||K==EReach::Carcass)?S.bHeard:S.bKnown;
}
void FS47Happenings::StepSites(double Dt)
{
 static_cast<void>(Dt);
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 // What has had its time goes, but never in front of the player.
 for(int32 I=Sites.Num()-1;I>=0;--I)
 {
  FSite& S=Sites[I];
  // EVENTS-WAIT-20261127 (S47EventsWait.h): told of and not found, it waits for the player past its time, until dawn; then it is missed.
  if(S.Until>0&&Clock>=S.Until&&S47EventsWait::On()&&S.MissedAt<0)
  {
   const S47EventsWait::ESite Fate=S47EventsWait::SiteFate(S.Until,Clock,SiteTold(S),S.bFound,S.bDone,false,true);
   if(Fate==S47EventsWait::ESite::Hold)
   {
    if(!HeldSiteSaid.Contains(S.Serial)){HeldSiteSaid.Add(S.Serial);UE_LOG(LogS47Happen,Display,TEXT("S47: events wait: %s at %s was told of and is not found: it waits for the player until dawn (%s)"),*S.Kind,*S.Title,*S47Hap::ClockText(Clock));}
    continue;
   }
   if(Fate==S47EventsWait::ESite::Missed)
   {
    S.MissedAt=Clock;S.bDone=true;S.Until=Clock+S47EventsWait::MissedKeepS;
    UE_LOG(LogS47Happen,Display,TEXT("S47: events wait: %s at %s was told of and nobody came by dawn: missed (%s), on the sheet until %s"),*S.Kind,*S.Title,*S47Hap::ClockText(Clock),*S47Hap::ClockText(S.Until));
    M->RequestAutosave();continue;
   }
  }
  if(S.Until>0&&Clock>=S.Until)
  {
   FVector At;double Away=1e9;
   if(WorldOf(S.X,S.Z,At))Away=FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
   if(Away>250||(S.Kind==TEXT("cattle")&&!Seen(At,400,50)))
   {
    UE_LOG(LogS47Happen,Display,TEXT("S47: happening site %s at %s gone"),*S.Kind,*S.Title);
    Past.Add({S.X,S.Z,S.Night});while(Past.Num()>MostPast)Past.RemoveAt(0); // LOOP-4-20261109: the needle remembers it
    Sites.RemoveAt(I);M->RequestAutosave();continue;
   }
  }
 }
 PlaceSites();
 // Noticed from where the player is: seen in fact (SeenLit), or heard (SiteSounds). Nothing is told; what is kept is what was seen.
 TArray<S47ReadableFar::FPoint> FarDoors; // READABLE-FAR-20261127 (PLAY-1126-03): the Plaza's flicker from far off
 for(FSite& S:Sites)
 {
  if(S.MissedAt>=0)continue; // EVENTS-WAIT-20261127: missed, it is over
  FVector At;if(!WorldOf(S.X,S.Z,At))continue;
  const double Away=AwayFrom(At);
  const double H=HourOfNight(Clock);
  if(S.Kind==TEXT("cinema")&&!S.bFound&&!S.bDone&&H>=19.5&&H<30&&S47ReadableFar::OnLeg(M)&&S47ReadableFar::FarWanted(S47ReadableFar::On(),false,Away,S47ReadableFar::FarFromM))
  {
   // a projector's light through glass doors: blue-white, never steady (two slow waves and a stutter)
   const double FarT=FPlatformTime::Seconds();
   const double Flick=.55+.25*FMath::Sin(FarT*7.3)+.2*FMath::Sin(FarT*2.1+1.3)*(FMath::Frac(FarT*.9)<.85?1.:.2);
   S47ReadableFar::FPoint FarP;FarP.At=At+FVector(0,2.5,0);FarP.Colour=FLinearColor(.72f,.82f,1.f);FarP.Glow=FMath::Clamp(Flick,.15,1.)*S47ReadableFar::HandIn(Away,S47ReadableFar::FarFromM);FarDoors.Add(FarP);
  }
  // The ring of cattle: made out only in light, the lamp's or the truck's or the day's. Heard before that (SiteSounds).
  if(S.Kind==TEXT("cattle")&&!S.bFound&&Away<170&&SeenLit(At+FVector(0,1,0),170,34,LitGround,TEXT("cattle")))
  {
   S.bFound=true;
   Noticed(TEXT("cattle_ring"),Away,TEXT("sight"),S.Serial);
   const FString Way=S47Hap::Compass(S.Az);
   const FSite* Ring=SiteOf(TEXT("landing"));
   const bool bRing=Ring&&Ring->Night>=S.Night-3&&Ring->bKnown&&Ring->Az>=0;
   // What was there, in numbers: the way their heads were turned, and (when one is on the map) the bearing of the last lights.
   F->RecordEvidence(FString::Printf(TEXT("cattle_ring_d%d"),S.Night),FString::Printf(TEXT("At %s, out by %s: seven head of cattle close in a ring, heads all one way, about %.0f degrees (%s). A bell on one of them. None of them grazing.%s"),*S47Hap::ClockText(Clock),*S.Title,S.Az,*Way,bRing?*FString::Printf(TEXT(" The landing bearing on the map from night %d is %.0f degrees from SARO."),Ring->Night,Ring->Az):TEXT("")));
   Deed(FString::Printf(TEXT("You stood and looked at the cattle out by %s."),*S.Title));
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening cattle_ring seen at %.0f m, facing %.0f%s"),Away,S.Az,S.Variant==TEXT("landing")?TEXT(", toward the landing"):TEXT(""));
   M->RequestAutosave();
  }
  // GLIMPSE-ROAD-20261109: the prints on the shoulder, found on foot close by and looked at, in the day or in the lamp.
  if(S.Kind==TEXT("roadtracks")&&!S.bFound&&Away<9&&!Driving()&&SeenLit(At+FVector(0,.1,0),10,40,LitGround,S.Variant==TEXT("low")?TEXT("roadtracks_low"):TEXT("roadtracks_tall")))
  {
   S.bFound=true;
   const double Hr=S47Hap::HourOf(Clock);
   Noticed(TEXT("road_glimpse"),Away,TEXT("sight"),S.Serial);
   F->RecordEvidence(FString::Printf(TEXT("road_tracks_d%d"),S.Night),S47RoadGlimpse::TracksRecord(S.Variant==TEXT("low"),S47Hap::ClockText(Clock),Hr>=6.2&&Hr<19.6));
   // EVIDENCE-DOSSIER: prints in fours are the low one's, the long narrow ones the tall one's (Tom, 13 November): the ground, in its file.
   F->TagEvidence(FString::Printf(TEXT("road_tracks_d%d"),S.Night),S.Variant==TEXT("low")?S47Dossier::EKind::Low:S47Dossier::EKind::Tall,S47Dossier::EType::Ground);
   Deed(TEXT("You looked at the prints on the shoulder of the highway."));
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening road_glimpse: the prints on the shoulder found at %.0f m (%s)"),Away,*S.Variant);
   M->RequestAutosave();
  }
  if(S.Kind==TEXT("rv")&&!S.bHeard&&!S.bFound&&(H>=19.5&&H<30))
  {
   // Its windows give their own light: seen from far off where nothing stands between.
   if(Outdoors()&&Away<1100&&SeenLit(At+FVector(0,2,0),1150,26,LitOwn,TEXT("rv")))
   {
    S.bHeard=true;Noticed(TEXT("stranded_rv"),Away,TEXT("sight"),S.Serial);
    UE_LOG(LogS47Happen,Display,TEXT("S47: happening stranded_rv seen at %.0f m"),Away);
    M->RequestAutosave();
   }
   else if(CanHearCb()&&Now.Id.IsEmpty()&&FS47NightRhythm::Roll(F->Seed(),int32(Clock/600.),0x52564342u)<.25f)
   {
    S.bHeard=true;Noticed(TEXT("stranded_rv"),1e6,TEXT("the radio"),S.Serial);
    Cb({FString::Printf(TEXT("Breaker one-nine. Who's camping way out past %s? Every light burning, plain as day from the blacktop. Party I wasn't asked to, I guess."),*Spoken(S.Title))},TEXT("old"),false);
    UE_LOG(LogS47Happen,Display,TEXT("S47: happening stranded_rv heard of on the CB"));
    M->RequestAutosave();
   }
  }
  if(S.Kind==TEXT("houselit")&&!S.bDone)
  {
   const FVector Win=At+FVector(0,1.7,0);
   if(!S.bFound&&Away>35&&Away<1300&&SeenLit(Win,1300,6,LitOwn,TEXT("litwin")))
   {
    S.bFound=true;Noticed(TEXT("house_lit"),Away,TEXT("sight"),S.Serial);
    F->RecordEvidence(FString::Printf(TEXT("house_lit_d%d"),S.Night),FString::Printf(TEXT("At %s a light was on in a window at %s."),*S47Hap::ClockText(Clock),*S.Title));
    UE_LOG(LogS47Happen,Display,TEXT("S47: happening house_lit seen at %.0f m"),Away);
    M->RequestAutosave();
   }
   if(Away<18)
   {
    // Out as the player comes up to it, with a screen door's slap somewhere at the back of the house.
    S.bDone=true;
    if(M->Audio){FS47Sound O;O.At=At+FVector(-3,1,4);O.Gain=.5f;O.Rate=1.15f;O.Lp=2600;M->Audio->Sfx(TEXT("thudSoft"),O);FS47Sound C=O;C.Gain=.25f;C.When=.18f;M->Audio->Sfx(TEXT("doorCreak0"),C);}
    if(S.bFound)F->RecordEvidence(FString::Printf(TEXT("house_lit_d%d_out"),S.Night),FString::Printf(TEXT("The light at %s went out as I came up to it. A door banged somewhere at the back."),*S.Title));
    Deed(FString::Printf(TEXT("You walked up to the lit window at %s."),*S.Title));
    M->RequestAutosave();
   }
  }
  // Seen from the street, the doors flickering, or found at them; heard through the doors before that (SiteSounds).
  if(S.Kind==TEXT("cinema")&&!S.bFound&&(Away<40||(Away<300&&SeenLit(At+FVector(0,2,0),320,18,LitOwn,TEXT("cinemalight")))))
  {
   S.bFound=true;Noticed(TEXT("cinema_film"),Away,Away<40?TEXT("sound"):TEXT("sight"),S.Serial);
   F->RecordEvidence(FString::Printf(TEXT("cinema_film_d%d"),S.Night),FString::Printf(TEXT("At %s the Plaza's doors were flickering blue-white, after the last show.%s"),*S47Hap::ClockText(Clock),Away<40?TEXT(" Through the doors, a projector running. The lobby lights were off."):TEXT("")));
   Deed(Away<40?TEXT("You listened at the cinema's doors."):TEXT("You saw the cinema's doors flicker from down the street."));
   M->RequestAutosave();
  }
 }
 StepRumors(Clock);
 S47ReadableFar::Show(M,TEXT("plaza"),FarDoors);
 StepPlaceMarks(); // NIGHT31-PLACES-20261114: the cairn's ring and the birds at the trough, found, or talked of
 StepPlaceWords(); // and the heard ones, told of on the CB or the walkie to one too far off to hear them
}

bool FS47Happenings::RumorOpen(const FSite& S,double Clock)
{
 const double H=NightHour(Clock);
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 const bool bKind=(S.Kind==TEXT("landing")&&!S.bKnown)||S.Kind==TEXT("carcass");
 return bKind&&S.Night<Night&&H>=20&&H<23&&!S.bHeard&&!S.bFound&&!S.bDone&&S.MissedAt<0&&(S.Until<=0||Clock<S.Until);
}
bool FS47Happenings::LandingRumorDue(double Clock) const
{
 const FSite* S=SiteOf(TEXT("landing"));
 return S&&RumorOpen(*S,Clock);
}
FString FS47Happenings::LandingRumorLead(double Clock) const
{
 const FSite* S=SiteOf(TEXT("landing"));
 if(!S||!S->bRumored||S->bFound||S->bDone||S->MissedAt>=0||(S->Until>0&&Clock>=S->Until))return FString();
 return Spoken(S->Title);
}
void FS47Happenings::StepRumors(double Clock)
{
 if(!M||M->ModalOpen()||!Now.Id.IsEmpty()||Uneasy.I>=0||Paced<RumorTry)return;
 const FSite* S=SiteOf(TEXT("landing"));
 if(!S||!RumorOpen(*S,Clock))S=SiteOf(TEXT("carcass"));
 if(!S||!RumorOpen(*S,Clock))return;
 RumorTry=Paced+4;
 const bool bLanding=S->Kind==TEXT("landing");
 const FString Where=Spoken(S->Title);
 const FString Line=bLanding
  ?FString::Printf(TEXT("Anybody else see something come down out past %s last night? I sure did. Slow, like it was being let down on a rope. I'm not going out there to look, either."),*Where)
  :FString::Printf(TEXT("Lost a heifer out by %s. Vet took one look at her and got back in his truck. I'd like to know what he saw."),*Where);
 const FString Report=bLanding
  ?FString::Printf(TEXT("A driver says he saw lights come down out past %s last night. Check the ground if you go. I'll pencil the bearing on your map."),*Where)
  :FString::Printf(TEXT("A rancher lost a heifer out by %s. The vet looked at her and would not say."),*Where);
 const TWeakObjectPtr<US47Main> WeakMain=M;
 const auto Heard=[WeakMain,Ser=S->Serial,Gen=CallGen,Clock]
 {
  if(WeakMain.IsValid()&&WeakMain->Freeform&&WeakMain->Freeform->Happenings)WeakMain->Freeform->Happenings->RumorHeard(Ser,Gen,Clock);
 };
 if(CanHearCb()){FS47FieldRadio::CbSay(M,{Line},bLanding?TEXT("man"):TEXT("old"),Heard);return;}
 if(M->FieldRadio)M->FieldRadio->TryReportLead(Report,Heard);
}
void FS47Happenings::RumorHeard(int32 Ser,uint32 Gen,double Clock)
{
 if(Gen!=CallGen)return;
 auto* F=M?M->Freeform.Get():nullptr;
 if(F&&FS47FreeformSession::NightOf(F->Clock())!=FS47FreeformSession::NightOf(Clock))return;
 const double At=F?F->Clock():Clock;
 FSite* S=Sites.FindByPredicate([Ser](const FSite& X){return X.Serial==Ser;});
 if(!S||!RumorOpen(*S,Clock)||(S->Until>0&&At>=S->Until))return;
 S->bHeard=S->bRumored=true;
 if(S->Kind==TEXT("landing")){S->bKnown=true;S->Spread=FMath::Max(S->Spread,30.);}
 if(!F)return;
 auto Ask=FS47Predecessor::AskAt(M,*S->Kind,S->Place,true,S->X,S->Z);
 Ask.Title=Spoken(S->Title);Ask.bFieldLead=S->Kind==TEXT("landing");
 bool bMissionHasPriority=false;
 if(F->Director&&Ask.bFieldLead)
 {
  const FS47Missions* Missions=F->Director->Mission();
  const FS47MissionMine* Mine=Missions?Missions->Mine():nullptr;
  const bool bShackYields=Mine&&Mine->LandingOwnsOpening(FS47FreeformSession::NightOf(At));
  const auto ShackRows=bShackYields?Mine->Rows():TArray<TPair<FString,bool>>();
  for(const auto& Row:F->Director->MissionRows())
   if(!Row.Value&&!ShackRows.ContainsByPredicate([&Row](const auto& Shack){return Row.Key==Shack.Key;})){bMissionHasPriority=true;break;}
 }
 const bool bMain=!bMissionHasPriority&&FS47Predecessor::NoteAsk(M,Ask);
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s at %s: rumor delivered as %s"),*S->Kind,*S->Place,bMain?TEXT("main lead"):TEXT("side lead"));
 M->RequestAutosave();
}

// What a lasting thing sounds like, from near enough to hear it: the herd's lowing and its bell, the camper's generator, the
// projector through the Plaza's doors. Started as the player comes near, stopped as they go (Tom's critics: sound, not a caption).
void FS47Happenings::SiteSounds()
{
 US47Audio* A=M->Audio.Get();if(!A)return;
 TSet<FString> Want;
 const bool bTime=Paced>=SoundNext;
 if(bTime)SoundNext=Paced+FMath::FRandRange(7.f,14.f);
 for(const FSite& S:Sites)
 {
  if(S.MissedAt>=0)continue; // EVENTS-WAIT-20261127: missed, silent
  FVector At;if(!WorldOf(S.X,S.Z,At))continue;
  const double Away=AwayFrom(At);
  if(S.Kind==TEXT("cattle")&&Away<220&&bTime)
  {
   // Now and then one of them lows, and the bell knocks as she shifts; nearer, more of them.
   if(FMath::FRand()<(Away<90?.7f:.4f)){FS47Sound O;O.At=At+FVector(FMath::FRandRange(-4.f,4.f),1.2,FMath::FRandRange(-4.f,4.f));O.Gain=.55f;O.Rate=FMath::FRandRange(.88f,1.08f);A->Sfx(Synth(TEXT("low")),O);}
   if(FMath::FRand()<.6f){FS47Sound B;B.At=At+FVector(1,1,-1);B.Gain=.35f;B.When=FMath::FRandRange(.5f,2.f);A->Sfx(Synth(TEXT("bell")),B);}
   if(!S.bFound)Noticed(TEXT("cattle_ring"),Away,TEXT("sound"),S.Serial);
  }
  if(S.Kind==TEXT("rv")&&!S.bDone&&Away<160)
  {
   const FString Key=FString::Printf(TEXT("hapRv%d"),S.Serial);Want.Add(Key);
   if(!LoopsOn.Contains(Key)){FS47Sound O;O.At=At+FVector(-1.5,.6,2.5);O.Gain=.3f;O.Rate=.62f;O.Lp=900;O.bLoop=true;A->LoopSfx(Key,A->Or(TEXT("obsGenerator"),TEXT("engineIdle")),O);LoopsOn.Add(Key);}
  }
  if(S.Kind==TEXT("cinema")&&Away<120)
  {
   const FString Key=FString::Printf(TEXT("hapCinema%d"),S.Serial);Want.Add(Key);
   if(!LoopsOn.Contains(Key)){FS47Sound O;O.At=At+FVector(0,1.5,-3);O.Gain=.4f;O.Lp=3200;O.bLoop=true;A->LoopSfx(Key,Synth(TEXT("projector")),O);LoopsOn.Add(Key);}
  }
  // D45-20261110: a ring's coals crackle, quietly and only close to (the panner's falloff does the rest), less as they go out.
  if(S.Kind==TEXT("landing")&&Away<22&&M->Freeform&&!S47HapRakedSite(M,S.Place,S.Night))
  {
   const double Hot=S47Hap::EmberHeat(M->Freeform->Clock()-(S.Until-S47Hap::RingLastS));
   if(Hot>.06)
   {
    const FString Key=FString::Printf(TEXT("hapEmbers%d"),S.Serial);Want.Add(Key);
    const float Level=float(.28*FMath::Pow(Hot,.8));
    if(!LoopsOn.Contains(Key)){FS47Sound O;O.At=At+FVector(0,.2,0);O.Gain=Level;O.bLoop=true;A->LoopSfx(Key,Synth(TEXT("crackle")),O);LoopsOn.Add(Key);}
    else A->LoopLevel(Key,Level,1.f);
   }
  }
  // IMPACT-SITE-20261117: the big night's mark the same while its coals last, a little louder (there are more of them) and from further.
  if(S.Kind==TEXT("bigmark")&&Away<32&&M->Freeform&&S47ImpactSite::ShapeOf(S.Variant).bHeat)
  {
   const double Hot=S47ImpactSite::LevelsOf(S47ImpactSite::AgeOf(M->Freeform->Clock(),S.Until)).Heat;
   if(Hot>.06)
   {
    const FString Key=FString::Printf(TEXT("hapImpact%d"),S.Serial);Want.Add(Key);
    const float Level=float(.36*FMath::Pow(Hot,.8));
    if(!LoopsOn.Contains(Key)){FS47Sound O;O.At=At+FVector(0,.2,0);O.Gain=Level;O.bLoop=true;A->LoopSfx(Key,Synth(TEXT("crackle")),O);LoopsOn.Add(Key);}
    else A->LoopLevel(Key,Level,1.f);
   }
  }
 }
 // The singer by the pool, while he sings.
 if(Now.Id==TEXT("humor")&&Now.Variant==TEXT("singer"))
 {
  FVector At;if(WorldOf(Now.X,Now.Z,At)&&AwayFrom(At)<140)
  {
   Want.Add(TEXT("hapSinger"));
   if(!LoopsOn.Contains(TEXT("hapSinger"))){FS47Sound O;O.At=At+FVector(0,1.6,0);O.Gain=.45f;O.bLoop=true;A->LoopSfx(TEXT("hapSinger"),Synth(TEXT("croon")),O);LoopsOn.Add(TEXT("hapSinger"));}
  }
 }
 for(auto It=LoopsOn.CreateIterator();It;++It)if(!Want.Contains(*It)){A->Stop(*It,.6f);It.RemoveCurrent();}
}

// Every lasting thing, drawn where it stands when the player is near enough to see it, in this area's terms.
void FS47Happenings::PlaceSites()
{
 const FString Area=M->Web->Area();
 const bool bLand=Area==TEXT("road")||Area==TEXT("diner");
 TSet<FString> Want;
 // LAND-PLACES-FIXES-20261114: a ring laid round the cairn is where the cairn stands today, if it has drifted since. (This writes the
 // site's own X and Z, which are saved: idempotent, and only the values change in the save, not its fields.)
 for(FSite& S:Sites)if(S.Kind==TEXT("cairnring"))S47LandPlaceFixes::Follow(M,S.Place,S.X,S.Z);
 bool bHooves=false; // HOOF-PRINTS-20261115
 bool bImpact=false; // IMPACT-SITE-20261117
 for(const FSite& S:Sites)
 {
  // EVENTS-WAIT-20261127: missed, what was the thing itself is over (the film, the herd); what lies there stays as its trace.
  if(S.MissedAt>=0&&(S.Kind==TEXT("cinema")||S.Kind==TEXT("cattle")))continue;
  FVector At;if(!WorldOf(S.X,S.Z,At))continue;
  const double Away=FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
  const bool bSameLand=bLand||S47OpenLand::LegFor(Area,S.X,S.Z)==Area;
  if(S.Kind==TEXT("rv")&&Away<2500)
  {
   // Its windows can be seen from far off; the camper itself only from the land.
   if(FProp* P=Prop(TEXT("rv"))){PoseProp(*P,At,S.Yaw);ShowProp(*P,bSameLand||Away>900);Want.Add(TEXT("rv"));}
   continue;
  }
  // A lit window in an empty house, seen from a long way off, out when you come up to it.
  if(S.Kind==TEXT("houselit")&&!S.bDone&&Away<1500)
  {
   if(FProp* P=Prop(TEXT("litwin"))){PoseProp(*P,At+FVector(0,1.7,0),S.Yaw);ShowProp(*P,true);Want.Add(TEXT("litwin"));}
   continue;
  }
  // The cinema's doors, flickering as a film runs inside for nobody.
  if(S.Kind==TEXT("cinema")&&Away<1500)
  {
   if(FProp* P=Prop(TEXT("cinemalight")))
   {
    PoseProp(*P,At,0);ShowProp(*P,true);Want.Add(TEXT("cinemalight"));
    const float K=FMath::Fmod(M->T*7.3,1.)<.15?.2f:FMath::FRandRange(.65f,1.f);
    for(FProp::FLamp& L:P->Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetIntensity(L.Lumens*K);
   }
   continue;
  }
  if(!bSameLand||Away>900)continue;
  const auto Show=[&](const TCHAR* Kind,const FVector& Foot,double Yaw){if(FProp* P=Prop(Kind)){PoseProp(*P,Foot,Yaw);ShowProp(*P,true);Want.Add(Kind);}};
  // Gone over by the military: no ring, only their raked circle where it was (drawn by S47Visitors).
  if(S.Kind==TEXT("landing")&&S47HapRakedSite(M,S.Place,S.Night)){M->Freeform->Visitors->RakeAt(S.Place,S.Night,S.X,S.Z);continue;}
  if(S.Kind==TEXT("landing"))
  {
   // Laid on the slope, not a flat plate half in the air (seen 8 November): the ground's fall across the ring, measured near.
   FQuat Tilt=FQuat::Identity;
   if(M->Player&&M->Player->Floor&&Away<300)
   {
    const double Ev=M->Player->Floor(At.X+3,At.Z),Wv=M->Player->Floor(At.X-3,At.Z),Sv=M->Player->Floor(At.X,At.Z+3),Nv=M->Player->Floor(At.X,At.Z-3);
    if(FMath::IsFinite(Ev)&&FMath::IsFinite(Wv)&&FMath::IsFinite(Sv)&&FMath::IsFinite(Nv))
     Tilt=FQuat::FindBetweenNormals(FVector(0,1,0),FVector(-(Ev-Wv)/6.,1.,-(Sv-Nv)/6.).GetSafeNormal());
   }
   if(FProp* Ring=Prop(TEXT("ring"))){PoseProp(*Ring,At,S.Yaw,Tilt);ShowProp(*Ring,true);Want.Add(TEXT("ring"));}
   // D45-20261110: its coals and their smoke while they last, from near enough to make them out (the ring itself from further).
   const double After=M->Freeform->Clock()-(S.Until-S47Hap::RingLastS);
   const double Hot=S47Hap::EmberHeat(After);
   if(Hot>.02&&Away<250)if(FProp* Em=Prop(TEXT("embers"))){PoseProp(*Em,At,S.Yaw,Tilt);ShowProp(*Em,true);Want.Add(TEXT("embers"));StepEmbers(*Em,Hot,S47Hap::SmokeOf(After));}
  }
  else if(S.Kind==TEXT("cattle"))
  {
   Show(TEXT("cattle"),At,S.Yaw);
   // HOOF-PRINTS-20261115: their hoof prints where the cast hook points, while it is live and not on hard ground
   FVector Hoof;bool bHard=false;CattleHoofAt(S,At,Hoof,bHard);
   if(S47HoofPrints::Drawn(S.Kind,S.bDone,S.Until,M->Freeform->Clock(),bHard)&&M->Web)
   {
    Hooves.Show(M->Web.Get(),FString::Printf(TEXT("cattle_%d_%d"),S.Night,S.Serial),Hoof,S.Yaw,S.Night*131+S.Serial,M->Player->Floor,Away<300);
    bHooves=true;
   }
  }
  // TRIPO-1115: Tom's Angus or Charolais by the site's seed when this build has them; the drawn cow on her side without them.
  else if(S.Kind==TEXT("carcass")){const TCHAR* Cow=S47Tripo1115::DeadCowKind(S47Tripo1115::CowForSite(S.Place,S.Serial,S.Night));Show(Prop(Cow)?Cow:TEXT("deadcow"),At,S.Yaw);}
  else if(S.Kind==TEXT("missing"))Show(TEXT("pickup"),At,S.Yaw);
  else if(S.Kind==TEXT("tracks"))Show(TEXT("tracks"),At,S.Yaw);
  // NIGHT31-PLACES-20261114: stones laid in a ring round the cairn, dead birds round the trough.
  else if(S.Kind==TEXT("cairnring"))
  {
   Show(TEXT("cairnring"),At,S.Yaw);
   // LAND-PLACES-FIXES-20261114: each stone on the ground under itself, not on the middle's height (on a slope they floated or sank)
   if(FProp* Ring=Prop(TEXT("cairnring")))for(FProp::FPart& Pt:Ring->Parts)if(UStaticMeshComponent* C=Pt.C.Get())
   {
    FVector Stone; // (S47LandPlaceFixes::StoneSeat: its self-test seats the same way on a sloped ground of its own)
    if(S47LandPlaceFixes::StoneSeat(FVector2D(S.X,S.Z),S.Yaw,Pt.At,[this](double Rx,double Rz,FVector& Into){return WorldOf(Rx,Rz,Into);},Stone))C->SetWorldLocation(S47Three::ToUE(Stone));
   }
  }
  else if(S.Kind==TEXT("deadbirds"))Show(TEXT("deadbirds"),At,S.Yaw);
  // GLIMPSE-ROAD-20261109: the prints going off the shoulder where something crossed (S.Yaw: along them, away from the road).
  else if(S.Kind==TEXT("roadtracks"))Show(S.Variant==TEXT("low")?TEXT("roadtracks_low"):TEXT("roadtracks_tall"),At,S.Yaw);
  // The big night's mark, in its own shape (S47BigNight.cpp).
  else if(S.Kind==TEXT("bigmark"))
  {
   // Laid on the slope it is on, as the ring is: not a flat plate half in the air.
   FQuat Tilt=FQuat::Identity;
   if(M->Player&&M->Player->Floor&&Away<300)
   {
    const double Ev=M->Player->Floor(At.X+3,At.Z),Wv=M->Player->Floor(At.X-3,At.Z),Sv=M->Player->Floor(At.X,At.Z+3),Nv=M->Player->Floor(At.X,At.Z-3);
    if(FMath::IsFinite(Ev)&&FMath::IsFinite(Wv)&&FMath::IsFinite(Sv)&&FMath::IsFinite(Nv))
     Tilt=FQuat::FindBetweenNormals(FVector(0,1,0),FVector(-(Ev-Wv)/6.,1.,-(Sv-Nv)/6.).GetSafeNormal());
   }
   const FString Mark=TEXT("bigmark_")+S.Variant;
   if(FProp* P=Prop(Mark)){PoseProp(*P,At,S.Yaw,Tilt);ShowProp(*P,true);Want.Add(Mark);}
   // IMPACT-SITE-20261117: the rim, the scorch, the glass, and while it is hot the coals, the smoke leaning with the wind and the
   // arcs from what is buried (their crackle here). The effects only from within 300 m; the scar as far as the mark is drawn.
   if(S47ImpactSite::ShapeOf(S.Variant).bHeat&&M->Web&&M->Freeform)
   {
    FS47ImpactSiteFx::FIn In;In.W=M->Web.Get();In.Key=FString::Printf(TEXT("bigmark_%s_%d_%d"),*S.Variant,S.Night,S.Serial);In.Variant=S.Variant;
    In.Center=At;In.Yaw=S.Yaw;In.Tilt=Tilt;In.Seed=S.Night*131+S.Serial;if(M->Player)In.Floor=M->Player->Floor;In.bMeasured=Away<300;
    In.AgeS=S47ImpactSite::AgeOf(M->Freeform->Clock(),S.Until);In.AwayM=Away;In.T=M->T;In.Tier=S47FxPass::Tier(M);In.bCalm=M->Flow&&M->Flow->bCalmFlash;
    const S47Weather::FLive& Air=S47Weather::Live();
    if(Air.bOn)In.WindUE=S47Three::DirToUE(FVector(Air.DirX,0,Air.DirZ)).GetSafeNormal2D()*(Air.Mph*44.7);
    if(M->Life)In.Flora=&M->Life->Flora;
    FS47ImpactSiteFx::FOut Burst;Impact.Show(In,Burst);bImpact=true;
    if(Burst.bSpark&&M->Audio)
    {
     // A snap out of the coals' own crackle: sharp and short for an arc, smaller for a coal that pops.
     FS47Sound O;O.At=Burst.At;O.Gain=Burst.bArc?.5f:.22f;O.Rate=FMath::FRandRange(1.5f,2.1f);O.From=FMath::FRandRange(0.f,3.4f);O.Dur=Burst.bArc?.24f:.12f;
     M->Audio->Sfx(Synth(TEXT("crackle")),O);
    }
   }
  }
  else if(S.Kind==TEXT("truck")&&!S.bDone)
  {
   if(S.Variant==TEXT("wrong"))Show(TEXT("handset"),At,S.Yaw);
   else
   {
    Show(TEXT("rig"),At,S.Yaw);
    if(S.Variant==TEXT("real"))
    {
     const FQuat Turn=S47Three::Euler(0,S.Yaw,0);FVector Man=At+Turn.RotateVector(FVector(2.6,0,-1.5));
     if(M->Player&&M->Player->Floor){const double Fl=M->Player->Floor(Man.X,Man.Z);if(FMath::IsFinite(Fl))Man.Y=Fl;}
     Show(TEXT("driver"),Man,S.Yaw+1.2);
    }
    // The hazard lamps.
    if(FProp* Rig=FindProp(TEXT("rig")))for(FProp::FLamp& L:Rig->Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetIntensity(FMath::Fmod(M->T,1.1)<.55?L.Lumens:0.f);
   }
  }
 }
 if(!bHooves)Hooves.Hide(); // HOOF-PRINTS-20261115
 if(!bImpact)Impact.Hide(); // IMPACT-SITE-20261117
 for(const TCHAR* K:{TEXT("ring"),TEXT("embers"),TEXT("cattle"),TEXT("rig"),TEXT("driver"),TEXT("handset"),TEXT("rv"),TEXT("litwin"),TEXT("cinemalight"),TEXT("deadcow"),TEXT("deadcow_angus"),TEXT("deadcow_charolais"),TEXT("pickup"),TEXT("tracks"),TEXT("roadtracks_low"),TEXT("roadtracks_tall"),TEXT("bigmark_column"),TEXT("bigmark_fall"),TEXT("bigmark_rise"),TEXT("cairnring"),TEXT("deadbirds")})if(!Want.Contains(K))if(FProp* P=FindProp(K))ShowProp(*P,false);
}
// D45-20261110: a ring's coals now (Hot, S47Hap::EmberHeat): each material's glow at that heat, flickering slowly and out of step with the
// others, duller red as they cool; the light over each nest with them; and the smoke over the nests while there is any (SmokeK).
void FS47Happenings::StepEmbers(FProp& P,double Hot,double SmokeK)
{
 const double T=M?M->T:0.;
 const float Cool=FMath::Clamp(float(Hot),0.f,1.f);
 for(FProp::FCoal& Coal:P.Coals)if(UMaterialInstanceDynamic* Mat=Coal.Mat.Get())
 {
  const double Flick=.72+.18*FMath::Sin(T*1.7+Coal.Phase)+.1*FMath::Sin(T*4.3+Coal.Phase*1.9);
  Mat->SetScalarParameterValue(TEXT("EmissivePower"),Coal.Glow*float(FMath::Clamp(Hot*Flick,0.,1.2)));
  Mat->SetVectorParameterValue(TEXT("Emissive"),FMath::Lerp(S47Three::Hex(S47Hap::EmberDull)*.6f,Coal.Col,Cool));
 }
 for(int32 I=0;I<P.Lamps.Num();++I)if(UPointLightComponent* Lc=P.Lamps[I].L.Get())Lc->SetIntensity(P.Lamps[I].Lumens*float(Hot*(.8+.2*FMath::Sin(T*2.1+I*1.7))));
 // Tom's smoke: one nest smoking as it thins, all three while it is thick.
 const int32 Lit=SmokeK>.6?3:SmokeK>.3?2:SmokeK>.04?1:0;
 for(int32 I=0;I<P.Smoke.Num();++I)if(UNiagaraComponent* Fx=P.Smoke[I].Get())
 {
  if(I<Lit&&!Fx->IsActive()){Fx->SetVisibility(true);Fx->Activate(true);}
  else if(I>=Lit&&Fx->IsActive())Fx->Deactivate();
 }
 // Or the engine's air: puff by puff up from each nest, none once the smoke is done.
 const FQuat Turn=P.Tilt*S47Three::Euler(0,P.Yaw,0);
 for(int32 I=0;I<P.Air.Num();++I)if(ULocalFogVolumeComponent* Fog=P.Air[I].Get())
 {
  const S47Hap::FWisp Wp=S47Hap::Wisp(I/S47Hap::WispPuffs,I%S47Hap::WispPuffs,T,SmokeK);
  Fog->SetVisibility(Wp.Ext>.01f);
  if(Wp.Ext<=.01f)continue;
  Fog->SetWorldLocation(S47Three::ToUE(P.Foot+Turn.RotateVector(Wp.At)));Fog->SetWorldScale3D(FVector(Wp.R/5.,Wp.R/5.,Wp.H/5.));
  Fog->SetRadialFogExtinction(Wp.Ext*S47Atmos::PocketMaskGain()); // (s47.fog.PocketMask.Gain: the wisps were designed for the product of coverages)
  // Lit a little from the coals under it, less as it rises.
  const float Warm=float(Hot*.012*FMath::Clamp(1.-(Wp.At.Y-.25)/2.4,0.,1.));
  Fog->SetFogEmissive(FLinearColor(Warm,Warm*.5f,Warm*.18f));
 }
}

// ---------------------------------------------------------------- car_dies: something goes over the truck
bool FS47Happenings::BeginCar(bool bForced,FString& Why)
{
 const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr;
 if(!D){Why=TEXT("not driving");return false;}
 if(!bForced&&(FMath::Abs(D->Speed)<6||!D->bEngine)){Why=TEXT("not at speed");return false;}
 const double H=S47Hap::HourOf(M->Freeform->Clock());
 if(!bForced&&!(H>=20.5||H<5)){Why=TEXT("not in the dark");return false;}
 if(!bForced&&!MayStart(TEXT("car_dies"))){Why=TEXT("the rhythm says not now");return false;}
 if(!Prop(TEXT("passer"))){Why=TEXT("nothing to draw it with");return false;}
 Now=FActive();Now.Id=TEXT("car_dies");Now.Len=9;Now.bForced=bForced;Now.Serial=Serial+1;
 Now.At=D->Pos;Now.Dir=FVector(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));
 Now.Clock=M->Freeform->Clock();
 // UFO-CLOSE-20261203 (s47.ufo.CarDiesCraft): from night 8 and 22:00, about half: the craft itself hangs over the truck instead
 if(S47UfoClose::CarCraftBegin(M,Now.Serial))Now.Variant=TEXT("craft");
 return true;
}
void FS47Happenings::StepCar(double Dt)
{
 static_cast<void>(Dt);
 const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr;
 const FVector Truck=D?D->Pos:Now.At;
 if(D)Now.Dir=FVector(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));
 // From behind and above, low over the cab, and on ahead: about six seconds.
 const double T=FMath::Clamp(Now.Age/6.,0.,1.);
 const FVector Side=FVector(-Now.Dir.Z,0,Now.Dir.X);
 const FVector At=Truck+Now.Dir*FMath::Lerp(-240.,320.,T)+Side*FMath::Lerp(-18.,24.,T)+FVector(0,FMath::Lerp(90.,55.,T)-30.*FMath::Sin(T*UE_DOUBLE_PI),0);
 // UFO-CLOSE-20261203: the craft over the truck owns the light (the passer stays hidden); it stalls the engine itself (no key)
 const bool bCraft=Now.Variant==TEXT("craft");
 if(bCraft)S47UfoClose::CarCraftStep(M,Now.Age,Truck,Now.Dir);
 if(FProp* P=Prop(TEXT("passer"))){PoseProp(*P,At,0);ShowProp(*P,!bCraft&&Now.Age<6.5);}
 auto& Tr=M->World->Trouble;
 if(Now.Stage==0&&Now.Age>1.9)
 {
  Now.Stage=1;if(D)Tr.Start(ES47Trouble::Flicker,[]{FS47TroubleOpts O;O.Len=.8;return O;}());
  if(M->Audio){FS47Sound S;S.Gain=.5f;S.Rate=.42f;S.Lp=380;S.At=At;M->Audio->Sfx(TEXT("thudSoft"),S);}
 }
 if(Now.Stage==1&&Now.Age>2.7)
 {
  Now.Stage=2;Tr.Dim=.02;bDimmed=true;
  if(D&&!bCraft)Tr.Start(ES47Trouble::Sputter,[]{FS47TroubleOpts O;O.Len=1.6;return O;}());
  if(M->Audio&&!bCraft)M->Audio->Boom(.35f); // (the craft is silent)
 }
 if(Now.Stage==2&&Now.Age>(bCraft?7.:6.4))
 {
  Now.Stage=3;Tr.Dim=1;bDimmed=false;
  if(D)Tr.Start(ES47Trouble::Flicker,[]{FS47TroubleOpts O;O.Len=.5;return O;}());
 }
 if(Now.Stage==3&&Now.Age>7.4)
 {
  Now.Stage=4;
  auto* F=M->Freeform.Get();
  if(Now.Variant==TEXT("craft"))F->RecordEvidence(FString::Printf(TEXT("car_dies_d%d"),F->Day()),FString::Printf(TEXT("On the road at %s something stopped over the truck, low, no sound. White light straight down through the windshield. The dash went dead, the compass card went round and round, the radio was nothing but carrier. The engine died under it. Then it was not there, and the engine caught again by itself."),*S47Hap::ClockText(Now.Clock)));
  else F->RecordEvidence(FString::Printf(TEXT("car_dies_d%d"),F->Day()),FString::Printf(TEXT("On the road at %s the headlights, the dash and the radio went dead for about four seconds while a light went over the truck, low. The engine coughed and kept running. Nothing on the road after, and nothing in the sky."),*S47Hap::ClockText(Now.Clock)));
  Deed(TEXT("You were on the road when your lights went out."));
 }
 if(Now.Age>=Now.Len)
 {
  if(bDimmed){Tr.Dim=1;bDimmed=false;}
  if(Now.Variant==TEXT("craft"))S47UfoClose::CarCraftEnd(M);
  // Half the time the dash clock is not right afterwards: part of the same passing, so before its rest begins.
  auto* F=M->Freeform.Get();
  if(Now.bForced||FS47NightRhythm::Roll(F->Seed(),F->Day(),0x41484541u)<.5f){FString Why;if(!StartEvent(TEXT("clock_ahead"),FString(),Now.bForced,Why)){UE_LOG(LogS47Happen,Display,TEXT("S47: happening clock_ahead after the passing refused: %s"),*Why);}}
  EndEvent(true);
 }
}

// ---------------------------------------------------------------- clock_ahead: forty minutes ahead after a passing
bool FS47Happenings::BeginAhead(bool bForced,FString& Why)
{
 if(!Driving()&&!bForced){Why=TEXT("not in the truck");return false;}
 if(!bForced&&!MayStart(TEXT("clock_ahead"))){Why=TEXT("the rhythm says not now");return false;}
 auto* F=M->Freeform.Get();
 AheadSeconds=40*60;AheadNight=FS47FreeformSession::NightOf(F->Clock());
 const double Clock=F->Clock();
 // Nothing is said: the dash itself reads ahead (FS47Happenings::DashClock), and the record has the two times.
 F->RecordEvidence(FString::Printf(TEXT("clock_ahead_d%d"),F->Day()),FString::Printf(TEXT("After the lights went over, the clock on the dash read %s when my watch said %s."),*S47Hap::ClockText(Clock+AheadSeconds),*S47Hap::ClockText(Clock)));
 Deed(TEXT("You drove on with the dash clock forty minutes fast."));
 return true;
}

// ---------------------------------------------------------------- cattle_ring
bool FS47Happenings::BeginCattle(bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 const FString Area=M->Web->Area();
 // Out on the land: the road's ground, or SARO's own past the fence (the farm lies in SARO's area).
 const bool bLand=Area==TEXT("road")||Area==TEXT("diner")||(Area==TEXT("saro")&&FS47FarmSite::OutOnFoot(Area,FVector2D(M->Player->Pos.X,M->Player->Pos.Z).Size(),Driving(),!Outdoors()));
 if(!bLand&&!bForced){Why=TEXT("not out on the land");return false;}
 if(!Outdoors()&&!bForced){Why=TEXT("indoors");return false;}
 if(SiteOf(TEXT("cattle"))){Why=TEXT("a ring is standing already");return false;}
 using S47Hap::Bit;
 // Nearer as the weeks go (the curve's "near"): a long way off at first, close by in the last week.
 const FSpot S=Where(TEXT("cattle_ring"),0,Bit(ES47PlaceTrait::Farm)|Bit(ES47PlaceTrait::Open),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::Indoors)|Bit(ES47PlaceTrait::Array),bForced?0:FMath::Max(35.,70.*NearK),bForced?0:FMath::Max(160.,420.*NearK),0.f,Serial,!bForced);
 double X=0,Z=0;
 if(S.bSet){X=S.X;Z=S.Z;}
 else if(bForced&&PlayerRoad(X,Z)){X+=40;}
 else{Why=TEXT("no open ground near");return false;}
 // Off the yard and the buildings, out in the open: thirty metres from the place, on its own side.
 const double A=FS47NightRhythm::Roll(F->Seed(),F->Day(),0x52494e47u)*2*UE_DOUBLE_PI;
 if(S.bSet){X+=FMath::Cos(A)*30;Z+=FMath::Sin(A)*30;}
 if(bForced)
 {
  // F10: fourteen metres ahead of the player, inside the lamp's reach, so that the line can be seen at once (45 m was too dark to see).
  if(M->Night&&M->Night->Flashlight){M->Night->Flashlight->bHave=true;M->Night->Flashlight->bOn=true;}
  double Px=0,Pz=0;
  if(PlayerRoad(Px,Pz)&&M->Player){X=Px-FMath::Sin(M->Player->Yaw)*14;Z=Pz-FMath::Cos(M->Player->Yaw)*14;}
 }
 if(!bForced&&!MayStart(TEXT("cattle_ring"))){Why=TEXT("the rhythm says not now");return false;}
 if(!Prop(TEXT("cattle"))){Why=TEXT("no cow models");return false;}
 FSite C;C.Kind=TEXT("cattle");C.Place=S.Place;C.Title=S.bSet?S.Title:TEXT("the open ground");C.Night=F->Day();C.Serial=Serial+1;C.X=X;C.Z=Z;
 C.Until=F->Clock()+50*60;
 // Toward the last lights that came down, when there are any; otherwise wherever tonight has them looking.
 const FSite* Ring=SiteOf(TEXT("landing"));
 if(Ring&&Ring->Night>=F->Day()-3){C.Az=S47Hap::Bearing(FS47Places::AzimuthOf(X,Z,Ring->X,Ring->Z));C.Variant=TEXT("landing");}
 else C.Az=S47Hap::Bearing(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x53544152u)*360.);
 // The herd's yaw: 0 faces -z (north); a heading of Az degrees east of north.
 C.Yaw=-FMath::DegreesToRadians(C.Az);
 Sites.Add(C);UsedPlace(S.Place,TEXT("cattle_ring"));
 return true;
}
void FS47Happenings::UseCattle()
{
 const FSite* S=SiteOf(TEXT("cattle"));if(!S||!M->UI)return;
 auto* F=M->Freeform.Get();
 const FString Page=FString::Printf(TEXT("They do not move off when you walk in among them. Every head points the same way, about %.0f degrees, %s, at nothing you can see. One of them is shaking. No wind. No smell but cattle."),S->Az,*S47Hap::Compass(S->Az));
 F->RecordEvidence(FString::Printf(TEXT("cattle_ring_d%d"),S->Night),FString::Printf(TEXT("Seven head of cattle out by %s stood close in a ring, all facing about %.0f degrees, %s, and did not move off when I walked in among them."),*S->Title,S->Az,*S47Hap::Compass(S->Az)));
 Deed(FString::Printf(TEXT("You walked in among the cattle out by %s."),*S->Title));
 M->UI->Open(S47Kit::Shell(M->UI,TEXT("CATTLE IN A RING"),S47Kit::Col({S47Kit::Text(Page),S47Kit::Small(TEXT("Kept as a field record."))}),760));
}

// ---------------------------------------------------------------- cb_stranded
bool FS47Happenings::BeginStranded(const FString& Variant,bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 // NIGHT-20261110: what a slip has pointed at is out there whether or not anyone hears the call.
 const bool bPromised=LeadNow.bPointed&&LeadNow.Kind==TEXT("cb_stranded")&&LeadNow.Night==FS47FreeformSession::NightOf(F->Clock());
 // ANYWHERE-20261108: on the CB in the truck in his own words, or on foot through Dale on the walkie in hand (S47Hap::CallBy).
 const S47Hap::ECallBy By=S47Hap::ECallBy(CallNow());
 if(By==S47Hap::ECallBy::None&&!bForced&&!bPromised){Why=TEXT("nothing to hear it on: the CB in the truck or the walkie");return false;}
 if(const FSite* Old=SiteOf(TEXT("truck")))if(!Old->bDone){Why=TEXT("a driver is still waiting out there");return false;}
 using S47Hap::Bit;
 FSpot S=Where(TEXT("cb_stranded"),Bit(ES47PlaceTrait::Far),Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Road)|Bit(ES47PlaceTrait::Wash),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::Indoors),bForced?0:450,0,1.f,Serial);
 if(!S.bSet)S=Where(TEXT("cb_stranded"),0,Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Wash),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::Indoors),bForced?0:450,0,1.f,Serial+7);
 if(!S.bSet){Why=TEXT("nowhere far out to be stuck");return false;}
 if(!bForced&&!MayStart(TEXT("cb_stranded"))){Why=TEXT("the rhythm says not now");return false;}
 FString Kind=Variant;
 if(Kind.IsEmpty())
 {
  // The voice that is not right comes more often as the weeks go (the curve's danger): rare in the first.
  const float R=FS47NightRhythm::Roll(F->Seed(),F->Day(),0x56415249u);
  const float Wrong=.04f+.2f*(M->Rhythm?M->Rhythm->Data().Week(F->Day()).Danger:.4f);
  Kind=R<Wrong?TEXT("wrong"):R<Wrong+.33f?TEXT("empty"):TEXT("real");
 }
 Now=FActive();Now.Id=TEXT("cb_stranded");Now.Variant=Kind;Now.bForced=bForced;Now.Place=S.Place;Now.Title=S.Title;Now.Serial=Serial+1;
 const bool bWrong=Kind==TEXT("wrong");
 TArray<FString> Lines={
  FString::Printf(TEXT("Break one-nine, break one-nine. Anybody out toward %s?"),*Spoken(S.Title)),
  TEXT("Got my rig sunk to the axles in sand out here, and no shovel worth a darn."),
  bWrong?TEXT("I'll pay for the trouble. I'm not going anywhere. Come on back. Come on back."):TEXT("I'll pay for the trouble. I'm not going anywhere. Come on back.")};
 const FString Voice=bWrong?TEXT("roswell"):FS47NightRhythm::Roll(F->Seed(),F->Day(),0x564f4943u)<.5f?TEXT("man"):TEXT("old");
 // On foot with the walkie: the county rang it through to Dale's bench and he passes it on (the CB is the callers' own voices).
 const bool bByWalkie=By==S47Hap::ECallBy::Walkie;
 // His rig is a few metres off the place itself, beside it. On the list before anything is said: a call heard at once finds it.
 const double A=FS47NightRhythm::Roll(F->Seed(),F->Day(),0x52494753u)*2*UE_DOUBLE_PI;
 FSite T;T.Kind=TEXT("truck");T.Variant=Kind;T.Place=S.Place;T.Title=S.Title;T.Night=F->Day();T.Serial=Serial+1;T.X=S.X+FMath::Cos(A)*14;T.Z=S.Z+FMath::Sin(A)*14;T.Yaw=A+.4;T.bHeard=false;
 // Until noon tomorrow.
 T.Until=(FMath::FloorToDouble((F->Clock()-8*3600)/86400.)+1)*86400.+12*3600.;
 UsedPlace(S.Place,TEXT("cb_stranded"));
 // Nothing of him is on the map, and he is not noticed, until Dale has really said it (CallHeard); never said, he is let go (StepCalls).
 const FString Passed=FString::Printf(TEXT("A driver's rig is sunk to the axles in sand out toward %s, and he's asking for help. Says he'll pay for the trouble."),*Spoken(S.Title));
 // On the CB too: a call that waits (or is let go) marks nothing till it is heard.
 const FS47Predecessor::FDaleAsk RigAsk=FS47Predecessor::AskAt(M,TEXT("stranded"),S.Place,true,T.X,T.Z); // DALEHINT-20261117
 PostCall(MoveTemp(T),[this,bByWalkie,bWrong,&Lines,&Voice,&Passed,RigAsk](TFunction<void()> Heard){if(bByWalkie)Tip(Lines,Voice,Passed,MoveTemp(Heard),FS47Predecessor::WillAsk(M,RigAsk));else Cb(Lines,Voice,bWrong,MoveTemp(Heard));});
 double Secs=0;for(const FString& L:Lines)Secs+=S47CB::SecsOf(L)+.6;
 Now.Len=Secs+3;
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening cb_stranded at %s called in %s"),*S.Place,bByWalkie?TEXT("through Dale on the walkie"):TEXT("on the CB"));
 // The voice that is not right comes back only to one who heard it himself (cb_echo is the CB's own).
 if(bWrong&&!bByWalkie){bEchoArmed=true;EchoFrom=F->Day();}
 return true;
}

bool FS47Happenings::BeginEcho(bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 if(!CanHearCb()){Why=TEXT("no CB to hear it on: only sitting in the truck");return false;}
 if(!bForced&&!MayStart(TEXT("cb_echo"))){Why=TEXT("the rhythm says not now");return false;}
 const FString Did=Deeds.IsEmpty()?FString(TEXT("You were out on the road at night.")):Deeds[int32(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x44454544u)*Deeds.Num())%Deeds.Num()];
 Now=FActive();Now.Id=TEXT("cb_echo");Now.bForced=bForced;Now.bDanger=true;Now.Serial=Serial+1;Now.Clock=F->Clock();
 const TArray<FString> Lines={Did,TEXT("You did. Come on back.")};
 if(M->Audio){FS47Sound S;S.Gain=.4f;S.Dest=TEXT("radio");M->Audio->Sfx(M->Audio->Or(TEXT("radio_crackle_short"),TEXT("alienRadio")),S);}
 Cb(Lines,TEXT("roswell"),true);
 double Secs=0;for(const FString& L:Lines)Secs+=S47CB::SecsOf(L)+.6;
 // Yaw holds how long the voice speaks; then the set goes dead (StepEvent).
 Now.Yaw=Secs+.5;Now.Len=Secs+30;
 F->RecordEvidence(FString::Printf(TEXT("cb_echo_d%d"),F->Day()),FString::Printf(TEXT("At %s the CB opened by itself on nineteen and a voice said, slowly: \"%s\" Then there was only hiss on the channel."),*S47Hap::ClockText(F->Clock()),*Did));
 return true;
}

// ---------------------------------------------------------------- landing
namespace S47HapTiers{bool WindowLine(const US47Main* M,const FVector& Feet,const FVector& Fwd,FVector& Out);} // LEAD-FELT-20261110: below
FS47Happenings::FSpot FS47Happenings::SpineLandingSpot() const
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->EventPlaces)return {};
 // A saved landing may already have a field record or a bearing at its original site.
 const FS47EventPlace* E=LeadNow.Night==6&&LeadNow.Kind==TEXT("landing")?F->EventPlaces->Find(LeadNow.Place):nullptr;
 if(!E)E=F->EventPlaces->Find(TEXT("windmill"));
 return E?FSpot{E->Id,E->Title,E->X,E->Z,true}:FSpot();
}
void FS47Happenings::LeaveLandingRing(const FSpot& Spot,int32 Night,int32 SiteSerial,double Clock)
{
 auto* F=M->Freeform.Get();
 const double A=FS47NightRhythm::Roll(F->Seed(),Night,0x4c4e4441u)*2*UE_DOUBLE_PI;
 const double X=Spot.X+FMath::Cos(A)*45,Z=Spot.Z+FMath::Sin(A)*45;
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 const int32 B=Branches();
 const double Spread=B>0?FS47Places::SpreadFor(B):40.;
 const double Err=(FS47NightRhythm::Roll(F->Seed(),Night,0x4c42455au)-.5)*Spread;
 FSite Ring;Ring.Kind=TEXT("landing");Ring.Place=Spot.Place;Ring.Title=Spot.Title;Ring.Night=Night;Ring.Serial=SiteSerial;
 Ring.X=X;Ring.Z=Z;Ring.Yaw=A;Ring.Spread=Spread;Ring.Until=Clock+S47Hap::RingLastS;
 Ring.Az=S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,X,Z)+Err);
 Sites.RemoveAll([](const FSite& Old){return Old.Kind==TEXT("landing");});
 Sites.Add(Ring);UsedPlace(Spot.Place,TEXT("landing"));
}
void FS47Happenings::LeaveRingAt(const FString& Place,const FString& Title,double RoadX,double RoadZ,int32 Night,double Clock,bool bKnown)
{
 // ROCK-LANDING-20261205: LeaveLandingRing's own site, at the spot itself (not 45 m off a place); its bearing from SARO exact
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F)return;
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 FSite Ring;Ring.Kind=TEXT("landing");Ring.Place=Place;Ring.Title=Title;Ring.Night=Night;Ring.Serial=++Serial;
 Ring.X=RoadX;Ring.Z=RoadZ;Ring.Yaw=FS47NightRhythm::Roll(F->Seed(),Night,0x524b5952u)*2*UE_DOUBLE_PI;Ring.Spread=40.;Ring.Until=Clock+S47Hap::RingLastS;
 Ring.Az=S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,RoadX,RoadZ));Ring.bKnown=bKnown;
 Sites.RemoveAll([](const FSite& Old){return Old.Kind==TEXT("landing");});
 Sites.Add(Ring);UsedPlace(Place,TEXT("landing"));
 UE_LOG(LogS47Happen,Display,TEXT("S47: a landing's ring left at %s (road %.0f, %.0f), night %d%s"),*Title,RoadX,RoadZ,Night,bKnown?TEXT(", its bearing known"):TEXT(""));
}
void FS47Happenings::LeaveRoadTracks(int32 Night,int32 SiteSerial,double Z,double Off,bool bLow)
{
 FSite Track;Track.Kind=TEXT("roadtracks");Track.Variant=bLow?TEXT("low"):TEXT("tall");Track.Title=TEXT("the highway");
 Track.Night=Night;Track.Serial=SiteSerial;Track.X=Off*6.5;Track.Z=Z;
 FVector A0,A1;
 Track.Yaw=WorldOf(Track.X,Z,A0)&&WorldOf(Track.X+Off,Z,A1)?FMath::Atan2(A1.X-A0.X,A1.Z-A0.Z):0.;
 Track.Until=Night*86400.+20*3600.;
 Sites.RemoveAll([](const FSite& Old){return Old.Kind==TEXT("roadtracks");});
 Sites.Add(Track);
}
void FS47Happenings::LeaveMissedSpineTrace(int32 Night)
{
 const TCHAR* Lead=SpineLeadOf(Night);
 auto* F=M?M->Freeform.Get():nullptr;
 if(!Lead||!F||!F->RulesLive()||F->InTutorial()||SpineLeadStarted(Night)||F->Clock()<Night*86400.+6.*3600.)return;
 // TOM-1127-22: the spine's own rows: pencilled missed at their place, the slip owed for the morning (StepSpineRows)
 if(const S47SpineWeek1::FRow* R=SpineRowOf(Night))
 {
  // Review (1 Dec): never open while it was up (held by a scenario, the big night, the mission, the week's case or another
  // happening the whole time): it lapses with no pencil and no slip, given up once.
  if(!SpineOpen.Contains(Night))
  {
   SpineMissed.Add(Night,FString());SpineSlipsRead.Add(Night);
   UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s was held by others all its hours: lapses, not missed"),Night,R->Lead?R->Lead:TEXT(""));
   M->RequestAutosave();
   return;
  }
  MissSpineRow(*R,Night);return;
 }
 if(Night==6)
 {
  const FSpot Spot=SpineLandingSpot();
  if(!Spot.bSet)return;
  LeaveLandingRing(Spot,Night,++Serial,(Night-1)*86400.+SpineLeadFrom(Night)*3600.);
  SpineMissed.Add(6,Spot.Title);
 }
 else
 {
  const FS47EventPlace* Turnoff=F->EventPlaces?F->EventPlaces->Find(TEXT("road:turnoff")):nullptr;
  if(!Turnoff)return;
  LeaveRoadTracks(Night,++Serial,Turnoff->Z,-1.,true);
  SpineMissed.Add(7,Turnoff->Title);
 }
 // Only the site is left. StepSites records an observation when the player actually finds it.
 LastDays.Add(Lead,Night);
 UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s missed; a trace remains"),Night,Lead);
 M->RequestAutosave();
}
bool FS47Happenings::BeginLanding(bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 const bool bAtSaro=M->Web->Area()==TEXT("saro");
 const bool bSpine=!bForced&&S47Hap::SpineLeadId(FS47FreeformSession::NightOf(F->Clock()))&&F->Day()==6;
 // ANYWHERE-20261108: indoors away from the array it can still come, when somebody out there can call it in (CallInLanding).
 const bool bCalled=S47Hap::ECallBy(CallNow())!=S47Hap::ECallBy::None;
 if(!bForced&&!Outdoors()&&!bAtSaro&&!bCalled){Why=TEXT("indoors, away from the array, and nothing to hear it called in on");return false;}
 // Nearer as the weeks go: past the low ground at first, then in plain sight from where the player stands.
 const FS47PlaceNeed Need=S47Hap::LandingNeed(NearK,bForced);
 FSpot S=bSpine?SpineLandingSpot():Where(TEXT("landing"),uint32(Need.All),uint32(Need.Any),uint32(Need.Not),Need.MinM,Need.MaxM,Need.FarShare,Serial);
 if(!S.bSet){Why=TEXT("no open ground for it");return false;}
 if(bSpine)
 {
  double SaroX=0,SaroZ=0,Px=0,Pz=0;
  S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
  const bool bPositionKnown=PlayerRoad(Px,Pz);
  const bool bAtYard=bPositionKnown&&FVector2D(Px-SaroX,Pz-SaroZ).SizeSquared()<=FMath::Square(150.);
  const bool bNearLanding=bPositionKnown&&Outdoors()&&FVector2D(Px-S.X,Pz-S.Z).SizeSquared()<=FMath::Square(650.);
  if(!bAtYard&&!bNearLanding){Why=TEXT("waiting at SARO or near the landing");return false;}
 }
 if(!bForced&&!MayStart(TEXT("landing"))){Why=TEXT("the rhythm says not now");return false;}
 if(!bForced&&!bSpine&&F->BigThingToday()){Why=TEXT("one big thing a night: another has played");return false;} // N1110 (pace, critic 3)
 if(!Prop(TEXT("lander"))){Why=TEXT("nothing to draw it with");return false;}
 // On open ground a little off the place's own point, never on top of a building.
 LeaveLandingRing(S,F->Day(),Serial+1,F->Clock());
 // HIVE-NEXT-20261203 (s47.hive.LandOnFresh): the Hive's fresh marks stand at this place (week 3, laid at the catch): it sets down on
 // them, the ring's middle theirs, so the marks and the landing agree (its bearing from SARO keeps the error it was given)
 {
  FString FrPlace,FrArea;FVector FrMid=FVector::ZeroVector;double FrX=0,FrZ=0;
  if(F->FarmSite&&F->FarmSite->FreshSpot(FrPlace,FrArea,FrMid)&&S47HiveMark::LandsOnFresh(S47HiveMark::LandOnFreshOn(),!S.Place.IsEmpty()&&FrPlace==S.Place,true,bForced,bSpine)
   &&S47OpenLand::RoadOf(FrArea,FrMid.X,FrMid.Z,FrX,FrZ)&&S47OpenLand::InRim(FrX,FrZ,50)&&F->FarmSite->FreshClear(S47Hap::FreshClearM)) // (open ground, nothing standing round it)
  {
   FSite& OnFresh=Sites.Last();
   double FrSaroX=0,FrSaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,FrSaroX,FrSaroZ);
   const double Turn=FS47Places::AzimuthOf(FrSaroX,FrSaroZ,FrX,FrZ)-FS47Places::AzimuthOf(FrSaroX,FrSaroZ,OnFresh.X,OnFresh.Z);
   OnFresh.X=FrX;OnFresh.Z=FrZ;OnFresh.Az=S47Hap::Bearing(OnFresh.Az+Turn);
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening landing at %s sets down on the Hive's fresh marks (%.0f, %.0f)"),*S.Place,FrX,FrZ);
  }
 }
 const FSite& Ring=Sites.Last();
 // Ten seconds of warning (StepLanding), then twenty coming down, a pulse, and out.
 Now=FActive();Now.Id=TEXT("landing");Now.Place=S.Place;Now.Title=S.Title;Now.X=Ring.X;Now.Z=Ring.Z;Now.Yaw=Ring.Az;Now.Len=S47Hap::LandingLen;Now.bForced=bForced;Now.Serial=Serial+1;Now.Clock=F->Clock();
 if(bSpine)Now.Variant=TEXT("spine_n06");
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 // LEAD-FELT-20261110: where a slip has pointed tonight it sits lit on the ground a while after (StepLanding), long enough to get there.
 if(bSpine||(!bForced&&LeadNow.bPointed&&LeadNow.Kind==TEXT("landing")&&LeadNow.Night==FS47FreeformSession::NightOf(F->Clock())&&!S.Place.IsEmpty()&&S.Place==LeadNow.Place))
 {
  Now.Len+=S47Hap::LeadSit(FVector2D::Distance(FVector2D(SaroX,SaroZ),FVector2D(Ring.X,Ring.Z)));
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening landing at the place a slip pointed to: it sits on the ground %.0f s after it comes down"),Now.Len-S47Hap::LandingLen);
 }
 // UFO-CLOSE-20261203 (s47.ufo.LandingStays): from night 15 it waits on the ground for the player (S47UfoClose::LandingStayStep), then
 // lifts straight up; its length is only the most it may wait
 if(S47UfoClose::LandingStayBegin(M,Now.Serial,bForced,bSpine)){Now.Variant=TEXT("stays");Now.Len=S47Hap::LandingLen+S47UfoClose::StayMaxSeconds+S47UfoClose::HoldGiveUp+S47UfoClose::LiftSeconds+5.;}
 return true;
}
void FS47Happenings::StepLanding(double Dt)
{
 static_cast<void>(Dt);
 FVector Ground;
 const bool bHere=WorldOf(Now.X,Now.Z,Ground);
 US47Audio* A=M->Audio.Get();
 // The warning: the crickets stop and a dog far off, then whatever runs on power falters. Nothing in the sky yet.
 if(Now.Stage==0&&Now.Age>1.5)
 {
  Now.Stage=1;
  if(Now.Variant==TEXT("spine_n06")&&M->CarRadio&&M->CarRadio->Live()&&M->CarRadio->Station==TEXT("caliche"))
   M->CarRadio->Carrier(7.);
  S47HapOmen::Forewarn(M,TEXT("happen:landing_warning"),Eye(),bHere?&Ground:nullptr,160,.5,60);
  if(A&&bHere)A->Far(TEXT("dog1"),Ground+FVector(40,2,-30),.25f,.95f);
  {FS47EventCtx Quiet;S47EventScript::Play(M,TEXT("landing_warning"),Quiet);} // N1110-5: the hum, the thought, the gear and Dale are its script's
 }
 if(Now.Stage==1&&Now.Age>6)
 {
  Now.Stage=2;
  if(Driving())M->World->Trouble.Start(ES47Trouble::Flicker,[]{FS47TroubleOpts O;O.Len=.9;return O;}());
  else if(!Outdoors()){if(A){FS47Sound O;O.Gain=.12f;O.Rate=.8f;A->Sfx(TEXT("switch"),O);A->HoldRoomTone(.2f,.15f);}ToneBack=M->T+1.6;}
  else if(M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn){M->Night->Flashlight->Flicker(.7,TEXT("cue"));ToneBack=M->T+1.2;}
 }
 // Then down slowly over twenty seconds from two hundred and fifty metres, a pulse on the ground, and out.
 // LEAD-FELT-20261110: one a slip pointed at sits lit on the ground for Len's seconds past a landing's own (Sit) before the pulse.
 const double Sit=FMath::Max(0.,Now.Len-S47Hap::LandingLen);
 const double Down=Now.Age-10.;
 const double T=FMath::Clamp(Down/20.,0.,1.);
 const double Up=FMath::Lerp(260.,5.,1.-FMath::Square(1.-T));
 const FVector At=Ground+FVector(FMath::Sin(Now.Age*.4)*6,Up,0);
 // UFO-CLOSE-20261203 (s47.ufo.LandingStays): down, one that waits is the craft's own (lamps low, waiting, holding, the lift)
 const bool bStays=Now.Variant==TEXT("stays")&&S47UfoClose::LandingStayIs(Now.Serial);
 FVector StayAt=At;bool bStayShown=false,bStayGone=false;
 if(bStays&&Down>=20)bStayGone=S47UfoClose::LandingStayStep(M,Dt,Ground,bHere,Down-20.,StayAt,bStayShown); // (its wait runs out away from it too)
 if(FProp* P=Prop(TEXT("lander")))
 {
  if(bStays&&Down>=20){PoseProp(*P,StayAt,Now.Age*.3);ShowProp(*P,bHere&&bStayShown);}
  else
  {
   PoseProp(*P,At,Now.Age*.3);
   const bool bOn=bHere&&Down>=0&&(Down<20+Sit||(Down-Sit<23.5&&FMath::Fmod(Down-Sit,.6)<.35));
   ShowProp(*P,bOn);
  }
 }
 if(bStayGone)Now.Len=FMath::Min(Now.Len,Now.Age);
 // LEAD-FELT-20261110: or from SARO's control room, out through the window the player is looking out of toward it (WindowLine).
 bool bPane=false;
 if(bHere&&Down>=0&&!Now.bSeen&&M->Player&&Seen(At,4500,38))
 {
  const FS47Cam Cam=FS47Cam::Of(M->Player);const FVector Fwd=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal();
  const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);const FVector Out=FVector(At.X-Feet.X,0,At.Z-Feet.Z).GetSafeNormal();
  FVector Through=Fwd;bPane=S47HapTiers::WindowLine(M,Feet,Fwd,Through)&&FVector::DotProduct(Through,Out)>.94;
 }
 if(bHere&&Down>=0&&!Now.bSeen&&(bPane||SeenLit(At,4500,38,LitOwn,TEXT("lander"))))
 {
  Now.bSeen=true;Noticed(TEXT("landing"),AwayFrom(At),bPane?TEXT("sight, through the window"):TEXT("sight"));
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening landing seen at %.0f m%s"),FVector::Dist(Eye(),At),bPane?TEXT(" through a SARO window"):TEXT(""));
 }
 // LEAD-FELT-20261110: sitting, it goes as the player comes up to it (S47Hap::LeadSitGone, by the tier): the pulse now, and out.
 if(!bStays&&Sit>0&&bHere&&Down>=20&&Down<20+Sit&&AwayFrom(Ground)<S47Hap::LeadSitGone(S47NightTiers::AtClockPlace(M->Freeform->Clock(),FS47FreeformSession::NightOf(M->Freeform->Clock()),M->Freeform->AwayOutdoorsNow())))
 {
  Now.Len=FMath::Min(Now.Len,Now.Age+6.);
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening landing: the player came up to it (%.0f m), it goes"),AwayFrom(Ground));
 }
 const bool bEnd=Now.Age>=Now.Len;
 // LEAD-FELT-20261110: one that sits is logged as it touches down (Stage 3), while it is still out there to be gone to; seen after
 // that, it is kept as seen at once. One that does not sit is logged at its end, as before.
 if(!bEnd&&!(Sit>0&&Down>=20&&(Now.Stage<3||Now.bSeen)))return;
 auto* F=M->Freeform.Get();
 FSite* R=nullptr;for(FSite& S:Sites)if(S.Kind==TEXT("landing")&&S.Serial==Now.Serial)R=&S;
 // At SARO the array logs it whether or not anyone is at the monitor; it is said only to one in the building.
 const bool bLogged=M->Web->Area()==TEXT("saro");
 const bool bAtMonitor=bLogged&&FS47FieldRadio::InSaroBuilding(M);
 // LOOP-3-20261109: the array's own log has it, whoever is at SARO and whether or not anyone saw it: a time from out there can be
 // set against it (FS47FreeformSession::SameMinute). LOOP-4: logged with nobody watching, its bearing is the night's one pointing-out
 // at the land, or nothing on the map when the night has had it.
 const bool bFirstLog=Now.Stage<3;
 if(bFirstLog){Now.Stage=3;if(F)F->NoteArrayMinute(Now.Clock,Now.Clock+FMath::Max(Now.Len,60.),TEXT("landing"));}
 const bool bSeenLater=!bFirstLog&&Now.bSeen&&R&&F&&!F->HasFinding(FString::Printf(TEXT("landing_seen_d%d"),R->Night));
 if(R&&(bSeenLater||(bFirstLog&&(Now.bSeen||Now.bForced||(bLogged&&!BigOwns(FS47FreeformSession::NightOf(Now.Clock))&&TakePointOut(F?F->Director.Get():nullptr,FS47FreeformSession::NightOf(Now.Clock)))))))
 {
  R->bKnown=true;
  // N1110-5: the beeps, the printer, the line on the screen and the finding are its script's (landing_seen_log when it was seen,
  // landing_logged when only the array has it); the old ones play only if the script cannot, and for a forced one nobody saw.
  bool bScripted=false;
  if(Now.bSeen||!Now.bForced)
  {
   FS47EventCtx Pulse;Pulse.Words.Add(TEXT("clock"),S47Hap::ClockText(Now.Clock));
   Pulse.Words.Add(TEXT("az"),FString::Printf(TEXT("%.0f"),R->Az));Pulse.Words.Add(TEXT("spread"),FString::Printf(TEXT("%.0f"),R->Spread));Pulse.Words.Add(TEXT("landing_night"),FString::FromInt(R->Night));
   bScripted=S47EventScript::Play(M,Now.bSeen?TEXT("landing_seen_log"):TEXT("landing_logged"),Pulse);
  }
  // Only what it means for the map: what came down was on the screen, or on the array's monitor with its beeps and the printer.
  if(!bScripted&&bAtMonitor&&!Now.bSeen&&M->Audio)
  {
   for(int32 K=0;K<4;++K)M->Audio->Beep(1320.f,.06f,.05f,.18f*K,TEXT("square"));
   FS47Sound P;P.At=FVector(-4,1,2);P.Gain=.3f;P.When=.9f;const FS47Play Line=M->Audio->Sfx(TEXT("printer"),P);
   if(Line&&M->Audio->Ctx.IsValid())Line.Src->Stop(M->Audio->Ctx->CurrentTime()+3.);
  }
  if(!bScripted&&M->UI&&(Now.bSeen||bAtMonitor))M->UI->Toast(Now.bSeen?FString::Printf(TEXT("Bearing on your map (%s)."),*S47Keys::MapSaid()):FString::Printf(TEXT("ARRAY / A bearing logged, on your map (%s)."),*S47Keys::MapSaid()),5);
  if(bScripted){}
  else if(Now.bSeen||Now.bForced)F->RecordEvidence(FString::Printf(TEXT("landing_seen_d%d"),R->Night),FString::Printf(TEXT("At %s lights came down out on the land, about %.0f degrees from SARO, give or take %.0f, and went out on the ground."),*S47Hap::ClockText(Now.Clock),R->Az,R->Spread));
  else F->RecordEvidence(FString::Printf(TEXT("landing_logged_d%d"),R->Night),FString::Printf(TEXT("At %s the array logged something low on the horizon coming down, about %.0f degrees from SARO, give or take %.0f."),*S47Hap::ClockText(Now.Clock),R->Az,R->Spread));
  if(Now.bSeen)Deed(TEXT("You watched the lights come down."));
 }
 // ANYWHERE-20261108: down where nobody saw it and the array did not point it out: somebody out on the land did, and calls it in now,
 // while it is fresh (or, sitting, while it is still out there). Not heard tonight: talked of the next evening as before (StepSites).
 if(bFirstLog&&R&&!R->bKnown&&!Now.bSeen&&!Now.bForced)CallInLanding(*R);
 // (Called in counts as kept only once it was heard, CallHeard.)
 if(bEnd)EndEvent(Now.bSeen||bLogged||(R&&R->bHeard));
}
bool FS47Happenings::CallInLanding(FSite& R)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||R.Kind!=TEXT("landing"))return false;
 const S47Hap::ECallBy By=S47Hap::ECallBy(CallNow());
 if(By==S47Hap::ECallBy::None)return false;
 const FString Named=Spoken(R.Title);
 // A stranger's own words on the CB; on foot, Dale passes the gist on over the walkie (Tip, CB-WALKIE-20261108). Its bearing goes on
 // the map, and it is noticed, only once it is really heard (CallHeard); let go unheard, it is talked of the next evening (StepSites).
 Tip({FString::Printf(TEXT("Breaker one-nine. Anybody else just see that? Lights came down slow out toward %s and went out on the ground."),*Named),
  TEXT("I'm not driving out there to look. Somebody ought to.")},FS47NightRhythm::Roll(F->Seed(),R.Night,0x4c43414cu)<.5f?TEXT("man"):TEXT("old"),
  FString::Printf(TEXT("A driver on nineteen says he just saw lights come down out toward %s. Nobody has gone to look."),*Named),HeardHook(R.Serial),
  FS47Predecessor::WillAsk(M,FS47Predecessor::AskAt(M,TEXT("landing"),R.Place,true,R.X,R.Z)));
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening landing at %s called in %s"),*R.Place,By==S47Hap::ECallBy::Cb?TEXT("on the CB"):TEXT("through Dale on the walkie"));
 return true;
}
uint8 FS47Happenings::CallNow() const
{
 return uint8(S47Hap::CallBy(CanHearCb(),M&&M->FieldRadio.IsValid()&&M->FieldRadio->HearsDaleNow()));
}
bool FS47Happenings::CallMarks(FSite& S,bool bFresh,bool bPin,const FVector2D& Saro,float Roll,double Wide)
{
 if(S.bFound||S.bDone)return false;
 // Heard only after its night: a ring is heard of (no rumour of it again) but nothing goes on the map; a driver is long gone.
 if(!bFresh){if(S.Kind==TEXT("truck"))S.bDone=true;else S.bHeard=true;return false;}
 const bool bWas=S.bHeard;S.bHeard=true;
 // A stuck driver's truck is on the map by being heard of (SiteView).
 if(S.Kind!=TEXT("landing"))return !bWas;
 if(!bPin||S.bKnown)return false;
 // Where he saw it from is not where it is: wide, and not on the true line.
 S.Spread=FMath::Max(S.Spread,Wide);
 S.Az=S47Hap::Bearing(FS47Places::AzimuthOf(Saro.X,Saro.Y,S.X,S.Z)+CallOffset(Roll,S.Spread));
 S.bKnown=true;
 return true;
}
double FS47Happenings::CallOffset(float Roll,double Spread)
{
 // Within half the spread either way, never on the true line: at least CallMinOff degrees off it.
 const double Half=FMath::Max(Spread*.5,CallMinOff);
 const double R=FMath::Clamp(double(Roll),0.,1.)*2.-1.;
 return (R<0?-1.:1.)*FMath::Lerp(CallMinOff,Half,FMath::Abs(R));
}
TFunction<void()> FS47Happenings::HeardHook(int32 Ser)
{
 const uint32 Gen=CallGen;
 // The self-test has no game to outlive it; in a game, the session is looked up when the call is heard, and one from an earlier
 // session (a Continue, a new game: serials begin again) is let go by its generation.
 if(!M)return [this,Ser,Gen]{CallHeard(Ser,Gen);};
 const TWeakObjectPtr<US47Main> WeakMain=M;
 return [WeakMain,Ser,Gen]{if(WeakMain.IsValid()&&WeakMain->Freeform&&WeakMain->Freeform->Happenings)WeakMain->Freeform->Happenings->CallHeard(Ser,Gen);};
}
void FS47Happenings::PostCall(FSite&& Site,const TFunction<void(TFunction<void()>)>& Send)
{
 const int32 Ser=Site.Serial;
 Sites.Add(MoveTemp(Site));
 CallsDue.Add(Ser,Paced+CallWaitS);
 if(Send)Send(HeardHook(Ser));
}
bool FS47Happenings::CallLapsed(const FSite& S,const double* Due,double PacedNow)
{
 return S.Kind==TEXT("truck")&&!S.bHeard&&!S.bDone&&!S.bFound&&(!Due||*Due<PacedNow);
}
void FS47Happenings::StepCalls()
{
 // A stuck driver whose call was never heard (let go while Dale was busy, or lost to a Continue: held calls are not saved) is let go
 // too, so that he neither waits unseen nor keeps the next one from calling.
 // (And a call whose site is gone, a newer ring in its place: nothing left to wait for.)
 for(auto It=CallsDue.CreateIterator();It;++It){const int32 Ser=It.Key();if(!Sites.ContainsByPredicate([Ser](const FSite& X){return X.Serial==Ser;}))It.RemoveCurrent();}
 for(FSite& S:Sites)if(CallLapsed(S,CallsDue.Find(S.Serial),Paced))
 {
  S.bDone=true;CallsDue.Remove(S.Serial);
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening cb_stranded at %s: the call was never heard, the driver is let go"),*S.Place);
 }
}
void FS47Happenings::CallHeard(int32 Ser,uint32 Gen)
{
 if(Gen!=CallGen){UE_LOG(LogS47Happen,Display,TEXT("S47: happening call %d heard from an earlier session: let go"),Ser);return;}
 CallsDue.Remove(Ser);
 FSite* S=nullptr;for(FSite& X:Sites)if(X.Serial==Ser&&(X.Kind==TEXT("landing")||X.Kind==TEXT("truck")))S=&X;
 if(!S){UE_LOG(LogS47Happen,Display,TEXT("S47: happening call %d heard, but no site has that serial"),Ser);return;}
 if(S->bHeard||S->bFound||S->bDone)return;
 auto* F=M?M->Freeform.Get():nullptr;
 const bool bLanding=S->Kind==TEXT("landing");
 double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
 // Without a game (the self-test): only the marks.
 if(!F){CallMarks(*S,true,true,FVector2D(SaroX,SaroZ),.75f,CallSpread);return;}
 // Heard after the night it was about (held past the morning): heard of, never on the new night's map or count.
 const bool bFresh=S->Night==F->Day();
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 const bool bAtSaro=M->Web&&M->Web->Area()==TEXT("saro");
 // LOOP-4: at SARO a landing's bearing on the map is the night's one pointing-out at the land; with none left it is only heard.
 const bool bPin=bFresh&&CallPins(bLanding,bAtSaro,bLanding&&bAtSaro&&!S->bKnown&&!BigOwns(Night)&&TakePointOut(F->Director.Get(),Night));
 // PHOTO-LOOP-20261122 (s47.photo.NarrowAfterMiss): after two trips out that brought nothing back, a landing called in is a step narrower,
 // never under S47PhotoLoop::CallFloor (DECISIONS, ANYWHERE: at least 15 either way); spent once it is on the map that narrow
 const bool bNarrow=bLanding&&F->Places&&F->Places->NarrowDue();
 const double Wide=bNarrow?S47PhotoLoop::Narrower(CallSpread,S47PhotoLoop::CallFloor):CallSpread;
 const bool bMapped=CallMarks(*S,bFresh,bPin,FVector2D(SaroX,SaroZ),FS47NightRhythm::Roll(F->Seed(),S->Night,0x43414c4cu^uint32(Ser)),Wide);
 const bool bTighter=bMapped&&bNarrow&&S->Spread<CallSpread-.5;
 if(bTighter)F->Places->NarrowSpent(TEXT("a landing called in"));
 if(bFresh)Noticed(bLanding?TEXT("landing"):TEXT("cb_stranded"),1e6,TEXT("the radio"),Ser);
 if(bMapped)Say((bLanding?FString::Printf(TEXT("On your map: the way he said it came down (%s)."),*S47Keys::MapSaid()):FString::Printf(TEXT("On your map: where the driver said he is (%s)."),*S47Keys::MapSaid()))+(bTighter?S47PhotoLoop::NarrowSaid():FString()),3,5);
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening %s at %s: the call was heard%s"),bLanding?TEXT("landing"):TEXT("cb_stranded"),*S->Place,!bFresh?TEXT(" after its night: nothing on the map"):bMapped?TEXT(", on the map"):TEXT(", nothing on the map (the night's pointing-out is spent)"));
 M->RequestAutosave();
}
void FS47Happenings::UseSite(const FString& Kind)
{
 FSite* S=SiteOf(Kind);if(!S||!M->UI||!M->Freeform)return;
 auto* F=M->Freeform.Get();
 TArray<S47Kit::FW> PanelRows;FString Title;
 // TOM-1127-22 (s47.spine.Weeks24): a spine row's site not looked at by its dawn: what is left of it, no record and no lead.
 if(S->MissedAt>=0&&S47SpineWeek1::WeeksOn())for(const TPair<int32,FString>& Miss:SpineMissed)
 {
  const S47SpineWeek1::FRow* R=S47SpineWeek1::RowOf(Miss.Key);
  if(!R||!R->Gone||Kind!=S47Hap::SiteKindOf(R->Happening)||S->Night<Miss.Key||S->Night>Miss.Key+1)continue;
  PanelRows.Add(S47Kit::Text(R->Gone));
  Deed(FString::Printf(TEXT("You went out to %s after the night had gone."),*S->Title));
  UE_LOG(LogS47Happen,Display,TEXT("S47: spine night %d: %s looked at after it was missed"),Miss.Key,*Kind);
  M->UI->Open(S47Kit::Shell(M->UI,Kind==TEXT("carcass")?TEXT("DEAD COW"):TEXT("TOO LATE"),S47Kit::Col(PanelRows),760));
  return;
 }
 const bool bFirst=!S->bFound;S->bFound=true;
 if(Kind==TEXT("landing"))
 {
  Title=TEXT("SCORCHED GROUND");
  PanelRows.Add(S47Kit::Text(TEXT("A ring of scorched ground about nine yards across, the caliche baked pale under the black. Four marks are pressed into it, square-sided, each deeper on the north side. Inside the ring the beetles lie dead on their backs and the creosote is brown on the side that faces the middle. Outside it nothing is touched.")));
  if(GeigerBuilt())PanelRows.Add(S47Kit::Text(TEXT("COUNTER / It climbs from the edge of the ring and pegs in the middle.")));
  const FString Key=FString::Printf(TEXT("lights_trace_landing_d%d"),S->Night);
  if(!F->HasFinding(Key))F->RecordEvidence(Key,FString::Printf(TEXT("A scorched ring with four marks pressed into it out by %s, dead insects and burnt brush inside it and nothing touched outside."),*S->Title));
  if(F->NightLog && F->Clock() >= FS47NightLog::DuskOf(3) && F->Clock() < FS47NightLog::SixOf(3))
  {
   const FString Check = F->NightLog->DayThreeReceiverCheck();
   if(!Check.IsEmpty()) PanelRows.Add(S47Kit::Text(Check));
  }
  // Found: its bearing from SARO is exact now, and on the map.
  {double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);S->Az=S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,S->X,S->Z));S->Spread=4;S->bKnown=true;}
  Deed(FString::Printf(TEXT("You found the scorched ring out by %s."),*S->Title));
 }
 else if(Kind==TEXT("rv"))
 {
  Title=TEXT("THE CAMPER");
  // Somebody is in it, and will not come out (the empty-car motif belongs to the rig on the CB and the district wagon).
  FString Page=TEXT("An old camper a long way from any road, every light on and a generator running under it. You knock. The blind in the door moves an inch and drops back. A man's voice, polite and tired, says he is fine, thank you, and would you please go away. A sharp chemical smell comes out of the vent, like a school lab shut up for the summer. On the dash, a short-brimmed hat. Tire tracks come in across the flat; none go out.");
  if(bFirst&&F->Places)
  {
   const FString Next=F->Places->NextUnknown(F->Day()+S->Serial);
   if(const FS47Places::FDef* D=Next.IsEmpty()?nullptr:FS47Places::Def(Next))
   {
    F->Places->Hear(Next);
    Page+=FString::Printf(TEXT(" Under the wiper, a page torn from a notebook: penciled bearings in a small, careful hand, one place circled: %s. It is on your map."),D->Title);
   }
  }
  PanelRows.Add(S47Kit::Text(Page));
  const FString Key=FString::Printf(TEXT("rv_d%d"),S->Night);
  if(!F->HasFinding(Key))F->RecordEvidence(Key,FString::Printf(TEXT("A camper stood out by %s with every light on and a generator running. A man inside would not open the door and asked me to go. A chemical smell from the vent. Tracks in, none out."),*S->Title));
  Deed(TEXT("You knocked on the door of the camper with every light on."));
 }
 else if(Kind==TEXT("carcass"))
 {
  Title=TEXT("DEAD COW");
  PanelRows.Add(S47Kit::Text(TEXT("A cow on her side in a ring of flattened grass. One ear is gone, and an eye, and a strip of hide along the jaw. The edges are smooth, almost sealed. There is no blood on the ground. No tracks come in and none go out, not even hers. The flies have left her alone.")));
  if(GeigerBuilt())PanelRows.Add(S47Kit::Text(TEXT("COUNTER / A little over background beside her, and in the ring.")));
  const FString Key=FString::Printf(TEXT("carcass_d%d"),S->Night);
  if(!F->HasFinding(Key))F->RecordEvidence(Key,FString::Printf(TEXT("A dead cow out by %s in a ring of flattened grass: clean cuts, no blood, no tracks in or out."),*S->Title));
  Deed(FString::Printf(TEXT("You found the dead cow out by %s."),*S->Title));
 }
 else if(Kind==TEXT("missing"))
 {
  if(S->bDone)return;
  Title=TEXT("BLUE PICKUP");
  // Not another empty car with the keys in it: a flat, a jack, and a man who walked. The ordinary answer can be the true one.
  PanelRows.Add(S47Kit::Text(TEXT("His pickup, nosed into the bank of the wash, the left front tire flat and the jack still under the bumper. The cab is shut and cold. His hat on the dash. A cane is gone from the rack behind the seat. His boot prints, one dragging, go off down the bottom of the wash toward the county road.")));
  const FString Key=FString::Printf(TEXT("missing_d%d"),S->Night);
  if(!F->HasFinding(Key))F->RecordEvidence(Key,FString::Printf(TEXT("The missing man's pickup out by %s: nosed into the wash with a flat, the jack under it, his prints going off down the wash toward the county road."),*S->Title));
  Deed(TEXT("You found the missing man's pickup."));
  // Called in at the next CB or the station's phone (StepReport): the county is looking for him.
  if(S->Variant!=TEXT("reported")){S->Variant=TEXT("noted");PanelRows.Add(S47Kit::Small(TEXT("You take down the plate. The county wants to hear of it: a CB or the station's phone.")));}
 }
 else if(Kind==TEXT("truck"))
 {
  if(S->bDone)return;
  if(S->Variant==TEXT("real"))
  {
   Title=TEXT("STUCK RIG");
   F->SpendTime(30*60.);const int32 Paid=F->EarnSide(15,TEXT("stuck rig"));
   FString Lead=TEXT("says the CB has been strange out this way lately, and will not say how.");
   if(F->Places)
   {
    const FString Next=F->Places->NextUnknown(F->Day()+S->Serial*3);
    if(const FS47Places::FDef* D=Next.IsEmpty()?nullptr:FS47Places::Def(Next)){F->Places->Hear(Next);Lead=FString::Printf(TEXT("says he saw a light sitting out by %s a few nights back. He did not go and look. It is on your map."),D->Title);}
   }
   PanelRows.Add(S47Kit::Text(TEXT("He has been at it with a tire iron. Between the two of you, his jack and a board off the trailer, it comes out in half an hour. ")+S47HapPay::RigPaid(Paid)+Lead));
   F->RecordEvidence(FString::Printf(TEXT("cb_helped_d%d"),S->Night),S47HapPay::RigFound(Paid,S->Title));
   Deed(TEXT("You dug a man's rig out of the sand."));
   S->bDone=true;
  }
  else if(S->Variant==TEXT("empty"))
  {
   Title=TEXT("EMPTY RIG");
   PanelRows.Add(S47Kit::Text(TEXT("The rig is down to the axles with the engine idling, the cab light on and the CB set to nineteen, hissing. His jacket over the seat, a cigarette burned down to the filter in the ashtray. Nobody. His boot prints go out to the fence and along it a way, and then there is only the fence.")));
   F->RecordEvidence(FString::Printf(TEXT("cb_empty_d%d"),S->Night),FString::Printf(TEXT("The driver who called for help by %s was not with his rig. Engine idling, the CB on, his prints going out along the fence and no further."),*S->Title));
   Deed(TEXT("You looked in the cab of an empty rig."));
  }
  else
  {
   Title=TEXT("NO RIG");
   PanelRows.Add(S47Kit::Text(TEXT("There is no rig. No tire tracks, no boot prints. On a fence post at head height a CB handset hangs by its coiled cord, the end of it wound around the wire. The handset is warm.")));
   F->RecordEvidence(FString::Printf(TEXT("cb_wrong_d%d"),S->Night),FString::Printf(TEXT("Nobody by %s, where the call said. No rig, no tracks: a CB handset hanging on a fence post by its cord, still warm."),*S->Title));
   Deed(TEXT("You found a handset hanging on a fence post."));
   S->bDone=true;
  }
 }
 if(PanelRows.IsEmpty())return;
 PanelRows.Add(S47Kit::Small(bFirst?TEXT("Kept as a field record."):TEXT("Already in your field records.")));
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening site %s (%s) looked at%s"),*Kind,*S->Variant,bFirst?TEXT(", first time"):TEXT(""));
 M->UI->Open(S47Kit::Shell(M->UI,Title,S47Kit::Col(PanelRows),760));
 M->RequestAutosave();
}

// ---------------------------------------------------------------- hitchhiker
bool FS47Happenings::BeginHitcher(bool bForced,FString& Why)
{
 double X=0,Z=0,TruckSpeed=0;
 if(!OnHighway(X,Z,TruckSpeed)){Why=TEXT("not on the highway");return false;}
 if(!bForced&&FMath::Abs(TruckSpeed)<8){Why=TEXT("not at speed");return false;}
 if(!S47Hap::Exists(S47Hap::HitcherModel)){Why=TEXT("no figure for her in this build");return false;}
 if(!bForced&&!MayStart(TEXT("hitchhiker"))){Why=TEXT("the rhythm says not now");return false;}
 const FS47DriveController* D=M->World->CabDrive();
 const FVector Fwd(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));
 const double Dir=Fwd.Z<0?-1.:1.; // road-local z runs south: north-bound is -z
 Now=FActive();Now.Id=TEXT("hitchhiker");Now.bForced=bForced;Now.bDanger=true;Now.Serial=Serial+1;Now.Clock=M->Freeform->Clock();
 // On the right-hand shoulder, a long way ahead, facing the truck.
 Now.X=-Dir*5.2;Now.Z=Z+Dir*(bForced?110.:170.);Now.Yaw=Dir<0?0.:UE_DOUBLE_PI;
 Now.Len=240;
 if(!Prop(TEXT("hitcher"))){Now=FActive();Why=TEXT("no figure for her in this area");return false;}
 return true;
}
void FS47Happenings::StepHitcher(double Dt)
{
 auto* F=M->Freeform.Get();
 FVector Her;const bool bHere=WorldOf(Now.X,Now.Z,Her);
 FProp* P=Prop(TEXT("hitcher"));
 const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr;
 const FVector Truck=D?D->Pos:M->Player->Pos;
 const double Away=bHere?FVector2D::Distance(FVector2D(Her.X,Her.Z),FVector2D(Truck.X,Truck.Z)):1e9;
 const FVector Fwd=D?FVector(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading)):FVector(0,0,-1);
 const double Ahead=bHere?FVector::DotProduct(Her-Truck,Fwd):0;
 // Nothing is said on the screen: she is there in the lights, beside you through the window, or not.
 const auto Finish=[&](const FString& Page,const FString& Did)
 {
  F->RecordEvidence(FString::Printf(TEXT("hitcher_d%d"),F->Day()),Page);
  Deed(Did);
  if(M->Audio){FS47Sound S;S.Gain=.25f;S.Rate=.6f;S.Lp=900;M->Audio->Sfx(TEXT("doorCreak1"),S);}
  EndEvent(true);
 };
 // Met: seen standing there in the truck's lights (not only looked toward in the dark), or stopped for.
 if(!Now.bMet&&(Now.Stage>=1||(bHere&&Away<230&&SeenLit(Her+FVector(0,1.6,0),240,28,LitGround,TEXT("hitcher")))))MeetDanger();
 // Beside the player in the cab: low in the passenger seat, as much of her as shows through the glass, looking ahead.
 const auto InSeat=[&]
 {
  FS47Truck* T=M->World->CabTruck();if(!P||!T)return false;
  PoseProp(*P,T->LocalToWorld(FVector(.42,-.24,.2)),T->Rotation.Y+UE_DOUBLE_PI);ShowProp(*P,true);return true;
 };
 switch(Now.Stage)
 {
 case 0: // standing by the road, her hand out
  if(P){PoseProp(*P,Her,Now.Yaw);ShowProp(*P,bHere);}
  if(D&&Away<20&&FMath::Abs(D->Speed)<1.5)
  {
   Now.Stage=1;Now.Age=0;
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening hitchhiker: the truck stopped for her"));
  }
  else if(D&&Ahead<-22&&Away<120)
  {
   // Passed without stopping: in the mirror a moment, and then not.
   Now.Stage=4;Now.Age=0;
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening hitchhiker: passed"));
  }
  else if(Now.Age>Now.Len||(!Driving()&&Now.Age>30))EndEvent(false);
  break;
 case 1: // the truck stopped beside her: she turns to the cab and looks in
  if(P){const FVector To=Truck-Her;PoseProp(*P,Her,FMath::Atan2(To.X,To.Z));ShowProp(*P,bHere);}
  if(Now.Age>7||Now.bSeen)
  {
   Now.Stage=2;Now.Age=0;
   // The passenger door, the seat taking her weight, and there she is beside you.
   if(M->Audio){FS47Sound S;S.Gain=.4f;S.At=Truck+FVector(1,1,0);M->Audio->Sfx(TEXT("doorMetal"),S);FS47Sound Seat=S;Seat.Gain=.18f;Seat.Rate=.7f;Seat.When=.9f;Seat.Lp=700;M->Audio->Sfx(TEXT("thudSoft"),Seat);}
   if(!InSeat()&&P)ShowProp(*P,false);
   Now.At=Truck;
   // While she sits there, getting out is getting out under it.
   Now.Watch=Now.Age+45;Now.Title=TEXT("the highway");
  }
  else if(D&&FMath::Abs(D->Speed)>4&&Away>25){Now.Stage=4;Now.Age=0;}
  break;
 case 2: // beside you, until a moment you do not see: the engine dies, and the seat is empty
  if(!InSeat()&&P)ShowProp(*P,false);
  if(Now.Stage==2&&((D&&FVector2D::Distance(FVector2D(Truck.X,Truck.Z),FVector2D(Now.At.X,Now.At.Z))>320)||Now.Age>45))
  {
   // The price of stopping for her: the engine dies, and by the dash clock twenty minutes have gone that nobody drove.
   if(P)ShowProp(*P,false);
   F->SpendTime(20*60.);
   if(D){FS47TroubleOpts O;O.bKey=true;M->World->Trouble.Start(ES47Trouble::Stall,O);}
   Finish(FString::Printf(TEXT("At %s a woman by the highway thumbed a ride and never said a word. She got in. Farther on the engine quit, the seat beside me was empty with the lock still down, and the dash clock was twenty minutes on."),*S47Hap::ClockText(Now.Clock)),TEXT("You stopped for the woman by the road."));
  }
  break;
 case 4: // gone in the mirror
  // ANCHOR-ROAD-20261203 (S47RoadAnchors, road:rearview): from night 8, with the Jeep's mirrors live, she stays there turned to the truck
  // while she is in its mirrors, until the driver has looked at her in one (or at most 20 s), then is gone as before.
  if(S47RoadAnchors::StepRearview(M,Dt,Now.Serial,Now.bForced,bHere,Her))Now.Age=FMath::Min(Now.Age,S47RoadAnchors::MirrorHoldAge);
  if(P){PoseProp(*P,Her,Now.Yaw+(Now.Age>.4?UE_DOUBLE_PI:0.));ShowProp(*P,bHere&&Now.Age<1.3);}
  if(Now.Age>2.2)
  {
   // Once more, further on, on the same shoulder: then not again.
   double Rx=0,Rz=0;
   if(!Now.bDone&&D&&RoadOfWorld(D->Pos,Rx,Rz))
   {
    const double Dir=Fwd.Z<0?-1.:1.;
    Now.bDone=true;Now.Stage=0;Now.Age=0;Now.Len=50;Now.X=-Dir*5.;Now.Z=Rz+Dir*150.;
    UE_LOG(LogS47Happen,Display,TEXT("S47: happening hitchhiker: on the shoulder ahead again"));
    break;
   }
   Finish(FString::Printf(TEXT("At %s a woman stood by the highway with her hand out%s. I did not stop. In the mirror, a moment later, the shoulder was empty: flat ground both sides, no brush, no ditch."),*S47Hap::ClockText(Now.Clock),Now.bDone?TEXT(", and further on there she was again"):TEXT("")),TEXT("You drove past the woman by the road."));
  }
  break;
 case 7: case 8: // out of the truck while she sat in it (StepWatch): the light came down over the player, or she is simply not there
  if(P)ShowProp(*P,false);
  Finish(FString::Printf(TEXT("At %s a woman by the highway thumbed a ride and never said a word. She got in. When I got out of the truck the seat was empty%s."),*S47Hap::ClockText(Now.Clock),Now.Stage==8?TEXT(", and there was a light over me"):TEXT("")),TEXT("You got out of the truck while she sat beside you."));
  break;
 default:EndEvent(false);break;
 }
 static_cast<void>(Dt);
}
void FS47Happenings::UseHitcher()
{
 if(Now.Id!=TEXT("hitchhiker")||Now.Stage>1)return;
 if(M->UI)M->UI->Toast(TEXT("She does not answer."),3);
 Now.bSeen=true;
}

// ---------------------------------------------------------------- stranded_rv
bool FS47Happenings::BeginRv(bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 if(const FSite* Old=SiteOf(TEXT("rv"))){Why=FString::Printf(TEXT("the camper from night %d is still out there"),Old->Night);return false;}
 if(const int32* LastRv=LastDays.Find(TEXT("stranded_rv"));!bForced&&LastRv&&*LastRv>F->Day()-6){Why=TEXT("too soon after the last one");return false;}
 using S47Hap::Bit;
 const double MinM=bForced?0:FMath::Max(250.,600.*NearK);
 FSpot S=Where(TEXT("stranded_rv"),Bit(ES47PlaceTrait::Far),Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Wash),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::People)|Bit(ES47PlaceTrait::Indoors),MinM,0,1.f,Serial);
 if(!S.bSet)S=Where(TEXT("stranded_rv"),0,Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Wash),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::Indoors),MinM,0,1.f,Serial+5);
 if(!S.bSet){Why=TEXT("nowhere far out enough");return false;}
 if(!bForced&&!MayStart(TEXT("stranded_rv"))){Why=TEXT("the rhythm says not now");return false;}
 const double A=FS47NightRhythm::Roll(F->Seed(),F->Day(),0x52565941u)*2*UE_DOUBLE_PI;
 FSite R;R.Kind=TEXT("rv");R.Place=S.Place;R.Title=S.Title;R.Night=F->Day();R.Serial=Serial+1;R.X=S.X+FMath::Cos(A)*35;R.Z=S.Z+FMath::Sin(A)*35;R.Yaw=A;
 R.Until=F->Clock()+2*86400.;
 Sites.Add(R);UsedPlace(S.Place,TEXT("stranded_rv"));
 if(CanHearCb()&&Now.Id.IsEmpty())
 {
  Sites.Last().bHeard=true;
  Cb({FString::Printf(TEXT("Breaker one-nine. Who's camping way out past %s? Every light burning, plain as day from the blacktop. Party I wasn't asked to, I guess."),*Spoken(S.Title))},TEXT("old"),false);
 }
 return true;
}

// ---------------------------------------------------------------- humor
bool FS47Happenings::BeginHumor(const FString& Variant,bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 const int32 Night=FS47FreeformSession::NightOf(F->Clock());
 if(!bForced&&!S47HumorLate::Allowed(Night)){Why=TEXT("not in weeks two to four");return false;} // HUMOR-LATE-20261203
 if(!bForced&&Night-HumorNight<7){Why=TEXT("once a week at most");return false;}
 if(!bForced&&F->Director&&F->Director->DangerTonight()>0){Why=TEXT("not on a night with a danger");return false;}
 if(!bForced&&MetTotal<=0&&F->TimesTaken()<=0){Why=TEXT("nothing real has come yet");return false;}
 // The small man at the pump comes last, once two of the others have been seen.
 int32 Others=0;for(const FString& H:HumorSeen)Others+=H!=TEXT("pump")?1:0;
 const bool bPumpYet=bForced||Others>=2;
 // Where: the diner's lot, the motel's pool, the pump in Caliche, or ahead on the highway.
 FString Kind=Variant;
 double Px=0,Pz=0;const bool bPlayer=PlayerRoad(Px,Pz);
 // The place of that name in the catalogue and how far the player is from it (a very long way: none).
 const auto Near=[&](const TCHAR* Region,const TCHAR* IdPart,double Within,FSpot& Out)
 {
  if(!F->EventPlaces||!bPlayer)return false;
  for(const FS47EventPlace& E:F->EventPlaces->All())
  {
   if(!(E.Region==Region||(IdPart&&E.Id.Contains(IdPart))))continue;
   if(FVector2D::Distance(FVector2D(E.X,E.Z),FVector2D(Px,Pz))>Within&&Within>0)continue;
   Out.Place=E.Id;Out.Title=E.Title;Out.X=E.X;Out.Z=E.Z;Out.bSet=true;return true;
  }
  return false;
 };
 FSpot S;double Hx=0,Hz=0,TruckSpeed=0;const bool bRoad=OnHighway(Hx,Hz,TruckSpeed);
 const double Reach=bForced?0:120;
 if(Kind.IsEmpty())
 {
  if(bRoad&&FMath::Abs(TruckSpeed)>8)Kind=TEXT("crossing");
  else
  {
   // On foot outside, at whichever of the three is nearest: the diner and the pump are sixty metres apart.
   if(!Outdoors()||Driving()){Why=TEXT("not outside on foot");return false;}
   const TCHAR* const Kinds[]={TEXT("car"),TEXT("singer"),TEXT("pump")};
   const TCHAR* const Regions[]={TEXT("diner"),TEXT("motel"),TEXT("__none")};
   const TCHAR* const IdParts[]={TEXT("diner"),TEXT("motel"),TEXT("gas")};
   double Best=1e9;
   for(int32 I=0;I<3;++I)
   {
    if(I==2&&!bPumpYet)continue;
    if(!bForced&&S47M1::Reach()&&!HumorHourFits(Kinds[I],HourOfNight(F->Clock())))continue; // M1-REACH: the evening is the singer's and the car's
    FSpot Try;if(!Near(Regions[I],IdParts[I],Reach,Try))continue;
    const double Gap=FVector2D::Distance(FVector2D(Try.X,Try.Z),FVector2D(Px,Pz));
    if(Gap<Best){Best=Gap;S=Try;Kind=Kinds[I];}
   }
   if(Kind.IsEmpty()){Why=TEXT("not at the diner, the motel, the pump or on the highway");return false;}
  }
 }
 else if(Kind==TEXT("crossing")){if(!bRoad){Why=TEXT("not on the highway");return false;}}
 else
 {
  // F10 names the kind and stands the player where it is wanted: the place, when the catalogue has it, is only for its name.
  const bool bThere=Kind==TEXT("car")?Near(TEXT("diner"),TEXT("diner"),Reach,S):Kind==TEXT("singer")?Near(TEXT("motel"),TEXT("motel"),Reach,S):Kind==TEXT("pump")?Near(TEXT("__none"),TEXT("gas"),Reach,S):false;
  if(Kind!=TEXT("car")&&Kind!=TEXT("singer")&&Kind!=TEXT("pump")){Why=TEXT("car, singer, crossing or pump");return false;}
  if(!bThere&&!bForced){Why=FString::Printf(TEXT("not near the place for %s"),*Kind);return false;}
 }
 // M1-REACH-20261121 (audit gap 6): its hour by kind, and never in the evening of a night that has its danger coming (humour holds a danger back).
 if(!bForced&&S47M1::Reach())
 {
  const double Hn=HourOfNight(F->Clock());
  if(!HumorHourFits(Kind,Hn)){Why=TEXT("not at this hour for it");return false;}
  if(Hn<29.&&(DangerAt>0||(F->Director&&F->Director->DangerTonight()>0))){Why=TEXT("the night has its danger coming");return false;}
 }
 const TCHAR* PropKind=Kind==TEXT("car")?TEXT("car"):Kind==TEXT("singer")?TEXT("singer"):Kind==TEXT("crossing")?TEXT("hairy"):TEXT("zet");
 if(!Prop(PropKind)){Why=FString::Printf(TEXT("the model for %s is missing, so it skips itself"),*Kind);UE_LOG(LogS47Happen,Display,TEXT("S47: happening humor %s skipped: no model"),*Kind);return false;}
 if(!bForced&&!MayStart(TEXT("humor"))){Why=TEXT("the rhythm says not now");return false;}
 Now=FActive();Now.Id=TEXT("humor");Now.Variant=Kind;Now.bForced=bForced;Now.Place=S.Place;Now.Title=S.Title;Now.Serial=Serial+1;Now.Clock=F->Clock();
 if(Kind==TEXT("crossing"))
 {
  const FS47DriveController* D=M->World->CabDrive();
  const FVector Fwd(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));
  const double Dir=Fwd.Z<0?-1.:1.;
  Now.X=Hx;Now.Z=Hz+Dir*75;Now.Len=9;Now.Yaw=Dir;
 }
 else
 {
  // Out in front of the place, where it can be seen from the lot.
  const double A=FS47NightRhythm::Roll(F->Seed(),Night,0x48554d41u)*2*UE_DOUBLE_PI;
  Now.X=S.X+FMath::Cos(A)*(Kind==TEXT("pump")?3.:8.);Now.Z=S.Z+FMath::Sin(A)*(Kind==TEXT("pump")?3.:8.);Now.Yaw=A;
  Now.Len=20*60; // of the night's clock (StepHumor), not of the player's seconds
  if(bForced&&bPlayer&&M->Player){Now.X=Px-FMath::Sin(M->Player->Yaw)*(Kind==TEXT("car")?9.:5.);Now.Z=Pz-FMath::Cos(M->Player->Yaw)*(Kind==TEXT("car")?9.:5.);}
 }
 HumorNight=Night;
 if(!bForced&&!HumorSeen.Contains(Kind))HumorSeen.Add(Kind);
 UsedPlace(S.Place,TEXT("humor"));
 // Nothing is said: the car idles where it stands, the singer is heard from the lot (SiteSounds), the small man stands in the
 // station's lights.
 if(Kind==TEXT("car")){FVector At;if(M->Audio&&WorldOf(Now.X,Now.Z,At)){FS47Sound O;O.Gain=.18f;O.At=At;O.bLoop=true;M->Audio->LoopSfx(TEXT("hapEngine"),TEXT("engineIdle"),O);}}
 return true;
}
void FS47Happenings::StepHumor(double Dt)
{
 static_cast<void>(Dt);
 auto* F=M->Freeform.Get();
 FVector At;const bool bHere=WorldOf(Now.X,Now.Z,At);
 const TCHAR* Kind=Now.Variant==TEXT("car")?TEXT("car"):Now.Variant==TEXT("singer")?TEXT("singer"):Now.Variant==TEXT("crossing")?TEXT("hairy"):TEXT("zet");
 FProp* P=Prop(Kind);
 if(Now.Variant==TEXT("crossing"))
 {
  // From the right-hand side to the left in the lights, a stop in the middle to look, and on into the dark.
  const double Side=-Now.Yaw; // the right-hand shoulder, as for the woman
  const double T=Now.Age<2.2?Now.Age/2.2*.5:Now.Age<3.6?.5:FMath::Min(1.,.5+(Now.Age-3.6)/2.2*.5);
  FVector Stride;WorldOf(FMath::Lerp(Side*9.,-Side*9.,T),Now.Z,Stride);
  const double Facing=Now.Age>=2.2&&Now.Age<3.6?(Now.Yaw<0?0.:UE_DOUBLE_PI):(Side>0?-UE_DOUBLE_PI/2:UE_DOUBLE_PI/2);
  if(P){PoseProp(*P,Stride,Facing);ShowProp(*P,bHere&&Now.Age<6.2);}
  if(Now.Stage==0&&Now.Age>6.4)
  {
   Now.Stage=1;
   F->RecordEvidence(FString::Printf(TEXT("humor_crossing_d%d"),F->Day()),FString::Printf(TEXT("At %s something tall and hairy crossed the highway in the headlights, stopped in the middle to look at the truck, and went on, a little faster."),*S47Hap::ClockText(Now.Clock)));
   Deed(TEXT("You slowed for something crossing the road."),false);
  }
  if(Now.Age>=Now.Len)EndEvent(true);
  return;
 }
 if(P)
 {
  double Facing=Now.Yaw;
  if(Now.Variant!=TEXT("car")&&bHere){const FVector To=M->Player->Pos-At;Facing=FMath::Atan2(To.X,To.Z);}
  PoseProp(*P,At,Facing);ShowProp(*P,bHere);
 }
 const double Away=bHere?FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z)):1e9;
 if(Now.Stage==0&&Away<12&&bHere)Now.Stage=1;
 // Gone once the player has had their look and gone off, or twenty minutes of the night on; never in front of them.
 const bool bOver=F->Clock()-Now.Clock>Now.Len;
 if((Now.Stage>=1&&Away>130)||(bOver&&(Away>130||!Seen(At,160,40))))EndEvent(Now.Stage>=2);
}
void FS47Happenings::UseHumor()
{
 if(Now.Id!=TEXT("humor")||!M->UI)return;
 auto* F=M->Freeform.Get();
 const bool bFirst=Now.Stage<2;Now.Stage=2;
 TArray<S47Kit::FW> PanelRows;FString Title;
 if(Now.Variant==TEXT("car"))
 {
  Title=TEXT("PINK CONVERTIBLE");
  PanelRows.Add(S47Kit::Text(TEXT("Top down, engine running, the radio on low to something with a lot of horns. On the seat, a diner napkin with BACK IN FIVE, DON'T TOUCH THE RADIO on it in lipstick. The keys hang from a ring shaped like a guitar. Fuzzy dice.")));
  if(bFirst)F->RecordEvidence(FString::Printf(TEXT("humor_car_d%d"),F->Day()),FString::Printf(TEXT("At %s a pink convertible sat outside the diner, top down, engine running, a note on the seat in lipstick: back in five."),*S47Hap::ClockText(F->Clock())));
  Deed(TEXT("You looked into the pink car at the diner."),false);
 }
 else if(Now.Variant==TEXT("singer"))
 {
  Title=TEXT("BY THE POOL");
  PanelRows.Add(S47Kit::Text(TEXT("A big man in a white suit with a high collar and dark glasses, at night, by a pool with no water in it. He sings to the deep end, slowly, and waves when he sees you. He says the pool sounds better empty. He thanks you for listening and presses five dollars on you before you can say no.")));
  if(bFirst){F->Earn(5);F->RecordEvidence(FString::Printf(TEXT("humor_singer_d%d"),F->Day()),FString::Printf(TEXT("At %s a man in a white suit and dark glasses sang to the empty motel pool, waved, and gave me five dollars for listening."),*S47Hap::ClockText(F->Clock())));}
  Deed(TEXT("You listened to the man singing at the empty pool."),false);
 }
 else if(Now.Variant==TEXT("pump"))
 {
  Title=TEXT("AT THE PUMP");
  PanelRows.Add(S47Kit::Text(TEXT("He is very polite. He would like to buy some water, please, if you have any. He holds out a ten-dollar bill so new it squeaks.")));
  const TWeakPtr<uint8> Guard=Life;
  const auto Done=[this,Guard](bool bSold)
  {
   if(!Guard.IsValid()||!M||!M->Freeform||!M->UI)return;
   auto* S=M->Freeform.Get();
   if(bSold&&S->Consume(TEXT("water")))S->Earn(10);else bSold=false;
   M->UI->Close(true);
   M->UI->Toast(bSold?TEXT("He thanks you, tips his hat, and walks off behind the station with the can."):TEXT("He tips his hat anyway and walks off behind the station."),6);
   S->RecordEvidence(FString::Printf(TEXT("humor_pump_d%d"),S->Day()),FString::Printf(TEXT("At %s a small gray man in a short-sleeved shirt and a hat wanted to buy water at the pump%s. He walked off behind the station."),*S47Hap::ClockText(S->Clock()),bSold?TEXT(", and paid ten dollars for a can"):TEXT("")));
   Deed(bSold?TEXT("You sold the small man at the pump a can of water."):TEXT("You told the small man at the pump you had no water."),false);
   if(Now.Id==TEXT("humor"))EndEvent(true);
  };
  PanelRows.Add(S47Kit::Button(TEXT("Sell him a can of water ($10)"),[Done]{Done(true);},true,TAttribute<bool>::CreateLambda([this,Guard]{return Guard.IsValid()&&M&&M->Freeform&&M->Freeform->InventoryCount(TEXT("water"))>0;})));
  PanelRows.Add(S47Kit::Button(TEXT("Tell him you have none"),[Done]{Done(false);}));
 }
 if(PanelRows.IsEmpty())return;
 UE_LOG(LogS47Happen,Display,TEXT("S47: happening humor %s looked at"),*Now.Variant);
 M->UI->Open(S47Kit::Shell(M->UI,Title,S47Kit::Col(PanelRows),720));
 M->RequestAutosave();
}

// ---------------------------------------------------------------- figure_near: on foot, something that comes nearer
// Tom's critics, 8 November: M1 had no danger for a player on foot. Out in the dark in their hours, from the second week: a figure
// on the open ground, dead still. Seen (in the lamp, the day or against the sky), it is not there; the next time it stands nearer,
// off to one side, then close behind. Then a light comes down over where it stood, and whoever is still out there under it is taken
// (S47Taken, as under the light over the truck). The truck, a roof, or a hard run away is the way out, and it is kept as such.
// Stages: 0 far, 1 gone, 2 nearer, 3 gone, 4 close, 5 the light coming, 6 the light down, 7 it went up, 8 taken, 9 got away.
bool FS47Happenings::BeginFigure(const FString& Variant,bool bForced,FString& Why)
{
 auto* F=M->Freeform.Get();
 if(!bForced&&(Driving()||!Outdoors())){Why=TEXT("not out on foot");return false;}
 if(!S47Hap::Exists(S47RoadGlimpse::ShadePath())){Why=TEXT("no figure for it in this build");return false;}
 if(!bForced&&!MayStart(TEXT("figure_near"))){Why=TEXT("the rhythm says not now");return false;}
 // Tom's Nordic or Cosmic some nights, when this build has them; the shade otherwise (S47RoadGlimpse::FigureFor, the seed's).
 // F10's Variant: one of them, or shade (F10-NORDIC-COSMIC-20261109).
 // CRYPTID-QUIET-20261203 (s47.cryptid.Quiet, TOTAL-PAKKE 8 item 5): out in the county it is the Shadow Man's body (the shade, black;
 // never the humor's brown one), unless F10 asks for one by name.
 const FString Body=S47Cryptid::NearIsShade(Variant)?FString():S47RoadGlimpse::FigureFor(F->Seed(),FS47FreeformSession::NightOf(F->Clock()),0x46494731u,[](const TCHAR* Path){return S47Hap::Exists(Path);},Variant);
 if(!Prop(S47Hap::ShadeKind(Body))||!Prop(TEXT("lander"))){Why=TEXT("nothing to draw it with");return false;}
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const FVector Fwd=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal(),Side(-Fwd.Z,0,Fwd.X);
 // Off to one side of where the player looks, a long way out; nearer in the last weeks.
 const double Far=bForced?60:FMath::Clamp(170.*NearK,95.,170.);
 const double Off=(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x46494731u)<.5f?-1.:1.)*.6;
 FVector At=Feet+(Fwd*FMath::Cos(Off)+Side*FMath::Sin(Off))*Far;double X=0,Z=0;
 if(!RoadOfWorld(At,X,Z)||!WorldOf(X,Z,At)){Why=TEXT("no ground there");return false;}
 Now=FActive();Now.Id=TEXT("figure_near");Now.Variant=Body;Now.bDanger=true;Now.bForced=bForced;Now.Serial=Serial+1;Now.Clock=F->Clock();
 Now.At=At;Now.X=X;Now.Z=Z;Now.Dir=Feet;Now.Len=300;Now.Yaw=0;
 Now.Title=TEXT("the open ground");
 if(F->EventPlaces)if(const FS47EventPlace* P=F->EventPlaces->Nearest(500)){Now.Place=P->Id;Now.Title=FString::Printf(TEXT("the open ground near %s"),*P->Title);}
 FigureSeen.Reset();FigureSeenFor=0;FigureStageSeen=-1;
 // Before anything shows: the crickets stop.
 S47HapOmen::Forewarn(M,TEXT("happen:figure_near"),Eye(),&Now.At,0,.6,45);
 UsedPlace(Now.Place,TEXT("figure_near"));
 {FS47EventCtx Follow;S47EventScript::Play(M,TEXT("figure_near"),Follow);} // N1110-5: the hum and the thought are its script's
 return true;
}
void FS47Happenings::StepFigure(double Dt)
{
 auto* F=M->Freeform.Get();
 US47Audio* A=M->Audio.Get();
 const FString Shade=S47Hap::ShadeKind(Now.Variant);
 FProp* P=Prop(Shade);FProp* Light=Prop(TEXT("lander"));
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const FVector Fwd=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal(),Side(-Fwd.Z,0,Fwd.X);
 const bool bOut=!Driving()&&Outdoors();
 const double Away=AwayFrom(Now.At);
 // Kept only when the player met it: what was seen, in order, or the steps when nothing was; then how it ended.
 const auto Record=[&](const FString& End)
 {
  if(!Now.bMet&&FigureSeen.IsEmpty())return;
  // N1110-5: kept by its script (figure_near_end), with the sentences built here; the old line only if the script cannot play
  const FString Said=FigureSeen.IsEmpty()?FString(TEXT("I saw nothing. There were steps in the gravel, and then one close behind me.")):FString::Join(FigureSeen,TEXT(" "));
  const FString Ending=End.IsEmpty()?FString():TEXT(" ")+End;
  FS47EventCtx Kept;Kept.Words.Add(TEXT("clock"),S47Hap::ClockText(Now.Clock));Kept.Words.Add(TEXT("place"),Now.Title);Kept.Words.Add(TEXT("seen"),Said);Kept.Words.Add(TEXT("end"),Ending);
  if(!S47EventScript::Play(M,TEXT("figure_near_end"),Kept))
   F->RecordEvidence(FString::Printf(TEXT("figure_near_d%d"),F->Day()),FString::Printf(TEXT("At %s, out on %s: %s%s"),*S47Hap::ClockText(Now.Clock),*Now.Title,*Said,*Ending));
 };
 const auto Over=[&](bool bGot,const FString& End)
 {
  // PHOTO-SNEAK-20261130 (4, s47.photo.SecondLook): seen, and gone without taking anyone, it stands once more a little later, off to
  // another side (StepFigureBack), once a night, while the player is still out on foot.
  if(FS47Glimpses::SecondLook()&&Now.Stage!=8&&Now.Stage!=10&&!FigureSeen.IsEmpty()&&bOut)
  {
   const int32 BackNight=FS47FreeformSession::NightOf(F->Clock());
   if(FS47Glimpses::SecondLookFree(BackNight))
   {
    FS47Glimpses::SpendSecondLook(BackNight); // (one second look a night, shared with the glimpse and the small ones)
    FigureBackNight=BackNight;FigureBackClock=F->Clock();
    FigureBackAt=Paced+FS47Glimpses::SecondLookFrom+double(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x46494734u))*(FS47Glimpses::SecondLookTo-FS47Glimpses::SecondLookFrom);
    FigureBackFrom=FVector(Now.At.X-Feet.X,0,Now.At.Z-Feet.Z).GetSafeNormal();
    FigureBackBody=Now.Variant;FigureBackTitle=Now.Title;FigureBackPlace=Now.Place;
    UE_LOG(LogS47Happen,Display,TEXT("S47: happening figure_near: a second look due in %.0f s of the night's pace"),FigureBackAt-Paced);
   }
  }
  if(P)ShowProp(*P,false);if(Light)ShowProp(*Light,false);
  if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(0,TEXT("figure"));
  Record(End);
  if(bGot)Deed(TEXT("You got away from something out in the dark."));
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening figure_near: %s, %.0f m from where it stood"),bGot?TEXT("got away"):TEXT("over"),Away);
  EndEvent(true);
 };
 // PHOTO-SNEAK-20261130 (4): the second look (BeginFigureBack). It stands once, off to another side; seen for its while, lit, come
 // at, or left there long enough, it is gone for good: no steps, no light, no taking, and no record of its own.
 if(Now.Stage==10)
 {
  constexpr double BackStandS=40;
  const bool bBackLampOn=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
  if(P){const FVector To=Feet-Now.At;PoseProp(*P,Now.At,FMath::Atan2(To.X,To.Z));ShowProp(*P,bOut);}
  const bool bBackLamp=bOut&&bBackLampOn&&Seen(Now.At+FVector(0,1,0),400,7);
  const bool bBackSeen=bOut&&SeenLit(Now.At+FVector(0,1.6,0),340,30,LitGround|LitSky,*Shade);
  FigureSeenFor=bBackSeen||bBackLamp?FigureSeenFor+Dt:FMath::Max(0.,FigureSeenFor-Dt*.5);
  if(bBackSeen&&FigureStageSeen!=10)
  {
   FigureStageSeen=10;
   Noticed(TEXT("figure_near"),Away,TEXT("sight"));
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening figure_near: the second look seen, %.0f m off to the %s"),Away,*DirectionFrom(Feet,Now.At));
  }
  const double BackLook=S47Sneak::FigureLookFor(M->Player?M->Player->Sneak():0.,bBackLampOn,S47Sneak::StareOn());
  if(!bOut||FigureSeenFor>BackLook||(bBackLamp&&FigureSeenFor>.2)||Now.Age-Now.Yaw>BackStandS||Away<14)
  {
   if(P)ShowProp(*P,false);
   if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(0,TEXT("figure"));
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening figure_near: the second look over (%s), %.0f m from the player"),
    !bOut?TEXT("the player off foot"):FigureSeenFor>BackLook||bBackLamp?TEXT("looked at"):Away<14?TEXT("come at"):TEXT("its while up"),Away);
   EndEvent(FigureStageSeen==10);
  }
  return;
 }
 // Out of it: into the truck, under a roof, or a long way from where it began. What the player did is the end of it.
 if(Now.Stage<6&&(!bOut||FVector2D::Distance(FVector2D(Feet.X,Feet.Z),FVector2D(Now.Dir.X,Now.Dir.Z))>320))
 {
  Now.Stage=9;
  Over(Now.bMet,Driving()?TEXT("I got into the truck and did not look back."):!Outdoors()?TEXT("I got under a roof and shut the door."):TEXT("I walked away fast and kept walking."));
  return;
 }
 if(Now.Age>Now.Len){Over(false,FString());return;}
 // SNEAK-20261108 (13 November): keep low with the lamp off and it loses the player for longer, so each wait before it stands
 // nearer runs at a visit's pace (S47Sneak::FigureWait): about twice as long, never forever (all its waits still end well inside
 // Now.Len). Moving the stage's start on keeps Age-Yaw the hunt's own clock, so a save keeps it. Looking at it still brings it nearer.
 if(Now.Stage<=4)Now.Yaw+=S47Sneak::FigureShift(Dt,M->Player?M->Player->Sneak():0.,M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn);
 const auto Stand=[&](double Dist,double FromForward)
 {
  // Out of the view, at an angle from where the player looks now: they have to turn to find it.
  const FVector Dir=Fwd*FMath::Cos(FromForward)+Side*FMath::Sin(FromForward);
  FVector At=Feet+Dir*Dist;double X=0,Z=0;
  if(!RoadOfWorld(At,X,Z)||!WorldOf(X,Z,At))return false;
  Now.At=At;Now.X=X;Now.Z=Z;return true;
 };
 const bool bStanding=Now.Stage==0||Now.Stage==2||Now.Stage==4;
 if(P){const FVector To=Feet-Now.At;PoseProp(*P,Now.At,FMath::Atan2(To.X,To.Z));ShowProp(*P,bStanding);}
 if(bStanding)
 {
  // The lamp turned on it, or seen in fact: a moment, and it is not there. Nearer each time, so it comes the sooner.
  const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn&&Seen(Now.At+FVector(0,1,0),400,7);
  const bool bSeen=SeenLit(Now.At+FVector(0,1.6,0),340,30,LitGround|LitSky,*Shade);
  FigureSeenFor=S47Glance::HoldLook(FigureSeenFor,bSeen||bLamp?FigureSeenFor+Dt:FMath::Max(0.,FigureSeenFor-Dt*.5),FS47Glance::Taking()); // GLANCE-20261130: the game's look is not the player's
  // PHOTO-SNEAK-20261130 (2, s47.sneak.Stare): crouched with the lamp off it stands 2 s of being seen (0.6 s otherwise)
  const double LookFor=S47Sneak::FigureLookFor(M->Player?M->Player->Sneak():0.,M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn,S47Sneak::StareOn());
  // EVIDENCE-DOSSIER slice 2: the shining one seen with no lamp on it: by its own light, its file's LAMP
  // (REVIEW 14 Nov: seen for a moment, as the silver one's is, not on a single frame at up to 340 m)
  if(bSeen&&!bLamp&&FigureSeenFor>.6&&Now.Variant==TEXT("cosmic"))F->TagEvidence(FString::Printf(TEXT("figure_ownlight_d%d"),F->Day()),S47Dossier::EKind::Shining,S47Dossier::EType::Lamp);
  if(bSeen&&FigureStageSeen!=Now.Stage)
  {
   // What was there, where and how far: raw, in the order it came.
   FigureStageSeen=Now.Stage;
   // GLANCE-20261130 (TOM-1127-21, s47.cam.Glance): first caught at the edge of the view: the view is taken to it (taught the first
   // times; later a small pulse only). Held there, it is gone the sooner, as being looked at always made it.
   if(FigureSeen.IsEmpty())FS47Glance::Of(M).Request(Now.At+FVector(0,1.4,0),ES47GlanceKind::Figure,TEXT("figure_near first seen"));
   const FString Way=DirectionFrom(Feet,Now.At);
   FigureSeen.Add(FigureSeen.IsEmpty()?FString::Printf(TEXT("a figure stood to the %s, about %.0f metres off, dead still."),*Way,Away):FString::Printf(TEXT("Then it stood to the %s, about %.0f metres off."),*Way,Away));
   Noticed(TEXT("figure_near"),Away,TEXT("sight"));
   MeetDanger();
  }
  if(Now.Stage==4&&M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(.75,TEXT("figure"));
  const double Wait=Now.Stage==0?45:Now.Stage==2?35:7;
  if(FigureSeenFor>LookFor||(bLamp&&FigureSeenFor>.2)||Now.Age-Now.Yaw>Wait||Away<(Now.Stage==4?6:14))
  {
   // EVIDENCE-DOSSIER slice 2: the silver one gone because it was looked at, or the lamp put on it: its file's LAMP
   if(Now.Variant==TEXT("nordic")&&(FigureSeenFor>LookFor||(bLamp&&FigureSeenFor>.2)))F->TagEvidence(FString::Printf(TEXT("figure_gone_d%d"),F->Day()),S47Dossier::EKind::Silver,S47Dossier::EType::Lamp);
   FigureSeenFor=0;
   if(Now.Stage==4)
   {
    // The light: high over where it stood, coming down. A few seconds to be somewhere else.
    Now.Stage=5;Now.Yaw=Now.Age;
    if(A){if(A->Night)A->Night->Hush(30,.02,.2,3.);A->Boom(.25f);}
    if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->FlickerOut(1.2);
    {FS47EventCtx Down;Down.Points.Add(TEXT("figure"),Now.At+FVector(0,1.4,0));S47EventScript::Play(M,TEXT("figure_near_light"),Down);} // N1110-5: the hum, the gear and the thought
    UE_LOG(LogS47Happen,Display,TEXT("S47: happening figure_near: the light comes down, %.0f m from the player"),Away);
   }
   else{++Now.Stage;Now.Yaw=Now.Age;}
  }
  return;
 }
 if(Now.Stage==1||Now.Stage==3)
 {
  // Gone a while, then nearer: steps in the gravel off to one side first, then one step close behind.
  if(Now.Age-Now.Yaw<(Now.Stage==1?9:6))return;
  const double Dist=Now.Stage==1?FMath::Clamp(70.*NearK+30.,45.,70.):22.;
  const double Angle=Now.Stage==1?(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x46494732u)<.5f?-1.:1.)*1.9:UE_DOUBLE_PI*(.9+.2*FS47NightRhythm::Roll(F->Seed(),F->Day(),0x46494733u));
  if(!Stand(Dist,Angle))
  {
   if(Now.Stage==1)Over(false,FString());else{Now.Stage=9;Over(Now.bMet,TEXT("There was nothing behind me when I turned."));}
   return;
  }
  ++Now.Stage;Now.Yaw=Now.Age;
  // ALIEN-VOICES-20261118 (CE-3): close behind, it says something that is almost a voice, before the player has turned
  if(Now.Stage==4)S47AlienVoice::Moment(M->Audio,ES47Appearance::Contact,Now.At+FVector(0,1.6,0),.8);
  // N1110-5: the steps (and, close behind and after 02:00, the view turning to it) are its script's; the old steps only if it cannot play
  bool bScripted=false;
  {
   FS47EventCtx Step;Step.Points.Add(TEXT("figure"),Now.At+FVector(0,1.4,0));
   // DARK-OUT-20261117: the view is taken from the full tier where the player is (out in the county from 00, 23, 22 or dark by week)
   Step.bNoSnap=!Now.bForced&&!S47NightTiers::AllowsAt(ES47Allowed::Full,S47Hap::HourOf(F->Clock()),FS47FreeformSession::NightOf(F->Clock()),F->AwayOutdoorsNow());
   bScripted=S47EventScript::Play(M,Now.Stage==2?TEXT("figure_near_steps"):TEXT("figure_near_close"),Step);
  }
  if(A&&!bScripted)
  {
   const int32 Steps=Now.Stage==2?3:1;
   for(int32 K=0;K<Steps;++K){FS47Sound O;O.At=Now.At+FVector(0,.1,0);O.Gain=Now.Stage==2?.35f:.5f;O.When=.55f*K;O.Lp=2400;A->Sfx(FString::Printf(TEXT("stepGravel%d"),(K+Now.Stage)%5),O);}
  }
  // Close behind, and heard: it has come for the player, the night's danger met (counted now, the rest after it, stress).
  if(Now.Stage==4)MeetDanger();
  return;
 }
 if(Now.Stage==5||Now.Stage==6)
 {
  // The light over where it stood, coming down from a hundred metres in six seconds, and standing there a few more.
  const double T=FMath::Clamp((Now.Age-Now.Yaw)/6.,0.,1.);
  if(Light){PoseProp(*Light,Now.At+FVector(0,FMath::Lerp(110.,14.,T),0),Now.Age*.2);ShowProp(*Light,true);}
  if(P)ShowProp(*P,false);
  if(Now.Stage==5&&T>=1)
  {
   // Still out on foot under it: it watches, and the player is taken (StepWatch). Far enough off already: got away.
   if(bOut&&Away<75){Now.Stage=6;Now.Watch=Now.Age+4;}
   else{Now.Stage=9;Over(true,TEXT("A light came down where it had stood. I was a long way off by then."));return;}
  }
  if(Now.Stage==6&&Now.Age>Now.Watch){Now.Stage=9;Over(true,TEXT("A light came down where it had stood. I was out from under it."));}
  return;
 }
 // Taken (8) or the rules would not have it and it went up (7): over.
 if(Now.Stage==7||Now.Stage==8)Over(false,Now.Stage==8?TEXT("A light came down over me."):TEXT("A light came down where it stood, and went up again."));
}

// PHOTO-SNEAK-20261130 (4, s47.photo.SecondLook): the figure's second look, when it is due and the night's rules still have the ground
// for it as they had for the first (on foot out of doors, nothing else on the ground, no scenario or week's case holding the night, the
// hour's tier at least a glimpse). It waits for its minute; past that it is let go.
void FS47Happenings::StepFigureBack()
{
 if(FigureBackAt<0)return;
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!M->Player||!FS47Glimpses::SecondLook()){FigureBackAt=-1;return;}
 bool bLapsed=false;
 const bool bDue=FS47Glimpses::BackDue(Paced,FigureBackAt,F->Clock(),FigureBackClock,FS47FreeformSession::NightOf(F->Clock()),FigureBackNight,bLapsed);
 if(bLapsed){UE_LOG(LogS47Happen,Display,TEXT("S47: happening figure_near: the second look let go (its time went by)"));FigureBackAt=-1;return;}
 if(!bDue||!F->RulesLive()||F->InTutorial())return;
 // PHOTO-SNEAK-20261130 (review): the rhythm's say (its rest, tiers, CROSSTALK's promise and ScenarioHolds, MayStart), the ground,
 // the player on foot, the week's case and the big night (tonight's, on or due) as well as the hour's tier
 const bool bBig=BigLive()||BigNight==FigureBackNight||BigWakes(FigureBackNight);
 // INTEG-FIX-20261201: nor while tonight's spine row is open or still to come (its lead, its written row, night 16's sabotage), nor in
 // night 30's finale window (S47Tension::FinaleSilent: from 23:00 to dawn while the leaving is to come or under way)
 const int32 Tonight=FS47FreeformSession::NightOf(F->Clock());
 const bool bSpine=(SpineLeadOf(Tonight)&&!SpineLeadStarted(Tonight))||!SpineRowText(F->Clock()).IsEmpty()||(F->Attention.IsValid()&&F->Attention->SpineSabPending(Tonight));
 const bool bFinaleOver=M->SkyVisitors&&M->SkyVisitors->AgendaLeftNight()==Tonight&&!M->SkyVisitors->FormationData().bActive;
 const bool bFinale=S47Tension::FinaleSilent(S47Tension::FinaleOn(),S47AlienAgenda::LeaveShowOn(),Tonight,bFinaleOver,NightHour(F->Clock()));
 const bool bHeld=ScenarioHolds()||FS47WeekCase::HoldsFarm(M)||FS47WeekCasePost::HoldsPlace(M)||bSpine||bFinale;
 const bool bTier=S47NightTiers::AllowsAt(ES47Allowed::Glimpse,S47Hap::HourOf(F->Clock()),FigureBackNight,F->AwayOutdoorsNow());
 const bool bGroundFree=Now.Id.IsEmpty(),bOnFoot=!Driving()&&Outdoors();
 // (the rhythm asked last, only when all else would have it: it is asked every frame while the look waits)
 if(!FS47Glimpses::BackMay(true,bGroundFree,bOnFoot,bHeld,bBig,bTier)||!FS47Glimpses::BackMay(MayStart(TEXT("figure_near")),bGroundFree,bOnFoot,bHeld,bBig,bTier))return;
 BeginFigureBack();
}
bool FS47Happenings::BeginFigureBack()
{
 auto* F=M->Freeform.Get();
 if(!Prop(S47Hap::ShadeKind(FigureBackBody)))return false;
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 FVector From=FigureBackFrom;
 if(From.IsNearlyZero()){const FS47Cam Cam=FS47Cam::Of(M->Player);From=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal();}
 // Another side: 110 to 150 degrees round from where it went, 45 to 60 m off (nearer than it first stood, never at arm's length).
 const double TurnDeg=110.+40.*double(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x46494735u));
 const double Hand=FS47NightRhythm::Roll(F->Seed(),F->Day(),0x46494736u)<.5f?-1.:1.;
 const double Dist=45.+15.*double(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x46494737u));
 for(const double Way:{Hand,-Hand})
 {
  FVector Stand=Feet+From.RotateAngleAxis(TurnDeg*Way,FVector(0,1,0))*Dist;double X=0,Z=0;
  if(!RoadOfWorld(Stand,X,Z)||!WorldOf(X,Z,Stand))continue;
  ++Serial;
  // (not the night's danger: no light and no taking come of it, MeetDanger and HoldsTaking pass it by, EndEvent counts no unmet one)
  Now=FActive();Now.Id=TEXT("figure_near");Now.Variant=FigureBackBody;Now.bDanger=false;Now.Serial=Serial;Now.Clock=F->Clock();
  Now.At=Stand;Now.X=X;Now.Z=Z;Now.Dir=Feet;Now.Len=120;Now.Yaw=0;Now.Stage=10;
  Now.Title=FigureBackTitle.IsEmpty()?FString(TEXT("the open ground")):FigureBackTitle;Now.Place=FigureBackPlace;
  FigureSeen.Reset();FigureSeenFor=0;FigureStageSeen=-1;FigureBackAt=-1;
  S47HapOmen::Forewarn(M,TEXT("happen:figure_near"),Eye(),&Now.At,0,.6,45);
  UE_LOG(LogS47Happen,Display,TEXT("S47: happening figure_near: the second look, %.0f m off to the %s, %.0f degrees round from where it went"),Dist,*DirectionFrom(Feet,Stand),TurnDeg);
  return true;
 }
 return false;
}

// SHADE-SHOTS-20261203 (-S47ShadeShots=<dir>, S47ShadeShotsTest.cpp): the body stood and turned as StepFigure stands it, for its pictures.
bool FS47Happenings::DevShadeAt(const FVector& Foot,const FVector& Face,bool bOld,FString& OutMesh,double& OutHeightM)
{
 OutMesh.Reset();OutHeightM=0;
 FString ShotsDir;
 if(!FParse::Value(FCommandLine::Get(),TEXT("S47ShadeShots="),ShotsDir)||!M||!IsValid(M->Web.Get()))return false;
 const FString Want=bOld?FString(TEXT("glimpse_shadow")):FString(TEXT("shade")),Other=bOld?FString(TEXT("shade")):FString(TEXT("glimpse_shadow"));
 FProp* P=Prop(Want);if(!P)return false;
 if(FProp* O=FindProp(Other))ShowProp(*O,false);
 const FVector To=Face-Foot;
 PoseProp(*P,Foot,FMath::Atan2(To.X,To.Z)); // (as StepFigure turns it to the player: its front to them)
 ShowProp(*P,true);
 FBox Box(ForceInit);
 for(const FProp::FPart& Pt:P->Parts)if(UStaticMeshComponent* C=Pt.C.Get())
 {
  C->UpdateBounds();Box+=C->Bounds.GetBox();
  if(OutMesh.IsEmpty()&&C->GetStaticMesh())OutMesh=C->GetStaticMesh()->GetPathName();
 }
 OutHeightM=Box.IsValid?Box.GetSize().Z/100.:0.;
 return P->bShown;
}
void FS47Happenings::DevShadeHide()
{
 for(const TCHAR* K:{TEXT("shade"),TEXT("glimpse_shadow")})if(FProp* P=FindProp(FString(K)))ShowProp(*P,false);
}

// ---------------------------------------------------------------- the rest of NATTHENDELSER-31
// 2 dogs, 6 a phone in an empty building, 10 a carcass, 12 a lit window in an empty house, 14 a figure on the rise, 15 the cinema,
// 16 room 6, 17 Caliche's lights, 18 the array's burst, 19 the caller on 1420, 20 the warm hood, 21 tracks round the truck,
// 22 animals running, 24 a light over the truck (a danger), 25 a dust devil, 26 the missing man. Each leaves a record or a lead.
namespace S47HapTiers
{
 // TIERS-20261109: the moment holds a glimpse but not yet a full meeting (S47NightTiers, on the night the clock belongs to).
 // DARK-OUT-20261117: bAway, out in the county (FS47FreeformSession::AwayOutdoorsNow): the county's tiers.
 bool GlimpseOnly(double Clock,bool bAway){return S47NightTiers::AtClockPlace(Clock,FS47FreeformSession::NightOf(Clock),bAway)==ES47Allowed::Glimpse;}
 // How near the player comes before a glimpse on the horizon is gone (a full night's figure waits until 90 m).
 constexpr double GlimpseGoneAt=130.;
 // CHAIN-5B-20261109 (SAMMENFLETTING, dead time at SARO): the way out through the nearest of the control room's windows (the peeker's,
 // FS47Glimpses::SaroWindowSpots), for one standing in the room and looking toward it, within forty degrees. False anywhere else.
 // N1110: as WindowLine, and where that window is (its spot on the floor plan, FS47Glimpses::SaroWindowSpots).
 bool WindowSpot(const US47Main* M,const FVector& Feet,const FVector& Fwd,FVector& Out,FVector2D& Pane)
 {
  if(!M||!M->Web||!M->Player||!FS47FieldRadio::InSaroBuilding(M)||!M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos))return false;
  double Nearest=1e9;
  for(const FVector2D& Spot:FS47Glimpses::SaroWindowSpots())
  {
   const FVector To(Spot.X-Feet.X,0,Spot.Y-Feet.Z);const double D=To.Size();
   if(D<.3||D>=Nearest||FVector::DotProduct(To/D,Fwd)<.766)continue;
   Nearest=D;Out=To/D;Pane=Spot;
  }
  return Nearest<1e9;
 }
 bool WindowLine(const US47Main* M,const FVector& Feet,const FVector& Fwd,FVector& Out){FVector2D Pane;return WindowSpot(M,Feet,Fwd,Out,Pane);}
}
bool FS47Happenings::BeginMore(const FString& Id,const FString& Variant,bool bForced,FString& Why)
{
 using namespace S47HapTiers;
 static_cast<void>(Variant);
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const FVector Fwd=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal(),Side(-Fwd.Z,0,Fwd.X);
 const bool bDrive=Driving(),bOut=Outdoors()&&!bDrive,bIn=!Outdoors()&&!bDrive;
 const FString Area=M->Web->Area();
 const auto No=[&Why](const TCHAR* Text){Why=Text;return false;};
 const auto Arm=[&](const TCHAR* Kind,double Len)
 {
  Now=FActive();Now.Id=Kind;Now.Len=Len;Now.bForced=bForced;Now.Serial=Serial+1;Now.Clock=Clock;
 };
 // The catalogue's place nearest the player with these traits, in this area: false when none is within reach.
 const auto Near=[&](ES47PlaceTrait Need,double Within,FString& Place,FString& Title,FVector& At)
 {
  if(!F->EventPlaces)return false;
  const FS47EventPlace* P=F->EventPlaces->Nearest(Within,Need);
  if(!P||!F->EventPlaces->EntryNow(P->Id,At))return false;
  Place=P->Id;Title=P->Title;return true;
 };
 const auto Ask=[&](const TCHAR* Kind){return bForced||MayStart(Kind);};
 using S47Hap::Bit;
 if(Id==TEXT("dogs_hush"))
 {
  if(!bOut&&!bForced)return No(TEXT("not outside"));
  FString Place,Title;FVector At;
  if(!Near(ES47PlaceTrait::Farm,450,Place,Title,At)&&!Near(ES47PlaceTrait::Town,450,Place,Title,At))
  {
   if(!bForced)return No(TEXT("no farm or town within earshot"));
   At=Feet+Fwd*200;Title=TEXT("the dark");
  }
  if(!Ask(TEXT("dogs_hush")))return No(TEXT("the rhythm says not now"));
  Arm(TEXT("dogs_hush"),10);Now.At=At;Now.Place=Place;Now.Title=Title;
  return true;
 }
 if(Id==TEXT("phone_empty"))
 {
  if(bDrive&&!bForced)return No(TEXT("in the truck"));
  FString Place,Title;FVector At;
  if(!Near(ES47PlaceTrait::Phone|ES47PlaceTrait::Town,bForced?2000:140,Place,Title,At))
  {
   if(!bForced)return No(TEXT("no phone in an empty building near"));
   At=Feet+Fwd*6;Title=TEXT("the building");
  }
  if(!Ask(TEXT("phone_empty")))return No(TEXT("the rhythm says not now"));
  if(!Prop(TEXT("phone")))return No(TEXT("nothing to draw it with"));
  Arm(TEXT("phone_empty"),60);Now.At=At+FVector(0,1.2,0);Now.Place=Place;Now.Title=Title;
  return true;
 }
 if(Id==TEXT("carcass"))
 {
  if(HasSite(TEXT("carcass"))){Why=TEXT("one lies out there already");return false;}
  FSpot S=Where(TEXT("carcass"),0,Bit(ES47PlaceTrait::Farm)|Bit(ES47PlaceTrait::Open),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::Indoors),bForced?0:FMath::Max(100.,250.*NearK),0,.5f*float(NearK),Serial);
  if(!S.bSet)return No(TEXT("no open range for it"));
  if(!Ask(TEXT("carcass")))return No(TEXT("the rhythm says not now"));
  const double A=FS47NightRhythm::Roll(F->Seed(),F->Day(),0x43524353u)*2*UE_DOUBLE_PI;
  FSite C;C.Kind=TEXT("carcass");C.Place=S.Place;C.Title=S.Title;C.Night=F->Day();C.Serial=Serial+1;C.X=S.X+FMath::Cos(A)*25;C.Z=S.Z+FMath::Sin(A)*25;C.Yaw=A;C.Until=Clock+2*86400.;
  // TOM-1127-22 (s47.spine.Weeks24): the night's lead: its written row has told of her, so she is on the map as soon as she is down
  {const TCHAR* SpineId=bForced?nullptr:SpineLeadOf(FS47FreeformSession::NightOf(Clock));if(SpineId&&Id==SpineId)C.bHeard=true;}
  Sites.Add(C);UsedPlace(S.Place,TEXT("carcass"));
  // Heard of on the CB, or from Dale over the walkie when the player is on foot; otherwise talked of the next evening (StepSites).
  if(Now.Id.IsEmpty()&&(CanHearCb()||(M->FieldRadio.IsValid()&&M->FieldRadio->Owned())))
  {
   Sites.Last().bHeard=true;
   Tip({FString::Printf(TEXT("Anybody on this channel know a vet who'll come out at night? Got a cow down out by %s and I don't like the look of her."),*Spoken(S.Title))},TEXT("old"),
    FString::Printf(TEXT("A rancher has a cow down out by %s and wants a vet. He does not like the look of her."),*Spoken(S.Title)),nullptr,FS47Predecessor::WillAsk(M,FS47Predecessor::AskAt(M,TEXT("carcass"),S.Place,true,C.X,C.Z)));
  }
  return true;
 }
 if(Id==TEXT("house_lit"))
 {
  if(HasSite(TEXT("houselit"))){Why=TEXT("one is lit already");return false;}
  // CHAIN-5B-20261109: or from SARO's control room, an empty house out through the window the player is looking out of (WindowLine).
  FVector Through=Fwd;const bool bPane=!bOut&&!bDrive&&WindowLine(M,Feet,Fwd,Through);
  if(!bOut&&!bDrive&&!bPane&&!bForced)return No(TEXT("indoors, not at a SARO window"));
  if(!F->EventPlaces)return No(TEXT("no place catalogue"));
  // An empty house: windows, nobody living there, on this ground and in sight.
  const FS47EventPlace* Best=nullptr;double BestScore=-1;
  for(const FS47EventPlace& P:F->EventPlaces->All())
  {
   if(!P.Has(ES47PlaceTrait::Window)||!P.Has(ES47PlaceTrait::Indoors)||P.Has(ES47PlaceTrait::People))continue;
   // Critics, round 8: not the old house on the Alderete place while its own timer has its lamp on anyway (S47FarmLights: dusk to
   // 22:30); a light there then is nobody's mystery.
   if(P.Id==TEXT("oldhouse")&&S47FarmLights::HouseTimerOn(S47Hap::HourOf(Clock)))continue;
   FVector At;if(!F->EventPlaces->EntryNow(P.Id,At))continue;
   const FVector To(At.X-Feet.X,0,At.Z-Feet.Z);const double Far=To.Size();
   if(Far<(bForced?20:120)||Far>900)continue;
   if(bPane&&!bForced&&FVector::DotProduct(To/Far,Through)<.8)continue; // CHAIN-5B-20261109: only what lies out through the glass
   const double Score=FVector::DotProduct(To/Far,Fwd)+FS47NightRhythm::Roll(F->Seed(),F->Day(),S47Hap::SaltOf(P.Id))*.5;
   if(Score>BestScore){BestScore=Score;Best=&P;}
  }
  if(!Best)return No(TEXT("no empty house in sight"));
  if(!Ask(TEXT("house_lit")))return No(TEXT("the rhythm says not now"));
  FSite H;H.Kind=TEXT("houselit");H.Place=Best->Id;H.Title=Best->Title;H.Night=F->Day();H.Serial=Serial+1;H.X=Best->EntryX;H.Z=Best->EntryZ;
  H.Yaw=FMath::Atan2(Best->X-Best->EntryX,Best->Z-Best->EntryZ)+UE_DOUBLE_PI;
  // Until half past five in the morning of this night.
  H.Until=FS47FreeformSession::NightOf(Clock)*86400.+5.5*3600.;
  Sites.Add(H);UsedPlace(Best->Id,TEXT("house_lit"));
  return true;
 }
 if(Id==TEXT("horizon_figure"))
 {
  // CHAIN-5B-20261109: or in SARO's control room looking out of a window (WindowLine): on the rise out through the glass, as far off.
  FVector Through=Fwd;const bool bPane=!bOut&&!bDrive&&WindowLine(M,Feet,Fwd,Through);
  if(!bOut&&!bPane&&!bForced)return No(TEXT("not out on foot or at a SARO window"));
  if(!S47Hap::Exists(S47RoadGlimpse::ShadePath()))return No(TEXT("no figure for it in this build"));
  if(!Ask(TEXT("horizon_figure")))return No(TEXT("the rhythm says not now"));
  // Tom's Nordic or Cosmic on the rise some nights, when this build has them; the shade otherwise. F10's Variant: one of them, or shade.
  const FString Body=S47RoadGlimpse::FigureFor(F->Seed(),FS47FreeformSession::NightOf(Clock),0x484f525au,[](const TCHAR* Path){return S47Hap::Exists(Path);},Variant);
  if(!Prop(S47Hap::ShadeKind(Body)))return No(TEXT("nothing to draw it with"));
  // On the rise at the edge of the view, a long way off; nearer as the weeks go. Before the full tier (TIERS-20261109: a glimpse, from
  // midnight) it keeps farther off, never nearer than 170 m, and is gone sooner when the player comes (GlimpseGoneAt).
  const bool bGlimpse=GlimpseOnly(Clock,F->AwayOutdoorsNow()); // DARK-OUT-20261117: out on foot, the county's tiers
  double Far=bForced?110:FMath::Max(FMath::Clamp(190.*NearK,100.,190.),bGlimpse||bPane?170.:0.);const double Off=bForced?.15:.5;
  // ALIEN-AGENDA-20261124: in Retrieve the observer stands nearer each night (S47AlienAgenda::ObserverDistanceK), in the full tier only
  // and never nearer than ObserverNearestM: the glimpse's and the window's 170 m stand (1 with s47.alien.Agenda 0)
  if(!bForced&&!bGlimpse&&!bPane&&Body==TEXT("nordic"))Far=FMath::Max(S47AlienAgenda::ObserverNearestM,Far*double(S47AlienAgenda::ObserverDistanceK(FS47FreeformSession::NightOf(Clock))));
  // From the window: along the line out through its glass, never nearer than a glimpse's 170 m, whatever the hour.
  FVector At=bPane&&!bForced?Feet+Through*Far:Feet+(Fwd*FMath::Cos(Off)+Side*FMath::Sin(Off))*Far;
  double X=0,Z=0;
  if(!RoadOfWorld(At,X,Z)||!WorldOf(X,Z,At))return No(TEXT("no ground there"));
  Arm(TEXT("horizon_figure"),120);Now.Variant=Body;Now.At=At;Now.X=X;Now.Z=Z;
  {FS47EventCtx Rise;S47EventScript::Play(M,TEXT("horizon_figure"),Rise);} // N1110-5: the quiet and the low hum come from its script
  return true;
 }
 // N1110 (N1110-3): three camera moments. The code says where and draws what is there; the event's script (Content/Director/Events/
 // <id>.json, built in the same) does the snap of the view toward its point, the sting, the gear and the finding. Each seldom and at
 // most once a night (the rhythm's draw and cooldown); S47EventScript::Allows holds each to its tier and hours as well.
 if(Id==TEXT("eyes_window"))
 {
  // Inside the control room, at a window the player looks out of: the eyes just outside its glass, a face's height over the floor.
  FVector Through=Fwd;FVector2D Pane;
  const bool bWindow=bIn&&S47HapTiers::WindowSpot(M,Feet,Fwd,Through,Pane);
  if(!bWindow&&!bForced)return No(TEXT("not looking out of a SARO window"));
  if(!Ask(TEXT("eyes_window")))return No(TEXT("the rhythm says not now"));
  if(!Prop(TEXT("eyes")))return No(TEXT("nothing to draw them with"));
  const FVector EyesAt=bWindow?FVector(Pane.X,Feet.Y+1.5,Pane.Y)+Through*.45:Feet+Fwd*2.+FVector(0,1.5,0);
  Arm(TEXT("eyes_window"),2.8+S47Hap::SilenceLead);Now.At=EyesAt;
  FS47EventCtx Beats;Beats.Words.Add(TEXT("clock"),S47Hap::ClockText(Clock));Beats.Points.Add(TEXT("eyes"),EyesAt);
  S47EventScript::Play(M,TEXT("eyes_window"),Beats);
  // ALIEN-VOICES-20261118 (CE-3): through the glass, low, the almost-voice
  S47AlienVoice::Moment(M->Audio,ES47Appearance::Contact,EyesAt,.5);
  return true;
 }
 if(Id==TEXT("beam_figure"))
 {
  // Out on foot with the lamp on: somebody at the far end of the beam, on ground there is; the night's body, as on the rise.
  const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn;
  if(!bForced&&!(bOut&&bLamp))return No(TEXT("not out on foot with the flashlight on"));
  if(!S47Hap::Exists(S47RoadGlimpse::ShadePath()))return No(TEXT("no figure for it in this build"));
  if(!Ask(TEXT("beam_figure")))return No(TEXT("the rhythm says not now"));
  const FString Body=S47RoadGlimpse::FigureFor(F->Seed(),FS47FreeformSession::NightOf(Clock),0x4245414du,[](const TCHAR* Path){return S47Hap::Exists(Path);},Variant);
  if(!Prop(S47Hap::ShadeKind(Body)))return No(TEXT("nothing to draw it with"));
  FVector Stand=Feet+Fwd*(bForced?22.:24.); // N1110 (critic): 24 m, near enough to read as a person in the beam
  double X=0,Z=0;
  if(!RoadOfWorld(Stand,X,Z)||!WorldOf(X,Z,Stand))return No(TEXT("no ground there"));
  // PHOTO-OWN-20261120: it stands until the player has had the time to find it (S47PhotoOwn::FigureGone), and the event a little past
  // that for the thought. Dir is this event's own: x the album's frames as it starts, y the age a flash went off at, z seen (1).
  const bool bOwnFind=S47PhotoOwn::OwnFind();
  Arm(TEXT("beam_figure"),(bOwnFind?S47PhotoOwn::SightSecs(TEXT("beam_figure"),true)+2.2:3.)+S47Hap::SilenceLead);Now.Variant=Body;Now.At=Stand;Now.X=X;Now.Z=Z;
  Now.Dir=FVector(M->Night&&M->Night->Album?M->Night->Album->Shots().Num():0,-1,0);
  FS47EventCtx Beats;Beats.Words.Add(TEXT("clock"),S47Hap::ClockText(Clock));Beats.Points.Add(TEXT("figure"),Stand+FVector(0,1.4,0));
  // N1110 (critic): before 02:00 the quiet and the figure alone, the view is not taken (DARK-OUT-20261117: before the full tier where the player is)
  Beats.bNoSnap=!bForced&&!S47NightTiers::AllowsAt(ES47Allowed::Full,S47Hap::HourOf(Clock),FS47FreeformSession::NightOf(Clock),F->AwayOutdoorsNow());
  S47EventScript::Play(M,TEXT("beam_figure"),Beats);
  return true;
 }
 if(Id==TEXT("dish_lights"))
 {
  // At SARO, out of doors or at a control room window toward the array: a cluster of lights over the dishes (FS47ArrayShot::TARGET).
  FVector Over=FS47ArrayShot::TARGET+FVector(0,26,0);
  // ARRAY-WORK-20261120: over a working dish, one the player mended when there is one (else a core dish); a deaf array draws nothing
  if(F->Field&&S47ArrayWork::Sectors())
  {
   const FString ArwDish=F->Field->LightsDish(uint32(F->Seed())^uint32(F->Day())*131u);
   if(ArwDish.IsEmpty()&&!bForced)return No(TEXT("no working antenna for them to hang over"));
   for(int32 I=0;!ArwDish.IsEmpty()&&I<M->Web->DishCount();++I)if(M->Web->DishId(I)==ArwDish)Over=FVector(M->Web->DishX(I),9*M->Web->DishScale(I)+18,M->Web->DishZ(I));
  }
  FVector Through=Fwd;
  const bool bToward=bIn&&S47HapTiers::WindowLine(M,Feet,Fwd,Through)&&FVector::DotProduct(Through,FVector(Over.X-Feet.X,0,Over.Z-Feet.Z).GetSafeNormal())>.8;
  // M1-WHEREIAM-20261122: the control room has a window toward the array: anyone sitting in it has the view (the script takes the view to the lights).
  const bool bRoom=S47M1::WhereIAm()&&bIn&&M->Web->Rect(TEXT("room.bounds")).Contains(M->Player->Pos)&&FS47FieldRadio::InSaroBuilding(M);
  if(!bForced&&!(Area==TEXT("saro")&&(bOut||bToward||bRoom)))return No(TEXT("not at SARO with a view of the dishes"));
  if(!Ask(TEXT("dish_lights")))return No(TEXT("the rhythm says not now"));
  if(!Prop(TEXT("lander")))return No(TEXT("nothing to draw them with"));
  Arm(TEXT("dish_lights"),7.6);Now.At=Area==TEXT("saro")?Over:Feet+Fwd*60.+FVector(0,26,0);
  FS47EventCtx Beats;Beats.Words.Add(TEXT("clock"),S47Hap::ClockText(Clock));Beats.Points.Add(TEXT("lights"),Now.At);
  S47EventScript::Play(M,TEXT("dish_lights"),Beats);
  return true;
 }
 if(Id==TEXT("road_glimpse"))
 {
  // GLIMPSE-ROAD-20261109 (S47RoadGlimpse): at the wheel on the highway, something crosses far ahead in the lights and is gone before
  // the truck comes up. The rhythm holds it to the glimpse tier and to once a week; which body, which side and how far are the seed's.
  double Hx=0,Hz=0,Speed=0;
  if(!OnHighway(Hx,Hz,Speed))return No(TEXT("not on the highway"));
  if(!bForced&&FMath::Abs(Speed)<8)return No(TEXT("the truck is hardly moving"));
  const int32 Night=FS47FreeformSession::NightOf(Clock);
  const bool bSpine=!bForced&&Night==7&&S47Hap::SpineLeadId(Night);
  const FS47Truck* Truck=M->World->CabTruck();
  if(!bForced&&(M->World->Trouble.Dim<=.5||(bSpine&&(!Truck||Truck->Beam()<=.01))))return No(TEXT("the truck's lights are out"));
  if(!Ask(TEXT("road_glimpse")))return No(TEXT("the rhythm says not now"));
  // SCEN-CATTLEGUARD-20261121: the cattle guard's own (bGuardStart, StepCattleGuard): the low one, at the place, slower, stopping on
  // the crown, always leaving its prints, from its side of the road.
  S47RoadGlimpse::FPlan Way=S47RoadGlimpse::PlanFor(F->Seed(),Night,Speed,[](const TCHAR* Path){return S47Hap::Exists(Path);},bGuardStart||bSpine?FString(TEXT("crawler")):Variant);
  if(Way.Id.IsEmpty()||!Prop(TEXT("glimpse_")+Way.Id))return No(TEXT("no figure for it in this build"));
  // Which way the road runs ahead of the truck, road-local (z along the highway): its own heading, measured ten metres on.
  const FS47DriveController* D=M->World->CabDrive();
  const FVector Ahead(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));
  double Dir=Ahead.Z<0?-1.:1.;
  {double Ax=0,Az=0;if(RoadOfWorld(D->Pos+Ahead*10.,Ax,Az)&&!FMath::IsNearlyEqual(Az,Hz,.5))Dir=Az<Hz?-1.:1.;}
  if(bGuardStart)
  {
   Way.Slow=FS47CattleGuard::Slow;Way.bLooks=true;Way.bTracks=true;Way.Side=-GuardSide*Dir;Way.AheadM=FMath::Clamp(GuardAhead,S47RoadGlimpse::GoneWithinM+5.,S47RoadGlimpse::ToM);
   // SCEN-READABLE-20261121: out in the near throw keeping pace, the stop on the crown turned to the truck, then off at a bolt.
   Way.PaceM=FS47CattleGuard::PaceM;Way.Look=FS47CattleGuard::LookFor(Speed);Way.Bolt=FS47CattleGuard::Bolt;
  }
  if(bSpine){Way.bLooks=true;Way.bTracks=true;}
  Arm(TEXT("road_glimpse"),S47RoadGlimpse::CrossSeconds(Way)+.5);
  Glimpse=Way;Now.Variant=Way.Id;Now.X=0;Now.Z=Hz+Dir*(Way.PaceM>0?Way.PaceM:Way.AheadM);Now.Yaw=Dir;Now.Title=TEXT("the highway");
  if(bGuardStart){Now.Place=CattleGuardPlace();UsedPlace(Now.Place,TEXT("road_glimpse"));} // (its place in the log, and weighted down for the draws)
  // ANCHOR-ROAD-20261203 (S47RoadAnchors, road:county_bend): started with the truck on the approach to the county road turnoff, it
  // crosses there (out of sight until the truck is its own distance off: StepMore). Not forced, not the cattle guard's, not pacing.
  {double BendZ=0;if(S47RoadAnchors::BeginGlimpse(M,Now.Serial,Hx,Hz,Dir,Speed,Way.AheadM,bForced,bGuardStart||Way.PaceM>0,BendZ))Now.Z=BendZ;}
  WorldOf(Now.X,Now.Z,Now.At);
  return true;
 }
 if(Id==TEXT("cinema_film"))
 {
  if(HasSite(TEXT("cinema"))){Why=TEXT("it is running already");return false;}
  const FS47EventPlace* C=F->EventPlaces?F->EventPlaces->Find(TEXT("cinema")):nullptr;if(!C)return No(TEXT("no cinema in the catalogue"));
  if(!Ask(TEXT("cinema_film")))return No(TEXT("the rhythm says not now"));
  FSite S;S.Kind=TEXT("cinema");S.Place=C->Id;S.Title=C->Title;S.Night=F->Day();S.Serial=Serial+1;S.X=C->EntryX;S.Z=C->EntryZ;S.Until=Clock+45*60;
  Sites.Add(S);UsedPlace(C->Id,TEXT("cinema_film"));
  return true;
 }
 if(Id==TEXT("room6_tv"))
 {
  FString Place,Title;FVector At;
  // M1-REACH-20261121 (audit gap 8): from the road, or on foot along it, within sight of the motel's lot: room 6's window seen lit from off.
  const double MotelReach=!bForced&&S47M1::Reach()&&(bDrive||bOut)?650.:160.;
  if(!Near(ES47PlaceTrait::Lot|ES47PlaceTrait::Road,bForced?3000:MotelReach,Place,Title,At)||!Place.Contains(TEXT("motel")))
  {
   const FS47EventPlace* Mo=F->EventPlaces?F->EventPlaces->Find(TEXT("motel")):nullptr;
   if(!Mo||!F->EventPlaces->EntryNow(Mo->Id,At)||(!bForced&&FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Feet.X,Feet.Z))>MotelReach))return No(TEXT("not at the motel"));
   Place=Mo->Id;Title=Mo->Title;
  }
  if(!Ask(TEXT("room6_tv")))return No(TEXT("the rhythm says not now"));
  if(!Prop(TEXT("tvlight")))return No(TEXT("nothing to draw it with"));
  Arm(TEXT("room6_tv"),180);Now.At=At+FVector(0,1,0);Now.Place=Place;Now.Title=Title;
  if(!bForced&&FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Feet.X,Feet.Z))>160)Now.Variant=TEXT("window");
  if(M->Audio)M->Audio->TvHiss(Now.At);
  return true;
 }
 if(Id==TEXT("town_blackout"))
 {
  double X=0,Z=0;
  const bool bTown=PlayerRoad(X,Z)&&Z>1800&&Z<2450&&FMath::Abs(X)<320&&(Area==TEXT("road")||Area==TEXT("diner"));
  // M1-REACH-20261121 (audit gap 8): at SARO, in the yard or at a window, the town's glow going out on the horizon (S47M1Reach.cpp).
  if(!bTown&&!bForced&&S47M1::Reach()&&Area==TEXT("saro"))return BeginGlowOut(bForced,Why);
  if(!bTown&&!bForced)return No(TEXT("not in Caliche"));
  FS47Town* T=M->TownLayer?M->TownLayer->Town.Get():nullptr;if(!T)return No(TEXT("no town here"));
  if(!Ask(TEXT("town_blackout")))return No(TEXT("the rhythm says not now"));
  // D46-20261110 (D46-11): the lamps going out down the street, the transformer's hum and the finding are the event's script
  // (Content/Director/Events/town_blackout.json, built in the same: S47EventScript.h).
  FS47EventCtx Beats;Beats.Words.Add(TEXT("clock"),S47Hap::ClockText(Clock));
  S47EventScript::Play(M,TEXT("town_blackout"),Beats);
  Deed(TEXT("You stood in Caliche when the lights went out."));
  Arm(TEXT("town_blackout"),30);
  return true;
 }
 if(Id==TEXT("array_burst"))
 {
  // Only at the monitor: in the SARO building, not out on the farm that shares its area. FIRSTHOUR-20261122 (risk 1 of the judge: it was
  // refused at 22:22 "not in the SARO building"): on the first night with s47.loop.FirstHour, also at the wheel, through the truck's radio.
  const bool bFirstHour=FirstHourOn()&&FS47FreeformSession::NightOf(Clock)==1;
  const int32 Via=FirstHourBurstVia(bForced,FS47FieldRadio::InSaroBuilding(M),bDrive,bFirstHour);
  if(Via==0)return No(TEXT("not in the SARO building"));
  // LOOP-4-20261109: the night's one pointing-out at the land, shared with the bearing slip and a logged landing.
  const int32 PointNight=FS47FreeformSession::NightOf(Clock);
  if(!bForced&&F->Director&&!F->Director->MayPointOut(PointNight))return No(TEXT("the night has pointed out at the land already"));
  if(!bForced&&BigOwns(PointNight))return No(TEXT("the big night's night is its own")); // FIELD-SOURCES-20261114 trinn 2: with a cap of two
  // FIRSTHOUR-20261122 (d176, both routes: refused at 22:08 "slot_taken:dusk_orb", then "rest 44 s" after it; at 22:30 the mission
  // opened the old way, and the burst came at 22:56 off the noon line, missed on a dead branch): the first night's one slot is the
  // burst's (PlanTonight). Until the mission has opened, what the Director has on the ground, the rest after it and the spacing after a
  // start do not hold it back; the scenarios' holds and every other rule of the rhythm (hours, tier, a script, a taking) still do.
  const auto FirstHourOver=[&]()->bool
  {
   const FS47Missions* FhMs=bFirstHour&&!bForced&&M->Rhythm&&F->Director?F->Director->Mission():nullptr;
   if(!FhMs||!FhMs->State().Phase.IsEmpty()||GradeHolds()||SMan.Up()||SiegeS.Holds()||RHill.Up()||HaulHolds())return false;
   FS47RhythmNow FhNow=M->Rhythm->ReadNow();
   const FString& FhOwn=F->Director->ActiveEvent();
   const FName FhHolder=FhNow.Busy;
   if(!FhNow.Busy.IsNone()&&!FhOwn.IsEmpty()&&FhNow.Busy==FName(*FhOwn))FhNow.Busy=NAME_None;
   FhNow.RestLeft=0;FhNow.SinceStart=FMath::Max(FhNow.SinceStart,FhNow.StartGap);
   if(!M->Rhythm->May(FName(TEXT("array_burst")),FhNow).bMay)return false;
   UE_LOG(LogS47Happen,Display,TEXT("S47: first hour: the burst does not wait for %s"),FhHolder.IsNone()?TEXT("the rest or the spacing after the last"):*FhHolder.ToString());
   return true;
  };
  if(!Ask(TEXT("array_burst"))&&!FirstHourOver())return No(TEXT("the rhythm says not now"));
  // Off the main beam, toward somewhere nobody has looked at yet: which way, never what.
  FString Target;double ToX=0,ToZ=0;bool bHave=false,bLine=false;
  // MISSION-PLACES-20261116 (Tom, d76: at 23:02 the burst pointed at the windmill the Alderete mission had just followed up): never at a
  // place the planned mission holds tonight (FS47MissionPlace); with nowhere else to point it waits (the first night's until 01:30).
  TArray<FString> Held=F->Director?F->Director->MissionPlaces(PointNight):TArray<FString>();
  Held.Append(S47CaseTokens::HeldTonight(*F)); // CASE-TOKENS-20261202: nor where a recovery team held a day is due
  // D45-20261110 (D45-26): on the first night toward the noon slip's place, on the same bearing (FS47Places::ArcPlace, ArcBearing):
  // the number the player has seen on paper comes back off the main beam.
  if(PointNight==1&&F->Places){Target=BurstFree({FS47Places::ArcPlace(F->Seed())},Held);bHave=bLine=!Target.IsEmpty()&&F->Places->Spot(Target,ToX,ToZ)&&S47OpenLand::InRim(ToX,ToZ);}
  if(!bHave&&F->Places)
  {
   TArray<FString> Ways;for(int32 Try=0;Try<6;++Try)Ways.Add(F->Places->NextUnknown(F->Day()+Serial+Try*7919));
   Target=BurstFree(Ways,Held);bHave=!Target.IsEmpty()&&F->Places->Spot(Target,ToX,ToZ);
  }
  if(!bHave){const FSpot S=Where(TEXT("array_burst"),Bit(ES47PlaceTrait::Far),0,0,0,0,1.f,Serial);if(!S.bSet||(!S.Place.IsEmpty()&&Held.Contains(S.Place)))return No(Held.IsEmpty()?TEXT("nowhere for it to point"):TEXT("nowhere for it to point but the mission's places"));Target=S.Place;ToX=S.X;ToZ=S.Z;}
  double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
  // FIRSTHOUR-20261122: on the first night every branch back narrows it (FirstHourSpread: the west branch takes 20 degrees to 12)
  const int32 B=Branches();double Spread=bFirstHour?FirstHourSpread(B):B>0?FS47Places::SpreadFor(B):18.;
  // PHOTO-LOOP-20261122 (s47.photo.NarrowAfterMiss): after two trips out that brought nothing back, a step narrower (never the first
  // night's line or the first hour's, which keep their own); spent once it is heard and kept, below
  const bool bMiss=!bLine&&!bFirstHour&&F->Places&&F->Places->NarrowDue()&&S47PhotoLoop::Narrower(Spread,4.)<Spread;
  if(bMiss)Spread=S47PhotoLoop::Narrower(Spread,4.);
  const double Az=bLine?FS47Places::ArcBearing(F->Seed(),SaroX,SaroZ,ToX,ToZ,Spread)
   :S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,ToX,ToZ)+(FS47NightRhythm::Roll(F->Seed(),F->Day(),0x42525354u)-.5)*Spread);
  // ARRAY-WORK-20261120 (s47.array.Sectors): only heard where a working antenna listens; the core's cone always (the first night's line
  // is the noon slip's own and is always heard). Missed, it is a beep on the console and a line, and nothing is kept or pointed out.
  // FIRSTHOUR-20261122 (d176: at 22:56, the mission open the old way and holding the windmill, it pointed at the tank and was missed on
  // the FAR BRANCH, no beat): with the first hour the first night's one burst is always heard, whichever way it points.
  if(F->Field&&!bLine&&!bFirstHour&&!F->Field->SkyHeard(Az))
  {
   const int32 ArwSector=S47ArrayWork::SectorBranch(Az);const TCHAR* ArwOut=FS47ArrayWear::Branches().IsValidIndex(ArwSector)?FS47ArrayWear::Branches()[ArwSector].Title:TEXT("BRANCH");
   if(M->Audio){M->Audio->Beep(1400.f,.05f,.04f);M->Audio->Beep(1400.f,.05f,.03f,.12f);}
   if(M->UI)M->UI->Toast(FString::Printf(TEXT("ARRAY / Something came in from %s and was gone. Nothing there is working to fix it: the %s is out."),*S47ArrayWork::SkyWord(Az),ArwOut),6);
   UE_LOG(LogS47Happen,Display,TEXT("S47: array burst toward %s at %.0f missed: the %s sector has no working antenna"),*Target,Az,ArwOut);
   Arm(TEXT("array_burst"),5);
   return true;
  }
  const FString ArwHeard=F->Field?F->Field->HeardBy(Az,uint32(F->Seed())^uint32(F->Day())*977u^uint32(Serial)):FString();
  FSite S;S.Kind=TEXT("burst");S.Place=Target;S.Title=Target;S.Night=F->Day();S.Serial=Serial+1;S.X=ToX;S.Z=ToZ;S.Az=Az;S.Spread=Spread;S.Until=Clock+4*86400.;
  // FIRSTHOUR-20261122: on the noon line, the place it points at is the Alderete barn (the mission's anchor, about 460 m out on the same
  // bearing; the target stays the line's own), and the mission opens there from it (FS47Missions::OpenFromBurst), not at 19:45
  FS47Missions* FhMission=bFirstHour&&bLine&&F->Director?F->Director->Mission():nullptr;
  FVector2D FhBarn;const bool bFhBarn=FhMission&&FhMission->State().Phase.IsEmpty()&&FhMission->BarnRoad(FhBarn);
  if(bFhBarn){S.X=FhBarn.X;S.Z=FhBarn.Y;S.Variant=TEXT("firsthour");}
  Sites.RemoveAll([](const FSite& Old){return Old.Kind==TEXT("burst");});Sites.Add(S);
  if(!bForced)TakePointOut(F->Director.Get(),PointNight);
  if(bMiss)F->Places->NarrowSpent(TEXT("the array's burst")); // PHOTO-LOOP-20261122
  // D46-20261110 (D46-11): the place heard of on the map, the beeps, the printer, the finding and the line on the screen are the
  // event's script (Content/Director/Events/array_burst.json, built in the same: S47EventScript.h); here only its words.
  FS47EventCtx Beats;
  Beats.Words.Add(TEXT("az"),FString::Printf(TEXT("%.0f"),Az));Beats.Words.Add(TEXT("spread"),FString::Printf(TEXT("%.0f"),Spread));
  Beats.Words.Add(TEXT("target"),Target);Beats.Words.Add(TEXT("clock"),S47Hap::ClockText(Clock));
  // BURST-FOLLOW-20261115: the place's own name for the thought after it («It's on my map. The windmill on the Baca lease.»)
  {const FS47Places::FDef* D=FS47Places::Def(Target);FString Title=D?FString(D->Title):Target;if(!Title.IsEmpty())Title[0]=FChar::ToUpper(Title[0]);Beats.Words.Add(TEXT("target_title"),Title);}
  // D45-20261110: the first night's under its night even after midnight, so that 1420's caller tells it back the next evening (S47NightLine)
  Beats.Words.Add(TEXT("burst_night"),FString::FromInt(PointNight==1?1:F->Day()));
  S47EventScript::Play(M,TEXT("array_burst"),Beats);
  if(!S47PhotoOwn::QuietBurst())S47EventScript::Play(M,TEXT("array_burst_told"),Beats); // PHOTO-OWN-20261120: the old line and thought
  // ARRAY-WORK-20261120: the printout names the dish that heard it
  if(!ArwHeard.IsEmpty())F->AppendFinding(FString::Printf(TEXT("array_burst_d%d"),PointNight==1?1:F->Day()),FString::Printf(TEXT(" Heard on %s."),*ArwHeard));
  if(bMiss)F->AppendFinding(FString::Printf(TEXT("array_burst_d%d"),PointNight==1?1:F->Day()),S47PhotoLoop::NarrowRecordWords(Spread)); // PHOTO-LOOP-20261122: the printout says why
  // D46-20261110 (D46-3): on the first night Dale's set in OPS goes to snow with it for a moment (1420's caller says so the next evening).
  if(PointNight==1)FS47TvProgramme::JamFor(.95,2.);
  // FIRSTHOUR-20261122: the mission's three pulses twice after the script's pips (the same signal the truck and the barn give later);
  // at the wheel the set wakes (its dial lit) and they come through its speaker, the finding says so; then the mission at the barn
  if(Via==2)
  {
   S47M1::WakeCarRadio(M,7.);
   F->AppendFinding(FString::Printf(TEXT("array_burst_d%d"),PointNight==1?1:F->Day()),TEXT(" Heard on the truck's radio."));
  }
  if(bFhBarn||Via==2)FirstHourPulses(M,.85f,Via==2);
  if(bFhBarn)FhMission->OpenFromBurst(Clock,Via==2);
  if(bFirstHour)
  {
   FirstHourBeat(TEXT("burst"),EFirstHow::Heard); // (review: one id whichever way it came; the log line says which)
   UE_LOG(LogS47Happen,Display,TEXT("S47: first hour: the burst %s (%.0f %.0f), %.0f degrees within %.0f, %s"),bFhBarn?TEXT("points at the Alderete barn"):TEXT("has no barn to point at"),S.X,S.Z,Az,Spread,Via==2?TEXT("on the truck's radio"):TEXT("at the receiver"));
  }
  Arm(TEXT("array_burst"),5);
  return true;
 }
 if(Id==TEXT("am_caller"))
 {
  if(!bDrive)return No(TEXT("not in the truck"));
  if(!bForced&&!(M->CarRadio&&M->CarRadio->Live()&&M->CarRadio->Station==TEXT("caliche")))return No(TEXT("the radio is not on 1420"));
  if(!M->Radio||!M->Story)return No(TEXT("no radio"));
  const auto* St=M->Radio->Stations.Find(TEXT("caliche"));if(!St||!St->IsValid())return No(TEXT("no 1420 here"));
  // What you saw, or did, last night, told back wrong: another place, another colour, another hour (AmCallerWrong, S47M1Reach.cpp).
  const FString Wrong=AmCallerWrong();
  TArray<FS47RadioLine> Lines;
  Lines.Add(FS47RadioLine(FString::Printf(TEXT("Earl, I don't want to make trouble, but last night %s. I saw it myself."),*Wrong),TEXT("woman"),TEXT("a caller")));
  Lines.Add(FS47RadioLine(TEXT("Well. Lot of people seeing things this spring.")));
  if(!(*St)->Slot(Lines,M->Story->Clock()))return No(TEXT("not the caller's turn on the program"));
  // M1-REACH-20261121 (audit gap 7): tuned in to 1420 when she calls, it is a night record: what she said, and when.
  if(S47M1::Reach())F->RecordEvidence(FString::Printf(TEXT("am_caller_d%d"),F->Day()),AmCallerRecord(S47Hap::ClockText(Clock),Wrong,false));
  if(F->Places){const FString Next=F->Places->NextUnknown(F->Day()*3+Serial);if(!Next.IsEmpty())F->Places->Hear(Next);}
  return true;
 }
 if(Id==TEXT("hood_warm")||Id==TEXT("truck_tracks"))
 {
  FS47Truck* T=M->World->TruckHere();if(!T||bDrive)return No(TEXT("not by the parked truck"));
  const double Gap=FVector2D::Distance(FVector2D(T->Position.X,T->Position.Z),FVector2D(Feet.X,Feet.Z));
  // Its own stamp, set as the player comes back within reach (StepUnease): a minute to come up to it, after twenty away.
  if(!bForced&&(Gap>9||Paced-ReturnedAt>60||ReturnedAway<20*60))return No(TEXT("not back at the truck after a while away"));
  double X=0,Z=0;RoadOfWorld(T->Position,X,Z);
  if(Id==TEXT("truck_tracks"))
  {
   if(!bForced&&(Area!=TEXT("road")||FMath::Abs(X)<20))return No(TEXT("the truck is not out on the sand"));
   if(!Ask(TEXT("truck_tracks")))return No(TEXT("the rhythm says not now"));
   FSite S;S.Kind=TEXT("tracks");S.Title=TEXT("the truck");S.Night=F->Day();S.Serial=Serial+1;S.X=X;S.Z=Z;S.Yaw=T->Rotation.Y;S.Until=Clock+8*3600.;S.bFound=true;
   Sites.RemoveAll([](const FSite& Old){return Old.Kind==TEXT("tracks");});Sites.Add(S);
   F->RecordEvidence(FString::Printf(TEXT("truck_tracks_d%d"),F->Day()),FString::Printf(TEXT("At %s, back at the truck: small bare prints all the way around it, close to the doors. They do not come from anywhere or go anywhere."),*S47Hap::ClockText(Clock)));
   Deed(TEXT("You found small prints all around the truck."));
   return true;
  }
  if(!Ask(TEXT("hood_warm")))return No(TEXT("the rhythm says not now"));
  HoodNight=F->Day();
  // The engine ticking as it cools, as it does just after a drive: the truck has been sitting a good while. D46-20261110 (D46-11):
  // the ticks and the finding are the event's script (Content/Director/Events/hood_warm.json, built in the same), at the point
  // "truck"; its recording "hap:tick" is made here first.
  Synth(TEXT("tick"));
  FS47EventCtx Beats;Beats.Words.Add(TEXT("clock"),S47Hap::ClockText(Clock));Beats.Points.Add(TEXT("truck"),T->Position+FVector(0,1,0));
  S47EventScript::Play(M,TEXT("hood_warm"),Beats);
  Deed(TEXT("You came back to the truck."));
  return true;
 }
 if(Id==TEXT("animals_flee"))
 {
  if(!bOut&&!bForced)return No(TEXT("not out on foot"));
  if(!Ask(TEXT("animals_flee")))return No(TEXT("the rhythm says not now"));
  if(!Prop(TEXT("rabbits")))return No(TEXT("nothing to draw it with"));
  // From behind on one side, past, and away on the other: all one way.
  Arm(TEXT("animals_flee"),7);
  // PLAYTEST-D74-20261115: they come from 22 m back, a few strides off to the side, past six metres in front (about 2.4 s in), and on.
  Now.Dir=(Fwd*.6+Side*.8).GetSafeNormal();Now.At=Feet-Now.Dir*22+Fwd*7;
  return true;
 }
 if(Id==TEXT("car_light"))
 {
  FS47Truck* T=bDrive?M->World->CabTruck():nullptr;const FS47DriveController* D=bDrive?M->World->CabDrive():nullptr;
  if(!T||!D)return No(TEXT("not in the truck"));
  if(!Ask(TEXT("car_light")))return No(TEXT("the rhythm says not now"));
  if(!Prop(TEXT("lander")))return No(TEXT("nothing to draw it with"));
  Arm(TEXT("car_light"),24);Now.bDanger=true;Now.At=D->Pos;Now.Title=TEXT("the road");
  // Met as it comes down over the cab; for as long as it stands there, getting out is getting out under it (StepWatch).
  Now.Watch=Now.Len-1;MeetDanger();
  FS47TroubleOpts O;O.bKey=true;M->World->Trouble.Start(ES47Trouble::Stall,O);
  if(M->Audio)M->Audio->Boom(.5f);
  {FS47EventCtx Stalled;S47EventScript::Play(M,TEXT("car_light"),Stalled);} // N1110-5: the quiet, the hum, the gear and the thoughts are its script's
  return true;
 }
 if(Id==TEXT("dust_devil"))
 {
  if(!bOut&&!bForced)return No(TEXT("not out on foot"));
  if(!Ask(TEXT("dust_devil")))return No(TEXT("the rhythm says not now"));
  if(!Prop(TEXT("devil")))return No(TEXT("nothing to draw it with"));
  const double Off=(FS47NightRhythm::Roll(F->Seed(),int32(Clock/60.),0x44445645u)-.5)*.8,Far=bForced?40:FMath::Clamp(90.*NearK,45.,90.);
  FVector At=Feet+(Fwd*FMath::Cos(Off)+Side*FMath::Sin(Off))*Far;double X=0,Z=0;
  if(!RoadOfWorld(At,X,Z)||!WorldOf(X,Z,At))return No(TEXT("no ground there"));
  Arm(TEXT("dust_devil"),120);Now.At=At;Now.X=X;Now.Z=Z;
  return true;
 }
 if(Id==TEXT("missing_person"))
 {
  if(HasSite(TEXT("missing"))){Why=TEXT("his pickup is still out there");return false;}
  FSpot S=Where(TEXT("missing_person"),Bit(ES47PlaceTrait::Far),Bit(ES47PlaceTrait::Open)|Bit(ES47PlaceTrait::Road)|Bit(ES47PlaceTrait::Wash),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro),bForced?0:FMath::Max(250.,500.*NearK),0,1.f,Serial);
  if(!S.bSet)return No(TEXT("nowhere far out"));
  if(!bForced&&!CanHearCb()&&!(M->FieldRadio.IsValid()&&M->FieldRadio->Owned())&&!(LeadNow.bPointed&&LeadNow.Kind==TEXT("missing_person")&&LeadNow.Night==FS47FreeformSession::NightOf(F->Clock())))return No(TEXT("nothing to hear the county on")); // NIGHT-20261110
  if(!Ask(TEXT("missing_person")))return No(TEXT("the rhythm says not now"));
  const double A=FS47NightRhythm::Roll(F->Seed(),F->Day(),0x4d495353u)*2*UE_DOUBLE_PI;
  FSite P;P.Kind=TEXT("missing");P.Place=S.Place;P.Title=S.Title;P.Night=F->Day();P.Serial=Serial+1;P.X=S.X+FMath::Cos(A)*18;P.Z=S.Z+FMath::Sin(A)*18;P.Yaw=A;P.Until=Clock+2*86400.;P.bHeard=true;
  Sites.Add(P);UsedPlace(S.Place,TEXT("missing_person"));
  Tip({TEXT("Breaker one-nine, y'all keep an eye out. My cousin's neighbor never made it home from Magdalena last night. Sixty years old, bad knee."),FString::Printf(TEXT("Blue half-ton. They figure he cut out toward %s. You see it, holler on nine for the county."),*Spoken(S.Title))},TEXT("woman"),
   FString::Printf(TEXT("The county is looking for a man from Magdalena who did not come home: a blue half-ton pickup, last seen headed toward %s."),*Spoken(S.Title)),nullptr,FS47Predecessor::WillAsk(M,FS47Predecessor::AskAt(M,TEXT("missing"),S.Place,true,P.X,P.Z)));
  return true;
 }
 // NIGHT31-PLACES-20261114: the nine at their places (S47NightPlaces.cpp).
 if(PlaceDef(Id))return BeginPlace(Id,bForced,Why);
 if(Id==S47ArcadeWakes::Id)return BeginArcade(bForced,Why); // ARCADE-WAKES-20261122
 Why=TEXT("no such happening");
 return false;
}
bool FS47Happenings::StepMore(double Dt)
{
 auto* F=M->Freeform.Get();
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const FString& Id=Now.Id;
 US47Audio* A=M->Audio.Get();
 if(Id==TEXT("dogs_hush"))
 {
  // Every dog at once, a few seconds, then all of them stop together.
  if(Now.Age<4.5&&Now.Age>=Now.Yaw&&A)
  {
   Now.Yaw=Now.Age+FMath::FRandRange(.25f,.6f);
   const FVector At=Now.At+FVector(FMath::FRandRange(-40.f,40.f),2,FMath::FRandRange(-40.f,40.f));
   A->Far(FMath::RandBool()?TEXT("dog0"):TEXT("dog1"),At,.3f,FMath::FRandRange(.9f,1.1f));
  }
  if(Now.Stage==0&&Now.Age>=4.5)
  {
   Now.Stage=1;if(A&&A->Night)A->Night->Hush(25,.03,.15,4.);
   F->RecordEvidence(FString::Printf(TEXT("dogs_hush_d%d"),F->Day()),FString::Printf(TEXT("At %s every dog at %s barked at once, and then all of them stopped together, in the middle of it. The crickets stopped after."),*S47Hap::ClockText(Now.Clock),*Now.Title));
   Deed(FString::Printf(TEXT("You listened to the dogs at %s stop."),*Now.Title));
  }
  if(Now.Age>=Now.Len)EndEvent(true);
  return true;
 }
 if(Id==TEXT("phone_empty"))
 {
  if(FProp* P=Prop(TEXT("phone"))){PoseProp(*P,Now.At,0);ShowProp(*P,Now.Stage==0);}
  if(Now.Stage==0&&Now.Age>=Now.Yaw&&A)
  {
   Now.Yaw=Now.Age+4;
   FS47Sound O;O.At=Now.At;O.Gain=.8f;const FS47Play R=A->Sfx(TEXT("phoneRing"),O);
   if(R&&A->Ctx.IsValid()){const double T0=A->Ctx->CurrentTime();R.Gain->Gain.SetValueAtTime(.8f,T0+1.7);R.Gain->Gain.LinearRampToValueAtTime(0,T0+1.85);R.Src->Stop(T0+1.9);}
  }
  if(Now.Age>=Now.Len)EndEvent(Now.Stage>0);
  return true;
 }
 if(Id==TEXT("horizon_figure"))
 {
  const FString Shade=S47Hap::ShadeKind(Now.Variant);
  FProp* P=Prop(Shade);FVector At;
  if(WorldOf(Now.X,Now.Z,At))Now.At=At;
  // M1-WHEREIAM-20261122: from the control room it is seen through glass, so it must stand where a window shows it: while it is unseen
  // and the player looks out of a window with the figure outside that view, it moves (every two seconds at most) onto that line, as far as before.
  if(S47M1::WhereIAm()&&!Now.bSeen&&Now.Stage==0&&Paced>=FigureNudgeAt)
  {
   FigureNudgeAt=Paced+2.;
   const FS47Cam LookCam=FS47Cam::Of(M->Player);
   const FVector Look=FVector(LookCam.Forward.X,0,LookCam.Forward.Z).GetSafeNormal();
   FVector Through=Look;
   if(S47HapTiers::WindowLine(M,Feet,Look,Through))
   {
    const FVector Out=FVector(Now.At.X-Feet.X,0,Now.At.Z-Feet.Z);const double Far=FMath::Max(170.,Out.Size());
    if(Out.Size()<1.||FVector::DotProduct(Out.GetSafeNormal(),Through)<.9)
    {
     FVector NewAt=Feet+Through*Far;double Nx=0,Nz=0;
     if(RoadOfWorld(NewAt,Nx,Nz)&&WorldOf(Nx,Nz,NewAt)){Now.X=Nx;Now.Z=Nz;Now.At=NewAt;UE_LOG(LogS47Happen,Display,TEXT("S47: happening horizon_figure placed in view of the window the player looks out of, %.0f m"),Far);}
    }
   }
  }
  const FVector To=Feet-Now.At;
  if(P){PoseProp(*P,Now.At,FMath::Atan2(To.X,To.Z));ShowProp(*P,Now.Stage==0);}
  // The lamp turned on it is the player's own doing, seen or not; seeing it is seeing it: against the sky on its rise, or lit.
  const bool bLamp=M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn&&Seen(Now.At+FVector(0,1,0),400,6);
  const double Away=FVector2D(To.X,To.Z).Size();
  if(!Now.bSeen&&SeenLit(Now.At+FVector(0,1.6,0),260,30,LitGround|LitSky,*Shade))
  {
   Now.bSeen=true;Noticed(TEXT("horizon_figure"),Away,TEXT("sight"));
   // FIX10-9 (→ M3): from inside the building (a control room window) nobody can walk up to it: it stays its while more and is gone,
   // and what was seen is kept with its bearing from SARO.
   Now.bInside=FS47FieldRadio::InSaroBuilding(M);
   if(Now.bInside)Now.Len=FMath::Min(Now.Len,Now.Age+S47Hap::PaneWatchS);
  }
  const bool bPaneGone=Now.bInside&&Now.bSeen&&Now.Age>=Now.Len-1.;
  if(Now.Stage==0&&(bLamp||bPaneGone||Away<(S47HapTiers::GlimpseOnly(Now.Clock,M->Freeform&&M->Freeform->AwayOutdoorsNow())?S47HapTiers::GlimpseGoneAt:90.)))
  {
   Now.Stage=1;Now.Len=Now.Age+1;
   if(Now.bSeen)
   {
    // FIX10-9 (→ M3): seen from inside SARO, its way carries the bearing from the station; the same line goes on the map from SARO
    // (FS47Places, "Day N window", where a truck's line can cross it), and the ground it stood on joins the needle's history (Past:
    // the magnetometer at a place near it will not settle for two nights, a record of OUT ON THE LAND).
    FString Way=DirectionFrom(Feet,Now.At);
    if(Now.bInside)
    {
     double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
     const double Az=S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,Now.X,Now.Z));
     Way=S47Hap::PaneWay(Way,Az);
     const bool bLine=F->Places&&F->Places->AddCarFix(SaroX,SaroZ,Az,FS47Places::WindowTarget,Now.Clock,F->Day());
     Past.Add({Now.X,Now.Z,F->Day()});while(Past.Num()>MostPast)Past.RemoveAt(0);
     if(bLine&&M->UI)M->UI->Toast(FString::Printf(TEXT("Bearing on your map (%s)."),*S47Keys::MapSaid()),5);
     UE_LOG(LogS47Happen,Display,TEXT("S47: happening horizon_figure seen from inside SARO: %.0f degrees, line on the map %d"),Az,bLine);
    }
    // N1110-5: the finding, the gear and the thought are its script's (horizon_figure_gone); the old line only if the script cannot play
    FS47EventCtx Gone;Gone.Words.Add(TEXT("clock"),S47Hap::ClockText(Now.Clock));Gone.Words.Add(TEXT("dir"),Way);
    if(!S47EventScript::Play(M,TEXT("horizon_figure_gone"),Gone))
     F->RecordEvidence(FString::Printf(TEXT("horizon_figure_d%d"),F->Day()),FString::Printf(TEXT("At %s a figure stood on the rise to the %s, a long way off, dead still. Then there was nobody on the rise."),*S47Hap::ClockText(Now.Clock),*Way));
   }
  }
  if(Now.Age>=Now.Len)EndEvent(Now.Stage>0);
  return true;
 }
 // N1110 (N1110-3): the camera moments: what is drawn, for how long, and that it was seen. The script has the rest (S47EventScript).
 if(Id==TEXT("eyes_window")||Id==TEXT("beam_figure")||Id==TEXT("dish_lights"))
 {
  const bool bEyes=Id==TEXT("eyes_window"),bFigure=Id==TEXT("beam_figure");
  // Gone (with the view taken): the eyes while the view is still closed in on them, the figure as the lamp steadies, the lights the moment the view lands.
  const double Lead=bEyes||bFigure?S47Hap::SilenceLead:0.; // N1110: their scripts open with the night going quiet, and the sight comes after
  // PHOTO-OWN-20261120 (S47PhotoOwn.h): with the view left to the player each stands a little longer, the figure the longest.
  const bool bOwnFind=S47PhotoOwn::OwnFind();
  double GoneAt=Lead+S47PhotoOwn::SightSecs(Id,bOwnFind);
  FProp* P=Prop(bEyes?FString(TEXT("eyes")):bFigure?S47Hap::ShadeKind(Now.Variant):FString(TEXT("lander")));
  if(bFigure){FVector Ground;if(WorldOf(Now.X,Now.Z,Ground))Now.At=Ground;}
  const FVector To=Feet-Now.At;
  const double Off=FVector2D(To.X,To.Z).Size();
  const FS47Cam Cam=FS47Cam::Of(M->Player);
  const bool bInView=S47PhotoOwn::InView(Cam.Pos,Cam.Forward,Now.At+FVector(0,bFigure?1.4:0.,0));
  if(bFigure)
  {
   // Stage: 0 before it is drawn, 1 standing, 2 gone, 3 its thought and finding said (beam_figure_gone).
   if(Now.Stage==0&&Now.Age>=Lead)
   {
    Now.Stage=1;
    // The player's own: one step in the gravel where it stands, so that the ear has the way to it (no line, no pointer).
    if(bOwnFind&&A){FS47Sound O;O.At=Now.At+FVector(0,.1,0);O.Gain=.5f;O.Lp=2400;A->Sfx(TEXT("stepGravel2"),O);}
   }
   if(Now.Stage==1)
   {
    // A flash since it began: the album has a new frame, and that frame was lit.
    const FS47Album* Album=M->Night?M->Night->Album.Get():nullptr;
    if(Album&&Now.Dir.Y<0&&Album->Shots().Num()>int32(Now.Dir.X)&&Album->Shots().Last().bFlash)Now.Dir.Y=Now.Age;
    if(bOwnFind&&bInView&&Now.Dir.Z<1){Now.Dir.Z=1;Noticed(Id,Off,TEXT("sight"));}
    if(!bOwnFind&&Now.Dir.Z<1&&Now.Age>=Lead+.5){Now.Dir.Z=1;Noticed(Id,Off,TEXT("sight"));} // (the snap turned the view onto it)
    if(S47PhotoOwn::FigureGone(Now.Age-Lead,Off,Now.Dir.Y>=0?Now.Age-Now.Dir.Y:-1.,bOwnFind))
    {
     Now.Stage=2;Now.Yaw=Now.Age;
     UE_LOG(LogS47Happen,Display,TEXT("S47: happening beam_figure: gone after %.1f s standing, the player %.0f m off, %s%s"),Now.Age-Lead,Off,Now.Dir.Z>=1?TEXT("seen"):TEXT("never in view"),Now.Dir.Y>=0?TEXT(", a flash fired"):TEXT(""));
    }
   }
   // Its thought and finding (beam_figure_gone): the player's own a moment after it went and only if it was in view; with the view
   // taken at 5.4 s as the script had them.
   if(Now.Stage==2&&(bOwnFind?Now.Age>=Now.Yaw+.7:Now.Age>=5.4))
   {
    Now.Stage=3;
    if(!bOwnFind||Now.Dir.Z>=1){FS47EventCtx Gone;Gone.Words.Add(TEXT("clock"),S47Hap::ClockText(Now.Clock>0?Now.Clock:F->Clock()));S47EventScript::Play(M,TEXT("beam_figure_gone"),Gone);}
    if(bOwnFind)Now.Len=FMath::Min(Now.Len,Now.Age+1.5);
   }
   if(P){PoseProp(*P,Now.At,FMath::Atan2(To.X,To.Z));ShowProp(*P,Now.Stage==1);}
   if(Now.Age>=Now.Len)EndEvent(true);
   return true;
  }
  if(P){PoseProp(*P,Now.At,bEyes?FMath::Atan2(To.X,To.Z):0.);ShowProp(*P,Now.Age>=Lead&&Now.Age<GoneAt);}
  // Seen: the eyes are at the pane the player looks out of; the lights with the view taken as the snap lands, and the player's own
  // once they are in view (PHOTO-OWN-20261120). Noticed once.
  if(Now.Stage==0&&Now.Age>=Lead+(bEyes?.4:4.5)&&(bEyes||!bOwnFind||(bInView&&Now.Age<GoneAt))){Now.Stage=1;Noticed(Id,Off,TEXT("sight"));}
  if(Now.Age>=Now.Len)EndEvent(true);
  return true;
 }
 if(Id==TEXT("road_glimpse"))
 {
  // Across from its shoulder to the other in the lights, far ahead (S47RoadGlimpse::CrossX: + toward the driver's right, which is
  // road-local -z's way round: -Now.Yaw), and gone at the far side or once the truck is near, whichever comes first.
  const FString Kind=TEXT("glimpse_")+Now.Variant;
  FProp* P=Prop(Kind);
  // ANCHOR-ROAD-20261203 (S47RoadAnchors, road:county_bend): on its approach to the bend out of sight with its clock still; in its
  // stop on the crown held for the driver's gaze (at most BendStandMaxS; the truck comes on, and GoneWithin ends it as ever). Given
  // up (the truck turned or past, or the wait over): put back AheadM ahead of the truck, or the player on foot, by the heading now.
  S47RoadAnchors::FGlimpseDo BendDo;
  const bool bBendWatch=S47RoadAnchors::GlimpseWatching(Now.Serial);
  if(bBendWatch)
  {
   double Bx=0,Bz=0,Bv=0;const bool bHwy=OnHighway(Bx,Bz,Bv);
   // The way along the highway the truck (or the player) faces now: +1 south, -1 north (as BeginMore measures it, ten metres on).
   double DirNow=Now.Yaw;
   {
    const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr;
    FVector From=PlayerAt(),Ahead=FVector::ZeroVector;
    if(D)Ahead=FVector(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));
    else if(M->Player){const FVector E=M->Player->EyeUE();Ahead=S47Three::ToThree(E+M->Player->ForwardUE()*100.)-S47Three::ToThree(E);Ahead.Y=0;}
    if(!Ahead.IsNearlyZero())
    {
     Ahead=Ahead.GetSafeNormal();DirNow=Ahead.Z<0?-1.:1.;
     double Ax=0,Az=0,Px=0,Pz=0;if(RoadOfWorld(From,Px,Pz)&&RoadOfWorld(From+Ahead*10.,Ax,Az)&&!FMath::IsNearlyEqual(Az,Pz,.5))DirNow=Az<Pz?-1.:1.;
    }
   }
   bool bOn0=false,bStand0=false;S47RoadGlimpse::CrossX(Glimpse,Now.Age,&bOn0,&bStand0);
   BendDo=S47RoadAnchors::StepGlimpse(M,Dt,Now.Serial,bHwy,Bz,DirNow,bStand0);
   if(BendDo.bHold)Now.Age=FMath::Max(0.,Now.Age-Dt);
   if(BendDo.bBack){double Px=0,Pz=0;if(PlayerRoad(Px,Pz)){Now.Yaw=DirNow;Now.Z=Pz+DirNow*Glimpse.AheadM;}}
   // Shown from now: its thought (held back at its start, StartEvent) and the clock its record keeps are this moment's.
   if(BendDo.bShows){Now.Clock=F->Clock();S47Thoughts::Think(M,TEXT("road_glimpse"));}
  }
  const double Right=-Now.Yaw;
  bool bOn=false,bStand=false;
  const double X=S47RoadGlimpse::CrossX(Glimpse,Now.Age,&bOn,&bStand)*Right;
  // SCEN-READABLE-20261121: on its run out it keeps pace with the truck, PaceM ahead (the stop and the bolt stand where it stopped).
  double PaceV=0;
  if(S47RoadGlimpse::Pacing(Glimpse,Now.Age)){double Hx=0,Hz=0;if(OnHighway(Hx,Hz,PaceV))Now.Z=Hz+Now.Yaw*Glimpse.PaceM;}
  FVector At;const bool bHere=WorldOf(X,Now.Z,At);
  if(bHere)Now.At=At;
  const double Away=bHere?AwayFrom(At):1e9;
  const double GoneWithin=Glimpse.PaceM>0?FS47CattleGuard::NearM:S47RoadGlimpse::GoneWithinM;
  const bool bShow=bHere&&bOn&&Now.Stage==0&&Away>GoneWithin&&!BendDo.bHide;
  if(P&&bHere)
  {
   // Facing its way across; the tall one, in its stop on the crown, turned to the lights.
   double Yaw=0;FVector Next;
   if(bStand){const FVector To=PlayerAt()-At;Yaw=FMath::Atan2(To.X,To.Z);}
   else if(WorldOf(X-Glimpse.Side*Right,Now.Z+Now.Yaw*FMath::Abs(PaceV)*S47RoadGlimpse::RunOutSeconds(Glimpse)/S47RoadGlimpse::EdgeM,Next))Yaw=FMath::Atan2(Next.X-At.X,Next.Z-At.Z);
   // (RIG-NORDIC-COSMIC-20261122: on its own rig its steps are its run's, not the drawn bob's)
   PoseProp(*P,At+FVector(0,P->Rig&&P->Rig->Drawn()?0.:S47RoadGlimpse::Bob(Glimpse,Now.Age),0),Yaw);
  }
  if(P)ShowProp(*P,bShow);
  // In the truck's lights (their near throw, or the far reach straight ahead): its far beam, from the lamps, the pair's 2 x 4200 cd
  // (S47Truck PlaceHeadlights) as their cone has it at that bearing, in over 40 to 50 m where the spots themselves end.
  bool bBeam=false;
  const double Head=Glimpse.Body==S47RoadGlimpse::EBody::Low?.5:1.5;
  {
   FS47Truck* T=bShow&&Driving()?M->World->CabTruck():nullptr;
   const FS47DriveController* D=T?M->World->CabDrive():nullptr;
   double Cd=0;FVector Lamp=FVector::ZeroVector,Flat=FVector::ZeroVector;
   if(D)
   {
    const FVector Ahead(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading));Flat=FVector(At.X-D->Pos.X,0,At.Z-D->Pos.Z);
    const double Deg=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Ahead,Flat.GetSafeNormal()),-1.,1.)));
    bBeam=M->World->Trouble.Dim>.5&&T->Beam()>.01&&S47RoadGlimpse::InBeam(Flat.Size(),Deg);
    Lamp=T->LocalToWorld(FVector(0,.8435,-2.65));
    if(bBeam)Cd=2.*4200.*T->Beam()*(1.-FMath::SmoothStep(10.,21.,Deg))*(Glimpse.PaceM>0?FMath::SmoothStep(20.,30.,Flat.Size())*FS47CattleGuard::Sheen:FMath::SmoothStep(40.,50.,Flat.Size()));
   }
   if(USpotLightComponent* Sp=P?P->FarBeam.Get():nullptr)
   {
    const bool bLit=Cd>1.;
    if(bLit)
    {
     const FVector Aim=At+FVector(0,Head*.6,0);const double Dist=FMath::Max(1.,(Aim-Lamp).Size());
     // Narrow, onto the body alone (nothing else is on its channel); its reach twice the distance, so the falloff is the lamps'.
     const float Cone=float(FMath::RadiansToDegrees(FMath::Atan(4./Dist)))+1.f;
     Sp->SetWorldLocationAndRotation(S47Three::ToUE(Lamp),(S47Three::ToUE(Aim)-S47Three::ToUE(Lamp)).Rotation());
     Sp->SetOuterConeAngle(Cone);Sp->SetInnerConeAngle(Cone*.75f);Sp->SetAttenuationRadius(float(Dist*200.));Sp->SetIntensity(float(Cd));
    }
    else Sp->SetIntensity(0);
    if(Sp->IsVisible()!=bLit)Sp->SetVisibility(bLit);
   }
   // SCEN-READABLE-20261121: the cattle guard's crossing, its hide catching the lights (an unlit sheen on the body alone).
   if(P)PropSheen(*P,0xffe2b8,Glimpse.PaceM>0&&bShow?float(FS47CattleGuard::SheenGlow*FMath::Clamp(Cd/(2.*4200.*FS47CattleGuard::Sheen),0.,1.)):0.f);
  }
  // Seen: lit by that beam (the shade's near-black stays dark in it), glowing of itself (the Cosmic one), or against the sky, with
  // nothing between.
  // ANCHOR-ROAD-20261203: with the bend's gaze line open the light rule is asked every frame it is shown (the gaze counts only then).
  bool bLitNow=false;
  if(bShow&&(!Now.bSeen||bBendWatch))
  {
   const bool bOwn=(bBeam&&Now.Variant!=TEXT("shadow"))||Now.Variant==TEXT("cosmic");
   bLitNow=SeenLit(At+FVector(0,Head,0),S47RoadGlimpse::BeamFarM+5,32,bOwn?LitOwn:(LitGround|LitSky),*Kind);
   if(bLitNow&&!Now.bSeen){Now.bSeen=true;Noticed(TEXT("road_glimpse"),Away,TEXT("sight"));}
  }
  if(bBendWatch)S47RoadAnchors::WatchGlimpse(M,Dt,Now.Serial,bShow,At,Head,bLitNow);
  if(Now.Stage==0&&!BendDo.bHide&&(!bOn||Away<=GoneWithin))
  {
   Now.Stage=1;Now.Len=FMath::Min(Now.Len,Now.Age+.1);
   S47RoadAnchors::EndGlimpse(Now.Serial); // ANCHOR-ROAD-20261203: its gaze line, if the bend held it
   if(Now.bSeen)
   {
    F->RecordEvidence(FString::Printf(TEXT("road_glimpse_d%d"),F->Day()),S47RoadGlimpse::Record(Glimpse,S47Hap::ClockText(Now.Clock)));
    Deed(S47RoadGlimpse::Deed(Glimpse));
   }
   // Some nights it leaves prints going off the far shoulder, there the next day (StepSites finds them, PlaceSites draws them).
   if(Glimpse.bTracks)
   {
    LeaveRoadTracks(FS47FreeformSession::NightOf(Now.Clock),Now.Serial,Now.Z,-Glimpse.Side*Right,Glimpse.Body==S47RoadGlimpse::EBody::Low);
   }
   UE_LOG(LogS47Happen,Display,TEXT("S47: happening road_glimpse (%s) %s, the truck %.0f m off at the end%s"),*Now.Variant,Now.bSeen?TEXT("seen"):TEXT("not seen"),Away,Glimpse.bTracks?TEXT(", prints left on the shoulder"):TEXT(""));
  }
  if(Now.Age>=Now.Len)EndEvent(Now.bSeen);
  return true;
 }
 if(Id==TEXT("room6_tv"))
 {
  const bool bWindow=Now.Variant==TEXT("window");
  if(FProp* P=Prop(TEXT("tvlight")))
  {
   PoseProp(*P,Now.At,0);ShowProp(*P,true);
   if(!P->Parts.IsEmpty())Room6Card(*P,bWindow);
   // From off the window is bigger and flickers as a screen of snow does, slowly (two swells a second at most): lit enough to read from the road.
   const float Swell=bWindow?float(1.5+.7*FMath::Sin(Now.Age*2.3)+.3*FMath::Sin(Now.Age*1.1+1.)):0.f;
   for(FProp::FLamp& L:P->Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetIntensity(bWindow?L.Lumens*Swell*3.f:L.Lumens*FMath::FRandRange(.4f,1.f));
  }
  if(bWindow&&Now.Stage==0&&SeenLit(Now.At+FVector(0,.5,0),S47M1::Room6Seen()?700:1000,45,LitOwn,TEXT("tvlight")))
  {
   // Room 6's window, lit blue-white and flickering, seen from the road: nothing said, nobody at it.
   Now.Stage=1;Now.bSeen=true;Noticed(TEXT("room6_tv"),AwayFrom(Now.At),TEXT("sight"));
   // ROOM6-FREEFORM-20261122 (A9, s47.motel.Room6): once the player has been in room 6, the record says whose window it is
   F->RecordEvidence(FString::Printf(TEXT("room6_tv_d%d"),F->Day()),FS47Predecessor::Room6WindowRecord(S47Hap::ClockText(F->Clock()),FS47Predecessor::Room6On()&&F->Predecessor.IsValid()&&F->Predecessor->Room6Opened()));
   Deed(TEXT("You saw the window of room 6 flicker from the road."));
  }
  if(Now.Stage==0&&FVector2D::Distance(FVector2D(Now.At.X,Now.At.Z),FVector2D(Feet.X,Feet.Z))<12)
  {
   // The door open a crack, the snow's light on it and its hiss (the room's television): nothing said.
   Now.Stage=1;Noticed(TEXT("room6_tv"),AwayFrom(Now.At),TEXT("sight"));
   F->RecordEvidence(FString::Printf(TEXT("room6_tv_d%d"),F->Day()),FString::Printf(TEXT("At %s the door of room 6 at the motel stood open a crack, the TV inside showing nothing but snow."),*S47Hap::ClockText(F->Clock())));
  }
  if(Now.Age>=Now.Len)EndEvent(Now.Stage>0);
  return true;
 }
 if(Id==TEXT("town_blackout")||Id==TEXT("array_burst"))
 {
  if(Id==TEXT("town_blackout")&&Now.Variant==TEXT("horizon"))return StepGlowOut();
  if(Now.Age>=Now.Len)EndEvent(true);
  return true;
 }
 if(Id==TEXT("animals_flee"))
 {
  // PLAYTEST-D74-20261115: a covey goes up out of the brush ahead first (FS47Animals' quail, their wings heard), then three jackrabbits
  // bound past, all one way, flat out; the thought and the note once they have gone by, not before.
  if(FProp* P=Prop(TEXT("rabbits")))
  {
   const FVector At=Now.At+Now.Dir*(Now.Age*S47Hap::HareSpeed);double X=0,Z=0;FVector Ground=At;
   if(RoadOfWorld(At,X,Z))WorldOf(X,Z,Ground);
   const TArray<S47Hap::FPiece> Spec=S47Hap::RabbitParts();
   for(int32 I=0;I<P->Parts.Num()&&I<Spec.Num();++I)
   {
    const int32 H=I/S47Hap::HarePieces;
    P->Parts[I].At=Spec[I].At+FVector(0,S47Hap::HareHop(Now.Age,H),0);P->Parts[I].Pitch=Spec[I].Pitch+(I%S47Hap::HarePieces<3?S47Hap::HareTilt(Now.Age,H):0.);
   }
   P->bPosed=false;PoseProp(*P,Ground,FMath::Atan2(Now.Dir.X,Now.Dir.Z));ShowProp(*P,Now.Age<6.);
   // each lands with a soft thump, heard near (the falloff takes the far ones)
   if(A)for(int32 H=0;H<S47Hap::Hares;++H)if(S47Hap::HareLanded(Now.Age-Dt,Now.Age,H)&&FVector::Dist(Ground,Feet)<28)
   {FS47Sound O;O.At=Ground;O.Gain=.16f;O.Lp=750;O.Rate=FMath::FRandRange(.9f,1.2f);A->Sfx(TEXT("thudSoft"),O);}
  }
  if(Now.Stage==0&&Now.Age>.3)
  {
   Now.Stage=1;
   FString Why;
   if(M->Animals&&M->Animals->Warn(true,Now.At,0,Why))Now.Variant=TEXT("quail");
   if(A){FS47Sound O;O.At=Now.At+Now.Dir*8;O.Gain=.2f;O.Rate=1.4f;O.Dest=TEXT("outdoor");A->Sfx(TEXT("gust"),O);} // (INDOOR-QUIET-20261120)
  }
  if(Now.Stage==1&&Now.Age>3.6)
  {
   Now.Stage=2;
   F->RecordEvidence(FString::Printf(TEXT("animals_flee_d%d"),F->Day()),FString::Printf(TEXT("At %s%s three jackrabbits went past me all one way, toward the %s, flat out, and not one looked at me."),*S47Hap::ClockText(Now.Clock),Now.Variant==TEXT("quail")?TEXT(" a covey of quail went up out of the brush ahead, and then"):TEXT(""),*DirectionFrom(Feet,Feet+Now.Dir*10)));
   S47Thoughts::Think(M,TEXT("animals_flee"));
  }
  if(Now.Age>=Now.Len)EndEvent(true);
  return true;
 }
 if(Id==TEXT("car_light"))
 {
  // The light stands over where the truck died. Stay in the cab and it goes; get out under it and it comes down (StepWatch: stage 8),
  // or, when the night's rules will not have it, goes up (stage 7).
  FProp* P=Prop(TEXT("lander"));
  if(P){PoseProp(*P,Now.At+FVector(0,38,0),Now.Age*.2);ShowProp(*P,Now.Age<Now.Len-1&&Now.Stage<7);}
  if(Now.Stage<7){M->World->Trouble.Dim=.25;bDimmed=true;}
  if(Now.Age>=Now.Len||Now.Stage>=7)
  {
   M->World->Trouble.Dim=1;bDimmed=false;
   // N1110-5: kept by its script (car_light_end); the old line only if the script cannot play
   const FString Outcome=Now.Stage==0?TEXT(" I stayed in the cab, and after about twenty seconds it went up."):Now.Stage==7?TEXT(" I got out under it, and it went up."):TEXT(" I got out under it.");
   FS47EventCtx Left;Left.Words.Add(TEXT("clock"),S47Hap::ClockText(Now.Clock));Left.Words.Add(TEXT("outcome"),Outcome);
   if(!S47EventScript::Play(M,TEXT("car_light_end"),Left))
    F->RecordEvidence(FString::Printf(TEXT("car_light_d%d"),F->Day()),FString::Printf(TEXT("At %s a white light stood over the truck on the road and the engine died under it.%s"),*S47Hap::ClockText(Now.Clock),*Outcome));
   Deed(Now.Stage==0?TEXT("You sat in the truck under the light and did not get out."):TEXT("You got out of the truck under the light."));
   EndEvent(true);
  }
  return true;
 }
 if(Id==TEXT("dust_devil"))
 {
  FProp* P=Prop(TEXT("devil"));
  if(P){PoseProp(*P,Now.At,Now.Age*2.4);ShowProp(*P,Now.Stage<2);}
  // NIAGARA-PASS-20261116: its dust column, leaning a little as it wanders on the spot
  if(P)if(UNiagaraComponent* Fx=P->Devil.Get();Fx&&Now.Stage<2)S47FxPass::Apply(Fx,S47FxPass::DevilFrame(1,3.2,FVector(FMath::Sin(Now.Age*.3)*150,FMath::Cos(Now.Age*.23)*120,0),S47FxPass::Tier(M)));
  const double Away=FVector2D::Distance(FVector2D(Now.At.X,Now.At.Z),FVector2D(Feet.X,Feet.Z));
  if(Now.Stage==0&&SeenLit(Now.At+FVector(0,3,0),200,20,LitGround|LitSky,TEXT("devil")))
  {
   Now.Stage=1;Noticed(TEXT("dust_devil"),Away,TEXT("sight"));
   F->RecordEvidence(FString::Printf(TEXT("dust_devil_d%d"),F->Day()),FString::Printf(TEXT("At %s a dust devil stood out on the flat to the %s, turning, and did not move. There was no wind at all."),*S47Hap::ClockText(Now.Clock),*DirectionFrom(Feet,Now.At)));
  }
  if(Now.Stage<2&&Away<22){Now.Stage=2;Now.Len=Now.Age+.5;if(A){FS47Sound O;O.At=Now.At;O.Gain=.4f;O.Dest=TEXT("outdoor");A->Sfx(TEXT("gust"),O);}Noticed(TEXT("dust_devil"),Away,TEXT("sound"));}
  if(Now.Age>=Now.Len)EndEvent(Now.Stage>0);
  return true;
 }
 // NIGHT31-PLACES-20261114
 if(PlaceDef(Id))return StepPlace(Dt);
 if(Id==S47ArcadeWakes::Id)return StepArcade(Dt); // ARCADE-WAKES-20261122
 return false;
}
void FS47Happenings::UsePhone()
{
 if(Now.Id!=TEXT("phone_empty")||Now.Stage>0||!M->Freeform)return;
 auto* F=M->Freeform.Get();
 Now.Stage=1;Now.Len=Now.Age+2;
 if(M->Audio){FS47Sound O;O.At=Now.At;O.Gain=.35f;M->Audio->Sfx(M->Audio->Or(TEXT("radio_static"),TEXT("lic:line_hush")),O);}
 Noticed(TEXT("phone_empty"),AwayFrom(Now.At),TEXT("the hand"));
 F->RecordEvidence(FString::Printf(TEXT("phone_empty_d%d"),F->Day()),FString::Printf(TEXT("At %s the phone at %s rang with nobody there to answer it. When I picked it up there was a hiss on the line, a long way off, and nothing else."),*S47Hap::ClockText(F->Clock()),*Now.Title));
 Deed(FString::Printf(TEXT("You picked up the phone at %s."),*Now.Title));
}

// ---------------------------------------------------------------- unease (URO.md, TODO UNEASE-20261108)
int32 FS47Happenings::UneaseCount(){return UE_ARRAY_COUNT(S47Hap::UneaseDefs);}
const TCHAR* FS47Happenings::UneaseId(int32 I){return I>=0&&I<UneaseCount()?S47Hap::UneaseDefs[I].Id:TEXT("");}
const TCHAR* FS47Happenings::UneaseTitle(int32 I){return I>=0&&I<UneaseCount()?S47Hap::UneaseDefs[I].Title:TEXT("");}
void FS47Happenings::PlanUnease(int32 Night)
{
 auto* F=M->Freeform.Get();
 if(UneaseNight!=Night){UneaseNight=Night;UneaseDone.Reset();}
 const int32 Seed=F->Seed();
 // Tonight's order, from the seed: the first two or three are wanted, the rest stand by for where the player is.
 UneasePool.Reset();for(int32 I=0;I<UneaseCount();++I)UneasePool.Add(I);
 // From the seed, and what came in the last three nights at the back: a repeat is a little different each time, and rarer.
 const auto Recent=[this,Night](int32 I){const int32* Last=UneaseLast.Find(I);return Last&&*Last<Night&&*Last>=Night-3;};
 UneasePool.Sort([Seed,Night,&Recent](int32 A,int32 B)
 {
  const bool RA=Recent(A),RB=Recent(B);if(RA!=RB)return !RA;
  return FS47NightRhythm::Roll(Seed,Night,0x55520000u+uint32(A))<FS47NightRhythm::Roll(Seed,Night,0x55520000u+uint32(B));
 });
 const float Many=FS47NightRhythm::Roll(Seed,Night,0x554e5754u);
 // M7, the rhythm review: as many in the first week as in the fourth was flat. One a night in the first week, two in the second,
 // then up to three and four toward the end.
 // UNEASE-20261114 (URO.md): never more than three, two on a calm night (UneaseWantFor).
 UneaseWant=UneaseWantFor(Night,Many,F->QuietNight(Night));
 UneaseAt.Reset();
 // Spread from half past eight to half past five, so they do not all fall in one hour.
 // D45-20261110 (D45-26): the first night's one before midnight, between 22:00 and 23:15 and not on top of the burst
 // (FirstUneaseHour), so that an operator who keeps indoors meets it; the later nights as before.
 if(Night==1&&UneaseWant==1)UneaseAt.Add(FirstUneaseHour(Seed));
 // WEEK-CURVE-20261122: in the first week the evening's and one in SARO's quiet hole (00:00 to 02:00), a calm night's in 23:00 to 01:30
 else if(S47WeekCurve::UneaseHours(Seed,Night,UneaseWant,F->QuietNight(Night),Night==1?FirstUneaseHour(Seed):-1.,UneaseAt)){}
 else for(int32 K=0;K<UneaseWant;++K)UneaseAt.Add(20.5+(K+.2+.6*FS47NightRhythm::Roll(Seed,Night,0x55415400u+uint32(K)))*9./UneaseWant);
 UE_LOG(LogS47Happen,Display,TEXT("S47: unease night %d: %d wanted, first %.2f h, done already %d"),Night,UneaseWant,UneaseAt.Num()?FMath::Fmod(UneaseAt[0],24.):-1.,UneaseDone.Num());
 // UNEASE-WARN-20261117: now and then one of them goes ahead of a real event drawn tonight (DrawUneaseWarn).
 {
  TMap<FString,int32> FromDays;TSet<FString> DoneToday;
  for(const auto& KV:Plan)
  {
   if(M->Rhythm)if(const FS47RhythmEvent* E=M->Rhythm->Data().Find(FName(*KV.Key)))FromDays.Add(KV.Key,E->FromDay);
   if(const int32* Last=LastDays.Find(KV.Key);Last&&*Last==F->Day())DoneToday.Add(KV.Key);
  }
  // Not drawn again on a Continue after tonight's has come (saved "uneaseWarned").
  const float WeekDanger=FS47FreeformSession::DirectionOn()&&M->Rhythm?M->Rhythm->Data().Week(Night).Danger:1.f; // LOOP-DIRECTION-20261120
  UneaseWarn=UneaseWarnedNight==Night?FUneaseWarn():DrawUneaseWarn(Seed,Night,Plan,FromDays,DoneToday,UneaseLast,UneaseOnce,UneaseDone,WeekDanger);UneaseWarnTry=0;bWarnTry=false;
  if(UneaseWarn.IsSet())UE_LOG(LogS47Happen,Display,TEXT("S47: unease night %d: a forewarning of %s (%s) from %s"),Night,*UneaseWarn.Event,
   *S47Hap::ClockText(FMath::Fmod(UneaseWarn.EventAt,24.)*3600.),*S47Hap::ClockText(FMath::Fmod(UneaseWarn.At,24.)*3600.));
 }
}
void FS47Happenings::StepUnease(double Dt)
{
 auto* F=M->Freeform.Get();
 const double Clock=F->Clock();
 // When the last danger began (not right after one), and where the player has been (for the chair, the door, the frost).
 const int32 DangerNow=F->Director?F->Director->DangerTonight():0;
 if(DangerNow>DangerSeen)DangerClock=Clock;
 DangerSeen=DangerNow;
 const bool bDrive=Driving(),bIn=!Outdoors()&&!bDrive;
 const bool bSaroIn=bIn&&M->Web->Area()==TEXT("saro");
 if(!bIn&&!bDrive){if(OutsideSince<0)OutsideSince=Clock;}
 if(FS47Truck* T=M->World->TruckHere();T&&!bDrive)
 {
  const double Far=FVector2D::Distance(FVector2D(T->Position.X,T->Position.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
  if(Far>40&&TruckAwaySince<0)TruckAwaySince=Clock;
 }
 if(Uneasy.I>=0)StepUneasy(Dt,NightPace());
 // The chair stays where it was put until the player leaves the control room.
 if(bChairUp&&M->Space!=TEXT("room")){if(FProp* P=FindProp(TEXT("chair")))ShowProp(*P,false);bChairUp=false;}
 const bool bEnteredTruck=bDrive&&!bWasDriving,bEnteredSaro=bSaroIn&&!bWasIndoors;
 const bool bNearTruck=[&]{FS47Truck* T=M->World->TruckHere();return T&&!bDrive&&FVector2D::Distance(FVector2D(T->Position.X,T->Position.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z))<9;}();
 bWasDriving=bDrive;bWasIndoors=bSaroIn;
 // Back within reach of the truck after a while away: its own stamp for the hood and the tracks (BeginMore), not the unease's,
 // and kept whatever the rules (a test of the hood walks away and back).
 if(bNearTruck&&TruckAwaySince>=0){ReturnedAt=Paced;ReturnedAway=Clock-TruckAwaySince;}
 if(bNearTruck)TruckAwaySince=-1;
 if(!F->RulesLive()||F->InTutorial()||UneasePool.IsEmpty())
 {
  if(!bIn)OutsideSince=OutsideSince<0?Clock:OutsideSince;else if(bSaroIn)OutsideSince=-1;
  return;
 }
 const double H=HourOfNight(Clock);
 const bool bSlot=UneaseDone.Num()<FMath::Min(UneaseWant,UneaseMost)&&UneaseAt.IsValidIndex(UneaseDone.Num())&&H>=UneaseAt[UneaseDone.Num()]&&H<29.8;
 FString Why;
 // What waits for a moment: getting into the truck, coming back into SARO after a while out, walking back up to the truck.
 if(bSlot&&Uneasy.I<0)
 {
  if(bEnteredTruck&&!UneaseDone.Contains(14)&&FireUnease(14,false,Why)){}
  else if(bEnteredSaro&&OutsideSince>=0&&Clock-OutsideSince>=600&&!UneaseDone.Contains(11)&&FireUnease(11,false,Why)){}
  else if(!UneaseDone.Contains(12)&&TruckAwaySince>=0&&Clock-TruckAwaySince>=900&&[&]
  {
   // Coming back to it with it in sight: its cab is lit.
   FS47Truck* T=M->World->TruckHere();if(!T||bDrive)return false;
   const double Far=FVector2D::Distance(FVector2D(T->Position.X,T->Position.Z),FVector2D(M->Player->Pos.X,M->Player->Pos.Z));
   return Far>10&&Far<60&&Seen(T->Position+FVector(0,1.2,0),70,30);
  }()&&FireUnease(12,false,Why)){}
 }
 if(bSaroIn)OutsideSince=-1;
 StepWarnFollow(Clock); // LOOP-DIRECTION-20261120: a forewarning given is followed by something tonight
 // UNEASE-WARN-20261117: tonight's forewarning (UneaseWarnStep): from its hour until five minutes before the event; let go at once
 // when the event has come or gone from the plan, tonight's want is spent, or the gap after the last piece outlasts its window. The
 // night's own (and the floor's unease) wait in the three quarters of an hour before it, so as not to spend it or its gap first.
 {
  const EUneaseWarnStep Ws=UneaseWarnNow(Clock);
  if(Ws==EUneaseWarnStep::LetGo)
  {
   UneaseWarn.bDone=true;
   UE_LOG(LogS47Happen,Display,TEXT("S47: unease forewarning of %s let go (no room left before it, or it has come or gone)"),*UneaseWarn.Event);
  }
  else if(Ws==EUneaseWarnStep::Try&&Uneasy.I<0&&Paced>=UneaseWarnTry)
  {
   UneaseWarnTry=Paced+4;
   const int32 Nt=FS47FreeformSession::NightOf(Clock);
   const double* EvAt=Plan.Find(UneaseWarn.Event);
   if(EvAt&&UneaseWarnRoom(Nt,UneaseWant,UneaseNight==Nt?UneaseDone.Num():0,F->QuietNight(Nt),0,UneaseClock,Clock))
   {
    const double EvHour=*EvAt;
    bWarnTry=true;
    for(const int32 I:UneaseWarn.Pieces)if(!UneaseDone.Contains(I)&&FireUnease(I,false,Why))
    {
     UneaseWarn.bDone=true;UneaseWarnedNight=Nt;
     if(FS47FreeformSession::DirectionOn()){WarnFollowEvent=UneaseWarn.Event;WarnFollowAt=EvHour;WarnFollowNight=Nt;WarnFollowTry=0;} // LOOP-DIRECTION-20261120
     UE_LOG(LogS47Happen,Display,TEXT("S47: unease %d forewarns %s at %s"),I+1,*UneaseWarn.Event,*S47Hap::ClockText(FMath::Fmod(EvHour,24.)*3600.));
     break;
    }
    bWarnTry=false;
   }
  }
  if(UneaseWarnHeld(Ws))return;
 }
 // Otherwise, once its hour has come, the first in tonight's order that fits where the player is, every few seconds until one does.
 if(!bSlot||Uneasy.I>=0||Paced<UneaseTry)return;
 UneaseTry=Paced+4;
 for(const int32 I:UneasePool)
 {
  if(UneaseDone.Contains(I)||I==11||I==12||I==14)continue;
  if(FireUnease(I,false,Why))return;
 }
}
bool FS47Happenings::FireUnease(int32 I,bool bForced,FString& Why)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->Active()||!M->IsFreeform()||!M->Player||!M->World||!M->Web){Why=TEXT("Freeform only");return false;}
 if(I<0||I>=UneaseCount()){Why=TEXT("no such thing");return false;}
 const FString Id=UneaseId(I);
 const double Clock=F->Clock();
 if(Uneasy.I>=0)EndUneasy();
 if(!bForced)
 {
  if(UneaseDone.Contains(I)){Why=TEXT("already tonight");return false;}
  if(UneaseOnce.Contains(Id)){Why=TEXT("once in a game, and it has been");return false;}
  // UNEASE-20261114 (URO.md): the night's cap, never the same piece two nights running, and a gap after the last one.
  {
   const int32 Nt=FS47FreeformSession::NightOf(Clock);
   if(!UneaseMayCome(Nt,UneaseNight==Nt?UneaseDone.Num():0,F->QuietNight(Nt),UneaseLast.FindRef(I),UneaseClock,Clock,&Why))return false;
  }
  // Never on top of something else, nor a moment after anything began, of this or any other system.
  if(!Now.Id.IsEmpty()){Why=TEXT("something else is on");return false;}
  const double Since=M->Rhythm?Clock-M->Rhythm->LastStart():1e9;
  if(Since<300+300*FS47NightRhythm::Roll(F->Seed(),int32(Clock/600.),0x55475031u)){Why=TEXT("something else began a moment ago");return false;}
  // The strong ones (your name, the note) not before the third week (M7: they were the same from the sixth night as on the last)
  // unless the player has been taken, and only in a quiet stretch.
  if((I==2||I==19)&&FS47FreeformSession::NightOf(Clock)<S47WeekCurve::StrongUneaseFrom(I==2)&&F->TimesTaken()<=0){Why=TEXT("too early in the game for that one");return false;} // (WEEK-CURVE-20261122: your name from week 2)
  if((I==2||I==19)&&Since<20*60){Why=TEXT("not quiet enough for that one");return false;}
  // Not just after a danger, nor on top of one, nor just before their hours begin.
  if(DangerSeen>0&&Clock-DangerClock<20*60){Why=TEXT("too soon after a danger");return false;}
  if(M->Rhythm)
  {
   const FS47RhythmNow N=M->Rhythm->ReadNow();
   if(!N.Busy.IsNone())if(const FS47RhythmEvent* E=M->Rhythm->Data().Find(N.Busy))if(E->Level==ES47RhythmLevel::Danger){Why=TEXT("a danger is on");return false;}
  }
  const int32 Night=FS47FreeformSession::NightOf(Clock);
  const double Start=F->BodyStartHour(Night)+24,H=HourOfNight(Clock);
  if(!F->QuietNight(Night)&&H>Start-.25&&H<Start+.05){Why=TEXT("just before their hours");return false;}
  // Nor in the half hour before a danger drawn tonight.
  // UNEASE-WARN-20261117: save the one a forewarning goes ahead of (and the shapes drawn to the same slot): that is its point.
  const double* WarnAt=bWarnTry?Plan.Find(UneaseWarn.Event):nullptr;
  for(const auto& KV:Plan)if(IsDanger(KV.Key)&&!(WarnAt&&FMath::IsNearlyEqual(KV.Value,*WarnAt,1e-6))&&LastDays.FindRef(KV.Key)!=F->Day()&&H>=KV.Value-.5&&H<KV.Value+.25){Why=TEXT("a danger may be close");return false;}
  if(!MayStart(TEXT("unease"))){Why=TEXT("the rhythm says not now");return false;}
 }
 US47Audio* A=M->Audio.Get();
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 const FVector Fwd=FVector(Cam.Forward.X,0,Cam.Forward.Z).GetSafeNormal(),Side(-Fwd.Z,0,Fwd.X);
 const bool bDrive=Driving(),bOut=Outdoors()&&!bDrive,bIn=!Outdoors()&&!bDrive,bSaro=M->Web->Area()==TEXT("saro");
 const bool bDark=[&]{const double Hd=S47Hap::HourOf(Clock);return Hd>=19.5||Hd<5.5;}();
 if(!bForced&&!bDark){Why=TEXT("not in the dark");return false;}
 FUneasy U;U.I=I;U.Clock=Clock;U.bForced=bForced;
 const auto Door=[&](double Within,FVector& Out)
 {
  if(F->EventPlaces)if(const FS47EventPlace* P=F->EventPlaces->Nearest(Within,ES47PlaceTrait::Door))if(F->EventPlaces->EntryNow(P->Id,Out))return true;
  if(!bForced)return false;
  Out=Feet-Fwd*3.5;return true;
 };
 const auto No=[&Why](const TCHAR* Text){Why=Text;return false;};
 bool bLasting=false;
 switch(I)
 {
 case 0: // the truck's alarm, out where it is parked: from the truck itself
 {
  FS47Truck* T=M->World->TruckHere();if(!T||bDrive)return No(TEXT("no truck parked here, or you are in it"));
  const double Far=FVector2D::Distance(FVector2D(T->Position.X,T->Position.Z),FVector2D(Feet.X,Feet.Z));
  if(!bForced&&(Far<20||Far>220))return No(TEXT("the truck is too near or too far"));
  if(A){FS47Sound O;O.At=T->Position+FVector(0,1,0);O.Gain=.6f;O.bLoop=true;A->LoopSfx(TEXT("uneaseAlarm"),Synth(TEXT("alarm")),O);}
  U.At=T->Position;U.Len=9;bLasting=true;break;
 }
 case 1: // three knocks
 {
  FVector At;if(!bIn&&!bForced)return No(TEXT("not indoors"));
  if(!Door(25,At))return No(TEXT("no door near"));
  if(A)for(int32 K=0;K<3;++K){FS47Sound O;O.At=At+FVector(0,1.3,0);O.Gain=.7f;O.Rate=1.25f;O.When=.38f*K;O.Lp=2400;A->Sfx(TEXT("thudSoft"),O);}
  break;
 }
 case 2: // your name, once in a game
 {
  if(bDrive&&!bForced)return No(TEXT("in the truck"));
  // A whisper close behind: two breaths of a word. Whether it was your name is yours to say.
  if(A){FS47Sound O;O.At=Cam.Pos-Cam.Forward*1.1+FVector(0,.1,0);O.Gain=.55f;O.When=.3f;A->Sfx(Synth(TEXT("whisper")),O);}
  break;
 }
 case 3: // steps in the gravel that stop when you stop
  if(!bOut&&!bForced)return No(TEXT("not out on foot"));
  U.At=Feet;U.Len=16;U.Next=.6;bLasting=true;break;
 case 4: // a dog a long way off, cut off in the middle of a bark
 {
  if(!bOut&&!bForced)return No(TEXT("not outside"));
  const double Ang=FS47NightRhythm::Roll(F->Seed(),int32(Clock/60.),0x444f4755u)*2*UE_DOUBLE_PI;
  if(A)
  {
   FS47Sound O;O.At=Feet+FVector(FMath::Cos(Ang)*380,2,FMath::Sin(Ang)*380);O.Gain=.5f;
   const FS47Play P=A->Sfx(A->Or(TEXT("dog0"),TEXT("dog1")),O);
   if(P&&A->Ctx.IsValid())P.Src->Stop(A->Ctx->CurrentTime()+.32);
   if(A->Night)A->Night->Hush(8,.05,.2,2.5);
  }
  break;
 }
 case 5: // a tap running
 {
  if(!bIn&&!bForced)return No(TEXT("not indoors"));
  if(!A||!A->Lic(TEXT("pour")).IsValid())return No(TEXT("no sound of running water in this build"));
  FS47Sound O;O.At=Feet+Side*3+FVector(0,1,0);O.Gain=.28f;O.bLoop=true;const FS47Play TapPlay=A->LoopSfx(TEXT("uneaseTap"),TEXT("lic:pour"),O);
  U.Len=22;
  // TOMTEST-20261125 (Tom, 0.9.208, SARO 03:13: "the coffee sound starts and loops?"): the tap is the coffee pot's own pour recording on
  // a loop, and its end was only the night's clock (StepUneasy, 22 s): through the pause menu and a lost focus it ran on and on. With
  // s47.unease.TapSeconds it is that long, and its end is set on the sound's own clock as well, so it stops whatever holds the game.
  if(const float Secs=FMath::Min(CvUneaseTapSeconds.GetValueOnGameThread(),22.f);Secs>0.f)
  {
   U.Len=Secs;
   if(TapPlay&&A->Ctx.IsValid()){const double T0=A->Ctx->CurrentTime();TapPlay.Gain->Gain.SetTargetAtTime(0,T0+FMath::Max(.5,double(Secs)-1.2),.35);TapPlay.Src->Stop(T0+Secs+.4);}
  }
  bLasting=true;break;
 }
 case 6: // the radio finds an old song by itself, and goes back
 {
  if(!bDrive)return No(TEXT("not in the truck"));
  // FIRSTHOUR-20261122: on the first night the truck's radio is the first hour's (the burst on it, the farm's answer): no song on it
  if(!bForced&&FirstHourOn()&&FS47FreeformSession::NightOf(Clock)==1)return No(TEXT("the first hour has the radio"));
  // M1 proof 22 Nov (s47.m1.RadioWakes): parked on the highway with the radio off, nothing small could be had in the seat (the road
  // stand's nights 1 and 5 had nothing at all): the set comes on by itself for the song, its dial lit, and goes off after the last crackle.
  const bool bWas=M->CarRadio.IsValid()&&M->CarRadio->bOn,bWake=!bWas&&M->CarRadio.IsValid()&&S47M1::RadioWakes();
  if(!bForced&&!bWas&&!bWake)return No(TEXT("the radio is off"));
  if(bWake&&S47M1::WakeCarRadio(M,7.2))UE_LOG(LogS47Happen,Display,TEXT("S47: unease radio_song: the truck's radio came on by itself")); // (FIRSTHOUR-20261122: factored, S47M1Reach.cpp)
  if(A)
  {
   FS47Sound C;C.Dest=TEXT("radio");C.Gain=.3f;A->Sfx(A->Or(TEXT("radio_crackle_short"),TEXT("alienRadio")),C);
   FS47Sound O;O.Dest=TEXT("radio");O.Gain=.38f;O.When=.4f;O.Dur=6.f;A->Sfx(A->Or(TEXT("bamaCountry"),A->Or(TEXT("bama_country"),TEXT("titleMusic"))),O);
   FS47Sound B=C;B.When=6.5f;A->Sfx(A->Or(TEXT("radio_crackle_short"),TEXT("alienRadio")),B);
  }
  break;
 }
 case 7: // the phone, and breathing on the line
 {
  if(!(bIn&&bSaro)&&!bForced)return No(TEXT("not in SARO"));
  const FS47Obj Ph=M->Web->Obj(TEXT("room.objs.phone"));
  const FVector At=Ph?Ph.WorldPosition():Feet+Side*2+FVector(0,1,0);
  if(A)
  {
   for(const float When:{0.f,3.4f})
   {
    FS47Sound O;O.At=At;O.When=When;const FS47Play R=A->Sfx(TEXT("phoneRing"),O);
    if(R&&A->Ctx.IsValid()){const double T0=A->Ctx->CurrentTime()+When;R.Gain->Gain.SetValueAtTime(1,T0+1.7);R.Gain->Gain.LinearRampToValueAtTime(0,T0+1.85);R.Src->Stop(T0+1.9);}
   }
   FS47Sound L;L.At=At;L.Gain=.35f;L.When=7.f;A->Sfx(A->Or(TEXT("lic:line_hush"),TEXT("thudSoft")),L);
   A->Gasp(8.6f);
  }
  break;
 }
 case 8: // a child laughs, far out in the desert
  if(!bOut&&!bForced)return No(TEXT("not outside"));
  // Far out, thin: something like a laugh, or a bird, or nothing.
  if(A)A->Far(Synth(TEXT("laugh")),Feet+Fwd*420+Side*160,.3f,1.f);
  break;
 case 9: // the hum of the place stops, and the quiet is louder
  if(!bIn&&!bForced)return No(TEXT("not indoors"));
  if(A){FS47Sound O;O.At=Feet+Side*1.5+FVector(0,1,0);O.Gain=.25f;A->Sfx(TEXT("switch"),O);A->HoldRoomTone(.04f,.25f);}
  U.Len=26;bLasting=true;break;
 case 10: // a lit window far off goes out just as you look at it
 {
  if(!bOut&&!bForced)return No(TEXT("not outside"));
  FVector Best=FVector::ZeroVector;double BestDot=.3;
  if(F->EventPlaces)for(const FS47EventPlace& P:F->EventPlaces->All())
  {
   if(!P.Has(ES47PlaceTrait::Window))continue;
   FVector At;if(!F->EventPlaces->AtNow(P.Id,At))continue;
   const FVector To=FVector(At.X-Feet.X,0,At.Z-Feet.Z);const double Far=To.Size();
   if(Far<120||Far>750)continue;
   const double Dot=FVector::DotProduct(To/Far,Fwd);
   if(Dot>BestDot){BestDot=Dot;Best=At;}
  }
  if(Best.IsZero()){if(!bForced)return No(TEXT("no window in sight far off"));Best=Feet+Fwd*180;}
  U.At=Best+FVector(0,1.8,0);U.Yaw=FMath::Atan2(Feet.X-Best.X,Feet.Z-Best.Z);U.Len=240;bLasting=true;
  if(!Prop(TEXT("window")))return No(TEXT("nothing to draw it with"));
  break;
 }
 case 11: // a chair stands somewhere else when you come back in
 {
  if(!(bIn&&bSaro)&&!bForced)return No(TEXT("not back in SARO"));
  FVector At(-.8,0,1.4);
  if(M->Player->Floor){const double Fl=M->Player->Floor(At.X,At.Z);At.Y=FMath::IsFinite(Fl)?Fl:Feet.Y;}else At.Y=Feet.Y;
  FProp* P=Prop(TEXT("chair"));if(!P)return No(TEXT("nothing to draw it with"));
  PoseProp(*P,At,2.3);ShowProp(*P,true);bChairUp=true;
  break;
 }
 case 12: // coming back, the truck's cab is lit, as with a door left open; close to, it goes out with a door's sound
 {
  FS47Truck* T=M->World->TruckHere();if(!T||bDrive)return No(TEXT("no truck parked here"));
  if(!Prop(TEXT("dome")))return No(TEXT("nothing to draw it with"));
  U.At=T->Position;U.Len=150;bLasting=true;break;
 }
 case 13: // the strip of light under the door goes dark a moment, with two steps beyond it
 {
  FVector At;FVector In=FVector::ZeroVector;if(!bIn&&!bForced)return No(TEXT("not indoors"));
  // In the control room, the corridor's door (seen 8 November: the east door leads out into the dark, with no light behind it):
  // the room's edge nearest the door's zone, and inward from it.
  const FS47Area RoomBox=bSaro?M->Web->Rect(TEXT("room.bounds")):FS47Area(),DoorZone=bSaro?M->Web->Rect(TEXT("annex.zone.southDoor")):FS47Area();
  if(RoomBox.bValid&&DoorZone.bValid)
  {
   const double Mx=FMath::Clamp((DoorZone.MinX+DoorZone.MaxX)*.5,RoomBox.MinX,RoomBox.MaxX),Mz=FMath::Clamp((DoorZone.MinZ+DoorZone.MaxZ)*.5,RoomBox.MinZ,RoomBox.MaxZ);
   const double ToW=Mx-RoomBox.MinX,ToE=RoomBox.MaxX-Mx,ToN=Mz-RoomBox.MinZ,ToS=RoomBox.MaxZ-Mz,Least=FMath::Min(FMath::Min(ToW,ToE),FMath::Min(ToN,ToS));
   In=Least==ToW?FVector(1,0,0):Least==ToE?FVector(-1,0,0):Least==ToN?FVector(0,0,1):FVector(0,0,-1);
   At=FVector(Least==ToW?RoomBox.MinX:Least==ToE?RoomBox.MaxX:Mx,0,Least==ToN?RoomBox.MinZ:Least==ToS?RoomBox.MaxZ:Mz);
  }
  else if(!Door(15,At))return No(TEXT("no door near"));
  if(In.IsZero())In=FVector(Feet.X-At.X,0,Feet.Z-At.Z).GetSafeNormal();
  if(M->Player->Floor){const double Fl=M->Player->Floor(At.X,At.Z);At.Y=FMath::IsFinite(Fl)?Fl:Feet.Y;}else At.Y=Feet.Y;
  if(!Prop(TEXT("strip")))return No(TEXT("nothing to draw it with"));
  // Across the foot of the door, on the room's side of it.
  U.At=At+In*.04;U.Yaw=FMath::Atan2(In.X,In.Z);U.Len=7;bLasting=true;
  if(A)for(int32 K=0;K<2;++K){FS47Sound O;O.At=At-In*.6+FVector(0,.2,0);O.Gain=.14f;O.When=1.f+.55f*K;O.Lp=1400;A->Sfx(K?TEXT("stepConcrete2"):TEXT("stepConcrete1"),O);}
  break;
 }
 case 14: // a handprint in the frost on the inside of the windshield, drawn in the frost itself
 {
  FS47Truck* T=bDrive?M->World->CabTruck():nullptr;if(!T)return No(TEXT("not in the truck"));
  T->SetFrostHand(true);T->SetFrost(.75);
  U.Len=40;bLasting=true;break;
 }
 case 15: // the lamp flickers only when it points at one spot
 {
  if(!bOut&&!bForced)return No(TEXT("not outside"));
  auto* L=M->Night?M->Night->Flashlight.Get():nullptr;if(!L)return No(TEXT("no lamp"));
  if(!L->bOn&&!bForced)return No(TEXT("the lamp is off"));
  if(bForced){L->bHave=true;L->bOn=true;}
  U.At=Feet+(Fwd*FMath::Cos(.6)+Side*FMath::Sin(.6))*14+FVector(0,.3,0);U.Len=150;bLasting=true;break;
 }
 case 16: // the wall clock in the control room stands still for a while
 {
  if(!(bIn&&bSaro)&&!bForced)return No(TEXT("not in SARO"));
  FS47Look* L=M->Inter?M->Inter->Looks.Find(TEXT("clock")):nullptr;if(!L)return No(TEXT("no wall clock here"));
  ClockSay=L->Say;ClockRange=L->Range;bClockHeld=true;
  L->Say=[]{return FString(TEXT("An electric wall clock with a sweep hand. The hand is not moving. No hum."));};
  if(A)A->HoldRoomTone(.5f,.3f);
  U.Len=60;bLasting=true;break;
 }
 case 17: // a figure on the next photograph, where there was none
 {
  FS47Album* Al=M->Night?M->Night->Album.Get():nullptr;if(!Al||Al->Left()<=0)return No(TEXT("no film left to keep it"));
  if(Al->Data.Ghosts>=2)return No(TEXT("the film has had its two already"));
  // Tonight's next photograph only (PlanTonight lets it go at the next night).
  Al->bForceGhost=true;GhostNight=FS47FreeformSession::NightOf(Clock);
  break;
 }
 case 18: // the mirror shows the back a moment too early
 {
  FS47Truck* T=bDrive?M->World->CabTruck():nullptr;if(!T)return No(TEXT("not in the truck"));
  if(Now.Id==TEXT("hitchhiker"))return No(TEXT("she is on the road"));
  if(!Prop(TEXT("hitcher")))return No(TEXT("no figure for it"));
  U.Len=.7;bLasting=true;break;
 }
 case 19: // a note on the desk in your own hand, once in a game
 {
  if(!(bIn&&bSaro)&&!bForced)return No(TEXT("not in SARO"));
  if(!bForced&&FVector2D::Distance(FVector2D(Feet.X,Feet.Z),FVector2D(2.05,2.19))>6)return No(TEXT("not at the desk"));
  if(!M->UI)return No(TEXT("no screen"));
  static const TCHAR* const Notes[]={TEXT("Ten past two. Don't go to the window."),TEXT("Don't count them again. There are as many as there were."),TEXT("Leave the hall light on tonight.")};
  const FString Note=Notes[int32(FS47NightRhythm::Roll(F->Seed(),1,0x4e4f5445u)*3)%3];
  // In the same pencil as the player's own marks on the survey sheet (SS47FieldMap), on a torn sheet of paper. Nothing under it.
  const TSharedRef<SWidget> Hand=SNew(SBorder).BorderImage(S47Theme::Box(S47Theme::Css(0xebe3cf))).Padding(FMargin(28,22))
   [SNew(STextBlock).Text(FText::FromString(Note)).Font(S47Theme::Hand(34)).ColorAndOpacity(S47Theme::Css(0x3a3a40,.92f)).AutoWrapText(true)];
  M->UI->Open(S47Kit::Shell(M->UI,TEXT("ON THE DESK"),S47Kit::Col({Hand}),560));
  break;
 }
 case 20: // cattle stand quite still and look at SARO
 {
  if(!bOut&&!bForced)return No(TEXT("not outside"));
  // The ring of cattle owns heads turned one way: this is its one echo, never in a week that had a ring (the text critic).
  const int32* Ring=LastDays.Find(TEXT("cattle_ring"));
  if(!bForced&&(HasSite(TEXT("cattle"))||(Ring&&FS47FreeformSession::NightOf(Clock)-*Ring<7)))return No(TEXT("a ring of cattle this week already"));
  using S47Hap::Bit;
  const FSpot S=Where(TEXT("unease_stare"),0,Bit(ES47PlaceTrait::Farm)|Bit(ES47PlaceTrait::Open),Bit(ES47PlaceTrait::Town)|Bit(ES47PlaceTrait::Saro)|Bit(ES47PlaceTrait::Indoors)|Bit(ES47PlaceTrait::Array),50,280,0.f,uint32(Clock/60.),true);
  double X=0,Z=0;
  if(S.bSet){X=S.X+25;Z=S.Z+10;}
  else{double Px=0,Pz=0;if(!bForced||!PlayerRoad(Px,Pz))return No(TEXT("no open ground near"));X=Px+Fwd.X*22;Z=Pz+Fwd.Z*22;}
  double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
  U.X=X;U.Z=Z;U.Yaw=-FMath::DegreesToRadians(FS47Places::AzimuthOf(X,Z,SaroX,SaroZ));U.Len=240;bLasting=true;
  if(!Prop(TEXT("stare")))return No(TEXT("no cow models"));
  break;
 }
 case 21: // a dead animal in the lane, and the next time you pass it is not there
 {
  double X=0,Z=0,RoadSpeed=0;if(!OnHighway(X,Z,RoadSpeed))return No(TEXT("not on the highway"));
  if(!bForced&&FMath::Abs(RoadSpeed)<8)return No(TEXT("not at speed"));
  const FS47DriveController* D=M->World->CabDrive();const double Dir=-FMath::Cos(D->Heading)<0?-1.:1.;
  U.X=X;U.Z=Z+Dir*160;U.Yaw=FS47NightRhythm::Roll(F->Seed(),int32(Clock),0x5244u)*6.28;U.Dir=FVector(0,0,Dir);U.Len=90;bLasting=true;
  if(!Prop(TEXT("carcass")))return No(TEXT("nothing to draw it with"));
  break;
 }
 case 22: // Caliche's street lamps go out one after another down the street
 {
  double X=0,Z=0;
  const bool bTown=PlayerRoad(X,Z)&&Z>1650&&Z<2550&&FMath::Abs(X)<260&&(M->Web->Area()==TEXT("road")||M->Web->Area()==TEXT("diner"));
  if(!bTown&&!bForced)return No(TEXT("not where the lamps can be seen"));
  FS47Town* T=M->TownLayer?M->TownLayer->Town.Get():nullptr;if(!T)return No(TEXT("no town here"));
  T->LampWave(M->T);
  break;
 }
 case 23: // a car with its lights off behind you, that turns off
 {
  double X=0,Z=0,RoadSpeed=0;if(!OnHighway(X,Z,RoadSpeed))return No(TEXT("not on the highway"));
  if(!bForced&&FMath::Abs(RoadSpeed)<8)return No(TEXT("not at speed"));
  if(!Prop(TEXT("darkcar")))return No(TEXT("no car model"));
  U.Len=26;bLasting=true;break;
 }
 case 24: // every bird near goes up at once
  if(!bOut&&!bForced)return No(TEXT("not outside"));
  if(A)
  {
   // From the brush on both sides and ahead, a moment apart, and up.
   const FString Wings=Synth(TEXT("wings"));
   for(int32 K=0;K<3;++K){FS47Sound O;O.At=Feet+Side*(K==0?-7.:K==1?6.:1.)+Fwd*(K==2?9.:3.)+FVector(0,1.5+K,0);O.Gain=.6f;O.Rate=.92f+.08f*K;O.When=.12f*K;A->Sfx(Wings,O);}
   if(A->Night)A->Night->Hush(14,.05,.3,3.);
  }
  break;
 default:return No(TEXT("no such thing"));
 }
 if(bLasting)Uneasy=U;
 if(!bForced){UneaseDone.AddUnique(I);UneaseLast.Add(I,FS47FreeformSession::NightOf(Clock));UneaseClock=Clock;if(I==2||I==19)UneaseOnce.AddUnique(Id);}
 if(!bForced&&S47M1::UneaseNoticed()){UneaseSerial=++Serial;Noticed(Id,-1,TEXT("unease"),UneaseSerial);} // M1-UNEASENOTICED-20261122
 else Noticed();
 // Counted as a start, and followed by the short rest like anything else (one that lasts, when it is over: EndUneasy).
 if(M->Rhythm){M->Rhythm->Began(TEXT("unease"));if(!bLasting&&!bForced)M->Rhythm->Ended(TEXT("unease"));}
 UE_LOG(LogS47Happen,Display,TEXT("S47: unease %d %s day %d %s in %s%s, %d tonight"),I+1,*Id,F->Day(),*S47Hap::ClockText(Clock),*M->Web->Area(),bForced?TEXT(", F10"):TEXT(""),UneaseDone.Num());
 M->RequestAutosave();
 return true;
}
void FS47Happenings::StepUneasy(double Dt,double Pc)
{
 FUneasy& U=Uneasy;
 U.Age+=Dt*Pc;
 US47Audio* A=M->Audio.Get();
 const FVector Feet(M->Player->Pos.X,M->Player->FloorY,M->Player->Pos.Z);
 switch(U.I)
 {
 case 0: // the alarm sounds from the truck itself (FireUnease) until it stops
  break;
 case 12: // the lit cab: out as the player comes up to it, with a door's sound
 {
  FS47Truck* T=M->World->TruckHere();FProp* P=Prop(TEXT("dome"));
  if(!T||Driving()){U.Len=FMath::Min(U.Len,U.Age);break;}
  const double Far=FVector2D::Distance(FVector2D(T->Position.X,T->Position.Z),FVector2D(Feet.X,Feet.Z));
  if(P){PoseProp(*P,T->LocalToWorld(FVector(0,1.45,-.1)),0);ShowProp(*P,U.Stage==0);}
  if(U.Stage==0&&Far<4.5)
  {
   U.Stage=1;if(P)ShowProp(*P,false);U.Len=FMath::Min(U.Len,U.Age+.5);
   if(A){FS47Sound O;O.At=T->Position+FVector(0,1,0);O.Gain=.35f;A->Sfx(TEXT("doorMetal"),O);}
  }
  break;
 }
 case 13: // the strip under the door: lit, dark between the two steps, lit, then the light beyond goes off
 {
  FProp* P=Prop(TEXT("strip"));if(!P)break;
  PoseProp(*P,U.At,U.Yaw);
  const bool bLit=U.Age<1.05||(U.Age>1.6&&U.Age<5.2);
  ShowProp(*P,bLit);
  if(bLit&&U.Age>4.2)for(FProp::FLamp& L:P->Lamps)if(UPointLightComponent* Lc=L.L.Get())Lc->SetIntensity(L.Lumens*float(FMath::Clamp((5.2-U.Age),0.,1.)));
  break;
 }
 case 3: // a step behind for each of yours, none when you stand
 {
  const double Moved=FVector2D::Distance(FVector2D(Feet.X,Feet.Z),FVector2D(U.At.X,U.At.Z));
  const double Pace=Dt>0?Moved/Dt:0;U.At=Feet;
  if(Pace>.7)
  {
   U.Next-=Dt;
   if(U.Next<=0&&A)
   {
    U.Next=.52;++U.Stage;
    const FVector Fwd=FVector(FMath::Sin(-M->Player->Yaw),0,-FMath::Cos(M->Player->Yaw));
    FS47Sound O;O.At=Feet-Fwd*7+FVector(0,.1,0);O.Gain=.2f;A->Sfx(FString::Printf(TEXT("stepGravel%d"),U.Stage%5),O);
   }
  }
  else U.Next=FMath::Max(U.Next,.2);
  break;
 }
 case 10: // the far window, lit until it is looked at
 {
  FProp* P=Prop(TEXT("window"));if(!P)break;
  if(U.Stage==0){PoseProp(*P,U.At,U.Yaw);ShowProp(*P,true);if(SeenLit(U.At,900,4,LitOwn,TEXT("window"))){U.Next+=Dt;if(U.Next>.4){U.Stage=1;ShowProp(*P,false);U.Len=FMath::Min(U.Len,U.Age+1.);}}else U.Next=0;}
  break;
 }
 case 14: // the frost goes off the glass; out of the truck, it is over at once
  if(!Driving()){U.Len=FMath::Min(U.Len,U.Age);break;}
  if(FS47Truck* T=M->World->CabTruck())T->SetFrost(.75*FMath::Clamp((U.Len-U.Age)/20.,0.,1.));
  break;
 case 15: // the lamp, at one spot
  if(M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(Seen(U.At,40,9)?.85:0.,TEXT("unease"));
  break;
 case 18: // in the truck's bed behind the cab, for a moment, where the mirror sees
  if(FS47Truck* T=M->World->CabTruck())if(FProp* P=Prop(TEXT("hitcher"))){PoseProp(*P,T->LocalToWorld(FVector(.1,.55,1.9)),T->Rotation.Y+UE_DOUBLE_PI);ShowProp(*P,U.Age<.6);}
  break;
 case 20: // they stand and look at SARO
 {
  FVector At;FProp* P=Prop(TEXT("stare"));
  if(P&&WorldOf(U.X,U.Z,At)){PoseProp(*P,At,U.Yaw);ShowProp(*P,FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Feet.X,Feet.Z))<600);}
  break;
 }
 case 21: // the carcass in the lane until the truck is past it
 {
  FVector At;FProp* P=Prop(TEXT("carcass"));
  if(P&&WorldOf(U.X,U.Z,At)){PoseProp(*P,At,U.Yaw);ShowProp(*P,U.Stage==0);}
  if(const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr)
  {
   double X=0,Z=0;
   if(RoadOfWorld(D->Pos,X,Z)&&(Z-U.Z)*U.Dir.Z>30&&U.Stage==0){U.Stage=1;U.Len=FMath::Min(U.Len,U.Age+1.);}
  }
  break;
 }
 case 23: // the dark car behind, matching speed, until it turns off and is gone
 {
  const FS47DriveController* D=Driving()?M->World->CabDrive():nullptr;FProp* P=Prop(TEXT("darkcar"));
  if(D&&P)
  {
   const FVector Fwd(-FMath::Sin(D->Heading),0,-FMath::Cos(D->Heading)),Side(-Fwd.Z,0,Fwd.X);
   const double Off=U.Age<20?0.:FMath::Square(FMath::Min(1.,(U.Age-20)/3.))*16.;
   FVector At=D->Pos-Fwd*(32+FMath::Max(0.,U.Age-20)*4)+Side*Off;
   if(M->Player->Floor){const double Fl=M->Player->Floor(At.X,At.Z);if(FMath::IsFinite(Fl))At.Y=Fl;}
   PoseProp(*P,At,D->Heading+(U.Age>20?.5:0.));ShowProp(*P,U.Age<24);
  }
  else if(P)ShowProp(*P,false);
  break;
 }
 default:break;
 }
 if(U.Age>=U.Len)EndUneasy();
}
void FS47Happenings::EndUneasy()
{
 const int32 I=Uneasy.I;const bool bForced=Uneasy.bForced;
 Uneasy=FUneasy();
 US47Audio* A=M&&IsValid(M->Audio)?M->Audio.Get():nullptr;
 switch(I)
 {
 case 0:if(A)A->Stop(TEXT("uneaseAlarm"),.05f);break;
 case 5:if(A)A->Stop(TEXT("uneaseTap"),.4f);break;
 case 9:if(A)A->HoldRoomTone(1.f,1.5f);break;
 // Off whichever truck it is on now, in the cab or parked (as S47Away has it), and the hand with it.
 case 14:if(M&&IsValid(M->World))if(FS47Truck* T=M->World->CabTruck()?M->World->CabTruck():M->World->TruckHere()){T->SetFrost(0);T->SetFrostHand(false);}break;
 case 15:if(M&&M->Night&&M->Night->Flashlight)M->Night->Flashlight->Flicker(0,TEXT("unease"));break;
 case 16:
  if(bClockHeld&&M&&M->Inter)if(FS47Look* L=M->Inter->Looks.Find(TEXT("clock"))){L->Say=ClockSay;L->Range=ClockRange;}
  bClockHeld=false;if(A)A->HoldRoomTone(1.f,.6f);break;
 default:break;
 }
 for(const TCHAR* K:{TEXT("window"),TEXT("stare"),TEXT("carcass"),TEXT("darkcar"),TEXT("dome"),TEXT("strip")})if(FProp* P=FindProp(K))ShowProp(*P,false);
 if(I==18&&Now.Id!=TEXT("hitchhiker"))if(FProp* P=FindProp(TEXT("hitcher")))ShowProp(*P,false);
 // The short rest after it, as after anything else (not while the game is stopping).
 if(I>=0&&!bForced&&Life.IsValid()&&M&&M->Rhythm)M->Rhythm->Ended(TEXT("unease"));
}
bool FS47Happenings::DevUnease(int32 I,FString& Why){return FireUnease(I,true,Why);}
bool FS47Happenings::EchoUnease(FString& Why)
{
 auto* F=M?M->Freeform.Get():nullptr;
 if(!F||!F->Active()){Why=TEXT("Freeform only");return false;}
 if(!Now.Id.IsEmpty()){Why=TEXT("something else is on");return false;}
 if(Uneasy.I>=0){Why=TEXT("unease is on already");return false;}
 TArray<int32> Order=UneasePool;for(int32 I=0;I<UneaseCount();++I)Order.AddUnique(I);
 for(const int32 I:Order)
 {
  if(!EchoMayUse(I))continue;
  FString W;
  if(FireUnease(I,true,W)){UE_LOG(LogS47Happen,Display,TEXT("S47: happenings: the take comes back: unease %d (%s)"),I+1,UneaseId(I));return true;}
  Why=W;
 }
 return false;
}
// UNEASE-20261114: URO.md's rules by themselves (FireUnease asks them of every piece but F10's).
int32 FS47Happenings::UneaseWantFor(int32 Night,float Many,bool bCalm)
{
 // WEEK-CURVE-20261122 (S47WeekCurve.h): two a night from the first, rising by the week; the caps as below
 if(S47WeekCurve::On())return FMath::Clamp(S47WeekCurve::UneaseWant(Night,Many,bCalm),1,bCalm?UneaseMostCalm:UneaseMost);
 // M7, the rhythm review: one a night in the first week, two in the second, then more toward the end, never past the cap.
 const int32 Want=1+(Night>=8?1:0)+(Night>=15&&Many>.4f?1:0)+(Night>=22&&Many>.7f?1:0);
 return FMath::Clamp(Want,1,bCalm?UneaseMostCalm:UneaseMost);
}
bool FS47Happenings::UneaseMayCome(int32 Night,int32 DoneTonight,bool bCalm,int32 LastNightOfIt,double LastClock,double Clock,FString* Why)
{
 const auto No=[Why](const TCHAR* Text){if(Why)*Why=Text;return false;};
 if(DoneTonight>=(bCalm?UneaseMostCalm:UneaseMost))return No(TEXT("as many tonight as a night has"));
 if(Night>1&&LastNightOfIt==Night-1)return No(TEXT("it came last night"));
 if(Clock-LastClock<UneaseGapS)return No(TEXT("too soon after the last one"));
 return true;
}
// UNEASE-WARN-20261117: the forewarnings by themselves (PlanUnease draws one, StepUnease tries it).
TArray<int32> FS47Happenings::UneaseWarnRow(const FString& Event)
{
 TArray<int32> Out;
 for(const S47Hap::FUneaseWarnRow& R:S47Hap::UneaseWarnRows)if(Event==R.Event)for(const int32 P:R.Pieces)if(P>=0&&P<UneaseCount())Out.Add(P);
 return Out;
}
FS47Happenings::FUneaseWarn FS47Happenings::DrawUneaseWarn(int32 Seed,int32 Night,const TMap<FString,double>& InPlan,const TMap<FString,int32>& FromDays,
 const TSet<FString>& DoneToday,const TMap<int32,int32>& LastNights,const TArray<FString>& Once,const TArray<int32>& DoneTonight,float WeekDanger)
{
 FUneaseWarn Out;
 if(Night<=1||!(FS47NightRhythm::Roll(Seed,Night,0x55574e31u)<UneaseWarnChance(Night)))return Out;
 // What may be forewarned tonight, in the table's order: drawn, able to come tonight, in the dark with room for the lead before it,
 // and with a piece of its row that may still come (not last night's, not a once-a-game one spent, not tonight's already).
 const double Lead=(UneaseWarnLeadMin+(UneaseWarnLeadMax-UneaseWarnLeadMin)*FS47NightRhythm::Roll(Seed,Night,0x55574e32u))/60.;
 TArray<FUneaseWarn> Can;
 for(const S47Hap::FUneaseWarnRow& R:S47Hap::UneaseWarnRows)
 {
  const double* At=InPlan.Find(R.Event);
  if(!At||*At-Lead<20.||*At>FloorUntil-.25||DoneToday.Contains(R.Event)||FromDays.FindRef(R.Event)>Night)continue;
  if(!(WeekDanger>0.f)&&IsDanger(R.Event))continue; // LOOP-DIRECTION-20261120: no promise of a danger the week cannot have
  FUneaseWarn W;W.Event=R.Event;W.EventAt=*At;W.At=*At-Lead;
  for(const int32 P:UneaseWarnRow(R.Event))
  {
   const int32* Last=LastNights.Find(P);
   if((Last&&*Last==Night-1)||Once.Contains(UneaseId(P))||DoneTonight.Contains(P))continue;
   W.Pieces.Add(P);
  }
  if(W.IsSet())Can.Add(MoveTemp(W));
 }
 if(Can.IsEmpty())return Out;
 return Can[FMath::Min(Can.Num()-1,int32(FS47NightRhythm::Roll(Seed,Night,0x55574e33u)*Can.Num()))];
}
bool FS47Happenings::UneaseWarnRoom(int32 Night,int32 Want,int32 DoneTonight,bool bCalm,int32 LastNightOfIt,double LastClock,double Clock)
{
 return DoneTonight<FMath::Min(Want,UneaseMost)&&UneaseMayCome(Night,DoneTonight,bCalm,LastNightOfIt,LastClock,Clock);
}
FS47Happenings::EUneaseWarnStep FS47Happenings::UneaseWarnStep(bool bPending,double H,double WarnAt,bool bInPlan,double EvAt,bool bCame,bool bSpent,double GapEndsH)
{
 if(!bPending)return EUneaseWarnStep::None;
 const double Last=EvAt-UneaseWarnCloseH;
 if(!bInPlan||bCame||bSpent||H>=Last||GapEndsH>=Last)return EUneaseWarnStep::LetGo;
 if(H<WarnAt-UneaseGapS/3600.)return EUneaseWarnStep::None;
 return H<WarnAt?EUneaseWarnStep::Wait:EUneaseWarnStep::Try;
}
FS47Happenings::EUneaseWarnStep FS47Happenings::UneaseWarnNow(double Clock) const
{
 if(!UneaseWarn.IsSet()||UneaseWarn.bDone||!M||!M->Freeform)return EUneaseWarnStep::None;
 const double H=HourOfNight(Clock);
 const double* EvAt=Plan.Find(UneaseWarn.Event);const int32* EvLast=LastDays.Find(UneaseWarn.Event);
 const bool bCame=(EvLast&&*EvLast==M->Freeform->Day())||Now.Id==UneaseWarn.Event;
 const bool bSpent=UneaseDone.Num()>=FMath::Min(UneaseWant,UneaseMost);
 const double GapEndsH=H+FMath::Max(0.,UneaseClock+UneaseGapS-Clock)/3600.;
 return UneaseWarnStep(true,H,UneaseWarn.At,EvAt!=nullptr,EvAt?*EvAt:0.,bCame,bSpent,GapEndsH);
}
bool FS47Happenings::UneaseRulesSelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* What){OK&=B;Lines.Add(FString::Printf(TEXT("%s happenings unease: %s"),B?TEXT("PASS"):TEXT("FAIL"),What));};
 bool bCap=true;
 for(int32 Night=1;Night<=31;++Night)for(const float Many:{0.f,.5f,.8f,1.f})
 {
  const int32 W=UneaseWantFor(Night,Many,false),C=UneaseWantFor(Night,Many,true);
  // WEEK-CURVE-20261122 (s47.loop.WeekCurve): two a night in the first week, a calm night's one (S47WeekCurve's own test has the ladder)
  bCap&=W>=1&&W<=UneaseMost&&C>=1&&C<=UneaseMostCalm&&C<=W&&(S47WeekCurve::On()?(Night>=8||(W==2&&C==1)):(Night>=8||W==1));
 }
 Check(bCap&&UneaseWantFor(25,1.f,false)==3&&UneaseWantFor(25,1.f,true)==2&&UneaseWantFor(9,0.f,false)==2,S47WeekCurve::On()?TEXT("URO.md with the week curve: two a night in the first week (a calm night one), never more than three, two on a calm night later")
  :TEXT("URO.md: one a night in the first week, never more than three (it was four in the fourth week), two on a calm night"));
 const double Clock=5*86400.+23*3600.;
 FString Why;
 Check(UneaseMayCome(6,0,false,0,-1e9,Clock)&&UneaseMayCome(6,2,false,4,-1e9,Clock)&&!UneaseMayCome(6,3,false,0,-1e9,Clock,&Why)&&!Why.IsEmpty()&&!UneaseMayCome(6,2,true,0,-1e9,Clock),
  TEXT("the night's cap holds for the night's own, the reserve and the floor alike, and is lower on a calm night"));
 Check(!UneaseMayCome(6,0,false,5,-1e9,Clock)&&UneaseMayCome(6,0,false,6,-1e9,Clock)&&UneaseMayCome(1,0,false,0,-1e9,Clock),
  TEXT("never the same piece two nights running (within a night, never two alike as before)"));
 Check(!UneaseMayCome(6,1,false,0,Clock-20*60.,Clock)&&UneaseMayCome(6,1,false,0,Clock-UneaseGapS,Clock)&&!UneaseMayCome(6,1,false,0,Clock-UneaseGapS+1,Clock),
  TEXT("two pieces of unease are never within three quarters of an hour of each other"));
 {
  FS47Happenings A(nullptr);A.Begin(nullptr);A.UneaseClock=Clock;
  FS47Happenings B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
  FS47Happenings C(nullptr);C.Begin(nullptr);FS47Happenings D(nullptr);D.Begin(S47J::Read(S47J::Write(C.Save())));
  Check(FMath::IsNearlyEqual(B.UneaseClock,Clock)&&D.UneaseClock<0&&!C.Save()->HasField(TEXT("uneaseClock")),TEXT("the last piece's clock survives a Continue; an older save has none and writes none"));
 }
 // UNEASE-WARN-20261117: the forewarnings.
 {
  TMap<FString,double> P;P.Add(TEXT("figure_near"),26.5);P.Add(TEXT("landing"),24.2);P.Add(TEXT("eyes_window"),27.);P.Add(TEXT("car_dies"),23.);
  const TMap<FString,int32> NoFrom;const TSet<FString> NoDone;const TMap<int32,int32> NoLast;const TArray<FString> NoOnce;const TArray<int32> NoTonight;
  bool bSame=true,bFirst=true,bLead=true,bKnown=true,bFrom=true,bToday=true;int32 Some=0,Tries=0;int32 Week1=0,Week1Tries=0;
  TMap<FString,int32> Later;Later.Add(TEXT("figure_near"),99);Later.Add(TEXT("landing"),99);Later.Add(TEXT("eyes_window"),99);
  TSet<FString> Came;Came.Add(TEXT("figure_near"));Came.Add(TEXT("landing"));Came.Add(TEXT("eyes_window"));
  for(int32 Sd=1;Sd<=60;++Sd)for(int32 Night=1;Night<=31;++Night)
  {
   const FUneaseWarn W=DrawUneaseWarn(Sd,Night,P,NoFrom,NoDone,NoLast,NoOnce,NoTonight),W2=DrawUneaseWarn(Sd,Night,P,NoFrom,NoDone,NoLast,NoOnce,NoTonight);
   bSame&=W.Event==W2.Event&&W.At==W2.At&&W.Pieces==W2.Pieces;
   if(Night==1)bFirst&=!W.IsSet();
   if(Night>=8){++Tries;Some+=W.IsSet()?1:0;}
   else if(Night>=2){++Week1Tries;Week1+=W.IsSet()?1:0;}
   if(W.IsSet())
   {
    const double Ahead=(W.EventAt-W.At)*60.;
    bLead&=Ahead>=UneaseWarnLeadMin-1e-6&&Ahead<=UneaseWarnLeadMax+1e-6&&P.Contains(W.Event)&&FMath::IsNearlyEqual(P[W.Event],W.EventAt);
    for(const int32 I:W.Pieces)bKnown&=UneaseWarnRow(W.Event).Contains(I)&&FloorUneaseFits(I);
   }
   bFrom&=!DrawUneaseWarn(Sd,Night,P,Later,NoDone,NoLast,NoOnce,NoTonight).IsSet();
   bToday&=!DrawUneaseWarn(Sd,Night,P,NoFrom,Came,NoLast,NoOnce,NoTonight).IsSet();
  }
  Check(bSame&&bFirst&&Week1>Week1Tries/10&&Week1<Week1Tries*7/20,*FString::Printf(TEXT("a forewarning is the seed's alone, never on the first night, and rarer in the first week (%d of %d nights 2 to 7)"),Week1,Week1Tries));
  Check(bLead&&bKnown&&Some>Tries/5&&Some<Tries*3/5,*FString::Printf(TEXT("a forewarning comes 10 to 25 minutes ahead of a drawn event, with a piece of its row, now and then (%d of %d nights from the second week)"),Some,Tries));
  Check(bFrom&&bToday,TEXT("never a forewarning of what cannot come tonight (its from_day later, or come already today)"));
  // Its pieces each fit the event's own places (one at least can be had where the event can), and none is the strong once-a-game two.
  bool bFits=true;
  for(const S47Hap::FUneaseWarnRow& R:S47Hap::UneaseWarnRows)
  {
   uint32 Any=0;const TArray<int32> Row=UneaseWarnRow(R.Event);
   for(const int32 I:Row){Any|=FloorUneaseWhere(I);bFits&=I!=2&&I!=19&&FloorUneaseFits(I);}
   bFits&=!Row.IsEmpty()&&(Any&NeedMask(R.Event))!=0;
  }
  Check(bFits,TEXT("each forewarning's row has unease that can be had where its event comes, never your name or the note"));
  // The budget: one of the night's own, never past the cap or tonight's want, and the gap between two holds for it too.
  bool bCapW=true;
  for(int32 Night=2;Night<=31;++Night)for(const bool bCalm:{false,true})for(int32 Want=1;Want<=UneaseMost;++Want)for(int32 Done=0;Done<=UneaseMost;++Done)
   if(UneaseWarnRoom(Night,Want,Done,bCalm,0,-1e9,Clock))bCapW&=Done+1<=Want&&Done+1<=(bCalm?UneaseMostCalm:UneaseMost);
  Check(bCapW&&!UneaseWarnRoom(9,2,1,false,0,Clock-20*60.,Clock)&&UneaseWarnRoom(9,2,1,false,0,Clock-UneaseGapS,Clock)&&!UneaseWarnRoom(9,1,1,false,0,-1e9,Clock),
   TEXT("a forewarning is one of the night's unease: never past tonight's want or the cap, and never within the gap"));
  // A piece last night, or tonight already, is not its: with both of a row's spent the event is not forewarned.
  TMap<FString,double> One;One.Add(TEXT("figure_near"),26.5);
  bool bSpent=true;
  for(int32 Sd=1;Sd<=60;++Sd)for(int32 Night=8;Night<=20;++Night)
  {
   TMap<int32,int32> Ln;Ln.Add(4,Night-1);
   const FUneaseWarn W=DrawUneaseWarn(Sd,Night,One,NoFrom,NoDone,Ln,NoOnce,{3});
   bSpent&=!W.IsSet();
   const FUneaseWarn W1=DrawUneaseWarn(Sd,Night,One,NoFrom,NoDone,Ln,NoOnce,NoTonight);
   bSpent&=!W1.IsSet()||W1.Pieces==TArray<int32>({3});
  }
  Check(bSpent,TEXT("a forewarning never uses last night's piece or one come tonight"));
  // The hold and its release (UneaseWarnStep): event at 26.5, forewarning from 26.2.
  using ES=EUneaseWarnStep;
  const auto St=[](double H,bool bIn=true,bool bCame=false,bool bSpent=false,double Gap=0){return UneaseWarnStep(true,H,26.2,bIn,26.5,bCame,bSpent,Gap>0?Gap:H);};
  Check(St(25.)==ES::None&&St(25.5)==ES::Wait&&St(26.1)==ES::Wait&&St(26.25)==ES::Try&&St(26.5-UneaseWarnCloseH)==ES::LetGo&&UneaseWarnStep(false,26.25,26.2,true,26.5,false,false,26.25)==ES::None,
   TEXT("a forewarning holds the night's unease only in the three quarters of an hour before it, and is tried from its hour to five minutes before what it warns of"));
  Check(St(26.25,false)==ES::LetGo&&St(25.6,true,true)==ES::LetGo&&St(25.6,true,false,true)==ES::LetGo&&St(25.6,true,false,false,26.45)==ES::LetGo&&St(25.6,true,false,false,26.3)==ES::Wait,
   TEXT("the hold is let go at once when what it warns of has left the plan or come, tonight's unease is spent, or the last piece's gap outlasts its window"));
  Check(UneaseWarnHeld(ES::Wait)&&UneaseWarnHeld(ES::Try)&&!UneaseWarnHeld(ES::None)&&!UneaseWarnHeld(ES::LetGo),
   TEXT("while a forewarning holds, the night's own unease does not come"));
  Check(!FloorUneaseHeld(true,true,false)&&FloorUneaseHeld(true,true,true)&&FloorUneaseHeld(true,false,false)&&!FloorUneaseHeld(false,true,true),
   TEXT("the floor always wins: open on an unnoticed night its unease is never held for a forewarning"));
  {
   TMap<FString,double> Late;Late.Add(TEXT("figure_near"),FloorUntil-.2);Late.Add(TEXT("landing"),29.7);
   bool bLate=true;
   for(int32 Sd=1;Sd<=60;++Sd)for(int32 Night=2;Night<=31;++Night)bLate&=!DrawUneaseWarn(Sd,Night,Late,NoFrom,NoDone,NoLast,NoOnce,NoTonight).IsSet();
   Check(bLate,TEXT("never a forewarning of an event later than a quarter of an hour before the floor closes"));
  }
  {
   FS47Happenings A(nullptr);A.Begin(nullptr);A.UneaseWarnedNight=9;
   FS47Happenings B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
   FS47Happenings C(nullptr);C.Begin(nullptr);
   Check(B.UneaseWarnedNight==9&&C.UneaseWarnedNight==0&&!C.Save()->HasField(TEXT("uneaseWarned"))&&!C.UneaseWarn.IsSet(),TEXT("a forewarning that came tonight survives a Continue and is not drawn again"));
  }
 }
 return OK;
}

// ---------------------------------------------------------------- the counter (GEIGER-20261108)
bool FS47Happenings::ToggleCounter()
{
 if(!GeigerBuilt()||!M||M->ModalOpen()||Driving())return false;
 // Held up: it stays up. Put away: it stays down, even where it climbs, until it is held up again.
 bGeigerHeld=!bGeigerHeld;bGeigerAway=!bGeigerHeld;
 if(M->Audio){FS47Sound O;O.Gain=.2f;O.Rate=1.3f;M->Audio->Sfx(TEXT("switch"),O);}
 return true;
}
// D45-20261110: for F10 and its sweep, what the ring's coals are doing now, and the ring made older to see them cool.
bool FS47Happenings::DevEmbers(FString& Out) const
{
 const FSite* Ring=nullptr;for(const FSite& S:Sites)if(S.Kind==TEXT("landing"))Ring=&S;
 if(!Ring||!M||!M->Freeform){Out=TEXT("no scorched ring out there");return false;}
 const double After=M->Freeform->Clock()-(Ring->Until-S47Hap::RingLastS);
 const double Hot=S47Hap::EmberHeat(After),SmokeK=S47Hap::SmokeOf(After);
 const FProp* Em=FindProp(TEXT("embers"));
 int32 Fx=0,Puffs=0;
 if(Em){for(const TWeakObjectPtr<UNiagaraComponent>& C:Em->Smoke)if(C.IsValid()&&C->IsActive())++Fx;for(const TWeakObjectPtr<ULocalFogVolumeComponent>& C:Em->Air)if(C.IsValid()&&C->IsVisible())++Puffs;}
 const bool bCrackle=LoopsOn.Contains(FString::Printf(TEXT("hapEmbers%d"),Ring->Serial));
 Out=FString::Printf(TEXT("ring %.1f h old: coals %s at heat %.2f, smoke %.2f (%s), crackle %s"),After/3600.,Em&&Em->bShown?TEXT("shown"):TEXT("not shown"),Hot,SmokeK,
  Em&&!Em->Smoke.IsEmpty()?*FString::Printf(TEXT("Cosmos, %d of %d nests"),Fx,Em->Smoke.Num()):*FString::Printf(TEXT("volumetric wisps, %d puffs up"),Puffs),bCrackle?TEXT("on"):TEXT("off"));
 return Em&&Em->bShown;
}
bool FS47Happenings::DevAgeRing(double Hours)
{
 for(FSite& S:Sites)if(S.Kind==TEXT("landing")){S.Until-=Hours*3600.;return true;}
 return false;
}
// IMPACT-SITE-20261117: the mark as it is this many hours after it came down, whatever the clock has been set to since.
bool FS47Happenings::DevMarkAge(double Hours)
{
 if(!M||!M->Freeform)return false;
 for(FSite& S:Sites)if(S.Kind==TEXT("bigmark")){S.Until=M->Freeform->Clock()+S47ImpactSite::MarkLastS-FMath::Clamp(Hours,0.,160.)*3600.;return true;}
 return false;
}
bool FS47Happenings::GeigerBuilt() const
{
 return bDevGeiger||(M&&M->Freeform&&M->Freeform->Field&&M->Freeform->Field->Workshop().IsBuilt(TEXT("geiger")));
}
FString FS47Happenings::GeigerBench(const US47Main* Main)
{
 return Main&&Main->Freeform&&Main->Freeform->HasKit(TEXT("geiger_tube"))?FString():FString(TEXT("the Geiger-Muller tube from the stores (OPS)"));
}
float FS47Happenings::BodyRead(double Since) const
{
 return S47Geiger::BodyReadAt(Since,bBodyHeld,S47Geiger::BodyKeeps());
}
float FS47Happenings::BodyExcess(double Since) const
{
 FString Which;
 return S47Geiger::Excess(Since,bBodyHeld,S47Geiger::BodyKeeps(),M&&M->Player?BodyPlaces(M->Player->Pos,Which):0.f);
}
float FS47Happenings::StoneTickAt(const FVector& Foot) const
{
 if(!M||!M->Freeform||!M->Freeform->Places||!M->Web)return 0.f;
 const FString Area=M->Web->Area();
 if(Area.IsEmpty()||Area==TEXT("roswell"))return 0.f; // as DoseAt
 double RX=0,RZ=0;
 if(!S47OpenLand::RoadOf(Area,Foot.X,Foot.Z,RX,RZ))return 0.f;
 return M->Freeform->Places->SurveyTick(RX,RZ);
}
float FS47Happenings::StoneTick() const{return M&&M->Player?StoneTickAt(M->Player->Pos):0.f;}
float FS47Happenings::CleanDose() const
{
 return FMath::Max(0.f,Dose-(Survey.SleeveFrom>=0&&M&&M->Freeform?BodyExcess(M->Freeform->Clock()-Survey.SleeveFrom):0.f)-StoneTick());
}
bool FS47Happenings::DevSurveyCopy(FString& OutPlace,FVector2D& OutWorld)
{
 if(!M||!M->Freeform||!M->Freeform->EventPlaces)return false;
 const FS47EventPlace* P=nullptr;
 for(const FS47EventPlace& O:M->Freeform->EventPlaces->All())if(O.Region==TEXT("land")){P=&O;break;}
 if(!P)return false;
 bDevGeiger=true;
 FS47GeigerSurvey::FWalk W;W.Place=P->Id;W.Title=P->Title;W.Night=9;
 for(int32 I=0;I<14;++I)W.Pts.Add(FVector2D(FMath::RoundToDouble((P->X-18.+I*3.1)*10.)/10.,FMath::RoundToDouble((P->Z+4.*FMath::Sin(I*.7))*10.)/10.));
 Survey.KeepWalk(W);
 if(!Survey.EvictedPlace.IsEmpty())S47Hive::DropSurveyWalk(Survey.EvictedPlace);
 if(!S47Hive::PlaceLedger(P->Id))S47Hive::NotePlaceHere(P->Id,9);
 S47Hive::NoteSurveyWalk(P->Id,9);
 OutPlace=P->Id;
 const FVector At=S47OpenLand::FromRoad(TEXT("road"),W.Pts[0].X-4.,W.Pts[0].Y);
 OutWorld=FVector2D(At.X,At.Z);
 return true;
}
float FS47Happenings::BodyPlaces(const FVector& Foot,FString& Which) const
{
 Which.Empty();
 if(!S47Geiger::BodyKeeps()||Survey.SleeveFrom<0||!M||!M->Freeform||!M->Web||M->Web->Area()!=TEXT("saro"))return 0.f;
 const double Clk=M->Freeform->Clock();
 if(Clk<FS47SaroCot::MorningAfter(Survey.SleeveFrom))return 0.f; // the morning after the night it happened
 const float Body=S47Geiger::BodyDose(Clk-Survey.SleeveFrom,true);
 if(Body<.004f)return 0.f;
 float Sum=0;
 const auto Spot=[&](const FVector& At,const TCHAR* Name)
 {
  const double D=FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Foot.X,Foot.Z));
  const float A=.9f*Body/float(1.+FMath::Square(D/.9));
  Sum+=A;if(D<1.2&&Which.IsEmpty())Which=Name;
 };
 if(const FS47SaroCot* Cot=M->Freeform->Cot.Get();Cot&&Cot->Built())Spot(Cot->Center(),TEXT("cot"));
 if(IsValid(M->Web)){const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal")));if(!P.IsZero())Spot(FVector(P.X,P.Y,P.Z+1.1),TEXT("chair"));}
 return Sum;
}
bool FS47Happenings::DevBodyKeeps(double HoursAgo)
{
 if(!M||!M->Freeform)return false;
 bDevGeiger=true;Survey.SleeveFrom=M->Freeform->Clock()-FMath::Max(0.,HoursAgo)*3600.;Survey.SleeveKey.Empty();Survey.SleeveAt=-1;bSleeveSaid=false;BodyLogged.Empty();
 return true;
}
float FS47Happenings::DoseAt(const FVector& Foot,FString& Near,double& NearM) const
{
 float Sum=.015f;Near.Empty();NearM=1e9;
 const FString Area=M&&M->Web?M->Web->Area():FString();
 if(Area.IsEmpty()||Area==TEXT("roswell")||!M->Freeform)return Sum;
 // GEIGER-USE-20261114 (S47GeigerSurvey.h): the land's own background, seeded and low, in place of one number everywhere; the
 // clothes the first hour after coming to; and what a source with the unknown cause left, halving every two days. A transmitter's
 // place reads as the land does, and the station's equipment has nothing outside. Neither of these is ever the nearest thing.
 {
  const FS47FreeformSession* G=M->Freeform.Get();
  double RX=0,RZ=0;
  if(S47OpenLand::RoadOf(Area,Foot.X,Foot.Z,RX,RZ))
  {
   Sum=S47Geiger::Background(G->Seed(),RX,RZ);
   // STRIKE-FIELD-20261116: Tafoya Flat ticks a little over the land round it, more with a storm over it (never what a source leaves)
   if(S47StrikeField::On())Sum+=float(.012*S47StrikeField::FieldK(RX,RZ,250)*(1.+2.*FS47StrikeField::StormK()));
   if(G->Places)Sum+=G->Places->SurveyTick(RX,RZ); // N-70: over a stone laid on a point they measured (the sound only: StoneTick comes off every reading kept)
  }
  if(G->RulesLive())
  {
   if(Survey.SleeveFrom>=0)Sum+=BodyRead(G->Clock()-Survey.SleeveFrom);
   {FString Chair;Sum+=BodyPlaces(Foot,Chair);} // N-64: the OPS chair and the cot, the morning after
   for(const FS47FieldSources::FSource& S:G->FieldSources.All())
   {
    if(S.Cause!=TEXT("unknown")||S.From<0||G->Clock()<S.From)continue;
    const float A=S47Geiger::CauseDose(S.Cause,(G->Clock()-S.From)/3600.);
    if(A<.002f)continue;
    const FVector At=S47OpenLand::FromRoad(Area,S.X,S.Z);
    const double D=FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Foot.X,Foot.Z));
    Sum+=A/float(1.+FMath::Square(D/6.))+.15f*A/float(1.+FMath::Square(D/50.));
   }
  }
 }
 const auto Add=[&](const FVector& At,float Strength,double R0,const FString& What)
 {
  const double D=FVector2D::Distance(FVector2D(At.X,At.Z),FVector2D(Foot.X,Foot.Z));
  Sum+=Strength/float(1.+FMath::Square(D/R0));
  if(D<NearM){NearM=D;Near=What;}
 };
 const auto Road=[&](double X,double Z){return S47OpenLand::FromRoad(Area,X,Z);};
 // Where something came down: hot in the middle of the ring.
 // Hot in the middle, and faint a long way out, so that walking the right way the ticks come faster: it leads to what nobody saw.
 for(const FSite& S:Sites)if(S.Kind==TEXT("landing")&&!S47HapRakedSite(M,S.Place,S.Night)){const FVector At=Road(S.X,S.Z);Add(At,1.1f,5.,FString::Printf(TEXT("landing:%d"),S.Serial));Add(At,.16f,110.,FString::Printf(TEXT("landing:%d"),S.Serial));}
 // The dead cow's ring, a little and a little further out; the truck's warm hood, a little, the night it was warm.
 // GEIGER-USE-20261114 (Tom, point 6): a carcass is a little over background, not a climb: beside it still enough (over .07) to lift
 // the counter by itself as before, never "It's climbing" (.12).
 for(const FSite& S:Sites)if(S.Kind==TEXT("carcass")){const FVector At=Road(S.X,S.Z);Add(At,.065f,5.,TEXT("carcass"));Add(At,.02f,60.,TEXT("carcass"));}
 // SCEN-GRADE-20261122: the four holes on the old grade while they lie: a clear climb over them, back to nothing a few steps off.
 {double Gx=0,Gz=0;if(GradeHoles(Gx,Gz))Add(Road(Gx,Gz),.55f,2.2,TEXT("grade"));}
 {static const FString RhWhat(TEXT("redhill"));FVector RhAt;float RhK=0;if(RedHillSource(RhAt,RhK))Add(RhAt,RhK,FS47RedHill::GeigerR0,RhWhat);} // SCEN-REDHILL-20261122: climbing slowly at the top while it is there, then what it left
 auto* F=M->Freeform.Get();
 if(HoodNight==F->Day()&&M->World)if(FS47Truck* T=M->World->TruckHere())Add(T->Position,.3f,3.,TEXT("hood"));
 // Marks left at a site by a visit, as the magnetometer has them (FS47Places::StepNeedle): in the frame the player stands in.
 // EVIDENCE-DOSSIER slice 2: by who came to them, when a body was out at them (S47Dossier::GeigerFactor; nobody known: as before)
 if(F->FarmSite&&F->FarmSite->Armed()&&!F->FarmSite->Raked())Add(F->FarmSite->Centre(),.35f*S47Dossier::GeigerFactor(S47Dossier::KindOfVisit(F->FarmSite->MarksBy())),8.,FString::Printf(TEXT("marks:%d"),F->Day()));
 // EVIDENCE-DOSSIER slice 2: and a visit's body itself, close by: a little for the small ones, nothing for the crab, a climb for the tall one
 if(F->FarmSite&&F->FarmSite->VisitWantsGround())
 {
  const int32 Who=F->FarmSite->VisitKind();
  const float Of=.3f*S47Dossier::GeigerFactor(S47Dossier::KindOfVisit(Who));
  const FString Visit=FString::Printf(TEXT("visit:%d"),Who);
  if(const TOptional<FVector> BodyEye=F->FarmSite->VisitBodyEye();BodyEye.IsSet())Add(*BodyEye,Of,4.,Visit);
  else if(Who==0&&M->Night&&M->Night->Glimpses)for(const FS47RoswellGroup::FView& One:M->Night->Glimpses->Individuals())Add(One.Pos,Of,4.,Visit);
 }
 // The marks a landing_trace left, where the Director put them (its anchor, in its own scene), while they lie there.
 // Gone over by the military first (S47Visitors::Cleared): nothing there for the counter either.
 if(F->Director&&F->Director->ActiveEvent()==TEXT("landing_trace")&&F->Director->AnchorHere()&&!F->Director->TraceRaked())
 {
  const FVector At=F->Director->EventAnchor();
  Add(At,.45f,5.,FString::Printf(TEXT("trace:%d"),F->Day()));Add(At,.08f,60.,FString::Printf(TEXT("trace:%d"),F->Day()));
 }
 // Places a bearing has pointed at: a little, and steady.
 if(F->Places)for(const FS47Places::FBearing& B:F->Places->Bearings())
 {
  double X=0,Z=0;
  // LOOP-4-20261109: only while the bearing is live: a cold one (cold by noon) gives nothing (FS47Places::Dosed).
  if(FS47Places::Dosed(B,F->Clock())&&F->Places->Spot(B.Target,X,Z))Add(Road(X,Z),.22f,10.,TEXT("place:")+B.Target);
 }
 return FMath::Min(Sum,1.5f);
}
void FS47Happenings::StepGeiger(double Dt)
{
 if(!M||!M->Freeform||!M->Player)return;
 // GEIGER-USE-20261114: coming to from being taken (its record is written at the waking: TimesTaken counts them), whatever is open:
 // the clothes read over background for the hour after (S47Geiger::SleeveDose, in DoseAt). A loaded game only takes the count as it is.
 if(M->Freeform->RulesLive()&&!(M->Freeform->Taken&&M->Freeform->Taken->Busy()))
 {
  if(TakenSeen>=0&&M->Freeform->TimesTaken()>TakenSeen){Survey.SleeveFrom=M->Freeform->Clock();Survey.SleeveHeld=0;Survey.SleeveKey.Empty();Survey.SleeveAt=-1;bSleeveSaid=false;BodyLogged.Empty();}
  TakenSeen=M->Freeform->TimesTaken();
 }
 const bool bCan=GeigerBuilt()&&Dt>0&&!Driving()&&!M->ModalOpen()&&M->Mode==US47Main::EMode::Play&&!M->bPausedByMenu&&!(M->FieldCamera&&M->FieldCamera->bRaised);
 US47Audio* A=M->Audio.Get();
 if(!bCan)
 {
  Dose=0;GeigerUpFor=0;GmMeter=0;GeigerReadFor=0;PoseGeiger(false);
  EndSurvey(); // GEIGER-USE-20261114: in the cab, a menu open: what was walked is noted
  if(bGmRoar&&A)A->Stop(S47Hap::GmRoarKey,.1f);
  bGmRoar=false;return;
 }
 // N-64: held up and still for a moment is held to the body (walking a survey is not)
 {
  const FVector P=M->Player->Pos;
  BodyStill=FVector2D::Distance(FVector2D(P.X,P.Z),FVector2D(BodyLast.X,BodyLast.Z))<Dt*.25?BodyStill+Dt:0.;
  BodyLast=P;bBodyHeld=bGeigerHeld&&BodyStill>=1.5&&!Survey.Active(); // never while a survey is open
 }
 FString What;double NearM=0;
 Dose=DoseAt(M->Player->Pos,What,NearM);
 // A tube on a dry cell: the odd tick at background, a rattle over burnt ground, a roar where it pegs.
 // D45-20261110 (Tom, d45): a real counter's sound in place of a square beep on a steady debt of ticks. The counts in this step are drawn
 // as a Poisson process does them (so many, each at a uniform moment in it: no beat, bunches and gaps), each one a short sharp tick of
 // its own (gmclick0 to 3, a little pitch and level apart). Past GmSingleTop a second only that many are played one by one, picked at
 // random, and the rest is the loop of a dense train of counts (gmroar), louder as the rate climbs: the hiss of a pegged counter.
 const double Cps=S47Hap::GeigerCps(Dose);
 const auto Uniform=[]{return double(FMath::FRand());};
 const int32 Counts=S47Hap::PoissonCount(Cps*Dt,Uniform);
 if(A&&A->Ctx.IsValid())
 {
  const double Keep=FMath::Min(1.,S47Hap::GmSingleTop/FMath::Max(1e-6,Cps));
  int32 Played=0;
  for(int32 I=0;I<Counts&&Played<24;++I)if(Keep>=1.||FMath::FRand()<Keep)
  {
   ++Played;
   static const TCHAR* const Ticks[]={TEXT("gmclick0"),TEXT("gmclick1"),TEXT("gmclick2"),TEXT("gmclick3")};
   S47Hap::GmPlay(A,Synth(Ticks[FMath::RandRange(0,3)]),.16f*FMath::FRandRange(.8f,1.15f),FMath::FRandRange(.95f,1.05f),FMath::FRand()*Dt);
  }
  const float Roar=float(FMath::Clamp((Cps-S47Hap::GmSingleTop)/S47Hap::GmRoarCps,0.,1.));
  if(Roar>.01f)
  {
   if(!bGmRoar){FS47Sound O;O.Gain=0;O.bLoop=true;bGmRoar=A->LoopSfx(S47Hap::GmRoarKey,Synth(TEXT("gmroar")),O).IsValid();}
   if(bGmRoar)A->LoopLevel(S47Hap::GmRoarKey,.22f*Roar,1.f);
  }
  else if(bGmRoar){A->Stop(S47Hap::GmRoarKey,.15f);bGmRoar=false;}
 }
 // The dial: a rate meter, every count kicking it and the kicks draining away through its time constant (GmMeterTau), so that it
 // twitches with the counts themselves at background and stands, trembling, over hot ground. Pegged where the counter pegs.
 GmMeter=GmMeter*FMath::Exp(-Dt/S47Hap::GmMeterTau)+Counts/S47Hap::GmMeterTau;
 const double PegCps=S47Hap::GeigerCps(.85f);
 const float Want=FMath::Clamp(float(FMath::LogX(10.,1.+GmMeter/1.5)/FMath::LogX(10.,1.+PegCps/1.5)),0.f,1.f);
 Needle+=(Want-Needle)*FMath::Min(1.f,float(Dt)*6.f);
 Needle=FMath::Clamp(Needle,0.f,Dose>.85f?1.f:.97f);
 // GEIGER-USE-20261114: the sleeve lifts the counter and says it climbs by itself once a taking; after that only the ground does.
 const float Sleeve=Survey.SleeveFrom>=0?BodyRead(M->Freeform->Clock()-Survey.SleeveFrom):0.f;
 // N-64: the clicks and the needle read the whole Dose; what is kept, paid or said as a level reads it without the body's excess.
 const float Clean=CleanDose(); // (N-70: and without the stones' ticks)
 const float Lifts=bSleeveSaid?Clean-(Survey.SleeveFrom>=0?S47Geiger::SleeveDose(M->Freeform->Clock()-Survey.SleeveFrom):0.f):Clean;
 if((Lifts>.07f&&!bGeigerAway)||bGeigerHeld)GeigerUpFor=4;else GeigerUpFor-=Dt;
 PoseGeiger(GeigerUpFor>0);
 GeigerNoteIn-=Dt;
 // TEXT-CALM-20261115 (Tom, d74: «bare når geigeren er oppe og brukes?»): the clicks and the dial as ever; the words only while the
 // player holds it up, and only when its level climbs (S47TickText). The sleeve's climb lifts it once a taking, said or not.
 // GEAR-EDGE-20261124 (s47.gear.Edge): the built counter says it climbs a fifth sooner (its climb read against a lower mark), and which
 // way the count is stronger: four readings a few steps off, the strongest's way in words. 0: as before.
 const double Sooner=S47GearEdge::Frac(TEXT("geiger_tube"));
 GeigerLevel=S47TickText::CounterLevel(Sooner>0?Lifts/float(1.-Sooner):Lifts,Clean,GeigerLevel);
 if(GeigerLevel>0&&Sleeve>0&&Clean-S47Geiger::SleeveDose(M->Freeform->Clock()-Survey.SleeveFrom)<=.12f)bSleeveSaid=true;
 if(S47TickText::CounterSays(bGeigerHeld,GeigerLevel,GeigerSaid)&&M->UI)
 {
  FString Way;
  if(Sooner>0&&GeigerLevel==1)
  {
   const FVector Foot=M->Player->Pos;float Top=Dose-StoneTick();FVector Best=Foot;FString Near2;double NearM2=0;
   for(const FVector& Step:{FVector(6,0,0),FVector(-6,0,0),FVector(0,0,6),FVector(0,0,-6)})
    if(const float D=DoseAt(Foot+Step,Near2,NearM2)-StoneTickAt(Foot+Step);D>Top*1.05f){Top=D;Best=Foot+Step;}
   if(Best!=Foot)Way=FString::Printf(TEXT(" Stronger to the %s."),*S47GearEdge::WayWord(Foot,Best));
  }
  M->UI->Toast(GeigerLevel>=2?FString(TEXT("COUNTER / Pegged.")):FString(TEXT("COUNTER / It's climbing."))+Way,3);
 }
 auto* F=M->Freeform.Get();
 StepSurvey(Dt); // GEIGER-USE-20261114
 // EVIDENCE-DOSSIER slice 2: out and ticking (held up, or up on its own as it climbs), close to what came (its marks, or itself) for a
 // few seconds: what the counter made of it is that one's GEIGER, nothing as much as a climb. The marks' night is the visit's.
 {
  S47Dossier::EKind Read=S47Dossier::EKind::None;int32 ReadNight=0;FString ReadKey;
  if(What.StartsWith(TEXT("marks:"))&&F->FarmSite&&F->FarmSite->MarksBy()>=0){Read=S47Dossier::KindOfVisit(F->FarmSite->MarksBy());ReadNight=F->FarmSite->MarksByNight();ReadKey=FString::Printf(TEXT("geiger_read_marks_d%d"),ReadNight);}
  else if(What.StartsWith(TEXT("visit:"))){Read=S47Dossier::KindOfVisit(FCString::Atoi(*What.RightChop(6)));ReadNight=FS47FreeformSession::NightOf(F->Clock());ReadKey=FString::Printf(TEXT("geiger_read_visit_d%d"),ReadNight);}
  const bool bOut=GeigerUpFor>0||bGeigerHeld;
  GeigerReadFor=Read!=S47Dossier::EKind::None&&bOut&&NearM<=S47Dossier::GeigerNearM?GeigerReadFor+Dt:0.;
  if(Read!=S47Dossier::EKind::None&&S47Dossier::GeigerReads(bOut,NearM,GeigerReadFor)&&!F->Unknowns.HasTag(ReadKey))F->TagEvidence(ReadKey,Read,S47Dossier::EType::Geiger,ReadNight);
 }
 // What it has read is kept, once each.
 if(Clean<.5f||What.IsEmpty())return;
 FString Key,Page;
 if(What.StartsWith(TEXT("landing:")))
 {
  const int32 N=FCString::Atoi(*What.RightChop(8));const FSite* Ring=nullptr;for(const FSite& X:Sites)if(X.Serial==N)Ring=&X;
  Key=FString::Printf(TEXT("geiger_landing_%d"),N);
  Page=FString::Printf(TEXT("The counter at the scorched ring out by %s: it climbs from the edge and pegs in the middle, and a long way out it is still above the odd tick."),Ring?*Ring->Title:TEXT("the land"));
  // Pegged in the ring: a jar of the soil, which Dr. Ward pays for.
  const FString Jar=FString::Printf(TEXT("geiger_sample_%d"),N);
  if(Clean>.85f&&!F->HasFinding(Jar))
  {
   const int32 Paid=F->EarnSide(10,TEXT("geiger jar"));
   F->RecordEvidence(Jar,S47HapPay::JarFound(Paid,Ring?Ring->Title:FString(TEXT("the land"))));
   if(M->UI)M->UI->Toast(S47HapPay::JarToast(Paid),5);
  }
 }
 else if(What.StartsWith(TEXT("marks:"))){Key=TEXT("geiger_")+What.Replace(TEXT(":"),TEXT("_d"));Page=TEXT("The counter over the marks: well above background, highest in the middle of them.");}
 else if(What.StartsWith(TEXT("trace:")))
 {
  const FString Place=F->Director?F->Director->EventPlace():FString();
  const FString Title=Place.IsEmpty()||!F->Director?FString(TEXT("the marked ground")):F->Director->LightPlaceTitle(Place);
  Key=TEXT("geiger_trace_d")+What.RightChop(6);
  Page=FString::Printf(TEXT("The counter over the marks at %s: above background, highest in the middle of them, falling off within a few paces."),*Title);
 }
 else if(What.StartsWith(TEXT("place:")))
 {
  const FString Id=What.RightChop(6);const FS47Places::FDef* D=FS47Places::Def(Id);
  Key=TEXT("geiger_place_")+Id;
  Page=FString::Printf(TEXT("The counter at %s, where a bearing pointed: a little above background, and steady."),D?D->Title:TEXT("a place"));
 }
 if(Key.IsEmpty()||F->HasFinding(Key))return;
 F->RecordEvidence(Key,Page);
 UE_LOG(LogS47Happen,Display,TEXT("S47: counter reads %.2f at %s, %.0f m: kept as %s"),Dose,*What,NearM,*Key);
 M->RequestAutosave();
}
// ---------------------------------------------------------------- GEIGER-USE-20261114: the counter as a tool (S47GeigerSurvey.h)
namespace S47HapGeiger
{
 // A fresh draw each time it is asked (the counts are never twice the same), from the seed and the clock.
 FRandomStream Draw(int32 Seed,double Clock,int32 Salt){return FRandomStream(int32(uint32(Seed)*2654435761U^uint32(FMath::Fmod(FMath::Abs(Clock)*16.,2e9))^uint32(Salt)*40503U));}
}
void FS47Happenings::StepSurvey(double Dt)
{
 FS47FreeformSession* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!F->RulesLive()||!M->Web){EndSurvey();return;}
 const double Clk=F->Clock();
 FVector2D Road;
 if(!F->EventPlaces||!F->EventPlaces->PlayerRoad(Road)){EndSurvey();return;}
 FRandomStream Rng=S47HapGeiger::Draw(F->Seed(),Clk,1114);
 // Held to the sleeve in that hour, for a few seconds: one record, and a jar of it can be taken (FS47FreeformSession::TakeSleeveSample).
 if(Survey.SleeveFrom>=0&&Clk-Survey.SleeveFrom>=0&&Clk-Survey.SleeveFrom<S47Geiger::BodyWindow(S47Geiger::BodyKeeps())&&Survey.SleeveKey.IsEmpty()&&bGeigerHeld&&(bBodyHeld||Clk-Survey.SleeveFrom<S47Geiger::SleeveFor))
 {
  Survey.SleeveHeld+=Dt;
  if(Survey.SleeveHeld>=S47Geiger::SleeveHoldS)
  {
   const float Ground=FMath::Max(.005f,Dose-S47Geiger::SleeveDose(Clk-Survey.SleeveFrom)-BodyExcess(Clk-Survey.SleeveFrom)-StoneTick());
   const bool bStation=Survey.StationCpm>0;
   const int32 Read=S47Geiger::Cpm(FMath::Max(0.f,Dose-StoneTick()),Rng,20),Against=bStation?Survey.StationCpm:S47Geiger::Cpm(Ground,Rng,20);
   Survey.SleeveKey=FString::Printf(TEXT("geiger-sleeve-%d-%d"),F->Day(),int32(Clk));Survey.SleeveAt=Clk;
   F->RecordEvidence(Survey.SleeveKey,S47Geiger::SleeveLine(Read,Against,bStation));
   if(M->UI)M->UI->Toast(TEXT("The counter against my sleeve: noted. The sample kit can swab it."),4.f);
   UE_LOG(LogS47Happen,Display,TEXT("S47: counter on the sleeve %.0f s after coming to: %d cpm against %d"),Clk-Survey.SleeveFrom,Read,Against);
   UE_LOG(LogS47Happen,Display,TEXT("S47: geiger: the sleeve over background (%d cpm, %.0f h after)"),Read,(Clk-Survey.SleeveFrom)/3600.);
   M->RequestAutosave();
  }
 }
 else Survey.SleeveHeld=0;
 // At SARO: held up out in the yard for a few seconds, the station's background, once a day.
 if(M->Web->Area()==TEXT("saro"))
 {
  EndSurvey();
  // N-64: held to the OPS chair or the cot the morning after a taking: it reads over the station (said once a taking, per place)
  if(bGeigerHeld&&Survey.SleeveFrom>=0)
  {
   FString Which;const float Over=BodyPlaces(M->Player->Pos,Which);
   if(!Which.IsEmpty()&&!BodyLogged.Contains(Which))
   {
    BodyLogged+=Which+TEXT(";");
    const int32 Read=S47Geiger::Cpm(FMath::Max(0.f,Dose-StoneTick()),Rng,20),Against=Survey.StationCpm>0?Survey.StationCpm:S47Geiger::Cpm(.015f,Rng,20);
    UE_LOG(LogS47Happen,Display,TEXT("S47: geiger: the %s at %s reads over the station (%d cpm against %d, +%.3f, %.0f h after)"),*Which,Which==TEXT("chair")?TEXT("OPS"):TEXT("the station"),Read,Against,Over,(Clk-Survey.SleeveFrom)/3600.);
   }
  }
  if(bGeigerHeld&&!S47SaroSave::InStation(M))
  {
   Survey.StationHeld+=Dt;
   const FString Key=FString::Printf(TEXT("geiger-station-bg.d%d"),F->Day());
   if(Survey.StationHeld>=S47Geiger::StationHoldS&&!F->HasFinding(Key))
   {
    // the yard's own, not the clothes the first hour after coming to
    const float Yard=FMath::Max(.005f,Dose-(Survey.SleeveFrom>=0?S47Geiger::SleeveDose(Clk-Survey.SleeveFrom)+BodyExcess(Clk-Survey.SleeveFrom):0.f)-StoneTick());
    const int32 Read=FMath::Max(1,S47Geiger::Cpm(Yard,Rng,60));
    Survey.StationCpm=Read;Survey.StationAt=Clk;
    F->RecordEvidence(Key,S47Geiger::StationLine(F->Day(),Clk,Read));
    if(M->UI)M->UI->Toast(TEXT("Background at the station: noted. Out there the counter reads against it."),4.f);
    UE_LOG(LogS47Happen,Display,TEXT("S47: station background %d cpm (dose %.3f)"),Read,Dose);
    M->RequestAutosave();
   }
  }
  else Survey.StationHeld=0;
  return;
 }
 Survey.StationHeld=0;
 // Out on the land: held up and walked, a reading every few metres at the place it is nearest.
 if(!bGeigerHeld){EndSurvey();return;}
 const FS47EventPlace* P=F->EventPlaces->NearestTo(Road,S47Geiger::PlaceM);
 if(!P){EndSurvey();return;}
 const int32 Night=FS47FreeformSession::NightOf(Clk);
 if(Survey.Active()&&(Survey.Place()!=P->Id||Survey.Night()!=Night))EndSurvey();
 if(!Survey.Active())Survey.Start(P->Id,P->Title,P->X,P->Z,Night);
 if(Survey.Log(Road.X,Road.Y,S47Geiger::Cpm(CleanDose(),Rng,15),Clk)&&Survey.Full())EndSurvey();
}
void FS47Happenings::EndSurvey()
{
 if(!Survey.Active())return;
 FS47FreeformSession* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!M->Web){Survey.Drop();return;}
 // What the line may name: the truck, the place's way in, the other places about it.
 TArray<FS47GeigerSurvey::FMark> Marks;
 const FString Area=M->Web->Area();
 if(M->World)if(FS47Truck* T=M->World->TruckHere()){double RX=0,RZ=0;if(S47OpenLand::RoadOf(Area,T->Position.X,T->Position.Z,RX,RZ))Marks.Add({TEXT("the truck"),RX,RZ});}
 if(F->EventPlaces)if(const FS47EventPlace* P=F->EventPlaces->Find(Survey.Place()))
 {
  if(FVector2D::Distance(FVector2D(P->EntryX,P->EntryZ),FVector2D(P->X,P->Z))>3)Marks.Add({TEXT("the way in"),P->EntryX,P->EntryZ});
  for(const FS47EventPlace& O:F->EventPlaces->All())if(O.Id!=P->Id&&FVector2D::Distance(FVector2D(O.X,O.Z),FVector2D(P->X,P->Z))<700)Marks.Add({O.Title,O.X,O.Z});
 }
 const FString Place=Survey.Place();const int32 Night=Survey.Night();const int32 N=Survey.Count();
 FS47GeigerSurvey::FHot Hot;
 const FString Line=Survey.Close(Survey.StationCpm,Marks,&Hot,S47Hive::SurveyCopyOn());
 // N-70: the walk is kept (the hive notes that this place has one) and what it pushed out of the six is let go
 if(!Survey.LastWalkPlace.IsEmpty())S47Hive::NoteSurveyWalk(Survey.LastWalkPlace,Survey.LastWalkNight);
 if(!Survey.EvictedPlace.IsEmpty())S47Hive::DropSurveyWalk(Survey.EvictedPlace);
 if(Line.IsEmpty())return;
 FString Key=FString::Printf(TEXT("geiger-survey.%s.n%d"),*Place,Night);
 for(int32 K=2;K<=5&&F->HasFinding(Key);++K)Key=FString::Printf(TEXT("geiger-survey.%s.n%d.%d"),*Place,Night,K);
 if(F->HasFinding(Key))return;
 F->RecordEvidence(Key,Line);
 if(!Hot.Place.IsEmpty()){Hot.Key=Key;Survey.Keep(Hot);}
 // FELT-0212 (s47.field.Questions): a hotspot is the counter's WHERE for the source there, paid once as the needle's fix is
 bool bSaid=false;
 if(!Hot.Place.IsEmpty()&&S47FieldQuestions::On()&&F->SourcesLive())
  if(const FString Src=F->FieldSources.Near(Night,Hot.X,Hot.Z);!Src.IsEmpty()&&!F->FieldPay.Has(Src,TEXT("survey"))) // surveyed and paid before: the plain line, no "paid before"
  {
   FS47FreeformSession::EFieldPay Why=FS47FreeformSession::EFieldPay::Paid;
   const int32 Paid=F->EarnFieldFor(S47FieldQuestions::SurveyPay,TEXT("counter survey"),Src,TEXT("survey"),&Why,F->Clock());
   if(M->UI)M->UI->Toast(TEXT("The counter climbed here: the place is on the survey. ")+FS47FreeformSession::FieldPayLine(Paid,Why),4.f);
   UE_LOG(LogS47Happen,Display,TEXT("S47: counter survey hot spot for %s: paid %d"),*Src,Paid);
   bSaid=true;
  }
 if(!bSaid&&M->UI)M->UI->Toast(TEXT("The counter's readings here: noted."),3.f);
 UE_LOG(LogS47Happen,Display,TEXT("S47: counter survey at %s, night %d, %d readings%s: %s"),*Place,Night,N,Hot.Place.IsEmpty()?TEXT(""):*FString::Printf(TEXT(", hot spot %.0f %.0f at %d cpm"),Hot.X,Hot.Z,Hot.Cpm),*Line);
 M->RequestAutosave();
}
bool FS47Happenings::GeigerToJar(int32 Jar,FString& Words)
{
 Words.Reset();
 FS47FreeformSession* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!GeigerBuilt())return false;
 const FS47FieldSamples::FSample* S=F->Samples.Find(Jar);
 if(!S||!S->bIn)return false;
 const double Clk=F->Clock();
 // From what it came from: the source's start where there is one, the jar's own clock otherwise.
 double From=S->At;
 if(const FS47FieldSources::FSource* Src=F->FieldSources.Find(S->SourceId);Src&&Src->From>=0)From=FMath::Min(From,Src->From);
 const bool bHot=Survey.HotNear(S->X,S->Z,S->Night)!=nullptr;
 const float Bench=S47Geiger::Background(F->Seed(),0,0);
 FRandomStream Rng=S47HapGeiger::Draw(F->Seed(),Clk,Jar);
 const int32 Read=S47Geiger::Cpm(Bench+S47Geiger::JarDose(S->Kind,S->Trace,(Clk-From)/3600.,bHot),Rng,60),Own=S47Geiger::Cpm(Bench,Rng,60);
 Words=S47Geiger::BenchLine(FString::Printf(TEXT("jar %d, %s"),Jar,*S47Samples::Label(S->Kind,S->Trace)),F->Day(),Clk,Read,Own);
 F->RecordEvidence(FString::Printf(TEXT("geiger-bench.jar%d.d%d"),Jar,F->Day()),Words);
 UE_LOG(LogS47Happen,Display,TEXT("S47: counter to jar %d at the bench, %.1f h after: %d cpm, bench %d"),Jar,(Clk-From)/3600.,Read,Own);
 return true;
}
bool FS47Happenings::GeigerToFragment(FString& Words)
{
 Words.Reset();
 FS47FreeformSession* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F||!GeigerBuilt()||!F->Field||F->Field->InventoryCount(TEXT("fragment"))+F->Field->InventoryCount(TEXT("archived_fragment"))<=0)return false;
 const double Clk=F->Clock();
 // When it came out of the ground is not known: what it reads the first time is its own, and it falls from there as the unknown does.
 if(Survey.FragFrom<0){FRandomStream First=S47HapGeiger::Draw(F->Seed(),0,4711);Survey.FragA=.10f+.06f*First.FRand();Survey.FragFrom=Clk;}
 const float Bench=S47Geiger::Background(F->Seed(),0,0);
 FRandomStream Rng=S47HapGeiger::Draw(F->Seed(),Clk,99);
 const int32 Read=S47Geiger::Cpm(Bench+Survey.FragA*S47Geiger::Decay((Clk-Survey.FragFrom)/3600.),Rng,60),Own=S47Geiger::Cpm(Bench,Rng,60);
 Words=S47Geiger::BenchLine(TEXT("the field fragment"),F->Day(),Clk,Read,Own);
 F->RecordEvidence(FString::Printf(TEXT("geiger-bench.fragment.d%d"),F->Day()),Words);
 M->RequestAutosave();
 return true;
}
FString FS47Happenings::GeigerJarNote(int32 Jar)
{
 FS47FreeformSession* F=M&&M->Freeform?M->Freeform.Get():nullptr;
 if(!F)return FString();
 const FS47FieldSamples::FSample* S=F->Samples.Find(Jar);
 const FS47GeigerSurvey::FHot* H=S?Survey.HotNear(S->X,S->Z,S->Night):nullptr;
 if(!H)return FString();
 const FString Line=S47Geiger::HotJarLine(Jar,H->Title,S47Geiger::JarDose(S->Kind,S->Trace,0,false)>0);
 F->RecordEvidence(FString::Printf(TEXT("sample-hot.jar%d"),Jar),Line);
 return Line;
}
FString FS47Happenings::SleeveRecord(double Clock) const
{
 return !Survey.SleeveKey.IsEmpty()&&Clock>=Survey.SleeveAt&&(S47Geiger::BodyKeeps()?Survey.SleeveFrom>=0&&Clock-Survey.SleeveFrom<S47Geiger::BodyFor:Clock-Survey.SleeveAt<=S47Geiger::SleeveKeep)?Survey.SleeveKey:FString();
}
// Held up low in the view while it climbs: a case, a cream dial with a red end and a needle. Nothing on the HUD. VISIBLE-GEAR-20261114
// (Tom: no hands, the things themselves show): where S47HeldView's table says, on the right; on the left while the right hand holds
// something and the left is free; out of the picture while both are taken or the field camera is raised (it still ticks).
void FS47Happenings::PoseGeiger(bool bShow)
{
 if(!M||!M->Player||!IsValid(M->Web.Get()))return;
 FProp* P=bShow?Prop(TEXT("geiger")):FindProp(TEXT("geiger"));
 bGeigerUp=bShow&&P;
 if(!P)return;
 if(!bShow){ShowProp(*P,false);return;}
 const S47HeldView::ESlot Side=S47HeldView::Resolve(S47HeldView::Gather(M,true)).Geiger;
 if(Side==S47HeldView::ESlot::None){ShowProp(*P,false);return;}
 const FS47Cam Cam=FS47Cam::Of(M->Player);
 FVector Base=S47HeldView::At(Cam,S47HeldView::EGear::Geiger,Side);
 if(!S47HeldView::Fit(M,Cam,Base)){ShowProp(*P,false);return;} // against a wall: back toward the eye, or out of the picture
 const FQuat Q=S47HeldView::Turn(Cam,S47HeldView::EGear::Geiger,Side);
 const int32 Last=P->Parts.Num()-1;
 for(int32 I=0;I<P->Parts.Num();++I)
 {
  FProp::FPart& Pt=P->Parts[I];UStaticMeshComponent* C=Pt.C.Get();if(!IsValid(C))continue;
  FVector Local=Pt.At;FQuat Turn=S47Three::Euler(Pt.Pitch,Pt.Yaw,Pt.Roll,TEXT("YXZ"));
  if(I==Last)
  {
   // The needle, about its pivot low on the dial (its At): full left at nothing, full right where it pegs.
   const double A=FMath::Lerp(1.05,-1.05,double(Needle));
   const FQuat R=S47Three::Euler(0,0,A,TEXT("XYZ"));
   Local=Pt.At+R.RotateVector(FVector(0,Pt.Size.Y*.5,0));Turn=R;
  }
  double E[16];S47Three::Compose(Base+Q.RotateVector(Local),Q*Turn,Pt.Size,E);
  C->SetWorldTransform(S47Three::MatToUE(E));
 }
 ShowProp(*P,true);
}

// ---------------------------------------------------------------- F10
bool FS47Happenings::DevStart(const FString& Id,const FString& Variant,FString& Why)
{
 if(!Ids().Contains(Id)){Why=TEXT("no such happening");return false;}
 const bool bGround=!S47Hap::Background(Id);
 if(bGround&&!Now.Id.IsEmpty())EndEvent(false);
 if(Id==TEXT("cattle_ring"))Sites.RemoveAll([](const FSite& S){return S.Kind==TEXT("cattle");});
 if(Id==TEXT("stranded_rv"))Sites.RemoveAll([](const FSite& S){return S.Kind==TEXT("rv");});
 if(Id==TEXT("cb_stranded"))Sites.RemoveAll([](const FSite& S){return S.Kind==TEXT("truck");});
 if(Id==TEXT("cb_echo")&&Deeds.IsEmpty())Deed(TEXT("You stood out in the yard and looked at the antennas."));
 if(Id==TEXT("landing"))Sites.RemoveAll([](const FSite& S){return S.Kind==TEXT("landing");});
 if(!StartEvent(Id,Variant,true,Why))return false;
 // "ring": what a landing leaves, without waiting for it to come down; its bearing on the map as if it had been seen.
 if(Id==TEXT("landing")&&Variant==TEXT("ring")){Now.bSeen=true;Now.Stage=2;Now.Age=Now.Len;StepLanding(0);}
 return true;
}
bool FS47Happenings::LiveAt(FVector& Out) const
{
 if(Now.Id==TEXT("hitchhiker")||Now.Id==TEXT("humor")||Now.Id==TEXT("landing")||Now.Id==TEXT("big_night"))return WorldOf(Now.X,Now.Z,Out);
 if(Now.Id==TEXT("car_dies")||Now.Id==TEXT("dogs_hush")||Now.Id==TEXT("phone_empty")||Now.Id==TEXT("horizon_figure")||Now.Id==TEXT("room6_tv")||Now.Id==TEXT("dust_devil")||Now.Id==TEXT("car_light")||Now.Id==TEXT("figure_near")||Now.Id==TEXT("road_glimpse")
  ||Now.Id==TEXT("eyes_window")||Now.Id==TEXT("beam_figure")||Now.Id==TEXT("dish_lights")){Out=Now.At;return true;}
 return false;
}
void FS47Happenings::DevClear(bool bSites)
{
 if(!Now.Id.IsEmpty())EndEvent(false);
 S47RoadAnchors::CloseAct(FString()); // ANCHOR-ROAD-20261203: nothing of the road's anchors left holding
 if(bDimmed&&M&&M->World){M->World->Trouble.Dim=1;bDimmed=false;}
 Says.Reset();
 if(bSites)Sites.Reset();
 StopSpineFencePale();N3AwayPrevClock=-1.;
 RedHillStop();if(bRedHillForced&&!bRedHillTest){bRedHillForced=false;RedHillDevPlace.Empty();} // SCEN-REDHILL-20261122: what it drew is put away (drawn again if it is still its night); an F10 line's red light is over with it
 bDriveOutDev=false;
 HideAll();
}

// ---------------------------------------------------------------- self-test
// M1-FLOOR-20261112: the night's floor by itself (FloorOpen, FloorOrder, the rhythm's Loosens), a night walked minute by minute.
bool FS47Happenings::FloorSelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const TCHAR* Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s happenings floor: %s"),B?TEXT("PASS"):TEXT("FAIL"),Why));};
 const uint32 SaroIn=S47Hap::NeedIndoors|S47Hap::NeedSaro,InTruck=S47Hap::NeedDrive,OnFoot=S47Hap::NeedFoot,InTown=S47Hap::NeedFoot|S47Hap::NeedTown;
 const auto FitsHere=[](const FString& Id,uint32 Where){for(const S47HapFloor::FFit& Fit:S47HapFloor::Fits)if(Id==Fit.Id&&(Where&Fit.Where)==Fit.Where)return true;return false;};
 Check(!FloorOpen(25.99,5,false,0,false)&&FloorOpen(26.,5,false,0,false)&&FloorOpen(29.4,5,false,0,false)&&!FloorOpen(29.5,5,false,0,false),TEXT("it opens at 02:00 on the night's clock (M1-FLOOR-20261113: was 03:00) and closes at half past five"));
 Check(!FloorOpen(27.5,5,true,0,false)&&!FloorOpen(27.5,5,false,5,false)&&FloorOpen(27.5,5,false,4,false)&&!FloorOpen(27.5,5,false,0,true)&&FloorOpen(27.5,1,false,0,false)==S47WeekCurve::On()&&FloorWakeRule(true,false,false,1,0,false,false,0.,false)<0,
  TEXT("not on a night with something noticed, not twice in a night, not on an authored night (Story, the big night), nor the first unless the week curve is on (WEEK-CURVE-20261122), and the first night's wakes nobody"));
 Check(FloorFrom>=S47NightTiers::FullHour(2)&&FloorFrom>=S47NightTiers::FullHour(S47NightTiers::LateFromNight),TEXT("it never opens before the night's full tier, in any week"));
 // Where the player is decides what it offers; nothing in it is a danger, a scare at the window or in the beam, humour or the crossing.
 {
  bool bClean=true,bHeardFirst=true,bSmall=true;
  for(const uint32 Sit:{SaroIn,InTruck,OnFoot,InTown,S47Hap::NeedFoot|S47Hap::NeedSaro,S47Hap::NeedFoot|S47Hap::NeedMotel})for(const bool bCalm:{false,true})for(int32 Night=2;Night<=9;++Night)
  {
   bool bSeenYet=false;
   for(const FString& Id:FloorOrder(Sit,bCalm,47,Night))
   {
    bClean&=!IsDanger(Id)&&FitsHere(Id,Sit)&&Id!=TEXT("eyes_window")&&Id!=TEXT("beam_figure")&&Id!=TEXT("humor")&&Id!=TEXT("road_glimpse")&&Id!=TEXT("landing");
    if(!FloorHeard(Id))bSeenYet=true;else bHeardFirst&=!bSeenYet;
    if(bCalm)bSmall&=(NeedMask(Id)&S47Hap::NeedSmall)!=0;
   }
  }
  Check(bClean,TEXT("what the floor offers fits where the player is, and is never a danger, a scare, humour or something far off"));
  Check(bHeardFirst,TEXT("what is heard or felt at the player as it starts comes before what must be seen"));
  Check(bSmall,TEXT("on a calm night only the small ones"));
  const TArray<FString> Saro=FloorOrder(SaroIn,false,47,5),Cab=FloorOrder(InTruck,false,47,5),Out=FloorOrder(OnFoot,false,47,5),Town=FloorOrder(InTown,false,47,5);
  Check(Saro.Contains(TEXT("array_burst"))&&!Saro.Contains(TEXT("car_dies"))&&Cab.Contains(TEXT("car_dies"))&&Cab.Contains(TEXT("cb_stranded"))&&!Cab.Contains(TEXT("array_burst"))
   &&Out.Contains(TEXT("animals_flee"))&&Out.Contains(TEXT("dogs_hush"))&&!Out.Contains(TEXT("cb_stranded"))&&Town.Contains(TEXT("town_blackout"))&&Town.Contains(TEXT("phone_empty")),
   TEXT("indoors at SARO the array, in the truck its electrics and the CB, on foot the animals, in Caliche its lamps and the phone"));
  Check(FloorOrder(SaroIn,true,47,5).IsEmpty()&&FloorUneaseFits(1)&&FloorUneaseFits(9)&&!FloorUneaseFits(2)&&!FloorUneaseFits(19)&&!FloorUneaseFits(11)&&!FloorUneaseFits(12)&&!FloorUneaseFits(14),
   TEXT("a calm night indoors at SARO falls to a piece of unease at the player (knocks, the hum), never your name, the note, or one that waits for a moment"));
 }
 // A night walked minute by minute from seven to six: nothing noticed by two gets exactly one offer, at two, that fits the place;
 // something noticed at 01:10 gets none.
 {
  int32 Nights=0,Once=0,Never=0;bool bFits=true;
  const uint32 Places[]={SaroIn,InTruck,OnFoot,InTown};
  for(const int32 Seed:{1,47,123456})for(int32 Night=2;Night<=30;++Night)
  {
   const uint32 Sit=Places[(Seed+Night)%4];
   const bool bCalm=FS47NightRhythm::Quiet(Seed,Night);
   int32 Offers=0,Done=0,Later=0,LaterDone=0;double First=-1;
   for(int32 Minute=19*60;Minute<30*60;++Minute)
   {
    const double Hr=Minute/60.;
    if(FloorOpen(Hr,Night,false,Done,false))
    {
     ++Offers;Done=Night;if(First<0)First=Hr;
     const TArray<FString> Order=FloorOrder(Sit,bCalm,Seed,Night);
     // The first of tonight's order where it is (the world's own refusals aside), or a piece of unease.
     bFits&=Order.IsEmpty()||FitsHere(Order[0],Sit);
    }
    if(FloorOpen(Hr,Night,Minute>=25*60+10,LaterDone,false)){++Later;LaterDone=Night;}
   }
   ++Nights;
   Once+=Offers==1&&FMath::IsNearlyEqual(First,FloorFrom)?1:0;
   Never+=Later==0?1:0;
  }
  Check(Once==Nights&&bFits,TEXT("a night with nothing noticed by 02:00 gets exactly one floor offer, at 02:00, that fits where the player is"));
  Check(Never==Nights,TEXT("a night with something noticed (01:10) gets no floor offer"));
 }
 // What the rhythm gives way on, and what it never does.
 Check(FS47Rhythm::Loosens(TEXT("cooldown"))&&FS47Rhythm::Loosens(TEXT("budget"))&&FS47Rhythm::Loosens(TEXT("not_drawn_tonight"))
  &&!FS47Rhythm::Loosens(TEXT("tier"))&&!FS47Rhythm::Loosens(TEXT("outside_hours"))&&!FS47Rhythm::Loosens(TEXT("rest"))&&!FS47Rhythm::Loosens(TEXT("spacing"))
  &&!FS47Rhythm::Loosens(TEXT("slot_taken:peek"))&&!FS47Rhythm::Loosens(TEXT("danger_night"))&&!FS47Rhythm::Loosens(TEXT("not_here"))&&!FS47Rhythm::Loosens(TEXT("tutorial")),
  TEXT("the rhythm loosens only its cooldowns, budgets and draws: never the tier, the hours, the rest, the spacing or what holds the ground"));
 // M1-FLOOR-20261113 (the third natural tour of 13 November: nights 4, 7, 10 and 15 with nothing noticed). Wherever the player is,
 // on every night of the month from the second, something the floor has that is heard or felt at the player as it starts may come
 // there from two to four, by its own hours, tier and first day as the embedded rules have them, asked loosened as the floor asks
 // them. A calm night keeps to the small ones and the unease, and has its own there too; only a parked cab with the radio off has
 // nothing small to hear (the song on the radio wants it on), and waits for the player to drive, step out or turn it on.
 {
  FS47Rhythm Rules47(nullptr);Rules47.UseEmbedded();
  const auto MayAt=[&Rules47](const TCHAR* Id,int32 Night,double NightHr)
  {
   FS47RhythmNow Asked;Asked.Day=Night;Asked.Clock=(Night-1)*86400.+NightHr*3600.;
   return Rules47.May(FName(Id),Asked,nullptr,true).bMay;
  };
  struct FFloorPlace{const TCHAR* Name;uint32 Sit;bool bSpeed,bRadio;};
  const FFloorPlace FloorPlaces[]={{TEXT("indoors at SARO"),SaroIn,false,false},{TEXT("parked in the truck"),InTruck,false,false},{TEXT("driving"),InTruck,true,false},
   {TEXT("on foot in the field"),OnFoot,false,false},{TEXT("on foot in SARO's yard"),S47Hap::NeedFoot|S47Hap::NeedSaro,false,false},{TEXT("on foot in Caliche"),InTown,false,false},
   {TEXT("indoors at the motel"),S47Hap::NeedIndoors|S47Hap::NeedMotel,false,false},{TEXT("parked, the radio on"),InTruck,false,true}};
  // The first of what may come there at that hour, heard as it starts: the floor's events (car_dies only at speed), then its unease
  // (the radio's song only with the radio on).
  const auto HeardHere=[&](const FFloorPlace& Pl,bool bCalm,int32 Night,double NightHr)->FString
  {
   for(const FString& Id:FloorOrder(Pl.Sit,bCalm,47,Night))
   {
    if(!FloorHeard(Id)||(Id==TEXT("car_dies")&&!Pl.bSpeed))continue;
    if(MayAt(*Id,Night,NightHr))return Id;
   }
   for(int32 I=0;I<UneaseCount();++I)
   {
    const uint32 Need=FloorUneaseWhere(I);
    if(Need==0||(Pl.Sit&Need)!=Need||(I==6&&!Pl.bRadio))continue;
    if(MayAt(TEXT("unease"),Night,NightHr))return FString::Printf(TEXT("unease %d"),I+1);
   }
   return FString();
  };
  for(const bool bCalm:{false,true})for(const FFloorPlace& Pl:FloorPlaces)
  {
   const bool bGap=bCalm&&Pl.Sit==InTruck&&!Pl.bSpeed&&!Pl.bRadio;
   FString Missing;
   for(int32 Night=2;Night<=30&&Missing.IsEmpty();++Night)
   {
    for(const double NightHr:{FloorFrom,26.75,27.5,27.95})
    {
     if(HeardHere(Pl,bCalm,Night,NightHr).IsEmpty())
     {
      Missing=FString::Printf(TEXT("night %d %02d:%02d"),Night,int32(NightHr)-24,int32(FMath::Fmod(NightHr,1.)*60.+.5));
      break;
     }
    }
   }
   if(bGap)
   {
    Check(!Missing.IsEmpty(),TEXT("a calm night parked in the cab with the radio off has nothing small to hear: the floor waits for the player (known, said here)"));
   }
   else
   {
    const FString Line=FString::Printf(TEXT("%s night, %s: something heard at the player fits every night from the second, from 02:00 to 04:00%s"),bCalm?TEXT("a calm"):TEXT("an ordinary"),Pl.Name,Missing.IsEmpty()?TEXT(""):*(TEXT(" (none at ")+Missing+TEXT(")")));
    Check(Missing.IsEmpty(),*Line);
   }
  }
  // The week's gate (M7): what is held to a later week is not what it falls to before that day.
  Check(!MayAt(TEXT("town_blackout"),10,27.)&&MayAt(TEXT("town_blackout"),18,27.)&&!MayAt(TEXT("missing_person"),3,27.)&&MayAt(TEXT("missing_person"),4,27.)&&MayAt(TEXT("cb_stranded"),2,27.95)&&!MayAt(TEXT("cb_stranded"),2,28.),
   TEXT("asked as the floor asks: Caliche's blackout from day 18, the missing man from day 4, the stranded driver until 04:00"));
  // The tiers hold the floor too: a glimpse not before midnight, and nothing the floor offers is a full meeting or a danger.
  bool bTiers=true;
  for(const S47HapFloor::FFit& Fit:S47HapFloor::Fits)
  {
   if(const FS47RhythmEvent* E=Rules47.Data().Find(FName(Fit.Id)))bTiers&=E->Tier!=ES47Allowed::Full&&E->Level!=ES47RhythmLevel::Danger;
  }
  Check(bTiers&&!MayAt(TEXT("horizon_figure"),5,23.5)&&MayAt(TEXT("horizon_figure"),5,26.),TEXT("the floor offers hints and glimpses only, each in its own tier (the figure on the rise not before midnight)"));
 }
 // FLOOR-DANGER-20261117 (Tom, 17 Nov: the reserve may be calm, unsettling or dangerous; week 1 stays without danger). The week's
 // danger from the embedded file decides, once a night by the seed, whether the floor asks a danger first; each is still asked by
 // its own first day (TryEvent), and refused, the night falls to the calm order as before.
 {
  FS47Rhythm RulesD(nullptr);RulesD.UseEmbedded();
  const FS47RhythmData& DD=RulesD.Data();
  const auto FirstGoes=[&DD](const TArray<FString>& Order,int32 Day,const TArray<FString>& Refused)->FString
  {
   // As StepFloor walks it: the dangers ahead, then the rest; the first day held as TryEvent holds it, the world's refusals given.
   for(const FString& Id:Order)
   {
    if(Refused.Contains(Id))continue;
    if(const FS47RhythmEvent* Ev=DD.Find(FName(*Id)))if(Day<Ev->FromDay)continue;
    return Id;
   }
   return FString();
  };
  bool bWeekOne=true,bNeverDanger=true;
  for(int32 Day=1;Day<=4;++Day)bWeekOne&=DD.Week(Day).Danger<=0.f;
  for(const int32 Seed:{1,47,123456})for(int32 Night=2;Night<=30;++Night)
  {
   const float Wd=DD.Week(Night).Danger;
   const bool bLean=FloorLeansDanger(Wd,false,Seed,Night);
   if(Wd<=0.f)
   {
    bNeverDanger&=!bLean;
    for(const uint32 Sit:{SaroIn,InTruck,OnFoot,InTown})for(const FString& Id:FloorOrder(Sit,false,Seed,Night,bLean,true))bNeverDanger&=!IsDanger(Id);
   }
   bNeverDanger&=!FloorLeansDanger(Wd,true,Seed,Night)&&!FloorLeansDanger(0.f,false,Seed,Night);
  }
  Check(bWeekOne&&bNeverDanger,TEXT("a day with the week's danger at 0 (days 1-4), or a calm night, never has a danger from the floor"));
  // A spread of rolls at danger .5: about half the nights lean, not all and not none.
  int32 Half=0;for(int32 Night=1;Night<=400;++Night)Half+=FloorLeansDanger(.5f,false,47,Night)?1:0;
  Check(Half>120&&Half<280,*FString::Printf(TEXT("at danger 0.5 about half the nights lean dangerous (%d of 400)"),Half));
  // Driving, from day 3, a night that leans dangerous: the light over the cab comes first (the woman by the road waits for day 12,
  // the voice for a wrong answer on the CB); on foot the figure, from day 10.
  bool bCab=true,bFoot=true,bAhead=true,bFall=true;
  for(const int32 Seed:{1,47,123456})for(int32 Day=3;Day<=30;++Day)
  {
   const TArray<FString> Cab=FloorOrder(InTruck,false,Seed,Day,true,false);
   bCab&=FirstGoes(Cab,Day,{})==TEXT("car_light")||(Day>=12&&FirstGoes(Cab,Day,{})==TEXT("hitchhiker"));
   bCab&=!Cab.Contains(TEXT("cb_echo"))&&FloorOrder(InTruck,false,Seed,Day,true,true).Contains(TEXT("cb_echo"))&&!Cab.Contains(TEXT("figure_near"));
   const TArray<FString> Out=FloorOrder(OnFoot,false,Seed,Day,true,true);
   bFoot&=Day>=10?FirstGoes(Out,Day,{})==TEXT("figure_near"):!IsDanger(FirstGoes(Out,Day,{}));
   bFoot&=!Out.Contains(TEXT("car_light"))&&!Out.Contains(TEXT("hitchhiker"))&&!Out.Contains(TEXT("cb_echo"));
   // The dangers stand ahead of everything else, and are dropped on a calm night.
   for(const uint32 Sit:{InTruck,OnFoot,InTown,SaroIn})
   {
    const TArray<FString> Lean=FloorOrder(Sit,false,Seed,Day,true,true),Plain=FloorOrder(Sit,false,Seed,Day);
    int32 K=0;while(K<Lean.Num()&&IsDanger(Lean[K]))++K;
    bool bRestPlain=Lean.Num()-K==Plain.Num();
    for(int32 J=0;bRestPlain&&J<Plain.Num();++J)bRestPlain&=Lean[K+J]==Plain[J];
    bAhead&=bRestPlain&&FloorOrder(Sit,true,Seed,Day,true,true)==FloorOrder(Sit,true,Seed,Day);
    // Every danger refused (the rhythm, no highway, today already): the first to go is the calm order's own.
    TArray<FString> AllDanger;for(const FString& Id:Lean)if(IsDanger(Id))AllDanger.Add(Id);
    bFall&=FirstGoes(Lean,Day,AllDanger)==FirstGoes(Plain,Day,{});
   }
  }
  Check(bCab,TEXT("driving from day 3 on a night that leans dangerous, the floor starts with the light over the cab (the woman from day 12; the CB's voice only when armed)"));
  Check(bFoot,TEXT("on foot the figure on the open ground comes first from day 10, and nothing of the truck's"));
  Check(bAhead,TEXT("the dangers stand ahead of the calm order, which is otherwise unchanged; a calm night has none"));
  Check(bFall,TEXT("a danger refused falls back to the calm order: the same first event as a night that does not lean"));
  Check(FCString::Strcmp(FloorKind(TEXT("car_light")),TEXT("dangerous"))==0&&FCString::Strcmp(FloorKind(TEXT("dogs_hush")),TEXT("calm"))==0&&FloorHeard(TEXT("car_light"))&&!FloorHeard(TEXT("figure_near")),
   TEXT("the floor's log names the kind: dangerous or calm (unease: unsettling)"));
 }
 // FLOOR-SLEEP-20261117: a sleep over a night with nothing noticed is broken for the floor at 02:00 and up to twenty minutes; what
 // FloorWakeRule asks is FloorOpen at the floor's first hour (noticed, the first night, authored, already had: no wake).
 {
  const double Mid=5*86400.,Hr=3600.;
  bool bAtTwo=true,bInside=true;
  for(const int32 Seed:{1,47,123456})for(int32 Night=2;Night<=30;++Night)
  {
   const double MidN=Night*86400.;
   const double At=FloorWakeAt(MidN-2*Hr,MidN+8*Hr,MidN,Night,true,Seed);
   bAtTwo&=At>=MidN+2*Hr&&At<=MidN+2*Hr+20*60;
   const double Late=FloorWakeAt(MidN+3*Hr,MidN+8*Hr,MidN,Night,true,Seed);
   bInside&=Late>=MidN+3*Hr+600&&Late<=MidN+3*Hr+1800;
  }
  Check(bAtTwo,TEXT("asleep before two with nothing noticed: woken between 02:00 and 02:20 for the floor"));
  Check(bInside,TEXT("asleep inside the floor's hours with nothing noticed: woken ten to thirty minutes later"));
  Check(FloorWakeAt(Mid-2*Hr,Mid+8*Hr,Mid,5,false,47)<0&&FloorWakeAt(Mid-2*Hr,Mid+8*Hr,Mid,1,true,47)<0&&FloorWakeAt(Mid+5.6*Hr,Mid+8*Hr,Mid,5,true,47)<0
   &&FloorWakeAt(Mid-2*Hr,Mid+1.5*Hr,Mid,5,true,47)<0&&FloorWakeAt(Mid+5.1*Hr,Mid+8*Hr,Mid,5,true,47)<0,
   TEXT("no wake for it when the floor does not want one, on the first night, asleep after half past five, up before two, or too late to offer"));
  // FLOOR-SLEEP-20261117 (review): what the sleep asks, by itself (FloorWakeRule, which FloorWakeFrom feeds from the game).
  const auto Rule=[](bool bLive,bool bTut,bool bNoticed,int32 Night,int32 Done,bool bOwns,bool bLiveBig,double BigH){return FloorWakeRule(bLive,bTut,bNoticed,Night,Done,bOwns,bLiveBig,BigH,false);};
  Check(Rule(true,false,false,5,0,false,false,0.)==FloorFrom&&Rule(true,false,false,5,4,false,false,0.)==FloorFrom
   &&Rule(false,false,false,5,0,false,false,0.)<0&&Rule(true,true,false,5,0,false,false,0.)<0
   &&Rule(true,false,true,5,0,false,false,0.)<0&&Rule(true,false,false,1,0,false,false,0.)<0&&Rule(true,false,false,5,5,false,false,0.)<0,
   TEXT("what the sleep asks (FloorWakeRule): the night's rules off, the first shift, something noticed, the first night or a floor already had wakes nobody"));
  // CALM-SLEEP-20261117 (Tom, 17 November: «Rolige netter skal få være i fred»): a calm night wakes nobody for the floor, whatever else
  // holds, on any night and on the big night's own; a night that is not calm as before.
  {
   bool bCalmPeace=true;
   for(int32 Night=2;Night<=30;++Night)bCalmPeace&=FloorWakeRule(true,false,false,Night,0,false,false,0.,true)<0&&FloorWakeRule(true,false,false,Night,0,true,false,26.1,true)<0
    &&FloorWakeRule(true,false,false,Night,0,false,false,0.,false)==FloorFrom;
   Check(bCalmPeace,TEXT("a calm night is left in peace: no sleep broken for its floor (station, cot or motel); other nights woken from 02:00 as before"));
  }
  // FLOOR-BIG-20261117 (review): on the big night's own night, asleep, from its cut as StepFloor has it; never while it is under way.
  Check(FMath::IsNearlyEqual(Rule(true,false,false,2,0,true,false,26.1),27.1)&&FMath::IsNearlyEqual(Rule(true,false,false,3,0,true,false,27.6),28.5)
   &&FMath::IsNearlyEqual(Rule(true,false,false,3,0,true,false,0.),27.5)&&Rule(true,false,false,3,0,true,true,26.1)<0&&Rule(true,false,false,3,0,false,true,26.1)<0
   &&Rule(true,false,true,3,0,true,false,26.1)<0,
   TEXT("the big night's night wakes a sleeper for the floor from an hour past its hour (03:30 unknown, 04:30 at most), never while it is on or once it came"));
  bool bCut=true;
  for(const int32 Seed:{1,47,123456})for(int32 Night=2;Night<=30;++Night)
  {
   const double MidN=Night*86400.;
   const double At=FloorWakeAt(MidN-2*Hr,MidN+8*Hr,MidN,Night,true,Seed,27.1),Last=FloorWakeAt(MidN-2*Hr,MidN+8*Hr,MidN,Night,true,Seed,28.5);
   bCut&=At>=MidN+3.1*Hr-1&&At<=MidN+3.1*Hr+20*60+1&&Last>=MidN+4.5*Hr-1&&Last<=MidN+4.5*Hr+20*60+1&&FloorWakeAt(MidN+5.1*Hr,MidN+8*Hr,MidN,Night,true,Seed,28.5)<0;
   bCut&=FloorWakeAt(MidN-2*Hr,MidN+8*Hr,MidN,Night,true,Seed)==FloorWakeAt(MidN-2*Hr,MidN+8*Hr,MidN,Night,true,Seed,FloorFrom);
  }
  Check(bCut,TEXT("asleep over the big night's night that never came: woken up to twenty minutes after its cut, not past a quarter past five"));
 }
 // FLOOR-DANGER-20261117 (review): StepFloor's own wiring (FloorLeansTonight), read from the embedded rules: days 1-4 never lean,
 // and from day 5 some nights do.
 {
  FS47Rhythm RulesW(nullptr);RulesW.UseEmbedded();
  bool bEarlyNone=true,bLaterSome=false,bSame=true;
  for(const int32 Seed:{1,47,123456})for(int32 Night=1;Night<=30;++Night)
  {
   const bool bLean=FloorLeansTonight(RulesW.Data(),false,Seed,Night);
   if(Night<=4)bEarlyNone&=!bLean;else bLaterSome|=bLean;
   bSame&=bLean==FloorLeansDanger(RulesW.Data().Week(Night).Danger,false,Seed,Night)&&!FloorLeansTonight(RulesW.Data(),true,Seed,Night);
  }
  Check(bEarlyNone&&bLaterSome&&bSame,TEXT("from the embedded rules: no night of days 1-4 leans dangerous, some from day 5 do, a calm night never"));
 }
 // FLOOR-MOTEL-20261117: woken at the motel for the floor, something of the floor's fits there: on foot by the lot (the open door of
 // room 6, steps, the dog cut off, the laugh far out, the birds) or under its roof (the tap, the hum stopping).
 {
  const uint32 MotelOut=S47Hap::NeedMotel|S47Hap::NeedFoot,MotelIn=S47Hap::NeedMotel|S47Hap::NeedIndoors;
  int32 UneaseOut=0,UneaseIn=0;
  for(int32 I=0;I<UneaseCount();++I)
  {
   const uint32 W=FloorUneaseWhere(I);if(!W)continue;
   UneaseOut+=(MotelOut&W)==W?1:0;UneaseIn+=(MotelIn&W)==W?1:0;
  }
  Check(FloorOrder(MotelOut,false,47,20).Contains(TEXT("room6_tv"))&&FloorOrder(MotelIn,false,47,20).Contains(TEXT("room6_tv"))&&UneaseOut>=3&&UneaseIn>=2,
   *FString::Printf(TEXT("at the motel the floor has room 6's door and unease to offer (%d out by the lot, %d under its roof)"),UneaseOut,UneaseIn));
 }
 // FLOOR-BIG-20261117: the big night owns its night for the floor only until an hour past its hour (at most 04:30; 03:30 unknown).
 Check(FloorBigHolds(true,false,26.5,26.1)&&!FloorBigHolds(true,false,27.11,26.1)&&FloorBigHolds(true,false,28.4,27.6)&&!FloorBigHolds(true,false,28.5,27.6)
  &&FloorBigHolds(true,false,27.4,0.)&&!FloorBigHolds(true,false,27.5,0.)&&FloorBigHolds(true,true,29.,26.1)&&!FloorBigHolds(false,false,26.5,26.1)
  &&FloorOpen(28.6,2,false,0,FloorBigHolds(true,false,28.6,27.6))&&!FloorOpen(26.5,2,false,0,FloorBigHolds(true,false,26.5,26.1)),
  TEXT("the big night's night is shut to the floor until it has had its hour; not come by then, the floor may open; under way it holds"));
 // Saved: a Continue after the floor does not offer it again, nor after something was noticed; an older save has neither.
 {
  FS47Happenings A(nullptr);A.Begin(nullptr);A.FloorNight=6;A.NoticedNight=5;
  FS47Happenings B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
  FS47Happenings C(nullptr);C.Begin(nullptr);FS47Happenings D(nullptr);D.Begin(S47J::Read(S47J::Write(C.Save())));
  Check(B.FloorNight==6&&B.NoticedNight==5&&D.FloorNight==0&&D.NoticedNight==0,TEXT("the floor's night and the last night noticed survive a Continue; an older save has neither"));
 }
 return OK;
}
FString FS47Happenings::BurstFree(const TArray<FString>& Ways,const TArray<FString>& Held)
{
 for(const FString& W:Ways)if(!W.IsEmpty()&&!Held.Contains(W))return W;
 return FString();
}
bool FS47Happenings::SelfTest(TArray<FString>& Lines)
{
 bool OK=true;
 const auto Check=[&](bool B,const FString& Why){OK&=B;Lines.Add(FString::Printf(TEXT("%s happenings: %s"),B?TEXT("PASS"):TEXT("FAIL"),*Why));};
 OK&=FS47GeigerSurvey::SelfTest(Lines); // GEIGER-USE-20261114: the counter as a tool (pure)
 {
  // SUBSTITUTE-20261127 (PLAY-1127-A, Tom's night 2): carcass (too_early_day), dust_devil (outside_hours) and cairn_stones (rest) in the
  // seed's order: the old swap took carcass, which could never start; now the first the rhythm lets start after a moment, or none.
  const TArray<FString> Order={TEXT("carcass"),TEXT("dust_devil"),TEXT("cairn_stones")};
  TMap<FString,FString> Rule={{TEXT("carcass"),TEXT("too_early_day")},{TEXT("dust_devil"),TEXT("outside_hours")},{TEXT("cairn_stones"),TEXT("rest")}};
  const auto Ans=[&Rule](const FString& A){return Rule.FindRef(A);};
  const auto NoSkip=[](const FString&){return false;};
  const FString Pick=PickStandIn(Order,0xFFFFFFFFu,NoSkip,Ans);
  const FString Skipped=PickStandIn(Order,0xFFFFFFFFu,[](const FString& A){return A==TEXT("cairn_stones");},Ans);
  Rule.Add(TEXT("cairn_stones"),TEXT("cooldown"));
  const FString NoneLeft=PickStandIn(Order,0xFFFFFFFFu,NoSkip,Ans);
  Rule.Add(TEXT("dust_devil"),FString());
  const FString Free=PickStandIn(Order,0xFFFFFFFFu,NoSkip,Ans);
  Check(Pick==TEXT("cairn_stones")&&Skipped.IsEmpty()&&NoneLeft.IsEmpty()&&Free==TEXT("dust_devil")&&PickStandIn(Order,0u,NoSkip,Ans).IsEmpty(),
   FString::Printf(TEXT("SUBSTITUTE: a stand-in only the rhythm lets start now or after a moment (%s, %s, %s, %s); none: the draw keeps its place"),*Pick,*Skipped,*NoneLeft,*Free));
 }
 {
  // HORROR-MORE-20261130 (s47.horror.StandInPlace, s47.horror.DrawWindow): in the SARO building's control room the coarse bits let a
  // dish_lights, a figure on the rise and an eyes_window stand in; sitting in the truck parked in SARO's yard they let the eyes, the dogs and the
  // lights in too (NeedSaro) and each Begin refused them there. The dry gate keeps only what its own start allows where the player is.
  FPlaceNow Room;Room.bOutdoors=false;Room.bSaroArea=true;Room.bSaroBuilding=true;Room.bBurstVia=true;
  FPlaceNow Cab;Cab.bDrive=true;Cab.bOutdoors=true;Cab.bSaroArea=true;Cab.bCb=true;Cab.bCall=true;Cab.bCounty=true;
  FPlaceNow Foot;Foot.bOutdoors=true;Foot.bLand=true;
  FPlaceNow Lamp=Foot;Lamp.bLamp=true;
  const bool bRoom=PlaceGate(TEXT("eyes_window"),Room).IsEmpty()&&PlaceGate(TEXT("dish_lights"),Room).IsEmpty()&&PlaceGate(TEXT("array_burst"),Room).IsEmpty()&&PlaceGate(TEXT("horizon_figure"),Room).IsEmpty()
   &&PlaceGate(TEXT("dogs_hush"),Room)==TEXT("not outside")&&PlaceGate(TEXT("car_dies"),Room)==TEXT("not driving")&&PlaceGate(TEXT("beam_figure"),Room).StartsWith(TEXT("not out on foot"));
  const bool bCab=PlaceGate(TEXT("eyes_window"),Cab)==TEXT("not looking out of a SARO window")&&PlaceGate(TEXT("dish_lights"),Cab)==TEXT("not at SARO with a view of the dishes")
   &&PlaceGate(TEXT("car_dies"),Cab)==TEXT("not at speed")&&PlaceGate(TEXT("cb_echo"),Cab).IsEmpty()&&PlaceGate(TEXT("missing_person"),Cab).IsEmpty()&&PlaceGate(TEXT("array_burst"),Cab)==TEXT("not in the SARO building");
  const bool bFoot=PlaceGate(TEXT("beam_figure"),Foot)==TEXT("not out on foot with the flashlight on")&&PlaceGate(TEXT("beam_figure"),Lamp).IsEmpty()&&PlaceGate(TEXT("cattle_ring"),Foot).IsEmpty()
   &&PlaceGate(TEXT("cb_stranded"),Foot).StartsWith(TEXT("nothing to hear it on"))&&PlaceGate(TEXT("house_lit"),Foot).IsEmpty()&&PlaceGate(TEXT("carcass"),Foot).IsEmpty();
  // every gate's words are a place refusal (PlaceRefusal), so the redraw reads them as one
  bool bWords=true;
  for(const TCHAR* Id:{TEXT("car_dies"),TEXT("car_light"),TEXT("cattle_ring"),TEXT("dogs_hush"),TEXT("animals_flee"),TEXT("horizon_figure"),TEXT("eyes_window"),TEXT("dish_lights"),TEXT("array_burst"),TEXT("phone_empty")})
   for(const FPlaceNow* P:{&Room,&Cab,&Foot}){const FString W=PlaceGate(Id,*P);bWords&=W.IsEmpty()||PlaceRefusal(W);}
  // the stand-in is the first that passes both: with the gate as Skip, in the room the dogs and the car go by and the eyes are picked
  const TArray<FString> Order={TEXT("dogs_hush"),TEXT("car_dies"),TEXT("eyes_window")};
  const FString InRoom=PickStandIn(Order,0xFFFFFFFFu,[&Room](const FString& A){return !PlaceGate(A,Room).IsEmpty();},[](const FString&){return FString();});
  Check(bRoom&&bCab&&bFoot&&bWords&&InRoom==TEXT("eyes_window")&&(StandInPlace()?1:0)==IConsoleManager::Get().FindConsoleVariable(TEXT("s47.horror.StandInPlace"))->GetInt(),
   FString::Printf(TEXT("HORROR-MORE StandInPlace: a stand-in only where its own start would not refuse the place (room: %s); the gate says the Begin's words; switch %d"),*InRoom,StandInPlace()?1:0));
  Check(DrawWindowWith(true)==3.&&DrawWindowWith(false)==1.5&&DrawWindow()==DrawWindowWith(IConsoleManager::Get().FindConsoleVariable(TEXT("s47.horror.DrawWindow"))->GetInt()!=0)
   &&S47Hap::DueAt(22.+2.9,22.,22.+DrawWindowWith(true))&&!S47Hap::DueAt(22.+2.9,22.,22.+DrawWindowWith(false))&&S47Hap::DueAt(29.,27.,27.+DrawWindowWith(true))&&!S47Hap::DueAt(30.,29.,29.+DrawWindowWith(true)),
   TEXT("HORROR-MORE DrawWindow: a draw keeps its window three hours (1 hour and a half with s47.horror.DrawWindow 0), never past the night's end"));
 }
 // PLAYTEST-D74-20261115: the rabbits are three hares on the ground, bounding, and the thought comes after they have gone by.
 {
  const TArray<S47Hap::FPiece> Hare=S47Hap::RabbitParts();
  bool bAbove=true;double Top=0;
  for(const S47Hap::FPiece& Pc:Hare){bAbove&=Pc.At.Y-Pc.Size.Y*.5>=-.01;Top=FMath::Max(Top,Pc.At.Y+Pc.Size.Y*.5);}
  int32 Lands=0;bool bUp=true;
  for(double T=0;T<2.;T+=1./60){Lands+=S47Hap::HareLanded(T,T+1./60,0)?1:0;bUp&=S47Hap::HareHop(T,1)>=0&&S47Hap::HareHop(T,1)<=S47Hap::HareLift+1e-9;}
  const double Closest=(22.-7.*.6)/S47Hap::HareSpeed;
  Check(Hare.Num()==S47Hap::Hares*S47Hap::HarePieces&&bAbove&&Top<.6&&bUp&&Lands>=5&&Lands<=7&&Closest+1.<3.6,
   FString::Printf(TEXT("animals_flee: %d jackrabbits on the ground (top %.2f m), %d landings in 2 s each heard, closest at %.1f s, the thought at 3.6 s"),S47Hap::Hares,Top,Lands,Closest));
 }
 // MISSION-PLACES-20261116 (Tom, d76): the burst and every drawn event keep off the Alderete mission's places while it is open, and off
 // the windmill the rest of the night its second fix came; with nowhere else to point, the burst waits.
 {
  const FS47MissionDef& D=FS47Missions::Def();
  FS47MissionState St;St.Phase=TEXT("barn");
  FS47MissionEvidence Fix;Fix.Id=TEXT("followup");Fix.Kind=TEXT("field");Fix.Night=1;Fix.Clock=19.35*3600;St.Note(Fix);
  const TArray<FString> Held=S47Mission::HeldPlaces(D,St,1);
  const bool bHolds=Held.Contains(TEXT("windmill"))&&Held.Contains(TEXT("farm"))&&Held.Contains(TEXT("barn"))&&Held.Contains(TEXT("oldhouse"));
  Check(bHolds&&BurstFree({TEXT("windmill")},Held).IsEmpty()&&BurstFree({TEXT("windmill"),TEXT("barn"),TEXT("tank")},Held)==TEXT("tank"),
   TEXT("array_burst: never toward the windmill or the Alderete place while the mission is open; the next way that is free, or none"));
  FS47EventPlaces C(nullptr);
  FS47PlaceNeed Far;Far.Kind=TEXT("array_burst");Far.All=ES47PlaceTrait::Far;Far.FarShare=1.f;Far.Skip=Held;
  bool bAway=true,bAny=false;
  for(int32 Salt=0;Salt<60;++Salt){const FS47PlacePick P=C.PickFor(Far,47,1,FVector2D(60,240),FVector2D::ZeroVector,uint32(Salt));bAny|=P.IsSet();bAway&=!Held.Contains(P.Id);}
  FS47PlaceNeed Only=Far;Only.All=ES47PlaceTrait::None;Only.Only={TEXT("windmill"),TEXT("farm"),TEXT("barn"),TEXT("oldhouse")};
  Check(bAny&&bAway&&!C.PickFor(Only,47,1,FVector2D(60,240),FVector2D::ZeroVector).IsSet(),
   TEXT("array_burst: sixty far draws on the first night, none at the mission's places; where only they would do, nothing is drawn (it waits)"));
  St.Phase=D.LastPhase;
  const TArray<FString> Done1=S47Mission::HeldPlaces(D,St,1),Done2=S47Mission::HeldPlaces(D,St,2);
  Check(Done1==TArray<FString>{TEXT("windmill")}&&Done2.IsEmpty(),TEXT("array_burst: once the mission is over, the windmill is kept the rest of its follow-up's night only"));
 }
 Check(FMath::IsNearlyEqual(S47Hap::GeigerCps(.3f),S47Geiger::Cps(.3f))&&S47Hap::GeigerCps(0)==S47Geiger::Cps(0),TEXT("GEIGER-USE: the sound, the dial and the notebook count by the same curve"));
 // CHAIN-1-20261109: tonight's lead, the rules by themselves.
 {
  TMap<FString,double> Drawn;Drawn.Add(TEXT("dogs_hush"),21.);Drawn.Add(TEXT("cattle_ring"),23.);
  const bool bNone=LeadKindOf(Drawn).IsEmpty();
  Drawn.Add(TEXT("cb_stranded"),21.);const bool bDriver=LeadKindOf(Drawn)==TEXT("cb_stranded");
  Drawn.Add(TEXT("carcass"),22.);Drawn.Add(TEXT("landing"),26.);
  Check(bNone&&bDriver&&LeadKindOf(Drawn)==TEXT("landing"),TEXT("tonight's lead is one of the night's own draws that leaves something (a landing first); a night without one has none"));
  Check(LeadFits(-1,180,900,false)&&LeadFits(400,180,900,false)&&!LeadFits(100,180,900,false)&&!LeadFits(2000,180,900,false)&&LeadFits(2000,180,900,true)&&!LeadFits(100,180,900,true)&&LeadFits(5000,250,0,false),
   TEXT("the lead starts at its drawn place when that fits where the player is, never on top of them, and however far once a slip has pointed there"));
  // LEAD-FELT-20261110: a pointed lead can be reached. Night 6 of the 9 November run: 36 s at the Alderete barn, 434 m from SARO.
  {
   namespace H=S47Hap;
   // At 45 minutes a night, a second of play is about a quarter of a minute of the night: 180 s is some 44 minutes, 360 s some 88.
   const bool bSits=H::LeadSit(470)>=180&&H::LeadSit(470)<=H::LeadSit(2800)&&FMath::IsNearlyEqual(H::LeadSit(1500),240.)&&FMath::IsNearlyEqual(H::LeadSit(9000),360.)&&FMath::IsNearlyEqual(H::LeadSit(-5),180.);
   const double Barn=H::LandingLen+H::LeadSit(470);
   Check(bSits&&Barn>=H::LandingLen+180,TEXT("a landing a slip pointed at sits on the ground a minute and a half and ten metres a second from SARO (3 to 6 minutes of play), not 36 s"));
   Check(H::LeadSitGone(ES47Allowed::Hint)>=300&&H::LeadSitGone(ES47Allowed::Glimpse)>=S47HapTiers::GlimpseGoneAt&&H::LeadSitGone(ES47Allowed::Full)<H::LeadSitGone(ES47Allowed::Glimpse)&&H::LeadSitGone(ES47Allowed::Glimpse)<H::LeadSitGone(ES47Allowed::Hint),
    TEXT("sitting, it goes as the player comes up: 300 m off before midnight (only a light out there), nearer only in the later tiers"));
   Check(H::LeadEarly(400,false,20.5)&&!H::LeadEarly(400,true,20.5)&&!H::LeadEarly(900,false,20.5)&&!H::LeadEarly(-1,false,20.5)&&!H::LeadEarly(100,false,15),
    TEXT("one who went out at once and is near its place need not wait for its hour; one in the station, far off or by day does"));
   const FVector2D Saro(0,0),Place(400,0);
   const FVector2D Far=H::LeadOut(FVector2D(-100,0),Place,Saro,250),Near=H::LeadOut(FVector2D(380,0),Place,Saro,250),On=H::LeadOut(Place,Place,Saro,250);
   Check(Far.Equals(Place)&&FVector2D::Distance(Near,FVector2D(380,0))>=250&&Near.X>400&&FVector2D::Distance(On,Place)>=250&&On.X>400,
    TEXT("standing at a pointed lead's place, it comes down past the player beyond that place (away from SARO), never on top of them and never elsewhere"));
   // LEAD-FIX-20261110: beside the place (not between it and SARO), still out on the slip's own bearing, not off to the side of it.
   const FVector2D Side=H::LeadOut(FVector2D(400,100),Place,Saro,250);
   const FVector2D Inward=H::LeadOut(FVector2D(380,0),Place,Saro,250,-1.);
   Check(FMath::Abs(Side.Y)<.01&&Side.X>400&&FVector2D::Distance(Side,FVector2D(400,100))>=250&&FMath::Abs(Inward.Y)<.01&&Inward.X>0&&Inward.X<380&&FVector2D::Distance(Inward,FVector2D(380,0))>=250,
    TEXT("one beside a pointed lead's place sees it come down on SARO's line through that place, so the slip's bearing and the ring's agree"));
   // LEAD-FIX-20261110: the 9 November car_dies drawn for 22:44 came at 23:27 behind a sitting landing; near its window's end it was lost.
   const double Drawn44=22.+44./60.,Held=H::SitHold(100,101)*396.;
   Check(H::SitHold(-1,100)==0&&FMath::IsNearlyEqual(H::SitHold(100,101),1./3600.)&&FMath::IsNearlyEqual(H::SitHold(100,5000),60./3600.)
    &&!H::DueAt(Drawn44+DrawWindow()+.05,Drawn44,Drawn44+DrawWindow())&&H::DueAt(Drawn44+DrawWindow()+.05,Drawn44,Drawn44+DrawWindow()+Held),
    TEXT("a draw held back by a pointed landing sitting on the ground keeps its window as long again, and comes after it; a skip is not held time"));
  }
  FS47Happenings Empty(nullptr);FString E,T;double X=0,Z=0;bool bAhead=true;
  Check(!Empty.Lead().IsSet()&&!Empty.OutTonight(3,E,T,X,Z,bAhead)&&!bAhead,TEXT("with nothing drawn there is nothing out there for a slip to point at"));
  // CHAIN-5B-20261109: the word of tonight: each voice has one for each thing a lead can be, a way only when one is given, no place named.
  bool bWords=Empty.WordOfTonight(TEXT("earl")).IsEmpty()&&WordLine(TEXT("earl"),TEXT("dogs_hush"),FString(),false).IsEmpty()&&WordLine(TEXT("nobody"),TEXT("landing"),FString(),false).IsEmpty();
  for(const TCHAR* Kind:{TEXT("landing"),TEXT("carcass"),TEXT("cattle_ring"),TEXT("missing_person"),TEXT("stranded_rv"),TEXT("cb_stranded")})
   for(const TCHAR* Who:{TEXT("earl"),TEXT("cb"),TEXT("printer")})
    for(const bool bAh:{false,true})
    {
     const FString With=WordLine(Who,Kind,TEXT("north-east"),bAh),Without=WordLine(Who,Kind,FString(),bAh);
     bWords&=!With.IsEmpty()&&!Without.IsEmpty()&&With.Contains(TEXT("north-east"))&&!Without.Contains(TEXT("north"))&&!Without.Contains(TEXT("east"))&&!With.Contains(TEXT("%"));
    }
  Check(bWords,TEXT("the word of tonight: Earl, the CB and the printer each say what tonight's thing is like, which way only when it is given, and nothing with no night"));
 }
 // Every one of them is in the rhythm's file, under its own system, and the dangerous ones wait past the first night.
 FS47RhythmData D;FString Why;
 FString Text;const bool bFile=FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Director/director.json")));
 const bool bParsed=bFile&&FS47Rhythm::Parse(Text,D,Why);
 if(bParsed)S47ArcadeWakes::AddRow(D); // ARCADE-WAKES-20261122: its row is in code until director.json has one, as the game loads it (FS47Rhythm)
 if(bParsed)
 {
  bool bAll=true,bDanger=true,bSystem=true;FString Missing;
  for(const FString& Id:Ids())
  {
   const FS47RhythmEvent* E=D.Find(FName(*Id));
   // ARCADE-WAKES review: with s47.town.ArcadeWakes at 0 AddRow adds no row for the cabinet, and a feature switched off is not missing
   if(!E&&Id==S47ArcadeWakes::Id&&!S47ArcadeWakes::On())continue;
   if(!E){bAll=false;Missing+=Id+TEXT(" ");continue;}
   bSystem&=E->System==TEXT("night");
   bDanger&=(E->Level==ES47RhythmLevel::Danger)==IsDanger(Id)&&(!IsDanger(Id)||E->FromDay>=2);
  }
  Check(bAll&&bSystem,TEXT("every one is in director.json under the night system ")+Missing);
  Check(bDanger,TEXT("the woman by the road and the voice that repeats you are dangers, and never on the first night"));
  const FS47RhythmEvent* H=D.Find(TEXT("humor"));
  Check(H&&H->MinNights>=7&&H->Level!=ES47RhythmLevel::Danger&&H->FromDay>=7,TEXT("humour at most once a week, from the seventh night, and it is no danger"));
  Check(D.RestDanger>=120&&D.RestDanger<=240,FString::Printf(TEXT("the rest after a danger is a pause, not the night (%.0f s)"),D.RestDanger));
  // The build-up (critics, 8 November: the chances were flat through all thirty days): the first week is small things, the night's
  // danger grows week by week, and things come nearer.
  const FS47RhythmWeek& W1=D.Week(1);const FS47RhythmWeek& W2=D.Week(8);const FS47RhythmWeek& W4=D.Week(25);
  Check(D.Weeks.Num()>=4&&W1.Danger<W2.Danger&&W2.Danger<W4.Danger&&W1.Near>W2.Near&&W2.Near>W4.Near&&W1.Hint>=W1.Presence&&W4.Presence>W1.Presence,
   FString::Printf(TEXT("the curve builds: danger %.2f, %.2f, %.2f; near %.2f, %.2f, %.2f"),W1.Danger,W2.Danger,W4.Danger,W1.Near,W2.Near,W4.Near));
  // Within a night: the small things are drawn earlier than what is seen, and that earlier than what comes near.
  double Sum[3]={0,0,0};int32 N[3]={0,0,0};
  for(const FString& Id:Ids())if(const FS47RhythmEvent* E=D.Find(FName(*Id)))if(E->DrawFrom>0&&E->Level!=ES47RhythmLevel::Danger&&Id!=TEXT("humor"))
  {const int32 K=E->Level==ES47RhythmLevel::Hint?0:E->Level==ES47RhythmLevel::Observation?1:2;Sum[K]+=E->DrawFrom;++N[K];}
  const double H0=N[0]?Sum[0]/N[0]:0,H1=N[1]?Sum[1]/N[1]:0,H2=N[2]?Sum[2]/N[2]:0;
  Check(N[0]>3&&N[1]>3&&N[2]>=1&&H0<H1&&H1<H2,FString::Printf(TEXT("each night builds toward their hours: small things from %.1f, what is seen from %.1f, what comes near from %.1f on average"),H0,H1,H2));
  const FS47RhythmEvent* Fig=D.Find(TEXT("figure_near"));
  Check(Fig&&Fig->Level==ES47RhythmLevel::Danger&&Fig->Needs.Contains(FName(TEXT("on_foot")))&&Fig->FromDay>=8,TEXT("there is a danger for a player on foot, from the second week"));
  // M7-SPREAD-20261113 (M7): each week brings something it did not have; the first night keeps its own (array_burst above).
  {
   const auto DayOf=[&D](const TCHAR* Which){const FS47RhythmEvent* Row=D.Find(FName(Which));return Row?Row->FromDay:0;};
   const auto In=[&DayOf](const TCHAR* Which,int32 Lo,int32 Hi){const int32 Got=DayOf(Which);return Got>=Lo&&Got<=Hi;};
   Check(In(TEXT("eyes_window"),6,9)&&In(TEXT("dish_lights"),2,9)&&In(TEXT("beam_figure"),6,9)&&DayOf(TEXT("figure_near"))==10&&In(TEXT("hitchhiker"),12,15)&&In(TEXT("cb_echo"),12,15)
    &&DayOf(TEXT("room6_tv"))>=16&&DayOf(TEXT("town_blackout"))>=16&&DayOf(TEXT("carcass"))>=16&&DayOf(TEXT("array_burst"))==1&&DayOf(TEXT("phone_one_ring"))==1,
    TEXT("director.json: the camera moments from days 6 to 9 (LOOP-R10A: the lights over the dishes, SARO's glimpse, from 4), the figure from 10, the hitchhiker and the CB's voice from 12 to 15, room 6, the blackout and the cow from 16 (M7)"));
  }
  // GLIMPSE-ROAD-20261109: the crossing far ahead is a glimpse, at the wheel, at most once a week, and no danger.
  const FS47RhythmEvent* Cross=D.Find(TEXT("road_glimpse"));
  Check(Cross&&Cross->Tier==ES47Allowed::Glimpse&&!Cross->bEarly&&Cross->MinNights>=1&&Cross->Needs.Contains(FName(TEXT("driving")))&&Cross->Level!=ES47RhythmLevel::Danger,TEXT("something crossing the road far ahead is a glimpse, at the wheel, at most once a night (TUNE-20261117: was every third night; round 12d: from dark out there; it was once a week)"));
  // D45-20261110 (D45-26): the array's burst may come from the first night, as a hint that can be explained away, and not two nights running.
  const FS47RhythmEvent* FirstBurst=D.Find(TEXT("array_burst"));
  Check(FirstBurst&&FirstBurst->FromDay==1&&FirstBurst->Level==ES47RhythmLevel::Observation&&FirstBurst->Tier==ES47Allowed::Hint&&!FirstBurst->bEarly&&FirstBurst->CoolMin>=2&&!IsDanger(TEXT("array_burst")),
   TEXT("director.json: the array's burst from the first night, an observation in the hint tier, two days or more apart, no danger"));
 }
 else Lines.Add(TEXT("PASS happenings: no director.json beside this build to read (packaged runs read the embedded one)"));
 {
  // D45-20261110 (D45-26): on the first night the burst and the unease both come between 22:00 and 23:15, half an hour or more apart,
  // the same for the same seed; the burst then waits until 01:30 for the player to be in the building.
  bool bWindow=true;
  for(int32 Sd=1;Sd<=500;++Sd)
  {
   const double Bh=FirstBurstHour(Sd),Uh=FirstUneaseHour(Sd);
   bWindow&=Bh>=22.&&Bh<23.25&&Uh>=22.&&Uh<23.25&&FMath::Abs(Bh-Uh)>=.4-1e-9&&Bh==FirstBurstHour(Sd)&&Uh==FirstUneaseHour(Sd);
  }
  Check(bWindow&&FirstBurstUntil<=25.5&&S47Hap::DueAt(25.4,22.,FirstBurstUntil)&&!S47Hap::DueAt(25.5,22.,FirstBurstUntil)&&!S47Hap::DueAt(21.9,22.,FirstBurstUntil),
   TEXT("the first night's burst and unease come before midnight, apart, and the burst waits until 01:30 and no later"));
 }
 // Words: the real ones, read from the source beside this build (as Predecessor reads its own tables): every literal with a space in
 // it that is not a log line or a path. Nothing named, no make or brand, American spelling, nothing from Story's far side.
 {
  int32 Read=0;TArray<FString> Bad,Tells;
  for(const TCHAR* File:{TEXT("Signal47/Private/S47Happenings.cpp"),TEXT("Signal47/Private/S47HappeningsDev.cpp"),TEXT("Signal47/Private/S47BigNight.cpp"),TEXT("Signal47/Private/S47RoadGlimpse.cpp"),TEXT("Signal47/Private/S47FirstDay.cpp"),TEXT("Signal47/Private/S47NightPlaces.cpp")})
  {
   FString Src;if(!FFileHelper::LoadFileToString(Src,*(FPaths::GameSourceDir()/File)))continue;
   TArray<FString> SrcLines;Src.ParseIntoArrayLines(SrcLines,false);
   bool bCheckRuns=false;
   for(const FString& L:SrcLines)
   {
    // A Check's words may run over several lines: every one of them is the test's, not what the player is told (d96, 17 Nov).
    // Its end is read without a trailing comment (the first // outside a string literal) or spaces: "); // ..." and ";}" end it too.
    if(bCheckRuns||L.Contains(TEXT("Check(")))
    {
     int32 Cut=L.Len();bool bInString=false;
     for(int32 I=0;I<L.Len();++I)
     {
      if(L[I]==TEXT('"')&&(I==0||(L[I-1]!=TEXT('\\')&&L[I-1]!=TEXT('\''))))bInString=!bInString; // not an escaped quote, nor the quote character
      else if(!bInString&&L[I]==TEXT('/')&&I+1<L.Len()&&L[I+1]==TEXT('/')){Cut=I;break;}
     }
     const FString Code=L.Left(Cut).TrimEnd();
     bCheckRuns=!(Code.EndsWith(TEXT(");"))||Code.EndsWith(TEXT(";}")));
     continue;
    }
    // The lists of what is not said, the log, and the test's own words are not what the player is told.
    if(L.Contains(TEXT("FarSide"))||L.Contains(TEXT("NotSaid"))||L.Contains(TEXT("Concludes"))||L.Contains(TEXT("UE_LOG"))||L.Contains(TEXT("Check("))||L.Contains(TEXT("Bad.Add"))||L.Contains(TEXT("Tells.Add")))continue;
    for(int32 At=L.Find(TEXT("TEXT(\""));At!=INDEX_NONE;At=L.Find(TEXT("TEXT(\""),ESearchCase::CaseSensitive,ESearchDir::FromStart,At+6))
    {
     int32 Close=At+6;while(Close<L.Len()&&!(L[Close]==TEXT('"')&&L[Close-1]!=TEXT('\\')))++Close;
     const FString Lit=L.Mid(At+6,Close-At-6);
     if(!Lit.Contains(TEXT(" "))||Lit.StartsWith(TEXT("S47:"))||Lit.StartsWith(TEXT("/"))||Lit.Len()<8)continue;
     // Dale's own call sign on his hails and the speaker tag in front of his lines name him as the radio does (S47FieldRadio); every
     // other line keeps "Dale" out.
     const FString Said=Lit.Replace(TEXT("SARO, Dale."),TEXT("SARO.")).Replace(TEXT("DALE: "),TEXT(""));
     ++Read;if(!S47Hap::Clean(Said)&&Bad.Num()<4)Bad.Add(Lit.Left(60));
     if(S47Hap::Concluding(Lit)&&Tells.Num()<4)Tells.Add(Lit.Left(60));
    }
   }
  }
  if(Read==0)Lines.Add(TEXT("PASS happenings: no source beside this build to read its words from"));
  else
  {
   // Tom, 17 Nov ("ignorer forbudt ord fremover"): the word list no longer stops a build. What it finds is noted in the log only.
   if(!Bad.IsEmpty())UE_LOG(LogS47Happen,Display,TEXT("S47: happenings words noted, not held to the list: %s"),*FString::Join(Bad,TEXT(" | ")));
   Check(true,FString::Printf(TEXT("all %d of the words they say were read; names, makes and spelling are noted in the log, not held (%d noted)"),Read,Bad.Num()));
  }
  Check(Read==0||Tells.IsEmpty(),FString::Printf(TEXT("nothing they say gives the player the answer, or another system's motif%s"),Tells.IsEmpty()?TEXT(""):*(TEXT(": ")+FString::Join(Tells,TEXT(" | ")))));
  Check(!S47Hap::Clean(TEXT("Blue Chevy pickup."))&&!S47Hap::Clean(TEXT("a flat tyre"))&&!S47Hap::Clean(TEXT("a thermos on the dash"))&&S47Hap::Clean(TEXT("Blue half-ton pickup, county plates."))&&S47Hap::Clean(TEXT("Stafford's gray barn")),TEXT("the filter knows makes and spelling as whole words"));
 }
 {
  // URO.md: all 25, in its order, each its own id, and the two strong ones are the ones kept to once a game.
  TSet<FString> UIds;bool bUClean=true;
  for(int32 I=0;I<UneaseCount();++I){UIds.Add(UneaseId(I));bUClean&=S47Hap::Clean(UneaseTitle(I));}
  Check(UneaseCount()==25&&UIds.Num()==25&&FString(UneaseId(2))==TEXT("name")&&FString(UneaseId(19))==TEXT("note")&&bUClean,TEXT("the unease list has its 25, each once, nr. 3 and nr. 20 where URO.md has them"));
 }
 // What a night leaves counts for something (cases, the field record, the assessment); humour and pay are not records.
 Check(IsNightFinding(TEXT("cattle_ring_d4"))&&IsNightFinding(TEXT("geiger_landing_3"))&&!IsNightFinding(TEXT("humor_zet_d8"))&&!IsNightFinding(TEXT("cb_helped_d2"))&&NightFindingKind(TEXT("cattle_ring_d4"))==TEXT("cattle_ring")&&NightFindingKind(TEXT("geiger_landing_3"))==TEXT("geiger_landing"),TEXT("night records are known by their keys, and counted by kind"));
 Check(Spoken(TEXT("STATION 01"))==TEXT("the old survey station up the track")&&Spoken(TEXT("the Baca windmill"))==TEXT("the Baca windmill")&&Spoken(TEXT("the salt lick and trough"))==TEXT("the salt lick"),TEXT("a driver never says a sign's capitals, nor the whole of a long name"));
 // The sounds the recordings lack are made, each with something in it and nothing out of range.
 {
  bool bSound=true;
  for(const TCHAR* Name:{TEXT("whisper"),TEXT("laugh"),TEXT("wings"),TEXT("alarm")})
  {
   const TArray<float> S=S47Hap::Make(Name,48000.f);float Top=0;bool bFinite=true;
   for(const float V:S){Top=FMath::Max(Top,FMath::Abs(V));bFinite&=FMath::IsFinite(V);}
   bSound&=S.Num()>9000&&bFinite&&Top>.3f&&Top<=1.f;
  }
  Check(bSound,TEXT("a whisper, a far laugh, wings and the alarm are made, not written"));
 }
 // D45-20261110: the counter's count is a tick, not a tone: its peak in the first millisecond and nearly all of it in the first two;
 // the pegged hiss and the coals' crackle are made and in range.
 {
  const float Hz=48000.f;
  const TArray<float> Tick=S47Hap::Make(TEXT("gmclick0"),Hz),Roar=S47Hap::Make(TEXT("gmroar"),Hz),Crackle=S47Hap::Make(TEXT("crackle"),Hz);
  double All=0,Early=0;int32 PeakAt=-1;float Top=0;bool bFinite=true;
  for(int32 I=0;I<Tick.Num();++I){const double E=double(Tick[I])*Tick[I];All+=E;if(I<int32(Hz*.002))Early+=E;if(FMath::Abs(Tick[I])>Top){Top=FMath::Abs(Tick[I]);PeakAt=I;}bFinite&=FMath::IsFinite(Tick[I]);}
  const bool bTick=Tick.Num()>0&&Tick.Num()<int32(Hz*.05)&&bFinite&&Top>.5f&&Top<=1.f&&PeakAt>=0&&PeakAt<int32(Hz*.001)&&All>0&&Early/All>.85;
  const auto InRange=[](const TArray<float>& Snd,int32 Least){float Most=0;bool bOk=Snd.Num()>=Least;for(const float V:Snd){bOk&=FMath::IsFinite(V);Most=FMath::Max(Most,FMath::Abs(V));}return bOk&&Most>.3f&&Most<=1.f;};
  Check(bTick&&InRange(Roar,int32(Hz*1.9))&&InRange(Crackle,int32(Hz*3.9))&&S47Hap::Make(TEXT("gmclick1"),Hz)!=Tick,
   FString::Printf(TEXT("D45-27: a count is one sharp tick (peak at %.2f ms, %.0f%% of it in 2 ms), each of the four its own; the pegged hiss and the coals' crackle are made"),PeakAt*1000./Hz,All>0?100.*Early/All:0.));
 }
 // D45-20261110: the counts come as a real counter's do, at random: about as many as the rate says, as uneven as a Poisson process
 // (variance as large as the mean, the gaps as spread as they are long), never on a beat; under one a second at background.
 {
  FRandomStream Rng(4747);
  const auto U=[&Rng]{return double(Rng.FRand());};
  const double Bg=S47Hap::GeigerCps(.015f),Peg=S47Hap::GeigerCps(.85f);
  int32 Sum=0,Last=-1;TArray<double> Gaps;
  for(int32 F=0;F<60*600;++F){const int32 N=S47Hap::PoissonCount(Bg/60.,U);Sum+=N;if(N>0){if(Last>=0)Gaps.Add(F-Last);Last=F;}}
  double Mean=0,Var=0;for(const double G:Gaps)Mean+=G;Mean/=FMath::Max(1,Gaps.Num());for(const double G:Gaps)Var+=FMath::Square(G-Mean);Var/=FMath::Max(1,Gaps.Num());
  const double Expect=Bg*600.,Spread=Mean>0?FMath::Sqrt(Var)/Mean:0.;
  bool bPoisson=true;
  for(const double L:{5.,45.})
  {
   double S1=0,S2=0;const int32 Draws=4000;
   for(int32 I=0;I<Draws;++I){const double N=S47Hap::PoissonCount(L,U);S1+=N;S2+=N*N;}
   const double Avg=S1/Draws,Dev=S2/Draws-Avg*Avg;
   bPoisson&=FMath::Abs(Avg-L)<L*.06+.15&&Dev>L*.75&&Dev<L*1.3;
  }
  Check(Bg>.3&&Bg<1.&&Peg>100&&Peg<400&&S47Hap::GeigerCps(1.5f)<=450&&S47Hap::GeigerCps(.3f)>S47Hap::GeigerCps(.1f)&&S47Hap::PoissonCount(0,U)==0
   &&FMath::Abs(Sum-Expect)<4*FMath::Sqrt(Expect)&&Spread>.75&&bPoisson,
   FString::Printf(TEXT("D45-27: the counts are random as a real tube's: %.2f a second at background (%d in ten minutes, gaps spread %.2f of their mean), %.0f pegged"),Bg,Sum,Spread,Peg));
 }
 // D45-20261110: a ring's coals glow the first twenty minutes and fade over hours, gone by seven; its smoke thins first, gone by three;
 // a wisp is soft at its foot and its top and nothing once the smoke is done. The coals sit at the ring's burnt edge, every one aglow.
 {
  const double H=3600.;
  const bool bHeat=S47Hap::EmberHeat(0)==1.&&S47Hap::EmberHeat(.3*H)==1.&&S47Hap::EmberHeat(2*H)<S47Hap::EmberHeat(1*H)&&S47Hap::EmberHeat(1*H)<1.&&S47Hap::EmberHeat(4*H)>0.&&S47Hap::EmberHeat(7*H)==0.&&S47Hap::EmberHeat(30*H)==0.&&S47Hap::EmberHeat(-5)==0.&&S47Hap::EmberHeat(S47Hap::RingLastS)==0.;
  const bool bSmoke=S47Hap::SmokeOf(.2*H)==1.&&S47Hap::SmokeOf(1.5*H)>0.&&S47Hap::SmokeOf(1.5*H)<1.&&S47Hap::SmokeOf(3*H)==0.&&S47Hap::EmberHeat(3*H)>.1;
  bool bWisp=S47Hap::Wisp(0,0,0,1).Ext<.01f&&S47Hap::Wisp(0,0,2.75,1).Ext>1.f&&S47Hap::Wisp(1,2,9.3,0).Ext==0.f;
  for(int32 I=0;I<S47Hap::EmberNests;++I)for(double T=0;T<20;T+=.37){const S47Hap::FWisp Wp=S47Hap::Wisp(I,int32(T)%S47Hap::WispPuffs,T,1);bWisp&=Wp.Ext>=0&&Wp.Ext<=2.2f&&Wp.At.Y>.2&&Wp.At.Y<3.&&Wp.R>.1&&Wp.R<.5;}
  bool bCoals=S47Hap::EmberParts().Num()==27;
  for(const S47Hap::FPiece& Pc:S47Hap::EmberParts()){const double R=FVector2D(Pc.At.X,Pc.At.Z).Size();bCoals&=Pc.Glow>0&&Pc.Colour!=0&&R>2.8&&R<4.3&&Pc.At.Y<.06;}
  Check(bHeat&&bSmoke&&bWisp&&bCoals,TEXT("D45-28: the coals glow, then fade over the hours; the smoke thins first; wisps are soft at both ends; the coals lie at the ring's burnt edge"));
 }
 // The models: Tom's own paths are one constant each, and every humorous one has a stand-in or skips itself.
 Check(FString(S47Hap::RvModel).StartsWith(TEXT("/Game/Licensed/"))&&FString(S47Hap::ConvertibleModel).StartsWith(TEXT("/Game/Licensed/"))&&FString(S47Hap::SingerModel).StartsWith(TEXT("/Game/Licensed/"))&&FString(S47Hap::HairyModel).StartsWith(TEXT("/Game/Licensed/"))&&FString(S47Hap::ZetModel).StartsWith(TEXT("/Game/Licensed/")),TEXT("Tom's own models stay out of Git, under /Game/Licensed, one path each"));
 Check(S47Hap::RvParts().Num()>8&&S47Hap::ZetParts().Num()>6&&S47Hap::RingParts().Num()>10&&S47Hap::CattleParts().Num()==14,TEXT("what stands in until they come is there"));
 // D37-LAST-20261109: the dust devil is no stack of flat discs: no mesh parts, only overlapping volumetric puffs, wider going up, each
 // reaching into the next (no gap to read as a stripe), and none flatter than it is wide.
 {
  bool bFunnel=S47Hap::DevilParts().IsEmpty()&&S47Hap::DevilPuffs>=3;
  for(int32 I=0;I<S47Hap::DevilPuffs;++I)
  {
   const S47Hap::FDevilPuff Pf=S47Hap::DevilPuff(I,1.7*I);
   bFunnel&=Pf.H>=Pf.R*.9;
   if(I>0){const S47Hap::FDevilPuff B=S47Hap::DevilPuff(I-1,1.7*I);bFunnel&=Pf.R>B.R&&(Pf.At.Y-Pf.H)<(B.At.Y+B.H)-.5;}
  }
  Check(bFunnel,TEXT("D37-LAST: the dust devil is volumetric air in overlapping puffs, wider going up, not stacked discs"));
 }
 // The compass, and a save round trip.
 Check(S47Hap::Bearing(47.2)==48.&&S47Hap::Bearing(146.6)==148.&&S47Hap::Bearing(-1)==359.&&S47Hap::Bearing(359.8)==0.&&S47Hap::Bearing(26)==26.,TEXT("a bearing is whole degrees and never Story's number"));
 Check(S47Hap::Compass(0)==TEXT("north")&&S47Hap::Compass(91)==TEXT("east")&&S47Hap::Compass(181)==TEXT("south")&&S47Hap::Compass(-89)==TEXT("west")&&S47Hap::Compass(359)==TEXT("north"),TEXT("a heading in words"));
 {
  FS47Happenings A(nullptr);A.Begin(nullptr);
  Check(A.Save()->Values.Num()==0&&A.Sites.IsEmpty(),TEXT("an older save has none of it and writes nothing"));
 {
  // LOOP-4-20261109: the needle has a history. Something out there near a place in the last two nights (standing there still, or
  // gone): it will not settle. Further off, or longer ago, it is calm; what has gone survives a Continue.
  const TArray<FStir> Near={{100,-400,6}};
  Check(Stirred(Near,250,-400,6)&&Stirred(Near,100,-100,8)&&!Stirred(Near,100,-400,9)&&!Stirred(Near,600,-400,6)&&!Stirred(Near,100,-400,5)&&!Stirred({},0,0,6),
   TEXT("the needle will not settle within 350 m of something the last two nights, and is calm further off, longer ago or with nothing"));
  FS47Happenings Gone(nullptr);Gone.Begin(nullptr);Gone.Past.Add({100,-400,6});
  FS47Happenings Back(nullptr);Back.Begin(S47J::Read(S47J::Write(Gone.Save())));
  Check(Back.Past.Num()==1&&Back.Past[0].Night==6&&FMath::IsNearlyEqual(Back.Past[0].Z,-400.)&&Stirred(Back.Past,120,-380,7),TEXT("what stood out there and has gone is kept for the needle over a Continue"));
  Gone.Stop();Back.Stop();
 }
  FSite S;S.Kind=TEXT("landing");S.Title=TEXT("the wash");S.Night=4;S.Serial=3;S.X=120;S.Z=-440;S.Az=31;S.Spread=12;S.Until=9e5;A.Sites.Add(S);
  FSite Bad;Bad.Kind=TEXT("nonsense");Bad.Night=2;A.Sites.Add(Bad);
  A.LastDays.Add(TEXT("landing"),4);A.Deeds.Add(TEXT("You walked round the burnt ring out by the wash."));A.bEchoArmed=true;A.EchoFrom=4;A.HumorNight=3;
  // As an older save has it: no word on whether the bearing is known (written since the bearing is set as it comes down).
  const S47J::FObj Older=A.Save();
  for(const TSharedPtr<FJsonValue>& V:Older->GetArrayField(TEXT("sites")))if(V.IsValid()&&V->Type==EJson::Object)V->AsObject()->RemoveField(TEXT("known"));
  FS47Happenings B(nullptr);B.Begin(S47J::Read(S47J::Write(Older)));
  Check(B.Sites.Num()==1&&B.Sites[0].Az==31.&&B.Sites[0].Title==TEXT("the wash")&&B.LastDays.FindRef(TEXT("landing"))==4&&B.Deeds.Num()==1&&B.bEchoArmed&&B.EchoFrom==4&&B.HumorNight==3,TEXT("sites, days, deeds and the armed voice survive a Continue, and nonsense is dropped"));
  Check(B.Sites.Num()==1&&B.Sites[0].bKnown,TEXT("an older save's landing with a bearing is known"));
  // And one saved now keeps what it said: a landing nobody saw stays off the map after a Continue.
  FS47Happenings Unseen(nullptr);Unseen.Begin(S47J::Read(S47J::Write(A.Save())));
  Check(Unseen.Sites.Num()==1&&!Unseen.Sites[0].bKnown&&Unseen.Sites[0].Az==31.,TEXT("a landing nobody saw keeps its bearing, off the map, across a Continue"));
  // What is under way when it is saved: a landing coming down carries on with its bearing; the woman by the road may be drawn again.
  FS47Happenings C(nullptr);C.Begin(nullptr);
  C.Now.Id=TEXT("landing");C.Now.Serial=3;C.Now.Age=14;C.Now.Len=36;C.Now.X=120;C.Now.Z=-440;C.Now.Yaw=31;C.Now.Stage=2;
  C.LateNight=5;C.MetTotal=2;C.UneaseLast.Add(7,4);C.HumorSeen.Add(TEXT("car"));
  FS47Happenings Back(nullptr);Back.Begin(S47J::Read(S47J::Write(C.Save())));
  Check(Back.Now.Id==TEXT("landing")&&Back.Now.Age==14.&&Back.Now.Yaw==31.&&Back.Now.Stage==2&&Back.LateNight==5&&Back.MetTotal==2&&Back.UneaseLast.FindRef(7)==4&&Back.HumorSeen.Num()==1,TEXT("a landing under way, the night's watch, dangers met and the unease of the last nights survive a Continue"));
  C.Now=FActive();C.Now.Id=TEXT("hitchhiker");C.Now.Len=240;C.Now.bDanger=true;
  FS47Happenings Again(nullptr);Again.Begin(S47J::Read(S47J::Write(C.Save())));
  Check(Again.Now.Id.IsEmpty()&&!Again.LastDays.Contains(TEXT("hitchhiker")),TEXT("one that cannot carry on is not saved half-done, and may be drawn again"));
 }
 // The morning (critics, 8 November): the night is drawn at eight, and a draw redrawn then was given an hour that never came.
 {
  const double Day3=2*86400.;
  const double Morning=NightHour(Day3+8*3600.),Ten=NightHour(Day3+22*3600.),Late=NightHour(Day3+86400.+3600.);
  const bool bMorning=Morning==8.&&Ten==22.&&Late==25.&&!S47Hap::StaleAt(Morning,22.)&&!S47Hap::StaleAt(NightHour(Day3+11.5*3600.),22.);
  // At SARO indoors at eight, a draw for the road at ten: not stale in the morning, due at ten; stale at half past eleven, its
  // replacement due at once and for its own hour and a half, never at an hour past the night.
  const double Swap=FMath::Max(23.5,22.);
  Check(bMorning&&S47Hap::DueAt(Ten,22.,22.+DrawWindow())&&S47Hap::StaleAt(23.5,22.)&&S47Hap::DueAt(23.5,Swap,Swap+DrawWindow())&&S47Hap::DueAt(Swap+1.4,Swap,Swap+DrawWindow())&&!S47Hap::DueAt(30.,29.,31.),
   TEXT("drawn at eight in the morning with the player indoors at SARO, a draw is there at ten and can start; one swapped late starts from then"));
 }
 {
  // Seen means lit: its own light, the lamp's beam near, the truck's lights ahead, the day, or against the sky. Not the dark.
  FLightOn Dark;Dark.Hour=2;
  FLightOn Lamp=Dark;Lamp.bLamp=true;Lamp.LampM=18;Lamp.LampDeg=8;
  FLightOn LampFar=Lamp;LampFar.LampM=96;
  FLightOn Cab=Dark;Cab.bHeadlights=true;Cab.CarM=60;Cab.CarDeg=10;
  FLightOn Behind=Cab;Behind.CarDeg=120;
  FLightOn Own=Dark;Own.bOwn=true;FLightOn Day=Dark;Day.Hour=13;FLightOn Sky=Dark;Sky.bSky=true;
  Check(!LitBy(Dark)&&LitBy(Lamp)&&!LitBy(LampFar)&&LitBy(Cab)&&!LitBy(Behind)&&LitBy(Own)&&LitBy(Day)&&LitBy(Sky),TEXT("seen in the dark only in a light: cattle at 96 m in the dark are not seen"));
 }
 {
  // Between eleven and one the reserve takes only what happens where the player is: never the camper, the cinema or a dead cow far off.
  bool bNear=true;FString Far;
  for(const TCHAR* Id:{TEXT("stranded_rv"),TEXT("carcass"),TEXT("cinema_film"),TEXT("missing_person"),TEXT("cb_stranded"),TEXT("landing"),TEXT("house_lit"),TEXT("array_burst")})if(NeedMask(Id)&S47Hap::NeedNear){bNear=false;Far+=FString(Id)+TEXT(" ");}
  for(const TCHAR* Id:{TEXT("dogs_hush"),TEXT("animals_flee"),TEXT("cattle_ring"),TEXT("car_dies"),TEXT("town_blackout")})if(!(NeedMask(Id)&S47Hap::NeedNear)){bNear=false;Far+=FString(Id)+TEXT(" ");}
  Check(bNear,TEXT("the reserve between 23 and 01 is something near the player ")+Far);
  // Every danger can be met somewhere a player is: on foot, at the wheel, at a CB.
  bool bFoot=false,bDrive=false,bAll=true;
  for(const FString& Id:Ids())if(IsDanger(Id)){const uint32 Need=NeedMask(Id);bAll&=Need!=0;bFoot|=(Need&S47Hap::NeedFoot)!=0;bDrive|=(Need&S47Hap::NeedDrive)!=0;}
  Check(bAll&&bFoot&&bDrive,TEXT("the night's dangers fit somewhere the player is: one on foot, one at the wheel"));
  // CB-TRUCK-20261109: the CB is under the truck's dash, so its calls are drawn only for a player sitting in the truck.
  // ANYWHERE-20261108: the stuck driver also through Dale on the walkie in hand (NeedWalkie), never on foot without it; the voice only in the truck.
  Check(NeedMask(TEXT("cb_stranded"))==(S47Hap::NeedDrive|S47Hap::NeedWalkie)&&!(NeedMask(TEXT("cb_stranded"))&(S47Hap::NeedFoot|S47Hap::NeedIndoors|S47Hap::NeedSaro))&&NeedMask(TEXT("cb_echo"))==S47Hap::NeedDrive&&(NeedMask(TEXT("missing_person"))&S47Hap::NeedSaro),
   TEXT("the stuck driver comes in the truck or through the bench on the walkie, never otherwise; the voice on the CB only in the truck; the missing man's word can also come over the walkie at SARO"));
 }
 // The draws are the seed's: the same night draws the same, and something most nights.
 {
  int32 Nights=0,Some=0;
  for(int32 Seed=1;Seed<=40;++Seed)for(int32 Night=2;Night<=31;++Night)
  {
   ++Nights;bool bAny=false;
   for(const auto& Pr:TArray<TPair<uint32,float>>{{0x43415244u,.45f},{0x4341544cu,.32f},{0x43425354u,.28f},{0x4c414e44u,.24f}})bAny|=FS47NightRhythm::Roll(Seed,Night,Pr.Key)<Pr.Value;
   Some+=bAny?1:0;
  }
  Check(Some>Nights*6/10,FString::Printf(TEXT("something of these is drawn on %d of %d nights"),Some,Nights));
 }
 // GLIMPSE-ROAD-20261109: the crossing far ahead (S47RoadGlimpse), its prints, and the bodies figures may have.
 {
  Check(IsNightFinding(TEXT("road_glimpse_d5"))&&IsNightFinding(TEXT("road_tracks_d6"))&&NightFindingKind(TEXT("road_tracks_d6"))==TEXT("road_tracks"),TEXT("what crossed the road and its prints are night records"));
  Check(NeedMask(TEXT("road_glimpse"))==S47Hap::NeedDrive&&!(NeedMask(TEXT("road_glimpse"))&S47Hap::NeedNear)&&!IsDanger(TEXT("road_glimpse")),TEXT("the crossing far ahead is at the wheel, far off, and no danger"));
  FS47Happenings A(nullptr);A.Begin(nullptr);
  Check(!A.SwapOrder(9).Contains(TEXT("road_glimpse"))&&!A.SwapOrder(9).Contains(TEXT("humor")),TEXT("the rare ones are never drawn in another's place"));
  FSite S;S.Kind=TEXT("roadtracks");S.Variant=TEXT("low");S.Title=TEXT("the highway");S.Night=6;S.Serial=2;S.X=-6.5;S.Z=900;S.Until=6*86400.+20*3600.;A.Sites.Add(S);
  A.Now.Id=TEXT("horizon_figure");A.Now.Variant=TEXT("cosmic");A.Now.Len=120;A.Now.Age=3;A.Now.X=10;A.Now.Z=20;A.Now.bSeen=A.Now.bInside=true;
  FS47Happenings B(nullptr);B.Begin(S47J::Read(S47J::Write(A.Save())));
  Check(B.Sites.Num()==1&&B.Sites[0].Kind==TEXT("roadtracks")&&B.Sites[0].Variant==TEXT("low")&&B.Sites[0].X==-6.5,TEXT("the prints on the shoulder are still there after a Continue"));
  Check(B.Now.Id==TEXT("horizon_figure")&&B.Now.Variant==TEXT("cosmic"),TEXT("a figure on the rise keeps the body it was given across a Continue"));
  // FIX10-9 (→ M3): seen from inside SARO it says its bearing from the station, never Story's number, and that survives a Continue;
  // an older save (no "inside") reads as seen from outside.
  {
   const S47J::FObj Old=A.Save();if(const S47J::FObj W=S47J::Obj(Old,TEXT("now")))W->RemoveField(TEXT("inside"));
   FS47Happenings Older(nullptr);Older.Begin(S47J::Read(S47J::Write(Old)));
   const FString Way=S47Hap::PaneWay(TEXT("east-northeast"),47.2),Way2=S47Hap::PaneWay(TEXT("south"),181.6);
   Check(B.Now.bInside&&B.Now.bSeen&&Older.Now.Id==TEXT("horizon_figure")&&!Older.Now.bInside&&Way==TEXT("east-northeast, about 48 degrees from SARO")&&Way2==TEXT("south, about 182 degrees from SARO")&&!S47Hap::Concluding(Way)&&S47Hap::PaneWatchS>=10&&S47Hap::PaneWatchS<60,
    TEXT("FIX10-9: the figure on the rise seen from a SARO window keeps its bearing from SARO in the record (never the barred number), stays a long look, and an older save reads as before"));
  }
  A.Now=FActive();A.Now.Id=TEXT("road_glimpse");A.Now.Variant=TEXT("crawler");A.Now.Len=3;
  FS47Happenings C(nullptr);C.Begin(S47J::Read(S47J::Write(A.Save())));
  Check(C.Now.Id.IsEmpty(),TEXT("a crossing cut off by a save is not carried on"));
  Check(S47Hap::ShadeKind(FString())==TEXT("shade")&&S47Hap::ShadeKind(TEXT("nordic"))==TEXT("glimpse_nordic")&&S47Hap::RoadTrackParts(true).Num()>S47Hap::RoadTrackParts(false).Num(),TEXT("the shade, or Tom's figure by name; prints in fours and in strides"));
 }
 // CRIT6-20261109: what the field pays says what came of it, paid, part paid or past the week's cap.
 {
  using namespace S47HapPay;
  const bool bFull=Short(20,20,TEXT("x")).IsEmpty()&&ReportFound(20,TEXT("the wash")).Contains(TEXT("came through"))&&ReportCb(20,TEXT("the wash")).Contains(TEXT("come through your station"))
   &&JarFound(10,TEXT("the ring")).Contains(TEXT("$10"))&&JarToast(10).Contains(TEXT("$10"))&&RigPaid(15).Contains(TEXT("fifteen dollars into your hand"))&&RigFound(15,TEXT("the road")).Contains(TEXT("$15"));
  bool bNone=true;
  for(const FString& T:{Short(0,20,TEXT("x")),ReportFound(0,TEXT("the wash")),JarFound(0,TEXT("the ring")),JarToast(0),RigPaid(0),RigFound(0,TEXT("the road"))})bNone&=T.Contains(TEXT("field allowance"))&&!T.Contains(TEXT("$"));
  bNone&=!ReportCb(0,TEXT("the wash")).Contains(TEXT("come through"));
  const bool bPart=Short(5,20,TEXT("x")).Contains(TEXT("$5 of the $20"))&&ReportFound(5,TEXT("the wash")).Contains(TEXT("$5"))&&RigPaid(5).Contains(TEXT("$5"))&&JarFound(4,TEXT("the ring")).Contains(TEXT("$4"));
  Check(bFull&&bNone&&bPart,TEXT("CRIT6: the pickup's reward, the geiger jar and the stuck rig say what they paid, and past the week's cap say so with no dollar promised"));
 }
 // HUMOR-LATE-20261203 (s47.happen.HumorLate): the humorous ones only in week one and after night 30; never drawn on nights 8 to 30
 {
  bool bRule=true;
  for(int32 Night=1;Night<=45;++Night)bRule&=S47HumorLate::AllowedWith(true,Night)==(Night<=7||Night>30)&&S47HumorLate::AllowedWith(false,Night);
  const bool bHumorOn=S47HumorLate::On();
  int32 InMonth=0,Outside=0;
  for(int32 HumorSeed=1;HumorSeed<=60;++HumorSeed)for(int32 Night=1;Night<=40;++Night)
  {
   TMap<FString,double> HumorPlan;
   DrawPlain(nullptr,HumorSeed,Night,false,false,HumorPlan);
   if(!HumorPlan.Contains(TEXT("humor")))continue;
   if(Night>=8&&Night<=30)++InMonth;else ++Outside;
  }
  Check(bRule&&(!bHumorOn||(InMonth==0&&Outside>0)),FString::Printf(TEXT("humour only in week one and after night 30 with s47.happen.HumorLate (%d drawn on nights 8-30, %d outside)"),InMonth,Outside));
 }
 OK&=S47RoadGlimpse::SelfTest(Lines);
 // SHADE-NEW-20261203: the hairy one's stand-in is the old shade's figure whatever s47.cryptid.NewShade says; the new one is the shade's only.
 Check(FCString::Strcmp(S47Hap::HairyStandIn,S47RoadGlimpse::OldShadePath)==0&&FCString::Strcmp(S47Hap::HairyStandIn,S47RoadGlimpse::NewShadePath)!=0,
  TEXT("the hairy one's stand-in keeps the old figure; the new Shadow Man is the shade's alone"));
 // The shade's part as Prop builds it for "shade" and "glimpse_shadow": the old figure painted near black, the new one unpainted (its own
 // charcoal material), both whole size at the prop's pivot.
 {
  const S47Hap::FPiece Old=S47Hap::ShadePiece(S47RoadGlimpse::OldShadePath),New=S47Hap::ShadePiece(S47RoadGlimpse::NewShadePath);
  Check(Old.Mesh==S47RoadGlimpse::OldShadePath&&Old.Colour==0x0c0c0eu&&New.Mesh==S47RoadGlimpse::NewShadePath&&New.Colour==0u&&Old.Glow==0&&New.Glow==0
   &&Old.Size==FVector(1)&&New.Size==FVector(1)&&!Old.bHit&&!New.bHit,
   TEXT("the shade's part: the old figure painted 0c0c0e, the new one in its own material, neither glowing"));
 }
 OK&=S47FigureRig::SelfTest(Lines); // (RIG-NORDIC-COSMIC-20261122: the Nordic's and the Cosmic one's clips by name, the turn, the gait, the fallback)
 OK&=FS47Grade::SelfTest(Lines); // SCEN-GRADE-20261122
 OK&=S47FigureLife::SelfTest(Lines); // FIGURE-LIFE-20261122: J to N given life by code (s47.scen.Life)
 OK&=FS47CattleGuard::SelfTest(Lines); // SCEN-CATTLEGUARD-20261121
 OK&=FS47Siege::SelfTest(Lines); // SCEN-SIEGE-20261122
 OK&=FS47Pump::SelfTest(Lines); // SCEN-PUMP-20261122
 OK&=FS47Cairn::SelfTest(Lines); // SCEN-CAIRN-20261121
 OK&=FS47SchoolYard::SelfTest(Lines); // SCEN-SCHOOLYARD-20261121
 OK&=FS47FarSigns::SelfTest(Lines); // M1-FARSIGNS-20261121
 OK&=FS47ShadowMan::SelfTest(Lines); // SCEN-SHADOWMAN-20261121
 OK&=FS47Haulroad::SelfTest(Lines); // SCEN-HAULROAD-20261122
 OK&=FS47Exposed::SelfTest(Lines); // SCEN-CE5-20261121
 OK&=FS47RedHill::SelfTest(Lines); // SCEN-REDHILL-20261122
 OK&=S47EarlyJN::SelfTest(Lines); // SCEN-JN-EARLY-20261122: J to N woven into weeks two to four (s47.scen.EarlyJN)
 OK&=S47Cryptid::SelfTest(Lines); // CRYPTID-QUIET-20261203: the cryptids' quiet, the photograph's one less, s47.cryptid.Arc
 // M7: the first big night's plan, its save and its words (S47BigNight.cpp).
 OK&=BigSelfTest(Lines);
 // D46-20261110 (D46-3): the first day's script (S47FirstDay.cpp).
 OK&=FirstDaySelfTest(Lines);
 // M1-FLOOR-20261112: the night's floor.
 OK&=FloorSelfTest(Lines);
 // UNEASE-20261114: URO.md's caps, gap and no repeat on the next night; NIGHT31-PLACES-20261114: the nine at their places.
 OK&=UneaseRulesSelfTest(Lines);
 OK&=PlaceSelfTest(Lines);
 OK&=ReachSelfTest(Lines); // M1-REACH-20261121 (S47M1Reach.cpp)
 OK&=S47ArcadeWakes::SelfTest(Lines); // ARCADE-WAKES-20261122
 OK&=S47WeekCurve::SelfTest(Lines); // WEEK-CURVE-20261122: the week-by-week rise (S47WeekCurve.h)
 // ANYWHERE-20261108: a landing is drawn from the shared place list to open ground out on the land, the same for the same seed and
 // night, at more than a few places over a month; and a call from out there (a landing called in, a driver stuck) reaches the player
 // only where it can be heard: the CB in the truck, or Dale on the walkie in hand. On foot without the walkie: not tonight.
 {
  FS47EventPlaces Catalogue(nullptr);
  double SaroX=0,SaroZ=0;S47OpenLand::RoadOf(TEXT("saro"),9,0,SaroX,SaroZ);
  const FVector2D Saro(SaroX,SaroZ);
  bool bFits=true,bSame=true,bLand=false;TSet<FString> Seen;FString Bad;
  for(const double K:{1.,.6,.3})for(int32 Seed:{47,1986,7})for(int32 Night=2;Night<=29;++Night)
  {
   const FS47PlaceNeed N=S47Hap::LandingNeed(K);
   const FS47PlacePick A=Catalogue.PickFor(N,Seed,Night,Saro,FVector2D::ZeroVector,0x4c454144u),B=Catalogue.PickFor(N,Seed,Night,Saro,FVector2D::ZeroVector,0x4c454144u);
   bSame&=A.Id==B.Id;
   const FS47EventPlace* P=Catalogue.Find(A.Id);
   const bool bOk=P&&P->HasAny(N.Any)&&!P->HasAny(N.Not)&&A.DistanceM>=N.MinM-1e-6&&A.DistanceM<=N.MaxM+1e-6;
   if(!bOk&&!Bad.Contains(A.Id))Bad+=(A.Id.IsEmpty()?FString(TEXT("(none)")):A.Id)+TEXT(" ");
   bFits&=bOk;
   if(P){Seen.Add(P->Id);bLand|=P->Region==TEXT("land");}
  }
  Check(bFits&&bSame&&bLand&&Seen.Num()>=4,FString::Printf(TEXT("ANYWHERE: a landing is drawn by the seed to open ground from the shared list, never town, SARO, indoors or where people live, the same twice, at %d places over a month %s"),Seen.Num(),*Bad));
  // The floor and the swap offer the stuck driver on foot only with Dale audible on the walkie; a landing under a roof likewise.
  {
   const uint32 Foot=S47Hap::NeedFoot,Roof=S47Hap::NeedIndoors,Walk=S47Hap::NeedWalkie;
   const TArray<FString> Bare=FloorOrder(Foot,false,47,5),Talk=FloorOrder(Foot|Walk,false,47,5),RoofTalk=FloorOrder(Roof|S47Hap::NeedSaro|Walk,false,47,5);
   Check(!Bare.Contains(TEXT("cb_stranded"))&&Talk.Contains(TEXT("cb_stranded"))&&RoofTalk.Contains(TEXT("cb_stranded"))&&!FloorOrder(Roof,false,47,5).Contains(TEXT("cb_stranded"))
    &&!(NeedMask(TEXT("landing"))&Roof)&&(NeedMask(TEXT("landing"))&Walk)&&!FloorOrder(Foot|Walk,true,47,5).Contains(TEXT("cb_stranded")),
    TEXT("ANYWHERE: on foot or under a roof the stuck driver is offered only with the bench on the walkie, never on a calm night; a landing under a roof only so"));
  }
  // Nothing goes on the map for a call until it is heard (CallMarks, after OnHeard): a landing's bearing wide and off the true line,
  // the same for the same roll; none at SARO with the night's pointing-out spent; a truck by being heard of; never twice, never one found.
  {
   FS47Happenings H(nullptr);H.Begin(nullptr);
   FSite L;L.Kind=TEXT("landing");L.Night=4;L.Serial=9;L.X=SaroX+600;L.Z=SaroZ-600;L.Az=S47Hap::Bearing(FS47Places::AzimuthOf(SaroX,SaroZ,L.X,L.Z));L.Spread=4;
   FSite T;T.Kind=TEXT("truck");T.Night=4;T.Serial=11;T.X=SaroX-900;T.Z=SaroZ+300;
   H.Sites={L,T};
   const auto Shown=[&H](int32& Sectors,int32& Pins){FS47MapView V;H.FillMap(V);Sectors=V.Sectors.Num();Pins=V.Pins.Num();};
   int32 Sec0=0,Pin0=0;Shown(Sec0,Pin0);
   const double TrueAz=FS47Places::AzimuthOf(SaroX,SaroZ,L.X,L.Z);
   FSite A=L,B=L,C=L,Mid=L,Spent=L,Found=L,Late=L,LateRig=T;Found.bFound=true;
   const bool bA=CallMarks(A,true,CallPins(true,false,false),Saro,.9f,CallSpread),bB=CallMarks(B,true,true,Saro,.9f,CallSpread),bC=CallMarks(C,true,true,Saro,.1f,CallSpread);
   const bool bMid=CallMarks(Mid,true,true,Saro,.5f,CallSpread);
   const bool bSpent=CallMarks(Spent,true,CallPins(true,true,false),Saro,.9f,CallSpread),bAgain=CallMarks(A,true,true,Saro,.2f,CallSpread),bFound=CallMarks(Found,true,true,Saro,.9f,CallSpread);
   const bool bLate=CallMarks(Late,false,true,Saro,.9f,CallSpread),bLateRig=CallMarks(LateRig,false,true,Saro,.9f,CallSpread);
   const auto OffOf=[TrueAz](const FSite& X){return FMath::Abs(FMath::Fmod(X.Az-TrueAz+540.,360.)-180.);};
   const double Off=OffOf(A),OffMid=OffOf(Mid);
   // Rounded to a whole degree (and a degree on past Story's number): within a degree and a half of the drawn offset.
   const bool bOffs=Off>=CallMinOff-1.5&&Off<=CallSpread*.5+1.5&&OffMid>=CallMinOff-1.5&&FMath::Abs(CallOffset(.5f,30))>=CallMinOff&&FMath::Abs(CallOffset(0.f,30))<=15&&FMath::Abs(CallOffset(1.f,30))<=15&&FMath::Abs(CallOffset(.5f,4))>=CallMinOff;
   H.Sites[0]=A;const bool bTruck=CallMarks(H.Sites[1],true,true,Saro,.5f,CallSpread)&&H.Sites[1].bHeard;
   int32 Sec1=0,Pin1=0;Shown(Sec1,Pin1);
   Check(Sec0==0&&Pin0==0&&bA&&A.bKnown&&A.bHeard&&A.Spread>=CallSpread&&A.Az==B.Az&&A.Az!=C.Az&&bMid&&bOffs&&!bSpent&&!Spent.bKnown&&Spent.bHeard&&!bAgain&&!bFound&&!Found.bHeard&&bTruck&&Sec1==1&&Pin1==1
    &&!bLate&&Late.bHeard&&!Late.bKnown&&!bLateRig&&LateRig.bDone,
    FString::Printf(TEXT("ANYWHERE: a call puts nothing on the map until heard; heard, a landing's bearing is wide (%.0f) and %.0f (at the middle roll %.0f) degrees off the true line by the seed; at SARO with the pointing-out spent only heard; a truck by being heard; heard after its night nothing on the map and the driver let go"),A.Spread,Off,OffMid));
  }
  {
   const double Offered=2*86400.+20*3600.;
   FS47Happenings H(nullptr);H.Begin(nullptr);
   FSite Ring;Ring.Kind=TEXT("landing");Ring.Place=TEXT("windmill");Ring.Title=TEXT("Baca windmill");
   Ring.Night=2;Ring.Serial=17;Ring.Az=32;Ring.Spread=10;Ring.Until=Offered+4*3600.;
   H.Sites.Add(Ring);
   FS47MapView Unheard;H.FillMap(Unheard);
   const bool bWaiting=!H.LandingRumorDue(Offered-1)&&H.LandingRumorDue(Offered)
    &&!H.LandingRumorDue(Offered+3*3600.)&&!H.Sites[0].bHeard&&Unheard.Sectors.IsEmpty();
   const uint32 OldGen=H.CallGen;
   FS47Happenings Back(nullptr);Back.Begin(S47J::Read(S47J::Write(H.Save())));
   Back.RumorHeard(17,OldGen,Offered);
   const bool bRetry=Back.LandingRumorDue(Offered)&&!Back.Sites[0].bHeard;
   Back.RumorHeard(17,Back.CallGen,Offered+60);
   FS47Happenings Heard(nullptr);Heard.Begin(S47J::Read(S47J::Write(Back.Save())));
   FS47MapView Map;Heard.FillMap(Map);
   const bool bDelivered=!Heard.LandingRumorDue(Offered)&&Heard.LandingRumorLead(Offered)==Ring.Title
    &&Heard.Sites.Num()==1&&Heard.Sites[0].bHeard&&Map.Sectors.Num()==1&&Map.Sectors[0].Az==Ring.Az&&Map.Pins.IsEmpty();
   Check(bWaiting&&bRetry&&bDelivered,TEXT("FREEFORM NIGHT 3: rumor leaves the map empty until delivered, retries after Continue, then saves the same bearing"));
  }
  // TOM-BURST-20261117: what the burst's toast calls «on your map» is a red circle round its place, framed when the sheet opens, from the
  // burst until the noon after, ticked once its mark is found; never before the burst, gone at noon.
  {
   const double At=86400.+4*60.,Tx=SaroX-130,Tz=SaroZ+950;
   S47FieldMap::FSlipCircle C,Before,Noon,Done,Off;
   const bool bC=S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,At+60,false,C),bBefore=S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,At-1,false,Before);
   const bool bNoon=S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,BurstNoon(At),false,Noon),bDone=S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,BurstNoon(At)-1,true,Done,BurstNoon(At)-3600.);
   const bool bOff=S47HapBurstCircle(SaroX,SaroZ,std::numeric_limits<double>::quiet_NaN(),Tz,1,At,At+60,false,Off);
   const double In=FVector2D::Distance(FVector2D(C.X,C.Z),FVector2D(Tx,Tz));
   FS47MapView V;if(bC)S47FieldMap::AddSlipCircle(V,C);
   const TArray<S47FieldMap::FSlipCircle> Back=S47FieldMap::SlipCircles(V);
   Check(bC&&!bBefore&&!bNoon&&bDone&&Done.bChecked&&!C.bChecked&&!bOff&&C.R>0&&In>1&&In<C.R*.5&&C.Label==TEXT("Night 1 array, 00:04")&&S47FieldMap::IsBurstCircle(C)&&C.Where.EndsWith(TEXT("of SARO"))
    &&Back.Num()==1&&Back[0].Label==C.Label&&FMath::IsNearlyEqual(Back[0].R,C.R),
    FString::Printf(TEXT("TOM-BURST: the burst's «on your map» is a red circle round its place (%.0f m in, %s), until the noon after, ticked once found"),In,*C.Where));
  }
  // MAP-DONE-CIRCLES-20261124: a burst's mark found after 08:00 stays a grey ring past the noon to the next 08:00, then none; one found
  // in the night goes at that morning's 08:00; with no time kept, from the burst's own; not found, gone at the noon as before
  if(S47FieldMap::DoneCirclesOn())
  {
   const double At=86400.+23*3600.+60.,Tx=SaroX-130,Tz=SaroZ+950,Found=2*86400.+10*3600.,Next=3*86400.+8*3600.;
   S47FieldMap::FSlipCircle G;
   const bool bLate=S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,2*86400.+14*3600.,true,G,Found)&&G.bChecked&&S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,Next-1,true,G,Found)
    &&!S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,Next,true,G,Found);
   const bool bNight=S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,2*86400.+7*3600.,true,G,2*86400.+3600.)&&!S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,2*86400.+8*3600.,true,G,2*86400.+3600.)
    &&!S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,2*86400.+9*3600.,true,G);
   const bool bRed=S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,2*86400.+11*3600.,false,G)&&!G.bChecked&&!S47HapBurstCircle(SaroX,SaroZ,Tx,Tz,1,At,2*86400.+12*3600.,false,G);
   FS47Happenings Keep(nullptr);Keep.Begin(nullptr);FSite B;B.Kind=TEXT("burst");B.Night=1;Keep.Sites.Add(B);Keep.BurstMarkFound(1,Found);Keep.BurstMarkFound(1,Found+60);
   const bool bKept=Keep.Sites.Last().MarkAt==Found;
   Check(bLate&&bNight&&bRed&&bKept,TEXT("MAP-DONE-CIRCLES: a burst circle found after 08:00 stays grey to the next 08:00, one found in the night goes at its 08:00, unfound red until noon; the found time kept once"));
  }
  // Through the call itself: the site is on the list before the call goes, so a call heard at once (Dale free: Report delivers at
  // once) finds it; a call from an earlier session is let go; a driver whose call never came is let go and does not hold the next.
  {
   FS47Happenings H(nullptr);H.Begin(nullptr);
   FSite T;T.Kind=TEXT("truck");T.Night=0;T.Serial=21;
   H.PostCall(MoveTemp(T),[](TFunction<void()> Heard){if(Heard)Heard();});
   const FSite* Got=H.SiteOf(TEXT("truck"));
   const bool bAtOnce=Got&&Got->Serial==21&&Got->bHeard&&!H.CallsDue.Contains(21);
   FSite U;U.Kind=TEXT("truck");U.Night=0;U.Serial=22;
   TFunction<void()> Kept;H.PostCall(MoveTemp(U),[&Kept](TFunction<void()> Heard){Kept=MoveTemp(Heard);});
   const bool bWaits=H.SiteOf(TEXT("truck"))&&!H.SiteOf(TEXT("truck"))->bHeard&&H.CallsDue.Contains(22);
   const TArray<FSite> Before=H.Sites;
   H.Begin(nullptr);H.Sites=Before; // a Continue: the same sites, a new session
   if(Kept)Kept();
   const bool bStale=!H.Sites.Last().bHeard;
   H.StepCalls();
   const bool bLetGo=H.Sites.Last().bDone&&!H.Sites[0].bDone;
   const double Due=5;FSite W;W.Kind=TEXT("truck");
   const bool bLapse=!CallLapsed(W,&Due,4)&&CallLapsed(W,&Due,6)&&CallLapsed(W,nullptr,0)&&!CallLapsed(H.Sites[0],nullptr,0);
   Check(bAtOnce&&bWaits&&bStale&&bLetGo&&bLapse,TEXT("ANYWHERE: a call heard at once finds its site and marks it; one still waiting marks nothing; one from an earlier session is let go; a driver never heard of is let go, a heard one kept"));
  }
 }
 // M1-MEASURE-20261113: the other systems' encounters in the summary, behind the fields the tour reads.
 {
  FS47Happenings H(nullptr);H.Tally.Night=4;H.Tally.NStarted=2;H.Tally.NNoticed=1;
  const FString Bare=H.SummaryText();
  Check(Bare.StartsWith(TEXT("S47: happenings night 4 summary: 2 started, 1 noticed, "))&&Bare.EndsWith(TEXT(", other noticed: 0, all noticed: 1")),TEXT("M1 measure: the summary keeps its first fields as they were; nothing from the others says 0, and the whole is the happenings' own"));
  H.OtherNoticed(TEXT("visit"),TEXT("farm"));H.OtherNoticed(TEXT("visit"),TEXT("farm"));H.OtherNoticed(TEXT("taken"),TEXT("the yard"));H.OtherNoticed(TEXT("visit"),TEXT("field"));H.OtherNoticed(TEXT(""),TEXT("x"));
  const FString Met=H.SummaryText();
  Check(Met.StartsWith(TEXT("S47: happenings night 4 summary: 2 started, 1 noticed, "))&&Met.EndsWith(TEXT(", other noticed: 3 (visit 2, taken 1), all noticed: 4"))&&H.Tally.NNoticed==1,
   FString::Printf(TEXT("M1 measure: each other encounter counts once a night by its key, by kind in the order met, and the happenings' own count is untouched (%s)"),*Met.Mid(Met.Find(TEXT("other noticed")))));
  H.CloseTally(5);
  Check(H.Tally.Night==5&&H.Tally.NOther==0&&H.Tally.Other.IsEmpty()&&H.Tally.OtherKeys.IsEmpty(),TEXT("M1 measure: a new night starts the others' count afresh"));
  H.OtherNoticed(TEXT("visit"),TEXT("farm"));
  FS47Happenings::TellOther(nullptr,TEXT("visit"),TEXT("farm"));
  Check(H.Tally.NOther==1,TEXT("M1 measure: the same place counts again on another night; told without a game, nothing is counted"));
 }
 // M1-WHEREIAM-20261122: a refusal for the place is told from one for the rhythm, the hour or the day; the redraw picks what fits where
 // the player is (not what was refused, not what is already planned), and gives nothing when nothing fits.
 {
  const uint32 Desk=S47Hap::NeedIndoors|S47Hap::NeedSaro;
  const TArray<FString> Order={TEXT("car_dies"),TEXT("eyes_window"),TEXT("dish_lights"),TEXT("horizon_figure")};
  TSet<FString> None,Skip;Skip.Add(TEXT("eyes_window"));
  const FString AtDesk=PickRedraw(Order,Desk,None),AtDesk2=PickRedraw(Order,Desk,Skip);
  Check(PlaceRefusal(TEXT("not driving"))&&PlaceRefusal(TEXT("not in the SARO building"))&&PlaceRefusal(TEXT("not at SARO with a view of the dishes"))&&PlaceRefusal(TEXT("not outside"))
   &&!PlaceRefusal(TEXT("the rhythm says not now"))&&!PlaceRefusal(TEXT("too_early_day"))&&!PlaceRefusal(TEXT("not the script's hours"))&&!PlaceRefusal(TEXT("the planned mission holds its place tonight")),
   TEXT("M1-WHEREIAM: only refusals about where the player is are redrawn; the rhythm, the hour and the day stand"));
  Check(!AtDesk.IsEmpty()&&(NeedMask(AtDesk)&Desk)&&!IsDanger(AtDesk)&&AtDesk2!=AtDesk&&(AtDesk2.IsEmpty()||(NeedMask(AtDesk2)&Desk))&&PickRedraw(Order,0,None).IsEmpty(),
   FString::Printf(TEXT("M1-WHEREIAM: at the desk the redraw gives something that can happen there (%s, then %s), skips what is taken, and nothing for nowhere"),*AtDesk,*AtDesk2));
 // M1-LULL-20261122: 75 game minutes, the night's hours only, two fills a night; at the desk something small can be had (unease heard indoors).
 {
  int32 AtDeskUnease=0;for(int32 I=0;I<25;++I)if(I!=2&&I!=19&&(FloorUneaseWhere(I)&Desk))++AtDeskUnease;
  Check(!LullDue(1.,25.,0)&&!LullDue(26.2,25.,0)&&LullDue(26.25,25.,0)&&LullDue(29.4,26.,0)&&!LullDue(29.6,26.,0)&&!LullDue(19.5,19.,0)&&LullDue(20.25,19.,1)&&!LullDue(28.,20.,2)&&!LullDue(23.,-1.,0)&&!LullDue(24.,25.,0),
   TEXT("M1-LULL: due after 75 game minutes of nothing noticed, between 19:00 and 05:30, under two fills a night; not before, not past 05:30, not with no start counted"));
  Check(AtDeskUnease>=3&&LullMinutes==75.&&LullMax==2,FString::Printf(TEXT("M1-LULL: at the desk %d pieces of unease can be had (a printer line, a knock, the radio), at most two fills a night"),AtDeskUnease));
  FS47Happenings H(nullptr);H.LullNoticed();H.StepLull();
  Check(H.LullCount==0&&H.LullLastH<0&&H.LullNight==0,TEXT("M1-LULL: without a game nothing is noticed and nothing is filled; Begin has the state clean"));
 }
 // TAPE-LULL-20261124 (T16-17 (15)): the tape's fill. Due after 12 minutes of tape with nothing noticed, counted from the later of the
 // recording's start and the last notice; once a night, one over the lull's most; only on tonight's draw; not on night 1, not without a
 // recording, not outside 19:00-05:30; the chance rises by the week and never falls.
 {
  const bool bDue=TapeLullDue(5,22.25,21.,22.,0,2,0,.1f)&&TapeLullDue(5,27.,20.,26.7,2,2,0,.1f);           // 15 min into the tape; and after the lull's two
  const bool bWait=!TapeLullDue(5,22.15,21.,22.,0,2,0,.1f)&&!TapeLullDue(5,22.25,22.1,22.,0,2,0,.1f);      // 9 min of tape; a notice 9 min ago
  const bool bOnce=!TapeLullDue(5,22.25,21.,22.,0,2,1,.1f)&&!TapeLullDue(5,22.25,21.,22.,3,2,0,.1f);        // the night's one spent; already one over
  const bool bGate=!TapeLullDue(1,22.25,21.,22.,0,2,0,0.f)&&!TapeLullDue(5,22.25,21.,-1.,0,2,0,.1f)&&!TapeLullDue(5,29.6,26.,29.,0,2,0,.1f)
   &&!TapeLullDue(5,18.9,18.,18.5,0,2,0,.1f)&&!TapeLullDue(5,22.25,21.,22.,0,2,0,.5f)&&TapeLullDue(9,22.25,21.,22.,0,2,0,.5f);
  bool bRise=TapeLullChance(1)==0.f;float Prev=0.f;
  for(int32 N=1;N<=31;++N){const float C=TapeLullChance(N);bRise&=C>=Prev&&C<1.f;Prev=C;}
  bRise&=TapeLullChance(2)==.5f&&TapeLullChance(8)==.7f&&TapeLullChance(15)==.85f;
  // over 30 nights of a few seeds, the draw lets the tape's fill in on most nights from week 2, about half in week 1
  int32 W1=0,W2=0,N1=0,N2=0;
  for(const int32 Seed:{0,1,47,-1,12345})for(int32 N=2;N<=14;++N){const bool bIn=FS47NightRhythm::Roll(Seed,N,SaltTapeLull)<TapeLullChance(N);if(N<8){++N1;W1+=bIn;}else{++N2;W2+=bIn;}}
  const bool bDraw=W1>0&&W1<N1&&W2*N1>W1*N2;
  FS47Happenings H(nullptr);H.StepLull();
  const bool bClean=H.TapeLullDone==0&&H.TapeFromH<0&&H.TapeLullNight==0;
  // review: the tape's unease is heard only; every heard piece can be had somewhere, the shadow under the door, the lamps and the birds not
  bool bHeard=!UneaseHeard(13)&&!UneaseHeard(22)&&!UneaseHeard(24)&&!UneaseHeard(2)&&!UneaseHeard(19)&&!UneaseHeard(-1)&&!UneaseHeard(UneaseCount());
  for(int32 I=0;I<UneaseCount();++I)if(UneaseHeard(I))bHeard&=FloorUneaseFits(I);
  Check(bHeard&&bDue&&bWait&&bOnce&&bGate&&bRise&&bDraw&&bClean&&TapeLullMinutes==12.&&TapeLullMost==1,
   FString::Printf(TEXT("TAPE-LULL: a fill after 12 min of tape with nothing noticed (from the take's own start), heard unease only, once a night, one over the lull's most, on night 2+ in 19:00-05:30 only; the draw %d/%d in week 1, %d/%d in week 2; nothing without a game"),W1,N1,W2,N2));
 }
 }
 // LOOP-R10A (1): a desk-stayer on a seeded slot night. The lead is drawn as PlanTonight draws it (DangerLead, BigLead) and the night
 // stepped a minute at a time indoors at SARO through StepLeadIndoors itself: the crickets stop at -1.1 h, the fence taps at -0.55 h,
 // each at its own hour, never the hour late the old swap took (StaleAt). Halfway, a Continue (saved, loaded, the plan drawn again):
 // what was heard is not heard again (LastDays), what was still to come still comes.
 {
  const uint32 Desk=S47Hap::NeedIndoors|S47Hap::NeedSaro;
  int32 Nights=0,Right=0,Replayed=0;double Worst=0;FString Seen;
  const auto Walk=[&](double Slot,int32 Night,bool bBig)
  {
   const auto Draw=[&](FS47Happenings& Into){Into.Plan.Reset();Into.Leads.Reset();if(bBig){BigLead(Into.Plan,Slot);Into.Leads.Add(TEXT("dogs_hush"));Into.Leads.Add(TEXT("animals_flee"));}else DangerLead(Into.Plan,Into.Leads,Slot,Night);};
   TUniquePtr<FS47Happenings> Hp=MakeUnique<FS47Happenings>(nullptr);Hp->Begin(nullptr);Draw(*Hp);
   TMap<FString,double> Swapped;TMap<FString,FString> Alt;bool bLoaded=false;
   for(double H=19.;H<29.5;H+=1./60.)
   {
    FString Got,Lead;
    if(Hp->StepLeadIndoors(H,Desk,Night,Night,&Got,&Lead))
    {
     if(Swapped.Contains(Lead))++Replayed;
     Swapped.Add(Lead,H-Slot);Alt.Add(Lead,Got);
    }
    if(!bLoaded&&Swapped.Contains(TEXT("dogs_hush"))&&H-Slot>-.9)
    {
     bLoaded=true;
     TUniquePtr<FS47Happenings> Back=MakeUnique<FS47Happenings>(nullptr);Back->Begin(S47J::Read(S47J::Write(Hp->Save())));Draw(*Back);
     Hp=MoveTemp(Back);
    }
   }
   const double Dogs=Swapped.FindRef(TEXT("dogs_hush")),Animals=Swapped.FindRef(TEXT("animals_flee"));
   Worst=FMath::Max(Worst,FMath::Max(FMath::Abs(Dogs+BigDogsLead),FMath::Abs(Animals+BigAnimalsLead)));
   if(Seen.IsEmpty())Seen=FString::Printf(TEXT("%s at %+.2f h, %s at %+.2f h"),*Alt.FindRef(TEXT("dogs_hush")),Dogs,*Alt.FindRef(TEXT("animals_flee")),Animals);
   return bLoaded&&Swapped.Num()==2&&Alt.FindRef(TEXT("dogs_hush"))==TEXT("night_hush")&&Alt.FindRef(TEXT("animals_flee"))==TEXT("fence_tap")&&FMath::Abs(Dogs+BigDogsLead)<1.5/60.&&FMath::Abs(Animals+BigAnimalsLead)<1.5/60.;
  };
  for(int32 Seed=1;Seed<=50;++Seed)for(int32 Night=4;Night<=7;++Night)
  {
   const double Slot=FS47Rhythm::DangerSlotHour(Seed,Night,1.f,FS47NightRhythm::StartHour(Seed,Night),false);
   if(Slot<=0)continue;
   ++Nights;Right+=Walk(Slot,Night,false)?1:0;
  }
  ++Nights;Right+=Walk(26.5,3,true)?1:0;
  const bool bOut=LeadIndoorAlt(TEXT("dogs_hush"),24.,24.,S47Hap::NeedFoot)==nullptr&&LeadIndoorAlt(TEXT("animals_flee"),23.,24.,Desk)==nullptr&&LeadIndoorAlt(TEXT("animals_flee"),25.,24.,Desk)==nullptr
   &&FCString::Strcmp(LeadIndoorAlt(TEXT("animals_flee"),24.,24.,S47Hap::NeedIndoors),TEXT("roof_tick"))==0&&S47SmallHints::Is(TEXT("night_hush"))&&S47SmallHints::Is(TEXT("fence_tap"));
  Check(Right==Nights&&Replayed==0&&Nights>150&&bOut,FString::Printf(TEXT("LOOP-R10A: at the desk on %d of %d seeded slot nights (and the big night) the lead is heard at its own hour: %s (worst %.1f min off), a Continue between the two replays nothing (%d); out on foot the dogs themselves, before its hour nothing, an hour on the old swap"),Right,Nights,*Seen,Worst*60.,Replayed));
  {
  // DARK-OUT-20261117: with an outdoor shape planned at the county's slot hour, the dogs, the animals and the cues come before it, every seed.
  int32 DarkNights=0,DarkBefore=0;
  for(int32 DarkSeed=1;DarkSeed<=200;++DarkSeed)for(int32 DarkNight=2;DarkNight<=28;++DarkNight)
  {
   const double DarkStart=FS47NightRhythm::StartHour(DarkSeed,DarkNight);
   const double SlotSaro=FS47Rhythm::DangerSlotHour(DarkSeed,DarkNight,1.f,DarkStart,false),SlotOut=FS47Rhythm::DangerSlotHour(DarkSeed,DarkNight,1.f,S47NightTiers::AwayStartHour(DarkStart,DarkNight)-24.,false);
   if(SlotSaro<=0)continue;
   ++DarkNights;
   const double LeadTo=LeadHour(SlotSaro,SlotOut,true);
   TMap<FString,double> LeadPlan;TSet<FString> LeadSet;DangerLead(LeadPlan,LeadSet,LeadTo,DarkNight);
   const double DogsAt=LeadPlan.FindRef(TEXT("dogs_hush")),CueAt=LeadTo-20./60.;
   DarkBefore+=SlotOut>0&&DogsAt<SlotOut&&CueAt<SlotOut&&LeadTo<=SlotSaro&&(DarkNight<4||LeadPlan.FindRef(TEXT("animals_flee"))<SlotOut)&&LeadHour(SlotSaro,SlotOut,false)==SlotSaro?1:0;
  }
  Check(DarkNights>2000&&DarkBefore==DarkNights,FString::Printf(TEXT("DARK-OUT: the build-up comes before the outdoor shape at the county's hour on %d of %d seeded slot nights (the indoor slot alone keeps its own)"),DarkBefore,DarkNights));
  }
  {
  // LOOP-R13A (3): the build-up follows the player. Drawn at the slot's SARO hour; out in the county with an outdoor shape planned it
  // moves to the county's sooner hour (dogs, animals, the cues), and back for what is still ahead when the player comes in again.
  const double Saro=26.5,Out=24.6;
  TMap<FString,double> P;TSet<FString> L;DangerLead(P,L,Saro,5);
  TArray<FCue> C;{FCue Far;Far.Hour=Saro-.5;Far.Before=.5;C.Add(Far);FCue Free;Free.Hour=25.;C.Add(Free);}
  const bool bWhere=LeadWhere(Saro,Out,false)==Saro&&LeadWhere(Saro,Out,true)==Out&&LeadWhere(Saro,-1,true)==Saro&&LeadWhere(Saro,27.,true)==Saro;
  MoveLeads(P,L,C,23.,LeadWhere(Saro,Out,true));
  const bool bMovedOut=FMath::IsNearlyEqual(P.FindRef(TEXT("dogs_hush")),Out-BigDogsLead)&&FMath::IsNearlyEqual(P.FindRef(TEXT("animals_flee")),Out-BigAnimalsLead)
   &&FMath::IsNearlyEqual(C[0].Hour,Out-.5)&&FMath::IsNearlyEqual(C[1].Hour,25.);
  MoveLeads(P,L,C,23.8,LeadWhere(Saro,Out,false));
  const bool bBack=FMath::IsNearlyEqual(P.FindRef(TEXT("dogs_hush")),Out-BigDogsLead)&&FMath::IsNearlyEqual(P.FindRef(TEXT("animals_flee")),Saro-BigAnimalsLead)&&FMath::IsNearlyEqual(C.Last().Hour,Saro-.5);
  TMap<FString,double> Late;TSet<FString> LateL;DangerLead(Late,LateL,Saro,5);MoveLeads(Late,LateL,C,24.3,Out);
  const bool bNow=FMath::IsNearlyEqual(Late.FindRef(TEXT("dogs_hush")),24.3)&&FMath::IsNearlyEqual(Late.FindRef(TEXT("animals_flee")),24.3);
  Check(bWhere&&bMovedOut&&bBack&&bNow,FString::Printf(TEXT("LOOP-R13A: the leads follow the player: at the desk the slot's SARO hour, out there the county's (dogs %.2f, animals %.2f), back in what is still ahead goes back, what has come stays, late out it comes at once (%d%d%d%d)"),
   Out-BigDogsLead,Out-BigAnimalsLead,int32(bWhere),int32(bMovedOut),int32(bBack),int32(bNow)));
  }
  {
  // LOOP-R13A (10): the barn's own roof does not end its visit; before SARO's full hour the light stops at its door, nothing taken.
  const bool bBarn=FS47FarmSite::RoofEnds(.25,3,true,false,false)&&!FS47FarmSite::RoofEnds(.25,3,true,false,true)&&!FS47FarmSite::RoofEnds(2.5,3,true,false,false)
   &&FS47FarmSite::BarnStopsTake(.25,3,true)&&!FS47FarmSite::BarnStopsTake(2.5,3,true)&&!FS47FarmSite::BarnStopsTake(.25,3,false)&&!FS47FarmSite::BarnStopsTake(1.5,22,true);
  Check(bBarn,TEXT("LOOP-R13A: under the barn's own roof the visit goes on; any other roof before two ends it; a take in the barn waits for SARO's full hour (01:00 in week four), until then the visit ends at its door"));
  // LOOP-R13A (11): week one's owed slot out on foot: the field draw waits for its county hour, then comes; never when taken, indoors or held.
  const bool bOwe=FS47FarmSite::OwedField(24.5,24.8,true,false,true,false)==1&&FS47FarmSite::OwedField(25.,24.8,true,false,true,false)==2
   &&FS47FarmSite::OwedField(25.,24.8,true,true,true,false)==0&&FS47FarmSite::OwedField(25.,24.8,true,false,false,false)==0&&FS47FarmSite::OwedField(25.,24.8,true,false,true,true)==0
   &&FS47FarmSite::OwedField(25.,24.8,false,false,true,false)==0&&FS47FarmSite::OwedField(25.,-1,true,false,true,false)==0&&FS47FarmSite::OwedField(29.2,24.8,true,false,true,false)==0
   &&FS47FarmSite::OwedTakesSlot(1)&&FS47FarmSite::OwedTakesSlot(2)&&!FS47FarmSite::OwedTakesSlot(0)
   &&FS47FreeformSession::AwayCacheFresh(10.1,10.,true,true,.5)&&!FS47FreeformSession::AwayCacheFresh(10.3,10.,true,true,.5)&&!FS47FreeformSession::AwayCacheFresh(10.1,10.,false,true,.5)
   &&!FS47FreeformSession::AwayCacheFresh(10.1,10.,true,false,.5)&&!FS47FreeformSession::AwayCacheFresh(10.1,10.,true,true,3.)&&!FS47FreeformSession::AwayCacheFresh(10.1,-1,true,true,0.);
  int32 Owed=0,OwedEarly=0,SaroEarly=0;
  for(int32 OweSeed=1;OweSeed<=200;++OweSeed)for(int32 OweNight:{6,7})
  {
   const double Start=FS47NightRhythm::StartHour(OweSeed,OweNight);
   const double Here=FS47Rhythm::DangerSlotHour(OweSeed,OweNight,0.f,Start,false,1.f),Out=FS47Rhythm::DangerSlotHour(OweSeed,OweNight,0.f,S47NightTiers::AwayStartHour(Start,OweNight)-24.,false,1.f,FMath::Min(26.,S47NightTiers::AwayFullHour(OweNight)));
   if(Here<=0||Out<=0)continue;
   ++Owed;OwedEarly+=Out>=S47NightTiers::AwayFullHour(OweNight)-1e-9&&Out<26.?1:0;SaroEarly+=Here<26.?1:0;
  }
  Check(bOwe&&Owed==400&&OwedEarly>0&&SaroEarly==0,FString::Printf(TEXT("LOOP-R13A: the owed danger out on foot waits for its county hour and comes then (%d of %d owed slots before two out there, never before midnight; at SARO none before two)"),OwedEarly,Owed));
  }
 }
 {
  FS47Happenings SH(nullptr);SH.Begin(nullptr);
  FString WhyPlay,WhyMiss;
  const bool bNoPlay=SH.DevSpinePlayLead(WhyPlay);
  const bool bNoMiss=SH.DevSpineTriggerMiss(WhyMiss);
  Check(SH.SpineStatusLine()==TEXT("SPINE     no active session")&&!bNoPlay&&!bNoMiss&&!WhyPlay.IsEmpty()&&!WhyMiss.IsEmpty(),
   TEXT("SPINE: SpineStatusLine and DevSpine helpers handle inactive session cleanly"));
 }
 return OK;
}

// CLOSE-ENCOUNTERS-20261118 (CE-5, S47CloseEncounter.h): the flashlight (or, SPOTLIGHT-CE5-20261118, the truck spotlight aimed from the cab)
// flashed at lights hanging over a place (the lights over the dishes,
// a landing coming down, seen): two to six flashes, then a pause (SignalGap), are the player's pattern. Asked of the session once (its
// once a night, its hours); when they answer, the lights blink the same count back, dark and bright, then burn on as before.
bool FS47Happenings::LightsSignal(FString* Place) const
{
 const FProp* Lander=FindProp(TEXT("lander"));
 if(!((Now.Id==TEXT("dish_lights")||Now.Id==TEXT("landing"))&&Now.bSeen&&Lander&&Lander->bShown))return false;
 if(Place)*Place=Now.Title.IsEmpty()?FString(TEXT("the lights")):Now.Title;
 return true;
}
void FS47Happenings::StepSignal()
{
 if(!M||!M->Freeform)return;
 FProp* Lander=FindProp(TEXT("lander"));
 if(SignalBack>0)
 {
  if(!Lander||!Lander->bShown){SignalBack=0;return;}
  if(M->T>=SignalNext)
  {
   const bool bDark=SignalBack%2==0;
   PropLamps(*Lander,bDark?.06f:1.45f);
   --SignalBack;SignalNext=M->T+(bDark?.45:.35);
   if(SignalBack==0)PropLamps(*Lander,1.f);
  }
  return;
 }
 // SPOTLIGHT-CE5-20261118: or the truck's hand spotlight, shining from the cab and pointed roughly at the lights (S47CloseEncounter::SpotAims)
 // HEADLIGHT-BLINK-20261122: or the headlights blinked from the cab, the truck pointed at them (FS47Truck::Blink, s47.truck.Blink)
 const FS47Truck* Driven=M->World&&M->World->bDriving?M->World->CabTruck():nullptr;
 if(const int32 Flashes=S47CloseEncounter::SignalStep(Signal,M->Night&&M->Night->Flashlight&&M->Night->Flashlight->bOn,M->Freeform->TruckLamp.Get(),Now.At,LightsSignal(),M->T,S47CloseEncounter::HeadBlinkOf(Driven,Now.At)))
  if(M->Freeform->AnswerLights(Flashes,Now.Title.IsEmpty()?FString(TEXT("the lights")):Now.Title)){SignalBack=Flashes*2;SignalNext=M->T+1.2;}
}

// ---------------------------------------------------------------- LOOP-DIRECTION-20261120
FS47Happenings::EWarnFollow FS47Happenings::WarnFollowStep(bool bPending,bool bCame,double H,double EvAt)
{
 if(!bPending)return EWarnFollow::None;
 if(bCame||H>=FloorUntil||!FMath::IsFinite(H))return EWarnFollow::Done;
 return H>=EvAt+WarnFollowGraceH?EWarnFollow::Force:EWarnFollow::Wait;
}
const TArray<FString>& FS47Happenings::WarnFollowFallbacks()
{
 // calm, and each seen or heard where the player is (S47HapFloor::Fits): the figure on the rise (on foot, or from SARO's windows),
 // the lights over the dishes (at SARO), the dogs, the rabbits, the cattle in a ring (on foot), the array's burst (in the building)
 static const TArray<FString> Ids={TEXT("horizon_figure"),TEXT("dish_lights"),TEXT("dogs_hush"),TEXT("animals_flee"),TEXT("cattle_ring"),TEXT("array_burst")};
 return Ids;
}
void FS47Happenings::StepWarnFollow(double Clock)
{
 if(WarnFollowEvent.IsEmpty()||!M||!M->Freeform)return;
 auto* F=M->Freeform.Get();
 const int32 Night=FS47FreeformSession::NightOf(Clock);
 if(Night!=WarnFollowNight){WarnFollowEvent.Reset();return;}
 const int32* Last=LastDays.Find(WarnFollowEvent);
 const bool bCame=(Last&&*Last==F->Day())||Now.Id==WarnFollowEvent;
 const EWarnFollow Step=WarnFollowStep(true,bCame,HourOfNight(Clock),WarnFollowAt);
 if(Step==EWarnFollow::Done)
 {
  UE_LOG(LogS47Happen,Display,TEXT("S47: forewarning of %s %s"),*WarnFollowEvent,bCame?TEXT("kept: it came"):TEXT("not kept: the night is over"));
  WarnFollowEvent.Reset();return;
 }
 if(Step!=EWarnFollow::Force||Paced<WarnFollowTry||!Now.Id.IsEmpty())return;
 WarnFollowTry=Paced+20;
 // the event itself, loosened as the floor's are; else the first calm thing that will start where the player is
 TArray<FString> Try={WarnFollowEvent};
 for(const FString& Id:WarnFollowFallbacks())if(Id!=WarnFollowEvent)Try.Add(Id);
 TArray<FString> Why;
 for(const FString& Id:Try)
 {
  if(Id!=WarnFollowEvent&&LastDays.FindRef(Id)==F->Day())continue;
  FString No;
  bFloorTry=true;const bool bWent=StartEvent(Id,FString(),false,No);bFloorTry=false;
  if(bWent)
  {
   UE_LOG(LogS47Happen,Display,TEXT("S47: forewarning of %s kept by %s at %s"),*WarnFollowEvent,*Id,*S47Hap::ClockText(Clock));
   WarnFollowEvent.Reset();return;
  }
  Why.Add(Id+TEXT(": ")+No);
 }
 UE_LOG(LogS47Happen,Verbose,TEXT("S47: forewarning of %s waits for something to follow (%s)"),*WarnFollowEvent,*FString::Join(Why,TEXT("; ")));
}
TArray<FString> FS47Happenings::FloorIds()
{
 TArray<FString> Out;
 for(const S47HapFloor::FFit& Fit:S47HapFloor::Fits)Out.AddUnique(Fit.Id);
 for(const S47HapFloor::FFit& Fit:S47HapFloor::DangerFits)Out.AddUnique(Fit.Id);
 for(int32 I=0;I<UneaseCount();++I)Out.AddUnique(UneaseId(I));
 return Out;
}
void FS47Happenings::FloorTraceWords(const FString& Id,const FString& Title,const FString& Where,const FString& Clock,FString& Line,FString& Wake,FString& Label)
{
 // What it was, as the player met it: the wake's sentence, the record's clause and the map's word. Where: "at the Alderete farm,
 // 1.2 miles north-east of SARO" or "at SARO".
 struct FWords{const TCHAR* Id;const TCHAR* Wake;const TCHAR* Seen;const TCHAR* Label;};
 static const FWords Table[]={
  {TEXT("dogs_hush"),TEXT("The dogs at %s barked all at once, then stopped."),TEXT("every dog barked at once, then all of them stopped together"),TEXT("dogs")},
  {TEXT("animals_flee"),TEXT("Jackrabbits went past, all one way, flat out."),TEXT("jackrabbits went past all one way, flat out"),TEXT("rabbits")},
  {TEXT("phone_empty"),TEXT("A phone rang at %s, with nobody there to answer it."),TEXT("a phone rang with nobody there"),TEXT("phone")},
  {TEXT("car_dies"),TEXT("The truck's lights and radio went dead for a moment."),TEXT("the truck's lights and radio went dead for a few seconds"),TEXT("truck dead")},
  {TEXT("cb_stranded"),TEXT("A driver was calling for help on the radio, out by %s."),TEXT("a driver called for help on the radio"),TEXT("CB call")},
  {TEXT("missing_person"),TEXT("The county was on the radio, asking about a missing man."),TEXT("the county asked on the radio about a missing man"),TEXT("missing")},
  {TEXT("array_burst"),TEXT("The array's speaker burst into noise."),TEXT("the array's speaker burst into noise"),TEXT("array")},
  {TEXT("town_blackout"),TEXT("Every light in Caliche went out."),TEXT("every light in town went out"),TEXT("lights out")},
  {TEXT("horizon_figure"),TEXT("Somebody stood on the rise, a long way off."),TEXT("somebody stood on the rise, a long way off, dead still"),TEXT("figure")},
  {TEXT("cattle_ring"),TEXT("Cattle out by %s stood close in a ring."),TEXT("cattle stood close in a ring, heads all one way"),TEXT("cattle")},
  {TEXT("dish_lights"),TEXT("Lights hung over the dishes."),TEXT("lights hung low over the dishes"),TEXT("lights")},
  {TEXT("cinema_film"),TEXT("The Plaza's doors were flickering, after the last show."),TEXT("the Plaza's doors flickered after the last show"),TEXT("cinema")},
  {TEXT("room6_tv"),TEXT("The TV in room 6 at the motel was on, all snow."),TEXT("the TV in room 6 was on, all snow"),TEXT("room 6")},
  {TEXT("bay_door"),TEXT("The gas station's bay door went up, with nobody at it."),TEXT("the gas station's bay door went up"),TEXT("bay door")},
  {TEXT("mine_knock"),TEXT("Knocking came up out of the old mine."),TEXT("knocking came up out of the old mine"),TEXT("knocking")},
  {TEXT("car_light"),TEXT("A white light stood over the truck."),TEXT("a white light stood over the truck"),TEXT("light")},
  {TEXT("hitchhiker"),TEXT("A woman stood on the shoulder of the road."),TEXT("a woman stood on the shoulder"),TEXT("shoulder")},
  {TEXT("cb_echo"),TEXT("The CB opened by itself."),TEXT("the CB opened by itself"),TEXT("CB")},
  {TEXT("figure_near"),TEXT("Something was out on the open ground with you."),TEXT("something was out on the open ground"),TEXT("on foot")},
  {TEXT("school_swing"),TEXT("A swing creaked at the school, with no wind to move it."),TEXT("a swing creaked on the school playground, slow and even, with no wind"),TEXT("swing")},
  // M1-REACH-20261121 (audit gap 2): the eleven small sounds at SARO (S47FreeformDirector, S47SmallHints) leave a mark of their own: not the floor's one a night.
  {TEXT("roof_steps"),TEXT("Somebody walked across the roof, slow, and stopped."),TEXT("somebody walked across the roof, slow, and stopped"),TEXT("roof")},
  {TEXT("fence_tap"),TEXT("Metal tapped along the yard fence, a few, moving off."),TEXT("metal tapped along the yard fence, a few, moving off"),TEXT("fence")},
  {TEXT("antenna_creak"),TEXT("An antenna creaked among the dishes."),TEXT("an antenna creaked among the dishes with hardly any wind"),TEXT("dish")},
  {TEXT("rack_click"),TEXT("The relays in the rack clicked three times."),TEXT("the relays in the rack clicked three times with nobody at it"),TEXT("rack")},
  {TEXT("printer_line"),TEXT("The printer ran two seconds by itself."),TEXT("the printer ran two seconds, a line nobody asked for"),TEXT("printer")},
  {TEXT("phone_one_ring"),TEXT("The control room phone rang once and stopped."),TEXT("the control room phone rang once and stopped"),TEXT("phone")},
  {TEXT("radio_crackle"),TEXT("The radio opened for a moment on nothing."),TEXT("the radio opened for a moment on nothing"),TEXT("radio")},
  {TEXT("service_door_open"),TEXT("The service door was standing open."),TEXT("the service door was standing open, and had been shut"),TEXT("door")},
  {TEXT("night_hush"),TEXT("The crickets stopped, all at once."),TEXT("the crickets stopped, half a minute of nothing, then came back"),TEXT("hush")},
  {TEXT("roof_tick"),TEXT("The roof ticked overhead."),TEXT("the roof ticked overhead, tin or timber, with nothing up there"),TEXT("roof tick")},
  {TEXT("empty_car"),TEXT("A car stood empty in the yard."),TEXT("a car stood empty and nobody was near it"),TEXT("empty car")},
 };
 const FString Who=Title.IsEmpty()?FString(TEXT("the place")):Title;
 for(const FWords& W:Table)if(Id==W.Id)
 {
  const FString WakeFmt=W.Wake;
  Wake=WakeFmt.Contains(TEXT("%s"))?WakeFmt.Replace(TEXT("%s"),*Who):WakeFmt;
  Line=FString::Printf(TEXT("At %s, %s: %s. Pencilled on the field map."),*Clock,*Where,W.Seen);
  Label=FString::Printf(TEXT("%s %s"),W.Label,*Clock);
  return;
 }
 // a piece of unease: its own title ("Three knocks on the door")
 for(int32 I=0;I<UneaseCount();++I)if(Id==UneaseId(I))
 {
  FString T=UneaseTitle(I);
  Wake=T+TEXT(".");
  Line=FString::Printf(TEXT("At %s, %s: %s. Nothing else. Pencilled on the field map."),*Clock,*Where,*(T.Left(1).ToLower()+T.Mid(1)));
  FString Short=T.Left(1).ToLower()+T.Mid(1);if(Short.Len()>18){const int32 Sp=Short.Left(18).Find(TEXT(" "),ESearchCase::CaseSensitive,ESearchDir::FromEnd);Short=Short.Left(Sp>4?Sp:18);}
  Label=Short+TEXT(" ")+Clock;
  return;
 }
 Wake=TEXT("Something outside.");
 Line=FString::Printf(TEXT("At %s, %s: something I could not make out. Pencilled on the field map."),*Clock,*Where);
 Label=TEXT("? ")+Clock;
}
void FS47Happenings::LeaveFloorTrace(const FString& Id)
{
 if(!M||!M->Freeform||!FS47FreeformSession::DirectionOn())return;
 auto* F=M->Freeform.Get();
 FString Title;double X=0,Z=0;bool bPlace=false;
 // where it is: its event place, else where it was set, else where the player is (the unease is at the player)
 if(Now.Id==Id&&!Now.Place.IsEmpty()&&F->EventPlaces)if(const FS47EventPlace* P=F->EventPlaces->Find(Now.Place)){Title=P->Title;X=P->X;Z=P->Z;bPlace=true;}
 if(!bPlace&&Now.Id==Id&&!Now.At.IsNearlyZero()&&RoadOfWorld(Now.At,X,Z)){bPlace=true;Title=Now.Title;}
 if(!bPlace&&PlayerRoad(X,Z))
 {
  bPlace=true;
  if(M->Web&&M->Web->Area()==TEXT("saro")&&S47OpenLand::InSaroCore(X,Z))Title=TEXT("SARO");
  else if(F->EventPlaces)if(const FS47EventPlace* P=F->EventPlaces->NearestTo(FVector2D(X,Z),350))Title=P->Title;
 }
 if(Title.IsEmpty())Title=M->Web&&M->Web->Area()==TEXT("saro")?FString(TEXT("SARO")):FString(TEXT("out on the land"));
 F->FloorTrace(Id,Title,bPlace,X,Z);
}
