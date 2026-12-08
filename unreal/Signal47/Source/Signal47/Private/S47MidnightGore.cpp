#include "S47MidnightGore.h"
#include "S47CameraMoment.h"
#include "S47FxPass.h"
#include "S47Main.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47Three.h"
#include "S47Audio.h"
#include "S47Obj.h"
#include "S47MidnightTraffic.h" // D320: marks skip the traffic cars
#include "Components/SkinnedMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/DecalComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MidnightGore, Log, All);

// S2 GORE (round 3, 8 Dec). See S47MidnightGore.h for what it does and the budget.
namespace S47MidnightGoreLocal
{
	TAutoConsoleVariable<int32> CVarGore(TEXT("s47.caliche.Gore"),1,
		TEXT("S2 gore: 1 blood that stays the whole night (shots at the till, the hunter hit, the clerk struck, the change at the counter), ")
		TEXT("a bleeding clerk's trail the hunter follows, prints, a body left on the tile, the mop for every patch and a cleaning charge at closing; ")
		TEXT("locals stop in the doorway at blood, copies walk through it. 0 as d318 exactly. Read each time."));
	TAutoConsoleVariable<int32> CVarGoreLevel(TEXT("s47.caliche.GoreLevel"),3,
		TEXT("S2 gore level: 1 tame (small brown stains, no body, no spatter on the lens, no pieces), 2 full, 3 absurd (tonight's default). Read each time."));

	TAutoConsoleVariable<int32> CVarCarryBodies(TEXT("s47.caliche.CarryBodies"),1,
		TEXT("Night Shift, Tom 8 Dec: 1 a body shot down at the till can be rolled up, carried and thrown into the refuse container like the turned one's skin; one left in the shop at closing counts as before. 0: d319, it stays on the tile. Read each time."));
	TAutoConsoleVariable<int32> CVarMopWater(TEXT("s47.caliche.MopWater"),1,
		TEXT("Night Shift, Tom 8 Dec: 1 the mop water turns dirty after three patches and mops at half speed until it is changed at a washroom sink; 0: d319, the water never runs out. Read each time."));
	TAutoConsoleVariable<int32> CVarGoreDecals(TEXT("s47.caliche.GoreDecals"),1,
		TEXT("S2 gore: 1 marks are decals on M_S47_BloodDecal when Tools/fx/import_gore.py has made it; 0 always the flattened drops on M_Web_Lit_Opaque (tonight's look). Read for each new mark."));
	// Niagara made by Tools/fx/import_gore.py; absent, the code drops and marks below are the whole effect.
	const TCHAR* const BurstPath=TEXT("/Game/Signal47/FX/NS_S47_BloodBurst.NS_S47_BloodBurst");
	const TCHAR* const DripPath=TEXT("/Game/Signal47/FX/NS_S47_BloodDrip.NS_S47_BloodDrip");
	const TCHAR* const DecalPath=TEXT("/Game/Signal47/FX/M_S47_BloodDecal.M_S47_BloodDecal");
	const TCHAR* const LitPath=TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque");
	const TCHAR* const SpherePath=TEXT("/Engine/BasicShapes/Sphere.Sphere");
	constexpr int32 MaskSize=64;
	// fresh blood, a copy's black-green, level 1's small brown stain; dried blood toward the morning
	const FLinearColor Fresh(.075f,.004f,.003f), CopyInk(.008f,.022f,.006f), Brown(.06f,.025f,.012f), Dried(.03f,.006f,.004f);

	// What the shop shows of a mark colour: the dark fresh red (.075) and the copy's black-green read as black under the tubes.
	// Red x2.6, green-dominant x5.2: the same lift M_S47_BloodDecal (Tools/fx/import_gore.py) gives the decals.
	FLinearColor Wet(const FLinearColor& C)
	{
		const float K=FMath::Lerp(2.6f,5.2f,FMath::Clamp((C.G-C.R)*60.f,0.f,1.f));
		return FLinearColor(C.R*K,C.G*K,C.B*K,1.f);
	}

	uint32 Hash(uint32 X)
	{
		X^=X>>16; X*=0x7feb352dU; X^=X>>15; X*=0x846ca68bU; X^=X>>16;
		return X;
	}
	double Unit(uint32 Seed,int32 I) { return double(Hash(Seed*9781u+uint32(I)*6271u+17u)&0xFFFFFF)/double(0x1000000); }
	FString Money(int32 Cents) { return FString::Printf(TEXT("$%d.%02d"),Cents/100,Cents%100); }
	FVector2D XZ(const FVector& V) { return {V.X,V.Z}; }
	FVector2D UEToXZ(const FVector& U) { return {U.X/100.,U.Y/100.}; }
	template<class T> T* Load(const TCHAR* Path) { return LoadObject<T>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet); }
}
namespace SGL=S47MidnightGoreLocal;

// ---------- switches and pure parts ----------

bool FS47MidnightGore::On() { return SGL::CVarGore.GetValueOnGameThread()!=0; }
bool FS47MidnightGore::MopWaterOn() { return On() && SGL::CVarMopWater.GetValueOnGameThread()!=0; }
void FS47MidnightGore::FreshWater()
{
	PatchesOnWater=0; bDirtyWater=false;
	UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore mop water changed at the washroom sink"));
}
void FS47MidnightGore::MopWaterSelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	Check(MopTime(false,true)==MopSeconds && MopTime(true,true)==MopSeconds*DirtyMopFactor && MopTime(true,false)==MopSeconds && PatchesPerBucket>=2,
		TEXT("Caliche gore: dirty mop water doubles a patch's time with the switch on, never off; clean water as before"));
}
bool FS47MidnightGore::CarryBodiesOn() { return On() && SGL::CVarCarryBodies.GetValueOnGameThread()!=0; }
int32 FS47MidnightGore::Level() { return On() ? FMath::Clamp(SGL::CVarGoreLevel.GetValueOnGameThread(),1,3) : 0; }

FS47MidnightGore::FPlan FS47MidnightGore::Plan(int32 InLevel,bool bLowTier,double Scale)
{
	FPlan P;
	if(InLevel<=0) return P;
	const double K=FMath::Clamp(Scale,.2,2.5);
	switch(FMath::Clamp(InLevel,1,3))
	{
	case 1: P.Spray=40; P.Drops=20; P.Traces=6; P.Flying=0; P.MinCm=5; P.MaxCm=14; P.SpeedMs=3.5; P.ConeDeg=25; break;
	case 2: P.Spray=260; P.Drops=120; P.Mist=18; P.Traces=12; P.Flying=10; P.MinCm=9; P.MaxCm=32; P.SpeedMs=5.5; P.ConeDeg=35;
		P.bLens=P.bBody=P.bSnap=true; break;
	default: P.Spray=650; P.Drops=300; P.Mist=36; P.Chunks=16; P.Traces=16; P.Flying=22; P.MinCm=14; P.MaxCm=55; P.SpeedMs=7.; P.ConeDeg=42;
		P.bLens=P.bBody=P.bSnap=true; break;
	}
	const double Share=(bLowTier ? .5 : 1.)*FMath::Min(K,1.6);
	P.Spray=FMath::RoundToInt(P.Spray*Share); P.Drops=FMath::RoundToInt(P.Drops*Share);
	P.Mist=FMath::RoundToInt(P.Mist*Share); P.Chunks=FMath::RoundToInt(P.Chunks*Share);
	P.Flying=FMath::Clamp(FMath::RoundToInt(P.Flying*Share),0,MaxFlying);
	P.Traces=FMath::Clamp(FMath::RoundToInt(P.Traces*FMath::Min(1.,.5+.5*K)),InLevel>0 ? 3 : 0,16);
	P.MaxCm*=FMath::Clamp(.6+.4*K,.6,1.4);
	// the budget is the ceiling whatever the scale: spray gives way first
	const int32 Cap=MaxParticles[FMath::Clamp(InLevel,0,3)]/(bLowTier ? 2 : 1);
	const int32 Over=P.Spray+P.Drops+P.Mist+P.Chunks-Cap;
	if(Over>0) P.Spray=FMath::Max(0,P.Spray-Over);
	return P;
}

FLinearColor FS47MidnightGore::MarkColor(bool bCopy,double AgeK,int32 InLevel)
{
	if(InLevel<=1) return SGL::Brown;
	if(bCopy) return SGL::CopyInk;
	return FMath::Lerp(SGL::Fresh,SGL::Dried,float(FMath::Clamp(AgeK,0.,1.)));
}

FVector FS47MidnightGore::ConeDir(const FVector& Dir,double ConeDeg,uint32 Seed,int32 I)
{
	const FVector D=Dir.GetSafeNormal(UE_SMALL_NUMBER,FVector::ForwardVector);
	const FVector A=FVector::CrossProduct(D,FMath::Abs(D.Z)<.9 ? FVector::UpVector : FVector::ForwardVector).GetSafeNormal();
	const FVector B=FVector::CrossProduct(D,A);
	const double Turn=SGL::Unit(Seed,I*3)*UE_TWO_PI;
	const double Off=FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(ConeDeg,0.,80.)))*FMath::Sqrt(SGL::Unit(Seed,I*3+1));
	return (D+(A*FMath::Cos(Turn)+B*FMath::Sin(Turn))*Off).GetSafeNormal();
}

