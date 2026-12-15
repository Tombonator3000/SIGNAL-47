#include "S47MidnightShift.h"
#include "S47Gamepad.h"
#include "S47MidnightPortrait.h"
#include "S47MidnightForms.h"
#include "S47MidnightTerminal.h"
#include "S47MidnightLink.h"

#include "S47Audio.h"
#include "S47Media.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "S47Flow.h"
#include "S47Image.h"
#include "S47GameStyle.h"
#include "S47FreeformTerminal.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "S47Json.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47Flashlight.h"
#include "S47MidnightCounter.h"
#include "S47MidnightReview.h"
#include "S47MidnightStation.h"
#include "S47MidnightBackrooms.h"
#include "S47Keys.h" // EASY-USE
#include "S47MidnightRetail.h"
#include "S47MidnightPoster.h"
#include "S47MidnightPests.h"
#include "S47MidnightFuelCard.h"
#include "S47MidnightBinPile.h" // BINPILE
#include "S47MidnightCloserLook.h"
#include "S47Saves.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "HAL/IConsoleManager.h"
#include "S47MidnightRestless.h" // S5 Restless
#include "S47MidnightOdd.h" // S3 Odd
#include "S47MidnightStaffRoom.h" // STAFF ROOM

namespace
{
	constexpr int32 Visits = FS47MidnightCounter::CustomersPerShift;
	TSharedRef<SVerticalBox> DriverCaption(const FString& Name,const FString& Caption)
	{
		const auto Subtitle = SNew(SVerticalBox);
		if (!Name.IsEmpty())
			Subtitle->AddSlot().AutoHeight().Padding(0,0,0,3)
			[SNew(STextBlock).Text(FText::FromString(Name)).Font(S47Game::Term(20.f)).ColorAndOpacity(S47Game::C(0xe8b970))];
		Subtitle->AddSlot().AutoHeight()
			[SNew(STextBlock).Text(FText::FromString(Caption)).Font(S47Game::Type(18.f)).WrapTextAt(660.f).AutoWrapText(true)
			.ColorAndOpacity(S47Game::C(0xf6f1df))];
		return Subtitle;
	}

	TSharedRef<SWidget> CaptionFrame(TSharedRef<SVerticalBox> Subtitle)
	{
		return SNew(SBox).MaxDesiredWidth(700.f)
			[SNew(SBorder).Padding(FMargin(18.f,10.f)).BorderImage(S47Game::Box(S47Game::C(0x10110e,.89f)))[Subtitle]];
	}

	constexpr double WarningSeconds = 60.;
	// Hunt chain (loop audit 7 Dec). Each switch is read where it acts; 0 keeps d312.
	TAutoConsoleVariable<int32> CVarCopyLeavesWrong(TEXT("s47.caliche.CopyLeavesWrong"), 1,
		TEXT("G-01: 1 a copy rung up at the till walks along the pump-side wall to the blue refuse hopper and stands there with two red eyes until the hunt. 0 = it leaves by the road (d312)."));
	TAutoConsoleVariable<int32> CVarTurnedAwayReturn(TEXT("s47.caliche.TurnedAwayReturn"), 1,
		TEXT("G-03: 1 from night 5, when two or more copies were turned away at the till and not shot, one comes back after the last customer: short warning, short hunt with one body. 0 = turned-away copies are gone (d312)."));
	// G-02 (timecard chain). Read when the closing sheet is signed; 0 keeps 58dc07172.
	TAutoConsoleVariable<int32> CVarCopyClaimsAccount(TEXT("s47.caliche.CopyClaimsAccount"),1,
		TEXT("G-02: 1 a copy rung up at the till takes the account whose face it wore: the county closes it when the shift is signed and the next timecard carries the death notice. ")
		TEXT("At least four of the eight accounts always stay open. 0 = a served copy leaves no record (d312)."));
	// G-12. Read when a night is lost and when the next attempt draws its roster; 0 replays the same customers (d312).
	TAutoConsoleVariable<int32> CVarRetryReshuffle(TEXT("s47.caliche.RetryReshuffle"),1,
		TEXT("G-12: 1 a lost night writes an attempt number on the timecard and the retry draws a new roster from the contract seed mixed with it: ")
		TEXT("who comes, which of them are copies and their mismatches change. Attempt 0 is the contract roster. 0 = a retry replays the same night (d312)."));
	// D328: 1986 Socorro/Caliche County deadpan bureaucratic notices on the CRT.
	TAutoConsoleVariable<int32> CVarCalicheCountyMemos(TEXT("s47.caliche.CountyMemos"),1,
		TEXT("Night Shift D328: 1 adds deadpan 1986 Caliche County bureaucratic memos per night to the terminal; 0 off."));
	// Player text never prints the digits 47 (G-12, G-13): a count that would is written as "over" the nearest lower count that does not.
	FString CardTally(int32 Count)
	{
		if (!FString::FromInt(Count).Contains(TEXT("47"))) return FString::FromInt(Count);
		int32 Below = Count - 1;
		while (FString::FromInt(Below).Contains(TEXT("47"))) --Below;
		return FString::Printf(TEXT("over %d"), Below);
	}
	FString RetryNotice(int32 Attempt)
	{
		const FString Number = FString::FromInt(Attempt + 1);
		return Number.Contains(TEXT("47"))
			? FString(TEXT("Another attempt at this shift. The county reissued tonight's run sheet. The faces you remember are not the ones coming."))
			: FString::Printf(TEXT("Attempt %s at this shift. The county reissued tonight's run sheet. The faces you remember are not the ones coming."), *Number);
	}
	// Warning before a hunt raised only by the chain (no copy admitted at the till).
	constexpr double ChainWarningSeconds = 30.;
	// G-03 and G-07 threats at the closing gate. Kept in one place so the timecard chain (G-02, G-05, G-06) can sit beside it.
	int32 ReturningThreat(const FS47MidnightCounter& Counter, int32 Night)
	{
		return FS47MidnightStation::ExtraHuntThreats(Night, Counter.ReturningCopies(), false, CVarTurnedAwayReturn.GetValueOnGameThread() != 0, false);
	}
	constexpr int32 WorkPay = 100;
	struct FFleetRecord { const TCHAR* Plate; const TCHAR* Vehicle; const TCHAR* Status; bool Authorized; };
	const FFleetRecord Fleet[] = {
		{TEXT("NMJ 403"), TEXT("Sedan / county roads office"), TEXT("AUTHORIZED / open fuel account"), true},
		{TEXT("KLV 816"), TEXT("Sedan / survey crew"), TEXT("AUTHORIZED / open fuel account"), true},
		{TEXT("BSR 271"), TEXT("Sedan / state motor pool"), TEXT("HOLD / fuel account suspended"), false},
		{TEXT("TRC 552"), TEXT("Pickup / irrigation crew"), TEXT("HOLD / pickup account only; compare body style"), false}
	};
	FString Money(int32 Cents) { const int32 Amount = FMath::Abs(Cents); return FString::Printf(TEXT("%s$%d.%02d"), Cents < 0 ? TEXT("-") : TEXT(""), Amount / 100, Amount % 100); }
	// A sum that depends on what was lost: never print the digits 47 (rounded down to the dollar, or said without a figure).
	FString PlainMoney(int32 Cents)
	{
		const FString Exact = Money(Cents);
		if (!Exact.Contains(TEXT("47"))) return Exact;
		const FString Dollars = Money(Cents / 100 * 100);
		return Dollars.Contains(TEXT("47")) ? FString(TEXT("several dollars")) : TEXT("over ") + Dollars;
	}
	bool CanAffordBookPurchase(int32 FloatCents, int32 UpgradeDebitCents, int32 GroceryCostCents, int32 SupplyDebitCents, int32 AvailableCashCents, int32 CostCents, int32 OtherBookDebitCents)
	{
		return FloatCents - OtherBookDebitCents - UpgradeDebitCents >= CostCents
			&& (!(GroceryCostCents || SupplyDebitCents || UpgradeDebitCents) || AvailableCashCents >= CostCents);
	}

	using S47MidnightPortrait::CountyPhoto;

	void WriteStock(const S47J::FObj& Card,const FS47MidnightStockTake& Stock)
	{
		if (!Stock.Recorded) return;
		auto H=S47J::New();
		S47J::Set(H,TEXT("version"),2);
		S47J::Set(H,TEXT("invoiceNight"),Stock.InvoiceNight); S47J::Set(H,TEXT("paidCents"),Stock.InvoiceCents);
		S47J::Set(H,TEXT("receivedMask"),Stock.ReceivedMask); S47J::Set(H,TEXT("unloaded"),Stock.Unloaded);
		auto Rows=[&](const TCHAR* Key,const auto& Units,int32 N) {
			TArray<double> Out;
			for(int32 I=0;I<N;++I) Out.Add(Units[I]);
			S47J::Set(H,Key,Out);
		};
		S47J::Set(H,TEXT("caseSize"),Stock.CaseSize);
		S47J::Set(H,TEXT("parkedMask"),Stock.ParkedMask);
		Rows(TEXT("caseLeft"),Stock.CaseLeft,3);
		Rows(TEXT("shelf"),Stock.Shelf,3); Rows(TEXT("reserve"),Stock.Reserve,3); Rows(TEXT("bins"),Stock.Bins,3);
		Rows(TEXT("openCarton"),Stock.Carton,Stock.Remaining);
		S47MidnightShelfSave::Write(H,Stock.Sections); // s47.caliche.WholeShop: nothing while Sections is unrecorded
		S47J::Set(Card,TEXT("stockHandover"),H);
	}

	bool ReadStock(const S47J::FObj& Card,int32 Night,FS47MidnightStockTake& Out)
	{
		if (!S47J::Has(Card,TEXT("stockHandover"))) { Out={}; return true; }
		auto H=S47J::Obj(Card,TEXT("stockHandover"));
		FS47MidnightStockTake Stock;
		const int Version=S47J::Int(H,TEXT("version"));
		if (Version!=1 && Version!=2) return false;
		Stock.Recorded=true;
		Stock.InvoiceNight=S47J::Int(H,TEXT("invoiceNight"));
		Stock.InvoiceCents=S47J::Int(H,TEXT("paidCents"));
		Stock.ReceivedMask=S47J::Int(H,TEXT("receivedMask"),-1);
		if (Stock.InvoiceNight<0 || Stock.InvoiceNight>=Night || Stock.InvoiceCents<0 || (Stock.InvoiceNight>0)!=(Stock.InvoiceCents>0) ||
			Stock.ReceivedMask<0 || Stock.ReceivedMask>7 || !H->TryGetBoolField(TEXT("unloaded"),Stock.Unloaded) ||
			(Stock.ReceivedMask && !Stock.Unloaded)) return false;
		auto Rows=[&](const TCHAR* Key,auto& Units,int32 Limit,bool Fixed) {
			const TArray<TSharedPtr<FJsonValue>>* Values=nullptr;
			if (!H->TryGetArrayField(Key,Values) || Values->Num()>int32(Units.size()) || (Fixed && Values->Num()!=int32(Units.size()))) return false;
			for(int32 I=0;I<Values->Num();++I)
			{
				double V=0;
				if (!(*Values)[I]->TryGetNumber(V) || !(V>=0 && V<=Limit) || V!=int32(V)) return false;
				Units[I]=int32(V);
			}
			if (!Fixed) Stock.Remaining=Values->Num();
			return true;
		};
		if (!Rows(TEXT("shelf"),Stock.Shelf,FS47MidnightRetail::RowCapacity,true) ||
			!Rows(TEXT("reserve"),Stock.Reserve,FS47MidnightRetail::RowCapacity,true) ||
			!Rows(TEXT("bins"),Stock.Bins,FS47MidnightRetail::BinCapacity,true) ||
			!Rows(TEXT("openCarton"),Stock.Carton,FS47MidnightRetail::RowCount-1,false)) return false;
		if (Version==1)
		{
			if (!Stock.InvoiceNight) return false;
			Stock.CaseSize=1;
			for(int Row=0;Row<3;++Row) Stock.CaseLeft[Row]=(Stock.ReceivedMask&(1<<Row)) ? 0 : 1;
		}
		else
		{
			Stock.CaseSize=S47J::Int(H,TEXT("caseSize"),-1);
			Stock.ParkedMask=S47J::Int(H,TEXT("parkedMask"),-1);
			if ((Stock.CaseSize!=1 && Stock.CaseSize!=FS47MidnightRetail::SupplierCaseSize && Stock.CaseSize!=0) ||
				(Stock.CaseSize>0)!=(Stock.InvoiceNight>0) || Stock.ParkedMask<0 || Stock.ParkedMask>7 ||
				!Rows(TEXT("caseLeft"),Stock.CaseLeft,Stock.CaseSize,true)) return false;
			int Empty=0,Partial=0;
			for(int Row=0;Row<3 && Stock.CaseSize;++Row)
			{
				if (!Stock.CaseLeft[Row]) Empty|=1<<Row;
				else if(Stock.CaseLeft[Row]<Stock.CaseSize) Partial|=1<<Row;
			}
			if (Stock.ReceivedMask!=Empty || Stock.ParkedMask!=Partial || (Partial && !Stock.Unloaded) ||
				(!Stock.InvoiceNight && Stock.Unloaded)) return false;
		}
		S47MidnightShelfSave::Read(H,Stock.Sections); // s47.caliche.WholeShop: a card without the field reads as a fresh shop
		Out=Stock; return true;
	}

	// Timecard chain fields (G-02, G-05, G-06). Each is optional: a card written before them reads as no notices, step 0 and full health.
	struct FChainCard
	{
		TArray<FString> DeathNotices;
		int32 WatcherStep = 0;
		int32 HealthCap = 100;
		// G-12 retry attempt and the G-13 contract record (wrong badges admitted, copies shot, the ending). Missing = 0 / none.
		int32 Attempt = 0;
		int32 WrongReliefs = 0;
		int32 CopiesShot = 0;
		FString ContractEnd;
		int32 AuditMarks = -1;
		// G-13 audit fixes (7 Dec review): copies shot after the notice, staff struck on night 14, faces copies took, and the audit's
		// parts frozen with a closed contract (closed, step, reliefs, credited shots, struck). Missing = 0 / none / not frozen.
		int32 CopiesShotAudited = 0;
		int32 StaffStruck = 0;
		TArray<FString> ClaimedFaces;
		TArray<int32> AuditParts;
		FS47RestlessCard Restless; // S5 Restless: last night's thief and a timecard read by a copy; missing = none
		S47MidnightOdd::FCard Odd; // S3 Odd: the odd visitors seen this contract and the small one's pin; missing = none
		S47MidnightBinPile::FCard BinPile; // BINPILE: the heap in the yard bin; missing = an empty bin
		int32 ShopUpgrades = 0;
	};
	void ReadChain(const S47J::FObj& Card, const TArray<FString>& ClosedAccounts, FChainCard& Chain)
	{
		Chain = FChainCard();
		for (const FString& Account : S47J::Strs(Card, TEXT("deathNotices")))
			if (ClosedAccounts.Contains(Account) && !Chain.DeathNotices.Contains(Account) && Chain.DeathNotices.Num() < S47MidnightLocals40::Count) Chain.DeathNotices.Add(Account); // LOCALS40: forty accounts
		Chain.WatcherStep = FMath::Clamp(S47J::Int(Card, TEXT("watcherStep")), 0, FS47MidnightStation::MaxWatcherStep);
		Chain.HealthCap = FMath::Clamp(S47J::Int(Card, TEXT("healthCap"), 100), FS47MidnightStation::MinCarriedHealth, 100);
		Chain.Attempt = FMath::Clamp(S47J::Int(Card, TEXT("attempt")), 0, FS47MidnightCounter::MaxAttempt);
		Chain.WrongReliefs = FMath::Clamp(S47J::Int(Card, TEXT("wrongReliefs")), 0, 1000);
		Chain.CopiesShot = FMath::Clamp(S47J::Int(Card, TEXT("copiesShot")), 0, 1000);
		const FString End = S47J::Str(Card, TEXT("contractEnd"));
		if (End == TEXT("clean") || End == TEXT("taken")) Chain.ContractEnd = End;
		Chain.AuditMarks = S47J::Has(Card, TEXT("auditMarks")) ? FMath::Clamp(S47J::Int(Card, TEXT("auditMarks")), 0, 1000) : -1;
		Chain.CopiesShotAudited = FMath::Clamp(S47J::Int(Card, TEXT("copiesShotAudited")), 0, 1000);
		Chain.StaffStruck = FMath::Clamp(S47J::Int(Card, TEXT("staffStruck")), 0, 1000);
		for (const FString& Account : S47J::Strs(Card, TEXT("claimedAccounts")))
			if (ClosedAccounts.Contains(Account) && !Chain.ClaimedFaces.Contains(Account) && Chain.ClaimedFaces.Num() < S47MidnightLocals40::Count) Chain.ClaimedFaces.Add(Account); // LOCALS40: forty accounts
		const TArray<double> Parts = S47J::Nums(Card, TEXT("auditRecord"));
		if (Parts.Num() == 5 && Chain.AuditMarks >= 0)
			for (const double Part : Parts) Chain.AuditParts.Add(FMath::Clamp(int32(Part), 0, 1000));
		FS47MidnightRestless::ReadCard(Card, Chain.Restless); // S5 Restless
		S47MidnightOdd::ReadCard(Card, Chain.Odd); // S3 Odd
		S47MidnightBinPile::ReadCard(Card, Chain.BinPile); // BINPILE
		Chain.ShopUpgrades = S47J::Int(Card, TEXT("shopUpgrades")) & 0xF;
	}

	// G-12: a lost night stamps only its attempt number on the card on disk. Everything else stays as the last signature left it
	// (the carried injury in particular is only stored by a signed card), so Continue after a loss gives the same next attempt.
	bool StampAttempt(const FString& Path, int32 Attempt)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path)) return false;
		const auto Card = S47J::Read(Text);
		if (S47J::Int(Card, TEXT("format")) != 1 || !S47J::Has(Card, TEXT("seed"))) return false;
		if (Attempt > 0) S47J::Set(Card, TEXT("attempt"), Attempt); else Card->RemoveField(TEXT("attempt"));
		return S47Saves::WriteAtomic(Path, S47J::Write(Card));
	}

	bool ReadCard(const FString& Path, int32& Seed, int32& Night, int32& Hunts, int32& FloatCents, bool& Alarm, TArray<FString>& ClosedAccounts, ES47CountyReply& Reply, int32& Tokens, int32& Pins, FS47PosterPrint& Poster, FString& Payroll, FS47MidnightStockTake& Stock, FChainCard& Chain)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path)) return false;
		const auto Card = S47J::Read(Text);
		if (S47J::Int(Card, TEXT("format")) != 1 || !S47J::Has(Card, TEXT("seed"))) return false;
		const int32 ReadNight = S47J::Int(Card, TEXT("night"));
		if (ReadNight < 1 || ReadNight > 1000000 || !ReadStock(Card,ReadNight,Stock)) return false;
		Seed = S47J::Int(Card, TEXT("seed"));
		Tokens = FMath::Clamp(S47J::Int(Card,TEXT("serviceTokens")),0,1000000);
		Pins = S47J::Int(Card,TEXT("servicePins")) & 3;
		Poster.Read(Card); Payroll=S47J::Str(Card,TEXT("previousPayroll")).Left(160);
		Night = ReadNight;
		const FString LastWire=S47J::Str(Card,TEXT("countyReply"));
		Reply=ES47CountyReply::Unanswered;
		if(ReadNight>=13 && LastWire==TEXT("pickup")) Reply=ES47CountyReply::Pickup;
		if(ReadNight>=13 && LastWire==TEXT("watch")) Reply=ES47CountyReply::Watch;
		ClosedAccounts = S47J::Strs(Card, TEXT("closedAccounts"));
		Hunts = FMath::Clamp(S47J::Int(Card, TEXT("huntsSurvived")), 0, 1000000);
		Alarm = S47J::Bool(Card, TEXT("forecourtAlarm"));
		FloatCents = FMath::Clamp(S47J::Int(Card, TEXT("floatCents"), 300), 0, 1000000);
		ReadChain(Card, ClosedAccounts, Chain);
		return true;
	}
}

FS47MidnightShift::FS47MidnightShift(US47Main* Main) : M(Main),
	Counter(MakeUnique<FS47MidnightCounter>()), Station(MakeUnique<FS47MidnightStation>(Main)), Poster(MakeShared<FS47MidnightPoster>(Main)), Pests(MakeUnique<FS47MidnightPests>(Main)), FuelCard(MakeUnique<FS47MidnightFuelCard>(Main)) {}
FS47MidnightShift::~FS47MidnightShift() = default;

FString FS47MidnightShift::ProfileFile() const { return M->Flow->Saves.Dir / TEXT("caliche-night-shift.json"); }

