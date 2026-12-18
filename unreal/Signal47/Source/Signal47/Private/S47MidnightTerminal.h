#pragma once
#include "Engine/TextureRenderTarget2D.h"
#include "SS47ScreenView.h"

class UStaticMeshComponent;
class SEditableTextBox;
namespace S47MidnightTerminal
{
	bool ControlsSelfTest();
	TSharedRef<SWidget> SearchKeyboard(TSharedRef<SEditableTextBox> Entry, TFunction<void()> Search);
	TOptional<FS47MountedCrt> Glass(UStaticMeshComponent* Model);
}
