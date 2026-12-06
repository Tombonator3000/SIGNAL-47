#pragma once
#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

class AS47Walker;
class ACameraActor;
namespace S47ArchiveWalk
{
 bool Active();
 TSharedRef<SWidget> Make(AS47Walker* Walker, ACameraActor* Camera, TFunction<void(int32)> Return, TFunction<void()> Exit);
}
