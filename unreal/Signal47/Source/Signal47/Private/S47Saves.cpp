#include "S47Saves.h"

#include "Engine/TextureRenderTarget2D.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#include "S47Image.h"
#include "Slate/WidgetRenderer.h"
#include "SS47Widgets.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SCanvas.h"
#include "Widgets/Text/STextBlock.h"

#if PLATFORM_UNIX
#include <fcntl.h>
#include <unistd.h>
#endif

DEFINE_LOG_CATEGORY_STATIC(LogS47Saves, Log, All);

namespace
{
	const FString REF = TEXT("idb:"), LS_REF = TEXT("ls:");

	// SAVE-SAFETY-20261116: a file's bytes on the disk itself before it is renamed into place
	bool WriteDurable(IPlatformFile& P, const FString& File, const FString& Text)
	{
		FTCHARToUTF8 U(*Text);
		TUniquePtr<IFileHandle> H(P.OpenWrite(*File, false, false));
		if (!H) return false;
		const bool bOk = (U.Length() == 0 || H->Write(reinterpret_cast<const uint8*>(U.Get()), U.Length())) && H->Flush(true); // Flush(true): fsync
		H.Reset();
		if (!bOk) P.DeleteFile(*File);
		return bOk;
	}
	// the directory's entry too (the rename itself survives a power cut)
	void SyncDir(const FString& Dir)
	{
#if PLATFORM_UNIX
		const int Fd = open(TCHAR_TO_UTF8(*FPaths::ConvertRelativePathToFull(Dir)), O_RDONLY | O_DIRECTORY);
		if (Fd >= 0) { fsync(Fd); close(Fd); }
#endif
	}
	bool AtomicWrite(const FString& Path, const FString& Text, const TFunctionRef<bool(const FString&)>* Good)
	{
		// The physical layer, not IFileManager::Move: FFileManagerGeneric::Move deletes the target before it renames (a kill in
		// between left only the .tmp). FUnixPlatformFile::MoveFile is rename(2), which replaces the target in one step.
		IPlatformFile& P = IPlatformFile::GetPlatformPhysical();
		const FString Tmp = Path + TEXT(".tmp");
		P.CreateDirectoryTree(*FPaths::GetPath(Path));
		if (!WriteDurable(P, Tmp, Text)) return false;
		if (!S47Saves::TestStopBeforeRename().IsEmpty() && Path.EndsWith(S47Saves::TestStopBeforeRename())) { S47Saves::TestStopBeforeRename().Reset(); return false; } // tests: killed here
		if (Good && P.FileExists(*Path))
		{
			// the previous good generation is kept as .bak (a damaged one never replaces a good backup)
			FString Old;
			if (FFileHelper::LoadFileToString(Old, *Path) && (*Good)(Old))
			{
				const FString Bak = Path + TEXT(".bak"), BakTmp = Bak + TEXT(".tmp");
				if (WriteDurable(P, BakTmp, Old) && !P.MoveFile(*Bak, *BakTmp)) P.DeleteFile(*BakTmp);
			}
		}
		if (!P.MoveFile(*Path, *Tmp)) { P.DeleteFile(*Tmp); return false; }
		SyncDir(FPaths::GetPath(Path));
		return true;
	}
	bool GoodRecord(const FString& Text)
	{
		const S47J::FObj R = S47J::Read(Text);
		return R.IsValid() && !S47J::Str(R, TEXT("id")).IsEmpty() && S47J::Obj(R, TEXT("state")).IsValid();
	}
	FString Stamp() { return FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")); }

	bool IsPhotoUrl(const FString& U) { return U.StartsWith(TEXT("data:")) || U.StartsWith(REF) || U.StartsWith(LS_REF); }

	// photos(): every photograph in a state, wherever it sits (chapter one's prints, later chapters):
	// an object with a string id and a string url that is a picture or a reference to one
	void Photos(const TSharedPtr<FJsonValue>& V, TArray<TSharedPtr<FJsonObject>>& Out, int32 Depth = 0)
	{
		if (!V.IsValid() || Depth > 6) return;
		if (V->Type == EJson::Object)
		{
			const TSharedPtr<FJsonObject> O = V->AsObject();
			if (!O.IsValid()) return;
			if (O->HasTypedField<EJson::String>(TEXT("id")) && O->HasTypedField<EJson::String>(TEXT("url")) && IsPhotoUrl(O->GetStringField(TEXT("url"))))
			{
				Out.Add(O);
				return;
			}
			for (const auto& KV : O->Values) Photos(KV.Value, Out, Depth + 1);
		}
		else if (V->Type == EJson::Array)
		{
			for (const TSharedPtr<FJsonValue>& X : V->AsArray()) Photos(X, Out, Depth + 1);
		}
	}
	TArray<TSharedPtr<FJsonObject>> PhotosOf(const S47J::FObj& State)
	{
		TArray<TSharedPtr<FJsonObject>> Out;
		if (State.IsValid()) Photos(MakeShared<FJsonValueObject>(State), Out);
		return Out;
	}

	// A stand-in print when a photograph has gone missing (site data cleared in between): the paper,
	// the black of the print and PRINT NOT AVAILABLE on it, 508 x 360 (saves.ts missingPrint)
	FString DrawMissingPrint()
	{
		const FLinearColor Paper = FLinearColor::FromSRGBColor(FColor(0xeb, 0xe5, 0xd3)), Black = FLinearColor::FromSRGBColor(FColor(0x1b, 0x1a, 0x18));
		TArray<FColor> Px;
		UTextureRenderTarget2D* RT = NewObject<UTextureRenderTarget2D>();
		if (RT && FSlateApplication::IsInitialized())
		{
			RT->InitCustomFormat(508, 360, PF_B8G8R8A8, false);
			RT->UpdateResourceImmediate(true);
			const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
			TSharedRef<SWidget> W = SNew(SBorder).BorderImage(White).BorderBackgroundColor(Paper).Padding(0)
				[
					SNew(SCanvas)
					+ SCanvas::Slot().Position(FVector2D(14, 14)).Size(FVector2D(480, 300))[SNew(SBorder).BorderImage(White).BorderBackgroundColor(Black)]
					// g.font = '22px "Special Elite"', centred on x 254 with the baseline at 170
					+ SCanvas::Slot().Position(FVector2D(0, 170 - 22)).Size(FVector2D(508, 30))
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("PRINT NOT AVAILABLE"))).Font(S47Style::FontRaw(TEXT("SpecialElite-Regular.ttf"), 22.f)).Justification(ETextJustify::Center) /* a texture: no UI text size */
						.ColorAndOpacity(FLinearColor::FromSRGBColor(FColor(0xd8, 0xd0, 0xbc)))
					]
				];
			FWidgetRenderer R(true);
			R.DrawWidget(RT, W, FVector2D(508, 360), 0.f);
			FlushRenderingCommands();
			S47Image::ReadPixels(RT, Px);
		}
		if (Px.Num() != 508 * 360)
		{
			// (no renderer: the paper and the black without the words)
			Px.SetNumUninitialized(508 * 360);
			for (int32 Y = 0; Y < 360; ++Y) for (int32 X = 0; X < 508; ++X)
				Px[Y * 508 + X] = (X >= 14 && X < 494 && Y >= 14 && Y < 314 ? Black : Paper).ToFColor(true);
		}
		return S47Image::ToDataUrl(Px, 508, 360, true, 80);
	}
}

