#include "S47TownSitesInternal.h"

double FS47TownSites::Ground(double RoadX, double RoadZ, bool bWithFloor) const
{
	// The walker's own floor where the player is on the road's land; otherwise the land's shape, as FS47Places seats its props.
	if (bWithFloor && M && M->Player && M->Player->Floor && M->Web && (M->Web->Area() == TEXT("road") || M->Web->Area() == TEXT("diner")))
	{
		const FVector Road = S47Legs::ORIGINS(TEXT("road"));
		const double F = M->Player->Floor(Road.X + RoadX, Road.Z + RoadZ);
		if (FMath::IsFinite(F)) return F;
	}
	return S47Legs::ORIGINS(TEXT("road")).Y + S47RoadTerrain::SurfaceY(RoadX, RoadZ);
}

bool FS47TownSites::Build()
{
	using namespace S47TownSitesLocal;
	using namespace S47TownSites;
	if (bBuilt) return true;
	if (!M || !IsValid(M->Web.Get())) return false;
	AS47Web* W = M->Web.Get();
	const int32 Root = W->Handle(TEXT("world.legs.road.area.group"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, CubePath);
	UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, CylPath);
	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, SpherePath);   // the festoon bulbs (the cube where it is missing)
	UMaterialInterface* Lit = LoadObject<UMaterialInterface>(nullptr, LitPath);
	if (Root < 0 || !Cube || !Cyl || !Lit) return false;
	TMap<uint32, UMaterialInstanceDynamic*> Mats;
	const auto Mat = [&](uint32 Hex)
	{
		if (UMaterialInstanceDynamic** Had = Mats.Find(Hex)) return *Had;
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Lit, W);
		D->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(Hex)); D->SetScalarParameterValue(TEXT("Roughness"), .9f); D->SetScalarParameterValue(TEXT("NativeLighting"), 1);
		return Mats.Add(Hex, D);
	};
	// TRAILERS-STRINGLIGHTS-20261122: the festoon bulbs' two looks: dull glass (the lit opaque one) and, lit, the web's unlit additive two-sided
	// material in 2700 K (0xffc27a, a little over 1 so the bloom takes it); where that material is missing the lit one in a bright cream.
	{
		UMaterialInterface* AddBase = LoadObject<UMaterialInterface>(nullptr, AddPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		UMaterialInstanceDynamic* On = AddBase ? UMaterialInstanceDynamic::Create(AddBase, W) : nullptr;
		if (On)
		{
			On->SetVectorParameterValue(TEXT("Color"), S47Three::Hex(0xffc27a) * 2.4f);
			On->SetScalarParameterValue(TEXT("UseMap"), 0.f); On->SetScalarParameterValue(TEXT("UseInstanceColor"), 0.f);
		}
		BulbOff.Reset(Mat(0x8c8678)); BulbOn.Reset(On ? static_cast<UMaterialInterface*>(On) : Mat(0xffe2b0)); BulbLit = -1;
	}
	// TRAILERPARK-TEXTURES-20261122: the parts with a material set get it when they are seated (Seat, below), over the flat colour given here
	bTrailerTex = true;
	// CHURCH: the lot gravel S47Lived lays in front of Caliche's buildings, for a path on the land
	const TCHAR* const GravelPath = TEXT("/Game/Lived/Town/Materials/M_Lived_LotGravel");
	UMaterialInterface* GravelDecal = FPackageName::DoesPackageExist(GravelPath) ? LoadObject<UMaterialInterface>(nullptr, *(FString(GravelPath) + TEXT(".M_Lived_LotGravel"))) : nullptr;
	UStaticMeshComponent* Hall = W->TownLevel ? W->TownLevel->ClaimGrange(W) : nullptr;
	if (W->TownLevel) W->TownLevel->PlaceSchool(false, W);
 int32 Models = 0;
	S47TownSitesLocal::ModelsUpSet.Reset();
	DressedGroups.Reset();
	for (const FSite& S : Sites(Scene.Get()))
	{
		// CHURCH: a landmark's own yard is kept bare of plants as the land lies (no pad)
		if (S.bLandmark && S.Yards.Num() && S47TownSitesLocal::Square(S.Yaw))
		{
			TArray<S47GroundEdits::FRect> Bare;
			for (const FSite::FWall& Y : S.Yards) { const FBox2D B = ModelRect(S, Y); S47GroundEdits::FRect O; O.X = B.GetCenter().X; O.Z = B.GetCenter().Y; O.HalfX = B.GetExtent().X + .5; O.HalfZ = B.GetExtent().Y + .5; Bare.Add(O); }
			S47GroundEdits::SetBare(S.Id, Bare);
		}
		// SCHOOL-PLAYGROUND: the bought pieces that are here, each on the land where the file says; the boxes they stand in for go unseen.
		if (!S.DressFile.IsEmpty())
		{
			FString Error;
			TArray<FSite::FDress> Dress;
			if (!ReadDress(S.DressFile, Dress, &Error)) UE_LOG(LogS47TownSites, Warning, TEXT("S47: temp sites: %s: %s"), *S.Id, *Error);
			TArray<FString> Missing;
			int32 Up = 0;
			for (int32 I = 0; I < Dress.Num(); ++I)
			{
				const FSite::FDress& D = Dress[I];
				UStaticMesh* Mesh = FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(D.Asset)) ? LoadObject<UStaticMesh>(nullptr, *D.Asset) : nullptr;
				// (CHURCH: a piece with a box stands as that box while its asset is not here)
				const bool bBox = !Mesh && D.BoxH > 0;
				if (!Mesh) { Missing.Add(D.Id); if (!bBox) continue; Mesh = Cube; }
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("S47SiteDress_%s_%s"), *S.Id, *D.Id));
				C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent());
				C->SetStaticMesh(Mesh); C->SetCastShadow(true);
				if (bBox) C->SetMaterial(0, Mat(0x8f8d86));
				C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
				C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
				C->RegisterComponent();
				FBuiltPart B; B.Site = S.Id; B.Dress = I; B.Comp = C; Parts.Add(B);
				if (bBox) continue;
				if (!D.Replaces.IsEmpty()) DressedGroups.Add(S.Id + TEXT(":") + D.Replaces);
				++Up;
			}
			S47TownSitesLocal::DressOf.Add(S.Id, Dress);
			if (Missing.Num()) UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: %s: %d of %d Cosmos pieces not here (Tools/cosmosplayground), the boxes stand for them: %s"), *S.Id, Missing.Num(), Dress.Num(), *FString::Join(Missing, TEXT(", ")));
			if (Up) UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: %s: %d Cosmos pieces stand on the site, in place of %d groups of boxes"), *S.Id, Up, DressedGroups.Num());
		}
		// The site's real model, when its asset is there (SCHOOL-V2 stage 2); the stand-in boxes and their words go unseen then.
		const FName Key = FS47TownLevel::RemodelKey(S.Id, TEXT("Model"));
		UStaticMeshComponent* Baked = nullptr;
		if (W->TownLevel && !S.Model.IsEmpty())
		{
			const FVector Road = S47Legs::ORIGINS(TEXT("road"));
			const FVector2D At = ToRoad(S, S.ModelX, S.ModelZ);
			const FTransform WalkPlan(FRotator(0, S.Yaw + S.ModelYaw, 0), S47Three::ToUE(FVector(Road.X + At.X, 0, Road.Z + At.Y)));
			Baked = S.Id == TEXT("grange") && Hall ? Hall : W->TownLevel->Claim(Key, &WalkPlan);
		}
		UStaticMesh* Model = nullptr;
		if (Baked) Model = Baked->GetStaticMesh();
		else if (!S.Model.IsEmpty()) Model = LoadObject<UStaticMesh>(nullptr, *S.Model);
		if (!S.Model.IsEmpty() && !Model)
		{
			UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: %s has no model at %s (Tools/freemodels/import_free.sh): its boxes stand"), *S.Id, *S.Model);
			// GRANGE-SITE-20261123: what was made to stand beside the model (Group "model") goes unseen with it, and out of the walk
			DressedGroups.Add(S.Id + TEXT(":model"));
		}
		if (Model)
		{
			UStaticMeshComponent* C = Baked;
			if (!C)
			{
				C = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("S47Site_%s_Model"), *S.Id));
				C->ComponentTags.AddUnique(Key);
				C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent());
				C->SetStaticMesh(Model); C->SetCastShadow(true);
			}
			else UE_LOG(LogS47TownSites, Display, TEXT("S47 Town: bound %s at %s"), *Key.ToString(), *C->GetComponentLocation().ToString());
			// As the boxes: sight, camera and use rays stop at its walls (complex collision from the import); the walker and the truck are
			// still held by the stand-in boxes' footprints until the walls get colliders of their own (stage 3).
			C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
			C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
			if (!Baked) C->RegisterComponent();
			FBuiltPart B; B.Site = S.Id; B.bModel = true; B.Comp = C; Parts.Add(B);
			++Models;
			if (S47TownSitesLocal::Square(S.Yaw)) S47TownSitesLocal::ModelsUpSet.Add(S.Id);
			if (S.PadX1 > S.PadX0)
				for (int32 Side = -FMath::Max(1, S.PadTops.Num()); Side < 4; ++Side)
				{
					// (the top's pieces first, then the four banks)
					UStaticMeshComponent* PC = NewObject<UStaticMeshComponent>(W, *FString::Printf(TEXT("S47Site_%s_Pad%d"), *S.Id, Side + 100));
					PC->SetMobility(EComponentMobility::Movable); PC->SetupAttachment(W->GetRootComponent());
					PC->SetStaticMesh(Cube); PC->SetMaterial(0, Mat(S.PadColour)); PC->SetCastShadow(true);
					PC->SetCollisionEnabled(ECollisionEnabled::QueryOnly); PC->SetCollisionResponseToAllChannels(ECR_Ignore);
					PC->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); PC->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
					PC->RegisterComponent();
					FBuiltPart PB; PB.Site = S.Id; PB.PadSide = FMath::Max(Side, -1); PB.PadPiece = Side < 0 ? -Side - 1 : 0; PB.Comp = PC; Parts.Add(PB);
				}
			const FBox MB = Model->GetBoundingBox();
			UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: %s stands as its model (bounds x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f cm; %d walls, %d floors, %d lights)"), *S.Id, MB.Min.X, MB.Max.X, MB.Min.Y, MB.Max.Y, MB.Min.Z, MB.Max.Z, S.Walls.Num(), S.Floors.Num(), S.Lights.Num());
		}
		int32 BoundaryCount = 0, BoundCount = 0;
		const bool bSchool = S.Id == TEXT("school");
		const bool bAuditBoundary = FParse::Param(FCommandLine::Get(), bSchool ? TEXT("S47SchoolFixedAudit") : TEXT("S47CemeteryAudit"));
		int32 Shells = 0;
		for (int32 I = 0; I < S.Parts.Num(); ++I)
		{
			const FPart& P = S.Parts[I];
			const FString Name = FString::Printf(TEXT("S47TempSite_%s_%d"), *S.Id, I);
			if (P.bGround && GravelDecal)
			{
				UDecalComponent* D = NewObject<UDecalComponent>(W, *Name);
				D->SetupAttachment(W->GetRootComponent()); D->SetDecalMaterial(GravelDecal); D->SetFadeScreenSize(0.f); D->SortOrder = -1;
				D->RegisterComponent();
				S47Fab1123::DressLot(W, D);   // (FAB-1123, s47.look.Fab1123: the gravel road scan under the old outline)
				FBuiltPart B; B.Site = S.Id; B.Part = I; B.Comp = D; Parts.Add(B);
				continue;
			}
			// Only fixed parts. Moving gate leaves and the scenario swing have their own builders.
			const TCHAR* Yard = bSchool ? SchoolYardGroup(P, I) : nullptr;
			const bool bPerimeter = S.Id == TEXT("cemetery")
				&& (P.Group == TEXT("cemetery_wall") || P.Group == TEXT("cemetery_gate") || P.Group == TEXT("cemetery_fence"));
			if ((Yard || bPerimeter) && !P.bGround && !P.bBulb && P.Use.IsEmpty() && P.Shell.IsEmpty()
				&& !P.bShellOnly && P.Tex == ETrailerTex::None && !(Model && !P.bKeep)
				&& !DressedGroups.Contains(S.Id + TEXT(":") + P.Group))
			{
				++BoundaryCount;
				const FName BoundaryKey = FS47TownLevel::RemodelKey(S.Id, Yard
					? FString::Printf(TEXT("Yard_%s_%03d"), Yard, I) : FString::Printf(TEXT("%s_%03d"), *P.Group.Mid(9), I));
				const FVector Road = S47Legs::ORIGINS(TEXT("road"));
				const FVector2D At = ToRoad(S, P.X, P.Z);
				const FTransform Plan(FRotator(P.Pitch, S.Yaw + P.Yaw, 0),
					S47Three::ToUE(FVector(Road.X + At.X, 0, Road.Z + At.Y)), FVector(P.W, P.D, 1));
				UStaticMeshComponent* Boundary = W->TownLevel ? W->TownLevel->Claim(BoundaryKey, &Plan,
					P.bRound ? Cyl : Cube, FS47TownLevel::EProp::Boundary) : nullptr;
				if (bAuditBoundary)
				{
					const FLinearColor RGB = S47Three::Hex(P.Colour);
					UE_LOG(LogS47TownSites, Display, TEXT("%s key=%s hex=%06x rgb=%.9f,%.9f,%.9f bound=%d"), Yard ? TEXT("S47_SCHOOL_FIXED") : TEXT("S47_CEMETERY"),
						*BoundaryKey.ToString(), uint32(P.Colour), RGB.R, RGB.G, RGB.B, Boundary != nullptr);
				}
				if (Boundary)
				{
					// The map owns the material instance. Leave any editor replacement intact.
					if (P.Cull > 0) Boundary->SetCachedMaxDrawDistance(P.Cull * 100.f);
					FBuiltPart B; B.Site = S.Id; B.Part = I; B.Comp = Boundary; Parts.Add(B);
					++BoundCount;
					continue;
				}
			}
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W, *Name);
			C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent());
			// TRIPO-1115: the part's own model when it is here (a single-wide on its lot), its panel in the box's colour
			UStaticMesh* Shell = P.Shell.IsEmpty() ? nullptr : S47Tripo1115::Load(*P.Shell);
			C->SetStaticMesh(Shell ? Shell : P.bBulb && Ball ? Ball : P.bRound ? Cyl : Cube); C->SetCastShadow(!P.bBulb);
			if (Shell && !P.bFoot) S47Tripo1115::TintPanel(C, P.Colour, W); else if (!Shell) C->SetMaterial(0, P.bBulb ? BulbOff.Get() : Mat(P.Colour));
			// The view, the camera's sight and a use ray stop at a wall; the walker and the truck are held by the colliders below.
			C->SetCollisionEnabled(ECollisionEnabled::QueryOnly); C->SetCollisionResponseToAllChannels(ECR_Ignore);
			C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
			if (P.Cull > 0) C->SetCachedMaxDrawDistance(P.Cull * 100.f);   // (CHURCH-CEMETERY: small lived detail only near)
			C->RegisterComponent();
			FBuiltPart B; B.Site = S.Id; B.Part = I; B.bByModel = (Model && !P.bKeep) || (!P.Group.IsEmpty() && DressedGroups.Contains(S.Id + TEXT(":") + P.Group)) || (P.bShellOnly && !Shell); B.bShell = Shell != nullptr; B.bBulb = P.bBulb; B.Comp = C; Parts.Add(B);
			if (Shell) ++Shells;
		}
		if (bSchool)
		{
			UE_LOG(LogS47TownSites, Display, TEXT("S47 school: %d/%d fixed yard parts bound"), BoundCount, BoundaryCount);
		}
		else if (BoundaryCount) UE_LOG(LogS47TownSites, Display, TEXT("S47 cemetery: %d/%d fixed perimeter parts bound"), BoundCount, BoundaryCount);
		if (Shells) UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: %s: %d boxes stand as their Tripo model (TRIPO-1115)"), *S.Id, Shells);
		for (int32 I = 0; I < S.Words.Num(); ++I)
		{
			const FWords& Wd = S.Words[I];
			UTextRenderComponent* T = NewObject<UTextRenderComponent>(W, *FString::Printf(TEXT("S47TempSite_%s_Words%d"), *S.Id, I));
			T->SetMobility(EComponentMobility::Movable); T->SetupAttachment(W->GetRootComponent());
			T->SetText(FText::FromString(Wd.Text)); T->SetWorldSize(float(Wd.Size * 100.0));
			T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
			// White on the dark board; near black on a grey wall.
			const bool bOnBoard = Wd.bLight || (S.Id == TEXT("trailers") && Wd.Size < .6);
			T->SetTextRenderColor(bOnBoard ? FColor(236, 232, 214) : FColor(32, 30, 28));
			T->SetCollisionEnabled(ECollisionEnabled::NoCollision); T->SetCastShadow(false);
			T->RegisterComponent();
			// (GRANGE-SITE-20261123: a model's own words, kept beside it, are unseen where its model will not load)
			FBuiltPart B; B.Site = S.Id; B.bWords = true; B.Words = I; B.bByModel = Model ? !Wd.bKeep : Wd.bKeep && !S.Model.IsEmpty(); B.Comp = T; Parts.Add(B);
		}
	}
	for (const FSite& S : Sites(Scene.Get())) Seat(S.Id, false);
	ShowAll(true);
	// Into the road's area, so that they come and go with it as the town does. A part with a use is what a look picks for it (N1110).
	UseNodes.Reset();
	for (const FBuiltPart& B : Parts)
	{
		UPrimitiveComponent* C = Cast<UPrimitiveComponent>(B.Comp.Get());
		if (!C) continue;
		const bool bBoundary = (B.Site == TEXT("cemetery") || B.Site == TEXT("school")) && B.Part >= 0 && C->GetOwner() != W;
		const FString PartName = bBoundary ? FString::Printf(TEXT("S47TempSite_%s_%d"), *B.Site, B.Part) : C->GetName();
		const int32 Node = W->AdoptNode(C, Root, B.bModel ? FString::Printf(TEXT("S47Site_%s_Model"), *B.Site) : PartName);
		const FSite* Owner = B.bWords || Node < 0 ? nullptr : Find(B.Site, Scene.Get());
		const FString Use = Owner && Owner->Parts.IsValidIndex(B.Part) ? Owner->Parts[B.Part].Use : FString();
		if (Use.IsEmpty()) continue;
		W->MarkUsable(Node, Use);
		if (!UseNodes.Contains(Use)) UseNodes.Add(Use, Node);
	}
	bBuilt = true;
	UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites built: %d sites, %d parts and boards, %d real models"), Sites(Scene.Get()).Num(), Parts.Num(), Models);
	return true;
}

