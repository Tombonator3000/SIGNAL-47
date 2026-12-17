#include "S47MessageQueue.h"
#include "S47GameStyle.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

static TAutoConsoleVariable<int32> CVarUiQuietRoute(TEXT("s47.ui.QuietRoute"), 1,
	TEXT("ATMOS-01: 1 = quieter HUD route in Freeform (no unrelated-topic merging, drop stale advice on context change, stop extra narration/hints at source); 0 = legacy behaviour."),
	ECVF_Default);
static TAutoConsoleVariable<int32> CVarUiTextAudit(TEXT("s47.ui.TextAudit"), 0,
	TEXT("ATMOS-01 diagnostic: 1 = log HUD text audit events and end-of-run summary (also enabled by -S47UiTextAudit)."),
	ECVF_Default);

bool S47UiQuiet::Enabled()
{
	FString Arg;
	if (FParse::Value(FCommandLine::Get(), TEXT("S47QuietRoute="), Arg))
	{
		return FCString::Atoi(*Arg) != 0;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("S47QuietRoute"))) return true;
	return CVarUiQuietRoute.GetValueOnAnyThread() != 0;
}

bool S47UiQuiet::TextAuditEnabled()
{
	FString Arg;
	if (FParse::Value(FCommandLine::Get(), TEXT("S47UiTextAudit="), Arg))
	{
		return FCString::Atoi(*Arg) != 0;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("S47UiTextAudit"))) return true;
	return CVarUiTextAudit.GetValueOnAnyThread() != 0;
}

// MSG-ONE-20261109: see the header.

FString FS47MessageQueue::Speaker(const FString& Text)
{
	FString Who, Line;
	S47Game::SplitCaption(Text, Who, Line);
	if (Who.IsEmpty()) return FString();
	// the heads somebody speaks under; a sign or a station's name before a colon ("CALICHE GAS STATION: ", "PHOTO LAB: ") is not one
	static const TCHAR* const Heads[] = { TEXT("WALKIE"), TEXT("DALE"), TEXT("CB"), TEXT("RADIO"), TEXT("KOB"), TEXT("1420"), TEXT("WARD"), TEXT("DR. WARD"),
		TEXT("NORA"), TEXT("N. VEGA"), TEXT("THE LINE"), TEXT("YOU"), TEXT("TOMÁS"), TEXT("TOMAS"), TEXT("EARL") };
	const FString Up = Who.ToUpper();
	for (const TCHAR* H : Heads)
	{
		const int32 N = FCString::Strlen(H);
		if (Up.StartsWith(H) && (Up.Len() == N || !FChar::IsAlnum(Up[N]))) return Who;
	}
	// anyone else whose words are quoted ("THE WAITRESS: \"...\"")
	const FString Said = Line.TrimStart();
	if (Said.StartsWith(TEXT("\"")) || Said.StartsWith(TEXT("“"))) return Who;
	return FString();
}

FS47MessageQueue::EPri FS47MessageQueue::Classify(const FString& Text, bool bSound)
{
	// TEXT-CALM-20261115: an instrument's reading (the counter, the needle, the bearing slip) is below speech and above a thought; a
	// line of real danger comes through US47UI::Alert. A thought starts with S47Thought::Mark ("~ ", S47UI.h).
	if (Text.StartsWith(TEXT("COUNTER / ")) || Text.StartsWith(TEXT("NEEDLE / ")) || Text.StartsWith(TEXT("BEARING SLIP / "))) return EPri::Instrument;
	if (Text.StartsWith(TEXT("~ "))) return EPri::Thought;
	const FString Who = Speaker(Text).ToUpper();
	if (!Who.IsEmpty())
	{
		// "WALKIE 1, DALE", "DALE": his; any other speaker is the CB's, the radio's or the telephone's
		TArray<FString> Words;
		Who.Replace(TEXT(","), TEXT(" ")).ParseIntoArrayWS(Words);
		return Words.Contains(TEXT("DALE")) ? EPri::Dale : EPri::Radio;
	}
	return bSound ? EPri::Radio : EPri::Hint;
}

namespace S47MessageQueueLocal
{
	// TOM-1127-19: what a line says without the speaker's head or a desk's ("WALKIE 1, DALE: ", "OPS: ")
	FString BodyOf(const FString& Text)
	{
		FString Who, Line;
		S47Game::SplitCaption(Text, Who, Line);
		if (!Who.IsEmpty()) return Line;
		if (const int32 C = Text.Find(TEXT(": "), ESearchCase::CaseSensitive); C > 0 && C <= 30)
		{
			bool bHead = true;
			for (const TCHAR Ch : Text.Left(C)) bHead &= !FChar::IsLower(Ch);
			if (bHead) return Text.Mid(C + 2);
		}
		return Text;
	}
}

bool FS47MessageQueue::Important(const FString& Text, EPri Pri, bool bOnce)
{
	if (bOnce || TierOf(Text, Pri) == 0) return true;
	// money, and a warning
	return Text.Contains(TEXT("$"), ESearchCase::CaseSensitive) || Text.Contains(TEXT("WARNING"), ESearchCase::CaseSensitive) || Text.Contains(TEXT("CAUTION"), ESearchCase::CaseSensitive)
		|| Text.Contains(TEXT("NO POWER"), ESearchCase::CaseSensitive) || Text.Contains(TEXT("DANGER"), ESearchCase::CaseSensitive);
}

bool FS47MessageQueue::Spaced(const FItem& I) const
{
	// PLAY-1127-B (7): true when I must wait for the burst's spacing (an Important line less than ImportantSpacing after the last start)
	return bBurst && Important(I.Text, I.Pri, I.bOnce) && T - LastStartAt < ImportantSpacing;
}

bool FS47MessageQueue::Identical(const FString& A, const FString& B)
{
	return S47MessageQueueLocal::BodyOf(A).TrimStartAndEnd().Equals(S47MessageQueueLocal::BodyOf(B).TrimStartAndEnd(), ESearchCase::IgnoreCase);
}

// TOM-1127-19: the words that carry a line (see the header)
TSet<FString> FS47MessageQueue::MeaningWords(const FString& Text)
{
	static const TSet<FString> Plain = {
		TEXT("that"), TEXT("this"), TEXT("with"), TEXT("from"), TEXT("have"), TEXT("your"), TEXT("youre"), TEXT("there"), TEXT("their"), TEXT("they"),
		TEXT("them"), TEXT("what"), TEXT("when"), TEXT("then"), TEXT("than"), TEXT("will"), TEXT("just"), TEXT("into"), TEXT("over"), TEXT("been"),
		TEXT("were"), TEXT("about"), TEXT("some"), TEXT("here"), TEXT("only"), TEXT("once"), TEXT("goes"), TEXT("come"), TEXT("came"), TEXT("going"),
		TEXT("would"), TEXT("could"), TEXT("should"), TEXT("which"), TEXT("where"), TEXT("while"), TEXT("after"), TEXT("before"), TEXT("again"),
		TEXT("also"), TEXT("each"), TEXT("other"), TEXT("more"), TEXT("most"), TEXT("much"), TEXT("very"), TEXT("still"), TEXT("back"), TEXT("down"),
		TEXT("like"), TEXT("know"), TEXT("want"), TEXT("need"), TEXT("make"), TEXT("made"), TEXT("take"), TEXT("give"), TEXT("gave"), TEXT("says"),
		TEXT("said"), TEXT("tell"), TEXT("told"), TEXT("well"), TEXT("good"), TEXT("right"), TEXT("look"), TEXT("looks") };
	const FString Body = S47MessageQueueLocal::BodyOf(Text);
	TSet<FString> Out;
	FString W;
	auto Flush = [&]()
	{
		if (W.Len() >= 4 && !Plain.Contains(W))
		{
			if (W.Len() > 4 && W.EndsWith(TEXT("s")) && !W.EndsWith(TEXT("ss"))) W.LeftChopInline(1);
			Out.Add(W);
		}
		W.Reset();
	};
	for (const TCHAR Ch : Body)
	{
		if (FChar::IsAlnum(Ch)) W.AppendChar(FChar::ToLower(Ch));
		else Flush();
	}
	Flush();
	return Out;
}

bool FS47MessageQueue::SameMeaning(const FString& A, const FString& B)
{
	const TSet<FString> X = MeaningWords(A), Y = MeaningWords(B);
	const int32 Least = FMath::Min(X.Num(), Y.Num());
	if (Least <= 0) return false;
	int32 Shared = 0;
	for (const FString& Wd : X) Shared += Y.Contains(Wd);
	return Shared >= SameMeaningMin && double(Shared) >= SameMeaningShare * double(Least);
}

bool FS47MessageQueue::DaleSaidIt(const FString& Text, bool bImportant) const
{
	for (const FSaid& D : DaleSaid) if (T - D.At <= SameMeaningWithin && (bImportant ? Identical(D.Text, Text) : SameMeaning(D.Text, Text))) return true;
	return false;
}

void FS47MessageQueue::DropSaidByDale()
{
	// TOM-1127-19: a plain line waiting that says what Dale has just said goes (a part of a block: that part)
	if (DaleSaid.IsEmpty()) return;
	for (int32 K = Queue.Num() - 1; K >= 0; --K)
	{
		FItem& W = Queue[K];
		if (W.Pri != EPri::Hint || W.Clock || !W.ReadKey.IsEmpty()) continue;
		for (int32 P = W.Parts.Num() - 1; P >= 0; --P)
		{
			if (IsNext(W.Parts[P]) || !DaleSaidIt(W.Parts[P], Important(W.Parts[P], W.Pri, W.bOnce))) continue;
			++SameAsDale; ++Dropped;
			Note(W.Pri, TEXT("dropped, Dale said it"), W.Parts[P]);
			W.Parts.RemoveAt(P);
		}
		if (W.Parts.IsEmpty()) { Queue.RemoveAt(K); bChanged = true; continue; }
		if (W.Text != Compose(W.Parts, W.ReadKey)) Recompose(W, W.Secs);
	}
}

// FELT-0212: a danger line that is the player's thought is a danger cue while s47.ui.DangerPriority is 1 (the switch is S47Rumble.cpp's)
bool FS47MessageQueue::IsCue(const FString& Text, EPri Pri, int32 DangerOn)
{
	if (DangerOn < 0)
	{
		static IConsoleVariable* const Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.ui.DangerPriority"));
		DangerOn = Cv ? Cv->GetInt() : 0;
	}
	return DangerOn != 0 && Pri == EPri::Danger && Text.StartsWith(TEXT("~ "));
}

