#include "S47Nosebleed.h"
#include "HAL/IConsoleManager.h"

namespace S47NosebleedLocal
{
	TAutoConsoleVariable<int32> CVarNosebleed(TEXT("s47.body.Nosebleed"), 1,
		TEXT("N-73: for three nights after being taken the nose bleeds again, once a night, when a figure is seen within 25 m or strange lights come within reach. A field record (the taking's blood line), a sample for an hour, rust drops on the notebook's open page for two nights. 0: none of it."));
}

bool S47Nosebleed::On() { return S47NosebleedLocal::CVarNosebleed.GetValueOnAnyThread() != 0; }

double S47Nosebleed::ClockOf(const FString& K)
{
	FString Day, At;
	if (!IsKey(K) || !K.RightChop(6).Split(TEXT("-"), &Day, &At) || At.IsEmpty() || !At.IsNumeric()) return -1.;
	return FCString::Atod(*At);
}

FString S47Nosebleed::Line() { return TEXT("There is dried blood under my nose, and it is not sore."); }

bool S47Nosebleed::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool B, const TCHAR* Why) { bOk &= B; Lines.Add(FString::Printf(TEXT("%s nosebleed: %s"), B ? TEXT("PASS") : TEXT("FAIL"), Why)); };
	Check(!BleedDue(0, 5, true, false) && !BleedDue(4, 4, true, false) && BleedDue(4, 5, true, false) && BleedDue(4, 7, true, false) && !BleedDue(4, 8, true, false),
		TEXT("it bleeds the 1st to 3rd night after the taking, never the taking's own night, never with no taking"));
	Check(!BleedDue(4, 6, false, false) && !BleedDue(4, 6, true, true) && BleedDue(4, 6, true, false), TEXT("only when something is near, and once a night"));
	Check(NearFigure(TEXT("figure"), true, 12.) && NearFigure(TEXT("cryptid"), true, 25.) && !NearFigure(TEXT("figure"), true, 26.) && !NearFigure(TEXT("figure"), false, 5.)
		&& !NearFigure(TEXT("place"), true, 5.) && !NearFigure(TEXT("figure"), true, -1.), TEXT("a seen figure within 25 m counts; a glimpse, a far one and a place do not"));
	Check(Key(13, 1168000.4) == TEXT("bleed-13-1168000") && IsKey(Key(2, 5.)) && !IsKey(TEXT("taken-2-5")) && FMath::IsNearlyEqual(ClockOf(Key(13, 1168000.)), 1168000.) && ClockOf(TEXT("taken-2-5")) < 0. && ClockOf(TEXT("bleed-x")) < 0.,
		TEXT("the key carries the day and the clock; only a bleed key reads as one"));
	Check(Line().Contains(TEXT("dried blood under my nose")) && !Line().ToLower().Contains(TEXT("alien")), TEXT("the line is the taking's own blood line, so the sample system finds it"));
	Check(Shown(7, 7) && Shown(7, 8) && !Shown(7, 9) && !Shown(7, 6) && !Shown(0, 1), TEXT("the notebook shows the drops tonight and the night after"));
	return bOk;
}
