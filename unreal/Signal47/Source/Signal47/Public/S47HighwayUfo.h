#pragma once

#include "CoreMinimal.h"
#include "S47Json.h"

class US47Main;
class UStaticMeshComponent;
class UPrimitiveComponent;

// Unreal addition: a bounded encounter on the existing highway. Its own route
// never drives, stalls, relocates or captures the player's vehicle.
class SIGNAL47_API FS47HighwayUfo
{
public:
 explicit FS47HighwayUfo(US47Main* Main);
 ~FS47HighwayUfo();
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const;
 S47J::FObj Readback() const;
 // Includes a short, saved quiet interval after the encounter.
 bool Busy() const;
 bool Force(bool bFollowPlayer=false);
 bool CancelForTest();
 FString StageName() const;
 double EventAge() const { return Age; }
 FVector UfoPosition() const { return UfoAt; }
 FVector CarPosition() const { return CarAt; }
 FString PhotoIncidentId() const;
 // SHERIFF-AFTER-20261115 (Tom 15 November, "Sheriff-bil fulgte UFO, og så stoppet ved veikanten og bare står der"): after the light
 // is gone the patrol sits on the shoulder a while, roof lights going and a hand lamp over the brush, then drives off slowly to town.
 // Walk up to it and he says two lines. Where it sat is worth a look until noon (Freeform's NOW row); the town talks of it next day.
 enum class EAfter : uint8 { None, Waiting, Leaving, Done };
 EAfter AfterPhase() const { return After; }
 // The NOW row while the shoulder is worth a look (Freeform, before noon the next day); bDone once the player has looked.
 bool LookRow(double Now,FString& Row,bool& bDone) const;
 // TOMTEST-20261125 (s47.map.WorthALookMark): where the shoulder is (the road's terms), while its row is open and not yet looked at
 bool LookMark(double Now,FVector& OutAt) const;
 static const TArray<FString>& SheriffLines(); // every line he can say, for the lint and the tests
 static FString SheriffSpeaker(){return TEXT("THE SHERIFF");}
 TArray<UStaticMeshComponent*> PhotoParts() const;
 // UE world centimetres, matching the field camera capture coordinates.
 bool PhotoLineClear(const FVector& FromUE,const FVector& AtUE,const UPrimitiveComponent* Subject) const;
 static bool SelfTest(TArray<FString>& Lines);

 bool ClearSight(const FVector& Eye,const FVector& At,const UPrimitiveComponent* Target=nullptr,FString* BlockedBy=nullptr) const; // public for S47WindowWarn (glass-aware sight)
private:
 struct FVisual;
 TUniquePtr<FVisual> Visual;
 US47Main* M=nullptr;
 bool bEnabled=false,bActive=false,bFollow=false,bSeen=false,bSawCar=false,bSawPass=false;
 bool bLogged=false,bEscaped=false,bCarRetained=false,bResumePending=false;
 int32 LastNight=-1000,Serial=0;
 double Age=0,Rest=0,StartZ=0,Sign=1,CarSpeed=0,HiddenFor=0,SoundAt=0;
 FVector CarAt=FVector::ZeroVector,UfoAt=FVector::ZeroVector;
 FVector PassStart=FVector::ZeroVector,PassTarget=FVector::ZeroVector;
 FString Outcome;
 mutable FString UfoSightBlocker,CarSightBlocker,FollowSightBlocker,PhotoSightBlocker;
 bool CanStart(bool bForced) const;
 bool Start(bool bForced,bool bFollowPlayer);
 bool Held() const;
 bool RoadVisible() const;
 int32 NightId() const;
 double Clock() const;
 FVector PlayerAt() const;
 bool Visible(const FVector& At,const UPrimitiveComponent* Target=nullptr) const;
 bool ClearToPlayer() const;
 void Draw();
 void Finish(const FString& Why);
 void Note();
 void Changed() const;
 void Advance(double Dt);
 // SHERIFF-AFTER-20261115
 EAfter After=EAfter::None;
 double Sat=0,SitFor=0,LeaveT=0,Travel=0,Blocked=0,TalkT=-1,ParkX=0,ParkZ=0,CarYaw=0;
 int32 Talk=0; // 0 not yet, 1 asked, 2 answered
 bool bAfterLogged=false,bMarkSeen=false;
 FVector MarkAt=FVector::ZeroVector;double MarkUntil=0;
 void Park();
 void AdvanceAfter(double Dt,bool bSeenNow);
 void StepAfter(double Dt);
 void EndAfter(const TCHAR* Why);
 void NoteAfter();
 void SaveAfter(S47J::FObj& O) const;
 void LoadAfter(const S47J::FObj& O);
};
