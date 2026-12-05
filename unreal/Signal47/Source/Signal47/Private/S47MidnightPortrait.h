#pragma once

#include "S47Image.h"

namespace S47MidnightPortrait
{
	inline UTexture2D* CountyPhoto(int32 Account)
	{
		static const TCHAR* const Portraits[] = {
			TEXT("portrait_caliche_shift_attendant"), TEXT("portrait_caliche_shift_deputy"), TEXT("portrait_caliche_shift_earl"),
			TEXT("portrait_caliche_shift_nora"), TEXT("portrait_caliche_shift_patron"), TEXT("portrait_caliche_shift_radio_woman"),
			TEXT("portrait_caliche_shift_souvenir_man"), TEXT("portrait_caliche_shift_waitress")
		};
		return Account >= 0 && Account < UE_ARRAY_COUNT(Portraits) ? S47Image::Art(Portraits[Account]) : nullptr;
	}
}
