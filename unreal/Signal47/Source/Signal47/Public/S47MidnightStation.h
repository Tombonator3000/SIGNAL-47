#pragma once
#include "CoreMinimal.h"
#include <array>
#include "S47MidnightCrew.h"
#include "S47MidnightProducts.h"

struct FS47MidnightStockTake;
class FS47MidnightShelves;
class US47Main;
class UPrimitiveComponent;
class UStaticMeshComponent;
struct FHitResult;
class FS47MidnightCounter;
enum class ES47MapPacket : uint8;
enum class ES47BasketOutcome;
// ServedCopy (G-01, s47.caliche.CopyLeavesWrong): a copy rung up at the till walks to the refuse hopper instead of the road.
enum class ES47CheckoutDeparture : uint8 { WalkOut, ShotLocal, ShotCopy, ServedCopy };
enum class ES47CountyReply : uint8 { Unanswered, Pickup, Watch };

// The bonus clerk's world at the actual Caliche gas station. Coordinates use web metres, y up.
struct FS47MidnightReview;
struct FS47RestlessCard; // S5 Restless
namespace S47MidnightOdd { struct FCard; } // S3 Odd
namespace S47MidnightBinPile { struct FCard; } // BINPILE

class FS47MidnightStation
{
public:
	explicit FS47MidnightStation(US47Main* InMain);
	~FS47MidnightStation();
	void Start();
	void Stop();
	// ONE-STATION-20261208 (s47.look.OneStation.Fixtures, S47OneStation.h): the station's fixed things as static dressing outside the
	// Night Shift (no shift, no use; a station whose night runs is left alone); Undress takes exactly those down
	// (bGoods: the goods as units with their labels too; only on the stripped station, whose baked goods the units stand for)
	void Dress(bool bGoods = true);
	void Undress();
	bool Dressed() const;
	/** INT-D321: each frame while dressed (S47OneStation): its swaps stepped, the cube mop hidden while the back rooms' modelled one shows */
	void StepDressed();
	/** every floor point the night's figures and the clerk use in the shop and the yard (marks' stands, the hunter's seeds and patrol,
	 *  the customers' points, the tokens where they lie), three x and z as the code uses them now: the ONE-STATION self-test */
	static void ForEachPoint(TFunctionRef<void(const TCHAR* Name, const FVector2D& At)> Visit);
	void Arrive(int32 Appearance, int32 ObservedTagIndex, ES47MapPacket Packet, int32 ShelfRequest);
	void RemoveMapPacket();
	void ShowDriverTurn(bool bWrongWay);
	void Depart(ES47CheckoutDeparture Outcome);
	// S1 TrueForm (S47MidnightTurn, s47.caliche.TrueForm): after Depart(WalkOut) of a refused copy with Proven tells checked, from night 5
	// the copy turns at the till instead of walking. True: it turns. TurnHoldsQueue: the next customer waits while the form is inside.
	bool TurnAtTill(int32 Night, int32 Proven);
	bool TurnHoldsQueue() const;
	bool SidearmInReach() const;
	void TakeSidearm();
	void ReturnSidearm();
	bool StartReload();
	bool Armed() const;
	bool HandsFreeForCarrier() const;
	FString HeldItemLabel() const;
	FString PaperPrompt(bool Available, UPrimitiveComponent** Target=nullptr) const;
	bool UsePaper(bool Available);
	bool TossPaper();
#if !UE_BUILD_SHIPPING
	UPrimitiveComponent* PaperForTest(int32 Index) const;
#endif
	void OpenAnimalTransferDoor();
	static bool VisibleSurface(US47Main* M, const FVector& From, const FVector& To, FHitResult& Hit, bool bRequireClearPath=false);
	// EASY-USE (s47.caliche.EasyUse): while one of these is alive (the shift's and the station's Prompt and Use), VisibleSurface lets a
	// prompt pass the hidden old parts the model lift stands in for (as d317), except the back doors' own cubes, which turn with the
	// modelled leaf. Sight and shots keep stopping on every one of them (8ded60ad4). With the switch at 0 nothing changes.
	struct FUseTrace { FUseTrace(); ~FUseTrace(); FUseTrace(const FUseTrace&)=delete; FUseTrace& operator=(const FUseTrace&)=delete; };
	// EASY-USE: -S47MidnightEasyUseTest, night 1: every back door opened and shut by hand from both sides, every section carton picked up,
	// set down where the clerk stands and picked up again. Exits 0 with a PASS line.
	void ProbeEasyUseForTest(double Dt);
	bool HasSidearm() const;
	bool SelectBelt(bool bDraw);
	int32 Rounds() const;
	// Consumes one game round. Returns true only on contact with the current shopper.
	bool FireSidearm();
	static bool GazeHunt(int32 Night,int32 HuntsSurvived) { return HuntsSurvived>=2 && Night%2==0; }
	// Escaped: copies admitted at the till (d312). Returned (G-03) and bReliefInside (G-07) are the hunt chain's extra threats;
	// both are zero with their switches off, which keeps the d312 hunt.
	void StartHunt(int32 Escaped, int32 Night, int32 HuntsSurvived, int32 Returned=0, bool bReliefInside=false);
	// Extra threats (G-03 + G-07) the current night's hunt started with; zero for a d312 hunt.
	int32 HuntExtraThreats() const;
	// G-07 (s47.caliche.ReliefCopyHunts): a relief with the wrong badge was signed in and stands in the service bay.
	bool ReliefCopyInside() const;
	static bool ReliefCopyHunts();
	// Hunt chain gate, pure: G-03 adds one threat from night 5 when two or more copies were turned away unshot;
	// G-07 adds one for an admitted relief copy. Switches passed in.
	static int32 ExtraHuntThreats(int32 Night,int32 TurnedAway,bool bReliefCopy,bool bReturnOn,bool bReliefOn);
	static void HuntChainSelfTest(TFunctionRef<void(bool,const FString&)> Check);
	// Timecard chain (loop audit 7 Dec). G-05 s47.caliche.WatcherNights: the roadside eyes step nearer for every signed night
	// the clerk looked at them (0 road, 1 pump island, 2 till window, 3 front door); from night 7 only the station watch shows them.
	static constexpr int32 MaxWatcherStep=3;
	static bool WatcherNights();
	static bool WatcherCameraOnly(int32 Night);
	static int32 NextWatcherStep(int32 Step,bool bSeen);
	static FVector2D WatcherSpot(int32 Step,bool bCameraOnly);
	static FVector2D WatcherHuntStart(int32 Step,bool bCameraOnly);
	static FString WatcherPlace(int32 Step,bool bCameraOnly);
	static FString WatcherNotice(int32 Step,bool bCameraOnly);
	void SetWatcherStep(int32 Step);
	bool WatcherSeenTonight() const;
	// Called for each station-watch picture; the eyes count as seen when they are inside it with a clear line.
	void WatchCameraFrame(const FVector& Mount,const FVector& Aim,double FovDegrees);
	// G-06 s47.caliche.CarryInjury: half of tonight's worst damage stays as a stiff shoulder, never below MinCarriedHealth.
	// This is the one bound on carried injury: a clerk can always start a night with at least this much health.
	static constexpr int32 MinCarriedHealth=60;
	static bool CarryInjuryOn();
	static int32 NextHealthCap(int32 LowestHealth);
	static FString InjuryNotice(int32 Cap);
	void CarryInjury(int32 Cap);
	int32 HealthCap() const;
	int32 LowestHealthTonight() const;
	// The clerk's DESK punch for a seed and night: three digits, never containing 47.
	static int32 DeskPunch(int32 Seed,int32 Night);
	static void TimecardChainSelfTest(TFunctionRef<void(bool,const FString&)> Check);
	// G-13 (s47.caliche.ContractEnding): the contract is extended to FinalNight on ExtensionNight, night 14 brings everything back,
	// and the final night ends in a handover audit with two outcomes. The pure helpers take the switch so the self test holds both.
	static constexpr int32 ExtensionNight=10, FinalNight=15, MarksAllowed=3;
	// The pistol only counts once the audit is announced, and never takes off more than MaxPistolCredit marks.
	static constexpr int32 PistolCreditFromNight=ExtensionNight, MaxPistolCredit=2;
	static bool ContractEndingOn();
	static int32 ContractLength(int32 Night,bool bEnding);
	static bool ReturnNight(int32 Night,bool bEnding);
	static int32 PistolCredit(int32 AuditedShots) { return FMath::Clamp(AuditedShots,0,MaxPistolCredit); }
	// Accounts closed + the eyes' step + wrong badges let in + staff struck on night 14 - the pistol credit, never below zero.
	static int32 DeskMarks(int32 ClosedAccounts,int32 WatcherStep,int32 WrongReliefs,int32 AuditedShots,int32 StaffStruck=0);
	static bool HandedOverClean(int32 AuditMarks) { return AuditMarks<=MarksAllowed; }
	static int32 FinaleThreats(int32 AuditMarks) { return 1+(AuditMarks>MarksAllowed ? 1 : 0); }
	static FString EndingHeadline(bool bClean,int32 Punch);
	static void EndingSelfTest(TFunctionRef<void(bool,const FString&)> Check);
	// CALICHE-SOUNDS-20261208 (s47.caliche.Sounds, read each time): the station's made sounds instead of the beeps, the car and hunter
	// heard, the outdoors open outside the shop (S47IndoorAudio). The self test rides on TimecardChainSelfTest.
	static bool SoundsOn();
	static void SoundsSelfTest(TFunctionRef<void(bool,const FString&)> Check);
	// Set at the final night's closing gate: the audit's marks, the outcome the morning ride shows, the faces the copies took and
	// whether a station uniform walks with the hunter. The hunt and the morning ride read it; a new night clears it.
	void SetContractFinale(int32 AuditMarks,bool bTaken,const FString& TakenFaces,bool bUniform);
	// A relief with the wrong badge was signed in tonight (G-13 counts it on the signed card).
	bool WrongReliefAdmitted() const;
	// Night 14 with the ending on: the clerk provoked the tall figure behind the counter (one mark, "struck a member of staff").
	bool StaffStruckTonight() const;
	void SetOutWarningSensor();
	FString SensorReport() const;
	bool SensorStoppedContact() const;
#if !UE_BUILD_SHIPPING
	void ProbeInjuryForTest();
	void ProbeTallClerkForTest(bool Provoke);
	void ProbeTurnForTest(); // S1 TrueForm: -S47MidnightTransformTest
	void ProbeGlimpseForTest(); // S6 Glimpses: -S47MidnightGlimpseTest (S47MidnightGlimpse::ProbeForTest)
	void ProbeOddForTest(); // S3 Odd: -S47MidnightOddTest (FS47MidnightOdd::ProbeForTest)
	void ProbeBraceForTest();
	void ProbeBackroomHuntForTest(double Dt);
	void ProbeHideForTest(double Dt,bool bLatch); // s47.caliche.HideRooms routes (8 Dec)
	bool ProbeFootstepsForTest();
	FName RetailShelfForTest() const;
	int32 RetailRemainingForTest() const;
	int32 RetailSalesForTest() const;
	bool RetailVisibleForTest() const;
	FString RetailVisibleWhyForTest() const; // D320: the first shelf, reserve or carton part that disagrees with the count, empty when none
	int32 BinVisibleForTest(int32 Row) const;
	int32 GroceryBoxesForTest() const;
	UStaticMeshComponent* SupplyCrateForTest() const;
	double PrepaidCaseClearanceForTest() const;
	bool GroceryContentsForTest(int32 OutstandingMask,int32 HeldRow=INDEX_NONE) const;
	int32 ShelfVisibleForTest(int32 Row) const;
	bool CarryingStockForTest(int32 Row) const;
	bool DriverFacingForTest(bool bAwayFromDoor) const;
	bool MorningRideRenderedForTest() const;
	// Loop audit routes (7 Dec).
	void CopyDepartForTest(int32& RoadExits,int32& BinExits,int32& Watchers,int32& Eyes,double& FarthestFromBin) const;
	int32 HuntThreatsForTest() const;
	FVector2D HunterAtForTest() const;
	bool ReliefWaitingForTest() const;
	FString MorningBadgeForTest() const;
	static FVector2D ServiceBayInsideForTest();
	// Timecard chain routes (7 Dec): one ordinary tracker contact, without a hunt.
	void StrikeForTest(int32 Damage);
	void ProbeGoreForTest(); // S2 GORE route (S47MidnightGoreTest)
	void ProbeDeathAnimForTest(); // DEATHANIM route (S47MidnightDeathAnimTest)
	void ProbeMindForTest();
	void ProbeDuoForTest();
	bool CircuitMatchesForTest(bool bPowered) const;
#endif
	// S2 GORE (s47.caliche.Gore, S47MidnightGore.h): the shift says whether the next visitor is a copy just before Arrive, and charges
	// the patches of blood left at closing (zero with the switch off).
	void GoreNextVisitor(bool bCopy);
	int32 GoreCleanupCents() const;
	// S1 TrueForm + S2 GORE (D319): the shift is paused (a paper, the closing sheet): the tubes on, the red edge and lens spatter off.
	void Paused();
	void StartPumpVisit(int32 PumpNumber, int32 Gallons, const FString& Plate);
	const FString& NotedPlate() const;
	// S4 TRAFFIC (s47.caliche.Traffic): the shift names the next customer before Arrive (the account on the card, a copy or not,
	// tonight's fleet lane), so a car can bring them; the closing sheet's audit note for cars left standing (empty when none).
	void TrafficVisit(int32 Account, bool bCopy, int32 Seed, int32 Night, int32 Slot, int32 FleetPump);
	FString TrafficAuditNote() const;
	int32 TrafficTowCents() const;
	bool CarryingBody() const;
	int32 TrafficTowedCars() const; // PLAY-1208: the copies' cars towed this morning // PLAY-1208 (s47.caliche.CarryBodies): a body rolled up in the clerk's arms // PLAY-1208 (s47.caliche.TowFee): the morning's tow fee, 0 before it or with the switch off
#if !UE_BUILD_SHIPPING
	void TrafficForTest(int32& Parked, int32& DroveOff, int32& LeftStanding, int32& Sweeps, int32& Dark, int32& Passed, int32& LotFull, bool& bQuiet) const;
	// D320 night-all route: cars parked, restless bells and shelf takes, S1 turns begun, S2 blood patches left (clusters); D321 S6 glimpses shown.
	void NightAllForTest(int32& Parked, int32& Bells, int32& Takes, int32& Turns, int32& Patches, int32& Glimpses) const;
#endif
	void StartShiftEvents(int32 Seed, int32 Night);
	bool OrderGroceries(int32 Price);
	ES47Product CountySupplyWaiting() const;
	bool StageCountySupply(ES47Product Product);
	UPrimitiveComponent* CountySupplyInReach() const;
	ES47Product CollectCountySupply();
	FS47MidnightStockTake ClosingStock() const;
	void SettleBasket(ES47BasketOutcome Outcome);
	const std::array<int,3>& PaidGroceries() const;
	void RestoreStock(const FS47MidnightStockTake& Stock);
	bool GroceryOrderAllowed() const;
	int32 GroceryOrderCost() const;
	// s47.caliche.WholeShop: one case per stocked section (1 to 4) and night, paid with GroceryOrderCost() and stocked at the next clock-in.
	bool OrderSection(int32 Section);
	bool SectionOrdered(int32 Section) const;
	FString SectionOrderLine(int32 Section) const;
	// The shelf log's section lines and the shift report's line; both empty with the switch off.
	FString SectionShelfLog() const;
	FString SectionReport() const;
#if !UE_BUILD_SHIPPING
	const FS47MidnightShelves& ShelvesForTest() const;
	int32 HeldSectionForTest() const;
	FString SectionTagForTest(int32 Facing) const;
#endif
	FString GroceryOrderSlip() const;
	void CallCountyVisitor(ES47CountyReply Reply);
	bool CountyContactMade() const;
	void CallMorningRide();
	bool MorningRideInReach() const;
	void StartServiceClub(int32 Seed,int32 Night,int32 Tokens,int32 Pins);
	int32 TokenBalance() const;
	int32 PrizePins() const;
	int32 WheelCashCents() const;
	bool WheelTurning() const;
	FString ClubReport() const;
	FString ClubPrompt() const;
	void UseServiceClub();
	bool NoticeBoardInReach() const;
	bool DinerEditionInReach() const;
	FString NoticeText() const;
	static FString RosterHeading(int32 Night);
	static FString RosterResult(int32 Night, bool bPassed);
	static bool BreakerDue(int32 Night);
	// G-10 echo nights and G-11 night-13 mirror (cvars s47.caliche.EchoNights / Night13Mirror, passed in so these stay pure).
	static bool BinKnockNight(int32 Night,bool bEcho);
	static bool TallClerkNight(int32 Seed,int32 Night,bool bEcho);
	static bool MirrorDriverNight(int32 Night,bool bMirror);
	static FString BinAnswer(int32 Night,int32 Punch,bool bEcho);
	static void EchoSelfTest(TFunctionRef<void(bool,const FString&)> Check);
	int32 ExtraDutyCents() const;
	FString ReliefCall() const;
	void CallRelief();
	bool ReliefInReach() const;
	FString ReliefBadge() const;
	// bHuntAhead: false once the closing gate has passed (Close stage). A relief copy admitted then walks into the bay and is gone, as in d312,
	// so it never stands there all night without a hunt (review of 58dc07172, item 3).
	void DecideRelief(bool bAdmit, bool bHuntAhead=true);
	FString EventsReport() const;
	FString PayrollRoster(bool ReadBoard=false);
	struct FYardBinView
	{
		int32 Phase=0;
		bool Present=false, Taken=false, Figure=false, Answered=false;
		double Lid=0., Heading=0., Lift=0.;
		FVector2D At=FVector2D::ZeroVector;
		bool EyesOnly=false;
		// G-05: watching eyes that only the station watch shows (night 7 on); the co-op partner hides them too.
		bool CameraOnly=false;
		// BINPILE (review 8 Dec): the host's heap in the yard bin (count; kinds as the timecard writes them, capped), so the guest's lid is not
		// propped open over an empty bin. A packet without them reads as an empty bin.
		int32 Pile=0;
		FString PileKinds;
	};
	FYardBinView YardBinView() const;
	void MirrorYardBin(const FYardBinView& View);
	int32 YardActionAt(const FVector& Eye,const FVector& Forward) const;
	static FString YardActionName(int32 Action);
	FString UsePartnerYardBin(int32 Action,const FVector& Eye,const FVector& Forward);
#if !UE_BUILD_SHIPPING
	bool YardMarkForTest(int32 Action,FVector& Stand,FVector& Aim) const;
#endif
	void AdvanceYardBin(int32 ClosedTickets);
	void AdvancePayrollVisit(int32 ClosedTickets);
	bool PayrollInReach(UPrimitiveComponent** Target=nullptr) const;
	FString ReadPayrollClaim();
	bool CanHoldPayroll() const;
	bool SettlePayroll(bool Pay);
	int32 PayrollCost() const;
	FString PayrollReport() const;
	bool ExtraClerkView(FVector2D& At,double& Yaw,bool& Slip) const;
	int32 PayrollPunch() const;
	bool TallClerkView(FVector2D& At,double& Heading,bool& Moving) const;
	void MirrorTallClerk(bool Visible,const FVector2D& At,double Heading,bool Moving);
	bool HeldSlipOnBoard() const;
	void MirrorExtraClerk(bool Visible,const FVector2D& At,double Yaw,bool Slip,int32 Badge,bool Held);
	int32 AisleLossCents() const;
#if !UE_BUILD_SHIPPING
	void ProbeAisleVisitor(bool LetPass,double Dt,int32 NetTill);
#endif
	// S5 Restless (s47.caliche.Restless, S47MidnightRestless.h): the shift says whether tonight's new customer is a copy; a local kept
	// waiting too long is due to walk out (the shift closes the ticket); the card to sign for the next night.
	void RestlessVisit(bool bCopy);
	bool RestlessWalkoutDue() const;
	FS47RestlessCard RestlessSigned() const;
	// S3 Odd (s47.caliche.OddVisitors, S47MidnightOdd.h): the singer holds the hunt's warning; the small one at the till holds the next
	// customer; after a shot at the hairy one the next local at the till walks out (the shift closes it and says whether it did); the
	// torn bags left by closing cost a cleanup charge; the visits and the pin go on the timecard with the signature.
	bool OddHoldsHunt() const;
	bool OddHoldsQueue() const;
	bool OddWalkoutDue() const;
	// D328: active UV phosphor inspection & counter micro-reactions, plus tactical desk-bell hunt lure.
	static bool UvTellsOn();
	static bool HuntLureOn();
	int32 UvCluesFoundCount() const;
	int32 UvBonusCents() const;
	FString UvReport() const;
	bool VisitorFaceInFocus() const;
	// D330: Desk radio (1420 Night Line / Roswell / Numbers / Off), physical copy UV shimmer, extra doppelganger tells, and shop upgrades.
	static bool DeskRadioOn();
	static bool UpgradesOn();
	void SetPatronIsCopy(bool bCopy);
	void SetShopUpgrades(int32 Mask);
	int32 ShopUpgrades() const;
	int32 MaxRounds() const;
	static int32 UpgradeCostCents(int32 Bit);
	static const TCHAR* UpgradeLabel(int32 Bit);
	static int32 BraceBlowLimit(bool bReinforced);
	static FString NextRadioStation(const FString& Current, bool bCurrentlyOn, bool& bNextOn);
	static bool RadioDuckedForState(bool bTalking, bool bCircuitOut);
	static double ComputeUvNoteReveal(bool bUvLit, double DistCm, double Dot, bool bHighBulb);
#if !UE_BUILD_SHIPPING
	int32 UvBonusForTest() const { return UvBonusCents(); }
	FString RadioStationForTest() const;
	bool RadioLitForTest() const;
	bool CycleRadioForTest();
	bool InspectUvClueForTest(int32 Index);
	bool PatronUvSheenActiveForTest() const;
#endif
	void OddWalkout(bool bLeft);
	int32 OddCleanupCents() const;
	S47MidnightOdd::FCard OddSigned() const;
	// BINPILE (S47MidnightBinPile.h, s47.caliche.BinPile): the overflow charge at closing (0 with the switch off) and the heap the card
	// carries into the next night (after the morning: the truck may have come).
	int32 BinPileCents() const;
	S47MidnightBinPile::FCard BinPileSigned() const;
#if !UE_BUILD_SHIPPING
	// The restless route: clerk in the receiving area while customers wait. 0 running, 1 passed (Line), -1 failed (Line), 2 a copy has roamed
	// and the route should close its ticket.
	int32 ProbeRestlessForTest(double Dt,FString& Line);
#endif
	void ShowBasket(FS47MidnightCounter& Counter);
	int32 ProductSlotInReach() const;
	bool RegisterInReach() const;
	void ClearPartner();
	void ReliefInput(double Height,double Yaw,double Pitch,bool Use);
	bool TeamHunt() const;
	bool CrewUnable(int32 Who) const;
	bool GuestDown() const;
	FString CrewPrompt(int32 Who) const;
	FS47MidnightCrewView CrewView() const;
	void MirrorCrew(const FS47MidnightCrewView& View);

