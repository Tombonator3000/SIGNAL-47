#pragma once
#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
class US47Main;
struct FS47AlbumShot;

// ENLARGE-20261108 (Tom, 8 November: "bilder med detaljer som først synes ved forstørring i mørkerommet"). The photo lab's enlarger, by
// the wet bench. A developed print, a part of it (a third of the frame each way, nine parts), twice or four times as large. Freeform
// exposures keep their negative at twice the print's size (FS47Album, US47FieldCamera::Snap's Super), as it was rendered: what was
// out there and too small for the print is on the negative, a few grains of it, and shows here; nothing is added and nothing is
// named. At four times the grain shows too. A print of the enlargement goes in the album (paper, $1), with the first print's time,
// place and pose, so it goes up on the case board beside it. Freeform only; it keeps nothing of its own.
class FS47Enlarger
{
public:
	explicit FS47Enlarger(US47Main* InMain) : M(InMain), Life(MakeShared<uint8>(0)) {}
	// The panel, on a print (empty: the newest developed one).
	void Open(const FString& ShotId = FString());
	// F10: the enlargement of this print's part at this power, printed into the album; its id or empty.
	FString DevMake(const FString& ShotId, int32 Part, int32 Power);
	void DevSet(int32 Part, int32 Power) { Cell = FMath::Clamp(Part, 0, 8); Mag = Power >= 4 ? 4 : 2; }
	// DEVELOP-FINDS-20261117 (Tom: «DETTE bør jo komme frem i fremkalling»): a frame just collected at the wet bench. The best
	// enlargement this enlarger could have made of it is made by the developing: a small subject legible there is registered on the
	// frame, its claim due at OPS as the enlargement's would have been (no paper). The line for the developed print, or empty.
	FString Developed(const FString& ShotId);
	// The same for every developed frame that still keeps its negative (frames developed before this rule; once each, it holds).
	void DevelopedAll();

	// ---------- DARKROOM-BENCH-20261122 (Tom 26 November: «la maskinen på siden fungere som oppskalereren») ----------
	// s47.photo.Enlarger 1 (default): the enlarger is the machine on the bench beside the wet trays (SM_PhotoLab_EnlargerDetail), used
	// where it stands: E on it opens this panel on the newest print, the player picks a print (the newest six) and a part of it, and a
	// print of the enlargement costs a sheet of paper ($1, as before) and EnlargeMinutes of the night's time (with s47.darkroom.Life).
	// What it can show is what the frame already holds (its negative, ENLARGE-20261108): a small far subject the print was too small for
	// is legible on the enlargement and registers through the same claim (FS47FreeformDirector::EnlargedClaim, ClaimEnlargement). The
	// wet bench no longer opens it when no film waits; it says the enlarger is beside it. The enlarged print is an album print (saved
	// with "enlarged", as before). 0: no machine; the wet bench opens the enlarger when nothing waits, no time spent, as before.
	static bool MachineOn();
	static constexpr double EnlargeMinutes = 3;
	static const TCHAR* const MachineId;
	// The machine's use box (built once, at SARO), and -S47DarkroomTest=<dir>.
	void Step(double Dt);

	// ---------- the pure rules (tested) ----------
	// The middle of each of the nine parts, as a share of the frame (u right, v down), and its words: "the upper right".
	static FVector2D PartCentre(int32 Part);
	static FString PartWords(int32 Part);
	// A window Frac of Src's width and height, centred on U, V (kept inside the frame), resampled to OW by OH.
	static void Crop(const TArray<FColor>& Src, int32 SW, int32 SH, double U, double V, double Frac, int32 OW, int32 OH, TArray<FColor>& Out);
	static bool SelfTest(TArray<FString>& Lines);

private:
	US47Main* M = nullptr;
	TSharedPtr<uint8> Life;
	FString Shot;
	int32 Cell = 4, Mag = 2;
	TArray<const FS47AlbumShot*> Prints() const;
	// The enlargement: from the negative where it is kept, else from the print. Seed: its grain.
	bool Make(const FS47AlbumShot& S, int32 Part, int32 Power, TArray<FColor>& Out, int32& OutW, int32& OutH, bool& bFromNeg) const;
	bool MakeAt(const FS47AlbumShot& S, const FVector2D& At, double Seed, int32 Power, TArray<FColor>& Out, int32& OutW, int32& OutH, bool& bFromNeg) const;
	FString Caption(const FS47AlbumShot& S, int32 Part, int32 Power) const;
	FString Print(const FS47AlbumShot& S, int32 Part, int32 Power);
	bool DarkroomReady(bool bSay) const;
	// DARKROOM-BENCH-20261122: the machine, and the dev test (one bench press and one enlargement, with pictures)
	bool bMachine = false;
	double MachineRetry = 0;
	TWeakObjectPtr<class UStaticMeshComponent> MachineComp;
	bool MachineHere() const;
	bool BuildMachine();
	struct FTest
	{
		bool bOn = false, bDone = false, bOk = true;
		FString Dir, ShotId, Made;
		int32 Stage = 0;
		double T = 0, Next = 0, Started = 0, ClockWas = 0;
		int32 CashWas = 0;
		TArray<FString> Lines;
	} Test;
	void StepTest(double Dt);
	void TestLine(bool bGood, const FString& What);
	void TestShot(const TCHAR* Name);
	void TestFinish(const FString& Why);
};