// ---------- names and keys ----------

FString S47Saves::SaveId(int32 CaseId, const FString& Kind, int32 Slot)
{
	return FString::Printf(TEXT("%d:%s:%d"), CaseId, *Kind, Slot);
}

FString S47Saves::PhotoKey(const FString& Url)
{
	// cyrb53: a quick 53-bit string hash, plenty to tell photographs apart (on UTF-16 code units,
	// as charCodeAt; the multiplications wrap at 32 bits as Math.imul)
	uint32 H1 = 0xdeadbeefu, H2 = 0x41c6ce57u;
	for (int32 i = 0; i < Url.Len(); ++i)
	{
		const uint32 C = uint32(Url[i]);
		H1 = (H1 ^ C) * 2654435761u;
		H2 = (H2 ^ C) * 1597334677u;
	}
	H1 = ((H1 ^ (H1 >> 16)) * 2246822507u) ^ ((H2 ^ (H2 >> 13)) * 3266489909u);
	H2 = ((H2 ^ (H2 >> 16)) * 2246822507u) ^ ((H1 ^ (H1 >> 13)) * 3266489909u);
	uint64 V = (uint64(H2 & 2097151u) << 32) | uint64(H1);
	// toString(36)
	FString S;
	do { const int32 D = int32(V % 36); S.InsertAt(0, TCHAR(D < 10 ? TEXT('0') + D : TEXT('a') + D - 10)); V /= 36; } while (V);
	return TEXT("p") + S;
}

double S47Saves::NowMs()
{
	return (FDateTime::UtcNow() - FDateTime(1970, 1, 1)).GetTotalMilliseconds();
}

FString& S47Saves::TestStopBeforeRename() { static FString S; return S; }
bool S47Saves::WriteAtomic(const FString& Path, const FString& Text, TFunctionRef<bool(const FString&)> Good) { return AtomicWrite(Path, Text, &Good); }
bool S47Saves::WriteAtomic(const FString& Path, const FString& Text) { return AtomicWrite(Path, Text, nullptr); }

FString S47Saves::BuildVersion()
{
	FString V;
	if (GConfig && !GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), V, GGameIni))
		GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), V, GEngineIni);
	return V;
}

TMap<FString, TSharedPtr<FJsonValue>> S47Saves::UnknownFields(const S47J::FObj& Saved, const S47J::FObj& RoundTrip)
{
	TMap<FString, TSharedPtr<FJsonValue>> Out;
	if (!Saved.IsValid()) return Out;
	for (const auto& KV : Saved->Values) if (!RoundTrip.IsValid() || !RoundTrip->HasField(KV.Key)) Out.Add(FString(*KV.Key), KV.Value);
	return Out;
}
void S47Saves::KeepUnknown(const S47J::FObj& Out, const TMap<FString, TSharedPtr<FJsonValue>>& Unknown)
{
	if (!Out.IsValid()) return;
	for (const auto& KV : Unknown) if (!Out->HasField(KV.Key)) Out->SetField(KV.Key, KV.Value);
}

FString S47State::CheckpointTitle(const FString& Checkpoint)
{
	// state.ts CHAPTERS
	if (Checkpoint == TEXT("routine")) return TEXT("Evening Shift: Reference Round");
 if (Checkpoint == TEXT("nightService")) return TEXT("Night Shift: Caliche Feeder / Residual");
	if (Checkpoint == TEXT("residual")) return TEXT("Prologue: Night Shift");
	if (Checkpoint == TEXT("chapter1")) return TEXT("The Second Exposure");
	if (Checkpoint == TEXT("chapter2")) return TEXT("The Amended Record");
	if (Checkpoint == TEXT("chapter3")) return TEXT("The Survey Station");
	return FString();
}

// ---------- the card ----------

void FS47SaveMeta::Write(const S47J::FObj& O) const
{
	S47J::Set(O, TEXT("id"), Id);
	S47J::Set(O, TEXT("caseId"), CaseId);
	S47J::Set(O, TEXT("kind"), Kind);
	S47J::Set(O, TEXT("slot"), Slot);
	S47J::Set(O, TEXT("savedAt"), SavedAt);
	S47J::Set(O, TEXT("playtime"), Playtime);
	S47J::Set(O, TEXT("chapter"), Chapter);
	S47J::Set(O, TEXT("place"), Place);
	S47J::Set(O, TEXT("clock"), Clock);
	S47J::SetOrNull(O, TEXT("thumb"), Thumb);
	S47J::Set(O, TEXT("photos"), Photos);
	S47J::Set(O, TEXT("version"), Version);
	S47J::Set(O, TEXT("rev"), Rev);
	S47J::Set(O, TEXT("build"), Build);
}

FS47SaveMeta FS47SaveMeta::Read(const S47J::FObj& O)
{
	FS47SaveMeta M;
	M.Id = S47J::Str(O, TEXT("id"));
	M.CaseId = S47J::Int(O, TEXT("caseId"));
	M.Kind = S47J::Str(O, TEXT("kind"));
	M.Slot = S47J::Int(O, TEXT("slot"));
	M.SavedAt = S47J::Num(O, TEXT("savedAt"));
	M.Playtime = S47J::Num(O, TEXT("playtime"));
	M.Chapter = S47J::Str(O, TEXT("chapter"));
	M.Place = S47J::Str(O, TEXT("place"));
	M.Clock = S47J::Str(O, TEXT("clock"));
	M.Thumb = S47J::Str(O, TEXT("thumb"));
	M.Photos = S47J::Strs(O, TEXT("photos"));
	M.Version = S47J::Int(O, TEXT("version"), 2);
	M.Rev = S47J::Int(O, TEXT("rev"), 0);
	M.Build = S47J::Str(O, TEXT("build"));
	return M;
}

// ---------- the store ----------

FS47SaveStore::FS47SaveStore(const FString& InDir)
	: Dir(InDir.IsEmpty() ? FPaths::ProjectSavedDir() / TEXT("SaveGames") : InDir)
{
	Now = [] { return S47Saves::NowMs(); };
	MissingPrint = [] { return DrawMissingPrint(); };
}

FString FS47SaveStore::SavePath(const FString& Id) const { return Dir / (TEXT("save-") + Id.Replace(TEXT(":"), TEXT("-")) + TEXT(".json")); }
FString FS47SaveStore::PhotoPath(const FString& Key) const { return Dir / TEXT("photos") / (Key + TEXT(".txt")); }
FString FS47SaveStore::ActivePath() const { return Dir / TEXT("active.json"); }

bool FS47SaveStore::WriteFile(const FString& Path, const FString& Text) const
{
	// written beside, flushed and renamed into place, so a file is never half there (SAVE-SAFETY-20261116)
	return S47Saves::WriteAtomic(Path, Text);
}

void FS47SaveStore::KeepRawKeys(const FString& File)
{
	// the prints a set-aside file points at, read from its text (it may not parse): 'idb:<key>' and 'ls:<key>'
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *File)) return;
	for (const FString& Ref : { REF, LS_REF })
	{
		int32 At = 0;
		while ((At = Text.Find(Ref, ESearchCase::CaseSensitive, ESearchDir::FromStart, At)) != INDEX_NONE)
		{
			At += Ref.Len();
			int32 End = At;
			while (End < Text.Len() && FChar::IsAlnum(Text[End])) ++End;
			if (End > At) KeptPhotos.Add(Text.Mid(At, End - At));
			At = End;
		}
	}
}

