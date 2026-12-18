#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Obj.h"
class US47Main;
class AS47Web;
class USpotLightComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class FS47AudioNode;
class FS47DriveController;

// Freeform only: what the station can get hold of as it goes on (Tom, 7 November). Each stands at OPS with its price and what it
// waits for, is saved by name, and an older save simply has none. Prices are low against $60 a day, on purpose.
// M7 (Tom, 9 November): what is bought opens the land, not only comfort, and the prices step up: the early ones in week 1, the truck's
// upgrades and the better field gear from week 2 (day 8), the dear ones from week 3 (day 15). Week is the first week it can be had.
struct FS47KitOffer
{
 const TCHAR* Id;const TCHAR* Title;int32 Price;const TCHAR* Waits;const TCHAR* What;int32 Week=1;
};
struct SIGNAL47_API FS47Openings
{
 // ECON-FOLLOW-20261122 (S47EconFollow.h): the list as it stands, the work lights and the winch on it only while their switches are on
 // (DefsFor: as it would stand for those switches); Def finds every offer there is, so that a save keeps one bought with its switch off.
 static const TArray<FS47KitOffer>& Defs();
 static const TArray<FS47KitOffer>& DefsFor(bool bWinch,bool bWorkLights);
 static const FS47KitOffer* Def(const FString& Id);
 static const TCHAR* WhatOf(const FS47KitOffer& O); // PHOTO-OWN-20261120
 // The first day it can be had at all (Week's first day).
 static int32 FirstDay(const FString& Id);
 // LOOP-WEEK1-20261120: FirstDay with s47.loop.Week1 as given (the lamps and the field recorder from day 4 when on), and what an offer
 // waits for in words (WaitsOf: the switch as it stands; FS47FreeformSession::KitWaits says it).
 static int32 FirstDayFor(const FString& Id,bool bWeek1);
 static const TCHAR* WaitsFor(const FS47KitOffer& O,bool bWeek1);
 static const TCHAR* WaitsOf(const FS47KitOffer& O);
 // D45-20261110 (Tom: the stores list sorted better): what it is for, as OPS SUPPLIES tags it: TRUCK, FIELD or STATION.
 static const TCHAR* Kind(const FString& Id);
 // TOWN-SHOPS-20261114 (Tom: OPS issues only the station's own spare parts; personal field gear no longer comes from OPS): the
 // operator's own field gear (the magnetometer, the fast film and lens, the better recorder, the image intensifier) is a special order
 // from the Western Surplus catalog (FS47Mail), with its wait, at the same gates. OPS shows it, and sells it only where there is no post.
 static bool ByMail(const FString& Id);
 // CAMERA-UPGRADES-20261116: sold over a counter in Caliche (the flash, at the gas station's film counter), never at OPS.
 static bool InTown(const FString& Id);
 // The field camera's upgrades (S47CameraKit.h): outside the month's money model.
 static bool CameraKit(const FString& Id);
 // FLASHLIGHT-20261124 (S47Flashlight.h): the six-volt hand lamp and its pack's parts, and whether they stand on the list (s47.light.Flashlight)
 static bool HandLamp(const FString& Id);
 static bool HandLampsListed();
 static bool SelfTest(TArray<FString>& Lines);
};

// The spotlight on the truck's roof. It shows what is out there, and it shows the truck. F in the cab.
class FS47TruckLamp
{
public:
 explicit FS47TruckLamp(US47Main* Main):M(Main){}
 void Stop();
 void Step(double Dt);
 bool Toggle();
 bool On() const{return bOn;}
 // SPOTLIGHT-CE5-20261118: lit now (owned, on, on the truck being driven, its engine running), and pointed roughly at At (the Three
 // world, S47CloseEncounter::SpotAims): the light signal at their lights counts it (FS47Happenings::StepSignal).
 bool Shining() const;
 bool Aims(const FVector& At) const;
 // Each F that switched it (on or off): the light signal counts a flash only on one (S47CloseEncounter::FSignalCount::Track), never
 // when it comes back lit by itself (the engine started again after a stall, the cab entered again with it left on).
 int32 Switches() const{return Toggles;}
 bool LitTonight(int32 Night) const{return LitNight==Night;}
 // The self-test's truck (S47CloseEncounter::SelfTest): the cab, the kit and the driving without a game.
 struct FTestTruck{const FS47DriveController* Cab=nullptr;bool bKit=false,bDriving=false;};
 const FTestTruck* TestTruck=nullptr;
private:
 bool Kit() const;
 bool Driven() const;
 const FS47DriveController* Cab() const;
 int32 Toggles=0;
 US47Main* M=nullptr;
 TWeakObjectPtr<USpotLightComponent> Lamp;
 TWeakObjectPtr<AS47Web> Scene;
 bool bOn=false;
 int32 LitNight=0;
};

