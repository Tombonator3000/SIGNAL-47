#pragma once

#include "S47MidnightProducts.h"

enum class ES47MidnightAction : uint8
{
	Inspect,
	ReadID,
	Lookup,
	AskRoute,
	AskAccount,
	Scan,
	Serve,
	Refuse,
	Shoot,
	InspectPacket,
	HoldPacket,
	CheckFace,
	CheckHands,
	CheckClothes,
	CheckTurn,
	AskBirth,
	AskStatus,
	AskDinerShift,
	ShowDinerClipping,
	RefuseDinerClaim
};

enum class ES47MapPacket : uint8 { None, WithReceipt, WithoutReceipt };

struct FS47MidnightChoice
{
	ES47MidnightAction Action;
	FString Label;
};

// The shop floor owns arrivals and departures. Only a completed sale posts to the till.
struct FS47MidnightReview;

class FS47MidnightCounter
{
public:
	static constexpr int32 CustomersPerShift = 6;

	// Attempt (G-12, s47.caliche.RetryReshuffle): 0 draws the roster from the contract seed as always; a retried night passes its
	// attempt number so who comes, which of them are copies and their mismatches change. Deterministic for a given attempt.
	void Start(int32 Seed, int32 ShiftNumber = 1, const TArray<FString>& PriorClosed = {}, int32 Attempt = 0);
	static constexpr int32 MaxAttempt = 999;
	static int32 RetrySeed(int32 Seed, int32 Attempt, int32 Salt);
	// One line per visit: account, mismatches, copied tag, visible tells. Two rosters are the same night only when their keys match.
	FString RosterKey() const;
	bool BeginCustomer();
	bool HasCustomer() const { return bAtCounter; }
	// S2 GORE, S4 TRAFFIC and S5 Restless: the customer now at the counter is a copy (a copy walks through blood; their car may carry a tell and
	// stays behind). In every build (CurrentCopyForTest is test-only, and the shift reads this).
	bool CurrentIsCopy() const { return bAtCounter && Tickets.IsValidIndex(TicketsClosed) && Tickets[TicketsClosed].Discrepancies != 0; }
	int32 Completed() const { return TicketsClosed; }
	int32 EscapedAliens() const { return AliensServed; }
	int32 WrongRefusals() const { return LocalsRefused; }
	int32 AliensStopped() const { return AlienIncidents; }
	// G-03 (s47.caliche.TurnedAwayReturn): closed visits by copies that were turned away and not shot. These can come back after closing.
	int32 ReturningCopies() const
	{
		int32 Count = 0;
		for (int32 I = 0; I < TicketsClosed && I < Tickets.Num(); ++I)
			Count += Tickets[I].Discrepancies && !Tickets[I].bServed && !Tickets[I].bShot;
		return Count;
	}
#if !UE_BUILD_SHIPPING
	// Loop audit routes: copies on tonight's roster and how many of them show a visible tell (clothes or turn).
	void RosterForTest(int32& Copies, int32& VisibleTells) const
	{
		Copies = VisibleTells = 0;
		for (const FTicket& Visit : Tickets)
			if (Visit.Discrepancies) { ++Copies; VisibleTells += Visit.bSwappedClothes || Visit.bWrongTurn; }
	}
	// G-13 ending routes: the driver at the counter is a copy.
	bool CurrentCopyForTest() const { return bAtCounter && Tickets.IsValidIndex(TicketsClosed) && Tickets[TicketsClosed].Discrepancies != 0; }
	// G-02 copy-claims route: distinct open accounts worn by copies served tonight, before the cap on claims.
	int32 ServedCopyFacesForTest() const
	{
		TArray<int32> Faces;
		for (int32 I = 0; I < TicketsClosed && I < Tickets.Num(); ++I)
			if (Tickets[I].Discrepancies && Tickets[I].bServed && !IsDeceased(Tickets[I].AccountIndex)) Faces.AddUnique(Tickets[I].AccountIndex);
		return Faces.Num();
	}
#endif
	// S5 Restless (s47.caliche.Restless): a local kept waiting too long walks out (CurrentIsCopy above tells them apart). MarkWalkOut flags
	// the current local's ticket so the next Refuse closes it as a lost sale (no refusal counted, the basket stays at the till).
	bool MarkWalkOut();
	int32 IncidentLossCents() const { return LocalIncidents * 1500; }
	int32 StockLossCents() const { return StockLoss; }
	ES47MapPacket MapPacket() const;
	int32 SalesCents() const { return TillCents; }
	int32 QuotaCents() const { return TargetCents; }
	// Identity on the presented fuel card. The person at the till may look different.
	int32 Appearance() const;
	int32 ObservedAppearance() const;
	bool TurnsAwayFromDoor() const;
	int32 ObservedTagIndex() const;
	static FString TagShape(int32 TagIndex);
	static FString TagStamp(int32 TagIndex);
	FString CustomerName() const;
	FString Greeting() const;
	bool DinerVisitor() const;
	void ReadDinerEdition();
	bool HasDinerEdition() const { return bReadDinerEdition; }
	bool CanChallengeDiner() const;
	bool DinerClaimHeard() const;
	FString InterviewReply(ES47MidnightAction Action) const;
	int32 DistinctDriverChecks() const { return DriverChecks.Num(); }
	// S1 TrueForm: how many of the current copy's tells the clerk has checked (date of birth, key tag, route by question or hand,
	// collection order, borrowed clothes by face or clothes, the wrong turn). 0 for a local or with no one at the counter.
	int32 ProvenTells() const;
	// s47.caliche.LocalPatience: the current local has run out of patience with the questioning.
	bool LocalOutOfPatience() const;
	// Stock rows of display extras a local put back during questioning, once; the shop floor returns them to the shelf.
	int32 TakePutBackRows();
	FString FirstCustomerHint(bool bViewedRecord) const;
	static constexpr int32 MaxBasketSize = 3;
	TConstArrayView<FS47CheckoutLine> Basket() const;
	int32 BasketSize() const { return Basket().Num(); }
	ES47Product ProductAtSlot(int32 Slot) const;
	ES47Product ProductOnTicket(int32 Slot) const;
	FString ProductNameAtSlot(int32 Slot) const;
	bool ScanSlot(int32 Slot);
	int32 BaggedCount() const;
	int32 Subtotal() const { return SubtotalCents; }
	FString RegisterDisplay() const;
	FString RegisterLines() const;
	ES47Product NextProduct() const;
	int32 ShelfRequest() const;
	FString RemoveUnavailable(int32 MissingRows);
	// s47.caliche.WholeShop: lines whose product bit (1<<product) is set, from a shelf found empty; before anything is bagged.
	// A local's lost line lowers tonight's target by its price (rounded up to the dollar), so empty shelves never make the
	// night unwinnable; the value is kept in ShelfShortCents and the closing sheet charges it to the shop funds instead.
	FString RemoveProducts(int32 ProductMask);
	int32 ShelfShortCents() const { return ShelfShort; }
#define S47_COUNTER_REMOVE_PRODUCTS 1
	void VisitGroceryDisplay(const FS47MidnightReview& Shop);
	FString ExtraFromDisplay() const;
	FString LastShopReview() const;
	FString Summary() const;
	static TArray<int32> FindAccounts(const FString& Search);
	static FString AccountLabel(int32 Index);
	FString AccountFile(int32 Index) const;
	bool IsDeceased(int32 Index) const;
	const TArray<FString>& ClosedAccounts() const { return Closed; }
	// G-02 (s47.caliche.CopyClaimsAccount). A copy rung up at the till takes the account whose face it wore: the county closes it
	// when the shift is signed. Never so many that fewer than MinLivingAccounts stay open, so the roster always keeps locals.
	static constexpr int32 MinLivingAccounts = 4;
	// LOCALS40: with forty accounts the same share stays open (half): at most twenty faces can be claimed over a contract.
	static constexpr int32 MinLivingForty = 20;
	int32 MinLiving() const { return bForty ? MinLivingForty : MinLivingAccounts; }
	int32 LivingAccounts() const;
	// Living accounts worn by copies served tonight, in visit order, already capped. Empty until a copy is served.
	TArray<FString> AccountsClaimedByServedCopies() const;
	// One timecard line for a claimed account: the name and where the county found the truck (no account number: some carry "47").
	static FString DeathNotice(const FString& Account);
	// G-13: the holder's name for a closed account (never the account number), empty for an unknown one.
	static FString AccountHolder(const FString& Account);
	FString RegistrySummary() const;
	FDateTime ShiftDate() const { return DutyDate; }
	FString CountyDate() const;
	FString PresentedCard(bool bPrinted = false) const;
	bool PaperPermit() const;
	bool SealInterrupted() const;
	FString SealUnderLamp() const;
	bool HasReadCard() const { return bReadCard; }
	const FString& LatestDetail() const { return LastDetail; }
	bool PullAccount(int32 Index);
	bool AskFromFile(int32 FileAccount, ES47MidnightAction Field);
	const FString& FileQuestion() const { return QuestionOnFile; }
	int32 InterviewPhoto() const { return bAtCounter ? ShownPhoto : INDEX_NONE; }
	// LOCALS40 (s47.caliche.Locals40): locals the clerk turned away tonight (account numbers), for the turned-away memory at signing.
	TArray<FString> TurnedAwayLocals() const;
	// LOCALS40: locals served tonight (a remembered one served properly forgets the refusal).
	TArray<FString> ServedLocals() const;
	// LOCALS40: tonight's roster draws from the forty (the switch as it stood when the night began).
	bool FortyTonight() const { return bForty; }
	bool IsCurrentStatementKept() const { return HasStatementToKeep() && PendingStatement == RetainedStatement(); }
	bool KeepStatement();
	const FString& RetainedStatement() const;
	bool HasStatementToKeep() const { return bAtCounter && !PendingStatement.IsEmpty(); }
	TArray<FS47MidnightChoice> Choices() const;
	bool Choose(ES47MidnightAction Action);
	FString EndReport() const;
	static void SelfTest(TFunctionRef<void(bool, const FString&)> Check);

private:
	struct FTicket
	{
		int32 AccountIndex = 0;
		int32 CopyIndex = 0;
		uint8 Discrepancies = 0;
		bool bSwappedClothes = false;
		bool bWrongTurn = false;
		bool bAskedToTurn = false;
		bool bDinerVisitor = false, bAskedDiner = false, bShownClipping = false, bFiledDiner = false;
		TArray<FS47CheckoutLine> Lines;
		bool Contains(ES47Product Product) const
		{
			return Lines.ContainsByPredicate([Product](const FS47CheckoutLine& Line) { return Line.Product==Product; });
		}
		FString ShopComment;
		ES47Product DisplayExtra=ES47Product::None;
		bool bServed = false;
		bool bShot = false;
		bool bPaperPermit = false;
		bool bImpatient = false, bExtraPutBack = false;
		bool bWalkedOut = false; // S5 Restless
		uint8 Wrong = 0; // LOCALS40: S47MidnightLocals40::EWrong, the part a clothes-tell copy gets wrong
		ES47MapPacket Packet = ES47MapPacket::None;
		bool bPacketHeld = false;
		FString InterviewCarbon;
	};
	TArray<FTicket> Tickets;
	TArray<FString> Closed;
	int32 TicketsClosed = 0;
	int32 AliensServed = 0;
	int32 LocalsRefused = 0;
	int32 StockLoss = 0;
	int32 ShelfShort = 0;
	int32 LocalIncidents = 0;
	int32 AlienIncidents = 0;
	int32 TillCents = 0;
	int32 TargetCents = 0;
	int32 NextSlot() const;
	int32 SubtotalCents = 0;
	bool bAtCounter = false;
	bool bReadCard = false;
	FDateTime DutyDate{1986, 4, 9};
	FDateTime ExpiryFor(int32 AccountIndex) const;
	bool bDinerNight = false, bReadDinerEdition = false;
	TSet<ES47MidnightAction> DriverChecks;
	bool bUsedFile = false;
	FString LastDetail, QuestionOnFile, PendingStatement;
	int32 ShownPhoto = INDEX_NONE;
	void StartRoster(int32 Seed, int32 ShiftNumber, const TArray<FString>& PriorClosed, bool bCopyRamp, bool bQuiet = false);
	bool PatienceOn() const;
	void NotePatience();
	FString PatienceCue;
	int32 PutBackRows = 0;
	int8 PatienceOverride = -1; // Self test only: -1 follows s47.caliche.LocalPatience.
	// LOCALS40
	bool bForty = false;
	FString FiledClothesText(int32 Index) const;
	FString FiledFaceText(int32 Index) const;
	FString SeenClothes() const;
	FString SeenFace() const;
	bool RemembersRefusal() const;
};
