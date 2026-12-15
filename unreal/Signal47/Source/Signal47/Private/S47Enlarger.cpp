#include "S47Enlarger.h"
#include "S47PhotoOwn.h"
#include "S47Happenings.h"
#include "S47Album.h"
#include "S47Darkroom.h"
#include "S47FieldCamera.h"
#include "S47Freeform.h"
#include "S47FreeformDirector.h"
#include "S47Image.h"
#include "S47Kit.h"
#include "S47Main.h"
#include "S47Night.h"
#include "S47PinBoard.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47Flow.h"
#include "S47Inter.h"
#include "S47PhotoLab.h"
#include "S47Startup.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47World.h"
#include "S47Yard.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "Widgets/Layout/SBox.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47Enlarger, Log, All);

namespace S47EnlargerLocal
{
	constexpr int32 PrintW = 640, PrintH = 400; // the enlargement, the size of a print
	constexpr int32 PaperCost = 1;
	// DARKROOM-BENCH-20261122: the enlarger on the bench beside the wet trays (SM_PhotoLab_EnlargerDetail's bounds, S47PhotoLabDetail.cpp:
	// centre 17.00, 1.44, -5.41 m, half 0.24 by 0.46 by 0.24), its use box a little out from the wall so the eye finds it from the room.
	const FVector MachineAt(17.0, 1.40, -5.25), MachineSize(.52, .95, .52);
	TAutoConsoleVariable<int32> CvEnlarger(TEXT("s47.photo.Enlarger"), 1, TEXT("DARKROOM-BENCH-20261122 (Tom 26 Nov): 1 the machine beside the wet bench is the enlarger, used where it stands (pick a developed print and a part of it; a print of the enlargement costs $1 of paper and three minutes of the night); 0 no machine, the wet bench opens the enlarger when nothing waits, no time spent."));
	const TCHAR* const PartNames[9] = { TEXT("the upper left"), TEXT("the top"), TEXT("the upper right"), TEXT("the left"), TEXT("the middle"), TEXT("the right"), TEXT("the lower left"), TEXT("the bottom"), TEXT("the lower right") };
}

const TCHAR* const FS47Enlarger::MachineId = TEXT("photo:enlarger");
bool FS47Enlarger::MachineOn() { return S47EnlargerLocal::CvEnlarger.GetValueOnAnyThread() != 0; }

// ---------- the pure rules ----------

FVector2D FS47Enlarger::PartCentre(int32 Part)
{
	const int32 Pt = FMath::Clamp(Part, 0, 8);
	return FVector2D((Pt % 3 + .5) / 3.0, (Pt / 3 + .5) / 3.0);
}

FString FS47Enlarger::PartWords(int32 Part)
{
	return S47EnlargerLocal::PartNames[FMath::Clamp(Part, 0, 8)];
}

void FS47Enlarger::Crop(const TArray<FColor>& Src, int32 SW, int32 SH, double U, double V, double Frac, int32 OW, int32 OH, TArray<FColor>& Out)
{
	Out.Reset();
	if (SW <= 0 || SH <= 0 || Src.Num() != SW * SH || OW <= 0 || OH <= 0) return;
	const double Fr = FMath::Clamp(Frac, .05, 1.0);
	const double Cu = FMath::Clamp(U, Fr * .5, 1 - Fr * .5), Cv = FMath::Clamp(V, Fr * .5, 1 - Fr * .5);
	const double Xs = (Cu - Fr * .5) * SW, Ys = (Cv - Fr * .5) * SH, Span = Fr * SW, SpanY = Fr * SH;
	Out.SetNumUninitialized(OW * OH);
	for (int32 Y = 0; Y < OH; ++Y) for (int32 X = 0; X < OW; ++X)
	{
		// The middle of each output pixel, in the source, read between its four nearest (bilinear).
		const double Sx = FMath::Clamp(Xs + (X + .5) * Span / OW - .5, 0.0, SW - 1.0), Sy = FMath::Clamp(Ys + (Y + .5) * SpanY / OH - .5, 0.0, SH - 1.0);
		const int32 Ix = FMath::Min(int32(Sx), SW - 2 < 0 ? 0 : SW - 2), Iy = FMath::Min(int32(Sy), SH - 2 < 0 ? 0 : SH - 2);
		const double Tx = FMath::Clamp(Sx - Ix, 0.0, 1.0), Ty = FMath::Clamp(Sy - Iy, 0.0, 1.0);
		const FColor& A = Src[Iy * SW + Ix];
		const FColor& B = Src[Iy * SW + FMath::Min(Ix + 1, SW - 1)];
		const FColor& Pc = Src[FMath::Min(Iy + 1, SH - 1) * SW + Ix];
		const FColor& D = Src[FMath::Min(Iy + 1, SH - 1) * SW + FMath::Min(Ix + 1, SW - 1)];
		const auto Mix = [Tx, Ty](uint8 Qa, uint8 Qb, uint8 Qc, uint8 Qd) { return uint8(FMath::Clamp(FMath::RoundToInt(FMath::Lerp(FMath::Lerp(double(Qa), double(Qb), Tx), FMath::Lerp(double(Qc), double(Qd), Tx), Ty)), 0, 255)); };
		Out[Y * OW + X] = FColor(Mix(A.R, B.R, Pc.R, D.R), Mix(A.G, B.G, Pc.G, D.G), Mix(A.B, B.B, Pc.B, D.B), 255);
	}
}

