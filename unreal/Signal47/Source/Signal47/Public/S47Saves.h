#pragma once

#include "CoreMinimal.h"
#include "S47Json.h"
#include "Tasks/Task.h"

// Saved games, ported from web/src/core/saves.ts (the save contract in the design bible, part 13)
// and web/src/story/state.ts (what a save holds).
//
// Three cases. Each case keeps three autosaves that take turns and three manual saves. A save is
// the game state as JSON plus a little card for the menus (chapter, place, clock, play time, a
// small picture). Photographs are kept once, in a store of their own under a key made from their
// content, and saves point at them with 'idb:<key>', so an autosave never copies a 200 kB print.
//
// Where the web version has IndexedDB (and localStorage as a fallback), this keeps files under
// Saved/SaveGames: save-<case>-<kind>-<slot>.json (the record: the card's fields and 'state', the
// GameState exactly as the web version writes it), photos/<key>.txt (one photograph's data URL)
// and active.json (s47.activeCase). The references keep the web version's 'idb:' prefix, so a save
// written by either reads the same. The web version's move of its very first save format
// (migrateOldSave) has nothing to move here and is left out.
namespace S47Saves
{
	constexpr int32 CASES = 3, AUTO = 3, MANUAL = 3;
	// SAVE-SAFETY-20261117: two autosave slots of their own (AUTO, AUTO + 1) for the copy made every 8 minutes; the three turning
	// slots keep their old rule (a new generation at a chapter, an area, a departure), so a timed copy never replaces one of those
	constexpr int32 TIMED = 2;
	constexpr double TIMED_EVERY_MS = 8 * 60000;
	SIGNAL47_API FString SaveId(int32 CaseId, const FString& Kind, int32 Slot); // `${caseId}:${kind}:${slot}`
	SIGNAL47_API FString PhotoKey(const FString& Url);                          // 'p' + cyrb53(url) in base 36
	SIGNAL47_API double NowMs();                                                // Date.now()
	// SAVE-SAFETY-20261116: the save format's revision. Raise it by one whenever a save gets fields an older build would drop
	// (a build refuses to open, or write over, a save with a higher rev: "Saved by a newer build (0.9.86). Not opened.").
	constexpr int32 FORMAT_REV = 1;
	SIGNAL47_API FString BuildVersion();                                        // ProjectVersion, "0.9.84"
	// SAVE-SAFETY-20261116: written to Path.tmp, flushed to disk (fsync), then renamed over Path with the physical platform
	// file's MoveFile (POSIX rename(2) on Linux: the old file stays until the new one replaces it; FFileManagerGeneric::Move
	// deletes the target first). Good (when set) decides whether the file being replaced is kept as Path.bak first.
	SIGNAL47_API bool WriteAtomic(const FString& Path, const FString& Text, TFunctionRef<bool(const FString&)> Good);
	SIGNAL47_API bool WriteAtomic(const FString& Path, const FString& Text);
	// PLAYLOG-FIX-20261125 (s47.save.BakTrust): pure: whether the file about to become a .bak is the one this store wrote itself (its
	// size and CRC as written, KnownSize -1: not written by it), so that it is cloned without being parsed and checked again
	SIGNAL47_API bool BakTrusted(bool bOn, int64 KnownSize, uint32 KnownCrc, int64 SizeNow, uint32 CrcNow);
	// tests: the next atomic write to a path ending so stops after the .tmp is on disk, before the rename (a kill between the two).
	// Set it with FTestStop, which clears it when it goes out of scope (a test that never reaches the write leaves nothing behind).
	SIGNAL47_API FString& TestStopBeforeRename();
	struct FTestStop
	{
		explicit FTestStop(const FString& Suffix) { TestStopBeforeRename() = Suffix; }
		~FTestStop() { TestStopBeforeRename().Reset(); }
		FTestStop(const FTestStop&) = delete; FTestStop& operator=(const FTestStop&) = delete;
	};
	// SAVE-SAFETY-20261117: copies a file, as a reflink (FICLONE: no extra blocks on Btrfs) where the file system can, else byte for
	// byte; written beside and renamed into place. False when the source cannot be read or the copy not written.
	SIGNAL47_API bool CloneFile(const FString& To, const FString& From);
	// SAVE-SAFETY-20261117: the fields of Saved whose names are not in Known (what this build does not know: a newer build's).
	// KeepUnknown puts them back into a later save where that save has nothing under the name.
	SIGNAL47_API TMap<FString, TSharedPtr<FJsonValue>> UnknownFields(const S47J::FObj& Saved, const TSet<FString>& Known);
	SIGNAL47_API void KeepUnknown(const S47J::FObj& Out, const TMap<FString, TSharedPtr<FJsonValue>>& Unknown);
	// Checks the store against the web version's rules (tools/saves.cjs) in a scratch folder.
	SIGNAL47_API bool SelfTest(TArray<FString>& Out);
}