int32 FS47MessageQueue::Push(const FString& Text, float Secs, EPri Pri, TFunction<double()> Clock, TFunction<bool()> Valid, bool bOnce, FName EventId, EPurpose Purpose)
{
	if (Text.TrimStartAndEnd().IsEmpty()) return 0;
	if (IsCue(Text, Pri, DangerFirst)) Pri = EPri::Cue; // FELT-0212
	const ELane L = LaneOf(Pri);
	// TOM-1127-19 (bOneVoice): Dale's word is kept and the log's same line let go; a plain line after it that says the same is not shown
	if (bOneVoice)
	{
		DaleSaid.RemoveAll([this](const FSaid& D) { return T - D.At > SameMeaningWithin; });
		if (Pri == EPri::Dale) { DaleSaid.Add({ Text, T }); DropSaidByDale(); }
		else if (Pri == EPri::Hint && !Clock && !IsNext(Text) && DaleSaidIt(Text, Important(Text, Pri, bOnce)))
		{
			++SameAsDale; ++Suppressed;
			Note(Pri, TEXT("dropped, Dale said it"), Text);
			return 0;
		}
	}
	// the same line twice is noise: on screen already, it stays as it is; waiting, the two are one (the higher priority, the longer
	// time, the newer clock and test)
	for (TOptional<FItem>& C : Current) if (C.IsSet() && (C->Text == Text || (bPacing && C->Parts.Contains(Text))))
	{
		++Merged;
		// TOAST-PACING-20261124: the same words while they are up keep them up (the shop's "Paid and added" for each item: one line)
		if (bPacing && !C->Clock && LaneOf(Pri) == ELane::Hint) C->Until = FMath::Min(FMath::Max(C->Until, T + double(Secs)), C->ShownAt + BlockMost);
		Note(Pri, TEXT("suppressed dup"), Text);
		return C->Id;
	}
	// TEXT-CALM-20261115: up a moment ago (within MergeWithin): the same line, not shown again. A line timed by its own sound (a
	// recording said again) is not held back: its words go with its voice.
	// PLAY-1127-B (7, bBurst): an important line again within MergeWithin is dropped too when it has a clock (Dale's walkie lines never)
	if (!Clock || (bBurst && Pri != EPri::Dale && Important(Text, Pri, bOnce))) if (const double* Was = Recent.Find(Text); Was && T - *Was <= MergeWithin) { ++Merged; Note(Pri, TEXT("suppressed dup"), Text); return 0; }
	for (FItem& W : Queue)
	{
		if (W.Text != Text && !(bPacing && W.Parts.Contains(Text))) continue;
		++Merged;
		Note(Pri, TEXT("suppressed dup"), Text);
		W.Pri = FMath::Min(W.Pri, Pri);
		W.Secs = FMath::Max(W.Secs, Secs);
		W.bOnce |= bOnce;
		if (W.EventId == NAME_None) W.EventId = EventId;
		if (W.Purpose == EPurpose::Auto) W.Purpose = Purpose;
		if (Clock) { W.Clock = MoveTemp(Clock); W.SoundEnd = W.Clock() + Secs; }
		if (Valid) W.Valid = MoveTemp(Valid);
		return W.Id;
	}
	// TOAST-PACING-20261124: dup within a minute, readouts, the NEXT step, blocks (PacedPush)
	if (bPacing && Pri != EPri::Cue) // FELT-0212: a danger cue is never merged, joined or replaced by the pacing
	{
		bool bDone = false;
		const int32 Into = PacedPush(Text, Secs, Pri, Clock, Valid, bDone);
		if (bDone) return Into;
	}
	FItem I;
	I.Id = NextId++;
	I.Text = Text;
	I.Secs = FMath::Max(.1f, Secs);
	I.Pri = Pri;
	I.bOnce = bOnce;
	I.EventId = EventId;
	I.Purpose = Purpose;
	I.Parts = { Text };
	I.Tier = TierOf(Text, Pri);
	I.bNext = I.Tier == 1;
	I.ReadKey = L == ELane::Hint ? ReadoutKey(Text) : FString();
	I.LastJoin = T;
	// TOAST-PACING-20261124: a readout's line carries the readings of the scan so far, and stays up across the dwell to the next one
	if (bPacing && !I.ReadKey.IsEmpty())
	{
		if (const FReadMem* Mem = ReadMem.Find(I.ReadKey); Mem && T - Mem->At <= ReadoutWithin) { I.Parts = Mem->Parts; I.Parts.Add(Text); I.Text = Compose(I.Parts, I.ReadKey); }
		I.Secs = FMath::Max(I.Secs, float(ReadoutHold));
		ReadMem.Add(I.ReadKey, { I.Parts, T });
	}
	I.Clock = MoveTemp(Clock);
	I.Valid = MoveTemp(Valid);
	I.Arrived = T;
	I.SoundEnd = I.Clock ? I.Clock() + I.Secs : -1.;
	// The same speaker going on (the CB call's next line, the radio host's): the new line takes the old one's place now, if the old
	// one has been read a moment; one speaker, one caption, in step with the voice.
	if (L == ELane::Speech && Current[0].IsSet() && Current[0]->Pri == Pri && T - Current[0]->ShownAt >= MinShow)
	{
		const FString Who = Speaker(Text);
		if (!Who.IsEmpty() && Who == Speaker(Current[0]->Text)) { Current[0].Reset(); FreeAt[0] = T; bChanged = true; }
	}
	// Danger does not wait for a caption of less weight: that one steps back into the queue with what it has left, and comes after.
	// Nor does Dale's line timed by his voice wait behind the radio's or the CB's: waiting, its words would be over before they are up.
	// CRIT9: the radio's caption steps back the same way. A Dale line with no sound of its own waits as before.
	const bool bDaleVoice = Pri == EPri::Dale && bool(I.Clock) && Current[0].IsSet() && Current[0]->Pri == EPri::Radio;
	// FELT-0212: a danger cue the same way, before a danger line too (Pri: Cue before Danger before the rest)
	if (L == ELane::Speech && (((Pri == EPri::Danger || Pri == EPri::Cue) && Current[0].IsSet() && Current[0]->Pri > Pri) || bDaleVoice))
	{
		FItem Back = Current[0].GetValue();
		Current[0].Reset();
		if (!Back.Clock) Back.Secs = float(FMath::Max(0., Back.Until - T));
		if (Back.Clock || Back.Secs >= MinShow) Queue.Add(MoveTemp(Back));
		FreeAt[0] = T;
		bChanged = true;
	}
	Queue.Add(MoveTemp(I));
	return NextId - 1;
}

void FS47MessageQueue::Note(EPri Pri, const TCHAR* What, const FString& Text) const
{
	if (!bPacing || !OnNote) return;
	OnNote(FString::Printf(TEXT("%s(%s)"), Pri == EPri::Thought ? TEXT("THOUGHT") : TEXT("TOAST"), What), Pri == EPri::Thought && Text.StartsWith(TEXT("~ ")) ? Text.Mid(2) : Text);
}

bool FS47MessageQueue::IsNext(const FString& Text)
{
	// TOAST-PACING-20261124: "... NEXT: OPS (corner PC) ...", the printer's "Collect ...", and a station's own instruction under its
	// desk's head ("TRACKING (right PC): ", "RECEIVER (centre PC): ", "OPS (corner PC): ")
	if (Text.Contains(TEXT("NEXT:"), ESearchCase::CaseSensitive)) return true;
	if (Text.StartsWith(TEXT("PRINTER: Collect"), ESearchCase::CaseSensitive)) return true;
	const int32 C = Text.Find(TEXT(": "), ESearchCase::CaseSensitive);
	return C > 4 && C < 40 && Text.Left(C).EndsWith(TEXT(" PC)"), ESearchCase::CaseSensitive);
}

int32 FS47MessageQueue::TierOf(const FString& Text, EPri Pri)
{
	if (Pri <= EPri::Dale) return 0;
	if (Pri == EPri::Thought || Text.StartsWith(TEXT("~ "))) return 3;
	if (Text.StartsWith(TEXT("NEW ON THE CATALOG"), ESearchCase::CaseSensitive)) return 3;
	if (Pri == EPri::Radio)
	{
		// the CB's and the radio's chatter is flavour; the player's own words and the telephone are not
		const FString W = Speaker(Text).ToUpper();
		for (const TCHAR* H : { TEXT("RADIO"), TEXT("CB"), TEXT("KOB"), TEXT("1420") }) if (W.StartsWith(H)) return 3;
		return 2;
	}
	return IsNext(Text) ? 1 : 2;
}

FString FS47MessageQueue::Subject(const FString& Text)
{
	// the first two words, small, numbers as # ("Backup generator running." and "Backup generator stopped." are one subject)
	TArray<FString> W;
	Text.ParseIntoArrayWS(W);
	FString Out;
	for (int32 K = 0; K < W.Num() && K < 2; ++K)
	{
		FString X;
		for (const TCHAR Ch : W[K]) if (!FChar::IsDigit(Ch)) X.AppendChar(FChar::ToLower(Ch)); else if (!X.EndsWith(TEXT("#"))) X.AppendChar(TEXT('#'));
		Out += (K ? TEXT(" ") : TEXT("")) + X;
	}
	return Out;
}

FString FS47MessageQueue::ReadoutKey(const FString& Text)
{
	// "TRACKING: NORTH / LEVEL 35%": a head, a point in capitals, its level
	const int32 C = Text.Find(TEXT(": "), ESearchCase::CaseSensitive);
	if (C <= 0) return FString();
	const FString Rest = Text.Mid(C + 2);
	const int32 L = Rest.Find(TEXT(" / LEVEL "), ESearchCase::CaseSensitive);
	if (L <= 0 || !Rest.EndsWith(TEXT("%"))) return FString();
	for (const TCHAR Ch : Rest.Left(L)) if (!FChar::IsUpper(Ch) && Ch != TEXT(' ') && Ch != TEXT('-')) return FString();
	const FString Num = Rest.Mid(L + 9).LeftChop(1);
	if (Num.IsEmpty()) return FString();
	for (const TCHAR Ch : Num) if (!FChar::IsDigit(Ch) && Ch != TEXT('.')) return FString();
	return Text.Left(C);
}

FString FS47MessageQueue::Compose(const TArray<FString>& Parts, const FString& ReadKey)
{
	if (Parts.Num() == 1) return Parts[0];
	if (!ReadKey.IsEmpty())
	{
		// one readout line: "TRACKING: NORTH / LEVEL 35%; SOUTH / LEVEL 39%"
		const FString Head = ReadKey + TEXT(": ");
		TArray<FString> B;
		for (const FString& P : Parts) B.Add(P.StartsWith(Head) ? P.Mid(Head.Len()) : P);
		return Head + FString::Join(B, TEXT("; "));
	}
	// a block: the results first, each on its line, the NEXT step last
	TArray<FString> Head, Tail;
	for (const FString& P : Parts)
	{
		const int32 At = P.Find(TEXT(" NEXT:"), ESearchCase::CaseSensitive);
		if (At != INDEX_NONE) { Head.Add(P.Left(At)); Tail.Add(P.Mid(At + 1)); }
		else if (IsNext(P)) Tail.Add(P);
		else Head.Add(P);
	}
	Head.Append(Tail);
	return FString::Join(Head, TEXT("\n"));
}

int32 FS47MessageQueue::OnScreen() const
{
	int32 N = 0;
	for (const TOptional<FItem>& C : Current) N += C.IsSet();
	return N;
}

void FS47MessageQueue::Recompose(FItem& I, float Secs)
{
	I.Text = Compose(I.Parts, I.ReadKey);
	++I.Rev;
	I.Secs = FMath::Max(I.Secs, Secs);
	I.LastJoin = T;
	// up already: it stays up for the new words too, but not for ever
	if (I.ShownAt >= 0 && !I.Clock) I.Until = I.ReadKey.IsEmpty() ? FMath::Min(FMath::Max(I.Until, T + double(Secs)), I.ShownAt + BlockMost) : FMath::Max(I.Until, T + double(Secs));
	bChanged = true;
	if (I.ShownAt >= 0) StampShown(I); // REVIEW2-20261124: the new words are up now
}

