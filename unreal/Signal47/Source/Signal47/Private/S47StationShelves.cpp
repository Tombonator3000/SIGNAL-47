#include "S47StationShelves.h"
#include "S47CountyMap.h"
#include "S47OneStation.h"
#include "S47CalicheLift.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "Math/RotationMatrix.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "S47Main.h"
#include "S47MidnightPackaging.h"
#include "S47MidnightProducts.h"
#include "S47Props.h"
#include "S47Three.h"
#include "S47Web.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#include <limits>

DEFINE_LOG_CATEGORY_STATIC(LogS47StationShelves, Log, All);

// A named namespace, not an anonymous one: unity builds put several files in one translation unit.
namespace S47StationShelvesLocal
{
	const TCHAR* MasterName = TEXT("s47.look.GasPhoto");
	const TCHAR* StationId = TEXT("gasStation");
	const TCHAR* CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");

	TAutoConsoleVariable<float> CvShelves(TEXT("s47.look.GasPhoto.Shelves"), 1.f,
		TEXT("LOOK-PLAN L-11 (times s47.look.GasPhoto): the Caliche shop's shelves look used: crooked paper price tags along the decks, some missing; single packages knocked over, on their side or pulled askew in the gaps; overstock cartons on the gondola tops (Config/Props/gas_shop_photo.json shelves). Decoration only, nothing the stock code counts; 0..1, 0: exactly as d312."));

	// The shared master: whoever defines it first (S47StationSurfaces, S47StationExterior, S47StationLook); registered here only if none has.
	IConsoleVariable* Master()
	{
		static IConsoleVariable* Found = nullptr;
		if (!Found)
		{
			Found = IConsoleManager::Get().FindConsoleVariable(MasterName);
			if (!Found) Found = IConsoleManager::Get().RegisterConsoleVariable(MasterName, 1.f,
				TEXT("LOOK-PLAN (night 7-8 Dec): the Caliche gas station and its shop as a 1986 photograph, master 0..1 (each item has its own s47.look.GasPhoto.<item>); 0: exactly as d312."), ECVF_Default);
		}
		return Found;
	}
	double Unit(float V) { return FMath::IsFinite(V) ? FMath::Clamp(double(V), 0.0, 1.0) : 0.0; }