// ---------- the darkroom ----------

TArray<const FS47AlbumShot*> FS47Enlarger::Prints() const
{
	TArray<const FS47AlbumShot*> Out;
	if (!M || !M->Night || !M->Night->Album) return Out;
	for (const FS47AlbumShot& Sh : M->Night->Album->Shots())
		if (!Sh.bUnavailable && !Sh.Url.IsEmpty() && Sh.IsDeveloped()) Out.Add(&Sh);
	return Out;
}

bool FS47Enlarger::Make(const FS47AlbumShot& Sh, int32 Part, int32 Power, TArray<FColor>& Out, int32& OutW, int32& OutH, bool& bFromNeg) const
{
	return MakeAt(Sh, PartCentre(Part), FMath::FloorToDouble(Sh.Clock * 1000) + Part * 131 + Power * 7, Power, Out, OutW, OutH, bFromNeg);
}

bool FS47Enlarger::MakeAt(const FS47AlbumShot& Sh, const FVector2D& At, double Seed, int32 Power, TArray<FColor>& Out, int32& OutW, int32& OutH, bool& bFromNeg) const
{
	using namespace S47EnlargerLocal;
	TArray<FColor> Src;
	int32 SW = 0, SH = 0;
	bFromNeg = !Sh.Neg.IsEmpty() && S47Image::DecodePixels(Sh.Neg, Src, SW, SH) && SW > 0 && SH > 0;
	if (!bFromNeg && !S47Image::DecodePixels(Sh.Url, Src, SW, SH)) return false;
	OutW = OutW <= 0 ? PrintW : OutW; OutH = OutH <= 0 ? PrintH : OutH;
	Crop(Src, SW, SH, At.X, At.Y, 1.0 / FMath::Max(1, Power), OutW, OutH, Out);
	if (Out.IsEmpty()) return false;
	if (bFromNeg) US47FieldCamera::FilmLook(Out, OutW, OutH, Seed); // the paper's own grain, as any print
	else
	{
		// From the print: its grain is already in it, larger now; a little more from the second paper.
		uint32 Rng = US47FieldCamera::ToUint32(Seed);
		for (FColor& Px : Out)
		{
			Rng = Rng * 1664525u + 1013904223u;
			const int32 Nz = int32((Rng >> 24) % 15) - 7;
			Px.R = uint8(FMath::Clamp(Px.R + Nz, 0, 255)); Px.G = uint8(FMath::Clamp(Px.G + Nz, 0, 255)); Px.B = uint8(FMath::Clamp(Px.B + Nz, 0, 255));
		}
	}
	return true;
}

FString FS47Enlarger::Caption(const FS47AlbumShot& Sh, int32 Part, int32 Power) const
{
	const FString Where = Sh.Place.IsEmpty() ? FString() : FString::Printf(TEXT(", %s"), *Sh.Place);
	return FString::Printf(TEXT("Enlarged %dx, %s of the frame. %s%s."), Power, *PartWords(Part), *FS47PinBoard::StampOf(Sh.Clock), *Where);
}

bool FS47Enlarger::DarkroomReady(bool bSay) const
{
	if (!M || !M->Freeform) return false;
	// D45-20261110 (D45-17): the wet bench's rule (FS47Darkroom): the door shut and the safelight on before the paper is out.
	const FString Why = !M->Freeform->HasPowerForReactiveLight() ? FString(TEXT("PHOTO LAB: No power for the enlarger's lamp."))
		: M->Freeform->Darkroom ? M->Freeform->Darkroom->Block()
		: M->Web && M->Web->IsDoorOpen(TEXT("labDoor")) ? FString(TEXT("PHOTO LAB: Close the door first.")) : FString();
	if (!Why.IsEmpty() && bSay && M->UI) M->UI->Toast(Why, 4.f);
	return Why.IsEmpty();
}