void FS47MidnightGore::SelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	bool Budget=true, Tame=true, Ramp=true;
	for(int32 L=1;L<=3;++L) for(bool bLow:{false,true}) for(double Scale:{.3,1.,2.5})
	{
		const FPlan P=Plan(L,bLow,Scale);
		Budget&=P.Spray+P.Drops+P.Mist+P.Chunks<=MaxParticles[L]/(bLow ? 2 : 1) && P.Flying<=MaxFlying && P.Traces<=16 && P.Traces>=3;
		if(L==1) Tame&=!P.bLens && !P.bBody && !P.bSnap && P.Chunks==0 && P.Flying==0 && P.Mist==0 && P.MaxCm<=14.*1.4;
	}
	const FPlan L1=Plan(1,false,1.), L2=Plan(2,false,1.), L3=Plan(3,false,1.), L3Low=Plan(3,true,1.);
	Ramp&=L1.Spray<L2.Spray && L2.Spray<=L3.Spray && L1.MaxCm<L2.MaxCm && L2.MaxCm<L3.MaxCm && L3.Chunks>0 && L2.Chunks==0
		&& L3Low.Spray+L3Low.Drops+L3Low.Mist+L3Low.Chunks<L3.Spray+L3.Drops+L3.Mist+L3.Chunks && Plan(0,false,1.).Traces==0;
	Check(Budget,TEXT("Caliche gore: every level and scale keeps the particle, droplet and trace budget (Low halves it)"));
	Check(Tame,TEXT("Caliche gore: level 1 is tame (no lens spatter, body, snap, pieces, flying drops or mist; small stains)"));
	Check(Ramp,TEXT("Caliche gore: level 2 is more than 1, level 3 more than 2 and the only one with pieces; level 0 draws nothing"));
	bool Cone=true;
	for(const FVector& Dir:{FVector(1,0,0),FVector(0,0,1),FVector(.3,-.8,.2)})
		for(int32 I=0;I<64;++I)
		{
			const FVector V=ConeDir(Dir,35.,4711u,I);
			Cone&=FMath::IsNearlyEqual(V.Size(),1.,1e-6) && FVector::DotProduct(V,Dir.GetSafeNormal())>=FMath::Cos(FMath::DegreesToRadians(35.))-1e-6
				&& V.Equals(ConeDir(Dir,35.,4711u,I),1e-9);
		}
	Check(Cone,TEXT("Caliche gore: spray directions are unit, inside the cone and the same for the same seed"));
	const FVector Fall=Ballistic(FVector::ZeroVector,FVector(100,0,0),1.);
	Check(FMath::IsNearlyEqual(Fall.X,100.,1e-9) && FMath::IsNearlyEqual(Fall.Z,-490.,1e-6),TEXT("Caliche gore: a droplet falls 4.9 m in its first second"));
	Check(CleanupCents(0)==0 && CleanupCents(3)==450 && CleanupCents(-2)==0 && CleanupCents(20)==MaxCleanupCents,
		TEXT("Caliche gore: $1.50 a patch left at closing, nothing for none, never more than $4.50 a night"));
	Check(!Bleeding(50,3) && Bleeding(49,3) && !Bleeding(49,0) && !Bleeding(0,3) && Bleeding(1,1),
		TEXT("Caliche gore: the clerk bleeds below 50 health at any level, never with the switch off or once down"));
	const FLinearColor Red=MarkColor(false,0.,3), Old=MarkColor(false,1.,3), Ink=MarkColor(true,0.,3), Tan=MarkColor(false,0.,1);
	Check(Red.R>Red.G*5.f && Ink.G>Ink.R && Old.R<Red.R && Tan.Equals(MarkColor(true,0.,1)) && Tan.G>Red.G,
		TEXT("Caliche gore: red for a local, black-green for a copy, darker by morning; level 1 the same small brown for both"));
}

// ---------- life ----------

FS47MidnightGore*& FS47MidnightGore::Active() { static FS47MidnightGore* A=nullptr; return A; }
FS47MidnightGore::FS47MidnightGore() {}
FS47MidnightGore::~FS47MidnightGore() { End(); }

void FS47MidnightGore::Begin(US47Main* InMain,TFunction<void(const FString&)> InSay)
{
	End();
	M=InMain; Say=MoveTemp(InSay); bLive=IsValid(M) && M->Web && M->Player;
	if(bLive) Active()=this;
}

void FS47MidnightGore::End()
{
	if(Active()==this) Active()=nullptr;
	if(Snap.IsValid()) Snap->Stop();
	Snap.Reset();
	RestorePost();
	for(FMark& K:Marks)
	{
		if(K.Blob.IsValid()) K.Blob->DestroyComponent();
		if(K.Decal.IsValid()) K.Decal->DestroyComponent();
	}
	for(FFlying& F:Flying) if(F.Drop.IsValid()) F.Drop->DestroyComponent();
	for(FLens& L:Lens) if(L.Drop.IsValid()) L.Drop->DestroyComponent();
	for(auto& B:Bodies) if(B.IsValid()) B->DestroyComponent();
	for(auto& C:Bursts) { if(C.IsValid()) C->DestroyComponent(); C.Reset(); }
	if(Drip.IsValid()) Drip->DestroyComponent();
	Marks.Reset(); Clusters.Reset(); Flying.Reset(); Lens.Reset(); Bodies.Reset(); Drip.Reset();
	BodyState.Reset(); BodyCopy.Reset(); BodyAt.Reset(); CarriedBody=INDEX_NONE; BodiesOut=0; // PLAY-1208
	FallPending.Reset(); LastShotBodyPtr.Reset(); FellPools=0; // DEATHANIM
	PatchesOnWater=0; bDirtyWater=false;
	BodiesLocal=BodiesCopy=0; NextBurst=0; HurtK=LowK=0; bHasDrop=false; Walked=0; TrailDrops=0; ScentDrops.Reset();
	HunterSoak=VisitorSoak=0; HunterWalked=VisitorWalked=0; HunterPrints=VisitorPrints=0; bPendingCopy=bVisitorCopy=bDoorDone=false;
	DoorHold=0; DoorHolds=0; MopLeft=0; MopCluster=INDEX_NONE; Mopped=0; Spilt=0; Now=0; ScentSpent=-1.; bCharging=false;
	bLive=false; M=nullptr; Say=nullptr;
}

// ---------- the static entry for the transformation ----------

void FS47MidnightGore::Burst(UWorld* World,const FVector& Location,const FVector& Direction,bool bCopy,double Scale)
{
	FS47MidnightGore* G=Active();
	if(!On() || !G || !G->bLive || !IsValid(G->M) || !G->M->Web || G->M->Web->GetWorld()!=World) return;
	G->Splash(Location,Direction,bCopy,Scale,true);
	UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore burst %s scale %.2f level %d, clusters %d marks %d"),bCopy ? TEXT("copy") : TEXT("local"),Scale,Level(),G->ClustersLeft(),G->Marks.Num());
}

// ---------- materials and pieces ----------

UMaterialInterface* FS47MidnightGore::DecalMaterial()
{
	if(SGL::CVarGoreDecals.GetValueOnGameThread()==0) return nullptr;
	if(!bDecalLooked)
	{
		bDecalLooked=true;
		UMaterialInterface* Mi=SGL::Load<UMaterialInterface>(SGL::DecalPath);
		const UMaterial* Root=Mi ? Mi->GetMaterial() : nullptr;
		if(Root && Root->MaterialDomain==MD_DeferredDecal) DecalMat.Reset(Mi);
		UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore marks drawn as %s"),DecalMat.IsValid() ? TEXT("decals (M_S47_BloodDecal)") : TEXT("flattened drops (M_Web_Lit_Opaque; M_S47_BloodDecal absent)"));
	}
	return DecalMat.Get();
}

