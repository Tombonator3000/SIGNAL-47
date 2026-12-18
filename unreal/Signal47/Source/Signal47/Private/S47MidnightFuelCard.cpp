#include "S47MidnightFuelCard.h"
#include "S47GameStyle.h"
#include "S47Main.h"
#include "S47MidnightCounter.h"
#include "S47MidnightPortrait.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "Camera/CameraComponent.h"
#include "S47Web.h"
#include "Components/WidgetComponent.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FVector Reader(7981.48,6.468,2070.34);
}

void FS47MidnightFuelCard::Present(const FS47MidnightCounter& Counter)
{
	if(Print.IsValid() || !Counter.HasCustomer()) return;
	PresentFace(Counter.PaperPermit() ? INDEX_NONE : Counter.Appearance(),Counter.PresentedCard(true),false);
}
void FS47MidnightFuelCard::PresentFace(int32 PortraitIndex,const FString& Printed,bool Settled)
{
	if(Print.IsValid()) return;
	auto* Card=NewObject<UWidgetComponent>(M->Web.Get());
	M->Web->AddInstanceComponent(Card); Card->SetupAttachment(M->Web->GetRootComponent());
	Card->SetDrawSize({440,258}); Card->SetMobility(EComponentMobility::Movable);
	Card->SetCollisionEnabled(ECollisionEnabled::NoCollision); Card->SetManuallyRedraw(true);
	Card->RegisterComponent();
	const auto Ink=[](const FString& Words,float Size,FLinearColor Color,float Width=408.f)
	{
		return SNew(STextBlock).Text(FText::FromString(Words)).Font(S47Game::Term(Size)).ColorAndOpacity(Color)
			.WrapTextAt(Width);
	};
	const FLinearColor Red=S47Game::C(0x76392a), Black=S47Game::C(0x282720);
	auto Picture=SNew(SBox).WidthOverride(99).HeightOverride(116);
	if(auto* Portrait=PortraitIndex==INDEX_NONE ? nullptr : S47MidnightPortrait::CountyPhoto(PortraitIndex))
		Picture->SetContent(SNew(SImage).Image(S47Game::Picture(Portrait)));
	const bool bPaper=Printed.Contains(TEXT("TEMPORARY COUNTY FUEL PERMIT"));
	if (bPaper) Picture->SetVisibility(EVisibility::Collapsed);
	SealWindow=SNew(SBox).HeightOverride(6.f);
	auto Face=SNew(SVerticalBox)
		+SVerticalBox::Slot().AutoHeight()[Ink(TEXT("NEW MEXICO   /   MOTOR POOL"),23,Red)]
		+SVerticalBox::Slot().FillHeight(1).Padding(0,9)[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().AutoWidth()[Picture]
			+SHorizontalBox::Slot().FillWidth(1).Padding(6,0)[Ink(Printed,18,Black,bPaper ? 398.f : 294.f)]]
		+SVerticalBox::Slot().AutoHeight()[SealWindow.ToSharedRef()]
		+SVerticalBox::Slot().AutoHeight()[Ink(bPaper ? TEXT("DISPATCH OFFICE    /    CARBON COPY") : TEXT("MOTOR POOL    /    VALID WITH SIGNATURE"),14,Red)];
	Card->SetSlateWidget(SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(S47Game::C(0xf1e2ba)).Padding(12)[Face]);
	Card->RequestRenderUpdate(); Print=Card; Age=Settled ? .6 : 0.; SwipeAge=-1.; bOnReader=false; Step(0.);
}

bool FS47MidnightFuelCard::Swipe()
{
	if (bSwiped) return false;
	bSwiped=true;
	if(!bOnReader) bSwipePending=true;
	else if(SwipeAge<0.) SwipeAge=0.;
	return true;
}