#if !UE_BUILD_SHIPPING
bool FS47MidnightShift::StockHandoverForTest()
{
	FS47MidnightRetail Initial; FS47MidnightStockTake Stock,Back;
	Initial.CloseStock(Stock); Stock.Shelf[0]=1;
	auto Card=S47J::New(); WriteStock(Card,Stock);
	if(!ReadStock(Card,6,Back) || !Back.Recorded || Back.InvoiceNight || Back.Shelf!=Stock.Shelf) return false;

	// The old format stores completion bits only. Each unset bit is one paid single pack.
	auto Legacy=S47J::Obj(Card,TEXT("stockHandover"));
	Legacy->RemoveField(TEXT("caseSize")); Legacy->RemoveField(TEXT("caseLeft")); Legacy->RemoveField(TEXT("parkedMask"));
	S47J::Set(Legacy,TEXT("version"),1); S47J::Set(Legacy,TEXT("invoiceNight"),5); S47J::Set(Legacy,TEXT("paidCents"),1100);
	S47J::Set(Legacy,TEXT("receivedMask"),1); S47J::Set(Legacy,TEXT("unloaded"),true);
	if(!ReadStock(Card,6,Back) || Back.CaseLeft!=std::array<int,3>{0,1,1} || Back.CaseSize!=1 || Back.ParkedMask) return false;
	auto Updated=S47J::New(); WriteStock(Updated,Back);
	if(!ReadStock(Updated,6,Back) || Back.CaseSize!=1 || Back.CaseLeft!=std::array<int,3>{0,1,1}) return false;
	// s47.caliche.WholeShop: the sections ride inside the handover; a handover without them reads as a fresh shop.
	if(Back.Sections.Recorded) return false;
	FS47MidnightShelves Shop; Shop.DayShift(47,6); Shop.Order(3); Shop.Close(Back.Sections);
	auto WithSections=S47J::New(); WriteStock(WithSections,Back);
	FS47MidnightStockTake Reread;
	if(!ReadStock(WithSections,6,Reread) || !Reread.Sections.Recorded || Reread.Sections.Shelf!=Back.Sections.Shelf || Reread.Sections.OrderMask!=(1<<3)) return false;
	// G-13 audit fields (7 Dec review): an older card reads as no audited shots, no staff mark, no claimed faces and no frozen parts.
	FChainCard Chain;
	auto OldCard=S47J::New();
	S47J::Set(OldCard,TEXT("copiesShot"),3); S47J::Set(OldCard,TEXT("contractEnd"),FString(TEXT("clean"))); S47J::Set(OldCard,TEXT("auditMarks"),2);
	ReadChain(OldCard,{TEXT("C-118")},Chain);
	if(Chain.CopiesShot!=3 || Chain.CopiesShotAudited || Chain.StaffStruck || !Chain.ClaimedFaces.IsEmpty() || !Chain.AuditParts.IsEmpty() || Chain.AuditMarks!=2) return false;
	auto NewCard=S47J::New();
	S47J::Set(NewCard,TEXT("copiesShotAudited"),1); S47J::Set(NewCard,TEXT("staffStruck"),1); S47J::Set(NewCard,TEXT("auditMarks"),3);
	S47J::Set(NewCard,TEXT("claimedAccounts"),TArray<FString>{TEXT("C-118"),TEXT("C-999"),TEXT("C-118")});
	S47J::Set(NewCard,TEXT("auditRecord"),TArray<double>{1.,1.,0.,1.,1.});
	ReadChain(NewCard,{TEXT("C-118")},Chain);
	if(Chain.CopiesShotAudited!=1 || Chain.StaffStruck!=1 || Chain.ClaimedFaces!=TArray<FString>{TEXT("C-118")} || Chain.AuditParts.Num()!=5) return false;
	// ShopUpgradeDebit counts against OpeningFloat and triggers the BuyingCash gate in OpenStationBook().
	if (!CanAffordBookPurchase(500, 0, 0, 0, 500, 150, 0) || !CanAffordBookPurchase(500, 0, 0, 0, 500, 250, 0)) return false;
	if (CanAffordBookPurchase(500, 400, 0, 0, 300, 150, 0) || CanAffordBookPurchase(500, 400, 0, 0, 300, 250, 0)) return false;
	if (CanAffordBookPurchase(600, 600, 0, 0, 300, 150, 0) || CanAffordBookPurchase(600, 600, 0, 0, 300, 250, 0)) return false;
	if (CanAffordBookPurchase(700, 400, 0, 0, 100, 150, 0) || CanAffordBookPurchase(700, 400, 0, 0, 100, 250, 0)) return false;
	if (!CanAffordBookPurchase(700, 400, 0, 0, 300, 150, 0) || !CanAffordBookPurchase(700, 400, 0, 0, 300, 250, 0)) return false;
	if (CanAffordBookPurchase(700, 400, 0, 0, 300, 150, 250) || CanAffordBookPurchase(700, 400, 0, 0, 300, 250, 150)) return false;
	return ReadStock(S47J::New(),6,Back) && !Back.Recorded;
}
#endif

bool FS47MidnightShift::WriteProgress(int32 NextNight)
{
	if (!bCanWrite) return false;
	auto Card = S47J::New();
	S47J::Set(Card, TEXT("format"), 1);
	S47J::Set(Card, TEXT("seed"), Seed);
	S47J::Set(Card, TEXT("night"), NextNight);
	S47J::Set(Card, TEXT("huntsSurvived"), HuntsSurvived);
	S47J::Set(Card, TEXT("closedAccounts"), ClosedAtClockIn);
	S47J::Set(Card, TEXT("floatCents"), OpeningFloat);
	S47J::Set(Card, TEXT("forecourtAlarm"), bOwnAlarm);
	S47J::Set(Card,TEXT("serviceTokens"),SignedTokens);
	S47J::Set(Card,TEXT("servicePins"),SignedPins);
	Poster->Signed.Write(Card); WriteStock(Card,SignedStock);
	if(!SignedPayroll.IsEmpty()) S47J::Set(Card,TEXT("previousPayroll"), SignedPayroll);
	if(NextNight==13 && CountyReply!=ES47CountyReply::Unanswered)
		S47J::Set(Card,TEXT("countyReply"),FString(CountyReply==ES47CountyReply::Pickup ? TEXT("pickup") : TEXT("watch")));
	// Timecard chain: written only when they differ from a fresh card, so a d312 card and a chain card read the same.
	if(!DeathNotices.IsEmpty()) S47J::Set(Card,TEXT("deathNotices"),DeathNotices);
	if(WatcherStep>0) S47J::Set(Card,TEXT("watcherStep"),WatcherStep);
	if(HealthCapAtClockIn<100) S47J::Set(Card,TEXT("healthCap"),HealthCapAtClockIn);
	// G-12 / G-13: written only when set, so a card without them reads exactly as before.
	if(Attempt>0) S47J::Set(Card,TEXT("attempt"),Attempt);
	if(WrongReliefs>0) S47J::Set(Card,TEXT("wrongReliefs"),WrongReliefs);
	if(CopiesShot>0) S47J::Set(Card,TEXT("copiesShot"),CopiesShot);
	if(CopiesShotAudited>0) S47J::Set(Card,TEXT("copiesShotAudited"),CopiesShotAudited);
	if(StaffStruck>0) S47J::Set(Card,TEXT("staffStruck"),StaffStruck);
	if(!ClaimedFaces.IsEmpty()) S47J::Set(Card,TEXT("claimedAccounts"),ClaimedFaces);
	if(ShopUpgrades>0) S47J::Set(Card,TEXT("shopUpgrades"),ShopUpgrades & 0xF);
	FS47MidnightRestless::WriteCard(Card,FS47MidnightRestless::Signed()); // S5 Restless: written only when something is carried
	S47MidnightOdd::WriteCard(Card,S47MidnightOdd::Signed()); // S3 Odd: likewise
	S47MidnightBinPile::WriteCard(Card,S47MidnightBinPile::Signed()); // BINPILE: likewise, only with something in the bin
	S47MidnightLocals40::WriteCard(Card); // LOCALS40: locals turned away on signed nights, written only when someone remembers
	if(ContractEnd!=EContractEnd::None)
	{
		S47J::Set(Card,TEXT("contractEnd"),FString(ContractEnd==EContractEnd::Clean ? TEXT("clean") : TEXT("taken")));
		S47J::Set(Card,TEXT("auditMarks"),FMath::Max(0,FinaleMarks));
		if(FinaleRecord.bSet)
			S47J::Set(Card,TEXT("auditRecord"),TArray<double>{double(FinaleRecord.Closed),double(FinaleRecord.Step),double(FinaleRecord.Reliefs),double(FinaleRecord.Shots),double(FinaleRecord.Struck)});
	}
	return S47Saves::WriteAtomic(ProfileFile(), S47J::Write(Card));
}

void FS47MidnightShift::SetStage(EStage Next, int32 Minute)
{
	Stage = Next;
	if (Next == EStage::Close) Station->CallMorningRide();
	if (Next == EStage::Close) { const FString CarNote = Station->TrafficAuditNote(); if (!CarNote.IsEmpty()) Reviews.Add(CarNote); } // S4 TRAFFIC
	if (M->Story) M->Story->SetClock((Minute % 1440) * 60.);
}

void FS47MidnightShift::Begin()
{
	const FString Path = ProfileFile();
	FChainCard Chain;
	const bool bRead = ReadCard(Path, Seed, Night, HuntsSurvived, OpeningFloat, bOwnAlarm, ClosedAtClockIn, CountyReply, SignedTokens, SignedPins, Poster->Signed, SignedPayroll, SignedStock, Chain);
	if (!bRead) Chain = FChainCard();
	DeathNotices = Chain.DeathNotices; WatcherStep = Chain.WatcherStep; HealthCapAtClockIn = Chain.HealthCap;
	Attempt = Chain.Attempt; WrongReliefs = Chain.WrongReliefs; CopiesShot = Chain.CopiesShot;
	CopiesShotAudited = Chain.CopiesShotAudited; StaffStruck = Chain.StaffStruck; ClaimedFaces = Chain.ClaimedFaces;
	SignedShopUpgrades = Chain.ShopUpgrades & 0xF; ShopUpgrades = SignedShopUpgrades; ShopUpgradeDebit = 0;
	FS47MidnightRestless::Signed() = Chain.Restless; // S5 Restless
	S47MidnightOdd::Signed() = Chain.Odd; // S3 Odd
	S47MidnightBinPile::Signed() = Chain.BinPile; // BINPILE
	S47MidnightLocals40::Remembered() = bRead ? S47MidnightLocals40::ReadCardFile(Path) : TArray<FString>(); // LOCALS40
	bRetriedNight = false;
	ContractEnd = Chain.ContractEnd == TEXT("clean") ? EContractEnd::Clean : Chain.ContractEnd == TEXT("taken") ? EContractEnd::Taken : EContractEnd::None;
	FinaleMarks = ContractEnd != EContractEnd::None ? Chain.AuditMarks : -1;
	FinaleRecord = FAuditRecord();
	if (FinaleMarks >= 0 && Chain.AuditParts.Num() == 5)
	{
		FinaleRecord.Closed = Chain.AuditParts[0]; FinaleRecord.Step = Chain.AuditParts[1]; FinaleRecord.Reliefs = Chain.AuditParts[2];
		FinaleRecord.Shots = Chain.AuditParts[3]; FinaleRecord.Struck = Chain.AuditParts[4]; FinaleRecord.bSet = true;
	}
	// A closed card without its audit count (edited or cut short) shows the signed record rather than a bare zero.
	if (ContractEnd != EContractEnd::None && FinaleMarks < 0) FinaleMarks = DeskMarks(false);
	// G-13: a card left in the old overtime (past the final night, no ending) is worked as the final night once the ending is on.
	if (bRead && FS47MidnightStation::ContractEndingOn() && ContractEnd == EContractEnd::None && Night > FS47MidnightStation::FinalNight)
	{
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight: overtime card night=%d goes to the final night %d"), Night, FS47MidnightStation::FinalNight);
		Night = FS47MidnightStation::FinalNight;
	}
	if (!bRead)
	{
		Seed = FMath::Rand();
		Night = 1;
		if (IFileManager::Get().FileExists(*Path))
		{
			bCanWrite = false;
			SaveNotice = TEXT("This timecard could not be read. You can work a practice shift.");
		}
		else if (!WriteProgress(Night)) SaveNotice = TEXT("Timecard could not be saved on this device.");
	}
	BeginNight();
}

bool FS47MidnightShift::ShowTillTotals() const
{
	return TillOverlay.IsValid() && Stage != EStage::Off && Stage != EStage::Report && !M->UI->Modal();
}

FText FS47MidnightShift::TillTotals() const
{
	return FText::FromString(FString::Printf(TEXT("SHIFT RECEIPTS    %s / %s\nCUSTOMERS         %d / %d"),
		*Money(NetTill()), *Money(Counter->QuotaCents()), Counter->Completed(), Visits));
}

void FS47MidnightShift::InstallTillOverlay()
{
	if (TillOverlay || !GEngine || !GEngine->GameViewport) return;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	auto Slot=[Weak](bool bGun) {
		return SNew(SBox).MinDesiredWidth(92).MinDesiredHeight(45)
			[SNew(SBorder).Padding(FMargin(4,2))
				.BorderImage_Lambda([Weak,bGun] {
					auto S=Weak.Pin();
					const bool Selected=S && S->Station->Armed()==bGun;
					return S47Game::Box(S47Game::C(0x24241f,.87f),Selected?S47Game::C(0xffedbd):S47Game::C(0x737364),Selected?3.f:1.f,5.f);
				})
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				[SNew(STextBlock).Font(S47Game::Term(16)).Justification(ETextJustify::Center)
					.ColorAndOpacity(S47Game::C(0xffefd0)).Text_Lambda([Weak,bGun] {
						auto S=Weak.Pin();
						if(!bGun)
						{
							if(!S) return FText::GetEmpty();
							const FString Held=S->Poster->HoldingPrint() ? TEXT("PRINT") : S->Station->HeldItemLabel();
							return FText::FromString(S47Gamepad::Hint(TEXT("1"),TEXT("DPAD LEFT"))+TEXT("   ")+Held);
						}
						if(!S || !S->Station->HasSidearm()) return FText::FromString(S47Gamepad::Hint(TEXT("2"),TEXT("DPAD RIGHT"))+TEXT("   EMPTY"));
						return FText::FromString(FString::Printf(TEXT("%s   PISTOL\n%d / %d"),*S47Gamepad::Hint(TEXT("2"),TEXT("DPAD RIGHT")),S->Station->Rounds(),S->Station->MaxRounds()));
					})]];
	};
	const auto Health=SNew(SOverlay)
		+SOverlay::Slot()[SNew(SProgressBar).BarFillStyle(EProgressBarFillStyle::Scale)
			.BackgroundImage(S47Game::Box(S47Game::C(0x39221e)))
			.FillImage(S47Game::Box(FLinearColor::White))
			.FillColorAndOpacity(S47Game::C(0x96352b)).Percent_Lambda([Weak]() -> TOptional<float> {
				auto S=Weak.Pin(); return S ? float(S->Station->Health())/100.f : 0.f;
			})]
		+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[SNew(STextBlock).Font(S47Game::Term(16)).ShadowOffset(FVector2D(1,1))
				.ShadowColorAndOpacity(FLinearColor::Black).ColorAndOpacity(FLinearColor::White)
				.Text_Lambda([Weak] {
					auto S=Weak.Pin();
					if(!S) return FText::GetEmpty();
					// G-06: a stiff shoulder shows its limit beside the health.
					const int32 Limit=S->Station->HealthCap();
					return FText::FromString(Limit<100 ? FString::Printf(TEXT("%d / 100   LIMIT %d"),S->Station->Health(),Limit) : FString::Printf(TEXT("%d / 100"),S->Station->Health()));
				})];
	TillOverlay=SNew(SOverlay).Visibility_Lambda([Weak] {
		auto S=Weak.Pin();
		return S && S->ShowTillTotals()
			? EVisibility::HitTestInvisible:EVisibility::Collapsed;
	})
	+SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0,0,32,36)
		[SNew(SVerticalBox)
			+SVerticalBox::Slot().AutoHeight().Padding(0,0,0,4)[SNew(SBox).MinDesiredHeight(18)[Health]]
			+SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
				+SHorizontalBox::Slot().AutoWidth().Padding(0,0,4,0)[Slot(false)]
				+SHorizontalBox::Slot().AutoWidth()[Slot(true)]]];
	GEngine->GameViewport->AddViewportWidgetContent(TillOverlay.ToSharedRef(),2);
}

bool FS47MidnightShift::SharedHuntRunning() const { return Station->TeamHunt(); }
FDateTime FS47MidnightShift::ShiftDate() const { return Counter->ShiftDate(); }
void FS47MidnightShift::BeginCountyFloor()
{
	bCountyFloor=true;
	bCanWrite=false;
	Stage=EStage::BetweenVisits;
	Station->Start();
	const auto At=FS47MidnightStation::GuestCounterSpot();
	M->Player->Place(At.X,At.Y,0.);
	M->UI->Objective(TEXT("County relief clerk. Help scan the basket or use the county terminal."));
}

void FS47MidnightShift::BeginNight()
{
	M->UI->Close(true);
	if (Stage != EStage::Off) Station->Stop();
	// G-12: a retried night draws its own roster; attempt 0 (every fresh or signed night) is the contract roster.
	const int32 RosterAttempt = CVarRetryReshuffle.GetValueOnGameThread() != 0 ? Attempt : 0;
	Counter->Start(Seed, Night, ClosedAtClockIn, RosterAttempt);
	if (RosterAttempt > 0)
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight: retry reshuffle night=%d attempt=%d roster=%s"), Night, RosterAttempt, *Counter->RosterKey());
	LastRegisterSlip.Reset();
	// A failed shift discards its unsigned reply. Only shift 13 carries a signed decision.
	if (Night != 13) CountyReply = ES47CountyReply::Unanswered;
	bCountyCarbonFiled=false;
	bAbandoned = bCaught = bPassed = bDispatched = bFuelPaid = false;
	AwaySeconds = 0.;
	if (ContractEnd == EContractEnd::None) { FinaleMarks = -1; FinaleRecord = FAuditRecord(); }
	FRandomStream Slips(HashCombineFast(GetTypeHash(Seed), GetTypeHash(Night)));
	PumpNumber = Slips.RandRange(1, 2);
	Gallons = Slips.RandRange(5, 17);
	bClaimMatches = Slips.RandRange(0, 1) == 1;
	DispatchLoss = 0;
	FleetIndex = Slips.RandRange(0, UE_ARRAY_COUNT(Fleet)-1);
	bFleetOpened = bFleetPosted = bFleetApproved = false;
	PlateLoss = 0;
	TerminalAccount = INDEX_NONE; bSearchResults = false;
	TerminalQuery.Reset();
	bOrdered = bBoughtAlarm = false;
	CountySupplyDebit=0;
	ShopUpgrades=SignedShopUpgrades;
	ShopUpgradeDebit=0;
	CountySupplyReceipts.Reset();
	Reviews.Reset();
	LastObjective.Empty();
	InspectSeconds = 0.;
	bInspectReacted = false;
	Station->Start();
	Station->SetShopUpgrades(ShopUpgrades);
	// Timecard chain: the watcher's step (G-05) before the yard events, and the carried limit (G-06) once the station is up.
	Station->SetWatcherStep(WatcherStep);
	Station->StartShiftEvents(Seed,Night);
	Station->CarryInjury(FS47MidnightStation::CarryInjuryOn() ? HealthCapAtClockIn : 100);
	Station->RestoreStock(SignedStock);
	Station->StartServiceClub(Seed,Night,SignedTokens,SignedPins);
	Poster->Start(Poster->Signed);
	Pests->Start(Night,Seed);
	FuelCard->Clear();
	if (M && M->Night && M->Night->Flashlight)
	{
		M->Night->Flashlight->bHave = true;
		M->Night->Flashlight->bDrains = false;
		M->Night->Flashlight->bOn = false;
		M->Night->Flashlight->bUvFilter = false;
	}
	if (bOwnAlarm) Station->FitForecourtAlarm();
	SetStage(EStage::Timecard, 22 * 60);
	if(M->CountyLink) M->CountyLink->BeginShift();
	InstallTillOverlay();
	// G-13: a finished contract opens on its closing sheet, not on another shift.
	if (FS47MidnightStation::ContractEndingOn() && ContractEnd != EContractEnd::None)
	{
		SetStage(EStage::Report, 6 * 60);
		OpenContractClosed();
		return;
	}
	if (FS47MidnightStation::ContractEndingOn() && Night >= FS47MidnightStation::ExtensionNight && Night <= FS47MidnightStation::FinalNight)
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight: contract audit standing night=%d marks=%d allowed=%d"), Night, DeskMarks(false), FS47MidnightStation::MarksAllowed);
	// STAFF ROOM (s47.caliche.StaffRoom): the night opens in the staff room at the time clock; the same card opens there.
	if (FS47MidnightStaffRoom::SendToClock(M, Night, ClosedAtClockIn, FS47MidnightStation::ContractEndingOn() && Night >= FS47MidnightStation::ExtensionNight, bCountyFloor)) return;
	OpenTimecard();
}

void FS47MidnightShift::OpenTimecard()
{
	using namespace S47Kit;
	namespace Forms=S47MidnightForms;
	TArray<FW> Rows = {
		Forms::Ink(Station->RosterHeading(Night)),
		Forms::Ink(FString::Printf(TEXT("10 PM to 6 AM   /   Shift %d   /   Till target %s"), Night, *Money(Counter->QuotaCents()))),
		Forms::Ink(TEXT("Read the shift notice on the wall behind the till for tonight's assignments.")),
		Forms::Note(TEXT("Shop jobs pay $1 each. Your timecard saves when the day driver signs the closing sheet."))
	};
	if (Night == 1)
	{
		Rows.Add(SNew(SBox).Visibility_Lambda([] {
			return S47Gamepad::UsingGamepad() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		})[Forms::Note(TEXT("Left stick to walk   /   Right stick to look   /   A to use"))]);
		Rows.Add(Forms::Ink(TEXT("Dispatch warns of stolen identities. Slide the driver's fuel card through the reader beside the register. Check the county file on the computer to your right.")));
		Rows.Add(Forms::Note(TEXT("The first receipt releases the pistol on the steel tray. A local casualty costs $15. If someone returns after closing, the parts cabinets in the service bay provide cover.")));
	}
	if(Night>=5 && Night<10) Rows.Add(Forms::Note(Station->PayrollRoster()));
	if(!SignedPayroll.IsEmpty()) Rows.Add(Forms::Note(TEXT("Previous closing carbon   /   ")+SignedPayroll));
	if (SignedStock.Recorded && !SignedStock.InvoiceNight)
	{
		Rows.Add(Forms::Note(FString::Printf(TEXT("Signed stock / cola, crackers, AA: shelf %d/%d/%d, reserve %d/%d/%d, backroom %d/%d/%d."),
			SignedStock.Shelf[0],SignedStock.Shelf[1],SignedStock.Shelf[2],SignedStock.Reserve[0],SignedStock.Reserve[1],
			SignedStock.Reserve[2],SignedStock.Bins[0],SignedStock.Bins[1],SignedStock.Bins[2])));
	}
	if(SignedStock.InvoiceNight)
	{
		Rows.Add(Forms::Note(Station->GroceryOrderSlip()));
		Rows.Add(Forms::Note(FString::Printf(TEXT("Opening shop funds %s. %d loose packs waiting at the grocery display."),*Money(OpeningFloat),SignedStock.Remaining)));
	}
	if (Night == 2) Rows.Add(Forms::Ink(TEXT("April 10 night desk. The evening Record is clipped beside the shift board. Read local closures before signing credit slips.")));
	// Timecard chain: what the last signed shift left behind.
	for (const auto& [Line, bInk] : TimecardChainLines()) Rows.Add(bInk ? Forms::Ink(Line) : Forms::Note(Line));
	if(Night==12 || (Night==13 && CountyReply!=ES47CountyReply::Unanswered)) Rows.Add(Forms::Ink(CountyCaseStatus()));
	if (!SaveNotice.IsEmpty()) Rows.Add(Forms::Ink(SaveNotice));
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	const auto Support=Forms::PaperKey(Button(TEXT("County desk support"),[Weak] { if(auto S=Weak.Pin()) FS47MidnightLink::OpenHost(S->M); }));
	const auto Clock=Forms::PaperKey(Action(TEXT("Clock in"), [Weak] { if (auto S = Weak.Pin()) {
		S->M->UI->Close();
		S->SetStage(EStage::BetweenVisits, 22 * 60);
		if (FS47MidnightStaffRoom* Room = FS47MidnightStaffRoom::Current()) Room->PunchIn(); // STAFF ROOM: the physical punch
		if(S->Night==13) S->Station->CallCountyVisitor(S->CountyReply);
		S->Remaining = 2.;
	} }));
	M->UI->Open(Forms::Form(M->UI,Forms::EForm::Timecard,TEXT("CALICHE MOTOR SERVICE  /  TIMECARD"),
		Counter->CountyDate(),Col(Rows,9),Two(Two(Support,Forms::PaperKey(Button(TEXT("Put card down"),[Weak]{if(auto S=Weak.Pin()) S->M->UI->Close();}))),Clock,.68f,.32f),{}));
}

