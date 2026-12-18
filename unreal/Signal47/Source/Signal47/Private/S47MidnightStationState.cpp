#include "S47MidnightStationInternal.h"

void FS47MidnightStation::FState::MoveWheel(double Dt)
{
	if (WheelClock<=0.) return;
	WheelClock=FMath::Max(0.,WheelClock-Dt);
	const double LastAngle=WheelAngle;
	WheelAngle=FMath::Lerp(WheelFrom,WheelTo,1.-FMath::Pow(WheelClock/4.,4.));
	WheelArtwork->SetRenderTransform(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(static_cast<float>(WheelAngle)))));
	WheelDisplay->RequestRenderUpdate();
	if (FMath::FloorToInt(LastAngle/30.)!=FMath::FloorToInt(WheelAngle/30.) && M->Audio) M->Audio->Beep(520,.035,.055);
	if (WheelClock>0.) return;
	switch (PrizeSector)
	{
		case 0: Tokens+=10; LastWin=TEXT("Ten brass tokens."); break;
		case 1: LastWin=TEXT("No prize this spin."); break;
		case 3: WheelDollars+=10; LastWin=TEXT("Ten dollars credited to the shift till."); break;
		case 4: Tokens+=2; LastWin=TEXT("Two brass tokens."); break;
		default:
			if (!(Pins&1)) { Pins|=1; LastWin=TEXT("Roadrunner service pin."); }
			else if (!(Pins&2)) { Pins|=2; LastWin=TEXT("County star service pin."); }
			else { Tokens+=5; LastWin=TEXT("Pin collection complete. Five tokens returned."); }
			break;
	}
	UpdatePrizePlate(); Say(TEXT("Service club wheel: ")+LastWin);
}