void FS47MidnightFuelCard::Step(double Dt)
{
	if(!Print.IsValid() || bInspecting || (bOnReader && SwipeAge<0.)) return;
	Age+=Dt;
	FVector Position=Reader;
	double Pitch=89., Yaw=90.;
	if(!bOnReader)
	{
		const double Travel=FMath::Clamp(Age/.6,0.,1.);
		Position+=FVector(-.14*(1.-Travel),.035*FMath::Sin(UE_PI*Travel),-.37*(1.-Travel));
		Yaw+=11.*(1.-Travel);
		bOnReader=Travel>=1.;
		if(bOnReader && bSwipePending) { bSwipePending=false; SwipeAge=0.; }
	}
	if(SwipeAge>=0.)
	{
		SwipeAge+=Dt;
		const double Travel=FMath::Clamp(SwipeAge/.65,0.,1.);
		const double Lift=FMath::Sin(UE_PI*Travel);
		Position+=FVector(-.15*FMath::Sin(2.*UE_PI*Travel),.043*Lift,-.038*Lift);
		Pitch-=39.*Lift;
		if(Travel>=1.) SwipeAge=-1.;
	}
	Print->SetWorldTransform(FTransform(FRotator(Pitch,Yaw,0.),S47Three::ToUE(Position),FVector(.032)));
}

bool FS47MidnightFuelCard::CanExamine() const
{
	return Print.IsValid() && IsValid(M->Player) && SealWindow.IsValid() && M->Player->FindComponentByClass<UCameraComponent>();
}

bool FS47MidnightFuelCard::Examine(bool UV,bool Broken)
{
	if(!Print.IsValid() || !IsValid(M->Player) || !SealWindow.IsValid()) return false;
	auto* Cam=M->Player->FindComponentByClass<UCameraComponent>();
	if(!Cam) return false;
	bInspecting=true;
	Print->AttachToComponent(Cam,FAttachmentTransformRules::KeepWorldTransform);
	Print->SetRelativeTransform(FTransform(FRotator(3.,179.,-2.5), FVector(43.,-.8,2.),FVector(.102)));
	Print->SetTintColorAndOpacity(UV ? FLinearColor(.59,.51,1.) : FLinearColor::White);
	auto Bar=[](FLinearColor Col)
	{
		return SNew(SBorder).Padding(0).BorderImage(S47Game::Box(Col));
	};
	const FLinearColor SealOk(0.32f, 0.96f, 0.84f, 0.95f);
	const FLinearColor SealWeak(0.18f, 0.48f, 0.56f, 0.45f);
	if (UV)
	{
		SealWindow->SetContent(SNew(SVerticalBox)
			+SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
				+SHorizontalBox::Slot().FillWidth(.42f)[Bar(SealOk)]
				+SHorizontalBox::Slot().FillWidth(.16f)[Bar(Broken ? FLinearColor::Transparent : SealOk)]
				+SHorizontalBox::Slot().FillWidth(.42f)[Bar(Broken ? SealWeak : SealOk)]]
			+SVerticalBox::Slot().AutoHeight()[SNew(STextBlock)
				.Text(FText::FromString(Broken ? TEXT("UV SEAL VOID / SMEARED") : TEXT("365NM NM-86 SEAL VALID")))
				.Font(S47Game::Term(10))
				.ColorAndOpacity(Broken ? FLinearColor(0.95f, 0.42f, 0.36f) : SealOk)]);
	}
	else
	{
		SealWindow->SetContent(Bar(FLinearColor::Transparent));
	}
	Print->RequestRenderUpdate();
	return true;
}

void FS47MidnightFuelCard::SetDown()
{
	if(!bInspecting) return;
	bInspecting=false;
	if(!Print.IsValid()) return;
	Print->AttachToComponent(M->Web->GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);
	Print->SetTintColorAndOpacity(FLinearColor::White);
	if(SealWindow.IsValid()) SealWindow->SetContent(SNullWidget::NullWidget);
	Print->RequestRenderUpdate();
	Age=.6; bOnReader=false; Step(0.);
}

bool FS47MidnightFuelCard::OnReader() const { return Print.IsValid() && bOnReader && !bInspecting; }
void FS47MidnightFuelCard::Clear()
{
	if(Print.IsValid()) Print->DestroyComponent();
	Print.Reset(); SealWindow.Reset(); bInspecting=false; bOnReader=false; bSwipePending=false; bSwiped=false; Age=0.; SwipeAge=-1.;
}
