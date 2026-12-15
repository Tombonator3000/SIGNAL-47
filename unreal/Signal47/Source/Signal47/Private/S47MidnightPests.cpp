#include "S47MidnightPests.h"
#include "S47PackratMesh.h"

#include "S47Audio.h"
#include "S47Main.h"
#include "S47MidnightStation.h"
#include "S47Three.h"
#include "S47ThreatNavigation.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

namespace
{
	const FVector PhoneAt(7980.03,6.61,2070.29);
	const FVector2D CarrierSpot(7981.74,2067.85), PenSpot(7985.52,2067.92);
	const FVector2D Runs[]={{7977.96,2067.55},{7980.15,2067.32},{7981.18,2068.76},{7984.62,2067.04},{7985.12,2068.65}};
	constexpr double Floor=5.446;
	const TCHAR* Steel=TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark.M_SteelDark");
	const TCHAR* Wood=TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBrown.M_PaintBrown");
	const TCHAR* Blue=TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBlueLift.M_PaintBlueLift");

	template<class T>
	T* Part(AS47Web* Web, USceneComponent* Parent)
	{
		auto* P=NewObject<T>(Web);
		Web->AddInstanceComponent(P); P->SetMobility(EComponentMobility::Movable);
		P->SetupAttachment(Parent ? Parent : Web->GetRootComponent());
		if (auto* Primitive=Cast<UPrimitiveComponent>(P)) Primitive->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->RegisterComponent(); return P;
	}

	FString Dollars(int32 Cents) { return FString::Printf(TEXT("$%d.%02d"),Cents/100,Cents%100); }
	// G-09: pest pay in the till's scale. 1 (default) = 25 cents per animal and $1.25 for a full sweep; 0 = the old $5 and $25.
	TAutoConsoleVariable<int32> CVarPestPayScale(TEXT("s47.caliche.PestPayScale"),1,
		TEXT("G-09: 1 pays county pests in the till's scale (25 cents each, $1.25 bonus); 0 keeps the old $5 each and $25 bonus."));
	bool PestScaled() { return CVarPestPayScale.GetValueOnGameThread()!=0; }
}

void FS47MidnightPests::Start(int32 Night,int32 Seed)
{
	Stop();
	if (Night!=4) return;
	Phase=EPhase::Waiting; SeedValue=Seed; Collected=0; Clock=0; Left=0; NextSound=0;
	SetUpFixtures();
}

void FS47MidnightPests::Stop()
{
	for (FAnimal& Rat:Rats) if(Rat.Mesh.IsValid()) Rat.Mesh->DestroyComponent();
	for (int32 I=Parts.Num()-1;I>=0;--I) if(Parts[I].IsValid()) Parts[I]->DestroyComponent();
	Rats.Reset(); InHand.Reset(); Parts.Reset(); Phone.Reset(); Carrier.Reset(); Pen.Reset(); PenCount.Reset();
	Collected=0; Phase=EPhase::Off;
}

