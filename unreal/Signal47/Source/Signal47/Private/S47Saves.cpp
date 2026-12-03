#include "S47Saves.h"
#include "HAL/IConsoleManager.h"

#include "Engine/TextureRenderTarget2D.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Misc/ScopeLock.h"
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
#include <sys/ioctl.h>
#include <linux/fs.h>
#include <sys/stat.h>
#endif

DEFINE_LOG_CATEGORY_STATIC(LogS47Saves, Log, All);

namespace
{
	const FString REF = TEXT("idb:"), LS_REF = TEXT("ls:");

	// SAVE-SAFETY-20261116: a file's bytes on the disk itself before it is renamed into place
	bool WriteDurable(IPlatformFile& P, const FString& File, const FString& Text, uint32* OutCrc = nullptr)
	{
		FTCHARToUTF8 U(*Text);
		if (OutCrc) *OutCrc = FCrc::MemCrc32(U.Get(), U.Length()); // (PLAYLOG-FIX-20261125: what was written, for s47.save.BakTrust)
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
		if (Fd < 0) { UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: could not open %s to flush it (errno %d)"), *Dir, errno); return; }
		if (fsync(Fd) != 0) UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: could not flush %s (errno %d)"), *Dir, errno);
		close(Fd);
#endif
	}
	// PLAYLOG-FIX-20261125 (Tom's play of 0.9.198: a 176-264 ms hitch at each autosave; the picture's readback is off the frame since
	// SAVE-THUMB-20261125, the write is still in it). The .bak of a save was made by reading the old file whole, parsing it to see that it
	// is good, and writing its bytes again with an fsync. A file this store wrote itself, its bytes still those it wrote, is known
	// good: its .bak is a clone of it (CloneFile: a reflink on Btrfs, no bytes copied). 0: read, check and copy every time, as before.
	TAutoConsoleVariable<int32> CVarBakTrust(TEXT("s47.save.BakTrust"), 1,
		TEXT("PLAYLOG-FIX-20261125: 1: a save file this store wrote itself, its bytes unchanged since (size and CRC), becomes the .bak as a clone without being parsed and checked again; 0: every .bak read, parsed, checked and copied byte for byte, as before."));
	struct FWritten { int64 Size = -1; uint32 Crc = 0; };
	TMap<FString, FWritten>& Written() { static TMap<FString, FWritten> W; return W; }
	// D203-20261126: a background save (s47.save.AsyncWrite) writes while the game thread may write seen.json or a print
	FCriticalSection& WrittenLock() { static FCriticalSection C; return C; }

	bool AtomicWrite(const FString& Path, const FString& Text, const TFunctionRef<bool(const FString&)>* Good, const TFunction<bool()>& BeforeRename = nullptr, bool bTrustNew = false)
	{
		// The physical layer, not IFileManager::Move: FFileManagerGeneric::Move deletes the target before it renames (a kill in
		// between left only the .tmp). FUnixPlatformFile::MoveFile is rename(2), which replaces the target in one step.
		IPlatformFile& P = IPlatformFile::GetPlatformPhysical();
		const FString Tmp = Path + TEXT(".tmp");
		P.CreateDirectoryTree(*FPaths::GetPath(Path));
		uint32 NewCrc = 0;
		if (!WriteDurable(P, Tmp, Text, &NewCrc)) return false;
		if (!S47Saves::TestStopBeforeRename().IsEmpty() && Path.EndsWith(S47Saves::TestStopBeforeRename())) { S47Saves::TestStopBeforeRename().Reset(); return false; } // tests: killed here
		// SAVE-SAFETY-20261117: what must happen just before the new file takes its place (NEW GAME puts the old case away here)
		if (BeforeRename && !BeforeRename()) { P.DeleteFile(*Tmp); return false; }
		if (Good && P.FileExists(*Path))
		{
			// the previous good generation is kept as .bak (a damaged one never replaces a good backup)
			const FString Bak = Path + TEXT(".bak"), BakTmp = Bak + TEXT(".tmp");
			TOptional<FWritten> Was;
			{ FScopeLock L(&WrittenLock()); if (const FWritten* W = Written().Find(Path)) Was = *W; }
			bool bKnown = false;
			if (Was && CVarBakTrust.GetValueOnAnyThread() != 0)
			{
				// (reading the bytes back is cheap, the parse is not: the CRC says they are the ones written)
				TArray<uint8> Bytes;
				if (FFileHelper::LoadFileToArray(Bytes, *Path)) bKnown = S47Saves::BakTrusted(true, Was->Size, Was->Crc, Bytes.Num(), FCrc::MemCrc32(Bytes.GetData(), Bytes.Num()));
			}
			if (!bKnown || !S47Saves::CloneFile(Bak, Path))
			{
				FString Old;
				if (FFileHelper::LoadFileToString(Old, *Path) && (*Good)(Old))
				{
					if (WriteDurable(P, BakTmp, Old) && !P.MoveFile(*Bak, *BakTmp)) P.DeleteFile(*BakTmp);
				}
			}
		}
		if (!P.MoveFile(*Path, *Tmp)) { P.DeleteFile(*Tmp); return false; }
		SyncDir(FPaths::GetPath(Path));
		// (PLAYLOG-FIX-20261125: what this store wrote itself, as it lies on the disk now; anything else is read and checked)
		const int64 NewSize = bTrustNew ? P.FileSize(*Path) : -1;
		FScopeLock L(&WrittenLock());
		if (bTrustNew) Written().Add(Path, FWritten{ NewSize, NewCrc });
		else Written().Remove(Path);
		return true;
	}
	bool GoodRecord(const FString& Text)
	{
		const S47J::FObj R = S47J::Read(Text);
		return R.IsValid() && !S47J::Str(R, TEXT("id")).IsEmpty() && S47J::Obj(R, TEXT("state")).IsValid();
	}
	FString Stamp() { return FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")); }

	// SAVE-SAFETY-20261117: what a save file on the disk is. A read error (the disk, the permissions) is not damage: the file is left
	// where it is. A file that parses and carries a higher format rev is a newer build's, whatever else is in it: never moved.
	enum class EFile : uint8 { Missing, ReadError, Broken, Good, Newer };
	EFile Classify(const FString& File, FString& Text, S47J::FObj& Obj)
	{
		Obj.Reset(); Text.Reset();
		if (!IFileManager::Get().FileExists(*File)) return EFile::Missing;
		if (!FFileHelper::LoadFileToString(Text, *File)) return EFile::ReadError;
		const S47J::FObj R = S47J::Read(Text);
		if (R.IsValid() && S47J::Int(R, TEXT("rev"), 0) > S47Saves::FORMAT_REV) { Obj = R; return EFile::Newer; }
		if (!GoodRecord(Text)) return EFile::Broken;
		Obj = R;
		return EFile::Good;
	}
	// save-1-auto-0.json -> 1:auto:0
	FString IdFromFile(const FString& Name)
	{
		FString B = FPaths::GetCleanFilename(Name);
		if (!B.RemoveFromStart(TEXT("save-"))) return FString();
		B = B.Left(B.Find(TEXT(".json")));
		TArray<FString> Parts;
		B.ParseIntoArray(Parts, TEXT("-"));
		return Parts.Num() == 3 ? Parts[0] + TEXT(":") + Parts[1] + TEXT(":") + Parts[2] : FString();
	}
	FS47SaveMeta MetaOf(const S47J::FObj& R, const FString& Name)
	{
		FS47SaveMeta M = FS47SaveMeta::Read(R);
		if (M.Id.IsEmpty() || M.CaseId < 1)
		{
			// (a newer build's card may lack what this one reads: the name says where it is)
			M.Id = IdFromFile(Name);
			TArray<FString> Parts; M.Id.ParseIntoArray(Parts, TEXT(":"));
			if (Parts.Num() == 3) { M.CaseId = FCString::Atoi(*Parts[0]); M.Kind = Parts[1]; M.Slot = FCString::Atoi(*Parts[2]); }
		}
		return M;
	}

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

bool S47Saves::CloneFile(const FString& To, const FString& From)
{
	IPlatformFile& P = IPlatformFile::GetPlatformPhysical();
	if (!P.FileExists(*From)) return false;
	P.CreateDirectoryTree(*FPaths::GetPath(To));
	const FString Tmp = To + TEXT(".tmp");
	bool bDone = false;
#if PLATFORM_LINUX
	{
		const int Src = open(TCHAR_TO_UTF8(*FPaths::ConvertRelativePathToFull(From)), O_RDONLY);
		if (Src >= 0)
		{
			const int Dst = open(TCHAR_TO_UTF8(*FPaths::ConvertRelativePathToFull(Tmp)), O_WRONLY | O_CREAT | O_TRUNC, 0644);
			if (Dst >= 0)
			{
				bDone = ioctl(Dst, FICLONE, Src) == 0 && fsync(Dst) == 0;
				close(Dst);
			}
			close(Src);
		}
		if (!bDone) P.DeleteFile(*Tmp);
	}
#endif
	if (!bDone)
	{
		// (no reflink here: another file system, or across two) byte for byte
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *From)) return false;
		TUniquePtr<IFileHandle> H(P.OpenWrite(*Tmp, false, false));
		bDone = H && (Bytes.Num() == 0 || H->Write(Bytes.GetData(), Bytes.Num())) && H->Flush(true);
		H.Reset();
		if (!bDone) { P.DeleteFile(*Tmp); return false; }
	}
	if (!P.MoveFile(*To, *Tmp)) { P.DeleteFile(*Tmp); return false; }
	return true;
}
bool S47Saves::BakTrusted(bool bOn, int64 KnownSize, uint32 KnownCrc, int64 SizeNow, uint32 CrcNow)
{
	return bOn && KnownSize >= 0 && SizeNow == KnownSize && CrcNow == KnownCrc;
}
bool S47Saves::WriteAtomic(const FString& Path, const FString& Text, TFunctionRef<bool(const FString&)> Good) { return AtomicWrite(Path, Text, &Good); }
bool S47Saves::WriteAtomic(const FString& Path, const FString& Text) { return AtomicWrite(Path, Text, nullptr); }

FString S47Saves::BuildVersion()
{
	FString V;
	if (GConfig && !GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), V, GGameIni))
		GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), V, GEngineIni);
	return V;
}

