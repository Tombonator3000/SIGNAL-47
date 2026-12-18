#include "S47MidnightStation.h"
#include "S47MidnightStationInternal.h"

DEFINE_LOG_CATEGORY(LogS47MidnightStation);

namespace
{
	// G-10 and G-11 (loop audit 7 Dec). Both are read each time they are used; 0 keeps d312 exactly.
	TAutoConsoleVariable<int32> CVarCalicheEchoNights(TEXT("s47.caliche.EchoNights"),1,
		TEXT("G-10: 1 the refuse-bin knock returns on night 7 and the occupant answers with the clerk's own punch and night-one orders; the tall clerk comes on night 3 and again on night 11, the second time behind the counter. 0 as d312 (knock night 3 only, tall clerk night 3 or 11 by seed)."));
	TAutoConsoleVariable<int32> CVarCalicheNight13Mirror(TEXT("s47.caliche.Night13Mirror"),1,
		TEXT("G-11: 1 on night 13 the day driver waits in station coveralls with a badge carrying the clerk's own DESK punch, and the roster result says so. 0 as d312."));
	// G-07 (loop audit 7 Dec, hunt chain). Read when the relief is decided and again at the closing gate.
	TAutoConsoleVariable<int32> CVarCalicheReliefCopyHunts(TEXT("s47.caliche.ReliefCopyHunts"),1,
		TEXT("G-07: 1 a relief signed in with the wrong badge stays standing in the dark service bay and starts the hunt from there, even when every copy at the till was stopped. 0 as d312 (the relief walks into the bay and is gone; only a line in the report)."));
	// Timecard chain (loop audit 7 Dec): G-05 and G-06 carry state between nights on the timecard. Read where they act; 0 keeps 58dc07172.
	TAutoConsoleVariable<int32> CVarCalicheWatcherNights(TEXT("s47.caliche.WatcherNights"),1,
		TEXT("G-05: 1 the red eyes by the road come every night without a knock, one step nearer (road, pump island, window, door) for each signed night the clerk looked at them; from night 7 only the station watch shows them, and the hunt starts where they stand. 0 as d312 (eyes on nights 1 and 2 only, by the road)."));
	TAutoConsoleVariable<int32> CVarCalicheCarryInjury(TEXT("s47.caliche.CarryInjury"),1,
		TEXT("G-06: 1 hits taken tonight leave a stiff shoulder on the timecard: next night starts with a lower health limit until the first-aid tin is used. 0 as d312 (full health every night)."));
	// G-13 (Tom 7 Dec, "Utvid men må ha slutt poenget/win state"). Read where it acts; 0 keeps the 13-night contract and its overtime.
	TAutoConsoleVariable<int32> CVarCalicheContractEnding(TEXT("s47.caliche.ContractEnding"),1,
		TEXT("G-13: 1 on night 10 the contract is extended to 15 shifts with a handover audit; night 14 brings back the knock, the tall clerk and the outage; ")
		TEXT("night 15 always ends in a hunt built from the contract (accounts closed, where the eyes stand, wrong badges, hunts survived) and the audit decides ")
		TEXT("between a clean handover and the day shift taken by whoever wears the clerk's punch. No overtime; a new contract instead. 0 as d312 (13 nights, then overtime)."));
	// CALICHE-SOUNDS-20261208 (Tom 8 Dec: a proper shop ding-dong, cars that honk for fuel, the night's sounds that work). Read each time.
	// PLAY-1208 (Tom's photo 6 after d319: two red dots beside the woman's head at the refuse container): the G-01 eyes on a served copy
	// were put at the figure's feet plus 1.58 m, but a rigged body's idle stands its head off that point (and a short one lower).
	TAutoConsoleVariable<int32> CVarCalicheEyesOnHead(TEXT("s47.caliche.EyesOnHead"),1,
		TEXT("Night Shift, Tom 8 Dec: 1 the two red eyes on a rigged figure (G-01's served copy by the refuse hopper) sit on its head bone, in front of the face, the size of eyes; 0: d319, 1.58 m over its feet, 15 cm apart."));
	TAutoConsoleVariable<int32> CVarCalicheHuntTension(TEXT("s47.caliche.HuntTension"),1,
		TEXT("Night Shift D325: 1 adds Prepare->Hunt arc flicker, outage breaker-reset dread thump, and hunter gunshot agitation (8 s); 0 as before."));
	TAutoConsoleVariable<int32> CVarCalicheUvTells(TEXT("s47.caliche.UvTells"),1,
		TEXT("Night Shift D328: 1 enables inspecting Reyes's UV phosphor notes with E (+50 cents each) and diegetic UV/zoom counter reactions; 0 off."));
	TAutoConsoleVariable<int32> CVarCalicheHuntLure(TEXT("s47.caliche.HuntLure"),1,
		TEXT("Night Shift D328: 1 lets the clerk ring the counter desk bell during a hunt to lure the hunter back to the till; 0 off."));
	TAutoConsoleVariable<int32> CVarCalicheDeskRadio(TEXT("s47.caliche.DeskRadio"),1,
		TEXT("Night Shift D330: 1 enables the interactive spatial AM transceiver on the west checkout counter wing; 0 off."));
	TAutoConsoleVariable<int32> CVarCalicheShopUpgrades(TEXT("s47.caliche.ShopUpgrades"),1,
		TEXT("Night Shift D330: 1 enables persisted shop upgrades (shells, brace wedge, forecourt alert, 365 nm bulb); 0 off."));
	TAutoConsoleVariable<int32> CVarCalicheSounds(TEXT("s47.caliche.Sounds"),1,
		TEXT("1 the station's own made sounds (Scripts/make-caliche-sounds.py, staged in Audio/Raw/night): the door chime rings as a customer or a copy crosses the front door ")
		TEXT("(ding-dong in, one soft note out; never the hunter or the clerk), the driveway hose bell rings once per axle as the fleet car rolls in, the car idles, ")
		TEXT("arrives and pulls away where it is and honks (a tap, then a long blast) while the clerk keeps it waiting at the pump, the nozzle clicks off, the till rings ")
		TEXT("its drawer bell, the cooler hums with the shop's power, the hunter's footfalls are heard, and the outdoors is heard open on the forecourt and in the yard ")
		TEXT("(Night Shift traced the shop's walls once and then held the clerk indoors for good). 0 as d316 (sine beeps, a silent car and hunter, indoors everywhere)."));
	TAutoConsoleVariable<int32> CVarCalicheWholeShopUnits(TEXT("s47.caliche.WholeShopUnits"),0,
		TEXT("Whole shop: 1 draws each section facing's units as separate packages that disappear as they sell; 0 shows the stock on the shelf-edge tags only (the baked goods stay). Read when a shift starts."));
	// G-05: the eyes only bolt when a close clerk has an unobstructed sightline (never through a shop wall or shut door).
	constexpr double WatcherDespawnReach=3.5;
	constexpr double WatcherSpawnClearance=.16;
	constexpr double WatcherSpawnMargin=.35;
	// Moved to S47MidnightYard wrapper below
	bool WatcherDespawnsForClerk_Impl(const FVector2D& ClerkAt,const FVector2D& WatcherAt,TFunctionRef<bool()> LineOfSightClear)
	{
		return FVector2D::DistSquared(ClerkAt,WatcherAt)<WatcherDespawnReach*WatcherDespawnReach && LineOfSightClear();
	}
	// Nudges a hunt spawn point out of any active blocker (including pump-island and its fixtures) past the hunter's path clearance.
	FVector2D ClearPointOfBlocks_Impl(FVector2D P,const TArray<FS47Rect>& InBlocks,double Clearance=WatcherSpawnClearance,double Margin=WatcherSpawnMargin)
	{
		for(int32 Pass=0;Pass<3;++Pass)
		{
			bool bMoved=false;
			for(const FS47Rect& R:InBlocks)
			{
				if(!R.bEnabled || P.X<R.MinX-Clearance || P.X>R.MaxX+Clearance || P.Y<R.MinZ-Clearance || P.Y>R.MaxZ+Clearance) continue;
				const double West=P.X-(R.MinX-Clearance), East=(R.MaxX+Clearance)-P.X;
				const double North=P.Y-(R.MinZ-Clearance), South=(R.MaxZ+Clearance)-P.Y;
				const double Least=FMath::Min(FMath::Min(West,East),FMath::Min(North,South));
				if(Least==West) P.X=R.MinX-Margin; else if(Least==East) P.X=R.MaxX+Margin; else if(Least==North) P.Y=R.MinZ-Margin; else P.Y=R.MaxZ+Margin;
				bMoved=true;
			}
			if(!bMoved) break;
		}
		return P;
	}
}

namespace S47MidnightYard
{
	FName OldGoodsTag() { static const FName Tag(TEXT("S47MidnightOldGoods")); return Tag; }
	bool WholeShopUnitsOn() { return CVarCalicheWholeShopUnits.GetValueOnGameThread()!=0; }
	bool CalicheEyesOnHeadOn() { return CVarCalicheEyesOnHead.GetValueOnGameThread()!=0; }
	bool CalicheHuntTensionOn() { return CVarCalicheHuntTension.GetValueOnGameThread()!=0; }
	bool CalicheEchoNights() { return CVarCalicheEchoNights.GetValueOnGameThread()!=0; }
	bool CalicheNight13Mirror() { return CVarCalicheNight13Mirror.GetValueOnGameThread()!=0; }
	bool WatcherDespawnsForClerk(const FVector2D& ClerkAt,const FVector2D& WatcherAt,TFunctionRef<bool()> LineOfSightClear)
	{
		return WatcherDespawnsForClerk_Impl(ClerkAt, WatcherAt, LineOfSightClear);
	}
	FVector2D ClearPointOfBlocks(FVector2D P,const TArray<FS47Rect>& InBlocks,double Clearance,double Margin)
	{
		return ClearPointOfBlocks_Impl(P, InBlocks, Clearance, Margin);
	}
}

void S47MidnightYard::FFigure::Remove()
{
	if(Rig)
	{
		for(auto C:Rig->Glints) if(C.IsValid()) C->DestroyComponent();
		if(Rig->Mesh.IsValid()) Rig->Mesh->DestroyComponent();
		Rig.Reset();
	}
	if(Root.IsValid()) Root->DestroyComponent();
	if(Static.IsValid()) Static->DestroyComponent();
	for(auto Eye:DistantEyes) if(Eye.IsValid()) Eye->DestroyComponent();
	*this = FFigure();
}

void S47MidnightYard::FFigure::Draw(AS47Walker* Walker,bool Moving)
{
	const double Floor=Walker->GroundAt(At.X,At.Y,ShopFloor);
	const FVector World=S47Three::ToUE(At.X,Floor+Lift,At.Y);
	const FRotator Rot(Prone ? -78. : 0.,Yaw-90.,0);
	if(Rig && Root.IsValid())
	{
		Root->SetWorldTransform(FTransform(Rot,World,FVector(Crawling?.72:Stature)));
		if(Crawling)
		{
			FS47CrabPose Pose;
			Pose.Clock=Walker->GetWorld()->GetTimeSeconds();
			Pose.Mode=Moving?ES47CrabMode::Run:ES47CrabMode::Idle;
			Rig->ApplyCrab(Pose);
			return;
		}
		FS47ClipPose Pose;
		Pose.Clock=Walker->GetWorld()->GetTimeSeconds();
		Pose.Stand=ES47Clip::Idle;
		Pose.HeadPitch=HeadPitch;
		Pose.Move=Moving?ES47Clip::Walk:ES47Clip::Idle;
		Rig->PlayClips(Pose);
	}
	if(Static.IsValid()) Static->SetWorldLocationAndRotation(World,Rot);
	// PLAY-1208 (s47.caliche.EyesOnHead): on a rigged body the eyes go where its head is now, in front of the face
	static const FName HeadBone(TEXT("head"));
	if(CalicheEyesOnHeadOn() && Rig && Rig->Mesh.IsValid() && Rig->Mesh->GetBoneIndex(HeadBone)!=INDEX_NONE)
	{
		const FVector Head=Rig->Mesh->GetBoneLocationByName(HeadBone,EBoneSpaces::WorldSpace);
		const FVector Fwd=Rot.RotateVector(FVector(0,1,0)), Side=Rot.RotateVector(FVector(1,0,0));
		const double K=FMath::Clamp(Stature,.6,1.4);
		for(int32 I=0;I<2;++I) if(auto* Eye=DistantEyes[I].Get())
		{
			Eye->SetWorldLocation(Head+FVector(0,0,EyeUpCm*K)+Fwd*(EyeFwdCm*K)+Side*((I==0?-1.:1.)*EyeHalfCm*K));
			Eye->SetWorldScale3D(FVector(EyeOnHeadScale));
		}
		return;
	}
	for(int32 I=0;I<2;++I) if(auto* Eye=DistantEyes[I].Get())
	{
		Eye->SetWorldLocation(World+FVector(0,0,158.)+Rot.RotateVector(FVector(I==0?-7.5:7.5,0,0)));
		Eye->SetWorldScale3D(FVector(EyeD319Scale)); // PLAY-1208: back to AddRedEyes' size when EyesOnHead goes to 0 mid-shift
	}
}

void S47MidnightYard::MakeFigure(AS47Web* W, FFigure& Fig, int32 Role, bool Hunter, bool Crawler)
{
	Fig.Remove();
	const TCHAR* Roles[]={TEXT("attendant"),TEXT("deputy"),TEXT("earl"),TEXT("nora"),TEXT("patron"),TEXT("radio_woman"),TEXT("souvenir_man"),TEXT("waitress")};
	const FString Name=Roles[FMath::Clamp(Role,0,7)];
	const FString Folder=Hunter?TEXT("/Game/Licensed/TripoNPC/Animated/"):TEXT("/Game/Licensed/TripoNPC/Rigged/");
	FString Prefix=Folder+(Hunter?FString(TEXT("A_PaleOne_")):TEXT("A_Tripo_")+Name+TEXT("_"));
	const FString MeshName=Hunter?FString(Crawler?TEXT("SK_Tripo_Pale"):TEXT("SK_Tripo_PaleOne")):TEXT("SK_Tripo_")+Name;
	FString Skin=Folder+MeshName+TEXT(".")+MeshName;
	if(Hunter && !Crawler) S47MidnightTurn::HunterBody(Skin,Prefix); // S1 TrueForm: tonight's turned form is the hunter (s47.caliche.TrueForm 0: unchanged)
	if(auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*Skin,nullptr,LOAD_NoWarn|LOAD_Quiet))
	{
		Fig.Root=Component<USceneComponent>(W);
		Fig.Rig=MakeUnique<FS47TripoCreature>();
		const FName Unique=MakeUniqueObjectName(W,UPoseableMeshComponent::StaticClass(),TEXT("CalicheShiftBody"));
		if(Fig.Rig->Build(W,Fig.Root.Get(),Unique.ToString(),*Skin))
		{
			Fig.Rig->Mesh->SetRelativeRotation(FRotator::ZeroRotator);
			if(Crawler) { Fig.Crawling=true; return; }
			if(!Fig.Rig->Clips) Fig.Rig->Clips=FS47ClipBank::For(Mesh,*Fig.Rig,*Prefix);
			if(Fig.Rig->Clips) return;
		}
		Fig.Remove();
	}
	const FString Fallback = Hunter?(Crawler?TEXT("/Game/Licensed/TripoNPC/SM_Tripo_crawler"):TEXT("/Game/Licensed/TripoNPC/SM_Tripo_shadow_man_v2")):TEXT("/Game/Licensed/TripoNPC/SM_Tripo_")+Name;
	if (auto* Mesh=Asset<UStaticMesh>(Fallback))
	{
		auto* C=Component<UStaticMeshComponent>(W);
		C->SetStaticMesh(Mesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Fig.Static=C;
		if(Crawler)
		{
			Fig.Crawling=true;
			C->SetWorldScale3D(FVector(72./FMath::Max(1.,Mesh->GetBoundingBox().GetSize().Z)));
		}
	}
}

const TArray<FVector2D>& FS47MidnightStation::FState::HuntSeeds()
{
	static const TArray<FVector2D> Seeds={DoorOutside,DoorInside,BayInside,BayOutside,
		{7975.45,2077.4},{7975.45,2078.8},{7977.96,2067.55},{7978.60,2076.98},{7978.53,2072.0},
		{7974.8,2074.1},{7980.,2076.95},{7974.47,2067.48},{7972.25,2067.48},{7971.65,2070.57},
		{7974.20,2075.81},{7972.25,2075.81},{7970.30,2075.81},{7966.55,2076.00},{7964.90,2076.00},
		{7962.96,2076.00},{7962.96,2090.20},{7986.69,2090.20},{7986.69,2083.25},
		{7978.1,2080.6},{7981.6,2084.15},{7974.44,2084.48},{7972.27,2084.48},{7967.82,2084.48},
		{7967.82,2079.08},{7967.82,2077.26},{7967.82,2076.10},
		{7971.00,2086.27},{7968.70,2086.27},{7968.70,2080.05}}; // STAFF ROOM: round the locker row's north end (s47.look.StaffRoom)
	// ONE-STATION-20261208 (s47.look.OneStation.Shelf): the seeds in front of the SARO rack 0.45 m off its decks
	static const TArray<FVector2D> OffRack=[]{TArray<FVector2D> C=Seeds; for(FVector2D& P:C) P=S47OneStation::OffRack(P); return C;}();
	return S47OneStation::Wants(S47OneStation::EPart::Shelf) ? OffRack : Seeds;
}

void FS47MidnightStation::FState::StepDouble(double Dt)
{
	if(Double==EDouble::Waiting)
	{
		if((DoubleClock-=Dt)>0.) return;
		PlaceDouble(DoubleHome,DoubleHomeYaw);
		Double=HasDouble()?EDouble::Watching:EDouble::Gone;
		if(HasDouble() && !DoubleHome.Equals(DoubleSpot(),.005))
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: echo night %d, tall clerk stands behind the counter"),RosterNight);
		DoubleAtDoor(); DoubleClock=0.;
		return;
	}
	if(!HasDouble()) return;
	if(Double==EDouble::Watching)
	{
		TallClerk.Draw(M->Player,false);
		if(DoubleInSight()) { SawDouble=true; DoubleClock=0.; }
		else if(SawDouble && (DoubleClock+=Dt)>6.) { Double=EDouble::Leaving; DoubleRepath=0.; }
		return;
	}
	const bool Rushing=Double==EDouble::Rushing;
	const FVector2D Clerk=XZ(M->Player->Pos);
	FHitResult Barrier;
	const double Floor=M->Player->GroundAt(TallClerk.At.X,TallClerk.At.Y,ShopFloor);
	const bool Touch=Rushing && FVector2D::Distance(Clerk,TallClerk.At)<.77 &&
		!VisibleHit(S47Three::ToUE(TallClerk.At.X,Floor+1.48,TallClerk.At.Y),M->Player->EyeUE(),Barrier,true);
	if(Rushing && ((DoubleClock-=Dt)<=0. || Touch))
	{
		if(Touch) { Strike(40,TEXT("The clerk in the borrowed uniform hits your shoulder.")); DoubleContact=true; }
		Double=EDouble::Leaving; DoubleRepath=0.; DoubleRoute.Reset(); return;
	}
	const FVector2D Goal=Rushing?Clerk:DoorOutside;
	if(!Rushing && FVector2D::Distance(Goal,TallClerk.At)<.18) { TallClerk.Remove(); Double=EDouble::Gone; return; }
	if((DoubleRepath-=Dt)<=0.)
	{
		DoubleRoute=Path(TallClerk.At,Goal);
		DoubleRepath=Rushing?.30:1.;
	}
	if(!DoubleRoute.IsEmpty()) Move(TallClerk,DoubleRoute,Rushing?3.3:1.55,Dt);
}

void FS47MidnightStation::FState::InstallYardBin()
{
	if(YardLid.IsValid()) return;
	const auto Centre=YardCentre();
	YardGround=M->Player->GroundAt(Centre.X,Centre.Y,5.3);
	FHitResult Ground;
	if(VisibleHit(S47Three::ToUE(Centre.X,YardGround+.85,Centre.Y),S47Three::ToUE(Centre.X,YardGround-.50,Centre.Y),Ground) && Ground.ImpactNormal.Z>.65)
		YardGround=Ground.ImpactPoint.Z*.01;
	const auto* Paint=TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBlueLift");
	const auto* Steel=TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark");
	auto Panel=[&](double X,double Y,double Z,const FVector& Size,const TCHAR* Finish) {
		auto* Mesh=Prop(TEXT("/Engine/BasicShapes/Cube"),AtBin(X,Y,Z),Size,Finish);
		if(Mesh) { Mesh->SetWorldRotation(FRotator(0,-90,0)); YardBinParts.Add(Mesh); }
		return Mesh;
	};
	// Sheet-metal hopper with an open interior and a separate hinged cover.
	Panel(0,.10,0,{94,158,7},Steel);
	for(double X:{-.452,.452}) Panel(X,.16,0,{4,158,77},Paint);
	for(double Z:{-.771,.771}) Panel(0,.16,Z,{89,4,77},Paint);
	for(double Z:{-.54,.54}) Panel(0,.015,Z,{85,15,10},Steel);
	for(double Z:{-.66,.66}) Panel(.482,.17,Z,{2.5,4.5,78},Steel);
	Panel(.34,.902,.37,{27,18,2.3},Steel); // welded latch tab under the token
	YardLid=Panel(0,.93,0,{98,163,4.8},Steel);
	auto* Plate=Component<UTextRenderComponent>(M->Web); YardBinParts.Add(Plate);
	Plate->SetWorldLocationAndRotation(S47Three::ToUE(AtBin(.48,.61,0)),FRotator(0,-90,0));
	Plate->SetHorizontalAlignment(EHTA_Center); Plate->SetWorldSize(6.3f); Plate->SetTextRenderColor(FColor(236,220,175));
	Plate->SetText(FText::FromString(TEXT("CALICHE MOTOR SERVICE\nYARD REFUSE")));
	Plate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// MODEL-LIFT F (s47.look.GasModels.YardBin): the modelled hopper (its sign in the paint) and lid beside the cubes and plate, one
	// set drawn; at their pivots (the body on the ground, the lid on the hinge), not through Prop(), whose box centring would shift them.
	using S47CalicheLift::EObject;
	if(S47CalicheLift::Mesh(EObject::YardBin,TEXT("SM_CalicheLift_YardBinBody")) && S47CalicheLift::Mesh(EObject::YardBin,TEXT("SM_CalicheLift_YardBinLid")))
	{
		const TArray<TWeakObjectPtr<USceneComponent>> Cubes=YardBinParts;
		auto* Body=S47CalicheLift::MakePart(M->Web,EObject::YardBin,TEXT("SM_CalicheLift_YardBinBody"),FTransform(FRotator(0,-90,0),S47Three::ToUE(AtBin(0,0,0))));
		auto* LiftLid=S47CalicheLift::MakePart(M->Web,EObject::YardBin,TEXT("SM_CalicheLift_YardBinLid"),FTransform(FRotator(0,-90,0),S47Three::ToUE(AtBin(-.49,.954,0))));
		if(Body && LiftLid)
		{
			YardBinParts.Add(Body); YardBinParts.Add(LiftLid); YardLiftLid=LiftLid;
			S47CalicheLift::RegisterNew(EObject::YardBin,Body); S47CalicheLift::RegisterNew(EObject::YardBin,LiftLid);
			for(const auto& Cube:Cubes) if(Cube.IsValid()) S47CalicheLift::RegisterOld(EObject::YardBin,Cube.Get());
		}
		else for(auto* Made:{Body,LiftLid}) if(Made) Made->DestroyComponent();
	}
	FS47Rect R; R.Id=TEXT("midnight:yard-bin"); R.MinX=Centre.X-.79; R.MaxX=Centre.X+.79; R.MinZ=Centre.Y-.47; R.MaxZ=Centre.Y+.47;
	M->Web->CollidersMutable(TEXT("road")).Add(R);
}

