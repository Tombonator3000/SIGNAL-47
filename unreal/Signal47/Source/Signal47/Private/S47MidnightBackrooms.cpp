#include "S47MidnightBackrooms.h"
#include "S47MidnightWatch.h"
#include "S47Flora.h"
#include "S47WorldLife.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "S47Audio.h"
#include "S47Main.h"
#include "S47MidnightStation.h"
#include "S47Props.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr double ShopFloor=5.446, Bay=6.158, Deck=6.358, Ceiling=Deck+2.72;
	const TCHAR* Tag=TEXT("midnight:backrooms");
	const TCHAR* Road=TEXT("road");
	FVector Room(int32 I,double X,double Y,double Z)
	{
		return {7969.93-(X-2.27),ShopFloor+Y,(I==0?2072.00:2069.65)-(Z-5.70)};
	}
	struct FDoor { double X,Z,Width; bool AlongX; const TCHAR* Name; };
	const FDoor Doors[]={
		{7969.93,2072.00,.96,false,TEXT("washroom door")},{7969.93,2069.65,.96,false,TEXT("washroom door")},
		{7971.38,2073.14,1.30,true,TEXT("stockroom door")},{7971.30,2067.41,1.50,true,TEXT("customer entrance")},
		{7966.79,2075.12,1.50,false,TEXT("receiving door")}};
	static_assert(UE_ARRAY_COUNT(Doors)==FS47MidnightBackrooms::DoorCount);
	FVector DoorAt(int32 I,double Side,double Up)
	{
		const auto& D=Doors[I]; return {D.X+(D.AlongX?Side:0.),ShopFloor+Up,D.Z-(D.AlongX?0.:Side)};
	}
	UMaterialInterface* Finish(const TCHAR* Name)
	{
		const FString Path=FString::Printf(TEXT("/Game/Free/Town/gas_station/Materials/M_%s.M_%s"),Name,Name);
		return LoadObject<UMaterialInterface>(nullptr,*Path);
	}
	void Traceable(UStaticMeshComponent* C)
	{
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
		C->SetCollisionResponseToChannel(ECC_GameTraceChannel1,ECR_Block);
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	FString LeafId(int32 I) {return FString::Printf(TEXT("%s:door%d"),Tag,I+1);}
}