TArray<TPair<FString, bool>> FS47MidnightShift::TimecardChainLines() const
{
	// G-02 death notices and the G-06 stiff shoulder in ink, the G-05 day driver's note as a pencil note. Each line follows its own switch.
	TArray<TPair<FString, bool>> Lines;
	// G-12: a retried night says so, in ink, before anything else the card carries.
	if (Attempt > 0 && CVarRetryReshuffle.GetValueOnGameThread() != 0) Lines.Emplace(RetryNotice(Attempt), true);
	if (CVarCopyClaimsAccount.GetValueOnGameThread() != 0)
		for (const FString& Account : DeathNotices) Lines.Emplace(FS47MidnightCounter::DeathNotice(Account), true);
	const FString Watcher = FS47MidnightStation::WatcherNights() ? FS47MidnightStation::WatcherNotice(WatcherStep, FS47MidnightStation::WatcherCameraOnly(Night)) : FString();
	if (!Watcher.IsEmpty()) Lines.Emplace(Watcher, false);
	if (FS47MidnightStation::CarryInjuryOn() && Station->HealthCap() < 100)
		Lines.Emplace(FS47MidnightStation::InjuryNotice(Station->HealthCap()), true);
	// G-13: from the extension night the card states the goal and the standing, so the last stretch has something to aim at.
	if (FS47MidnightStation::ContractEndingOn() && Night >= FS47MidnightStation::ExtensionNight && Night <= FS47MidnightStation::FinalNight)
	{
		// The notice is news once: not again on a retry of the same night.
		if (Night == FS47MidnightStation::ExtensionNight && Attempt == 0 && !bRetriedNight)
			Lines.Emplace(FString::Printf(TEXT("County notice: your contract is extended to %d shifts. Shift %d ends with a handover audit at the till. From tonight a copy stopped with the pistol takes a mark off, %d at most."),
				FS47MidnightStation::FinalNight, FS47MidnightStation::FinalNight, FS47MidnightStation::MaxPistolCredit), true);
		if (FS47MidnightStation::ReturnNight(Night, true))
		{
			Lines.Emplace(TEXT("Shift 14 of 15. Everything you met on this desk is due back tonight."), true);
			Lines.Emplace(TEXT("If a clerk stands behind your counter after the outage, leave him be. Strike staff and it is a mark on the audit."), true);
		}
		if (Night == FS47MidnightStation::FinalNight)
			Lines.Emplace(TEXT("Final shift. When the last customer leaves, something comes to sign for this station. Hold the desk until the day driver signs."), true);
		const int32 Marks = DeskMarks(false);
		Lines.Emplace(FString::Printf(TEXT("Handover audit so far: %s %s against the desk. Three or fewer and the station is handed over clean. More and the day shift goes to whoever wears your punch."),
			*CardTally(Marks), Marks == 1 ? TEXT("mark") : TEXT("marks")), true);
		Lines.Emplace(AuditLines(Marks).Last(), false);
	}
	return Lines;
}

void FS47MidnightShift::OpenPayrollClaim()
{
	const FString Claim=Station->ReadPayrollClaim();
	if(Claim.IsEmpty()) return;
	using namespace S47Kit;
	const TWeakPtr<FS47MidnightShift> Weak=AsShared();
	auto Settle=[Weak](bool Pay)
	{
		if(auto S=Weak.Pin(); S && S->Station->SettlePayroll(Pay)) S->M->UI->Close();
	};
	TArray<FW> Rows{Text(Claim)};
	if(Station->CanHoldPayroll()) Rows.Add(Button(TEXT("Hold duplicate slip against drawer sheet"),[Settle] { Settle(false); }));
	else Rows.Add(Small(TEXT("The signed drawer sheet hangs on the shift board behind the till.")));
	Rows.Add(Button(TEXT("Pay the extra opening claim  /  $1.00"),[Settle] { Settle(true); }));
	Rows.Add(Button(TEXT("Leave the slip unsigned"),[Weak] { if(auto S=Weak.Pin()) S->M->UI->Close(); }));
	const auto Panel=SNew(SOverlay)
		+SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(28,12,0,12)
		[SNew(SBox).WidthOverride(335.f)[SNew(SBorder).Padding(12.f)
			.BorderImage(S47Game::Box(S47Game::C(0x10110e,.90f)))[Col(Rows,6.f)]]];
	M->UI->Open(ModalContent(M->UI,Panel));
}

void FS47MidnightShift::OpenNoticeBoard()
{
	using namespace S47Kit;
	TArray<FW> Rows {Text(Station->RosterHeading(Night)), Text(Station->NoticeText())};
	if(Night>=5 && Night<10) Rows.Add(Text(Station->PayrollRoster(true)));
	if (Night == 2)
	{
		const TWeakPtr<FS47MidnightShift> Weak = AsShared();
		Rows.Add(Text(TEXT("APRIL 10 NIGHT DESK   The county utility crew left today's evening edition. A kitchen on our rounds has a sealed gas line. Keep the clipping handy.")));
		Rows.Add(Button(TEXT("Unfold the April 10 edition"), [Weak] { if (auto S = Weak.Pin()) S->OpenDinerEdition(); }));
	}
	Rows.Add(Button(TEXT("Use station letterpress"),[Press=TWeakPtr<FS47MidnightPoster>(Poster)] { if(auto P=Press.Pin()) P->OpenPress(); }));
	M->UI->Open(Shell(M->UI, TEXT("CALICHE MOTOR SERVICE  /  SHIFT NOTICES"), Col(Rows), 780));
}

void FS47MidnightShift::OpenDinerEdition()
{
	if (Night != 2) return;
	using namespace S47Kit;
	Counter->ReadDinerEdition();
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	const auto Print = [](const TCHAR* Copy, int32 Size) -> FW
	{
		return SNew(STextBlock).Text(FText::FromString(Copy)).Font(S47Game::Type(Size))
			.WrapTextAt(650.f).AutoWrapText(true).ColorAndOpacity(S47Game::C(0x30281d));
	};
	const auto Rule = SNew(SBox).HeightOverride(2.f)
		[SNew(SBorder).Padding(0).BorderImage(S47Game::Box(S47Game::C(0x493e30)))];
	const auto Page = Col({Print(TEXT("The Caliche Record"),34),Print(TEXT("THURSDAY, APRIL 10, 1986     LATE EDITION     25 CENTS"),14),Rule,
		Print(TEXT("Mesa Diner kitchen loses gas for the night"),25),
		Print(TEXT("County utility foreman Hector Duran sealed the gas line feeding the Mesa Diner griddle at 6 PM Thursday after a leak at the stove."),18),
		Print(TEXT("Coffee and cold sandwiches are still being served. No gas cooking is permitted until the crew returns at 6 AM Friday."),18),
		Print(TEXT("The blue county seal is numbered CG-41. The order covers the griddle alone."),15),
		Button(TEXT("Fold newspaper"), [Weak] { if (auto S = Weak.Pin()) S->M->UI->Close(); })},12.f);
	M->UI->Open(ModalContent(M->UI,SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
			[SNew(SBox).WidthOverride(710.f)[SNew(SBorder).Padding(30.f).BorderImage(S47Game::Box(S47Game::C(0xe5d9b9)))[Page]]]]));
}

bool FS47MidnightShift::ScanPresentedCard(bool* bFirstRead)
{
	if (bFirstRead) *bFirstRead=false;
	if (Station->ShopPowerOut() || !Station->AtCounter() || !Counter->Choose(ES47MidnightAction::Lookup)) return false;
	const bool Fresh=FuelCard->Swipe();
	if (bFirstRead) *bFirstRead=Fresh;
	TerminalAccount = Counter->Appearance();
	bSearchResults = false;
	if(M->CountyLink) M->CountyLink->ShareCheckedDocument();
	if (Fresh && M->Audio) M->Audio->Beep(940,.09,.10);
	return true;
}

void FS47MidnightShift::OpenCardReader(bool LampOn)
{
	if (!Station->AtCounter() || !Counter->Choose(ES47MidnightAction::ReadID)) return;
	if (!LampOn && Night >= 9 && !Counter->PaperPermit() && M && M->Night && M->Night->Flashlight && M->Night->Flashlight->IsUvLit())
		LampOn = true;
	using namespace S47Kit;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	const FLinearColor Ink = LampOn ? S47Game::C(0xe6e8ff) : S47Game::Ink();
	const auto Printed = [&](const FString& Copy, float Size) {
		return Readable(SNew(STextBlock).Text(FText::FromString(Copy)).Font(S47Game::Type(Size)).ColorAndOpacity(Ink));
	};
	auto* Photo = Counter->PaperPermit() ? nullptr : CountyPhoto(Counter->Appearance());
	const auto Fields = Printed(Counter->PresentedCard(true),18.f);
	TArray<FW> CardRows{Printed(TEXT("NEW MEXICO   /   MOTOR POOL"),14.f),
		Photo ? Two(SNew(SBox).HAlign(HAlign_Left)[Image(Photo, 108.f)], Fields,.28f,.72f) : Fields};
	if (LampOn)
	{
		const auto Stripe = [](bool Visible) -> FW {
			return SNew(SBox).HeightOverride(5.f)[SNew(SBorder).Padding(0.f)
				.BorderImage(S47Game::Box(Visible ? S47Game::C(0x9aaaff) : FLinearColor::Transparent))];
		};
		CardRows.Add(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(.42f)[Stripe(true)]
			+ SHorizontalBox::Slot().FillWidth(.10f)[Stripe(!Counter->SealInterrupted())]
			+ SHorizontalBox::Slot().FillWidth(.48f)[Stripe(true)]);
	}
	TArray<FW> Rows{SNew(SBorder).Padding(18.f)
		.BorderImage(S47Game::Box(LampOn ? S47Game::C(0x342d62) : S47Game::Paper(), S47Game::C(0x69746a), 2.f, 6.f))[Col(CardRows,8.f)]};
	if (Night >= 9 && !Counter->PaperPermit())
	{
		Rows.Add(Small(TEXT("County security stock: under ultraviolet light, look for an unbroken blue stripe along the lower edge.")));
		if (LampOn) Rows.Add(Text(Counter->SealUnderLamp()));
		else Rows.Add(Button(TEXT("Hold card under UV lamp"), [Weak] { if(auto S = Weak.Pin()) S->OpenCardReader(true); }));
	}
	if(Counter->PaperPermit())
	{
		Rows.Add(Small(TEXT("There is no stripe to scan. Search the printed name on the records terminal.")));
		Rows.Add(Action(TEXT("Set permit down"), [Weak] { if(auto S=Weak.Pin()) S->M->UI->Close(); }));
	}
	else Rows.Add(Action(TEXT("Slide card through reader"), [Weak] {
		if (auto S = Weak.Pin()) {
			bool FirstRead=false;
			if (!S->ScanPresentedCard(&FirstRead)) { S->M->UI->Toast(TEXT("The reader has no signal.")); return; }
			S->M->UI->Close();
			if (FirstRead && S->Night == 1 && S->Counter->Completed() == 0)
			{
				S->SpokenLine = S->Counter->CustomerName() + TEXT("   Hear that beep? My county record is on the green screen to your right.");
				S->M->UI->Toast(S->SpokenLine,4.);
				S->SpeakCurrentLine();
			}
			else S->M->UI->Toast(FirstRead ? TEXT("Card read. The county file is on the terminal to your right.") : TEXT("The county file is open again."));
		}
	}));
	if(!FuelCard->CanExamine())
	{
		M->UI->Open(Shell(M->UI, TEXT("SOCORRO COUNTY  /  MOTOR POOL CARD"), Col(Rows), 700, true));
		return;
	}
	Rows.RemoveAt(0);
	if (!Counter->PaperPermit()) Rows.Add(Button(TEXT("Put the card down"),[Weak] { if(auto S=Weak.Pin()) S->M->UI->Close(); }));
	auto Panel=SNew(SOverlay)
		+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(20,0,20,28)
		[SNew(SBox).MaxDesiredWidth(600.f)[SNew(SBorder).Padding(8)
			.BorderImage(S47Game::Box(S47Game::C(0x13150f,.88f)))[Col(Rows,3.f)]]];
	M->UI->Open(ModalContent(M->UI,Panel),[Weak] { if(auto S=Weak.Pin()) S->FuelCard->SetDown(); });
	// Opening a replacement modal runs the previous close handler (e.g. after switching on the UV lamp).
	FuelCard->Examine(LampOn,Counter->SealInterrupted());
}

void FS47MidnightShift::SpeakCurrentLine()
{
	FString Words=SpokenLine;
	if (!Words.RemoveFromStart(Counter->CustomerName()+TEXT("   "))) return;
	bGreeted=true;
	Station->SpeakDriver(Words);
}

void FS47MidnightShift::RemoveCountyCaption()
{
	if(CountyCaption && GEngine && GEngine->GameViewport)
		GEngine->GameViewport->RemoveViewportWidgetContent(CountyCaption.ToSharedRef());
	CountyCaption.Reset();
}

void FS47MidnightShift::ShowCountyCaption(const FString& Ticket,int32 Number,const FString& Name,const FString& Words)
{
	RemoveCountyCaption();
	if(!GEngine || !GEngine->GameViewport) return;
	const auto Text=DriverCaption(Name,Words);
	const TWeakPtr<FS47MidnightShift> Weak=AsShared();
	CountyCaption=SNew(SOverlay).Visibility_Lambda([Weak,Ticket,Number] {
		const auto S=Weak.Pin();
		return S && !S->bTalking && S->M->CountyLink && S->M->CountyLink->IsCurrentAnswer(Ticket,Number)
			&& S->Station->DriverReplyLeft()>0. ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
	})
	+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(24,0,24,42)[CaptionFrame(Text)];
	// A clerk who is reading the CRT can still see the driver answer. Input stays with the CRT.
	GEngine->GameViewport->AddViewportWidgetContent(CountyCaption.ToSharedRef(),31);
}

void FS47MidnightShift::NextVisit()
{
	if (!Counter->BeginCustomer()) return;
	Station->AdvancePayrollVisit(Counter->Completed());
	Station->AdvanceYardBin(Counter->Completed());
	bGreeted=false;
	InspectSeconds = 0.;
	bInspectReacted = false;
	if (Night>=2) Counter->VisitGroceryDisplay(StoreReview());
	bViewedRecord = false;
	TerminalQuery.Reset(); TerminalAccount = INDEX_NONE; bSearchResults = false;
	const FString BaseGreeting = Counter->Greeting();
	SpokenLine = Counter->CustomerName() + TEXT("   ") + (Night == 1 && Counter->Completed() == 0
		? FString(TEXT("First shift? I left my fuel card on the black reader by your till. Slide it through."))
		: BaseGreeting);
	if (Night >= 2 && !Counter->DinerVisitor() && BaseGreeting != S47MidnightLocals40::RememberLine())
	{
		const FS47MidnightReview ReviewNow = StoreReview();
		if (ReviewNow.bBlood && Counter->Completed() % 2 == 0)
			SpokenLine = Counter->CustomerName() + TEXT("   Either the tile by the register got painted tonight, or you had a lively shift.");
		else if (ReviewNow.Units() <= 3 && Counter->Completed() % 2 == 1)
			SpokenLine = Counter->CustomerName() + TEXT("   Shelves look picked cleaner than a jackrabbit behind the radio tower.");
	}
	Station->GoreNextVisitor(Counter->CurrentIsCopy()); // S2 GORE: a copy walks through blood, a local stops at the door
	Station->SetPatronIsCopy(Counter->CurrentIsCopy());
	Station->TrafficVisit(Counter->Appearance(), Counter->CurrentIsCopy(), Seed, Night, Counter->Completed(), PumpNumber); // S4 TRAFFIC
	Station->Arrive(Counter->ObservedAppearance(), Counter->ObservedTagIndex(), Counter->MapPacket(), Counter->ShelfRequest());
	Station->RestlessVisit(Counter->CurrentIsCopy()); // S5 Restless
	SetStage(EStage::Serving, 22 * 60 + 62 * Counter->Completed());
}