void FS47SaveStore::Init()
{
 bStoryCompleted=bTitle47Erased=false; bCompletionWritable=true;
 const FString Progress=Dir/TEXT("story-completion.json"); FString CompletionText;
 if(IFileManager::Get().FileExists(*Progress))
 {
  const auto O=FFileHelper::LoadFileToString(CompletionText,*Progress)?S47J::Read(CompletionText):nullptr;
  const auto V=O?O->TryGetField(TEXT("v")):nullptr;
  bCompletionWritable=V && V->Type==EJson::Number && V->AsNumber()==1;
  if(bCompletionWritable)
  {
   bStoryCompleted=S47J::Bool(O,TEXT("storyCompleted"));
   bTitle47Erased=bStoryCompleted && S47J::Bool(O,TEXT("title47Erased"));
  }
 }
	Metas.Empty();
	Stored.Empty();
	IFileManager& F = IFileManager::Get();
	F.MakeDirectory(*(Dir / TEXT("photos")), true);
	bFallback = !F.DirectoryExists(*(Dir / TEXT("photos")));
	BakPhotos.Empty();
	KeptPhotos.Empty();
	Notices.Reset();
	// SAVE-SAFETY-20261116: each save with its .tmp (a write that was not renamed into place) and .bak (the generation before).
	// A damaged main file is moved to corrupt/ (never deleted; its prints are kept) and the .tmp or the .bak takes its place.
	IPlatformFile& P = IPlatformFile::GetPlatformPhysical();
	TSet<FString> Bases;
	for (const TCHAR* Ext : { TEXT(""), TEXT(".tmp"), TEXT(".bak") })
	{
		TArray<FString> Files;
		F.FindFiles(Files, *(Dir / (FString(TEXT("save-*.json")) + Ext)), true, false);
		for (const FString& N : Files) Bases.Add(N.LeftChop(FCString::Strlen(Ext)));
	}
	auto ReadGood = [](const FString& File, FString& Text) -> S47J::FObj
	{
		if (!IFileManager::Get().FileExists(*File) || !FFileHelper::LoadFileToString(Text, *File) || !GoodRecord(Text)) return nullptr;
		return S47J::Read(Text);
	};
	for (const FString& N : Bases)
	{
		const FString Main = Dir / N, Tmp = Main + TEXT(".tmp"), Bak = Main + TEXT(".bak");
		FString MainText, TmpText, BakText;
		S47J::FObj R = ReadGood(Main, MainText);
		const S47J::FObj RT = ReadGood(Tmp, TmpText), RB = ReadGood(Bak, BakText);
		if (!R && F.FileExists(*Main))
		{
			const FString Aside = Dir / TEXT("corrupt") / (N + TEXT(".") + Stamp());
			P.CreateDirectoryTree(*(Dir / TEXT("corrupt")));
			if (P.MoveFile(*Aside, *Main)) KeepRawKeys(Aside);
			UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: %s could not be read; set aside as %s"), *N, *Aside);
			Notices.Add(RT || RB ? FString::Printf(TEXT("A damaged save (%s) was set aside. Its backup was used."), *N)
				: FString::Printf(TEXT("A damaged save (%s) could not be read. It was set aside, not deleted."), *N));
		}
		if (RT && (!R || S47J::Num(RT, TEXT("savedAt")) > S47J::Num(R, TEXT("savedAt"))))
		{
			// a whole, newer save written to its .tmp and not renamed into place (the game was stopped in between)
			if (P.MoveFile(*Main, *Tmp)) { R = RT; UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: %s recovered from its .tmp"), *N); }
		}
		if (!R && RB)
		{
			if (S47Saves::WriteAtomic(Main, BakText)) { R = RB; UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: %s restored from its .bak"), *N); }
		}
		if (!R) continue;
		const FS47SaveMeta M = FS47SaveMeta::Read(R);
		if (M.Id.IsEmpty()) continue;
		Metas.Add(M.Id, M);
		if (RB) BakPhotos.Add(M.Id, S47J::Strs(RB, TEXT("photos")));
	}
	// the prints of saves set aside earlier (corrupt/) and of cases put away by a new game (archive/) are not swept
	for (const TCHAR* Aside : { TEXT("corrupt"), TEXT("archive") })
	{
		TArray<FString> Kept;
		F.FindFilesRecursive(Kept, *(Dir / Aside), TEXT("*"), true, false);
		for (const FString& K : Kept) KeepRawKeys(K);
	}
	TArray<FString> Keys;
	F.FindFiles(Keys, *(Dir / TEXT("photos") / TEXT("*.txt")), true, false);
	for (const FString& K : Keys) Stored.Add(FPaths::GetBaseFilename(K));
	UE_LOG(LogS47Saves, Display, TEXT("S47: saves: %d in %s, %d photographs"), Metas.Num(), *Dir, Stored.Num());
}

bool FS47SaveStore::WriteCompletion(bool Completed,bool Erased)
{
 if(!bCompletionWritable || (!Completed && Erased)) return false;
 const auto O=S47J::New(); S47J::Set(O,TEXT("v"),1);
 S47J::Set(O,TEXT("storyCompleted"),Completed); S47J::Set(O,TEXT("title47Erased"),Erased);
 if(!IFileManager::Get().MakeDirectory(*Dir,true) || !WriteFile(Dir/TEXT("story-completion.json"),S47J::Write(O,true))) return false;
 bStoryCompleted=Completed;bTitle47Erased=Erased;return true;
}
bool FS47SaveStore::MarkStoryCompleted() { return bStoryCompleted || WriteCompletion(true,false); }
bool FS47SaveStore::MarkTitle47Erased() { return bStoryCompleted && (bTitle47Erased || WriteCompletion(true,true)); }

// ---------- reading ----------

TArray<FS47SaveMeta> FS47SaveStore::List(int32 CaseId) const
{
	TArray<FS47SaveMeta> L;
	for (const TPair<FString, FS47SaveMeta>& KV : Metas) if (CaseId == 0 || KV.Value.CaseId == CaseId) L.Add(KV.Value);
	L.StableSort([](const FS47SaveMeta& A, const FS47SaveMeta& B) { return A.SavedAt > B.SavedAt; });
	return L;
}

TOptional<FS47SaveMeta> FS47SaveStore::Latest(int32 CaseId) const
{
	const TArray<FS47SaveMeta> L = List(CaseId);
	return L.Num() ? TOptional<FS47SaveMeta>(L[0]) : TOptional<FS47SaveMeta>();
}

TArray<int32> FS47SaveStore::UsedCases() const
{
	TArray<int32> C;
	for (const TPair<FString, FS47SaveMeta>& KV : Metas) C.AddUnique(KV.Value.CaseId);
	C.Sort();
	return C;
}

int32 FS47SaveStore::FreeCase() const
{
	const TArray<int32> Used = UsedCases();
	for (int32 C = 1; C <= S47Saves::CASES; ++C) if (!Used.Contains(C)) return C;
	return 0;
}

int32 FS47SaveStore::Active() const
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *ActivePath())) return 0;
	const int32 C = S47J::Int(S47J::Read(Text), TEXT("activeCase"));
	return C >= 1 && C <= S47Saves::CASES ? C : 0;
}