template<class T> T* FS47MidnightBackrooms::Part()
{
	auto* Web=M->Web.Get();
	auto* C=NewObject<T>(Web);
	Web->AddInstanceComponent(C);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(Web->GetRootComponent());
	C->RegisterComponent();
	Parts.Add(C);
	return C;
}
UStaticMeshComponent* FS47MidnightBackrooms::Box(FVector At,FVector Size,const TCHAR* Material,bool Solid)
{
	auto* C=Part<UStaticMeshComponent>();
	C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
	C->SetMaterial(0,Finish(Material));
	C->SetWorldScale3D(FVector(Size.X,Size.Z,Size.Y));
	C->SetWorldLocation(S47Three::ToUE(At));
	if(Solid) Traceable(C); else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return C;
}
void FS47MidnightBackrooms::Block(double X0,double X1,double Z0,double Z1,const FString& Id)
{
	M->Web->CollidersMutable(Road).Add({X0,X1,Z0,Z1,Id});
}
void FS47MidnightBackrooms::Wall(double X0,double X1,double Z0,double Z1,double Bottom,double Top)
{
	Box({(X0+X1)*.5,(Bottom+Top)*.5,(Z0+Z1)*.5},{X1-X0,Top-Bottom,Z1-Z0},TEXT("InBlock"),true);
	Block(X0,X1,Z0,Z1,Tag);
}
void FS47MidnightBackrooms::Floor(double X0,double X1,double Z0,double Z1,double Y0,double Y1,bool AlongX)
{
	const double Run=AlongX?X1-X0:Z1-Z0;
	const double Angle=FMath::Atan2(Y1-Y0,Run), Thick=.80;
	const double CentreShift=.5*Thick*FMath::Sin(Angle);
	const double Length=FMath::Sqrt(Run*Run+FMath::Square(Y1-Y0));
	auto* C=Box({(X0+X1)*.5+(AlongX?CentreShift:0.),(Y0+Y1)*.5-Thick*.5*FMath::Cos(Angle),(Z0+Z1)*.5+(AlongX?0.:CentreShift)},
		{AlongX?Length:X1-X0,Thick,AlongX?Z1-Z0:Length},TEXT("ConcreteClean"),true);
	C->SetWorldRotation(FQuat(AlongX?-FVector::RightVector:FVector::ForwardVector,Angle));
	// Walkable erodes each individual zone by the capsule radius. Overlap adjacent
	// floor zones so the physical seams remain traversable in both directions.
	constexpr double Seam=.30;
	M->Web->ZonesMutable(Road).Add({X0-Seam,X1+Seam,Z0-Seam,Z1+Seam,Tag});
	AS47Props::AddFloor(X0,X1,Z0,Z1,Y0,Y1,AlongX?TEXT("x"):TEXT("z"),true,Tag);
}
void FS47MidnightBackrooms::Sign(const TCHAR* Words,FVector At,double Yaw,float Cm)
{
	auto* T=Part<UTextRenderComponent>();
	T->SetText(FText::FromString(Words)); T->SetWorldSize(Cm);
	T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
	T->SetTextRenderColor(FColor(229,219,177));
	T->SetWorldLocationAndRotation(S47Three::ToUE(At),FRotator(0,Yaw,0));
}
UPointLightComponent* FS47MidnightBackrooms::Light(double X,double Z,double H,double Radius,float Lumens)
{
	auto* L=Part<UPointLightComponent>();
	L->SetWorldLocation(S47Three::ToUE(X,H-.24,Z)); L->SetAttenuationRadius(Radius*100.);
	L->SetIntensityUnits(ELightUnits::Lumens); L->SetIntensity(Lumens);
	L->SetLightColor(FLinearColor(.95,1.,.86)); L->SetCastShadows(true);
	Lights.Add(L);
	return L;
}
void FS47MidnightBackrooms::Cubicle(int32 I)
{
	const double SignYaw=0.;
	auto RoomBox=[this](FVector At,FVector Size,const TCHAR* Material,bool Solid=false){
		return Box(At,Size,Material,Solid);
	};
	for(const TCHAR* Name:{TEXT("Shell"),TEXT("WC"),TEXT("Basin"),TEXT("Mirror"),TEXT("Towels"),TEXT("Tube")})
	{
		const FString Path=FString::Printf(TEXT("/Game/SaroToiletV2/Meshes/SM_SaroToiletV2_%s.SM_SaroToiletV2_%s"),Name,Name);
		auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
		if(!ensureMsgf(Mesh,TEXT("Missing Caliche washroom mesh %s"),*Path)) continue;
		auto* C=Part<UStaticMeshComponent>(); C->SetStaticMesh(Mesh);
		C->SetWorldLocationAndRotation(S47Three::ToUE(Room(I,0,0,0)),FRotator(0,180,0));
		if(FCString::Strcmp(Name,TEXT("WC"))==0) Fixtures[I]=C;
		if(FCString::Strcmp(Name,TEXT("Basin"))==0) Fixtures[I+2]=C;
		Traceable(C);
	}
	// The fixture atlas has inward-facing tiles. Give its shell actual opaque backing and walk collision.
	auto Panel=[&](double X0,double X1,double Z0,double Z1)
	{
		const FVector A=Room(I,X0,0,Z0), B=Room(I,X1,0,Z1);
		Wall(FMath::Min(A.X,B.X),FMath::Max(A.X,B.X),FMath::Min(A.Z,B.Z),FMath::Max(A.Z,B.Z),ShopFloor,ShopFloor+2.55);
	};
	Panel(2.21,2.31,4.72,5.22); Panel(2.21,2.31,6.18,6.96);
	Panel(4.31,4.41,4.72,6.96); Panel(2.31,4.31,4.72,4.82); Panel(2.31,4.31,6.86,6.96);
	RoomBox(Room(I,2.26,2.325,5.70),{.10,.45,.96},TEXT("InBlock"),true);
	auto Fixture=[&](double X0,double X1,double Z0,double Z1)
	{
		const FVector A=Room(I,X0,0,Z0),B=Room(I,X1,0,Z1);
		Block(FMath::Min(A.X,B.X),FMath::Max(A.X,B.X),FMath::Min(A.Z,B.Z),FMath::Max(A.Z,B.Z),Tag);
	};
	Fixture(3.71,4.30,5.02,5.68); Fixture(2.68,3.29,4.83,5.19);
	// The hardware stays bolted to the tile when the clerk takes the loose roll.
	RoomBox(Room(I,3.92,.72,4.828),{.18,.075,.016},TEXT("Chrome"));
	for(double Arm:{-.072,.072})
		RoomBox(Room(I,3.92+Arm,.72,4.872),{.014,.02,.086},TEXT("Chrome"));
	RoomBox(Room(I,3.92,.72,4.91),{.15,.014,.014},TEXT("Chrome"));
	Leaves[I]=RoomBox(Room(I,2.27,1.045,5.70),{.065,2.09,.98},TEXT("PaintBrown"),true);
	Grips[I]=RoomBox(Room(I,2.27,1.07,5.37),{.135,.165,.032},TEXT("Chrome"));
	// Fixed thumb plates flank the pocket opening and remain reachable with the leaf retracted.
	for(double X:{2.205,2.318})
		RoomBox(Room(I,X,1.07,6.245),{.018,.14,.082},TEXT("Chrome"));
	RoomBox(Room(I,2.19,2.30,5.70),{.028,.25,1.24},TEXT("SteelDark"));
	Sign(I==0?TEXT("WASHROOM  1"):TEXT("WASHROOM  2"),Room(I,2.169,2.30,5.70),SignYaw,9.f);
	Light(Room(I,3.30,0,5.84).X,Room(I,3.30,0,5.84).Z,ShopFloor+2.47,2.6,175.);
	// The baked fixture's bowl surface is at 27.4 cm; the tap outlet is at 94.5 cm.
	for(int32 Id:{I,I+2})
	{
		const bool Tap=Id>=2;
		auto* C=Box(Tap?Room(I,2.98,.831,4.975):Room(I,3.90,.28,5.35),Tap?FVector(.012,.218,.012):FVector(.216,.006,.176),TEXT("Glass"));
		C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
		C->SetVisibility(false); Water[Id]=C;
	}
	DoorState(I,false);
}
int32 FS47MidnightBackrooms::FixtureAtView(const FVector& Eye,const FVector& Forward) const
{
	if(!M.IsValid() || !M->Web) return INDEX_NONE;
	const auto P=S47Three::ToThree(Eye);
	if(P.X<7967.7 || P.X>7970.24 || P.Z<2068.30 || P.Z>2073.08) return INDEX_NONE;
	FHitResult Hit;
	if(!FS47MidnightStation::VisibleSurface(M.Get(),Eye,Eye+Forward*195.,Hit,true)) return INDEX_NONE;
	for(int32 I=0;I<4;++I) if(Fixtures[I].IsValid() && Hit.GetComponent()==Fixtures[I].Get()) return I;
	return INDEX_NONE;
}
FString FS47MidnightBackrooms::FixturePrompt(int32 I) const
{
	if(I<0 || I>=4) return {};
	if(FlowTime[I]>0.) return I<2?TEXT("Cistern refilling"):TEXT("Water running");
	return I<2?TEXT("Flush toilet"):TEXT("Wash hands");
}
bool FS47MidnightBackrooms::RunFixture(int32 I)
{
	if(I<0 || I>=4 || !Fixtures[I].IsValid() || !Water[I].IsValid() || FlowTime[I]>0.) return false;
	FlowTime[I]=I<2?2.8:1.65;
	Water[I]->SetVisibility(true);
	if(M.IsValid() && M->Audio) M->Audio->PourThree(S47Three::ToThree(Water[I]->GetComponentLocation()));
	UE_LOG(LogTemp,Display,TEXT("Caliche washroom %d: %s"),I%2+1,I<2?TEXT("cistern flushed"):TEXT("tap running"));
	return true;
}
int32 FS47MidnightBackrooms::RunningFixtures() const
{
	int32 Mask=0;
	for(int32 I=0;I<4;++I) if(FlowTime[I]>0.) Mask|=1<<I;
	return Mask;
}
void FS47MidnightBackrooms::MirrorFixtures(int32 Mask)
{
	for(int32 I=0;I<4;++I) if((Mask&~MirroredWater)&(1<<I)) RunFixture(I);
	MirroredWater=Mask;
}
void FS47MidnightBackrooms::StepFixtures(double Dt)
{
	for(int32 I=0;I<4;++I)
	{
		if(FlowTime[I]<=0. || !Water[I].IsValid()) continue;
		FlowTime[I]=FMath::Max(0.,FlowTime[I]-Dt);
		if(I<2)
		{
			const double T=2.8-FlowTime[I];
			const double Fill=FMath::Clamp(FMath::Abs(T-.75)/(T<.75?.75:2.05),0.,1.);
			Water[I]->SetWorldScale3D({.118+.098*Fill,.095+.081*Fill,.006});
			Water[I]->SetWorldLocation(S47Three::ToUE(Room(I,3.90,.278+.022*Fill,5.35)));
		}
		Water[I]->SetVisibility(FlowTime[I]>0.);
	}
}
void FS47MidnightBackrooms::DoorState(int32 I,bool Open)
{
	const auto& D=Doors[I];
	const double SlideSide=(I==2 || I==3)?-1.:1.;
	const double Offset=Open?SlideSide*(D.Width+.08):0.;
	if(!Leaves[I].IsValid() || !Grips[I].IsValid()) return;
	Leaves[I]->SetWorldLocation(S47Three::ToUE(DoorAt(I,Offset,1.045)));
	Grips[I]->SetWorldLocation(S47Three::ToUE(DoorAt(I,Offset-D.Width*.34,1.07)));
	const FString Id=LeafId(I);
	M->Web->CollidersMutable(Road).RemoveAll([&](const FS47Rect& R){return R.Id==Id;});
	if(Open) OpenDoors|=1<<I;
	else
	{
		OpenDoors&=~(1<<I);
		const double HalfX=D.AlongX?D.Width*.5:.04, HalfZ=D.AlongX?.04:D.Width*.5;
		Block(D.X-HalfX,D.X+HalfX,D.Z-HalfZ,D.Z+HalfZ,Id);
	}
}
int32 FS47MidnightBackrooms::FacingDoor() const
{
	return M.IsValid() && M->Player ? FacingDoor(M->Player->EyeUE(),M->Player->ForwardUE()) : INDEX_NONE;
}
int32 FS47MidnightBackrooms::FacingDoor(const FVector& Eye,const FVector& Forward) const
{
	const FVector P=S47Three::ToThree(Eye);
	if(!M.IsValid() || P.Y<ShopFloor+.25 || P.Y>ShopFloor+2.05) return INDEX_NONE;
	for(int32 I=0;I<DoorCount;++I)
	{
		const auto& D=Doors[I]; if(!Leaves[I].IsValid()) continue;
		const FVector At=DoorAt(I,0.,1.07);
		const double DX=FMath::Abs(P.X-D.X), DZ=FMath::Abs(P.Z-D.Z);
		if((D.AlongX?DZ:DX)>1.70 || (D.AlongX?DX:DZ)>D.Width*.5+.24) continue;
		const FVector Jamb=DoorAt(I,D.Width*.5+.065,1.07);
		for(const FVector& Target:{At,Jamb})
		{
			const FVector To=S47Three::ToUE(Target)-Eye;
			if(To.GetSafeNormal().Dot(Forward)>.945)
			{
				FHitResult Hit;
				if(!FS47MidnightStation::VisibleSurface(M.Get(),Eye,S47Three::ToUE(Target),Hit,true) || Hit.Distance+14.>=To.Size()) return I;
			}
		}
	}
	return INDEX_NONE;
}
FString FS47MidnightBackrooms::DoorPrompt() const
{
	const int32 I=FacingDoor(); if(I==INDEX_NONE) return {};
	return DoorAction(I,(OpenDoors&(1<<I))!=0);
}
FString FS47MidnightBackrooms::DoorAction(int32 I,bool Open)
{
	return I>=0 && I<DoorCount ? FString(Open?TEXT("Close "):TEXT("Open "))+Doors[I].Name : FString();
}
bool FS47MidnightBackrooms::UseDoor(const TOptional<FVector2D>& Partner)
{
	const int32 I=FacingDoor(); if(I==INDEX_NONE) return false;
	const FVector P=M->Player->Pos;
	SetDoor(I,(OpenDoors&(1<<I))==0,FVector2D(P.X,P.Z),Partner);
	return true;
}
bool FS47MidnightBackrooms::SetDoor(int32 I,bool Open,const FVector2D& Clerk,const TOptional<FVector2D>& Partner)
{
	if(I<0 || I>=DoorCount || !Leaves[I].IsValid() || !M.IsValid() || ((OpenDoors&(1<<I))!=0)==Open) return false;
	const FVector At=DoorAt(I,0.,1.07);
	const FDoor& D=Doors[I];
	auto InOpening=[&D](const FVector2D& P){
		const double X=FMath::Abs(P.X-D.X), Z=FMath::Abs(P.Y-D.Z);
		return (D.AlongX?Z:X)<.36 && (D.AlongX?X:Z)<D.Width*.5+.30;
	};
	if(!Open && (InOpening(Clerk) || (Partner.IsSet() && InOpening(Partner.GetValue())))) return false;
	DoorState(I,Open);
	if(M->Audio) M->Audio->Play(TEXT("door_metal"),.42f,S47Three::ToUE(At),1.12f);
	return true;
}
bool FS47MidnightBackrooms::InWorkArea(const FVector2D& P)
{
	auto Box=[&P](double X0,double X1,double Z0,double Z1)
	{
		return P.X>=X0 && P.X<=X1 && P.Y>=Z0 && P.Y<=Z1;
	};
	// The existing sales floor, workshop, physical doorways and marked service yard.
	// The adjoining highway and the rest of Caliche remain outside this floor assignment.
	// The two paths go round opposite ends of the original building. The western path
	// continues past the receiving ramp so the clerk can return with either door shut.
	return Box(7966.73,7972.95,2067.35,2077.35)
		|| Box(7970.30,7972.30,2062.73,2067.65)
		|| Box(7969.9,7986.65,2062.70,2063.85) || Box(7985.25,7986.65,2063.,2067.90)
		|| Box(7960.95,7971.61,2062.63,2064.0) || Box(7959.55,7965.55,2063.,2097.22)
		|| Box(7960.95,7967.1,2073.85,2076.36) || Box(7961.05,7987.40,2096.50,2097.35)
		|| Box(7973.25,7982.74,2066.25,2088.00)
		|| Box(7982.00,7986.10,2083.38,2084.88)
		|| Box(7983.91,7986.10,2084.52,2088.37)
		|| Box(7974.20,7986.65,2088.12,2094.80)
		|| Box(7979.64,7981.16,2094.45,2097.40)
		|| Box(7979.88,7987.32,2096.65,2097.42)
		|| Box(7986.69,7987.39,2067.10,2097.30)
		|| Box(7982.32,7987.39,2066.62,2067.79);
}
void FS47MidnightBackrooms::MirrorDoors(int32 Bits)
{
	if(!M.IsValid()) return;
	for(int32 I=0;I<DoorCount;++I) if((Bits^OpenDoors)&(1<<I)) DoorState(I,(Bits&(1<<I))!=0);
}
void FS47MidnightBackrooms::ClearGroundCover()
{
	// The four areas have actual concrete underfoot. Keep gravel and all plants rooted outside them.
	const FBox2D Slabs[]={
		{{7966.73,2067.35},{7972.95,2077.35}},{{7970.41,2063.05},{7972.25,2067.35}},
		{{7962.53,2074.20},{7966.73,2076.04}},{{7974.20,2088.12},{7986.65,2094.80}},{{7982.58,2083.46},{7985.97,2084.83}},
		{{7983.99,2084.83},{7985.97,2088.12}},{{7979.64,2094.80},{7981.16,2097.12}}};
	if(M->Life) for(const auto& Flora:M->Life->Flora)
	{
		if(!Flora || Flora->Spec.Name!=TEXT("road")) continue;
		RoadFlora=Flora; Flora->SetIndoorFootprint(Slabs); break;
	}
	AS47Web* Web=M->Web.Get();
	for(int32 I=0;I<Web->PartCount();++I)
	{
		const auto* Node=Web->Node(I);
		if(!Node || !(Node->Name.StartsWith(TEXT("nature:Grass_")) || Node->Name.StartsWith(TEXT("nature:Sage_")) ||
			Node->Name.StartsWith(TEXT("nature:Yucca_")) || Node->Name.StartsWith(TEXT("nature:Juniper_")))) continue;
		auto* Batch=Cast<UHierarchicalInstancedStaticMeshComponent>(Node->Comp.Get());
		if(!Batch) continue;
		TSet<int32> Selected;
		for(const FBox2D& R:Slabs)
		{
			const FBox Query(S47Three::ToUE(R.Min.X,2.,R.Min.Y),S47Three::ToUE(R.Max.X,10.,R.Max.Y));
			for(int32 Index:Batch->GetInstancesOverlappingBox(Query,true))
			{
				FTransform World;
				if(!Batch->GetInstanceTransform(Index,World,true)) continue;
				const FVector Root=S47Three::ToThree(World.GetLocation());
				if(R.IsInsideOrOn(FVector2D(Root.X,Root.Z))) Selected.Add(Index);
			}
		}
		for(int32 Index:Selected)
		{
			FTransform Original;
			if(!Batch->GetInstanceTransform(Index,Original,false)) continue;
			FTransform Folded=Original;
			Folded.SetScale3D(Original.GetScale3D()*.0001);
			if(Batch->UpdateInstanceTransform(Index,Folded,false,false,true))
				IndoorPlants.Add({Batch,Index,Original});
		}
		if(Selected.Num()) { Batch->MarkRenderStateDirty(); Batch->BuildTreeIfOutdated(false,true); }
	}
	UE_LOG(LogTemp,Display,TEXT("Caliche backroom: covered %d rooted plants from authored nature batches"),IndoorPlants.Num());
}
void FS47MidnightBackrooms::RestoreGroundCover()
{
	if(const auto Flora=RoadFlora.Pin()) Flora->SetIndoorFootprint({});
	RoadFlora.Reset();
	if(IndoorPlants.IsEmpty()) return;
	TSet<UHierarchicalInstancedStaticMeshComponent*> Touched;
	int32 Restored=0;
	for(const FIndoorPlant& P:IndoorPlants) if(auto* Batch=P.Batch.Get())
	{
		FTransform Current, Folded=P.Original;
		Folded.SetScale3D(P.Original.GetScale3D()*.0001);
		// Never restore an index that has since been replaced by another world or another plant.
		if(!Batch->GetInstanceTransform(P.Index,Current,false) || !Current.Equals(Folded,.00001)) continue;
		if(Batch->UpdateInstanceTransform(P.Index,P.Original,false,false,true)) { Touched.Add(Batch); ++Restored; }
	}
	for(auto* Batch:Touched) { Batch->MarkRenderStateDirty(); Batch->BuildTreeIfOutdated(false,true); }
	UE_LOG(LogTemp,Display,TEXT("Caliche backroom: restored %d/%d authored plant transforms"),Restored,IndoorPlants.Num());
	IndoorPlants.Reset();
}