void FS47MidnightShift::OpenLedger(bool bRunSheet, bool bFileQuestion)
{
	if (Stage != EStage::Serving || !Station->AtCounter() || !Counter->HasCustomer()) return;
	using namespace S47Kit;
	using A = ES47MidnightAction;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	if (!bTalking && M->Player)
	{
		if(!M->CountyLink || !M->CountyLink->SharesShopFloor()) M->UI->ClearToasts();
		FVector Stand, Aim;
		if (Station->Anchor(TEXT("CustomerTarget"), Stand, Aim))
		{
			const FVector Eye(M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z);
			const FVector D = Aim - Eye;
			M->Player->Yaw = FMath::Atan2(-D.X, -D.Z);
			M->Player->Pitch = FMath::Atan2(D.Y, FVector2D(D.X,D.Z).Size());
		}
	}
	const bool bFirstSale = Night == 1 && Counter->Completed() == 0;
	if (!bFileQuestion && bFirstSale && !bTalking && bViewedRecord && CanAskDriver() && Counter->DistinctDriverChecks() == 0)
	{
		SpokenLine = Counter->CustomerName() + TEXT("   Got my file? Check my face against the photo. Then ask where dispatch is sending me.");
		SpeakCurrentLine();
	}
	if (!bGreeted && !bFileQuestion) SpeakCurrentLine();
	TArray<FW> Topics;
	auto Ask = [&](const FString& Label, A Question) {
		Topics.Add(Button(Label, [Weak, Question] {
			if (auto S = Weak.Pin()) S->ResolveVisit(Question);
		}));
	};
	if (bFileQuestion)
	{
		if (Counter->HasStatementToKeep())
		{
			if (Counter->IsCurrentStatementKept())
			{
				Topics.Add(Button(TEXT("Refuse sale with retained carbon"), [Weak] {
					if (auto S = Weak.Pin()) S->ResolveVisit(A::Refuse);
				}));
			}
			else
			{
				const FString Label = Counter->RetainedStatement().IsEmpty() ? TEXT("Keep statement") : TEXT("Replace retained statement");
				Topics.Add(Button(Label, [Weak] {
					if (auto S = Weak.Pin(); S && S->Counter->KeepStatement()) S->OpenLedger(false,true);
				}));
			}
		}
		Topics.Add(Button(TEXT("Return to county file"), [Weak] { if (auto S = Weak.Pin()) S->OpenTerminal(); }, Counter->IsCurrentStatementKept()));
	}
	else if (!bRunSheet)
	{
		if (Counter->DinerVisitor())
		{
			for (const auto& Choice : Counter->Choices())
				if (Choice.Action == A::AskDinerShift || Choice.Action == A::ShowDinerClipping || Choice.Action == A::RefuseDinerClaim)
					Ask(Choice.Label,Choice.Action);
		}
		Ask(TEXT("Head"), A::CheckFace);
		Ask(TEXT("Clothes"), A::CheckClothes);
		Ask(TEXT("Hands / arms"), A::CheckHands);
		Ask(TEXT("Movement"), A::CheckTurn);
		Topics.Add(Button(TEXT("Run sheet"), [Weak] { if (auto S = Weak.Pin()) S->OpenLedger(true); }));
	}
	else
	{
		for (const auto& Choice : Counter->Choices())
		{
			switch (Choice.Action)
			{
				case A::Inspect: case A::ReadID: case A::AskRoute: case A::AskAccount:
				case A::InspectPacket: case A::HoldPacket: case A::Refuse:
					Ask(Choice.Label, Choice.Action); break;
				default: break;
			}
		}
		Topics.Add(Button(TEXT("Back to driver"), [Weak] { if (auto S = Weak.Pin()) S->OpenLedger(); }));
	}
	if(bRunSheet && M->CountyLink && !M->CountyLink->HostNote().IsEmpty()) Topics.Add(Small(M->CountyLink->HostNote()));
	Topics.Add(Button(TEXT("Step away"), [Weak] { if (auto S = Weak.Pin()) S->M->UI->Close(); }));
	if (bFirstSale && bViewedRecord)
		Topics.Add(Small(FString::Printf(TEXT("Checks   %d / 2"), FMath::Min(2,Counter->DistinctDriverChecks()))));
	const auto ChoicesBox = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(7,0,0,8)[Small(bFileQuestion ? TEXT("COUNTY INTERVIEW") : bRunSheet ? TEXT("RUN SHEET") : TEXT("VERIFY DRIVER"))]
		+ SVerticalBox::Slot().AutoHeight()[Col(Topics,4.f)];
	FString Caption = SpokenLine;
	const bool bHasSpeaker = Caption.RemoveFromStart(Counter->CustomerName() + TEXT("   "));
	const auto Subtitle=DriverCaption(bHasSpeaker ? Counter->CustomerName() : FString(),Caption);
	if (bFileQuestion)
	{
		Subtitle->AddSlot().AutoHeight().Padding(0,9,0,0)
			[SNew(STextBlock).Text(FText::FromString(TEXT("ON FILE  /  ") + Counter->FileQuestion()))
			.Font(S47Game::Term(19.f)).WrapTextAt(660.f).AutoWrapText(true).ColorAndOpacity(S47Game::C(0xe8b970))];
		if (Counter->IsCurrentStatementKept())
			Subtitle->AddSlot().AutoHeight().Padding(0,4,0,0)[SNew(STextBlock)
				.Text(FText::FromString(TEXT("CARBON RETAINED FOR SHIFT LOG"))).Font(S47Game::Term(17.f))
				.WrapTextAt(660.f).AutoWrapText(true).ColorAndOpacity(S47Game::C(0xc7d5b4))];
	}
	const auto Panel = SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(36,12,12,62)
		[
			SNew(SBox).WidthOverride(bRunSheet || bFileQuestion || Counter->DinerVisitor() ? 370.f : 212.f)
			[SNew(SBorder).Padding(9.f).BorderImage(S47Game::Box(S47Game::C(0x13150f,.84f)))[ChoicesBox]]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(24,0,24,42)
		[
			CaptionFrame(Subtitle)
		];
	if (bFileQuestion && Counter->InterviewPhoto() != INDEX_NONE)
	{
		if (UTexture2D* Photo = CountyPhoto(Counter->InterviewPhoto()))
			Panel->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(16,12,36,54)
			[SNew(SBorder).Padding(8.f).BorderImage(S47Game::Box(S47Game::C(0xd6c9a5)))[Image(Photo,168.f)]];
	}
	M->UI->Open(ModalContent(M->UI,Panel,[Weak,bFileQuestion,bRunSheet] {
		if (auto S=Weak.Pin())
		{
			if (bFileQuestion) S->OpenTerminal();
			else if (bRunSheet) S->OpenLedger();
			else S->M->UI->Close();
		}
	}), [Weak] { if (auto S = Weak.Pin()) S->EndConversation(); });
	bTalking = true;
	if (M->Player && !M->Player->ViewLayer)
	{
		FVector Stand, Aim;
		if (Station->Anchor(TEXT("CustomerTarget"),Stand,Aim))
		{
			const TWeakObjectPtr<AS47Walker> Walker = M->Player;
			M->Player->ViewLayerOwner = this;
			M->Player->ViewLayer = [Walker,Aim](double, double& Yaw, double& Pitch, float& Scale) {
				if (!Walker.IsValid()) return false;
				const FVector Delta = Aim - FVector(Walker->Pos.X,Walker->FloorY+Walker->Eye,Walker->Pos.Z);
				Yaw = FMath::Atan2(-Delta.X,-Delta.Z);
				Pitch = FMath::Atan2(Delta.Y,FVector2D(Delta.X,Delta.Z).Size());
				Scale = .52f;
				return true;
			};
		}
	}
	bRunSheetOpen=bRunSheet;
}

void FS47MidnightShift::EndConversation()
{
	bTalking = false;
	if (M->Player && M->Player->ViewLayerOwner == this)
	{
		M->Player->ViewLayer = nullptr;
		M->Player->ViewLayerOwner = nullptr;
	}
}

#if !UE_BUILD_SHIPPING
TSharedPtr<SWidget> FS47MidnightShift::CountyPageForTest() const
{
	const auto View=CountyScreen.Pin();
	return View ? View->KeyTarget() : nullptr;
}
#endif

bool FS47MidnightShift::CanAskDriver() const
{
	return !M->CountyLink || !M->CountyLink->InterviewBusy();
}
bool FS47MidnightShift::AskCountyFile(int32 File,ES47MidnightAction Field,bool CountyAsked)
{
	if (Stage!=EStage::Serving || !Station->AtCounter() || Station->ShopPowerOut() ||
		!CanAskDriver() || !Counter->AskFromFile(File,Field)) return false;
	SpokenLine=Counter->CustomerName()+TEXT("   ")+Counter->LatestDetail();
	if (!CountyAsked || bTalking) OpenLedger(false,true);
	SpeakCurrentLine();
	if (M->CountyLink) M->CountyLink->PublishAnswer(SpokenLine,CountyAsked);
	return true;
}
void FS47MidnightShift::OpenTerminal(bool ReviewsPage)
{
	if (Station->ShopPowerOut())
	{
		M->UI->Toast(TEXT("Blank screen. Reset the shop circuit beside the service shutter."));
		return;
	}
	using namespace S47Kit;
	namespace CRT = S47FreeformTerminal;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	const bool bCardAtTill = Stage == EStage::Serving && Counter->HasCustomer() && Station->AtCounter();
	TArray<FW> Rows, Commands;
	if(Night==12 || (Night==13 && CountyReply!=ES47CountyReply::Unanswered))
		Commands.Add(CRT::Button(TEXT("County wire / missing driver"),[Weak] { if(auto S=Weak.Pin()) S->OpenCountyWire(); }));
	Commands.Add(CRT::Button(TEXT("Scan presented fuel card"), [Weak] {
		if (auto S = Weak.Pin()) {
			S->ScanPresentedCard();
			S->OpenTerminal();
		}
	}, bCardAtTill && !Counter->PaperPermit(), bCardAtTill && !Counter->PaperPermit(),
		Counter->PaperPermit() ? FString(TEXT("Paper permit. Search the name in the county index.")) : FString(TEXT("The reader is empty until a driver presents a card at the till."))));
	const auto Search = [Weak] {
		if (auto S = Weak.Pin()) {
			S->bSearchResults = true; S->TerminalAccount = INDEX_NONE; S->OpenTerminal();
		}
	};
	const auto QueryEntry = SNew(SEditableTextBox)
		.Font(S47Game::Term(23)).Padding(FMargin(12.f,6.f))
		.ForegroundColor(S47Game::C(0xc1fbd2)).BackgroundColor(S47Game::C(0x153d2a))
		.HintText(FText::FromString(TEXT("Enter surname or account number")))
		.Text(FText::FromString(TerminalQuery))
		.OnTextChanged_Lambda([Weak](const FText& Value) {
			if (auto S = Weak.Pin()) S->TerminalQuery = Value.ToString().Left(64);
		})
		.OnTextCommitted_Lambda([Search](const FText&, ETextCommit::Type Type) {
			if (Type == ETextCommit::OnEnter) Search();
		});
	#if !UE_BUILD_SHIPPING
	CountySearchEntry=QueryEntry;
#endif
	Rows.Add(Two(QueryEntry, CRT::Button(TEXT("Search county index"), Search), .67f, .33f));
	Rows.Add(S47MidnightTerminal::SearchKeyboard(QueryEntry,Search));
	if (bSearchResults && TerminalAccount == INDEX_NONE)
	{
		const auto Found = FS47MidnightCounter::FindAccounts(TerminalQuery);
		const auto Matches = S47MidnightLocals40::Page(Found, S47MidnightLocals40::TerminalPage()); // LOCALS40: ten a page past ten
		if (Matches.IsEmpty()) Rows.Add(CRT::Text(TEXT("No matching county account. Try another name or account number.")));
		TArray<FW> Left, Right;
		for (int32 I = 0; I < Matches.Num(); ++I)
		{
			const int32 Index = Matches[I];
			const FString Label = FS47MidnightCounter::AccountLabel(Index) + (Counter->IsDeceased(Index) ? TEXT("   DECEASED") : TEXT(""));
			(I % 2 == 0 ? Left : Right).Add(CRT::Button(Label, [Weak, Index] {
				if (auto S = Weak.Pin()) {
					S->Counter->PullAccount(Index); S->TerminalAccount = Index;
					S->OpenTerminal();
				}
			}));
		}
		if (!Matches.IsEmpty()) Rows.Add(Two(Col(Left,3.f), Col(Right,3.f)));
		if (Found.Num() > S47MidnightLocals40::PageSize) // LOCALS40: previous and next page of the county index
		{
			const int32 Pages = (Found.Num() + S47MidnightLocals40::PageSize - 1) / S47MidnightLocals40::PageSize, At = S47MidnightLocals40::TerminalPage();
			Rows.Add(Two(CRT::Button(FString::Printf(TEXT("Previous page   (%d of %d)"), At + 1, Pages), [Weak] {
				if (auto S = Weak.Pin()) { S47MidnightLocals40::TerminalPage() = FMath::Max(0, S47MidnightLocals40::TerminalPage() - 1); S->OpenTerminal(); } }),
				CRT::Button(TEXT("Next page"), [Weak, Pages] {
				if (auto S = Weak.Pin()) { S47MidnightLocals40::TerminalPage() = FMath::Min(Pages - 1, S47MidnightLocals40::TerminalPage() + 1); S->OpenTerminal(); } }), .5f, .5f));
		}
	}
	if (TerminalAccount != INDEX_NONE)
	{
		if (!ReviewsPage && bCardAtTill && TerminalAccount == Counter->Appearance()) bViewedRecord = true;
		Rows.Add(Two(CRT::Text(FS47MidnightCounter::AccountLabel(TerminalAccount)),CRT::Button(TEXT("Back to index"),[Weak] {
			if (auto S=Weak.Pin()) { S->TerminalAccount=INDEX_NONE; S->OpenTerminal(); }
		}),.69f,.31f));
		if (bCardAtTill && Counter->PaperPermit() && Counter->HasReadCard())
		{
			Rows.Add(CRT::Button(TEXT("Compare printed permit"),[Weak, File=TerminalAccount] {
				auto S=Weak.Pin();
				if (!S || !S->Station->AtCounter() || S->Station->ShopPowerOut() || !S->Counter->PaperPermit() || !S->Counter->HasReadCard()) return;
				if (File!=S->Counter->Appearance())
				{
					S->M->UI->Toast(TEXT("The name on the permit belongs to another county file.")); return;
				}
				if (S->M->CountyLink) S->M->CountyLink->ShareCheckedDocument();
				S->M->UI->Toast(TEXT("Name matched. Paper permit filed with this ticket."));
			}));
		}
		const auto Record = Readable(CRT::Text(Counter->AccountFile(TerminalAccount)));
		UTexture2D* Photo = CountyPhoto(TerminalAccount);
		Rows.Add(CRT::Panel(TEXT("DRIVER IDENTIFICATION"), Photo ? Two(SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Center)[Image(Photo,152.f)], Record, .24f, .76f) : Record));
		if (bCardAtTill)
		{
			auto FieldButton = [Weak, File = TerminalAccount](const TCHAR* Label, ES47MidnightAction Field)
			{
				return CRT::Button(Label, [Weak,File,Field] {
					if (auto S=Weak.Pin()) S->AskCountyFile(File,Field,false);
				},false,TAttribute<bool>::CreateLambda([Weak]{
					auto S=Weak.Pin(); return S && S->CanAskDriver();
				}),TEXT("Wait for the driver to finish answering."));
			};
			using A = ES47MidnightAction;
			const auto BirthAndStatus = Two(FieldButton(TEXT("Ask about birth date"),A::AskBirth), FieldButton(TEXT("Ask about account status"),A::AskStatus));
			const auto PhotoAndRoute = Two(FieldButton(TEXT("Show archive photograph"),A::CheckFace), FieldButton(TEXT("Ask about dispatch"),A::AskRoute));
			Rows.Add(CRT::Panel(TEXT("TURN TO DRIVER"), Col({BirthAndStatus, PhotoAndRoute,
				FieldButton(TEXT("Ask about collection order"),A::AskAccount)},3.f)));
		}
		if (!Counter->RetainedStatement().IsEmpty() && Counter->Appearance() == TerminalAccount)
			Rows.Add(CRT::Panel(TEXT("RETAINED FOR THIS VISIT"), CRT::Text(Counter->RetainedStatement())));
	}
	if (bCardAtTill && Counter->HasReadCard()) Rows.Add(CRT::Small(Counter->PresentedCard()));
	if (!Station->NotedPlate().IsEmpty())
	{
		Rows.Add(CRT::Small(TEXT("Plate copied at the pump: NM ") + Station->NotedPlate()));
		Rows.Add(CRT::Button(TEXT("Look up noted license plate"), [Weak] {
			if (auto S = Weak.Pin()) {
				S->bFleetOpened = true;
				S->OpenTerminal();
			}
		}));
		if (bFleetOpened)
		{
			const FFleetRecord* File = nullptr;
			for (const FFleetRecord& Entry : Fleet)
				if (Station->NotedPlate().Equals(Entry.Plate, ESearchCase::IgnoreCase)) { File = &Entry; break; }
			if (File)
			{
				Rows.Add(CRT::Text(FString::Printf(TEXT("NM %s   /   %s\n%s"), File->Plate, File->Vehicle, File->Status)));
				if (bFleetPosted) Rows.Add(CRT::Small(FleetAudit()));
				else Rows.Add(Two(CRT::Button(TEXT("Authorize fleet charge"), [Weak] { if (auto S = Weak.Pin()) S->PostFleet(true); }),
					CRT::Button(TEXT("Flag fleet charge"), [Weak] { if (auto S = Weak.Pin()) S->PostFleet(false); })));
			}
			else Rows.Add(CRT::Text(TEXT("No registration on file for that plate.")));
		}
	}
	Commands.Add(CRT::Button(TEXT("Till journal"),[Weak] { if(auto S=Weak.Pin()) S->OpenCashRegister(true); }));
	Commands.Add(CRT::Button(TEXT("Station watch"),[Weak] { if(auto S=Weak.Pin()) S->OpenStationWatch(); }));
	Commands.Add(CRT::Button(TEXT("County desk support"),[Weak] { if(auto S=Weak.Pin()) FS47MidnightLink::OpenHost(S->M); }));
	if(M->CountyLink && !M->CountyLink->HostNote().IsEmpty()) Rows.Add(CRT::Panel(TEXT("COUNTY DESK"),Readable(CRT::Text(M->CountyLink->HostNote()))));
	Commands.Add(CRT::Button(TEXT("Station orders and shop condition"), [Weak] {
		if (auto S = Weak.Pin()) S->OpenStationBook();
	}));
	Commands.Insert(CRT::Button(TEXT("Motor pool index"),[Weak] { if(auto S=Weak.Pin()) S->OpenTerminal(); },!ReviewsPage),0);
	Commands.Insert(CRT::Button(TEXT("Customer reviews"),[Weak] { if(auto S=Weak.Pin()) S->OpenTerminal(true); },ReviewsPage),1);
	if(bCardAtTill)
		Commands.Add(CRT::Button(TEXT("Talk to driver"),[Weak] { if(auto S=Weak.Pin()) S->OpenLedger(); }));
	Commands.Add(CRT::Button(TEXT("Close"), [Weak] { if(auto S=Weak.Pin()) S->M->UI->Close(); }));
	if (ReviewsPage)
	{
		Rows.Reset();
		Rows.Add(CRT::Text(StoreReview().Screen()));
		Rows.Add(CRT::Panel(TEXT("CUSTOMER SLIPS"), Readable(CRT::Text(Reviews.IsEmpty()
			? FString(TEXT("No comment slips filed this shift.")) : FString::Join(Reviews,TEXT("\n\n"))))));
	}
	else if (!bSearchResults && TerminalAccount == INDEX_NONE)
		Rows.Insert(CRT::Small(TEXT("Enter a surname or account number. Search a blank field for the county directory.")),1);
	if (!ReviewsPage && CVarCalicheCountyMemos.GetValueOnGameThread() != 0)
		Rows.Add(CRT::Panel(TEXT("COUNTY SHIFT MEMO"), Readable(CRT::Text(CountyMemoForNight(Night)))));
	const auto Page=Col(Rows,7.f);
	FirstFrameWrap(Page,750.f);
	const auto Contents=SNew(SScrollBox).ScrollBarStyle(S47Game::QuietBar(S47Game::C(0x619878)))
		.ScrollWhenFocusChanges(EScrollWhenFocusChanges::AnimatedScroll)
		+ SScrollBox::Slot()[Page]
		+ SScrollBox::Slot()[M->UI->DescriptionReadings(Page)];
	const auto Program=SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)[CRT::Text(ReviewsPage ? TEXT("CUSTOMER REVIEWS") : TEXT("MOTOR POOL  /  PERSON FILES"))]
		+ SVerticalBox::Slot().FillHeight(1.f)[Contents];
	const auto ProgramKeys=CRT::Panel(TEXT("PROGRAMS"),Col(Commands,6.f));
	FirstFrameWrap(ProgramKeys,230.f);
	const auto Sidebar=SNew(SScrollBox).ScrollBarStyle(S47Game::QuietBar(S47Game::C(0x619878)))
		.ScrollWhenFocusChanges(EScrollWhenFocusChanges::AnimatedScroll)
		+ SScrollBox::Slot()[ProgramKeys];
	const auto Screen=SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)[CRT::Text(TEXT("SOCORRO COUNTY  /  SERVICE DESK     ") + Counter->CountyDate())]
		+ SVerticalBox::Slot().FillHeight(1.f)[Two(Sidebar,Program,.25f,.75f)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0,8,0,0)[SNew(STextBlock).Font(S47Game::Term(18)).ColorAndOpacity(S47Game::C(0x9be1b6))
			.Text_Lambda([] { return FText::FromString(S47Gamepad::UsingGamepad() ? TEXT("B  STEP BACK      LB / RB  PAGE") :
				TEXT("ESC  STEP BACK      PGUP / PGDN  PAGE")); })];
	const auto TerminalView=S47MidnightForms::WithPageScroll(Screen,Contents);
	// Keep the camera, virtual pointer and keyboard on the same glass as records change.
	if(const auto Current=CountyScreen.Pin(); Current && M->UI->Modal())
	{
		Current->SetScreen(TerminalView,Screen,true);
		return;
	}
	const auto Surface=S47MidnightTerminal::Glass(Station->CountyMonitor());
	const auto View=SNew(SS47ScreenView).bUseLeaves(false).bReadablePicture(true).Screen(INDEX_NONE).MountedGlass(Surface)
		.Web(M->Web.Get()).Walker(M->Player.Get()).OnLeft([Weak] { if(auto S=Weak.Pin()) S->M->UI->Close(); });
	View->SetScreen(TerminalView,Screen,true);
	M->UI->Open(View,[Weak] { if(auto S=Weak.Pin()) S->CountyScreen.Reset(); });
	CountyScreen=View;
}

void FS47MidnightShift::ResolveVisit(ES47MidnightAction Action, bool bAtWorldScanner, int32 ProductSlot, bool bCountyClerk)
{
	if (Stage != EStage::Serving) return;
	using A=ES47MidnightAction;
	const bool Question=bTalking && (Action==A::CheckFace || Action==A::CheckClothes || Action==A::CheckTurn ||
		Action==A::CheckHands || Action==A::AskDinerShift || Action==A::ShowDinerClipping || Action==A::AskRoute || Action==A::AskAccount);
	if (Question && !CanAskDriver()) { M->UI->Toast(TEXT("The driver is still answering.")); return; }
	const int32 PriorChecks = Counter->DistinctDriverChecks();
	const int32 PriorAlienStops = Counter->AliensStopped();
	const int32 PriorEscaped = Counter->EscapedAliens();
	// S1 TrueForm (s47.caliche.TrueForm): the copy's tells the clerk checked, read before a refusal closes the ticket (0 for a local).
	const int32 TurnProven = Action==A::Refuse ? Counter->ProvenTells() : 0;
	const FString Itemized = Action==A::Serve ? Counter->RegisterLines() : FString();
	const bool Used = ProductSlot != INDEX_NONE && Action==ES47MidnightAction::Scan
		? Counter->ScanSlot(ProductSlot) : Counter->Choose(Action);
	if (!Used)
	{
		if (bAtWorldScanner && Action==ES47MidnightAction::Serve)
			M->UI->Toast(FString::Printf(TEXT("Bag every item before taking payment. %d still on the counter."),Counter->BasketSize()-Counter->BaggedCount()));
		return;
	}
	if (bTalking)
	{
		SpokenLine = Counter->InterviewReply(Action);
		if (Night == 1 && Counter->Completed() == 0 && bViewedRecord && PriorChecks < 2 && Counter->DistinctDriverChecks() == 2)
			SpokenLine += TEXT("   That do it? My shopping is by the till.");
		if (Question)
		{
			SpeakCurrentLine();
			if (M->CountyLink) M->CountyLink->PublishAnswer(SpokenLine,false);
		}
	}
	if (Action == ES47MidnightAction::CheckTurn)
	{
		M->UI->Close();
		Station->ShowDriverTurn(Counter->TurnsAwayFromDoor());
		M->UI->Toast(SpokenLine, 3.f);
		return;
	}
	if (Action == ES47MidnightAction::HoldPacket) Station->RemoveMapPacket();
	if (M->Audio)
	{
		if (Action==ES47MidnightAction::Scan) M->Audio->Beep(1150.,.08,.13);
		else if (Action==ES47MidnightAction::Serve) Station->SaleSound();
		else M->Audio->Sfx(TEXT("click"), FS47Sound{.Gain=.3f});
	}
	if(!Counter->HasCustomer())
	{
		const bool Sale=Action==ES47MidnightAction::Serve;
		const bool Refused=Action==ES47MidnightAction::Refuse || Action==ES47MidnightAction::RefuseDinerClaim;
		Station->SettleBasket(Sale ? ES47BasketOutcome::Sold : Refused ? ES47BasketOutcome::Returned : ES47BasketOutcome::Forfeited);
		if (Sale)
		{
			LastRegisterSlip=Counter->LatestDetail()+TEXT("\n")+Itemized;
			Station->HandOverGroceries();
		}
	}
	Station->ShowBasket(*Counter);
	if (Counter->HasCustomer())
	{
		if (bAtWorldScanner) M->UI->Toast((bCountyClerk ? FString(TEXT("County clerk scanned: ")) : FString())+Counter->LatestDetail(), 2.f); else OpenLedger(bRunSheetOpen);
		return;
	}
	M->UI->Close();
	M->UI->Toast((bCountyClerk ? FString(TEXT("County clerk rang up: ")) : FString())+Counter->Summary(), 3.f);
	FuelCard->Clear();
	ES47CheckoutDeparture Departure=Action!=A::Shoot ? ES47CheckoutDeparture::WalkOut
		: (Counter->AliensStopped()>PriorAlienStops ? ES47CheckoutDeparture::ShotCopy : ES47CheckoutDeparture::ShotLocal);
	// G-01 (s47.caliche.CopyLeavesWrong): a copy that was just rung up does not head for the road.
	if (Action==A::Serve && Counter->EscapedAliens()>PriorEscaped && CVarCopyLeavesWrong.GetValueOnGameThread()!=0)
		Departure=ES47CheckoutDeparture::ServedCopy;
	Station->Depart(Departure);
	if (Departure==ES47CheckoutDeparture::WalkOut && TurnProven>0) Station->TurnAtTill(Night, TurnProven); // S1 TrueForm
	const int32 Done = Counter->Completed();
	if(Done==Visits) Station->AdvancePayrollVisit(Done);
	if(M->CountyLink) M->CountyLink->CloseTicket(Done,Counter->Summary(),Counter->SalesCents());
	if (Done == 1 && FS47MidnightStation::BreakerDue(Night)) Station->TripShopCircuit();
	if (Night>=2)
	{
		const FString Slip=Counter->LastShopReview();
		if (!Slip.IsEmpty()) Reviews.Add(Slip);
	}
	else if (Done == 2 || Done == 5)
		Reviews.Add(FString::Printf(TEXT("Visit %d, counter survey: %s %s"), Done, *Station->Condition(), *Poster->Survey()));
	if (Done == Visits) OpenClosingGate();
	else if (Done == 2)
	{
		SetStage(EStage::Pump, 23 * 60 + 57);
		Station->StartPumpVisit(PumpNumber, Gallons, Fleet[FleetIndex].Plate);
	}
	else if (Done == 4 && !bDispatched)
	{
		SetStage(EStage::Dispatch, 2 * 60);
		Remaining = 9.;
		Station->RingDispatchPhone();
	}
	else
	{
		SetStage(EStage::BetweenVisits, 22 * 60 + 62 * Done - 8);
		Remaining = 6.;
	}
}

