#include "S47MidnightBackrooms.h"

#include "Components/RectLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"
#include "S47Main.h"
#include "S47MidnightDressing.h"
#include "S47MidnightStaffRoom.h"
#include "S47Three.h"
#include "S47Web.h"

// BACKROOMS-3A E2 (Tom 8 Dec: models and look the same in every mode): the five battery emergency lights belong to the station's rooms,
// so FS47MidnightBackrooms builds them wherever it is built (Night Shift, Freeform/SARO's Caliche rear, Dead Air's store rooms), not
// FS47MidnightStoreLook (Night Shift only). The d319 lens cube and red cone per lamp, and (s47.look.GasModels.Emergency) the wall unit
// that stands in for them. Power drives them: on mains the cones are off and the unit's charge lamp glows; at a cut the cones and the
// lens glow. A mode that never cuts the power shows mains. FS47MidnightStoreLook::SetPower and PowerMatches forward here.
namespace S47BackroomEmergency
{
	struct FEmergencyLamp
	{
		FVector Source, Target;
		float Lumens, Reach;
	};
	const FEmergencyLamp EmergencyRoute[]={
		// Existing entrance light, then the sales aisle, the internal ramp and the breaker in the service bay.
		{{7982.56,7.66,2067.38},{7980.55,5.87,2068.62},22.f,255.f},
		{{7980.40,8.19,2074.98},{7979.95,5.46,2076.58},30.f,270.f},
		{{7975.47,8.17,2077.35},{7975.46,5.80,2077.96},35.f,275.f},
		{{7975.55,8.43,2079.18},{7977.36,6.16,2080.00},28.f,270.f},
		{{7981.72,8.54,2080.26},{7982.24,7.35,2080.20},16.f,190.f},
	};
	constexpr int32 FixtureCount=UE_ARRAY_COUNT(EmergencyRoute)*2;
	constexpr float BatteryGlow=1.15f;

