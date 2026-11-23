#pragma once
#include "CoreMinimal.h"
#include "S47EveningPack.h"

// STORY-OUT-20261123 (slice 5): Dale's papers in Freeform's office, held outside the Story evening's host (FS47Evening). Freeform's
// office opened them from that host's pack (M->Evening->Pack.FindDocument in FS47Office's OpenDocument, OpenLibrary and the notebook
// copies put back when a save opens). Now it opens them from here: the same eleven papers (the four on the desk, EV_DALE_INDEX,
// EV_DALE_CLIPPINGS, EV_DALE_NOTE and EV_DALE_CONTACT, and the seven private ones, FS47Office::LibraryDocumentIds), read from the same
// authored pack data (EveningPackData.inl, through FS47EveningPack::Initialize) under the same ids, word for word. Saves, the office's
// "readDocuments" and the notebook's copies (FS47Doc ids) hold as they were.
// Held by FS47FreeformSession::OfficePapers (made with the session). Filled once, on the first paper asked for; nothing after that
// allocates. Nothing saved. The old Story evening still opens its own pack's (S47Office.cpp, DalePaper).
class SIGNAL47_API FS47OfficePapers
{
public:
	// One of the eleven, or null: another id, or pack data that would not read (logged once, as FS47Evening's constructor logs it).
	const FS47EveningDocument* Find(const FString& Id);
	// How many of the eleven it holds (fills it first).
	int32 Num();
	// The eleven ids: the desk's four, then FS47Office::LibraryDocumentIds' seven.
	static const TArray<FString>& Ids();
	static bool SelfTest(TArray<FString>& Lines);

private:
	TMap<FString, FS47EveningDocument> Papers;
	bool bFilled = false;
	void Fill();
};
