#pragma once
#include "CoreMinimal.h"
#include "S47Obj.h"
class AS47Web;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
struct FS47Truck;
/** Production C10 art follows the existing truck controller and live instrument nodes. */
class SIGNAL47_API FS47Fleet
{
public:
 static TUniquePtr<FS47Fleet> Install(AS47Web* W,FS47Truck& Truck);
 void Wheels(double Travel,double Steer,const double Drops[4]);
 bool Audit(TArray<FString>& Lines) const;
 void Steer(double Value);
 bool JeepCabReady()const{return bJeepCab;}
 void Lenses(const FLinearColor& Color,double Head,double Tail);
 bool Ready() const {return bReady;}
 FVector Headlamp(int32 Side)const{return bTripoJeep?JeepHeadlamps[Side==0?0:1]:(Side==0?FVector(-.720,.684,-2.073):FVector(.728,.687,-2.070));}
 bool IsTripoJeep()const{return bTripoJeep;}
 /** JEEP2-20261117: the Jeep modelled to Tom's references (cab, body and wheels) is the one installed. */
 bool IsJeep2()const{return bJeep2;}
 /** The installed native parts (S47Mirrors finds the Jeep's glass slots in them). */
 const TArray<TWeakObjectPtr<UStaticMeshComponent>>& Parts()const{return NativeParts;}
private:
 friend class FS47TripoFleet;
 bool bTripoJeep=false,bJeepCab=false,bJeepWheels=false,bJeep2=false;
 FS47Obj JeepSteering;
 FVector JeepHeadlamps[2];
 bool bReady=false;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> WheelParts;
 TArray<FVector> WheelAt;
 TArray<double> WheelRadius;
 TArray<FTransform> ExpectedWheels;
 TWeakObjectPtr<AS47Web> Web;
 TArray<int32> RetiredNodes;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> NativeParts;
 FLinearColor ExpectedHead=FLinearColor::Black,ExpectedTail=FLinearColor::Black;
 TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> HeadMids,TailMids;
};
/** SARO's staff corner: the export's primitive cars trimmed out and left empty (D37-SARO-EMPTY); root owns the single Web hook. */
class SIGNAL47_API FS47FleetParked
{
public:
 static TSharedPtr<FS47FleetParked> Build(AS47Web* Web,bool bSiteReady);
 bool Ready()const{return bReady;}
 int32 Parts()const{return Components.Num();}
 bool Audit(TArray<FString>& Lines)const;
private:
 bool bReady=false;
 int32 RemovedFeet=0;
 TWeakObjectPtr<AS47Web> Web;
 TArray<TWeakObjectPtr<UStaticMeshComponent>> Components; // empty: no staff cars
 TWeakObjectPtr<UStaticMeshComponent> TrimmedDressing;
 TWeakObjectPtr<class UMaterialInterface> DressingMaterial;
};