UTexture2D* FS47MidnightGore::Mask(uint32 Seed)
{
	// A splat drawn here, four of them: a ragged pool, satellites thrown one way and a streak. Alpha in every channel.
	const int32 I=int32(Seed%4u);
	if(Masks[I].IsValid()) return Masks[I].Get();
	UTexture2D* T=UTexture2D::CreateTransient(SGL::MaskSize,SGL::MaskSize,PF_B8G8R8A8);
	if(!T || !T->GetPlatformData() || T->GetPlatformData()->Mips.Num()==0) return nullptr;
	// sRGB like the material's default white (sampler type Color); only alpha is read, and alpha is linear either way
	T->SRGB=true; T->AddressX=T->AddressY=TA_Clamp; T->Filter=TF_Bilinear;
	TArray<FColor> Px; Px.SetNumZeroed(SGL::MaskSize*SGL::MaskSize);
	const uint32 S=1000u+uint32(I)*77u;
	const double Lobes[3]={SGL::Unit(S,1)*6.28,SGL::Unit(S,2)*6.28,SGL::Unit(S,3)*6.28};
	struct FDot { double X,Y,R; };
	TArray<FDot> Dots;
	const double Throw=SGL::Unit(S,4)*6.28;
	for(int32 D=0;D<12;++D)
	{
		const double A=Throw+(SGL::Unit(S,10+D)-.5)*1.1, Dist=.38+.55*SGL::Unit(S,30+D);
		Dots.Add({.5+.5*Dist*FMath::Cos(A),.5+.5*Dist*FMath::Sin(A),.012+.04*SGL::Unit(S,50+D)*(1.-Dist*.6)});
	}
	for(int32 Y=0;Y<SGL::MaskSize;++Y) for(int32 X=0;X<SGL::MaskSize;++X)
	{
		const double U=(X+.5)/SGL::MaskSize, V=(Y+.5)/SGL::MaskSize, Dx=U-.5, Dy=V-.5;
		const double Ang=FMath::Atan2(Dy,Dx), R=FMath::Sqrt(Dx*Dx+Dy*Dy);
		const double Edge=.26+.05*FMath::Sin(3.*Ang+Lobes[0])+.035*FMath::Sin(5.*Ang+Lobes[1])+.02*FMath::Sin(9.*Ang+Lobes[2]);
		double A=FMath::Clamp((Edge-R)*28.,0.,1.);
		for(const FDot& D:Dots)
		{
			const double Dd=FMath::Sqrt(FMath::Square(U-D.X)+FMath::Square(V-D.Y));
			A=FMath::Max(A,FMath::Clamp((D.R-Dd)*90.,0.,1.));
		}
		// the streak: thin, along the throw, fading out
		const double Along=Dx*FMath::Cos(Throw)+Dy*FMath::Sin(Throw), Across=-Dx*FMath::Sin(Throw)+Dy*FMath::Cos(Throw);
		if(Along>0. && Along<.46) A=FMath::Max(A,FMath::Clamp((.018*(1.-Along*2.)-FMath::Abs(Across))*120.,0.,1.));
		const uint8 B=uint8(FMath::RoundToInt(A*255.));
		Px[Y*SGL::MaskSize+X]=FColor(B,B,B,B);
	}
	void* Data=T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
	FMemory::Memcpy(Data,Px.GetData(),Px.Num()*sizeof(FColor));
	T->GetPlatformData()->Mips[0].BulkData.Unlock();
	T->UpdateResource();
	Masks[I].Reset(T);
	return T;
}

UMaterialInstanceDynamic* FS47MidnightGore::BlobMaterial(bool bCopy)
{
	const int32 L=Level();
	const int32 I=L<=1 ? 2 : bCopy ? 1 : 0;
	if(BlobMid[I].IsValid()) return BlobMid[I].Get();
	UMaterialInterface* Base=SGL::Load<UMaterialInterface>(SGL::LitPath);
	if(!Base || !M || !M->Web) return nullptr;
	UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(Base,M->Web.Get());
	if(!Mid) return nullptr;
	Mid->SetVectorParameterValue(TEXT("Color"),SGL::Wet(MarkColor(bCopy,0.,L)));
	Mid->SetScalarParameterValue(TEXT("Roughness"),I==2 ? .65f : .1f);
	Mid->SetScalarParameterValue(TEXT("Metalness"),0.f);
	Mid->SetScalarParameterValue(TEXT("Specular"),I==2 ? .3f : .65f);
	BlobMid[I].Reset(Mid);
	return Mid;
}

UStaticMeshComponent* FS47MidnightGore::Blob(const FVector& At,const FRotator& Rot,const FVector& SizeCm,bool bCopy)
{
	UStaticMesh* Sphere=SGL::Load<UStaticMesh>(SGL::SpherePath);
	if(!Sphere || !M || !M->Web) return nullptr;
	AS47Web* W=M->Web.Get();
	UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(W);
	W->AddInstanceComponent(C);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(W->GetRootComponent());
	C->SetStaticMesh(Sphere);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	C->SetCanEverAffectNavigation(false);
	C->RegisterComponent();
	C->SetWorldLocationAndRotation(At,Rot);
	C->SetWorldScale3D(SizeCm/100.);
	if(UMaterialInstanceDynamic* Mid=BlobMaterial(bCopy)) C->SetMaterial(0,Mid);
	return C;
}

// ---------- marks and clusters ----------

bool FS47MidnightGore::Trace(const FVector& From,const FVector& To,FVector& Point,FVector& Normal) const
{
	if(!M || !M->Web || !M->Web->GetWorld()) return false;
	// As FS47MidnightStation::VisibleSurface: past the shop's invisible collision blocks and hidden parts, and past the figures too
	// (a mark on a body would hang in the air once it walks on).
	FCollisionQueryParams Q(SCENE_QUERY_STAT(MidnightGore),true,M->Player.Get());
	FHitResult Hit;
	for(int32 I=0;I<12;++I)
	{
		if(!M->Web->GetWorld()->LineTraceSingleByChannel(Hit,From,To,ECC_Visibility,Q)) return false;
		UPrimitiveComponent* C=Hit.GetComponent();
		if(!C) return false;
		const int32 Node=M->Web->NodeOf(C);
		// (and past the instanced goods: a unit sold off the shelf would leave its mark hanging in the air; the shelf takes it)
		const bool bGoods=C->IsA<UInstancedStaticMeshComponent>() && C->GetName().StartsWith(TEXT("S47LiftGoods"));
		// D320 (S4 TRAFFIC): and past the customers' cars (no collision today; the tag keeps a mark off one that drives away)
		const bool bCar=C->ComponentHasTag(S47MidnightTraffic::CarTag());
		// D320 (S5 Restless): and past every stock package (shelf units hidden by a sale or lifted by a restless customer, carried cartons)
		const bool bPackage=C->ComponentHasTag(FName(TEXT("S47StockPackage")));
		if(!Hit.bStartPenetrating && !bGoods && !bCar && !bPackage && C->IsVisible() && !C->bHiddenInGame && !C->IsA<USkinnedMeshComponent>()
			&& (Node<0 || FS47Obj(M->Web.Get(),Node).Shown()))
		{
			Point=Hit.ImpactPoint; Normal=Hit.ImpactNormal.GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
			return true;
		}
		Q.AddIgnoredComponent(C);
	}
	return false;
}

int32 FS47MidnightGore::ClusterFor(const FVector2D& At,bool bCopy,bool bTrail)
{
	int32 Best=INDEX_NONE; double BestD=TNumericLimits<double>::Max();
	for(int32 I=0;I<Clusters.Num();++I)
	{
		const FCluster& C=Clusters[I];
		if(!C.bLive) continue;
		const double D=FVector2D::Distance(C.At,At);
		if(D<(C.bTrail || bTrail ? TrailClusterRadius : ClusterRadius) && D<BestD) { Best=I; BestD=D; }
	}
	if(Best!=INDEX_NONE) return Best;
	int32 Free=Clusters.IndexOfByPredicate([](const FCluster& C){ return !C.bLive; });
	if(Free==INDEX_NONE && Clusters.Num()<MaxClusters) Free=Clusters.AddDefaulted();
	if(Free==INDEX_NONE)
	{
		// every cluster in use: the nearest takes it
		for(int32 I=0;I<Clusters.Num();++I) { const double D=FVector2D::Distance(Clusters[I].At,At); if(D<BestD) { Best=I; BestD=D; } }
		return Best;
	}
	Clusters[Free]=FCluster{At,0,bCopy,bTrail,true,false};
	++Spilt;
	return Free;
}

void FS47MidnightGore::RemoveMark(int32 Index)
{
	if(!Marks.IsValidIndex(Index)) return;
	FMark& K=Marks[Index];
	if(K.Blob.IsValid()) K.Blob->DestroyComponent();
	if(K.Decal.IsValid()) K.Decal->DestroyComponent();
	if(Clusters.IsValidIndex(K.Cluster))
	{
		FCluster& C=Clusters[K.Cluster];
		C.Marks=FMath::Max(0,C.Marks-1);
		if(C.Marks==0) C.bLive=false;
	}
	Marks.RemoveAtSwap(Index);
}

