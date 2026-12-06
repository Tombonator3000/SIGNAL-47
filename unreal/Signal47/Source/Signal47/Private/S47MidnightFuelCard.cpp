#include "S47MidnightFuelCard.h"
#include "S47GameStyle.h"
#include "S47Main.h"
#include "S47MidnightCounter.h"
#include "S47MidnightPortrait.h"
#include "S47Three.h"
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
	PresentFace(Counter.Appearance(),Counter.PresentedCard(true),false);
}
void FS47MidnightFuelCard::PresentFace(int32 PortraitIndex,const FString& Printed,bool Settled)
{
	if(Print.IsValid()) return;
	auto* Card=NewObject<UWidgetComponent>(M->Web.Get());
	M->Web->AddInstanceComponent(Card); Card->SetupAttachment(M->Web->GetRootComponent());
	Card->SetDrawSize({440,258}); Card->SetMobility(EComponentMobility::Movable);
	Card->SetCollisionEnabled(ECollisionEnabled::NoCollision); Card->SetManuallyRedraw(true);
	Card->RegisterComponent();
	const auto Ink=[](const FString& Words,float Size,FLinearColor Color)
	{
		return SNew(STextBlock).Text(FText::FromString(Words)).Font(S47Game::Term(Size)).ColorAndOpacity(Color)
			.WrapTextAt(282.f);
	};
	const FLinearColor Red=S47Game::C(0x76392a), Black=S47Game::C(0x282720);
	auto Picture=SNew(SBox).WidthOverride(99).HeightOverride(116);
	if(auto* Portrait=PortraitIndex==INDEX_NONE ? nullptr : S47MidnightPortrait::CountyPhoto(PortraitIndex))
		Picture->SetContent(SNew(SImage).Image(S47Game::Picture(Portrait)));
	auto Face=SNew(SVerticalBox)
		+SVerticalBox::Slot().AutoHeight()[Ink(TEXT("NEW MEXICO   /   MOTOR POOL"),29,Red)]
		+SVerticalBox::Slot().FillHeight(1).Padding(0,9)[SNew(SHorizontalBox)
			+SHorizontalBox::Slot().AutoWidth()[Picture]
			+SHorizontalBox::Slot().FillWidth(1).Padding(12,0)[Ink(Printed,20,Black)]]
		+SVerticalBox::Slot().AutoHeight()[Ink(TEXT("FUEL ACCOUNT      1986       VALID WITH SIGNATURE"),16,Red)];
	Card->SetSlateWidget(SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(S47Game::C(0xf1e2ba)).Padding(12)[Face]);
	Card->RequestRenderUpdate(); Print=Card; Age=Settled ? .6 : 0.; SwipeAge=-1.; bOnReader=false; Step(0.);
}

void FS47MidnightFuelCard::Swipe()
{
	if(!bOnReader) bSwipePending=true;
	else if(SwipeAge<0.) SwipeAge=0.;
}

void FS47MidnightFuelCard::Step(double Dt)
{
	if(!Print.IsValid() || (bOnReader && SwipeAge<0.)) return;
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

bool FS47MidnightFuelCard::OnReader() const { return Print.IsValid() && bOnReader; }
void FS47MidnightFuelCard::Clear()
{
	if(Print.IsValid()) Print->DestroyComponent();
	Print.Reset(); bOnReader=false; bSwipePending=false;
}