// Two glowing red points on a figure (the roadside eyes; G-01 reuses them for a served copy by the hopper).
void FS47MidnightStation::FState::AddRedEyes(FFigure& Fig,float Power)
{
	auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	auto* Base=Asset<UMaterialInterface>(TEXT("/Game/Web/Base/M_Web_Lit_Opaque"));
	if(!Mesh || !Base) return;
	auto* Glow=UMaterialInstanceDynamic::Create(Base,M->Web);
	Glow->SetVectorParameterValue(TEXT("Color"),FLinearColor::Black);
	Glow->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(1.f,.035f,.012f));
	Glow->SetScalarParameterValue(TEXT("EmissivePower"),Power);
	for(auto& Part:Fig.DistantEyes)
	{
		auto* Eye=Component<UStaticMeshComponent>(M->Web);
		Eye->SetStaticMesh(Mesh); Eye->SetMaterial(0,Glow);
		Eye->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Eye->SetCastShadow(false); Eye->SetWorldScale3D(FVector(.045));
		Eye->bAffectDynamicIndirectLighting=false;
		Eye->bAffectDistanceFieldLighting=false;
		Part=Eye;
	}
}

void FS47MidnightStation::FState::StandCopyWatcher()
{
	bCopyLeaving=false;
	FFigure& Watcher=CopyWatchers.AddDefaulted_GetRef();
	Watcher=MoveTemp(Patron);
	Patron=FFigure();
	AddRedEyes(Watcher,5.f);
	const FVector2D ToShop=DoorOutside-Watcher.At;
	Watcher.Yaw=FMath::RadiansToDegrees(FMath::Atan2(ToShop.Y,ToShop.X));
	Watcher.Draw(M->Player,false);
	++BinExits;
	Say(TEXT("That customer never reached the road. Two red points are standing by the blue refuse hopper, under the window."));
	if(M->Audio) M->Audio->Sfx(TEXT("alienRadio"),FS47Sound{.Gain=.18f,.Rate=.55f,.At=FVector(Watcher.At.X,YardGround+1.5,Watcher.At.Y),.Dur=.5f});
	UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: copy depart, standing by the refuse hopper at %.2f,%.2f, %.2f m from the bin, eyes %d, watchers %d"),
		Watcher.At.X,Watcher.At.Y,FVector2D::Distance(Watcher.At,YardCentre()),
		int32(Watcher.DistantEyes[0].IsValid())+int32(Watcher.DistantEyes[1].IsValid()),CopyWatchers.Num());
}

void FS47MidnightStation::FState::SetBinOccurrence(int32 Night,int32 Ticket)
{
	// G-10 (s47.caliche.EchoNights): night 7 repeats the night-3 knock.
	// G-05 (s47.caliche.WatcherNights): the roadside eyes come every night without a knock, not only nights 1 and 2.
	// G-13 (s47.caliche.ContractEnding): night 14 knocks too.
	const bool bKnockNight=FS47MidnightStation::BinKnockNight(Night,CalicheEchoNights()) || FS47MidnightStation::ReturnNight(Night,FS47MidnightStation::ContractEndingOn());
	const bool bWatcher=FS47MidnightStation::WatcherNights();
	if((Night>3 && !bKnockNight && !bWatcher) || !YardLid.IsValid()) return;
	// G-13: on night 14 the eyes still come after the knock, so they can still be looked at (and still count on the audit).
	// From the third ticket they take the hopper's place unless the clerk is at the lid with its occupant.
	const bool bReturnNight=FS47MidnightStation::ReturnNight(Night,FS47MidnightStation::ContractEndingOn());
	const bool bEyesAfterKnock=bReturnNight && bWatcher && Ticket>=2 && (BinVisit==EBin::Rattling || BinVisit==EBin::Watching
		|| ((BinVisit==EBin::Quiet || BinVisit==EBin::Left) && !HasBinFigure()));
	if(bKnockNight && !bEyesAfterKnock)
	{
		if(Ticket==0 && BinVisit==EBin::Quiet)
		{
			BinVisit=EBin::Rattling; BinKnock=.35;
			if(Night!=3) UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: echo night %d, knocking in the refuse hopper again"),Night);
		}
		return;
	}
	if(bEyesAfterKnock && BinVisit!=EBin::Watching)
	{
		if(BinVisit==EBin::Rattling) PoseYardLid(0.);
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: contract night 14, the eyes come after the knock at ticket %d"),Ticket);
	}
	const FVector2D Spots[]={{8012.3,2074.75},{8012.7,2075.8},{8013.2,2076.9},
		{8013.5,2078.1},{8014.0,2079.4},{8014.2,2080.3}};
	int32 Spot=INDEX_NONE;
	if(Night==1) { if(Ticket==2) Spot=0; else if(Ticket==4) Spot=1; else if(Ticket==5) Spot=2; }
	else { if(!Ticket) Spot=2; else if(Ticket==2) Spot=3; else if(Ticket==3) Spot=4; else if(Ticket==5) Spot=5; }
	if(Spot==INDEX_NONE) return;
	// G-05: same visits as d312; a nearer step (or a camera night) keeps the eyes at one place all night.
	bWatcherCameraOnly=bWatcher && FS47MidnightStation::WatcherCameraOnly(Night);
	const bool bStepped=bWatcher && (WatcherStep>0 || bWatcherCameraOnly);
	const FVector2D At=bStepped ? FS47MidnightStation::WatcherSpot(WatcherStep,bWatcherCameraOnly) : Spots[Spot];
	BinEscape.Reset(); BinVisit=EBin::Watching; PlaceBinVisitor(At,false);
	if(bWatcher && (Night>3 || WatcherStep>0))
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: watcher night=%d ticket=%d step=%d cameraOnly=%d at=%.2f,%.2f"),
			Night,Ticket,WatcherStep,bWatcherCameraOnly,At.X,At.Y);
}

FString FS47MidnightStation::FState::ActAtBin(int32 Action)
{
	FString Feedback;
	if(Action==1)
	{
		BinVisit=EBin::Open; SawBinVisitor=true;
		PlaceBinVisitor(XZ(AtBin(-.30,0,-.42)),true);
		PresentBinToken();
		if(M->Audio) M->Audio->Play(TEXT("door_metal"),.42f,S47Three::ToUE(AtBin(0,.96,0)),.76f);
		Feedback=TEXT("The knocking stops. Someone is crouched under the far edge.");
		if(BinPile.Count()>0) Feedback+=TEXT(" The liners have been pushed aside to make room."); // BINPILE
	}
	else if(Action==2)
	{
		SpokeAtBin=true; RunFromBin();
		PlayBinAnswer();
		Feedback=FS47MidnightStation::BinAnswer(RosterNight,Punch,CalicheEchoNights());
		if(RosterNight!=3 && CalicheEchoNights()) UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: echo night %d, bin answered with DESK %03d"),RosterNight,Punch);
	}
	else if(Action==3 && YardCoin.IsValid())
	{
		YardCoin->DestroyComponent(); YardCoin.Reset(); FoundBinToken=true; ++Tokens; UpdatePrizePlate();
		if(M->Audio) M->Audio->Beep(1120,.09,.12);
		Feedback=FString::Printf(TEXT("One brass service token from the refuse bin. Wallet: %d."),Tokens);
	}
	return Feedback;
}

 // BINPILE (review 8 Dec): the knocking lid shows nothing inside before it is lifted
void FS47MidnightStation::FState::StepBin(double Dt)
{
	if(!YardLid.IsValid()) return;
	if(BinVisit==EBin::Rattling)
	{
		BinKnock-=Dt;
		if(BinKnock<=0.)
		{
			if(M->Audio) M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.53f,.Rate=.82f,.At=AtBin(0,.95,0)});
			BinKnock=8.;
		}
		PoseYardLid(FMath::Min(BinPile.LidRest(),RattleLidMost)+(BinKnock>7.55 ? 7.*FMath::Abs(FMath::Sin((8.-BinKnock)*23.)) : 0.)); // BINPILE: knocks on the propped lid, never open enough to see in
	}
	const bool bVisitLid=BinVisit==EBin::Open || (BinVisit==EBin::Left && SawBinVisitor && (FS47MidnightStation::BinKnockNight(RosterNight,CalicheEchoNights())
		|| FS47MidnightStation::ReturnNight(RosterNight,FS47MidnightStation::ContractEndingOn())));
	if(BinVisit!=EBin::Rattling)
	{
		const double Angle=bVisitLid || Waste==EWaste::Tossing ? 100. : BinPile.LidRest(); // BINPILE: the heap props it open
		if(LidAngle!=Angle) PoseYardLid(FMath::FInterpConstantTo(LidAngle,Angle,Dt,220.));
	}
	if(Waste==EWaste::Tossing) StepBagToss(Dt);
	if(!HasBinFigure()) return;
	if(BinVisit==EBin::Left)
	{
		if(BinClimb>0.)
		{
			BinClimb=FMath::Max(0.,BinClimb-Dt);
			const double T=1.-BinClimb/.55;
			BinVisitor.At=XZ(AtBin(-.30,0,ClimbSide*(.42+1.04*T))); BinVisitor.Lift=.82*FMath::Sin(T*UE_PI); // BINPILE: ClimbSide
			BinVisitor.Draw(M->Player,true);
			if(BinClimb<=0.)
			{
				BinEscape=Path(BinVisitor.At,XZ(AtBin(.98,0,-5.05)));
				// BINPILE (review 8 Dec): the stack's walk block must never strand the occupant in plain view; the way out without it
				if(BinEscape.IsEmpty() && BinPile.HasStack())
					BinEscape=FS47ThreatNavigation::FindPath(BinVisitor.At,XZ(AtBin(.98,0,-5.05)),HuntSeeds(),
						Blocks().FilterByPredicate([](const FS47Rect& R) { return R.Id!=FS47MidnightBinPile::BlockId(); }),.14,
						[](const FVector2D&,const FVector2D&){return true;});
			}
			return;
		}
		if(!BinEscape.IsEmpty()) Move(BinVisitor,BinEscape,2.8,Dt);
		if(BinEscape.IsEmpty()) BinVisitor.Remove();
	}
	else
	{
		if(BinVisit==EBin::Open)
		{
			BinVisitor.Lift=-.52*(1.-FMath::Clamp(LidAngle/80.,0.,1.));
			FVector2D TowardClerk=XZ(M->Player->Pos)-BinVisitor.At;
			if(RemotePresent && (Partner.At-BinVisitor.At).SizeSquared()<TowardClerk.SizeSquared()) TowardClerk=Partner.At-BinVisitor.At;
			BinVisitor.Yaw=FMath::RadiansToDegrees(FMath::Atan2(TowardClerk.Y,TowardClerk.X));
		}
		BinVisitor.Draw(M->Player,false);
		if(BinVisit==EBin::Watching)
		{
			// s47.caliche.CloserLook: through the lens the eyes count from 60 m, so the till can see the road (30 m without it).
			double EyeDepth=0.;
			if(!bWatcherCameraOnly && AimHitsFigure(BinVisitor,&EyeDepth,S47MidnightCloserLook::WatcherReach(M->ZoomK,S47MidnightCloserLook::On())))
			{
				if(!SawWatcher && EyeDepth>S47MidnightCloserLook::EyeReach)
					UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: closer look counted the eyes at %.1f m"),EyeDepth*.01);
				NoteWatcherSeen(false);
			}
			FVector2D Near=XZ(M->Player->Pos);
			if(RemotePresent && FVector2D::DistSquared(Partner.At,BinVisitor.At)<FVector2D::DistSquared(Near,BinVisitor.At)) Near=Partner.At;
			const FVector2D Delta=Near-BinVisitor.At;
			BinVisitor.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Delta.Y,Delta.X));
			const FVector WatcherEye=BinVisitor.DistantEyes[0].IsValid()
				? BinVisitor.DistantEyes[0]->GetComponentLocation()
				: S47Three::ToUE(BinVisitor.At.X,M->Player->GroundAt(BinVisitor.At.X,BinVisitor.At.Y,ShopFloor)+1.58,BinVisitor.At.Y);
			auto ClearSight=[&](const FVector& ClerkEye)
			{
				FHitResult TraceHit;
				return !VisibleHit(ClerkEye,WatcherEye,TraceHit,true);
			};
			bool bDespawn=WatcherDespawnsForClerk(XZ(M->Player->Pos),BinVisitor.At,[&]{ return ClearSight(M->Player->EyeUE()); });
			if(!bDespawn && RemotePresent)
				bDespawn=WatcherDespawnsForClerk(Partner.At,BinVisitor.At,[&]{ return ClearSight(CrewEye(1)); });
			if(bDespawn) RunFromBin();
		}
	}
}

void FS47MidnightStation::FState::FileSlipAtBoard()
{
	if(FiledSlipText.IsValid()) return;
	const FVector Position=BoardMark.Aim+FVector(.22,-.18,.017);
	FiledSlipPaper=Prop(TEXT("/Engine/BasicShapes/Cube"),Position-FVector(0,.05,0),{24,1.2,12},TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper"));
	if(FiledSlipPaper.IsValid()) BoardParts.Add(FiledSlipPaper.Get());
	FiledSlipText=Component<UTextRenderComponent>(M->Web);
	FiledSlipText->SetWorldLocationAndRotation(S47Three::ToUE(Position+FVector(0,0,.009)),BoardPrintRotation);
	FiledSlipText->SetWorldSize(2.f);
	FiledSlipText->SetText(FText::FromString(FString::Printf(TEXT("HELD  /  DESK %03d\nDUPLICATE PUNCH"),Punch)));
	FiledSlipText->SetHorizontalAlignment(EHTA_Center);
	FiledSlipText->SetTextRenderColor(FColor(109,33,20));
	FiledSlipText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoardParts.Add(FiledSlipText.Get());
}

void FS47MidnightStation::FState::StepExtraClerk(double Dt)
{
	if(!bExtraPresent) return;
	if(ExtraPause>0.)
	{
		ExtraPause-=Dt; ExtraClerk.Draw(M->Player,false); DrawClaimSlip(); return;
	}
	if(ExtraRoute.IsEmpty())
	{
		if(bExtraLeft && FVector2D::Distance(ExtraClerk.At,DoorOutside)<.10) { ClearExtraClerk(); return; }
		const FVector2D Goal=bExtraLeft ? DoorOutside : PayrollStop(ExtraLeg);
		ExtraRoute=Path(ExtraClerk.At,Goal);
		if(ExtraRoute.IsEmpty()) { ExtraPause=.30; return; }
	}
	Move(ExtraClerk,ExtraRoute,bExtraLeft?1.55:.92,Dt); DrawClaimSlip();
	if(ExtraRoute.IsEmpty() && !bExtraLeft) { ++ExtraLeg; ExtraPause=5.; }
}

void FS47MidnightStation::FState::CarryBag(double Dt)
{
	if(!CarryPivot.IsValid()) return;
	FVector Grip=S47Three::ToUE(Patron.At.X,M->Player->GroundAt(Patron.At.X,Patron.At.Y,ShopFloor)+.65,Patron.At.Y)
		+FRotator(0,Patron.Yaw-90.,0).RotateVector(FVector(0,30,0));
	if(Patron.Rig && Patron.Rig->Mesh.IsValid())
	{
		auto* Body=Patron.Rig->Mesh.Get();
		if(Body->GetBoneIndex(TEXT("hand_r"))!=INDEX_NONE) Grip=Body->GetSocketLocation(TEXT("hand_r"));
	}
	Handover=FMath::Min(.32,Handover+Dt);
	const double T=Handover/.32;
	CarryPivot->SetWorldLocation(FMath::Lerp(S47Three::ToUE(BagBottom),Grip-FVector(0,0,23),T)
		+FVector(0,0,6.*FMath::Sin(UE_PI*T)));
}

void FS47MidnightStation::FState::OpenBag()
{
	// Open kraft sack, set behind the scanned goods with an uninterrupted view from the till (D324: swapped for SM_CalicheLift_PaperBag when imported).
	UStaticMeshComponent* LiftBag = nullptr;
	if (Asset<UStaticMesh>(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_PaperBag")) != nullptr)
	{
		LiftBag = Prop(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_PaperBag"), BagBottom, {28, 18, 22});
		if (LiftBag)
		{
			BagParts.Add(LiftBag);
			BagWalls.Add(LiftBag);
			S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Checkout, LiftBag, BagBottom.Y);
		}
	}
	const auto Paper = [this, LiftBag](const FVector& Offset, const FVector& Cm)
	{
		if (auto* Side=Prop(TEXT("/Engine/BasicShapes/Cube"),BagBottom+Offset,Cm,TEXT("/Game/Free/Town/gas_station/Materials/M_Cardboard")))
		{
			BagParts.Add(Side); BagWalls.Add(Side);
			if (LiftBag) S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout, Side);
		}
	};
	Paper({0,0,0}, {28,18,.6});
	Paper({-.138,.003,0}, {.45,18,21});
	Paper({.138,.003,0}, {.45,18,21});
	Paper({0,.003,-.088}, {28,.45,22});
	Paper({0,.003,.088}, {28,.45,20});
	TillAmountText=Component<UTextRenderComponent>(M->Web);
	TillAmountText->SetWorldSize(2.7f);
	TillAmountText->SetHorizontalAlignment(EHTA_Center);
	TillAmountText->SetVerticalAlignment(EVRTA_TextCenter);
	TillAmountText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TillAmountText->SetCastShadow(false);
	TillAmountText->SetTextRenderColor(FColor(184,246,158));
	// The low cashier display sits beside the terminal, with space for the reader to its left.
	const FVector Sign(7981.85,ShopFloor+1.065,2070.26);
	auto* Stem=Prop(TEXT("/Engine/BasicShapes/Cube"),Sign-FVector(0,.105,0),{4.,3.,10.5},TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"));
	if (Stem) BagParts.Add(Stem);
	auto* Screen=Prop(TEXT("/Engine/BasicShapes/Cube"),Sign,{23.,3.,6.},TEXT("/Game/Free/Town/gas_station/Materials/M_Black"));
	if (Screen) BagParts.Add(Screen);
	// MODEL-LIFT A (s47.look.GasModels.Checkout): the modelled display, standing where the stem stands; TillAmountText stays
	if (auto* Display=S47CalicheLift::MakePart(M->Web,S47CalicheLift::EObject::Checkout,TEXT("SM_CalicheLift_CashierDisplay"),FTransform(S47Three::ToUE(Sign-FVector(0,.105,0)))))
	{
		BagParts.Add(Display);
		S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Checkout,Display,Sign.Y-.105); // (stands on the counter top: onto the modelled one with Counter)
		S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout,Stem);
		S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout,Screen);
	}
	TillAmountText->SetWorldLocationAndRotation(S47Three::ToUE(Sign+FVector(0,.033,.0165)),FRotator(0,90,0));
}

void FS47MidnightStation::FState::BindGlimpse()
{
	FS47MidnightGlimpse::FContext C;
	C.M=M; C.Floor=ShopFloor; C.WindowSpot=FS47MidnightStation::WatcherSpot(2,false); C.AisleSpot={7976.3,2074.05};
	// D319 fix: CAM 01 looks over the cigarette canopy on the long counter (FLO+2.06..2.44, x 7979.2..7980.0, z 2071.3..2075.3);
	// at the double's spot 7981.45,2072.80 it showed a body only from 0.5 to 1.6 m. Here, 0.6 m in from the counter's back and 1.5 m
	// behind the clerk at the terminal, CAM 01 shows it from 0.8 to 1.8 m (feet hidden by the counter, the canopy over its head).
	C.BehindSpot={7980.60,2072.20}; C.TerminalStand=XZ(TerminalMark.Stand); C.BayInside=BayInside; C.DoorOutside=DoorOutside; C.AtTill=AtTill;
	C.SalesCamera=S47MidnightWatch::Cameras[0].Mount; C.IslandX=IslandX; C.ParkZ=ParkZ;
	// Review 8 Dec: never stacked on the hunt's warning (SensorReady from the closing gate), the closing (the day driver's car), the
	// tall clerk at any stage, the relief sign-in, the payroll visit or the finale.
	C.Calm=[this] { return !Threats && !Caught && !Turn.Busy() && !CircuitOut && !RemotePresent
		&& (Double==EDouble::Dormant || Double==EDouble::Armed || Double==EDouble::Gone) && !SensorReady && !MorningCar.IsValid()
		&& !(ReliefCalled && !ReliefDecided) && !bExtraPresent && FinaleMarks<0
		&& !Restless.CustomerAway() && !RestlessFloor.Present(1) // D321: not with S5's customer away from the till (roaming) or its thief in
		&& !Odd.Busy(); }; // S3 Odd: not with an odd visitor here
	C.Taken=[this](const FVector2D& At) { return HasBinFigure() && FVector2D::Distance(BinVisitor.At,At)<S47MidnightGlimpse::TakenReach; };
	C.ParkedCar=[this](FVector2D& OutCar,int32& OutPump) {
		if(Car.IsValid() && (Pump==EPump::Parked || Pump==EPump::Filling || Pump==EPump::Paid)) { OutCar={CarX(),ParkZ}; OutPump=Number; return true; }
		return Traffic && Traffic->ParkedAtPump(OutCar,OutPump); }; // D321: or a customer's car at a pump (S4) that is not about to leave
	C.ForecourtBusy=[this] { return (Traffic && Traffic->ForecourtMoving()) || Pump==EPump::Arriving || Pump==EPump::Leaving; }; // D321
	C.Say=[this](const FString& Said) { Say(Said); };
	C.Path=[this](const FVector2D& A,const FVector2D& B) { return Path(A,B); };
	Glimpse.Bind(MoveTemp(C));
}

 // STAFF ROOM (S47MidnightStaffRoom.h, s47.caliche.StaffRoom): the staff room in the parts room
void FS47MidnightStation::FState::BindOdd()
{
	FS47MidnightOdd::FContext C;
	C.M=M; C.Floor=ShopFloor; C.ShirtSpot={7980.25,2068.95}; C.TillStand=XZ(Marks[0].Stand); C.Bin=YardCentre();
	C.Yard[0]={7965.0,2075.3}; C.Yard[1]={7963.6,2075.0}; C.Beyond[0]={7979.3,2062.2}; C.Beyond[1]={7978.5,2061.0};
	C.CounterTop=FVector(7980.15,ShopFloor+.959,2069.74);
	C.PumpNozzle[0]=Aim(Marks[9]); C.PumpNozzle[1]=Aim(Marks[10]); C.PumpStand[0]=XZ(Marks[9].Stand); C.PumpStand[1]=XZ(Marks[10].Stand);
	// Never stacked: a hunt, a turn, a glimpse, a power cut, a shared shift, the tall clerk, the relief sign-in, the payroll visit, the
	// closing, the finale, S5's roaming customer or thief; the hunt's warning only for the singer (bWarningOk).
	C.Calm=[this](bool bWarningOk) { return !Threats && !Caught && !Turn.Busy() && !Turn.HoldsQueue() && !Glimpse.Busy() && !CircuitOut && !RemotePresent
		&& !Crew.Active && (Double==EDouble::Dormant || Double==EDouble::Gone) && (bWarningOk || !SensorReady) && !MorningCar.IsValid()
		&& !(ReliefCalled && !ReliefDecided) && !bExtraPresent && FinaleMarks<0 && !Restless.CustomerAway() && !RestlessFloor.Present(1); };
	C.Warning=[this] { return SensorReady && !Threats; };
	C.TillFree=[this] { return Visitor==EVisitor::Away && !RestlessFloor.Present(1) && (AislePhase==EAisle::Before || AislePhase==EAisle::Done)
		&& !(Traffic && Traffic->DriverOnTheWay()); };
	// (G-05's eyes may stand at the road, the island, the window or the door meanwhile: not at the container)
	C.BinFree=[this] { return YardLid.IsValid() && (BinVisit==EBin::Quiet || BinVisit==EBin::Watching) && CopyWatchers.IsEmpty() && LidAngle<BinPile.LidRest()+1.; }; // BINPILE: at rest on the heap
	C.Lid=[this](double Angle) { PoseYardLid(Angle); };
	C.Bell=[this] { if(!CounterBell()) Bell(); };
	C.AimHits=[this](const FVector2D& At,double Height) { FFigure Probe; Probe.At=At; Probe.Stature=FMath::Max(.5,Height/1.85); return AimHitsFigure(Probe); };
	C.Traffic=[this] { return Traffic.Get(); };
	C.Say=[this](const FString& Said) { Say(Said); };
	Odd.Bind(MoveTemp(C));
}