int32 FS47SaveStore::FreeFreeformCase() const
{
	for (int32 C = 1; C <= S47Saves::CASES; ++C) if (List(C).Num() == 0) return C;
	for (int32 C = 1; C <= S47Saves::CASES; ++C)
	{
		const TArray<FS47SaveMeta> L = List(C);
		if (!L.ContainsByPredicate([this](const FS47SaveMeta& M) { return !IsStorySave(M.Id); })) return C;
	}
	return 0;
}

FString FS47SaveStore::NewerBuild(const FString& Id) const
{
	const FS47SaveMeta* M = Metas.Find(Id);
	return M && M->Newer() ? (M->Build.IsEmpty() ? FString(TEXT("unknown")) : M->Build) : FString();
}

void FS47SaveStore::SetActive(int32 CaseId)
{
	const S47J::FObj O = S47J::New();
	S47J::Set(O, TEXT("activeCase"), CaseId);
	WriteFile(ActivePath(), S47J::Write(O));
}

TOptional<FS47SaveMeta> FS47SaveStore::ContinueSave() const
{
	const int32 A = Active();
	TOptional<FS47SaveMeta> M = A ? Latest(A) : TOptional<FS47SaveMeta>();
	return M ? M : Latest();
}

bool FS47SaveStore::IsStorySave(const FString& Id) const
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *SavePath(Id))) return false; // unreadable: the ordinary load reports it
	const S47J::FObj State = S47J::Obj(S47J::Read(Text), TEXT("state"));
	if (!State.IsValid()) return false;
	return S47J::Str(State, TEXT("sessionMode"), TEXT("story")) != TEXT("freeform") || S47J::Obj(State, TEXT("storyDirector")).IsValid();
}

TOptional<FString> FS47SaveStore::ReadPhoto(const FString& Key)
{
	if (FailReads > 0) { --FailReads; return {}; }
	FString Url;
	if (!FFileHelper::LoadFileToString(Url, *PhotoPath(Key)) || Url.IsEmpty()) return {};
	return Url;
}

S47J::FObj FS47SaveStore::Load(const FString& Id)
{
	FString Text;
	if (!NewerBuild(Id).IsEmpty()) { UE_LOG(LogS47Saves, Warning, TEXT("S47: %s was saved by a newer build (%s); not opened"), *Id, *NewerBuild(Id)); return nullptr; }
	if (!FFileHelper::LoadFileToString(Text, *SavePath(Id))) return nullptr;
	const S47J::FObj R = S47J::Read(Text);
	const S47J::FObj State = S47J::Obj(R, TEXT("state"));
	if (!State.IsValid()) return nullptr;
	UE_LOG(LogS47Saves, Display, TEXT("S47: loaded %s"), *Id); // PLAYLOG-20261115: the play log reads it
	for (const TSharedPtr<FJsonObject>& P : PhotosOf(State))
	{
		const FString Url = P->GetStringField(TEXT("url")), PhotoId = P->GetStringField(TEXT("id"));
		const bool bLocal = Url.StartsWith(LS_REF);
		if (!bLocal && !Url.StartsWith(REF)) continue;
		const FString Key = Url.Mid(bLocal ? LS_REF.Len() : REF.Len());
		// one more try: a failed read is often a one-off
		TOptional<FString> Got = ReadPhoto(Key);
		if (!Got) Got = ReadPhoto(Key);
		if (Got)
		{
			if (bLocal == bFallback) Stored.Add(Key);
			P->SetStringField(TEXT("url"), *Got);
			P->RemoveField(TEXT("unavailable"));
			Unread.Remove(PhotoId);
		}
		else
		{
			const FString Shown = MissingPrint ? MissingPrint() : FString();
			Unread.Add(PhotoId, { Shown, Url });
			P->SetStringField(TEXT("url"), Shown);
			// A visible stand-in is not photographic evidence for a new investigation.
			P->SetBoolField(TEXT("unavailable"), true);
		}
	}
	// (SAVE-SAFETY-20261116: the case is made active by StartGame once the save is accepted, not here)
	return State;
}

// ---------- writing ----------

TOptional<FS47SaveMeta> FS47SaveStore::Save(int32 CaseId, const FString& Kind, int32 Slot, const S47J::FObj& State, const FS47SaveCard& Card, FString& OutError)
{
	// (the web version queues writes, as the game goes on while one waits its turn; here a write
	// is done before the call returns, so there is nothing to queue)
	// SAVE-SAFETY-20261116: a new game over a taken case puts the old one away now, at its first save, and back if this fails
	FString Arc;
	if (PendingReplace.Contains(CaseId))
	{
		if (!ArchiveCase(CaseId, Arc)) { OutError = TEXT("The old case could not be put away. Nothing was changed."); return {}; }
		PendingReplace.Remove(CaseId);
		GenerationAt.Remove(CaseId);
	}
	const int32 S = Slot < 0 ? NextAuto(CaseId) : Slot;
	TOptional<FS47SaveMeta> R = WriteRecord(CaseId, Kind, S, State, Card, OutError);
	if (!R && !Arc.IsEmpty())
	{
		IPlatformFile& P = IPlatformFile::GetPlatformPhysical();
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *(Arc / TEXT("*")), true, false);
		for (const FString& N : Files) if (!P.FileExists(*(Dir / N))) P.MoveFile(*(Dir / N), *(Arc / N));
		Init();
		PendingReplace.Add(CaseId);
	}
	return R;
}

bool FS47SaveStore::ArchiveCase(int32 CaseId, FString& OutDir)
{
	OutDir.Reset();
	IPlatformFile& P = IPlatformFile::GetPlatformPhysical();
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Dir / FString::Printf(TEXT("save-%d-*"), CaseId)), true, false);
	if (!Files.Num()) return true;
	const FString Arc = Dir / TEXT("archive") / FString::Printf(TEXT("%s-case%d"), *Stamp(), CaseId);
	if (!P.CreateDirectoryTree(*Arc)) return false;
	TArray<FString> Moved;
	for (const FString& N : Files)
	{
		if (!P.MoveFile(*(Arc / N), *(Dir / N)))
		{
			for (const FString& Back : Moved) P.MoveFile(*(Dir / Back), *(Arc / Back));
			return false;
		}
		Moved.Add(N);
	}
	for (const FS47SaveMeta& M : List(CaseId))
	{
		KeptPhotos.Append(M.Photos);
		if (const TArray<FString>* B = BakPhotos.Find(M.Id)) KeptPhotos.Append(*B);
		BakPhotos.Remove(M.Id);
		Metas.Remove(M.Id);
	}
	for (const FString& N : Moved) KeepRawKeys(Arc / N);
	SyncDir(Dir);
	OutDir = Arc;
	UE_LOG(LogS47Saves, Display, TEXT("S47: case %d put away in %s (%d files; nothing deleted)"), CaseId, *Arc, Moved.Num());
	return true;
}

