#include "S47MidnightStationInternal.h"

#if !UE_BUILD_SHIPPING
const FS47MidnightShelves& FS47MidnightStation::ShelvesForTest() const { return State->Shelves; }

int32 FS47MidnightStation::HeldSectionForTest() const { return State->Hand==EHand::SectionCarton ? State->HeldSection : INDEX_NONE; }

FString FS47MidnightStation::SectionTagForTest(int32 Facing) const
{
	const auto& Tag=Facing>=0 && Facing<FS47MidnightShelves::FacingCount ? State->SectionTags[Facing] : TWeakObjectPtr<UTextRenderComponent>();
	return Tag.IsValid() && Tag->IsVisible() ? Tag->Text.ToString() : FString();
}

#endif
void FS47MidnightStation::EchoSelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	bool Off=true, On=true;
	for(int32 Night=1;Night<=16;++Night)
	{
		Off&=BinKnockNight(Night,false)==(Night==3) && !MirrorDriverNight(Night,false);
		for(int32 Seed:{46,47}) Off&=TallClerkNight(Seed,Night,false)==(Night==((Seed&1)?3:11));
		On&=BinKnockNight(Night,true)==(Night==3 || Night==7) && MirrorDriverNight(Night,true)==(Night==RosterLength);
		for(int32 Seed:{46,47}) On&=TallClerkNight(Seed,Night,true)==(Night==3 || Night==11);
	}
	const FString Night3=BinAnswer(3,512,true), Night7=BinAnswer(7,512,true), Night7Off=BinAnswer(7,512,false);
	On&=Night3.Contains(TEXT("day shift")) && Night7.Contains(TEXT("DESK 512")) && Night7.Contains(TEXT("night desk"));
	Off&=Night7Off==Night3;
	Check(Off,TEXT("Caliche echo nights off: knock night 3, tall clerk night 3 or 11 by seed, plain night-13 driver"));
	Check(On,TEXT("Caliche echo nights on: knock 3 and 7 with the clerk's punch, tall clerk 3 and 11, night-13 driver mirrors the punch"));
}

#if !UE_BUILD_SHIPPING
bool FS47MidnightStation::YardMarkForTest(int32 Action,FVector& Stand,FVector& Aim) const
{
	const auto& S=*State;
	if(!S.YardLid.IsValid() || Action<1 || Action>3) return false;
	Stand=S.AtBin(1.87,0,.04);
	Aim=Action==1 ? S.AtBin(.20,.95,0) : Action==2 ? S.AtBin(-.34,1.44,-.42) : S.AtBin(.34,.94,.37);
	return true;
}

UPrimitiveComponent* FS47MidnightStation::PaperForTest(int32 Index) const { return State->WashroomRolls.Mesh(Index); }

bool FS47MidnightStation::AimForCountyPair(int32 Slot) const
{
	const auto& S=*State;
	if(!AtCounter()) return false;
	FVector Target=S47Three::ToUE(RegisterKeys.Aim);
	if(Slot!=INDEX_NONE)
	{
		if(Slot<0 || Slot>=UE_ARRAY_COUNT(S.Groceries) || !S.Groceries[Slot].Mesh.IsValid() || !S.Groceries[Slot].Position.IsType<FState::FOnBelt>()) return false;
		Target=S.Groceries[Slot].Mesh->Bounds.Origin;
	}
	const auto D=Target-S.M->Player->EyeUE();
	S.M->Player->Yaw=FMath::Atan2(-D.X,-D.Y);
	S.M->Player->Pitch=FMath::Atan2(D.Z,FVector2D(D.X,D.Y).Size());
	return true;
}

bool FS47MidnightStation::PackedItemForTest(int32 Slot) const
{
	if(Slot<0 || Slot>=UE_ARRAY_COUNT(State->Groceries)) return false;
	const auto& Item=State->Groceries[Slot];
	const FVector Center=S47Three::ToUE(BagBottom+FVector((Slot-1)*.052,.10+Slot*.025,0));
	return !Item.Position.IsType<FState::FOnBelt>() && Item.Mesh.IsValid() && Item.Mesh->IsVisible() && FVector::Distance(Item.Mesh->Bounds.Origin,Center)<25.;
}

bool FS47MidnightStation::PartnerVisibleForTest() const
{
	const auto& F=State->Partner;
	return (F.Rig && F.Rig->Mesh.IsValid() && F.Rig->Mesh->IsRegistered() && F.Rig->Mesh->IsVisible())
		|| (F.Static.IsValid() && F.Static->IsRegistered() && F.Static->IsVisible());
}

int32 FS47MidnightStation::ProbeRestlessForTest(double Dt,FString& Line)
{
	auto& S=*State;
	static int32 SeenSerial=0, Copies=0;
	static double Clock=0.;
	if(!S.On || !FS47MidnightRestless::On()) { Line=TEXT("restless route needs s47.caliche.Restless and a running shop"); return -1; }
	const auto P=S.Restless.ProbeForTest();
	// The clerk stands at the receiving apron, out of sight of the till, every frame a customer is in the shop.
	FVector Stand, Aim;
	if(S.Visitor!=EVisitor::Away && FS47MidnightBackrooms::Anchor(TEXT("BackReceivingApron"),Stand,Aim) && FVector2D::Distance(XZ(S.M->Player->Pos),XZ(Stand))>.5)
		S.M->Player->Place(Stand.X,Stand.Z,S.M->Player->Yaw);
	if(S.Visitor!=EVisitor::Waiting && !S.Restless.CustomerAway() && P.Walkouts==0) return 0;
	if(SeenSerial!=S.ShopperSerial) { SeenSerial=S.ShopperSerial; Clock=0.; }
	Clock+=Dt;
	if(Clock>FS47MidnightRestless::LeaveAfter+40.) { Line=FString::Printf(TEXT("customer %d still at the till after %.0f s alone (copy %d, waited %.0f)"),S.ShopperSerial,Clock,P.bCopy,P.Waited); return -1; }
	if(P.bCopy)
	{
		if(!P.bRoamDone) return 0;
		++Copies;
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight restless route: copy %d roamed (till short %d, shrink %d)"),S.ShopperSerial,P.TillShort,P.Shrink);
		return 2;
	}
	if(P.Walkouts==0) return 0;
	// The take is a hole on the section (the light-fingered local may have taken from the same one meanwhile), and nobody restocked it.
	const bool Hole=P.Takes==1 && P.GapsAfter>=P.GapsBefore+1 && S.Shelves.Gaps(P.Section)>=P.GapsAfter;
	if(P.Bells<2 || !Hole || (P.Takes>0 && P.Shrink<=0) || AisleLossCents()<FS47MidnightRestless::CappedLoss(P.Shrink+P.TillShort))
	{
		Line=FString::Printf(TEXT("restless walkout: bells %d, takes %d, gaps %d->%d (now %d), shrink %d, loss %d"),P.Bells,P.Takes,P.GapsBefore,P.GapsAfter,S.Shelves.Gaps(P.Section),P.Shrink,AisleLossCents());
		return -1;
	}
	Line=FString::Printf(TEXT("S47 Midnight restless PASS: %d copies roamed first; local rang %d times, took a unit off %s (gaps %d->%d), walked out, shrink %d cents, loss on the sheet %d cents"),
		Copies,P.Bells,FState::SectionLabel(P.Section),P.GapsBefore,P.GapsAfter,P.Shrink,AisleLossCents());
	return 1;
}

bool FS47MidnightStation::CarriedPrintForTest(UStaticMeshComponent* Pack,FVector& Bag,FVector& Customer,bool& Unblocked) const
{
	const auto& S=*State;
	if (S.Visitor!=EVisitor::Leaving || !Pack || !Pack->IsVisible() || !S.CarryPivot.IsValid()
		|| Pack->GetAttachParent()!=S.CarryPivot.Get() || Pack->GetComponentTransform().GetDeterminant()<=0.) return false;
	Bag=S.CarryPivot->GetComponentLocation()+FVector(0,0,14);
	Customer=S47Three::ToUE(S.Patron.At.X,S.M->Player->GroundAt(S.Patron.At.X,S.Patron.At.Y,ShopFloor)+1.30,S.Patron.At.Y);
	const FVector Eye=S.M->Player->EyeUE();
	auto Clear=[&](const FVector& Point) {
		FHitResult Hit;
		return !S.VisibleHit(Eye,Point,Hit,true) || (!Hit.bStartPenetrating && Hit.Distance+25.>=FVector::Distance(Eye,Point));
	};
	Unblocked=Clear(Bag) && Clear(Customer);
	return true;
}

bool FS47MidnightStation::StockPrintsForTest() const
{
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
	{
		if (!State->ShelfUnits[Row][0].IsValid() || !State->ShelfUnits[Row][0]->IsVisible() ||
			!S47MidnightPackaging::HasPrint(State->ShelfUnits[Row][0].Get(),S47Products::Backstock[Row]) ||
			!S47MidnightPackaging::HasPrint(State->ReserveUnits[Row][0].Get(),S47Products::Backstock[Row])) return false;
	}
	return true;
}

bool FS47MidnightStation::FocusIsOnForTest(const UPrimitiveComponent* Target) const { return State->Focus.IsActiveFor(Target); }

float FS47MidnightStation::DriverMouthForTest() const { return State->DriverSpeech.MouthOpen(); }

bool FS47MidnightStation::DriverFinishedSpeakingForTest() const { return !State->DriverSpeech.Speaking(); }

void FS47MidnightStation::NightAllForTest(int32& Parked,int32& Bells,int32& Takes,int32& Turns,int32& Patches,int32& Glimpses) const
{
	const auto& S=*State;
	Parked=S.Traffic ? S.Traffic->Tally().Parked : 0;
	const auto R=S.Restless.ProbeForTest(); Bells=R.Bells; Takes=R.Takes;
	Turns=S.Turn.TurnsForTest();
	Patches=S.Gore.ClustersLeft();
	Glimpses=S.Glimpse.ShownTonight();
}

void FS47MidnightStation::TrafficForTest(int32& Parked,int32& DroveOff,int32& LeftStanding,int32& Sweeps,int32& Dark,int32& Passed,int32& LotFull,bool& bQuiet) const
{
	const auto& S=*State;
	const FS47MidnightTraffic::FTally T=S.Traffic ? S.Traffic->Tally() : FS47MidnightTraffic::FTally();
	Parked=T.Parked; DroveOff=T.DroveOff; LeftStanding=T.LeftStanding; Sweeps=T.Sweeps; Dark=T.DarkArrivals; Passed=T.Passed; LotFull=T.LotFull;
	bQuiet=!S.Traffic || (S.Traffic->Quiet() && !S.TrafficDoor.IsSet());
}

#endif
void FS47MidnightStation::SoundsSelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	// CALICHE-SOUNDS-20261208: the door chime's threshold, the hose bell's axles and the driver's horn (pure)
	const FVector2D Out(DoorOutside.X,DoorOutside.Y), In(DoorInside.X,DoorInside.Y);
	Check(DoorCrossing(Out,In)==1 && DoorCrossing(In,Out)==-1 && DoorCrossing(In,In)==0 && DoorCrossing(Out,Out)==0
		&& DoorCrossing(FVector2D(Out.X,Out.Y+3.),FVector2D(In.X,In.Y+3.))==0 && DoorCrossing(Pavement,DoorOutside)==0,
		TEXT("Caliche door chime: in through the front door rings, out rings once, standing or passing along the wall does not"));
	int32 Rung=0; double Z=2039.;
	const double Park=2052.75;
	while(Z<Park) { const int32 Was=AxlesOverHose(Z,Park); Z=FMath::Min(Park,Z+3.35/60.); Rung+=AxlesOverHose(Z,Park)-Was; }
	Check(Rung==2 && AxlesOverHose(2039.,Park)==0 && AxlesOverHose(Park,Park)==2,
		FString::Printf(TEXT("Caliche driveway bell: the fleet car's two axles cross the hose before it stops (%d rings)"),Rung));
	bool Horn=HornDue(0.,0)==0 && HornDue(HornTapAfter-.1,0)==0 && HornDue(HornTapAfter,0)==1 && HornDue(HornTapAfter+1.,1)==0
		&& HornDue(HornLongAfter,1)==2 && HornDue(HornLongAfter+1.,2)==0 && HornDue(HornLongAfter+HornRepeatEvery,2)==2;
	Check(Horn && HornTapAfter<HornLongAfter,TEXT("Caliche pump horn: a tap after 20 s kept waiting, a long blast at 45 s, again every minute"));
}

void FS47MidnightStation::EndingSelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	bool Off=true, On=true;
	for(int32 Night=1;Night<=20;++Night)
	{
		Off&=ContractLength(Night,false)==RosterLength && !ReturnNight(Night,false);
		On&=ContractLength(Night,true)==(Night>=ExtensionNight ? FinalNight : RosterLength) && ReturnNight(Night,true)==(Night==14);
	}
	// Marks: accounts + eyes + wrong badges + staff struck - pistol credit (at most two), never below zero; three or fewer hand over clean.
	On&=DeskMarks(0,0,0,0)==0 && DeskMarks(2,1,0,0)==3 && HandedOverClean(3) && !HandedOverClean(4) && DeskMarks(1,3,1,0)==5
		&& DeskMarks(1,3,1,2)==3 && DeskMarks(0,0,0,5)==0 && DeskMarks(0,9,0,0)==MaxWatcherStep && FinaleThreats(3)==1 && FinaleThreats(4)==2
		&& DeskMarks(3,3,0,5)==4 && DeskMarks(2,3,0,9)==3 && DeskMarks(0,0,0,0,1)==1 && DeskMarks(2,1,0,0,1)==4 && DeskMarks(1,0,0,1,1)==1
		&& PistolCredit(-1)==0 && PistolCredit(1)==1 && PistolCredit(7)==MaxPistolCredit && PistolCreditFromNight==ExtensionNight;
	const FString Clean=EndingHeadline(true,512), Taken=EndingHeadline(false,512);
	On&=Clean.StartsWith(TEXT("HANDED OVER CLEAN")) && Taken.StartsWith(TEXT("DAY SHIFT TAKEN")) && Taken.Contains(TEXT("DESK 512"));
	for(const TCHAR* Word:{TEXT("dale"),TEXT("grey"),TEXT("jeep"),TEXT("ford"),TEXT("colour"),TEXT("silhouette"),TEXT("alien"),TEXT("ufo"),TEXT("saucer"),TEXT("abduct"),TEXT("cable"),TEXT("thermos"),TEXT("47")})
		On&=!Clean.Contains(Word) && !Taken.Contains(Word);
	Check(Off,TEXT("Caliche contract ending off: 13 nights, no return night"));
	Check(On,TEXT("Caliche contract ending on: 13 nights become 15 from night 10, night 14 returns, audit marks and two outcomes"));
}