FVector FS47MidnightPests::CarrierAt() const
{
	return {CarrierSpot.X,M->Player->GroundAt(CarrierSpot.X,CarrierSpot.Y,Floor)+.12,CarrierSpot.Y};
}
FVector FS47MidnightPests::PenAt() const
{
	return {PenSpot.X,PenSurface+.24,PenSpot.Y};
}
FVector FS47MidnightPests::PenLatch() const
{
	// The transfer opening faces the shop. Aim at its top rail from the foot of the ramp.
	return PenAt()+FVector(-.36,.225,0.);
}
void FS47MidnightPests::SetUpFixtures()
{
	auto* Web=M->Web.Get();
	auto* TelMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/FieldInstruments/SM_FieldKit_FieldPhone.SM_FieldKit_FieldPhone"));
	auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!TelMesh || !Cube) { Phase=EPhase::Off; return; }
	auto* Tel=Part<UStaticMeshComponent>(Web,nullptr); Parts.Add(Tel); Phone=Tel; Tel->SetStaticMesh(TelMesh);
	const auto Bounds=TelMesh->GetBounds();
	const FVector Scale=FVector(27,20,16)/Bounds.BoxExtent.ComponentMax(FVector(1.))/2.;
	Tel->SetWorldScale3D(Scale); Tel->SetWorldLocation(S47Three::ToUE(PhoneAt)-Scale*Bounds.Origin);

	auto Box=[&](USceneComponent* Root,FVector Offset,FVector Cm,UMaterialInterface* Mat)
	{
		auto* P=Part<UStaticMeshComponent>(Web,Root); Parts.Add(P); P->SetStaticMesh(Cube);
		P->SetRelativeLocation(Offset); P->SetRelativeScale3D(Cm/100.); if(Mat) P->SetMaterial(0,Mat);
	};
	auto MakeCage=[&](const FVector& Position,bool bLarge)
	{
		auto* Root=Part<USceneComponent>(Web,nullptr); Parts.Add(Root); Root->SetWorldLocation(S47Three::ToUE(Position));
		const float X=bLarge?36.f:24.f, Y=bLarge?27.f:16.f, H=bLarge?45.f:21.f;
		auto* FloorMat=LoadObject<UMaterialInterface>(nullptr,bLarge?Blue:Wood);
		auto* Wire=LoadObject<UMaterialInterface>(nullptr,Steel);
		Box(Root,{0,0,-H*.5},{2*X,2*Y,3},FloorMat);
		for(float Side:{-1.f,1.f})
		{
			Box(Root,{0,Y*Side,H*.5},{2*X,1.8,2},Wire);
			Box(Root,{X*Side,0,H*.5},{1.8,2*Y,2},Wire);
			for(int32 J=0;J<=7;++J)
				Box(Root,{FMath::Lerp(-X,X,J/7.f),Y*Side,0},{.8,1,H},Wire);
			for(int32 J=1;J<5;++J)
				Box(Root,{X*Side,FMath::Lerp(-Y,Y,J/5.f),0},{1,.8,H},Wire);
			Box(Root,{0,Y*Side,-H*.22},{2*X,2,H*.42},FloorMat);
		}
		if(!bLarge)
		{
			Box(Root,{0,0,H*.83},{1.65,2*Y,2},Wire);
			for(float Side:{-1.f,1.f}) Box(Root,{0,Y*Side,H*.66},{1.65,1.65,H*.34},Wire);
		}
		return Root;
	};
	// The movement floor on the approach and the visible apron beneath the pen can differ.
	PenSurface=M->Player->GroundAt(PenSpot.X,PenSpot.Y,4.7);
	FHitResult Surface;
	if(FS47MidnightStation::VisibleSurface(M,S47Three::ToUE(PenSpot.X,6.6,PenSpot.Y),
		S47Three::ToUE(PenSpot.X,3.,PenSpot.Y),Surface) && Surface.ImpactNormal.Z>.6)
		PenSurface=Surface.ImpactPoint.Z/100.;
	Carrier=MakeCage(CarrierAt(),false); Pen=MakeCage(PenAt(),true);
	UE_LOG(LogTemp,Display,TEXT("Caliche animal control: transfer pen on %s at %.3f m, latch %s"),
		*GetNameSafe(Surface.GetComponent()),PenSurface,*PenLatch().ToCompactString());
	auto* Type=Part<UTextRenderComponent>(Web,Pen.Get()); Parts.Add(Type); PenCount=Type;
	Type->SetRelativeLocationAndRotation({-36.,0.,17.},FRotator(0,180,0));
	Type->SetHorizontalAlignment(EHTA_Center); Type->SetWorldSize(5.2f); Type->SetTextRenderColor(FColor(244,225,162));
	Type->SetText(FText::FromString(TEXT("COUNTY LIVE TRANSFER\nAFTER HOURS")));
	Carrier->SetVisibility(false,true); Pen->SetVisibility(false,true); Phone->SetVisibility(false,true);
}

