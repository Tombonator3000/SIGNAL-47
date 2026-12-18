// core/npcDialogue.ts
#include "S47NpcDialogue.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

// VOICE-OUT-3 (Tom 9 November 2026): the web version's bacall (N. Vega), price (THE LINE) and lynch (the
// souvenir man) are clones of real people's voices and are gone. N. Vega, the line and the souvenir man
// have no voice role here; their lines are text, as every unrecorded line is (FS47RadioVoice::RetiredVoices).
// VOICE-CLONES-20261122 (Tom 22 November, A5: "sterling Stack og Stanton må fjernes"): the attendant's stanton and the deputy's
// stack were clones too and are gone with the ensemble bank. No role has a voice now; the attendant's and the deputy's lines are
// text until a designed voice of the game's own (as dale_de_design and radiohost are) has a role here.
// VOICE-DESIGNED-20261123: the townsfolk of Caliche have their own designed voices now (OmniVoice voice design from attributes only,
// no recording of any real person; Narrative/TownVoices), in the bank townvoices (FS47RadioVoice kind ensemble). The key is the voice
// in that bank and the person's id in FS47Caliche; the value the speaker whose lines it says. Lines that were text get a voice; no
// voiced line changes. A reply with a line that has no take stays text as a whole.
const TMap<FString, FString>& FS47NpcDialogue::CharacterSpeakers()
{
	static const TMap<FString, FString> Speakers = { { TEXT("deputy"), TEXT("THE DEPUTY") }, { TEXT("attendant"), TEXT("THE ATTENDANT") },
		{ TEXT("radio_woman"), TEXT("THE WOMAN") }, { TEXT("souvenir_man"), TEXT("THE SOUVENIR MAN") } };
	return Speakers;
}
const TMap<FString, FString>& FS47NpcDialogue::CharacterLabels()
{
	static const TMap<FString, FString> Labels = { { TEXT("deputy"), TEXT("The deputy") }, { TEXT("attendant"), TEXT("The gas attendant") },
		{ TEXT("radio_woman"), TEXT("The woman at the laundromat") }, { TEXT("souvenir_man"), TEXT("The souvenir man") } };
	return Labels;
}
TArray<FS47DialogueLine> FS47NpcDialogue::CharacterLines(const FString& Voice, const TArray<FS47DialogueLine>& Lines)
{
	const FString Speaker = FS47RadioVoice::RetiredVoice(Voice) ? FString() : CharacterSpeakers().FindRef(Voice);
	TArray<FS47DialogueLine> Out;
	for (const auto& Line : Lines) if (!Speaker.IsEmpty() && Line.Who == Speaker) Out.Add(Line);
	return Out;
}
FS47NpcDialogue::FS47NpcDialogue(US47Audio* Audio) : FS47RecordedDialogue(Audio, TEXT("ensemble"), [](const FS47DialogueInput& Input, FS47RadioVoice& Bank) -> TOptional<TArray<FS47RadioClip>>
{
	const auto Speech = CharacterLines(Input.Voice, Input.Lines);
	if (Speech.IsEmpty()) return {};
	TArray<FS47RadioClip> Clips;
	for (const auto& Line : Speech)
	{
		const auto Found = Bank.Resolve(Line.Text, 0, Input.Voice);
		if (!Found) return {};
		Clips.Append(*Found);
	}
	return Clips;
}) {}

ES47DialogueState FS47NpcDialogue::StateOf(const FString& S)
{
	return S == TEXT("loading") ? ES47DialogueState::Loading : S == TEXT("playing") ? ES47DialogueState::Playing : S == TEXT("error") ? ES47DialogueState::Error : ES47DialogueState::Idle;
}

void FS47NpcDialogue::Play(const FString& Voice, const TArray<FS47DialogueLine>& Lines, TFunction<void(ES47DialogueState)> OnState)
{
	Play(FS47DialogueInput{ Voice, Lines }, OnState ? FNotify([OnState](const FString& S) { OnState(StateOf(S)); }) : FNotify());
}