void FS47MidnightStation::TimecardChainSelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	bool Watch=NextWatcherStep(0,false)==0 && NextWatcherStep(0,true)==1 && NextWatcherStep(2,true)==3 && NextWatcherStep(MaxWatcherStep,true)==MaxWatcherStep
		&& NextWatcherStep(-4,false)==0 && NextWatcherStep(99,false)==MaxWatcherStep && WatcherHuntStart(0,false).Equals(Pavement) && WatcherHuntStart(0,true).Equals(Pavement)
		&& !WatcherCameraOnly(6) && WatcherCameraOnly(7) && WatcherNotice(0,false).IsEmpty();
	// Each step stands nearer the front door, both in plain view and on the camera line.
	for(const bool bCamera:{false,true})
		for(int32 Step=1;Step<=MaxWatcherStep;++Step)
		{
			Watch&=FVector2D::Distance(WatcherSpot(Step,bCamera),DoorOutside)<FVector2D::Distance(WatcherSpot(Step-1,bCamera),DoorOutside);
			Watch&=WatcherHuntStart(Step,bCamera).Equals(WatcherSpot(Step,bCamera)) && !WatcherNotice(Step,bCamera).IsEmpty();
		}
	Check(Watch,TEXT("Caliche watcher: a look moves it one step nearer (road, pump island, window, door) and no further; unseen it stays; the hunt starts where it stands"));
	// G-05 despawn sightline protection and pump-island clearance (headless-safe).
	const FVector2D DoorWatcher=WatcherSpot(3,false), WindowWatcher=WatcherSpot(2,false);
	const bool bSightSafe=!WatcherDespawnsForClerk(DoorInside,DoorWatcher,[]{ return false; })
		&& !WatcherDespawnsForClerk({7982.3,2070.4},WindowWatcher,[]{ return false; })
		&& WatcherDespawnsForClerk({DoorWatcher.X+2.5,DoorWatcher.Y},DoorWatcher,[]{ return true; })
		&& !WatcherDespawnsForClerk({DoorWatcher.X+4.2,DoorWatcher.Y},DoorWatcher,[]{ return true; });
	Check(bSightSafe,TEXT("Caliche watcher despawn: an indoor clerk behind a wall or shut door within 3.5 m does not clear the eyes; clear sight within 3.5 m does"));
	TArray<FS47Rect> FullIslandBlocks, IslandPartBlocks;
	{
		FS47Rect TownIsland; TownIsland.Id=TEXT("prop:gasStation:0");
		TownIsland.MinX=S47MidnightIsland::IslandMinX; TownIsland.MaxX=S47MidnightIsland::IslandMaxX;
		TownIsland.MinZ=S47MidnightIsland::IslandMinZ; TownIsland.MaxZ=S47MidnightIsland::IslandMaxZ;
		FullIslandBlocks.Add(TownIsland);
		FS47Rect ExportIsland;
		ExportIsland.MinX=S47MidnightIsland::ExportMinX; ExportIsland.MaxX=S47MidnightIsland::ExportMaxX;
		ExportIsland.MinZ=S47MidnightIsland::ExportMinZ; ExportIsland.MaxZ=S47MidnightIsland::ExportMaxZ;
		FullIslandBlocks.Add(ExportIsland);
		const S47MidnightIsland::FBlock* Parts=nullptr;
		const int32 PartCount=S47MidnightIsland::Blocks(Parts);
		for(int32 I=0;I<PartCount;++I)
		{
			FS47Rect Part; Part.Id=FString(TEXT("midnight:island:"))+Parts[I].Name;
			Part.MinX=Parts[I].MinX; Part.MaxX=Parts[I].MaxX; Part.MinZ=Parts[I].MinZ; Part.MaxZ=Parts[I].MaxZ;
			IslandPartBlocks.Add(Part);
		}
	}
	auto CanReachDoor=[](const FVector2D& From,const TArray<FS47Rect>& Obstacles)
	{
		return FS47ThreatNavigation::SegmentClear(From,From,Obstacles,.14)
			&& !FS47ThreatNavigation::FindPath(From,DoorOutside,{DoorOutside,Pavement},Obstacles,.14,[](const FVector2D&,const FVector2D&){ return true; }).IsEmpty();
	};
	bool bIslandClear=true;
	for(const bool bCamera:{false,true})
		for(int32 Step=0;Step<=MaxWatcherStep;++Step)
		{
			const FVector2D Spot=WatcherHuntStart(Step,bCamera);
			bIslandClear&=CanReachDoor(Spot,FullIslandBlocks) && CanReachDoor(Spot,IslandPartBlocks)
				&& ClearPointOfBlocks(Spot,FullIslandBlocks).Equals(Spot,1e-4)
				&& ClearPointOfBlocks(Spot,IslandPartBlocks).Equals(Spot,1e-4);
		}
	const FVector2D RescuedFull=ClearPointOfBlocks({7989.75,2058.2},FullIslandBlocks);
	const FVector2D RescuedPart=ClearPointOfBlocks({7989.75,2058.2},IslandPartBlocks);
	bIslandClear&=CanReachDoor(RescuedFull,FullIslandBlocks) && CanReachDoor(RescuedPart,IslandPartBlocks);
	Check(bIslandClear,TEXT("Caliche watcher hunt spawn: every watcher step clears the pump island and its fixtures with a valid path to the shop door"));
	bool Injury=NextHealthCap(100)==100 && NextHealthCap(50)==75 && NextHealthCap(0)==MinCarriedHealth && NextHealthCap(-20)==MinCarriedHealth
		&& NextHealthCap(MinCarriedHealth)>MinCarriedHealth && InjuryNotice(100).IsEmpty() && !InjuryNotice(70).IsEmpty();
	// Unhurt nights heal a stiff shoulder back to full within a contract.
	int32 Cap=MinCarriedHealth, Nights=0;
	while(Cap<100 && Nights<13) { const int32 Next=NextHealthCap(Cap); Injury&=Next>Cap; Cap=Next; ++Nights; }
	bool Punches=true;
	for(int32 Seed=0;Seed<400;++Seed)
		for(int32 Night=1;Night<=16;++Night)
		{
			const int32 Punch=DeskPunch(Seed,Night);
			Punches&=Punch>=100 && Punch<=999 && !FString::Printf(TEXT("%03d"),Punch).Contains(TEXT("47")) && Punch==DeskPunch(Seed,Night);
		}
	Check(Punches,TEXT("Caliche desk punch: three digits, the same for a seed and night, never reads 47"));
	Check(Injury && Cap==100,FString::Printf(TEXT("Caliche carried injury: half the worst damage stays, never below %d; unhurt nights heal it to 100 in %d nights"),MinCarriedHealth,Nights));
	// G-13 rides on this registered test so the HUD self-test list needs no new entry.
	EndingSelfTest(Check);
	S47MidnightTurn::SelfTest(Check); // S1 TrueForm likewise
	SoundsSelfTest(Check); // CALICHE-SOUNDS-20261208 likewise
	S47MidnightTraffic::SelfTest(Check); // S4 TRAFFIC likewise
	FS47MidnightBackrooms::EasyUseSelfTest(Check); // EASY-USE likewise
	FS47MidnightGore::MopWaterSelfTest(Check); // PLAY-1208
	S47MidnightBinPile::SelfTest(Check); // BINPILE
	S47MidnightIsland::SelfTest(Check); // PLAY-1208
	bool bNextOn=false;
	const FString S1=NextRadioStation(TEXT("caliche"),false,bNextOn); const bool bOn1=bNextOn;
	const FString S2=NextRadioStation(S1,bOn1,bNextOn); const bool bOn2=bNextOn;
	const FString S3=NextRadioStation(S2,bOn2,bNextOn); const bool bOn3=bNextOn;
	const FString S4=NextRadioStation(S3,bOn3,bNextOn); const bool bOn4=bNextOn;
	const bool bRadioOk=(S1==TEXT("caliche") && bOn1 && S2==TEXT("roswell") && bOn2 && S3==TEXT("far") && bOn3 && !bOn4 && S4==TEXT("caliche"))
		&& RadioDuckedForState(true,false) && RadioDuckedForState(false,true) && !RadioDuckedForState(false,false);
	Check(bRadioOk,TEXT("Caliche D330 desk radio: dial cycles 1420 -> 1230 -> 1090 -> off -> 1420 and ducks on interview/outage"));
	const bool bUpgOk=(UpgradeCostCents(0)==400 && UpgradeCostCents(1)==500 && UpgradeCostCents(2)==600 && UpgradeCostCents(3)==500
		&& BraceBlowLimit(false)==2 && BraceBlowLimit(true)==3);
	Check(bUpgOk,TEXT("Caliche D330 shop upgrades: prices, extra shell capacity and reinforced door wedge (3 blows)"));
	const bool bUvOk=(ComputeUvNoteReveal(false,120.,1.,false)==0. && ComputeUvNoteReveal(true,200.,0.98,false)>0.8
		&& ComputeUvNoteReveal(true,500.,0.95,false)==0. && ComputeUvNoteReveal(true,500.,0.95,true)>0.3);
	Check(bUvOk,TEXT("Caliche D330 UV notes: hidden in white light, scaled by beam alignment and extended by 365 nm bulb upgrade"));
	const FVector CartonEyeUE=S47Three::ToUE(Marks[1].Stand+FVector(0.,ClerkEyeHeightM,0.));
	const FVector BinEyeUE=S47Three::ToUE(Marks[5].Stand+FVector(0.,ClerkEyeHeightM,0.));
	const FVector CartonAimUE=S47Three::ToUE(Marks[1].Aim);
	const FVector BinAimUE=S47Three::ToUE(Marks[5].Aim);
	const FVector AimCartonFwd=(CartonAimUE-CartonEyeUE).GetSafeNormal();
	const FVector AimBinFromCartonFwd=(BinAimUE-CartonEyeUE).GetSafeNormal();
	const FVector AimBinFromBinFwd=(BinAimUE-BinEyeUE).GetSafeNormal();
	const bool bCartonBeatsWaste=WithinAimConeUE(CartonEyeUE,AimCartonFwd,CartonAimUE)
		&& WithinAimConeUE(CartonEyeUE,AimCartonFwd,BinAimUE)
		&& ResolveShopWasteUse(CartonEyeUE,AimCartonFwd,true,EWaste::Full,true,BinAimUE,
			WasteCandidateBeaten(CartonEyeUE,AimCartonFwd,BinAimUE,true,CartonAimUE))==EWasteUse::None
		&& ResolveShopWasteUse(CartonEyeUE,AimCartonFwd,true,EWaste::Full,true,BinAimUE,
			WasteCandidateBeaten(CartonEyeUE,AimCartonFwd,BinAimUE,false,CartonAimUE))==EWasteUse::Tie;
	Check(bCartonBeatsWaste,TEXT("Caliche Carton vs WasteUse: aiming at Carton.Aim from Carton.Stand lets usable Carton beat peripheral Tie and lift the full trash bag"));
	const bool bWasteWinsDirect=WithinAimConeUE(CartonEyeUE,AimBinFromCartonFwd,BinAimUE)
		&& ResolveShopWasteUse(CartonEyeUE,AimBinFromCartonFwd,true,EWaste::Full,true,BinAimUE,
			WasteCandidateBeaten(CartonEyeUE,AimBinFromCartonFwd,BinAimUE,true,CartonAimUE))==EWasteUse::Tie
		&& WithinAimConeUE(BinEyeUE,AimBinFromBinFwd,BinAimUE)
		&& ResolveShopWasteUse(BinEyeUE,AimBinFromBinFwd,true,EWaste::Full,true,BinAimUE,
			WasteCandidateBeaten(BinEyeUE,AimBinFromBinFwd,BinAimUE,true,CartonAimUE))==EWasteUse::Tie
		&& FState::WastePrompt(EWasteUse::Tie)==TEXT("Tie and lift the full trash bag");
	Check(bWasteWinsDirect,TEXT("Caliche Carton vs WasteUse: aiming at Marks[5].Aim from Carton.Stand or Bin.Stand keeps Tie and lift the full trash bag"));
}

void FS47MidnightStation::HuntChainSelfTest(TFunctionRef<void(bool,const FString&)> Check)
{
	using A=ES47MidnightAction;
	bool Gate=true;
	for(int32 Night=1;Night<=14;++Night)
		for(int32 Away=0;Away<=4;++Away)
		{
			Gate&=ExtraHuntThreats(Night,Away,true,false,false)==0 && ExtraHuntThreats(Night,Away,false,true,true)==((Night>=5 && Away>=2) ? 1 : 0);
			Gate&=ExtraHuntThreats(Night,Away,true,true,true)==((Night>=5 && Away>=2) ? 2 : 1) && ExtraHuntThreats(Night,Away,true,false,true)==1;
		}
	Check(Gate,TEXT("Caliche hunt chain gate: switches off add nothing; two turned-away copies from night 5 add one; an admitted relief copy adds one"));
	// Turned away and not shot is what returns: refuse every visit, then shoot every visit, on the same roster.
	bool Count=true;
	for(int32 Seed:{46,47,54})
	{
		FS47MidnightCounter Refused, Shot;
		Refused.Start(Seed,6,{}); Shot.Start(Seed,6,{});
		while(Refused.BeginCustomer()) Count&=Refused.Choose(A::Refuse);
		while(Shot.BeginCustomer()) Count&=Shot.Choose(A::Shoot);
		Count&=Refused.Completed()==FS47MidnightCounter::CustomersPerShift && Refused.ReturningCopies()==FS47MidnightCounter::CustomersPerShift-Refused.WrongRefusals()
			&& Refused.ReturningCopies()>=2 && Shot.ReturningCopies()==0 && Shot.AliensStopped()==Refused.ReturningCopies() && !Refused.EscapedAliens();
	}
	Check(Count,TEXT("Caliche returning copies: every refused copy counts, a shot copy never returns, locals never count"));
#if !UE_BUILD_SHIPPING
	bool MemosOk=true;
	FString PrevMemo;
	for(int32 NightNum=1;NightNum<=15;++NightNum)
	{
		const FString MText=FS47MidnightShift::CountyMemoForNight(NightNum);
		MemosOk&=!MText.IsEmpty() && MText!=PrevMemo;
		PrevMemo=MText;
	}
	Check(MemosOk,TEXT("Caliche County shift memos: all 15 nights produce distinct non-empty bureaucratic notices"));
#endif
	// 8 Dec: the closer look (s47.caliche.CloserLook) and the hiding rooms (s47.caliche.HideRooms) run their pure checks with the hunt chain's.
	S47MidnightCloserLook::SelfTest(Check);
	FS47MidnightHide::SelfTest(Check);
	FS47MidnightGore::SelfTest(Check); // S2 GORE
	FS47MidnightRestless::SelfTest(Check); // S5 Restless
	S47MidnightGlimpse::SelfTest(Check); // S6 Glimpses
	S47MidnightOdd::SelfTest(Check); // S3 Odd
	S47MidnightDeathAnim::SelfTest(Check); // DEATHANIM
	S47MidnightStaffRoom::SelfTest(Check); // STAFF ROOM
	S47MidnightTakeFx::SelfTest(Check); // TAKE-FX
}

#if !UE_BUILD_SHIPPING
FString FS47MidnightStation::RadioStationForTest() const
{
	return (State && State->DeskRadioReceiver) ? State->DeskRadioReceiver->Station : FString();
}

bool FS47MidnightStation::RadioLitForTest() const
{
	return State && State->DeskRadioReceiver && State->DeskRadioReceiver->bOn;
}

bool FS47MidnightStation::CycleRadioForTest() { return State ? State->CycleRadio() : false; }

bool FS47MidnightStation::InspectUvClueForTest(int32 Index)
{
	if(!State || !State->On || Index<0 || Index>=State->UvClues.Num()) return false;
	State->UvCluesFoundMask|=(1<<Index);
	return true;
}

bool FS47MidnightStation::PatronUvSheenActiveForTest() const { return State && State->PatronUvSheenActive; }

bool FS47MidnightStation::ProbeFootstepsForTest()
{
	auto& S=*State;
	auto* P=S.M->Player.Get();
	enum class EPhase { Brief, Quiet, Listen, SlipAway, Leave, Hidden };
	static EPhase Phase=EPhase::Brief;
	// The front lane stays behind the shop facade. From its western end, circle the till,
	// pass the parts cabinets, then use the service passage and north stockroom exit.
	static const FVector2D LaneWest(7978.18,2067.55), LaneEast(7980.38,2067.40);
	static const FVector2D Aisle[]={{7977.96,2067.55},{7978.53,2072.0},{7978.10,2073.70},{7977.40,2075.90},
		{7975.60,2077.50},{7975.45,2078.80},{7974.18,2082.95},{7974.18,2085.51},
		{7974.18,2086.40},{7976.15,2086.40},{7981.60,2084.15},{7984.51,2084.15},
		{7984.51,2087.55},{7984.95,2089.45},{7980.40,2090.05},{7980.40,2094.10},
		// Walk the same posted yard-to-pumps route as the two-WC floor shift.
		{7980.40,2096.98},{7987.00,2096.98},{7987.00,2083.00},{7987.00,2067.20},{7984.80,2067.20}};
	static int32 Leg=0, BayMark=0;
	static FVector2D HeardAt, SlipTarget, Last=XZ(P->Pos), PlannedFor;
	static double FromSound=0., Travel=0., NextLog=0.;
	static bool OnFrontLane=true, Westbound=true, FollowedFix=false, ReachedCabinets=false, SawCoverAfterCabinets=false;
	static TArray<FVector2D> Route;
	const FVector2D Here=XZ(P->Pos);
	const double Delta=FVector2D::Distance(Last,Here);
	Last=Here; Travel+=Delta;
	const double Now=FPlatformTime::Seconds();
	const double Floor=P->GroundAt(S.Alien.At.X,S.Alien.At.Y,ShopFloor);
	const auto Origin=S47Three::ToUE(S.Alien.At.X,Floor+1.55,S.Alien.At.Y);
	FHitResult Block;
	const bool Screened=S.VisibleHit(Origin,P->EyeUE(),Block,true) && Block.GetComponent() &&
		Block.Distance+15.<FVector::Distance(Origin,P->EyeUE());
	const bool Seen=S.SeesClerk(0,Origin);
	auto Capture=[](const TCHAR* Filename) {
		FString Folder;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder) && Folder.StartsWith(TEXT("/tmp/")))
			FScreenshotRequest::RequestScreenshot(Folder/Filename,true,false);
	};
	auto Rest=[&] { P->TestMove.Reset(); P->bTestRun=false; };
	auto Fail=[&](const TCHAR* Why) {
		Rest();
		UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: hearing %s; phase %d leg %d clerk %s tracker %s goal %s sight %d cover %s sound %.2f"),
			Why,int32(Phase),Leg,*Here.ToString(),*S.Alien.At.ToString(),*S.HuntGoal.ToString(),Seen,*GetNameSafe(Block.GetComponent()),S.Footsteps.Listening);
		FPlatformMisc::RequestExitWithStatus(false,1);
	};
	if(S.Crew.Active || S.Duo || S.Threats<2 || Delta>1.6) { Fail(TEXT("unexpected encounter or movement")); return false; }
	if(Now>=NextLog)
	{
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hearing route: phase %d leg %d clerk %s tracker %s goal %s sight %d screen %s listening %.2f last %d"),
			int32(Phase),Leg,*Here.ToString(),*S.Alien.At.ToString(),*S.HuntGoal.ToString(),Seen,*GetNameSafe(Block.GetComponent()),S.Footsteps.Listening,S.HasLast);
		NextLog=Now+1.;
	}
	auto Walk=[&](const FVector2D& Goal,bool Run,double PaceLimit=10.) {
		if(FVector2D::Distance(Here,Goal)<.14) { Rest(); Route.Reset(); return true; }
		if(Route.IsEmpty() || !PlannedFor.Equals(Goal,.01))
		{
			// The walker can start in exact contact with a counter edge.
			Route=S.Path(Here,Goal,P->Radius-.00051); PlannedFor=Goal;
		}
		while(Route.Num()>1 && FVector2D::Distance(Here,Route[0])<.07) Route.RemoveAt(0,1,EAllowShrinking::No);
		if(Route.IsEmpty()) { Fail(TEXT("no walkable route to the next mark")); return false; }
		const FVector2D D=Route[0]-Here;
		P->Yaw=FMath::Atan2(-D.X,-D.Y); P->Pitch=-.05;
		// Ease off near a waypoint so the walker can round it without overshooting.
		const double Pace=P->Speed*(Run?1.6:P->bCrouch?0.5:1.);
		P->bTestRun=Run; P->TestMove=FVector2D(0.,-FMath::Clamp(D.Size()/(Pace*.15),.10,FMath::Min(1.,PaceLimit/Pace)));
		return false;
	};
	// Pick an actual gap behind the obstruction. Look ahead along the tracker's walkable
	// route to the sound, since shelter from its present eye can disappear on the first turn.
	// The prediction drives input only. All assertions below use live positions and traces.
	auto PickCover=[&](const FVector2D& Sound,FVector2D& Target) {
		const auto HunterPath=S.Path(S.Alien.At,Sound);
		if(HunterPath.IsEmpty()) return false;
		const auto Blocks=S.Blocks();
		const FVector2D Forward=FVector2D(-FMath::Sin(P->Yaw),-FMath::Cos(P->Yaw));
		const double Stages[]={.30,.60,.90};
		FVector Predicted[UE_ARRAY_COUNT(Stages)];
		for(int32 I=0; I<UE_ARRAY_COUNT(Stages); ++I)
		{
			FVector2D Hunter=S.Alien.At;
			double Remaining=2.65*Stages[I];
			for(const auto& Node:HunterPath)
			{
				const auto Step=Node-Hunter;
				if(Step.Size()>Remaining) { Hunter+=Step.GetSafeNormal()*Remaining; break; }
				Remaining-=Step.Size(); Hunter=Node;
			}
			Predicted[I]=S47Three::ToUE(Hunter.X,P->GroundAt(Hunter.X,Hunter.Y,Floor)+1.55,Hunter.Y);
		}
		int32 Best=-1;
		double Alignment=-2.;
		for(int32 K=0; K<16; ++K)
		{
			const FVector2D Dir=Forward.GetRotated(K*22.5);
			const auto Goal=Here+Dir*1.25;
			if(!FS47ThreatNavigation::SegmentClearOnGrid(Here,Goal,Blocks,P->Radius,.001)) continue;
			int32 ProtectedSteps=0;
			for(int32 I=0; I<UE_ARRAY_COUNT(Stages); ++I)
			{
				const auto Foot=Here+Dir*(P->Speed*.5*Stages[I]);
				if(!P->Walkable(Foot.X,Foot.Y)) break;
				const FVector Eye=S47Three::ToUE(Foot.X,P->GroundAt(Foot.X,Foot.Y,P->FloorY)+1.00,Foot.Y);
				FHitResult Hit;
				if(!S.VisibleHit(Predicted[I],Eye,Hit,true) || !Hit.GetComponent() ||
					Hit.Distance+15.>=FVector::Dist(Predicted[I],Eye)) break;
				++ProtectedSteps;
			}
			const double Facing=FVector2D::DotProduct(Forward,Dir);
			if(ProtectedSteps>Best || (ProtectedSteps==Best && Facing>Alignment))
			{ Best=ProtectedSteps; Alignment=Facing; Target=Goal; }
		}
		// At full crouch .90 seconds is about 85 cm. The real clerk must separate by 55 cm.
		return Best>=0;
	};
	auto FollowAisle=[&](bool Run) {
		if(!OnFrontLane && Leg==6 && BayMark<3)
		{
			// Turn away from the shop opening along the far side of the workshop wall.
			// The pursuer must still come through that opening to see around it.
			const FVector2D BayWall[]={{7978.10,2080.60},{7980.00,2080.45},{7981.55,2080.32}};
			// Once hidden, walk audibly east instead of doubling back across the pursuer's view.
			if(Walk(BayWall[BayMark],Run && (BayMark==0 || Phase!=EPhase::Listen),Phase==EPhase::Listen && BayMark>0?1.05:10.)) ++BayMark;
			return;
		}
		const bool CrossPassage=Leg==12 || Leg==13;
		if(Leg<UE_ARRAY_COUNT(Aisle) && Walk(Aisle[Leg],Run && !(CrossPassage && Phase==EPhase::Listen),
			CrossPassage && Phase==EPhase::Listen && Screened?1.05:10.))
		{
			if(Leg==7) ReachedCabinets=true;
			++Leg;
		}
	};
	if(Phase==EPhase::Brief)
	{
		Walk(XZ(Marks[6].Stand),true);
		if(S.Footsteps.Listening>=.65 && S.HeardRest>0.)
		{
			if(S.Footsteps.bLocated) { Fail(TEXT("brief scuff already gave a fix")); return false; }
			Rest(); P->SetCrouch(true); Phase=EPhase::Quiet;
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hearing: the warning sounded at %.2f evidence"),S.Footsteps.Listening);
		}
	}
	else if(Phase==EPhase::Quiet)
	{
		if(S.Footsteps.bLocated) { Fail(TEXT("crouching gave a new fix")); return false; }
		Walk(LaneWest,false);
		if(S.Footsteps.Listening<=0.) { P->SetCrouch(false); Phase=EPhase::Listen; }
	}
	else if(Phase==EPhase::Listen)
	{
		if(S.Footsteps.bLocated && S.HasLast && !Seen && Screened && S.LastSeen.Equals(S.Footsteps.LastSound,.05)
			&& FVector2D::Distance(S.LastSeen,Here)<.45)
		{
			HeardAt=S.Footsteps.LastSound; FromSound=FVector2D::Distance(S.Alien.At,HeardAt); FollowedFix=false;
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hearing: unseen walking clerk located at %s, screened by %s, tracker %.2f m away"),
				*HeardAt.ToString(),*GetNameSafe(Block.GetComponent()),FromSound);
			// A prediction can choose the first step, but cannot reject an actual sound fix.
			// If no direct step is available, follow the walkable aisle around the corner.
			const bool HaveSlipTarget=PickCover(HeardAt,SlipTarget);
			if (!HaveSlipTarget) SlipTarget=Here;
			P->SetCrouch(true); Phase=EPhase::SlipAway;
			// Begin moving on the same callback as the actual sound fix, without a dead input frame.
			if (HaveSlipTarget) Walk(SlipTarget,false); else FollowAisle(false);
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hearing cover: from %s through %s toward %s, tracker %s"),
				*Here.ToString(),*GetNameSafe(Block.GetComponent()),*SlipTarget.ToString(),*S.Alien.At.ToString());
		}
		else
		{
			if(Seen) OnFrontLane=false;
			if(OnFrontLane)
			{
				// A moving clerk need not sprint to be heard. Stay on the screened side
				// of the door for the audible interval before turning into the visible aisle.
				if(Walk(Westbound?LaneWest:LaneEast,false,1.05)) Westbound=!Westbound;
			}
			else FollowAisle(true);
		}
	}
	else if(Phase==EPhase::SlipAway)
	{
		if(!P->bCrouch || !S.Footsteps.LastSound.Equals(HeardAt,.01)) { Fail(TEXT("quiet clerk moved the remembered noise")); return false; }
		if(!Seen && S.HuntGoal.Equals(HeardAt,.35) && FromSound-FVector2D::Distance(S.Alien.At,HeardAt)>.25) FollowedFix=true;
		if(FollowedFix && !Seen && Screened && S.HasLast && S.LastSeen.Equals(HeardAt,.05) && FVector2D::Distance(Here,HeardAt)>.55)
		{
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hearing: tracker approached stale fix at %s while crouched clerk was %s behind %s"),
				*HeardAt.ToString(),*Here.ToString(),*GetNameSafe(Block.GetComponent()));
			Capture(TEXT("hearing-stale-footsteps.png"));
			P->SetCrouch(false); Phase=EPhase::Leave;
		}
		else if(Seen)
		{
			// If the tracker sees the turn, that is a fresh sighting. Break sight again on the physical route.
			P->SetCrouch(false); OnFrontLane=false; Phase=EPhase::Listen;
		}
		else if(Walk(SlipTarget,false)) FollowAisle(false);
	}
	else if(Phase==EPhase::Leave)
	{
		// Keep moving past the cabinets instead of waiting on the same side as the pursuer.
		// On the yard side, round the exterior wall quietly and let the shift finish normally.
		if(ReachedCabinets && !Seen && Screened) SawCoverAfterCabinets=true;
		const bool QuietAtCorner=Leg==16 && !Seen && FVector2D::Distance(Here,S.Alien.At)>4.;
		P->SetCrouch(QuietAtCorner);
		FollowAisle(!QuietAtCorner);
		if(Leg>=17 && ReachedCabinets && SawCoverAfterCabinets && Travel>20. && !S.Caught)
		{
			Phase=EPhase::Hidden;
			Capture(TEXT("hearing-north-exit.png"));
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight verified: clerk passed the parts cabinets, evaded a tracker following abandoned footfalls and reached the north yard; escaped by the north stockroom exit, %.2f m, %d health"),Travel,S.ClerkHealth);
			return true;
		}
	}
	else if(Phase==EPhase::Hidden)
	{
		// Crossing the exit does not end the pursuit. Keep running until the actual shift closes.
		P->SetCrouch(false);
		FollowAisle(true);
	}
	if(S.HuntTime<.30 && Phase!=EPhase::Hidden) Fail(TEXT("hunt ended before completing the listening route"));
	return Phase==EPhase::Hidden;
}