bool FS47MidnightPests::OccupiesQueue() const
{
	return Phase==EPhase::Ringing || Phase==EPhase::Briefed || Phase==EPhase::Active;
}
bool FS47MidnightPests::Carrying() const { return Phase==EPhase::Active; }
void FS47MidnightPests::Tell(const FString& S) const { if(M->UI) M->UI->Toast(S,3.f); }

bool FS47MidnightPests::Focused(const FVector& At,double Range,double Width) const
{
	const FVector Eye=M->Player->EyeUE(),WorldPoint=S47Three::ToUE(At);
	const FVector D=WorldPoint-Eye, F=M->Player->ForwardUE();
	const double Along=FVector::DotProduct(D,F);
	if(Along<=0. || D.SizeSquared()>FMath::Square(Range*100.) || (D-Along*F).SizeSquared()>FMath::Square(Width*100.)) return false;
	FHitResult Hit;
	return !FS47MidnightStation::VisibleSurface(M,Eye,WorldPoint,Hit,true)
		|| Hit.Distance+15.>=D.Size();
}

void FS47MidnightPests::StartSweep()
{
	auto* Mesh=S47MakePackratMesh(M->Web.Get());
	if (!Mesh) { Finish(false); return; }
	FRandomStream Random(SeedValue);
	TArray<FS47Rect> Blocks;
	for(const FS47Rect& R:M->Web->Colliders()) if(R.bEnabled && R.MaxX>7974 && R.MinX<7988 && R.MaxZ>2064 && R.MinZ<2072) Blocks.Add(R);
	auto Clear=[&](const FVector2D& A,const FVector2D& B)
	{
		return FS47ThreatNavigation::SegmentClear(A,B,Blocks,.11) && M->Player->Walkable(B.X,B.Y)
			&& FMath::Abs(M->Player->GroundAt(A.X,A.Y,Floor)-M->Player->GroundAt(B.X,B.Y,Floor))<.30;
	};
	for(int32 I=0;I<Total;++I)
	{
		FAnimal& Rat=Rats.AddDefaulted_GetRef();
		const FVector2D Home=Runs[I%UE_ARRAY_COUNT(Runs)];
		Rat.Home=Rat.End=Home;
		for(int32 Attempt=0;Attempt<24;++Attempt)
		{
			const double Angle=Random.FRandRange(0.f,2.f*UE_PI);
			const FVector2D Axis(FMath::Cos(Angle),FMath::Sin(Angle));
			const FVector2D A=Home+Axis*Random.FRandRange(.18f,.65f),B=Home-Axis*Random.FRandRange(.3f,.9f);
			if(Clear(Home,A) && Clear(A,B)) { Rat.Home=A; Rat.End=B; break; }
		}
		Rat.At=Rat.Home; Rat.Start=I*.22; Rat.Speed=Random.FRandRange(.48f,.88f); Rat.Rest=Random.FRandRange(0.f,.7f);
		auto* P=Part<UStaticMeshComponent>(M->Web.Get(),nullptr); Rat.Mesh=P; P->SetStaticMesh(Mesh);
		P->SetWorldLocation(S47Three::ToUE(RatPosition(I))-FVector(0,0,8));
		P->SetWorldScale3D(FVector(Random.FRandRange(.88f,1.14f))); P->SetVisibility(false);
	}
	Phase=EPhase::Active; Left=60.; Clock=0.; NextSound=2.;
	MoveCarrier();
	Tell(TEXT("Live carrier ready. Catch the packrats, then empty the carrier in the blue transfer pen outside the shop door."));
}

