#include "S47MidnightShift.h"
#include "S47MidnightPortrait.h"
#include "S47MidnightLink.h"

#include "S47Audio.h"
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
#include "S47MidnightCounter.h"
#include "S47MidnightStation.h"
#include "S47MidnightPoster.h"
#include "S47MidnightPests.h"
#include "S47MidnightFuelCard.h"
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

	using S47MidnightPortrait::CountyPhoto;

	bool ReadCard(const FString& Path, int32& Seed, int32& Night, int32& Hunts, int32& FloatCents, bool& Alarm, TArray<FString>& ClosedAccounts, ES47CountyReply& Reply, int32& Tokens, int32& Pins, FS47PosterPrint& Poster)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path)) return false;
		const auto Card = S47J::Read(Text);
		if (S47J::Int(Card, TEXT("format")) != 1 || !S47J::Has(Card, TEXT("seed"))) return false;
		const int32 ReadNight = S47J::Int(Card, TEXT("night"));
		if (ReadNight < 1 || ReadNight > 1000000) return false;
		Seed = S47J::Int(Card, TEXT("seed"));
		Tokens = FMath::Clamp(S47J::Int(Card,TEXT("serviceTokens")),0,1000000);
		Pins = S47J::Int(Card,TEXT("servicePins")) & 3;
		Poster.Read(Card);
		Night = ReadNight;
		const FString LastWire=S47J::Str(Card,TEXT("countyReply"));
		Reply=ES47CountyReply::Unanswered;
		if(ReadNight>=13 && LastWire==TEXT("pickup")) Reply=ES47CountyReply::Pickup;
		if(ReadNight>=13 && LastWire==TEXT("watch")) Reply=ES47CountyReply::Watch;
		ClosedAccounts = S47J::Strs(Card, TEXT("closedAccounts"));
		Hunts = FMath::Clamp(S47J::Int(Card, TEXT("huntsSurvived")), 0, 1000000);
		Alarm = S47J::Bool(Card, TEXT("forecourtAlarm"));
		FloatCents = FMath::Clamp(S47J::Int(Card, TEXT("floatCents"), 300), 0, 1000000);
		return true;
	}
}

FS47MidnightShift::FS47MidnightShift(US47Main* Main) : M(Main),
	Counter(MakeUnique<FS47MidnightCounter>()), Station(MakeUnique<FS47MidnightStation>(Main)), Poster(MakeShared<FS47MidnightPoster>(Main)), Pests(MakeUnique<FS47MidnightPests>(Main)), FuelCard(MakeUnique<FS47MidnightFuelCard>(Main)) {}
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
	S47J::Set(Card,TEXT("serviceTokens"),SignedTokens);
	S47J::Set(Card,TEXT("servicePins"),SignedPins);
	Poster->Signed.Write(Card);
	if(NextNight==13 && CountyReply!=ES47CountyReply::Unanswered)
		S47J::Set(Card,TEXT("countyReply"),FString(CountyReply==ES47CountyReply::Pickup ? TEXT("pickup") : TEXT("watch")));
	return S47Saves::WriteAtomic(ProfileFile(), S47J::Write(Card));
}

void FS47MidnightShift::SetStage(EStage Next, int32 Minute)
{
	Stage = Next;
	if (Next == EStage::Close) Station->CallMorningRide();
	if (M->Story) M->Story->SetClock((Minute % 1440) * 60.);
}

