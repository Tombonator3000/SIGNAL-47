#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Obj.h"
class US47Main;
class AS47Web;
class USpotLightComponent;
class UPointLightComponent;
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
};