FString FS47Enlarger::Print(const FS47AlbumShot& Sh, int32 Part, int32 Power)
{
	if (!M || !M->Night || !M->Night->Album || !M->Freeform || !DarkroomReady(true)) return FString();
	TArray<FColor> Px; int32 Wd = 0, Hgt = 0; bool bNeg = false;
	if (!Make(Sh, Part, Power, Px, Wd, Hgt, bNeg)) return FString();
	if (!M->Freeform->Spend(S47EnlargerLocal::PaperCost)) { if (M->UI) M->UI->Toast(S47PhotoOwn::PayText() ? (S47PhotoOwn::PayAtOps() ? TEXT("PHOTO LAB: No money left for paper. Photographs, records and samples pay; the OPS PC pays for prints.") : S47PhotoOwn::PayAtBench() ? TEXT("PHOTO LAB: No money left for paper. Photographs, records and samples pay; collect a print at the wet bench.") : TEXT("PHOTO LAB: No money left for paper. Photographs, records and samples pay.")) : TEXT("PHOTO LAB: No money left for paper."), S47PhotoOwn::PayText() ? 5.f : 3.5f); return FString(); }
	const FS47AlbumShot From = Sh; // the album grows: keep a copy
	// ENLARGE-20261108 (-> M3, 13 Nov): a strange thing the print was too small for, legible now, makes this its photograph for OPS.
	// Only off the negative: the print has nothing more in it than it shows.
	FString Claim; FVector2D ClaimAt(.5, .5); int32 Reward = 0;
	const FVector2D At = PartCentre(Part);
	if (bNeg && M->Freeform->Director) Claim = M->Freeform->Director->EnlargedClaim(From, At.X, At.Y, Power, Px, Wd, Hgt, ClaimAt, Reward);
	const TPair<FString, FVector2D> Target = Claim.IsEmpty() ? TPair<FString, FVector2D>() : TPair<FString, FVector2D>(TEXT("freeform:") + Claim, ClaimAt);
	const FString Id = M->Night->Album->AddEnlargement(From, Px, Wd, Hgt, Caption(From, Part, Power), Target);
	UE_LOG(LogS47Enlarger, Display, TEXT("S47: enlarger: %s, part %d at %dx from the %s, printed as %s"), *From.Id, Part, Power, bNeg ? TEXT("negative") : TEXT("print"), *Id);
	if (!Id.IsEmpty())
	{
		if (!Claim.IsEmpty() && M->Freeform->Director)
		{
			double Size = 0; FVector2D Unused;
			FS47FreeformDirector::EnlargedSubject(From.Targets, At.X, At.Y, Power, Size, Unused);
			M->Freeform->Director->ClaimEnlargement(Claim, Id, Size);
		}
		// DARKROOM-BENCH-20261122 (s47.photo.Enlarger, with s47.darkroom.Life): the exposure, the developer and the fixer of the second sheet
		const bool bTime = MachineOn() && FS47Darkroom::LifeOn();
		if (bTime) M->Freeform->SpendTime(EnlargeMinutes * 60.);
		if (M->UI) M->UI->Toast((Claim.IsEmpty() ? FString(TEXT("PHOTO LAB: The enlargement is in your album, beside the first print."))
			: FString::Printf(TEXT("PHOTO LAB: The enlargement is in your album. It shows more than the print did. Register it at OPS for $%d."), Reward))
			+ (bTime ? TEXT(" Three minutes at the enlarger.") : TEXT("")), 5.5f);
		M->RequestAutosave();
	}
	return Id;
}

// DEVELOP-FINDS-20261117: the developing does what the enlarger did, on the frame itself.
FString FS47Enlarger::Developed(const FString& ShotId)
{
	if (!M || !M->Night || !M->Night->Album || !M->Freeform || !M->Freeform->Director) return FString();
	FS47FreeformDirector& Dir = *M->Freeform->Director;
	// The frame in the album, by reference (its negative is large: no copy). Nothing below adds to or removes from the album.
	FS47AlbumShot* Frame = M->Night->Album->Data.Shots.FindByPredicate([&ShotId](const FS47AlbumShot& X) { return X.Id == ShotId; });
	if (!Frame || Frame->bDevChecked || Frame->bUnavailable || Frame->Url.IsEmpty() || !Frame->Enlarged.IsEmpty() || !Frame->IsDeveloped()) return FString();
	Frame->bDevChecked = true; // looked at once, after its developing; what fails the rules now fails them for good, as an enlargement would
	if (Frame->Neg.IsEmpty()) return FString();
	// Each small subject at its best, the largest first; one that fails the light rule gives way to the next.
	for (const FS47FreeformDirector::FPrintedFind& Find : FS47FreeformDirector::PrintedSubjects(Frame->Targets))
	{
		const FString Key = TEXT("freeform:") + Find.Claim;
		if (Frame->Targets.ContainsByPredicate([&Key](const TPair<FString, FVector2D>& T) { return T.Key == Key; })) continue;
		// FIRSTHOUR-20261122: the barn's hay door figure is the enlarger's to find, not the developing's (S47FirstDay.cpp)
		if (FS47Happenings::FirstHourOn() && Find.Claim.EndsWith(FS47Happenings::FirstHourBarnTail)) continue;
		// Paid, or as good a photograph already (PrintFind holds the rule; this spares the negative a decode).
		if (Dir.PhotoClaims().ContainsByPredicate([&Find](const FS47FreeformDirector::FPhotoClaim& C) { return C.Id == Find.Claim && (C.bPaid || C.Quality >= Find.Size); })) continue;
		// The enlargement the developing makes, off the negative only (the print has nothing more in it), for the light rule.
		TArray<FColor> Px; int32 Wd = 0, Hgt = 0; bool bNeg = false;
		if (!MakeAt(*Frame, Find.Centre, FMath::FloorToDouble(Frame->Clock * 1000) + Find.Power * 7, Find.Power, Px, Wd, Hgt, bNeg) || !bNeg) return FString();
		// Judged on this subject alone, so a larger one in the same window does not stand in for it.
		FS47AlbumShot Probe; Probe.Id = Frame->Id; Probe.bUnavailable = Frame->bUnavailable;
		Probe.Targets.Add(TPair<FString, FVector2D>(FString::Printf(TEXT("%s%d:%s"), FS47FreeformDirector::SmallPrefix, FMath::RoundToInt32(Find.Size / Find.Power * 10000), *Find.Claim), Find.FrameAt));
		FVector2D ClaimAt(.5, .5); int32 Reward = 0;
		if (Dir.EnlargedClaim(Probe, Find.Centre.X, Find.Centre.Y, Find.Power, Px, Wd, Hgt, ClaimAt, Reward) != Find.Claim) continue;
		if (!Dir.PrintFind(*Frame, Find.Claim, Find.Size, Find.FrameAt)) continue;
		const FS47FreeformDirector::FPhotoClaim* Made = Dir.PhotoClaims().FindByPredicate([&Find](const FS47FreeformDirector::FPhotoClaim& C) { return C.Id == Find.Claim; });
		const int32 Part = FMath::Clamp(int32(Find.FrameAt.Y * 3), 0, 2) * 3 + FMath::Clamp(int32(Find.FrameAt.X * 3), 0, 2);
		UE_LOG(LogS47Enlarger, Display, TEXT("S47: developing %s brings out %s at %dx ($%d)"), *ShotId, *Find.Claim, Find.Power, Reward);
		M->RequestAutosave();
		return FString::Printf(TEXT("On the print, small, in %s of the frame: %s. It is on the frame's record at OPS, for $%d."), *PartWords(Part), Made ? *Made->Title : TEXT("something"), Made ? Made->Reward : Reward);
	}
	return FString();
}

