#include "S47MidnightStationInternal.h"

void FS47MidnightStation::Arrive(int32 Appearance,int32 ObservedTagIndex,ES47MapPacket Packet,int32 ShelfRequest)
{
	auto& S=*State;
	if(!S.On) return;
	// S4 TRAFFIC: a car brings this customer; the driver gets out when it is parked (Step calls Arrive again with the door)
	if(!S.TrafficDoor.IsSet() && S.Traffic && S.Traffic->Hold()) { S.TrafficAppearance=Appearance; S.TrafficTag=ObservedTagIndex; S.TrafficPacket=Packet; S.TrafficRows=ShelfRequest; return; }
	if(S.Visitor==EVisitor::Leaving) { S.PendingAppearance=Appearance; S.PendingTag=ObservedTagIndex; S.PendingPacket=Packet; S.PendingShopperRows=ShelfRequest; return; }
	S.ClearPatronUvMarks();
	S.Front(true);
	S.RemoveTag();
	if(UpgradesOn() && (S.ShopUpgradesMask & 4)!=0 && IsValid(S.M) && S.M->UI)
	{
		if(S.M->Audio) S.M->Audio->Sfx(TEXT("bell"),FS47Sound{.Gain=.38f,.Rate=1.28f,.At=FVector(Pavement.X,ShopFloor+.4,Pavement.Y)});
		S.M->UI->Toast(TEXT("Forecourt sensor: headlights sweep the apron."),3.0f);
	}
	S.ObservedTag=ObservedTagIndex;
	S.Packet=Packet;
	const int32 Look=Appearance; Appearance=S47MidnightLocals40::Body(Look); // LOCALS40: one of forty locals wears one of the eight bodies (0-7 unchanged)
	MakeFigure(S.M->Web,S.Patron,Appearance,false);
	S47MidnightLocals40::Dress(S.M->Web,S.Patron.Root.Get(),S.Patron.Rig?S.Patron.Rig->Mesh.Get():nullptr,S.Patron.Static.Get(),Look,S.Patron.Stature); // LOCALS40
	S.DeathAnim.Preload(S.Patron.Rig.Get()); // DEATHANIM: this body's clips in the background, nothing loaded on the shot
	++S.ShopperSerial; S.ShopperRole=Appearance; S.ShopperLook=Look; // LOCALS40
	S.Gore.VisitorArrives(); // S2 GORE: a copy (set by the shift) walks through blood; a local stops at it
	S.BinPile.VisitorArrives(); // BINPILE: likewise, a local slows at limbs over the rim
	S.Patron.At=Pavement;
	S.Patron.Draw(S.M->Player,false);
	S.Visitor=EVisitor::Browsing;
	S.CheckedSecondShelf=false;
	S.RequestedRows=ShelfRequest; S.ReserveRequest=0; S.UnavailableRows=0;
	S.CustomerPath.Reset();
	if (S.RequestedRows) S.CustomerPath=S.Path(Pavement,XZ(Marks[2].Stand));
	if (S.CustomerPath.IsEmpty()) S.CustomerPath=S.Path(Pavement,ShelfVisit);
	S.BrowseTime=1.4+(Appearance%3)*.65;
	if(S.TrafficDoor.IsSet() && S.Traffic) // S4 TRAFFIC: out of the car's door and round to the pavement, then the way in as ever
	{
		S.Patron.At=*S.TrafficDoor; S.TrafficDoor.Reset();
		S.CustomerPath.Insert(S.Traffic->WalkIn(),0);
		S.Traffic->DriverPlaced();
		S.Patron.Draw(S.M->Player,false);
	}
	UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: customer %d leaves pavement for aisle, %d legs; rig %s"),Appearance,S.CustomerPath.Num(),S.Patron.Rig?TEXT("present"):TEXT("static fallback"));
	if(!SoundsOn()) S.Bell(); // CALICHE-SOUNDS-20261208: the door chime rings as they cross the threshold instead
}

void FS47MidnightStation::ShowDriverTurn(bool bWrongWay)
{
	auto& S = *State;
	if (!AtCounter()) return;
	const FVector2D ToDoor = DoorInside - S.Patron.At;
	S.DriverLookYaw = FMath::RadiansToDegrees(FMath::Atan2(ToDoor.Y, ToDoor.X)) + (bWrongWay ? 180. : 0.);
	S.DriverLookTime = 3.;
}

void FS47MidnightStation::RemoveMapPacket()
{
	State->ClearPacket();
	State->Packet=ES47MapPacket::None;
}

void FS47MidnightStation::HandOverGroceries()
{
	auto& S=*State;
	if(!S.On || S.Visitor!=EVisitor::Waiting || S.CarryPivot.IsValid() || S.DisplayedCount<=0) return;
	auto* Pivot=Component<USceneComponent>(S.M->Web.Get()); S.CarryPivot=Pivot; S.Handover=0.;
	Pivot->SetWorldLocation(S47Three::ToUE(BagBottom));
	auto Transfer=[&](USceneComponent* Part)
	{
		if(!Part) return;
		Part->AttachToComponent(Pivot,FAttachmentTransformRules::KeepWorldTransform); S.CarriedParts.Add(Part);
	};
	for(auto Wall:S.BagWalls)
	{
		if(Wall.IsValid()) { S.BagParts.Remove(Wall); Transfer(Wall.Get()); }
	}
	S.BagWalls.Reset();
	for(int32 I=0;I<FS47MidnightCounter::MaxBasketSize;++I)
	{
		auto& Item=S.Groceries[I];
		if(!Item.Mesh.IsValid()) continue;
		Item.Mesh->SetWorldLocation(FState::BagPosition(I));
		Transfer(Item.Mesh.Get()); Item=FState::FCheckoutSlot();
	}
}

bool FS47MidnightStation::ShopperHasBag() const { return State->CarryPivot.IsValid(); }

ES47Product FS47MidnightStation::CountySupplyWaiting() const
{
	return State->CountySupplyMesh.IsValid() ? State->ReservedCountySupply : ES47Product::None;
}

bool FS47MidnightStation::StageCountySupply(ES47Product Product)
{
	auto& S=*State;
	if (!S.On || S.CountySupplyMesh.IsValid() || !MakeArrayView(S47Products::CountySupplies).Contains(Product)) return false;
	S.CountySupplyMesh=S.Package(Product,CountySupply.Aim-FVector(0,.055,0));
	if (!S.CountySupplyMesh.IsValid()) return false;
	S.ReservedCountySupply=Product;
	return true;
}

UPrimitiveComponent* FS47MidnightStation::CountySupplyInReach() const
{
	return State->CountySupplyMesh.IsValid() && State->Faces(CountySupply) ? State->CountySupplyMesh.Get() : nullptr;
}

ES47Product FS47MidnightStation::CollectCountySupply()
{
	if (!CountySupplyInReach() || !HandsFreeForCarrier()) return ES47Product::None;
	State->CountySupplyMesh->DestroyComponent();
	State->CountySupplyMesh.Reset();
	const ES47Product Product=State->ReservedCountySupply;
	State->ReservedCountySupply=ES47Product::None;
	return Product;
}

void FS47MidnightStation::Depart(ES47CheckoutDeparture Outcome)
{
	auto& S=*State;
	if(!S.On || S.Visitor==EVisitor::Away) return;
	S.DriverSpeech.Stop();
	RemoveMapPacket();
	S.RemoveTag();
	S.Restless.Departed(S.RestlessFloor); // S5 Restless
	// Only a shot ends the visit at the till. WalkOut and ServedCopy (G-01) both walk.
	if (Outcome==ES47CheckoutDeparture::ShotLocal || Outcome==ES47CheckoutDeparture::ShotCopy)
	{
		const bool bCopy=Outcome==ES47CheckoutDeparture::ShotCopy;
		if(S.Traffic) S.Traffic->DriverGone(); // S4 TRAFFIC: the car stays where it is parked
		S.DropBrokenStock(bCopy);
		S.Gore.CustomerShot(bCopy,S.Patron.At,S.M->Player->GroundAt(S.Patron.At.X,S.Patron.At.Y,ShopFloor),S.Patron.Yaw,S.ShopperRole,
			FVector(S.M->Player->Pos.X,S.M->Player->FloorY+S.M->Player->Eye,S.M->Player->Pos.Z)); // S2 GORE
		if (bCopy) S.Say(TEXT("Green all over the tile. That's coming out of the mop, somehow."));
		// DEATHANIM (s47.caliche.DeathAnims): the customer falls by a death clip and lies in place of S2's body (0 or no clip: as d319)
		if(S.DeathAnim.Die(S.Patron.Rig,S.Patron.Root,bCopy,S.M->Player->EyeUE(),uint32(S.ShopperSerial*7919+S.RosterNight)))
			S.DeathAnim.Follow(&S.Gore,S.Gore.LastShotBody());
		S.ClearCarry(); S.Patron.Remove();
		S.CustomerPath.Reset();
		S.Visitor=EVisitor::Away;
		return;
	}
	S.Visitor=EVisitor::Leaving;
	if (Outcome==ES47CheckoutDeparture::ServedCopy)
	{
		// G-01 (s47.caliche.CopyLeavesWrong, chosen by the shift): the copy turns away from the road, follows the
		// pump-side wall to the blue refuse hopper and stops in the dark past its west end.
		TArray<FVector2D> Route=S.Path(S.Patron.At,S.CopyApproach());
		if (!Route.IsEmpty())
		{
			const FVector2D Spot=S.FreeLurkSpot();
			Route.Add({Spot.X,S.CopyApproach().Y});
			Route.Add(Spot);
			S.bCopyLeaving=true;
			if(S.Traffic) S.Traffic->DriverGone(); // S4 TRAFFIC: the copy never goes back to its car
			S.CustomerPath=MoveTemp(Route);
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: served copy turns for the refuse hopper, not the road (%d legs, watchers %d)"),S.CustomerPath.Num(),S.CopyWatchers.Num());
			return;
		}
		UE_LOG(LogS47MidnightStation,Warning,TEXT("S47 Midnight: no path to the refuse hopper; the served copy leaves by the road"));
	}
	S.CustomerPath=S.Path(S.Patron.At,Pavement);
	if(S.Traffic) S.CustomerPath.Append(S.Traffic->WalkBack()); // S4 TRAFFIC: a local walks on to the car's door (a copy does not)
}

// S1 TrueForm (S47MidnightTurn): the refused copy stays at the till and turns there; the queue waits while its form is inside.
bool FS47MidnightStation::TurnAtTill(int32 Night,int32 Proven)
{
	auto& S=*State;
	if(!S.On || S.Visitor!=EVisitor::Leaving || S.bCopyLeaving || !S.Turn.CanBegin() || S.RemotePresent || !S47MidnightTurn::TurnsAtTill(Night,Proven)) return false;
	if(S.Odd.Busy()) return false; // S3 Odd: no turn with an odd visitor here (the copy walks, as before night 5)
	if(FVector2D::Distance(S.Patron.At,AtTill)>2.) return false; // D320 (S5 Restless): only a copy at the till turns there, never one met mid-walk
	S.BindTurn();
	S.CustomerPath.Reset(); S.ClearCarry(); S.Visitor=EVisitor::Away;
	if(S.Traffic) S.Traffic->DriverGone(); // D320 (S4 TRAFFIC): the copy turns at the till; its car stays for the day driver's audit note
	return S.Turn.Begin(S47MidnightTurn::TakeFigure(S.Patron),S.ShopperRole,Night,S.Punch,S47MidnightTurn::ESite::Till,Proven);
}

bool FS47MidnightStation::TurnHoldsQueue() const { return State->Turn.HoldsQueue(); }

FS47MidnightStockTake FS47MidnightStation::ClosingStock() const
{
	const auto& S=*State;
	FS47MidnightStockTake Stock;
	S.Retail.CloseStock(Stock);
	Stock.InvoiceNight=S.GroceryNight; Stock.InvoiceCents=S.GroceryCost;
	Stock.ReceivedMask=S.GroceryReceived; Stock.Unloaded=S.GroceryUnloaded;
	Stock.CaseLeft=S.CaseLeft; Stock.CaseSize=S.CaseSize; Stock.ParkedMask=S.ParkedCases;
	// s47.caliche.WholeShop: with the switch off Sections stays unrecorded and the card is written as before.
	if (FS47MidnightShelves::Enabled()) S.Shelves.Close(Stock.Sections);
	return Stock;
}

void FS47MidnightStation::RestoreStock(const FS47MidnightStockTake& Stock)
{
	auto& S=*State;
	// s47.caliche.WholeShop: the sections on the card (a fresh shop without them), then the van, last night's cases and the day shift.
	// Called for every clock-in, also with no handover on the card. The day shift follows the card's punch, so a retry is the same night.
	if (S.On && FS47MidnightShelves::Enabled())
	{
		if (Stock.Sections.Recorded && !S.Shelves.Open(Stock.Sections))
			UE_LOG(LogTemp,Warning,TEXT("S47 Midnight: whole shop sections on the card were out of range; fresh shelves"));
		S.Shelves.DayShift(S.Punch,S.RosterNight);
		S.InstallSections();
		S.UpdateSectionDisplay();
		UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop night %d, day shift sold %d; gaps snacks %d motor %d cooler %d travel %d; stockroom %d/%d/%d/%d"),
			S.RosterNight,S.Shelves.DayTaken(),S.Shelves.Gaps(1),S.Shelves.Gaps(2),S.Shelves.Gaps(3),S.Shelves.Gaps(4),
			S.Shelves.BackIn(1),S.Shelves.BackIn(2),S.Shelves.BackIn(3),S.Shelves.BackIn(4));
	}
	if (!Stock.Recorded) return;
	S.Retail.OpenStock(Stock);
	if (Stock.Remaining) S.OpenStockCarton();
	else S.UpdateStockDisplay();
	if (!Stock.InvoiceNight) return;
	S.CaseLeft=Stock.CaseLeft; S.CaseSize=Stock.CaseSize; S.ParkedCases=Stock.ParkedMask;
	S.GroceryNight=Stock.InvoiceNight; S.GroceryCost=Stock.InvoiceCents;
	S.GroceryReceived=Stock.ReceivedMask; S.GroceryUnloaded=Stock.Unloaded;
	if (Stock.ReceivedMask!=7 && S.PrepareGroceryBoxes(S.CaseLeft,S.CaseSize,S.ParkedCases,Stock.Unloaded))
		if (!Stock.Unloaded && !S.SupplyPickup.IsValid()) S.StartSupplyTruck();
}

bool FS47MidnightStation::GroceryOrderAllowed() const
{
	return !State->GroceryDebit && (!State->GroceryCost || State->GroceryReceived==7);
}

// Section cases ordered tonight (s47.caliche.WholeShop) are paid from the same shop funds as the grocery lot.
int32 FS47MidnightStation::GroceryOrderCost() const { return State->GroceryDebit+State->Shelves.OrderCents(); }

bool FS47MidnightStation::OrderSection(int32 Section)
{
	auto& S=*State;
	if (!S.On || !FS47MidnightShelves::Enabled() || !S.Shelves.Order(Section)) return false;
	UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop ordered a %s case, %d cents, tonight %d cents"),
		FS47MidnightShelves::Sections[Section].Label,FS47MidnightShelves::Sections[Section].CaseCents,S.Shelves.OrderCents());
	return true;
}

bool FS47MidnightStation::SectionOrdered(int32 Section) const
{
	return Section>0 && Section<FS47MidnightShelves::SectionCount && (State->Shelves.OrderedMask() & (1<<Section));
}

FString FS47MidnightStation::SectionOrderLine(int32 Section) const
{
	if (Section<=0 || Section>=FS47MidnightShelves::SectionCount) return {};
	const auto& Sec=FS47MidnightShelves::Sections[Section];
	return FString::Printf(TEXT("CALICHE SUPPLY / %s case, %d of each line / $%d.%02d%s"),Sec.Label,Sec.CaseUnits,Sec.CaseCents/100,Sec.CaseCents%100,
		SectionOrdered(Section) ? TEXT(" / ordered, on the next van") : TEXT(""));
}

FString FS47MidnightStation::SectionShelfLog() const
{
	const auto& S=*State;
	if (!S.bSectionsBuilt || !FS47MidnightShelves::Enabled()) return {};
	TArray<FString> Lines;
	for (int32 Section=1; Section<FS47MidnightShelves::SectionCount; ++Section) Lines.Add(S.SectionLine(Section));
	return FString::Join(Lines,TEXT("\n"));
}

FString FS47MidnightStation::SectionReport() const
{
	const auto& S=*State;
	if (!S.bSectionsBuilt || !FS47MidnightShelves::Enabled()) return {};
	const int32 Cents=S.Shelves.SoldCents();
	int32 Gaps=0;
	for (int32 Section=1; Section<FS47MidnightShelves::SectionCount; ++Section) Gaps+=S.Shelves.Gaps(Section);
	// Player text never prints the digits 47: a takings figure that would is given in whole dollars, or without a figure.
	FString Takings=FString::Printf(TEXT("$%d.%02d"),Cents/100,Cents%100);
	if (Takings.Contains(TEXT("47"))) Takings=FString::Printf(TEXT("over $%d"),Cents/100);
	if (Takings.Contains(TEXT("47"))) Takings=TEXT("a few dollars");
	return FString::Printf(TEXT("Shop sections: %d units sold for %s, %d asked for at an empty shelf, %d section cartons shelved, %d gaps at relief."),
		S.Shelves.SoldUnits(),*Takings,S.Shelves.ShortUnits(),S.Shelves.CartonsShelved(),Gaps);
}

bool FS47MidnightStation::OrderGroceries(int32 Price)
{
	auto& S=*State;
	constexpr int Size=FS47MidnightRetail::SupplierCaseSize;
	const std::array<int,3> Full={Size,Size,Size};
	if (!S.On || !GroceryOrderAllowed() || Price<=0 || !S.PrepareGroceryBoxes(Full,Size)) return false;
	if (!S.SupplyPickup.IsValid()) S.StartSupplyTruck();
	if (!S.SupplyPickup.IsValid()) { S.ClearGroceryBoxes(); return false; }
	S.CaseLeft=Full; S.CaseSize=Size; S.ParkedCases=0;
	S.GroceryReceived=0; S.GroceryUnloaded=false; S.GroceryGateHint=false;
	S.GroceryNight=S.RosterNight; S.GroceryDebit=S.GroceryCost=Price;
	return true;
}

FString FS47MidnightStation::GroceryOrderSlip() const
{
	const auto& S=*State;
	if (!S.GroceryCost) return {};
	const FString Status=S.GroceryReceived==7 ? TEXT("Received in full") : S.ParkedCases ? TEXT("Part received") : S.GroceryUnloaded ? TEXT("At west receiving") : S.GroceryGateHint ? TEXT("Awaiting open receiving door") : TEXT("Truck dispatched");
	TArray<FString> Lines;
	for(int32 Row=0;Row<UE_ARRAY_COUNT(GroceryDrops);++Row)
	{
		const TCHAR* Where=!S.CaseLeft[Row] ? TEXT("received") : S.HeldGrocery==Row ? TEXT("in hand") :
			S.LooseBoxes.Contains(S.GroceryBoxes[Row]) ? TEXT("set down on floor") : (S.ParkedCases&(1<<Row)) ? TEXT("lower rack") :
			S.GroceryUnloaded ? TEXT("awaiting pickup") : TEXT("on truck");
		Lines.Add(FString::Printf(TEXT("%s: %s (%d/%d unreceived)"),StockProduct(Row).Name,Where,S.CaseLeft[Row],S.CaseSize));
	}
	int PendingValue=0,PendingCount=0;
	for(int Row=0;Row<3;++Row)
	{
		PendingCount+=S.CaseLeft[Row];
		PendingValue+=S.CaseLeft[Row]*StockProduct(Row).Cents;
	}
	return FString::Printf(TEXT("Supply invoice G-%02d / paid $%d.%02d / %s. %s. In cases: %d units, shelf value $%d.%02d."),S.GroceryNight,S.GroceryCost/100,S.GroceryCost%100,*Status,*FString::Join(Lines,TEXT(", ")),PendingCount,PendingValue/100,PendingValue%100);
}

