#pragma once
#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

class AS47Walker;
class ACameraActor;
namespace S47ArchiveWalk
{
 bool Active();
 TSharedRef<SWidget> Make(AS47Walker* Walker, ACameraActor* Camera, TFunction<void(int32)> Return, TFunction<void()> Exit);

 TSharedRef<SWidget> MakeStudio(AS47Walker* Walker, ACameraActor* Camera,
  TFunction<void(FName)> AtStation, TFunction<void(int32)> HeardTape,
  TFunction<FString()> Objective, TFunction<void()> TickFloor, TFunction<void()> Exit);
 void ResumeStudio(const TSharedRef<SWidget>& Studio, bool bArchiveEnabled, bool bShopEnabled);
 void SuspendStudio(const TSharedRef<SWidget>& Studio);
 void FinishStudio(const TSharedRef<SWidget>& Studio);
}