void FS47MidnightStation::ProbeBraceForTest()
{
	auto& S=*State;
	static const int32 Door=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightBraceBay")) ? 1 : 0;
	const auto& Frame=Marks[Door==0 ? 6 : 7];
	const FVector2D Outside=Door==0 ? DoorOutside : BayOutside;
	const FVector2D FarSide=Door==0 ? BayOutside : DoorOutside;
	const auto* World=S.M->Web->GetWorld();
	auto* PC=World->GetFirstPlayerController();
	auto* Clerk=S.M->Player.Get();
	enum class EProbe { Breach, Loose, PickUp, Start, Release, Resume, Finish, ReleaseOutside, Knock, Done };
	static EProbe Phase=EProbe::Breach;
	static double Since=FPlatformTime::Seconds();
	static bool Released=false, SawLoose=false, SawRepair=false, UsedRelease=false;
	static double ClosedAt=0.;
	const double Now=FPlatformTime::Seconds();
	const auto Keys=S47Keys::KeysOf(TEXT("use"));
	if(!PC || !Clerk || !Clerk->OnUse || Keys.IsEmpty() || Phase==EProbe::Done) return;
	auto Press=[&](bool Held){PC->InputKey(FInputKeyEventArgs::CreateSimulated(Keys[0],Held ? IE_Pressed : IE_Released,Held ? 1. : 0.));};
	auto End=[&](bool Ok,const TCHAR* Why){
		Clerk->TestMove.Reset(); Press(false);
		if(Ok) { UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight PASS: %s"),Why); }
		else { UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: brace phase %d door %d status %d hits %d fit %.2f / %s"),int32(Phase),S.BrokenDoor,int32(S.Brace),S.BraceBlows,S.FitTime,Why); }
		Phase=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
	};
	auto Photo=[](const TCHAR* Name){
		FString Dir;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Dir) && !Dir.IsEmpty())
			FScreenshotRequest::RequestScreenshot(Dir / Name,true,false);
	};
	auto Next=[&](EProbe P){Phase=P;Since=Now;};
	auto Aim=[&](const FMark& Mark){
		const auto D=Mark.Aim-FVector(Clerk->Pos.X,Clerk->FloorY+Clerk->Eye,Clerk->Pos.Z);
		Clerk->Yaw=FMath::Atan2(-D.X,-D.Z); Clerk->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
	};
	if(!S.Threats || Now-Since>16.)
	{
		const FString Detail=FString::Printf(TEXT("Timeout: use down %d, socket %d, occupied %d, prompt %s"),
			S47Keys::Down(PC,TEXT("use")),S.AtBraceSocket(),S.DoorwayOccupied(),*Prompt());
		End(false,*Detail); return;
	}
	switch(Phase)
	{
	case EProbe::Breach:
		if(!S.Shut(Door)) { Aim(Frame); if(Prompt().Contains(Door==0 ? TEXT("Drop the bar") : TEXT("Lower the service shutter"))) Clerk->OnUse(TEXT("midnight:station")); return; }
		S.Alien.At=Outside; S.HuntPath.Reset(); Next(EProbe::Loose); break;
	case EProbe::Loose:
		if(S.BrokenDoor!=Door) break;
		if(S.Shut(Door) || S.Brace!=FState::EBrace::Loose || !S.SpareSlat.IsValid()) { End(false,TEXT("Broken entry lacked a real fallen slat or remained sealed.")); return; }
		// Move only the starting positions for the interaction. The strikes and doorway state come from the live tracker.
		S.Alien.At=FarSide; S.HuntPath.Reset();
		Clerk->Place(Frame.Stand.X,Frame.Stand.Z,0.); Next(EProbe::PickUp); break;
	case EProbe::PickUp:
		Aim(S.SlatMark());
		if(Prompt().Contains(TEXT("Pick up fallen")))
		{
			if(!SawLoose) { SawLoose=true; Photo(TEXT("fallen-packing-slat.png")); break; }
			Clerk->OnUse(TEXT("midnight:station")); if(S.Hand==EHand::BraceSlat) Next(EProbe::Start);
		}
		break;
	case EProbe::Start: case EProbe::Resume:
		Aim(Frame);
		if(Prompt().Contains(TEXT("Hold use")))
		{
			// The walker starts fitting when the controller consumes the simulated press.
			Press(true);
			Next(Phase==EProbe::Start ? EProbe::Release : EProbe::Finish);
		}
		break;
	case EProbe::Release:
		if(S.FitTime>.34 && !Released) { Press(false); Released=true; }
		if(Released && S.Brace==FState::EBrace::Carried)
		{
			if(S.Shut(Door) || S.FittedBraces!=0 || S.Hand!=EHand::BraceSlat) { End(false,TEXT("Released input consumed the plank or sealed the door.")); return; }
			Next(EProbe::Resume);
		}
		break;
	case EProbe::Finish:
		if(S.Brace==FState::EBrace::Fastened)
		{
			Press(false);
			if(!SawRepair)
			{
				if(Door==1)
				{
					if(ClosedAt==0.) ClosedAt=Now;
					if(Now-ClosedAt<S47GasBayDoor::Travel+.15) break;
					const bool Blocked=S.M->Web->Colliders().ContainsByPredicate([](const FS47Rect& R){return R.bEnabled && R.Id==TEXT("door:gasBay");});
					if(!Blocked) { End(false,TEXT("The braced shutter did not block the opening.")); return; }
				}
				SawRepair=true; Photo(TEXT("repaired-entry.png")); break;
			}
			if(!S.Shut(Door) || S.Hand!=EHand::Empty || !S.SpareSlat.IsValid() || !S.SpareSlat->IsVisible() || S.FittedBraces!=1)
			{ End(false,TEXT("A completed brace did not hold the actual front door.")); return; }
			if(FParse::Param(FCommandLine::Get(),TEXT("S47MidnightBraceEscape")))
			{
				Clerk->Place(Outside.X,Outside.Y,0.);
				Next(EProbe::ReleaseOutside); return;
			}
			S.Alien.At=Outside; S.HuntPath.Reset(); Next(EProbe::Knock);
		}
		break;
	case EProbe::ReleaseOutside:
		Aim(Frame);
		if(UsedRelease)
		{
			if(S.Shut(Door) || S.Brace!=FState::EBrace::Loose) break;
			Press(false);
			const FVector2D ToBay=BayInside-XZ(Clerk->Pos);
			if(ToBay.Size()>.25)
			{
				Clerk->Yaw=FMath::Atan2(-ToBay.X,-ToBay.Y);
				Clerk->Pitch=-.06;
				Clerk->TestMove=FVector2D(0.,-.8);
				break;
			}
			End(true,TEXT("breach, fallen slat, interrupted and completed repair; outside clerk lifted temporary brace and reopened exit, then walked through the shutter"));
			return;
		}
		if(Prompt().Contains(TEXT("Lift temporary brace")))
		{
			Clerk->TestMove.Reset();
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche brace: outside release in reach at %s, %.2f m from the yard approach"),
				*Clerk->Pos.ToString(),FVector2D::Distance(XZ(Clerk->Pos),Outside));
			UsedRelease=true; Press(true);
		}
		else
		{
			// The tracker waits out in the yard. A clerk standing there must approach
			// the release normally, without stepping into the closed shutter.
			const double Gap=FVector2D::Distance(XZ(Clerk->Pos),XZ(Frame.Aim));
			if(Gap>.95) Clerk->TestMove=FVector2D(0.,-.75);
			else Clerk->TestMove.Reset();
		}
		break;
	case EProbe::Knock:
		if(S.BraceBlows==1 && !S.Shut(Door)) { End(false,TEXT("The first blow bypassed the brace.")); return; }
		if(S.Brace==FState::EBrace::Spent)
			End(S.BraceBlows==2 && !S.Shut(Door) && S.FittedBraces==1,TEXT("breach, interrupted fitting preserved material, one repair, two tracker impacts, reopened entry"));
		break;
	case EProbe::Done:
	default: break;
	}
}

void FS47MidnightStation::ProbeBackroomHuntForTest(double Dt)
{
	auto& S=*State;
	auto* P=S.M->Player.Get();
	static int32 Phase=0, Waypoint=0;
	static double Started=0., Travel=0.;
	static bool SawRearPassage=false, BrokeSight=false;
	static FVector2D Last;
	const FVector2D Here=XZ(P->Pos);
	const double Now=FPlatformTime::Seconds();
	// Six real tickets start the usual hunt. Only the initial encounter is positioned for repeatability (D328: updated for D301 west-wing backrooms).
	if(Phase==0)
	{
		const FVector2D StartClerk(7968.80,2075.85), ClearOfLeaf(1e6,1e6);
		if(!S.Backrooms.IsOpen(2)) S.Backrooms.SetDoor(2,true,ClearOfLeaf,TOptional<FVector2D>(),false);
		if(!S.Backrooms.IsOpen(4)) S.Backrooms.SetDoor(4,true,ClearOfLeaf,TOptional<FVector2D>(),false);
		S.Alien.At={7974.40,2075.85}; S.Alien.Yaw=180.;
		S.Alien.Draw(P,false);
		S.HuntPath.Reset(); S.HasLast=false; S.Repath=0.;
		P->Place(StartClerk.X,StartClerk.Y,180.);
		P->SetCrouch(false); S.PreviousPlayer=XZ(P->Pos); Last=S.PreviousPlayer;
		Started=Now; Phase=1; return;
	}
	auto End=[&](bool Pass,const TCHAR* Detail)
	{
		P->TestMove.Reset(); P->bTestRun=false; P->SetCrouch(false);
		if(Pass) { UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight PASS: backroom tracker saw clerk, entered stockroom and lost sight during north exit; %.2f metres, %d health"),Travel,S.ClerkHealth); }
		else { UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: backroom hunt %s phase %d leg %d pos %.2f,%.2f hunter %.2f,%.2f last %d lost %d"),Detail,Phase,Waypoint,Here.X,Here.Y,S.Alien.At.X,S.Alien.At.Y,S.HasLast,BrokeSight); }
		Phase=3; FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);
	};
	if(Phase==3) return;
	const double Delta=FVector2D::Distance(Here,Last); Last=Here; Travel+=Delta;
	if(Delta>1.6 || Now-Started>27. || !HuntActive() || S.ClerkHealth<=0) { End(false,TEXT("clerk failed to exit on foot")); return; }
	if(Phase==1)
	{
		if(!S.HasLast)
		{
			static double NextTrace=0.;
			if(Now>=NextTrace)
			{
				const double Floor=P->GroundAt(S.Alien.At.X,S.Alien.At.Y,ShopFloor);
				FHitResult Hit;
				const FVector Eye=S47Three::ToUE(S.Alien.At.X,Floor+1.55,S.Alien.At.Y);
				const bool Blocked=S.VisibleHit(Eye,P->EyeUE(),Hit,true);
				UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche backroom sight: target %.2f/%.2f camera %s hunter %s yaw %.0f floor %.2f blocked %d by %s at %.0f cm, last %d goal %s"),Here.X,Here.Y,*P->EyeUE().ToCompactString(),*S.Alien.At.ToString(),S.Alien.Yaw,Floor,Blocked,*GetNameSafe(Hit.GetComponent()),Hit.Distance,S.HasLast,*S.HuntGoal.ToString());
				NextTrace=Now+1.;
			}
			return;
		}
		FString Folder;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder) && Folder.StartsWith(TEXT("/tmp/")))
			FScreenshotRequest::RequestScreenshot(Folder/TEXT("tracker-service-passage.png"),true,false);
		Phase=2;
	}
	// Leave through the stockroom receiving doorway and turn immediately south along its outside west masonry wall.
	const FVector2D Route[]={{7968.80,2075.85},{7964.80,2075.95},{7964.60,2073.00},{7963.60,2071.00}};
	SawRearPassage |= S.Alien.At.X>7965.80 && S.Alien.At.X<7972.80 && S.Alien.At.Y>=2074.0 && S.Alien.At.Y<=2077.6;
	const double Floor=P->GroundAt(S.Alien.At.X,S.Alien.At.Y,ShopFloor);
	const FVector Eye=S47Three::ToUE(S.Alien.At.X,Floor+1.55,S.Alien.At.Y);
	FHitResult Cover;
	if(!BrokeSight && SawRearPassage && S.Lost>0. && S.VisibleHit(Eye,P->EyeUE(),Cover,true)
		&& Cover.GetComponent() && Cover.Distance+15.<FVector::Dist(Eye,P->EyeUE()))
	{
		BrokeSight=true;
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche rear pursuit: clerk %s hunter %s sight blocked by %s at %.0f cm, lost %.2f s"),
			*Here.ToString(),*S.Alien.At.ToString(),*GetNameSafe(Cover.GetComponent()),Cover.Distance,S.Lost);
		FString Folder;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder) && Folder.StartsWith(TEXT("/tmp/")))
			FScreenshotRequest::RequestScreenshot(Folder/TEXT("tracker-yard-cover.png"),true,false);
	}
	if(Waypoint<UE_ARRAY_COUNT(Route) && FVector2D::Distance(Here,Route[Waypoint])<.10)
	{
		// D320 diagnosis: what the hunter's eye line meets at each waypoint (D318 to D320 never lost sight here; d294 lost it to a yard mesh)
		FHitResult Line;
		const bool LineBlocked=S.VisibleHit(Eye,P->EyeUE(),Line,true);
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche rear pursuit: waypoint %d clerk %s tracker %s rear %d sight break %d lost %.2f; sees %d, eye line %s by %s at %.0f of %.0f cm, shut back door %d, hunter yaw %.0f"),
			Waypoint,*Here.ToString(),*S.Alien.At.ToString(),SawRearPassage,BrokeSight,S.Lost,S.SeesClerk(0,Eye),LineBlocked ? TEXT("blocked") : TEXT("clear"),
			*GetNameSafe(Line.GetComponent()),Line.Distance,FVector::Dist(Eye,P->EyeUE()),S.Backrooms.ShutDoorBetween(S.Alien.At,Here),S.Alien.Yaw);
		++Waypoint;
	}
	if(Waypoint==UE_ARRAY_COUNT(Route)) {End(SawRearPassage && BrokeSight && Travel>8.,TEXT("missing pursuit or sight break"));return;}
	const FVector2D D=Route[Waypoint]-Here;
	P->Yaw=FMath::Atan2(-D.X,-D.Y); P->Pitch=-.03;
	P->bTestRun=Waypoint<4;
	const double Speed=P->Speed*(P->bTestRun?1.6:1.);
	P->TestMove=FVector2D(0,-FMath::Clamp(D.Size()/(FMath::Max(.012,Dt)*Speed),.10,1.));
}