	FString FilePath() { return FPaths::ProjectConfigDir() / TEXT("Props") / TEXT("gas_shop_photo.json"); }
	double Num(const TSharedPtr<FJsonObject>& O, const TCHAR* K, double Default) { double D; return O->TryGetNumberField(K, D) && FMath::IsFinite(D) ? D : Default; }
	bool Nums(const TSharedPtr<FJsonObject>& O, const TCHAR* K, int32 N, double* Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!O->TryGetArrayField(K, A) || !A || A->Num() != N) return false;
		for (int32 I = 0; I < N; ++I)
		{
			const double D = (*A)[I]->AsNumber();
			if (!FMath::IsFinite(D)) return false;
			Out[I] = D;
		}
		return true;
	}
	bool Vec3(const TSharedPtr<FJsonObject>& O, const TCHAR* K, FVector& Out) { double D[3]; if (!Nums(O, K, 3, D)) return false; Out = FVector(D[0], D[1], D[2]); return true; }
	bool Vec2(const TSharedPtr<FJsonObject>& O, const TCHAR* K, FVector2D& Out) { double D[2]; if (!Nums(O, K, 2, D)) return false; Out = FVector2D(D[0], D[1]); return true; }
	FString V3(const FVector& V) { return FString::Printf(TEXT("%.3f %.3f %.3f"), V.X, V.Y, V.Z); }

	// model metres (x, height, z) over the pivot -> Unreal cm
	FVector UE(const FVector& Pivot, const FVector& Model) { return S47Three::ToUE(Pivot + Model); }
	FVector NormalUE(const FVector2D& N) { return FVector(N.X, N.Y, 0).GetSafeNormal(); }
	bool AxisAligned(const FVector2D& N) { return (FMath::IsNearlyEqual(FMath::Abs(N.X), 1.0, 1e-6) && FMath::IsNearlyZero(N.Y, 1e-6)) || (FMath::IsNearlyEqual(FMath::Abs(N.Y), 1.0, 1e-6) && FMath::IsNearlyZero(N.X, 1e-6)); }

	// A sale product by its catalogue name (S47MidnightProducts.cpp), Count when none
	ES47Product ProductNamed(const FString& Name)
	{
		for (int32 I = 0; I < int32(ES47Product::Count); ++I)
			if (Name.Equals(S47Products::Get(ES47Product(I)).Name, ESearchCase::IgnoreCase)) return ES47Product(I);
		return ES47Product::Count;
	}
	bool IsStockLine(ES47Product P)
	{
		for (ES47Product B : S47Products::Backstock) if (B == P) return true;
		return false;
	}
	template<class T> T* Load(const FString& Path)
	{
		if (Path.Contains(TEXT("."))) return LoadObject<T>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
		FString Folder, Name;
		if (!Path.Split(TEXT("/"), &Folder, &Name, ESearchCase::CaseSensitive, ESearchDir::FromEnd)) return nullptr;
		return LoadObject<T>(nullptr, *(Path + TEXT(".") + Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	// The nearest mark to a world point (x, z), and how far inside its radius (negative: clear)
	double Intrusion(const TArray<S47StationShelves::FKeep>& Keep, const FVector2D& P, FString* Which = nullptr)
	{
		double Worst = -std::numeric_limits<double>::infinity();
		for (const S47StationShelves::FKeep& K : Keep)
		{
			const double In = K.R - FVector2D::Distance(P, K.At);
			if (In > Worst) { Worst = In; if (Which) *Which = K.Name; }
		}
		return Worst;
	}

	struct FState
	{
		TWeakObjectPtr<UStaticMeshComponent> For;
		TArray<TWeakObjectPtr<USceneComponent>> Made;
		bool bRead = false, bBuilt = false, bShown = false;
		S47StationShelves::FConfig Cfg;
	};
	FState& State() { static FState S; return S; }

	template<class T> T* NewPart(AActor* Owner, const TCHAR* Name)
	{
		T* C = NewObject<T>(Owner, MakeUniqueObjectName(Owner, T::StaticClass(), Name));
		Owner->AddInstanceComponent(C);
		C->SetMobility(EComponentMobility::Movable);
		if (USceneComponent* Root = Owner->GetRootComponent()) C->SetupAttachment(Root);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
		C->RegisterComponent();
		return C;
	}
	UInstancedStaticMeshComponent* NewBatch(AActor* Owner, const TCHAR* Name, UStaticMesh* Mesh, UMaterialInterface* Mat, bool bShadow)
	{
		UInstancedStaticMeshComponent* C = NewPart<UInstancedStaticMeshComponent>(Owner, Name);
		C->SetWorldTransform(FTransform::Identity);
		C->SetStaticMesh(Mesh);
		if (Mat) C->SetMaterial(0, Mat);
		C->SetCastShadow(bShadow);
		return C;
	}

	void Clear(FState& S)
	{
		for (const TWeakObjectPtr<USceneComponent>& W : S.Made) if (USceneComponent* C = W.Get()) C->DestroyComponent();
		S.Made.Reset();
		S.bBuilt = S.bShown = false;
	}

	void Build(FState& S, UStaticMeshComponent* Station)
	{
		using namespace S47StationShelves;
		S.bBuilt = true;
		AActor* Owner = Station->GetOwner();
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, CubePath);
		const FConfig& C = S.Cfg;
		if (!Owner || !Cube)
		{
			UE_LOG(LogS47StationShelves, Warning, TEXT("S47: station look: shelves MISSING %s; nothing placed"), !Owner ? TEXT("the station's actor") : CubePath);
			return;
		}

		// the price tags: two instanced cubes (paper, the yellow sale tags), no shadow
		UMaterialInterface* Paper = Load<UMaterialInterface>(C.Tags.Paper);
		UMaterialInterface* YellowMat = Load<UMaterialInterface>(C.Tags.Yellow);
		UInstancedStaticMeshComponent* White = NewBatch(Owner, TEXT("S47ShelfTags"), Cube, Paper, false);
		UInstancedStaticMeshComponent* Sale = NewBatch(Owner, TEXT("S47ShelfSaleTags"), Cube, YellowMat ? YellowMat : Paper, false);
		S.Made.Add(White); S.Made.Add(Sale);
		// MODEL-LIFT (S47CalicheLift): the modelled gondolas carry their own price strips, so the paper tags on their channels go in two
		// batches of their own, hidden while those gondolas show; before the import every tag stays in the two batches above, as d312
		UInstancedStaticMeshComponent* GondolaWhite = nullptr;
		UInstancedStaticMeshComponent* GondolaSale = nullptr;
		if (S47CalicheLift::Imported(S47CalicheLift::EObject::Gondola))
		{
			GondolaWhite = NewBatch(Owner, TEXT("S47ShelfTagsGondola"), Cube, Paper, false);
			GondolaSale = NewBatch(Owner, TEXT("S47ShelfSaleTagsGondola"), Cube, YellowMat ? YellowMat : Paper, false);
			S.Made.Add(GondolaWhite); S.Made.Add(GondolaSale);
			S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Gondola, GondolaWhite);
			S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Gondola, GondolaSale);
		}
		const FVector TagScale(C.Tags.SizeCm.X / 100.0, C.Tags.SizeCm.Z / 100.0, C.Tags.SizeCm.Y / 100.0);
		int32 NTags = 0, NYellow = 0, NHang = 0, NSkipped = 0;
		TArray<FTag> Tags;
		for (int32 R = 0; R < C.Runs.Num(); ++R)
		{
			const FRun& Run = C.Runs[R];
			const double Len = FVector::Distance(Run.A, Run.B);
			if (Len < .05 || !AxisAligned(Run.N)) continue;
			const FVector Dir = (Run.B - Run.A) / Len;
			const FVector AlongUE = S47Three::DirToUE(Dir).GetSafeNormal();
			const FVector NUE = NormalUE(Run.N);
			const FQuat Base = FRotationMatrix::MakeFromXY(AlongUE, NUE).ToQuat();
			const bool bOnGondola = GondolaWhite && S47CalicheLift::OnGondola(Run.A, Run.B);
			TagsAlong(C, R, Len, Tags);
			NSkipped += FMath::Max(0, FMath::FloorToInt32(Len / FMath::Max(C.Tags.Spacing, .05)) - Tags.Num());
			for (const FTag& T : Tags)
			{
				const FVector At = UE(C.Pivot, Run.A + Dir * T.T) - FVector(0, 0, T.Drop * 100.0) + NUE * (T.Out * 100.0 + C.Tags.SizeCm.Z * .5);
				const FQuat Q = Base * FQuat(FVector::YAxisVector, FMath::DegreesToRadians(T.Roll)) * FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(T.Yaw));
				(T.bYellow ? (bOnGondola ? GondolaSale : Sale) : (bOnGondola ? GondolaWhite : White))->AddInstance(FTransform(Q, At, TagScale), true);
				++NTags; NYellow += T.bYellow ? 1 : 0; NHang += FMath::Abs(T.Roll) > C.Tags.RollDeg + .01 ? 1 : 0;
			}
		}

		// the loose packages: the game's own sale meshes with their printed SKU
		int32 NLoose = 0;
		TArray<FString> Missing;
		for (const FLoose& L : C.Loose)
		{
			const ES47Product P = ProductNamed(L.Product);
			if (P == ES47Product::Count || IsStockLine(P) || !AxisAligned(L.N)) { Missing.Add(L.Product + TEXT(" (not a decorative product)")); continue; }
			const FS47SaleProduct& Item = S47Products::Get(P);
			UStaticMesh* Mesh = Load<UStaticMesh>(Item.Mesh);
			if (!Mesh) { Missing.Add(FString(Item.Mesh)); continue; }
			UStaticMeshComponent* Comp = NewPart<UStaticMeshComponent>(Owner, TEXT("S47ShelfLoose"));
			Comp->SetStaticMesh(Mesh);
			const FBox Box = Mesh->GetBoundingBox();
			const FVector Scale = Item.SizeCm / Box.GetSize().ComponentMax(FVector(.01));
			const FQuat Q = PoseOf(L.N, L.Yaw, L.Tilt, L.Lean);
			const FVector Loc = PlaceOnDeck(Q, Box.GetCenter() * Scale, Box.GetExtent() * Scale, UE(C.Pivot, L.At), NormalUE(L.N), L.Inset * 100.0);
			Comp->SetWorldTransform(FTransform(Q, Loc, Scale));
			S47MidnightPackaging::Print(Comp, P);
			S.Made.Add(Comp);
			++NLoose;
		}

		// the overstock cartons and a band of tape over each
		UInstancedStaticMeshComponent* Cartons = NewBatch(Owner, TEXT("S47ShelfCartons"), Cube, Load<UMaterialInterface>(C.CartonMaterial), true);
		UInstancedStaticMeshComponent* Tape = NewBatch(Owner, TEXT("S47ShelfCartonTape"), Cube, Load<UMaterialInterface>(C.TapeMaterial), false);
		S.Made.Add(Cartons); S.Made.Add(Tape);
		for (const FCarton& K : C.Cartons)
		{
			const FQuat Q(FVector::ZAxisVector, FMath::DegreesToRadians(K.Yaw));
			const FVector Bottom = UE(C.Pivot, K.At);
			Cartons->AddInstance(FTransform(Q, Bottom + FVector(0, 0, K.SizeCm.Z * .5), K.SizeCm / 100.0), true);
			Tape->AddInstance(FTransform(Q, Bottom + FVector(0, 0, K.SizeCm.Z + .1), FVector(K.SizeCm.X * .98, 5.0, .2) / 100.0), true);
		}

		UE_LOG(LogS47StationShelves, Display, TEXT("S47: station look: shelves built on %s: %d price tags on %d channels (%d yellow, %d hanging, about %d left out; paper %s, sale %s), %d of %d loose packages%s%s, %d overstock cartons (%s, tape %s); pivot %s; nothing within %d marks' keep-clear, no collision"),
			Station->GetStaticMesh() ? *Station->GetStaticMesh()->GetName() : TEXT("no mesh"), NTags, C.Runs.Num(), NYellow, NHang, NSkipped,
			Paper ? *Paper->GetName() : TEXT("MISSING"), YellowMat ? *YellowMat->GetName() : TEXT("MISSING (paper)"), NLoose, C.Loose.Num(),
			Missing.Num() ? TEXT(", MISSING ") : TEXT(""), *FString::Join(Missing, TEXT(", ")), C.Cartons.Num(),
			Cartons->GetMaterial(0) ? *Cartons->GetMaterial(0)->GetName() : TEXT("MISSING"), Tape->GetMaterial(0) ? *Tape->GetMaterial(0)->GetName() : TEXT("MISSING"),
			*V3(C.Pivot), C.Keep.Num());
	}

	void SetShown(FState& S, bool bShow)
	{
		for (const TWeakObjectPtr<USceneComponent>& W : S.Made) if (USceneComponent* C = W.Get()) C->SetVisibility(bShow);
		S.bShown = bShow;
	}
}
namespace S47ShelfL = S47StationShelvesLocal;

