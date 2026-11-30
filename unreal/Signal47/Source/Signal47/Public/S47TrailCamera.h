#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Obj.h"
class US47Main;
class AS47Web;
class UStaticMeshComponent;
class FS47Album;

// TRAIL-CAM-20261114 (→ M3): the trail camera. Freeform only. A 35 mm game camera in a steel box with a flash and an infrared trip,
// bought at CALICHE FEED & SEED (it comes to SARO in the parcel like any supply) and strapped to a post at a place on the land,
// facing the way the player looks. Through the night it takes a flash frame of what really passes in front of it, by the trip
// camera's own rules (FS47TripCamera::Passing: the night's bodies and lights), a coyote that comes by, or a drawn subject of the
// night's happenings within its reach (FS47Happenings::PhotoSubjects, the same the photo desk reads). Nothing is drawn for it.
//
// Its frames are ordinary album frames (FS47Album::ExposeTrail): tagged by what is in them, registered by the Director's claim rule
// (once an incident, the week's cap), but still in the camera until the roll is collected at the post; then they are exposed film
// like any other, developed at the wet bench or left at the film counter in town, and only a developed print is paid at OPS.
//
// Limits, simple to explain: one camera; a roll of twelve; the cells last three nights; each setting takes a fresh roll (the store's
// trail film, which comes with cells). Sometimes what comes close knocks it flat: it takes no more frames until it is set again.
class FS47TrailCamera
{
public:
 explicit FS47TrailCamera(US47Main* Main):M(Main){}
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const;

 static constexpr int32 Roll=12,BatteryNights=3,MostOwned=1;
 static constexpr int32 CameraPrice=24,FilmPrice=3; // CALICHE FEED & SEED, 1986 dollars
 static constexpr double Reach=15,LightReach=60,KnockReach=5,Gap=90; // metres; Gap: game seconds between two frames
 static constexpr int32 BodyFrames=3; // frames of one body a night (the trip fires again while it stands there); one of anything else

 bool Owned() const;
 bool Out() const{return bOut;}
 bool Knocked() const{return bKnocked;}
 int32 Frames() const{return Taken.Num();}
 // Why it cannot be set here now (empty: it can).
 FString CannotSet() const;
 bool SetHere(const FString& Title);
 // Taken down at its post: the roll comes out of it (its frames are exposed film to develop) and it goes back in the kit.
 bool Collect();
 bool StandsAt(FString& OutArea,FVector& OutAt) const{if(!bOut)return false;OutArea=Area;OutAt=At;return true;}

 // The rules, pure (the self-test runs them): whether it still takes frames at Clock, and whether it may take one of What now.
 static bool Watching(double Clock,double SetAt,int32 FramesTaken,bool bDown);
 static bool MayFire(const TArray<FString>& SoFar,const FString& What,int32 Night,double Clock,double Previous);
 static FString FiredKey(const FString& What,int32 Night){return FString::Printf(TEXT("n%d:%s"),Night,*What);}
 // Whether a body that came this close knocks it over this setting (about one setting in three, by the seed and the night).
 static bool KnockRoll(int32 Seed,int32 Night,double SetAt);
 static FString CollectText(const FString& Place,int32 Count,bool bDown,double DownAt,bool bFlat);
 // PHOTO-SNEAK-20261130 (Gruppe 2, 6; s47.photo.TrailWord, 1): when one of them (a body, never a coyote or a light) sets it off,
 // Dale says so on the walkie the next morning (from EndHour to dusk, within WordLapse), naming the camera's place and the hour, so
 // the player goes out for the roll. Once a night (the first such frame). Saved ("wordClock", "wordNight", "wordPlace"); an older
 // save has none. 0: as before.
 static constexpr double WordLapse=36*3600.,WordFromHour=6,WordToHour=19;
 static bool TrailWord();
 static bool NoteWord(bool bBody,int32 WordNightNow,int32 Night,bool bRule){return bRule&&bBody&&WordNightNow!=Night;}
 static bool WordDue(double Now,double FrameClock);
 static FString DaleWord(const FString& Place,double FrameClock);
 static bool SelfTest(TArray<FString>& Lines);
private:
 US47Main* M=nullptr;
 bool bOut=false,bKnocked=false,bBuilt=false;
 FString Area,Title;
 FVector At=FVector::ZeroVector; // the post's foot (three's world terms)
 double Yaw=0,SetClock=0,LastFrame=-1e9,KnockClock=-1,LookIn=0;
 TArray<FString> Taken; // its frames' album ids, on the roll in it
 TArray<FString> Fired; // what it has photographed (FiredKey), so one thing is not the whole roll
 double WordClock=-1,WordTry=0; int32 WordNight=0; FString WordPlace; // PHOTO-SNEAK-20261130 (6): Dale's word due, its frame's clock
 void StepWord(double Dt);
 struct FProp { TWeakObjectPtr<UStaticMeshComponent> Post,Body,Lens; FS47Obj Obj; };
 FProp Saro,Road;
 TWeakObjectPtr<AS47Web> Scene;
 TSharedPtr<uint8> Life;
 bool Build();
 void Layout();
 void Watch();
 FVector LensAt() const;
 bool Sees(const FVector& Lens,const FVector& P,const TArray<const class UPrimitiveComponent*>* Parts=nullptr) const;
 FS47Album* Album() const;
};