	struct FShopperView
	{
		int32 Serial=0, Role=0, Phase=0;
		FVector2D Position=FVector2D::ZeroVector;
		double Heading=0.;
		bool Carrying=false;
		TArray<ES47Product> Bag;
		int32 Look=INDEX_NONE; // LOCALS40: the look code the shopper wears (S47MidnightLocals40), for the guest's mirror
	};
	FShopperView ShopperView() const;
	void MirrorShopper(const FShopperView& View);
	void MirrorPower(bool Powered);
	int32 WashroomDoors() const;
	void MirrorWashroomDoors(int32 Bits);
	int32 WashFixtureAt(const FVector& Eye,const FVector& Forward) const;
	FString WashFixturePrompt(int32 I) const;
	bool UseWashFixture(int32 I,const FVector& Eye,const FVector& Forward);
	int32 RunningWashFixtures() const;
	void MirrorWashFixtures(int32 Mask);
	int32 WashroomDoorAtView(const FVector& Eye,const FVector& Forward) const;
	bool SetPartnerWashroomDoor(int32 Index,bool Open,const FVector& Eye,const FVector& Forward);
	void MirrorSidearm(bool OnTray);
	static FVector2D GuestCounterSpot();
	void ShowPartner(const FVector2D& XZ, double Yaw, double Pitch, bool bGuest);
	bool CanWalkPartner(const FVector2D& From, const FVector2D& To) const;
	int32 SlotAtView(const FVector& Eye, const FVector& Forward) const;
	bool RegisterAtView(const FVector& Eye, const FVector& Forward) const;
	void MirrorBasket(const FString& Id,TConstArrayView<FS47CheckoutLine> Lines,const FString& Total);
	void StepCountyFloor(double Dt);
#if !UE_BUILD_SHIPPING
	bool AimForCountyPair(int32 Slot) const;
	bool PartnerVisibleForTest() const;
	void PlaceTrackerForCrewTest(int32 Target);
	bool VisibleTrackerForCrewTest() const;
	void FacePartnerForCrewTest() const;
	bool PackedItemForTest(int32 Slot) const;
#endif