S47StationShelves::FConfig S47StationShelves::FConfig::Defaults()
{
	FConfig C;
	// world metres (x, z) of the Night Shift marks on the sales floor (S47MidnightStation.cpp: the aim points)
	auto Mark = [&C](const TCHAR* Name, double X, double Z) { FKeep K; K.Name = Name; K.At = FVector2D(X, Z); C.Keep.Add(K); };
	Mark(TEXT("stock display (ShelfCola, ShelfCrackers, ShelfBatteries)"), 7977.62, 2072.95);
	Mark(TEXT("Litter"), 7978.2, 2068.45);
	Mark(TEXT("TokenShelf"), 7976.9, 2069.55);
	Mark(TEXT("ShelfVisit"), 7977.9, 2069.75);
	Mark(TEXT("reserve bin"), 7979.09, 2072.02);
	Mark(TEXT("FleetCase"), 7979.85, 2074.7);
	Mark(TEXT("TokenBin"), 7977.4, 2076.7);
	return C;
}

bool S47StationShelves::ReadFile(FConfig& Out, FString* Error)
{
	auto Fail = [&](const FString& Why) { if (Error) *Error = Why; return false; };
	Out = FConfig::Defaults();
	FString Text;
	TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(Text, *S47ShelfL::FilePath())) return Fail(TEXT("no Config/Props/gas_shop_photo.json"));
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), J) || !J.IsValid()) return Fail(TEXT("gas_shop_photo.json does not read"));
	S47ShelfL::Vec3(J, TEXT("pivot"), Out.Pivot);
	const TSharedPtr<FJsonObject>* Sh = nullptr;
	if (!J->TryGetObjectField(TEXT("shelves"), Sh) || !Sh || !Sh->IsValid()) return Fail(TEXT("gas_shop_photo.json has no \"shelves\" block"));
	const TSharedPtr<FJsonObject>& O = *Sh;
	Out.Seed = int32(S47ShelfL::Num(O, TEXT("seed"), Out.Seed));
	const TSharedPtr<FJsonObject>* Tg = nullptr;
	if (O->TryGetObjectField(TEXT("tags"), Tg) && Tg && Tg->IsValid())
	{
		FTagLook& T = Out.Tags;
		S47ShelfL::Vec3(*Tg, TEXT("size_cm"), T.SizeCm);
		T.Spacing = S47ShelfL::Num(*Tg, TEXT("spacing"), T.Spacing);
		T.SpacingJitter = S47ShelfL::Num(*Tg, TEXT("spacing_jitter"), T.SpacingJitter);
		T.Skip = S47ShelfL::Num(*Tg, TEXT("skip"), T.Skip);
		T.RollDeg = S47ShelfL::Num(*Tg, TEXT("roll_deg"), T.RollDeg);
		T.YawDeg = S47ShelfL::Num(*Tg, TEXT("yaw_deg"), T.YawDeg);
		T.HangShare = S47ShelfL::Num(*Tg, TEXT("hang_share"), T.HangShare);
		T.HangDeg = S47ShelfL::Num(*Tg, TEXT("hang_deg"), T.HangDeg);
		T.DropCm = S47ShelfL::Num(*Tg, TEXT("drop_cm"), T.DropCm);
		T.YellowShare = S47ShelfL::Num(*Tg, TEXT("yellow_share"), T.YellowShare);
		(*Tg)->TryGetStringField(TEXT("paper"), T.Paper);
		(*Tg)->TryGetStringField(TEXT("yellow"), T.Yellow);
	}
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	if (O->TryGetArrayField(TEXT("runs"), A) && A)
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			const TSharedPtr<FJsonObject>* E = nullptr;
			FRun R;
			if (V->TryGetObject(E) && E && S47ShelfL::Vec3(*E, TEXT("a"), R.A) && S47ShelfL::Vec3(*E, TEXT("b"), R.B) && S47ShelfL::Vec2(*E, TEXT("n"), R.N)) Out.Runs.Add(R);
		}
	if (O->TryGetArrayField(TEXT("loose"), A) && A)
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			const TSharedPtr<FJsonObject>* E = nullptr;
			FLoose L;
			if (!V->TryGetObject(E) || !E || !(*E)->TryGetStringField(TEXT("product"), L.Product) || !S47ShelfL::Vec3(*E, TEXT("at"), L.At) || !S47ShelfL::Vec2(*E, TEXT("n"), L.N)) continue;
			L.Yaw = S47ShelfL::Num(*E, TEXT("yaw"), 0); L.Tilt = S47ShelfL::Num(*E, TEXT("tilt"), 0); L.Lean = S47ShelfL::Num(*E, TEXT("lean"), 0);
			L.Inset = S47ShelfL::Num(*E, TEXT("inset"), L.Inset); L.RoomCm = S47ShelfL::Num(*E, TEXT("room_cm"), 0);
			Out.Loose.Add(L);
		}
	const TSharedPtr<FJsonObject>* Ct = nullptr;
	if (O->TryGetObjectField(TEXT("cartons"), Ct) && Ct && Ct->IsValid())
	{
		(*Ct)->TryGetStringField(TEXT("material"), Out.CartonMaterial);
		(*Ct)->TryGetStringField(TEXT("tape"), Out.TapeMaterial);
		if ((*Ct)->TryGetArrayField(TEXT("items"), A) && A)
			for (const TSharedPtr<FJsonValue>& V : *A)
			{
				const TSharedPtr<FJsonObject>* E = nullptr;
				FCarton K;
				if (V->TryGetObject(E) && E && S47ShelfL::Vec3(*E, TEXT("at"), K.At) && S47ShelfL::Vec3(*E, TEXT("size_cm"), K.SizeCm)) { K.Yaw = S47ShelfL::Num(*E, TEXT("yaw"), 0); Out.Cartons.Add(K); }
			}
	}
	if (O->TryGetArrayField(TEXT("keep_clear"), A) && A && A->Num())
	{
		TArray<FKeep> Keep;
		for (const TSharedPtr<FJsonValue>& V : *A)
		{
			const TSharedPtr<FJsonObject>* E = nullptr;
			FKeep K;
			if (V->TryGetObject(E) && E && S47ShelfL::Vec2(*E, TEXT("at"), K.At)) { (*E)->TryGetStringField(TEXT("name"), K.Name); K.R = S47ShelfL::Num(*E, TEXT("r"), K.R); Keep.Add(K); }
		}
		// the file's marks over the defaults' (the defaults' stay: a file can add marks, never drop the stock display's)
		for (const FKeep& K : Keep)
		{
			FKeep* Same = Out.Keep.FindByPredicate([&K](const FKeep& D) { return FVector2D::Distance(D.At, K.At) < .01; });
			if (Same) Same->R = FMath::Max(Same->R, K.R);
			else Out.Keep.Add(K);
		}
	}
	return true;
}