FVector FS47MidnightPests::RatPosition(int32 I) const
{
	const FVector2D At=Rats[I].At;
	return {At.X,M->Player->GroundAt(At.X,At.Y,Floor)+.08,At.Y};
}
void FS47MidnightPests::MoveCarrier()
{
	if (!Carrier.IsValid()) return;
	const FVector F=M->Player->ForwardUE(), Right=M->Player->GetActorRightVector(), Up=FVector::CrossProduct(F,Right).GetSafeNormal();
	const FVector Pos=M->Player->EyeUE()+F*58.-Right*40.-Up*32.;
	Carrier->SetWorldLocationAndRotation(Pos,FRotator(0,F.Rotation().Yaw+12.,0));
}
void FS47MidnightPests::DrawAnimals(double Dt)
{
	MoveCarrier();
	for(int32 I=0;I<Rats.Num();++I)
	{
		FAnimal& Rat=Rats[I];
		if(Rat.State==ERat::Hidden && Clock>=Rat.Start)
		{
			Rat.State=ERat::Loose; Rat.Mesh->SetVisibility(true);
		}
		if(Rat.State==ERat::InCarrier)
		{
			const int32 Slot=InHand.Find(I);
			Rat.Mesh->SetVisibility(Slot>=0 && Slot<3);
			if(Slot>=0 && Slot<3)
			{
				const FTransform T=Carrier->GetComponentTransform();
				Rat.Mesh->SetWorldLocationAndRotation(T.TransformPosition({-3.,(Slot-1)*9.,-6.}),T.Rotator());
			}
			continue;
		}
		if(Rat.State!=ERat::Loose) continue;
		const FVector2D Dir=Rat.bForward?Rat.End-Rat.Home:Rat.Home-Rat.End;
		const double Length=Dir.Size();
		if(Rat.Rest>0.) Rat.Rest-=Dt;
		else if(Length>.01)
		{
			Rat.Progress=FMath::Min(1.,Rat.Progress+Dt*Rat.Speed/Length);
			Rat.At=Rat.bForward ? FMath::Lerp(Rat.Home,Rat.End,Rat.Progress) : FMath::Lerp(Rat.End,Rat.Home,Rat.Progress);
			if(Rat.Progress>=1.) { Rat.bForward=!Rat.bForward; Rat.Progress=0.; Rat.Rest=.32+.10*(I%5); }
		}
		const double Bob=Rat.Rest>0.?0.:.9*FMath::Abs(FMath::Sin(Clock*16.+I));
		Rat.Mesh->SetWorldLocationAndRotation(S47Three::ToUE(RatPosition(I))+FVector(0,0,-8.+Bob),FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Dir.Y,Dir.X)),0));
	}
}

int32 FS47MidnightPests::AimedRat() const
{
	int32 Best=INDEX_NONE; double BestDistance=TNumericLimits<double>::Max();
	const FVector Eye=M->Player->EyeUE(), F=M->Player->ForwardUE();
	for (int32 I=0;I<Rats.Num();++I)
	{
		if(Rats[I].State!=ERat::Loose) continue;
		const FVector At=RatPosition(I);
		const FVector D=S47Three::ToUE(At)-Eye;
		const double AimError=(D-F*FVector::DotProduct(D,F)).Size();
		if(AimError<BestDistance && Focused(At,2.65,.24)) { BestDistance=AimError; Best=I; }
	}
	return Best;
}