// SaveMeta: what the menus show of a save
struct SIGNAL47_API FS47SaveMeta
{
	FString Id;               // `${caseId}:${kind}:${slot}`
	int32 CaseId = 0;         // 1..CASES
	FString Kind;             // 'auto' | 'manual'
	int32 Slot = 0;           // 0..AUTO-1 or 0..MANUAL-1
	double SavedAt = 0;       // real time, ms
	double Playtime = 0;      // seconds of active play in this case
	FString Chapter;          // "Chapter 2: The Amended Record"
	FString Place;            // "Records room"
	FString Clock;            // the night's clock, "03:12"
	FString Thumb;            // a JPEG data URL; empty: null
	TArray<FString> Photos;   // photograph keys this save points at
	int32 Version = 2;
	int32 Rev = 0;            // SAVE-SAFETY-20261116: S47Saves::FORMAT_REV of the build that wrote it (0: before revisions)
	FString Build;            // that build's ProjectVersion
	FString Synopsis;         // SAVE-VHS-20261122: two or three notebook lines of the night, written with the save (optional; old saves have none)
	int32 TakenNight = 0;     // MENU-TALL-SAVE-20261203: the Freeform night the player was last taken (optional, "taken"; 0 never, or an older save)
	bool bChewed = false;     // SAVE-VHS-20261122: runtime only, never written: the menu shows it as a chewed tape that cannot be played
	bool Newer() const { return Rev > S47Saves::FORMAT_REV; }
	bool Timed() const { return Kind == TEXT("auto") && Slot >= S47Saves::AUTO; }

	void Write(const S47J::FObj& O) const;
	static FS47SaveMeta Read(const S47J::FObj& O);
};

// SaveCard: the card's part the game hands in with a save
struct FS47SaveCard
{
	FString Chapter, Place, Clock;
	double Playtime = 0;
	FString Thumb;
	FString Synopsis; // SAVE-VHS-20261122
	int32 TakenNight = 0; // MENU-TALL-SAVE-20261203
};

// SAVE-VHS-20261122: what a save's synopsis is made of (the game state at save time) and the synopsis made of it; pure.
struct FS47SynopsisIn
{
	int32 Night = 0;          // the Freeform day, 0: none (a story chapter)
	FString Place, Clock;
	FString Seen;             // the last kind of thing noticed tonight, as the happenings tally names it ("visit", "highway ufo"); empty: none
	bool bNoticed = false;    // something was noticed tonight, kind not known
	bool bCaseOpen = false;   // a case or a deadline is still open
	FString AskKind;          // Dale's last request: "look", "map" or "log"; empty: none
};
namespace S47Saves
{
	SIGNAL47_API FString Synopsis(const FS47SynopsisIn& In);
}

// story/state.ts: the chapter titles of the checkpoints the first web version knew, and the names
// of a GameState's fields (v 2):
//   v, checkpoint ('residual' | 'chapter1' ...), case (SavedCase | null), area, pose {x, z, yaw, pitch} | null,
//   doors {id: open}, flashlight, truck, truckPose, abduct, town, album, motelTv, seen, curve, odo
namespace S47State
{
	SIGNAL47_API FString CheckpointTitle(const FString& Checkpoint); // CHAPTERS[checkpoint], or empty
}

// SAVE-SAFETY-20261117: a case put away in archive/ (by NEW GAME, or a backup whose save an older build had deleted)
struct FS47ArchivedCase
{
	FString Dir;              // archive/<time>-case<N>[-bak]
	int32 CaseId = 0;         // the case it was in
	int32 Saves = 0;
	FS47SaveMeta Newest;      // its newest save's card
};

