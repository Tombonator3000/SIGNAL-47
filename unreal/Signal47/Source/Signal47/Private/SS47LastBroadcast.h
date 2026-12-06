#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

namespace S47LastBroadcast
{
	TSharedRef<SWidget> Make(TFunction<void()> Exit, TFunction<void(FName)> View = {});
	bool SelfTest();
}
