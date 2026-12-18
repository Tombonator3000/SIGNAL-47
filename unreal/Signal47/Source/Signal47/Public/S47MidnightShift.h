#pragma once

#include "CoreMinimal.h"
#include "S47MidnightRetail.h"

class US47Main;
class UPrimitiveComponent;
class FS47MidnightCounter;
class FS47MidnightStation;
class FS47MidnightPoster;
struct FS47MidnightReview;
class FS47MidnightPests;
class FS47MediaSource;
class FS47GainNode;
enum class ES47MidnightAction : uint8;
enum class ES47CountyReply : uint8;

namespace S47MidnightTest { void Step(US47Main* Main, double Dt); void Walk(US47Main* Main,double Dt); void FullWalk(US47Main* Main,double Dt); }

class FS47MidnightShift : public TSharedFromThis<FS47MidnightShift>
{
public:
	explicit FS47MidnightShift(US47Main* Main);
	~FS47MidnightShift();
	void Begin();
	void BeginCountyFloor();
	bool IsCountyFloor() const { return bCountyFloor; }
	int32 NightNumber() const { return Night; } // MODELS5 review: the car lift's plan
	bool SharedHuntRunning() const;
	FDateTime ShiftDate() const;
	static FString CountyMemoForNight(int32 InNight);
	void Step(double Dt);
	void StepScore(bool bDucked);
	// s47.caliche.CloserLook: the base game's closer look during the shift (S47MidnightCloserLook.h). Called after Step.
	void StepCloserLook(double Dt);
	void Stop();
	void Use();
	// EASY-USE (s47.caliche.EasyUse): the use gate's target (s47.input.UseDebounce): one for hands empty and one for a load, so setting a
	// box down right after lifting it is never swallowed as the same press; with the switch at 0 the one "midnight:station" of d319.
	FString UseGateId() const;
	// EASY-USE (review): the gate id a press last went through and when; the id changes only after the debounce window, so one
	// doubled press cannot pick up and then set down
	mutable FString LastGateId;
	mutable double LastGateAt=-1e9;
	bool Fire();
	bool Reload();
	bool SelectBelt(bool bDraw);
	bool ToggleUvFilter();
	FString Prompt(UPrimitiveComponent** Target=nullptr) const;
	FString UpdateFocus();
	void ClearFocus();
	bool ShowTillTotals() const;
	FText TillTotals() const;

private:
	friend class FS47MidnightLink;
	friend void S47MidnightTest::Walk(US47Main*,double);
	friend void S47MidnightTest::FullWalk(US47Main*,double);
	friend void S47MidnightTest::Step(US47Main*, double);
	enum class EStage : uint8 { Off, Timecard, BetweenVisits, Serving, Pump, Dispatch, Prepare, Hunt, Close, Report };
	US47Main* M;
	#if !UE_BUILD_SHIPPING
	static bool StockHandoverForTest();
#endif
	bool bCountyFloor=false;
	TUniquePtr<FS47MidnightCounter> Counter;
	TUniquePtr<FS47MidnightStation> Station;
	TSharedPtr<FS47MidnightPoster> Poster;
	TUniquePtr<FS47MidnightPests> Pests;
	TUniquePtr<class FS47MidnightFuelCard> FuelCard;
	EStage Stage = EStage::Off;
	enum class EScoreCue : uint8 { Silence, LastSale, OpenAllNight, CountyLine, DeadCircuit, SomethingInTheLot };
	struct FScoreDeck
	{
		TSharedPtr<FS47MediaSource> Source;
		TSharedPtr<FS47GainNode> Gain;
		void Clear();
	};
	EScoreCue PlayingCue=EScoreCue::Silence;
	int32 CalmTrack=0;
	FScoreDeck MusicDeck, FadingDeck;
	double FadeEnds=0., MusicGain=0.;
	int32 Night = 1, Seed = 0;
	FS47MidnightStockTake SignedStock;
	double Remaining = 0, AwaySeconds = 0;
	bool bAbandoned = false, bDispatched = false, bCaught = false, bPassed = false, bCanWrite = true;
	FString LastObjective, SaveNotice;
	TSharedPtr<class SWidget> TillOverlay;
	void InstallTillOverlay();
	int32 PumpNumber = 1, Gallons = 8, DispatchLoss = 0;
	bool bFuelPaid = false, bClaimMatches = false;
	FString FuelTicket(bool Claim = false) const;
	void ConfirmDispatch(bool Accept);
	int32 FleetIndex = 0, PlateLoss = 0;
	bool bFleetOpened = false, bFleetPosted = false, bFleetApproved = false;
	void PostFleet(bool Approve);
	bool FleetAuthorized() const;
	FString FleetAudit() const;
	void SetStage(EStage Next, int32 Minute);
	void BeginNight();
	void NextVisit();
	void ResolveVisit(ES47MidnightAction Action, bool bAtWorldScanner = false, int32 ProductSlot = INDEX_NONE, bool bCountyClerk = false);
	// After the sixth visit: the hunt chain gate (d312, G-03, G-07) and the G-13 handover audit. Moves to Prepare or Close.
	void OpenClosingGate();
	void EndConversation();
	void OpenLedger(bool bRunSheet = false, bool bFileQuestion = false);
	#if !UE_BUILD_SHIPPING
	bool bSuppressFocusForTest=false;
#endif
	bool bTalking = false, bRunSheetOpen = false, bGreeted = false, bInspectReacted = false;
	double InspectSeconds = 0.;
	void SpeakCurrentLine();
	void ShowCountyCaption(const FString& Ticket, int32 Number, const FString& Name, const FString& Words);
	void RemoveCountyCaption();
	TSharedPtr<class SWidget> CountyCaption;
	bool AskCountyFile(int32 File, ES47MidnightAction Field, bool CountyAsked);
	bool CanAskDriver() const;
	FString SpokenLine;
	void OpenTerminal(bool ReviewsPage=false);
	void OpenStationWatch();
	TWeakPtr<class SS47ScreenView> CountyScreen;
#if !UE_BUILD_SHIPPING
	TWeakPtr<class SEditableTextBox> CountySearchEntry;
public:
	TSharedPtr<class SWidget> CountyPageForTest() const;
private:
#endif
	FString TerminalQuery;
	int32 TerminalAccount = INDEX_NONE;
	bool bSearchResults = false, bViewedRecord = false;
	void OpenRelief();
	void OpenCountyWire();
	FString CountyCaseStatus() const;
	ES47CountyReply CountyReply{};
	bool bCountyCarbonFiled = false;
	void OpenDispatch();
	void OpenTimecard();
	// Timecard chain rows (text, ink rather than pencil) shown on the timecard before clock-in.
	TArray<TPair<FString, bool>> TimecardChainLines() const;
	void OpenNoticeBoard();
	void OpenStockSheet(int32 Row);
	void OpenPayrollClaim();
	FString SignedPayroll;
	void OpenDinerEdition();
	void OpenCardReader(bool LampOn = false);
	bool ScanPresentedCard(bool* bFirstRead=nullptr);
	void OpenStationBook(bool bShelfLog=false);
	bool CountySupplySalesOpen() const;
	int32 CountySupplyDebit = 0;
	TArray<FString> CountySupplyReceipts;
	void OpenCashRegister(bool bFromPC=false);
	FString LastRegisterSlip;
	FS47MidnightReview StoreReview() const;
	int32 WholesaleNet() const;
	int32 GroceryPrice() const;
	int32 BuyingCash() const;
	int32 NetTill() const;
	TArray<FString> ClosedAtClockIn;
	// Timecard chain (loop audit 7 Dec): G-02 accounts closed by served copies on the last signed shift, G-05 the watcher's step,
	// G-06 the health limit the next attempt starts with. All three ride on caliche-night-shift.json.
	TArray<FString> DeathNotices;
	int32 WatcherStep = 0;
	int32 HealthCapAtClockIn = 100;
	// G-12 (s47.caliche.RetryReshuffle): lost attempts at the current night; mixed into the roster seed. Signed nights reset it.
	int32 Attempt = 0;
	// G-13 (s47.caliche.ContractEnding): the contract record the handover audit reads, and how the contract ended.
	enum class EContractEnd : uint8 { None, Clean, Taken };
	EContractEnd ContractEnd = EContractEnd::None;
	int32 WrongReliefs = 0, CopiesShot = 0;
	// Copies shot from PistolCreditFromNight on (the audit's pistol credit), staff struck on night 14, and every face a served copy
	// took over the contract (the finale's "It answers to"). Cards without them read 0 / none.
	int32 CopiesShotAudited = 0, StaffStruck = 0;
	TArray<FString> ClaimedFaces;
	int32 FinaleMarks = -1;
	// The audit's parts as they stood when it was taken (the last customer on the final night), so the sheet agrees with the count.
	struct FAuditRecord { int32 Closed = 0, Step = 0, Reliefs = 0, Shots = 0, Struck = 0; bool bSet = false; };
	FAuditRecord FinaleRecord;
	FAuditRecord AuditRecord(bool bIncludeTonight) const;
	int32 DeskMarks(bool bIncludeTonight) const;
	TArray<FString> AuditLines(int32 Marks) const;
	// A retry of the night just lost (Retry this shift); the extension notice is not printed twice.
	bool bRetriedNight = false;
	bool FinalNight() const;
	void OpenContractClosed();
	void StartNewContract();
	int32 OpeningFloat = 300;
	int32 SignedTokens = 0, SignedPins = 0;
	int32 HuntsSurvived = 0;
	bool bOrdered = false;
	bool bOwnAlarm = false, bBoughtAlarm = false;
	int32 ShopUpgrades = 0, SignedShopUpgrades = 0, ShopUpgradeDebit = 0;
	bool BuyShopUpgrade(int32 Bit);
	TArray<FString> Reviews;
	void OpenReport();
	void Finish(bool Caught);
	void BeginHunt();
	FString Objective() const;
	FString ProfileFile() const;
	bool WriteProgress(int32 NextNight);
};