void FS47MidnightStation::FState::PostNotice()
{
	const FVector At=BoardMark.Aim;
	if(auto* Sheet=Prop(TEXT("/Engine/BasicShapes/Cube"),At-FVector(0,.28,0),{75,.5,56},TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper")))
		BoardParts.Add(Sheet);
	auto* Type=Component<UTextRenderComponent>(M->Web);
	Type->SetWorldLocationAndRotation(S47Three::ToUE(At+FVector(0,.20,.008)),BoardPrintRotation);
	Type->SetWorldSize(3.8f);
	Type->SetHorizontalAlignment(EHTA_Center);
	Type->SetTextRenderColor(FColor(39,30,22));
	// ONE-STATION: outside the Night Shift the board's standing heading only, no contract or night count
	Type->SetText(FText::FromString(bDressOnly ? FString(TEXT("CALICHE MOTOR SERVICE\nNIGHT DESK\n\nMANAGER'S ORDERS"))
		: FString::Printf(TEXT("CALICHE MOTOR SERVICE\nNIGHT DESK\n\n%s\n\nMANAGER'S ORDERS"),*FS47MidnightStation::RosterHeading(RosterNight))));
	Type->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoardParts.Add(Type);
	if (RosterNight == 2 && !bDressOnly)
	{
		// The folded late edition hangs beside the official shift orders with its front page out.
		const FVector Face = DinerPaper.Aim;
		DinerEdition = Prop(TEXT("/Engine/BasicShapes/Cube"),Face-FVector(0,.21,0),{44,.7,50},
			TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper"));
		if (DinerEdition.IsValid())
		{
			BoardParts.Add(DinerEdition.Get());
			auto* Print = Component<UTextRenderComponent>(M->Web);
			Print->SetWorldLocationAndRotation(S47Three::ToUE(Face+FVector(0,.245,.013)),BoardPrintRotation);
			Print->SetWorldSize(3.f);
			Print->SetHorizontalAlignment(EHTA_Center);
			Print->SetTextRenderColor(FColor(30,25,19));
			Print->SetText(FText::FromString(TEXT("CALICHE RECORD\n______________\nAPRIL 10, 1986\n\nMESA KITCHEN\nGAS SEALED\n\nCOUNTY BRIEFS")));
			Print->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			BoardParts.Add(Print);
		}
	}
}

bool FS47MidnightStation::FState::AimHitsFigure(const FFigure& Figure, double* Depth, double Reach) const
{
	const FVector Eye=M->Player->EyeUE(), Direction=M->Player->ForwardUE();
	const double Floor=M->Player->GroundAt(Figure.At.X,Figure.At.Y,ShopFloor);
	const double Height=Figure.Crawling ? .46+Figure.Lift : .96*Figure.Stature;
	const FVector Centre=S47Three::ToUE(Figure.At.X,Floor+Height,Figure.At.Y);
	const FVector Extent=Figure.Crawling ? FVector(38.,38.,40.) : FVector(26.,26.,80.)*Figure.Stature;
	FVector Contact,Normal;
	float Along=0.f;
	if (!FMath::LineExtentBoxIntersection(FBox(Centre-Extent,Centre+Extent),Eye,Eye+Direction*Reach,
		FVector::ZeroVector,Contact,Normal,Along)) return false;
	FHitResult Obstacle;
	if(VisibleHit(Eye,Contact,Obstacle,true)) return false;
	if(Depth) *Depth=FVector::Distance(Eye,Contact);
	return true;
}

void FS47MidnightStation::FState::SetPartsCabinets(bool Install)
{
	if(CabinetSwap) { CabinetSwap->End(); CabinetSwap.Reset(); } // MODELS5: the cube bank as it was, then gone with it
	auto& Walk=M->Web->CollidersMutable(TEXT("road"));
	Walk.RemoveAll([](const FS47Rect& R){return R.Id==TEXT("midnight:parts-cabinets") || R.Id==TEXT("midnight:parts-cabinets-lift");});
	for(auto C:PartsCabinets) if(C.IsValid()) C->DestroyComponent();
	PartsCabinets.Reset();
	if(!Install) return;

	// The locker bank faces the bay from the solid north wall, clear of the parts door and the lift.
	constexpr double X=7978.10, Z=2087.40, Floor=6.158;
	auto Box=[&](const FVector& Base,const FVector& Size,const TCHAR* Finish)
	{
		auto* C=Prop(TEXT("/Engine/BasicShapes/Cube"),Base,Size,Finish);
		if(C) PartsCabinets.Add(C);
		return C;
	};
	auto* Body=Box({X,Floor,Z},{326,76,194},TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"));
	if(!Body) return;
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
	Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	FS47Rect R;
	R.Id=TEXT("midnight:parts-cabinets");
	R.MinX=X-1.63; R.MaxX=X+1.63; R.MinZ=Z-.43; R.MaxZ=Z+.38;
	Walk.Add(R);
	if(auto* Aid=Prop(TEXT("/Game/EastWing/Props/Extras/SM_EW_FirstAidBox"),
		{FirstAid.Aim.X,FirstAid.Aim.Y-.15,FirstAid.Aim.Z},{36,14.4,30}))
	{
		Aid->SetWorldRotation(FRotator::ZeroRotator);
		AidCabinet=Aid;
		PartsCabinets.Add(Aid);
	}
	if(auto* Panel=Prop(TEXT("/Game/ArchiveProps/SM_ArchiveProps_Switchboard"),
		{BellSwitch.Aim.X, BellSwitch.Aim.Y-.19, BellSwitch.Aim.Z},{15,44,37}))
	{
		Panel->SetWorldRotation(FRotator(0,90,0));
		PartsCabinets.Add(Panel);
		auto* Label=Component<UTextRenderComponent>(M->Web);
		Label->SetText(FText::FromString(TEXT("SHOP BELL TEST")));
		Label->SetHorizontalAlignment(EHTA_Center);
		Label->SetWorldSize(4.f);
		Label->SetTextRenderColor(FColor(236,216,172));
		Label->SetWorldLocationAndRotation(S47Three::ToUE(BellSwitch.Aim.X,BellSwitch.Aim.Y+.25,BellSwitch.Aim.Z-.08),FRotator(0,-90,0));
		Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PartsCabinets.Add(Label);
	}
	for(int32 Door=0;Door<6;++Door)
	{
		const double DoorX=X+(Door-2.5)*.537;
		Box({DoorX,Floor+.08,Z-.385},{52.6,2,180},TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBlueLift"));
		const double LatchX=DoorX+(Door%2==0?.19:-.19);
		Box({LatchX,Floor+1.03,Z-.407},{2.5,3.2,14.},TEXT("/Game/Free/Town/gas_station/Materials/M_Chrome"));
	}
	SetPartsLockers(X,Z,Floor);
}

// MODELS5 (s47.look.GasModels.Lockers, live): nine modelled lockers in blue (Locker3A, 3B, 3A, lockers.json workshop_bank) with their
// backs on the north wall (2087.78), 0.45 m deep where the cube bank is 0.76; padlocks on four; the first-aid box and the bell panel
// drawn again 0.31 m further in on their new front (their prompts keep their marks). The cube bank is the swap's old side; without
// the meshes nothing is made.
void FS47MidnightStation::FState::SetPartsLockers(double X,double Z,double Floor)
{
	namespace SD=S47MidnightDressing;
	const FString Root=TEXT("/Game/CalicheService/Lift/Lockers/");
	UStaticMesh* A=SD::Mesh(*(Root+TEXT("SM_CalicheLift_Locker3A")));
	UStaticMesh* Bm=SD::Mesh(*(Root+TEXT("SM_CalicheLift_Locker3B")));
	UStaticMesh* Lock=SD::Mesh(*(Root+TEXT("SM_CalicheLift_LockerPadlock")));
	if(!A || !Bm) { UE_LOG(LogTemp,Display,TEXT("S47 Midnight: workshop lockers not imported (%s): the cube bank"),*Root); return; }
	CabinetSwap=MakeUnique<SD::FSwap>(SD::EPart::Lockers);
	CabinetSwap->Begin(M->Web,TEXT("road"));
	const int32 G=CabinetSwap->Group();
	for(const auto& C:PartsCabinets) if(C.IsValid()) CabinetSwap->Old(G,C.Get());
	UMaterialInterface* Blue=nullptr;
	if(FPackageName::DoesPackageExist(TEXT("/Game/CalicheService/Lift/Lockers/Materials/M_CalicheLift_LockersBlue")))
		Blue=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CalicheService/Lift/Lockers/Materials/M_CalicheLift_LockersBlue.M_CalicheLift_LockersBlue"),nullptr,LOAD_NoWarn|LOAD_Quiet);
	constexpr double Wall=2087.78, Half=.225, Shift=.31; // (the cube's back on the wall: Z+.38; the model's front Wall-2*Half)
	const double PivotZ=Wall-Half;
	auto Part=[&](UStaticMesh* Mesh)
	{
		auto* C=Component<UStaticMeshComponent>(M->Web);
		C->SetStaticMesh(Mesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if(Blue && Mesh!=Lock) C->SetMaterial(0,Blue);
		PartsCabinets.Add(C);
		CabinetSwap->New(G,C);
		return C;
	};
	UStaticMesh* Banks[]={A,Bm,A};
	const TSet<int32> Locked={1,3,4,7};
	for(int32 K=0;K<3;++K)
	{
		// (yaw 180: the front, Unreal +Y, faces south into the bay; the bank's +X runs west)
		auto* Bank=Part(Banks[K]);
		Bank->SetWorldLocationAndRotation(S47Three::ToUE(X+(K-1)*1.08,Floor,PivotZ),FRotator(0,180,0));
		for(int32 U=0;U<3;++U)
			if(Lock && Locked.Contains(K*3+U))
			{
				auto* P=Part(Lock);
				P->AttachToComponent(Bank,FAttachmentTransformRules::KeepRelativeTransform);
				P->SetRelativeLocationAndRotation(FVector((U-1)*36.+11.8,21.6,99.8),FQuat::Identity);
			}
	}
	// the walk block on the new footprint (off until the swap shows it); the cube's own block is the old side's
	FS47Rect R;
	R.Id=TEXT("midnight:parts-cabinets-lift");
	R.MinX=X-1.62; R.MaxX=X+1.62; R.MinZ=Wall-2*Half; R.MaxZ=Wall;
	R.bEnabled=false;
	M->Web->CollidersMutable(TEXT("road")).Add(R);
	CabinetSwap->OldRect(G,TEXT("midnight:parts-cabinets"));
	CabinetSwap->NewRect(G,R.Id);
	// the first-aid box and the bell panel on the new front (flush against door face Z 2087.33, not buried inside metal doors; prompts keep FirstAid and BellSwitch)
	constexpr double DoorClearShift = Shift - 0.09;
	if(auto* Aid=Prop(TEXT("/Game/EastWing/Props/Extras/SM_EW_FirstAidBox"),{FirstAid.Aim.X,FirstAid.Aim.Y-.15,FirstAid.Aim.Z+DoorClearShift},{36,14.4,30}))
	{
		Aid->SetWorldRotation(FRotator::ZeroRotator);
		PartsCabinets.Add(Aid); CabinetSwap->New(G,Aid);
	}
	if(auto* Panel=Prop(TEXT("/Game/ArchiveProps/SM_ArchiveProps_Switchboard"),{BellSwitch.Aim.X,BellSwitch.Aim.Y-.19,BellSwitch.Aim.Z+DoorClearShift},{15,44,37}))
	{
		Panel->SetWorldRotation(FRotator(0,90,0));
		PartsCabinets.Add(Panel); CabinetSwap->New(G,Panel);
		auto* Label=Component<UTextRenderComponent>(M->Web);
		Label->SetText(FText::FromString(TEXT("SHOP BELL TEST")));
		Label->SetHorizontalAlignment(EHTA_Center);
		Label->SetWorldSize(4.f);
		Label->SetTextRenderColor(FColor(236,216,172));
		Label->SetWorldLocationAndRotation(S47Three::ToUE(BellSwitch.Aim.X,BellSwitch.Aim.Y+.25,BellSwitch.Aim.Z-.08+DoorClearShift),FRotator(0,-90,0));
		Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PartsCabinets.Add(Label); CabinetSwap->New(G,Label);
	}
	CabinetSwap->Step();
	UE_LOG(LogTemp,Display,TEXT("S47 Midnight: workshop lockers modelled (%d new parts, blue %s); s47.look.GasModels.Lockers %s"),CabinetSwap->NewParts(),Blue?TEXT("yes"):TEXT("no"),CabinetSwap->Shows()?TEXT("shows"):TEXT("off"));
}

// D320 (S4 TRAFFIC with S1): a point inside a parked customer's car (its walk block) moved just past the nearest side, so a figure
// let go there (the true form's run out, the hunter it hands over to) can still find a path. Other blocks are left alone.
FVector2D FS47MidnightStation::FState::ClearOfCars(FVector2D P,double Margin) const
{
	for(int32 Pass=0;Pass<3;++Pass)
	{
		bool bMoved=false;
		for(const FS47Rect& R:Blocks())
		{
			if(!R.Id.StartsWith(TEXT("midnight:traffic-")) || P.X<=R.MinX || P.X>=R.MaxX || P.Y<=R.MinZ || P.Y>=R.MaxZ) continue;
			const double West=P.X-R.MinX, East=R.MaxX-P.X, North=P.Y-R.MinZ, South=R.MaxZ-P.Y;
			const double Least=FMath::Min(FMath::Min(West,East),FMath::Min(North,South));
			if(Least==West) P.X=R.MinX-Margin; else if(Least==East) P.X=R.MaxX+Margin; else if(Least==North) P.Y=R.MinZ-Margin; else P.Y=R.MaxZ+Margin;
			bMoved=true;
		}
		if(!bMoved) break;
	}
	return P;
}

bool FS47MidnightStation::FState::Move(FFigure& Fig,TArray<FVector2D>& Route,double Speed,double Dt) const
{
	double Remain=Speed*Dt;
	const FVector2D Old=Fig.At;
	while (Remain>0 && !Route.IsEmpty())
	{
		const FVector2D D=Route[0]-Fig.At;
		const double Dist=D.Size();
		if(Dist>.001) Fig.Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
		if(Dist>Remain) { Fig.At+=D*(Remain/Dist); break; }
		Fig.At=Route[0]; Route.RemoveAt(0,1,EAllowShrinking::No); Remain-=Dist;
	}
	const bool Moving=!Old.Equals(Fig.At,.0002);
	Fig.Draw(M->Player,Moving);
	return Moving;
}

void FS47MidnightStation::FState::InstallVent()
{
	const double Floor=M->Player->GroundAt(VentPocket.X,VentPocket.Y,4.7);
	auto Piece=[&](const TCHAR* Mesh,const FVector2D& At,double Up,const FVector& Size)
	{
		const bool Plain=FCString::Strcmp(Mesh,TEXT("/Engine/BasicShapes/Cube"))==0;
		if(auto* Part=Prop(Mesh,{At.X,Floor+Up,At.Y},Size,Plain?TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"):nullptr))
		{
			Part->SetCollisionResponseToAllChannels(ECR_Ignore);
			Part->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
			Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Duct.Add(Part);
		}
	};
	Piece(TEXT("/Engine/BasicShapes/Cube"),VentPocket,1.3,{96,124,7});
	Piece(TEXT("/Engine/BasicShapes/Cube"),VentPocket+FVector2D(0,-.6),0,{96,5,130});
	// The return duct abuts the facade. Its bay-facing service opening lets the clerk slip out
	// along the wall while the tracker works the front grille.
	Piece(TEXT("/Engine/BasicShapes/Cube"),VentPocket+FVector2D(0,.6),1.12,{96,5,18});
	Piece(TEXT("/Game/Signal47/Art/PhotoLab/SM_PhotoLab_Ventilation"),XZ(Vent.Aim),.12,{11,113,110});
	// The front grille and returns provide an actual solid cover and a walk obstacle on the forecourt.
	FS47Rect B; B.Id=TEXT("midnight:shop-air-intake");
	B.MinX=VentPocket.X-.45; B.MaxX=VentPocket.X+.46; B.MinZ=VentPocket.Y-.62; B.MaxZ=VentPocket.Y+.62;
	M->Web->CollidersMutable(TEXT("road")).Add(B);
}

void FS47MidnightStation::FState::SetVent(bool Enter)
{
	if(Enter==InVent) return;
	InVent=Enter;
	auto* Clerk=M->Player.Get();
	if(Enter)
	{
		// Enter from the front grate. The clerk can move back outside or use the grate to leave.
		// Keep the exterior collision intact for the hunter; this is a separate sheltered pocket.
		Clerk->Place(Vent.Stand.X,Vent.Stand.Z,-UE_HALF_PI);
		Clerk->Pos.X=VentPocket.X; Clerk->Pos.Z=VentPocket.Y;
		Clerk->SetCrouch(true); Clerk->bHideLock=true;
		if(FVector2D::Distance(Alien.At,XZ(Vent.Stand))<10. || (HasLast && FVector2D::Distance(LastSeen,XZ(Vent.Stand))<3.))
		{
			InspectVent=true;
			ListenForBell=0.; HasLast=false; Repath=0.;
		}
		Say(TEXT("The grille settles. An open service hatch leads out along the wall."));
	}
	else
	{
		Clerk->Place(VentPocket.X+.08,VentPocket.Y+1.20,UE_PI);
		Clerk->SetCrouch(false);
	}
	if(M->Audio) M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.43f,.At=Vent.Aim});
}

void FS47MidnightStation::FState::Strike(int32 Damage, const TCHAR* Contact)
{
	if(Crew.Active) { Crew.Hit(0,Damage); ClerkHealth=Crew.Clerk[0].Health; }
	else ClerkHealth=FMath::Max(0,ClerkHealth-Damage);
	LowestHealth=FMath::Min(LowestHealth,ClerkHealth);
	{ // S2 GORE: spray, lens spatter, red edge, shake and a snap toward whichever figure is nearest
		TArray<FVector2D,TInlineAllocator<5>> GoreNear;
		for(const FFigure* Fig:{&Alien,&Leaper,&TallClerk,&BinVisitor})
			if((Fig->Root.IsValid() || Fig->Static.IsValid()) && !(Fig==&Alien && Turn.HoldsHunter())) GoreNear.Add(Fig->At);
		FVector2D FormAt; double FormHeight=0.; // S1 TrueForm (D319): the form at the counter struck too
		if(Turn.Target(FormAt,FormHeight)) GoreNear.Add(FormAt);
		Gore.ClerkStruck(Damage,ClerkHealth,GoreNear);
	}
	if(Brace==EBrace::Fitting) { Brace=EBrace::Carried; FitTime=0.; }
	DressingTime=0.;
	NextHealthPoint=5.;
	if(M->Audio) M->Audio->Sfx(TEXT("thudSoft"),FS47Sound{.Gain=.85f});
	if(ClerkHealth>0)
		Say(FString::Printf(TEXT("%s  Health %d/100. %s"),Contact,ClerkHealth,DressingUsed ? TEXT("Break contact.") : TEXT("There's a first-aid tin on the blue parts cabinets.")));
	else
	{
		if(Crew.Active) { ApplyClerkCondition(0); Say(TEXT("You are down. Call your colleague over.")); TakeFxPlay(S47MidnightTakeFx::EKind::Grab,XZ(M->Player->Pos),0); return; }
		Caught=true; Threats=0;
		Say(TEXT("Your knees give way. The footsteps stop beside you."));
	}
	// TAKE-FX: struck in the back, it tries to take the clerk (the light from above); down for good, it does
	TakeFxPlay(Caught ? S47MidnightTakeFx::EKind::Taken : S47MidnightTakeFx::EKind::Grab,XZ(M->Player->Pos),0);
}

void FS47MidnightStation::FState::StepRecovery(double Dt)
{
	// G-06: breath comes back only up to tonight's limit (100 unless a stiff shoulder came with the timecard).
	if(!Crew.Active && ClerkHealth<HealthCap)
	{
		NextHealthPoint-=Dt;
		if(NextHealthPoint<=0.)
		{
			const int32 Points=1+FMath::FloorToInt(-NextHealthPoint);
			ClerkHealth=FMath::Min(HealthCap,ClerkHealth+Points);
			NextHealthPoint+=Points;
		}
	}
	if(DressingTime<=0.) return;
	if(ClerkHealth==100)
	{
		DressingTime=0.;
		Say(TEXT("Your breathing settles. The dressing is still sealed."));
		return;
	}
	if(!AtFirstAid())
	{
		DressingTime=0.;
		Say(TEXT("You let the dressing go. The packet is still in the tin."));
		return;
	}
	DressingTime=FMath::Max(0.,DressingTime-Dt);
	if(DressingTime>0.) return;
	DressingUsed=true;
	// G-06: the dressing also takes care of a stiff shoulder from an earlier night; only later hits count toward tomorrow.
	const bool bShoulder=HealthCap<100;
	HealthCap=100; LowestHealth=100;
	ClerkHealth=FMath::Min(100,ClerkHealth+50);
		if(Crew.Active) Crew.Clerk[0].Health=ClerkHealth;
	if(bShoulder) UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: stiff shoulder dressed, health %d of 100"),ClerkHealth);
	Say(FString::Printf(TEXT("Dressing secured%s. Health %d/100. The tin is empty."),bShoulder ? TEXT(" over the stiff shoulder") : TEXT(""),ClerkHealth));
}

bool FS47MidnightStation::FState::InspectGrille(double Dt)
{
	if(!InspectVent || FVector2D::Distance(Alien.At,XZ(Vent.Stand))>1.2) return false;
	if(VentCheck==0.)
	{
		Say(TEXT("A fingernail drags along the intake grille. The latch starts to turn."));
		if(M->Audio) M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.78f,.At=Vent.Aim});
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: tracker inspecting the actual service intake"));
	}
	Alien.Yaw=180.; Alien.Draw(M->Player,false);
	VentCheck+=Dt;
	if(VentCheck<2.25) return true;
	++VentChecks; InspectVent=false; VentCheck=0.; VentRest=10.; HuntPath.Reset(); Repath=0.;
	if(InVent)
	{
		SetVent(false);
		Strike(25,TEXT("The tracker rips the grille open. You spill through the service hatch."));
		TrackerRecovery=1.3;
	}
	else Say(TEXT("The grille drops shut. The recess is empty."));
	return true;
}

void FS47MidnightStation::FState::UseSensor(const FMark& Site)
{
	if(Hand==EHand::Sensor)
	{
		Hand=EHand::Empty; SensorPlace=(&Site==&SensorFront)?ESensorPlace::Front:ESensorPlace::Bay;
		SetSensorAt(Site);
		Say(SensorPlace==ESensorPlace::Front?TEXT("Portable alarm armed at the shop entrance."):TEXT("Portable alarm armed at the service shutter."));
	}
	else
	{
		auto* Camera=M->Player->FindComponentByClass<UCameraComponent>();
		if(!Camera) return;
		auto* Device=PortableSensor.Get();
		const FVector K=Device->GetComponentScale();
		Device->AttachToComponent(Camera,FAttachmentTransformRules::KeepWorldTransform);
		Device->SetRelativeLocationAndRotation(FVector(41,-23,-23)-Device->GetStaticMesh()->GetBoundingBox().GetCenter()*K,FRotator::ZeroRotator);
		Carry(EHand::Sensor); SensorPlace=ESensorPlace::Carried;
		Say(TEXT("Portable alarm in hand. Set it on the brass floor pad outside either door."));
	}
}

void FS47MidnightStation::FState::StepTripAlarm(double Dt)
{
	if(SensorFired)
	{
		const FVector2D Here=SensorHitLeaper?Leaper.At:Alien.At;
		if(ObservedSensorHold<3. && Here.Equals(DetectionPoint,.02)) ObservedSensorHold+=Dt;
		return;
	}
	if(SensorPlace!=ESensorPlace::Front && SensorPlace!=ESensorPlace::Bay) return;
	const FVector2D Mat=XZ(SensorSite()->Aim);
	const bool WalkerHere=FVector2D::DistSquared(Alien.At,Mat)<=1.55*1.55;
	const bool LeaperHere=Duo && Leaper.Lift<.25 && FVector2D::DistSquared(Leaper.At,Mat)<=1.55*1.55;
	if(!WalkerHere && !LeaperHere) return;
	SensorFired=true;
	SensorHitLeaper=!WalkerHere;
	DetectionPoint=WalkerHere?Alien.At:Leaper.At;
	if(WalkerHere) ShotStun=FMath::Max(ShotStun,3.5);
	else { Leap=ELeap::Recover; LeapTime=3.5; Leaper.Lift=0.; }
	if(M->Audio)
	{
		M->Audio->Beep(1020,.17,.23);
		M->Audio->Beep(760,.25,.22,.21);
	}
	Say(SensorPlace==ESensorPlace::Front ? TEXT("The front floor alarm squeals. The footsteps stop, then turn again.") : TEXT("The bay floor alarm squeals. The footsteps stop, then turn again."));
	UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche floor alarm: %s contact %.2f m from %s, sound and 3.5 s hold"),
		WalkerHere?TEXT("walker"):TEXT("leaper"),FVector2D::Distance(DetectionPoint,Mat),SensorPlace==ESensorPlace::Front?TEXT("shop"):TEXT("bay"));
}

void FS47MidnightStation::FState::StepLeaper(double Dt)
{
	if(!Duo) return;
	const FVector2D Clerk=XZ(M->Player->Pos);
	const auto OpenLine=[&](const FVector2D& From,const FVector2D& End)
	{
		FHitResult Hit;
		const double Floor=M->Player->GroundAt(From.X,From.Y,ShopFloor);
		const double EndY=M->Player->GroundAt(End.X,End.Y,ShopFloor);
		return FS47ThreatNavigation::SegmentClear(From,End,Blocks(),.12)
			&& !VisibleHit(S47Three::ToUE(From.X,Floor+.7,From.Y),S47Three::ToUE(End.X,EndY+.72,End.Y),Hit);
	};
	const double Range=FVector2D::Distance(Leaper.At,Clerk);
	if(Leap==ELeap::Warn)
	{
		Leaper.Draw(M->Player,false);
		if((LeapTime-=Dt)<=0.) { Leap=ELeap::Air; LeapTime=0.; }
		return;
	}
	if(Leap==ELeap::Air)
	{
		LeapTime=FMath::Min(.64,LeapTime+Dt);
		const double Alpha=LeapTime/.64;
		const FVector2D Previous=Leaper.At;
		const FVector2D Next=FMath::Lerp(Launch,Landing,Alpha);
		const bool Clear=OpenLine(Previous,Next);
		if(Clear) Leaper.At=Next;
		Leaper.Lift=Clear? .9*4.*Alpha*(1.-Alpha):0.;
		Leaper.Draw(M->Player,true);
		const double Span=(Leaper.At-Previous).SizeSquared();
		const double Nearest=Span>.0001 ? FMath::Clamp(FVector2D::DotProduct(Clerk-Previous,Leaper.At-Previous)/Span,0.,1.) : 0.;
		const bool Touched=!InVent && !StaffRoom.InLocker() && FVector2D::Distance(Clerk,FMath::Lerp(Previous,Leaper.At,Nearest))<.65 && OpenLine(Leaper.At,Clerk); // STAFF ROOM
		if(Clear && Alpha<1. && !Touched) return;
		++Lunges;
		Leaper.Lift=0.; Leaper.Draw(M->Player,false);
		Leap=ELeap::Recover; LeapTime=3.5;
		if(Touched)
		{
			++Grazes;
			Strike(15,TEXT("Claws catch your coat. Get behind something before it springs again."));
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: low alien made contact at %s, grazes %d"),*Leaper.At.ToString(),Grazes);
		}
		return;
	}
	if(Leap==ELeap::Recover)
	{
		Leaper.Draw(M->Player,false);
		if((LeapTime-=Dt)<=0.) { Leap=ELeap::Patrol; CrawlRepath=0.; }
		return;
	}
	const bool Sees=!InVent && !StaffRoom.InLocker() && Range<11. && OpenLine(Leaper.At,Clerk); // STAFF ROOM: the leaper does not see or reach into the end locker
	SearchShot=Sees?0.:FMath::Max(0.,SearchShot-Dt);
	if(Sees && Range<6.)
	{
		Launch=Leaper.At; Landing=Clerk;
		const FVector2D D=Landing-Launch;
		Leaper.Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
		Leap=ELeap::Warn; LeapTime=.95; Leaper.Lift=-.08;
		Say(TEXT("The low one folds its legs and shrieks. Move out of its line."));
		if(M->Audio) M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.68f,.Rate=1.35f,.At=FVector(Launch.X,M->Player->GroundAt(Launch.X,Launch.Y,ShopFloor)+.5,Launch.Y),.Dur=.62f});
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: leaper warned and committed to the visible position"));
		return;
	}
	if((CrawlRepath-=Dt)<=0.)
	{
		CrawlRepath=1.;
		const FVector2D Patrol=StartedAtBay?BayOutside:DoorOutside;
		if(!Sees && FVector2D::Distance(Leaper.At,Patrol)<1.) StartedAtBay=!StartedAtBay;
		CrawlPath=Path(Leaper.At,Sees?Clerk:(SearchShot>0.?LastShot:Patrol));
	}
	Move(Leaper,CrawlPath,Sees?1.9:1.2,Dt);
}

void FS47MidnightStation::FState::SetCircuit(bool bPowered,bool bLive)
{
	if(bPowered!=CircuitOut) return;
	CircuitOut=!bPowered;
	Backrooms.Power(bPowered);
	if(bLive) StoreLook.SetPower(M,bPowered);
	if(ScannerBeam.IsValid()) ScannerBeam->SetVisibility(bPowered);
	if(ScannerBeamLift.IsValid()) ScannerBeamLift->SetVisibility(bPowered);
	if(auto* Crt=Terminal.Get())
	{
		const int32 Slot=Crt->GetMaterialIndex(TEXT("display"));
		if(Slot!=INDEX_NONE)
			Crt->SetMaterial(Slot,bPowered ? nullptr : Asset<UMaterialInterface>(TEXT("/Game/Free/Town/gas_station/Materials/M_Black")));
	}
	AS47Props::SetLitPower(TEXT("gasInsideTubes"),bPowered);
}

void FS47MidnightStation::FState::CallShop()
{
	if(CallCooldown>0.) return;
	CallCooldown=15.;
	FS47Sound Sound;
	Sound.At=DispatchPhoneMark.Aim;
	Sound.Gain=.88f;
	Sound.Dur=1.4f;
	if(M->Audio) M->Audio->Sfx(TEXT("phoneRing"),Sound);
	Say(TEXT("The shop bell rings at the till, across the wall."));
	if(FVector2D::Distance(Alien.At,AtTill)>22.) return;
	ListenForBell=10.; InspectVent=false; VentCheck=0.;
	Repath=0.;
	UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: shop bell audible at till; investigation pending"));
}

bool FS47MidnightStation::FState::HoldUnderGaze(double Dt, double Floor)
{
	if(!GazeSensitive) return false;
	const FVector Head(Alien.At.X, Floor+1.55, Alien.At.Y);
	const FVector Eye=M->Player->EyeUE();
	const FVector Direction=S47Three::ToUE(Head)-Eye;
	FHitResult Hit;
	const bool WasHeld=GazeHeld;
	// The clerk must see the creature itself. Facing the cabinet that conceals it has no effect.
	GazeHeld=Direction.SizeSquared()<FMath::Square(2000.)
		&& FVector::DotProduct(Direction.GetSafeNormal(),M->Player->ForwardUE())>.91
		&& !VisibleHit(Eye,S47Three::ToUE(Head),Hit,true);
	if(GazeHeld)
	{
		if(!WasHeld)
		{
			if(!GazeHintGiven) Say(TEXT("It went still when you looked. The clicking stopped."));
			GazeHintGiven=true;
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: alien held by clerk's line of sight"));
		}
		GazeSoundIn=0.;
		return true;
	}
	if((GazeSoundIn-=Dt)<=0.)
	{
		if(M->Audio) M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.5f,.Rate=.67f,.At=Head});
		GazeSoundIn=1.85;
	}
	return false;
}