void FS47TownSites::Seat(const FString& Site, bool bWithFloor)
{
	using namespace S47TownSites;
	const FSite* S = Find(Site, Scene.Get());
	if (!S) return;
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	// Each box sits as deep as its lowest corner and reaches its height over its highest one: no gap under it on a slope.
	TArray<double> Bottom, Top;
	const auto SampleParts = [&]()
	{
		Bottom.Reset(); Top.Reset();
		for (const FPart& P : S->Parts)
		{
			double Lo = TNumericLimits<double>::Max(), Hi = -TNumericLimits<double>::Max();
			for (const FVector2D& K : { FVector2D(0, 0), FVector2D(-1, -1), FVector2D(1, -1), FVector2D(1, 1), FVector2D(-1, 1) })
			{
				const FVector2D Q = S47TownSitesLocal::PartPoint(P, K.X, K.Y), At = ToRoad(*S, Q.X, Q.Y);
				const double G = Ground(At.X, At.Y, bWithFloor);
				Lo = FMath::Min(Lo, G); Hi = FMath::Max(Hi, G);
			}
			Bottom.Add(Lo); Top.Add(Hi);
		}
	};
	SampleParts();
	int32 Wanted = 0, Worn = 0;   // TRAILERPARK-TEXTURES-20261122: parts with a material set, and those wearing it
	// (the model first: it gives the land its pad, and what stands on the yard is seated on that)
	for (int32 Pass = 0; Pass < 2; ++Pass)
	for (const FBuiltPart& B : Parts)
	{
		if (B.Site != Site || (Pass == 0) != B.bModel) continue;
		USceneComponent* C = B.Comp.Get();
		if (!C) continue;
		if (B.bModel)
		{
			// The real model stands on the highest ground under its footprint (its floor 0.6 m over the yard at the front door, the
			// foundation showing more where the land falls away), its pivot ModelLift under that.
			const UStaticMeshComponent* SMC = Cast<UStaticMeshComponent>(C);
			const FBox Bounds = SMC && SMC->GetStaticMesh() ? SMC->GetStaticMesh()->GetBoundingBox() : FBox(FVector(-100), FVector(100));
			const double Yaw = FMath::DegreesToRadians(S->ModelYaw);
			double Hi = -TNumericLimits<double>::Max();
			for (const FVector2D& K : { FVector2D(0, 0), FVector2D(Bounds.Min.X, Bounds.Min.Y), FVector2D(Bounds.Max.X, Bounds.Min.Y), FVector2D(Bounds.Max.X, Bounds.Max.Y), FVector2D(Bounds.Min.X, Bounds.Max.Y) })
			{
				// a corner of the mesh (Unreal centimetres, x east, y south) turned by the model's own yaw, in the site's metres
				const double LX = (K.X * FMath::Cos(Yaw) - K.Y * FMath::Sin(Yaw)) * .01, LZ = (K.X * FMath::Sin(Yaw) + K.Y * FMath::Cos(Yaw)) * .01;
				const FVector2D At = ToRoad(*S, S->ModelX + LX, S->ModelZ + LZ);
				// (the land as it is without any site's pad: S47GroundEdits changes SurfaceY under this very model)
				Hi = FMath::Max(Hi, Road.Y + S47RoadTerrain::NaturalY(At.X, At.Y));
			}
			const FVector2D At = ToRoad(*S, S->ModelX, S->ModelZ);
			// The streamed actor owns its transform. Keep authored height through both seating passes.
			// Plan coordinates still define the XY footprints of walls and stairs.
			const FVector Pivot = S47Three::ToUE(FVector(Road.X + At.X, Hi - S->ModelLift, Road.Z + At.Y));
			const FRotator Facing(0, S->Yaw + S->ModelYaw, 0);
			if (C->GetOwner() == Scene.Get()) C->SetWorldLocationAndRotation(Pivot, Facing);
			else Hi = S47Three::ToThree(C->GetComponentLocation()).Y + S->ModelLift;
			// SCHOOL-V2 stage 3: the walker's floors inside, over the ground floor (Hi - ModelLift + ModelFloorUp), laid down again at
			// each seating; the exits' steps run down to the land at their far end.
			const double FloorY = Hi - S->ModelLift + S->ModelFloorUp;
			ModelFloorY.Add(S->Id, FloorY);
			// CALICHE-GROUND: the pad, the yards beside it and the cuts go to the land itself (S47GroundEdits: SurfaceY follows them while
			// the relief is on). bLand: the installed ground mesh holds them too, so the land draws the pad and its banks, not boxes.
			bool bLand = false;
			if (S->PadX1 > S->PadX0 && S47TownSitesLocal::Square(S->Yaw))
			{
				TArray<S47GroundEdits::FPad> Pads; TArray<S47GroundEdits::FCut> Cuts;
				S47TownSitesLocal::MakeSiteGround(*S, Hi - Road.Y - S->ModelLift, Pads, Cuts);
				S47GroundEdits::Set(S->Id, Pads, Cuts);
				S47FreeformTerrain::SitesChanged(M->Web.Get());
				bLand = S47GroundEdits::Baked(S->Id);
				// The newly moved yard needs the updated pad and bank even on the first seat.
				if (S->Id == TEXT("school") && bLand && S->Z != Find(S->Id)->Z) SampleParts();
			}
			if (S->PadX1 > S->PadX0)
			{
				// the pad's top level with the yard (Hi), 2 m thick; a bank on each side where the land is more than a step lower
				for (FBuiltPart& PB : Parts)
				{
					UStaticMeshComponent* PC = PB.Site == Site && PB.PadSide > -2 ? Cast<UStaticMeshComponent>(PB.Comp.Get()) : nullptr;
					if (!PC) continue;
					const double CX = (S->PadX0 + S->PadX1) * .5, CZ = (S->PadZ0 + S->PadZ1) * .5, WX = S->PadX1 - S->PadX0, WZ = S->PadZ1 - S->PadZ0;
					if (PB.PadSide < 0)
					{
						// (2 m thick: 5 where it is a ring, so its inner sides stand as the ground's wall behind the model's wells and areaway)
						const bool bRing = S->PadTops.IsValidIndex(PB.PadPiece);
						const FSite::FWall Piece = bRing ? S->PadTops[PB.PadPiece] : FSite::FWall{ S->PadX0, S->PadX1, S->PadZ0, S->PadZ1 };
						const double Deep = bRing ? 5.0 : 2.0, PWX = Piece.MaxX - Piece.MinX, PWZ = Piece.MaxZ - Piece.MinZ;
						const FVector2D PAt = ToRoad(*S, (Piece.MinX + Piece.MaxX) * .5, (Piece.MinZ + Piece.MaxZ) * .5);
						// (bLand: the land lies on it; it stays 3 cm under as the ground's wall behind the wells and the areaway)
						PC->SetWorldLocationAndRotation(S47Three::ToUE(FVector(Road.X + PAt.X, Hi - Deep * .5 - (bLand ? .06 : 0), Road.Z + PAt.Y)), FRotator(0, S->Yaw, 0));
						PC->SetWorldScale3D(FVector(PWX, PWZ, Deep)); // component already rotated
						PC->SetHiddenInGame(false);
						continue;
					}
					// the bank: outward along the side, from the pad's edge down to the land PadBank out (the land sampled there)
					const double OutX = PB.PadSide == 0 ? 1 : PB.PadSide == 1 ? -1 : 0, OutZ = PB.PadSide == 2 ? 1 : PB.PadSide == 3 ? -1 : 0;
					const double EdgeX = OutX > 0 ? S->PadX1 : OutX < 0 ? S->PadX0 : CX, EdgeZ = OutZ > 0 ? S->PadZ1 : OutZ < 0 ? S->PadZ0 : CZ;
					const double L = S->PadBank;
					const FVector2D Far = ToRoad(*S, EdgeX + OutX * L, EdgeZ + OutZ * L);
					const double Drop = Hi - Ground(Far.X, Far.Y, bWithFloor);
					if (Drop < .25 || bLand) { PC->SetHiddenInGame(true); PC->SetCollisionEnabled(ECollisionEnabled::NoCollision); continue; }
					PC->SetCollisionEnabled(ECollisionEnabled::QueryOnly); PC->SetHiddenInGame(false);
					const FVector2D Mid = ToRoad(*S, EdgeX + OutX * L * .5, EdgeZ + OutZ * L * .5);
					const FVector2D OutDir = S47TownSitesLocal::Turn(OutX, OutZ, S->Yaw);
					const FVector Along = S47Three::DirToUE(FVector(OutDir.X * L, -Drop, OutDir.Y * L)).GetSafeNormal();
					FVector Up = FVector::CrossProduct(FVector::CrossProduct(Along, FVector::UpVector), Along).GetSafeNormal();
					if (Up.Z < 0) Up = -Up;
					const FRotator Rot = FRotationMatrix::MakeFromXZ(Along, Up).Rotator();
					const double Len = FMath::Sqrt(L * L + Drop * Drop) + .4, Wide = OutX != 0 ? WZ + 2 * L : WX + 2 * L;
					PC->SetWorldLocationAndRotation(S47Three::ToUE(FVector(Road.X + Mid.X, Hi - Drop * .5 - .35, Road.Z + Mid.Y)), Rot);
					PC->SetWorldScale3D(FVector(Len, Wide, .7));
				}
			}
			const FString Tag = TEXT("site:") + S->Id;
			AS47Props::RemoveFloors(Tag);
			for (int32 FI = S->Floors.Num() - 1; FI >= 0; --FI)
			{
				const FSite::FFloorPad& F = S->Floors[FI];
				const FBox2D FB = ModelRect(*S, { F.MinX, F.MaxX, F.MinZ, F.MaxZ });
				// Transform the low and high endpoints before sampling terrain. A quarter
                // turn exchanges X and Z, and a reversed slope exchanges elevations.
                const bool bLocalZ = F.Axis == TEXT("z");
                const FVector2D A = ToRoad(*S, F.MinX, F.MinZ);
                const FVector2D B1 = ToRoad(*S, bLocalZ ? F.MinX : F.MaxX, bLocalZ ? F.MaxZ : F.MinZ);
                const bool bZ = FMath::Abs(B1.Y - A.Y) > FMath::Abs(B1.X - A.X);
                const bool bFlip = bZ ? B1.Y < A.Y : B1.X < A.X;
                double Y0 = F.Y0, Y1 = F.Y1;
                if (F.bToLand && bLand) continue;
                if (bFlip) Swap(Y0, Y1);
                if (F.bToLand)
                {
                    if (FMath::IsNaN(Y0)) Y0 = Ground(bZ ? FB.GetCenter().X : FB.Min.X, bZ ? FB.Min.Y : FB.GetCenter().Y, bWithFloor) - FloorY;
                    if (FMath::IsNaN(Y1)) Y1 = Ground(bZ ? FB.GetCenter().X : FB.Max.X, bZ ? FB.Max.Y : FB.GetCenter().Y, bWithFloor) - FloorY;
                }
				AS47Props::AddFloor(Road.X + FB.Min.X, Road.X + FB.Max.X, Road.Z + FB.Min.Y, Road.Z + FB.Max.Y, FloorY + Y0, FloorY + Y1, bZ ? TEXT("z") : TEXT("x"), true, Tag);
			}
			WallLevels(*S);
		}
		else if (B.PadSide > -2) {} // the pad and its banks: placed with the model above
		else if (B.Dress >= 0)
		{
			const TArray<FSite::FDress>* Dress = S47TownSitesLocal::DressOf.Find(Site);
			UStaticMeshComponent* DC = Cast<UStaticMeshComponent>(C);
			if (!Dress || !Dress->IsValidIndex(B.Dress) || !DC || !DC->GetStaticMesh()) continue;
			const FSite::FDress& D = (*Dress)[B.Dress];
			// the bottom centre of its turned and scaled bounds on the land at its place (the packs' pivots are not in the middle)
			const FRotator Rot(0, S->Yaw + D.Yaw, 0);
			// (a stand-in box: the engine's metre cube stretched to the piece's size)
			const FVector Size = DC->GetStaticMesh()->GetPathName() == S47TownSitesLocal::CubePath ? FVector(D.BoxW, D.BoxD, D.BoxH) : FVector(D.Scale);
			const FBox Bd = DC->GetStaticMesh()->GetBoundingBox().TransformBy(FTransform(Rot, FVector::ZeroVector, Size));
			const FVector2D At = ToRoad(*S, D.X, D.Z);
			DC->SetWorldTransform(FTransform(Rot, S47Three::ToUE(FVector(Road.X + At.X, Ground(At.X, At.Y, bWithFloor), Road.Z + At.Y)) - FVector(Bd.GetCenter().X, Bd.GetCenter().Y, Bd.Min.Z), Size));
		}
		else if (!B.bWords)
		{
			const FPart& P = S->Parts[B.Part];
			const FVector2D At = ToRoad(*S, P.X, P.Z);
			// Standing parts go into the ground to the lowest corner; a raised one (the tank, the board) hangs over the highest.
			if (UDecalComponent* D = Cast<UDecalComponent>(C))
			{
				// thrown straight down on the land: the decal's y is the land's z, its z the land's x (S47Lived's lots); every other piece turned round
				D->DecalSize = FVector(80.f, float(P.D * 50), float(P.W * 50));
				D->SetWorldLocationAndRotation(S47Three::ToUE(FVector(Road.X + At.X, (Bottom[B.Part] + Top[B.Part]) * .5, Road.Z + At.Y)), FRotator(-90.f, 0.f, S->Yaw + P.Yaw + (B.Part % 2 ? 180.f : 0.f)));
				continue;
			}
			if (B.bShell)
			{
				// TRIPO-1115: the model's base on the lowest ground under the box (its skirting into the ground where the land rises),
				// unscaled, turned with the site and by its own yaw
				// TRAILERS-LIVED-20261122: a prop (bFoot) stands by the middle of its bounds' foot, tipped and lifted (a roof cooler counts from
				// its lot's lowest ground, as the box did); a house (no bFoot, no Lift, no Pitch) is placed exactly as before.
				const FRotator ShellRot(P.Pitch, S->Yaw + P.Yaw + P.ShellYaw, 0);
				FVector Foot = FVector::ZeroVector;
				if (P.bFoot)
					if (const UStaticMeshComponent* SMC = Cast<UStaticMeshComponent>(C)) if (SMC->GetStaticMesh())
					{
						const FBox Bd = SMC->GetStaticMesh()->GetBoundingBox();
						FBox Tipped(ForceInit);
						for (int32 K = 0; K < 8; ++K) Tipped += ShellRot.RotateVector(FVector(K & 1 ? Bd.Max.X : Bd.Min.X, K & 2 ? Bd.Max.Y : Bd.Min.Y, K & 4 ? Bd.Max.Z : Bd.Min.Z) * P.ShellScale);
						Foot = FVector(Tipped.GetCenter().X, Tipped.GetCenter().Y, Tipped.Min.Z);
					}
				const double ShellBase = (P.LiftFrom >= 0 ? Bottom[P.LiftFrom] : Bottom[B.Part]) + (P.Lift > 0 ? P.Lift : 0.);
				C->SetWorldLocationAndRotation(S47Three::ToUE(FVector(Road.X + At.X, ShellBase, Road.Z + At.Y)) - Foot, ShellRot);
				C->SetWorldScale3D(P.ShellScale);
				continue;
			}
			const double LiftBase = P.LiftFrom >= 0 ? Bottom[P.LiftFrom] : Top[B.Part];   // a roof item shares the shell's reference, so it follows the roof on a slope
			const double Y0 = P.Lift > 0 ? LiftBase + P.Lift : Bottom[B.Part] - .3;
			const double Y1 = (P.Lift > 0 ? LiftBase + P.Lift : Top[B.Part]) + P.H;
			if ((B.Site == TEXT("cemetery") || B.Site == TEXT("school")) && C->GetOwner() != Scene.Get())
			{
				// Optional terrain fit on both seat passes. Remove the tag to author vertical placement.
				if (C->GetOwner()->ActorHasTag(TEXT("S47SiteAutoSeat")))
				{
					FVector Pos = C->GetComponentLocation(), Size = C->GetComponentScale();
					Pos.Z = S47Three::ToUE(FVector(Road.X + At.X, (Y0 + Y1) * .5, Road.Z + At.Y)).Z;
					Size.Z = Y1 - Y0;
					C->SetWorldLocation(Pos);
					C->SetWorldScale3D(Size);
				}
				continue;
			}
			C->SetWorldLocationAndRotation(S47Three::ToUE(FVector(Road.X + At.X, (Y0 + Y1) * .5, Road.Z + At.Y)), FRotator(P.Pitch, S->Yaw + P.Yaw, 0));
			C->SetWorldScale3D(FVector(P.W, P.D, Y1 - Y0));
			// TRAILERPARK-TEXTURES-20261122: its material set, tiled to the size it now stands at (into the ground and up a slope included)
			if (P.Tex != ETrailerTex::None && bTrailerTex)
			{
				++Wanted;
				if (UStaticMeshComponent* SC = Cast<UStaticMeshComponent>(C)) Worn += Wear(SC, P, FVector(P.W, P.D, Y1 - Y0)) ? 1 : 0;
			}
		}
		else
		{
			const FWords& Wd = S->Words[B.Words];
			const FVector2D At = ToRoad(*S, Wd.X, Wd.Z);
			// The ground under the words' own wall: the highest of the part they are on, so a sign on a slope still reads at its height.
			double G = Ground(At.X, At.Y, bWithFloor);
			for (int32 I = 0; I < S->Parts.Num(); ++I)
			{
				const FPart& P = S->Parts[I];
				const FVector2D InPart = S47TownSitesLocal::Turn(Wd.X - P.X, Wd.Z - P.Z, -P.Yaw);   // in the part's own turned frame
				if (FMath::Abs(InPart.X) <= P.W * .5 + .2 && FMath::Abs(InPart.Y) <= P.D * .5 + .2 && P.Lift <= 0 && !P.bGround) { G = Top[I]; break; }
			}
			// GRANGE-SITE-20261123: a standing model's own words within its footprint (the hall's painted gable board, its notice case) hang over
			// its ground floor, as the model's own parts do
			if (Wd.bKeep && !S->Model.IsEmpty() && Wd.X >= S->ModelFoot.MinX && Wd.X <= S->ModelFoot.MaxX && Wd.Z >= S->ModelFoot.MinZ && Wd.Z <= S->ModelFoot.MaxZ)
				if (const double* MF = ModelFloorY.Find(S->Id)) G = *MF;
			// TextRender faces its own +X: the compass bearing it faces, as Unreal yaw (east 0, south 90), turned with the site.
			C->SetWorldLocationAndRotation(S47Three::ToUE(FVector(Road.X + At.X, G + Wd.Up, Road.Z + At.Y)), FRotator(0, Wd.Facing - 90 + S->Yaw, 0));
		}
	}
	if (Wanted) UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: %s: %d of %d parts in Codex's material sets (TRAILERPARK-TEXTURES, %d tilings)%s"), *Site, Worn, Wanted, TexTiled.Num(),
		Worn < Wanted ? TEXT("; the rest keep their colours (their sets are not in this build: Tools/trailerpark_textures)") : TEXT(""));
	const bool bSchoolAudit = Site == TEXT("school") && FParse::Param(FCommandLine::Get(), TEXT("S47SchoolFixedAudit"));
	if (bWithFloor && (bSchoolAudit || (Site == TEXT("cemetery") && FParse::Param(FCommandLine::Get(), TEXT("S47CemeteryAudit")))))
	{
		auto* MPC = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Web/Base/MPC_Web.MPC_Web"));
		auto* Instance = MPC && Scene.IsValid() ? Scene->GetWorld()->GetParameterCollectionInstance(MPC) : nullptr;
		float Native = 0;
		if (!Instance || !Instance->GetScalarParameterValue(TEXT("NativeLighting"), Native) || Native != 1.f)
		{
			UE_LOG(LogS47TownSites, Error, TEXT("S47: %s missing native lighting on MPC_Web"), *Site);
		}
		else
		{
			UE_LOG(LogS47TownSites, Display, TEXT("S47: %s MPC_Web NativeLighting=1"), *Site);
		}
		for (const FBuiltPart& B : Parts)
		{
			if (B.Site != Site || !S->Parts.IsValidIndex(B.Part)) continue;
			const FString& Group = S->Parts[B.Part].Group;
			if (bSchoolAudit ? !S47TownSitesLocal::SchoolYardGroup(S->Parts[B.Part], B.Part)
				: (Group != TEXT("cemetery_wall") && Group != TEXT("cemetery_gate") && Group != TEXT("cemetery_fence"))) continue;
			const auto* Mesh = Cast<UStaticMeshComponent>(B.Comp.Get());
			if (!Mesh || !Mesh->IsRegistered()) continue;
			const bool bBlocks = Mesh->GetCollisionEnabled() == ECollisionEnabled::QueryOnly
				&& Mesh->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block
				&& Mesh->GetCollisionResponseToChannel(ECC_GameTraceChannel1) == ECR_Block;
			const FVector At = Mesh->GetComponentLocation();
			if (bSchoolAudit)
			{
				UE_LOG(LogS47TownSites, Display, TEXT("S47_SCHOOL_SEAT seat=%d z=%.6f height=%.6f query=%d x=%.6f y=%.6f"),
					B.Part, At.Z, Mesh->GetComponentScale().Z, bBlocks, At.X, At.Y);
			}
			else
			{
				UE_LOG(LogS47TownSites, Display, TEXT("S47_PERIMETER seat=%d z=%.6f height=%.6f query=%d"),
					B.Part, At.Z, Mesh->GetComponentScale().Z, bBlocks);
			}
		}
	}
	// CHURCH-CEMETERY-20261113: the gate's leaves and the lamp's head on the same ground as the site's parts (S47CemeteryV2; nothing with V2 off)
	if (Site == TEXT("cemetery")) S47CemeteryV2::Seat([this, bWithFloor](double RoadX, double RoadZ) { return Ground(RoadX, RoadZ, bWithFloor); });
	if (bWithFloor) SeatedSites.Add(Site);
}

