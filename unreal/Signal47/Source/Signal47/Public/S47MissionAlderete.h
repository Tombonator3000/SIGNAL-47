#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Mission.h"
class US47Main;
class AS47Web;
class UStaticMeshComponent;
class FS47FarmScares;
class FS47MissionMine;
class FS47MissionRock;
class FS47MissionTank;
class FS47MissionFeed;
class FS47FirstOut;
class US47Audio;
class FS47AudioNode;
struct FS47AlbumShot;

// MISSION-ALDERETE-20261115 (→ M1, M3, M7): «Signalet ved Alderete», the first planned mission of the first Freeform night, on the frame in
// S47Mission.h (Docs/Design/World/FreeformForsteNatt/OPPDRAG_ALDERETE.md). Owned and stepped by the Freeform Director, saved in its state
// ("missions"), and it shares the Director's one event place: a scene that holds it lets nothing dramatic start, and waits while
// something dramatic of the Director's (or a taking, a visit, the week's case) is under way. Never while the player drives or is away.
//
//  signal  the first bearing toward the Baca windmill is the game's own (FS47Places). At the windmill three short pulses give the second
//          fix (field follow-up, a small field allowance once); a player who stays at SARO gets it in the log from 23:00 (none).
//  farm    the Alderete place. The house: the time note on the kitchen bench starts the window light, two steps on the roof and a low
//          voice toward the barn. Or the yard: a faint blink at the barn and the voice, straight there.
//  barn    from the pasture fence (overview, the car close) or at the barn's side opening (the east vent, closer): a glimmer, then the
//          light in threes, the series again up to twice while no usable photograph is made. Unease only: nothing takes the player, the
//          way back is always open; the flashlight close at the opening makes it go still and dark.
//  report  at SARO: full with a usable original (the barn's frame and the light in it), provisional with the note, the print in the
//          dust by the barn or only the light seen. A provisional report waits for the next night's measurement (retry), which brings
//          a new series without the house again.
// Farm: Alderete Farm V2 (the default; its kitchen bench and D03); with -S47FarmV2Off the v1 house on its ground floor only (the
// build plan allows ground-floor routes before V2), the same barn, fence and yard. Without the farm's buildings the mission lies dormant.
// Stand-ins: the note (a paper card), the print (a dark flat patch), the lights (S47StrangeLight's low rig, or plain glowing spheres
// without it), the voice (the CB's recorded mumble, placed and low-passed), the steps (thudSoft and stepConcrete0 low-passed).
class FS47Missions
{
public:
 explicit FS47Missions(US47Main* Main);
 ~FS47Missions();
 void Begin(const S47J::FObj& Saved);
 void Stop();
 void Step(double Dt);
 S47J::FObj Save() const;
 // The Director starts nothing dramatic while this holds.
 bool HoldsSlot() const;
 // The player lies down: what is under way ends, as dawn ends it.
 void EndForRest();
 // The field camera's frame: the barn's light in it now, from where it can be seen, with the barn in the frame. A miss keeps why
 // (for the report). True with a claim id, title and size in the frame.
 bool TagPhoto(const FS47AlbumShot& Shot,FString& OutClaim,FString& OutTitle,double& OutQuality);
 // The Director made (or kept) the claim for this frame.
 void Photographed(const FString& Claim,const FString& ShotId,double Quality);
 void Exposure(bool bOn);
 // NOW rows (done or not) and the map's mark (road-local).
 TArray<TPair<FString,bool>> Rows() const;
 // ERRAND-AGES-20261124 (s47.loop.ErrandAges, S47LoopDirection.cpp): the mission whose NOW row (Rows) is Row is taken over by Dr. Ward's
 // office tonight (S47Mission::HandOver: over, provisional, nothing paid). False when no open mission has that row, or it is under way.
 // bDo false only asks. OutTitle: the mission's title ("The signal at the Alderete place").
 bool HandOverRow(const FString& Row,int32 Night,bool bDo,FString& OutTitle);
 // LOOP-R3A-20261116: what the first open row pays, as NOW's TONIGHT row says it ("$15 field pay"); empty when it pays nothing more
 FString Gives() const;
 bool Mark(double& OutX,double& OutZ,FString& OutText) const;
 // MISSION-CIRCLE-20261116 (Tom, d76: «sirkelen er fremdeles ved vindmølla»): once the second fix is in (at the windmill or in the
 // log), the first bearing toward the windmill is followed up: its circle is ticked and paled, its wedge and NOW row go (FS47Places).
 // Target and BearingClock are the bearing's; a bearing taken after the second fix is not this one. Derived from the saved evidence,
 // so a load keeps it.
 bool Followed(const FString& Target,double BearingClock) const;
 // The farm's own red circle while the mission sends the player there (farm, barn): road-local centre and radius, its label, and
 // ticked once the player has been at the house or the yard (or the phase is the barn's).
 bool Circle(double& OutX,double& OutZ,double& OutR,FString& OutLabel,bool& bOutChecked) const;
 // MISSION-PLACES-20261116: the places no random event is drawn at on this night (Def().Places, S47Mission::HeldPlaces).
 TArray<FString> HeldPlaces(int32 Night) const;
 // The Director's claim id for the barn's photograph: one for the mission, credited once.
 static const TCHAR* ClaimId(){return TEXT("mission.alderete.barn");}
 static const FS47MissionDef& Def();
 // LOOP-R3C-20261116: the Esperanza mine's mark may show at this Alderete phase (none, or done: no mark of Alderete's own).
 static bool EsperanzaMarks(const FString& Phase){return Phase.IsEmpty()||Phase==TEXT("done");}
 // V2 when it is in, else v1's ground floor; on Caliche_E the baked S47County.Farm buildings; false: no barn, nothing.
 static bool FarmReady();
 bool IsFarmReady() const;
 // Where things are, road-local (y up): the vantages (0 the pasture fence, 1 the side opening), the lights of each (2: the rear
 // hay door's, for a player close by on the north side), the note.
 static FVector Vantage(int32 Which);
 static FVector Light(int32 Which,int32 Index);
 static FVector NotePoint();
 static FVector PrintPoint();
 static FVector KitchenPoint();
 FVector VantageRoad(int32 Which) const;
 FVector LightRoad(int32 Which,int32 Index) const;
 FVector NoteRoad() const;
 FVector PrintRoad() const;
 FVector KitchenRoad() const;
 FVector BarnRoadPos(double LocalX,double LocalY,double H=0.) const;
 // FARM-HORROR-20261116 (S47FarmScares.h): the place's own night scenes, saved here as "farm", sharing the event place with these.
 FS47FarmScares* Farm() const{return Scares.Get();}
 // MISSION-ESPERANZA-20261116 (S47MissionMine.h): the second planned mission, opened by this one's report; saved here as "mine". Its
 // NOW rows follow this one's (Rows), its mark when this one has none (Mark), its places with these (HeldPlaces), its scene holds the slot.
 FS47MissionMine* Mine() const{return Esperanza.Get();}
 // MISSION-SAUCER-20261116 (S47MissionRock.h): the third, opened by the mine's report and the magnetometer; saved here as "rock".
 FS47MissionRock* Rock() const{return Saucer.Get();}
 // SCEN-WATERTANK-20261121 (S47MissionTank.h): scenario F, the water tank on the old grade (week three); saved here as "tank".
 FS47MissionTank* Tank() const{return WaterTank.Get();}
 // SCEN-FEEDSTORE-20261121 (S47MissionFeed.h): scenario G, the feed store after dark (weeks three and four); saved here as "feed".
 FS47MissionFeed* Feed() const{return FeedStore.Get();}
 // SCEN-ARROYO-20261121 (S47Arroyo.h): scenario C, week two's planned mission, saved here as "arroyo".
 class FS47MissionArroyo* ArroyoMission() const{return Arroyo.Get();}
 // Another mission is open (Alderete's phase or the mine's set and not done): the third waits (pure).
 // LOOP-R6B-20261116 (sekvenstest 2): Alderete's retry (waiting for the next night's measurement) counts as closed here, so a barn that
 // never gives a photograph does not hold Saucer Rock back for good; Alderete's barn mark still wins over the others' (Mark).
 static bool OtherThanSaucerOpen(const FString& AldPhase,const FString& MinePhase){return (!AldPhase.IsEmpty()&&AldPhase!=TEXT("done")&&AldPhase!=TEXT("retry"))||(!MinePhase.IsEmpty()&&MinePhase!=TEXT("done"));}
 // LOOP-R6B-20261116 (sekvenstest 1): the kept photograph gives way to a new frame when it is fogged or no longer an original (gone
 // from the album, no print). Registers E in S (as FS47MissionState::Note, but replacing a dead "photo"); true when E is now the photo.
 static bool KeepPhoto(FS47MissionState& S,const FS47MissionEvidence& E,bool bHadUsable);
 // The album shot is an original the report can rest on: there, not lost, not fogged.
 bool PhotoUsable(const FString& ShotId) const;
 // What the report files now (pure): 0 nothing, 1 provisional (to retry), 2 full, 3 closed as filed provisional (RetryNights spent).
 // Level: what the evidence is worth (2 an original, 1 the farm only); Had: the report already filed. In "report" a second
 // provisional moves it on again (it never waits there for ever); in "barn" and "retry" only something better is filed.
 static int32 FileAs(const FString& Phase,int32 Level,int32 Had,int32 Retries);
 static constexpr int32 RetryNights=2;
 // After RetryNights nights' measurements with no original, the night after the last one closes it as filed provisional (pure).
 static bool CloseProvisional(const FS47MissionState& S,int32 Night);
 // LOOP-R6B-20261116 (sekvenstest 9): the first afternoon's BEFORE YOU GO OUT rows and the first-time lines (S47FirstOut.h), saved
 // here as "firstOut".
 FS47FirstOut* FirstOut() const{return Before.Get();}
 // FARM-HORROR-20261116 (Tom, d76: «gått inn og ut av låven flere ganger, men ingenting skjedde»): the barn's light seen from inside
 // (the farm's barn_in scene): while the mission sends the player there, it counts as the barn's series seen tonight (to the report).
 void BarnInside();
 // FIRSTHOUR-20261122 (s47.loop.FirstHour, S47FirstDay.cpp): on the first night the mission does not open at 19:45 but from the array's
 // burst (FS47Happenings, array_burst), straight in the farm phase with the burst's log as its fix (the Fix ring at the farm, nobody's
 // name on it), and NOW says only that the fix is the red circle on the field map until the place has been looked at. By the farm
 // (within 120 m), that night only and in the dark after the burst, the truck's radio wakes with the same three pulses (on foot: the
 // carried walkie), once, and a few seconds after the barn answers in threes (the night's one FLARES hit); a small figure stands in the
 // hay door while the barn's series runs and the player is at the fence. Until 22:30 the burst holds the opening (a player out on foot
 // then gets the mission the old way). bRadio: the burst came on the truck's radio (the farm's wake within RadioQuiet does not repeat it).
 bool OpenFromBurst(double Clock,bool bRadio=false);
 bool BarnRoad(FVector2D& Out) const{return AnchorAt(TEXT("barn"),Out);}
 bool AnchorRoad(const FString& Anchor,FVector2D& Out) const{return AnchorAt(Anchor,Out);}
 // Within Radius of the farm's yard, road-local, the truck's place when driving (no string made: the world's own area).
 bool NearFarm(double Radius) const;
 bool BarnAnswering() const{return AnswerT>=0;}
 int32 RadioNightNow() const{return RadioNight;}
 static const TCHAR* FirstHourRow();
 // The three short pulses twice (1150 Hz, the first bearing's take), After seconds on, into Dest (unset: the effects bus).
 static void Pulses(US47Audio* Audio,float After,const TSharedPtr<FS47AudioNode>& Dest=nullptr);
 // Tests and F10.
 const FS47MissionState& State() const{return St;}
 void ResetForTest(const FString& Phase);
 bool UseNote();
 bool UsePrint();
 int32 Series() const{return SeriesNo;}
 double LightShow() const;
 double SweepShow() const{return Show[3];}
 // The house scene's beats so far: 1 the window light, 2 the first step, 4 the second, 8 the voice.
 int32 HouseBeats() const{return (bSwept?1:0)|(bStepped[0]?2:0)|(bStepped[1]?4:0)|(bVoiced&&St.Active==TEXT("house")?8:0);}
 int32 VantageNow() const{return Vantaged;}
 FString LastMiss() const{return Miss;}
 FString Status() const;
 static bool SelfTest(TArray<FString>& Lines);
private:
 struct FLook;
 TUniquePtr<FLook> Look;
 US47Main* M=nullptr;
 FS47MissionState St;
 bool bOn=false;
 FString Miss;           // why the last frame of the barn was no photograph
 int32 SeriesNo=0,Vantaged=-1,LastWait=-1;
 double Show[4]={0,0,0,0};
 double DaleOpensIn=0; // LOOP-R3A-20261116: seconds until Dale says the opening on the walkie (not saved)
 // FIRSTHOUR-20261122: the night the truck's radio woke by the farm (saved as the var "radioNight"), the seconds since it did while the barn
 // answers (-1: not answering), whether the answer's first blink has come, and the hay door's figure shown now. (Review:) the seconds
 // since the burst woke the truck's radio (not saved), and the figure tried and not had this scene (not asked again every frame).
 int32 RadioNight=0;double AnswerT=-1,RadioAgo=1e9;bool bAnswerLit=false,bFigureOn=false,bFigureWant=false,bFigureTried=false;
 void FirstHourRadio(double Dt);
 bool HoldForBurst(int32 Night) const;
 void FirstHourFigure(bool bOn);
 bool bReacted=false,bPhotoThisScene=false,bVoiced=false,bStepped[2]={false,false},bSwept=false,bToldWindow=false;
 // MISSION-LOAD-20261116: the report is filed when the player comes back into SARO's room, not where a load or a start puts them: armed
 // once the player has been outside the room since Begin (a save made at the barn loads at SARO, and must not file the report by itself).
 bool bReportArmed=false;
 TUniquePtr<FS47FarmScares> Scares;
 TUniquePtr<FS47MissionMine> Esperanza; // MISSION-ESPERANZA-20261116
 TUniquePtr<FS47MissionRock> Saucer; // MISSION-SAUCER-20261116
 TUniquePtr<FS47MissionTank> WaterTank; // SCEN-WATERTANK-20261121
 TUniquePtr<FS47MissionFeed> FeedStore; // SCEN-FEEDSTORE-20261121
 TUniquePtr<class FS47MissionArroyo> Arroyo; // SCEN-ARROYO-20261121 (S47Arroyo.h)
 TUniquePtr<FS47FirstOut> Before; // LOOP-R6B-20261116
 void CloseAsProvisional(int32 Night); // LOOP-R6B-20261116
 // FARM-HORROR-20261116: the barn's series also from close by, any side (within NearBarnM with a clear line to one of its lights,
 // a few seconds), and a thought toward the fence or the side opening when the player stands at the barn and nothing comes.
 double NearBarnFor=0,BarnHintFor=0,FarmHintFor=0;
 bool NearBarnSight(int32& OutWhich) const;
 void Hint(double Dt,const FS47MissionFacts& F);
 FS47MissionFacts Facts(bool bWithGate);
 bool RoadPos(FVector2D& Out) const;
 bool Near(const FString& Anchor,double Radius) const;
 bool GoneFromBarn() const; // MISSION-LIGHT-20261116: more than S47MAld::LeftM from the barn (or off SARO's ground)
 bool AnchorAt(const FString& Anchor,FVector2D& Out) const;
 bool AtVantage(int32& OutWhich) const;
 bool InSaroRoom() const;
 void Begun(const FString& Scene);
 void Ended(const FString& Scene,bool bWhole);
 void Scene(double Dt);
 void Report();
 void Toast(const FString& Text,double Secs=6) const;
 void Record(const FString& Key,const FString& Text) const;
 void Observe(const FString& Id,const FString& Where,bool bHeard,const FString& PhotoId);
 void Build();
 void Draw(double Dt);
 void Sound(const FString& Kind,const FVector& Road) const;
 void Voice(const FVector& Road,double Secs) const;
 static FString Clock(double At);
};