void FS47MidnightGore::AddMark(const FVector& PointUE,const FVector& NormalUE,double SizeCm,bool bCopy,bool bTrail,uint32 Seed)
{
	if(!bLive || !M || !M->Web) return;
	const FVector2D At=SGL::UEToXZ(PointUE);
	if(Marks.Num()>=MaxMarks)
	{
		// The pool is full: the oldest trail drop or print goes first, then the oldest mark of a cluster that keeps others.
		// The last mark of a cluster is never taken, so a patch the clerk has not mopped is still there in the morning.
		int32 Victim=INDEX_NONE;
		for(int32 Pass=0;Pass<2 && Victim==INDEX_NONE;++Pass)
			for(int32 I=0;I<Marks.Num();++I)
			{
				const FMark& K=Marks[I];
				const bool bSpare=Clusters.IsValidIndex(K.Cluster) && Clusters[K.Cluster].Marks>1;
				if(!bSpare || (Pass==0 && !K.bTrail)) continue;
				if(Victim==INDEX_NONE || K.Born<Marks[Victim].Born) Victim=I;
			}
		if(Victim==INDEX_NONE) return;
		RemoveMark(Victim);
	}
	const int32 Cluster=ClusterFor(At,bCopy,bTrail);
	if(!Clusters.IsValidIndex(Cluster)) return;
	FMark K;
	K.At=PointUE; K.Cluster=Cluster; K.Born=Now; K.bCopy=bCopy; K.bTrail=bTrail;
	const double Spin=SGL::Unit(Seed,7)*360.;
	const FVector N=NormalUE.GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
	const int32 L=Level();
	if(UMaterialInterface* Mat=DecalMaterial())
	{
		AS47Web* W=M->Web.Get();
		UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(Mat,W);
		UDecalComponent* D=NewObject<UDecalComponent>(W);
		W->AddInstanceComponent(D);
		D->SetupAttachment(W->GetRootComponent());
		if(Mid)
		{
			Mid->SetTextureParameterValue(TEXT("Mask"),Mask(Seed));
			Mid->SetVectorParameterValue(TEXT("Color"),MarkColor(bCopy,0.,L));
			Mid->SetScalarParameterValue(TEXT("Opacity"),L<=1 ? .75f : .97f);
			Mid->SetScalarParameterValue(TEXT("Wetness"),L<=1 ? .2f : 1.f);
			D->SetDecalMaterial(Mid);
		}
		D->DecalSize=FVector(4.,SizeCm*.5,SizeCm*.5);
		D->SortOrder=2;
		D->SetFadeScreenSize(.001f);
		D->RegisterComponent();
		const FQuat Face=FRotationMatrix::MakeFromX(-N).ToQuat();
		D->SetWorldLocationAndRotation(PointUE,FQuat(-N,FMath::DegreesToRadians(Spin))*Face);
		K.Decal=D; K.Mid=Mid;
	}
	else
	{
		// tonight's fallback: a flattened drop lying on the surface, its long side across, a little proud of it
		const FQuat Lie=FQuat(N,FMath::DegreesToRadians(Spin))*FRotationMatrix::MakeFromZ(N).ToQuat();
		const double Long=.75+.5*SGL::Unit(Seed,8);
		K.Blob=Blob(PointUE+N*.25,Lie.Rotator(),FVector(SizeCm,SizeCm*Long,.5),bCopy);
		if(!K.Blob.IsValid()) return;
	}
	++Clusters[Cluster].Marks;
	if(bCharging && !bTrail) Clusters[Cluster].bCharged=true;
	Marks.Add(MoveTemp(K));
}

void FS47MidnightGore::Lay(const FVector2D& At,double FloorY,double SizeCm,bool bCopy,bool bTrail,uint32 Seed)
{
	FVector P,N;
	// a generous window: the walker's floor height can lag a step behind between the forecourt and the shop (.75 m apart)
	if(Trace(S47Three::ToUE(At.X,FloorY+.95,At.Y),S47Three::ToUE(At.X,FloorY-1.,At.Y),P,N)) AddMark(P,N,SizeCm,bCopy,bTrail,Seed);
}

void FS47MidnightGore::Print(const FVector2D& At,double FloorY,double Yaw,bool bCopy,int32 Side)
{
	// a footprint .11 m either side of the line walked
	const double R=FMath::DegreesToRadians(Yaw);
	const FVector2D Across(-FMath::Sin(R),FMath::Cos(R));
	Lay(At+Across*(Side ? .11 : -.11),FloorY,Level()<=1 ? 7. : 11.,bCopy,true,uint32(HunterPrints+VisitorPrints)*31u+uint32(Side));
}

// ---------- the splash ----------

void FS47MidnightGore::Splash(const FVector& WoundUE,const FVector& DirUE,bool bCopy,double Scale,bool bWithFx)
{
	const int32 L=Level();
	if(!bLive || L<=0 || !M || !M->Web) return;
	const bool bLow=S47FxPass::Tier(M)==S47FxPass::ETier::Low;
	const FPlan P=Plan(L,bLow,Scale);
	const uint32 Seed=SGL::Hash(uint32(Marks.Num()*131+Spilt*977+FMath::RoundToInt(WoundUE.X+WoundUE.Y)));
	const FVector Dir=DirUE.GetSafeNormal(UE_SMALL_NUMBER,FVector::ForwardVector);
	// the pool right under the wound
	FVector Pt,Nm;
	if(Trace(WoundUE,WoundUE-FVector(0,0,400),Pt,Nm)) AddMark(Pt,Nm,P.MaxCm*1.3,bCopy,false,Seed);
	// instant traces from the wound: forward in the cone and sinking, onto whatever is in the way (wall, counter, till, goods, floor)
	for(int32 I=0;I<P.Traces;++I)
	{
		const FVector D=(ConeDir(Dir,P.ConeDeg*1.3,Seed,I)+FVector(0,0,-.35-.5*SGL::Unit(Seed,100+I))).GetSafeNormal();
		const double Reach=(110.+260.*SGL::Unit(Seed,200+I))*FMath::Clamp(Scale,.4,2.);
		if(Trace(WoundUE,WoundUE+D*Reach,Pt,Nm)) AddMark(Pt,Nm,FMath::Lerp(P.MinCm,P.MaxCm,SGL::Unit(Seed,300+I)),bCopy,false,Seed+uint32(I));
		else if(Trace(WoundUE+D*Reach,WoundUE+D*Reach-FVector(0,0,300),Pt,Nm)) AddMark(Pt,Nm,P.MinCm,bCopy,false,Seed+uint32(I)+7u);
	}
	// droplets that fly and land where they land (Step)
	for(int32 I=0;I<P.Flying && Flying.Num()<MaxFlying;++I)
	{
		const double Size=1.2+2.2*SGL::Unit(Seed,400+I);
		const FVector Velocity=ConeDir(Dir,P.ConeDeg,Seed+99u,I)*(P.SpeedMs*100.*(.4+.7*SGL::Unit(Seed,500+I)))+FVector(0,0,120.*SGL::Unit(Seed,600+I));
		// a streak, not a ball: long along its flight (X, turned with the velocity each frame in Step), thin across
		UStaticMeshComponent* Drop=Blob(WoundUE,Velocity.Rotation(),FVector(Size*3.4,Size*.7,Size*.7),bCopy);
		if(!Drop) break;
		FFlying F;
		F.Drop=Drop; F.From=WoundUE; F.Last=WoundUE; F.SizeCm=Size*4.; F.bCopy=bCopy; F.bCharged=bCharging;
		F.Velocity=Velocity;
		Flying.Add(F);
	}
	if(bWithFx) FireFx(WoundUE,Dir,bCopy,P,Seed);
	if(M->Audio) M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=L>=3 ? 1.f : .7f,.Rate=.62f});
}

void FS47MidnightGore::FireFx(const FVector& WoundUE,const FVector& DirUE,bool bCopy,const FPlan& P,uint32 Seed)
{
	if(!S47FxPass::Has(SGL::BurstPath)) return;
	TWeakObjectPtr<UNiagaraComponent>& Slot=Bursts[NextBurst];
	NextBurst=(NextBurst+1)%MaxLiveBursts;
	if(!Slot.IsValid()) Slot=S47FxPass::Make(M->Web.Get(),M->Web->GetRootComponent(),SGL::BurstPath,TEXT("S47GoreBurst"));
	UNiagaraComponent* C=Slot.Get();
	if(!C) return;
	FVector Pt,Nm;
	const double FloorZ=Trace(WoundUE,WoundUE-FVector(0,0,400),Pt,Nm) ? Pt.Z-WoundUE.Z : -140.;
	C->SetWorldLocation(WoundUE);
	C->SetWorldRotation(FRotator::ZeroRotator);
	S47FxPass::FParams Ps;
	auto Add=[&Ps](const TCHAR* N,S47FxPass::FParam::EKind K,const FVector4& V) { S47FxPass::FParam X; X.Name=FName(N); X.Kind=K; X.V=V; Ps.Add(X); };
	using EK=S47FxPass::FParam::EKind;
	const FLinearColor Col=bCopy ? FLinearColor(.02f,.05f,.015f,1.f) : Level()<=1 ? FLinearColor(.12f,.04f,.02f,1.f) : FLinearColor(.22f,.008f,.006f,1.f);
	Add(TEXT("User.Count"),EK::Int,FVector4(P.Spray,0,0,0));
	Add(TEXT("User.Drops"),EK::Int,FVector4(P.Drops,0,0,0));
	Add(TEXT("User.Mist"),EK::Int,FVector4(P.Mist,0,0,0));
	Add(TEXT("User.Chunks"),EK::Int,FVector4(P.Chunks,0,0,0));
	Add(TEXT("User.Color"),EK::Color,FVector4(Col.R,Col.G,Col.B,Col.A));
	Add(TEXT("User.Direction"),EK::Vec3,FVector4(DirUE.X,DirUE.Y,DirUE.Z,0));
	Add(TEXT("User.FloorZ"),EK::Float,FVector4(FloorZ,0,0,0));
	Add(TEXT("User.Seed"),EK::Float,FVector4(double(Seed%997u),0,0,0));
	Add(TEXT("User.Speed"),EK::Float,FVector4(P.SpeedMs*100.,0,0,0));
	S47FxPass::Apply(C,Ps);
	C->ActivateSystem(true);
}

// ---------- the hooks ----------