bool FS47NpcDialogue::NoraQuote(const FString& Text, FString& Out)
{
	static const FString Head = TEXT("N. VEGA: \"");
	if (!Text.StartsWith(Head, ESearchCase::CaseSensitive) || !Text.EndsWith(TEXT("\"")) || Text.Len() < Head.Len() + 1) return false;
	Out = Text.Mid(Head.Len(), Text.Len() - Head.Len() - 1);
	return true;
}

bool FS47NpcDialogue::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bCond, const TCHAR* What) { Lines.Add(FString(bCond ? TEXT("ok npcDialogue: ") : TEXT("FAIL npcDialogue: ")) + What); bOk &= bCond; };
	const TArray<FS47DialogueLine> Speech = { {TEXT("YOU"), TEXT("You.")}, {TEXT("THE ATTENDANT"), TEXT("Cold one tonight.")}, {TEXT("N. VEGA"), TEXT("Nora.")}, {TEXT("THE LINE"), TEXT("The line.")}, {TEXT(""), TEXT("An aside.")} };
	// VOICE-CLONES-20261122: the old clones' names have no role, the attendant's and the deputy's among them.
	// VOICE-DESIGNED-20261123: the designed townsfolk voices do, each speaking only its own speaker's lines.
	const auto A = CharacterLines(TEXT("attendant"), Speech);
	Check(CharacterLines(TEXT("stanton"), Speech).IsEmpty() && CharacterLines(TEXT("stack"), Speech).IsEmpty() && CharacterLines(TEXT("lynch"), Speech).IsEmpty()
		&& CharacterLines(TEXT("other"), Speech).IsEmpty() && Label(TEXT("stack")).IsEmpty() && Speaker(TEXT("stanton")).IsEmpty(),
		TEXT("no voice role for a clone's name (stanton, stack, lynch)"));
	Check(A.Num() == 1 && A[0].Who == TEXT("THE ATTENDANT") && CharacterLines(TEXT("deputy"), Speech).IsEmpty() && CharacterSpeakers().Num() == 4
		&& Speaker(TEXT("deputy")) == TEXT("THE DEPUTY") && Speaker(TEXT("radio_woman")) == TEXT("THE WOMAN") && Speaker(TEXT("souvenir_man")) == TEXT("THE SOUVENIR MAN")
		&& Label(TEXT("deputy")) == TEXT("The deputy") && CharacterLabels().Num() == 4,
		TEXT("the designed townsfolk voices (deputy, attendant, radio_woman, souvenir_man) speak only their own speaker's lines"));
	// VOICE-OUT-3: no role, bank or catalog clip carries a retired voice, and N. Vega and the line are text only
	// (the souvenir man's lynch clone is gone; his designed voice is the role souvenir_man)
	bool bRoles = true;
	for (const auto& Pair : CharacterSpeakers()) bRoles &= !FS47RadioVoice::RetiredVoice(Pair.Key) && Pair.Value != TEXT("N. VEGA") && Pair.Value != TEXT("THE LINE");
	for (const auto& Pair : CharacterLabels()) bRoles &= !FS47RadioVoice::RetiredVoice(Pair.Key);
	for (const FString& Retired : FS47RadioVoice::RetiredVoices()) bRoles &= CharacterLines(Retired, Speech).IsEmpty() && Label(Retired).IsEmpty();
	Check(bRoles && FS47RadioVoice::RetiredVoices().Num() == 8 && FS47RadioVoice::RetiredVoice(TEXT("Bacall")) && FS47RadioVoice::RetiredVoice(TEXT("price")) && FS47RadioVoice::RetiredVoice(TEXT("LYNCH"))
		&& FS47RadioVoice::RetiredVoice(TEXT("stack")) && FS47RadioVoice::RetiredVoice(TEXT("Stanton")) && FS47RadioVoice::RetiredVoice(TEXT("serling")) && FS47RadioVoice::RetiredVoice(TEXT("serling-intro"))
		&& !FS47RadioVoice::RetiredVoice(TEXT("radiohost")) && !FS47RadioVoice::RetiredVoice(TEXT("dale")) && !FS47RadioVoice::RetiredVoice(TEXT("radiocast")),
		TEXT("no voice role is a retired bank (bacall, price, lynch, kinski, stack, stanton, serling, serling-intro); the designed banks are not retired"));
	{
		// the build's own tables (Scripts/audio-raw.py): no bank, role or character index with a retired name. VOICE-CLONES-20261122:
		// the names retired that day (stack, stanton, serling, serling-intro) may still be in a Content tree imported before it (the
		// gate's editor run reads the main copy's): nothing reads them any more (RetiredVoice), so there they are told, not failed, and
		// Scripts/audio-raw.py --prune-retired takes them out (package-linux.sh runs it before every cook; distribute-linux.py refuses
		// a package that still has them). The older names fail as before.
		const FString Raw = FPaths::ProjectContentDir() / TEXT("Audio/Raw");
		FString Bad, Stale, Text;
		auto Note = [&Bad, &Stale](const FString& Name, const FString& What)
		{
			static const TSet<FString> Later = { TEXT("stack"), TEXT("stanton"), TEXT("serling"), TEXT("serling-intro") };
			(Later.Contains(Name.ToLower()) ? Stale : Bad) += What + TEXT(" ");
		};
		TSharedPtr<FJsonObject> J;
		const bool bVoices = FFileHelper::LoadFileToString(Text, *(Raw / TEXT("voices.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) && J.IsValid();
		if (bVoices) for (const auto& Bank : J->Values)
		{
			const FString BankName(Bank.Key.ToView());
			if (FS47RadioVoice::RetiredVoice(BankName)) Note(BankName, BankName);
			const TSharedPtr<FJsonObject>* B = nullptr; const TSharedPtr<FJsonObject>* Cat = nullptr; const TArray<TSharedPtr<FJsonValue>>* Clips = nullptr;
			if (!Bank.Value->TryGetObject(B) || !B || !(*B)->TryGetObjectField(TEXT("catalog"), Cat) || !Cat || !(*Cat)->TryGetArrayField(TEXT("clips"), Clips) || !Clips) continue;
			TSet<FString> Told;
			for (const auto& V : *Clips)
			{
				FString Who; const TSharedPtr<FJsonObject> O = V->AsObject();
				if (O && O->TryGetStringField(TEXT("voice"), Who) && FS47RadioVoice::RetiredVoice(Who) && !Told.Contains(Who.ToLower())) { Told.Add(Who.ToLower()); Note(Who, BankName + TEXT("/") + Who); }
			}
		}
		const bool bIndex = FFileHelper::LoadFileToString(Text, *(Raw / TEXT("index.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) && J.IsValid();
		const TSharedPtr<FJsonObject>* Character = nullptr;
		if (bIndex && J->TryGetObjectField(TEXT("character"), Character) && Character)
			for (const auto& V : (*Character)->Values) { const FString Who(V.Key.ToView()); if (FS47RadioVoice::RetiredVoice(Who)) Note(Who, TEXT("index/") + Who); }
		if (bVoices || bIndex)
		{
			Check(Bad.IsEmpty(), *(TEXT("Audio/Raw has no retired voice bank (bacall, price, lynch, kinski)") + (Bad.IsEmpty() ? FString() : TEXT(": ") + Bad)));
			if (!Stale.IsEmpty()) Lines.Add(TEXT("INFO npcDialogue: Audio/Raw still has the voice clones retired on 22 November, read by nothing: ") + Stale + TEXT("(Scripts/audio-raw.py --prune-retired; package-linux.sh prunes them before the cook)"));
		}
		else Lines.Add(TEXT("INFO npcDialogue: no Audio/Raw/voices.json or index.json in this build; the retired-voice check of the tables is skipped"));
	}
	return bOk;
}