// TRAILERPARK-TEXTURES-20261122: a set's instance, looked up once (a missing one is never asked for again).
UMaterialInterface* FS47TownSites::TrailerSet(S47TownSites::ETrailerTex Kind)
{
	const int32 K = int32(Kind);
	if (K <= 0 || K >= int32(UE_ARRAY_COUNT(TexSet)) || (TexMissing & (1u << K))) return nullptr;
	if (UMaterialInterface* Had = TexSet[K].Get()) return Had;
	const FString Path = S47TownSites::TrailerTexPath(Kind);
	UMaterialInterface* Set = Path.IsEmpty() ? nullptr : LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Set) { TexMissing |= 1u << K; return nullptr; }
	TexSet[K] = Set;
	return Set;
}

// A part's set over its flat colour, tiled to Size (metres, as Seat scales it): the set's own instance where that is one tile each way,
// else the dynamic instance of that set and tiling (to a sixteenth of a tile), made the first time a part of that size is seated and
// shared by every part of it. The web's lit master scales each map's UVs by its own rows (MapU/MapV, NormalU/V, RoughU/V, AOU/V).
bool FS47TownSites::Wear(UStaticMeshComponent* C, const S47TownSites::FPart& P, const FVector& Size)
{
	UMaterialInterface* Set = TrailerSet(P.Tex);
	AS47Web* W = M ? M->Web.Get() : nullptr;
	if (!Set || !C || !W) return false;
	const FVector2D Tiles = S47TownSites::TrailerTexTiles(P, Size);
	const int32 QU = FMath::Clamp(FMath::RoundToInt(Tiles.X * 16.), 1, 0xffff), QV = FMath::Clamp(FMath::RoundToInt(Tiles.Y * 16.), 1, 0xffff);
	UMaterialInterface* Use = Set;
	if (QU != 16 || QV != 16)
	{
		TWeakObjectPtr<UMaterialInterface>& Had = TexTiled.FindOrAdd((uint64(uint8(P.Tex)) << 32) | (uint64(QU) << 16) | uint64(QV));
		if (!Had.IsValid() || Had->GetOuter() != W)
		{
			UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Set, W);
			if (!D) return false;
			static const FName Rows[][2] = { { TEXT("MapU"), TEXT("MapV") }, { TEXT("NormalU"), TEXT("NormalV") }, { TEXT("RoughU"), TEXT("RoughV") }, { TEXT("AOU"), TEXT("AOV") } };
			const FLinearColor U(float(QU) / 16.f, 0.f, 0.f, 0.f), V(0.f, float(QV) / 16.f, 0.f, 0.f);
			for (const auto& Row : Rows) { D->SetVectorParameterValue(Row[0], U); D->SetVectorParameterValue(Row[1], V); }
			Had = D;
		}
		Use = Had.Get();
	}
	if (C->GetMaterial(0) != Use) C->SetMaterial(0, Use);
	return true;
}