// the car rolls in: its in-take now, its idle loop from where the in-take settles, both on the panner that follows it
void FS47MidnightStation::FState::CarSoundStart()
{
	CarPan.Reset(); HoseRung=false; PumpWait=0.; PumpHorns=0; HornStage=EPump::Off;
	if(!FS47MidnightStation::SoundsOn() || !M->Audio || !M->Audio->Ctx.IsValid()) return;
	// PLAY-1208 (s47.caliche.RealCarSounds, in S47MidnightTraffic.cpp): the game's recorded idle, no made in-take
	const bool bReal=RealCarSounds();
	const FString In=bReal ? FString() : M->Audio->Recorded(TEXT("v8in")), Idle=bReal ? FString(TEXT("engineIdle")) : M->Audio->Recorded(TEXT("v8idle"));
	if(In.IsEmpty() && Idle.IsEmpty()) return;
	CarPan=M->Audio->Spatial(CarSoundAt(),2.f);
	if(!CarPan.IsValid()) return;
	if(!In.IsEmpty()) M->Audio->Sfx(In,FS47Sound{.Gain=.8f,.DestNode=CarPan});
	if(!Idle.IsEmpty()) M->Audio->LoopSfx(CarLoopKey,Idle,FS47Sound{.Gain=.6f,.When=In.IsEmpty() ? 0.f : 4.3f,.DestNode=CarPan});
	UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: fleet car engine, pump %d"),Number);
}

bool FS47MidnightStation::FState::RealCarSounds()
{
	static IConsoleVariable* const Real=IConsoleManager::Get().FindConsoleVariable(TEXT("s47.caliche.RealCarSounds"));
	return Real && Real->GetInt()!=0;
}

// the driver waiting at the pump with the clerk away from the car: a tap, then a long blast, again while it lasts
void FS47MidnightStation::FState::StepHorn(double Dt)
{
	if(!FS47MidnightStation::SoundsOn() || Threats>0 || (Pump!=EPump::Parked && Pump!=EPump::Paid)) { PumpWait=0.; PumpHorns=0; HornStage=Pump; return; }
	if(HornStage!=Pump) { HornStage=Pump; PumpWait=0.; PumpHorns=0; }
	if(FVector2D::Distance(XZ(M->Player->Pos),FVector2D(CarX(),CarZ))<HornNear) { PumpWait=0.; PumpHorns=0; return; }
	PumpWait+=Dt;
	const int32 Due=HornDue(PumpWait,PumpHorns);
	if(Due==0 || !M->Audio) return;
	++PumpHorns;
	const FString Name=M->Audio->Recorded(Due==2 ? TEXT("carhornlong") : TEXT("carhorntap"));
	if(Name.IsEmpty()) return;
	FS47Sound O; O.Gain=Due==2 ? .95f : .8f;
	if(CarPan.IsValid()) O.DestNode=CarPan; else O.At=CarSoundAt()+FVector(0,.3,3.8);
	M->Audio->Sfx(Name,O);
	Say(Due==2 ? FString::Printf(TEXT("The driver at pump %d leans on the horn."),Number) : FString(TEXT("A short honk from the pumps.")));
	UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: pump horn %s after %.0f s, pump %d, stage %d"),Due==2 ? TEXT("long") : TEXT("tap"),PumpWait,Number,int32(Pump));
}