double S47StationShelves::StrengthOf(float MasterValue, float ShelvesValue)
{
	return S47ShelfL::Unit(MasterValue) * S47ShelfL::Unit(ShelvesValue);
}

double S47StationShelves::Strength()
{
	const IConsoleVariable* V = S47ShelfL::Master();
	return StrengthOf(V ? V->GetFloat() : 1.f, S47ShelfL::CvShelves.GetValueOnGameThread());
}

void S47StationShelves::TagsAlong(const FConfig& C, int32 RunIndex, double Length, TArray<FTag>& Out)
{
	Out.Reset();
	const FTagLook& L = C.Tags;
	const double Half = L.SizeCm.X / 200.0;
	const double Step = FMath::Max(L.Spacing, .05);
	if (!(Length > 2 * Half)) return;
	FRandomStream R(C.Seed * 7919 + RunIndex * 104729 + 17);
	auto Signed = [&R]() { return 2.0 * R.FRand() - 1.0; };
	double T = Half + R.FRand() * Step * .5;
	while (T <= Length - Half)
	{
		FTag G;
		G.T = T;
		const bool bSkip = R.FRand() < L.Skip;
		const bool bHang = R.FRand() < L.HangShare;
		G.Roll = bHang ? (R.FRand() < .5 ? -L.HangDeg : L.HangDeg) : Signed() * L.RollDeg;
		G.Yaw = Signed() * L.YawDeg;
		G.Drop = (bHang ? L.DropCm * 2.0 : FMath::Max(0.0, Signed()) * L.DropCm) / 100.0;
		G.Out = R.FRand() * .0008;
		G.bYellow = R.FRand() < L.YellowShare;
		if (!bSkip) Out.Add(G);
		T += Step * (1.0 + Signed() * FMath::Clamp(L.SpacingJitter, 0.0, .8));
	}
}