void FS47Enlarger::DevelopedAll()
{
	if (!M || !M->Night || !M->Night->Album) return;
	TArray<FString> Ids;
	for (const FS47AlbumShot& Sh : M->Night->Album->Shots())
		if (!Sh.bDevChecked && !Sh.Neg.IsEmpty() && Sh.Enlarged.IsEmpty() && Sh.IsDeveloped() && Sh.Targets.ContainsByPredicate([](const TPair<FString, FVector2D>& T) { return T.Key.StartsWith(FS47FreeformDirector::SmallPrefix); }))
			Ids.Add(Sh.Id);
	for (const FString& Id : Ids) Developed(Id);
}

void FS47Enlarger::Open(const FString& ShotId)
{
	using namespace S47EnlargerLocal;
	if (!M || !M->UI) return;
	const TArray<const FS47AlbumShot*> All = Prints();
	if (!ShotId.IsEmpty()) Shot = ShotId;
	const FS47AlbumShot* const* Found = All.FindByPredicate([this](const FS47AlbumShot* Sh) { return Sh->Id == Shot; });
	const FS47AlbumShot* On = Found ? *Found : All.Num() ? All.Last() : nullptr;
	TArray<S47Kit::FW> Panel;
	Panel.Add(S47Kit::Section(TEXT("SARO / PHOTO LAB"), TEXT("THE ENLARGER")));
	if (M->Night && M->Night->Album && !M->Night->Album->PendingLabPhoto()) Panel.Add(S47Kit::Small(TEXT("No exposed film is waiting at the wet bench.")));
	if (!On)
	{
		Panel.Add(S47Kit::Text(TEXT("No developed prints yet. Develop a roll at the wet bench first; the enlarger takes a print and its negative.")));
		M->UI->Open(S47Kit::Shell(M->UI, TEXT("ENLARGER"), S47Kit::Col(Panel), 900));
		return;
	}
	Shot = On->Id;
	const TWeakPtr<uint8> Guard = Life;
	// The prints: the newest six.
	{
		TArray<S47Kit::FW> Choice;
		for (int32 I = FMath::Max(0, All.Num() - 6); I < All.Num(); ++I)
		{
			const FS47AlbumShot& Sh = *All[I];
			const FString Label = FString::Printf(TEXT("%s%s"), *FS47PinBoard::StampOf(Sh.Clock), Sh.Enlarged.IsEmpty() ? TEXT("") : TEXT(" (enl.)"));
			Choice.Add(S47Kit::Button(Label, [this, Guard, Id = Sh.Id] { if (Guard.IsValid()) Open(Id); }, Sh.Id == Shot));
		}
		Panel.Add(S47Kit::Row(Choice));
	}
	TArray<FColor> Px; int32 Wd = 0, Hgt = 0; bool bNeg = false;
	const bool bMade = Make(*On, Cell, Mag, Px, Wd, Hgt, bNeg);
	// LeftCol: the print and its nine parts; right: what the enlarger throws on the easel.
	TArray<S47Kit::FW> LeftCol;
	LeftCol.Add(SNew(SBox).HAlign(HAlign_Center)[S47Kit::Image(S47Image::FromDataUrl(On->Url), 330.f)]);
	for (int32 Row = 0; Row < 3; ++Row)
	{
		TArray<S47Kit::FW> PartRow;
		for (int32 Col = 0; Col < 3; ++Col)
		{
			const int32 Part = Row * 3 + Col;
			static const TCHAR* const Short[9] = { TEXT("UPPER LEFT"), TEXT("TOP"), TEXT("UPPER RIGHT"), TEXT("LEFT"), TEXT("MIDDLE"), TEXT("RIGHT"), TEXT("LOWER LEFT"), TEXT("BOTTOM"), TEXT("LOWER RIGHT") };
			PartRow.Add(S47Kit::Button(Short[Part], [this, Guard, Part] { if (Guard.IsValid()) { Cell = Part; Open(); } }, Part == Cell));
		}
		LeftCol.Add(S47Kit::Row(PartRow));
	}
	LeftCol.Add(S47Kit::Row({
		S47Kit::Button(TEXT("2x"), [this, Guard] { if (Guard.IsValid()) { Mag = 2; Open(); } }, Mag == 2),
		S47Kit::Button(TEXT("4x"), [this, Guard] { if (Guard.IsValid()) { Mag = 4; Open(); } }, Mag == 4) }));
	TArray<S47Kit::FW> RightCol;
	if (bMade) RightCol.Add(SNew(SBox).HAlign(HAlign_Center)[S47Kit::Image(S47Image::FromPixels(Px, Wd, Hgt), 520.f)]);
	RightCol.Add(S47Kit::Text(Caption(*On, Cell, Mag)));
	if (!bNeg) RightCol.Add(S47Kit::Small(TEXT("Its negative was not kept: this is the print, larger.")));
	RightCol.Add(S47Kit::Action(MachineOn() && FS47Darkroom::LifeOn() ? FString::Printf(TEXT("MAKE A PRINT OF THIS (PAPER, $%d, THREE MINUTES)"), PaperCost) : FString::Printf(TEXT("MAKE A PRINT OF THIS (PAPER, $%d)"), PaperCost), [this, Guard]
	{
		if (!Guard.IsValid() || !M || !M->Night || !M->Night->Album) return;
		const FS47AlbumShot* Sh = M->Night->Album->Shots().FindByPredicate([this](const FS47AlbumShot& X) { return X.Id == Shot; });
		if (Sh && !Print(*Sh, Cell, Mag).IsEmpty()) Open();
	}));
	Panel.Add(S47Kit::Two(S47Kit::Col(LeftCol), S47Kit::Col(RightCol), 1.f, 1.5f));
	M->UI->Open(S47Kit::Shell(M->UI, TEXT("ENLARGER"), S47Kit::Col(Panel), 1180));
}

