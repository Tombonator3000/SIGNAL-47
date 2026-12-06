#pragma once
#include "CoreMinimal.h"

class US47Main;
class USceneComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInterface;

class FS47MidnightBackrooms
{
public:
	void Start(US47Main* Owner);
	void Stop();
	static constexpr int32 DoorCount=5;
	static FString DoorAction(int32 Index,bool Open);
	void Power(bool On);
	FString DoorPrompt() const;
	bool UseDoor(const TOptional<FVector2D>& Partner);
	int32 FacingDoor(const FVector& Eye,const FVector& Forward) const;
	bool SetDoor(int32 Index,bool Open,const FVector2D& Clerk,const TOptional<FVector2D>& Partner);
	static bool InWorkArea(const FVector2D& At);
	int32 DoorBits() const { return OpenDoors; }
	void MirrorDoors(int32 Bits);
	static bool Anchor(FName Key,FVector& Stand,FVector& Aim);

private:
	void DoorState(int32 Index,bool Open);
	int32 FacingDoor() const;
	void Cubicle(int32 Index);
	bool OpenShopWall();
	void RestoreShopWall();
	void SouthWing();
	void ClearGroundCover();
	void RestoreGroundCover();
	struct FIndoorPlant
	{
		TWeakObjectPtr<class UHierarchicalInstancedStaticMeshComponent> Batch;
		int32 Index;
		FTransform Original;
	};
	TArray<FIndoorPlant> IndoorPlants;
	TWeakPtr<class FS47Flora> RoadFlora;
	void Light(double X,double Z,double Ceiling,double Radius,float Lumens);
	void Wall(double X0,double X1,double Z0,double Z1,double Bottom,double Top);
	void Floor(double X0,double X1,double Z0,double Z1,double Y0,double Y1,bool AlongX=false);
	void Block(double X0,double X1,double Z0,double Z1,const FString& Id);
	void Sign(const TCHAR* Words,FVector At,double Yaw,float Cm);
	UStaticMeshComponent* Box(FVector Centre,FVector Size,const TCHAR* Material,bool Solid=false);
	template<class T> T* Part();

	TWeakObjectPtr<US47Main> M;
	TArray<TWeakObjectPtr<USceneComponent>> Parts;
	TArray<TWeakObjectPtr<UPointLightComponent>> Lights;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Tubes;
	TWeakObjectPtr<UStaticMeshComponent> Leaves[DoorCount], Grips[DoorCount];
	TWeakObjectPtr<UStaticMeshComponent> Shop;
	TStrongObjectPtr<class UStaticMesh> OldShopMesh, OpenShopMesh;
	TArray<TStrongObjectPtr<UMaterialInterface>> ShopOverrides;
	int32 OpenDoors=0;
};