FQuat S47StationShelves::PoseOf(const FVector2D& N, double Yaw, double Tilt, double Lean)
{
	// the sale meshes print on local -Y (S47MidnightStation's stock display turns them 90 degrees to face +X): -Y -> N is a yaw of atan2(N.x, -N.z)
	const double Face = FMath::RadiansToDegrees(FMath::Atan2(N.X, -N.Y));
	return FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(Face + Yaw)) * FQuat(FVector::YAxisVector, FMath::DegreesToRadians(Lean))
		* FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-Tilt));
}

FVector S47StationShelves::PlaceOnDeck(const FQuat& Q, const FVector& LocalCentre, const FVector& LocalHalf, const FVector& Front, const FVector& NUE, double InsetCm, FVector* HalfOut)
{
	const FVector Hw = Q.RotateVector(FVector(LocalHalf.X, 0, 0)).GetAbs() + Q.RotateVector(FVector(0, LocalHalf.Y, 0)).GetAbs() + Q.RotateVector(FVector(0, 0, LocalHalf.Z)).GetAbs();
	const double Hn = Hw.X * FMath::Abs(NUE.X) + Hw.Y * FMath::Abs(NUE.Y);
	const FVector Centre = Front - NUE * (InsetCm + Hn) + FVector(0, 0, Hw.Z);
	if (HalfOut) *HalfOut = Hw;
	return Centre - Q.RotateVector(LocalCentre);
}