void FS47MidnightGore::CustomerShot(bool bCopy,const FVector2D& At,double FloorY,double Yaw,int32 Role,const FVector& From)
{
	LastShotBodyPtr.Reset(); // DEATHANIM
	if(!On() || !bLive) return;
	const FVector Wound=S47Three::ToUE(At.X,FloorY+1.32,At.Y);
	const FVector Dir=(Wound-S47Three::ToUE(From)).GetSafeNormal()+FVector(0,0,.12);
	const int32 L=Level();
	bCharging=true; // a customer shot at the till: these patches are the clerk's to mop or pay for
	Splash(Wound,Dir,bCopy,L>=3 ? 1.6 : 1.,true);
	bCharging=false;
	if(Plan(L,false,1.).bBody) LeaveBody(At,FloorY,Yaw,Role,bCopy);
	UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore shot at the till %s role %d level %d, clusters %d marks %d bodies %d"),
		bCopy ? TEXT("copy") : TEXT("local"),Role,L,ClustersLeft(),Marks.Num(),BodiesLeft());
}

void FS47MidnightGore::FigureHit(const FVector2D& At,double FloorY,double HeightM,const FVector& From)
{
	if(!On() || !bLive) return;
	const FVector Wound=S47Three::ToUE(At.X,FloorY+HeightM,At.Y);
	Splash(Wound,(Wound-S47Three::ToUE(From)).GetSafeNormal(),true,.7,true);
	UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore figure hit at %.2f,%.2f, clusters %d"),At.X,At.Y,ClustersLeft());
}

void FS47MidnightGore::LeaveBody(const FVector2D& At,double FloorY,double Yaw,int32 Role,bool bCopy)
{
	if(BodiesLeft()>=MaxBodies /* PLAY-1208: one thrown out no longer counts */ || !M || !M->Web) return;
	static const TCHAR* const Roles[]={TEXT("attendant"),TEXT("deputy"),TEXT("earl"),TEXT("nora"),TEXT("patron"),TEXT("radio_woman"),TEXT("souvenir_man"),TEXT("waitress")};
	const FString Name=Roles[FMath::Clamp(Role,0,7)];
	const FString Path=TEXT("/Game/Licensed/TripoNPC/SM_Tripo_")+Name+TEXT(".SM_Tripo_")+Name;
	UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet);
	if(!Mesh) { UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore body %s absent; none left on the tile"),*Name); return; }
	AS47Web* W=M->Web.Get();
	UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(W);
	W->AddInstanceComponent(C);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(W->GetRootComponent());
	C->SetStaticMesh(Mesh);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->RegisterComponent();
	// Standing it faces its local +Y along Yaw (FFigure::Draw); it falls back, away from the shot, onto the tile.
	const FQuat Stand(FVector::UpVector,FMath::DegreesToRadians(Yaw-90.));
	const FQuat Back(FVector::ForwardVector,FMath::DegreesToRadians(90.));
	const FBox Box=Mesh->GetBoundingBox();
	const double Thick=FMath::Max(10.,Box.GetSize().Y*.5);
	C->SetWorldLocationAndRotation(S47Three::ToUE(At.X,FloorY,At.Y)+FVector(0,0,Thick*.9),(Stand*Back).Rotator());
	if(bCopy)
		if(UMaterialInstanceDynamic* Mid=C->CreateAndSetMaterialInstanceDynamic(0)) Mid->SetVectorParameterValue(TEXT("TextureTint"),FLinearColor(.32f,.4f,.28f));
	Bodies.Add(C);
	BodyState.Add(0); BodyCopy.Add(bCopy); BodyAt.Add(FVector(At.X,At.Y,FloorY)); // PLAY-1208
	LastShotBodyPtr=C; // DEATHANIM
	++(bCopy ? BodiesCopy : BodiesLocal);
}

// DEATHANIM (S47MidnightDeathAnim): the shot figure has fallen and lies with its hips here: its counted body goes there (hidden under
// it), BodyAt follows (so the roll-up prompt is where the body is), and the blood runs out under it. It may be rolled up from now.
void FS47MidnightGore::FellAt(UStaticMeshComponent* Body,const FVector& HipsUE,bool bCopy,bool bLanded)
{
	if(FallPending.Get()==Body) FallPending.Reset();
	if(!bLanded || !On() || !bLive) return;
	FVector Pt, Nm;
	const double FloorY=Trace(HipsUE+FVector(0,0,20),HipsUE-FVector(0,0,200),Pt,Nm) ? Pt.Z/100. : HipsUE.Z/100.-.1;
	const int32 I=Body ? Bodies.IndexOfByKey(Body) : INDEX_NONE;
	if(I!=INDEX_NONE)
	{
		Body->SetWorldLocation(FVector(HipsUE.X,HipsUE.Y,Body->GetComponentLocation().Z));
		if(BodyState.IsValidIndex(I) && BodyState[I]==0) BodyAt[I]=FVector(HipsUE.X/100.,HipsUE.Y/100.,FloorY);
	}
	const int32 L=Level();
	bCharging=true; // as the shot's own patches
	Lay(FVector2D(HipsUE.X/100.,HipsUE.Y/100.),FloorY,L>=3 ? 70. : L==2 ? 50. : 25.,bCopy,false,uint32(Spilt*131+Marks.Num()*7+11));
	bCharging=false;
	++FellPools;
	UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore pool under the fallen body %d, clusters %d marks %d"),I,ClustersLeft(),Marks.Num());
}

// ---------- PLAY-1208: carrying a body out (s47.caliche.CarryBodies) ----------

int32 FS47MidnightGore::BodyFacing(bool bHandsFree) const
{
	if(!CarryBodiesOn() || !bLive || !bHandsFree || CarriedBody!=INDEX_NONE || !M || !M->Player) return INDEX_NONE;
	const AS47Walker* Clerk=M->Player.Get();
	const FVector2D Here(Clerk->Pos.X,Clerk->Pos.Z);
	int32 Best=INDEX_NONE; double Nearest=BodyReach;
	for(int32 I=0;I<Bodies.Num();++I)
	{
		if(!Bodies[I].IsValid() || !BodyState.IsValidIndex(I) || BodyState[I]>1) continue;
		if(FallPending.IsValid() && Bodies[I]==FallPending) continue; // DEATHANIM: still falling
		const FVector2D At(BodyAt[I].X,BodyAt[I].Y);
		const double D=FVector2D::Distance(Here,At);
		const FVector Point=S47Three::ToUE(At.X,BodyAt[I].Z+.2,At.Y);
		if(D<Nearest && (Point-Clerk->EyeUE()).GetSafeNormal().Dot(Clerk->ForwardUE())>=BodyDot) { Best=I; Nearest=D; }
	}
	return Best;
}

FString FS47MidnightGore::BodyPrompt(const FVector& BinAim,bool bHandsFree) const
{
	if(!CarryBodiesOn() || !bLive || !M || !M->Player) return {};
	const AS47Walker* Clerk=M->Player.Get();
	if(CarriedBody!=INDEX_NONE)
	{
		const bool bAtBin=FVector2D::Distance(FVector2D(Clerk->Pos.X,Clerk->Pos.Z),FVector2D(BinAim.X,BinAim.Z))<BinReach
			&& (S47Three::ToUE(BinAim)-Clerk->EyeUE()).GetSafeNormal().Dot(Clerk->ForwardUE())>=BinDot;
		return bAtBin ? TEXT("Throw the body into the refuse container") : TEXT("Put the body down");
	}
	const int32 I=BodyFacing(bHandsFree);
	if(I==INDEX_NONE) return {};
	return BodyState[I]==0 ? TEXT("Roll up the body") : TEXT("Pick up the rolled body");
}

