#pragma once

#include "CoreMinimal.h"

class SWidget;

// OPS-READ-20261117 (Tom, d98: every paper read on the OPS PC left the PC): a paper opened from a station screen (SS47ScreenView: OPS,
// receiver, tracking, array, maintenance) lies over it, and the screen waits under it on its page and scroll, its camera at the glass.
// The paper put down by itself (Esc, PUT IT DOWN, use, B) gives the screen back; any other close (the game's UI.close, another panel)
// takes the screen away with it, as before. Pure bookkeeping, so the self test can run it without a viewport.
struct SIGNAL47_API FS47ScreenUnder
{
	TSharedPtr<SWidget> Screen;
	TFunction<void()> Closed;
	static bool IsScreen(const TSharedPtr<SWidget>& W);
	/** What a modal's close does (AS47HUD::CloseModal): nothing more, the screen under it back, or the screen closed with it. */
	enum class EClose : uint8 { Plain, BackToScreen, ScreenToo };
	static EClose OnClose(bool bSwapping, bool bPutDown, bool bHolds)
	{
		if (bSwapping || !bHolds) return EClose::Plain;
		return bPutDown ? EClose::BackToScreen : EClose::ScreenToo;
	}
	bool Holds() const { return Screen.IsValid(); }
	/** A paper is opening over Modal: a screen is kept under it (Modal empties; its close waits with it). False: nothing kept. */
	bool Park(TSharedPtr<SWidget>& Modal, TFunction<void()>& ModalClosed);
	/** The paper was put down by itself: the screen is the modal again, with its own close. */
	bool Restore(TSharedPtr<SWidget>& Modal, TFunction<void()>& ModalClosed);
	/** Any other close: the screen goes (Removed: the widget, to take off the viewport); returns its close, to be called. */
	TFunction<void()> Drop(TSharedPtr<SWidget>& Removed);
	static bool SelfTest(TArray<FString>& Lines);
};