void FS47MidnightPests::Unload()
{
	if(InHand.IsEmpty()) return;
	for(int32 I:InHand)
	{
		Rats[I].State=ERat::Delivered;
		const int32 Slot=Collected+InHand.Find(I);
		if(auto* Mesh=Rats[I].Mesh.Get())
		{
			Mesh->SetVisibility(Slot<4);
			if(Slot<4)
			{
				const FVector Local(-9.+18.*(Slot/2),-10.+20.*(Slot%2),-20.);
				Mesh->SetWorldLocationAndRotation(Pen->GetComponentTransform().TransformPosition(Local),
					FRotator(0.,Slot%2 ? 171. : 6.,0.));
			}
		}
	}
	const int32 Batch=InHand.Num();
	Collected+=Batch; InHand.Reset();
	if(PenCount.IsValid()) PenCount->SetText(FText::FromString(FString::Printf(TEXT("COUNTY LIVE TRANSFER\nRECEIVED  %02d"),Collected)));
	if(M->Audio) M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.35f,.At=PenAt()});
	if(Collected>=Target) Finish(true);
	else Tell(FString::Printf(TEXT("County receipt: %d delivered, %d total. Transfer pay %s."),Batch,Collected,*Dollars(PayCents())));
}

void FS47MidnightPests::Finish(bool bSuccess)
{
	Phase=bSuccess?EPhase::Cleared:EPhase::Expired;
	for(FAnimal& Rat:Rats) if(Rat.State!=ERat::Delivered && Rat.Mesh.IsValid()) Rat.Mesh->SetVisibility(false);
	InHand.Reset();
	if(Carrier.IsValid()) Carrier->SetVisibility(false,true);
	if(PestScaled()) UE_LOG(LogTemp,Display,TEXT("S47 Midnight: pest pay scaled to the till, %d delivered, %s, %d cents."),Collected,bSuccess?TEXT("bonus posted"):TEXT("no bonus"),PayCents());
	Tell(Report());
}
void FS47MidnightPests::CloseShift()
{
	if(Phase==EPhase::Active) Finish(false);
	else if(OccupiesQueue()) Phase=EPhase::Unanswered;
}
int32 FS47MidnightPests::PayFor(int32 Count,bool bCleared,bool bScaled)
{
	return Count*(bScaled?25:500)+(bCleared?(bScaled?125:2500):0);
}
int32 FS47MidnightPests::PayCents() const { return PayFor(Collected,Phase==EPhase::Cleared,PestScaled()); }
bool FS47MidnightPests::PayScaleSelfTest()
{
	return PayFor(17,true,true)==550 && PayFor(17,false,true)==425 && PayFor(0,false,true)==0
		&& PayFor(17,true,false)==11000 && PayFor(4,false,false)==2000;
}
FString FS47MidnightPests::Report() const
{
	if(Phase==EPhase::Off || Phase==EPhase::Waiting) return {};
	if(Phase==EPhase::Unanswered) return TEXT("County animal control: call unanswered. No transfer was signed.");
	const bool bScaled=PestScaled();
	return FString::Printf(TEXT("County animal control: %d of 20 packrats delivered at %s each. %s   Total %s."),Collected,
		bScaled?TEXT("$0.25"):TEXT("$5"),
		Phase==EPhase::Cleared?(bScaled?TEXT("Target of 17 met: $1.25 bonus posted."):TEXT("Target of 17 met: $25 bonus posted.")):TEXT("Target of 17 missed: no bonus."),*Dollars(PayCents()));
}

