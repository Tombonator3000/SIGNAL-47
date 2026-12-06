#include "S47MidnightPoster.h"
#include "S47GameStyle.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Components/WidgetComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	struct FBoard { const TCHAR* Key; const TCHAR* Title; FVector Center; double FacingZ; bool WallMounted; };
	const FBoard Boards[] = {
		{TEXT("CustomerSigns"), TEXT("CALICHE MOTOR SERVICE   /   CUSTOMER NOTICES"), {7977.60,7.49,2066.27},1.,true},
		{TEXT("CrewSigns"), TEXT("SERVICE DEPT.   /   CREW NOTICES"), {7977.45,7.72,2084.83},-1.,false}
	};
	const TCHAR* Styles[] = {TEXT("Motor service"), TEXT("County fair"), TEXT("Night radio")};
	const uint32 Papers[] = {0xe8d3a1,0xe6ba76,0xb6c5ba};
	const uint32 Inks[] = {0x66291f,0x413b64,0x1d4447};
	constexpr double MaxOffset = .37;
	FString Headline(FString Value)
	{
		Value.ReplaceInline(TEXT("\n"),TEXT(" ")); Value.ReplaceInline(TEXT("\r"),TEXT(" "));
		Value.ReplaceInline(TEXT("\t"),TEXT(" ")); return Value.TrimStartAndEnd().Left(48);
	}
	UWidgetComponent* MakePanel(AS47Web* Web, FVector2D Size, float Scale)
	{
		auto* Panel=NewObject<UWidgetComponent>(Web);
		Web->AddInstanceComponent(Panel);
		Panel->SetupAttachment(Web->GetRootComponent());
		Panel->SetDrawSize(Size); Panel->SetMobility(EComponentMobility::Movable);
		Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Panel->SetWorldScale3D(FVector(Scale));
		Panel->SetManuallyRedraw(true); Panel->RegisterComponent();
		return Panel;
	}
}

void FS47PosterPrint::Read(const S47J::FObj& Card)
{
	Board=S47J::Int(Card,TEXT("posterBoard"),INDEX_NONE);
	if(Board<0 || Board>=UE_ARRAY_COUNT(Boards)) Board=INDEX_NONE;
	Style=FMath::Clamp(S47J::Int(Card,TEXT("posterStyle")),0,2);
	Offset=FMath::Clamp(S47J::Num(Card,TEXT("posterOffset")),-MaxOffset,MaxOffset);
	Message=Headline(S47J::Str(Card,TEXT("posterMessage")));
	if(Message.IsEmpty()) Board=INDEX_NONE;
}

void FS47PosterPrint::Write(const S47J::FObj& Card) const
{
	if(Board==INDEX_NONE) return;
	S47J::Set(Card,TEXT("posterBoard"),Board); S47J::Set(Card,TEXT("posterStyle"),Style);
	S47J::Set(Card,TEXT("posterOffset"),Offset); S47J::Set(Card,TEXT("posterMessage"),Message);
}