// the hunter's footfalls on the concrete, a stride apart, where it walks
void FS47MidnightStation::FState::HunterFootfall(double Moved)
{
	if(!FS47MidnightStation::SoundsOn() || !M->Audio || Moved<=0.) return;
	HunterStrideLeft-=Moved;
	if(HunterStrideLeft>0.) return;
	HunterStrideLeft+=HunterStride;
	if(HunterStrideLeft<0.) HunterStrideLeft=HunterStride;
	if(HunterFootfalls==0) UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hunter footfalls heard at %.2f,%.2f"),Alien.At.X,Alien.At.Y);
	const double Floor=M->Player->GroundAt(Alien.At.X,Alien.At.Y,ShopFloor);
	// s47.caliche.HideRooms: a placed sound behind a shut door is cut to 800 Hz and -8 dB (s47.audio.Obstruct); with the clerk in
	// a washroom or the closet the stride is struck harder, so it still comes through the door about as loud as in the open (HideStepGain)
	const bool bBehindDoor=HideActive() && FS47MidnightBackrooms::HideRoomAt(XZ(M->Player->Pos))!=INDEX_NONE;
	M->Audio->Sfx(FString::Printf(TEXT("stepConcrete%d"),HunterFootfalls++%5),
		FS47Sound{.Gain=bBehindDoor ? HideStepGain : .5f,.Rate=FMath::FRandRange(.74f,.82f),.At=FVector(Alien.At.X,Floor+.05,Alien.At.Y)});
}

void FS47MidnightStation::FState::HideKnockSound(int32 Door,int32 Knock) const
{
	if(!M->Audio) return;
	const FVector At=HideDoorSoundAt(Door,1.1);
	if(!FS47MidnightStation::SoundsOn())
	{
		M->Audio->Play(TEXT("door_metal"),.55f,S47Three::ToUE(At),float(.70+.07*Knock));
		return;
	}
	const FString Rap=M->Audio->Recorded(TEXT("knock"),TEXT("thudSoft"));
	const bool bWeight=Knock>=FS47MidnightHide::KnocksBeforeBreak;
	for(int32 K=0;K<(bWeight ? 3 : 2);++K)
		M->Audio->Sfx(Rap,FS47Sound{.Gain=bWeight ? .95f : .75f,.Rate=FMath::FRandRange(.90f,.98f),.At=HideDoorSoundAt(Door,1.25),.When=.26f*K});
	// from the third knock it leans on the door: the latch rattles in its keeper
	if(bWeight) M->Audio->Play(TEXT("door_metal"),.45f,S47Three::ToUE(At),float(.62+.04*Knock));
	UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide knock sound %d at %s"),Knock,*FS47MidnightBackrooms::DoorName(Door));
}

void FS47MidnightStation::FState::PutPacketOnCounter()
{
	ClearPacket();
	if(Packet==ES47MapPacket::None) return;
	// A separate prepaid bundle, on the customer's side of the scanned grocery line.
	const FVector Base(7980.25,6.405,2069.96);
	auto* Paper=Prop(TEXT("/Game/RecordsRoom/SM_Rec_Papers"),Base,{23,17,1.8},
		TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper"));
	if(Paper) MapParts.Add(Paper);
	if(Packet==ES47MapPacket::WithReceipt)
	{
		if(auto* Slip=Prop(TEXT("/Engine/BasicShapes/Cube"),Base+FVector(.03,.02,.08),{9,13,.35},
			TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBlueLift"))) MapParts.Add(Slip);
	}
	auto* Label=Component<UTextRenderComponent>(M->Web);
	Label->SetText(FText::FromString(Packet==ES47MapPacket::WithReceipt ? TEXT("COUNTY MAPS / PAID") : TEXT("COUNTY MAPS")));
	Label->SetWorldSize(1.9f);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetVerticalAlignment(EVRTA_TextCenter);
	Label->SetTextRenderColor(FColor(62,44,29));
	Label->SetWorldLocationAndRotation(S47Three::ToUE(Base+FVector(0,.032,0)),FRotator(90,90,0));
	Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MapParts.Add(Label);
}

void FS47MidnightStation::FState::ShowTag()
{
	RemoveTag();
	if(ObservedTag<0) return;
	// The brass tag is laid on the original counter return, left of the till, facing the clerk.
	const int32 Shape=ObservedTag%4;
	const FVector Base(7981.7,ShopFloor+.959,2070.25);
	const FString Model=Shape==0?TEXT("/Engine/BasicShapes/Cylinder"):TEXT("/Engine/BasicShapes/Cube");
	const FVector Size=Shape==3?FVector(16.,7.5,.85):FVector(11.5,11.5,.85);
	if(auto* Plate=Prop(Model,Base,Size,TEXT("/Game/Free/Town/gas_station/Materials/M_Brass")))
	{
		if(Shape==2) Plate->SetWorldRotation(FRotator(0,45,0));
		TagParts.Add(Plate);
	}
	const FVector Eyelet(Base.X+.048,Base.Y+.0086,Base.Z);
	if(auto* Hole=Prop(TEXT("/Engine/BasicShapes/Cylinder"),Eyelet,{.9,.9,.09},TEXT("/Game/Free/Town/gas_station/Materials/M_Black"))) TagParts.Add(Hole);
	auto* Stamp=Component<UTextRenderComponent>(M->Web);
	Stamp->SetText(FText::FromString(FS47MidnightCounter::TagStamp(ObservedTag)));
	Stamp->SetWorldSize(4.8f);
	Stamp->SetHorizontalAlignment(EHTA_Center);
	Stamp->SetVerticalAlignment(EVRTA_TextCenter);
	Stamp->SetTextRenderColor(FColor(250,234,197));
	Stamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Stamp->SetCastShadow(false);
	Stamp->SetWorldLocationAndRotation(S47Three::ToUE(Base.X-.012,Base.Y+.0098,Base.Z),FRotator(90,90,0));
	TagParts.Add(Stamp);
}

void FS47MidnightStation::FState::HoseVisible(bool Show)
{
	for(auto C:Hose) if(C.IsValid()) C->DestroyComponent();
	Hose.Reset();
	// MODEL-LIFT wave 2 (.Pumps): the REGULAR pump's stowed hose and nozzle on this side hide while the code's hose shows
	S47CalicheLift::SetPumpFilling(Show ? (Side()>0. ? 1 : -1) : 0);
	if(!Show) return;
	const double Floor=M->Player->GroundAt(CarX(),ParkZ,4.7);
	const double D=Side();
	const FVector Points[]={{IslandX+.22*D,Floor+1.98,2052.4+.46*D},{IslandX+1.1*D,Floor+.28,2052.48},{IslandX+1.9*D,Floor+.2,2052.5},{IslandX+2.76*D,Floor+.96,2052.4}};
	for(int32 I=1;I<UE_ARRAY_COUNT(Points);++I)
	{
		const FVector A=S47Three::ToUE(Points[I-1]), B=S47Three::ToUE(Points[I]);
		if(auto* C=Prop(TEXT("/Engine/BasicShapes/Cylinder"),Points[I],{4,4,(B-A).Size()},TEXT("/Game/Free/Town/gas_station/Materials/M_Rubber")))
		{
			C->SetWorldLocationAndRotation((A+B)*.5, FQuat::FindBetweenNormals(FVector::UpVector,(B-A).GetSafeNormal()));
			Hose.Add(C);
		}
	}
}

void FS47MidnightStation::FState::DrawAisleCan()
{
	if (!AisleCan.IsValid()) return;
	const FVector At=AisleChest();
	FVector Grip=S47Three::ToUE(At-FVector(0,.40,0))+FRotator(0,AisleWalker.Yaw-90.,0).RotateVector(FVector(8.,26.,0.));
	if (AisleWalker.Rig && AisleWalker.Rig->Mesh.IsValid())
	{
		auto* Body=AisleWalker.Rig->Mesh.Get();
		if (Body->GetBoneIndex(TEXT("hand_r"))!=INDEX_NONE)
		{
			const FVector Facing=FRotator(0,AisleWalker.Yaw,0).Vector();
			if (Body->GetBoneIndex(TEXT("lowerarm_r"))!=INDEX_NONE)
			{
				const FTransform Elbow=Body->GetSocketTransform(TEXT("lowerarm_r"));
				const FVector Forearm=(Body->GetSocketLocation(TEXT("hand_r"))-Elbow.GetLocation()).GetSafeNormal();
				// Bend the carrying arm at the elbow while the walk clip continues to drive the shoulder.
				const FVector Toward=(Facing+FVector::UpVector*.4).GetSafeNormal();
				if (!Forearm.IsNearlyZero())
				{
					const FQuat Aim=FQuat::FindBetweenNormals(Forearm,Toward)*Elbow.GetRotation();
					Body->SetBoneRotationByName(TEXT("lowerarm_r"),Aim.Rotator(),EBoneSpaces::WorldSpace);
					Body->RefreshBoneTransforms();
				}
			}
			Grip=Body->GetSocketLocation(TEXT("hand_r"));
			if (Body->GetBoneIndex(TEXT("middle_01_r"))!=INDEX_NONE)
				Grip=Body->GetSocketLocation(TEXT("middle_01_r"));
			else if (Body->GetBoneIndex(TEXT("lowerarm_r"))!=INDEX_NONE)
				Grip+=(Grip-Body->GetSocketLocation(TEXT("lowerarm_r"))).GetSafeNormal()*8.;
			Grip+=Facing*3.5;
		}
	}
	const auto Box=AisleCan->GetStaticMesh()->GetBoundingBox();
	AisleCan->SetWorldLocation(Grip-Box.GetCenter()*AisleCan->GetComponentScale());
}

bool FS47MidnightStation::FState::AisleReached(const FVector2D& Goal,double Dt)
{
	if (AisleWalker.At.Equals(Goal,.09)) return true;
	AisleRepath-=Dt;
	if (AisleRepath<=0.)
	{
		AislePath=Path(AisleWalker.At,Goal); AisleRepath=1.;
	}
	if (!AislePath.IsEmpty() && FS47ThreatNavigation::SegmentClear(AisleWalker.At,AislePath[0],Blocks(),.14))
	{
		const FVector2D Before=AisleWalker.At;
		Move(AisleWalker,AislePath,1.42,Dt);
		ChimeIfCrossed(Before,AisleWalker.At);
	}
	else AisleWalker.Draw(M->Player,false);
	DrawAisleCan();
	return AisleWalker.At.Equals(Goal,.09);
}

void FS47MidnightStation::FState::AdvanceAisleVisitor(double Dt)
{
	if (AislePhase==EAisle::Done) return;
	if (AislePhase==EAisle::Before)
	{
		if (RosterNight!=6 || ShopperSerial<4 || Visitor!=EVisitor::Waiting) return;
		if ((AisleDelay-=Dt)>0.) return;
		AislePickedReserve=Retail.Stock(0)<=0;
		if (AislePickedReserve && Retail.ReserveStock(0)<=0) { AislePhase=EAisle::Done; return; }
		MakeFigure(M->Web,AisleWalker,(ShopperRole+3)%8,false);
		if (!AisleWalker.Root.IsValid() && !AisleWalker.Static.IsValid()) { ClearAisleVisitor(); return; }
		AisleWalker.At=Pavement; AisleWalker.Draw(M->Player,false); AislePhase=EAisle::Entering;
		if(!FS47MidnightStation::SoundsOn()) Bell(); // CALICHE-SOUNDS-20261208: the door chime at the threshold instead (AisleReached)
	}
	switch (AislePhase)
	{
	case EAisle::Entering:
		if (AisleReached(AislePickedReserve?ReserveVisit:XZ(Marks[2].Stand),Dt)) { AislePhase=EAisle::Browsing; AisleDelay=2.4; }
		break;
	case EAisle::Browsing:
		{
			const FVector2D To=AislePickedReserve ? FVector2D(.56,.02) : XZ(StockDisplay[0].Aim)-AisleWalker.At;
			AisleWalker.Yaw=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X)); AisleWalker.Draw(M->Player,false);
		}
		if ((AisleDelay-=Dt)>0.) break;
		if (!AislePickedReserve && Retail.Stock(0)<=0 && Retail.ReserveStock(0)>0)
		{
			AislePickedReserve=true; AislePhase=EAisle::Entering; AislePath.Reset(); AisleRepath=0.; break;
		}
		AisleCan=StockPackage(0,StockDisplay[0].Aim);
		if (!AisleCan.IsValid() || !Retail.TakeUnpaidCola(AislePickedReserve))
		{
			if (AisleCan.IsValid()) AisleCan->DestroyComponent();
			AisleCan.Reset(); AislePhase=EAisle::Leaving; AisleRepath=0.; break;
		}
		UpdateStockDisplay(); DrawAisleCan(); AislePhase=EAisle::Outbound; AisleRepath=0.;
		break;
	case EAisle::Outbound:
		if (!AisleAlarm && FVector2D::Distance(AisleWalker.At,DoorInside)<1.0)
		{
			AisleAlarm=true;
			if(M->Audio)
			{
				auto Source=M->Audio->Spatial(FVector(DoorInside.X,ShopFloor+1.1,DoorInside.Y));
				M->Audio->Beep(1360,.12,.27,0.f,TEXT("square"),Source);
				M->Audio->Beep(1680,.12,.25,.17f,TEXT("square"),Source);
			}
			Say(TEXT("The front-door sensor chirps. Someone is leaving with a cola."));
		}
		if (!AisleAtDoor)
		{
			if (AisleReached(DoorInside,Dt)) { AisleAtDoor=true; AislePath.Reset(); AisleRepath=0.; }
			break;
		}
		if (AisleReached(Pavement,Dt)) { AisleLost=Retail.LoseUnpaidCola(); ClearAisleVisitor(); }
		break;
	case EAisle::Question:
		{
			const FVector2D Toward=XZ(M->Player->Pos)-AisleWalker.At;
			AisleWalker.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Toward.Y,Toward.X));
			AisleWalker.Draw(M->Player,false); DrawAisleCan();
			if ((AisleDelay-=Dt)<=0.) { AislePhase=EAisle::Outbound; AisleRepath=0.; }
		}
		break;
	case EAisle::Returning:
		if (!AisleReserve && !Retail.CanReturnColaToFront()) { AisleReserve=true; AisleRepath=0.; AislePath.Reset(); }
		if (!AisleReached(AisleReserve?ReserveVisit:XZ(Marks[2].Stand),Dt)) break;
		if (!Retail.ReturnUnpaidCola(AisleReserve)) break;
		AisleCan->DestroyComponent(); AisleCan.Reset(); AisleReturned=true; UpdateStockDisplay();
		AislePhase=EAisle::Leaving; AisleRepath=0.;
		Say(TEXT("The cola is back on the display."));
		break;
	case EAisle::Leaving:
		if (AisleReached(Pavement,Dt)) ClearAisleVisitor();
		break;
	case EAisle::Before: case EAisle::Done:
	default: break;
	}
}

 // S3 Odd: not with an odd visitor here
