#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Obj.h"
class US47Main;
class US47Audio;
class URectLightComponent;

// Manual preferences and a separately saved Freeform incident override. Supply remains upstream.
class FS47RoomLights
{
public:
 explicit FS47RoomLights(US47Main* InM) : M(InM) {}
 ~FS47RoomLights();
 void Begin(const S47J::FObj& Saved = nullptr);
 S47J::FObj Save() const;
 void Step(double Dt);
 void Stop();
 bool RoomEnabled(const FString& Room) const;
 bool Use(const FString& Id);
 int32 InputSerial() const { return ManualSerial; }
 bool ManualEnabled(const FString& Room) const;
 bool SetEventLight(const FString& Room,int32 Serial);
 bool EventLightMatches(const FString& Room,int32 Serial) const;
 bool PlayerInRoom(const FString& Room) const;
 // TOM-1127-10 (S47SaroVisited, someone was here): a room's switch put the other way while nobody saw: no click, no toast, not the
 // player's input (the serial stays; an event's light in that room is let go). False when there is no such room or nothing runs.
 bool SetQuietly(const FString& Room,bool bOn);
 // FELT-0212 slice A (s47.dread.LightsFail, S47NightOperator.h): a room's light out for a few seconds by itself: no switch moves,
 // nothing is saved and no autosave is asked (Save writes the switches as set; Begin and Stop clear it). False: no such room or nothing runs.
 bool SetDark(const FString& Room,bool bDark);
 // FELT-EVENTS-20261204: how many times SetDark has been called on this room (-1: no such room), so a caller can tell whether the
 // darkness it set is still its own before it lights the room again
 int32 DarkSerialOf(const FString& Room) const;
 bool IsDark(const FString& Room) const;
 FString Label(const FString& Id) const;
 FVector InteractionPoint(const FString& Room) const;
 FVector ApproachPoint(const FString& Room, double Distance = .85) const;
 static bool SelfTest(TArray<FString>& Lines);
private:
 US47Main* M = nullptr;
 TSharedPtr<uint8> Life = MakeShared<uint8>(0);
 bool bActive = false, bBuilt = false;
 bool Enabled[4] = { true, true, true, true };
 bool Darkened[4] = { false, false, false, false }; // FELT-0212 slice A: SetDark (transient, never saved)
 int32 DarkSerial[4] = { 0, 0, 0, 0 };              // FELT-EVENTS-20261204: SetDark calls per room
 bool SwitchOn(int32 I) const; // the switch and an event's light, as before (the lever shows it; RoomEnabled adds Darkened)
 int32 ManualSerial=0,EffectSerial=0;
 FString EffectRoom;
 void ManualInput(int32 Index);
 TArray<FS47Obj> Parts;
 FS47Obj Plates[4], Levers[4];
 // FIX-20261110: a lighted toggle, as the period's were: the lever's neon glows while the switch is off, so it is found in the dark.
 TWeakObjectPtr<class UMaterialInstanceDynamic> LeverGlow[4];
 double Retry = 0;
 bool Build();
 bool Available(int32 Index) const;
 void Apply();
 void UpdateAudio(double Dt);
 void StopAudio();
 TWeakObjectPtr<US47Audio> AudioOwner;
 TArray<TWeakObjectPtr<URectLightComponent>> AudioFixtures[4];
 double AudioScan = 0, AudioRetry = 0, AudioOffAge[4] = {0,0,0,0};
 float AudioReference[4] = {32,32,32,32};
 int32 AudioRoom = INDEX_NONE;
 bool bAudioBed = false, bAudioPowerObserved[4] = {false,false,false,false};
};
