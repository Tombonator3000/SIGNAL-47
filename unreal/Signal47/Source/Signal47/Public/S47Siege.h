#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47EarlyJN.h"

// SCEN-SIEGE-20261122 (ALIEN_SCENARIOS_20261121, scenario L «Beleiringen ved Baca»; DECISIONS, Tom 21 November: J to N after night 30,
// the player unarmed in L and the shots only Baca's sound). Small eared figures (Tom's static Tripo figure, the prop glimpse_kelly, and a
// second body of the same mesh) lay siege to the player's shelter at the old Baca place under the east rim (the seed's place: Baca's in
// most games, else the trailer past the cook's house in town, or the line shack), nights 34 to 45, 22:00 to 04:00. A random site visit on
// the frame of the Shadow Man's (S47ShadowMan.h): pure here, drawn and kept by FS47Happenings (S47SiegePlay.cpp). The shelter is the
// truck standing in front of the place («eller i bilen foran»: the Baca house is a temporary box with no inside, ALIEN_SCENARIOS' risk
// note), or at the line shack its one room (two doors and a window, the building rule). What the player meets, in order:
//   1 forewarning  the evening before, Baca on the CB (or Dale passing it on): a light «came down behind the barn». The next evening again,
//                  with more words (a hen plucked bare on the back, the kitchen window's sill moved from inside). That night from 21:00
//                  a low warm light lies in the far corner of the field with nothing making it; by day and evening a dead hen by the
//                  trough, the feathers gone from her back. Near the place in the siege's hours something scrapes on the roof, and the
//                  dog yelps once and goes under the house.
//   2 the siege    the player in the shelter for SettleSeconds: it begins (the night's dangerous meeting, counted). The figures come one at
//                  a time to an opening the player is not looking at (the cab's two side windows, over the hood, behind the tailgate; the
//                  shack's window, its doorway and its back door; at Baca's also the edge of his roof). Looked at, a figure does not
//                  move. Looked away from after it was seen (SwapSeconds), it is at another opening: the window-change rule. Unseen for
//                  RestlessSeconds it moves on anyway, round the shelter; it taps on the glass where it stands. Baca's shotgun goes off
//                  from his door now and then: the one on his roof goes over and floats down to the ground, the one at the truck rocks
//                  and stands again. Nothing falls. In the last half hour before the light (EdgeFrom) everything comes sooner.
//   3 the choices  shutters: an opening shut (the shack's window boarded, its doors pulled to or barred) is left at once for another; all
//                  shut for SealedSeconds and they go (the roof only). Lights out (the lamp, the truck's lights) and still for
//                  StillSeconds: they go by; but a light in another room (Baca's kitchen lamp, the truck idling with its lights on while
//                  the player is in the shack) draws them to it. Stay till 04:00: they are gone; the night is over (its danger spent).
//                  Out and to the truck (the shack's back door): out alone on foot near the place, OutSeconds (sooner with the truck
//                  idling: it stirs them) and FS47Taken's gate is asked: the small ones' terms, 35 to 70 minutes, waking on the porch. A
//                  photograph with the figure lit (the flash, or the truck's lights on the one over the hood): SHAPE, but the one seen
//                  is lit up and another comes (Count, to MostCount). Driven off: it is over, and at Baca's he is left to them.
//   4 the after    the night's records (siege_call_d, siege_glow_d, siege_hen_d, siege_dogs_d, siege_window_d, siege_shot_d,
//                  siege_shape_d, siege_tape_d, siege_end_d, siege_prints_d, siege_hood_d), the small prints under every opening they
//                  stood at until the next evening, claw marks in the dust of the hood, Baca's word the next evening; left alone, Baca is
//                  gone some days (FS47Visitors::VanishBaca: his door stands open). The photograph is the camera's own claim.
// Its finds are night records, and (SCEN-DOSSIER-JN-20261122) the dossier's own kind for them, the small ones at the siege
// (S47Dossier::EKind::Siege: the glass and the photograph SHAPE, the roof TAPE, the prints GROUND, the dog ANIMALS; strange.siege on film).
// It never breaks the month's rules: never before night 34; the figures come only in the full tier where the player is and when near
// contact may (S47NightTiers), the siege is the night's dangerous meeting and needs the night's count to have room, a taking only through
// FS47Taken::Gate and only with the player out alone. s47.scen.Siege (1): 0 nothing of it, as before. -S47SiegeTest (S47SiegeTest.cpp).
// SCEN-JN-EARLY-20261122 (Tom 22 November, s47.scen.EarlyJN 1): also two or three of week four's nights (22 to 30), the seed's, shared with
// N's and never where one of A to I is (at the trailer in town: never on the feed store's or the Plaza's nights, S47EarlyJN.h); Baca's two
// calls the evening before the first of them and the evening of it; at most EarlyMostMet siege met there (MetEarly, apart from the MostMet
// after the month). After night 30 as before: its calls again on 34 or 35 and the evening after, MostMet sieges of its own.
class SIGNAL47_API FS47Siege
{
public:
 static constexpr int32 FirstNight=34,LastNight=45;
 static constexpr double FromHour=22.,UntilHour=28.,EdgeFrom=27.5;   // night hours (FS47Happenings::NightHour: 24 is midnight)
 static constexpr double GlowFrom=21.,CallFrom=19.5,CallUntil=23.75; // the warm light from 21:00; the calls in the evening
 static constexpr double HenFrom=8.,NightEnd=29.5;
 static constexpr float NightShare=.3f;                             // of the nights after the first, about this many are a siege's
 static constexpr int32 MostMet=2;                                  // at most this many sieges met in a game (after the month)
 static constexpr int32 EarlyMostMet=1;                             // SCEN-JN-EARLY-20261122: and at most this many in week four
 static constexpr int32 MostOpen=5,RoofSlot=4;                     // four openings of the shelter, and the edge of Baca's roof
 static constexpr int32 MostShown=2,MostCount=4;                   // two bodies drawn at once; at most four in the group
 static constexpr double OmenM=170,ShelterM=45,LeaveM=420,OutM=70;  // metres from the place
 static constexpr double SettleSeconds=6,ComeSeconds=8,SwapSeconds=1.2,RestlessSeconds=11,StaySeconds=16;
 static constexpr double StillSeconds=7,SealedSeconds=35,OutSeconds=9,IdleStir=1.5;
 static constexpr double ScrapeEvery=6.5,TapEvery=3.4,ShotEvery=26,ShotFirst=9,TapeSeconds=3,FloatSeconds=2.4;
 // SCEN-SNEAK-20261201 (s47.scen.Sneak): a body crouched with the lamp off (FIn::SeenK) they lose sooner and find later: in the room,
 // lights out and still, they go by after PassAfter (StillSeconds by its share, never under PassShareMin of it so the
 // wait stays tense: 5.6 s, not 7); out alone, the one that comes takes
 // OutAfter to reach the player (OutSeconds over its share: 15 s, not 9), time to creep to the truck. A share of 1: as before, to the bit.
 static constexpr double PassShareMin=.8;
 static double PassAfter(double SeenK);
 static double OutAfter(double SeenK);
 static constexpr double EdgePace=.55;                             // in the last half hour things come this much sooner
 static const TCHAR* const Places[3];
 static bool Enabled(); // s47.scen.Siege
 static FString PlaceFor(int32 Seed);
 static bool HasBaca(const FString& PlaceId){return PlaceId==TEXT("baca");}
 // The evening of Baca's first call (34 or 35, the seed's); the first siege is the night after, others the seed's (NightShare).
 static int32 CallNight(int32 Seed);
 static int32 FirstSiege(int32 Seed){return CallNight(Seed)+1;}
 // SCEN-JN-EARLY-20261122: with s47.scen.EarlyJN the seed's few nights of week four as well (bEarly: either mode, for the self-test); the
 // evening before the first of them Baca's first call (EarlyCall, 0: none this game or the cvar off).
 static bool SiegeNight(int32 Seed,int32 Night,int32 ForcedNight=0){return SiegeNight(Seed,Night,ForcedNight,S47EarlyJN::Early());}
 static bool SiegeNight(int32 Seed,int32 Night,int32 ForcedNight,bool bEarly);
 static int32 EarlyCall(int32 Seed);
 // The nights the world looks at it at all: from the first call evening to the morning after the last night (each window).
 static bool Season(int32 Night);
 // How many begin: two or three, by the seed and the night.
 static int32 GroupFor(int32 Seed,int32 Night);
 static bool HourOpen(double H){return H>=FromHour&&H<UntilHour;}
 static bool Edge(double H){return H>=EdgeFrom&&H<UntilHour;}
 static double Pace(double H){return Edge(H)?EdgePace:1.;}
 // The opening a figure goes to next: free (nobody there), open, there, not the one it leaves, not looked at when one that is not can
 // be had; the order the seed's turn (Turn). -1: none.
 static int32 PickOpening(uint32 OpenMask,uint32 TakenMask,int32 Looked,int32 Leave,int32 Turn);