// Review 8 Dec: work the game asked for at this moment holds the waiting clock (it neither runs nor resets): the spill and the
// broken stock a shot left at the checkout, the delivery at west receiving and the cases it brings, the door-check shopper of
// night 6, and a word with the clerk claiming drawer pay or with the relief at the service door.
bool FS47MidnightStation::FState::RestlessExcused() const
{
	const FVector2D Clerk=XZ(M->Player->Pos);
	const bool bCleanup=WipedThrough<Incidents || DisposedIncidents<Incidents || Hand==EHand::Mop || Hand==EHand::IncidentSack;
	const bool bReceiving=(GroceryGateHint && !GroceryUnloaded && SupplyPickup.IsValid()) || Hand==EHand::GroceryCrate || Hand==EHand::SupplyCrate;
	const bool bDoorCheck=AislePhase!=EAisle::Before && AislePhase!=EAisle::Done;
	const bool bPayroll=bExtraPresent && !bExtraLeft && FVector2D::Distance(Clerk,ExtraClerk.At)<3.;
	const bool bRelief=ReliefCalled && !ReliefDecided && (ReliefWorker.Root.IsValid() || ReliefWorker.Static.IsValid()) && FVector2D::Distance(Clerk,XZ(ReliefMark.Stand))<3.;
	// D320: S1's empty skin in the clerk's hands (the game asks for it in the refuse container), S2's local stopped in the doorway
	// by blood, S4's car honking at the clerk in its way or a driver still on the road or getting out (not yet at the till).
	const bool bSkin=Turn.Carrying();
	const bool bDoorBlood=Gore.HoldingAtDoor();
	const bool bCars=Traffic && (Traffic->ClerkHoldsCar() || Traffic->DriverOnTheWay() || TrafficDoor.IsSet());
	return bCleanup || bReceiving || bDoorCheck || bPayroll || bRelief || bSkin || bDoorBlood || bCars;
}

void FS47MidnightStation::FState::StartSupplyTruck()
{
	const TCHAR* Model=TEXT("/Game/Free/Vehicles/pickup_c10_1966/StaticMeshes/pickup_c10_1966");
	if(auto* Mesh=Asset<UStaticMesh>(Model))
	{
		auto* Truck=Component<UStaticMeshComponent>(M->Web);
		Truck->SetStaticMesh(Mesh);
		Truck->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		const FVector Size=Mesh->GetBoundingBox().GetSize();
		Truck->SetWorldScale3D(FVector(480./FMath::Max(1.,Size.GetMax())));
		Truck->SetWorldRotation(FRotator(0,Size.X>Size.Y?-90.:180.,0));
		SupplyPickup=Truck;
		TruckAge=0.;
		AdvanceShiftEvents(.01);
	}
}

