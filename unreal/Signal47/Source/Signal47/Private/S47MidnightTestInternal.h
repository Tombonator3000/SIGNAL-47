#pragma once

#include "S47MidnightShift.h"
#include "S47Startup.h"
#include "S47MidnightStaffRoom.h" // STAFF ROOM
#include "S47MidnightShift.h"
#include "S47Audio.h"
#include "S47ThreatNavigation.h"
#include "S47MidnightPoster.h"
#include "S47MidnightPests.h"
#include "S47CaseFieldTest.h"
#include "S47Flow.h"
#include "S47Main.h"
#include "S47Keys.h"
#include "S47Props.h"
#include "S47MidnightCounter.h"
#include "S47Json.h"
#include "S47MidnightPackaging.h"
#include "Components/StaticMeshComponent.h"
#include "S47MidnightReview.h"
#include "S47MidnightTerminal.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "S47MidnightStation.h"
#include "S47MidnightTraffic.h" // PLAY-1208
#include "S47MidnightIsland.h"
#include "S47MidnightCloserLook.h"
#include "S47UI.h"
#include "S47Walker.h"
#include "S47Three.h"
#include "S47ThreatNavigation.h"
#include "S47GasBayDoor.h"
#include "S47Web.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/IConsoleManager.h"
#include "S47MidnightLocals40.h" // LOCALS40
#include "UnrealClient.h"
#include "S47GasBayDoor.h"
#include "S47ThreatNavigation.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"

namespace S47MidnightTestLocal
{
	enum class ETestStage : uint8 { Off, Timecard, BetweenVisits, Serving, Pump, Dispatch, Prepare, Hunt, Close, Report };

	const TArray<FVector2D>& ServiceWaypoints();
	bool StandAt(US47Main* M, FName Mark);
	FString Part(const FString& S, const TCHAR* After, const TCHAR* Before);

	struct FS47MidnightProbesCtx
	{
		US47Main* M;
		double Dt;
		double Now;
		bool GlimpseProof;
		bool OddProof;
		bool Pests;
		bool ShortSweep;
		bool AisleVisitor;
		bool LetPass;
		bool D330Proof;
		bool YardRound;
		bool OrderFunds;
		bool Wholesale;
		bool OrderCarry;
		bool OrderDelivery;
		bool StockCount;
		bool EasyUseProof;
		bool IslandProof;
		bool& Finished;
		bool& Entered;
		bool& BackAtTitle;
		bool& StockTripDone;
		bool& EarnForOrder;
		int32& PriorActive;
		int32& PriorCases;
		int32& CarryStep;
		int32& ExpectedFloat;
		int32& WholesaleSales;
		int32& WholesaleUnits;
		int32& WholesaleReturned;
		int32& WholesaleTill;
		int32& UnsignedTransfer;
		int32& YardStep;
		int32& YardWallet;
		int32& YardTill;
		int32& YardTicket;
		double& Next;
		double& LastProgress;
		double& YardMetres;
		FString& YardName;
		FString& ShotDir;
		FName& LastMark;
		FS47MidnightStockTake& ExpectedStock;

		TFunction<void(const FString&)> Fail;
		TFunction<FS47MidnightStation*(const TSharedPtr<FS47MidnightShift>&)> ShiftStation;
		TFunction<FS47MidnightCounter*(const TSharedPtr<FS47MidnightShift>&)> ShiftCounter;
		TFunction<FS47MidnightPests*(const TSharedPtr<FS47MidnightShift>&)> ShiftPests;
		TFunction<ETestStage(const TSharedPtr<FS47MidnightShift>&)> ShiftStage;
		TFunction<int32(const TSharedPtr<FS47MidnightShift>&)> ShiftNight;
		TFunction<int32(const TSharedPtr<FS47MidnightShift>&)> ShiftSeed;
		TFunction<int32(const TSharedPtr<FS47MidnightShift>&)> ShiftOpeningFloat;
		TFunction<FString(const TSharedPtr<FS47MidnightShift>&)> ShiftProfileFile;
		TFunction<int32(const TSharedPtr<FS47MidnightShift>&)> ShiftNetTill;
		TFunction<int32(const TSharedPtr<FS47MidnightShift>&)> ShiftBuyingCash;
		TFunction<int32(const TSharedPtr<FS47MidnightShift>&)> ShiftGroceryPrice;
		TFunction<bool(const TSharedPtr<FS47MidnightShift>&, int32)> ShiftWriteProgress;
		TFunction<bool(const TSharedPtr<FS47MidnightShift>&, int32)> ShiftBuyShopUpgrade;
	};

#if !UE_BUILD_SHIPPING
	bool StepProbes(FS47MidnightProbesCtx& S47Ctx);
#endif
}