TMap<FString, TSharedPtr<FJsonValue>> S47Saves::UnknownFields(const S47J::FObj& Saved, const TSet<FString>& Known)
{
	TMap<FString, TSharedPtr<FJsonValue>> Out;
	if (!Saved.IsValid()) return Out;
	for (const auto& KV : Saved->Values) if (!Known.Contains(FString(*KV.Key))) Out.Add(FString(*KV.Key), KV.Value);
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
	if (!Synopsis.IsEmpty()) S47J::Set(O, TEXT("synopsis"), Synopsis); // SAVE-VHS-20261122: optional; an older build ignores it
	if (TakenNight > 0) S47J::Set(O, TEXT("taken"), TakenNight); // MENU-TALL-SAVE-20261203: optional; the title's tall one reads it
}

FString S47Saves::Synopsis(const FS47SynopsisIn& In)
{
	// the notebook's voice: past tense, first person, plain words, no answers
	FString Seen;
	if (In.Seen == TEXT("animal warning")) Seen = TEXT("the animals going quiet");
	else if (In.Seen == TEXT("highway ufo")) Seen = TEXT("lights over the highway");
	else if (In.Seen == TEXT("idle lure")) Seen = TEXT("a sound that should not have been there");
	else if (In.Seen == TEXT("visitors")) Seen = TEXT("company after dark");
	else if (In.Seen == TEXT("visit")) Seen = TEXT("a visit I had not expected");
	else if (In.Seen == TEXT("taken")) Seen = TEXT("a gap in the night I cannot account for");
	else if (In.Seen == TEXT("exposed_peak")) Seen = TEXT("being watched out in the open");
	else if (In.Seen == TEXT("small sound")) Seen = TEXT("a small sound I could not place"); // WEEK-CURVE-20261122 (C4: S47M1Reach.cpp)
	else if (!In.Seen.IsEmpty() || In.bNoticed) Seen = TEXT("something out on the land");
	FString Ask;
	if (In.AskKind == TEXT("look")) Ask = TEXT("Dale wants me outside, looking.");
	else if (In.AskKind == TEXT("map")) Ask = TEXT("Dale wants it put on the map.");
	else if (In.AskKind == TEXT("log")) Ask = TEXT("Dale wants a line in the night log.");
	FString Out = In.Night > 0 ? FString::Printf(TEXT("Night %d."), In.Night) : FString(TEXT("The night."));
	if (!In.Place.IsEmpty()) Out += FString::Printf(TEXT(" I was at %s%s."), *In.Place, In.Clock.IsEmpty() ? TEXT("") : *(FString(TEXT(", ")) + In.Clock));
	Out += Seen.IsEmpty() ? FString(TEXT(" Nothing out of the ordinary yet.")) : FString::Printf(TEXT(" I had noticed %s."), *Seen);
	if (!Ask.IsEmpty()) Out += TEXT(" ") + Ask;
	else if (In.bCaseOpen) Out += TEXT(" The case file was still open.");
	return Out;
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
	M.Synopsis = S47J::Str(O, TEXT("synopsis"));
	M.TakenNight = FMath::Clamp(S47J::Int(O, TEXT("taken"), 0), 0, 10000);
	return M;
}

// ---------- the store ----------

FS47SaveStore::FS47SaveStore(const FString& InDir)
	: Dir(InDir.IsEmpty() ? FPaths::ProjectSavedDir() / TEXT("SaveGames") : InDir)
{
	Now = [] { return S47Saves::NowMs(); };
	MissingPrint = [] { return DrawMissingPrint(); };
}

FS47SaveStore::~FS47SaveStore()
{
	// (D203-20261126: never left half done when the game closes; the files are as the write left them, the bookkeeping is not needed)
	if (Pending.Task.IsValid()) Pending.Task.Wait();
}

void FS47SaveStore::Pump()
{
	if (Pending.Task.IsValid() && Pending.Task.IsCompleted()) CompleteAsync();
}

void FS47SaveStore::Drain()
{
	if (!Pending.Task.IsValid()) return;
	if (!Pending.Task.IsCompleted())
	{
		const double T = FPlatformTime::Seconds();
		Pending.Task.Wait();
		UE_LOG(LogS47Saves, Display, TEXT("S47: saves: waited %.1f ms for the background write"), (FPlatformTime::Seconds() - T) * 1000.);
	}
	CompleteAsync();
}

void FS47SaveStore::CompleteAsync()
{
	// the game thread, after the worker: what WriteRecord does after its write (the card was put in Metas when it was handed over)
	const TSharedPtr<TArray<FAsyncJob>> Jobs = MoveTemp(Pending.Jobs);
	Pending.Task = UE::Tasks::FTask();
	if (!Jobs.IsValid()) return;
	bool bAll = true, bMainFailed = false;
	LastAsyncTiming.Reset();
	for (const FAsyncJob& J : *Jobs)
	{
		LastAsyncTiming += FString::Printf(TEXT("%s[%d KB: json %.1f, disk %.1f ms%s]"), LastAsyncTiming.IsEmpty() ? TEXT("") : TEXT(" "), J.KB, J.JsonMs, J.DiskMs, J.bOk ? TEXT("") : TEXT(", not written"));
		if (J.bOk) { UE_LOG(LogS47Saves, Display, TEXT("S47: saved %s (%s)"), *J.Id, *J.Line); continue; }
		// a timed copy not written (or skipped after its save failed): its time is not taken (counted again from the next save, as on opening)
		if (J.bTimed) TimedAt.Remove(J.CaseId);
		UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: the background write of %s %s; the folder is read again"), *J.Id, J.bSkipped ? TEXT("skipped (its save failed)") : TEXT("failed"));
		bAll = false; bMainFailed |= !J.bTimed;
	}
	UE_LOG(LogS47Saves, Display, TEXT("S47: saves: background write done %.0f ms after it was handed over %s"), (FPlatformTime::Seconds() - Pending.Since) * 1000., *LastAsyncTiming);
	if (bAll) { Sweep(); WriteSeen(); return; }
	// a card is listed whose file was not written (the old file is still in place: AtomicWrite renames last): the folder decides
	Init();
	// (a timed copy alone that failed is a warning, as in the frame)
	if (bMainFailed && OnAsyncFail) OnAsyncFail(TEXT("The save could not be written."));
}

void FS47SaveStore::LaunchQueued()
{
	// D203-20261126: the worker gets the records and nothing of the store but their paths; AtomicWrite's own bookkeeping (Written) is locked
	check(!Pending.Task.IsValid());
	Pending.Jobs = MakeShared<TArray<FAsyncJob>>(MoveTemp(Queued));
	Queued.Reset();
	Pending.Since = FPlatformTime::Seconds();
	Pending.Task = UE::Tasks::Launch(UE_SOURCE_LOCATION, [Jobs = Pending.Jobs]
	{
		const TFunctionRef<bool(const FString&)> Good(GoodRecord);
		bool bMainOk = true;
		for (FAsyncJob& J : *Jobs)
		{
			// (the timed copy only after its save was written: in the frame Save makes it only then)
			if (J.bTimed && !bMainOk) { J.bSkipped = true; J.Record.Reset(); continue; }
			const double T0 = FPlatformTime::Seconds();
			const FString Text = S47J::Write(J.Record);
			const double T1 = FPlatformTime::Seconds();
			J.bOk = AtomicWrite(J.Path, Text, &Good, nullptr, true);
			J.KB = Text.Len() / 1024; J.JsonMs = (T1 - T0) * 1000.; J.DiskMs = (FPlatformTime::Seconds() - T1) * 1000.;
			J.Record.Reset();
			if (!J.bTimed) bMainOk = J.bOk;
		}
	}, UE::Tasks::ETaskPriority::BackgroundNormal);
}

FString FS47SaveStore::SavePath(const FString& Id) const { return Dir / (TEXT("save-") + Id.Replace(TEXT(":"), TEXT("-")) + TEXT(".json")); }
FString FS47SaveStore::PhotoPath(const FString& Key) const { return Dir / TEXT("photos") / (Key + TEXT(".txt")); }
FString FS47SaveStore::ActivePath() const { return Dir / TEXT("active.json"); }

bool FS47SaveStore::WriteFile(const FString& Path, const FString& Text) const
{
	// written beside, flushed and renamed into place, so a file is never half there (SAVE-SAFETY-20261116)
	return S47Saves::WriteAtomic(Path, Text);
}

TArray<FString> FS47SaveStore::RawKeys(const FString& File)
{
	// the prints a set-aside file points at, read from its text (it may not parse): 'idb:<key>' and 'ls:<key>'
	TArray<FString> Keys;
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *File)) return Keys;
	for (const FString& Ref : { REF, LS_REF })
	{
		int32 At = 0;
		while ((At = Text.Find(Ref, ESearchCase::CaseSensitive, ESearchDir::FromStart, At)) != INDEX_NONE)
		{
			At += Ref.Len();
			int32 End = At;
			while (End < Text.Len() && FChar::IsAlnum(Text[End])) ++End;
			if (End > At) Keys.AddUnique(Text.Mid(At, End - At));
			At = End;
		}
	}
	return Keys;
}

void FS47SaveStore::KeepRawKeys(const FString& File)
{
	KeptPhotos.Append(RawKeys(File));
}

void FS47SaveStore::CopyPhotos(const TArray<FString>& Keys, const FString& ToDir) const
{
	// SAVE-SAFETY-20261117: an older build's Sweep deletes the prints in photos/ that no save-*.json points at; a copy beside the
	// file kept aside survives it (a reflink: no more room on the disk where it can be one)
	for (const FString& K : Keys)
	{
		const FString To = ToDir / TEXT("photos") / (K + TEXT(".txt"));
		if (IFileManager::Get().FileExists(*To) || !IFileManager::Get().FileExists(*PhotoPath(K))) continue;
		if (!S47Saves::CloneFile(To, PhotoPath(K))) UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: print %s could not be copied to %s"), *K, *ToDir);
	}
}