int32 FS47SaveStore::NextAuto(int32 CaseId)
{
	// Autosaves take turns; one written less than a minute and a half ago is updated in place.
	TArray<FS47SaveMeta> Autos = List(CaseId).FilterByPredicate([](const FS47SaveMeta& M) { return M.Kind == TEXT("auto"); });
	// SAVE-SAFETY-20261116: and a new generation is begun at least every 8 minutes (Freeform autosaves every 30 s, so before this
	// one slot was updated all night and the other two never held an older night)
	const bool bFresh = Generation.Remove(CaseId) == 0;
	const double T = Now();
	const double* Began = GenerationAt.Find(CaseId);
	if (bFresh && Autos.Num() && T - Autos[0].SavedAt < 90000 && (!Began || T - *Began < 8 * 60000))
	{
		if (!Began) GenerationAt.Add(CaseId, T);
		return Autos[0].Slot;
	}
	GenerationAt.Add(CaseId, T);
	for (int32 i = 0; i < S47Saves::AUTO; ++i) if (!Autos.ContainsByPredicate([i](const FS47SaveMeta& M) { return M.Slot == i; })) return i;
	return Autos.Last().Slot; // the oldest
}

TOptional<FS47SaveMeta> FS47SaveStore::WriteRecord(int32 CaseId, const FString& Kind, int32 Slot, const S47J::FObj& State, const FS47SaveCard& Card, FString& OutError)
{
	const S47J::FObj Slim = S47J::Clone(State);
	TArray<FString> Keys;
	TArray<TPair<FString, FString>> ToStore;
	for (const TSharedPtr<FJsonObject>& P : PhotosOf(Slim))
	{
		FString Url = P->GetStringField(TEXT("url"));
		const FUnread* Lost = Unread.Find(P->GetStringField(TEXT("id")));
		if (Lost && Lost->Shown == Url) { Url = Lost->Ref; P->SetStringField(TEXT("url"), Url); } // still the stand-in: keep pointing at the original
		if (Url.StartsWith(REF)) { Keys.Add(Url.Mid(REF.Len())); continue; }
		if (Url.StartsWith(LS_REF)) { Keys.Add(Url.Mid(LS_REF.Len())); continue; }
		const FString Key = S47Saves::PhotoKey(Url);
		if (!Stored.Contains(Key) && !ToStore.ContainsByPredicate([&](const TPair<FString, FString>& T) { return T.Key == Key; })) ToStore.Add({ Key, Url });
		P->SetStringField(TEXT("url"), REF + Key);
		Keys.Add(Key);
	}
	FS47SaveMeta Meta;
	Meta.Id = S47Saves::SaveId(CaseId, Kind, Slot);
	if (const FS47SaveMeta* Was = Metas.Find(Meta.Id); Was && Was->Newer())
	{
		// SAVE-SAFETY-20261116: a newer build's save is never written over (this build would drop what it does not know)
		OutError = FString::Printf(TEXT("Saved by a newer build (%s). Not overwritten."), *NewerBuild(Meta.Id));
		return {};
	}
	Meta.Rev = S47Saves::FORMAT_REV; Meta.Build = S47Saves::BuildVersion();
	Meta.CaseId = CaseId; Meta.Kind = Kind; Meta.Slot = Slot; Meta.SavedAt = Now();
	Meta.Playtime = FMath::RoundHalfFromZero(Card.Playtime); Meta.Chapter = Card.Chapter; Meta.Place = Card.Place; Meta.Clock = Card.Clock; Meta.Thumb = Card.Thumb;
	for (const FString& K : Keys) Meta.Photos.AddUnique(K);
	const S47J::FObj Record = S47J::New();
	Meta.Write(Record);
	Record->SetObjectField(TEXT("state"), Slim);
	// photographs first, so a save never points at a print that is not there (all or none, as
	// the web version's one transaction)
	TArray<FString> Added;
	for (const TPair<FString, FString>& T : ToStore)
	{
		if (!WriteFile(PhotoPath(T.Key), T.Value))
		{
			for (const FString& K : Added) IFileManager::Get().Delete(*PhotoPath(K));
			OutError = TEXT("The photographs could not be stored.");
			return {};
		}
		Added.Add(T.Key);
	}
	for (const FString& K : Added) Stored.Add(K);
	if (!S47Saves::WriteAtomic(SavePath(Meta.Id), S47J::Write(Record), GoodRecord)) { OutError = TEXT("The save could not be written."); return {}; }
	// the generation before is the .bak now; its prints stay (Sweep)
	if (const FS47SaveMeta* Was = Metas.Find(Meta.Id)) BakPhotos.Add(Meta.Id, Was->Photos);
	Metas.Add(Meta.Id, Meta);
	// a new photograph under the same id has replaced the one that could not be read
	for (const TSharedPtr<FJsonObject>& P : PhotosOf(State))
	{
		const FString Url = P->GetStringField(TEXT("url")), PhotoId = P->GetStringField(TEXT("id"));
		const FUnread* U = Unread.Find(PhotoId);
		if (Url.StartsWith(TEXT("data:")) && (!U || U->Shown != Url)) Unread.Remove(PhotoId);
	}
	Sweep();
	UE_LOG(LogS47Saves, Display, TEXT("S47: saved %s (%s, %s, %s)"), *Meta.Id, *Meta.Chapter, *Meta.Place, *Meta.Clock);
	return Meta;
}

bool FS47SaveStore::Remove(const FString& Id, FString& OutError)
{
	if (!IFileManager::Get().Delete(*SavePath(Id), false, true, true)) { OutError = TEXT("The save could not be deleted."); return false; }
	// (its backup and any .tmp go with it, or the next start would bring the deleted save back)
	IFileManager::Get().Delete(*(SavePath(Id) + TEXT(".bak")), false, true, true);
	IFileManager::Get().Delete(*(SavePath(Id) + TEXT(".tmp")), false, true, true);
	Metas.Remove(Id);
	BakPhotos.Remove(Id);
	Sweep();
	return true;
}

bool FS47SaveStore::RemoveCase(int32 CaseId, FString& OutError)
{
	for (const FS47SaveMeta& M : List(CaseId)) if (!Remove(M.Id, OutError)) return false;
	if (Active() == CaseId) IFileManager::Get().Delete(*ActivePath(), false, true, true);
	return true;
}

void FS47SaveStore::Sweep()
{
	// Photographs no save points at any more are deleted.
	TSet<FString> Used;
	for (const TPair<FString, FS47SaveMeta>& KV : Metas) for (const FString& K : KV.Value.Photos) Used.Add(K);
	for (const TPair<FString, TArray<FString>>& KV : BakPhotos) Used.Append(KV.Value); // SAVE-SAFETY-20261116: the backups'
	Used.Append(KeptPhotos);                                                           // and the set-aside saves'
	TArray<FString> Stale;
	for (const FString& K : Stored) if (!Used.Contains(K)) Stale.Add(K);
	for (const FString& K : Stale) if (IFileManager::Get().Delete(*PhotoPath(K), false, true, true)) Stored.Remove(K);
}

// ---------- self test (after tools/saves.cjs) ----------

