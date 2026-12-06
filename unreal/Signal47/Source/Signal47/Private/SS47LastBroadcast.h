#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

namespace S47LastBroadcast
{
	// The floor owns one of these for the broadcast. Opening a tool never moves the walker.
	struct FStudio
	{
		TSharedPtr<SWidget> Panel;
		TFunction<bool(FName)> Use;
		TFunction<FString()> Objective;
		TFunction<void(int32)> Tape;
		TFunction<void(int32)> Zone;
		TFunction<bool(bool)> MayShop;
		TFunction<bool(bool)> BeginShop;
		TFunction<void(bool,bool)> StoreReturn;
		TFunction<bool()> MayAuditTape;
		TFunction<void()> TickFloor;
	};
	FStudio MakeStudio(TFunction<void()> Exit,TFunction<void()> PutDown);
	bool SelfTest();
}
