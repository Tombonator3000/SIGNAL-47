#include "S47MidnightShift.h"

#include "S47Audio.h"
#include "S47Flow.h"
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

namespace
{
	constexpr int32 Visits = FS47MidnightCounter::CustomersPerShift;
	constexpr double WarningSeconds = 60.;
	constexpr int32 WorkPay = 100;
	FString Money(int32 Cents) { const int32 Amount = FMath::Abs(Cents); return FString::Printf(TEXT("%s$%d.%02d"), Cents < 0 ? TEXT("-") : TEXT(""), Amount / 100, Amount % 100); }

	bool ReadCard(const FString& Path, int32& Seed, int32& Night)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path)) return false;
		const auto Card = S47J::Read(Text);
		if (S47J::Int(Card, TEXT("format")) != 1 || !S47J::Has(Card, TEXT("seed"))) return false;
		const int32 ReadNight = S47J::Int(Card, TEXT("night"));
		if (ReadNight < 1 || ReadNight > 1000000) return false;
		Seed = S47J::Int(Card, TEXT("seed"));
		Night = ReadNight;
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
	if (!ReadCard(Path, Seed, Night))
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
	Counter->Start(Seed, Night);
	bAbandoned = bCaught = bPassed = bDispatched = bFuelPaid = false;
	AwaySeconds = 0.;
	FRandomStream Slips(HashCombineFast(GetTypeHash(Seed), GetTypeHash(Night)));
	PumpNumber = Slips.RandRange(1, 2);
	Gallons = Slips.RandRange(5, 17);
	bClaimMatches = Slips.RandRange(0, 1) == 1;
	DispatchLoss = 0;
	LastObjective.Empty();
	Station->Start();
	SetStage(EStage::Timecard, 22 * 60);
	OpenTimecard();
}

void FS47MidnightShift::OpenTimecard()
{
	using namespace S47Kit;
	TArray<FW> Rows = {
		Text(FString::Printf(TEXT("10 PM to 6 AM   /   Shift %d   /   Till target %s"), Night, *Money(Counter->QuotaCents()))),
		Text(TEXT("The door chime means someone is coming to the till. Read their fuel card against the county accounts, ask about their run, and scan each item. Take payment or refuse service.")),
		Text(TEXT("Dispatch has had reports of people using someone else's face. If anyone comes back after closing, check the front door and service bay. Find the parts cabinets along the west wall of the service bay before closing.")),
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
	Station->Arrive(Counter->Appearance(), Counter->ObservedTagIndex());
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

void FS47MidnightShift::ResolveVisit(ES47MidnightAction Action)
{
	if (Stage != EStage::Serving || !Counter->Choose(Action)) return;
	if (M->Audio) M->Audio->Sfx(TEXT("click"), FS47Sound{.Gain=.3f});
	if (Counter->HasCustomer()) { OpenLedger(); return; }
	M->UI->Close();
	M->UI->Toast(Counter->Summary(), 3.f);
	Station->Depart();
	const int32 Done = Counter->Completed();
	if (Done == Visits)
	{
		if (Counter->EscapedAliens() > 0)
		{
			SetStage(EStage::Prepare, 5 * 60);
			Remaining = WarningSeconds;
			M->UI->Alert(TEXT("Gravel at both doors. Dispatch says to secure the storefront and service bay. There is cover behind the parts cabinets in the service bay."), 6.f);
		}
		else SetStage(EStage::Close, 6 * 60);
	}
	else if (Done == 2)
	{
		SetStage(EStage::Pump, 23 * 60 + 57);
		Station->StartPumpVisit(PumpNumber, Gallons);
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

void FS47MidnightShift::OpenDispatch()
{
	using namespace S47Kit;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	M->UI->Open(Shell(M->UI, TEXT("COUNTY DISPATCH  /  NIGHT LINE"), Col({
		Text(TEXT("The driver called in a fuel ticket. Check the figures against your pump copy before I clear the account.")),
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
	M->UI->Toast(DispatchLoss ? TEXT("Dispatch found a reconciliation error. $1.50 charged to the shift.") : TEXT("Dispatch cleared the pump ticket. Carbon copy filed."));
	SetStage(EStage::BetweenVisits, 2 * 60 + 4);
	Remaining = 4.;
}

void FS47MidnightShift::BeginHunt()
{
	SetStage(EStage::Hunt, 5 * 60 + 47);
	Station->StartHunt(Counter->EscapedAliens());
}

void FS47MidnightShift::Finish(bool Caught)
{
	bCaught = Caught;
	bPassed = !Caught && !bAbandoned && Counter->SalesCents() + WorkPay * Station->WorkDone() - DispatchLoss >= Counter->QuotaCents();
	SetStage(EStage::Report, Caught ? 5 * 60 + 47 : 6 * 60);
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
		Text(bFuelPaid ? TEXT("Fleet account, posted separately: ") + FuelTicket() : TEXT("No fuel slip posted.")),
		Text(FString::Printf(TEXT("Shop work  +%s     Dispatch deductions  %s     Net till  %s     Target  %s"), *Money(Work), *Money(DispatchLoss), *Money(Counter->SalesCents() + Work - DispatchLoss), *Money(Counter->QuotaCents())))
	};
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
	if (Stage == EStage::BetweenVisits || Stage == EStage::Prepare)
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
		case EStage::BetweenVisits: return Station->WorkHint();
		case EStage::Serving: return Station->AtCounter() ? TEXT("Customer at the till. Check the card and ring up the sale.") : TEXT("Customer arriving. ") + Station->WorkHint();
		case EStage::Pump: return TEXT("Forecourt call. Meet the driver at the pump and fill the fleet order.");
		case EStage::Dispatch: return TEXT("Answer the county dispatch call at the till.");
		case EStage::Prepare: return FString::Printf(TEXT("Bar the front, lower the shutter and take cover behind the parts cabinets. %d s until they reach the forecourt."), FMath::Max(0, FMath::CeilToInt(Remaining)));
		case EStage::Hunt: return TEXT("Someone is back. Get out of sight behind the parts cabinets on the west wall of the service bay.");
		case EStage::Close: return TEXT("Daybreak. Finish any shop work or sign out at the till.");
		case EStage::Report: return TEXT("Read the closing sheet.");
		default: return FString();
	}
}

FString FS47MidnightShift::Prompt() const
{
	if (Stage == EStage::Off) return {};
	if (Stage == EStage::Report) return TEXT("Read closing sheet");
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

void FS47MidnightShift::Use()
{
	if (Stage == EStage::Off || M->UI->Modal()) return;
	if (Stage == EStage::Report) { OpenReport(); return; }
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