void FS47MidnightBackrooms::WestWing()
{
	constexpr double Top=ShopFloor+2.65;
	const double PublicGrade=M->Player->GroundAt(7971.30,2063.05,ShopFloor);
	const double ReceivingGrade=M->Player->GroundAt(7962.53,2075.12,ShopFloor);
	Floor(7966.73,7972.95,2067.35,2077.35,ShopFloor,ShopFloor);
	Floor(7970.41,7972.25,2063.05,2067.35,PublicGrade,ShopFloor);
	Floor(7962.53,7966.73,2074.20,2076.04,ReceivingGrade,ShopFloor,true);
	// These zones remain at the actual terrain elevation. They also work in bonus visits
	// where open-land walking is disabled. The two ends meet the existing forecourt.
	auto Path=[this](double X0,double X1,double Z0,double Z1){
		M->Web->ZonesMutable(Road).Add({X0-.30,X1+.30,Z0-.30,Z1+.30,Tag});
	};
	Path(7961.1,7986.65,2062.70,2063.85); Path(7985.25,7986.65,2063.,2067.9);
	Path(7959.55,7965.55,2063.,2097.22); Path(7960.95,7967.,2073.85,2076.36);
	Path(7961.05,7987.40,2096.50,2097.35); Path(7986.6,7987.46,2066.7,2097.12);
	// Four independent exterior walls, including a solid wall against the unchanged original.
	Wall(7972.83,7972.95,2067.35,2077.35,ShopFloor,Top);
	Wall(7966.73,7972.83,2077.23,2077.35,ShopFloor,Top);
	Wall(7966.73,7970.55,2067.35,2067.47,ShopFloor,Top);
	Wall(7972.05,7972.83,2067.35,2067.47,ShopFloor,Top);
	Wall(7966.73,7966.85,2067.47,2074.37,ShopFloor,Top);
	Wall(7966.73,7966.85,2075.87,2077.23,ShopFloor,Top);
	Wall(7966.85,7970.73,2073.08,2073.20,ShopFloor,Top);
	Wall(7972.03,7972.83,2073.08,2073.20,ShopFloor,Top);
	// Plumbing chase and cubicle frontage.
	Wall(7969.89,7969.99,2072.98,2073.08,ShopFloor,Top);
	Wall(7969.89,7969.99,2070.63,2070.74,ShopFloor,Top);
	Wall(7969.89,7969.99,2067.47,2068.39,ShopFloor,Top);
	Box({7969.84,Top+.085,2072.35},{6.22,.17,10.12},TEXT("Roof"),true);
	Cubicle(0); Cubicle(1);
	for(int32 I=2;I<DoorCount;++I)
	{
		const auto& D=Doors[I];
		auto Board=[&](double Length,double Depth,double Height,double Side,double Up,const TCHAR* Material,bool Solid=false)
		{
			return Box(DoorAt(I,Side,Up),{D.AlongX?Length:Depth,Height,D.AlongX?Depth:Length},Material,Solid);
		};
		Board(D.Width,.12,Top-ShopFloor-2.10,0.,(Top-ShopFloor+2.10)*.5,TEXT("InBlock"),true);
		Leaves[I]=Board(D.Width,.07,2.09,0.,1.045,I==2?TEXT("PaintBrown"):TEXT("PaintBlueLift"),true);
		Grips[I]=Board(.10,.13,.16,-D.Width*.34,1.07,TEXT("Chrome"));
		Board(.10,.15,.16,D.Width*.5+.065,1.07,TEXT("Chrome"));
		DoorState(I,false);
	}
	// Separate enamel plates from the masonry. The hood lights the outward face
	// even with the receiving door closed and keeps the approach out of the glare.
	for(int32 I:{3,4})
	{
		const bool Public=I==3;
		const FVector Out=Public?FVector(0,0,-1):FVector(-1,0,0);
		const FVector Face=DoorAt(I,0.,2.35)+Out*.06;
		auto Trim=[&](double Width,double Height,double Depth,double Up,double Offset,const TCHAR* Mat)
		{
			return Box(Face+Out*Offset+FVector(0,Up,0),
				Public?FVector(Width,Height,Depth):FVector(Depth,Height,Width),Mat);
		};
		Trim(1.86,.31,.035,0.,.018,TEXT("Rubber"));
		Sign(Public?TEXT("CUSTOMER RESTROOMS"):TEXT("GOODS RECEIVING"),Face+Out*.045,Public?-90.:180.,14.f);
		Trim(1.62,.045,.35,.26,.17,TEXT("Galv"));
		Trim(1.62,.068,.025,.235,.333,TEXT("Galv"));
		Tubes.Add(Trim(1.42,.018,.065,.224,.255,TEXT("InTube")));
		const FVector Along=Public?FVector(1,0,0):FVector(0,0,1);
		for(double Offset:{-.46,.46})
		{
			const FVector Lamp=Face+Out*.255+Along*Offset;
			auto* Wash=Light(Lamp.X,Lamp.Z,Face.Y+.445,2.6,32.);
			Wash->SetSpecularScale(0.f);
		}
		Trim(1.72,.30,.032,0.,-.139,TEXT("SteelDark"));
		Sign(Public?TEXT("EXIT  /  PUMPS"):TEXT("EXIT  /  DELIVERIES"),
			Face-Out*.166,Public?90.:0.,12.f);
	}
	Box({7971.38,ShopFloor+2.35,2073.062},{1.50,.30,.033},TEXT("SteelDark"));
	Sign(TEXT("STAFF  /  STOCK"),{7971.38,ShopFloor+2.35,2073.036},-90,12.f);
	// Guide the customer around the shop gable from the original forecourt; a freestanding
	// board leaves the original shop facade, window, entrance and checkout untouched.
	const double SignGrade=M->Player->GroundAt(7985.56,2062.45,4.7);
	Box({7985.56,SignGrade+.65,2062.45},{.08,1.30,.08},TEXT("Galv"));
	Box({7985.56,SignGrade+1.35,2062.45},{1.25,.39,.06},TEXT("SteelDark"));
	Sign(TEXT("<    RESTROOMS"),{7985.56,SignGrade+1.35,2062.489},90,10.);
	for(double X:{7968.08,7969.53,7971.03,7972.40}) for(double Z:{2076.41,2076.95})
		Box({X,ShopFloor+.68,Z},{.047,1.36,.047},TEXT("SteelDark"),true);
	for(double H:{.19,1.04})
		Box({7970.25,ShopFloor+H,2076.67},{4.36,.045,.56},TEXT("Galv"),true);
	Block(7968.05,7972.45,2076.38,2076.98,Tag);
	const TCHAR* Labels[]={TEXT("COLA"),TEXT("CRACKERS"),TEXT("AA CELLS")};
	for(int32 I=0;I<3;++I)
	{
		const double X=7968.78+1.5*I;
		Box({X,ShopFloor+.94,2076.387},{.69,.12,.018},TEXT("SteelDark"));
		Sign(Labels[I],{X,ShopFloor+.94,2076.373},-90,6.2);
	}
	for(const FVector2D P:{FVector2D(7970.01,2074.94),FVector2D(7971.58,2070.35)})
	{
		Box({P.X,Top-.04,P.Y},{.22,.08,1.10},TEXT("Galv"));
		Tubes.Add(Box({P.X,Top-.093,P.Y},{.16,.035,1.02},TEXT("InTube")));
		Light(P.X,P.Y,Top,4.8,520.);
	}
}
void FS47MidnightBackrooms::Start(US47Main* Owner)
{
	Stop();
	if(!Owner || !Owner->Web || !Owner->Player) return;
	M=Owner;
	// The security camera's capture origin sits just beyond the lens on the housing.
	for(const auto& Camera:S47MidnightWatch::Cameras)
	{
		const FVector Direction=(Camera.Aim-Camera.Mount).GetSafeNormal();
		const FRotator Rotation=S47Three::DirToUE(Direction).Rotation();
		Box(Camera.Mount-Direction*.24+FVector(0,.14,0),{.05,.27,.05},TEXT("Galv"));
		Box(Camera.Mount-Direction*.20,{.29,.14,.13},TEXT("SteelDark"))->SetWorldRotation(Rotation);
		Box(Camera.Mount-Direction*.06,{.08,.085,.08},TEXT("Chrome"))->SetWorldRotation(Rotation);
		Box(Camera.Mount-Direction*.015,{.015,.065,.065},TEXT("SteelDark"))->SetWorldRotation(Rotation);
	}
	// The existing service shutter, loading dock and steps remain part of the walk.
	// Start the visible slab just past the dock, with no co-planar surface on the old concrete.
	Floor(7983.58,7985.97,2083.46,2084.83,Bay,Bay);
	Floor(7983.99,7985.97,2084.83,2085.00,Bay,Bay);
	Floor(7983.99,7985.97,2085.00,2087.00,Bay,Deck);
	Floor(7983.99,7985.97,2087.00,2088.12,Deck,Deck);
	Floor(7974.20,7986.65,2088.12,2094.80,Deck,Deck);
	// The original grade rises to 6.33 at the north end of this exit landing.
	Floor(7979.64,7981.16,2094.80,2097.12,Deck,6.325);
	M->Web->ZonesMutable(Road).Add({7979.58,7987.40,2096.40,2097.72,Tag});
	Wall(7983.59,7985.97,2083.41,2083.51,Bay,Ceiling);
	Wall(7985.87,7985.97,2083.51,2088.12,Bay,Ceiling);
	Wall(7982.68,7984.09,2084.77,2084.87,Bay,Ceiling);
	Wall(7983.99,7984.09,2084.87,2088.12,Bay,Ceiling);
	Box({7984.32,Ceiling+.075,2084.14},{3.30,.15,1.55},TEXT("Roof"),true);
	Box({7984.98,Ceiling+.075,2086.51},{1.98,.15,3.34},TEXT("Roof"),true);
	Wall(7974.20,7974.32,2088.12,2094.80,Deck,Ceiling);
	Wall(7986.53,7986.65,2088.12,2094.80,Deck,Ceiling);
	Wall(7974.32,7984.09,2088.12,2088.24,Deck,Ceiling);
	Wall(7985.87,7986.53,2088.12,2088.24,Deck,Ceiling);
	Wall(7974.32,7979.64,2094.68,2094.80,Deck,Ceiling);
	Wall(7981.16,7986.53,2094.68,2094.80,Deck,Ceiling);
	Box({7980.40,Deck+2.48,2094.74},{1.52,.48,.12},TEXT("Galv"),true);
	Box({7980.425,Ceiling+.085,2091.46},{12.67,.17,6.90},TEXT("Roof"),true);
	// The yard gate is clipped back against the outside wall; both approach lanes stay open.
	Box({7981.23,Deck+1.065,2095.45},{.06,2.13,1.35},TEXT("PaintBlueLift"),true);
	Block(7981.20,7981.26,2094.80,2096.125,Tag);
	Box({7981.18,Deck+1.08,2095.48},{.055,.035,.72},TEXT("Chrome"));
	Sign(TEXT("EXIT  /  YARD"),{7980.40,Deck+2.45,2094.66},-90,12);
	Sign(TEXT("CALICHE   /   SERVICE YARD"),{7982.83,Deck+1.72,2094.815},90,12);
	// At the end of the north landing the clerk faces the yard boundary. Mark the turn
	// back to the pumps and keep the signpost off the crosswise walking lane.
	Box({7980.99,Deck+.80,2097.56},{.07,1.60,.07},TEXT("Galv"),true);
	Block(7980.95,7981.03,2097.52,2097.60,Tag);
	Box({7980.99,Deck+1.68,2097.56},{1.25,.36,.04},TEXT("SteelDark"),true);
	Sign(TEXT("<  PUMPS"),{7980.99,Deck+1.68,2097.531},-90,11.);
	Box({7981.54,Deck+2.27,2094.90},{.39,.11,.19},TEXT("Galv"),true);
	Tubes.Add(Box({7981.54,Deck+2.20,2094.94},{.32,.06,.12},TEXT("InTube")));
	Light(7981.54,2095.03,Deck+2.36,5.3,270.);
	Sign(TEXT("SERVICE PARTS"),{7985.86,Bay+1.86,2084.12},180,10);
	// The mechanic's spares fill the former north alcoves. Keep the service aisle and exit clear.
	for(const FVector2D P:{FVector2D(7975.22,2093.16),FVector2D(7985.64,2092.99)})
	{
		Box({P.X,Deck+.93,P.Y},{1.12,1.86,.57},TEXT("SteelDark"),true);
		Block(P.X-.56,P.X+.56,P.Y-.285,P.Y+.285,Tag);
		for(double H:{.39,.94,1.49})
		{
			Box({P.X,Deck+H,P.Y-.297},{1.04,.51,.024},TEXT("PaintBlueLift"));
			Box({P.X,Deck+H+.12,P.Y-.325},{.22,.025,.035},TEXT("Chrome"));
		}
	}
	// A pallet of sealed returns breaks sight through the room; either side has a full-height aisle.
	Box({7982.43,Deck+.075,2091.04},{1.16,.15,1.30},TEXT("PaintBrown"),true);
	for(int32 L=0;L<3;++L) for(int32 J=0;J<2;++J)
	{
		const FVector At(7982.43,Deck+.15+.24+L*.48,2090.72+.635*J);
		Box(At,{1.07,.473,.616},TEXT("Cardboard"),true);
		Box(At+FVector(0,.238,0),{.048,.006,.616},TEXT("PaintBrown"));
	}
	Block(7981.85,7983.01,2090.39,2091.69,Tag);
	for(const FVector2D At:{FVector2D(7977.65,2090.15),FVector2D(7981.33,2093.12),FVector2D(7984.97,2085.46)})
	{
		Box({At.X,Ceiling-.04,At.Y},{.22,.08,1.19},TEXT("Galv"));
		Tubes.Add(Box({At.X,Ceiling-.092,At.Y},{.16,.035,1.12},TEXT("InTube")));
		Light(At.X,At.Y,Ceiling,4.5,540.);
	}
	WestWing();
	ClearGroundCover();
}
void FS47MidnightBackrooms::Power(bool On)
{
	for(auto L:Lights) if(L.IsValid()) L->SetVisibility(On);
	for(auto T:Tubes) if(T.IsValid()) T->SetMaterial(0,Finish(On?TEXT("InTube"):TEXT("InTubeDead")));
}
void FS47MidnightBackrooms::Stop()
{
	RestoreGroundCover();
	if(M.IsValid() && M->Web)
	{
		auto Ours=[](const FS47Rect& R){return R.Id.StartsWith(Tag);};
		M->Web->ZonesMutable(Road).RemoveAll(Ours); M->Web->CollidersMutable(Road).RemoveAll(Ours);
		AS47Props::RemoveFloors(Tag);
	}
	for(int32 I=Parts.Num()-1;I>=0;--I) if(Parts[I].IsValid()) Parts[I]->DestroyComponent();
	Parts.Reset(); Lights.Reset(); Tubes.Reset(); OpenDoors=0; MirroredWater=0;
	for(double& Time:FlowTime) Time=0.;
	M.Reset();
}
bool FS47MidnightBackrooms::Anchor(FName Key,FVector& Stand,FVector& Aim)
{
	struct FWalkMark {const TCHAR* Id; FVector At;};
	static const FWalkMark Route[]={
		{TEXT("BackShopApproach"),{7985.90,4.68,2063.25}},{TEXT("BackHall"),{7971.36,ShopFloor,2070.28}},
		{TEXT("BackReceivingApron"),{7964.53,ShopFloor,2075.12}},
		{TEXT("BackBay"),{7981.60,Bay,2084.15}},{TEXT("BackBend"),{7984.95,Bay,2084.15}},
		{TEXT("BackRampLow"),{7984.95,Bay,2085.00}},{TEXT("BackRampHigh"),{7984.95,Deck,2087.00}},
		{TEXT("BackEntry"),{7984.95,Deck,2089.45}},{TEXT("BackYard"),{7980.4,6.33,2096.9}},
		{TEXT("BackAisle"),{7980.4,Deck,2090.05}}};
	for(const FWalkMark& Mark:Route) if(Key==FName(Mark.Id)) {Stand=Mark.At; Aim=Stand+FVector(0,1.1,0); return true;}
	const FName Stock[]={TEXT("BackStockCola"),TEXT("BackStockCrackers"),TEXT("BackStockBatteries")};
	for(int32 I=0;I<3;++I) if(Key==Stock[I])
	{
		const double X=7968.78+I*1.5;
		Stand={X,ShopFloor,2075.55}; Aim={X,ShopFloor+1.062,2076.67}; return true;
	}
	if(Key==TEXT("BackExit") || Key==TEXT("BackGoodsDoor")) {Stand={7967.78,ShopFloor,2075.12}; Aim=DoorAt(4,0.,1.07); return true;}
	if(Key==TEXT("BackStaffDoor")) {Stand={7971.38,ShopFloor,2072.10}; Aim=DoorAt(2,0.,1.07); return true;}
	if(Key==TEXT("BackCustomerEntry")) {Stand={7971.30,ShopFloor,2068.51}; Aim=DoorAt(3,0.,1.07); return true;}
	if(Key==TEXT("ServiceYardExit")) {Stand={7980.40,Deck,2093.65}; Aim={7980.40,Deck+1.1,2094.78}; return true;}
	for(int32 I=0;I<2;++I)
	{
		auto Is=[&](const TCHAR* Stem){return Key==FName(*FString::Printf(TEXT("%s%d"),Stem,I+1));};
		if(Is(TEXT("BackDoor"))) {Stand=Room(I,1.48,0,5.70); Aim=Room(I,2.27,1.07,5.70); return true;}
		Stand=Room(I,3.16,0,5.73);
		if(Is(TEXT("BackToilet"))) {Aim=Room(I,3.98,.43,5.35); return true;}
		if(Is(TEXT("BackBasin"))) {Aim=Room(I,2.98,.84,4.83); return true;}
		if(Is(TEXT("BackPaper"))) {Aim=Room(I,3.92,.72,4.91); return true;}
	}
	return false;
}
