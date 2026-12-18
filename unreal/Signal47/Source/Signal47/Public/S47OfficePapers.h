#pragma once
#include "CoreMinimal.h"

struct FS47OfficePaper
{
	FString Id;
	FString Title;
	FString Kind;
	FString Stamp;
	TArray<FString> Body;
};

// Freeform's own holder for Dale's eleven office papers (the four on the desk, EV_DALE_INDEX, EV_DALE_CLIPPINGS, EV_DALE_NOTE and
// EV_DALE_CONTACT, and the seven private ones, FS47Office::LibraryDocumentIds), read directly from EveningPackData.inl under the same
// ids. Held by FS47FreeformSession::OfficePapers. Filled once, on the first paper asked for; nothing after that allocates. Nothing saved.
class SIGNAL47_API FS47OfficePapers
{
public:
	// One of the eleven, or null: another id, or pack data that would not read.
	const FS47OfficePaper* Find(const FString& Id);
	// How many of the eleven it holds (fills it first).
	int32 Num();
	// The eleven ids: the desk's four, then FS47Office::LibraryDocumentIds' seven.
	static const TArray<FString>& Ids();
	static bool SelfTest(TArray<FString>& Lines);

private:
	TMap<FString, FS47OfficePaper> Papers;
	bool bFilled = false;
	void Fill();
};