FString FS47MidnightStation::ReliefCall() const
{
	return State->ExpectedBadge ? FString::Printf(TEXT("Dispatch assigned relief badge C-%d to the service door. Compare the visitor's card before you sign them in."),State->ExpectedBadge) : FString();
}

void FS47MidnightStation::CallMorningRide()
{
	auto& S = *State;
	if (!S.On) return;
	// The day driver parks in the vacated road-side fuel lane, leaving both shop exits free.
	const double Floor = S.M->Player->GroundAt(7993.45,2054.5,4.5);
	S.MorningCar = S.Prop(TEXT("/Game/Free/Vehicles/el_alamo_78/StaticMeshes/el_alamo_78"),
		{7993.45,Floor,2054.5},{512.6,190.9,138.2});
	if (S.MorningCar.IsValid())
	{
		S.MorningCar->SetWorldRotation(FRotator(0,90,0));
		FS47Rect Body;
		Body.Id=TEXT("midnight:morning-ride");
		Body.MinX=7992.5; Body.MaxX=7994.4; Body.MinZ=2052.; Body.MaxZ=2057.;
		S.M->Web->CollidersMutable(TEXT("road")).Add(Body);
	}
	if(S.Traffic) S.Traffic->Morning(); // S4 TRAFFIC: the day driver asks about cars left standing; one at pump 1 is towed
	// G-11 (s47.caliche.Night13Mirror): on the last contract morning the driver wears station coveralls and the clerk's own punch.
	// G-13: on the final night the audit decides: a taken day shift sends the mirrored driver, a clean one the county's own.
	const bool bFinale=S.FinaleMarks>=0;
	const bool bMirror=(!bFinale && MirrorDriverNight(S.RosterNight,CalicheNight13Mirror())) || (bFinale && S.bFinaleTaken);
	MakeFigure(S.M->Web,S.MorningDriver,bMirror ? 0 : 4,false);
	S.MorningDriver.At=XZ(MorningRide.Aim);
	S.MorningDriver.Yaw=180.;
	S.MorningDriver.Draw(S.M->Player,false);
	if(!bMirror)
	{
		S.Say(bFinale ? TEXT("Your ride is here. The day driver waits at the road-side pump with the county handover sheet and an envelope with your name typed on it.")
			: TEXT("Your ride is here. The day driver waits beside the sedan at the road-side pump."));
		if(bFinale) UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: handover morning, county driver, marks %d"),S.FinaleMarks);
		return;
	}
	const double DriverFloor=S.M->Player->GroundAt(MorningRide.Aim.X,MorningRide.Aim.Z,4.5);
	const FVector Chest(MorningRide.Aim.X-.19,DriverFloor+1.30,MorningRide.Aim.Z+.09);
	S.MorningBadge=S.Prop(TEXT("/Engine/BasicShapes/Cube"),Chest,FVector(.55,10,6),TEXT("/Game/Free/Town/gas_station/Materials/M_Paper"));
	S.MorningBadgeText=Component<UTextRenderComponent>(S.M->Web);
	S.MorningBadgeText->SetText(FText::FromString(FString::Printf(TEXT("DESK %03d"),S.Punch)));
	S.MorningBadgeText->SetWorldSize(2.5f);
	S.MorningBadgeText->SetHorizontalAlignment(EHTA_Center);
	S.MorningBadgeText->SetVerticalAlignment(EVRTA_TextCenter);
	S.MorningBadgeText->SetTextRenderColor(FColor(34,28,19));
	S.MorningBadgeText->SetWorldLocationAndRotation(S47Three::ToUE(Chest+FVector(-.005,.03,0)),FRotator(0,180,0));
	S.MorningBadgeText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	S.Say(bFinale ? FString::Printf(TEXT("The day driver is already at the road-side pump in station coveralls. His badge reads DESK %03d. He has the day shift's keys."),S.Punch)
		: FString::Printf(TEXT("Your ride is here. The day driver waits at the road-side pump in station coveralls. His badge reads DESK %03d."),S.Punch));
	UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: night %d mirror, day driver in coveralls with badge DESK %03d"),S.RosterNight,S.Punch);
}

bool FS47MidnightStation::MorningRideInReach() const
{
	return State->On && State->Faces(MorningRide);
}

int32 FS47MidnightStation::TokenBalance() const { return State->Tokens; }

int32 FS47MidnightStation::PrizePins() const { return State->Pins; }

int32 FS47MidnightStation::WheelCashCents() const { return State->WheelDollars*100; }

bool FS47MidnightStation::WheelTurning() const { return State->WheelClock>0.; }

FString FS47MidnightStation::ClubReport() const
{
	return FString::Printf(TEXT("Service club: wallet %d, spins %d, till prizes $%d.00. %s"),
		State->Tokens,State->Spins,State->WheelDollars,*State->LastWin);
}

FString FS47MidnightStation::ClubPrompt() const
{
	const auto& S=*State;
	if(!S.On || !S.WheelDisplay.IsValid()) return {};
	if(S.AimedToken()!=INDEX_NONE) return TEXT("Pick up brass service token");
	if(!S.Faces(WheelMark)) return {};
	const FVector Direction=S47Three::ToUE(WheelMark.Aim)-S.M->Player->EyeUE();
	if(FVector::DotProduct(Direction.GetSafeNormal(),S.M->Player->ForwardUE())<.964) return {};
	return S.WheelClock>0. ? TEXT("Prize wheel turning") : FString::Printf(TEXT("Spin prize wheel / 5 tokens   Wallet %d"),S.Tokens);
}

void FS47MidnightStation::UseServiceClub()
{
	auto& S=*State;
	const int32 Coin=S.AimedToken();
	if(Coin!=INDEX_NONE)
	{
		S.TokensInShop[Coin]->DestroyComponent(); S.TokensInShop[Coin].Reset();
		++S.Tokens; S.UpdatePrizePlate();
		S.Say(FString::Printf(TEXT("Service token found. Wallet: %d."),S.Tokens));
		if (S.M->Audio) S.M->Audio->Beep(1120,.09,.12);
	}
	else if (S.Faces(WheelMark)) S.Spin();
}

bool FS47MidnightStation::NoticeBoardInReach() const
{
	const auto& S=*State;
	return S.On && S.BoardParts.Num()>0 && S.Faces(BoardMark);
}

bool FS47MidnightStation::DinerEditionInReach() const
{
	const auto& S = *State;
	if (!S.On || !S.DinerEdition.IsValid() || !S.Faces(DinerPaper)) return false;
	const FVector Delta = S47Three::ToUE(DinerPaper.Aim) - S.M->Player->EyeUE();
	return FVector::DotProduct(Delta.GetSafeNormal(),S.M->Player->ForwardUE()) > .979;
}

FString FS47MidnightStation::RosterHeading(int32 Night)
{
	// G-13: from the extension night the card counts to 15.
	const int32 Length=ContractLength(Night,ContractEndingOn());
	return Night<=Length ? FString::Printf(TEXT("NIGHT %d OF %d"),Night,Length)
		: FString::Printf(TEXT("OVERTIME SHIFT %d"),Night-RosterLength);
}

FString FS47MidnightStation::RosterResult(int32 Night, bool bPassed)
{
	if(!bPassed) return RosterHeading(Night)+TEXT("   /   No signature. Repeat this shift.");
	// G-13: night 13 is no longer the end. The mirrored driver is the warning; the final sheet has its own headline.
	if(ContractEndingOn() && Night==RosterLength)
		return MirrorDriverNight(Night,CalicheNight13Mirror())
			? TEXT("13 OF 15 SIGNED   /   The day driver signs for the roster under your own punch, in your coveralls. Two shifts remain. The county audits the desk after shift 15.")
			: TEXT("13 OF 15 SIGNED   /   The relief driver takes the roster to the county office. Two shifts remain. The county audits the desk after shift 15.");
	if(ContractEndingOn() && Night>RosterLength && Night<FinalNight)
		return FString::Printf(TEXT("ROSTER   /   %d of %d shifts signed. Next shift: %d, the handover audit."),Night,FinalNight,Night+1);
	if(ContractEndingOn() && Night==FinalNight) return TEXT("15 OF 15 SIGNED   /   Handover audit complete.");
	if(ContractEndingOn() && Night>=ExtensionNight && Night<RosterLength)
		return FString::Printf(TEXT("ROSTER   /   %d of %d shifts signed. Next shift: %d."),Night,FinalNight,Night+1);
	if(Night==RosterLength && MirrorDriverNight(Night,CalicheNight13Mirror()))
		return TEXT("13 OF 13 SIGNED   /   The day driver signs for the roster under your own punch. He takes it to the county office in your coveralls. Your contract is complete. Further shifts are overtime.");
	if(Night==RosterLength) return TEXT("13 OF 13 SIGNED   /   The relief driver takes the finished roster to the county office. Your contract is complete. Further shifts are overtime.");
	if(Night>RosterLength) return RosterHeading(Night)+TEXT("   /   Signed by relief.");
	return FString::Printf(TEXT("ROSTER   /   %d of %d shifts signed. Next shift: %d."),Night,RosterLength,Night+1);
}

bool FS47MidnightStation::BreakerDue(int32 Night)
{
	// G-13: night 14 loses the shop circuit too (15 already does, 15%4==3).
	return Night%4==3 || Night==RosterLength || ReturnNight(Night,ContractEndingOn());
}

bool FS47MidnightStation::BinKnockNight(int32 Night,bool bEcho) { return Night==3 || (bEcho && Night==7); }

bool FS47MidnightStation::TallClerkNight(int32 Seed,int32 Night,bool bEcho)
{
	return bEcho ? (Night==3 || Night==11) : Night==((uint32(Seed)&1u)?3:11);
}

bool FS47MidnightStation::MirrorDriverNight(int32 Night,bool bMirror) { return bMirror && Night==RosterLength; }

FString FS47MidnightStation::BinAnswer(int32 Night,int32 Punch,bool bEcho)
{
	// The echo repeats the clerk's own night-one orders and punch back from the hopper.
	if(bEcho && Night!=3) return FString::Printf(TEXT("From the bin: “DESK %03d, night desk. Card first, then the county file. Why are you still on?”"),Punch);
	return TEXT("From the bin: “I worked the day shift. Why are the pumps still on?”");
}

FString FS47MidnightStation::NoticeText() const
{
	const auto& S=*State;
	TArray<FString> Notes;
	if(S.RosterNight==3) Notes.Add(TEXT("Yard round: the day driver heard knocking in the blue refuse hopper against the pump-side wall. Check its lid during a quiet minute."));
	else if(BinKnockNight(S.RosterNight,CalicheEchoNights()) || ReturnNight(S.RosterNight,ContractEndingOn())) Notes.Add(TEXT("Yard round: knocking in the blue refuse hopper again. Same wall, same lid as night three. Nobody has emptied it since."));
	if(S.RosterNight==6) Notes.Add(TEXT("Front door sensor is live. If it chirps, check the departing shopper for a receipt."));
	if(S.RosterNight==1)
		Notes.Add(TEXT("First night. Start with a driver's card and the county file. Ask about the run before you bag their groceries."));
	if(S.DeliveryDue)
	{
		if(S.CrateShelved) Notes.Add(TEXT("Receiving: crate on the shelf. Handling fee posted."));
		else if(S.RosterNight>=5) Notes.Add(TEXT("Receiving pays $1.50. Sign the slip beside the west receiving ramp. Take the crate to the backroom bins or the reserve grocery display."));
		else Notes.Add(TEXT("The supply pickup is due at the west receiving door. Sign the prepaid slip on the crate."));
	}
	if(S.ExpectedBadge)
		Notes.Add(S.RosterNight>=4 ? TEXT("Relief check pays $1. Dispatch will call with a badge number. Check the visitor at the service door before you sign or turn them away.")
			: TEXT("Expect relief at the service door. Dispatch will phone the badge number. Write it down before you answer the knock."));
	if(BreakerDue(S.RosterNight))
		Notes.Add(S.BreakerReset ? TEXT("Electrical: shop circuit restored.") : S.RosterNight>=7
			? TEXT("Electrical standby pays $1.25. If the shop goes dark, reset the gray breaker beside the service shutter.")
			: TEXT("The shop relay is overheating. If the lights and terminal go out, use the gray breaker beside the service shutter."));
	if(S.RosterNight>=9) Notes.Add(TEXT("The county UV card reader is in service. Use it to inspect the security print."));
	if(S.RosterNight>=2) Notes.Add(TEXT("County maps come in separate packets. Check for a pump receipt before holding a packet."));
	Notes.Add(TEXT("Service club: look for lost brass tokens beside the shelves, cartons, bin, workshop and pumps. Five buy a spin at the wheel beside this board."));
	Notes.Add(TEXT("Fleet car due before midnight. Note the plate, return the nozzle, and match the carbon when dispatch calls."));
	return FString::Join(Notes,TEXT("\n\n"));
}

int32 FS47MidnightStation::ExtraDutyCents() const
{
	const auto& S=*State;
	const bool RightBadge=S.ExpectedBadge==S.ShownBadge;
	const int32 BadgePay=(S.RosterNight>=4 && S.ExpectedBadge && S.ReliefDecided && S.ReliefAdmitted==RightBadge) ? 100 : 0;
	const int32 BreakerPay=(S.RosterNight>=7 && S.BreakerReset) ? 125 : 0;
	return (S.CrateShelved ? 150 : 0)+BadgePay+BreakerPay+S.Restless.CreditCents() // S5 Restless: last night's thief paid
		+S.Odd.CreditCents(); // S3 Odd: the small one's water (cash) and the singer's tip
}

void FS47MidnightStation::CallCountyVisitor(ES47CountyReply Reply)
{
	if(!State->On || State->RosterNight!=13 || Reply==ES47CountyReply::Unanswered || State->ReliefCalled) return;
	State->CountyVisitor=Reply;
	CallRelief();
}

bool FS47MidnightStation::CountyContactMade() const
{
	return State->CountyVisitor!=ES47CountyReply::Unanswered && State->ReliefDecided;
}

void FS47MidnightStation::CallRelief()
{
	auto& S=*State;
	if((!S.ExpectedBadge && S.CountyVisitor==ES47CountyReply::Unanswered) || S.ReliefCalled) return;
	S.ReliefCalled=true;
	const bool Pickup=S.CountyVisitor==ES47CountyReply::Pickup;
	const bool Watch=S.CountyVisitor==ES47CountyReply::Watch;
	MakeFigure(S.M->Web,S.ReliefWorker,Pickup ? 1 : Watch ? 3 : 0,false);
	S.ReliefWorker.At=XZ(ReliefMark.Aim);
	S.ReliefWorker.Yaw=-90.;
	S.ReliefWorker.Draw(S.M->Player,false);
	const FVector Chest=S.Aim(ReliefMark)+FVector(.11,-.08,-.18);
	S.UniformBadge=S.Prop(TEXT("/Engine/BasicShapes/Cube"),Chest,Watch ? FVector(22,.55,13) : FVector(10,.55,6),TEXT("/Game/Free/Town/gas_station/Materials/M_Paper"));
	S.BadgeNumber=Component<UTextRenderComponent>(S.M->Web);
	S.BadgeNumber->SetText(FText::FromString(Watch ? FString(TEXT("MORA / 86-19")) : FString::Printf(TEXT("C-%d"),Pickup ? 613 : S.ShownBadge)));
	S.BadgeNumber->SetWorldSize(2.5f);
	S.BadgeNumber->SetHorizontalAlignment(EHTA_Center);
	S.BadgeNumber->SetVerticalAlignment(EVRTA_TextCenter);
	S.BadgeNumber->SetTextRenderColor(FColor(34,28,19));
	S.BadgeNumber->SetWorldLocationAndRotation(S47Three::ToUE(Chest+FVector(0,.03,-.005)),FRotator(0,-90,0));
	S.BadgeNumber->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	S.Say(Pickup ? TEXT("Dispatch sent the county deputy. Meet the deputy outside the service shutter.")
		: Watch ? TEXT("A woman taps twice on the service shutter, then lowers her voice.") : TEXT("Someone in station uniform is waiting outside the service bay."));
}

bool FS47MidnightStation::ReliefInReach() const
{
	const auto& S=*State;
	return S.On && S.ReliefCalled && !S.ReliefDecided && (S.ReliefWorker.Root.IsValid() || S.ReliefWorker.Static.IsValid()) && S.Faces(ReliefMark);
}

FString FS47MidnightStation::ReliefBadge() const
{
	return FString::Printf(TEXT("Badge on the visitor's uniform: C-%d."),State->ShownBadge);
}

void FS47MidnightStation::DecideRelief(bool bAdmit, bool bHuntAhead)
{
	auto& S=*State;
	if(!ReliefInReach()) return;
	S.ReliefDecided=true;
	S.ReliefAdmitted=bAdmit;
	if(S.UniformBadge.IsValid()) S.UniformBadge->DestroyComponent();
	if(S.BadgeNumber.IsValid()) S.BadgeNumber->DestroyComponent();
	if(S.CountyVisitor!=ES47CountyReply::Unanswered)
	{
		S.ReliefExit=S.Path(S.ReliefWorker.At,Pavement);
		S.Say(S.CountyVisitor==ES47CountyReply::Pickup ? TEXT("The deputy takes the directions and leaves for Elena's pickup.")
			: TEXT("You take Elena's carbon. File it under seal on the shop terminal."));
		return;
	}
	S.ReliefExit=S.Path(S.ReliefWorker.At,bAdmit?BayInside:Pavement);
	S.bReliefCopyStays=bAdmit && bHuntAhead && S.ExpectedBadge && S.ShownBadge!=S.ExpectedBadge && ReliefCopyHunts();
	S.Say(bAdmit?TEXT("You sign the visitor into the service bay. Dispatch will verify the entry."):TEXT("You turn the visitor away and note their badge in the shift book."));
}

FString FS47MidnightStation::PayrollRoster(bool ReadBoard)
{
	auto& S=*State;
	if(ReadBoard) S.bClockChecked=true;
	const FString Other=ReadBoard ? TEXT("   /   No second punch on the drawer sheet.") : FString();
	return FString::Printf(TEXT("Your punch: DESK %03d   /   Cash drawer custodian%s"),S.Punch,*Other);
}

FS47MidnightStation::FYardBinView FS47MidnightStation::YardBinView() const
{
	const auto& S=*State;
	return {int32(S.BinVisit),S.YardLid.IsValid(),S.FoundBinToken,S.HasBinFigure(),S.SpokeAtBin,S.LidAngle,S.BinVisitor.Yaw,S.BinVisitor.Lift,S.BinVisitor.At,S.BinVisitor.DistantEyes[0].IsValid() && S.BinVisitor.DistantEyes[1].IsValid(),
		S.BinVisit==FState::EBin::Watching && S.bWatcherCameraOnly,S.BinPile.Count(),S.BinPile.KindsText()}; // BINPILE: the heap for the co-op guest
}