bool S47StationShelves::Toggle()
{
	const bool bOn = S47ShelfL::CvShelves.GetValueOnGameThread() < .5f;
	S47ShelfL::CvShelves->Set(bOn ? 1.f : 0.f, ECVF_SetByConsole);
	return bOn;
}

void S47StationShelves::Step(US47Main* M)
{
	if (!M) return;
	S47ShelfL::FState& S = S47ShelfL::State();
	UStaticMeshComponent* Station = AS47Props::PlacedMesh(S47ShelfL::StationId);
	const UWorld* World = M->Web.Get() ? M->Web->GetWorld() : (Station ? Station->GetWorld() : M->GetWorld());
	if (!S47CountyMap::IsFuelOrigin(World))
	{
		S47ShelfL::Clear(S);
		S.For.Reset();
		return;
	}
	if (!Station) return;
	const bool bFree = S47OneStation::LookDrawn(M); // ONE-STATION-20261208 (s47.look.OneStation.Gate): every mode; 0 Freeform or the Night Shift, as before
	const double K = bFree ? Strength() : 0.0;
	if (S.For.Get() != Station)
	{
		S47ShelfL::Clear(S);
		S.For = Station;
	}
	const bool bWant = K > 0;
	if (bWant && !S.bBuilt)
	{
		if (!S.bRead)
		{
			S.bRead = true;
			FString Error;
			if (!ReadFile(S.Cfg, &Error)) UE_LOG(LogS47StationShelves, Warning, TEXT("S47: station look: shelves: %s; nothing to place"), *Error);
		}
		S47ShelfL::Build(S, Station);
		S.bShown = true;
		return;
	}
	if (S.bBuilt && bWant != S.bShown)
	{
		S47ShelfL::SetShown(S, bWant);
		UE_LOG(LogS47StationShelves, Display, TEXT("S47: station look: shelves %s (s47.look.GasPhoto x .Shelves = %.2f): %d parts"), bWant ? TEXT("shown") : TEXT("hidden, the shelves exactly as d312"), K, S.Made.Num());
	}
}