// s47.caliche.HideRooms routes (8 Dec), night 1 hunt. The clerk crouches still in washroom 1 with its door shut; the hunter
// is put in the shop by the restroom hall and sent to check that washroom. The rolls are fixed so the route is repeatable:
// it always tries the door, and (latched) the latch never gives, so it knocks five times and moves on.
// Latched: the hall door is left shut (the hunter opens it on its way), the clerk latches from inside with the real door
// prompt, survives the hunt unhurt after at least one knock, then lifts the latch and opens the door with one press.
// Unlatched: the hall door is open, the washroom door only shut; the hunter opens it and finds the clerk.
void FS47MidnightStation::ProbeHideForTest(double Dt,bool bLatch)
{
	auto& S=*State;
	auto* P=S.M->Player.Get();
	static int32 Phase=0;
	static double Started=0.;
	static int32 HealthBefore=100;
	// TAKE-FX (-S47MidnightTakeFxTest, route take-fx): the unlatched route goes on past the find: the find's grab plays, then the clerk is
	// struck down and the taking plays to its white; the stages, their times, the white and the held closing sheet are checked, with
	// pictures at the grab's pillar and the taking's peak.
	static const bool TakeFxProof=FParse::Param(FCommandLine::Get(),TEXT("S47MidnightTakeFxTest"));
	static int32 TakeShots=0;
	static FString GrabStages;
	static bool bGrabLift=false;
	static int32 HeldFrames=0;
	const double Now=FPlatformTime::Seconds();
	const FVector2D Hiding(7969.30,2067.30);
	auto End=[&](bool Pass,const FString& Detail)
	{
		P->TestMove.Reset(); P->SetCrouch(false);
		S.HideTryRollForTest.Reset(); S.HideBreakRollForTest.Reset();
		if(Pass && TakeFxProof) { UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight take fx PASS: %s"),*Detail); }
		else if(Pass) { UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight hide PASS: %s"),*Detail); }
		else { UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: hide %s (phase %d, hunter %.2f,%.2f, queue %d, knocks %d, held %d, broken %d, found %d, health %d, opened %d, last sight %.1f s ago, checks wc1 %d)"),
			*Detail,Phase,S.Alien.At.X,S.Alien.At.Y,S.HideQueue.Num(),S.HideKnocksHeard,S.HideHeld,S.HideBroken,S.HideFound,S.ClerkHealth,S.HideOpened,S.HideNow-S.LastSightAt,S.HideChecks[0]); }
		Phase=9; FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);
	};
	if(Phase==9) return;
	if(Phase>=6)
	{
		using namespace S47MidnightTakeFx;
		const auto Shot=[&](const TCHAR* Name)
		{
			FString Dir;
			if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Dir) && Dir.StartsWith(TEXT("/tmp/"))) FScreenshotRequest::RequestScreenshot(Dir/Name,true,false);
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight take fx: picture %s at %.2f s (%s)"),Name,S.TakeFx.Age(),KindId(S.TakeFx.Kind()));
		};
		if(Phase==6)
		{
			// the find's grab: its pillar (a picture), then on to the taking; a hunter's strike in between may raise it itself
			S.HuntTime=FMath::Max(S.HuntTime,12.);
			if(S.TakeFx.Busy() && S.TakeFx.Kind()==EKind::Grab && TakeShots==0 && S.TakeFx.Age()>=PillarAt(EKind::Grab)+.25)
			{
				Shot(TEXT("take-fx-grab.png")); ++TakeShots; bGrabLift=S.TakeFx.LiftShownForTest() || S47Fx::Off();
				GrabStages=S.TakeFx.StagesForTest();
			}
			const bool bTaking=S.Caught || (S.TakeFx.Busy() && S.TakeFx.Kind()==EKind::Taken);
			if(!bTaking && (Now-Started<4.5 || TakeShots==0) && Now-Started<9.) return;
			if(TakeShots==0) { End(false,TEXT("take fx: the find's grab never reached its pillar")); return; }
			if(!S.Caught) S.Strike(FMath::Max(1,S.ClerkHealth),TEXT("Test contact."));
			if(!S.Caught) { End(false,TEXT("take fx: the test strike did not take the clerk")); return; }
			if(!S.TakeFx.Busy() || S.TakeFx.Kind()!=EKind::Taken) { End(false,TEXT("take fx: the clerk went down in the back and no taking played")); return; }
			Started=Now; Phase=7; return;
		}
		if(Phase==7)
		{
			// the taking: the sheet held while it runs (this probe runs only in the hunt: a closing sheet first fails the route in
			// S47MidnightTest), a picture at its peak and in its white, then its cut
			if(S.Caught && S.TakeFx.Busy()) ++HeldFrames;
			if(TakeShots==1 && S.TakeFx.Busy() && S.TakeFx.Age()>=PillarAt(EKind::Taken)+.8) { Shot(TEXT("take-fx-peak.png")); ++TakeShots; }
			if(TakeShots==2 && S.TakeFx.Busy() && S.TakeFx.Age()>=4.5) { Shot(TEXT("take-fx-white.png")); ++TakeShots; }
			if(!S.TakeFx.CutForTest()) { if(Now-Started>9.) End(false,TEXT("take fx: the taking never reached its cut")); return; }
			const FString Stages=S.TakeFx.StagesForTest();
			const auto At=[&Stages](const TCHAR* Stage)->double
			{
				const int32 I=Stages.Find(FString(Stage)+TEXT("@"));
				return I==INDEX_NONE ? -1. : FCString::Atod(*Stages.Mid(I+FCString::Strlen(Stage)+1,5));
			};
			// (raised from the grab into the taking's pillar: its own strobe may be behind it; the pillar, the white and the cut are not)
			const double Pillar=At(TEXT("pillar")), White=At(TEXT("white")), Cut=At(TEXT("cut"));
			const bool bTimes=Pillar>=0 && White>Pillar && Cut>White && FMath::Abs(White-EndAt(EKind::Taken))<.15 && FMath::Abs(Cut-4.4)<.15;
			const bool bGrab=GrabStages.Contains(TEXT("strobe@")) && GrabStages.Contains(TEXT("pillar@"));
			const bool bHeldSheet=HeldFrames>=30; // (4.8 s at 45 frames a second is some 200)
			if(!bTimes || !bGrab || S.TakeFx.PeakBleachForTest()<.99 || !bHeldSheet || !bGrabLift)
			{
				End(false,FString::Printf(TEXT("take fx: grab [%s], taking [%s], white %.2f, sheet held %d frames, craft rig shown %d"),*GrabStages,*Stages,S.TakeFx.PeakBleachForTest(),HeldFrames,bGrabLift));
				return;
			}
			End(true,FString::Printf(TEXT("found in washroom 1: grab [%s]; struck down: taking [%s], white %.2f, closing sheet held %d frames to the cut, %d pictures"),
				*GrabStages,*Stages,S.TakeFx.PeakBleachForTest(),HeldFrames,TakeShots));
		}
		return;
	}
	// Look at the middle of washroom 1's door from wherever the eye is now (the walker turns the camera on its next frame).
	const auto AimAtDoor=[&]()
	{
		const FVector Eye=S47Three::ToThree(P->EyeUE());
		const FVector2D D=FS47MidnightBackrooms::DoorCentre(0)-FVector2D(Eye.X,Eye.Z);
		P->Yaw=FMath::Atan2(-D.X,-D.Y); P->Pitch=FMath::Atan2(ShopFloor+1.07-Eye.Y,D.Size());
	};
	if(Phase==0)
	{
		if(!S.HideActive()) { End(false,TEXT("switch off or shared shift")); return; }
		S.HideTryRollForTest=0.; S.HideBreakRollForTest=.999;
		if(S.Backrooms.IsOpen(3)!=!bLatch) S.Backrooms.SetDoor(3,!bLatch,XZ(P->Pos),TOptional<FVector2D>());
		// Into washroom 1, clear of the door's swing, facing the door; then shut it from inside.
		P->Place(Hiding.X,Hiding.Y,-UE_HALF_PI); P->Pitch=0.;
		S.PreviousPlayer=Hiding;
		if(!S.Backrooms.IsOpen(0)) S.Backrooms.SetDoor(0,true,Hiding,TOptional<FVector2D>());
		if(!S.Backrooms.SetDoor(0,false,Hiding,TOptional<FVector2D>()) || S.Backrooms.IsOpen(0)) { End(false,TEXT("could not shut washroom 1 from inside")); return; }
		if(FS47MidnightBackrooms::HideRoomAt(XZ(P->Pos))!=0) { End(false,TEXT("clerk not inside washroom 1")); return; }
		Phase=1; return;
	}
	if(Phase==1) { AimAtDoor(); Phase=2; return; }
	if(Phase==2)
	{
		// The real prompt and Use at the door.
		const FString Prompt=S.Backrooms.DoorPrompt();
		if(bLatch)
		{
			if(Prompt!=TEXT("Latch washroom door")) { End(false,FString::Printf(TEXT("inside prompt was '%s'"),*Prompt)); return; }
			S.Backrooms.UseDoor(TOptional<FVector2D>());
			if(!S.Backrooms.Latched(0,XZ(P->Pos))) { End(false,TEXT("Use did not latch washroom 1")); return; }
		}
		P->SetCrouch(true); P->TestMove=FVector2D::ZeroVector;
		S.Alien.At={7977.96,2067.55}; S.Alien.Draw(P,false); // an aisle seed of the hunter's paths, in the shop by the restroom hall
		S.HuntPath.Reset(); S.HasLast=false; S.Lost=0.; S.Repath=0.; S.ListenForBell=0.; S.InspectVent=false;
		S.ClearHide(true); S.HideQueue={0}; S.HideFromOut=true;
		S.HuntTime=FMath::Min(S.HuntTime,16.);
		Started=Now; HealthBefore=S.ClerkHealth; Phase=3;
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hide route: clerk in washroom 1 (%s), hall door %s, hunter at %.2f,%.2f, %.0f s left, a shut door between them %d, sees the clerk %d"),
			bLatch?TEXT("latched"):TEXT("shut"),S.Backrooms.IsOpen(3)?TEXT("open"):TEXT("shut"),S.Alien.At.X,S.Alien.At.Y,S.HuntTime,
			S.Backrooms.ShutDoorBetween(S.Alien.At,XZ(P->Pos)),
			S.SeesClerk(0,S47Three::ToUE(S.Alien.At.X,P->GroundAt(S.Alien.At.X,S.Alien.At.Y,ShopFloor)+1.55,S.Alien.At.Y)));
		return;
	}
	if(FVector2D::Distance(XZ(P->Pos),Hiding)>.25) { End(false,TEXT("the clerk moved")); return; }
	if(Now-Started>30.) { End(false,TEXT("timed out")); return; }
	if(Phase==3 && !bLatch)
	{
		if(S.HideFound>0 && S.HasLast && S.Backrooms.IsOpen(0) && S.HideOpened>0 && TakeFxProof)
		{
			// TAKE-FX: the find started the grab (the light through the door behind the hunter)
			if(!S47MidnightTakeFx::On() || !S.TakeFx.Busy() || S.TakeFx.Kind()==S47MidnightTakeFx::EKind::Near) { End(false,TEXT("take fx: the find did not start the grab")); return; }
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche take fx route: found after %.1f s, grab running %.2f s, loose %d"),Now-Started,S.TakeFx.Age(),S.TakeFx.LooseForTest());
			Started=Now; TakeShots=0; GrabStages.Reset(); bGrabLift=false; HeldFrames=0; Phase=6; return;
		}
		if(S.HideFound>0 && S.HasLast && S.Backrooms.IsOpen(0) && S.HideOpened>0)
		{
			End(true,FString::Printf(TEXT("unlatched washroom opened and clerk found after %.1f s, %d knocks"),Now-Started,S.HideKnocksHeard));
			return;
		}
		if(!HuntActive()) End(false,TEXT("hunt ended without finding the clerk behind a shut door"));
		return;
	}
	if(Phase==3)
	{
		if(S.HideBroken>0 || S.Backrooms.IsOpen(0) || S.ClerkHealth<HealthBefore) { End(false,TEXT("the latch did not hold")); return; }
		if(HuntActive()) return;
		if(S.HideKnocksHeard<1 || S.Caught) { End(false,TEXT("hunt ended without a knock")); return; }
		P->SetCrouch(false); Started=Now; Phase=4; return;
	}
	if(Phase==4) { if(Now-Started>.7) { AimAtDoor(); Phase=5; } return; }
	if(Phase==5)
	{
		// The clerk can always leave: one press lifts the latch and opens the door.
		const FString Prompt=S.Backrooms.DoorPrompt();
		if(Prompt!=TEXT("Unlatch and open washroom door")) { End(false,FString::Printf(TEXT("latched prompt was '%s'"),*Prompt)); return; }
		S.Backrooms.UseDoor(TOptional<FVector2D>());
		if(!S.Backrooms.IsOpen(0)) { End(false,TEXT("one press did not open the latched door")); return; }
		End(true,FString::Printf(TEXT("latched washroom held through %d knocks (%d held, 0 broken), clerk unhurt at %d, one press opened it"),
			S.HideKnocksHeard,S.HideHeld,S.ClerkHealth));
	}
}

void FS47MidnightStation::ProbeTallClerkForTest(bool Provoke)
{
	auto& S=*State;
	auto* Clerk=S.M->Player.Get();
	enum class EProbe { Reset, WaitForDoor, TakeItem, Witness, React, ObserveResult, Done };
	static EProbe Stage=EProbe::Reset;
	static int32 Health=0, Ammo=0;
	static const double Start=FPlatformTime::Seconds();
	static double RestoreAt=0.;
	const double Now=FPlatformTime::Seconds();
	auto End=[&](bool Ok,const TCHAR* Detail)
	{
		Stage=EProbe::Done;
		if(Ok) { UE_LOG(LogTemp,Display,TEXT("S47 Midnight tall-clerk PASS: %s"),Detail); }
		else { UE_LOG(LogTemp,Error,TEXT("S47 Midnight tall-clerk FAIL: %s"),Detail); }
		FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
	};
	if(Stage==EProbe::Done) return;
	if(Now-Start>45.) { End(false,TEXT("Timed out after the first real receipt")); return; }
	auto Aim=[&](FVector2D At,FVector Target)
	{
		if(FVector2D::Distance(XZ(Clerk->Pos),At)>.045) Clerk->Place(At.X,At.Y,0.);
		const FVector D=S47Three::ToUE(Target)-Clerk->EyeUE();
		Clerk->Yaw=FMath::Atan2(-D.X,-D.Y); Clerk->Pitch=FMath::Atan2(D.Z,FVector2D(D.X,D.Y).Size());
		return D.GetSafeNormal().Dot(Clerk->ForwardUE())>.995;
	};
	const FVector2D Stand(7980.42,2068.48);
	switch(Stage)
	{
	case EProbe::Reset:
		if(!S.CircuitOut || S.Double!=FState::EDouble::Armed || S.HasDouble() || S.bExtraScheduled)
			{ End(false,TEXT("Unrestored circuit, scheduled payroll or early double disagreed with fixture")); return; }
		if (S47Keys::UseGate().Recent(TEXT("use:midnight:station"),Now,S47Keys::UseDebounce())) return;
		Health=S.ClerkHealth; Ammo=Rounds();
		if(Aim(XZ(Breaker.Stand),Breaker.Aim) && Prompt().Contains(TEXT("Reset")) && Clerk->OnUse)
		{
			Clerk->OnUse(TEXT("midnight:station"));
			if(S.CircuitOut || S.Double!=FState::EDouble::Waiting || S.HasDouble()) { End(false,TEXT("Reset did not arm the delayed door")); return; }
			RestoreAt=Clerk->GetWorld()->GetTimeSeconds(); Stage=EProbe::WaitForDoor;
		}
		break;
	case EProbe::WaitForDoor:
		if(!S.HasDouble()) break;
		if(S.Double!=FState::EDouble::Watching || Clerk->GetWorld()->GetTimeSeconds()-RestoreAt<.89 || S.DoubleRoute.Num() || S.TallClerk.Stature<1.20)
			{ End(false,TEXT("The entrance or visible tall employee fired before the one-second delay")); return; }
		Stage=Provoke?EProbe::TakeItem:EProbe::Witness; break;
	case EProbe::TakeItem:
		if(Aim(XZ(SidearmMark.Stand),SidearmMark.Aim) && SidearmInReach() && Clerk->OnUse)
		{
			Clerk->OnUse(TEXT("midnight:station"));
			if(!Armed()) { End(false,TEXT("Could not pick up the station sidearm")); return; }
			Stage=EProbe::Witness;
		}
		break;
	case EProbe::Witness:
		if(Aim(Stand,{S.TallClerk.At.X,ShopFloor+1.87,S.TallClerk.At.Y}) && S.SawDouble)
		{
			if(!S.TallClerk.At.Equals(S.DoubleHome,.005) || S.ClerkHealth!=Health || S.RousedDouble)
				{ End(false,TEXT("Standing witness moved or struck without provocation")); return; }
			FString ShotDir;
			if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),ShotDir))
				FScreenshotRequest::RequestScreenshot(ShotDir / TEXT("generator-tall-uniform.png"),true,false);
			Stage=EProbe::React;
		}
		break;
	case EProbe::React:
		if(Provoke)
		{
			if(!S.AimHitsFigure(S.TallClerk)) break;
			S.M->Midnight->Fire();
			if(S.Double!=FState::EDouble::Rushing || !S.RousedDouble || Rounds()!=Ammo-1) { End(false,TEXT("Shot did not provoke the visible double")); return; }
		}
		else { Clerk->Yaw+=UE_PI; Clerk->Pitch=0.; }
		Stage=EProbe::ObserveResult; break;
	case EProbe::ObserveResult:
		if(S.Double!=FState::EDouble::Gone) break;
		if(S.HasDouble() || S.bExtraMet || PayrollCost()!=0 || !EventsReport().Contains(Provoke?TEXT("made contact"):TEXT("No transaction"))
			|| S.DoubleContact!=Provoke || (Provoke ? S.ClerkHealth>=Health : S.ClerkHealth!=Health))
			{ End(false,TEXT("Resolution changed a receipt, left a clerk behind or disagreed with the observed contact")); return; }
		if(ReturnNight(S.RosterNight,ContractEndingOn()))
		{
			// G-13 night 14: the tall figure waits behind the counter, there is no relief, and only a provoked one is a mark.
			if(StaffStruckTonight()!=Provoke || !S.DoubleHome.Equals(FState::DoubleCounterSpot(),.005) || S.ExpectedBadge)
				{ End(false,TEXT("Night 14: staff mark, counter spot or relief disagreed with the choice")); return; }
			End(true,Provoke?TEXT("night 14 counter clerk provoked, verified pursuit and injury, staff mark 1"):TEXT("night 14 counter clerk left alone, gone without contact, staff mark 0"));
			return;
		}
		End(true,Provoke?TEXT("restored circuit, waited for door, hit stationary clerk, verified pursuit and injury, one receipt"):TEXT("restored circuit, saw stationary clerk, left without contact, one receipt"));
		break;
	case EProbe::Done: break;
	}
}

