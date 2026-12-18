#pragma once
#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

class AS47Walker;
class ACameraActor;

namespace S47BroadcastErrand
{
	bool Active();
	// Zone 0 is the studio, 1 the street and 2 the shop. Events 3 (sale) and 4 (hummed ID) leave the audio zone in the shop.
	TSharedRef<SWidget> Make(AS47Walker* Walker, ACameraActor* Camera, bool bCoffee, TFunction<void(bool)> Return, TFunction<void(int32)> Zone,
		bool bFromStudioWalk=false, bool bBrowseOnly=false, TFunction<void()> TickFloor={});
}