void FS47MidnightShift::OpenClosingGate()
{
	// HUNT CHAIN GATE (loop audit 7 Dec). d312: a hunt only when a copy was admitted at the till.
	// G-03 (turned-away copies return) and G-07 (admitted relief copy) add threats here, each behind its own switch.
	// The timecard chain (G-02, G-05, G-06) also touches this gate: add beside these lines, do not reorder them.
	const int32 Admitted=Counter->EscapedAliens();
	const int32 Returning=ReturningThreat(*Counter, Night);
	const bool bReliefCopy=FS47MidnightStation::ReliefCopyHunts() && Station->ReliefCopyInside();
	// G-13 (s47.caliche.ContractEnding): the final night's audit is taken as the last customer leaves, and something always comes.
	const bool bFinale=FinalNight();
	if (bFinale)
	{
		// Frozen here: a look at the eyes during the warning, or a shot in the hunt, changes neither the count nor the sheet.
		FinaleRecord=AuditRecord(true);
		FinaleMarks=DeskMarks(true);
		const bool bTaken=!FS47MidnightStation::HandedOverClean(FinaleMarks);
		// "It answers to": only faces served copies took over the contract, never a local the clerk shot.
		TArray<FString> Closed;
		if (CVarCopyClaimsAccount.GetValueOnGameThread()!=0)
		{
			Closed=ClaimedFaces;
			for (const FString& Account:DeathNotices) Closed.AddUnique(Account);
			for (const FString& Account:Counter->AccountsClaimedByServedCopies()) Closed.AddUnique(Account);
		}
		TArray<FString> Names;
		for (const FString& Account:Closed)
		{
			const FString Name=FS47MidnightCounter::AccountHolder(Account);
			if (!Name.IsEmpty() && Names.Num()<3) Names.Add(Name);
		}
		FString Faces;
		for (int32 I=0;I<Names.Num();++I) Faces+=(I==0 ? FString() : I==Names.Num()-1 ? FString(TEXT(" and ")) : FString(TEXT(", ")))+Names[I];
		Station->SetContractFinale(FinaleMarks,bTaken,Faces,WrongReliefs>0 || Station->WrongReliefAdmitted());
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight: handover audit night=%d marks=%d allowed=%d taken=%d closed=%d faces=%d uniform=%d huntsSurvived=%d"),
			Night, FinaleMarks, FS47MidnightStation::MarksAllowed, bTaken, Closed.Num(), Names.Num(), WrongReliefs>0 || Station->WrongReliefAdmitted(), HuntsSurvived);
	}
	if (Admitted > 0 || Returning > 0 || bReliefCopy || bFinale)
	{
		SetStage(EStage::Prepare, 5 * 60);
		Station->SetOutWarningSensor();
		Remaining = (Admitted > 0 ? WarningSeconds : ChainWarningSeconds) + ((bOwnAlarm || bBoughtAlarm) ? 15. : 0.);
		if (bOwnAlarm || bBoughtAlarm) Station->RingDispatchPhone();
		FString Review = Admitted > 0
			? FString::Printf(TEXT("County review: %d %s made it through the till."),Admitted,Admitted==1 ? TEXT("copy") : TEXT("copies"))
			: FString(TEXT("County review: every copy was stopped at the till."));
		if (Returning > 0)
			Review += FString::Printf(TEXT(" %d you turned away never left the lot. One is walking back."),Counter->ReturningCopies());
		if (bReliefCopy)
			Review += TEXT(" The relief you signed into the service bay is not on the roster. It has not moved since.");
		if (bFinale)
			Review = FString::Printf(TEXT("Handover audit: %s %s against the desk, %d allowed. Something is coming to sign for this station before the day driver does. "),
				*CardTally(FinaleMarks), FinaleMarks==1 ? TEXT("mark") : TEXT("marks"), FS47MidnightStation::MarksAllowed) + Review;
		M->UI->Alert(Review + TEXT(" Secure the storefront and service bay. The portable alarm on the counter fits either entrance pad."),6.f);
		if (Returning > 0 || bReliefCopy)
			UE_LOG(LogTemp, Display, TEXT("S47 Midnight: hunt chain gate night=%d admitted=%d turnedAway=%d returning=%d reliefCopy=%d warning=%.0f"),
				Night, Admitted, Counter->ReturningCopies(), Returning, bReliefCopy, Remaining);
	}
	else SetStage(EStage::Close, 6 * 60);
}

FString FS47MidnightShift::FuelTicket(bool Claim) const
{
	const int32 Quantity = Gallons + (Claim && !bClaimMatches ? 2 : 0);
	return FString::Printf(TEXT("Pump %d   /   %d gal   /   %s"), PumpNumber, Quantity, *Money(Quantity * 90));
}

bool FS47MidnightShift::FleetAuthorized() const { return Fleet[FleetIndex].Authorized; }

void FS47MidnightShift::PostFleet(bool Approve)
{
	if (bFleetPosted || !bFleetOpened || Station->NotedPlate() != Fleet[FleetIndex].Plate) return;
	bFleetPosted = true;
	bFleetApproved = Approve;
	PlateLoss = Approve == FleetAuthorized() ? 0 : 150;
	if (M->Audio) M->Audio->Sfx(TEXT("click"));
	OpenTerminal();
}

FString FS47MidnightShift::FleetAudit() const
{
	if (!bFleetPosted && PlateLoss) return TEXT("Fleet payment on hold. Unreviewed registration cost $1.50.");
	if (!bFleetPosted) return Station->NotedPlate().IsEmpty()
		? TEXT("Vehicle check: no plate noted.") : TEXT("Vehicle check: plate noted, no decision posted.");
	return FString::Printf(TEXT("NM %s / %s. %s"), *Station->NotedPlate(),
		bFleetApproved ? TEXT("charge authorized") : TEXT("charge flagged"),
		PlateLoss ? TEXT("Dispatch correction: $1.50 deducted.") : TEXT("Decision agrees with county registration."));
}

int32 FS47MidnightShift::WholesaleNet() const
{
	return (Station->FleetCaseDelivered() ? 300 : 0) - (bOrdered ? 150 : 0);
}

int32 FS47MidnightShift::GroceryPrice() const
{
	FRandomStream Supplier(HashCombineFast(GetTypeHash(uint32(Seed)^0x43524154u),GetTypeHash(Night)));
	return 100*FMath::TruncToInt(12.f+Supplier.FRandRange(-1.f,1.f));
}
int32 FS47MidnightShift::BuyingCash() const
{
	return OpeningFloat+NetTill()-(bBoughtAlarm ? 250 : 0)-ShopUpgradeDebit-Station->GroceryOrderCost()-CountySupplyDebit;
}
bool FS47MidnightShift::BuyShopUpgrade(int32 Bit)
{
	if (!FS47MidnightStation::UpgradesOn() || Bit < 0 || Bit >= 4) return false;
	const int32 Mask = 1 << Bit;
	if ((ShopUpgrades & Mask) != 0) return false;
	const int32 Cost = FS47MidnightStation::UpgradeCostCents(Bit);
	if (Cost <= 0 || BuyingCash() < Cost) return false;
	ShopUpgrades |= Mask;
	ShopUpgradeDebit += Cost;
	if (Station) Station->SetShopUpgrades(ShopUpgrades);
	if (M && M->Audio) M->Audio->Sfx(TEXT("register"), FS47Sound{.Gain=.55f});
	if (M && M->UI) M->UI->Toast(FString::Printf(TEXT("Purchased upgrade: %s (-%s). Carried on timecard."), FS47MidnightStation::UpgradeLabel(Bit), *Money(Cost)), 4.0f);
	return true;
}
int32 FS47MidnightShift::NetTill() const
{
	return Counter->SalesCents() + WorkPay * Station->WorkDone() + Station->ExtraDutyCents() + Pests->PayCents() + Station->WheelCashCents() - Station->PayrollCost() + WholesaleNet() - DispatchLoss - PlateLoss - Counter->IncidentLossCents() - Counter->StockLossCents() - Station->AisleLossCents()
		- Station->GoreCleanupCents() // S2 GORE: $1.50 for each patch of blood not mopped (0 with s47.caliche.Gore off)
		- Station->OddCleanupCents() // S3 Odd: $1.50 when the torn bags by the yard container are left
		- Station->BinPileCents() // BINPILE: the overflow charge for liners left outside the yard bin (0 with s47.caliche.BinPile off)
		- Station->TrafficTowCents() // PLAY-1208 (s47.caliche.TowFee): the wrecker for each car left standing
		+ Station->UvBonusCents(); // D328: $0.50 hazard credit per Reyes UV phosphor note logged (0 when none logged or off)
}

FString FS47MidnightShift::CountyMemoForNight(int32 InNight)
{
	switch (FMath::Clamp(InNight, 1, 15))
	{
	case 1:  return TEXT("MEMO 86-01 (PERSONNEL): Former operator N. Reyes departed prior to inventory. Do not open drawers labeled 'TAPE LOG' or answer the payphone if both lines ring in unison.");
	case 2:  return TEXT("MEMO 86-02 (WEIGHTS & MEASURES): Pump 2 totalizer occasionally advances while no nozzle is lifted. Bill the county pool anyway and enter 'EVAPORATION' on line 4.");
	case 3:  return TEXT("MEMO 86-03 (ROAD DEPT): Cattle guard on US-60 West reports metallic humming after 01:00. Drivers complaining of missing twenty minutes should be sold black coffee, no receipt.");
	case 4:  return TEXT("MEMO 86-04 (SANITATION): Blue dumpster behind the washroom wall is county property. If the lid opens from the inside, check latches before logging a raccoon complaint.");
	case 5:  return TEXT("MEMO 86-05 (MOTOR POOL): Drivers refused fuel do not linger in the gravel lot. Any footsteps heard circling the service bay after close are officially tumbleweeds.");
	case 6:  return TEXT("MEMO 86-06 (ANIMAL CONTROL): Stray hounds near the highway median possess reflective tapetum in pairs, occasionally trios. High beams discourage inquiries.");
	case 7:  return TEXT("MEMO 86-07 (CIVIL DEFENSE): 365 nm UV inspection bulbs issued to station clerks reveal fluorescent oil around collar seams. Do not ask local ranchers about neck seams.");
	case 8:  return TEXT("MEMO 86-08 (ELECTRIC CO-OP): Fluorescent ballasts in aisle 2 dim when a high-voltage cloud passes below 400 feet. Wait three seconds before cycling the main breaker.");
	case 9:  return TEXT("MEMO 86-09 (HEALTH BOARD): Customers standing dead silent for longer than twelve seconds are deciding on jerky. Under no circumstances mirror their posture.");
	case 10: return TEXT("MEMO 86-10 (SHERIFF ANNEX): If a regular customer presents two identical motor pool cards with slightly warm edges, retain the lighter-weight card and lock the restroom hall.");
	case 11: return TEXT("MEMO 86-11 (HIGHWAY PATROL): Overnight fog bank north of Caliche Mesa is static-charged. Turn off AM radio if voices read back your own license plate.");
	case 12: return TEXT("MEMO 86-12 (COUNTY CLERK): Unsigned carbon forms found under the register mat belong to last month's audit. Do not initial dates prior to your birth year.");
	case 13: return TEXT("MEMO 86-13 (DISPATCH): Tonight's late relief driver has already clocked in twice by telegraph. Verify employee shoe size before unlatching the service bay door.");
	case 14: return TEXT("MEMO 86-14 (SARO LIAISON): Telescope dome shutters remain closed until 05:30. If red warning strobes synchronize with the gas canopy tubes, keep the shotgun chambered.");
	default: return TEXT("MEMO 86-15 (CONTRACT AUDIT): Final inventory reconciles people served against faces still matching county ink. Sign the grey sheet before the sun hits the highway sign.");
	}
}

FS47MidnightReview FS47MidnightShift::StoreReview() const
{
	const auto& Print=Poster->Mounted();
	const bool AtTill=Print.Board==0 && !Poster->HoldingPrint();
	return Station->ReviewShop(AtTill?Print.Message:FString());
}

void FS47MidnightShift::OpenCashRegister(bool bFromPC)
{
	using namespace S47Kit;
	namespace Forms=S47MidnightForms;
	const TWeakPtr<FS47MidnightShift> Weak=AsShared();
	auto Close=[Weak] { if(auto S=Weak.Pin()) S->M->UI->Close(); };
	auto Back=[Weak,bFromPC] { if(auto S=Weak.Pin()) { if (bFromPC) S->OpenTerminal(); else S->M->UI->Close(); } };
	const bool Ticket=Stage==EStage::Serving && Counter->HasCustomer() && Station->AtCounter();
	const bool Ready=!bFromPC && Ticket && Counter->NextProduct()==ES47Product::None;
	const auto Print=[](const FString& Line,float Size) -> FW {
		return Readable(SNew(STextBlock).Text(FText::FromString(Line)).Font(S47Game::Term(Size))
			.ColorAndOpacity(S47Game::C(0xffc16a)).AutoWrapText(true));
	};
	TArray<FW> Rows;
	if (Ticket)
	{
		Rows.Add(Print(FString::Printf(TEXT("TICKET %02d     %d OF %d ITEMS BAGGED"),Counter->Completed()+1,Counter->BaggedCount(),Counter->BasketSize()),23));
		Rows.Add(Print(Counter->RegisterLines(),22));
		Rows.Add(Print(TEXT("SUBTOTAL  ")+Money(Counter->Subtotal()),32));
		if (Counter->NextProduct()!=ES47Product::None) Rows.Add(Print(TEXT("Scan each item at the belt, then ring up the sale at the register."),18));
	}
	else Rows.Add(Print(TEXT("No open ticket."),25));
	if (!LastRegisterSlip.IsEmpty()) Rows.Add(Print(TEXT("LAST RECEIPT\n")+LastRegisterSlip,19));
	Rows.Add(Print(TEXT("Shift sales   ")+Money(Counter->SalesCents()),20));
	if (bFromPC)
	{
		Rows.Add(Print(TEXT("County copy. Use the register keys beside the scanner to take payment."),19));
		M->UI->Open(Forms::Form(M->UI,Forms::EForm::Register,TEXT("TILL JOURNAL"),Counter->CountyDate(),Col(Rows,10),
			Button(TEXT("Return to county desk"),Back,true),Back));
		return;
	}
	const int32 Visit=Counter->Completed();
	const auto Pay=Button(TEXT("Take payment"),[Weak,Visit] {
		if(auto S=Weak.Pin(); S && S->Stage==EStage::Serving && S->Counter->HasCustomer() && S->Station->AtCounter() && S->Station->RegisterInReach()
			&& S->Counter->Completed()==Visit && S->Counter->NextProduct()==ES47Product::None) S->ResolveVisit(ES47MidnightAction::Serve,true);
	},Ready,Ready);
	TArray<FW> Navigation{Button(TEXT("Return to counter"),Close,!Ready)};
	const auto Footer=Two(Col(Navigation,3.f),Pay);
	M->UI->Open(Forms::Form(M->UI,Forms::EForm::Register,TEXT("CASH REGISTER"),Counter->CountyDate(),Col(Rows,10),Footer,Back));
}

bool FS47MidnightShift::CountySupplySalesOpen() const
{
	return !bCountyFloor && (Stage==EStage::Serving || Stage==EStage::BetweenVisits || Stage==EStage::Dispatch);
}