	// BACKROOMS-3A (s47.look.GasModels.Emergency; ROM.md L-01..L-05): each lamp as a 1986 battery unit on a wall instead of a red cube
	// 0.4 m off it (and one in mid air over the bay's stair). Wall: the unit's back on the wall's face at its housing's middle; Out:
	// the wall's normal into the room; Ceiling: where its conduit goes up to. The cone aims at the same target as before.
	struct FEmergencyUnit
	{
		FVector Wall;
		FVector2D Out;
		double Ceiling;
	};
	const FEmergencyUnit EmergencyUnits[]={
		{{7982.82,7.80,2067.20},{-1.,0.},8.55},		// L-01 inside, over the entrance door (the east wall's inner face)
		{{7980.40,7.90,2077.78},{0.,-1.},8.55},		// L-02 the north wall over the sales aisle
		{{7975.47,8.02,2077.78},{0.,-1.},8.55},		// L-03 over the stair opening to the bay (Tom's photo 2)
		{{7975.55,8.60,2078.22},{0.,1.},10.30},		// L-04 the bay's south wall over the stair's run (it hung in mid air)
		{{7982.40,8.75,2080.20},{-1.,0.},10.30},	// L-05 the bay's east wall over the breaker
	};
	static_assert(UE_ARRAY_COUNT(EmergencyUnits)==UE_ARRAY_COUNT(EmergencyRoute));
	// MODELS5 (wave 5, exit_light.json): the modelled TRU-BEACON battery unit stands on the same anchor and switch in place of the
	// code-built housing, heads and conduit, by its own pivot (the wall plane at the housing's middle, front Unreal +Y), with two
	// EmergencyHead per unit on its ball joints aimed at the lamp's target, and a conduit piece up to the ceiling. L-01 over the front
	// door is the ExitCombo (EXIT sign and lamps in one) when that is imported. Absent meshes: the code-built unit as before.
	const TCHAR* const ModelledUnit=TEXT("/Game/CalicheService/Lift/ExitLight/SM_CalicheLift_EmergencyUnit");
	const TCHAR* const ModelledCombo=TEXT("/Game/CalicheService/Lift/ExitLight/SM_CalicheLift_ExitCombo");
	const TCHAR* const ModelledHead=TEXT("/Game/CalicheService/Lift/ExitLight/SM_CalicheLift_EmergencyHead");
	const TCHAR* const ModelledConduit=TEXT("/Game/CalicheService/Lift/ExitLight/SM_CalicheLift_ExitConduit");
	const TCHAR* const ModelledExitWall=TEXT("/Game/CalicheService/Lift/ExitLight/SM_CalicheLift_ExitSignWall");
	const TCHAR* const ModelledExitCeiling=TEXT("/Game/CalicheService/Lift/ExitLight/SM_CalicheLift_ExitSignCeiling");
	// The heads' ball centres and the conduit stub's top in each housing's frame (Unreal cm; exit_light.json heads, conduit)
	constexpr double UnitHeadX=9.5, UnitHeadY=5.75, UnitHeadZ=12.5, ComboHeadX=11., ComboHeadY=4.75, ComboHeadZ=15.25;
	constexpr double UnitStubZ=19.5, ComboStubZ=22.25, WallStubZ=20.5, StubOut=3.;
	// A head's lens centre from its pivot in its own frame (cm): 0.06 m ahead, 0.058 m up
	const FVector HeadLens(0.,6.,5.8);
	// EmissiveFactor per power state (exit_light.json: mains, battery); the lens's warm white
	constexpr float FaceGlow=4.f, PilotGlow=6.f, LensGlow=40.f;
	const FLinearColor LensWarm(1.f,.92f,.78f);
	// MODELS5 EXIT signs (ROM.md L-15: the front door, the receiving door and the bay's gate). The front door's is L-01's ExitCombo; the
	// receiving door's on its header's inner face (Rear+.07+.085), centred over the 1.50 m door, pivot 2.245 m up (the leaf is 2.09 m:
	// the box's foot at 2.14 is on the header that starts at 2.12); the gate's hangs from the bay's ceiling (10.30) 0.78 m inside the
	// 3.6 m roll-up opening at z 2083.0 (the opening's top is 9.258, the roll's hood is at the wall), two-sided, so it reads from the
	// lift and from the stair. Ceiling: the conduit goes up to it (0: none).
	struct FExitSign { const TCHAR* Mesh; FVector At; FVector2D Out; double Ceiling; };
	const FExitSign ExitSigns[]={
		{ModelledExitWall,{7965.755,5.446+2.245,2076.00},{1.,0.},8.40},
		{ModelledExitCeiling,{7981.60,10.30,2083.00},{-1.,0.},0.},
	};
	// The unit's parts in its own frame (metres): across the wall, out of it, up from the housing's middle
	constexpr double UnitHousingW=.30, UnitHousingH=.12, UnitHousingD=.09, UnitHeadR=.04, UnitHeadL=.06, UnitHeadTilt=30.;
	FVector UnitPoint(const FEmergencyUnit& U,double Across,double Out,double Up)
	{
		const FVector N(U.Out.X,0.,U.Out.Y), T(U.Out.Y,0.,-U.Out.X);
		return U.Wall+T*Across+N*Out+FVector(0.,Up,0.);
	}
	FVector UnitSource(const FEmergencyUnit& U) { return UnitPoint(U,0.,.13,.075); }