 enum class EShelter : uint8 { None, Cab, Room };
 enum class EPhase : uint8 { Off, Waiting, Signs, Omen, Siege, Edge, After, Done };
 static const TCHAR* PhaseName(EPhase P);
 enum class EEnd : uint8 { None, Dawn, Passed, Lured, Sealed, Left, Taken, Scared };
 static const TCHAR* EndName(EEnd E);
 struct FIn
 {
  int32 Seed=0,Night=0;double Hour=0;
  bool bLive=false;                 // the night's rules are live (a real game, or the test), not the first shift
  bool bForced=false;               // the test's or F10's night: a siege's whatever the draw
  bool bBaca=false;                 // the place is Baca's (his shotgun, his roof, his kitchen lamp)
  double PlaceM=1e9;                // road metres from the player (or the truck being driven) to the place
  EShelter Shelter=EShelter::None;  // where the player is now
  bool bOnFoot=false;               // on foot (not in the truck)
  uint32 OpenMask=0;                // the shelter's openings that are there and open (bit per opening; RoofSlot at Baca's)
  uint32 SeeMask=0;                 // the ones that can be looked at from inside (the cab's tailgate cannot)
  int32 Looked=-1;                  // the opening the player looks at now (-1 none)
  bool bLit=false;                  // a light of the player's is on (the lamp, the truck's lights, the shack's lantern)
  bool bStill=false;                // the player keeps still now (no step, the view not turning)
  bool bLure=false;                 // a light in another room: Baca's kitchen lamp, the truck idling lit near the shack
  bool bIdleLure=false;             // the truck idling near the place while the player is out of it
  int32 FlashOf=-1;                 // a photograph just now with this figure (slot) lit in its frame
  bool bRecording=false;            // the field recorder running
  bool bMayNear=false;              // the tiers and the near-contact rule allow near contact here and now
  bool bDangerOk=false;             // the night's danger count has room
  bool bTakeOk=false;               // FS47Taken::Gate lets a taking begin now (asked only when wanted)
  bool bGroundFree=true;            // nothing else holds the ground
  double SeenK=1;                   // SCEN-SNEAK-20261201: how plainly they make out the body on foot (S47Sneak::ScenSeen; 1 in the cab, standing, lit, or s47.scen.Sneak 0)
 };
 struct FOut
 {
  int32 Up[MostShown]={-1,-1};      // the opening each drawn figure stands at (-1: not drawn)
  bool bCame[MostShown]={false,false}; // it came to that opening this step
  bool bBegin=false;                // once: the siege begins (the night's dangerous meeting)
  bool bGlow=false,bHen=false;      // the warm light lies in the field; the hen lies by the trough
  bool bDogs=false;                 // once a night: the dog yelps and goes under the house
  bool bScrape=false;               // something scrapes on the roof now
  int32 Tap=-1;                     // a tap on the glass at this opening now
  bool bSeen=false;                 // once a siege: a figure first seen at an opening (SeenAt: which)
  int32 SeenAt=-1;
  bool bSwap=false;int32 SwapFrom=-1,SwapTo=-1; // a figure looked away from is at another opening
  bool bShot=false;                 // Baca's shotgun goes off (ShotAt: the slot it is at; Float: that one floats down)
  int32 ShotAt=-1;bool bFloat=false;
  bool bShape=false;                // once a night: the photograph with one lit (SHAPE)
  bool bMore=false;                 // the one lit by it is lit up, and another comes
  bool bLuredNow=false;             // they go to the other light
  bool bTake=false;                 // once: out alone, the taking is asked of the world (FS47Taken::TakeNow, after the gate)
  double OutNear=0;                 // out alone: how near the one that comes for the player is, 0 (not yet) to 1 (there)
  bool bTape=false;                 // once a night: it is on the tape
  bool bPrints=false;               // the prints where they stood (from the end until the next evening)
  EEnd End=EEnd::None;              // once: how it ended
 };
 FOut Step(double Dt,const FIn& In);
 // Tonight a siege's night still to be had (s47.scen.Siege on, the rules live, nights 34 to 45): the forced one, or the seed's while fewer
 // than MostMet were met (or the one begun tonight). Step's own gate; the world asks it too (Baca's kitchen lamp, the begin's questions).
 // (SCEN-JN-EARLY-20261122: in week four, with s47.scen.EarlyJN, the seed's few nights while fewer than EarlyMostMet were met there.)
 bool OpenFor(const FIn& In) const;
 // The calls: due on the evening of CallNight (1) and the next (2), until heard; heard by the world (Tip).
 int32 CallDue(int32 Seed,int32 Night,double Hour,int32 ForcedNight=0) const;
 void CallHeard(int32 Which,int32 Night){if(Which==1)Call1=Night;else if(Which==2)Call2=Night;}
 // The world found the hen, saw the warm light, kept the prints, saw the hood's marks (once a night each).
 void Found(const TCHAR* What,int32 Night);
 bool Has(const TCHAR* What,int32 Night) const;
 EPhase Phase() const{return P;}
 bool On() const{return BeganNight>0&&BeganNight==StepNight&&EndNight!=StepNight;}
 bool Holds() const{return On()&&Enabled();}  // nothing else starts on top of it (s47.scen.Siege 0: it holds nothing)
 int32 Began() const{return BeganNight;}
 int32 Ended() const{return EndNight;}
 EEnd How() const{return EndHow;}
 // The world could not take the player after all (FS47Taken::TakeNow refused): it ended as a scare, nothing taken.
 void Untook(){if(EndHow==EEnd::Taken)EndHow=EEnd::Scared;}
 int32 Count() const{return Group;}
 int32 Met() const{return MetCount;}
 int32 MetEarly() const{return MetWeek4;} // SCEN-JN-EARLY-20261122: the sieges met in week four
 int32 Swaps() const{return SwapCount;}
 int32 Comes() const{return ComeCount;}
 int32 UpAt(int32 Slot) const{return Slot>=0&&Slot<MostShown?SlotAt[Slot]:-1;}
 int32 Shown() const{int32 N=0;for(int32 S=0;S<MostShown;++S)N+=SlotAt[S]>=0;return N;}
 uint32 UsedMask() const{return UsedBits;}  // the openings a figure stood at this siege (the prints)
 int32 Call(int32 Which) const{return Which==1?Call1:Call2;}
 double StillFor() const{return StillT;}
 double OutFor() const{return OutT;}
 int32 SeenNight() const{return SeenN;}
 int32 ShapeNight() const{return ShapeN;}
 int32 ShotNight() const{return ShotN;}
 S47J::FObj Save() const;
 void Load(const S47J::FObj& O);
 void Reset(){*this=FS47Siege();}
 // Where a figure stood at an opening this siege (road-local, the world's: the prints are laid there, kept across a Continue).
 void StoodAt(int32 Opening,double X,double Z);
 bool StoodPoint(int32 Opening,FVector2D& Out) const;
 // A figure shot off Baca's roof floats down: 0 (on the edge) to 1 (on the ground); -1 when it is not floating.
 double Floating(int32 Slot) const;
 // The words (no kind named, nothing explained, the clock as "23:05"). Every one passes Plain().
 static FString PlaceWords(const FString& PlaceId);
 static FString OpeningWords(EShelter Where,int32 Opening);
 static FString CallLine(const FString& PlaceId,int32 Which);
 static FString CallPassed(const FString& PlaceId,int32 Which);
 static FString GlowRecord(const FString& PlaceId,const FString& Clock);
 static FString HenRecord(const FString& Clock);
 static FString DogsRecord(const FString& PlaceId,const FString& Clock);
 static FString WindowRecord(const FString& PlaceId,EShelter Where,int32 Opening,const FString& Clock);
 static FString SwapRecord(EShelter Where,int32 To,const FString& Clock);
 static FString ShotRecord(const FString& Clock,bool bFloat);
 static FString ShapeRecord(const FString& Clock,bool bMore);
 static FString TapeRecord(const FString& PlaceId,const FString& Clock);
 static FString EndRecord(const FString& PlaceId,EEnd EndedHow,int32 Many,const FString& Clock);
 static FString PrintsRecord(const FString& PlaceId,EShelter Where);
 static FString HoodRecord();
 static FString BacaAfter(EEnd EndedHow);
 static bool Plain(const FString& Text);
 static bool SelfTest(TArray<FString>& Lines);
private:
 EPhase P=EPhase::Off;
 int32 StepNight=0,Call1=0,Call2=0,BeganNight=0,EndNight=0,MetCount=0,MetWeek4=0,SeenN=0,ShapeN=0,ShotN=0,TapedN=0,DogsN=0,GlowN=0,HenN=0,PrintsN=0,HoodN=0;
 EEnd EndHow=EEnd::None;
 int32 Group=0,ComeCount=0,SwapCount=0,TurnAt=0;
 int32 SlotAt[MostShown]={-1,-1};
 bool SlotSeen[MostShown]={false,false};
 double SlotUnseen[MostShown]={0,0},SlotWatched[MostShown]={0,0},SlotTap[MostShown]={0,0},SlotFloat[MostShown]={0,0};
 double ShelterT=0,ComeT=0,StillT=0,SealedT=0,OutT=0,ScrapeT=0,ShotT=0,TapeT=0,SoundT=0;
 uint32 UsedBits=0;
 FVector2D StoodXZ[MostOpen];
 void Finish(FOut& O,EEnd EndedHow,int32 InNight);
 void ClearNight();
};