void FS47MidnightShift::OpenStationBook(bool bShelfLog)
{
	using namespace S47Kit;
	namespace Forms=S47MidnightForms;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	auto Back=[Weak]{ if(auto S=Weak.Pin()) S->OpenTerminal(); };
	const auto Tabs=Two(Forms::PaperKey(Button(TEXT("Orders and service"),[Weak]{if(auto S=Weak.Pin()) S->OpenStationBook();})),
		Forms::PaperKey(Button(TEXT("Shelf log"),[Weak]{if(auto S=Weak.Pin()) S->OpenStationBook(true);})));
	auto Display=[&](const TArray<FW>& Entries) {
		M->UI->Open(Forms::Form(M->UI,Forms::EForm::Binder,TEXT("SERVICE MANUAL"),bShelfLog ? TEXT("SHELF LOG") : TEXT("ORDERS"),
			Col(Entries,9),Two(Tabs,Forms::PaperKey(Button(TEXT("Return to county desk"),Back)),.68f,.32f),Back));
	};
	if (bShelfLog)
	{
		const auto Stock=StoreReview();
		TArray<FW> Entries;
		for (int32 Row=0;Row<FS47MidnightRetail::RowCount;++Row)
			Entries.Add(Forms::Ink(FString::Printf(TEXT("%s   /   %d on display"),*Station->StockBinName(Row),Stock.Shelf[Row])));
		if (const FString Sections=Station->SectionShelfLog(); !Sections.IsEmpty()) Entries.Add(Forms::Ink(Sections)); // s47.caliche.WholeShop
		const FString Signed=Station->StockCountReport();
		Entries.Add(Forms::Note(Signed.IsEmpty() ? TEXT("No signed bin counts this shift.") : Signed));
		Entries.Add(Forms::Ink(TEXT("At the labelled backroom bin, count the packs and sign the count. Take one pack to its matching shop shelf.")));
		Entries.Add(Forms::Note(Station->WorkHint()));
		Display(Entries);
		return;
	}
	TArray<FW> Rows = {
		Forms::Ink(StoreReview().Screen()),
		Forms::Note(Station->Condition()),
		Forms::Note(FleetAudit()),
		Forms::Ink(FString::Printf(TEXT("Opening float %s   /   Wholesale costs %s   /   Wholesale receipts %s"),
			*Money(OpeningFloat), *Money(bOrdered ? 150 : 0), *Money(Station->FleetCaseDelivered() ? 300 : 0))),
		Forms::Ink(Reviews.IsEmpty() ? TEXT("No comment slips filed this shift.") : FString::Join(Reviews, TEXT("\n")))
	};
	if (Night>=2)
	{
		if (!Station->GroceryOrderSlip().IsEmpty())
		{
			Rows.Add(Forms::Ink(Station->GroceryOrderSlip()));
			Rows.Add(Forms::Note(FString::Printf(TEXT("Available shop funds %s"),*Money(BuyingCash()))));
		}
		if (Station->GroceryOrderAllowed())
		{
			const int32 Quote=GroceryPrice();
			Rows.Add(Forms::Ink(FString::Printf(TEXT("CALICHE SUPPLY / Mixed grocery lot %s / available %s"),*Money(Quote),*Money(BuyingCash()))));
			const int RetailValue=FS47MidnightRetail::SupplierCaseSize*(S47Products::Get(ES47Product::Cola).Cents+S47Products::Get(ES47Product::Crackers).Cents+S47Products::Get(ES47Product::Batteries).Cents);
			Rows.Add(Forms::Note(FString::Printf(TEXT("Shelf value if all 45 units sell: %s."),*Money(RetailValue))));
			Rows.Add(Forms::Note(TEXT("Three cases of 15: cola, chile crackers and AA batteries. Open the west receiving door, then carry each case to its labelled bin. Unpack what fits; the rest stays on the lower rack.")));
			if (Stage==EStage::Serving || Stage==EStage::BetweenVisits)
			{
				Rows.Add(Forms::PaperKey(Button(TEXT("Buy three cases / 45 units"),[Weak] {
					if(const auto S=Weak.Pin())
					{
						const int32 Price=S->GroceryPrice();
						if (!S->bCountyFloor && (S->Stage==EStage::Serving || S->Stage==EStage::BetweenVisits) && !S->Station->ShopPowerOut() && S->BuyingCash()>=Price)
							S->Station->OrderGroceries(Price);
						S->OpenStationBook();
					}
				},false,BuyingCash()>=Quote,TEXT("Insufficient shop funds."))));
				if (BuyingCash()<Quote) Rows.Add(Forms::Note(TEXT("Insufficient shop funds. Receipts from this shift and money banked on the last timecard are available.")));
			}
			else Rows.Add(Forms::Note(TEXT("Orders closed for this shift.")));
		}
	}
	// s47.caliche.WholeShop: one case per section and night, paid from the same shop funds, on the next clock-in's van.
	if (FS47MidnightShelves::Enabled())
		for (int32 Section=1; Section<FS47MidnightShelves::SectionCount; ++Section)
		{
			Rows.Add(Forms::Ink(Station->SectionOrderLine(Section)));
			const int32 Case=FS47MidnightShelves::Sections[Section].CaseCents;
			if ((Stage!=EStage::Serving && Stage!=EStage::BetweenVisits) || Station->SectionOrdered(Section)) continue;
			Rows.Add(Forms::PaperKey(Button(FString::Printf(TEXT("Order %s case / %s"),FS47MidnightShelves::Sections[Section].Label,*Money(Case)),[Weak,Section,Case] {
				if(const auto S=Weak.Pin())
				{
					if (!S->bCountyFloor && (S->Stage==EStage::Serving || S->Stage==EStage::BetweenVisits) && !S->Station->ShopPowerOut() && S->BuyingCash()>=Case)
						S->Station->OrderSection(Section);
					S->OpenStationBook();
				}
			},false,BuyingCash()>=Case,TEXT("Insufficient shop funds."))));
		}
	const auto CanAffordBook = [](const FS47MidnightShift* Shift, int32 CostCents, int32 OtherBookDebitCents)
	{
		return CanAffordBookPurchase(Shift->OpeningFloat, Shift->ShopUpgradeDebit, Shift->Station->GroceryOrderCost(), Shift->CountySupplyDebit, Shift->BuyingCash(), CostCents, OtherBookDebitCents);
	};
	if (!bOrdered && Counter->Completed() < 2 && CanAffordBook(this, 150, bBoughtAlarm ? 250 : 0))
	{
		Rows.Add(Forms::Note(TEXT("Reserve a case of motor oil from the back room for $1.50. It goes on the floor behind the till. Hand it to the fleet driver at the pump for $3 before the driver leaves.")));
		Rows.Add(Forms::PaperKey(Button(TEXT("Reserve fleet case for $1.50"), [Weak, CanAffordBook] {
			if (const auto S = Weak.Pin())
			{
				if (!S->bOrdered && S->Counter->Completed() < 2 && CanAffordBook(S.Get(), 150, S->bBoughtAlarm ? 250 : 0) && S->Station->OrderFleetCase()) S->bOrdered = true;
				S->OpenStationBook();
			}
		})));
	}
	else Rows.Add(Forms::Note(Station->FleetCaseDelivered() ? TEXT("Signed delivery slip on file.") : bOrdered ? TEXT("Case reserved. Delivery needs the driver's signature at the pump.") : TEXT("Wholesale orders closed.")));
	if (bOwnAlarm || bBoughtAlarm)
		Rows.Add(Forms::Note(TEXT("Forecourt bell installed. The approach alarm gives the clerk 15 extra seconds to secure the shop.")));
	else if (CanAffordBook(this, 250, bOrdered ? 150 : 0))
		Rows.Add(Forms::PaperKey(Button(TEXT("Install early warning bell for $2.50"), [Weak, CanAffordBook] {
			if (const auto S = Weak.Pin())
			{
				if (!S->bOwnAlarm && !S->bBoughtAlarm && CanAffordBook(S.Get(), 250, S->bOrdered ? 150 : 0))
					S->bBoughtAlarm = S->Station->FitForecourtAlarm();
				S->OpenStationBook();
			}
		})));
	if (FS47MidnightStation::UpgradesOn() && !bCountyFloor && (Stage==EStage::Serving || Stage==EStage::BetweenVisits))
	{
		Rows.Add(Forms::Ink(FString::Printf(TEXT("NIGHT SHIFT UPGRADES / Carried on timecard   /   %s available"), *Money(BuyingCash()))));
		for (int32 Bit = 0; Bit < 4; ++Bit)
		{
			const int32 Cost = FS47MidnightStation::UpgradeCostCents(Bit);
			const TCHAR* Label = FS47MidnightStation::UpgradeLabel(Bit);
			if ((ShopUpgrades & (1 << Bit)) != 0)
				Rows.Add(Forms::Note(FString::Printf(TEXT("[INSTALLED] %s"), Label)));
			else
				Rows.Add(Forms::PaperKey(Button(FString::Printf(TEXT("%s   /   %s"), Label, *Money(Cost)), [Weak, Bit] {
					if (auto S = Weak.Pin())
					{
						if (!S->Station->ShopPowerOut() && (S->Stage==EStage::Serving || S->Stage==EStage::BetweenVisits))
							S->BuyShopUpgrade(Bit);
						S->OpenStationBook();
					}
				}, false, BuyingCash() >= Cost, TEXT("Insufficient shop funds."))));
		}
	}
	Rows.Add(Forms::Ink(FString::Printf(TEXT("SARO SUPPLIES / %s available. Reserve here and pay at pickup."),*Money(BuyingCash()))));
	if (const ES47Product Waiting=Station->CountySupplyWaiting(); Waiting!=ES47Product::None)
		Rows.Add(Forms::Note(FString::Printf(TEXT("Reserved: %s. Look on the counter by the window."),S47Products::Get(Waiting).Name)));
	else if (CountySupplySalesOpen())
	{
		for (const ES47Product Product:S47Products::CountySupplies)
		{
			const auto& Item=S47Products::Get(Product);
			Rows.Add(Forms::PaperKey(Button(FString::Printf(TEXT("Reserve %s / %s"),Item.Name,*Money(Item.Cents)),[Weak,Product] {
				if (auto S=Weak.Pin(); S && S->CountySupplySalesOpen() && !S->Station->ShopPowerOut()
					&& S->BuyingCash()>=S47Products::Get(Product).Cents && S->Station->StageCountySupply(Product))
				{
					S->M->UI->Close();
					S->M->UI->Toast(TEXT("Reserved. Pick up and pay at the counter by the window."));
				}
			},false,BuyingCash()>=Item.Cents,TEXT("Insufficient shop funds."))));
		}
	}
	Display(Rows);
}

FString FS47MidnightShift::CountyCaseStatus() const
{
	if(Night==12)
	{
		if(CountyReply==ES47CountyReply::Pickup) return TEXT("County wire: pickup requested. A deputy with shield C-613 will meet the opening clerk at the service shutter next shift.");
		if(CountyReply==ES47CountyReply::Watch) return TEXT("County wire: quiet watch requested. Elena will bring her route carbon to the service shutter next shift.");
		return TEXT("County wire: driver Elena Mora is overdue. Reply on the shop terminal before clock-out. Without a reply, county keeps the search open off site.");
	}
	if(CountyReply==ES47CountyReply::Pickup)
		return Station->CountyContactMade() ? TEXT("County wire: the deputy collected the pickup directions and left to meet Elena at the stock gate.")
			: TEXT("County wire: meet deputy C-613 at the service shutter. Give the deputy Elena's pickup directions.");
	if(bCountyCarbonFiled) return TEXT("County wire: dispatch matched Elena's signed route carbon to the missing truck. Her statement is on file under seal.");
	if(Station->CountyContactMade()) return TEXT("County wire: you hold Elena's route carbon. File it under seal at the shop terminal.");
	return TEXT("County wire: Elena asked to meet quietly at the service shutter. Collect her route carbon for dispatch.");
}

void FS47MidnightShift::OpenCountyWire()
{
	using namespace S47Kit;
	const TWeakPtr<FS47MidnightShift> Weak=AsShared();
	TArray<FW> Rows;
	if(Night==12)
	{
		Rows.Add(Text(TEXT("SOCORRO COUNTY MOTOR POOL  /  CASE 86-19\nElena Mora missed the last call from the truck scales. She rang from the stock gate an hour later, asking for a safe ride or a private place to leave her route carbon. Keep her name off the open radio.")));
		Rows.Add(Text(CountyCaseStatus()));
		Rows.Add(Small(TEXT("Dispatch takes the reply on your signed closing sheet. You can revise it until relief arrives.")));
		const auto Reply=[Weak](ES47CountyReply Choice) {
			if(auto S=Weak.Pin()) { S->CountyReply=Choice; S->OpenCountyWire(); }
		};
		Rows.Add(Button(TEXT("Request county pickup"),[Reply] { Reply(ES47CountyReply::Pickup); }));
		Rows.Add(Button(TEXT("Keep a quiet watch"),[Reply] { Reply(ES47CountyReply::Watch); }));
	}
	else if(Night==13 && CountyReply!=ES47CountyReply::Unanswered)
	{
		Rows.Add(Text(CountyCaseStatus()));
		if(CountyReply==ES47CountyReply::Watch && Station->CountyContactMade() && !bCountyCarbonFiled)
			Rows.Add(Action(TEXT("File the route carbon under seal"),[Weak] {
				if(auto S=Weak.Pin()) { S->bCountyCarbonFiled=true; S->OpenCountyWire(); }
			}));
	}
	Rows.Add(Button(TEXT("Return to county terminal"),[Weak] { if(auto S=Weak.Pin()) S->OpenTerminal(); }));
	M->UI->Open(Shell(M->UI,TEXT("COUNTY WIRE  /  CASE 86-19"),Col(Rows),760));
}

void FS47MidnightShift::OpenRelief()
{
	using namespace S47Kit;
	const TWeakPtr<FS47MidnightShift> Weak=AsShared();
	if(Night==13 && CountyReply!=ES47CountyReply::Unanswered)
	{
		const bool Pickup=CountyReply==ES47CountyReply::Pickup;
		M->UI->Open(Shell(M->UI,TEXT("SOCORRO COUNTY  /  SERVICE ENTRANCE"),Col({
			Text(Pickup ? TEXT("The deputy shows a transport order. The brass shield reads C-613. \"Elena asked for a ride home. Which gate is she waiting at?\"")
				: TEXT("The woman keeps to the shadow of the shutter. \"Elena Mora. That's my name on this copy. I saw my own truck pass the scales while I was still driving it.\" She offers her yellow route carbon.")),
			Button(Pickup ? TEXT("Hand over the pickup directions") : TEXT("Take Elena's route carbon"),[Weak] {
				if(auto S=Weak.Pin()) { S->M->UI->Close(); S->Station->DecideRelief(true); }
			}),
			Button(TEXT("Step back"),[Weak] { if(auto S=Weak.Pin()) S->M->UI->Close(); })
		}),760,true));
		return;
	}
	auto Decide=[Weak](bool Admit) {
		if(auto S=Weak.Pin())
		{
			S->M->UI->Close();
			// G-07: after the closing gate (Close) no hunt is left to raise, so the relief copy does not stay.
			S->Station->DecideRelief(Admit, S->Stage!=EStage::Close && S->Stage!=EStage::Report);
		}
	};
	M->UI->Open(Shell(M->UI,TEXT("CALICHE MOTOR SERVICE  /  RELIEF SIGN-IN"),Col({
		Text(Station->ReliefBadge()), Text(Station->ReliefCall()),
		Button(TEXT("Sign the visitor into the service bay"),[Decide]{Decide(true);}),
		Button(TEXT("Decline access and report the badge"),[Decide]{Decide(false);})
	}),780,true));
}

void FS47MidnightShift::OpenDispatch()
{
	using namespace S47Kit;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	M->UI->Open(Shell(M->UI, TEXT("COUNTY DISPATCH  /  NIGHT LINE"), Col({
		Text(FString(TEXT("The driver called in a fuel ticket. Check the figures against your pump copy before I clear the account."))
			+ (Station->ReliefCall().IsEmpty()?FString():TEXT("\n\n")+Station->ReliefCall())),
		Text(TEXT("DRIVER'S CLAIM     ") + FuelTicket(true)),
		Text(TEXT("YOUR CARBON COPY     ") + FuelTicket()),
		Button(TEXT("Confirm driver's figures"), [Weak] { if (auto S = Weak.Pin()) S->ConfirmDispatch(true); }),
		Button(TEXT("Dispute figures and send the carbon copy"), [Weak] { if (auto S = Weak.Pin()) S->ConfirmDispatch(false); })
	}), 780));
}

void FS47MidnightShift::ConfirmDispatch(bool Accept)
{
	if (Stage != EStage::Dispatch) return;
	DispatchLoss = (Accept == bClaimMatches) ? 0 : 150;
	bDispatched = true;
	M->UI->Close();
	Station->CallRelief();
	M->UI->Toast(DispatchLoss ? TEXT("Dispatch found a reconciliation error. $1.50 charged to the shift.") : TEXT("Dispatch cleared the pump ticket. Carbon copy filed."));
	SetStage(EStage::BetweenVisits, 2 * 60 + 4);
	Remaining = 4.;
}

void FS47MidnightShift::BeginHunt()
{
	SetStage(EStage::Hunt, 5 * 60 + 47);
	// Hunt chain: the same threats the closing gate announced (zero with the switches off).
	const bool bReliefCopy=FS47MidnightStation::ReliefCopyHunts() && Station->ReliefCopyInside();
	Station->StartHunt(Counter->EscapedAliens(), Night, HuntsSurvived, ReturningThreat(*Counter, Night), bReliefCopy);
}

void FS47MidnightShift::Finish(bool Caught)
{
	if(Stage==EStage::Report) return;
	bCaught = Caught;
	Pests->CloseShift();
	if (bFuelPaid && !bFleetPosted && !FleetAuthorized()) PlateLoss = 150;
	bPassed = !Caught && !bAbandoned && NetTill() >= Counter->QuotaCents();
	SetStage(EStage::Report, Caught ? 5 * 60 + 47 : 6 * 60);
	// G-06 (s47.caliche.CarryInjury): tonight's hits follow the clerk into the next attempt, signed or retried. Only a signed card stores it.
	if (FS47MidnightStation::CarryInjuryOn())
	{
		const int32 Carried = FS47MidnightStation::NextHealthCap(Station->LowestHealthTonight());
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight: injury carried night=%d lowest=%d cap=%d->%d signed=%d"),
			Night, Station->LowestHealthTonight(), HealthCapAtClockIn, Carried, bPassed);
		HealthCapAtClockIn = Carried;
	}
	if (bPassed)
	{
		const FS47MidnightShelfTake CarriedSections=SignedStock.Sections;
		SignedPayroll=Station->PayrollReport(); SignedStock=Station->ClosingStock();
		// s47.caliche.WholeShop: a night signed with the switch off leaves the shelves it never opened as the card had them.
		if (!SignedStock.Sections.Recorded) SignedStock.Sections=CarriedSections;
		SignedTokens = Station->TokenBalance(); SignedPins = Station->PrizePins();
		Poster->Signed=Poster->Mounted();
		// s47.caliche.WholeShop: sales lost at an empty section shelf came off tonight's target; the shop funds pay for them instead.
		OpeningFloat = FMath::Clamp(BuyingCash() - Counter->QuotaCents() - Counter->ShelfShortCents(), 0, 1000000);
		bOwnAlarm |= bBoughtAlarm;
		SignedShopUpgrades = ShopUpgrades;
		ClosedAtClockIn = Counter->ClosedAccounts();
		// G-02 (s47.caliche.CopyClaimsAccount): the faces served copies wore are closed with the signature. A retry never gets here.
		DeathNotices.Reset();
		if (CVarCopyClaimsAccount.GetValueOnGameThread() != 0)
		{
			DeathNotices = Counter->AccountsClaimedByServedCopies();
			for (const FString& Account : DeathNotices) ClosedAtClockIn.AddUnique(Account);
			if (!DeathNotices.IsEmpty())
				UE_LOG(LogTemp, Display, TEXT("S47 Midnight: copies claimed accounts night=%d claimed=%s closed=%d living=%d"),
					Night, *FString::Join(DeathNotices, TEXT(",")), ClosedAtClockIn.Num(), Counter->LivingAccounts() - DeathNotices.Num());
		}
		// G-05 (s47.caliche.WatcherNights): looking at the eyes tonight brings them one step nearer.
		if (FS47MidnightStation::WatcherNights())
		{
			const int32 Before = WatcherStep;
			WatcherStep = FS47MidnightStation::NextWatcherStep(WatcherStep, Station->WatcherSeenTonight());
			UE_LOG(LogTemp, Display, TEXT("S47 Midnight: watcher step night=%d seen=%d step=%d->%d"), Night, Station->WatcherSeenTonight(), Before, WatcherStep);
		}
		// A hunt raised by the chain alone (G-03, G-07) counts as a survived hunt too; with the switches off it never happens.
		if (Counter->EscapedAliens() > 0 || Station->HuntExtraThreats() > 0) ++HuntsSurvived;
		// G-13 record for the handover audit: a wrong badge signed in, copies stopped with the pistol. Data only; the audit reads it.
		WrongReliefs += Station->WrongReliefAdmitted() ? 1 : 0;
		CopiesShot += Counter->AliensStopped();
		// The pistol credit counts only copies stopped once the audit is announced; the old total stays for old cards.
		if (Night >= FS47MidnightStation::PistolCreditFromNight) CopiesShotAudited += Counter->AliensStopped();
		StaffStruck += Station->StaffStruckTonight() ? 1 : 0;
		if (FS47MidnightRestless::On()) FS47MidnightRestless::Signed() = Station->RestlessSigned(); // S5 Restless: with the signature only
		if (S47MidnightOdd::On()) S47MidnightOdd::Signed() = Station->OddSigned(); // S3 Odd: likewise
		if (S47MidnightBinPile::On()) S47MidnightBinPile::Signed() = Station->BinPileSigned(); // BINPILE: the heap after the morning (the truck may have come)
		if (Counter->FortyTonight()) S47MidnightLocals40::SignNight(Counter->TurnedAwayLocals(), Counter->ServedLocals()); // LOCALS40: with the signature only
		for (const FString& Account : DeathNotices) if (!ClaimedFaces.Contains(Account) && ClaimedFaces.Num() < S47MidnightLocals40::Count) ClaimedFaces.Add(Account); // LOCALS40
		if (Station->StaffStruckTonight())
			UE_LOG(LogTemp, Display, TEXT("S47 Midnight: staff struck night=%d staffStruck=%d marks=%d"), Night, StaffStruck, DeskMarks(false));
	}
	// G-13 (s47.caliche.ContractEnding): signing the final night ends the contract. The card stays on that night with the outcome.
	const bool bContractEnds = bPassed && FinalNight();
	if (bContractEnds)
	{
		if (FinaleMarks < 0) { FinaleRecord = AuditRecord(false); FinaleMarks = DeskMarks(false); }
		ContractEnd = FS47MidnightStation::HandedOverClean(FinaleMarks) ? EContractEnd::Clean : EContractEnd::Taken;
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight: contract ended night=%d outcome=%s marks=%d allowed=%d closed=%d watcher=%d wrongReliefs=%d copiesShot=%d huntsSurvived=%d"),
			Night, ContractEnd == EContractEnd::Clean ? TEXT("clean") : TEXT("taken"), FinaleMarks, FS47MidnightStation::MarksAllowed,
			ClosedAtClockIn.Num(), WatcherStep, WrongReliefs, CopiesShot, HuntsSurvived);
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight: audit record frozen closed=%d step=%d reliefs=%d credited=%d struck=%d marks=%d"),
			FinaleRecord.Closed, FinaleRecord.Step, FinaleRecord.Reliefs, FinaleRecord.Shots, FinaleRecord.Struck, FinaleMarks);
	}
	if (bPassed) Attempt = 0;
	else if (CVarRetryReshuffle.GetValueOnGameThread() != 0 && bCanWrite && !bCountyFloor)
	{
		// G-12: the retry of this night is the next attempt, on the card at once so Continue from the title gives the same draw.
		Attempt = FMath::Min(Attempt + 1, FS47MidnightCounter::MaxAttempt);
		const bool bStamped = StampAttempt(ProfileFile(), Attempt);
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight: retry reshuffle armed night=%d attempt=%d stamped=%d"), Night, Attempt, bStamped);
	}
	if (bPassed && !WriteProgress(bContractEnds ? Night : Night + 1))
		SaveNotice = bContractEnds ? TEXT("This device could not save the closed contract.") : TEXT("Next shift is available now. This device could not save your timecard.");
	M->UI->Close();
	OpenReport();
}