// BINPILE (review 8 Dec): a copy watcher standing where the leaned stack's walk block now is steps to a free lurk spot (FreeLurkSpot
// sees the block, so it is never chosen again), as ClearOfCars moves a figure out of a parked car's block.
void FS47MidnightStation::FState::ClearLurkersFromPile()
{
	for(int32 I=0;I<CopyWatchers.Num();++I)
	{
		FFigure& Watcher=CopyWatchers[I];
		const bool bInside=M && M->Web && M->Web->Colliders().ContainsByPredicate([&Watcher](const FS47Rect& R) {
			return R.Id==FS47MidnightBinPile::BlockId() && Watcher.At.X>R.MinX-.22 && Watcher.At.X<R.MaxX+.22 && Watcher.At.Y>R.MinZ-.22 && Watcher.At.Y<R.MaxZ+.22; });
		if(!bInside) continue;
		const FVector2D Was=Watcher.At;
		Watcher.At=FVector2D(1e9,1e9); // (not holding its own spot while one is chosen)
		Watcher.At=FreeLurkSpot();
		Watcher.Draw(M->Player,false);
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: bin pile moved copy watcher %d from %.2f,%.2f to %.2f,%.2f"),I,Was.X,Was.Y,Watcher.At.X,Watcher.At.Y);
	}
}

void FS47MidnightStation::FState::StepTraffic(double Dt)
{
	if(!Traffic) return;
	FS47MidnightTraffic::FFrame Frame;
	Frame.Clerk=XZ(M->Player->Pos);
	Frame.FleetPump=(Pump==EPump::Off || Pump==EPump::Gone) ? 0 : Number;
	Frame.bFleetMoving=Pump==EPump::Arriving || Pump==EPump::Leaving;
	Frame.bFleetGone=Pump==EPump::Gone;
	Frame.bHunt=Threats>0;
	Frame.bWalker=Visitor!=EVisitor::Away; Frame.Walker=Patron.At;
	for(const FFigure* Fig:{&Alien,&Leaper,&ReliefWorker,&Partner,&ExtraClerk,&TallClerk,&BinVisitor,&AisleWalker,&MorningDriver}) // review 8 Dec
		if((Fig->Root.IsValid() || Fig->Static.IsValid()) && !(Fig==&Alien && Turn.HoldsHunter())) Frame.Others.Add(Fig->At); // D320: not the hidden hunter
	{ FVector2D FormAt; double FormHeight=0.; if(Turn.Target(FormAt,FormHeight)) Frame.Others.Add(FormAt); } // D320: S1's turned customer or form
	for(const FFigure& Fig:CopyWatchers) if(Fig.Root.IsValid() || Fig.Static.IsValid()) Frame.Others.Add(Fig.At);
	if(RestlessFloor.Thief.Root.IsValid() || RestlessFloor.Thief.Static.IsValid()) Frame.Others.Add(RestlessFloor.Thief.At); // D320: S5's local on foot
	{ FVector2D OddAt; if(Odd.FigureAt(OddAt)) Frame.Others.Add(OddAt); } // S3 Odd: the singer at his pump, the hairy one
	Traffic->Step(Dt,Frame);
}

void FS47MidnightStation::FState::InstallUvClues()
{
	UvClues.Reset(); UvCluesFoundMask=0;
	if(!IsValid(M) || !M->Web) return;
	auto* DecalQuad=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_UvNoteQuad.SM_CalicheLift_UvNoteQuad"),nullptr,LOAD_NoWarn|LOAD_Quiet);
	auto* DecalMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/CalicheService/Lift/CounterExtras/Materials/M_CalicheLift_UvNoteDecal.M_CalicheLift_UvNoteDecal"),nullptr,LOAD_NoWarn|LOAD_Quiet);
	auto* FallbackBase=Asset<UMaterialInterface>(TEXT("/Game/Web/Base/M_Web_Lit_Opaque"));
	auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
	const bool bHasCustomDecal=(DecalQuad && DecalMat);
	if(!bHasCustomDecal && (!FallbackBase || !Cube)) return;
	UMaterialInstanceDynamic* FallbackPhosphor=nullptr;
	if(!bHasCustomDecal)
	{
		FallbackPhosphor=UMaterialInstanceDynamic::Create(FallbackBase,M->Web);
		FallbackPhosphor->SetVectorParameterValue(TEXT("Color"),FLinearColor(.06f,.22f,.32f));
		FallbackPhosphor->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(.28f,.88f,1.f));
		FallbackPhosphor->SetScalarParameterValue(TEXT("EmissivePower"),3.8f);
	}
	struct FMarkSpec { FVector At; FVector CubeExtent; FRotator Rot; };
	if(YardGround<=0. && IsValid(M->Player))
	{
		const auto Centre=YardCentre();
		YardGround=M->Player->GroundAt(Centre.X,Centre.Y,5.3);
		FHitResult Ground;
		if(VisibleHit(S47Three::ToUE(Centre.X,YardGround+.85,Centre.Y),S47Three::ToUE(Centre.X,YardGround-.50,Centre.Y),Ground) && Ground.ImpactNormal.Z>.65)
			YardGround=Ground.ImpactPoint.Z*.01;
	}
	const FMarkSpec Specs[]={
		// Three 1986 SARO/Caliche handwritten phosphor notes revealed under a 365 nm UV filter beam:
		{{Breaker.Aim.X-.14,Breaker.Aim.Y-.28,Breaker.Aim.Z+.10},{2.,16.,22.},FRotator::ZeroRotator},
		{{7973.85,ShopFloor+1.26,2075.10},{22.,14.,2.},FRotator(0.,0.,-14.)},
		{AtBin(.48,.72,-.22),{2.,12.,16.},FRotator(0.,-90.,8.)},
	};
	for(int32 Idx=0; Idx<UE_ARRAY_COUNT(Specs); ++Idx)
	{
		const FMarkSpec& Spec=Specs[Idx];
		auto* C=Component<UStaticMeshComponent>(M->Web);
		UMaterialInstanceDynamic* ClueMid=nullptr;
		if(bHasCustomDecal)
		{
			C->SetStaticMesh(DecalQuad);
			ClueMid=UMaterialInstanceDynamic::Create(DecalMat,M->Web);
			if(auto* NoteTex=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/CalicheService/Lift/CounterExtras/Materials/Textures/T_CalicheUvNote_%d.T_CalicheUvNote_%d"),Idx,Idx),nullptr,LOAD_NoWarn|LOAD_Quiet))
				ClueMid->SetTextureParameterValue(TEXT("NoteTex"),NoteTex);
			ClueMid->SetScalarParameterValue(TEXT("Reveal"),0.f);
			ClueMid->SetScalarParameterValue(TEXT("GlowStrength"),3.2f);
			C->SetMaterial(0,ClueMid);
			const FRotator QuadRot=(Idx==1) ? FRotator(-90.,180.,0.) : (Idx==2) ? FRotator(0.,-90.,0.) : FRotator(0.,180.,0.);
			C->SetWorldLocationAndRotation(S47Three::ToUE(Spec.At),QuadRot);
			C->SetWorldScale3D(FVector(1.));
		}
		else
		{
			C->SetStaticMesh(Cube); C->SetMaterial(0,FallbackPhosphor);
			C->SetWorldLocationAndRotation(S47Three::ToUE(Spec.At),Spec.Rot);
			C->SetWorldScale3D(Spec.CubeExtent*.01);
		}
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false); C->bAffectDynamicIndirectLighting=false;
		C->SetVisibility(false);
		UvClues.Add({C,ClueMid,Spec.At});
	}
}

void FS47MidnightStation::FState::StepUvClues()
{
	const bool bUv=IsValid(M) && M->Night && M->Night->Flashlight && M->Night->Flashlight->IsUvLit();
	const bool bBulb=UpgradesOn() && (ShopUpgradesMask & 8)!=0;
	const FVector Eye=bUv && IsValid(M->Player) ? M->Player->EyeUE() : FVector::ZeroVector;
	const FVector Forward=bUv && IsValid(M->Player) ? M->Player->ForwardUE() : FVector::ForwardVector;
	for(const FUvClue& Clue:UvClues)
	{
		UStaticMeshComponent* C=Clue.Mesh.Get();
		if(!C) continue;
		const FVector Delta=S47Three::ToUE(Clue.Aim)-Eye;
		const double Dist=Delta.Size();
		const double Dot=Dist>1. ? FVector::DotProduct(Delta/Dist,Forward) : 0.;
		const double Reveal=FS47MidnightStation::ComputeUvNoteReveal(bUv,Dist,Dot,bBulb);
		const bool bShow=Reveal>0.02;
		if(auto* Mid=Clue.Mat.Get()) Mid->SetScalarParameterValue(TEXT("Reveal"),float(Reveal));
		if(C->GetVisibleFlag()!=bShow) C->SetVisibility(bShow);
	}
}

void FS47MidnightStation::FState::InstallDeskRadio()
{
	if(!IsValid(M) || !M->Web) return;
	if(auto* RadioMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_DeskRadio.SM_CalicheLift_DeskRadio"),nullptr,LOAD_NoWarn|LOAD_Quiet))
	{
		auto* C=Component<UStaticMeshComponent>(M->Web);
		C->SetStaticMesh(RadioMesh);
		C->SetWorldLocationAndRotation(S47Three::ToUE(7979.58,ShopFloor+0.950,2071.15),FRotator(0.,90.,0.));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(true);
		DeskRadioMesh=C;
	}
	if(DeskRadioOn() && M->Radio)
	{
		DeskRadioReceiver=M->Radio->Receiver({0.42,1.8});
		DeskRadioReceiver->Pos=DeskRadioMark.Aim;
		DeskRadioReceiver->Set(true,TEXT("caliche"));
		RadioDriftClock=12.;
	}
}

bool FS47MidnightStation::FState::CycleRadio()
{
	if(!DeskRadioOn()) return false;
	if(!DeskRadioReceiver && IsValid(M) && M->Radio)
	{
		DeskRadioReceiver=M->Radio->Receiver({0.42,1.8});
		DeskRadioReceiver->Pos=DeskRadioMark.Aim;
	}
	if(!DeskRadioReceiver) return false;
	bool bNextOn=false;
	const FString Next=FS47MidnightStation::NextRadioStation(DeskRadioReceiver->Station,DeskRadioReceiver->bOn,bNextOn);
	DeskRadioReceiver->Set(bNextOn,Next.IsEmpty()?DeskRadioReceiver->Station:Next);
	if(M->Audio) M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.55f,.At=DeskRadioMark.Aim});
	if(!bNextOn) Say(TEXT("Counter radio switched off."));
	else if(Next==TEXT("caliche")) Say(TEXT("Tuned to 1420 AM — Caliche Night Line."));
	else if(Next==TEXT("roswell")) Say(TEXT("Tuned to 1230 AM — Roswell Night Dispatch."));
	else Say(TEXT("Tuned to 1090 AM — dry static and five-figure tones."));
	return true;
}

void FS47MidnightStation::FState::StepDeskRadio(double Dt, bool bTalking)
{
	if(!DeskRadioReceiver) return;
	if(!DeskRadioOn()) { DeskRadioReceiver->Set(false); return; }
	DeskRadioReceiver->Power=CircuitOut ? 0. : (PatronUvCopy && Visitor==EVisitor::Waiting ? .85 : 1.);
	DeskRadioReceiver->Muffle=bTalking ? .78 : (Threats>0 ? .22 : 0.);
	if(!CircuitOut && DeskRadioReceiver->bOn && ((PatronUvCopy && Visitor==EVisitor::Waiting) || Threats>0))
	{
		if((RadioDriftClock-=Dt)<=0.)
		{
			RadioDriftClock=Threats>0 ? 8.5 : 11.5;
			DeskRadioReceiver->Drift(1.4,.58);
		}
	}
	else RadioDriftClock=FMath::Max(RadioDriftClock,PatronUvCopy?2.5:10.);
}

void FS47MidnightStation::FState::StepPatronUvAndTells(double Dt)
{
	const bool bAtTill=(Visitor==EVisitor::Waiting) && (Patron.Root.IsValid() || Patron.Static.IsValid());
	const bool bUvLit=IsValid(M) && M->Night && M->Night->Flashlight && M->Night->Flashlight->IsUvLit();
	bool bFocus=false;
	if(bAtTill && IsValid(M) && IsValid(M->Player))
		bFocus=FVector2D::Distance(XZ(M->Player->Pos),Patron.At)<=3.4 && AimHitsFigure(Patron,nullptr,360.);
	const bool bWantSheen=PatronUvCopy && bAtTill && bUvLit && bFocus && UvTellsOn();
	PatronUvSheenActive=bWantSheen;
	if(bWantSheen && !PatronUvMarks[0].IsValid() && IsValid(M) && M->Web)
	{
		if(auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")); auto* Base=Asset<UMaterialInterface>(TEXT("/Game/Web/Base/M_Web_Lit_Opaque")))
		{
			auto* SheenMat=UMaterialInstanceDynamic::Create(Base,M->Web);
			SheenMat->SetVectorParameterValue(TEXT("Color"),FLinearColor(.08f,.38f,.26f));
			SheenMat->SetVectorParameterValue(TEXT("Emissive"),FLinearColor(.16f,.98f,.68f));
			SheenMat->SetScalarParameterValue(TEXT("EmissivePower"),3.2f);
			for(int32 I=0; I<2; ++I)
			{
				auto* C=Component<UStaticMeshComponent>(M->Web);
				C->SetStaticMesh(Sphere); C->SetMaterial(0,SheenMat);
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetCastShadow(false); C->bAffectDynamicIndirectLighting=false;
				PatronUvMarks[I]=C;
			}
		}
	}
	for(int32 I=0; I<2; ++I)
	{
		UStaticMeshComponent* C=PatronUvMarks[I].Get();
		if(!C) continue;
		if(bWantSheen)
		{
			static const FName HeadBone(TEXT("head"));
			const double Floor=M->Player->GroundAt(Patron.At.X,Patron.At.Y,ShopFloor);
			FVector BaseLoc=S47Three::ToUE(Patron.At.X,Floor+1.38,Patron.At.Y);
			if(Patron.Rig && Patron.Rig->Mesh.IsValid() && Patron.Rig->Mesh->GetBoneIndex(HeadBone)!=INDEX_NONE)
				BaseLoc=Patron.Rig->Mesh->GetBoneLocationByName(HeadBone,EBoneSpaces::WorldSpace)+FVector(0.,0.,-14.);
			const FRotator Rot(0.,Patron.Yaw-90.,0.);
			const FVector Side=Rot.RotateVector(FVector(I==0?-5.5:5.5,7.5,I==0?2.:-3.));
			C->SetWorldLocation(BaseLoc+Side);
			C->SetWorldScale3D(I==0 ? FVector(.032,.018,.012) : FVector(.024,.014,.010));
		}
		if(C->GetVisibleFlag()!=bWantSheen) C->SetVisibility(bWantSheen);
	}
	if(PatronUvCopy && bAtTill)
	{
		CopyTellClock+=Dt;
		// Subtle unblinking downward stare & faint ceiling/counter tell every ~9s while copy stands at counter
		Patron.HeadPitch=-0.04+0.03*FMath::Sin(CopyTellClock*0.7);
	}
	else CopyTellClock=0.;
}

int32 FS47MidnightStation::FState::UvClueInView() const
{
	if((!FS47MidnightStation::UvTellsOn()) || !IsValid(M) || !IsValid(M->Player) || !M->Night || !M->Night->Flashlight || !M->Night->Flashlight->IsUvLit())
		return INDEX_NONE;
	const bool bBulb=UpgradesOn() && (ShopUpgradesMask & 8)!=0;
	const double MaxDistSq=FMath::Square(bBulb ? 340. : 240.);
	const FVector Eye=M->Player->EyeUE(), Forward=M->Player->ForwardUE();
	int32 Best=INDEX_NONE; double BestDot=.90;
	for(int32 I=0;I<UvClues.Num();++I)
	{
		const FVector Delta=S47Three::ToUE(UvClues[I].Aim)-Eye;
		const double DistSq=Delta.SizeSquared();
		if(DistSq>MaxDistSq || DistSq<1.) continue;
		const double D=FVector::DotProduct(Delta.GetSafeNormal(),Forward);
		if(D>BestDot) { BestDot=D; Best=I; }
	}
	return Best;
}

void FS47MidnightStation::FState::PlaceMop()
{
	Mop=Component<USceneComponent>(M->Web.Get());
	const FVector Floor(IncidentMop.Aim.X,ShopFloor+.02,IncidentMop.Aim.Z);
	Mop->SetWorldLocation(S47Three::ToUE(Floor));
	MopHome=Mop->GetComponentTransform();
	const auto Part=[&](const TCHAR* Shape,const FVector& Offset,const FVector& Size,const TCHAR* Material)
	{
		if (auto* Mesh=Prop(Shape,Floor+Offset,Size,Material))
		{
			Mesh->AttachToComponent(Mop.Get(),FAttachmentTransformRules::KeepWorldTransform);
			MopParts.Add(Mesh);
		}
	};
	Part(TEXT("/Engine/BasicShapes/Cylinder"),{0,.055,0},{3,3,136},TEXT("/Game/Free/Town/gas_station/Materials/M_WoodTop"));
	Part(TEXT("/Engine/BasicShapes/Cylinder"),{0,.075,0},{6,6,9},TEXT("/Game/Free/Town/gas_station/Materials/M_Steel"));
	for (int32 Strand=-3; Strand<=3; ++Strand)
		Part(TEXT("/Engine/BasicShapes/Sphere"),{Strand*.027,0,0},{5,12,8},TEXT("/Game/Free/Town/gas_station/Materials/M_PaintCream"));
	// MODELS5 (s47.look.GasModels.Janitor): the modelled string mop (janitor_kit.json: pivot under its head, the handle up +Z) on the
	// same root, so it hangs, is carried and swings as the cubes did; at home in the tool rack's middle clip (7967.28, 2066.191),
	// 17 cm nearer the wall than the cubes' foot. The cubes are its old side.
	// INT-D321: not on the dress-only station (ONE-STATION Dress): there the back rooms' own hung mop (S47MidnightDressing::MakeRackMop,
	// DressJanitor in every mode) is the modelled one, and StepDressed hides these cubes while it shows: never two mops
	if (bDressOnly) return;
	MopSwap.Begin(M->Web.Get(),nullptr);
	if (UStaticMesh* Model=S47MidnightDressing::Mesh(TEXT("/Game/CalicheService/Lift/JanitorKit/SM_CalicheLift_JK_Mop")))
	{
		auto* C=NewObject<UStaticMeshComponent>(M->Web.Get());
		M->Web->AddInstanceComponent(C);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Model);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetupAttachment(Mop.Get());
		C->RegisterComponent();
		C->SetWorldLocationAndRotation(S47Three::ToUE(FVector(7967.28,ShopFloor,2066.191)),FRotator::ZeroRotator);
		MopModel=C;
		const int32 G=MopSwap.Group();
		MopSwap.New(G,C);
		for (const auto& Old:MopParts) if (Old.IsValid()) MopSwap.Old(G,Old.Get());
		MopSwap.Step();
	}
}