FString FS47Enlarger::DevMake(const FString& ShotId, int32 Part, int32 Power)
{
	if (!M || !M->Night || !M->Night->Album) return FString();
	const FS47AlbumShot* Sh = M->Night->Album->Shots().FindByPredicate([&ShotId](const FS47AlbumShot& X) { return X.Id == ShotId; });
	return Sh ? Print(*Sh, Part, Power) : FString();
}

// ---------- DARKROOM-BENCH-20261122: the machine ----------

bool FS47Enlarger::MachineHere() const
{
	return MachineOn() && M && M->IsFreeform() && M->Mode == US47Main::EMode::Play && M->World && M->World->Area == TEXT("saro") && !M->World->bDriving;
}

bool FS47Enlarger::BuildMachine()
{
	using namespace S47EnlargerLocal;
	if (bMachine) return true;
	if (!M || !M->Web || !M->Web->IsLoaded() || !M->Inter) return false;
	const FS47Obj Parent = M->Web->Obj(TEXT("yard.occluders[2]")); // the lab group, as S47PhotoLabDetail and the darkroom's switch use
	const FS47WebNode* ParentNode = Parent ? M->Web->Node(Parent.I) : nullptr;
	if (!ParentNode || !ParentNode->Comp.IsValid()) return false;
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!Cube) return false;
	bMachine = true;
	// One box round the enlarger for the eye's ray (the detail mesh has no collision), hidden in game as the feeder's use box is.
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(M->Web, MakeUniqueObjectName(M->Web, UStaticMeshComponent::StaticClass(), FName(TEXT("EnlargerUse"))));
	C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(ParentNode->Comp.Get()); C->SetStaticMesh(Cube);
	C->SetWorldLocation(S47Three::ToUE(MachineAt)); C->SetWorldScale3D(S47Three::DirToUE(MachineSize));
	C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
	C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
	C->SetHiddenInGame(true); C->SetCastShadow(false); C->SetGenerateOverlapEvents(false); C->SetCanEverAffectNavigation(false);
	C->RegisterComponent();
	MachineComp = C;
	const FS47Obj Box = M->Web->ObjAt(M->Web->AdoptNode(C, Parent.I, TEXT("photoLab:enlargerUse")));
	if (Box) M->Web->MarkUsable(Box.I, MachineId);
	const TWeakPtr<uint8> Guard = Life;
	FS47Interactable It;
	It.Id = MachineId; It.Object = Box; It.Range = 2.2;
	It.Label = [this, Guard]
	{
		if (!Guard.IsValid() || !MachineHere()) return FString();
		return Prints().IsEmpty() ? FString(TEXT("Enlarger / no developed prints yet")) : FString(TEXT("Enlarger / make a larger print"));
	};
	It.Use = [this, Guard] { if (Guard.IsValid() && MachineHere()) Open(); };
	It.Examine = [this, Guard]
	{
		if (!Guard.IsValid() || !MachineHere()) return FString();
		return FString(TEXT("The enlarger: a lamp, a lens and a bellows on a column over the easel. A negative in the carrier throws its picture onto the paper, as large as the head is raised."));
	};
	M->Inter->Add(It);
	UE_LOG(LogS47Enlarger, Display, TEXT("S47: enlarger: the machine beside the wet bench is usable (%s at %s)"), MachineId, *MachineAt.ToCompactString());
	return true;
}

