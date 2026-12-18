#pragma once

#include "CoreMinimal.h"

class US47UI;

// Shared panels still used in Freeform / Night Shift (retired Story-only chapter panels removed in Fase D4).
namespace S47Panels
{
	// ---------- wet bench ----------
	// Step: 0 sealed (load), 1 in the tank (wait), 2 transfer to the fixer, 3 collect. A non-empty
	// Empty says why there is nothing to do.
	SIGNAL47_API void WetBench(US47UI* UI, const FString& Frame, int32 Step, const FString& Empty, TFunction<void()> OnAct);

	// What a panel that draws itself again gives back ({ refresh }).
	struct FPanelHandle { TFunction<void()> Refresh; };

	/** core/portraits.ts portraitOf(who): the art name of whoever speaks under this name, or '' */
	SIGNAL47_API FString PortraitOf(const FString& Who);

	// ---------- the signal processor on the control room rack ----------
	struct FDecoderView
	{
		FString Tape;
		FString Mode = TEXT("harmonized"); // 'raw' | 'harmonized'
		double Pitch = 0, Stretch = 2, Space = 0.6;
		bool bPlaying = false;
		TFunction<int32()> Current;        // which pulse sounds (0..10), -1 between
		// (Unreal only: the ANSWER row, S47DecoderDesk.h) the last keys pressed, and the processor
		// giving the answer back (the keys are dead meanwhile)
		TArray<int32> Keys;
		bool bAnswering = false;
		// (Unreal only) T. Vega's page: still under the spare reel (the small text says someone leaves
		// papers there), or read (the ANSWER row's faint header ties his page to the keys)
		bool bPageThere = false, bPageRead = false;
	};
	struct FDecoderPanel
	{
		TFunction<FDecoderView()> View;
		TFunction<void(const FString& M)> OnMode;              // 'raw' | 'harmonized'
		TFunction<void(const FString& K, double V)> OnParam;   // 'pitch' | 'stretch' | 'space'
		TFunction<void(bool bPlay)> OnPlay;
		TFunction<void(int32 K)> OnKey;                        // (Unreal only) the ANSWER row's keys, 1 to 7
		bool bOnDesk = false;                                  // (Unreal only) the bought unit on the desk, not the rack
		TFunction<void()> OnClose;
	};
	SIGNAL47_API FPanelHandle DecoderPanel(US47UI* UI, const FDecoderPanel& O);
	/** The scope's bars (the eleven pulses of one group cycle): x, height, both in the canvas's 640 x 120 (tests). */
	SIGNAL47_API void DecoderScopeBar(int32 I, const FString& Mode, double H, double& OutX, double& OutHh);
}