void FS47SaveStore::RecoverPhotos(const TArray<FString>& Keys)
{
	// the prints a save points at that are not in photos/ (an older build swept them), from where they were kept aside
	TArray<FString> From;
	for (const FString& K : Keys)
	{
		if (K.IsEmpty() || IFileManager::Get().FileExists(*PhotoPath(K))) continue;
		if (!From.Num())
		{
			From = { Dir / TEXT("bak"), Dir / TEXT("corrupt") };
			TArray<FString> Arcs;
			IFileManager::Get().FindFiles(Arcs, *(Dir / TEXT("archive") / TEXT("*")), false, true);
			Arcs.Sort([](const FString& A, const FString& B) { return A > B; });
			for (const FString& A : Arcs) From.Add(Dir / TEXT("archive") / A);
		}
		for (const FString& Fr : From)
		{
			const FString Src = Fr / TEXT("photos") / (K + TEXT(".txt"));
			if (IFileManager::Get().FileExists(*Src) && S47Saves::CloneFile(PhotoPath(K), Src))
			{
				Stored.Add(K);
				UE_LOG(LogS47Saves, Display, TEXT("S47: saves: print %s put back from %s"), *K, *Fr);
				break;
			}
		}
	}
}

void FS47SaveStore::WriteSeen()
{
	// SAVE-SAFETY-20261117: seen.json, the saves this build saw last (written only when that changes)
	TSet<FString> Ids;
	for (const TPair<FString, FS47SaveMeta>& KV : Metas) Ids.Add(KV.Key);
	if (Ids.Num() == SeenIds.Num() && Ids.Includes(SeenIds) && IFileManager::Get().FileExists(*(Dir / TEXT("seen.json")))) return;
	TArray<FString> Sorted = Ids.Array();
	Sorted.Sort();
	const S47J::FObj O = S47J::New();
	S47J::Set(O, TEXT("v"), 1);
	S47J::Set(O, TEXT("ids"), Sorted);
	if (S47Saves::WriteAtomic(Dir / TEXT("seen.json"), S47J::Write(O))) SeenIds = MoveTemp(Ids);
}

bool FS47SaveStore::ArchiveBak(const FString& Bak, const FS47SaveMeta& M)
{
	// a backup whose save is gone and that this build did not see removed (an older build deleted the case): put away, not revived
	IPlatformFile& P = IPlatformFile::GetPlatformPhysical();
	// one folder a case for the whole opening: named by the second the opening began, not by the second each file is moved
	// (d92: the second turned between two backups, two folders of one save each)
	if (BakStamp.IsEmpty()) BakStamp = Stamp();
	const FString Arc = Dir / TEXT("archive") / FString::Printf(TEXT("%s-case%d-bak"), *BakStamp, M.CaseId);
	const FString To = Arc / FPaths::GetCleanFilename(Bak).LeftChop(4); // (save-1-auto-0.json: a save in the archive like any other)
	if (!P.CreateDirectoryTree(*Arc)) return false;
	for (const FString& K : RawKeys(Bak))
	{
		const FString Kept = Dir / TEXT("bak") / TEXT("photos") / (K + TEXT(".txt"));
		const FString Dst = Arc / TEXT("photos") / (K + TEXT(".txt"));
		if (!IFileManager::Get().FileExists(*Dst)) S47Saves::CloneFile(Dst, IFileManager::Get().FileExists(*Kept) ? Kept : PhotoPath(K));
	}
	if (!P.MoveFile(*To, *Bak)) return false;
	SyncDir(Dir);
	UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: the backup of %s (its save was removed elsewhere) put away in %s, not restored"), *M.Id, *Arc);
	return true;
}

void FS47SaveStore::Init()
{
	Drain(); // (D203-20261126: a background write first)
	BakStamp.Reset();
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
	TArray<FString> PhotoKeys;
	F.FindFiles(PhotoKeys, *(Dir / TEXT("photos") / TEXT("*.txt")), true, false);
	for (const FString& K : PhotoKeys) Stored.Add(FPaths::GetBaseFilename(K));
	// seen.json: the saves this build saw when it last ran (SAVE-SAFETY-20261117)
	SeenIds.Reset();
	bool bHaveSeen = false;
	{
		FString SeenText;
		if (FFileHelper::LoadFileToString(SeenText, *(Dir / TEXT("seen.json"))))
			if (const S47J::FObj O = S47J::Read(SeenText)) { bHaveSeen = true; for (const FString& Id : S47J::Strs(O, TEXT("ids"))) SeenIds.Add(Id); }
	}
	const TSet<FString> SeenBefore = SeenIds;
	// SAVE-SAFETY-20261116/17: each save with its .tmp (a write that was not renamed into place) and .bak (the generation before).
	// A file that cannot be read is left where it is. A damaged one is copied to corrupt/ (with its prints) and stays until a whole
	// .tmp or .bak takes its place. A newer build's is never moved. A .bak replaces a save only when the save is damaged, or gone
	// in a way this build can tell from a removal (seen.json, and the same game going on in the case).
	IPlatformFile& P = IPlatformFile::GetPlatformPhysical();
	TSet<FString> Bases;
	for (const TCHAR* Ext : { TEXT(""), TEXT(".tmp"), TEXT(".bak") })
	{
		TArray<FString> Files;
		F.FindFiles(Files, *(Dir / (FString(TEXT("save-*.json")) + Ext)), true, false);
		for (const FString& N : Files) Bases.Add(N.LeftChop(FCString::Strlen(Ext)));
	}
	struct FLater { FString N; FString BakText; S47J::FObj RB; };
	TArray<FLater> Gone; // a .bak alone: decided once every save is known
	for (const FString& N : Bases)
	{
		const FString Main = Dir / N, Tmp = Main + TEXT(".tmp"), Bak = Main + TEXT(".bak");
		FString MainText, TmpText, BakText;
		S47J::FObj R, RT, RB;
		const EFile KM = Classify(Main, MainText, R);
		if (KM == EFile::ReadError)
		{
			UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: %s could not be read from the disk; left where it is"), *N);
			Notices.Add(FString::Printf(TEXT("A save (%s) could not be read from the disk. It was left where it is."), *N));
			continue;
		}
		const EFile KT = Classify(Tmp, TmpText, RT), KB = Classify(Bak, BakText, RB);
		if (KM == EFile::Newer)
		{
			// a newer build's save: listed as such, never opened, moved or written over
			const FS47SaveMeta M = MetaOf(R, N);
			if (!M.Id.IsEmpty()) { Metas.Add(M.Id, M); if (RB) BakPhotos.Add(M.Id, S47J::Strs(RB, TEXT("photos"))); }
			continue;
		}
		bool bAside = true; // LOOP-R6A-20261117: a damaged save is written over (by its .tmp or .bak) only once a copy of it is in corrupt/
		if (KM == EFile::Broken)
		{
			// a copy in corrupt/ with its prints (once: named by its content); the file itself stays until something whole replaces it
			const FString Aside = Dir / TEXT("corrupt") / FString::Printf(TEXT("%s.%08x"), *N, FCrc::StrCrc32(*MainText));
			if (!F.FileExists(*Aside))
			{
				bAside = S47Saves::CloneFile(Aside, Main);
				if (bAside)
				{
					CopyPhotos(RawKeys(Main), Dir / TEXT("corrupt"));
					UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: %s is damaged; a copy is kept as %s"), *N, *Aside);
				}
				else UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: %s is damaged and could not be copied aside; left where it is"), *N);
				Notices.Add(!bAside ? FString::Printf(TEXT("A damaged save (%s) could not be read or copied aside. It was left where it is; nothing was deleted."), *N)
					: KT == EFile::Good || KB == EFile::Good ? FString::Printf(TEXT("A damaged save (%s) was set aside. Its backup was used."), *N)
					: FString::Printf(TEXT("A damaged save (%s) could not be read. A copy was set aside; nothing was deleted."), *N));
			}
			KeepRawKeys(Main);
		}
		bool bNewerTmp = false;
		if (bAside && (KT == EFile::Good || KT == EFile::Newer) && (!R || S47J::Num(RT, TEXT("savedAt")) > S47J::Num(R, TEXT("savedAt"))))
		{
			// a whole, newer save written to its .tmp and not renamed into place (the game was stopped in between)
			if (P.MoveFile(*Main, *Tmp)) { R = RT; bNewerTmp = KT == EFile::Newer; UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: %s recovered from its .tmp"), *N); }
		}
		if (!R && KB == EFile::Good)
		{
			if (KM == EFile::Broken && bAside)
			{
				// the save is there and damaged: the generation before takes its place (the damaged one is in corrupt/)
				RecoverPhotos(S47J::Strs(RB, TEXT("photos")));
				if (S47Saves::WriteAtomic(Main, BakText)) { R = RB; UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: %s restored from its .bak"), *N); }
			}
			else if (KM == EFile::Missing) { Gone.Add({ N, BakText, RB }); continue; }
		}
		if (!R) continue;
		const FS47SaveMeta M = MetaOf(R, N);
		if (M.Id.IsEmpty()) continue;
		Metas.Add(M.Id, M);
		if (RB && !bNewerTmp) BakPhotos.Add(M.Id, S47J::Strs(RB, TEXT("photos")));
	}
	for (const FLater& L : Gone)
	{
		// The save is gone and only its .bak is left. This build removes a .bak with its save, and its writes never leave a save
		// missing, so an older build has removed it, or a whole case. It is brought back only when this build saw the save last
		// time and the same game goes on in the case (a save there played at least as long); otherwise it is put away in archive/.
		const FS47SaveMeta B = MetaOf(L.RB, L.N);
		bool bSameGame = false;
		for (const TPair<FString, FS47SaveMeta>& KV : Metas) if (KV.Value.CaseId == B.CaseId && !KV.Value.Newer() && KV.Value.Playtime >= B.Playtime) bSameGame = true;
		const FString Main = Dir / L.N;
		if (bHaveSeen && SeenBefore.Contains(B.Id) && bSameGame)
		{
			RecoverPhotos(B.Photos);
			if (S47Saves::WriteAtomic(Main, L.BakText))
			{
				UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: %s restored from its .bak"), *L.N);
				Metas.Add(B.Id, B);
				BakPhotos.Add(B.Id, B.Photos);
			}
		}
		else if (ArchiveBak(Main + TEXT(".bak"), B))
			Notices.AddUnique(FString::Printf(TEXT("An old backup of CASE %d was put in the archive (LOAD CASE: ARCHIVE)."), B.CaseId));
	}
	// the prints of saves set aside earlier (corrupt/) and of cases put away by a new game (archive/) are not swept
	for (const TCHAR* Aside : { TEXT("corrupt"), TEXT("archive") })
	{
		TArray<FString> Kept;
		F.FindFilesRecursive(Kept, *(Dir / Aside), TEXT("save-*"), true, false);
		for (const FString& K : Kept) KeepRawKeys(K);
	}
	// prints an older build swept away under a save that is here (or its .bak): back from where they were kept aside
	for (const TPair<FString, FS47SaveMeta>& KV : Metas) RecoverPhotos(KV.Value.Photos);
	// SAVE-SAFETY-20261117: a case this build saw saves in, empty now, with an archive: say where they are (a NEW GAME stopped
	// between, or an older build's)
	for (int32 C = 1; C <= S47Saves::CASES; ++C)
	{
		if (List(C).Num()) continue;
		bool bHad = false;
		for (const FString& Id : SeenBefore) if (Id.StartsWith(FString::Printf(TEXT("%d:"), C))) bHad = true;
		if (!bHad) continue;
		for (const FS47ArchivedCase& A : ListArchive())
			if (A.CaseId == C) { Notices.Add(FString::Printf(TEXT("CASE %d is empty. Its saves are in the archive (LOAD CASE: ARCHIVE) and can be restored."), C)); break; }
	}
	WriteSeen();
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

// STORY-OUT-20261123: a NEW STORY night (a Freeform session with a storyDirector) has opened as plain Freeform since G2-20261119 (the
// director's field is read as nothing; -S47SaveCompatTest proves it), so with 1 it is offered as the Freeform save it is.
// TOM-ANSWERS-20261123 (Tom 23 Nov, question 1: «ja»): default 1. Such a save is listed in Continue, LOAD CASE and the pause menu's
// load, opens as Freeform, and its case is no longer taken for a new Freeform game as a Story-only case (FreeFreeformCase). A legacy
// chapter save (sessionMode not "freeform") stays hidden either way. 0: hidden with the Story saves, as before.
static TAutoConsoleVariable<int32> CVarNewStoryAsFreeform(TEXT("s47.save.NewStoryAsFreeform"), 1,
	TEXT("Saves: 1 (default, Tom 23 Nov) a NEW STORY night's save (Freeform with a storyDirector) is listed and continued as the Freeform save it opens as; 0 it is hidden with the Story saves, as before."), ECVF_Default);

bool FS47SaveStore::IsStorySave(const FString& Id) const
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *SavePath(Id))) return false; // unreadable: the ordinary load reports it
	const S47J::FObj State = S47J::Obj(S47J::Read(Text), TEXT("state"));
	if (!State.IsValid()) return false;
	if (S47J::Str(State, TEXT("sessionMode"), TEXT("story")) != TEXT("freeform")) return true;
	return CVarNewStoryAsFreeform.GetValueOnAnyThread() == 0 && S47J::Obj(State, TEXT("storyDirector")).IsValid();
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
	Drain(); // (D203-20261126: a background write first)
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
	// SAVE-SAFETY-20261116/17: a new game over a taken case puts the old one away at its first save: the new save is written to its
	// .tmp first and the old case moved to archive/ just before the rename (and back if the rename fails), so a stop in between
	// leaves the old case in place, or the old case archived and the whole new save in its .tmp (taken into use at the next start)
	Drain(); // D203-20261126: the one before is done first (saves are written in the order made)
	LastTiming.Reset(); // (PLAYLOG-FIX-20261125: this save's writes, the timed copy's too)
	const bool bReplace = PendingReplace.Contains(CaseId);
	// D203-20261126 (s47.save.AsyncWrite): a routine autosave's text and disk write on a worker; never NEW GAME's first save (it moves the
	// old case away just before its rename, and back if the write fails)
	bDeferWrite = bAsyncNext && !bReplace; bAsyncNext = false;
	ON_SCOPE_EXIT { bDeferWrite = false; if (Queued.Num()) LaunchQueued(); };
	FString Arc;
	int32 S = Slot;
	if (bReplace) { if (S < 0) S = 0; Generation.Remove(CaseId); TimedAt.Remove(CaseId); }
	else if (S < 0) S = NextAuto(CaseId);
	if (S < 0)
	{
		// every autosave slot of the case holds a newer build's save: nothing to write over (said once, not at every autosave)
		OutError = TEXT("Every autosave of this case was made by a newer build. Not overwritten.");
		return {};
	}
	TFunction<bool()> Before;
	if (bReplace)
	{
		const FString Keep = FPaths::GetCleanFilename(SavePath(S47Saves::SaveId(CaseId, Kind, S))) + TEXT(".tmp");
		Before = [this, CaseId, Keep, &Arc, &OutError]
		{
			if (ArchiveCase(CaseId, Arc, Keep)) return true;
			OutError = TEXT("The old case could not be put away. Nothing was changed.");
			return false;
		};
	}
	TOptional<FS47SaveMeta> R = WriteRecord(CaseId, Kind, S, State, Card, OutError, Before);
	if (!R && !Arc.IsEmpty())
	{
		IPlatformFile& P = IPlatformFile::GetPlatformPhysical();
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *(Arc / TEXT("*")), true, false);
		for (const FString& N : Files) if (!P.FileExists(*(Dir / N))) P.MoveFile(*(Dir / N), *(Arc / N));
		Init();
	}
	if (R && bReplace) PendingReplace.Remove(CaseId);
	// SAVE-SAFETY-20261117: every 8 minutes of autosaves a copy goes to a timed slot of its own (AUTO .. AUTO + TIMED - 1), the
	// older of the two; the turning slots are left as they were (a chapter's, an area's or a departure's save stays)
	if (R && Kind == TEXT("auto") && Slot < 0)
	{
		const double T = Now();
		double& Last = TimedAt.FindOrAdd(CaseId, -1);
		if (Last < 0)
		{
			Last = T;
			for (const FS47SaveMeta& M : List(CaseId)) if (M.Timed() && !M.Newer()) { Last = M.SavedAt; break; }
		}
		if (T - Last >= S47Saves::TIMED_EVERY_MS)
		{
			const int32 TS = NextTimed(CaseId);
			FString TimedErr;
			if (TS >= 0 && WriteRecord(CaseId, Kind, TS, State, Card, TimedErr)) Last = T;
			else if (TS >= 0) { UE_LOG(LogS47Saves, Warning, TEXT("S47: saves: timed copy of case %d not written: %s"), CaseId, *TimedErr); }
			else Last = T;
		}
	}
	return R;
}