bool FS47MidnightStation::FState::PrepareGroceryBoxes(const std::array<int,3>& Left,int Size,int Parked,bool AtShutter)
{
	for (int32 Row=0;Row<UE_ARRAY_COUNT(GroceryDrops);++Row)
	{
		if (!Left[Row]) continue;
		const FVector Base=Aim(GroceryDrops[Row])-FVector(0,GroceryGrip,0);
		const FVector SizeCm=StockProduct(Row).SizeCm;
		const bool Bulk=Size>1;
		const FVector TraySize=Bulk ? FVector(SizeCm.X*3+2,SizeCm.Y*5+2,SizeCm.Z+2) : FVector(SizeCm.Z+7,SizeCm.X+8,3.8);
		auto* Box=Prop(Bulk ? TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox01") :
			TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_Crate01"),Base,TraySize);
		if (!Box) { ClearGroceryBoxes(); return false; }
		GroceryBoxes[Row]=Box; GroceryHome[Row]=Box->GetComponentTransform();
		GroceryBases[Row]=S47Three::ToUE(Base);
		auto* Pack=StockPackage(Row,Base);
		if (!Pack) { ClearGroceryBoxes(); return false; }
		// Set the printed side face up on the shallow tray. Use actual mesh bounds for its pivot.
		Pack->SetWorldRotation(FRotator(0,90,90));
		const FBox Bounds=Pack->GetStaticMesh()->GetBoundingBox().TransformBy(Pack->GetComponentTransform());
		const FVector Rest=GroceryBases[Row]+FVector(0,0,TraySize.Z-.4);
		Pack->AddWorldOffset(Rest-FVector(Bounds.GetCenter().X,Bounds.GetCenter().Y,Bounds.Min.Z));
		Pack->AttachToComponent(Box,FAttachmentTransformRules::KeepWorldTransform);
		GroceryContents[Row]=Pack;
		auto* Label=Component<UTextRenderComponent>(M->Web);
		Label->SetText(FText::FromString(CaseLabel(Row,Left[Row],Size)));
		Label->SetWorldSize(Bulk?2.9f:2.1f); Label->SetHorizontalAlignment(EHTA_Center); Label->SetVerticalAlignment(EVRTA_TextCenter);
		Label->SetTextRenderColor(FColor(255,242,182)); Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Label->SetWorldLocationAndRotation(S47Three::ToUE(Base+FVector(TraySize.X*.005+.003,TraySize.Z*.005,0)),FRotator::ZeroRotator);
		Label->AttachToComponent(Box,FAttachmentTransformRules::KeepWorldTransform);
		GroceryLabels[Row]=Label;
		if(Parked&(1<<Row)) ParkGroceryBox(Row);
		Box->SetVisibility(AtShutter,true);
	}
	return true;
}

int32 FS47MidnightStation::FState::GroceryInReach() const
{
	if (!GroceryUnloaded || Hand!=EHand::Empty || Threats) return INDEX_NONE;
	const FVector Eye=M->Player->EyeUE(), Forward=M->Player->ForwardUE();
	double Best=.935; int32 Found=INDEX_NONE;
	for (int32 Row=0;Row<UE_ARRAY_COUNT(GroceryDrops);++Row)
	{
		const auto Parked=ParkedCase(Row);
		const auto& Mark=(ParkedCases&(1<<Row)) ? Parked : GroceryDrops[Row];
		auto* Box=GroceryBoxes[Row].Get();
		if (!CanReachBox(Box,Mark)) continue;
		const bool Loose=LooseBoxes.Contains(GroceryBoxes[Row]);
		const FVector Point=Loose ? Box->Bounds.Origin : S47Three::ToUE(Aim(Mark));
		const double Dot=FVector::DotProduct(Forward,(Point-Eye).GetSafeNormal());
		if (Dot>Best && (Loose || Dot>.965)) { Best=Dot; Found=Row; }
	}
	return Found;
}

void FS47MidnightStation::FState::ReceiveGroceryCase(int Row)
{
	const int Units=Retail.ReceivePurchased(Row,CaseLeft[Row]);
	if (!Units)
	{
		Say(TEXT("Bin full. Pick and shelve stock to make room; the rest stays in the case."));
		return;
	}
	CaseLeft[Row]-=Units;
	if (!CaseLeft[Row])
	{
		GroceryReceived|=1<<Row; ParkedCases&=~(1<<Row);
		ClearGroceryBox(Row);
	}
	else
	{
		ParkedCases|=1<<Row;
		ParkGroceryBox(Row);
		GroceryLabels[Row]->SetText(FText::FromString(CaseLabel(Row,CaseLeft[Row],CaseSize)));
	}
	HeldGrocery=INDEX_NONE; Hand=EHand::Empty; UpdateStockDisplay();
	Say(FString::Printf(TEXT("Received %d %s. %s"),Units,StockProduct(Row).Name,CaseLeft[Row] ?
		*FString::Printf(TEXT("%d still in the case on the lower rack."),CaseLeft[Row]) : TEXT("Case empty; invoice line complete.")));
}

bool FS47MidnightStation::FState::UseGroceries()
{
	if (Hand==EHand::GroceryCrate)
	{
		const int32 Bin=BinInReach();
		if (Bin==INDEX_NONE) return false;
		if (Bin!=HeldGrocery) { Say(FString::Printf(TEXT("This pack belongs in the %s bin."),StockProduct(HeldGrocery).Name)); return true; }
		ReceiveGroceryCase(Bin);
		return true;
	}
	const int32 Row=GroceryInReach();
	if (Row==INDEX_NONE) return false;
	if (ParkedCases & (1<<Row)) { ReceiveGroceryCase(Row); return true; }
	if (Retail.Backstock(Row)>=FS47MidnightRetail::BinCapacity && !LooseBoxes.Contains(GroceryBoxes[Row]))
	{
		Say(FString::Printf(TEXT("%s bin full. Stock the shop shelf first. Your paid pack stays here."),StockProduct(Row).Name));
		return true;
	}
	if (!LiftBox(GroceryBoxes[Row].Get(),EHand::GroceryCrate,{56,-16,-15},{-18,180,0})) return false;
	HeldGrocery=Row;
	Say(FString::Printf(TEXT("%s case: %d units. Carry it to its marked backroom bin."),StockProduct(Row).Name,CaseLeft[Row]));
	return true;
}

void FS47MidnightStation::FState::AdvanceShiftEvents(double Dt)
{
	if(ReliefCalled && (ReliefWorker.Root.IsValid() || ReliefWorker.Static.IsValid()))
	{
		if(!ReliefDecided) ReliefWorker.Draw(M->Player,false);
		else
		{
			Move(ReliefWorker,ReliefExit,1.55,Dt);
			if(ReliefExit.IsEmpty() && bReliefCopyStays)
			{
				// G-07: it stops just inside the shutter, facing into the dark workshop, and waits.
				if(!bReliefCopyInBay)
				{
					bReliefCopyInBay=true; ReliefWorker.Yaw=180.; ReliefWorker.Draw(M->Player,false);
					UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: relief copy stands in the service bay at %.2f,%.2f"),ReliefWorker.At.X,ReliefWorker.At.Y);
				}
			}
			else if(ReliefExit.IsEmpty()) ReliefWorker.Remove();
		}
	}
	if(!SupplyPickup.IsValid()) return;
	// Use the service lane north of the workshop, clear of the fuel island.
	const FVector2D Lane[]={{8001.5,2092.20},{7973.0,2092.20},{7962.55,2092.20},{7962.55,2080.25}};
	constexpr double Speed=3.2, ServiceSeconds=18.;
	double Length=0.;
	for(int32 I=1;I<UE_ARRAY_COUNT(Lane);++I) Length+=FVector2D::Distance(Lane[I-1],Lane[I]);
	const double Arrive=Length/Speed, Depart=Arrive+ServiceSeconds;
	double NextAge=TruckAge+Dt;
	const bool ReceivingOpen=(Backrooms.DoorBits()&(1<<4))!=0;
	if(GroceryCost && !GroceryUnloaded && NextAge>=Arrive && TruckAge<=Depart && !ReceivingOpen)
	{
		NextAge=FMath::Max(TruckAge,Arrive);
		if(!GroceryGateHint) { GroceryGateHint=true; Bell(); Say(TEXT("Supply truck at the west annex. Open the receiving door for your grocery order.")); }
	}
	const bool Leaving=NextAge>Depart;
	double Left=FMath::Clamp(Leaving?Length-(NextAge-Depart)*Speed:NextAge*Speed,0.,Length);
	FVector2D TruckAt=Lane[0], Direction(1.,0.);
	for(int32 I=1;I<UE_ARRAY_COUNT(Lane);++I)
	{
		const FVector2D Segment=Lane[I]-Lane[I-1];
		Direction=Segment.GetSafeNormal();
		TruckAt=Lane[I-1]+Direction*FMath::Min(Left,Segment.Size());
		if(Left<=Segment.Size() || I==UE_ARRAY_COUNT(Lane)-1)
		{
			// Back out of the receiving pocket, then drive forward along the forecourt.
			if(Leaving && I<UE_ARRAY_COUNT(Lane)-1) Direction*=-1.;
			break;
		}
		Left-=Segment.Size();
	}
	auto InWay=[&](const FVector2D& At){
		const FVector2D Delta=At-TruckAt;
		return FMath::Abs(FVector2D::DotProduct(Delta,Direction))<2.71 &&
			FMath::Abs(FVector2D::DotProduct(Delta,FVector2D(-Direction.Y,Direction.X)))<1.20;
	};
	if(InWay(XZ(M->Player->Pos)) || (Crew.Active && RemotePresent && InWay(Partner.At))) return;
	if(TruckAge<=Depart && NextAge>Depart) DeliveryBlock(false);
	if(TruckAge<Arrive && NextAge>=Arrive) DeliveryBlock(true);
	TruckAge=NextAge;
	auto* Truck=SupplyPickup.Get();
	const FVector Size=Truck->GetStaticMesh()->GetBoundingBox().GetSize();
	const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(Direction.Y,Direction.X))+(Size.X>Size.Y?0.:-90.);
	Truck->SetWorldRotation(FRotator(0,Yaw,0));
	const FBox LocalBox=Truck->GetStaticMesh()->GetBoundingBox().TransformBy(FTransform(Truck->GetComponentQuat(),FVector::ZeroVector,Truck->GetComponentScale()));
	Truck->SetWorldLocation(S47Three::ToUE(TruckAt.X,M->Player->GroundAt(TruckAt.X,TruckAt.Y,5.3),TruckAt.Y)
		-FVector(LocalBox.GetCenter().X,LocalBox.GetCenter().Y,LocalBox.Min.Z));
	if(DeliveryDue && !Unloaded && TruckAge>=Arrive)
	{
		const FVector Base(DeliverySlip.Aim.X,M->Player->GroundAt(DeliverySlip.Aim.X,DeliverySlip.Aim.Z,5.3),DeliverySlip.Aim.Z);
		SupplyCrate=Prop(TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_Crate01"),Base,{55,41,52});
		SupplyPaper=Prop(TEXT("/Game/RecordsRoom/SM_Rec_Papers"),Base+FVector(0,.52,0),{20,27,1.5});
		Unloaded=true;
		DeliveryBlock(TruckAge<=Depart);
		Bell(); Say(TEXT("The supply pickup drops a crate beside west receiving. The prepaid delivery slip is clipped to the lid."));
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche delivery: pickup parked, crate %d and prepaid slip %d at west receiving"),SupplyCrate.IsValid(),SupplyPaper.IsValid());
	}
	if (GroceryCost && !GroceryUnloaded && TruckAge>=Arrive && TruckAge<=Depart && ReceivingOpen)
	{
		for(int32 Row=0;Row<UE_ARRAY_COUNT(GroceryDrops);++Row)
		{
			if (!GroceryBoxes[Row].IsValid()) continue;
			const FVector Target=Aim(GroceryDrops[Row])-FVector(0,GroceryGrip,0);
			GroceryBoxes[Row]->SetWorldLocation(GroceryBoxes[Row]->GetComponentLocation()+S47Three::ToUE(Target)-GroceryBases[Row]);
			GroceryBoxes[Row]->SetVisibility(true,true);
		}
		GroceryUnloaded=true; Bell(); Say(TEXT("Three paid grocery cases beside the west receiving ramp. Match each label to its backroom bin."));
	}
	if(TruckAge>=Depart+Arrive)
	{
		Truck->DestroyComponent();
		SupplyPickup.Reset();
		if (GroceryCost && !GroceryUnloaded) StartSupplyTruck();
	}
}

void FS47MidnightStation::FState::MountPlate()
{
	if (!Car.IsValid()) return;
	const FVector Center = Aim(PlateMark());
	PlatePanel = Prop(TEXT("/Engine/BasicShapes/Cube"), {Center.X,Center.Y-.078,Center.Z}, {32,1.2,15.6}, TEXT("/Game/Free/Town/gas_station/Materials/M_Brass"));
	if (!PlatePanel.IsValid()) return;
	PlatePanel->AttachToComponent(Car.Get(), FAttachmentTransformRules::KeepWorldTransform);
	PlateType = Component<UTextRenderComponent>(M->Web);
	PlateType->SetText(FText::FromString(VehiclePlate));
	PlateType->SetWorldSize(6.2f);
	PlateType->SetTextRenderColor(FColor(26,22,18));
	PlateType->SetHorizontalAlignment(EHTA_Center);
	PlateType->SetVerticalAlignment(EVRTA_TextCenter);
	PlateType->SetCastShadow(false);
	PlateType->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlateType->SetWorldLocationAndRotation(S47Three::ToUE(Center.X,Center.Y,Center.Z-.009), FRotator(0,-90,0));
	PlateType->AttachToComponent(Car.Get(), FAttachmentTransformRules::KeepWorldTransform);
}

void FS47MidnightStation::FState::DrivePump(double Dt)
{
	StepHorn(Dt); // CALICHE-SOUNDS-20261208
	if(Pump==EPump::Filling)
	{
		Fuel=FMath::Min(double(Gallons),Fuel+Dt*1.8);
		if(Fuel>=Gallons) { Pump=EPump::Paid; NozzleClick(); Say(TEXT("The nozzle clicked off. Return it and tear off the driver's ticket.")); }
		return;
	}
	if(Pump!=EPump::Arriving && Pump!=EPump::Leaving) return;
	const double Target=Pump==EPump::Arriving?ParkZ:ExitZ;
	const double Next=FMath::Min(Target,CarZ+3.35*Dt);
	const FVector2D P=XZ(M->Player->Pos);
	if(FMath::Abs(P.X-CarX())<1.26 && P.Y>=CarZ-2.8 && P.Y<Next+2.9) return;
	if(Traffic && Traffic->InLane(CarX(),CarZ-2.8,Next+2.9)) return; // S4 TRAFFIC (review 8 Dec): a customer's car crossing the lane
	// CALICHE-SOUNDS-20261208: each axle over the driveway hose rings the bell; the car's sound goes with it
	const int32 AxlesBefore=AxlesOverHose(CarZ,ParkZ);
	CarZ=Next;
	if(Car.IsValid()) Car->SetWorldLocation(S47Three::ToUE(CarX(),M->Player->GroundAt(CarX(),CarZ,4.7),CarZ));
	if(Pump==EPump::Arriving && FS47MidnightStation::SoundsOn()) for(int32 K=AxlesBefore;K<AxlesOverHose(CarZ,ParkZ);++K) HoseBell();
	MoveCarSound();
	if(CarZ<Target) return;
	if(Pump==EPump::Arriving)
	{
		Pump=EPump::Parked; CarBlock(true); MountPlate();
		if(!(HoseRung && FS47MidnightStation::SoundsOn())) Bell();
		Say(FString::Printf(TEXT("The driver rolls down the window. Pump %d, %d gallons of regular."),Number,Gallons));
	}
	else
	{
		Pump=EPump::Gone; RemovePlate();
		if(M->Audio) M->Audio->Stop(CarDriveKey,1.4f); // PLAY-1208: the drive fades down the road, not the whole sample from the pump
		if(Car.IsValid()) Car->DestroyComponent();
	}
}

FString FS47MidnightStation::FState::BracePrompt() const
{
	if(!Threats) return {};
	switch(Brace)
	{
	case EBrace::Loose:
		if(Faces(SlatMark())) return Hand==EHand::Empty ? TEXT("Pick up fallen packing slat") : TEXT("Free a hand to lift the packing slat");
		break;
	case EBrace::Carried:
		if(AtBraceSocket()) return DoorwayOccupied() ? TEXT("Wait for the doorway to clear") : TEXT("Hold use to fit the packing slat");
		break;
	case EBrace::Fitting:
		if(AtBraceSocket()) return FString::Printf(TEXT("Fitting brace   %d%%"),FMath::RoundToInt32(100.*FitTime/2.4));
		break;
	case EBrace::Fastened:
		if(AtBraceSocket()) return TEXT("Lift temporary brace and open exit");
		break;
	case EBrace::None: case EBrace::Spent:
	default: break;
	}
	return {};
}

bool FS47MidnightStation::FState::UseBrace()
{
	if(BracePrompt().IsEmpty()) return false;
	if(Brace==EBrace::Loose && Hand==EHand::Empty)
	{
		if(auto* Camera=M->Player->FindComponentByClass<UCameraComponent>(); Camera && SpareSlat.IsValid())
		{
			Carry(EHand::BraceSlat); Brace=EBrace::Carried;
			SpareSlat->AttachToComponent(Camera,FAttachmentTransformRules::KeepWorldTransform);
			SpareSlat->SetRelativeLocationAndRotation(FVector(58,28,-27),FRotator(8,38,4)); SpareSlat->SetCastShadow(false);
			Say(TEXT("Packing slat in hand. Hold use at the damaged bracket to brace the opening."));
		}
	}
	else if(Brace==EBrace::Carried && !DoorwayOccupied())
	{
		Brace=EBrace::Fitting; FitTime=0.; FitStart=XZ(M->Player->Pos);
	}
	else if(Brace==EBrace::Fastened)
	{
		BraceDoorOpen(true); DropSlat(BraceDoor); Say(TEXT("The slat is loose on the floor. The exit is clear."));
	}
	return true;
}

void FS47MidnightStation::FState::StepBrace(double Dt)
{
	if(Brace!=EBrace::Fitting) return;
	const auto* PC=M->Web->GetWorld()->GetFirstPlayerController();
	const bool Held=PC && (S47Keys::Down(PC,TEXT("use")) || PC->IsInputKeyDown(EKeys::LeftMouseButton));
	if(!Held || !AtBraceSocket() || FVector2D::Distance(FitStart,XZ(M->Player->Pos))>.18 || DoorwayOccupied())
	{
		Brace=EBrace::Carried; FitTime=0.; Say(TEXT("Fitting stopped. The slat is still in your hand.")); return;
	}
	if((FitTime+=Dt)<2.4) return;
	Brace=EBrace::Fastened; Hand=EHand::Empty; ++FittedBraces; BraceBlows=0;
	SpareSlat->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	SpareSlat->SetWorldLocationAndRotation(S47Three::ToUE(Marks[BraceDoor==0 ? 6 : 7].Aim),FRotator(0,0,8)); SpareSlat->SetCastShadow(true);
	BraceDoorOpen(false);
	Say(TEXT("The packing slat holds the door shut. You can lift it again to get out."));
}

void FS47MidnightStation::FState::ApplyClerkCondition(int32 Local)
{
	const auto Condition=Crew.Clerk[Local].Condition;
	auto* P=M->Player.Get();
	if(Crew.Active && Condition!=ES47ClerkCondition::Working)
	{
		if(!NormalMoveScale) NormalMoveScale=P->MoveScale;
		P->MoveScale=Condition==ES47ClerkCondition::Down && Crew.Helping!=Local ? .20 : 0.;
		P->SetCrouch(true);
	}
	else if(NormalMoveScale)
	{
		P->MoveScale=NormalMoveScale.GetValue(); NormalMoveScale.Reset(); P->SetCrouch(false);
	}
	Partner.Prone=Crew.Active && Crew.Clerk[1-Local].Condition!=ES47ClerkCondition::Working;
}

void FS47MidnightStation::FState::StepSharedRescue(double Dt)
{
	const int32 Down=Crew.Downed();
	bool Assisting=false;
	if(Down!=INDEX_NONE)
	{
		const int32 Who=1-Down;
		const auto* PC=M->Web->GetWorld()->GetFirstPlayerController();
		const bool Held=Who ? RemoteUse : !M->UI->Modal() && PC && S47Keys::Down(PC,TEXT("use"));
		Assisting=Held && InHelpingReach(Who);
		if(Assisting && Crew.Helping==INDEX_NONE) AssistFrom=CrewPosition(Who);
		if(Assisting && FVector2D::Distance(AssistFrom,CrewPosition(Who))>.18) Assisting=false;
	}
	Crew.Step(Dt,Assisting);
	// G-06: the team hunt's own recovery stops at tonight's limit too (100 with the switch off or after the dressing).
	Crew.Clerk[0].Health=FMath::Min(Crew.Clerk[0].Health,HealthCap);
	ClerkHealth=Crew.Clerk[0].Health; LowestHealth=FMath::Min(LowestHealth,ClerkHealth); ApplyClerkCondition(0);
	if(Crew.BothUnable())
	{
		Crew.Close(TEXT("no clerk standing")); Caught=true; Threats=0; ApplyClerkCondition(0); Alien.Remove();
		TakeFxPlay(S47MidnightTakeFx::EKind::Taken,XZ(M->Player->Pos),0); // TAKE-FX
	}
}

bool FS47MidnightStation::FState::SeesClerk(int32 Which,const FVector& From) const
{
	if(Crew.Active && Crew.Clerk[Which].Condition!=ES47ClerkCondition::Working) return false;
	if(Which ? (!RemotePresent || FPlatformTime::Seconds()-RemoteUpdate>.7) : InVent) return false;
	if(!Which && StaffRoom.InLocker()) return false; // STAFF ROOM: shut in the end locker
	const auto To=CrewPosition(Which)-Alien.At;
	const double Radians=FMath::DegreesToRadians(Alien.Yaw);
	const bool Facing=FVector2D::DotProduct(To.GetSafeNormal(),{FMath::Cos(Radians),FMath::Sin(Radians)})>-.2;
	const bool Low=Which ? RemoteEye<1.31 : M->Player->CrouchK>.5;
	FHitResult Hit;
	// s47.caliche.HideRooms: a shut back door hides the clerk. The modelled door leaves carry no collision and the cube leaf under
	// them is hidden in game, which VisibleHit skips, so without this the hunter saw through a shut washroom door (d318 hide routes).
	// Only with the round on: at 0 the sight stays exactly as it was.
	// every mode, not only hide rooms: with the modelled doors (s47.look.GasModels x .Doors) the traceable cube leaf is hidden in game
	// and the modelled leaf has no collision, so a shut back door stopped blocking sight; the geometric test restores what the cubes did
	if(Backrooms.ShutDoorBetween(Alien.At,CrewPosition(Which))) return false;
	return To.Size()<(Low?9.:16.) && (Facing || To.Size()<2.8) && !VisibleHit(From,CrewEye(Which),Hit,true);
}

bool FS47MidnightStation::FState::CheckDoors(double Dt)
{
	DoorRest=FMath::Max(0.,DoorRest-Dt);
	if(DoorUnderPressure==INDEX_NONE && DoorRest<=0)
	{
		for(int32 Door=0;Door<2;++Door)
		{
			if(!Shut(Door)) continue;
			const FVector2D Outside=Door==0?DoorOutside:BayOutside;
			if(FVector2D::Distance(Alien.At,Outside)>1.45) continue;
			DoorUnderPressure=Door; Knocks=0; NextKnock=0;
			break;
		}
	}
	if(DoorUnderPressure==INDEX_NONE) return false;
	const bool FrontDoor=DoorUnderPressure==0;
	if(Shut(DoorUnderPressure))
	{
		Alien.Yaw=180.; Alien.Draw(M->Player,false);
		if((NextKnock-=Dt)>0) return true;
		++Knocks; NextKnock=1.85;
		UE_LOG(LogS47MidnightStation, Display, TEXT("Caliche shift: %s struck at %s (%d); %d admitted"), FrontDoor?TEXT("bar"):TEXT("rail"), FrontDoor?TEXT("shop door"):TEXT("service bay"),Knocks,Threats);
		const FVector At=Aim(Marks[FrontDoor?6:7]);
		if(M->Audio) M->Audio->Play(TEXT("door_metal"),.62f,S47Three::ToUE(At),float(.61+.08*Knocks));
		if(HitBrace()) return true;
		if(Knocks==1) Say(FrontDoor?TEXT("Two blows against the front door. The bar lifts, then catches."):TEXT("A blow outside the bay. The shutter bows against its rails."));
		if(Knocks==2 && Threats>=2 && BrokenDoor==INDEX_NONE)
			Say(FrontDoor?TEXT("The front brackets are tearing loose. Get away from the glass."):TEXT("A shutter rail twists. Get behind the parts cabinets."));
		if(Knocks<3) return true;
		if(Threats>=2 && BrokenDoor==INDEX_NONE)
		{
			BrokenDoor=DoorUnderPressure;
			DropSlat(BrokenDoor);
			if(FrontDoor)
			{
				Front(true);
				if(auto* C=Bar.Get())
				{
					C->SetWorldLocationAndRotation(S47Three::ToUE(7983.47,ShopFloor+.05,2067.2),FRotator(0,25,0));
					C->SetVisibility(true);
				}
			}
			else S47GasBayDoor::SetOpen(true,false);
			Say(FrontDoor?TEXT("The bar hits the step. The front door swings open. A packing slat lies inside."):TEXT("The shutter lifts clear of its bent rail. A packing slat is loose inside."));
			Search=FrontDoor?AtTill:BayInside;
			AtDoor=FrontDoor?1:3;
		}
		else
		{
			Say(FrontDoor?TEXT("The front bar holds. Footsteps head along the wall."):TEXT("The shutter holds. Footsteps move round the corner."));
			Search=FrontDoor?BayOutside:DoorOutside;
			AtDoor=FrontDoor?4:0;
		}
	}
	DoorUnderPressure=INDEX_NONE; DoorRest=6.; Repath=0; HuntPath.Reset();
	return false;
}

// The way to Goal is shut: take the nearest shut back door whose stand on this side can be reached, and put it first.
// Only from inside the building, and never the receiving door: the front bar and the bay shutter stay the only ways in
// (the brace keeps its worth), the building is not left open to the yard after the hunt, and an opened receiving door
// would let a waiting supply truck unload (review 8 Dec).
// 1: a door is now first in the queue; 0: looked and found none, or outside the building; -1: resting.
int32 FS47MidnightStation::FState::OpenTheWay(const FVector2D& Goal)
{
	if(HideWayRest>0.) return -1;
	// Outside, a room it queued inside is out of reach by the back: it is dropped and the patrol (and the front door) takes over.
	if(!InsideBuilding(Alien.At)) return 0;
	HideWayRest=FS47MidnightHide::WayRest;
	TArray<int32> Shut;
	for(int32 Door=0;Door<FS47MidnightBackrooms::DoorCount;++Door)
		if(Door!=4 && !Backrooms.IsOpen(Door) && Door!=HideWayDoor) Shut.Add(Door);
	Shut.Sort([&Goal](int32 A,int32 B){
		return FVector2D::DistSquared(FS47MidnightBackrooms::DoorCentre(A),Goal)<FVector2D::DistSquared(FS47MidnightBackrooms::DoorCentre(B),Goal);
	});
	for(int32 I=0;I<FMath::Min(3,Shut.Num());++I)
	{
		const int32 Door=Shut[I];
		FVector2D Out, In;
		FS47MidnightBackrooms::HunterStands(Door,Out,In);
		for(const bool bOut:{true,false})
		{
			const FVector2D Stand=bOut ? Out : In;
			TArray<FVector2D> Route=FVector2D::Distance(Alien.At,Stand)<.40 ? TArray<FVector2D>{Stand} : Path(Alien.At,Stand);
			if(Route.IsEmpty()) continue;
			// A room already queued for a later check moves to the front (the trail leads into it).
			HideQueue.Remove(Door); HideQueue.Insert(Door,0); HideWayDoor=Door; HidePhase=EHide::Walk; HideFromOut=bOut; HideKnocks=0; HideClock=0.;
			HuntPath=MoveTemp(Route);
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide way through %s from the %s side"),*FS47MidnightBackrooms::DoorName(Door),bOut?TEXT("near"):TEXT("far"));
			return 1;
		}
	}
	return 0;
}

// Once a session: can the hunter reach each door's stands with every back door open (the walk blocks of town.json and the shell)?
void FS47MidnightStation::FState::LogHideReach()
{
	if(HideReachLogged) return;
	HideReachLogged=true;
	TArray<FS47Rect> Open=Blocks();
	Open.RemoveAll([](const FS47Rect& R){ return R.Id.StartsWith(TEXT("midnight:backrooms:door")); });
	for(int32 Door=0;Door<FS47MidnightBackrooms::DoorCount;++Door)
	{
		FVector2D Out, In;
		FS47MidnightBackrooms::HunterStands(Door,Out,In);
		const auto Reach=[&](const FVector2D& From,const FVector2D& To){
			return !FS47ThreatNavigation::FindPath(From,To,HuntSeeds(),Open,.14,[](const FVector2D&,const FVector2D&){return true;}).IsEmpty();
		};
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide reach %s: till to near side %d, near to far side %d"),
			*FS47MidnightBackrooms::DoorName(Door),Reach(AtTill,Out),Reach(Out,In));
	}
}

