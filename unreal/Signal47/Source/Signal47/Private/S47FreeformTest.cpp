#include "S47FreeformTest.h"
#include "S47CountyMap.h"
#include "S47Office.h"
#include "S47OfficeOwned.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "S47WorldLife.h"
#include "S47Sky.h"
#if !UE_BUILD_SHIPPING
#include "UObject/UObjectIterator.h"
#endif
#if PLATFORM_LINUX
#include <unistd.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <cerrno>
#endif
#include "S47Convent.h"
#include "S47TownLevel.h"
#include "S47EastWing.h"
#include "Components/RectLightComponent.h"
#include "S47OneStation.h"
#include "S47SmallHints.h"
#include "S47CalicheLift.h"
#include "S47CaseFieldTest.h"
#include "S47FreeformAudioDesk.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47PhotoLoop.h"
#include "S47PhotoOwn.h"
#include "S47FreeformWorld.h"
#include "S47MidnightBackrooms.h"
#include "S47MidnightStaffRoom.h" // STAFF ROOM
#include "Engine/StaticMesh.h"
#include "S47Main.h"
#include "SS47ScreenView.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "S47Props.h"
#include "S47PhotoLab.h"
#include "S47Audio.h"
#include "S47Flow.h"
#include "S47Observing.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47Omen.h"
#include "S47Handling.h"
#include "S47IndoorDread.h"
#include "S47SaroMoved.h"
#include "S47SaroDisturbed.h"
#include "SS47Widgets.h"
#include "S47HUD.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "S47Web.h"
#include "S47CalicheAccess.h"
#if WITH_EDITOR && PLATFORM_LINUX
#include "S47TownLevel.h"
#include "S47TownRemodel.h"
#endif
#include "S47Obj.h"
#include "S47World.h"
#include "S47Walker.h"
#include "S47FarmWorld.h"
#include "S47Startup.h"
#include "S47Night.h"
#include "S47Album.h"
#include "S47Darkroom.h"
#include "S47Image.h"
#include "Misc/Base64.h"
#include "Engine/World.h"
#include "S47FieldCamera.h"
#include "S47Glimpses.h"
#include "S47Flashlight.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "S47Inter.h"
#include "S47Three.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "S47SaroAnchors.h"
#if !UE_BUILD_SHIPPING
#include "CollisionShape.h"
#include "S47EventPlaces.h"
#include "S47Townsfolk.h"
#include "S47TownDay.h"
#include "S47RoadTerrain.h"
#include "S47FreeformTerrain.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/LevelStreaming.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "UObject/Package.h"
#include "S47FieldFrame.h"
#include "NiagaraComponent.h"
#include "S47Cryptid.h"
#include "S47Happenings.h"
#include "S47WeekCase.h"
#include "S47FieldTicker.h"
#include "S47HiveLures.h"
#include "S47Truck.h"
#include "S47Radio.h"
#include "S47Drive.h"
#include "S47HiveFieldManifest.h"
#include "S47Gaze.h"
#include "S47NightPage.h"
#include "S47PhotoGaze.h"
#include "S47WardPhoto.h"
#include "Components/BoxComponent.h"
#include "S47CameraKit.h"
#include "S47NightShape.h"
#include "S47NightTally.h"
#endif

namespace
{
 bool PhotoButtonText(const TSharedRef<SWidget>& W, const FString& Label)
 {
  if (!W->GetVisibility().IsVisible()) return false;
  if (W->GetTypeAsString() == TEXT("STextBlock") && StaticCastSharedRef<STextBlock>(W)->GetText().ToString() == Label) return true;
  auto* Children = W->GetChildren();
  for (int32 I = 0; Children && I < Children->Num(); ++I) if (PhotoButtonText(Children->GetChildAt(I), Label)) return true;
  return false;
 }
 // Compose can show more than one notification in a single STextBlock.
 // Check a whole rendered line. A play-log entry or a partial match is not enough.
 bool VisibleNotice(const TSharedRef<SWidget>& W, const FString& Notice, int32& Count)
 {
  if (!W->GetVisibility().IsVisible() || W->GetRenderOpacity() <= 0.f) return false;
  if (W->GetTypeAsString() == TEXT("STextBlock"))
  {
   const auto Size = W->GetCachedGeometry().GetLocalSize();
   if (Size.X <= 0.f || Size.Y <= 0.f || Notice.IsEmpty()) return false;
   TArray<FString> Lines;
   StaticCastSharedRef<STextBlock>(W)->GetText().ToString().ParseIntoArrayLines(Lines, false);
   if (!Lines.ContainsByPredicate([&Notice](const FString& Line) { return Line.Equals(Notice, ESearchCase::CaseSensitive); })) return false;
   Count = Lines.Num();
   return true;
  }
  auto* Children = W->GetChildren();
  for (int32 I = 0; Children && I < Children->Num(); ++I)
   if (VisibleNotice(Children->GetChildAt(I), Notice, Count)) return true;
  return false;
 }
 void PhotoButtons(const TSharedRef<SWidget>& W, const FString& Label, TArray<TSharedRef<SButton>>& Out)
 {
  if (!W->GetVisibility().IsVisible()) return;
  if (W->GetTypeAsString() == TEXT("SButton") && PhotoButtonText(W, Label)) Out.AddUnique(StaticCastSharedRef<SButton>(W));
  auto* Children = W->GetChildren();
  for (int32 I = 0; Children && I < Children->Num(); ++I) PhotoButtons(Children->GetChildAt(I), Label, Out);
 }
}

#if !UE_BUILD_SHIPPING
namespace S47RecordingProbe
{
 void Request(const FS47FreeformDirector* Owner,bool Want);
 bool Consume();
}
#endif
bool FS47FreeformTest::Check(bool Good,const FString& Text)
{
 ++Checks;auto O=S47J::New();S47J::Set(O,TEXT("check"),Text);S47J::Set(O,TEXT("pass"),Good);S47J::Set(O,TEXT("stage"),Stage);Evidence.Add(MakeShared<FJsonValueObject>(O));
 UE_LOG(LogTemp,Display,TEXT("S47 Freeform %s stage%d: %s"),Good?TEXT("PASS"):TEXT("FAIL"),Stage,*Text);
 if(!Good)Finish(false,Text);return Good;
}
void FS47FreeformTest::Go(int32 Next,double Delay){Stage=Next;At=Age;Hold=Delay;}
void FS47FreeformTest::Shot(const FString& Name){FScreenshotRequest::RequestScreenshot(Root/(Name+TEXT(".png")),true,false);}
void FS47FreeformTest::Finish(bool Good,const FString& Why)
{
 FString TownArg;
 if(!bDone&&FParse::Value(FCommandLine::Get(),TEXT("S47TownBudget="),TownArg))
 {
  bDone=true;if(M&&M->Player)M->Player->TestMove.Reset();
  Good=Good&&Restores==1&&Why==TEXT("town live observation complete");
  auto Result=S47J::New();
  S47J::Set(Result,TEXT("scope"),TEXT("partial-town-budget-")+TownArg);
  S47J::Set(Result,TEXT("partial"),true);S47J::Set(Result,TEXT("status"),Good?TEXT("PARTIAL"):TEXT("FAIL"));
  S47J::Set(Result,TEXT("reason"),Why);S47J::Set(Result,TEXT("checks"),Checks);S47J::Set(Result,TEXT("diskFlowRestores"),Restores);
  S47J::Set(Result,TEXT("method"),TEXT("Seeded developer save, accelerated clock, placed walker and steered view. One live claim, no discovery or full route verdict."));
  Result->SetArrayField(TEXT("evidence"),Evidence);
  if(Root.IsEmpty()||!FFileHelper::SaveStringToFile(S47J::Write(Result,true),*(Root/TEXT("result.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_NoReplaceExisting))Good=false;
  UE_LOG(LogTemp,Display,TEXT("S47 Freeform result %s: %s %s"),Good?TEXT("PARTIAL"):TEXT("FAIL"),*TownArg,*Why);
  FPlatformMisc::RequestExitWithStatus(false,Good?0:1);return;
 }
 if(bDone)return;bDone=true;if(M&&M->Player)M->Player->TestMove.Reset();
 S47SaroAnchors::TestOff(false); // ANCHOR-SARO-20261203: a test that held the station's anchors off (S47DuskOrbTest) lets go
 const bool Plaza=FParse::Param(FCommandLine::Get(),TEXT("S47PlazaQuickTest"));
 bool PartialOnly=Plaza;
#if !UE_BUILD_SHIPPING
 const bool Eligibility=FParse::Param(FCommandLine::Get(),TEXT("S47RecordingEligibilityTest"));
 const bool Payout=FParse::Param(FCommandLine::Get(),TEXT("S47PayoutTest"));
 const bool VisitorRestore=FParse::Param(FCommandLine::Get(),TEXT("S47VisitorRestore"));
 const bool Board976=FParse::Param(FCommandLine::Get(),TEXT("S47RadioBoardWalk"));
 const bool ShopEdit=FParse::Param(FCommandLine::Get(),TEXT("S47SouvenirEdit"));
 const bool ShopProbe=ShopEdit||FParse::Param(FCommandLine::Get(),TEXT("S47SouvenirStock"));
 const bool Moved811=FParse::Param(FCommandLine::Get(),TEXT("S47DaleDeskWalk"));
 const bool Return811=Moved811||FParse::Param(FCommandLine::Get(),TEXT("S47DaleDeskReturn"));
 const bool Desk803=FParse::Param(FCommandLine::Get(),TEXT("S47DaleDeskAudit"));
 const bool LampEdit=FParse::Param(FCommandLine::Get(),TEXT("S47SafeLampEdit"));
 const bool LampProbe=LampEdit||FParse::Param(FCommandLine::Get(),TEXT("S47SafeLampStock"));
 if(Return811){PartialOnly=true;Good&=Stage==1&&Restores==1&&Checks==11&&Why==TEXT("631 save and desk walk");}
 if(Desk803){PartialOnly=true;Good&=Restores==1&&Stage==5&&Why==TEXT("Dale desk edge and disk Continue");}
 if(LampProbe){PartialOnly=true;Good&=Restores==1&&Stage==5;}
 if(Board976){PartialOnly=true;Good&=Stage==7&&Restores==0&&Checks==6&&Why==TEXT("radio E1 walk and lobby use");}
 if(ShopProbe){PartialOnly=true;Good&=Restores==1&&Stage==6&&Checks==15;}
 if(VisitorRestore){PartialOnly=true;Good&=Restores==1&&Stage==47&&Checks==21;}
 PartialOnly|=Payout;
 PartialOnly|=Eligibility;
#endif
 const TCHAR* Verdict=Good?(PartialOnly?TEXT("PARTIAL"):TEXT("PASS")):TEXT("FAIL");
 UE_LOG(LogTemp,Display,TEXT("S47 Freeform result %s: %s"),Verdict,*Why); // sluttlinja i loggen, for flettegatens regex
 auto O=S47J::New();S47J::Set(O,TEXT("status"),Verdict);S47J::Set(O,TEXT("reason"),Why);S47J::Set(O,TEXT("checks"),Checks);S47J::Set(O,TEXT("diskFlowRestores"),Restores);S47J::Set(O,TEXT("scope"),FParse::Param(FCommandLine::Get(),TEXT("S47ServiceArrayTest"))?TEXT("all-array-service-native"):FParse::Param(FCommandLine::Get(),TEXT("S47TutorialContract"))?TEXT("first-shift-normal-routine"):FParse::Param(FCommandLine::Get(),TEXT("S47ArrayCapacityTest"))?TEXT("array-capacity-controlled-fixture"):FParse::Param(FCommandLine::Get(),TEXT("S47GuidanceTest"))?TEXT("guidance-state-fixtures"):FParse::Param(FCommandLine::Get(),TEXT("S47OpsNavigationTest"))?TEXT("ops-native-navigation"):FParse::Param(FCommandLine::Get(),TEXT("S47ShopBasketTest"))?TEXT("shop-multivare-native-fixture"):FParse::Param(FCommandLine::Get(),TEXT("S47CameraPickupTest"))?TEXT("camera-physical-pickup"):FParse::Param(FCommandLine::Get(),TEXT("S47PrinterTest"))?TEXT("printer-native-fixture"):FParse::Param(FCommandLine::Get(),TEXT("S47FreeformTripHoldTest"))?TEXT("actual-trip-work-hold"):FParse::Param(FCommandLine::Get(),TEXT("S47PhotoEconomyTest"))?TEXT("photo-economy-rendered-fixture"):bFieldResume?TEXT("field-and-events"):TEXT("full"));O->SetArrayField(TEXT("evidence"),Evidence);
 if(FParse::Param(FCommandLine::Get(),TEXT("S47FieldPlanTest")))S47J::Set(O,TEXT("scope"),TEXT("field-plan-disk-continue"));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47PrinterLegacyQueueTest")))S47J::Set(O,TEXT("scope"),TEXT("legacy-printer-queue-regression"));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47NightWorkTest")))S47J::Set(O,TEXT("scope"),TEXT("night-work-state-fixtures"));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47BenchFeederTest")))
 {
  S47J::Set(O,TEXT("scope"),TEXT("partial-bench-feeder"));
  S47J::Set(O,TEXT("partial"),true);
 }
 if(!PhotoEvent.IsEmpty())S47J::Set(O,TEXT("photoFixtureEvent"),PhotoEvent);
 if(FParse::Param(FCommandLine::Get(),TEXT("S47PhotoEconomyTest")))
  S47J::Set(O,TEXT("method"),PhotoEvent==TEXT("feeder_presence")?TEXT("Photo-only native fixture: explicit nighttime clock, road placement and Force encounter; rendered ControlledPhotoBody, real camera and separate live flashlight-OFF/ON exposures. Actor and camera may move; this is not identical-pose lighting A/B. A qualifying ON exposure and one incident claim do not imply that ON created the claim: OFF may already qualify. Production OPS registration plus unpaid/paid disk Flow restores verify payment persistence. No natural scheduling, acquisition/audio journey or OS-input beta is established."):TEXT("Photo-only native fixture: Force landing trace, explicit camera placement, real rendered exposure, duplicate guard, physical OPS registration and unpaid/paid disk Flow restores. No natural scheduling, acquisition/audio journey or OS-input beta is established."));
 else
  S47J::Set(O,TEXT("method"),TEXT("Isolated native Freeform integration: actual timed encoder settling, acquisition and audio; production workstation callbacks, full disk/Flow restores, accelerated day transitions and explicit event fixtures. Screenshots are native Vulkan. Fixture placement does not establish a natural town drive or human input/listening."));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47BenchFeederTest")))
  S47J::Set(O,TEXT("method"),TEXT("PARTIAL: third-day disk fixture, explicit field placements, bench and delivery, service and forced events through feeder repair and Continue."));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TubeSwitchTest")))
 {
  S47J::Set(O,TEXT("scope"),TEXT("partial-eastwing-switch"));
  S47J::Set(O,TEXT("partial"),true);
  S47J::Set(O,TEXT("method"),TEXT("PARTIAL: day three, placed walker, physical switch ray and use, calibration bench off/on/off. Review the frames separately."));
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47FreeformTripHoldTest")))
 {
  S47J::Set(O,TEXT("method"),TEXT("Explicit receiver tuning and one array target command; real generated pulsar job, timed acquisition, retained original, internal control, Roam/StartTrip busy callback and ordinary stationary exit. Frame samples compare native encoders, control progress and world clock through the actual transition; no bBusy write, natural commute or OS-input claim."));
  S47J::Set(O,TEXT("busy_frame_samples"),TripHoldSamples);S47J::Set(O,TEXT("trip_hold_baseline"),Snapshot);
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47PrinterTest")))S47J::Set(O,TEXT("method"),TEXT("Explicit prepared-job fixtures, real timed printer feed, native paper transform and audio-loop state, disk/Flow Continue, power interruption and production collection. No natural acquisition or subjective listening acceptance."));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47CameraPickupTest")))S47J::Set(O,TEXT("method"),TEXT("Fresh unowned camera, physical photolab model and actual interaction ray/use, production toggle/shutter, two disk/Flow restores, explicit legacy-field migration and Story placement smoke. Fixture player placement, not a natural walk or full Story regression."));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ShopBasketTest")))S47J::Set(O,TEXT("method"),TEXT("Native store menu clicks, one paid multi-item parcel, production pickup/load/unload/receiving, disk/Flow Continue and legacy singleton fixture. Clock/player placement and truck relocation are explicit fixtures; no natural drive, walk or credit-policy regression claimed."));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47OpsNavigationTest")))S47J::Set(O,TEXT("method"),TEXT("Native on-glass OPS buttons across all seven pages, daily job selection, empty archive guidance, service accept/focus and a separate physical screen leave. Fixture screen approach; no OS-input or full work-order completion claimed."));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47FieldPlanTest")))S47J::Set(O,TEXT("method"),TEXT("Explicit roof_steps case lead and production PlanCaseTest(2,1), followed by real disk/Flow Continue. Tests retained pending plan only; no enacted world test, field evidence or reward claimed."));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ArrayCapacityTest")))S47J::Set(O,TEXT("method"),TEXT("Explicit settled source-2 fixtures measure ten production Step(.1) calls at 27/24/23/repaired27 capacity; actual S-03 service fault persists through disk/Flow Continue. Receiver screenshot at degraded capacity; no natural acquisition or motor trajectory claim."));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47GuidanceTest")))S47J::Set(O,TEXT("method"),TEXT("Representative explicit job-state fixtures exercise production location/action hints; one selected clock-comparison state survives disk/Flow Continue. No full observing journey or automatic completion claimed."));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47PrinterLegacyQueueTest")))S47J::Set(O,TEXT("method"),TEXT("Explicit pre-3b6a6c1c original-document format and missing legacy fields; real disk/Flow Continue, timed subsequent sheet and production Use(printer). Rejected legacy copy must release the queue without evidence or reward; no natural acquisition claimed."));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TutorialContract")))S47J::Set(O,TEXT("method"),TEXT("Native on-glass accept/register buttons, real encoder movement, timed receiver and printer, normal digital completion and disk/Flow restores mid-recording/after completion/legacy. Explicit player approach, receiver tuning and due-scheduler fixtures; no stage, payment or completion injection. Not a human tutorial usability test."));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ServiceArrayTest")))S47J::Set(O,TEXT("method"),TEXT("Native early array PC MAINTENANCE/accept clicks (D48-20261110: OPS has no SERVICE section), initial S-03 plus three explicit ordinary fault targets, wrong-cabinet rejection, actual out-and-back encoders, one relay per repair and mid-repair disk/Flow Continue. Player approaches, spare stock and fault targets are explicit fixtures; no service stage or completion injection."));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47NightWorkTest")))S47J::Set(O,TEXT("method"),TEXT("Prepared routine/legacy packet and completed-day fixtures; production registration, case planning/focus and optional-reference callbacks; disk/Flow Continue. No natural acquisition or human input asserted."));
 if(FParse::Param(FCommandLine::Get(),TEXT("S47NightLoggerTest"))){S47J::Set(O,TEXT("scope"),TEXT("night-logger-film-native"));S47J::Set(O,TEXT("method"),TEXT("Explicit case-access and player-placement fixtures, actual timed bench calibration, production custody callbacks, native camera and film ray, three disk/Flow Continue rounds. No full field recording or natural travel claimed."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47CaseFieldTest"))){S47J::Set(O,TEXT("scope"),TEXT("case-field-native-controls"));S47J::Set(O,TEXT("method"),TEXT("Explicit session-seed/open-case/player-placement fixtures. Actual native planning/wait buttons, interaction rays, physical preparation/inspection, natural active clock ticks through the entire gate window and timed roof listening, paused/absent listening checks and disk/Flow Continue. Time jumps occur before valid windows or deliberately invalidate the skipped window. No human input, natural lead discovery or subjective listening acceptance."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47CaseFieldPreview"))){S47J::Set(O,TEXT("scope"),TEXT("case-field-roof-visual-preview"));S47J::Set(O,TEXT("method"),TEXT("Explicit seed, clock and player-placement fixture. Native roof plan button and actual preparation ray, before/after screenshots with cleared toasts and separate rendering delays, then explicitly injected gate disturbance geometry. No control-window, listening or gate-result claim."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47DuskOrbTest"))){S47J::Set(O,TEXT("scope"),TEXT("dusk-orb-native"));S47J::Set(O,TEXT("method"),TEXT("Explicit dusk clock, forced event and player placement. Actual camera originals, wet-bench Slate actions, powered OPS guards, completed paired-photo comparison, optional later local-noise plan and once-only payment. Disk/Flow restores are counted separately. Two-plan Follow wiring uses a declared synthetic fixture with real history restored. No natural discovery, human input, logger measurement from the plan or additional payment is claimed."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47RescueJourneyTest"))){S47J::Set(O,TEXT("scope"),TEXT("rescue-journey-native"));S47J::Set(O,TEXT("method"),TEXT("New worn game with a declared saved-state fixture: empty account, debt, outage, no spares, closed garage, after hours. Production door, truck, shop, parcel, rack, roadside, receiving, feeder, recording, printer, registration and pump callbacks; actual button SimulateClick and eye-ray at the counter; two short real drives; disk/Flow restores. Explicit fixtures replace the long drives, the walking approaches and the receiver dials, and one fixture sets the near-empty tank. Not human input, route-finding or balance acceptance."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47BrokeJourneyTest"))){S47J::Set(O,TEXT("scope"),TEXT("broke-journey-native"));S47J::Set(O,TEXT("method"),TEXT("GAMEPLAY-03. Worn new game; declared fixtures before the start only: the day-15 saved state ($0, the requisition of -S47BrokeDebt, the sheet reviewed to week 2, no relay or donor, today's cards), the station's own TriggerServiceFault at the next ordinary antenna, the Jeep put down in the stock tank's mud and stuck, one disk/Flow Continue. After the start no Restore, truck or area placement, TestAdvance or money fixture: the rack's spade, production DriveBack and DriveToDiner trips under the test autopilot, the OPS wait, three cards worked as the F10 card player works them (receiver dials from the card), the counter's own buttons and eye-ray, parcel, rack, GARAGE RECEIVING and the cabinet's movement test. On-foot approaches inside an area are declared placements with their walking time estimated and added to the clock. Live rules; the Director hushed. brokeTime, brokeMoney, brokeWalk, brokeCard and brokeSummary rows in the evidence; broke-journey.json beside this file."));S47J::Set(O,TEXT("journeyLimits"),TEXT("The autopilot drives with none of the hand handling (no sand, mud, flats or radiator on the road), so neither the grace after the dig nor the week's truck wear is driven; walks are estimated, not walked; the night's dangers other than the Director's are live and can end a run; not human pacing or input."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ArrayWearTest"))){S47J::Set(O,TEXT("scope"),TEXT("array-wear-native"));S47J::Set(O,TEXT("method"),TEXT("New worn game with explicit stock and player-placement fixtures; physical eye-ray at branch junctions, actual repair button, disk/Flow restore. No drive to the antennas or shop trip."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ArrayMiniTest"))){S47J::Set(O,TEXT("scope"),TEXT("array-mini-native"));S47J::Set(O,TEXT("method"),TEXT("New worn game with explicit stock and player-placement fixtures; physical eye-ray at branch junctions and the panels' actual buttons; each job's slip and the peaking's drag as Slate pointer presses on the drawn box; the right steps by the game's own solver through the same press functions; two disk/Flow restores. Not a human hand: pace, legibility and feel are not judged."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47InternalControlTest"))){S47J::Set(O,TEXT("scope"),TEXT("internal-control-native"));S47J::Set(O,TEXT("method"),TEXT("Explicit discrepancy and tuning fixtures; real recording; receiver tabs and keys by SimulateClick (the glass is a virtual window); the reel deck by Slate pointer events through hit testing (move, down, up a frame later); no OS mouse."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47GarageStartTest"))){S47J::Set(O,TEXT("scope"),TEXT("garage-start-native"));S47J::Set(O,TEXT("method"),TEXT("Real walking and driving input from the new-game start; door toggles and the wall control use production callbacks without aiming; the trip to the garage is a declared placement."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47GarageStartTest"))&&FParse::Param(FCommandLine::Get(),TEXT("S47VisitorWalk")))
 {S47J::Set(O,TEXT("scope"),TEXT("garage-visitor-walk-native"));S47J::Set(O,TEXT("method"),TEXT("Continuous walker input through the visitor entrance both ways with one aimed use, west steps up and down. Garage placements and wall callback follow."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47OpsRecordsTest"))){S47J::Set(O,TEXT("scope"),TEXT("ops-records-glass"));S47J::Set(O,TEXT("method"),TEXT("Fixture: the fourth morning and 36 records written into the save. The OPS terminal by its own Use, the list moved by D-pad and RB key events, shots at 100 % and 200 % text size. Layout is judged from the pictures."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47StationFilesTest"))){S47J::Set(O,TEXT("scope"),TEXT("station-files-native"));S47J::Set(O,TEXT("method"),TEXT("Developer start in the control room. The files are shown through the session's own records screen, on the OPS glass and as the binder's paper; the clock is advanced to the third morning."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TvChannelTest"))){S47J::Set(O,TEXT("scope"),TEXT("tv-channel-native"));S47J::Set(O,TEXT("method"),TEXT("Developer start in the control room, the operator set down in front of Dale's set in Operations. The switch is used through the player's own use callback; the interference is asked for as F10 asks for it; the clock is advanced to half a minute before two and the sign-off then comes by itself, in real time."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47DevMenuTest"))){S47J::Set(O,TEXT("scope"),TEXT("dev-menu-native"));S47J::Set(O,TEXT("method"),TEXT("Developer start in the control room. F10 is opened as the key opens it; the keys and the typed search go to the screen's own key handlers; a line is started from a search and its effect read back from the station's channel."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47PauseFocusTest"))){S47J::Set(O,TEXT("scope"),TEXT("pause-focus-native"));S47J::Set(O,TEXT("method"),TEXT("Developer start in the control room. The pause menu opened as its key opens it; LOAD CASE, the load question and Esc as Slate keys from the keyboard; a key from a second Slate user first, as a pad has one."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TasksShotTest"))){S47J::Set(O,TEXT("scope"),TEXT("tasks-shots-native"));S47J::Set(O,TEXT("method"),TEXT("Developer start in the control room. Night 2 at 20:30 and 01:40 and day 3 at 13:00 by clock jumps; a bearing as a save keeps it, Dale's words given to DaleSaid, the pin as F2 sets it; the pause menu and the notebook opened as their keys open them; screenshots for a look, no human acceptance."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47SkyCutTest"))){S47J::Set(O,TEXT("scope"),TEXT("sky-cut-native"));S47J::Set(O,TEXT("method"),TEXT("Developer start in the control room. A flyover forced with its sag (SkyCutNext, 6 s and 12 s instead of 45 and 75), the generator given a fuelled tank and started at its own control."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47FirstStartTest"))){S47J::Set(O,TEXT("scope"),TEXT("first-start-native"));S47J::Set(O,TEXT("method"),TEXT("New game at the mailbox (-S47MailboxStart). Production door, mailbox and switch callbacks without aiming; real walking through the visitor entrance; the trips between the box and the door are declared placements."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47WorkshopTest"))){S47J::Set(O,TEXT("scope"),TEXT("workshop-native"));S47J::Set(O,TEXT("method"),TEXT("Explicit stock, player-placement and tuning fixtures; physical bench ray, actual SButton callbacks, three disk/Flow restores. No shop trip, natural discovery or full two-hour tape."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47FreeLifeTest"))){S47J::Set(O,TEXT("scope"),TEXT("freeform-life"));S47J::Set(O,TEXT("method"),TEXT("Developer run with the live rules switched on. The field visit starts from its own draw and dwell; only the roll and the player's position are given. Taken, gear, fetch and the day's cards are then real."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47MailTest"))){S47J::Set(O,TEXT("scope"),TEXT("freeform-mail"));S47J::Set(O,TEXT("method"),TEXT("Developer run with the live rules on. The player is placed in front of the box; the eye-ray and E open it; the order, the carrier's rounds and the lift use the mail's test hooks; time is jumped day by day; one disk/Flow Continue. No real drive to the box, no human listening to the carrier."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ReyesTest"))){S47J::Set(O,TEXT("scope"),TEXT("freeform-reyes"));S47J::Set(O,TEXT("method"),TEXT("Developer run with the live rules on. The player is placed at each thing; production interactions and tests' hooks open it; each outcome is forced once and then decided from the real count."));}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47LoggerJourneyTest"))){S47J::Set(O,TEXT("scope"),TEXT("logger-full-active-window"));S47J::Set(O,TEXT("method"),TEXT("Explicit access and approach/dial fixtures; actual eye-ray/OnUse at depot, bench, field post and printer; production menu callbacks for loan/assembly/tune/acquisition/comparison. Full active game-clock sampling and real SARO acquisition, disk/Flow Continue mid-window and after comparison. No natural access, walking route, native menu clicks, Visitors contact or human listening claim."));}
 {FString ShadeShotsDir;if(FParse::Value(FCommandLine::Get(),TEXT("S47ShadeShots="),ShadeShotsDir)){S47J::Set(O,TEXT("scope"),TEXT("shade-shots-native"));S47J::Set(O,TEXT("method"),TEXT("SHADE-SHOTS-20261203. Freeform with a /tmp profile; the clock moved to the night at 23:30, the Director hushed and the ground cleared; the player placed on foot in SARO's yard and aimed; the Shadow Man's body made and posed by FS47Happenings::DevShadeAt through the game's own prop (figure_near's shade; for the old body the shadow crossing's glimpse_shadow made after s47.cryptid.NewShade 0) and turned to the camera as StepFigure turns it; the lamp switched by its flag. Pictures by native screenshot, not judged by the test."));}}
 S47J::Set(O,TEXT("limits"),TEXT("No human three-day pacing acceptance, subjective horror/listening, full-story regression or recipient hardware acceptance."));
#if !UE_BUILD_SHIPPING
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TickerLiveTest")))
 {
  FString SkipCase,PhotoCase,PointCase;
  if(FParse::Value(FCommandLine::Get(),TEXT("-TickerPoint="),PointCase))
  {
   const bool Alarm=PointCase==TEXT("saro_north")||PointCase==TEXT("substation_fence")||PointCase==TEXT("culvert_east");
   S47J::Set(O,TEXT("scope"),Alarm?TEXT("partial-field-ticker-false"):TEXT("partial-field-ticker-point"));
   S47J::Set(O,TEXT("case"),PointCase);S47J::Set(O,TEXT("partial"),true);
   S47J::Set(O,TEXT("method"),Alarm?TEXT("Seeded live false alarm, positioned walker, omen and slot refund. Check toast separately."):TEXT("Seeded disk fixture, advanced clock and placed walker. One live roll, active presentation and sight verdict only."));
  }
  else if(FParse::Value(FCommandLine::Get(),TEXT("-TickerPhoto="),PhotoCase))
  {
   S47J::Set(O,TEXT("scope"),TEXT("partial-field-ticker-photo"));
   S47J::Set(O,TEXT("case"),PhotoCase);
   S47J::Set(O,TEXT("partial"),true);
   S47J::Set(O,TEXT("method"),TEXT("Seed 1, photolab pickup callback, live east_ridge. Explicit walker placement, real area handoff and aimed native shutter. Album and consequence through disk Continue. No manual travel or visual acceptance."));
  }
  else if(FParse::Value(FCommandLine::Get(),TEXT("-TickerSkip="),SkipCase))
  {
   S47J::Set(O,TEXT("scope"),TEXT("partial-field-ticker-skip"));
   S47J::Set(O,TEXT("case"),SkipCase);
   S47J::Set(O,TEXT("method"),TEXT("Seed 1, held Step calls, rejected wait, then WaitUntil on night one or TestAdvance across dawn. No natural timeout or Continue claim."));
  }
  else if(FParse::Param(FCommandLine::Get(),TEXT("TickerReturnPrint")))
  {
   S47J::Set(O,TEXT("scope"),TEXT("partial-carrier-return-print"));S47J::Set(O,TEXT("partial"),true);
   S47J::Set(O,TEXT("method"),TEXT("Original D334 exposure, positioned operator, door and safelight fixture, three native wet-bench buttons in steps mode, disk Continue, Ward reading and OPS eligibility, notebook and enlarged view. No travel, week rollover or manual controls."));
  }
  else if(FParse::Param(FCommandLine::Get(),TEXT("TickerReturnWindow")))
  {
   S47J::Set(O,TEXT("scope"),TEXT("partial-carrier-return-window"));S47J::Set(O,TEXT("partial"),true);
   S47J::Set(O,TEXT("method"),TEXT("Isolated Carrier photo save. Clock jump, positioned observer, area and truck transfer. Wait for the attendant, actual eye ray, visible subtitle and subsequent watch receipt at the night window. No driving or natural scheduling claim."));
  }
  else if(FParse::Param(FCommandLine::Get(),TEXT("TickerReturnRadio")))
  {
   S47J::Set(O,TEXT("scope"),TEXT("partial-carrier-return-radio"));S47J::Set(O,TEXT("partial"),true);
   S47J::Set(O,TEXT("method"),TEXT("Isolated Carrier photo save. Clock jumps, positioned observers, direct attendant gossip, stationary truck tuned by test. Requires the live broadcast caption. No claim of natural travel, conversation at the window or speaker output."));
  }
  else if(FParse::Param(FCommandLine::Get(),TEXT("TickerReturn")))
  {
   S47J::Set(O,TEXT("scope"),TEXT("partial-carrier-return"));S47J::Set(O,TEXT("partial"),true);
   S47J::Set(O,TEXT("method"),TEXT("Replay of an isolated Carrier photograph save. Clock jump, native room changes and positioned observer. No travel or ordinary pacing claim."));
  }
  else if(FString CarrierArg;FParse::Value(FCommandLine::Get(),TEXT("-TickerCarrier="),CarrierArg))
  {
   const bool DriveProbe=FParse::Param(FCommandLine::Get(),TEXT("TickerDrive"));
   const bool DrivePhoto=FParse::Param(FCommandLine::Get(),TEXT("TickerDrivePhoto"));
   S47J::Set(O,TEXT("scope"),DrivePhoto?TEXT("partial-carrier-drive-photo"):DriveProbe?TEXT("partial-carrier-drive"):TEXT("partial-field-carrier"));S47J::Set(O,TEXT("partial"),true);
   S47J::Set(O,TEXT("case"),CarrierArg);
   if(FParse::Param(FCommandLine::Get(),TEXT("TickerBlock")))
   {
    S47J::Set(O,TEXT("scope"),TEXT("partial-carrier-lower-block"));
    S47J::Set(O,TEXT("method"),TEXT("Real Carrier from SARO, walker positioned at farm after activation, temporary Visibility-only lower ray obstruction at shutter. No travel or visual acceptance."));
    S47J::Set(O,TEXT("probe"),Snapshot);
   }
   else if(DriveProbe)
   {
    S47J::Set(O,TEXT("trip"),Snapshot);
    if(DrivePhoto)S47J::Set(O,TEXT("method"),TEXT("Pre-night lab and garage placements. Native Carrier, drive, active subject, shutter, F10 and disk restore. No manual travel or visual acceptance claim."));
    else S47J::Set(O,TEXT("method"),TEXT("Pre-night lab and garage placements, seeded carrier, pickup and boarding callbacks. Walker TestMove, player handling from garage. Lens to fixed coordinates only."));
   }
   else S47J::Set(O,TEXT("method"),TEXT("Seeded disk fixture, accelerated time. Native Hive plan, carrier window, Hook ownership and physical presentation only."));
  }
  else if(FParse::Param(FCommandLine::Get(),TEXT("TickerBig")))
  {
   S47J::Set(O,TEXT("scope"),TEXT("partial-field-big-night"));
   S47J::Set(O,TEXT("case"),TEXT("TickerBig"));S47J::Set(O,TEXT("partial"),true);
   S47J::Set(O,TEXT("method"),TEXT("Seed 6938. M7 natural scheduling enabled in developer profile. Clock placed at the planned time before the first scheduling step. SARO yard, automatic aim, live bucket crossing, disk Continue."));
   if(Snapshot)S47J::Set(O,TEXT("big"),Snapshot);
  }
  else if(FParse::Param(FCommandLine::Get(),TEXT("TickerFollow")))
  {
   S47J::Set(O,TEXT("scope"),TEXT("partial-field-ticker-follow"));
   S47J::Set(O,TEXT("case"),TEXT("TickerFollow"));S47J::Set(O,TEXT("partial"),true);
   S47J::Set(O,TEXT("method"),TEXT("Seed 1. Ignored ridge, disk Continue, clock advanced to the second night, live roll and positioned walker at west gate."));
  }
  else
  {
   S47J::Set(O,TEXT("scope"),TEXT("partial-field-ticker-timeout"));
   S47J::Set(O,TEXT("method"),TEXT("Developer seed 1, night one at 19:51. The east_ridge stage must resolve to its live level actor. Ordinary Step, unobserved timeout, disk Continue and night two priority."));
  }
  if(FParse::Param(FCommandLine::Get(),TEXT("TickerFollow")))
   S47J::Set(O,TEXT("limits"),TEXT("No continuous night, natural scheduling rate, unaided discovery or visual or audio acceptance."));
  else
   S47J::Set(O,TEXT("limits"),TEXT("No production anchor approval, visual or audio acceptance, natural scheduling rate, second-night spawn or other rule coverage."));
 }
 if(Eligibility)
 {
  S47J::Set(O,TEXT("scope"),TEXT("partial-recording-eligibility"));S47J::Set(O,TEXT("partial"),true);
  S47J::Set(O,TEXT("method"),TEXT("Developer case zero. Three unforced eligibility checks before the first scheduled draw. No event selected or restored."));
 }
#endif
 if(FParse::Param(FCommandLine::Get(),TEXT("S47RecordingFaultTest")))
 {
  S47J::Set(O,TEXT("scope"),TEXT("partial-recording-fault"));
  S47J::Set(O,TEXT("partial"),true);
  S47J::Set(O,TEXT("method"),TEXT("Developer case 0, intact array, profile tuning and TestBegin before RECORD in the same tick. Real encoders, acquisition and pending s03_failure across disk/Flow Continue. Checks Apply and subsequent physical fault, not the natural draw or player input."));
 }
 FString AnchorDir;
 if(FParse::Value(FCommandLine::Get(),TEXT("S47AnchorShots="),AnchorDir))
 {
  S47J::Set(O,TEXT("scope"),TEXT("anchor-shots-partial"));
  S47J::Set(O,TEXT("method"),TEXT("Isolated anchor scenes. Only the checks listed in evidence ran. See anchor-shots.txt for skipped scenes and forced triggers."));
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ConventWalkTest")))
 {
  S47J::Set(O,TEXT("scope"),TEXT("convent-back-walk"));
  S47J::Set(O,TEXT("method"),TEXT("Developer case 0. One placement in the sacristy, walker TestMove, camera Pick and OnUse. Two disk restores via GameState and StartGame, opposite live latch before each load. No menu input."));
 }
 if(Plaza)
 {
  S47J::Set(O,TEXT("scope"),TEXT("partial-plaza-22-24-29"));
  S47J::Set(O,TEXT("partial"),true);
  S47J::Set(O,TEXT("method"),TEXT("PARTIAL: controlled clock, placement, view and director hush. Live Plaza claims only. No route, full T or ordinary discovery verdict."));
 }
#if !UE_BUILD_SHIPPING
 if(Return811)
 {
  S47J::Set(O,TEXT("scope"),Moved811?TEXT("partial-dale-walk"):TEXT("partial-dale-return"));S47J::Set(O,TEXT("partial"),true);
  S47J::Set(O,TEXT("method"),TEXT("ED803 read-only 631 snapshot, disk Flow and four direct MoveBy steps. No input route, visual or menu claim."));
 }
 if(Desk803)
 {
  S47J::Set(O,TEXT("scope"),TEXT("partial-dale-desk"));S47J::Set(O,TEXT("partial"),true);
  S47J::Set(O,TEXT("method"),TEXT("ED800 +2 cm. Placed walker, direct key and door Use, live field folder ray, current disk Flow restore. No cross-map save, visual or manual route claim."));
 }
 if(LampProbe)
 {
  S47J::Set(O,TEXT("scope"),LampEdit?TEXT("partial-safelight-edit"):TEXT("partial-safelight-stock"));
  S47J::Set(O,TEXT("partial"),true);
  S47J::Set(O,TEXT("method"),TEXT("Placed in the lab. Physical switch ray and use, disk Flow restore, live feeder cut and return. Checks control values, not rendered light. No menu or natural discovery claim."));
 }
 if(Board976)
 {
  S47J::Set(O,TEXT("scope"),TEXT("partial-radio-board-walk"));S47J::Set(O,TEXT("partial"),true);
  S47J::Set(O,TEXT("method"),TEXT("Developer run, one placement outside E1, player eye and OnUse at door and board, TestMove and lobby widget content. No purchase, human input or visual verdict."));
 }
 if(ShopProbe)
 {
  S47J::Set(O,TEXT("scope"),ShopEdit?TEXT("partial-souvenir-edit"):TEXT("partial-souvenir-stock"));S47J::Set(O,TEXT("partial"),true);
  S47J::Set(O,TEXT("method"),TEXT("PARTIAL: placed approach, direct UseDoor, walking in and out; current disk save with simulated older doorway coordinates. No old file, menu, aiming or trading claim."));
 }
 if(VisitorRestore)
 {
  S47J::Set(O,TEXT("scope"),TEXT("partial-visitor-restore"));S47J::Set(O,TEXT("partial"),true);
  S47J::Set(O,TEXT("method"),TEXT("PARTIAL: current full state with simulated legacy x/z, disk Flow restore, live closed stop, placed doorway and latch cycles. No historic file or menu claim."));
 }
 if(Payout)
 {
  S47J::Set(O,TEXT("scope"),TEXT("partial-live-photo-retry"));S47J::Set(O,TEXT("partial"),true);
  S47J::Set(O,TEXT("method"),TEXT("Isolated landing trace fixture. Actual shutter, wet bench and OPS. Live rules for payment and retries. Full disk Flow restores, no menu or natural encounter verdict."));
 }
#endif
 if(!FFileHelper::SaveStringToFile(S47J::Write(O,true),*(Root/TEXT("result.json")))&&PartialOnly)Good=false;
 FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}
bool FS47FreeformTest::Restore(const FString& Name)
{
 const auto O=M->Flow->GameState();const FString File=Root/(Name+TEXT(".json"));
#if WITH_EDITOR && PLATFORM_LINUX && !UE_BUILD_SHIPPING
 // ED301. Four independent old pose inputs, preserving all six service restores.
 struct FOld301 { const TCHAR* Target; int32 Prior; int32 Zone; double X,Z,After; };
 static constexpr FOld301 Cases301[]={
  {TEXT("S-03"),0,44,4.90,-38.66,-38.608}, {TEXT("S-01"),1,44,9.50,-38.48,-38.428},
  {TEXT("S-16"),3,44,9.50,-47.70,-47.70}, {TEXT("S-22"),5,45,2.,-43.30,-43.30}};
 const FOld301* Old301=nullptr;
 if(Name.StartsWith(TEXT("service-array-open-")) && FParse::Param(FCommandLine::Get(),TEXT("S47OldZones")))
 {
  if(Stage!=9205||ServiceTrial<0||ServiceTrial>=4||RestorePatch||!M->Web||!M->Player
   ||M->Web->Area()!=TEXT("saro")||!M->Web->HasPath(TEXT("s47.web.s03.delta"))
   ||!M->Web->Vec(TEXT("s47.web.s03.delta")).Equals(FVector(0.,0.,.10),1.e-6))
  {Finish(false,TEXT("expected isolated +10 cm old-zone service trial"));return false;}
  Old301=&Cases301[ServiceTrial];
  const auto Pose301=S47J::Obj(O,TEXT("pose"));
  if(!Pose301||S47J::Num(Pose301,TEXT("y"),999.)!=-.6||!Pose301->HasField(TEXT("x"))||!Pose301->HasField(TEXT("z"))
    ||S47J::Str(O,TEXT("area"))!=TEXT("saro")||ServiceTarget!=Old301->Target||Restores!=Old301->Prior
    ||Name!=TEXT("service-array-open-")+ServiceTarget)
  {Finish(false,TEXT("unexpected old-zone save"));return false;}
  S47J::Set(Pose301,TEXT("x"),Old301->X);
  S47J::Set(Pose301,TEXT("z"),Old301->Z);
 }
#endif
 if(RestorePatch){RestorePatch(O);RestorePatch=nullptr;if(bDone)return false;}
 if(!Check(FFileHelper::SaveStringToFile(S47J::Write(O),*File),TEXT("full state written to isolated disk: ")+Name))return false;
 FString Text;if(!Check(FFileHelper::LoadFileToString(Text,*File),TEXT("fresh disk state read: ")+Name))return false;
 const auto State=S47J::Read(Text);if(!Check(State&&S47J::Str(State,TEXT("sessionMode"))==TEXT("freeform"),TEXT("saved mode identity retained: ")+Name))return false;
 US47Flow::FStart S;S.bDev=true;S.State=State;M->Flow->StartGame(S);++Restores;
 if(!Check(M->IsFreeform()&&M->Freeform->Active(),TEXT("ordinary Flow restore starts Freeform: ")+Name))return false;
#if !UE_BUILD_SHIPPING
 const bool ExpectS03Mount=FParse::Param(FCommandLine::Get(),TEXT("S47S03Mounted"));
 if(ExpectS03Mount)
 {
  if(!Name.StartsWith(TEXT("service-array-"))||!M->Web||!M->Web->HasPath(TEXT("s47.web.s03.delta"))
    ||!M->Web->HasPath(TEXT("s47.web.s03.body"))||!M->Web->HasPath(TEXT("s47.web.s03.door")))
  {Finish(false,TEXT("missing automatic S-03 mount after Continue"));return false;}
  const int32 BodyId=M->Web->Handle(TEXT("s47.web.s03.body")),DoorId=M->Web->Handle(TEXT("s47.web.s03.door"));
  const FVector Delta=M->Web->Vec(TEXT("s47.web.s03.delta"),FVector(0.,0.,-1.));
  if(BodyId<=867||DoorId!=BodyId+1||!M->Web->Node(BodyId)||!M->Web->Node(DoorId)
    ||Delta.ContainsNaN()||Delta.X!=0.||Delta.Y!=0.||Delta.Z<0.||Delta.Z>.1
    ||FMath::Abs(M->Web->DishZ(2)+42.-Delta.Z)>.00001)
  {Finish(false,TEXT("invalid automatic S-03 mount after Continue"));return false;}
  UE_LOG(LogTemp,Display,TEXT("S47 cabinet mount %s body=%d leaf=%d deltaCm=%.4f"),*Name,BodyId,DoorId,Delta.Z*100.);
 }
 if(ExpectS03Mount || (Name.StartsWith(TEXT("service-array-")) && (FParse::Param(FCommandLine::Get(),TEXT("S47S03Web")) || (M->Web && M->Web->HasPath(TEXT("s47.web.s03.delta"))))))
 {
  int32 Bodies=0, Doors=0, FieldDoors=0;
  if(ExpectS03Mount)
  {
   const auto* Area=M->World?M->World->LegArea(TEXT("saro")):nullptr;
   if(!Area){Finish(false,TEXT("missing SARO drive after Continue"));return false;}
   // Test the final leg, not the intermediate list before the exported obstacles are applied.
   const double Dz=M->Web->Vec(TEXT("s47.web.s03.delta")).Z;
   const auto CountFoot=[Area](double X0,double X1,double Z0,double Z1)
   {
    int32 Found=0;
    for(const auto& Box:Area->Obstacles)
     if(!Box.bCircle&&FMath::Abs(Box.MinX-X0)<1.e-6&&FMath::Abs(Box.MaxX-X1)<1.e-6
       &&FMath::Abs(Box.MinZ-Z0)<1.e-6&&FMath::Abs(Box.MaxZ-Z1)<1.e-6)++Found;
    return Found;
   };
   const int32 Masts=CountFoot(6.3,12.7,-45.2+Dz,-38.8+Dz);
   const int32 Cabinets=CountFoot(4.55,5.25,-39.82+Dz,-38.98+Dz);
   const int32 Stale=Dz>1.e-6?CountFoot(6.3,12.7,-45.2,-38.8)+CountFoot(4.55,5.25,-39.82,-38.98):0;
   UE_LOG(LogTemp,Display,TEXT("S47 mounted footprints %s mast=%d cabinet=%d stale=%d"),*Name,Masts,Cabinets,Stale);
   if(Masts!=1||Cabinets!=1||Stale!=0){Finish(false,TEXT("incorrect S-03 drive after Continue"));return false;}
  }
  if(!M->Web){Finish(false,TEXT("missing Web after Continue"));return false;}
  for(TObjectIterator<UStaticMeshComponent> It;It;++It)
  {
   if(!It->IsRegistered() || It->GetWorld()!=M->Web->GetWorld() || !It->GetStaticMesh())continue;
   const FName MeshName=It->GetStaticMesh()->GetFName();
   if(MeshName!=TEXT("SM_S03CabinetBody") && MeshName!=TEXT("SM_S03CabinetDoor"))continue;
   const bool Body=MeshName==TEXT("SM_S03CabinetBody");
   const auto* Own=M->Web->Node(M->Web->NodeOf(*It));
   if(!Body && Own && Own->Name==TEXT("FreeformFieldServiceDoor") && Own->Comp.Get()==*It
      && Own->Parent==773 && It->GetOwner()==M->Web.Get() && M->Web->UsableAt(*It)==TEXT("ff:service"))
   {++FieldDoors;continue;}
   const auto* Node=M->Web->Node(M->Web->Handle(Body?TEXT("s47.web.s03.body"):TEXT("s47.web.s03.door")));
   if(!Node || Node->Comp.Get()!=*It || It->GetOwner()!=M->Web.Get() || M->Web->UsableAt(*It)!=TEXT("field:S-03"))
   {Finish(false,TEXT("unexpected S-03 owner on Continue"));return false;}
   if(Body)++Bodies;else ++Doors;
  }
  UE_LOG(LogTemp,Display,TEXT("S47 cabinet inventory %s body=%d leaf=%d field=%d"),*Name,Bodies,Doors,FieldDoors);
  if(Bodies!=1||Doors!=1||FieldDoors!=1){Finish(false,TEXT("missing or repeated S-03 component"));return false;}
 }
#endif
#if WITH_EDITOR && PLATFORM_LINUX && !UE_BUILD_SHIPPING
 if(Old301)
 {
  const auto Read301=S47J::Obj(State,TEXT("pose"));
  if(!Read301||S47J::Num(Read301,TEXT("y"),999.)!=-.6||!M->Player||!M->Web||!M->Freeform->Field||!ExpectS03Mount
    ||S47J::Num(Read301,TEXT("x"),999.)!=Old301->X||S47J::Num(Read301,TEXT("z"),999.)!=Old301->Z)
  {Finish(false,TEXT("missing old-zone disk input or player"));return false;}
  const auto& Walker301=*M->Player;
  const auto& ZoneList301=M->Web->Zones();
  const auto& Hits301=M->Web->Colliders();
  const auto& At301=Walker301.Pos;
  const auto& Work301=*M->Freeform->Field;
  if(!ZoneList301.IsValidIndex(45)||!Hits301.IsValidIndex(154))
  {Finish(false,TEXT("old-zone geometry absent"));return false;}
  const auto& Z301=ZoneList301[Old301->Zone];
  const bool Edge301=ServiceTrial>=2;
  const bool WasInside301=Old301->X>=Z301.MinX+.27&&Old301->X<=Z301.MaxX-.27
    && Old301->Z>=Z301.MinZ-.1+.27&&Old301->Z<=Z301.MaxZ-.1-.27;
  const bool Clear301=!Hits301.ContainsByPredicate([&](const FS47Rect& B301){
   return B301.bEnabled&&Walker301.FloorY>=B301.MinY&&Walker301.FloorY<=B301.MaxY
    && At301.X+.27>B301.MinX+1.e-6&&At301.X-.27<B301.MaxX-1.e-6
    && At301.Z+.27>B301.MinZ+1.e-6&&At301.Z-.27<B301.MaxZ-1.e-6;
  });
  const bool Walk301=Walker301.Walkable(At301.X,At301.Z);
  const bool Good301=M->Web->Area()==TEXT("saro")&&M->Web->Vec(TEXT("s47.web.s03.delta")).Equals(FVector(0.,0.,.10),1.e-6)
    &&Z301.bEnabled&&Z301.Id==(Old301->Zone==44?TEXT("fApron:S-03"):TEXT("fSpur:S-03"))
    && FMath::Abs(Z301.MinZ-(Old301->Zone==44?-47.90:-43.50))<1.e-6
    &&WasInside301&&(Old301->Z<Z301.MinZ+.27)==Edge301
    &&FMath::Abs(Walker301.Radius-.27)<1.e-6&&FMath::IsFinite(Walker301.FloorY)&&FMath::Abs(Walker301.FloorY+.6)<1.e-5
    &&FMath::Abs(At301.X-Old301->X)<.0001&&FMath::Abs(At301.Z-Old301->After)<.0001
    &&Walk301&&Clear301&&Work301.ServiceDishId()==ServiceTarget&&Work301.ServiceStage()==4
    &&Work301.InventoryCount(TEXT("relay"))==ServiceRelays&&M->Freeform->AvailableDishCount()==26;
  UE_LOG(LogTemp,Display,TEXT("S47 ED301 %s zone=%d disk=%.5f,%.5f restored=%.5f,%.5f floor=%.5f walk=%d clear=%d ok=%d"),
   *Name,Old301->Zone,Old301->X,Old301->Z,At301.X,At301.Z,Walker301.FloorY,int32(Walk301),int32(Clear301),int32(Good301));
  if(!Good301){Finish(false,TEXT("unsafe old-zone Continue before Approach"));return false;}
 }
#endif
 const auto P=S47J::Obj(State,TEXT("truckPose"));
 if(P&&M->World)
 {
  const FVector Expected(S47J::Num(P,TEXT("x")),S47J::Num(P,TEXT("y")),S47J::Num(P,TEXT("z")));
  if(!Check(M->World->ServicePlace()==S47J::Str(State,TEXT("truck"))&&M->World->ServicePosition().Equals(Expected,.01),TEXT("parked service vehicle identity and actual pose survive Continue: ")+Name))return false;
 }
 return true;
}
bool FS47FreeformTest::FileAtBinder()
{
 if(!Check(M&&M->Web&&M->Web->Item(TEXT("binder")),TEXT("physical run binder exists in the loaded SARO world")))return false;
 const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("binder")));M->UI->Close(true);M->Player->Place(P.X,P.Z-.8,0);
 return Check(M->Freeform->FilePacket(),TEXT("retained packet receives filing credit at the actual physical run binder"));
}
void FS47FreeformTest::PoseForEvent()
{
 const FString Id=M->Freeform->Director->ActiveEvent();
  if(Id==TEXT("response_lights")||Id==TEXT("flyover")||Id==TEXT("close_pass")||Id==TEXT("empty_car"))
  {
   const bool Car=Id==TEXT("empty_car");const FVector A=M->Freeform->Director->EventAnchor();
   M->Player->Place(Car?A.X-4.:A.X,Car?A.Z+5.:A.Z+18.,0);
   const FVector D=A-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
   M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
  }
}
bool FS47FreeformTest::PosePhotoFigure()
{
 if(!M||!M->Night||!M->Night->Glimpses)return false;
 for(const auto& I:M->Night->Glimpses->Individuals())if(I.bRendered&&M->Night->Glimpses->ControlledPhotoBody(I.Id))
 {
  PhotoFigureId=I.Id;const FVector P=I.Eye-FVector(0,.5,0);
  // Explicit fixture placement only; the body, lighting and camera capture remain production systems.
  M->Player->Place(I.Pos.X,I.Pos.Z+5.,0);
  const FVector D=P-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
  M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());return true;
 }
 return false;
}
void FS47FreeformTest::LogPhotoFrame(const FString& Label,const FS47AlbumShot& Photo)
{
 auto O=S47J::New();S47J::Set(O,TEXT("photoFixtureFrame"),Label);S47J::Set(O,TEXT("event"),PhotoEvent);S47J::Set(O,TEXT("clock"),M->Freeform->Clock());
 S47J::Set(O,TEXT("fullFrameMean"),M->Night->Album->Last?M->Night->Album->Last->Mean:-1.);
 S47J::Set(O,TEXT("subjectMean"),M->Freeform->Director->LastPhotoSubjectMean());
 S47J::Set(O,TEXT("lampOn"),M->Night->Flashlight->bOn);S47J::Set(O,TEXT("lampIntensity"),M->Night->Flashlight->Intensity());
 S47J::Set(O,TEXT("claims"),M->Freeform->Director->PhotoClaims().Num());S47J::Set(O,TEXT("figureId"),PhotoFigureId);
 S47J::Set(O,TEXT("activeEvent"),M->Freeform->Director->ActiveEvent());S47J::Set(O,TEXT("area"),M->Web->Area());S47J::Set(O,TEXT("shotId"),Photo.Id);S47J::Set(O,TEXT("targetCount"),Photo.Targets.Num());
 TArray<FColor> Pixels;int32 W=0,H=0;const bool Decoded=S47Image::DecodePixels(Photo.Url,Pixels,W,H);bool Written=false;
 const FString ImagePath=Root/(TEXT("photo-original-")+Label+TEXT(".png"));
 if(Decoded)
 {
  const FString Url=S47Image::ToDataUrl(Pixels,W,H,false);int32 Comma=INDEX_NONE;TArray<uint8> Bytes;
  Written=Url.FindChar(TCHAR(','),Comma)&&FBase64::Decode(Url.Mid(Comma+1),Bytes)&&FFileHelper::SaveArrayToFile(Bytes,*ImagePath);
 }
 S47J::Set(O,TEXT("originalDecoded"),Decoded);S47J::Set(O,TEXT("originalPngWritten"),Written);S47J::Set(O,TEXT("originalWidth"),W);S47J::Set(O,TEXT("originalHeight"),H);S47J::Set(O,TEXT("originalPng"),ImagePath);

 bool Rendered=false;
 for(const auto& I:M->Night->Glimpses->Individuals())if(I.Id==PhotoFigureId)
 {
  const auto* Body=M->Night->Glimpses->ControlledPhotoBody(I.Id);Rendered=I.bRendered&&Body&&Body->IsVisible();
  const auto P=M->FieldCamera->Project(I.Eye-FVector(0,.5,0)),Top=M->FieldCamera->Project(I.Eye+FVector(0,.1,0)),Bottom=M->FieldCamera->Project(I.Eye-FVector(0,1.1,0));
  const FVector RayFrom=M->FieldCamera->PhotoLoc,RayTo=S47Three::ToUE(I.Eye-FVector(0,.5,0));
  FHitResult Hit;FCollisionQueryParams Params(SCENE_QUERY_STAT(FreeformPhotoFixtureSight),true);Params.AddIgnoredActor(M->Player);
  const bool Blocked=M->Web->GetWorld()->LineTraceSingleByChannel(Hit,RayFrom,RayTo,ECC_Visibility,Params);
  S47J::Set(O,TEXT("rayFromUE"),RayFrom.ToString());S47J::Set(O,TEXT("rayToUE"),RayTo.ToString());S47J::Set(O,TEXT("rayBlocked"),Blocked);
  S47J::Set(O,TEXT("firstHitActor"),Hit.GetActor()?Hit.GetActor()->GetPathName():FString());S47J::Set(O,TEXT("firstHitComponent"),Hit.Component.IsValid()?Hit.Component->GetPathName():FString());
  S47J::Set(O,TEXT("bodyComponent"),Body?Body->GetPathName():FString());S47J::Set(O,TEXT("firstHitIsBody"),Blocked&&Hit.Component.Get()==Body);
  S47J::Set(O,TEXT("hitDistance"),Blocked?double(Hit.Distance):-1.);S47J::Set(O,TEXT("startPenetrating"),Hit.bStartPenetrating);S47J::Set(O,TEXT("impactPointUE"),Hit.ImpactPoint.ToString());
  if(Body)
  {
   S47J::Set(O,TEXT("bodyCollision"),int32(Body->GetCollisionEnabled()));S47J::Set(O,TEXT("bodyVisibilityResponse"),int32(Body->GetCollisionResponseToChannel(ECC_Visibility)));
   const FBox Box=Body->Bounds.GetBox();FBox2D Bounds(ForceInit);bool Front=true;
   for(int32 C=0;C<8;++C)
   {
    const FVector Corner((C&1)?Box.Max.X:Box.Min.X,(C&2)?Box.Max.Y:Box.Min.Y,(C&4)?Box.Max.Z:Box.Min.Z);
    const auto Q=M->FieldCamera->Project(S47Three::ToThree(Corner));Front&=Q.bFront;Bounds+=FVector2D(Q.U,Q.V);
   }
   S47J::Set(O,TEXT("boundsAllInFront"),Front);S47J::Set(O,TEXT("boundsMinUV"),Bounds.Min.ToString());S47J::Set(O,TEXT("boundsMaxUV"),Bounds.Max.ToString());
  }

  S47J::Set(O,TEXT("u"),P.U);S47J::Set(O,TEXT("v"),P.V);S47J::Set(O,TEXT("inFront"),P.bFront);S47J::Set(O,TEXT("topV"),Top.V);S47J::Set(O,TEXT("bottomV"),Bottom.V);S47J::Set(O,TEXT("frameHeight"),FMath::Abs(Bottom.V-Top.V));break;
 }
 S47J::Set(O,TEXT("renderedControlledBody"),Rendered);Evidence.Add(MakeShared<FJsonValueObject>(O));
 UE_LOG(LogTemp,Display,TEXT("S47 photo fixture: %s"),*S47J::Write(O));
}
void FS47FreeformTest::Step(double Dt)
{
 if(bDone)return;
#if !UE_BUILD_SHIPPING
#if WITH_EDITOR && PLATFORM_LINUX
 if(!bInit && (FParse::Param(FCommandLine::Get(),TEXT("S47OldZones"))
                || FCString::Stristr(FCommandLine::Get(),TEXT("-S47OldZones"))))
 {
  const TCHAR* Args301=FCommandLine::Get();
  TArray<FString> Words301,Flags301;FCommandLine::Parse(Args301,Words301,Flags301);
  TArray<FString> Need301={TEXT("S47Freeform"),TEXT("S47FreeformTest"),TEXT("S47ServiceArrayTest"),
   TEXT("S47OldZones"),TEXT("S47S03Mounted"),TEXT("S47NoStartup"),TEXT("S47Relaunched"),TEXT("game"),TEXT("unattended")};
  FString User301;
  bool Safe301=FParse::Value(Args301,TEXT("UserDir="),User301)&&User301.StartsWith(TEXT("/tmp/s47-array-"),ESearchCase::CaseSensitive)
   &&User301.Len()==23&&FPaths::GetPath(User301)==TEXT("/tmp")&&!User301.Contains(TEXT(".."))&&!User301.Contains(TEXT("\\"));
  for(const FString& Word301:Words301)
   if(Word301.StartsWith(TEXT("/S47")) || Word301.StartsWith(TEXT("/UserDir"))
    || Word301.StartsWith(TEXT("/ExecCmds")) || Word301.StartsWith(TEXT("/ini:"))) Safe301=false;
  Need301.Add(TEXT("UserDir=")+User301);
  for(const FString& Flag301:Flags301)
   if(!Need301.RemoveSingle(Flag301)&&(Flag301.StartsWith(TEXT("S47"))||Flag301.StartsWith(TEXT("UserDir"))
      ||Flag301.StartsWith(TEXT("ExecCmds"))||Flag301.StartsWith(TEXT("ini:"))))Safe301=false;
  const FString Saved301=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("FreeformTest"));
  FString Dir301=FPaths::GetPath(Saved301);
  struct stat Stat301{};
  Safe301=Safe301&&Need301.IsEmpty()&&Saved301.Equals(User301/TEXT("Saved/FreeformTest"),ESearchCase::CaseSensitive)
    &&!Saved301.Contains(TEXT(".."))&&::lstat(TCHAR_TO_UTF8(*Saved301),&Stat301)<0&&errno==ENOENT;
  while(Safe301)
  {
   Safe301=::lstat(TCHAR_TO_UTF8(*Dir301),&Stat301)==0&&S_ISDIR(Stat301.st_mode)&&Stat301.st_uid==::geteuid();
   if(Dir301.Equals(User301,ESearchCase::CaseSensitive))break;
   Safe301=Safe301&&Dir301.Len()>User301.Len();Dir301=FPaths::GetPath(Dir301);
  }
  if(!Safe301||::mkdir(TCHAR_TO_UTF8(*Saved301),0700)!=0)
  {
   bDone=true;UE_LOG(LogTemp,Display,TEXT("S47 Freeform result FAIL: unsafe old-zone service fixture"));
   FPlatformMisc::RequestExitWithStatus(false,1);return;
  }
 }
#endif
 const bool Eligibility=FParse::Param(FCommandLine::Get(),TEXT("S47RecordingEligibilityTest"));
 const bool Payout=FParse::Param(FCommandLine::Get(),TEXT("S47PayoutTest"));
 const bool Board976=FParse::Param(FCommandLine::Get(),TEXT("S47RadioBoardWalk"));
 const bool ShopEdit=FParse::Param(FCommandLine::Get(),TEXT("S47SouvenirEdit"));
 const bool ShopProbe=ShopEdit||FParse::Param(FCommandLine::Get(),TEXT("S47SouvenirStock"));
 const bool Moved811=FParse::Param(FCommandLine::Get(),TEXT("S47DaleDeskWalk"));
 const bool Return811=Moved811||FParse::Param(FCommandLine::Get(),TEXT("S47DaleDeskReturn"));
 const bool Desk803=FParse::Param(FCommandLine::Get(),TEXT("S47DaleDeskAudit"));
 const bool LampEdit=FParse::Param(FCommandLine::Get(),TEXT("S47SafeLampEdit"));
 const bool LampProbe=LampEdit||FParse::Param(FCommandLine::Get(),TEXT("S47SafeLampStock"));
 if(!bInit&&(Board976||Return811||Desk803||LampProbe||ShopProbe||FParse::Param(FCommandLine::Get(),TEXT("S47VisitorRestore"))))
 {
  const TCHAR* Line=FCommandLine::Get();
  FString Profile;TArray<FString> Tokens,Switches;FCommandLine::Parse(Line,Tokens,Switches);
  TArray<FString> Required={TEXT("S47Freeform"),TEXT("S47FreeformTest"),TEXT("S47GarageStartTest"),TEXT("S47VisitorRestore"),TEXT("S47Relaunched"),TEXT("S47NoStartup")};
  if(LampProbe)Required={TEXT("S47Freeform"),TEXT("S47FreeformTest"),TEXT("S47Relaunched"),TEXT("S47NoStartup"),LampEdit?TEXT("S47SafeLampEdit"):TEXT("S47SafeLampStock")};
  if(ShopProbe)Required={TEXT("S47Freeform"),TEXT("S47FreeformTest"),TEXT("S47Relaunched"),TEXT("S47NoStartup"),ShopEdit?TEXT("S47SouvenirEdit"):TEXT("S47SouvenirStock")};
  if(Return811)Required={TEXT("S47Freeform"),TEXT("S47FreeformTest"),TEXT("S47Relaunched"),TEXT("S47NoStartup"),Moved811?TEXT("S47DaleDeskWalk"):TEXT("S47DaleDeskReturn")};
  if(Desk803)Required={TEXT("S47Freeform"),TEXT("S47FreeformTest"),TEXT("S47Relaunched"),TEXT("S47NoStartup"),TEXT("S47DaleDeskAudit")};
  if(Board976)Required={TEXT("S47Freeform"),TEXT("S47FreeformTest"),TEXT("S47Relaunched"),TEXT("S47NoStartup"),TEXT("S47RadioBoardWalk")};
  int32 Profiles=0;bool Only=true;
  if(Board976||LampProbe||Desk803||Return811)
  {
#if WITH_EDITOR && PLATFORM_LINUX
   Only=FParse::Param(Line,TEXT("game"));
   for(const FString& Word:Tokens)
    if(Word.StartsWith(TEXT("/S47"))||Word.StartsWith(TEXT("/UserDir"))||Word.StartsWith(TEXT("/ExecCmds"))||Word.StartsWith(TEXT("/ini:")))Only=false;
#else
   Only=false;
#endif
  }
  for(const FString& Flag:Switches)
  {
   if(Board976&&Flag.StartsWith(TEXT("Board")))Only=false;
   if((Board976||LampProbe||Desk803||Return811)&&Flag.StartsWith(TEXT("ini:")))Only=false;
   if(Flag.StartsWith(TEXT("UserDir=")))++Profiles;
   else if(Flag.StartsWith(TEXT("S47")))Only&=Required.RemoveSingle(Flag)==1;
   else if(Flag.StartsWith(TEXT("Ticker"))||Flag.StartsWith(TEXT("ExecCmds=")))Only=false;
  }
  const FString Target=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("FreeformTest"));
  IFileManager& Files=IFileManager::Get();
  if(!Only||!Required.IsEmpty()||Profiles!=1||!FParse::Param(Line,TEXT("unattended"))
     ||!FParse::Value(Line,TEXT("UserDir="),Profile)||!Profile.StartsWith(Board976?TEXT("/tmp/s47-ambr-"):(Return811||Desk803)?TEXT("/tmp/s47-desk-"):LampProbe?TEXT("/tmp/s47-lamp-"):ShopProbe?TEXT("/tmp/s47-shop-"):TEXT("/tmp/s47-leaf-"),ESearchCase::CaseSensitive)
     ||Profile.Len()!=22||Profile.Right(8).Contains(TEXT("/"))||Profile.Contains(TEXT(".."))||Profile.Contains(TEXT("\\"))
     ||!Target.Equals(Profile/TEXT("Saved/FreeformTest"),ESearchCase::CaseSensitive)||!Files.DirectoryExists(*Profile)
     ||Files.IsSymlink(*Profile)||Files.IsSymlink(*(Profile/TEXT("Saved")))||Files.IsSymlink(*Target)
     ||Files.DirectoryExists(*Target)||Files.FileExists(*Target)||!Files.MakeDirectory(*Target,true))
  {
   UE_LOG(LogTemp,Error,TEXT("Route test needs an exclusive fresh temporary profile"));
   bDone=true;FPlatformMisc::RequestExitWithStatus(false,1);return;
  }
 }
#if WITH_EDITOR && PLATFORM_LINUX
 if(Board976)
 {
  // Isolated case 0. Keep the default clock, controls, door latch, walking boxes and counter.
  if(!bInit){bInit=true;Root=FPaths::ProjectSavedDir()/TEXT("FreeformTest");}
  Age+=FMath::Min(Dt,.2);
  if(Age>60.){Finish(false,FString::Printf(TEXT("radio board timeout stage %d"),Stage));return;}
  if(Hold>0.){Hold-=Dt;return;}
  if(!M||!M->Flow||M->Flow->bStarting||M->Flow->bRestoringNow||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()
     ||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->Inter||!M->UI||!M->World||!M->Hud)return;
  auto& A=*M->Player;
  const double Hour=M->Freeform->Clock()/3600.;
  if(!M->Flow->bDevRun||!M->IsFreeform()||M->World->bDriving||M->World->bBusy||!(Hour>=8.&&Hour<9.))
  {Finish(false,TEXT("radio board needs fresh on-foot Freeform at eight"));return;}
  if(Stage==0)
  {
   if(Age<3.)return;
   M->UI->Close(true);M->World->PlaceTruck(TEXT("diner"));M->World->Enter(TEXT("diner"));Go(1,1.);return;
  }
  TOptional<double> X;
  FVector Stand,Face,Door;
  const FString Key=TEXT("radioLobbyDoor");
  bool Open=false;
  if(M->World->Area!=TEXT("diner")||M->Web->Area()!=TEXT("diner")||!M->Web->TownLevel
     ||!M->Web->TownLevel->ReadRadioBoard(X)||!X.IsSet()||FMath::Abs(X.GetValue()-3.65)>.00001
     ||!S47TownRemodel::Point(TEXT("radio"),TEXT("radio_board"),Stand,&Face)
     ||!Stand.Equals(FVector(8023.65,4.442167,2030.55),.00001)||!Face.Equals(Stand+FVector(0,1.5,-.82),.00001)
     ||!S47TownRemodel::DoorMiddle(TEXT("radio"),TEXT("E1"),Door)||!Door.Equals(FVector(8020.15,4.442167,2031.4),.00001)
     ||!S47CalicheAccess::SameDoor(TEXT("Radio"),Key)||!S47TownRemodel::DoorOpen(TEXT("radio"),TEXT("E1"),Open)
     ||Open!=S47CalicheAccess::IsOpen(Key)||Open!=(Stage>=3))
  {Finish(false,TEXT("radio board +5 cm, E1 or active area mismatch"));return;}
  int32 Boxes=0;
  for(const auto& Box:M->Web->Colliders())if(Box.Id==TEXT("access:door:Radio"))
  {
   if(Box.bEnabled==Open){Finish(false,TEXT("E1 blocker out of sync"));return;}
   ++Boxes;
  }
  if(Boxes!=1||(Stage<7&&(!A.IsActive()||!A.OnUse||M->ModalOpen())))
  {Finish(false,TEXT("E1 blocker count or unavailable player"));return;}
  auto Aim=[&](const FVector& V)
  {
   const FVector To=V-FVector(A.Pos.X,A.FloorY+A.Eye,A.Pos.Z);
   A.Yaw=FMath::Atan2(-To.X,-To.Z);A.Pitch=FMath::Atan2(To.Y,FVector2D(To.X,To.Z).Size());
  };
  auto Near=[&](double Px,double Pz){return FVector2D(A.Pos.X-Px,A.Pos.Z-Pz).Size()<.025&&A.Walkable(A.Pos.X,A.Pos.Z);};
  auto Inside=[&]()
  {
   FString Room;
   return S47CalicheAccess::RoomAt(A.Pos,Room)&&Room==TEXT("Radio")&&FMath::Abs(A.FloorY-Stand.Y)<.03;
  };
  if(Stage==1)
  {
   A.Place(8019.,Door.Z,-UE_DOUBLE_HALF_PI);
   Aim(Door+FVector(0,1.35,-.375));Go(2,.5);return;
  }
  if(Stage==2)
  {
   const FString Pick=M->Inter->Pick(A.EyeUE(),A.ForwardUE());
   if(!Check(Near(8019.,Door.Z)&&Pick==TEXT("access:Radio")&&A.FocusedId()==Pick,
      TEXT("ED976 closed E1 exterior eye and focus ")+Pick))return;
   A.OnUse(Pick);Go(3,.45);return;
  }
  if(Stage==3)
  {
   if(!Check(Near(8019.,Door.Z)&&Open&&!A.TestMove,TEXT("ED976 E1 opened by player outside")))return;
   A.Yaw=-UE_DOUBLE_HALF_PI;A.Pitch=0.;A.TestMove=FVector2D(0,-1);Go(4);return;
  }
  if(Stage==4||Stage==5)
  {
   const bool Across=Stage==4;
   const double Gap=Across?Stand.X-A.Pos.X:A.Pos.Z-Stand.Z;
   const double Drift=Across?A.Pos.Z-Door.Z:A.Pos.X-Stand.X;
   if(!A.TestMove||Age-At>12.||FMath::Abs(Drift)>.025||Gap<-.02||!A.Walkable(A.Pos.X,A.Pos.Z))
   {Finish(false,TEXT("ED976 off E1 aisle or stopped"));return;}
   if(Gap>.012)
   {
    A.TestMove=FVector2D(0,-FMath::Min(1.,Gap/.35));return;
   }
   A.TestMove.Reset();
   if(!Check(Inside()&&Near(Stand.X,Across?Door.Z:Stand.Z),FString::Printf(TEXT("ED976 %s x=%.4f z=%.4f floor=%.6f"),
     Across?TEXT("crossed E1"):TEXT("at board"),A.Pos.X,A.Pos.Z,A.FloorY)))return;
   if(Across){A.Yaw=0.;A.TestMove=FVector2D(0,-1);Go(5);return;}
   Aim(Face);Go(6,.45);return;
  }
  if(!Near(Stand.X,Stand.Z)||!Inside()||A.TestMove){Finish(false,TEXT("ED976 left board"));return;}
  if(Stage==6)
  {
   const FString Pick=M->Inter->Pick(A.EyeUE(),A.ForwardUE());
   if(!Check(Pick==TEXT("ff:town:radio")&&A.FocusedId()==Pick&&!M->Hud->ModalWidget().IsValid()
     &&M->Inter->LabelOf(Pick)==TEXT("1420 AM / tips and requests"),
     FString::Printf(TEXT("ED976 open counter eye and focus %s hour=%.5f"),*Pick,Hour)))return;
   A.OnUse(Pick);Go(7,.45);return;
  }
  const auto Panel=M->Hud->ModalWidget();
  if(!Check(Stage==7&&M->ModalOpen()&&Panel.IsValid()&&PhotoButtonText(Panel.ToSharedRef(),TEXT("1420 AM / LOBBY"))
    &&PhotoButtonText(Panel.ToSharedRef(),TEXT("USED RADIO PARTS AND BATTERIES"))&&PhotoButtonText(Panel.ToSharedRef(),TEXT("Leave")),
    TEXT("ED976 lobby panel, open parts shelf and Leave")))return;
  Finish(true,TEXT("radio E1 walk and lobby use"));return;
 }
#endif
 if(!bInit&&Payout)
 {
  const TCHAR* Line=FCommandLine::Get();
  FString Profile;TArray<FString> Tokens,Switches;FCommandLine::Parse(Line,Tokens,Switches);
  TArray<FString> Required={TEXT("S47Freeform"),TEXT("S47FreeformTest"),TEXT("S47PhotoEconomyTest"),TEXT("S47PayoutTest"),TEXT("S47NewCases"),TEXT("S47Relaunched")};
  bool Exclusive=true;int32 Profiles=0;
  for(const FString& Flag:Switches)
  {
   if(Flag.StartsWith(TEXT("UserDir=")))++Profiles;
   else if(Flag.StartsWith(TEXT("S47")))Exclusive&=Required.RemoveSingle(Flag)==1;
   else if(Flag.StartsWith(TEXT("Ticker"))||Flag.StartsWith(TEXT("ExecCmds=")))Exclusive=false;
  }
  const FString Target=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("FreeformTest"));
  IFileManager& Files=IFileManager::Get();
  if(!Exclusive||!Required.IsEmpty()||Profiles!=1||!FParse::Param(Line,TEXT("unattended"))
     ||!FParse::Value(Line,TEXT("UserDir="),Profile)||!Profile.StartsWith(TEXT("/tmp/s47-payout-"),ESearchCase::CaseSensitive)
     ||Profile.Len()!=24||Profile.Right(8).Contains(TEXT("/"))||Profile.Contains(TEXT(".."))||Profile.Contains(TEXT("\\"))
     ||!Target.Equals(Profile/TEXT("Saved/FreeformTest"),ESearchCase::CaseSensitive)||!Files.DirectoryExists(*Profile)
     ||Files.IsSymlink(*Profile)||Files.IsSymlink(*(Profile/TEXT("Saved")))||Files.IsSymlink(*Target)
     ||Files.DirectoryExists(*Target)||Files.FileExists(*Target)||!Files.MakeDirectory(*Target,true))
  {
   UE_LOG(LogTemp,Error,TEXT("Payout test requires exclusive fresh temporary profile and live case rules"));
   bDone=true;FPlatformMisc::RequestExitWithStatus(false,1);return;
  }
 }
 if(Eligibility||FParse::Param(FCommandLine::Get(),TEXT("S47RecordingFaultTest")))
 {
  if(!bInit)
  {
   bInit=true;
   const TCHAR* Line=FCommandLine::Get();
   TArray<FString> Tokens,Switches;FCommandLine::Parse(Line,Tokens,Switches);
   FString User;int32 Selections=0,Profiles=0;bool Only=true;
   for(const FString& Flag:Switches)
   {
    if(Flag.Equals(Eligibility?TEXT("S47RecordingEligibilityTest"):TEXT("S47RecordingFaultTest"),ESearchCase::IgnoreCase))++Selections;
    else if(Flag.StartsWith(TEXT("UserDir=")))++Profiles;
    else if(Flag.StartsWith(TEXT("Ticker"))||(Flag.StartsWith(TEXT("S47"))&&Flag!=TEXT("S47Freeform")
      &&Flag!=TEXT("S47FreeformTest")&&Flag!=TEXT("S47Relaunched")))Only=false;
   }
   Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("FreeformTest"));
   if(!Only||Selections!=1||Profiles!=1||!FParse::Param(Line,TEXT("unattended"))||!FParse::Param(Line,TEXT("S47Freeform"))
      ||!FParse::Param(Line,TEXT("S47FreeformTest"))||!FParse::Value(Line,TEXT("UserDir="),User)
      ||!User.StartsWith(Eligibility?TEXT("/tmp/s47-choice-"):TEXT("/tmp/s47-record-"))||User.Len()!=22||User.Right(6).Contains(TEXT("/"))
      ||User.Contains(TEXT(".."))||!FPaths::IsUnderDirectory(Root,User)
      ||IFileManager::Get().DirectoryExists(*Root)||!IFileManager::Get().MakeDirectory(*Root,true))
   {
    UE_LOG(LogTemp,Error,TEXT("%s"),Eligibility?TEXT("Eligibility test requires isolated /tmp/s47-choice-XXXXXX and no other route"):TEXT("Recording fault test requires isolated /tmp/s47-record-XXXXXX and no other route"));
    bDone=true;FPlatformMisc::RequestExitWithStatus(false,1);return;
   }
  }
  Age+=FMath::Min(Dt,.2);
  if(Age>120.){Finish(false,TEXT("recording fault timeout"));return;}
  if(!M||!M->Web||!M->Web->IsLoaded()||!M->Flow||M->Flow->bStarting||M->Flow->bRestoringNow||S47Startup::Blocking()
     ||!M->Freeform||!M->Freeform->Active()||!M->World||!M->Story||!M->UI||Age<3.)return;
  auto& F=*M->Freeform;using J=FS47FreeformSession::EJobStage;
  if(!M->IsFreeform()||!M->Flow->bDevRun||M->Flow->CaseId!=0||M->World->Area!=TEXT("saro")
     ||!F.Director||!F.Field||F.Director->IsHushed()||F.PowerFault()||M->Web->DishCount()!=27)
  {Finish(false,TEXT("requires powered SARO developer case zero with active director"));return;}
  const FString Fault=TEXT("s03_failure");
  // The event name is historical. Its ordinary service rotation starts at S-05, not the training target S-03.
  const FString Dish=TEXT("S-05");
  auto Healthy=[&](){return !F.Field->HasArrayFault()&&F.AvailableDishCount()==27&&F.Field->NextServiceDish()==Dish;};
  if(Stage==0)
  {
   M->UI->Close(true);
   if(!Check(Healthy()&&F.Director->ActiveEvent().IsEmpty()&&F.SelectJob(1)&&F.CurrentJob()&&F.CurrentJob()->Source==1,
      TEXT("intact array, no active event, selected pulsar order")))return;
   F.SetAnomaly(true);F.SetPhenomenon(TEXT("time_disagreement"));
   const auto P=F.ConsoleProfile();if(!Check(P!=nullptr,TEXT("generated pulsar profile supplies tuning")))return;
   auto& Rx=M->Story->Rx;Rx.Frequency=P->F;Rx.Azimuth=(P->Az[0]+P->Az[1])/2;
   Rx.Gain=(P->Gain[0]+P->Gain[1])/2;Rx.Bandwidth=(P->Bw[0]+P->Bw[1])/2;
   if(!Check(F.PointSelected(),TEXT("production array pointing command")))return;
   Go(1);return;
  }
  const auto* Job=F.CurrentJob();
  if(!Job||Job->Source!=1||Job->Id.IsEmpty()){Finish(false,TEXT("lost pulsar card"));return;}
  const double Length=Job->bGenerated?Job->Card.Seconds:FS47Observing::Runs()[1].Seconds;
  if(Eligibility)
  {
   if(!Healthy()||F.Day()!=1||F.InTutorial()||F.Held()||!F.Director->ActiveEvent().IsEmpty()
      ||S47NightTally::Busy()||M->Web->Area()!=TEXT("saro")||!M->Flow->FreeformSaveBlock().IsEmpty()
      ||Job->Id!=TEXT("FF-D0001-J2")||Length<=2.||Restores!=0)
   {Finish(false,TEXT("requires a free incident slot, intact SARO and the first pulsar order"));return;}
   if(Stage==1)
   {
    if(M->Web->DishesMoving()){At=Age;return;}
    if(Age-At<1.5)return;
    if(!Check(Job->Stage==J::Pointed&&S47J::Num(F.Save(),TEXT("settle"))==1.,TEXT("receiver settled, no event selected")))return;
    S47RecordingProbe::Request(F.Director.Get(),true);Go(11);return;
   }
   if(Stage==11)
   {
    if(!Check(Job->Stage==J::Pointed&&S47RecordingProbe::Consume(),TEXT("s03_failure eligible before RECORD")))return;
    if(!Check(F.StartAcquisition()&&Job->Stage==J::Integrating&&Job->Elapsed==0.,TEXT("recording started without an incident")))return;
    Go(12);return;
   }
   if(Stage==12)
   {
    if(Job->Stage!=J::Integrating){Finish(false,TEXT("recording ended before probe"));return;}
    if(Job->Elapsed<1.)return;
    S47RecordingProbe::Request(F.Director.Get(),false);Go(13);return;
   }
   if(Stage==13)
   {
    if(!Check(Job->Stage==J::Integrating&&Job->Elapsed>=1.&&Job->Elapsed<Length&&S47RecordingProbe::Consume(),
       TEXT("s03_failure refused specifically at the recording gate")))return;
    Go(14);return;
   }
   if(Stage==14)
   {
    if(Job->Stage==J::Integrating)return;
    if(!Check(Job->Stage==J::Chart&&Job->Elapsed==Length,TEXT("full take reached chart without an incident")))return;
    S47RecordingProbe::Request(F.Director.Get(),true);Go(15);return;
   }
   if(!Check(Stage==15&&Job->Stage==J::Chart&&Job->Elapsed==Length&&S47RecordingProbe::Consume(),
      TEXT("s03_failure eligible again after RECORD")))return;
   Finish(true,TEXT("PARTIAL: unforced s03_failure eligibility before, during and after acquisition"));return;
  }
  if(Stage==1)
  {
   if(M->Web->DishesMoving()){At=Age;return;}
   if(Age-At<1.5||F.Held())return;
   if(!Check(Healthy()&&Job->Stage==J::Pointed&&S47J::Num(F.Save(),TEXT("settle"))==1.
     &&F.Director->TestBegin(Fault)&&F.StartAcquisition()&&Job->Stage==J::Integrating&&Job->Elapsed==0.,
     TEXT("selected s03_failure then started actual recording before first Apply")))return;
   Snapshot=F.Director->Save();S47J::Set(Snapshot,TEXT("job"),Job->Id);S47J::Set(Snapshot,TEXT("length"),Length);
   if(!Check(!S47J::Str(Snapshot,TEXT("incidentId")).IsEmpty()&&!S47J::Bool(Snapshot,TEXT("forced"))
     &&!S47J::Bool(Snapshot,TEXT("effectsApplied"),true)&&Healthy(),TEXT("pending choice released from forced mode without effects")))return;
   Go(2);return;
  }
  const auto D=F.Director->Save();
  const double Active=S47J::Num(D,TEXT("activeTime"));
  const bool Same=S47J::Str(D,TEXT("incidentId"))==S47J::Str(Snapshot,TEXT("incidentId"))
   &&S47J::Int(D,TEXT("incidentSerial"))==S47J::Int(Snapshot,TEXT("incidentSerial"))
   &&Job->Id==S47J::Str(Snapshot,TEXT("job"))&&Length==S47J::Num(Snapshot,TEXT("length"));
  if(!Same){Finish(false,TEXT("changed incident or recording"));return;}
  if(Job->Stage==J::Integrating)
  {
   if(!Healthy()||F.Director->ActiveEvent()!=Fault||S47J::Bool(D,TEXT("forced"))||S47J::Bool(D,TEXT("effectsApplied"),true)
      ||S47J::Bool(D,TEXT("owedArray"))||S47J::Num(D,TEXT("age"),-1)!=0.)
   {Finish(false,TEXT("pending hardware fault advanced, vanished or interrupted the take"));return;}
   if(Stage==2&&Job->Elapsed>=1.)
   {
    if(!Check(Active>S47J::Num(Snapshot,TEXT("activeTime"))+.5&&Job->Elapsed<Length&&M->Flow->FreeformSaveBlock().IsEmpty(),
       TEXT("director and take advanced together without applying the pending fault")))return;
    S47J::Set(Snapshot,TEXT("before"),Job->Elapsed);S47J::Set(Snapshot,TEXT("beforeActive"),Active);
    if(!Restore(TEXT("recording-pending-s03")))return;
    const auto* Loaded=M->Freeform->CurrentJob();
    if(!Check(Loaded&&Loaded->Stage==J::Integrating&&Loaded->Id==S47J::Str(Snapshot,TEXT("job"))
       &&FMath::IsNearlyEqual(Loaded->Elapsed,S47J::Num(Snapshot,TEXT("before")),.00001)
       &&M->Freeform->Director&&M->Freeform->Director->ActiveEvent()==Fault,
       TEXT("synchronous Flow reload retained the exact in-progress acquisition and pending fault")))return;
    Go(3);return;
   }
   const double Before=S47J::Num(Snapshot,TEXT("before"));
   if(Stage==3)
   {
    if(!Check(Restores==1&&Job->Elapsed>=Before-.00001&&Job->Elapsed<Length&&Active>=S47J::Num(Snapshot,TEXT("beforeActive"))-.00001,
       TEXT("disk Continue retained the same pending choice and partial take")))return;
    Go(4);return;
   }
   if(Stage==4&&Job->Elapsed>=Before+1.)
   {
    if(!Check(Active>S47J::Num(Snapshot,TEXT("beforeActive"))+.5,TEXT("director and take advanced again after Continue, all 27 still remote")))return;
    Go(5);
   }
   return;
  }
  if(!Check(Stage==5&&Job->Stage==J::Chart&&Job->Elapsed==Length&&Length>2.&&Restores==1
    &&F.Director->ActiveEvent().IsEmpty()&&S47J::Bool(D,TEXT("owedArray"))&&F.Field->HasArrayFault()
    &&F.Field->ServiceDishId()==Dish&&F.Field->ServiceDishIndex()!=INDEX_NONE&&F.AvailableDishCount()==26,
    TEXT("full take reached chart and the same pending incident isolated S-05 at completion")))return;
  for(int32 I=0;I<27;++I)if(M->Web->DishRemoteAvailable(I)!=(M->Web->DishId(I)!=Dish))
  {Finish(false,TEXT("per-dish remote mask mismatch"));return;}
  Finish(true,TEXT("PARTIAL: pending s03_failure held through recording and disk Continue, released at chart"));return;
 }
 // Separate process only. Do not enter the legacy journey driver or override any live gate.
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TickerLiveTest")))
 {
  FString CarrierArg;
  const bool DriveProbe=FParse::Param(FCommandLine::Get(),TEXT("TickerDrive"));
  const bool DrivePhoto=FParse::Param(FCommandLine::Get(),TEXT("TickerDrivePhoto"));
  const bool BlockTest=FParse::Param(FCommandLine::Get(),TEXT("TickerBlock"));
  const bool CarrierTest=FParse::Value(FCommandLine::Get(),TEXT("-TickerCarrier="),CarrierArg);
  const bool RadioProbe=FParse::Param(FCommandLine::Get(),TEXT("TickerReturnRadio"));
  const bool WindowProbe=FParse::Param(FCommandLine::Get(),TEXT("TickerReturnWindow"));
  const bool PrintProbe=FParse::Param(FCommandLine::Get(),TEXT("TickerReturnPrint"));
  const bool ReturnProbe=PrintProbe||RadioProbe||WindowProbe||FParse::Param(FCommandLine::Get(),TEXT("TickerReturn"));
  const bool BigTest=FParse::Param(FCommandLine::Get(),TEXT("TickerBig"));
  const bool FollowTest=FParse::Param(FCommandLine::Get(),TEXT("TickerFollow"));
  FString SkipCase;FParse::Value(FCommandLine::Get(),TEXT("-TickerSkip="),SkipCase);
  FString PhotoCase;FParse::Value(FCommandLine::Get(),TEXT("-TickerPhoto="),PhotoCase);
  const bool ActivePhoto=PhotoCase==TEXT("ActivePhoto");
  FString PointCase;FParse::Value(FCommandLine::Get(),TEXT("-TickerPoint="),PointCase);
  const bool EdgeShift=FParse::Param(FCommandLine::Get(),TEXT("TickerEdgeShift"));
  const bool RoadEdit=FParse::Param(FCommandLine::Get(),TEXT("TickerRoadEdit"));
  const bool RoadWider=FParse::Param(FCommandLine::Get(),TEXT("TickerRoadWider"));
  const bool RoadStock=FParse::Param(FCommandLine::Get(),TEXT("TickerRoadStock"));
  const bool North=PointCase==TEXT("saro_north");
  const bool FenceCycle965=FParse::Param(FCommandLine::Get(),TEXT("TickerFenceCycle"));
  const bool RoadCycle=FParse::Param(FCommandLine::Get(),TEXT("TickerRoadCycle"));
  const bool Arc=PointCase==TEXT("substation_fence"),Culvert=PointCase==TEXT("culvert_east");
  const bool T02=Arc||Culvert,Alarm=North||T02;
  const bool Pole=PointCase==TEXT("caliche_pole"),Edge=PointCase==TEXT("caliche_edge"),TownPoint=Pole||Edge;
  const bool Bearing=PointCase==TEXT("mile_post_7"),RoadPoint=T02||Bearing||TownPoint;
  const bool Triangle=Bearing||Pole,AirPoint=Triangle||Edge;
  const bool Apron=PointCase==TEXT("array_apron"),ArroyoPoint=PointCase==TEXT("arroyo_bend"),OncePoint=Apron||ArroyoPoint;
  const int32 PointSeed=BigTest?6938:CarrierTest?FCString::Atoi(*CarrierArg):Apron?133:ArroyoPoint?398:Pole?85:Edge?221:Bearing?164:Arc?58:Culvert?69:North?7:PointCase==TEXT("windmill_pad")?39:PointCase==TEXT("barn_yard")?65:PointCase==TEXT("gate_west")?1211:1;
  if(!bInit)
  {
   bInit=true;
   const TCHAR* Line=FCommandLine::Get();
   FString User;
   TArray<FString> Tokens,Switches;FCommandLine::Parse(Line,Tokens,Switches);
   // Strip only this exact opt-in from these local lists. The existing exclusive fixture still validates all other args.
   // Only the exact opt-in and this one T02 fixture. Keep the regular command guard below.
   if(FenceCycle965||FCString::Stristr(Line,TEXT("TickerFenceCycle")))
   {
    int32 Args965=0;
    for(const FString& Word965:Tokens)
     if(Word965.StartsWith(TEXT("Ticker"))||Word965.StartsWith(TEXT("/Ticker")))++Args965;
    if(!FenceCycle965||!Arc||Args965!=2||!Switches.Contains(FString(TEXT("TickerPoint=substation_fence")))
       ||Tokens.Remove(FString(TEXT("TickerFenceCycle")))!=1||Switches.Remove(FString(TEXT("TickerFenceCycle")))!=1)
    {Finish(false,TEXT("fence cycle requires exactly one substation_fence fixture"));return;}
   }
   if(RoadCycle&&(!Bearing||Tokens.Remove(FString(TEXT("TickerRoadCycle")))!=1
      ||Switches.Remove(FString(TEXT("TickerRoadCycle")))!=1
      ||!Switches.ContainsByPredicate([](const FString& Arg){return Arg.StartsWith(TEXT("TickerRoad"));})))
   {Finish(false,TEXT("road area cycle requires exactly one road fixture"));return;}
   int32 SkipArgs=0;
   for(const FString& Flag:Switches)if(Flag.StartsWith(TEXT("TickerSkip")))++SkipArgs;
   const bool KnownSkip=SkipCase==TEXT("LeadSame")||SkipCase==TEXT("LeadNext")
     ||SkipCase==TEXT("ActiveSame")||SkipCase==TEXT("ActiveNext");
   bool Exclusive=SkipArgs==0?SkipCase.IsEmpty():SkipArgs==1&&KnownSkip;
   int32 PhotoArgs=0;
   for(const FString& Flag:Switches)if(Flag.StartsWith(TEXT("TickerPhoto")))++PhotoArgs;
   Exclusive&=PhotoArgs==0?PhotoCase.IsEmpty():PhotoArgs==1&&ActivePhoto&&SkipArgs==0;
   int32 PointArgs=0;
   for(const FString& Flag:Switches)if(Flag.StartsWith(TEXT("TickerPoint")))++PointArgs;
   Exclusive&=PointArgs==0?PointCase.IsEmpty():PointArgs==1&&PointSeed!=1&&SkipArgs==0&&PhotoArgs==0;
   int32 FollowArgs=0;
   for(const FString& Flag:Switches)if(Flag.StartsWith(TEXT("TickerFollow")))++FollowArgs;
   Exclusive&=FollowTest?FollowArgs==1&&SkipArgs==0&&PhotoArgs==0&&PointArgs==0:FollowArgs==0;
   int32 BigArgs=0,ReturnArgs=0,AllTickerArgs=0;
   for(const FString& Flag:Switches)
   {
    if(Flag.StartsWith(TEXT("Ticker")))++AllTickerArgs;
    if(Flag.StartsWith(TEXT("TickerReturn")))++ReturnArgs;
    if(Flag.StartsWith(TEXT("TickerBig")))++BigArgs;
   }
   // Parse also includes de-prefixed switches in Tokens. Keep the moved fixture exclusive.
   int32 EdgeShiftArgs=0,EdgeTickerTokens=0,RoadArgs=0;
   for(const FString& Token:Tokens)
   {
    if(Token.StartsWith(TEXT("TickerEdgeShift")))++EdgeShiftArgs;
    if(Token.StartsWith(TEXT("TickerRoad")))++RoadArgs;
    if(Token.StartsWith(TEXT("Ticker")))++EdgeTickerTokens;
   }
   if(RoadEdit||RoadWider||RoadStock||RoadArgs)
    Exclusive&=(int32(RoadEdit)+int32(RoadWider)+int32(RoadStock)==1)&&Bearing&&RoadArgs==1&&EdgeTickerTokens==2&&AllTickerArgs==2&&PointArgs==1
       &&Switches.Contains(FString(RoadEdit?TEXT("TickerRoadEdit"):RoadWider?TEXT("TickerRoadWider"):TEXT("TickerRoadStock")))
       &&Switches.Contains(FString(TEXT("TickerPoint=mile_post_7")));
   if(EdgeShift||EdgeShiftArgs)
    Exclusive&=EdgeShift&&Edge&&EdgeShiftArgs==1&&EdgeTickerTokens==2&&AllTickerArgs==2&&PointArgs==1
       &&Switches.Contains(FString(TEXT("TickerEdgeShift")))&&Switches.Contains(FString(TEXT("TickerPoint=caliche_edge")));
   Exclusive&=ReturnProbe?ReturnArgs==1&&AllTickerArgs==1:ReturnArgs==0;
   Exclusive&=BigTest?BigArgs==1&&AllTickerArgs==1:BigArgs==0;
   int32 DriveArgs=0,DrivePhotoArgs=0;
   for(const FString& Flag:Switches)if(Flag.StartsWith(TEXT("TickerDrive")))
   {
    if(Flag.Equals(TEXT("TickerDrivePhoto"),ESearchCase::IgnoreCase))++DrivePhotoArgs;
    else if(Flag.Equals(TEXT("TickerDrive"),ESearchCase::IgnoreCase))++DriveArgs;
    else Exclusive=false;
   }
   Exclusive&=DrivePhoto?DrivePhotoArgs==1&&DriveProbe:DrivePhotoArgs==0;
   Exclusive&=DriveProbe?DriveArgs==1&&CarrierTest&&CarrierArg==TEXT("41472"):DriveArgs==0;
   int32 BlockArgs=0;
   for(const FString& Flag:Switches)if(Flag.StartsWith(TEXT("TickerBlock")))++BlockArgs;
   Exclusive&=BlockTest?BlockArgs==1&&AllTickerArgs==2&&CarrierTest&&CarrierArg==TEXT("41472")&&!DriveProbe&&!DrivePhoto:BlockArgs==0;
   int32 CarrierArgs=0;
   for(const FString& Flag:Switches)if(Flag.StartsWith(TEXT("TickerCarrier")))++CarrierArgs;
   Exclusive&=CarrierTest?CarrierArgs==1&&FollowArgs==0&&PointArgs==0&&PhotoArgs==0&&SkipArgs==0
      &&(CarrierArg==TEXT("41472")||CarrierArg==TEXT("56318")):CarrierArgs==0;
   for(const FString& Flag:Switches)
    if(Flag.StartsWith(TEXT("S47"))&&!Flag.Equals(TEXT("S47TickerLiveTest"),ESearchCase::IgnoreCase)
       &&!Flag.Equals(TEXT("S47FreeformTest"),ESearchCase::IgnoreCase)&&!Flag.Equals(TEXT("S47Freeform"),ESearchCase::IgnoreCase)
       &&!Flag.Equals(TEXT("S47Relaunched"),ESearchCase::IgnoreCase))Exclusive=false;
   Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("FreeformTest"));
   if(!Exclusive||!FParse::Param(Line,TEXT("unattended"))||!FParse::Param(Line,TEXT("S47Freeform"))
      ||!FParse::Param(Line,TEXT("S47FreeformTest"))||!FParse::Value(Line,TEXT("UserDir="),User)
      ||!User.StartsWith(TEXT("/tmp/s47-ticker-"))||User.Len()!=22||User.Right(6).Contains(TEXT("/"))
      ||User.Contains(TEXT(".."))||!FPaths::IsUnderDirectory(Root,User)
      ||IFileManager::Get().DirectoryExists(*Root)||!IFileManager::Get().MakeDirectory(*Root,true))
   {
    UE_LOG(LogTemp,Error,TEXT("S47 ticker test rejected: use only -unattended -S47Freeform -S47FreeformTest -S47TickerLiveTest and a fresh /tmp/s47-ticker-XXXXXX profile"));
    bDone=true;FPlatformMisc::RequestExitWithStatus(false,1);return;
   }
  }
  Age+=FMath::Min(Dt,.2);
  if(Age>(BigTest?230.:DriveProbe&&Stage>=82?160.:75.)){Finish(false,FString::Printf(TEXT("ticker timeout waiting for stage %d"),Stage));return;}
  if(!M||!M->Web||!M->Web->IsLoaded()||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()
     ||!M->Freeform||!M->Freeform->Active()||!M->World||!M->UI||!M->Player)return;
  if(!M->IsFreeform()||!M->Flow->bDevRun||M->Flow->CaseId!=0)
  {Finish(false,TEXT("requires isolated Freeform developer case zero"));return;}
  auto& F=*M->Freeform;
  const FString Id=TEXT("ft_outpost_horizon_light");
  const FString Source=TEXT("ufo:")+Id;
  const auto JoinedFieldRow=[](const FString& Rule,const FString& Subject,S47LoudSlots::ESys Slot,int32 Night,bool Photo)
  {
   const auto Book=S47NightPage::Collect();
   const FString SlotKey=FString::Printf(TEXT("%s:%s"),S47LoudSlots::SysName(Slot),*Rule);
   if(Book.Night!=Night||!Book.Granted.Contains(SlotKey))return false;
   const auto Records=Book.Gaze.FilterByPredicate([&](const S47Gaze::FRecord& G){return G.Night==Night&&G.Id==Subject;});
   if(Records.Num()!=1||Records[0].Verdict!=S47Gaze::EVerdict::Seen)return false;
   const auto Lines=S47NightPage::Build(Book).FilterByPredicate([&](const S47NightPage::FRow& R)
    {return R.Id==Rule||R.Id==Subject;});
   return Lines.Num()==1&&Lines[0].Id==Rule&&Lines[0].bStarted&&Lines[0].bEnded&&Lines[0].bGaze
      &&Lines[0].Claim==S47NightPage::EClaim::Claimed&&Lines[0].Verdict==S47Gaze::EVerdict::Seen
      &&Lines[0].Secs==Records[0].Secs&&Lines[0].bPhoto==Photo&&(Photo?Lines[0].Secs<S47Gaze::SeenSecs:Lines[0].Secs>=S47Gaze::SeenSecs);
  };
  const auto Sys=S47LoudSlots::ESys::Light;
  const bool Lead=FS47FieldTicker::Busy(),Up=FS47HiveFieldManifest::Active();
  const bool Own=S47NightTally::Owns(Sys,Id);
  if(ReturnProbe)
  {
   using K=FS47SaroMoved::EKind;
   constexpr int32 Previous=23,Next=24;
   const FString Subject=TEXT("lure:barn_yard"),Finding=TEXT("field_manifest_d23_barn_yard");
   if(Stage==0)
   {
    if(Age<3.)return;
    FString Text;
    if(!Check(F.Day()==1&&!Lead&&!Up&&FFileHelper::LoadFileToString(Text,*(FPaths::ProjectSavedDir()/TEXT("CarrierProof.json"))),
       TEXT("fresh profile and existing Carrier save")))return;
    const auto Disk=S47J::Read(Text);
    if(!Disk){Finish(false,TEXT("missing or corrupt Carrier save"));return;}
    const auto Session=S47J::Obj(Disk,TEXT("freeform"));
    const auto MovedState=S47J::Obj(S47J::Obj(Session,TEXT("indoorDread")),TEXT("moved"));
    if(!Check(Session&&MovedState&&S47J::Str(Disk,TEXT("sessionMode"))==TEXT("freeform")&&S47J::Int(Session,TEXT("jobSeed"))==41472
       &&S47J::Int(MovedState,TEXT("owed"))==Previous&&!MovedState->HasField(TEXT("kind")),
       TEXT("prior photo session carries only a pending disturbance")))return;
    M->UI->Close(true);
    RestorePatch=[Disk](const S47J::FObj& O){O->Values=Disk->Values;};
    if(!Restore(TEXT("returned")))return;
    Go(1);return;
   }
   if(Age-At<.5)return;
   if(WindowProbe&&Stage>=7)
   {
    if(M->World->bBusy||FScreenshotRequest::IsScreenshotRequested())return;
    if(!M->Inter||!M->Hud||!F.Townsfolk||F.Day()!=Next||!F.RulesLive()||M->World->bDriving
       ||M->World->Area!=TEXT("diner")||M->Web->Area()!=TEXT("diner")||!F.HasFinding(Finding))
    {Finish(false,TEXT("lost Caliche or the saved lure before the night window"));return;}
    const FString Use=TEXT("town:gasWindow"),Who=TEXT("attendant"),Told=TEXT("attendant:rumor:barn:23");
    if(Stage==7)
    {
     const auto* It=M->Inter->Get(Use);
     if(!It||!It->Object){Finish(false,TEXT("no night window proxy"));return;}
     const FVector Center=It->Object.WorldPosition();
     const double X=Center.X+1.55;
     if(!Check(M->Player->Walkable(X,Center.Z),TEXT("walkable approach outside the station window")))return;
     M->Player->Place(X,Center.Z,UE_DOUBLE_HALF_PI);
     Go(71);return;
    }
    if(Stage==71)
    {
     // Place changes the walker immediately. The eye follows on its next tick.
     const auto* It=M->Inter->Get(Use);
     if(!It||!It->Object){Finish(false,TEXT("night window unloaded before aim"));return;}
     const FVector Center=It->Object.WorldPosition();
     const FVector Eye=S47Three::ToThree(M->Player->EyeUE());
     const FVector D=Center-Eye;
     UE_LOG(LogTemp,Display,TEXT("S47 Night window position %s, eye %s, bounds %s"),*Center.ToString(),*Eye.ToString(),*It->Object.WorldBox().ToString());
     M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
     Go(8);return;
    }
    const auto Said=F.Townsfolk->Save();
    const bool Asked=S47J::Int(S47J::Obj(Said,TEXT("saidDay")),*Who)==Next;
    const bool Barn=S47J::Strs(Said,TEXT("told")).Contains(Told);
    if(Stage==8)
    {
     if(Age-At<2.)return;
     // The window really closes while the attendant steps out or walks back.
     // Keep the normal schedule and wait at the glass. Never pin or move the NPC.
     if(!S47TownDay::StandsAt(Who,TEXT("gas.counter")))
     {
      if(Age-At>44.)Finish(false,TEXT("attendant did not return to the counter, target ")+S47TownDay::SpotNow(Who));
      return;
     }
     UE_LOG(LogTemp,Display,TEXT("S47 Night window staffed after %.2fs at clock %.2f"),Age-At,F.Clock());
     const FString Picked=M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE());
     if(!Check(!Barn&&!Asked&&M->Player->OnUse&&Picked==Use&&M->Inter->LabelOf(Picked)==TEXT("Night window"),
        TEXT("first interaction through the night window eye ray, hit ")+Picked))return;
     if(!Check(!F.HasFinding(TEXT("gearnote_d24_1")),TEXT("no prior gear note on the evening of the conversation")))return;
     M->Player->OnUse(Picked);Go(9);return;
    }
    const auto Panel=M->Hud->ModalWidget();
    const FString Heard=S47J::Str(S47J::Obj(Said,TEXT("lastSaid")),*Who);
    const FString Note=F.FindingText(TEXT("gearnote_d24_1"));
    if(!Note.StartsWith(TEXT("At 20:"))||Note.Len()<9||F.HasFinding(TEXT("gearnote_d24_2")))
    {Finish(false,TEXT("expected one new evening gear note while talking, found ")+Note);return;}
    const FString Receipt=TEXT("You write down the time: ")+Note.Mid(3,5)+TEXT(".");
    auto* Hud=M->Hud->HudWidget();
    int32 Count=0;
    const bool UpNow=Hud&&VisibleNotice(Hud->AsShared(),Receipt,Count);
    if(Stage==11)
    {
     if(Age-At<.6)return;
     if(!UpNow&&Age-At<6.)return;
     if(!Check(UpNow&&!Panel&&Asked&&Barn&&Snapshot&&S47J::Str(Snapshot,TEXT("note"))==Note,
        TEXT("watch receipt visible after leaving with one unchanged finding: ")+Receipt))return;
     Shot(TEXT("return-note"));Go(12);return;
    }
    if(Stage==12)
    {
     if(!Check(!Panel&&IFileManager::Get().FileSize(*(Root/TEXT("return-note.png")))>0,TEXT("watch receipt frame written")))return;
     Finish(true,TEXT("PARTIAL: positioned observer, night window conversation and deferred watch receipt."));return;
    }
    if(UpNow){Finish(false,TEXT("watch receipt overlaps the conversation"));return;}
    if(!Barn||!Asked||!Panel||!Heard.Contains(TEXT("lights out by the Alderete barn")))
    {Finish(false,TEXT("no first barn conversation at the window: ")+Heard);return;}
    if(Stage==9)
    {
     const FString Words=TEXT("\"")+Heard+TEXT("\"");
     TFunction<bool(TSharedRef<SWidget>)> Visible=[&](TSharedRef<SWidget> W)
     {
      if(!W->GetVisibility().IsVisible()||W->GetRenderOpacity()<=0.f)return false;
      if(W->GetTypeAsString()==TEXT("STextBlock"))
      {
       const auto Text=StaticCastSharedRef<STextBlock>(W);
       const auto Size=W->GetCachedGeometry().GetLocalSize();
       return Size.X>0&&Size.Y>0&&Text->GetColorAndOpacity().GetColor(FWidgetStyle()).A>.5f&&Text->GetText().ToString()==Words;
      }
      auto* Children=W->GetChildren();
      for(int32 I=0;Children&&I<Children->Num();++I)if(Visible(Children->GetChildAt(I)))return true;
      return false;
     };
     if(!Visible(Panel.ToSharedRef()))
     {
      if(Age-At<.75)return;
      if(Panel->GetTypeAsString()!=TEXT("SS47NpcSubs")||!Panel->OnKeyDown(Panel->GetCachedGeometry(),FKeyEvent(EKeys::Enter,FModifierKeysState(),0,false,0,0)).IsEventHandled())
      {Finish(false,TEXT("unexpected night window panel: ")+Panel->GetTypeAsString());return;}
      Go(9);return;
     }
     if(!Check(Asked&&Barn,TEXT("visible night window subtitle matches first stored statement: ")+Heard))return;
     Shot(TEXT("return-window"));Go(10);return;
    }
    if(!Check(Stage==10&&IFileManager::Get().FileSize(*(Root/TEXT("return-window.png")))>0,TEXT("window frame written")))return;
    Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("note"),Note);
    if(!Panel->OnKeyDown(Panel->GetCachedGeometry(),FKeyEvent(EKeys::Escape,FModifierKeysState(),0,false,0,0)).IsEventHandled())
    {Finish(false,TEXT("night window did not accept leaving"));return;}
    Go(11);return;
   }
   auto* Moved=F.IndoorDread?F.IndoorDread->Moved():nullptr;
   const auto& History=FS47HiveFieldManifest::Consequences();
   if(!Moved||F.Seed()!=41472||History.Num()!=1||History[0].SourceId!=Subject||History[0].Night!=Previous
     ||!History[0].bFollowed||History[0].bNextNightAtSaro||!F.HasFinding(Finding)||!M->Night||!M->Night->Album
     ||M->Night->Album->Shots().Num()!=1||M->Night->Album->Shots()[0].GazeSeen!=Subject||Up||Lead
     ||M->World->Area!=TEXT("saro")||M->World->bDriving||M->Web->IsHidden())
   {Finish(false,TEXT("lost original photograph, consequence or SARO session"));return;}
   if(PrintProbe)
   {
    if(M->World->bBusy||FScreenshotRequest::IsScreenshotRequested())return;
    if(!M->Hud||!M->Inter||!F.Darkroom||!F.Director||F.Day()!=Previous)
    {Finish(false,TEXT("missing SARO lab session"));return;}
    auto& Album=*M->Night->Album;
    const auto& Original=Album.Shots()[0];
    if(Stage==1)
    {
     M->UI->Close(true);F.TestLiveRules();
     const auto View=Album.View(F.Clock());
     if(!Check(Original.LabStage==0&&Original.Grade==S47PhotoLoop::GradeClear&&Original.Text==S47PhotoOwn::EmptyCaption(true)
       &&!Original.Url.IsEmpty()&&!Original.bUnavailable&&View.Shots.Num()==1&&View.Shots[0].Url.IsEmpty()
       &&!View.Shots[0].Text.Contains(S47PhotoGaze::FieldCaption)&&S47PhotoOwn::PayAtOps()
       &&S47PhotoGaze::On()&&S47PhotoLoop::Grade(),TEXT("D334 exposed film, no preview or caption before development")))return;
     RetainedPhotoId=Original.Id;RetainedPhotoUrl=Original.Url;PhotoBudget=F.Budget();
     const auto* Bench=M->Inter->Get(TEXT("wetBench"));
     if(!Check(Bench&&bool(Bench->Object),TEXT("native wet bench loaded")))return;
     M->Web->SetDoorOpen(TEXT("lab"),false,true);F.Darkroom->SetSafelight(true,true);
     const FVector BenchAt=Bench->Object.WorldPosition();M->Player->Place(BenchAt.X,BenchAt.Z+1,0);
     Go(2);return;
    }
    if(Original.Id!=RetainedPhotoId||Original.Url!=RetainedPhotoUrl||Original.Grade!=S47PhotoLoop::GradeClear
      ||Original.Text!=S47PhotoOwn::EmptyCaption(true)||F.Budget()!=PhotoBudget)
    {Finish(false,TEXT("source exposure, grade or balance changed"));return;}
    if(Stage==2)
    {
     if(!Check(F.Darkroom->Block().IsEmpty()&&!M->Inter->LabelOf(TEXT("wetBench")).IsEmpty(),TEXT("wet bench usable under safelight")))return;
     FS47Darkroom::StepsForTest(TEXT("the Freeform test"));M->Inter->UseId(TEXT("wetBench"));Go(3);return;
    }
    if(Stage>=3&&Stage<=5)
    {
     const int32 Before=Stage-3;
     const FString Label=Before==0?TEXT("LOAD SEALED FILM INTO TANK"):Before==1?TEXT("TRANSFER CONTACT PRINT TO FIXER"):TEXT("COLLECT AND EXAMINE PRINT");
     TArray<TSharedRef<SButton>> Buttons;
     if(const auto Panel=M->Hud->ModalWidget())PhotoButtons(Panel.ToSharedRef(),Label,Buttons);
     if(!Check(Original.LabStage==Before&&Buttons.Num()==1&&Buttons[0]->IsEnabled(),TEXT("one wet-bench action: ")+Label))return;
#if !UE_BUILD_SHIPPING
     Buttons[0]->SimulateClick();
#else
     Finish(false,TEXT("wet bench test needs a development build"));return;
#endif
     if(!Check(Album.Shots().Num()==1&&Album.Shots()[0].LabStage==Before+1&&F.Budget()==PhotoBudget,
       TEXT("one processing step without payment")))return;
     Go(Stage+1);return;
    }
    if(Stage==6)
    {
     if(!Check(Original.IsDeveloped()&&M->Hud->ModalWidget().IsValid(),TEXT("developed field print at the wet bench")))return;
     Shot(TEXT("field-lab"));Go(7);return;
    }
    if(Stage==7)
    {
     M->UI->Close(true);
     if(!Restore(TEXT("field-developed")))return;
     Go(8);return;
    }
    if(Stage==8)
    {
     M->UI->Close(true);
     const auto View=Album.View(F.Clock());
     if(!Check(Original.LabStage==3&&View.Shots.Num()==1&&View.Shots[0].Dev==1.&&View.Shots[0].Url==RetainedPhotoUrl
        &&View.Shots[0].Text==S47PhotoGaze::FieldCaption&&View.Shots[0].Meta.Contains(TEXT("CLEAR / SEEN")),
        TEXT("developed notebook print matches its grade and seen subject after disk Continue")))return;
     bool Waiting=false;
     const auto Week=S47WardPhoto::Gather(M,Previous,Previous,Waiting);
     if(!Check(!Waiting&&Week.Num()==1&&Week[0].Id==RetainedPhotoId&&!Week[0].bRegistrable&&!S47WardPhoto::Good(Week[0])
        &&S47WardPhoto::Score(Week[0])==0.&&S47WardPhoto::Read(&Week[0],false).Contains(TEXT("against the dark")),
        TEXT("Ward can see the subject without awarding trust or a claim")))return;
     const FVector Ops=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal")));
     M->Player->Place(Ops.X,Ops.Z+1,0);Go(9);return;
    }
    if(Stage==9)
    {
     TArray<S47PhotoLoop::FFiled> Due;F.FiledPrints(Due);
     if(!Check(F.CanRegisterPhotoEvidence()&&Due.IsEmpty()&&F.Director->PhotoClaims().IsEmpty()
        &&F.PayFiledPrints()==0&&F.PayFiledPrints()==0&&F.Budget()==PhotoBudget,
        TEXT("powered OPS has no payable incident for this field photo, including repeat submission")))return;
     M->UI->NotebookAt(TEXT("photos"));M->Flow->OpenNotebook();Go(10);return;
    }
    if(Stage==10)
    {
     if(!Check(M->Hud->ModalWidget().IsValid(),TEXT("notebook open for screen inspection")))return;
     Shot(TEXT("field-album"));Go(11);return;
    }
    const auto Book=M->Hud->ModalWidget();
    if(!Book||Book->GetTypeAsString()!=TEXT("SS47Notebook")){Finish(false,TEXT("expected the photo notebook"));return;}
    if(Stage==11)
    {
     if(!Check(Book->OnKeyDown(Book->GetCachedGeometry(),FKeyEvent(EKeys::Enter,FModifierKeysState(),0,false,0,0)).IsEventHandled(),
        TEXT("native notebook accepts opening the selected print")))return;
     Go(12);return;
    }
    if(Stage==12)
    {
     bool Back=false,Grade=false,Caption=false;
     TFunction<void(TSharedRef<SWidget>)> Read=[&](TSharedRef<SWidget> W)
     {
      if(!W->GetVisibility().IsVisible()||W->GetRenderOpacity()<=0.f)return;
      if(W->GetTypeAsString()==TEXT("STextBlock"))
      {
       const auto Size=W->GetCachedGeometry().GetLocalSize();
       if(Size.X<=0||Size.Y<=0)return;
       const auto Line=StaticCastSharedRef<STextBlock>(W)->GetText().ToString();
       Back|=Line.Contains(TEXT("Back to the album"));
       Grade|=Line.Contains(TEXT("CLEAR / SEEN"));
       Caption|=Line==S47PhotoGaze::FieldCaption;
       return;
      }
      auto* Children=W->GetChildren();
      for(int32 I=0;Children&&I<Children->Num();++I)Read(Children->GetChildAt(I));
     };
     Read(Book.ToSharedRef());
     if(!Check(Back&&Grade&&Caption,TEXT("open print has back control, grade and caption for visual inspection")))return;
     Shot(TEXT("field-large"));Go(13);return;
    }
    if(!Check(Stage==13&&IFileManager::Get().FileSize(*(Root/TEXT("field-lab.png")))>0
       &&IFileManager::Get().FileSize(*(Root/TEXT("field-album.png")))>0
       &&IFileManager::Get().FileSize(*(Root/TEXT("field-large.png")))>0,TEXT("all three print frames written")))return;
    Finish(true,TEXT("PARTIAL: field print developed, restored and read at SARO"));return;
   }
   if(Stage==1)
   {
    M->UI->Close(true);F.TestLiveRules();
    if(!Check(F.Day()==Previous&&F.RulesLive()&&S47SaroDisturbed::On()&&Moved->OwedNight()==Previous
      &&Moved->PlacedKind()==K::None&&Moved->DoneNights().IsEmpty()&&!F.HasFinding(TEXT("saro_moved_first"))
      &&S47SaroDisturbed::After(F.Seed(),Previous,Next,0)&&F.TestAdvance(Previous*86400.+20.*3600.-F.Clock()),
      TEXT("loaded live debt and native draw, advance to next evening without forcing placement")))return;
    Go(2);return;
   }
   if(F.Day()!=Next||!F.RulesLive()){Finish(false,TEXT("wrong evening or rules"));return;}
   if(Stage==2)
   {
    if(Moved->PlacedKind()==K::None&&Moved->OwedNight()==Previous&&Age-At<20.)return;
    const auto Pending=Moved->Save();
    UE_LOG(LogTemp,Display,TEXT("S47 Carrier return: %s"),*S47J::Write(Pending));
    if(!Check(Moved->PlacedNight()==Next&&Moved->PlacedAfter()&&Moved->PlacedUntil()>F.Clock()
       &&Moved->OwedNight()==0&&!Moved->PlacedSeen()&&Moved->DoneNights().Num()==1&&Moved->DoneNights()[0]==Next
       &&S47J::Int(Pending,TEXT("room"),-1)==int32(FS47SaroMoved::ERoom::Control),
       TEXT("one native disturbance laid out of sight in control on night 24")))return;
    if(!F.Townsfolk||!F.EventPlaces||F.EventPlaces->TimesUsed(TEXT("barn"))!=1
       ||F.EventPlaces->LastNight(TEXT("barn"))!=Previous||F.EventPlaces->LastKind(TEXT("barn"))!=TEXT("lights"))
    {Finish(false,TEXT("missing previous night barn report"));return;}
    const auto Talk=F.Townsfolk->Candidates(TEXT("attendant"));
    const FString* Rumour=Talk.FindByPredicate([](const FString& Line){return Line.StartsWith(TEXT("rumor:barn:23 / "));});
    if(!Rumour||F.Townsfolk->Away(TEXT("attendant"))){Finish(false,TEXT("barn rumour unavailable on night 24"));return;}
    UE_LOG(LogTemp,Display,TEXT("S47 Carrier return attendant candidate: %s"),**Rumour);
    if(RadioProbe)
    {
     const auto Before=F.Townsfolk->Save();
     if(!Check(!S47J::Strs(Before,TEXT("told")).Contains(TEXT("attendant:rumor:barn:23"))
        &&S47J::Int(S47J::Obj(Before,TEXT("saidDay")),TEXT("attendant"))!=Next,
        TEXT("no cached barn line or previous conversation with the attendant today")))return;
    }
    const FString Spoken=WindowProbe?FString():F.Townsfolk->Gossip(TEXT("attendant"));
    if(!WindowProbe)UE_LOG(LogTemp,Display,TEXT("S47 Carrier return attendant first line: %s"),*Spoken);
    if(RadioProbe)
    {
     const auto Said=F.Townsfolk->Save();
     const FString Heard=Rumour->RightChop(FString(TEXT("rumor:barn:23 / ")).Len());
     if(!Check(Heard.Contains(TEXT("lights out by the Alderete barn"))&&Spoken==FS47Townsfolk::Speaker(TEXT("attendant"))+TEXT(": ")+Heard&&F.Townsfolk->Gossip(TEXT("attendant"))==Spoken
        &&S47J::Strs(Said,TEXT("told")).Contains(TEXT("attendant:rumor:barn:23"))
        &&S47J::Str(S47J::Obj(Said,TEXT("lastSaid")),TEXT("attendant"))==Heard
        &&S47J::Int(S47J::Obj(Said,TEXT("saidDay")),TEXT("attendant"))==Next,
        TEXT("attendant spoke the barn line first and retained it for the day")))return;
    }
    FVector Aim,Home;
    if(Moved->PlacedKind()==K::Mug&&F.Handling&&F.Handling->Coffee()>0&&F.Handling->MugWhere(Home,Aim))Aim.Y+=.08;
    else if(Moved->PlacedKind()==K::Chair&&Moved->ConsoleChairFloor(S47J::Int(Pending,TEXT("chair"),-1),Aim))Aim.Y+=.55;
    else {Finish(false,TEXT("expected physical mug or chair in control"));return;}
    // Position only after the room has changed. Gaze and discovery use normal sight checks.
    bool Placed=false;
    for(double Z:{1.55,1.9,1.2,2.3,-1.5})
    {
     if(!M->Player->Walkable(Aim.X,Aim.Z+Z))continue;
     M->Player->Place(Aim.X,Aim.Z+Z,Z>0?0.:UE_DOUBLE_PI);
     const FVector Offset=Aim-(M->Player->Pos+FVector(0,1.62,0));
     M->Player->Pitch=FMath::Atan2(Offset.Y,FVector2D(Offset.X,Offset.Z).Size());
     Placed=true;break;
    }
    if(!Check(Placed&&M->Night->Flashlight&&(M->Night->Flashlight->bOn||M->Night->Flashlight->Toggle()),
       TEXT("positioned inspector with actual flashlight in control")))return;
    Go(3);return;
   }
   if(Stage==3)
   {
    if(!Moved->PlacedSeen()&&Age-At<4.)return;
    Shot(TEXT("return-control"));Go(4);return;
   }
   if(FScreenshotRequest::IsScreenshotRequested())return;
   if(RadioProbe&&Stage==5)
   {
    if(!M->Radio||!M->CarRadio||!Snapshot){Finish(false,TEXT("lost truck radio or observation state"));return;}
    const auto Station=M->Radio->Stations.FindRef(TEXT("caliche"));
    const FString Line=TEXT("About that hum out by the Alderete barn last night. If it starts up again, hold the phone out the window. I'd like to hear it myself.");
    auto* Hud=M->Hud?M->Hud->HudWidget():nullptr;
    int32 Count=0;
    // SS47Hud::SyncToasts splits a caption into its label and the quoted words.
    // Require both on screen in the same frames as the live transmission.
    if(!Station||!Hud||!VisibleNotice(Hud->AsShared(),TEXT("RADIO"),Count)
       ||!VisibleNotice(Hud->AsShared(),TEXT("\"")+Line+TEXT("\""),Count))
    {
     S47J::Set(Snapshot,TEXT("visibleAt"),0.);
     if(Age-At>30.)Finish(false,TEXT("no visible nine o'clock 1420 AM follow-up at the parked truck"));
     return;
    }
    const double VisibleAt=S47J::Num(Snapshot,TEXT("visibleAt"));
    if(VisibleAt<=0.){S47J::Set(Snapshot,TEXT("visibleAt"),Age);return;}
    if(Age-VisibleAt<.3)return;
    const double Signal=Station->Strength(M->Radio->Clock,M->Radio->Time);
    if(!Check(M->RadioTest.IsEmpty()&&M->World->TruckHere()&&M->bCarNear&&M->CarRadio->Live()&&!M->CarRadio->Carrying()
       &&M->CarRadio->Station==TEXT("caliche")&&M->CarRadio->Power>0&&Station->Awake()&&Station->Listeners>0
       &&Station->OnAir()&&Signal>=.35&&Station->Seg().Kind==TEXT("talk")&&Station->Seg().Lines.Num()==1
       &&Station->Seg().Lines[0].At(M->Radio->Clock)==Line&&F.Clock()>=Previous*86400.+21.*3600.&&F.Clock()<Previous*86400.+22.*3600.,
       FString::Printf(TEXT("live nine o'clock follow-up on 1420 AM and visible caption, strength %.3f"),Signal)))return;
    Shot(TEXT("return-radio"));Go(6);return;
   }
   if(RadioProbe&&Stage==6)
   {
    if(!Check(IFileManager::Get().FileSize(*(Root/TEXT("return-radio.png")))>0,TEXT("radio frame written")))return;
    Finish(true,TEXT("PARTIAL: positioned observation, attendant gossip and live 1420 AM caption."));return;
   }
   FVector KeptAt,KeptHome;
   const bool StillHere=Moved->PlacedKind()==K::Mug?F.Handling&&F.Handling->Coffee()>0&&F.Handling->MugWhere(KeptHome,KeptAt):
      Moved->PlacedKind()==K::Chair&&Moved->ConsoleChairFloor(S47J::Int(Moved->Save(),TEXT("chair"),-1),KeptAt);
   if(!Check(Stage==4&&StillHere&&Moved->PlacedSeen()&&Moved->PlacedAfter()&&Moved->PlacedNight()==Next
      &&Moved->PlacedUntil()>F.Clock()&&IFileManager::Get().FileSize(*(Root/TEXT("return-control.png")))>0,
      TEXT("night 24 disturbance actually noticed by the production observer")))return;
   if(WindowProbe)
   {
    M->World->PlaceTruck(TEXT("diner"));M->World->Enter(TEXT("diner"));Go(7);return;
   }
   if(RadioProbe)
   {
    if(!Check(M->World->TruckHere()&&M->CarRadio&&M->Radio&&M->RadioTest.IsEmpty()&&F.TestAdvance(Previous*86400.+21.*3600.-F.Clock()),
       TEXT("advance to nine with a real truck and no test radio")))return;
    const FVector Truck=M->World->TruckHere()->Group.WorldPosition();
    M->Player->Place(Truck.X,Truck.Z+3.,0.);
    M->Player->Pitch=0.;
    Snapshot=S47J::New();
    M->CarRadio->Set(true,TEXT("caliche"));
    Go(5);return;
   }
   Finish(true,TEXT("PARTIAL: Carrier save to next evening, native disturbance and positioned observation."));return;
  }
  if(BigTest&&Stage>=90)
  {
   auto* H=F.Happenings.Get();
   const auto Spine=S47LoudSlots::ESys::Spine;
   const FString Key=TEXT("big_night");
   const double Hour=FS47Happenings::NightHour(F.Clock());
   const int32 Bucket=FMath::FloorToInt(Hour*2.);
   if(Stage==95&&!F.RulesLive())F.TestLiveRules();
   if(!H||F.Seed()!=6938||FS47FreeformSession::NightOf(F.Clock())!=2||!F.RulesLive()||F.InTutorial()
      ||M->Web->Area()!=TEXT("saro")||!H->BigOwns(2)||H->BigHas(TEXT("forced"))||H->BigHas(TEXT("unseen"))
      ||Lead||Up||FS47FieldTicker::Save()||FS47FieldTicker::PreRollAllows(M,F,2,Hour)
      ||!FS47HiveFieldManifest::Consequences().IsEmpty())
   {Finish(false,FString::Printf(TEXT("M7 guard failed stage %d hour %.6f lead %d up %d"),Stage,Hour,int32(Lead),int32(Up)));return;}
   const auto Rows=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E)
    {return E.Night==2&&E.Sys==Spine&&E.What==Key;});
   const bool HeldByBig=S47NightTally::Owns(Spine,Key);
   if(Stage==91&&!H->BigLive()){if(Bucket!=53)Finish(false,TEXT("M7 never started in bucket 53"));return;}
   if(Stage<=93||(Stage==94&&H->BigLive()))
   {
    FVector Site;
    if(!H->BigLive()||H->BigHappened()!=2||!HeldByBig||!S47NightTally::Busy()||S47NightTally::Active()!=1
       ||Rows.Num()!=1||Rows[0].End>=0||!Rows[0].bExempt||!S47LoudSlots::Tonight().Had(Spine,Key)||!H->LiveAt(Site))
    {Finish(false,TEXT("M7 missing live location, sole tally or spine slot"));return;}
    const FVector Aim=Site+FVector(0,220,0)-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
    M->Player->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);M->Player->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
    if(Stage==91)
    {
     if(!Check(Bucket==53&&Hour>=26.92436,TEXT("unforced M7 holds Spine before bucket boundary")))return;
     Go(92);
    }
    if(Stage==92&&Bucket==54)
    {
     if(!Check(!FS47FieldTicker::Save()&&!Lead&&!Up,TEXT("live M7 crossed 03:00 without consuming a roll or spawning")))return;
     Go(93);
    }
    if(Stage==93&&H->BigCameUp()&&H->BigHas(TEXT("seen")))
    {
     if(!Check(!FScreenshotRequest::IsScreenshotRequested()&&H->BigHas(TEXT("turned")),
        TEXT("live climax seen at SARO after array turned")))return;
     Shot(TEXT("big-climax"));Go(94);
    }
    return;
   }
   if(Stage==95&&Age-At<2.)return;
   const auto State=S47J::Obj(H->Save(),TEXT("big"));
   if(!Check(State&&S47J::Int(State,TEXT("night"))==2&&S47J::Int(State,TEXT("variant"),-1)==0
      &&!S47J::Str(State,TEXT("place")).IsEmpty()&&H->BigHappened()==2&&!H->BigLive()&&!HeldByBig
      &&H->BigHas(TEXT("seen"))&&H->BigHas(TEXT("turned"))&&H->BigHas(TEXT("array"))
      &&F.HasFinding(TEXT("landing_seen_d2_wide"))&&F.HasFinding(TEXT("array_burst_d2_turn"))
      &&IFileManager::Get().FileSize(*(Root/TEXT("big-climax.png")))>0,TEXT("settled M7 with array, sighting, evidence and screenshot")))return;
   if(Stage==94)
   {
    if(!Check(Rows.Num()==1&&Rows[0].End>Rows[0].Start&&Rows[0].Why==TEXT("big night over"),
       TEXT("single M7 End after normal completion")))return;
    Snapshot=State;
    if(!Restore(TEXT("ticker-big")))return;
    Go(95);return;
   }
   if(Stage!=95||!Snapshot){Finish(false,TEXT("unexpected M7 stage"));return;}
   bool Same=Restores==2&&S47J::Str(State,TEXT("place"))==S47J::Str(Snapshot,TEXT("place"));
   for(const TCHAR* Field:{TEXT("x"),TEXT("z"),TEXT("clock"),TEXT("az"),TEXT("el")})
    Same&=FMath::IsNearlyEqual(S47J::Num(State,Field),S47J::Num(Snapshot,Field),.0001);
   // LoadBig intentionally drops an in-flight hail. No pending call may be replayed.
   for(const FString& Flag:S47J::Strs(Snapshot,TEXT("follow")))Same&=Flag==TEXT("hail")?!H->BigHas(Flag):H->BigHas(Flag);
   if(!Check(Same,TEXT("disk Continue retains site, bearing, clock, follow flags and does not replay M7")))return;
   Finish(true,TEXT("PARTIAL M7, live ticker exclusion, evidence and disk Continue"));return;
  }
  if(Stage==0)
  {
   if(Age<3.)return;
   if(!Check(F.Day()==1&&F.Clock()<19*3600.&&M->Web->Area()==TEXT("saro")&&!Lead&&!Up&&!S47NightTally::Busy(),
      TEXT("fresh first morning at SARO, no existing loud act")))return;
   M->UI->Close(true);
   RestorePatch=[PointSeed,Garage=DriveProbe||BlockTest](const S47J::FObj& State)
   {
    if(const auto Session=S47J::Obj(State,TEXT("freeform")))S47J::Set(Session,TEXT("jobSeed"),PointSeed);
    if(Garage)
    {
     // Dev starts park outside. Reproduce StartGame's closed garage and Jeep before Continue.
     auto Wing=S47J::Obj(State,TEXT("eastWingDoors")),Jeep=S47J::Obj(State,TEXT("truckPose"));
     if(!Wing||!Jeep)return; // the garage and pose assertions below must still pass
     S47J::Set(Wing,TEXT("personnel"),false);S47J::Set(Wing,TEXT("service"),false);
     S47J::Set(Wing,TEXT("garage"),0.);S47J::Set(Wing,TEXT("garageUp"),false);
     S47J::Set(Jeep,TEXT("at"),TEXT("saro"));S47J::Set(Jeep,TEXT("x"),35.4);
     S47J::Set(Jeep,TEXT("y"),0.);S47J::Set(Jeep,TEXT("z"),-.4);S47J::Set(Jeep,TEXT("h"),UE_DOUBLE_PI);
    }
   };
   if(!Restore(TEXT("ticker-seed")))return;
   Go(1);return;
  }
  if(Stage==1)
  {
   if(Age-At<.5)return;
   M->UI->Close(true);F.TestEndFirstShift();F.TestLiveRules();
   if(BigTest)
   {
    UWorld* W=M->Web->GetWorld();
    if(!Check(IsValid(W)&&(S47CountyMap::IsCountyE(W)||UWorld::RemovePIEPrefix(W->GetOutermost()->GetName())==S47CountyMap::Main)
       &&F.Happenings&&F.Seed()==6938&&S47NightTally::Seed(0)==6938&&F.RulesLive()&&!F.InTutorial()
       &&S47NightTally::OneTallyOn()&&S47LoudSlots::On()&&S47NightShape::On()&&!F.Happenings->BigHappened()
       &&!F.Happenings->EventOn()&&!Lead&&!Up&&!S47NightTally::Busy()&&!FS47FieldTicker::Save(),
       TEXT("Main ready with fresh M7 planner and live rules")))return;
    // M7's developer opt-in. Never start, force, end or clear the act in the driver.
    F.Happenings->DevBigNatural();
    const auto Plan=F.Happenings->BigPlan();
    const auto* Draw=FS47FieldTicker::PickForRoll(6938,2,27.,TSet<FName>(),true);
    if(!Check(Plan.Night==2&&Plan.Variant==0&&FMath::IsNearlyEqual(Plan.Hour,26.92437,.00001)
       &&F.Happenings->BigOwns(2)&&Draw&&Draw->Id==FName(TEXT("ft_substation_arc")),
       TEXT("M7 night two, seed-only control draw for bucket 54 is ft_substation_arc")))return;
    M->Player->Place(7.,19.,UE_DOUBLE_PI);
    // As in the M7 sweep, enter at the planned hour. Check exclusion now, before
    // StepBigDue can start the act and make the general busy gate sufficient.
    if(!Check(F.TestAdvance(86400.+Plan.Hour*3600.-F.Clock()),TEXT("entered bucket 53 at the planned time")))return;
    Go(90);
    const double Scheduled=FS47Happenings::NightHour(F.Clock());
    if(!Check(FS47FreeformSession::NightOf(F.Clock())==2&&FMath::FloorToInt(Scheduled*2.)==53
      &&F.Happenings->BigOwns(2)&&!F.Happenings->BigLive()&&!F.Happenings->BigHappened()
      &&!F.Happenings->BigHas(TEXT("forced"))&&!F.Happenings->BigHas(TEXT("unseen"))
      &&!S47NightTally::Owns(S47LoudSlots::ESys::Spine,TEXT("big_night"))
      &&!S47NightTally::Events().ContainsByPredicate([](const S47NightTally::FEvent& E)
       {return E.Night==2&&E.Sys==S47LoudSlots::ESys::Spine&&E.What==TEXT("big_night");})
      &&!FS47FieldTicker::Save()&&FS47HiveFieldManifest::Consequences().IsEmpty()
      &&FS47FieldTicker::PreRollAllows(M,F,1,Scheduled)&&!FS47FieldTicker::PreRollAllows(M,F,2,Scheduled),
       TEXT("pre-roll permitted by other gates and refused for the planned night")))return;
    Go(91);return;
   }
   if(CarrierTest)
   {
    if(DriveProbe||BlockTest)
    {
     const auto* Pickup=M->Inter?M->Inter->Get(TEXT("fieldCamera")):nullptr;
     if(!Check(M->FieldCamera&&!M->FieldCamera->bHave&&Pickup&&bool(Pickup->Use),TEXT("photolab fixture pickup available")))return;
     // Before the seeded night and before the measured journey. Use the same camera fixture as ActivePhoto.
     M->Player->Place(17.25,-1.9,0);
     Pickup->Use();
     M->Player->Place(37.5,3.6,UE_DOUBLE_PI);
     if(!Check(M->FieldCamera->bHave&&!M->FieldCamera->bRaised&&M->Night&&M->Night->Album&&M->Night->Album->Left()>0,
       TEXT("collected field camera and film before Carrier window")))return;
    }
    if(!Check(F.Seed()==PointSeed&&S47NightTally::Seed(0)==PointSeed&&F.RulesLive()&&!F.InTutorial()
       &&S47HiveLures::On()&&S47NightTally::OneTallyOn()&&S47NightShape::On()&&S47LoudSlots::On()
       &&FS47HiveFieldManifest::Consequences().IsEmpty()&&F.TestAdvance(22.*86400.+22.55*3600.-F.Clock()),
       TEXT("live rules on before the night 23 carrier window")))return;
    Go(80);return;
   }
   if(ActivePhoto)
   {
    if(!Check(M->Inter&&M->Night&&M->Night->Album&&M->FieldCamera&&M->PhotoLab&&!M->FieldCamera->bHave
       &&S47Gaze::LogOn()&&S47PhotoGaze::On()&&S47PhotoLoop::Grade()&&!F.HasFinding(TEXT("field_manifest_d1_east_ridge")),
       TEXT("fresh camera, no ridge finding and ordinary photo grading and gaze enabled")))return;
    const FVector Prev=M->Player->Pos;const double Heading=M->Player->Yaw;
    M->Player->Place(17.25,-1.9,0);
    const auto* Pickup=M->Inter->Get(TEXT("fieldCamera"));
    if(!Check(Pickup&&bool(Pickup->Use),TEXT("photolab camera interaction exists")))return;
    Pickup->Use();
    M->Player->Place(Prev.X,Prev.Z,Heading);
    CameraShots=M->Night->Album->Shots().Num();CameraFilm=M->Night->Album->Left();
    if(!Check(M->FieldCamera->bHave&&!M->FieldCamera->bRaised&&CameraShots==0&&CameraFilm>0,
       TEXT("production pickup supplied camera with fresh album and loaded film")))return;
   }
   // Enter the Signs phase after the separate 18:30-19:15 dusk visit window, before roll bucket 39.
   // A missed dusk reschedules normally. Never interrupt an active visit or bypass live rules.
   if(!PointCase.IsEmpty())
   {
    const double Dusk=(AirPoint?8.*86400.:Culvert?86400.:Arc||North||PointCase==TEXT("windmill_pad")?0.:5.*86400.)+19.35*3600.;
    if(!Check(F.Seed()==PointSeed&&S47NightTally::Seed(0)==PointSeed&&S47NightTally::OneTallyOn()&&S47NightShape::On()
       &&S47LoudSlots::On()&&FS47HiveFieldManifest::Consequences().IsEmpty()&&F.TestAdvance(Dusk-F.Clock()),
       TEXT("live seeded point at dusk: ")+PointCase))return;
    if(OncePoint)
    {
     if(!Check(M->World->Area==TEXT("saro")&&M->Web->Area()==TEXT("saro")&&!M->World->bDriving,
        TEXT("one-shot starts on foot at SARO")))return;
     if(ArroyoPoint)
     {
      M->World->Enter(TEXT("road"));
      const auto* Wash=F.EventPlaces?F.EventPlaces->Find(TEXT("land:wash_mine")):nullptr;
      if(!Check(Wash&&FMath::Abs(Wash->X+686.769553)<.01&&FMath::Abs(Wash->Z-1613.230447)<.01,
         TEXT("live mine wash matches the surveyed approach")))return;
      M->Player->Place(8000.+Wash->X,Wash->Z,1.77);
     }
     else M->Player->Place(-4.,-15.5,-1.835);
    }
    if(RoadPoint)
    {
     if(!Check(M->World->Area==TEXT("saro")&&M->Web->Area()==TEXT("saro")&&!M->World->bDriving,
        TownPoint?TEXT("town point begins at SARO before road entry"):Bearing?TEXT("bearing begins at SARO before road entry"):TEXT("T02 starts on foot at SARO before road entry")))return;
     M->World->Enter(TEXT("road"));
     if(Pole)M->Player->Place(8006.5,2181.274600963705,-2.626043646);
     else if(Edge)M->Player->Place(8000.,2255.,-2.999228963);
     else if(Bearing)M->Player->Place(8000.,580.,0.);else M->Player->Place(7879.,520.5,PI);
     if(RoadCycle)
     {
      // Web-only transition, not player travel. Enter flushes level visibility synchronously.
      auto* CycleWeb=M->Web.Get();
      UWorld* CycleWorld=CycleWeb->GetWorld();
      const auto* OldNode=CycleWeb->Node(1824);
      const auto* OldRoot=OldNode?CycleWeb->Node(OldNode->Parent):nullptr;
      auto* OldStrip=OldNode?Cast<UStaticMeshComponent>(OldNode->Comp.Get()):nullptr;
      if(!CycleWorld||CycleWeb->Area()!=TEXT("road")||M->World->Area!=TEXT("road")||M->World->bDriving
         ||!OldRoot||OldRoot->Name!=TEXT("oldroad")||!OldStrip||OldStrip->GetOwner()!=CycleWeb
         ||!OldStrip->GetStaticMesh()||OldStrip->GetStaticMesh()->GetPathName()!=TEXT("/Game/Web/Geo/geo_010/StaticMeshes/g1240.g1240"))
      {Finish(false,TEXT("missing original N1824 road fixture"));return;}
      const FVector AtStrip(800221.4000136,38224.,-207.240592),UpStrip(0,0,5);
      const TCHAR* Phases[]={TEXT("road"),TEXT("diner"),TEXT("roswell"),TEXT("road")};
      bool CycleOk=true;
      for(int32 Phase=0;Phase<4;++Phase)
      {
       if(Phase)CycleWeb->Enter(Phases[Phase]); // always restore before reporting any failure
       const bool InOld=Phase==2;
       const bool CycleState=CycleWeb->Area()==Phases[Phase]&&M->World->Area==TEXT("road")&&!M->World->bDriving
         &&IsValid(OldStrip)&&OldStrip->IsRegistered()&&CycleWeb->NodeOf(OldStrip)==1824
         &&OldStrip->IsVisible()==InOld&&!OldStrip->bHiddenInGame&&!CycleWeb->IsHidden()
         &&CycleWeb->OutOfArea(OldStrip)!=InOld&&OldStrip->GetCollisionEnabled()==ECollisionEnabled::QueryOnly
         &&OldStrip->GetCollisionResponseToChannel(ECC_Visibility)==(InOld?ECR_Block:ECR_Ignore);
       for(bool Precise:{false,true})
       {
        FCollisionQueryParams CycleQ(SCENE_QUERY_STAT(S47Area168),Precise);
        FHitResult Surface,Extra;
        const bool HasSurface=CycleWorld->LineTraceSingleByChannel(Surface,AtStrip+UpStrip,AtStrip-UpStrip,ECC_Visibility,CycleQ);
        auto* Strip=Surface.GetComponent();
        const auto* StripOwner=Surface.GetActor();
        if(Strip)CycleQ.AddIgnoredComponent(Strip);
        const bool More=CycleWorld->LineTraceSingleByChannel(Extra,AtStrip+UpStrip,AtStrip-UpStrip,ECC_Visibility,CycleQ);
        const bool PhaseOk=CycleState&&HasSurface&&Strip&&StripOwner&&!More&&!Surface.bStartPenetrating
          &&Surface.ImpactNormal.Z>.95&&Surface.ImpactPoint.Equals(FVector(AtStrip.X,AtStrip.Y,!InOld&&RoadEdit?-207.2913707:AtStrip.Z),.012)
          &&Strip->IsRegistered()&&Strip->IsVisible()&&!Strip->bHiddenInGame&&!StripOwner->IsHidden()
          &&(InOld?Strip==OldStrip:Strip!=OldStrip&&StripOwner->ActorHasTag(TEXT("S47Scope.RoadOnly"))
             &&StripOwner->GetRootComponent()==Strip&&StripOwner->GetLevel()->bIsVisible);
        CycleOk&=PhaseOk;
        UE_LOG(LogTemp,Display,TEXT("S47 area168 webOnly=1 phase=%d web=%s playerArea=%s complex=%d node=1824 state=%d oldHit=%d extra=%d z=%.6f ok=%d part=%s"),
          Phase,*CycleWeb->Area(),*M->World->Area,int32(Precise),int32(CycleState),int32(Strip==OldStrip),int32(More),
          Surface.ImpactPoint.Z,int32(PhaseOk),*GetPathNameSafe(Strip));
       }
      }
      if(!CycleOk){Finish(false,TEXT("N1824 visibility or collision across Web areas"));return;}
     }
    }
    Go(2);return;
   }
   if(!Check(F.Seed()==1&&S47NightTally::Seed(0)==1&&S47NightTally::OneTallyOn()&&S47NightShape::On()
      &&FS47HiveFieldManifest::Consequences().IsEmpty()&&F.TestAdvance(19.35*3600.-F.Clock()),
      TEXT("seed one and empty history, live shape and tally at dusk")))return;
   Go(2);return;
  }
  // Explicit pilot seeds and clock jumps only. The production roll, warning and gaze own the encounter.
  if(!PointCase.IsEmpty())
  {
   const bool Gate=PointCase==TEXT("gate_west"),Orb=Edge||PointCase==TEXT("windmill_pad");
   const FName AreaKey=Apron?FName(TEXT("saro")):ArroyoPoint?FName(TEXT("land")):TownPoint?FName(TEXT("town")):RoadPoint?FName(TEXT("road")):Gate||North?FName(TEXT("saro")):FName(TEXT("farm"));
   const FName KindKey=OncePoint?FName(TEXT("lure")):Pole?FName(TEXT("stage")):RoadPoint||Gate||Orb?FName(TEXT("lure")):FName(TEXT("stage"));
   const FName PointKey(*PointCase);
   const FString Incident=Apron?TEXT("ft_yard_cable_snap"):ArroyoPoint?TEXT("ft_deep_arroyo_signal"):Pole?TEXT("ft_dusk_relay_light"):Edge?TEXT("ft_town_beacon"):Bearing?TEXT("ft_road_df_bearing"):Arc?TEXT("ft_substation_arc"):Culvert?TEXT("ft_road_coyote"):North?TEXT("ft_brush_wind"):Orb?TEXT("ft_farm_df_hum"):Gate?TEXT("ft_saro_fence_watcher"):TEXT("ft_farm_crawler");
   const FString ExpectedSource=(Apron||Triangle||Orb?TEXT("ufo:"):TEXT("body:"))+Incident;
   const auto Channel=Apron?S47LoudSlots::ESys::Light:ArroyoPoint?S47LoudSlots::ESys::Trope:Triangle?S47LoudSlots::ESys::Hook:North?S47LoudSlots::ESys::Trope:Orb||Arc?S47LoudSlots::ESys::Light:S47LoudSlots::ESys::Dread;
   const int32 N=AirPoint?9:Arc||Orb||North?1:Culvert?2:6;
   const double Hour=ArroyoPoint?24.1:Apron||AirPoint?21.1:Arc?19.65:Culvert?20.6:Orb||North?20.1:22.1;
   const auto* Entry=FS47FieldTicker::FindDef(FName(*Incident));
   const FVector TownEye=Pole?FVector(800650.,218127.460096,1028.262386):FVector(800000.,225500.,1278.957489);
   const FVector OnceEye=Apron?FVector(-400,-1550,100):FVector(731323.044738,161323.044738,81.587329);
   const FVector Raw=Apron?FVector(1040,-1160,0):ArroyoPoint?FVector(728000,162000,-176.568420):Pole?FVector(801500.,219627.460096,2045.550424):Edge?(EdgeShift?FVector(800870.,231500.,1274.590387):FVector(800860.,231500.,1274.720848)):Bearing?FVector(800000.,52000.,-237.55594009467043):Arc?FVector(788000.,52900.,10.):Culvert?FVector(788200.,52780.,-65.):North?FVector(400.,-1960.,-62.):Gate?FVector(-900.,-1750.,-62.):Orb?FVector(814708.739408,21109.504053,-73.4104):FVector(812800.,16000.,-40.2397);
   const FVector AtSaro=Apron||Gate||North?Raw:Raw+FVector(-802400.,30000.,0.);
   const FVector WarningUE=RoadPoint?Raw:AtSaro;
   const FString AlarmLeg=ArroyoPoint||RoadPoint?TEXT("road"):TEXT("saro");
   if(Stage==2)
   {
    if(Age-At<.4)return;
    UWorld* W=M->Web->GetWorld();
    auto& Reg=FS47AnchorRegistry::Get();Reg.RefreshIfNeeded(W);
    const auto* A=Reg.Find(AreaKey,KindKey,PointKey);
    const FString Maps=TEXT("/Game/Signal47/Maps/");
    const bool bCounty=S47CountyMap::IsCountyE(W);
    const bool bExpectedPointLayer=bCounty
       ?(((Apron||Gate||North)&&A&&A->Actor.IsValid()&&A->Actor->GetLevel()==S47CountyMap::FindLayer(W,S47CountyMap::Saro))
         ||(TownPoint&&A&&A->Actor.IsValid()&&(A->Actor->GetLevel()==S47CountyMap::FindLayer(W,S47CountyMap::Fuel)||A->Actor->GetLevel()==S47CountyMap::FindLayer(W,S47CountyMap::Radio))))
       :(A&&A->Actor.IsValid()&&UWorld::RemovePIEPrefix(A->Actor->GetOutermost()->GetName())==Maps+(TownPoint?TEXT("Caliche_Town"):RoadPoint?TEXT("Caliche_TerrainRoads"):Apron||Gate||North?TEXT("SARO_Observatory"):TEXT("Caliche_Outposts")));
    if(!Check(W&&(bCounty||UWorld::RemovePIEPrefix(W->GetOutermost()->GetName())==S47CountyMap::Main)
       &&M->Web->Area()==AlarmLeg&&A&&A->Source==S47AnchorRegistry::ESource::LiveActor
       &&A->Actor.IsValid()&&A->Actor->GetWorld()==W&&A->Actor->IsA<ATargetPoint>()
       &&bExpectedPointLayer
       &&A->Actor->ActorHasTag(FName(*(TEXT("S47Anchor.")+AreaKey.ToString()+TEXT(".")+KindKey.ToString()+TEXT(".")+PointCase)))
       &&A->Actor->GetActorLocation().Equals(Raw,.1)&&A->bHasWorldUE&&A->WorldUE.Equals(Raw,.1)&&A->bHasAreaPosThree
       &&S47Three::ToUE(S47FieldFrame::Scene(*A,TEXT("saro"))).Equals(AtSaro,.1),
       TEXT("authored main-world actor and SARO projection: ")+PointCase))return;
    if(T02)
    {
     TWeakObjectPtr<UStaticMeshComponent> OriginalWeb965;
     int32 Node965=INDEX_NONE;
     for(int32 Pass965=0;Pass965<(FenceCycle965?2:1);++Pass965)
     {
     const FName Tag(*(TEXT("S47Anchor.road.lure.")+PointCase));
     // The road actor is the authority. A matching root alone cannot exclude
     // a live Web child or a second projection blocking the original spot.
     int32 Tagged=0,Fences=0,VisibleFences=0,TraceFences=0,WebFences=0;
     UStaticMeshComponent *MapFence=nullptr,*WebFence=nullptr;
     for(ULevel* L:W->GetLevels())if(IsValid(L)&&L->bIsVisible)for(AActor* P:L->Actors)if(IsValid(P))
     {
      if(P->ActorHasTag(Tag))++Tagged;
      TInlineComponentArray<UStaticMeshComponent*> Candidates(P);
      for(auto* C:Candidates)
      {
       if(!IsValid(C)||!C->IsRegistered()||!C->GetStaticMesh()
          ||C->GetStaticMesh()->GetPathName()!=TEXT("/Game/Substation/SM_Substation_Fence.SM_Substation_Fence"))continue;
       const bool Drawn=!P->IsHidden()&&C->IsVisible()&&!C->bHiddenInGame;
       const bool Blocks=P->GetActorEnableCollision()&&C->IsQueryCollisionEnabled()
          &&C->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block;
       if(Drawn)++VisibleFences;
       if(Blocks)++TraceFences;
       if(Drawn&&Blocks&&L==A->Actor->GetLevel()&&C==P->GetRootComponent()
          &&C->GetComponentTransform().TransformPosition(FVector(1000,720,120)).Equals(FVector(788000,52900,10),.1)){++Fences;MapFence=C;}
       if(P==M->Web.Get()){++WebFences;WebFence=C;}
       UE_LOG(LogTemp,Display,TEXT("S47 substation fence %s drawn=%d trace=%d at=%s"),
          *C->GetPathName(),int32(Drawn),int32(Blocks),*C->GetComponentLocation().ToString());
      }
     }
     if(VisibleFences!=1||TraceFences!=1||Fences!=1)
     {Finish(false,FString::Printf(TEXT("substation fence owners=%d drawn=%d trace=%d"),Fences,VisibleFences,TraceFences));return;}
     // Side post at local (9.2,0). No gate upright shares this ray.
     const FVector PostFrom(788050,53621,10),PostTo(788110,53621,10);
     FHitResult RoadHit,CameraHit;
     const FCollisionQueryParams PostQuery(SCENE_QUERY_STAT(S47T02Post),true);
     const auto* FenceNode=WebFence?M->Web->Node(M->Web->NodeOf(WebFence)):nullptr;
     if(!MapFence||WebFences!=1||!FenceNode||FenceNode->Name!=TEXT("prop:substationFence")
        ||FenceNode->Parent!=M->Web->Handle(TEXT("world.legs.road.area.group"))
        ||!WebFence->ComponentHasTag(TEXT("S47.JunctionFenceMasked"))||!WebFence->bHiddenInGame||WebFence->CastShadow
        ||WebFence->GetCollisionEnabled()!=ECollisionEnabled::QueryOnly
        ||WebFence->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Ignore
        ||WebFence->GetCollisionResponseToChannel(ECC_GameTraceChannel1)!=ECR_Ignore
        ||!W->LineTraceSingleByChannel(RoadHit,PostFrom,PostTo,ECC_Visibility,PostQuery)||RoadHit.GetComponent()!=MapFence
        ||!WebFence->LineTraceComponent(CameraHit,PostFrom,PostTo,PostQuery)||CameraHit.GetComponent()!=WebFence
        ||!RoadHit.ImpactPoint.Equals(CameraHit.ImpactPoint,.1)||FMath::Abs(RoadHit.ImpactPoint.X-788080)>5.)
     {Finish(false,TEXT("T02 road fence visibility or Web camera occluder"));return;}
     UE_LOG(LogTemp,Display,TEXT("S47 T02 fence post map=%s camera=%s impact=%s shadow=0"),
        *MapFence->GetPathName(),*WebFence->GetPathName(),*RoadHit.ImpactPoint.ToString());
     if(FenceCycle965)
     {
      FCollisionQueryParams OtherQuery965=PostQuery;
      OtherQuery965.AddIgnoredComponent(MapFence);
      FHitResult OtherHit965;
      if(W->LineTraceSingleByChannel(OtherHit965,PostFrom,PostTo,ECC_Visibility,OtherQuery965))
      {Finish(false,TEXT("T02 secondary road blocker: ")+GetPathNameSafe(OtherHit965.GetComponent()));return;}
      const int32 Index965=M->Web->NodeOf(WebFence);
      if(Index965==INDEX_NONE||FenceNode->Comp.Get()!=WebFence||!WebFence->IsVisible()||M->Web->OutOfArea(WebFence)
         ||(Pass965&&(Index965!=Node965||OriginalWeb965.Get()!=WebFence)))
      {Finish(false,TEXT("T02 changed road Web node"));return;}
      UE_LOG(LogTemp,Display,TEXT("S47 T02 cycle road pass=%d node=%d masked=1"),Pass965,Index965);
     }
     TInlineComponentArray<UStaticMeshComponent*> Parts(M->Web.Get());
     // The field kit replaces the four visible cubes. Only their collision and use traces stay live.
     int32 Kits=0,Blockers=0;
     for(const FS47Rect& B:M->Web->Colliders())if(B.bEnabled&&B.Id==TEXT("substation:t02:culvert"))
     {
      if(B.MinX!=7881.15||B.MaxX!=7882.85||B.MinZ!=527.4||B.MaxZ!=528.4)
      {Finish(false,TEXT("unexpected T02 culvert collision extent"));return;}
      ++Blockers;
     }
     const FTransform FieldPose(FRotator(0,180,0),FVector(789000,53620,-110));
     for(auto* C:Parts)if(IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetStaticMesh()
        &&C->GetStaticMesh()->GetPathName()==TEXT("/Game/SubstationField/SM_SubstationField_Culvert.SM_SubstationField_Culvert"))
      if(const auto* Node=M->Web->Node(M->Web->NodeOf(C));Node&&Node->Name==TEXT("substationField:SM_SubstationField_Culvert")
         &&!M->Web->OutOfArea(C)&&C->GetComponentTransform().Equals(FieldPose,.001)&&C->GetCollisionEnabled()==ECollisionEnabled::NoCollision)++Kits;
     auto Part=[&](const TCHAR* PartName,FVector ExpectedLocation,FVector ExpectedScale)
     {
      int32 Matches=0;
      for(auto* C:Parts)if(IsValid(C)&&C->IsRegistered()&&!C->IsVisible()&&C->bHiddenInGame&&!C->CastShadow&&C->GetStaticMesh())
       if(const auto* Node=M->Web->Node(M->Web->NodeOf(C));Node&&Node->Name==PartName&&!M->Web->OutOfArea(C)
          &&C->GetComponentLocation().Equals(ExpectedLocation,.1)&&C->GetCollisionEnabled()==ECollisionEnabled::QueryOnly
          &&C->GetCollisionResponseToChannel(ECC_GameTraceChannel1)==ECR_Block
          &&M->Web->ObjAt(M->Web->NodeOf(C)).Shown()&&C->GetStaticMesh()->GetPathName()==TEXT("/Engine/BasicShapes/Cube.Cube")
          &&C->GetComponentTransform().Equals(FTransform(FQuat::Identity,ExpectedLocation,ExpectedScale),.001))
       {
        // Probe the front face from 5 cm outside. A different component must not mask the hit.
        const FVector Face=ExpectedLocation-FVector(0,50.*ExpectedScale.Y,0);
        for(bool Complex:{false,true})
        {
         FHitResult Hit;
         const FCollisionQueryParams Query(SCENE_QUERY_STAT(S47T02Face),Complex);
         if(!W->LineTraceSingleByChannel(Hit,Face-FVector(0,5,0),ExpectedLocation,ECC_GameTraceChannel1,Query)
            ||Hit.bStartPenetrating||Hit.GetComponent()!=C||!Hit.ImpactPoint.Equals(Face,.2))
         {
          UE_LOG(LogTemp,Warning,TEXT("S47 T02 trace %s hit %s at %s expected %s"),PartName,*GetNameSafe(Hit.GetComponent()),*Hit.ImpactPoint.ToString(),*Face.ToString());
          return false;
         }
        }
        ++Matches;
       }
      return Matches==1;
     };
     if(!Check(Tagged==1&&A->Actor->GetLevel()->bIsVisible&&M->World->Area==AlarmLeg&&!M->World->bDriving
        &&A->AreaPosThree.Equals(Arc?FVector(-120,.1,529):FVector(-118,-.65,527.8),.001)
        &&S47Three::ToUE(S47FieldFrame::Scene(*A,AlarmLeg)).Equals(Raw,.1)
        &&FMath::Abs(M->Player->Pos.X-7879.)<.05&&FMath::Abs(M->Player->Pos.Z-520.5)<.05
        &&Fences==1&&Kits==1&&Part(TEXT("T02CulvertTop"),FVector(788200,52790,-28),FVector(1.7,1.,.18))&&Part(TEXT("T02CulvertLeft"),FVector(788125,52790,-70),FVector(.2,1.,.72))
        &&Part(TEXT("T02CulvertRight"),FVector(788275,52790,-70),FVector(.2,1.,.72))&&Part(TEXT("T02CulvertInterior"),FVector(788200,52835,-67),FVector(1.3,.04,.64))
        &&Blockers==1,
        TEXT("T02 road walker, unique live marker, fence corner, four culvert parts and blocker")))return;
     if(FenceCycle965&&!Pass965)
     {
      // World-area changes only, no player trip. Never use the old registry entry after Enter.
      OriginalWeb965=WebFence;
      Node965=M->Web->NodeOf(WebFence);
      const auto Anchor965=A->Actor;
      TWeakObjectPtr<ULevel> Road965=A->Actor->GetLevel();
      M->World->Enter(TEXT("saro"));
      auto* Away965=OriginalWeb965.Get();
      FHitResult AwayRay965,AwayCamera965;
      const bool WorldHit965=W->LineTraceSingleByChannel(AwayRay965,PostFrom,PostTo,ECC_Visibility,PostQuery);
      const bool Camera965=Away965&&Away965->LineTraceComponent(AwayCamera965,PostFrom,PostTo,PostQuery)
         &&AwayCamera965.GetComponent()==Away965&&AwayCamera965.ImpactPoint.Equals(CameraHit.ImpactPoint,.1);
      const bool Restored965=Away965&&WorldHit965&&AwayRay965.GetComponent()==Away965
         &&AwayRay965.ImpactPoint.Equals(CameraHit.ImpactPoint,.1)&&Away965->IsRegistered()&&M->World->Area==TEXT("saro")&&M->Web->Area()==TEXT("saro")
         &&!M->World->bDriving&&Road965.IsValid()&&!Road965->bIsVisible
         &&M->Web->NodeOf(Away965)==Node965&&M->Web->Node(Node965)&&M->Web->Node(Node965)->Comp.Get()==Away965
         &&!Away965->ComponentHasTag(TEXT("S47.JunctionFenceMasked"))&&!Away965->bHiddenInGame&&Away965->CastShadow
         &&!Away965->IsVisible()&&M->Web->OutOfArea(Away965)
         &&Away965->GetCollisionEnabled()==ECollisionEnabled::QueryOnly
         &&Away965->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block
         &&Away965->GetCollisionResponseToChannel(ECC_GameTraceChannel1)==ECR_Ignore;
      UE_LOG(LogTemp,Display,TEXT("S47 T02 cycle away node=%d restored=%d camera=%d oldWorldHit=%d hit=%s"),
         Node965,int32(Restored965),int32(Camera965),int32(WorldHit965),*GetPathNameSafe(AwayRay965.GetComponent()));
      M->World->Enter(TEXT("road"));
      Reg.RefreshIfNeeded(W);
      A=Reg.Find(AreaKey,KindKey,PointKey);
      if(!Restored965||!Camera965||!A||A->Source!=S47AnchorRegistry::ESource::LiveActor||!Anchor965.IsValid()
         ||A->Actor!=Anchor965||A->Actor->GetWorld()!=W||A->Actor->GetLevel()!=Road965.Get()
         ||!A->Actor->GetActorLocation().Equals(Raw,.1)||!A->bHasWorldUE||!A->WorldUE.Equals(Raw,.1)||!A->bHasAreaPosThree
         ||M->Web->GetWorld()!=W||M->Web->Area()!=AlarmLeg||!A->Actor->ActorHasTag(Tag)
         ||!S47Three::ToUE(S47FieldFrame::Scene(*A,TEXT("saro"))).Equals(AtSaro,.1))
      {Finish(false,TEXT("T02 departure or returned anchor"));return;}
     }
     }
    }
    // Match ResolveGroundUE's eight-query limit. Verify the only excluded layer is
    // the old Roswell road hidden by Enter. Never discard a blocker in this area.
    auto RoadTrace=[&](bool Complex,FHitResult& Hit,bool& Blocked)
    {
     FCollisionQueryParams Query(SCENE_QUERY_STAT(S47PointRoad),Complex);
     for(int32 Attempt=0;Attempt<8;++Attempt)
     {
      Blocked=W->LineTraceSingleByChannel(Hit,Raw+FVector(0,0,500),Raw-FVector(0,0,900),ECC_Visibility,Query);
      if(!Blocked)return true;
      const auto* C=Hit.GetComponent();
      if(!C||!IsValid(Hit.GetActor()))return false;
      const int32 Index=M->Web->NodeOf(C);
      const auto* Node=Index>=0?M->Web->Node(Index):nullptr;
      const auto* Parent=Node&&Node->Parent>=0?M->Web->Node(Node->Parent):nullptr;
      const bool Inactive=Hit.GetActor()==M->Web.Get()&&!C->IsVisible()&&M->Web->OutOfArea(C)
       &&Parent&&Parent->Name==TEXT("oldroad");
      UE_LOG(LogTemp,Display,TEXT("S47 road trace %s complex=%d hit=%s at=%s hiddenOldRoad=%d"),
       *PointCase,int32(Complex),*GetPathNameSafe(C),*Hit.ImpactPoint.ToString(),int32(Inactive));
      if(!Inactive)return C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&!Hit.GetActor()->IsHidden();
      Query.AddIgnoredComponent(C);
     }
     return false;
    };
    if(Bearing)
    {
     const auto* Bend=Reg.Find(TEXT("road"),TEXT("stage"),TEXT("county_bend"));
     int32 Markers=0,Bends=0;
     for(ULevel* L:W->GetLevels())if(IsValid(L)&&L->bIsVisible)for(AActor* P:L->Actors)if(IsValid(P))
     {
      if(P->ActorHasTag(TEXT("S47Anchor.road.lure.mile_post_7")))++Markers;
      if(P->ActorHasTag(TEXT("S47Anchor.road.stage.county_bend")))++Bends;
     }
     if(!Check(Markers==1&&Bends==1&&A->Actor->GetLevel()->bIsVisible&&M->World->Area==AlarmLeg&&!M->World->bDriving
        &&Bend&&Bend->Source==S47AnchorRegistry::ESource::LiveActor&&Bend->Actor.IsValid()&&Bend->Actor!=A->Actor
        &&Bend->Actor->GetLevel()==A->Actor->GetLevel()&&Bend->Actor->GetActorLocation().Equals(Raw,.1)
        &&A->AreaPosThree.Equals(FVector(0,-2.3755594,520),.001)&&S47Three::ToUE(S47FieldFrame::Scene(*A,AlarmLeg)).Equals(Raw,.1)
        &&M->Player->EyeUE().Equals(FVector(800000.,58000.,-66.706024),5.)&&M->Omen&&M->Audio
        &&Entry&&Entry->AudioLeadS==5.5&&Entry->HoldS==160.&&!F.HasFinding(TEXT("field_manifest_d9_mile_post_7")),
        TEXT("separate live bearing and county bend, road eye 60 m south")))return;
     const TCHAR* RoadOriginal=TEXT("/Game/Signal47/Baked/Caliche_TerrainRoads/SM_Baked_Caliche_TerrainRoads_b47b9676.SM_Baked_Caliche_TerrainRoads_b47b9676");
     const TCHAR* RoadCopy=TEXT("/Game/Signal47/Maps/SM_ED128_N1243.SM_ED128_N1243");
     const TCHAR* RoadProfileMesh=TEXT("/Game/Signal47/WorldEdits/Roads/SM_N1243_Profile.SM_N1243_Profile");
     const TCHAR* RoadMesh=RoadEdit?RoadCopy:RoadWider?RoadProfileMesh:RoadOriginal;
     if(RoadEdit||RoadWider||RoadStock)
     {
      int32 CountStrips=0;
      for(AActor* RoadActor:A->Actor->GetLevel()->Actors)if(IsValid(RoadActor))
      {
       const auto* RoadRoot=Cast<UStaticMeshComponent>(RoadActor->GetRootComponent());
       if(!RoadRoot||!RoadRoot->GetStaticMesh())continue;
       const FString StripPath=RoadRoot->GetStaticMesh()->GetPathName();
       if(StripPath==RoadCopy||StripPath==RoadOriginal||StripPath==RoadProfileMesh)++CountStrips;
      }
      if(CountStrips!=1){Finish(false,TEXT("N1243 requires one road strip"));return;}
     }
     int32 RoadErrors=0;
     for(bool Complex:{false,true})
     {
      FHitResult Hit;
      bool Blocked=false;
      if(!RoadTrace(Complex,Hit,Blocked)||!Blocked){Finish(false,TEXT("missing active road crown"));return;}
      auto* Crown=Cast<UStaticMeshComponent>(Hit.GetComponent());
      if(Hit.bStartPenetrating||Hit.ImpactNormal.Z<.8||!Hit.ImpactPoint.Equals(Raw,.1)
         ||!Hit.GetActor()||Hit.GetActor()->GetLevel()!=A->Actor->GetLevel()||Hit.GetActor()->IsHidden()
         ||!Crown||!Crown->IsRegistered()||!Crown->IsVisible()||Crown->bHiddenInGame||!Crown->GetStaticMesh()
         ||Crown->GetStaticMesh()->GetPathName()!=RoadMesh)
      {Finish(false,TEXT("bearing road crown changed or obstructed by ")+GetPathNameSafe(Hit.GetComponent())+TEXT(" at ")+Hit.ImpactPoint.ToString());return;}
      if(RoadEdit||RoadWider||RoadStock)
      {
       if(!S47FreeformTerrain::IsOn(M->Web.Get())||!S47RoadTerrain::LivingRoadsEnabled()
          ||!M->Web->IsDetachedBakedTerrainNode(1243)||!Hit.GetActor()->ActorHasTag(TEXT("S47Scope.RoadOnly"))
          ||Hit.GetActor()->GetRootComponent()!=Crown||!Crown->GetComponentTransform().Equals(FTransform(FVector(800000,0,0)),.0001))
       {Finish(false,TEXT("N1243 requires live road and detached original"));return;}
       // ED128: interior samples on each of the six changed faces. Both references use the same XY.
       struct FRoadSample {double X,Y,Stock,Edit;};
       static constexpr FRoadSample Samples[]={
        {800274.2000169,38312.0,-207.9980920,-207.9513707},
        {800300.6000186,38488.0,-208.4930920,-208.4463707},
        {800221.4000136,38224.0,-207.2405920,-207.2913707},
        {800274.2000169,38576.0,-207.9980920,-207.9513707},
        {800221.4000136,38488.0,-207.2405920,-207.2913707},
        {800195.0000119,38312.0,-207.0755920,-207.1263707},
       };
       // ED163 wider: LOD0 vertex 1192, local X 480.00003 -> 482.00003 cm at Y 38400.
       // Interior weights 0.78 / 0.11 / 0.11. Stock Z is interpolated at those same shifted XYs.
       static constexpr FRoadSample WiderSamples[]={
        {800494.7600272,38312.0,-212.5948421,-212.5168420},
        {800507.9600238,38488.0,-213.2548421,-213.1768420},
        {800455.1600288,38224.0,-211.3910920,-211.3618420},
        {800428.7600272,38312.0,-210.8960920,-210.8668420},
        {800494.7600272,38576.0,-212.5948421,-212.5168420},
        {800455.1600288,38488.0,-211.3910920,-211.3618420},
       };
       const auto& Probes=RoadWider?WiderSamples:Samples;
       int32 RoadIndex=-1;
       for(const FRoadSample& Pt:Probes)
       {
        const FVector Target(Pt.X,Pt.Y,(RoadEdit||RoadWider)?Pt.Edit:Pt.Stock),Dz(0,0,5);
        const double FloorCm=S47FarmWorld::FloorRoad(Pt.X*.01-8000.,Pt.Y*.01)*100.;
        ++RoadIndex;
        // Keep the unfiltered first hit as the verdict. Extra queries only explain overlapping owners.
        FCollisionQueryParams RoadQ(SCENE_QUERY_STAT(S47RoadEdit),Complex);
        FHitResult Contact,DirectRoad;
        const bool FirstRoad=W->LineTraceSingleByChannel(Contact,Target+Dz,Target-Dz,ECC_Visibility,RoadQ);
        const bool DirectOk=Crown->LineTraceComponent(DirectRoad,Target+Dz,Target-Dz,RoadQ);
        auto ReportRoad=[&](int32 Rank,bool Found,const FHitResult& SampleHit)
        {
         const auto* Part=Found?SampleHit.GetComponent():nullptr;
         const auto* MeshPart=Cast<UStaticMeshComponent>(Part);
         const auto* OwnerRoad=Part?Part->GetOwner():nullptr;
         const int32 WebId=Part&&OwnerRoad==M->Web.Get()?M->Web->NodeOf(Part):INDEX_NONE;
         const auto* NodeRoad=WebId>=0?M->Web->Node(WebId):nullptr;
         const auto* RoadParent=NodeRoad&&NodeRoad->Parent>=0?M->Web->Node(NodeRoad->Parent):nullptr;
         UE_LOG(LogTemp,Display,TEXT("S47 contact159 edit=%d complex=%d i=%d rank=%d hit=%d z=%.6f nz=%.6f crown=%d out=%d visible=%d hidden=%d ownerHidden=%d node=%d parent=%s part=%s mesh=%s"),
          int32(RoadEdit||RoadWider),int32(Complex),RoadIndex,Rank,int32(Found),SampleHit.ImpactPoint.Z,SampleHit.ImpactNormal.Z,
          int32(Part==Crown),int32(Part&&M->Web->OutOfArea(Part)),int32(Part&&Part->IsVisible()),int32(Part&&Part->bHiddenInGame),
          int32(OwnerRoad&&OwnerRoad->IsHidden()),WebId,RoadParent?*RoadParent->Name:TEXT("-"),*GetPathNameSafe(Part),
          MeshPart?*GetPathNameSafe(MeshPart->GetStaticMesh()):TEXT("-"));
        };
        ReportRoad(-1,DirectOk,DirectRoad);
        FHitResult LayerRoad=Contact;
        bool HasLayer=FirstRoad;
        for(int32 Rank=0;;++Rank)
        {
         ReportRoad(Rank,HasLayer,LayerRoad);
         if(RoadCycle&&HasLayer&&Rank>0)++RoadErrors; // also reject a hidden second hit after settling
         if(!HasLayer)break;
         if(Rank>=15||!LayerRoad.GetComponent()){++RoadErrors;break;}
         RoadQ.AddIgnoredComponent(LayerRoad.GetComponent());
         LayerRoad=FHitResult();
         HasLayer=W->LineTraceSingleByChannel(LayerRoad,Target+Dz,Target-Dz,ECC_Visibility,RoadQ);
        }
        if(!FirstRoad||Contact.bStartPenetrating||Contact.GetComponent()!=Crown||Contact.ImpactNormal.Z<.95
           ||!Contact.ImpactPoint.Equals(Target,.012)||!FMath::IsFinite(FloorCm)||FMath::Abs(FloorCm-Contact.ImpactPoint.Z)>.42
           ||!DirectOk||DirectRoad.bStartPenetrating||DirectRoad.GetComponent()!=Crown||DirectRoad.ImpactNormal.Z<.95
           ||!DirectRoad.ImpactPoint.Equals(Target,.012)||FMath::Abs(FloorCm-DirectRoad.ImpactPoint.Z)>.42)
        {
         ++RoadErrors;
         UE_LOG(LogTemp,Display,TEXT("S47 drift159 complex=%d i=%d expected=%.6f observed=%.6f direct=%.6f floor=%.6f"),
          int32(Complex),RoadIndex,Target.Z,Contact.ImpactPoint.Z,DirectRoad.ImpactPoint.Z,FloorCm);
         continue;
        }
        UE_LOG(LogTemp,Display,TEXT("S47 N1243 edit=%d complex=%d x=%.5f y=%.5f z=%.6f floor=%.6f mesh=%s"),
          int32(RoadEdit||RoadWider),int32(Complex),Pt.X,Pt.Y,Contact.ImpactPoint.Z,FloorCm,RoadMesh);
       }
      }
      UE_LOG(LogTemp,Display,TEXT("S47 bearing active crown complex=%d at %s"),int32(Complex),*Hit.ImpactPoint.ToString());
     }
     if(RoadErrors){Finish(false,FString::Printf(TEXT("N1243 collision or floor drift errors=%d"),RoadErrors));return;}
     Snapshot=S47J::New();
    }
    if(TownPoint)
    {
     const FName Tag(*(TEXT("S47Anchor.town.")+KindKey.ToString()+TEXT(".")+PointCase));
     int32 Count=0,References=0;
     const AActor* Sign=nullptr;
     for(ULevel* L:W->GetLevels())if(IsValid(L)&&L->bIsVisible)
     {
      const bool Roads=UWorld::RemovePIEPrefix(L->GetOutermost()->GetName())==Maps+TEXT("Caliche_TerrainRoads");
      for(AActor* P:L->Actors)if(IsValid(P))
      {
       if(P->ActorHasTag(Tag))++Count;
       if(P->IsHidden())continue;
       if(Pole&&Roads&&P->ActorHasTag(TEXT("S47Scope.SharedLandscape")))
       {
        TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Groups(P);
        for(auto* C:Groups)if(IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetStaticMesh()
           &&C->GetStaticMesh()->GetPathName()==TEXT("/Game/Free/Roadside/telephone_poles/StaticMeshes/telephone_poles_Small_Pole1.telephone_poles_Small_Pole1")
           &&C->GetInstanceCount()==58)
        {
         FTransform Pose;
         if(C->GetInstanceTransform(31,Pose,true)&&Pose.GetTranslation().Equals(FVector(801500,219627.460096,751.211946),.1)
            &&Pose.GetScale3D().Equals(FVector(1.,1.,1.10837438),.001)&&Pose.GetRotation().Equals(FQuat::Identity,.0001)
            &&(Pose.TransformPosition(FVector(0,0,C->GetStaticMesh()->GetBoundingBox().Max.Z))+FVector(0,0,100)).Equals(Raw,.1))
            ++References;
        }
       }
       if(Edge&&L==A->Actor->GetLevel()&&P->ActorHasTag(TEXT("S47TownPart.homes.SM_Homes_SignSouth")))
       {
        const auto* C=Cast<UStaticMeshComponent>(P->GetRootComponent());
        if(C&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetStaticMesh()
           &&C->GetStaticMesh()->GetPathName()==TEXT("/Game/CalicheHomes/SM_Homes_SignSouth.SM_Homes_SignSouth")
           &&C->GetComponentLocation().Equals(Raw,.1)&&C->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block)
        {Sign=P;++References;}
       }
      }
     }
     const FVector Local=Pole?FVector(15,20.455504,2196.274601):EdgeShift?FVector(8.7,12.74590387,2315):FVector(8.6,12.747208,2315);
     UE_LOG(LogTemp,Display,TEXT("S47: town point %s markers=%d references=%d eye=%s"),*PointCase,Count,References,*M->Player->EyeUE().ToString());
     if(!Check(Count==1&&References==1&&A->Actor->GetLevel()->bIsVisible&&M->World->Area==AlarmLeg&&!M->World->bDriving
        &&A->AreaPosThree.Equals(Local,.001)&&S47Three::ToUE(S47FieldFrame::Scene(*A,AlarmLeg)).Equals(Raw,.1)
        &&M->Player->EyeUE().Equals(TownEye,5.)&&M->Omen&&M->Audio&&Entry&&Entry->AudioLeadS==(Pole?3.5:5.)
        &&Entry->HoldS==(Pole?135.:140.)&&!F.HasFinding(TEXT("field_manifest_d9_")+PointCase),
        TEXT("live town point, reference and road eye: ")+PointCase))return;
     for(bool Complex:{false,true})
     {
      FHitResult Hit;
      bool Blocked=false;
      if(!RoadTrace(Complex,Hit,Blocked)){Finish(false,TEXT("invalid road trace at ")+PointCase);return;}
      if(Pole?Blocked:(!Blocked||Hit.bStartPenetrating||Hit.GetActor()!=Sign||!Hit.ImpactPoint.Equals(Raw+FVector(0,0,310),.1)))
      {Finish(false,TEXT("unexpected town aerial trace: ")+GetNameSafe(Hit.GetActor()));return;}
     }
     if(EdgeShift)
     {
      // Both simple and complex traces above already required the unique visible sign.
      // Read the active collections consumed by the walker and truck, not the export.
      const auto* EdgeLeg=M->World->LegArea(TEXT("road"));
      if(!EdgeLeg||!Sign||!A->Actor->GetActorLocation().Equals(Raw,.001)||!A->WorldUE.Equals(Raw,.001)
         ||!Sign->GetActorLocation().Equals(Raw,.001)||!A->Actor->ActorHasTag(TEXT("S47Anchor.Group.roadside")))
      {Finish(false,TEXT("missing shifted caliche_edge pairing or drive leg"));return;}
      const auto& EdgeWalk=M->Web->Colliders();
      auto EdgePost=[&](double PostX,double PostZ,int32 Expected)
      {
       auto Matches=[&](const auto& Rect)
       {
        return FMath::Abs(Rect.MinX-(PostX-.15))<1.e-6&&FMath::Abs(Rect.MaxX-(PostX+.15))<1.e-6
          &&FMath::Abs(Rect.MinZ-(PostZ-.15))<1.e-6&&FMath::Abs(Rect.MaxZ-(PostZ+.15))<1.e-6;
       };
       int32 FootCount=0,VehicleCount=0;
       for(const auto& Rect:EdgeWalk)if(Matches(Rect))
       {
        if(!Rect.bEnabled)return false;
        ++FootCount;
       }
       for(const auto& Box:EdgeLeg->Obstacles)if(!Box.bCircle&&Matches(Box))++VehicleCount;
       UE_LOG(LogTemp,Display,TEXT("S47 edge post x=%.2f z=%.2f walk=%d drive=%d"),PostX,PostZ,FootCount,VehicleCount);
       return FootCount==Expected&&VehicleCount==Expected;
      };
      if(!Check(EdgePost(8007.30,2315.,1)&&EdgePost(8010.10,2315.,1)
         &&EdgePost(8007.20,2315.,0)&&EdgePost(8010.,2315.,0)
         &&EdgePost(8007.20,2335.,0)&&EdgePost(8010.,2335.,0),
         TEXT("caliche_edge shifted 10 cm, two sign hits and both live road walk and drive pairs only")))return;
     }
     Snapshot=S47J::New();
    }
    if(OncePoint)
    {
     const FName Tag(*(TEXT("S47Anchor.")+AreaKey.ToString()+TEXT(".lure.")+PointCase));
     int32 Tagged=0;
     for(ULevel* L:W->GetLevels())if(IsValid(L)&&L->bIsVisible)
      for(AActor* P:L->Actors)if(IsValid(P)&&P->ActorHasTag(Tag))++Tagged;
     const FVector Local=Apron?FVector(10.4,0,-11.6):FVector(-720.,-1.7656842,1620.);
     UE_LOG(LogTemp,Display,TEXT("S47 once %s raw=%s local=%s eye=%s"),*PointCase,*A->WorldUE.ToString(),*A->AreaPosThree.ToString(),*M->Player->EyeUE().ToString());
     if(!Check(Tagged==1&&A->Actor->GetLevel()->bIsVisible&&(!ArroyoPoint||A->Actor->GetLevel()==M->Web->BakedOutpostsMainLevel())
        &&M->World->Area==AlarmLeg&&!M->World->bDriving&&M->Omen&&M->Audio&&M->Player->EyeUE().Equals(OnceEye,5.)
        &&A->AreaPosThree.Equals(Local,.001)&&S47Three::ToUE(S47FieldFrame::Scene(*A,AlarmLeg)).Equals(Raw,.1)
        &&Entry&&Entry->bOnce&&Entry->AudioLeadS==(Apron?4.:6.)&&Entry->HoldS==(Apron?130.:180.)
        &&!FS47FieldTicker::HasDone(Entry->Id)&&!F.HasFinding(TEXT("field_manifest_d6_")+PointCase),
        TEXT("unique original one-shot marker, fresh history and measured eye: ")+PointCase))return;
     Snapshot=S47J::New();
     if(Apron)
     {
      const auto* N385=M->Web->Node(385);
      auto* Slab=N385?Cast<UStaticMeshComponent>(N385->Comp.Get()):nullptr;
      if(!IsValid(Slab)||!Slab->GetStaticMesh()){Finish(false,TEXT("missing east walk"));return;}
      const FBox Walk=Slab->GetStaticMesh()->GetBoundingBox().TransformBy(Slab->GetComponentTransform());
      // N385 is a batch. At these XY, LOD0 face 17 is at Z=0 and face 19 at -66 cm.
      // The highest vertex of the whole batch is 3.55 cm above this part of the walk.
      const FVector OnWalk=Slab->GetComponentTransform().TransformPosition(FVector(1040.,-1160.,0.));
      if(!Walk.IsValid||!Walk.IsInsideOrOn(Raw)||!OnWalk.Equals(Raw,.1)
         ||!Walk.Min.Equals(FVector(630.,-1960.,-87.55),.1)||!Walk.Max.Equals(FVector(1300.,1659.941,3.55),.1))
      {Finish(false,TEXT("array apron anchor outside east walk: ")+Walk.ToString());return;}
      int32 Dish=INDEX_NONE;
      for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishId(I)==TEXT("S-03"))Dish=I;
      if(!Check(IsValid(Slab)&&Slab->IsRegistered()&&Slab->IsVisible()&&!Slab->bHiddenInGame&&!M->Web->OutOfArea(Slab)
         &&Slab->GetStaticMesh()&&Slab->GetStaticMesh()->GetPathName()==TEXT("/Game/Web/Geo/geo_001/StaticMeshes/g233.g233")
         &&Dish!=INDEX_NONE&&FMath::Abs(M->Web->DishX(Dish)-9.5)<.01&&FMath::Abs(M->Web->DishZ(Dish)+42.)<.01,
         TEXT("visible service walk and true S-03 axis")))return;
      UE_LOG(LogTemp,Display,TEXT("S47 apron S-03 az=%.3f el=%.3f moving=%d"),M->Web->DishAz(Dish),M->Web->DishEl(Dish),int32(M->Web->DishMoving(Dish)));
     }
     // Accept only the first visible in-area obstruction, as in ResolveGroundUE. A miss
     // is legal for a flying craft at the slab elevation, never for a ground actor.
     const double CentreZ=Apron?Raw.Z:S47RoadTerrain::SurfaceY(Local.X,Local.Z)*100.;
     const FVector From(Raw.X,Raw.Y,CentreZ+(Apron?500.:300.)),To(Raw.X,Raw.Y,CentreZ-(Apron?900.:600.));
     FCollisionQueryParams Query(SCENE_QUERY_STAT(S47OnceGround),ArroyoPoint);
     bool Resolved=false;
     double FloorCm=Raw.Z;
     for(int32 I=0;I<8;++I)
     {
      FHitResult Hit;
      if(!W->LineTraceSingleByChannel(Hit,From,To,ECC_Visibility,Query)){Resolved=Apron;break;}
      auto* C=Hit.GetComponent();
      if(!IsValid(C)||!IsValid(C->GetOwner()))break;
      if(M->Web->OutOfArea(C)||!C->IsRegistered()||!C->IsVisible()||C->bHiddenInGame||C->GetOwner()->IsHidden())
      {Query.AddIgnoredComponent(C);continue;}
      const auto* SM=Cast<UStaticMeshComponent>(C);
      const UStaticMesh* Asset=SM?SM->GetStaticMesh():nullptr;
      FloorCm=Hit.ImpactPoint.Z;
      UE_LOG(LogTemp,Display,TEXT("S47 once %s hit=%s mesh=%s at=%s normal=%s"),*PointCase,*GetPathNameSafe(C),*GetPathNameSafe(Asset),*Hit.ImpactPoint.ToString(),*Hit.ImpactNormal.ToString());
      if(!Asset||Hit.bStartPenetrating||Hit.ImpactNormal.Z<.8)break;
      if(ArroyoPoint)Resolved=Asset->GetPathName()==S47FreeformTerrain::RoadMeshPath()&&Hit.ImpactPoint.Equals(Raw,.1);
      else Resolved=(C==M->Web->Node(385)->Comp.Get()&&FMath::Abs(FloorCm)<.1)
         ||(S47FreeformTerrain::IsRelief(M->Web.Get(),Asset)&&FMath::Abs(FloorCm+62.)<.1);
      break;
     }
     if(!Check(Resolved,TEXT("verified one-shot ground or aerial clearance: ")+PointCase))return;
     S47J::Set(Snapshot,TEXT("pivot"),FloorCm+(Apron?750.:0.));
    }
    const FS47AnchorEntry Original=*A;
    const auto Exact=FS47HiveFieldManifest::ResolveAnchorFor(M,AreaKey,KindKey,PointKey,false);
    if(!Check(Entry&&Entry->bFalseAlarm==Alarm&&Entry->Sys==Channel&&Entry->Area==AreaKey&&Entry->Kind==KindKey&&Entry->AnchorId==PointKey
       &&Exact.Actor==Original.Actor&&Exact.Source==S47AnchorRegistry::ESource::LiveActor&&Exact.Id==PointKey
       &&FS47FreeformSession::NightOf(F.Clock())==N&&!F.QuietNight(N)&&!FS47HiveFieldManifest::ShouldPrioritizeSaro(N)
       &&FS47FieldTicker::PreRollAllows(M,F,N,Hour),TEXT("exact unblocked point before roll: ")+Incident))return;
    if(OncePoint)
    {
     // Exercise the resolver without modifying ignored-night history or live selection.
     const auto Shift=FS47HiveFieldManifest::ResolveAnchorFor(M,TEXT("land"),TEXT("lure"),TEXT("arroyo_bend"),true);
     const auto* West=Reg.Find(TEXT("saro"),TEXT("lure"),TEXT("gate_west"));
     if(!Check(West&&West->Actor.IsValid()&&Shift.Source==S47AnchorRegistry::ESource::LiveActor&&Shift.Actor==West->Actor
        &&Shift.Area==TEXT("saro")&&Shift.Id==TEXT("gate_west")&&!FS47HiveFieldManifest::ShouldPrioritizeSaro(N),
        TEXT("resolver-only SARO redirect keeps gate_west for a ground encounter")))return;
    }
    const auto* Roll=FS47FieldTicker::PickForRoll(F.Seed(),N,Hour,TSet<FName>(),false);
    if(!Check(Roll==Entry,TEXT("live forecast: ")+(Roll?Roll->Id.ToString():FString(TEXT("none")))))return;
    if(Alarm)
    {
     const auto& Before=S47LoudSlots::Tonight();
     if(!Check(Before.Night==N&&!Before.Had(Channel,Incident)&&Before.PendingSight.IsEmpty()
        &&M->Omen&&M->Audio&&Entry->AudioLeadS==(Arc?3.5:Culvert?4.5:4.)&&!Entry->NoticeText.IsEmpty(),T02?TEXT("no previous T02 claim, warning systems ready"):TEXT("no previous brush claim, warning systems ready")))return;
     Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("used"),Before.Used);S47J::Set(Snapshot,TEXT("spent"),Before.Spent);
     if(!T02)M->Player->Place(-4.,-15.5,0.);
     const FVector Aim=S47Three::ToThree(WarningUE-M->Player->EyeUE());
     if(T02)M->Player->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
     M->Player->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);
    }
    if(!Check(F.TestAdvance((N-1)*86400.+Hour*3600.-F.Clock()),TEXT("entered target half hour")))return;
    Go(61);return;
   }
   const auto Rows=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E)
    {return E.Night==N&&E.Sys==Channel&&E.What==Incident;});
   const bool Open=Rows.Num()==1&&Rows[0].End<0&&S47NightTally::Owns(Channel,Incident)&&S47NightTally::Busy()
      &&S47LoudSlots::Tonight().Had(Channel,Incident);
   if(Alarm)
   {
    const auto& Book=S47LoudSlots::Tonight();
    const FString Key=FString::Printf(TEXT("%s:%s"),S47LoudSlots::SysName(Channel),*Incident);
    if(!Entry||!M->Omen||Book.Night!=N||Up||S47NightShape::Live().bPeakSpent||!FS47HiveFieldManifest::Consequences().IsEmpty()
       ||F.HasFinding(FString::Printf(TEXT("field_manifest_d%d_%s"),N,*PointCase))||S47FieldFrame::ActiveLeg(M)!=AlarmLeg||M->World->bDriving)
    {Finish(false,TEXT("invalid false alarm state"));return;}
    const auto Signs=M->Omen->Sources().FilterByPredicate([&](const FS47OmenSource& O){return O.Id==TEXT("ticker:")+Incident;});
    if(Stage==61)
    {
     if(!Check(Open&&Lead&&Book.PendingSight.Contains(Key)&&Book.SpentKeys.Contains(Key)
        &&Book.Used==S47J::Num(Snapshot,TEXT("used"))+1&&Book.Spent==S47J::Num(Snapshot,TEXT("spent"))+1,
        T02?TEXT("one live pending T02 claim and one point spent"):TEXT("one live pending brush claim and one point spent")))return;
     S47J::Set(Snapshot,TEXT("start"),Rows[0].Start);Go(62);return;
    }
    if(Stage==62&&Lead)
    {
     if(!Open||Rows[0].Start!=S47J::Num(Snapshot,TEXT("start"))||!Book.PendingSight.Contains(Key))
     {Finish(false,TEXT("lost false alarm warning"));return;}
     if(Age-At>.35&&(Signs.Num()!=1||!Signs[0].bComing||Signs[0].bResidual||Signs[0].Severity!=.22||Signs[0].Reach!=90.
        ||!S47Three::ToUE(Signs[0].At).Equals(WarningUE,.1)||FVector::Dist(M->Player->EyeUE(),WarningUE)>1200.))
     {Finish(false,TEXT("wrong or missing false alarm omen"));return;}
     if(Age-At>.35)S47J::Set(Snapshot,TEXT("sign"),1.);
     return;
    }
    if(Lead||Rows.Num()!=1||Rows[0].Start!=S47J::Num(Snapshot,TEXT("start"))||Rows[0].End<=Rows[0].Start
       ||Rows[0].Why!=TEXT("false_alarm")||S47NightTally::Busy()||Book.Had(Channel,Incident)||Book.PendingSight.Contains(Key)
       ||Book.SpentKeys.Contains(Key)||Book.Used!=S47J::Num(Snapshot,TEXT("used"))||Book.Spent!=S47J::Num(Snapshot,TEXT("spent")))
    {Finish(false,TEXT("false alarm tally or refund failed"));return;}
    if(Stage==62)
    {
     if(!Check(Age-At>=Entry->AudioLeadS-.4&&S47J::Num(Snapshot,TEXT("sign"))==1.,
       T02?TEXT("T02 omen ended as false_alarm and refunded claim and point"):TEXT("north fence omen ended as false_alarm and refunded claim and point")))return;
     Go(65);return;
    }
    if(Age-At<.45)return;
    if(!Signs.IsEmpty()){Finish(false,TEXT("false alarm omen remained"));return;}
    if(Stage==65)
    {
     // A play-log toast may still be behind other messages. Wait for this line on the actual HUD.
     auto* Hud=M->Hud?M->Hud->HudWidget():nullptr;
     int32 LineCount=0;
     if(!Hud||!VisibleNotice(Hud->AsShared(),Entry->NoticeText,LineCount))
     {
      S47J::Set(Snapshot,TEXT("noticeAt"),0.);
      if(Age-At>20.)Finish(false,TEXT("false alarm warning never reached the visible HUD"));
      return;
     }
     if(S47J::Num(Snapshot,TEXT("noticeAt"))<=0.){S47J::Set(Snapshot,TEXT("noticeAt"),Age);return;}
     if(Age-S47J::Num(Snapshot,TEXT("noticeAt"))<.3)return;
     if(!Check(!FScreenshotRequest::IsScreenshotRequested(),T02?TEXT("T02 warning withdrawn before notice capture"):TEXT("brush warning withdrawn before notice capture")))return;
     UE_LOG(LogTemp,Display,TEXT("S47: %s HUD exact line in %d lines: %s"),T02?*PointCase:TEXT("north fence"),LineCount,*Entry->NoticeText);
     Shot(PointCase);Go(66);return;
    }
    if(FScreenshotRequest::IsScreenshotRequested())return;
    const auto Page=S47NightPage::Collect();
    const auto Lines=S47NightPage::Build(Page).FilterByPredicate([&](const S47NightPage::FRow& R){return R.Id==Incident;});
    if(!Check(Stage==66&&Page.Night==N&&!Page.Granted.Contains(Key)&&Lines.Num()==1&&Lines[0].bStarted&&Lines[0].bEnded
       &&Lines[0].Claim==S47NightPage::EClaim::None&&!Lines[0].bGaze&&!Lines[0].bPhoto&&IFileManager::Get().FileSize(*(Root/(PointCase+TEXT(".png"))))>0,
       T02?TEXT("one closed T02 record without gaze or photo, capture saved"):TEXT("one closed brush record without gaze or photo, capture saved")))return;
    Finish(true,TEXT("PARTIAL: live false alarm ")+PointCase);return;
   }
   if(Stage==61)
   {
    if(!Check(Open&&Lead&&!Up&&!S47NightShape::Live().bPeakSpent,TEXT("one real warning before presentation")))return;
    if(OncePoint)
    {
     const auto& Book=S47LoudSlots::Tonight();
     const FString Key=FString::Printf(TEXT("%s:%s"),S47LoudSlots::SysName(Channel),*Incident);
     if(!Check(Entry&&!FS47FieldTicker::HasDone(Entry->Id)&&Book.Night==N&&Book.bPoints&&Book.PendingSight.Contains(Key)
        &&Book.SpentKeys.Contains(Key)&&Book.Used==1&&Book.Spent==1&&Book.Budget==2,
        TEXT("one point reserved while once credit remains unused")))return;
    }
    if(AirPoint)
    {
     const auto& Book=S47LoudSlots::Tonight();
     const FString Key=FString::Printf(TEXT("%s:%s"),S47LoudSlots::SysName(Channel),*Incident);
     if(!Check(Book.Night==N&&Book.bPoints&&Book.PendingSight.Contains(Key)&&Book.SpentKeys.Contains(Key)
        &&Book.Used==1&&Book.Spent==(Edge?1:3)&&Book.Budget==3,
        TownPoint?TEXT("pending town warning with exact cost"):TEXT("one pending bearing and three points spent before the triangle")))return;
    }
    // Exact authored anchors only. These are test viewpoints, never replacements for an absent actor.
    if(!AirPoint&&!OncePoint)M->Player->Place(AtSaro.X*.01+(Gate?5.:0.),AtSaro.Y*.01+(Gate?2.:Orb?-13.:-6.),0.);
    Go(62);return;
   }
   if(Stage==62&&Lead)
   {
    if(!Open||Up){Finish(false,TEXT("lost or overlapping warning"));return;}
    if(OncePoint&&(!Entry||FS47FieldTicker::HasDone(Entry->Id)))
    {Finish(false,TEXT("premature once credit during warning"));return;}
    if((AirPoint||OncePoint)&&Age-At>.35)
    {
     const auto Omen=M->Omen->Sources().FilterByPredicate([&](const FS47OmenSource& O){return O.Id==TEXT("ticker:")+Incident;});
     if(Omen.Num()!=1||!Omen[0].bComing||Omen[0].bResidual||Omen[0].Reach!=180.
        ||!S47Three::ToUE(Omen[0].At).Equals(Raw,.1)||S47FieldFrame::ActiveLeg(M)!=AlarmLeg)
     {Finish(false,TEXT("missing approach at field anchor"));return;}
     S47J::Set(Snapshot,TEXT("warning"),1.);
    }
    return;
   }
   if(Stage==62||Stage==63)
   {
    bool IsOrb=false;
    const UPrimitiveComponent* Body=FS47HiveFieldManifest::PhotoBody(M,IsOrb);
    const auto* Mesh=Cast<UStaticMeshComponent>(Body);
    const auto* Fx=Cast<UNiagaraComponent>(Body);
    const FString Model=Apron?TEXT("SM_TripoFleet_Saucer"):ArroyoPoint?TEXT("SM_Tripo_Cosmic"):Triangle?TEXT("SM_TripoFleet_Triangle"):Gate?TEXT("SM_Tripo_shadow_man_v2"):TEXT("SM_Tripo_crawler");
    if(!Entry||!Open||!Up||Lead||!S47NightShape::Live().bPeakSpent||F.Held()||M->World->bDriving
       ||S47FieldFrame::ActiveLeg(M)!=AlarmLeg||FS47HiveFieldManifest::ActiveSourceId()!=ExpectedSource
       ||FS47HiveFieldManifest::ActiveAnchorId()!=PointKey||!Body||Body->GetOwner()!=M->Web.Get()||IsOrb!=Orb
       ||(!OncePoint&&!AirPoint&&!Body->GetComponentLocation().Equals(AtSaro+FVector(0,0,Orb?750.:0.),5.))
       ||(Orb?(!Fx||!Fx->IsActive()||Fx->IsComplete()):(!Mesh||!Mesh->GetStaticMesh()||Mesh->GetStaticMesh()->GetName()!=Model)))
    {Finish(false,TEXT("invalid active body or frame: ")+PointCase+(Body?Body->GetComponentLocation().ToString():FString(TEXT(" absent"))));return;}
    if(OncePoint)
    {
     const FVector Pivot(Raw.X,Raw.Y,S47J::Num(Snapshot,TEXT("pivot")));
     const FVector Delta=Mesh->GetComponentLocation()-Pivot;
     const FString AssetPath=Apron?TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer"):TEXT("/Game/Licensed/TripoNew/SM_Tripo_Cosmic.SM_Tripo_Cosmic");
     const auto& Book=S47LoudSlots::Tonight();
     if(!FS47FieldTicker::HasDone(Entry->Id)||S47J::Num(Snapshot,TEXT("warning"))!=1.
        ||!Book.PendingSight.IsEmpty()||Book.Spent!=1||Book.Used!=1||!Mesh->IsRegistered()||!Mesh->IsVisible()||Mesh->bHiddenInGame
        ||Mesh->GetOwner()->IsHidden()||Mesh->GetStaticMesh()->GetPathName()!=AssetPath||Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision
        ||!Mesh->GetComponentScale().Equals(FVector::OneVector,.0001)||Delta.ContainsNaN()||Delta.Size2D()>.1
        ||FMath::Abs(Delta.Z)>(Apron?32.1:.1)||!M->Player->EyeUE().Equals(OnceEye,5.))
     {Finish(false,TEXT("incorrect once credit, visibility, model or placement"));return;}
     const FBox Bounds=Mesh->GetStaticMesh()->GetBoundingBox();
     if(ArroyoPoint&&FMath::Abs(Bounds.Min.Z)>5.)
     {UE_LOG(LogTemp,Display,TEXT("S47 Cosmic bottom %.3f cm from ground"),Bounds.Min.Z);Finish(false,TEXT("verify Cosmic foot contact"));return;}
     if(Apron&&Stage==62)
     {
      const FVector E=Bounds.GetExtent(),Offset=Bounds.GetCenter();
      if(!Bounds.Min.Equals(FVector(-600.12634,-599.20801,-220.86301),.1)||!Bounds.Max.Equals(FVector(600.10822,599.22192,220.82147),.1))
      {Finish(false,TEXT("remeasure saucer bounds"));return;}
      const double R=FVector2D(E.X+FMath::Abs(Offset.X),E.Y+FMath::Abs(Offset.Y)).Size();
      const FVector Mid=Pivot+FVector(0,0,Offset.Z);
      const FCollisionShape Box=FCollisionShape::MakeBox(FVector(R,R,E.Z+32.));
      for(bool Complex:{false,true})
      {
       FHitResult Hit;
       const FCollisionQueryParams Query(SCENE_QUERY_STAT(S47ApronMotion),Complex);
       if(M->Web->GetWorld()->SweepSingleByChannel(Hit,Mid,Mid+FVector(0,0,.01),FQuat::Identity,ECC_Visibility,Box,Query))
       {Finish(false,TEXT("apron motion envelope intersects ")+GetPathNameSafe(Hit.GetComponent()));return;}
      }
     }
     if(Stage==63&&Age-At>=.45)
     {
      const auto Omen=M->Omen->Sources().FilterByPredicate([&](const FS47OmenSource& O){return O.Id==ExpectedSource;});
      if(!Check(Omen.Num()==1&&!Omen[0].bComing&&Omen[0].Reach==(Apron?220.:150.)&&S47Three::ToUE(Omen[0].At).Equals(Pivot,.1),
         TEXT("active one-shot omen at verified pivot")))return;
      // The Cosmic reference pivot is at the feet. Do not aim a visibility test underground.
      if(!S47Gaze::ClearTo(M->Web.Get(),M->Player->EyeUE(),Mesh->GetComponentLocation()+FVector(0,0,75),TArrayView<UPrimitiveComponent* const>(),5.))
      {Finish(false,TEXT("blocked upper gaze sample"));return;}
     }
    }
    else if(Triangle)
    {
     const FVector Pivot=Raw+FVector(0,0,750),Delta=Body->GetComponentLocation()-Pivot;
     if(S47J::Num(Snapshot,TEXT("warning"))!=1.||!Mesh->GetComponentScale().Equals(FVector::OneVector,.0001)
        ||Mesh->GetStaticMesh()->GetPathName()!=TEXT("/Game/Licensed/TripoFleet/ufo_triangle/SM_TripoFleet_Triangle.SM_TripoFleet_Triangle")
        ||Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Delta.ContainsNaN()||Delta.Size2D()>.1||FMath::Abs(Delta.Z)>32.1
        ||!M->Player->EyeUE().Equals(Pole?TownEye:FVector(800000.,58000.,-66.706024),5.))
     {Finish(false,TEXT("wrong bearing model, eye, or motion envelope"));return;}
     if(Stage==62)
     {
      const FBox Local=Mesh->GetStaticMesh()->GetBoundingBox();
      const FVector E=Local.GetExtent(),Offset=Local.GetCenter();
      if(!E.Equals(FVector(599.9591,603.7219,447.9901),.1)||!Offset.Equals(FVector(-.3384,.0829,.0044),.1))
      {Finish(false,TEXT("remeasure triangle bounds"));return;}
      // Enclose all yaw angles and the full +/-32 cm vertical motion, not just this frame.
      const double R=FVector2D(E.X+FMath::Abs(Offset.X),E.Y+FMath::Abs(Offset.Y)).Size();
      const FVector Mid=Pivot+FVector(0,0,Offset.Z);
      const FCollisionShape Box=FCollisionShape::MakeBox(FVector(R,R,E.Z+32.));
      for(bool Complex:{false,true})
      {
       FHitResult Hit;
       const FCollisionQueryParams Query(SCENE_QUERY_STAT(S47BearingMotion),Complex);
       if(M->Web->GetWorld()->SweepSingleByChannel(Hit,Mid,Mid+FVector(0,0,.01),FQuat::Identity,ECC_Visibility,Box,Query))
       {Finish(false,TEXT("bearing motion volume obstructed by ")+GetNameSafe(Hit.GetActor()));return;}
      }
     }
     if(Stage==63&&Age-At>=.45)
     {
      const auto Omen=M->Omen->Sources().FilterByPredicate([&](const FS47OmenSource& O){return O.Id==ExpectedSource;});
      if(!Check(Omen.Num()==1&&!Omen[0].bComing&&Omen[0].Reach==220.&&S47Three::ToUE(Omen[0].At).Equals(Pivot,.1),
         TEXT("triangle motion envelope clear and active omen at road pivot")))return;
      for(double DZ:{-50.,0.,75.})
       if(!S47Gaze::ClearTo(M->Web.Get(),M->Player->EyeUE(),Mesh->GetComponentLocation()+FVector(0,0,DZ),TArrayView<UPrimitiveComponent* const>(),5.))
       {Finish(false,TEXT("obstructed bearing gaze sample"));return;}
     }
    }
    else if(Edge)
    {
     const FVector Pivot=Raw+FVector(0,0,1060);
     if(S47J::Num(Snapshot,TEXT("warning"))!=1.||!Body->GetComponentLocation().Equals(Pivot,.1)
        ||!M->Player->EyeUE().Equals(TownEye,5.))
     {Finish(false,TEXT("wrong south sign orb pose or eye"));return;}
     if(Stage==63&&Age-At>=.45)
     {
      const auto Omen=M->Omen->Sources().FilterByPredicate([&](const FS47OmenSource& O){return O.Id==ExpectedSource;});
      if(!Check(Omen.Num()==1&&!Omen[0].bComing&&Omen[0].Reach==220.&&S47Three::ToUE(Omen[0].At).Equals(Pivot,.1),
         TEXT("active orb and omen above south sign")))return;
      for(double DZ:{-50.,0.,75.})
       if(!S47Gaze::ClearTo(M->Web.Get(),M->Player->EyeUE(),Pivot+FVector(0,0,DZ),TArrayView<UPrimitiveComponent* const>(),5.))
       {Finish(false,TEXT("obstructed orb gaze sample"));return;}
     }
    }
    else if(!Gate)
    {
     // Compare the walker's independent land callback and the visible yard to the real actor, not the ring below.
     const auto Yard=S47FarmWorld::VisibleYardZ(M->Web.Get(),AtSaro);
     if(!Yard.IsSet()||!M->Player->LandFloor){Finish(false,TEXT("missing visible farm yard or walker floor"));return;}
     const double FloorCm=100.*M->Player->LandFloor(AtSaro.X*.01,AtSaro.Y*.01);
     const double BaseCm=Body->GetComponentLocation().Z-(Orb?750.:0.);
     if(!FMath::IsFinite(FloorCm)||!FMath::IsFinite(Yard.GetValue())||FMath::Abs(FloorCm-AtSaro.Z)>5.
        ||FMath::Abs(BaseCm-FloorCm)>5.||FMath::Abs(BaseCm-Yard.GetValue())>5.||FMath::Abs(Yard.GetValue()-FloorCm)>5.)
     {Finish(false,TEXT("farm actor, yard and walker floor disagree"));return;}
     if(Stage==62)UE_LOG(LogTemp,Display,TEXT("S47: farm ground %s anchor=%.3f yard=%.3f walker=%.3f base=%.3f cm"),*PointCase,AtSaro.Z,Yard.GetValue(),FloorCm,BaseCm);
    }
    const FVector Centre=Orb?Body->GetComponentLocation():Body->Bounds.Origin;
    const FVector Eye=M->Player->EyeUE();
    if(Stage==62)
    {
     if(!Check(Age-At>=Entry->AudioLeadS-.4&&FS47HiveFieldManifest::Consequences().IsEmpty(),
       TEXT("active native subject at authored point after lead: ")+Body->GetComponentLocation().ToString()))return;
     const FVector Aim=S47Three::ToThree(Centre-Eye);
     M->Player->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);
     M->Player->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
     Go(63);return;
    }
    if(Age-At<.45)return;
    if(!Check(FVector::DotProduct(M->Player->ForwardUE(),(Centre-Eye).GetSafeNormal())>.99
       &&S47Gaze::ClearTo(M->Web.Get(),Eye,Centre,TArrayView<UPrimitiveComponent* const>(),5.)
       &&!FScreenshotRequest::IsScreenshotRequested(),TEXT("near clear on-foot sightline: ")+PointCase))return;
    Shot(PointCase);Go(64);return;
   }
   if(Stage==64)
   {
    if(Up&&Age-At<6.)return;
    const auto& History=FS47HiveFieldManifest::Consequences();
    if(!Check(!Up&&!Lead&&!Open&&!S47NightTally::Owns(Channel,Incident)&&Rows.Num()==1&&Rows[0].Why==TEXT("seen")
       &&JoinedFieldRow(Incident,ExpectedSource,Channel,N,false)&&Rows[0].End>Rows[0].Start
       &&History.Num()==1&&History[0].SourceId==ExpectedSource&&History[0].Night==N&&History[0].bFollowed
       &&History[0].AnchorId==PointKey&&!History[0].bNextNightAtSaro
       &&F.HasFinding(FString::Printf(TEXT("field_manifest_d%d_%s"),N,*PointCase))
       &&!S47Gaze::PhotoSeenDuring(ExpectedSource,N,0.,1e300)&&IFileManager::Get().FileSize(*(Root/(PointCase+TEXT(".png"))))>0,
       TEXT("one seen row and finding without shutter: ")+PointCase))return;
    if(OncePoint)
    {
     const auto Saved=FS47FieldTicker::Save();
     const auto Done=S47J::Strs(Saved,TEXT("doneOnce"));
     if(!Check(Entry&&FS47FieldTicker::HasDone(Entry->Id)&&Done.Num()==1&&Done[0]==Incident
        &&S47J::Int(Saved,TEXT("rollNight"))==N&&S47J::Int(Saved,TEXT("rollBucket"))==(ArroyoPoint?48:42),
        TEXT("one serialized once credit for the original roll")))return;
    }
    Finish(true,TEXT("PARTIAL: live field sight ")+PointCase);return;
   }
   Finish(false,TEXT("unexpected point stage"));return;
  }
  if(Stage==2)
  {
   if(Age-At<.35)return;
   UWorld* W=M->Web->GetWorld();
   const FString Maps=TEXT("/Game/Signal47/Maps/");
   const FString Outposts=Maps+TEXT("Caliche_Outposts");
   if(!Check(IsValid(W)&&UWorld::RemovePIEPrefix(W->GetOutermost()->GetName())==S47CountyMap::Main
      &&M->World->Area==TEXT("saro")&&M->Web->Area()==TEXT("saro"),
      TEXT("ticker test runs in the main world at SARO")))return;

   // In Freeform at SARO the farm projection is visible beside the original. Count
   // both explicitly, including actors on loaded levels outside the visible iterator.
   ULevel* Original=M->Web->BakedOutpostsMainLevel();
   ULevel* Projected=M->Web->BakedOutpostsFarmSaroLevel();
   if(!Check(IsValid(Original)&&IsValid(Projected)&&Original!=Projected&&Original->bIsVisible&&Projected->bIsVisible,
      TEXT("distinct visible Outposts identity and SARO projection")))return;
   // Independent of Registry, S47FieldFrame and AreaTransform. The road scene has
   // its origin shifted by 8000 m and SARO stands at road (24,-300) m (S47Geo.h).
   const FVector RoadToSaroCm(-802400.,30000.,0.);
   TSet<FString> Identity;
   TSet<ULevel*> Loaded;
   Loaded.Add(W->PersistentLevel.Get());
   bool Projection=false;
   for(ULevelStreaming* Stream:W->GetStreamingLevels())
   {
    if(!Check(IsValid(Stream)&&Stream->GetWorld()==W&&!Stream->GetIsRequestingUnloadAndRemoval()
       &&IsValid(Stream->GetLoadedLevel())&&!Loaded.Contains(Stream->GetLoadedLevel()),
       TEXT("each stream owns a unique loaded layer")))return;
    ULevel* Layer=Stream->GetLoadedLevel();
    Loaded.Add(Layer);
    const FString Asset=UWorld::RemovePIEPrefix(Stream->GetWorldAssetPackageName());
    const FString Src=Stream->PackageNameToLoad.IsNone()?Asset:UWorld::RemovePIEPrefix(Stream->PackageNameToLoad.ToString());
    if(Stream->LevelTransform.Equals(FTransform::Identity,.0001))
    {
     if(!Check(Asset==Src&&!Identity.Contains(Asset)&&(Layer==Original)==(Src==Outposts)&&Layer!=Projected,
        TEXT("original layers have distinct, unaliased identity sources")))return;
     Identity.Add(Asset);
    }
    else if(Layer==Projected||Src==Outposts||Asset==Outposts)
    {
     if(!Check(!Projection&&Layer==Projected&&Src==Outposts&&Asset!=Outposts
        &&Stream->LevelTransform.Equals(FTransform(RoadToSaroCm),.0001),
        TEXT("only the SARO projection duplicates the Outposts source")))return;
     Projection=true;
    }
   }
   if(!Check(Projection&&Identity.Num()==5&&Identity.Contains(Outposts)&&Identity.Contains(Maps+TEXT("Caliche_Town"))
      &&Identity.Contains(Maps+TEXT("SARO_Observatory"))&&Identity.Contains(Maps+TEXT("CalicheWorld_Art"))
      &&Identity.Contains(Maps+TEXT("Caliche_TerrainRoads")),TEXT("all five original identity layers loaded")))return;
   AActor* Authored=nullptr;
   AActor* Copy=nullptr;
   const FName Tag(TEXT("S47Anchor.land.stage.east_ridge"));
   for(ULevel* Level:Loaded)for(AActor* A:Level->Actors)
   {
    if(!IsValid(A)||!A->ActorHasTag(Tag))continue;
    if(!Check(A->IsA<ATargetPoint>()&&A->GetLevel()==Level&&A->GetWorld()==W
       &&((Level==Original&&!Authored)||(Level==Projected&&!Copy)),
       TEXT("no duplicate east_ridge on any original layer or foreign projection")))return;
    if(Level==Original)Authored=A;else Copy=A;
   }
   if(!Check(Authored&&Copy&&Authored!=Copy,TEXT("one authored east_ridge and one projected copy")))return;
   const FVector Raw=Authored->GetActorLocation();
   const FVector SceneM(Raw.X*.01,Raw.Z*.01,Raw.Y*.01);
   const FVector AreaM(SceneM.X-8000.,SceneM.Y,SceneM.Z);
   const FVector AtUE=Raw+RoadToSaroCm;
   if(!Check(!Raw.ContainsNaN()&&Copy->GetActorLocation().Equals(AtUE,.01),
      TEXT("SARO projection matches independent translation from the original actor")))return;
   // For the moved-map replay, supply the baseline and reopened editor reports.
   // The controller mounts a separate edited Outposts map. Never mutate this world.
   const FString Cmd=FCommandLine::Get();
   const bool Moved=Cmd.Contains(TEXT("-TickerMovedFrom"))||Cmd.Contains(TEXT("-TickerExpected"));
   if(Moved)
   {
    auto ReadCm=[&](const TCHAR* Prefix,FVector& V)
    {
     for(int32 I=0;I<3;++I)
     {
      const FString Arg=FString::Printf(TEXT("-%s%ccm="),Prefix,TEXT("XYZ")[I]);
      FString Value;
      if(!FParse::Value(*Cmd,*Arg,Value)||!Value.IsNumeric())return false;
      V[I]=FCString::Atod(*Value);
     }
     return !V.ContainsNaN();
    };
    FVector Before,After;
    if(!Check(ReadCm(TEXT("TickerMovedFrom"),Before)&&ReadCm(TEXT("TickerExpected"),After)
       &&FVector::Dist2D(Before,After)>2.&&Raw.Equals(After,.01),
       TEXT("isolated replay uses the moved map at its reopened editor coordinates")))return;
   }
   UE_LOG(LogTemp,Display,TEXT("S47 ticker east_ridge moved=%d raw_cm=%.6f,%.6f,%.6f saro_cm=%.6f,%.6f,%.6f"),
          int32(Moved),Raw.X,Raw.Y,Raw.Z,AtUE.X,AtUE.Y,AtUE.Z);
   auto& Registry=FS47AnchorRegistry::Get();Registry.RefreshIfNeeded(M->Web->GetWorld());
   const auto* Ref=Registry.Find(TEXT("land"),TEXT("stage"),TEXT("east_ridge"));
   if(!Check(Ref&&Ref->Source==S47AnchorRegistry::ESource::LiveActor&&Ref->Actor.IsValid()&&Ref->bHasAreaPosThree
      &&Ref->bHasWorldUE&&!Ref->AreaPosThree.ContainsNaN()&&Ref->Actor->GetWorld()==M->Web->GetWorld()
      &&Ref->Actor.Get()==Authored&&Ref->WorldUE.Equals(Raw,.01)&&Ref->bHasPosThree
      &&Ref->PosThree.Equals(SceneM,.0001)&&Ref->AreaPosThree.Equals(AreaM,.0001),
      TEXT("east_ridge is a registered level actor at its authored world position")))return;
   const FS47AnchorEntry Point=*Ref;
   const auto Target=FS47HiveFieldManifest::ResolveAnchorFor(M,Point.Area,Point.Kind,Point.Id,false);
   if(!Check(Target.Id==Point.Id&&Target.Kind==Point.Kind&&Target.Area==Point.Area&&Target.Actor==Point.Actor
      &&Target.Source==S47AnchorRegistry::ESource::LiveActor&&Target.bHasAreaPosThree
      &&Target.AreaPosThree.Equals(Point.AreaPosThree,.001),TEXT("ticker resolves the exact live east_ridge stage")))return;
   if(!Check(Target.bHasWorldUE&&Target.WorldUE.Equals(Raw,.01)&&Target.AreaPosThree.Equals(AreaM,.0001)
      &&S47Three::ToUE(S47FieldFrame::Scene(Target,TEXT("saro"))).Equals(AtUE,.01),
      TEXT("production conversion agrees with independently projected editor coordinates")))return;
   Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("x"),AtUE.X);S47J::Set(Snapshot,TEXT("y"),AtUE.Y);
   if(ActivePhoto){S47J::Set(Snapshot,TEXT("roadX"),Raw.X);S47J::Set(Snapshot,TEXT("roadY"),Raw.Y);}
   // N1 bucket 39, two Light candidates, pick .87560 and gate .22165. No forced trigger.
   constexpr double Hour=19.85;
   const auto* Def=FS47FieldTicker::FindDef(FName(*Id));
   const bool Ready=FS47FieldTicker::PreRollAllows(M,F,1,Hour);
   const auto* Forecast=Ready?FS47FieldTicker::PickForRoll(F.Seed(),1,Hour,TSet<FName>(),false):nullptr;
   UE_LOG(LogTemp,Display,TEXT("S47 ticker test forecast: seed=%d day=%d clock=%.3f def=%d ready=%d pick=%s live=%d tutorial=%d held=%d hush=%d world=%d modal=%d leg=%s tally=%d one=%d week=%d weekNight=%d quiet=%d story=%d big=%d lead=%d up=%d"),
    F.Seed(),F.Day(),F.Clock()/3600.,int32(Def&&!Def->bFalseAlarm&&Def->Sys==Sys&&Def->AnchorId==Point.Id),int32(Ready),Forecast?*Forecast->Id.ToString():TEXT("none"),
    int32(F.RulesLive()),int32(F.InTutorial()),int32(F.Held()),int32(F.Director&&F.Director->IsHushed()),int32(M->World->bBusy),int32(M->ModalOpen()),
    *S47FieldFrame::ActiveLeg(M),int32(S47NightTally::Busy()),int32(M->OneAtATime()),int32(FS47WeekCase::Holds(M)),int32(FS47WeekCase::WeekCaseNightHolds(M)),
    int32(S47Cryptid::Quiet()),int32(S47LoudSlots::StoryNight(1)),int32(F.Happenings&&(F.Happenings->BigOwns(1)||F.Happenings->BigLive())),int32(Lead),int32(Up));
   if(!Check(Def&&!Def->bFalseAlarm&&Def->Sys==Sys&&Def->AnchorId==Point.Id
      &&Ready&&Forecast==Def
      &&F.TestAdvance(Hour*3600.-F.Clock()),TEXT("live gates and deterministic bucket predict the horizon light")))return;
   Go(3);return;
  }
  if(BlockTest&&(Stage==82||Stage==83))
  {
   if(FScreenshotRequest::IsScreenshotRequested())return;
   if(Stage==82)
   {
    if(Age-At<.45)return;
    Shot(TEXT("block-viewfinder"));Go(83);return;
   }
   if(Age-At<.1)return;
   const FString Subject=TEXT("lure:barn_yard"),Claim=TEXT("lure_carrier_n23");
   bool Orb=false;
   const auto* Body=Cast<UStaticMeshComponent>(FS47HiveFieldManifest::PhotoBody(M,Orb));
   auto* Cam=M->FieldCamera.Get();
   if(!Check(Up&&!Lead&&!F.Held()&&!M->World->bDriving&&Cam&&Cam->bRaised&&M->PhotoLab&&M->Night&&M->Night->Album
     &&M->Night->Album->Shots().IsEmpty()&&M->Night->Album->Left()==CameraFilm&&S47NightTally::Owns(S47LoudSlots::ESys::Hook,Claim)
     &&FS47HiveFieldManifest::ActiveSourceId()==Subject&&!Orb&&IsValid(Body)&&Body->GetStaticMesh()
     &&Body->GetStaticMesh()->GetPathName()==TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer")
     &&Body->GetComponentScale().Equals(FVector::OneVector)&&Body->GetUpVector().Equals(FVector::UpVector)
     &&IFileManager::Get().FileSize(*(Root/TEXT("block-viewfinder.png")))>0,TEXT("uncredited live Carrier over the farm before obstruction")))return;
   Cam->Sync();
   const FVector Lens=Cam->PhotoLoc,Pivot=Body->GetComponentLocation(),Center=Body->Bounds.Origin;
   const FBox Local=Body->GetStaticMesh()->GetBoundingBox();
   const double R=FMath::Min(FMath::Min(-Local.Min.X,Local.Max.X),FMath::Min(-Local.Min.Y,Local.Max.Y))/FMath::Sqrt(2.);
   const FVector Lower=Pivot+FVector(0.,0.,Local.Min.Z*.5);
   // Mirror BoxSight's corner projection for an independent read of the denied frame.
   FBox2D Region(ForceInit);bool InView=true;
   for(int32 K=0;K<8;++K)
   {
    const auto Q=Cam->Project(S47Three::ToThree(Pivot+FVector(K&1?R:-R,K&2?R:-R,K&4?0.:Local.Min.Z)));
    InView&=Q.bFront&&Q.U>.06&&Q.U<.94&&Q.V>.04&&Q.V<.96;Region+=FVector2D(Q.U,Q.V);
   }
   UWorld* World=M->Web->GetWorld();
   auto Trace=[&](const FVector& To,const UBoxComponent* Expected=nullptr)
   {
    FCollisionQueryParams Query(SCENE_QUERY_STAT(S47BlockProbe),true);Query.AddIgnoredActor(M->Player);
    FHitResult Hit;const bool HitAny=World->LineTraceSingleByChannel(Hit,Lens,To,ECC_Visibility,Query);
    return Expected?HitAny&&Hit.GetComponent()==Expected&&!Hit.bStartPenetrating&&Hit.Time>.45f&&Hit.Time<.55f:
      !HitAny||Hit.GetComponent()==Body;
   };
   auto Clear=[&]{return S47PhotoGaze::InSight(M->Web.Get(),*Cam,Subject)&&Trace(Center)
     &&!S47Cryptid::PhotoHides(*Cam,World,S47Three::ToThree(Center));};
   if(!Check(Local.IsValid&&R>0&&Local.Min.Z<-70.&&Local.Max.Z>0&&Lens.Z<Pivot.Z+Local.Min.Z
     &&FVector::Dist2D(Lens,FVector(7174.,49506.,0.))<20.&&FVector::Dist2D(Pivot,FVector(10400.,46000.,0.))<.1
     &&InView&&Region.GetSize().GetMax()>=.025&&Clear()&&Trace(Lower),TEXT("both photographic rays initially clear at the measured lens")))return;
   auto* Box=NewObject<UBoxComponent>(M->Web.Get(),NAME_None,RF_Transient);
   Box->InitBoxExtent(FVector(4.));Box->SetCanEverAffectNavigation(false);Box->SetGenerateOverlapEvents(false);
   Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Box->SetCollisionResponseToAllChannels(ECR_Ignore);
   Box->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);Box->SetHiddenInGame(true);
   Box->SetWorldLocation((Lens+Lower)*.5);Box->RegisterComponent();
   // Synchronous. No early return or engine tick between registration and destruction.
   const uint64 Frame=GFrameCounter;
   const bool Before=Box->IsRegistered()&&Clear()&&Trace(Lower,Box);
   if(Before)M->PhotoLab->Shutter();
   const bool During=Before&&Cam->PhotoLoc.Equals(Lens,.01)&&Clear()&&Trace(Lower,Box);
   Box->DestroyComponent();
   const bool Removed=(!IsValid(Box)||!Box->IsRegistered())&&Clear()&&Trace(Lower)&&GFrameCounter==Frame;
   const bool Same=FS47HiveFieldManifest::ActiveSourceId()==Subject;
   if(Same)FS47HiveFieldManifest::CancelForTest();
   if(!Check(During&&Removed&&Same,TEXT("only the lower ray hit our box immediately before and after Shutter, both clear after removal")))return;
   const auto& Album=*M->Night->Album;
   if(!Check(Album.Left()==CameraFilm-1&&Album.Shots().Num()==1,TEXT("one physical exposure on loaded film")))return;
   const auto& Photo=Album.Shots()[0];
   TArray<FColor> Pixels;TArray<uint8> Bytes;int32 W=0,H=0,Comma=INDEX_NONE;
   if(!Check(!Photo.bUnavailable&&!Photo.IsDeveloped()&&Photo.Pose.IsSet()&&Photo.Pose->Valid()&&Photo.Pose->Scene==TEXT("saro")
     &&Photo.Pose->Eye.Equals(S47Three::ToThree(Lens),.02)&&Photo.Url.FindChar(TCHAR(','),Comma)
     &&FBase64::Decode(Photo.Url.Mid(Comma+1),Bytes)&&Bytes.Num()>2&&Bytes[0]==0xff&&Bytes[1]==0xd8
     &&FFileHelper::SaveArrayToFile(Bytes,*(Root/TEXT("block-original.jpg")))&&S47Image::DecodePixels(Photo.Url,Pixels,W,H)
     &&((W==640&&H==400)||(W==320&&H==200))&&Pixels.Num()==W*H,TEXT("retained JPEG from the blocked shutter")))return;
   const FVector2D Margin=Region.GetSize()*.25,A=Region.Min+Margin,B=Region.Max-Margin;
   const int32 X0=FMath::CeilToInt(A.X*W),X1=FMath::FloorToInt(B.X*W),Y0=FMath::CeilToInt(A.Y*H),Y1=FMath::FloorToInt(B.Y*H);
   if(X1-X0<2||Y1-Y0<2){Finish(false,TEXT("undersized lower-hull sample"));return;}
   double Sum=0;
   for(int32 Y=Y0;Y<Y1;++Y)for(int32 X=X0;X<X1;++X){const FColor& C=Pixels[Y*W+X];Sum+=.3*C.R+.59*C.G+.11*C.B;}
   const double Mean=Sum/((X1-X0)*(Y1-Y0)),Limit=S47CameraKit::DarkThreshold(F.HasKit(TEXT("film")),Cam->bLastFlash);
   Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("mean"),Mean);S47J::Set(Snapshot,TEXT("limit"),Limit);
   S47J::Set(Snapshot,TEXT("crop"),TArray<double>{double(X0),double(Y0),double(X1),double(Y1)});
   S47J::Set(Snapshot,TEXT("photo"),Photo.Id);S47J::Set(Snapshot,TEXT("lens"),Lens.ToString());
   UE_LOG(LogTemp,Display,TEXT("S47 block photo %s lower mean %.3f threshold %.3f lens %s upper %s lower %s current frame %d"),
    *Photo.Id,Mean,Limit,*Lens.ToString(),*Center.ToString(),*Lower.ToString(),int32(GFrameCounter==Frame));
   const auto Rows=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E){return E.Night==23&&E.What==Claim;});
   const auto Slots=S47Hive::TonightEmissions().FilterByPredicate([](const FS47HiveEmission& E){return E.bLure;});
   const auto Watches=S47Gaze::Records().FilterByPredicate([&](const S47Gaze::FRecord& G){return G.Night==23&&G.Id==Subject;});
   if(!Check(Mean>=Limit&&Photo.Grade==S47PhotoLoop::GradeNone&&Photo.GazeSeen.IsEmpty()
     &&Photo.Targets.ContainsByPredicate([](const auto& T){return T.Key==FS47FreeformSession::NightReadTarget;})
     &&!Photo.Targets.ContainsByPredicate([](const auto& T){return T.Key.StartsWith(TEXT("field-manifest:"));})
     &&Watches.Num()==1&&Watches[0].Verdict!=S47Gaze::EVerdict::Seen&&!S47Gaze::PhotoSeenDuring(Subject,23,0.,1e300),TEXT("lit lower hull with no credited photo, field target or photo gaze")))return;
   if(!Check(!FS47HiveFieldManifest::Active()&&!S47NightTally::Busy()&&Rows.Num()==1&&Rows[0].Why==TEXT("cancelled")
     &&Rows[0].GazeId==Subject&&Rows[0].End>Rows[0].Start&&Slots.Num()==1&&Slots[0].Night==23&&Slots[0].Slot==S47HiveCore::MaxPlan
     &&Slots[0].Heard==ES47HiveHeard::None&&FS47HiveFieldManifest::Consequences().IsEmpty()
     &&FS47HiveFieldManifest::IgnoredCount()==0&&FS47HiveFieldManifest::FollowedCount()==0
     &&!FS47HiveFieldManifest::ShouldPrioritizeSaro(24)&&!F.HasFinding(TEXT("field_manifest_d23_barn_yard")),
     TEXT("single cancelled Hook, no Followed, Ignored or evidence consequence")))return;
   Finish(true,TEXT("PARTIAL: Carrier lower-hull obstruction, one denied exposure and controlled cancellation"));return;
  }
  if(DrivePhoto&&Stage>=88)
  {
   constexpr int32 N=23;
   const FString Subject=TEXT("lure:barn_yard"),Claim=TEXT("lure_carrier_n23"),Finding=TEXT("field_manifest_d23_barn_yard");
   const auto Hook=S47LoudSlots::ESys::Hook;
   if(!M->Night||!M->Night->Album||!M->FieldCamera||!M->PhotoLab||!M->FieldCamera->bHave||F.Seed()!=PointSeed)
   {Finish(false,TEXT("lost original photo equipment or Carrier seed"));return;}
   auto& Album=*M->Night->Album;
   const auto Rows=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E)
    {return E.Night==N&&E.Sys==Hook&&E.What==Claim;});
   const auto Lures=S47Hive::TonightEmissions().FilterByPredicate([](const FS47HiveEmission& E){return E.bLure;});
   const bool SameSlot=Lures.Num()==1&&Lures[0].Night==N&&Lures[0].Slot==S47HiveCore::MaxPlan;
   const bool SameHook=Rows.Num()==1&&Rows[0].Start==S47J::Num(Snapshot,TEXT("hookStart"),-2.)
     &&Rows[0].GazeId==Subject;
   const auto Matched=[&](const FS47AlbumShot& Exposure)
   {
    int32 Matches=0;
    for(const auto& Pair:Exposure.Targets)if(Pair.Key==S47PhotoGaze::FieldKey(Subject))++Matches;
    return Matches==1&&Exposure.GazeSeen==Subject&&Exposure.Grade>=S47PhotoLoop::GradeFaint
       &&Exposure.Grade<=S47PhotoLoop::GradeClose&&!Exposure.bUnavailable&&!Exposure.IsDeveloped()
       &&Exposure.Pose.IsSet()&&Exposure.Pose->Valid()&&Exposure.Pose->Scene==TEXT("saro");
   };
   if(Stage==88)
   {
    if(Age-At<.1||FScreenshotRequest::IsScreenshotRequested())return;
    bool Orb=false;
    const auto* Body=Cast<UStaticMeshComponent>(FS47HiveFieldManifest::PhotoBody(M,Orb));
    if(!Check(Up&&!Lead&&SameSlot&&Lures[0].StartClock<=F.Clock()&&F.Clock()<Lures[0].EndClock&&Lures[0].Heard==ES47HiveHeard::None&&SameHook
      &&Rows[0].End<0&&S47NightTally::Owns(Hook,Claim)&&FS47HiveFieldManifest::ActiveSourceId()==Subject
      &&FS47HiveFieldManifest::ActiveAnchorId()==TEXT("barn_yard")&&!Orb&&IsValid(Body)&&Body->IsRegistered()
      &&Body->IsVisible()&&!Body->bHiddenInGame&&Body->GetOwner()==M->Web.Get()&&Body->GetStaticMesh()
      &&Body->GetStaticMesh()->GetPathName()==TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer")
      &&!F.HasFinding(Finding)&&FS47HiveFieldManifest::Consequences().IsEmpty()&&!S47Gaze::PhotoSeenDuring(Subject,N,0.,1e300)
      &&M->World->Area==TEXT("saro")&&M->Web->Area()==TEXT("saro")&&!M->Web->IsHidden()&&!F.Held()
      &&!M->World->bDriving&&!M->World->bBusy&&!M->ModalOpen()&&M->FieldCamera->bRaised
      &&Album.Left()==CameraFilm&&Album.Shots().Num()==CameraShots
      &&IFileManager::Get().FileSize(*(Root/TEXT("carrier-viewfinder.png")))>0,
      TEXT("same open Hook, uncredited slot and registered saucer in original SARO scene at shutter")))return;
    M->FieldCamera->Sync();
    const FVector Lens=M->FieldCamera->PhotoLoc,Center=Body->GetComponentLocation();
    const FRotator Look=M->FieldCamera->PhotoRot;
    if(!Check(FVector::Dist2D(Center,FVector(10400.,46000.,0.))<.1&&FMath::Abs(Center.Z-709.7603)<=32.2
      &&FVector::Dist(Lens,M->Player->EyeUE())<100.&&FVector::Dist2D(Lens,Center)<5500.
      &&FVector::DotProduct(Look.Vector(),(Center-Lens).GetSafeNormal())>.996
      &&S47PhotoGaze::InFrame(Lens,Look,M->FieldCamera->LensFov(),double(US47FieldCamera::PHOTO_W)/US47FieldCamera::PHOTO_H,Center)
      &&S47PhotoGaze::InSight(M->Web.Get(),*M->FieldCamera,Subject),TEXT("production sight check on live Carrier, in frame from the driver's exit")))return;
    S47J::Set(Snapshot,TEXT("shutter"),F.Clock());
    M->PhotoLab->Shutter();
    if(!Check(Album.Shots().Num()==CameraShots+1&&Album.Left()==CameraFilm-1,TEXT("one native exposure consumed exactly one film frame")))return;
    const auto& Original=Album.Shots().Last();
    RetainedPhotoId=Original.Id;RetainedPhotoUrl=Original.Url;
    S47J::Set(Snapshot,TEXT("id"),Original.Id);S47J::Set(Snapshot,TEXT("grade"),Original.Grade);
    S47J::Set(Snapshot,TEXT("gaze"),Original.GazeSeen);S47J::Set(Snapshot,TEXT("filmLeft"),Album.Left());
    TArray<uint8> Bytes;int32 Comma=INDEX_NONE;TArray<FColor> Pixels;int32 Width=0,Height=0;
    if(!Check(Original.Url.FindChar(TCHAR(','),Comma)&&FBase64::Decode(Original.Url.Mid(Comma+1),Bytes)
       &&Bytes.Num()>2&&Bytes[0]==0xff&&Bytes[1]==0xd8&&FFileHelper::SaveArrayToFile(Bytes,*(Root/TEXT("carrier-original.jpg")))
       &&S47Image::DecodePixels(Original.Url,Pixels,Width,Height)&&((Width==640&&Height==400)||(Width==320&&Height==200))
       &&Pixels.Num()==Width*Height&&!Original.Id.IsEmpty()&&Matched(Original)
       &&Original.Pose->Eye.Equals(S47Three::ToThree(Lens),.02)
       &&FVector::DotProduct(Original.Pose->Forward,(S47Three::ToThree(Center)-Original.Pose->Eye).GetSafeNormal())>.996
       &&S47Gaze::PhotoSeenDuring(Subject,N,0.,1e300),TEXT("actual graded carrier JPEG, pose, exact target and new photo credit")))return;
    M->PhotoLab->Toggle();Go(89);return;
   }
   if((Stage==89&&Up&&Age-At<.5)||(Stage==90&&Age-At<.5))return;
   const auto& History=FS47HiveFieldManifest::Consequences();
   if(!Check(!Up&&!Lead&&!S47NightTally::Owns(Hook,Claim)&&SameSlot&&Lures[0].Heard==ES47HiveHeard::Followed
      &&F.HasFinding(Finding)&&History.Num()==1&&History[0].Night==N&&History[0].SourceId==Subject
      &&History[0].Area==TEXT("farm")&&History[0].AnchorId==TEXT("barn_yard")&&History[0].bFollowed&&!History[0].bNextNightAtSaro
      &&FS47HiveFieldManifest::FollowedCount()==1&&FS47HiveFieldManifest::IgnoredCount()==0
      &&!FS47HiveFieldManifest::ShouldPrioritizeSaro(N+1)&&Album.Left()==CameraFilm-1&&Album.Shots().Num()==CameraShots+1
      &&Album.Shots().Last().Id==RetainedPhotoId&&Album.Shots().Last().Url==RetainedPhotoUrl&&Matched(Album.Shots().Last())
      &&Album.Shots().Last().Grade==S47J::Int(Snapshot,TEXT("grade"),-1),
      TEXT("exact album exposure, one followed lure, finding and slot six result, no ignored consequence")))return;
   if(!F.EventPlaces||F.EventPlaces->TimesUsed(TEXT("barn"))!=1||F.EventPlaces->LastNight(TEXT("barn"))!=N
      ||F.EventPlaces->LastKind(TEXT("barn"))!=TEXT("lights"))
   {Finish(false,TEXT("Carrier did not leave one barn light report across Continue"));return;}
   UE_LOG(LogTemp,Display,TEXT("S47 Carrier town report stage%d: lights at barn once on night %d"),Stage,N);
   if(Stage==89)
   {
    // This watcher may already have looked toward the barn during the drive. Require
    // the actual photograph as the reason the Hook ended, irrespective of prior gaze time.
    const auto Page=S47NightPage::Collect();
    const auto Lines=S47NightPage::Build(Page).FilterByPredicate([&](const S47NightPage::FRow& R)
     {return R.Id==Claim||R.Id==Subject;});
    const auto Gaze=Page.Gaze.FilterByPredicate([&](const S47Gaze::FRecord& R){return R.Night==N&&R.Id==Subject;});
    if(!Check(SameHook&&Rows[0].End>Rows[0].Start&&Rows[0].End>=S47J::Num(Snapshot,TEXT("shutter"))
       &&Rows[0].Why==TEXT("photographed")&&Page.Night==N&&Page.Granted.Contains(TEXT("hook:")+Claim)
       &&Page.Photo.Contains(Subject)&&Gaze.Num()==1&&Gaze[0].Verdict==S47Gaze::EVerdict::Seen
       &&Lines.Num()==1&&Lines[0].Id==Claim&&Lines[0].bStarted&&Lines[0].bEnded&&Lines[0].bGaze&&Lines[0].bPhoto
       &&Lines[0].Claim==S47NightPage::EClaim::Claimed&&Lines[0].Verdict==S47Gaze::EVerdict::Seen&&Lines[0].Secs==Gaze[0].Secs,
       TEXT("F10 joined one photographed Hook to its exact Carrier gaze and photo")))return;
    S47J::Set(Snapshot,TEXT("f10Reason"),Rows[0].Why);S47J::Set(Snapshot,TEXT("hookEnd"),Rows[0].End);
    S47J::Set(Snapshot,TEXT("gazeSeconds"),Lines[0].Secs);
    if(!Restore(TEXT("carrier-photo")))return;
    Go(90);return;
   }
   FString Text;
   if(!Check(Stage==90&&Restores==2&&FFileHelper::LoadFileToString(Text,*(Root/TEXT("carrier-photo.json"))),
     TEXT("reopened original disk state after Continue")))return;
   const auto Disk=S47J::Read(Text),Session=S47J::Obj(Disk,TEXT("freeform"));
   const auto Manifest=S47J::Obj(Session,TEXT("hiveManifest")),Plan=S47J::Obj(S47J::Obj(Session,TEXT("hive")),TEXT("plan"));
   const auto Heard=S47J::Nums(Plan,TEXT("heard"));
   const auto Photos=S47J::Arr(S47J::Obj(Disk,TEXT("album")),TEXT("shots")),EventsOnDisk=S47J::Arr(Manifest,TEXT("consequences"));
   if(!Check(Photos.Num()==1&&EventsOnDisk.Num()==1&&Photos[0].IsValid()&&EventsOnDisk[0].IsValid(),
     TEXT("one stored exposure and one stored outcome")))return;
   const auto Frame=Photos[0]->AsObject(),Outcome=EventsOnDisk[0]->AsObject();
   if(!Check(S47J::Int(Manifest,TEXT("lastLureNight"))==N&&S47J::Int(Manifest,TEXT("followed"))==1
     &&S47J::Int(Manifest,TEXT("ignored"),-1)==0&&S47J::Int(Outcome,TEXT("night"))==N&&S47J::Bool(Outcome,TEXT("followed"))
     &&S47J::Str(Outcome,TEXT("source"))==Subject&&S47J::Str(Outcome,TEXT("anchor"))==TEXT("barn_yard")
     &&S47J::Int(Plan,TEXT("night"))==N&&S47J::Bool(Plan,TEXT("lure"))&&Heard.IsValidIndex(S47HiveCore::MaxPlan)
     &&Heard[S47HiveCore::MaxPlan]==int32(ES47HiveHeard::Followed)&&S47J::Str(Frame,TEXT("id"))==RetainedPhotoId
     &&S47J::Str(Frame,TEXT("url"))==RetainedPhotoUrl&&S47J::Str(Frame,TEXT("gz"))==Subject,
     TEXT("disk carries exact exposure, followed slot, history and spent lure guard")))return;
   Finish(true,TEXT("PARTIAL: Carrier drive photo, F10 and disk Continue. Inspect the original frame separately."));return;
  }
  if(DriveProbe&&Stage>=82)
  {
   // One isolated process. Travel starts with the real garage controls and boarding callback,
   // excludes walking to the garage. No clock jumps or player/truck placements on this leg.
   struct FRun
   {
    TArray<FVector2D> Route;
    FVector2D Last=FVector2D::ZeroVector;
    FVector Park=FVector::ZeroVector;
    int32 Index=0;
    double Clock=0,Metres=0,Active=0,Wall=0;
    bool bEnded=false;
    double LastReport=-1.;
    int32 LastStage=0;
   };
   static FRun Run;
   auto* W=M->World.Get();auto* Walker=M->Player.Get();
   const bool Live=Up&&FS47HiveFieldManifest::ActiveSourceId()==TEXT("lure:barn_yard")
     &&FS47HiveFieldManifest::ActiveAnchorId()==TEXT("barn_yard");
   if(!M->EastWing){Finish(false,TEXT("missing garage"));return;}
   if(Stage!=Run.LastStage||Age-Run.LastReport>=1.)
   {
    const auto* Cab=W->CabDrive();
    UE_LOG(LogTemp,Display,TEXT("S47 drive stage=%d age=%.2f clock=%.2f door=%.2f busy=%d driving=%d held=%d handling=%d live=%d step=%d metres=%.2f cab=%s speed=%.2f player=%s"),
     Stage,Age,F.Clock(),S47J::Num(M->EastWing->Save(),TEXT("garage"),-1.),int32(W->bBusy),int32(W->bDriving),int32(F.Held()),
     int32(Cab&&Cab->bHandling),int32(Live),Run.Index,Run.Metres,Cab?*Cab->Pos.ToString():TEXT("none"),Cab?Cab->Speed:0.,*Walker->Pos.ToString());
    Run.LastStage=Stage;Run.LastReport=Age;
   }
   if(!Run.bEnded&&!Live)
   {
    Run.bEnded=true;
    UE_LOG(LogTemp,Display,TEXT("S47 drive carrier ended stage=%d drive_m=%.2f elapsed_clock=%.3f"),Stage,Run.Metres,F.Clock()-S47J::Num(Snapshot,TEXT("start")));
    S47J::Set(Snapshot,TEXT("lostAtWorldS"),F.Clock()-S47J::Num(Snapshot,TEXT("start")));
    S47J::Set(Snapshot,TEXT("lostAtM"),Run.Metres);
   }
   if(!M->EastWing||!M->Night||!M->Night->Album||!M->PhotoLab||!M->FieldCamera||!M->FieldCamera->bHave
     ||W->Autopilot||W->TestInput||W->bCommuteVehicle||W->Area!=TEXT("saro")||M->Web->Area()!=TEXT("saro"))
   {Finish(false,TEXT("lost SARO, camera or exclusive hand controls"));return;}
   if(Stage==82)
   {
    if(!Check(Live&&Walker->OnUse&&!Walker->TestMove&&!W->bBusy&&!W->bDriving&&!F.Held()
      &&FVector2D(Walker->Pos.X-38.,Walker->Pos.Z-5.215).Size()<2.2
      &&S47J::Num(M->EastWing->Save(),TEXT("garage"),1.)==0.,TEXT("Carrier active before the garage control")))return;
    Walker->OnUse(TEXT("eastwing:garage-door-in"));Go(83);return;
   }
   if(Stage==83)
   {
    if(S47J::Num(M->EastWing->Save(),TEXT("garage"),0.)<.95)return;
    W->Roam(TEXT("saro"));Go(84);return;
   }
   if(Stage==84||Stage==85)
   {
    auto* D=W->CabDrive();
    // The cab takes over the view before the boarding fade gives input back.
    if(Stage==84&&(W->bBusy||!W->bDriving||!Walker->bCameraHeld||!D||!D->bHandling
      ||!Walker->IsActive()||F.Held()||!M->Story||M->Story->IsCinematic()||M->UI->Faded()))return;
    if(!D||!W->bDriving||!Walker->bCameraHeld||!Walker->IsActive()||!Walker->GetController()
      ||!D->bHandling||!D->bSlopeFeel||W->bBusy||F.Held()||!D->LastStop.IsEmpty())
    {Finish(false,FString::Printf(TEXT("unexpected halt or controller change active=%d pc=%d driving=%d camera=%d handling=%d slope=%d busy=%d held=%d: %s"),
       int32(Walker->IsActive()),int32(Walker->GetController()!=nullptr),int32(W->bDriving),int32(Walker->bCameraHeld),
       int32(D&&D->bHandling),int32(D&&D->bSlopeFeel),int32(W->bBusy),int32(F.Held()),D?*D->LastStop:TEXT("no cab")));return;}
    const FVector2D P(D->Pos.X,D->Pos.Z);
    if(Stage==84)
    {
     if(!Check(W->CabTruck()&&W->CabTruck()->TripoJeep()&&P.Equals(FVector2D(35.4,-.4),.25)
       &&FMath::Cos(D->Heading)<-.995&&FMath::Abs(D->Speed)<.1,TEXT("stationary service Jeep at its original garage pose")))return;
     Run.Last=P;Run.Clock=F.Clock();Run.Wall=FPlatformTime::Seconds();
     auto& R=Run.Route;
     // East wing exit and S47Legs junction. Blend westbound apron into the southbound lane.
     R={{35.4,5.5},{35.4,14.5}};
     auto AppendTurn=[&](double X,double Z,double Radius,double Begin,double End)
     {
      for(int32 K=1;K<=9;++K){const double A=FMath::DegreesToRadians(Begin+(End-Begin)*K/9.);
       R.Add(FVector2D(X+Radius*FMath::Cos(A),Z+Radius*FMath::Sin(A)));}
     };
     AppendTurn(29.4,14.5,6.,0.,90.);
     R.Append({{20.,20.5},{15.,20.5},{11.,21.1},{5.,23.9},{1.,24.5},{-19.8,24.5}});
     AppendTurn(-19.8,30.5,6.,-90.,-180.);
     R.Append({{-25.8,46.},{-25.8,488.}});
     // Approach from SARO (+Z), then follow FarmWorldTest through the gate to its proven stop.
     AppendTurn(-17.8,488.,8.,180.,90.);
     for(const FVector& Q:{FVector(12,0,196),FVector(28,0,196.7),FVector(55,0,197.6),FVector(80,0,198),FVector(96,0,196.8)})
     {const FVector Here=S47FarmWorld::RoadToArea(W->Area,Q);R.Add(FVector2D(Here.X,Here.Z));}
     Go(85);
    }
    else
    {
     const double StepM=(P-Run.Last).Size();
     if(!FMath::IsFinite(StepM)||StepM>5.){Finish(false,TEXT("discontinuous drive"));return;}
     Run.Metres+=StepM;Run.Last=P;Run.Active+=FMath::Min(Dt,.1);
    }
    const auto& R=Run.Route;
    while(R.IsValidIndex(Run.Index+1))
    {
     const FVector2D To=R[Run.Index]-P;
     if(To.Size()>.85&&(To|(R[Run.Index+1]-R[Run.Index]))>=0.)break;
     ++Run.Index;
    }
    const FVector2D Prev=Run.Index?R[Run.Index-1]:FVector2D(35.4,-.4);
    const FVector2D Span=R[Run.Index]-Prev;
    if((P-Prev-Span*FMath::Clamp(((P-Prev)|Span)/Span.SizeSquared(),0.,1.)).Size()>2.){Finish(false,FString::Printf(TEXT("lost vehicle path at %s, heading %.3f, next waypoint %d (%s)"),*P.ToString(),D->Heading,Run.Index,*R[Run.Index].ToString()));return;}
    const double Final=(R.Last()-P).Size();
    if(Final<.45)
    {
     Walker->TestMove=FVector2D(0.,D->Speed>.025?1.:D->Speed<-.025?-1.:0.);
     if(FMath::Abs(D->Speed)>.07)return;
     Walker->TestMove.Reset();
     if(!W->CabTruck()){Finish(false,TEXT("lost Jeep"));return;}
     Run.Park=W->CabTruck()->Position;
     const double GameS=F.Clock()-Run.Clock;
     UE_LOG(LogTemp,Display,TEXT("S47 drive arrival m=%.3f active_s=%.3f world_s=%.3f wall_s=%.3f live=%d"),
       Run.Metres,Run.Active,GameS,FPlatformTime::Seconds()-Run.Wall,int32(Live));
     S47J::Set(Snapshot,TEXT("metres"),Run.Metres);S47J::Set(Snapshot,TEXT("activeS"),Run.Active);
     S47J::Set(Snapshot,TEXT("driveWorldS"),GameS);S47J::Set(Snapshot,TEXT("liveAtStop"),Live);
     if(!Check(Run.Index==R.Num()-1&&Run.Metres>600.&&Run.Active>0&&GameS>0.
       &&FMath::Abs(FS47FreeformSession::AdvanceClock(Run.Clock,Run.Active)-F.Clock())<3.
       &&W->GetOutHere(),TEXT("continuous player drive and normal stationary egress at Alderete")))return;
     Go(86);return;
    }
    const bool Highway=P.Y>40.&&P.Y<488.&&P.X<-23.;
    const double Cap=Highway?FMath::Min(21.,FMath::Sqrt(9.+7.*FMath::Max(0.,481.-P.Y))):
     P.Y>490.&&P.X>5.?6.:3.5;
    FVector2D From=P,Aim=R.Last();double Look=FMath::Max(2.5,D->Speed*.65);
    for(int32 K=Run.Index;K<R.Num();++K)
    {
     const FVector2D V=R[K]-From;const double Len=V.Size();
     if(Len>=Look){Aim=From+V*(Look/Len);break;}
     Look-=Len;From=R[K];
    }
    const FVector2D V=Aim-P;
    const double Right=V.X*FMath::Cos(D->Heading)-V.Y*FMath::Sin(D->Heading);
    const double Steer=D->SteerFor(2.*Right/FMath::Max(.1,V.SizeSquared()));
    const double Throttle=FMath::Clamp((FMath::Min(Cap,FMath::Max(.18,Final*.8))-D->Speed)*.8,-1.,1.);
    Walker->TestMove=FVector2D(Steer,-Throttle);return;
   }
   if(W->bDriving||W->bBusy||Walker->bCameraHeld||F.Held()||!M->Story||M->Story->IsCinematic()||M->UI->Faded()||!Walker->IsActive()||Age-At<.5)return;
   const FVector Target=S47Three::ToUE(S47FarmWorld::RoadToArea(W->Area,FVector(128.,7.1,160.)));
   const FVector Eye=Walker->EyeUE();
   if(!Target.Equals(FVector(10400.,46000.,710.),.01)||FVector::Dist2D(Eye,Target)>5400.
     ||FVector::Dist(W->ServicePosition(),Run.Park)>.1||M->Web->IsHidden())
   {Finish(false,TEXT("wrong farm stop, projection or parked Jeep"));return;}
   if(Stage==86)
   {
    const FVector Aim=S47Three::ToThree(Target-Eye);
    Walker->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);Walker->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
    M->PhotoLab->Toggle();Go(87);return;
   }
   M->FieldCamera->Sync();
   const FVector Lens=M->FieldCamera->PhotoLoc;const FRotator View=M->FieldCamera->PhotoRot;
   S47Gaze::FBlock Block;
   const bool Clear=S47Gaze::ClearToWhy(M->Web.Get(),Lens,Target,{},1.,&Block);
   const double Elapsed=F.Clock()-S47J::Num(Snapshot,TEXT("start"));
   S47J::Set(Snapshot,TEXT("cameraWorldS"),Elapsed);S47J::Set(Snapshot,TEXT("liveAtLens"),Live);
   S47J::Set(Snapshot,TEXT("clear"),Clear);S47J::Set(Snapshot,TEXT("lens"),Lens.ToString());
   UE_LOG(LogTemp,Display,TEXT("S47 drive camera from %s to %s elapsed_clock=%.3f live=%d clear=%d %s %s %.2fm"),
    *Lens.ToString(),*Target.ToString(),Elapsed,int32(Live),int32(Clear),*Block.Pass,*Block.What,Block.FromEyeM);
   if(!Check(Stage==87&&M->FieldCamera->bRaised&&M->Night->Album->Left()>0&&FVector::Dist(Eye,Lens)<100.
     &&FVector::DotProduct(View.Vector(),(Target-Lens).GetSafeNormal())>.996
     &&S47PhotoGaze::InFrame(Lens,View,M->FieldCamera->LensFov(),double(US47FieldCamera::PHOTO_W)/US47FieldCamera::PHOTO_H,Target)
     &&Clear&&S47Gaze::ClearTo(M->Web.Get(),Eye,Target,{},1.),TEXT("camera ready with clear sight to barn_yard coordinates")))return;
   if(DrivePhoto)
   {
    if(!Check(!Run.bEnded&&Live&&S47J::Bool(Snapshot,TEXT("liveAtStop"))&&S47J::Bool(Snapshot,TEXT("liveAtLens"))
        &&!FScreenshotRequest::IsScreenshotRequested()&&S47PhotoGaze::On()&&S47Gaze::LogOn()&&S47PhotoLoop::Grade()
        &&M->Night->Album->Shots().Num()==CameraShots&&M->Night->Album->Left()==CameraFilm,
        TEXT("same live Carrier through stop and viewfinder, original loaded film untouched")))return;
    Shot(TEXT("carrier-viewfinder"));Go(88);return;
   }
   Finish(true,TEXT("PARTIAL: garage drive, clock and lens to target coordinates only. No live encounter or photo claim."));return;
  }
  if(CarrierTest)
  {
   constexpr int32 N=23;
   constexpr double Base=22.*86400.;
   const FString Claim=TEXT("lure_carrier_n23"),Key=TEXT("hook:")+Claim;
   const auto Hook=S47LoudSlots::ESys::Hook;
   const auto& Book=S47LoudSlots::Tonight();
   const auto* Mind=S47Hive::LiveMind();
   const auto Lures=S47Hive::TonightEmissions().FilterByPredicate([](const FS47HiveEmission& E){return E.bLure;});
   const double Hour=(F.Clock()-Base)/3600.;
   const auto LogCarrier=[&]()
   {
    UE_LOG(LogTemp,Display,TEXT("S47 carrier stage=%d seed=%d hour=%.6f plan=%d planned=%d quiet=%d count=%d face=%s shape=%s budget=%d spent=%d used=%d room=%d own=%d busy=%d one=%d week=%d cryptid=%d big=%d modal=%d active=%d"),
     Stage,F.Seed(),Hour,Mind?Mind->Plan.Night:-1,int32(Mind&&Mind->Plan.bLure),int32(F.QuietNight(N)),Lures.Num(),
     S47HiveLures::VariantName(S47HiveLures::Tonight(N)),S47NightShape::PhaseName(S47NightShape::Now()),Book.Budget,Book.Spent,Book.Used,
     int32(Book.May(Hook,Claim,23.05,false)),int32(Book.Had(Hook,Claim)),int32(S47NightTally::Busy()),int32(M->OneAtATime()),
     int32(FS47WeekCase::Holds(M)||FS47WeekCase::WeekCaseNightHolds(M)),int32(S47Cryptid::Quiet()),
     int32(F.Happenings&&(F.Happenings->BigOwns(N)||F.Happenings->BigLive())),int32(M->ModalOpen()),int32(Up));
    for(const auto& E:Lures)UE_LOG(LogTemp,Display,TEXT("S47 carrier night=%d slot=%d heard=%d start=%.6f end=%.6f"),
     E.Night,E.Slot,int32(E.Heard),(E.StartClock-Base)/3600.,(E.EndClock-Base)/3600.);
   };
   if(Stage==80&&Age-At<.4)return;
   if(Stage==80||Up||Age-At>5.)LogCarrier();
   if(!Mind||Mind->Seed!=PointSeed||Mind->Plan.Night!=N||!Mind->Plan.bLure||F.QuietNight(N)
      ||Lures.Num()!=1||Lures[0].Night!=N||Lures[0].Slot!=S47HiveCore::MaxPlan||Lures[0].Heard!=ES47HiveHeard::None
      ||S47HiveLures::Tonight(N)!=S47HiveLures::EVariant::Carrier||Book.Night!=N||!Book.bPoints
      ||M->World->Area!=TEXT("saro")||M->Web->Area()!=TEXT("saro")||F.Held()||Lead||!F.RulesLive())
   {Finish(false,TEXT("missing original night 23 carrier or conflicting act"));return;}
   if(Stage==80)
   {
    const double Target=Base+23.05*3600.;
    if(!Check(!Up&&!S47NightTally::Busy()&&!Book.Had(Hook,Claim)&&Book.May(Hook,Claim,23.05,false)
       &&Lures[0].StartClock>F.Clock()&&Lures[0].StartClock<Target&&Lures[0].EndClock>Target+180.
       &&FS47FieldTicker::PreRollAllows(M,F,N,Hour)&&!FS47HiveFieldManifest::ShouldPrioritizeSaro(N)
       &&F.TestAdvance(Target-F.Clock()),TEXT("untouched transmission and free Hook budget before Peak")))return;
    Go(81);return;
   }
   if(!Up&&Age-At<=5.)return;
   const auto HookRows=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E)
    {return E.Night==N&&E.Sys==Hook&&E.What==Claim;});
   const int32 CostIndex=Book.SpentKeys.IndexOfByKey(Key);
   if(!Check(Stage==81&&Up&&Lures[0].StartClock<=F.Clock()&&F.Clock()<Lures[0].EndClock
      &&S47NightShape::Now()==S47NightShape::EPhase::Peak&&S47NightShape::Live().bPeakSpent
      &&S47NightTally::Owns(Hook,Claim)&&HookRows.Num()==1&&HookRows[0].End<0&&HookRows[0].GazeId==TEXT("lure:barn_yard")&&Book.Had(Hook,Claim)
      &&Book.SpentPts.IsValidIndex(CostIndex)&&Book.SpentPts[CostIndex]==3&&!Book.PendingSight.Contains(Key)
      &&FS47HiveFieldManifest::ActiveSourceId()==TEXT("lure:barn_yard")&&FS47HiveFieldManifest::ActiveAnchorId()==TEXT("barn_yard"),
      TEXT("native Carrier Step claimed one three-point Hook while slot six was on air")))return;
   TInlineComponentArray<UStaticMeshComponent*> Components(M->Web.Get());
   int32 Count=0;
   for(auto* C:Components)if(IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetStaticMesh()
      &&C->GetStaticMesh()->GetPathName()==TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer"))
   {
    const FVector P=C->GetComponentLocation();
    if(FVector::Dist2D(P,FVector(10400.,46000.,0.))>.1||FMath::Abs(P.Z-709.7603)>32.2)
    {Finish(false,TEXT("unexpected physical Carrier placement"));return;}
    ++Count;
   }
   if(!Check(Count==1&&!M->Web->IsHidden(),TEXT("one physical saucer over the projected barn yard")))return;
   Go(82);
   if(BlockTest)
   {
    if(!Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("clear evidence channel for the unblocked viewfinder")))return;
    // Reuse the positive control's start. At the farm another event can own this slot first.
    // Only the obstruction probe places the observer after the live Carrier is confirmed.
    M->Player->Place(71.74,495.06,0.);
    const FVector Aim=S47Three::ToThree(FVector(10400.,46000.,710.)-FVector(7174.,49506.,106.7));
    M->Player->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);M->Player->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
    if(!M->PhotoLab){Finish(false,TEXT("missing photo lab"));return;}
    M->PhotoLab->Toggle();
    if(!Check(M->FieldCamera->bRaised&&M->Night->Album->Shots().IsEmpty()&&S47Gaze::LogOn()&&S47PhotoGaze::On()
      &&S47PhotoLoop::Grade()&&!M->World->bDriving,TEXT("fresh camera raised on foot after Carrier activation")))return;
    CameraFilm=M->Night->Album->Left();
    return;
   }
   if(DriveProbe)
   {
    Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("start"),F.Clock());
    if(DrivePhoto)
    {
     if(!Check(M->Night&&M->Night->Album&&M->FieldCamera&&M->FieldCamera->bHave
        &&M->Night->Album->Left()>0&&M->Night->Album->Shots().IsEmpty()
        &&!F.HasFinding(TEXT("field_manifest_d23_barn_yard"))&&!S47Gaze::PhotoSeenDuring(TEXT("lure:barn_yard"),23,0.,1e300),
        TEXT("no previous exposure or barn yard finding at Carrier start")))return;
     CameraFilm=M->Night->Album->Left();CameraShots=M->Night->Album->Shots().Num();
     S47J::Set(Snapshot,TEXT("hookStart"),HookRows[0].Start);
     S47J::Set(Snapshot,TEXT("filmBefore"),CameraFilm);
    }
    return;
   }
   Finish(true,TEXT("PARTIAL: genuine night 23 Carrier and Hook, no arrival or resolution"));return;
  }
  const auto Events=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E)
   {return E.Night==1&&E.Sys==Sys&&E.What==Id;});
  const bool Tracked=Own&&S47NightTally::Busy()&&Events.Num()==1&&Events[0].End<0&&S47LoudSlots::Tonight().Had(Sys,Id);
  auto CheckPeak=[&](bool PresentedNow)
  {
   S47LoudSlots::FNight Reopened;
   Reopened.Load(S47LoudSlots::Tonight().Save());
   const auto& Shape=S47NightShape::Live();
   return Check(Shape.Night==1&&Shape.bPeakSpent==PresentedNow&&(Shape.LastLoud>=0.)==PresentedNow
      &&Reopened.Night==1&&Reopened.Had(Sys,Id)==PresentedNow,
      PresentedNow?TEXT("presented saucer committed the Peak and its saved slot"):TEXT("no Peak or saved slot for an unpresented warning"));
  };
  auto ProbeSkip=[&](bool Manifest)
  {
   const bool Next=SkipCase.EndsWith(TEXT("Next"));
   const double Before=F.Clock();
   if(!Check(!F.Held()&&Tracked&&Events[0].Start>=0.&&FS47HiveFieldManifest::Consequences().IsEmpty(),
      TEXT("skip starts unpaused with one open row and no history")))return;
   // Longer than the complete 4.5 s warning. A pause is not a clock skip.
   M->bPausedByMenu=true;
   const bool Held=F.Held();
   for(int32 I=0;I<60;++I)
   {
    FS47FieldTicker::Step(M,F,.1);
    FS47HiveFieldManifest::Step(M,F,.1);
   }
   M->bPausedByMenu=false;
   if(!Check(Held&&!F.Held()&&!F.WaitUntil(Before)&&F.Clock()==Before&&S47NightTally::Owns(Sys,Id)
      &&FS47FieldTicker::Busy()!=Manifest&&FS47HiveFieldManifest::Active()==Manifest
      &&FS47HiveFieldManifest::Consequences().IsEmpty(),TEXT("held and refused wait retain the same phase and tally")))return;
   // Night one's spine may forbid sleeping past its first turn. Never bypass that refusal.
   const double Delta=Next?86400.:240.;
   const bool Advanced=Next?F.TestAdvance(Delta):F.WaitUntil(Before+Delta);
   if(!Check(Advanced&&F.Clock()==Before+Delta&&FS47FreeformSession::NightOf(F.Clock())==(Next?2:1),
      TEXT("accepted skip reached the exact same-night or next-night target")))return;
   if(!Check(!FS47FieldTicker::Busy()&&!FS47HiveFieldManifest::Active()&&!S47NightTally::Owns(Sys,Id),
      TEXT("skip itself closed the act before another Step or cleanup")))return;
   FS47FieldTicker::CancelForTest();
   FS47HiveFieldManifest::CancelForTest();
   const auto Rows=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E)
    {return E.Night==1&&E.Sys==Sys&&E.What==Id;});
   const auto& Log=FS47HiveFieldManifest::Consequences();
   if(!Check(!FS47FieldTicker::Busy()&&!FS47HiveFieldManifest::Active()&&!S47NightTally::Owns(Sys,Id)
      &&Rows.Num()==1&&Rows[0].Start==Events[0].Start&&Rows[0].End>=Rows[0].Start&&Rows[0].End<=Before
      &&Rows[0].Why==(Manifest?TEXT("manifest timeout"):TEXT("cancelled"))
      &&S47LoudSlots::Had(Sys,1,Id)==Manifest&&Log.Num()==int32(Manifest)
      &&(!Manifest||(Log[0].Night==1&&!Log[0].bFollowed&&Log[0].SourceId==Source))
      &&FS47HiveFieldManifest::ShouldPrioritizeSaro(2)==Manifest&&FS47HiveFieldManifest::FollowedCount()==0
      &&FS47HiveFieldManifest::IgnoredCount()==int32(Manifest),
      TEXT("one sealed original row, lead refunded or manifest ignored once on its own night")))return;
   if(!Next&&!CheckPeak(Manifest))return;
   Finish(true,TEXT("PARTIAL: held, refused and accepted field skip ")+SkipCase);
  };
  if(Stage==3)
  {
   if(!Check(Lead&&!Up&&Tracked,TEXT("production Step began the expected lead with one active tally and slot")))return;
   if(!CheckPeak(false))return;
   if(SkipCase.StartsWith(TEXT("Lead"))){ProbeSkip(false);return;}
   S47J::Set(Snapshot,TEXT("lastLeadClock"),F.Clock());Go(4);return;
  }
  if(Stage==4&&Lead)
  {
   if(Up||!Tracked){Finish(false,TEXT("lead lost ownership or overlapped a manifestation"));return;}
   S47J::Set(Snapshot,TEXT("lastLeadClock"),F.Clock());
   return;
  }
  if(ActivePhoto&&Stage>=40&&Stage<=44)
  {
   if(!M->Night||!M->Night->Album||!M->FieldCamera||!M->PhotoLab||!M->FieldCamera->bHave)
   {Finish(false,TEXT("photo equipment or album lost"));return;}
   auto& Album=*M->Night->Album;
   const FString Subject=TEXT("field-manifest:")+Source;
   const auto HasSubject=[&](const FS47AlbumShot& Exposure)
   {
    int32 Matches=0;
    for(const auto& Pair:Exposure.Targets)if(Pair.Key==Subject)++Matches;
    return Matches==1;
   };
   const FString Finding=TEXT("field_manifest_d1_east_ridge");
   const FVector Road(S47J::Num(Snapshot,TEXT("roadX")),S47J::Num(Snapshot,TEXT("roadY")),0.);
   TInlineComponentArray<UStaticMeshComponent*> Meshes(M->Web.Get());
   UStaticMeshComponent* Body=nullptr;
   for(auto* C:Meshes)if(IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetStaticMesh()
      &&C->GetStaticMesh()->GetPathName()==TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer"))
   {
    if(Body){Finish(false,TEXT("duplicate saucer in photo scene"));return;}
    Body=C;
   }
   if(Stage<=42)
   {
    if(!Up||Lead||!Tracked||Events[0].Start!=S47J::Num(Snapshot,TEXT("row"))||FS47HiveFieldManifest::ActiveSourceId()!=Source
       ||FS47HiveFieldManifest::ActiveAnchorId()!=TEXT("east_ridge")||!FS47HiveFieldManifest::Consequences().IsEmpty()
       ||F.HasFinding(Finding)||S47Gaze::PhotoSeenDuring(Source,1,0.,1e300))
    {Finish(false,TEXT("subject ended or was credited before exposure"));return;}
    if(Stage==40&&(M->World->Area!=TEXT("diner")||M->Web->Area()!=TEXT("diner")||Age-At<.6))
    {
     if(Age-At>3.)Finish(false,TEXT("walker did not hand off to the Caliche road scene"));
     return;
    }
    if(!Body||M->World->Area!=TEXT("diner")||M->Web->Area()!=TEXT("diner")||M->World->bDriving
       ||M->World->bBusy||F.Held()||M->ModalOpen()||M->Web->IsHidden()||FVector::Dist2D(Body->GetComponentLocation(),Road)>=1.)
    {Finish(false,TEXT("live saucer not presented on original road XY in an unpaused on-foot scene"));return;}
    const FVector Center=Body->GetComponentLocation(),Eye=M->Player->EyeUE();
    const FVector Aim=S47Three::ToThree(Center-Eye);
    const double Flat=FVector::Dist2D(Center,Eye);
    if(Flat<2600.||Flat>3000.){Finish(false,TEXT("walker not at the expected field viewpoint"));return;}
    if(Stage==40)
    {
     M->Player->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);
     M->Player->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
     M->PhotoLab->Toggle();
     if(!Check(M->FieldCamera->bRaised,TEXT("camera controller raised the collected camera after a real area handoff")))return;
     Go(41);return;
    }
    if(Age-At<.2)return;
    M->FieldCamera->Sync();
    const FVector Lens=M->FieldCamera->PhotoLoc;
    const FRotator Look=M->FieldCamera->PhotoRot;
    UPrimitiveComponent* Ignore[]={Body};
    if(!Check(M->FieldCamera->bRaised&&FVector::DotProduct(Look.Vector(),(Center-Lens).GetSafeNormal())>.996
       &&S47PhotoGaze::InFrame(Lens,Look,M->FieldCamera->LensFov(),double(US47FieldCamera::PHOTO_W)/US47FieldCamera::PHOTO_H,Center)
       &&S47Gaze::ClearTo(M->Web.Get(),Lens,Center,TArrayView<UPrimitiveComponent* const>(Ignore,1),90.),
       TEXT("actual lens sees the active saucer unobstructed near the frame centre")))return;
    if(Stage==41)
    {
     if(!Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("viewfinder evidence channel free")))return;
     Shot(TEXT("ticker-viewfinder"));Go(42);return;
    }
    if(!Check(IFileManager::Get().FileSize(*(Root/TEXT("ticker-viewfinder.png")))>0
       &&Album.Shots().Num()==CameraShots&&Album.Left()==CameraFilm,TEXT("viewfinder captured without consuming a film frame")))return;
    S47J::Set(Snapshot,TEXT("shutter"),F.Clock());
    M->PhotoLab->Shutter();
    if(!Check(Album.Shots().Num()==CameraShots+1&&Album.Left()==CameraFilm-1,TEXT("production shutter consumed exactly one frame")))return;
    const auto& Original=Album.Shots().Last();
    RetainedPhotoId=Original.Id;RetainedPhotoUrl=Original.Url;
    TArray<uint8> Bytes;int32 Comma=INDEX_NONE;
    TArray<FColor> Pixels;int32 Width=0,Height=0;
    auto Report=S47J::New();
    S47J::Set(Report,TEXT("tickerPhoto"),Original.Id);S47J::Set(Report,TEXT("gaze"),Original.GazeSeen);
    S47J::Set(Report,TEXT("matchedSubject"),HasSubject(Original));
    S47J::Set(Report,TEXT("grade"),Original.Grade);S47J::Set(Report,TEXT("source"),Source);
    S47J::Set(Report,TEXT("body"),Center.ToString());S47J::Set(Report,TEXT("eye"),Eye.ToString());
    S47J::Set(Report,TEXT("filmLeft"),Album.Left());S47J::Set(Report,TEXT("targets"),Original.Targets.Num());
    Evidence.Add(MakeShared<FJsonValueObject>(Report));
    if(!Check(!Original.bUnavailable&&!Original.IsDeveloped()&&!Original.Id.IsEmpty()
       &&Original.Url.FindChar(TCHAR(','),Comma)&&FBase64::Decode(Original.Url.Mid(Comma+1),Bytes)
       &&Bytes.Num()>2&&Bytes[0]==0xff&&Bytes[1]==0xd8&&FFileHelper::SaveArrayToFile(Bytes,*(Root/TEXT("ticker-original.jpg")))
       &&S47Image::DecodePixels(Original.Url,Pixels,Width,Height)&&((Width==640&&Height==400)||(Width==320&&Height==200))
       &&Pixels.Num()==Width*Height&&Original.Pose.IsSet()&&Original.Pose->Valid()&&Original.Pose->Scene==TEXT("diner")
       &&Original.Pose->Eye.Equals(S47Three::ToThree(Lens),.02)
       &&FVector::DotProduct(Original.Pose->Forward,(S47Three::ToThree(Center)-Original.Pose->Eye).GetSafeNormal())>.996,
       TEXT("actual rendered album JPEG and exposure pose retained for review")))return;
    if(!Check(HasSubject(Original)&&Original.Grade>=S47PhotoLoop::GradeFaint&&Original.GazeSeen==Source
       &&S47Gaze::PhotoSeenDuring(Source,1,0.,1e300),TEXT("the native album graded the field subject and recorded this gaze proof")))return;
    M->PhotoLab->Toggle();
    Go(43);return;
   }
   if(Stage==43&&Up&&Age-At<.5)return;
   if(Stage==44&&Age-At<.5)return;
   const auto& Log=FS47HiveFieldManifest::Consequences();
   if(!Check(!Up&&!Lead&&!Own&&!Body&&F.HasFinding(Finding)&&Log.Num()==1&&Log[0].Night==1&&Log[0].SourceId==Source
      &&Log[0].Area==TEXT("land")&&Log[0].AnchorId==TEXT("east_ridge")&&Log[0].bFollowed&&!Log[0].bNextNightAtSaro
      &&FS47HiveFieldManifest::FollowedCount()==1&&FS47HiveFieldManifest::IgnoredCount()==0
      &&!FS47HiveFieldManifest::ShouldPrioritizeSaro(2),TEXT("one followed ridge incident and one field finding, no ignored-night priority")))return;
   if(Stage==43)
   {
    const auto Watches=S47Gaze::Records().FilterByPredicate([&](const S47Gaze::FRecord& R){return R.Id==Source&&R.Night==1;});
    if(!Check(!S47NightTally::Busy()&&Events.Num()==1&&Events[0].Start==S47J::Num(Snapshot,TEXT("row"))
       &&Events[0].End>Events[0].Start&&Events[0].End>=S47J::Num(Snapshot,TEXT("shutter"))
       &&Events[0].End<S47J::Num(Snapshot,TEXT("deadline"))&&Events[0].Why==TEXT("photographed")
       &&Watches.Num()==1&&Watches[0].Verdict==S47Gaze::EVerdict::Seen&&Watches[0].Secs<S47Gaze::SeenSecs
       &&JoinedFieldRow(Id,Source,Sys,1,true),
       TEXT("F10 closed the same row as photographed before an unaided Seen verdict or timeout")))return;
    if(!CheckPeak(true))return;
    auto Row=S47J::New();S47J::Set(Row,TEXT("f10Reason"),Events[0].Why);S47J::Set(Row,TEXT("end"),Events[0].End);
    S47J::Set(Row,TEXT("start"),Events[0].Start);S47J::Set(Row,TEXT("sightSeconds"),Watches[0].Secs);
    Evidence.Add(MakeShared<FJsonValueObject>(Row));
    if(!Restore(TEXT("ticker-photo")))return;
    Go(44);return;
   }
   if(!Check(Restores==2&&Album.Shots().Num()==CameraShots+1&&Album.Left()==CameraFilm-1
      &&Album.Shots().Last().Id==RetainedPhotoId&&Album.Shots().Last().Url==RetainedPhotoUrl
      &&HasSubject(Album.Shots().Last())&&Album.Shots().Last().GazeSeen==Source&&Album.Shots().Last().Grade>=S47PhotoLoop::GradeFaint,
      TEXT("disk Continue preserved the exact graded exposure, gaze ID and film count")))return;
   Finish(true,TEXT("PARTIAL: ActivePhoto on one live horizon light, physical shutter and disk Continue"));return;
  }
  if(Stage==4||Stage==5)
  {
   if(!Check(M->World->Area==TEXT("saro")&&M->Web->Area()==TEXT("saro"),TEXT("manifest observed at SARO")))return;
   const FVector Target(S47J::Num(Snapshot,TEXT("x")),S47J::Num(Snapshot,TEXT("y")),0.);
   TInlineComponentArray<UStaticMeshComponent*> Meshes(M->Web.Get());
   int32 Bodies=0,AtPoint=0;
   for(auto* C:Meshes)if(IsValid(C)&&C->IsRegistered()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetStaticMesh()
     &&C->GetStaticMesh()->GetPathName()==TEXT("/Game/Licensed/TripoFleet/ufo_saucer/SM_TripoFleet_Saucer.SM_TripoFleet_Saucer"))
   {
    ++Bodies;
    if(FVector::Dist2D(C->GetComponentLocation(),Target)<1.)++AtPoint;
   }
   if(Up)
   {
    if(Lead||!Tracked||Bodies!=1||AtPoint!=1||FS47HiveFieldManifest::ActiveSourceId()!=Source
       ||FS47HiveFieldManifest::ActiveAnchorId()!=TEXT("east_ridge"))
    {Finish(false,TEXT("missing, duplicate or unexpected saucer, source, anchor or tally"));return;}
    if(Stage==4)
    {
     // Both production Steps see the previous clock. Freeform advances it before this observer.
     const double StartClock=S47J::Num(Snapshot,TEXT("lastLeadClock"),-1.);
     const auto* Def=FS47FieldTicker::FindDef(FName(*Id));
     if(!Check(Age-At>=4.&&Def&&Def->HoldS==150.&&StartClock>0.&&S47NightTally::Now()==StartClock
        &&F.Clock()>=StartClock&&F.Clock()<=FS47FreeformSession::AdvanceClock(StartClock,.1)+1.e-6,
        TEXT("lead handed off to one saucer on the exact live stage at the pre-step clock")))return;
     if(!CheckPeak(true))return;
     if(ActivePhoto)
     {
      S47J::Set(Snapshot,TEXT("row"),Events[0].Start);S47J::Set(Snapshot,TEXT("deadline"),StartClock+Def->HoldS);
      // Use the projected location in the current SARO scene. WalkOver resolves the road scene.
      M->Player->Place(Target.X*.01,Target.Y*.01+28.,UE_DOUBLE_PI);
      Go(40);return;
     }
     if(SkipCase.StartsWith(TEXT("Active"))){ProbeSkip(true);return;}
     S47J::Set(Snapshot,TEXT("deadline"),StartClock+Def->HoldS);Go(5);
    }
    return;
   }
   const double Deadline=S47J::Num(Snapshot,TEXT("deadline"),-1.);
   if(!Check(Stage==5&&!Lead&&!Own&&!S47NightTally::Busy()&&!Bodies&&Events.Num()==1
      &&Events[0].End>Events[0].Start&&Events[0].Why==TEXT("manifest timeout")
      &&Deadline>0.&&Events[0].End>=Deadline&&Events[0].End<=FS47FreeformSession::AdvanceClock(Deadline,.1)+1.e-6,
      TEXT("unobserved saucer timed out after its hold, removed its body and ended the same F10 row")))return;
   if(!Restore(TEXT("ticker-ignored")))return;
   Go(6);return;
  }
  const auto& History=FS47HiveFieldManifest::Consequences();
  if(Stage==6)
  {
   if(Age-At<.5)return;
   F.TestLiveRules();
   if(!Check(Restores==2&&!Lead&&!Up&&!Own&&History.Num()==1&&History[0].Night==1&&!History[0].bFollowed
      &&History[0].SourceId==Source&&History[0].Area==TEXT("land")&&History[0].AnchorId==TEXT("east_ridge")
      &&History[0].bNextNightAtSaro&&FS47HiveFieldManifest::IgnoredCount()==1&&FS47HiveFieldManifest::FollowedCount()==0,
      TEXT("unmodified Continue retained exactly one ignored incident")))return;
   if(!Check(F.TestAdvance(86400.+19.35*3600.-F.Clock()),TEXT("advance the actual session to the second dusk")))return;
   Go(7);return;
  }
  if(FollowTest&&Stage>=8)
  {
   const FString Rule=TEXT("ft_farm_df_hum"),Subject=TEXT("ufo:")+Rule;
   const FString Claim=TEXT("light:")+Rule;
   const auto& Budget=S47LoudSlots::Tonight();
   const auto Rows=S47NightTally::Events().FilterByPredicate([&](const S47NightTally::FEvent& E)
    {return E.Night==2&&E.Sys==Sys&&E.What==Rule;});
   const bool Open=Rows.Num()==1&&Rows[0].End<0&&S47NightTally::Owns(Sys,Rule)&&S47NightTally::Busy();
   const FVector West(-900.,-1750.,-62.),Pivot=West+FVector(0.,0.,750.);
   if(F.Seed()!=1||FS47FreeformSession::NightOf(F.Clock())!=2||Restores!=2||M->World->bDriving||F.Held()
      ||S47FieldFrame::ActiveLeg(M)!=TEXT("saro")||!M->Omen||History.IsEmpty()||History[0].Night!=1
      ||History[0].SourceId!=Source||History[0].bFollowed||!History[0].bNextNightAtSaro||History[0].AnchorId!=TEXT("east_ridge")
      ||Budget.Night!=2||Budget.Used!=1||Budget.Spent!=1||!Budget.Had(Sys,Rule)||!Budget.SpentKeys.Contains(Claim))
   {Finish(false,TEXT("lost prior consequence or wrong night two owner"));return;}
   if(Stage==8)
   {
    const auto Saved=FS47FieldTicker::Save();
    if(!Check(Open&&Lead&&!Up&&History.Num()==1&&!S47NightShape::Live().bPeakSpent&&Budget.PendingSight.Contains(Claim)
       &&S47J::Int(Saved,TEXT("rollNight"))==2&&S47J::Int(Saved,TEXT("rollBucket"))==44,
       TEXT("ordinary second-night Step reserved the farm light in bucket 44")))return;
    Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("secondStart"),Rows[0].Start);
    M->Player->Place(-4.,-15.5,0.);
    Go(9);return;
   }
   if(Rows.Num()!=1||Rows[0].Start!=S47J::Num(Snapshot,TEXT("secondStart")))
   {Finish(false,TEXT("wrong second-night row identity"));return;}
   if(Stage==9&&Lead)
   {
    if(!Open||Up||History.Num()!=1){Finish(false,TEXT("interrupted second lead"));return;}
    if(Age-At>.35)
    {
     const auto Signals=M->Omen->Sources().FilterByPredicate([&](const FS47OmenSource& O){return O.Id==TEXT("ticker:")+Rule;});
     if(Signals.Num()!=1||!Signals[0].bComing||Signals[0].bResidual||Signals[0].Reach!=180.
        ||!S47Three::ToUE(Signals[0].At).Equals(West,.1))
     {Finish(false,TEXT("farm warning did not move to west gate"));return;}
     S47J::Set(Snapshot,TEXT("westLead"),1.);
    }
    return;
   }
   bool IsOrb=false;
   const auto* Fx=Cast<UNiagaraComponent>(FS47HiveFieldManifest::PhotoBody(M,IsOrb));
   if(Stage==9||Stage==10)
   {
    if(!Open||Lead||!Up||History.Num()!=1||Budget.PendingSight.Contains(Claim)||!S47NightShape::Live().bPeakSpent
       ||FS47HiveFieldManifest::ActiveAnchorId()!=TEXT("gate_west")||FS47HiveFieldManifest::ActiveSourceId()!=Subject
       ||!IsOrb||!IsValid(Fx)||!Fx->GetAsset()||!Fx->IsActive()||Fx->IsComplete()||!Fx->IsRegistered()
       ||Fx->GetOwner()!=M->Web.Get()||!Fx->IsVisible()||Fx->bHiddenInGame||M->Web->IsHidden()
       ||!Fx->GetComponentLocation().Equals(Pivot,5.))
    {Finish(false,TEXT("west gate lacks the live redirected Niagara orb"));return;}
    const FVector Eye=M->Player->EyeUE(),Aim=S47Three::ToThree(Pivot-Eye);
    if(Stage==9)
    {
     if(!Check(Age-At>=4.6&&S47J::Num(Snapshot,TEXT("westLead"))==1.,
        TEXT("warning and orb redirected to SARO gate_west: ")+Fx->GetComponentLocation().ToString()))return;
     M->Player->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);
     M->Player->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
     Go(10);return;
    }
    if(Age-At<.45)return;
    if(!Check(FVector::Dist2D(Eye,West)<600.&&FVector::DotProduct(M->Player->ForwardUE(),(Pivot-Eye).GetSafeNormal())>.99
       &&S47Gaze::ClearTo(M->Web.Get(),Eye,Pivot,TArrayView<UPrimitiveComponent* const>(),5.)
       &&!FScreenshotRequest::IsScreenshotRequested(),TEXT("clear second-night sightline from the west gate approach")))return;
    Shot(TEXT("follow-west"));Go(11);return;
   }
   if(Stage==11&&Up&&Age-At<6.)return;
   if(!Check(Stage==11&&!Up&&!Lead&&!S47NightTally::Owns(Sys,Rule)&&!Fx&&Rows[0].Why==TEXT("seen")
      &&Rows[0].End>Rows[0].Start&&JoinedFieldRow(Rule,Subject,Sys,2,false)
      &&History.Num()==2&&History[1].Night==2&&History[1].Area==TEXT("saro")&&History[1].AnchorId==TEXT("gate_west")
      &&History[1].SourceId==Subject&&History[1].bFollowed&&!History[1].bNextNightAtSaro
      &&FS47HiveFieldManifest::IgnoredCount()==1&&FS47HiveFieldManifest::FollowedCount()==1
      &&F.HasFinding(TEXT("field_manifest_d2_gate_west"))&&!F.HasFinding(TEXT("field_manifest_d2_windmill_pad"))
      &&IFileManager::Get().FileSize(*(Root/TEXT("follow-west.png")))>0,
      TEXT("one seen F10 row and west gate finding after one ignored ridge")))return;
   Finish(true,TEXT("PARTIAL: ignored ridge, Continue, redirected second-night farm light seen at west gate"));return;
  }
  if(Stage!=7){Finish(false,TEXT("unexpected ticker test stage"));return;}
  if(Age-At<.35)return;
  const int32 Night=FS47FreeformSession::NightOf(F.Clock());
  const bool Prefer=FS47HiveFieldManifest::ShouldPrioritizeSaro(Night);
  const auto Next=FS47HiveFieldManifest::ResolveAnchorFor(M,TEXT("land"),TEXT("stage"),TEXT("east_ridge"),Prefer);
  if(!Check(Night==2&&History.Num()==1&&Prefer&&!FS47HiveFieldManifest::ShouldPrioritizeSaro(1)
     &&FS47HiveFieldManifest::ShouldPrioritizeSaro(3)&&!FS47HiveFieldManifest::ShouldPrioritizeSaro(4)
     &&Next.Area==TEXT("saro")&&Next.Source==S47AnchorRegistry::ESource::LiveActor&&Next.Actor.IsValid(),
     TEXT("night two selects a live SARO point and the priority window ends after night three")))return;
  if(FollowTest)
  {
   // Probe the original seed at a selected half-hour. Earlier buckets, including a possible
   // false alarm, do not run during TestAdvance. Only production Step may start this act.
   constexpr double Hour=22.1;
   const auto* Def=FS47FieldTicker::FindDef(TEXT("ft_farm_df_hum"));
   const auto* Roll=FS47FieldTicker::PickForRoll(F.Seed(),2,Hour,TSet<FName>(),false);
   const auto Normal=FS47HiveFieldManifest::ResolveAnchorFor(M,TEXT("farm"),TEXT("lure"),TEXT("windmill_pad"),false);
   const auto Shift=FS47HiveFieldManifest::ResolveAnchorFor(M,TEXT("farm"),TEXT("lure"),TEXT("windmill_pad"),Prefer);
   const FVector West(-900.,-1750.,-62.);
   UE_LOG(LogTemp,Display,TEXT("S47 follow night=%d seed=%d pick=%s normal=%s shifted=%s"),Night,F.Seed(),
    Roll?*Roll->Id.ToString():TEXT("none"),*Normal.Id.ToString(),*Shift.Id.ToString());
   if(!Check(F.Seed()==1&&S47NightTally::Seed(0)==1&&Def&&Roll==Def&&!Def->bFalseAlarm&&!Def->bOnce
      &&Def->Sys==Sys&&Def->Area==TEXT("farm")&&Def->Kind==TEXT("lure")&&Def->AnchorId==TEXT("windmill_pad")
      &&Def->AudioLeadS==5.&&FS47FieldTicker::PreRollAllows(M,F,2,Hour)
      &&Normal.Actor.IsValid()&&Normal.Source==S47AnchorRegistry::ESource::LiveActor&&Normal.Actor!=Shift.Actor
      &&Normal.Area==TEXT("farm")&&Normal.Id==Def->AnchorId&&Shift.Area==TEXT("saro")&&Shift.Kind==TEXT("lure")
      &&Shift.Id==TEXT("gate_west")&&Shift.Actor==Next.Actor&&Shift.Actor.IsValid()&&Shift.Actor->IsA<ATargetPoint>()
      &&Shift.Actor->ActorHasTag(FName(TEXT("S47Anchor.saro.lure.gate_west")))&&Shift.Actor->GetLevel()->bIsVisible
      &&(S47CountyMap::IsCountyE(Shift.Actor->GetWorld())?Shift.Actor->GetLevel()==S47CountyMap::FindLayer(Shift.Actor->GetWorld(),S47CountyMap::Saro):UWorld::RemovePIEPrefix(Shift.Actor->GetOutermost()->GetName())==TEXT("/Game/Signal47/Maps/SARO_Observatory"))
      &&Shift.Actor->GetActorLocation().Equals(West,.1)&&S47Three::ToUE(S47FieldFrame::Scene(Shift,TEXT("saro"))).Equals(West,.1)
      &&M->Audio&&M->Omen&&!F.HasFinding(TEXT("field_manifest_d2_gate_west"))&&!F.HasFinding(TEXT("field_manifest_d2_windmill_pad"))
      &&S47LoudSlots::Tonight().Night==2&&S47LoudSlots::Tonight().Used==0&&S47LoudSlots::Tonight().Spent==0,
      TEXT("live second-night forecast changes the farm lure to the original SARO gate actor")))return;
   if(!Check(F.TestAdvance(86400.+Hour*3600.-F.Clock()),TEXT("advance to the selected second-night bucket")))return;
   Go(8);return;
  }
  Finish(true,TEXT("PARTIAL: seeded lead, saucer, timeout, tally end, Continue and next-night anchor priority"));return;
 }
#endif
 if(!bInit)
 {
  FString TuneShotsArg; // TUNE-SHOTS-20261203 (-S47TuneShots=<dir>)
  FString MarkWorldArg; // MARK-WORLD-SHOTS-20261203 (-S47MarkWorldShots=<dir>)
  FString ShadeShotsArg; // SHADE-SHOTS-20261203 (-S47ShadeShots=<dir>)
  FString AnchorShotsArg; // ANCHOR-SHOTS-20261203 (-S47AnchorShots=<dir>)
  FString FeltShotsArg; // FELT-SHOTS-20261204 (-S47FeltShots=<dir>)
  bInit=true;if(!FParse::Param(FCommandLine::Get(),TEXT("S47PlazaQuickTest"))&&!FParse::Param(FCommandLine::Get(),TEXT("S47FreeformTest"))&&!FParse::Param(FCommandLine::Get(),TEXT("S47ServiceArrayTest"))&&!FParse::Param(FCommandLine::Get(),TEXT("S47OpsRecordsTest"))&&!FParse::Param(FCommandLine::Get(),TEXT("S47TerminalShots"))&&!FParse::Param(FCommandLine::Get(),TEXT("S47AlarmLampShots"))&&!FParse::Param(FCommandLine::Get(),TEXT("S47TelexShots"))&&!FParse::Param(FCommandLine::Get(),TEXT("S47PropFixShots"))&&!FParse::Param(FCommandLine::Get(),TEXT("S47PoleShots"))&&!FParse::Param(FCommandLine::Get(),TEXT("S47FeederShots"))&&!FParse::Param(FCommandLine::Get(),TEXT("S47RainShots"))&&!FParse::Param(FCommandLine::Get(),TEXT("S47CattleRigShots"))&&!FParse::Value(FCommandLine::Get(),TEXT("S47TuneShots="),TuneShotsArg)&&!FParse::Value(FCommandLine::Get(),TEXT("S47ShadeShots="),ShadeShotsArg)&&!FParse::Value(FCommandLine::Get(),TEXT("S47MarkWorldShots="),MarkWorldArg)&&!FParse::Value(FCommandLine::Get(),TEXT("S47AnchorShots="),AnchorShotsArg)&&!FParse::Value(FCommandLine::Get(),TEXT("S47FeltShots="),FeltShotsArg)){bDone=true;return;} // -S47Freeform -S47OpsRecordsTest (flettegatens ekstraprøve) kjører uten -S47FreeformTest
  FString User;FParse::Value(FCommandLine::Get(),TEXT("UserDir="),User);
  // Refuse an unsafe fixture before MakeDirectory, Check or Finish can write a result.
  if(FParse::Param(FCommandLine::Get(),TEXT("S47TownMidnightProbe"))||FCString::Stristr(FCommandLine::Get(),TEXT("-S47TownBudget"))||FCString::Stristr(FCommandLine::Get(),TEXT("-S47TownSeed"))||FParse::Value(FCommandLine::Get(),TEXT("S47TownBudget="),AnchorShotsArg))
  {
   TArray<FString> Tokens,Switches;FCommandLine::Parse(FCommandLine::Get(),Tokens,Switches);
   FString TownArg,SeedText,Shots;
   FParse::Value(FCommandLine::Get(),TEXT("S47TownBudget="),TownArg);
   FParse::Value(FCommandLine::Get(),TEXT("S47TownSeed="),SeedText);
   FParse::Value(FCommandLine::Get(),TEXT("S47AnchorShots="),Shots);
   const FString Base=FPaths::GetPath(User);
   int32 Modes=0,Dirs=0,Cases=0,Seeds=0,Users=0;
   int32 Probes=0;
   bool Clean=Switches.Contains(TEXT("S47Freeform"))&&(TownArg==TEXT("T1")||TownArg==TEXT("T2")||TownArg==TEXT("T5")
#if WITH_EDITOR
    ||(TownArg==TEXT("T4")&&SeedText==TEXT("470047")&&Switches.Contains(TEXT("unattended"))&&!FParse::Param(FCommandLine::Get(),TEXT("S47TownMidnightProbe")))
#endif
   )
    &&SeedText.Len()<=9&&FCString::Atoi(*SeedText)>0&&SeedText==FString::FromInt(FCString::Atoi(*SeedText));
   for(const FString& Arg:Switches)
   {
#if WITH_EDITOR
    if(Arg.Equals(TEXT("S47TownMidnightProbe"),ESearchCase::CaseSensitive)){++Probes;continue;}
#endif
    if(Arg==TEXT("S47AnchorShotsT=only"))++Modes;
    else if(Arg==TEXT("S47TownBudget=")+TownArg)++Cases;
    else if(Arg==TEXT("S47TownSeed=")+SeedText)++Seeds;
    else if(Arg==TEXT("S47AnchorShots=")+Shots)++Dirs;
    else if(Arg==TEXT("UserDir=")+User)++Users;
    else if((Arg.StartsWith(TEXT("S47"))&&Arg!=TEXT("S47Freeform")&&Arg!=TEXT("S47NoStartup")&&Arg!=TEXT("S47Relaunched"))
         ||Arg.StartsWith(TEXT("UserDir"))||Arg.StartsWith(TEXT("ExecCmds"))||Arg.StartsWith(TEXT("ini:")))Clean=false;
   }
   Clean&=(Probes==0&&!FParse::Param(FCommandLine::Get(),TEXT("S47TownMidnightProbe")))||(Probes==1&&SeedText==TEXT("485430")&&Switches.Contains(TEXT("unattended")));
   Clean&=Modes==1&&Dirs==1&&Cases==1&&Seeds==1&&Users==1&&FPaths::GetPath(Base)==TEXT("/tmp")
    &&Base.StartsWith(TEXT("/tmp/s47-budget-"),ESearchCase::CaseSensitive)&&Base.Len()>16&&!Base.Contains(TEXT(".."))
    &&User.Equals(Base/TEXT("run"),ESearchCase::CaseSensitive)&&Shots.Equals(Base/TEXT("shots"),ESearchCase::CaseSensitive);
#if PLATFORM_LINUX
   const FString Saved=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir());
   FString DirPath=FPaths::GetPath(Saved/TEXT("FreeformTest"));
   Clean&=DirPath.StartsWith(User+TEXT("/"),ESearchCase::CaseSensitive)&&!DirPath.Contains(TEXT(".."));
   const auto OwnedDir=[](const FString& Path,bool Private)
   {
    struct stat St{};
    return ::lstat(TCHAR_TO_UTF8(*Path),&St)==0&&S_ISDIR(St.st_mode)&&St.st_uid==::geteuid()&&(!Private||!(St.st_mode&0077));
   };
   const auto Absent=[](const FString& Path)
   {
    struct stat St{};
    const int Code=::lstat(TCHAR_TO_UTF8(*Path),&St);
    return Code<0&&errno==ENOENT;
   };
   while(Clean&&!DirPath.Equals(User,ESearchCase::CaseSensitive))
   {
    Clean=DirPath.Len()>User.Len()&&OwnedDir(DirPath,false);DirPath=FPaths::GetPath(DirPath);
   }
   const FString Saves=Saved/TEXT("SaveGames");
   Clean=Clean&&OwnedDir(Base,true)&&OwnedDir(User,false)&&Absent(Shots)&&Absent(Saved/TEXT("FreeformTest"));
   if(Clean&&!Absent(Saves))
   {
    TArray<FString> Existing;
    Clean=OwnedDir(Saves,false);
    if(Clean)IFileManager::Get().FindFiles(Existing,*(Saves/TEXT("save-*.json")),true,false);
    Clean&=Existing.IsEmpty();
   }
   Clean=Clean
    &&::mkdir(TCHAR_TO_UTF8(*(Saved/TEXT("FreeformTest"))),0700)==0;
#else
   Clean=false;
#endif
   if(!Clean)
   {
    bDone=true;UE_LOG(LogTemp,Display,TEXT("S47 Freeform result FAIL: invalid or reused live town profile"));
    FPlatformMisc::RequestExitWithStatus(false,1);return;
   }
  }
  Root=FPaths::ProjectSavedDir()/TEXT("FreeformTest");IFileManager::Get().MakeDirectory(*Root,true);
  if(!Check(User.StartsWith(TEXT("/tmp/")),TEXT("explicit isolated temporary profile required")))return;
  if(FParse::Param(FCommandLine::Get(),TEXT("S47PlazaQuickTest")))
  {
   TArray<FString> Tokens,Switches;
   FCommandLine::Parse(FCommandLine::Get(),Tokens,Switches);
   int32 Modes=0,Dirs=0;
   bool Clean=true;
   for(const FString& Arg:Switches)
   {
    if(Arg==TEXT("S47AnchorShotsT=only"))++Modes;
    else if(Arg.StartsWith(TEXT("S47AnchorShots="))&&Arg.Len()>FCString::Strlen(TEXT("S47AnchorShots=")))++Dirs;
    else if(Arg.StartsWith(TEXT("S47"))&&Arg!=TEXT("S47PlazaQuickTest")&&Arg!=TEXT("S47Freeform")
         &&Arg!=TEXT("S47NoStartup")&&Arg!=TEXT("S47Relaunched"))Clean=false;
   }
   if(!Clean||Modes!=1||Dirs!=1){Finish(false,TEXT("Plaza only: exclusive -S47AnchorShots=<dir> -S47AnchorShotsT=only required"));return;}
  }
  const bool TubeProbe=FParse::Param(FCommandLine::Get(),TEXT("S47TubeSwitchTest"));
  if(TubeProbe||FParse::Param(FCommandLine::Get(),TEXT("S47BenchFeederTest")))
  {
   TArray<FString> Tokens,Switches;
   FCommandLine::Parse(FCommandLine::Get(),Tokens,Switches);
   FString From;
   bool Isolated=FParse::Value(FCommandLine::Get(),TEXT("S47FreeformTestFrom="),From)
    &&From.StartsWith(TEXT("/tmp/S47-freeform-"))&&From.EndsWith(TEXT("/third-day.json"))&&!From.Contains(TEXT(".."))
    &&!User.Contains(TEXT(".."))&&User.Len()>5&&!FPaths::FileExists(Root/TEXT("result.json"))
    &&Switches.Contains(TEXT("S47Freeform"))&&Switches.Contains(TEXT("S47FreeformTest"));
   int32 Sources=0;
   for(const FString& Arg:Switches)
   {
    if(Arg==TEXT("S47FreeformTestFrom=")+From){++Sources;continue;}
    if(Arg.StartsWith(TEXT("S47"))&&Arg!=TEXT("S47Freeform")&&Arg!=TEXT("S47FreeformTest")
     &&Arg!=(TubeProbe?TEXT("S47TubeSwitchTest"):TEXT("S47BenchFeederTest"))&&Arg!=TEXT("S47Relaunched"))Isolated=false;
   }
   if(!Check(Isolated&&Sources==1,TEXT("PARTIAL bench and feeder requires isolated field resume")))return;
  }
  if(FParse::Param(FCommandLine::Get(),TEXT("S47ConventWalkTest")))
  {
   TArray<FString> Tokens,Switches;
   FCommandLine::Parse(FCommandLine::Get(),Tokens,Switches);
   bool OnlyWalk=FParse::Param(FCommandLine::Get(),TEXT("S47FreeformTest"));
   for(const FString& Arg:Tokens)
    if(Arg.StartsWith(TEXT("S47"))&&Arg!=TEXT("S47Freeform")&&Arg!=TEXT("S47Relaunched")&&Arg!=TEXT("S47OwnerAudit")
     &&Arg!=TEXT("S47FreeformTest")&&Arg!=TEXT("S47ConventWalkTest"))OnlyWalk=false;
   if(!Check(OnlyWalk,TEXT("standalone convent walk flags")))return;
  }
  FS47FreeformSession::JourneyLadder(); // LOOP-SIMPLE-20261124
  if(IConsoleVariable* Pa=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.PartsAtHand")))Pa->Set(0,ECVF_SetByCode); // PARTS-AT-HAND-20261124: the shop, service, mail, broke, rescue and array wear journeys walk the old supply steps (the parcel collected, carried, loaded, unpacked at GARAGE RECEIVING; parts from the pouch only); the new rule is in FS47FreeformWorld::PartsSelfTest
  if(IConsoleVariable* Sc=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.ui.ShopClear")))Sc->Set(0,ECVF_SetByCode); // SHOP-CLEAR-20261125: these journeys press the old counter's keys by their labels ("drive relay / $25"); the plain list is checked by S47ShopClear::SelfTest
 }
#if !UE_BUILD_SHIPPING
#if WITH_EDITOR && PLATFORM_LINUX
 if(Return811)
 {
  Age+=FMath::Min(Dt,.2);
  if(Age>60){Finish(false,TEXT("desk return timeout"));return;}
  if(Hold>0){Hold-=Dt;return;}
  if(!M||!M->Flow||M->Flow->bStarting||M->Flow->bRestoringNow||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()
    ||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->World||!M->Office||!M->Office->Ready())return;
  if(Stage==0)
  {
   if(Age<3)return;
   const FString File811=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("dale-edge.json"));
   struct stat St811{};
   struct statvfs Mount811{};
   FString Text811;
   if(!Check(M->Flow->bDevRun&&!M->Office->HasKey()&&!M->Office->HasFieldSheet()
    &&::lstat(TCHAR_TO_UTF8(*File811),&St811)==0&&S_ISREG(St811.st_mode)&&St811.st_size>0&&St811.st_size<16777216
    &&::statvfs(TCHAR_TO_UTF8(*File811),&Mount811)==0&&(Mount811.f_flag&ST_RDONLY)
    &&FFileHelper::LoadFileToString(Text811,*File811),TEXT("read-only 631 field sheet save")))return;
   const auto Save811=S47J::Read(Text811);
   if(!Check(Save811&&S47J::Str(Save811,TEXT("sessionMode"))==TEXT("freeform")&&S47J::Str(Save811,TEXT("area"))==TEXT("saro"),
    TEXT("Freeform SARO save")))return;
   const auto Pose811=S47J::Obj(Save811,TEXT("pose")),Room811=S47J::Obj(Save811,TEXT("office"));
   if(!Check(Pose811&&Room811&&FMath::Abs(S47J::Num(Pose811,TEXT("x"),999.)-.05)<.00001
    &&FMath::Abs(S47J::Num(Pose811,TEXT("z"),999.)-9.05)<.00001&&FMath::Abs(S47J::Num(Pose811,TEXT("y"),999.))<.001
    &&S47J::Num(Room811,TEXT("interiorLayout"))==2&&S47J::Bool(Room811,TEXT("hasFieldSheet"))
    &&S47J::Bool(Room811,TEXT("entered"))&&S47J::Bool(Room811,TEXT("doorOpen")),TEXT("ED803 original edge, field sheet and door")))return;
   US47Flow::FStart Start811;Start811.bDev=true;Start811.State=Save811;M->Flow->StartGame(Start811);++Restores;
   Go(1,.65);return;
  }
  auto& A811=*M->Player;
  const auto At811=[&](double X,double Z)
  {
   return FMath::Abs(A811.Pos.X-X)<1.e-5&&FMath::Abs(A811.Pos.Z-Z)<1.e-5&&FMath::Abs(A811.FloorY)<.001
    &&A811.Walkable(X,Z)&&M->Office->Contains(A811.Pos);
  };
  if(!Check(Stage==1&&Restores==1&&M->Freeform->Director&&M->IsFreeform()&&M->World->Area==TEXT("saro")&&M->Web->Area()==TEXT("saro")
    &&M->Office->HasFieldSheet()&&M->Office->DoorOpen()&&FMath::Abs(A811.Radius-.27)<1.e-6,TEXT("office restored with field sheet")))return;
  const double Delta811=Moved811?.02:0.;
  int32 Desks811=0,Chairs811=0;
  double Near811=-1.;
  for(const auto& Box811:M->Web->Colliders())
  {
   if(!Box811.bEnabled)continue;
   if(Box811.Id==TEXT("office:deskFoot"))
   {
    ++Desks811;
    if(!Check(FMath::Abs(Box811.MinZ-9.31-Delta811)<1.e-6&&FMath::Abs(Box811.MaxZ-10.16-Delta811)<1.e-6
      &&FMath::Abs(Box811.MinX+.47)<1.e-6&&FMath::Abs(Box811.MaxX-1.21)<1.e-6
      &&Box811.MinY<=0&&Box811.MaxY>=0,TEXT("actual target desk footprint")))return;
   }
   if(Box811.Id==TEXT("office:chairFoot"))
   {
    ++Chairs811;
    Near811=FVector2D(.05-FMath::Clamp(.05,Box811.MinX,Box811.MaxX),9.05-FMath::Clamp(9.05,Box811.MinZ,Box811.MaxZ)).Size();
   }
  }
  UE_LOG(LogTemp,Display,TEXT("S47 ED811 loaded dy=%.6f x=%.6f z=%.6f chair_distance=%.6f penetration=%.6f"),
   Delta811,A811.Pos.X,A811.Pos.Z,Near811,A811.Pos.Z+A811.Radius-9.31-Delta811);
  if(!Check(Desks811==1&&Chairs811==1&&Near811>=0.&&At811(.05,Moved811?9.05:9.038),TEXT("expected desk clearance before input")))return;
  // Force no displacement except production MoveBy. Keep contact at the front while sliding along the face.
  A811.MoveBy(0.,.08);
  if(!Check(At811(.05,9.04+Delta811),TEXT("target desk clips forward step")))return;
  A811.MoveBy(-.10,.04);
  if(!Check(At811(-.05,9.04+Delta811),TEXT("slide across desk front without entering")))return;
  A811.MoveBy(.10,-.20);
  if(!Check(At811(.05,8.84+Delta811),TEXT("reverse out of desk contact")))return;
  A811.MoveBy(0.,.25);
  if(!Check(At811(.05,9.04+Delta811),TEXT("return to target desk face")))return;
  Finish(true,TEXT("631 save and desk walk"));return;
 }
 if(Desk803)
 {
  Age+=FMath::Min(Dt,.2);
  if(Age>60){Finish(false,TEXT("desk timeout"));return;}
  if(Hold>0){Hold-=Dt;return;}
  if(!M||!M->Flow||M->Flow->bStarting||M->Flow->bRestoringNow||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()
    ||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->Inter||!M->UI||!M->World||!M->Office||!M->Office->Ready())return;
  auto& Office803=*M->Office;
  auto& Walker803=*M->Player;
  AS47Web* Web803=M->Web;
  if(Stage==0)
  {
   if(Age<4||!Office803.KeyPlacedOnDresser())return;
   if(!Check(M->Flow->bDevRun&&M->Freeform->Director&&M->World->Area==TEXT("saro")&&Web803->Area()==TEXT("saro")
     &&!Office803.HasKey()&&!Office803.HasFieldSheet(),TEXT("fresh Operations trial with real dresser key")))return;
   M->UI->Close(true);M->Freeform->Director->Stop();
   Walker803.Place(-3.8,5.96,0);Go(1,.4);return;
  }
  if(Stage==1)
  {
   if(!Check(Office803.Use(TEXT("office:key"))&&Office803.HasKey(),TEXT("take Operations spare in reach")))return;
   Walker803.Place(.47,6.28,UE_DOUBLE_PI);Go(2,.3);return;
  }
  if(Stage==2)
  {
   if(!Check(Office803.Use(TEXT("office:door"))&&Office803.WasUnlocked(),TEXT("unlock Operations door")))return;
   Go(3,.8);return;
  }
  // Original front 9.31 minus capsule radius. Use a point just inside the *new* clearance.
  if(Stage==3)
  {
   if(!Office803.DoorOpen())return;
   Walker803.Place(.05,9.05,UE_DOUBLE_PI);
   const FVector Aim803=FVector(.05,.8055,9.53)-FVector(.05,Walker803.FloorY+Walker803.Eye,9.05);
   Walker803.Pitch=FMath::Atan2(Aim803.Y,.48);
   Go(4,.6);return;
  }
  if(!Check((Stage==4||Stage==5)&&Restores==Stage-4&&Office803.DoorOpen()&&Office803.WasUnlocked()
    &&M->World->Area==TEXT("saro")&&Web803->Area()==TEXT("saro")&&Office803.Contains(Walker803.Pos)
    &&Walker803.Walkable(.05,9.05)&&FMath::Abs(Walker803.Radius-.27)<1.e-6
    &&FMath::Abs(Walker803.Pos.X-.05)<.00001&&FMath::Abs(Walker803.Pos.Z-9.05)<.00001
    &&FMath::Abs(Walker803.FloorY)<.001,TEXT("new one-centimetre desk clearance retained")))return;
  TArray<FString> Details803;
  bool Good803=Office803.AuditDocumentArt(Details803);
  Good803&=S47OfficeOwned::Audit(Web803,Details803);
  for(const FString& Detail803:Details803)UE_LOG(LogTemp,Display,TEXT("S47 ED803 %s"),*Detail803);
  if(!Check(Good803,TEXT("original document and owned-prop audits")))return;
  const auto Mesh803=[&](const TCHAR* Name803,const FVector& At803)->UStaticMeshComponent*
  {
   UStaticMeshComponent* Found803=nullptr;
   for(int32 Index803=0;Index803<Web803->PartCount();++Index803)
   {
    const auto* Node803=Web803->Node(Index803);
    if(!Node803||Node803->Name!=Name803)continue;
    auto* Part803=Cast<UStaticMeshComponent>(Node803->Comp.Get());
    if(Found803||!IsValid(Part803)||!Part803->IsRegistered()||!Part803->IsVisible()||Part803->bHiddenInGame
       ||!IsValid(Part803->GetOwner())||Part803->GetOwner()->IsHidden()||!Part803->GetComponentLocation().Equals(At803,.001)
       ||!S47Three::ToUE(Web803->NodeWorldThree(Index803).GetLocation()).Equals(At803,.001))return nullptr;
    Found803=Part803;
   }
   return Found803;
  };
  const auto* Table803=Mesh803(TEXT("office:desk"),{37,975,1});
  if(!Check(Table803&&Table803->GetOwner()->ActorHasTag(TEXT("S47SaroPart.dale.dale-worktable"))
    &&Table803->GetOwner()->GetActorGuid().ToString()==TEXT("01A273306EF378D881CF3D25156774DD")
    &&Web803->NodeWorldThree(Web803->NodeOf(Table803)).GetRotation().Equals(S47Three::Euler(0,UE_DOUBLE_PI,0),.00001)
    &&GetPathNameSafe(Table803->GetMaterial(0))==TEXT("/Game/Free/Office/retro_office_props/Materials/17_-_Default.17_-_Default")
    &&Mesh803(TEXT("officeOwned:deskArchiveBox"),{37,985,.8})&&Mesh803(TEXT("office:deskLamp"),{-24,972,79}),
    TEXT("ED800 desk GUID material node yaw and lamp and archive box")))return;
  struct FPaper803 {const TCHAR* Name;const TCHAR* Use;FVector At;};
  const FPaper803 Sheets803[]={
   {TEXT("office:deskForms"),TEXT("office:desk"),{39,952,80.44}},
   {TEXT("office:fieldFolder"),TEXT("office:folder"),{5,953,80.55}},
   {TEXT("office:workingIndex"),TEXT("office:index"),{-28,954,80.44}},
   {TEXT("office:clippings"),TEXT("office:clippings"),{79,975,80.46}},
   {TEXT("office:foldedNote"),TEXT("office:note"),{102,949,80.43}},
   {TEXT("office:contactCard"),TEXT("office:contact"),{76,944,80.42}}};
  for(const auto& Sheet803:Sheets803)
  {
   const auto* Paper803=Mesh803(Sheet803.Name,Sheet803.At);
   if(!Check(Paper803&&Office803.Object(Sheet803.Use).I==Web803->NodeOf(Paper803)
      &&Paper803->GetCollisionResponseToChannel(ECC_GameTraceChannel1)==ECR_Block,
      FString(TEXT("real desk paper and use: "))+Sheet803.Name))return;
  }
  int32 Feet803=0,Task803=0,Bounce803=0;
  for(const auto& Foot803:Web803->Colliders())if(Foot803.Id==TEXT("office:deskFoot"))
  {
   ++Feet803;
   Good803&=Foot803.bEnabled&&FMath::Abs(Foot803.MinX+.47)<.00001&&FMath::Abs(Foot803.MaxX-1.21)<.00001
    &&FMath::Abs(Foot803.MinZ-9.33)<.00001&&FMath::Abs(Foot803.MaxZ-10.18)<.00001;
  }
  for(auto* Light803:TInlineComponentArray<URectLightComponent*>(Web803))
  {
   const bool IsTask803=Light803->GetName()==TEXT("OperationsDeskLight");
   if(!IsTask803&&Light803->GetName()!=TEXT("OperationsDesktopBounce"))continue;
   if(IsTask803)++Task803;else ++Bounce803;
   Good803&=Light803->IsRegistered()&&Light803->GetComponentLocation().Equals(IsTask803?FVector(-24,961,103):FVector(37,975,84),.001)
    &&(!IsTask803||(Light803->IsVisible()&&FMath::Abs(Light803->Intensity-2.4f)<.001f));
  }
  if(!Check(Good803&&Feet803==1&&Task803==1&&Bounce803==1,TEXT("unique moved desk collider and lights")))return;
  const FString Hit803=M->Inter->Pick(Walker803.EyeUE(),Walker803.ForwardUE());
  if(!Check(Hit803==TEXT("office:folder")&&Walker803.OnUse&&!M->Inter->LabelOf(Hit803).IsEmpty(),TEXT("live desk folder ray")))return;
  if(Stage==4)
  {
   Walker803.OnUse(Hit803);
   if(!Check(Office803.HasFieldSheet(),TEXT("real field sheet acquired")))return;
   M->UI->Close(true);
   if(!Restore(TEXT("dale-edge")))return;
   Go(5,.8);return;
  }
  if(!Check(Office803.HasFieldSheet(),TEXT("field sheet retained after disk Continue")))return;
  Finish(true,TEXT("Dale desk edge and disk Continue"));return;
 }
 if(LampProbe)
 {
  Age+=FMath::Min(Dt,.2);
  if(Age>60){Finish(false,TEXT("safelight route timeout"));return;}
  if(Hold>0){Hold-=Dt;return;}
  if(!M||!M->Flow||M->Flow->bStarting||M->Flow->bRestoringNow||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()
   ||!M->Web||!M->Web->IsLoaded()||!M->Player||!M->Inter||!M->UI||!M->World)return;
  auto& Session=*M->Freeform;
  if(!Session.Darkroom||!Session.Director)return;
  auto& Lab=*Session.Darkroom;
  auto& Walker=*M->Player;
  const FVector Target(12.828,1.35,LampEdit?-2.15:-2.05);
  const auto Lamps=[&](bool Red)
  {
   const FS47Light White=M->Web->Light(TEXT("lab.normal")),Safe=M->Web->Light(TEXT("lab.safelight"));
   return White&&Safe&&FMath::IsNearlyEqual(White.Intensity(),Red?0.f:1.f)&&FMath::IsNearlyEqual(Safe.Intensity(),Red?1.f:0.f);
  };
  if(Stage==0)
  {
   if(Age<3)return;
   M->UI->Close(true);Session.Director->Stop();
   if(!Check(M->Flow->bDevRun&&M->World->Area==TEXT("saro")&&Session.HasPowerForReactiveLight()&&!Lab.SafelightOn()&&Lamps(false),
      TEXT("fresh powered lab starts under white light")))return;
   Walker.Place(Target.X+.9,Target.Z,UE_DOUBLE_PI/2);
   const FVector Aim=Target-FVector(Walker.Pos.X,Walker.FloorY+Walker.Eye,Walker.Pos.Z);
   Walker.Yaw=FMath::Atan2(-Aim.X,-Aim.Z);
   Walker.Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
   Go(1,.45);return;
  }
  if(!Check(FMath::Abs(Walker.Pos.X-(Target.X+.9))<.01&&FMath::Abs(Walker.Pos.Z-Target.Z)<.01,
     TEXT("lab position retained without relocation")))return;
  if(!Check(Lab.InteractionPoint().Equals(Target,.00001),TEXT("safelight position follows the level")))return;
  if(Stage==1||Stage==2||Stage==5)
  {
   const FVector Eye=Walker.EyeUE();
   const FString Id=M->Inter->Pick(Eye,Walker.ForwardUE());
   if(!Check(Id==FS47Darkroom::SwitchId&&Walker.OnUse&&!M->Inter->LabelOf(Id).IsEmpty(),TEXT("native forward ray sees the usable switch")))return;
   const FVector Other(12.828,1.35,LampEdit?-2.05:-2.15);
   if(!Check(M->Inter->Pick(Eye,S47Three::ToUE(Other)-Eye)!=Id,TEXT("no switch hit at the other wall position")))return;
   if(Stage==1)
   {
    Walker.OnUse(Id);
    if(!Check(Lab.SafelightOn()&&Lamps(true),TEXT("physical input selected red")))return;
    if(!Restore(TEXT("safelight-red")))return;
    Go(2,.55);return;
   }
   if(Stage==2)
   {
    if(!Check(Restores==1&&Session.HasPowerForReactiveLight()&&Lab.SafelightOn()&&Lamps(true),TEXT("Continue restored the powered red circuit")))return;
    Session.SetPowerFault(true);Go(3,1.2);return;
   }
   Walker.OnUse(Id);
   if(!Check(!Lab.SafelightOn()&&Lamps(false),TEXT("physical input returned to white")))return;
   Finish(true,TEXT("isolated safelight and disk Continue"));return;
  }
  if(Stage==3)
  {
   if(!Check(!Session.HasPowerForReactiveLight()&&Lab.SafelightOn(),TEXT("power fault retains the switch setting")))return;
   Session.SetPowerFault(false);Go(4,1.2);return;
  }
  if(Stage==4)
  {
   if(!Check(Session.HasPowerForReactiveLight()&&Lab.SafelightOn()&&Lamps(true),TEXT("power restored with the switch still red")))return;
   Go(5,.2);return;
  }
  Finish(false,TEXT("invalid safelight stage"));return;
 }
#endif
 if(ShopProbe)
 {
  Age+=FMath::Min(Dt,.2);
  if(Age>90){if(M&&M->Player)M->Player->TestMove.Reset();Finish(false,TEXT("souvenir route timeout"));return;}
  if(Hold>0){Hold-=Dt;return;}
  if(!M||!M->Flow||M->Flow->bStarting||S47Startup::Blocking()||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->World||!M->Player||!M->UI)return;
  auto& A=*M->Player;
  const FString DoorId=TEXT("souvenirDoor");
  const double DZ=ShopEdit?.1:0., Z=2066.8+DZ;
  if(Stage==1||Stage==6)
  {
   // Independent readback of the seven caliche_street.json offsets. The original
   // -90 degree yaw maps a local (X,Y,Z) to (-Z,Y,X) in Three metres.
   const FVector ShopPivot(8025.,4.952807474136353,2064.+DZ);
   const FVector LocalAt[]={{-1.7,2.485,4.88},{2.8,2.485,4.88},{-3.7,4.1,5.05},{0.,4.1,5.05},{3.7,4.1,5.05},
                            {-1.7,3.22,1.7},{2.,3.22,1.7}};
   const float Nominal[]={40.f,35.f,35.f,35.f,35.f,160.f,110.f};
   const int32 ShopCircuit=M->Web->FloodSet(TEXT("town"));
   const double ShopHour=M->Freeform->Clock()/3600.;
   const double ShopSky=M->Life&&M->Life->Sky?M->Life->Sky->Daylight():-1.;
   // Endpoints of ExteriorDaylightMask(town,1), independently from LitLevel.
   const bool ShopDark=Stage==6;
   if(!FMath::IsFinite(ShopSky)||!FMath::IsFinite(ShopHour)||ShopCircuit<0
      ||(ShopDark?(ShopHour<21.||ShopHour>=22.||ShopSky!=0.||!(M->Web->FloodPool(ShopCircuit,1).A>.001f))
                  :(ShopHour<8.||ShopHour>=9.||ShopSky<.35))
      ||M->Web->ExteriorDaylightMask(ShopCircuit,1)!=(ShopDark?1.f:0.f))
   {Finish(false,TEXT("souvenir actual daylight, night or town supply"));return;}
   int32 Matched=0;
   for(const TCHAR* FixtureId:{TEXT("souvenirShell"),TEXT("souvenirInterior")})
   {
    const bool Inside=FCString::Strcmp(FixtureId,TEXT("souvenirInterior"))==0;
    const auto* Fixture=AS47Props::PlacedMesh(FixtureId);
    const bool ExpectOn=Inside||ShopDark;
    const float LevelK=AS47Props::LitLevel(FixtureId);
    if(!IsValid(Fixture)||!Fixture->IsRegistered()||Fixture->GetOwner()!=M->Web.Get()||!Fixture->bHiddenInGame
       ||!Fixture->GetComponentLocation().Equals(S47Three::ToUE(ShopPivot),.01)
       ||!FMath::IsFinite(LevelK)||LevelK!=(ExpectOn?1.f:0.f))
    {Finish(false,TEXT("souvenir practical owner or circuit"));return;}
    for(USceneComponent* Child:Fixture->GetAttachChildren())
    {
     const auto* Light=Cast<URectLightComponent>(Child);
     if(!Light)continue;
     int32 Slot=INDEX_NONE;
     for(int32 J=Inside?5:0;J<(Inside?7:5);++J)
      if(Light->GetRelativeLocation().Equals(S47Three::ToUE(LocalAt[J]),.01)){Slot=J;break;}
     if(Slot<0||(Matched&(1<<Slot))||Light->GetOuter()!=Fixture||Light->GetOwner()!=M->Web.Get()
        ||!Light->IsRegistered()||Light->GetAttachParent()!=Fixture||Light->bHiddenInGame
        ||Light->IsVisible()!=ExpectOn||!FMath::IsFinite(Light->Intensity)||Light->IntensityUnits!=ELightUnits::Lumens
        ||Light->Intensity!=(ExpectOn?Nominal[Slot]:0.f))
     {Finish(false,TEXT("souvenir practical duplicate, visibility or power"));return;}
     const FVector P0=LocalAt[Slot], Actual=Light->GetComponentLocation();
     if(!Actual.Equals(S47Three::ToUE(ShopPivot+FVector(-P0.Z,P0.Y,P0.X)),.01))
     {Finish(false,TEXT("souvenir practical world position"));return;}
     Matched|=1<<Slot;
     UE_LOG(LogTemp,Display,TEXT("S47 ShopLight stage=%d slot=%d id=%s xyz=%.4f,%.4f,%.4f visible=%d intensity=%.4f hour=%.6f daylight=%.6f"),
       Stage,Slot,FixtureId,Actual.X,Actual.Y,Actual.Z,int32(Light->IsVisible()),Light->Intensity,ShopHour,ShopSky);
    }
   }
   if(Matched!=127){Finish(false,TEXT("souvenir practical missing"));return;}
  }
  auto Ready=[&](bool Open)
  {
   auto* W=M->Web.Get();FVector Offset,Middle,Normal;
   int32 Leaves=0;
   for(const FS47Rect& R:W->Colliders())if(R.Id==TEXT("access:door:Souvenir"))
   {
    if(R.bEnabled==Open||FMath::Abs(R.MinX-8020.39)>.001||FMath::Abs(R.MaxX-8020.61)>.001||
       FMath::Abs(R.MinZ-(Z-.46))>.001||FMath::Abs(R.MaxZ-(Z+.46))>.001)return false;
    ++Leaves;
   }
   return Leaves==1&&!M->World->bDriving&&W->Area()==TEXT("diner")&&A.Radius==.27
     &&S47CalicheAccess::SouvenirOffset(W,Offset)&&Offset.Equals(FVector(0,0,DZ),.0001)
     &&S47CalicheAccess::DoorAt(TEXT("Souvenir"),Middle,Normal)&&Middle.Equals(FVector(8020.5,4.952807474,Z),.001)&&Normal.Equals(FVector(-1,0,0))
     &&S47CalicheAccess::SameDoor(TEXT("Souvenir"),DoorId)&&S47CalicheAccess::IsOpen(DoorId)==Open
     &&W->Obj(TEXT("world.town.proxies.souvenirDoor")).WorldPosition().Equals(FVector(8020.4,6.052807474,Z),.002)
     &&W->Obj(TEXT("world.town.proxies.souvenir")).WorldPosition().Equals(FVector(8020.4,6.402807474,2062.3+DZ),.002)
     &&W->Obj(TEXT("world.town.proxies.souvenirSign")).WorldPosition().Equals(FVector(8020.48,8.332807474,2064.+DZ),.002);
  };
  auto Resolved=[&]()
  {
   return Ready(true)&&FMath::Abs(A.Pos.X-8020.50)<.001&&FMath::Abs(A.Pos.Z-(ShopEdit?2066.672:2066.600))<.001
     &&A.Pos.Z-A.Radius>Z-.5&&A.Pos.Z+A.Radius<Z+.5&&A.Walkable(A.Pos.X,A.Pos.Z);
  };
  if(Stage==0)
  {
   if(Age<3)return;
   M->UI->Close(true);M->World->PlaceTruck(TEXT("diner"));M->World->Enter(TEXT("diner"));Go(1,1.);return;
  }
  if(Stage==1)
  {
   if(!Check(Ready(true),FString::Printf(TEXT("souvenir door, open leaf, window, door proxy and painted sign at delta %.3f"),DZ)))return;
   A.Place(8019.4,Z,-UE_DOUBLE_HALF_PI);Go(2,.5);return;
  }
  if(Stage==2)
  {
   if(!Check(Ready(true)&&FMath::Abs(A.Pos.X-8019.4)<.01&&FMath::Abs(A.Pos.Z-Z)<.01&&S47CalicheAccess::UseDoor(DoorId)&&Ready(false),TEXT("souvenir approach clear and door closed by ID")))return;
   A.TestMove=FVector2D(0,-1);Go(3,1.4);return;
  }
  if(Stage==3)
  {
   A.TestMove.Reset();
   if(!Check(Ready(false)&&FMath::Abs(A.Pos.X-8020.12)<.01&&FMath::Abs(A.Pos.Z-Z)<.01,
      FString::Printf(TEXT("souvenir stopped at closed leaf %.4f %.4f"),A.Pos.X,A.Pos.Z)))return;
   if(!Check(S47CalicheAccess::UseDoor(DoorId)&&Ready(true),TEXT("souvenir opens by live proxy ID")))return;
   A.TestMove=FVector2D(0,-1);Go(4);return;
  }
  if(Stage==4)
  {
   if(A.Pos.X<8021.5&&Age-At<4)return;
   A.TestMove.Reset();FString Room;
   if(!Check(Ready(true)&&A.Pos.X>=8021.5&&FMath::Abs(A.Pos.Z-Z)<.01&&S47CalicheAccess::RoomAt(A.Pos,Room)&&Room==TEXT("Souvenir"),
     FString::Printf(TEXT("souvenir walked inside %.4f %.4f"),A.Pos.X,A.Pos.Z)))return;
   A.TestMove=FVector2D(0,1);Go(5);return;
  }
  if(Stage==5)
  {
   if(A.Pos.X>8019.9&&Age-At<4)return;
   A.TestMove.Reset();
   if(!Check(Ready(true)&&A.Pos.X<=8019.9&&FMath::Abs(A.Pos.Z-Z)<.01,
     FString::Printf(TEXT("souvenir walked outside %.4f %.4f"),A.Pos.X,A.Pos.Z)))return;
   RestorePatch=[this,DoorId](const S47J::FObj& State)
   {
    const auto Pose=S47J::Obj(State,TEXT("pose"));
    if(!Check(Pose&&S47J::Obj(State,TEXT("truckPose"))&&S47J::Str(State,TEXT("area"))==TEXT("diner")
       &&S47J::Bool(S47J::Obj(State,TEXT("calicheAccessDoors")),TEXT("Souvenir"))
       &&S47CalicheAccess::UseDoor(DoorId)&&!S47CalicheAccess::IsOpen(DoorId),
       TEXT("souvenir saved open, live door closed before Continue")))return;
    S47J::Set(Pose,TEXT("x"),8020.50);S47J::Set(Pose,TEXT("z"),2066.60);
   };
   if(!Restore(TEXT("souvenir-legacy")))return;
   if(!Check(M->Player.Get()==&A&&Resolved(),FString::Printf(TEXT("souvenir immediate restore %.5f %.5f"),M->Player->Pos.X,M->Player->Pos.Z)))return;
   Go(7,1.);return;
  }
  if(Stage==7)
  {
   // Preserve the original one-second settled check before changing the clock.
   if(!Resolved()||!M->Freeform->TestAdvance(21.*3600.-M->Freeform->Clock()))
   {Finish(false,TEXT("souvenir unsettled before test dusk or clock advance failed"));return;}
   Go(6,2.);return;
  }
  if(Stage==6&&Check(Resolved(),FString::Printf(TEXT("souvenir settled restore %.5f %.5f"),A.Pos.X,A.Pos.Z)))
   Finish(true,TEXT("PARTIAL: souvenir proxies, closed stop, walking both ways and legacy-position disk Continue"));
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47StaffRoomFreeformTest"))){S47MidnightStaffRoom::FreeformRouteStep(M,Dt,[this](bool bGood,const FString& Why){Finish(bGood,Why);});return;} // STAFF ROOM (route staff-room-freeform)
#endif
 if(FParse::Param(FCommandLine::Get(),TEXT("S47LoggerJourneyTest"))){StepLoggerJourney(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47FreeLifeTest"))){StepFreeLife(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ReyesTest"))){StepReyes(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47MailTest"))){StepMail(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47WorkshopTest"))){StepWorkshopJourney(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ArrayWearTest"))){StepArrayWear(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ArrayMiniTest"))){StepArrayMini(Dt);return;} // ARRAY-MINI-20261120
 if(FParse::Param(FCommandLine::Get(),TEXT("S47RescueJourneyTest"))){StepRescueJourney(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47BrokeJourneyTest"))){StepBrokeJourney(Dt);return;} // GAMEPLAY-03 (S47BrokeJourneyTest.cpp)
 if(FParse::Param(FCommandLine::Get(),TEXT("S47GarageStartTest"))){StepGarageStart(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47FirstStartTest"))){StepFirstStart(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47SkyCutTest"))){StepSkyCut(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TvChannelTest"))){StepTvChannel(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47DevMenuTest"))){StepDevMenu(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47PauseFocusTest"))){StepPauseFocus(Dt);return;} // PT160: the pause menu's keys after the case menu
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TasksShotTest"))){StepTasksShots(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47RecordsShotTest"))){StepRecordsShots(Dt);return;}
 {FString LandPlace;if(FParse::Value(FCommandLine::Get(),TEXT("S47LandPlaceShotTest="),LandPlace)){StepLandPlaceShots(Dt);return;}}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47HighwayWallTest"))){StepHighwayWall(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47StationFilesTest"))){StepStationFiles(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TerminalShots"))){StepTerminalShots(Dt);return;}
 {FString TuneShotsDir;if(FParse::Value(FCommandLine::Get(),TEXT("S47TuneShots="),TuneShotsDir)){StepTuneShots(Dt);return;}} // TUNE-SHOTS-20261203 (S47TuneShotsTest.cpp)
 {FString ShadeShotsDir;if(FParse::Value(FCommandLine::Get(),TEXT("S47ShadeShots="),ShadeShotsDir)){StepShadeShots(Dt);return;}} // SHADE-SHOTS-20261203 (S47ShadeShotsTest.cpp)
 {FString MarkWorldDir;if(FParse::Value(FCommandLine::Get(),TEXT("S47MarkWorldShots="),MarkWorldDir)){StepMarkWorldShots(Dt);return;}} // MARK-WORLD-SHOTS-20261203 (S47MarkWorldShotsTest.cpp)
 {FString AnchorShotsDir;if(FParse::Value(FCommandLine::Get(),TEXT("S47AnchorShots="),AnchorShotsDir)){StepAnchorShots(Dt);return;}} // ANCHOR-SHOTS-20261203 (S47AnchorShotsTest.cpp)
 {FString FeltShotsDir;if(FParse::Value(FCommandLine::Get(),TEXT("S47FeltShots="),FeltShotsDir)){StepFeltShots(Dt);return;}} // FELT-SHOTS-20261204 (S47FeltShotsTest.cpp)
 if(FParse::Param(FCommandLine::Get(),TEXT("S47AlarmLampShots"))){StepAlarmLampShots(Dt);return;} // ALARM-LAMP-20261124
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TelexShots"))){StepTelexShots(Dt);return;} // TELEX-V2-20261124
 if(FParse::Param(FCommandLine::Get(),TEXT("S47PropFixShots"))){StepPropFixShots(Dt);return;} // PROP-FIX-20261124
 if(FParse::Param(FCommandLine::Get(),TEXT("S47PoleShots"))){StepPoleShots(Dt);return;} // POLE-FIX-20261124 (S47PoleShotsTest.cpp)
 if(FParse::Param(FCommandLine::Get(),TEXT("S47FeederShots"))){StepFeederShots(Dt);return;} // FEEDER-V2-20261124
 if(FParse::Param(FCommandLine::Get(),TEXT("S47CattleRigShots"))){StepCattleRigShots(Dt);return;} // PLAY-1126-08 (S47CattleRigShotsTest.cpp)
 if(FParse::Param(FCommandLine::Get(),TEXT("S47RainShots"))){StepRainShots(Dt);return;} // RAIN-INDOOR-20261124 (S47RainShotsTest.cpp)
 if(FParse::Param(FCommandLine::Get(),TEXT("S47OpsRecordsTest"))){StepOpsRecords(Dt);return;} // OPS-RECORDS-20261115
 if(FParse::Param(FCommandLine::Get(),TEXT("S47InternalControlTest"))){StepInternalControl(Dt);return;}
 if(!M||!M->Freeform||!M->Freeform->Active()||!M->Web||!M->Web->IsLoaded()||!M->Flow||M->Flow->bStarting||S47Startup::Blocking())return;
 Age+=FMath::Min(Dt,.2);if(Age>(FParse::Param(FCommandLine::Get(),TEXT("S47CaseFieldTest"))?1200:900)){Finish(false,TEXT("bounded integration timeout"));return;}if(Hold>0){Hold-=Dt;return;}
 auto& F=*M->Freeform;using J=FS47FreeformSession::EJobStage;
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ConventWalkTest")))
 {
  if((Stage==5||Stage==15||Stage==17)&&Age-At>18&&M->World&&M->Player&&M->Inter&&M->UI)
  {
   // Inspect only at an already failed deadline. Walkable may warm the open-land cache.
   const auto* Walker=M->Player.Get();
   const auto* Back=M->Inter->Get(TEXT("access:ChurchBack"));
   const auto* Part=Back?M->Web->Node(Back->Object.I):nullptr;
   const auto* Panel=Part?Part->Comp.Get():nullptr;
   const FVector2D Door=S47Convent::BackDoorRoad();
   const double Centre=8000.+Door.X-.3,Side=Walker->Pos.Z,R=Walker->Radius;
   UE_LOG(LogTemp,Display,TEXT("S47 church timeout stage=%d t=%.2f busy=%d faded=%d open=%d leafYaw=%.4f dx=%.6f z=%.6f y=%.4f r=%.5f"),
    Stage,Age-At,int32(M->World->bBusy),int32(M->UI->Faded()),int32(S47Convent::BackOpen()),Panel?Panel->GetComponentRotation().Yaw:999.,
    Walker->Pos.X-Centre,Side,Walker->FloorY,R);
   UE_LOG(LogTemp,Display,TEXT("S47 church input active=%d controller=%d held=%d hide=%d testY=%.1f yaw=%.5f speed=%.4f from=%.6f"),
    int32(Walker->IsActive()),int32(Walker->GetController()!=nullptr),int32(Walker->bCameraHeld),int32(Walker->bHideLock),
    Walker->TestMove?Walker->TestMove->Y:0.,Walker->Yaw,Walker->Speed*Walker->MoveScale*Walker->TiredWalk,Walker->MoveFrom.X-Centre);
   for(const TCHAR* A:{TEXT("road"),TEXT("diner")})if(M->Web->HasWalkArea(A))
    for(const FS47Rect& B:M->Web->CollidersMutable(A))
     if(B.Id==TEXT("convent:door:back")||(B.bEnabled&&Side>B.MinZ-R&&Side<B.MaxZ+R&&B.MaxX+R>Centre-1.1&&B.MinX-R<Centre+1.1))
      UE_LOG(LogTemp,Display,TEXT("S47 church blocker area=%s id=%s enabled=%d dx=[%.4f,%.4f] z=[%.4f,%.4f] heightMatch=%d"),
       A,*B.Id,int32(B.bEnabled),B.MinX-R-Centre,B.MaxX+R-Centre,B.MinZ-R,B.MaxZ+R,int32(Walker->FloorY>=B.MinY&&Walker->FloorY<=B.MaxY));
   for(const FS47Rect& B:M->Web->Zones())
    if(Side>=B.MinZ&&Side<=B.MaxZ&&B.MaxX>Centre-1.5&&B.MinX<Centre+1.5)
     UE_LOG(LogTemp,Display,TEXT("S47 church zone id=%s enabled=%d dx=[%.4f,%.4f] z=[%.4f,%.4f]"),
      *B.Id,int32(B.bEnabled),B.MinX+R-Centre,B.MaxX-R-Centre,B.MinZ+R,B.MaxZ-R);
   if(const auto* Drive=M->World->LegArea(TEXT("road")))
    for(const auto& Box:Drive->Obstacles)
     if(!Box.bCircle&&Side>Box.MinZ-R&&Side<Box.MaxZ+R&&Box.MaxX+R>Centre-1.1&&Box.MinX-R<Centre+1.1)
      UE_LOG(LogTemp,Display,TEXT("S47 church vehicle box dx=[%.5f,%.5f] z=[%.5f,%.5f]"),Box.MinX-Centre,Box.MaxX-Centre,Box.MinZ,Box.MaxZ);
   for(double Offset:{-.5,-.35,0.,.35,.5})
    UE_LOG(LogTemp,Display,TEXT("S47 church ground dx=%.2f walkable=%d reason=%s"),Offset,
     int32(Walker->Walkable(Centre+Offset,Side)),*M->World->WhyNotLand(Centre+Offset,Side));
   FString Line;
   for(int32 I=-20;I<=20;++I)Line+=Walker->Walkable(Centre+.05*I,Side)?TEXT("1"):TEXT("0");
   UE_LOG(LogTemp,Display,TEXT("S47 church walkable dx=-1..1 by .05 (zones/ground before blockers) %s"),*Line);
  }
  if(Age>90||Age-At>18){Finish(false,FString::Printf(TEXT("church back door timeout stage %d"),Stage));return;}
  if(!M->World||!M->Player||!M->Inter||!M->UI||M->World->bBusy||M->UI->Faded())return;
  AS47Walker* P=M->Player.Get();
  const FString Use=TEXT("access:ChurchBack");
  const FVector2D Road=S47Convent::BackDoorRoad();
  const double X=8000.+Road.X-.3,Z=Road.Y; // centre of wall, not the outer face
  if(Stage==0)
  {
   if(Age<3.)return;
   if(!Check(M->Flow->bDevRun&&M->Flow->CaseId==0&&F.Director&&S47Convent::Standing()&&!S47Convent::BackOpen()
    &&FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Root),TEXT("/tmp")),TEXT("isolated mission church, new game with temporary test profile and shut back door")))return;
   M->UI->Close(true);F.Director->Stop();
   M->World->PlaceTruck(TEXT("diner"));M->World->Enter(TEXT("diner"));Go(1,.6);return;
  }
  if(!M->Flow->bDevRun||M->Flow->CaseId!=0||M->World->Area!=TEXT("diner")||M->Web->Area()!=TEXT("diner")||M->World->bDriving||!S47Convent::Standing())
  {Finish(false,TEXT("mission church walk lost its isolated town frame"));return;}
  const auto* It=M->Inter->Get(Use);
  const auto* Node=It?M->Web->Node(It->Object.I):nullptr;
  auto* Leaf=Node?Cast<UStaticMeshComponent>(Node->Comp.Get()):nullptr;
  if(!IsValid(Leaf)||!Leaf->IsRegistered()||!Leaf->IsVisible()||Leaf->bHiddenInGame||M->Web->UsableAt(Leaf)!=Use)
  {Finish(false,TEXT("sacristy has no live use leaf"));return;}
  // Compare with the editor marker itself, independently of the runtime depth.
  // Keep the walk and the two Continue points measured from the original wall.
  double Plane=X;
  if(M->Web->TownLevel)
  {
   const auto* Arch=M->Web->TownLevel->PeekPart(TEXT("S47TownPart.convent.sacArch"));
   if(IsValid(Arch)&&IsValid(Arch->GetOwner()))
   {
    const auto Marks=Arch->GetOwner()->GetComponentsByTag(USceneComponent::StaticClass(),TEXT("S47Hinge.ChurchBack"));
    if(!Marks.IsEmpty())
    {
     const auto* Marker=Marks.Num()==1?Cast<USceneComponent>(Marks[0]):nullptr;
     if(!IsValid(Marker)||!Marker->IsRegistered()){Finish(false,TEXT("invalid sacristy marker"));return;}
     Plane=Marker->GetComponentLocation().X*.01;
    }
   }
  }
  const FVector Hinge=S47Three::ToThree(Leaf->GetComponentLocation());
  if(!FMath::IsFinite(Plane)||Plane<X-.00001||Plane>X+.05001||FMath::Abs(Hinge.X-Plane)>.00002||FMath::Abs(Hinge.Z-Z+.90)>.00002)
  {Finish(false,TEXT("church hinge does not match the arch"));return;}
  auto Posed=[this,Leaf,Plane](bool Open)
  {
   if(S47Convent::BackOpen()!=Open||!Leaf->GetComponentQuat().Equals(FRotator(0,Open?275.:180.,0).Quaternion(),.001))return false;
   for(const TCHAR* Area:{TEXT("road"),TEXT("diner")})
   {
    if(!M->Web->HasWalkArea(Area))return false;
    int32 Matches=0;
    for(const FS47Rect& Rect:M->Web->CollidersMutable(Area))
     if(Rect.Id==TEXT("convent:door:back"))
     {
      if(Rect.bEnabled==Open||FMath::Abs(Rect.MinX-Plane+.11)>.00002||FMath::Abs(Rect.MaxX-Plane-.11)>.00002)return false;
      ++Matches;
     }
    if(Matches!=1)return false;
   }
   return true;
  };
  auto Forward=[&](int32 Sign){P->Yaw=-Sign*UE_DOUBLE_HALF_PI;P->Pitch=-.08;P->TestMove=FVector2D(0,-1);};
  const double DX=P->Pos.X-X;
  if(Stage==1)
  {
   P->Place(X-.88,Z,0);
   if(!Check(Posed(false)&&FMath::Abs(P->Pos.X-X+.88)<.04&&FMath::Abs(P->Pos.Z-Z)<.04,TEXT("one placement inside sacristy")))return;
   Forward(1);Go(2);return;
  }
  if(FMath::Abs(P->Pos.Z-Z)>.10||FMath::Abs(P->FloorY-Leaf->GetComponentLocation().Z*.01)>.22)
  {Finish(false,TEXT("walker left church threshold or floor"));return;}
  if(Stage==17)
  {
   if(!Posed(false))return;
   if(!Check(DX>.3,TEXT("closed leaf and both colliders ready before outside walk")))return;
   Forward(-1);Go(10);return;
  }
  if(Stage==2||Stage==10)
  {
   if(!Posed(false)){Finish(false,TEXT("leaf or collider changed during blocked walk"));return;}
   const int32 Sign=Stage==2?1:-1;
   const double Gap=P->Pos.X-Plane;
   if(Sign*Gap>-.10){Finish(false,TEXT("closed back door let player through"));return;}
   if(Age-At<1.25){Forward(Sign);return;}
   P->TestMove.Reset();
   if(!Check(Posed(false)&&FMath::Abs(Sign*Gap+.11+P->Radius)<.025,
     FString::Printf(TEXT("shut leaf stops actual walker direction=%d dx=%.3f"),Sign,DX)))return;
   UE_LOG(LogTemp,Display,TEXT("S47 church latch direction=%d leaf_x=%.5f plane_x=%.5f gap=%.5f radius=%.5f"),Sign,Hinge.X,Plane,Gap,P->Radius);
   Go(Stage+1,.2);return;
  }
  if(Stage==3||Stage==8||Stage==13)
  {
   const FVector Aim=S47Three::ToThree(Leaf->Bounds.Origin-P->EyeUE());
   P->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);P->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
   Go(Stage+1,.35);return;
  }
  if(Stage==4||Stage==9||Stage==14)
  {
   const FString Hit=M->Inter->Pick(P->EyeUE(),P->ForwardUE());
   if(!Check(Posed(Stage==9)&&bool(P->OnUse)&&Hit==Use&&P->FocusedId()==Use,
    FString::Printf(TEXT("sacristy door targeted by actual walker camera: %s focus=%s"),*Hit,*P->FocusedId())))return;
   P->OnUse(Hit);
   if(!Check(S47Convent::BackOpen()==(Stage!=9),TEXT("ordinary walker use toggles the sacristy door")))return;
   if(Stage==9){Go(17);return;}
   Go(Stage+1,.9);return;
  }
  if(Stage==5||Stage==15)
  {
   if(!Posed(true))return;
   const int32 Sign=Stage==5?1:-1;
   if(Sign*DX<.76){Forward(Sign);return;}
   P->TestMove.Reset();
   if(!Check(Sign*DX<1.05,FString::Printf(TEXT("actual walker crossed the open doorway direction=%d dx=%.3f"),Sign,DX)))return;
   Shot(Stage==5?TEXT("church-out"):TEXT("church-in"));Go(Stage+1,.4);return;
  }
  if(Stage==6||Stage==11)
  {
   const bool Open=Stage==6;
   if(!Check(Posed(Open)&&DX>.3,TEXT("player is outside before disk Continue")))return;
   // Invalidate only live state AFTER GameState captured it. Never edit the save.
   RestorePatch=[this,Open,Posed](const S47J::FObj& State)
   {
    Snapshot=State;
    S47Convent::SetBackOpen(!Open,true);
    Check(Posed(!Open),FString::Printf(TEXT("opposite live leaf and both colliders before Continue open=%d"),int32(!Open)));
   };
   if(!Restore(Open?TEXT("church-open"):TEXT("church-shut")))return;
   Go(Stage+1,.7);return;
  }
  if(Stage==7||Stage==12)
  {
   const bool Open=Stage==7;
   const auto Pose=S47J::Obj(Snapshot,TEXT("pose"));
   const auto Doors=S47J::Obj(Snapshot,TEXT("calicheAccessDoors"));
   if(!Check(Restores==(Open?1:2)&&Posed(Open)&&DX>.3&&Pose&&S47J::Bool(Doors,TEXT("churchBack"),!Open)==Open
    &&FMath::Abs(P->Pos.X-S47J::Num(Pose,TEXT("x")))<.04&&FMath::Abs(P->Pos.Z-S47J::Num(Pose,TEXT("z")))<.04,
    FString::Printf(TEXT("disk Continue returned the outside walker, leaf and both colliders open=%d"),int32(Open))))return;
   if(F.Director)F.Director->Stop();
   Go(Stage+1);return;
  }
  if(Stage==16){Finish(Restores==2,TEXT("church back door, actual walker and two disk Flow restores"));return;}
  Finish(false,TEXT("unexpected church walk stage"));return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47CaseFieldTest"))||FParse::Param(FCommandLine::Get(),TEXT("S47CaseFieldPreview"))){if(!CaseFieldTest)CaseFieldTest=MakeShared<FS47CaseFieldTest>(*this,M);CaseFieldTest->Step(Dt);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("S47DuskOrbTest"))){StepDuskOrb(Dt);return;}
// Insert after auto& F=*M->Freeform; in Step. Run with -S47FreeformTest -S47NightLoggerTest.
// Explicit access/player-placement fixtures; no natural travel or two-hour measurement claim.
 if(FParse::Param(FCommandLine::Get(),TEXT("S47NightLoggerTest")))
 {
  if(Age>120){Finish(false,TEXT("bounded logger/photolab supply test timeout"));return;}
  if(!F.Field||!M->Night||!M->Night->Album||!M->Player||!M->UI||!M->Inter)return;
  auto LoggerButtons=[&](const FString& Label)
  {
   TArray<TSharedRef<SButton>> Buttons;
   if(const auto Modal=M->Hud?M->Hud->ModalWidget():nullptr)PhotoButtons(Modal.ToSharedRef(),Label,Buttons);
   return Buttons;
  };
  auto AtStation=[&](const FString& Id)
  {
   M->UI->Close(true);const FVector P=F.Field->StandPoint(Id);M->Player->Place(P.X,P.Z,0);
  };
  auto Aim=[&](const FVector& Target)
  {
   const FVector D=Target-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
   M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
  };
  if(Stage==0)
  {
   if(Age<3)return;M->UI->Close(true);F.Director->Stop();AtStation(TEXT("ff:depot"));
   if(!Check(F.InventoryCount(TEXT("film"))==1,TEXT("fresh Freeform starts with exactly one reserve film pack")))return;
   if(!Check(!F.Field->LoggerAccess()&&!F.Field->LoggerAction(TEXT("issue"))&&!F.Field->FieldLogger().bLoanIssued&&F.Field->ParcelStage()==0,TEXT("unearned logger access rejects physical first issue without changing custody")))return;
   // Explicit prerequisite fixture only: test the world handling without replaying case 1.
   auto State=S47J::Read(S47J::Write(F.Save()));auto Cases=S47J::Obj(State,TEXT("cases"));
   if(!Check(Cases.IsValid(),TEXT("session has a serializable case-access record")))return;
   TArray<FString> Access=S47J::Strs(Cases,TEXT("access"));Access.AddUnique(TEXT("access.fieldlogger"));S47J::Set(Cases,TEXT("access"),Access);
   F.Begin(State);F.Director->Stop();Go(9400,.4);return;
  }
  // LOGGER-KISS-20261115: PARTS STORAGE can still hand the logger over, ready to set out; the bench's one press does the same.
  if(Stage==9400)
  {
   AtStation(TEXT("ff:depot"));
   if(!Check(F.Field->LoggerAccess()&&F.Field->LoggerAction(TEXT("issue")),TEXT("access fixture unlocks the optional issue at PARTS STORAGE")))return;
   const auto& L=F.Field->FieldLogger();
   if(!Check(L.bLoanIssued&&L.bCheckedOut&&L.Checkouts==1&&L.Returns==0&&L.Assembly==3&&L.bCalibrated&&L.Battery==FS47FieldLogger::Capacity&&F.Field->ParcelStage()==2&&F.Field->ParcelItem()==TEXT("fieldlogger"),TEXT("issue at PARTS STORAGE carries one logger already charged and clock-checked")))return;
   if(!Check(!F.Field->LoggerAction(TEXT("issue"))&&L.Checkouts==1,TEXT("first-issue action cannot duplicate a carried logger")))return;
   if(!Restore(TEXT("nightlogger-ready-carried")))return;Go(9401,.4);return;
  }
  if(Stage==9401)
  {
   F.Director->Stop();const auto& L=F.Field->FieldLogger();
   if(!Check(L.bLoanIssued&&L.bCheckedOut&&!L.bTapeAboard&&L.Checkouts==1&&L.Returns==0&&L.Assembly==3&&F.Field->ParcelStage()==2&&F.Field->ParcelItem()==TEXT("fieldlogger"),TEXT("disk Continue retains the carried logger and its first checkout")))return;
   AtStation(TEXT("ff:bench"));F.Field->Use(TEXT("ff:bench"));
   if(!Check(!L.bCheckedOut&&L.Returns==1&&F.Field->ParcelStage()==0&&F.Field->ParcelItem().IsEmpty(),TEXT("laying it on the bench without a tape returns it and updates the loan record once")))return;
   M->UI->Close(true);
   if(!Check(F.Field->LoggerAction(TEXT("take"))&&L.bCheckedOut&&L.Checkouts==2&&L.Battery==FS47FieldLogger::Capacity&&F.Field->ParcelStage()==2,TEXT("step 1 at the bench: one press takes it again, charged")))return;
   AtStation(TEXT("ff:depot"));F.Field->Use(TEXT("ff:depot"));
   if(!Check(L.bCheckedOut&&L.Checkouts==2&&L.Returns==1&&F.Field->ParcelStage()==2,TEXT("depot cannot consume the carried logger or alter its loan record")))return;
   AtStation(TEXT("ff:bench"));F.Field->Use(TEXT("ff:bench"));M->UI->Close(true);
   if(!Check(!L.bCheckedOut&&L.Checkouts==2&&L.Returns==2&&L.bCalibrated&&F.Field->ParcelStage()==0,TEXT("same-bench return keeps the ready device and records one return")))return;
   if(!Restore(TEXT("nightlogger-prepared-at-bench")))return;Go(9403,.4);return;
  }
  if(Stage==9403)
  {
   // Explicit fixtures: no card selected, an empty battery, a full tape store. The one press handles the first two by itself.
   Snapshot=S47J::Clone(F.Save());auto Empty=S47J::Clone(Snapshot);S47J::Set(Empty,TEXT("selected"),-1);auto LoggerFix=S47J::Obj(S47J::Obj(Empty,TEXT("field")),TEXT("fieldlogger"));S47J::Set(LoggerFix,TEXT("frequency"),1420.6);S47J::Set(LoggerFix,TEXT("battery"),0.);
   F.Begin(Empty);F.Director->Stop();AtStation(TEXT("ff:bench"));
   if(!Check(!F.CurrentJob()&&F.Field->LoggerPreparationBlock(TEXT("take")).IsEmpty()&&F.Field->LoggerAction(TEXT("take"))&&FMath::IsNearlyEqual(F.Field->FieldLogger().Frequency,1420.6,1e-9)&&F.Field->FieldLogger().Battery==FS47FieldLogger::Capacity,TEXT("no card and an empty battery do not stop step 1: it charges itself and keeps its tuning")))return;
   F.Begin(S47J::Clone(Snapshot));F.Director->Stop();AtStation(TEXT("ff:bench"));F.Field->Use(TEXT("ff:bench"));Go(94030,.4);return;
  }
  if(Stage==94030)
  {
   const auto Buttons=LoggerButtons(TEXT("Take the field logger"));
   if(!Check(Buttons.Num()==1&&Buttons[0]->IsEnabled(),TEXT("the bench shows one enabled native «Take the field logger» button")))return;
   M->UI->Close(true);const auto Baseline=S47J::Clone(F.Field->Save());
   auto Full=S47J::Clone(Baseline);auto Logger=S47J::Obj(Full,TEXT("fieldlogger"));TArray<TSharedPtr<FJsonValue>> Tapes;
   for(int I=0;I<256;++I){auto T=S47J::New();S47J::Set(T,TEXT("id"),FString::Printf(TEXT("capacity-fixture-%d"),I));Tapes.Add(MakeShared<FJsonValueObject>(T));}Logger->SetArrayField(TEXT("tapes"),Tapes);F.Field->Begin(Full);
   if(!Check(F.Field->LoggerPreparationBlock(TEXT("take")).Contains(TEXT("capacity"))&&!F.Field->LoggerAction(TEXT("take"))&&F.Field->ParcelStage()==0&&F.Field->FieldLogger().Tapes.Num()==256,TEXT("explicit full-capacity fixture blocks taking it without deleting retained tapes")))return;
   F.Begin(S47J::Clone(Snapshot));F.Director->Stop();AtStation(TEXT("ff:bench"));
   if(!Check(F.Field->LoggerPreparationBlock(TEXT("take")).IsEmpty()&&F.Field->FieldLogger().Tapes.IsEmpty(),TEXT("restore real prepared logger after UI fixtures without new tapes or lost capacity")))return;
   Go(94032,.3);return;
  }
  if(Stage==94032)
  {
   F.Director->Stop();const auto& L=F.Field->FieldLogger();
   if(!Check(L.bLoanIssued&&!L.bCheckedOut&&L.Checkouts==2&&L.Returns==2&&L.Assembly==3&&L.bCalibrated&&L.Site==-1&&L.Tapes.IsEmpty()&&F.Field->ParcelStage()==0,TEXT("Continue retains one prepared logger at bench without invented deployment or original tape")))return;
   AtStation(TEXT("ff:depot"));
   if(!Check(!F.Field->LoggerAction(TEXT("issue"))&&!F.Field->LoggerAction(TEXT("take"))&&L.Checkouts==2,TEXT("depot neither reissues nor collects an already issued prepared logger")))return;
   if(!Check(F.InventoryCount(TEXT("film"))==1,TEXT("logger Continue rounds do not grant additional reserve film")))return;
   // Collect the actual existing camera, then expose a native frame before loading reserve film.
   M->Player->Place(17.25,-1.9,0);const auto* Camera=M->Inter->Get(TEXT("fieldCamera"));
   if(!Check(Camera&&bool(Camera->Use)&&M->FieldCamera,TEXT("photolab camera production interaction exists")))return;
   if(!M->FieldCamera->bHave)Camera->Use();
   if(!Check(M->FieldCamera->bHave,TEXT("existing photolab camera is collected through its production callback")))return;
   FS47PhotoLab* C1=M->PhotoLab.Get(); // the camera in hand (was chapter one)
   if(!Check(C1!=nullptr,TEXT("production field-camera controller exists")))return;
   CameraShots=M->Night->Album->Shots().Num();CameraFilm=M->Night->Album->Left();C1->Toggle();
   if(!Check(M->FieldCamera->bRaised,TEXT("owned camera raises through the normal camera controller")))return;
   C1->Shutter();
   if(!Check(M->Night->Album->Shots().Num()==CameraShots+1&&M->Night->Album->Left()==CameraFilm-1,TEXT("native exposure consumes exactly one loaded frame before reserve-film loading")))return;
   const auto& Photo=M->Night->Album->Shots().Last();RetainedPhotoId=Photo.Id;RetainedPhotoUrl=Photo.Url;
   if(!Check(!Photo.bUnavailable&&!Photo.Url.IsEmpty()&&!Photo.IsDeveloped(),TEXT("pre-existing exposed original retains its actual native image")))return;
   M->FieldCamera->Raise(false);M->UI->Viewfinder(false);M->UI->Close(true);
   const FVector Film=F.Field->InteractionPoint(TEXT("ff:film"));M->Player->Place(Film.X-1.15,Film.Z,0);Aim(Film);
   Go(9404,.4);return;
  }
  if(Stage==9404)
  {
   const FString Picked=M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE());
   UE_LOG(LogTemp,Display,TEXT("S47 night film ray picked=%s eye=%s target=%s"),*Picked,*S47Three::ToThree(M->Player->EyeUE()).ToString(),*F.Field->InteractionPoint(TEXT("ff:film")).ToString());
   if(!Check(Picked==TEXT("ff:film")&&!M->Inter->LabelOf(Picked).IsEmpty()&&bool(M->Player->OnUse),TEXT("actual native ray reaches the reserve film carton after camera pickup")))return;
   Shot(TEXT("nightlogger-film-before"));Go(9405,.3);return;
  }
  if(Stage==9405)
  {
   M->Player->OnUse(TEXT("ff:film"));
   const auto* Original=M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& P){return P.Id==RetainedPhotoId;});
   if(!Check(F.InventoryCount(TEXT("film"))==0&&M->Night->Album->Left()==CameraFilm-1+FS47Album::ROLL&&Original&&Original->Url==RetainedPhotoUrl&&!Original->IsDeveloped()&&M->Night->Album->Shots().Num()==CameraShots+1,TEXT("physical film loading atomically spends one pack and adds 36 exposures without changing existing original")))return;
   if(!Check(!F.Field->LoadFilmAtPhotoLab()&&F.InventoryCount(TEXT("film"))==0&&M->Night->Album->Left()==CameraFilm-1+FS47Album::ROLL,TEXT("empty reserve stock rejects repeated loading without extra frames")))return;
   if(!Restore(TEXT("nightlogger-film-loaded")))return;Go(9406,.4);return;
  }
  if(Stage==9406)
  {
   const auto* Original=M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& P){return P.Id==RetainedPhotoId;});const auto& L=F.Field->FieldLogger();
   if(!Check(F.InventoryCount(TEXT("film"))==0&&M->Night->Album->Left()==CameraFilm-1+FS47Album::ROLL&&Original&&Original->Url==RetainedPhotoUrl&&!Original->IsDeveloped()&&M->FieldCamera->bHave,TEXT("disk Continue keeps spent stock, loaded film, camera ownership and exposed original without a free pack")))return;
   if(!Check(L.bLoanIssued&&!L.bCheckedOut&&L.Checkouts==2&&L.Returns==2&&L.bCalibrated&&L.Tapes.IsEmpty(),TEXT("photolab work does not duplicate or change the prepared logger")))return;
   Shot(TEXT("nightlogger-film-after"));Go(9407,.3);return;
  }
  if(Stage==9407){Finish(true,TEXT("Physical logger issue/bench handling and photolab reserve-film ray/load/Continue passed; explicit access and position fixtures, no full field measurement."));return;}
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47NightWorkTest")))
 {
  if(Age>60){Finish(false,TEXT("bounded night-work test timeout"));return;}
  if(Stage==0)
  {
   if(Age<3)return;F.Director->Stop();Snapshot=F.Save();
   auto Fixture=S47J::Read(S47J::Write(Snapshot));auto Jobs=S47J::Arr(Fixture,TEXT("jobs"));
   if(!Check(Jobs.Num()>=2,TEXT("ordinary generated session supplies multiple work cards")))return;
   auto First=Jobs[0]->AsObject();S47J::Set(First,TEXT("stage"),int32(J::Recorded));S47J::Set(First,TEXT("anomaly"),false);S47J::Set(First,TEXT("paid"),false);
   S47J::Set(Fixture,TEXT("selected"),0);F.Begin(Fixture,false);F.Director->Stop();WorkBudget=F.Budget();TutorialId=F.Jobs()[0].Id;
   if(!Check(F.CurrentJob()&&F.RegisterComparison(TEXT("normal")),TEXT("production registration accepts prepared routine original")))return;
   if(!Check(F.Jobs()[0].Stage==J::Filed&&!F.CurrentJob()&&F.SelectedJob()==-1&&F.Budget()==WorkBudget+20,TEXT("routine completion immediately clears active selection and pays once")))return;
   if(!Check(!F.RegisterComparison(TEXT("normal"))&&F.Budget()==WorkBudget+20,TEXT("empty active selection cannot repeat payment")))return;
   if(!Restore(TEXT("nightwork-complete")))return;Go(9301,.3);return;
  }
  if(Stage==9301)
  {
   if(!Check(!F.CurrentJob()&&F.SelectedJob()==-1&&F.Jobs()[0].Id==TutorialId&&F.Jobs()[0].Stage==J::Filed&&F.Budget()==WorkBudget+20,TEXT("Continue preserves completed job history without reviving selection")))return;
   F.RegisterFinding(TEXT("roof_steps"),TEXT("Explicit roof-observation fixture for active field-plan guidance."));
   if(!Check(F.PlanCaseTest(2,0)&&F.FocusedFieldCase()==2&&F.NextAction().Contains(TEXT("roof"),ESearchCase::IgnoreCase)&&!F.NextAction().StartsWith(TEXT("RECEIVER")),TEXT("planning a roof control focuses its actual field instruction")))return;
   if(!Check(F.SelectJob(1)&&F.FocusedFieldCase()<0&&F.PlannedFieldTest(2)==0,TEXT("routine focus leaves the waiting field plan intact")))return;
   if(!Check(F.FocusFieldTest(2)&&F.FocusedFieldCase()==2,TEXT("existing field plan can regain active focus")))return;
   GuidanceExpected=F.NextAction();if(!Restore(TEXT("nightwork-field-focus")))return;Go(9302,.3);return;
  }
  if(Stage==9302)
  {
   if(!Check(F.FocusedFieldCase()==2&&F.PlannedFieldTest(2)==0&&F.NextAction()==GuidanceExpected,TEXT("Continue restores the same field focus and next action")))return;
   auto Fixture=S47J::Read(S47J::Write(Snapshot));auto Jobs=S47J::Arr(Fixture,TEXT("jobs"));
   for(const auto& V:Jobs){S47J::Set(V->AsObject(),TEXT("stage"),int32(J::Filed));S47J::Set(V->AsObject(),TEXT("paid"),true);}
   S47J::Set(Fixture,TEXT("selected"),0);F.Begin(Fixture,false);F.Director->Stop();WorkBudget=F.Budget();
   if(!Check(!F.CurrentJob()&&F.StartReferenceCheck()&&F.CurrentJob()&&F.CurrentJob()->bPaid,TEXT("completed daily work offers an optional unpaid instrument baseline immediately")))return;
   const int32 Ref=F.SelectedJob();auto Prepared=F.Save();auto RefJobs=S47J::Arr(Prepared,TEXT("jobs"));S47J::Set(RefJobs[Ref]->AsObject(),TEXT("stage"),int32(J::Recorded));F.Begin(Prepared,false);F.Director->Stop();
   if(!Check(F.RegisterComparison(TEXT("normal"))&&F.Budget()==WorkBudget&&!F.CurrentJob(),TEXT("optional baseline registration retains its result without repeatable income")))return;
   // Rejected legacy observations remain evidence/history, but cannot block a fresh unpaid baseline.
   auto RejectedFixture=S47J::Read(S47J::Write(Snapshot));auto RejectedJobs=S47J::Arr(RejectedFixture,TEXT("jobs"));
   for(const auto& V:RejectedJobs){S47J::Set(V->AsObject(),TEXT("stage"),int32(J::Filed));S47J::Set(V->AsObject(),TEXT("paid"),true);}
   auto Rejected=RejectedJobs[0]->AsObject();S47J::Set(Rejected,TEXT("stage"),int32(J::Recorded));S47J::Set(Rejected,TEXT("paid"),false);
   S47J::Set(Rejected,TEXT("phenomenon"),TEXT("duplicate_print"));S47J::Set(Rejected,TEXT("duplicateRejected"),true);S47J::Set(Rejected,TEXT("duplicateCollected"),false);
   S47J::Set(Rejected,TEXT("originalPage"),TEXT("RETAINED LEGACY ORIGINAL"));S47J::Set(Rejected,TEXT("originalStamp"),TEXT("RETAINED LEGACY STAMP"));
   S47J::Set(RejectedFixture,TEXT("selected"),-1);F.Begin(RejectedFixture,false);F.Director->Stop();WorkBudget=F.Budget();
   if(!Check(!F.AvailableActivities().Contains(TEXT("UNFINISHED OBSERVATIONS"))&&F.StartReferenceCheck()&&F.CurrentJob()&&F.CurrentJob()->bPaid,TEXT("rejected-only queue offers a fresh unpaid reference instead of impossible daily work")))return;
   const int32 ReferenceCount=F.Jobs().Num();
   if(!Check(!F.StartReferenceCheck()&&F.Jobs().Num()==ReferenceCount&&F.Budget()==WorkBudget,TEXT("one unfinished reference still blocks another and grants no payment")))return;
   if(!Check(F.Jobs()[0].bDuplicateRejected&&F.Jobs()[0].Stage==J::Recorded&&!F.Jobs()[0].bPaid&&F.Jobs()[0].OriginalPage==TEXT("RETAINED LEGACY ORIGINAL")&&F.Jobs()[0].OriginalStamp==TEXT("RETAINED LEGACY STAMP"),TEXT("reference start leaves rejected legacy stage, original and unpaid history intact")))return;
   auto Ordinary=S47J::Read(S47J::Write(Snapshot));S47J::Set(Ordinary,TEXT("selected"),-1);F.Begin(Ordinary,false);F.Director->Stop();
   if(!Check(!F.StartReferenceCheck()&&F.AvailableActivities().Contains(TEXT("UNFINISHED OBSERVATIONS")),TEXT("ordinary unfinished work remains actionable and blocks optional reference")))return;
   // An older in-progress training packet remains active and still needs physical filing.
   auto Legacy=S47J::Read(S47J::Write(Snapshot));auto LegacyJobs=S47J::Arr(Legacy,TEXT("jobs"));auto L=LegacyJobs[0]->AsObject();
   S47J::Set(L,TEXT("stage"),int32(J::Packet));S47J::Set(L,TEXT("paid"),true);S47J::Set(L,TEXT("anomaly"),false);
   S47J::Set(Legacy,TEXT("selected"),0);S47J::Set(Legacy,TEXT("tutorial"),6);S47J::Set(Legacy,TEXT("tutorialJobId"),S47J::Str(L,TEXT("id")));F.Begin(Legacy,false);F.Director->Stop();
   if(!Check(F.InTutorial()&&F.CurrentJob()&&F.CurrentJob()->Stage==J::Packet,TEXT("legacy tutorial packet remains actionable instead of silently losing its filing step")))return;
   Finish(true,TEXT("Routine/history, retained field focus, optional baseline and legacy packet fixtures passed; natural acquisition tested separately."));return;
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ServiceArrayTest")))
 {
  if(Age>180){Finish(false,TEXT("bounded four-antenna service timeout"));return;} // (QUICK-REPAIR-20261124: and the one-go repair after them)
  static double QuickClock0=0;static int32 QuickMost=0; // QUICK-REPAIR-20261124: the night's clock as the box opened, the most steps seen
  static bool bQuickAfter=false; // QUICK-REPAIR-20261124: the four trials walk the stepwise flow (s47.loop.QuickRepair 0); the one-go repair follows if it was on
  if(!F.Field||!M->Player||!M->World)return;auto& W=*F.Field;
  auto Click=[&](const FString& Label)
  {
   TArray<TSharedRef<SButton>> Buttons;TSet<const SWidget*> Seen;
   if(F.TerminalOnGlass()&&FSlateApplication::IsInitialized())FSlateApplication::Get().ForEachUser([&](FSlateUser& User)
   {auto Widget=User.GetFocusedWidget();if(!Widget)return;while(auto Parent=Widget->GetParentWidget())Widget=Parent;
    if(!Seen.Contains(Widget.Get())){Seen.Add(Widget.Get());PhotoButtons(Widget.ToSharedRef(),Label,Buttons);}},true);
   if(!Check(Buttons.Num()==1&&Buttons[0]->IsEnabled(),TEXT("unique enabled service button: ")+Label))return false;
#if !UE_BUILD_SHIPPING
   Buttons[0]->SimulateClick();return true;
#else
   Finish(false,TEXT("native button test requires development build"));return false;
#endif
  };
  auto Approach=[&](const FString& Id){M->UI->Close(true);const FVector P=W.InteractionPoint(Id);M->Player->Place(P.X-1.4,P.Z,0);};
  if(Stage==0)
  {
   if(Age<3)return;
   if(!Check(M->Flow->bDevRun&&M->World->Area==TEXT("saro"),TEXT("isolated SARO service fixture")))return;
#if !UE_BUILD_SHIPPING
   if(FParse::Param(FCommandLine::Get(),TEXT("S47S03Mounted")))
   {
    if(!M->Web||!M->Web->HasPath(TEXT("s47.web.s03.delta"))||!M->Web->HasPath(TEXT("s47.web.s03.body"))
      ||!M->Web->HasPath(TEXT("s47.web.s03.door"))||FParse::Param(FCommandLine::Get(),TEXT("S47S03Web"))
      ||FParse::Param(FCommandLine::Get(),TEXT("S47S03Move")))
    {Finish(false,TEXT("S-03 expected automatic level mount without test overrides"));return;}
   }
#endif
   F.Director->Stop();W.AddItem(TEXT("relay"),4);ServiceTrial=0;
   if(IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.QuickRepair"))){bQuickAfter=Cv->GetInt()!=0;Cv->Set(0,ECVF_SetByCode);}
   // D45-20261110: the work order is issued on the array PC's MAINTENANCE tab
   const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));M->Player->Place(P.X,P.Z+1.1,0);F.Use(TEXT("crtLeft"));Go(9200,.5);return;
  }
  if(Stage==9200){if(!Click(TEXT("MAINTENANCE")))return;Go(9201,.3);return;}
  if(Stage==9201){Shot(TEXT("service-maintenance-tab"));if(!Click(TEXT("ISSUE WORK ORDER / USE STOCK")))return;Go(9202,.3);return;}
  if(Stage==9202)
  {
   if(!Check(F.TerminalOnGlass()&&F.ActiveTerminalScreen()==0&&W.ServiceStage()==1&&W.ServiceDishId()==TEXT("S-03")&&F.ActiveServiceGuide()==1,FString::Printf(TEXT("service acceptance on the array PC: glass=%d screen=%d stage=%d target=%s guide=%d"),F.TerminalOnGlass(),F.ActiveTerminalScreen(),W.ServiceStage(),*W.ServiceDishId(),F.ActiveServiceGuide())))return;
   if(!Check(!F.CanCompleteServiceGuide(),TEXT("unfinished service cannot be archived")))return;
   if(!Check(F.TerminalLines(0).Contains(FString(TEXT("MAINTENANCE / 1 FAULT / NEXT S-03"))),TEXT("the array PC's glass names the open relay order as next")))return;
   if(!Check(F.TerminalLines(0).Contains(FString(TEXT("LAST PAGE / MAINTENANCE"))),TEXT("N1110: the array PC's idle glass names the page it was left on")))return;
   Shot(TEXT("service-accepted"));M->UI->Close(true);
#if !UE_BUILD_SHIPPING
   if((FParse::Param(FCommandLine::Get(),TEXT("S47S03Web")) || (M->Web && M->Web->HasPath(TEXT("s47.web.s03.delta")))))ServiceTarget.Reset();
#endif
   Go(9205,.2);return;
  }
  if(Stage==9205)
  {
#if !UE_BUILD_SHIPPING
   const bool ProbeS03=ServiceTrial==0&&(FParse::Param(FCommandLine::Get(),TEXT("S47S03Web")) || (M->Web && M->Web->HasPath(TEXT("s47.web.s03.delta"))));
   if(ProbeS03&&ServiceTarget==TEXT("S-03"))
   {
    const FVector Eye=M->Player->EyeUE(),Dir=M->Player->ForwardUE();
    FHitResult Use;
    const bool Hit=M->Web->GetWorld()->LineTraceSingleByChannel(Use,Eye,Eye+Dir*600.,ECC_GameTraceChannel1,FCollisionQueryParams(SCENE_QUERY_STAT(S47S03Eye),true));
    const int32 HitId=Hit?M->Web->NodeOf(Use.GetComponent()):INDEX_NONE;
    const FString Picked=M->Inter->Pick(Eye,Dir);
    const bool Labelled=!M->Inter->LabelOf(Picked).IsEmpty();
    UE_LOG(LogTemp,Display,TEXT("S47 cabinet camera eye=%s pick=%s labelled=%d hit=%d"),*Eye.ToString(),*Picked,int32(Labelled),HitId);
    if(!Hit||Use.bStartPenetrating||HitId!=812||M->Web->UsableAt(Use.GetComponent())!=TEXT("field:S-03")
       ||Picked!=TEXT("field:S-03")||!Labelled||!M->Player->OnUse||W.ServiceStage()!=1)
    {Finish(false,TEXT("live cabinet camera pick before first repair"));return;}
    M->Player->OnUse(Picked);
   }
   else
#endif
   {
    static const TCHAR* Targets[]={TEXT("S-03"),TEXT("S-01"),TEXT("S-16"),TEXT("S-22")};
    if(ServiceTrial>0&&!Check(W.TriggerServiceFault(false,Targets[ServiceTrial]),FString(TEXT("ordinary fault starts on requested arm: "))+Targets[ServiceTrial]))return;
    ServiceTarget=Targets[ServiceTrial];ServiceBefore=W.ServiceCompletions();ServiceRelays=W.InventoryCount(TEXT("relay"));ServiceMoved=false;
    if(!Check(W.ServiceDishId()==ServiceTarget&&W.ServiceDishIndex()!=INDEX_NONE&&F.AvailableDishCount()==26,TEXT("only selected antenna is unavailable: ")+ServiceTarget))return;
    for(int32 I=0;I<M->Web->DishCount();++I)if(!Check(M->Web->DishRemoteAvailable(I)==(M->Web->DishId(I)!=ServiceTarget),TEXT("per-dish remote isolation: ")+M->Web->DishId(I)))return;
    if(ServiceTrial>0)W.DiagnoseService();
    const int32 BeforeOpen=ServiceTrial==0?1:2;
    if(!Check(W.ServiceStage()==BeforeOpen,TEXT("direct cabinet route or optional diagnosis remains unfinished")))return;
    const FString Wrong=ServiceTarget==TEXT("S-01")?TEXT("field:S-19"):TEXT("field:S-01");Approach(Wrong);
    W.Use(Wrong);W.Use(TEXT("field:")+ServiceTarget);
    if(!Check(W.ServiceStage()==BeforeOpen&&W.InventoryCount(TEXT("relay"))==ServiceRelays,TEXT("wrong cabinet and remote target use neither advance nor consume")))return;
    Approach(TEXT("field:")+ServiceTarget);
#if !UE_BUILD_SHIPPING
    if(ProbeS03)
    {
     const FVector Aim=W.InteractionPoint(TEXT("field:S-03"))-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
     M->Player->Yaw=FMath::Atan2(-Aim.X,-Aim.Z);
     M->Player->Pitch=FMath::Atan2(Aim.Y,FVector2D(Aim.X,Aim.Z).Size());
     Go(9205,.35);return; // let the normal camera tick settle before picking
    }
#endif
    W.Use(TEXT("field:")+ServiceTarget);
   }
   if(!Check(W.ServiceStage()==4,TEXT("correct cabinet isolates and opens hatch")))return;
   if(!Restore(TEXT("service-array-open-")+ServiceTarget))return;Go(9206,.3);return;
  }
  if(Stage==9206)
  {
   F.Director->Stop();
   if(!Check(W.ServiceDishId()==ServiceTarget&&W.ServiceStage()==4&&W.InventoryCount(TEXT("relay"))==ServiceRelays&&F.AvailableDishCount()==26,TEXT("mid-repair Continue keeps exact target, open hatch, spare and isolation")))return;
   Approach(TEXT("field:")+ServiceTarget);InitialAz=M->Web->DishAz(W.ServiceDishIndex());InitialEl=M->Web->DishEl(W.ServiceDishIndex());
   W.Use(TEXT("field:")+ServiceTarget);
   if(!Check(W.ServiceStage()==5&&W.InventoryCount(TEXT("relay"))==ServiceRelays-1,TEXT("one relay fitted while the hatch stays open")))return;
   if(ServiceTrial==1){if(!Restore(TEXT("service-array-fitted-continue")))return;Go(92061,.3);return;}
   if(ServiceTrial==2)
   {
    F.SetPowerFault(true);W.Use(TEXT("field:")+ServiceTarget);
    if(!Check(W.ServiceStage()==6&&W.InventoryCount(TEXT("relay"))==ServiceRelays-1,TEXT("closing without power retains fitted relay and pending test")))return;
    if(!Restore(TEXT("service-array-powerless-continue")))return;Go(92062,.3);return;
   }
   W.Use(TEXT("field:")+ServiceTarget);
   if(!Check(W.ServiceStage()==7&&W.InventoryCount(TEXT("relay"))==ServiceRelays-1,TEXT("one relay fitted before physical local test starts")))return;
   Go(9207);return;
  }
  if(Stage==92061||Stage==92062)
  {
   F.Director->Stop();const bool Powerless=Stage==92062;
   if(!Check(W.ServiceDishId()==ServiceTarget&&W.ServiceStage()==(Powerless?6:5)&&W.InventoryCount(TEXT("relay"))==ServiceRelays-1&&F.AvailableDishCount()==26,TEXT("Continue preserves fitted part, exact pending control and isolation")))return;
   if(Powerless)
   {
    if(!Check(F.PowerFault(),TEXT("Continue preserves the interrupted power supply")))return;
    F.SetPowerFault(false); // Explicit supply fixture; service still requires the physical test action.
   }
   Approach(TEXT("field:")+ServiceTarget);W.Use(TEXT("field:")+ServiceTarget);
   if(!Check(W.ServiceStage()==7&&W.InventoryCount(TEXT("relay"))==ServiceRelays-1,TEXT("resumed physical test never consumes a second relay")))return;
   Go(9207);return;
  }
  if(Stage==9207)
  {
   const int32 I=W.ServiceDishIndex();if(I==INDEX_NONE){Check(false,TEXT("local test lost target identity"));return;}
   ServiceMoved|=FMath::Abs(FMath::FindDeltaAngleDegrees(InitialAz,M->Web->DishAz(I)))>4.;
   if(W.ServiceStage()!=9)return;
   if(!Check(ServiceMoved&&M->Web->DishRemoteAvailable(I)&&F.AvailableDishCount()==27&&W.ServiceCompletions()==ServiceBefore+1&&W.InventoryCount(TEXT("relay"))==ServiceRelays-1&&FMath::Abs(FMath::FindDeltaAngleDegrees(InitialAz,M->Web->DishAz(I)))<=.1&&FMath::Abs(InitialEl-M->Web->DishEl(I))<=.1,TEXT("actual outward/return test restores selected antenna once: ")+ServiceTarget))return;
   if(ServiceTrial==0)
   {
    // D45-20261110: sign-off at OPS stays accepted for one build (orders taken there in d45); the array PC is tested in the journey
    const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal")));M->Player->Place(P.X,P.Z+1.1,0);
    if(!Check(F.CompleteServiceGuide(),TEXT("initial S-03 tutorial archives only after actual repair")))return;
   }
   if(++ServiceTrial<4){Go(9205,.2);return;}
   if(bQuickAfter){if(IConsoleVariable* Cv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.QuickRepair")))Cv->Set(1,ECVF_SetByCode);Go(9300,.2);return;}
   Finish(true,TEXT("Initial tutorial and three ordinary arm repairs, wrong cabinet guards, fitted-part and power-loss recovery, and six disk Continue restores passed."));return;
  }
  // QUICK-REPAIR-20261124: S-05 NO DRIVE as in Tom's 0.9.198 night: the line names the part, one E at its cabinet, no panel, the time at
  // the box, the test by itself, back in service with one drive motor spent and no visit to a terminal
  if(Stage==9300)
  {
   F.Director->Stop();
   if(!Check(W.TriggerServiceFault(false,TEXT("S-05"),S47ArrayWork::EFault::NoDrive)&&W.ServiceDishId()==TEXT("S-05")&&W.ServiceFaultKind()==S47ArrayWork::EFault::NoDrive,TEXT("QUICK-REPAIR: S-05 NO DRIVE fixture")))return;
   W.AddItem(TEXT("drive_motor"),1);ServiceRelays=W.InventoryCount(TEXT("drive_motor"));ServiceBefore=W.ServiceCompletions();
   const FString Line=F.ServiceFaultLine();
   if(!Check(Line.StartsWith(TEXT("S-05 / NO DRIVE"))&&Line.Contains(TEXT("drive motor"))&&Line.Contains(TEXT("Next: E at its cabinet")),TEXT("QUICK-REPAIR: NOW's line says what, where, the part and the next step: ")+Line))return;
   Approach(TEXT("field:S-05"));W.Use(TEXT("field:S-05"));
   const S47ArrayMini::FGame* G=W.MiniGame();
   if(!Check(W.ServiceStage()==4&&W.QuickWorking()&&G&&G->Steps==S47ArrayWork::RepairSteps()&&G->Game==S47ArrayMini::EGame::Motor&&G->StepsDone==0&&W.MiniRunsClock()&&!M->ModalOpen()&&W.InventoryCount(TEXT("drive_motor"))==ServiceRelays,
    TEXT("QUICK-REPAIR: one E opens the hatch and the drawn box straight on the drive motor's short job; the box holds no night; nothing spent yet")))return;
   QuickClock0=F.Clock();QuickMost=0;Go(9301,.2);return;
  }
  if(Stage==9301)
  {
   // the steps done in the box as a hand does them (Auto: a press on the step's own spot), the time running between them
   QuickMost=FMath::Max(QuickMost,W.QuickPressedNow());
   if(S47ArrayMini::FGame* G=W.MiniGame())
   {
    if(!Check(G->Steps>0&&W.MiniRunsClock(),TEXT("QUICK-REPAIR: only the short job's box is up during the repair")))return;
    if(!G->bWorking)G->Auto();Hold=.1;return;
   }
   if(W.ServiceStage()==4&&W.QuickWorking()){if(Age>175)Check(false,TEXT("QUICK-REPAIR: the box closed before the job was done"));return;}
   if(W.ServiceStage()!=9){if(Age>175)Check(false,FString::Printf(TEXT("QUICK-REPAIR: S-05 did not come back (stage %d, working %d)"),W.ServiceStage(),W.QuickWorking()?1:0));return;}
   const int32 I=W.ServiceDishIndex();
   if(!Check(I!=INDEX_NONE&&M->Web->DishRemoteAvailable(I)&&F.AvailableDishCount()==27&&W.ServiceCompletions()==ServiceBefore+1&&W.InventoryCount(TEXT("drive_motor"))==ServiceRelays-1&&!W.HasArrayFault()&&F.ServiceFaultLine().IsEmpty(),
    TEXT("QUICK-REPAIR: S-05 reports itself back in service, one drive motor spent, counted once, no terminal visit")))return;
   if(!Check(QuickMost==S47ArrayWork::RepairSteps()&&F.Clock()>QuickClock0+10.&&!(M->Hud&&M->Hud->ModalWidget().IsValid()),FString::Printf(TEXT("QUICK-REPAIR: %d steps in the box (s47.loop.RepairSteps %d), the night's clock ran while it was open (%.0f s), and it closed by itself"),QuickMost,S47ArrayWork::RepairSteps(),F.Clock()-QuickClock0)))return;
   Finish(true,TEXT("Initial tutorial and three ordinary arm repairs (stepwise), wrong cabinet guards, fitted-part and power-loss recovery, six disk Continue restores, and the short repair in the box at S-05 passed."));return;
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47FieldPlanTest")))
 {
  if(Age>40){Finish(false,TEXT("bounded field-plan fixture timeout"));return;}
  if(Stage==0)
  {
   if(Age<3)return;
   if(!Check(M->Flow->bDevRun&&F.Director,TEXT("isolated explicit field-plan fixture")))return;
   M->UI->Close(true);F.Director->Stop();WorkBudget=F.Budget();JobIndex=F.Jobs().Num();
   F.RegisterFinding(TEXT("roof_steps"),TEXT("Explicit field-plan fixture: footsteps above the station."));
   if(!Check(F.PlanCaseTest(2,1)&&F.PlannedFieldTest(2)==1,TEXT("production API opens roof-steps case and plans physical test without enacting it")))return;
   const auto* C=F.CaseFile().Get(2);GuidanceExpected=C?C->PlannedJob:FString();
   if(!Check(C&&!GuidanceExpected.IsEmpty()&&!C->Results[1].bDone&&C->ValidTests==0&&!C->bConcluded&&F.Jobs().Num()==JobIndex&&F.Budget()==WorkBudget,TEXT("pending field plan has its own ID with no receiver job, result or payment")))return;
   if(!Restore(TEXT("pending-field-plan")))return;Go(8961,.3);return;
  }
  if(Stage==8961)
  {
   const auto* C=F.CaseFile().Get(2);
   if(!Check(C&&F.PlannedFieldTest(2)==1&&C->PlannedJob==GuidanceExpected&&!C->Results[0].bDone&&!C->Results[1].bDone&&!C->Results[2].bDone&&C->ValidTests==0&&!C->bConcluded&&F.Jobs().Num()==JobIndex&&F.Budget()==WorkBudget,TEXT("disk Continue preserves exact pending field plan independently of receiver jobs, without results or rewards")))return;
   if(!Check(F.CancelFieldTest(2)&&F.PlannedFieldTest(2)==-1&&!F.CancelFieldTest(2),TEXT("pending field plan can be cancelled once after Continue without stranding the player")))return;
   C=F.CaseFile().Get(2);
   if(!Check(C&&C->PlannedJob.IsEmpty()&&!C->Results[0].bDone&&!C->Results[1].bDone&&!C->Results[2].bDone&&C->ValidTests==0&&!C->bConcluded&&F.Jobs().Num()==JobIndex&&F.Budget()==WorkBudget,TEXT("field-plan cancellation grants no result, receiver job or payment")))return;
   Finish(true,TEXT("Pending field-plan disk Continue and cancellation passed; physical field-test enactment remains outside this fixture."));return;
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TutorialContract")))
 {
  if(Age>240){Finish(false,TEXT("bounded first-shift tutorial timeout"));return;}
  auto TutorialStep=[&](){return S47J::Int(F.Save(),TEXT("tutorial"));};
  auto Click=[&](const FString& Label)
  {
   TArray<TSharedRef<SButton>> Buttons;TSet<const SWidget*> Seen;
   if(F.TerminalOnGlass()&&FSlateApplication::IsInitialized())FSlateApplication::Get().ForEachUser([&](FSlateUser& User)
   {
    TSharedPtr<SWidget> W=User.GetFocusedWidget();if(!W)return;while(auto P=W->GetParentWidget())W=P;
    if(W->GetTypeAsString().Contains(TEXT("Window"))&&!Seen.Contains(W.Get())){Seen.Add(W.Get());PhotoButtons(W.ToSharedRef(),Label,Buttons);}
   },true);
   if(!Check(Buttons.Num()==1&&Buttons[0]->IsEnabled(),TEXT("unique enabled first-shift native button: ")+Label))return false;
#if !UE_BUILD_SHIPPING
   Buttons[0]->SimulateClick();return true;
#else
   Finish(false,TEXT("first-shift native buttons require development build"));return false;
#endif
  };
  auto AtProp=[&](const TCHAR* Id)
  {
   M->UI->Close(true);const FVector P=S47Three::ToThree(M->Web->PropLocation(Id));
   if(FString(Id)==TEXT("opsTerminal"))M->Player->Place(P.X+1,P.Z,PI/2);
   else M->Player->Place(P.X,P.Z-.8,0);
  };
  if(Stage==0)
  {
   if(Age<3)return;
   if(!Check(M->Flow->bDevRun&&F.Director&&F.Field&&F.CurrentJob()&&F.InTutorial()&&TutorialStep()==1,TEXT("explicit fresh developer tutorial begins at acceptance")))return;
   TutorialId=F.CurrentJob()->Id;WorkBudget=F.Budget();Snapshot=S47J::Read(S47J::Write(M->Flow->GameState()));
   if(!Check(!F.SelectJob(1)&&F.CurrentJob()->Id==TutorialId&&!F.PointSelected()&&!F.StartAcquisition(),TEXT("unaccepted first job cannot be switched, pointed or recorded")))return;
   // An explicit due scheduler fixture makes the tutorial gate observable without waiting for a random event.
   auto Schedule=F.Director->Save();S47J::Set(Schedule,TEXT("nextAt"),0.);S47J::Set(Schedule,TEXT("restUntil"),0.);S47J::Set(Schedule,TEXT("seenDay"),F.Day());S47J::Set(Schedule,TEXT("minorLeft"),4);S47J::Set(Schedule,TEXT("investLeft"),2);
   F.Director->Begin(Schedule);for(int32 I=0;I<8;++I)F.Director->Step(.25);
   if(!Check(!F.Director->Busy()&&F.Director->ActiveEvent().IsEmpty()&&!F.PowerFault(),TEXT("due normal scheduler starts no event during the clean first shift")))return;
   AtProp(TEXT("opsTerminal"));F.Use(TEXT("opsTerminal"));Go(9101,1.);return;
  }
  if(Stage==9101){if(!Click(TEXT("DAILY WORK")))return;Go(9102,.8);return;}
  if(Stage==9102)
  {
   if(!Check(F.TerminalOnGlass()&&F.OperationsSection()==1&&F.Objective().StartsWith(TEXT("FIRST SHIFT 1/5")),TEXT("physical DAILY WORK shows the first-shift acceptance instruction")))return;
   Shot(TEXT("tutorial-01-accept"));Go(9103,.3);return;
  }
  if(Stage==9103){if(!Click(TEXT("Accept this job and start the shift")))return;Go(9104,.3);return;}
  if(Stage==9104)
  {
   if(!Check(TutorialStep()==2&&F.Objective().StartsWith(TEXT("FIRST SHIFT 2/5"))&&F.Objective().Contains(TEXT("TRACKING")),TEXT("native acceptance advances to physical tracking")))return;
   if(!Check(!F.SelectJob(1)&&F.CurrentJob()->Id==TutorialId&&S47J::Str(F.Save(),TEXT("tutorialJobId"))==TutorialId,TEXT("accepted tutorial keeps its stable work-card identity")))return;
   AtProp(TEXT("crtRight"));const auto P=F.ConsoleProfile();if(!Check(P!=nullptr,TEXT("tutorial uses the real first-job receiver profile")))return;
   auto& Rx=M->Story->Rx;Rx.Frequency=P->F;Rx.Azimuth=(P->Az[0]+P->Az[1])/2;Rx.Gain=(P->Gain[0]+P->Gain[1])/2;Rx.Bandwidth=(P->Bw[0]+P->Bw[1])/2;
   if(!Check(F.PointSelected(),TEXT("production pointing command starts actual tutorial antenna movement")))return;Go(9105,.2);return;
  }
  if(Stage==9105)
  {
   if(!Check(TutorialStep()==3&&F.Objective().StartsWith(TEXT("FIRST SHIFT 3/5")),TEXT("pointing advances tutorial to the receiver")))return;
   AtProp(TEXT("crtCenter"));F.OpenReceiver();Shot(TEXT("tutorial-03-receiver"));Go(9106,.3);return;
  }
  if(Stage==9106)
  {
   if(!F.StartAcquisition())return;
   if(!Check(F.CurrentJob()->Stage==J::Integrating,TEXT("timed receiver acquisition starts only after real encoder settling")))return;
   M->UI->Close(true);Go(9107,.3);return;
  }
  if(Stage==9107)
  {
   if(F.CurrentJob()->Elapsed<=0)return;
   if(!Check(TutorialStep()==4&&F.CurrentJob()->Elapsed>0,TEXT("live recording advances to step four without injecting completion")))return;
   if(!Restore(TEXT("tutorial-mid-recording")))return;Go(9108,.3);return;
  }
  if(Stage==9108)
  {
   if(!Check(F.InTutorial()&&TutorialStep()==4&&F.CurrentJob()->Id==TutorialId&&S47J::Str(F.Save(),TEXT("tutorialJobId"))==TutorialId,TEXT("disk Continue preserves active tutorial and exact card identity")))return;
   Go(9109);return;
  }
  if(Stage==9109)
  {
   if(F.CurrentJob()->Stage!=J::Chart||F.PrinterProgress()<1)return;
   AtProp(TEXT("printer"));if(!Check(F.CollectChart()&&F.CurrentJob()->Stage==J::Recorded&&!F.CurrentJob()->OriginalPage.IsEmpty(),TEXT("real completed recording and printer feed produce the retained original")))return;
   PrinterOriginal=F.CurrentJob()->OriginalPage;PrinterStamp=F.CurrentJob()->OriginalStamp;M->UI->Close(true);Go(9110,.2);return;
  }
  if(Stage==9110)
  {
   if(!Check(TutorialStep()==5&&F.Objective().StartsWith(TEXT("FIRST SHIFT 5/5")),TEXT("collecting the original advances to OPS registration")))return;
   AtProp(TEXT("opsTerminal"));F.OpenOperations();Go(9111,.7);return;
  }
  if(Stage==9111)
  {
   if(!Click(TEXT("Register routine result / $20")))return;Go(9112,.3);return;
  }
  if(Stage==9112)
  {
   const auto* Done=F.Jobs().FindByPredicate([this](const FS47FreeformSession::FJob& X){return X.Id==TutorialId;});
   if(!Check(!F.InTutorial()&&TutorialStep()==0&&Done&&Done->Stage==J::Filed&&!F.CurrentJob()&&F.Budget()==WorkBudget+20,TEXT("native routine registration completes the normal first shift and clears active selection immediately")))return;
   if(!Check(!F.RegisterComparison(TEXT("normal"))&&F.Budget()==WorkBudget+20,TEXT("repeat registration cannot duplicate the first-shift payment")))return;
   if(!Check(Done->OriginalPage==PrinterOriginal&&Done->OriginalStamp==PrinterStamp&&F.HasFinding(TEXT("first-shift")),TEXT("normal completion preserves the original and records first shift without an extra training packet")))return;
   if(!Check(F.AvailableActivities().Contains(TEXT("OPS"))&&!F.AvailableActivities().IsEmpty(),TEXT("first-shift completion offers immediate follow-up work")))return;
   Shot(TEXT("tutorial-complete"));M->UI->Close(true);if(!Restore(TEXT("tutorial-complete")))return;Go(9115,.3);return;
  }
  if(Stage==9115)
  {
   if(!Check(!F.InTutorial()&&F.HasFinding(TEXT("first-shift"))&&F.Budget()==WorkBudget+20&&!F.CurrentJob(),TEXT("completed tutorial stays completed after Continue with no stale job selected")))return;
   F.Director->Stop();const double Late=FMath::FloorToDouble(F.Clock()/86400.)*86400.+23*3600.;
   if(!Check(Late>=F.Clock()&&F.TestAdvance(Late-F.Clock()),TEXT("explicit same-day 23:00 fixture tests late follow-up availability without completing any job")))return;
   if(!Restore(TEXT("tutorial-late-follow-up")))return;F.Director->Stop();
   AtProp(TEXT("opsTerminal"));F.Use(TEXT("opsTerminal"));Go(91151,.8);return;
  }
  if(Stage==91151)
  {
   if(F.OperationsSection()!=0){if(!Click(TEXT("OVERVIEW")))return;Go(91151,.5);return;}
   Shot(TEXT("tutorial-continue-today-late"));
   const auto& Next=F.Jobs()[1];
   if(!Click(TEXT("Continue observation / ")+Next.Id+TEXT(" / ")+FS47Observing::Runs()[Next.Source].Source))return;
   Go(91152,.3);return;
  }
  if(Stage==91152)
  {
   if(!Check(F.OperationsSection()==1&&F.CurrentJob()&&F.CurrentJob()->Id==F.Jobs()[1].Id&&F.CurrentJob()->Stage==J::New&&!F.InTutorial()&&F.Budget()==WorkBudget+20,TEXT("real CONTINUE TODAY button opens the named next job without payment or tutorial reset")))return;
   AtProp(TEXT("crtRight"));const auto* P=F.ConsoleProfile();if(!Check(P!=nullptr,TEXT("follow-up has its own real generated receiver profile")))return;
   auto& Rx=M->Story->Rx;Rx.Frequency=P->F;Rx.Azimuth=(P->Az[0]+P->Az[1])/2;Rx.Gain=(P->Gain[0]+P->Gain[1])/2;Rx.Bandwidth=(P->Bw[0]+P->Bw[1])/2;
   if(!Check(F.PointSelected(),TEXT("late follow-up commands actual antenna pointing")))return;
   AtProp(TEXT("crtCenter"));Go(91153,.3);return;
  }
  if(Stage==91153)
  {
   if(!F.StartAcquisition())return;
   if(!Check(F.CurrentJob()&&F.CurrentJob()->Stage==J::Integrating,TEXT("follow-up acquisition starts after actual encoder settling, without a fabricated Recorded stage")))return;
   Go(91154,.3);return;
  }
  if(Stage==91154)
  {
   if(!F.CurrentJob()||F.CurrentJob()->Stage!=J::Chart||F.PrinterProgress()<1)return;
   AtProp(TEXT("printer"));
   if(!Check(F.CollectChart()&&F.CurrentJob()&&F.CurrentJob()->Stage==J::Recorded&&!F.CurrentJob()->OriginalPage.IsEmpty()&&F.CurrentJob()->Id!=TutorialId,TEXT("late follow-up completes real timed acquisition and printer feed into a distinct retained original")))return;
   M->UI->Close(true);AtProp(TEXT("opsTerminal"));F.OpenOperations();Go(91155,.6);return;
  }
  if(Stage==91155)
  {
   if(!Click(TEXT("Register routine result / $20")))return;Go(91156,.3);return;
  }
  if(Stage==91156)
  {
   const auto* First=F.Jobs().FindByPredicate([this](const FS47FreeformSession::FJob& X){return X.Id==TutorialId;});
   if(!Check(F.Jobs()[1].Stage==J::Filed&&!F.CurrentJob()&&F.Budget()==WorkBudget+40&&First&&First->OriginalPage==PrinterOriginal&&First->OriginalStamp==PrinterStamp,TEXT("next real observation pays once, enters history and preserves the tutorial original")))return;
   M->UI->Close(true);if(!Restore(TEXT("tutorial-follow-up-complete")))return;Go(91157,.3);return;
  }
  if(Stage==91157)
  {
   if(!Check(!F.InTutorial()&&F.Jobs()[1].Stage==J::Filed&&F.Budget()==WorkBudget+40&&!F.RegisterComparison(TEXT("normal")),TEXT("completed follow-up survives Continue without duplicate payment or tutorial restart")))return;
   // Start a genuine pre-tutorial save fixture from the untouched first-job snapshot.
   const auto Legacy=S47J::Read(S47J::Write(Snapshot));auto Session=S47J::Obj(Legacy,TEXT("freeform"));
   if(!Check(bool(Session),TEXT("legacy fixture retains the ordinary Freeform save object")))return;
   Session->RemoveField(TEXT("tutorial"));Session->RemoveField(TEXT("tutorialJobId"));
   const FString File=Root/TEXT("tutorial-legacy.json");FString Text;
   if(!Check(FFileHelper::SaveStringToFile(S47J::Write(Legacy),*File)&&FFileHelper::LoadFileToString(Text,*File),TEXT("legacy no-tutorial save is written and freshly read")))return;
   US47Flow::FStart Start;Start.bDev=true;Start.State=S47J::Read(Text);M->Flow->StartGame(Start);++Restores;Go(9116,.3);return;
  }
  if(Stage==9116)
  {
   if(!Check(!F.InTutorial()&&TutorialStep()==0&&F.SelectJob(1)&&F.Budget()==WorkBudget,TEXT("older saves never receive tutorial or its restrictions, even with explicit test opt-in")))return;
   Finish(true,TEXT("Normal first shift: native acceptance/registration, actual acquisition/printing, immediate completion, exact-once pay, native same-day late follow-up through real acquisition/printing, retained originals and disk/Flow restores."));return;
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ArrayCapacityTest")))
 {
  if(Age>45){Finish(false,TEXT("bounded array-capacity fixture timeout"));return;}
  if(Stage==0)
  {
   if(Age<3)return;
   if(!Check(M->Flow->bDevRun&&F.Field&&F.Director&&M->Web->DishCount()==27&&F.HasPowerForReactiveLight(),TEXT("isolated powered 27-dish fixture, without natural observing journey claim")))return;
   M->UI->Close(true);F.Director->Stop();
   if(!Check(F.SelectJob(2)&&F.ChooseThird(false),TEXT("explicit third-job hydrogen-drift choice selects source 2 before fixture snapshot")))return;
   Snapshot=S47J::Read(S47J::Write(F.Save()));int32 SourceIndex=INDEX_NONE;
   const auto Jobs=S47J::Arr(Snapshot,TEXT("jobs"));for(int32 I=0;I<Jobs.Num();++I)if(S47J::Int(Jobs[I]->AsObject(),TEXT("source"))==2){SourceIndex=I;break;}
   if(!Check(SourceIndex!=INDEX_NONE,TEXT("existing source-2 card available for controlled capacity fixture")))return;
   S47J::Set(Snapshot,TEXT("selected"),SourceIndex);S47J::Set(Snapshot,TEXT("settle"),1.);S47J::Set(Snapshot,TEXT("crossRunning"),false);Snapshot->RemoveField(TEXT("angles"));
   auto Job=Jobs[SourceIndex]->AsObject();S47J::Set(Job,TEXT("stage"),int32(J::Integrating));S47J::Set(Job,TEXT("elapsed"),0.);
   // Each case starts with the same retained card, settled encoders and tuning.
   // Ten production Step(.1) calls measure one controlled second, without oversize Dt.
   for(const int32 Count:{27,24,23,27})
   {
    F.Begin(S47J::Read(S47J::Write(Snapshot)));F.Director->Stop();
    const auto P=F.ConsoleProfile();if(!Check(P!=nullptr&&F.CurrentJob()->bGenerated,TEXT("capacity fixture retains actual receiver card")))return;
    const double Az=(P->Az[0]+P->Az[1])/2,El=F.CurrentJob()->Card.El;
    for(int32 I=0;I<27;++I){M->Web->SetDishRemoteAvailable(I,I<Count);M->Web->SnapDish(I,Az,El);M->Web->PointDish(I,Az,El,0,true);}
    auto& Rx=M->Story->Rx;Rx.Frequency=P->F;Rx.Azimuth=(P->Az[0]+P->Az[1])/2;Rx.Gain=(P->Gain[0]+P->Gain[1])/2;Rx.Bandwidth=(P->Bw[0]+P->Bw[1])/2;
    for(int32 Tick=0;Tick<11;++Tick)F.Step(.1); // production one-second settling before the equal measurement windows
    const double Before=F.CurrentJob()->Elapsed;for(int32 Tick=0;Tick<10;++Tick)F.Step(.1);
    const double Expected=Count<24?0.:double(Count*(Count-1))/(27.*26.);
    if(!Check(F.AvailableDishCount()==Count&&FMath::IsNearlyEqual(F.ArrayMeasurementRate(),Expected,1e-8)&&FMath::IsNearlyEqual(F.CurrentJob()->Elapsed-Before,Expected,1e-6),FString::Printf(TEXT("controlled one-second source-2 sampling at %d dishes: measured %.6f expected %.6f"),Count,F.CurrentJob()->Elapsed-Before,Expected)))return;
    if(Count==23&&!Check(F.NextAction().Contains(TEXT("BLOCKED"))&&F.NextAction().Contains(TEXT("ARRAY STATUS"))&&F.JobLocation(*F.CurrentJob()).Contains(TEXT("ARRAY STATUS")),TEXT("blocked acquisition directs to physical array-status repair workstation")))return;
   }
   for(int32 I=0;I<27;++I)M->Web->SetDishRemoteAvailable(I,I<24);
   F.OpenReceiver();Go(8951,1.2);return;
  }
  if(Stage==8951)
  {
   if(!Check(F.TerminalOnGlass()&&F.TerminalWindowRendered(),TEXT("degraded receiver renders on the physical CRT")))return;Shot(TEXT("array-24-degraded-receiver"));Go(89511,.2);return;
  }
  if(Stage==89511){F.OpenTracking();Go(89512,1.2);return;}
  if(Stage==89512){Shot(TEXT("array-24-degraded-tracking"));Go(8952,.2);return;}
  if(Stage==8952)
  {
   M->UI->Close(true);for(int32 I=0;I<27;++I)M->Web->SetDishRemoteAvailable(I,true);
   if(!Check(F.Field->TriggerServiceFault(true)&&F.AvailableDishCount()==26,TEXT("actual S-03 service fault isolates one antenna before disk save")))return;
   if(!Restore(TEXT("array-s03-service-fault")))return;Go(8953,.3);return;
  }
  if(Stage==8953)
  {
   if(!Check(F.Field->HasArrayFault()&&F.AvailableDishCount()==26&&FMath::IsNearlyEqual(F.ArrayMeasurementRate(),25./27.,1e-8),TEXT("disk Continue derives 26-dish capacity from persisted S-03 service state, without saving rate or generic test isolation")))return;
   Finish(true,TEXT("Controlled 27/24/23/repaired sampling and actual S-03 disk Continue passed."));return;
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47GuidanceTest")))
 {
  if(Age>45){Finish(false,TEXT("bounded guidance fixture timeout"));return;}
  if(Stage==0)
  {
   if(Age<3)return;
   if(!Check(M->Flow->bDevRun&&F.CurrentJob(),TEXT("isolated guidance fixture has a real generated work card")))return;
   M->UI->Close(true);F.Director->Stop();auto Job=*F.CurrentJob();Job.CaseLine=Job.CaseTest=-1;Job.bAnomaly=false;Job.bControl=false;Job.ControlAt=0;
   auto Hint=[&](const TCHAR* Place,const TCHAR* Action,const TCHAR* Location){const FString Text=F.JobNextAction(Job);return Check(Text.Contains(TEXT(":"))&&Text.Contains(Place)&&Text.Contains(Action)&&F.JobLocation(Job).Contains(Location),FString(TEXT("explicit guidance fixture / "))+Text);};
   Job.Stage=J::New;if(!Hint(TEXT("TRACKING"),TEXT("POINT THE ARRAY"),TEXT("Tracking")))return;
   Job.Stage=J::Integrating;if(!Hint(TEXT("RECEIVER"),TEXT("KEEP TUNING"),TEXT("Receiver")))return;
   Job.Stage=J::Chart;Job.ChartFeed=FS47FreeformSession::PrinterSeconds;if(!Hint(TEXT("PRINTER"),TEXT("RETAIN"),TEXT("Printer")))return;
   Job.Stage=J::Recorded;if(!Hint(TEXT("OPS"),TEXT("REGISTER"),TEXT("OPS")))return;
   Job.bAnomaly=true;Job.Phenomenon=TEXT("wrong_source");
   if(!Hint(TEXT("TRACKING"),TEXT("MEASURE WEST"),TEXT("Tracking")))return;
   Job.bControl=true;Job.ControlAt=4;
   if(!Hint(TEXT("TRACKING"),TEXT("WAIT FOR AUTOMATIC"),TEXT("Tracking")))return;
   if(!Check(F.JobNextAction(Job).Contains(TEXT("THEN COMPARE AT OPS")),TEXT("automatic adjacent-beam guidance names the next workstation")))return;
   Job.ControlAt=8;Job.bBeamVerified=true;
   if(!Hint(TEXT("OPS"),TEXT("DAILY WORK"),TEXT("OPS")))return;
   Job.Phenomenon=TEXT("time_disagreement");Job.ControlAt=4;
   if(!Hint(TEXT("RECEIVER RACK"),TEXT("THEN COMPARE CLOCK READINGS AT OPS"),TEXT("Receiver rack")))return;
   Job.ControlAt=8;Job.bClockMeasured=true;if(!Hint(TEXT("OPS"),TEXT("PRESS COMPARE AND REGISTER"),TEXT("OPS")))return;
   Job.Phenomenon=TEXT("duplicate_print");Job.ControlAt=4;
   if(!Hint(TEXT("RECEIVER RACK"),TEXT("AUTOMATIC REGISTER CHECK"),TEXT("Receiver rack")))return;
   Job.ControlAt=8;Job.DuplicateFeed=FS47FreeformSession::PrinterSeconds;
   if(!Hint(TEXT("PRINTER"),TEXT("WITHOUT ALTERING THE ORIGINAL"),TEXT("Printer")))return;
   Job.bDuplicateCollected=true;if(!Hint(TEXT("OPS"),TEXT("PRESS COMPARE AND REGISTER"),TEXT("OPS")))return;
   // GAMEPLAY-LOOP-01, RX-ANOMALY-FLOW-20261113: the extra-tick take is retained on the receiver's RECORD tab with its reference, then
   // the reel deck (play, mark, RETAIN), then OPS's one button
   Job.Phenomenon=TEXT("extra_pulse");Job.bControl=false;Job.ControlAt=0;Job.bDuplicateCollected=false;Job.bPrinted=false;
   if(!Hint(TEXT("RECEIVER"),TEXT("RECORD TAB, RETAIN THE TAKE"),TEXT("RECORD tab")))return;
   Job.bPrinted=true;Job.bControl=true;Job.ControlAt=8;
   if(!Hint(TEXT("REEL DECK"),TEXT("PRESS RETAIN"),TEXT("Reel deck")))return;
   Job.bAudioReviewed=true;if(!Hint(TEXT("OPS"),TEXT("CONFIRM THE ANOMALY"),TEXT("OPS")))return;
   Job.Stage=J::Registered;Job.PacketFeed=FS47FreeformSession::PrinterSeconds;if(!Hint(TEXT("PRINTER"),TEXT("COLLECT"),TEXT("Printer")))return;
   Job.Stage=J::Packet;if(!Hint(TEXT("RECORDS ROOM"),TEXT("BINDER"),TEXT("binder")))return;
   Job.Stage=J::Filed;if(!Check(F.JobNextAction(Job).Contains(TEXT("DAILY WORK OR RECORDS")),TEXT("filed work directs to further work or retained archive")))return;
   auto Save=S47J::Read(S47J::Write(F.Save()));auto O=S47J::Arr(Save,TEXT("jobs"))[0]->AsObject();
   S47J::Set(O,TEXT("stage"),int32(J::Recorded));S47J::Set(O,TEXT("anomaly"),true);S47J::Set(O,TEXT("phenomenon"),TEXT("time_disagreement"));S47J::Set(O,TEXT("control"),true);S47J::Set(O,TEXT("controlAt"),8.);S47J::Set(O,TEXT("clockMeasured"),true);S47J::Set(O,TEXT("reviewed"),false);S47J::Set(Save,TEXT("selected"),0);F.Begin(Save);F.Director->Stop();
   GuidanceExpected=F.NextAction();
   if(!Check(GuidanceExpected.StartsWith(TEXT("OPS (corner PC):"))&&GuidanceExpected.Contains(TEXT("PRESS COMPARE AND REGISTER")),TEXT("selected completed clock-control fixture offers a concrete OPS comparison action")))return;
   if(!Restore(TEXT("guidance-clock-comparison")))return;Go(8901,.3);return;
  }
  if(Stage==8901)
  {
   if(!Check(F.CurrentJob()&&F.CurrentJob()->Phenomenon==TEXT("time_disagreement")&&F.CurrentJob()->ControlAt==8&&!F.CurrentJob()->bAudioReviewed&&F.NextAction()==GuidanceExpected,TEXT("disk Continue retains selected step and exact place/action hint without completing its comparison")))return;
   Finish(true,TEXT("Representative production guidance and selected-state disk Continue passed."));return;
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47OpsNavigationTest")))
 {
  if(Age>90){Finish(false,TEXT("bounded OPS navigation timeout"));return;}
  auto Roots=[&](){TArray<TSharedRef<SWidget>> Out;TSet<const SWidget*> Seen;
   if(F.TerminalOnGlass()&&FSlateApplication::IsInitialized())FSlateApplication::Get().ForEachUser([&](FSlateUser& User){TSharedPtr<SWidget> W=User.GetFocusedWidget();if(!W)return;while(auto P=W->GetParentWidget())W=P;if(W->GetTypeAsString().Contains(TEXT("Window"))&&!Seen.Contains(W.Get())){Seen.Add(W.Get());Out.Add(W.ToSharedRef());}},true);return Out;};
  auto Click=[&](const FString& Label){TArray<TSharedRef<SButton>> Buttons;for(const auto& W:Roots())PhotoButtons(W,Label,Buttons);
   if(!Check(Buttons.Num()==1&&Buttons[0]->IsEnabled(),TEXT("unique enabled OPS native button: ")+Label))return false;
#if !UE_BUILD_SHIPPING
   Buttons[0]->SimulateClick();return true;
#else
   Finish(false,TEXT("native OPS navigation requires development build"));return false;
#endif
  };
  TFunction<bool(const TSharedRef<SWidget>&,const FString&)> Contains;
  Contains=[&](const TSharedRef<SWidget>& W,const FString& Text){if(!W->GetVisibility().IsVisible())return false;if(W->GetTypeAsString()==TEXT("STextBlock")&&StaticCastSharedRef<STextBlock>(W)->GetText().ToString().Contains(Text))return true;auto* C=W->GetChildren();for(int32 I=0;C&&I<C->Num();++I)if(Contains(C->GetChildAt(I),Text))return true;return false;};
  auto HasText=[&](const FString& Text){for(const auto& W:Roots())if(Contains(W,Text))return true;return false;};
  auto StillAtOps=[&](){return F.TerminalOnGlass()&&F.ActiveTerminalScreen()==3&&M->Hud->ModalWidget()==OpsModal.Pin()&&M->UI->Modal();};
  // CASES-OPS-20261109: CASE ARCHIVE is RECORDS; FIX-20261110: the film record; D48-20261110: no SERVICE section (the array PC's MAINTENANCE tab owns it), so the sections skip 4
  static const TCHAR* Labels[]={TEXT("DAILY WORK"),TEXT("CASE BOARD"),TEXT("RECORDS"),TEXT("SUPPLIES"),TEXT("PHOTOGRAPHS")};static const int32 Sections[]={1,2,3,5,6};
  if(Stage==0)
  {
   if(Age<3)return;
   if(!Check(M->Flow->bDevRun&&M->World->Area==TEXT("saro")&&F.Jobs().Num()>=2,TEXT("isolated fresh SARO OPS navigation fixture")))return;
   M->UI->Close(true);F.Director->Stop();const FVector Ops=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal")));M->Player->Place(Ops.X,Ops.Z+1.1,0);F.Use(TEXT("opsTerminal"));OpsModal=M->Hud->ModalWidget();OpsNavStep=0;Go(8801,.8);return;
  }
  if(Stage==8801)
  {
   if(!Check(StillAtOps()&&F.TerminalWindowRendered()&&F.OperationsSection()==0&&HasText(TEXT("MORE WORK /")),TEXT("native OPS overview explains more work while rendering on the physical CRT")))return;
   Shot(TEXT("ops-overview"));Go(8802,.3);return;
  }
  if(Stage==8802)
  {
   if(!Click(Labels[OpsNavStep]))return;Go(8803,.3);return;
  }
  if(Stage==8803)
  {
   if(!Check(StillAtOps()&&F.OperationsSection()==Sections[OpsNavStep],FString(TEXT("OPS navigation changes page without closing or replacing the physical screen: "))+Labels[OpsNavStep]))return;
   if(OpsNavStep==0)
   {
    if(!Check(HasText(TEXT("MORE WORK /")),TEXT("daily work explains available and carried-over jobs")))return;
    const FString Id=F.Jobs()[1].Id;if(!Click(Id))return;
    if(!Check(StillAtOps()&&F.CurrentJob()->Id==Id&&F.OperationsSection()==1,TEXT("native daily-work row selects another available job inside OPS")))return;
    Shot(TEXT("ops-daily-work"));Go(8804,.3);return;
   }
   if(OpsNavStep==2)
   {
    if(!Check(HasText(TEXT("NO RETAINED RECORDS YET"))&&HasText(TEXT("INDEXED HERE AS THEY ARE RETAINED")),TEXT("empty archive explains where retained records come from")))return;
    Shot(TEXT("ops-empty-archive"));Go(8804,.3);return;
   }
   if(OpsNavStep==1)
   {
    // D48-20261110: the board without an open case says what opens one, and the nav has no SERVICE
    if(!Check((HasText(TEXT("NO OPEN CASE"))||HasText(TEXT("CASES")))&&!HasText(TEXT("SERVICE")),TEXT("CASE BOARD explains what opens a case, or lists the cases; OPS has no SERVICE section")))return;
    Shot(TEXT("ops-case-board-empty"));Go(8804,.3);return;
   }
   if(OpsNavStep==3)
   {
    // D45-20261110 (Tom: the stores list must be sorted better): the work in hand on top, the depot's parts and cells, then the bands
    if(!Check(HasText(TEXT("FOR THE WORK NOW"))&&HasText(TEXT("DEPOT STOCK"))&&HasText(TEXT("DRY CELLS"))&&HasText(TEXT("DRIVE MOTOR"))&&HasText(TEXT("SPLICE KIT"))
     &&HasText(TEXT("CAN BUY NOW"))&&HasText(TEXT("COMING")),TEXT("SUPPLIES: the work in hand on top, parts and dry cells in stock, the stores list in bands")))return;
    Shot(TEXT("ops-supplies"));Go(8804,.3);return;
   }
   if(OpsNavStep==4)
   {
    if(!Check(HasText(TEXT("FILM RECORD /")),TEXT("PHOTOGRAPHS opens the film record inside OPS")))return;
    Shot(TEXT("ops-photographs"));Go(8804,.3);return;
   }
   Go(8804);return;
  }
  if(Stage==8804)
  {
   if(!Click(TEXT("OVERVIEW")))return;Go(8805,.3);return;
  }
  if(Stage==8805)
  {
   if(!Check(StillAtOps()&&F.OperationsSection()==0,TEXT("OVERVIEW returns home without a physical exit")))return;
   if(++OpsNavStep<5){Go(8802);return;}
   // D48-20261110: the summary that points to the array PC hangs off OVERVIEW (its ARRAY PC / MAINTENANCE key, shown once the first
   // shift is accepted); opened directly here, under OVERVIEW, and it issues nothing itself
   F.OpenServiceGuide();Go(88031,.3);return;
  }
  if(Stage==88031)
  {
   if(!Check(StillAtOps()&&F.OperationsSection()==0&&HasText(TEXT("WORK ORDERS ARE ISSUED AND SIGNED THERE"))&&!HasText(TEXT("ISSUE WORK ORDER")),TEXT("OPS points to the array PC's MAINTENANCE tab and issues nothing itself")))return;
   if(!Click(TEXT("SHOW ON ARRAY (LEFT PC)")))return;Go(88032,.3);return;
  }
  if(Stage==88032)
  {
   if(!Check(StillAtOps()&&F.OperationsSection()==0&&HasText(TEXT("is set to MAINTENANCE"))&&!F.Field->HasArrayFault()&&F.ActiveServiceGuide()!=1,TEXT("SHOW ON ARRAY (LEFT PC) keeps the same OPS screen open and starts no work order")))return;
   // Explicit completed-work/retained-original fixture for the two alternate UI states.
   auto Save=S47J::Read(S47J::Write(F.Save()));auto Jobs=S47J::Arr(Save,TEXT("jobs"));
   for(const auto& V:Jobs)S47J::Set(V->AsObject(),TEXT("stage"),int32(J::Filed));
   S47J::Set(Jobs[0]->AsObject(),TEXT("printed"),true);S47J::Set(Jobs[0]->AsObject(),TEXT("originalPage"),TEXT("Explicit OPS test retained original"));
   M->UI->Close(true);F.Begin(Save);F.Director->Stop();F.Use(TEXT("opsTerminal"));OpsModal=M->Hud->ModalWidget();Go(88051,.6);return;
  }
  if(Stage==88051)
  {
   if(!Check(StillAtOps()&&HasText(TEXT("ALL OBSERVING WORK COMPLETE"))&&HasText(TEXT("REST UNTIL MORNING")),TEXT("explicit completed-work fixture explains how to get the next day's jobs")))return;
   if(!Click(TEXT("RECORDS")))return;Go(88052,.3);return;
  }
  if(Stage==88052&&F.OperationsSection()==3&&!HasText(F.Jobs()[0].Id+TEXT(" / ORIGINAL"))&&!bOriginalsTab)
  {
   // FIX10-2: RECORDS opens on a station file that is due (day 1 has two); the originals are one tab over
   bOriginalsTab=true;{FString Tab;for(int32 N=0;N<40&&Tab.IsEmpty();++N){TArray<TSharedRef<SButton>> Found;const FString Try=FString::Printf(TEXT("ORIGINALS %d"),N);for(const auto& W:Roots())PhotoButtons(W,Try,Found);if(Found.Num()==1)Tab=Try;}if(!Check(!Tab.IsEmpty(),TEXT("the RECORDS tab ORIGINALS n is on the glass")))return;if(!Click(Tab))return;}Go(88052,.3);return; // (the glass tab carries its count)
  }
  if(Stage==88052)
  {
   if(!Check(StillAtOps()&&F.OperationsSection()==3&&!HasText(TEXT("NO RETAINED RECORDS YET"))&&HasText(F.Jobs()[0].Id+TEXT(" / ORIGINAL")),TEXT("retained-original fixture replaces empty archive guidance with the actual indexed job")))return;
   if(!Click(TEXT("OVERVIEW")))return;Go(88053,.3);return;
  }
  if(Stage==88053)
  {
   const auto Modal=M->Hud->ModalWidget();
   if(!Check(Modal&&Modal->GetTypeAsString()==TEXT("SS47ScreenView"),TEXT("physical leave uses the actual screen view controller")))return;
   StaticCastSharedPtr<SS47ScreenView>(Modal)->Leave();Go(8806,1.);return;
  }
  if(Stage==8806)
  {
   if(!Check(!F.TerminalOnGlass()&&!M->UI->Modal()&&F.ActiveTerminalScreen()==-1,TEXT("separate physical leave returns to room and clears OPS modal")))return;
   // FIX-20261110: the array PC has work of its own: the drive check runs every element and says what it heard.
   const FVector Left=S47Three::ToThree(M->Web->PropLocation(TEXT("crtLeft")));M->Player->Place(Left.X,Left.Z+1.1,0);F.Use(TEXT("crtLeft"));Go(8807,1.);return;
  }
  if(Stage==8807&&F.TerminalOnGlass()&&!HasText(TEXT("OFF THE MAIN BEAM"))&&!bStatusTab)
  {
   // D45-11: the array PC reopens on the tab it was left on; the drive check is on STATUS
   bStatusTab=true;if(!Click(TEXT("STATUS")))return;Go(8807,.4);return;
  }
  if(Stage==8807)
  {
   if(!Check(F.TerminalOnGlass()&&F.ActiveTerminalScreen()==0&&HasText(TEXT("OFF THE MAIN BEAM"))&&HasText(TEXT("NOT RUN TODAY"))&&!F.DriveCheckedToday(),TEXT("array PC offers the drive check and the off-beam log")))return;
   Shot(TEXT("array-status"));if(!Click(TEXT("RUN DRIVE CHECK")))return;Go(8808,3.);return;
  }
  if(Stage==8808)
  {
   if(!Check(F.DriveCheckRunning()&&HasText(TEXT("TESTING /")),TEXT("drive check runs on the open array terminal")))return;
   Shot(TEXT("array-drive-check"));Go(8809,7.);return;
  }
  if(Stage==8809)
  {
   if(!Check(F.DriveCheckedToday()&&!F.DriveCheckText().IsEmpty()&&HasText(TEXT("RUN TODAY")),FString(TEXT("drive check reports a result: "))+F.DriveCheckText()))return;
   Shot(TEXT("array-drive-result"));
   Finish(true,TEXT("All OPS pages, job selection, empty archive, service accept/focus, overview return, physical leave and the array drive check passed."));return;
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47ShopBasketTest")))
 {
  if(Age>120){Finish(false,TEXT("bounded store basket test timeout"));return;}
  // VIEW4 private Town. The flicker slot should still inherit the editor's lit tube
  // after each real Continue, including the last one away from the store.
  if((Stage==8705||Stage==87054||Stage==8706||Stage==8708)
     && FParse::Param(FCommandLine::Get(),TEXT("S47StoreTubeContinue")))
  {
   if(M->World->bBusy)return;
   const bool InStore=Stage!=8708;
   for(const TCHAR* Id:{TEXT("gasStation"),TEXT("gasInsideTubes"),TEXT("gasCanopyTubes"),TEXT("gasSignFaces")})
   {
    UStaticMeshComponent* Part=AS47Props::PlacedMesh(Id);
    AActor* RootOwner=IsValid(Part)?Part->GetOwner():nullptr;
    const FName OwnerKey(*(FString(TEXT("S47TownPart.store."))+Id));
    if(!IsValid(RootOwner)||!RootOwner->ActorHasTag(OwnerKey)||RootOwner->GetRootComponent()!=Part
       ||!Part->IsRegistered()||!Part->GetStaticMesh()||RootOwner->IsHidden()==InStore
       ||!RootOwner->GetActorEnableCollision()||Part->GetCollisionEnabled()!=ECollisionEnabled::QueryOnly)
    {Finish(false,FString::Printf(TEXT("lost station binding after Continue: %s"),Id));return;}
    if(FCString::Strcmp(Id,TEXT("gasInsideTubes"))==0)
    {
     const auto* Tube=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(2));
     if(Part->GetMaterialIndex(TEXT("M_InTubeFlicker"))!=2||!IsValid(Tube)
        ||GetPathNameSafe(Tube->Parent.Get())!=TEXT("/Game/Free/Town/gas_station/Materials/M_InTube.M_InTube"))
     {Finish(false,TEXT("edited flicker slot lost its lit parent on Continue"));return;}
    }
   }
   UE_LOG(LogTemp,Display,TEXT("S47 store restored stage%d roots=4 flickerParent=M_InTube"),Stage);
  }
  // -S47StoreCollisionCheck extends the basket route in the migrated town with the default lift variants.
  auto StoreCollision=[&](bool InTown)
  {
   if(!FParse::Param(FCommandLine::Get(),TEXT("S47StoreCollisionCheck")))return true;
   const TCHAR* Area=InTown?TEXT("diner"):TEXT("saro");
   if(!Check(M->Web&&M->Web->AreaName()==Area,FString::Printf(TEXT("store collision fixture reached %s"),Area)))return false;
   UStaticMeshComponent* Station=nullptr;
   for(const TCHAR* Id:{TEXT("gasStation"),TEXT("gasInsideTubes"),TEXT("gasCanopyTubes"),TEXT("gasSignFaces")})
   {
    UStaticMeshComponent* C=AS47Props::PlacedMesh(Id);
    AActor* Owner=IsValid(C)?C->GetOwner():nullptr;
    const FName Tag(*(FString(TEXT("S47TownPart.store."))+Id));
    if(!Check(IsValid(Owner)&&Owner->ActorHasTag(Tag)&&Owner->GetRootComponent()==C&&C->IsRegistered()&&C->GetStaticMesh()
       &&Owner->IsHidden()==!InTown&&Owner->GetActorEnableCollision()&&C->GetCollisionEnabled()==ECollisionEnabled::QueryOnly,
       FString::Printf(TEXT("%s streamed root, area visibility and effective query collision in %s"),Id,Area)))return false;
    if(FCString::Strcmp(Id,TEXT("gasStation"))==0)Station=C;
   }
   const bool bTrimmed=S47OneStation::FreeformTripo();
   if(!Check(Station&&Station->GetStaticMesh()->GetName().Contains(TEXT("_NoRegularPump"))==bTrimmed&&F.Field->TripoPumpLoaded()==bTrimmed,
     FString::Printf(TEXT("REGULAR pump matches the selected station variant in %s (mesh %s, separate pump %d)"),Area,
       *GetNameSafe(Station?Station->GetStaticMesh():nullptr),int32(F.Field->TripoPumpLoaded()))))return false;
   // Freeform opens the rear rooms on the first town tick. Begin() in the stock fixture
   // closes them again just before the second return to SARO.
   if(Stage==0||Stage==87083)
   {
    const TCHAR* Plain=bTrimmed?TEXT("SM_CalicheStation_NoRegularPump"):TEXT("gas_station_Station");
    return Check(Station&&!Station->IsVisible()&&Station->GetStaticMesh()->GetName()==Plain
       &&Station->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block,TEXT("plain station hidden in SARO with query collision"));
   }
   using S47CalicheLift::EObject;
   if(!Check(Station&&Station->GetStaticMesh()->GetName().EndsWith(TEXT("_Lift"))&&Station->IsVisible()==InTown
      &&S47CalicheLift::Shows(EObject::Counter)&&S47CalicheLift::Shows(EObject::Canopy),TEXT("station visibility and lifted counter and canopy")))return false;
   TArray<UStaticMeshComponent*> Parts;
   Station->GetOwner()->GetComponents<UStaticMeshComponent>(Parts);
   int32 Counters=0,Columns=0;
   for(UStaticMeshComponent* Part:Parts)
   {
    if(!IsValid(Part)||!Part->GetStaticMesh())continue;
    const FString Mesh=Part->GetStaticMesh()->GetName();
    const bool Counter=Mesh==TEXT("SM_CalicheOld_Counter");
    if(!Counter&&Mesh!=TEXT("SM_CalicheLift_CanopyColumn"))continue;
    if(!Check(Part->IsRegistered()&&Part->GetCollisionEnabled()==ECollisionEnabled::QueryOnly
       &&Part->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block&&bool(Part->bHiddenInGame)==Counter,
       FString::Printf(TEXT("%s effective visibility collision and variant state in %s"),*Mesh,Area)))return false;
    if(Counter){++Counters;continue;}
    // Probe each column's own UCX above the pump. The old canopy still collides in the same space.
    const FVector ColumnCenter=Part->GetComponentLocation()+FVector(0,0,270),Offset(95,0,0);
    // UE 5.8 LineTrace_Geom uses BuildOverlapAll. Check geometry on the component, blocking on the actual visibility channel.
    FCollisionQueryParams Probe(TEXT("S47StoreColumn"),false);
    FHitResult ShapeHit,BlockHit;
    const bool bShape=Part->LineTraceComponent(ShapeHit,ColumnCenter-Offset,ColumnCenter+Offset,Probe);
    for(UStaticMeshComponent* Other:Parts)
     if(IsValid(Other)&&Other->GetStaticMesh()&&Other->GetStaticMesh()->GetName()==TEXT("SM_CalicheOld_Canopy"))Probe.AddIgnoredComponent(Other);
    const bool bBlocks=Part->GetWorld()->LineTraceSingleByChannel(BlockHit,ColumnCenter-Offset,ColumnCenter+Offset,ECC_Visibility,Probe);
    if(!Check(bShape&&bBlocks&&BlockHit.bBlockingHit&&BlockHit.GetComponent()==Part&&FMath::Abs(ShapeHit.Distance-BlockHit.Distance)<1.f,
       FString::Printf(TEXT("canopy column UCX blocks a probe in %s (geometry %d at %.1f, visibility %s at %.1f, expected %s)"),
        Area,int32(bShape),ShapeHit.Distance,*GetNameSafe(BlockHit.GetComponent()),BlockHit.Distance,*Part->GetName())))return false;
    ++Columns;
   }
   return Check(Counters==1&&Columns==2,FString::Printf(TEXT("store collision in %s found %d old counter and %d lifted columns"),Area,Counters,Columns));
  };
  auto Contents=[&](){const auto& C=F.Field->ParcelContents();return C.Num()==2&&C.FindRef(TEXT("fuse"))==2&&C.FindRef(TEXT("relay"))==1;};
  auto StockUnchanged=[&](){return F.InventoryCount(TEXT("fuse"))==ShopFuses&&F.InventoryCount(TEXT("relay"))==ShopRelays;};
  auto Place=[&](const FVector& P){M->Player->Place(P.X,P.Z,0);};
  auto Aim=[&](const FVector& Target){const FVector Eye(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);const FVector D=Target-Eye;M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());};
  auto StandAtParcel=[&](){Place(FVector(S47OneStation::Wants(S47OneStation::EPart::Fixtures)?7981.0:7981.8,0,2068.8));};
  auto PickSupply=[&](const FString& Supply) {
   M->UI->Close(true);
   const FString Id=TEXT("ff:shelf:")+Supply;
   const FVector Shelf=F.Field->InteractionPoint(Id);
   Place(Shelf-FVector(0,0,1));
   const auto& Player=*M->Player;
   const FVector Eye=S47Three::ToUE(Player.Pos.X,Player.FloorY+Player.Eye,Player.Pos.Z);
   const FString Hit=M->Inter->Pick(Eye,(S47Three::ToUE(Shelf)-Eye).GetSafeNormal());
   if(!Check(Hit==Id,FString::Printf(TEXT("native ray reaches the actual shelf package %s (hit %s)"),*Supply,*Hit)))return false;
   const int32 Before=F.Budget();
   const bool Picked=F.Field->Use(Hit);
   Place(FVector(7981.8,0,2068.8));
   return Check(Picked&&F.Budget()==Before,TEXT("the shelf use picks a package without debiting your cash"));
  };
  if(Stage==0)
  {
   if(Age<3)return;
   if(F.Budget()<70)F.Earn(70-F.Budget()); // ECON-R3-20261117: a new game starts with $60; the fixture's two baskets ($35, then $30) want $70
   if(!Check(M->Flow->bDevRun&&F.Field&&F.Field->ParcelStage()==0&&F.Budget()>=35,TEXT("isolated store fixture starts with funds and no parcel")))return;
   M->UI->Close(true);F.Director->Stop();const double Hour=FMath::Fmod(F.Clock(),86400.);
   if(!Check(F.TestAdvance(FMath::Fmod(10*3600.-Hour+86400.,86400.)),TEXT("store fixture advances real clock to trading hours")))return;
   if(!StoreCollision(false))return;
   ShopCash=F.Budget();ShopFuses=F.InventoryCount(TEXT("fuse"));ShopRelays=F.InventoryCount(TEXT("relay"));ShopDelivered=F.Field->DeliveredParcels();ShopCargo=F.Field->CargoDeliveries();
   M->World->PlaceTruck(TEXT("diner"));M->World->Enter(TEXT("diner"));Go(8701,.4);return;
  }
  if(Stage==8701)
  {
   if(M->World->bBusy)return;
   // The shared till moved the supply card west to 7981.135. Stand east of the frontage and clear of the ice box.
   Place(FVector(7983.48,0,2070.25));Go(87011,.3);return;
  }
  if(Stage==87011)
  {
   if(!StoreCollision(true))return;
   const FVector Counter=F.Field->InteractionPoint(TEXT("ff:shop"));
   const double RangeToCounter=FVector2D(M->Player->Pos.X-Counter.X,M->Player->Pos.Z-Counter.Z).Size();
   if(!Check(M->Player->Pos.X>7983.14&&RangeToCounter<2.4&&FMath::Abs(M->Player->FloorY-Counter.Y)<3.,
     FString::Printf(TEXT("outside-wall rejection fixture is within ordinary counter distance and height range (x %.3f z %.3f distance %.3f floor %.3f)"),M->Player->Pos.X,M->Player->Pos.Z,RangeToCounter,M->Player->FloorY)))return;
   F.Field->OpenShop();
   if(!Check(!M->UI->Modal(),TEXT("counter menu cannot open through the east wall")))return;
   if(!Check(!F.Field->Purchase(TEXT("fuse"))&&F.Budget()==ShopCash&&F.Field->ParcelStage()==0,TEXT("ordinary purchase is rejected outside the shop wall even within counter range")))return;
   Place(FVector(7983.75,0,2067.2005));if(!AS47Props::IsDoorOpen(TEXT("gasDoor")))M->Inter->UseId(TEXT("town:gasDoor"));Go(87012,.6);return;
  }
  if(Stage==87012)
  {
   const UStaticMesh* Station=nullptr;
   for(int32 I=0;const auto* Node=M->Web->Node(I);++I)
    if(Node->Name==TEXT("prop:gasStation"))
    {
     if(const auto* Mesh=Cast<UStaticMeshComponent>(Node->Comp.Get()))Station=Mesh->GetStaticMesh();
     break;
    }
   // ONE-STATION-20261208 (s47.look.GasModels.RegularPump): the Tripo pump on the trimmed station, or (1, the default) the station's own
   // modelled REGULAR pump on the rear build every mode opens
   const bool bTripo=S47OneStation::FreeformTripo();
   if(!Check(Station && S47CalicheLift::IsStationNamed(Station->GetName(),bTripo?TEXT("SM_CalicheBackyard_NoRegularPump"):TEXT("SM_CalicheBackyard")) && F.Field->TripoPumpLoaded()==bTripo, // (MODEL-LIFT: or its stripped _Lift variant)
       bTripo?TEXT("SARO visits the same Caliche rear-build mesh with its regular pump"):TEXT("SARO visits the same Caliche rear-build mesh with the modelled REGULAR pump of every mode")))return;
   FVector Stand,Target;
   FS47MidnightBackrooms::Anchor(TEXT("BackCustomerEntry"),Stand,Target);
   Place(Stand);Aim(Target);Go(87014,.4);return;
  }
  if(Stage==87014)
  {
   const FString Door=TEXT("ff:caliche-rear");
   // BACKROOMS-3A: Freeform's Caliche rear is dressed as the Night Shift's (Tom 8 Dec: one look in every mode), its walk points clear
   {
    TArray<FString> Lines;
    const FS47MidnightBackrooms* Rooms=F.Field->CalicheRooms();
    const bool bDressed=Rooms && Rooms->DressCheck(TEXT("Freeform"),Lines);
    for(const FString& L:Lines)UE_LOG(LogTemp,Display,TEXT("S47: %s"),*L);
    if(!Check(bDressed,TEXT("SARO's Caliche rear rooms carry the 3A dressing and emergency lamps, walk points clear")))return;
   }
   if(!Check(F.Field->Label(Door)==TEXT("Open restroom hall door") && F.Field->Use(Door) &&
       F.Field->Label(Door)==TEXT("Close restroom hall door"),TEXT("SARO can open the shared interior restroom entrance")))return;
   Shot(TEXT("saro-caliche-restroom-hall"));Go(87015,.4);return;
  }
  if(Stage==87015)
  {
   F.Field->Use(TEXT("ff:caliche-rear"));
   Place(FVector(7981.8,0,2068.8));Go(87013,.3);return;
  }
  if(Stage==87013)
  {
   const FVector Counter=F.Field->InteractionPoint(TEXT("ff:shop"));Aim(Counter);
   if(!Check(FMath::Abs(M->Player->FloorY-5.446)<.3,TEXT("store fixture stands on the actual interior floor before opening counter")))return;
   Go(8702,.3);return;
  }
  if(Stage==8702)
  {
   Shot(TEXT("shop-interior-counter"));Go(8703,.3);return;
  }
  if(Stage==8703)
  {
   if(!Check(M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE())==TEXT("ff:shop")&&bool(M->Player->OnUse),TEXT("native interaction ray reaches the supply counter inside the store")))return;
   M->Player->OnUse(TEXT("ff:shop"));
   if(!Check(M->UI->Modal(),TEXT("physical interior counter opens native shop menu")))return;
   if(!Check(!F.Field->Purchase(TEXT("fuse"))&&F.Budget()==ShopCash,TEXT("unpicked supplies cannot be bought at the counter")))return;
   ShopClick=0;Go(8704,.2);return;
  }
  if(Stage==8704)
  {
   if(ShopClick<2&&!PickSupply(ShopClick==1?TEXT("relay"):TEXT("fuse")))return;
   Go(87040,.2);return;
  }
  if(Stage==87040)
  {
   // Pick two fuse packs before either is paid for. The first receipt must not consume the second.
   if(ShopClick==0&&!PickSupply(TEXT("fuse")))return;
   F.Field->OpenShop();Go(870400,.2);return;
  }
  if(Stage==870400)
  {
   const FString Label=ShopClick==1?TEXT("drive relay / $25"):TEXT("control fuse / $5");
   TArray<TSharedRef<SButton>> Buttons;const auto Modal=M->Hud?M->Hud->ModalWidget():nullptr;if(Modal)PhotoButtons(Modal.ToSharedRef(),Label,Buttons);
   if(!Check(Buttons.Num()==1&&Buttons[0]->IsEnabled(),TEXT("enabled native purchase button: ")+Label))return;
#if !UE_BUILD_SHIPPING
   Buttons[0]->SimulateClick();
#else
   Finish(false,TEXT("native basket menu test requires development build"));return;
#endif
   ++ShopClick;const int32 Spent=ShopClick==1?5:ShopClick==2?30:35;
   if(!Check(M->UI->Modal()&&F.Budget()==ShopCash-Spent&&StockUnchanged()&&F.Field->ParcelStage()==1,TEXT("each purchase refreshes the open menu, charges exact price and keeps goods out of SARO stock")))return;
   if(ShopClick<3){Go(8704,.2);return;}
   if(!Check(Contents(),TEXT("one paid shop parcel contains two fuses and one relay")))return;
   Go(87041,.3);return;
  }
  if(Stage==87041)
  {
   Shot(TEXT("shop-three-items-menu"));Go(87042,.3);return;
  }
  if(Stage==87042)
  {
   M->UI->Close(true);if(!Restore(TEXT("shop-paid-before-pickup")))return;Go(8705,.4);return;
  }
  if(Stage==8705)
  {
   if(M->World->bBusy)return;
   if(!Check(F.Field->ParcelStage()==1&&Contents()&&StockUnchanged()&&F.Budget()==ShopCash-35&&F.Field->DeliveredParcels()==ShopDelivered&&F.Field->CargoDeliveries()==ShopCargo,TEXT("disk Continue before pickup retains the complete paid counter basket without charge, stock or delivery credit")))return;
   F.Director->Stop();M->UI->Close(true);const FVector Parcel=F.Field->InteractionPoint(TEXT("ff:parcel"));StandAtParcel(); /* ONE-STATION: within reach of the parcel on the long run */Aim(Parcel);Go(87051,.3);return;
  }
  if(Stage==87051)
  {
   if(!Check(M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE())==TEXT("ff:parcel"),TEXT("native interaction ray reaches the paid counter parcel")))return;
   M->Player->OnUse(TEXT("ff:parcel"));
   if(!Check(F.Field->ParcelStage()==2&&Contents()&&!F.Field->Purchase(TEXT("fuse"))&&F.Budget()==ShopCash-35,TEXT("pickup carries the complete paid basket and locks further remote purchases")))return;
   // TestMove.Y=-1 walks forward. Turn away from the shared till first, into the clear entry aisle.
   M->Player->Yaw=0.;M->Player->Pitch=-.08;
   Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("startX"),M->Player->Pos.X);S47J::Set(Snapshot,TEXT("startZ"),M->Player->Pos.Z);
   M->Player->TestMove=FVector2D(0,-1);Go(87052,.6);return;
  }
  if(Stage==87052)
  {
   M->Player->TestMove.Reset();
   const FVector2D Before(S47J::Num(Snapshot,TEXT("startX")),S47J::Num(Snapshot,TEXT("startZ")));
   if(!Check(FVector2D(M->Player->Pos.X-Before.X,M->Player->Pos.Z-Before.Y).Size()>.15&&M->Player->Pos.Z<Before.Y-.15,
     FString::Printf(TEXT("actual Walker movement transports the paid basket away from the counter (%.3f %.3f to %.3f %.3f)"),Before.X,Before.Y,M->Player->Pos.X,M->Player->Pos.Z)))return;
   if(!Check(F.Field->DropParcel(true)&&F.Field->ParcelStage()==4&&Contents()&&StockUnchanged()&&F.Budget()==ShopCash-35,TEXT("production drop releases the paid basket without inventory or money mutation")))return;
   Go(87053,2.5);return;
  }
  if(Stage==87053)
  {
   if(!Check(F.Field->ParcelStage()==4&&F.Field->ParcelSimulating()&&F.Field->ParcelImpactCount()>0,TEXT("dropped paid basket has actual native physics and a physical ground contact")))return;
   Snapshot=S47J::Read(S47J::Write(F.Field->Save()));
   if(!Restore(TEXT("shop-dropped-paid-basket")))return;Go(87054,.4);return;
  }
  if(Stage==87054)
  {
   if(M->World->bBusy)return;
   const auto Position=S47J::Nums(S47J::Obj(Snapshot,TEXT("carry")),TEXT("position"));
   if(!Check(Position.Num()==3&&F.Field->ParcelStage()==4&&F.Field->ParcelPosition().Equals(FVector(Position[0],Position[1],Position[2]),.15)&&Contents()&&StockUnchanged()&&F.Budget()==ShopCash-35&&F.Field->DeliveredParcels()==ShopDelivered&&F.Field->CargoDeliveries()==ShopCargo,TEXT("disk Continue preserves the grounded paid basket pose, contents and budget without moving it back to the counter or crediting delivery")))return;
   F.Director->Stop();Aim(F.Field->InteractionPoint(TEXT("ff:parcel")));Go(87055,.3);return;
  }
  if(Stage==87055)
  {
   if(!Check(M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE())==TEXT("ff:parcel")&&bool(M->Player->OnUse),TEXT("actual interaction ray reaches the restored dropped basket")))return;
   M->Player->OnUse(TEXT("ff:parcel"));
   if(!Check(F.Field->ParcelStage()==2&&Contents()&&StockUnchanged()&&F.Budget()==ShopCash-35,TEXT("physical re-pickup returns the same paid contents to hand without recharging or crediting stock")))return;
   const FVector Cargo=F.Field->InteractionPoint(TEXT("ff:cargo"));Place(Cargo+FVector(1.4,0,0));F.Field->Use(TEXT("ff:cargo"));
   if(!Check(F.Field->ParcelStage()==3&&Contents()&&StockUnchanged(),TEXT("actual cargo callback loads the entire parcel without crediting stock")))return;
   if(!Restore(TEXT("shop-loaded-basket")))return;Go(8706,.4);return;
  }
  if(Stage==8706)
  {
   if(!Check(F.Field->ParcelStage()==3&&Contents()&&StockUnchanged()&&F.Budget()==ShopCash-35,TEXT("disk Continue retains paid quantities, loaded cargo and exact budget")))return;
   F.Director->Stop();M->World->Enter(TEXT("saro"));Go(8707,.4);return;
  }
  if(Stage==8707)
  {
   if(M->World->bBusy)return;
   if(!StoreCollision(false))return;
   M->World->PlaceTruck(TEXT("saro"));const FVector Cargo=F.Field->InteractionPoint(TEXT("ff:cargo"));Place(Cargo+FVector(1.4,0,0));F.Field->Use(TEXT("ff:cargo"));
   // Critic 12 Nov: the loaded rack opens its panel; unloading is its button.
   if(!Check(F.Field->ParcelStage()==3&&M->UI->Modal(),TEXT("the loaded rack opens its panel and keeps the parcel until its unload button")))return;
   F.Field->UnloadFromRack();M->UI->Close(true);
   if(!Check(F.Field->ParcelStage()==2&&Contents()&&StockUnchanged(),TEXT("physical unloading keeps the same basket in hand before receiving")))return;
   const FVector Receiving=F.Field->InteractionPoint(TEXT("ff:delivery"));Place(Receiving+FVector(0,0,1.5));F.Field->Use(TEXT("ff:delivery"));
   if(!Check(F.Field->ParcelStage()==0&&F.Field->ParcelContents().IsEmpty()&&F.InventoryCount(TEXT("fuse"))==ShopFuses+2&&F.InventoryCount(TEXT("relay"))==ShopRelays+1&&F.Field->DeliveredParcels()==ShopDelivered+1&&F.Field->CargoDeliveries()==ShopCargo+1&&F.Budget()==ShopCash-35,TEXT("one garage delivery credits exact basket contents and one cargo transaction")))return;
   F.Field->Use(TEXT("ff:delivery"));M->UI->Close(true);
   if(!Check(F.InventoryCount(TEXT("fuse"))==ShopFuses+2&&F.InventoryCount(TEXT("relay"))==ShopRelays+1&&F.Field->DeliveredParcels()==ShopDelivered+1,TEXT("repeated receiving cannot duplicate basket stock or delivery credit")))return;
   if(!Restore(TEXT("shop-delivered-basket")))return;Go(8708,.3);return;
  }
  if(Stage==8708)
  {
   if(!Check(F.Field->ParcelStage()==0&&F.Field->ParcelContents().IsEmpty()&&F.InventoryCount(TEXT("fuse"))==ShopFuses+2&&F.InventoryCount(TEXT("relay"))==ShopRelays+1&&F.Budget()==ShopCash-35,TEXT("delivered disk Continue retains stock once with no paid parcel remaining")))return;
   const auto Legacy=S47J::Read(S47J::Write(F.Field->Save()));Legacy->RemoveField(TEXT("contents"));S47J::Set(Legacy,TEXT("item"),TEXT("fuse"));S47J::Set(Legacy,TEXT("payload"),1);F.Field->Begin(Legacy);
   if(!Check(F.Field->ParcelStage()==1&&F.Field->ParcelItem()==TEXT("fuse")&&F.Field->ParcelContents().Num()==1&&F.Field->ParcelContents().FindRef(TEXT("fuse"))==1&&F.InventoryCount(TEXT("fuse"))==ShopFuses+2&&F.Budget()==ShopCash-35,TEXT("explicit legacy singleton fixture becomes one paid fuse without charging or delivering it again")))return;
   // Isolated boundary fixture: replace the completed journey's stock/legacy parcel.
   Snapshot=S47J::Read(S47J::Write(F.Field->Save()));S47J::Set(Snapshot,TEXT("payload"),0);S47J::Set(Snapshot,TEXT("item"),TEXT(""));S47J::Set(Snapshot,TEXT("contents"),S47J::New());
   S47J::Set(S47J::Obj(Snapshot,TEXT("stock")),TEXT("fuse"),98);F.Field->Begin(Snapshot);
   F.Director->Stop();M->World->Enter(TEXT("diner"));Go(87081,.4);return;
  }
  if(Stage==87081)
  {
   if(M->World->bBusy)return;Place(FVector(7981.8,0,2068.8));Go(87082,.3);return;
  }
  if(Stage==87082)
  {
   if(!StoreCollision(true))return;
   ShopCash=F.Budget();ShopRelays=F.InventoryCount(TEXT("relay"));
   if(!PickSupply(TEXT("fuse")))return;
   if(!Check(F.Field->Purchase(TEXT("fuse"))&&F.InventoryCount(TEXT("fuse"))==98&&F.Field->ParcelContents().FindRef(TEXT("fuse"))==1&&F.Budget()==ShopCash-5,TEXT("explicit stock-98 fixture buys one paid fuse up to combined cap99")))return;
   if(!PickSupply(TEXT("fuse")))return;
   if(!Check(!F.Field->Purchase(TEXT("fuse"))&&F.Budget()==ShopCash-5&&F.Field->ParcelContents().FindRef(TEXT("fuse"))==1&&F.InventoryCount(TEXT("fuse"))==98,TEXT("purchase above combined cap99 is rejected without charge or content change")))return;
   if(!PickSupply(TEXT("relay")))return;
   if(!Check(F.Field->Purchase(TEXT("relay"))&&F.Budget()==ShopCash-30,TEXT("second supply remains purchasable when only fuse reaches cap")))return;
   // The shared till puts the parcel on the long run, outside the 2.8 m pickup radius of the shelf fixture.
   StandAtParcel();
   const FVector AtParcel=F.Field->InteractionPoint(TEXT("ff:parcel"));
   if(!Check(FVector2D(M->Player->Pos.X-AtParcel.X,M->Player->Pos.Z-AtParcel.Z).Size()<=2.8,
     TEXT("boundary fixture is within actual parcel reach")))return;
   F.Field->Use(TEXT("ff:parcel"));if(!Check(F.Field->ParcelStage()==2,TEXT("boundary fixture picks up its paid two-item parcel")))return;
   // Simulate an independent stock increase after purchase, retaining paid contents.
   Snapshot=S47J::Read(S47J::Write(F.Field->Save()));S47J::Set(S47J::Obj(Snapshot,TEXT("stock")),TEXT("fuse"),99);F.Field->Begin(Snapshot);
   ShopDelivered=F.Field->DeliveredParcels();ShopCargo=F.Field->CargoDeliveries();WorkBudget=F.Field->ServiceSupplyDeliveries();
   M->World->Enter(TEXT("saro"));Go(87083,.4);return;
  }
  if(Stage==87083)
  {
   if(M->World->bBusy)return;
   if(!StoreCollision(false))return;
   const FVector Receiving=F.Field->InteractionPoint(TEXT("ff:delivery"));Place(Receiving+FVector(0,0,1.5));F.Field->Use(TEXT("ff:delivery"));
   const auto& C=F.Field->ParcelContents();
   if(!Check(F.Field->ParcelStage()==2&&C.Num()==2&&C.FindRef(TEXT("fuse"))==1&&C.FindRef(TEXT("relay"))==1&&F.InventoryCount(TEXT("fuse"))==99&&F.InventoryCount(TEXT("relay"))==ShopRelays&&F.Budget()==ShopCash-30&&F.Field->DeliveredParcels()==ShopDelivered&&F.Field->CargoDeliveries()==ShopCargo&&F.Field->ServiceSupplyDeliveries()==WorkBudget,TEXT("one full stock item blocks the entire delivery without partial credit, parcel loss, charge or counters")))return;
   if(!Check(F.Field->Consume(TEXT("fuse")),TEXT("explicit boundary fixture frees one stock slot")))return;
   F.Field->Use(TEXT("ff:delivery"));
   if(!Check(F.Field->ParcelStage()==0&&F.Field->ParcelContents().IsEmpty()&&F.InventoryCount(TEXT("fuse"))==99&&F.InventoryCount(TEXT("relay"))==ShopRelays+1&&F.Budget()==ShopCash-30&&F.Field->DeliveredParcels()==ShopDelivered+1,TEXT("same blocked paid parcel delivers atomically once capacity is available")))return;
   Finish(true,TEXT("Store basket, Continue, legacy singleton, stock cap and atomic blocked delivery passed."));return;
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47CameraPickupTest")))
 {
  if(Age>90){Finish(false,TEXT("bounded physical camera test timeout"));return;}
  const bool bBenchEdit=FParse::Param(FCommandLine::Get(),TEXT("S47CameraBenchEdit"));
  const FVector ExpectedPickup(18.55,.89,bBenchEdit?-1.72:-1.9);
  FS47PhotoLab* C1=M->PhotoLab.Get(); // the camera in hand (was chapter one)
  if(!C1||!M->FieldCamera||!M->Night||!M->Night->Album){Check(false,TEXT("production camera and album controllers available"));return;}
  if(Stage==0)
  {
   if(Age<3)return;
   M->UI->Close(true);F.Director->Stop();const auto Camera=M->Web->Obj(TEXT("room.fieldCamera"));
   if(!Check(!M->FieldCamera->bHave&&Camera&&Camera.WorldPosition().Equals(ExpectedPickup,.001)&&!M->Inter->LabelOf(TEXT("fieldCamera")).IsEmpty(),TEXT("fresh Freeform has an unowned, labelled camera on the physical photolab archive bench")))return;
   C1->Toggle();if(!Check(!M->FieldCamera->bRaised,TEXT("camera toggle cannot bypass physical collection")))return;
   Snapshot=S47J::Read(S47J::Write(M->Flow->GameState()));
   if(!Restore(TEXT("camera-unowned")))return;Go(8601,.3);return;
  }
  if(Stage==8601)
  {
   if(!Check(!M->FieldCamera->bHave&&!S47J::Bool(M->Flow->GameState(),TEXT("freeformCameraOwned")),TEXT("disk Continue preserves explicit unowned camera")))return;
   M->UI->Close(true);F.Director->Stop();const auto* It=M->Inter->Get(TEXT("fieldCamera"));
   if(!Check(It&&It->Object,TEXT("physical camera has the production registered interaction object")))return;
   if(bBenchEdit)
   {
    const FBox PickupBounds=It->Object.WorldBox();
    if(!Check(It->Object==M->Web->Obj(TEXT("room.fieldCamera"))&&It->Object.Shown()
      &&It->Object.WorldPosition().Equals(ExpectedPickup,.001)&&PickupBounds.IsValid
      &&PickupBounds.GetCenter().Equals(ExpectedPickup+FVector(0,.06,0),.002)
      &&PickupBounds.GetExtent().Equals(FVector(.218,.10,.218),.002),
      TEXT("Continue kept the moved camera and interaction bounds on the dry bench")))return;
   }
   const FVector Target=It->Object.WorldBox().GetCenter();M->Player->Place(17.25,-1.9,0);
   const FVector D=Target-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
   Go(8602,.3);return;
  }
  if(Stage==8602)
  {
   const auto Camera=M->Web->Obj(TEXT("room.fieldCamera"));
   UE_LOG(LogTemp,Display,TEXT("S47 camera ray: picked=%s eye=%s target=%s box=%s visible=%d"),*M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE()),*S47Three::ToThree(M->Player->EyeUE()).ToString(),*Camera.WorldPosition().ToString(),*Camera.WorldBox().ToString(),Camera.Visible());
   Shot(TEXT("camera-before-pickup"));Go(86021,.3);return;
  }
  if(Stage==86021)
  {
   const FString Picked=M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE());
   if(!Check(Picked==TEXT("fieldCamera")&&!M->Inter->LabelOf(Picked).IsEmpty()&&bool(M->Player->OnUse),TEXT("actual native ray selects the labelled photolab camera at pickup range")))return;
   Go(8603);return;
  }
  if(Stage==8603)
  {
   M->Player->OnUse(TEXT("fieldCamera"));
   if(!Check(M->FieldCamera->bHave&&M->Inter->LabelOf(TEXT("fieldCamera")).IsEmpty()&&M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE())!=TEXT("fieldCamera"),TEXT("production use collects camera once and removes its pickup prompt/ray target")))return;
   Shot(TEXT("camera-after-pickup"));Go(8604,.3);return;
  }
  if(Stage==8604)
  {
   M->UI->Close(true);C1->Toggle();
   if(!Check(M->FieldCamera->bRaised,TEXT("owned camera raises through production toggle route")))return;
   CameraShots=M->Night->Album->Shots().Num();CameraFilm=M->Night->Album->Left();C1->Shutter();
   if(!Check(M->Night->Album->Shots().Num()==CameraShots+1&&M->Night->Album->Left()==CameraFilm-1,TEXT("production shutter captures one native exposure and consumes one film frame")))return;
   const auto& Photo=M->Night->Album->Shots().Last();RetainedPhotoId=Photo.Id;RetainedPhotoUrl=Photo.Url;
   if(!Check(!Photo.bUnavailable&&!Photo.Url.IsEmpty()&&!Photo.IsDeveloped(),TEXT("new exposure retains native image and remains undeveloped")))return;
   M->FieldCamera->Raise(false);M->UI->Close(true);if(!Restore(TEXT("camera-owned")))return;Go(8605,.3);return;
  }
  if(Stage==8605)
  {
   const auto* Photo=M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& P){return P.Id==RetainedPhotoId;});
   if(!Check(M->FieldCamera->bHave&&S47J::Bool(M->Flow->GameState(),TEXT("freeformCameraOwned"))&&M->Inter->LabelOf(TEXT("fieldCamera")).IsEmpty()&&Photo&&Photo->Url==RetainedPhotoUrl&&M->Night->Album->Left()==CameraFilm-1,TEXT("owned disk Continue retains camera, exact exposure and film without duplicate pickup")))return;
   auto Legacy=S47J::Read(S47J::Write(Snapshot));Legacy->RemoveField(TEXT("freeformCameraOwned"));US47Flow::FStart Start;Start.bDev=true;Start.State=Legacy;M->Flow->StartGame(Start);Go(8606,.3);return;
  }
  if(Stage==8606)
  {
   if(!Check(M->FieldCamera->bHave&&S47J::Bool(M->Flow->GameState(),TEXT("freeformCameraOwned")),TEXT("explicit legacy Freeform fixture missing ownership field preserves formerly auto-granted camera")))return;
   Finish(true,TEXT("Physical camera pickup, shutter, ownership Continue and legacy migration passed."));return;
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47PrinterLegacyQueueTest")))
 {
  if(Age>60){Finish(false,TEXT("bounded legacy printer queue timeout"));return;}
  auto Original=[&]()->const FS47Doc* {return M->Story->Docs().FindByPredicate([&](const FS47Doc& D){return D.Id==PrinterId+TEXT("-original");});};
  if(Stage==0)
  {
   if(Age<3)return;
   if(!Check(M->Flow->bDevRun&&F.Jobs().Num()>=2&&M->World->Area==TEXT("saro"),TEXT("legacy queue uses explicit isolated SARO fixture")))return;
   M->UI->Close(true);auto Save=S47J::Read(S47J::Write(F.Save()));auto Jobs=S47J::Arr(Save,TEXT("jobs"));
   for(int32 I=0;I<Jobs.Num();++I){auto O=Jobs[I]->AsObject();S47J::Set(O,TEXT("stage"),int32(J::New));S47J::Set(O,TEXT("control"),false);S47J::Set(O,TEXT("anomaly"),false);}
   auto Old=Jobs[0]->AsObject();PrinterId=S47J::Str(Old,TEXT("id"));
   S47J::Set(Old,TEXT("stage"),int32(J::Recorded));S47J::Set(Old,TEXT("phenomenon"),TEXT("duplicate_print"));S47J::Set(Old,TEXT("printed"),true);S47J::Set(Old,TEXT("anomaly"),true);S47J::Set(Old,TEXT("control"),true);S47J::Set(Old,TEXT("controlAt"),8.);S47J::Set(Old,TEXT("elapsed"),18.);
   // Actual pre-3b6a6c1c schema: the original was a Story document, with no
   // capture-counter line or per-job original/duplicate snapshots or feed fields.
   for(const TCHAR* Key:{TEXT("originalPage"),TEXT("originalStamp"),TEXT("duplicatePage"),TEXT("duplicateStamp"),TEXT("duplicateCollected"),TEXT("duplicateRejected"),TEXT("duplicateClock"),TEXT("duplicateInterval"),TEXT("chartFeed"),TEXT("packetFeed"),TEXT("duplicateFeed"),TEXT("referenceClock"),TEXT("receiverClock")})Old->RemoveField(Key);
   const int32 Source=F.Jobs()[0].Source;PrinterStamp=TEXT("SARO / ")+PrinterId;
   PrinterOriginal=PrinterStamp+TEXT("\n")+FS47Observing::Runs()[Source].Source+FString::Printf(TEXT("\nACTUAL ARRAY / QUALITY %.0f %%\nF %.3f MHz / AZ %.1f / EL %.1f\nINTEGRATION %.1f SECONDS\n"),F.Jobs()[0].Quality*100,FS47Observing::Runs()[Source].P.F,(FS47Observing::Runs()[Source].P.Az[0]+FS47Observing::Runs()[Source].P.Az[1])/2,FS47Observing::Runs()[Source].El,18.)+TEXT("PROVENANCE: ORIGINAL RX RECORD. A separate duplicate was received with an inconsistent timestamp; this original is retained unchanged.\n");
   FS47Doc D;D.Id=PrinterId+TEXT("-original");D.Title=TEXT("Original observation: ")+PrinterId;D.Kind=TEXT("printout");D.Stamp=PrinterStamp;D.Page=PrinterOriginal;D.Transcript=D.Page;M->Story->AddDoc(D);
   auto Later=Jobs[1]->AsObject();S47J::Set(Later,TEXT("stage"),int32(J::Chart));S47J::Set(Later,TEXT("chartFeed"),0.);S47J::Set(Later,TEXT("printed"),false);S47J::Set(Later,TEXT("elapsed"),18.);
   S47J::Set(Save,TEXT("selected"),0);S47J::Set(Save,TEXT("powerFault"),false);F.Begin(Save);F.Director->Stop();PrinterBudget=F.Budget();
   const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("printer")));M->Player->Place(P.X,P.Z+1.1,0);
   if(!Restore(TEXT("legacy-duplicate-with-later-chart")))return;Go(8550,.3);return;
  }
  if(Stage==8550)
  {
   const auto* D=Original();if(!Check(D&&D->Page==PrinterOriginal&&D->Stamp==PrinterStamp&&!D->Page.Contains(TEXT("CAPTURE CLOCK")),TEXT("real legacy original format survives disk Continue unchanged")))return;
   F.Use(TEXT("printer"));M->UI->Close(true);
   const auto& Rejected=F.Jobs()[0];
   if(!Check(Rejected.bDuplicateRejected&&!Rejected.bDuplicateCollected&&Rejected.Stage==J::Recorded&&!Rejected.bPaid&&Rejected.DuplicatePage.IsEmpty()&&Rejected.DuplicateClock==0&&Rejected.DuplicateInterval==0&&!M->Story->Docs().ContainsByPredicate([&](const FS47Doc& X){return X.Id==PrinterId+TEXT("-duplicate");}),TEXT("legacy rejection retains unfinished job, creates no copy or invented counters and grants no payment")))return;
   if(!Check(F.PrinterJobId()==F.Jobs()[1].Id&&!F.RegisterComparison(TEXT("duplicate_mismatch"))&&F.Budget()==PrinterBudget,TEXT("rejected legacy copy releases later printer work and cannot register a finding")))return;
   if(!Restore(TEXT("legacy-rejected-before-later-collection")))return;
   if(!Check(F.Jobs()[0].bDuplicateRejected&&F.PrinterJobId()==F.Jobs()[1].Id,TEXT("rejection survives disk Continue before collecting the next sheet")))return;
   if(!Check(F.SelectJob(1),TEXT("later observation can be selected after legacy duplicate collection attempt")))return;
   Go(8551,6.5);return;
  }
  if(Stage==8551)
  {
   F.Use(TEXT("printer"));
   const auto* D=Original();if(!Check(D&&D->Page==PrinterOriginal&&D->Stamp==PrinterStamp&&F.Budget()==PrinterBudget,TEXT("legacy collection attempt neither rewrites original nor pays again")))return;
   if(!Check(M->Story->Docs().ContainsByPredicate([&](const FS47Doc& X){return X.Id==F.Jobs()[1].Id+TEXT("-original");})&&F.Jobs()[1].Stage==J::Recorded,TEXT("legacy duplicate without counters must not block the later valid printer sheet")))return;
   M->UI->Close(true);if(!Restore(TEXT("legacy-queue-after-later-collection")))return;Go(8552,.3);return;
  }
  if(Stage==8552)
  {
   const auto* D=Original();if(!Check(D&&D->Page==PrinterOriginal&&D->Stamp==PrinterStamp&&F.Jobs()[1].Stage==J::Recorded&&F.Jobs()[0].bDuplicateRejected&&!F.Jobs()[0].bDuplicateCollected&&F.Jobs()[0].Stage==J::Recorded&&F.PrinterJobId()!=PrinterId&&F.Budget()==PrinterBudget,TEXT("later collection and unchanged legacy original survive another Continue without requeuing the rejected copy")))return;
   Finish(true,TEXT("Legacy duplicate queue regression passed."));return;
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47PrinterTest")))
 {
  if(Age>100){Finish(false,TEXT("bounded printer fixture timeout"));return;}
  auto Doc=[&](const FString& Suffix){return M->Story->Docs().ContainsByPredicate([&](const FS47Doc& D){return D.Id==PrinterId+Suffix;});};
  auto Power=[&](bool On){auto Save=S47J::Read(S47J::Write(F.Save()));S47J::Set(Save,TEXT("powerFault"),!On);F.Begin(Save);F.Director->Stop();M->UI->Close(true);};
  auto Paper=[&](){const auto O=M->Web->Obj(TEXT("room.printerPaper"));const auto* N=O?M->Web->Node(O.I):nullptr;return N&&N->bVis&&FMath::Abs(N->S.Y-FMath::Max(.001,F.PrinterProgress()))<.005;};
  if(Stage==0)
  {
   if(Age<3)return;
   if(!Check(M->Flow->bDevRun&&F.Jobs().Num()>=2&&M->World->Area==TEXT("saro"),TEXT("printer test uses isolated SARO prepared-job fixture")))return;
   M->UI->Close(true);auto Save=S47J::Read(S47J::Write(F.Save()));auto Jobs=S47J::Arr(Save,TEXT("jobs"));
   for(int32 I=0;I<Jobs.Num();++I){auto O=Jobs[I]->AsObject();S47J::Set(O,TEXT("stage"),int32(I<2?J::Chart:J::New));S47J::Set(O,TEXT("chartFeed"),0.);S47J::Set(O,TEXT("anomaly"),false);S47J::Set(O,TEXT("paid"),false);S47J::Set(O,TEXT("elapsed"),18.);S47J::Set(O,TEXT("referenceClock"),1234.5);}
   S47J::Set(Save,TEXT("selected"),0);S47J::Set(Save,TEXT("powerFault"),false);F.Begin(Save);F.Director->Stop();PrinterId=F.Jobs()[0].Id;PrinterBudget=F.Budget();
   const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("printer")));M->Player->Place(P.X,P.Z+1.1,0);const FVector D=P-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
   if(!Check(!F.CollectChart()&&!Doc(TEXT("-original")),TEXT("unfinished paper cannot create an original document")))return;
   Go(8501);return;
  }
  if(Stage==8501)
  {
   if(F.PrinterProgress()<.25)return;
   if(!Check(F.PrinterProgress()<1&&F.PrinterFeedbackActive()&&Paper()&&!Doc(TEXT("-original")),TEXT("native paper advances with active printer audio loop and no premature original")))return;
   const auto Loop=M->Audio->InspectLoop(TEXT("ffPrinter"));
   if(!Check(Loop.IsSet()&&Loop->bPlaying&&Loop->bLoop&&Loop->Gain>0&&Loop->Buffer.IsValid(),TEXT("printer recipe has an actual playing loop with gain and a decoded audio buffer")))return;
   Shot(TEXT("printer-partial"));PrinterHeld=F.PrinterProgress();
   if(!Check(F.SelectJob(1)&&F.PrinterJobId()==PrinterId,TEXT("changing selected job preserves the started printer sheet")))return;
   Power(false);if(!Restore(TEXT("printer-mid-feed-power-off")))return;Go(8502,.8);return;
  }
  if(Stage==8502)
  {
   if(!Check(!F.HasPowerForReactiveLight()&&!F.PrinterFeedbackActive()&&FMath::Abs(F.PrinterProgress()-PrinterHeld)<.001&&Paper()&&!F.CollectChart()&&!Doc(TEXT("-original")),TEXT("disk Continue preserves partial paper; outage stops feed and audio without creating document")))return;
   const auto Loop=M->Audio->InspectLoop(TEXT("ffPrinter"));
   if(!Check(!Loop.IsSet()||!Loop->bPlaying||Loop->Gain<=0,TEXT("power interruption leaves no playing recorded printer loop")))return;
   const FVector P=S47Three::ToThree(M->Web->PropLocation(TEXT("printer")));M->Player->Place(P.X,P.Z+1.1,0);const FVector D=P-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
   Power(true);Go(8503);return;
  }
  if(Stage==8503)
  {
   if(F.PrinterProgress()<1)return;
   if(!Check(!F.PrinterFeedbackActive()&&Paper()&&!Doc(TEXT("-original")),TEXT("completed native sheet stops printer loop and waits for collection")))return;
   Shot(TEXT("printer-ready"));Go(85031,.3);return;
  }
  if(Stage==85031)
  {
   Power(false);
   if(!Check(F.CollectChart()&&Doc(TEXT("-original"))&&F.CurrentJob()->Id==PrinterId&&F.Budget()==PrinterBudget,TEXT("ready original can be collected without power; queue identity and budget are retained")))return;
   PrinterOriginal=F.CurrentJob()->OriginalPage;PrinterStamp=F.CurrentJob()->OriginalStamp;M->UI->Close(true);
   if(!Check(!PrinterOriginal.IsEmpty()&&F.PrinterJobId()==F.Jobs()[1].Id&&!F.CollectChart(),TEXT("collection reveals next unpaid sheet without duplicating first original")))return;
   auto Save=S47J::Read(S47J::Write(F.Save()));auto Jobs=S47J::Arr(Save,TEXT("jobs"));S47J::Set(Jobs[1]->AsObject(),TEXT("stage"),int32(J::New));auto O=Jobs[0]->AsObject();S47J::Set(O,TEXT("stage"),int32(J::Registered));S47J::Set(O,TEXT("anomaly"),true);S47J::Set(O,TEXT("packetFeed"),0.);S47J::Set(Save,TEXT("powerFault"),false);F.Begin(Save);F.Director->Stop();
   if(!Check(!F.CollectChart()&&!Doc(TEXT("-packet")),TEXT("registered packet must finish its own physical feed")))return;
   Go(8504);return;
  }
  if(Stage==8504)
  {
   if(F.PrinterProgress()<1)return;
   Power(false);
   if(!Check(F.CollectChart()&&Doc(TEXT("-packet"))&&F.CurrentJob()->OriginalPage==PrinterOriginal&&F.CurrentJob()->OriginalStamp==PrinterStamp&&F.Budget()==PrinterBudget,TEXT("packet collection without power preserves original provenance and grants no extra reward")))return;
   M->UI->Close(true);auto Save=S47J::Read(S47J::Write(F.Save()));auto O=S47J::Arr(Save,TEXT("jobs"))[0]->AsObject();S47J::Set(O,TEXT("stage"),int32(J::Recorded));S47J::Set(O,TEXT("phenomenon"),TEXT("duplicate_print"));S47J::Set(O,TEXT("control"),true);S47J::Set(O,TEXT("controlAt"),8.);S47J::Set(O,TEXT("duplicateFeed"),0.);S47J::Set(Save,TEXT("powerFault"),false);F.Begin(Save);F.Director->Stop();
   if(!Check(!F.CollectChart()&&!Doc(TEXT("-duplicate")),TEXT("separate duplicate cannot be collected before its own feed")))return;
   Go(8505);return;
  }
  if(Stage==8505)
  {
   if(F.PrinterProgress()<1)return;
   Power(false);
   if(!Check(F.CollectChart()&&Doc(TEXT("-duplicate"))&&F.CurrentJob()->bDuplicateCollected&&!F.CurrentJob()->bDuplicateRejected&&F.CurrentJob()->OriginalPage==PrinterOriginal&&F.CurrentJob()->OriginalStamp==PrinterStamp&&F.CurrentJob()->DuplicatePage!=PrinterOriginal&&F.Budget()==PrinterBudget&&!F.CollectChart(),TEXT("finished duplicate is separately retained without power, original mutation or repeat reward")))return;
   M->UI->Close(true);if(!Restore(TEXT("printer-all-collected")))return;Go(8506,.3);return;
  }
  if(Stage==8506)
  {
   if(!Check(F.PrinterProgress()<0&&!F.PrinterFeedbackActive()&&F.Jobs()[0].OriginalPage==PrinterOriginal&&F.Jobs()[0].OriginalStamp==PrinterStamp&&Doc(TEXT("-original"))&&Doc(TEXT("-packet"))&&Doc(TEXT("-duplicate"))&&F.Budget()==PrinterBudget,TEXT("disk Continue retains three distinct papers and original provenance with empty stopped printer")))return;
   Finish(true,TEXT("Native printer fixture passed: feed/audio state, outage, Continue, queue, original/packet/duplicate identity; no listening acceptance."));return;
  }
  return;
 }
 // One real trip transition, not a second test framework or a simulated bBusy flag.
 if(FParse::Param(FCommandLine::Get(),TEXT("S47FreeformTripHoldTest")))
 {
  if(Age>120){Finish(false,TEXT("trip-hold subset timeout"));return;}
  auto Angles=[&](){TArray<double> V;for(int32 I=0;I<M->Web->DishCount();++I)V.Append({M->Web->DishAz(I),M->Web->DishEl(I)});return V;};
  if(Stage==0)
  {
   if(Age<3)return;
   if(!Check(M->Flow->bDevRun&&M->Flow->CaseId==0&&M->IsFreeform()&&M->World&&M->World->Area==TEXT("saro")&&!M->World->bDriving&&!M->World->bBusy&&F.Director&&F.Field&&F.Field->ParcelStage()==0,TEXT("isolated fresh SARO Freeform case, no cargo or competing trip")))return;
   M->UI->Close(true);F.Director->Stop();
   if(!Check(F.SelectJob(1)&&F.CurrentJob()&&F.CurrentJob()->Source==1,TEXT("existing generated pulsar work order selected")))return;
   // GAMEPLAY-LOOP-01: the extra-tick take has no control to run any more; the clock discrepancy's eight-second control is the timed one
   F.SetAnomaly(true);F.SetPhenomenon(TEXT("time_disagreement"));const auto P=F.ConsoleProfile();if(!Check(P!=nullptr,TEXT("actual selected work card supplies explicit tuning fixture")))return;
   auto& Rx=M->Story->Rx;Rx.Frequency=P->F;Rx.Azimuth=(P->Az[0]+P->Az[1])/2;Rx.Gain=(P->Gain[0]+P->Gain[1])/2;Rx.Bandwidth=(P->Bw[0]+P->Bw[1])/2;
   if(!Check(F.PointSelected(),TEXT("production pointing command accepted; no encoder snap or job-stage injection")))return;Go(9001);return;
  }
  if(Stage==9001)
  {
   if(!F.StartAcquisition())return;
   if(!Check(F.CurrentJob()->Stage==J::Integrating,TEXT("settled actual array starts the real timed recording")))return;Go(9002);return;
  }
  if(Stage==9002)
  {
   if(F.CurrentJob()->Stage!=J::Chart||F.PrinterProgress()<1)return;
   if(!Check(F.CollectChart()&&F.CurrentJob()->Stage==J::Recorded&&!F.CurrentJob()->OriginalPage.IsEmpty(),TEXT("actual completed recording and printer original retained")))return;
   M->UI->Close(true);if(!Check(F.StartControl()&&F.CurrentJob()->bControl&&F.CurrentJob()->ControlAt==0,TEXT("real eight-second internal reference starts before the trip")))return;
   Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("clock"),F.Clock());S47J::Set(Snapshot,TEXT("control"),F.CurrentJob()->ControlAt);S47J::Set(Snapshot,TEXT("job"),F.CurrentJob()->Id);S47J::Set(Snapshot,TEXT("original"),F.CurrentJob()->OriginalPage);S47J::Set(Snapshot,TEXT("angles"),Angles());
   // Explicit diagnostic command during an INTERNAL reference; not a physical pointing lesson.
   const double Az=M->Web->DishAz(2)+6,El=M->Web->DishEl(2);M->Web->PointDishes(Az,El,2.2);
   S47J::Set(Snapshot,TEXT("fixture_target"),TArray<double>{Az,El});
   M->World->Roam(TEXT("saro"));
   if(!Check(M->World->bBusy&&!M->World->bDriving&&F.CurrentJob()->bControl,TEXT("ordinary Roam entered actual StartTrip busy transition without stopping the job")))return;
   Go(9003);return;
  }
  if(Stage==9003)
  {
   const auto* Work=F.CurrentJob();const auto ActualAngles=Angles(),BeforeAngles=S47J::Nums(Snapshot,TEXT("angles"));
   bool SameAngles=ActualAngles.Num()==BeforeAngles.Num()&&ActualAngles.Num()>=6;
   for(int32 I=0;I<ActualAngles.Num()&&I<BeforeAngles.Num();++I)SameAngles&=FMath::Abs(ActualAngles[I]-BeforeAngles[I])<1e-8;
   auto Row=S47J::New();S47J::Set(Row,TEXT("kind"),TEXT("actual StartTrip frame"));S47J::Set(Row,TEXT("busy"),M->World->bBusy);S47J::Set(Row,TEXT("driving"),M->World->bDriving);S47J::Set(Row,TEXT("clock"),F.Clock());S47J::Set(Row,TEXT("control"),Work?Work->ControlAt:-1);S47J::Set(Row,TEXT("native_angles"),ActualAngles);Evidence.Add(MakeShared<FJsonValueObject>(Row));
   if(M->World->bBusy)
   {
    ++TripHoldSamples;
    if(!Check(Work&&Work->Id==S47J::Str(Snapshot,TEXT("job"))&&Work->Stage==J::Recorded&&Work->bControl&&Work->OriginalPage==S47J::Str(Snapshot,TEXT("original"))&&FMath::Abs(Work->ControlAt-S47J::Num(Snapshot,TEXT("control")))<1e-9&&FMath::Abs(F.Clock()-S47J::Num(Snapshot,TEXT("clock")))<1e-9&&SameAngles,TEXT("actual busy frame preserves original, control progress, clock and every native encoder")))return;
    return;
   }
   if(!Check(TripHoldSamples>0&&M->World->bDriving&&Work&&Work->Id==S47J::Str(Snapshot,TEXT("job"))&&Work->bControl,TEXT("real scheduled StartTrip callback ended busy, entered driving and retained the same active job")))return;
   Go(9004,.6);return;
  }
  if(Stage==9004)
  {
   const auto* Work=F.CurrentJob();const auto A=Angles(),B=S47J::Nums(Snapshot,TEXT("angles"));double Moved=0;for(int32 I=0;I<A.Num()&&I<B.Num();++I)Moved=FMath::Max(Moved,FMath::Abs(A[I]-B[I]));
   if(!Check(Work&&Work->Id==S47J::Str(Snapshot,TEXT("job"))&&Work->ControlAt>S47J::Num(Snapshot,TEXT("control"))+.1&&Work->OriginalPage==S47J::Str(Snapshot,TEXT("original"))&&F.Clock()>S47J::Num(Snapshot,TEXT("clock"))&&Moved>.05&&!F.Held()&&!F.ArrayMotionHeld(),TEXT("same control, world clock and actual native motors resume after the real transition")))return;
   auto Row=S47J::New();S47J::Set(Row,TEXT("kind"),TEXT("resumed"));S47J::Set(Row,TEXT("clock"),F.Clock());S47J::Set(Row,TEXT("control"),Work->ControlAt);S47J::Set(Row,TEXT("native_angles"),A);Evidence.Add(MakeShared<FJsonValueObject>(Row));
   if(!Check(M->World->GetOutHere(),TEXT("ordinary stationary exit ends the test trip")))return;Go(9005,.6);return;
  }
  if(Stage==9005)
  {
   if(M->World->bBusy||M->Story->IsCinematic()||F.CurrentJob()->ControlAt<8)return;
   if(!Check(!M->World->bDriving&&F.CurrentJob()->Id==S47J::Str(Snapshot,TEXT("job"))&&F.CurrentJob()->ControlAt==8&&F.CurrentJob()->OriginalPage==S47J::Str(Snapshot,TEXT("original")),TEXT("real internal reference completes after resumption; retained original and ordinary on-foot state remain")))return;
   Finish(true);return;
  }
  return;
 }
 // Explicit short photographic-economy fixture. This is not a natural encounter or OS-input beta.
 if(FParse::Param(FCommandLine::Get(),TEXT("S47PhotoEconomyTest")))
 {
  if(Stage==0)
  {
   if(Age<3)return;
   if(!M->FieldCamera->bHave)
   {
    M->UI->Close(true);M->Player->Place(17.25,-1.9,0);M->Inter->UseId(TEXT("fieldCamera"));
    if(!Check(M->FieldCamera->bHave,TEXT("photo-economy fixture explicitly collects its camera prerequisite at the lab")))return;
   }
   PhotoEvent=TEXT("landing_trace");FParse::Value(FCommandLine::Get(),TEXT("S47PhotoEconomyEvent="),PhotoEvent);
   if(!Check(PhotoEvent==TEXT("landing_trace")||PhotoEvent==TEXT("feeder_presence"),TEXT("photographic fixture accepts only landing_trace or opt-in feeder_presence")))return;
   if(PhotoEvent==TEXT("feeder_presence"))
   {
    if(!Check(M->Flow->bDevRun&&M->Flow->CaseId==0&&M->Night&&M->Night->Flashlight&&M->Night->Glimpses&&M->FieldCamera&&F.Field,TEXT("night figure fixture has isolated native camera, flashlight and body systems")))return;
    const double Hour=FMath::Fmod(F.Clock(),86400.);if(!Check(F.TestAdvance(FMath::Fmod(22*3600.-Hour+86400.,86400.)),TEXT("explicit fixture advances actual world and Story clock to night")))return;
    M->UI->Close(true);M->Night->Flashlight->bHave=true;if(M->Night->Flashlight->bOn)M->Night->Flashlight->Toggle();
    M->World->Enter(TEXT("road"));Go(8090,1);return;
   }
   if(!Check(M->Flow->bDevRun&&M->Flow->CaseId==0&&F.Director->Force(TEXT("landing_trace")),TEXT("isolated photographic fixture starts a real native field trace")))return;
   PhotoBudget=F.Budget();const FVector P=F.Director->EventAnchor();M->Player->Place(P.X-1.5,P.Z,0);
   const FVector D=P-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
   M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());Go(8001,1);return;
  }
  if(Stage==8090)
  {
   if(!Check(M->Web->Area()==TEXT("road"),TEXT("night feeder fixture loads the actual road site")))return;
   const FVector P=F.Field->InteractionPoint(TEXT("ff:feeder"));M->Player->Place(P.X,P.Z+4.,0);
   if(!Check(F.Director->Force(PhotoEvent),TEXT("explicit Force starts feeder presence; natural scheduling is not tested")))return;
   PhotoBudget=F.Budget();Go(8091,.2);return;
  }
  if(Stage==8091)
  {
   if(!PosePhotoFigure()){if(Age-At>40)Check(false,TEXT("no rendered ControlledPhotoBody within bounded night fixture wait"));return;}
   Go(8092,.35);return;
  }
  if(Stage==8092)
  {
   if(!Check(!M->Night->Flashlight->bOn&&M->Night->Flashlight->Intensity()<.01,TEXT("first night exposure uses actual flashlight OFF")))return;
   M->FieldCamera->Raise(true);M->FieldCamera->Sync();const auto Dark=M->Night->Album->Expose();LogPhotoFrame(TEXT("lamp-off"),Dark);M->FieldCamera->Raise(false);
   if(!Check(!Dark.bUnavailable&&!Dark.Url.IsEmpty(),TEXT("lamp-off frame is a real retained native exposure, independent of qualification")))return;
   Shot(TEXT("photo-night-lamp-off"));Go(80921,.2);return;
  }
  if(Stage==80921)
  {
   if(!Check(M->Night->Flashlight->Toggle(),TEXT("production flashlight toggle enables lamp for second exposure")))return;
   Go(8093,.6);return;
  }
  if(Stage==8093)
  {
   if(!Check(PosePhotoFigure(),TEXT("lamp-on exposure still has a rendered controlled body")))return;
   Go(8094,.25);return;
  }
  if(Stage==8094)
  {
   const double Hour=FMath::Fmod(F.Clock(),86400.)/3600.;
   if(!Check((Hour>=19||Hour<6)&&M->Night->Flashlight->bOn&&M->Night->Flashlight->Intensity()>0,TEXT("qualifying figure exposure occurs at actual night with native lamp ON")))return;
   M->FieldCamera->Raise(true);M->FieldCamera->Sync();const auto Lit=M->Night->Album->Expose();LogPhotoFrame(TEXT("lamp-on"),Lit);M->FieldCamera->Raise(false);
   if(!Check(!Lit.bUnavailable&&!Lit.Url.IsEmpty()&&F.Director->LastPhotoSubjectMean()>=15&&F.Director->PhotoClaims().Num()==1&&Lit.Targets.ContainsByPredicate([&](const TPair<FString,FVector2D>& Target){return Target.Key==TEXT("freeform:")+F.Director->PhotoClaims()[0].Id;})&&F.Budget()==PhotoBudget,TEXT("lamp-on exposure has actual incident tag and qualifying subject light; incident retains one claim without shutter payment")))return;
   const auto& Claim=F.Director->PhotoClaims()[0];const auto* Original=M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& P){return P.Id==Claim.PhotoId;});
   if(!Check(Original&&!Original->bUnavailable&&!Original->Url.IsEmpty(),TEXT("qualifying night claim references an actual retained exposure")))return;
   PhotoClaimId=Claim.Id;RetainedPhotoId=Original->Id;RetainedPhotoUrl=Original->Url;Shot(TEXT("photo-night-lamp-on"));Go(8002,.25);return;
  }
  const bool bTraceCase=PhotoEvent==TEXT("landing_trace")&&!FParse::Param(FCommandLine::Get(),TEXT("S47PhotoFullAllowance"));
  const int32 TraceGrade=S47PhotoLoop::Grade()?S47PhotoLoop::GradeClear:S47PhotoLoop::GradeNone;
  if(bTraceCase&&(Stage==8003||Stage==80042||Stage==80044||Stage==8005))
  {
   const auto* Restored=M->Night->Album->Shots().FindByPredicate([this](const FS47AlbumShot& P){return P.Id==RetainedPhotoId;});
   if(!Check(Restored&&Restored->Grade==TraceGrade,TEXT("the retained trace preserves its shutter grade on disk and in Flow")))return;
  }
  if(Stage==8001)
  {
   if(!Check(F.Director->PhysicalObjectPresented(),TEXT("photographic subject has a real visible native component")))return;
   M->FieldCamera->Raise(true);M->FieldCamera->Sync();const auto Photo=M->Night->Album->Expose();M->FieldCamera->Raise(false);
   if(!Check(!Photo.bUnavailable&&!Photo.Url.IsEmpty()&&F.Director->PhotoClaims().Num()==1&&F.Budget()==PhotoBudget,TEXT("rendered photograph queues one documentation claim without shutter payment")))return;
   PhotoClaimId=F.Director->PhotoClaims()[0].Id;RetainedPhotoId=Photo.Id;RetainedPhotoUrl=Photo.Url;
   if(bTraceCase&&!Check(PhotoClaimId.StartsWith(TEXT("landing_trace."))&&Photo.Grade==TraceGrade,
     TEXT("the controlled landing trace has the expected shutter grade and claim ID")))return;
   Shot(TEXT("photo-evidence"));Go(8002,.5);return;
  }
  if(Stage==8002)
  {
   M->FieldCamera->Raise(true);M->FieldCamera->Sync();M->Night->Album->Expose();M->FieldCamera->Raise(false);
   if(!Check(F.Director->PhotoClaims().Num()==1&&F.Budget()==PhotoBudget&&!F.Director->RegisterPhotoClaim(PhotoClaimId),TEXT("duplicate exposure does not mint another claim and field registration is refused")))return;
   M->Story->Note(TEXT("Legacy case timeline retained: original 02:13 references and photographs are unchanged. Any unstored printout acquisition time is marked unavailable."));
   M->Story->Note(TEXT("Retained field-test note."));
   if(!Restore(TEXT("photo-unpaid")))return;Go(8003,1);return;
  }
  if(Stage==8003)
  {
   if(!Check(F.Director->PhotoClaims().Num()==1&&!F.Director->PhotoClaims()[0].bPaid,TEXT("unpaid photo claim survives full disk and Flow restore")))return;
   if(!Check(M->Story->Notes().Contains(TEXT("Retained field-test note."))&&!M->Story->Notes().ContainsByPredicate([](const FString& N){return N.StartsWith(TEXT("Legacy case timeline retained:"));}),TEXT("Freeform Continue removes only the erroneous Story migration notice and preserves field notes")))return;
   if(PhotoEvent==TEXT("feeder_presence")){M->World->Enter(TEXT("saro"));Go(80031,1);return;}
   const FVector OpsAt=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal")));M->Player->Place(OpsAt.X,OpsAt.Z+1,0);Go(8004,.4);return;
  }
  if(Stage==80031)
  {
   if(!Check(M->Web->Area()==TEXT("saro"),TEXT("night photo fixture returns to actual SARO OPS after disk restore")))return;
   const FVector OpsAt=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal")));M->Player->Place(OpsAt.X,OpsAt.Z+1,0);Go(8004,.4);return;
  }
  if(Stage==8004)
  {
   auto& AlbumShots=M->Night->Album->Data.Shots;const auto Retained=AlbumShots;
   AlbumShots.Reset();const bool MissingRefused=!F.Director->RegisterPhotoClaim(PhotoClaimId)&&F.Budget()==PhotoBudget;AlbumShots=Retained;
   if(!Check(MissingRefused,TEXT("OPS refuses a claim whose retained original is missing without consuming its payment")))return;
   if(!Check(F.CanRegisterPhotoEvidence()&&!F.Director->RegisterPhotoClaim(PhotoClaimId)&&F.Budget()==PhotoBudget,TEXT("physical powered OPS refuses the undeveloped original without consuming payment")))return;
   const auto* Original=M->Night->Album->Shots().FindByPredicate([this](const FS47AlbumShot& P){return P.Id==RetainedPhotoId;});
   if(!Check(Original&&Original->LabStage==0,TEXT("exposed photograph remains undeveloped through full disk Continue")))return;
   Snapshot=S47J::New();S47J::Set(Snapshot,TEXT("photoClock"),Original->Clock);S47J::Set(Snapshot,TEXT("photoTargets"),Original->Targets.Num());
   M->UI->Close(true);M->Web->SetDoorOpen(TEXT("lab"),false,true);
   // D45-20261110 (D45-17): white light blocks the bench; the declared fixture then turns the safelight on (a seam, as SetDoorOpen(...,instant)).
   if(!Check(F.Darkroom.IsValid(),TEXT("Freeform session owns the darkroom")))return;
   F.Darkroom->SetSafelight(false,true);if(!Check(!F.Darkroom->Block().IsEmpty()&&F.Darkroom->Block().Contains(TEXT("safelight")),TEXT("door shut but white light on: developing is refused and the line says to switch on the safelight")))return;
   F.Darkroom->SetSafelight(true,true);if(!Check(F.Darkroom->Block().IsEmpty(),TEXT("door shut and safelight on: the darkroom lets the print be made")))return;
   const auto* Bench=M->Inter->Get(TEXT("wetBench"));if(!Check(Bench&&bool(Bench->Object),TEXT("photo lab uses the existing physical wet-bench object")))return;
   const FVector BenchAt=Bench->Object.WorldPosition();M->Player->Place(BenchAt.X,BenchAt.Z+1,0);Go(80040,.4);return;
  }
  if(Stage==80040)
  {
   const auto* Original=M->Night->Album->Shots().FindByPredicate([this](const FS47AlbumShot& P){return P.Id==RetainedPhotoId;});
   if(!Check(Original&&Original->Url==RetainedPhotoUrl&&Original->Clock==S47J::Num(Snapshot,TEXT("photoClock"))&&Original->Targets.Num()==S47J::Int(Snapshot,TEXT("photoTargets")),TEXT("physical processing retains original identity, image, timestamp and incident targets")))return;
   if(Original->LabStage==2&&M->Hud&&M->Hud->ModalWidget()){M->UI->ClearToasts();Shot(TEXT("photo-lab-fixed"));}
   if(Original->IsDeveloped())
   {
    if(!Restore(TEXT("photo-developed")))return;Go(80044,.5);return;
   }
   if(!Check(!M->Inter->LabelOf(TEXT("wetBench")).IsEmpty(),TEXT("physical Freeform wet bench exposes an actionable label")))return;
   FS47Darkroom::StepsForTest(TEXT("the Freeform test")); // DARKROOM-BENCH-20261122: it clicks the three steps and keeps the tank over a Continue
   if(!M->Hud||!M->Hud->ModalWidget())M->Inter->UseId(TEXT("wetBench"));Go(80041,.2);return;
  }
  if(Stage==80041)
  {
   const auto* Pending=M->Night->Album->PendingLabPhoto();if(!Check(Pending!=nullptr,TEXT("wet bench retains a pending exposed original")))return;
   const FString PendingId=Pending->Id;const int32 Before=Pending->LabStage;
   const FString Label=Before==0?TEXT("LOAD SEALED FILM INTO TANK"):Before==1?TEXT("TRANSFER CONTACT PRINT TO FIXER"):TEXT("COLLECT AND EXAMINE PRINT");
   TArray<TSharedRef<SButton>> Buttons;const auto Modal=M->Hud?M->Hud->ModalWidget():nullptr;if(Modal)PhotoButtons(Modal.ToSharedRef(),Label,Buttons);
   if(!Check(Buttons.Num()==1&&Buttons[0]->IsEnabled(),TEXT("unique enabled native wet-bench action: ")+Label))return;
#if !UE_BUILD_SHIPPING
   Buttons[0]->SimulateClick();
#else
   Finish(false,TEXT("physical photo test requires development build"));return;
#endif
   const auto* Processed=M->Night->Album->Shots().FindByPredicate([&](const FS47AlbumShot& P){return P.Id==PendingId;});
   if(!Check(Processed&&Processed->LabStage==Before+1&&F.Budget()==PhotoBudget,TEXT("native wet-bench action advances one stage without crediting OPS payment")))return;
   if(!Check(M->Hud&&M->Hud->ModalWidget().IsValid(),TEXT("wet-bench processing keeps the physical bench session open")))return;
   if(Before<2)
   {
    const FString NextLabel=Before==0?TEXT("TRANSFER CONTACT PRINT TO FIXER"):TEXT("COLLECT AND EXAMINE PRINT");
    TArray<TSharedRef<SButton>> NextButtons;PhotoButtons(M->Hud->ModalWidget().ToSharedRef(),NextLabel,NextButtons);
    if(!Check(NextButtons.Num()==1&&NextButtons[0]->IsEnabled(),TEXT("next processing action is available without reopening the wet bench")))return;
   }
   if(Before==2){M->UI->ClearToasts();Shot(TEXT("photo-lab-collected"));}
   if(PendingId==RetainedPhotoId&&Before==0)
   {
    if(!Restore(TEXT("photo-in-tank")))return;Go(80042,.5);return;
   }
   Go(80040,.2);return;
  }
  if(Stage==80042)
  {
   const auto* Original=M->Night->Album->Shots().FindByPredicate([this](const FS47AlbumShot& P){return P.Id==RetainedPhotoId;});
   if(!Check(Original&&Original->LabStage==1&&!Original->IsDeveloped(),TEXT("tank-processing state survives full disk Continue without becoming a finished print")))return;
   if(!Check(F.Darkroom&&F.Darkroom->SafelightOn()&&F.Darkroom->PrintAtRisk(),TEXT("the safelight survives full disk Continue and the loaded print in the developer is not fogged")))return; // D45-20261110
   Go(80040,.2);return;
  }
  if(Stage==80044)
  {
   const auto* Original=M->Night->Album->Shots().FindByPredicate([this](const FS47AlbumShot& P){return P.Id==RetainedPhotoId;});
   if(!Check(Original&&Original->LabStage==3&&Original->Url==RetainedPhotoUrl,TEXT("collected original remains developed after full disk Continue")))return;
   const FVector OpsAt=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal")));M->Player->Place(OpsAt.X,OpsAt.Z+1,0);Go(80045,.4);return;
  }
  const FString FullQuotaPrint=TEXT("fixture-quota-trip-camera");
  if(Stage==80045&&FParse::Param(FCommandLine::Get(),TEXT("S47PhotoFullAllowance")))
  {
   F.TestLiveRules();
   if(!Check(S47PhotoOwn::PayAtOps()&&F.CanRegisterPhotoEvidence(),TEXT("full allowance fixture uses normal registration at physical, powered OPS")))return;
   F.EarnSide(F.SideLeftThisWeek(),TEXT("photo allowance fixture"));
   auto& Frames=const_cast<TArray<FS47AlbumShot>&>(M->Night->Album->Shots());
   const auto* Original=Frames.FindByPredicate([this](const FS47AlbumShot& Frame){return Frame.Id==RetainedPhotoId;});
   if(!Check(Original&&Original->IsDeveloped()&&F.SideLeftThisWeek()==0,TEXT("one developed incident frame with a full weekly allowance")))return;
   // A second developed frame exercises the field record path in the same controlled world.
   FS47AlbumShot Trip=*Original;
   Trip.Id=FullQuotaPrint;Trip.Text=TEXT("Trip camera: the yard.");Trip.Targets.Reset();Trip.Pose.Reset();
   Frames.Add(MoveTemp(Trip));
   Snapshot=S47J::New();
   S47J::Set(Snapshot,TEXT("before"),S47J::Clone(M->Flow->GameState()));
   S47J::Set(Snapshot,TEXT("cash"),F.Budget());S47J::Set(Snapshot,TEXT("debt"),F.Debt());
   const int32 StandingBefore=F.StandingCounted();
   if(!Check(F.Director->RegisterPhotoClaim(PhotoClaimId)&&F.Director->RegisterFieldRecord(FullQuotaPrint),TEXT("single registration accepts both originals at $0 remaining allowance")))return;
   const FString Claim=F.FindingText(TEXT("photo-registration.")+PhotoClaimId),Record=F.FindingText(TEXT("field-registration.")+FullQuotaPrint);
   if(!Check(Claim.Contains(TEXT("Field allowance: $0"))&&Record.Contains(TEXT("Field record credit: $0"))&&Claim.Contains(TEXT("Total credited:"))&&Record.Contains(TEXT("Total credited:"))
    &&(!FS47FreeformSession::EvidenceStanding()||(F.StandingCounted()>StandingBefore&&Claim.Contains(TEXT("Dr. Ward"))&&Record.Contains(TEXT("Dr. Ward")))),
    TEXT("single receipts record zero field allowance and the applied Ward credit")))return;
   S47J::Set(Snapshot,TEXT("afterCash"),F.Budget());S47J::Set(Snapshot,TEXT("afterDebt"),F.Debt());S47J::Set(Snapshot,TEXT("afterStanding"),F.StandingCounted());
   RestorePatch=[Before=S47J::Obj(Snapshot,TEXT("before"))](const S47J::FObj& O){O->Values=Before->Values;};
   if(!Restore(TEXT("photo-full-allowance-before")))return;
   Go(800451,.5);return;
  }
  if(Stage==800451)
  {
   F.TestLiveRules();
   const FVector OpsAt=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal")));M->Player->Place(OpsAt.X,OpsAt.Z+1,0);
   if(!Check(F.Budget()==S47J::Int(Snapshot,TEXT("cash"))&&F.Debt()==S47J::Int(Snapshot,TEXT("debt"))&&F.SideLeftThisWeek()==0&&F.PayFiledPrints()==2,
    TEXT("PHOTO PAY registers the same two prints at a full allowance after disk Continue")))return;
   const FString Claim=F.FindingText(TEXT("photo-registration.")+PhotoClaimId),Record=F.FindingText(TEXT("field-registration.")+FullQuotaPrint);
   if(!Check(F.Budget()==S47J::Int(Snapshot,TEXT("afterCash"))&&F.Debt()==S47J::Int(Snapshot,TEXT("afterDebt"))&&F.StandingCounted()==S47J::Int(Snapshot,TEXT("afterStanding"))
    &&Claim.Contains(TEXT("Field allowance: $0"))&&Record.Contains(TEXT("Field record credit: $0"))&&Claim.Contains(TEXT("Total credited:"))&&Record.Contains(TEXT("Total credited:"))
    &&(!FS47FreeformSession::EvidenceStanding()||(Claim.Contains(TEXT("Dr. Ward"))&&Record.Contains(TEXT("Dr. Ward")))),
    TEXT("both paths agree on receipts, cash and outstanding credit, and Ward standing")))return;
   if(!Restore(TEXT("photo-full-allowance-registered")))return;
   Go(800452,.5);return;
  }
  if(Stage==800452)
  {
   F.TestLiveRules();
   const FVector OpsAt=S47Three::ToThree(M->Web->PropLocation(TEXT("opsTerminal")));M->Player->Place(OpsAt.X,OpsAt.Z+1,0);
   const bool bRetained=F.HasFinding(TEXT("photo-registration.")+PhotoClaimId)&&F.HasFinding(TEXT("field-registration.")+FullQuotaPrint);
   if(!Check(bRetained&&F.CanRegisterPhotoEvidence()&&F.PayFiledPrints()==0&&!F.Director->RegisterPhotoClaim(PhotoClaimId)&&!F.Director->RegisterFieldRecord(FullQuotaPrint)
    &&F.StandingCounted()==S47J::Int(Snapshot,TEXT("afterStanding"))&&F.Budget()==S47J::Int(Snapshot,TEXT("afterCash"))&&F.Debt()==S47J::Int(Snapshot,TEXT("afterDebt")),
    TEXT("registered prints, actual payment and Ward credit survive Continue once")))return;
   Finish(true,TEXT("full field allowance: single registration and PHOTO PAY agree on two prints, their receipts, Ward credit and money"));
   return;
  }
#if !UE_BUILD_SHIPPING
  if(Payout&&(Stage==80045||Stage==8005||Stage==8006))
  {
   F.TestLiveRules();
   if(!Check(bTraceCase&&M->Flow->bDevRun&&M->Flow->CaseId==0&&F.Day()==1&&F.RulesLive()&&F.SourcesLive()
     &&F.EvidenceStanding()&&F.EvidenceLeads()&&S47PhotoLoop::Grade()&&S47PhotoOwn::PayAtOps()&&F.CanRegisterPhotoEvidence(),
     TEXT("payout: live rules and physical powered OPS are active")))return;
   if(Stage==80045&&!Check(F.SideLeftThisWeek()==60&&F.StandingCounted()==0,TEXT("payout: full untouched first week and no marks")))return;
   if(Stage==8006)
   {
    const auto& PaidClaims=F.Director->PhotoClaims();
    if(!Check(PaidClaims.Num()==1&&PaidClaims[0].Id==PhotoClaimId&&PaidClaims[0].bPaid&&F.Budget()==PhotoBudget+13
       &&F.Debt()==0&&F.SideLeftThisWeek()==47&&F.StandingCounted()==4&&Restores==5,
       TEXT("payout: retry survived second paid disk Continue unchanged")))return;
    Finish(true,TEXT("one positive OPS print after Continue and no second credit"));return;
   }
  }
#endif
  // Only the landing trace has a fixed, source-free subject. Do not infer expected pay
  // from FiledPrints or GradedPay: both use the same calculation as the cashier.
  int32 ExpectedPay=20;
  if((Stage==80045||Stage==8005)&&bTraceCase)
  {
   const auto* Print=M->Night->Album->Shots().FindByPredicate([this](const FS47AlbumShot& P){return P.Id==RetainedPhotoId;});
   const auto& Claims=F.Director->PhotoClaims();
   if(!Check(Print&&Print->IsDeveloped()&&Claims.Num()==1&&Claims[0].PhotoId==RetainedPhotoId&&Claims[0].Id==PhotoClaimId
     &&Claims[0].SourceId.IsEmpty()&&!Claims[0].bClose&&!Claims[0].bHot&&!Print->bFlash&&!F.HasKit(TEXT("film"))&&F.Debt()==0,
     TEXT("the retained trace is a single developed claim without a field source, bonus or debt")))return;
   const bool Half=FS47FreeformSession::EvidenceStanding()&&FS47FreeformSession::EvidenceLeads();
   // CLEAR pays 125% of $20, or of $10 under Standing. Round halves up.
   ExpectedPay=S47PhotoLoop::Grade()?(Half?13:25):(Half?10:20);
   if(!Check(Print->Grade==TraceGrade,TEXT("the filed original still has its shutter grade")))return;
   if(Stage==80045&&!Check(F.SideLeftThisWeek()>=ExpectedPay&&F.Budget()==PhotoBudget,
      TEXT("trace starts with its full allowance available")))return;
   UE_LOG(LogTemp,Display,TEXT("S47: trace pay stage=%d grade=%d expected=%d before=%d now=%d"),Stage,Print->Grade,ExpectedPay,PhotoBudget,F.Budget());
  }
  if(Stage==80045)
  {
   // PAY-AT-OPS-20261127 (s47.econ.PayAtOps): the print the bench hung unpaid is filed, and OPS's PHOTO PAY pays it once
   if(S47PhotoOwn::PayAtOps())
   {
    TArray<S47PhotoLoop::FFiled> FiledNow;F.FiledPrints(FiledNow);
    if(!Check(FiledNow.Num()==1&&FiledNow[0].Key==PhotoClaimId&&(!bTraceCase||FiledNow[0].Owed==ExpectedPay)&&F.Budget()==PhotoBudget,TEXT("PAY-AT-OPS: the developed print is filed for pay at OPS, nothing paid at the bench")))return;
    if(!Check(F.CanRegisterPhotoEvidence()&&F.PayFiledPrints()==1&&F.Budget()==PhotoBudget+ExpectedPay,FString::Printf(TEXT("PAY-AT-OPS: physical powered OPS pays the filed print once: exactly $%d"),ExpectedPay)))return;
    F.FiledPrints(FiledNow);
    if(!Check(FiledNow.IsEmpty()&&F.PayFiledPrints()==0&&F.Budget()==PhotoBudget+ExpectedPay,TEXT("PAY-AT-OPS: a second PAY FILED PRINTS pays nothing")))return;
   }
   else if(!Check(F.CanRegisterPhotoEvidence()&&F.Director->RegisterPhotoClaim(PhotoClaimId)&&F.Budget()==PhotoBudget+ExpectedPay,FString::Printf(TEXT("physical powered OPS registers developed original and credits exactly $%d"),ExpectedPay)))return;
   if(!Check(!F.Director->RegisterPhotoClaim(PhotoClaimId)&&F.Budget()==PhotoBudget+ExpectedPay,TEXT("repeat registration cannot pay the same incident twice")))return;
   if(bTraceCase)
   {
    const FString Receipt=F.FindingText(TEXT("photo-registration.")+PhotoClaimId);
    if(!Check(Receipt.Contains(FString::Printf(TEXT("Field allowance: $%d."),ExpectedPay))
      &&Receipt.Contains(FString::Printf(TEXT("Total credited: $%d."),ExpectedPay)),TEXT("OPS receipt matches both allowance and cash for the retained trace")))return;
   }
   if(!Restore(TEXT("photo-paid")))return;Go(8005,1);return;
  }
  if(Stage==8005)
  {
   const auto* Original=M->Night->Album->Shots().FindByPredicate([this](const FS47AlbumShot& P){return P.Id==RetainedPhotoId;});
   if(!Check(F.Director->PhotoClaims().Num()==1&&F.Director->PhotoClaims()[0].bPaid&&!F.Director->RegisterPhotoClaim(PhotoClaimId)&&F.Budget()==PhotoBudget+ExpectedPay&&Original&&Original->Url==RetainedPhotoUrl,TEXT("paid claim, original image and exactly-once balance survive Continue")))return;
#if !UE_BUILD_SHIPPING
   if(Payout)
   {
    TArray<S47PhotoLoop::FFiled> Remaining;F.FiledPrints(Remaining);
    if(!Check(ExpectedPay==13&&Remaining.IsEmpty()&&F.SideLeftThisWeek()==47&&F.StandingCounted()==4&&F.CanRegisterPhotoEvidence()
       &&F.PayFiledPrints()==0&&F.CanRegisterPhotoEvidence()&&!F.Director->RegisterPhotoClaim(PhotoClaimId)
       &&F.Budget()==PhotoBudget+ExpectedPay&&F.Debt()==0&&F.SideLeftThisWeek()==47&&F.StandingCounted()==4,
       TEXT("payout: repeated OPS batch and single submission after Continue pay nothing")))return;
    if(!Restore(TEXT("photo-rechecked")))return;
    Go(8006,1);return;
   }
#endif
   Finish(true,TEXT("photographic economy fixture: actual rendered native subject, duplicate guard, physical wet-bench tank/fixer/collection, OPS and exposed/processing/developed/paid disk Continue"));return;
  }
  return;
 }
 if(Stage==0)
 {
  if(Age<3)return;
  FString From;
  if(FParse::Value(FCommandLine::Get(),TEXT("S47FreeformTestFrom="),From))
  {
   if(!Check(M->Flow->bDevRun&&From.StartsWith(TEXT("/tmp/S47-freeform-")),TEXT("field subset requires an isolated developer fixture")))return;
   FString Text;if(!Check(FFileHelper::LoadFileToString(Text,*From),TEXT("previous third-day fixture read for field-only iteration")))return;
   const auto State=S47J::Read(Text);if(!Check(State&&S47J::Str(State,TEXT("sessionMode"))==TEXT("freeform"),TEXT("field fixture retains Freeform identity")))return;
   bFieldResume=true;US47Flow::FStart Start;Start.bDev=true;Start.State=State;M->Flow->StartGame(Start);Go(20,.4);return;
  }
  if(!Check(M->IsFreeform()&&M->Story->ChapterKey==TEXT("freeform"),TEXT("Freeform starts without authored Story controllers")))return;
  if(!Check(F.Day()==1&&F.Budget()==FS47FreeformSession::StartCash&&F.Jobs().Num()==3&&F.Field&&F.Director,TEXT("day one has three jobs, starting budget and physical/director adapters")))return;
  F.Director->Stop();F.OpenOperations();Shot(TEXT("operations"));Go(1,.4);return;
 }
 if(Stage==1)
 {
  M->UI->Close(true);F.SelectJob(JobIndex);const auto P=F.ConsoleProfile();if(!Check(P!=nullptr,TEXT("selected job supplies real receiver profile")))return;
  auto& Rx=M->Story->Rx;Rx.Frequency=P->F;Rx.Azimuth=(P->Az[0]+P->Az[1])/2;Rx.Gain=(P->Gain[0]+P->Gain[1])/2;Rx.Bandwidth=(P->Bw[0]+P->Bw[1])/2;
  // D45-20261110: watch a dish that is on remote (a journey's diagnosed fault or a worn branch may hold dish 2 in place)
  WatchDish=2;for(int32 I=0;I<M->Web->DishCount();++I)if(M->Web->DishRemoteAvailable(I)){WatchDish=I;break;}
  if(JobIndex==1)F.SetAnomaly(true);InitialAz=M->Web->DishAz(WatchDish);InitialEl=M->Web->DishEl(WatchDish);
  if(!Check(!F.StartAcquisition()&&F.PointSelected(),TEXT("receiver cannot acquire before a physical pointing command")))return;
  F.OpenTracking();Go(2,.5);return;
 }
 if(Stage==2)
 {
  if(!Check(FMath::Abs(M->Web->DishAz(WatchDish)-InitialAz)>.01||FMath::Abs(M->Web->DishEl(WatchDish)-InitialEl)>.01,TEXT("actual native antenna encoders move while tracking telemetry is open")))return;
  Shot(TEXT("tracking"));M->UI->Close(true);Go(3,.1);return;
 }
 if(Stage==3)
 {
  if(!F.StartAcquisition())return;
  if(!Check(F.CurrentJob()->Stage==J::Integrating,TEXT("settled actual array permits the timed observation")))return;
  if(!Restore(TEXT("mid-acquisition")))return;F.Director->Stop();Go(4,.4);return;
 }
 if(Stage==4)
 {
  // GAMEPLAY-LOOP-01: the unusual take is kept as it ends, with no chart to fetch and no control to record
  if(JobIndex==1)
  {
   if(F.CurrentJob()->Stage!=J::Recorded)return;
   // RX-ANOMALY-FLOW-20261113: it waits on the receiver's RECORD tab; RETAIN TAKE keeps the page and records the 8-second reference
   if(!Check(F.CurrentJob()->bAnomaly&&!F.CurrentJob()->bPrinted&&FS47FreeformSession::RetainWaits(*F.CurrentJob())&&!F.CanRecordControl()&&F.JobNextAction(*F.CurrentJob()).Contains(TEXT("RECORD TAB, RETAIN THE TAKE")),TEXT("the unusual take waits on the receiver's RECORD tab: ")+F.JobNextAction(*F.CurrentJob())))return;
   if(!Check(F.RetainTake()&&F.CurrentJob()->bPrinted&&!F.CurrentJob()->OriginalPage.IsEmpty()&&F.CurrentJob()->bControl&&F.JobNextAction(*F.CurrentJob()).StartsWith(TEXT("REEL DECK")),TEXT("RETAIN TAKE keeps the original and records its reference; the reel deck is next: ")+F.JobNextAction(*F.CurrentJob())))return;
   M->UI->Close(true);Go(5);return;
  }
  if(F.CurrentJob()->Stage!=J::Chart||F.PrinterProgress()<1)return;
  if(!Check(F.CollectChart()&&F.CurrentJob()->Stage==J::Recorded,TEXT("completed measurement retains an original chart")))return;
  M->UI->Close(true);
  Go(9);return;
 }
 if(Stage==5)
 {
  if(F.AudioDesk) { const FVector P=F.AudioDesk->InteractionPoint(TEXT("ff:audio:original")); M->Player->Place(P.X,P.Z-1.2,0); }
  F.OpenAudio();if(!Check(!F.AudioAction(TEXT("confirm")),TEXT("comparison cannot be granted before actual playback")))return;
  F.AudioAction(TEXT("original"));F.AudioAction(TEXT("play"));Go(6);return;
 }
 if(Stage==6)
 {
  if(F.AudioPlaying())return;
  if(!Check(F.CurrentJob()->OriginalCovered>=18,TEXT("original recording really played through")))return;
  // RX-ANOMALY-FLOW-20261113: one listen no longer confirms it by itself; RETAIN does (Stage 8), the marks filled in when none are set
  if(!Check(!F.CurrentJob()->bAudioReviewed&&FS47FreeformSession::TapeHeard(*F.CurrentJob())&&F.CurrentJob()->ControlCovered==0,TEXT("one listen at the reel deck leaves RETAIN to the operator")))return;
  F.AudioAction(TEXT("original"));Shot(TEXT("audio-comparison"));Go(FParse::Param(FCommandLine::Get(),TEXT("S47ReelShots"))?71:8,.3);return;
 }
 // FIX-20261110: -S47ReelShots stops here with the reel deck panel open, still and then running (pictures only).
 if(Stage==71){F.OpenTapePanel();Go(72,1.2);return;}
 if(Stage==72){Shot(TEXT("reel-panel"));F.AudioAction(TEXT("play"));Go(73,1.6);return;}
 if(Stage==73){Shot(TEXT("reel-panel-playing"));Go(74,.5);return;}
 if(Stage==74){Finish(true,TEXT("Reel deck panel pictures taken; the journey was not continued."));return;}
 if(Stage==8)
 {
  if(!Check(F.AudioAction(TEXT("confirm"))&&F.CurrentJob()->bAudioReviewed&&F.HasFinding(TEXT("pulse-review"))&&F.CurrentJob()->MarkStart>=0&&F.CurrentJob()->MarkEnd>F.CurrentJob()->MarkStart&&F.CurrentJob()->Stage==FS47FreeformSession::EJobStage::Registered&&!F.FeedbackText().Contains(TEXT("Confirm anomaly")),TEXT("RETAIN after the one listen confirms it, marks the ticks and registers it at the deck (REEL-DIRECT-20261114)")))return;
  M->UI->Close(true);if(!Restore(TEXT("reviewed-recordings")))return;F.Director->Stop();Go(9);return;
 }
 if(Stage==9)
 {
  WorkBudget=F.Budget();
  // REEL-DIRECT-20261114: the extra-tick take was registered by RETAIN at the deck; OPS has nothing more to register for it
  if(JobIndex==1){if(!Check(F.CurrentJob()&&F.CurrentJob()->Stage>=FS47FreeformSession::EJobStage::Registered&&!F.RegisterComparison(TEXT("unresolved")),TEXT("the deck's RETAIN registered the supported finding; no second registration")))return;}
  else if(!Check(F.RegisterComparison(TEXT("normal")),TEXT("production registration accepts the supported finding")))return;
  Go(9011);return;
 }
 if(Stage==9011)
 {
  const int32 Before=WorkBudget;
  if(JobIndex==1&&F.PrinterProgress()<1)return;
  if(JobIndex==1)
  {
   if(!Check(F.CollectChart()&&!F.FilePacket(),TEXT("printed packet cannot be filed remotely from the console")))return;
   if(!FileAtBinder())return;
  }
  if(!Check(F.Jobs().IsValidIndex(JobIndex)&&F.Jobs()[JobIndex].bPaid&&F.Budget()==Before+20,TEXT("one completed job receives exactly twenty dollars")))return;
  if(!Check(!F.RegisterComparison(TEXT("normal"))&&F.Budget()==Before+20,TEXT("repeated registration cannot duplicate payment")))return;
  if(!Restore(TEXT("paid-job")))return;F.Director->Stop();
  if(JobIndex<2){if(JobIndex==1)F.SetAnomaly(false);++JobIndex;Go(1);return;}Go(10);return;
 }
 if(Stage==10)
 {
  F.OpenArchive();Shot(TEXT("archive"));Go(11,.4);return;
 }
 if(Stage==11)
 {
  M->UI->Close(true);const int32 Day=F.Day(),Cash=F.Budget();
  if(!Check(F.Rest()&&F.Day()==Day+1&&F.Budget()==Cash,TEXT("rest advances a day without farming payments")))return;
  F.Director->Stop();++DayRuns;
  if(DayRuns<2){Go(11,.3);return;}
  if(!Check(F.Day()==3&&M->Story->ChapterKey==TEXT("freeform"),TEXT("third day continues without Story finale or chapter transition")))return;
  const int32 Photos=M->Night->Album->SaveData()->GetArrayField(TEXT("shots")).Num(),Left=M->Night->Album->Left();
  if(!Check(M->Night->Album->AddFilm(36)&&M->Night->Album->Left()==Left+36&&M->Night->Album->SaveData()->GetArrayField(TEXT("shots")).Num()==Photos,TEXT("loading fresh film preserves all archived photographs")))return;
  if(!Restore(TEXT("third-day")))return;F.Director->Stop();Go(20);return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("S47TubeSwitchTest")))
 {
  if(!M->Player||!M->World||!M->EastWing||!M->Inter||!M->Night||!M->Night->Flashlight||!F.Field||!M->UI)
  {Finish(false,TEXT("missing switch test adapters"));return;}
  if(FScreenshotRequest::IsScreenshotRequested())return;
  const auto* Forced=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.eastwing.TubesTest"));
  if(!Forced||Forced->GetInt()!=0||M->Night->Flashlight->bOn||!F.HasPowerForReactiveLight()
     ||M->Web->Area()!=TEXT("saro")||M->World->Area!=TEXT("saro")||F.Day()!=3)
  {Finish(false,TEXT("requires powered day three SARO, lamp off and no forced tubes"));return;}
  const FString Key=TEXT("eastwing:tube-switch");
  auto Aim=[&](bool Switch)
  {
   const FVector Stand=Switch?FVector(22.9,0,4.05):F.Field->StandPoint(TEXT("ff:bench"));
   const FVector Target=Switch?FVector(22.9,1.30,5.239):F.Field->InteractionPoint(TEXT("ff:bench"));
   M->Player->Place(Stand.X,Stand.Z,0);
   const FVector D=Target-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
   M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
  };
  if(Stage==20)
  {
   if(!Check(bFieldResume&&M->IsFreeform()&&M->EastWing->Built()&&bool(M->Player->OnUse),TEXT("native day three switch ready")))return;
   M->UI->Close(true);Aim(false);Go(860,1.5);return;
  }
  if(Stage==860||Stage==863||Stage==866)
  {
   const bool Lit=Stage==863;
   const auto State=M->EastWing->Save();
   TInlineComponentArray<URectLightComponent*> Lamps(M->Web.Get());
   int32 Total=0,On=0;
   for(auto* L:Lamps)if(IsValid(L)&&L->GetName().StartsWith(TEXT("EastWingLight_")))
   {
    const bool Expect=Lit&&!L->GetName().StartsWith(TEXT("EastWingLight_Garage"));
    if(!L->IsRegistered()||L->IsVisible()!=Expect||!(Expect?L->Intensity>0:L->Intensity==0))
    {Finish(false,TEXT("unexpected tube output: ")+L->GetName());return;}
    ++Total;if(Expect)++On;
   }
   if(!Check(Total==7&&On==(Lit?4:0)&&S47J::Bool(State,TEXT("tubes"),!Lit)==Lit&&!S47J::Bool(State,TEXT("garageTubes"),true)
     &&M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE())==TEXT("ff:bench"),
     FString::Printf(TEXT("ff:bench in ray, %d of %d tubes lit"),On,Total)))return;
   Shot(Stage==860?TEXT("room-off"):Lit?TEXT("room-on"):TEXT("room-restored"));Go(Stage+1,.25);return;
  }
  if(Stage==861||Stage==864){Aim(true);Go(Stage+1,.55);return;}
  if(Stage==862||Stage==865)
  {
   const FString Picked=M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE());
   if(!Check(Picked==Key,TEXT("picked ")+Picked))return;
   M->Player->OnUse(Picked);
   if(!Check(S47J::Bool(M->EastWing->Save(),TEXT("tubes"),Stage!=862)==(Stage==862),TEXT("physical switch changed state")))return;
   Aim(false);Go(Stage+1,3.5);return;
  }
  if(Stage==867){Finish(true,TEXT("PARTIAL east wing switch and bench off/on/off"));return;}
  Finish(false,TEXT("unexpected tube test stage"));return;
 }
 if(Stage==20)
 {
  if(FParse::Param(FCommandLine::Get(),TEXT("S47BenchFeederTest")))
   if(!Check(bFieldResume&&M->IsFreeform()&&F.Day()==3&&F.Field&&F.Director,TEXT("bench and feeder start from day three with physical adapters")))return;
  M->UI->Close(true);F.Director->Stop();M->World->Enter(TEXT("road"));Go(40,.5);return;
 }
 if(Stage==40)
 {
  if(M->World->bBusy)return;
  // Use the existing road-parking identity and its authored, level diner lot.
  // Walking between this fixture and the shop remains an explicit placement.
  M->World->PlaceTruck(TEXT("diner"));M->World->Enter(TEXT("diner"));
  const FVector P=F.Field->InteractionPoint(TEXT("ff:shop"));M->Player->Place(P.X,P.Z-1.3,0);
  Go(41,.6);return;
 }
 if(Stage==41)
 {
  const FVector Shelf=F.Field->InteractionPoint(TEXT("ff:shelf:fuse"));
  M->Player->Place(Shelf.X,Shelf.Z-1,0);F.Field->Use(TEXT("ff:shelf:fuse"));
  const FVector Counter=F.Field->InteractionPoint(TEXT("ff:shop"));
  M->Player->Place(Counter.X,Counter.Z-1.3,0);
  if(!Check(F.Field->Purchase(TEXT("fuse")),TEXT("physical shelf selection and gas-station purchase create a paid parcel")))return;
  if(!Check(F.Field->ParcelStage()==1,TEXT("purchased supplies remain at the shop until collected")))return;
  F.Field->Use(TEXT("ff:parcel"));
  if(!Check(F.Field->ParcelStage()==2,TEXT("parcel collected into a single authoritative carried state")))return;
  if(!Restore(TEXT("carried-purchase")))return;F.Director->Stop();Go(42,.4);return;
 }
 if(Stage==42)
 {
  if(!Check(F.Field->ParcelStage()==2,TEXT("physical purchase survives ordinary Continue without duplication")))return;
  const FVector P=F.Field->InteractionPoint(TEXT("ff:cargo"));M->Player->Place(P.X+1.4,P.Z,0);
  UE_LOG(LogTemp,Display,TEXT("S47 cargo fixture: player %.3f %.3f floor %.3f, rack %.3f %.3f %.3f, area %s vehicle %s"),M->Player->Pos.X,M->Player->Pos.Z,M->Player->FloorY,P.X,P.Y,P.Z,*M->World->Area,*M->World->ServicePlace());
  F.Field->Use(TEXT("ff:cargo"));
  if(!Check(F.Field->ParcelStage()==3,TEXT("carried purchase is secured as physical truck cargo")))return;
  if(!Restore(TEXT("loaded-cargo")))return;F.Director->Stop();Go(421,.4);return;
 }
 if(Stage==421)
 {
  if(!Check(F.Field->ParcelStage()==3,TEXT("loaded cargo survives ordinary Continue")))return;
  M->World->Enter(TEXT("saro"));Go(422,.4);return;
 }
 if(Stage==422)
 {
  if(M->World->bBusy)return;M->World->PlaceTruck(TEXT("saro"));
  const FVector P=F.Field->InteractionPoint(TEXT("ff:cargo"));M->Player->Place(P.X+1.4,P.Z,0);
  F.Field->Use(TEXT("ff:cargo"));
  if(!Check(F.Field->ParcelStage()==3&&M->UI->Modal(),TEXT("the loaded rack opens its panel instead of emptying itself")))return;
  F.Field->UnloadFromRack();M->UI->Close(true);
  if(!Check(F.Field->ParcelStage()==2,TEXT("truck cargo must be unloaded before physical bench delivery")))return;
  Go(43,.3);return;
 }
 if(Stage==43)
 {
  if(M->World->bBusy)return;
  const FVector Stand=F.Field->StandPoint(TEXT("ff:bench"));M->Player->Place(Stand.X,Stand.Z,0);
  const FVector P=F.Field->InteractionPoint(TEXT("ff:bench"));
  const FVector D=P-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
  M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
  Snapshot=F.Field->Save();F.Field->Stop();Go(431,6.0);return;
 }
 // Retain each unlit capture. Repeat with the player's own lamp so the surface and equipment can be inspected.
 if(Stage==831||Stage==833||Stage==834)
 {
  if(FScreenshotRequest::IsScreenshotRequested())return;
  if(!Check(M->Night&&M->Night->Flashlight&&!M->Night->Flashlight->bOn&&M->Night->Flashlight->Toggle(),TEXT("work area inspection switches on the carried lamp")))return;
  Go(Stage+10,.45);return;
 }
 if(Stage==841||Stage==843||Stage==844)
 {
  if(!Check(M->Night->Flashlight->bOn&&M->Night->Flashlight->Intensity()>0,TEXT("work area inspection has native flashlight illumination")))return;
  Shot(Stage==841?TEXT("bench-before-lit"):Stage==843?TEXT("bench-after-lit"):TEXT("service-bench-lit"));
  Go(Stage+10,.2);return;
 }
 if(Stage==851||Stage==853||Stage==854)
 {
  if(FScreenshotRequest::IsScreenshotRequested())return;
  if(!Check(M->Night->Flashlight->Toggle()&&!M->Night->Flashlight->bOn,TEXT("work area inspection returns the carried lamp to off")))return;
  Go(Stage==851?432:Stage==853?44:440,.3);return;
 }
 if(Stage==431){Shot(TEXT("bench-before"));Go(831,.2);return;}
 if(Stage==432){F.Field->Begin(Snapshot);Go(433,2.0);return;}
 if(Stage==433)
 {
  const FString Picked=M->Inter?M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE()):FString();
  if(!Check(Picked==TEXT("ff:bench"),TEXT("rebuilt calibration bench is in the interaction ray: ")+Picked))return;
  Shot(TEXT("bench-after"));Go(833,.2);return;
 }
 if(Stage==44)
 {
  const int32 Before=F.InventoryCount(TEXT("fuse"));F.Field->Use(TEXT("ff:bench"));
  if(!Check(F.Field->ParcelStage()==2&&F.InventoryCount(TEXT("fuse"))==Before,TEXT("calibration bench cannot unpack a supply parcel remotely from garage receiving")))return;
  ShopFuses=Before;
  const FVector Receiving=F.Field->InteractionPoint(TEXT("ff:delivery"));
  M->Player->Place(Receiving.X,Receiving.Z+1.5,0);
  // Match the scaled receiving tabletop used by FreeformReceivingLabel, below the logical interaction point.
  const FVector Target=Receiving+FVector(0,.9325*1.2/1.8-.90,0);
  const FVector D=Target-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
  M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
  Go(434,.3);return; // allow the walker camera to follow the move into receiving
 }
 if(Stage==434)
 {
  const FString Picked=M->Inter?M->Inter->Pick(M->Player->EyeUE(),M->Player->ForwardUE()):FString();
  if(!Check(Picked==TEXT("ff:delivery"),TEXT("receiving table is in the interaction ray: ")+Picked))return;
  const int32 Before=ShopFuses;F.Field->Use(Picked);
  if(!Check(F.Field->ParcelStage()==0&&F.InventoryCount(TEXT("fuse"))==Before+1,TEXT("physical garage receiving unpacks one purchased part into persistent stock")))return;
  F.Field->Use(TEXT("ff:delivery"));M->UI->Close(true);
  if(!Check(F.InventoryCount(TEXT("fuse"))==Before+1,TEXT("repeated garage receiving use does not duplicate delivered supplies")))return;
  Shot(TEXT("service-bench"));Go(834,.2);return;
 }
 if(Stage==440)
 {
  // Explicit authorization/prepared-device fixture, not a naturally concluded case or field recording.
  // Exercise production station callbacks and the native checkout button, then restore the session.
  const auto Before=S47J::Read(S47J::Write(F.Save()));
  const auto Fixture=S47J::Read(S47J::Write(Before));
  auto Cases=S47J::Obj(Fixture,TEXT("cases"));auto Access=S47J::Strs(Cases,TEXT("access"));
  Access.AddUnique(TEXT("access.fieldlogger"));S47J::Set(Cases,TEXT("access"),Access);
  FS47FieldLogger Device;Device.bLoanIssued=true;Device.Checkouts=1;Device.Returns=1;Device.Assembly=3;Device.Calibration=3;Device.bCalibrated=true;Device.Battery=FS47FieldLogger::Capacity;
  FS47FieldLogger::FTape Tape;Tape.Id=TEXT("fieldlogger01.tape1");Tape.Day=1;Tape.Start=100;Tape.End=220;Tape.Seconds=120;Tape.Offset=2.4;Tape.Levels={.2,.4};Tape.bRetrieved=true;
  Device.Tapes.Add(Tape);Device.Serial=1;
  S47J::Set(S47J::Obj(Fixture,TEXT("field")),TEXT("fieldlogger"),Device.Save());F.Begin(Fixture,F.Lethal());
  auto Place=[&](const TCHAR* Id){const FVector P=F.Field->StandPoint(Id);M->Player->Place(P.X,P.Z,0);M->UI->Close(true);};
  auto OriginalIntact=[&](){const auto& L=F.Field->FieldLogger();return L.Serial==1&&L.Tapes.Num()==1&&L.Tapes[0].Id==Tape.Id&&L.Tapes[0].Levels==Tape.Levels&&L.Tapes[0].Start==Tape.Start&&L.Tapes[0].End==Tape.End&&L.Tapes[0].Seconds==Tape.Seconds&&L.Tapes[0].Offset==Tape.Offset&&L.Tapes[0].bRetrieved&&!L.Tapes[0].bCompared;};
  Place(TEXT("ff:depot"));
  if(!Check(F.Field->LoggerAccess()&&!F.Field->LoggerAction(TEXT("take"))&&F.Field->ParcelStage()==0,TEXT("issued logger is not collected again from the depot")))return;
  Place(TEXT("ff:depot"));
  if(!Check(!F.Field->LoggerAction(TEXT("compare")),TEXT("depot cannot compare field originals")))return;
  Place(TEXT("ff:bench"));F.Field->Use(TEXT("ff:bench"));
  TArray<TSharedRef<SButton>> Buttons;const auto Modal=M->Hud?M->Hud->ModalWidget():nullptr;
  if(Modal)PhotoButtons(Modal.ToSharedRef(),TEXT("Take the field logger"),Buttons);
  if(!Check(Buttons.Num()==1&&Buttons[0]->IsEnabled(),TEXT("calibration bench exposes one enabled native logger collection button")))return;
#if !UE_BUILD_SHIPPING
  Buttons[0]->SimulateClick();
#else
  Finish(false,TEXT("native logger checkout test requires development build"));return;
#endif
  if(!Check(F.Field->ParcelStage()==2&&F.Field->ParcelItem()==TEXT("fieldlogger")&&!F.Field->LoggerAction(TEXT("take"))&&OriginalIntact(),TEXT("native checkout carries one logger; duplicate checkout preserves retained tape")))return;
  Place(TEXT("ff:depot"));F.Field->Use(TEXT("ff:depot"));
  if(!Check(F.Field->ParcelStage()==2&&OriginalIntact(),TEXT("wrong-station depot return is rejected without losing logger or original")))return;
  Place(TEXT("ff:bench"));F.Field->Use(TEXT("ff:bench"));
  if(!Check(F.Field->ParcelStage()==0&&F.Field->ParcelItem().IsEmpty()&&OriginalIntact(),TEXT("calibration bench accepts return with original tape identity and samples intact")))return;
  F.Field->Use(TEXT("ff:bench"));M->UI->Close(true);
  const auto Returned=S47J::Read(S47J::Write(F.Field->Save()));F.Field->Begin(Returned);
  if(!Check(F.Field->ParcelStage()==0&&OriginalIntact(),TEXT("repeat bench use and JSON restore do not duplicate logger or alter original tape")))return;
  Place(TEXT("ff:bench"));
  if(!Check(F.Field->LoggerAction(TEXT("compare"))&&OriginalIntact(),TEXT("bench comparison opens but incomplete fixture tape cannot establish a valid comparison")))return;
  M->UI->Close(true);F.Begin(Before,F.Lethal());Go(441,.3);return;
 }
 if(Stage==441)
 {
  // QUICK-REPAIR-20261124: stages 44-47 walk the stepwise cabinet (E opens, E mounts and closes), so the old flow is held here
  if(IConsoleVariable* QuickCv=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.loop.QuickRepair")))QuickCv->Set(0,ECVF_SetByCode);
  if(!F.Field->HasArrayFault())F.Field->TriggerServiceFault(true);
  F.Field->DiagnoseService();const FVector P=F.Field->InteractionPoint(TEXT("ff:service"));M->Player->Place(P.X-1.4,P.Z,0);Go(45,.4);return;
 }
 if(Stage==45)
 {
  if(!Check(F.Field->HasArrayFault()&&F.Field->ServiceStage()==2,TEXT("diagnosis identifies a real remotely unavailable antenna")))return;
  F.Field->Use(TEXT("ff:service"));
  if(!Check(F.Field->ServiceStage()==4,TEXT("local isolation and actual hatch opening precede replacement")))return;
  const FVector P=F.Field->InteractionPoint(TEXT("ff:service"));
  const FVector D=P-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
  M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
  Go(451,6.0);return;
 }
 if(Stage==451){Shot(TEXT("service-open"));Go(452,.3);return;}
 if(Stage==452)
 {
  if(!Restore(TEXT("service-open")))return;F.Director->Stop();Go(46,.3);return;
 }
 if(Stage==46)
 {
  const FVector P=F.Field->InteractionPoint(TEXT("ff:service"));M->Player->Place(P.X-1.4,P.Z,0);
  if(!Check(F.Field->ServiceStage()==4,TEXT("open service hatch persists after disk/Flow restore")))return;
  F.Field->Use(TEXT("ff:service"));F.Field->Use(TEXT("ff:service"));
  if(!Check(F.Field->ServiceStage()==7,TEXT("stock relay is mounted, hatch closed and physical local test started")))return;
  InitialAz=M->Web->DishAz(2);Go(47);return;
 }
 if(Stage==47)
 {
  if(F.Field->ServiceStage()!=9)return;
  if(!Check(!F.Field->HasArrayFault()&&M->Web->DishRemoteAvailable(2)&&FMath::Abs(M->Web->DishAz(2)-InitialAz)<=.1,TEXT("native local movement returns to its initial encoder angle and restores remote service")))return;
  if(!Restore(TEXT("service-complete")))return;F.Director->Stop();Go(48,.4);return;
 }
 if(Stage==48)
 {
  M->Player->Place(0,-2.1,0);Go(49,.4);return;
 }
 if(Stage==49)
 {
  // World transaction/repair fixtures are exercised separately in the same live world.
  if(!Check(F.Field!=nullptr,TEXT("physical supply world remains attached after multi-day Continue")))return;
  const auto Events=FS47FreeformDirector::EventIds();
  if(!Check(Events.Num()==31&&Events.Contains(TEXT("farm_lights"))&&Events.Contains(TEXT("town_lights"))&&Events.Contains(TEXT("dusk_orb"))&&Events.Contains(TEXT("roomlight_return"))&&Events.Contains(TEXT("feeder_presence"))&&Events.Contains(TEXT("array_presence")),TEXT("director exposes twenty-eight authored events, the room-light incident and both physical service-site encounters")))return;
  F.TestAdvance(86400.);F.Director->Begin(nullptr);Go(21);return;
 }
 if(Stage==21)
 {
  auto Ids=FS47FreeformDirector::EventIds();
  Ids.Remove(TEXT("dusk_orb")); // S47DuskOrbTest owns the native photographic journey.
  Ids.RemoveAll([](const FString& Id){return S47SmallHints::Is(Id);}); // Foley with no state of their own, and one opens a door the later fixtures expect shut. F10's sweep starts them.
  Ids.Remove(TEXT("roomlight_return")); // Requires a real OFF input and departure; S47ReactiveLightTest owns that journey.
  // array_presence needs a healthy array; s03_failure leaves a fault, so stage the encounter first.
  Ids.Remove(TEXT("array_presence"));Ids.Insert(TEXT("array_presence"),FMath::Max(0,Ids.IndexOfByKey(FString(TEXT("s03_failure")))));
  if(EventIndex>=Ids.Num()){Go(30);return;}
  // Site encounters are anchored to their real apparatus: the remote feeder is on the road site,
  // every other event on the SARO yard. Load the correct site first, then stand at its anchor.
  const FString Site=Ids[EventIndex]==TEXT("feeder_presence")?TEXT("road"):Ids[EventIndex]==TEXT("town_lights")?TEXT("diner"):TEXT("saro");
  if(M->Web->Area()!=Site){M->World->Enter(Site);Go(21,.6);return;}
  if(Ids[EventIndex]==TEXT("feeder_presence")||Ids[EventIndex]==TEXT("array_presence"))
  {const FVector P=F.Field->InteractionPoint(Ids[EventIndex]==TEXT("feeder_presence")?TEXT("ff:feeder"):TEXT("ff:service"));M->Player->Place(P.X,P.Z+4.,0);}
  else if(Ids[EventIndex]==TEXT("town_lights"))M->Player->Place(7995,2250,0); // Far enough up the street not to scatter them at once.
  else M->Player->Place(0,-1.2,PI);
  if(Ids[EventIndex]==TEXT("close_pass"))F.SpendTime(13*3600.); // native night presentation, not a naturally scheduled roll
  if(!F.Director->Force(Ids[EventIndex]))
  {
   UE_LOG(LogTemp,Warning,TEXT("S47 Freeform event fixture %s refused: held=%d modal=%d worldBusy=%d mode=%d paused=%d area=%s arrayFault=%d individuals=%d nativeBody=%d active=%s"),*Ids[EventIndex],F.Held(),M->ModalOpen(),M->World&&M->World->bBusy,int32(M->Mode),M->bPausedByMenu,*M->Web->Area(),F.Field&&F.Field->HasArrayFault(),
    M->Night&&M->Night->Glimpses?M->Night->Glimpses->Individuals().Num():-1,M->Night&&M->Night->Glimpses&&M->Night->Glimpses->HasNativeBody(),*F.Director->ActiveEvent());
   Check(false,TEXT("explicit native event fixture starts: ")+Ids[EventIndex]);return;
  }
  bCarRoundTrip=false;PoseForEvent();
  Go(22,Ids[EventIndex]==TEXT("observer")||Ids[EventIndex]==TEXT("service_presence")?12.:Ids[EventIndex]==TEXT("close_pass")?3.:.6);return;
 }
 if(Stage==22)
 {
  if(!Check(!F.Director->ActiveEvent().IsEmpty(),TEXT("event owns a persisted running state")))return;
  const FString Id=F.Director->ActiveEvent();
  if(Id==TEXT("empty_car")||Id==TEXT("landing_trace")||Id==TEXT("response_lights")||Id==TEXT("flyover")||Id==TEXT("close_pass")||Id==TEXT("farm_lights")||Id==TEXT("town_lights"))
   if(!Check(F.Director->PhysicalObjectPresented(),TEXT("event presents actual visible native render components: ")+Id))return;
  if(Id==TEXT("empty_car")&&!bCarRoundTrip){bCarRoundTrip=true;M->World->Enter(TEXT("diner"));Go(222,.4);return;}
  Shot(FString::Printf(TEXT("event-%02d"),EventIndex));
  if(F.Director->ActiveEvent()==TEXT("observer")||F.Director->ActiveEvent()==TEXT("service_presence"))
   if(!Check(M->Night&&M->Night->Glimpses&&!M->Night->Glimpses->Individuals().IsEmpty(),TEXT("controlled encounter has a real native individual after its warning")))return;
  if(F.Director->ActiveEvent()==TEXT("feeder_fault"))
  { Go(224,.15);return; } // finish the SARO frame before unloading this site
  if(F.Director->ActiveEvent()==TEXT("wrong_source")||F.Director->ActiveEvent()==TEXT("time_disagreement")||F.Director->ActiveEvent()==TEXT("duplicate_print"))
  { Go(60);return; }
  if(F.Director->ActiveEvent()==TEXT("landing_trace"))
  {
   const FVector P=F.Director->EventAnchor();M->Player->Place(P.X-1.5,P.Z,0);
   const FVector D=P-FVector(M->Player->Pos.X,M->Player->FloorY+M->Player->Eye,M->Player->Pos.Z);
   M->Player->Yaw=FMath::Atan2(-D.X,-D.Z);M->Player->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
   Go(23,.4);return;
  }
  Go(221,.4);return; // render the requested image before changing/restoring this event
 }
 if(Stage==224)
 {
  if(FScreenshotRequest::IsScreenshotRequested())return;
  M->World->Enter(TEXT("road"));
  const FVector P=F.Field->InteractionPoint(TEXT("ff:feeder"));M->Player->Place(P.X-1.4,P.Z,0);
  Go(90,.4);return;
 }
 if(Stage==222)
 {
  if(!Check(!F.Director->PhysicalObjectPresented(),TEXT("active physical incident is hidden and unqueryable outside its scene")))return;
  M->World->Enter(TEXT("saro"));Go(223,.4);return;
 }
 if(Stage==223){PoseForEvent();Go(22,.3);return;}
 if(Stage==221)
 {
  if(F.Director->ActiveEvent()==TEXT("empty_car"))
  {
   const FVector P=F.Director->EventAnchor();M->Player->Place(P.X-2.8,P.Z+1.,0);F.Director->Use(TEXT("ff:event-check"));
   if(!Check(F.HasFinding(TEXT("empty_car")),TEXT("physical empty-car inspection retains its independent field record")))return;
  }
  if(F.Director->ActiveEvent()==TEXT("extra_pulse")||F.Director->ActiveEvent()==TEXT("observer")||F.Director->ActiveEvent()==TEXT("service_presence"))
  {
   const FString Id=F.Director->ActiveEvent();if(!Restore(TEXT("active-event")))return;
   if(!Check(F.Director->ActiveEvent()==Id,TEXT("same event resumes from disk instead of rerolling")))return;
  }
  F.Director->Stop();F.Director->Begin(nullptr);++EventIndex;Go(21,.3);return;
 }
 if(Stage==23)
 {
  if(!Check(F.Director->PhysicalObjectPresented(),TEXT("field photograph requires the still-visible native sample")))return;
  M->FieldCamera->Raise(true);M->FieldCamera->Sync();const FS47AlbumShot Photo=M->Night->Album->Expose();M->FieldCamera->Raise(false);
  if(!Check(!Photo.Id.IsEmpty()&&!Photo.Url.IsEmpty(),TEXT("native camera renders and retains the actual physical trace")))return;
  F.Director->Use(TEXT("ff:event-sample"));
  if(!Check(F.InventoryCount(TEXT("fragment"))==1&&F.HasFinding(TEXT("landing_trace")),TEXT("photographed trace becomes one retained physical sample")))return;
  const FVector WrongBench=F.Field->StandPoint(TEXT("ff:bench"));M->Player->Place(WrongBench.X,WrongBench.Z,0);
  if(!Check(!F.Field->AnalyzeSample(),TEXT("calibration bench cannot start analysis at the separate test lab")))return;
  const FVector P=F.Field->StandPoint(TEXT("ff:sample"));M->Player->Place(P.X,P.Z,0);Go(24,.3);return;
 }
 if(Stage==24)
 {
  if(!Check(F.Field->AnalyzeSample(),TEXT("physical sample analysis starts at the test-lab sample station")))return;
  Go(241,.7);return;
 }
 if(Stage==241)
 {
  if(!Restore(TEXT("sample-analysis-running")))return;
  if(!Check(!F.HasFinding(TEXT("sample-analysis"))&&F.InventoryCount(TEXT("fragment"))==0,TEXT("in-progress sample analysis restores without early completion or a duplicated loose sample")))return;
  Go(25);return;
 }
 if(Stage==25)
 {
  if(!F.HasFinding(TEXT("sample-analysis")))return;
  if(!Check(F.InventoryCount(TEXT("archived_fragment"))==1&&!F.Field->AnalyzeSample(),TEXT("timed analysis seals the original and cannot duplicate evidence")))return;
  F.Director->Stop();F.Director->Begin(nullptr);++EventIndex;Go(21,.3);return;
 }
 if(Stage==60)
 {
  int32 Pending=INDEX_NONE;
  for(int32 I=0;I<F.Jobs().Num();++I){const auto& Job=F.Jobs()[I];if(Job.Day==F.Day()&&Job.Slot==1&&Job.Stage<=J::Pointed){Pending=I;break;}}
  if(!Check(Pending!=INDEX_NONE&&F.SelectJob(Pending),TEXT("investigation selects its available pulsar or incident job through OPS")))return;
  const auto P=F.ConsoleProfile();if(!Check(P&&F.CurrentJob(),TEXT("instrument anomaly supplies a retained observation job")))return;
  auto& Rx=M->Story->Rx;Rx.Frequency=P->F;Rx.Azimuth=(P->Az[0]+P->Az[1])/2;Rx.Gain=(P->Gain[0]+P->Gain[1])/2;Rx.Bandwidth=(P->Bw[0]+P->Bw[1])/2;
  if(!Check(F.PointSelected(),TEXT("specialized investigation commands its actual array pointing")))return;
  Go(61);return;
 }
 if(Stage==61){if(!F.StartAcquisition())return;Go(62);return;}
 if(Stage==62)
 {
  if(F.CurrentJob()->Stage!=J::Chart||F.PrinterProgress()<1)return;
  if(!Check(F.CollectChart(),TEXT("specialized observation retains its physical original")))return;
  M->UI->Close(true);
  if(!Check(F.StartControl(),TEXT("retained original precedes its distinct measured instrument control")))return;
  Go(63);return;
 }
 if(Stage==63)
 {
  if(F.CurrentJob()->ControlAt<8)return;
  const auto* Job=F.CurrentJob();const FString Id=Job->Phenomenon;
  if(Id==TEXT("wrong_source"))
   if(!Check(Job->bBeamVerified&&Job->BeamAz.Num()==3&&Job->BeamAmplitude.Num()==3,TEXT("three real settled adjacent-beam samples precede off-source evidence")))return;
  if(Id==TEXT("time_disagreement"))
   if(!Check(Job->bClockMeasured&&FMath::Abs(Job->ReceiverClock-Job->ReferenceClock)>1&&FMath::Abs(Job->ControlReceiverClock-Job->ControlReferenceClock)>1,TEXT("independent clock readbacks establish the actual repeated disagreement")))return;
  if(Id==TEXT("duplicate_print")&&F.PrinterProgress()<1)return;
  if(Id==TEXT("duplicate_print"))
   if(!Check(F.CollectChart()&&F.CurrentJob()->bDuplicateCollected&&F.CurrentJob()->OriginalPage!=F.CurrentJob()->DuplicatePage,TEXT("a separate collected duplicate differs from the preserved original")))return;
  if(!Restore(TEXT("measured-")+Id))return;
  Go(64,.3);return;
 }
 if(Stage==64)
 {
  const FString Id=F.CurrentJob()->Phenomenon;
  if(!Check(F.CompareInstrument(),TEXT("measured distinct instrument comparison survives Continue: ")+Id))return;
  const FString Conclusion=Id==TEXT("wrong_source")?TEXT("off_source"):Id==TEXT("time_disagreement")?TEXT("timing_path"):TEXT("duplicate_mismatch");
  if(!Check(F.RegisterComparison(Conclusion),TEXT("supported instrument finding is registered: ")+Id))return;
  Go(641);return;
 }
 if(Stage==641)
 {
  const FString Id=F.CurrentJob()->Phenomenon;
  if(F.PrinterProgress()<1)return;
  if(!Check(F.CollectChart(),TEXT("registered instrument packet finishes physical feed: ")+Id))return;
  if(!FileAtBinder())return;
  F.OpenArchive();Shot(TEXT("comparison-")+Id);Go(65,.3);return;
 }
 if(Stage==65)
 {
  M->UI->Close(true);F.Director->Stop();F.Director->Begin(nullptr);++EventIndex;Go(21,.3);return;
 }
 if(Stage==90)
 {
  if(M->World->bBusy||F.PowerSagging())return; // M1-POWERFELT-20261122: the lights sag about 1.2 s before the cut
  if(!Check(F.PowerFault()&&!M->Story->Rx.bPowered,TEXT("feeder incident cuts the actual receiver circuit before physical repair")))return;
  const FVector P=F.Field->InteractionPoint(TEXT("ff:feeder"));M->Player->Place(P.X-1.4,P.Z,0);Go(901,.6);return;
 }
 if(Stage==901)
 {
  F.Field->Use(TEXT("ff:feeder"));F.Field->Use(TEXT("ff:feeder"));F.Field->Use(TEXT("ff:feeder"));F.Field->Use(TEXT("ff:feeder"));
  if(!Check(S47J::Num(F.Field->Save(),TEXT("feeder"))==4,TEXT("physical feeder exchange reaches its enclosed timed test")))return;
  Go(91);return;
 }
 if(Stage==91)
 {
  if(F.PowerFault()||!M->Story->Rx.bPowered)return;
  if(!Check(!F.PowerFault()&&M->Story->Rx.bPowered,TEXT("physical feeder isolation, replacement and timed test restore actual receiver supply")))return;
  if(!Restore(TEXT("feeder-repaired")))return;M->World->Enter(TEXT("saro"));M->Player->Place(0,-1.2,PI);Go(92,.6);return;
 }
 if(Stage==92)
 {
  if(!Check(!F.PowerFault(),TEXT("repaired feeder remains powered after ordinary Continue")))return;
  if(FParse::Param(FCommandLine::Get(),TEXT("S47BenchFeederTest")))
  {
   Finish(true,TEXT("PARTIAL bench and feeder through restored power"));return;
  }
  F.Director->Stop();F.Director->Begin(nullptr);++EventIndex;Go(21,.3);return;
 }
 if(Stage==30)
 {
  const int32 Findings=F.FindingCount(),Cash=F.Budget();F.Recover(TEXT("isolated contact fixture"));
  if(!Check(!F.Dead()&&F.Budget()==Cash&&F.FindingCount()>=Findings,TEXT("standard local recovery retains secured evidence and budget")))return;
  if(!Restore(TEXT("local-recovery")))return;Go(31,.3);return;
 }
 if(Stage==31)
 {
  auto Saved=F.Save();S47J::Set(Saved,TEXT("lethal"),true);F.Begin(Saved,true);F.Recover(TEXT("isolated lethal fixture"));
  if(!Check(F.Dead(),TEXT("optional lethal consequence records death instead of local recovery")))return;
  // Restore the living snapshot; never save the dead session over it.
  Finish(true);return;
 }
}