void FS47TownSites::WallLevels(const S47TownSites::FSite& S)
{
	// The walls' floors as world heights, from where the model's ground floor stands now (set again at each seating).
	const double* FY = ModelFloorY.Find(S.Id);
	if (!M || !M->Web || !FY) return;
	const FString Head = FString::Printf(TEXT("temp:%s:wall:"), *S.Id);
	for (FS47Rect& R : M->Web->CollidersMutable(TEXT("road")))
	{
		if (!R.Id.StartsWith(Head)) continue;
		const int32 I = FCString::Atoi(*R.Id.Mid(Head.Len()));
		if (!S.Walls.IsValidIndex(I)) continue;
		R.MinY = S.Walls[I].Lo < -1e8 ? -1e9 : *FY + S.Walls[I].Lo;
		R.MaxY = S.Walls[I].Hi > 1e8 ? 1e9 : *FY + S.Walls[I].Hi;
	}
}

double FS47TownSites::GrangeFloorForAudit(bool bRequireVisible) const
{
	const double Missing = std::numeric_limits<double>::quiet_NaN();
	const FString Id = TEXT("grange");
	if (!bBuilt || !M || !Scene.IsValid() || Scene.Get() != M->Web.Get() || !S47TownSites::ModelsUp().Contains(Id)) return Missing;
	const auto* G = S47TownSites::Find(Id, Scene.Get());
	const double* Height = ModelFloorY.Find(Id);
	if (!G || G->Model.IsEmpty() || !Height) return Missing;
	const FVector O = S47Legs::ORIGINS(TEXT("road"));
	const FVector2D H = S47TownSites::ToRoad(*G, 1., 0.); // plan (1000,390)
	const double Floor = AS47Props::FloorAt(O.X + H.X, O.Z + H.Y, 1e9);
	if (!FMath::IsFinite(Floor) || !FMath::IsNearlyEqual(Floor, *Height, .01)) return Missing;
	const FVector2D At = S47TownSites::ToRoad(*G, G->ModelX, G->ModelZ);
	const FVector Expected = S47Three::ToUE(FVector(O.X + At.X, Floor - G->ModelFloorUp, O.Z + At.Y));
	for (const FBuiltPart& Part : Parts) if (Part.bModel && Part.Site == Id)
	{
		auto* C = Cast<UStaticMeshComponent>(Part.Comp.Get());
		if (!C || !C->IsRegistered() || !IsValid(C->GetOwner()) || C->GetWorld() != Scene->GetWorld()
			|| !C->GetStaticMesh() || C->GetStaticMesh()->GetPathName() != G->Model
			|| !C->GetComponentLocation().Equals(Expected, 1.)
			|| !C->GetComponentQuat().Equals(FRotator(0, G->Yaw + G->ModelYaw, 0).Quaternion(), 1.e-5)
			|| (bRequireVisible && (!C->IsVisible() || C->bHiddenInGame || C->GetOwner()->IsHidden()))) return Missing;
#if WITH_EDITOR && WITH_EDITORONLY_DATA
		// Opt-in only for the shifted, half-turned ED23 fixture. M4 calls this once for each of its 16 views.
		if (bRequireVisible && FParse::Param(FCommandLine::Get(), TEXT("S47GrangeTrace")))
		{
			auto* Web = Scene.Get();
			auto* Road = Cast<UStaticMeshComponent>(Web->BakedTerrainGroundForArea(TEXT("road")));
			const UStaticMesh* Mesh = IsValid(Road) ? Road->GetStaticMesh().Get() : nullptr;
			const bool bReady = Web->AreaName() == TEXT("diner") && Web->HasBakedTerrainRoads()
				&& Web->IsDetachedBakedTerrainNode(1242) && S47GroundEdits::Baked(Id)
				&& C->GetOwner()->ActorHasTag(TEXT("S47TownPart.grange.Model"))
				&& IsValid(Mesh) && Mesh->GetPathName() == S47FreeformTerrain::RoadMeshPath()
				&& IsValid(Mesh->ComplexCollisionMesh.Get())
				&& Mesh->ComplexCollisionMesh->GetPathName() == TEXT("/Game/FreeformTerrain/SM_FF_Ground_Road_Col.SM_FF_Ground_Road_Col")
				&& Road->IsRegistered() && Road->IsVisible() && !Road->bHiddenInGame
				&& IsValid(Road->GetOwner()) && !Road->GetOwner()->IsHidden() && Road->GetOwner()->ActorHasTag(TEXT("S47Scope.RoadOnly"));
			// Plan (1000,390). The floor is 105 cm above the foot, the pad is 28 cm above it.
			// The old and new pads agree in the middle. The north bank differs by 9.07 cm.
			const FVector Deck = S47Three::ToUE(FVector(O.X + H.X, Floor, O.Z + H.Y));
			const auto Trace = [Web](UPrimitiveComponent* Want, const FVector& Target, FHitResult& Hit)
			{
				const FVector Dz(0, 0, 18);
				return Web->GetWorld()->LineTraceSingleByChannel(Hit, Target + Dz, Target - Dz,
					ECC_Visibility, FCollisionQueryParams(SCENE_QUERY_STAT(S47GrangeTrace), true))
					&& !Hit.bStartPenetrating && Hit.GetComponent() == Want && Hit.ImpactNormal.Z > 0.
					&& FVector::Dist(Target, Hit.ImpactPoint) <= 1.;
			};
			FHitResult DeckHit, PadHit, BankHit;
			const bool bOk = bReady && Deck.Equals(FVector(796147., 227605., 1332.288), .1)
				&& Trace(C, Deck, DeckHit) && Trace(Road, Deck - FVector(0, 0, 77), PadHit)
				&& Trace(Road, FVector(796105., 226293., 1214.520), BankHit);
			UE_LOG(LogS47TownSites, Display, TEXT("S47 GrangeLive component=%s material0=%s visible=%d"),
				*C->GetPathName(), *GetPathNameSafe(C->GetMaterial(0)), int32(C->IsVisible() && !C->bHiddenInGame && !C->GetOwner()->IsHidden()));
			UE_LOG(LogS47TownSites, Display, TEXT("S47 GrangeTrace ok=%d ready=%d deck=%s floor=%s soil=%s bank=%s"),
				int32(bOk), int32(bReady), *Deck.ToString(), *DeckHit.ImpactPoint.ToString(),
				*PadHit.ImpactPoint.ToString(), *BankHit.ImpactPoint.ToString());
			if (!bOk) return Missing;
		}
#endif
		return Floor;
	}
	return Missing;
}

int32 FS47TownSites::ColliderCount() const
{
	if (!M || !M->Web) return 0;
	int32 N = 0;
	for (const FS47Rect& R : M->Web->CollidersMutable(TEXT("road"))) N += R.Id.StartsWith(TEXT("temp:")) && R.bEnabled ? 1 : 0;
	return N;
}

bool FS47TownSites::Seated(const FString& Id) const { return SeatedSites.Contains(Id); }
// PHOTO-LOOP-20261122 (S47PhotoLoop.h): the water tower's drawn parts, shown, for the photograph's frame test (FS47FreeformDirector::TagPhoto).
bool FS47TownSites::TowerPhotoBody(FBox& OutBox, TArray<const UPrimitiveComponent*>& OutParts) const
{
	OutBox = FBox(ForceInit); OutParts.Reset();
	if (!bBuilt) return false;
	const TArray<S47TownSites::FSite>& All = S47TownSites::Sites();
	for (const FBuiltPart& B : Parts)
	{
		if (B.bWords || B.Part < 0 || B.Site != TEXT("trailers")) continue;
		const S47TownSites::FSite* Site = All.FindByPredicate([&B](const S47TownSites::FSite& X) { return X.Id == B.Site; });
		if (!Site || !Site->Parts.IsValidIndex(B.Part) || !Site->Parts[B.Part].bTower) continue;
		const UPrimitiveComponent* C = Cast<UPrimitiveComponent>(B.Comp.Get());
		if (!IsValid(C) || !C->IsRegistered() || !C->IsVisible()) continue;
		OutBox += C->Bounds.GetBox(); OutParts.Add(C);
	}
	return OutParts.Num() > 0;
}

void FS47TownSites::CollectActiveWorldBoxes(const S47TownSites::FSite& S, TFunctionRef<void(const FBox2D&, const FString&)> Emit) const
{
	using namespace S47TownSites;
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	const bool bModel = ModelsUp().Contains(S.Id);
	if (const TArray<FSite::FDress>* Dress = S47TownSitesLocal::DressOf.Find(S.Id))
	{
		for (const FBuiltPart& B : Parts)
		{
			// a bought piece's walk/drive block from its bounds (Unreal x is the world's x, Unreal y its z), 5 cm in
			UPrimitiveComponent* DC = B.Site == S.Id && Dress->IsValidIndex(B.Dress) && (*Dress)[B.Dress].bCollide ? Cast<UPrimitiveComponent>(B.Comp.Get()) : nullptr;
			FBox2D Box;
			if (S47TownSitesLocal::DressBox(DC, Box))
				Emit(Box, FString::Printf(TEXT("temp:%s:dress:%s"), *S.Id, *(*Dress)[B.Dress].Id));
		}
	}
	for (int32 I = 0; I < S.Parts.Num(); ++I)
	{
		const FPart& P = S.Parts[I];
		if (!S47TownSitesLocal::PartActiveInCollision(S, P, bModel, DressedGroups)) continue;
		const UStaticMeshComponent* BuiltShell = nullptr;
		for (const FBuiltPart& BP : Parts)
			if (BP.Site == S.Id && BP.Part == I && BP.bShell && !BP.bByModel) { BuiltShell = Cast<UStaticMeshComponent>(BP.Comp.Get()); break; }
		TArray<FBox2D> RockStrips;
		int32 K = 0;
		if (BuiltShell && P.bFoot && S47TownSitesLocal::ShellRockStrips(BuiltShell, RockStrips))
		{
			for (const FBox2D& B : RockStrips) Emit(B, FString::Printf(TEXT("temp:%s:%d:%d"), *S.Id, I, K++));
			continue;
		}
		for (const FBox2D& B : Footprint(S, P))
		{
			const FBox2D WorldBox(FVector2D(Road.X + B.Min.X, Road.Z + B.Min.Y), FVector2D(Road.X + B.Max.X, Road.Z + B.Max.Y));
			Emit(WorldBox, FString::Printf(TEXT("temp:%s:%d:%d"), *S.Id, I, K++));
		}
	}
}

void FS47TownSites::ExpectedCollisionBoxes(TArray<FBox2D>& OutWalk, TArray<FBox2D>& OutDrive) const
{
	using namespace S47TownSites;
	OutWalk.Reset();
	OutDrive.Reset();
	if (!bBuilt) return;
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	const bool bTruckFoot = true;
	for (const FSite& S : Sites(Scene.Get()))
	{
		CollectActiveWorldBoxes(S, [&OutWalk, &OutDrive](const FBox2D& WorldBox, const FString&)
		{
			OutWalk.Add(WorldBox);
			OutDrive.Add(WorldBox);
		});
		if (!ModelsUp().Contains(S.Id)) continue;
		for (const FSite::FWall& Wl : S.Walls)
		{
			const FBox2D B = ModelRect(S, Wl);
			OutWalk.Add(FBox2D(FVector2D(Road.X + B.Min.X, Road.Z + B.Min.Y), FVector2D(Road.X + B.Max.X, Road.Z + B.Max.Y)));
		}
		TArray<FBox2D> ModelDrive;
		S47TownSitesLocal::AppendModelDriveRects(S, bTruckFoot, ModelDrive);
		for (const FBox2D& B : ModelDrive)
			OutDrive.Add(FBox2D(FVector2D(Road.X + B.Min.X, Road.Z + B.Min.Y), FVector2D(Road.X + B.Max.X, Road.Z + B.Max.Y)));
	}
}

