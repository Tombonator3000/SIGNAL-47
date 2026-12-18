#include "S47MidnightTestInternal.h"

#if !UE_BUILD_SHIPPING
bool S47MidnightTestLocal::StepProbes(FS47MidnightProbesCtx& S47Ctx)
{
	using namespace S47MidnightTestLocal;
	US47Main* M = S47Ctx.M;
	const double Dt = S47Ctx.Dt;
	const double Now = S47Ctx.Now;
	const bool GlimpseProof = S47Ctx.GlimpseProof;
	const bool OddProof = S47Ctx.OddProof;
	const bool Pests = S47Ctx.Pests;
	const bool ShortSweep = S47Ctx.ShortSweep;
	const bool AisleVisitor = S47Ctx.AisleVisitor;
	const bool LetPass = S47Ctx.LetPass;
	const bool D330Proof = S47Ctx.D330Proof;
	const bool YardRound = S47Ctx.YardRound;
	const bool OrderFunds = S47Ctx.OrderFunds;
	const bool Wholesale = S47Ctx.Wholesale;
	const bool OrderCarry = S47Ctx.OrderCarry;
	const bool OrderDelivery = S47Ctx.OrderDelivery;
	const bool StockCount = S47Ctx.StockCount;
	const bool EasyUseProof = S47Ctx.EasyUseProof;
	const bool IslandProof = S47Ctx.IslandProof;
	bool& Finished = S47Ctx.Finished;
	bool& Entered = S47Ctx.Entered;
	bool& BackAtTitle = S47Ctx.BackAtTitle;
	bool& StockTripDone = S47Ctx.StockTripDone;
	bool& EarnForOrder = S47Ctx.EarnForOrder;
	int32& PriorActive = S47Ctx.PriorActive;
	int32& PriorCases = S47Ctx.PriorCases;
	int32& CarryStep = S47Ctx.CarryStep;
	int32& ExpectedFloat = S47Ctx.ExpectedFloat;
	int32& WholesaleSales = S47Ctx.WholesaleSales;
	int32& WholesaleUnits = S47Ctx.WholesaleUnits;
	int32& WholesaleReturned = S47Ctx.WholesaleReturned;
	int32& WholesaleTill = S47Ctx.WholesaleTill;
	int32& UnsignedTransfer = S47Ctx.UnsignedTransfer;
	int32& YardStep = S47Ctx.YardStep;
	int32& YardWallet = S47Ctx.YardWallet;
	int32& YardTill = S47Ctx.YardTill;
	int32& YardTicket = S47Ctx.YardTicket;
	double& Next = S47Ctx.Next;
	double& LastProgress = S47Ctx.LastProgress;
	double& YardMetres = S47Ctx.YardMetres;
	FString& YardName = S47Ctx.YardName;
	FString& ShotDir = S47Ctx.ShotDir;
	FName& LastMark = S47Ctx.LastMark;
	FS47MidnightStockTake& ExpectedStock = S47Ctx.ExpectedStock;
	const auto& Fail = S47Ctx.Fail;
	const auto& ShiftStation = S47Ctx.ShiftStation;
	const auto& ShiftCounter = S47Ctx.ShiftCounter;
	const auto& ShiftPests = S47Ctx.ShiftPests;
	const auto& ShiftStage = S47Ctx.ShiftStage;
	const auto& ShiftNight = S47Ctx.ShiftNight;
	const auto& ShiftSeed = S47Ctx.ShiftSeed;
	const auto& ShiftOpeningFloat = S47Ctx.ShiftOpeningFloat;
	const auto& ShiftProfileFile = S47Ctx.ShiftProfileFile;
	const auto& ShiftNetTill = S47Ctx.ShiftNetTill;
	const auto& ShiftBuyingCash = S47Ctx.ShiftBuyingCash;
	const auto& ShiftGroceryPrice = S47Ctx.ShiftGroceryPrice;
	const auto& ShiftWriteProgress = S47Ctx.ShiftWriteProgress;
	const auto& ShiftBuyShopUpgrade = S47Ctx.ShiftBuyShopUpgrade;
	(void)Dt; (void)Now; (void)GlimpseProof; (void)OddProof; (void)Pests; (void)ShortSweep;
	(void)AisleVisitor; (void)LetPass; (void)D330Proof; (void)YardRound; (void)OrderFunds;
	(void)Wholesale; (void)OrderCarry; (void)OrderDelivery; (void)StockCount;
	(void)EasyUseProof; (void)IslandProof; (void)Finished; (void)Entered; (void)BackAtTitle;
	(void)StockTripDone; (void)EarnForOrder; (void)PriorActive; (void)PriorCases;
	(void)CarryStep; (void)ExpectedFloat; (void)WholesaleSales; (void)WholesaleUnits;
	(void)WholesaleReturned; (void)WholesaleTill; (void)UnsignedTransfer;
	(void)YardStep; (void)YardWallet; (void)YardTill; (void)YardTicket;
	(void)Next; (void)LastProgress; (void)YardMetres; (void)YardName; (void)ShotDir;
	(void)LastMark; (void)ExpectedStock;

	bool S47FellThrough = false;
	[&]() -> void
	{
	// S6 Glimpses (-S47MidnightGlimpseTest, nights 1, 4, 6, 9; -S47MidnightGlimpseKind=<id>): from the first driver at the till the probe
	// forces the night's glimpse, looks at it as the clerk would, and starts the hunt where it was seen.
	static bool bGlimpseProbe=false;
	if(GlimpseProof && Entered && M->Midnight && ShiftStation(M->Midnight))
	{
		if(!bGlimpseProbe && ShiftStation(M->Midnight)->AtCounter()) bGlimpseProbe=true;
		if(bGlimpseProbe)
		{
			LastProgress=Now;
			if(M->UI->Modal()) M->UI->Close();
			ShiftStation(M->Midnight)->ProbeGlimpseForTest();
			return;
		}
	}
	// S3 Odd (-S47MidnightOddTest, seed 47; night 3 the small one in the shirt, 5 the singer, 9 the hairy one): from the first driver at
	// the till the probe forces the night's guest, meets it as the clerk would and reads back the consequence.
	static bool bOddProbe=false;
	if(OddProof && Entered && M->Midnight && ShiftStation(M->Midnight))
	{
		if(!bOddProbe && ShiftStation(M->Midnight)->AtCounter()) bOddProbe=true;
		if(bOddProbe)
		{
			LastProgress=Now;
			if(M->UI->Modal()) M->UI->Close();
			ShiftStation(M->Midnight)->ProbeOddForTest();
			return;
		}
	}
	if(Entered && M->Midnight && ShiftCounter(M->Midnight)->Completed()>0 && FParse::Param(FCommandLine::Get(),TEXT("S47MidnightTallClerkTest")))
	{
		const auto Shift=M->Midnight;
		if(!Shift || !ShiftStation(Shift)) { Fail(TEXT("No station for generator visit")); return; }
		static const int32 OpeningTill=ShiftNetTill(Shift), Sales=ShiftCounter(Shift)->SalesCents(), OpeningDuty=ShiftStation(Shift)->ExtraDutyCents();
		// G-13 night 14 (S47MidnightStaffMarkTest): the same visit behind the counter, where provoking it is the audit's staff mark.
		const int32 TallNight=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightStaffMarkTest")) ? 14 : 3;
		// From roster night 7 the breaker reset the probe performs posts $1.25 extra duty (ExtraDutyCents), so the till
		// rises by exactly that on night 14. It is not a receipt: hold everything else in the till unchanged.
		const int32 Duty=ShiftStation(Shift)->ExtraDutyCents()-OpeningDuty;
		const bool DutyOk=Duty==0 || (Duty==125 && TallNight>=7 && !ShiftStation(Shift)->ShopPowerOut());
		if(ShiftNight(Shift)!=TallNight || ShiftSeed(Shift)!=47 || ShiftCounter(Shift)->Completed()!=1 || ShiftCounter(Shift)->SalesCents()!=Sales
			|| !DutyOk || ShiftNetTill(Shift)-Duty!=OpeningTill)
			{ Fail(FString::Printf(TEXT("Tall-clerk fixture needs shift %d, seed 47 and an unchanged single receipt"),TallNight)); return; }
		if(M->UI->Modal()) M->UI->Close();
		ShiftStation(Shift)->ProbeTallClerkForTest(FParse::Param(FCommandLine::Get(),TEXT("S47MidnightTallProvoke")));
		return;
	}
	if(Entered && FParse::Param(FCommandLine::Get(),TEXT("S47MidnightRoomLightsTest")))
	{
		auto S=M->Midnight;
		if(!S || !M->Player) { Fail(TEXT("Room-light proof requires the player")); return; }
		if(ShiftStage(S)==ETestStage::Timecard) { FS47CaseFieldTest::ClickVisibleButton(M,TEXT("Clock in")); return; }
		static const TCHAR* Rooms[]={TEXT("LightShop"),TEXT("LightWorkshop"),TEXT("LightHall"),TEXT("LightStock"),
			TEXT("LightParts"),TEXT("LightJanitor"),TEXT("LightWC1"),TEXT("LightWC2")};
		static int32 Room=0, Action=0, Misses=0;
		static double Retry=0.;
		if(Now<Retry) return;
		Retry=Now+FMath::Max(.45,S47Keys::UseDebounce()+.18);
		const auto AdvanceRoom=[&] {
			Action=0;
			if(++Room!=UE_ARRAY_COUNT(Rooms)) return;
			if(Misses>0) { Fail(FString::Printf(TEXT("%d room light checks failed"),Misses)); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight PASS: eight physical light switches operated from a fresh timecard"));
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0);
		};
		const auto Face=[&](int32 I,bool On)
		{
			const FName Mark(Rooms[I]);
			if(LastMark!=Mark)
			{
				if(!StandAt(M,Mark)) Fail(FString::Printf(TEXT("Missing switch anchor %s"),Rooms[I]));
				LastMark=Mark;
				return false; // The walker's camera applies yaw and pitch on the next frame.
			}
			const FString Focus=S->Prompt();
			if(Focus.Contains(On?TEXT("Switch room lights off"):TEXT("Switch room lights on"))) return true;
			const FVector Eye=M->Player->EyeUE(), Forward=M->Player->ForwardUE();
			FHitResult Hit;
			FS47MidnightStation::VisibleSurface(M,Eye,Eye+Forward*175.,Hit,true);
			UE_LOG(LogTemp,Error,TEXT("Caliche light check: %s expected switch %s, focus '%s', visible '%s' at %.0f cm"),Rooms[I],On?TEXT("on"):TEXT("off"),*Focus,*GetNameSafe(Hit.GetComponent()),Hit.Distance);
			++Misses;
			AdvanceRoom();
			return false;
		};
		if(Action==0)
		{
			if(!Face(Room,true)) return;
			S->Use(); ++Action;
		}
		else if(Action==1)
		{
			if(!Face((Room+1)%UE_ARRAY_COUNT(Rooms),true)) return;
			++Action;
		}
		else if(Action==2)
		{
			if(!Face(Room,false)) return;
			ShiftStation(S)->MirrorPower(false);
			if(!ShiftStation(S)->ShopPowerOut() || !Face(Room,false)) { Fail(TEXT("Room switch lost its position at the breaker")); return; }
			ShiftStation(S)->MirrorPower(true);
			if(ShiftStation(S)->ShopPowerOut() || !Face(Room,false)) { Fail(TEXT("Room switch lost its position when power returned")); return; }
			S->Use(); ++Action;
		}
		else if(Face(Room,true))
		{
			UE_LOG(LogTemp,Display,TEXT("Caliche lights: %s switches independently and survives breaker cycle"),Rooms[Room]);
			AdvanceRoom();
		}
		return;
	}
	if(Entered && D330Proof && !BackAtTitle)
	{
		auto S=M->Midnight;
		if(!S || !ShiftStation(S) || !M->Player) { Fail(TEXT("D330 proof requires the station and player")); return; }
		if(ShiftStage(S)==ETestStage::Timecard) { LastProgress=Now; FS47CaseFieldTest::ClickVisibleButton(M,TEXT("Clock in")); return; }
		static int32 Phase=0;
		static int32 BeforeCash=0;
		if(Phase==0)
		{
			if(!ShiftStation(S)->DeskRadioOn() || !ShiftStation(S)->UpgradesOn() || !ShiftStation(S)->UvTellsOn()) { Fail(TEXT("D330 CVars must be active")); return; }
			if(!ShiftStation(S)->RadioLitForTest() || ShiftStation(S)->RadioStationForTest()!=TEXT("caliche"))
			{ Fail(FString::Printf(TEXT("Desk radio did not start on 1420 AM caliche (on=%d st=%s)"),ShiftStation(S)->RadioLitForTest(),*ShiftStation(S)->RadioStationForTest())); return; }
			if(!StandAt(M,TEXT("DeskRadio"))) { Fail(TEXT("Missing DeskRadio anchor")); return; }
			Phase=1; LastProgress=Now; return;
		}
		if(Phase==1)
		{
			if(!S->Prompt().Contains(TEXT("Tune counter AM radio")))
			{ Fail(FString::Printf(TEXT("Expected DeskRadio focus prompt, got '%s'"),*S->Prompt())); return; }
			if(!ShiftStation(S)->CycleRadioForTest() || ShiftStation(S)->RadioStationForTest()!=TEXT("roswell") || !ShiftStation(S)->RadioLitForTest())
			{ Fail(TEXT("DeskRadio did not cycle to 1230 AM roswell")); return; }
			if(!ShiftStation(S)->CycleRadioForTest() || ShiftStation(S)->RadioStationForTest()!=TEXT("far") || !ShiftStation(S)->RadioLitForTest())
			{ Fail(TEXT("DeskRadio did not cycle to 1090 AM far")); return; }
			if(!ShiftStation(S)->CycleRadioForTest() || ShiftStation(S)->RadioLitForTest())
			{ Fail(TEXT("DeskRadio did not cycle off after 1090 AM")); return; }
			if(!ShiftStation(S)->CycleRadioForTest() || ShiftStation(S)->RadioStationForTest()!=TEXT("caliche") || !ShiftStation(S)->RadioLitForTest())
			{ Fail(TEXT("DeskRadio did not cycle back to 1420 AM caliche")); return; }
			if(!FS47MidnightStation::RadioDuckedForState(true,false) || !FS47MidnightStation::RadioDuckedForState(false,true) || FS47MidnightStation::RadioDuckedForState(false,false))
			{ Fail(TEXT("DeskRadio ducking state check failed")); return; }
			if(!ShiftStation(S)->InspectUvClueForTest(0) || ShiftStation(S)->UvCluesFoundCount()!=1 || ShiftStation(S)->UvBonusForTest()!=50)
			{ Fail(TEXT("UV phosphor clue inspection or bonus credit failed")); return; }
			const FString UvLine=ShiftStation(S)->UvReport();
			if(!UvLine.Contains(TEXT("1/3")) || !UvLine.Contains(TEXT("+50 cents")))
			{ Fail(FString::Printf(TEXT("Expected UV report to contain 1/3 and +50 cents, got '%s'"),*UvLine)); return; }
			ShiftStation(S)->SetPatronIsCopy(true);
			BeforeCash=ShiftBuyingCash(S);
			if(BeforeCash<400) { Fail(FString::Printf(TEXT("D330 route expects >= $4.00 buying cash, got %d"),BeforeCash)); return; }
			if(ShiftBuyShopUpgrade(S, -1) || ShiftBuyShopUpgrade(S, 4))
			{ Fail(TEXT("Out-of-range BuyShopUpgrade bit unexpectedly succeeded")); return; }
			if(!ShiftBuyShopUpgrade(S, 0)) { Fail(TEXT("BuyShopUpgrade(0) failed")); return; }
			if(ShiftBuyShopUpgrade(S, 0)) { Fail(TEXT("Duplicate BuyShopUpgrade(0) unexpectedly succeeded")); return; }
			if(ShiftBuyingCash(S)!=BeforeCash-400 || ShiftStation(S)->ShopUpgrades()!=1 || ShiftStation(S)->MaxRounds()!=8 || FS47MidnightStation::BraceBlowLimit(true)!=3)
			{ Fail(TEXT("ShopUpgrade effect or cash deduction mismatch")); return; }
			if(!ShiftWriteProgress(S, ShiftNight(S)+1)) { Fail(TEXT("Failed to sign D330 timecard")); return; }
			FString CardJson;
			if(!FFileHelper::LoadFileToString(CardJson,*ShiftProfileFile(S)) || !CardJson.Contains(TEXT("\"shopUpgrades\":1")))
			{ Fail(TEXT("Signed timecard did not persist shopUpgrades bitmask")); return; }
			Phase=2; LastProgress=Now; BackAtTitle=true; M->Flow->ToTitle();
			return;
		}
	}
	if (Entered && FParse::Param(FCommandLine::Get(),TEXT("S47MidnightRoomsTest")))
	{
		auto Shift = M->Midnight;
		auto* W = M->Player.Get();
		if (!Shift || !W) { Fail(TEXT("Lost the clerk during the service-room trip")); return; }
		auto* PC = Cast<APlayerController>(W->GetController());
		if (!PC) { Fail(TEXT("No player controller")); return; }

		enum class EStop { Clock, CounterView, Bay, PartsDoor, RearStairs, StockToShop, PublicDoor, Hall, Blocked, EastDoor, EastRoom, Lift, Throw, Recover, LiftAgain, Drop,
			LeaveEast, ShutEast, WestDoor, WestRoom, WestRoll, LeaveWest, StaffDoor, GoodsDoor, GoodsExit, Outside, Front, Home, Bag, Pay, Receipt };
		static EStop Stop=EStop::Clock;
		static int32 Leg=0, Slot=0, FirstBag=0, Total=0, OpeningRounds=0, OpeningTokens=0;
		static bool HadSidearm=false;
		static bool Pressed=false, TriedBlocked=false;
		static FKey Down;
		static double PauseUntil=0., PressAt=0., PressWall=0., ProgressAt=Now, LastTrace=0.;
		static FVector2D LastHere, PlannedFor;
		static TArray<FVector2D> Nodes;
		static TWeakObjectPtr<UPrimitiveComponent> First, Other;
		static FVector ThrownFrom, DroppedFrom, OtherAt;
		const FVector2D Here(W->Pos.X,W->Pos.Z);
		if (Down.IsValid()) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(Down,IE_Released,0.)); Down=FKey(); }
		if (Now < PauseUntil) return;
		if (Now-LastTrace>5.) {
			LastTrace=Now;
			UE_LOG(LogTemp,Display,TEXT("Caliche rooms probe: stop %d leg %d at %.2f/%.2f floor %.3f, focus '%s'"),int32(Stop),Leg,Here.X,Here.Y,W->FloorY,*Shift->Prompt());
		}
		const auto Halt=[&] { W->TestMove.Reset(); W->bTestRun=false; };
		if (Now-ProgressAt>14.) {
			Halt(); Fail(FString::Printf(TEXT("Room route stalled at %d.%d, %.2f/%.2f, focus '%s'"),int32(Stop),Leg,Here.X,Here.Y,*Shift->Prompt())); return;
		}
		const auto NextStop=[&](EStop To) { Halt(); Stop=To; Leg=0; Pressed=false; Nodes.Reset(); PlannedFor=FVector2D::ZeroVector; LastHere=Here; ProgressAt=Now; LastProgress=Now; };
		const auto AimUE=[&](FVector At) {
			const FVector D=S47Three::ToThree(At)-FVector(Here.X,W->FloorY+W->Eye,Here.Y);
			W->Yaw=FMath::Atan2(-D.X,-D.Z); W->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
			return FVector::DotProduct((At-W->EyeUE()).GetSafeNormal(),W->ForwardUE())>.9995;
		};
		const auto Snap=[&](const TCHAR* Name) {
			if (ShotDir.StartsWith(TEXT("/tmp/")) || ShotDir.StartsWith(FPlatformProcess::UserDir()))
				FScreenshotRequest::RequestScreenshot(ShotDir / (FString(Name)+TEXT(".png")),true,false);
			PauseUntil=Now+.35;
		};
		const auto Key=[&](FKey K) {
			const double Wall=FPlatformTime::Seconds();
			if (!K.IsValid() || Now-PressAt < FMath::Max(.4,S47Keys::UseDebounce()+.09)
				|| Wall-PressWall < FMath::Max(.4,S47Keys::UseDebounce()+.09)) return false;
			Down=K; PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.)); PressAt=Now; PressWall=Wall;
			return true;
		};
		const auto Use=[&]() {
			for (const auto& K:S47Keys::KeysOf(TEXT("use"))) if (!K.IsGamepadKey()) return Key(K);
			Fail(TEXT("No bound Use key")); return false;
		};
		const auto Walk=[&](const FVector2D& Goal,bool Plan=false) {
			if (FVector2D::Distance(Here,Goal)<.075) { Halt(); Nodes.Reset(); return true; }
			if (FVector2D::Distance(Here,LastHere)>.08) { LastHere=Here; ProgressAt=Now; LastProgress=Now; }
			if (Now-ProgressAt>6.) {
				const FVector2D Ahead=Here+(Goal-Here).GetSafeNormal()*.10;
				const auto Near=[&](const FS47Rect& R,const FVector2D& P) {
					return R.MinX<=P.X+W->Radius && R.MaxX>=P.X-W->Radius && R.MinZ<=P.Y+W->Radius && R.MaxZ>=P.Y-W->Radius;
				};
				for(const auto& R:M->Web->Colliders())
					if(R.bEnabled && (Near(R,Ahead) || Near(R,Goal)))
						UE_LOG(LogTemp,Display,TEXT("Caliche room contact %s at x %.3f..%.3f z %.3f..%.3f"),*R.Id,R.MinX,R.MaxX,R.MinZ,R.MaxZ);
				Halt(); Fail(FString::Printf(TEXT("Walker blocked on service route %d.%d: %.2f/%.2f toward %.2f/%.2f"),int32(Stop),Leg,Here.X,Here.Y,Goal.X,Goal.Y));
				return false;
			}
			if (!Goal.Equals(PlannedFor,.02)) { Nodes.Reset(); PlannedFor=Goal; }
			if (Plan && Nodes.IsEmpty()) {
				TArray<FS47Rect> Walls;
				for (const auto& B:M->Web->Colliders())
					if (B.bEnabled && B.MaxX>7957. && B.MinX<8002. && B.MaxZ>2050. && B.MinZ<2101.) Walls.Add(B);
				const auto& Seeds=ServiceWaypoints();
				Nodes=FS47ThreatNavigation::FindPath(Here,Goal,Seeds,Walls,W->Radius+.002,[&](const FVector2D& A,const FVector2D& B){
					const int N=FMath::Max(1,FMath::CeilToInt(FVector2D::Distance(A,B)/.18));
					for (int I=0;I<=N;++I) {const FVector2D P=FMath::Lerp(A,B,double(I)/N); if(!W->Walkable(P.X,P.Y)) return false;}
					return true;
				});
				if(Nodes.IsEmpty()) { Halt(); return false; }
			}
			while(Nodes.Num()>1 && FVector2D::Distance(Here,Nodes[0])<.07) Nodes.RemoveAt(0,1,EAllowShrinking::No);
			const FVector2D D=(Nodes.IsEmpty()?Goal:Nodes[0])-Here;
			W->Yaw=FMath::Atan2(-D.X,-D.Y); W->Pitch=-.08; W->bTestRun=false;
			W->TestMove=FVector2D(0.,-FMath::Clamp(D.Size()/(FMath::Max(Dt,.012)*W->Speed),.10,1.));
			return false;
		};
		const auto Anchor=[&](const TCHAR* Name,FVector& Stand,FVector& Aim) {
			if(FS47MidnightStation::Anchor(FName(Name),Stand,Aim)) return true;
			Fail(FString(TEXT("Missing service-room anchor "))+Name); return false;
		};
		const auto AtMark=[&](const TCHAR* Name) {
			FVector Stand,Aim; if(!Anchor(Name,Stand,Aim)) return false;
			return Walk({Stand.X,Stand.Z},true) && AimUE(S47Three::ToUE(Aim));
		};
		const auto Wait=[&](const TCHAR* Why) {
			if(Now-ProgressAt>10.) { Halt(); Fail(FString::Printf(TEXT("Room route %d: %s; focus '%s'"),int32(Stop),Why,*Shift->Prompt())); }
		};
		const auto Door=[&](const TCHAR* Mark,bool Open,EStop After) {
			if(!AtMark(Mark)) return;
			const FString Prompt=Shift->Prompt();
			if(Prompt.Contains(Open?TEXT("close"):TEXT("open"))) { NextStop(After); PauseUntil=Now+.8; return; }
			if((!Pressed || Now-PressAt>1.5) && Prompt.Contains(Open?TEXT("open"):TEXT("close")) && Use()) Pressed=true;
			Wait(TEXT("WC latch failed to change its actual prompt"));
		};
		const auto FaceRoll=[&](int32 Index) {
			const auto* Part=ShiftStation(Shift)->PaperForTest(Index);
			if(!IsValid(Part)) { Fail(TEXT("Washroom paper mesh not registered")); return false; }
			return AimUE(Part->GetComponentLocation());
		};
		UPrimitiveComponent* Target=nullptr;
		switch(Stop) {
		case EStop::Clock:
			if(ShiftStage(Shift)!=ETestStage::Timecard) {
				if(ShiftNight(Shift)!=1 || ShiftCounter(Shift)->Completed()!=0) { Fail(TEXT("Rooms route requires fresh shift one")); return; }
				First=ShiftStation(Shift)->PaperForTest(0); Other=ShiftStation(Shift)->PaperForTest(1);
				if(!First.IsValid() || !Other.IsValid() || First==Other || !First->IsRegistered() || !Other->IsRegistered()) { Fail(TEXT("Two distinct rendered rolls needed")); return; }
				OtherAt=Other->GetComponentLocation();
				OpeningRounds=ShiftStation(Shift)->Rounds(); OpeningTokens=ShiftStation(Shift)->TokenBalance(); HadSidearm=ShiftStation(Shift)->HasSidearm();
				NextStop(EStop::CounterView); break;
			}
			FS47CaseFieldTest::ClickVisibleButton(M,TEXT("Clock in")); break;
		case EStop::CounterView:
			if(!Walk({7980.38,2071.25},true) || !AimUE(S47Three::ToUE(7982.15,6.50,2069.13))) break;
			Snap(TEXT("rooms-original-counter")); NextStop(EStop::Bay); break;
		case EStop::Bay:
			if(!Walk({7978.60,2083.90},true)) break;
			if(!AimUE(S47Three::ToUE(7976.5,6.85,2082.0))) break;
			Snap(TEXT("rooms-workshop")); NextStop(EStop::PartsDoor); break;
		case EStop::PartsDoor:
			Door(TEXT("BackPartsDoor"),true,EStop::RearStairs); break;
		case EStop::RearStairs: {
			// STAFF ROOM: round the north end of the locker row (s47.look.StaffRoom) to the stair head; with the look off the same legs are clear.
			const FVector2D Path[]={{7971.40,2084.48},{7971.00,2086.27},{7968.70,2086.27},{7968.70,2080.05},{7967.82,2079.08},{7967.82,2077.20},{7971.40,2075.81}};
			if(Leg<UE_ARRAY_COUNT(Path)) {
				if(Walk(Path[Leg],true)) {
					if(Leg==4 && FMath::Abs(W->FloorY-6.158)>.21) { Fail(TEXT("Parts room is not at workshop level")); return; }
					if(Leg==5 && FMath::Abs(W->FloorY-5.446)>.21) { Fail(TEXT("The rear stairs do not reach the stockroom floor")); return; }
					++Leg;
				}
				break;
			}
			Snap(TEXT("rooms-backstock-from-workshop")); NextStop(EStop::StockToShop); break; }
		case EStop::StockToShop: {
			if(ShiftStation(Shift)->WashroomDoors() & (1<<2)) {
				if(Walk({7974.34,2075.81})) NextStop(EStop::PublicDoor);
				break;
			}
			if(!AimUE(S47Three::ToUE(7973.01,6.516,2075.81))) break;
			if((!Pressed || Now-PressAt>1.5) && Shift->Prompt().Contains(TEXT("Open stockroom door")) && Use()) Pressed=true;
			Wait(TEXT("Stockroom door did not open from the rear")); break; }
		case EStop::PublicDoor: {
			const FVector2D Aisle[]={{7974.64,2075.81},{7974.64,2067.48}};
			if(Leg<UE_ARRAY_COUNT(Aisle)) { if(Walk(Aisle[Leg])) ++Leg; break; }
			if(ShiftStation(Shift)->WashroomDoors() & (1<<3)) {
				if(Walk({7971.70,2067.48})) NextStop(EStop::Hall);
				break;
			}
			if(!Walk({7974.04,2067.48})) break;
			if(!AimUE(S47Three::ToUE(7973.01,6.516,2067.48))) break;
			if((!Pressed || Now-PressAt>1.5) && Shift->Prompt().Contains(TEXT("Open restroom hall door")) && Use()) Pressed=true;
			Wait(TEXT("Could not open the interior WC hall")); break; }

		case EStop::Hall:
			if(!Walk({7971.70,2069.08},true) || !AimUE(S47Three::ToUE(7970.61,6.62,2069.08))) break;
			if(FMath::Abs(W->FloorY-5.446)>.25) { Fail(TEXT("Missed washroom corridor at sales-floor height")); return; }
			Snap(TEXT("rooms-public-hall")); NextStop(EStop::Blocked); break;
		case EStop::Blocked: {
			const FVector R=S47Three::ToThree(First->GetComponentLocation());
			// Observe the first roll across the cubicle wall from the adjacent ground.
			if(!Walk({7970.98,R.Z},true) || !FaceRoll(0)) break;
			const FVector Eye=W->EyeUE(), End=First->GetComponentLocation();
			FHitResult Hit;
			if(FVector::Distance(Eye,End)>230. || !FS47MidnightStation::VisibleSurface(M,Eye,End,Hit,true) || Hit.Distance+5.>=FVector::Distance(Eye,End)) {
				Fail(TEXT("Obstruction control did not aim through a real surface within normal pickup range")); return;
			}
			if(Shift->Prompt(&Target).Contains(TEXT("Pick up paper")) || Target==First.Get() || !ShiftStation(Shift)->HandsFreeForCarrier()) {
				Fail(TEXT("Paper was reachable through a closed wall")); return;
			}
			if (!TriedBlocked) { if(Use()) { TriedBlocked=true; PauseUntil=Now+.45; } break; }
			if(!ShiftStation(Shift)->HandsFreeForCarrier() || M->UI->Modal()) { Fail(TEXT("Through-wall Use triggered an interaction")); return; }
			UE_LOG(LogTemp,Display,TEXT("Caliche rooms: wall %s stops roll at %.0f cm of %.0f cm"),*GetNameSafe(Hit.GetComponent()),Hit.Distance,FVector::Distance(Eye,End));
			NextStop(EStop::EastDoor); break; }
		case EStop::EastDoor:
			Door(TEXT("BackDoor1"),true,EStop::EastRoom); break;
		case EStop::EastRoom:
			if(Walk({7969.80,2067.72},true)) NextStop(EStop::Lift);
			break;
		case EStop::Lift:
			if(!AtMark(TEXT("BackPaper1")) || !FaceRoll(0)) break;
			if(Shift->Prompt(&Target).StartsWith(TEXT("Pick up paper")) && Target==First.Get() && Use()) {
				NextStop(EStop::Throw); PauseUntil=Now+.5; }
			else Wait(TEXT("East roll could not be picked up")); break;
		case EStop::Throw:
			if(ShiftStation(Shift)->HandsFreeForCarrier() || !Shift->Prompt().StartsWith(TEXT("Set down paper"))) { Fail(TEXT("Paper did not enter the clerk's hands")); return; }
			if(!AimUE(S47Three::ToUE(W->Pos.X,W->FloorY+.10,W->Pos.Z+.55))) break;
			if(!Leg) { Snap(TEXT("rooms-east-holding")); ++Leg; break; }
			if(Key(EKeys::LeftMouseButton)) { ThrownFrom=First->GetComponentLocation(); NextStop(EStop::Recover); PauseUntil=Now+.85; }
			break;
		case EStop::Recover:
			if(!ShiftStation(Shift)->HandsFreeForCarrier() || FVector::Dist(ThrownFrom,First->GetComponentLocation())<35. || !Other->GetComponentLocation().Equals(OtherAt,.2)) {
				Fail(TEXT("Primary fire failed to throw just the held roll")); return;
			}
			if(!FaceRoll(0)) break;
			if(Shift->Prompt(&Target).StartsWith(TEXT("Pick up paper")) && Target==First.Get()) {
				Snap(TEXT("rooms-east-thrown")); NextStop(EStop::LiftAgain);
			} else Wait(TEXT("Thrown roll never became reachable")); break;
		case EStop::LiftAgain:
			if(!FaceRoll(0)) break;
			if(Shift->Prompt(&Target).StartsWith(TEXT("Pick up paper")) && Target==First.Get() && Use()) { NextStop(EStop::Drop); PauseUntil=Now+.3; }
			else Wait(TEXT("Could not recover the same thrown object")); break;
		case EStop::Drop:
			if(!Leg) {
				if(!Shift->Prompt().StartsWith(TEXT("Set down paper")) || ShiftStation(Shift)->HandsFreeForCarrier()) { Fail(TEXT("Recovered roll did not enter the hand")); return; }
				DroppedFrom=First->GetComponentLocation();
				if(Use()) { ++Leg; PauseUntil=Now+1.; } break;
			}
			if(!First.IsValid()) { Fail(TEXT("Recovered roll disappeared after set-down")); return; }
			if(!ShiftStation(Shift)->HandsFreeForCarrier() && Shift->Prompt().StartsWith(TEXT("Set down paper"))) {
				if(Now-PressAt>1.5 && Use()) PauseUntil=Now+1.;
				break;
			}
			{
				const FVector OnGround=First->GetComponentLocation();
				AimUE(OnGround); // The normal camera can reach the roll at our feet without centering its pivot exactly.
				if(!Shift->Prompt(&Target).StartsWith(TEXT("Pick up paper")) || Target!=First.Get()) break;
				const FVector P=S47Three::ToThree(OnGround);
				const double Floor=W->GroundAt(P.X,P.Z,W->FloorY);
				if(!ShiftStation(Shift)->HandsFreeForCarrier() || OnGround.Z>=DroppedFrom.Z-5. || FMath::Abs(P.Y-Floor-.06)>.035) {
					Fail(TEXT("Set-down roll did not fall and settle on the WC floor")); return;
				}
			}
			NextStop(EStop::LeaveEast); break;
		case EStop::LeaveEast:
			if(!Leg) { if(Walk({7969.80,2067.72},true)) ++Leg; break; }
			if(Walk({7971.65,2067.72},true)) NextStop(EStop::ShutEast);
			break;
		case EStop::ShutEast:
			Door(TEXT("BackDoor1"),false,EStop::WestDoor); break;
		case EStop::WestDoor:
			Door(TEXT("BackDoor2"),true,EStop::WestRoom); break;
		case EStop::WestRoom:
			if(Walk({7969.80,2070.57},true)) NextStop(EStop::WestRoll);
			break;
		case EStop::WestRoll:
			if(!AtMark(TEXT("BackPaper2")) || !FaceRoll(1)) break;
			if(Shift->Prompt(&Target).StartsWith(TEXT("Pick up paper")) && Target==Other.Get() && Other->GetComponentLocation().Equals(OtherAt,.2)) {
				Snap(TEXT("rooms-west-roll")); NextStop(EStop::LeaveWest);
			} else Wait(TEXT("West WC has no separately targetable roll"));
			break;
		case EStop::LeaveWest:
			if(!Leg) { if(Walk({7969.80,2070.57},true)) ++Leg; break; }
			if(Walk({7971.65,2070.57},true)) NextStop(EStop::StaffDoor);
			break;
		case EStop::StaffDoor:
			Door(TEXT("BackStaffDoor"),true,EStop::GoodsDoor); break;
		case EStop::GoodsDoor:
			if(!Leg)
			{
				if(!AtMark(TEXT("BackStockCola"))) break;
				Snap(TEXT("rooms-stockroom")); ++Leg; break;
			}
			if(Leg==1)
			{
				if(!Walk({7968.80,2076.00},true) || !AimUE(S47Three::ToUE(7965.67,7.73,2076.00))) break;
				Snap(TEXT("rooms-inside-receiving-exit")); ++Leg; break;
			}
			Door(TEXT("BackGoodsDoor"),true,EStop::GoodsExit); break;
		case EStop::GoodsExit: {
			const FVector2D Path[]={{7966.65,2076.0},{7963.42,2076.0}};
			if(Leg<UE_ARRAY_COUNT(Path)) { if(Walk(Path[Leg])) ++Leg; break; }
			if(!AimUE(S47Three::ToUE(7965.67,6.516,2076.0))) break;
			Snap(TEXT("rooms-goods-exit")); NextStop(EStop::Outside); break; }
		case EStop::Outside: {
			// Return through receiving and the new interior door with no outdoor detour.
			const FVector2D Path[]={{7966.65,2076.0},{7972.17,2075.81},{7974.34,2075.81}};
			if(Walk(Path[Leg],true) && ++Leg==UE_ARRAY_COUNT(Path)) NextStop(EStop::Home);
			break; }
		case EStop::Front: NextStop(EStop::Home); break;
		case EStop::Home:
			if(AtMark(TEXT("Merchandise")) && ShiftStation(Shift)->AtCounter()) NextStop(EStop::Bag);
			break;
		case EStop::Bag: {
			const TCHAR* Marks[]={TEXT("Merchandise"),TEXT("Merchandise2"),TEXT("Merchandise3")};
			if(Pressed) {
				if(ShiftCounter(Shift)->BaggedCount()!=FirstBag+1) { Wait(TEXT("Belt item not bagged")); break; }
				if(++Slot>=ShiftCounter(Shift)->BasketSize()) { Total=ShiftCounter(Shift)->Subtotal(); NextStop(EStop::Pay); break; }
				Pressed=false;
			}
			if(!AtMark(Marks[Slot])) break;
			if(Shift->Prompt().StartsWith(TEXT("Scan and bag")) && Use()) { FirstBag=ShiftCounter(Shift)->BaggedCount(); Pressed=true; PauseUntil=Now+.3; }
			else Wait(TEXT("Could not scan physical belt item"));
			break; }
		case EStop::Pay:
			if(!AtMark(TEXT("CashRegister"))) break;
			if(Shift->Prompt().StartsWith(TEXT("Ring up sale")) && Use()) { NextStop(EStop::Receipt); PauseUntil=Now+.4; }
			else Wait(TEXT("No payment at actual till")); break;
		case EStop::Receipt:
			if(ShiftStation(Shift)->Rounds()!=OpeningRounds || ShiftStation(Shift)->TokenBalance()!=OpeningTokens || ShiftStation(Shift)->HasSidearm()!=HadSidearm ||
				Total<=0 || ShiftCounter(Shift)->Completed()!=1 || ShiftCounter(Shift)->SalesCents()!=Total || !ShiftStation(Shift)->HandsFreeForCarrier() ||
				M->Flow->Saves.Active()!=PriorActive || M->Flow->Saves.List().Num()!=PriorCases) {
				Fail(TEXT("Return sale, free hand or isolated case selection did not balance")); return;
			}
			Snap(TEXT("rooms-return-sale"));
			if(++Leg==1) break;
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight PASS: walked from till through workshop, parts room, internal stairs, two WC doors and independent receiving exit; solid wall blocked use; same roll thrown, recovered and dropped; other roll kept; one till receipt %d cents"),Total);
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); break;
		}
		return;
	}
	if(Pests && Entered && M->Midnight && ShiftPests(M->Midnight)->WalkProbe(ShortSweep,Dt,ShiftNetTill(M->Midnight)))
	{
		LastProgress=Now;
		return;
	}
	if (AisleVisitor && Entered && M->Midnight && ShiftCounter(M->Midnight)->Completed()==3 && ShiftStage(M->Midnight)==ETestStage::Serving)
	{
		ShiftStation(M->Midnight)->ProbeAisleVisitor(LetPass,Dt,ShiftNetTill(M->Midnight));
		if (!ShiftStation(M->Midnight)->EventsReport().Contains(TEXT("Door check:"))) return;
	}
	const bool WalkingStock=(StockCount || OrderFunds || OrderDelivery) && (!StockTripDone || (OrderCarry && CarryStep==8));
	if ((WalkingStock || (YardRound && YardStep<8)) && Entered && M->Midnight && ShiftStage(M->Midnight)==ETestStage::Serving &&
		(!EarnForOrder || (ShiftBuyingCash(M->Midnight)>=ShiftGroceryPrice(M->Midnight) && ShiftCounter(M->Midnight)->Completed()>0)))
	{
		auto S=M->Midnight;
		if (!ShiftStation(S)->AtCounter()) return;
		auto* W=M->Player.Get();
		const FVector2D Here(W->Pos.X,W->Pos.Z);
		enum class EStockStop { PublicDoor, OrderPC, OrdersPage, OrderQuote, FundsDone, Litter, Bin, Spill, TillWait, ToGate, Gate, Groceries, DeliverRow, ViewPartial, ViewBattery, BackBin, PickPaid, WrongRow, ShopShelf, ReopenCase, VerifyOrder, StaffDoor, ReceivingDoor, Slip, Lift, DropCrate, RepickCrate, Receive, Open, Under, Correct, Pick, Return, Reopen, Repick, Retrace, Wrong, Shelf, Counter };
		static EStockStop Stop=(OrderFunds || OrderDelivery) ? EStockStop::OrderPC : EStockStop::PublicDoor;
		static int32 ParcelRow=0, BeforeCash=0, ShelfBefore=0;
		static TWeakObjectPtr<UStaticMeshComponent> SameCrate;
		static bool LowVerified=false, WrongParcel=false, WrongShelf=false, ReceivingClosed=false;
		static int32 Leg=0, FeeBefore=0;
		static TArray<FVector2D> Nodes;
		static FVector2D Planned, LastHere=Here;
		static double Changed=Now, Wait=0., InputAt=0.;
		static bool RetryWalkStarted=false;
		if(OrderCarry && CarryStep==8 && !RetryWalkStarted)
		{
			Stop=EStockStop::StaffDoor; Changed=LastProgress=Now; Wait=0.; LastHere=Here; Nodes.Reset(); Planned={}; RetryWalkStarted=true;
		}
		if (EarnForOrder) { Changed=LastProgress=Now; EarnForOrder=false; LastHere=Here; }
		if (Now<Wait) return;
		auto Halt=[&]{ W->TestMove.Reset(); W->bTestRun=false; };
		auto Advance=[&](EStockStop To) { Halt(); Stop=To; Leg=0; Nodes.Reset(); Planned={}; Changed=LastProgress=Now; Wait=Now+.12; };
		if (FVector2D::Distance(Here,LastHere)>.08) { LastHere=Here; Changed=LastProgress=Now; }
		if(Now-Changed>14.) { Halt(); Fail(FString::Printf(TEXT("Stock trip blocked at %d.%d, %.2f/%.2f; focus %s"),int32(Stop),Leg,Here.X,Here.Y,*S->Prompt())); return; }
		auto Walk=[&](const FVector2D& Goal,bool Plan=false) {
			if (FVector2D::Distance(Here,Goal)<.07) { Halt(); Nodes.Reset(); return true; }
			if (!Goal.Equals(Planned,.02)) { Planned=Goal; Nodes.Reset(); }
			if (Plan && Nodes.IsEmpty())
			{
				TArray<FS47Rect> Walls;
				for(const auto& B:M->Web->Colliders())
					if(B.bEnabled && B.MaxX>7957. && B.MinX<8002. && B.MaxZ>2050. && B.MinZ<2101.) Walls.Add(B);
				const auto& Seeds=ServiceWaypoints();
				Nodes=FS47ThreatNavigation::FindPath(Here,Goal,Seeds,Walls,W->Radius+.002,[&](const FVector2D& A,const FVector2D& B) {
					const int N=FMath::Max(1,FMath::CeilToInt(FVector2D::Distance(A,B)/.18));
					for(int I=0;I<=N;++I) {const auto P=FMath::Lerp(A,B,double(I)/N); if(!W->Walkable(P.X,P.Y)) return false;}
					return true;
				});
				if(Nodes.IsEmpty()) { Halt(); return false; }
			}
			while(Nodes.Num()>1 && FVector2D::Distance(Here,Nodes[0])<.07) Nodes.RemoveAt(0,1,EAllowShrinking::No);
			const FVector2D D=(Nodes.IsEmpty()?Goal:Nodes[0])-Here;
			W->Yaw=FMath::Atan2(-D.X,-D.Y); W->Pitch=-.08; W->bTestRun=false;
			W->TestMove=FVector2D(0.,-FMath::Clamp(D.Size()/(FMath::Max(Dt,.012)*W->Speed),.1,1.));
			return false;
		};
		auto At=[&](FName Name) {
			FVector Stand,Aim;
			if(!FS47MidnightStation::Anchor(Name,Stand,Aim)) { Fail(TEXT("Missing stock fixture ")+Name.ToString()); return false; }
			if(!Walk({Stand.X,Stand.Z},true)) return false;
			if(Name==TEXT("DeliverySlip")) Aim.Y=W->GroundAt(Aim.X,Aim.Z,Stand.Y)+.54;
			if(Name.ToString().StartsWith(TEXT("Order"))) Aim.Y=W->GroundAt(Aim.X,Aim.Z,Stand.Y)+.065;
			if(Name==TEXT("Spill")) Aim.Y=W->GroundAt(Aim.X,Aim.Z,Stand.Y)+.04;
			const FVector D=Aim-FVector(Here.X,W->FloorY+W->Eye,Here.Y);
			W->Yaw=FMath::Atan2(-D.X,-D.Z); W->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
			return FVector::DotProduct((S47Three::ToUE(Aim)-W->EyeUE()).GetSafeNormal(),W->ForwardUE())>.9995;
		};
		auto Touch=[&](const TCHAR* Expected) {
			if(Now-InputAt<S47Keys::UseDebounce()+.06 || !W->OnUse || !S->Prompt().Contains(Expected)) return false;
			InputAt=Now; W->OnUse(TEXT("midnight:station")); return true;
		};
		auto ClickStock=[&](const TCHAR* Label) { return FS47CaseFieldTest::ClickVisibleButton(M,Label); };
		auto Snap=[&](const TCHAR* Name) {
			if(ShotDir.StartsWith(TEXT("/tmp/")) || ShotDir.StartsWith(FPlatformProcess::UserDir()))
				FScreenshotRequest::RequestScreenshot(ShotDir/(FString(Name)+TEXT(".png")),true,false);
			Wait=Now+.4;
		};
		if(OrderCarry && CarryStep==8)
		{
			// Night 6 retry starts a fresh shift with backroom doors shut again; open the stockroom and receiving doors as on night 5 before walking out to the apron.
			if(!(ShiftStation(S)->WashroomDoors() & (1<<2)))
			{
				Stop=EStockStop::StaffDoor;
				if(At(TEXT("BackStaffDoor")) && Touch(TEXT("Open stockroom door")))
				{
					Halt(); Nodes.Reset(); Planned={}; Changed=LastProgress=Now; Wait=Now+.12;
				}
				return;
			}
			if(!(ShiftStation(S)->WashroomDoors() & (1<<4)))
			{
				Stop=EStockStop::ReceivingDoor;
				if(At(TEXT("BackGoodsDoor")) && Touch(TEXT("Open receiving door")))
				{
					Halt(); Nodes.Reset(); Planned={}; Changed=LastProgress=Now; Wait=Now+.12;
				}
				return;
			}
			Stop=EStockStop::Gate;
			// Walk back out from the till using the same walkable route as the original delivery.
			if(!At(TEXT("OrderCrackers"))) return;
			FVector Stand,Aim;
			FS47MidnightStation::Anchor(TEXT("OrderCrackers"),Stand,Aim);
			Aim.Z+=.195;
			Aim.Y=W->GroundAt(Aim.X,Aim.Z,Stand.Y)+.065;
			const FVector D=Aim-FVector(Here.X,W->FloorY+W->Eye,Here.Y);
			W->Yaw=FMath::Atan2(-D.X,-D.Z); W->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
			Halt(); ++CarryStep; Next=Now+.45; return;
		}
		if(YardRound)
		{
			static FVector2D Previous=Here;
			YardMetres+=FVector2D::Distance(Here,Previous); Previous=Here;
			auto YardAim=[&](int32 Action) {
				FVector Stand,Aim;
				if(!ShiftStation(S)->YardMarkForTest(Action,Stand,Aim)) { Fail(TEXT("Missing refuse hopper at the service yard")); return false; }
				if(!Walk({Stand.X,Stand.Z},true)) return false;
				const FVector D=Aim-FVector(Here.X,W->FloorY+W->Eye,Here.Y);
				W->Yaw=FMath::Atan2(-D.X,-D.Z); W->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
				return (S47Three::ToUE(Aim)-W->EyeUE()).GetSafeNormal().Dot(W->ForwardUE())>.9995;
			};
			switch(YardStep)
			{
			case 0:
				if(!At(TEXT("NoticeBoard")) || !Touch(TEXT("Read shift notices"))) break;
				if(!M->UI->Modal() || !ShiftStation(S)->NoticeText().Contains(TEXT("blue refuse hopper"))) { Fail(TEXT("No playable dispatch to the yard")); return; }
				YardWallet=ShiftStation(S)->TokenBalance(); YardTill=ShiftNetTill(S); YardTicket=ShiftCounter(S)->Completed(); YardName=ShiftCounter(S)->CustomerName();
				M->UI->Close(); ++YardStep; break;
			case 1:
				if(!YardAim(1) || !S->Prompt().Contains(TEXT("Lift the rattling"))) break;
				Snap(TEXT("yard-bin-closed")); ++YardStep; break;
			case 2:
				if(YardAim(1) && Touch(TEXT("Lift the rattling"))) ++YardStep;
				break;
			case 3:
				if(ShiftStation(S)->YardBinView().Lid<95. || !YardAim(2)) break;
				if(!ShiftStation(S)->YardBinView().Figure || !S->Prompt().Contains(TEXT("Ask who"))) { Fail(TEXT("Lid opened without the visible, approachable occupant")); return; }
				Snap(TEXT("yard-bin-occupant")); ++YardStep; break;
			case 4:
				if(!YardAim(2) || !Touch(TEXT("Ask who"))) break;
				if(!ShiftStation(S)->EventsReport().Contains(TEXT("Occupant answered")) || ShiftStation(S)->TokenBalance()!=YardWallet)
				{ Fail(TEXT("Conversation unexpectedly paid or did not reach the report")); return; }
				++YardStep; break;
			case 5:
				if(!YardAim(3) || !Touch(TEXT("Pick up the brass"))) break;
				if(ShiftStation(S)->TokenBalance()!=YardWallet+1 || ShiftNetTill(S)!=YardTill || !ShiftStation(S)->YardBinView().Taken)
				{ Fail(TEXT("Physical yard token did not credit exactly one club token and zero till cash")); return; }
				Snap(TEXT("yard-bin-token")); ++YardStep; break;
			case 6:
				if(!YardAim(3) || Now-InputAt<S47Keys::UseDebounce()+.08) break;
				W->OnUse(TEXT("midnight:station"));
				if(ShiftStation(S)->TokenBalance()!=YardWallet+1 || ShiftStation(S)->YardActionAt(W->EyeUE(),W->ForwardUE()) ||
					ShiftCounter(S)->Completed()!=YardTicket || ShiftCounter(S)->CustomerName()!=YardName)
				{ Fail(TEXT("Repeated yard pickup duplicated the prize or displaced the waiting customer")); return; }
				++YardStep; break;
			case 7:
				if (!At(TEXT("Counter"))) break;
				if(YardMetres<22. || ShiftStation(S)->YardBinView().Figure) { Fail(TEXT("Yard round did not return on foot after the visitor left")); return; }
				Halt(); ++YardStep; LastMark=NAME_None; LastProgress=Now; break;
			}
			return;
		}
		const TCHAR* Parcels[]={TEXT("OrderCola"),TEXT("OrderCrackers"),TEXT("OrderBatteries")};
		const TCHAR* Bins[]={TEXT("BackStockCola"),TEXT("BackStockCrackers"),TEXT("BackStockBatteries")};
		const TCHAR* Shelves[]={TEXT("ShelfCola"),TEXT("ShelfCrackers"),TEXT("ShelfBatteries")};
		switch(Stop)
		{
		case EStockStop::OrderPC:
			if(At(TEXT("Terminal")) && Touch(TEXT("Use county records terminal"))) Advance(EStockStop::OrdersPage);
			break;
		case EStockStop::OrdersPage:
			if(ClickStock(TEXT("Station orders and shop condition"))) Advance(EStockStop::OrderQuote);
			break;
		case EStockStop::OrderQuote:
			if(!LowVerified)
			{
				if(ShiftBuyingCash(S)!=300 || ShiftBuyingCash(S)>=ShiftGroceryPrice(S) || ClickStock(TEXT("Buy three cases / 45 units")) ||
				   ShiftStation(S)->GroceryOrderCost() || !ShiftStation(S)->GroceryOrderSlip().IsEmpty())
				{ Fail(TEXT("Insufficient funds charged the shop or dispatched a delivery")); return; }
				LowVerified=true; Advance(EStockStop::FundsDone); Snap(TEXT("order-no-funds")); break;
			}
			BeforeCash=ShiftBuyingCash(S);
			if(ShiftCounter(S)->SalesCents()<=0 || BeforeCash<ShiftGroceryPrice(S) || !ClickStock(TEXT("Buy three cases / 45 units")) ||
			   ShiftStation(S)->GroceryOrderCost()!=ShiftGroceryPrice(S) || ShiftBuyingCash(S)!=BeforeCash-ShiftGroceryPrice(S) ||
			   !ShiftStation(S)->GroceryOrderSlip().Contains(TEXT("Truck dispatched")) || ClickStock(TEXT("Buy three cases / 45 units")))
			{ Fail(TEXT("Paid invoice and one posted debit did not agree")); return; }
			Advance(EStockStop::ToGate); Snap(TEXT("order-terminal")); break;
		case EStockStop::FundsDone:
			if(OrderFunds)
			{
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight order funds PASS: opening $3 below quote %d cents, no debit, receipt or purchased boxes"),ShiftGroceryPrice(S));
				Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); return;
			}
			M->UI->Close(); Advance(EStockStop::PublicDoor); break;
		case EStockStop::Litter:
			if (ShiftStation(S)->ExtraDutyCents()!=FeeBefore+150 || ShiftStation(S)->BinVisibleForTest(0)!=4) { Fail(TEXT("Prepaid delivery must still add one pack and its own fee")); return; }
			if(At(TEXT("Litter")) && Touch(TEXT("cups"))) Advance(EStockStop::Bin);
			break;
		case EStockStop::Bin:
			if(At(TEXT("Bin")) && Touch(TEXT("bin"))) Advance(EStockStop::Spill); break;
		case EStockStop::Spill:
			if(ShiftStation(S)->WorkDone()>=2) { Advance(EStockStop::TillWait); break; }
			if(At(TEXT("Spill"))) Touch(TEXT("oil")); break;
		case EStockStop::TillWait:
			if (!ReceivingClosed)
			{
				if(!At(TEXT("BackGoodsDoor"))) break;
				if(ShiftStation(S)->WashroomDoors() & (1<<4)) { Touch(TEXT("Close receiving door")); break; }
				ReceivingClosed=true;
			}
			if(At(TEXT("Counter"))) { Advance(EStockStop::OrderPC); EarnForOrder=true; LastMark=NAME_None; }
			break;
		case EStockStop::ToGate:
			if(M->UI->Modal()) M->UI->Close();
			if(!At(TEXT("BackGoodsDoor"))) break;
			if(!ShiftStation(S)->GroceryOrderSlip().Contains(TEXT("Awaiting open receiving door"))) break;
			if(ShiftStation(S)->GroceryBoxesForTest()!=0 || !Touch(TEXT("Open receiving door"))) break;
			Advance(EStockStop::Gate); Wait=Now+2.6; break;
		case EStockStop::Gate:
			if(!At(Parcels[1])) break;
			if(ShiftStation(S)->GroceryBoxesForTest()!=3 || !ShiftStation(S)->GroceryContentsForTest(7) || !ShiftStation(S)->GroceryOrderSlip().Contains(TEXT("At west receiving")))
			{ Fail(TEXT("Open receiving door must unload exactly three independently visible cartons")); return; }
			Advance(EStockStop::Groceries); Snap(TEXT("order-three-boxes")); break;
		case EStockStop::Groceries:
			if(!At(Parcels[ParcelRow]) || !Touch(TEXT("Lift paid"))) break;
			if(!ShiftStation(S)->GroceryContentsForTest(7,ParcelRow))
			{ Fail(TEXT("Paid pack lost its print, tray or camera attachment when lifted")); return; }
			Advance(EStockStop::DeliverRow);
			if(ParcelRow==1)
			{
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight order held: Chile crackers on a single labelled tray attached to the camera"));
				Snap(TEXT("order-carrying-crackers"));
			}
			break;
		case EStockStop::DeliverRow:
			if(!WrongParcel)
			{
				if(!At(Bins[1]) || !Touch(TEXT("Receive purchased"))) break;
				if(ShiftStation(S)->BinVisibleForTest(1)!=4 || !ShiftStation(S)->GroceryOrderSlip().Contains(TEXT("Cola: in hand")))
				{ Fail(TEXT("Wrong bin consumed a paid carton")); return; }
				WrongParcel=true; break;
			}
			if(!At(Bins[ParcelRow]) || !Touch(TEXT("Receive purchased"))) break;
			if(ShiftStation(S)->BinVisibleForTest(ParcelRow)!=5)
			{ Fail(TEXT("Matching bin did not gain exactly one paid pack")); return; }
			if(ShiftStation(S)->ClosingStock().CaseLeft[ParcelRow]!=14) { Fail(TEXT("One free bin slot must leave 14 units in the same case")); return; }
			if(Wholesale && ParcelRow==0) Advance(EStockStop::ViewPartial);
			else if(ParcelRow==2) Advance(EStockStop::ViewBattery);
			else Advance(EStockStop::BackBin);
			break;
		case EStockStop::ViewBattery:
			if(!At(TEXT("ParkedBatteries")) || !S->Prompt().Contains(TEXT("Unpack 0 of 14 AA batteries"))) break;
			if(ShiftStation(S)->PrepaidCaseClearanceForTest()<10.) { Fail(TEXT("Parked battery case/rendered label overlaps prepaid driver's case")); return; }
			Advance(EStockStop::BackBin); Snap(TEXT("wholesale-aa-clearance")); break;
		case EStockStop::ViewPartial:
			if (!At(TEXT("ParkedCola")) || !S->Prompt().Contains(TEXT("Unpack 0 of 14"))) break;
			if (!Touch(TEXT("Unpack 0 of 14"))) break;
			if (ShiftStation(S)->ClosingStock().CaseLeft[0]!=14) { Fail(TEXT("Full-bin repeat changed remaining units")); return; }
			Advance(EStockStop::BackBin); Snap(TEXT("wholesale-partial")); break;
		case EStockStop::BackBin:
			if (At(Bins[ParcelRow]) && Touch(TEXT("Count "))) Advance(EStockStop::PickPaid); break;
		case EStockStop::PickPaid:
			if(!ClickStock(TEXT("Count 5")) || !ClickStock(TEXT("Pick one pack for the shop"))) break;
			if(!ShiftStation(S)->CarryingStockForTest(ParcelRow) || ShiftStation(S)->BinVisibleForTest(ParcelRow)!=4)
			{ Fail(TEXT("Counted paid pack failed to leave the physical bin")); return; }
			ShelfBefore=ShiftStation(S)->ShelfVisibleForTest(ParcelRow);
			Advance(WrongShelf?EStockStop::ShopShelf:EStockStop::WrongRow); break;
		case EStockStop::WrongRow:
			if(!At(Shelves[1]) || !Touch(TEXT("with carried"))) break;
			if(!ShiftStation(S)->CarryingStockForTest(ParcelRow)) { Fail(TEXT("Incorrect facing consumed a paid pack")); return; }
			WrongShelf=true; Advance(EStockStop::ShopShelf); break;
		case EStockStop::ShopShelf:
			if(!At(Shelves[ParcelRow]) || !Touch(TEXT("with carried"))) break;
			if (ShiftStation(S)->CarryingStockForTest(ParcelRow) || ShiftStation(S)->ShelfVisibleForTest(ParcelRow)!=ShelfBefore+1)
			{ Fail(TEXT("Physical display did not receive the purchased grocery pack")); return; }
			if (OrderCarry) Advance(EStockStop::Counter);
			else if (++ParcelRow<3) Advance(EStockStop::Groceries);
			else { Advance(EStockStop::ReopenCase); Snap(TEXT("order-shelved")); }
			break;
		case EStockStop::ReopenCase:
			if(!At(TEXT("ParkedCola")) || !Touch(TEXT("Unpack 1 of 14"))) break;
			if(ShiftStation(S)->BinVisibleForTest(0)!=5 || ShiftStation(S)->ClosingStock().CaseLeft[0]!=13 ||
				!ShiftStation(S)->GroceryContentsForTest(7)) { Fail(TEXT("Reopening the parked case did not transfer exactly one unit")); return; }
			Advance(EStockStop::VerifyOrder); Snap(TEXT("order-reopen-case")); break;
		case EStockStop::VerifyOrder:
			if (ShiftStation(S)->PrepaidCaseClearanceForTest()<10.) { Fail(TEXT("Parked battery case or label overlaps the prepaid crate")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight receiving rack: prepaid and battery cases simultaneously present, %.1f cm clear"),ShiftStation(S)->PrepaidCaseClearanceForTest());
			if(ShiftStation(S)->GroceryBoxesForTest()!=3 || ShiftStation(S)->ClosingStock().CaseLeft!=std::array<int,3>{13,14,14} || ShiftStation(S)->ClosingStock().ParkedMask!=7 || ShiftBuyingCash(S)!=ShiftOpeningFloat(S)+ShiftNetTill(S)-ShiftGroceryPrice(S) ||
			   ShiftStation(S)->ExtraDutyCents()!=FeeBefore+150 || !ShiftStation(S)->GroceryOrderSlip().Contains(TEXT("41 units, shelf value $52.41")) ||
			   !ShiftStation(S)->StockCountReport().Contains(TEXT("Packs shelved by hand: 3.")) || !ShiftStation(S)->RetailVisibleForTest())
			{ Fail(TEXT("Invoice, stock, prepaid handling and cash must reconcile")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight order delivery PASS: from $3 opening, earned funds %d, single debit %d, 45 invoiced, three units shelved, one more received from the parked case, 13/14/14 outstanding; prepaid fee %d"),BeforeCash,ShiftGroceryPrice(S),ShiftStation(S)->ExtraDutyCents()-FeeBefore);
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); return;

		case EStockStop::PublicDoor: Advance(EStockStop::StaffDoor); break;
		case EStockStop::StaffDoor:
			if(!At(TEXT("BackStaffDoor"))) break;
			if(ShiftStation(S)->WashroomDoors() & (1<<2)) Advance(EStockStop::ReceivingDoor);
			else Touch(TEXT("Open stockroom door"));
			break;
		case EStockStop::ReceivingDoor:
			if(!At(TEXT("BackGoodsDoor"))) break;
			if(ShiftStation(S)->WashroomDoors() & (1<<4)) { FeeBefore=ShiftStation(S)->ExtraDutyCents(); Advance(EStockStop::Slip); }
			else Touch(TEXT("Open receiving door"));
			break;
		case EStockStop::Slip:
			if(At(TEXT("DeliverySlip")) && Touch(TEXT("Sign the prepaid"))) Advance(EStockStop::Lift);
			break;
		case EStockStop::Lift:
			if(At(TEXT("DeliverySlip")) && Touch(TEXT("Lift signed")))
			{
				if (!StockCount) { Advance(EStockStop::Receive); break; }
				SameCrate=ShiftStation(S)->SupplyCrateForTest();
				if (!SameCrate.IsValid() || !SameCrate->GetAttachParent())
				{ Fail(TEXT("The signed crate was never attached to the player")); return; }
				Advance(EStockStop::DropCrate);
			}
			break;
		case EStockStop::DropCrate:
		{
			if (!Walk({7963.42,2076.00},true)) break;
			W->Yaw=UE_PI/2.; W->Pitch=-.9;
			if (W->ForwardUE().X>-.55 || !Touch(TEXT("Set the box down"))) break;
			if (!SameCrate.IsValid() || SameCrate->GetAttachParent() || !SameCrate->IsVisible() ||
				ShiftStation(S)->ExtraDutyCents()!=FeeBefore || ShiftStation(S)->BinVisibleForTest(0)!=3)
			{ Fail(TEXT("Putting the signed crate down lost the box or mutated the delivery ledger")); return; }
			Advance(EStockStop::RepickCrate);
			Snap(TEXT("stock-crate-set-down"));
			break;
		}
		case EStockStop::RepickCrate:
		{
			if (!SameCrate.IsValid()) { Fail(TEXT("The dropped crate disappeared")); return; }
			const FVector Delta=SameCrate->Bounds.Origin-W->EyeUE();
			W->Yaw=FMath::Atan2(-Delta.X,-Delta.Y);
			W->Pitch=FMath::Atan2(Delta.Z,FVector2D(Delta.X,Delta.Y).Size());
			if (!Touch(TEXT("Lift signed"))) break;
			if (SameCrate.Get()!=ShiftStation(S)->SupplyCrateForTest() || !SameCrate->GetAttachParent() ||
				ShiftStation(S)->ExtraDutyCents()!=FeeBefore || ShiftStation(S)->BinVisibleForTest(0)!=3)
			{ Fail(TEXT("Picking the crate back up replaced the box or mutated the delivery ledger")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight verified: signed supply crate set down and picked up again without posting delivery or changing stock"));
			Advance(EStockStop::Receive);
			break;
		}
		case EStockStop::Receive:
			if(!At(TEXT("BackStockCola"))) break;
			if(FMath::Abs(W->FloorY-5.446)>.20 || ShiftStation(S)->BinVisibleForTest(0)!=3) { Fail(TEXT("Wrong backroom floor or opening pack display")); return; }
			if(Touch(TEXT("Receive signed crate into backstock"))) Advance(OrderDelivery?EStockStop::Litter:EStockStop::Open);
			break;
		case EStockStop::Open:
			if(ShiftStation(S)->ExtraDutyCents()!=FeeBefore+150 || ShiftStation(S)->BinVisibleForTest(0)!=4) { Fail(TEXT("Receiving did not place the fourth visible pack and pay one handling fee")); return; }
			if(At(TEXT("BackStockCola")) && Touch(TEXT("Count Cola bin"))) { Advance(EStockStop::Under); Snap(TEXT("stock-four-packs")); }
			break;
		case EStockStop::Under:
			if(!ClickStock(TEXT("Count 3"))) break;
			if(!ShiftStation(S)->StockCountReport().Contains(TEXT("recount outstanding")) || ShiftStation(S)->CanLiftStock(0) || ClickStock(TEXT("Pick one pack for the shop"))) { Fail(TEXT("A false count left picking enabled")); return; }
			if (ShiftStation(S)->WorkHint() != TEXT("Backroom: recount the Cola bin.")) { Fail(TEXT("The outstanding cola recount was hidden behind routine shelf work")); return; }
			Advance(EStockStop::Correct); break;
		case EStockStop::Correct:
			if(ClickStock(TEXT("Count 4")) && ShiftStation(S)->StockCountReport().Contains(TEXT("Corrected discrepancies: 1."))) Advance(EStockStop::Pick);
			break;
		case EStockStop::Pick:
			if(ClickStock(TEXT("Pick one pack for the shop"))) Advance(EStockStop::Return);
			break;
		case EStockStop::Return:
			if(ShiftStation(S)->BinVisibleForTest(0)!=3 || !ShiftStation(S)->CarryingStockForTest(0)) { Fail(TEXT("Picked pack absent from hands, or still present in backroom bin")); return; }
			if(At(TEXT("BackStockCola")) && Touch(TEXT("Return pack to Cola bin"))) Advance(EStockStop::Reopen);
			break;
		case EStockStop::Reopen:
			if(ShiftStation(S)->BinVisibleForTest(0)!=4 || ShiftStation(S)->CarryingStockForTest(0)) { Fail(TEXT("Returning pack did not restore the physical bin")); return; }
			if(At(TEXT("BackStockCola")) && Touch(TEXT("Count Cola bin"))) Advance(EStockStop::Repick);
			break;
		case EStockStop::Repick:
			if(ClickStock(TEXT("Pick one pack for the shop"))) { Advance(EStockStop::Retrace); Snap(TEXT("stock-carried")); }
			break;
		case EStockStop::Retrace:
			if(!ShiftStation(S)->CarryingStockForTest(0)) { Fail(TEXT("Carried grocery lost in passage")); return; }
			if(At(TEXT("ShelfCrackers"))) Advance(EStockStop::Wrong);
			break;
		case EStockStop::Wrong:
			if(At(TEXT("ShelfCrackers")) && Touch(TEXT("Stock Chile crackers shelf with carried Cola"))) Advance(EStockStop::Shelf);
			break;
		case EStockStop::Shelf:
			if(!ShiftStation(S)->CarryingStockForTest(0)) { Fail(TEXT("Wrong facing accepted the cola")); return; }
			if(At(TEXT("ShelfCola")) && Touch(TEXT("Stock Cola shelf with carried Cola"))) { Advance(EStockStop::Counter); Snap(TEXT("stock-shop-facing")); }
			break;
		case EStockStop::Counter:
			if(!ShiftStation(S)->RetailVisibleForTest() || !ShiftStation(S)->StockCountReport().Contains(TEXT("Packs shelved by hand: 1."))) { Fail(TEXT("Front shelf and pick sheet disagree")); return; }
			if(At(TEXT("Counter"))) { Halt(); StockTripDone=true; LastProgress=Now; LastMark=NAME_None; }
			break;
		}
		return;
	}

	// s47.caliche.CloserLook (8 Dec), night 1, seed 47: at the first free moment on the floor the lens comes in while the key is held,
	// returns exactly to the settings' field on release, and does nothing with the switch at 0. The shift waits meanwhile.
	static const bool CloserLookProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightCloserLookTest"));
	if(CloserLookProof && Entered && M->Midnight && M->Player && !M->UI->Modal()
		&& (ShiftStage(M->Midnight)==ETestStage::Serving || ShiftStage(M->Midnight)==ETestStage::BetweenVisits))
	{
		static int32 LensStep=0;
		static double LensAt=0.;
		static float Narrowed=0.f;
		const float Base=M->Flow->BaseFov;
		static IConsoleVariable* const Lens=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.caliche.CloserLook"));
		if(!Lens) { Fail(TEXT("s47.caliche.CloserLook is not registered")); return; }
		if(LensStep<4)
		{
			LastProgress=Now;
			if(LensStep==0) { Lens->Set(1); S47MidnightCloserLook::bHeldForTest=true; LensAt=Now; LensStep=1; return; }
			if(Now-LensAt<.8) return;
			if(LensStep==1)
			{
				Narrowed=M->Player->Fov;
				if(M->ZoomK<S47MidnightCloserLook::ReadK || Narrowed>Base*.6f || M->Player->LookFine>.7)
				{ Fail(FString::Printf(TEXT("Closer look held: zoom %.2f, field %.1f of %.1f, aim %.2f"),M->ZoomK,Narrowed,Base,M->Player->LookFine)); return; }
				if(ShotDir.StartsWith(TEXT("/tmp/"))) FScreenshotRequest::RequestScreenshot(ShotDir/TEXT("closer-look-held.png"),true,false);
				S47MidnightCloserLook::bHeldForTest=false; LensAt=Now; LensStep=2; return;
			}
			if(LensStep==2)
			{
				if(M->ZoomK!=0. || M->Player->Fov!=Base || M->Player->LookFine!=1.)
				{ Fail(FString::Printf(TEXT("Closer look released: zoom %.3f, field %.2f of %.1f"),M->ZoomK,M->Player->Fov,Base)); return; }
				Lens->Set(0); S47MidnightCloserLook::bHeldForTest=true; LensAt=Now; LensStep=3; return;
			}
			S47MidnightCloserLook::bHeldForTest=false; Lens->Set(1);
			if(M->ZoomK!=0. || M->Player->Fov!=Base) { Fail(TEXT("Closer look moved the lens with the switch at 0")); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight closer look PASS: field %.1f to %.1f while held, back to %.1f on release, no zoom with the switch at 0"),Base,Narrowed,Base);
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0); return;
		}
	}
	// PLAY-1208: the easy-use route runs every frame once the shift serves (customers keep coming; the probe holds the clerk).
	if(EasyUseProof && Entered && M->Midnight && ShiftStation(M->Midnight) && (ShiftStage(M->Midnight)==ETestStage::Serving || ShiftStage(M->Midnight)==ETestStage::BetweenVisits))
	{
		LastProgress=Now;
		if(M->UI->Modal()) M->UI->Close();
		ShiftStation(M->Midnight)->ProbeEasyUseForTest(Dt);
		return;
	}
	// PLAY-1208 (island-walk): with real moves (AS47Walker::MoveBy, the walk's own collision), east across the island at z 2055
	// between the pumps, the floor on top the curb's; then into pump 1 from the west, held off by its block; then the night stopped.
	if(IslandProof && Entered && M->Midnight && ShiftStation(M->Midnight) && (ShiftStage(M->Midnight)==ETestStage::Serving || ShiftStage(M->Midnight)==ETestStage::BetweenVisits))
	{
		LastProgress=Now;
		if(M->UI->Modal()) M->UI->Close();
		static int32 IslandStep=0, IslandMoves=0, OnTop=0;
		static double TopWorst=0.;
		auto* P=M->Player.Get();
		const auto Curb=[](double Z)
		{
			const FVector2D* Points=nullptr; const int32 N=S47MidnightIsland::Curb(Points);
			for(int32 I=0;I+1<N;++I) if(Z>=Points[I].X && Z<=Points[I+1].X) return FMath::Lerp(Points[I].Y,Points[I+1].Y,(Z-Points[I].X)/(Points[I+1].X-Points[I].X));
			return Points[0].Y;
		};
		// on a hold: every enabled walk box within the walker's reach of the next step, and whether the step is in a zone
		const auto HeldBy=[&]()
		{
			const double R=P->Radius;
			for(const FS47Rect& C:M->Web->Colliders())
				if(C.bEnabled && P->Pos.Z>C.MinZ-R && P->Pos.Z<C.MaxZ+R && P->Pos.X>C.MinX-R-.1 && P->Pos.X<C.MaxX+R+.1)
					UE_LOG(LogTemp,Display,TEXT("S47 Midnight island: held by walk box '%s' x %.3f..%.3f z %.3f..%.3f (feet %.2f..%.2f)"),*C.Id,C.MinX,C.MaxX,C.MinZ,C.MaxZ,C.MinY,C.MaxY);
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight island: walkable ahead east %d west %d, floor %.3f, curb %.3f"),
				P->Walkable(P->Pos.X+.04,P->Pos.Z),P->Walkable(P->Pos.X-.04,P->Pos.Z),P->FloorY,Curb(P->Pos.Z));
		};
		if(IslandStep==0) { P->Place(7988.20,2055.0,-UE_HALF_PI); IslandStep=1; IslandMoves=0; return; }
		if(IslandStep==1)
		{
			P->MoveBy(.04,0.); P->SettleOnFloor(); ++IslandMoves;
			if(P->Pos.X>S47MidnightIsland::IslandMinX+.3 && P->Pos.X<S47MidnightIsland::IslandMaxX-.3)
			{ ++OnTop; TopWorst=FMath::Max(TopWorst,FMath::Abs(P->FloorY-Curb(P->Pos.Z))); }
			if(P->Pos.X>S47MidnightIsland::IslandMaxX+.35)
			{
				if(OnTop<5 || TopWorst>.06) { Fail(FString::Printf(TEXT("Island walk: %d steps on top, floor off the curb by %.3f m"),OnTop,TopWorst)); return; }
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight island: crossed in %d moves, %d on top, floor within %.3f m of the curb"),IslandMoves,OnTop,TopWorst);
				P->Place(7991.30,2055.0,UE_HALF_PI); IslandStep=3; IslandMoves=0; return;
			}
			if(IslandMoves>200) { HeldBy(); Fail(FString::Printf(TEXT("Island walk: held at x %.2f z %.2f (the island still blocks between the pumps)"),P->Pos.X,P->Pos.Z)); return; }
			return;
		}
		if(IslandStep==3)
		{
			// and back from the pump-lane side, west over the curb and down onto the forecourt
			P->MoveBy(-.04,0.); P->SettleOnFloor(); ++IslandMoves;
			if(P->Pos.X>S47MidnightIsland::IslandMinX+.3 && P->Pos.X<S47MidnightIsland::IslandMaxX-.3)
			{ ++OnTop; TopWorst=FMath::Max(TopWorst,FMath::Abs(P->FloorY-Curb(P->Pos.Z))); }
			if(P->Pos.X<S47MidnightIsland::IslandMinX-.35)
			{
				if(TopWorst>.06) { Fail(FString::Printf(TEXT("Island walk back: floor off the curb by %.3f m"),TopWorst)); return; }
				UE_LOG(LogTemp,Display,TEXT("S47 Midnight island: crossed back west in %d moves, %d on top both ways, floor %.2f off the island"),IslandMoves,OnTop,P->FloorY);
				P->Place(7988.20,2052.4,-UE_HALF_PI); IslandStep=2; IslandMoves=0; return;
			}
			if(IslandMoves>200) { HeldBy(); Fail(FString::Printf(TEXT("Island walk back: held at x %.2f z %.2f (the island still blocks from the pump-lane side)"),P->Pos.X,P->Pos.Z)); return; }
			return;
		}
		if(IslandStep==2)
		{
			P->MoveBy(.04,0.); ++IslandMoves;
			if(P->Pos.X>7989.37-P->Radius+.03) { Fail(FString::Printf(TEXT("Island walk: walked into pump 1 to x %.2f"),P->Pos.X)); return; }
			if(IslandMoves<80) return;
			const double Held=P->Pos.X;
			ShiftStation(M->Midnight)->Stop();
			bool bBack=false, bLeft=false, bExportOff=false;
			for(const FS47Rect& R:M->Web->CollidersMutable(TEXT("road")))
			{
				bBack|=R.bEnabled && R.Id.StartsWith(TEXT("prop:gasStation:")) && FMath::Abs(R.MinX-S47MidnightIsland::IslandMinX)<.08 && FMath::Abs(R.MinZ-S47MidnightIsland::IslandMinZ)<.08;
				bExportOff|=!R.bEnabled && R.Id.IsEmpty() && FMath::Abs(R.MinX-S47MidnightIsland::ExportMinX)<.08 && FMath::Abs(R.MinZ-S47MidnightIsland::ExportMinZ)<.08;
				bLeft|=R.Id.StartsWith(TEXT("midnight:island:"));
			}
			if(!bBack || bLeft || bExportOff || AS47Props::FloorCount(TEXT("midnight-island"))!=0) { Fail(FString::Printf(TEXT("Island walk: after the night the island block back %d, island blocks left %d, export island box still off %d, curb floors %d"),bBack,bLeft,bExportOff,AS47Props::FloorCount(TEXT("midnight-island")))); return; }
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight island walk PASS: crossed between the pumps both ways on the curb (within %.3f m), pump 1 held the clerk at x %.2f, the town's island block back after the night"),TopWorst,Held);
			Finished=true; FPlatformMisc::RequestExitWithStatus(false,0);
			return;
		}
		return;
	}
		S47FellThrough = true;
	}();
	return !S47FellThrough;
}
#endif