void FS47MidnightStation::MirrorYardBin(const FYardBinView& View)
{
	auto& S=*State;
	if(!View.Present) { if(S.YardLid.IsValid()) S.ClearYardBin(); S.BinPile.End(); return; } // BINPILE
	const bool Known=S.YardLid.IsValid();
	const auto Last=S.BinVisit;
	const bool WasTaken=S.FoundBinToken;
	const bool HeardAnswer=S.SpokeAtBin;
	S.SpokeAtBin=View.Answered;
	S.InstallYardBin();
	S.BinVisit=static_cast<FState::EBin>(FMath::Clamp(View.Phase,0,4)); S.PoseYardLid(View.Lid); S.FoundBinToken=View.Taken;
	S.BinPile.Mirror(S.BinPileContext(),View.Pile,View.PileKinds); // BINPILE (review 8 Dec): the host's heap under the host's lid
	if(Known && S.M->Audio)
	{
		if(Last==FState::EBin::Rattling && S.BinVisit==FState::EBin::Open) S.M->Audio->Play(TEXT("door_metal"),.42f,S47Three::ToUE(S.AtBin(0,.96,0)),.76f);
		if(Last==FState::EBin::Open && !HeardAnswer && View.Answered) S.PlayBinAnswer();
		if(!WasTaken && View.Taken) S.M->Audio->Beep(1120,.09,.12);
	}
	const bool ShowCoin=!View.Taken && (S.BinVisit==FState::EBin::Open || (S.BinVisit==FState::EBin::Left && View.Lid>10.));
	if(ShowCoin) S.PresentBinToken();
	else if(S.YardCoin.IsValid()) { S.YardCoin->DestroyComponent(); S.YardCoin.Reset(); }
	if(!View.Figure) { if(S.HasBinFigure()) S.BinVisitor.Remove(); return; }
	const bool Moving=S.HasBinFigure() && !S.BinVisitor.At.Equals(View.At,.015);
	// G-05: from night 7 the host's eyes exist only on the station watch, so the partner's main view does not show them either.
	S.bWatcherCameraOnly=View.CameraOnly && S.BinVisit==FState::EBin::Watching;
	if(!S.HasBinFigure()) S.PlaceBinVisitor(View.At,S.BinVisit==FState::EBin::Open);
	for(auto& Eye:S.BinVisitor.DistantEyes) if(Eye.IsValid()) Eye->SetVisibleInSceneCaptureOnly(S.bWatcherCameraOnly);
	S.BinVisitor.At=View.At; S.BinVisitor.Yaw=View.Heading; S.BinVisitor.Lift=View.Lift;
	S.BinVisitor.Draw(S.M->Player,Moving);
}

int32 FS47MidnightStation::YardActionAt(const FVector& Eye,const FVector& Forward) const { return State->BinAction(Eye,Forward); }

FString FS47MidnightStation::YardActionName(int32 Action) { return FState::BinLabel(Action); }

FString FS47MidnightStation::UsePartnerYardBin(int32 Action,const FVector& Eye,const FVector& Forward)
{
	if(!Action || State->BinAction(Eye,Forward)!=Action) return {};
	const FString Feedback=State->ActAtBin(Action);
	State->Say(Feedback);
	return Feedback;
}

void FS47MidnightStation::AdvanceYardBin(int32 ClosedTickets) { State->SetBinOccurrence(State->RosterNight,ClosedTickets); }

void FS47MidnightStation::AdvancePayrollVisit(int32 ClosedTickets)
{
	auto& S=*State;
	if(!S.bExtraScheduled || !S.On || S.bExtraLeft) return;
	if(ClosedTickets>=S.ExtraAtTicket+2)
	{
		S.ExtraPause=0.; S.bExtraLeft=true; S.ExtraRoute.Reset(); return;
	}
	if(S.bExtraPresent || ClosedTickets!=S.ExtraAtTicket) return;
	MakeFigure(S.M->Web,S.ExtraClerk,0,false); // Same station coveralls as the host clerk on the county floor.
	if(!S.ExtraClerk.Root.IsValid() && !S.ExtraClerk.Static.IsValid()) return;
	S.ExtraClerk.At=DoorInside; S.ExtraClerk.Yaw=180.;
	S.ExtraClerk.Draw(S.M->Player,false); S.bExtraPresent=true;
	S.ShowClaimSlip(); S.DrawClaimSlip();
	if(S.M->Audio) S.M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.30f,.At=FVector(DoorInside.X,ShopFloor+1.,DoorInside.Y)});
	S.Say(TEXT("Someone in station coveralls walks past the groceries with a pay slip."));
}

bool FS47MidnightStation::PayrollInReach(UPrimitiveComponent** Target) const
{
	const auto& S=*State;
	if(!S.bExtraPresent || S.bExtraLeft || FVector2D::Distance(S.ExtraClerk.At,XZ(S.M->Player->Pos))>2.45 || !S.AimHitsFigure(S.ExtraClerk)) return false;
	if(Target) *Target=S.ExtraClerk.Rig ? static_cast<UPrimitiveComponent*>(S.ExtraClerk.Rig->Mesh.Get()) : S.ExtraClerk.Static.Get();
	return true;
}

FString FS47MidnightStation::ReadPayrollClaim()
{
	auto& S=*State;
	if(!S.bExtraPresent || S.bExtraLeft) return {};
	S.bExtraMet=true; S.ExtraPause=5.;
	const FVector2D Look=XZ(S.M->Player->Pos)-S.ExtraClerk.At;
	S.ExtraClerk.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Look.Y,Look.X));
	S.ExtraClerk.Draw(S.M->Player,false); S.DrawClaimSlip();
	return FString::Printf(TEXT("“I punched in as DESK %03d. There's a dollar due me for opening the drawer. Sign here.”"),S.Punch);
}

bool FS47MidnightStation::CanHoldPayroll() const { return State->bExtraMet && State->bClockChecked; }

bool FS47MidnightStation::SettlePayroll(bool Pay)
{
	auto& S=*State;
	if(!S.bExtraPresent || !S.bExtraMet || S.bExtraLeft || (!Pay && !CanHoldPayroll())) return false;
	S.PaySlip=Pay ? FState::EPaySlip::Paid : FState::EPaySlip::Held;
	S.bExtraLeft=true; S.ExtraPause=.25; S.ExtraRoute.Reset();
	if(!Pay) { S.ClearCarriedSlip(); S.FileSlipAtBoard(); }
	if(S.M->Audio) S.M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.42f});
	S.Say(Pay ? TEXT("A dollar leaves your drawer. The other clerk folds the signed slip and heads for the door.")
		: TEXT("The duplicate slip is filed on the board. The other clerk leaves empty-handed."));
	return true;
}

int32 FS47MidnightStation::PayrollCost() const { return State->PaySlip==FState::EPaySlip::Paid ? 100 : 0; }

FString FS47MidnightStation::PayrollReport() const
{
	const auto& S=*State;
	if(!S.bExtraMet) return {};
	const TCHAR* Result=S.PaySlip==FState::EPaySlip::Held ? TEXT("duplicate punch held against the original; $0.00 paid")
		: S.PaySlip==FState::EPaySlip::Paid ? TEXT("second opening claim signed; $1.00 removed from drawer")
		: TEXT("second opening claim unsigned; $0.00 paid");
	return FString::Printf(TEXT("Payroll DESK %03d: %s."),S.Punch,Result);
}

bool FS47MidnightStation::ExtraClerkView(FVector2D& At,double& Yaw,bool& Slip) const
{
	const auto& S=*State;
	if(!S.bExtraPresent) return false;
	At=S.ExtraClerk.At; Yaw=S.ExtraClerk.Yaw; Slip=S.PayEnvelope.IsValid();
	return true;
}

bool FS47MidnightStation::TallClerkView(FVector2D& At,double& Heading,bool& Moving) const
{
	const auto& S=*State;
	if(!S.HasDouble()) return false;
	At=S.TallClerk.At; Heading=S.TallClerk.Yaw;
	Moving=S.Double==FState::EDouble::Rushing || S.Double==FState::EDouble::Leaving;
	return true;
}

void FS47MidnightStation::MirrorTallClerk(bool Visible,const FVector2D& At,double Heading,bool Moving)
{
	auto& S=*State;
	if(!S.On) return;
	if(!Visible) { if(S.HasDouble()) S.TallClerk.Remove(); return; }
	if(!S.HasDouble()) { S.PlaceDouble(At); S.DoubleAtDoor(); }
	S.TallClerk.At=At; S.TallClerk.Yaw=Heading; S.TallClerk.Draw(S.M->Player,Moving);
}

int32 FS47MidnightStation::PayrollPunch() const { return State->Punch; }

bool FS47MidnightStation::HeldSlipOnBoard() const { return State->FiledSlipText.IsValid(); }

void FS47MidnightStation::MirrorExtraClerk(bool Visible,const FVector2D& At,double Yaw,bool Slip,int32 Badge,bool Held)
{
	auto& S=*State;
	if((!Held || Badge!=S.Punch) && S.FiledSlipText.IsValid()) S.ClearFiledSlip();
	S.Punch=Badge;
	if(Held && !S.FiledSlipText.IsValid()) S.FileSlipAtBoard();
	if(!Visible) { if(S.bExtraPresent) S.ClearExtraClerk(); return; }
	if(!S.bExtraPresent) { MakeFigure(S.M->Web,S.ExtraClerk,0,false); S.bExtraPresent=true; }
	const bool Moving=!S.ExtraClerk.At.Equals(At,.02);
	S.ExtraClerk.At=At; S.ExtraClerk.Yaw=Yaw; S.ExtraClerk.Draw(S.M->Player,Moving);
	if(Slip) { S.ShowClaimSlip(); S.DrawClaimSlip(); }
	else S.ClearCarriedSlip();
}

int32 FS47MidnightStation::AisleLossCents() const
{
	return (State->AisleLost ? S47Products::Get(ES47Product::Cola).Cents : 0)+State->Restless.LossCents(); // S5 Restless: shrink and a short till
}

void FS47MidnightStation::GoreNextVisitor(bool bCopy) { State->Gore.NextVisitor(bCopy); State->BinPile.NextVisitor(bCopy); } // S2 GORE, BINPILE

int32 FS47MidnightStation::BinPileCents() const { return State->BinPile.FeeCents(); } // BINPILE

S47MidnightBinPile::FCard FS47MidnightStation::BinPileSigned() const { return State->BinPile.SignedCard(); } // BINPILE

int32 FS47MidnightStation::GoreCleanupCents() const { return State->Gore.CleanupCents(); } // S2 GORE

void FS47MidnightStation::Paused() { if(State && State->On) { State->TakeFx.Settle(); State->TakeFreeze(false); /* TAKE-FX: no light or white over a paper */ State->Gore.Quiet(); State->Turn.Settle(); State->Glimpse.Settle(); if(State->DeskRadioReceiver) State->DeskRadioReceiver->Muffle=.78; if(State->DeathAnim.Falling()) State->DeathAnim.StepFalls(1./60.); } } // DEATHANIM: a fall finishes under a paper // S1 TrueForm + S2 GORE (D319), S6 Glimpses

FString FS47MidnightStation::EventsReport() const
{
	const auto& S=*State;
	TArray<FString> Entries;
	if(S.SawBinVisitor) Entries.Add(S.RosterNight<3 ? TEXT("Yard round: pale figure seen on the forecourt.") :
		FString::Printf(TEXT("Yard round: opened the refuse lid. %s %s"),S.SpokeAtBin ? (S.RosterNight!=3 && CalicheEchoNights() ? TEXT("Occupant answered in my words, with my punch.") : TEXT("Occupant answered in the day clerk’s voice.")) : TEXT("No conversation."),
		S.FoundBinToken ? TEXT("One service token recovered; no till payment.") : TEXT("No token recovered.")));
	// G-05: the eyes after night three have their own line; nights 1 and 2 keep the d312 line above.
	if(S.SawWatcher && S.RosterNight>3 && WatcherNights())
		Entries.Add(FString::Printf(TEXT("Yard round: two red points %s. %s"),*WatcherPlace(S.WatcherStep,S.bWatcherCameraOnly),
			S.bWatcherCameraOnly ? TEXT("Only the station watch showed them.") : TEXT("They were looking back.")));
	if(S.Waste==FState::EWaste::Disposed) Entries.Add(TEXT("Closing cleanup: tied bag emptied into the pump-side refuse container."));
	else if(S.Binned) Entries.Add(TEXT("Closing cleanup: aisle clear. Outdoor trash run pending."));
	if (S.AisleReturned) Entries.Add(TEXT("Door check: one cola returned to stock. No sale or shortage."));
	else if (S.AisleLost) Entries.Add(FString::Printf(TEXT("Door check: one cola left unpaid. Stock shortage $%d.%02d."),S47Products::Get(ES47Product::Cola).Cents/100,S47Products::Get(ES47Product::Cola).Cents%100)); // S5 Restless: the cola alone, not the restless losses AisleLossCents now adds
	if(const FString Skin=S.Turn.ReportLine(); !Skin.IsEmpty()) Entries.Add(Skin); // S1 TrueForm
	Entries.Append(S.Restless.ReportLines()); // S5 Restless
	if(const FString Seen=S.Glimpse.ReportLine(); !Seen.IsEmpty()) Entries.Add(Seen); // S6 Glimpses
	Entries.Append(S.Odd.ReportLines()); // S3 Odd
	if(S.SawDouble) Entries.Add(S.DoubleContact ? TEXT("After the outage: the second uniform rushed me and made contact.")
		: S.RousedDouble ? TEXT("After the outage: the second uniform rushed when I fired.")
		: TEXT("After the outage: a tall clerk stood inside the entrance. No transaction."));
	if(S.DeliveryDue)
	{
		if(S.SlipSigned) Entries.Add(TEXT("Supply manifest: clerk signed for one crate of shop stock, prepaid. Nothing charged to the till."));
		else Entries.Add(S.Unloaded ? TEXT("Supply manifest: one prepaid crate delivered; slip still on its lid.") : TEXT("Supply manifest: pickup has not delivered yet."));
		if(S.RosterNight>=5) Entries.Add(S.CrateShelved ? TEXT("Handling: crate shelved, $1.50 earned.") : TEXT("Handling: crate not shelved, $0.00."));
	}
	if(S.ExpectedBadge)
	{
		if(!S.ReliefDecided) Entries.Add(S.ReliefCalled ? TEXT("Relief register: visitor unverified at the service door.") : TEXT("Relief register: dispatch has not called."));
		else if(S.ExpectedBadge==S.ShownBadge) Entries.Add(S.ReliefAdmitted ? TEXT("Relief register: authorized clerk signed in.") : TEXT("Relief register: authorized clerk turned away."));
		else Entries.Add(S.ReliefAdmitted ? TEXT("Relief register: an alien in station uniform gained access.") : TEXT("Relief register: alien copy identified and turned away."));
	}
	if(BreakerDue(S.RosterNight) && S.RosterNight>=7)
		Entries.Add(S.BreakerReset ? TEXT("Electrical: service restored, $1.25 earned.") : TEXT("Electrical: no repair posted."));
	if(S.RosterNight>=4)
	{
		const int32 Duty=ExtraDutyCents();
		Entries.Add(FString::Printf(TEXT("Total extra duty posted to till: $%d.%02d."),Duty/100,Duty%100));
	}
	if (S.GroceryCost)
	{
		int GroceryRevenue=0,Returned=0;
		for(int Row=0;Row<3;++Row)
		{
			GroceryRevenue+=S.Retail.PaidRows()[Row]*StockProduct(Row).Cents;
			Returned+=S.Retail.ReturnedRows()[Row];
		}
		Entries.Add(FString::Printf(TEXT("This shift's grocery receipts: $%d.%02d. Returned to stock after declined sales: %d units."),GroceryRevenue/100,GroceryRevenue%100,Returned));
	}
	Entries.Add(FString::Printf(TEXT("Grocery display: %d units picked, %d picked from the reserve, %d cartons shelved."),S.DisplaySales,S.ReserveSales,S.Retail.CompletedCartons()));
	if (const FString Sections=SectionReport(); !Sections.IsEmpty()) Entries.Add(Sections);
	for (const FString& Note:S.StockoutNotes) Entries.Add(Note);
	if (S.Incidents>0)
		Entries.Add(FString::Printf(TEXT("Incident cleanup: %d/%d cleared to waste; checkout tiles %s."),
			S.DisposedIncidents,S.Incidents,S.WipedThrough==S.Incidents ? TEXT("dry") : TEXT("still stained")));
	if(S.BrokenDoor!=INDEX_NONE) Entries.Add(FString::Printf(TEXT("%s breached. Temporary braces fitted %d, splintered %d."),
		S.BrokenDoor==0 ? TEXT("Front door") : TEXT("Service shutter"),S.FittedBraces,S.SplinteredBraces));
	if(S.Crew.Closed) Entries.Add(S.Crew.Outcome);
	if(const FString Blood=S.Gore.Report(); !Blood.IsEmpty()) Entries.Add(Blood); // S2 GORE
	if(const FString Heap=S.BinPile.ReportLine(); !Heap.IsEmpty()) Entries.Add(Heap); // BINPILE
	return FString::Join(Entries,TEXT("\n"));
}

bool FS47MidnightStation::SidearmInReach() const
{
	const auto& S=*State;
	if(!S.On || !S.Sidearm.IsValid() || !S.Faces(SidearmMark)) return false;
	const FVector Aim=S47Three::ToUE(SidearmMark.Aim)-S.M->Player->EyeUE();
	return FVector::DotProduct(Aim.GetSafeNormal(),S.M->Player->ForwardUE())>.98;
}

void FS47MidnightStation::TakeSidearm()
{
	auto& S=*State;
	if(S.HoldingSidearm || !SidearmInReach()) return;
	if(S.Hand!=EHand::Empty)
	{
		S.Say(TEXT("Put the load down to take the station pistol.")); return;
	}
	auto* Camera=S.M->Player->FindComponentByClass<UCameraComponent>();
	if(!Camera) return;
	auto* Model=S.Sidearm.Get();
	const FBox Bounds=Model->GetStaticMesh()->GetBoundingBox();
	const FVector Size=Bounds.GetSize();
	const double K=23./FMath::Max(1.,Size.GetMax());
	const FRotator Held(0,Size.Y>Size.X?-90.:0.,0);
	S.TrayTransform = Model->GetComponentTransform();
	Model->AttachToComponent(Camera,FAttachmentTransformRules::KeepWorldTransform);
	Model->SetRelativeTransform(FTransform(Held,FVector(38,20,-16)-Held.RotateVector(Bounds.GetCenter()*K),FVector(K)));
	Model->SetCastShadow(false);
	S.HoldingSidearm=true; S.Holstered=false; Model->SetVisibility(true);
	if(S.M->Audio)
	{
		TArray<uint8> Bytes;
		const FString Sample=FPaths::ProjectContentDir()/TEXT("DevWaves/Audio/shot_body.wav");
		if(FFileHelper::LoadFileToArray(Bytes,*Sample,FILEREAD_Silent))
			if(auto Buffer=S47Wa::DecodeWav(Bytes)) S.M->Audio->Buf.Add(TEXT("midnight:pistol"),Buffer);
	}
	S.Say(S47Gamepad::Hint(TEXT("Station pistol. Left mouse to fire, R to reload."),TEXT("Station pistol. RT to fire, LB to reload.")) + FString::Printf(TEXT(" %s to serve or put it back."), *S47Keys::Said(TEXT("use"))));
}