void FS47MidnightStation::ProbeTurnForTest()
{
	// S1 TrueForm (-S47MidnightTransformTest, night 5): the first driver at the till is given the attendant's body and refused with two
	// tells proven. Watched from the till (pictures at 0.5 and 1.4 s), the form must stand over the skin and leave without contact;
	// then the skin is rolled up and thrown into the refuse container, and the closing report says so.
	auto& S=*State;
	auto* Clerk=S.M->Player.Get();
	enum class EProbe { Start, Turning, Leaving, Skin, Bin, Done };
	static EProbe Stage=EProbe::Start;
	static bool bEarlyShot=false;
	static int32 Health=0;
	static const double Began=FPlatformTime::Seconds();
	const double Now=FPlatformTime::Seconds();
	auto End=[&](bool Ok,const FString& Detail)
	{
		Stage=EProbe::Done;
		if(Ok) { UE_LOG(LogTemp,Display,TEXT("S47 Midnight transform PASS: %s"),*Detail); }
		else { UE_LOG(LogTemp,Error,TEXT("S47 Midnight transform FAIL: %s"),*Detail); }
		FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
	};
	auto Shot=[](const TCHAR* Name)
	{
		FString Dir;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Dir)) FScreenshotRequest::RequestScreenshot(Dir/(FString(Name)+TEXT(".png")),true,false);
	};
	auto Aim=[&](FVector2D At,FVector Target)
	{
		if(FVector2D::Distance(XZ(Clerk->Pos),At)>.045) Clerk->Place(At.X,At.Y,0.);
		const FVector D=S47Three::ToUE(Target)-Clerk->EyeUE();
		Clerk->Yaw=FMath::Atan2(-D.X,-D.Y); Clerk->Pitch=FMath::Atan2(D.Z,FVector2D(D.X,D.Y).Size());
		return D.GetSafeNormal().Dot(Clerk->ForwardUE())>.99;
	};
	if(Stage==EProbe::Done) return;
	if(Now-Began>90.) { End(false,TEXT("timed out")); return; }
	const FVector Head(AtTill.X,ShopFloor+1.55,AtTill.Y);
	switch(Stage)
	{
	case EProbe::Start:
		if(S.Visitor!=EVisitor::Waiting) return;
		if(S.RosterNight<S47MidnightTurn::FirstNight || !S47MidnightTurn::On()) { End(false,TEXT("needs night 5 or later and s47.caliche.TrueForm 1")); return; }
		MakeFigure(S.M->Web,S.Patron,0,false); S.ShopperRole=0; S.ShopperLook=INDEX_NONE; // LOCALS40
		S.Patron.At=AtTill; S.Patron.Yaw=90.; S.Patron.Draw(Clerk,false);
		Aim(XZ(Marks[0].Stand),Head);
		Health=S.ClerkHealth;
		S.DriverSpeech.Stop(); RemoveMapPacket(); S.RemoveTag(); S.Visitor=EVisitor::Leaving;
		if(TurnAtTill(S.RosterNight,1) || !TurnAtTill(S.RosterNight,2)) { End(false,TEXT("one proven tell turned, or two did not")); return; }
		Stage=EProbe::Turning; break;
	case EProbe::Turning:
		Aim(XZ(Marks[0].Stand),Head);
		if(!S.Turn.RevealedForTest())
		{
			if(!bEarlyShot && S.Turn.AgeForTest()>=.5) { bEarlyShot=true; Shot(TEXT("transform-0.5")); if(!S.Patron.Root.IsValid() && !S.Patron.Static.IsValid()) break; End(false,TEXT("the driver is still the station's patron")); }
			break;
		}
		if(S.Turn.AgeForTest()<.15) break;
		Shot(TEXT("transform-1.4"));
		if(S.Turn.FormForTest()!=S47MidnightTurn::EForm::Pascagoula || !S.Turn.ShellForTest() || !S.Turn.FormShownForTest() || ShopPowerOut())
			{ End(false,TEXT("after the dark: no Pascagoula form, no skin on the floor, or the shop left without power")); return; }
		// D319 (transform-gore, -S47MidnightGoreOn): the skin moment sprays through S2, and the clerk is not charged for it
		if(FS47MidnightGore::On() && (S.Gore.ClustersLeft()<1 || S.Gore.CleanupCents()!=0))
			{ End(false,FString::Printf(TEXT("the skin moment left %d patches of blood, charge %d cents"),S.Gore.ClustersLeft(),S.Gore.CleanupCents())); return; }
		if(FS47MidnightGore::On()) UE_LOG(LogTemp,Display,TEXT("S47 Midnight: transform gore, %d patches from the skin moment, no charge"),S.Gore.ClustersLeft());
		Stage=EProbe::Leaving; break;
	case EProbe::Leaving:
		if(S.Turn.Busy()) break;
		if(S.ClerkHealth!=Health || TurnHoldsQueue()) { End(false,TEXT("the form struck a clerk behind the counter, or kept the queue")); return; }
		Stage=EProbe::Skin; break;
	case EProbe::Skin:
	{
		const FVector2D Near=FState::DoubleSpot();
		if(Aim(Near,{AtTill.X,ShopFloor+.2,AtTill.Y-.45}) && Prompt()==TEXT("Roll up the empty skin") && Clerk->OnUse)
		{
			Clerk->OnUse(TEXT("midnight:station"));
			if(!S.Turn.Carrying() || HandsFreeForCarrier()) { End(false,TEXT("the skin was not taken up")); return; }
			Stage=EProbe::Bin;
		}
		break;
	}
	case EProbe::Bin:
	{
		const FVector Stand=S.AtBin(1.87,0,.04);
		// D320: the route jumps to the bin in a few frames; one press, one use (s47.input.UseDebounce) swallowed the throw 68 ms after the roll-up
		if (S47Keys::UseGate().Recent(TEXT("use:midnight:station"),Now,S47Keys::UseDebounce())) { Aim(XZ(Stand),S.AtBin(.42,.95,0)); break; }
		if(Aim(XZ(Stand),S.AtBin(.42,.95,0)) && Prompt().StartsWith(TEXT("Throw the skin")) && Clerk->OnUse)
		{
			Clerk->OnUse(TEXT("midnight:station"));
			if(S.Turn.Carrying() || S.Turn.ShellLeft() || !EventsReport().Contains(TEXT("empty skin"))) { End(false,TEXT("the skin did not reach the refuse container or the report")); return; }
			End(true,TEXT("night 5 attendant refused with two tells turned into pascagoula at the till, skin carried out, no contact"));
		}
		break;
	}
	case EProbe::Done: break;
	}
}

void FS47MidnightStation::StrikeForTest(int32 Damage) { State->Strike(Damage,TEXT("Test contact.")); }

// S2 GORE route (-S47MidnightGoreTest, night 1 hunt): shoot a copy and a local at the till, take two strikes from the tracker, walk
// the bleeding clerk so the trail is laid, mop half the patches and read the closing line. Ends on a PASS line.
void FS47MidnightStation::ProbeGoreForTest()
{
	auto& S=*State;
	enum class EProbe { Shots, Struck, Walk, Water, Mop, Carry, Pile, Done }; // (Pile: BINPILE)
	static EProbe Phase=EProbe::Shots;
	static double Since=FPlatformTime::Seconds();
	static int32 WalkStep=0, CarryStep=0, BodiesBefore=0, WaterStep=0, WaterPatch=0;
	static bool bWaterAtPatch=false;
	static double WaterUsedAt=-1e9;
	static FString WaterSaid;
	static FString MopPass;
	const double Now=FPlatformTime::Seconds();
	auto Fail=[&](const FString& Reason)
	{
		UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: gore phase %d health %d clusters %d marks %d trail %d: %s"),
			int32(Phase),S.ClerkHealth,S.Gore.ClustersLeft(),S.Gore.MarksForTest(),S.Gore.TrailDropsForTest(),*Reason);
		Phase=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,1);
	};
	if(Phase==EProbe::Done) return;
	if(!FS47MidnightGore::On()) { Fail(TEXT("s47.caliche.Gore is off")); return; }
	if(Now-Since>40.) { Fail(TEXT("Timed out")); return; }
	switch(Phase)
	{
		case EProbe::Shots:
		{
			const FVector Eye(S.M->Player->Pos.X,S.M->Player->FloorY+S.M->Player->Eye,S.M->Player->Pos.Z);
			S.Gore.CustomerShot(true,AtTill,ShopFloor,90.,2,Eye);
			S.Gore.CustomerShot(false,AtTill+FVector2D(.4,.3),ShopFloor,90.,3,Eye);
			if(S.Gore.ClustersLeft()<1 || S.Gore.MarksForTest()<4) { Fail(TEXT("Shots at the till left no blood")); return; }
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: gore route shots, clusters %d marks %d bodies %d"),S.Gore.ClustersLeft(),S.Gore.MarksForTest(),S.Gore.BodiesLeft());
			Phase=EProbe::Struck; Since=Now;
			break;
		}
		case EProbe::Struck:
			// the tracker's own strikes when it reaches the clerk; after 12 s without them, one forced strike down to 45
			if(S.ClerkHealth>=FS47MidnightGore::BleedBelow && Now-Since>12.) S.Strike(FMath::Max(1,S.ClerkHealth-45),TEXT("Test contact."));
			if(S.ClerkHealth>=FS47MidnightGore::BleedBelow) return;
			if(S.ClerkHealth<=0) { Fail(TEXT("The clerk went down before the trail")); return; }
			Phase=EProbe::Walk; Since=Now; WalkStep=0;
			S.TrackerRecovery=30.; // the tracker stands back while the route reads the blood
			break;
		case EProbe::Walk:
		{
			const FVector2D Route[]={XZ(Marks[6].Stand),DoorInside,AtTill,ShelfVisit,ReserveVisit,XZ(Marks[2].Stand)};
			if(WalkStep<UE_ARRAY_COUNT(Route)) { S.M->Player->Place(Route[WalkStep].X,Route[WalkStep].Y,0.); ++WalkStep; return; }
			if(S.Gore.TrailDropsForTest()<2) { Fail(TEXT("A bleeding clerk left no trail")); return; }
			FVector2D Smell;
			if(!S.Gore.Scent(DoorOutside,Smell) && !S.Gore.Scent(AtTill,Smell)) { Fail(TEXT("The trail cannot be followed")); return; }
			// PLAY-1208 (s47.caliche.MopWater, gore-carry): three patches mopped for real first
			Phase=FS47MidnightGore::MopWaterOn() ? EProbe::Water : EProbe::Mop; Since=Now; WaterStep=0; WaterPatch=0; bWaterAtPatch=false; WaterUsedAt=-1e9;
			break;
		}
		case EProbe::Water:
		{
			// PLAY-1208: the mop off its hook, three patches by real mopping at the section stands (2.1 m apart, out of the till's
			// reach), the dirty line and prompt, the water changed at the janitor's sink, the clean line, the mop back on its hook
			auto* P=S.M->Player.Get();
			const auto AimAt=[&](const FVector& Target)
			{
				const FVector Eye(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
				const FVector2D D(Target.X-Eye.X,Target.Z-Eye.Z);
				P->Yaw=FMath::Atan2(-D.X,-D.Y); P->Pitch=FMath::Atan2(Target.Y-Eye.Y,FMath::Max(D.Size(),.01));
			};
			S.TrackerRecovery=FMath::Max(S.TrackerRecovery,20.); // the tracker stands back while the mop works
			// a player's next press: not inside the use gate's window after the last one (s47.input.UseDebounce)
			const bool bPressReady=Now-WaterUsedAt>=S47Keys::UseDebounce()+.06;
			const auto Said=[&]() { return FString::Printf(TEXT("prompt '%s', gore '%s', hand %d, threats %d, caught %d, at %.2f %.2f yaw %.2f pitch %.2f"),
				*Prompt(),*S.Gore.MopPrompt(XZ(P->Pos)),int32(S.Hand),S.Threats,int32(S.Caught),P->Pos.X,P->Pos.Z,P->Yaw,P->Pitch); };
			if(WaterStep==0)
			{
				const FVector Eye(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
				for(int32 I=0;I<3;++I) S.Gore.CustomerShot(false,XZ(SectionMarks[I].Stand),ShopFloor,90.,2,Eye);
				P->Place(IncidentMop.Stand.X,IncidentMop.Stand.Z,0.); AimAt(IncidentMop.Aim); WaterStep=1; Since=Now; return;
			}
			if(WaterStep==1)
			{
				if(Prompt()!=TEXT("Take the mop")) { if(Now-Since>3.) Fail(FString::Printf(TEXT("No mop on the hook: '%s'"),*Prompt())); return; }
				if(!Use() || S.Hand!=EHand::Mop) { Fail(TEXT("The mop did not come off the hook")); return; }
				WaterStep=2; bWaterAtPatch=false; WaterUsedAt=Now; Since=Now; return;
			}
			if(WaterStep==2)
			{
				if(S.Gore.MoppingForTest()) return; // stays on it, three seconds a patch (six with dirty water)
				if(WaterPatch>=3)
				{
					if(!S.Gore.MopWaterDirty() || S.Gore.PatchesOnWaterForTest()<FS47MidnightGore::PatchesPerBucket) { Fail(FString::Printf(TEXT("After three patches the water is not dirty (%d on it)"),S.Gore.PatchesOnWaterForTest())); return; }
					WaterSaid=S.Gore.MopPrompt(AtTill); // the patches by the till are still there
					P->Place(JanitorSink.Stand.X,JanitorSink.Stand.Z,0.); AimAt(JanitorSink.Aim); WaterStep=3; Since=Now; return;
				}
				// d320 run 1 failed here: put down at the stand facing yaw 0 (Place's), a frame after the mop came off the hook, the route
				// read the gore's own prompt and pressed. Now as a player: stood at the stand looking down at the blood half a metre toward
				// the shelf, the press only once the prompt shown is the mop's and the use gate would take it.
				const FMark& Spot=SectionMarks[WaterPatch];
				if(!bWaterAtPatch)
				{
					P->Place(Spot.Stand.X,Spot.Stand.Z,0.);
					const FVector2D Toward=(XZ(Spot.Aim)-XZ(Spot.Stand)).GetSafeNormal();
					AimAt(FVector(Spot.Stand.X+Toward.X*.5,ShopFloor,Spot.Stand.Z+Toward.Y*.5));
					bWaterAtPatch=true; Since=Now; return;
				}
				if(!Prompt().StartsWith(TEXT("Mop the blood")) || !bPressReady)
				{
					if(Now-Since>3.) Fail(FString::Printf(TEXT("No mop prompt at %s: %s"),FState::SectionLabel(WaterPatch),*Said()));
					return;
				}
				const FString Before=Said();
				if(!Use() || !S.Gore.MoppingForTest()) { Fail(FString::Printf(TEXT("Mopping did not start at %s with the mop prompt shown: before %s; after %s"),FState::SectionLabel(WaterPatch),*Before,*Said())); return; }
				UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: gore route mop water: mopping at %s (%s)"),FState::SectionLabel(WaterPatch),*Before);
				++WaterPatch; bWaterAtPatch=false; WaterUsedAt=Now; Since=Now; return;
			}
			if(WaterStep==3)
			{
				if(Prompt()!=TEXT("Change the mop water") || !bPressReady) { if(Now-Since>3.) Fail(FString::Printf(TEXT("No water change at the janitor's sink: %s"),*Said())); return; }
				if(!Use() || S.Gore.MopWaterDirty() || S.Gore.PatchesOnWaterForTest()!=0) { Fail(TEXT("The water stayed dirty at the janitor's sink")); return; }
				P->Place(IncidentMop.Stand.X,IncidentMop.Stand.Z,0.); AimAt(IncidentMop.Aim); WaterStep=4; WaterUsedAt=Now; Since=Now; return;
			}
			if(Prompt()!=TEXT("Hang up the mop") || !bPressReady) { if(Now-Since>3.) Fail(FString::Printf(TEXT("No hook for the mop: %s"),*Said())); return; }
			if(!Use() || S.Hand!=EHand::Empty) { Fail(TEXT("The mop did not go back on its hook")); return; }
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: gore route mop water: 3 patches mopped, prompt '%s', changed at the janitor's sink, clean"),*WaterSaid);
			if(!WaterSaid.Contains(TEXT("dirty water"))) { Fail(FString::Printf(TEXT("The dirty water did not show in the prompt: '%s'"),*WaterSaid)); return; }
			Phase=EProbe::Mop; Since=Now;
			break;
		}
		case EProbe::Mop:
		{
			const int32 Before=S.Gore.ClustersLeft(), Mop=Before/2;
			for(int32 I=0;I<Mop;++I) S.Gore.CleanOneForTest();
			const int32 Left=S.Gore.ClustersLeft();
			const FString Line=S.Gore.Report();
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: gore clusters left %d"),Left);
			// D319: only the patches from the shots at the till are charged, never more than MaxCleanupCents
			if(Left!=Before-Mop || Left<1 || GoreCleanupCents()!=FS47MidnightGore::CleanupCents(S.Gore.ChargedLeft()) || GoreCleanupCents()>FS47MidnightGore::MaxCleanupCents
				|| !Line.Contains(TEXT("left on the tile"))
				|| !ReviewShop(FString()).bBlood)
			{ Fail(FString::Printf(TEXT("Cleanup did not add up: before %d mopped %d left %d charge %d line '%s'"),Before,Mop,Left,GoreCleanupCents(),*Line)); return; }
			MopPass=FString::Printf(TEXT("S47 Midnight PASS: gore shots, strikes, trail %d drops, %d of %d patches mopped, charge %d cents"),
				S.Gore.TrailDropsForTest(),Mop,Before,GoreCleanupCents());
			// PLAY-1208 (s47.caliche.CarryBodies, -S47MidnightGoreCarry): one body rolled up, carried and thrown in the refuse container
			if(FS47MidnightGore::CarryBodiesOn()) { Phase=EProbe::Carry; CarryStep=0; Since=Now; break; }
			UE_LOG(LogS47MidnightStation,Display,TEXT("%s"),*MopPass);
			Phase=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,0);
			break;
		}
		case EProbe::Carry:
		{
			auto* P=S.M->Player.Get();
			const auto AimAt=[&](const FVector& Target)
			{
				const FVector Eye(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
				const FVector2D D(Target.X-Eye.X,Target.Z-Eye.Z);
				P->Yaw=FMath::Atan2(-D.X,-D.Y); P->Pitch=FMath::Atan2(Target.Y-Eye.Y,FMath::Max(D.Size(),.01));
			};
			const FVector BinAim=S.AtBin(.42,.95,0);
			if(CarryStep==0)
			{
				BodiesBefore=S.Gore.BodiesLeft();
				if(BodiesBefore<1) { Fail(TEXT("No body on the tile to carry out")); return; }
				const FVector2D Stand=AtTill+(DoorInside-AtTill).GetSafeNormal()*1.0;
				P->Place(Stand.X,Stand.Y,0.); AimAt(FVector(AtTill.X,ShopFloor+.2,AtTill.Y)); ++CarryStep; return;
			}
			if(CarryStep==1)
			{
				if(Prompt()!=TEXT("Roll up the body")) { if(Now-Since>3.) Fail(FString::Printf(TEXT("No roll-up prompt at the till: '%s'"),*Prompt())); return; }
				if(!Use() || !S.Gore.CarryingBody() || HandsFreeForCarrier()) { Fail(TEXT("The body did not come up")); return; }
				const FVector2D Stand=S.CopyApproach();
				P->Place(Stand.X,Stand.Y,0.); AimAt(BinAim); ++CarryStep; return;
			}
			if(Prompt()!=TEXT("Throw the body into the refuse container")) { if(Now-Since>6.) Fail(FString::Printf(TEXT("No throw prompt at the refuse container: '%s'"),*Prompt())); return; }
			if(!Use() || S.Gore.CarryingBody() || S.Gore.BodiesLeft()!=BodiesBefore-1 || S.Gore.BodiesCarriedOut()!=1 || !S.Gore.Report().Contains(TEXT("carried out")))
			{ Fail(FString::Printf(TEXT("The throw did not take the body: left %d of %d, out %d, line '%s'"),S.Gore.BodiesLeft(),BodiesBefore,S.Gore.BodiesCarriedOut(),*S.Gore.Report())); return; }
			UE_LOG(LogS47MidnightStation,Display,TEXT("%s; 1 body carried out to the refuse container, %d left on the tile%s"),*MopPass,S.Gore.BodiesLeft(),
				FS47MidnightGore::MopWaterOn() ? TEXT("; mop water dirty after 3 patches and changed at the janitor's sink") : TEXT(""));
			if(S.BinPile.Live()) { Phase=EProbe::Pile; Since=Now; break; } // BINPILE (-S47MidnightBinPileTest): four more, then the card and the truck
			Phase=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,0);
			break;
		}
		case EProbe::Pile:
		{
			// BINPILE: the bodies thrown one by one as the carry above, the lid read as StepBin poses it
			auto* P=S.M->Player.Get();
			S.TrackerRecovery=FMath::Max(S.TrackerRecovery,20.); // the tracker stands back while the bodies go out
			FS47MidnightBinPile::FProbe Hands;
			Hands.Prompt=[this] { return Prompt(); };
			Hands.Use=[this] { return Use(); };
			Hands.StandAndAim=[P](const FVector2D& Stand,const FVector& Target)
			{
				P->Place(Stand.X,Stand.Y,0.);
				const FVector Eye(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
				const FVector2D D(Target.X-Eye.X,Target.Z-Eye.Z);
				P->Yaw=FMath::Atan2(-D.X,-D.Y); P->Pitch=FMath::Atan2(Target.Y-Eye.Y,FMath::Max(D.Size(),.01));
			};
			Hands.LayBody=[&S,P](bool bCopy) { S.Gore.CustomerShot(bCopy,AtTill,ShopFloor,90.,1+int32(bCopy)*4,FVector(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z)); };
			Hands.LidAngle=[&S] { return S.LidAngle; };
			Hands.TillStand=AtTill+(DoorInside-AtTill).GetSafeNormal()*1.0; Hands.TillAim=FVector(AtTill.X,ShopFloor+.2,AtTill.Y);
			Hands.BinStand=S.CopyApproach(); Hands.BinAim=S.AtBin(.42,.95,0);
			FString Line;
			const int32 Result=S.BinPile.ProbeForTest(Hands,Line);
			if(Result<0) { Fail(TEXT("bin pile: ")+Line); return; }
			if(Result==0) return; // (the phase's 40 s above)
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight bin pile PASS: %s"),*Line);
			Phase=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,0);
			break;
		}
		case EProbe::Done: break;
	}
}