void FS47Enlarger::Step(double Dt)
{
	// The box goes with the web (a reload, another area's web, a Continue that rebuilds the lab): built again when the lab is back.
	if (bMachine && (!MachineComp.IsValid() || !M || !M->Web || !M->Web->IsLoaded() || !M->Inter || !M->Inter->Get(MachineId)))
	{
		bMachine = false;
		UE_LOG(LogS47Enlarger, Display, TEXT("S47: enlarger: the machine's use box went with the web; it is made again when the lab is there"));
	}
	MachineRetry -= Dt;
	if (MachineOn() && !bMachine && MachineRetry <= 0 && M && M->IsFreeform()) { MachineRetry = 1.; BuildMachine(); }
	StepTest(Dt);
}

// ---------- DARKROOM-BENCH-20261122: -S47DarkroomTest=<dir> ----------

void FS47Enlarger::TestLine(bool bGood, const FString& What)
{
	Test.bOk &= bGood;
	const FString L = FString::Printf(TEXT("S47: darkroom test %s: %s"), bGood ? TEXT("PASS") : TEXT("FAIL"), *What);
	Test.Lines.Add(L);
	if (bGood) { UE_LOG(LogS47Enlarger, Display, TEXT("%s"), *L); }
	else { UE_LOG(LogS47Enlarger, Error, TEXT("%s"), *L); }
}

void FS47Enlarger::TestShot(const TCHAR* Name)
{
	const FString File = Test.Dir / (FString(Name) + TEXT(".png"));
	FScreenshotRequest::RequestScreenshot(File, true, false);
	UE_LOG(LogS47Enlarger, Display, TEXT("S47: darkroom test picture %s"), *File);
}

void FS47Enlarger::TestFinish(const FString& Why)
{
	if (Test.bDone) return;
	Test.bDone = true;
	UE_LOG(LogS47Enlarger, Display, TEXT("S47: darkroom test %s: %s (s47.photo.BenchOnePress %d, s47.photo.Enlarger %d)"), Test.bOk ? TEXT("DONE") : TEXT("FAILED"), *Why, FS47Darkroom::OnePressOn() ? 1 : 0, MachineOn() ? 1 : 0);
	auto O = S47J::New();
	S47J::Set(O, TEXT("status"), Test.bOk ? TEXT("PASS") : TEXT("FAIL"));
	S47J::Set(O, TEXT("reason"), Why);
	S47J::Set(O, TEXT("shot"), Test.ShotId);
	S47J::Set(O, TEXT("enlargement"), Test.Made);
	TArray<TSharedPtr<FJsonValue>> Ls;
	for (const FString& L : Test.Lines) Ls.Add(MakeShared<FJsonValueString>(L));
	O->SetArrayField(TEXT("lines"), Ls);
	S47J::Set(O, TEXT("method"), TEXT("Freeform at SARO with a /tmp profile: a frame exposed through the album's own film (ExposeFrom), the player put at the wet bench with the lab door shut and the safelight on, one bench press (the player's Use there), then the player before the enlarger, its use box picked by the eye's ray, E on it, and one print of the middle at 2x from the negative."));
	IFileManager::Get().MakeDirectory(*Test.Dir, true);
	FFileHelper::SaveStringToFile(S47J::Write(O, true), *(Test.Dir / TEXT("result.json")));
	FPlatformMisc::RequestExitWithStatus(false, Test.bOk ? 0 : 1);
}

