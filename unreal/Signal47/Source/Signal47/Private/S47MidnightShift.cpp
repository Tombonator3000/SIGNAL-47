#include "S47MidnightShift.h"

#include "S47Audio.h"
#include "S47Flow.h"
#include "S47Image.h"
#include "S47GameStyle.h"
#include "Widgets/Layout/SBox.h"
#include "S47Json.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47MidnightCounter.h"
#include "S47MidnightStation.h"
#include "S47Saves.h"
#include "S47Story.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Widgets/Input/SEditableTextBox.h"

namespace
{
	constexpr int32 Visits = FS47MidnightCounter::CustomersPerShift;
	constexpr double WarningSeconds = 60.;
	constexpr int32 WorkPay = 100;
	struct FFleetRecord { const TCHAR* Plate; const TCHAR* Vehicle; const TCHAR* Status; bool Authorized; };
	const FFleetRecord Fleet[] = {
		{TEXT("NMJ 403"), TEXT("Sedan / county roads office"), TEXT("AUTHORIZED / open fuel account"), true},
		{TEXT("KLV 816"), TEXT("Sedan / survey crew"), TEXT("AUTHORIZED / open fuel account"), true},
		{TEXT("BSR 271"), TEXT("Sedan / state motor pool"), TEXT("HOLD / fuel account suspended"), false},
		{TEXT("TRC 552"), TEXT("Pickup / irrigation crew"), TEXT("HOLD / pickup account only; compare body style"), false}
	};
	FString Money(int32 Cents) { const int32 Amount = FMath::Abs(Cents); return FString::Printf(TEXT("%s$%d.%02d"), Cents < 0 ? TEXT("-") : TEXT(""), Amount / 100, Amount % 100); }

	bool ReadCard(const FString& Path, int32& Seed, int32& Night, int32& Hunts, int32& FloatCents, bool& Alarm, TArray<FString>& ClosedAccounts)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path)) return false;
		const auto Card = S47J::Read(Text);
		if (S47J::Int(Card, TEXT("format")) != 1 || !S47J::Has(Card, TEXT("seed"))) return false;
		const int32 ReadNight = S47J::Int(Card, TEXT("night"));
		if (ReadNight < 1 || ReadNight > 1000000) return false;
		Seed = S47J::Int(Card, TEXT("seed"));
		Night = ReadNight;
		ClosedAccounts = S47J::Strs(Card, TEXT("closedAccounts"));
		Hunts = FMath::Clamp(S47J::Int(Card, TEXT("huntsSurvived")), 0, 1000000);
		Alarm = S47J::Bool(Card, TEXT("forecourtAlarm"));
		FloatCents = FMath::Clamp(S47J::Int(Card, TEXT("floatCents"), 300), 0, 1000000);
		return true;
	}
}

FS47MidnightShift::FS47MidnightShift(US47Main* Main) : M(Main),
	Counter(MakeUnique<FS47MidnightCounter>()), Station(MakeUnique<FS47MidnightStation>(Main)) {}
FS47MidnightShift::~FS47MidnightShift() = default;

FString FS47MidnightShift::ProfileFile() const { return M->Flow->Saves.Dir / TEXT("caliche-night-shift.json"); }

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
	return S47Saves::WriteAtomic(ProfileFile(), S47J::Write(Card));
}

void FS47MidnightShift::SetStage(EStage Next, int32 Minute)
{
	Stage = Next;
	if (M->Story) M->Story->SetClock((Minute % 1440) * 60.);
}