// DEATHANIM route (-S47MidnightDeathAnimTest -S47MidnightPlay1208=CarryBodies, night 1, Gore and DeathAnims at 1): the clerk takes up the
// station pistol and shoots the first driver at the till through Fire (the shift's ResolveVisit, Depart); if the shift is not serving
// yet, through Depart. Two more bodies fall the same way as Depart lays them, shot from the side and from behind. Each must land on the
// floor as the world has it (bones over the floor traced under them, hips and head low, S2's body hidden within 5 cm of the hips, a pool
// under each). Then every body is rolled up, carried and thrown into the refuse container (no figure left lying), and the tall clerk
// takes a shot through Fire and flinches. A PASS line.
void FS47MidnightStation::ProbeDeathAnimForTest()
{
	auto& S=*State;
	enum class EProbe { Arm, Shoot, Falling, Extra, ExtraFalling, Carry, Bin, Gone, Hit, Done };
	static EProbe Stage=EProbe::Arm;
	static double Since=0., Began=FPlatformTime::Seconds();
	static int32 Extra=0, Carried=0;
	static FString Fell, How;
	static FFigure Victim;
	const double Now=FPlatformTime::Seconds();
	auto End=[&](bool Ok,const FString& Detail)
	{
		Stage=EProbe::Done;
		if(Ok) { UE_LOG(LogTemp,Display,TEXT("S47 Midnight death anims PASS: %s"),*Detail); }
		else { UE_LOG(LogTemp,Error,TEXT("S47 Midnight death anims FAIL: %s (stage %d)"),*Detail,int32(Stage)); }
		FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
	};
	auto Shot=[](const FString& Name)
	{
		FString Dir;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Dir)) FScreenshotRequest::RequestScreenshot(Dir/(Name+TEXT(".png")),true,false);
	};
	if(Stage==EProbe::Done) return;
	if(Now-Began>180.) { End(false,TEXT("timed out")); return; }
	auto* Clerk=S.M->Player.Get();
	auto Aim=[&](FVector2D At,const FVector& Target)
	{
		if(FVector2D::Distance(XZ(Clerk->Pos),At)>.045) Clerk->Place(At.X,At.Y,0.);
		const FVector D=S47Three::ToUE(Target)-Clerk->EyeUE();
		Clerk->Yaw=FMath::Atan2(-D.X,-D.Y); Clerk->Pitch=FMath::Atan2(D.Z,FVector2D(D.X,D.Y).Size());
		return D.GetSafeNormal().Dot(Clerk->ForwardUE())>.99;
	};
	const FVector2D Till=XZ(Marks[0].Stand);
	auto Landed=[&](int32 Before,const TCHAR* Name)->bool
	{
		if(S.DeathAnim.Falling()) { if(Now-Since>6.) End(false,FString(Name)+TEXT(": still falling after 6 s")); return false; }
		FString Why;
		if(!S.DeathAnim.LyingForTest(-1,Why)) { End(false,FString(Name)+TEXT(" did not land lying on the floor: ")+Why); return false; }
		if(S.Gore.FellPoolsForTest()<=Before) { End(false,FString(Name)+TEXT(": no pool laid under the fallen body")); return false; }
		Fell+=FString(Name)+TEXT(": ")+Why+TEXT("; ");
		Shot(FString(TEXT("death-"))+Name+TEXT("-lying"));
		return true;
	};
	static int32 Pools=0;
	switch(Stage)
	{
	case EProbe::Arm:
		if(S.Visitor!=EVisitor::Waiting) return;
		if(!S47MidnightDeathAnim::On() || !FS47MidnightGore::On() || FS47MidnightGore::Level()<2 || !FS47MidnightGore::CarryBodiesOn())
			{ End(false,TEXT("needs s47.caliche.DeathAnims, Gore (level 2 or more) and CarryBodies at 1")); return; }
		if(Armed()) { Stage=EProbe::Shoot; break; }
		if(Aim(XZ(SidearmMark.Stand),SidearmMark.Aim) && SidearmInReach() && Clerk->OnUse)
		{
			Clerk->OnUse(TEXT("midnight:station"));
			if(!Armed()) { End(false,FString::Printf(TEXT("could not take up the station pistol at stage Arm (prompt '%s', hand %d, carrying a body %d)"),S.M->Midnight ? *S.M->Midnight->Prompt() : TEXT(""),int32(S.Hand),int32(S.Gore.CarryingBody()))); return; }
			Stage=EProbe::Shoot;
		}
		break;
	case EProbe::Shoot:
	{
		if(!S.Patron.Rig) { End(false,TEXT("the driver at the till wears no skinned body (Content/Licensed/TripoNPC missing?)")); return; }
		S.Patron.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Till.Y-S.Patron.At.Y,Till.X-S.Patron.At.X)); // facing the clerk
		S.Patron.Draw(Clerk,false);
		if(!Aim(Till,{S.Patron.At.X,ShopFloor+1.3,S.Patron.At.Y}) || !S.AimHitsFigure(S.Patron)) break;
		Shot(TEXT("death-front-standing"));
		Pools=S.Gore.FellPoolsForTest();
		S.M->Midnight->Fire();
		How=TEXT("through Fire");
		if(!S.DeathAnim.Falling() && S.Visitor!=EVisitor::Away) { Depart(ES47CheckoutDeparture::ShotLocal); How=TEXT("through Depart (the shift was not serving)"); }
		if(!S.DeathAnim.Falling()) { End(false,TEXT("the shot customer did not fall by a death clip (Content/Licensed/Free100/Retargeted missing?)")); return; }
		if(!S.Gore.LastShotBody() || S.Gore.LastShotBody()->IsVisible()) { End(false,TEXT("S2 left no body for the shot, or it is shown under the falling one")); return; }
		if(!S.Gore.BodyPrompt(S.AtBin(.42,.95,0),true).IsEmpty() && FVector2D::Distance(XZ(Clerk->Pos),S.Patron.At)<1.7) { End(false,TEXT("the body could be rolled up mid-fall")); return; }
		Since=Now; Stage=EProbe::Falling;
		break;
	}
	case EProbe::Falling:
		Aim(Till,{AtTill.X,ShopFloor+.3,AtTill.Y});
		if(!Landed(Pools,TEXT("front"))) return;
		Stage=EProbe::Extra; break;
	case EProbe::Extra:
	{
		// shot from its side, then from behind: a body stands at the till turned away, falls the way Depart lays it
		const double Toward=FMath::RadiansToDegrees(FMath::Atan2(Till.Y-AtTill.Y,Till.X-AtTill.X));
		MakeFigure(S.M->Web,Victim,Extra==0 ? 3 : 6,false);
		if(!Victim.Rig) { End(false,TEXT("no skinned body for the side or back shot")); return; }
		S.DeathAnim.Preload(Victim.Rig.Get());
		Victim.At=AtTill+FVector2D(Extra==0 ? .35 : -.35,.2); Victim.Yaw=Toward+(Extra==0 ? 90. : 180.); Victim.Draw(Clerk,false);
		Aim(Till,{Victim.At.X,ShopFloor+1.3,Victim.At.Y});
		const FVector Eye=Clerk->EyeUE();
		Pools=S.Gore.FellPoolsForTest();
		S.Gore.CustomerShot(false,Victim.At,ShopFloor,Victim.Yaw,Extra==0 ? 3 : 6,FVector(Clerk->Pos.X,Clerk->FloorY+Clerk->Eye,Clerk->Pos.Z));
		if(!S.DeathAnim.Die(Victim.Rig,Victim.Root,false,Eye,uint32(4711+Extra))) { End(false,TEXT("the side or back shot did not fall")); return; }
		S.DeathAnim.Follow(&S.Gore,S.Gore.LastShotBody());
		Victim.Remove();
		const S47MidnightDeathAnim::EDeath Picked=S.DeathAnim.PickedForTest(-1);
		const bool bRight=Extra==0 ? (Picked==S47MidnightDeathAnim::EDeath::Left || Picked==S47MidnightDeathAnim::EDeath::Right) : Picked==S47MidnightDeathAnim::EDeath::Back;
		if(!bRight) { End(false,FString::Printf(TEXT("%s shot picked %s"),Extra==0 ? TEXT("side") : TEXT("back"),S47MidnightDeathAnim::ClipName(Picked))); return; }
		Since=Now; Stage=EProbe::ExtraFalling;
		break;
	}
	case EProbe::ExtraFalling:
		if(!Landed(Pools,Extra==0 ? TEXT("side") : TEXT("back"))) return;
		if(++Extra<2) { Stage=EProbe::Extra; break; }
		if(S.DeathAnim.Lying()!=3 || S.Gore.BodiesLeft()!=3) { End(false,FString::Printf(TEXT("three shots: %d lying, %d gore bodies"),S.DeathAnim.Lying(),S.Gore.BodiesLeft())); return; }
		Since=Now; Stage=EProbe::Carry;
		break;
	case EProbe::Carry:
	{
		// stand a step from a body (on the till side of it) and roll it up through Use, as the clerk would
		if(S.Gore.CarryingBody()) { Stage=EProbe::Bin; break; }
		if(S.Gore.BodiesLeft()==0) { Since=Now; Stage=EProbe::Gone; break; }
		if(Now-Since>20.) { End(false,FString::Printf(TEXT("no roll-up prompt at a fallen body (%d carried, prompt '%s')"),Carried,*Prompt())); return; }
		const FVector Hips=S.DeathAnim.HipsForTest(0); // the oldest still lying (a body carried out goes from the list)
		const FVector2D At(Hips.X/100.,Hips.Y/100.);
		FVector2D Away=AtTill-At; if(Away.SizeSquared()<.01) Away=DoorInside-At;
		const FVector2D Stand=At+Away.GetSafeNormal()*1.1;
		if(Aim(Stand,{At.X,ShopFloor+.2,At.Y}) && Prompt()==TEXT("Roll up the body") && Clerk->OnUse
			&& !S47Keys::UseGate().Recent(TEXT("use:midnight:station"),Now,S47Keys::UseDebounce()))
		{
			Clerk->OnUse(TEXT("midnight:station"));
			if(!S.Gore.CarryingBody()) { End(false,TEXT("the fallen body was not rolled up")); return; }
			Stage=EProbe::Bin;
		}
		break;
	}
	case EProbe::Bin:
	{
		const FVector Stand=S.AtBin(1.87,0,.04);
		if (S47Keys::UseGate().Recent(TEXT("use:midnight:station"),Now,S47Keys::UseDebounce())) { Aim(XZ(Stand),S.AtBin(.42,.95,0)); break; }
		if(Aim(XZ(Stand),S.AtBin(.42,.95,0)) && Prompt().StartsWith(TEXT("Throw the body")) && Clerk->OnUse)
		{
			Clerk->OnUse(TEXT("midnight:station"));
			if(S.Gore.CarryingBody()) { End(false,TEXT("the body did not go into the refuse container")); return; }
			++Carried; Since=Now; Stage=EProbe::Carry;
		}
		break;
	}
	case EProbe::Gone:
		if(S.DeathAnim.Lying()>0) { if(Now-Since>1.) End(false,FString::Printf(TEXT("%d figures still lying after their bodies were carried out"),S.DeathAnim.Lying())); return; }
		S.PlaceDouble(FState::DoubleSpot(),180.);
		if(!S.TallClerk.Rig) { End(false,TEXT("the tall clerk wears no skinned body")); return; }
		Since=Now; Stage=EProbe::Hit;
		break;
	case EProbe::Hit:
	{
		static bool bFired=false, bMid=false;
		if(!bFired)
		{
			if(HasSidearm() && !Armed()) SelectBelt(true); // the roll-up put the pistol on the belt: drawn again as the clerk would (2)
			if(!Aim(Till,{S.TallClerk.At.X,ShopFloor+1.6,S.TallClerk.At.Y}) || !S.AimHitsFigure(S.TallClerk)) { if(Now-Since>5.) End(false,TEXT("cannot aim at the tall clerk")); break; }
			bFired=true; Since=Now;
			S.M->Midnight->Fire();
			if(!S.DeathAnim.Hitting()) { S.DeathAnim.Hit(S.TallClerk.Rig.Get(),Clerk->EyeUE(),.9); How+=TEXT(", the hit directly (Fire did not reach the clerk)"); }
			else How+=TEXT(", the hit through Fire");
			if(!S.DeathAnim.Hitting()) { End(false,TEXT("no hit clip for the tall clerk")); return; }
			break;
		}
		if(!bMid && Now-Since>.25) { bMid=true; Shot(TEXT("death-hit")); }
		if(S.DeathAnim.Hitting()) { if(Now-Since>4.) End(false,TEXT("the hit reaction did not end")); return; }
		FString Hit;
		if(!S.DeathAnim.HitSeenForTest(Hit)) { End(false,TEXT("the hit reaction did not move the body: ")+Hit); return; }
		End(true,FString::Printf(TEXT("%s; %d carried out, none left lying; tall clerk %s; %s"),*Fell,Carried,*Hit,*How));
		break;
	}
	case EProbe::Done: break;
	}
}

void FS47MidnightStation::ProbeInjuryForTest()
{
	auto& S=*State;
	enum class EProbe { Contact, ReachTin, Interrupt, CatchBreath, Reopen, Recover, Done };
	static EProbe Phase=EProbe::Contact;
	static double Since=FPlatformTime::Seconds();
	const double Now=FPlatformTime::Seconds();
	auto Fail=[&](const TCHAR* Reason)
	{
		UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: injury phase %d health %d dressing %.2f prompt %s: %s"),
			int32(Phase),S.ClerkHealth,S.DressingTime,*Prompt(),Reason);
		Phase=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,1);
	};
	if(Phase==EProbe::Done) return;
	if(!HuntActive() || Now-Since>12.) { Fail(TEXT("Expected an active tracker and a working first-aid cabinet")); return; }
	auto AimAtTin=[&] {
		auto* Clerk=S.M->Player.Get();
		Clerk->Place(FirstAid.Stand.X,FirstAid.Stand.Z,0.);
		const FVector D=FirstAid.Aim-FVector(Clerk->Pos.X,Clerk->FloorY+Clerk->Eye,Clerk->Pos.Z);
		Clerk->Yaw=FMath::Atan2(-D.X,-D.Z);
		Clerk->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
	};
	switch(Phase)
	{
		case EProbe::Contact:
			if(S.ClerkHealth>50) return;
			if(S.ClerkHealth!=50) { Fail(TEXT("Expected two distinct 25-point strikes")); return; }
			AimAtTin(); Phase=EProbe::ReachTin; Since=Now;
			break;
		case EProbe::ReachTin:
		case EProbe::Reopen:
			if(Prompt()!=TEXT("Use first-aid dressing") || !S.M->Player->OnUse || Now-Since<.45) return;
			S.M->Player->OnUse(TEXT("midnight:station"));
			if(S.DressingTime<=0.) return;
			if(Phase==EProbe::ReachTin)
			{
				S.M->Player->Yaw+=UE_PI;
				Phase=EProbe::Interrupt;
			}
			else Phase=EProbe::Recover;
			Since=Now;
			break;
		case EProbe::Interrupt:
			if(S.DressingTime>0.) return;
			if(S.ClerkHealth!=50 || S.DressingUsed) { Fail(TEXT("Interrupted dressing changed health or consumed supplies")); return; }
			Phase=EProbe::CatchBreath; Since=Now;
			break;
		case EProbe::CatchBreath:
			if(S.ClerkHealth<50) { Fail(TEXT("Tracker hit through cover")); return; }
			if(S.ClerkHealth==50) return;
			AimAtTin(); Phase=EProbe::Reopen; Since=Now;
			break;
		case EProbe::Recover:
			if(!S.DressingUsed) return;
			if(S.ClerkHealth!=100 || Prompt()!=TEXT("First-aid tin / empty") || !S.M->Player->OnUse) { Fail(TEXT("Recovered health or empty cabinet not visible")); return; }
			S.M->Player->OnUse(TEXT("midnight:station"));
			if(S.DressingTime>0. || S.ClerkHealth!=100) { Fail(TEXT("An empty tin supplied another dressing")); return; }
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight PASS: tracker strikes, interrupted dressing, real first aid and single use"));
			Phase=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,0);
			break;
		case EProbe::Done: break;
	}
}