void FS47MidnightStation::ReturnSidearm()
{
	auto& S = *State;
	if (!HasSidearm() || !SidearmInReach()) return;
	S.Sidearm->AttachToComponent(S.M->Web->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
	S.Sidearm->SetWorldTransform(S.TrayTransform);
	// MODEL-LIFT A: the pose saved when it was taken may be the other setting's (the switch or the counter flipped while it was in hand)
	S47CalicheLift::Repose(S.Sidearm.Get());
	S.Sidearm->SetCastShadow(true);
	S.HoldingSidearm = false; S.Holstered=false; S.Sidearm->SetVisibility(true);
	S.ReloadTime = 0.;
	S.Say(TEXT("Station pistol returned to the tray."));
}

bool FS47MidnightStation::HasSidearm() const { return State->On && State->HoldingSidearm; }

FString FS47MidnightStation::PaperPrompt(bool Available,UPrimitiveComponent** Target) const
{
	if(State->WashroomRolls.Holding()) return TEXT("Set down paper roll   /   Fire to toss");
	if(!Available || !HandsFreeForCarrier()) return {};
	const int32 Index=State->WashroomRolls.AimedAt(State->M);
	if(Index==INDEX_NONE) return {};
	if(Target) *Target=State->WashroomRolls.Mesh(Index);
	return TEXT("Pick up paper roll");
}

bool FS47MidnightStation::UsePaper(bool Available)
{
	if(State->WashroomRolls.Holding()) { State->WashroomRolls.Release(State->M,false); State->Hand=EHand::Empty; return true; }
	if(!Available || !HandsFreeForCarrier()) return false;
	const int32 Index=State->WashroomRolls.AimedAt(State->M);
	if(Index==INDEX_NONE) return false;
	State->Carry(EHand::PaperRoll);
	State->WashroomRolls.PickUp(State->M,Index);
	return true;
}

bool FS47MidnightStation::TossPaper()
{
	if(!State->WashroomRolls.Holding()) return false;
	State->WashroomRolls.Release(State->M,true);
	State->Hand=EHand::Empty;
	return true;
}

FString FS47MidnightStation::HeldItemLabel() const
{
	switch (State->Hand)
	{
		case EHand::StockPack:
		{
			const int32 Row=State->Retail.CarriedRow();
			return Row>=0 && Row<UE_ARRAY_COUNT(StockDisplay) ? FString(StockProduct(Row).Name).ToUpper() : TEXT("PACK");
		}
		case EHand::PaperRoll: return TEXT("ROLL");
		case EHand::Mop: return TEXT("MOP");
		case EHand::Carton: return TEXT("CARTON");
		case EHand::Trash: return TEXT("TRASH");
		case EHand::TrashBag: return TEXT("TRASH BAG");
		case EHand::FleetCase: return TEXT("CASE");
		case EHand::Sensor: return TEXT("ALARM");
		case EHand::SupplyCrate: return TEXT("CRATE");
		case EHand::GroceryCrate: return StockProduct(State->HeldGrocery).Name;
		case EHand::IncidentSack: return TEXT("SACK");
		case EHand::BraceSlat: return TEXT("SLAT");
		case EHand::SectionCarton: return FString(FState::SectionLabel(State->HeldSection))+TEXT(" CARTON");
		case EHand::Empty: return TEXT("HANDS");
	}
	return TEXT("HANDS");
}

int32 FS47MidnightStation::TrafficTowedCars() const { return State->On && State->Traffic ? State->Traffic->CarsTowed() : 0; } // PLAY-1208

bool FS47MidnightStation::CarryingBody() const { return State->Gore.CarryingBody(); } // PLAY-1208

bool FS47MidnightStation::HandsFreeForCarrier() const { return State->Hand==EHand::Empty && !Armed() && !State->Turn.Carrying() && !State->Gore.CarryingBody(); } // S1 TrueForm: not with the skin; PLAY-1208: nor a body

void FS47MidnightStation::OpenAnimalTransferDoor() { State->Front(true); }

bool FS47MidnightStation::Armed() const { return HasSidearm() && !State->Holstered; }

bool FS47MidnightStation::SelectBelt(bool bDraw)
{
	auto& S=*State;
	if(!HasSidearm()) return false;
	if(bDraw && S.Hand!=EHand::Empty)
	{
		S.Say(TEXT("Finish carrying the load before using the belt.")); return true;
	}
	if(bDraw && S.Gore.CarryingBody()) { S.Say(TEXT("Put the body down before using the belt.")); return true; } // PLAY-1208
	if(Armed()==bDraw) return true;
	S.Holstered=!bDraw;
	if(S.Sidearm.IsValid()) S.Sidearm->SetVisibility(bDraw);
	if(!bDraw) S.ReloadTime=0.;
	S.Say(bDraw ? TEXT("Sidearm ready.") : TEXT("Belt secured. Hands free.")); return true;
}

int32 FS47MidnightStation::Rounds() const { return State->Cartridges; }

bool FS47MidnightStation::FireSidearm()
{
	auto& S=*State;
	if(!Armed() || S.Caught) return false; // TAKE-FX: no shot from a clerk who is being taken
	if (S.ReloadTime > 0.) return false;
	if(!S.Cartridges)
	{
		if(S.M->Audio) S.M->Audio->Sfx(TEXT("click"));
		S.Say(S47Gamepad::Hint(TEXT("Empty. Press R to reload."),TEXT("Empty. Press LB to reload.")));
		return false;
	}
	--S.Cartridges;
	if(S.M->Audio) S.M->Audio->Sfx(S.M->Audio->Buf.Contains(TEXT("midnight:pistol"))?TEXT("midnight:pistol"):TEXT("metalTap"));
	if(S.M->Player->bHeadMotion) S.M->Player->Shake=FMath::Max(.18,S.M->Player->Shake);
	if(S.HitDouble()) return false;
	if(S.Odd.Shot()) return false; // S3 Odd: the hairy one bellows and goes
	if((S.BinVisit==FState::EBin::Watching || S.BinVisit==FState::EBin::Open) && S.HasBinFigure()
		&& !(S.BinVisit==FState::EBin::Watching && S.bWatcherCameraOnly) && S.SideTargetFirst(S.BinVisitor))
	{
		if(S.BinVisit==FState::EBin::Watching) S.NoteWatcherSeen(false); else S.SawBinVisitor=true;
		S.RunFromBin(); return false;
	}
	if(AtCounter() && S.AimHitsFigure(S.Patron)) return true;
	const FVector2D From=XZ(S.M->Player->Pos);
	{ // S1 TrueForm + S2 GORE (D319): a shot form bleeds black-green and recoils as the hunter does, then goes without its strike
		FVector2D FormAt; double FormHeight=0.;
		if(S.Turn.Target(FormAt,FormHeight))
		{
			FFigure Probe; Probe.At=FormAt; Probe.Stature=FMath::Max(.5,FormHeight/1.85);
			if(S.AimHitsFigure(Probe))
			{
				S.Gore.FigureHit(FormAt,S.M->Player->GroundAt(FormAt.X,FormAt.Y,ShopFloor),FormHeight*.72,FVector(From.X,S.M->Player->FloorY+S.M->Player->Eye,From.Y));
				S.Turn.Shot();
				if(S.Threats) { S.HasLast=true; S.LastSeen=From; S.Lost=0.; }
				return false;
			}
		}
	}
	const bool HighNear=S.Threats && !S.Turn.HoldsHunter() && FVector2D::Distance(S.Alien.At,From)<20.; // S1 TrueForm: not while held inside the customer
	const bool LowNear=S.Threats && S.Duo && FVector2D::Distance(S.Leaper.At,From)<20.;
	if(HighNear || LowNear)
	{
		if(HighNear)
		{
			S.ListenForBell=0.; S.InspectVent=false; S.VentCheck=0.;
			S.HasLast=true; S.LastSeen=From; S.Lost=0.; S.Repath=0.;
		}
		if(LowNear) { S.LastShot=From; S.SearchShot=5.; S.CrawlRepath=0.; }
		double HighDepth=0., LowDepth=0.;
		const bool High=HighNear && S.AimHitsFigure(S.Alien,&HighDepth);
		const bool Low=LowNear && S.AimHitsFigure(S.Leaper,&LowDepth);
		if(Low && (!High || LowDepth<HighDepth))
		{
			S.Gore.FigureHit(S.Leaper.At,S.M->Player->GroundAt(S.Leaper.At.X,S.Leaper.At.Y,ShopFloor),.45,FVector(From.X,S.M->Player->FloorY+S.M->Player->Eye,From.Y)); // S2 GORE
			S.Leap=ELeap::Recover; S.LeapTime=2.; S.Leaper.Lift=0.; S.Leaper.Draw(S.M->Player,false);
			S.Say(FString::Printf(TEXT("The low one tumbles away. %d rounds left."),S.Cartridges)); return false;
		}
		if(High && !S.GazeHeld)
		{
			S.Gore.FigureHit(S.Alien.At,S.M->Player->GroundAt(S.Alien.At.X,S.Alien.At.Y,ShopFloor),1.45,FVector(From.X,S.M->Player->FloorY+S.M->Player->Eye,From.Y)); // S2 GORE
			S.ShotStun=1.5;
			if(CalicheHuntTensionOn()) S.AgitatedTime=8.;
			S.Say(FString::Printf(TEXT("It recoils, then turns toward the report. %d rounds left."),S.Cartridges));
			return false;
		}
		if(CalicheHuntTensionOn())
		{
			S.AgitatedTime=8.;
			if(S.M->Audio) S.M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.52f,.Rate=.55f,.At=FVector(S.Alien.At.X,ShopFloor+1.4,S.Alien.At.Y)});
		}
		S.Say(FString::Printf(TEXT("The report drew its attention. %d rounds left."),S.Cartridges));
	}
	else S.Say(FString::Printf(TEXT("Shot missed. %d rounds left."),S.Cartridges));
	return false;
}

FS47MidnightStation::FShopperView FS47MidnightStation::ShopperView() const
{
	const auto& S=*State;
	FShopperView View{S.ShopperSerial,S.ShopperRole,int32(S.Visitor),S.Patron.At,S.Patron.Yaw,S.CarryPivot.IsValid(),S.LastPackedStock};
	View.Look=S.ShopperLook; // LOCALS40
	return View;
}

void FS47MidnightStation::MirrorShopper(const FShopperView& View)
{
	auto& S=*State;
	const EVisitor Phase=EVisitor(FMath::Clamp(View.Phase,int32(EVisitor::Away),int32(EVisitor::Leaving)));
	if(!S.On) return;
	if(Phase==EVisitor::Away || S.ShopperSerial!=View.Serial)
	{
		S.DriverSpeech.Stop(); S.ClearCarry(); S.Patron.Remove(); S.ShopperSerial=View.Serial;
	}
	if(Phase!=EVisitor::Away)
	{
		if(!S.Patron.Root.IsValid() && !S.Patron.Static.IsValid())
		{
			MakeFigure(S.M->Web,S.Patron,FMath::Clamp(View.Role,0,7),false);
			if(View.Look>=0) S47MidnightLocals40::Dress(S.M->Web,S.Patron.Root.Get(),S.Patron.Rig?S.Patron.Rig->Mesh.Get():nullptr,S.Patron.Static.Get(),View.Look,S.Patron.Stature); // LOCALS40: the host's parts on the guest's figure
		}
		if(View.Carrying && !S.CarryPivot.IsValid() && !View.Bag.IsEmpty())
		{
			const bool LateJoin=S.DisplayedCount==INDEX_NONE;
			if(LateJoin)
			{
				TArray<FS47CheckoutLine> Lines;
				for (ES47Product Product:View.Bag) Lines.Add({Product,true});
				DrawBasket(Lines,FString());
			}
			S.DisplayedCount=View.Bag.Num();
			S.Visitor=EVisitor::Waiting;
			HandOverGroceries();
			if(LateJoin) { S.Patron.At=View.Position; S.CarryBag(.33); S.ClearBasket(); }
		}
		const bool Moving=!S.Patron.At.Equals(View.Position,.02);
		S.Patron.At=View.Position; S.Patron.Yaw=View.Heading; S.Patron.Draw(S.M->Player,Moving);
	}
	S.Visitor=Phase;
}

void FS47MidnightStation::MirrorSidearm(bool OnTray)
{
	if(State->Sidearm.IsValid()) State->Sidearm->SetVisibility(OnTray);
}

int32 FS47MidnightStation::WashFixtureAt(const FVector& Eye,const FVector& Forward) const {return State->Backrooms.FixtureAtView(Eye,Forward);}

FString FS47MidnightStation::WashFixturePrompt(int32 I) const {return State->Backrooms.FixturePrompt(I);}

bool FS47MidnightStation::UseWashFixture(int32 I,const FVector& Eye,const FVector& Forward)
{
	return WashFixtureAt(Eye,Forward)==I && State->Backrooms.RunFixture(I);
}

int32 FS47MidnightStation::RunningWashFixtures() const {return State->Backrooms.RunningFixtures();}

void FS47MidnightStation::MirrorWashFixtures(int32 Mask){State->Backrooms.MirrorFixtures(Mask);}

int32 FS47MidnightStation::WashroomDoors() const { return State->Backrooms.DoorBits(); }

void FS47MidnightStation::MirrorWashroomDoors(int32 Bits) { State->Backrooms.MirrorDoors(Bits); }

int32 FS47MidnightStation::WashroomDoorAtView(const FVector& Eye,const FVector& Forward) const
{
	return State->On ? State->Backrooms.FacingDoor(Eye,Forward) : INDEX_NONE;
}

bool FS47MidnightStation::SetPartnerWashroomDoor(int32 Index,bool Open,const FVector& Eye,const FVector& Forward)
{
	auto& S=*State;
	if(Index<0 || Index>=FS47MidnightBackrooms::DoorCount || WashroomDoorAtView(Eye,Forward)!=Index) return false;
	const FVector Host=S.M->Player->Pos, Guest=S47Three::ToThree(Eye);
	if(!S.Backrooms.SetDoor(Index,Open,FVector2D(Guest.X,Guest.Z),TOptional<FVector2D>(FVector2D(Host.X,Host.Z)),true)) return false; // EASY-USE: by the guest's hand
	S.Repath=0.; S.HuntPath.Reset(); S.CrawlRepath=0.; S.CrawlPath.Reset();
	return true;
}

void FS47MidnightStation::MirrorPower(bool Powered) { if(State->On) State->SetCircuit(Powered); }

void FS47MidnightStation::ReliefInput(double Height,double Yaw,double Pitch,bool Use)
{
	auto& S=*State;
	S.RemoteEye=Height; S.RemoteYaw=Yaw; S.RemotePitch=Pitch; S.RemoteUse=Use; S.RemoteUpdate=FPlatformTime::Seconds();
}

bool FS47MidnightStation::TeamHunt() const { return State->Crew.Active; }

bool FS47MidnightStation::CrewUnable(int32 Who) const { return State->Crew.Active && State->Crew.Clerk[Who].Condition!=ES47ClerkCondition::Working; }

bool FS47MidnightStation::GuestDown() const { return CrewUnable(1); }

FString FS47MidnightStation::CrewPrompt(int32 Who) const
{
	const auto& S=*State;
	if(!S.Crew.Active) return {};
	if(S.Crew.Clerk[Who].Condition!=ES47ClerkCondition::Working) return S.Crew.Readout(Who);
	if(S.MirroredGuest && Who==1 && S.Crew.Clerk[0].Condition==ES47ClerkCondition::Down)
	{
		const auto At=S.Partner.At;
		const FVector Target=S47Three::ToUE(At.X,S.M->Player->GroundAt(At.X,At.Y,ShopFloor)+.63,At.Y);
		const auto Delta=Target-S.M->Player->EyeUE();
		FHitResult Hit;
		if(Delta.Size()<235. && FVector::DotProduct(Delta.GetSafeNormal(),S.M->Player->ForwardUE())>.62
			&& (!S.VisibleHit(S.M->Player->EyeUE(),Target,Hit,true) || Hit.Distance+15.>=Delta.Size()))
			return TEXT("Hold use to help your colleague to their feet");
	}
	else if(S.InHelpingReach(Who)) return TEXT("Hold use to help your colleague to their feet");
	return {};
}

FS47MidnightCrewView FS47MidnightStation::CrewView() const
{
	const auto& S=*State;
	return {S.Crew,S.Alien.At,S.Alien.Yaw,S.ChasingGuest,S.Alien.Root.IsValid() || S.Alien.Static.IsValid()};
}

void FS47MidnightStation::MirrorCrew(const FS47MidnightCrewView& View)
{
	auto& S=*State;
	const bool WasActive=S.Crew.Active;
	S.MirroredGuest=true; S.Crew=View.Status; S.ChasingGuest=View.TargetGuest;
	if(S.Crew.Active && View.TrackerVisible)
	{
		if(!S.Alien.Root.IsValid() && !S.Alien.Static.IsValid()) MakeFigure(S.M->Web,S.Alien,0,true);
		const bool Moving=!S.Alien.At.Equals(View.Tracker,.025);
		S.Alien.At=View.Tracker; S.Alien.Yaw=View.Heading; S.Alien.Draw(S.M->Player,Moving);
	}
	else if(WasActive) S.Alien.Remove();
	S.ApplyClerkCondition(1);
}

#if !UE_BUILD_SHIPPING
void FS47MidnightStation::PlaceTrackerForCrewTest(int32 Target)
{
	auto& S=*State;
	if(!S.Crew.Active || (!S.Alien.Root.IsValid() && !S.Alien.Static.IsValid())) return;
	if (Target == INDEX_NONE)
	{
		// Between the two arranged injuries, resume the live patrol from the rear yard.
		FVector Stand, Aim;
		if (!ensure(Anchor(TEXT("BackYard"), Stand, Aim))) return;
		S.Alien.At = XZ(Stand);
	}
	else
	{
		const auto At=S.CrewPosition(Target);
		S.Alien.At=At+(At-S.CrewPosition(1-Target)).GetSafeNormal()*.44;
	}
	S.HasLast=false; S.HuntPath.Reset(); S.Repath=0.; S.Alien.Draw(S.M->Player,false);
}

bool FS47MidnightStation::VisibleTrackerForCrewTest() const
{
	const auto& F=State->Alien;
	return (F.Rig && F.Rig->Mesh.IsValid() && F.Rig->Mesh->IsVisible()) || (F.Static.IsValid() && F.Static->IsVisible());
}

void FS47MidnightStation::FacePartnerForCrewTest() const
{
	auto& S=*State;
	const auto At=S.Partner.At;
	const FVector Target=S47Three::ToUE(At.X,S.M->Player->GroundAt(At.X,At.Y,ShopFloor)+.63,At.Y);
	const auto D=Target-S.M->Player->EyeUE();
	S.M->Player->Yaw=FMath::Atan2(-D.X,-D.Y); S.M->Player->Pitch=FMath::Atan2(D.Z,FVector2D(D.X,D.Y).Size());
}

#endif
void FS47MidnightStation::ClearPartner()
{
	auto& S=*State;
	if(S.RemotePresent && S.Crew.Active && !S.MirroredGuest) { S.Crew.Disconnect(); S.RemoteUse=false; }
	S.RemotePresent=false;

	S.Partner.Remove();
	if(S.M->Web) S.M->Web->CollidersMutable(TEXT("road")).RemoveAll([](const FS47Rect& R){return R.Id==TEXT("midnight:partner");});
}

FVector2D FS47MidnightStation::GuestCounterSpot() { return XZ(GoodsMark.Stand); }