void FS47MidnightShift::Begin()
{
	const FString Path = ProfileFile();
	if (!ReadCard(Path, Seed, Night, HuntsSurvived, OpeningFloat, bOwnAlarm, ClosedAtClockIn, CountyReply, SignedTokens, SignedPins, Poster->Signed))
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

void FS47MidnightShift::InstallTillOverlay()
{
	if (TillOverlay || !GEngine || !GEngine->GameViewport) return;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	const auto Revenue=SNew(STextBlock).Font(S47Game::Term(19)).ColorAndOpacity(FLinearColor::White)
		.ShadowOffset(FVector2D(1.5,1.5)).ShadowColorAndOpacity(FLinearColor::Black)
		.Text_Lambda([Weak] {
			auto S=Weak.Pin();
			if(!S) return FText::GetEmpty();
			return FText::FromString(FString::Printf(TEXT("SHIFT RECEIPTS    %s / %s\nCUSTOMERS         %d / %d"),
				*Money(S->NetTill()),*Money(S->Counter->QuotaCents()),S->Counter->Completed(),Visits));
		});
	auto Slot=[Weak](bool bGun) {
		return SNew(SBox).WidthOverride(92).HeightOverride(45)
			[SNew(SBorder).Padding(FMargin(4,2))
				.BorderImage_Lambda([Weak,bGun] {
					auto S=Weak.Pin();
					const bool Selected=S && S->Station->Armed()==bGun;
					return S47Game::Box(S47Game::C(0x24241f,.87f),Selected?S47Game::C(0xffedbd):S47Game::C(0x737364),Selected?3.f:1.f,5.f);
				})
				.HAlign(HAlign_Center).VAlign(VAlign_Center)
				[SNew(STextBlock).Font(S47Game::Term(14)).Justification(ETextJustify::Center)
					.ColorAndOpacity(S47Game::C(0xffefd0)).Text_Lambda([Weak,bGun] {
						if(!bGun) return FText::FromString(TEXT("1   HANDS"));
						auto S=Weak.Pin();
						if(!S || !S->Station->HasSidearm()) return FText::FromString(TEXT("2   EMPTY"));
						return FText::FromString(FString::Printf(TEXT("2   PISTOL\n%d / 6"),S->Station->Rounds()));
					})]];
	};
	const auto Health=SNew(SOverlay)
		+SOverlay::Slot()[SNew(SProgressBar).BarFillStyle(EProgressBarFillStyle::Scale)
			.FillColorAndOpacity(S47Game::C(0x96352b)).Percent_Lambda([Weak]() -> TOptional<float> {
				auto S=Weak.Pin(); return S ? float(S->Station->Health())/100.f : 0.f;
			})]
		+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[SNew(STextBlock).Font(S47Game::Term(13)).ShadowOffset(FVector2D(1,1))
				.ShadowColorAndOpacity(FLinearColor::Black).ColorAndOpacity(FLinearColor::White)
				.Text_Lambda([Weak] { auto S=Weak.Pin(); return S?FText::FromString(FString::Printf(TEXT("%d / 100"),S->Station->Health())):FText::GetEmpty(); })];
	TillOverlay=SNew(SOverlay).Visibility_Lambda([Weak] {
		auto S=Weak.Pin();
		return S && S->Stage!=EStage::Off && S->Stage!=EStage::Report && !S->M->UI->Modal()
			? EVisibility::HitTestInvisible:EVisibility::Collapsed;
	})
	+SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(38,65,0,0)[Revenue]
	+SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0,0,32,36)
		[SNew(SVerticalBox)
			+SVerticalBox::Slot().AutoHeight().Padding(0,0,0,4)[SNew(SBox).HeightOverride(18)[Health]]
			+SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
				+SHorizontalBox::Slot().AutoWidth().Padding(0,0,4,0)[Slot(false)]
				+SHorizontalBox::Slot().AutoWidth()[Slot(true)]]];
	GEngine->GameViewport->AddViewportWidgetContent(TillOverlay.ToSharedRef(),2);
}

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
	Counter->Start(Seed, Night, ClosedAtClockIn);
	// A failed shift discards its unsigned reply. Only shift 13 carries a signed decision.
	if (Night != 13) CountyReply = ES47CountyReply::Unanswered;
	bCountyCarbonFiled=false;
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
	TerminalQuery.Reset();
	bOrdered = bBoughtAlarm = false;
	Reviews.Reset();
	LastObjective.Empty();
	Station->Start();
	Station->StartShiftEvents(Seed,Night);
	Station->StartServiceClub(Seed,Night,SignedTokens,SignedPins);
	Poster->Start(Poster->Signed);
	Pests->Start(Night,Seed);
	FuelCard->Clear();
	if (bOwnAlarm) Station->FitForecourtAlarm();
	SetStage(EStage::Timecard, 22 * 60);
	if(M->CountyLink) M->CountyLink->BeginShift();
	InstallTillOverlay();
	OpenTimecard();
}