void FS47MidnightStation::ProbeDuoForTest()
{
	auto& S=*State;
	enum class EProbe { WaitLeap, Evade, Enter, WaitTracker, Leave, Done };
	static EProbe Stage=EProbe::WaitLeap;
	static double Since=FPlatformTime::Seconds();
	static FVector2D SpringAt;
	const double Now=FPlatformTime::Seconds();
	auto Fail=[&](const TCHAR* Why)
	{
		UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: two-creature probe %d: %s; tracker %s hopper %s hunt goal %s clerk %s vent %d checking %d checktime %.1f prompt %s"),
			int32(Stage),Why,*S.Alien.At.ToString(),*S.Leaper.At.ToString(),*S.HuntGoal.ToString(),*S.M->Player->Pos.ToString(),S.InVent,S.InspectVent,S.VentCheck,*Prompt());
		Stage=EProbe::Done;
		FPlatformMisc::RequestExitWithStatus(false,1);
	};
	if(Stage==EProbe::Done) return;
	if(!S.Duo || S.GazeSensitive || !S.Threats || Now-Since>12.) { Fail(TEXT("Missing distinct hunter, leap or vent response")); return; }
	auto MoveClerk=[&](const FMark& Mark) {
		auto* Clerk=S.M->Player.Get();
		Clerk->Place(Mark.Stand.X,Mark.Stand.Z,0.);
		const FVector D=S.Aim(Mark)-FVector(Clerk->Pos.X,Clerk->FloorY+Clerk->Eye,Clerk->Pos.Z);
		Clerk->Yaw=FMath::Atan2(-D.X,-D.Z);
		Clerk->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
	};
	switch(Stage)
	{
		case EProbe::WaitLeap:
			if(S.Leap==ELeap::Warn)
			{
				const auto BodyVisible=[](const FFigure& F) {
					return (F.Rig && F.Rig->Mesh.IsValid() && F.Rig->Mesh->IsVisible()) || (F.Static.IsValid() && F.Static->IsVisible());
				};
				if(!BodyVisible(S.Alien) || !BodyVisible(S.Leaper) || !S.Leaper.Crawling || FVector2D::Distance(S.Alien.At,S.Leaper.At)<2.)
					{ Fail(TEXT("Two distinct visible bodies required")); return; }
				SpringAt=S.Leaper.At;
				UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche duo probe: warning at %s directed to %s; clerk taking cover"),*SpringAt.ToString(),*S.Landing.ToString());
				MoveClerk(Marks[8]); S.M->Player->SetCrouch(true); Since=Now; Stage=EProbe::Evade;
			}
			break;
		case EProbe::Evade:
			if(!S.Lunges) break;
			if(S.Grazes || FVector2D::Distance(SpringAt,S.Leaper.At)<1.2 || !S.Leaper.At.Equals(S.Landing,.15))
				{ Fail(TEXT("Lunge failed to reach its committed, now empty position")); return; }
			{
				FHitResult Hit;
				const FVector Head=S47Three::ToUE(S.Leaper.At.X,S.M->Player->GroundAt(S.Leaper.At.X,S.Leaper.At.Y,ShopFloor)+.7,S.Leaper.At.Y);
				if(!S.VisibleHit(Head,S.M->Player->EyeUE(),Hit,true)) { Fail(TEXT("Service bay cover did not block the hunter's view")); return; }
			}
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche duo probe: leap landed %.2f m from launch, cabinet blocked sight, no contact; approaching intake"),FVector2D::Distance(SpringAt,S.Leaper.At));
			MoveClerk(Vent); Since=Now; Stage=EProbe::Enter; break;
		case EProbe::Enter:
			if(Prompt().Contains(TEXT("Lift the grille")) && S.M->Player->OnUse)
			{
				S.M->Player->OnUse(TEXT("midnight:station"));
				if(S.InVent)
				{
					UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche duo probe: clerk inside intake, tracker %.2f m from grille"),FVector2D::Distance(S.Alien.At,XZ(Vent.Stand)));
					Since=Now; Stage=EProbe::WaitTracker;
				}
			}
			break;
		case EProbe::WaitTracker:
			if(S.VentCheck>.25 && Prompt().Contains(TEXT("leave the intake")))
			{
				S.M->Player->OnUse(TEXT("midnight:station"));
				if(!S.InVent) { Since=Now; Stage=EProbe::Leave; }
			}
			break;
		case EProbe::Leave:
			if(S.VentChecks>0 && !S.Caught && !S.InVent)
			{
				UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight PASS: two visible aliens, warned leap evaded behind cover and occupied vent exited before tracker inspection"));
				Stage=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,0);
			}
			break;
		case EProbe::Done: break;
	}
}

bool FS47MidnightStation::CircuitMatchesForTest(bool bPowered) const
{
	const auto& S=*State;
	auto* Crt=S.Terminal.Get();
	auto* Tubes=AS47Props::PlacedMesh(TEXT("gasInsideTubes"));
	if(!Crt || !Tubes || Tubes->bHiddenInGame || (AS47Props::LitLevel(TEXT("gasInsideTubes"))>0.f)!=bPowered || S.CircuitOut==bPowered) return false;
	const int32 Slot=Crt->GetMaterialIndex(TEXT("display"));
	auto* Screen=Slot==INDEX_NONE ? nullptr : Crt->GetMaterial(Slot);
	return S.StoreLook.PowerMatches(bPowered) && S.ScannerBeam.IsValid() && S.ScannerBeam->GetVisibleFlag()==bPowered
		&& (!S.ScannerBeamLift.IsValid() || S.ScannerBeamLift->GetVisibleFlag()==bPowered)
		&& Screen && Screen->GetFName()==FName(bPowered?TEXT("display"):TEXT("M_Black"));
}

// The driver plays a seeded second shift from the title. Read live movement and the actual camera;
// the only interventions here are clerk placement, turning and using the physical call switch.
bool FS47MidnightStation::MorningRideRenderedForTest() const
{
	const auto& S = *State;
	const UPrimitiveComponent* Driver = S.MorningDriver.Static.Get();
	if (S.MorningDriver.Rig) Driver = S.MorningDriver.Rig->Mesh.Get();
	const auto OnScreen = [](const UPrimitiveComponent* Part) {
		if (!IsValid(Part) || !Part->IsRegistered() || !Part->IsVisible()) return false;
		const UWorld* World = Part->GetWorld();
		if (!IsValid(World)) return false;
		const float LastDraw = Part->GetLastRenderTimeOnScreen();
		return LastDraw > 0.f && World->GetTimeSeconds() - LastDraw < 1.;
	};
	return OnScreen(Driver) && OnScreen(S.MorningCar.Get());
}

void FS47MidnightStation::CopyDepartForTest(int32& RoadExits,int32& BinExits,int32& Watchers,int32& Eyes,double& FarthestFromBin) const
{
	const auto& S=*State;
	RoadExits=S.RoadExits; BinExits=S.BinExits; Watchers=S.CopyWatchers.Num(); Eyes=0; FarthestFromBin=0.;
	for(const auto& Watcher:S.CopyWatchers)
	{
		for(const auto& Eye:Watcher.DistantEyes) Eyes+=Eye.IsValid() && Eye->IsVisible();
		FarthestFromBin=FMath::Max(FarthestFromBin,FVector2D::Distance(Watcher.At,FState::YardCentre()));
	}
}

int32 FS47MidnightStation::HuntThreatsForTest() const { return State->Threats; }

FVector2D FS47MidnightStation::HunterAtForTest() const { return State->Alien.At; }

bool FS47MidnightStation::ReliefWaitingForTest() const { return State->On && State->ReliefCalled && !State->ReliefDecided && State->CountyVisitor==ES47CountyReply::Unanswered; }

FString FS47MidnightStation::MorningBadgeForTest() const { return State->MorningBadgeText.IsValid() ? State->MorningBadgeText->Text.ToString() : FString(); }

FVector2D FS47MidnightStation::ServiceBayInsideForTest() { return BayInside; }

FName FS47MidnightStation::RetailShelfForTest() const
{
	const auto& S=*State;
	return S.bUnpacking ? FName(StockDisplay[S.Retail.NextRow()].Name) : NAME_None;
}

int32 FS47MidnightStation::RetailRemainingForTest() const { return State->Retail.Remaining(); }

int32 FS47MidnightStation::RetailSalesForTest() const { return State->DisplaySales; }

void FS47MidnightStation::ProbeAisleVisitor(bool LetPass,double Dt,int32 NetTill)
{
	auto& S=*State;
	auto* W=S.M->Player.Get();
	const double Now=FPlatformTime::Seconds();
	static int32 Stage=0, StartTill=0, BeforeStock=0;
	static TArray<FVector2D> Nodes;
	static double LastInput=0.;
	static bool SawAlarm=false;
	if(Stage==5) return;
	auto Fail=[&](const TCHAR* Why) { W->TestMove.Reset(); UE_LOG(LogTemp,Error,TEXT("S47 Midnight FAIL: exit shopper %s (case %d, walk %d)"),Why,int32(S.AislePhase),Stage); FPlatformMisc::RequestExitWithStatus(false,1); };
	auto Snapshot=[&](const TCHAR* Name) {
		FString Folder;
		if(FParse::Value(FCommandLine::Get(),TEXT("S47MidnightShots="),Folder) && (Folder.StartsWith(TEXT("/tmp/")) || Folder.StartsWith(FPlatformProcess::UserDir())))
			FScreenshotRequest::RequestScreenshot(Folder/(FString(Name)+TEXT(".png")),true,false);
	};
	if(!Stage)
	{
		if (!AtCounter()) return;
		StartTill=NetTill; BeforeStock=S.Retail.Stock(0)+S.Retail.ReserveStock(0);
		if(BeforeStock<1 || S.Visitor!=EVisitor::Waiting || !S.bExtraPresent || !S.PayEnvelope.IsValid()) { Fail(TEXT("fourth ticket needs a real cashier claim and stocked cola")); return; }
		Stage=1;
	}
	if(Stage==1)
	{
		const FVector2D Goal=DoorInside, Here=XZ(W->Pos);
		if (FVector2D::Distance(Here,Goal)<.08) { W->TestMove.Reset(); W->bTestRun=false; Stage=2; }
		else
		{
			if(Nodes.IsEmpty())
			{
				const TArray<FVector2D> Seeds={DoorInside,{7981.15,2071.55},{7980.,2076.95},{7978.53,2072.0},{7977.96,2067.55},{7981.5,2067.2}};
				Nodes=FS47ThreatNavigation::FindPath(Here,Goal,Seeds,S.Blocks(),W->Radius+.002,[&](const FVector2D& A,const FVector2D& B){
					const int32 N=FMath::Max(1,FMath::CeilToInt(FVector2D::Distance(A,B)/.18));
					for(int32 I=0;I<=N;++I) {const auto P=FMath::Lerp(A,B,double(I)/N); if(!W->Walkable(P.X,P.Y)) return false;} return true;
				});
				if(Nodes.IsEmpty()) { Fail(TEXT("no walkable path from counter to entrance")); return; }
			}
			while(Nodes.Num()>1 && FVector2D::Distance(Here,Nodes[0])<.07) Nodes.RemoveAt(0,1,EAllowShrinking::No);
			const FVector2D Delta=Nodes[0]-Here;
			W->Yaw=FMath::Atan2(-Delta.X,-Delta.Y); W->Pitch=-.08; W->bTestRun=false;
			W->TestMove=FVector2D(0.,-FMath::Clamp(Delta.Size()/(FMath::Max(.012,Dt)*W->Speed),.1,1.));
			return;
		}
	}
	if ((S.AisleLost || S.AisleReturned) && Stage<4) { Fail(TEXT("visitor finished before the exit interaction was observed")); return; }
	if (Stage==2 || Stage==3)
	{
		if (S.AislePhase!=FState::EAisle::Outbound && S.AislePhase!=FState::EAisle::Question) return;
		const auto D=S.AisleChest()-FVector(W->Pos.X,W->FloorY+W->Eye,W->Pos.Z);
		W->Yaw=FMath::Atan2(-D.X,-D.Z); W->Pitch=FMath::Atan2(D.Y,FVector2D(D.X,D.Z).Size());
		if(S.AisleAlarm && !SawAlarm) { SawAlarm=true; Snapshot(TEXT("door-shopper-with-can")); }
		if(!SawAlarm || !S.CanQuestionAisleVisitor() || Now-LastInput<.65) return;
		if(!S.AisleCan.IsValid() || !S.AisleCan->IsVisible() || !S47MidnightPackaging::HasPrint(S.AisleCan.Get(),S47Products::Backstock[0]) ||
			!S.bExtraPresent || !S.PayEnvelope.IsValid() || S.AisleCan.Get()==S.PayEnvelope.Get() || !AtCounter() ||
			S.Retail.Stock(0)+S.Retail.ReserveStock(0)!=BeforeStock-1 || NetTill!=StartTill)
		{ Fail(TEXT("hand-held stock or till changed before the physical exit")); return; }
		if(LetPass) { Stage=4; return; }
		const TCHAR* Expected=Stage==2 ? TEXT("Ask this shopper for a receipt") : TEXT("Ask for the cola back");
		if(S.M->Midnight->Prompt()!=Expected || !W->OnUse) return;
		LastInput=Now; W->OnUse(TEXT("midnight:station"));
		if(Stage==2 && S.AislePhase!=FState::EAisle::Question) { Fail(TEXT("receipt request did not stop shopper")); return; }
		if(Stage==3 && S.AislePhase!=FState::EAisle::Returning) { Fail(TEXT("shopper did not walk back after challenge")); return; }
		++Stage;
	}
	if(S.AisleLost || S.AisleReturned)
	{
		if(!SawAlarm || Stage!=4 || S.AisleCan.IsValid() || !RetailVisibleForTest() || S.Retail.Stock(0)+S.Retail.ReserveStock(0)!=BeforeStock-int32(LetPass) ||
			StartTill-NetTill!=(LetPass?S47Products::Get(ES47Product::Cola).Cents:0))
		{ Fail(TEXT("pack count, route state and real till difference did not reconcile")); return; }
		Stage=5;
		UE_LOG(LogTemp,Display,TEXT("S47 Midnight door check verified at scene: alarm, carried model, shared fourth ticket and two distinct visitors, printed cola %d to %d, till difference %d"),BeforeStock,S.Retail.Stock(0)+S.Retail.ReserveStock(0),StartTill-NetTill);
	}
}

UStaticMeshComponent* FS47MidnightStation::SupplyCrateForTest() const { return State->SupplyCrate.Get(); }

int32 FS47MidnightStation::GroceryBoxesForTest() const
{
	int32 Visible=0;
	for(auto Part:State->GroceryBoxes) if(Part.IsValid() && Part->IsRegistered() && Part->IsVisible()) ++Visible;
	return Visible;
}

double FS47MidnightStation::PrepaidCaseClearanceForTest() const
{
	const auto& S=*State;
	if (!S.CrateShelved || !(S.ParkedCases&4) || !S.SupplyCrate.IsValid() ||
		!S.GroceryBoxes[2].IsValid() || !S.GroceryContents[2].IsValid() || !S.GroceryLabels[2].IsValid()) return -1.;
	FBox BatteryCase=S.GroceryBoxes[2]->Bounds.GetBox();
	BatteryCase+=S.GroceryContents[2]->Bounds.GetBox();
	BatteryCase+=S.GroceryLabels[2]->Bounds.GetBox();
	return S.SupplyCrate->Bounds.GetBox().Min.X-BatteryCase.Max.X;
}

bool FS47MidnightStation::GroceryContentsForTest(int32 OutstandingMask,int32 HeldRow) const
{
	const auto& S=*State;
	if (S.HeldGrocery!=HeldRow) return false;
	for (int32 Row=0;Row<UE_ARRAY_COUNT(GroceryDrops);++Row)
	{
		auto* Tray=S.GroceryBoxes[Row].Get();
		auto* Pack=S.GroceryContents[Row].Get();
		auto* Label=S.GroceryLabels[Row].Get();
		if (!(OutstandingMask & (1<<Row)))
		{
			if (Tray || Pack || Label) return false;
			continue;
		}
		auto* Shelf=S.ShelfUnits[Row][0].Get();
		if (!Tray || !Pack || !Label || !Shelf || !Pack->IsRegistered() || !Pack->IsVisible() ||
			!Tray->IsVisible() || !Label->IsVisible() || Label->Text.ToString()!=S.CaseLabel(Row,S.CaseLeft[Row],S.CaseSize) ||
			Pack->GetAttachParent()!=Tray || Label->GetAttachParent()!=Tray || Tray->GetAttachChildren().Num()!=2 ||
			Pack->GetStaticMesh()!=Shelf->GetStaticMesh() || !S47MidnightPackaging::HasPrint(Pack,S47Products::Backstock[Row])) return false;
		const bool InHand=Tray->GetAttachParent()==S.M->Player->FindComponentByClass<UCameraComponent>();
		if (InHand!=(HeldRow==Row)) return false;
		const FVector LocalCenter=Tray->GetComponentQuat().UnrotateVector(Pack->Bounds.Origin-Tray->Bounds.Origin);
		const double Top=Tray->GetStaticMesh()->GetBoundingBox().GetSize().Z*Tray->GetComponentScale().Z*.5;
		if (FMath::Abs(LocalCenter.X)>2 || FMath::Abs(LocalCenter.Y)>2 || FMath::Abs(LocalCenter.Z-(Top+StockProduct(Row).SizeCm.Y*.5-.4))>2) return false;
	}
	return true;
}

int32 FS47MidnightStation::ShelfVisibleForTest(int32 Row) const
{
	if(Row<0 || Row>=FS47MidnightRetail::RowCount) return INDEX_NONE;
	int32 Visible=0;
	for(auto Part:State->ShelfUnits[Row]) if(Part.IsValid() && Part->IsRegistered() && Part->GetVisibleFlag()) ++Visible; // D320: the count's flag (the goods lift hides them in game)
	return Visible;
}

int32 FS47MidnightStation::BinVisibleForTest(int32 Row) const
{
	if (Row<0 || Row>=FS47MidnightRetail::RowCount) return INDEX_NONE;
	int32 Visible=0;
	for (const auto& Pack:State->BinUnits[Row])
	{
		if (!Pack.IsValid() || !Pack->IsRegistered() || !S47MidnightPackaging::HasPrint(Pack.Get(),S47Products::Backstock[Row])) return INDEX_NONE;
		if (Pack->IsVisible()) ++Visible;
	}
	return Visible;
}

bool FS47MidnightStation::CarryingStockForTest(int32 Row) const
{
	const auto& S=*State;
	return S.Hand==EHand::StockPack && S.Retail.CarriedRow()==Row && S.CarriedStockPack.IsValid()
		&& S47MidnightPackaging::HasPrint(S.CarriedStockPack.Get(),S47Products::Backstock[Row])
		&& S.CarriedStockPack->IsVisible() && S.CarriedStockPack->GetAttachParent()==S.M->Player->FindComponentByClass<UCameraComponent>();
}