int32 FS47MessageQueue::PacedPush(const FString& Text, float Secs, EPri Pri, TFunction<double()>& Clock, TFunction<bool()>& Valid, bool& bDone)
{
	bDone = false;
	const ELane L = LaneOf(Pri);
	const int32 Tier = TierOf(Text, Pri);
	const bool bNext = Tier == 1;
	if (bNext) LastNextAt = T;
	if (L != ELane::Hint || Clock || Valid) return 0; // speech, and lines with their own clock or test, queue as before
	// the same words within a minute, unless what the subject says changed in between (LOW, HIGH, LOW again)
	const FString Subj = Subject(Text);
	if (FString& Last = SubjectLast.FindOrAdd(Subj); Last != Text) { Last = Text; ++SubjectEpoch.FindOrAdd(Subj); }
	const int32 Ep = SubjectEpoch.FindRef(Subj);
	// REVIEW2-20261124: Seen is stamped when the words are shown (StampShown), not here; a short line's window is DupShort
	if (const FSeen* W = Seen.Find(Text); W && T - W->At <= DupWindow(Text) && W->Epoch == Ep)
	{
		++Suppressed;
		Note(Pri, TEXT("suppressed dup"), Text);
		bDone = true;
		return 0;
	}
	if (SubjectLast.Num() > 256) { SubjectLast.Empty(); SubjectEpoch.Empty(); }
	if (Pri != EPri::Hint) return 0; // a thought, an instrument: on its own
	// every line up or waiting in the short lane, newest first among those waiting
	TArray<FItem*> Open;
	for (int32 S = 1; S < Slots; ++S) if (Current[S].IsSet()) Open.Add(&Current[S].GetValue());
	for (int32 K = Queue.Num() - 1; K >= 0; --K) if (Queue[K].Lane() == ELane::Hint) Open.Add(&Queue[K]);
	auto Blockable = [](const FItem& I) { return I.Pri == EPri::Hint && !I.Clock && !I.Valid && I.Tier >= 1 && I.Tier <= 2; };
	// a continuous readout: one updating line
	const FString RK = ReadoutKey(Text);
	if (!RK.IsEmpty())
	{
		for (FItem* I : Open) if (I->ReadKey == RK && T - I->LastJoin <= ReadoutWithin)
		{
			I->Parts.Add(Text);
			Recompose(*I, FMath::Max(Secs, float(ReadoutHold)));
			ReadMem.Add(RK, { I->Parts, T });
			++Merged;
			Note(Pri, TEXT("merged"), Text);
			bDone = true;
			return I->Id;
		}
		return 0;
	}
	if (Tier > 2) return 0;
	// a newer NEXT step: the older one still waiting goes (one that says a result before its NEXT keeps its words)
	if (bNext)
		for (int32 K = Queue.Num() - 1; K >= 0; --K)
		{
			FItem& W = Queue[K];
			if (!Blockable(W) || !W.ReadKey.IsEmpty()) continue;
			const int32 P = W.Parts.IndexOfByPredicate([](const FString& X) { return IsNext(X) && (X.StartsWith(TEXT("NEXT:")) || !X.Contains(TEXT(" NEXT:"))); });
			if (P == INDEX_NONE) continue;
			Note(Pri, TEXT("replaced"), W.Parts[P]);
			++Dropped;
			if (W.Parts.Num() <= 1) { Queue.RemoveAt(K); continue; }
			W.Parts.RemoveAt(P);
			W.bNext = W.Parts.ContainsByPredicate([](const FString& X) { return IsNext(X); });
			Recompose(W, W.Secs);
		}
	// the list again: the removal above may have moved what was waiting
	Open.Reset();
	for (int32 S = 1; S < Slots; ++S) if (Current[S].IsSet()) Open.Add(&Current[S].GetValue());
	for (int32 K = Queue.Num() - 1; K >= 0; --K) if (Queue[K].Lane() == ELane::Hint) Open.Add(&Queue[K]);
	// the same subject in a block up or waiting: in its place (running, then stopped)
	for (FItem* I : Open)
	{
		if (!Blockable(*I) || !I->ReadKey.IsEmpty()) continue;
		for (FString& P : I->Parts) if (P != Text && Subject(P) == Subj)
		{
			P = Text;
			I->Tier = FMath::Min(I->Tier, Tier);
			I->bNext |= bNext;
			Recompose(*I, Secs);
			++Merged;
			Note(Pri, TEXT("merged"), Text);
			bDone = true;
			return I->Id;
		}
	}
	// what came within JoinWithin of the last line of a block belongs with it (ATMOS-01: never merge unrelated topics when bQuietRoute is set)
	if (!bQuietRoute)
	{
		FItem* Best = nullptr;
		for (FItem* I : Open)
			if (Blockable(*I) && I->ReadKey.IsEmpty() && I->Parts.Num() < (bOneVoice ? OneVoiceJoin : JoinParts) && T - I->LastJoin <= JoinWithin && (!Best || I->LastJoin > Best->LastJoin)) Best = I;
		if (Best)
		{
			if (Best->Parts.Num() > 0 && Subject(Best->Parts[0]) != Subj) ++UnrelatedMerges;
			Best->Parts.Add(Text);
			Best->Tier = FMath::Min(Best->Tier, Tier);
			Best->bNext |= bNext;
			Recompose(*Best, Secs);
			++Merged;
			Note(Pri, TEXT("merged"), Text);
			bDone = true;
			return Best->Id;
		}
	}
	return 0;
}

int32 FS47MessageQueue::DropStaleAdvice()
{
	int32 Out = 0;
	for (int32 K = Queue.Num() - 1; K >= 0; --K)
	{
		const FItem& I = Queue[K];
		if (I.bOnce || I.Lane() == ELane::Speech) continue;
		if (I.Purpose == EPurpose::Danger || I.Purpose == EPurpose::Speech || I.Purpose == EPurpose::Task || I.Purpose == EPurpose::ActionResult || I.Purpose == EPurpose::Log) continue;
		if (I.Pri == EPri::Instrument && I.Purpose != EPurpose::Advice) continue;
		if (Important(I.Text, I.Pri, I.bOnce)) continue;
		if (I.Purpose == EPurpose::Advice || I.Pri == EPri::Thought || (I.Purpose == EPurpose::Auto && I.Pri == EPri::Hint && I.Tier >= 2))
		{
			Note(I.Pri, TEXT("dropped context"), I.Text);
			Queue.RemoveAt(K);
			++Dropped;
			++Out;
			bChanged = true;
		}
	}
	return Out;
}

void FS47MessageQueue::StampShown(const FItem& I)
{
	// REVIEW2-20261124: the dup rule's time runs from the showing, for the lines the dup rule is for (PacedPush's: the short lane's,
	// without their own clock or test); each part of a block on its own words, with what its subject says now
	if (!bPacing || I.Lane() != ELane::Hint || I.Clock || I.Valid) return;
	for (const FString& P : I.Parts) Seen.Add(P, { T, SubjectEpoch.FindRef(Subject(P)) });
	if (Seen.Num() > 256) for (auto It = Seen.CreateIterator(); It; ++It) if (T - It.Value().At > DupWithin) It.RemoveCurrent();
}

bool FS47MessageQueue::Over(const FItem& I) const
{
	return (I.Clock ? I.Clock() : T) >= I.Until;
}

bool FS47MessageQueue::Stale(const FItem& I) const
{
	if (I.Age > MaxWait && !I.bOnce) return true; // REVIEW2-20261124: a one-time line is not let go for its age
	if (I.Valid && !I.Valid()) return true;
	// timed by its sound, and the sound is (all but) over: the words have gone by
	if (I.Clock && I.SoundEnd >= 0 && I.Clock() > I.SoundEnd - MinShow * .5) return true;
	return false;
}

int32 FS47MessageQueue::Waiting(ELane L) const
{
	int32 N = 0;
	for (const FItem& I : Queue) N += I.Lane() == L;
	return N;
}

void FS47MessageQueue::Clear()
{
	Queue.Empty();
	for (TOptional<FItem>& C : Current) C.Reset();
	for (double& F : FreeAt) F = T;
	Recent.Empty();
	Seen.Empty(); SubjectEpoch.Empty(); SubjectLast.Empty(); ReadMem.Empty(); LastNextAt = -1e9; // TOAST-PACING-20261124
	DaleSaid.Empty(); LastStartAt = -1e9; // TOM-1127-19
	bChanged = true;
}

int32 FS47MessageQueue::ShowingCount(ELane L) const
{
	int32 N = 0;
	for (int32 S = 0; S < Slots; ++S) N += Current[S].IsSet() && LaneOfSlot(S) == L;
	return N;
}