void FS47TownSites::SetColliders(bool bOn)
{
	using namespace S47TownSites;
	if (!M || !M->Web) return;
	TArray<FS47Rect>& Walk = M->Web->CollidersMutable(TEXT("road"));
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	bool bHave = false;
	for (FS47Rect& R : Walk) if (R.Id.StartsWith(TEXT("temp:"))) { R.bEnabled = bOn; bHave = true; }
	if (bHave || !bOn) return;
	// The walker's list (the diner's area walks the road's): world terms, the road's land at x + 8000.
	for (const FSite& S : Sites(Scene.Get()))
	{
		const bool bModel = ModelsUp().Contains(S.Id);
		if (bModel)
		{
			// SCHOOL-V2 stage 3: the model's walls, the doors as gaps, in the stand-in boxes' place
			int32 KW = 0;
			for (const FSite::FWall& Wl : S.Walls)
			{
				const FBox2D B = ModelRect(S, Wl);
				FS47Rect R; R.MinX = Road.X + B.Min.X; R.MaxX = Road.X + B.Max.X; R.MinZ = Road.Z + B.Min.Y; R.MaxZ = Road.Z + B.Max.Y;
				R.Id = FString::Printf(TEXT("temp:%s:wall:%d"), *S.Id, KW++); R.bEnabled = true;
				Walk.Add(R);
			}
			WallLevels(S);
			if (S.Id == TEXT("school"))
			{
				// Evidence for the log: the walker's own lists at the school's key spots (the ground floor stands FloorUp over the yard at E1).
				const auto Free = [&Walk, &Road](const FVector2D& P) { for (const FS47Rect& R : Walk) if (R.bEnabled && Road.X + P.X >= R.MinX && Road.X + P.X <= R.MaxX && Road.Z + P.Y >= R.MinZ && Road.Z + P.Y <= R.MaxZ) return false; return true; };
				const double* FY = ModelFloorY.Find(S.Id);
				const auto Spot = [&](const TCHAR* Name, double Py, double Px, double RefOver)
				{
					const FVector2D At = ToRoad(S, S.ModelX + (Py - 1200) * .01, S.ModelZ + (Px - 1400) * .01);
					const double X = Road.X + At.X, Z = Road.Z + At.Y;
					const double F = FY ? AS47Props::FloorAt(X, Z, *FY + RefOver) : TNumericLimits<double>::Max();
					return FString::Printf(TEXT("%s %s floor %+.2f"), Name, Free(At) ? TEXT("free") : TEXT("WALLED"), FY ? F - *FY : 99.0);
				};
				UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: school inside: %s; %s; %s; %s; %s; %s; %s; wall test %s"),
					*Spot(TEXT("E1"), 0, 1400, 0), *Spot(TEXT("corridor"), 900, 1400, 0), *Spot(TEXT("K3"), 1100, 1200, 0), *Spot(TEXT("class1"), 1200, 600, 0),
					*Spot(TEXT("S1 mid-flight"), 2080, 1275, 0), *Spot(TEXT("S1 landing"), 2300, 1400, -1.7), *Spot(TEXT("basement corridor"), 1500, 1400, -3.4),
					Free(ToRoad(S, S.ModelX + (900 - 1200) * .01, S.ModelZ + (1200 - 1400) * .01)) ? TEXT("FAILED (the corridor wall is not there)") : TEXT("ok"));
			}
			if (S.Id == TEXT("grange"))
			{
				// GRANGE-SITE-20261123: the same evidence at the Grange hall's ways in and through (plan cm, S47GrangePlan.h): each spot free for feet
				// at its floor (the walls of that level only) and the walker's floor there, over the hall floor; and its north wall where it is.
				const double* FY = ModelFloorY.Find(S.Id);
				const auto Spot = [&](const TCHAR* Name, double Px, double Py, double Feet)
				{
					const FVector2D At = ToRoad(S, S47GrangePlan::SiteXZ(Px, Py).X, S47GrangePlan::SiteXZ(Px, Py).Y);
					const double X = Road.X + At.X, Z = Road.Z + At.Y, Y = FY ? *FY + Feet : 0;
					bool bFree = true;
					for (const FS47Rect& R : Walk) if (R.bEnabled && X >= R.MinX && X <= R.MaxX && Z >= R.MinZ && Z <= R.MaxZ && Y >= R.MinY && Y <= R.MaxY) bFree = false;
					const double F = FY ? AS47Props::FloorAt(X, Z, Y) : TNumericLimits<double>::Max();
					return FString::Printf(TEXT("%s %s floor %+.2f"), Name, bFree ? TEXT("free") : TEXT("WALLED"), FY ? F - *FY : 99.0);
				};
				UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: grange inside: %s; %s; %s; %s; %s; %s; %s; %s; %s; %s; north wall %s"),
					*Spot(TEXT("E1"), 2100, 390, 0), *Spot(TEXT("K1"), 1860, 390, 0), *Spot(TEXT("hall"), 1000, 390, 0), *Spot(TEXT("S1 mid"), 470, 180, .45),
					*Spot(TEXT("stage"), 200, 390, .9), *Spot(TEXT("D5"), 90, 0, .9), *Spot(TEXT("kitchen"), 450, -180, 0), *Spot(TEXT("E2"), 420, -360, 0),
					*Spot(TEXT("E3"), 0, 390, .9), *Spot(TEXT("E4"), 1350, 780, 0),
					Spot(TEXT("x"), 880, 770, 0).Contains(TEXT("WALLED")) ? TEXT("ok") : TEXT("FAILED (not there)"));
			}
		}
		CollectActiveWorldBoxes(S, [&Walk](const FBox2D& WorldBox, const FString& Id)
		{
			FS47Rect R; R.MinX = WorldBox.Min.X; R.MaxX = WorldBox.Max.X; R.MinZ = WorldBox.Min.Y; R.MaxZ = WorldBox.Max.Y;
			R.Id = Id; R.bEnabled = true;
			Walk.Add(R);
		});
	}
}

void FS47TownSites::SetDrive(bool bOn)
{
	using namespace S47TownSites;
	if (!M || !M->World) return;
	IS47DriveArea* Area = M->World->LegArea(TEXT("road"));
	if (!Area) return;
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	if (Obstacles.IsEmpty())
	{
		const bool bTruckFoot = true;
		for (const FSite& S : Sites(Scene.Get()))
		{
			CollectActiveWorldBoxes(S, [this](const FBox2D& WorldBox, const FString&)
			{
				Obstacles.Add(FS47Obstacle::Box(WorldBox.Min.X, WorldBox.Max.X, WorldBox.Min.Y, WorldBox.Max.Y));
			});
			if (!ModelsUp().Contains(S.Id)) continue;
			TArray<FBox2D> ModelDrive;
			S47TownSitesLocal::AppendModelDriveRects(S, bTruckFoot, ModelDrive);
			for (const FBox2D& B : ModelDrive)
				Obstacles.Add(FS47Obstacle::Box(Road.X + B.Min.X, Road.X + B.Max.X, Road.Z + B.Min.Y, Road.Z + B.Max.Y));
		}
	}
	// Others keep places in the list by index (the farm's controlled spans): never removed, only sent far off and brought back.
	constexpr double Away = 1000000;
	for (const FS47Obstacle& Mine : Obstacles)
	{
		FS47Obstacle* Found = Area->Obstacles.FindByPredicate([&Mine](const FS47Obstacle& O)
		{
			return !O.bCircle && FMath::IsNearlyEqual(O.MinZ, Mine.MinZ, 1e-6) && FMath::IsNearlyEqual(O.MaxZ, Mine.MaxZ, 1e-6) &&
				(FMath::IsNearlyEqual(O.MinX, Mine.MinX, 1e-6) || FMath::IsNearlyEqual(O.MinX, Mine.MinX + Away, 1e-6));
		});
		if (Found) { Found->MinX = Mine.MinX + (bOn ? 0 : Away); Found->MaxX = Mine.MaxX + (bOn ? 0 : Away); }
		else if (bOn) Area->Obstacles.Add(Mine);
	}
	bDriveAdded = bOn;
}

void FS47TownSites::HidePlants(bool bHide)
{
	if (!bHide)
	{
		S47TownPlantMask::Restore(Scene.Get());
		TSet<UInstancedStaticMeshComponent*> Touched;
		for (const FHidden& H : Hidden) if (UInstancedStaticMeshComponent* C = H.Comp.Get()) { C->UpdateInstanceTransform(H.Index, H.Was, true, false, true); Touched.Add(C); }
		for (UInstancedStaticMeshComponent* C : Touched) { C->MarkRenderStateDirty(); if (auto* H = Cast<UHierarchicalInstancedStaticMeshComponent>(C)) H->BuildTreeIfOutdated(false, true); }
		Hidden.Reset();
		return;
	}
	if (!Hidden.IsEmpty() || !M || !M->Web) return;
	// Caliche's desert plants and the route's (S47CalicheNature, S47RouteNature) where a box stands, a metre round it: a juniper
	// would otherwise stand up through a trailer's roof. Shrunk to nothing, never removed, so that every count they keep is as it was.
	TArray<FBox2D> Under;
	for (const FBox2D& B : S47TownSites::SolidFootprints(Scene.Get())) Under.Add(B.ExpandBy(1.0));
	for (const FBox2D& B : S47GroundEdits::ClearBoxes()) Under.Add(B.ExpandBy(.5)); // CALICHE-GROUND: pads, banks and cuts
	// (N1110: and the Breather's landing and surround, inside its fence.)
	for (const S47TownSites::FSite& S : S47TownSites::Sites(Scene.Get())) if (S.bLandmark)
	{
		for (const S47TownSites::FPart& P : S.Parts) if (!P.bSolid && P.Lift <= 0) for (const FBox2D& B : S47TownSites::Footprint(S, P)) Under.Add(B.ExpandBy(.5));
		for (const S47TownSites::FSite::FWall& Y : S.Yards) Under.Add(S47TownSites::ModelRect(S, Y).ExpandBy(.5)); // CHURCH: no shrub among the graves
	}
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	TArray<UInstancedStaticMeshComponent*> All;
	const auto UnderSite = [&Under, &Road](const FVector& L)
	{
		const FVector2D At(L.X / 100.0 - Road.X, L.Y / 100.0 - Road.Z);
		// SetBare includes late town roads, lots, terraces and stairs only with the town map on.
		return Under.ContainsByPredicate([&At](const FBox2D& B) { return B.IsInside(At); })
			|| (S47TownMap::Enabled() && S47GroundEdits::Clears(At.X, At.Y, .5));
	};
	S47TownPlantMask::Apply(M->Web.Get(), UnderSite);
	M->Web->GetComponents<UInstancedStaticMeshComponent>(All);
	int32 Kinds = 0, Seen = 0;
	FVector2D First(0, 0);
	for (UInstancedStaticMeshComponent* C : All)
	{
		const FString Name = C ? C->GetName() : FString();
		if (!C || !(Name.StartsWith(TEXT("Nature_")) || Name.StartsWith(TEXT("RouteNature_")))) continue;
		++Kinds; Seen += C->GetInstanceCount();
		if (Kinds == 1 && C->GetInstanceCount() > 0) { FTransform T0; C->GetInstanceTransform(0, T0, true); First = FVector2D(T0.GetLocation().X / 100.0 - Road.X, T0.GetLocation().Y / 100.0 - Road.Z); }
		bool bAny = false;
		for (int32 I = 0; I < C->GetInstanceCount(); ++I)
		{
			FTransform T;
			if (!C->GetInstanceTransform(I, T, true)) continue;
			if (!UnderSite(T.GetLocation())) continue;
			FHidden H; H.Comp = C; H.Index = I; H.Was = T; Hidden.Add(H);
			FTransform Gone = T; Gone.SetScale3D(FVector(.0001));
			C->UpdateInstanceTransform(I, Gone, true, false, true);
			bAny = true;
		}
		if (bAny) { C->MarkRenderStateDirty(); if (auto* H = Cast<UHierarchicalInstancedStaticMeshComponent>(C)) H->BuildTreeIfOutdated(false, true); }
	}
	UE_LOG(LogS47TownSites, Display, TEXT("S47: temp sites: %d plants under the boxes hidden (%d plant kinds, %d plants looked at, %d components; the first at road %.0f %.0f)"), Hidden.Num(), Kinds, Seen, All.Num(), First.X, First.Y);
}

void FS47TownSites::ShowAll(bool bShow)
{
	for (const FBuiltPart& B : Parts)
		if (UPrimitiveComponent* C = Cast<UPrimitiveComponent>(B.Comp.Get()))
		{
			// A stand-in the site's real model replaces stays unseen (and does not stop a ray) for good.
			const bool bOn = bShow && !B.bByModel;
			C->SetHiddenInGame(!bOn);
			if (!B.bWords) C->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		}
		else if (UDecalComponent* D = Cast<UDecalComponent>(B.Comp.Get())) D->SetVisibility(bShow);
}

void FS47TownSites::Begin()
{
	if (!M || !M->IsFreeform() || !IsValid(M->Web.Get())) return;
	if (S47CountyMap::IsCountyE(M->Web->GetWorld())) return;
	// A new world (a load that built the scene again): everything is made afresh in it.
	if (Scene.Get() != M->Web.Get()) { Parts.Reset(); Lamps.Reset(); ModelFloorY.Reset(); BulbOn.Reset(); BulbOff.Reset(); Hidden.Reset(); SeatedSites.Reset(); Obstacles.Reset(); UseNodes.Reset(); TexTiled.Reset(); bBuilt = false; bDriveAdded = false; }
	Scene = M->Web;
	if (!Build()) return;
	if (!BreatherPart) BreatherPart = MakeShared<FS47Breather>(M);
	BreatherPart->Begin(M->Web.Get(), UseNodes);
	// CHURCH-CEMETERY-20261113 (s47.place.CemeteryV2): the cemetery's gate, its lamp and the looks at its flowers, flag and lamp
	S47CemeteryV2::Begin(M, UseNodes);
	{
		const bool bFloor = SeatedSites.Contains(TEXT("cemetery"));
		S47CemeteryV2::Seat([this, bFloor](double RoadX, double RoadZ) { return Ground(RoadX, RoadZ, bFloor); });
	}
	ShowAll(true); SetColliders(true); HidePlants(true);
	bActive = true; SeatIn = 0;
	SetDrive(true);
}

void FS47TownSites::Stop()
{
	if (BreatherPart) BreatherPart->Stop();
	S47CemeteryV2::Stop(M);   // (CHURCH-CEMETERY-20261113: the gate and the lamp out of the way, the hum quiet)
	if (bRadioOn) { bRadioOn = false; if (M && M->Audio) M->Audio->Stop(TEXT("town_trailer_radio"), .3f); }
	if (!bActive) return;
	bActive = false;
	if (!IsValid(Scene.Get())) return;
	ShowAll(false); SetColliders(false); HidePlants(false); SetDrive(false);
	for (const FLamp& L : Lamps)
	{
		if (UPointLightComponent* C = L.L.Get()) C->SetVisibility(false);
		for (const TWeakObjectPtr<USceneComponent>& Hl : L.Halo) if (USceneComponent* Sc = Hl.Get()) Sc->SetVisibility(false);
	}
	for (const TWeakObjectPtr<USceneComponent>& Hl : StringHalos) if (USceneComponent* Sc = Hl.Get()) Sc->SetVisibility(false);
}