	// MODELS5: a modelled part by its pivot (three metres) and yaw, no collision, its glow slots as instances the power drives
	UStaticMeshComponent* ModelPart(AS47Web* World,UStaticMesh* Mesh,const FVector& UE,const FQuat& Rotation,
		TArray<TWeakObjectPtr<UMaterialInstanceDynamic>>& Faces,TArray<TWeakObjectPtr<UMaterialInstanceDynamic>>& Lenses,TArray<TWeakObjectPtr<UMaterialInstanceDynamic>>& Pilots)
	{
		auto* Part=NewObject<UStaticMeshComponent>(World);
		World->AddInstanceComponent(Part);
		Part->SetupAttachment(World->GetRootComponent());
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetStaticMesh(Mesh);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(true);
		Part->SetWorldLocationAndRotation(UE,Rotation);
		Part->RegisterComponent();
		const TPair<const TCHAR*,TArray<TWeakObjectPtr<UMaterialInstanceDynamic>>*> Slots[]={{TEXT("M_ExitFace"),&Faces},{TEXT("M_LampLens"),&Lenses},{TEXT("M_Pilot"),&Pilots}};
		for(const auto& Slot:Slots)
		{
			const int32 Index=Part->GetMaterialIndex(FName(Slot.Key));
			if(Index!=INDEX_NONE) if(UMaterialInstanceDynamic* D=Part->CreateDynamicMaterialInstance(Index)) Slot.Value->Add(D);
		}
		return Part;
	}
	// The conduit piece from a stub's top (Unreal cm) up to Ceiling (three metres), scaled in Z (0.5 m at scale 1; its clamp takes 0.6..2;
	// outside 0.2..4 or under 5 cm of rise it is left out)
	UStaticMeshComponent* Conduit(AS47Web* World,UStaticMesh* Mesh,const FVector& StubTopUE,double Yaw,double Ceiling)
	{
		const double Rise=Ceiling-S47Three::ToThree(StubTopUE).Y;
		if(!Mesh || Ceiling<=0. || Rise<.05) return nullptr;
		const double Scale=Rise/.5;
		if(Scale<.2 || Scale>4.) return nullptr;
		auto* Part=NewObject<UStaticMeshComponent>(World);
		World->AddInstanceComponent(Part);
		Part->SetupAttachment(World->GetRootComponent());
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetStaticMesh(Mesh);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->SetWorldLocationAndRotation(StubTopUE,FRotator(0,Yaw,0));
		Part->SetWorldScale3D(FVector(1.,1.,Scale));
		Part->RegisterComponent();
		return Part;
	}

	UStaticMeshComponent* UnitPart(AS47Web* World,UStaticMesh* Mesh,UMaterialInterface* Material,const FVector& At,const FRotator& Rotation,const FVector& Scale)
	{
		auto* Part=NewObject<UStaticMeshComponent>(World);
		World->AddInstanceComponent(Part);
		Part->SetupAttachment(World->GetRootComponent());
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetStaticMesh(Mesh);
		Part->SetMaterial(0,Material);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->bAffectDistanceFieldLighting=false;
		Part->SetWorldLocationAndRotation(S47Three::ToUE(At),Rotation);
		Part->SetWorldScale3D(Scale);
		Part->RegisterComponent();
		return Part;
	}
	UMaterialInstanceDynamic* UnitPaint(UMaterialInterface* Base,AS47Web* World,const FLinearColor& Colour,float Roughness)
	{
		auto* Mid=UMaterialInstanceDynamic::Create(Base,World);
		Mid->SetVectorParameterValue(TEXT("Color"),Colour);
		Mid->SetScalarParameterValue(TEXT("Roughness"),Roughness);
		return Mid;
	}

	template<class T> T* BatteryPart(AS47Web* World,const FVector& At)
	{
		auto* Part=NewObject<T>(World);
		World->AddInstanceComponent(Part);
		Part->SetupAttachment(World->GetRootComponent());
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetWorldLocation(S47Three::ToUE(At));
		Part->SetVisibility(false);
		return Part;
	}

	void AddEmergencyLamp(AS47Web* World,const FEmergencyLamp& Lamp,UStaticMesh* LensMesh,
		UMaterialInterface* LensMaterial,TArray<TWeakObjectPtr<USceneComponent>>& Fixtures)
	{
		auto* Lens=BatteryPart<UStaticMeshComponent>(World,Lamp.Source);
		Lens->SetStaticMesh(LensMesh);
		Lens->SetMaterial(0,LensMaterial);
		Lens->SetVisibility(true);
		Lens->SetWorldScale3D(FVector(.095,.045,.028));
		Lens->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Lens->SetCastShadow(false);
		Lens->bAffectDynamicIndirectLighting=false;
		Lens->bAffectDistanceFieldLighting=false;
		Lens->RegisterComponent();
		Fixtures.Add(Lens);

		auto* Light=BatteryPart<URectLightComponent>(World,Lamp.Source-FVector(0.,.03,0.));
		Light->SetWorldRotation(S47Three::DirToUE(Lamp.Target-Lamp.Source).Rotation());
		Light->SetIntensityUnits(ELightUnits::Lumens);
		Light->SetIntensity(Lamp.Lumens);
		Light->SetLightColor(FLinearColor(1.f,.065f,.031f));
		Light->SetAttenuationRadius(Lamp.Reach);
		Light->SetSourceWidth(8.f);
		Light->SetSourceHeight(4.f);
		Light->SetBarnDoorAngle(70.f);
		Light->SetCastShadows(true);
		Light->SetVolumetricScatteringIntensity(.12f);
		Light->RegisterComponent();
		Fixtures.Add(Light);
	}
}

