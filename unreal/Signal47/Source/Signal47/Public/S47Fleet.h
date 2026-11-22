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
 /** JEEP2-ROUND2-20261122: how far Jeep 2's body reaches from the truck's centre along the ground, metres, measured on its mesh at
  *  install (r14: 2.23, its spare clamp past the truck's 2.12; r15: 2.11). Under R15Reach it is the round-15 body, whose lower bonnet
  *  the game's bonnet heights follow (FS47Truck::Jeep2R15). 0: not Jeep 2. */
 double Jeep2Reach()const{return Jeep2ReachM;}
 static constexpr double R15Reach=2.17;
 bool IsJeep2R15()const{return bJeep2&&Jeep2ReachM>0&&Jeep2ReachM<R15Reach;}
 /** JEEP2-LAMPS-20261118 (Tom, 18 November: "de ekstra lysene skal være modellert og kun settes på når de blir kjøpt"): Jeep 2's
  *  two bought lamp sets, each a part of its own (SM_Jeep2_RoofBar: four round lamps on the roll hoop; SM_Jeep2_DrivingLamps: two on
  *  the front bumper). Hidden on the stock truck; SetAuxLamps shows a set and lets its lens slot (M_Jeep2_AuxLens) follow the
  *  headlight switch. Fitted is false when the import has no such part: the truck is then as it was. */
 enum{AuxRoofBar=0,AuxDriving=1,AuxSets=2};
 void SetAuxLamps(int32 Set,bool bOwned);
 bool AuxLampsFitted(int32 Set)const{return Set>=0&&Set<AuxSets&&AuxParts[Set].IsValid();}
 bool AuxLampsOwned(int32 Set)const{return AuxLampsFitted(Set)&&bAuxOwned[Set];}
 /** The middle of a set's lenses, truck metres (x, up, -nose): where its beam starts. */
 FVector AuxLamp(int32 Set)const{return AuxAt[Set==AuxRoofBar?AuxRoofBar:AuxDriving];}
 /** The installed native parts (S47Mirrors finds the Jeep's glass slots in them). */
 const TArray<TWeakObjectPtr<UStaticMeshComponent>>& Parts()const{return NativeParts;}
private:
 friend class FS47TripoFleet;
 bool bTripoJeep=false,bJeepCab=false,bJeepWheels=false,bJeep2=false;
 double Jeep2ReachM=0;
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
 TWeakObjectPtr<UStaticMeshComponent> AuxParts[AuxSets];
 TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> AuxMids[AuxSets];
 bool bAuxOwned[AuxSets]={false,false};
 FVector AuxAt[AuxSets]={FVector::ZeroVector,FVector::ZeroVector};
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