bool S47StationShelves::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	auto Check = [&](bool b, const FString& What) { Lines.Add(FString::Printf(TEXT("%s station shelves: %s"), b ? TEXT("PASS") : TEXT("FAIL"), *What)); bOk &= b; };

	// the switches
	const float NaN = std::numeric_limits<float>::quiet_NaN();
	Check(StrengthOf(1, 1) == 1 && StrengthOf(0, 1) == 0 && StrengthOf(1, 0) == 0 && StrengthOf(.5f, .5f) == .25 && StrengthOf(NaN, 1) == 0 && StrengthOf(2, -1) == 0,
		TEXT("switches: s47.look.GasPhoto times .Shelves, 0 at either 0, clamped, NaN 0"));

	// the tags: deterministic, inside the run, in their bounds, roughly the share asked for
	FConfig C = FConfig::Defaults();
	TArray<FTag> A, B;
	TagsAlong(C, 3, 1.77, A);
	TagsAlong(C, 3, 1.77, B);
	bool bSame = A.Num() == B.Num() && A.Num() > 0, bInside = true, bBounds = true;
	for (int32 I = 0; I < A.Num(); ++I)
	{
		if (bSame && (A[I].T != B[I].T || A[I].Roll != B[I].Roll)) bSame = false;
		bInside &= A[I].T >= C.Tags.SizeCm.X / 200.0 - 1e-9 && A[I].T <= 1.77 - C.Tags.SizeCm.X / 200.0 + 1e-9 && (I == 0 || A[I].T > A[I - 1].T);
		bBounds &= (FMath::Abs(A[I].Roll) <= C.Tags.RollDeg + 1e-9 || FMath::IsNearlyEqual(FMath::Abs(A[I].Roll), C.Tags.HangDeg)) && FMath::Abs(A[I].Yaw) <= C.Tags.YawDeg + 1e-9
			&& A[I].Drop >= 0 && A[I].Drop <= C.Tags.DropCm * .02 + 1e-9 && A[I].Out >= 0 && A[I].Out < .001;
	}
	int32 NAll = 0, NSlant = 0;
	for (int32 R = 0; R < 40; ++R)
	{
		TagsAlong(C, R, 1.77, B);
		NAll += B.Num();
		for (const FTag& T : B) NSlant += FMath::Abs(T.Roll) > .5 ? 1 : 0;
	}
	const double Expected = 40 * 1.77 / C.Tags.Spacing * (1 - C.Tags.Skip);
	Check(bSame && bInside && bBounds && NAll > Expected * .75 && NAll < Expected * 1.25 && NSlant > NAll / 2,
		FString::Printf(TEXT("tags: the same for the same seed, inside the run and in order, roll within %.1f (or hanging at %.0f), yaw within %.1f, drop under %.1f cm; %d over 40 runs of 1.77 m (expected about %.0f), %d visibly crooked"),
			C.Tags.RollDeg, C.Tags.HangDeg, C.Tags.YawDeg, C.Tags.DropCm * 2, NAll, Expected, NSlant));
	TagsAlong(C, 0, .03, B);
	Check(B.Num() == 0, TEXT("tags: none on a run shorter than a tag"));

	// the poses: print toward the aisle; on its back the print up and the top away from the aisle
	const FVector2D Ns[] = { FVector2D(0, -1), FVector2D(0, 1), FVector2D(1, 0), FVector2D(-1, 0) };
	bool bFace = true, bBack = true;
	for (const FVector2D& N : Ns)
	{
		const FVector NU = S47ShelfL::NormalUE(N);
		bFace &= PoseOf(N, 0, 0, 0).RotateVector(-FVector::YAxisVector).Equals(NU, 1e-6);
		const FQuat Down = PoseOf(N, 0, 90, 0);
		bBack &= Down.RotateVector(-FVector::YAxisVector).Equals(FVector::UpVector, 1e-6) && Down.RotateVector(FVector::UpVector).Equals(-NU, 1e-6);
	}
	Check(bFace && bBack && PoseOf(FVector2D(1, 0), 0, 0, 0).RotateVector(-FVector::YAxisVector).Equals(FVector::XAxisVector, 1e-6),
		TEXT("poses: the print (local -Y) faces the aisle (as the stock display's 90 degree turn to +X), tipped back 90 the print faces up and the top points away from the aisle"));

	// the placement: the rotated box stands on the deck, its front face at the inset, centred on the gap
	bool bPlace = true;
	const FVector Front(100, 200, 50), LocalC(1, -2, 6.5), LocalH(4.5, 2, 6.5);
	const double Poses[][3] = { { 0, 0, 0 }, { 22, 90, 0 }, { -14, 0, 9 }, { 70, 90, 0 } };
	for (const FVector2D& N : Ns)
		for (const auto& P : Poses)
		{
			const FQuat Q = PoseOf(N, P[0], P[1], P[2]);
			const FVector NU = S47ShelfL::NormalUE(N);
			FVector Hw;
			const FVector L = PlaceOnDeck(Q, LocalC, LocalH, Front, NU, 1.0, &Hw);
			FBox World(ForceInit);
			for (int32 I = 0; I < 8; ++I)
				World += L + Q.RotateVector(LocalC + FVector(I & 1 ? LocalH.X : -LocalH.X, I & 2 ? LocalH.Y : -LocalH.Y, I & 4 ? LocalH.Z : -LocalH.Z));
			const FVector Along(FMath::Abs(NU.Y), FMath::Abs(NU.X), 0);
			const double FrontFace = FVector::DotProduct(NU, World.GetCenter()) + FVector::DotProduct(Hw, NU.GetAbs());
			bPlace &= FMath::IsNearlyEqual(World.Min.Z, Front.Z, 1e-6) && FMath::IsNearlyEqual(FrontFace, FVector::DotProduct(NU, Front) - 1.0, 1e-6)
				&& FMath::IsNearlyEqual(FVector::DotProduct(Along, World.GetCenter()), FVector::DotProduct(Along, Front), 1e-6) && World.GetExtent().Equals(Hw, 1e-6);
		}
	Check(bPlace, TEXT("placement: every pose's rotated box on the deck's top, its aisle face 1 cm behind the edge, centred on the gap, four facings"));

	// the file
	FConfig F;
	FString Error;
	const bool bFile = ReadFile(F, &Error);
	Check(bFile && F.Runs.Num() >= 20 && F.Loose.Num() >= 4 && F.Cartons.Num() >= 2,
		bFile ? FString::Printf(TEXT("gas_shop_photo.json shelves read: %d channels, %d loose packages, %d cartons, %d marks kept clear"), F.Runs.Num(), F.Loose.Num(), F.Cartons.Num(), F.Keep.Num()) : Error);
	if (!bFile) return bOk;
	const FVector2D P0(F.Pivot.X, F.Pivot.Z);
	bool bRunsClear = true, bRunsOk = true;
	FString Hit;
	for (const FRun& R : F.Runs)
	{
		bRunsOk &= S47ShelfL::AxisAligned(R.N) && FVector::Distance(R.A, R.B) < 6 && FMath::IsNearlyEqual(R.A.Y, R.B.Y, 1e-6) && R.A.Y > 1.5 && R.A.Y < 3.2;
		for (int32 I = 0; I <= 10; ++I)
		{
			const FVector P = FMath::Lerp(R.A, R.B, I / 10.0);
			FString Which;
			if (S47ShelfL::Intrusion(F.Keep, P0 + FVector2D(P.X, P.Z), &Which) > 0) { bRunsClear = false; Hit = Which; }
		}
	}
	Check(bRunsOk && bRunsClear, FString::Printf(TEXT("runs: axis-aligned on a deck's channel (1.5 to 3.2 m over the model's origin), none within a mark's keep-clear%s%s"), Hit.IsEmpty() ? TEXT("") : TEXT(": "), *Hit));
	bool bProducts = true, bFit = true, bLooseClear = true;
	TArray<FString> Said;
	for (const FLoose& L : F.Loose)
	{
		const ES47Product P = S47ShelfL::ProductNamed(L.Product);
		const bool bKnown = P != ES47Product::Count && !S47ShelfL::IsStockLine(P) && !S47Products::Get(P).bLayFlat && S47ShelfL::AxisAligned(L.N);
		bProducts &= bKnown;
		if (!bKnown) { Said.Add(L.Product + TEXT(" not a decorative sale product")); continue; }
		const FVector Size = S47Products::Get(P).SizeCm;
		FVector Hw;
		const FQuat Q = PoseOf(L.N, L.Yaw, L.Tilt, L.Lean);
		const FVector NU = S47ShelfL::NormalUE(L.N);
		PlaceOnDeck(Q, FVector::ZeroVector, Size * .5, FVector::ZeroVector, NU, 0, &Hw);
		const double AlongCm = 2 * (Hw.X * FMath::Abs(NU.Y) + Hw.Y * FMath::Abs(NU.X));
		const bool bIn = L.RoomCm > 0 && AlongCm <= L.RoomCm - .5;
		bFit &= bIn;
		FString Which;
		const bool bClear = S47ShelfL::Intrusion(F.Keep, P0 + FVector2D(L.At.X, L.At.Z), &Which) <= 0;
		bLooseClear &= bClear;
		Said.Add(FString::Printf(TEXT("%s %.1f of %.1f cm%s%s"), *L.Product, AlongCm, L.RoomCm, bClear ? TEXT("") : TEXT(" near "), bClear ? TEXT("") : *Which));
	}
	Check(bProducts && bFit && bLooseClear, FString::Printf(TEXT("loose packages: sale products other than the three stock lines, each fitting its gap, clear of the marks (%s)"), *FString::Join(Said, TEXT("; "))));
	bool bCartons = true;
	for (const FCarton& K : F.Cartons)
	{
		FString Which;
		bCartons &= S47ShelfL::Intrusion(F.Keep, P0 + FVector2D(K.At.X, K.At.Z), &Which) + FMath::Max(K.SizeCm.X, K.SizeCm.Y) / 200.0 <= 0 && K.SizeCm.GetMin() > 5 && K.SizeCm.GetMax() < 60;
	}
	Check(bCartons, TEXT("cartons: 5 to 60 cm, each with its whole footprint clear of the marks"));
	bool bStock = false;
	for (const FKeep& K : F.Keep) bStock |= FVector2D::Distance(K.At, FVector2D(7977.62, 2072.95)) < .01 && K.R >= .4;
	Check(bStock, TEXT("the stock display's mark (ShelfCola/Crackers/Batteries at 7977.62, 2072.95) is kept clear"));
	Lines.Add(FString::Printf(TEXT("PASS station shelves: drawn now at %.2f"), Strength()));
	return bOk;
}