void FS47MidnightStation::ShowPartner(const FVector2D& At,double Yaw,double Pitch,bool bGuest)
{
	auto& S=*State;
	if(!S.On) return;
	if(!S.Partner.Root.IsValid() && !S.Partner.Static.IsValid()) MakeFigure(S.M->Web,S.Partner,bGuest ? 1 : 0,false);
	const bool Walking=!S.Partner.At.Equals(At,.025);
	if(bGuest)
	{
		const double Now=FPlatformTime::Seconds();
		S.RemotePace=S.RemotePresent ? FVector2D::Distance(S.Partner.At,At)/FMath::Max(.03,Now-S.RemoteUpdate) : 0.;
		S.RemotePresent=true;
	}

	S.Partner.At=At;
	S.Partner.HeadPitch=Pitch;
	S.Partner.Yaw=-90.-FMath::RadiansToDegrees(Yaw);
	S.Partner.Draw(S.M->Player,Walking);
	auto& Rects=S.M->Web->CollidersMutable(TEXT("road"));
	const FString Id(TEXT("midnight:partner"));
	FS47Rect* R=Rects.FindByPredicate([&](const FS47Rect& Rect){return Rect.Id==Id;});
	if(!R) { R=&Rects.AddDefaulted_GetRef(); R->Id=Id; }
	R->MinX=At.X-.19; R->MaxX=At.X+.19; R->MinZ=At.Y-.19; R->MaxZ=At.Y+.19;
}

bool FS47MidnightStation::CanWalkPartner(const FVector2D& From,const FVector2D& To) const
{
	const auto& S=*State;
	auto InClerkArea=[&](const FVector2D& Point) {
		const bool RescueYard=S.Crew.Active && Point.X>=7970. && Point.X<=7996. && Point.Y>=2052. && Point.Y<=2089.;
		return RescueYard || FS47MidnightBackrooms::InWorkArea(Point);
	};
	if(!S.On || !FMath::IsFinite(To.X) || !FMath::IsFinite(To.Y) || !InClerkArea(To)) return false;
	// Short samples keep a diagonal network update inside the actual contiguous assignment.
	const int32 Steps=FMath::CeilToInt(FVector2D::Distance(From,To)/.12);
	for(int32 I=1;I<=Steps;++I)
	{
		const FVector2D At=FMath::Lerp(From,To,double(I)/Steps);
		if(!InClerkArea(At) || !S.M->Player->Walkable(At.X,At.Y)) return false;
	}
	const double Floor=S.M->Player->GroundAt(From.X,From.Y,ShopFloor);
	const double ClerkRadius=S.M->Player->Radius;
	TArray<FS47Rect> Blockers;
	for(const FS47Rect& R:S.M->Web->Colliders())
		if(R.bEnabled && R.MaxX>=FMath::Min(From.X,To.X)-ClerkRadius && R.MinX<=FMath::Max(From.X,To.X)+ClerkRadius
			&& R.MaxZ>=FMath::Min(From.Y,To.Y)-ClerkRadius && R.MinZ<=FMath::Max(From.Y,To.Y)+ClerkRadius)
			Blockers.Add(R);
	Blockers.RemoveAll([Floor](const FS47Rect& R){return R.Id==TEXT("midnight:partner") || Floor<R.MinY || Floor>R.MaxY;});
	// MOVE coordinates are rounded to 0.001 m. A walker sliding on a wall may arrive
	// half a millimetre inside its expanded rectangle after serialization.
	if(!FS47ThreatNavigation::SegmentClearOnGrid(From,To,Blockers,ClerkRadius,.001)) return false;
	const FVector2D Host=XZ(S.M->Player->Pos);
	const auto Nearest=FMath::ClosestPointOnSegment2D(Host,From,To);
	const double StartDistance=FVector2D::Distance(Host,From);
	const bool LeavingOverlap=StartDistance<=.46 && Nearest.Equals(From,.002) && FVector2D::Distance(Host,To)>StartDistance;
	return FVector2D::Distance(Host,Nearest)>.46 || LeavingOverlap;
}

void FS47MidnightStation::MirrorBasket(const FString& Id,TConstArrayView<FS47CheckoutLine> Lines,const FString& Total)
{
	auto& S=*State;
	if (!S.On) return;
	const bool Rebuilding=S.MirroredTicket!=Id;
	if (Rebuilding) S.ClearBasket();
	S.MirroredTicket=Id;
	if (Id.IsEmpty()) return;
	DrawBasket(Lines,Total);
	if (Rebuilding) S.BagGroceries(.33);
}

void FS47MidnightStation::StepCountyFloor(double Dt)
{
	State->Backrooms.StepFixtures(Dt);
	auto& S=*State;
	if(!S.On) return;
	if(Dt>0) S.TakeFx.Step(Dt); // TAKE-FX: the host's takes, mirrored here (MirrorTakeFx)
	S.DriverSpeech.Step(Dt);
	if(S.BinVisit==FState::EBin::Rattling && (S.BinKnock-=Dt)<=0.)
	{
		if(S.M->Audio) S.M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.53f,.Rate=.82f,.At=S.AtBin(0,.95,0)});
		S.BinKnock=8.;
	}
	S.BagGroceries(Dt);
	if(S.Visitor==EVisitor::Leaving) S.CarryBag(Dt);
	if(S.Visitor==EVisitor::Waiting) S.Patron.Draw(S.M->Player,false);
}

// ---- S5 Restless (s47.caliche.Restless) ----
void FS47MidnightStation::RestlessVisit(bool bCopy)
{
	auto& S=*State;
	if(S.On) S.Restless.Visit(S.RestlessFloor,bCopy,S.ShopperSerial);
}

// Not gated on the switch: a customer already walking out when it is turned off must still close the ticket (review 8 Dec).
bool FS47MidnightStation::RestlessWalkoutDue() const { return State->On && State->Restless.WalkoutDue(); }

FS47RestlessCard FS47MidnightStation::RestlessSigned() const { return State->Restless.SignedCard(); }

bool FS47MidnightStation::AtCounter() const { return State->On && State->Visitor==EVisitor::Waiting && !State->Restless.CustomerAway(); } // S5 Restless: not while away from the till

void FS47MidnightStation::SettleBasket(ES47BasketOutcome Outcome)
{
	State->Retail.SettleBasket(Outcome);
	State->UpdateStockDisplay();
	// s47.caliche.WholeShop: the section units this basket held follow the same outcome (nothing is held with the switch off).
	State->Shelves.Settle(Outcome);
	State->UpdateSectionDisplay();
}

const std::array<int,3>& FS47MidnightStation::PaidGroceries() const { return State->Retail.PaidRows(); }

void FS47MidnightStation::ShowBasket(FS47MidnightCounter& Counter)
{
	auto& S = *State;
	// s47.caliche.LocalPatience: an extra the local put back during questioning goes back to its shelf, not into the sale.
	// Taken every call so a put-back never waits for the next customer's basket.
	if (const int32 PutBack=Counter.TakePutBackRows()) { S.Retail.ReturnFromTill(PutBack); S.UpdateStockDisplay(); }
	if (!Counter.HasCustomer() || !AtCounter())
	{
		if (S.DisplayedCount != INDEX_NONE) S.ClearBasket();
		return;
	}
	if (S.UnavailableRows)
	{
		const FString Missing=Counter.RemoveUnavailable(S.UnavailableRows);
		S.UnavailableRows=0;
		if (!Missing.IsEmpty())
		{
			const FString Note=Counter.CustomerName()+TEXT(" left without ")+Missing+TEXT(". No charge.");
			S.StockoutNotes.Add(Note); S.Say(Note);
		}
	}
	// s47.caliche.WholeShop: the shopper came past the other sections. Each product of theirs takes one unit from its facing, once per visit.
	if (FS47MidnightShelves::Enabled() && S.SectionPickSerial!=S.ShopperSerial && !Counter.BaggedCount())
	{
		S.SectionPickSerial=S.ShopperSerial;
		int32 Wanted=0;
		for (const FS47CheckoutLine& Line:Counter.Basket())
			if (FS47MidnightShelves::FacingOf(Line.Product)>=0) Wanted|=FS47MidnightShelves::ProductBit(Line.Product);
		if (Wanted)
		{
			const int32 Empty=S.Shelves.Pick(Wanted);
			S.UpdateSectionDisplay();
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop pick visit %d products 0x%x empty 0x%x"),S.ShopperSerial,Wanted,Empty);
#ifdef S47_COUNTER_REMOVE_PRODUCTS
			// An empty facing is a lost sale, as on the grocery rows. Night one teaches the sections and never costs a sale.
			if (Empty && S.RosterNight<=1) UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop night one, empty facing 0x%x not charged"),Empty);
			const FString Missing=Empty && S.RosterNight>1 ? Counter.RemoveProducts(Empty) : FString();
			if (!Missing.IsEmpty())
			{
				const FString Note=Counter.CustomerName()+TEXT(" found the shelf empty and left without ")+Missing+TEXT(". No charge.");
				S.StockoutNotes.Add(Note); S.Say(Note);
			}
#endif
		}
	}
	S.LastPackedStock.Reset();
	for (const FS47CheckoutLine& Line:Counter.Basket()) S.LastPackedStock.Add(Line.Product);
	DrawBasket(Counter.Basket(),Counter.RegisterDisplay());
}

void FS47MidnightStation::DrawBasket(TConstArrayView<FS47CheckoutLine> Lines,const FString& Total)
{
	auto& S=*State;
	if (S.DisplayedCount==INDEX_NONE) S.OpenBag();
	int32 Bagged=0;
	for (int32 I=0; I<UE_ARRAY_COUNT(S.Groceries); ++I)
	{
		auto& Slot=S.Groceries[I];
		const FS47CheckoutLine Line=Lines.IsValidIndex(I) ? Lines[I] : FS47CheckoutLine{ES47Product::None};
		if (Line.Product!=Slot.Product)
		{
			if (Slot.Mesh.IsValid()) Slot.Mesh->DestroyComponent();
			Slot={};
			Slot.Product=Line.Product;
			if (Line.Product!=ES47Product::None)
			{
				const FVector Bottom(GoodsSpots[I].Aim.X,ShopFloor+.973,GoodsSpots[I].Aim.Z);
				Slot.Mesh=S.Package(Line.Product,Bottom);
				if (Slot.Mesh.IsValid() && S47Products::Get(Line.Product).bLayFlat)
				{
					Slot.Mesh->SetWorldRotation(FRotator(0,0,90));
					const FBoxSphereBounds& Bounds=Slot.Mesh->Bounds;
					Slot.Mesh->AddWorldOffset(S47Three::ToUE(Bottom)-Bounds.Origin+FVector(0,0,Bounds.BoxExtent.Z));
				}
			}
		}
		if (!Line.bBagged) continue;
		++Bagged;
		if (Slot.Mesh.IsValid() && Slot.Position.IsType<FState::FOnBelt>())
			Slot.Position.Emplace<FState::FBagArc>(FState::FBagArc{Slot.Mesh->GetComponentLocation()});
	}
	if (S.DisplayedCount>=0 && Bagged>S.DisplayedCount) S.StoreLook.BagSound(S.M);
	if (S.TillAmountText.IsValid() && (Bagged!=S.DisplayedCount || S.TotalOnDisplay!=Total))
		S.TillAmountText->SetText(FText::FromString(Total));
	S.TotalOnDisplay=Total;
	S.DisplayedCount=Bagged;
}

bool FS47MidnightStation::CardReaderInReach() const
{
	const auto& S = *State;
	if (!AtCounter() || !S.ReaderBase.IsValid() || !S.Faces(ReaderMark)) return false;
	const FVector Target = S47Three::ToUE(ReaderMark.Aim) - S.M->Player->EyeUE();
	return FVector::DotProduct(Target.GetSafeNormal(), S.M->Player->ForwardUE()) >= .993;
}

int32 FS47MidnightStation::ProductSlotInReach() const
{
		return SlotAtView(State->M->Player->EyeUE(),State->M->Player->ForwardUE());
}

int32 FS47MidnightStation::SlotAtView(const FVector& Eye,const FVector& Forward) const
{
	const auto& S=*State;
	if(!AtCounter()) return INDEX_NONE;
	double Best=0.996;
	int32 Pick=INDEX_NONE;
	for (int32 I=0; I<UE_ARRAY_COUNT(GoodsSpots); ++I)
	{
		const auto& Slot=S.Groceries[I];
		if (!Slot.Position.IsType<FState::FOnBelt>() || !Slot.Mesh.IsValid()) continue;
		const FVector Target=Slot.Mesh->Bounds.Origin-Eye;
		FHitResult Hit;
		if(Target.SizeSquared()>FMath::Square(245.) || (S.VisibleHit(Eye,Slot.Mesh->Bounds.Origin,Hit) && Hit.Distance+38.<Target.Size())) continue;
		const double Dot=FVector::DotProduct(Target.GetSafeNormal(),Forward);
		if (Dot>Best) { Pick=I; Best=Dot; }
	}
	return Pick;
}

bool FS47MidnightStation::RegisterInReach() const
{
	const auto& S=*State;
	return RegisterAtView(S.M->Player->EyeUE(),S.M->Player->ForwardUE());
}

bool FS47MidnightStation::RegisterAtView(const FVector& Eye,const FVector& Forward) const
{
	const FVector A=S47Three::ToUE(RegisterKeys.Aim);
	const FVector Target=A-Eye;
	if (!AtCounter() || Target.SizeSquared()>FMath::Square(245.) || Eye.Y<=A.Y) return false;
	const auto Dressing=State->M->StationDressing;
	const auto* Body=Dressing ? Dressing->PlacedModel(TEXT("register")) : nullptr;
	FHitResult Hit;
	if (!Body || !Body->GetStaticMesh())
		return FVector::DotProduct(Target.GetSafeNormal(),Forward)>.997 && (!State->VisibleHit(Eye,A,Hit) || Hit.Distance+38.>=Target.Size());

	// The keypad is on the drawer side of this model (+X in mesh space), below the pole display.
	const FBox MeshBounds=Body->GetStaticMesh()->GetBoundingBox();
	const FVector Size=MeshBounds.GetSize();
	const FBox Keypad(MeshBounds.Min+Size*FVector(.51,.06,.27),MeshBounds.Min+Size*FVector(1.02,.94,.69));
	const FVector RayEnd=Eye+Forward*(Target.Size()+24.);
	const FTransform& Frame=Body->GetComponentTransform();
	const FVector LocalEye=Frame.InverseTransformPosition(Eye);
	const FVector LocalEnd=Frame.InverseTransformPosition(RayEnd);
	return FMath::LineBoxIntersection(Keypad,LocalEye,LocalEnd,LocalEnd-LocalEye) &&
		(!State->VisibleHit(Eye,RayEnd,Hit) || Hit.GetComponent()==Body || Hit.Distance+12.>=Target.Size());
}

void FS47MidnightStation::SaleSound() const { State->StoreLook.SaleSound(State->M); }

bool FS47MidnightStation::ShopPowerOut() const { return State->CircuitOut; }

void FS47MidnightStation::TripShopCircuit()
{
	auto& S=*State;
	if(!S.On || S.CircuitOut || !S.BreakerBox.IsValid()) return;
	S.SetCircuit(false);
	if(S.M->Audio) S.M->Audio->Sfx(TEXT("switch"), FS47Sound{.Gain=.72f,.Rate=.58f,.At=Breaker.Aim});
	S.Say(TEXT("The power is out. Follow the red emergency lights past the shelves into the service bay."));
	UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: shop circuit tripped; fluorescent fittings remain visible"));
}

void FS47MidnightStation::StepPrepareTension(double Remaining)
{
	if(!State || !State->On || (!CalicheHuntTensionOn())) return;
	if(Remaining<=20. && State->PrepareCue<1)
	{
		State->PrepareCue=1;
		if(State->M->Audio) State->M->Audio->Sfx(TEXT("switch"),FS47Sound{.Gain=.32f,.Rate=.55f,.At=Breaker.Aim});
	}
	if(Remaining<=6. && State->PrepareCue<2)
	{
		State->PrepareCue=2;
		FS47CalicheFx::TriggerPowerArc(State->M,S47Three::ToUE(7981.11,8.20,2070.31));
	}
}

UStaticMeshComponent* FS47MidnightStation::CountyMonitor() const { return State->Terminal.Get(); }

bool FS47MidnightStation::DispatchPhoneInReach() const
{
	const auto& S=*State;
	if(!S.On || !DispatchPhoneMesh() || !S.M->Player) return false;
	const FVector ToPhone=S47Three::ToUE(DispatchPhoneMark.Aim)-S.M->Player->EyeUE();
	return FVector::DotProduct(ToPhone.GetSafeNormal(),S.M->Player->ForwardUE())>.979 && S.Faces(DispatchPhoneMark);
}

UPrimitiveComponent* FS47MidnightStation::DispatchPhoneMesh() const
{
	const auto Dressing=State->M->StationDressing;
	return Dressing ? Dressing->PlacedModel(TEXT("dispatchPhone")) : nullptr;
}

void FS47MidnightStation::RingDispatchPhone(float Gain) const
{
	if(State->M->Audio) State->M->Audio->Sfx(TEXT("phoneRing"),FS47Sound{.Gain=Gain,.At=DispatchPhoneMark.Aim});
}

bool FS47MidnightStation::TerminalInReach() const
{
	return State->On && State->M->Player && TerminalAtView(State->M->Player->EyeUE(),State->M->Player->ForwardUE());
}

bool FS47MidnightStation::TerminalAtView(const FVector& Eye,const FVector& Forward) const
{
	const auto& S=*State;
	if (!S.On || !S.Terminal.IsValid()) return false;
	const FVector Screen=S47Three::ToUE(S.Aim(TerminalMark)), Delta=Screen-Eye;
	if (Delta.SizeSquared()>FMath::Square(245.) || FVector::DotProduct(Delta.GetSafeNormal(),Forward)<.965) return false;
	FHitResult Hit;
	return !S.VisibleHit(Eye,Screen,Hit) || Hit.Distance+38.>=Delta.Size();
}

bool FS47MidnightStation::CounterInReach() const
{
	return State->On && State->Faces(Marks[0]);
}

UPrimitiveComponent* FS47MidnightStation::DriverMesh() const
{
	const auto& Guest=State->Patron;
	if (Guest.Rig && Guest.Rig->Mesh.IsValid()) return Guest.Rig->Mesh.Get();
	return Guest.Static.Get();
}

UPrimitiveComponent* FS47MidnightStation::ProductMesh(int32 Slot) const
{
	if (Slot<0 || Slot>=UE_ARRAY_COUNT(State->Groceries)) return nullptr;
	const auto& Item=State->Groceries[Slot];
	return Item.Position.IsType<FState::FOnBelt>() ? Item.Mesh.Get() : nullptr;
}

UPrimitiveComponent* FS47MidnightStation::ReaderMesh() const { return State->ReaderLift.IsValid() && !State->ReaderLift->bHiddenInGame ? State->ReaderLift.Get() : State->ReaderBase.Get(); }

void FS47MidnightStation::FocusOn(UPrimitiveComponent* Target) { State->Focus.Set(Target); }

bool FS47MidnightStation::DriverWithinGreetingRange() const
{
	if (!AtCounter()) return false;
	const auto& S=*State;
	if (FVector2D::DistSquared(XZ(S.M->Player->Pos),S.Patron.At)>FMath::Square(3.15)) return false;
	const FVector Eye=S.M->Player->EyeUE();
	const FVector Face=S47Three::ToUE(S.Patron.At.X,S.M->Player->GroundAt(S.Patron.At.X,S.Patron.At.Y,ShopFloor)+1.56,S.Patron.At.Y);
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(CalicheGreeting),true,S.M->Player.Get());
	return !S.M->Web->GetWorld()->LineTraceSingleByChannel(Hit,Eye,Face,ECC_Visibility,Q) || Hit.Distance+17.>=FVector::Distance(Eye,Face);
}

