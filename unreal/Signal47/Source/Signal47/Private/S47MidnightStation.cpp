#include "S47MidnightStation.h"

#include "Components/DecalComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "S47Audio.h"
#include "S47GasBayDoor.h"
#include "S47Main.h"
#include "S47MidnightCounter.h"
#include "S47Props.h"
#include "S47Obj.h"
#include "S47ThreatNavigation.h"
#include "S47Three.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47TripoCreature.h"

DEFINE_LOG_CATEGORY_STATIC(LogS47MidnightStation, Log, All);

namespace S47MidnightYard
{
	constexpr double ShopFloor = 5.446;
	struct FMark { const TCHAR* Name; FVector Stand, Aim; };
	const FMark Marks[] = {
		{TEXT("Counter"), {7981.15,ShopFloor,2071.55}, {7981.1,6.68,2070.12}},
		{TEXT("Carton"), {7980.55,ShopFloor,2075.05}, {7981.05,5.66,2075.7}},
		{TEXT("Shelf"), {7975.4,ShopFloor,2072.0}, {7975.65,6.80,2072.65}},
		{TEXT("Spill"), {7987.4,4.38,2057.0}, {7987.3,4.385,2055.85}},
		{TEXT("Litter"), {7978.2,ShopFloor,2067.7}, {7978.2,5.55,2068.45}},
		{TEXT("Bin"), {7977.2,ShopFloor,2076.45}, {7977.15,6.05,2077.45}},
		{TEXT("Front"), {7981.75,ShopFloor,2067.21}, {7983.02,6.55,2067.21}},
		{TEXT("Bay"), {7981.55,6.158,2083.1}, {7982.6,7.2,2083.1}},
		{TEXT("Cover"), {7974.18,6.158,2085.51}, {7974.22,7.12,2084.32}},
		{TEXT("PumpService"), {7991.55,4.5,2052.4}, {7992.5,5.49,2052.4}},
		{TEXT("PumpService2"), {7987.95,4.5,2052.4}, {7987.0,5.49,2052.4}},
		{TEXT("ForecourtWatch"), {7987.85,4.7,2063.65}, {7987.4,6.15,2063.65}}
	};
	const FVector2D Pavement(7987.4,2063.65), AtTill(7981.1,2068.88);
	const FVector2D DoorOutside(7984.8,2067.20), DoorInside(7982.35,2067.20);
	const FVector2D BayOutside(7985.2,2083), BayInside(7981.6,2083);
	const FVector2D ShelfVisit(7977.9,2069.75);
	enum class EVisitor { Away, Browsing, ToTill, Waiting, Leaving };
	enum class EPump { Off, Arriving, Parked, Filling, Paid, Leaving, Gone };
	enum class EHand { Empty, Carton, Trash };
	FVector2D XZ(const FVector& V) { return { V.X,V.Z }; }
	template<class T> T* Asset(const FString& Path)
	{
		FString Folder, Name;
		Path.Split(TEXT("/"), &Folder, &Name, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
		return LoadObject<T>(nullptr, *(Path+TEXT(".")+Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	struct FFigure
	{
		TWeakObjectPtr<USceneComponent> Root;
		TUniquePtr<FS47TripoCreature> Rig;
		TWeakObjectPtr<UStaticMeshComponent> Static;
		FVector2D At = FVector2D::ZeroVector;
		double Yaw = 0;
		void Remove()
		{
			if(Rig)
			{
				for(auto C:Rig->Glints) if(C.IsValid()) C->DestroyComponent();
				if(Rig->Mesh.IsValid()) Rig->Mesh->DestroyComponent();
				Rig.Reset();
			}
			if(Root.IsValid()) Root->DestroyComponent();
			if(Static.IsValid()) Static->DestroyComponent();
			*this = FFigure();
		}
		void Draw(AS47Walker* Walker,bool Moving)
		{
			const double Floor=Walker->GroundAt(At.X,At.Y,ShopFloor);
			const FVector World=S47Three::ToUE(At.X,Floor,At.Y);
			const FRotator Rot(0,Yaw-90.,0);
			if(Rig && Root.IsValid())
			{
				Root->SetWorldTransform(FTransform(Rot,World,FVector::OneVector));
				FS47ClipPose Pose;
				Pose.Clock=Walker->GetWorld()->GetTimeSeconds();
				Pose.Stand=ES47Clip::Idle;
				Pose.Move=Moving?ES47Clip::Walk:ES47Clip::Idle;
				Rig->PlayClips(Pose);
			}
			if(Static.IsValid()) Static->SetWorldLocationAndRotation(World,Rot);
		}
	};
	template<class T> T* Component(AS47Web* W)
	{
		T* C=NewObject<T>(W);
		W->AddInstanceComponent(C);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(W->GetRootComponent());
		C->RegisterComponent();
		return C;
	}
	void MakeFigure(AS47Web* W, FFigure& Fig, int32 Role, bool Hunter)
	{
		Fig.Remove();
		const TCHAR* Roles[]={TEXT("attendant"),TEXT("deputy"),TEXT("earl"),TEXT("nora"),TEXT("patron"),TEXT("radio_woman"),TEXT("souvenir_man"),TEXT("waitress")};
		const FString Name=Roles[FMath::Clamp(Role,0,7)];
		const FString Folder=Hunter?TEXT("/Game/Licensed/TripoNPC/Animated/"):TEXT("/Game/Licensed/TripoNPC/Rigged/");
		const FString Prefix=Folder+(Hunter?FString(TEXT("A_PaleOne_")):TEXT("A_Tripo_")+Name+TEXT("_"));
		const FString MeshName=Hunter?FString(TEXT("SK_Tripo_PaleOne")):TEXT("SK_Tripo_")+Name;
		const FString Skin=Folder+MeshName+TEXT(".")+MeshName;
		if(auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*Skin,nullptr,LOAD_NoWarn|LOAD_Quiet))
		{
			Fig.Root=Component<USceneComponent>(W);
			Fig.Rig=MakeUnique<FS47TripoCreature>();
			const FName Unique=MakeUniqueObjectName(W,UPoseableMeshComponent::StaticClass(),TEXT("CalicheShiftBody"));
			if(Fig.Rig->Build(W,Fig.Root.Get(),Unique.ToString(),*Skin))
			{
				Fig.Rig->Mesh->SetRelativeRotation(FRotator::ZeroRotator);
				if(!Fig.Rig->Clips) Fig.Rig->Clips=FS47ClipBank::For(Mesh,*Fig.Rig,*Prefix);
				if(Fig.Rig->Clips) return;
			}
			Fig.Remove();
		}
		const FString Fallback = Hunter?TEXT("/Game/Licensed/TripoNPC/SM_Tripo_shadow_man_v2"):TEXT("/Game/Licensed/TripoNPC/SM_Tripo_")+Name;
		if (auto* Mesh=Asset<UStaticMesh>(Fallback))
		{
			auto* C=Component<UStaticMeshComponent>(W);
			C->SetStaticMesh(Mesh);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Fig.Static=C;
		}
	}
}

using namespace S47MidnightYard;

struct FS47MidnightStation::FState
{
	explicit FState(US47Main* Owner) : M(Owner) {}
	US47Main* M;
	bool On=false, OldFront=false, OldBay=false;
	bool Stocked=false, Clean=false, Binned=false, Caught=false;
	int32 Threats=0, AtDoor=0, PendingAppearance=INDEX_NONE, PendingTag=INDEX_NONE, ObservedTag=INDEX_NONE;
	TArray<TWeakObjectPtr<USceneComponent>> TagParts, PartsCabinets;
	EPump Pump=EPump::Off;
	int32 Number=0, Gallons=0;
	double CarZ=2039.0, Fuel=0;
	TWeakObjectPtr<UStaticMeshComponent> Car;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Hose;
	static constexpr double IslandX=7989.75, ParkZ=2052.75, ExitZ=2075.;
	double Side() const { return Number==2?-1.:1.; }
	double CarX() const { return IslandX+3.7*Side(); }
	const FMark& PumpMark() const { return Marks[Number==2?10:9]; }
	double HuntTime=0, Repath=0, BrowseTime=0, Lost=0, SpillTime=0;
	FVector2D PreviousPlayer=FVector2D::ZeroVector;
	int32 Knocks=0, DoorUnderPressure=INDEX_NONE, BrokenDoor=INDEX_NONE;
	double NextKnock=0, DoorRest=0, HeardRest=0;
	mutable double LastSpillTrace=-100.;
	EHand Hand=EHand::Empty;
	EVisitor Visitor=EVisitor::Away;
	FFigure Patron, Alien;
	FVector2D LastSeen, Search, HuntGoal;
	bool HasLast=false;
	TArray<FVector2D> CustomerPath, HuntPath;
	TWeakObjectPtr<USceneComponent> Carton, Rubbish, Stain, Bar;
	double SpillSurface=4.36;
	bool VisibleHit(const FVector& From,const FVector& To,FHitResult& Hit) const
	{
		FCollisionQueryParams Q(SCENE_QUERY_STAT(MidnightVisibleSurface),true,M->Player.Get());
		for(int32 I=0;I<16;++I)
		{
			if(!M->Web->GetWorld()->LineTraceSingleByChannel(Hit,From,To,ECC_Visibility,Q)) return false;
			auto* C=Hit.GetComponent();
			if(!C) return false;
			const int32 Node=M->Web->NodeOf(C);
			if(!Hit.bStartPenetrating && C->IsVisible() && !C->bHiddenInGame &&
				(Node<0 || FS47Obj(M->Web.Get(),Node).Shown())) return true;
			Q.AddIgnoredComponent(C);
		}
		return false;
	}
	FVector Aim(const FMark& P) const
	{
		FVector A=P.Aim;
		if (&P==&Marks[3]) A.Y=SpillSurface+.022;
		if (&P==&Marks[9] || &P==&Marks[10]) A.Y=M->Player->GroundAt(A.X,A.Z,4.7)+.99;
		return A;
	}
	void Say(const FString& S) const
	{
		if(M->UI) M->UI->Toast(S,3.5);
	}
	bool Faces(const FMark& P) const
	{
		const FVector Eye=M->Player->EyeUE(), Target=S47Three::ToUE(Aim(P));
		const FVector Delta=Target-Eye;
		const double Dot=FVector::DotProduct(Delta.GetSafeNormal(),M->Player->ForwardUE());
		const bool Near=Delta.SizeSquared()<=FMath::Square(245.);
		const bool TraceSpill=&P==&Marks[3] && FVector2D::Distance(XZ(M->Player->Pos),XZ(P.Aim))<2.1
			&& FParse::Param(FCommandLine::Get(),TEXT("S47MidnightTest")) && FPlatformTime::Seconds()-LastSpillTrace>4.;
		if((!Near || Dot<.78) && !TraceSpill) return false;
		// A close item can be on furniture itself. Reject a wall/shelf well in front of it.
		FHitResult Hit;
		const bool Blocked=VisibleHit(Eye,Target,Hit) && Hit.Distance+38.<Delta.Size();
		if(TraceSpill)
		{
			LastSpillTrace=FPlatformTime::Seconds();
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche spill: floor %.2f apron %.2f eye %s target %s range %.2f dot %.3f hit %s at %.1f cm blocked %d"),
				M->Player->FloorY,Aim(P).Y,*S47Three::ToThree(Eye).ToString(),*S47Three::ToThree(Target).ToString(),Delta.Size()*.01,Dot,*GetNameSafe(Hit.GetComponent()),Hit.Distance,Blocked);
		}
		return Near && Dot>=.78 && !Blocked;
	}
	UStaticMeshComponent* Prop(const FString& Path,const FVector& Bottom,const FVector& Extent,const TCHAR* Material=nullptr)
	{
		auto* Mesh=Asset<UStaticMesh>(Path);
		if(!Mesh) return nullptr;
		auto* C=Component<UStaticMeshComponent>(M->Web);
		C->SetStaticMesh(Mesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		const FBox Box=Mesh->GetBoundingBox();
		const FVector UEExtent=Extent / Box.GetSize().ComponentMax(FVector(.01));
		C->SetWorldScale3D(UEExtent);
		C->SetWorldLocation(S47Three::ToUE(Bottom)-FVector(Box.GetCenter().X,Box.GetCenter().Y,Box.Min.Z)*UEExtent);
		if(Material) if(auto* Mat=Asset<UMaterialInterface>(Material)) C->SetMaterial(0,Mat);
		return C;
	}
	void SetPartsCabinets(bool Install)
	{
		auto& Walk=M->Web->CollidersMutable(TEXT("road"));
		Walk.RemoveAll([](const FS47Rect& R){return R.Id==TEXT("midnight:parts-cabinets");});
		for(auto C:PartsCabinets) if(C.IsValid()) C->DestroyComponent();
		PartsCabinets.Reset();
		if(!Install) return;

		// Taller than the lift controls, with an aisle between their backs and the bay's tool wall.
		constexpr double X=7975.16, Z=2084.18, Floor=6.158;
		auto Box=[&](const FVector& Base,const FVector& Size,const TCHAR* Finish)
		{
			auto* C=Prop(TEXT("/Engine/BasicShapes/Cube"),Base,Size,Finish);
			if(C) PartsCabinets.Add(C);
			return C;
		};
		auto* Body=Box({X,Floor,Z},{98,326,194},TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"));
		if(!Body) return;
		Body->SetCollisionResponseToAllChannels(ECR_Ignore);
		Body->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
		Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		FS47Rect R;
		R.Id=TEXT("midnight:parts-cabinets");
		R.MinX=X-.49; R.MaxX=X+.53; R.MinZ=Z-1.63; R.MaxZ=Z+1.63;
		Walk.Add(R);
		for(int32 Door=0;Door<6;++Door)
		{
			const double DoorZ=Z+(Door-2.5)*.537;
			Box({X+.50,Floor+.08,DoorZ},{2,52.6,180},TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBlueLift"));
			const double LatchZ=DoorZ+(Door%2==0?.19:-.19);
			Box({X+.526,Floor+1.03,LatchZ},{3.2,2.5,14.},TEXT("/Game/Free/Town/gas_station/Materials/M_Chrome"));
		}
	}
	TArray<FS47Rect> Blocks() const
	{
		TArray<FS47Rect> Local;
		for (const FS47Rect& R:M->Web->Colliders())
			if(R.bEnabled && R.MaxX>7967 && R.MinX<8004 && R.MaxZ>2045 && R.MinZ<2093)
				Local.Add(R);
		return Local;
	}
	TArray<FVector2D> Path(const FVector2D& From,const FVector2D& To) const
	{
		const TArray<FVector2D> Seeds={DoorOutside,DoorInside,BayInside,BayOutside,{7975.45,2077.4},{7975.45,2078.8},{7977.96,2067.55},{7978.6,2076.98},{7978.53,2072.0},{7974.8,2074.1},{7980.,2076.95}};
		return FS47ThreatNavigation::FindPath(From,To,Seeds,Blocks(),.14,
			[](const FVector2D&,const FVector2D&){return true;});
	}
	bool Move(FFigure& Fig,TArray<FVector2D>& Route,double Speed,double Dt) const
	{
		double Remain=Speed*Dt;
		const FVector2D Old=Fig.At;
		while (Remain>0 && !Route.IsEmpty())
		{
			const FVector2D D=Route[0]-Fig.At;
			const double Dist=D.Size();
			if(Dist>.001) Fig.Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
			if(Dist>Remain) { Fig.At+=D*(Remain/Dist); break; }
			Fig.At=Route[0]; Route.RemoveAt(0,1,EAllowShrinking::No); Remain-=Dist;
		}
		const bool Moving=!Old.Equals(Fig.At,.0002);
		Fig.Draw(M->Player,Moving);
		return Moving;
	}
	void Front(bool bOpen)
	{
		if(AS47Props::IsDoorOpen(TEXT("gasDoor"))!=bOpen) AS47Props::UseDoor(TEXT("gasDoor"));
		if(bOpen && Bar.IsValid()) Bar->SetVisibility(false);
	}
	void Bell() const { if(M->Audio) M->Audio->Beep(870,.12,.08); }
	void RemoveTag()
	{
		for(auto Part:TagParts) if(Part.IsValid()) Part->DestroyComponent();
		TagParts.Reset();
	}
	void ShowTag()
	{
		RemoveTag();
		if(ObservedTag<0) return;
		// The brass tag is laid on the original counter return, left of the till, facing the clerk.
		const int32 Shape=ObservedTag%4;
		const FVector Base(7981.7,ShopFloor+.959,2070.25);
		const FString Model=Shape==0?TEXT("/Engine/BasicShapes/Cylinder"):TEXT("/Engine/BasicShapes/Cube");
		const FVector Size=Shape==3?FVector(16.,7.5,.85):FVector(11.5,11.5,.85);
		if(auto* Plate=Prop(Model,Base,Size,TEXT("/Game/Free/Town/gas_station/Materials/M_Brass")))
		{
			if(Shape==2) Plate->SetWorldRotation(FRotator(0,45,0));
			TagParts.Add(Plate);
		}
		const FVector Eyelet(Base.X+.048,Base.Y+.0086,Base.Z);
		if(auto* Hole=Prop(TEXT("/Engine/BasicShapes/Cylinder"),Eyelet,{.9,.9,.09},TEXT("/Game/Free/Town/gas_station/Materials/M_Black"))) TagParts.Add(Hole);
		auto* Stamp=Component<UTextRenderComponent>(M->Web);
		Stamp->SetText(FText::FromString(FS47MidnightCounter::TagStamp(ObservedTag)));
		Stamp->SetWorldSize(4.8f);
		Stamp->SetHorizontalAlignment(EHTA_Center);
		Stamp->SetVerticalAlignment(EVRTA_TextCenter);
		Stamp->SetTextRenderColor(FColor(250,234,197));
		Stamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Stamp->SetCastShadow(false);
		Stamp->SetWorldLocationAndRotation(S47Three::ToUE(Base.X-.012,Base.Y+.0098,Base.Z),FRotator(90,90,0));
		TagParts.Add(Stamp);
	}
	void CarBlock(bool Parked)
	{
		auto& Walk=M->Web->CollidersMutable(TEXT("road"));
		const FString Id=TEXT("midnight:pump-car");
		Walk.RemoveAll([&](const FS47Rect& B){return B.Id==Id;});
		if(Parked)
		{
			FS47Rect R;
			R.Id=Id; R.MinX=CarX()-.88; R.MaxX=CarX()+.88; R.MinZ=ParkZ-2.45; R.MaxZ=ParkZ+2.45;
			Walk.Add(R);
		}
	}
	void HoseVisible(bool Show)
	{
		for(auto C:Hose) if(C.IsValid()) C->DestroyComponent();
		Hose.Reset();
		if(!Show) return;
		const double Floor=M->Player->GroundAt(CarX(),ParkZ,4.7);
		const double D=Side();
		const FVector Points[]={{IslandX+.22*D,Floor+1.98,2052.4+.46*D},{IslandX+1.1*D,Floor+.28,2052.48},{IslandX+1.9*D,Floor+.2,2052.5},{IslandX+2.76*D,Floor+.96,2052.4}};
		for(int32 I=1;I<UE_ARRAY_COUNT(Points);++I)
		{
			const FVector A=S47Three::ToUE(Points[I-1]), B=S47Three::ToUE(Points[I]);
			if(auto* C=Prop(TEXT("/Engine/BasicShapes/Cylinder"),Points[I],{4,4,(B-A).Size()},TEXT("/Game/Free/Town/gas_station/Materials/M_Rubber")))
			{
				C->SetWorldLocationAndRotation((A+B)*.5, FQuat::FindBetweenNormals(FVector::UpVector,(B-A).GetSafeNormal()));
				Hose.Add(C);
			}
		}
	}
	void DrivePump(double Dt)
	{
		if(Pump==EPump::Filling)
		{
			Fuel=FMath::Min(double(Gallons),Fuel+Dt*1.8);
			if(Fuel>=Gallons) { Pump=EPump::Paid; Bell(); Say(TEXT("The nozzle clicked off. Return it and tear off the driver's ticket.")); }
			return;
		}
		if(Pump!=EPump::Arriving && Pump!=EPump::Leaving) return;
		const double Target=Pump==EPump::Arriving?ParkZ:ExitZ;
		const double Next=FMath::Min(Target,CarZ+3.35*Dt);
		const FVector2D P=XZ(M->Player->Pos);
		if(FMath::Abs(P.X-CarX())<1.26 && P.Y>=CarZ-2.8 && P.Y<Next+2.9) return;
		CarZ=Next;
		if(Car.IsValid()) Car->SetWorldLocation(S47Three::ToUE(CarX(),M->Player->GroundAt(CarX(),CarZ,4.7),CarZ));
		if(CarZ<Target) return;
		if(Pump==EPump::Arriving)
		{
			Pump=EPump::Parked; CarBlock(true); Bell();
			Say(FString::Printf(TEXT("The driver rolls down the window. Pump %d, %d gallons of regular."),Number,Gallons));
		}
		else
		{
			Pump=EPump::Gone;
			if(Car.IsValid()) Car->DestroyComponent();
		}
	}
	bool Shut(int32 Which) const
	{
		return Which==0?!AS47Props::IsDoorOpen(TEXT("gasDoor")):!S47GasBayDoor::IsOpen();
	}
	bool CheckDoors(double Dt)
	{
		DoorRest=FMath::Max(0.,DoorRest-Dt);
		if(DoorUnderPressure==INDEX_NONE && DoorRest<=0)
		{
			for(int32 Door=0;Door<2;++Door)
			{
				if(!Shut(Door)) continue;
				const FVector2D Outside=Door==0?DoorOutside:BayOutside;
				if(FVector2D::Distance(Alien.At,Outside)>1.45) continue;
				DoorUnderPressure=Door; Knocks=0; NextKnock=0;
				break;
			}
		}
		if(DoorUnderPressure==INDEX_NONE) return false;
		const bool FrontDoor=DoorUnderPressure==0;
		if(Shut(DoorUnderPressure))
		{
			Alien.Yaw=180.; Alien.Draw(M->Player,false);
			if((NextKnock-=Dt)>0) return true;
			++Knocks; NextKnock=1.85;
			UE_LOG(LogS47MidnightStation, Display, TEXT("Caliche shift: %s struck at %s (%d); %d admitted"), FrontDoor?TEXT("bar"):TEXT("rail"), FrontDoor?TEXT("shop door"):TEXT("service bay"),Knocks,Threats);
			const FVector At=Aim(Marks[FrontDoor?6:7]);
			if(M->Audio) M->Audio->Play(TEXT("door_metal"),.62f,S47Three::ToUE(At),float(.61+.08*Knocks));
			if(Knocks==1) Say(FrontDoor?TEXT("Two blows against the front door. The bar lifts, then catches."):TEXT("A blow outside the bay. The shutter bows against its rails."));
			if(Knocks==2 && Threats>=2 && BrokenDoor==INDEX_NONE)
				Say(FrontDoor?TEXT("The front brackets are tearing loose. Get away from the glass."):TEXT("A shutter rail twists. Get behind the parts cabinets."));
			if(Knocks<3) return true;
			if(Threats>=2 && BrokenDoor==INDEX_NONE)
			{
				BrokenDoor=DoorUnderPressure;
				if(FrontDoor)
				{
					Front(true);
					if(auto* C=Bar.Get())
					{
						C->SetWorldLocationAndRotation(S47Three::ToUE(7983.47,ShopFloor+.05,2067.2),FRotator(0,25,0));
						C->SetVisibility(true);
					}
				}
				else S47GasBayDoor::SetOpen(true,false);
				Say(FrontDoor?TEXT("The bar clatters onto the step. The front door swings open."):TEXT("The shutter lifts clear of its bent rail."));
				Search=FrontDoor?AtTill:BayInside;
				AtDoor=FrontDoor?1:3;
			}
			else
			{
				Say(FrontDoor?TEXT("The front bar holds. Footsteps head along the wall."):TEXT("The shutter holds. Footsteps move round the corner."));
				Search=FrontDoor?BayOutside:DoorOutside;
				AtDoor=FrontDoor?4:0;
			}
		}
		DoorUnderPressure=INDEX_NONE; DoorRest=6.; Repath=0; HuntPath.Reset();
		return false;
	}
	void TearDown()
	{
		if(!On) return;
		Patron.Remove(); Alien.Remove(); RemoveTag();
		for(auto C:{Carton,Rubbish,Stain,Bar}) if(C.IsValid()) C->DestroyComponent();
		if(Car.IsValid()) Car->DestroyComponent();
		HoseVisible(false);
		if(IsValid(M) && M->Web) { SetPartsCabinets(false); CarBlock(false); Front(OldFront); S47GasBayDoor::SetOpen(OldBay,true); }
		On=false;
	}
};

FS47MidnightStation::FS47MidnightStation(US47Main* M) : State(MakeUnique<FState>(M)) {}
FS47MidnightStation::~FS47MidnightStation() { Stop(); }
bool FS47MidnightStation::Anchor(FName Key,FVector& Stand,FVector& Aim)
{
	for(const FMark& P:Marks) if(Key==FName(P.Name)) { Stand=P.Stand; Aim=P.Aim; return true; }
	return false;
}
void FS47MidnightStation::Start()
{
	auto* M=State->M;
	Stop();
	if(!IsValid(M) || !M->Web || !M->Player) return;
	State=MakeUnique<FState>(M);
	auto& S=*State;
	S.On=true;
	S.SetPartsCabinets(true);
	S.OldFront=AS47Props::IsDoorOpen(TEXT("gasDoor"));
	S47GasBayDoor::Update(M);
	S.OldBay=S47GasBayDoor::IsOpen();
	S.Front(true);
	S47GasBayDoor::SetOpen(true,true);
	M->Player->Place(Marks[0].Stand.X,Marks[0].Stand.Z,0);
	S.Carton=S.Prop(TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox03"), {Marks[1].Aim.X,ShopFloor,Marks[1].Aim.Z},{43,37,39});
	S.Rubbish=S.Prop(TEXT("/Game/Licensed/CosmosShop/CoffeeShop/Meshes/SM_Medium_Cup_Stacked"), {Marks[4].Aim.X,ShopFloor,Marks[4].Aim.Z},{14,14,14});
	FHitResult Apron;
	const FVector Spot=Marks[3].Aim;
	if(S.VisibleHit(S47Three::ToUE(Spot.X,6.6,Spot.Z),S47Three::ToUE(Spot.X,3.,Spot.Z),Apron))
		S.SpillSurface=Apron.ImpactPoint.Z/100.;
	UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: visible apron %.3f m on %s, oil placed and aimed on same surface"),S.SpillSurface,*GetNameSafe(Apron.GetComponent()));
	if(auto* Mat=Asset<UMaterialInterface>(TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_OilStain")))
	{
		auto* D=Component<UDecalComponent>(M->Web);
		D->SetDecalMaterial(Mat); D->DecalSize=FVector(30,76,51);
		D->SetWorldLocationAndRotation(S47Three::ToUE(S.Aim(Marks[3])),FRotator(-90,22,0));
		S.Stain=D;
	}
}
void FS47MidnightStation::Stop() { if(State) State->TearDown(); }
void FS47MidnightStation::Arrive(int32 Appearance,int32 ObservedTagIndex)
{
	auto& S=*State;
	if(!S.On) return;
	if(S.Visitor==EVisitor::Leaving) { S.PendingAppearance=Appearance; S.PendingTag=ObservedTagIndex; return; }
	S.Front(true);
	S.RemoveTag();
	S.ObservedTag=ObservedTagIndex;
	MakeFigure(S.M->Web,S.Patron,Appearance,false);
	S.Patron.At=Pavement;
	S.Patron.Draw(S.M->Player,false);
	S.Visitor=EVisitor::Browsing;
	S.CustomerPath=S.Path(Pavement,ShelfVisit);
	S.BrowseTime=1.4+(Appearance%3)*.65;
	UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: customer %d leaves pavement for aisle, %d legs; rig %s"),Appearance,S.CustomerPath.Num(),S.Patron.Rig?TEXT("present"):TEXT("static fallback"));
	S.Bell();
}
void FS47MidnightStation::Depart()
{
	auto& S=*State;
	if(!S.On || S.Visitor==EVisitor::Away) return;
	S.Visitor=EVisitor::Leaving;
	S.RemoveTag();
	S.CustomerPath=S.Path(S.Patron.At,Pavement);
}
bool FS47MidnightStation::AtCounter() const { return State->On && State->Visitor==EVisitor::Waiting; }
bool FS47MidnightStation::CounterInReach() const
{
	if(!State->On) return false;
	if(State->Faces(Marks[0])) return true;
	if(!AtCounter()) return false;
	const auto& S=*State;
	// Eye contact with the person across the counter is also a way into the till.
	FMark Patron{TEXT("Guest"),Marks[0].Stand,{S.Patron.At.X,ShopFloor+1.5,S.Patron.At.Y}};
	return FVector2D::Distance(XZ(S.M->Player->Pos),XZ(Marks[0].Stand))<1.7 && S.Faces(Patron);
}
bool FS47MidnightStation::HuntActive() const { return State->On && State->Threats>0; }
bool FS47MidnightStation::WasCaught() const { return State->Caught; }
int32 FS47MidnightStation::WorkDone() const { return int32(State->Stocked)+int32(State->Clean)+int32(State->Binned); }
FString FS47MidnightStation::WorkHint() const
{
	const auto& S=*State;
	if(S.Hand==EHand::Carton) return TEXT("Take the carton to the last grocery shelf in the shop.");
	if(S.Hand==EHand::Trash) return TEXT("Take the cups to the bin by the back wall.");
	if(!S.Stocked) return TEXT("Stock: a delivery carton is on the floor behind the till. Carry it to the last grocery shelf.");
	if(!S.Clean) return TEXT("Forecourt: soak up the oil on the shop side of the pump island.");
	if(!S.Binned) return TEXT("Cleaning: collect the paper cups by the first shelf and empty them into the bin.");
	return TEXT("Shelves filled. Forecourt clean. Waste collected.");
}
FString FS47MidnightStation::Prompt() const
{
	const auto& S=*State;
	if(!S.On || S.Caught) return {};
	if((S.Pump==EPump::Parked || S.Pump==EPump::Filling || S.Pump==EPump::Paid) && S.Faces(S.PumpMark()))
	{
		if(S.Pump==EPump::Paid) return TEXT("Return nozzle and print the fuel ticket");
		if(S.Pump==EPump::Filling) return FString::Printf(TEXT("Pump %d   %.1f of %d gal"),S.Number,S.Fuel,S.Gallons);
		return FString::Printf(TEXT("Connect pump %d / %d gallons of regular"),S.Number,S.Gallons);
	}
	if(S.Hand==EHand::Carton && S.Faces(Marks[2])) return TEXT("Fill the last shelf");
	if(S.Hand==EHand::Trash && S.Faces(Marks[5])) return TEXT("Put cups in the waste bin");
	if(S.Hand==EHand::Empty)
	{
		if(!S.Stocked && S.Faces(Marks[1])) return TEXT("Pick up the delivery carton");
		if(!S.Binned && S.Faces(Marks[4])) return TEXT("Gather discarded cups");
		if(!S.Clean && S.Faces(Marks[3])) return S.SpillTime>0?TEXT("Blotting oil with absorbent pads"):TEXT("Blot the oil by the pumps");
	}
	if(S.Faces(Marks[6]))
	{
		if(S.BrokenDoor==0 || (S.Visitor!=EVisitor::Away && !HuntActive())) return {};
		return AS47Props::IsDoorOpen(TEXT("gasDoor"))?TEXT("Drop the bar on the shop door"):TEXT("Lift the bar and open the shop door");
	}
	if(S.BrokenDoor!=1 && S.Faces(Marks[7])) return S47GasBayDoor::IsOpen()?TEXT("Lower the service shutter"):TEXT("Raise the service shutter");
	return {};
}
bool FS47MidnightStation::Use()
{
	auto& S=*State;
	if(Prompt().IsEmpty()) return false;
	if((S.Pump==EPump::Parked || S.Pump==EPump::Filling || S.Pump==EPump::Paid) && S.Faces(S.PumpMark()))
	{
		if(S.Pump==EPump::Parked) { S.Pump=EPump::Filling; S.HoseVisible(true); S.Say(TEXT("Nozzle latched. The meter starts turning.")); }
		else if(S.Pump==EPump::Paid)
		{
			S.Pump=EPump::Leaving; S.HoseVisible(false); S.CarBlock(false);
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: fuel ticket pump %d, %d gallons, %d cents"),S.Number,S.Gallons,S.Gallons*90);
			S.Say(FString::Printf(TEXT("Ticket: pump %d, %d gallons at 90 cents. Paid $%d.%02d."),S.Number,S.Gallons,S.Gallons*90/100,S.Gallons*90%100));
		}
		return true;
	}
	if(S.Hand==EHand::Carton && S.Faces(Marks[2]))
	{
		S.Stocked=true; S.Hand=EHand::Empty;
		if(auto* C=S.Carton.Get())
		{
			const FVector Shelf(Marks[2].Aim.X,ShopFloor+1.35,Marks[2].Aim.Z);
			const FVector Delta=Shelf-FVector(Marks[1].Aim.X,ShopFloor,Marks[1].Aim.Z);
			C->AddWorldOffset(S47Three::ToUE(Delta)); C->SetVisibility(true);
		}
		S.Say(TEXT("Carton shelved. The stock sheet is signed.")); return true;
	}
	if(S.Hand==EHand::Trash && S.Faces(Marks[5]))
	{
		S.Binned=true; S.Hand=EHand::Empty;
		S.Say(TEXT("Paper cups in the bin. The aisle is clear.")); return true;
	}
	if(S.Hand==EHand::Empty && !S.Stocked && S.Faces(Marks[1]))
	{
		S.Hand=EHand::Carton; if(auto* C=S.Carton.Get()) C->SetVisibility(false);
		S.Say(WorkHint()); return true;
	}
	if(S.Hand==EHand::Empty && !S.Binned && S.Faces(Marks[4]))
	{
		S.Hand=EHand::Trash; if(auto* C=S.Rubbish.Get()) C->SetVisibility(false);
		S.Say(WorkHint()); return true;
	}
	if(S.Hand==EHand::Empty && !S.Clean && S.Faces(Marks[3]))
	{
		if(S.SpillTime<=0) { S.SpillTime=1.8; S.Say(TEXT("Pressing absorbent pads into the oil. Stay by the pump.")); }
		return true;
	}
	if(S.Faces(Marks[6]))
	{
		const bool Open=AS47Props::IsDoorOpen(TEXT("gasDoor"));
		S.Front(!Open);
		if(Open)
		{
			if(!S.Bar.IsValid()) S.Bar=S.Prop(TEXT("/Engine/BasicShapes/Cube"),{7983.00,6.45,2067.2},{5,116,7},TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"));
			if(S.Bar.IsValid()) S.Bar->SetVisibility(true);
		}
		else if(S.Bar.IsValid()) S.Bar->SetVisibility(false);
		S.HuntPath.Reset(); S.Repath=0;
		S.Say(Open?TEXT("The steel bar seats in its brackets."):TEXT("Front door unbarred.")); return true;
	}
	if(S.Faces(Marks[7]))
	{
		S47GasBayDoor::SetOpen(!S47GasBayDoor::IsOpen(),false);
		S.HuntPath.Reset(); S.Repath=0;
		S.Say(S47GasBayDoor::IsOpen()?TEXT("The bay shutter rolls up."):TEXT("The bay shutter rattles down.")); return true;
	}
	return false;
}

void FS47MidnightStation::StartPumpVisit(int32 PumpNumber,int32 Gallons)
{
	auto& S=*State;
	if(!S.On || S.Pump!=EPump::Off) return;
	S.Number=FMath::Clamp(PumpNumber,1,2); S.Gallons=FMath::Clamp(Gallons,1,30);
	S.Pump=EPump::Arriving;
	S.Car=S.Prop(TEXT("/Game/Free/Vehicles/el_alamo_78/StaticMeshes/el_alamo_78"),{S.CarX(),S.M->Player->GroundAt(S.CarX(),S.CarZ,4.7),S.CarZ},{512.6,190.9,138.2});
	if(S.Car.IsValid()) S.Car->SetWorldRotation(FRotator(0,90,0));
	S.Say(S.Number==2?TEXT("A sedan rolls up on the shop side of the regular pump."):TEXT("A sedan rolls up on the road side of the regular pump."));
}
bool FS47MidnightStation::PumpVisitDone() const
{
	return State->Pump==EPump::Leaving || State->Pump==EPump::Gone;
}

void FS47MidnightStation::StartHunt(int32 Escaped)
{
	auto& S=*State;
	if(!S.On || Escaped<=0 || S.Threats || S.Caught) return;
	S.Threats=Escaped;
	S.Patron.Remove(); S.RemoveTag(); S.Visitor=EVisitor::Away;
	MakeFigure(S.M->Web,S.Alien,0,true);
	S.Alien.At=Pavement; S.Alien.Draw(S.M->Player,false);
	S.HuntTime=26+FMath::Min(Escaped-1,4)*6;
	S.HasLast=false; S.Repath=0; S.Lost=0; S.PreviousPlayer=XZ(S.M->Player->Pos);
	S.Search=DoorOutside; S.HuntGoal=DoorOutside;
	S.Say(TEXT("Something stepped out from the pumps. Get behind the blue parts cabinets by the service-bay tool wall."));
	S.Bell();
}
void FS47MidnightStation::Step(double Dt)
{
	auto& S=*State;
	if(!S.On || Dt<=0 || !IsValid(S.M) || !S.M->Player || S.Caught) return;
	S47GasBayDoor::Update(S.M);
	S.DrivePump(Dt);
	if(S.SpillTime>0)
	{
		if(FVector2D::Distance(XZ(S.M->Player->Pos), XZ(Marks[3].Aim))>2.15) S.SpillTime=0;
		else if((S.SpillTime-=Dt)<=0)
		{
			S.Clean=true;
			if(S.Stain.IsValid()) S.Stain->SetVisibility(false);
			S.Say(TEXT("The concrete is dry. Forecourt checked."));
		}
	}
	if(S.Visitor!=EVisitor::Away)
	{
		const bool Moved=S.Move(S.Patron,S.CustomerPath,1.55,Dt);
		if(S.CustomerPath.IsEmpty())
		{
			if(S.Visitor==EVisitor::Browsing)
			{
				if((S.BrowseTime-=Dt)<=0)
				{
					S.Visitor=EVisitor::ToTill;
					S.CustomerPath=S.Path(S.Patron.At,AtTill);
				}
			}
			else if(S.Visitor==EVisitor::ToTill)
			{
				if(FVector2D::Distance(S.Patron.At,AtTill)<.15)
				{
					S.Visitor=EVisitor::Waiting; S.Patron.Yaw=90.;
					S.ShowTag(); S.Bell(); S.Say(TEXT("The customer lays a brass key tag beside the till."));
					if(S.Patron.Rig && S.Patron.Rig->Mesh.IsValid())
					{
						const auto* Skin=S.Patron.Rig->Mesh.Get();
						UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche customer world: feet %.2f/%.2f floor %.2f; bounds %s half %s shown %d"),
							S.Patron.At.X,S.Patron.At.Y,S.M->Player->GroundAt(S.Patron.At.X,S.Patron.At.Y,ShopFloor),*Skin->Bounds.Origin.ToString(),*Skin->Bounds.BoxExtent.ToString(),Skin->IsVisible());
					}
					UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: till reached; physical tag %s, stamp %s, %d parts"),*FS47MidnightCounter::TagShape(S.ObservedTag),*FS47MidnightCounter::TagStamp(S.ObservedTag),S.TagParts.Num());
				}
				else if((S.BrowseTime-=Dt)<=0)
				{
					S.Front(true); S.CustomerPath=S.Path(S.Patron.At,AtTill); S.BrowseTime=1.;
				}
			}
			else if(S.Visitor==EVisitor::Leaving)
			{
				S.Visitor=EVisitor::Away; S.Patron.Remove();
				if(S.PendingAppearance!=INDEX_NONE) { const int32 A=S.PendingAppearance; S.PendingAppearance=INDEX_NONE; Arrive(A,S.PendingTag); }
			}
			else if(!Moved && S.Visitor==EVisitor::Waiting) S.Patron.Draw(S.M->Player,false);
		}
	}
	if(!S.Threats) return;
	S.HuntTime-=Dt;
	if(S.HuntTime<=0)
	{
		S.Threats=0; S.Alien.Remove(); S.Say(TEXT("The footfalls recede beyond the pump island.")); return;
	}
	const FVector2D Player=XZ(S.M->Player->Pos);
	const double Range=FVector2D::Distance(S.Alien.At,Player);
	const double Pace=FVector2D::Distance(S.PreviousPlayer,Player)/Dt;
	S.PreviousPlayer=Player;
	if(S.CheckDoors(Dt)) return;
	const FVector2D ToPlayer=(Player-S.Alien.At).GetSafeNormal();
	const double Radians=FMath::DegreesToRadians(S.Alien.Yaw);
	const bool Facing=FVector2D::DotProduct(ToPlayer,{FMath::Cos(Radians),FMath::Sin(Radians)})>-.2;
	const bool Low=S.M->Player->CrouchK>.5;
	// Use native sight against the shelf tops, counter and actual walls. Crouching lowers the target eye.
	const double Y=S.M->Player->GroundAt(S.Alien.At.X,S.Alien.At.Y,ShopFloor);
	FHitResult Hit;
	const FVector Origin=S47Three::ToUE(S.Alien.At.X,Y+1.55,S.Alien.At.Y);
	const bool Seen=Range<(Low?9.:16.) && (Facing||Range<2.8) &&
		!S.VisibleHit(Origin,S.M->Player->EyeUE(),Hit);
	S.HeardRest=FMath::Max(0.,S.HeardRest-Dt);
	const bool Heard=S.Threats>=2 && !Low && Pace>2.45 && Pace<5.5 && Range<11.;
	if(Heard && !Seen && !S.HasLast && S.HeardRest<=0)
	{
		S.Say(TEXT("Your boots scuff the concrete. Outside the footsteps stop, then turn toward the sound."));
		S.HeardRest=8.;
	}
	if(Seen || Heard) { S.HasLast=true; S.LastSeen=Player; S.Lost=0; }
	else if(S.HasLast && (S.Lost+=Dt)>4.5) S.HasLast=false;
	if(Seen && Range<.95)
	{
		S.Caught=true; S.Threats=0;
		S.Say(TEXT("Cold fingers close around your sleeve.")); return;
	}
	if((S.Repath-=Dt)<=0)
	{
		S.Repath=.75;
		if(S.HasLast) S.HuntGoal=S.LastSeen;
		else
		{
			const FVector2D Patrol[]={DoorOutside, AtTill, {7978.48,2076.78}, BayInside, BayOutside, Pavement};
			if(FVector2D::Distance(S.Alien.At,S.Search)<.45 || S.HuntPath.IsEmpty())
			{
				S.Search=Patrol[S.AtDoor%UE_ARRAY_COUNT(Patrol)];
				++S.AtDoor;
			}
			S.HuntGoal=S.Search;
		}
		S.HuntPath=S.Path(S.Alien.At,S.HuntGoal);
		if(S.HuntPath.IsEmpty() && S.DoorRest<=0)
		{
			const int32 Near=FVector2D::DistSquared(S.Alien.At,DoorOutside)<FVector2D::DistSquared(S.Alien.At,BayOutside)?0:1;
			for(int32 K=0; K<2; ++K)
			{
				const int32 D=(Near+K)%2;
				if(!S.Shut(D)) continue;
				S.HuntPath=S.Path(S.Alien.At,D==0?DoorOutside:BayOutside);
				if(!S.HuntPath.IsEmpty()) break;
			}
		}
	}
	S.Move(S.Alien,S.HuntPath,S.HasLast?2.65:1.45,Dt);
}