void FS47MidnightStation::FState::TintMop(bool bDirty)
{
	if(bDirty==bMopTinted) return;
	bMopTinted=bDirty;
	S47CalicheLift::SetMopWater(bDirty ? 1.f : 0.f); // MODELS5: the shop bucket's water (ShopKit) follows the mop water
	// MODELS5: the modelled mop (one slot, its atlas) darkened as a whole through the lift material's TextureTint
	if(MopModel.IsValid())
	{
		if(!MopModelTint.IsValid()) MopModelTint=MopModel->CreateDynamicMaterialInstance(0);
		if(auto* T=MopModelTint.Get()) T->SetVectorParameterValue(TEXT("TextureTint"),bDirty ? FLinearColor(.42f,.33f,.24f) : FLinearColor::White);
	}
	if(!MopDirt.IsValid())
		if(auto* Base=Asset<UMaterialInterface>(TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque")))
		{
			auto* D=UMaterialInstanceDynamic::Create(Base,M->Web.Get());
			D->SetVectorParameterValue(TEXT("Color"),FLinearColor(.17f,.05f,.04f));
			D->SetVectorParameterValue(TEXT("Emissive"),FLinearColor::Black);
			D->SetScalarParameterValue(TEXT("EmissivePower"),0.f);
			MopDirt=D;
		}
	for(int32 I=2;I<MopParts.Num();++I) if(auto* Mesh=Cast<UStaticMeshComponent>(MopParts[I].Get()))
	{
		if(bDirty && MopDirt.IsValid()) Mesh->SetMaterial(0,MopDirt.Get());
		// back to the strands' own material by its path, as PlaceMop gives it (a loaded asset, kept by the component)
		else if(!bDirty) if(auto* CleanMat=Asset<UMaterialInterface>(TEXT("/Game/Free/Town/gas_station/Materials/M_PaintCream"))) Mesh->SetMaterial(0,CleanMat);
	}
}

bool FS47MidnightStation::FState::UseMopRack()
{
	if (!Mop.IsValid() || !Faces(IncidentMop)) return false;
	if (Hand==EHand::Mop)
	{
		Mop->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Mop->SetWorldTransform(MopHome);
		Hand=EHand::Empty;
		WipeSeconds=0.;
		return true;
	}
	if (Hand!=EHand::Empty) return false;
	auto* Camera=M->Player->FindComponentByClass<UCameraComponent>();
	if (!Camera) return false;
	Carry(EHand::Mop);
	Mop->AttachToComponent(Camera,FAttachmentTransformRules::KeepWorldTransform);
	Mop->SetRelativeLocationAndRotation(FVector(78,27,-58),FRotator(20,0,20));
	return true;
}

void FS47MidnightStation::FState::DropBrokenStock(bool bAlien)
{
	++Incidents;
	WipeSeconds=0.;
	const FVector Floor(IncidentParcel.Aim.X,ShopFloor+.014,IncidentParcel.Aim.Z);
	if (Debris.IsEmpty())
	{
		if (auto* Torn=Prop(TEXT("/Game/Licensed/CosmosShop/CoffeeShop/Meshes/SM_Box_02"),Floor,{15,10,6}))
		{
			Torn->SetWorldRotation(FRotator(0,-28,0));
			Debris.Add(Torn);
		}
		if (auto* Cup=Prop(TEXT("/Game/Free/Office/retro_office_props/StaticMeshes/retro_office_props_Cup"),
			Floor+FVector(.16,.06,-.04),{8,8,12}))
		{
			Cup->SetWorldRotation(FRotator(-80,25,0));
			Debris.Add(Cup);
		}
	}
	// Leave the mess on the customer side until the player mops it up (D327 glossy wet ichor / venous spill).
	const TCHAR* FallbackMat=bAlien ? TEXT("/Game/Free/Town/gas_station/Materials/M_HoseGreen") :
		TEXT("/Game/Free/Town/gas_station/Materials/M_PaintRed");
	UMaterialInterface* SpillMat=nullptr;
	if (UMaterialInterface* LitBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Web/Base/M_Web_Lit_Opaque.M_Web_Lit_Opaque"),nullptr,LOAD_NoWarn|LOAD_Quiet))
		if (auto* Mid=UMaterialInstanceDynamic::Create(LitBase,M))
		{
			Mid->SetVectorParameterValue(TEXT("Color"),bAlien ? FLinearColor(.012f,.042f,.012f,1.f) : FLinearColor(.095f,.008f,.006f,1.f));
			Mid->SetScalarParameterValue(TEXT("Roughness"),.05f);
			Mid->SetScalarParameterValue(TEXT("Specular"),.90f);
			Mid->SetScalarParameterValue(TEXT("NativeLighting"),1.f);
			SpillMat=Mid;
		}
	const FVector Splash(IncidentSpill.Aim.X,ShopFloor+.009,IncidentSpill.Aim.Z);
	FRandomStream Pattern(319+Incidents);
	for (int32 I=0; I<9; ++I)
	{
		const FVector Offset=I==0 ? FVector::ZeroVector : FVector(Pattern.FRandRange(-.35,.32),I*.0003,Pattern.FRandRange(-.26,.28));
		const FVector Size=I==0 ? FVector(37,26,.8) : FVector(Pattern.FRandRange(3,22),Pattern.FRandRange(3,15),.7);
		if (auto* Pool=Prop(TEXT("/Engine/BasicShapes/Sphere"),Splash+Offset,Size,SpillMat ? nullptr : FallbackMat))
		{
			if (SpillMat) Pool->SetMaterial(0,SpillMat);
			Pool->SetWorldRotation(FRotator(0,Pattern.FRandRange(-90,90),0));
			Pool->SetCastShadow(false);
			CheckoutStains.Add(Pool);
		}
	}
}

bool FS47MidnightStation::FState::CanReachBox(UStaticMeshComponent* Box,const FMark& Home) const
{
	// EASY-USE: a section carton the goods lift draws as its modelled carton is hidden in game itself (IsVisible() false), so once
	// set down d319 never offered it again; it is there while its own visible flag is
	const bool bEasy=FS47MidnightBackrooms::EasyUse();
	if (!Box || !(Box->IsVisible() || (bEasy && Box->GetVisibleFlag() && Box->ComponentHasTag(S47CalicheLift::HiddenOldTag())))) return false;
	if (!LooseBoxes.Contains(TWeakObjectPtr<UStaticMeshComponent>(Box))) return Faces(Home);
	const FVector Eye=M->Player->EyeUE(), Target=Box->Bounds.Origin;
	const FVector Delta=Target-Eye;
	FHitResult Hit;
	if (bEasy) // EASY-USE: a little further, a wider angle, and a surface touching the box (the floor, a shelf it leans on) is no wall
		return Delta.SizeSquared()<=FMath::Square(EasyBoxReachCm) &&
			FVector::DotProduct(Delta.GetSafeNormal(),M->Player->ForwardUE())>EasyBoxDot &&
			// the 22 cm only for what the box stands on (an up-facing surface) or the box itself: never a door leaf or a wall
			(!VisibleHit(Eye,Target,Hit,true) || (Hit.Distance+EasyBoxSlackCm>=Delta.Size() && (Hit.ImpactNormal.Z>.7 || Hit.GetComponent()==Box)));
	return Delta.SizeSquared()<=FMath::Square(245.) &&
		FVector::DotProduct(Delta.GetSafeNormal(),M->Player->ForwardUE())>.935 &&
		!VisibleHit(Eye,Target,Hit,true);
}

bool FS47MidnightStation::FState::SetBoxDown()
{
	UStaticMeshComponent* Box=HeldBox();
	if (!Box) return false;
	const FVector Forward=M->Player->ForwardUE();
	const FVector2D Along=FVector2D(Forward.X,Forward.Y).GetSafeNormal();
	const FVector2D Standing=XZ(M->Player->Pos);
	const double Level=M->Player->FloorY;
	const FRotator Flat(0,FMath::RadiansToDegrees(FMath::Atan2(Along.Y,Along.X)),0);
	FTransform Rest(Flat,FVector::ZeroVector,Box->GetComponentScale());
	const FBox Local=Box->GetStaticMesh()->GetBoundingBox().TransformBy(Rest);
	const auto Put=[&](const TCHAR* Said)
	{
		Box->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Box->SetWorldTransform(Rest);
		LooseBoxes.Add(TWeakObjectPtr<UStaticMeshComponent>(Box));
		const bool bBag=Hand==EHand::TrashBag;
		if(bBag)
		{
			Waste=EWaste::Parked;
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche waste: tied bag set down"));
		}
		Hand=EHand::Empty;
		HeldGrocery=INDEX_NONE;
		Say(Said ? FString(Said) : bBag ? FString(TEXT("Trash bag set down. Look at it to pick it up again.")) : FString(TEXT("Box set down. Look at it and use to pick it up again.")));
		return true;
	};
	// EASY-USE (s47.caliche.EasyUse): when no floor ahead is clear (a shelf, a wall, a shut door, a car's block, another box), the
	// same checks at .32 and .15 m and where the clerk stands; d319 said "Face a clear bit of floor" and kept it in the hands
	const bool bEasy=FS47MidnightBackrooms::EasyUse();
	for (const double Distance : {.90,.72,.58,-.32,-.15,-.001})
	{
		if (Distance<0. && !bEasy) break;
		const bool bFeet=Distance<0.;
		const FVector2D Mark=Standing+Along*FMath::Abs(Distance);
		if (!M->Player->Walkable(Mark.X,Mark.Y)) continue;
		const double Floor=M->Player->GroundAt(Mark.X,Mark.Y,Level);
		if (FMath::Abs(Floor-Level)>.35) continue;
		const FVector Ground=S47Three::ToUE(Mark.X,Floor+.015,Mark.Y);
		Rest.SetLocation(Ground-FVector(Local.GetCenter().X,Local.GetCenter().Y,Local.Min.Z));
		const FBox Footprint=Local.ShiftBy(Rest.GetLocation());
		const auto OverlapsWall=[&](const FS47Rect& R)
		{
			return R.bEnabled && Floor>=R.MinY && Floor<=R.MaxY &&
				Footprint.Min.X<R.MaxX*100. && Footprint.Max.X>R.MinX*100. &&
				Footprint.Min.Y<R.MaxZ*100. && Footprint.Max.Y>R.MinZ*100.;
		};
		if (M->Web->Colliders().ContainsByPredicate(OverlapsWall)) continue;
		FHitResult Hit;
		if (VisibleHit(M->Player->EyeUE(),Footprint.GetCenter(),Hit,true)) continue;
		bool bOnAnotherBox=false;
		for (const auto Other : LooseBoxes)
			if (Other.IsValid() && Other->Bounds.GetBox().Intersect(Footprint)) bOnAnotherBox=true;
		if (bOnAnotherBox) continue;
		if (!bFeet) return Put(nullptr);
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: easy use: load set down at the clerk's feet at %.2f,%.2f (no clear floor ahead)"),Mark.X,Mark.Y);
		return Put(Hand==EHand::TrashBag ? TEXT("Trash bag set down at your feet.") : TEXT("Box set down at your feet."));
	}
	Say(TEXT("Face a clear bit of floor to set down your load."));
	return true;
}

bool FS47MidnightStation::FState::BetterAimedInteractionBeatsWaste(const FVector& WasteTargetUE) const
{
	if(Hand!=EHand::Empty) return false;
	const FVector EyeUE=M->Player->EyeUE(), ForwardUE=M->Player->ForwardUE();
	auto Beats=[&](const FVector& TargetUE)
	{
		return WasteCandidateBeaten(EyeUE,ForwardUE,WasteTargetUE,true,TargetUE);
	};
	auto MarkBeats=[&](const FMark& TargetMark)
	{
		return Beats(S47Three::ToUE(Aim(TargetMark))) && Faces(TargetMark);
	};
	if(CartonInReach() && Beats(BoxAimUE(Cast<UStaticMeshComponent>(Carton.Get()),Marks[1]))) return true;
	if(CanReachBox(FleetBox.Get(),WholesaleShelf) && Beats(BoxAimUE(FleetBox.Get(),WholesaleShelf))) return true;
	if(bUnpacking)
	{
		const int32 Row=ShelfInReach();
		if(Row!=INDEX_NONE && Beats(ShelfRailNearestUE(StockDisplay[Row],EyeUE,ForwardUE))) return true;
	}
	if(SectionWorkOpen())
	{
		double SectionDot=0.;
		if(SectionCartonInReach(&SectionDot)!=INDEX_NONE && SectionDot>AimDotUE(EyeUE,ForwardUE,WasteTargetUE)) return true;
	}
	if(const int32 GroceryRow=GroceryInReach(); GroceryRow!=INDEX_NONE
		&& Beats(BoxAimUE(GroceryBoxes[GroceryRow].Get(),GroceryDrops[GroceryRow]))) return true;
	if(const int32 Bin=BinInReach(); Bin!=INDEX_NONE && !SectionCartonBeatsBin(Bin)
		&& Beats(S47Three::ToUE(StockBins[Bin].Aim))) return true;
	if(RosterNight>=5 && SlipSigned && !CrateShelved && SupplyCrate.IsValid()
		&& CanReachBox(SupplyCrate.Get(),DeliverySlip) && Beats(BoxAimUE(SupplyCrate.Get(),DeliverySlip))) return true;
	if(!SlipSigned && SupplyPaper.IsValid() && MarkBeats(DeliverySlip)) return true;
	if(Incidents>DisposedIncidents && MarkBeats(IncidentParcel)) return true;
	if(Mop.IsValid() && MarkBeats(IncidentMop)) return true;
	if(!Binned && MarkBeats(Marks[4])) return true;
	if(!Clean && MarkBeats(Marks[3])) return true;
	if(BrokenDoor!=1 && MarkBeats(Marks[7])) return true;
	if(BrokenDoor!=0 && Visitor==EVisitor::Away && MarkBeats(Marks[6])) return true;
	if(DeskRadioOn() && MarkBeats(DeskRadioMark)) return true;
	if(const int32 UvIdx=UvClueInView(); UvIdx!=INDEX_NONE && Beats(S47Three::ToUE(UvClues[UvIdx].Aim))) return true;
	if(CircuitOut && MarkBeats(Breaker)) return true;
	if((Pump==EPump::Parked || Pump==EPump::Filling || Pump==EPump::Paid) && MarkBeats(PumpMark())) return true;
	if(PlatePanel.IsValid() && (Pump==EPump::Parked || Pump==EPump::Filling || Pump==EPump::Paid) && MarkBeats(PlateMark())) return true;
	if(const FMark* Site=SensorInteraction(); Site && Beats(S47Three::ToUE(Aim(*Site)))) return true;
	return false;
}

FS47MidnightStation::FState::EWasteUse FS47MidnightStation::FState::WasteUse(bool bHandsFree) const
{
	if(Threats || Caught) return EWasteUse::None;
	if(bHandsFree && Waste==EWaste::Full)
	{
		const FVector BinUE=S47Three::ToUE(Aim(Marks[5]));
		return Faces(Marks[5])
			? ResolveShopWasteUse(M->Player->EyeUE(),M->Player->ForwardUE(),true,Waste,true,BinUE,BetterAimedInteractionBeatsWaste(BinUE))
			: EWasteUse::None;
	}
	if(bHandsFree && Waste==EWaste::Parked)
	{
		const FVector BagUE=BoxAimUE(ShopBag.Get(),Marks[5]);
		return CanReachBox(ShopBag.Get(),Marks[5])
			? ResolveShopWasteUse(M->Player->EyeUE(),M->Player->ForwardUE(),true,Waste,true,BagUE,BetterAimedInteractionBeatsWaste(BagUE))
			: EWasteUse::None;
	}
	if(Hand!=EHand::TrashBag || !YardLid.IsValid() || BinVisit==EBin::Rattling || BinVisit==EBin::Open || BinClimb>0.)
		return EWasteUse::None;
	return BinPointed(M->Player->EyeUE(),M->Player->ForwardUE(),AtBin(.42,.95,0),.91,235.)
		? EWasteUse::Throw : EWasteUse::None;
}

bool FS47MidnightStation::FState::UseWaste(EWasteUse Action)
{
	if(Action==EWasteUse::None) return false;
	if(Action==EWasteUse::Throw)
	{
		if(!ShopBag.IsValid()) return false;
		TossOrigin=ShopBag->GetComponentLocation();
		ShopBag->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Hand=EHand::Empty; Waste=EWaste::Tossing; TossTime=0.;
		if(M->Audio) M->Audio->Play(TEXT("door_metal"),.30f,S47Three::ToUE(AtBin(0,.96,0)),.88f);
		return true;
	}
	if(Action==EWasteUse::Tie && !ShopBag.IsValid())
	{
		const FVector Rim=Marks[5].Aim;
		const auto* Finish=TEXT("/Game/Free/Town/gas_station/Materials/M_TrashBag");
		const TCHAR* SackAsset = S47CalicheLift::Wanted(S47CalicheLift::EObject::Checkout) ? Asset<UStaticMesh>(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_WasteSack")) != nullptr ? TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_WasteSack") : nullptr : nullptr;
		if (SackAsset)
		{
			ShopBag = Prop(SackAsset, Rim - FVector(0., .35, 0.), {36, 34, 38});
		}
		else
		{
			ShopBag=Prop(TEXT("/Engine/BasicShapes/Sphere"),Rim-FVector(0.,.35,0.),{36,34,38},Finish);
			BagKnot=Prop(TEXT("/Engine/BasicShapes/Sphere"),Rim+FVector(0.,.018,0.),{10,5,7},Finish);
			if(ShopBag.IsValid() && BagKnot.IsValid())
			{
				BagKnot->AddWorldRotation(FRotator(12.,32.,-15.));
				BagKnot->AttachToComponent(ShopBag.Get(),FAttachmentTransformRules::KeepWorldTransform);
			}
		}
	}
	if(!LiftBox(ShopBag.Get(),EHand::TrashBag,{61,24,-31},FRotator(0,0,-10))) return false;
	Waste=EWaste::Carried;
	if(Action==EWasteUse::Tie)
	{
		DrawShopLiner();
		if(M->Audio) M->Audio->Sfx(TEXT("paper0"),FS47Sound{.Gain=.33f,.Rate=.79f,.At=Marks[5].Aim});
		Say(TEXT("Bag tied. Take it to the blue refuse container on the pump side."));
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche waste: liner tied and carried"));
	}
	else UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche waste: tied bag lifted from floor"));
	return true;
}

void FS47MidnightStation::FState::StepBagToss(double Dt)
{
	TossTime+=Dt;
	const double T=FMath::Clamp((TossTime-.35)/.46,0.,1.);
	const FVector Target=S47Three::ToUE(AtBin(.05,.32,0));
	if(ShopBag.IsValid())
		ShopBag->SetWorldLocation(FMath::Lerp(TossOrigin,Target,T)+FVector(0.,0.,118.*FMath::Sin(UE_PI*T)));
	if(T<1.) return;
	if(BagKnot.IsValid()) BagKnot->DestroyComponent();
	if(ShopBag.IsValid()) ShopBag->DestroyComponent();
	Waste=EWaste::Disposed;
	if(M->Audio) M->Audio->Sfx(TEXT("metalTap"),FS47Sound{.Gain=.43f,.Rate=.58f,.At=AtBin(0,.35,0)});
	Say(TEXT("Trash in the outdoor container. Fresh liner in the shop."));
	UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche waste: bag landed in pump-side container"));
}

void FS47MidnightStation::FState::CarryWasteSack()
{
	RemoveDebris();
	Carry(EHand::IncidentSack);
	CarriedIncidents=Incidents-DisposedIncidents;
	if (auto* Camera=M->Player->FindComponentByClass<UCameraComponent>())
	{
		const bool bUseSack = S47CalicheLift::Wanted(S47CalicheLift::EObject::Checkout) && Asset<UStaticMesh>(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_WasteSack")) != nullptr;
		HeldWasteSack = bUseSack
			? Prop(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_WasteSack"), IncidentParcel.Aim, {25, 20, 34})
			: Prop(TEXT("/Engine/BasicShapes/Sphere"), IncidentParcel.Aim, {25, 20, 34}, TEXT("/Game/Free/Town/gas_station/Materials/M_TrashBag"));
		if(HeldWasteSack.IsValid())
		{
			HeldWasteSack->AttachToComponent(Camera,FAttachmentTransformRules::KeepWorldTransform);
			HeldWasteSack->SetRelativeLocationAndRotation(FVector(58,-32, bUseSack ? -45 : -28), FRotator(0,0,-15));
			HeldWasteSack->SetCastShadow(false);
		}
	}
}

FVector FS47MidnightStation::FState::Aim(const FMark& P) const
{
	FVector A=P.Aim;
	if (&P==&Marks[3]) A.Y=SpillSurface+.022;
	if (&P==&Vent) A.Y=M->Player->GroundAt(VentPocket.X,VentPocket.Y,4.7)+.7;
	if(&P==&SensorFront || &P==&SensorBay) A.Y=M->Player->GroundAt(A.X,A.Z,5.3)+.09;
	for (const FMark& Coin : TokenMarks) if (&P==&Coin) { A.Y=M->Player->GroundAt(A.X,A.Z,A.Y)+.025; return A; }
	if (&P==&MorningRide) A.Y=M->Player->GroundAt(A.X,A.Z,4.5)+1.35;
	for (const auto& Drop:GroceryDrops) if (&P==&Drop) { A.Y=M->Player->GroundAt(A.X,A.Z,5.3)+GroceryGrip; return A; }
	if (&P==&DeliverySlip || &P==&ReliefMark)
		A.Y=M->Player->GroundAt(A.X,A.Z,5.3)+(&P==&DeliverySlip?.54:1.4);
	if (&P==&Marks[9] || &P==&Marks[10]) A.Y=M->Player->GroundAt(A.X,A.Z,4.7)+.99;
	if (&P==&PlateMarks[0] || &P==&PlateMarks[1]) A.Y=M->Player->GroundAt(CarX(),ParkZ,4.7)+.68;
	return A;
}

bool FS47MidnightStation::FState::Faces(const FMark& P) const
{
	const FVector Eye=M->Player->EyeUE(), Target=S47Three::ToUE(Aim(P));
	const FVector Delta=Target-Eye;
	const double Dot=AimDotUE(Eye,M->Player->ForwardUE(),Target);
	const bool Near=Delta.SizeSquared()<=FMath::Square(FaceReachCm);
	const bool TraceSpill=&P==&Marks[3] && FVector2D::Distance(XZ(M->Player->Pos),XZ(P.Aim))<2.1
		&& FParse::Param(FCommandLine::Get(),TEXT("S47MidnightTest")) && FPlatformTime::Seconds()-LastSpillTrace>4.;
	if((!Near || Dot<FaceMinDot) && !TraceSpill) return false;
	// A close item can be on furniture itself. Reject a wall/shelf well in front of it.
	FHitResult Hit;
	const bool Blocked=VisibleHit(Eye,Target,Hit) && Hit.Distance+38.<Delta.Size();
	if(TraceSpill)
	{
		LastSpillTrace=FPlatformTime::Seconds();
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche spill: floor %.2f apron %.2f eye %s target %s range %.2f dot %.3f hit %s at %.1f cm blocked %d"),
			M->Player->FloorY,Aim(P).Y,*S47Three::ToThree(Eye).ToString(),*S47Three::ToThree(Target).ToString(),Delta.Size()*.01,Dot,*GetNameSafe(Hit.GetComponent()),Hit.Distance,Blocked);
	}
	return Near && Dot>=FaceMinDot && !Blocked;
}

// MODEL-LIFT wave 2 (stock slice 2): a facing's slots on its modelled deck or shelf drawn with goods.json's unit for the product (only
// with Goods imported on the stripped station); its handle, INDEX_NONE when nothing is drawn. Old: what stands for the units today
// (the code's packages), hidden while the units show. Nothing here changes a count: SetCount draws what the game already says.
int32 FS47MidnightStation::FState::DrawGoods(const TCHAR* Product,bool bCooler,const S47CalicheLift::FShelfFit& Fit,bool bHalf,int32 Capacity,uint32 Seed,const TArray<USceneComponent*>& Old)
{
	if (!S47CalicheLift::Imported(S47CalicheLift::EObject::Goods)) return INDEX_NONE;
	const FString Unit=S47CalicheLift::GoodsUnitFor(Product,bCooler);
	TArray<S47CalicheLift::FGoodsSlot> Slots;
	FString Why;
	if (Unit.IsEmpty() || !S47CalicheLift::GoodsSlots(Unit,bCooler,Fit,bHalf,Capacity,Seed,Slots,Why))
	{
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47: caliche lift: Goods: %s on %s not drawn: %s"),Product,*Fit.Deck,Unit.IsEmpty() ? TEXT("goods.json has no unit for it") : *Why);
		return INDEX_NONE;
	}
	TArray<USceneComponent*> Made;
	const int32 Handle=Goods.Add(M->Web,Unit,Slots,Made);
	for (USceneComponent* C:Made) StockFixtures.Add(C);
	if (Handle==INDEX_NONE) return INDEX_NONE;
	for (USceneComponent* C:Old) { S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Goods,C); C->ComponentTags.AddUnique(OldGoodsTag()); }
	UE_LOG(LogS47MidnightStation,Display,TEXT("S47: caliche lift: Goods: %s as %d slots of %s on %s%s%s"),Product,Slots.Num(),*Unit,*Fit.Deck,Why.IsEmpty() ? TEXT("") : TEXT("; "),*Why);
	return Handle;
}

void FS47MidnightStation::FState::UpdateStockDisplay()
{
	for (int32 Row=0;Row<UE_ARRAY_COUNT(StockBins);++Row)
		for (int32 Unit=0;Unit<FS47MidnightRetail::BinCapacity;++Unit)
			if (BinUnits[Row][Unit].IsValid()) BinUnits[Row][Unit]->SetVisibility(Unit<Retail.Backstock(Row));
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
		for (int32 Unit=0; Unit<FS47MidnightRetail::RowCapacity; ++Unit)
			if (ShelfUnits[Row][Unit].IsValid()) ShelfUnits[Row][Unit]->SetVisibility(Unit<Retail.Stock(Row));
	for (int32 Row=0; Row<GroceryGoods.Num(); ++Row) Goods.SetCount(GroceryGoods[Row],Retail.Stock(Row));
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
		for (int32 Unit=0; Unit<UE_ARRAY_COUNT(ReserveUnits[Row]); ++Unit)
			if (ReserveUnits[Row][Unit].IsValid()) ReserveUnits[Row][Unit]->SetVisibility(Unit<Retail.ReserveStock(Row));
	if (CartonSample.IsValid()) CartonSample->DestroyComponent();
	if (bUnpacking)
	{
		CartonSample=StockPackage(Retail.NextRow(),OpenCartonFloor+FVector(0,.34,0));
	}
	if (PackingSlip.IsValid())
	{
		PackingSlip->SetVisibility(bUnpacking);
		if (bUnpacking) PackingSlip->SetText(FText::FromString(FString::Printf(TEXT("%d LEFT: %s"),Retail.Remaining(),StockProduct(Retail.NextRow()).Name)));
	}
	if (Carton.IsValid()) Carton->SetVisibility(Hand==EHand::Carton || bUnpacking || Retail.Remaining() || Retail.CanPackCarton());
}

void FS47MidnightStation::FState::InstallStockDisplay()
{
	for (int32 Row=0;Row<UE_ARRAY_COUNT(StockBins);++Row)
	{
		auto& Bin=StockBins[Row];
		if (!FS47MidnightStation::Anchor(Bin.Name,Bin.Stand,Bin.Aim)) continue;
		for (int32 Unit=0;Unit<FS47MidnightRetail::BinCapacity;++Unit)
		{
			const FVector At=Bin.Aim+FVector((Unit-2)*.17,0,-.01);
			BinUnits[Row][Unit]=StockPackage(Row,At);
			if (BinUnits[Row][Unit].IsValid()) StockFixtures.Add(BinUnits[Row][Unit].Get());
		}
	}
	// MODEL-LIFT (s47.look.GasModels.Gondola): only when the modelled gondolas are imported; the marks move while they show
	const bool bGondolaMarks=S47CalicheLift::Imported(S47CalicheLift::EObject::Gondola);
	GroceryGoods.Init(INDEX_NONE,FS47MidnightRetail::RowCount);
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
	{
		const FMark& Facing=StockDisplay[Row];
		const FVector Base=Facing.Aim-FVector(0,.065,0);
		const FVector Card=Base+FVector(.123,-.056,0.);
		auto* Rail=Prop(TEXT("/Engine/BasicShapes/Cube"),Card,{1.3,28.,6.8},
			TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBlueLift"));
		if(Rail) StockFixtures.Add(Rail);
		auto* Paper=Prop(TEXT("/Engine/BasicShapes/Cube"),Base+FVector(.130,-.050,0.),{.10,25.,5.6},
			TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper"));
		if(Paper) StockFixtures.Add(Paper);
		auto* Price=Component<UTextRenderComponent>(M->Web);
		Price->SetWorldLocationAndRotation(S47Three::ToUE(Base+FVector(.133,-.022,0)),FRotator(0,0,0));
		Price->SetHorizontalAlignment(EHTA_Center); Price->SetVerticalAlignment(EVRTA_TextCenter); Price->SetWorldSize(2.65f);
		Price->SetTextRenderColor(FColor(33,37,38)); Price->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		const FString Label=Row==0 ? TEXT("CALICHE COLA") : Row==2 ? TEXT("AA BATTERIES") : FString(StockProduct(Row).Name).ToUpper();
		const int32 Cents=StockProduct(Row).Cents;
		Price->SetText(FText::FromString(FString::Printf(TEXT("%s\n$%d.%02d"),*Label,Cents/100,Cents%100)));
		StockFixtures.Add(Price);
		const FRotator TowardAisle(0.,90.,0.);
		for (int32 Unit=0; Unit<FS47MidnightRetail::RowCapacity; ++Unit)
		{
			const FVector At=Base+FVector(0,0,(Unit-1)*.215);
			auto* Package=StockPackage(Row,At);
			if(Package)
			{
				const FVector Pivot=S47Three::ToUE(At);
				Package->SetWorldLocationAndRotation(Pivot+TowardAisle.RotateVector(Package->GetComponentLocation()-Pivot),TowardAisle);
			}
			ShelfUnits[Row][Unit]=Package;
		}
		// MODEL-LIFT: on gondola C's modelled east cap the holder's back sits on the deck's price strip and the cans' fronts on the
		// facing line (the interaction mark, Facing.Aim, stays)
		S47CalicheLift::FShelfFit Fit;
		if(bGondolaMarks && S47CalicheLift::FitGondolaCap(Facing.Aim.Z,0.,Base.Y-ShopFloor,.14,Fit))
		{
			const FVector Holder(Fit.HolderX-(Base.X+.123),ShopFloor+Fit.DeckUp-Base.Y,Fit.Across);
			for(USceneComponent* Part:{static_cast<USceneComponent*>(Rail),static_cast<USceneComponent*>(Paper),static_cast<USceneComponent*>(Price)})
				LiftMark(S47CalicheLift::EObject::Gondola,Part,Holder);
			const double Front=Fit.FrontX-StockProduct(Row).SizeCm.Y*.005-Base.X;
			for (int32 Unit=0; Unit<FS47MidnightRetail::RowCapacity; ++Unit)
				LiftMark(S47CalicheLift::EObject::Gondola,ShelfUnits[Row][Unit].Get(),FVector(Front,Holder.Y,Holder.Z));
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47: caliche lift: stock display row %d on %s at %.2f (was %.2f), holder %+.1f cm, goods %+.1f cm toward the aisle"),
				Row,*Fit.Deck,Fit.DeckUp,Base.Y-ShopFloor,Holder.X*100.,Front*100.);
			// MODEL-LIFT wave 2 (.Goods): the row's count as modelled units on the same deck; today's packages are the old look
			TArray<USceneComponent*> Old;
			for (int32 Unit=0; Unit<FS47MidnightRetail::RowCapacity; ++Unit) if (ShelfUnits[Row][Unit].IsValid()) Old.Add(ShelfUnits[Row][Unit].Get());
			GroceryGoods[Row]=DrawGoods(StockProduct(Row).Name,false,Fit,false,FS47MidnightRetail::RowCapacity,0x47C0u+uint32(Row),Old);
		}
	}
	// The second aisle has a finite set of the same products in its low reserve bin.
	const FVector ReserveBase(ReserveVisit.X+.56,ShopFloor,ReserveVisit.Y+.02);
	if (auto* Bin=Prop(TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox03"),ReserveBase,{56,34,42})) StockFixtures.Add(Bin);
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
		for (int32 Unit=0; Unit<UE_ARRAY_COUNT(ReserveUnits[Row]); ++Unit)
			ReserveUnits[Row][Unit]=StockPackage(Row,ReserveBase+FVector((Row-1)*.17,.42,(Unit-1)*.15));
	PackingSlip=Component<UTextRenderComponent>(M->Web); StockFixtures.Add(PackingSlip.Get());
	PackingSlip->SetWorldLocationAndRotation(S47Three::ToUE(OpenCartonFloor+FVector(0,.38,-.14)),FRotator(0,0,0));
	PackingSlip->SetHorizontalAlignment(EHTA_Center); PackingSlip->SetWorldSize(2.9f);
	PackingSlip->SetTextRenderColor(FColor(245,225,170)); PackingSlip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	UpdateStockDisplay();
}

int32 FS47MidnightStation::FState::ShelfInReach() const
{
	const FVector Eye=M->Player->EyeUE(), Forward=M->Player->ForwardUE();
	int32 Closest=INDEX_NONE;
	double Best=.979;
	for (int32 Row=0; Row<UE_ARRAY_COUNT(StockDisplay); ++Row)
	{
		const FMark& Mark=StockDisplay[Row];
		if (!Faces(Mark)) continue;
		// Select the whole width of the rail, including visibly empty positions.
		const FVector Nearest=ShelfRailNearestUE(Mark,Eye,Forward);
		const double Dot=AimDotUE(Eye,Forward,Nearest);
		if (Dot>Best) { Closest=Row; Best=Dot; }
	}
	return Closest;
}

void FS47MidnightStation::FState::ShelvePack(int32 Row)
{
	const FString Product=StockProduct(Retail.NextRow()).Name;
	if (!Retail.Place(Row))
	{
		Say(FString::Printf(TEXT("This row is marked %s. Look for the %s label."),StockProduct(Row).Name,*Product));
		return;
	}
	if (M->Audio) M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.27f,.At=StockDisplay[Row].Aim});
	if (!Retail.Remaining())
	{
		bUnpacking=false;
		if (Carton.IsValid()) Carton->SetWorldTransform(CartonHome);
		Say(TEXT("Carton empty. Stock sheet signed."));
	}
	else Say(FString::Printf(TEXT("%s shelved. Next in carton: %s (%d left)."),*Product,StockProduct(Retail.NextRow()).Name,Retail.Remaining()));
	UpdateStockDisplay();
}

void FS47MidnightStation::FState::InstallSections()
{
	if (bSectionsBuilt || !FS47MidnightShelves::Enabled()) return;
	bSectionsBuilt=true;
	const bool bUnits=WholeShopUnitsOn();
	// MODEL-LIFT: the marks follow the modelled gondola caps and cooler only where those are imported, and only while they show
	const bool bGondolaMarks=S47CalicheLift::Imported(S47CalicheLift::EObject::Gondola), bCoolerMarks=S47CalicheLift::Imported(S47CalicheLift::EObject::Cooler);
	int32 NLifted=0;
	SectionGoods.Init(INDEX_NONE,FS47MidnightShelves::FacingCount);
	for (int32 F=0; F<FS47MidnightShelves::FacingCount; ++F)
	{
		const auto& Facing=FS47MidnightShelves::Facings[F];
		const int32 Section=Facing.Section;
		const bool bNorth=SectionFacesNorth(Section), bHalf=FacingSpots[F].Across!=0.;
		const double Width=bHalf ? 18. : 28.;
		const FVector Base=FacingBase(F);
		// The same blue price rail and paper strip as the grocery endcap, with the facing's count on the paper.
		auto* Rail=Prop(TEXT("/Engine/BasicShapes/Cube"),Base+SectionOut(Section,.123)+FVector(0,-.056,0),
			bNorth ? FVector(Width,1.3,6.8) : FVector(1.3,Width,6.8),TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBlueLift"));
		if(Rail) StockFixtures.Add(Rail);
		auto* Paper=Prop(TEXT("/Engine/BasicShapes/Cube"),Base+SectionOut(Section,.130)+FVector(0,-.050,0),
			bNorth ? FVector(Width-3.,.10,5.6) : FVector(.10,Width-3.,5.6),TEXT("/Game/ArchiveProps/Materials/M_ArchiveProps_Paper"));
		if(Paper) StockFixtures.Add(Paper);
		auto* Tag=Component<UTextRenderComponent>(M->Web);
		Tag->SetWorldLocationAndRotation(S47Three::ToUE(Base+SectionOut(Section,.133)+FVector(0,-.022,0)),FRotator(0,bNorth ? 90 : 0,0));
		Tag->SetHorizontalAlignment(EHTA_Center); Tag->SetVerticalAlignment(EVRTA_TextCenter); Tag->SetWorldSize(bHalf ? 2.1f : 2.5f);
		Tag->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SectionTags[F]=Tag; StockFixtures.Add(Tag);
		const FS47SaleProduct& Item=S47Products::Get(Facing.Product);
		if (bUnits)
		{
			const double Pitch=(Item.SizeCm.X+1.5)*.01;
			const FRotator TowardAisle(0.,bNorth ? 180. : 90.,0.);
			for (int32 Unit=0; Unit<Facing.Capacity; ++Unit)
			{
				const FVector At=Base+SectionAcross(Section,(Unit-(Facing.Capacity-1)*.5)*Pitch);
				auto* Pack=Package(Facing.Product,At);
				if (!Pack) continue;
				const FVector Pivot=S47Three::ToUE(At);
				Pack->SetWorldLocationAndRotation(Pivot+TowardAisle.RotateVector(Pack->GetComponentLocation()-Pivot),TowardAisle);
				SectionUnits[F].Add(Pack); StockFixtures.Add(Pack);
			}
		}
		// MODEL-LIFT: on the snack and motor caps (gondola.json) and the cooler's wire shelves (cooler_wall.json): the deck's height, the
		// holder's back on the deck's price strip (or the wire shelf's front, inside the glass, clear of the door handles), a half tag on
		// a facing's centre, the goods' fronts on the facing line. The travel rack (north-facing) is not modelled. The stand and aim stay.
		const S47CalicheLift::EObject LiftObject=Section==3 ? S47CalicheLift::EObject::Cooler : S47CalicheLift::EObject::Gondola;
		S47CalicheLift::FShelfFit Fit;
		const double OldUp=FacingSpots[F].Up-.065, Across=FacingSpots[F].Across;
		if (bNorth || !(Section==3 ? bCoolerMarks && S47CalicheLift::FitCooler(SectionMarks[Section].Aim.Z,Across,OldUp,Fit)
			: bGondolaMarks && S47CalicheLift::FitGondolaCap(SectionMarks[Section].Aim.Z,Across,OldUp,Width*.005,Fit))) continue;
		const FVector Holder(Fit.HolderX-(Base.X+.123),Fit.DeckUp-OldUp,Fit.Across-Across);
		for (USceneComponent* Part:{static_cast<USceneComponent*>(Rail),static_cast<USceneComponent*>(Paper),static_cast<USceneComponent*>(Tag)})
			LiftMark(LiftObject,Part,Holder);
		for (const auto& Pack:SectionUnits[F]) LiftMark(LiftObject,Pack.Get(),FVector(Fit.FrontX-Item.SizeCm.Y*.005-Base.X,Holder.Y,Holder.Z));
		++NLifted;
		// MODEL-LIFT wave 2 (.Goods): the facing's count as modelled units on its deck or wire shelf; the code's packages (with
		// s47.caliche.WholeShopUnits) are the old look
		{
			TArray<USceneComponent*> Old;
			for (const auto& Pack:SectionUnits[F]) if (Pack.IsValid()) Old.Add(Pack.Get());
			SectionGoods[F]=DrawGoods(Item.Name,Section==3,Fit,bHalf,Facing.Capacity,0x5EC0u+uint32(F)*31u,Old);
		}
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47: caliche lift: %s mark %d on %s at %.2f (was %.2f), across %+.3f (was %+.3f), holder %+.1f cm toward the aisle"),
			SectionLabel(Section),F,*Fit.Deck,Fit.DeckUp,OldUp,Fit.Across,Across,Holder.X*100.);
	}
	for (int32 Section=1; Section<FS47MidnightShelves::SectionCount; ++Section)
	{
		if (bDressOnly) break; // ONE-STATION: the section cartons are the stock game's, the Night Shift's alone
		FVector Stand,Aim;
		if (!SectionCartonMark(Section,Stand,Aim)) continue;
		const FVector Bottom(Aim.X,Aim.Y-SectionCartonHeight*.5,Aim.Z);
		auto* Box=Prop(TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox03"),Bottom,{34,30,SectionCartonHeight*100.});
		if (!Box) continue;
		SectionCartons[Section]=Box; SectionCartonHome[Section]=Box->GetComponentTransform(); StockFixtures.Add(Box);
		auto* Label=Component<UTextRenderComponent>(M->Web);
		Label->SetWorldLocationAndRotation(S47Three::ToUE(Bottom+FVector(0,.13,.157)),FRotator(0,90,0));
		Label->SetHorizontalAlignment(EHTA_Center); Label->SetVerticalAlignment(EVRTA_TextCenter); Label->SetWorldSize(4.f);
		Label->SetTextRenderColor(FColor(40,32,24)); Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Label->SetText(FText::FromString(SectionLabel(Section)));
		SectionCartonLabels[Section]=Label; StockFixtures.Add(Label);
		// MODEL-LIFT wave 2 (.Goods): the section's own carton (marked on its sides and top) riding the box, at home, carried or set
		// down; the box keeps its collision and its part in every carry, only hidden while the carton shows
		if (auto* Lift=S47CalicheLift::MakePart(M->Web,S47CalicheLift::EObject::Goods,*S47CalicheLift::GoodsCartonFor(SectionLabel(Section)),
			FTransform(Box->GetComponentRotation(),S47Three::ToUE(Bottom))))
		{
			Lift->AttachToComponent(Box,FAttachmentTransformRules::KeepWorldTransform);
			StockFixtures.Add(Lift);
			S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Goods,Lift);
			S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Goods,Box);
			S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Goods,Label);
			Box->ComponentTags.AddUnique(OldGoodsTag()); Label->ComponentTags.AddUnique(OldGoodsTag());
		}
	}
	if (NLifted>0) UE_LOG(LogS47MidnightStation,Display,TEXT("S47: caliche lift: %d whole-shop marks follow the modelled caps and cooler while they show"),NLifted);
	// MODEL-LIFT wave 2 (.Goods): the baked goods leave only when every stocked facing on the snack and motor caps and the cooler
	// shelf (the shelves the strip pass took them from; the travel rack is not modelled) is drawn as units
	if (S47CalicheLift::Imported(S47CalicheLift::EObject::Goods))
	{
		int32 NStocked=0, NDrawn=0;
		for (int32 F=0; F<FS47MidnightShelves::FacingCount; ++F)
		{
			const int32 Section=FS47MidnightShelves::Facings[F].Section;
			if (Section<=0 || SectionFacesNorth(Section)) continue;
			++NStocked;
			NDrawn+=SectionGoods.IsValidIndex(F) && SectionGoods[F]!=INDEX_NONE ? 1 : 0;
		}
		S47CalicheLift::SetGoodsCovered(NStocked>0 && NDrawn==NStocked);
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47: caliche lift: Goods: %d of %d stocked facings drawn as units%s"),NDrawn,NStocked,
			NStocked>0 && NDrawn==NStocked ? TEXT("") : TEXT("; the baked goods and the packages stay"));
	}
	UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop installed %d facings in %d sections, %d section cartons, units %s"),
		FS47MidnightShelves::FacingCount,FS47MidnightShelves::SectionCount-1,FS47MidnightShelves::SectionCount-1,bUnits ? TEXT("drawn") : TEXT("on tags only"));
}

