#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47Obj.h"
#include "S47FieldLogger.h"
#include "S47Workshop.h"
#include "S47ArrayWear.h"
#include "S47ArrayWork.h"
#include "S47ArrayMini.h"
#include "S47PartsAtHand.h"
#include "UObject/StrongObjectPtr.h"
class US47Main;
class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;
class UTextRenderComponent;
class FS47FreeformCarry;
class FS47MidnightBackrooms;
class FS47BufferSourceNode;
class FS47GainNode;
class FS47PannerNode;
class FS47BiquadFilterNode;
class FS47AudioNode;
class UNiagaraComponent;
class UPointLightComponent;
class UPrimitiveComponent;
class FS47CabinetZoom;
struct FS47CabinetFace;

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
 FString CalicheRearPrompt() const;
 const FS47MidnightBackrooms* CalicheRooms() const { return CalicheRear.Get(); } // BACKROOMS-3A: the Freeform test's dressing check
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
 // D45-20261110: what an antenna's cabinet pilot shows: -1 not set by Freeform, 0 green, 1 red, 2 amber (local work or test), 3 red blinking (next);
 // ARRAY-WORK-20261120: 4 dark (NO POWER: the lamp is dead), 5 flickering (a sabotaged cabinet shorting)
 int32 PilotState(int32 Dish) const { return Dish>=0&&Dish<27?PilotShown[Dish]:-1; }
 // empty when stock covers the repair. PARTS-AT-HAND-20261124: bHere false (the PC, the task list) counts the parcel wherever it is;
 // true (at the box) only what is at hand there (PartsAtHand)
 FString BranchNeeds(const FS47ArrayWear::FBranch& B,bool bHere=false) const;
 // ---- PARTS-AT-HAND-20261124 (s47.loop.PartsAtHand, S47PartsAtHand.h, S47PartsAtHand.cpp) ----
 // Where a part is: the pouch (SARO's stock), the parcel in the hands, in the truck's rack, set down. bHere: the truck and a set-down
 // parcel only within reach of the operator (TruckReach, DownReach); else wherever they are. A paid parcel still on the counter is not in it.
 struct FAtHand { int32 Pouch=0, Carried=0, Truck=0, Down=0; int32 Total() const { return Pouch+Carried+Truck+Down; } };
 FAtHand PartsWhere(const FString& Part,bool bHere=true) const;
 int32 PartsAtHand(const FString& Part) const; // InventoryCount with the switch off
 int32 PartsOwned(const FString& Part) const;  // pouch and the parcel wherever it is; InventoryCount with the switch off
 // "have 2, in the truck" / "have 3: 1 in your pouch, 2 in the truck" / "have 0" ("have %d" with the switch off)
 FString PartsHave(const FString& Part,bool bHere=false) const;
 // the nearest real source of a part that is missing, one clause ending in a full stop; Old is said with the switch off
 FString PartsSource(const FString& Part,const FString& Old,bool bHere=false) const;
 // Before a repair consumes Count of Part: what the pouch lacks comes out of the parcel at hand into the pouch. The line that says so
 // ("Two drive relays out of the parcel in the truck."), empty when nothing moved (or the switch is off).
 FString PullParts(const FString& Part,int32 Count=1);
 bool TruckInReach() const;
 bool DownInReach() const;
 // the parcel opened where it is, all of it into the pouch and SARO's stores in one go (false: none, or not a supply parcel)
 bool OpenParcelHere();
 // PARTS-COUNTER-20261125: the words at the SERVICE BAY FEEDER without a fuse, and on the S-03 panel, that count the parts at hand
 // (no "unpack it at GARAGE RECEIVING" while the parts already count); the old words with the switch off
 FString FeederNoFuse() const;
 FString ServicePartsLine(bool bKinded,int32 Required) const;
 FString ServiceRelayHint() const;
 int8 TestReach = -1; // the self-test's: -1 the real positions, 0 the truck and a set-down parcel out of reach, 1 within
 static bool PartsSelfTest(TArray<FString>& Lines);
 // ALARM-LAMP-20261124: the lamp as it stands in the world against the monitor (bNew: s47.look.ArrayAlarmLamp 1; else the red box as
 // before), a line for each thing looked at; false when one is wrong. For -S47AlarmLampShots.
 bool AlarmLampCheck(bool bNew,TArray<FString>& Lines);
 FVector AlarmLampAt() const{return AlarmLamp.LensAt;} // the lens' middle, three.js terms (zero: not made)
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
 // ARRAY-WORK-20261120: Kind None draws an ordinary fault's kind (s47.array.Faults) for one the station picks; a requested dish, the
 // training S-03 and the cvar off keep the old relay fault (None kept, read as a relay). bSabotage: a hand did it (SabotageDish).
 bool TriggerServiceFault(bool bTraining=false,const FString& RequestedDish=FString(),S47ArrayWork::EFault Kind=S47ArrayWork::EFault::None,bool bSabotage=false);
 // ---- ARRAY-WORK-20261120 (S47ArrayWork.h, S47ArrayWorkWorld.cpp) ----
 // What is wrong with a dish now (None: it works); bSabotage set when a hand did it. A worn branch's dishes have their branch's fault.
 S47ArrayWork::EFault DishFault(const FString& Dish,bool* bSabotage=nullptr) const;
 bool DishWorking(const FString& Dish) const;
 TArray<FString> DownDishes() const; // S-xx of every dish not working, in number order
 FString DishStatus(const FString& Dish) const; // the PC's word: OK, NO DRIVE, NO POWER, SKEWED, SABOTAGE?, OFF REMOTE (an old relay order)
 // The sector rule (s47.array.Sectors, worn stations only): whether something from Az (degrees from SARO) is heard, and the dish that heard
 // it, the same for the same Salt; both say yes (and HeardBy empty) when the rule does not apply.
 bool SkyHeard(double Az) const;
 FString HeardBy(double Az,uint32 Salt) const;
 bool SectorRule() const;
 // dish_lights: a working dish the player has mended (a branch or a work order), else a working core one; empty: none
 FString LightsDish(uint32 Salt) const;
 const TArray<FString>& RepairedDishes() const { return Repaired; }
 // The alarm on the array PC (s47.array.Alarm)
 bool AlarmLive() const { return S47ArrayWork::Alarm()&&Alarm.Live(); }
 const TArray<FString>& AlarmDishes() const { return Alarm.Ringing; }
 void AckAlarm();
 // A hand at a cabinet: the attention's relay sabotage, array_presence, F10. Dish empty: the next ordinary one. False: none could be done.
 bool SabotageDish(const FString& Dish=FString());
 bool ServiceSabotaged() const { return HasArrayFault()&&bSabotaged; }
 S47ArrayWork::EFault ServiceFaultKind() const { return ServiceKind; }
 // PT160 (playtest d160, 355: a fuse fault tested and waiting to be signed off read "S-05 RELAY" on MAINTENANCE): the kind of the open
 // work order's fault, also after its movement test passed (ServiceMended clears ServiceKind) until the next fault: None for the old
 // relay order or with no order
 S47ArrayWork::EFault OrderFaultKind() const { return HasArrayFault()?ServiceKind:Service==9?MendedKind:S47ArrayWork::EFault::None; }
 FString ServicePart() const { return S47ArrayWork::PartFor(ServiceKind); } // the stock item the open work order takes
 int32 SabotageTraceKind() const { return ServiceSabotaged()?SabTrace:0; }
 // The sabotage's trace at the cabinet, for the camera (FS47FreeformDirector::TagPhoto): its box in UE cm and its parts; false when none shows.
 bool SabotagePhotoBody(FBox& Box,TArray<const UPrimitiveComponent*>& OutParts,FString& OutDish) const;
 // The branch job at its junction (s47.array.Steps): what the panel's buttons do. 0 open the box, 1 swap the next part, 2 close and test.
 // ARRAY-MINI-20261120: 3 peak the dishes after the test; with s47.array.MiniGames 1 and 3 open the job done by hand (S47ArrayMini).
 bool BranchStep(const FString& BranchId,int32 What);
 // ---- ARRAY-MINI-20261120 (S47ArrayMini.h, S47ArrayMiniWorld.cpp) ----
 // The job in hand at an open box, while its panel is up (else null). Kind: 1 a branch's parts, 2 a branch's peaking, 3 a work order's
 // part, 4 a sabotaged feed twisted back (its fuse follows).
 S47ArrayMini::FGame* MiniGame() const { return Mini.Get(); }
 int32 MiniKind() const { return Mini.IsValid()?MiniFor:0; }
 // (the tests) a press and release at a canvas point through the drawn box's own pointer handlers; false when no box is drawn
 bool MiniClick(const FVector2D& CanvasPoint);
 // (the tests) the job's photograph is where a press reaches it: at once without the cabinet zoom, once it is laid on the face with it
 bool MiniSettled() const;
 // (F10) a job opened anywhere to try it: nothing is spent, nothing is mended
 bool DevMini(S47ArrayMini::EGame Game);
 bool TestPower() const; // mains, or the generator running
 // QUICK-REPAIR-20261124 (s47.loop.QuickRepair, S47ArrayQuick.cpp): the open fault's one line with its single next step (empty: none, or
 // the switch off), the cabinet's short label, a branch job's progress in words ("fitting control fuse 2 of 3, 40%"; empty: none)
 FString QuickTaskLine() const;
 FString QuickLabel() const;
 FString BranchWorkLine(const FS47ArrayWear::FBranch& B) const;
 bool QuickWorking() const { return bQuickWork; }
 // the short hand job (s47.loop.RepairSteps) waits for its next step (done in the drawn box: S47ArrayMini::FGame::BeginShort)
 bool HandWaits() const;
 // QUICK-REPAIR-20261124: the short job's box is up. It is a panel that does not hold the night: US47Main::ModalOpen reads it as no
 // panel, so the clock, the night's events, the warnings and what may come for the player at the box all go on round it. Esc closes it
 // (the job kept where it stood; E at the box opens it again).
 bool MiniRunsClock() const;
 int32 QuickPressedNow() const { return bQuickWork?QuickPressed:HandPressed; }
 FVector CabinetPoint(const FString& Dish) const; // the drive cabinet beside a dish (S-03: its cable junction)
 const FString& ServiceDishId() const { return ServiceTarget; }
 int32 ServiceDishIndex() const;
 FVector ServicePosition() const;
 bool HasArrayFault() const { return Service >= 1 && Service < 9; }
 int32 FaultedDishCount() const { return HasArrayFault() ? 1 : 0; }
 int32 ServiceStage() const { return Service; }
 int32 FeederStage() const { return Feeder; }
 bool FeederIsolated() const { return Feeder == 3 || Feeder == 4; }
 bool FeederTesting() const { return Feeder == 4 && FeederSeconds > 0; } // the three-second test after the fuse
 // FEEDER-V2-20261124 (S47FeederLook.h): the isolation switch's enclosure as it stands, read from its own parts. For -S47FeederShots.
 struct FFeederLookSnapshot { bool bMade=false,bShown=false,bOldHidden=false; int32 OldParts=0; double DoorDeg=0,HandleDeg=0,VoltsDeg=0,AmpsDeg=0; float Red=0,Green=0,CageLumens=0,ArcLumens=0; };
 FFeederLookSnapshot FeederLookSnapshot() const;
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
 // PT159-GEN-IDLE-20261121 (the d159 playtest: started at 09:07 with the mains on, the six-hour tank was dry at 15:07 and the night
 // had no backup). With the mains on and nothing on it the set only idles: it burns GenIdleBurn of its full rate (a can lasts two
 // days), and after GenTestRun game seconds running it says so once ("Test run OK ... shut it down to save fuel"). It burns at the
 // full rate when it carries the station (a mains fault) or a case test that must record on it. GeneratorBurn: now; GenBurnFor: pure.
 static constexpr double GenIdleBurn=.125,GenTestRun=600.;
 static double GenBurnFor(bool bMainsOut,bool bCaseLoad){return bMainsOut||bCaseLoad?1.:GenIdleBurn;}
 double GeneratorBurn() const;
 // NIGHT1-PACE (n1_generator): the set has been started at least once in this game (saved), so a daytime test run counts
 bool GeneratorEverStarted() const { return bGenStarted || bGenerator; }
 // GENERATOR-20261120 (FIX10-2, Tom: a bit theatrical, so a player notices; S47GeneratorShow.cpp). s47.gen.Show 1 (the default): the
 // start is a crank that fires once and dies, then a crank that catches with a black puff off the stack; the set hazes thin while it
 // runs and puffs at each cough of an emptying tank and at the stall; the station's lights stay dark through the cranking and flicker
 // back as it takes the load, the disconnect clunks as it does; a pilot on the control box (and on the FAB disconnect panel) says
 // what it is doing. s47.gen.Show 0: the old start exactly (one clip, the lights straight back, no smoke, no pilots).
 static bool GenShowOn();
 // When the second crank starts, where in its clip, and when the set catches (seconds after the Use).
 static constexpr double GenCoughDur=.9,GenCoughRate=.74,GenCatchClipAt=1.25,GenCatchFrom=.5,GenCatchRate=.82,GenCatchAt=GenCatchClipAt+(1.4-GenCatchFrom)/GenCatchRate;
 static constexpr double GenFlickerFor=1.6;
 // pure (SelfTest): the ceiling's level T seconds after the catch (before it: the dark of the cranking), 1 from GenFlickerFor on.
 static float GenFlickerLevel(double T);
 // pure (SelfTest): the pilot: 0 dark (stopped, the mains on), 1 red (stopped, the station without power), 2 amber (cranking, or running
 // with the mains on: no load), 3 green (running and carrying the station).
 static int32 GenPilotFor(bool bRunning,bool bCranking,bool bMainsOut);
 // PT160-DARK-20261121 (playtest d160: a night-2 cut with a dead flashlight, eleven minutes blind in the yard): s47.gen.CutBeacon 1
 // (default): in a power cut with the set standing, a battery-backed red beacon on top of the control box blinks with a small red
 // light round it, a relay ticks at the box every few seconds, and a larger invisible pick box round the control box takes the aim
 // (the box alone is 20 cm wide and black). s47.gen.CutGuide 1 (default): NOW's row and the HUD's step in any cut (a feeder fault or a
 // passage's mains out) name the generator and the way to it. 0: as before.
 static bool CutBeaconOn();
 static bool CutGuideOn();
 static const TCHAR* PowerCutRow();
 // pure (SelfTest): the beacon is lit (blinking) when asked for, at SARO, the mains out and the set not running
 static bool CutBeaconWanted(bool bOn,bool bHere,bool bMainsOut,bool bRunning){return bOn&&bHere&&bMainsOut&&!bRunning;}
 // pure: the beacon's level T seconds into a cut: a slow blink, never quite dark (1.2 s: 0.45 s full, then a dim glow)
 static float CutBeaconLevel(double T);
 bool CutBeaconLit() const { return bGenBeaconLit; }
 // FS47FreeformSession::Step: the station's power has come back with the generator running (after SARO's own Restore), and is about to
 // go (before SARO's power keeps the lights as they are: the flicker's last level must not become the lamps' own).
 void GenFlickerBegin();
 void GenFlickerEnd();
 bool GenFlickering() const { return GenFlicker > -100; }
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
 FString FlashlightHelp() const;
 // PT160-DARK-20261121 (playtest d160: the lamp died on night 1 and was dark through night 2's cut): pure; with a spare cell in stock it
 // says the swap first, in a cut that the charger is dark and where the generator is, else FlashlightHelpFor as before
 static FString FlashlightHelpIn(bool bCharger,bool bPower,int32 Cells);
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
 // ---- ARRAY-WORK-20261120 ----
 S47ArrayWork::EFault ServiceKind=S47ArrayWork::EFault::None;
 S47ArrayWork::EFault MendedKind=S47ArrayWork::EFault::None; // PT160: the kind the last mended fault was (OrderFaultKind)
 bool bSabotaged=false;int32 SabTrace=0,SabDay=0;double PreAz=0,PreEl=0;
 TArray<FString> Repaired;
 S47ArrayWork::FAlarm Alarm;bool bAlarmBase=false;double AlarmBeepIn=0;int32 AlarmTold=0;FString StepSaid;
 TWeakObjectPtr<UNiagaraComponent> SabSparks[3],SabSmoke;double SmokeLeft=0,ShowerLeft=0,ShowerNext=0,SabAge=99;bool SabFlashBig=false;
 FS47Obj AlarmBeacon;TWeakObjectPtr<UPointLightComponent> AlarmLight;double AlarmBlink=0;
 void FireSparks(const FVector& At,bool bBig);
 void MakeAlarmBeacon(int32 Parent);TWeakObjectPtr<UPointLightComponent> SabFlash;
 // ALARM-LAMP-20261124 (S47ArrayAlarmLamp.h, S47ArrayAlarmLamp.cpp): the pilot lamp on the side of the ARRAY PC's monitor that takes the
 // red box's place with s47.look.ArrayAlarmLamp 1. Made a few frames into the session from the monitor as it stands.
 struct FAlarmLamp
 {
  TArray<FS47Obj> Parts;FS47Obj Plate,Lens;
  TWeakObjectPtr<UPointLightComponent> Light;TWeakObjectPtr<class UMaterialInstanceDynamic> LensMat;
  FBox Body=FBox(ForceInit),Screen=FBox(ForceInit); // the terminal's box and its screen's rectangle when it was made (three.js terms)
  FVector LensAt=FVector::ZeroVector;double SideX=0,Level=0;
  int32 State=0,Wait=0,Parent=-1; // State: 0 not made yet, 1 made, 2 could not be made (the red box stays)
  bool bTraced=false,bShown=false;
 } AlarmLamp;
 // FEEDER-V2-20261124 (S47FeederLook.h, S47FeederLook.cpp): the fused isolation switch's enclosure at the CALICHE FEEDER cabinet that takes
 // the three feeder boxes' place with s47.look.FeederV2 1. The look only: FeederUse and the feeder's state are as they were.
 TSharedPtr<struct FS47FeederRig> FeederRig;
 void MakeFeederLook(int32 Road);
 void StepFeederLook(double Dt);
 bool ApplyFeederLook(); // true: the enclosure has the feeder's look (the old boxes are hidden in game and are not turned or coloured)
 void FeederPeek();
 bool MakeAlarmLamp();
 bool StepAlarmLamp(double Dt,bool bLit); // true: the lamp shows the alarm (the red box and its light are put away)
 void ShowAlarmLamp(bool bOn);
 bool AlarmLampSide(double Y,double Z,double& X,const class UPrimitiveComponent* Terminal,const TSet<const UPrimitiveComponent*>& Own) const;
 int32 SabBurst=0;double SabNext=0,SabFlashLeft=0,HumNext=3,JudderLeft=0;int32 JudderDish=-1;FVector2D JudderBase=FVector2D::ZeroVector;int64 SabSlot=0;
 TArray<FS47Obj> TraceParts;FString TraceDish;int32 TraceShown=-1;
 void StepArrayWork(double Dt);
 // ARRAY-MINI-20261120
 TSharedPtr<S47ArrayMini::FGame> Mini;TWeakPtr<class SWidget> MiniPanel,MiniCanvas;int32 MiniFor=0;uint32 MiniSerial=0;FString MiniBranch,MiniPart;bool bMiniSpliced=false;
 // bShort (QUICK-REPAIR-20261124): the short job of s47.loop.RepairSteps steps, drawn smaller so the view round it stays live, the night
 // running while it is open (MiniRunsClock)
 bool OpenMini(int32 For,S47ArrayMini::EGame Game,int32 Units,const FString& Title,const FString& Part,const FString& BranchId,bool bPart=true,bool bLoose=false,bool bShort=false);
 bool ServiceMini();
 bool MiniTakePart();
 void MiniEvent(const S47ArrayMini::FEvent& E);
 void StepMini();
 void MiniTick(double Dt);bool bMiniEnding=false;
 FVector MiniAt() const;
 // CABINET-ZOOM-20261127 (S47CabinetZoom.h): the camera in to the cabinet's face for the photo look's job, and back
 TSharedPtr<FS47CabinetZoom> CabinetZoom;bool bMiniZoom=false;
 bool CabinetFace(const FString& Dish,FS47CabinetFace& Out);
 bool CabinetZoomBack(); // Esc or a press beside the photograph: true when the camera goes back first (the panel closes once it is)
 // QUICK-REPAIR-20261124 / ARRAY-SOUND-20261124 (S47ArrayQuick.cpp). The short hand job at a dish's cabinet (QuickDone of QuickTotal,
 // QuickPressed of QuickSteps presses) and at a branch's box (HandDone of HandTotal over the parts the pouch had as it began) are saved
 // (SaveArrayWork "handJob"): after Continue the hatch stands open and the next E carries on.
 bool bQuickWork=false,bQuickTwist=false,bQuickAway=false;double QuickDone=0,QuickTotal=0,ToolIn=0;int32 ToolBeat=0,QuickSteps=1,QuickPressed=1;FString QuickPart,QuickSaid;
 double HandTotal=0,HandDone=0;int32 HandSteps=1,HandPressed=0,MiniRun=-1;TArray<FString> HandUnits; // the units the branch's job covers, in order
 TArray<double> HandRunTimes(TArray<FString>* Items=nullptr) const; // the runs of like parts in HandUnits, and their swap times
 double HandGateNow() const;
 bool OpenQuickMini(const FS47ArrayWear::FBranch* B);
 void CloseQuickMini();
 void SyncQuickMini();
 bool DishWaits() const;
 bool BranchWaits() const;
 bool HandBegin(const FS47ArrayWear::FBranch& B);
 void HandPressSound(const FVector& At,const FString& Part,int32 Index,int32 Steps);
 FString BranchPart(const FS47ArrayWear::FBranch& B) const;
 bool QuickServiceUse();
 bool QuickBranchUse(const FS47ArrayWear::FBranch& B);
 void QuickBranchNext(const FS47ArrayWear::FBranch& B,bool bHere);
 bool QuickBackInService();
 bool StartQuickTest();
 void StepQuick(double Dt);
 void QuickSay(const FString& Line);
 void ToolKnock(double Dt,const FVector& At,const FString& Part);
 // (ARRAY-SOUND2: a voice through the walls has its own low-pass and gain before its panner, Wall and Lp, set by how far indoors)
 struct FArrayVoice { TSharedPtr<FS47PannerNode> Pan; TSharedPtr<FS47GainNode> Gain,Wall; TSharedPtr<FS47BiquadFilterNode> Lp; TSharedPtr<FS47BufferSourceNode> Src; int32 Dish=-1; double Level=0,Quiet=0,Interior=-1; };
 FArrayVoice HumVoice[3],SlewVoice[12];
 struct FArrayCue { double At=0; int32 Dish=-1; uint8 Kind=0; }; // ARRAY-SOUND2: a contactor and drive start (0), stop (1), back in service (2), due at At; ARRAY-SOUND4: the brake's thunk (3 the nearest, 4, 5)
 TArray<FArrayCue> ArrayCues;
 FArrayVoice WindVoice;double ChatterIn=1,CreakIn=4;uint8 ArrayFallbackSaid=0; // ARRAY-SOUND3: the mesh's wind, the relay's chatter, the steel's creaks
 void ArrayBackSound(const TArray<FString>& Dishes); // a dish or a branch reports back in service: its contactor and the relay's clack
 TSharedPtr<FS47AudioNode> WallChain(const FVector& At,double Ref,double Roll,double Far,double Interior,TSharedPtr<FS47PannerNode>* OutPan,TSharedPtr<FS47GainNode>* OutWall,TSharedPtr<FS47BiquadFilterNode>* OutLp);
 TArray<FVector> PedestalAt;TArray<uint8> DishWasMoving;TArray<double> HumWas;double ArraySoundT=0,WindIn=6;
 bool ArrayVoiceTo(FArrayVoice& V,const FString& Key,const FString& Name,int32 Dish,const FVector& At,double Level,double Dt,double Ref,double Roll,double Far,bool bWalls=false,double Delay=0,double RateMul=1);
 // ARRAY-SOUND4-20261124: the drive's whine at the nearest turning dish; the array's turn as a whole (which dishes turned in this run,
 // for how long, how many turned last frame) for the brakes' THUNK as the last one settles and the log's START and STOP lines
 FArrayVoice WhineVoice;TArray<uint8> RunMoved;double RunFor=0,ArrayLogIn=0;int32 MovingWas=0;uint8 ArrayMissingSaid=0;bool bArraySoundSaid=false,bRunSaid=false;
 // TURN-ENVELOPE-20261124: each dish's sound envelope (a short step heard as a whirr with its end), and the array's as a whole
 TArray<S47ArrayWork::FTurnEnvelope> DishEnv;S47ArrayWork::FTurnEnvelope ArrayEnv;
 void StopArrayVoices(float Fade);
 void StepArraySound(double Dt);
 void StepBranchJob(double Dt);
 void StepAlarm(double Dt);
 void StepSabotage(double Dt);
 void StepJudder(double Dt);
 void ShortAt(const FVector& At,bool bBig);
 void PlaceTrace();
 void ApplySkew(int32 Dish,bool bSkew);
 FVector2D ArrayAim() const;
 void OpenBranchSteps(const FS47ArrayWear::FBranch& B);
 FString BranchPartTitle(const FString& Part) const;
 void SaveArrayWork(const S47J::FObj& O) const;
 void LoadArrayWork(const S47J::FObj& O);
 void ServiceMended(); // a work order's test passed: the skew undone, the trace gone, the dish counted as the player's
 void HideArrayWork();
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
 bool bGenStarted = false, bGenTestSaid = false; // PT159-GEN-IDLE-20261121 (bGenStarted saved; the test-run line once a start)
 double GenRunFor = 0; // game seconds since this start (not saved)
 FString ServiceTarget=TEXT("S-03");
 int32 OrdinaryServiceSerial=0;
 int32 Service = 0, Feeder = 0, LastFaultDay = 0, EmergencyDay = 0;
 int32 PowerFaultSerial = 0, EmergencyFuseFault = 0;
 bool bTrackedPowerFault = false;
 TUniquePtr<FS47MidnightBackrooms> CalicheRear;
 int32 Payload = 0;
 TMap<FString,int32> Contents;
 TMap<FString,int32> PickedSupplies;
 TArray<FS47Obj> ShelfGoods;
 bool InsideShop() const;
 bool UseSupplyShelf(const FString& Id,bool bReturn);
 void SetPickedSupplyCount(const FString& Id,int32 Count);
 void ApplySupplyShelf();
 bool PaySupply(const FString& Id,bool bEmergency);
 bool CanAddShopItem() const;
 bool BuyToPouch(const FString& Id,bool bEmergency); // PARTS-AT-HAND-20261124: a hand item paid over the counter, into the pouch
 // SHOP-CLEAR-20261125 (s47.ui.ShopClear, S47ShopClear.h): the counter as a plain price list with CASH in its heading (S47ShopClear.cpp);
 // the film counter's two keys (prints collected, frames left for Socorro), the same in both panels, each opening the counter again
 void OpenShopClear();
 void CounterCollectPrints();
 void CounterLeaveFrames();
 FString UnpackParcel(); // PARTS-AT-HAND-20261124: Deposit's commit, said in one line; empty: it does not fit (nothing changed)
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
 // GENERATOR-20261120 (S47GeneratorShow.cpp): the stack's smoke and its puffs (when, how thick), the lights' flicker (seconds since
 // the catch; -1000 none; the tubes it took and gives back), the pilots and the disconnect's clunk. Nothing of it is saved: a load
 // brings back a running set's haze and pilots, not a start.
 TWeakObjectPtr<UNiagaraComponent> GenSmoke;
 TArray<FVector2D> GenPuffs; // (seconds from now, thickness)
 double GenPuffK = 0, GenCrankLeft = 0, GenClunkIn = -1, GenFlicker = -1000, GenBlink = 0;
 TArray<int32> GenFlickerTubes;
 FS47Obj GenPilot, GenDisconnectPilot;
 int32 GenPilotShown = -1, GenDisconnectShown = -1;
 // PT160-DARK-20261121: the cut beacon (its lens, its light), the pick box round the control box, the relay's next tick
 FS47Obj GenBeacon, GenPickBox;
 TWeakObjectPtr<UPointLightComponent> GenBeaconLight;
 double GenCutT = 0, GenTickIn = 0;
 bool bGenBeaconLit = false;
 void GenShowStart();
 void GenPuff(double K, double After = 0);
 void StepGeneratorShow(double Dt);
 void HideGeneratorShow();
 void MakeGenPilots(int32 Parent,const FVector& At);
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