void FS47TownSites::BuildLamps()
{
	using namespace S47TownSites;
	AS47Web* W = M ? M->Web.Get() : nullptr;
	if (!IsValid(W) || !Lamps.IsEmpty()) return;
	const auto Add = [&](const FString& Site, double LocalX, double LocalZ, double Up, float Lumens, double Reach, double From, double To, const FLinearColor& Colour = FLinearColor(1.f, .78f, .52f), const double* OverY = nullptr, float Day = 0.f)
	{
		const FSite* S = Find(Site, Scene.Get());
		if (!S) return;
		const FVector2D At = ToRoad(*S, LocalX, LocalZ);
		UPointLightComponent* C = NewObject<UPointLightComponent>(W, *FString::Printf(TEXT("S47TempLamp_%s_%d"), *Site, Lamps.Num()));
		C->SetMobility(EComponentMobility::Movable); C->SetupAttachment(W->GetRootComponent());
		C->SetIntensityUnits(ELightUnits::Lumens); C->SetIntensity(Lumens); C->SetAttenuationRadius(float(Reach * 100.)); C->SetLightColor(Colour); C->SetCastShadows(false);
		C->RegisterComponent(); C->SetVisibility(false);
		C->SetWorldLocation(S47Three::ToUE(FVector(8000 + At.X, (OverY ? *OverY : S47FarmWorld::FloorRoad(At.X, At.Y)) + Up, At.Y)));
		FLamp L; L.Site = Site; L.L = C; L.From = From; L.To = To; L.Lumens = Lumens; L.Day = Day; Lamps.Add(L);
	};
	// SCHOOL-V2 stage 3: a site standing as its model lights its rooms from the plan (cool fluorescent tubes under the ceilings, the lamp
	// over the door warm), at heights over its ground floor; its stand-in lamps are left out.
	for (const FSite& S : Sites(Scene.Get())) if (const double* FloorY = ModelFloorY.Find(S.Id))
		for (int32 LI = 0; LI < S.Lights.Num(); ++LI)
		{
			const FSite::FLight& Lt = S.Lights[LI];
			const int32 Before = Lamps.Num();
			Add(S.Id, Lt.X, Lt.Z, Lt.Up, Lt.Lumens, Lt.Reach, 19, 31, Lt.bOutside ? FLinearColor(1.f, .78f, .52f) : FLinearColor(.86f, .92f, 1.f), FloorY, Lt.bOutside ? 0.f : .45f);
			// GRANGE-SITE-20261123: one tube over the Grange hall's bingo tables is going: dark by day, at night it breathes (TvFlicker's slow
			// swells, StepLife; within the strobe rule), so a player at a window or inside sees the hall is not quite right
			if (Lamps.Num() > Before && S.Id == TEXT("grange") && LI == S47TownSitesLocal::GrangeFlickTube) { Lamps.Last().Flick = .35f; Lamps.Last().Day = 0.f; }
		}
	// TRAILERS-HALOS-20261122: the glow sprites and ground mist, made once with the lamps (their materials, a sprite and a card, are shared).
	const auto Where = [&](double LocalX, double LocalZ, double Up) -> FVector
	{
		const FSite* S = Find(TEXT("trailers"));
		if (!S) return FVector::ZeroVector;
		const FVector2D At = ToRoad(*S, LocalX, LocalZ);
		return S47Three::ToUE(FVector(8000 + At.X, S47FarmWorld::FloorRoad(At.X, At.Y) + Up, At.Y));
	};
	// CODEXART-20261122: one lit-window card on a trailer's wall (Dir x 2.18 m out from its axis, the Along metres from the lane end, 1.4 m up), 1.2 m across,
	// standing up and facing out, unlit and warm or cool as the picture is; hidden until its lamp is lit (StepLamps). bCurtain picks the curtain picture,
	// else the TV's. Nothing is made when the picture is not in the build.
	const auto WindowCard = [&](FLamp& Lamp, int32 LotIndex, double Along, bool bCurtain)
	{
		if (!TrailerCourt().Lots.IsValidIndex(LotIndex)) return;
		const TCHAR* Name = bCurtain ? TEXT("T_WindowCurtain") : TEXT("T_WindowTv");
		const FString Pkg = FString::Printf(TEXT("/Game/CodexArt/Windows/%s"), Name);
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Web/Base/M_Web_Unlit_Opaque.M_Web_Unlit_Opaque"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Base || !Plane || !FPackageName::DoesPackageExist(Pkg)) return;
		UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("%s.%s"), *Pkg, Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Tex) return;
		const FTrailerLot& L = TrailerCourt().Lots[LotIndex]; const double Dir = L.bSouth ? -1. : 1.;
		const FVector2D P = FVector2D(L.X, L.Z) + S47TownSitesLocal::Turn(Dir * 2.18, Dir * (L.L * .5 - Along), L.Yaw);
		const FVector2D Out2 = S47TownSitesLocal::Turn(Dir * 1., 0., L.Yaw);
		const FVector At = Where(P.X, P.Y, 1.4);
		const FVector Normal = (Where(P.X + Out2.X, P.Y + Out2.Y, 1.4) - At).GetSafeNormal();
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(Base, W);
		Mid->SetScalarParameterValue(TEXT("UseMap"), 1.f); Mid->SetTextureParameterValue(TEXT("Map"), Tex); Mid->SetScalarParameterValue(TEXT("UseInstanceColor"), 0.f);
		Mid->SetScalarParameterValue(TEXT("Untonemapped"), 0.f);
		Mid->SetVectorParameterValue(TEXT("MapU"), FLinearColor(1, 0, 0, 0));
		// The plane's v grows along its local +Y (up the wall once stood up), the picture's top row is v = 0: flip v so the picture stands upright.
		Mid->SetVectorParameterValue(TEXT("MapV"), FLinearColor(0, -1, 1, 0));
		Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(.8f, .8f, .8f));
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(W);
		C->SetStaticMesh(Plane); C->SetMaterial(0, Mid);
		C->SetupAttachment(W->GetRootComponent()); C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false);
		C->bVisibleInRayTracing = false; C->bVisibleInReflectionCaptures = false; C->bVisibleInRealTimeSkyCaptures = false;
		C->SetCachedMaxDrawDistance(9000.f);
		C->SetWorldScale3D(FVector(1.2, 1.2, 1.));
		C->RegisterComponent(); C->SetVisibility(false);
		C->SetWorldLocationAndRotation(At, FRotationMatrix::MakeFromZY(Normal, FVector::UpVector).Rotator()); // Z out, Y up, X along the wall: the plane's u runs across it
		Lamp.Card.Add(C);
	};
	StringHalos.Reset();
	// The trailers' porch lights at the lane ends (north row, and two of the south row), until midnight; the court's yard light under
	// the tank and the school's over its front door, all night.
	for (const FTrailerLot& Lot : TrailerLots()) if (Lot.bPorch) {
		const FVector2D Porch = TrailerPorch(Lot);
		Add(TEXT("trailers"), Porch.X, Porch.Y, 2.4, 260.f, 7, 19, 24);
	}
	{
		Add(TEXT("trailers"), TrailerCourt().TowerX, TrailerCourt().TowerZ + 3.6, 13.2, 900.f, 26, 19, 31);
	}
	// TRAILERS-STRINGLIGHTS-20261122: three warm pools under each festoon string (2700 K, 180 lm, 8 m, no shadows) from 19:00 to 01:00; the
	// string's bulbs glow while these are lit (StepLamps). The court's night haze takes them by their names, S47TempLamp_trailers_*.
	for (const FTrailerString& St : TrailerStrings()) for (const double T : { .22, .5, .78 })
	{
		const FVector P = TrailerStringAt(St, T);
		const int32 Before = Lamps.Num();
		Add(TEXT("trailers"), P.X, P.Y, P.Z - .25, 180.f, 8, 19, 25, FLinearColor(1.f, .76f, .48f));
		if (Lamps.Num() > Before) Lamps.Last().bString = true;
	}
	// TRAILERS-LIFE-20261122: a small light just inside a window of a few homes, 1.4 m up and .3 m in from the wall on the door side, no
	// shadows: a TV (cool blue-white, flickering slowly in StepLife) in the north row's second home and the south row's second and third,
	// from 19:30 to 23:30, and a warm steady one (someone reading) in the north row's fourth until 23:00. Seeded by the lot's index.
	if (TrailerCourt().Lots.Num() >= 8 && TrailerCourt().Lots[0].Colour != 0)
	{
		const auto Window = [&](int32 I, double AlongFromLaneEnd)
		{
			const FTrailerLot& L = TrailerCourt().Lots[I]; const double Dir = L.bSouth ? -1. : 1.;
			return FVector2D(L.X, L.Z) + S47TownSitesLocal::Turn(Dir * (2.15 - .3), Dir * (L.L * .5 - AlongFromLaneEnd), L.Yaw);
		};
		for (const int32 I : { 1, 5, 6 })
		{
			const FVector2D P = Window(I, 6.2 + .7 * (I % 3));
			const int32 Before = Lamps.Num();
			Add(TEXT("trailers"), P.X, P.Y, 1.4, 70.f, 4.5, 19.5, 23.5, FLinearColor(.62f, .78f, 1.f));
			if (Lamps.Num() > Before) { Lamps.Last().Flick = .15f + .1f * float((I * 37) % 9); Lamps.Last().bLife = true; }
			if (Lamps.Num() > Before) WindowCard(Lamps.Last(), I, 6.2 + .7 * (I % 3), false);   // (a TV home: the blue TV window)
		}
		const FVector2D Rd = Window(3, 7.4);
		const int32 BeforeRd = Lamps.Num();
		Add(TEXT("trailers"), Rd.X, Rd.Y, 1.4, 55.f, 4.0, 19.5, 23.0, FLinearColor(1.f, .72f, .4f));
		if (Lamps.Num() > BeforeRd) Lamps.Last().bLife = true;   // the reading lamp follows the cvar too
		if (Lamps.Num() > BeforeRd) WindowCard(Lamps.Last(), 3, 7.4, true);
	}
	if (!ModelFloorY.Contains(TEXT("school"))) Add(TEXT("school"), -18.8, 0, 3.6, 700.f, 16, 19, 31);
}

void FS47TownSites::StepLamps()
{
	Lamps.RemoveAll([](const FLamp& L) { return !L.L.IsValid(); }); // a new scene: made again
	if (Lamps.IsEmpty()) BuildLamps();
	if (!M || !M->Freeform || !M->Web) return;
	const FS47FreeformSession& F = *M->Freeform;
	const FString Area = M->Web->Area();
	const bool bHere = Area == TEXT("road") || Area == TEXT("diner");
	double H = FMath::Fmod(F.Clock(), 86400.) / 3600.;
	if (H < 8) H += 24; // the night's hours, 19 to 31
	const int32 Night = FS47FreeformSession::NightOf(F.Clock());
	bool bStrings = false;   // any festoon string's lamp lit: its bulbs glow
	for (const FLamp& L : Lamps)
	{
		UPointLightComponent* C = L.L.Get();
		if (!C) continue;
		// Out where something big came tonight: nobody switches it on again.
		const bool bDark = F.EventPlaces && F.EventPlaces->LastNight(L.Site) == Night && FS47Visitors::Big(F.EventPlaces->LastKind(L.Site));
		const bool bHours = H >= L.From && H < L.To;
		const bool bOn = bHere && !bDark && (bHours || L.Day > 0.f);
		C->SetVisibility(bOn);
		if (L.bString && bOn) bStrings = true;
		for (const TWeakObjectPtr<USceneComponent>& Cd : L.Card) if (USceneComponent* Sc = Cd.Get()) Sc->SetVisibility(bOn);
		if (L.Day > 0.f && L.Lumens > 0.f) C->SetIntensity(L.Lumens * (bHours ? 1.f : L.Day));
	}
	SetBulbs(bStrings);
}

double S47TownSites::TvFlicker(double T, float Flick)
{
	const double Ph = Flick * 40., Sc = .92 + .16 * Flick;
	return .7 + .16 * FMath::Sin(2 * PI * .27 * Sc * T + Ph) + .08 * FMath::Sin(2 * PI * .71 * Sc * T + Ph * 1.7) + .05 * FMath::Sin(2 * PI * 1.3 * Sc * T + Ph * 2.3);
}