void FS47Enlarger::StepTest(double Dt)
{
	using namespace S47EnlargerLocal;
	if (Test.bDone) return;
	if (!Test.bOn)
	{
		if (Test.Started < 0) return;
		FString Dir;
		if (!FParse::Value(FCommandLine::Get(), TEXT("S47DarkroomTest="), Dir) || Dir.IsEmpty()) { Test.Started = -1; return; }
		Test.bOn = true; Test.Dir = Dir; Test.Started = FPlatformTime::Seconds();
		IFileManager::Get().MakeDirectory(*Test.Dir, true);
		FString User; FParse::Value(FCommandLine::Get(), TEXT("UserDir="), User);
		if (!User.StartsWith(TEXT("/tmp/"))) { TestLine(false, TEXT("an explicit temporary -UserDir=/tmp/... is required")); TestFinish(TEXT("no temporary profile")); return; }
		UE_LOG(LogS47Enlarger, Display, TEXT("S47: darkroom test: into %s"), *Test.Dir);
		FS47Darkroom::OnePressAfterTest(TEXT("the darkroom test")); // a harness before it in this run may have set the three steps
	}
	if (FPlatformTime::Seconds() - Test.Started > 300) { TestLine(false, FString::Printf(TEXT("timed out at stage %d"), Test.Stage)); TestFinish(TEXT("timed out")); return; }
	if (!M || !M->Flow || M->Flow->bStarting || S47Startup::Blocking() || M->Mode != US47Main::EMode::Play || !M->Freeform || !M->Freeform->Active()
		|| !M->Web || !M->Web->IsLoaded() || !M->Player || !M->World || !M->Night || !M->Night->Album || !M->Inter || !M->UI) return;
	Test.T += FMath::Max(0., Dt);
	if (Test.T < Test.Next) return;
	FS47FreeformSession& F = *M->Freeform;
	FS47Album& Album = *M->Night->Album;
	const auto Go = [this](int32 Stage, double After) { Test.Stage = Stage; Test.Next = Test.T + After; };
	const auto Frame = [this, &Album]() { return Album.Shots().FindByPredicate([this](const FS47AlbumShot& S) { return S.Id == Test.ShotId; }); };
	switch (Test.Stage)
	{
	case 0:
		if (M->World->bDriving) M->World->StopDriving();
		if (M->Web->Area() != TEXT("saro")) { M->World->Enter(TEXT("saro")); Go(0, 2); return; }
		Go(1, 3); return;
	case 1:
	{
		if (!F.HasPowerForReactiveLight()) { TestLine(false, TEXT("SARO has power for the darkroom")); TestFinish(TEXT("no power")); return; }
		M->UI->Close(true);
		const FVector Eye(M->Player->Pos.X, M->Player->FloorY + 1.6, M->Player->Pos.Z);
		FString Id;
		const bool bShot = Album.ExposeFrom(Eye, Eye + FVector(0, 6, -100), TEXT("Darkroom test: a frame for the bench."), TEXT("SARO"), Id);
		Test.ShotId = Id;
		const FS47AlbumShot* S = Frame();
		TestLine(bShot && S && S->LabStage == 0, FString::Printf(TEXT("a frame exposed and waiting at the wet bench as film (%s, stage %d)"), *Id, S ? S->LabStage : -9));
		if (!S) { TestFinish(TEXT("no frame")); return; }
		const FS47Interactable* Bench = M->Inter->Get(TEXT("wetBench"));
		if (!Bench || !Bench->Object) { TestLine(false, TEXT("the wet bench is an interactable")); TestFinish(TEXT("no bench")); return; }
		const FVector P = Bench->Object.WorldPosition();
		M->Player->Place(P.X, P.Z + 1, 0);
		M->Web->SetDoorOpen(TEXT("lab"), false, true);
		if (F.Darkroom) F.Darkroom->SetSafelight(true, true);
		Go(2, .8); return;
	}
	case 2:
	{
		M->UI->Close(true);
		Test.ClockWas = F.Clock();
		const FString Label = M->Inter->LabelOf(TEXT("wetBench"));
		const bool bPressed = M->PhotoLab && M->PhotoLab->DevBenchPress();
		const FS47AlbumShot* S = Frame();
		const double Spent = (F.Clock() - Test.ClockWas) / 60.;
		const double Want = FS47Darkroom::LifeOn() ? FS47Darkroom::OnePressMinutes(0) : 0.;
		TestLine(bPressed && S && S->LabStage == 3, FString::Printf(TEXT("one press at the bench ('%s') takes the film to a developed print (stage %d)"), *Label, S ? S->LabStage : -9));
		TestLine(FMath::Abs(Spent - Want) < .6, FString::Printf(TEXT("the press took %.1f minutes of the night (the three steps' %.0f)"), Spent, Want));
		TestLine(M->UI->Modal(), TEXT("the developed print is shown at the bench"));
		Go(3, 1.4); return;
	}
	case 3:
		M->UI->ClearToasts(); TestShot(TEXT("01-bench-one-press")); Go(4, .6); return;
	case 4:
	{
		M->UI->Close(true);
		// Before the enlarger, a metre out into the room, looking at it.
		M->Player->Place(MachineAt.X - .2, MachineAt.Z + 1.1, 0);
		const FVector EyeAt(M->Player->Pos.X, M->Player->FloorY + M->Player->Eye, M->Player->Pos.Z), D = MachineAt - EyeAt;
		M->Player->Yaw = FMath::Atan2(-D.X, -D.Z); M->Player->Pitch = FMath::Clamp(FMath::Atan2(D.Y, FVector2D(D.X, D.Z).Size()), -1.2, 1.2);
		Go(5, .6); return;
	}
	case 5:
	{
		const FString Picked = M->Inter->Pick(M->Player->EyeUE(), M->Player->ForwardUE());
		TestLine(Picked == MachineId, FString::Printf(TEXT("the eye finds the enlarger beside the bench ('%s', label '%s')"), *Picked, *M->Inter->LabelOf(MachineId)));
		FS47Interactable* It = M->Inter->Get(MachineId);
		if (It && It->Use) It->Use();
		TestLine(M->UI->Modal(), TEXT("E on the enlarger opens it"));
		Test.ClockWas = F.Clock(); Test.CashWas = F.Budget();
		DevSet(4, 2);
		Test.Made = DevMake(Test.ShotId, 4, 2);
		const FS47AlbumShot* Big = Album.Shots().FindByPredicate([this](const FS47AlbumShot& S) { return S.Id == Test.Made; });
		const double Spent = (F.Clock() - Test.ClockWas) / 60.;
		TestLine(!Test.Made.IsEmpty() && Big && Big->Enlarged == Test.ShotId && Big->IsDeveloped() && !Big->Url.IsEmpty(), FString::Printf(TEXT("a print of the middle at 2x is in the album beside the first (%s)"), *Test.Made));
		TestLine(F.Budget() == Test.CashWas - PaperCost && FMath::Abs(Spent - (FS47Darkroom::LifeOn() ? EnlargeMinutes : 0.)) < .6, FString::Printf(TEXT("it cost $%d of paper and %.1f minutes"), Test.CashWas - F.Budget(), Spent));
		const FString Saved = S47J::Write(Album.SaveData(), false);
		TestLine(Saved.Contains(TEXT("\"enlarged\"")) && Saved.Contains(Test.Made), TEXT("the enlarged print is in the album's save"));
		Open(Test.ShotId);
		Go(6, 1.4); return;
	}
	case 6:
		M->UI->ClearToasts(); TestShot(TEXT("02-enlarger-easel")); Go(7, .6); return;
	case 7:
		if (!Test.Made.IsEmpty()) Open(Test.Made);
		Go(8, 1.4); return;
	case 8:
		M->UI->ClearToasts(); TestShot(TEXT("03-enlarged-print")); Go(9, 1.); return;
	default:
		M->UI->Close(true);
		TestFinish(Test.bOk ? TEXT("one bench press and one enlargement") : TEXT("a check failed"));
		return;
	}
}