void FS47MidnightBackrooms::BuildEmergency()
{
	using namespace S47BackroomEmergency;
	namespace SD=S47MidnightDressing;
	auto* World=M.IsValid() ? M->Web.Get() : nullptr;
	if(!World) return;
	auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
	auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"));
	if(!Cube || !Base) return;
	auto* Lens=UMaterialInstanceDynamic::Create(Base,World);
	Lens->SetVectorParameterValue(TEXT("Color"),FLinearColor(.12f,.006f,.003f));
	Lens->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(1.f,.10f,.04f));
	Lens->SetScalarParameterValue(TEXT("EmissivePower"),0.f);
	EmergencyLens=Lens;
	for(const auto& Lamp:EmergencyRoute) AddEmergencyLamp(World,Lamp,Cube,Lens,EmergencyFixtures);
	EmergencySwap.Begin(World,TEXT("road"));

	auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Modelled=ModelledUnit ? SD::Mesh(ModelledUnit) : nullptr;
	UStaticMesh* Combo=Modelled ? SD::Mesh(ModelledCombo) : nullptr;
	UStaticMesh* HeadMesh=Modelled ? SD::Mesh(ModelledHead) : nullptr;
	UStaticMesh* ConduitMesh=Modelled ? SD::Mesh(ModelledConduit) : nullptr;
	// MODELS5: the two EXIT signs (the third, over the front door, is L-01's combo), a group of their own with nothing old: at 0 none
	{
		const int32 G=EmergencySwap.Group();
		int32 Signs=0;
		for(const FExitSign& E:ExitSigns)
		{
			UStaticMesh* Mesh=SD::Mesh(E.Mesh);
			if(!Mesh) continue;
			const double Yaw=SD::YawFor(E.Out.X,E.Out.Y);
			const FVector Pivot=S47Three::ToUE(E.At);
			auto* Sign=ModelPart(World,Mesh,Pivot,FRotator(0,Yaw,0).Quaternion(),ExitFaces,LampLenses,Pilots);
			EmergencyParts.Add(Sign); EmergencySwap.New(G,Sign); ++Signs;
			if(auto* Pipe=Conduit(World,ConduitMesh,Pivot+FRotator(0,Yaw,0).RotateVector(FVector(0.,StubOut,WallStubZ)),Yaw,E.Ceiling)) { EmergencyParts.Add(Pipe); EmergencySwap.New(G,Pipe); }
		}
		if(Signs) UE_LOG(LogTemp,Display,TEXT("S47: backrooms 3a: %d modelled EXIT signs (receiving door, the bay's gate)%s"),Signs,Combo ? TEXT(" and the front door's combo") : TEXT(""));
	}
	// MODELS5 review: the staff room's two EXIT signs (door 6, the stair head), each a group with the room's cube and words as its old
	// side: live on .Emergency like the others, their faces in ExitFaces (lit by SetEmergency on mains and battery)
	if(UStaticMesh* Wall=SD::Mesh(ModelledExitWall))
	{
		int32 Staff=0;
		for(int32 K=0;K<2;++K)
		{
			FVector At; double Yaw=0.; TArray<USceneComponent*> Olds;
			if(!S47MidnightStaffRoom::ExitSign(K,At,Yaw,Olds)) continue;
			const int32 G=EmergencySwap.Group();
			auto* Sign=ModelPart(World,Wall,S47Three::ToUE(At),FRotator(0,Yaw,0).Quaternion(),ExitFaces,LampLenses,Pilots);
			EmergencyParts.Add(Sign); EmergencySwap.New(G,Sign); ++Staff;
			for(USceneComponent* Old:Olds) EmergencySwap.Old(G,Old);
		}
		if(Staff) UE_LOG(LogTemp,Display,TEXT("S47: backrooms 3a: %d modelled EXIT signs in the staff room (door 6, the stair head), .Emergency"),Staff);
	}
	if(!Cylinder && !Modelled) { EmergencySwap.Step(); SetEmergency(HasPower); return; }
	auto* Housing=UnitPaint(Base,World,FLinearColor(.56f,.54f,.48f),.55f);
	auto* Pipe=UnitPaint(Base,World,FLinearColor(.22f,.23f,.23f),.4f);
	auto* Slot=UnitPaint(Base,World,FLinearColor(.02f,.02f,.02f),.7f);
	auto* Charge=UnitPaint(Base,World,FLinearColor(.25f,.015f,.008f),.3f);
	Charge->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(1.f,.08f,.03f));
	Charge->SetScalarParameterValue(TEXT("EmissivePower"),2.5f);
	ChargeLamp=Charge;
	for(int32 I=0;I<UE_ARRAY_COUNT(EmergencyUnits);++I)
	{
		const FEmergencyUnit& U=EmergencyUnits[I];
		const FEmergencyLamp& Lamp=EmergencyRoute[I];
		const int32 G=EmergencySwap.Group();
		// the d319 parts of this lamp: its lens cube and its cone (AddEmergencyLamp adds them in that order)
		for(int32 K:{I*2,I*2+1}) if(EmergencyFixtures.IsValidIndex(K)) EmergencySwap.Old(G,EmergencyFixtures[K].Get());
		const FVector N(U.Out.X,0.,U.Out.Y), T(U.Out.Y,0.,-U.Out.X);
		const FRotator Square=FRotationMatrix::MakeFromXY(S47Three::DirToUE(T),S47Three::DirToUE(N)).Rotator();
		TArray<UStaticMeshComponent*> Made;
		FVector ModelSource=FVector::ZeroVector;
		FVector ModelAim=FVector::ZeroVector;
		if(Modelled)
		{
			// the housing on its pivot (L-01: the EXIT combo when imported), its two heads aimed at the target, the conduit up to the ceiling
			const bool bCombo=I==0 && Combo;
			UStaticMesh* Case=bCombo ? Combo : Modelled;
			const double Yaw=SD::YawFor(U.Out.X,U.Out.Y);
			const FRotator Turn(0,Yaw,0);
			const FVector Pivot=S47Three::ToUE(U.Wall);
			Made.Add(ModelPart(World,Case,Pivot,Turn.Quaternion(),ExitFaces,LampLenses,Pilots));
			if(auto* Up=Conduit(World,ConduitMesh,Pivot+Turn.RotateVector(FVector(0.,StubOut,bCombo ? ComboStubZ : UnitStubZ)),Yaw,U.Ceiling)) Made.Add(Up);
			if(HeadMesh)
			{
				int32 Lenses=0;
				for(const double Side:{-1.,1.})
				{
					const FVector Ball=Pivot+Turn.RotateVector(bCombo ? FVector(Side*ComboHeadX,ComboHeadY,ComboHeadZ) : FVector(Side*UnitHeadX,UnitHeadY,UnitHeadZ));
					double YawRel=0., Down=0.;
					EmergencyHeadAim(Yaw,S47Three::ToUE(Lamp.Target)-Ball,YawRel,Down);
					const FQuat Q=EmergencyHeadQuat(Yaw,YawRel,Down);
					Made.Add(ModelPart(World,HeadMesh,Ball,Q,ExitFaces,LampLenses,Pilots));
					ModelSource+=Ball+Q.RotateVector(HeadLens);
					ModelAim+=Q.RotateVector(FVector(0.,1.,0.));
					++Lenses;
				}
				ModelSource/=Lenses;
			}
			else ModelSource=S47Three::ToUE(UnitSource(U));
		}
		else
		{
			// the housing (a pressed steel box), two vent slots and the charge lamp on its face, the conduit up the wall to the ceiling
			Made.Add(UnitPart(World,Cube,Housing,UnitPoint(U,0.,UnitHousingD*.5,0.),Square,FVector(UnitHousingW,UnitHousingD,UnitHousingH)));
			for(double Up:{-.018,-.034}) Made.Add(UnitPart(World,Cube,Slot,UnitPoint(U,-.04,UnitHousingD+.001,Up),Square,FVector(.15,.003,.006)));
			Made.Add(UnitPart(World,Cube,Charge,UnitPoint(U,.105,UnitHousingD+.003,-.025),Square,FVector(.012,.006,.012)));
			const double Rise=U.Ceiling-(U.Wall.Y+UnitHousingH*.5);
			if(Rise>.02) Made.Add(UnitPart(World,Cube,Pipe,UnitPoint(U,-.12,.016,UnitHousingH*.5+Rise*.5),Square,FVector(.024,.024,Rise)));
			// two lamp heads on the housing's top, tilted out and down, each with its red lens (the lens material glows at a power cut)
			const FVector Aim=(N*FMath::Cos(FMath::DegreesToRadians(UnitHeadTilt))-FVector(0.,FMath::Sin(FMath::DegreesToRadians(UnitHeadTilt)),0.)).GetSafeNormal();
			const FRotator Head=FRotationMatrix::MakeFromZ(S47Three::DirToUE(Aim)).Rotator();
			for(double Side:{-.085,.085})
			{
				const FVector Centre=UnitPoint(U,Side,.055,UnitHousingH*.5+UnitHeadR);
				Made.Add(UnitPart(World,Cylinder,Housing,Centre,Head,FVector(UnitHeadR*2.,UnitHeadR*2.,UnitHeadL)));
				Made.Add(UnitPart(World,Cylinder,Lens,Centre+Aim*(UnitHeadL*.5+.002),Head,FVector(UnitHeadR*1.7,UnitHeadR*1.7,.004)));
			}
		}
		for(auto* C:Made) { EmergencyParts.Add(C); EmergencySwap.New(G,C); }
		if(Made.IsEmpty()) continue;
		// the cone from the unit's heads to the same target, as AddEmergencyLamp's (the modelled heads': from their lenses along their aim)
		const FVector Source=UnitSource(U);
		auto* Light=BatteryPart<URectLightComponent>(World,Source);
		if(Modelled && !ModelAim.IsNearlyZero()) { Light->SetWorldLocation(ModelSource); Light->SetWorldRotation(ModelAim.GetSafeNormal().Rotation()); }
		else if(Modelled) { Light->SetWorldLocation(ModelSource); Light->SetWorldRotation((S47Three::ToUE(Lamp.Target)-ModelSource).Rotation()); }
		else Light->SetWorldRotation(S47Three::DirToUE(Lamp.Target-Source).Rotation());
		Light->SetIntensityUnits(ELightUnits::Lumens);
		Light->SetIntensity(Lamp.Lumens);
		Light->SetLightColor(FLinearColor(1.f,.065f,.031f));
		Light->SetAttenuationRadius(Lamp.Reach);
		Light->SetSourceWidth(8.f);
		Light->SetSourceHeight(4.f);
		Light->SetBarnDoorAngle(70.f);
		Light->SetCastShadows(true);
		Light->SetVolumetricScatteringIntensity(.12f);
		Light->RegisterComponent();
		EmergencyParts.Add(Light);
		EmergencyLights.Add(Light);
		EmergencySwap.New(G,Light);
	}
	EmergencySwap.Step();
	UE_LOG(LogTemp,Display,TEXT("S47: backrooms 3a: %d emergency units on their walls (%s), %d lights"),EmergencyLights.Num(),Modelled ? (HeadMesh ? TEXT("the modelled TRU-BEACON units with aimed heads") : ModelledUnit) : TEXT("code-built housing, heads, lenses, charge lamp, conduit"),EmergencyLights.Num());
	SetEmergency(HasPower);
}