void FS47MidnightPests::Step(double Dt,bool bCanRing,bool bPaused)
{
	if(Phase==EPhase::Waiting && bCanRing)
	{
		Phase=EPhase::Ringing; Left=38.; NextSound=0.; Clock=0.;
		Phone->SetVisibility(true); Carrier->SetVisibility(true,true); Pen->SetVisibility(true,true);
	}
	if(!OccupiesQueue() || bPaused) return;
	Clock+=Dt; Left=FMath::Max(0.,Left-Dt);
	if(Left<=0.)
	{
		if(Phase==EPhase::Active) Finish(false);
		else { Phase=EPhase::Unanswered; Carrier->SetVisibility(false,true); Tell(Report()); }
		return;
	}
	if(Phase==EPhase::Ringing && Clock>=NextSound)
	{
		NextSound=Clock+5.;
		if(M->Audio) M->Audio->Sfx(TEXT("phoneRing"),FS47Sound{.Gain=.62f,.At=PhoneAt});
	}
	if(Phase!=EPhase::Active) return;
	DrawAnimals(Dt);
	if(Clock>=NextSound)
	{
		NextSound=Clock+3.4;
		const FVector2D Clerk(M->Player->Pos.X,M->Player->Pos.Z);
		int32 Nearest=INDEX_NONE; double Dist=TNumericLimits<double>::Max();
		for(int32 I=0;I<Rats.Num();++I)
		{
			const double D=FVector2D::DistSquared(Clerk,Rats[I].At);
			if(Rats[I].State==ERat::Loose && D<Dist) { Nearest=I; Dist=D; }
		}
		if(Nearest!=INDEX_NONE && M->Audio) M->Audio->Sfx(FString::Printf(TEXT("stepGravel%d"),Nearest%5),FS47Sound{.Gain=.16f,.Rate=1.7f,.At=RatPosition(Nearest)});
	}
}
FString FS47MidnightPests::Prompt(bool HandsFree) const
{
	if(Phase==EPhase::Ringing && Focused(PhoneAt,2.65,.25)) return TEXT("Answer county animal-control phone");
	if(Phase==EPhase::Briefed && Focused(CarrierAt(),2.65,.32))
		return HandsFree ? TEXT("Pick up live carrier and start 60-second sweep") : TEXT("Put down what you are carrying first");
	if(Phase!=EPhase::Active) return {};
	if((Focused(PenLatch(),2.9,.44) || Focused(PenAt(),2.9,.44)))
		return InHand.IsEmpty() ? TEXT("County transfer pen   /   carrier empty") : FString::Printf(TEXT("Transfer %d packrats to the county pen"),InHand.Num());
	if(AimedRat()==INDEX_NONE) return {};
	return InHand.Num()<Capacity ? FString::Printf(TEXT("Catch packrat   /   carrier %d of %d"),InHand.Num(),Capacity)
		: TEXT("Carrier full. Transfer these packrats outside.");
}
bool FS47MidnightPests::Use(bool HandsFree)
{
	if(Phase==EPhase::Ringing && Focused(PhoneAt,2.65,.25))
	{
		Phase=EPhase::Briefed; Left=45.;
		Tell(FString(TEXT("Animal control: the grain truck left packrats by your shop door. Take the wire carrier. Bring 17 to our blue transfer pen in a minute. "))+(PestScaled()?FString(TEXT("Twenty-five cents for each signed in, a dollar twenty-five for a full sweep.")):FString(TEXT("Five dollars for each signed in, twenty-five for a full sweep."))));
		return true;
	}
	if(Phase==EPhase::Briefed && Focused(CarrierAt(),2.65,.32))
	{
		if(HandsFree) StartSweep(); else Tell(TEXT("Leave the object you are carrying at its station, then lift the wire carrier."));
		return true;
	}
	if(Phase!=EPhase::Active) return false;
	if((Focused(PenLatch(),2.9,.44) || Focused(PenAt(),2.9,.44))) { Unload(); return true; }
	const int32 I=AimedRat();
	if(I!=INDEX_NONE && InHand.Num()<Capacity)
	{
		Rats[I].State=ERat::InCarrier;
		InHand.Add(I);
		if(M->Audio) M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.3f,.At=RatPosition(I)});
	}
	return true;
}
FString FS47MidnightPests::Objective() const
{
	if(Phase==EPhase::Ringing) return TEXT("The field telephone is ringing on the left end of the till.");
	if(Phase==EPhase::Briefed) return TEXT("Animal control: collect the wire carrier just inside the shop door. The clock starts when you lift it.");
	if(Phase!=EPhase::Active) return {};
	return FString::Printf(TEXT("Animal control  %d s   /   %d of 17 signed in   /   %d of 8 in carrier. Blue transfer pen outside the shop door."),
		FMath::CeilToInt32(Left),Collected,InHand.Num());
}