// SaveStore: the saves of all three cases and their photographs.
//
// SAVE-SAFETY-20261117, older builds: an older build knows only save-*.json and photos/, and its Sweep deletes every print in
// photos/ that no save-*.json points at. So whatever this build keeps aside keeps its own prints beside it: archive/<dir>/photos,
// corrupt/photos and bak/photos (the prints of the .bak files); they are put back into photos/ when such a file is taken into use.
// seen.json lists the saves this build saw last, so a .bak whose save an older build deleted is not brought back to life.
class SIGNAL47_API FS47SaveStore
{
public:
	explicit FS47SaveStore(const FString& InDir = FString());
	~FS47SaveStore(); // (D203-20261126: a write still on its way is finished first)

	// the web version opens its store while the title is up (ready); here the files are read at once
	void Init();
 // Device-profile story reward, independent of the rotating/deletable case slots.
 bool StoryCompleted() const { return bStoryCompleted; }
 bool Title47Erased() const { return bTitle47Erased; }
 bool MarkStoryCompleted();
 bool MarkTitle47Erased();
	bool bFallback = false; // true when the photo store could not be used (the menus say so)
	FString Dir;

	// ---------- reading ----------
	TArray<FS47SaveMeta> List(int32 CaseId = 0) const;            // newest first; 0: every case
	TOptional<FS47SaveMeta> Latest(int32 CaseId = 0) const;
	TArray<int32> UsedCases() const;
	int32 FreeCase() const;                                       // 0 when every case is taken
	// SAVE-SAFETY-20261116: for a new Freeform game: an empty case first, else one that holds only Story saves (those are
	// moved to archive/ at the new game's first save, never deleted); 0 when every case has a Freeform game
	int32 FreeFreeformCase() const;
	int32 Active() const;                                         // the case played last, 0 for none
	void SetActive(int32 CaseId);
	// the save Continue opens: the newest in the case played last, else the newest of all
	TOptional<FS47SaveMeta> ContinueSave() const;
	// FREEFORM-ONLY (Tom 16 Nov): a Story save (a legacy chapter save; with s47.save.NewStoryAsFreeform 0 also a Freeform night marked with
	// a storyDirector, which opens as Freeform since G2). Read from the file; nothing is loaded or changed.
	bool IsStorySave(const FString& Id) const;
	S47J::FObj Load(const FString& Id);                           // the GameState, or null (also for a save from a newer build)
	// SAVE-SAFETY-20261116: the build that wrote this save when it is newer than this one (its format rev is higher), else empty
	FString NewerBuild(const FString& Id) const;
	// what Init found and did that the player should hear of (unreadable saves set aside, a save recovered); taken once
	TArray<FString> TakeNotices() { TArray<FString> N = MoveTemp(Notices); Notices.Reset(); return N; }

	// ---------- writing ----------
	// Write a save. Slot -1 ('rotate') picks the autosave to replace. Returns the new card when it
	// is safely stored, or unset with the reason in OutError (what the web version throws).
	TOptional<FS47SaveMeta> Save(int32 CaseId, const FString& Kind, int32 Slot, const S47J::FObj& State, const FS47SaveCard& Card, FString& OutError);
	bool Remove(const FString& Id, FString& OutError);
	bool RemoveCase(int32 CaseId, FString& OutError);
	// SAVE-SAFETY-20261116 (NEW GAME over a taken case): nothing is deleted. The case's saves stay where they are until the new
	// game's first save; then they are moved to archive/<time>-case<N>/ (moved back if that save fails) and their prints kept.
	void ReplaceOnFirstSave(int32 CaseId) { PendingReplace.Add(CaseId); }
	void CancelReplace() { PendingReplace.Reset(); }
	// (Keep: a file of the case to leave where it is, the .tmp of the save about to take the case)
	bool ArchiveCase(int32 CaseId, FString& OutDir, const FString& Keep = FString());
	// SAVE-SAFETY-20261117: LOAD CASE -> ARCHIVE: the cases put away, newest first, and one moved back (with its prints) into its
	// own case when that is empty, else the first empty one (OutCase); fails, changing nothing, when every case is in use
	TArray<FS47ArchivedCase> ListArchive() const;
	bool RestoreArchived(const FString& ArcDir, int32& OutCase, FString& OutError);
	// The next autosave of this case starts a new generation (a chapter or an area begins).
	void NewGeneration(int32 CaseId) { Generation.Add(CaseId); }