void FS47MidnightBackrooms::SetEmergency(bool bPowered)
{
	using namespace S47BackroomEmergency;
	if(auto* Lens=EmergencyLens.Get()) Lens->SetScalarParameterValue(TEXT("EmissivePower"),bPowered ? 0.f : BatteryGlow);
	for(const auto& Part:EmergencyFixtures)
		if(auto* Light=Cast<URectLightComponent>(Part.Get())) Light->SetVisibility(!bPowered);
	// the units' cones as the cubes', the charge lamp lit on mains (whichever the switch shows; the other is hidden in game)
	for(const auto& Part:EmergencyLights) if(Part.IsValid()) Part->SetVisibility(!bPowered);
	if(auto* Charge=ChargeLamp.Get()) Charge->SetScalarParameterValue(TEXT("EmissivePower"),bPowered ? 2.5f : 0.f);
	// MODELS5: the modelled units and signs (exit_light.json): the EXIT faces lit on mains and battery, the lenses warm white only on
	// battery, the charge pilots only on mains (the game has no flat-battery state: the faces never go out)
	const FLinearColor Face(FaceGlow,FaceGlow,FaceGlow), Lens=bPowered ? FLinearColor::Black : LensWarm*LensGlow, Pilot=bPowered ? FLinearColor(PilotGlow,PilotGlow,PilotGlow) : FLinearColor::Black;
	for(const auto& D:ExitFaces) if(D.IsValid()) D->SetVectorParameterValue(TEXT("EmissiveFactor"),Face);
	for(const auto& D:LampLenses) if(D.IsValid()) D->SetVectorParameterValue(TEXT("EmissiveFactor"),FLinearColor(Lens.R,Lens.G,Lens.B,1.f));
	for(const auto& D:Pilots) if(D.IsValid()) D->SetVectorParameterValue(TEXT("EmissiveFactor"),Pilot);
}