void FS47MidnightPoster::Start(const FS47PosterPrint& Saved)
{
	Stop(); Printed=Saved; Draft=Saved;
	for(int32 I=0;I<UE_ARRAY_COUNT(Boards);++I)
	{
		auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
		auto* Wood=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBrown.M_PaintBrown"));
		const FVector Center=Boards[I].Center;
		const double Floor=I==0 ? 5.446 : 6.158;
		auto Timber=[&](FVector Point,FVector Scale)
		{
			if(!Mesh) return;
			auto* Part=NewObject<UStaticMeshComponent>(M->Web.Get());
			M->Web->AddInstanceComponent(Part); Part->SetMobility(EComponentMobility::Movable);
			Part->SetupAttachment(M->Web->GetRootComponent()); Part->SetStaticMesh(Mesh);
			if(Wood) Part->SetMaterial(0,Wood);
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision); Part->RegisterComponent();
			Part->SetWorldLocationAndRotation(S47Three::ToUE(Point),FRotator::ZeroRotator); Part->SetWorldScale3D(Scale);
			Stands.Add(Part);
		};
		const auto& Board=Boards[I];
		Timber(Center-FVector(0,0,Board.FacingZ*.042),{1.48,.08,.73});
		if(!Board.WallMounted)
		{
			for(double X:{-.59,.59})
			{
				const double Height=Center.Y-.28-Floor;
				Timber({Center.X+X,Floor+Height*.5,Center.Z+.06},{.065,.075,Height});
				Timber({Center.X+X,Floor+.025,Center.Z+.06},{.16,.38,.05});
			}
		}
		auto* Panel=MakePanel(M->Web.Get(),FVector2D(640,310),.225f); Rails[I]=Panel;
		Panel->SetWorldLocationAndRotation(S47Three::ToUE(Center),FRotator(0,Board.FacingZ*90.,0));
		Panel->SetSlateWidget(SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(S47Game::C(0x604633)).Padding(7)
			[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(S47Game::C(0xb59b6f))
			 .HAlign(HAlign_Center).VAlign(VAlign_Top)
			 [SNew(STextBlock).Font(S47Game::Term(20)).ColorAndOpacity(S47Game::C(0x402e20)).Text(FText::FromString(Boards[I].Title))]]);
		Panel->RequestRenderUpdate();
	}
	Sign=MakePanel(M->Web.Get(),FVector2D(368,272),.16f); Sign->SetVisibility(false);
	if(Printed.Board!=INDEX_NONE) { Paint(Printed); Mount(Printed.Board,Printed.Offset); }
}

void FS47MidnightPoster::Stop()
{
	for(auto& Rail:Rails) if(Rail.IsValid()) { Rail->DestroyComponent(); Rail.Reset(); }
	if(Sign.IsValid()) { Sign->DestroyComponent(); Sign.Reset(); }
	for(auto& Part:Stands) if(Part.IsValid()) Part->DestroyComponent();
	Stands.Reset(); bCarrying=false;
}

void FS47MidnightPoster::Paint(const FS47PosterPrint& Print)
{
	const int32 I=Print.Style;
	auto Line=[I](const FString& Value,int32 Size) {
		return SNew(STextBlock).Text(FText::FromString(Value)).Font(S47Game::Term(Size))
			.ColorAndOpacity(S47Game::C(Inks[I])).Justification(ETextJustify::Center).WrapTextAt(320.f);
	};
	Sign->SetSlateWidget(SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(S47Game::C(Papers[I])).Padding(14).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[SNew(SVerticalBox)
			+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Line(FString(Styles[I]).ToUpper(),25)]
			+SVerticalBox::Slot().AutoHeight().Padding(0,8).HAlign(HAlign_Center)[Line(Print.Message,35)]
			+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Line(TEXT("CALICHE, N.M.   /   1986"),17)]]);
	Sign->RequestRenderUpdate();
}

void FS47MidnightPoster::Mount(int32 Board,double Offset)
{
	const auto& Rail=Boards[Board];
	Sign->SetWorldLocationAndRotation(S47Three::ToUE(Rail.Center+FVector(Offset,-.04,Rail.FacingZ*.012)),
		FRotator(0,Rail.FacingZ*90.,0));
	Sign->SetVisibility(true);
}

bool FS47MidnightPoster::Target(int32& Board,double& Offset) const
{
	if(!M->Player) return false;
	const FVector Eye=S47Three::ToThree(M->Player->EyeUE());
	const FVector Forward=S47Three::ToThree(M->Player->ForwardUE())*100.;
	for(int32 I=0;I<UE_ARRAY_COUNT(Boards);++I)
	{
		const FVector Center=Boards[I].Center;
		if(Forward.Z*Boards[I].FacingZ>=-.2) continue;
		const double T=(Center.Z-Eye.Z)/Forward.Z;
		if(T<0. || T>2.45) continue;
		const FVector Delta=Eye+T*Forward-Center;
		if(FMath::Abs(Delta.X)>.72 || FMath::Abs(Delta.Y)>.35) continue;
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(CalichePoster),true,M->Player.Get());
		if(M->Web->GetWorld()->LineTraceSingleByChannel(Hit,M->Player->EyeUE(),
			S47Three::ToUE(Eye+T*Forward),ECC_Visibility,Params) && Hit.Distance<T*100.-9.) continue;
		Board=I; Offset=FMath::Clamp(Delta.X,-MaxOffset,MaxOffset); return true;
	}
	return false;
}