bool FS47MidnightGore::UseBody(const FVector& BinAim,bool bHandsFree)
{
	const FString Action=BodyPrompt(BinAim,bHandsFree);
	if(Action.IsEmpty()) return false;
	AS47Walker* Clerk=M->Player.Get();
	AS47Web* W=M->Web.Get();
	if(CarriedBody==INDEX_NONE)
	{
		const int32 I=BodyFacing(bHandsFree);
		if(I==INDEX_NONE || !W) return false;
		if(BodyState[I]==0)
		{
			// Rolled up into a bundle the size of a sack, as the skin is: the body's mesh goes, a dark bag takes its place
			if(UStaticMeshComponent* Old=Bodies[I].Get()) Old->DestroyComponent();
			UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(W);
			W->AddInstanceComponent(C);
			C->SetMobility(EComponentMobility::Movable);
			C->SetupAttachment(W->GetRootComponent());
			if(UStaticMesh* Sphere=LoadObject<UStaticMesh>(nullptr,SGL::SpherePath,nullptr,LOAD_NoWarn|LOAD_Quiet)) C->SetStaticMesh(Sphere);
			if(UMaterialInterface* Bag=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Free/Town/gas_station/Materials/M_TrashBag.M_TrashBag"),nullptr,LOAD_NoWarn|LOAD_Quiet)) C->SetMaterial(0,Bag);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetCanEverAffectNavigation(false);
			C->SetWorldScale3D(FVector(.46,.36,.58));
			C->RegisterComponent();
			Bodies[I]=C;
		}
		if(UCameraComponent* Cam=Clerk->FindComponentByClass<UCameraComponent>())
			if(UStaticMeshComponent* Bundle=Bodies[I].Get())
			{
				Bundle->AttachToComponent(Cam,FAttachmentTransformRules::KeepWorldTransform);
				Bundle->SetRelativeLocationAndRotation(FVector(62,-32,-40),FRotator(0,0,-18));
			}
		const bool bFresh=BodyState[I]==0;
		BodyState[I]=2; CarriedBody=I;
		if(M->Audio) M->Audio->Sfx(TEXT("paper0"),FS47Sound{.Gain=.45f,.Rate=.45f,.At=Clerk->Pos});
		if(Say) Say(bFresh ? FString(TEXT("You roll it up in a liner. Heavy. Out to the refuse container on the pump side.")) : FString(TEXT("You lift the bundle again.")));
		UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore body %d %s and carried (%s)"),I,bFresh ? TEXT("rolled up") : TEXT("lifted"),BodyCopy[I] ? TEXT("copy") : TEXT("local"));
		return true;
	}
	const int32 I=CarriedBody;
	CarriedBody=INDEX_NONE;
	if(Action.StartsWith(TEXT("Throw")))
	{
		if(UStaticMeshComponent* Bundle=Bodies[I].Get()) Bundle->DestroyComponent();
		Bodies[I].Reset(); BodyState[I]=3; ++BodiesOut;
		--(BodyCopy[I] ? BodiesCopy : BodiesLocal);
		if(M->Audio) M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.5f,.Rate=.42f,.At=BinAim});
		const bool bPiled=OnBinned && OnBinned(BodyCopy[I]); // BINPILE: it stays in the bin, and the heap says its own line
		if(Say && !bPiled) Say(TEXT("It goes into the refuse container. The lid will not shut on it."));
		UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore body %d carried out to the refuse container, %d out tonight, %d left"),I,BodiesOut,BodiesLeft());
		return true;
	}
	// Put down a little ahead of the clerk, as the skin is
	const FVector Ahead=Clerk->ForwardUE();
	const FVector2D Spot=FVector2D(Clerk->Pos.X,Clerk->Pos.Z)+FVector2D(Ahead.X,Ahead.Y).GetSafeNormal()*.6;
	const double Floor=Clerk->GroundAt(Spot.X,Spot.Y,Clerk->FloorY+.5);
	BodyAt[I]=FVector(Spot.X,Spot.Y,Floor); BodyState[I]=1;
	if(UStaticMeshComponent* Bundle=Bodies[I].Get())
	{
		Bundle->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Bundle->SetWorldLocationAndRotation(S47Three::ToUE(Spot.X,Floor+.18,Spot.Y),FRotator(0,0,90));
	}
	UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore body %d set down at %.2f,%.2f"),I,Spot.X,Spot.Y);
	return true;
}

// BINPILE (S47MidnightBinPile): a mark like AddMark's, outside the pool and the clusters; the caller owns it.
USceneComponent* FS47MidnightGore::LooseMark(const FVector& PointUE,const FVector& NormalUE,const FVector2D& SizeCm,bool bCopy,double AgeK,uint32 Seed,double SpinDeg)
{
	if(!On() || !bLive || !M || !M->Web) return nullptr;
	const FVector N=NormalUE.GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
	const int32 L=Level();
	if(UMaterialInterface* Mat=DecalMaterial())
	{
		AS47Web* W=M->Web.Get();
		UDecalComponent* D=NewObject<UDecalComponent>(W);
		W->AddInstanceComponent(D);
		D->SetupAttachment(W->GetRootComponent());
		if(UMaterialInstanceDynamic* Mid=UMaterialInstanceDynamic::Create(Mat,W))
		{
			Mid->SetTextureParameterValue(TEXT("Mask"),Mask(Seed));
			Mid->SetVectorParameterValue(TEXT("Color"),MarkColor(bCopy,AgeK,L));
			Mid->SetScalarParameterValue(TEXT("Opacity"),L<=1 ? .75f : .97f);
			Mid->SetScalarParameterValue(TEXT("Wetness"),L<=1 ? .2f : float(1.-.7*FMath::Clamp(AgeK,0.,1.)));
			D->SetDecalMaterial(Mid);
		}
		D->DecalSize=FVector(4.,SizeCm.X*.5,SizeCm.Y*.5);
		D->SortOrder=2;
		D->SetFadeScreenSize(.001f);
		D->RegisterComponent();
		const FQuat Face=FRotationMatrix::MakeFromX(-N).ToQuat();
		D->SetWorldLocationAndRotation(PointUE,FQuat(-N,FMath::DegreesToRadians(SpinDeg))*Face);
		return D;
	}
	const FQuat Lie=FQuat(N,FMath::DegreesToRadians(SpinDeg))*FRotationMatrix::MakeFromZ(N).ToQuat();
	return Blob(PointUE+N*.25,Lie.Rotator(),FVector(SizeCm.X,SizeCm.Y,.5),bCopy);
}

void FS47MidnightGore::ClerkStruck(int32 Damage,int32 Health,TConstArrayView<FVector2D> Attackers)
{
	if(!On() || !bLive || !M || !M->Player) return;
	AS47Walker* P=M->Player.Get();
	const int32 L=Level();
	const FPlan Pl=Plan(L,false,1.);
	const FVector2D Me=SGL::XZ(P->Pos);
	const FVector2D* Near=nullptr;
	for(const FVector2D& A:Attackers) if(FVector2D::Distance(A,Me)<4. && (!Near || FVector2D::Distance(A,Me)<FVector2D::Distance(*Near,Me))) Near=&A;
	FVector Toward=FVector::ZeroVector;
	if(Near) Toward=FVector(Near->X,P->FloorY+1.5,Near->Y);
	// the blood: from the clerk's chest, away from the blow, onto the floor and whatever stands round
	const FVector Chest=S47Three::ToUE(Me.X,P->FloorY+1.15,Me.Y);
	const FVector Away=Near ? (Chest-S47Three::ToUE(Near->X,P->FloorY+1.15,Near->Y)).GetSafeNormal() : -P->ForwardUE();
	Splash(Chest,Away+FVector(0,0,-.2),false,.45+FMath::Clamp(Damage,0,60)/60.,true);
	Hurt(FMath::Clamp(Damage/30.,.5,1.),Near ? &Toward : nullptr);
	if(Pl.bLens)
	{
		auto* Cam=P->FindComponentByClass<UCameraComponent>();
		const int32 N=FMath::Min(MaxLensDrops,2+L*2+Damage/12);
		for(int32 I=0;I<N && Cam;++I)
		{
			if(Lens.Num()>=MaxLensDrops) { if(Lens[0].Drop.IsValid()) Lens[0].Drop->DestroyComponent(); Lens.RemoveAt(0); }
			const uint32 S=uint32(Spilt*53+I*7+Damage);
			const double Ang=SGL::Unit(S,1)*UE_TWO_PI, Rad=.45+.55*SGL::Unit(S,2);
			// 20 cm ahead of the lens (beyond its near plane), toward the frame's edge: about 25 cm across and 14 up at 70 degrees
			const FVector Rel(20.,FMath::Cos(Ang)*Rad*22.,FMath::Sin(Ang)*Rad*12.);
			const double Size=.5+1.6*SGL::Unit(S,3)*(L>=3 ? 1.4 : 1.);
			UStaticMeshComponent* D=Blob(Cam->GetComponentLocation(),FRotator::ZeroRotator,FVector(.08,Size,Size*1.25),false);
			if(!D) break;
			D->AttachToComponent(Cam,FAttachmentTransformRules::KeepWorldTransform);
			D->SetRelativeLocationAndRotation(Rel,FRotator::ZeroRotator);
			Lens.Add({D,Rel,2.2+1.8*SGL::Unit(S,4),Size});
		}
	}
	UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore clerk struck %d, health %d, level %d, attacker %s, lens %d, clusters %d"),
		Damage,Health,L,Near ? TEXT("near") : TEXT("unseen"),Lens.Num(),ClustersLeft());
}

void FS47MidnightGore::Hurt(double K,const FVector* Toward)
{
	HurtK=FMath::Max(HurtK,K);
	AS47Walker* P=M ? M->Player.Get() : nullptr;
	if(!P) return;
	if(P->bHeadMotion) P->Shake=FMath::Max(Level()>=2 ? .4 : .2,P->Shake);
	if(!Toward || !Plan(Level(),false,1.).bSnap) return;
	if(!Snap.IsValid()) Snap=MakeShared<FS47CameraMoment>(M);
	FS47CameraSnap S;
	S.At=*Toward; S.Fov=52; S.In=.1; S.Hold=.35; S.Out=.6; S.Shake=.4;
	FString Why;
	if(!Snap->Start(S,Why)) UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore snap skipped: %s"),*Why);
}

void FS47MidnightGore::RestorePost()
{
	if(!bPostTouched) return;
	bPostTouched=false;
	AS47Walker* P=IsValid(M) ? M->Player.Get() : nullptr;
	UCameraComponent* Cam=P ? P->FindComponentByClass<UCameraComponent>() : nullptr;
	if(!Cam) return;
	FPostProcessSettings& S=Cam->PostProcessSettings;
	S.bOverride_VignetteIntensity=bSavedVignette; S.VignetteIntensity=SavedVignette;
	S.bOverride_SceneColorTint=bSavedTint; S.SceneColorTint=SavedTint;
}

