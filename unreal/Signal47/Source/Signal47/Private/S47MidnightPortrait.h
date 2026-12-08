#pragma once

#include "S47Image.h"
#include "S47MidnightLocals40.h" // LOCALS40

namespace S47MidnightPortrait
{
	inline UTexture2D* CountyPhoto(int32 Account)
	{
		// LOCALS40 (s47.caliche.Locals40): the photo taken in the game of the figure itself; null (switch off, no capture): the painted one.
		if (UTexture2D* Taken = S47MidnightLocals40::CountyPhoto(Account)) return Taken;
		// A new local without a photo: the county's neutral card, never another person's painted portrait.
		if (Account >= S47MidnightLocals40::OldCount && Account < S47MidnightLocals40::Count) return S47MidnightLocals40::NoPhotoCard();
		static const TCHAR* const Portraits[] = {
			TEXT("portrait_caliche_shift_attendant"), TEXT("portrait_caliche_shift_deputy"), TEXT("portrait_caliche_shift_earl"),
			TEXT("portrait_caliche_shift_nora"), TEXT("portrait_caliche_shift_patron"), TEXT("portrait_caliche_shift_radio_woman"),
			TEXT("portrait_caliche_shift_souvenir_man"), TEXT("portrait_caliche_shift_waitress")
		};
		return Account >= 0 && Account < UE_ARRAY_COUNT(Portraits) ? S47Image::Art(Portraits[Account]) : nullptr;
	}
}