void FS47MidnightShift::OpenTimecard()
{
	using namespace S47Kit;
	TArray<FW> Rows = {
		Text(Station->RosterHeading(Night)),
		Text(FString::Printf(TEXT("10 PM to 6 AM   /   Shift %d   /   Till target %s"), Night, *Money(Counter->QuotaCents()))),
		Text(TEXT("Read the shift notice on the wall behind the till for tonight's assignments.")),
		Small(TEXT("Shop jobs pay $1 each. Your timecard saves when the day driver signs the closing sheet."))
	};
	if (Night == 1)
	{
		Rows.Add(Text(TEXT("Dispatch warns of stolen identities. Slide the driver's fuel card through the reader beside the register. Check the county file on the computer to your right.")));
		Rows.Add(Small(TEXT("The first receipt releases the pistol on the steel tray. A local casualty costs $15. If someone returns after closing, the parts cabinets in the service bay provide cover.")));
	}
	if (Night == 2) Rows.Add(Text(TEXT("April 10 night desk. The evening Record is clipped beside the shift board. Read local closures before signing credit slips.")));
	if(Night==12 || (Night==13 && CountyReply!=ES47CountyReply::Unanswered)) Rows.Add(Text(CountyCaseStatus()));
	if (!SaveNotice.IsEmpty()) Rows.Add(Text(SaveNotice));
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	Rows.Add(Button(TEXT("County desk support"),[Weak] { if(auto S=Weak.Pin()) FS47MidnightLink::OpenHost(S->M); }));
	Rows.Add(Action(TEXT("Clock in"), [Weak] { if (auto S = Weak.Pin()) {
		S->M->UI->Close();
		S->SetStage(EStage::BetweenVisits, 22 * 60);
		if(S->Night==13) S->Station->CallCountyVisitor(S->CountyReply);
		S->Remaining = 2.;
	} }));
	M->UI->Open(Shell(M->UI, TEXT("CALICHE MOTOR SERVICE  /  TIMECARD"), Col(Rows), 860));
}