bool FS47MessageQueue::Step(double Now, double PlayDt)
{
	T = Now;
	bool bDid = bChanged;
	bChanged = false;
	for (FItem& I : Queue) I.Age += PlayDt;
	const int32 Before = Queue.Num();
	Queue.RemoveAll([this](const FItem& I)
	{
		// TOAST-PACING-20261124: flavour that has waited long is let go, a thought sooner (it was about a moment that has passed)
		// (a thought that teaches a key, "... [O]", is not flavour: it waits as a plain line does)
		const bool bKey = I.Text.Contains(TEXT("[")) && I.Text.TrimEnd().EndsWith(TEXT("]"));
		// FELT-0212: a danger cue goes only when its moment is over (CueStale) or it no longer holds, never for the pacing
		const bool bGo = I.Pri == EPri::Cue ? (I.Age > CueStale || (I.Valid && !I.Valid())) : Stale(I) || (bPacing && !bKey && !I.bOnce && I.Lane() == ELane::Hint && (I.Pri == EPri::Thought ? I.Age > ThoughtStale : I.Tier >= 3 && I.Age > FlavourStale)); // REVIEW2-20261124: a thought by its own time
		if (bGo) Note(I.Pri, TEXT("dropped stale"), I.Text);
		return bGo;
	});
	Dropped += Before - Queue.Num();
	// what has had its time goes first, every slot, so that what comes next sees the screen as it is
	for (int32 S = 0; S < Slots; ++S)
	{
		TOptional<FItem>& C = Current[S];
		if (C.IsSet() && (Over(C.GetValue()) || (C->Valid && !C->Valid())))
		{
			Recent.Add(C->Text, T);
			if (bPacing) for (const FString& P : C->Parts) Recent.Add(P, T);
			C.Reset();
			FreeAt[S] = T + Gap;
			bDid = true;
		}
	}
	if (Recent.Num() > 64) for (auto It = Recent.CreateIterator(); It; ++It) if (T - It.Value() > MergeWithin) It.RemoveCurrent();
	for (int32 S = 0; S < Slots; ++S)
	{
		TOptional<FItem>& C = Current[S];
		const ELane L = LaneOfSlot(S);
		if (C.IsSet() || T < FreeAt[S]) continue;
		// TOAST-PACING-20261124: two lines on screen in all; a short line waits while two are up
		if (bPacing && L == ELane::Hint && OnScreen() >= MaxOnScreen) continue;
		// TOM-1127-19 (bOneVoice): the left log is one line at a time, never beside a caption or under Dale's voice, and a burst spread
		if (bOneVoice && L == ELane::Hint)
		{
			if (S != 1 || Current[0].IsSet() || (Speaking && Speaking())) continue;
			bool bVoiceWaits = false;
			for (const FItem& W : Queue) bVoiceWaits |= W.Lane() == ELane::Speech && W.Pri <= EPri::Dale;
			if (bVoiceWaits) continue;
		}
		// TEXT-CALM-20261115: a thought waits while anybody speaks or is about to (a caption up or waiting), and one thought at a time
		bool bThoughtUp = false;
		for (int32 O = 1; O < Slots; ++O) bThoughtUp |= O != S && Current[O].IsSet() && Current[O]->Pri == EPri::Thought;
		bool bVoice = Current[0].IsSet() || Waiting(ELane::Speech) > 0;
		// TOAST-PACING-20261124: and for a quiet moment: nothing else up, no NEXT step a moment ago or waiting
		if (bPacing)
		{
			bool bNextWaits = false;
			for (const FItem& W : Queue) bNextWaits |= W.bNext;
			bVoice |= OnScreen() > 0 || T - LastNextAt < QuietAfterNext || bNextWaits;
		}
		// the next: the most pressing, and among equals the first to come
		int32 Best = INDEX_NONE;
		for (int32 K = 0; K < Queue.Num(); ++K)
		{
			const FItem& I = Queue[K];
			if (I.Lane() != L) continue;
			const bool bCue = I.Pri == EPri::Cue; // FELT-0212: nothing holds a danger cue
			if (!bCue && L == ELane::Speech && Hold && Hold(I)) continue;
			if (!bCue && Spaced(I)) continue; // PLAY-1127-B (7): a burst of important lines is spread 1.5 s apart (danger still first among them)
			// TOM-1127-19 (bOneVoice): a burst spread, but what must be seen is not spaced (review 27 Nov)
			if (bOneVoice && L == ELane::Hint && T - LastStartAt < OneVoiceSpacing && !Important(I.Text, I.Pri, I.bOnce)) continue;
			if (I.Pri == EPri::Thought && (bThoughtUp || bVoice || (Hold && Hold(I)))) continue;
			if (Best == INDEX_NONE) { Best = K; continue; }
			const FItem& B = Queue[Best];
			// TOAST-PACING-20261124: the tier first (danger and Dale, the NEXT step, results, flavour)
			if (bPacing && I.Tier != B.Tier) { if (I.Tier < B.Tier) Best = K; continue; }
			if (I.Pri < B.Pri || (I.Pri == B.Pri && I.Arrived < B.Arrived)) Best = K;
		}
		if (Best == INDEX_NONE) continue;
		// TOM-1127-19 (bOneVoice): a caption coming in sends every short line up back to wait with what it had left (and one that says
		// what Dale is saying goes)
		if (bOneVoice && S == 0)
		{
			for (int32 O = 1; O < Slots; ++O)
			{
				if (!Current[O].IsSet()) continue;
				FItem Back = Current[O].GetValue();
				Current[O].Reset();
				FreeAt[O] = T;
				if (!Back.Clock) Back.Secs = float(FMath::Max(0., Back.Until - T));
				Back.ShownAt = -1;
				Back.bBack = true;
				if (Back.Clock || Back.Secs >= MinShow) Queue.Add(MoveTemp(Back)); // (at the end: Best still points at the caption)
				bDid = true;
			}
		}
		// TOAST-PACING-20261124: a caption coming in while two short lines are up sends the lesser of them back to wait with what it
		// had left (a caption is a voice: its words go with it)
		if (bPacing && S == 0 && OnScreen() >= MaxOnScreen)
		{
			int32 Low = INDEX_NONE;
			for (int32 O = 1; O < Slots; ++O)
				if (Current[O].IsSet() && (Low == INDEX_NONE || Current[O]->Tier > Current[Low]->Tier || (Current[O]->Tier == Current[Low]->Tier && Current[O]->ShownAt > Current[Low]->ShownAt))) Low = O;
			if (Low != INDEX_NONE)
			{
				FItem Back = Current[Low].GetValue();
				Current[Low].Reset();
				FreeAt[Low] = T;
				if (!Back.Clock) Back.Secs = float(FMath::Max(0., Back.Until - T));
				Back.ShownAt = -1;
				Back.bBack = true;
				if (Back.Clock || Back.Secs >= MinShow) Queue.Add(MoveTemp(Back)); // (added at the end: Best still points at the caption)
				bDid = true;
			}
		}
		FItem I = MoveTemp(Queue[Best]);
		Queue.RemoveAt(Best);
		// a line timed by its sound runs out with it; any other has its whole time from now
		I.Until = I.Clock ? FMath::Max(I.SoundEnd, I.Clock() + MinShow) : T + I.Secs;
		I.ShownAt = T;
		if (!I.bBack) ++Shown;
		StampShown(I);
		C = MoveTemp(I);
		LastStartAt = T; // TOM-1127-19
		bDid = true;
		if (bOneVoice && S == 0) DropSaidByDale(); // (what went back to wait is looked at again)
	}
	MostOnScreen = FMath::Max(MostOnScreen, OnScreen());
	return bDid;
}

