#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

namespace S47LastBroadcast
{
	using FExplore = TFunction<void(TFunction<void(int32)>)>;
	using FStore = TFunction<void(bool,TFunction<void(bool)>,TFunction<void(int32)>)>;
	TSharedRef<SWidget> Make(TFunction<void()> Exit, TFunction<void(FName)> View = {}, FExplore Explore = {}, FStore Store = {});
	bool SelfTest();
}