bool FS47MidnightBackrooms::EmergencyHeadAim(double UnitYaw,const FVector& Dir,double& YawRel,double& PitchDown)
{
	const FVector Front=FRotator(0,UnitYaw,0).RotateVector(FVector(0.,1.,0.));
	const FVector2D H(Dir.X,Dir.Y);
	const double Flat=H.Size();
	const double Yaw=Flat>1e-9 ? FMath::RadiansToDegrees(FMath::Atan2(Front.X*Dir.Y-Front.Y*Dir.X,Front.X*Dir.X+Front.Y*Dir.Y)) : 0.;
	const double Down=FMath::RadiansToDegrees(FMath::Atan2(-Dir.Z,Flat));
	YawRel=FMath::Clamp(Yaw,-HeadYawLimit,HeadYawLimit);
	PitchDown=FMath::Clamp(Down,-HeadPitchUp,HeadPitchDown);
	return YawRel==Yaw && PitchDown==Down;
}
FQuat FS47MidnightBackrooms::EmergencyHeadQuat(double UnitYaw,double YawRel,double PitchDown)
{
	return FQuat(FVector::UpVector,FMath::DegreesToRadians(UnitYaw+YawRel))*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-PitchDown));
}

bool FS47MidnightBackrooms::EmergencyMatches(bool bPowered) const
{
	using namespace S47BackroomEmergency;
	// (the visible flag, not IsVisible: the swap hides one of the two sets in game, and both follow the power)
	return EmergencyFixtures.Num()==FixtureCount &&
		!EmergencyFixtures.ContainsByPredicate([bPowered](const TWeakObjectPtr<USceneComponent>& Part)
		{
			return !Part.IsValid() || Part->GetVisibleFlag()!=(Part->IsA<UStaticMeshComponent>() || !bPowered);
		}) &&
		!EmergencyLights.ContainsByPredicate([bPowered](const TWeakObjectPtr<USceneComponent>& Part) { return !Part.IsValid() || Part->GetVisibleFlag()==bPowered; });
}

int32 FS47MidnightBackrooms::EmergencyUnitCount() const { return EmergencyLights.Num(); }

void FS47MidnightBackrooms::StopEmergency()
{
	EmergencySwap.End();
	for(const auto& Part:EmergencyFixtures) if(Part.IsValid()) Part->DestroyComponent();
	for(const auto& Part:EmergencyParts) if(Part.IsValid()) Part->DestroyComponent();
	EmergencyFixtures.Reset();
	EmergencyParts.Reset();
	EmergencyLights.Reset();
	ExitFaces.Reset(); LampLenses.Reset(); Pilots.Reset();
	EmergencyLens.Reset();
	ChargeLamp.Reset();
}