// D320: each package's own visible flag, which the count sets (UpdateStockDisplay). With the whole shop the goods lift (.Goods) hides the
// packages in game and draws the same count as modelled units (Goods.SetCount), and IsVisible() is false for anything hidden in game.
bool FS47MidnightStation::RetailVisibleForTest() const
{
	const auto& S=*State;
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
		for (int32 Unit=0; Unit<FS47MidnightRetail::RowCapacity; ++Unit)
			if (!S.ShelfUnits[Row][Unit].IsValid() || S.ShelfUnits[Row][Unit]->GetVisibleFlag()!=(Unit<S.Retail.Stock(Row))) return false;
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
		for (int32 Unit=0; Unit<UE_ARRAY_COUNT(S.ReserveUnits[Row]); ++Unit)
			if (!S.ReserveUnits[Row][Unit].IsValid() || S.ReserveUnits[Row][Unit]->GetVisibleFlag()!=(Unit<S.Retail.ReserveStock(Row))) return false;
	return !S.bUnpacking || (S.CartonSample.IsValid() && S.CartonSample->IsVisible());
}

FString FS47MidnightStation::RetailVisibleWhyForTest() const
{
	const auto& S=*State;
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
		for (int32 Unit=0; Unit<FS47MidnightRetail::RowCapacity; ++Unit)
			if (!S.ShelfUnits[Row][Unit].IsValid() || S.ShelfUnits[Row][Unit]->GetVisibleFlag()!=(Unit<S.Retail.Stock(Row)))
				return FString::Printf(TEXT("shelf row %d unit %d %s, stock %d"),Row,Unit,!S.ShelfUnits[Row][Unit].IsValid() ? TEXT("missing") : S.ShelfUnits[Row][Unit]->GetVisibleFlag() ? TEXT("shown") : TEXT("hidden"),S.Retail.Stock(Row));
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
		for (int32 Unit=0; Unit<UE_ARRAY_COUNT(S.ReserveUnits[Row]); ++Unit)
			if (!S.ReserveUnits[Row][Unit].IsValid() || S.ReserveUnits[Row][Unit]->GetVisibleFlag()!=(Unit<S.Retail.ReserveStock(Row)))
				return FString::Printf(TEXT("reserve row %d unit %d %s, reserve %d"),Row,Unit,!S.ReserveUnits[Row][Unit].IsValid() ? TEXT("missing") : S.ReserveUnits[Row][Unit]->GetVisibleFlag() ? TEXT("shown") : TEXT("hidden"),S.Retail.ReserveStock(Row));
	if (S.bUnpacking && !(S.CartonSample.IsValid() && S.CartonSample->IsVisible())) return TEXT("open carton sample missing or hidden");
	return {};
}

bool FS47MidnightStation::DriverFacingForTest(bool bAwayFromDoor) const
{
	const auto& S = *State;
	if (!AtCounter()) return false;
	const USceneComponent* Body = S.Patron.Root.Get();
	if (!Body) Body = S.Patron.Static.Get();
	if (!Body) return false;
	const FVector2D ToDoor = DoorInside - S.Patron.At;
	const double Expected = FMath::RadiansToDegrees(FMath::Atan2(ToDoor.Y, ToDoor.X)) + (bAwayFromDoor ? 180. : 0.);
	return FMath::Abs(FMath::FindDeltaAngleDegrees(Body->GetComponentRotation().Yaw + 90., Expected)) < 8.;
}

void FS47MidnightStation::ProbeMindForTest()
{
	auto& S=*State;
	enum class EProbe { Acquire, Hold, Release, Press, Listen, Done };
	static EProbe Stage=EProbe::Acquire;
	static double Since=FPlatformTime::Seconds();
	static FVector2D HeldAt, CallFrom;
	const double Now=FPlatformTime::Seconds();
	auto Fail=[&](const TCHAR* Why) {
		UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: hunt perception phase %d: %s; position %s goal %s, held %d, listen %.1f, prompt %s"),
			int32(Stage),Why,*S.Alien.At.ToString(),*S.HuntGoal.ToString(),S.GazeHeld,S.ListenForBell,*Prompt());
		Stage=EProbe::Done;
		FPlatformMisc::RequestExitWithStatus(false,1);
	};
	if(Stage==EProbe::Done) return;
	if(!S.GazeSensitive || !S.Threats || Now-Since>8.) { Fail(TEXT("No expected response in active second-night hunt")); return; }
	switch(Stage)
	{
		case EProbe::Acquire:
			if(S.GazeHeld) { HeldAt=S.Alien.At; Since=Now; Stage=EProbe::Hold; }
			break;
		case EProbe::Hold:
			if(!S.GazeHeld || !S.Alien.At.Equals(HeldAt,.015)) { Fail(TEXT("Moved in clear view")); return; }
			if(Now-Since>.7)
			{
				S.M->Player->Yaw+=UE_PI;
				Since=Now; Stage=EProbe::Release;
			}
			break;
		case EProbe::Release:
			if(!S.GazeHeld && FVector2D::Distance(HeldAt,S.Alien.At)>.45)
			{
				auto* Clerk=S.M->Player.Get();
				Clerk->Place(BellSwitch.Stand.X,BellSwitch.Stand.Z,0.);
				const FVector To=BellSwitch.Aim-FVector(Clerk->Pos.X,Clerk->FloorY+Clerk->Eye,Clerk->Pos.Z);
				Clerk->Yaw=FMath::Atan2(-To.X,-To.Z);
				Clerk->Pitch=FMath::Atan2(To.Y,FVector2D(To.X,To.Z).Size());
				Since=Now; Stage=EProbe::Press;
			}
			break;
		case EProbe::Press:
			if(Prompt().Contains(TEXT("Ring the shop bell")) && S.M->Player->OnUse)
			{
				CallFrom=S.Alien.At;
				S.M->Player->OnUse(TEXT("midnight:station"));
				if(S.ListenForBell>0.) { Since=Now; Stage=EProbe::Listen; }
			}
			break;
		case EProbe::Listen:
			if(S.ListenForBell>0. && S.HuntGoal.Equals(AtTill,.01)
				&& FVector2D::Distance(CallFrom,AtTill)-FVector2D::Distance(S.Alien.At,AtTill)>.45)
			{
				UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight PASS: night two alien held by gaze, moved when unseen and investigated the shop bell"));
				Stage=EProbe::Done; FPlatformMisc::RequestExitWithStatus(false,0);
			}
			break;
		case EProbe::Done: break;
	}
}

// S6 Glimpses (-S47MidnightGlimpseTest): the route lives in S47MidnightGlimpse::ProbeForTest; the station lends its stands, the sedan and the hunt.
void FS47MidnightStation::ProbeGlimpseForTest()
{
	auto& S=*State;
	FS47MidnightGlimpse::FProbe P;
	P.Till=XZ(Marks[0].Stand); P.Terminal=XZ(TerminalMark.Stand); P.Forecourt=Pavement;
	P.PumpStand[0]=XZ(Marks[9].Stand); P.PumpStand[1]=XZ(Marks[10].Stand);
	P.CarVisit=[this] { StartPumpVisit(1,5,TEXT("GLM 0609")); };
	P.StartHunt=[this,&S] { StartHunt(1,S.RosterNight,0); };
	P.HunterAt=[&S] { return S.Alien.At; };
	S.Glimpse.ProbeForTest(P);
}

// -S47MidnightOddTest: the route lives in FS47MidnightOdd::ProbeForTest; the station lends its stands and its calm.
void FS47MidnightStation::ProbeOddForTest()
{
	auto& S=*State;
	FS47MidnightOdd::FProbe P;
	P.Till=XZ(Marks[0].Stand); P.Forecourt=Pavement; P.Pump[0]=XZ(Marks[9].Stand); P.Pump[1]=XZ(Marks[10].Stand);
	P.HuntHeld=[this] { return OddHoldsHunt(); };
	P.OthersCalm=[&S] { return S.RestlessCalm(); };
	S.Odd.ProbeForTest(P);
}

#endif
// EASY-USE route (-S47MidnightEasyUseTest, night 1, seed 47, s47.caliche.EasyUse and s47.caliche.WholeShop at 1). Tom after d319:
// "problems opening and closing doors, problems picking up and putting down boxes". Through the station's own Prompt and Use:
// 1) every back door from its outside stand and its inside stand (HunterStands, a metre or less from the door on the swing side, where
//    d319 refused): open, shut, from both sides; then the stockroom door from 1.95 m out, past d319's 1.70 m (the loose prompt);
// 2) the snacks carton filled from the stockroom rack, then at each section's stand set down looking at the floor and picked up again,
//    then the snacks shelf stocked until the empty carton goes back on the rack.
void FS47MidnightStation::ProbeEasyUseForTest(double Dt)
{
	auto& S=*State;
	auto* P=S.M->Player.Get();
	static int32 Phase=0, Door=0, Side=0, Step=0, Section=1, Uses=0, Downs=0, Feet=0, Toggles=0;
	static double Since=0.;
	const double Now=FPlatformTime::Seconds();
	if(Since==0.) Since=Now;
	auto End=[&](bool Pass,const FString& Detail)
	{
		if(Pass) { UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight easy use PASS: %s"),*Detail); }
		else { UE_LOG(LogS47MidnightStation,Error,TEXT("S47 Midnight FAIL: easy use %s (phase %d, door %d side %d step %d, section %d, prompt '%s')"),*Detail,Phase,Door,Side,Step,Section,*Prompt()); }
		Phase=99; FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);
	};
	if(Phase==99 || !P) return;
	if(Now-Since>12.) { End(false,TEXT("timed out on one step")); return; }
	const auto Next=[&]() { Since=Now; };
	const auto Aim=[&](const FVector& Target)
	{
		// from where the clerk now stands (Place moves the camera on the walker's next frame)
		const FVector Eye(P->Pos.X,P->FloorY+P->Eye,P->Pos.Z);
		const FVector2D D=FVector2D(Target.X-Eye.X,Target.Z-Eye.Z);
		P->Yaw=FMath::Atan2(-D.X,-D.Y); P->Pitch=FMath::Atan2(Target.Y-Eye.Y,FMath::Max(D.Size(),.01));
	};
	if(Phase==0)
	{
		if(!FS47MidnightBackrooms::EasyUse() || !S.bSectionsBuilt || !FS47MidnightShelves::Enabled()) { End(false,TEXT("needs s47.caliche.EasyUse and s47.caliche.WholeShop at 1")); return; }
		if(S.Hand!=EHand::Empty) { End(false,TEXT("the clerk's hands are not empty")); return; }
		for(int32 I=0;I<FS47MidnightBackrooms::DoorCount;++I) if(S.Backrooms.IsOpen(I)) S.Backrooms.SetDoor(I,false,FVector2D(1e6,1e6),TOptional<FVector2D>());
		Phase=1; Next(); return;
	}
	// ---- 1) the doors: Step 0 place and aim, 1 open, 2 aim again, 3 shut; Side 0 outside, 1 inside ----
	if(Phase==1)
	{
		if(Door>=FS47MidnightBackrooms::DoorCount) { Phase=2; Step=0; Next(); return; }
		FVector2D Out,In; FS47MidnightBackrooms::HunterStands(Door,Out,In);
		const FVector2D Stand=Side==0 ? Out : In;
		const FVector2D Centre=FS47MidnightBackrooms::DoorCentre(Door);
		const double Floor=P->GroundAt(Centre.X,Centre.Y,ShopFloor+1.);
		if(Step==0 || Step==2)
		{
			P->Place(Stand.X,Stand.Y,P->Yaw); S.PreviousPlayer=Stand;
			Aim(FVector(Centre.X,Floor+1.07,Centre.Y)); ++Step; Next(); return;
		}
		const bool bOpen=Step==1;
		const FString Want=FS47MidnightBackrooms::DoorAction(Door,!bOpen);
		const FString Shown=Prompt();
		if(Shown!=Want) { if(Now-Since>1.5) End(false,FString::Printf(TEXT("%s side of %s: wanted '%s'"),Side==0?TEXT("outside"):TEXT("inside"),*FS47MidnightBackrooms::DoorName(Door),*Want)); else Aim(FVector(Centre.X,Floor+1.07,Centre.Y)); return; }
		if(!Use() || S.Backrooms.IsOpen(Door)!=bOpen) { End(false,FString::Printf(TEXT("one press did not %s %s from the %s"),bOpen?TEXT("open"):TEXT("shut"),*FS47MidnightBackrooms::DoorName(Door),Side==0?TEXT("outside"):TEXT("inside"))); return; }
		++Toggles;
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche easy use: %s %s from the %s at %.2f m"),*FS47MidnightBackrooms::DoorName(Door),bOpen?TEXT("opened"):TEXT("shut"),Side==0?TEXT("outside"):TEXT("inside"),FVector2D::Distance(XZ(P->Pos),Centre));
		if(Step==1) { Step=2; Next(); return; }
		Step=0; if(++Side>1) { Side=0; ++Door; }
		Next(); return;
	}
	// ---- the loose prompt: the stockroom door from 1.95 m in the shop, where d319 offered nothing ----
	if(Phase==2)
	{
		const FVector2D Centre=FS47MidnightBackrooms::DoorCentre(2);
		const double Floor=P->GroundAt(Centre.X,Centre.Y,ShopFloor+1.);
		if(Step==0) { P->Place(Centre.X+1.95,Centre.Y,P->Yaw); Aim(FVector(Centre.X,Floor+1.07,Centre.Y)); Step=1; Next(); return; }
		if(S.Backrooms.DoorPrompt(false)!=FString() || Prompt()!=FS47MidnightBackrooms::DoorAction(2,false))
		{ if(Now-Since>1.5) End(false,FString::Printf(TEXT("from 1.95 m the stockroom door prompt was strict '%s'"),*S.Backrooms.DoorPrompt(false))); return; }
		if(!Use() || !S.Backrooms.IsOpen(2)) { End(false,TEXT("the loose prompt did not open the stockroom door")); return; }
		S.Backrooms.SetDoor(2,false,FVector2D(1e6,1e6),TOptional<FVector2D>());
		++Toggles; Phase=3; Step=0; Next(); return;
	}
	// ---- 2) the snacks carton off the rack ----
	if(Phase==3)
	{
		FVector Stand,AimAt;
		if(!SectionCartonMark(1,Stand,AimAt) || !S.SectionCartons[1].IsValid()) { End(false,TEXT("no snacks carton on the rack")); return; }
		if(Step==0) { P->Place(Stand.X,Stand.Z,P->Yaw); Aim(S47Three::ToThree(S.SectionCartons[1]->Bounds.Origin)); Step=1; Next(); return; }
		if(!Prompt().Contains(TEXT("SNACKS"))) { if(Now-Since>1.5) End(false,TEXT("no prompt for the snacks carton on the rack")); return; }
		if(!Use() || S.Hand!=EHand::SectionCarton || S.HeldSection!=1) { End(false,TEXT("the snacks carton did not come off the rack")); return; }
		Phase=4; Step=0; Section=0; Next(); return;
	}
	// ---- at each section, back to the shelf and looking at the floor, then by the shut stockroom door: set down and picked up again ----
	if(Phase==4)
	{
		const bool bDoor=Section>=FS47MidnightShelves::SectionCount;
		if(Section>FS47MidnightShelves::SectionCount) { Phase=5; Step=0; Next(); return; }
		const FVector2D DoorAt=FS47MidnightBackrooms::DoorCentre(2);
		if(Step==0)
		{
			if(bDoor)
			{
				// Close in front of the shut stockroom door on the stockroom side: no floor ahead is clear (the leaf, the shop beyond it)
				if(S.Backrooms.IsOpen(2)) S.Backrooms.SetDoor(2,false,FVector2D(1e6,1e6),TOptional<FVector2D>());
				P->Place(DoorAt.X-.45,DoorAt.Y,P->Yaw); Aim(FVector(DoorAt.X,ShopFloor+.2,DoorAt.Y));
			}
			else
			{
				const FMark& Mark=SectionMarks[Section];
				P->Place(Mark.Stand.X,Mark.Stand.Z,P->Yaw); Aim(Mark.Stand*2.-Mark.Aim); // back to the shelf
			}
			P->Pitch=-1.40; Step=1; Next(); return;
		}
		const TCHAR* Where=bDoor ? TEXT("the shut stockroom door") : FState::SectionLabel(Section);
		if(Step==1)
		{
			if(Prompt()!=S.DropLabel()) { if(Now-Since>1.5) End(false,FString::Printf(TEXT("looking at the floor by %s the prompt is not '%s'"),Where,*S.DropLabel())); return; }
			if(!Use() || S.Hand!=EHand::Empty || !S.LooseBoxes.Contains(S.SectionCartons[1])) { End(false,FString::Printf(TEXT("the carton would not go down by %s"),Where)); return; }
			++Downs;
			const FVector Box=S.SectionCartons[1]->Bounds.Origin;
			const bool bAtFeet=FVector2D::Distance(FVector2D(Box.X,Box.Y)*.01,XZ(P->Pos))<.5;
			Feet+=bAtFeet ? 1 : 0;
			if(bDoor && !bAtFeet) { End(false,TEXT("by the shut door the carton went down beyond the door, not at the clerk's feet")); return; }
			// review: not in the leaf, not through it: the whole carton on the stockroom side (west) of the shut door's line
			if(bDoor && S.SectionCartons[1]->Bounds.GetBox().Max.X*.01>DoorAt.X-.02)
			{ End(false,FString::Printf(TEXT("by the shut door the carton reaches %.2f, into the door at %.2f"),S.SectionCartons[1]->Bounds.GetBox().Max.X*.01,DoorAt.X)); return; }
			Step=2; Next(); return;
		}
		if(Step==2) { Aim(S47Three::ToThree(S.SectionCartons[1]->Bounds.Origin)); Step=3; Next(); return; }
		if(!Prompt().Contains(TEXT("Pick up the SNACKS carton"))) { if(Now-Since>1.5) End(false,FString::Printf(TEXT("the carton set down by %s offers no pick-up (visible %d, flag %d)"),Where,S.SectionCartons[1]->IsVisible(),S.SectionCartons[1]->GetVisibleFlag())); return; }
		if(!Use() || S.Hand!=EHand::SectionCarton) { End(false,FString::Printf(TEXT("the carton by %s did not come up again"),Where)); return; }
		++Section; Step=0; Next(); return;
	}
	// ---- the snacks shelf stocked to the end of the carton ----
	if(Phase==5)
	{
		const FMark& Mark=SectionMarks[1];
		if(Step==0) { P->Place(Mark.Stand.X,Mark.Stand.Z,P->Yaw); Aim(Mark.Aim); Step=1; Next(); return; }
		if(S.Hand==EHand::Empty)
		{
			if(!S.SectionCartonAtHome(1)) { End(false,TEXT("the empty carton did not go back on the rack")); return; }
			End(true,FString::Printf(TEXT("%d door toggles by hand from both sides of all %d back doors and one from 1.95 m; the snacks carton set down %d times (%d at the clerk's feet) and picked up again at every section and once by a shut door, then %d uses stocked the shelf"),
				Toggles,FS47MidnightBackrooms::DoorCount,Downs,Feet,Uses));
			return;
		}
		if(!Prompt().StartsWith(TEXT("Stock SNACKS shelf"))) { if(Now-Since>1.5) End(false,TEXT("no stocking prompt at the snacks shelf")); return; }
		if(!Use() || ++Uses>40) { End(false,TEXT("stocking the snacks shelf did not end")); return; }
		Next(); return;
	}
}