bool FS47MessageQueue::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const TCHAR* Name) { Lines.Add(FString::Printf(TEXT("%s message queue: %s"), bPass ? TEXT("ok  ") : TEXT("FAIL"), Name)); bOk &= bPass; };
	auto Shows = [](const FS47MessageQueue& Q, ELane L) { const FItem* I = Q.Showing(L); return I ? I->Text : FString(); };
	using E = EPri;
	Check(Classify(TEXT("WALKIE 1, DALE: Come in.")) == E::Dale && Classify(TEXT("DALE: You there?")) == E::Dale && Classify(TEXT("CB: Breaker one-nine.")) == E::Radio
		&& Classify(TEXT("RADIO, a boy: \"It had a tail.\"")) == E::Radio && Classify(TEXT("N. VEGA: \"Sierra Motor Court.\"")) == E::Radio && Classify(TEXT("YOU: SARO, come in.")) == E::Radio
		&& Classify(TEXT("COUNTER / Pegged.")) == E::Instrument && Classify(TEXT("~ Somebody was here.")) == E::Thought && Classify(TEXT("CALICHE GAS STATION: south past the motel.")) == E::Hint && Classify(TEXT("PHOTO LAB: The print is dry.")) == E::Hint
		&& Classify(TEXT("Locked, with a night window and a bell.")) == E::Hint && Classify(TEXT("Something faint."), true) == E::Radio,
		TEXT("Dale, the CB, the radio and the telephone are speech; a sign's head or a plain line is a hint; the Geiger counter is an instrument; a thought is a thought"));
	{
		// two at once: one, then the other, never both
		FS47MessageQueue Q;
		Q.Push(TEXT("WALKIE 1, DALE: Where are you?"), 4.f, E::Dale);
		Q.Push(TEXT("CB: Breaker one-nine, anybody out by the mesa?"), 3.f, E::Radio);
		Q.Step(0, 0);
		const bool bFirst = Shows(Q, ELane::Speech).StartsWith(TEXT("WALKIE")) && Q.Waiting(ELane::Speech) == 1;
		Q.Step(2, 2);
		const bool bStill = Shows(Q, ELane::Speech).StartsWith(TEXT("WALKIE"));
		Q.Step(4.1, 2.1);
		const bool bGap = Shows(Q, ELane::Speech).IsEmpty();
		Q.Step(4.5, .4);
		const bool bSecond = Shows(Q, ELane::Speech).StartsWith(TEXT("CB")) && Q.Waiting() == 0;
		Q.Step(7.6, 3.1);
		Check(bFirst && bStill && bGap && bSecond && Shows(Q, ELane::Speech).IsEmpty(), TEXT("two lines at once are shown one after the other, the second when the first has had its time"));
		FS47MessageQueue C;
		C.Push(TEXT("CB: Breaker one-nine."), 3.f, E::Radio);
		C.Step(0, 0);
		C.Push(TEXT("CB: Too soon to cut."), 3.f, E::Radio);
		C.Step(1.5, 1.5);
		const bool bKept = Shows(C, ELane::Speech) == TEXT("CB: Breaker one-nine.") && C.Waiting() == 1;
		C.Push(TEXT("CB: Anybody out by the mesa?"), 3.f, E::Radio);
		C.Step(1.6, .1);
		const bool bNext = Shows(C, ELane::Speech) == TEXT("CB: Too soon to cut.") && C.Waiting() == 1;
		C.Step(5.0, 3.4);
		C.Step(5.4, .4);
		Check(bKept && bNext && Shows(C, ELane::Speech) == TEXT("CB: Anybody out by the mesa?") && C.Waiting() == 0,
			TEXT("the same speaker's next line takes the place of the one before, once that has been read a moment, never two at once"));
	}
	{
		// danger before the CB, waiting or showing
		FS47MessageQueue Q;
		Q.Push(TEXT("CB: You hear that?"), 3.f, E::Radio);
		Q.Push(TEXT("COUNTER / It's climbing."), 3.f, E::Danger);
		Q.Step(0, 0);
		const bool bWaiting = Shows(Q, ELane::Speech) == TEXT("COUNTER / It's climbing.");
		FS47MessageQueue R;
		R.Push(TEXT("CB: Long story, this one, about my cousin's dog."), 8.f, E::Radio);
		R.Step(0, 0);
		R.Step(2, 2);
		R.Push(TEXT("COUNTER / Pegged."), 3.f, E::Danger);
		R.Step(2.1, .1);
		const bool bCut = Shows(R, ELane::Speech) == TEXT("COUNTER / Pegged.") && R.Waiting(ELane::Speech) == 1;
		R.Step(5.2, 3.1);
		R.Step(5.6, .4);
		const FItem* Back = R.Showing(ELane::Speech);
		Check(bWaiting && bCut && Back && Back->Text.StartsWith(TEXT("CB: Long")) && FMath::IsNearlyEqual(Back->Until - 5.6, 6., .01),
			TEXT("danger goes before the CB, and the CB line it cut comes back after with the time it had left"));
	}
	{
		// CRIT9: Dale's line timed by his voice does not wait behind the radio's caption (its words would be gone with the sound)
		FS47MessageQueue R;
		double Sound = 0;
		R.Push(TEXT("RADIO, a caller: \"Out past the cattle guard, a light.\""), 10.f, E::Radio);
		R.Step(0, 0);
		R.Step(2, 2);
		Sound = 2;
		R.Push(TEXT("WALKIE 1, DALE: It's there again. Same bearing."), 2.5f, E::Dale, [&Sound] { return Sound; });
		R.Step(2.1, .1);
		const bool bDale = Shows(R, ELane::Speech).StartsWith(TEXT("WALKIE")) && R.Waiting(ELane::Speech) == 1;
		Sound = 4.6;
		R.Step(4.6, 2.5);
		R.Step(5.0, .4);
		Check(bDale && Shows(R, ELane::Speech).StartsWith(TEXT("RADIO")), TEXT("Dale's voiced line goes before the radio's caption, and the radio's comes back after"));
	}
	{
		// out of date: waited too long, no longer holds, or its sound is over
		FS47MessageQueue Q;
		bool bInTruck = true;
		double Sound = 0;
		Q.Push(TEXT("WALKIE 1, DALE: A long one."), 100.f, E::Dale);
		Q.Push(TEXT("CB: Only in the cab."), 3.f, E::Radio, {}, [&bInTruck] { return bInTruck; });
		Q.Push(TEXT("RADIO: \"Night Line.\""), 4.f, E::Radio, [&Sound] { return Sound; });
		Q.Push(TEXT("Something written on the wall."), 3.f, E::Hint);
		Q.Step(0, 0);
		Q.Step(1, 1);
		bInTruck = false; Sound = 5;
		Q.Step(2, 1);
		const bool bGoneTwo = Q.Waiting(ELane::Speech) == 0 && Q.Dropped == 2;
		Q.Push(TEXT("CB: Later."), 3.f, E::Radio);
		Q.Step(40, 38);
		const bool bWaits = Q.Waiting(ELane::Speech) == 1;
		Q.Step(70, 30);
		Check(bGoneTwo && bWaits && Q.Waiting(ELane::Speech) == 0 && Q.Dropped == 3 && Shows(Q, ELane::Speech).StartsWith(TEXT("WALKIE")),
			TEXT("a line is let go when it no longer holds (the CB out of the truck), when its sound is over, or after a minute of waiting"));
		FS47MessageQueue P;
		P.Push(TEXT("WALKIE 1, DALE: A long one."), 100.f, E::Dale);
		P.Push(TEXT("CB: Waits through the pause."), 3.f, E::Radio);
		P.Step(0, 0);
		P.Step(90, 0);
		Check(P.Waiting(ELane::Speech) == 1, TEXT("a line does not grow old while the game is paused or a panel is open"));
	}
	{
		// duplicates, the corner lane, and Dale's voice holding the others
		FS47MessageQueue Q;
		Q.Push(TEXT("CB: Same again."), 3.f, E::Radio);
		Q.Push(TEXT("CB: Same again."), 5.f, E::Radio);
		Q.Push(TEXT("The door is locked."), 3.f, E::Hint);
		Q.Push(TEXT("The door is locked."), 3.f, E::Hint);
		Q.Step(0, 0);
		Q.Push(TEXT("CB: Same again."), 3.f, E::Radio);
		const FItem* Cb = Q.Showing(ELane::Speech);
		Check(Q.Waiting() == 0 && Q.Merged == 3 && Cb && FMath::IsNearlyEqual(Cb->Until, 5.) && Shows(Q, ELane::Hint) == TEXT("The door is locked."),
			TEXT("the same line twice is one; a plain line has its own lane beside the caption"));
		FS47MessageQueue H;
		bool bDale = true;
		H.Hold = [&bDale](const FItem& I) { return bDale && I.Pri > EPri::Dale; };
		H.Push(TEXT("CB: Wait for him."), 3.f, E::Radio);
		H.Step(0, 0);
		const bool bHeld = Shows(H, ELane::Speech).IsEmpty() && H.Waiting() == 1;
		bDale = false;
		H.Step(.5, .5);
		Check(bHeld && Shows(H, ELane::Speech).StartsWith(TEXT("CB")), TEXT("while Dale's voice is on the set nobody else's caption starts"));
	}
	{
		// TEXT-CALM-20261115: two short lines at most beside the caption, the most pressing first
		FS47MessageQueue Q;
		Q.Push(TEXT("The door is locked."), 3.f, E::Hint);
		Q.Push(TEXT("A sign on the fence."), 3.f, E::Hint);
		Q.Push(TEXT("~ Somebody was here."), 3.f, E::Thought);
		Q.Push(TEXT("COUNTER / It's climbing."), 3.f, E::Instrument);
		Q.Push(TEXT("WALKIE 1, DALE: You there?"), 3.f, E::Dale);
		Q.Step(0, 0);
		const FItem* A = Q.ShowingSlot(1);
		const FItem* B = Q.ShowingSlot(2);
		const bool bTwo = Q.ShowingCount(ELane::Hint) == 2 && Shows(Q, ELane::Speech).StartsWith(TEXT("WALKIE")) && A && B
			&& A->Text.StartsWith(TEXT("COUNTER")) && B->Text == TEXT("The door is locked.") && Q.Waiting() == 2;
		// the thought waits for Dale's line, then comes before the plain line still waiting
		Q.Step(3.1, 3.1);
		Q.Step(3.5, .4);
		bool bThought = false;
		for (int32 S = 1; S < Slots; ++S) if (const FItem* I = Q.ShowingSlot(S)) bThought |= I->Pri == E::Thought;
		Check(bTwo && bThought && Q.ShowingCount(ELane::Hint) == 2 && Q.Waiting() == 0,
			TEXT("at most two short lines beside the caption: the instrument before the plain line, the thought after Dale's line"));
	}
	{
		// TEXT-CALM-20261115: the same line again within ten seconds of going is one with it; later it is shown again
		FS47MessageQueue Q;
		Q.Push(TEXT("NEEDLE / a small lean, east."), 3.f, E::Instrument);
		Q.Step(0, 0);
		Q.Step(3.1, 3.1);
		const bool bGone = Q.ShowingCount(ELane::Hint) == 0;
		Q.Push(TEXT("NEEDLE / a small lean, east."), 3.f, E::Instrument);
		Q.Step(8, 4.9);
		const bool bMerged = Q.ShowingCount(ELane::Hint) == 0 && Q.Waiting() == 0 && Q.Merged == 1;
		Q.Step(14, 6);
		Q.Push(TEXT("NEEDLE / a small lean, east."), 3.f, E::Instrument);
		Q.Step(14.1, .1);
		Check(bGone && bMerged && Shows(Q, ELane::Hint).StartsWith(TEXT("NEEDLE")), TEXT("the same line within ten seconds is not shown twice; after that it may come again"));
		FS47MessageQueue T2;
		T2.Push(TEXT("~ One."), 3.f, E::Thought);
		T2.Push(TEXT("~ Two."), 3.f, E::Thought);
		T2.Step(0, 0);
		Check(T2.ShowingCount(ELane::Hint) == 1 && T2.Waiting() == 1, TEXT("one thought at a time"));
	}
	// TOAST-PACING-20261124 (bPacing): tiers, two on screen, blocks, the dup rule, readouts, stale flavour, the thought's quiet moment
	{
		Check(TierOf(TEXT("WALKIE 1, DALE: Out."), E::Dale) == 0 && TierOf(TEXT("COUNTER / Pegged."), E::Danger) == 0
			&& TierOf(TEXT("RECORDING COMPLETE. Kept. NEXT: OPS (corner PC), DAILY WORK."), E::Hint) == 1 && TierOf(TEXT("TRACKING (right PC): Command sent."), E::Hint) == 1
			&& TierOf(TEXT("PRINTER: Collect the bearing slip."), E::Hint) == 1 && TierOf(TEXT("Field pay $6."), E::Hint) == 2 && TierOf(TEXT("YOU: Go ahead, Dale."), E::Radio) == 2
			&& TierOf(TEXT("~ Quiet out here."), E::Thought) == 3 && TierOf(TEXT("NEW ON THE CATALOG: Field cot, $20."), E::Hint) == 3 && TierOf(TEXT("CB: Breaker one-nine."), E::Radio) == 3
			&& Subject(TEXT("Backup generator running.")) == Subject(TEXT("Backup generator stopped.")) && Subject(TEXT("AM 1420")) == Subject(TEXT("AM 1090"))
			&& ReadoutKey(TEXT("TRACKING: NORTH / LEVEL 35%")) == TEXT("TRACKING") && ReadoutKey(TEXT("TRACKING (right PC): NORTH / LEVEL 35%. Click SOUTH next.")).IsEmpty(),
			TEXT("pacing: the tiers (danger and Dale, the NEXT step, results, flavour), a subject, a readout"));
		// priority and two on screen
		FS47MessageQueue Q;
		Q.bPacing = true;
		Q.Step(0, 0);
		Q.Push(TEXT("WALKIE 1, DALE: You there?"), 3.f, E::Dale);
		Q.Push(TEXT("The door is locked."), 3.f, E::Hint);
		Q.Step(.1, .1);
		Q.Step(2, 1.9);
		Q.Push(TEXT("NEW ON THE CATALOG: Field cot, $20."), 3.f, E::Hint);
		Q.Step(2.1, .1);
		Q.Push(TEXT("TRACKING (right PC): Command sent."), 4.f, E::Hint);
		Q.Step(2.2, .1);
		const bool bWait = Q.OnScreen() == 2 && Q.Waiting() == 2;
		Q.Step(3.2, 1.);
		const FString First = Shows(Q, ELane::Hint);
		const bool bFirstAlone = Q.OnScreen() == 1;
		Q.Step(3.6, .4);
		Check(bWait && bFirstAlone && First.StartsWith(TEXT("TRACKING")) && Q.MostOnScreen == 2 && Q.Shown == 4,
			TEXT("pacing: two on screen in all, the caption counted; the NEXT step goes before the catalog's news"));
		FS47MessageQueue B;
		B.bPacing = true;
		B.Step(0, 0);
		B.Push(TEXT("Result one."), 8.f, E::Hint);
		B.Step(.1, .1);
		B.Step(2, 1.9);
		B.Push(TEXT("Result two."), 8.f, E::Hint);
		B.Step(2.1, .1);
		const bool bTwoShort = B.ShowingCount(ELane::Hint) == 2;
		B.Push(TEXT("WALKIE 1, DALE: Listen."), 3.f, E::Dale);
		B.Step(2.2, .1);
		const FItem* Back = B.Queue.Num() == 1 ? &B.Queue[0] : nullptr;
		Check(bTwoShort && B.OnScreen() == 2 && Shows(B, ELane::Speech).StartsWith(TEXT("WALKIE")) && Back && Back->Text == TEXT("Result two.") && Back->Secs > 7.f,
			TEXT("pacing: a caption coming in sends the newer short line back to wait with the time it had left"));
	}
	{
		// blocks: within JoinWithin one; the same subject in its place; the NEXT line last
		FS47MessageQueue Q;
		Q.bPacing = true;
		TArray<FString> Notes;
		Q.OnNote = [&Notes](const FString& K, const FString& X) { Notes.Add(K + TEXT(" ") + X); };
		Q.Step(0, 0);
		Q.Push(TEXT("Backup generator running. The mains carry the station."), 4.f, E::Hint);
		Q.Push(TEXT("Done: the standby generator. On tomorrow's 08:00 slip."), 4.f, E::Hint);
		Q.Step(.1, .1);
		const bool bOne = Q.OnScreen() == 1 && Q.Waiting() == 0 && Shows(Q, ELane::Hint) == TEXT("Backup generator running. The mains carry the station.\nDone: the standby generator. On tomorrow's 08:00 slip.");
		Q.Step(3, 2.9);
		Q.Push(TEXT("Backup generator stopped. Remaining tank fuel is retained."), 4.f, E::Hint);
		Q.Step(3.1, .1);
		const FItem* G = Q.Showing(ELane::Hint);
		const bool bState = Q.OnScreen() == 1 && G && G->Text == TEXT("Backup generator stopped. Remaining tank fuel is retained.\nDone: the standby generator. On tomorrow's 08:00 slip.") && G->Rev == 2 && G->Until > 6.;
		FS47MessageQueue R;
		R.bPacing = true;
		R.Step(0, 0);
		R.Push(TEXT("RECORDING COMPLETE. The original is kept. NEXT: OPS (corner PC), DAILY WORK: register it."), 5.f, E::Hint);
		R.Push(TEXT("RECEIVER / 3C 286: A SLOW EVEN SWELL."), 5.f, E::Hint);
		R.Step(.1, .1);
		R.Step(2, 1.9);
		R.Push(TEXT("Chart collected."), 3.f, E::Hint);
		R.Step(2.1, .1);
		Check(bOne && bState && Notes.Num() == 2 && Notes[0].StartsWith(TEXT("TOAST(merged) Done:"))
			&& Shows(R, ELane::Hint) == TEXT("RECORDING COMPLETE. The original is kept.\nRECEIVER / 3C 286: A SLOW EVEN SWELL.\nNEXT: OPS (corner PC), DAILY WORK: register it.") && R.OnScreen() == 2,
			TEXT("pacing: results within 1.5 s are one block with the NEXT line last; running, then stopped, in its place; a line 2 s later is its own"));
	}
	{
		// the same words within a minute: once, unless the subject's state changed in between
		FS47MessageQueue Q;
		Q.bPacing = true;
		const FString Low = TEXT("TAKE LEVEL DRIFTING LOW. Trim GAIN up a step or two."), High = TEXT("TAKE LEVEL DRIFTING HIGH. Trim GAIN down a step or two."); // (40 characters or more: the minute's window)
		Q.Step(0, 0); Q.Push(Low, 4.f, E::Hint); Q.Step(.1, .1); Q.Step(5, 4.9);
		Q.Step(16, 11); Q.Push(Low, 4.f, E::Hint); Q.Step(16.1, .1);
		const bool bOnce = Q.Suppressed == 1 && Q.OnScreen() == 0;
		Q.Step(20, 3.9); Q.Push(High, 4.f, E::Hint); Q.Step(20.1, .1);
		const bool bHigh = Shows(Q, ELane::Hint) == High;
		Q.Step(30, 9.9); Q.Push(Low, 4.f, E::Hint); Q.Step(30.1, .1);
		const bool bFlip = Shows(Q, ELane::Hint) == Low;
		Q.Step(35, 4.9); Q.Step(46, 11); Q.Push(Low, 4.f, E::Hint); Q.Step(46.1, .1);
		const bool bAgain = Q.Suppressed == 2 && Q.OnScreen() == 0;
		Q.Step(100, 53.9); Q.Push(Low, 4.f, E::Hint); Q.Step(100.1, .1);
		Check(bOnce && bHigh && bFlip && bAgain && Shows(Q, ELane::Hint) == Low,
			TEXT("pacing: the same words within a minute are not shown again unless the state changed between (LOW, HIGH, LOW); after a minute they may"));
		// REVIEW2-20261124: a short line has 10 s; the time runs from the showing; a NEXT step replaced unseen comes again
		FS47MessageQueue S;
		S.bPacing = true;
		const FString Wall = TEXT("Closer to the wall.");
		S.Step(0, 0); S.Push(Wall, 3.f, E::Hint); S.Step(.1, .1); S.Step(4, 3.9);
		S.Step(15, 11); S.Push(Wall, 3.f, E::Hint); S.Step(15.1, .1);
		const bool bShortAgain = Shows(S, ELane::Hint) == Wall && S.Suppressed == 0 && DupWindow(Wall) == DupShort && DupWindow(Low) == DupWithin;
		FS47MessageQueue N;
		N.bPacing = true;
		const FString Pr = TEXT("PRINTER: Collect the chart from the tray now.");
		N.Step(0, 0);
		N.Push(TEXT("Parcel carried."), 40.f, E::Hint); N.Step(.1, .1);
		N.Step(2, 1.9); N.Push(TEXT("Field pay $6."), 40.f, E::Hint); N.Step(2.1, .1);
		N.Step(4, 1.9); N.Push(Pr, 4.f, E::Hint); N.Step(4.1, .1);
		N.Step(6, 1.9); N.Push(TEXT("TRACKING (right PC): Command sent."), 4.f, E::Hint); N.Step(6.1, .1);
		const bool bGone = !N.Queue.ContainsByPredicate([&Pr](const FItem& I) { return I.Parts.Contains(Pr); });
		N.Step(9, 2.9); N.Push(Pr, 4.f, E::Hint); N.Step(9.1, .1);
		const bool bBackIn = N.Queue.ContainsByPredicate([&Pr](const FItem& I) { return I.Parts.Contains(Pr); }) && N.Suppressed == 0;
		Check(bShortAgain && bGone && bBackIn,
			TEXT("pacing: a short line again after 10 s is shown; a NEXT step replaced before it was seen is not a duplicate when it comes again"));
		// readouts: one updating line
		FS47MessageQueue T3;
		T3.bPacing = true;
		T3.Step(0, 0); T3.Push(TEXT("TRACKING: NORTH / LEVEL 35%"), 3.f, E::Hint); T3.Step(.1, .1);
		T3.Step(8, 7.9); T3.Push(TEXT("TRACKING: SOUTH / LEVEL 39%"), 3.f, E::Hint); T3.Step(8.1, .1);
		const FItem* Rd = T3.Showing(ELane::Hint);
		Check(Rd && T3.OnScreen() == 1 && Rd->Text == TEXT("TRACKING: NORTH / LEVEL 35%; SOUTH / LEVEL 39%") && Rd->Until > 16.,
			TEXT("pacing: the cross's readings are one line that grows as each point reads"));
	}
	{
		// stale flavour, a newer NEXT step, the thought's quiet moment
		FS47MessageQueue Q;
		Q.bPacing = true;
		Q.Step(0, 0);
		Q.Push(TEXT("Parcel carried."), 40.f, E::Hint); Q.Step(.1, .1);
		Q.Step(2, 1.9); Q.Push(TEXT("Field pay $6."), 40.f, E::Hint); Q.Step(2.1, .1);
		Q.Step(4, 1.9); Q.Push(TEXT("NEW ON THE CATALOG: Field cot, $20."), 3.f, E::Hint);
		Q.Push(TEXT("~ Quiet out here."), 4.f, E::Thought); Q.Step(4.1, .1);
		Q.Step(6, 1.9); Q.Push(TEXT("PRINTER: Collect the chart."), 4.f, E::Hint); Q.Step(6.1, .1);
		Q.Step(8, 1.9); Q.Push(TEXT("TRACKING (right PC): Command sent."), 4.f, E::Hint); Q.Step(8.1, .1);
		const bool bReplaced = Q.Waiting() == 3 && Q.Queue.ContainsByPredicate([](const FItem& I) { return I.Text.StartsWith(TEXT("TRACKING")); }) && !Q.Queue.ContainsByPredicate([](const FItem& I) { return I.Text.StartsWith(TEXT("PRINTER")); });
		Q.Step(13, 4.9);
		const bool bThoughtWaits = Q.Queue.ContainsByPredicate([](const FItem& I) { return I.Pri == E::Thought; });
		Q.Step(25, 12);
		Check(bReplaced && bThoughtWaits && Q.Waiting() == 2 && Q.Queue.ContainsByPredicate([](const FItem& I) { return I.Text.StartsWith(TEXT("TRACKING")); }) && Q.Dropped == 2,
			TEXT("pacing: a newer NEXT step takes the older one's place; flavour goes after 20 s of waiting, a thought waits on (REVIEW2-20261124: up to 60 s, as before)"));
		// REVIEW2-20261124: a one-time line is never let go for its age; a plain thought goes after 60 s
		FS47MessageQueue On;
		On.bPacing = true;
		On.Step(0, 0);
		On.Push(TEXT("Parcel carried."), 100.f, E::Hint); On.Step(.1, .1);
		On.Step(2, 1.9); On.Push(TEXT("Field pay $6."), 100.f, E::Hint); On.Step(2.1, .1);
		On.Push(TEXT("~ The walkie hisses out here."), 4.f, E::Thought, {}, {}, true);
		On.Push(TEXT("~ Quiet out here."), 4.f, E::Thought);
		On.Step(2.2, .1); On.Step(70, 67.8);
		const bool bOnceWaits = On.Waiting() == 1 && On.Queue[0].bOnce;
		On.Step(103, 33); On.Step(106, 3);
		Check(bOnceWaits && Shows(On, ELane::Hint) == TEXT("~ The walkie hisses out here."),
			TEXT("pacing: a one-time line waits as long as it must and is shown; a plain thought is let go after a minute"));
		FS47MessageQueue W;
		W.bPacing = true;
		W.Step(0, 0);
		W.Push(TEXT("TRACKING (right PC): Command sent."), 3.f, E::Hint);
		W.Push(TEXT("~ Textbook."), 4.f, E::Thought);
		W.Step(.1, .1);
		const bool bNotWith = W.OnScreen() == 1 && Shows(W, ELane::Hint).StartsWith(TEXT("TRACKING"));
		W.Step(2, 1.9);
		const bool bStill = W.OnScreen() == 1 && W.Waiting() == 1;
		W.Step(3.2, 1.2);
		W.Step(3.6, .4);
		Check(bNotWith && bStill && W.OnScreen() == 1 && Shows(W, ELane::Hint) == TEXT("~ Textbook."),
			TEXT("pacing: a thought never comes with a NEXT step; it waits for the quiet after it"));
		// off: as before
		FS47MessageQueue O;
		O.Push(TEXT("Backup generator running."), 4.f, E::Hint);
		O.Push(TEXT("Done: the standby generator."), 4.f, E::Hint);
		O.Push(TEXT("WALKIE 1, DALE: That is her."), 3.f, E::Dale);
		O.Step(0, 0);
		Check(O.OnScreen() == 3 && O.Merged == 0, TEXT("pacing off: the queue as it was (three up, nothing joined)"));
	}
	// TOM-1127-19 (bOneVoice): one channel at a time, Dale's word before the log's, bursts spread
	{
		const FString Ops = TEXT("OPS: A Geiger-Muller tube is on the stores list now. A counter goes together at the CALIBRATION / REPAIR bench: the tube, a housing and a lead off a used recorder (Earl's back room), and a dry cell.");
		const FString Dale = TEXT("WALKIE 1, DALE: Saw your field record come in. Stores has a Geiger tube for you now. Put it in the housing off one of Earl's old recorders, with a lead and a dry cell, and you've got a counter.");
		const FString Printer = TEXT("There is a printout in the printer tray that nobody asked for. Documents, in your notebook.");
		Check(SameMeaning(Ops, Dale) && SameMeaning(Dale, Ops) && !SameMeaning(Printer, Dale) && !SameMeaning(TEXT("Noted for the case board: OUT ON THE LAND. The case board opens on Monday."), Dale)
			&& !SameMeaning(TEXT("WALKIE 1, DALE: Generator's down again. Get the fuel can from the garage."), TEXT("Backup generator running. Fuel at 40 percent in the garage tank.")),
			TEXT("one voice: OPS and Dale on the Geiger tube say the same; the printer, the case board, a generator's state and an errand do not"));
		auto Fresh = []() { FS47MessageQueue Q; Q.bPacing = true; Q.bOneVoice = true; Q.Step(0, 0); return Q; };
		{
			FS47MessageQueue Q = Fresh();
			Q.Push(TEXT("WALKIE 1, DALE: Where are you?"), 6.f, E::Dale);
			Q.Push(TEXT("Backup generator running."), 4.f, E::Hint);
			Q.Step(.1, .1);
			bool bApart = Q.OnScreen() == 1 && Shows(Q, ELane::Speech).StartsWith(TEXT("WALKIE"));
			Q.Step(3, 2.9);
			bApart &= Q.OnScreen() == 1 && Shows(Q, ELane::Hint).IsEmpty();
			Q.Step(6.2, 3.2);
			Check(bApart && Q.OnScreen() == 1 && Shows(Q, ELane::Hint) == TEXT("Backup generator running."), TEXT("one voice: the log waits while Dale's caption is up, and comes after it, never beside it"));
		}
		{
			FS47MessageQueue Q = Fresh();
			Q.Push(TEXT("Parcel carried."), 6.f, E::Hint);
			Q.Step(.1, .1);
			const bool bUp = Shows(Q, ELane::Hint) == TEXT("Parcel carried.");
			Q.Step(1, .9);
			Q.Push(TEXT("WALKIE 1, DALE: Come in."), 3.f, E::Dale);
			Q.Step(1.1, .1);
			const bool bBack = Q.OnScreen() == 1 && Shows(Q, ELane::Speech).StartsWith(TEXT("WALKIE")) && Q.Waiting() == 1;
			Q.Step(4.2, 3.1);
			Q.Step(6.2, 2);
			Check(bUp && bBack && Q.OnScreen() == 1 && Shows(Q, ELane::Hint) == TEXT("Parcel carried."), TEXT("one voice: a caption coming in sends the log's line back to wait, and it comes again after"));
		}
		{
			FS47MessageQueue Q = Fresh();
			bool bSpeaking = true;
			Q.Speaking = [&bSpeaking]() { return bSpeaking; };
			Q.Push(TEXT("Field pay $6."), 4.f, E::Hint);
			Q.Step(.1, .1);
			const bool bHeld = Q.OnScreen() == 0;
			bSpeaking = false;
			Q.Step(.2, .1);
			Check(bHeld && Shows(Q, ELane::Hint) == TEXT("Field pay $6."), TEXT("one voice: the log waits while Dale's voice is on the set"));
		}
		{
			FS47MessageQueue Q = Fresh();
			Q.Push(Ops, 8.f, E::Hint);
			Q.Step(.1, .1);
			const bool bOpsUp = Shows(Q, ELane::Hint) == Ops;
			Q.Push(Dale, 6.f, E::Dale);
			Q.Step(.2, .1);
			const bool bKept = Shows(Q, ELane::Speech) == Dale && Q.Waiting() == 0 && Q.OnScreen() == 1 && Q.SameAsDale == 1;
			const int32 Again = Q.Push(Ops, 8.f, E::Hint);
			const bool bNotAgain = Again == 0 && Q.SameAsDale == 2;
			Q.Step(70, 69.8);
			Q.Push(Ops, 8.f, E::Hint);
			Q.Step(70.1, .1);
			Check(bOpsUp && bKept && bNotAgain && Shows(Q, ELane::Hint) == Ops,
				TEXT("one voice: OPS and Dale saying the same within a minute: Dale's kept, the OPS line let go (waiting or pushed after); a minute on it may come again"));
		}
		{
			FS47MessageQueue Q = Fresh();
			const TCHAR* Burst[] = { TEXT("Backup generator running."), TEXT("Parcel carried."), TEXT("Water drawn."), TEXT("The kettle is warm."), TEXT("Fuel at half.") }; // plain lines only: pay is not spaced (the test below)
			TArray<double> Starts;
			int32 LastId = -1;
			for (int32 K = 0; K <= 600; ++K)
			{
				const double Tk = K / 10.;
				if (K % 20 == 0 && K / 20 < 5) Q.Push(Burst[K / 20], 3.f, E::Hint);
				Q.Step(Tk, K ? .1 : 0.);
				bool bTwo = Q.ShowingSlot(2) != nullptr;
				if (bTwo) { Starts.Add(-1); break; }
				if (const FItem* I = Q.ShowingSlot(1); I && I->Id != LastId) { LastId = I->Id; Starts.Add(Tk); }
			}
			bool bSpread = Starts.Num() == 5;
			for (int32 K = 0; K + 2 < Starts.Num(); ++K) bSpread &= Starts[K] >= 0 && Starts[K + 2] - Starts[K] >= 10. - 1e-6;
			Check(bSpread, *FString::Printf(TEXT("one voice: five lines two seconds apart are spread, one at a time, never three in ten seconds (%d shown)"), Starts.Num()));
		}
		{
			// review 27 Nov: money, a warning and a one-time line are not spaced, and go as Dale's only when they are his words exactly
			Check(Important(TEXT("Field pay $6."), E::Hint, false) && Important(TEXT("WARNING: tank low."), E::Hint, false) && Important(TEXT("The kettle."), E::Hint, true) && !Important(TEXT("The kettle is warm."), E::Hint, false)
				&& Identical(TEXT("OPS: Generator down."), TEXT("WALKIE 1, DALE: generator down.")) && !Identical(Ops, Dale),
				TEXT("one voice: pay, a warning and a one-time line must be seen; identical means the same words under any head"));
			FS47MessageQueue Q = Fresh();
			Q.Push(TEXT("Backup generator running."), 3.f, E::Hint);
			Q.Step(.1, .1);
			Q.Step(3.2, 3.1); // the line ends, its slot free after Gap
			Q.Step(3.5, .3);
			Q.Push(TEXT("Field pay $6."), 3.f, E::Hint);
			Q.Step(3.6, .1);
			const bool bNotSpaced = Shows(Q, ELane::Hint) == TEXT("Field pay $6.");
			FS47MessageQueue R = Fresh();
			const FString PayOps = TEXT("OPS: The Geiger tube is in stores, the counter at the bench, the housing and a lead off Earl's recorder, a dry cell. $12 paid.");
			R.Push(Dale, 6.f, E::Dale);
			R.Step(.1, .1);
			const int32 Kept = R.Push(PayOps, 6.f, E::Hint);
			const int32 Once = R.Push(TEXT("OPS: A Geiger tube is in stores: a counter at the bench, with a housing, a lead off Earl's recorder and a dry cell."), 6.f, E::Hint, {}, {}, true);
			Check(bNotSpaced && Kept != 0 && Once != 0 && R.SameAsDale == 0 && R.Waiting(ELane::Hint) >= 1,
				TEXT("one voice: a pay line comes without the burst's spacing; a pay line or a one-time line saying what Dale said is kept to be seen after him"));
		}
	}
	// PLAY-1127-B (7): Tom's worst case, ten texts in nine seconds mixing important and plain lines
	{
		FS47MessageQueue Q; Q.bPacing = true; Q.bOneVoice = true; Q.bBurst = true; Q.Step(0, 0);
		struct FIn { double At; const TCHAR* Text; E Pri; };
		const FIn In[] = {
			{ 0., TEXT("COUNTER / Pegged."), E::Danger }, { 0., TEXT("Backup generator running."), E::Hint },
			{ 1., TEXT("WALKIE 1, DALE: Where are you?"), E::Dale }, { 1., TEXT("Parcel carried."), E::Hint },
			{ 2., TEXT("Field pay $6."), E::Hint }, { 2., TEXT("Water drawn."), E::Hint },
			{ 3., TEXT("Field pay $6."), E::Hint }, { 3., TEXT("WALKIE 1, DALE: Come in."), E::Dale },
			{ 5., TEXT("The kettle is warm."), E::Hint }, { 9., TEXT("WARNING: tank low."), E::Hint } };
		TArray<double> Starts;
		TSet<FString> Up;
		int32 LastShown = 0, NextIn = 0;
		for (int32 K = 0; K <= 400; ++K)
		{
			const double Tk = K / 10.;
			while (NextIn < int32(UE_ARRAY_COUNT(In)) && In[NextIn].At <= Tk + 1e-9) { Q.Push(In[NextIn].Text, 3.f, In[NextIn].Pri); ++NextIn; }
			Q.Step(Tk, K ? .1 : 0.);
			for (int32 S = 0; S < FS47MessageQueue::Slots; ++S) if (const FItem* I = Q.ShowingSlot(S)) { Up.Add(I->Text); for (const FString& Part : I->Parts) Up.Add(Part); } // (a block shows its parts as one line)
			while (LastShown < Q.Shown) { Starts.Add(Tk); ++LastShown; }
		}
		int32 Most = 0;
		for (int32 K = 0; K < Starts.Num(); ++K) { int32 N = 0; for (double St : Starts) N += St >= Starts[K] && St < Starts[K] + 10. ? 1 : 0; Most = FMath::Max(Most, N); }
		// (a newer Dale caption replaces an older one not yet up, as before: only his last line must be seen)
		FString Missing;
		for (const TCHAR* Must : { TEXT("COUNTER / Pegged."), TEXT("WALKIE 1, DALE: Come in."), TEXT("Field pay $6."), TEXT("WARNING: tank low.") }) if (!Up.Contains(Must)) Missing += FString(Must) + TEXT(" ");
		const bool bAllImportant = Missing.IsEmpty();
		Check(Most <= 6 && bAllImportant && Q.Merged >= 1, *FString::Printf(TEXT("burst: ten texts in nine seconds show at most %d in any ten seconds (%d shown, merged %d, missing: %s), nothing important is lost, the repeated pay line is one"), Most, Q.Shown, Q.Merged, *Missing));
		FS47MessageQueue R; R.bBurst = true; R.Step(0, 0);
		R.Push(TEXT("Field pay $6."), 3.f, E::Hint); R.Push(TEXT("WARNING: tank low."), 3.f, E::Hint);
		R.Step(.1, .1);
		const bool bFirst = R.OnScreen() == 1;
		R.Step(1.7, 1.6);
		Check(bFirst && R.OnScreen() == 2, TEXT("burst: an important line waits 1.5 s after the last one came up, then comes"));
	}
	// FELT-0212 (s47.ui.DangerPriority): a danger cue goes first, past Dale's voice, the burst's spacing, the pacing and a thought's
	// quiet, and is not let go for its age; with the switch 0 the same line is the plain danger line Alert always gave
	{
		const FString Cue = TEXT("~ It knows I'm here.");
		auto Busy = [](int32 Danger)
		{
			FS47MessageQueue Q; Q.bPacing = true; Q.bOneVoice = true; Q.bBurst = true; Q.DangerFirst = Danger;
			Q.Hold = [](const FItem& I) { return I.Pri > EPri::Dale; }; // Dale's voice on the set for everything below him
			Q.Step(0, 0);
			Q.Push(TEXT("WALKIE 1, DALE: Where are you?"), 6.f, EPri::Dale);
			Q.Push(TEXT("~ Somebody was here."), 4.f, EPri::Thought);
			Q.Push(TEXT("CB: Breaker one-nine."), 4.f, EPri::Radio);
			Q.Step(.2, .2);
			return Q;
		};
		FS47MessageQueue On = Busy(1), Off = Busy(0);
		On.Push(Cue, 4.f, E::Danger); Off.Push(Cue, 4.f, E::Danger);
		On.Step(.3, .1); Off.Step(.3, .1);
		const FItem* Up = On.Showing(ELane::Speech);
		const bool bOffSpaced = Shows(Off, ELane::Speech) != Cue; // (the old danger line waits out the burst's spacing)
		Check(Up && Up->Text == Cue && Up->Pri == E::Cue && On.Waiting(ELane::Speech) >= 1, TEXT("felt: a danger cue is up at once, past the burst's spacing, Dale's caption back to wait behind it"));
		Off.Step(2., 1.7);
		const FItem* OffUp = Off.Showing(ELane::Speech);
		Check(bOffSpaced && OffUp && OffUp->Text == Cue && OffUp->Pri == E::Danger, TEXT("felt: with s47.ui.DangerPriority 0 the line is the plain danger line it always was"));
		// held back from the screen (a cue of its own weight up), it waits its turn, and goes once its moment is over
		FS47MessageQueue W; W.bPacing = true; W.DangerFirst = 1; W.Step(0, 0);
		W.Push(TEXT("~ First."), 30.f, E::Danger); W.Step(.1, .1);
		W.Push(TEXT("~ Second."), 4.f, E::Danger); W.Step(5, 4.9);
		const bool bWaits = W.Waiting(ELane::Speech) == 1 && Shows(W, ELane::Speech) == TEXT("~ First.");
		W.Step(5 + CueStale + 1, CueStale + 1);
		Check(bWaits && W.Waiting(ELane::Speech) == 0, TEXT("felt: a cue behind a cue waits its turn, and goes once its moment (CueStale) is over"));
		Check(TierOf(Cue, E::Cue) == 0 && LaneOf(E::Cue) == ELane::Speech && E::Cue < E::Danger && E::Danger < E::Dale && E::Dale < E::Radio && E::Radio < E::Instrument && E::Instrument < E::Thought && E::Thought < E::Hint,
			TEXT("felt: the cue is first of the first tier on the caption's line; the order of the rest is as it was"));
	}
	// ATMOS-01 (s47.ui.QuietRoute): unrelated topics never merge, same instrument updates in place, CB fades cleanly, Dale precedes hint, danger interrupts speech, Tab drops stale advice
	{
		// 1. Two unrelated advices close in time (TRUCK + PHOTO LAB)
		FS47MessageQueue Old, Quiet;
		Old.bPacing = true; Old.bQuietRoute = false; Old.Step(0, 0);
		Quiet.bPacing = true; Quiet.bQuietRoute = true; Quiet.Step(0, 0);
		const FString TruckLine = TEXT("TRUCK / 12 km this trip.");
		const FString PhotoLine = TEXT("PHOTO LAB: Develop the film at the wet bench.");
		Old.Push(TruckLine, 4.f, E::Hint); Old.Push(PhotoLine, 4.f, E::Hint); Old.Step(.2, .2);
		Quiet.Push(TruckLine, 4.f, E::Hint, {}, {}, false, TEXT("truck.trip"), EPurpose::Log);
		Quiet.Push(PhotoLine, 4.f, E::Hint, {}, {}, false, TEXT("photo.lab"), EPurpose::Advice);
		Quiet.Step(.2, .2);
		const bool bOldMerged = Old.Merged >= 1 && Old.UnrelatedMerges >= 1 && Shows(Old, ELane::Hint).Contains(TEXT("\n"));
		const bool bQuietSplit = Quiet.Merged == 0 && Quiet.UnrelatedMerges == 0 && !Shows(Quiet, ELane::Hint).Contains(TEXT("PHOTO LAB"));
		// 2. Same instrument readout updates in place under QuietRoute
		FS47MessageQueue ReadoutQ; ReadoutQ.bPacing = true; ReadoutQ.bQuietRoute = true; ReadoutQ.Step(0, 0);
		ReadoutQ.Push(TEXT("TRACKING: NORTH / LEVEL 35%"), 3.f, E::Hint, {}, {}, false, TEXT("tracking.read"), EPurpose::ActionResult);
		ReadoutQ.Step(.1, .1);
		ReadoutQ.Step(6, 5.9);
		ReadoutQ.Push(TEXT("TRACKING: SOUTH / LEVEL 39%"), 3.f, E::Hint, {}, {}, false, TEXT("tracking.read"), EPurpose::ActionResult);
		ReadoutQ.Step(6.1, .1);
		const FItem* RdItem = ReadoutQ.Showing(ELane::Hint);
		const bool bReadoutOk = RdItem && ReadoutQ.OnScreen() == 1 && RdItem->Text == TEXT("TRACKING: NORTH / LEVEL 35%; SOUTH / LEVEL 39%");
		// 3. CB while previous line ends / Gap, then next CB enters cleanly
		FS47MessageQueue CbQ; CbQ.bPacing = true; CbQ.bQuietRoute = true; CbQ.Step(0, 0);
		CbQ.Push(TEXT("CB: Line one."), 2.f, E::Radio, {}, {}, false, TEXT("cb.1"), EPurpose::Speech);
		CbQ.Step(.1, .1);
		CbQ.Step(2.2, 2.1); // ended, FreeAt[0] = 2.2 + Gap (2.55)
		const bool bCbGap = Shows(CbQ, ELane::Speech).IsEmpty();
		CbQ.Push(TEXT("CB: Line two."), 2.f, E::Radio, {}, {}, false, TEXT("cb.2"), EPurpose::Speech);
		CbQ.Step(2.6, .4);
		const bool bCbNext = Shows(CbQ, ELane::Speech) == TEXT("CB: Line two.");
		// 4. Dale over hint under QuietRoute + OneVoice
		FS47MessageQueue DaleQ; DaleQ.bPacing = true; DaleQ.bOneVoice = true; DaleQ.bQuietRoute = true; DaleQ.Step(0, 0);
		DaleQ.Push(TEXT("Parcel carried."), 4.f, E::Hint, {}, {}, false, TEXT("parcel"), EPurpose::ActionResult);
		DaleQ.Push(TEXT("WALKIE 1, DALE: Stay clear of the wash."), 4.f, E::Dale, {}, {}, false, TEXT("dale.wash"), EPurpose::Speech);
		DaleQ.Step(.1, .1);
		const bool bDaleFirst = Shows(DaleQ, ELane::Speech).StartsWith(TEXT("WALKIE")) && Shows(DaleQ, ELane::Hint).IsEmpty() && DaleQ.Waiting(ELane::Hint) == 1;
		// 5. Danger interrupts speech under QuietRoute
		FS47MessageQueue DangerQ; DangerQ.bPacing = true; DangerQ.bQuietRoute = true; DangerQ.Step(0, 0);
		DangerQ.Push(TEXT("RADIO: \"Static down the line.\""), 6.f, E::Radio, {}, {}, false, TEXT("radio.1"), EPurpose::Speech);
		DangerQ.Step(.1, .1);
		DangerQ.Step(1.5, 1.4);
		DangerQ.Push(TEXT("~ Something is by the fence."), 3.f, E::Danger, {}, {}, false, TEXT("danger.fence"), EPurpose::Danger);
		DangerQ.Step(1.6, .1);
		const bool bDangerCut = Shows(DangerQ, ELane::Speech) == TEXT("~ Something is by the fence.") && DangerQ.Waiting(ELane::Speech) == 1;
		// 6. Tab / context close drops stale advice while preserving once lines, speech, danger, action results and instruments
		FS47MessageQueue TabQ; TabQ.bPacing = true; TabQ.bOneVoice = true; TabQ.bQuietRoute = true; TabQ.Step(0, 0);
		TabQ.Push(TEXT("WALKIE 1, DALE: Hold there."), 4.f, E::Dale, {}, {}, false, TEXT("dale.hold"), EPurpose::Speech);
		TabQ.Push(TEXT("~ Old thought."), 4.f, E::Thought, {}, {}, false, TEXT("thought.old"), EPurpose::Advice);
		TabQ.Push(TEXT("Thermos in the cab."), 4.f, E::Hint, {}, {}, false, TEXT("cab.thermos"), EPurpose::Advice);
		TabQ.Push(TEXT("Barn and light captured."), 4.f, E::Hint, {}, {}, false, TEXT("alderete.photo.ok"), EPurpose::ActionResult);
		TabQ.Push(TEXT("COUNTER / Climbing."), 3.f, E::Instrument, {}, {}, false, TEXT("counter.inst"), EPurpose::Auto);
		TabQ.Push(TEXT("Important once."), 4.f, E::Hint, {}, {}, true, TEXT("once.1"), EPurpose::Advice);
		TabQ.Push(TEXT("COUNTER / Pegged."), 3.f, E::Danger, {}, {}, false, TEXT("counter.warn1"), EPurpose::Danger);
		TabQ.Push(TEXT("DANGER / Second alarm."), 3.f, E::Danger, {}, {}, false, TEXT("counter.warn2"), EPurpose::Danger);
		TabQ.Step(.1, .1);
		const int32 DroppedCtx = TabQ.DropStaleAdvice();
		const bool bCtxOk = DroppedCtx == 2 && TabQ.Queue.ContainsByPredicate([](const FItem& I) { return I.bOnce && I.EventId == TEXT("once.1"); })
			&& TabQ.Queue.ContainsByPredicate([](const FItem& I) { return I.Purpose == EPurpose::ActionResult; })
			&& TabQ.Queue.ContainsByPredicate([](const FItem& I) { return I.Pri == E::Instrument; })
			&& TabQ.Queue.ContainsByPredicate([](const FItem& I) { return I.Purpose == EPurpose::Danger; });
		Check(bOldMerged && bQuietSplit, TEXT("atmos-01: quiet route stops unrelated topic merges"));
		Check(bReadoutOk, TEXT("atmos-01: quiet route updates same instrument readout in place"));
		Check(bCbGap && bCbNext, TEXT("atmos-01: quiet route clears CB slot across gap before next line"));
		Check(bDaleFirst, TEXT("atmos-01: quiet route gives Dale priority over hints"));
		Check(bDangerCut, TEXT("atmos-01: quiet route lets danger cut ongoing speech"));
		Check(bCtxOk, TEXT("atmos-01: context close drops stale advice while keeping once, action result, instrument and danger"));
	}
	bOk &= S47TickText::SelfTest(Lines);
	bOk &= S47TruckHint::SelfTest(Lines);
	return bOk;
}

