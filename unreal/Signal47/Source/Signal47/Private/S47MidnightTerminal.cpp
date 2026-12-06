#include "S47MidnightTerminal.h"

#include "S47FreeformTerminal.h"
#include "S47Kit.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/StrongObjectPtr.h"

TSharedRef<SWidget> S47MidnightTerminal::SearchKeyboard(TSharedRef<SEditableTextBox> Entry,TFunction<void()> Search)
{
	namespace CRT = S47FreeformTerminal;
	const auto Grid=SNew(SUniformGridPanel).SlotPadding(FMargin(2.f));
	Grid->SetVisibility(EVisibility::Collapsed);
	const auto Append=[Entry](TCHAR Letter) {
		FString Text=Entry->GetText().ToString();
		if (Text.Len()<64) Entry->SetText(FText::FromString(Text.AppendChar(Letter)));
	};
	const TCHAR* Rows[]={TEXT("1234567890"),TEXT("QWERTYUIOP"),TEXT("ASDFGHJKL-"),TEXT("ZXCVBNM")};
	for (int32 Row=0;Row<UE_ARRAY_COUNT(Rows);++Row)
		for (int32 Col=0;Rows[Row][Col];++Col)
		{
			const TCHAR Letter=Rows[Row][Col];
			Grid->AddSlot(Col,Row)[CRT::Button(FString::Chr(Letter),[Append,Letter]{Append(Letter);})];
		}
	Grid->AddSlot(7,3)[CRT::Button(TEXT("Space"),[Append]{Append(' ');})];
	Grid->AddSlot(8,3)[CRT::Button(TEXT("Del"),[Entry]{
		Entry->SetText(FText::FromString(Entry->GetText().ToString().LeftChop(1)));
	})];
	Grid->AddSlot(9,3)[CRT::Button(TEXT("Find"),MoveTemp(Search))];
	return SNew(SVerticalBox)
		+SVerticalBox::Slot().AutoHeight()[CRT::ButtonLive(TAttribute<FString>::CreateLambda([Grid]{
			return Grid->GetVisibility().IsVisible() ? FString(TEXT("Hide on-screen keys")) : FString(TEXT("Show on-screen keys"));
		}),[Grid]{
			Grid->SetVisibility(Grid->GetVisibility().IsVisible() ? EVisibility::Collapsed : EVisibility::Visible);
		})]
		+SVerticalBox::Slot().AutoHeight()[Grid];
}

bool S47MidnightTerminal::ControlsSelfTest()
{
	const auto Field=SNew(SEditableTextBox);
	FString Submitted;
	const auto Keys=SearchKeyboard(Field,[&]{ Submitted=Field->GetText().ToString(); });
	const FKeyEvent Accept(EKeys::Gamepad_FaceButton_Bottom,FModifierKeysState(),0,false,0,0);
	auto Press=[&](const FString& Label) {
		for (const auto& W : S47Kit::KeysIn(Keys))
		{
			if (W->GetType()!=FName(TEXT("SButton"))) continue;
			const auto Content=StaticCastSharedRef<SButton>(W)->GetContent();
			if (Content->GetType()!=FName(TEXT("STextBlock")) || StaticCastSharedRef<STextBlock>(Content)->GetText().ToString()!=Label) continue;
			return W->OnKeyDown(FGeometry(),Accept).IsEventHandled() && W->OnKeyUp(FGeometry(),Accept).IsEventHandled();
		}
		return false;
	};
	if (Press(TEXT("P")) || !Press(TEXT("Show on-screen keys"))) return false;
	for (const TCHAR* Label:{TEXT("P"),TEXT("E"),TEXT("R"),TEXT("E"),TEXT("A"),TEXT("Space"),TEXT("-"),TEXT("2"),TEXT("Del"),TEXT("Find")})
		if(!Press(Label)) return false;
	return Submitted==TEXT("PEREA -") && Press(TEXT("Hide on-screen keys")) && !Press(TEXT("E"));
}

TOptional<FS47MountedCrt> S47MidnightTerminal::Glass(UStaticMeshComponent* Model)
{
	if (!Model || !Model->GetStaticMesh()) return {};
	const int32 Slot=Model->GetMaterialIndex(TEXT("display"));
	auto* Parent=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Signal47/FX/M_CalicheTerminalLive.M_CalicheTerminalLive"));
	if(Slot==INDEX_NONE || !Parent) return {};

	// Positions on the actual 3278 display expressed in fractions of the full model's
	// bounding box, so its fitted cabinet scale, placement and rotation stay authoritative.
	const FBox Bounds=Model->GetStaticMesh()->GetBoundingBox();
	const auto At=[&](const FVector& Fraction)
	{
		return Model->GetComponentTransform().TransformPosition(Bounds.Min+Bounds.GetSize()*Fraction);
	};
	FS47MountedCrt Glass;
	Glass.Centre=At({.71704,.41779,.67237});
	const FVector Horizontal=At({.69273,.11368,.67135})-At({.69273,.72189,.67135});
	const FVector Vertical=At({.68734,.41779,.92888})-At({.69812,.41779,.41381});
	Glass.Across=Horizontal.GetSafeNormal();
	Glass.Up=Vertical.GetSafeNormal();
	Glass.Size={Horizontal.Size(),Vertical.Size()};
	auto* Live=UMaterialInstanceDynamic::Create(Parent,Model);
	if(!Live || Glass.Size.GetMin()<1.) return {};
	Live->SetVectorParameterValue(TEXT("Centre"),FLinearColor(Glass.Centre.X,Glass.Centre.Y,Glass.Centre.Z,1));
	Live->SetVectorParameterValue(TEXT("Across"),FLinearColor(Glass.Across.X,Glass.Across.Y,Glass.Across.Z,Glass.Size.X));
	Live->SetVectorParameterValue(TEXT("Up"),FLinearColor(Glass.Up.X,Glass.Up.Y,Glass.Up.Z,Glass.Size.Y));

	// Keep dynamic overrides alive while off the model. Returning to a blacked-out display
	// leaves the outage's own replacement in place.
	struct FBinding
	{
		TWeakObjectPtr<UStaticMeshComponent> Model;
		TStrongObjectPtr<UMaterialInstanceDynamic> Live;
		TStrongObjectPtr<UMaterialInterface> Prior;
		int32 Slot=INDEX_NONE;
	};
	auto Binding=MakeShared<FBinding>();
	Binding->Model=Model; Binding->Slot=Slot; Binding->Live.Reset(Live);
	if(Model->OverrideMaterials.IsValidIndex(Slot)) Binding->Prior.Reset(Model->OverrideMaterials[Slot].Get());
	Glass.SetPicture=[Binding](UTextureRenderTarget2D* Picture)
	{
		auto* Object=Binding->Model.Get();
		if(!Object) return;
		if(Picture)
		{
			Binding->Live->SetTextureParameterValue(TEXT("Picture"),Picture);
			Object->SetMaterial(Binding->Slot,Binding->Live.Get());
		}
		else if(Object->GetMaterial(Binding->Slot)==Binding->Live.Get())
			Object->SetMaterial(Binding->Slot,Binding->Prior.Get());
	};
	return Glass;
}