bool FS47SaveStore::ArchiveCase(int32 CaseId, FString& OutDir, const FString& Keep)
{
	Drain(); // (D203-20261126: a background write first)
	OutDir.Reset();
	IPlatformFile& P = IPlatformFile::GetPlatformPhysical();
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Dir / FString::Printf(TEXT("save-%d-*"), CaseId)), true, false);
	Files.Remove(Keep);
	if (!Files.Num()) return true;
	const FString Arc = Dir / TEXT("archive") / FString::Printf(TEXT("%s-case%d"), *Stamp(), CaseId);
	if (!P.CreateDirectoryTree(*Arc)) return false;
	// SAVE-SAFETY-20261117: the prints go with them (copies, in Arc/photos): an older build's Sweep deletes them from photos/
	TArray<FString> Keys;
	for (const FString& N : Files) for (const FString& K : RawKeys(Dir / N)) Keys.AddUnique(K);
	RecoverPhotos(Keys);
	for (const FString& K : Keys)
	{
		const FString Kept = Dir / TEXT("bak") / TEXT("photos") / (K + TEXT(".txt"));
		const FString Dst = Arc / TEXT("photos") / (K + TEXT(".txt"));
		const FString Src = IFileManager::Get().FileExists(*PhotoPath(K)) ? PhotoPath(K) : Kept;
		if (IFileManager::Get().FileExists(*Src) && !S47Saves::CloneFile(Dst, Src))
		{
			UE_LOG(LogS47Saves, Warning, TEXT("S47: case %d not put away: print %s could not be copied"), CaseId, *K);
			IFileManager::Get().DeleteDirectory(*Arc, false, true);
			return false;
		}
	}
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
	KeptPhotos.Append(Keys);
	SyncDir(Dir);
	OutDir = Arc;
	UE_LOG(LogS47Saves, Display, TEXT("S47: case %d put away in %s (%d files, %d prints copied; nothing deleted)"), CaseId, *Arc, Moved.Num(), Keys.Num());
	return true;
}

TArray<FS47ArchivedCase> FS47SaveStore::ListArchive() const
{
	TArray<FS47ArchivedCase> Out;
	TArray<FString> Dirs;
	IFileManager::Get().FindFiles(Dirs, *(Dir / TEXT("archive") / TEXT("*")), false, true);
	for (const FString& D : Dirs)
	{
		FS47ArchivedCase A;
		A.Dir = Dir / TEXT("archive") / D;
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *(A.Dir / TEXT("save-*.json")), true, false);
		for (const FString& N : Files)
		{
			FString Text;
			S47J::FObj R;
			const EFile K = Classify(A.Dir / N, Text, R);
			if (K != EFile::Good && K != EFile::Newer) continue;
			const FS47SaveMeta M = MetaOf(R, N);
			if (M.CaseId < 1) continue;
			++A.Saves;
			if (!A.CaseId || M.SavedAt > A.Newest.SavedAt) { A.Newest = M; A.CaseId = M.CaseId; }
		}
		if (A.Saves) Out.Add(A);
	}
	Out.Sort([](const FS47ArchivedCase& A, const FS47ArchivedCase& B) { return A.Newest.SavedAt > B.Newest.SavedAt; });
	return Out;
}