int32 S47TickText::WalkieBand(double Metres, double Near, double Mid)
{
	return Metres < Near ? 2 : Metres < Mid ? 1 : 0;
}

bool S47TickText::WalkieSays(bool bUp, int32 Band, int32 LastBand, double SinceSaid)
{
	return bUp && Band != LastBand && SinceSaid >= WalkieGap;
}

int32 S47TickText::CounterLevel(float Lifts, float Dose, int32 Prev)
{
	// up at .12 (climbing) and .85 (pegged), as before; down only a little under them
	const float Climb = Prev >= 1 ? .09f : .12f, Peg = Prev >= 2 ? .8f : .85f;
	if (Lifts <= Climb) return 0;
	return Dose > Peg ? 2 : 1;
}

bool S47TickText::CounterSays(bool bHeld, int32 Level, int32& Said)
{
	if (!bHeld) { Said = 0; return false; }
	if (Level > Said) { Said = Level; return true; }
	Said = Level;
	return false;
}

bool S47TickText::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool bPass, const TCHAR* Name) { Lines.Add(FString::Printf(TEXT("%s tick text: %s"), bPass ? TEXT("ok  ") : TEXT("FAIL"), Name)); bOk &= bPass; };
	Check(WalkieBand(100, 150, 450) == 2 && WalkieBand(300, 150, 450) == 1 && WalkieBand(800, 150, 450) == 0, TEXT("the walkie's three bands: near, between, far"));
	Check(!WalkieSays(false, 1, -1, 1e9) && WalkieSays(true, 1, -1, 1e9) && !WalkieSays(true, 1, 1, 1e9) && !WalkieSays(true, 2, 1, 12) && WalkieSays(true, 2, 1, 31),
		TEXT("the walkie's ticks in words only with the set up in hand, only when nearer or further, at most once in thirty seconds"));
	int32 Said = 0;
	const bool bPocket = !CounterSays(false, 1, Said);
	const bool bUp = CounterSays(true, 1, Said), bSame = !CounterSays(true, 1, Said), bPeg = CounterSays(true, 2, Said);
	const bool bDown = !CounterSays(true, 1, Said), bAgain = CounterSays(true, 2, Said);
	Check(bPocket && bUp && bSame && bPeg && bDown && bAgain && CounterLevel(.1f, .1f, 1) == 1 && CounterLevel(.1f, .1f, 0) == 0 && CounterLevel(.5f, .82f, 2) == 2 && CounterLevel(.5f, .82f, 1) == 1,
		TEXT("the counter in words only while held, and only when its level climbs; a little give at each threshold"));
	return bOk;
}

bool S47TruckHint::Due(FState& S, const TArray<FString>& Now)
{
	bool bSay = !S.bIntro;
	S.bIntro = true;
	for (const FString& Each : Now) bSay |= !S.Shown.Contains(Each);
	S.Shown.Empty();
	S.Shown.Append(Now);
	return bSay;
}

bool S47TruckHint::SelfTest(TArray<FString>& Lines)
{
	FState S;
	const TArray<FString> None, Tank = { TEXT("tank") }, TankAndParcel = { TEXT("tank"), TEXT("parcel") };
	const bool bFirst = Due(S, None), bAgain = Due(S, None);
	const bool bTank = Due(S, Tank), bTankAgain = Due(S, Tank), bParcel = Due(S, TankAndParcel), bLess = Due(S, Tank);
	const bool bFilled = Due(S, None), bEmptyAgain = Due(S, Tank);
	const bool bOk = bFirst && !bAgain && bTank && !bTankAgain && bParcel && !bLess && !bFilled && bEmptyAgain;
	Lines.Add(FString::Printf(TEXT("%s truck hint: once the first time in, then once for each new situation (the tank empty, a parcel aboard), again only when it comes back"), bOk ? TEXT("ok  ") : TEXT("FAIL")));
	return bOk;
}
