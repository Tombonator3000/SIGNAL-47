#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Obj.h"

class US47Main;
class AS47Web;
class UStaticMeshComponent;
class UTexture2D;
class FS47CameraMoment;

// HORROR-IDEAS-20261106-11 (Tom 22 November 20:50, DECISIONS: «Skrekkideer: nr. 11 først»): the safe place made unsafe with what is
// already in it. Freeform only, at SARO, on some nights (rising week by week, never dangerous): when the player comes back to a room
// of the station they left, something in it is not as they left it.
//
//   chair    the control room: one of the three console chairs (the brown vinyl ones, S47SaroPeriodProps, on the same scene nodes)
//            turned round on its own spot to face the room. Its floor rectangle is unchanged (the turn is about its centre).
//   drawer   the hall: the service drawer in the cabinet by the bench (FS47Office) standing open. Never shut or locked by this; the
//            spare stays the player's to take and Use shuts it as before. KEY-DRESSER-20261125 (s47.saro.KeyInDresser 1): no cabinet,
//            so no drawer: the hall gets the prints instead (FS47Office::OpenDrawerUnseen is false, the drawer is never found).
//   prints   the control room, the hall or the records room: small bare prints in the dust, faint, along the way the player last
//            walked through that room (the same print as the grey ones leave in the yard, S47GreyErrand::BarePrintTexel), so they are
//            always on walkable floor and go the way the player went out.
//
// Rules: never while the player looks (the camera's facing and a line of sight to it, as the Director's own sight test), never with
// the player in that room or within 3 m of it, only after the player has been out of it a while (AwayFor). It is noticed when the
// player sees it in a lit room or by the lamp: a toast saying what is there, the player's own thought, the soft encounter hit (FS47FieldRadio::Scare)
// and a short snap of the view toward it (FS47CameraMoment, under the player's "Camera moments" setting). That counts as a small
// thing noticed tonight (the M1 tally: FS47Happenings::TellOther "moved", and the floor's NoticedNight). The first time ever the
// notebook gets one line (finding "saro_moved_first"). Put back in the morning where nobody sees (the chair and the prints; an open
// drawer stays open until shut).
//
// How often (the week curve, S47WeekCurve on its own branch, is not read: this goes by the night number): from night 3, at most once
// in week 1, two in week 2, three in week 3, four a week from week 4; at most one a night, never on a calm night, from 23:00 in week 1,
// 22:00 in week 2 and 21:00 from week 3, until 05:30. Each night's draw is the game's seed's, so a Continue keeps it.
//
// s47.horror.Moved: 1 (default) as above; 0 off (one shown is put back); 2 every night, after five seconds out of the room, any hour
// of the dark (for a look). Saved under the indoor dread's "moved" (optional: an older save has none).
//
// HORROR-IDEAS-20261106-11, second half (S47SaroDisturbed.h, s47.horror.Disturbed): the same things, owed by a visit at SARO and laid
// when the player comes back or wakes; a creak when seen, a notebook line every time, a little attention; never before night 4 and
// never two nights running.
class FS47SaroMoved
{
public:
 explicit FS47SaroMoved(US47Main* Main):M(Main){}
 ~FS47SaroMoved();
 void Begin(const S47J::FObj& Saved);
 void Stop();
 // QuietNow: the indoor dread's own quiet (Freeform playing, dark, nothing else of the night under way), asked only when something
 // may be moved; bBusy: something of the indoor dread's is under way (a peek, the door, the tall one at the screen): nothing is moved
 // then, but what was moved can still be seen.
 void Step(double Dt,TFunctionRef<bool()> QuietNow,bool bBusy);
 S47J::FObj Save() const;
 // S47SaroDisturbed: a rest of the player's at SARO is over (FS47IndoorDread::Slept): what a visit owed may be laid while they slept.
 void Slept();
 // S47SaroDisturbed's F10 line: one owed tonight past the rarity, laid now if it can be. What is said back.
 FString DevDisturb();

 static bool On();
 static bool EveryNight();

 enum class EKind:uint8{None,Chair,Drawer,Prints};
 enum class ERoom:uint8{Control,Corridor,Records,Num};