bool FS47SaveStore::RestoreArchived(const FString& ArcDir, int32& OutCase, FString& OutError)
{
	Drain(); // (D203-20261126: a background write first)
	OutCase = 0;
	const FS47ArchivedCase* A = nullptr;
	const TArray<FS47ArchivedCase> All = ListArchive();
	for (const FS47ArchivedCase& X : All) if (FPaths::IsSamePath(X.Dir, ArcDir)) A = &X;
	if (!A) { OutError = TEXT("That archived case is not there any more."); return false; }
	const int32 To = List(A->CaseId).Num() == 0 ? A->CaseId : FreeCase();
	if (!To) { OutError = TEXT("Every case is in use. Free a case first; nothing was changed."); return false; }
	IPlatformFile& P = IPlatformFile::GetPlatformPhysical();
	TArray<FString> Files, Keys;
	IFileManager::Get().FindFiles(Files, *(A->Dir / TEXT("save-*")), true, false);
	// the prints first, so no save points at one that is not there
	for (const FString& N : Files) for (const FString& K : RawKeys(A->Dir / N)) Keys.AddUnique(K);
	// LOOP-R6A-20261117: a print the archive holds that cannot be copied stops the restore before any save is moved
	for (const FString& K : Keys)
	{
		const FString Src = A->Dir / TEXT("photos") / (K + TEXT(".txt"));
		if (IFileManager::Get().FileExists(*PhotoPath(K)) || !IFileManager::Get().FileExists(*Src)) continue;
		if (!S47Saves::CloneFile(PhotoPath(K), Src))
		{
			OutError = TEXT("A photograph in the archived case could not be copied back. Nothing was moved; the case is still in the archive.");
			Init();
			return false;
		}
		Stored.Add(K);
	}
	const FString From = FString::Printf(TEXT("save-%d-"), A->CaseId), Into = FString::Printf(TEXT("save-%d-"), To);
	TArray<TPair<FString, FString>> Done; // (where it went, where it was)
	for (const FString& N : Files)
	{
		if (!N.StartsWith(From)) continue;
		const FString Target = Dir / (Into + N.Mid(From.Len()));
		if (P.FileExists(*Target)) continue; // (never over a save)
		bool bOk;
		if (To == A->CaseId) bOk = P.MoveFile(*Target, *(A->Dir / N));
		else
		{
			// into another case: the card says which case it is in
			FString Text;
			S47J::FObj R = FFileHelper::LoadFileToString(Text, *(A->Dir / N)) ? S47J::Read(Text) : nullptr;
			bOk = R.IsValid();
			if (bOk)
			{
				FS47SaveMeta M = MetaOf(R, N);
				M.CaseId = To; M.Id = S47Saves::SaveId(To, M.Kind, M.Slot);
				S47J::Set(R, TEXT("id"), M.Id); S47J::Set(R, TEXT("caseId"), To);
				bOk = S47Saves::WriteAtomic(Target, S47J::Write(R)) && P.DeleteFile(*(A->Dir / N));
			}
		}
		if (!bOk)
		{
			OutError = TEXT("The archived case could not be moved back. What was moved has been put back in the archive.");
			for (const TPair<FString, FString>& D : Done) P.MoveFile(*D.Value, *D.Key);
			Init();
			return false;
		}
		Done.Add({ Target, A->Dir / N });
	}
	// what is left in the folder (its print copies) stays until nothing in it is a save
	TArray<FString> Left;
	IFileManager::Get().FindFiles(Left, *(A->Dir / TEXT("save-*")), true, false);
	// LOOP-R6A-20261117: and until every print it holds is in photos/ (the folder may have the only copy)
	bool bPrintsHome = true;
	for (const FString& K : Keys) bPrintsHome &= IFileManager::Get().FileExists(*PhotoPath(K)) || !IFileManager::Get().FileExists(*(A->Dir / TEXT("photos") / (K + TEXT(".txt"))));
	if (!Left.Num() && bPrintsHome) IFileManager::Get().DeleteDirectory(*A->Dir, false, true);
	SyncDir(Dir);
	Init();
	OutCase = To;
	UE_LOG(LogS47Saves, Display, TEXT("S47: archived %s restored into case %d (%d files)"), *ArcDir, To, Done.Num());
	return true;
}

int32 FS47SaveStore::NextAuto(int32 CaseId)
{
	// Autosaves take turns; one written less than a minute and a half ago is updated in place.
	// SAVE-SAFETY-20261117: the turning slots only (the timed copies have their own), and never one a newer build wrote (-1 when
	// all are)
	const TArray<FS47SaveMeta> All = List(CaseId).FilterByPredicate([](const FS47SaveMeta& M) { return M.Kind == TEXT("auto") && M.Slot >= 0 && M.Slot < S47Saves::AUTO; });
	const TArray<FS47SaveMeta> Autos = All.FilterByPredicate([](const FS47SaveMeta& M) { return !M.Newer(); });
	const bool bFresh = Generation.Remove(CaseId) == 0;
	if (bFresh && Autos.Num() && All[0].Id == Autos[0].Id && Now() - Autos[0].SavedAt < 90000) return Autos[0].Slot;
	for (int32 i = 0; i < S47Saves::AUTO; ++i) if (!All.ContainsByPredicate([i](const FS47SaveMeta& M) { return M.Slot == i; })) return i;
	return Autos.Num() ? Autos.Last().Slot : -1; // the oldest
}

int32 FS47SaveStore::NextTimed(int32 CaseId) const
{
	const TArray<FS47SaveMeta> All = List(CaseId).FilterByPredicate([](const FS47SaveMeta& M) { return M.Timed(); });
	for (int32 i = S47Saves::AUTO; i < S47Saves::AUTO + S47Saves::TIMED; ++i) if (!All.ContainsByPredicate([i](const FS47SaveMeta& M) { return M.Slot == i; })) return i;
	const TArray<FS47SaveMeta> Ours = All.FilterByPredicate([](const FS47SaveMeta& M) { return !M.Newer(); });
	return Ours.Num() ? Ours.Last().Slot : -1;
}

TOptional<FS47SaveMeta> FS47SaveStore::WriteRecord(int32 CaseId, const FString& Kind, int32 Slot, const S47J::FObj& State, const FS47SaveCard& Card, FString& OutError, TFunction<bool()> BeforeRename)
{
	OutError.Reset();
	const double PrepAt = FPlatformTime::Seconds(); // (D203-20261126: the copy and the prints, before the text)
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
	if (const FS47SaveMeta* Was = Metas.Find(Meta.Id); Was && Was->Newer() && !BeforeRename)
	{
		// SAVE-SAFETY-20261116: a newer build's save is never written over (this build would drop what it does not know)
		OutError = FString::Printf(TEXT("Saved by a newer build (%s). Not overwritten."), *NewerBuild(Meta.Id));
		return {};
	}
	Meta.Rev = S47Saves::FORMAT_REV; Meta.Build = S47Saves::BuildVersion();
	Meta.CaseId = CaseId; Meta.Kind = Kind; Meta.Slot = Slot; Meta.SavedAt = Now();
	Meta.Playtime = FMath::RoundHalfFromZero(Card.Playtime); Meta.Chapter = Card.Chapter; Meta.Place = Card.Place; Meta.Clock = Card.Clock; Meta.Thumb = Card.Thumb; Meta.Synopsis = Card.Synopsis; Meta.TakenNight = Card.TakenNight;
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
	// SAVE-SAFETY-20261117: the save about to become the .bak keeps copies of its prints in bak/photos (an older build's Sweep)
	if (const FS47SaveMeta* Was = Metas.Find(Meta.Id); Was && !BeforeRename) CopyPhotos(Was->Photos, Dir / TEXT("bak"));
	const TFunctionRef<bool(const FString&)> Good(GoodRecord);
	// PLAYLOG-FIX-20261125: the write's parts timed for US47Flow::WriteSave's timing line (s47.save.TimeLog); the record is built here
	// with its id and state, so it is a good record as written (the next .bak may be its clone: s47.save.BakTrust)
	double TimeAt = FPlatformTime::Seconds();
	const double PrepMs = (TimeAt - PrepAt) * 1000.;
	const auto Lap = [&TimeAt] { const double T = FPlatformTime::Seconds(), Ms = (T - TimeAt) * 1000.; TimeAt = T; return Ms; };
	// the in-memory side of a written record (after the write; for a background write when it is handed over)
	const auto Took = [&]
	{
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
	};
	if (bDeferWrite && !BeforeRename)
	{
		// D203-20261126 (s47.save.AsyncWrite): Record is this save's own tree (Slim a deep copy made by text, the card's values copied
		// in): nothing else points into it, so the worker reads it alone. The text it writes is the same S47J::Write of the same tree.
		FAsyncJob J;
		J.Path = SavePath(Meta.Id); J.Id = Meta.Id; J.Line = FString::Printf(TEXT("%s, %s, %s; in the background"), *Meta.Chapter, *Meta.Place, *Meta.Clock);
		J.Record = Record; J.CaseId = CaseId; J.bTimed = Kind == TEXT("auto") && Slot >= S47Saves::AUTO; // (the timed copies' slots)
		Queued.Add(MoveTemp(J));
		Took();
		LastTiming += FString::Printf(TEXT("%s[prep %.1f, text and disk on a worker]"), LastTiming.IsEmpty() ? TEXT("") : TEXT(" "), PrepMs);
		return Meta;
	}
	const FString RecordText = S47J::Write(Record);
	const double JsonMs = Lap();
	if (!AtomicWrite(SavePath(Meta.Id), RecordText, &Good, BeforeRename, true)) { if (OutError.IsEmpty()) OutError = TEXT("The save could not be written."); return {}; }
	const double DiskMs = Lap();
	Took();
	Sweep();
	WriteSeen();
	LastTiming += FString::Printf(TEXT("%s[%d KB: prep %.1f, json %.1f, disk %.1f, sweep %.1f ms]"), LastTiming.IsEmpty() ? TEXT("") : TEXT(" "), RecordText.Len() / 1024, PrepMs, JsonMs, DiskMs, Lap());
	UE_LOG(LogS47Saves, Display, TEXT("S47: saved %s (%s, %s, %s)"), *Meta.Id, *Meta.Chapter, *Meta.Place, *Meta.Clock);
	return Meta;
}

bool FS47SaveStore::Remove(const FString& Id, FString& OutError)
{
	Drain(); // (D203-20261126: a background write first)
	if (!IFileManager::Get().Delete(*SavePath(Id), false, true, true)) { OutError = TEXT("The save could not be deleted."); return false; }
	// (its backup and any .tmp go with it, or the next start would bring the deleted save back)
	IFileManager::Get().Delete(*(SavePath(Id) + TEXT(".bak")), false, true, true);
	IFileManager::Get().Delete(*(SavePath(Id) + TEXT(".tmp")), false, true, true);
	Metas.Remove(Id);
	BakPhotos.Remove(Id);
	Sweep();
	WriteSeen();
	return true;
}

bool FS47SaveStore::RemoveCase(int32 CaseId, FString& OutError)
{
	Drain(); // (D203-20261126: a background write first)
	for (const FS47SaveMeta& M : List(CaseId)) if (!Remove(M.Id, OutError)) return false;
	if (Active() == CaseId) IFileManager::Get().Delete(*ActivePath(), false, true, true);
	return true;
}

