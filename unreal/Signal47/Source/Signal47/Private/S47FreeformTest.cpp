#include "S47FreeformTest.h"
#include "S47FreeformTestInternal.h"

namespace S47FreeformTestLocal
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

using namespace S47FreeformTestLocal;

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
	const auto MakeCtx = [&](bool bStepPayout)
	{
		return FS47FreeformTestCtx{
			Dt, bStepPayout, M, bOriginalsTab, bStatusTab, WatchDish, bInit, bDone,
			bFieldResume, bCarRoundTrip, Stage, Restores, JobIndex, EventIndex,
			DayRuns, TripHoldSamples, Age, At, Hold, InitialAz, InitialEl,
			Root, PhotoClaimId, RetainedPhotoId, RetainedPhotoUrl, PhotoEvent,
			CameraShots, CameraFilm, OpsNavStep, ServiceTrial, ServiceBefore,
			ServiceRelays, ServiceMoved, ServiceTarget, OpsModal, ShopCash,
			ShopFuses, ShopRelays, ShopDelivered, ShopCargo, ShopClick,
			PhotoBudget, PrinterBudget, WorkBudget, PrinterHeld, PrinterId,
			PrinterOriginal, PrinterStamp, GuidanceExpected, TutorialId, Snapshot,
			RestorePatch, Evidence,
			[this](bool Good, const FString& Text) { return Check(Good, Text); },
			[this](int32 Next, double Delay) { Go(Next, Delay); },
			[this](const FString& Name) { return Restore(Name); },
			[this]() { return FileAtBinder(); },
			[this]() { PoseForEvent(); },
			[this]() { return PosePhotoFigure(); },
			[this](const FString& Label, const FS47AlbumShot& Photo) { LogPhotoFrame(Label, Photo); },
			[this](const FString& Name) { Shot(Name); },
			[this](bool Good, const FString& Why) { Finish(Good, Why); }
		};
	};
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
	if (FParse::Param(FCommandLine::Get(), TEXT("S47TickerLiveTest")))
	{
		FS47FreeformTestCtx Ctx = MakeCtx(Payout);
		RunTickerLiveTest(Ctx);
		return;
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
  S47LoopTest::SetPartsAtHand(false); // PARTS-AT-HAND-20261124: the shop, service, mail, broke, rescue and array wear journeys walk the old supply steps (the parcel collected, carried, loaded, unpacked at GARAGE RECEIVING; parts from the pouch only); the new rule is in FS47FreeformWorld::PartsSelfTest
  S47LoopTest::SetShopClear(false); // SHOP-CLEAR-20261125: these journeys press the old counter's keys by their labels ("drive relay / $25"); the plain list is checked by S47ShopClear::SelfTest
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
#if !UE_BUILD_SHIPPING
	FS47FreeformTestCtx Ctx = MakeCtx(Payout);
#else
	FS47FreeformTestCtx Ctx = MakeCtx(false);
#endif
	StepCases(Ctx);
}
