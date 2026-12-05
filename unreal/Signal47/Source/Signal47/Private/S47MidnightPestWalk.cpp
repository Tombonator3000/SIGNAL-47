#include "S47MidnightPests.h"

#if !UE_BUILD_SHIPPING
#include "S47Keys.h"
#include "S47Main.h"
#include "S47MidnightShift.h"
#include "S47Three.h"
#include "S47ThreatNavigation.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

bool FS47MidnightPests::WalkProbe(bool bTimeout,double Dt,int32 TillNow)
{
	// This takes over from the normal six-ticket fixture only for the county occurrence.
	// The player walks with the walker's real inputs and presses the configured use key.
	static bool SawRing=false, Verified=false, TookPhoto=false;
	static int32 Trips=0, LastCount=0, TillAtCall=0;
	static double Began=0, Metres=0, NextUse=0, LastProgress=0;
	static FVector2D LastPos, RouteGoal; static TArray<FVector2D> Path;
	static bool PenPhoto=false, BlockPhoto=false;
	static double MissingSince=0.;
	static FKey Pressed; static int32 Wanted=INDEX_NONE;
	if(Verified || Phase==EPhase::Off || Phase==EPhase::Waiting) return false;
	auto* Walker=M->Player.Get(); auto* PC=Cast<APlayerController>(Walker->GetController());
	if(!PC) return false;
	const double Now=FPlatformTime::Seconds();
	const FVector2D Here(Walker->Pos.X,Walker->Pos.Z);
	auto Capture=[&](const TCHAR* File)
	{
		FString Dir; FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Dir);
		if(Dir.StartsWith(TEXT("/tmp/"))) FScreenshotRequest::RequestScreenshot(Dir/File,true,false);
	};
	auto DescribePen=[&]()
	{
		const FVector Eye=Walker->EyeUE(), Target=S47Three::ToUE(PenLatch()), Fwd=Walker->ForwardUE();
		FHitResult Hit;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(CalicheTransferProbe),true,Walker);
		M->Web->GetWorld()->LineTraceSingleByChannel(Hit,Eye,Target,ECC_Visibility,Query);
		UE_LOG(LogTemp,Display,TEXT("Caliche transfer probe: eye %s, latch %s, %.1f cm, dot %.3f, direct hit %s at %.1f cm, player prompt '%s'"),
			*S47Three::ToThree(Eye).ToCompactString(),*PenLatch().ToCompactString(),FVector::Dist(Eye,Target),
			FVector::DotProduct(Fwd,(Target-Eye).GetSafeNormal()),*GetNameSafe(Hit.GetComponent()),Hit.Distance,*M->Midnight->Prompt());
	};
	auto Failure=[&](const FString& Why)
	{
		Walker->TestMove.Reset(); Walker->bTestRun=false; Verified=true;
		UE_LOG(LogTemp,Error,TEXT("S47 Midnight FAIL: physical county pest sweep: %s; delivered %d, in hand %d, elapsed %.2f, walked %.2f m, phase %d position %.2f,%.2f"),
			*Why,Collected,InHand.Num(),Clock,Metres,int32(Phase),Here.X,Here.Y);
		FPlatformMisc::RequestExitWithStatus(false,1);
	};
	if(Pressed.IsValid())
	{
		PC->InputKey(FInputKeyEventArgs::CreateSimulated(Pressed,IE_Released,0.));
		Pressed=FKey();
	}
	if(!SawRing) { SawRing=true; LastPos=Here; LastProgress=Now; TillAtCall=TillNow; }
	if(TillNow!=TillAtCall+500*Collected+(Phase==EPhase::Cleared?2500:0))
	{
		Failure(TEXT("register total disagrees with physical deliveries and one clearance bonus")); return true;
	}
	const double Travel=FVector2D::Distance(Here,LastPos); LastPos=Here;
	if(Travel>1.5 && Dt<.25) { Failure(TEXT("player displaced discontinuously")); return true; }
	if(Phase==EPhase::Active) Metres+=Travel;
	if(Collected>LastCount) { LastCount=Collected; ++Trips; LastProgress=Now; }
	if(Phase==EPhase::Cleared || Phase==EPhase::Expired || Phase==EPhase::Unanswered)
	{
		Walker->TestMove.Reset(); Walker->bTestRun=false;
		const bool Correct=bTimeout ? Phase==EPhase::Expired && Collected==4 && PayCents()==2000
			: Phase==EPhase::Cleared && Collected>=Target && Clock<=60. && Trips>=3 && PayCents()==Collected*500+2500;
		if(!Correct || Metres<4.) { Failure(TEXT("transfer or reward disagrees with the walked sweep")); return true; }
		UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified: county pest sweep %s, %d/20 delivered, %d transfers, %d cents, %.2f playable seconds, %.2f real seconds, %.2f metres with normal walking and use"),
			bTimeout?TEXT("timed out"):TEXT("cleared"),Collected,Trips,PayCents(),Clock,Now-Began,Metres);
		Verified=true; return false;
	}
	if(Now-LastProgress>28. && !(bTimeout && LastCount==4))
	{
		Failure(TEXT("lost walkable route to phone, animal or transfer pen")); return true;
	}
	auto Aim=[&](FVector Target)
	{
		const FVector D=Target-FVector(Here.X,Walker->FloorY+Walker->Eye,Here.Y);
		Walker->Yaw=FMath::Atan2(-D.X,-D.Z);
		Walker->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
	};
	auto WalkToward=[&](const FVector2D& Goal)
	{
		if(FVector2D::Distance(Here,Goal)<.16)
		{
			Walker->TestMove.Reset(); Walker->bTestRun=false;
			Path.Reset(); return;
		}
		if(Path.IsEmpty() || !RouteGoal.Equals(Goal,.20))
		{
			TArray<FS47Rect> Local;
			for(const auto& R:M->Web->Colliders()) if(R.bEnabled && R.MaxX>7969 && R.MinX<8001 && R.MaxZ>2045 && R.MinZ<2085) Local.Add(R);
			const TArray<FVector2D> Seeds={{7984.8,2067.20},{7982.35,2067.20},{7977.96,2067.55},
				{7978.53,2072.},{7975.45,2077.4},{7980.,2076.95},{7981.15,2071.55},{7987.4,2063.65}};
			Path=FS47ThreatNavigation::FindPath(Here,Goal,Seeds,Local,.29,
				[&](const FVector2D& A,const FVector2D& B) {
					const int Steps=FMath::Max(1,FMath::CeilToInt(FVector2D::Distance(A,B)/.18));
					for(int J=1;J<=Steps;++J) { const FVector2D P=FMath::Lerp(A,B,double(J)/Steps); if(!Walker->Walkable(P.X,P.Y)) return false; }
					return true;
				});
			RouteGoal=Goal;
		}
		while(!Path.IsEmpty() && FVector2D::Distance(Here,Path[0])<.15) Path.RemoveAt(0,1,EAllowShrinking::No);
		const FVector2D D=(Path.IsEmpty()?Goal:Path[0])-Here;
		Walker->Yaw=FMath::Atan2(-D.X,-D.Y); Walker->Pitch=-.08;
		Walker->bTestRun=Phase==EPhase::Active && D.Size()>.8;
		const double Speed=Walker->Speed*(Walker->bTestRun?1.6:1.);
		Walker->TestMove=FVector2D(0,-FMath::Clamp(D.Size()/(FMath::Max(.02,Dt)*Speed),.2,1.));
	};
	auto UseAt=[&](FVector Target,const FVector2D& Approach,const TCHAR* PromptStarts)
	{
		if(FVector2D::Distance(Here,Approach)>.27) { WalkToward(Approach); return; }
		Walker->TestMove.Reset(); Walker->bTestRun=false; Aim(Target);
		if(Now<NextUse || !M->Midnight->Prompt().StartsWith(PromptStarts)) return;
		for(const FKey& Key:S47Keys::KeysOf(TEXT("use"))) if(!Key.IsGamepadKey())
		{
			Pressed=Key; PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Pressed,1.));
			NextUse=Now+.57; LastProgress=Now; break;
		}
	};
	if(Phase==EPhase::Ringing)
	{
		UseAt({7980.03,6.61,2070.29},{7980.58,2071.35},TEXT("Answer county")); return true;
	}
	if(Phase==EPhase::Briefed)
	{
		UseAt(CarrierAt(),{7981.92,2067.30},TEXT("Pick up live")); return true;
	}
	if(!Began) { Began=Now; LastProgress=Now; }
	if(bTimeout && Collected==4 && !InHand.IsEmpty())
	{
		Walker->TestMove.Reset(); Walker->bTestRun=false; return true;
	}
	if(InHand.Num()>=Capacity || (!InHand.IsEmpty() && (Collected+InHand.Num()>=Target || (bTimeout && Collected==0 && InHand.Num()>=4))))
	{
		Wanted=INDEX_NONE;
		const FVector2D Stand(7984.86,2067.30);
		if(FVector2D::Distance(Here,Stand)<=.27)
		{
			const bool Visible=M->Midnight->Prompt().StartsWith(TEXT("Transfer "));
			if(Visible && !PenPhoto) { Capture(TEXT("county-transfer-pen.png")); PenPhoto=true; DescribePen(); }
			if(!Visible)
			{
				if(MissingSince<=0.) MissingSince=Now;
				if(!BlockPhoto && Now-MissingSince>1.) { Capture(TEXT("county-transfer-blocked.png")); BlockPhoto=true; DescribePen(); }
			}
			else MissingSince=0.;
		}
		else MissingSince=0.;
		UseAt(PenLatch(),Stand,TEXT("Transfer ")); return true;
	}
	if(!Rats.IsValidIndex(Wanted) || Rats[Wanted].State!=ERat::Loose)
	{
		Wanted=INDEX_NONE; double Best=TNumericLimits<double>::Max();
		for(int32 I=0;I<Rats.Num();++I)
		{
			const double D=FVector2D::DistSquared(Here,Rats[I].Home);
			if(Rats[I].State==ERat::Loose && D<Best) { Wanted=I; Best=D; }
		}
	}
	if(Wanted==INDEX_NONE) return true;
	const FVector TargetPoint=RatPosition(Wanted);
	const double Dist=FVector2D::Distance(Here,Rats[Wanted].At);
	if(Dist>1.4)
	{
		WalkToward(Rats[Wanted].Home); return true;
	}
	Walker->TestMove.Reset(); Walker->bTestRun=false; Aim(TargetPoint);
	if(Prompt(true).StartsWith(TEXT("Catch packrat")) && !TookPhoto)
	{
		FString Dir; FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Dir);
		if(Dir.StartsWith(TEXT("/tmp/"))) FScreenshotRequest::RequestScreenshot(Dir/TEXT("grain-truck-packrats.png"),true,false);
		TookPhoto=true;
	}
	UseAt(TargetPoint,Here,TEXT("Catch packrat"));
	return true;
}
#endif