void FS47MidnightStation::SpeakDriver(const FString& Words)
{
	if (AtCounter() && State->Patron.Rig) State->DriverSpeech.Begin(State->Patron.Rig->Mesh.Get(),Words);
}

double FS47MidnightStation::DriverReplyLeft() const { return State->DriverSpeech.SecondsLeft(); }

void FS47MidnightStation::StepDriverSpeech(double Dt)
{
	State->DriverSpeech.Step(Dt);
}

bool FS47MidnightStation::DriverInReach() const
{
	const auto& S=*State;
	return AtCounter() && FVector2D::Distance(XZ(S.M->Player->Pos),S.Patron.At)<3.0
		&& S.AimHitsFigure(S.Patron);
}

bool FS47MidnightStation::HuntActive() const { return State->On && State->Threats>0; }

int32 FS47MidnightStation::Health() const { return State->ClerkHealth; }

FString FS47MidnightStation::HuntCondition() const
{
	if(State->Crew.Active || State->Crew.Closed) return State->Crew.Readout(0);
	if(State->DressingTime>0.) return FString::Printf(TEXT("Health %d/100   /   wrapping dressing"),State->ClerkHealth);
	const FString Shoulder=State->HealthCap<100 ? FString::Printf(TEXT(" / stiff shoulder, limit %d"),State->HealthCap) : FString();
	return FString::Printf(TEXT("Health %d/100%s%s"),State->ClerkHealth,*Shoulder,State->DressingUsed ? TEXT(" / first-aid tin empty") : TEXT(""));
}

bool FS47MidnightStation::WasCaught() const { return State->Caught; }

// TAKE-FX (S47MidnightTakeFx.h): the closing sheet waits for a taking's white; the host's last take for the co-op snapshot and the guest's copy
bool FS47MidnightStation::TakeFxHolds() const { return State->On && State->TakeFx.HoldsReport(); }

bool FS47MidnightStation::TakeFxView(int32& Serial,int32& Kind,FVector2D& At,double& Floor,int32& Who,int32& Door) const
{
	Serial=State->TakeFx.Serial();
	if(!State->On || Serial<=0 || !S47MidnightTakeFx::On()) return false;
	State->TakeFx.Last(Kind,At,Floor,Who,Door);
	return true;
}

void FS47MidnightStation::MirrorTakeFx(int32 Serial,int32 Kind,const FVector2D& At,double Floor,int32 Who,int32 Door)
{
	if(State->On) State->TakeFx.Mirror(Serial,Kind,At,Floor,Who,Door,1); // (the guest is the relief, 1)
}

int32 FS47MidnightStation::WorkDone() const { return int32(State->Retail.StockWorkDone())+int32(State->Clean)+int32(State->Binned); }

FS47MidnightReview FS47MidnightStation::ReviewShop(const FString& CustomerSign) const
{
	FS47MidnightReview Result;
	for (int32 Row=0; Row<FS47MidnightRetail::RowCount; ++Row)
	{
		Result.Shelf[Row]=State->Retail.Stock(Row);
		Result.Reserve[Row]=State->Retail.ReserveStock(Row);
	}
	Result.bApronClean=State->Clean;
	Result.bAisleClear=State->Binned;
	Result.bCounterClear=State->WipedThrough==State->Incidents && State->DisposedIncidents==State->Incidents;
	// S2 GORE: blood left in the shop (or a body on the tile) is the counter needing cleanup, in the customer's own words
	if(State->Gore.ClustersLeft()>0 || State->Gore.BodiesLeft()>0) { Result.bCounterClear=false; Result.bBlood=FS47MidnightGore::On(); }
	// BINPILE (review 8 Dec): this visitor, a local, slowed at what hangs over the yard bin's rim on the way in: their comment and the Bin label
	Result.bBinSeen=State->BinPile.VisitorSlowed();
	Result.Sign=CustomerSign;
	return Result;
}

FString FS47MidnightStation::Condition() const
{
	const auto& S = *State;
	FString Survey=FString::Printf(TEXT("Grocery shelf: %d/9 on display, %d cartons signed   /   Forecourt: %s   /   Store aisle: %s"),
		9-S.Retail.Missing(),S.Retail.CompletedCartons(), S.Clean ? TEXT("clean") : TEXT("oily"), S.Binned ? TEXT("clear") : S.Hand == EHand::Trash ? TEXT("cups bagged for disposal") : TEXT("discarded cups"));
	if (S.Incidents>0)
		Survey+=FString::Printf(TEXT("   /   Checkout: %s, tile %s"), S.DisposedIncidents==S.Incidents ? TEXT("waste cleared") :
			S.CarriedIncidents>0 && S.CarriedIncidents+S.DisposedIncidents==S.Incidents ? TEXT("sack awaiting disposal") : TEXT("broken stock on floor"),
			S.WipedThrough==S.Incidents ? TEXT("dry") : TEXT("stained"));
	return Survey;
}

bool FS47MidnightStation::FitForecourtAlarm()
{
	auto& S = *State;
	if (!S.On) return false;
	if (!S.Alarm.IsValid())
		S.Alarm = S.Prop(TEXT("/Game/Free/MailJeep/SM_MailJeep_Beacon"), {7982.43,7.39,2067.97}, {16,16,18});
	return S.Alarm.IsValid();
}

