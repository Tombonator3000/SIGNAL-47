#include "S47OfficePapers.h"

#include "S47Office.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47OfficePapers, Log, All);

const TArray<FString>& FS47OfficePapers::Ids()
{
	static const TArray<FString> All = []
	{
		TArray<FString> Out = {TEXT("EV_DALE_INDEX"), TEXT("EV_DALE_CLIPPINGS"), TEXT("EV_DALE_NOTE"), TEXT("EV_DALE_CONTACT")};
		Out.Append(FS47Office::LibraryDocumentIds());
		return Out;
	}();
	return All;
}

void FS47OfficePapers::Fill()
{
	if (bFilled) return;
	bFilled = true;
	// A pack of its own, read once and let go: only the eleven papers are kept.
	FS47EveningPack Source;
	FString Error;
	if (!Source.Initialize(Error))
	{
		UE_LOG(LogS47OfficePapers, Error, TEXT("S47: office papers: %s"), *Error);
		return;
	}
	for (const FString& Id : Ids())
		if (const FS47EveningDocument* Doc = Source.FindDocument(Id)) Papers.Add(Id, *Doc);
	UE_LOG(LogS47OfficePapers, Display, TEXT("S47: office papers: %d of %d from the evening pack data, held by Freeform"), Papers.Num(), Ids().Num());
}

const FS47EveningDocument* FS47OfficePapers::Find(const FString& Id)
{
	Fill();
	return Papers.Find(Id);
}

int32 FS47OfficePapers::Num()
{
	Fill();
	return Papers.Num();
}

bool FS47OfficePapers::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&Lines, &bOk](bool bValue, const TCHAR* Why)
	{
		Lines.Add(FString(bValue ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("office papers: ") + Why);
		bOk &= bValue;
	};
	FS47OfficePapers Held;
	FS47EveningPack Pack;
	FString Error;
	const bool bPack = Pack.Initialize(Error);
	bool bSame = bPack && Ids().Num() == 11;
	for (const FString& Id : Ids())
	{
		const FS47EveningDocument* Mine = Held.Find(Id);
		const FS47EveningDocument* Theirs = bPack ? Pack.FindDocument(Id) : nullptr;
		bSame &= Mine && Theirs && Mine->Id == Id && Theirs->Id == Id && Mine->Title == Theirs->Title && Mine->Kind == Theirs->Kind &&
			Mine->Stamp == Theirs->Stamp && Mine->Body == Theirs->Body && !Mine->Body.IsEmpty();
	}
	Check(bSame, TEXT("Freeform's holder (no evening host) has the eleven Freeform's office opens, the four on the desk and the seven private ones, under the same ids and word for word as the evening pack's"));
	Check(Held.Num() == 11 && !Held.Find(TEXT("EV_HANDOVER")) && bPack && Pack.FindDocument(TEXT("EV_HANDOVER")) && !Held.Find(FString()),
		TEXT("and only those: the evening's other papers (EV_HANDOVER) stay with the Story evening"));
	return bOk;
}