void FS47MidnightGore::StepScreen(double Dt,int32 Health)
{
	const int32 L=Level();
	HurtK=FMath::Max(0.,HurtK-Dt/1.3);
	const double Low=Bleeding(Health,FMath::Max(L,1)) ? (BleedBelow-Health)/double(BleedBelow) : 0.;
	LowK=Low*(.75+.25*FMath::Sin(Now*5.2));
	const double K=FMath::Clamp((.9*HurtK+.5*LowK)*(L<=1 ? .5 : 1.),0.,1.);
	AS47Walker* P=M ? M->Player.Get() : nullptr;
	UCameraComponent* Cam=P ? P->FindComponentByClass<UCameraComponent>() : nullptr;
	if(!Cam || L<=0) { RestorePost(); return; }
	if(K<=.002) { RestorePost(); return; }
	FPostProcessSettings& S=Cam->PostProcessSettings;
	if(!bPostTouched)
	{
		bPostTouched=true;
		bSavedVignette=S.bOverride_VignetteIntensity!=0; SavedVignette=S.VignetteIntensity;
		bSavedTint=S.bOverride_SceneColorTint!=0; SavedTint=S.SceneColorTint;
	}
	const float Base=bSavedVignette ? SavedVignette : .4f;
	S.bOverride_VignetteIntensity=true; S.VignetteIntensity=Base+float(1.4*K);
	S.bOverride_SceneColorTint=true;
	S.SceneColorTint=FMath::Lerp(bSavedTint ? SavedTint : FLinearColor::White,FLinearColor(1.f,.34f,.30f),float(.55*K));
}

bool FS47MidnightGore::HoldAtDoor(double Dt,const FVector2D& At,bool bEntering,const FVector2D& DoorOutside,const FVector2D& DoorInside,double& Yaw)
{
	if(!On() || !bLive) { DoorHold=0.; return false; }
	if(DoorHold>0.)
	{
		DoorHold-=Dt;
		const double Out=FMath::RadiansToDegrees(FMath::Atan2(DoorOutside.Y-DoorInside.Y,DoorOutside.X-DoorInside.X));
		const double In=Out+180.;
		const double T=DoorHoldSeconds-DoorHold;
		Yaw=FMath::FixedTurn(Yaw,T>.5 && DoorHold>.7 ? Out+35. : In,200.*Dt);
		if(DoorHold<=0.) { DoorHold=0.; bDoorDone=true; return false; }
		return true;
	}
	if(bVisitorCopy || bDoorDone || !bEntering || FMath::Min(FVector2D::Distance(At,DoorOutside),FVector2D::Distance(At,DoorInside))>.8) return false;
	if(!DirtyNear(DoorInside,DoorSight)) return false;
	DoorHold=DoorHoldSeconds; ++DoorHolds;
	if(Say) Say(TEXT("The customer stops in the doorway, looks at the floor, and half turns back to the road."));
	UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore local stops at the door, clusters %d"),ClustersLeft());
	return true;
}

void FS47MidnightGore::VisitorStep(const FVector2D& Before,const FVector2D& After,double FloorY)
{
	if(!On() || !bLive || !bVisitorCopy) return;
	const double D=FVector2D::Distance(Before,After);
	if(D<=0.) return;
	if(VisitorSoak<=0 && DirtyNear(After,.6,true))
	{
		VisitorSoak=PrintsPerSoak; VisitorWalked=0.;
		UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore copy walks straight through the blood at %.2f,%.2f"),After.X,After.Y);
	}
	if(VisitorSoak<=0 || (VisitorWalked+=D)<PrintStep) return;
	VisitorWalked=0.;
	const FVector2D Way=After-Before;
	Print(After,FloorY,FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X)),false,VisitorPrints%2);
	++VisitorPrints; --VisitorSoak;
}

void FS47MidnightGore::HunterStep(const FVector2D& Before,const FVector2D& After,double FloorY)
{
	if(!On() || !bLive) return;
	const double D=FVector2D::Distance(Before,After);
	if(D<=0.) return;
	if(HunterSoak<=0 && DirtyNear(After,.55,true)) { HunterSoak=PrintsPerSoak; HunterWalked=0.; }
	if(HunterSoak<=0 || (HunterWalked+=D)<PrintStep) return;
	HunterWalked=0.;
	const FVector2D Way=After-Before;
	Print(After,FloorY,FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X)),false,HunterPrints%2);
	if(HunterPrints==0) UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore hunter tracks blood from %.2f,%.2f"),After.X,After.Y);
	++HunterPrints; --HunterSoak;
}

bool FS47MidnightGore::Scent(const FVector2D& From,FVector2D& Out)
{
	if(!On() || !bLive) return false;
	// the newest drop it can smell; walking to it brings the next, newer one into range, so it follows the trail to the clerk
	double Best=-1.;
	FVector2D Found=FVector2D::ZeroVector;
	for(const FVector& D:ScentDrops)
	{
		if(D.Z<Now-ScentFresh || D.Z<=Best || D.Z<=ScentSpent || FVector2D::Distance(FVector2D(D.X,D.Y),From)>ScentRange) continue;
		Best=D.Z; Found=FVector2D(D.X,D.Y);
	}
	if(Best<0.) return false;
	// Integration (D319): standing on the newest drop spends the trail, so it does not pull the hunter back to that spot again and
	// again (away from the rooms it would search) until the clerk bleeds somewhere new.
	if(FVector2D::Distance(Found,From)<=.6) { ScentSpent=Best; return false; }
	Out=Found;
	return true;
}

void FS47MidnightGore::Quiet()
{
	HurtK=LowK=0.;
	for(FLens& L:Lens) if(L.Drop.IsValid()) L.Drop->DestroyComponent();
	Lens.Reset();
	RestorePost();
}