bool FS47MidnightStation::OrderFleetCase()
{
	auto& S = *State;
	if (!S.On || S.bFleetOrder || S.Pump != EPump::Off) return false;
	const FVector Location(WholesaleShelf.Aim.X, ShopFloor, WholesaleShelf.Aim.Z);
	S.FleetBox = S.Prop(TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox03"), Location, {44,33,44});
	if (!S.FleetBox.IsValid()) return false;
	S.FleetCaseHome=S.FleetBox->GetComponentTransform();
	S.bFleetOrder = true;
	return true;
}

bool FS47MidnightStation::FleetCaseDelivered() const { return State->bCaseDelivered; }

int32 FS47MidnightStation::StockBinInReach() const
{
	if (State->Hand!=EHand::Empty) return INDEX_NONE;
	// s47.caliche.WholeShop: a section carton looked at more directly than a grocery bin takes the use (never with the switch off).
	const int32 Row=State->BinInReach();
	return State->SectionCartonBeatsBin(Row) ? INDEX_NONE : Row;
}

FString FS47MidnightStation::StockBinName(int32 Row) const
{
	return Row>=0 && Row<UE_ARRAY_COUNT(StockDisplay) ? FString(StockProduct(Row).Name) : FString();
}

FString FS47MidnightStation::StockCountStatus(int32 Row) const
{
	const auto& R=State->Retail;
	if (R.NeedsRecount(Row)) return TEXT("Count disagrees with receiving. Recount the packs. Pick on hold.");
	return R.LastCount(Row)<0 ? FString(TEXT("No count signed this shift.")) :
		FString::Printf(TEXT("Last signed count: %d packs."),R.LastCount(Row));
}

bool FS47MidnightStation::SignStockCount(int32 Row,int32 Count)
{
	return Row==StockBinInReach() && State->Retail.SignCount(Row,Count);
}

bool FS47MidnightStation::CanLiftStock(int32 Row) const
{
	return State->Hand==EHand::Empty && !State->bUnpacking && State->Retail.CanPick(Row);
}

bool FS47MidnightStation::LiftStock(int32 Row)
{
	auto& S=*State;
	if (Row!=StockBinInReach() || !CanLiftStock(Row)) return false;
	auto* Camera=S.M->Player->FindComponentByClass<UCameraComponent>();
	if (!Camera) return false;
	auto* Pack=S.StockPackage(Row,S.StockBins[Row].Aim);
	if (!Pack) return false;
	if (!S.Retail.PickPack(Row)) { Pack->DestroyComponent(); return false; }
	S.Carry(EHand::StockPack); S.CarriedStockPack=Pack;
	Pack->AttachToComponent(Camera,FAttachmentTransformRules::KeepWorldTransform);
	Pack->SetRelativeLocationAndRotation(FVector(38.,20.,-18.),FRotator(0,14,0));
	S.UpdateStockDisplay();
	return true;
}

FString FS47MidnightStation::StockCountReport() const
{
	const auto& R=State->Retail;
	TArray<FString> Lines;
	for (int32 Row=0;Row<UE_ARRAY_COUNT(State->StockBins);++Row)
	{
		if (R.NeedsRecount(Row)) Lines.Add(StockBinName(Row)+TEXT(" — recount outstanding"));
		else if (R.LastCount(Row)>=0) Lines.Add(FString::Printf(TEXT("%s — signed count %d"),StockProduct(Row).Name,R.LastCount(Row)));
	}
	if (Lines.IsEmpty()) return {};
	return FString::Printf(TEXT("Stock sheet: %s. Corrected discrepancies: %d. Packs shelved by hand: %d. Taken by shoppers: %d."),
		*FString::Join(Lines,TEXT("; ")),R.CorrectedVariances(),R.ManualPacks(),R.HandPacksTaken());
}

FString FS47MidnightStation::WorkHint() const
{
	const auto& S=*State;
	if(S.Hand==EHand::GroceryCrate) return FString::Printf(TEXT("Carry the %s case to its labelled bin. Excess units stay on the lower rack."),StockProduct(S.HeldGrocery).Name);
	if(S.Hand==EHand::StockPack) return FString::Printf(TEXT("Carry the %s pack to its grocery shelf, or return it to the labelled bin."),StockProduct(S.Retail.CarriedRow()).Name);
	if(S.Hand==EHand::IncidentSack) return TEXT("Take the incident sack to the waste bin by the back wall.");
	if(S.Hand==EHand::Empty && S.DisposedIncidents<S.Incidents) return TEXT("Bag the broken stock on the customer side of the counter and carry it to the waste bin.");
	if(S.Hand==EHand::Mop && S.WipedThrough>=S.Incidents) if(const FString Blood=S.Gore.WorkHint(); !Blood.IsEmpty()) return Blood; // S2 GORE
	if(S.Hand==EHand::Mop) return S.WipedThrough<S.Incidents ? TEXT("Mop the spill by the checkout.") : TEXT("Hang the mop back in the janitor room.");
	if(S.Hand==EHand::Empty && S.WipedThrough<S.Incidents) return TEXT("Get the mop from the janitor room off the stockroom and clean the checkout tiles.");
	if(S.Hand==EHand::SupplyCrate) return TEXT("Receiving: carry the signed crate to the backroom bins or the grocery display. Handling fee $1.50.");
	if (S.Hand == EHand::FleetCase) return TEXT("Take the wholesale case to the driver at the regular pump before returning the nozzle.");
	if(S.Hand==EHand::Carton) return TEXT("Take the carton to the last grocery shelf in the shop.");
	if(S.Hand==EHand::SectionCarton) return FString::Printf(TEXT("Take the %s carton to the %s shelf. Each use there stocks the next product."),FState::SectionLabel(S.HeldSection),FState::SectionLabel(S.HeldSection));
	if(S.Hand==EHand::Trash) return TEXT("Take the cups to the bin by the back wall.");
	if(S.Hand==EHand::TrashBag) return TEXT("Carry the tied bag to the outdoor refuse container on the pump side.");
	if(S.Waste==FState::EWaste::Full) return TEXT("The shop waste bin is full. Tie the bag and take it outside.");
	if(S.Waste==FState::EWaste::Parked) return TEXT("Pick up the tied bag where you set it down.");
	if(S.bUnpacking) return FString::Printf(TEXT("The open grocery carton holds %s next. Find its label on the display."),StockProduct(S.Retail.NextRow()).Name);
	for(int32 Row=0; Row<FS47MidnightRetail::RowCount; ++Row)
		if(S.Retail.NeedsRecount(Row)) return FString::Printf(TEXT("Backroom: recount the %s bin."),StockProduct(Row).Name);
	if(S.Retail.CanPackCarton() && !S.Retail.StockWorkDone()) return TEXT("Restock from the carton behind the till or a backroom bin.");
	if(S.bSectionsBuilt && FS47MidnightShelves::Enabled())
		for(int32 Section=1; Section<FS47MidnightShelves::SectionCount; ++Section)
			if(S.Shelves.LowFacings(Section) && S.Shelves.CanPack(Section))
				return FString::Printf(TEXT("The %s shelf is running low. Its carton is on the stockroom rack."),FState::SectionLabel(Section));
	if(!S.Clean) return TEXT("Forecourt: soak up the oil on the shop side of the pump island.");
	if(!S.Binned) return TEXT("Cleaning: collect the paper cups by the first shelf and empty them into the bin.");
	return TEXT("Shelves filled. Forecourt clean. Waste collected.");
}

FString FS47MidnightStation::Prompt() const
{
	const auto& S=*State;
	if(!S.On || S.Caught) return {};
	const FUseTrace UseTrace; // EASY-USE
	if(const FString Skin=S.Turn.ShellPrompt(); !Skin.IsEmpty()) return Skin; // S1 TrueForm: the skin on the floor or in hand
	if(const FString Body=S.Gore.BodyPrompt(S.AtBin(.42,.95,0),S.BodyHandsFree()); !Body.IsEmpty()) return Body; // PLAY-1208: a shot body carried out
	if(!S.Threats && S.Hand==EHand::Empty) if(const FString OddAsk=S.Odd.Prompt(); !OddAsk.IsEmpty()) return OddAsk; // S3 Odd: the water, the tip, the torn bags
	if(const int32 Action=S.LocalBinAction(HandsFreeForCarrier())) return S.BinLabel(Action);
	if(const auto Waste=S.WasteUse(HandsFreeForCarrier()); Waste!=FState::EWasteUse::None) return S.WastePrompt(Waste);
	if (S.CanQuestionAisleVisitor())
		return S.AislePhase==FState::EAisle::Question ? TEXT("Ask for the cola back") : TEXT("Ask this shopper for a receipt");
	if(FString Ask=S.Restless.ConfrontPrompt(S.RestlessFloor); !Ask.IsEmpty()) return Ask; // S5 Restless
	const int32 Bin=S.BinInReach();
	if(S.Hand==EHand::GroceryCrate && Bin!=INDEX_NONE) return FString::Printf(TEXT("Receive purchased %s at %s bin (%d of %d units fit)"),StockProduct(S.HeldGrocery).Name,StockProduct(Bin).Name,Bin==S.HeldGrocery ? S.ReceivingNow(Bin) : 0,S.CaseLeft[S.HeldGrocery]);
	const int32 Parcel=S.GroceryInReach();
	if(Parcel!=INDEX_NONE)
	{
		if (S.ParkedCases & (1<<Parcel)) return FString::Printf(TEXT("Unpack %d of %d %s into bin"),S.ReceivingNow(Parcel),S.CaseLeft[Parcel],StockProduct(Parcel).Name);
		return FString::Printf(TEXT("Lift paid %s case (%d units)"),StockProduct(Parcel).Name,S.CaseLeft[Parcel]);
	}
	if(S.Hand==EHand::StockPack)
	{
		const int32 Facing=S.ShelfInReach();
		if(Facing!=INDEX_NONE) return FString::Printf(TEXT("Stock %s shelf with carried %s"),StockProduct(Facing).Name,StockProduct(S.Retail.CarriedRow()).Name);
		if(Bin!=INDEX_NONE) return FString::Printf(TEXT("Return pack to %s bin"),StockProduct(Bin).Name);
	}
	if(Bin!=INDEX_NONE && S.Hand==EHand::Empty && !S.SectionCartonBeatsBin(Bin)) return FString::Printf(TEXT("Count %s bin / backroom stock sheet"),StockProduct(Bin).Name);
	// s47.caliche.WholeShop: section cartons on the stockroom rack and the shelves they belong to. Empty with the switch off.
	const FString SectionWork=S.SectionPrompt();
	if(!SectionWork.IsEmpty()) return SectionWork;
	const FString Brace=S.BracePrompt();
	if(!Brace.IsEmpty()) return Brace;
	if(const FString Staff=S.StaffRoom.Prompt(S.Threats>0,S.HideActive() && S.Hand==EHand::Empty); !Staff.IsEmpty()) return Staff; // STAFF ROOM: the end locker (the notes and the window read through the fixture below, every mode)
	const FString Light=S.Backrooms.LightPrompt();
	if(!Light.IsEmpty()) return Light;
	const FString Washroom=S.Backrooms.DoorPrompt();
	if(!Washroom.IsEmpty()) return Washroom;
	const int32 Fixture=WashFixtureAt(S.M->Player->EyeUE(),S.M->Player->ForwardUE());
	// PLAY-1208: the janitor's or a washroom sink (fixtures 2 and 3; the staff room's notes read through the same hook from SpotBase up)
	if(S.Hand==EHand::Mop && S.Gore.MopWaterDirty() && !S.Faces(IncidentMop) && ((Fixture>=2 && Fixture<4) || S.Faces(JanitorSink))) return TEXT("Change the mop water");
	if(Fixture!=INDEX_NONE && Fixture<S47CalicheLift::IceFixtureBase) return WashFixturePrompt(Fixture); // (MODELS5 review: the ice box's doors after the pump, plate, first-aid and door actions, below)
	if(S.AtFirstAid())
	{
		if(S.DressingUsed) return TEXT("First-aid tin / empty");
		if(S.ClerkHealth==100) return TEXT("Check first-aid tin");
		return S.DressingTime>0. ? TEXT("Wrapping dressing / stay by the tin") : TEXT("Use first-aid dressing");
	}
	if(S.Hand==EHand::IncidentSack && S.Faces(Marks[5])) return TEXT("Dispose of incident sack");
	if(S.Hand==EHand::Empty && S.Incidents>S.DisposedIncidents && S.Faces(IncidentParcel)) return TEXT("Bag the broken stock");
	if(S.Hand==EHand::Mop && S.WipedThrough<S.Incidents && S.Faces(IncidentSpill))
		return S.WipeSeconds>0. ? TEXT("Mopping checkout tiles") : TEXT("Mop checkout spill");
	if(S.Mop.IsValid() && S.Faces(IncidentMop))
	{
		if(S.Hand==EHand::Empty) return TEXT("Take the mop");
		if(S.Hand==EHand::Mop) return TEXT("Hang up the mop");
	}
	if(S.Hand==EHand::Mop) if(const FString Blood=S.Gore.MopPrompt(XZ(S.M->Player->Pos)); !Blood.IsEmpty()) return Blood; // S2 GORE
	if(!S.SlipSigned && S.SupplyPaper.IsValid() && S.Faces(DeliverySlip)) return TEXT("Sign the prepaid delivery slip");
	if(S.RosterNight>=5 && S.SlipSigned && !S.CrateShelved && S.SupplyCrate.IsValid())
	{
		if(S.Hand==EHand::Empty && S.CanReachBox(S.SupplyCrate.Get(),DeliverySlip)) return TEXT("Lift signed supply crate");
		if(S.Hand==EHand::SupplyCrate && S.BinInReach()!=INDEX_NONE) return TEXT("Receive signed crate into backstock / $1.50");
		if(S.Hand==EHand::SupplyCrate && S.Faces(Marks[2])) return TEXT("Shelve signed crate / $1.50");
	}
	if(S.InVent) return TEXT("Slip through the side hatch and leave the intake");
	if(S.Threats>0 && S.Faces(Vent)) return TEXT("Lift the grille and hide in the service intake");
	if(const FMark* Site=S.SensorInteraction())
	{
		if(S.Hand!=EHand::Sensor) return Site==&SensorRack ? TEXT("Take the portable door alarm") : TEXT("Lift the alarm and move it");
		return Site==&SensorFront ? TEXT("Arm alarm on front pad") : TEXT("Arm alarm on bay pad");
	}
	if(S.CircuitOut && S.Faces(Breaker)) return TEXT("Reset shop power at the breaker");
	if(S.PlatePanel.IsValid() && (S.Pump==EPump::Parked || S.Pump==EPump::Filling || S.Pump==EPump::Paid) && S.Faces(S.PlateMark()))
		return TEXT("Note the license plate");
	if(S.Threats>0 && S.Faces(BellSwitch))
		return S.CallCooldown>0. ? TEXT("Shop bell relay is resetting") : TEXT("Ring the shop bell from the service bay");
	if(S.Threats>0 && HuntLureOn() && S.Hand==EHand::Empty && S.Faces(Marks[0]))
		return S.CallCooldown>0. ? TEXT("Desk bell is resetting") : TEXT("Ring the counter bell to lure the hunter");
	if (S.Hand == EHand::FleetCase && S.Faces(WholesaleShelf)) return TEXT("Put down the wholesale case");
	if (S.Hand == EHand::Empty && S.CanReachBox(S.FleetBox.Get(),WholesaleShelf)) return TEXT("Pick up the wholesale case");
	if (S.Hand == EHand::FleetCase && (S.Pump == EPump::Parked || S.Pump == EPump::Filling || S.Pump == EPump::Paid) && S.Faces(S.PumpMark()))
		return TEXT("Deliver the case to the fleet driver");
	if((S.Pump==EPump::Parked || S.Pump==EPump::Filling || S.Pump==EPump::Paid) && S.Faces(S.PumpMark()))
	{
		if(S.Pump==EPump::Paid) return TEXT("Return nozzle and print the fuel ticket");
		if(S.Pump==EPump::Filling) return FString::Printf(TEXT("Pump %d   %.1f of %d gal"),S.Number,S.Fuel,S.Gallons);
		return FString::Printf(TEXT("Connect pump %d / %d gallons of regular"),S.Number,S.Gallons);
	}
	if(S.Hand==EHand::Carton && S.Faces(Marks[2])) return TEXT("Open carton at grocery shelf");
	if(S.bUnpacking && S.Hand==EHand::Empty)
	{
		const int32 Row=S.ShelfInReach();
		if(Row!=INDEX_NONE) return FString::Printf(TEXT("Place %s   /   shelf: %s   /   %d left"),StockProduct(S.Retail.NextRow()).Name,StockProduct(Row).Name,S.Retail.Remaining());
	}
	if(S.Hand==EHand::Trash && S.Faces(Marks[5])) return TEXT("Put cups in the waste bin");
	if(S.Hand==EHand::Empty)
	{
		if(S.CartonInReach()) return TEXT("Pick up the delivery carton");
		if(!S.Binned && S.Faces(Marks[4])) return TEXT("Gather discarded cups");
		if(!S.Clean && S.Faces(Marks[3])) return S.SpillTime>0?TEXT("Blotting oil with absorbent pads"):TEXT("Blot the oil by the pumps");
	}
	if(S.Faces(Marks[6]))
	{
		if(S.BrokenDoor==0 || (S.Visitor!=EVisitor::Away && !HuntActive()))
			return S.DropLabel();
		return AS47Props::IsDoorOpen(TEXT("gasDoor"))?TEXT("Drop the bar on the shop door"):TEXT("Lift the bar and open the shop door");
	}
	if(S.BrokenDoor!=1 && S.Faces(Marks[7])) return S47GasBayDoor::IsOpen()?TEXT("Lower the service shutter"):TEXT("Raise the service shutter");
	if(Fixture>=S47CalicheLift::IceFixtureBase) return WashFixturePrompt(Fixture); // MODELS5 review: the ice box on the front wall, never before the forecourt's own actions
	if(HandsFreeForCarrier()) if(const FString Door=S.Backrooms.DoorPrompt(true); !Door.IsEmpty()) return Door; // EASY-USE: a back door seen more loosely, last of all, empty hands only
	if(S.Hand==EHand::Empty && DeskRadioOn() && S.Faces(DeskRadioMark))
		return (S.DeskRadioReceiver && S.DeskRadioReceiver->bOn) ? TEXT("Tune counter AM radio") : TEXT("Turn on counter AM radio");
	if(S.Hand==EHand::Empty && S.UvClueInView()!=INDEX_NONE) return TEXT("Inspect UV phosphor marking");
	return S.DropLabel();
}

bool FS47MidnightStation::Use()
{
	auto& S=*State;
	const FUseTrace UseTrace; // EASY-USE
	if(S.On)
	{
		if(!S.Caught && S.Turn.UseShell()) return true; // S1 TrueForm
		if(!S.Caught) // PLAY-1208 (s47.caliche.CarryBodies): rolled up with the pistol drawn, it goes on the belt
		{
			const bool bWasCarrying=S.Gore.CarryingBody();
			if(S.Gore.UseBody(S.AtBin(.42,.95,0),S.BodyHandsFree())) { if(!bWasCarrying && S.Gore.CarryingBody()) S.HolsterForLoad(); return true; }
		}
		if(!S.Caught && !S.Threats && S.Hand==EHand::Empty && S.Odd.Use()) return true; // S3 Odd
		if(const int32 Action=S.LocalBinAction(HandsFreeForCarrier())) { S.Say(S.ActAtBin(Action)); return true; }
		if(S.UseWaste(S.WasteUse(HandsFreeForCarrier()))) return true;
	}
	if(S.On && !S.Caught && !S.Threats && S.UseGroceries()) return true;
	const FString Action=Prompt();
	if(Action.IsEmpty()) return false;
	if(Action==S.DropLabel()) return S.SetBoxDown();
	if(Action==S.SectionPrompt()) return S.UseSection();
	if(Action==S.StaffRoom.Prompt(S.Threats>0,S.HideActive() && S.Hand==EHand::Empty) && S.StaffRoom.Use(S.Threats>0,S.HideActive() && S.Hand==EHand::Empty)) return true; // STAFF ROOM
	if(S.Backrooms.UseLightSwitch() || S.UseBrace()) return true;
	const bool WithPartner=S.Partner.Root.IsValid() || S.Partner.Static.IsValid();
	if(S.Backrooms.UseDoor(WithPartner ? TOptional<FVector2D>(S.Partner.At) : TOptional<FVector2D>()))
	{
		S.Repath=0.; S.HuntPath.Reset(); S.CrawlRepath=0.; S.CrawlPath.Reset();
		return true;
	}
	const int32 Fixture=WashFixtureAt(S.M->Player->EyeUE(),S.M->Player->ForwardUE());
	if(S.Hand==EHand::Mop && S.Gore.MopWaterDirty() && !S.Faces(IncidentMop) && ((Fixture>=2 && Fixture<4) || S.Faces(JanitorSink))) // PLAY-1208 (s47.caliche.MopWater)
	{
		if(Fixture>=2 && Fixture<4) S.Backrooms.RunFixture(Fixture);
		else if(S.M->Audio) S.M->Audio->PourThree(JanitorSink.Aim);
		S.Gore.FreshWater(); S.TintMop(false);
		S.Say(TEXT("Fresh water. The mop is clean."));
		return true;
	}
	if(Fixture!=INDEX_NONE && Fixture<S47CalicheLift::IceFixtureBase) { S.Backrooms.RunFixture(Fixture); return true; } // (MODELS5 review: the ice box below)
	if (S.CanQuestionAisleVisitor()) { S.SpeakToAisleVisitor(); return true; }
	if (S.Restless.Confront(S.RestlessFloor)) return true; // S5 Restless
	if(S.AtFirstAid())
	{
		if(S.DressingUsed) S.Say(TEXT("The tin is empty."));
		else if(S.ClerkHealth==100) S.Say(TEXT("One sealed dressing. Keep it here in case someone is hurt."));
		else if(S.DressingTime<=0.) { S.DressingTime=2.; S.Say(TEXT("Wrapping the dressing. Stay by the tin.")); }
		return true;
	}
	if(S.Hand==EHand::IncidentSack && S.Faces(Marks[5]))
	{
		S.DisposedIncidents+=S.CarriedIncidents;
		S.CarriedIncidents=0;
		S.Hand=EHand::Empty;
		if(S.HeldWasteSack.IsValid()) S.HeldWasteSack->DestroyComponent();
		S.HeldWasteSack.Reset();
		S.Say(TEXT("The tied sack drops into the bin."));
		return true;
	}
	if(S.Hand==EHand::Empty && S.Incidents>S.DisposedIncidents && S.Faces(IncidentParcel))
	{
		S.CarryWasteSack(); S.Say(WorkHint()); return true;
	}
	if(S.UseMopRack()) return true;
	if(S.Hand==EHand::Mop && S.WipedThrough<S.Incidents && S.Faces(IncidentSpill))
	{
		if (S.WipeSeconds<=0.) { S.WipeSeconds=1.8; S.Say(TEXT("Mopping the checkout tiles. Stay by the spill.")); }
		return true;
	}
	if(S.Hand==EHand::Mop && S.Gore.StartMop(XZ(S.M->Player->Pos))) return true; // S2 GORE: any patch within reach, three seconds each
	if(const FMark* Site=S.SensorInteraction()) { S.UseSensor(*Site); return true; }
	if(S.InVent || (S.Threats>0 && S.Faces(Vent))) { S.SetVent(!S.InVent); return true; }
	if(!S.SlipSigned && S.SupplyPaper.IsValid() && S.Faces(DeliverySlip))
	{
		S.SlipSigned=true;
		S.SupplyPaper->DestroyComponent();
		S.Say(TEXT("Caliche Supply: one crate of shop stock, paid by the owner. You file the signed delivery slip."));
		return true;
	}
	if(S.RosterNight>=5 && S.SlipSigned && !S.CrateShelved && S.SupplyCrate.IsValid())
	{
		auto* Crate=S.SupplyCrate.Get();
		const FVector Offset=Crate->GetStaticMesh()->GetBoundingBox().GetCenter()*Crate->GetComponentScale();
		if(S.Hand==EHand::Empty && S.CanReachBox(Crate,DeliverySlip))
		{
			if (!S.Retail.CanReceiveDelivery(false) && !S.LooseBoxes.Contains(S.SupplyCrate))
			{
				S.Say(TEXT("Receiving space is full. Stock the shop floor before lifting this case."));
				return true;
			}
			if (!S.LiftBox(Crate,EHand::SupplyCrate,{56,-29,-38},FRotator::ZeroRotator)) return false;
			S.Say(WorkHint());
			return true;
		}
		const bool ToBackroom=S.Hand==EHand::SupplyCrate && S.BinInReach()!=INDEX_NONE;
		if(S.Hand==EHand::SupplyCrate && (ToBackroom || S.Faces(Marks[2])))
		{
			if (!S.Retail.ReceiveDelivery(ToBackroom))
			{
				S.Say(TEXT("Receiving needs room for one of each line. Try the grocery display or free space in the bins."));
				return true;
			}
			Crate->AttachToComponent(S.M->Web->GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);
			const FVector Shelf=OpenCartonFloor+FVector(0,.26,.45);
			const FVector Landed=ToBackroom ? S.StockBins[2].Aim+FVector(.35,FS47MidnightBackrooms::LowerShelfOffset(),.0) : Shelf;
			Crate->SetWorldLocationAndRotation(S47Three::ToUE(Landed)-Offset,FRotator::ZeroRotator);
			S.CrateShelved=true; S.Hand=EHand::Empty;
			S.UpdateStockDisplay();
			S.Say(ToBackroom ? TEXT("Received one of each pack into the backroom bins. Handling fee $1.50.")
				: TEXT("Signed supply crate shelved. Surplus goes to backstock. Handling fee $1.50."));
			return true;
		}
	}
	if(S.CircuitOut && S.Faces(Breaker))
	{
		S.SetCircuit(true);
		S.BreakerReset=true;
		if(S.Double==FState::EDouble::Armed) { S.Double=FState::EDouble::Waiting; S.DoubleClock=1.; }
		if(S.M->Audio) S.M->Audio->Sfx(TEXT("switch"),FS47Sound{.Gain=.8f,.At=Breaker.Aim});
		FString Line=TEXT("The relay catches. The shop tubes light up and the county terminal is back.");
		if(CalicheHuntTensionOn() && BreakerDue(S.RosterNight))
		{
			if(S.M->Audio) S.M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.55f,.Rate=.52f,.At=FVector(BayOutside.X,ShopFloor+.35,BayOutside.Y),.When=.85f});
			if(S.RosterNight>=7) Line+=TEXT(" Something shifts past the bay apron as the tubes catch.");
		}
		S.Say(Line);
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: shop circuit reset in the service bay"));
		return true;
	}
	if(S.PlatePanel.IsValid() && (S.Pump==EPump::Parked || S.Pump==EPump::Filling || S.Pump==EPump::Paid) && S.Faces(S.PlateMark()))
	{
		S.CopiedPlate=S.VehiclePlate;
		S.Say(TEXT("Noted on pump carbon: NM ") + S.CopiedPlate + TEXT(". Look up the number on the shop terminal."));
		return true;
	}
	if(S.Threats>0 && S.Faces(BellSwitch)) { S.CallShop(); return true; }
	if(S.Threats>0 && HuntLureOn() && S.Hand==EHand::Empty && S.Faces(Marks[0]))
	{
		if(S.CallCooldown>0.) { S.Say(TEXT("Give the desk bell a few seconds.")); return true; }
		S.CallCooldown=12.; S.ListenForBell=6.5; S.InspectVent=false; S.VentCheck=0.; S.Repath=0.;
		if(!S.CounterBell()) S.Bell();
		S.Say(TEXT("Sharp brass ring across the empty shop. Heavy steps turn toward the counter."));
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: counter desk bell lure rung"));
		return true;
	}
	if(S.Hand==EHand::Empty && DeskRadioOn() && S.Faces(DeskRadioMark) && S.CycleRadio()) return true;
	if(S.Hand==EHand::Empty)
		if(const int32 UvIdx=S.UvClueInView(); UvIdx!=INDEX_NONE)
		{
			S.UvCluesFoundMask|=(1<<UvIdx);
			if(S.M->Audio) S.M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.55f,.At=S.UvClues[UvIdx].Aim});
			S.Say(FState::UvClueText(UvIdx));
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: UV phosphor clue %d inspected (mask=%d)"),UvIdx,S.UvCluesFoundMask);
			return true;
		}
	if (S.Hand==EHand::FleetCase && S.Faces(WholesaleShelf))
	{
		auto* Box=S.FleetBox.Get();
		Box->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Box->SetWorldTransform(S.FleetCaseHome);
		S.Hand=EHand::Empty;
		S.Say(TEXT("Wholesale case returned to the dispatch shelf."));
		return true;
	}
	if (S.Hand==EHand::Empty && S.CanReachBox(S.FleetBox.Get(),WholesaleShelf))
	{
		if (!S.LiftBox(S.FleetBox.Get(),EHand::FleetCase,{62,-27,-34},{0,6,0})) return false;
		S.Say(WorkHint());
		return true;
	}
	if (S.Hand == EHand::FleetCase && (S.Pump == EPump::Parked || S.Pump == EPump::Filling || S.Pump == EPump::Paid) && S.Faces(S.PumpMark()))
	{
		S.Hand = EHand::Empty;
		S.bCaseDelivered = true;
		S.FleetBox->DestroyComponent();
		S.FleetBox.Reset();
		S.Say(TEXT("Driver signed for the case. $3.00 posted to wholesale."));
		return true;
	}
	if((S.Pump==EPump::Parked || S.Pump==EPump::Filling || S.Pump==EPump::Paid) && S.Faces(S.PumpMark()))
	{
		if(S.Pump==EPump::Parked) { S.Pump=EPump::Filling; S.HoseVisible(true); S.Say(TEXT("Nozzle latched. The meter starts turning.")); }
		else if(S.Pump==EPump::Paid)
		{
			S.Pump=EPump::Leaving; S.HoseVisible(false); S.CarBlock(false); S.CarSoundLeave();
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: fuel ticket pump %d, %d gallons, %d cents"),S.Number,S.Gallons,S.Gallons*90);
			S.Say(FString::Printf(TEXT("Ticket: pump %d, %d gallons at 90 cents. Paid $%d.%02d."),S.Number,S.Gallons,S.Gallons*90/100,S.Gallons*90%100));
		}
		return true;
	}
	if(S.Hand==EHand::Carton && S.Faces(Marks[2]))
	{
		S.OpenStockCarton();
		S.Say(FString::Printf(TEXT("Carton open. Find the %s label and place the first pack."),StockProduct(S.Retail.NextRow()).Name));
		return true;
	}
	if(S.bUnpacking && S.Hand==EHand::Empty)
	{
		const int32 Row=S.ShelfInReach();
		if(Row!=INDEX_NONE) { S.ShelvePack(Row); return true; }
	}
	if(S.Hand==EHand::Trash && S.Faces(Marks[5]))
	{
		S.Binned=true; S.Hand=EHand::Empty;
		S.Waste=FState::EWaste::Full;
		S.DrawShopLiner(true);
		S.Say(TEXT("The aisle is clear and the waste bin is full. Tie the liner to take it out."));
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche waste: indoor bin full"));
		return true;
	}
	if(S.Hand==EHand::StockPack)
	{
		const int32 Bin=S.BinInReach();
		if (Bin!=INDEX_NONE)
		{
			if (S.Retail.ReturnPack(Bin)) { S.ReleaseStockPack(); S.Say(TEXT("Pack returned to its bin.")); }
			else S.Say(TEXT("Use the bin marked for the pack in your hand."));
			return true;
		}
		const int32 Facing=S.ShelfInReach();
		if(Facing!=INDEX_NONE)
		{
			if (S.Retail.ShelfPack(Facing)) { S.ReleaseStockPack(); S.Say(TEXT("Pack facing the aisle. It is available to the next shopper.")); }
			else S.Say(Facing==S.Retail.CarriedRow() ? TEXT("This row is full. Return the pack to the backroom.") : TEXT("That price rail belongs to a different product."));
			return true;
		}
	}
	if(S.Hand==EHand::Empty && S.CartonInReach())
	{
		S.LiftCarton(); return true;
	}
	if(S.Hand==EHand::Empty && !S.Binned && S.Faces(Marks[4]))
	{
		S.Carry(EHand::Trash); if(auto* C=S.Rubbish.Get()) C->SetVisibility(false);
		S.Say(WorkHint()); return true;
	}
	if(S.Hand==EHand::Empty && !S.Clean && S.Faces(Marks[3]))
	{
		if(S.SpillTime<=0) { S.SpillTime=1.8; S.Say(TEXT("Pressing absorbent pads into the oil. Stay by the pump.")); }
		return true;
	}
	if(S.Faces(Marks[6]))
	{
		const bool Open=AS47Props::IsDoorOpen(TEXT("gasDoor"));
		S.Front(!Open);
		if(Open)
		{
			if(!S.Bar.IsValid()) S.Bar=S.Prop(TEXT("/Engine/BasicShapes/Cube"),{7983.00,6.45,2067.2},{5,116,7},TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"));
			if(S.Bar.IsValid()) S.Bar->SetVisibility(true);
		}
		else if(S.Bar.IsValid()) S.Bar->SetVisibility(false);
		S.HuntPath.Reset(); S.Repath=0;
		S.Say(Open?TEXT("The steel bar seats in its brackets."):TEXT("Front door unbarred.")); return true;
	}
	if(S.Faces(Marks[7]))
	{
		S47GasBayDoor::SetOpen(!S47GasBayDoor::IsOpen(),false);
		S.HuntPath.Reset(); S.Repath=0;
		S.Say(S47GasBayDoor::IsOpen()?TEXT("The bay shutter rolls up."):TEXT("The bay shutter rattles down.")); return true;
	}
	if(Fixture>=S47CalicheLift::IceFixtureBase) { S.Backrooms.RunFixture(Fixture); return true; } // MODELS5 review: the ice box's door, as the prompt
	// EASY-USE: the back door the prompt named last of all (DoorPrompt(true))
	if(HandsFreeForCarrier() && S.Backrooms.UseDoor(WithPartner ? TOptional<FVector2D>(S.Partner.At) : TOptional<FVector2D>(),true))
	{
		S.Repath=0.; S.HuntPath.Reset(); S.CrawlRepath=0.; S.CrawlPath.Reset();
		return true;
	}
	return false;
}