void FS47MidnightShift::OpenReport()
{
	// G-13: a closed contract reopened by Continue sits in the report stage without a signed night (bPassed is cleared by
	// BeginNight). The use key and the county line's "Return to station" both land here; show the contract's sheet, not a retry.
	if (!bPassed && ContractEnd != EContractEnd::None && FS47MidnightStation::ContractEndingOn()) { OpenContractClosed(); return; }
	using namespace S47Kit;
	namespace Forms=S47MidnightForms;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	const int32 Work = WorkPay * Station->WorkDone();
	TArray<FW> Rows = {
		Forms::Ink(Station->RosterResult(Night,bPassed)),
		Forms::Ink(bAbandoned ? TEXT("The clerk left the station before relief. Shift abandoned.") : bCaught ? TEXT("The relief driver found the store empty. Clerk missing.") :
			bPassed ? TEXT("Clocked out. The relief driver signed for the till.") : TEXT("The till came up short. The manager has put you back on this shift.")),
		Forms::Ink(Counter->EndReport()),
		Forms::Ink(bFuelPaid ? TEXT("Pump carbon: ") + FuelTicket() : TEXT("No fuel slip posted.")),
		Forms::Note(FleetAudit()),
		Forms::Ink(FString::Printf(TEXT("Shop work +%s   /   Dispatch deductions %s   /   Incident deductions %s"), *Money(Work), *Money(DispatchLoss), *Money(Counter->IncidentLossCents()))),
		Forms::Ink(FString::Printf(TEXT("Wholesale %s   /   Stock and customer credits -%s   /   Net till %s   /   Target %s"), *Money(WholesaleNet()), *Money(Counter->StockLossCents()+Station->AisleLossCents()), *Money(NetTill()), *Money(Counter->QuotaCents()))),
		Forms::Note(Reviews.IsEmpty() ? TEXT("No customer comment slips.") : FString::Join(Reviews,TEXT("\n")))
	};
	if(const FString Slip=Station->PayrollReport(); !Slip.IsEmpty()) Rows.Add(Forms::Note(Slip));
	// G-13: the night-14 choice, said where the clerk reads the night back.
	if (Station->StaffStruckTonight())
		Rows.Add(Forms::Ink(bPassed ? TEXT("Handover audit: one mark for striking a member of staff behind the counter.") : TEXT("You struck a member of staff behind the counter. Signed, it would be a mark on the audit.")));
	// S2 GORE (D319): the cleaning charge is in the net till above, so it is said where the clerk reads the night (none with the switch off).
	if (const int32 Cleaning=Station->GoreCleanupCents(); Cleaning>0)
		Rows.Add(Forms::Note(FString::Printf(TEXT("Cleaning charge %s for blood left by the till, taken from the net till."),*PlainMoney(Cleaning))));
	// BINPILE (s47.caliche.BinPile): the overflow charge is in the net till above as well
	if (const int32 Overflow=Station->BinPileCents(); Overflow>0)
		Rows.Add(Forms::Note(FString::Printf(TEXT("Overflow charge %s for liners left outside the refuse container, taken from the net till."),*PlainMoney(Overflow))));
	// PLAY-1208 (s47.caliche.TowFee): the tow fee is in the net till above as well
	if (const int32 Tow=Station->TrafficTowCents(); Tow>0)
		Rows.Add(Forms::Note(FString::Printf(TEXT("Tow fee %s for cars left standing on the forecourt, taken from the net till."),*PlainMoney(Tow))));
	// s47.caliche.WholeShop: what empty section shelves cost (zero with the switch off).
	if (const int32 Short=Counter->ShelfShortCents(); Short>0)
		Rows.Add(Forms::Note(FString::Printf(TEXT("Sales lost at empty shelves %s. The county lowered the target and takes it from the shop funds."),*PlainMoney(Short))));
	Rows.Add(Forms::Note(Station->ClubReport()));
	if (!CountySupplyReceipts.IsEmpty())
		Rows.Add(Forms::Note(TEXT("SARO supplies collected\n")+FString::Join(CountySupplyReceipts,TEXT("\n"))));
	if (const FString UvLine = Station->UvReport(); !UvLine.IsEmpty())
		Rows.Add(Forms::Note(UvLine));

	if(M->CountyLink && Station->CrewView().Status.Closed) Rows.Add(Forms::PaperKey(Button(TEXT("County incident desk"),[Weak]{if(auto S=Weak.Pin()) FS47MidnightLink::OpenHost(S->M); })));
	const FString AnimalControl=Pests->Report();
	if (!AnimalControl.IsEmpty()) Rows.Add(Forms::Note(AnimalControl));
	const FString Notices = Counter->RegistrySummary();
	if(Night==12 || (Night==13 && CountyReply!=ES47CountyReply::Unanswered)) Rows.Add(Forms::Note(CountyCaseStatus()));
	if (!Notices.IsEmpty()) Rows.Add(Forms::Note(Notices));
	const FString SensorNote=Station->SensorReport();
	if (!SensorNote.IsEmpty()) Rows.Add(Forms::Note(SensorNote));
	if (!Station->GroceryOrderSlip().IsEmpty())
	{
		Rows.Add(Forms::Note(Station->GroceryOrderSlip()));
		if(bPassed) Rows.Add(Forms::Note(FString::Printf(TEXT("Signed stock handover: %d loose packs at the display. Next opening funds %s."),
			SignedStock.Remaining,*Money(OpeningFloat))));
	}
	const FString StockSheet=Station->StockCountReport();
	if (!StockSheet.IsEmpty()) Rows.Add(Forms::Note(StockSheet));
	const FString EventNote=Station->EventsReport();
	if (!EventNote.IsEmpty()) Rows.Add(Forms::Note(EventNote));
	if (bBoughtAlarm) Rows.Add(Forms::Note(bPassed ? TEXT("Forecourt bell installed. $2.50 charged to the reserve.") : TEXT("Equipment order voided with this shift.")));
	if (Night == 3 && bPassed) Rows.Add(Forms::Ink(TEXT("THIRD SHIFT SIGN-OFF   /   Your relief has signed off the trial period. The station offers you the regular night desk.")));
	if (!SaveNotice.IsEmpty()) Rows.Add(Forms::Note(SaveNotice));
	const auto Title=Forms::PaperKey(Button(TEXT("Return to title"), [Weak] { if (auto S = Weak.Pin()) S->M->Flow->ToTitle(); }));
	// G-13: the signed final night is the contract's closing sheet: the outcome and the audit on top, a new contract instead of overtime.
	const bool bEnded = bPassed && ContractEnd != EContractEnd::None && FS47MidnightStation::ContractEndingOn();
	if (bEnded)
	{
		const TArray<FString> Audit = AuditLines(FinaleMarks);
		Rows[0] = Forms::Ink(FS47MidnightStation::EndingHeadline(ContractEnd == EContractEnd::Clean, Station->PayrollPunch()));
		Rows.Insert(Forms::Note(Audit[1]), 1);
		Rows.Insert(Forms::Ink(Audit[0]), 1);
		const auto NewContract=Forms::PaperKey(Action(TEXT("Start a new contract"), [Weak] { if (auto S = Weak.Pin()) S->StartNewContract(); }));
		M->UI->Open(Forms::Form(M->UI,Forms::EForm::Timecard,TEXT("CALICHE MOTOR SERVICE  /  CONTRACT CLOSED"),
			ContractEnd == EContractEnd::Clean ? TEXT("HANDED OVER") : TEXT("DAY SHIFT TAKEN"),Col(Rows),Two(Title,NewContract),{}));
		UE_LOG(LogTemp, Display, TEXT("S47 Midnight contract closing sheet: outcome=%s marks=%d punch=%03d"),
			ContractEnd == EContractEnd::Clean ? TEXT("clean") : TEXT("taken"), FinaleMarks, Station->PayrollPunch());
	}
	else
	{
		const auto Next=Forms::PaperKey(Action(bPassed ? TEXT("Work the next shift") : TEXT("Retry this shift"), [Weak] { if (auto S = Weak.Pin()) {
			if (S->bPassed) ++S->Night;
			S->bRetriedNight = !S->bPassed;
			S->BeginNight();
		} }));
		M->UI->Open(Forms::Form(M->UI,Forms::EForm::Timecard,TEXT("CALICHE MOTOR SERVICE  /  CLOSING SHEET"),
			bPassed ? TEXT("SIGNED") : TEXT("RETRY"),Col(Rows),Two(Title,Next),{}));
	}
	UE_LOG(LogTemp, Display, TEXT("S47 Midnight closing sheet: night=%d customers=%d returned=%d work=%d missing=%d passed=%d sales=%d net=%d quota=%d fleetLoss=%d stockLoss=%d falseRefusals=%d"), Night, Counter->Completed(), Counter->EscapedAliens(), Station->WorkDone(), bCaught, bPassed, Counter->SalesCents(), NetTill(), Counter->QuotaCents(), PlateLoss, Counter->StockLossCents()+Station->AisleLossCents(), Counter->WrongRefusals());
}

// ---- G-13 contract ending (s47.caliche.ContractEnding) ----
bool FS47MidnightShift::FinalNight() const
{
	return FS47MidnightStation::ContractEndingOn() && Night == FS47MidnightStation::FinalNight;
}

FS47MidnightShift::FAuditRecord FS47MidnightShift::AuditRecord(bool bIncludeTonight) const
{
	// The signed record, and with bIncludeTonight what tonight's signature would add: shot locals and claimed faces, a look at the eyes,
	// a wrong badge signed in, staff struck on night 14, copies stopped with the pistol once the audit is announced.
	TArray<FString> Closed = ClosedAtClockIn;
	FAuditRecord Record;
	Record.Step = WatcherStep; Record.Reliefs = WrongReliefs; Record.Shots = CopiesShotAudited; Record.Struck = StaffStruck;
	if (bIncludeTonight)
	{
		for (const FString& Account : Counter->ClosedAccounts()) Closed.AddUnique(Account);
		if (CVarCopyClaimsAccount.GetValueOnGameThread() != 0)
			for (const FString& Account : Counter->AccountsClaimedByServedCopies()) Closed.AddUnique(Account);
		if (FS47MidnightStation::WatcherNights()) Record.Step = FS47MidnightStation::NextWatcherStep(Record.Step, Station->WatcherSeenTonight());
		Record.Reliefs += Station->WrongReliefAdmitted() ? 1 : 0;
		if (Night >= FS47MidnightStation::PistolCreditFromNight) Record.Shots += Counter->AliensStopped();
		Record.Struck += Station->StaffStruckTonight() ? 1 : 0;
	}
	Record.Closed = Closed.Num();
	if (!FS47MidnightStation::WatcherNights()) Record.Step = 0;
	Record.Shots = FS47MidnightStation::PistolCredit(Record.Shots);
	Record.bSet = true;
	return Record;
}

int32 FS47MidnightShift::DeskMarks(bool bIncludeTonight) const
{
	const FAuditRecord Record = AuditRecord(bIncludeTonight);
	return FS47MidnightStation::DeskMarks(Record.Closed, Record.Step, Record.Reliefs, Record.Shots, Record.Struck);
}

TArray<FString> FS47MidnightShift::AuditLines(int32 Marks) const
{
	// The audit's own parts: frozen with the final count once it is taken, the standing record before that.
	// Only what counts is listed (hunts survived change the finale, not the marks, and are not on the sheet).
	const FAuditRecord Record = FinaleMarks >= 0 && FinaleRecord.bSet ? FinaleRecord : AuditRecord(false);
	FString Parts = FString::Printf(TEXT("Accounts closed on your watch %s   /   Red points %s   /   Wrong badges signed in %s"),
		*CardTally(Record.Closed), *FS47MidnightStation::WatcherPlace(Record.Step, FS47MidnightStation::WatcherCameraOnly(Night)), *CardTally(Record.Reliefs));
	if (Record.Struck > 0) Parts += FString::Printf(TEXT("   /   Staff struck %s"), *CardTally(Record.Struck));
	Parts += FString::Printf(TEXT("   /   Copies stopped with the pistol since the notice take off %d (%d at most)"), Record.Shots, FS47MidnightStation::MaxPistolCredit);
	return {
		FString::Printf(TEXT("Handover audit: %s %s against the desk. %d or fewer hands the station over clean."),
			*CardTally(Marks), Marks == 1 ? TEXT("mark") : TEXT("marks"), FS47MidnightStation::MarksAllowed),
		Parts
	};
}

void FS47MidnightShift::OpenContractClosed()
{
	// Continue on a finished contract: its closing sheet again, then a new contract or the title. No overtime tail.
	using namespace S47Kit;
	namespace Forms=S47MidnightForms;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	const bool bClean = ContractEnd == EContractEnd::Clean;
	const TArray<FString> Audit = AuditLines(FMath::Max(0, FinaleMarks));
	TArray<FW> Rows = {
		Forms::Ink(FS47MidnightStation::EndingHeadline(bClean, Station->PayrollPunch())),
		Forms::Ink(Audit[0]),
		Forms::Note(Audit[1]),
		Forms::Note(TEXT("This timecard is closed. Start a new contract to work the night desk again."))
	};
	if (!SaveNotice.IsEmpty()) Rows.Add(Forms::Note(SaveNotice));
	const auto Title=Forms::PaperKey(Button(TEXT("Return to title"), [Weak] { if (auto S = Weak.Pin()) S->M->Flow->ToTitle(); }));
	const auto NewContract=Forms::PaperKey(Action(TEXT("Start a new contract"), [Weak] { if (auto S = Weak.Pin()) S->StartNewContract(); }));
	M->UI->Open(Forms::Form(M->UI,Forms::EForm::Timecard,TEXT("CALICHE MOTOR SERVICE  /  CONTRACT CLOSED"),
		bClean ? TEXT("HANDED OVER") : TEXT("DAY SHIFT TAKEN"),Col(Rows),Two(Title,NewContract),{}));
	UE_LOG(LogTemp, Display, TEXT("S47 Midnight: closed contract card opened outcome=%s marks=%d night=%d"), bClean ? TEXT("clean") : TEXT("taken"), FinaleMarks, Night);
}

void FS47MidnightShift::StartNewContract()
{
	// A fresh card: new seed, night 1, nothing carried from the finished contract.
	Seed = FMath::Rand();
	Night = 1;
	HuntsSurvived = 0;
	ClosedAtClockIn.Reset();
	OpeningFloat = 300;
	bOwnAlarm = false;
	ShopUpgrades = SignedShopUpgrades = ShopUpgradeDebit = 0;
	CountyReply = ES47CountyReply::Unanswered;
	SignedTokens = SignedPins = 0;
	Poster->Signed = FS47PosterPrint();
	SignedPayroll.Reset();
	SignedStock = FS47MidnightStockTake();
	DeathNotices.Reset();
	WatcherStep = 0;
	HealthCapAtClockIn = 100;
	Attempt = 0;
	WrongReliefs = CopiesShot = 0;
	CopiesShotAudited = StaffStruck = 0;
	ClaimedFaces.Reset();
	FS47MidnightRestless::Signed() = FS47RestlessCard(); // S5 Restless
	S47MidnightOdd::Signed() = S47MidnightOdd::FCard(); // S3 Odd: a new contract, nobody seen yet, no pin
	S47MidnightBinPile::Signed() = S47MidnightBinPile::FCard(); // BINPILE: a new contract, an empty bin
	S47MidnightLocals40::Remembered().Reset(); // LOCALS40: a new contract, nobody turned away yet
	bRetriedNight = false;
	ContractEnd = EContractEnd::None;
	FinaleMarks = -1;
	FinaleRecord = FAuditRecord();
	SaveNotice.Reset();
	if (bCanWrite && !WriteProgress(Night)) SaveNotice = TEXT("Timecard could not be saved on this device.");
	UE_LOG(LogTemp, Display, TEXT("S47 Midnight: new contract seed=%d night=%d"), Seed, Night);
	BeginNight();
}

void FS47MidnightShift::FScoreDeck::Clear()
{
	if(Source) { Source->Stop(); Source->Disconnect(); }
	if(Gain) Gain->Disconnect();
	Source.Reset();
	Gain.Reset();
}

void FS47MidnightShift::StepCloserLook(double Dt)
{
	// s47.caliche.CloserLook: right mouse is free in the shift (the pistol fires on the left button and trigger), so the lens
	// only steps aside for the pistol held up, any paper or panel, the card held up and a clerk who is down.
	const bool bLive=Stage!=EStage::Off && Stage!=EStage::Report;
	const bool bAllowed=S47MidnightCloserLook::Allowed(S47MidnightCloserLook::On(),M->Player && M->Player->IsActive(),bLive,
		M->UI && M->UI->Modal(),Station && Station->Armed(),FuelCard && FuelCard->Examining(),
		Station && (Station->CrewUnable(0) || Station->WasCaught()));
	// With the switch off and the lens at rest nothing is touched (d316).
	if(!S47MidnightCloserLook::On() && M->ZoomK<=0.) return;
	S47MidnightCloserLook::Step(M,Dt,bAllowed);
}

void FS47MidnightShift::StepScore(bool bDucked)
{
	auto* Audio=M->Audio.Get();
	if(!Audio || !Audio->Ctx || !Audio->Music) return;
	const double Now=Audio->Ctx->CurrentTime();
	if(FadingDeck.Source && Now>=FadeEnds) FadingDeck.Clear();

	static constexpr EScoreCue Calm[]={EScoreCue::LastSale,EScoreCue::OpenAllNight,EScoreCue::CountyLine};
	static constexpr const TCHAR* Files[]={TEXT(""),TEXT("last_sale"),TEXT("open_all_night"),TEXT("county_line"),
		TEXT("dead_circuit"),TEXT("something_in_the_lot")};
	const bool bActive=Stage!=EStage::Off && Stage!=EStage::Timecard && Stage!=EStage::Report;
	const bool bHunt=bActive && (Stage==EStage::Hunt || Station->TeamHunt());
	const bool bTension=bActive && (Stage==EStage::Prepare || Station->ShopPowerOut());
	if(PlayingCue==Calm[CalmTrack] && MusicDeck.Source && MusicDeck.Source->Paused() && bActive && !bHunt && !bTension)
		CalmTrack=(CalmTrack+1)%UE_ARRAY_COUNT(Calm);
	const EScoreCue Wanted=!bActive?EScoreCue::Silence:bHunt?EScoreCue::SomethingInTheLot:bTension?EScoreCue::DeadCircuit:Calm[CalmTrack];
	const double Level=(bHunt?.32:bTension?.26:.25)*(bDucked || bTalking || Station->DriverReplyLeft()>0. ? .42 : 1.);
	if(Wanted==PlayingCue)
	{
		if(MusicDeck.Source && (bHunt || bTension) && MusicDeck.Source->Paused()) MusicDeck.Source->Play();
		if(MusicDeck.Gain && MusicGain!=Level)
		{
			MusicDeck.Gain->Gain.SetTargetAtTime(Level,Now,Level<MusicGain?.18:.58);
			MusicGain=Level;
		}
		return;
	}

	PlayingCue=Wanted;
	const double Fade=bHunt?.45:1.25;
	FadingDeck.Clear();
	FadingDeck=MoveTemp(MusicDeck);
	if(FadingDeck.Gain)
	{
		FadeEnds=Now+Fade;
		FadingDeck.Gain->Gain.CancelAndHoldAtTime(Now).LinearRampToValueAtTime(0.,FadeEnds);
	}
	if(Wanted==EScoreCue::Silence) return;
	const TCHAR* Name=Files[uint8(Wanted)];
	MusicDeck.Source=FS47MediaSource::Open(Audio->Ctx.ToSharedRef(), FString::Printf(TEXT("music/caliche_%s.ogg"),Name));
	if(!MusicDeck.Source) return;
	MusicDeck.Gain=Audio->Ctx->CreateGain();
	const double Start=Audio->Ctx->CurrentTime();
	MusicGain=Level;
	MusicDeck.Gain->Gain.SetValueAtTime(0.,Start).LinearRampToValueAtTime(Level,Start+Fade);
	MusicDeck.Source->Connect(MusicDeck.Gain);
	MusicDeck.Gain->Connect(Audio->Music);
	if(!MusicDeck.Source->Play()) { MusicDeck.Clear(); return; }
	UE_LOG(LogTemp,Display,TEXT("S47 Midnight score: %s (%.1f s)"),Name,MusicDeck.Source->Duration());
}

void FS47MidnightShift::Step(double Dt)
{
	if (Stage == EStage::Off) return;
	// Passive telemetry for the physical controller route in an isolated test profile.
	static const bool TraceWalk=FParse::Param(FCommandLine::Get(),TEXT("S47WestWalkLog"));
	if(TraceWalk && M->Player)
	{
		static double LastSample=0.;
		const double Now=FPlatformTime::Seconds();
		if(Now-LastSample>=.10)
		{
			LastSample=Now;
			const auto* W=M->Player.Get();
			UE_LOG(LogTemp,Display,TEXT("S47 west walk: x=%.3f z=%.3f yaw=%.4f pitch=%.4f doors=%d"),
				W->Pos.X,W->Pos.Z,W->Yaw,W->Pitch,Station->WashroomDoors());
		}
	}
	if(CountyCaption && !CountyCaption->GetVisibility().IsVisible()) RemoveCountyCaption();
	if(bCountyFloor) { Station->StepCountyFloor(Dt); FuelCard->Step(Dt); return; }
	Station->StepDriverSpeech(Dt);
	Pests->Step(Dt,Stage==EStage::BetweenVisits && Counter->Completed()>=2 && !Station->ShopPowerOut(),M->UI->Modal());
	Poster->Step(!M->UI->Modal() && Stage!=EStage::Hunt && Stage!=EStage::Prepare && Stage!=EStage::Report);
	if (M->UI->Modal() && !(Stage==EStage::Hunt && Station->TeamHunt()))
	{
		if (bTalking && Stage == EStage::Serving) Station->Step(Dt, true);
		else Station->Paused(); // S1 TrueForm + S2 GORE (D319): tubes on, no red edge or spatter over a paper
		return;
	}
	if (Stage != EStage::Report && M->Player && !Station->WasCaught()) // TAKE-FX: the taking's hold is not walking away
	{
		FVector Stand, Aim;
		FS47MidnightStation::Anchor(TEXT("Counter"), Stand, Aim);
		const FVector Delta = M->Player->Pos - Stand;
		const bool Outside = FVector2D(Delta.X, Delta.Z).SizeSquared() > FMath::Square(45.);
		AwaySeconds = Outside ? AwaySeconds + Dt : 0.;
		if (AwaySeconds >= 12.) { bAbandoned = true; Finish(false); return; }
	}
	const bool bArriving = Stage==EStage::Serving && !Station->AtCounter();
	if (Stage != EStage::Report) Station->Step(Dt);
	else Station->Paused(); // S1 TrueForm + S2 GORE (D319): the closing sheet clean
	// S5 Restless: a local kept waiting past the limit walks out; the visit closes as a lost sale, never a refusal.
	if (Stage == EStage::Serving && Station->RestlessWalkoutDue() && Counter->MarkWalkOut()) ResolveVisit(ES47MidnightAction::Refuse);
	// S3 Odd: the next local to reach the till after the shot out back walks out; a lost sale, never a refusal. Only on arrival: the
	// visitor already at the till when the shot fell is not it, and a copy does not care but leaves the spook for the next local.
	if (Stage == EStage::Serving && bArriving && Station->OddWalkoutDue()) { const bool bLeft = Counter->MarkWalkOut(); Station->OddWalkout(bLeft); if (bLeft) ResolveVisit(ES47MidnightAction::Refuse); }
	if (Stage == EStage::Serving && Station->AtCounter())
	{
		Station->ShowBasket(*Counter);
		FuelCard->Present(*Counter);
		FuelCard->Step(Dt);
		if (bArriving)
		{
			const FString Extra=Counter->ExtraFromDisplay();
			if (!Extra.IsEmpty()) SpokenLine=Counter->CustomerName()+TEXT("   ")+Extra;
		}
		if (!bGreeted && Station->DriverWithinGreetingRange())
		{
			bGreeted=true;
			M->UI->Toast(SpokenLine,4.5f);
			SpeakCurrentLine();
		}
		if (Counter->HasCustomer() && !bTalking && !bInspectReacted && FS47MidnightStation::UvTellsOn() && Station->VisitorFaceInFocus())
		{
			const bool bUv = M && M->Night && M->Night->Flashlight && M->Night->Flashlight->IsUvLit();
			const bool bZoom = M && M->ZoomK >= S47MidnightCloserLook::ReadK;
			InspectSeconds = (bUv || bZoom) ? InspectSeconds + Dt : FMath::Max(0., InspectSeconds - Dt * 0.5);
			if (InspectSeconds >= 1.2)
			{
				bInspectReacted = true;
				const bool bCopy = Counter->CurrentIsCopy();
				M->UI->Toast(bCopy
					? (bUv ? TEXT("UV beam catches an oily green sheen along their collar that vanishes in tube light.") : TEXT("Up close, they forget to blink until you shift your weight."))
					: (bUv ? TEXT("Customer squints at the purple torch: 'Checking my pores for fallout, or just my card?'") : TEXT("Customer: 'You reading my license or counting my fillings?'")),
					3.5f);
			}
		}
	}
	if ((Stage == EStage::BetweenVisits && !Station->ShopPowerOut() && !Pests->OccupiesQueue() && !Station->TurnHoldsQueue() && !Station->OddHoldsQueue()) // S1 TrueForm: the queue waits for the form to leave; S3 Odd: and for the small one at the till
		|| (Stage == EStage::Prepare && !Station->OddHoldsHunt())) // S3 Odd: the hunt's warning holds while the singer is here
	{
		Remaining -= Dt;
		if (Stage == EStage::Prepare && Remaining > 0.) Station->StepPrepareTension(Remaining);
		if (Remaining <= 0.)
		{
			if (Stage == EStage::BetweenVisits) NextVisit(); else BeginHunt();
		}
	}
	else if (Stage == EStage::Dispatch)
	{
		Remaining -= Dt;
		if (Remaining <= 0.) { Remaining = 9.; Station->RingDispatchPhone(.45f); }
	}
	else if (Stage == EStage::Pump && Station->PumpVisitDone())
	{
		bFuelPaid = true;
		M->UI->Toast(TEXT("CARBON COPY   ") + FuelTicket());
		SetStage(EStage::BetweenVisits, 24 * 60 + 2);
		Remaining = 4.;
	}
	else if (Stage == EStage::Hunt)
	{
		// TAKE-FX (s47.caliche.TakeFx): a taking in the back runs to its white before the closing sheet (at most 5.1 s; 0: at once, as before)
		if (Station->WasCaught()) { if (!Station->TakeFxHolds()) Finish(true); }
		else if (!Station->HuntActive()) SetStage(EStage::Close, 6 * 60);
	}
	const FString Goal = Objective();
	if (Goal != LastObjective) { M->UI->Objective(Goal); LastObjective = Goal; }
}

