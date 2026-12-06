#include "S47MidnightForms.h"
#include "S47GameStyle.h"
#include "S47Gamepad.h"
#include "InputCoreTypes.h"
#include "S47UI.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	class SCalicheFormPage : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCalicheFormPage) {}
			SLATE_ARGUMENT(TSharedPtr<SScrollBox>, Entries)
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			Entries = Args._Entries;
			ChildSlot[Args._Content.Widget];
		}
		virtual FReply OnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override
		{
			const FKey Key = Event.GetKey();
			const bool Prev = Key == EKeys::Gamepad_LeftShoulder || Key == EKeys::PageUp;
			const bool Next = Key == EKeys::Gamepad_RightShoulder || Key == EKeys::PageDown;
			if (!Prev && !Next) return FReply::Unhandled();
			const TSharedPtr<SScrollBox> Scroll = Entries.Pin();
			if (!Scroll || Scroll->GetScrollOffsetOfEnd() <= 1.f) return FReply::Unhandled();
			const float Step = FMath::Max(40.f, float(Scroll->GetCachedGeometry().GetLocalSize().Y) * .8f);
			Scroll->SetScrollOffset(FMath::Clamp(Scroll->GetScrollOffset() + (Next ? Step : -Step), 0.f, Scroll->GetScrollOffsetOfEnd()));
			return FReply::Handled();
		}
	private:
		TWeakPtr<SScrollBox> Entries;
	};
}

namespace S47MidnightForms
{
	using namespace S47Game;

	S47Kit::FW Ink(const FString& Text,float Size)
	{
		return S47Kit::Readable(SNew(STextBlock).Text(FText::FromString(Text)).AutoWrapText(true)
			.Font(Type(Size)).ColorAndOpacity(C(0x342f27)));
	}

	S47Kit::FW Note(const FString& Text) { return Ink(Text,17.f); }

	S47Kit::FW PaperKey(S47Kit::FW Key)
	{
		return SNew(SBorder).Padding(1).BorderImage(Box(C(0x403d32)))[Key];
	}

	S47Kit::FW WithPageScroll(S47Kit::FW Page,const TSharedRef<SScrollBox>& Entries)
	{
		return SNew(SCalicheFormPage).Entries(Entries)[Page];
	}

	S47Kit::FW Form(US47UI* UI,EForm Kind,const FString& Title,const FString& Stamp,S47Kit::FW Body,S47Kit::FW Footer,TFunction<void()> Back)
	{
		const bool Binder=Kind==EForm::Binder, Register=Kind==EForm::Register;
		const FLinearColor Stock=Register ? C(0x22180f) : Binder ? C(0xe4ddc5) : C(0xe8d8ac);
		const FLinearColor InkColor=Register ? C(0xffc066) : C(0x352e25);
		const FLinearColor StampColor=Register ? C(0xf7a94e) : C(0x8c382a);
		auto Tab=SNew(STextBlock).Text(FText::FromString(Stamp)).Font(Term(18)).ColorAndOpacity(StampColor);
		const auto Heading=SNew(SHorizontalBox)
			+SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(Title)).Font(Term(30)).ColorAndOpacity(InkColor).AutoWrapText(true)]
			+SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12,0,0,0)[Turned(SNew(SBorder)
				.BorderImage(Box(Stock,StampColor,2.f)).Padding(FMargin(9,4))[Tab],Register ? 0.f : -2.f)];
		const auto Entries=SNew(SScrollBox).ScrollBarStyle(QuietBar(InkColor))
			+SScrollBox::Slot()[Body]+SScrollBox::Slot()[UI->DescriptionReadings(Body)];
		const auto Page=SNew(SVerticalBox)
			+SVerticalBox::Slot().AutoHeight()[Heading]
			+SVerticalBox::Slot().AutoHeight().Padding(0,10,0,12)[SNew(SBox).HeightOverride(2)[SNew(SBorder).Padding(0).BorderImage(Box(StampColor))]]
			+SVerticalBox::Slot().FillHeight(1.f)[Entries]
			+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
				[SNew(STextBlock).Text(FText::FromString(TEXT("LB / RB   Turn page"))).Font(Term(14)).ColorAndOpacity(InkColor)
					.Visibility_Lambda([List=TWeakPtr<SScrollBox>(Entries)] {
						const auto Scroll=List.Pin();
						return S47Gamepad::UsingGamepad() && Scroll && Scroll->GetScrollOffsetOfEnd()>1.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
					})]
			+SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)[Footer];
		const auto Spread=SNew(SHorizontalBox);
		if (Binder)
		{
			auto Spine=SNew(SVerticalBox);
			for (int32 Ring=0;Ring<3;++Ring)
				Spine->AddSlot().FillHeight(1).VAlign(VAlign_Center).HAlign(HAlign_Center)
					[SNew(SBox).WidthOverride(26).HeightOverride(13)[SNew(SBorder).Padding(0).BorderImage(Box(C(0x343931),C(0xbeb5a1),3.f,7.f))]];
			Spread->AddSlot().AutoWidth()[SNew(SBorder).Padding(FMargin(6,0)).BorderImage(Box(C(0x575440)))[Spine]];
		}
		Spread->AddSlot().FillWidth(1.f)[SNew(SBorder).Padding(FMargin(25,19)).BorderImage(Box(Stock))[Page]];
		const auto Framed=SNew(SBox).WidthOverride(Binder ? 900.f : 760.f).HeightOverride(Register ? 505.f : 610.f)
			[SNew(SBorder).Padding(Binder ? 8.f : 5.f).BorderImage(Box(Register ? C(0x554633) : Binder ? C(0x494837) : C(0x83785e)))[Spread]];
		const auto Panel=SNew(SOverlay)
			+SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(24)
				[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)[Shadowed(Framed,8.f,{3,6},.6f)]];
		return S47Kit::ModalContent(UI,WithPageScroll(Panel,Entries),MoveTemp(Back));
	}
}
