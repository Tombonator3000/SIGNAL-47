#include "S47MidnightPaper.h"
#include "S47Main.h"
#include "S47MidnightStation.h"
#include "S47Three.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

void FS47MidnightPaper::Start(US47Main* Game)
{
	Stop();
	auto* Cylinder = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (!Cylinder) return;
	auto Make = [&](USceneComponent* Parent, const TCHAR* Material) {
		auto* Part = NewObject<UStaticMeshComponent>(Game->Web.Get());
		Game->Web->AddInstanceComponent(Part);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetupAttachment(Parent);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetStaticMesh(Cylinder);
		if (auto* Mat = LoadObject<UMaterialInterface>(nullptr,Material)) Part->SetMaterial(0,Mat);
		Part->RegisterComponent();
		return Part;
	};
	const FName Anchors[] = {TEXT("BackPaper1"),TEXT("BackPaper2")};
	for (int32 I=0; I<2; ++I)
	{
		FVector Stand, At;
		if (!FS47MidnightStation::Anchor(Anchors[I],Stand,At)) continue;
		FRoll& Roll = Rolls[I];
		auto* Body = Make(Game->Web->GetRootComponent(),TEXT("/Game/Free/Town/gas_station/Materials/M_Paper"));
		Body->SetWorldLocationAndRotation(S47Three::ToUE(At),FRotator(90,180,0));
		Body->SetWorldScale3D({.12,.12,.115});
		auto* Core = Make(Body,TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBrown"));
		Core->SetRelativeScale3D({.31,.31,1.012});
		Roll.Body=Body; Roll.Core=Core;
	}
}

void FS47MidnightPaper::Stop()
{
	Held=INDEX_NONE;
	for (FRoll& Roll : Rolls)
	{
		if (Roll.Core.IsValid()) Roll.Core->DestroyComponent();
		if (Roll.Body.IsValid()) Roll.Body->DestroyComponent();
		Roll={};
	}
}

UStaticMeshComponent* FS47MidnightPaper::Mesh(int32 Index) const
{
	return Index>=0 && Index<2 ? Rolls[Index].Body.Get() : nullptr;
}

int32 FS47MidnightPaper::AimedAt(US47Main* Game) const
{
	const FVector Eye=Game->Player->EyeUE(), Forward=Game->Player->ForwardUE();
	for (int32 I=0; I<2; ++I)
	{
		const auto* Part=Mesh(I);
		if (!Part || Rolls[I].Moving || I==Held) continue;
		const FVector To=Part->GetComponentLocation()-Eye;
		const double Along=FVector::DotProduct(To,Forward);
		if (Along<=0. || To.SizeSquared()>FMath::Square(235.) || (To-Forward*Along).SizeSquared()>FMath::Square(17.)) continue;
		FHitResult Hit;
		if (!FS47MidnightStation::VisibleSurface(Game,Eye,Eye+To,Hit,true) || Hit.Distance+5.>=To.Size()) return I;
	}
	return INDEX_NONE;
}

void FS47MidnightPaper::PickUp(US47Main* Game,int32 Index)
{
	if (Holding() || !Mesh(Index)) return;
	Held=Index;
	Step(Game,0.);
}

void FS47MidnightPaper::Release(US47Main* Game,bool Throw)
{
	if (!Holding()) return;
	FRoll& Roll=Rolls[Held];
	Held=INDEX_NONE;
	Roll.Moving=true;
	Roll.Velocity=Throw ? Game->Player->ForwardUE()*420.+FVector(0,0,75) : FVector(0,0,-30);
}

void FS47MidnightPaper::Step(US47Main* Game,double Dt)
{
	for (int32 I=0; I<2; ++I)
	{
		FRoll& Roll=Rolls[I];
		auto* Part=Mesh(I);
		if (!Part) continue;
		if (I==Held)
		{
			const FVector F=Game->Player->ForwardUE();
			const FVector Side=FVector::CrossProduct(FVector::UpVector,F).GetSafeNormal();
			const FVector Eye=Game->Player->EyeUE();
			const FVector CameraUp=FVector::CrossProduct(F,Side).GetSafeNormal();
			FVector Grip=Eye+F*49.+Side*31.-CameraUp*18.;
			FHitResult Hit;
			if (FS47MidnightStation::VisibleSurface(Game,Eye,Grip,Hit,true))
				Grip=Eye+(Grip-Eye).GetSafeNormal()*FMath::Max(0.,double(Hit.Distance)-7.);
			Part->SetWorldLocationAndRotation(Grip,FQuat::FindBetweenNormals(FVector::UpVector,(Side+.4*F).GetSafeNormal()));
			continue;
		}
		if (!Roll.Moving) continue;
		for (double Left=FMath::Min(Dt,.25); Left>UE_SMALL_NUMBER && Roll.Moving;)
		{
			const double Slice=FMath::Min(Left,1./60.);
			Left-=Slice;
			const FVector From=Part->GetComponentLocation();
			Roll.Velocity.Z-=980.*Slice;
			FVector To=From+Roll.Velocity*Slice;
			FHitResult Hit;
			if (FS47MidnightStation::VisibleSurface(Game,From,To,Hit,true))
			{
				To=Hit.ImpactPoint+Hit.ImpactNormal*6.;
				Roll.Velocity=FVector::VectorPlaneProject(Roll.Velocity,Hit.ImpactNormal)*.45;
				if (Hit.ImpactNormal.Z>.55) Roll.Moving=false;
			}
			const FVector City=S47Three::ToThree(To);
			const double Ground=Game->Player->GroundAt(City.X,City.Z,City.Y)*100.+6.;
			if (To.Z<=Ground) { To.Z=Ground; Roll.Moving=false; }
			Part->SetWorldLocation(To);
		}
	}
}