void FS47SaveStore::Sweep()
{
	// Photographs no save points at any more are deleted.
	TSet<FString> Used;
	for (const TPair<FString, FS47SaveMeta>& KV : Metas) for (const FString& K : KV.Value.Photos) Used.Add(K);
	TSet<FString> Baks;
	for (const TPair<FString, TArray<FString>>& KV : BakPhotos) Baks.Append(KV.Value); // SAVE-SAFETY-20261116: the backups'
	Used.Append(Baks);
	Used.Append(KeptPhotos);                                                           // and the set-aside saves'
	TArray<FString> Stale;
	for (const FString& K : Stored) if (!Used.Contains(K)) Stale.Add(K);
	for (const FString& K : Stale) if (IFileManager::Get().Delete(*PhotoPath(K), false, true, true)) Stored.Remove(K);
	// SAVE-SAFETY-20261117: bak/photos holds the prints of the .bak files only
	TArray<FString> BakKept;
	IFileManager::Get().FindFiles(BakKept, *(Dir / TEXT("bak") / TEXT("photos") / TEXT("*.txt")), true, false);
	for (const FString& N : BakKept) if (!Baks.Contains(FPaths::GetBaseFilename(N))) IFileManager::Get().Delete(*(Dir / TEXT("bak") / TEXT("photos") / N), false, true, true);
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
	auto Exists = [](const FString& File) { return IFileManager::Get().FileExists(*File); };
	auto PrintOf = [](const FString& D, const FString& Url) { return D / TEXT("photos") / (PhotoKey(Url) + TEXT(".txt")); };
	// SAVE-SAFETY-20261117: an older build's Sweep (r5-base): it knows only save-*.json and deletes every print in photos/ that none
	// of them points at
	auto OldSweep = [&](const FString& D)
	{
		TSet<FString> Used;
		TArray<FString> Saves;
		IFileManager::Get().FindFiles(Saves, *(D / TEXT("save-*.json")), true, false);
		for (const FString& N : Saves) if (const S47J::FObj R = S47J::Read(Text(D / N))) for (const FString& K : S47J::Strs(R, TEXT("photos"))) Used.Add(K);
		TArray<FString> Prints;
		IFileManager::Get().FindFiles(Prints, *(D / TEXT("photos") / TEXT("*.txt")), true, false);
		for (const FString& N : Prints) if (!Used.Contains(FPaths::GetBaseFilename(N))) IFileManager::Get().Delete(*(D / TEXT("photos") / N));
	};
	auto WithRev = [&](const FString& File, int32 Rev, bool bDropState)
	{
		const S47J::FObj R = S47J::Read(Text(File));
		S47J::Set(R, TEXT("rev"), Rev); S47J::Set(R, TEXT("build"), TEXT("0.9.86"));
		if (bDropState) R->RemoveField(TEXT("state"));
		FFileHelper::SaveStringToFile(S47J::Write(R), *File);
	};
	{
		// a kill between the .tmp and the rename: the save is still there (the old one, or the whole new one from its .tmp)
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		S->Save(1, TEXT("manual"), 0, CaseWith(ORIGINAL), Card, Err);
		Clock += 1000;
		bool bStopped;
		{
			const FTestStop Stop(TEXT("save-1-manual-0.json"));
			bStopped = !S->Save(1, TEXT("manual"), 0, CaseWith(SECOND), Card, Err).IsSet();
		}
		const FString Main = D / TEXT("save-1-manual-0.json");
		const bool bBoth = Exists(Main) && Exists(Main + TEXT(".tmp"));
		Check(TEXT("interrupted write: the old save is still in place beside the .tmp"), bStopped && bBoth && GoodRecord(Text(Main)) && F1Url(S47J::Obj(S47J::Read(Text(Main)), TEXT("state"))) == TEXT("idb:") + PhotoKey(ORIGINAL));
		{
			const FTestStop Unused(TEXT("never-written.json"));
		}
		Check(TEXT("test stop: always cleared when its scope ends"), TestStopBeforeRename().IsEmpty());
		// (the old engine Move had deleted the save first: only the .tmp left)
		const FString Kept = Text(Main + TEXT(".tmp"));
		IFileManager::Get().Delete(*Main);
		TSharedRef<FS47SaveStore> After = Open(D);
		Check(TEXT("interrupted write: a whole .tmp without its save is taken into use"), After->List(1).Num() == 1 && F1Url(After->Load(TEXT("1:manual:0"))) == SECOND && !Exists(Main + TEXT(".tmp")));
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
		// PLAYLOG-FIX-20261125 (s47.save.BakTrust): a save this store wrote, unchanged, becomes the .bak as a clone; a file changed since
		// (even to the same length) is read and checked as before, so a damaged one still never becomes the backup
		Check(TEXT("bak trust: only this store's own bytes, unchanged, and only with the cvar on"), BakTrusted(true, 10, 7, 10, 7) && !BakTrusted(false, 10, 7, 10, 7)
			&& !BakTrusted(true, -1, 0, 0, 0) && !BakTrusted(true, 10, 7, 11, 7) && !BakTrusted(true, 10, 7, 10, 8));
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		S->Save(1, TEXT("manual"), 0, CaseWith(ORIGINAL), Card, Err);
		const FString Main = D / TEXT("save-1-manual-0.json"), First = Text(Main);
		Clock += 1000;
		S->Save(1, TEXT("manual"), 0, CaseWith(SECOND), Card, Err);
		const bool bCloned = Text(Main + TEXT(".bak")) == First && GoodRecord(First) && Text(Main) != First;
		const FString BakBefore = Text(Main + TEXT(".bak"));
		FString Same = Text(Main);
		for (TCHAR& C : Same) if (C != TEXT('\n')) C = TEXT('x'); // as long as the save, not a record
		FFileHelper::SaveStringToFile(Same, *Main, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		Clock += 1000;
		S->Save(1, TEXT("manual"), 0, CaseWith(ORIGINAL), Card, Err);
		Check(TEXT("bak trust: the generation before is its clone; a file changed to the same length is checked and kept out of the .bak"),
			bCloned && Text(Main + TEXT(".bak")) == BakBefore && GoodRecord(Text(Main)) && !S->LastTiming.IsEmpty(), S->LastTiming);
	}
	{
		// D203-20261126 (s47.save.AsyncWrite): the same saves written in the frame and on a worker leave the same files, byte for byte (the
		// records, their .bak, the timed copy, the prints, seen.json); the card is listed at once; anything that touches the files waits
		auto Files = [&Text](const FString& D)
		{
			TArray<FString> F;
			IFileManager::Get().FindFilesRecursive(F, *D, TEXT("*"), true, false);
			TMap<FString, FString> Out;
			for (const FString& Path : F) { FString Rel = Path; FPaths::MakePathRelativeTo(Rel, *(D + TEXT("/"))); Out.Add(Rel, Text(Path)); }
			return Out;
		};
		const double ClockAt = Clock;
		auto Run = [&](const FString& D, bool bAsync, bool& bListed, bool& bCleared, bool& bLoaded)
		{
			TSharedRef<FS47SaveStore> S = Open(D);
			S->bAsyncNext = bAsync; S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err);
			bCleared = !S->bAsyncNext;
			bListed = S->List(1).Num() == 1 && S->List(1)[0].Id == TEXT("1:auto:0");
			Clock += 30000;
			S->bAsyncNext = bAsync; S->Save(1, TEXT("auto"), -1, CaseWith(SECOND), Card, Err); // (the one before waited for: in place, the first is the .bak)
			Clock += TIMED_EVERY_MS;
			S->bAsyncNext = bAsync; S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err); // (a new turn, slot 1, and a timed copy beside it)
			bLoaded = F1Url(S->Load(TEXT("1:auto:1"))) == ORIGINAL && !S->WriteInFlight(); // (Load waits)
			S->Drain();
			return S;
		};
		bool bL0, bC0, bLd0, bL1, bC1, bLd1;
		const FString DSync = Fresh(), DAsync = Fresh();
		Clock = ClockAt; Run(DSync, false, bL0, bC0, bLd0);
		Clock = ClockAt; TSharedRef<FS47SaveStore> A = Run(DAsync, true, bL1, bC1, bLd1);
		const TMap<FString, FString> F0 = Files(DSync), F1 = Files(DAsync);
		bool bSame = F0.Num() == F1.Num() && F0.Num() >= 5;
		FString Diff;
		for (const TPair<FString, FString>& KV : F0) if (const FString* B = F1.Find(KV.Key); !B || *B != KV.Value) { bSame = false; Diff += KV.Key + TEXT(" "); }
		Check(TEXT("async write: the files written on a worker are byte for byte those written in the frame (records, .bak, timed copy, prints, seen.json)"), bSame,
			FString::Printf(TEXT("%d vs %d files; differ: %s"), F0.Num(), F1.Num(), *Diff));
		Check(TEXT("async write: the card is listed at once, the flag is spent by one save, and a load waits for the write"), bL1 && bC1 && bLd1 && bL0 && bC0 && bLd0);
		Check(TEXT("async write: a store opened afresh reads them (and a save written in the frame) as before"),
			F1Url(Open(DAsync)->Load(TEXT("1:auto:0"))) == SECOND && Open(DAsync)->List(1).Num() == 3 && F1Url(Open(DSync)->Load(TEXT("1:auto:1"))) == ORIGINAL);
		// a manual save right after a background one waits for it: both are there, in the order made
		Clock += 1000;
		A->bAsyncNext = true; A->Save(1, TEXT("auto"), -1, CaseWith(SECOND), Card, Err);
		const bool bFlying = A->WriteInFlight();
		const TOptional<FS47SaveMeta> Man = A->Save(1, TEXT("manual"), 0, CaseWith(ORIGINAL), Card, Err);
		Check(TEXT("async write: a manual save right after waits for the background one (written in the frame itself)"), bFlying && Man.IsSet() && !A->WriteInFlight()
			&& F1Url(Open(DAsync)->Load(TEXT("1:auto:1"))) == SECOND && F1Url(Open(DAsync)->Load(TEXT("1:manual:0"))) == ORIGINAL);
		// a background write that fails: the folder is read again, the failure is said, and its timed copy is not written after it
		{
			const FString DF = Fresh();
			TSharedRef<FS47SaveStore> S = Open(DF);
			int32 Fails = 0;
			S->OnAsyncFail = [&Fails](const FString&) { ++Fails; };
			S->bAsyncNext = true; S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err);
			Clock += TIMED_EVERY_MS + 1000;
			// (a new turn, slot 1, with a timed copy due; a folder where its .tmp goes makes the write fail, as a full disk would)
			const FString Block = DF / TEXT("save-1-auto-1.json.tmp");
			IFileManager::Get().MakeDirectory(*Block, true);
			S->bAsyncNext = true; const bool bHanded = S->Save(1, TEXT("auto"), -1, CaseWith(SECOND), Card, Err).IsSet();
			S->Drain();
			IFileManager::Get().DeleteDirectory(*Block, false, true);
			TArray<FString> Timed;
			IFileManager::Get().FindFiles(Timed, *(DF / FString::Printf(TEXT("save-1-auto-%d.json"), AUTO)), true, false);
			Check(TEXT("async write: a failed background write is said once, read back from the folder, and its timed copy skipped"),
				bHanded && Fails == 1 && S->List(1).Num() == 1 && !Exists(DF / TEXT("save-1-auto-1.json")) && Timed.Num() == 0 && F1Url(S->Load(TEXT("1:auto:0"))) == ORIGINAL,
				FString::Printf(TEXT("fails %d, cards %d, timed %d"), Fails, S->List(1).Num(), Timed.Num()));
		}
	}
	{
		// a damaged save: a copy in corrupt/, the .bak (the generation before) is used, and the prints of both are kept
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		S->Save(1, TEXT("manual"), 0, CaseWith(ORIGINAL), Card, Err);
		Clock += 1000;
		S->Save(1, TEXT("manual"), 0, CaseWith(SECOND), Card, Err);
		const FString Main = D / TEXT("save-1-manual-0.json");
		Check(TEXT("backup: the generation before is kept as .bak, with its print (and a copy in bak/photos)"), GoodRecord(Text(Main + TEXT(".bak"))) && CountPhotos(D) == 2
			&& Exists(D / TEXT("bak") / TEXT("photos") / (PhotoKey(ORIGINAL) + TEXT(".txt"))));
		// an older build runs in between: its Sweep deletes the .bak's print (only the .bak points at it)
		OldSweep(D);
		const bool bSwept = !Exists(PrintOf(D, ORIGINAL));
		Damage(Main);
		TSharedRef<FS47SaveStore> Again = Open(D);
		const TArray<FString> Told = Again->TakeNotices();
		Check(TEXT("backup: a damaged save is copied aside (not deleted) and the player is told"), Told.Num() == 1 && Count(D / TEXT("corrupt") / TEXT("save-*")) == 1
			&& Exists(D / TEXT("corrupt") / TEXT("photos") / (PhotoKey(SECOND) + TEXT(".txt"))));
		Check(TEXT("older build: the .bak taken into use gets its print back from bak/photos"), bSwept && Again->List(1).Num() == 1 && F1Url(Again->Load(TEXT("1:manual:0"))) == ORIGINAL);
		Again->Save(2, TEXT("manual"), 0, CaseWith(ORIGINAL), Card, Err); // (a sweep)
		Check(TEXT("backup: the damaged save's print survives a sweep"), CountPhotos(D) == 2);
		// damaged and no backup: not listed, a copy set aside once, the file itself left in place, its print kept
		Again->Save(3, TEXT("manual"), 1, CaseWith(SECOND), Card, Err);
		const FString Three = D / TEXT("save-3-manual-1.json");
		Damage(Three);
		const FString Broken = Text(Three);
		Again->Remove(TEXT("1:manual:0"), Err); Again->Remove(TEXT("2:manual:0"), Err);
		TSharedRef<FS47SaveStore> Third = Open(D);
		Third->Save(2, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err);
		Check(TEXT("parse error: a copy goes to corrupt/ and the original stays where it is"), Third->TakeNotices().Num() == 1 && Third->List(3).Num() == 0 && CountPhotos(D) == 2
			&& Text(Three) == Broken && Count(D / TEXT("corrupt") / TEXT("save-*")) == 2);
		Check(TEXT("parse error: set aside once, not at every start"), Open(D)->TakeNotices().Num() == 0 && Count(D / TEXT("corrupt") / TEXT("save-*")) == 2);
		Check(TEXT("backup: a deleted save does not come back from its .bak"), !Third->List(1).Num() && !Exists(Main + TEXT(".bak")));
#if PLATFORM_UNIX
		// a read error (the disk, the permissions) is not damage: the file is left alone, not copied, and comes back once readable
		const FString Two = D / TEXT("save-2-auto-0.json");
		const FString Before = Text(Two);
		chmod(TCHAR_TO_UTF8(*FPaths::ConvertRelativePathToFull(Two)), 0);
		FString Probe;
		const bool bUnreadable = !FFileHelper::LoadFileToString(Probe, *Two); // (as root every file reads: then this part is not tested)
		TSharedRef<FS47SaveStore> Blind = Open(D);
		const TArray<FString> BlindTold = Blind->TakeNotices();
		chmod(TCHAR_TO_UTF8(*FPaths::ConvertRelativePathToFull(Two)), 0644);
		if (bUnreadable)
			Check(TEXT("read error: the save is left where it is, not copied to corrupt/, and the player is told"), Blind->List(2).Num() == 0 && Exists(Two) && Text(Two) == Before
				&& Count(D / TEXT("corrupt") / TEXT("save-*")) == 2 && BlindTold.Num() == 1 && BlindTold[0].Contains(TEXT("could not be read from the disk")));
		Check(TEXT("read error: readable again, the save is back"), Open(D)->List(2).Num() == 1);
#endif
	}
	{
		// a save from a newer build: not opened, never written over, never moved (even when this build cannot read its record)
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		S->Save(1, TEXT("manual"), 0, CaseWith(ORIGINAL), Card, Err);
		const FString Main = D / TEXT("save-1-manual-0.json");
		const S47J::FObj R = S47J::Read(Text(Main));
		Check(TEXT("newer build: a save carries its build and format rev"), S47J::Int(R, TEXT("rev")) == FORMAT_REV && R->HasField(TEXT("build")));
		WithRev(Main, FORMAT_REV + 1, false);
		const FString Before = Text(Main);
		TSharedRef<FS47SaveStore> Old = Open(D);
		FString Why;
		const bool bWrote = Old->Save(1, TEXT("manual"), 0, CaseWith(SECOND), Card, Why).IsSet();
		Check(TEXT("newer build: not opened"), Old->NewerBuild(TEXT("1:manual:0")) == TEXT("0.9.86") && !Old->Load(TEXT("1:manual:0")).IsValid() && Old->Active() == 0);
		Check(TEXT("newer build: not written over"), !bWrote && Why.Contains(TEXT("newer build (0.9.86)")) && Text(Main) == Before);
		// a future format this build would call damaged (no 'state' where it looks): listed as newer, left where it is
		WithRev(Main, FORMAT_REV + 1, true);
		const FString Future = Text(Main);
		TSharedRef<FS47SaveStore> Again = Open(D);
		Check(TEXT("newer build: a future format is never moved to corrupt/"), Again->NewerBuild(TEXT("1:manual:0")) == TEXT("0.9.86") && Text(Main) == Future
			&& !Count(D / TEXT("corrupt") / TEXT("save-*")) && Again->TakeNotices().Num() == 0);
	}
	{
		// SAVE-SAFETY-20261117 autosaves never write over a newer build's: the slot is skipped; every slot newer: one quiet refusal
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		for (int32 i = 0; i < AUTO; ++i) { S->NewGeneration(1); Clock += 1000; S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Card, Err); }
		const FString Slot0 = D / TEXT("save-1-auto-0.json");
		WithRev(Slot0, FORMAT_REV + 1, false);
		const FString Newer0 = Text(Slot0);
		TSharedRef<FS47SaveStore> Old = Open(D);
		FString Ids;
		for (int32 i = 0; i < 4; ++i) { Old->NewGeneration(1); Clock += 100000; Ids += IdOf(Old->Save(1, TEXT("auto"), -1, CaseWith(SECOND), Card, Err)) + TEXT(" "); }
		Check(TEXT("newer build: autosaves turn round the other slots"), Text(Slot0) == Newer0 && !Ids.Contains(TEXT("1:auto:0")) && !Ids.Contains(TEXT("failed")), Ids);
		for (int32 i = 1; i < AUTO; ++i) WithRev(D / FString::Printf(TEXT("save-1-auto-%d.json"), i), FORMAT_REV + 1, false);
		TSharedRef<FS47SaveStore> Older = Open(D);
		FString Why;
		const bool bWrote = Older->Save(1, TEXT("auto"), -1, CaseWith(SECOND), Card, Why).IsSet();
		Check(TEXT("newer build: every autosave slot newer: refused, nothing written"), !bWrote && Why.Contains(TEXT("newer build")) && Text(Slot0) == Newer0);
	}
	{
		// unknown fields: the names this build knows are listed, not found by a round trip; the store keeps every field
		const S47J::FObj Saved = S47J::Read(TEXT("{\"v\":1,\"cash\":5,\"future\":{\"x\":1},\"later\":[2],\"camFlash\":true}"));
		const TSet<FString> Known = { TEXT("v"), TEXT("cash"), TEXT("later"), TEXT("camFlash") };
		const TMap<FString, TSharedPtr<FJsonValue>> Unknown = UnknownFields(Saved, Known);
		const S47J::FObj Next = S47J::Read(TEXT("{\"v\":1,\"cash\":7}"));
		KeepUnknown(Next, Unknown);
		Check(TEXT("unknown fields: only what is not known is kept, never over what the build wrote"), Unknown.Num() == 1 && S47J::Int(S47J::Obj(Next, TEXT("future")), TEXT("x")) == 1
			&& S47J::Int(Next, TEXT("cash")) == 7 && !Next->HasField(TEXT("later")) && !Next->HasField(TEXT("camFlash")));
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		const S47J::FObj G = Freeform(ORIGINAL); S47J::Set(G, TEXT("freeform"), Saved); S47J::Set(G, TEXT("fromLater"), TEXT("kept"));
		S->Save(1, TEXT("auto"), -1, G, Card, Err);
		const S47J::FObj Back = Open(D)->Load(TEXT("1:auto:0"));
		Check(TEXT("unknown fields: the store saves and loads them as they were"), S47J::Str(Back, TEXT("fromLater")) == TEXT("kept") && S47J::Int(S47J::Obj(S47J::Obj(Back, TEXT("freeform")), TEXT("future")), TEXT("x")) == 1);
	}
	{
		// NEW GAME over a taken case: nothing moves before the new game's first save; then the old case goes to archive/ with its prints
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		S->Save(1, TEXT("auto"), -1, Freeform(ORIGINAL), Card, Err);
		S->Save(1, TEXT("manual"), 0, Freeform(ORIGINAL), Card, Err);
		S->ReplaceOnFirstSave(1);
		Check(TEXT("new game: the old case stays until the first save"), Open(D)->List(1).Num() == 2 && S->List(1).Num() == 2);
		bool bFailed;
		{
			const FTestStop Stop(TEXT("save-1-auto-0.json")); // the first save stops before its rename: the old case is still in place
			bFailed = !S->Save(1, TEXT("auto"), -1, Freeform(SECOND), Card, Err).IsSet();
		}
		IFileManager::Get().Delete(*(D / TEXT("save-1-auto-0.json.tmp")));
		Check(TEXT("new game: a failed first save leaves the old case in place"), bFailed && S->List(1).Num() == 2 && Open(D)->List(1).Num() == 2 && !Count(D / TEXT("archive") / TEXT("save-*")));
		Clock += 1000;
		const bool bSaved = S->Save(1, TEXT("auto"), -1, Freeform(SECOND), Card, Err).IsSet();
		Check(TEXT("new game: the old case is archived at the first save, not deleted"), bSaved && S->List(1).Num() == 1 && Count(D / TEXT("archive") / TEXT("save-1-*")) >= 2
			&& S->ListArchive().Num() == 1 && S->ListArchive()[0].CaseId == 1);
		OldSweep(D); // (an older build: the archived case's print goes from photos/)
		Open(D)->Save(2, TEXT("manual"), 0, CaseWith(SECOND), Card, Err);
		Check(TEXT("older build: the archived case keeps its print beside it"), !Exists(PrintOf(D, ORIGINAL)) && Count(D / TEXT("archive") / (PhotoKey(ORIGINAL) + TEXT(".txt"))) == 1);
		// LOAD CASE -> ARCHIVE: back into an empty case (its own is taken now: case 3), with its print
		TSharedRef<FS47SaveStore> R = Open(D);
		int32 Into = 0;
		FString Why;
		const bool bBack = R->RestoreArchived(R->ListArchive()[0].Dir, Into, Why);
		Check(TEXT("archive: a case is restored into a free case with its prints"), bBack && Into == 3 && R->List(3).Num() == 2 && F1Url(R->Load(TEXT("3:manual:0"))) == ORIGINAL
			&& R->ListArchive().Num() == 0 && Open(D)->List(3).Num() == 2, Why);
		// Story saves do not take a Freeform case (and are archived, never deleted, when one is begun there)
		TSharedRef<FS47SaveStore> Again = Open(D);
		FString Gone;
		Again->RemoveCase(3, Gone);
		Again->Save(3, TEXT("manual"), 0, Freeform(ORIGINAL), Card, Err);
		Check(TEXT("new game: a case of only Story saves is free for Freeform"), Again->FreeCase() == 0 && Again->FreeFreeformCase() == 2);
		// TOM-ANSWERS-20261123 (s47.save.NewStoryAsFreeform, default 1 since Tom's «ja»): a NEW STORY night's save (Freeform with a
		// storyDirector) is the Freeform save it opens as, listed, unless the switch is 0; a legacy chapter save is a Story save either way
		const S47J::FObj Night = Freeform(SECOND);
		S47J::Set(Night, TEXT("storyDirector"), S47J::New());
		Again->Save(3, TEXT("manual"), 1, Night, Card, Err);
		const int32 Switch = CVarNewStoryAsFreeform.GetValueOnAnyThread();
		Check(TEXT("a NEW STORY night's save is listed as Freeform with s47.save.NewStoryAsFreeform 1 (hidden with 0); a chapter save stays a Story save"),
			Again->IsStorySave(TEXT("3:manual:1")) == (Switch == 0) && Again->IsStorySave(TEXT("2:manual:0")) && !Again->IsStorySave(TEXT("3:manual:0")),
			FString::Printf(TEXT("(the switch is %d)"), Switch));
	}
	{
		// SAVE-SAFETY-20261117: a stop between putting the old case away and the new save's rename
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		S->Save(1, TEXT("auto"), -1, Freeform(ORIGINAL), Card, Err);
		Clock += 1000;
		// the new save is whole in its .tmp, the old case archived: the next start takes the .tmp
		const S47J::FObj Rec = S47J::Read(Text(D / TEXT("save-1-auto-0.json")));
		S47J::Set(Rec, TEXT("place"), TEXT("New game")); S47J::Set(Rec, TEXT("savedAt"), Clock);
		FString Arc;
		const bool bPut = S->ArchiveCase(1, Arc);
		FFileHelper::SaveStringToFile(S47J::Write(Rec), *(D / TEXT("save-1-auto-0.json.tmp")));
		TSharedRef<FS47SaveStore> After = Open(D);
		Check(TEXT("new game stopped before the rename: the whole new save is taken from its .tmp"), bPut && After->List(1).Num() == 1 && After->List(1)[0].Place == TEXT("New game"));
		// archived and nothing written: the case is empty and the player is told where its saves are
		After->Save(2, TEXT("auto"), -1, Freeform(ORIGINAL), Card, Err);
		FString Arc2;
		After->ArchiveCase(2, Arc2);
		const TArray<FString> Told = Open(D)->TakeNotices();
		Check(TEXT("new game stopped: an empty case with a newer archive is reported"), Told.ContainsByPredicate([](const FString& T) { return T.Contains(TEXT("CASE 2 is empty")); }));
	}
	{
		// SAVE-SAFETY-20261117: a .bak whose save an older build deleted is not brought back to life; one beside the same game is
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		for (int32 Slot = 0; Slot < 2; ++Slot) for (int32 i = 0; i < 2; ++i) { Clock += 1000; S->Save(1, TEXT("manual"), Slot, CaseWith(i ? SECOND : ORIGINAL), Card, Err); }
		Check(TEXT("seen.json lists the saves this build saw"), S47J::Strs(S47J::Read(Text(D / TEXT("seen.json"))), TEXT("ids")).Num() == 2);
		// one save gone beside the same game (seen last time, the case goes on): its .bak takes its place
		IFileManager::Get().Delete(*(D / TEXT("save-1-manual-1.json")));
		Check(TEXT("backup: a save gone beside the same game is restored from its .bak"), Open(D)->List(1).Num() == 2);
		// an older build removed the case (it deletes save-*.json and leaves the .bak): put away in archive/, not revived
		IFileManager::Get().Delete(*(D / TEXT("save-1-manual-0.json")));
		IFileManager::Get().Delete(*(D / TEXT("save-1-manual-1.json")));
		OldSweep(D);
		TSharedRef<FS47SaveStore> After = Open(D);
		Check(TEXT("older build removed the case: its backups are archived, not restored"), After->List(1).Num() == 0 && !Exists(D / TEXT("save-1-manual-0.json.bak"))
			&& After->ListArchive().Num() == 1 && After->ListArchive()[0].Saves == 2 && After->TakeNotices().Num() >= 1);
		// and they can still be opened, prints and all
		int32 Into = 0;
		FString Why;
		const bool bBack = After->RestoreArchived(After->ListArchive()[0].Dir, Into, Why);
		Check(TEXT("older build removed the case: an archived backup opens with its print"), bBack && Into == 1 && F1Url(After->Load(After->List(1)[0].Id)) == ORIGINAL, Why);
		// an older build's NEW GAME in the case (a shorter game beside an old .bak): the .bak is put away, not mixed in
		const FString E = Fresh();
		TSharedRef<FS47SaveStore> T = Open(E);
		for (int32 i = 0; i < 2; ++i) { Clock += 1000; T->Save(1, TEXT("manual"), 1, CaseWith(ORIGINAL), Card, Err); }
		IFileManager::Get().Delete(*(E / TEXT("save-1-manual-1.json")));
		FS47SaveCard Short = Card; Short.Playtime = 10;
		T->Save(1, TEXT("auto"), -1, CaseWith(SECOND), Short, Err);
		TSharedRef<FS47SaveStore> U = Open(E);
		Check(TEXT("older build began a new game in the case: the old .bak is archived, not mixed in"), U->List(1).Num() == 1 && U->ListArchive().Num() == 1);
	}
	{
		// SAVE-SAFETY-20261117: a timed copy every 8 minutes goes to its own two slots; a milestone's save outlives three of them
		const FString D = Fresh();
		TSharedRef<FS47SaveStore> S = Open(D);
		FS47SaveCard Mile = Card; Mile.Place = TEXT("Milestone");
		FS47SaveCard Routine = Card; Routine.Place = TEXT("Routine");
		Clock += 30000; S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Routine, Err);
		S->NewGeneration(1); Clock += 1000;
		const FString MileId = IdOf(S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Mile, Err)); // (as the departure save: a generation each side)
		S->NewGeneration(1);
		int32 Timed = 0;
		double LastTimed = 0;
		for (int32 i = 0; i < 60; ++i)
		{
			Clock += 30000;
			S->Save(1, TEXT("auto"), -1, CaseWith(ORIGINAL), Routine, Err);
			for (const FS47SaveMeta& M : S->List(1)) if (M.Timed()) { if (M.SavedAt > LastTimed) { LastTimed = M.SavedAt; ++Timed; } break; }
		}
		const TArray<FS47SaveMeta> L = S->List(1);
		const FS47SaveMeta* Kept = L.FindByPredicate([&](const FS47SaveMeta& M) { return M.Id == MileId; });
		const int32 TimedSlots = L.FilterByPredicate([](const FS47SaveMeta& M) { return M.Timed(); }).Num();
		Check(TEXT("timed autosaves: three generations in their own slots, the milestone's save kept"), Timed >= 3 && TimedSlots == TIMED && Kept && Kept->Place == TEXT("Milestone")
			&& !L.ContainsByPredicate([](const FS47SaveMeta& M) { return M.Kind == TEXT("auto") && M.Slot >= AUTO + TIMED; }), FString::Printf(TEXT("%d timed, %d slots, %s"), Timed, TimedSlots, *MileId));
	}
	IFileManager::Get().DeleteDirectory(*Root, false, true);
	return bOk;
}