const FString& FS47MidnightStation::NotedPlate() const { return State->CopiedPlate; }

// ---- S4 TRAFFIC (s47.caliche.Traffic) ----
void FS47MidnightStation::TrafficVisit(int32 Account,bool bCopy,int32 Seed,int32 Night,int32 Slot,int32 FleetPump)
{
	if(State->On && State->Traffic) State->Traffic->Expect(Account,bCopy,Seed,Night,Slot,FleetPump);
}

FString FS47MidnightStation::TrafficAuditNote() const { return State->On && State->Traffic ? State->Traffic->AuditNote() : FString(); }

int32 FS47MidnightStation::TrafficTowCents() const { return State->On && State->Traffic ? State->Traffic->TowCents() : 0; } // PLAY-1208

bool FS47MidnightStation::PumpVisitDone() const
{
	return State->Pump==EPump::Leaving || State->Pump==EPump::Gone;
}

void FS47MidnightStation::SetOutWarningSensor()
{
	State->StockDoorSlats();
	auto& S=*State;
	if(!S.On || S.SensorPlace!=ESensorPlace::Off) return;
	S.PortableSensor=S.Prop(TEXT("/Game/FieldInstruments/SM_FieldKit_FieldPhone"),SensorRack.Aim,{26.,17.,12.});
	if(!S.PortableSensor.IsValid())
	{
		UE_LOG(LogS47MidnightStation,Warning,TEXT("Caliche floor alarm: field alarm case mesh unavailable"));
		return;
	}
	UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche floor alarm: case placed on the vacant scanner counter"));
	S.SensorReady=true; S.SensorPlace=ESensorPlace::Rack; S.SetSensorAt(SensorRack);
	for(const FMark* Mark:{&SensorFront,&SensorBay})
	{
		const double Ground=S.M->Player->GroundAt(Mark->Aim.X,Mark->Aim.Z,5.3);
		if(auto* Pad=S.Prop(TEXT("/Engine/BasicShapes/Cube"),{Mark->Aim.X,Ground+.01,Mark->Aim.Z},{38,31,1.5},TEXT("/Game/Free/Town/gas_station/Materials/M_Brass")))
			S.SensorPads.Add(Pad);
	}
}

FString FS47MidnightStation::SensorReport() const
{
	const auto& S=*State;
	if(S.SensorPlace==ESensorPlace::Off) return {};
	if(S.SensorPlace==ESensorPlace::Front || S.SensorPlace==ESensorPlace::Bay)
		return FString::Printf(TEXT("Portable alarm: %s pad. %s"),S.SensorPlace==ESensorPlace::Front?TEXT("front"):TEXT("service bay"),
			S.SensorFired?TEXT("One contact logged."):TEXT("No contact logged."));
	return TEXT("Portable alarm: no pad armed.");
}

bool FS47MidnightStation::SensorStoppedContact() const { return State->SensorFired && State->ObservedSensorHold>=2.9; }

int32 FS47MidnightStation::HuntExtraThreats() const { return State->HuntExtra; }

int32 FS47MidnightStation::ContractLength(int32 Night,bool bEnding) { return bEnding && Night>=ExtensionNight ? FinalNight : RosterLength; }

bool FS47MidnightStation::ReturnNight(int32 Night,bool bEnding) { return bEnding && Night==FinalNight-1; }

int32 FS47MidnightStation::DeskMarks(int32 ClosedAccounts,int32 WatcherStep,int32 WrongReliefs,int32 AuditedShots,int32 StaffStruck)
{
	return FMath::Max(0,FMath::Max(0,ClosedAccounts)+FMath::Clamp(WatcherStep,0,MaxWatcherStep)+FMath::Max(0,WrongReliefs)+FMath::Max(0,StaffStruck)
		-PistolCredit(AuditedShots));
}

bool FS47MidnightStation::StaffStruckTonight() const
{
	const auto& S=*State;
	return S.On && ReturnNight(S.RosterNight,ContractEndingOn()) && S.RousedDouble;
}

FString FS47MidnightStation::EndingHeadline(bool bClean,int32 Punch)
{
	return bClean
		? TEXT("HANDED OVER CLEAN   /   The day driver counts the drawer, checks your punch against the county card and signs. The station is his at six. Your contract is closed. Go home.")
		: FString::Printf(TEXT("DAY SHIFT TAKEN   /   The day driver signs the drawer under DESK %03d, your punch, in your coveralls. The county has him on file for the day desk. Your card is not needed. Nobody asks which of you clocks out."),Punch);
}

void FS47MidnightStation::SetContractFinale(int32 AuditMarks,bool bTaken,const FString& TakenFaces,bool bUniform)
{
	auto& S=*State;
	S.FinaleMarks=FMath::Max(0,AuditMarks); S.bFinaleTaken=bTaken; S.FinaleFaces=TakenFaces; S.bFinaleUniform=bUniform;
}

bool FS47MidnightStation::WrongReliefAdmitted() const
{
	const auto& S=*State;
	return S.ExpectedBadge && S.ReliefDecided && S.ReliefAdmitted && S.ShownBadge!=S.ExpectedBadge && S.CountyVisitor==ES47CountyReply::Unanswered;
}

// ---- Timecard chain (loop audit 7 Dec): G-05 watcher steps and G-06 carried injury ----
int32 FS47MidnightStation::DeskPunch(int32 Seed,int32 Night)
{
	// The punch is printed to the player (DESK %03d). It has its own stream, so drawing again when the digits read "47"
	// changes nothing else, and every punch without them stays as it was (review of 58dc07172, item 5).
	FRandomStream Punches(HashCombineFast(GetTypeHash(uint32(Seed)^0x636c6572u),GetTypeHash(Night)));
	int32 Punch=Punches.RandRange(100,999);
	while(FString::Printf(TEXT("%03d"),Punch).Contains(TEXT("47"))) Punch=Punches.RandRange(100,999);
	return Punch;
}

bool FS47MidnightStation::WatcherCameraOnly(int32 Night) { return Night>=7; }

int32 FS47MidnightStation::NextWatcherStep(int32 Step,bool bSeen)
{
	Step=FMath::Clamp(Step,0,MaxWatcherStep);
	return bSeen ? FMath::Min(Step+1,MaxWatcherStep) : Step;
}

FVector2D FS47MidnightStation::WatcherSpot(int32 Step,bool bCameraOnly)
{
	Step=FMath::Clamp(Step,0,MaxWatcherStep);
	if(bCameraOnly)
	{
		// Nights 7 on: along the pump camera's line of sight, from the far pump to the apron under the lens.
		const auto& Pumps=S47MidnightWatch::Cameras[2];
		const FVector2D Mount(Pumps.Mount.X,Pumps.Mount.Z), Axis=FVector2D(Pumps.Aim.X-Pumps.Mount.X,Pumps.Aim.Z-Pumps.Mount.Z).GetSafeNormal();
		const double Range[MaxWatcherStep+1]={18.,10.,6.5,3.9};
		return Mount+Axis*Range[Step];
	}
	// Road (the middle of d312's roadside spots), shop side of the pump island, outside the till window, outside the front door.
	const FVector2D Spots[MaxWatcherStep+1]={{8013.2,2076.9},{7988.45,2058.2},{7985.4,2070.4},{DoorOutside.X+.4,DoorOutside.Y}};
	return Spots[Step];
}

FVector2D FS47MidnightStation::WatcherHuntStart(int32 Step,bool bCameraOnly)
{
	return FMath::Clamp(Step,0,MaxWatcherStep)==0 ? Pavement : WatcherSpot(Step,bCameraOnly);
}

FString FS47MidnightStation::WatcherPlace(int32 Step,bool bCameraOnly)
{
	const TCHAR* Places[MaxWatcherStep+1]={TEXT("by the road"),TEXT("at the pump island"),TEXT("outside the till window"),TEXT("outside the front door")};
	const TCHAR* Apron[MaxWatcherStep+1]={TEXT("past the far pump"),TEXT("at the pump island"),TEXT("on the apron"),TEXT("on the apron under the camera")};
	const int32 At=FMath::Clamp(Step,0,MaxWatcherStep);
	return bCameraOnly ? Apron[At] : Places[At];
}

FString FS47MidnightStation::WatcherNotice(int32 Step,bool bCameraOnly)
{
	const TCHAR* Notes[MaxWatcherStep+1]={TEXT(""),
		TEXT("Day driver's note: somebody stood at the pump island all night. Never bought fuel."),
		TEXT("Day driver's note: smudges on the till window, outside, at head height."),
		TEXT("Day driver's note: the front mat was turned around this morning. Nobody signed for a delivery.")};
	const int32 At=FMath::Clamp(Step,0,MaxWatcherStep);
	if(!At) return {};
	return FString(Notes[At])+(bCameraOnly ? TEXT(" Watch the pump camera.") : TEXT(""));
}

void FS47MidnightStation::SetWatcherStep(int32 Step) { State->WatcherStep=FMath::Clamp(Step,0,MaxWatcherStep); }

bool FS47MidnightStation::WatcherSeenTonight() const { return State->SawWatcher || State->BinPile.DrawsWatcher(); } // BINPILE: an overflowing heap left for the morning draws the eyes a step nearer, as a look does

void FS47MidnightStation::WatchCameraFrame(const FVector& Mount,const FVector& Aim,double FovDegrees)
{
	auto& S=*State;
	if(S.On && !S.RemotePresent) S.Glimpse.CameraFrame(Mount,Aim,FovDegrees); // S6 Glimpses: the aisle customer and the one behind the clerk live on CAM 01
	if(S.On) S.Odd.CameraFrame(Mount,Aim,FovDegrees); // S3 Odd: the hairy one on the rear-door camera
	// S1 TrueForm: from night 5 a served copy standing by the hopper (G-01) turns when the station watch shows it.
	if(S.On && S.Turn.CanBegin() && !S.RemotePresent && S.RosterNight>=S47MidnightTurn::FirstNight && !S.Threats && !S.Odd.Busy()) // S3 Odd: not with a guest here
		for(int32 I=0;I<S.CopyWatchers.Num();++I)
		{
			const FVector Lens=S47Three::ToUE(Mount), Head=S47Three::ToUE(FVector(S.CopyWatchers[I].At.X,S.YardGround+1.5,S.CopyWatchers[I].At.Y));
			FHitResult Block;
			if(!S47MidnightTurn::InPicture(Lens,S47Three::ToUE(Aim)-Lens,Head,FovDegrees) || S.VisibleHit(Lens+(Head-Lens).GetSafeNormal()*50.,Head,Block,true)) continue;
			S.BindTurn();
			S.Turn.Begin(S47MidnightTurn::TakeFigure(S.CopyWatchers[I]),INDEX_NONE,S.RosterNight,S.Punch,S47MidnightTurn::ESite::Bin,0);
			S.CopyWatchers.RemoveAt(I);
			break;
		}
	if(S.On) S.Restless.CameraFrame(S.RestlessFloor,Mount,Aim,FovDegrees); // S5 Restless
	if(!WatcherNights() || !S.On || S.SawWatcher || S.BinVisit!=FState::EBin::Watching || !S.BinVisitor.DistantEyes[0].IsValid()) return;
	const FVector From=S47Three::ToUE(Mount), Eyes=S.BinVisitor.DistantEyes[0]->GetComponentLocation();
	const FVector Axis=(S47Three::ToUE(Aim)-From).GetSafeNormal(), To=Eyes-From;
	// Inside the picture with a margin, and nothing solid between the lens and the eyes (the first half metre is the housing).
	if(To.Size()<60. || FVector::DotProduct(To.GetSafeNormal(),Axis)<FMath::Cos(FMath::DegreesToRadians(FovDegrees*.45))) return;
	FHitResult Block;
	if(S.VisibleHit(From+To.GetSafeNormal()*50.,Eyes,Block,true)) return;
	S.NoteWatcherSeen(true);
}

int32 FS47MidnightStation::NextHealthCap(int32 Lowest)
{
	// Half of tonight's worst damage stays as a stiff shoulder; never below MinCarriedHealth, and an unhurt night heals half of it.
	const int32 Stiff=(100-FMath::Clamp(Lowest,0,100))/2;
	return FMath::Clamp(100-Stiff,MinCarriedHealth,100);
}

void FS47MidnightStation::CarryInjury(int32 Cap)
{
	auto& S=*State;
	S.HealthCap=FMath::Clamp(Cap,MinCarriedHealth,100);
	S.ClerkHealth=S.LowestHealth=S.HealthCap;
	if(S.HealthCap<100) UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: carried injury, health limit %d of 100 at clock-in"),S.HealthCap);
}

int32 FS47MidnightStation::HealthCap() const { return State->HealthCap; }

int32 FS47MidnightStation::LowestHealthTonight() const { return State->LowestHealth; }

FString FS47MidnightStation::InjuryNotice(int32 Cap)
{
	if(Cap>=100) return {};
	return FString::Printf(TEXT("Stiff shoulder from the last shift. Health holds at %d/100 until you use the first-aid tin on the blue parts cabinets."),FMath::Clamp(Cap,MinCarriedHealth,100));
}

bool FS47MidnightStation::ReliefCopyInside() const
{
	const auto& S=*State;
	// Counted from the moment it is signed in; it may still be walking to the bay when the last customer leaves.
	return S.On && S.bReliefCopyStays && ReliefCopyHunts() && (S.ReliefWorker.Root.IsValid() || S.ReliefWorker.Static.IsValid());
}

int32 FS47MidnightStation::ExtraHuntThreats(int32 Night,int32 TurnedAway,bool bReliefCopy,bool bReturnOn,bool bReliefOn)
{
	// G-03: from night 5, two or more copies turned away and not shot send one back after closing.
	const int32 Returning=(bReturnOn && Night>=5 && TurnedAway>=2) ? 1 : 0;
	// G-07: a relief copy signed into the bay joins in.
	return Returning+((bReliefOn && bReliefCopy) ? 1 : 0);
}

int32 FS47MidnightStation::UvCluesFoundCount() const
{
	return State ? static_cast<int32>(FMath::CountBits(static_cast<uint32>(State->UvCluesFoundMask & 0x7))) : 0;
}

int32 FS47MidnightStation::UvBonusCents() const
{
	return (UvTellsOn() && State && State->On) ? UvCluesFoundCount()*50 : 0;
}

FString FS47MidnightStation::UvReport() const
{
	const int32 Found=UvCluesFoundCount();
	if(!State || !State->On || !UvTellsOn() || Found<=0) return FString();
	return FString::Printf(TEXT("UV phosphor field log: %d/3 Reyes markings logged under 365 nm beam (+%d cents hazard credit)."),Found,UvBonusCents());
}

bool FS47MidnightStation::VisitorFaceInFocus() const
{
	if(!State || !State->On || !IsValid(State->M) || !IsValid(State->M->Player) || !AtCounter()) return false;
	return FVector2D::Distance(XZ(State->M->Player->Pos),State->Patron.At)<=3.15
		&& State->AimHitsFigure(State->Patron,nullptr,350.);
}

void FS47MidnightStation::SetPatronIsCopy(bool bCopy) { if(State) State->PatronUvCopy=bCopy; }

void FS47MidnightStation::SetShopUpgrades(int32 Mask)
{
	if(!State) return;
	State->ShopUpgradesMask=Mask & 0xF;
	if(State->On && State->Cartridges==6 && MaxRounds()==8) State->Cartridges=8;
}

int32 FS47MidnightStation::ShopUpgrades() const { return State ? (State->ShopUpgradesMask & 0xF) : 0; }

int32 FS47MidnightStation::MaxRounds() const { return (State && UpgradesOn() && (State->ShopUpgradesMask & 1)!=0) ? 8 : 6; }

int32 FS47MidnightStation::UpgradeCostCents(int32 Bit)
{
	static constexpr int32 Costs[]={400,500,600,500};
	return (Bit>=0 && Bit<4) ? Costs[Bit] : 0;
}

const TCHAR* FS47MidnightStation::UpgradeLabel(int32 Bit)
{
	switch(Bit)
	{
	case 0: return TEXT("Extended box (+2 shells: 8 rounds)");
	case 1: return TEXT("Reinforced brace wedge (3 blows to break)");
	case 2: return TEXT("Forecourt apron motion ping on arrival");
	case 3: return TEXT("365 nm high-output UV bulb (+range)");
	default: return TEXT("");
	}
}

int32 FS47MidnightStation::BraceBlowLimit(bool bReinforced) { return bReinforced ? 3 : 2; }

FString FS47MidnightStation::NextRadioStation(const FString& Current, bool bCurrentlyOn, bool& bNextOn)
{
	if(!bCurrentlyOn) { bNextOn=true; return TEXT("caliche"); }
	if(Current==TEXT("caliche")) { bNextOn=true; return TEXT("roswell"); }
	if(Current==TEXT("roswell")) { bNextOn=true; return TEXT("far"); }
	bNextOn=false;
	return TEXT("caliche");
}

bool FS47MidnightStation::RadioDuckedForState(bool bTalking, bool bCircuitOut) { return bTalking || bCircuitOut; }

double FS47MidnightStation::ComputeUvNoteReveal(bool bUvLit, double DistCm, double Dot, bool bHighBulb)
{
	if(!bUvLit || DistCm<=1.) return 0.;
	const double MaxDist=bHighBulb ? 560. : 420.;
	const double MinDot=bHighBulb ? 0.80 : 0.86;
	if(DistCm>MaxDist || Dot<=MinDot) return 0.;
	const double DistW=FMath::Clamp((MaxDist-DistCm)/(MaxDist*0.35),0.,1.);
	const double DotW=FMath::Clamp((Dot-MinDot)/(1.-MinDot),0.,1.);
	return FMath::Clamp(0.35+0.65*FMath::Min(DistW,DotW),0.,1.);
}

// ---- S3 Odd (s47.caliche.OddVisitors, S47MidnightOdd.h) ----
bool FS47MidnightStation::OddHoldsHunt() const { return State->On && State->Odd.HoldsHunt(); }

bool FS47MidnightStation::OddHoldsQueue() const { return State->On && State->Odd.HoldsQueue(); }

// Not gated on the switch: a spook already due must still close the next local's ticket.
bool FS47MidnightStation::OddWalkoutDue() const { return State->On && State->Odd.SpookPending() && AtCounter(); }

void FS47MidnightStation::OddWalkout(bool bLeft) { State->Odd.TakeSpook(bLeft); }

int32 FS47MidnightStation::OddCleanupCents() const { return State->Odd.CleanupCents(); }

S47MidnightOdd::FCard FS47MidnightStation::OddSigned() const { return State->Odd.SignedCard(); }