// ---------- tests ----------

bool FS47Enlarger::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&Lines, &bOk](bool bPass, const TCHAR* What)
	{
		Lines.Add(FString::Printf(TEXT("S47: %s enlarger: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), What));
		bOk &= bPass;
	};
	Check(PartCentre(0).Equals(FVector2D(1 / 6.0, 1 / 6.0), 1e-9) && PartCentre(4).Equals(FVector2D(.5, .5), 1e-9) && PartCentre(8).Equals(FVector2D(5 / 6.0, 5 / 6.0), 1e-9)
		&& PartWords(2) == TEXT("the upper right"), TEXT("nine parts of the frame, by their middles and their words"));
	// A dark 64 by 40 negative with one bright speck two pixels across, in the upper right: the print (its average, 32 by 20) keeps
	// a quarter of it; the enlargement of the upper right at 2x from the negative shows it as bright as it was, eight pixels across.
	const int32 NW = 64, NH = 40;
	TArray<FColor> Neg; Neg.Init(FColor(10, 10, 12, 255), NW * NH);
	for (int32 Y = 6; Y < 8; ++Y) for (int32 X = 53; X < 55; ++X) Neg[Y * NW + X] = FColor(240, 240, 240, 255);
	TArray<FColor> Print; Print.SetNumUninitialized(32 * 20);
	for (int32 Y = 0; Y < 20; ++Y) for (int32 X = 0; X < 32; ++X)
	{
		int32 Sum = 0;
		for (int32 Dy = 0; Dy < 2; ++Dy) for (int32 Dx = 0; Dx < 2; ++Dx) Sum += Neg[(Y * 2 + Dy) * NW + X * 2 + Dx].R;
		Print[Y * 32 + X] = FColor(uint8(Sum / 4), uint8(Sum / 4), uint8(Sum / 4), 255);
	}
	uint8 PrintPeak = 0; for (const FColor& Px : Print) PrintPeak = FMath::Max(PrintPeak, Px.R);
	TArray<FColor> Big;
	const FVector2D At = PartCentre(2);
	Crop(Neg, NW, NH, At.X, At.Y, .5, 128, 80, Big);
	uint8 BigPeak = 0; int32 Lit = 0;
	for (const FColor& Px : Big) { BigPeak = FMath::Max(BigPeak, Px.R); Lit += Px.R > 120 ? 1 : 0; }
	Check(PrintPeak < 140 && BigPeak > 200 && Lit >= 12, TEXT("what the print is too small to show, the negative shows enlarged"));
	TArray<FColor> Rim;
	Crop(Neg, NW, NH, 0, 0, .25, 16, 10, Rim);
	Check(Rim.Num() == 160, TEXT("a part at the frame's edge stays inside the frame"));
	// DARKROOM-BENCH-20261122: the machine is the enlarger by default, its print a sheet of paper and a little of the night
	Check(MachineOn() && FS47Darkroom::OnePressOn() && EnlargeMinutes > 0 && EnlargeMinutes < FS47Darkroom::OnePressMinutes(0) && S47EnlargerLocal::PaperCost == 1,
		TEXT("the bench is one press and the machine beside it the enlarger (on by default); an enlargement costs $1 of paper and less time than developing"));
	{
		const FVector Half = S47EnlargerLocal::MachineSize * .5, Box = S47EnlargerLocal::MachineAt;
		// SM_PhotoLab_EnlargerDetail's centre (UE cm 1700, -540.6, 144.2) in metres (x, height, z) is inside the use box
		const FVector Mesh(17.0, 1.442, -5.406);
		Check(FMath::Abs(Mesh.X - Box.X) <= Half.X && FMath::Abs(Mesh.Y - Box.Y) <= Half.Y && FMath::Abs(Mesh.Z - Box.Z) <= Half.Z, TEXT("the enlarger's use box holds the enlarger beside the wet bench"));
	}
	return bOk;
}
