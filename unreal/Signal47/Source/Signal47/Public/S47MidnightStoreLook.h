#pragma once
#include "CoreMinimal.h"

class US47Main;
class FS47MidnightBackrooms;

// Local practicals and sounds used by the Caliche clerk, removed at clock-out.
// BACKROOMS-3A E2: the five battery emergency lights moved to FS47MidnightBackrooms (built in every mode); SetPower and PowerMatches
// forward to the back rooms the station hands to Start.
class FS47MidnightStoreLook
{
public:
	void Start(US47Main* Main,FS47MidnightBackrooms* Rooms);
	void SetPower(US47Main* Main,bool bPowered);
	void Stop(US47Main* Main);
	bool PowerMatches(bool bPowered) const;
	void BagSound(US47Main* Main) const;
	void SaleSound(US47Main* Main) const;

private:
	FS47MidnightBackrooms* Rooms=nullptr;
};