FString FS47MidnightShift::Objective() const
{
	if (AwaySeconds > 0. && Stage != EStage::Report)
		return FString::Printf(TEXT("Return to the forecourt. Shift will be marked abandoned in %d s."), FMath::CeilToInt32(12. - AwaySeconds));
	if (const FString Staff = FS47MidnightStaffRoom::Objective(Stage == EStage::Timecard, Stage == EStage::Close); !Staff.IsEmpty()) return Staff; // STAFF ROOM
	switch (Stage)
	{
		case EStage::Timecard: return TEXT("Clock in at the counter.");
		case EStage::BetweenVisits:
			if (Pests->OccupiesQueue()) return Pests->Objective();
			return Station->ShopPowerOut()
			? TEXT("Follow the red lights to the breaker in the workshop.")
			: Station->WorkHint();
		case EStage::Serving:
			if (!Station->AtCounter()) return TEXT("Customer arriving // ") + Station->WorkHint();
			if (Night == 1 && Counter->Completed() == 0) return Counter->FirstCustomerHint(bViewedRecord);
			if (Counter->DinerVisitor() && Counter->DinerClaimHeard() && !Counter->HasDinerEdition())
				return TEXT("The driver mentioned the Mesa grill. An evening edition hangs beside the shift board.");
			return TEXT("Customer at the till. Compare their card with the computer beside the register.");
		case EStage::Pump: return TEXT("Note the plate before the driver leaves. Verify the fleet charge at the terminal by clock-out. Held charges cost $1.50.");
		case EStage::Dispatch: return TEXT("Answer the phone on the counter.");
		case EStage::Prepare: return FString::Printf(TEXT("Secure the doors. The portable alarm on the counter fits either entrance pad. %d s until contact."), FMath::Max(0, FMath::CeilToInt32(Remaining)));
		case EStage::Hunt: return (FS47MidnightStation::GazeHunt(Night,HuntsSurvived) || (FinalNight() && HuntsSurvived>=2))
			? TEXT("The clicks stop when you look at it. The service-bay bell rings at the till.")
			: TEXT("Someone is back. Take cover behind the parts cabinets or draw it to the shop bell.");
		case EStage::Close: return TEXT("Finish any shop work, then take your closing sheet to the day driver at the road-side pump.");
		case EStage::Report: return TEXT("Read the closing sheet.");
		default: return FString();
	}
}

FString FS47MidnightShift::UpdateFocus()
{
	UPrimitiveComponent* Target=nullptr;
	FString Label=Prompt(&Target);
	#if !UE_BUILD_SHIPPING
	if (bSuppressFocusForTest) Target=nullptr;
#endif
	Station->FocusOn(M->UI->Modal() ? nullptr : Target);
	return Label;
}
void FS47MidnightShift::ClearFocus() { Station->FocusOn(nullptr); }

FString FS47MidnightShift::Prompt(UPrimitiveComponent** Target) const
{
	if (Target) *Target=nullptr;
	const FS47MidnightStation::FUseTrace UseTrace; // EASY-USE
	if (Stage == EStage::Off) return {};
	FS47MidnightStaffRoom::SetHandsBusy(Poster->HoldingPrint() || Pests->Carrying()); // STAFF ROOM: no hiding in the locker with a print or a carrier
	const FString Aid=Station->CrewPrompt(bCountyFloor ? 1 : 0);
	if(!Aid.IsEmpty()) return Aid;
	if(bCountyFloor) return M->CountyLink->FloorPrompt(Target);
	if (Stage == EStage::Report) return TEXT("Read closing sheet");
	if (CountySupplySalesOpen() && !Poster->HoldingPrint() && !Pests->Carrying() && Station->HandsFreeForCarrier())
		if (auto* Pack=Station->CountySupplyInReach())
		{
			if (Target) *Target=Pack;
			const auto& Item=S47Products::Get(Station->CountySupplyWaiting());
			return FString::Printf(TEXT("Pay and collect %s / %s"),Item.Name,*Money(Item.Cents));
		}
	const FString Paper=Station->PaperPrompt(!Poster->HoldingPrint() && !Pests->Carrying() && !Station->CarryingBody(),Target); // PLAY-1208: not with a body
	if(!Paper.IsEmpty()) return Paper;
	if (Pests->OccupiesQueue())
	{
		const FString AnimalTarget=Pests->Prompt(Station->HandsFreeForCarrier() && !Poster->HoldingPrint());
		if (!AnimalTarget.IsEmpty() || Pests->Carrying()) return AnimalTarget;
	}
	if (Stage!=EStage::Hunt && Stage!=EStage::Prepare) { const FString Sign=Poster->Prompt(); if(!Sign.IsEmpty()) return Sign; }
	if (Stage == EStage::Close && Station->MorningRideInReach() && FS47MidnightStaffRoom::HoldsRide()) return TEXT("Punch out at the staff-room clock first"); // STAFF ROOM
	if (Stage == EStage::Close && Station->MorningRideInReach())
		return Station->WheelTurning() ? TEXT("Wait for the prize wheel to stop") : TEXT("Hand over closing sheet and ride home");
	if (Stage != EStage::Hunt && Stage != EStage::Prepare)
	{
		const FString Club = Station->ClubPrompt();
		if (!Club.IsEmpty()) return Club;
	}
	if ((Stage==EStage::Serving || Stage==EStage::BetweenVisits || Stage==EStage::Dispatch) && Station->PayrollInReach(Target)) return TEXT("Ask the other clerk about the drawer slip");
	if (Stage != EStage::Prepare && Stage != EStage::Hunt && Night == 2 && Station->DinerEditionInReach()) return TEXT("Read the Caliche Record evening edition");
	if (Stage != EStage::Prepare && Stage != EStage::Hunt && Station->NoticeBoardInReach()) return TEXT("Read shift notices");
	if (Stage == EStage::Serving && Station->CardReaderInReach())
	{
		if (Target) *Target=Station->ReaderMesh();
		return Counter->PaperPermit() ? TEXT("Inspect temporary county permit") : TEXT("Inspect driver's fuel card");
	}
	if (Stage != EStage::Hunt && Station->ReliefInReach())
	{
		if(Night==13 && CountyReply!=ES47CountyReply::Unanswered)
			return CountyReply==ES47CountyReply::Pickup ? TEXT("Check the county pickup order") : TEXT("Speak quietly to Elena");
		return TEXT("Check the relief worker's badge");
	}
	if (Station->HasSidearm() && Station->SidearmInReach()) return TEXT("Return station pistol to tray");
	if (Station->SidearmInReach()) return Counter->Completed() || Night > 1 ? TEXT("Take station pistol") : TEXT("Station pistol sealed until the first ticket closes");
	if(Stage==EStage::Dispatch && Station->DispatchPhoneInReach())
	{
		if(Target) *Target=Station->DispatchPhoneMesh();
		return TEXT("Answer dispatch on the phone");
	}
	if (Stage != EStage::Prepare && Stage != EStage::Hunt && Station->TerminalInReach())
		return Station->ShopPowerOut() ? TEXT("County terminal / no power") : TEXT("Use county records terminal");
	if (Stage == EStage::Serving)
	{
		const int32 Slot=Station->ProductSlotInReach();
		if (Slot!=INDEX_NONE)
		{
			if (Target) *Target=Station->ProductMesh(Slot);
			return TEXT("Scan and bag ") + Counter->ProductNameAtSlot(Slot);
		}
		if (Station->RegisterInReach()) return (Counter->NextProduct()==ES47Product::None ? TEXT("Ring up sale   ") : TEXT("Open cash register   ")) + Counter->RegisterDisplay();
		if (Station->DriverInReach())
		{
			if (Target) *Target=Station->DriverMesh();
			return TEXT("Talk to driver");
		}
	}
	// STAFF ROOM: the card is in the rack by the time clock; it punches in and out there, and not at the counter.
	if (FS47MidnightStaffRoom* Room = FS47MidnightStaffRoom::Current())
	{
		if (Room->ClockInReach() && Stage == EStage::Timecard) return TEXT("Punch in at the time clock");
		if (Room->ClockInReach() && Stage == EStage::Close && FS47MidnightStaffRoom::HoldsRide()) return TEXT("Punch out at the time clock");
		if (Stage == EStage::Timecard) return Station->Prompt();
	}
	if (Station->CounterInReach())
	{
		switch (Stage)
		{
			case EStage::Timecard: return TEXT("Read timecard");
			case EStage::Close: return TEXT("Check till before relief");
			default: break;
		}
	}
	return Station->Prompt();
}

bool FS47MidnightShift::SelectBelt(bool bDraw)
{
	if(bCountyFloor || Station->CrewUnable(0) || Station->WasCaught()) return false; // TAKE-FX: nothing in the hands while it takes you
	if(Stage==EStage::Off || Stage==EStage::Report || M->UI->Modal()) return false;
	if(bDraw && (Poster->HoldingPrint() || Pests->Carrying()))
	{
		M->UI->Toast(TEXT("Set down what you are carrying first."));
		return true;
	}
	return Station->SelectBelt(bDraw);
}

bool FS47MidnightShift::Reload()
{
	if(bCountyFloor || Station->CrewUnable(0) || Station->WasCaught()) return false; // TAKE-FX
	return Stage != EStage::Off && Stage != EStage::Report && !M->UI->Modal() && Station->StartReload();
}

bool FS47MidnightShift::ToggleUvFilter()
{
	if (bCountyFloor || Station->CrewUnable(0) || Station->WasCaught()) return false;
	if (Stage == EStage::Off || Stage == EStage::Report || M->UI->Modal()) return false;
	if (!M || !M->Night || !M->Night->Flashlight || !FS47Flashlight::UvFilterEnabled()) return false;
	if (!M->Night->Flashlight->ToggleUvFilter()) return false;
	if (M->Audio) M->Audio->Sfx(TEXT("click"), FS47Sound{.Gain=.55f});
	M->UI->Toast(M->Night->Flashlight->bUvFilter ? TEXT("UV filter snapped over the lens (365 nm).") : TEXT("UV filter flipped off."), 2.2f);
	return true;
}

bool FS47MidnightShift::Fire()
{
	if(bCountyFloor || Station->CrewUnable(0) || Station->WasCaught()) return false; // TAKE-FX
	if (Stage == EStage::Off || Stage == EStage::Report || M->UI->Modal()) return false;
	if(Station->TossPaper()) return true;
	if(!Station->Armed()) return false;
	if (Station->FireSidearm() && Stage == EStage::Serving)
		ResolveVisit(ES47MidnightAction::Shoot);
	return true;
}

void FS47MidnightShift::OpenStockSheet(int32 Row)
{
	using namespace S47Kit;
	namespace Forms=S47MidnightForms;
	if (Row!=Station->StockBinInReach() || Row==INDEX_NONE) return;
	const TWeakPtr<FS47MidnightShift> Weak=AsShared();
	TArray<FW> Choices;
	for (int32 N=0;N<=FS47MidnightRetail::BinCapacity;++N)
	{
		Choices.Add(Forms::PaperKey(Button(FString::Printf(TEXT("Count %d"),N),[Weak,Row,N]{
			if (auto S=Weak.Pin()) { S->Station->SignStockCount(Row,N); S->OpenStockSheet(Row); }
		})));
	}
	const auto Controls=Col({
		Forms::Note(TEXT("BACKROOM  /  STOCK SHEET")), Forms::Ink(Station->StockBinName(Row)),
		Forms::Note(TEXT("Count the packs you see.")),
		Two(Choices[0],Choices[1]), Two(Choices[2],Choices[3]), Two(Choices[4],Choices[5]),
		Forms::Note(Station->StockCountStatus(Row)),
		Forms::PaperKey(Button(TEXT("Pick one pack for the shop"),[Weak,Row]{
			if (auto S=Weak.Pin(); S && S->Station->LiftStock(Row)) { S->M->UI->Close(); S->M->UI->Toast(S->Station->WorkHint()); }
		},Station->CanLiftStock(Row),Station->CanLiftStock(Row),TEXT("Sign a matching count."))),
		Forms::PaperKey(Button(TEXT("Put the sheet down"),[Weak]{if(auto S=Weak.Pin()) S->M->UI->Close();}))
	},4.f);
	const auto Panel=SNew(SOverlay)
		+SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(16)
		[SNew(SBox).WidthOverride(365.f)[SNew(SBorder).Padding(10.f).BorderImage(S47Game::Box(S47Game::C(0xe4ddc5),S47Game::C(0x58523f),4.f))[Controls]]];
	M->UI->Open(ModalContent(M->UI,Panel));
}
FString FS47MidnightShift::UseGateId() const
{
	// EASY-USE: empty hands and a load each have their own gate id, so setting down right after lifting is not swallowed; the id
	// changes only once the debounce window since the last press has passed (a doubled press keeps the id it began with)
	FString Want=FS47MidnightBackrooms::EasyUse() && Station && Station->HeldItemLabel()!=TEXT("HANDS") ? FString(TEXT("midnight:station:held")) : FString(TEXT("midnight:station"));
	const double Now=FPlatformTime::Seconds();
	if(!LastGateId.IsEmpty() && Want!=LastGateId && Now-LastGateAt<S47Keys::UseDebounce()) Want=LastGateId;
	LastGateId=Want; LastGateAt=Now;
	return Want;
}
void FS47MidnightShift::Use()
{
	if (Stage == EStage::Off || M->UI->Modal()) return;
	const FS47MidnightStation::FUseTrace UseTrace; // EASY-USE
	FS47MidnightStaffRoom::SetHandsBusy(Poster->HoldingPrint() || Pests->Carrying()); // STAFF ROOM
	if(!Station->CrewPrompt(bCountyFloor ? 1 : 0).IsEmpty()) return;
	if(bCountyFloor) { M->CountyLink->FloorUse(); return; }
	if (Stage == EStage::Report) { OpenReport(); return; }
	if (Station->WasCaught()) return; // TAKE-FX: no papers or work while the taking runs to its white
	if (CountySupplySalesOpen() && !Poster->HoldingPrint() && !Pests->Carrying() && Station->HandsFreeForCarrier() && Station->CountySupplyInReach())
	{
		const auto& Item=S47Products::Get(Station->CountySupplyWaiting());
		if (BuyingCash()<Item.Cents) { M->UI->Toast(TEXT("Insufficient shop funds. The parcel is still reserved.")); return; }
		if (Station->CollectCountySupply()!=ES47Product::None)
		{
			CountySupplyDebit+=Item.Cents;
			CountySupplyReceipts.Add(FString::Printf(TEXT("%s   /   %s paid"),Item.Name,*Money(Item.Cents)));
			Station->SaleSound();
			M->UI->Toast(CountySupplyReceipts.Last());
		}
		return;
	}
	if(Station->UsePaper(!Poster->HoldingPrint() && !Pests->Carrying() && !Station->CarryingBody())) return; // PLAY-1208
	if (Pests->OccupiesQueue())
	{
		const bool WasCarrying=Pests->Carrying();
		if (Pests->Use(Station->HandsFreeForCarrier() && !Poster->HoldingPrint()))
		{
			if (!WasCarrying && Pests->Carrying()) Station->OpenAnimalTransferDoor();
			return;
		}
	}
	if (Stage!=EStage::Hunt && Stage!=EStage::Prepare && Poster->Use()) return;
	if (Stage == EStage::Close && Station->MorningRideInReach() && FS47MidnightStaffRoom::HoldsRide()) { M->UI->Toast(TEXT("The day driver taps his watch. Your card is still punched in up in the staff room.")); return; } // STAFF ROOM
	if (Stage == EStage::Close && Station->MorningRideInReach()) { if (!Station->WheelTurning()) Finish(false); return; }
	if (Stage != EStage::Hunt && Stage != EStage::Prepare && !Station->ClubPrompt().IsEmpty()) { Station->UseServiceClub(); return; }
	if ((Stage==EStage::Serving || Stage==EStage::BetweenVisits || Stage==EStage::Dispatch) && Station->PayrollInReach()) { OpenPayrollClaim(); return; }
	if (Stage != EStage::Prepare && Stage != EStage::Hunt && Night == 2 && Station->DinerEditionInReach()) { OpenDinerEdition(); return; }
	if (Stage != EStage::Prepare && Stage != EStage::Hunt && Station->NoticeBoardInReach()) { OpenNoticeBoard(); return; }
	if (Stage == EStage::Serving && Station->CardReaderInReach()) { OpenCardReader(); return; }
	if (Stage != EStage::Hunt && Station->ReliefInReach()) { OpenRelief(); return; }
	if (Station->SidearmInReach())
	{
		if (Station->HasSidearm()) Station->ReturnSidearm();
		else if (Counter->Completed() || Night > 1) Station->TakeSidearm();
		else M->UI->Toast(TEXT("The first customer's receipt releases the station pistol."));
		return;
	}
	if(Stage==EStage::Dispatch && Station->DispatchPhoneInReach()) { OpenDispatch(); return; }
	if (Stage != EStage::Prepare && Stage != EStage::Hunt && Station->TerminalInReach()) { OpenTerminal(); return; }
	if (Stage == EStage::Serving)
	{
		const int32 Slot=Station->ProductSlotInReach();
		if (Slot!=INDEX_NONE) { ResolveVisit(ES47MidnightAction::Scan, true, Slot); return; }
		if (Station->RegisterInReach())
		{
			if (Counter->NextProduct()==ES47Product::None) ResolveVisit(ES47MidnightAction::Serve,true);
			else OpenCashRegister();
			return;
		}
		if (Station->DriverInReach()) { OpenLedger(); return; }
	}
	// STAFF ROOM: the time clock (see Prompt)
	if (FS47MidnightStaffRoom* Room = FS47MidnightStaffRoom::Current())
	{
		if (Room->ClockInReach() && Stage == EStage::Timecard) { OpenTimecard(); return; }
		if (Room->ClockInReach() && Stage == EStage::Close && FS47MidnightStaffRoom::HoldsRide()) { Room->PunchOut(); return; }
		if (Stage == EStage::Timecard) { Station->Use(); return; }
	}
	if (Station->CounterInReach())
	{
		switch (Stage)
		{
			case EStage::Timecard: OpenTimecard(); return;
			case EStage::Close: M->UI->Toast(FString::Printf(TEXT("Till %s / target %s. The day driver is waiting at the road-side pump."), *Money(NetTill()), *Money(Counter->QuotaCents()))); return;
			default: break;
		}
	}
	const int32 Bin=Station->StockBinInReach();
	if (Bin!=INDEX_NONE) { OpenStockSheet(Bin); return; }
	Station->Use();
}

void FS47MidnightShift::Stop()
{
	if (Stage == EStage::Off) return;
	Stage = EStage::Off;
	MusicDeck.Clear();
	FadingDeck.Clear();
	if (TillOverlay && GEngine && GEngine->GameViewport)
		GEngine->GameViewport->RemoveViewportWidgetContent(TillOverlay.ToSharedRef());
	TillOverlay.Reset();
	RemoveCountyCaption();
	FuelCard->Clear();
	Poster->Stop();
	Pests->Stop();
	if(M->CountyLink) M->CountyLink->Stop();
	EndConversation();
	Station->Stop();
	if (M && M->Night && M->Night->Flashlight)
	{
		M->Night->Flashlight->bHave = false;
		M->Night->Flashlight->bOn = false;
		M->Night->Flashlight->bUvFilter = false;
	}
	S47MidnightCloserLook::Reset(M); // s47.caliche.CloserLook: no narrow view carried out of the shift
	if (M->UI)
	{
		M->UI->Objective(TEXT(""));
		M->UI->Prompt(TEXT(""));
		M->UI->ClearToasts();
	}
}