void FS47MidnightGore::Step(double Dt,const FVector& ClerkPos,double FloorY,int32 Health,USceneComponent* Mop)
{
	if(!bLive) return;
	if(!On()) { Quiet(); return; } // switched off mid-night: no spatter left on the lens either (D319)
	Now+=Dt;
	const int32 L=Level();
	const FVector2D Me=SGL::XZ(ClerkPos);
	// the trail
	if(Bleeding(Health,L))
	{
		if(!bHasDrop) { bHasDrop=true; LastDropAt=Me; Walked=TrailStep; UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore clerk bleeding at health %d, trail every %.1f m"),Health,TrailStep); }
		Walked+=FVector2D::Distance(LastDropAt,Me); LastDropAt=Me;
		if(Walked>=TrailStep)
		{
			Walked=0.;
			Lay(Me,FloorY,L<=1 ? 4. : 6.+5.*SGL::Unit(uint32(TrailDrops),1),false,true,uint32(TrailDrops)*13u+5u);
			++TrailDrops;
			ScentDrops.Add(FVector(Me.X,Me.Y,Now));
			if(ScentDrops.Num()>MaxScent) ScentDrops.RemoveAt(0);
		}
		if(L>=2 && S47FxPass::Has(SGL::DripPath))
		{
			if(!Drip.IsValid()) Drip=S47FxPass::Make(M->Web.Get(),M->Web->GetRootComponent(),SGL::DripPath,TEXT("S47GoreDrip"));
			if(UNiagaraComponent* C=Drip.Get())
			{
				const FVector Fwd=M->Player ? M->Player->ForwardUE().GetSafeNormal2D() : FVector::ForwardVector;
				C->SetWorldLocation(S47Three::ToUE(Me.X,FloorY+.95,Me.Y)+Fwd*28.+FVector(0,0,0));
				C->SetVariableFloat(TEXT("User.Rate"),float(3.+(BleedBelow-Health)/5.));
				C->SetVariableFloat(TEXT("User.FloorZ"),-95.f);
				C->SetVariableLinearColor(TEXT("User.Color"),FLinearColor(.22f,.008f,.006f,1.f));
				if(!C->IsActive()) C->Activate(true);
			}
		}
	}
	else
	{
		bHasDrop=false;
		if(Drip.IsValid() && Drip->IsActive()) Drip->Deactivate();
	}
	// droplets in flight
	for(int32 I=Flying.Num()-1;I>=0;--I)
	{
		FFlying& F=Flying[I];
		F.T+=Dt;
		const FVector Next=Ballistic(F.From,F.Velocity,F.T);
		FVector Pt,Nm;
		const bool bHit=Trace(F.Last,Next,Pt,Nm);
		if(bHit || F.T>=FlightSeconds || !F.Drop.IsValid())
		{
			if(bHit) { bCharging=F.bCharged; AddMark(Pt,Nm,F.SizeCm,F.bCopy,false,uint32(I)*7u+uint32(Marks.Num())); bCharging=false; }
			if(F.Drop.IsValid()) F.Drop->DestroyComponent();
			Flying.RemoveAtSwap(I);
			continue;
		}
		F.Drop->SetWorldLocationAndRotation(Next,(F.Velocity+FVector(0,0,-Gravity*100.*F.T)).Rotation());
		F.Last=Next;
	}
	// spatter on the lens slides down and shrinks
	for(int32 I=Lens.Num()-1;I>=0;--I)
	{
		FLens& D=Lens[I];
		D.Life-=Dt;
		if(D.Life<=0. || !D.Drop.IsValid()) { if(D.Drop.IsValid()) D.Drop->DestroyComponent(); Lens.RemoveAt(I); continue; }
		D.Rel.Z-=1.6*Dt;
		const double Sz=D.Size*FMath::Clamp(D.Life/.8,0.,1.);
		D.Drop->SetRelativeLocation(D.Rel);
		D.Drop->SetRelativeScale3D(FVector(.0008,Sz/100.,Sz*1.25/100.));
	}
	StepScreen(Dt,Health);
	// the mop
	if(MopLeft>0.)
	{
		const bool bAt=Clusters.IsValidIndex(MopCluster) && Clusters[MopCluster].bLive && FVector2D::Distance(Clusters[MopCluster].At,Me)<=MopReach;
		if(!Mop || !bAt) { MopLeft=0.; MopCluster=INDEX_NONE; if(Mop) Mop->SetRelativeLocation(FVector(78,27,-58)); }
		else
		{
			MopLeft-=Dt;
			Mop->SetRelativeLocation(FVector(78+12.*FMath::Sin(MopLeft*18.),27,-58));
			if(MopLeft<=0.)
			{
				MopLeft=0.;
				Mop->SetRelativeLocation(FVector(78,27,-58));
				for(int32 I=Marks.Num()-1;I>=0;--I) if(Marks[I].Cluster==MopCluster) RemoveMark(I);
				if(Clusters.IsValidIndex(MopCluster)) Clusters[MopCluster].bLive=false;
				MopCluster=INDEX_NONE; ++Mopped;
				const int32 Left=ClustersLeft();
				// PLAY-1208 (s47.caliche.MopWater)
				const bool bTurned=MopWaterOn() && !bDirtyWater && ++PatchesOnWater>=PatchesPerBucket;
				if(bTurned) { bDirtyWater=true; UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore mop water dirty after %d patches"),PatchesOnWater); }
				if(Say) Say(bTurned && Left>0 ? FString::Printf(TEXT("The water's red now. It only smears. Change it at the washroom sink. %d more %s."),Left,Left==1 ? TEXT("patch") : TEXT("patches"))
					: Left>0 ? FString::Printf(TEXT("The tile comes up pink, then clean. %d more %s."),Left,Left==1 ? TEXT("patch") : TEXT("patches"))
					: FString(TEXT("The last of it is up. The mop water is black.")));
				UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore patch mopped, clusters left %d"),Left);
			}
		}
	}
	// decals dry toward the morning (every mark, a few times a minute)
	if(DecalMat.IsValid() && FMath::FloorToInt(Now/4.)!=FMath::FloorToInt((Now-Dt)/4.))
		for(const FMark& K:Marks) if(UMaterialInstanceDynamic* Mid=K.Mid.Get())
		{
			const double Age=FMath::Clamp((Now-K.Born)/900.,0.,1.);
			Mid->SetScalarParameterValue(TEXT("Wetness"),L<=1 ? .2f : float(1.-.8*Age));
			Mid->SetVectorParameterValue(TEXT("Color"),MarkColor(K.bCopy,Age,L));
		}
}

bool FS47MidnightGore::StartMop(const FVector2D& ClerkXZ)
{
	if(!On() || !bLive) return false;
	if(MopLeft>0.) return true;
	int32 Best=INDEX_NONE; double BestD=MopReach;
	for(int32 I=0;I<Clusters.Num();++I)
		if(Clusters[I].bLive && FVector2D::Distance(Clusters[I].At,ClerkXZ)<=BestD) { Best=I; BestD=FVector2D::Distance(Clusters[I].At,ClerkXZ); }
	if(Best==INDEX_NONE) return false;
	MopCluster=Best; MopLeft=MopTime(bDirtyWater,MopWaterOn()); // PLAY-1208: slower with dirty water
	if(Say) Say(MopWaterDirty() ? TEXT("Mopping with dirty water. It takes twice as long.") : TEXT("Mopping the blood. Stay on it."));
	return true;
}

FString FS47MidnightGore::MopPrompt(const FVector2D& ClerkXZ) const
{
	if(!On() || !bLive) return {};
	if(MopLeft>0.) return TEXT("Mopping the blood");
	for(const FCluster& C:Clusters) if(C.bLive && FVector2D::Distance(C.At,ClerkXZ)<=MopReach) return MopWaterDirty() ? TEXT("Mop the blood (dirty water)") : TEXT("Mop the blood");
	return {};
}

FString FS47MidnightGore::WorkHint() const
{
	const int32 Left=On() ? ClustersLeft() : 0;
	if(Left<=0) return {};
	const int32 Charged=ChargedLeft();
	return Charged>0
		? FString::Printf(TEXT("Mop the blood: %d %s left. %d by the till cost %s each at closing."),Left,Left==1 ? TEXT("patch") : TEXT("patches"),Charged,*SGL::Money(CleanupCentsPerCluster))
		: FString::Printf(TEXT("Mop the blood: %d %s left."),Left,Left==1 ? TEXT("patch") : TEXT("patches"));
}

void FS47MidnightGore::CleanNear(const FVector2D& At,double Radius)
{
	if(!On() || !bLive) return;
	int32 N=0;
	for(int32 C=0;C<Clusters.Num();++C)
	{
		if(!Clusters[C].bLive || FVector2D::Distance(Clusters[C].At,At)>Radius) continue;
		for(int32 I=Marks.Num()-1;I>=0;--I) if(Marks[I].Cluster==C) RemoveMark(I);
		Clusters[C].bLive=false; ++N; ++Mopped;
	}
	if(N) UE_LOG(LogS47MidnightGore,Display,TEXT("S47 Midnight: gore checkout wipe took %d patches, clusters left %d"),N,ClustersLeft());
}

int32 FS47MidnightGore::ClustersLeft() const
{
	int32 N=0;
	for(const FCluster& C:Clusters) N+=C.bLive && C.Marks>0 ? 1 : 0;
	return N;
}

int32 FS47MidnightGore::ChargedLeft() const
{
	int32 N=0;
	for(const FCluster& C:Clusters) N+=C.bLive && C.bCharged && C.Marks>0 ? 1 : 0;
	return N;
}

int32 FS47MidnightGore::BodiesLeft() const
{
	int32 N=0;
	for(const auto& B:Bodies) N+=B.IsValid() ? 1 : 0;
	return N;
}

bool FS47MidnightGore::DirtyNear(const FVector2D& At,double Radius,bool bPoolsOnly) const
{
	if(!On()) return false;
	for(const FMark& K:Marks)
		if((!bPoolsOnly || !K.bTrail) && Clusters.IsValidIndex(K.Cluster) && Clusters[K.Cluster].bLive && FVector2D::Distance(SGL::UEToXZ(K.At),At)<=Radius) return true;
	return false;
}

FString FS47MidnightGore::Report() const
{
	if(!On() || (Spilt==0 && BodiesLeft()==0)) return {};
	const int32 Left=ClustersLeft(), Charge=CleanupCents(ChargedLeft());
	const int32 MoppedSaid=FString::FromInt(Mopped).Contains(TEXT("47")) ? Mopped-1 : Mopped; // no printed count reads 47
	FString Line=Left>0
		? FString::Printf(TEXT("Closing cleanup: %d %s of blood left on the tile, %d mopped. %s"),Left,Left==1 ? TEXT("patch") : TEXT("patches"),MoppedSaid,
			Charge>0 ? *FString::Printf(TEXT("Cleaning charge %s."),*SGL::Money(Charge)) : TEXT("No cleaning charge."))
		: FString::Printf(TEXT("Closing cleanup: blood mopped up, %d %s. No cleaning charge."),MoppedSaid,MoppedSaid==1 ? TEXT("patch") : TEXT("patches"));
	if(BodiesLocal>0) Line+=FString::Printf(TEXT(" %d %s still on the floor at the till."),BodiesLocal,BodiesLocal==1 ? TEXT("customer") : TEXT("customers"));
	if(BodiesCopy>0) Line+=FString::Printf(TEXT(" %d %s that did not look like anyone in the morning light."),BodiesCopy,BodiesCopy==1 ? TEXT("body") : TEXT("bodies"));
	if(BodiesOut>0) Line+=FString::Printf(TEXT(" %d carried out to the refuse container."),BodiesOut); // PLAY-1208
	if(DoorHolds>0) Line+=FString::Printf(TEXT(" %d %s stopped in the doorway."),DoorHolds,DoorHolds==1 ? TEXT("regular") : TEXT("regulars"));
	return Line;
}

#if !UE_BUILD_SHIPPING
int32 FS47MidnightGore::MarksForTest() const { return Marks.Num(); }
bool FS47MidnightGore::CleanOneForTest()
{
	for(int32 C=0;C<Clusters.Num();++C)
	{
		if(!Clusters[C].bLive) continue;
		for(int32 I=Marks.Num()-1;I>=0;--I) if(Marks[I].Cluster==C) RemoveMark(I);
		Clusters[C].bLive=false; ++Mopped;
		return true;
	}
	return false;
}
#endif