void FS47TownSites::StepLife(double Dt)
{
	using namespace S47TownSites;
	LifeT += Dt;
	if (M && M->Freeform && DogNext > M->Freeform->Clock() + 200.) DogNext = 0;   // an earlier save or a new scene: the clock is behind the old schedule
	const bool bWanted = M && M->Freeform && M->Web && M->Player && TrailerCourt().Lots.Num() >= 8 && TrailerCourt().Lots[0].Colour != 0;
	// the TVs: lit by the lamps' hours (StepLamps, once a second); their light moves here, every frame. Three slow sines, the fastest 1.3 Hz
	// (times a home's .92 to 1.08): never more than about 1.4 swells a second, the game's strobe rule.
	for (const FLamp& L : Lamps)
	{
		if (L.Flick <= 0.f) continue;
		UPointLightComponent* C = L.L.Get();
		if (!C || !C->IsVisible()) continue;
		C->SetIntensity(L.Lumens * float(TvFlicker(LifeT, L.Flick)));
	}
	static const FString Stop(TEXT("town_trailer_radio"));
	const auto RadioOff = [&]() { if (bRadioOn) { bRadioOn = false; if (M && M->Audio) M->Audio->Stop(Stop, .8f); } };
	if (!bWanted) { RadioOff(); return; }
	// the rest four times a second (no strings built every frame)
	LifeTick += Dt; if (LifeTick < .25) return; LifeTick = 0;
	const FSite* S = Find(TEXT("trailers"));
	if (!S) { RadioOff(); return; }
	if (!bLifeSet)
	{
		// the radio on the first home's cooler box by its chairs; the dog at the third home's dog house (the same pieces as DressTrailerCourt's)
		const auto Lot = [&](int32 I, double U, double V) { const FTrailerLot& L = TrailerCourt().Lots[I]; const double Dir = L.bSouth ? -1. : 1.; return ToRoad(*S, L.X, L.Z) + S47TownSitesLocal::Turn(Dir * U, Dir * (L.L * .5 - V), L.Yaw); };
		RadioRoad = Lot(0, 5.3, 8.3); DogRoad = Lot(2, -5.0, 6.5);
		bLifeSet = true;
	}
	const FString Area = M->Web->Area();
	const bool bOut = Area == TEXT("road") && M->Space == TEXT("yard") && !(M->World && M->World->bDriving);
	double RX = 0, RZ = 0;
	if (!bOut || !S47OpenLand::RoadOf(Area, M->Player->Pos.X, M->Player->Pos.Z, RX, RZ)) { RadioOff(); if (DogNext > 0 && M->Freeform->Clock() >= DogNext) DogNext = M->Freeform->Clock() + FMath::FRandRange(10.f, 60.f); return; }
	const FS47FreeformSession& F = *M->Freeform;
	double H = FMath::Fmod(F.Clock(), 86400.) / 3600.;
	if (H < 8) H += 24;
	const int32 Night = FS47FreeformSession::NightOf(F.Clock());
	const bool bDark = F.EventPlaces && F.EventPlaces->LastNight(TEXT("trailers")) == Night && FS47Visitors::Big(F.EventPlaces->LastKind(TEXT("trailers")));
	const FVector2D Me(RX, RZ);
	// the radio: music through the outdoor bus (so a building's walls take it), within about 25 m of its home (starts inside 22, stops past 27)
	{
		const double Away = FVector2D::Distance(Me, RadioRoad);
		const bool bHours = H >= 19. && H < 24.5;
		// a happening's hush (the night ambience's openness down) ducks the radio too: off below .5, back above .6
		FS47Ambience* Nt = M->Audio ? M->Audio->Night.Get() : nullptr;
		const bool bOpen = !Nt || Nt->Openness() > (bRadioOn ? .5 : .6);
		if (bHours && !bDark && M->Audio && bOpen && (Away < (bRadioOn ? 27. : 22.)))
		{
			if (!bRadioOn)
			{
				const FVector At = S47OpenLand::FromRoad(Area, RadioRoad.X, RadioRoad.Y);
				FS47Sound O; O.Gain = .6f; O.Dest = TEXT("outdoor"); O.Lp = 2600.f;
				O.At = FVector(At.X, S47FarmWorld::FloorRoad(RadioRoad.X, RadioRoad.Y) + .8, At.Z);
				if (M->Audio->LoopSfx(Stop, M->Audio->Or(TEXT("bamaCountry"), M->Audio->Or(TEXT("bama_country"), TEXT("titleMusic"))), O)) bRadioOn = true; // a country song low on somebody's AM set (the cab radio's old song), the title music if not here
			}
		}
		else RadioOff();
	}
	// the dog: a burst of two to four barks every one to three minutes of game time, within about 60 m, at night, outdoors, not in a hush
	{
		const double Now = F.Clock();
		if (DogNext <= 0) DogNext = Now + FMath::FRandRange(20.f, 90.f);
		const bool bHours = H >= 19.5 && H < 29.;
		if (Now >= DogNext)
		{
			FS47Ambience* N = M->Audio ? M->Audio->Night.Get() : nullptr;
			if (bHours && !bDark && N && N->Openness() > .5 && FVector2D::Distance(Me, DogRoad) < 60.)
			{
				const FVector At = S47OpenLand::FromRoad(Area, DogRoad.X, DogRoad.Y);
				const FVector Home(At.X, S47FarmWorld::FloorRoad(DogRoad.X, DogRoad.Y) + .6, At.Z);
				const FVector Eye = S47Three::ToThree(M->Player->EyeUE());
				double When = 0;
				for (int32 K = 0, Barks = FMath::RandRange(2, 4); K < Barks; ++K)
				{
					N->PlayAt(FMath::RandBool() ? TEXT("dog0") : TEXT("dog1"), Eye, Home, .85, FMath::FRandRange(.95f, 1.05f), 35, When);
					When += FMath::FRandRange(.5f, 1.0f);
				}
				DogNext = Now + FMath::FRandRange(60.f, 180.f);
			}
			else DogNext = Now + FMath::FRandRange(10.f, 60.f);
		}
	}
}

void FS47TownSites::SetBulbs(bool bLit)
{
	// once per change (the lamps' hours, a big visitor's night), not per frame: the bulbs' material swapped on each bulb
	if (BulbLit == (bLit ? 1 : 0)) return;
	UMaterialInterface* Look = bLit ? BulbOn.Get() : BulbOff.Get();
	if (!Look) return;
	BulbLit = bLit ? 1 : 0;
	for (const FBuiltPart& B : Parts) if (B.bBulb) if (UStaticMeshComponent* C = Cast<UStaticMeshComponent>(B.Comp.Get())) C->SetMaterial(0, Look);
}

void FS47TownSites::Step(double Dt)
{
	if (!bActive) { if (M && M->IsFreeform() && IsValid(M->Web.Get())) Begin(); return; }
	if (!M || M->Web.Get() != Scene.Get()) { Begin(); return; }
	StepSchoolWalk(Dt);
	// The truck's list is made once the world has its legs, which may be after the session began.
	if (!bDriveAdded) SetDrive(true);
	if (BreatherPart) BreatherPart->Step(Dt); // (N1110: every frame: the draft's level follows the player)
	// PCG-TOWN-BARE: a site came after the first pass: take the plants back and hide them again where the ground is bare now
	if (S47TownSitesLocal::GPlantsStale.exchange(false)) { HidePlants(false); HidePlants(true); }
	if (Hidden.IsEmpty() && PlantTries < 6 && (PlantIn -= Dt) <= 0) { PlantIn = 5; ++PlantTries; HidePlants(true); }
	StepLife(Dt);
	S47CemeteryV2::Step(M, Dt);   // (CHURCH-CEMETERY-20261113: the gate's swing every frame, its lamp four times a second)
	SeatIn -= Dt;
	if (SeatIn > 0 || !M->Player || !M->Web) return;
	SeatIn = 1;
	StepLamps();
	const FString Area = M->Web->Area();
	if (Area != TEXT("road") && Area != TEXT("diner")) return;
	double RX = 0, RZ = 0;
	if (!S47OpenLand::RoadOf(Area, M->Player->Pos.X, M->Player->Pos.Z, RX, RZ)) return;
	// On the ground the walker really stands on, once the player is near enough for it to be the land's own floor.
	for (const S47TownSites::FSite& S : S47TownSites::Sites(Scene.Get()))
		if (!SeatedSites.Contains(S.Id) && FVector2D::Distance(FVector2D(RX, RZ), FVector2D(S.X, S.Z)) < 400) Seat(S.Id, true);
}

// ---------- -S47SchoolWalkTest / -S47SchoolAltRouteTest (Tom, d60: nobody got into the school; no human needed to know it again) ----------
struct FS47SchoolWalkCfg
{
	const TCHAR* Label;
	double StartPx, StartPy, StartFloor;
	bool bAltRoute, bBlockMainE1S1, bSeedStartFloor, bExitOnDone;
};

static void RunSchoolWalk(FS47SchoolWalk& K, double Dt, US47Main* M, TFunctionRef<void()> EnsureSeated, TFunctionRef<const double*()> SchoolFloorY, const FS47SchoolWalkCfg& Cfg)
{
	using namespace S47TownSites;
	if (!M || !M->Player || !M->World || !M->Web) return;
	if (K.bDone) return;
	K.T += Dt;
	if (K.T < 6) return;
	if (K.At < 0)
	{
		if (M->Web->Area() != TEXT("diner")) M->World->Enter(TEXT("diner"));
		EnsureSeated();
	}
	// Resolve after Enter and seating. Neither the route nor its blocking boxes may use the old site.
	const FSite* S = Find(TEXT("school"), M->Web.Get());
	const double* FY = SchoolFloorY();
	if (!S || !FY || !ModelsUp().Contains(TEXT("school")))
	{
		UE_LOG(LogS47TownSites, Warning, TEXT("S47: %s: FAIL, the school's model does not stand"), Cfg.Label);
		M->Player->TestMove.Reset(); M->Player->bTestRun = false;
		K.Fails = 1; K.bDone = true;
		if (Cfg.bExitOnDone) FPlatformMisc::RequestExitWithStatus(false, 1);
		return;
	}
	AS47Walker* P = M->Player;
	const FVector Road = S47Legs::ORIGINS(TEXT("road"));
	const auto World = [&](double Px, double Py) { const FVector2D R = ToRoad(*S, S->ModelX + (Py - 1200) * .01, S->ModelZ + (Px - 1400) * .01); return FVector2D(Road.X + R.X, Road.Z + R.Y); };
	const auto PlanOf = [&](double X, double Z)
	{
		const auto Local = S47TownSitesLocal::Turn(X - Road.X - S->X, Z - Road.Z - S->Z, -S->Yaw);
		return FVector2D((Local.Y - S->ModelZ) * 100 + 1400, (Local.X - S->ModelX) * 100 + 1200);
	};
	if (K.At < 0)
	{
		K.Steps = S47TownSitesLocal::BuildSchoolWalkSteps(Cfg.bAltRoute);
		const FVector2D From = World(Cfg.StartPx, Cfg.StartPy);
		if (Cfg.bSeedStartFloor) P->FloorY = *FY + Cfg.StartFloor;
		P->Place(From.X, From.Y, P->Yaw);
		K.At = 0; K.Since = K.T; K.Best = 1e9; K.BestAt = K.T; K.Begun = K.T;
		if (Cfg.bBlockMainE1S1)
		{
			TArray<FS47Rect>& Walk = M->Web->CollidersMutable(TEXT("road"));
			const auto AddBlock = [&](const TCHAR* BlockId, double Py0, double Py1, double Px0, double Px1)
			{
				if (Walk.ContainsByPredicate([BlockId](const FS47Rect& R) { return R.Id == BlockId; })) return;
				const FBox2D Box = ModelRect(*S, { S->ModelX + (Py0 - 1200) * .01, S->ModelX + (Py1 - 1200) * .01, S->ModelZ + (Px0 - 1400) * .01, S->ModelZ + (Px1 - 1400) * .01 });
				FS47Rect R;
				R.MinX = Road.X + Box.Min.X; R.MaxX = Road.X + Box.Max.X;
				R.MinZ = Road.Z + Box.Min.Y; R.MaxZ = Road.Z + Box.Max.Y;
				R.MinY = -1e9; R.MaxY = 1e9; R.Id = BlockId; R.bEnabled = true;
				Walk.Add(R);
			};
			AddBlock(TEXT("temp:school:altblock:E1"), -10, 10, 1300, 1500);
			AddBlock(TEXT("temp:school:altblock:S1"), 1790, 1810, 1200, 1600);
			const auto IsBlocked = [&](double Px, double Py, double FloorRel)
			{
				const FVector2D Pt = World(Px, Py);
				const double Y = *FY + FloorRel;
				return Walk.ContainsByPredicate([&](const FS47Rect& R) { return R.bEnabled && Pt.X >= R.MinX && Pt.X <= R.MaxX && Pt.Y >= R.MinZ && Pt.Y <= R.MaxZ && Y >= R.MinY && Y <= R.MaxY; });
			};
			if (!IsBlocked(1400, 0, 0) || !IsBlocked(1400, 1800, 0) || !IsBlocked(1400, 1800, -3.4) || FMath::Abs((P->FloorY - *FY) - Cfg.StartFloor) >= .3)
			{
				++K.Fails;
				UE_LOG(LogS47TownSites, Warning, TEXT("S47: %s: FAIL, setup invalid (E1/S1 block or start floor %+.2f)"), Cfg.Label, P->FloorY - *FY);
			}
		}
		// the land against the yard where the model is open to it: a well or the areaway shows the land in it if the land is higher than its floor
		FString Land;
		for (const FVector2D& Q : { FVector2D(-45, 1400), FVector2D(-45, 1800), FVector2D(-45, 2300), FVector2D(400, 2445), FVector2D(900, 2445), FVector2D(1900, 2445), FVector2D(2400, 2445), FVector2D(2845, 1400), FVector2D(2900, 2100), FVector2D(2900, 2500), FVector2D(1400, 1800), FVector2D(1400, -300) })
		{
			const FVector2D R = ToRoad(*S, S->ModelX + (Q.Y - 1200) * .01, S->ModelZ + (Q.X - 1400) * .01);
			Land += FString::Printf(TEXT(" (%.0f,%.0f) %+.2f"), Q.X, Q.Y, Road.Y + S47RoadTerrain::SurfaceY(R.X, R.Y) - (*FY - .6));
		}
		UE_LOG(LogS47TownSites, Display, TEXT("S47: %s: the land against the yard, metres, at plan points:%s"), Cfg.Label, *Land);
		UE_LOG(LogS47TownSites, Display, TEXT("S47: %s: begins %s at %.1f %.1f in %s, floor %+.2f over the school's, %s; %d steps%s"), Cfg.Label,
			Cfg.bAltRoute ? TEXT("in class 1") : TEXT("on the footpath"), P->Pos.X, P->Pos.Z, *M->Web->Area(), P->FloorY - *FY,
			P->Walkable(P->Pos.X, P->Pos.Z) ? TEXT("walkable") : TEXT("NOT WALKABLE"), K.Steps.Num(), Cfg.bBlockMainE1S1 ? TEXT(" (E1 and S1 blocked)") : TEXT(""));
		return;
	}
	if (K.At >= K.Steps.Num())
	{
		P->TestMove.Reset(); P->bTestRun = false; K.bDone = true;
		if (K.Fails) { UE_LOG(LogS47TownSites, Warning, TEXT("S47: %s: FAIL, %d of %d steps failed (%.0f s)"), Cfg.Label, K.Fails, K.Steps.Num(), K.T - K.Begun); }
		else { UE_LOG(LogS47TownSites, Display, TEXT("S47: %s: PASS, %d of %d steps (%.0f s)"), Cfg.Label, K.Passes, K.Steps.Num(), K.T - K.Begun); }
		if (Cfg.bExitOnDone) FPlatformMisc::RequestExitWithStatus(false, K.Fails ? 1 : 0);
		return;
	}
	const FS47SchoolWalk::FStep& St = K.Steps[K.At];
	const FVector2D To = World(St.Px, St.Py);
	const double Dx = To.X - P->Pos.X, Dz = To.Y - P->Pos.Z, D = FMath::Sqrt(Dx * Dx + Dz * Dz);
	const FVector2D Plan = PlanOf(P->Pos.X, P->Pos.Z);
	const double Rel = P->FloorY - *FY;
	P->Yaw = FMath::Atan2(-Dx, -Dz); P->Pitch = -0.06; P->TestMove = FVector2D(0, -1); P->bTestRun = true;
	if (D < K.Best - .02) { K.Best = D; K.BestAt = K.T; }
	const auto Next = [&](bool bPass, const FString& Why)
	{
		if (bPass) { ++K.Passes; UE_LOG(LogS47TownSites, Display, TEXT("S47: %s: step %d PASS: %s: at plan %.0f %.0f, floor %+.2f%s"), Cfg.Label, K.At + 1, St.Name, Plan.X, Plan.Y, Rel, *Why); }
		else
		{
			++K.Fails;
			UE_LOG(LogS47TownSites, Warning, TEXT("S47: %s: step %d FAIL: %s: at plan %.0f %.0f, floor %+.2f, %.2f m short of %.0f %.0f%s"), Cfg.Label, K.At + 1, St.Name, Plan.X, Plan.Y, Rel, D, St.Px, St.Py, *Why);
			// put where the step would have ended (a hold: back where it began), so the rest of the way is still tried
			const FVector2D Put = St.bHold && K.At > 0 ? World(K.Steps[K.At - 1].Px, K.Steps[K.At - 1].Py) : To;
			P->FloorY = *FY + (St.bHold && K.At > 0 ? K.Steps[K.At - 1].Floor : St.Floor);
			P->Pos.X = Put.X; P->Pos.Z = Put.Y; P->MoveFrom = P->Pos;
		}
		++K.At; K.Since = K.T; K.Best = 1e9; K.BestAt = K.T;
	};
	if (St.bHold)
	{
		// held: 3 s of walking at it, never there, and the floor never left
		if (D < .45 || FMath::Abs(Rel - St.Floor) > .35) Next(false, D < .45 ? TEXT(" (walked through: nothing held)") : TEXT(" (fell off the floor)"));
		else if (K.T - K.Since > 3) Next(true, FString::Printf(TEXT(", held %.2f m short"), D));
		return;
	}
	if (D < .3)
	{
		if (FMath::Abs(Rel - St.Floor) < St.Tol || K.T - K.BestAt > 1.0) Next(FMath::Abs(Rel - St.Floor) < St.Tol, FMath::Abs(Rel - St.Floor) < St.Tol ? FString() : FString::Printf(TEXT(" (the floor should be %+.2f)"), St.Floor));
		return;
	}
	if (K.T - K.BestAt > 3.5) Next(false, FString::Printf(TEXT(" (held there; %s)"), P->Walkable(P->Pos.X + Dx / D * .5, P->Pos.Z + Dz / D * .5) ? TEXT("the ground ahead is walkable: a collider") : TEXT("the ground ahead is NOT WALKABLE")));
}