bool S47Saves::SelfTest(TArray<FString>& Out)
{
	bool bOk = true;
	auto Check = [&](const TCHAR* Name, bool bPass, const FString& Got = FString())
	{
		Out.Add(bPass ? FString::Printf(TEXT("ok  saves: %s"), Name) : FString::Printf(TEXT("FAIL saves: %s %s"), Name, *Got));
		bOk &= bPass;
	};
	// the photo keys, against the web version's own hash (node, 22 October 2026)
	Check(TEXT("photoKey empty"), PhotoKey(TEXT("")) == TEXT("pwvjl67o803"), PhotoKey(TEXT("")));
	Check(TEXT("photoKey a"), PhotoKey(TEXT("a")) == TEXT("p262p94epp1d"), PhotoKey(TEXT("a")));
	Check(TEXT("photoKey original"), PhotoKey(TEXT("data:image/jpeg;base64,T1JJR0lOQUxfUEhPVE8=")) == TEXT("p5kxyyvb0r9"));
	Check(TEXT("photoKey second"), PhotoKey(TEXT("data:image/jpeg;base64,U0VDT05EX1BIT1RP")) == TEXT("p1r2blb8iidk"));
	Check(TEXT("photoKey title"), PhotoKey(TEXT("SIGNAL / 47")) == TEXT("p15snohen7th"));
	Check(TEXT("saveId"), SaveId(2, TEXT("auto"), 1) == TEXT("2:auto:1"));
	Check(TEXT("checkpoint title"), S47State::CheckpointTitle(TEXT("chapter2")) == TEXT("The Amended Record") && S47State::CheckpointTitle(TEXT("chapter4")).IsEmpty());

	// SAVE-SAFETY-20261116: in the system's temporary folder, never under Saved
	const FString Root = FPaths::Combine(FPlatformProcess::UserTempDir(), FString::Printf(TEXT("S47SavesSelfTest-%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits)));
	const FString ORIGINAL = TEXT("data:image/jpeg;base64,T1JJR0lOQUxfUEhPVE8="), SECOND = TEXT("data:image/jpeg;base64,U0VDT05EX1BIT1RP"), STAND_IN = TEXT("data:image/jpeg;base64,UExBQ0VIT0xERVI=");
	double Clock = 1000000;
	int32 N = 0;
	auto Open = [&](const FString& D)
	{
		TSharedRef<FS47SaveStore> S = MakeShared<FS47SaveStore>(D);
		S->Now = [&Clock] { return Clock; };
		S->MissingPrint = [STAND_IN] { return STAND_IN; };
		S->Init();
		return S;
	};
	auto Fresh = [&] { return Root / FString::FromInt(++N); };
	FS47SaveCard Card;
	Card.Chapter = TEXT("Chapter 1: The Second Exposure"); Card.Place = TEXT("Photo lab"); Card.Clock = TEXT("02:40"); Card.Playtime = 600;
	auto CaseWith = [](const FString& Url)
	{
		// { v: 2, checkpoint: 'chapter1', area: 'saro', pose: null, case: { s: { f1: { id: 'frame01', url } }, notes: [], clock: 9600 } }
		const S47J::FObj F1 = S47J::New(); S47J::Set(F1, TEXT("id"), TEXT("frame01")); S47J::Set(F1, TEXT("url"), Url);
		const S47J::FObj S = S47J::New(); S47J::Set(S, TEXT("f1"), F1);
		const S47J::FObj C = S47J::New(); S47J::Set(C, TEXT("s"), S); S47J::Set(C, TEXT("notes"), TArray<FString>()); S47J::Set(C, TEXT("clock"), 9600.0);
		const S47J::FObj G = S47J::New(); S47J::Set(G, TEXT("v"), 2); S47J::Set(G, TEXT("checkpoint"), TEXT("chapter1")); S47J::Set(G, TEXT("area"), TEXT("saro"));
		S47J::SetNull(G, TEXT("pose")); S47J::Set(G, TEXT("case"), C);
		return G;
	};
	auto F1Url = [](const S47J::FObj& G) { return S47J::Str(S47J::Obj(S47J::Obj(S47J::Obj(G, TEXT("case")), TEXT("s")), TEXT("f1")), TEXT("url")); };
	auto IdOf = [](const TOptional<FS47SaveMeta>& M) { return M ? M->Id : FString(TEXT("(failed)")); };
	auto CountPhotos = [](const FString& D) { TArray<FString> F; IFileManager::Get().FindFiles(F, *(D / TEXT("photos") / TEXT("*.txt")), true, false); return F.Num(); };
	FString Err;

	{
		// autosaves take turns: an update within 90 s, a new generation after that, the oldest is replaced
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		FString Ids = IdOf(S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err));
		Clock += 30000; Ids += TEXT(" ") + IdOf(S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err));
		S->NewGeneration(1); Clock += 1000; Ids += TEXT(" ") + IdOf(S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err));
		Clock += 100000; Ids += TEXT(" ") + IdOf(S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err));
		Clock += 100000; Ids += TEXT(" ") + IdOf(S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err));
		Check(TEXT("autosaves take turns"), Ids == TEXT("1:auto:0 1:auto:0 1:auto:1 1:auto:2 1:auto:0"), Ids);
		Check(TEXT("three autosaves"), S->List(1).Num() == 3);
	}
	{
		// manual saves keep their own slots, and cases are separate
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err);
		S->Save(1, TEXT("manual"), 2, CaseWith(ORIGINAL), Card, Err);
		Clock += 1000;
		S->Save(3, TEXT("manual"), 0, CaseWith(SECOND), Card, Err);
		const TArray<int32> Used = S->UsedCases();
		Check(TEXT("used cases"), Used.Num() == 2 && Used[0] == 1 && Used[1] == 3);
		Check(TEXT("free case"), S->FreeCase() == 2);
		Check(TEXT("manual slot"), S->List(1).ContainsByPredicate([](const FS47SaveMeta& M) { return M.Id == TEXT("1:manual:2"); }) && S->List(3).Num() == 1);
		Check(TEXT("continue: the case played last"), S->ContinueSave() && S->ContinueSave()->CaseId == 3);
	}
	{
		// a photograph is stored once, saves point at it, and loading brings it back
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		const TOptional<FS47SaveMeta> M1 = S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err);
		S->Save(1, TEXT("manual"), 0, CaseWith(ORIGINAL), Card, Err);
		Check(TEXT("one copy of the print"), CountPhotos(D) == 1);
		FString Text;
		FFileHelper::LoadFileToString(Text, *(D / TEXT("save-1-auto-0.json")));
		Check(TEXT("the save holds a reference"), F1Url(S47J::Obj(S47J::Read(Text), TEXT("state"))).StartsWith(TEXT("idb:p")));
		TSharedRef<FS47SaveStore> Again = Open(D);
		Check(TEXT("loading brings it back"), F1Url(Again->Load(IdOf(M1))) == ORIGINAL);
		Check(TEXT("the card"), Again->List().Num() == 2 && Again->List()[0].Place == TEXT("Photo lab") && Again->List()[0].Playtime == 600 && Again->Active() == 0);
	}
	{
		// a photograph no save points at is deleted, one still in use is kept
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		const TOptional<FS47SaveMeta> A = S->Save(1, TEXT("manual"), 0, CaseWith(ORIGINAL), Card, Err);
		const TOptional<FS47SaveMeta> B = S->Save(1, TEXT("manual"), 1, CaseWith(SECOND), Card, Err);
		S->Save(2, TEXT("manual"), 0, CaseWith(SECOND), Card, Err);
		const int32 Two = CountPhotos(D);
		S->Remove(IdOf(A), Err);
		const int32 One = CountPhotos(D);
		S->Remove(IdOf(B), Err);
		Check(TEXT("unused prints are deleted"), Two == 2 && One == 1 && CountPhotos(D) == 1);
		S->RemoveCase(2, Err);
		Check(TEXT("remove a case"), S->List().Num() == 0 && CountPhotos(D) == 0);
	}
	{
		// a photograph that cannot be read shows the stand-in, and the next save keeps the original
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		const TOptional<FS47SaveMeta> M = S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err);
		TSharedRef<FS47SaveStore> Again = Open(D);
		Again->FailReads = 2;
		const S47J::FObj State = Again->Load(IdOf(M));
		Check(TEXT("the stand-in is shown"), F1Url(State) == STAND_IN);
		Check(TEXT("missing print is explicitly unavailable as new evidence"), S47J::Bool(S47J::Obj(S47J::Obj(S47J::Obj(State,TEXT("case")),TEXT("s")),TEXT("f1")),TEXT("unavailable")));
		Again->Save(1, TEXT("manual"), 0, State, Card, Err);
		FString Text;
		FFileHelper::LoadFileToString(Text, *(D / TEXT("save-1-manual-0.json")));
		Check(TEXT("the save still points at the original"), F1Url(S47J::Obj(S47J::Read(Text), TEXT("state"))) == TEXT("idb:") + PhotoKey(ORIGINAL));
		Check(TEXT("the stand-in is never stored"), CountPhotos(D) == 1);
		const auto Recovered = Open(D)->Load(TEXT("1:manual:0"));
		Check(TEXT("the original comes back"), F1Url(Recovered) == ORIGINAL);
		Check(TEXT("a recovered original becomes available again"), !S47J::Bool(S47J::Obj(S47J::Obj(S47J::Obj(Recovered,TEXT("case")),TEXT("s")),TEXT("f1")),TEXT("unavailable")));
		// a new photograph under the same id replaces the one that could not be read
		TSharedRef<FS47SaveStore> Third = Open(D);
		Third->FailReads = 2;
		const S47J::FObj Lost = Third->Load(IdOf(M));
		S47J::Obj(S47J::Obj(S47J::Obj(Lost, TEXT("case")), TEXT("s")), TEXT("f1"))->SetStringField(TEXT("url"), SECOND);
		Third->Save(1, TEXT("manual"), 1, Lost, Card, Err);
		Check(TEXT("a new print replaces a lost one"), F1Url(Open(D)->Load(TEXT("1:manual:1"))) == SECOND);
	}
 // A completion reward survives case rotation/deletion and a fresh process/store.
 {
  const FString D=Fresh(); auto S=Open(D);
  Check(TEXT("fresh profile keeps the complete title"),!S->StoryCompleted() && !S->Title47Erased());
  Check(TEXT("the number cannot vanish before story completion"),!S->MarkTitle47Erased());
  Check(TEXT("completed story is atomically retained"),S->MarkStoryCompleted());
  auto Again=Open(D);
  Check(TEXT("a completed profile first presents the erasure"),Again->StoryCompleted() && !Again->Title47Erased());
  FString Error; Again->RemoveCase(1,Error);
  Check(TEXT("case deletion does not delete the completion reward"),Open(D)->StoryCompleted());
  Check(TEXT("the finished presentation is persisted"),Again->MarkTitle47Erased());
  auto Restart=Open(D);
  Check(TEXT("restart keeps the number absent without replay"),Restart->StoryCompleted() && Restart->Title47Erased());
  const FString Future=TEXT("{\"v\":99,\"storyCompleted\":true,\"future\":\"preserve\"}");
  FFileHelper::SaveStringToFile(Future,*(D/TEXT("story-completion.json")));
  auto Unknown=Open(D); FString Preserved;
  const bool Accepted=Unknown->MarkStoryCompleted();FFileHelper::LoadFileToString(Preserved,*(D/TEXT("story-completion.json")));
  Check(TEXT("future profile data is not overwritten or mistaken for an unlock"),!Accepted && !Unknown->StoryCompleted() && Preserved==Future);
 }
	// ---------- SAVE-SAFETY-20261116 ----------
	auto Text = [](const FString& File) { FString T; FFileHelper::LoadFileToString(T, *File); return T; };
	auto Damage = [&](const FString& File) { const FString T = Text(File); FFileHelper::SaveStringToFile(T.LeftChop(1), *File); }; // cut short: not JSON, its references still readable
	auto Count = [](const FString& Wild) { TArray<FString> Fs; IFileManager::Get().FindFilesRecursive(Fs, *FPaths::GetPath(Wild), *FPaths::GetCleanFilename(Wild), true, false); return Fs.Num(); };
	auto Freeform = [&](const FString& Url) { const S47J::FObj G = CaseWith(Url); S47J::Set(G, TEXT("sessionMode"), TEXT("freeform")); return G; };
	{
		// a kill between the .tmp and the rename: the save is still there (the old one, or the whole new one from its .tmp)
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		S->Save(1, TEXT("manual"), 0, CaseWith(ORIGINAL), Card, Err);
		Clock += 1000;
		TestStopBeforeRename() = TEXT("save-1-manual-0.json");
		const bool bStopped = !S->Save(1, TEXT("manual"), 0, CaseWith(SECOND), Card, Err).IsSet();
		const FString Main = D / TEXT("save-1-manual-0.json");
		const bool bBoth = IFileManager::Get().FileExists(*Main) && IFileManager::Get().FileExists(*(Main + TEXT(".tmp")));
		Check(TEXT("interrupted write: the old save is still in place beside the .tmp"), bStopped && bBoth && GoodRecord(Text(Main)) && F1Url(S47J::Obj(S47J::Read(Text(Main)), TEXT("state"))) == TEXT("idb:") + PhotoKey(ORIGINAL));
		// (the old engine Move had deleted the save first: only the .tmp left)
		const FString Kept = Text(Main + TEXT(".tmp"));
		IFileManager::Get().Delete(*Main);
		TSharedRef<FS47SaveStore> After = Open(D);
		Check(TEXT("interrupted write: a whole .tmp without its save is taken into use"), After->List(1).Num() == 1 && F1Url(After->Load(TEXT("1:manual:0"))) == SECOND && !IFileManager::Get().FileExists(*(Main + TEXT(".tmp"))));
		// a half-written .tmp beside a good save changes nothing
		FFileHelper::SaveStringToFile(Kept.Left(Kept.Len() / 2), *(Main + TEXT(".tmp")));
		Check(TEXT("interrupted write: a half .tmp is ignored"), F1Url(Open(D)->Load(TEXT("1:manual:0"))) == SECOND);
		IFileManager::Get().Delete(*(Main + TEXT(".tmp")));
		// a whole .tmp newer than the save beside it (written, the rename never came) is the save
		const S47J::FObj Newer = S47J::Read(Kept); S47J::Set(Newer, TEXT("savedAt"), Clock + 5000); S47J::Set(Newer, TEXT("place"), TEXT("Newer"));
		FFileHelper::SaveStringToFile(S47J::Write(Newer), *(Main + TEXT(".tmp")));
		Check(TEXT("interrupted write: a whole newer .tmp replaces the save"), Open(D)->List(1)[0].Place == TEXT("Newer"));
	}
	{
		// a damaged save: set aside in corrupt/, the .bak (the generation before) is used, and the prints of both are kept
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		S->Save(1, TEXT("manual"), 0, CaseWith(ORIGINAL), Card, Err);
		Clock += 1000;
		S->Save(1, TEXT("manual"), 0, CaseWith(SECOND), Card, Err);
		const FString Main = D / TEXT("save-1-manual-0.json");
		Check(TEXT("backup: the generation before is kept as .bak, with its print"), GoodRecord(Text(Main + TEXT(".bak"))) && CountPhotos(D) == 2);
		Damage(Main);
		TSharedRef<FS47SaveStore> Again = Open(D);
		const TArray<FString> Told = Again->TakeNotices();
		Check(TEXT("backup: a damaged save is set aside (not deleted) and the player is told"), Told.Num() == 1 && Count(D / TEXT("corrupt") / TEXT("*")) == 1);
		Check(TEXT("backup: the .bak takes its place"), Again->List(1).Num() == 1 && F1Url(Again->Load(TEXT("1:manual:0"))) == ORIGINAL);
		Again->Save(2, TEXT("manual"), 0, CaseWith(ORIGINAL), Card, Err); // (a sweep)
		Check(TEXT("backup: the damaged save's print survives a sweep"), CountPhotos(D) == 2);
		// damaged and no backup: not listed, set aside, its print kept
		Again->Save(3, TEXT("manual"), 1, CaseWith(SECOND), Card, Err);
		Damage(D / TEXT("save-3-manual-1.json"));
		Again->Remove(TEXT("1:manual:0"), Err); Again->Remove(TEXT("2:manual:0"), Err);
		TSharedRef<FS47SaveStore> Third = Open(D);
		Third->Save(2, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err);
		Check(TEXT("backup: an unreadable save with no backup is set aside and its print kept"), Third->TakeNotices().Num() == 1 && Third->List(3).Num() == 0 && CountPhotos(D) == 2);
		Check(TEXT("backup: a deleted save does not come back from its .bak"), !Third->List(1).Num() && !IFileManager::Get().FileExists(*(Main + TEXT(".bak"))));
	}
	{
		// a save from a newer build: not opened, never written over
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		S->Save(1, TEXT("manual"), 0, CaseWith(ORIGINAL), Card, Err);
		const FString Main = D / TEXT("save-1-manual-0.json");
		const S47J::FObj R = S47J::Read(Text(Main));
		Check(TEXT("newer build: a save carries its build and format rev"), S47J::Int(R, TEXT("rev")) == FORMAT_REV && R->HasField(TEXT("build")));
		S47J::Set(R, TEXT("rev"), FORMAT_REV + 1); S47J::Set(R, TEXT("build"), TEXT("0.9.86"));
		FFileHelper::SaveStringToFile(S47J::Write(R), *Main);
		const FString Before = Text(Main);
		TSharedRef<FS47SaveStore> Old = Open(D);
		FString Why;
		const bool bWrote = Old->Save(1, TEXT("manual"), 0, CaseWith(SECOND), Card, Why).IsSet();
		Check(TEXT("newer build: not opened"), Old->NewerBuild(TEXT("1:manual:0")) == TEXT("0.9.86") && !Old->Load(TEXT("1:manual:0")).IsValid() && Old->Active() == 0);
		Check(TEXT("newer build: not written over"), !bWrote && Why.Contains(TEXT("newer build (0.9.86)")) && Text(Main) == Before);
	}
	{
		// unknown fields: what a round trip did not write back is put back into the next save; the store keeps every field
		const S47J::FObj Saved = S47J::Read(TEXT("{\"v\":1,\"cash\":5,\"future\":{\"x\":1},\"later\":[2]}"));
		const S47J::FObj Trip = S47J::Read(TEXT("{\"v\":1,\"cash\":5}"));
		const TMap<FString, TSharedPtr<FJsonValue>> Unknown = UnknownFields(Saved, Trip);
		const S47J::FObj Next = S47J::Read(TEXT("{\"v\":1,\"cash\":7,\"later\":[3]}"));
		KeepUnknown(Next, Unknown);
		Check(TEXT("unknown fields: kept, and never over what the build wrote"), Unknown.Num() == 2 && S47J::Int(S47J::Obj(Next, TEXT("future")), TEXT("x")) == 1 && S47J::Int(Next, TEXT("cash")) == 7 && S47J::Write(Next).Contains(TEXT("[3]")));
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		const S47J::FObj G = Freeform(ORIGINAL); S47J::Set(G, TEXT("freeform"), Saved); S47J::Set(G, TEXT("fromLater"), TEXT("kept"));
		S->Save(1, TEXT("auto"), -1, G, Card, Err);
		const S47J::FObj Back = Open(D)->Load(TEXT("1:auto:0"));
		Check(TEXT("unknown fields: the store saves and loads them as they were"), S47J::Str(Back, TEXT("fromLater")) == TEXT("kept") && S47J::Int(S47J::Obj(S47J::Obj(Back, TEXT("freeform")), TEXT("future")), TEXT("x")) == 1);
	}
	{
		// NEW GAME over a taken case: nothing moves before the new game's first save; then the old case goes to archive/
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		S->Save(1, TEXT("auto"), -1, Freeform(ORIGINAL), Card, Err);
		S->Save(1, TEXT("manual"), 0, Freeform(ORIGINAL), Card, Err);
		S->ReplaceOnFirstSave(1);
		Check(TEXT("new game: the old case stays until the first save"), Open(D)->List(1).Num() == 2 && S->List(1).Num() == 2);
		TestStopBeforeRename() = TEXT("save-1-auto-0.json"); // the first save fails: the old case is put back
		const bool bFailed = !S->Save(1, TEXT("auto"), -1, Freeform(SECOND), Card, Err).IsSet();
		IFileManager::Get().Delete(*(D / TEXT("save-1-auto-0.json.tmp")));
		Check(TEXT("new game: a failed first save puts the old case back"), bFailed && S->List(1).Num() == 2 && Open(D)->List(1).Num() == 2);
		Clock += 1000;
		const bool bSaved = S->Save(1, TEXT("auto"), -1, Freeform(SECOND), Card, Err).IsSet();
		Check(TEXT("new game: the old case is archived at the first save, not deleted"), bSaved && S->List(1).Num() == 1 && Count(D / TEXT("archive") / TEXT("save-1-*")) >= 2);
		Open(D)->Save(2, TEXT("manual"), 0, CaseWith(SECOND), Card, Err); // (a sweep in a new store)
		Check(TEXT("new game: the archived case keeps its prints"), CountPhotos(D) == 2);
		// Story saves do not take a Freeform case (and are archived, never deleted, when one is begun there)
		S->Save(3, TEXT("manual"), 0, Freeform(ORIGINAL), Card, Err);
		TSharedRef<FS47SaveStore> Again = Open(D);
		Check(TEXT("new game: a case of only Story saves is free for Freeform"), Again->FreeCase() == 0 && Again->FreeFreeformCase() == 2);
	}
	{
		// autosaves every 30 s for 20 minutes: a new generation at least every 8 minutes, so older ones exist
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		TSet<FString> Slots;
		for (int32 i = 0; i < 40; ++i) { Clock += 30000; if (const auto M = S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err)) Slots.Add(M->Id); }
		TArray<FS47SaveMeta> L = S->List(1);
		Check(TEXT("autosave generations: three over 20 minutes of 30 s autosaves"), Slots.Num() == 3 && L.Num() == 3 && L[0].SavedAt - L[2].SavedAt >= 8 * 60000);
	}
	IFileManager::Get().DeleteDirectory(*Root, false, true);
	return bOk;
}
