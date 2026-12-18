#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
class US47Main;
struct FS47AlbumShot;
// Explicit isolated integration driver. Fixture placement is reported; not human acceptance.
class FS47FreeformTest
{
public:
 explicit FS47FreeformTest(US47Main* Main):M(Main){}
 void Step(double Dt);
private:
 friend class FS47CaseFieldTest;
 TSharedPtr<class FS47CaseFieldTest> CaseFieldTest;
 void StepDuskOrb(double Dt);
 US47Main* M=nullptr;
 bool bOriginalsTab=false,bStatusTab=false; // D45: the OPS RECORDS check has moved to the ORIGINALS tab once
 int32 WatchDish=2; // D45: the dish the tracking check watches (one on remote)
 bool bInit=false,bDone=false,bAudioMarked=false,bFieldResume=false,bCarRoundTrip=false;
 int32 Stage=0,Checks=0,Restores=0,JobIndex=0,EventIndex=0,DayRuns=0,TripHoldSamples=0;
 double Age=0,At=0,Hold=0,InitialAz=0,InitialEl=0,PausedAz=0,PausedEl=0;
 FString Root,PhotoClaimId,RetainedPhotoId,RetainedPhotoUrl,PhotoEvent;
 int32 PhotoFigureId=-1,CameraShots=0,CameraFilm=0;
 int32 OpsNavStep=0;
 int32 ServiceTrial=0,ServiceBefore=0,ServiceRelays=0;
 bool ServiceMoved=false;
 FString ServiceTarget;
 TWeakPtr<class SWidget> OpsModal;
 int32 ShopCash=0,ShopFuses=0,ShopRelays=0,ShopDelivered=0,ShopCargo=0,ShopClick=0;
 int32 PhotoBudget=0,PrinterBudget=0,WorkBudget=0;
 double PrinterHeld=0;
 FString PrinterId,PrinterOriginal,PrinterStamp,GuidanceExpected,TutorialId;
 S47J::FObj Snapshot;
 void StepLoggerJourney(double Dt);
 void StepFreeLife(double Dt);
 void StepReyes(double Dt);
 // -S47MailTest: the box at the road, an order by mail, its parcel, the Ledger and a Continue (S47MailTest.cpp).
 void StepMail(double Dt);
 void StepWorkshopJourney(double Dt);
 void StepArrayWear(double Dt);
 void StepArrayMini(double Dt); // -S47ArrayMiniTest (S47ArrayMiniTest.cpp): ARRAY-MINI-20261120, every repair job by hand, a picture of each box
 void StepRescueJourney(double Dt);
 // -S47BrokeJourneyTest (S47BrokeJourneyTest.cpp, S47BrokeJourney.h): GAMEPLAY-03, day 15 from $0 and a Jeep stuck in the stock tank's
 // mud through the desk cards, Caliche, GARAGE RECEIVING and the repair, every game minute and dollar logged against the shift day
 void StepBrokeJourney(double Dt);
 TSharedPtr<struct FS47BrokeJourneyState> BrokeJourney;
 TFunction<void(const S47J::FObj&)> RestorePatch; // declared fixture, applied once to the next Restore's saved state
 double RescueClock=0;
 void StepGarageStart(double Dt);
 void StepFirstStart(double Dt); // -S47FirstStartTest (S47FirstStartTest.cpp)
 void StepSkyCut(double Dt); // -S47SkyCutTest (S47SkyCutTest.cpp)
 void StepStationFiles(double Dt); // -S47StationFilesTest (S47StationFilesTest.cpp)
 void StepTerminalShots(double Dt); // -S47TerminalShots (S47TerminalShotsTest.cpp): the four PCs of SARO opened and shot, TERMINAL-SHOTS-20261116
 void StepTuneShots(double Dt); // -S47TuneShots=<dir> (S47TuneShotsTest.cpp): TUNE-SHOTS-20261203, the Hive's mark on TUNE and in the OPS log, weeks 1 to 4
 void StepShadeShots(double Dt); // -S47ShadeShots=<dir> (S47ShadeShotsTest.cpp): SHADE-SHOTS-20261203, the new Shadow Man at night in SARO's yard, 12 m and 6 m, lamp off, at the edge and on him, and the old body
 void StepMarkWorldShots(double Dt); // -S47MarkWorldShots=<dir> (S47MarkWorldShotsTest.cpp): MARK-WORLD-SHOTS-20261203, the Hive's mark on the ground and in the craft's lamps, weeks 2 and 4
 void StepAnchorShots(double Dt); // -S47AnchorShots=<dir> (S47AnchorShotsTest.cpp): ANCHOR-SHOTS-20261203, the farm anchors (mesa light, lamp edge) on night 8, shot and summed up
 void StepFeltShots(double Dt); // -S47FeltShots=<dir> (S47FeltShotsTest.cpp): FELT-SHOTS-20261204 (N-13), FELT-0212 in seven pictures: arrival, cast, viewfinder, needle fix, pencil, crossing, outcome
 void StepPoleShots(double Dt); // -S47PoleShots (S47PoleShotsTest.cpp): POLE-FIX-20261124, the trafo lamp pole and two roadside poles by day and night, seats measured
 void StepAlarmLampShots(double Dt); // -S47AlarmLampShots (S47AlarmLampShotsTest.cpp): ALARM-LAMP-20261124, the pilot lamp on the ARRAY monitor checked and shot
 void StepTelexShots(double Dt); // -S47TelexShots (S47TelexShotsTest.cpp): TELEX-V2-20261124, the telex checked and shot with 0, 1 and 3 papers waiting
 void StepPropFixShots(double Dt); // -S47PropFixShots (S47PropFixShotsTest.cpp): PROP-FIX-20261124, Tom's four pictures of the control room before and after, and the prop walk
 void StepRainShots(double Dt); // -S47RainShots (S47RainShotsTest.cpp): RAIN-INDOOR-20261124, INVASION's storm wave in and at SARO's control room, the rain cover on and off
 TSharedPtr<class FS47InvasionStage> RainStage;
 void StepCattleRigShots(double Dt); // -S47CattleRigShots (S47CattleRigShotsTest.cpp): PLAY-1126-08, the drive-out's pickup and stock trailer waiting, backing when seen, its driver; and the old rig
 void StepFeederShots(double Dt); // -S47FeederShots (S47FeederShotsTest.cpp): FEEDER-V2-20261124, the feeder's isolation switch shut, open, at night, at the arc
 void StepOpsRecords(double Dt); // -S47OpsRecordsTest (S47OpsRecordsTest.cpp): OPS-RECORDS-20261115, the records list on the glass for a look
 void StepTvChannel(double Dt); // -S47TvChannelTest (S47TvChannelTest.cpp)
 void StepDevMenu(double Dt); // -S47DevMenuTest (S47DevMenuTest.cpp)
 void StepPauseFocus(double Dt); // -S47PauseFocusTest (S47PauseFocusTest.cpp): PT160, the pause menu takes its keys again after the case menu
 void StepTasksShots(double Dt); // -S47TasksShotTest (S47TasksShotTest.cpp): TASKS-TEN-20261113's surfaces shot for a look
 void StepHighwayWall(double Dt); // -S47HighwayWallTest (S47HighwayWallTest.cpp): HWY-WALL-20261113, what holds anyone on the old highway fence lines
 void StepRecordsShots(double Dt); // -S47RecordsShotTest (S47RecordsShotTest.cpp): the records room for reference pictures
 void StepLandPlaceShots(double Dt); // -S47LandPlaceShotTest=windmill (S47LandPlaceShotTest.cpp): LAND-PLACES-20261114, a land place from four distances and close up
 double BoxX=0,BoxZ=0,BoxYaw=0;
 void StepInternalControl(double Dt);
 TSharedPtr<struct FS47WorkshopJourneyState> WorkshopJourney;
 TSharedPtr<struct FS47LoggerJourneyState> LoggerJourney;
 TArray<TSharedPtr<FJsonValue>> Evidence;
 bool Check(bool Good,const FString& Text);
 void Go(int32 Next,double Delay=0);
 bool Restore(const FString& Name);
 bool FileAtBinder();
 void PoseForEvent();
 bool PosePhotoFigure();
 void LogPhotoFrame(const FString& Label,const FS47AlbumShot& Photo);
 void Shot(const FString& Name);
 void Finish(bool Good,const FString& Why=FString());
};