	void HandOverGroceries();
	bool ShopperHasBag() const;
	void SaleSound() const;
	bool CardReaderInReach() const;
	bool PumpVisitDone() const;
	void Step(double Dt, bool bDriverInterview = false);
	bool AtCounter() const;
	bool CounterInReach() const;
	bool DriverInReach() const;
	bool DriverWithinGreetingRange() const;
	void SpeakDriver(const FString& Words);
	double DriverReplyLeft() const;
	void StepDriverSpeech(double Dt);
#if !UE_BUILD_SHIPPING
	float DriverMouthForTest() const;
	bool DriverFinishedSpeakingForTest() const;
#endif
	UPrimitiveComponent* DriverMesh() const;
	UPrimitiveComponent* ProductMesh(int32 Slot) const;
	UPrimitiveComponent* ReaderMesh() const;
	void FocusOn(UPrimitiveComponent* Target);
#if !UE_BUILD_SHIPPING
	bool CarriedPrintForTest(UStaticMeshComponent* Pack,FVector& Bag,FVector& Customer,bool& Unblocked) const;
	bool StockPrintsForTest() const;
	bool FocusIsOnForTest(const UPrimitiveComponent* Target) const;
#endif
	bool TerminalInReach() const;
	bool DispatchPhoneInReach() const;
	UPrimitiveComponent* DispatchPhoneMesh() const;
	void RingDispatchPhone(float Gain=.62f) const;
	bool TerminalAtView(const FVector& Eye,const FVector& Forward) const;
	class UStaticMeshComponent* CountyMonitor() const;
	void TripShopCircuit();
	bool ShopPowerOut() const;
	void StepPrepareTension(double Remaining);
	bool HuntActive() const;
	int32 Health() const;
	FString HuntCondition() const;
	bool WasCaught() const;
	// TAKE-FX (S47MidnightTakeFx.h, s47.caliche.TakeFx): a taking in the back still running to its white (the shift's closing sheet waits)
	bool TakeFxHolds() const;
	// co-op: the host's last take moment for the floor snapshot (false: none tonight), and the host's take played on the guest's side
	bool TakeFxView(int32& Serial,int32& Kind,FVector2D& At,double& Floor,int32& Who,int32& Door) const;
	void MirrorTakeFx(int32 Serial,int32 Kind,const FVector2D& At,double Floor,int32 Who,int32 Door);
	int32 WorkDone() const;
	FString Condition() const;
	FS47MidnightReview ReviewShop(const FString& CustomerSign) const;
	bool OrderFleetCase();
	bool FitForecourtAlarm();
	bool FleetCaseDelivered() const;
	FString WorkHint() const;
	int32 StockBinInReach() const;
	FString StockBinName(int32 Row) const;
	FString StockCountStatus(int32 Row) const;
	bool SignStockCount(int32 Row,int32 Count);
	bool CanLiftStock(int32 Row) const;
	bool LiftStock(int32 Row);
	FString StockCountReport() const;
	FString Prompt() const;
	bool Use();
	static bool Anchor(FName Key, FVector& Stand, FVector& Aim);
private:
	struct FState;
	void DrawBasket(TConstArrayView<FS47CheckoutLine> Lines, const FString& Total);
	TUniquePtr<FState> State;
};