#if WITH_EDITOR && PLATFORM_LINUX
// E1 is a permanent opening. Record two ordinary saves on the original school,
// then continue those exact bytes here and on the shifted site. No pose repair by the test.
static void StartSchoolDisk(AS47Web* Web, bool Moved, bool Exclusive)
{
	const TCHAR* Cmd = FCommandLine::Get();
	FString Profile;
	const FString Base = TEXT("/tmp/s47-school-");
	const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("SchoolDisk"));
	IFileManager& Files = IFileManager::Get();
	struct statvfs Mount{};
	auto SafeName=[](const FString& Name) {
		for (const TCHAR C:Name) if (C>127 || !FChar::IsAlnum(C)) return false;
		return Name.Len()==8;
	};
	if (!Exclusive || !FParse::Param(Cmd,TEXT("game")) || !FParse::Param(Cmd,TEXT("S47Freeform"))
		|| !FParse::Param(Cmd,TEXT("S47SchoolFixedAudit")) || !FParse::Param(Cmd,TEXT("S47OwnerAudit"))
		|| !FParse::Value(Cmd,TEXT("UserDir="),Profile) || !Profile.StartsWith(Base,ESearchCase::CaseSensitive)
		|| !SafeName(Profile.Mid(Base.Len()))
		|| !Dir.Equals(Profile/TEXT("Saved/SchoolDisk"),ESearchCase::CaseSensitive)
		|| Files.IsSymlink(*Profile) || Files.IsSymlink(*(Profile/TEXT("Saved"))) || Files.IsSymlink(*Dir)
		|| (Moved ? (!Files.DirectoryExists(*Dir) || statvfs(TCHAR_TO_UTF8(*Dir),&Mount)!=0 || !(Mount.f_flag & ST_RDONLY))
		          : (Files.DirectoryExists(*Dir) || !Files.MakeDirectory(*Dir,true))))
	{
		UE_LOG(LogS47TownSites,Error,TEXT("SchoolDisk FAIL flags or profile"));
		FPlatformMisc::RequestExitWithStatus(false,1); return;
	}
	struct FDisk { int32 Stage=1, Index=0; uint64 Frame=GFrameCounter; double Elapsed=0, Rest=0, LastX=0; };
	const auto D=MakeShared<FDisk>();
	FTimerHandle TickDisk;
	Web->GetWorldTimerManager().SetTimer(TickDisk,[D,Self=TWeakObjectPtr<AS47Web>(Web),Dir,Moved] {
		if (D->Stage<0) return;
		AS47Web* W=Self.Get();
		US47Main* Main=W?US47Main::Get(W):nullptr;
		auto Fail=[&](const TCHAR* Why) {
			if (Main && Main->Player) Main->Player->TestMove.Reset();
			UE_LOG(LogS47TownSites,Error,TEXT("SchoolDisk FAIL moved=%d case=%d stage=%d %s"),Moved,D->Index,D->Stage,Why);
			D->Stage=-1; FPlatformMisc::RequestExitWithStatus(false,1);
		};
		D->Elapsed+=.005;
		if (D->Elapsed>75) { Fail(TEXT("timeout")); return; }
		if (GFrameCounter==D->Frame) return;
		D->Frame=GFrameCounter;
		auto Active=[&] {
			return Main && Main->Flow && !Main->Flow->bStarting && Main->World && Main->Player && Main->Web.Get()==W
				&& Main->IsFreeform() && Main->Freeform && Main->Freeform->Active() && Main->Mode==US47Main::EMode::Play
				&& Main->World->Area==TEXT("diner") && W->Area()==TEXT("diner");
		};
		if (!Active()) { Fail(TEXT("inactive")); return; }
		auto& A=*Main->Player;
		constexpr double FY=11.529466904;
		const double Centre=Moved?2245.10:2245.;
		auto Near=[](double P,double Q) { return FMath::IsNearlyEqual(P,Q,.00001); };
		auto Site=[&] {
			const auto* S=S47TownSites::Find(TEXT("school"),W);
			if (!S || !Near(S->Z,Centre) || !Near(S->X,48.) || !Near(A.Radius,.27)
				|| !S47TownSites::ModelsUp().Contains(TEXT("school"))) return false;
			int32 Left=0, Right=0;
			for (const auto& C:W->Colliders())
			{
				const bool First=C.Id==TEXT("temp:school:wall:0");
				if (!First && C.Id!=TEXT("temp:school:wall:1")) continue;
				if (!C.bEnabled || !(C.MinY<=FY && FY<=C.MaxY) || !Near(C.MinX,8027.9) || !Near(C.MaxX,8028.1)
					|| !Near(C.MinZ,Centre+(First?-14.:1.)) || !Near(C.MaxZ,Centre+(First?-1.:14.))) return false;
				if (First) ++Left; else ++Right;
			}
			return Left==1 && Right==1;
		};
		auto Free=[&](double X,double Z) {
			for (const auto& C:W->Colliders())
				if (C.bEnabled && FY>=C.MinY && FY<=C.MaxY && X+.27>C.MinX+1.e-6 && X-.27<C.MaxX-1.e-6
					&& Z+.27>C.MinZ+1.e-6 && Z-.27<C.MaxZ-1.e-6) return false;
			return true;
		};
		auto Clear=[&] {
			return FMath::IsNearlyEqual(A.FloorY,FY,.001) && A.Walkable(A.Pos.X,A.Pos.Z) && Free(A.Pos.X,A.Pos.Z)
				&& Near(A.Yaw,-UE_DOUBLE_HALF_PI) && Near(A.Pitch,-.06);
		};
		if (!Site()) { Fail(TEXT("wrong opening")); return; }
		auto File=[&](int32 I){return Dir/(I?TEXT("edge.json"):TEXT("inside.json"));};
		auto PX=[](int32 I){return I?8028.:8029.2;};
		auto PZ=[](int32 I){return I?2244.32:2245.;};
		if (D->Stage==1)
		{
			if (!Moved) for (int32 I=0;I<2;++I)
			{
				A.Place(PX(I),PZ(I),-UE_DOUBLE_HALF_PI);
				if (!Clear() || !Near(A.Pos.X,PX(I)) || !Near(A.Pos.Z,PZ(I))
					|| !FFileHelper::SaveStringToFile(S47J::Write(Main->Flow->GameState()),*File(I),
						FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_NoReplaceExisting))
				{ Fail(TEXT("original pose or write")); return; }
			}
			D->Stage=2; return;
		}
		const int32 I=D->Index;
		const double X=PX(I), Old=PZ(I), Z=Moved && I?2244.372:Old;
		if (D->Stage==2)
		{
			FString Data;
			if (IFileManager::Get().IsSymlink(*File(I)) || !FFileHelper::LoadFileToString(Data,*File(I)))
			{ Fail(TEXT("read")); return; }
			US47Flow::FStart S; S.bDev=true; S.State=S47J::Read(Data);
			const auto P=S47J::Obj(S.State,TEXT("pose"));
			if (S47J::Num(S47J::Obj(S.State,TEXT("freeform")),TEXT("v"))!=1
				|| S47J::Str(S.State,TEXT("sessionMode"))!=TEXT("freeform") || S47J::Str(S.State,TEXT("checkpoint"))!=TEXT("freeform")
				|| S47J::Str(S.State,TEXT("area"))!=TEXT("diner") || !Near(S47J::Num(P,TEXT("x")),X)
				|| !Near(S47J::Num(P,TEXT("z")),Old) || !Near(S47J::Num(P,TEXT("y")),FY)
				|| !Near(S47J::Num(P,TEXT("yaw")),-UE_DOUBLE_HALF_PI) || !Near(S47J::Num(P,TEXT("pitch")),-.06)
				|| Near(A.Pos.X,X) || A.TestMove.IsSet())
			{ Fail(TEXT("source state")); return; }
			const bool OldWalk=A.Walkable(X,Old), OldFree=Free(X,Old);
			UE_LOG(LogS47TownSites,Display,TEXT("SchoolDisk before moved=%d case=%d oldWalk=%d oldFree=%d"),Moved,I,OldWalk,OldFree);
			if (!OldWalk || OldFree==(Moved && I)) { Fail(TEXT("original clearance")); return; }
			Main->Flow->StartGame(S);
			D->Stage=3;
		}
		if (!Active() || Main->Player.Get()!=&A || !Site() || !Clear() || !Near(A.Pos.Z,Z))
		{ Fail(TEXT("position, floor or clearance")); return; }
		if (D->Stage<=4)
		{
			if (!Near(A.Pos.X,X) || A.TestMove.IsSet()) { Fail(TEXT("pose drift")); return; }
			if (D->Stage==4 && D->Elapsed<D->Rest) return;
			UE_LOG(LogS47TownSites,Display,TEXT("SchoolDisk pose moved=%d case=%d stage=%d x=%.6f z=%.6f floor=%.6f ok=1"),Moved,I,D->Stage,A.Pos.X,A.Pos.Z,A.FloorY);
			if (D->Stage==3) { D->Rest=D->Elapsed+.75; D->Stage=4; return; }
			D->LastX=A.Pos.X; A.bTestRun=false; A.TestMove=FVector2D(0,-1); D->Stage=5; return;
		}
		const int32 Leg=D->Stage-5;
		const double Sign=Leg==1?-1.:1., Target=Leg==0?8029.60:Leg==1?8026.50:8029.20;
		const double Step=Sign*(A.Pos.X-D->LastX);
		if (!A.TestMove.IsSet() || !(Step>=-1.e-6 && Step<=.20)) { Fail(TEXT("walk discontinuity")); return; }
		D->LastX=A.Pos.X;
		if (Sign*(A.Pos.X-Target)<0) return;
		UE_LOG(LogS47TownSites,Display,TEXT("SchoolDisk walk moved=%d case=%d leg=%d x=%.6f z=%.6f floor=%.6f ok=1"),Moved,I,Leg,A.Pos.X,A.Pos.Z,A.FloorY);
		if (Leg<2) { A.TestMove=FVector2D(0,Sign); ++D->Stage; return; }
		A.TestMove.Reset();
		if (++D->Index<2) { D->Stage=2; return; }
		UE_LOG(LogS47TownSites,Display,TEXT("SchoolDisk PARTIAL moved=%d cases=2"),Moved);
		D->Stage=-1; FPlatformMisc::RequestExitWithStatus(false,0);
	},.005f,true);
}
#endif

void FS47TownSites::StepSchoolWalk(double Dt)
{
	static const bool bPrimary = FParse::Param(FCommandLine::Get(), TEXT("S47SchoolWalkTest"));
	static const bool bAlt = FParse::Param(FCommandLine::Get(), TEXT("S47SchoolAltRouteTest"));
#if WITH_EDITOR && PLATFORM_LINUX
	static const bool bDiskStock = FParse::Param(FCommandLine::Get(), TEXT("S47SchoolDiskStock"));
	static const bool bDiskMoved = FParse::Param(FCommandLine::Get(), TEXT("S47SchoolDiskMoved"));
	if (bDiskStock || bDiskMoved)
	{
		if (!M || !M->Player || !M->World || !M->Web || S47Startup::Blocking()) return;
		if (!SchoolWalk) SchoolWalk = MakeShared<FS47SchoolWalk>();
		if (SchoolWalk->bDone || (SchoolWalk->T += Dt) < 6.) return;
		SchoolWalk->bDone = true;
		if (M->Web->Area() != TEXT("diner")) M->World->Enter(TEXT("diner"));
		if (!SeatedSites.Contains(TEXT("school"))) Seat(TEXT("school"), true);
		StartSchoolDisk(M->Web.Get(), bDiskMoved, bDiskStock!=bDiskMoved && !bPrimary && !bAlt
			&& !FParse::Param(FCommandLine::Get(),TEXT("S47SchoolWalkExit")));
		return;
	}
#endif
	if ((!bPrimary && !bAlt) || !M || !M->Player || !M->World || !M->Web) return;
	if (!SchoolWalk) SchoolWalk = MakeShared<FS47SchoolWalk>();
	const FS47SchoolWalkCfg Cfg = bAlt
		? FS47SchoolWalkCfg{ TEXT("school alt-route test"), 1000, 1100, 0., true, true, true, true }
		: FS47SchoolWalkCfg{ TEXT("school walk test"), 1560, -1050, -.6, false, false, false, FParse::Param(FCommandLine::Get(), TEXT("S47SchoolWalkExit")) };
	RunSchoolWalk(*SchoolWalk, Dt, M, [this] { if (!SeatedSites.Contains(TEXT("school"))) Seat(TEXT("school"), true); }, [this] { return ModelFloorY.Find(TEXT("school")); }, Cfg);
}
