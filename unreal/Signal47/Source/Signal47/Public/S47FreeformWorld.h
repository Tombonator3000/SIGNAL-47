#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Obj.h"
#include "S47FieldLogger.h"
#include "S47Workshop.h"
#include "S47ArrayWear.h"
#include "UObject/StrongObjectPtr.h"
class US47Main;
class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;
class UTextRenderComponent;
class FS47FreeformCarry;
class FS47BufferSourceNode;
class FS47GainNode;
class FS47PannerNode;
class FS47BiquadFilterNode;
class FS47AudioNode;

// Freeform-only physical supply, service and transport layer. No Story facts.
class FS47FreeformWorld
{
public:
 explicit FS47FreeformWorld(US47Main* InM);
 ~FS47FreeformWorld();
 void Begin(const S47J::FObj& Saved = nullptr);
 void Stop();
 void Step(double Dt);
 void AdvanceUnobservedTo(double Clock); // settle battery/power before saving a rest or wait jump
 S47J::FObj Save() const;
 bool Use(const FString& Id);
 FString Label(const FString& Id) const;
 int32 InventoryCount(const FString& Item) const;
 void AddItem(const FString& Item, int32 Count = 1);
 bool Consume(const FString& Item);
 // TOWN-SHOPS-20261114: a field supply used up out on the land (an empty sample jar, a cast's worth of plaster, flagging, a bag, a
 // pair of gloves): one stock unit taken, and what it cost goes in the week's field cost line (FS47FieldPay::Supply). False: none.
 bool UseFieldSupply(const FString& Item);
 // Whether the station's stock is the live game's (a session in play), not a fixture's.
 bool StockLive() const;
 // TOWN-SHOPS-20261114: a strip of flagging tied at a field source's place (with a sample taken there): one roll's strip a place,
 // pencilled on the survey sheet (FS47TownUse::FillMap). Road-local metres. The words for it, empty when none was tied (no
 // flagging, the place flagged already within FlagReach, or no session). Saved as optional "flagged".
 struct FFlag{double X=0,Z=0;FString Label;};
 static constexpr double FlagReach=40;
 FString TieFlagging(double X,double Z,const FString& Label);
 const TArray<FFlag>& Flagged() const{return Flags;}
 bool Purchase(const FString& Item, bool bEmergency = false);
 bool RequestEmergencyFuse();
 bool EmergencyFuseAvailable() const;
 void OpenShop();
 void OpenWorkbench();
 void OpenWorkshop();
 // unpack, test <part id>, scrap <part id>, build <recipe>, strip <recipe>. Hands free, at the bench.
 bool WorkshopAction(const FString& Action,const FString& Arg=FString());
 FString WorkshopBlock(const FString& Action,const FString& Arg=FString()) const;
 const FS47Workshop& Workshop() const { return Crafting; }
 const FS47ArrayWear& ArrayWear() const { return Wear; }
 void OpenBranch(const FString& BranchId);
 bool RepairBranch(const FString& BranchId);
 // D45-20261110: the array PC's MAINTENANCE order (FS47ArrayWear::Move), saved like any other world change
 bool PlanBranch(const FString& BranchId,int32 To);
 // D45-20261110: what an antenna's cabinet pilot shows: -1 not set by Freeform, 0 green, 1 red, 2 amber (local work or test), 3 red blinking (next)
 int32 PilotState(int32 Dish) const { return Dish>=0&&Dish<27?PilotShown[Dish]:-1; }
 FString BranchNeeds(const FS47ArrayWear::FBranch& B) const; // empty when stock covers the repair
 bool BranchStrandsFeeder(const FS47ArrayWear::FBranch& B,bool bFault) const; // would spend the outage's credit fuse
 void RestoreWholeArrayFixture(); // declared test fixture: no parts, evidence or player feedback
 bool LoadFilmAtPhotoLab();
 bool LoggerAccess() const;
 FString LoggerPreparationBlock(const FString& Action) const; // shared tune/collect availability and reason
 bool LoggerAction(const FString& Action,const FString& TapeId=FString(),const FString& OriginalId=FString());
 const FS47FieldLogger& FieldLogger() const { return Logger; }
 bool AnalyzeSample();
 // FIELD-SOURCES-20261114 trinn 3: the next field jar in the sample holder at the GENERAL TEST LAB bench (BenchJob "jar:<n>"; the
 // bench runs as for the fragment, then FS47FreeformSession::ReadJar prints its reading). False: not at the bench, busy, no jar.
 bool AnalyzeJar();
 static int32 JarOfJob(const FString& Job); // "jar:3" -> 3; 0 for any other job
 // GEIGER-USE-20261114 (S47GeigerSurvey.h): at the TEST LAB bench, with the counter built, it can be held to a field jar at SARO
 // or the fragment (Jar 0): FS47Happenings::GeigerToJar / GeigerToFragment. AddCounterRows: the bench's buttons for it.
 bool CounterTo(int32 Jar);
 void AddCounterRows(TArray<TSharedRef<class SWidget>>& Rows);
 bool StartDonorTest();
 bool TriggerServiceFault(bool bTraining=false,const FString& RequestedDish=FString());
 const FString& ServiceDishId() const { return ServiceTarget; }
 int32 ServiceDishIndex() const;
 FVector ServicePosition() const;
 bool HasArrayFault() const { return Service >= 1 && Service < 9; }
 int32 FaultedDishCount() const { return HasArrayFault() ? 1 : 0; }
 int32 ServiceStage() const { return Service; }
 int32 FeederStage() const { return Feeder; }
 bool FeederIsolated() const { return Feeder == 3 || Feeder == 4; }
 void DiagnoseService();
 FString ServiceStatus() const;
 bool GeneratorRunning() const { return bGenerator && GeneratorSeconds > 0; }
 bool HasBackupPower() const { return GeneratorRunning(); }
 // FIX-20261110: the transfer switch throws for mains the sky took as it does for a feeder fault. 1 caught, 0 dry, -1 no switch or already running.
 int32 SkyTransfer();
 void TestGeneratorFuel(){GeneratorSeconds=FMath::Max(GeneratorSeconds,3600.);}
 // INVASION-SARO-POWER-20261116 (Tom: «SARO-generatoren og lysene som er på SARO til vanlig»): a round of INVASION at the SARO yard
 // fights over this station's own power. The supply as it stands is taken first (InvasionTake) and given back exactly when the round
 // ends (InvasionGive: INVASION saves nothing). InvasionCut is the sabotage: the generator stops (heard, as its own stop) and the
 // mains fault, with no transfer switch throwing (the fault is tracked as already seen). InvasionStart is the generator's own Use
 // (GeneratorUse), with the tank topped up first so no stock can is spent. The lights, the hum and the screens follow through the
 // session's own power (FS47FreeformSession::Step, ApplyFeederPower), as in an ordinary night.
 struct FInvasionPower { bool bGenerator=false,bTracked=false; double GeneratorSeconds=0,FeederSeconds=0; int32 Feeder=0,Serial=0; };
 FInvasionPower InvasionTake() const { return {bGenerator,bTrackedPowerFault,GeneratorSeconds,FeederSeconds,Feeder,PowerFaultSerial}; }
 void InvasionGive(const FInvasionPower& P){bGenerator=P.bGenerator;bTrackedPowerFault=P.bTracked;GeneratorSeconds=P.GeneratorSeconds;FeederSeconds=P.FeederSeconds;Feeder=P.Feeder;PowerFaultSerial=P.Serial;}
 void InvasionCut();
 bool InvasionStart();
 FVector GeneratorPoint() const;
 double GeneratorHours() const { return GeneratorSeconds / 3600.; }
 double VehicleFuel() const { return Fuel; }
 // M7 (Tom, 9 November): the truck's tank (FS47Outfit: four units, six with the auxiliary tank), what a pump dollar buys this week,
 // and the parcel: how many items are in it and how many the truck's rack takes.
 double TankCap() const;
 double FuelPerDollar() const;
 int32 ParcelCount() const;
 int32 ParcelRoom() const;
 bool HasVehicleFuel() const { return Fuel > .001; }
 void SkipFaultToday();
 FString NextServiceDish() const; // FIX-20261110: the element the next ordinary relay fault falls on (the array PC's drive check names it)
 void TestBuiltTripCamera(){Crafting.Built.AddUnique(TEXT("trip_camera"));}
 void TestRoadside(){RoadsideAssist();}
 bool StartPump();
 void StopPump();
 bool PumpActive() const { return bPumping; }
 double PumpDelivered() const { return PumpVolume; }
 int32 PumpCharges() const { return PumpPaid; }
 double PumpProgress() const { return PumpElapsed / 2.; }
 FString PumpDisplay() const;
 bool TripoPumpLoaded() const;
 int32 ParcelStage() const { return Payload; } // 0 empty, 1 shop, 2 carried, 3 loaded, 4 set down
 FString ParcelItem() const { return Item; }
 const TMap<FString,int32>& ParcelContents() const { return Contents; }
 FString ParcelDescription() const;
 bool DropParcel(bool bDrop = false);
 // A parcel that came by post (FS47Mail), lifted out of the box at the road: in both hands, to the truck or GARAGE RECEIVING like any
 // paid parcel. Posted: supplies of this counter and their counts; At: where it is lifted from. False: the hands are taken (one
 // parcel at a time), or something in it is not a supply.
 bool TakePostedParcel(const TMap<FString,int32>& Posted,const FVector& At,const FString& Said=FString()); // Said: the line for the task list (a counter in town: S47TownUse)
 // What the Caliche counter asks for a supply without a coupon; 0 for what it does not sell.
 static int32 ShopPrice(const FString& Supply);
 static FString SupplyTitle(const FString& Supply); // "spare wheel", as the parcel and the receiving table name it
 // TOWN-SHOPS-20261114: stock units one bought item gives when it is unpacked (a carton of jars six, a bag of plaster two casts; else 1),
 // and what one stock unit cost at the counter that sells it (the week's field cost line).
 static int32 SupplyUnits(const FString& Supply);
 static double UnitCost(const FString& Supply);
 void OpenCarryMenu();
 FVector ParcelPosition() const;
 bool ParcelSimulating() const;
 bool CarryBlocked() const;
 int32 ParcelImpactCount() const;
 int32 DeliveredParcels() const { return Delivered; }
 int32 CargoDeliveries() const { return DeliveredByTruck; }
 int32 ServiceSupplyDeliveries() const { return ServiceDeliveries; }
 int32 DonorTestsCompleted() const { return DonorTests; }
 int32 ServiceCompletions() const { return ServiceTests; }
 bool BenchBusy() const { return !BenchJob.IsEmpty(); }
 bool ShopOpen() const;
 FVector InteractionPoint(const FString& Id) const;
 // Where a player stands to use a station (the casework fronts face different ways).
 FVector StandPoint(const FString& Id) const;
 // Field-control staging owns these objects, including visibility and rebuild identity.
 // AdoptNode defaults its transform scale; retain dimensions for later native rotations.
 FS47Obj StageBox(const FString& Name,const FVector& At,const FVector& Size,uint32 Colour,int32 Parent)
 {FS47Obj O=Box(Name,At,Size,Colour,Parent);if(O)O.SetScale(Size);Parts.RemoveAll([&](const FS47Obj& P){return P==O;});return O;}
 static bool SelfTest(TArray<FString>& Lines);
 // PT-GENSOUND-20261117 (pure, SelfTest): what the generator's running loop does this frame. Running: the generator runs with fuel in
 // its tank; AtSaro: the player's area is SARO; Audio: a sound context; Playing: a loop is held; Gone: it was stopped by someone else.
 enum class EGenLoop : uint8 { Keep, Start, Stop };
 static EGenLoop GenLoopNext(bool bRunning,bool bAtSaro,bool bAudio,bool bPlaying,bool bGone);
 // its placing: full within GenRef metres, the inverse law beyond, gone by GenGoneAt; in the building through the walls (GenWallIn,
 // GenWallLp). GenWallGain: the walls and the far fade; GenHeard: the whole level at Dist metres, 0 to 1.
 static constexpr double GenRef=4,GenRoll=1,GenFadeFrom=40,GenGoneAt=55,GenWallIn=.33,GenWallLp=500;
 static double GenWallGain(double Dist,bool bIndoors);
 static double GenHeard(double Dist,bool bIndoors);
 // D45-20261110 (Tom: where is the flashlight's charger?): a charger on the hall dresser, beside the walkie and the recorder. The rule
 // is the old one (S47Night::FlashlightStep: the lamp off, indoors at SARO, on station power); the charger is the place it points to.
 // Its pilot: 0 dark (no station power), 1 amber (charging), 2 green (full, or nothing on it). Without the dresser there is no charger.
 bool ChargerPlaced() const { return bool(ChargerBody); }
 bool LampCharging() const;
 int32 ChargerState() const;
 // Where to charge the lamp and where to buy cells, in one plain line (the toasts, the notebook, the first time it is taken).
 static FString FlashlightHelpFor(bool bCharger);
 FString FlashlightHelp() const { return FlashlightHelpFor(ChargerPlaced()); }
private:
 FS47Obj ChargerBody, ChargerLamp;
 double ChargerRetry = 0;
 int32 ChargerShown = -1;
 void StepCharger(double Dt);
 FS47FieldLogger Logger;
 FS47Workshop Crafting;
 FS47ArrayWear Wear;
 TMap<int32,FVector2D> WearPose;
 FS47Obj WearLamps[4];
 void ApplyWear();
 // D45-20261110: the 27 drive-cabinet pilots (world.field.glow.points) follow their antenna's state while Freeform runs;
 // the exported colour, size and blink are kept to give them back when it stops.
 int32 PilotOf[27];int8 PilotShown[27];FLinearColor PilotBase[27];float PilotSize[27];FVector2D PilotBlink[27];const void* PilotGlow=nullptr; // the points they were taken from (a new scene maps again)
 void ApplyPilots();
 void RestorePilots();
 void FinishBranch(const FString& BranchId);
 FS47Obj TrayParts[FS47Workshop::TraySize];
 void FinishWorkshopJob(const FString& Job);
 FString WorkshopPick;
 bool bWorkshopResume=false;
 FS47Obj LoggerPosts[2],LoggerBody;
 FS47Obj LoggerSigns[2][3]; // LOGGER-KISS-20261115: each post's small plate and its words on both faces, «SARO FIELD POST n»
 bool bLoggerCalibrating=false;
 FString LoggerJob;
 double LoggerJobElapsed=0;
 FVector LoggerPoint(int32 Site) const;
 void ReadyLogger(); // LOGGER-KISS-20261115: issue, assembly, battery, clock and the waiting job's frequency in one go
 void StepLogger(double Dt,double WorldDelta);
 US47Main* M = nullptr;
 TSharedPtr<uint8> Life = MakeShared<uint8>(0);
 bool bActive = false, bBuilt = false, bGenerator = false, bFuelHeld = false;
 FString ServiceTarget=TEXT("S-03");
 int32 OrdinaryServiceSerial=0;
 int32 Service = 0, Feeder = 0, LastFaultDay = 0, EmergencyDay = 0;
 int32 PowerFaultSerial = 0, EmergencyFuseFault = 0;
 bool bTrackedPowerFault = false;
 int32 Payload = 0;
 TMap<FString,int32> Contents;
 bool CanAddShopItem() const;
 int32 Delivered = 0, DeliveredByTruck = 0, ServiceDeliveries = 0, DonorTests = 0, ServiceTests = 0;
 bool bParcelWasLoaded = false;
 bool bPumping = false;
 double PumpRemaining = 0, PumpElapsed = 0, PumpVolume = 0;
 int32 PumpPaid = 0;
 TWeakObjectPtr<UTextRenderComponent> PumpTextEast, PumpTextWest, ServiceText;
 FString LastServiceDisplay;
 FString LastPumpDisplay;
 bool bTripoPump = false;
 FS47Obj PumpModel;
 TWeakObjectPtr<UStaticMeshComponent> PumpStation;
 TStrongObjectPtr<UStaticMesh> PreviousStation;
 TArray<TStrongObjectPtr<UMaterialInterface>> PumpOriginalMaterials;
 TSharedPtr<FS47FreeformCarry> Carry;
 FString Item, BenchJob;
 TMap<FString,int32> Stock;
 TArray<FFlag> Flags;
 double GeneratorSeconds = 0, Fuel = 3, LastClock = -1, BenchSeconds = 0, FeederSeconds = 0, Settle = 0, ServiceAz = 0, ServiceEl = 0;
 FVector Dropped = FVector::ZeroVector;
 FS47Obj Bench, SampleBench, Delivery, Depot, BenchMeter, BenchLamp, BenchSample, Shop, Panel, Lid, Relay, Selector, Generator, FeederPanel, FeederLever, FeederLamp;
 FS47Obj ParcelSaro, ParcelRoad, CargoSaro, CargoRoad;
 TArray<FS47Obj> Parts;
 struct FOverride { bool bLook = false; TFunction<FString()> Label, Examine; TFunction<void()> Use; };
 TMap<FString,FOverride> Overrides;
 void OverrideExisting();
 bool Build();
 FS47Obj Box(const FString& Name, const FVector& At, const FVector& Size, uint32 Colour, int32 Parent, const FString& Id = FString());
 FS47Obj Model(const FString& Name, const TCHAR* Asset, const FVector& At, double Width, int32 Parent, double Yaw = 0);
 void Bind(FS47Obj Object, const FString& Id, double Range = 2.6);
 void Apply();
 bool Near(const FVector& At, double Range = 3.0) const;
 bool Ready() const;
 void TrackPowerFault(bool bFault);
 bool CanIssueEmergencyFuse(bool bFault) const;
 FString ServiceWords(const FString& Text) const;
 FVector ShopPoint() const;
 FVector ParcelShopPoint() const;
 bool AtShopCounter() const;
 FVector TruckPoint() const;
 FVector PumpPoint() const;
 bool PumpConditions() const;
 bool AtDiesel() const;
 void StepPump(double Dt);
 void ApplyPump();
 bool InstallPumpModel(int32 RoadParent);
 void RestorePumpModel();
 bool InstallServiceCabinet();
 void RestoreServiceCabinet();
 struct FCabinetOriginal {
  TWeakObjectPtr<UStaticMeshComponent> Component;
  TStrongObjectPtr<UStaticMesh> Mesh;
  TArray<TStrongObjectPtr<UMaterialInterface>> Materials;
 };
 TArray<FCabinetOriginal> CabinetOriginals;
 FS47Obj CabinetBody;
 // One service door that follows the work order: S-03 has its own, the other antennas get this one on their drive box.
 FS47Obj FieldLid;
 double DoorK = 0;
 bool bDoorOpen = false, bFieldZone = false, bFirstDoorStep = true;
 FString PlacedTarget;
 FVector DoorFace = FVector::ZeroVector;
 double DoorYaw = 0;
 void StepServiceDoor(double Dt);
 void ApplyServiceDoor();
 void PlaceServiceDoor();
 void SetFieldZone(bool bOn);
public:
 // Test: a work order at this dish, at this stage.
 FVector TruckPointForTest();
 // The rack's parcel taken out into the player's hands (the cargo panel's button; critic 12 Nov). False: nothing loaded.
 bool UnloadFromRack();
 void TestService(const FString& Dish,int32 Stage){ServiceTarget=Dish;Service=Stage;DoorK=0;bDoorOpen=false;ApplyServiceDoor();}
 double ServiceDoorOpen() const { return DoorK; }
 FVector ServiceDoorFace() const { return DoorFace; }
 double ServiceDoorYaw() const { return DoorYaw; }
private:
 bool bServiceCabinet = false;
 void Change(const FString& Message = FString());
 bool ServiceUse();
 bool FeederUse();
 bool GeneratorUse();
 // D45-20261110 (Tom: the backup generator needs sound): the standby diesel is heard where it stands. Cranked, a running loop that
 // follows its state every frame (so it is right after a load, a time jump or leaving SARO), hunting in the last minutes of its tank,
 // stalling dry, cranking without catching when there is no fuel. The truck's own Jeep clips, slower and muffled.
 enum class EGenSound : uint8 { Start, Dry, Off, Stall };
 void GeneratorSound(EGenSound Kind);
 void StepGeneratorSound(double Dt);
 void StopGeneratorSound();
 bool bGenSound = false;
 double GenCoughIn = 0, GenLoopDelay = 0;
 TSharedPtr<FS47BufferSourceNode> GenSrc;
 TSharedPtr<FS47GainNode> GenGain;
 // PT-GENSOUND-20261117: the loop's own placing (GenPlace: a panner at the generator, behind a wall gain and low-pass the frame steps)
 TSharedPtr<FS47PannerNode> GenPan;
 TSharedPtr<FS47GainNode> GenWall;
 TSharedPtr<FS47BiquadFilterNode> GenWallFilter;
 double GenRateNow = 1, GenLevelNow = 0; // the playing loop's own rate and level (the recording's, or the old made sound's)
 TSharedPtr<FS47AudioNode> GenPlace(bool bLoop);
 void GenUnplace(double After);
 bool ParcelUse();
 bool CargoUse();
 bool Deposit(const FString& Station);
 void OpenDepot();
 void OpenSampleLab();
 void DonorTest();
 void RefuelTruck();
 void RoadsideAssist();
};