void FS47MidnightPoster::OpenPress()
{
	using namespace S47Kit;
	if(!bCarrying && Draft.Message.IsEmpty()) Draft.Message=TEXT("Cold soda after dark");
	const TWeakPtr<FS47MidnightPoster> Weak=AsShared();
	const auto Input=SNew(SEditableTextBox).Text(FText::FromString(Draft.Message))
		.OnTextChanged_Lambda([Weak](const FText& T){if(auto P=Weak.Pin()) P->Draft.Message=Headline(T.ToString());});
	TArray<FW> Rows={Text(TEXT("Print a notice for the customer counter or the service bay.")),Input};
	for(int32 I=0;I<UE_ARRAY_COUNT(Styles);++I)
		Rows.Add(Button(FString(TEXT("Print / "))+Styles[I],[Weak,I]{
			if(auto P=Weak.Pin())
			{
				if(P->Draft.Message.IsEmpty()) { P->M->UI->Toast(TEXT("Write a headline before printing.")); return; }
				P->Draft.Style=I; P->bCarrying=true; P->Paint(P->Draft);
				P->M->UI->Close(); P->M->UI->Toast(TEXT("Carry the print to a notice rail. Aim along it and press Use to pin it up."));
			}
		}));
	if(bCarrying)
		Rows.Add(Button(TEXT("Put the print away"),[Weak]{
			if(auto P=Weak.Pin()) { P->bCarrying=false; P->Draft=P->Printed; P->Paint(P->Printed); if(P->Printed.Board!=INDEX_NONE) P->Mount(P->Printed.Board,P->Printed.Offset); else P->Sign->SetVisibility(false); P->M->UI->Close(); }
		}));
	M->UI->Open(Shell(M->UI,TEXT("STATION LETTERPRESS"),Col(Rows),640));
}

void FS47MidnightPoster::Step(bool bShowPreview)
{
	if(!Sign.IsValid()) return;
	if(bCarrying)
	{
		int32 Board; double Offset;
		if(bShowPreview && Target(Board,Offset)) Mount(Board,Offset);
		else Sign->SetVisibility(false);
	}

}

FString FS47MidnightPoster::Prompt() const
{
	int32 Board; double Offset;
	if(!Target(Board,Offset)) return {};
	if(bCarrying) return TEXT("Pin poster here");
	return Printed.Board==Board ? TEXT("Edit or move shop poster") : TEXT("Make a poster for this rail");
}

bool FS47MidnightPoster::Use()
{
	int32 Board; double Offset;
	if(!Target(Board,Offset)) return false;
	if(!bCarrying) { OpenPress(); return true; }
	Draft.Board=Board; Draft.Offset=Offset; Printed=Draft; bCarrying=false;
	Mount(Board,Offset); M->UI->ClearToasts(); M->UI->Toast(TEXT("Poster pinned up.")); return true;
}

FString FS47MidnightPoster::Survey() const
{
	return Printed.Board==0 ? TEXT("A customer noticed the sign: ")+Printed.Message : TEXT("No printed customer notice.");
}

bool FS47MidnightPoster::Anchor(FName Key,FVector& Stand,FVector& Aim)
{
	for(const auto& Board:Boards) if(Key==FName(Board.Key))
	{
		Aim=Board.Center; Stand=Board.Center+FVector(0,0,1.4*Board.FacingZ);
		Stand.Y=Key==TEXT("CustomerSigns")?5.446:6.158; return true;
	}
	return false;
}