	// what the tests change: the clock (Date.now) and the stand-in print
	TFunction<double()> Now;
	TFunction<FString()> MissingPrint;
	// tests: the next N photograph reads fail (a failed transaction)
	int32 FailReads = 0;
	// PLAYLOG-FIX-20261125: the last Save's writes (size, JSON, disk with its .bak and fsyncs, sweep), for the save timing line
	FString LastTiming;
	// D203-20261126 (s47.save.AsyncWrite, set by US47Flow::WriteAutosave for a routine autosave): the next Save builds its record on the
	// calling (game) thread as before, then hands the JSON text and the disk write (its .bak, fsyncs, rename; the timed copy's too) to a
	// worker. The card is in List() at once; the prints' sweep and seen.json follow when the write is done (Pump, each frame). Every
	// other call that touches the save files (Save, Load, Remove, RemoveCase, Init, ArchiveCase, RestoreArchived) finishes it first
	// (Drain). Cleared by Save. A write that fails rereads the folder (Init) and calls OnAsyncFail.
	bool bAsyncNext = false;
	TFunction<void(const FString&)> OnAsyncFail;
	void Pump();
	void Drain();
	bool WriteInFlight() const { return Pending.Task.IsValid(); }
	FString LastAsyncTiming; // the last background write's sizes and times, for the play log

private:
	struct FAsyncJob { FString Path, Id, Line; S47J::FObj Record; int32 CaseId = 0; bool bTimed = false, bOk = false, bSkipped = false; int32 KB = 0; double JsonMs = 0, DiskMs = 0; };
	TArray<FAsyncJob> Queued;                              // the records one Save leaves for the worker
	// the write on its way: the worker holds the jobs too (a shared copy), so they live until it is done whatever happens to the store;
	// a store assigned over (the live tests: call Drain first for the bookkeeping) waits for its own write before it takes the other's
	struct FPendingWrite
	{
		TSharedPtr<TArray<FAsyncJob>> Jobs;
		UE::Tasks::FTask Task;
		double Since = 0;
		FPendingWrite() = default;
		FPendingWrite(const FPendingWrite&) = default;
		FPendingWrite& operator=(const FPendingWrite& O) { if (this != &O) { if (Task.IsValid()) Task.Wait(); Jobs = O.Jobs; Task = O.Task; Since = O.Since; } return *this; }
	};
	FPendingWrite Pending;
	bool bDeferWrite = false;
	void CompleteAsync();
	void LaunchQueued();
 bool bStoryCompleted=false,bTitle47Erased=false,bCompletionWritable=true;
 bool WriteCompletion(bool Completed,bool Erased);
	TMap<FString, FS47SaveMeta> Metas;
	TSet<FString> Stored;                                  // photograph keys known to be in the store
	struct FUnread { FString Shown, Ref; };
	TMap<FString, FUnread> Unread;                         // photo id -> stand-in shown, reference kept
	TSet<int32> Generation;
	TSet<int32> PendingReplace;
	TMap<FString, TArray<FString>> BakPhotos;              // save id -> the prints its .bak points at (kept by Sweep)
	TSet<FString> KeptPhotos;                              // prints of saves set aside in corrupt/ and archive/ (kept by Sweep)
	TArray<FString> Notices;
	TMap<int32, double> TimedAt;                           // SAVE-SAFETY-20261117: when each case's last timed copy was made
	TSet<FString> SeenIds;                                 // what seen.json holds
	void KeepRawKeys(const FString& File);
	static TArray<FString> RawKeys(const FString& File);
	// the prints copied beside a file kept aside (ToDir/photos), and put back from the places kept aside into photos/
	void CopyPhotos(const TArray<FString>& Keys, const FString& ToDir) const;
	void RecoverPhotos(const TArray<FString>& Keys);
	void WriteSeen();
	bool ArchiveBak(const FString& Bak, const FS47SaveMeta& M);
	FString BakStamp;         // one folder for every backup one opening puts away (the clock's second can turn between two)

	int32 NextAuto(int32 CaseId);
	int32 NextTimed(int32 CaseId) const;
	TOptional<FS47SaveMeta> WriteRecord(int32 CaseId, const FString& Kind, int32 Slot, const S47J::FObj& State, const FS47SaveCard& Card, FString& OutError, TFunction<bool()> BeforeRename = nullptr);
	void Sweep();
	FString SavePath(const FString& Id) const;
	FString PhotoPath(const FString& Key) const;
	FString ActivePath() const;
	TOptional<FString> ReadPhoto(const FString& Key);
	bool WriteFile(const FString& Path, const FString& Text) const;
};