void FS47MidnightShift::Begin()
{
	const FString Path = ProfileFile();
	if (!ReadCard(Path, Seed, Night, HuntsSurvived, OpeningFloat, bOwnAlarm, ClosedAtClockIn))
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

void FS47MidnightShift::BeginNight()
{
	M->UI->Close(true);
	if (Stage != EStage::Off) Station->Stop();
	Counter->Start(Seed, Night, ClosedAtClockIn);
	bAbandoned = bCaught = bPassed = bDispatched = bFuelPaid = false;
	AwaySeconds = 0.;
	FRandomStream Slips(HashCombineFast(GetTypeHash(Seed), GetTypeHash(Night)));
	PumpNumber = Slips.RandRange(1, 2);
	Gallons = Slips.RandRange(5, 17);
	bClaimMatches = Slips.RandRange(0, 1) == 1;
	DispatchLoss = 0;
	FleetIndex = Slips.RandRange(0, UE_ARRAY_COUNT(Fleet)-1);
	bFleetOpened = bFleetPosted = bFleetApproved = false;
	PlateLoss = 0;
	TerminalAccount = INDEX_NONE; bSearchResults = false;
	TerminalQuery.Reset(); TerminalReply.Reset();
	bOrdered = bBoughtAlarm = false;
	Reviews.Reset();
	LastObjective.Empty();
	Station->Start();
	Station->StartShiftEvents(Seed,Night);
	if (bOwnAlarm) Station->FitForecourtAlarm();
	SetStage(EStage::Timecard, 22 * 60);
	OpenTimecard();
}

void FS47MidnightShift::OpenTimecard()
{
	using namespace S47Kit;
	TArray<FW> Rows = {
		Text(FString::Printf(TEXT("10 PM to 6 AM   /   Shift %d   /   Till target %s"), Night, *Money(Counter->QuotaCents()))),
		Text(TEXT("The door chime means someone is coming to the till. Read their card at the till. Use the computer beside it to scan the card or look up a name. Compare the county file with the driver's answers before you ring up their items. Take payment or refuse service.")),
		Text(TEXT("Dispatch has had reports of people using someone else's face. If anyone comes back after closing, check the front door and service bay. Find the parts cabinets along the west wall of the service bay before closing.")),
		Small(TEXT("The station pistol is on the steel tray left of the till. It is released after the first customer. A shooting involving a local costs the shift $15.")),
		Small(TEXT("Clean the oil spill, stock the shelf and take out the trash for $1 each. Stay on the station lot until relief arrives. Your timecard saves between shifts."))
	};
	if (!SaveNotice.IsEmpty()) Rows.Add(Text(SaveNotice));
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	Rows.Add(Action(TEXT("Clock in"), [Weak] { if (auto S = Weak.Pin()) {
		S->M->UI->Close();
		S->SetStage(EStage::BetweenVisits, 22 * 60);
		S->Remaining = 2.;
	} }));
	M->UI->Open(Shell(M->UI, TEXT("CALICHE MOTOR SERVICE  /  TIMECARD"), Col(Rows), 860));
}

void FS47MidnightShift::NextVisit()
{
	if (!Counter->BeginCustomer()) return;
	TerminalReply.Reset(); TerminalQuery.Reset(); TerminalAccount = INDEX_NONE; bSearchResults = false;
	Station->Arrive(Counter->Appearance(), Counter->ObservedTagIndex(), Counter->MapPacket());
	SetStage(EStage::Serving, 22 * 60 + 62 * Counter->Completed());
}

void FS47MidnightShift::OpenLedger()
{
	using namespace S47Kit;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	TArray<FW> Checks, Service;
	for (const auto& Choice : Counter->Choices())
	{
		const bool bService = Choice.Action == ES47MidnightAction::Scan || Choice.Action == ES47MidnightAction::Serve || Choice.Action == ES47MidnightAction::Refuse;
		auto& Keys = bService ? Service : Checks;
		Keys.Add(Button(Choice.Label, [Weak, Action = Choice.Action] {
			if (auto S = Weak.Pin()) S->ResolveVisit(Action);
		}, Choice.Action == ES47MidnightAction::Scan));
	}
	const auto Body = Col({Text(Counter->Summary()), Two(Col(Checks, 3.f), Col(Service, 3.f))});
	M->UI->Open(Shell(M->UI, TEXT("SERVICE COUNTER  /  ") + Counter->CustomerName(), Body, 1060, true));
}

void FS47MidnightShift::OpenTerminal()
{
	if (Station->ShopPowerOut())
	{
		M->UI->Toast(TEXT("Blank screen. Reset the shop circuit beside the service shutter."));
		return;
	}
	using namespace S47Kit;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	const bool bCardAtTill = Stage == EStage::Serving && Counter->HasCustomer() && Station->AtCounter();
	TArray<FW> Rows;
	Rows.Add(Small(TEXT("CALICHE COUNTY   /   Motor pool dispatch   /   Account index")));
	Rows.Add(Button(TEXT("Scan presented fuel card"), [Weak] {
		if (auto S = Weak.Pin()) {
			if (!S->Station->AtCounter() || !S->Counter->Choose(ES47MidnightAction::Lookup)) return;
			S->TerminalReply.Reset();
			S->TerminalAccount = S->Counter->Appearance();
			S->bSearchResults = false;
			if (S->M->Audio) S->M->Audio->Beep(940,.09,.10);
			S->OpenTerminal();
		}
	}, bCardAtTill, bCardAtTill, FString(TEXT("The reader is empty until a driver presents a card at the till."))));
	const auto Search = [Weak] {
		if (auto S = Weak.Pin()) {
			S->TerminalReply.Reset();
			S->bSearchResults = true; S->TerminalAccount = INDEX_NONE; S->OpenTerminal();
		}
	};
	Rows.Add(SNew(SEditableTextBox)
		.Font(S47Game::Type(16)).Padding(FMargin(7.f,4.f))
		.HintText(FText::FromString(TEXT("Enter surname or account number")))
		.Text(FText::FromString(TerminalQuery))
		.OnTextChanged_Lambda([Weak](const FText& Value) {
			if (auto S = Weak.Pin()) S->TerminalQuery = Value.ToString().Left(64);
		})
		.OnTextCommitted_Lambda([Search](const FText&, ETextCommit::Type Type) {
			if (Type == ETextCommit::OnEnter) Search();
		}));
	Rows.Add(Button(TEXT("Search county index"), Search));
	if (bSearchResults)
	{
		const auto Matches = FS47MidnightCounter::FindAccounts(TerminalQuery);
		if (Matches.IsEmpty()) Rows.Add(Text(TEXT("No matching county account. Try another name or account number.")));
		TArray<FW> Left, Right;
		for (int32 I = 0; I < Matches.Num(); ++I)
		{
			const int32 Index = Matches[I];
			const FString Label = FS47MidnightCounter::AccountLabel(Index) + (Counter->IsDeceased(Index) ? TEXT("   DECEASED") : TEXT(""));
			(I % 2 == 0 ? Left : Right).Add(Button(Label, [Weak, Index] {
				if (auto S = Weak.Pin()) {
					S->Counter->PullAccount(Index); S->TerminalAccount = Index;
					S->bSearchResults = false; S->OpenTerminal();
				}
			}));
		}
		if (!Matches.IsEmpty()) Rows.Add(Two(Col(Left,3.f), Col(Right,3.f)));
	}
	if (TerminalAccount != INDEX_NONE)
	{
		const TCHAR* const Portraits[] = {TEXT("portrait_attendant"), TEXT("portrait_deputy"), TEXT("portrait_host"), TEXT("portrait_nora"),
			TEXT("portrait_driver"), TEXT("portrait_radio_woman"), TEXT("portrait_souvenir_man"), TEXT("portrait_waitress")};
		const auto Record = Text(Counter->AccountFile(TerminalAccount));
		UTexture2D* Photo = TerminalAccount < UE_ARRAY_COUNT(Portraits) ? S47Image::Art(Portraits[TerminalAccount]) : nullptr;
		Rows.Add(Photo ? Two(SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Center)[Image(Photo,94.f)], Record, .17f, .83f) : Record);
		if (bCardAtTill && TerminalAccount == Counter->Appearance())
		{
			const auto Ask = [Weak](ES47MidnightAction Question) {
				if (auto S = Weak.Pin()) {
					if (!S->Station->AtCounter() || !S->Counter->Choose(Question)) return;
					S->TerminalReply = S->Counter->LatestDetail();
					S->OpenTerminal();
				}
			};
			Rows.Add(Two(Button(TEXT("Ask the driver about this run"), [Ask] { Ask(ES47MidnightAction::AskRoute); }),
				Button(TEXT("Ask the driver about this collection"), [Ask] { Ask(ES47MidnightAction::AskAccount); })));
			if (!TerminalReply.IsEmpty()) Rows.Add(Text(TerminalReply));
		}
	}
	if (bCardAtTill && Counter->HasReadCard()) Rows.Add(Text(Counter->PresentedCard()));
	if (!Station->NotedPlate().IsEmpty())
	{
		Rows.Add(Small(TEXT("Plate copied at the pump: NM ") + Station->NotedPlate()));
		Rows.Add(Button(TEXT("Look up noted license plate"), [Weak] {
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
				Rows.Add(Text(FString::Printf(TEXT("NM %s   /   %s\n%s"), File->Plate, File->Vehicle, File->Status)));
				if (bFleetPosted) Rows.Add(Small(FleetAudit()));
				else Rows.Add(Two(Button(TEXT("Authorize fleet charge"), [Weak] { if (auto S = Weak.Pin()) S->PostFleet(true); }),
					Button(TEXT("Flag fleet charge"), [Weak] { if (auto S = Weak.Pin()) S->PostFleet(false); })));
			}
			else Rows.Add(Text(TEXT("No registration on file for that plate.")));
		}
	}
	Rows.Add(Button(TEXT("Station orders and shop condition"), [Weak] {
		if (auto S = Weak.Pin()) S->OpenStationBook();
	}));
	M->UI->Open(Shell(M->UI, TEXT("COUNTY RECORDS TERMINAL"), Col(Rows,5.f), 880));
}

void FS47MidnightShift::ResolveVisit(ES47MidnightAction Action, bool bAtWorldScanner)
{
	if (Stage != EStage::Serving || !Counter->Choose(Action)) return;
	if (Action == ES47MidnightAction::HoldPacket) Station->RemoveMapPacket();
	if (M->Audio) M->Audio->Sfx(TEXT("click"), FS47Sound{.Gain=.3f});
	Station->SetProduct(Counter->NextProduct());
	if (Counter->HasCustomer())
	{
		if (bAtWorldScanner) M->UI->Toast(Counter->LatestDetail(), 2.f); else OpenLedger();
		return;
	}
	M->UI->Close();
	M->UI->Toast(Counter->Summary(), 3.f);
	Station->Depart(Action == ES47MidnightAction::Shoot);
	const int32 Done = Counter->Completed();
	if (Done == 1 && Night == 3) Station->TripShopCircuit();
	if (Done == 2 || Done == 5)
		Reviews.Add(FString::Printf(TEXT("Visit %d, counter survey: %s"), Done, *Station->Condition()));
	if (Done == Visits)
	{
		if (Counter->EscapedAliens() > 0)
		{
			SetStage(EStage::Prepare, 5 * 60);
			Station->SetOutWarningSensor();
			Remaining = WarningSeconds + ((bOwnAlarm || bBoughtAlarm) ? 15. : 0.);
			if ((bOwnAlarm || bBoughtAlarm) && M->Audio) M->Audio->Sfx(TEXT("phoneRing"));
			M->UI->Alert(TEXT("Gravel at both doors. Dispatch says to secure the storefront and service bay. The portable door alarm is on the counter left of the register. Take it to the brass pad at either entrance. The parts cabinets in the bay give cover."), 6.f);
		}
		else SetStage(EStage::Close, 6 * 60);
	}
	else if (Done == 2)
	{
		SetStage(EStage::Pump, 23 * 60 + 57);
		Station->StartPumpVisit(PumpNumber, Gallons, Fleet[FleetIndex].Plate);
	}
	else if (Done == 4 && !bDispatched)
	{
		SetStage(EStage::Dispatch, 2 * 60);
		Remaining = 9.;
		if (M->Audio) M->Audio->Sfx(TEXT("phoneRing"));
	}
	else
	{
		SetStage(EStage::BetweenVisits, 22 * 60 + 62 * Done - 8);
		Remaining = 6.;
	}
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

int32 FS47MidnightShift::NetTill() const
{
	return Counter->SalesCents() + WorkPay * Station->WorkDone() + WholesaleNet() - DispatchLoss - PlateLoss - Counter->IncidentLossCents() - Counter->StockLossCents();
}

void FS47MidnightShift::OpenStationBook()
{
	using namespace S47Kit;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	TArray<FW> Rows = {
		Text(Station->Condition()),
		Small(FleetAudit()),
		Text(FString::Printf(TEXT("Opening float %s   /   Wholesale costs %s   /   Wholesale receipts %s"),
			*Money(OpeningFloat), *Money(bOrdered ? 150 : 0), *Money(Station->FleetCaseDelivered() ? 300 : 0))),
		Text(Reviews.IsEmpty() ? TEXT("No comment slips filed this shift.") : FString::Join(Reviews, TEXT("\n")))
	};
	if (!bOrdered && Counter->Completed() < 2 && OpeningFloat - (bBoughtAlarm ? 250 : 0) >= 150)
	{
		Rows.Add(Small(TEXT("Reserve a case of motor oil from the back room for $1.50. It goes on the floor behind the till. Hand it to the fleet driver at the pump for $3 before the driver leaves.")));
		Rows.Add(Button(TEXT("Reserve fleet case for $1.50"), [Weak] {
			if (const auto S = Weak.Pin())
			{
				if (!S->bOrdered && S->Counter->Completed() < 2 && S->OpeningFloat - (S->bBoughtAlarm ? 250 : 0) >= 150 && S->Station->OrderFleetCase()) S->bOrdered = true;
				S->OpenStationBook();
			}
		}));
	}
	else Rows.Add(Small(Station->FleetCaseDelivered() ? TEXT("Signed delivery slip on file.") : bOrdered ? TEXT("Case reserved. Delivery needs the driver's signature at the pump.") : TEXT("Wholesale orders closed.")));
	if (bOwnAlarm || bBoughtAlarm)
		Rows.Add(Small(TEXT("Forecourt bell installed. The approach alarm gives the clerk 15 extra seconds to secure the shop.")));
	else if (OpeningFloat - (bOrdered ? 150 : 0) >= 250)
		Rows.Add(Button(TEXT("Install early warning bell for $2.50"), [Weak] {
			if (const auto S = Weak.Pin())
			{
				if (!S->bOwnAlarm && !S->bBoughtAlarm && S->OpeningFloat - (S->bOrdered ? 150 : 0) >= 250)
					S->bBoughtAlarm = S->Station->FitForecourtAlarm();
				S->OpenStationBook();
			}
		}));
	M->UI->Open(Shell(M->UI, TEXT("COUNTY TERMINAL  /  STATION BOOK"), Col(Rows), 850, true));
}

void FS47MidnightShift::OpenRelief()
{
	using namespace S47Kit;
	const TWeakPtr<FS47MidnightShift> Weak=AsShared();
	auto Decide=[Weak](bool Admit) {
		if(auto S=Weak.Pin())
		{
			S->M->UI->Close();
			S->Station->DecideRelief(Admit);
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
	Station->StartHunt(Counter->EscapedAliens(), Night, HuntsSurvived);
}

void FS47MidnightShift::Finish(bool Caught)
{
	bCaught = Caught;
	if (bFuelPaid && !bFleetPosted && !FleetAuthorized()) PlateLoss = 150;
	bPassed = !Caught && !bAbandoned && NetTill() >= Counter->QuotaCents();
	SetStage(EStage::Report, Caught ? 5 * 60 + 47 : 6 * 60);
	if (bPassed)
	{
		OpeningFloat = FMath::Clamp(OpeningFloat + NetTill() - Counter->QuotaCents() - (bBoughtAlarm ? 250 : 0), 0, 1000000);
		bOwnAlarm |= bBoughtAlarm;
		ClosedAtClockIn = Counter->ClosedAccounts();
		if (Counter->EscapedAliens() > 0) ++HuntsSurvived;
	}
	if (bPassed && !WriteProgress(Night + 1)) SaveNotice = TEXT("Next shift is available now. This device could not save your timecard.");
	M->UI->Close();
	OpenReport();
}

void FS47MidnightShift::OpenReport()
{
	using namespace S47Kit;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	const int32 Work = WorkPay * Station->WorkDone();
	TArray<FW> Rows = {
		Text(bAbandoned ? TEXT("The clerk left the station before relief. Shift abandoned.") : bCaught ? TEXT("The relief driver found the store empty. Clerk missing.") :
			bPassed ? TEXT("Clocked out. The relief driver signed for the till.") : TEXT("The till came up short. The manager has put you back on this shift.")),
		Text(Counter->EndReport()),
		Text(bFuelPaid ? TEXT("Pump carbon: ") + FuelTicket() : TEXT("No fuel slip posted.")),
		Small(FleetAudit()),
		Text(FString::Printf(TEXT("Shop work +%s   /   Dispatch deductions %s   /   Incident deductions %s"), *Money(Work), *Money(DispatchLoss), *Money(Counter->IncidentLossCents()))),
		Text(FString::Printf(TEXT("Wholesale %s   /   Stock and customer credits -%s   /   Net till %s   /   Target %s"), *Money(WholesaleNet()), *Money(Counter->StockLossCents()), *Money(NetTill()), *Money(Counter->QuotaCents()))),
		Small(Reviews.IsEmpty() ? TEXT("No customer comment slips.") : FString::Join(Reviews,TEXT("\n")))
	};
	const FString Notices = Counter->RegistrySummary();
	if (!Notices.IsEmpty()) Rows.Add(Small(Notices));
	const FString SensorNote=Station->SensorReport();
	if (!SensorNote.IsEmpty()) Rows.Add(Small(SensorNote));
	const FString EventNote=Station->EventsReport();
	if (!EventNote.IsEmpty()) Rows.Add(Small(EventNote));
	if (bBoughtAlarm) Rows.Add(Small(bPassed ? TEXT("Forecourt bell installed. $2.50 charged to the reserve.") : TEXT("Equipment order voided with this shift.")));
	if (Night == 3 && bPassed) Rows.Add(Text(TEXT("THIRD SHIFT SIGN-OFF   /   Your relief has signed off the trial period. The station offers you the regular night desk.")));
	if (!SaveNotice.IsEmpty()) Rows.Add(Small(SaveNotice));
	Rows.Add(Action(bPassed ? TEXT("Work the next shift") : TEXT("Retry this shift"), [Weak] { if (auto S = Weak.Pin()) {
		if (S->bPassed) ++S->Night;
		S->BeginNight();
	} }));
	Rows.Add(Button(TEXT("Return to title"), [Weak] { if (auto S = Weak.Pin()) S->M->Flow->ToTitle(); }));
	M->UI->Open(Shell(M->UI, TEXT("CALICHE MOTOR SERVICE  /  CLOSING SHEET"), Col(Rows), 880));
	UE_LOG(LogTemp, Display, TEXT("S47 Midnight closing sheet: night=%d customers=%d returned=%d work=%d missing=%d passed=%d"), Night, Counter->Completed(), Counter->EscapedAliens(), Station->WorkDone(), bCaught, bPassed);
}

void FS47MidnightShift::Step(double Dt)
{
	if (Stage == EStage::Off || M->UI->Modal()) return;
	if (Stage != EStage::Report && M->Player)
	{
		FVector Stand, Aim;
		FS47MidnightStation::Anchor(TEXT("Counter"), Stand, Aim);
		const FVector Delta = M->Player->Pos - Stand;
		const bool Outside = FVector2D(Delta.X, Delta.Z).SizeSquared() > FMath::Square(45.);
		AwaySeconds = Outside ? AwaySeconds + Dt : 0.;
		if (AwaySeconds >= 12.) { bAbandoned = true; Finish(false); return; }
	}
	if (Stage != EStage::Report) Station->Step(Dt);
	if (Stage == EStage::Serving && Station->AtCounter()) Station->SetProduct(Counter->NextProduct());
	if ((Stage == EStage::BetweenVisits && !Station->ShopPowerOut()) || Stage == EStage::Prepare)
	{
		Remaining -= Dt;
		if (Remaining <= 0.)
		{
			if (Stage == EStage::BetweenVisits) NextVisit(); else BeginHunt();
		}
	}
	else if (Stage == EStage::Dispatch)
	{
		Remaining -= Dt;
		if (Remaining <= 0.) { Remaining = 9.; if (M->Audio) M->Audio->Sfx(TEXT("phoneRing"), FS47Sound{.Gain=.45f}); }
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
		if (Station->WasCaught()) Finish(true);
		else if (!Station->HuntActive()) SetStage(EStage::Close, 6 * 60);
	}
	const FString Goal = Objective();
	if (Goal != LastObjective) { M->UI->Objective(Goal); LastObjective = Goal; }
}

FString FS47MidnightShift::Objective() const
{
	if (AwaySeconds > 0. && Stage != EStage::Report)
		return FString::Printf(TEXT("Return to the forecourt. Shift will be marked abandoned in %d s."), FMath::CeilToInt(12. - AwaySeconds));
	switch (Stage)
	{
		case EStage::Timecard: return TEXT("Clock in at the counter.");
		case EStage::BetweenVisits: return Station->ShopPowerOut()
			? TEXT("Shop power is out. Reset the grey breaker beside the service-bay shutter.")
			: Station->WorkHint();
		case EStage::Serving: return Station->AtCounter() ? TEXT("Customer at the till. Compare their card with the computer beside the register.") : TEXT("Customer arriving. ") + Station->WorkHint();
		case EStage::Pump: return TEXT("Note the plate before the driver leaves. Verify the fleet charge at the terminal by clock-out. Held charges cost $1.50.");
		case EStage::Dispatch: return TEXT("Answer the county dispatch call at the till.");
		case EStage::Prepare: return FString::Printf(TEXT("Secure the doors. The portable alarm on the counter fits either entrance pad. %d s until contact."), FMath::Max(0, FMath::CeilToInt(Remaining)));
		case EStage::Hunt: return HuntsSurvived >= 2
			? TEXT("The clicks stop when you look at it. The service-bay bell rings at the till.")
			: TEXT("Someone is back. Take cover behind the parts cabinets or draw it to the shop bell.");
		case EStage::Close: return TEXT("Daybreak. Finish any shop work or sign out at the till.");
		case EStage::Report: return TEXT("Read the closing sheet.");
		default: return FString();
	}
}

FString FS47MidnightShift::Prompt() const
{
	if (Stage == EStage::Off) return {};
	if (Stage == EStage::Report) return TEXT("Read closing sheet");
	if (Stage != EStage::Hunt && Station->ReliefInReach()) return TEXT("Check the relief worker's badge");
	if (Station->Armed() && Station->SidearmInReach()) return TEXT("Return station pistol to tray");
	if (Station->SidearmInReach()) return Counter->Completed() || Night > 1 ? TEXT("Take station pistol") : TEXT("Station pistol sealed until the first ticket closes");
	if (Stage != EStage::Prepare && Stage != EStage::Hunt && Station->TerminalInReach())
		return Station->ShopPowerOut() ? TEXT("County terminal / no power") : TEXT("Use county records terminal");
	if (Stage == EStage::Serving && Station->ProductInReach()) return TEXT("Scan and bag ") + Counter->NextProductName();
	if (Station->CounterInReach())
	{
		switch (Stage)
		{
			case EStage::Timecard: return TEXT("Read timecard");
			case EStage::Serving: if (Station->AtCounter()) return TEXT("Serve customer"); break;
			case EStage::Dispatch: return TEXT("Answer dispatch");
			case EStage::Close: return TEXT("Clock out");
			default: break;
		}
	}
	return Station->Prompt();
}

bool FS47MidnightShift::Reload()
{
	return Stage != EStage::Off && Stage != EStage::Report && !M->UI->Modal() && Station->StartReload();
}

bool FS47MidnightShift::Fire()
{
	if (Stage == EStage::Off || Stage == EStage::Report || M->UI->Modal() || !Station->Armed()) return false;
	if (Station->FireSidearm() && Stage == EStage::Serving)
		ResolveVisit(ES47MidnightAction::Shoot);
	return true;
}

void FS47MidnightShift::Use()
{
	if (Stage == EStage::Off || M->UI->Modal()) return;
	if (Stage == EStage::Report) { OpenReport(); return; }
	if (Stage != EStage::Hunt && Station->ReliefInReach()) { OpenRelief(); return; }
	if (Station->SidearmInReach())
	{
		if (Station->Armed()) Station->ReturnSidearm();
		else if (Counter->Completed() || Night > 1) Station->TakeSidearm();
		else M->UI->Toast(TEXT("The first customer's receipt releases the station pistol."));
		return;
	}
	if (Stage != EStage::Prepare && Stage != EStage::Hunt && Station->TerminalInReach()) { OpenTerminal(); return; }
	if (Stage == EStage::Serving && Station->ProductInReach()) { ResolveVisit(ES47MidnightAction::Scan, true); return; }
	if (Station->CounterInReach())
	{
		switch (Stage)
		{
			case EStage::Timecard: OpenTimecard(); return;
			case EStage::Serving: if (Station->AtCounter()) { OpenLedger(); return; } break;
			case EStage::Dispatch: OpenDispatch(); return;
			case EStage::Close: Finish(false); return;
			default: break;
		}
	}
	Station->Use();
}

void FS47MidnightShift::Stop()
{
	if (Stage == EStage::Off) return;
	Stage = EStage::Off;
	Station->Stop();
	if (M->UI) { M->UI->Objective(TEXT("")); M->UI->Prompt(TEXT("")); }
}