 // ---- the pure rules (tested) ----
 static constexpr int32 FirstNight=3,MaxPrints=12;
 static constexpr double UntilHour=29.5,MinInside=6.,NearM=3.,SeeM=7.5;
 static int32 WeekOf(int32 N){return (FMath::Max(1,N)-1)/7+1;}
 static int32 WeekBudget(int32 Week){return Week<=1?1:Week==2?2:Week==3?3:4;}
 static double FromHour(int32 N){const int32 W=WeekOf(N);return W<=1?23.:W==2?22.:21.;}
 static bool HourFits(int32 N,double NightHour){return NightHour>=FromHour(N)&&NightHour<UntilHour;}
 // 0 to 1, the same every time for a seed, a night and a salt.
 static double Roll(int32 Seed,int32 N,uint32 Salt);
 // Whether tonight is one of its nights: what is left of the week's budget spread over the week's nights still to come.
 static bool Tonight(int32 Seed,int32 N,int32 DoneThisWeek,bool bCalm);
 static int32 DoneInWeek(const TArray<int32>& Nights,int32 N);
 // Seconds out of the room before it may be done (35 to 80).
 static double AwayFor(int32 Seed,int32 N);
 static const TCHAR* KindId(EKind K);
 static const TCHAR* RoomWords(ERoom R);
 static const TCHAR* ChairWords(int32 C);
 static FString SeenText(EKind K,int32 C,ERoom R);
 static FString NoteText(EKind K,int32 C,ERoom R,const FString& Clock);
 static const TCHAR* ThoughtOf(EKind K);
 // S47SaroDisturbed: the notebook's line for one owed by a visit.
 static FString AfterNoteText(EKind K,int32 C,ERoom R,const FString& Clock);
 static bool SelfTest(TArray<FString>& Lines);

 // Read (tests, the log).
 EKind PlacedKind() const{return Kind;}
 int32 PlacedNight() const{return Night;}
 bool PlacedSeen() const{return bSeen;}
 const TArray<int32>& DoneNights() const{return Done;}
 bool PlacedAfter() const{return bAfter;}
 double PlacedUntil() const{return Until;}
 int32 OwedNight() const{return Owed;}

private:
 struct FPrint{FVector At=FVector::ZeroVector;double Heading=0,Fade=.4,Long=1;};
 struct FCrumb{FVector Feet=FVector::ZeroVector;int32 Room=-1;};
 static constexpr int32 CrumbCap=32;

 US47Main* M=nullptr;
 // what was done, and what stands now
 TArray<int32> Done;
 EKind Kind=EKind::None;
 ERoom Room=ERoom::Control;
 int32 Night=0,Chair=-1;
 bool bSeen=false;
 FQuat ChairBase=FQuat::Identity;
 double Turn=0;
 TArray<FPrint> Prints;
 // tonight's draw
 int32 DrawNight=0;
 bool bDrawTonight=false;
 // where the player has been
 double Away[3]={0,0,0},Inside[3]={0,0,0};
 bool bBeen[3]={false,false,false};
 int32 InRoom=-1;
 FCrumb Crumbs[CrumbCap];
 int32 CrumbHead=0,CrumbCount=0;
 // the scene as it was measured
 TWeakObjectPtr<AS47Web> Scene;
 FS47Area Rooms[3];
 bool bRooms=false,bChairsOk=false;
 FVector DrawerAt=FVector::ZeroVector;
 bool bDrawerAt=false;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Cards;
 TWeakObjectPtr<UTexture2D> PrintTex;
 bool bCardsShown=false;
 double TryT=0,LookT=0,SeenFor=0,EnsureT=0;
 TSharedPtr<FS47CameraMoment> Snap;
 // S47SaroDisturbed: what a visit at SARO owes (its night; 0 none), the visits counted so far (-1: not yet read), the one standing laid
 // after a visit and when it is put back, how long the player has been at SARO out of its rooms.
 int32 Owed=0,SeenVisits=-1;
 bool bAfter=false,bOwedDev=false;
 double Until=0,OutFor=0,OwedT=0;
 void StepOwed(double Dt,bool bBusy);
 bool TryOwed(bool bAsleep);

 bool Live() const;
 void CacheScene();
 int32 RoomAt(const FVector& P) const;
 void TrackRooms(double Dt);
 void Crumb(int32 R,const FVector& Feet);
 bool LayFromCrumbs(int32 R,int32 Seed,int32 N);
 bool Looking(const FVector& At) const;
 bool Clear(const FVector& From,const FVector& To) const;
 bool Lit() const;
 FVector ChairAt(int32 I) const;
 FVector PointOf() const;
 bool TryPlace(int32 R,int32 Seed,int32 N,bool bUnseen=false); // bUnseen: the player asleep (no look to keep out of)
 void Place(EKind K,int32 R,int32 N);
 void StepSeen(double Dt);
 void Noticed();
 void Undo();
 void Ensure();
 void ShowCards(bool bOn);
 UStaticMeshComponent* Card(int32 I);
 UTexture2D* PrintMap();
 bool LookingAtPlaced() const;
};