void FS47MidnightStation::FState::UpdateSectionDisplay()
{
	if (!bSectionsBuilt) return;
	for (int32 F=0; F<FS47MidnightShelves::FacingCount; ++F)
	{
		if (SectionTags[F].IsValid())
		{
			SectionTags[F]->SetText(FText::FromString(SectionTagText(F)));
			const int32 Units=Shelves.Shelf(F);
			SectionTags[F]->SetTextRenderColor(Units==0 ? FColor(178,28,22) : Shelves.Low(F) ? FColor(168,92,18) : FColor(33,37,38));
		}
		for (int32 Unit=0; Unit<SectionUnits[F].Num(); ++Unit)
			if (SectionUnits[F][Unit].IsValid()) SectionUnits[F][Unit]->SetVisibility(Unit<Shelves.Shelf(F));
		if (SectionGoods.IsValidIndex(F)) Goods.SetCount(SectionGoods[F],Shelves.Shelf(F));
	}
	for (int32 Section=1; Section<FS47MidnightShelves::SectionCount; ++Section)
		if (SectionCartonLabels[Section].IsValid()) SectionCartonLabels[Section]->SetVisibility(SectionCartonAtHome(Section));
}

int32 FS47MidnightStation::FState::SectionCartonInReach(double* Aimed) const
{
	if (Hand!=EHand::Empty || !SectionWorkOpen()) return INDEX_NONE;
	const FVector Eye=M->Player->EyeUE(), Forward=M->Player->ForwardUE();
	int32 Found=INDEX_NONE;
	double Best=.965;
	for (int32 Section=1; Section<FS47MidnightShelves::SectionCount; ++Section)
	{
		const auto& Box=SectionCartons[Section];
		if (!Box.IsValid()) continue;
		const FVector Delta=Box->Bounds.Origin-Eye;
		const double Dot=FVector::DotProduct(Delta.GetSafeNormal(),Forward);
		const bool bLoose=LooseBoxes.Contains(Box);
		if (bLoose ? !CanReachBox(Box.Get(),SectionMarks[Section]) : (!SectionCartonAtHome(Section) || Delta.SizeSquared()>FMath::Square(245.) || Dot<=Best)) continue;
		Found=Section; Best=FMath::Max(Best,Dot);
	}
	if (Aimed) *Aimed=Best;
	return Found;
}

FString FS47MidnightStation::FState::SectionPrompt() const
{
	if (!SectionWorkOpen()) return {};
	if (Hand==EHand::SectionCarton)
	{
		const int32 At=SectionInReach();
		if (At==INDEX_NONE) return {};
		if (At!=HeldSection) return FString::Printf(TEXT("Wrong shelf: this is %s, the carton is marked %s"),SectionLabel(At),SectionLabel(HeldSection));
		const int32 Next=Shelves.NextFacing();
		if (Next<0) return {};
		return FString::Printf(TEXT("Stock %s shelf: %s x%d   /   %d left in carton"),SectionLabel(At),*FacingName(Next),
			FMath::Min(Shelves.CartonUnits(Next),Shelves.Free(Next)),Shelves.CartonLeft());
	}
	const int32 Section=SectionCartonInReach();
	if (Section==INDEX_NONE) return {};
	if (LooseBoxes.Contains(SectionCartons[Section])) return FString::Printf(TEXT("Pick up the %s carton"),SectionLabel(Section));
	if (Shelves.CartonSection()>=0) return FString::Printf(TEXT("%s carton   /   finish the %s carton first"),SectionLabel(Section),SectionLabel(Shelves.CartonSection()));
	if (Shelves.CanPack(Section)) return FString::Printf(TEXT("Fill %s carton from the stockroom   /   %d gaps on the shelf"),SectionLabel(Section),Shelves.Gaps(Section));
	if (!Shelves.Gaps(Section)) return FString::Printf(TEXT("%s carton   /   shelf full"),SectionLabel(Section));
	return FString::Printf(TEXT("%s carton   /   stockroom empty, order a case on the county PC"),SectionLabel(Section));
}

bool FS47MidnightStation::FState::UseSection()
{
	if (Hand==EHand::SectionCarton)
	{
		const int32 At=SectionInReach();
		if (At==INDEX_NONE) return false;
		if (At!=HeldSection)
		{
			Say(FString::Printf(TEXT("This shelf is %s. The carton is marked %s."),SectionLabel(At),SectionLabel(HeldSection)));
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop wrong shelf %s for %s carton"),SectionLabel(At),SectionLabel(HeldSection));
			return true;
		}
		const int32 Facing=Shelves.NextFacing();
		const int32 Placed=Shelves.Place(At);
		if (Placed>0 && M->Audio) M->Audio->Sfx(TEXT("click"),FS47Sound{.Gain=.27f,.At=SectionMarks[At].Aim});
		if (Shelves.CartonSection()<0)
		{
			const int32 Section=HeldSection;
			Hand=EHand::Empty; HeldSection=INDEX_NONE;
			ReturnSectionCarton(Section);
			Say(FString::Printf(TEXT("%s shelf stocked. The empty carton goes back on the stockroom rack."),SectionLabel(Section)));
			UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop restocked %s, gaps left %d, stockroom %d, cartons %d"),
				SectionLabel(Section),Shelves.Gaps(Section),Shelves.BackIn(Section),Shelves.CartonsShelved());
		}
		else if (Facing>=0)
			Say(FString::Printf(TEXT("%s x%d on the shelf. Next: %s (%d left)."),*FacingName(Facing),Placed,*FacingName(Shelves.NextFacing()),Shelves.CartonLeft()));
		UpdateSectionDisplay();
		return true;
	}
	const int32 Section=SectionCartonInReach();
	if (Section==INDEX_NONE) return false;
	auto* Box=SectionCartons[Section].Get();
	if (!LooseBoxes.Contains(SectionCartons[Section]))
	{
		if (Shelves.CartonSection()>=0) { Say(FString::Printf(TEXT("Finish the %s carton first."),SectionLabel(Shelves.CartonSection()))); return true; }
		if (!Shelves.Pack(Section))
		{
			Say(Shelves.Gaps(Section) ? FString::Printf(TEXT("No %s stock left in the stockroom. Order a case on the county PC."),SectionLabel(Section))
				: FString::Printf(TEXT("The %s shelf is full."),SectionLabel(Section)));
			return true;
		}
		UE_LOG(LogTemp,Display,TEXT("S47 Midnight: whole shop packed %s carton, %d units for %d gaps"),SectionLabel(Section),Shelves.CartonLeft(),Shelves.Gaps(Section));
	}
	if (!LiftBox(Box,EHand::SectionCarton,{70,-36,-48},{0,3,0})) return false;
	HeldSection=Section;
	UpdateSectionDisplay();
	Say(FString::Printf(TEXT("%s carton: %d units. Take it to the %s shelf."),SectionLabel(Section),Shelves.CartonLeft(),SectionLabel(Section)));
	return true;
}