// Security lights and a klaxon in the yard. Goes off at what comes near the station; what comes near can put it out, and then it
// wants a fuse at its box. It tells the player something is there. It stops nothing.
//
// C4A-SECURITY-LIGHTS-20261122 (master plan C4a; DECISIONS, Tom's progression: «sikkerhetslys og alarm på SARO»). With
// s47.saro.SecurityLights 1 (the default) the same $60 purchase is:
//   the floods   five twin-lamp floodlights high on SARO's walls (the control room's east wall by the service door and its north wall
//                over the window band, the photo lab's west and south faces, the annex's east face over the generator's pocket), each
//                on its own motion sensor and photocell. After dark whatever moves in a head's throw (a figure, a visit's body, the
//                player on foot or in the truck) gets a relay's clack at that head and, a beat later, a hard white light with real
//                shadows, held FloodHold seconds after the last movement, then a click and dark. The clack is on the outdoor bus
//                (S47IndoorAudio): not heard indoors. The floods show that something came; never what it is.
//   the horn     the alarm's own two tones (the old horn's), now from a horn over the control room's service door inside, placed:
//                heard through the building, full within BellRef m. It sounds for what comes within Reach of the station, as before,
//                never for the player. Outdoor sounds stay outdoors; the horn is how the yard is heard inside.
//   the cost     light carries. From night DrawFrom (week 2: week 1 has no danger) each time the yard lights up from dark adds
//                FloodDraw to FS47Attention's one number (at most DrawsPerNight a night), and a player standing in a lit throw is seen
//                as far as a full moon shows (SightWith: S47Weather::SightMoonMost) by the small ones and by a visit's body. The
//                sensors see the yard only, and the light falls only there: walking about inside SARO's buildings trips no head,
//                and nobody indoors counts as floodlit (InYard).
//   the switch   E at the alarm box switches the floods off and on (saved "floodsOff"; an older save has them on); the horn stays
//                armed. Dead, the box wants a fuse as before, and the floods are out with the horn.
// s47.saro.SecurityLights 0: as before (three warm lamps while it sounds, the horn a beep heard everywhere, the box only mends).
class FS47YardAlarm
{
public:
 explicit FS47YardAlarm(US47Main* Main):M(Main){}
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const;
 bool Dead() const{return bDead;}
 bool Ringing() const{return RingLeft>0;}
 static constexpr double Reach=48,RingSeconds=25;
 static constexpr float KnockedOutChance=.3f;
 // Test: as if something had just come into reach, with the given draw for whether it puts the alarm out.
 void TestTrip(float Roll){TestRoll=Roll;bTestTrip=true;}
 static bool SelfTest(TArray<FString>& Lines);

 // ---- C4A-SECURITY-LIGHTS-20261122 ----
 static bool Lights(); // s47.saro.SecurityLights (default 1)
 // A flood head: its lamps' middle (three metres, SaroClip's wall table: 0.16 m out from the wall's outer face, under its top), the
 // way the wall faces, the ground point it is set at, and the wall's height.
 struct FHead{const TCHAR* Name;FVector At,Out,Aim;double WallTop;};
 static constexpr int32 HeadN=5;
 static const FHead& Head(int32 I);
 static constexpr double FloodHold=45,FloodThrow=24,FloodInner=24,FloodOuter=50,FloodReachCm=3000,SenseEvery=.2,OnDelay=.12,OnStagger=.14;
 static constexpr double FloodDraw=2,BellRef=5;
 static constexpr int32 DrawFrom=8,DrawsPerNight=4;
 // The photocell (pure): dark from 18:15 to 06:15 (S47SaroYardReadable's dusk, half lit).
 static bool PhotocellDark(double Hour);
 // In head I's throw (pure): in front of its wall, within FloodThrow, inside nine tenths of its outer cone, and out in the yard
 // (InYard): what moves or stands indoors is neither sensed nor lit, though a cone runs on through a building.
 static bool InThrow(int32 I,const FVector& At);
 // Out under the sky at SARO (pure): not inside the control room, the annex, the photo lab or the east wing (their walls' outer
 // faces, under their roofs; S47SaroClip's wall table, which the self-test holds them to).
 static bool InYard(const FVector& At);
 // What a lighting from dark adds to attention (pure): nothing before DrawFrom, nothing past DrawsPerNight tonight.
 static double DrawFor(int32 Night,int32 Draws);
 // The floods may burn at all (pure): dark, station power, the alarm alive, not switched off.
 static bool FloodsMay(bool bDark,bool bPower,bool bIsDead,bool bOff){return bDark&&bPower&&!bIsDead&&!bOff;}
 // The horn inside the control room, over the service door (three metres).
 static FVector BellAt();
 // A lit head's throw holds At (three metres).
 bool Floodlit(const FVector& At) const;
 int32 LitHeads() const;
 bool FloodsOff() const{return bFloodsOff;}
 // How far a figure sees the player standing at Feet: Sight, or a full moon's reach in a lit throw (from night DrawFrom).
 static double SightWith(const US47Main* Main,const FVector& Feet,double Sight);
private:
 US47Main* M=nullptr;
 TSharedPtr<uint8> Life;
 TWeakObjectPtr<AS47Web> Scene;
 TArray<TWeakObjectPtr<UPointLightComponent>> Lamps;
 FS47Obj Box;
 bool bBuilt=false,bDead=false,bNear=false,bTestTrip=false;
 float TestRoll=-1;
 double RingLeft=0,HornIn=0;
 bool Build();
 bool BodyNear() const;
 void Show();
 void Mend();
 // ---- C4A-SECURITY-LIGHTS-20261122 ----
 struct FFlood{TWeakObjectPtr<USpotLightComponent> Light;TWeakObjectPtr<UMaterialInstanceDynamic> Lens;double Hold=0,OnIn=-1;bool bOn=false;};
 FFlood Floods[HeadN];
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Housings;
 FS47Obj Bell;
 TSharedPtr<FS47AudioNode> BellNode;
 bool bFloodsBuilt=false,bFloodsOff=false,bPlayerSensed=false,bHousingsHidden=false;
 int32 DrawNight=0,DrawsTonight=0;
 double SenseIn=0;
 FVector PlayerSensedAt=FVector::ZeroVector; // where the player stood at the last look: a sensor sees movement, not a body standing still
 bool BuildFloods();
 bool SenseYard(bool& bOutYard,bool bMay);
 void StepFloods(double Dt,bool bMay);
 void Clack(int32 I,bool bOn) const;
 void SetFlood(int32 I,bool bOn);
 void FloodsOut();
 void Horn();
 void UseBox();
};