bool FS47MidnightStation::FState::StepHideRooms(double Dt)
{
	HideNow+=Dt; HideWayRest=FMath::Max(0.,HideWayRest-Dt);
	if(HideQueue.IsEmpty()) return false;
	const int32 Door=HideQueue[0];
	FVector2D Out, In;
	FS47MidnightBackrooms::HunterStands(Door,Out,In);
	const FVector2D Stand=HideFromOut ? Out : In, Far=HideFromOut ? In : Out, Centre=FS47MidnightBackrooms::DoorCentre(Door);
	const FVector2D Clerk=XZ(M->Player->Pos);
	const bool Room=FS47MidnightHide::IsHideRoom(Door);
	const bool Inside=Room && FS47MidnightBackrooms::HideRoomAt(Clerk)==Door;
	const bool Quiet=M->Player->CrouchK>.5 && ClerkPace<FS47MidnightHide::StillPace;
	const FString Name=FS47MidnightBackrooms::DoorName(Door);
	const auto Face=[this,&Centre]()
	{
		const FVector2D To=Centre-Alien.At;
		Alien.Yaw=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X)); Alien.Draw(M->Player,false);
	};
	const auto Found=[&](const TCHAR* How)
	{
		HasLast=true; LastSeen=Clerk; Lost=0.; ++HideFound;
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide found in %s (%s)"),*Name,How);
		TakeFxPlay(S47MidnightTakeFx::EKind::Grab,Clerk,0,Door); // TAKE-FX: found, the light comes through the door behind it
	};
	switch(HidePhase)
	{
	case EHide::Walk:
	{
		// A clerk on the trail comes first: a room check waits until the trail is cold, and a door in the way waits while the
		// clerk is in plain sight (review 8 Dec).
		if(HasLast && (Door!=HideWayDoor || HideNow-LastSightAt<.5)) return false;
		if(FVector2D::Distance(Alien.At,Stand)>.40) return false;
		HuntPath.Reset(); Repath=0.;
		const bool LookIn=Room && HideFromOut;
		if(Backrooms.IsOpen(Door))
		{
			if(LookIn) { HidePhase=EHide::Look; return false; }
			EndHide(); return false;
		}
		Face();
		HideSeenGoIn=Inside && HideNow-LastSightAt<FS47MidnightHide::SeenMemory && FVector2D::Distance(LastSightPos,Centre)<FS47MidnightHide::SeenNear;
		++HideChecks[Door];
		const double Chance=LookIn ? FS47MidnightHide::TryChance(Inside,Quiet,HideSeenGoIn) : 1.;
		const bool Try=HideRoll(false)<Chance;
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide door %s inside=%d quiet=%d seen=%d chance=%.2f try=%d latched=%d"),
			*Name,Inside,Quiet,HideSeenGoIn,Chance,Try,Backrooms.Latched(Door,Clerk));
		if(!Try)
		{
			if(Inside) { Say(TEXT("Footsteps stop outside the door. A long breath. Then they move on.")); TakeFxPlay(S47MidnightTakeFx::EKind::Near,Clerk,0,Door); } // TAKE-FX: near
			HidePhase=EHide::Listen; HideClock=FS47MidnightHide::ListenSeconds; return true;
		}
		if(Backrooms.Latched(Door,Clerk)) { HidePhase=EHide::Knock; HideKnocks=0; HideClock=0.; return true; }
		if(!Backrooms.SetDoor(Door,true,Clerk,TOptional<FVector2D>()))
		{
			// Someone stands in its swing: the clerk is right behind it.
			if(FVector2D::Distance(Clerk,Centre)<1.6) Found(TEXT("held the door"));
			EndHide(); return false;
		}
		++HideOpened; HideDoorOpenSound(Door);
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide opened %s"),*Name);
		if(Inside) Say(TEXT("The handle turns. The door opens."));
		if(LookIn) HidePhase=EHide::Look; else EndHide();
		return false;
	}
	case EHide::Look:
		// It walks in to the far stand. A clerk in the room is found there, or as soon as it has sight.
		if(!Inside) { if(FVector2D::Distance(Alien.At,Far)<=.40 || !Backrooms.IsOpen(Door)) EndHide(); return false; }
		if(FVector2D::Distance(Alien.At,Far)>.40 && !HasLast) return false;
		Found(HasLast ? TEXT("seen from the doorway") : TEXT("walked in"));
		Say(TEXT("It steps into the room and turns to you."));
		EndHide(); return false;
	case EHide::Listen:
		Face();
		if((HideClock-=Dt)>0.) return true;
		EndHide(); return false;
	case EHide::Knock:
	{
		Face();
		if(!Backrooms.Latched(Door,Clerk))
		{
			// The clerk lifted the latch with it at the door: it does not walk away, it comes in (review 8 Dec).
			const bool Opened=Backrooms.IsOpen(Door) || Backrooms.SetDoor(Door,true,Clerk,TOptional<FVector2D>());
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide latch lifted at %s after %d knocks, open %d"),*Name,HideKnocks,Opened);
			if(Opened) { HideDoorOpenSound(Door); HidePhase=EHide::Look; return false; }
			EndHide(); return false;
		}
		if((HideClock-=Dt)>0.) return true;
		++HideKnocks; ++HideKnocksHeard; HideClock=FS47MidnightHide::KnockGap;
		HideKnockSound(Door,HideKnocks);
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide knock %d at %s quiet=%d"),HideKnocks,*Name,Quiet);
		if(HideKnocks==1) Say(TEXT("Knuckles on the washroom door. The latch rattles in its keeper."));
		else if(HideKnocks==FS47MidnightHide::KnocksBeforeBreak) Say(TEXT("A weight leans on the door. The latch screws creak."));
		if(HideRoll(true)<FS47MidnightHide::BreakChance(HideKnocks,Inside,Quiet,HideSeenGoIn))
		{
			++HideBroken;
			const bool Opened=Backrooms.BreakLatch(Door,Clerk);
			if(Opened) HideDoorOpenSound(Door);
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide latch broke at %s on knock %d, opened %d"),*Name,HideKnocks,Opened);
			Say(Opened ? TEXT("The latch tears out of the frame. The door bangs open.") : TEXT("The latch tears out of the frame. The door shudders against you."));
			if(Inside) Found(TEXT("forced the latch"));
			TrackerRecovery=FMath::Max(TrackerRecovery,FS47MidnightHide::BreakStun);
			EndHide(); return true;
		}
		if(FS47MidnightHide::GivesUp(HideKnocks))
		{
			++HideHeld;
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide latch held at %s after %d knocks"),*Name,HideKnocks);
			Say(TEXT("The knocking stops. Footsteps move away from the door."));
			if(Inside) TakeFxPlay(S47MidnightTakeFx::EKind::Near,Clerk,0,Door); // TAKE-FX: the latch held
			EndHide(); return false;
		}
		return true;
	}
	}
	return false;
}