void FS47MidnightStation::FState::FitTillLane()
{
	// A recessed rubber checkout pad and red optical reader on the original Caliche counter.
	const FVector Base(7980.43,ShopFloor+.960,2070.20);
	const auto Part=[&](const FVector& Offset,const FVector& Size,const TCHAR* Material)
	{
		auto* C=Prop(TEXT("/Engine/BasicShapes/Cube"),Base+Offset,Size,Material);
		if (C) TillFixtures.Add(C);
		return C;
	};
	auto* Frame=Part({}, {93,47,.5},TEXT("/Game/Free/Town/gas_station/Materials/M_Steel"));
	auto* Mat=Part({0,.005,0}, {91.2,45.2,.42},TEXT("/Game/Free/Town/gas_station/Materials/M_Rubber"));
	auto* Window=Part({.325,.010,-.105}, {14,10,.45},TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"));
	ScannerBeam=Part({.325,.015,-.105}, {10.8,.8,.25},TEXT("/Game/Free/Town/gas_station/Materials/M_SodaRedLit"));
	// MODEL-LIFT A (s47.look.GasModels.Checkout): one modelled pad for the three cubes, and its beam on the window's glass (+.0015,
	// not the cube's +.015, which would float over the recessed glass); one set drawn
	using S47CalicheLift::EObject;
	if (auto* Pad=S47CalicheLift::MakePart(M->Web,EObject::Checkout,TEXT("SM_CalicheLift_CheckoutPad"),FTransform(S47Three::ToUE(Base))))
	{
		TillFixtures.Add(Pad);
		S47CalicheLift::RegisterNew(EObject::Checkout,Pad,Base.Y);
		for (auto* Cube:{Frame,Mat,Window}) S47CalicheLift::RegisterOld(EObject::Checkout,Cube);
	}
	if (auto* Beam=S47CalicheLift::MakePart(M->Web,EObject::Checkout,TEXT("SM_CalicheLift_ScannerBeam"),FTransform(S47Three::ToUE(Base+FVector(.325,.0015,-.105)))))
	{
		if (auto* Red=Asset<UMaterialInterface>(TEXT("/Game/Free/Town/gas_station/Materials/M_SodaRedLit"))) Beam->SetMaterial(0,Red);
		Beam->SetVisibility(!ScannerBeam.IsValid() || ScannerBeam->IsVisible());
		ScannerBeamLift=Beam; TillFixtures.Add(Beam);
		S47CalicheLift::RegisterNew(EObject::Checkout,Beam,Base.Y); // (in the pad: sinks with it)
		S47CalicheLift::RegisterOld(EObject::Checkout,ScannerBeam.Get());
	}
	// The original 34 cm PAY HERE card hangs above the till; its paper reverse faces the clerk (D324: SM_CalicheLift_CheckFuelNote swap).
	auto* Card=Component<UTextRenderComponent>(M->Web);
	Card->SetWorldLocationAndRotation(S47Three::ToUE(7981.10,ShopFloor+2.25,2069.775),FRotator(0,90,0));
	Card->SetHorizontalAlignment(EHTA_Center); Card->SetVerticalAlignment(EVRTA_TextCenter);
	Card->SetTextRenderColor(FColor(30,50,43)); Card->SetWorldSize(6.3f);
	Card->SetCollisionEnabled(ECollisionEnabled::NoCollision); Card->SetText(FText::FromString(TEXT("CHECK\nFUEL ID")));
	TillFixtures.Add(Card);
	if (Asset<UStaticMesh>(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_CheckFuelNote")))
	{
		if (auto* Note = Prop(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_CheckFuelNote"), {7981.10, ShopFloor + 2.12, 2069.775}, {34, 2, 26}))
		{
			TillFixtures.Add(Note);
			S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Checkout, Note, ShopFloor + 2.12);
			S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout, Card);
		}
	}
}

void FS47MidnightStation::FState::InstallCardReader()
{
	const FVector Base(ReaderMark.Aim.X, ShopFloor + .959, ReaderMark.Aim.Z);
	ReaderBase = Prop(TEXT("/Engine/BasicShapes/Cube"), Base, {23, 16, 4}, TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"));
	auto* Rail = Prop(TEXT("/Engine/BasicShapes/Cube"), Base + FVector(0,.04,-.05),
		{23, 2.2, 2.5}, TEXT("/Game/Free/Town/gas_station/Materials/M_Black"));
	if (Rail) ReaderParts.Add(Rail);
	auto* Label = Component<UTextRenderComponent>(M->Web);
	Label->SetText(FText::FromString(TEXT("SLIDE  ID  >")));
	Label->SetWorldSize(2.6f);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetTextRenderColor(FColor(228,230,202));
	Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Label->SetWorldLocationAndRotation(S47Three::ToUE(Base + FVector(0,.042,.045)), FRotator(90,90,0));
	ReaderParts.Add(Label);
	// MODEL-LIFT A: the modelled reader (its rail in the mesh) at the same base; the label lies on its sloped lid (8.8 degrees, its
	// modeller's numbers, checkout_kit.json), not flat over it
	if (auto* Lift = S47CalicheLift::MakePart(M->Web, S47CalicheLift::EObject::Checkout, TEXT("SM_CalicheLift_CardReader"), FTransform(S47Three::ToUE(Base))))
	{
		ReaderParts.Add(Lift); ReaderLift = Lift;
		S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Checkout, Lift, Base.Y);
		S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout, ReaderBase.Get());
		S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout, Rail);
		S47CalicheLift::RegisterPose(S47CalicheLift::EObject::Checkout, Label, FTransform(FRotator(90,90,0), S47Three::ToUE(Base + FVector(0,.042,.045))),
			FTransform(FRotator(81.2,90,0), S47Three::ToUE(Base + FVector(0,.0285,.045))), Base.Y);
	}
}

void FS47MidnightStation::FState::PlaceSidearm()
{
	SidearmTray=Prop(TEXT("/Engine/BasicShapes/Cube"),{SidearmMark.Aim.X,6.405,SidearmMark.Aim.Z},
		{36,24,3},TEXT("/Game/Free/Town/gas_station/Materials/M_SteelDark"));
	// MODEL-LIFT A: the modelled tray is a real tray (3 cm walls, felt 0.46 cm up): 3 cm toward -x so it clears the pad, the mark unmoved
	auto* LiftTray=S47CalicheLift::MakePart(M->Web,S47CalicheLift::EObject::Checkout,TEXT("SM_CalicheLift_SidearmTray"),
		FTransform(S47Three::ToUE(SidearmMark.Aim.X-.03,6.405,SidearmMark.Aim.Z)));
	if(LiftTray)
	{
		SidearmTrayLift=LiftTray;
		S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Checkout,LiftTray,6.405);
		S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout,SidearmTray.Get());
	}
	auto* Mesh=Asset<UStaticMesh>(TEXT("/Game/FPSHandguns_VOL4/Meshes/SM_McKelvieSR_00a"));
	if (!Mesh) return;
	auto* Model=Component<UStaticMeshComponent>(M->Web);
	Model->SetStaticMesh(Mesh);
	Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sidearm=Model;
	const FBox Box=Mesh->GetBoundingBox();
	const float K=23.f/FMath::Max(1.,Box.GetSize().GetMax());
	const FRotator Rot(0,0,90.);
	const FBox Resting=Box.TransformBy(FTransform(Rot,FVector::ZeroVector,FVector(K)));
	Model->SetWorldTransform(FTransform(Rot,S47Three::ToUE(SidearmMark.Aim.X,6.437,SidearmMark.Aim.Z) -
		FVector(Resting.GetCenter().X,Resting.GetCenter().Y,Resting.Min.Z),FVector(K)));
	// MODEL-LIFT A: in the modelled tray the pistol lies on the felt (6.405 + .0048), not on the old cube's top (6.437)
	if(LiftTray)
	{
		const FTransform OnCube=Model->GetComponentTransform();
		FTransform OnFelt=OnCube;
		OnFelt.AddToTranslation(FVector(0,0,(6.405+.0048-6.437)*100.));
		S47CalicheLift::RegisterPose(S47CalicheLift::EObject::Checkout,Model,OnCube,OnFelt,6.405);
	}
	UE_LOG(LogS47MidnightStation, Display, TEXT("Caliche shift: pistol tray model %s, native bounds %s"),
		*Mesh->GetName(),*Box.GetSize().ToString());
}

