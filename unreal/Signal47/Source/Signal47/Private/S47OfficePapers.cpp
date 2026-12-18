#include "S47OfficePapers.h"

#include "Dom/JsonObject.h"
#include "S47Office.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#include "../../../../Narrative/EveningShift/generated/EveningPackData.inl"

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
	TSharedPtr<FJsonObject> Root;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S47EveningPackJson), Root) || !Root.IsValid())
	{
		UE_LOG(LogS47OfficePapers, Error, TEXT("S47: office papers: Evening pack JSON could not be decoded"));
		return;
	}
	const TArray<FString>& Wanted = Ids();
	for (const auto& ModValue : Root->GetArrayField(TEXT("modules")))
	{
		const auto Module = ModValue->AsObject();
		if (!Module.IsValid()) continue;
		for (const auto& DocValue : Module->GetArrayField(TEXT("documents")))
		{
			const auto Json = DocValue->AsObject();
			if (!Json.IsValid()) continue;
			const FString Id = Json->GetStringField(TEXT("id"));
			if (!Wanted.Contains(Id)) continue;
			FS47OfficePaper Doc;
			Doc.Id = Id;
			Doc.Title = Json->GetStringField(TEXT("title"));
			Doc.Kind = Json->GetStringField(TEXT("kind"));
			Doc.Stamp = Json->GetStringField(TEXT("stamp"));
			for (const auto& Line : Json->GetArrayField(TEXT("body"))) Doc.Body.Add(Line->AsString());
			Papers.Add(Id, MoveTemp(Doc));
		}
	}
	UE_LOG(LogS47OfficePapers, Display, TEXT("S47: office papers: %d of %d from the evening pack data, held by Freeform"), Papers.Num(), Wanted.Num());
}

const FS47OfficePaper* FS47OfficePapers::Find(const FString& Id)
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
	bool bSame = Ids().Num() == 11;
	for (const FString& Id : Ids())
	{
		const FS47OfficePaper* Mine = Held.Find(Id);
		bSame &= Mine && Mine->Id == Id && !Mine->Title.IsEmpty() && !Mine->Body.IsEmpty();
	}
	Check(bSame, TEXT("Freeform's holder owns the eleven office papers (four on the desk and seven private ones) with valid id, title and body"));
	Check(Held.Num() == 11 && !Held.Find(TEXT("EV_HANDOVER")) && !Held.Find(FString()),
		TEXT("and only those eleven (no EV_HANDOVER or empty id)"));
	return bOk;
}