// ONE-STATION-20261208 (FS47MidnightStation::Dress): exactly what Dress built, taken down; the rest of TearDown is the night's
void FS47MidnightStation::FState::UndressOnly()
{
	if(!bDressOnly) return;
	if(IsValid(M) && M->Web)
	{
		SetPartsCabinets(false);
		M->Web->CollidersMutable(TEXT("road")).RemoveAll([](const FS47Rect& B){return B.Id==TEXT("midnight:shop-air-intake");});
		ClearYardBin();
	}
	for(auto C:Duct) if(C.IsValid()) C->DestroyComponent();
	Duct.Reset();
	for(auto Part:TillFixtures) if(Part.IsValid()) Part->DestroyComponent();
	for(auto Part:ReaderParts) if(Part.IsValid()) Part->DestroyComponent();
	for(auto Part:StockFixtures) if(Part.IsValid()) Part->DestroyComponent();
	TillFixtures.Reset(); ReaderParts.Reset(); StockFixtures.Reset();
	for(auto& Row:ReserveUnits) for(auto Unit:Row) if(Unit.IsValid()) Unit->DestroyComponent();
	for(auto& Row:ShelfUnits) for(auto Unit:Row) if(Unit.IsValid()) Unit->DestroyComponent();
	for(auto C:{ReaderBase,Terminal,BreakerBox,Sidearm,SidearmTray,SidearmTrayLift,ShopLiner}) if(C.IsValid()) C->DestroyComponent();
	if(Stain.IsValid()) Stain->DestroyComponent();
	for(auto Part:BoardParts) if(Part.IsValid()) Part->DestroyComponent();
	BoardParts.Reset();
	for(auto Part:WheelParts) if(Part.IsValid()) Part->DestroyComponent();
	WheelParts.Reset();
	if(WheelDisplay.IsValid()) { WheelDisplay->SetSlateWidget(nullptr); WheelDisplay->DestroyComponent(); }
	WheelArtwork.Reset();
	for(auto& Token:TokensInShop) { if(Token.IsValid()) Token->DestroyComponent(); Token.Reset(); }
	for(const auto& Part:MopParts) if(Part.IsValid()) Part->DestroyComponent();
	MopParts.Reset();
	if(Mop.IsValid()) Mop->DestroyComponent();
	S47CalicheLift::SetGoodsCovered(false); // (the baked goods back where nothing draws the shelves)
	bDressOnly=false;
}

void FS47MidnightStation::FState::TearDown()
{
	if(!On) return;
	Turn.Clear(); // S1 TrueForm
	Glimpse.Clear(); // S6 Glimpses
	Odd.Clear(); // S3 Odd
	TakeFx.Stop(); // TAKE-FX: before the rooms, so their lamps, glass and heads are given back while they stand
	TakeFreeze(false);
	StaffRoom.Stop(); // STAFF ROOM
	Backrooms.Stop();
	S47MidnightIsland::Stop(M); // PLAY-1208
	if(InVent) SetVent(false);
	if(IsValid(M) && M->Web) M->Web->CollidersMutable(TEXT("road")).RemoveAll([](const FS47Rect& B){return B.Id==TEXT("midnight:shop-air-intake") || B.Id==TEXT("midnight:morning-ride");});
	for(auto C:Duct) if(C.IsValid()) C->DestroyComponent();
	Duct.Reset();
	if(NormalMoveScale && IsValid(M) && M->Player) { M->Player->MoveScale=NormalMoveScale.GetValue(); M->Player->SetCrouch(false); NormalMoveScale.Reset(); }
	ClearBrace(); ClearHide(true);
	Leaper.Remove();
	ClearYardBin(); ClearExtraClerk(); TallClerk.Remove(); DoubleRoute.Reset();
	Partner.Remove();
	if(IsValid(M) && M->Web) M->Web->CollidersMutable(TEXT("road")).RemoveAll([](const FS47Rect& R){return R.Id==TEXT("midnight:partner");});
	ClearAisleVisitor(); ClearCarry(); Patron.Remove(); Alien.Remove(); ReliefWorker.Remove(); RemoveTag(); ClearPacket();
	RestlessFloor.Remove(); // S5 Restless
	ClearCopyWatchers();
	if(Traffic) Traffic->Stop(); // S4 TRAFFIC
	TrafficDoor.Reset(); // D320: no held driver carries over
	for(auto Part:BoardParts) if(Part.IsValid()) Part->DestroyComponent();
	BoardParts.Reset();
	for(auto Token:TokensInShop) if(Token.IsValid()) Token->DestroyComponent();
	for(auto Part:WheelParts) if(Part.IsValid()) Part->DestroyComponent();
	if (WheelDisplay.IsValid()) { WheelDisplay->SetSlateWidget(nullptr); WheelDisplay->DestroyComponent(); }
	WheelArtwork.Reset();
	for(auto Pad:SensorPads) if(Pad.IsValid()) Pad->DestroyComponent();
	ClearGroceryBoxes();
	LooseBoxes.Reset();
	for(auto Part:{SupplyPickup,SupplyCrate,SupplyPaper,UniformBadge,PortableSensor}) if(Part.IsValid()) Part->DestroyComponent();
	for(const auto& Clue:UvClues) if(Clue.Mesh.IsValid()) Clue.Mesh->DestroyComponent();
	UvClues.Reset();
	ClearPatronUvMarks();
	PatronUvCopy=false;
	if(DeskRadioMesh.IsValid()) DeskRadioMesh->DestroyComponent();
	DeskRadioMesh.Reset();
	if(DeskRadioReceiver)
	{
		if(IsValid(M) && M->Radio) { DeskRadioReceiver->Reset(); M->Radio->Receivers.Remove(DeskRadioReceiver); }
		DeskRadioReceiver.Reset();
	}
	ShopUpgradesMask=0;
	if(BadgeNumber.IsValid()) BadgeNumber->DestroyComponent();
	SetCircuit(true,false);
	WashroomRolls.Stop();
	Focus.Stop();
	StoreLook.Stop(M);
	for (auto Part:TillFixtures) if (Part.IsValid()) Part->DestroyComponent();
	if(BreakerBox.IsValid()) BreakerBox->DestroyComponent();
	if(CountySupplyMesh.IsValid()) CountySupplyMesh->DestroyComponent();
	MorningDriver.Remove();
	if(MorningCar.IsValid()) MorningCar->DestroyComponent();
	if(MorningBadge.IsValid()) MorningBadge->DestroyComponent();
	if(MorningBadgeText.IsValid()) MorningBadgeText->DestroyComponent();
	if(ReaderBase.IsValid()) ReaderBase->DestroyComponent();
	for(auto Part:ReaderParts) if(Part.IsValid()) Part->DestroyComponent();
	if(Terminal.IsValid()) Terminal->DestroyComponent();
	ClearBasket();
	RemoveDebris();
	RemoveCheckoutStains();
	Gore.End(); // S2 GORE
	BinPile.End(); // BINPILE
	DeathAnim.End(); // DEATHANIM
	MopSwap.End(); if (MopModel.IsValid()) MopModel->DestroyComponent(); MopModel.Reset(); MopModelTint.Reset(); // MODELS5
	for (const auto& Part:MopParts) if (Part.IsValid()) Part->DestroyComponent();
	MopDirt.Reset(); bMopTinted=false; // PLAY-1208
	if (Mop.IsValid()) Mop->DestroyComponent();
	if(HeldWasteSack.IsValid()) HeldWasteSack->DestroyComponent();
	for(auto Part:{BagKnot,ShopBag,ShopLiner}) if(Part.IsValid()) Part->DestroyComponent();
	RemovePlate();
	if (FleetBox.IsValid()) FleetBox->DestroyComponent();
	if (Alarm.IsValid()) Alarm->DestroyComponent();
	if(CartonSample.IsValid()) CartonSample->DestroyComponent();
	if(CarriedStockPack.IsValid()) CarriedStockPack->DestroyComponent();
	for(auto Part:StockFixtures) if(Part.IsValid()) Part->DestroyComponent();
	S47CalicheLift::SetGoodsCovered(false); // (MODEL-LIFT wave 2: the drawer's units went with the fixtures; the baked goods back)
	for(auto& Row:ReserveUnits) for(auto Unit:Row) if(Unit.IsValid()) Unit->DestroyComponent();
	for(auto& Row:ShelfUnits) for(auto Unit:Row) if(Unit.IsValid()) Unit->DestroyComponent();
	for(auto C:{Carton,Rubbish,Stain,Bar}) if(C.IsValid()) C->DestroyComponent();
	if(Car.IsValid()) Car->DestroyComponent();
	CarSoundStop();
	if(Sidearm.IsValid()) Sidearm->DestroyComponent();
	if(SidearmTray.IsValid()) SidearmTray->DestroyComponent();
	if(SidearmTrayLift.IsValid()) SidearmTrayLift->DestroyComponent();
	if(M->Audio) M->Audio->Buf.Remove(TEXT("midnight:pistol"));
	HoseVisible(false);
	if(IsValid(M) && M->Web) { SetPartsCabinets(false); CarBlock(false); DeliveryBlock(false); Front(OldFront); S47GasBayDoor::SetOpen(OldBay,true); }
	S47CalicheLift::SetMopWater(0.f); // MODELS5 review: the shop bucket's water clean again after the night
	On=false;
}