void FS47MidnightStation::FState::PutUpWheel(int32 Seed,int32 Night,int32 Wallet,int32 SavedPins)
{
	Tokens=Wallet; Pins=SavedPins;
	UTexture2D* Print=S47Image::Art(TEXT("kit_caliche_prize_wheel"));
	if (!Print) return;
	PrizeDraw.Initialize(static_cast<int32>(HashCombineFast(GetTypeHash(Seed),GetTypeHash(Night))));
	const FVector Centre=WheelMark.Aim;
	auto* Frame = Prop(TEXT("/Engine/BasicShapes/Cube"), Centre+FVector(0,-.70,.045), {110,6,122}, TEXT("/Game/Free/Town/gas_station/Materials/M_PaintBrown"));
	if (Frame) WheelParts.Add(Frame);
	if (Asset<UStaticMesh>(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_PrizeWheelStand")))
		if (auto* Stand = Prop(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_PrizeWheelStand"), Centre+FVector(0,-.70,.045), {110,14,122}))
		{
			WheelParts.Add(Stand);
			S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Checkout, Stand, Centre.Y - .70);
			if (Frame) S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout, Frame);
		}
	auto* Face=Component<UWidgetComponent>(M->Web);
	WheelDisplay=Face;
	Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Face->SetBlendMode(EWidgetBlendMode::Transparent);
	Face->SetDrawSize(FVector2D(512,512));
	Face->SetWorldTransform(FTransform(FRotator(0,-90,0),S47Three::ToUE(Centre),FVector(.17)));
	WheelArtwork=SNew(SImage).Image(S47Game::Picture(Print));
	WheelArtwork->SetRenderTransformPivot(FVector2D(.5,.5));
	Face->SetManuallyRedraw(true); Face->SetSlateWidget(WheelArtwork);
	Face->RequestRenderUpdate();
	auto* Pointer = Prop(TEXT("/Engine/BasicShapes/Cone"), Centre+FVector(0,.38,-.045), {8,4,12}, TEXT("/Game/Free/Town/gas_station/Materials/M_Brass"));
	if(Pointer) { Pointer->SetWorldRotation(FRotator(180,0,0)); WheelParts.Add(Pointer); }
	if (Asset<UStaticMesh>(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_PrizeWheelPointer")))
		if (auto* LiftPtr = Prop(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_PrizeWheelPointer"), Centre+FVector(0,.38,-.045), {8,4,12}))
		{
			WheelParts.Add(LiftPtr);
			S47CalicheLift::RegisterNew(S47CalicheLift::EObject::Checkout, LiftPtr, Centre.Y + .38);
			if (Pointer) S47CalicheLift::RegisterOld(S47CalicheLift::EObject::Checkout, Pointer);
		}
	PrizePlate=Component<UTextRenderComponent>(M->Web);
	PrizePlate->SetWorldLocationAndRotation(S47Three::ToUE(Centre+FVector(0,-.49,-.02)),FRotator(0,-90,0));
	PrizePlate->SetHorizontalAlignment(EHTA_Center); PrizePlate->SetWorldSize(4.f);
	PrizePlate->SetTextRenderColor(FColor(255,228,166)); PrizePlate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WheelParts.Add(PrizePlate.Get()); UpdatePrizePlate();
	TArray<int32> Spots;
	for(int32 I=0; I<UE_ARRAY_COUNT(TokenMarks); ++I) Spots.Add(I);
	const bool bTokenModel = S47CalicheLift::Wanted(S47CalicheLift::EObject::Checkout) && Asset<UStaticMesh>(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_TradeToken")) != nullptr;
	for(int32 Count=0; Count<5; ++Count)
	{
		const int32 Pick=PrizeDraw.RandRange(0,Spots.Num()-1), Id=Spots[Pick];
		Spots.RemoveAtSwap(Pick);
		const FVector Point=S47OneStation::AroundRack(Aim(TokenMarks[Id])); // ONE-STATION: off the SARO rack's decks
		TokensInShop[Id] = bTokenModel
			? Prop(TEXT("/Game/CalicheService/Lift/CounterExtras/SM_CalicheLift_TradeToken"), Point-FVector(0,.01,0), {7.5,7.5,1.4})
			: Prop(TEXT("/Engine/BasicShapes/Cylinder"), Point-FVector(0,.01,0), {7.5,7.5,1.4}, TEXT("/Game/Free/Town/gas_station/Materials/M_Brass"));
	}
}

FS47MidnightStation::FS47MidnightStation(US47Main* M) : State(MakeUnique<FState>(M)) {}

FS47MidnightStation::~FS47MidnightStation() { Stop(); }

bool FS47MidnightStation::Anchor(FName Key,FVector& Stand,FVector& Aim)
{
	for(const auto& Drop:GroceryDrops) if(Key==FName(Drop.Name)) { Stand=Drop.Stand; Aim=Drop.Aim; return true; }
	if (Key==FName(CountySupply.Name)) { Stand=CountySupply.Stand; Aim=CountySupply.Aim; return true; }
	if(FS47MidnightBackrooms::Anchor(Key,Stand,Aim)) return true;
#if !UE_BUILD_SHIPPING
	if (Key==TEXT("ParkedCola") || Key==TEXT("ParkedBatteries"))
	{
		const int Row=Key==TEXT("ParkedCola") ? 0 : 2;
		if (!FS47MidnightBackrooms::Anchor(Row==0 ? TEXT("BackStockCola") : TEXT("BackStockBatteries"),Stand,Aim)) return false;
		Aim+=FState::ParkedCaseAimOffset(Row); return true;
	}
#endif
	if(Key==FName(FirstAid.Name)) { Stand=FirstAid.Stand; Aim=FirstAid.Aim; return true; }
	for(const auto& Facing:StockDisplay) if(Key==FName(Facing.Name)) { Stand=Facing.Stand; Aim=Facing.Aim; return true; }
	for(const auto& Section:SectionMarks) if(Key==FName(Section.Name)) { Stand=Section.Stand; Aim=Section.Aim; return true; }
	for(int32 Section=1;Section<FS47MidnightShelves::SectionCount;++Section) if(Key==FName(SectionCartonNames[Section])) return SectionCartonMark(Section,Stand,Aim);
	for(const FMark& Coin:TokenMarks) if(Key==FName(Coin.Name)) { Stand=Coin.Stand; Aim=Coin.Aim; return true; }
	if(Key==FName(WheelMark.Name)) { Stand=WheelMark.Stand; Aim=WheelMark.Aim; return true; }
	if(Key==FName(BoardMark.Name)) { Stand=BoardMark.Stand; Aim=BoardMark.Aim; return true; }
	if(Key==FName(DinerPaper.Name)) { Stand=DinerPaper.Stand; Aim=DinerPaper.Aim; return true; }
	if (Key == FName(WholesaleShelf.Name)) { Stand = WholesaleShelf.Stand; Aim = WholesaleShelf.Aim; return true; }
	for (const FMark& P : PlateMarks) if(Key == FName(P.Name)) { Stand=P.Stand; Aim=P.Aim; return true; }
	if (Key == FName(MorningRide.Name)) { Stand=MorningRide.Stand; Aim=MorningRide.Aim; return true; }
#if !UE_BUILD_SHIPPING
	if (Key == FName(TEXT("MorningRideView"))) { Stand={7988.35,4.5,2057.3}; Aim=MorningRide.Aim; return true; }
#endif
	if (Key == FName(ReaderMark.Name)) { Stand=ReaderMark.Stand; Aim=ReaderMark.Aim; return true; }
	for (const FMark& P : GoodsSpots) if (Key == FName(P.Name)) { Stand=P.Stand; Aim=P.Aim; return true; }
	for (const FMark* P : {&IncidentParcel,&IncidentSpill,&IncidentMop}) if (Key==FName(P->Name)) { Stand=P->Stand; Aim=P->Aim; return true; }
	if (Key == FName(RegisterKeys.Name)) { Stand=RegisterKeys.Stand; Aim=RegisterKeys.Aim; return true; }
	if (Key == FName(TerminalMark.Name)) { Stand=TerminalMark.Stand; Aim=TerminalMark.Aim; return true; }
	for(const FMark* P:{&BellSwitch,&WatchPumps,&Breaker,&Vent,&JumpWatch,&DispatchPhoneMark}) if(Key==FName(P->Name)) { Stand=P->Stand; Aim=P->Aim; return true; }
	for(const FMark* P:{&SidearmMark,&DeskRadioMark,&CustomerMark,&DeliverySlip,&ReliefMark,&SensorRack,&SensorFront,&SensorBay}) if(Key==FName(P->Name)) { Stand=P->Stand; Aim=P->Aim; return true; }
	for(const FMark& P:Marks) if(Key==FName(P.Name)) { Stand=P.Stand; Aim=P.Aim; return true; }
	return false;
}

void FS47MidnightStation::Start()
{
	auto* M=State->M;
	Stop();
	if(!IsValid(M) || !M->Web || !M->Player) return;
	S47OneStation::BeforeRooms(M,true); // ONE-STATION-20261208: the static fixtures down before the night builds its own; the REGULAR pump's choice
	State=MakeUnique<FState>(M);
	auto& S=*State;
	S.On=true;
	S.SetPartsCabinets(true);
	S.InstallVent();
	S.PlaceSidearm();
	S.InstallCardReader();
	S.WashroomRolls.Start(M);
	S.FitTillLane();
	S.PlaceMop();
	S.Gore.Begin(M,[&S](const FString& Line){ S.Say(Line); }); // S2 GORE
	S.StoreLook.Start(M,&S.Backrooms); // (BACKROOMS-3A E2: its emergency lamps are the back rooms')
	S.Focus.Start(M->Web.Get());
	// S4 TRAFFIC: the cars, with the pavement the drivers walk round to and the driveway bell's box
	S.Traffic=MakeUnique<FS47MidnightTraffic>(M,FS47MidnightTraffic::FPlaces{Pavement,FState::HoseBellAt()},[M](const FString& Line) { if(IsValid(M) && M->UI) M->UI->Toast(Line,3.5); });
	S.Traffic->OnHeadlights=[&S](const FVector2D& From,const FVector2D& Dir) { S.Glimpse.HeadlightsSweep(From,Dir); }; // D321: S6's road crossing walks through the beam
	S.BreakerBox=S.Prop(TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_ElectricalBox"),
		{Breaker.Aim.X,Breaker.Aim.Y-.31,Breaker.Aim.Z},{23.,45.,62.});
	// The 3278 already includes the matching keyboard. Align the model's front with the clerk's side of the counter.
	S.Terminal = S.Prop(TEXT("/Game/Free/Office/terminal_3278/StaticMeshes/terminal_3278"),
		{TerminalMark.Aim.X, ShopFloor+.959, TerminalMark.Aim.Z}, {50.,36.9,35.3});
	if (S.Terminal.IsValid()) S.Terminal->SetWorldRotation(FRotator(0,90,0));
	S.OldFront=AS47Props::IsDoorOpen(TEXT("gasDoor"));
	S47GasBayDoor::Update(M);
	S.OldBay=S47GasBayDoor::IsOpen();
	S.Front(true);
	S47GasBayDoor::SetOpen(true,true);
	S.Backrooms.Start(M);
	S.Backrooms.SetEasyHands(true); // PLAY-1208 (s47.caliche.EasyUse): the Night Shift's doors only
	S.Backrooms.SetRackMopTaken(true); // MODELS5 review: Night Shift's carryable mop hangs on the clip; the closet's look mop gives way
	S47MidnightIsland::Start(M); // PLAY-1208 (s47.caliche.IslandWalk): over the pump island between the pumps
	S.StaffRoom.Start(M); // STAFF ROOM: after the back rooms (it uses their west wall and parts room); the shift puts the clerk at its clock
	S.TakeFx.Start(M,&S.Backrooms); // TAKE-FX
	M->Player->Place(Marks[0].Stand.X,Marks[0].Stand.Z,0);
	S.Carton=S.Prop(TEXT("/Game/Licensed/CosmosShop/Hospital/Meshes/SM_CardboardBox03"), {Marks[1].Aim.X,ShopFloor,Marks[1].Aim.Z},{43,37,39});
	if (S.Carton.IsValid()) S.CartonHome=S.Carton->GetComponentTransform();
	S.InstallStockDisplay();
	S.InstallSections();
	S.DrawShopLiner();
	S.Rubbish=S.Prop(TEXT("/Game/Licensed/CosmosShop/CoffeeShop/Meshes/SM_Medium_Cup_Stacked"), {Marks[4].Aim.X,ShopFloor,Marks[4].Aim.Z},{14,14,14});
	FHitResult Apron;
	const FVector Spot=Marks[3].Aim;
	if(S.VisibleHit(S47Three::ToUE(Spot.X,6.6,Spot.Z),S47Three::ToUE(Spot.X,3.,Spot.Z),Apron))
		S.SpillSurface=Apron.ImpactPoint.Z/100.;
	UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: visible apron %.3f m on %s, oil placed and aimed on same surface"),S.SpillSurface,*GetNameSafe(Apron.GetComponent()));
	if(auto* Mat=Asset<UMaterialInterface>(TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_OilStain")))
	{
		auto* D=Component<UDecalComponent>(M->Web);
		D->SetDecalMaterial(Mat); D->DecalSize=FVector(30,76,51);
		D->SetWorldLocationAndRotation(S47Three::ToUE(S.Aim(Marks[3])),FRotator(-90,22,0));
		S.Stain=D;
	}
	S.InstallDeskRadio();
	S.InstallUvClues();
}

// ONE-STATION-20261208 (s47.look.OneStation.Fixtures, S47OneStation.h): the station's fixed things as Start builds them, static, for every
// mode but the Night Shift's own night: the locker bank, the shop's air intake, the pistol tray (no pistol), the card reader, the till's pad
// and scanner, the breaker box, the 3278 terminal, the yard bin, the goods as units with their labels at a fresh shop's counts (no section
// cartons), the shop bin's liner and the oil on the forecourt. No shift, no prompt, no step: nothing here is used. Walk blocks as the
// Night Shift has them (the locker bank, the air intake, the yard bin).
void FS47MidnightStation::Dress(bool bGoods)
{
	if(!State || State->On) return; // (a night that runs keeps its own)
	Undress();
	auto* M=State->M;
	if(!IsValid(M) || !M->Web || !M->Player) return;
	auto& S=*State;
	S.bDressOnly=true;
	S.SetPartsCabinets(true);
	S.InstallVent();
	S.PlaceSidearm();
	if(S.Sidearm.IsValid()) S.Sidearm->DestroyComponent(); // (the tray stays; the pistol is the Night Shift's)
	S.Sidearm.Reset();
	S.InstallCardReader();
	S.FitTillLane();
	S.BreakerBox=S.Prop(TEXT("/Game/Licensed/Fab20261123/Meshes/SM_Fab1123_ElectricalBox"),
		{Breaker.Aim.X,Breaker.Aim.Y-.31,Breaker.Aim.Z},{23.,45.,62.});
	S.Terminal=S.Prop(TEXT("/Game/Free/Office/terminal_3278/StaticMeshes/terminal_3278"),
		{TerminalMark.Aim.X, ShopFloor+.959, TerminalMark.Aim.Z}, {50.,36.9,35.3});
	if(S.Terminal.IsValid()) S.Terminal->SetWorldRotation(FRotator(0,90,0));
	S.InstallYardBin();
	if(bGoods) // (on the plain station its baked goods stand on the shelves: no second set)
	{
		S.InstallStockDisplay();
		S.InstallSections();
		S.UpdateSectionDisplay();
	}
	S.DrawShopLiner();
	// the mop at home on its clip in the janitor closet
	S.PlaceMop();
	// INT-D321 (the ONE-STATION hook for MODELS5): the modelled mop at its clip (7967.28, 2066.191) is the back rooms' (DressJanitor's
	// MakeRackMop, built wherever the rooms are: Freeform, INVASION, Dead Air's errand; the Night Shift's own takes its place), so Dress
	// makes no second one: PlaceMop leaves out its model here, and StepDressed hides these cubes while that one shows (.Janitor on and
	// the mesh imported); with .Janitor 0 the cubes hang there
	S.bRackMopModel=S47MidnightDressing::Mesh(TEXT("/Game/CalicheService/Lift/JanitorKit/SM_CalicheLift_JK_Mop"))!=nullptr;
	S.CubeMopHidden=-1;
	// the service club's prize wheel on the wall (no tokens: they are the night's) and the corkboard's orders (night 1's heading)
	S.PutUpWheel(47,1,0,0);
	for(auto& Token:S.TokensInShop) { if(Token.IsValid()) Token->DestroyComponent(); Token.Reset(); }
	S.PostNotice();
	FHitResult Apron;
	const FVector Spot=Marks[3].Aim;
	if(S.VisibleHit(S47Three::ToUE(Spot.X,6.6,Spot.Z),S47Three::ToUE(Spot.X,3.,Spot.Z),Apron)) S.SpillSurface=Apron.ImpactPoint.Z/100.;
	if(auto* Mat=Asset<UMaterialInterface>(TEXT("/Game/Licensed/Fab20261116/Decals/M_Fab1116_Decal_OilStain")))
	{
		auto* D=Component<UDecalComponent>(M->Web);
		D->SetDecalMaterial(Mat); D->DecalSize=FVector(30,76,51);
		D->SetWorldLocationAndRotation(S47Three::ToUE(S.Aim(Marks[3])),FRotator(-90,22,0));
		S.Stain=D;
	}
	UE_LOG(LogS47MidnightStation,Display,TEXT("S47: one station: the Night Shift's fixtures built as static dressing (s47.look.OneStation.Fixtures)"));
}

void FS47MidnightStation::Undress()
{
	if(!State || !State->bDressOnly) return;
	State->UndressOnly();
	auto* M=State->M;
	State=MakeUnique<FState>(M);
}

bool FS47MidnightStation::Dressed() const { return State && State->bDressOnly; }

void FS47MidnightStation::StepDressed()
{
	if(!State || !State->bDressOnly) return;
	auto& S=*State;
	// INT-D321: the dress-only swaps (the workshop lockers) live in modes without back rooms too (the title in the town), and the cube mop
	// gives way to the back rooms' modelled one (S47MidnightDressing::StepAll steps each live swap; a second call in a frame does nothing)
	S47MidnightDressing::StepAll();
	const int8 Hide=int8(S.bRackMopModel && S47MidnightDressing::Wanted(S47MidnightDressing::EPart::Janitor));
	if(Hide==S.CubeMopHidden) return;
	S.CubeMopHidden=Hide;
	for(const auto& Part:S.MopParts) if(Part.IsValid()) Part->SetHiddenInGame(Hide!=0);
}

// ONE-STATION-20261208: the points as the code uses them (HuntSeeds and the patrol off the rack as the switch has it)
void FS47MidnightStation::ForEachPoint(TFunctionRef<void(const TCHAR* Name, const FVector2D& At)> Visit)
{
	auto Stand=[&Visit](const FMark& K) { Visit(K.Name,FVector2D(K.Stand.X,K.Stand.Z)); };
	for(const FMark& K:Marks) Stand(K);
	for(const FMark& K:StockDisplay) Stand(K);
	for(const FMark& K:SectionMarks) Stand(K);
	for(const FMark& K:GroceryDrops) Stand(K);
	for(const FMark& K:GoodsSpots) Stand(K);
	for(const FMark& K:PlateMarks) Stand(K);
	for(const FMark& K:TokenMarks) { Stand(K); const FVector A=S47OneStation::AroundRack(K.Aim); Visit(TEXT("token (where it lies)"),FVector2D(A.X,A.Z)); }
	for(const FMark* K:{&MorningRide,&ReaderMark,&GoodsMark,&CountySupply,&IncidentParcel,&IncidentSpill,&IncidentMop,&JanitorSink,&RegisterKeys,
		&WheelMark,&BoardMark,&DinerPaper,&DispatchPhoneMark,&TerminalMark,&BellSwitch,&FirstAid,&Vent,&JumpWatch,&Breaker,&WatchPumps,
		&SidearmMark,&DeskRadioMark,&CustomerMark,&WholesaleShelf,&DeliverySlip,&ReliefMark,&SensorFront,&SensorBay}) Stand(*K);
	for(const FVector2D& P:{Pavement,AtTill,DoorOutside,DoorInside,BayOutside,BayInside,ShelfVisit,ReserveVisit}) Visit(TEXT("customer or clerk point"),P);
	for(const FVector2D& P:FState::HuntSeeds()) Visit(TEXT("hunter seed"),P);
	for(const FVector2D& P:{FVector2D(7971.42,2084.48),FVector2D(7967.82,2079.08),FVector2D(7971.40,2075.81),S47OneStation::AroundRack(FVector2D(7978.48,2076.78))})
		Visit(TEXT("hunter patrol"),P);
}

static int32 UseTraceDepth=0; // EASY-USE: FS47MidnightStation::FUseTrace

FS47MidnightStation::FUseTrace::FUseTrace() { ++UseTraceDepth; }

FS47MidnightStation::FUseTrace::~FUseTrace() { --UseTraceDepth; }

bool FS47MidnightStation::VisibleSurface(US47Main* M,const FVector& From,const FVector& To,FHitResult& Hit,bool bRequireClearPath)
{
	FCollisionQueryParams Q(SCENE_QUERY_STAT(MidnightVisibleSurface),true,M->Player.Get());
	for(int32 I=0;I<16;++I)
	{
		if(!M->Web->GetWorld()->LineTraceSingleByChannel(Hit,From,To,ECC_Visibility,Q)) return false;
		auto* C=Hit.GetComponent();
		if(!C) return false;
		const int32 Node=M->Web->NodeOf(C);
		// D320: an old part the model lift hides in game still stands where the modelled one is drawn (S47CalicheLift::HiddenOldTag;
		// IsVisible() is false for anything hidden in game, so its own visible flag decides: a sold can stays out of the way)
		const bool bStandsIn=C->bHiddenInGame && C->ComponentHasTag(S47CalicheLift::HiddenOldTag()) && C->GetVisibleFlag()
			// EASY-USE (s47.caliche.EasyUse): a prompt's trace passes only the old GOODS (hidden cartons, labels, packages) as in d317;
			// counters, gondolas, the cooler, pumps and every door still stop it as 8ded60ad4 made them
			&& (UseTraceDepth==0 || !C->ComponentHasTag(OldGoodsTag()) || !FS47MidnightBackrooms::EasyUse());
		if(!Hit.bStartPenetrating && (C->IsVisible() || bStandsIn) &&
			(Node<0 || FS47Obj(M->Web.Get(),Node).Shown())) return true;
		Q.AddIgnoredComponent(C);
	}
	return bRequireClearPath;
}

void FS47MidnightStation::Stop() { if(State) { State->DriverSpeech.Stop(); State->TearDown(); } }

void FS47MidnightStation::StartShiftEvents(int32 Seed,int32 Night)
{
	auto& S=*State;
	if(!S.On) return;
	S.RosterNight=Night;
	S.InstallYardBin();
	// One of the existing power calls, fixed for this card. Neither slot overlaps the payroll visits.
	// G-10 (s47.caliche.EchoNights): the tall clerk comes on 3 and again on 11; the second visit waits behind the counter.
	const bool bEcho=CalicheEchoNights();
	// G-13 (s47.caliche.ContractEnding): night 14 brings the tall clerk back behind the counter after the outage.
	const bool bReturn=ReturnNight(Night,ContractEndingOn());
	S.Double=(TallClerkNight(Seed,Night,bEcho) || bReturn) ? FState::EDouble::Armed : FState::EDouble::Dormant;
	const bool bCounterDouble=(bEcho && Night==11) || bReturn;
	if(bReturn) UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: contract night 14, knock, outage and tall clerk behind the counter"));
	S.DoubleHome=bCounterDouble ? FState::DoubleCounterSpot() : FState::DoubleSpot();
	S.DoubleHomeYaw=bCounterDouble ? -90. : 180.;
	// Two optional gaps in the early roster. Fixed county shifts and adjacent nights remain free.
	const uint32 CastSeed=uint32(Seed);
	const int32 FirstNight=5+int32(CastSeed&1u);
	const int32 LaterNight=8+int32((CastSeed>>2)&1u);
	S.bExtraScheduled=Night==FirstNight || ((CastSeed&2u)!=0 && Night==LaterNight);
	S.ExtraAtTicket=2+int32(((CastSeed>>3)^uint32(Night))&1u);
	S.Punch=DeskPunch(Seed,Night);
	S.BindGlimpse(); S.Glimpse.Begin(Seed,Night,S.Punch); // S6 Glimpses
	S.BindOdd(); S.Odd.Begin(Seed,Night,S47MidnightOdd::Signed(),S.Traffic && S47MidnightTraffic::On(),BinKnockNight(Night,CalicheEchoNights()) || bReturn,
		S.RemotePresent || bReturn || (ContractEndingOn() && Night>=FinalNight)); // S3 Odd: no knock night for the hairy one; not on 14, 15 or a shared shift
	S.AisleDelay=9.+uint32(Seed)%11;
	S.Restless.StartNight(Seed,Night,S.Punch,FS47MidnightRestless::Signed()); // S5 Restless
	S.BindBinPile(Night); // BINPILE: the heap the card carried, in the bin installed above
	S.PostNotice();
	if(Night%4==1)
	{
		S.DeliveryDue=true;
		S.StartSupplyTruck();
	}
	// G-13: night 14 has no relief at the service door; the tall figure behind the counter is the night's staff decision.
	else if(Night%2==0 && !bReturn)
	{
		FRandomStream Relief(HashCombineFast(GetTypeHash(Seed^0x1cb67),GetTypeHash(Night)));
		S.ExpectedBadge=Relief.RandRange(200,799);
		S.ShownBadge=S.ExpectedBadge+(Relief.RandRange(0,1) ? Relief.RandRange(1,99) : 0);
	}
}

void FS47MidnightStation::StartServiceClub(int32 Seed,int32 Night,int32 Tokens,int32 Pins)
{
	if(State->On) State->PutUpWheel(Seed,Night,Tokens,Pins);
}

bool FS47MidnightStation::StartReload()
{
	auto& S = *State;
	if (!Armed()) return false;
	const int32 Cap=MaxRounds();
	if (S.Cartridges < Cap && S.ReloadTime <= 0.)
	{
		S.ReloadTime = 2.3;
		S.Say(TEXT("Reloading the station pistol..."));
	}
	return true;
}

void FS47MidnightStation::StartPumpVisit(int32 PumpNumber,int32 Gallons,const FString& Plate)
{
	auto& S=*State;
	if(!S.On || S.Pump!=EPump::Off) return;
	S.VehiclePlate=Plate; S.Number=FMath::Clamp(PumpNumber,1,2); S.Gallons=FMath::Clamp(Gallons,1,30);
	S.Pump=EPump::Arriving;
	S.Car=S.Prop(TEXT("/Game/Free/Vehicles/el_alamo_78/StaticMeshes/el_alamo_78"),{S.CarX(),S.M->Player->GroundAt(S.CarX(),S.CarZ,4.7),S.CarZ},{512.6,190.9,138.2});
	if(S.Car.IsValid()) S.Car->SetWorldRotation(FRotator(0,90,0));
	S.CarSoundStart(); // CALICHE-SOUNDS-20261208
	S.Say(S.Number==2?TEXT("A sedan rolls up on the shop side of the regular pump."):TEXT("A sedan rolls up on the road side of the regular pump."));
}

void FS47MidnightStation::StartHunt(int32 Escaped, int32 Night, int32 HuntsSurvived, int32 Returned, bool bReliefInside)
{
	auto& S=*State;
	// Hunt chain (G-03, G-07): extra threats come only from their switches; with both off this is the d312 hunt.
	bReliefInside=bReliefInside && S.bReliefCopyStays && (S.ReliefWorker.Root.IsValid() || S.ReliefWorker.Static.IsValid());
	// G-13: the handover audit adds its own hunters on the final night (one, two when the desk has too many marks).
	const bool bFinale=S.FinaleMarks>=0;
	const int32 Finale=bFinale ? FinaleThreats(S.FinaleMarks) : 0;
	const int32 Extra=FMath::Max(0,Returned)+(bReliefInside ? 1 : 0)+Finale;
	if(!S.On || Escaped+Extra<=0 || S.Threats || S.Caught) return;
	S.Threats=Escaped+Extra;
	S.HuntExtra=Extra;
	// The finale remembers the hunts the clerk survived: one brings the second hunter, two make it watch your gaze on any night.
	S.GazeSensitive=GazeHunt(Night,HuntsSurvived) || (bFinale && HuntsSurvived>=2);
	// A hunt raised only by the chain is one body and short; the second hunter stays with admitted copies.
	S.Duo=HuntsSurvived>=1 && (Escaped>0 || bFinale);
	if(S.RemotePresent && !S.Duo && !S.GazeSensitive) S.Crew.Begin(S.ClerkHealth);
	if(S.Duo)
	{
		MakeFigure(S.M->Web,S.Leaper,0,true,true);
		S.Leaper.At=BayOutside; S.Leaper.Draw(S.M->Player,false);
		UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: second body at the bay, earlier hunts survived %d"),HuntsSurvived);
	}
	S.GazeHintGiven=false; S.GazeHeld=false; S.GazeSoundIn=0.;
	S.CallCooldown=0.; S.ListenForBell=0.;
	if(S.Traffic) S.Traffic->DriverGone(); // S4 TRAFFIC (review 8 Dec): a local still walking back to their car is gone; the car stays
	if(S.Traffic) { S.Traffic->HuntBegins(); S.TrafficDoor.Reset(); } // D320: nobody still on the road gets out (S1's door entry walks in on foot)
	S.Restless.Departed(S.RestlessFloor); // D320 (S5 Restless): the customer is gone with the patron below; a lifted unit goes back, nothing is left roaming
	S.Odd.HuntBegins(); // S3 Odd: no guest stays into a hunt
	S.ClearCarry(); S.Patron.Remove(); S.RemoveTag(); S.Visitor=EVisitor::Away;
	// S1 TrueForm: from night 5 the hunt walks in through the open front door as a customer and turns under the tubes; the hunter
	// wears its form. Not with a relief in the bay, a watcher start or a shared shift (their own starts stand).
	// S6 Glimpses: a creature seen tonight starts the hunt where it was seen (after G-07's bay and G-05's watcher), and then the hunt does
	// not walk in at the door (S1): the glimpse already named its body. Asked once per hunt: nothing more is glimpsed tonight.
	// Review 8 Dec: not over G-07's bay, G-05's watcher, G-03's returned driver (its cause names the lot), the finale, a shared shift
	// or a turn still on the floor (S1 adopts that form where it stands).
	FVector2D GlimpseAt=FVector2D::ZeroVector; bool bGlimpseInside=false; FString GlimpseCause;
	const bool bGlimpseStart=S.Glimpse.HuntStart(!bReliefInside && !(WatcherNights() && S.WatcherStep>0) && !S.RemotePresent && !bFinale && !(Escaped<=0 && Returned>0) && !S.Turn.Busy(),
		XZ(S.M->Player->Pos),GlimpseAt,bGlimpseInside,GlimpseCause);
	S.BindTurn();
	const bool bTurnEntry=!bReliefInside && !(WatcherNights() && S.WatcherStep>0) && !S.RemotePresent && !bGlimpseStart && S.Turn.PlanDoorEntry(S.ShopperRole,Night,S.Punch);
	const bool bTurnAdopt=!bTurnEntry && !bReliefInside && !S.RemotePresent && S.Turn.AdoptHunt(); // S1 TrueForm (D319): the form in the shop is the hunter
	MakeFigure(S.M->Web,S.Alien,0,true);
	S.Alien.At=Pavement;
	// G-05 (s47.caliche.WatcherNights): a watcher that has come nearer starts the hunt where it stood. Step 0 keeps d312's pavement.
	const bool bWatcherStart=WatcherNights() && S.WatcherStep>0;
	if(bWatcherStart) S.Alien.At=S.ClearOfBlocks(WatcherHuntStart(S.WatcherStep,WatcherCameraOnly(Night)));
	if(bGlimpseStart) S.Alien.At=S.ClearOfCars(GlimpseAt); // S6 Glimpses (D321: never inside a parked car's walk block)
	// G-07: the uniform signed into the bay is the hunter. It starts where the clerk left it.
	if(bReliefInside) { S.Alien.At=S.ReliefWorker.At; S.ReliefWorker.Remove(); S.bReliefCopyInBay=S.bReliefCopyStays=false; }
	if(bWatcherStart && !bReliefInside)
	{
		// The eyes are the hunter now: they leave their spot, so no second figure glows where the hunt starts or takes the first shot.
		if(S.BinVisit==FState::EBin::Watching) S.RunFromBin();
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: watcher step %d, hunt starts at %.2f,%.2f (%s)"),
			S.WatcherStep,S.Alien.At.X,S.Alien.At.Y,*WatcherPlace(S.WatcherStep,WatcherCameraOnly(Night)));
	}
	S.Alien.Draw(S.M->Player,false);
	const bool bWalkedIn=bTurnEntry && S.Turn.BeginDoorEntry();
	if(bWalkedIn || bTurnAdopt) S47MidnightTurn::Show(S.Alien,false); // S1 TrueForm: held inside the customer until the light comes back
	// G-01: the copies standing by the hopper are gone when the hunt begins.
	const bool bWatchersLeft=!S.CopyWatchers.IsEmpty();
	S.ClearCopyWatchers();
	S.HuntTime=Escaped>0 ? 26+FMath::Min(S.Threats-1,4)*6 : 18;
	if(bFinale) S.HuntTime=30+FMath::Min(S.Threats-1,3)*6;
	S.HasLast=false; S.Repath=0; S.Lost=0; S.PreviousPlayer=XZ(S.M->Player->Pos);
	S.AgitatedTime=0.; S.PrepareCue=0;
	if(CalicheHuntTensionOn())
		FS47CalicheFx::TriggerPowerArc(S.M,S47Three::ToUE(Breaker.Aim));
	S.Footsteps={}; S.HeardRest=0.;
	S.ClearHide(true); if(S.HideActive()) S.LogHideReach(); // s47.caliche.HideRooms: a fresh round of the rooms each hunt
	S.Search=DoorOutside; S.HuntGoal=DoorOutside;
	// G-07: a hunter that starts inside the bay searches inside first (the till, then the patrol after it), so shut
	// outer doors never leave it without a path (review of 58dc07172, item 6a).
	if(bReliefInside) { S.Search=AtTill; S.HuntGoal=AtTill; S.AtDoor=2; }
	if(bGlimpseStart && bGlimpseInside)
	{
		// S6 Glimpses: seen inside, it searches from the till as G-07 does, and it holds where it stands (as a shot stuns it) until the
		// clerk has at least G-07's lead: the relief's spot in the bay to the till, at the hunter's chase pace (review 8 Dec).
		S.Search=AtTill; S.HuntGoal=AtTill; S.AtDoor=2;
		const double Lead=FVector2D::Distance(XZ(ReliefMark.Aim),AtTill)-FVector2D::Distance(GlimpseAt,XZ(S.M->Player->Pos));
		if(Lead>0.) S.ShotStun=FMath::Max(S.ShotStun,Lead/2.65);
	}
	FString Opening=S.Duo && !S.GazeSensitive ? TEXT("Two sets of feet: slow steps by the pumps, a low shape on all fours by the service bay.") : S.GazeSensitive
		? TEXT("A clicking figure at the pumps. Keep it in view. The bell switch on the back of the parts cabinets rings the shop till.")
		: TEXT("Footsteps at the pumps. Hide behind the blue parts cabinets or use their bell switch to draw it to the till.");
	// Hunt chain and watcher openings say where this hunter came from. A gaze hunt keeps its own instruction (keep it in view),
	// so there the cause is put in front of the gaze line instead of replacing it (review of 58dc07172, item 4).
	FString Cause, Hide;
	if(bReliefInside)
	{ Cause=TEXT("The uniform you signed into the service bay turns around."); Hide=TEXT(" Hide behind the blue parts cabinets or use their bell switch to draw it to the till."); }
	else if(Escaped<=0 && Returned>0)
	{ Cause=TEXT("Footsteps at the pumps. A driver you turned away has walked back out of the dark lot."); Hide=TEXT(" Hide behind the blue parts cabinets or use their bell switch."); }
	else if(bWatcherStart)
	{
		Cause=FString::Printf(TEXT("Footsteps %s, where the red points stood."),*WatcherPlace(S.WatcherStep,WatcherCameraOnly(Night)));
		Hide=TEXT(" Hide behind the blue parts cabinets or use their bell switch to draw it to the till.");
	}
	else if(bGlimpseStart) { Cause=GlimpseCause; Hide=TEXT(" Hide behind the blue parts cabinets or use their bell switch to draw it to the till."); } // S6 Glimpses
	if(bFinale)
	{
		// G-13: the opening line reads the contract back to the clerk: where the eyes stood, the faces taken, the uniform let in.
		Cause=FString::Printf(TEXT("Handover audit. Footsteps %s."),*WatcherPlace(S.WatcherStep,WatcherCameraOnly(Night)));
		if(!S.FinaleFaces.IsEmpty()) Cause+=FString::Printf(TEXT(" It answers to %s."),*S.FinaleFaces);
		if(S.bFinaleUniform) Cause+=TEXT(" A station uniform walks beside it.");
		Hide=TEXT(" Hold out until the day driver comes. The blue parts cabinets and their bell switch are where they were.");
	}
	// G-13: the finale's cause goes in front of the duo's description, which still says what the second body is.
	if(bFinale && S.Duo && !S.GazeSensitive) Hide=TEXT(" ")+Opening+Hide;
	if(!Cause.IsEmpty())
		Opening=Cause+(S.GazeSensitive ? FString(TEXT(" It clicks. Keep it in view. The bell switch on the back of the parts cabinets rings the shop till.")) : Hide);
	if(bWatchersLeft) Opening=TEXT("The red points by the refuse hopper go out. ")+Opening;
	// s47.caliche.HideRooms: name the new places once, in the same line (none in a shared shift: the latch is not shared).
	if(S.HideActive()) Opening+=TEXT(" The washrooms latch from inside. The janitor closet shuts.");
	// S1 TrueForm (D319): the hunt does not start at the pumps when it walks in at the door or is already standing in the shop
	if(bWalkedIn) Opening.ReplaceInline(TEXT("Footsteps at the pumps."),TEXT("The door chime. A customer walks in out of the dark."));
	else if(bTurnAdopt) Opening.ReplaceInline(TEXT("Footsteps at the pumps."),TEXT("What stood out of the skin has not left."));
	S.Say(Opening);
	if(Extra>0)
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hunt chain start, admitted %d, returned %d, relief in bay %d, threats %d, hunter at %.2f,%.2f, %.0f s"),
			Escaped,Returned,bReliefInside,S.Threats,S.Alien.At.X,S.Alien.At.Y,S.HuntTime);
	if(bFinale)
		UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: finale hunt night=%d marks=%d taken=%d threats=%d duo=%d gaze=%d step=%d at=%.2f,%.2f time=%.0f"),
			Night,S.FinaleMarks,S.bFinaleTaken,S.Threats,S.Duo,S.GazeSensitive,S.WatcherStep,S.Alien.At.X,S.Alien.At.Y,S.HuntTime);
	S.Bell();
}

// ---- G-13 contract ending (s47.caliche.ContractEnding) ----
bool FS47MidnightStation::ContractEndingOn() { return CVarCalicheContractEnding.GetValueOnGameThread()!=0; }

bool FS47MidnightStation::SoundsOn() { return CVarCalicheSounds.GetValueOnGameThread()!=0; }

bool FS47MidnightStation::WatcherNights() { return CVarCalicheWatcherNights.GetValueOnGameThread()!=0; }

bool FS47MidnightStation::CarryInjuryOn() { return CVarCalicheCarryInjury.GetValueOnGameThread()!=0; }

bool FS47MidnightStation::ReliefCopyHunts() { return CVarCalicheReliefCopyHunts.GetValueOnGameThread()!=0; }

bool FS47MidnightStation::UvTellsOn() { return CVarCalicheUvTells.GetValueOnGameThread()!=0; }

bool FS47MidnightStation::HuntLureOn() { return CVarCalicheHuntLure.GetValueOnGameThread()!=0; }

bool FS47MidnightStation::DeskRadioOn() { return CVarCalicheDeskRadio.GetValueOnGameThread()!=0; }

bool FS47MidnightStation::UpgradesOn() { return CVarCalicheShopUpgrades.GetValueOnGameThread()!=0; }

void FS47MidnightStation::Step(double Dt, bool bDriverInterview)
{
	if(State->On) { State->WashroomRolls.Step(State->M,Dt); State->Backrooms.StepFixtures(Dt); }
	if(State->On && State->Visitor==EVisitor::Leaving) State->CarryBag(Dt);
	auto& S=*State;
	if(S.On && S.Caught && Dt>0) S.Turn.Step(Dt); // S1 TrueForm (D319): the moment finishes (light, view) with the clerk down
	if(S.On && Dt>0) S.TakeFx.Step(Dt); // TAKE-FX: before the caught return, so a taking runs to its white with the clerk down
	if(S.On) S.TakeFreeze(S.Caught && !S.Crew.Active && S.TakeFx.HoldsReport()); // TAKE-FX: held still on the floor while it takes the clerk
	if(!S.On || Dt<=0 || !IsValid(S.M) || !S.M->Player || S.Caught) return;
	S.StepUvClues();
	S.StepDeskRadio(Dt,bDriverInterview);
	S.StepPatronUvAndTells(Dt);
	S.AgitatedTime=FMath::Max(0.,S.AgitatedTime-Dt);
	S.Backrooms.SetLatchAllowed(S.HideActive()); // s47.caliche.HideRooms: the washroom latch (cleared with the switch off or a partner on)
	S.StaffRoom.Step(S.HideActive(),Dt); // STAFF ROOM: out of the end locker when the hide rooms go off or the clerk walks out
	S.StepExtraClerk(Dt);
	S.StepDouble(Dt); S.StepBin(Dt);
	S.BinPile.Step(Dt); // BINPILE: the flies over the heap
	S.StepCopyWatchers(Dt);
	S.Turn.Step(Dt); // S1 TrueForm
	if(bDriverInterview) S.Glimpse.Settle(); else S.Glimpse.Step(Dt); // S6 Glimpses (review 8 Dec: the driver interview is a paper)
	if(!bDriverInterview) S.Odd.Step(Dt); // S3 Odd
	S.MoveWheel(Dt);
	S47GasBayDoor::Update(S.M);
	S.DrivePump(Dt);
	S.StepTraffic(Dt); // S4 TRAFFIC
	{ FVector2D Door; if(S.Traffic && !S.Threats && S.Traffic->TakeDriver(Door)) { S.TrafficDoor=Door; Arrive(S.TrafficAppearance,S.TrafficTag,S.TrafficPacket,S.TrafficRows); } }
	S.BagGroceries(Dt);
	S.WipeCheckout(Dt);
	S.Gore.Step(Dt,S.M->Player->Pos,S.M->Player->FloorY,S.ClerkHealth,S.Hand==EHand::Mop ? S.Mop.Get() : nullptr); // S2 GORE
	S.TintMop(S.Gore.MopWaterDirty()); // PLAY-1208 (s47.caliche.MopWater)
	S.DeathAnim.Step(Dt); // DEATHANIM: after the figures are drawn (a hit plays over the tall clerk's own clips)
	if (S.MorningDriver.Root.IsValid() || S.MorningDriver.Static.IsValid())
		S.MorningDriver.Draw(S.M->Player, false);
	S.AdvanceShiftEvents(Dt);
	S.AdvanceAisleVisitor(Dt);
	S.StepRecovery(Dt);
	if (S.ReloadTime > 0.)
	{
		S.ReloadTime = FMath::Max(0., S.ReloadTime - Dt);
		if (S.ReloadTime == 0.) { const int32 Cap = MaxRounds(); S.Cartridges = Cap; S.Say(FString::Printf(TEXT("Station pistol ready. %d rounds."), Cap)); }
	}
	if(S.SpillTime>0)
	{
		if(FVector2D::Distance(XZ(S.M->Player->Pos), XZ(Marks[3].Aim))>2.15) S.SpillTime=0;
		else if((S.SpillTime-=Dt)<=0)
		{
			S.Clean=true;
			if(S.Stain.IsValid()) S.Stain->SetVisibility(false);
			S.Say(TEXT("The concrete is dry. Forecourt checked."));
		}
	}
	if(S.Visitor!=EVisitor::Away)
	{
		const FVector2D Before=S.Patron.At;
		// S2 GORE: a local stops in the doorway at blood in the shop; a copy walks through it and leaves prints
		const bool GoreHold=S.Gore.HoldAtDoor(Dt,S.Patron.At,S.Visitor==EVisitor::Browsing,DoorOutside,DoorInside,S.Patron.Yaw);
		const bool PileHold=!GoreHold && S.BinPile.HoldPast(Dt,S.Patron.At,S.Visitor==EVisitor::Browsing,S.Patron.Yaw); // BINPILE: limbs over the rim
		const bool Moved=!GoreHold && !PileHold && S.Move(S.Patron,S.CustomerPath,1.55,Dt);
		if(GoreHold || PileHold) S.Patron.Draw(S.M->Player,false);
		S.Gore.VisitorStep(Before,S.Patron.At,S.M->Player->GroundAt(S.Patron.At.X,S.Patron.At.Y,ShopFloor));
		S.ChimeIfCrossed(Before,S.Patron.At); // CALICHE-SOUNDS-20261208
		if(S.CustomerPath.IsEmpty())
		{
			if(S.Visitor==EVisitor::Browsing)
			{
				if((S.BrowseTime-=Dt)<=0)
				{
					bool Detour=false;
					if (S.RequestedRows)
					{
						S.ReserveRequest=S.RequestedRows;
						if (FVector2D::Distance(S.Patron.At,XZ(Marks[2].Stand))<.7)
							S.ReserveRequest=S.Retail.PickForCounter(S.RequestedRows,false);
						S.DisplaySales+=FMath::CountBits(uint32(S.RequestedRows^S.ReserveRequest));
						S.RequestedRows=0;
						S.UpdateStockDisplay();
					}
					if (S.CheckedSecondShelf && S.ReserveRequest && FVector2D::Distance(S.Patron.At,ReserveVisit)<.7)
					{
						S.UnavailableRows=S.Retail.PickForCounter(S.ReserveRequest,true);
						S.ReserveSales+=FMath::CountBits(uint32(S.ReserveRequest^S.UnavailableRows));
						S.ReserveRequest=0;
						S.UpdateStockDisplay();
					}
					const bool CupsInAisle=!S.Binned && S.Hand!=EHand::Trash;
					if(!S.CheckedSecondShelf && (CupsInAisle || S.ReserveRequest))
					{
						S.CheckedSecondShelf=true;
						auto Route=S.Path(S.Patron.At,ReserveVisit);
						if(!Route.IsEmpty() && !S.Path(ReserveVisit,AtTill).IsEmpty())
						{
							S.CustomerPath=MoveTemp(Route);
							S.BrowseTime=1.6;
							S.Say(CupsInAisle ? TEXT("The customer steps around the discarded cups and tries the next shelf.")
								: TEXT("The customer finds the shelf picked over and checks the next aisle."));
							Detour=true;
						}
					}
					if(!Detour)
					{
						// An inaccessible reserve cannot supply the till.
						S.UnavailableRows |= S.ReserveRequest;
						S.ReserveRequest=0;
						S.Visitor=EVisitor::ToTill;
						S.CustomerPath=S.Path(S.Patron.At,AtTill);
							UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: shopper heading to till, front stock %d/%d/%d, reserve %d/%d/%d, cups in aisle %d, browsed extra aisle %d"),
								S.Retail.Stock(0),S.Retail.Stock(1),S.Retail.Stock(2),S.Retail.ReserveStock(0),S.Retail.ReserveStock(1),S.Retail.ReserveStock(2),CupsInAisle,S.CheckedSecondShelf);
					}
				}
			}
			else if(S.Visitor==EVisitor::ToTill)
			{
				if(FVector2D::Distance(S.Patron.At,AtTill)<.15)
				{
					S.Visitor=EVisitor::Waiting; S.Patron.Yaw=90.; S.DriverLookTime=0.;
					S.ShowTag(); S.PutPacketOnCounter(); if(!S.CounterBell()) S.Bell(); // CALICHE-SOUNDS-20261208: the desk bell
					// s47.caliche.CloserLook: the first tag of the session says how to read it closer (once; nothing with the switch off).
					const FString LensHint=S47MidnightCloserLook::On() && S47MidnightCloserLook::TakeHint()
						? S47Gamepad::Hint(FString::Printf(TEXT(" Hold %s for a closer look."),*S47Keys::Said(TEXT("zoom"))),
							FString::Printf(TEXT(" Hold %s for a closer look."),*S47Gamepad::Label(TEXT("zoom")))) : FString();
					S.Say(FString(S.Packet==ES47MapPacket::None ? TEXT("The customer lays a brass key tag beside the till.")
						: TEXT("The customer puts a key tag down and a separate packet of county maps beside the groceries."))+LensHint);
					if(S.Patron.Rig && S.Patron.Rig->Mesh.IsValid())
					{
						const auto* Skin=S.Patron.Rig->Mesh.Get();
						UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche customer world: feet %.2f/%.2f floor %.2f; bounds %s half %s shown %d"),
							S.Patron.At.X,S.Patron.At.Y,S.M->Player->GroundAt(S.Patron.At.X,S.Patron.At.Y,ShopFloor),*Skin->Bounds.Origin.ToString(),*Skin->Bounds.BoxExtent.ToString(),Skin->IsVisible());
					}
					UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche shift: till reached; physical tag %s, stamp %s, %d parts"),*FS47MidnightCounter::TagShape(S.ObservedTag),*FS47MidnightCounter::TagStamp(S.ObservedTag),S.TagParts.Num());
				}
				else if((S.BrowseTime-=Dt)<=0)
				{
					S.Front(true); S.CustomerPath=S.Path(S.Patron.At,AtTill); S.BrowseTime=1.;
				}
			}
			else if(S.Visitor==EVisitor::Leaving)
			{
				S.Visitor=EVisitor::Away; S.ClearCarry();
				if(S.bCopyLeaving) S.StandCopyWatcher(); // G-01: the copy stays by the hopper with red eyes
				else { ++S.RoadExits; S.Patron.Remove(); if(S.Traffic) S.Traffic->DriverLeft(); } // S4 TRAFFIC: a local drives off, a copy's car stays
				if(S.PendingAppearance!=INDEX_NONE) { const int32 A=S.PendingAppearance; S.PendingAppearance=INDEX_NONE; Arrive(A,S.PendingTag,S.PendingPacket,S.PendingShopperRows); }
			}
			else if (!Moved && S.Visitor == EVisitor::Waiting)
			{
				S.DriverLookTime = FMath::Max(0., S.DriverLookTime - Dt);
				double TargetYaw = S.DriverLookTime > 0. ? S.DriverLookYaw : 90.;
				if ((bDriverInterview || S.DriverSpeech.Speaking()) && S.DriverLookTime <= 0.)
				{
					const FVector2D ToClerk = XZ(S.M->Player->Pos) - S.Patron.At;
					TargetYaw = FMath::RadiansToDegrees(FMath::Atan2(ToClerk.Y, ToClerk.X));
				}
				S.Patron.Yaw = FMath::FixedTurn(S.Patron.Yaw, TargetYaw, 180. * Dt);
				S.Patron.Draw(S.M->Player, false);
			}
		}
	}
	S.StepRestless(Dt); // S5 Restless: after the patron's own move, so a customer at the shelves faces the shelf
	if(!S.Threats) return;
	// S1 TrueForm: the hunter stands where the turned customer stood once the light is back; until then the hunt waits.
	{
		FVector2D TurnAt; double TurnYaw=0.;
		if(S.Turn.TakeHunterRelease(TurnAt,TurnYaw))
		{
			S.Alien.At=S.ClearOfCars(TurnAt); S.Alien.Yaw=TurnYaw; S47MidnightTurn::Show(S.Alien,true); S.Alien.Draw(S.M->Player,false); // D320: never inside a parked car
			// D319: let go inside the shop, it searches from the till as G-07's relief hunter does (shut outer doors never strand it)
			if(S.Turn.ReleasedFrom()!=S47MidnightTurn::ESite::Bin) { S.Search=AtTill; S.HuntGoal=AtTill; S.AtDoor=2; S.HuntPath.Reset(); S.Repath=0.; }
		}
		if(S.Turn.HoldsHunter()) return;
	}
	S.HuntTime-=Dt;
	if(S.Crew.Active)
	{
		S.StepSharedRescue(Dt);
		if(S.Caught) return;
	}
	if(S.HuntTime<=0)
	{
		if(S.Crew.Active)
		{
			if(S.Crew.Downed()!=INDEX_NONE) { S.Alien.Remove(); return; }
			S.Crew.Close(S.Crew.Clerk[0].Condition==ES47ClerkCondition::Lost ? TEXT("station clerk missing") : TEXT("shift survived"));
			S.Caught=S.Crew.Clerk[0].Condition==ES47ClerkCondition::Lost; S.ApplyClerkCondition(0);
			if(S.Caught) S.TakeFxPlay(S47MidnightTakeFx::EKind::Taken,XZ(S.M->Player->Pos),0); // TAKE-FX: the one left down is gone
		}
		if(S.InVent) S.SetVent(false);
		S.SensorReady=false;
		if(S.Hand==EHand::Sensor) { S.Hand=EHand::Empty; S.SensorPlace=ESensorPlace::Rack; S.SetSensorAt(SensorRack); }
		S.Threats=0; if(S.Brace==FState::EBrace::Fastened) S.BraceDoorOpen(true); S.ClearBrace(); S.Alien.Remove(); S.Leaper.Remove(); S.Say(TEXT("The footfalls recede beyond the pump island.")); 
		S.ClearHide(false); // s47.caliche.HideRooms: the round ends with the hunt; a latched clerk lifts the latch to leave
		S.StaffRoom.HuntEnds(); // STAFF ROOM
		return;
	}
	FVector2D Player=XZ(S.M->Player->Pos);
	double Range=FVector2D::Distance(S.Alien.At,Player);
	double Pace=FVector2D::Distance(S.PreviousPlayer,Player)/Dt;
	S.PreviousPlayer=Player;
	if(S.InVent && FVector2D::Distance(Player,VentPocket)>.9) { S.InVent=false; S.M->Player->bHideLock=false; }
	S.StepTripAlarm(Dt);
	S.StepLeaper(Dt);
	if(S.Caught) return;
	S.VentRest=FMath::Max(0.,S.VentRest-Dt);
	S.TrackerRecovery=FMath::Max(0.,S.TrackerRecovery-Dt);
	S.CallCooldown=FMath::Max(0.,S.CallCooldown-Dt);
	S.ListenForBell=FMath::Max(0.,S.ListenForBell-Dt);
	const double Y=S.M->Player->GroundAt(S.Alien.At.X,S.Alien.At.Y,ShopFloor);
	if(S.HoldUnderGaze(Dt,Y)) { S.Footsteps.Fade(Dt); return; }
	if(S.ShotStun>0.) { S.ShotStun=FMath::Max(0.,S.ShotStun-Dt); S.Footsteps.Fade(Dt); return; }
	S.StepBrace(Dt);
	if(S.CheckDoors(Dt) || S.InspectGrille(Dt)) { S.Footsteps.Fade(Dt); return; }
	// s47.caliche.HideRooms: at a back door it opens, listens or knocks; while it does, it does not walk.
	const bool bHide=S.HideActive();
	if(bHide) { S.ClerkPace=Pace; if(S.StepHideRooms(Dt)) { S.Footsteps.Fade(Dt); return; } }
	// STAFF ROOM: the end locker by the hide rooms' rules (no latch): at its front it tries the door or listens and moves on.
	if(bHide)
	{
		double LockerYaw=S.Alien.Yaw;
		switch(S.StaffRoom.StepHunter(Dt,S.Alien.At,S.HideNow-S.LastSightAt,S.LastSightPos,LockerYaw))
		{
		case FS47MidnightStaffRoom::EHunter::Busy:
		{
			// TAKE-FX: it stands at the clerk's locker and listens, then moves on (near); a locker torn open strikes below (grab)
			const bool bListen=S.StaffRoom.HunterListening();
			if(bListen && !S.TakeLockerNear) S.TakeFxPlay(S47MidnightTakeFx::EKind::Near,XZ(S.M->Player->Pos),0);
			S.TakeLockerNear=bListen;
			S.Alien.Yaw=LockerYaw; S.Alien.Draw(S.M->Player,false); S.Footsteps.Fade(Dt); return;
		}
		case FS47MidnightStaffRoom::EHunter::Found:
			S.HasLast=true; S.LastSeen=XZ(S.M->Player->Pos); S.Lost=0.; ++S.HideFound;
			S.Strike(25,TEXT("The locker door is torn open. Cold fingers drag you out by the collar."));
			S.TrackerRecovery=FMath::Max(S.TrackerRecovery,FS47MidnightHide::BreakStun);
			if(S.Caught) return;
			break;
		case FS47MidnightStaffRoom::EHunter::None: S.TakeLockerNear=false; break;
		}
	}
	const FVector Origin=S47Three::ToUE(S.Alien.At.X,Y+1.55,S.Alien.At.Y);
	const bool LocalSeen=S.SeesClerk(0,Origin);
	const bool ReliefSeen=S.Crew.Active && S.SeesClerk(1,Origin);
	S.ChasingGuest=ReliefSeen && (!LocalSeen || FVector2D::Distance(S.Alien.At,S.Partner.At)<Range);
	if(S.ChasingGuest) { Player=S.Partner.At; Range=FVector2D::Distance(S.Alien.At,Player); Pace=S.RemotePace; }
	const bool Low=S.ChasingGuest ? S.RemoteEye<1.31 : S.M->Player->CrouchK>.5;
	const bool Seen=LocalSeen || ReliefSeen;
	if(bHide && Seen) { S.LastSightAt=S.HideNow; S.LastSightPos=Player; }
	S.HeardRest=FMath::Max(0.,S.HeardRest-Dt);
	const bool Shared=S.Crew.Active;
	const bool Stepping=Shared && (S.ChasingGuest || S.Crew.Clerk[0].Condition==ES47ClerkCondition::Working) &&
		S.Threats>=2 && !Low && Pace>2.45 && Pace<5.5 && Range<11.;
	const double Before=S.Footsteps.Listening;
	const bool Located=!Shared && S.Threats>=2 && S.Footsteps.Step(Dt,Pace,Range,
		Seen || S.InVent || S.M->Player->bCrouch || S.ListenForBell>0.,Player);
	if (!Shared && Before<.65 && S.Footsteps.Listening>=.65 && S.HeardRest<=0.)
	{
		S.Say(TEXT("Your heel catches the concrete. The other footsteps pause. Crouch to move quietly."));
		S.HeardRest=8.;
	}
	if((Stepping || Located) && !Seen && !S.HasLast && (Located || S.HeardRest<=0.))
	{
		S.Say(TEXT("Your boots scuff the concrete. Outside the footsteps stop, then turn toward the sound."));
		S.HeardRest=8.;
	}
	// A real sighting supersedes the remote bell. The clerk's position is never the bell target.
	if(Seen)
	{
		S.ListenForBell=0.;
		if(!S.InVent && FVector2D::Distance(Player,XZ(Vent.Stand))>2.5) { S.InspectVent=false; S.VentCheck=0.; }
	}
	else if(!S.InspectVent && S.VentRest<=0. && S.BrokenDoor!=INDEX_NONE && FVector2D::Distance(S.Alien.At,XZ(Vent.Stand))<3.)
	{
		S.InspectVent=true;
	}
	if(Seen || ((Stepping || Located) && S.ListenForBell<=0.))
	{
		S.HasLast=true; S.LastSeen=Located ? S.Footsteps.LastSound : Player; S.Lost=0.;
	}
	else if(S.HasLast && (S.Lost+=Dt)>4.5) S.HasLast=false;
	if(!Seen && !S.HasLast && !S.ChasingGuest && S.Gore.Scent(S.Alien.At,S.LastSeen)) { S.HasLast=true; S.Lost=0.; } // S2 GORE: it follows the blood trail
	if(Seen && Range<.95)
	{
		if(S.TrackerRecovery<=0.)
		{
			if(S.ChasingGuest) { S.Crew.Hit(1,25); S.TakeFxPlay(S47MidnightTakeFx::EKind::Grab,S.Partner.At,1); } // TAKE-FX: the relief, seen from here
			else S.Strike(25,TEXT("Cold fingers rake your sleeve."));
			S.TrackerRecovery=1.3;
			UE_LOG(LogS47MidnightStation,Display,TEXT("Caliche hunt: tracker struck at %.2f m, clerk health %d"),Range,S.ClerkHealth);
		}
		return;
	}
	if(S.TrackerRecovery>.65) return;
	if (!Shared && !Seen && !S.HasLast && S.ListenForBell<=0. && !S.InspectVent && S.Footsteps.Listening>=.65)
	{
		S.Alien.Draw(S.M->Player,false); return;
	}
	if((S.Repath-=Dt)<=0)
	{
		S.Repath=.75;
		if(S.ListenForBell>0.) S.HuntGoal=AtTill;
		else if(S.InspectVent) S.HuntGoal=XZ(Vent.Stand);
		// s47.caliche.HideRooms: out of sight, a door in the way of the trail (OpenTheWay) comes first; a room check waits for the trail to go cold.
		else if(S.HasLast && !(bHide && !Seen && !S.HideQueue.IsEmpty() && S.HideQueue[0]==S.HideWayDoor)) S.HuntGoal=S.LastSeen;
		else if(bHide && !S.HideQueue.IsEmpty()) S.HuntGoal=S.HideGoal();
		else
		{
			const FVector2D Patrol[]={DoorOutside, AtTill, S47OneStation::AroundRack(FVector2D(7978.48,2076.78)), BayInside, // (ONE-STATION: off the rack)
				{7971.42,2084.48},{7967.82,2079.08},{7971.40,2075.81},BayOutside,Pavement};
			const bool Reached=FVector2D::Distance(S.Alien.At,S.Search)<.45;
			bool Rooms=false;
			if(Reached || S.HuntPath.IsEmpty())
			{
				// s47.caliche.HideRooms: after the till it looks into the washrooms, after the stockroom the janitor closet.
				Rooms=bHide && Reached && S.QueueRoomsAfter(S.Search);
				if(!Rooms)
				{
					S.Search=Patrol[S.AtDoor%UE_ARRAY_COUNT(Patrol)];
					++S.AtDoor;
				}
			}
			S.HuntGoal=Rooms ? S.HideGoal() : S.Search;
		}
		S.HuntPath=S.Path(S.Alien.At,S.HuntGoal);
		// s47.caliche.HideRooms: a shut back door in the way is opened, not walked round by the front; a room it cannot reach is dropped.
		if(bHide && S.HuntPath.IsEmpty() && S.OpenTheWay(S.HuntGoal)==0 && !S.HideQueue.IsEmpty() && S.HuntGoal.Equals(S.HideGoal(),.01))
		{
			UE_LOG(LogS47MidnightStation,Display,TEXT("S47 Midnight: hide gave up on %s, no way there"),*FS47MidnightBackrooms::DoorName(S.HideQueue[0]));
			S.EndHide();
		}
		if(S.HuntPath.IsEmpty() && S.DoorRest<=0)
		{
			const int32 Near=FVector2D::DistSquared(S.Alien.At,DoorOutside)<FVector2D::DistSquared(S.Alien.At,BayOutside)?0:1;
			for(int32 K=0; K<2; ++K)
			{
				const int32 D=(Near+K)%2;
				if(!S.Shut(D)) continue;
				S.HuntPath=S.Path(S.Alien.At,D==0?DoorOutside:BayOutside);
				if(!S.HuntPath.IsEmpty()) break;
			}
		}
	}
	const FVector2D HunterWas=S.Alien.At;
	const double ChaseSpeed=(S.HasLast||S.ListenForBell>0.) ? (S.AgitatedTime>0. && CalicheHuntTensionOn() ? 3.05 : 2.65) : 1.45;
	S.Move(S.Alien,S.HuntPath,ChaseSpeed,Dt);
	S.HunterFootfall(FVector2D::Distance(HunterWas,S.Alien.At)); // CALICHE-SOUNDS-20261208
	S.Gore.HunterStep(HunterWas,S.Alien.At,Y); // S2 GORE: prints where it trod in blood
}