void FS47MidnightShift::OpenNoticeBoard()
{
	using namespace S47Kit;
	TArray<FW> Rows {Text(Station->RosterHeading(Night)), Text(Station->NoticeText())};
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

bool FS47MidnightShift::ScanPresentedCard()
{
	if (Station->ShopPowerOut() || !Station->AtCounter() || !Counter->Choose(ES47MidnightAction::Lookup)) return false;
	FuelCard->Swipe();
	TerminalAccount = Counter->Appearance();
	bSearchResults = false;
	if(M->CountyLink) M->CountyLink->CardScanned();
	if (M->Audio) M->Audio->Beep(940,.09,.10);
	return true;
}

void FS47MidnightShift::OpenCardReader(bool LampOn)
{
	if (!Station->AtCounter() || !Counter->Choose(ES47MidnightAction::ReadID)) return;
	using namespace S47Kit;
	const TWeakPtr<FS47MidnightShift> Weak = AsShared();
	const FLinearColor Ink = LampOn ? S47Game::C(0xe6e8ff) : S47Game::Ink();
	const auto Printed = [&](const FString& Copy, float Size) {
		return Readable(SNew(STextBlock).Text(FText::FromString(Copy)).Font(S47Game::Type(Size)).ColorAndOpacity(Ink));
	};
	auto* Photo = CountyPhoto(Counter->Appearance());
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
	if (Night >= 9)
	{
		Rows.Add(Small(TEXT("County security stock: under ultraviolet light, look for an unbroken blue stripe along the lower edge.")));
		if (LampOn) Rows.Add(Text(Counter->SealUnderLamp()));
		else Rows.Add(Button(TEXT("Hold card under UV lamp"), [Weak] { if(auto S = Weak.Pin()) S->OpenCardReader(true); }));
	}
	Rows.Add(Action(TEXT("Slide card through reader"), [Weak] {
		if (auto S = Weak.Pin()) {
			if (!S->ScanPresentedCard()) { S->M->UI->Toast(TEXT("The reader has no signal.")); return; }
			S->M->UI->Close();
			if (S->Night == 1 && S->Counter->Completed() == 0)
			{
				S->SpokenLine = S->Counter->CustomerName() + TEXT("   Hear that beep? My county record is on the green screen to your right.");
				S->M->UI->Toast(S->SpokenLine,4.);
			}
			else S->M->UI->Toast(TEXT("Card read. The county file is on the terminal to your right."));
		}
	}));
	M->UI->Open(Shell(M->UI, TEXT("CALICHE COUNTY  /  MOTOR POOL CARD"), Col(Rows), 700, true));
}

void FS47MidnightShift::NextVisit()
{
	if (!Counter->BeginCustomer()) return;
	bViewedRecord = false;
	TerminalQuery.Reset(); TerminalAccount = INDEX_NONE; bSearchResults = false;
	SpokenLine = Counter->CustomerName() + TEXT("   ") + (Night == 1 && Counter->Completed() == 0
		? FString(TEXT("First shift? I left my fuel card on the black reader by your till. Slide it through."))
		: Counter->Greeting());
	Station->Arrive(Counter->ObservedAppearance(), Counter->ObservedTagIndex(), Counter->MapPacket(), Counter->ShelfRequest());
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
		M->UI->ClearToasts();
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
	if (!bFileQuestion && bFirstSale && !bTalking && bViewedRecord && Counter->DistinctDriverChecks() == 0)
	{
		SpokenLine = Counter->CustomerName() + TEXT("   Got my file? Check my face against the photo. Then ask where dispatch is sending me.");
	}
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
		Topics.Add(Button(TEXT("Return to county file"), [Weak] { if (auto S = Weak.Pin()) S->OpenTerminal(); }));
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
	const auto Subtitle = SNew(SVerticalBox);
	if (bHasSpeaker)
		Subtitle->AddSlot().AutoHeight().Padding(0,0,0,3)
		[SNew(STextBlock).Text(FText::FromString(Counter->CustomerName())).Font(S47Game::Term(20.f)).ColorAndOpacity(S47Game::C(0xe8b970))];
	Subtitle->AddSlot().AutoHeight()
		[SNew(STextBlock).Text(FText::FromString(Caption)).Font(S47Game::Type(18.f)).WrapTextAt(660.f).AutoWrapText(true)
		.ColorAndOpacity(S47Game::C(0xf6f1df))];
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
			SNew(SBox).MaxDesiredWidth(700.f)
			[SNew(SBorder).Padding(FMargin(18.f,10.f)).BorderImage(S47Game::Box(S47Game::C(0x10110e,.89f)))[Subtitle]]
		];
	if (bFileQuestion && Counter->InterviewPhoto() != INDEX_NONE)
	{
		if (UTexture2D* Photo = CountyPhoto(Counter->InterviewPhoto()))
			Panel->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(16,12,36,54)
			[SNew(SBorder).Padding(8.f).BorderImage(S47Game::Box(S47Game::C(0xd6c9a5)))[Image(Photo,168.f)]];
	}
	M->UI->Open(ModalContent(M->UI,Panel), [Weak] { if (auto S = Weak.Pin()) S->EndConversation(); });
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

void FS47MidnightShift::OpenTerminal()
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
	}, bCardAtTill, bCardAtTill, FString(TEXT("The reader is empty until a driver presents a card at the till."))));
	const auto Search = [Weak] {
		if (auto S = Weak.Pin()) {
			S->bSearchResults = true; S->TerminalAccount = INDEX_NONE; S->OpenTerminal();
		}
	};
	const FW QueryEntry = SNew(SEditableTextBox)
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
	Rows.Add(Two(QueryEntry, CRT::Button(TEXT("Search county index"), Search), .67f, .33f));
	if (bSearchResults)
	{
		const auto Matches = FS47MidnightCounter::FindAccounts(TerminalQuery);
		if (Matches.IsEmpty()) Rows.Add(CRT::Text(TEXT("No matching county account. Try another name or account number.")));
		TArray<FW> Left, Right;
		for (int32 I = 0; I < Matches.Num(); ++I)
		{
			const int32 Index = Matches[I];
			const FString Label = FS47MidnightCounter::AccountLabel(Index) + (Counter->IsDeceased(Index) ? TEXT("   DECEASED") : TEXT(""));
			(I % 2 == 0 ? Left : Right).Add(CRT::Button(Label, [Weak, Index] {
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
		if (bCardAtTill && TerminalAccount == Counter->Appearance()) bViewedRecord = true;
		const auto Record = Readable(CRT::Text(Counter->AccountFile(TerminalAccount)));
		UTexture2D* Photo = CountyPhoto(TerminalAccount);
		Rows.Add(CRT::Panel(TEXT("DRIVER IDENTIFICATION"), Photo ? Two(SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Center)[Image(Photo,152.f)], Record, .24f, .76f) : Record));
		if (bCardAtTill)
		{
			auto FieldButton = [Weak, File = TerminalAccount](const TCHAR* Label, ES47MidnightAction Field)
			{
				return CRT::Button(Label, [Weak,File,Field] {
					if (auto S = Weak.Pin(); S && S->Counter->AskFromFile(File,Field))
					{
						S->SpokenLine = S->Counter->CustomerName() + TEXT("   ") + S->Counter->LatestDetail();
						S->OpenLedger(false,true);
					}
				});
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
	if (bCardAtTill && Counter->HasReadCard()) Rows.Add(CRT::Panel(TEXT("CARD READER"), Readable(CRT::Text(Counter->PresentedCard()))));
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
	Commands.Add(CRT::Button(TEXT("County desk support"),[Weak] { if(auto S=Weak.Pin()) FS47MidnightLink::OpenHost(S->M); }));
	if(M->CountyLink && !M->CountyLink->HostNote().IsEmpty()) Rows.Add(CRT::Panel(TEXT("COUNTY DESK"),Readable(CRT::Text(M->CountyLink->HostNote()))));
	Commands.Add(CRT::Button(TEXT("Station orders and shop condition"), [Weak] {
		if (auto S = Weak.Pin()) S->OpenStationBook();
	}));
	Commands.Add(CRT::Button(TEXT("Close"), [Weak] { if (auto S = Weak.Pin()) S->M->UI->Close(); }));
	if (!bSearchResults && TerminalAccount == INDEX_NONE)
		Rows.Insert(CRT::Small(TEXT("Enter a name or account number to retrieve a driver file.")), 1);
	const auto Page = Col(Rows, 8.f);
	FirstFrameWrap(Page, 928.f);
	TArray<TPair<float,FW>> Slots;
	for (const FW& Command : Commands) Slots.Emplace(1.f, Command);
	const auto Programs = CRT::Columns(Slots, 6.f);
	const auto Screen = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)[CRT::Text(TEXT("CALICHE COUNTY  /  MOTOR POOL RECORDS"))]
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SScrollBox).ScrollBarStyle(S47Game::QuietBar(S47Game::C(0x619878)))
			+ SScrollBox::Slot()[Page]
			+ SScrollBox::Slot()[M->UI->DescriptionReadings(Page)]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)[Programs];
	const auto Housing = SNew(SBox).WidthOverride(1100.f).HeightOverride(790.f)
	[
		SNew(SBorder).Padding(FMargin(30,27,30,40))
		.BorderImage(S47Game::Box(S47Game::C(0xb2a890), S47Game::C(0x57564f), 4.f, 18.f))
		[
			SNew(SBorder).Padding(10.f).BorderImage(S47Game::Box(S47Game::C(0x303932), S47Game::C(0x52564a), 3.f, 14.f))
			[
				SNew(SBorder).Padding(24.f).BorderImage(S47Game::Box(S47Game::C(0x071810), S47Game::C(0x17281e), 3.f, 12.f))[Screen]
			]
		]
	];
	M->UI->Open(ModalContent(M->UI, SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
		.HAlign(HAlign_Center).VAlign(VAlign_Center)[Housing]));
}

void FS47MidnightShift::ResolveVisit(ES47MidnightAction Action, bool bAtWorldScanner, int32 ProductSlot, bool bCountyClerk)
{
	if (Stage != EStage::Serving) return;
	const int32 PriorChecks = Counter->DistinctDriverChecks();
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
	if(Action==ES47MidnightAction::Serve && !Counter->HasCustomer()) Station->HandOverGroceries();
	Station->ShowBasket(*Counter);
	if (Counter->HasCustomer())
	{
		if (bAtWorldScanner) M->UI->Toast((bCountyClerk ? FString(TEXT("County clerk scanned: ")) : FString())+Counter->LatestDetail(), 2.f); else OpenLedger(bRunSheetOpen);
		return;
	}
	M->UI->Close();
	M->UI->Toast((bCountyClerk ? FString(TEXT("County clerk rang up: ")) : FString())+Counter->Summary(), 3.f);
	FuelCard->Clear();
	Station->Depart(Action == ES47MidnightAction::Shoot);
	const int32 Done = Counter->Completed();
	if(M->CountyLink) M->CountyLink->CloseTicket(Done,Counter->Summary(),Counter->SalesCents());
	if (Done == 1 && FS47MidnightStation::BreakerDue(Night)) Station->TripShopCircuit();
	if (Done == 2 || Done == 5)
		Reviews.Add(FString::Printf(TEXT("Visit %d, counter survey: %s %s"), Done, *Station->Condition(), *Poster->Survey()));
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
	return Counter->SalesCents() + WorkPay * Station->WorkDone() + Station->ExtraDutyCents() + Pests->PayCents() + Station->WheelCashCents() + WholesaleNet() - DispatchLoss - PlateLoss - Counter->IncidentLossCents() - Counter->StockLossCents();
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
		Rows.Add(Text(TEXT("CALICHE COUNTY MOTOR POOL  /  CASE 86-19\nElena Mora missed the last call from the truck scales. She rang from the stock gate an hour later, asking for a safe ride or a private place to leave her route carbon. Keep her name off the open radio.")));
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
		M->UI->Open(Shell(M->UI,TEXT("CALICHE COUNTY  /  SERVICE ENTRANCE"),Col({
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
	Pests->CloseShift();
	if (bFuelPaid && !bFleetPosted && !FleetAuthorized()) PlateLoss = 150;
	bPassed = !Caught && !bAbandoned && NetTill() >= Counter->QuotaCents();
	SetStage(EStage::Report, Caught ? 5 * 60 + 47 : 6 * 60);
	if (bPassed)
	{
		SignedTokens = Station->TokenBalance(); SignedPins = Station->PrizePins();
		Poster->Signed=Poster->Mounted();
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
		Text(Station->RosterResult(Night,bPassed)),
		Text(bAbandoned ? TEXT("The clerk left the station before relief. Shift abandoned.") : bCaught ? TEXT("The relief driver found the store empty. Clerk missing.") :
			bPassed ? TEXT("Clocked out. The relief driver signed for the till.") : TEXT("The till came up short. The manager has put you back on this shift.")),
		Text(Counter->EndReport()),
		Text(bFuelPaid ? TEXT("Pump carbon: ") + FuelTicket() : TEXT("No fuel slip posted.")),
		Small(FleetAudit()),
		Text(FString::Printf(TEXT("Shop work +%s   /   Dispatch deductions %s   /   Incident deductions %s"), *Money(Work), *Money(DispatchLoss), *Money(Counter->IncidentLossCents()))),
		Text(FString::Printf(TEXT("Wholesale %s   /   Stock and customer credits -%s   /   Net till %s   /   Target %s"), *Money(WholesaleNet()), *Money(Counter->StockLossCents()), *Money(NetTill()), *Money(Counter->QuotaCents()))),
		Small(Reviews.IsEmpty() ? TEXT("No customer comment slips.") : FString::Join(Reviews,TEXT("\n")))
	};
	Rows.Add(Small(Station->ClubReport()));
	const FString AnimalControl=Pests->Report();
	if (!AnimalControl.IsEmpty()) Rows.Add(Small(AnimalControl));
	const FString Notices = Counter->RegistrySummary();
	if(Night==12 || (Night==13 && CountyReply!=ES47CountyReply::Unanswered)) Rows.Add(Small(CountyCaseStatus()));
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
	UE_LOG(LogTemp, Display, TEXT("S47 Midnight closing sheet: night=%d customers=%d returned=%d work=%d missing=%d passed=%d sales=%d net=%d quota=%d fleetLoss=%d stockLoss=%d falseRefusals=%d"), Night, Counter->Completed(), Counter->EscapedAliens(), Station->WorkDone(), bCaught, bPassed, Counter->SalesCents(), NetTill(), Counter->QuotaCents(), PlateLoss, Counter->StockLossCents(), Counter->WrongRefusals());
}

void FS47MidnightShift::Step(double Dt)
{
	if (Stage == EStage::Off) return;
	if(bCountyFloor) { Station->StepCountyFloor(Dt); FuelCard->Step(Dt); return; }
	Pests->Step(Dt,Stage==EStage::BetweenVisits && Counter->Completed()>=2 && !Station->ShopPowerOut(),M->UI->Modal());
	Poster->Step(!M->UI->Modal() && Stage!=EStage::Hunt && Stage!=EStage::Prepare && Stage!=EStage::Report);
	if (M->UI->Modal())
	{
		if (bTalking && Stage == EStage::Serving) Station->Step(Dt, true);
		return;
	}
	if (Stage != EStage::Report && M->Player)
	{
		FVector Stand, Aim;
		FS47MidnightStation::Anchor(TEXT("Counter"), Stand, Aim);
		const FVector Delta = M->Player->Pos - Stand;
		const bool Outside = FVector2D(Delta.X, Delta.Z).SizeSquared() > FMath::Square(45.);
		AwaySeconds = Outside ? AwaySeconds + Dt : 0.;
		if (AwaySeconds >= 12.) { bAbandoned = true; Finish(false); return; }
	}
	const bool bFirstCustomerArriving = Stage == EStage::Serving && Night == 1 && Counter->Completed() == 0 && !Station->AtCounter();
	if (Stage != EStage::Report) Station->Step(Dt);
	if (bFirstCustomerArriving && Station->AtCounter()) M->UI->Toast(SpokenLine,4.5f);
	if (Stage == EStage::Serving && Station->AtCounter())
	{
		Station->ShowBasket(*Counter);
		FuelCard->Present(*Counter);
		FuelCard->Step(Dt);
	}
	if ((Stage == EStage::BetweenVisits && !Station->ShopPowerOut() && !Pests->OccupiesQueue()) || Stage == EStage::Prepare)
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
		case EStage::BetweenVisits:
			if (Pests->OccupiesQueue()) return Pests->Objective();
			return Station->ShopPowerOut()
			? TEXT("Shop power is out. Reset the grey breaker beside the service-bay shutter.")
			: Station->WorkHint();
		case EStage::Serving:
			if (!Station->AtCounter()) return TEXT("Customer arriving. ") + Station->WorkHint();
			if (Night == 1 && Counter->Completed() == 0) return Counter->FirstCustomerHint(bViewedRecord);
			if (Counter->DinerVisitor() && Counter->DinerClaimHeard() && !Counter->HasDinerEdition())
				return TEXT("The driver mentioned the Mesa grill. An evening edition hangs beside the shift board.");
			return TEXT("Customer at the till. Compare their card with the computer beside the register.");
		case EStage::Pump: return TEXT("Note the plate before the driver leaves. Verify the fleet charge at the terminal by clock-out. Held charges cost $1.50.");
		case EStage::Dispatch: return TEXT("Answer the county dispatch call at the till.");
		case EStage::Prepare: return FString::Printf(TEXT("Secure the doors. The portable alarm on the counter fits either entrance pad. %d s until contact."), FMath::Max(0, FMath::CeilToInt(Remaining)));
		case EStage::Hunt: return HuntsSurvived >= 2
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
	if (Stage == EStage::Off) return {};
	if(bCountyFloor) return M->CountyLink->FloorPrompt(Target);
	if (Stage == EStage::Report) return TEXT("Read closing sheet");
	if (Pests->OccupiesQueue())
	{
		const FString AnimalTarget=Pests->Prompt(Station->HandsFreeForCarrier() && !Poster->HoldingPrint());
		if (!AnimalTarget.IsEmpty() || Pests->Carrying()) return AnimalTarget;
	}
	if (Stage!=EStage::Hunt && Stage!=EStage::Prepare) { const FString Sign=Poster->Prompt(); if(!Sign.IsEmpty()) return Sign; }
	if (Stage == EStage::Close && Station->MorningRideInReach())
		return Station->WheelTurning() ? TEXT("Wait for the prize wheel to stop") : TEXT("Hand over closing sheet and ride home");
	if (Stage != EStage::Hunt && Stage != EStage::Prepare)
	{
		const FString Club = Station->ClubPrompt();
		if (!Club.IsEmpty()) return Club;
	}
	if (Stage != EStage::Prepare && Stage != EStage::Hunt && Night == 2 && Station->DinerEditionInReach()) return TEXT("Read the Caliche Record evening edition");
	if (Stage != EStage::Prepare && Stage != EStage::Hunt && Station->NoticeBoardInReach()) return TEXT("Read shift notices");
	if (Stage == EStage::Serving && Station->CardReaderInReach())
	{
		if (Target) *Target=Station->ReaderMesh();
		return TEXT("Inspect driver's fuel card");
	}
	if (Stage != EStage::Hunt && Station->ReliefInReach())
	{
		if(Night==13 && CountyReply!=ES47CountyReply::Unanswered)
			return CountyReply==ES47CountyReply::Pickup ? TEXT("Check the county pickup order") : TEXT("Speak quietly to Elena");
		return TEXT("Check the relief worker's badge");
	}
	if (Station->HasSidearm() && Station->SidearmInReach()) return TEXT("Return station pistol to tray");
	if (Station->SidearmInReach()) return Counter->Completed() || Night > 1 ? TEXT("Take station pistol") : TEXT("Station pistol sealed until the first ticket closes");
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
		if (Station->RegisterInReach()) return TEXT("Ring up sale   ") + Counter->RegisterDisplay();
		if (Station->DriverInReach())
		{
			if (Target) *Target=Station->DriverMesh();
			return TEXT("Talk to driver");
		}
	}
	if (Station->CounterInReach())
	{
		switch (Stage)
		{
			case EStage::Timecard: return TEXT("Read timecard");
			case EStage::Dispatch: return TEXT("Answer dispatch");
			case EStage::Close: return TEXT("Check till before relief");
			default: break;
		}
	}
	return Station->Prompt();
}

bool FS47MidnightShift::SelectBelt(bool bDraw)
{
	if(bCountyFloor) return false;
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
	if(bCountyFloor) return false;
	return Stage != EStage::Off && Stage != EStage::Report && !M->UI->Modal() && Station->StartReload();
}

bool FS47MidnightShift::Fire()
{
	if(bCountyFloor) return false;
	if (Stage == EStage::Off || Stage == EStage::Report || M->UI->Modal() || !Station->Armed()) return false;
	if (Station->FireSidearm() && Stage == EStage::Serving)
		ResolveVisit(ES47MidnightAction::Shoot);
	return true;
}

void FS47MidnightShift::Use()
{
	if (Stage == EStage::Off || M->UI->Modal()) return;
	if(bCountyFloor) { M->CountyLink->FloorUse(); return; }
	if (Stage == EStage::Report) { OpenReport(); return; }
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
	if (Stage == EStage::Close && Station->MorningRideInReach()) { if (!Station->WheelTurning()) Finish(false); return; }
	if (Stage != EStage::Hunt && Stage != EStage::Prepare && !Station->ClubPrompt().IsEmpty()) { Station->UseServiceClub(); return; }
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
	if (Stage != EStage::Prepare && Stage != EStage::Hunt && Station->TerminalInReach()) { OpenTerminal(); return; }
	if (Stage == EStage::Serving)
	{
		const int32 Slot=Station->ProductSlotInReach();
		if (Slot!=INDEX_NONE) { ResolveVisit(ES47MidnightAction::Scan, true, Slot); return; }
		if (Station->RegisterInReach()) { ResolveVisit(ES47MidnightAction::Serve, true); return; }
		if (Station->DriverInReach()) { OpenLedger(); return; }
	}
	if (Station->CounterInReach())
	{
		switch (Stage)
		{
			case EStage::Timecard: OpenTimecard(); return;
			case EStage::Dispatch: OpenDispatch(); return;
			case EStage::Close: M->UI->Toast(FString::Printf(TEXT("Till %s / target %s. The day driver is waiting at the road-side pump."), *Money(NetTill()), *Money(Counter->QuotaCents()))); return;
			default: break;
		}
	}
	Station->Use();
}

void FS47MidnightShift::Stop()
{
	if (Stage == EStage::Off) return;
	Stage = EStage::Off;
	if (TillOverlay && GEngine && GEngine->GameViewport)
		GEngine->GameViewport->RemoveViewportWidgetContent(TillOverlay.ToSharedRef());
	TillOverlay.Reset();
	FuelCard->Clear();
	Poster->Stop();
	Pests->Stop();
	if(M->CountyLink) M->CountyLink->Stop();
	EndConversation();
	Station->Stop();
	if (M->UI) { M->UI->Objective(TEXT("")); M->UI->Prompt(TEXT("")); }
}
