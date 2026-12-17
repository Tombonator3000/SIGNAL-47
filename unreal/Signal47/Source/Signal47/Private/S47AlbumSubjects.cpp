// story/albumSubjects.ts
#include "S47AlbumSubjects.h"
#include "S47PhotoLoop.h"
#include "S47Props.h"
#include "S47TownLayer.h"
#include "S47Herd.h"
#include "S47FarmWorld.h"
#include "S47Town.h"
#include "S47Cutouts.h"
#include "S47NinthModel.h"

#include "S47Away.h"
#include "S47ConsoleKit.h"
#include "S47DecoderDesk.h"
#include "S47Geo.h"
#include "S47MotelV2.h"
#include "S47Predecessor.h"
#include "S47SaroNoRadio.h"
#include "S47Story.h"
#include "S47Main.h"
#include "S47Truck.h"
#include "S47Walker.h"
#include "S47Web.h"
#include "S47World.h"
#include "S47TownRemodelPlan.h"
#include "S47CountyMap.h"
#include "S47Three.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Level.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
static bool ProjectCountyRadio(FVector& DoorPoint, FVector& WindowPoint, UWorld* World,
    USceneComponent* Front, AStaticMeshActor* Glass, const S47TownRemodelPlan::FPlan& Radio)
{
    using namespace S47TownRemodelPlan;
    if (Radio.Id!=TEXT("radio") || !World || !IsValid(Front) || !Front->IsRegistered() || !IsValid(Glass)
        || Glass->GetWorld()!=World || Glass->IsHidden()
        || !Glass->ActorHasTag(TEXT("S47TownPart.radio.SM_TR_Radio_Glass"))) return false;
    const auto* Pane=Glass->GetStaticMeshComponent();
    auto* Lobby=Front->GetOwner();
    if (!IsValid(Pane) || !Pane->IsRegistered() || !Pane->IsVisible() || Pane->bHiddenInGame
        || !Pane->GetStaticMesh()
        || !IsValid(Lobby) || Lobby->GetWorld()!=World || Lobby->IsHidden()
        || !Lobby->ActorHasTag(TEXT("S47TownPart.radio.SM_TR_Radio_Interior_Reception"))
        || !Front->ComponentHasTag(TEXT("S47Use.RadioFront"))
        || Front->GetAttachParent()!=Lobby->GetRootComponent()
        || Front->IsUsingAbsoluteLocation() || Front->IsUsingAbsoluteRotation() || Front->IsUsingAbsoluteScale()) return false;
    const FDoor* Entry=nullptr;
    for (const FDoor& D : Radio.Doors)
        if (D.Id==TEXT("E1")) { if (Entry) return false; Entry=&D; }
    const FAnchor* Window=nullptr;
    for (const FAnchor& A : Radio.Anchors)
        if (A.Id==TEXT("studio_window")) { if (Window) return false; Window=&A; }
    if (!Entry || !Entry->bExterior || Entry->Height<=0. || !Window || Window->Kind!=TEXT("photo")) return false;
    const auto Pin=Front->GetComponentTransform();
    const auto Frame=Pane->GetComponentTransform();
    for (const auto& T : {Pin,Frame})
        if (!T.IsValid() || !T.GetScale3D().Equals(FVector::OneVector,.0001)
            || !T.GetUnitAxis(EAxis::Z).Equals(FVector::UpVector,.0001)) return false;
    const auto& L=Window->At;
    const auto Studio=S47Three::ToThree(Frame.TransformPosition(FVector(L.X,-L.Y,L.Z)*100.));
    const auto Door=S47Three::ToThree(Pin.TransformPosition(FVector(0.,0.,Entry->Height*50.)));
    if (Studio.ContainsNaN() || Door.ContainsNaN()) return false;

    DoorPoint=Door;
    WindowPoint=Studio;
    return true;
}

// Resolve only actors in the current level instance. Re-read both transforms at shutter time.
static bool CountyRadioPoints(UWorld* World, FVector& DoorPoint, FVector& WindowPoint)
{
    ULevel* const RadioLevel = S47CountyMap::FindLayer(World, S47CountyMap::Radio);
    if (!RadioLevel) return false;
    AStaticMeshActor* Glass=nullptr;
    USceneComponent* Front=nullptr;
    AActor* Reception=nullptr;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        if (It->ActorHasTag(TEXT("S47TownPart.radio.SM_TR_Radio_Glass")))
        {
            if (Glass) return false;
            Glass=Cast<AStaticMeshActor>(*It);
            if (!Glass) return false;
        }
        if (!It->ActorHasTag(TEXT("S47TownPart.radio.SM_TR_Radio_Interior_Reception"))) continue;
        if (Reception) return false;
        Reception=*It;
        auto* Root=Cast<UStaticMeshComponent>(Reception->GetRootComponent());
        if (!IsValid(Root) || !Root->IsRegistered() || !Root->IsVisible() || Root->bHiddenInGame || !Root->GetStaticMesh()) return false;
        TInlineComponentArray<USceneComponent*> Parts(Reception);
        for (auto* Part : Parts)
        {
            if (!Part->ComponentHasTag(TEXT("S47Use.RadioFront"))) continue;
            if (Front) return false;
            Front=Part;
        }
    }
    if (!Front || !Glass || Reception==Glass ||
        Reception->GetLevel()!=RadioLevel || Reception->GetLevel()!=Glass->GetLevel()) return false;
    // Only the local contract is immutable. Never cache a world position.
    static TWeakObjectPtr<UWorld> LoadedWorld;
    static S47TownRemodelPlan::FPlan Plan;
    if (LoadedWorld.Get()!=World)
    {
        FString Why;
        bool Missing=false;
        S47TownRemodelPlan::FPlan Candidate;
        if (!Candidate.Load(TEXT("radio"),Why,Missing) || Missing || Candidate.bSide) return false;
        Plan=MoveTemp(Candidate);
        LoadedWorld=World;
    }
    return ProjectCountyRadio(DoorPoint,WindowPoint,World,Front,Glass,Plan);
}

	// [object key, name, size m, farthest m, weight, things that count as one]
	struct FThing { const TCHAR* Key; const TCHAR* Name; double R, Max, W; const TCHAR* Group; };
	const FThing ROOM[] = {
		{ TEXT("rack"), TEXT("the receivers"), 0.9, 11, 1, nullptr }, { TEXT("phone"), TEXT("the phone"), 0.2, 6, 1, nullptr }, { TEXT("mug"), TEXT("my coffee"), 0.12, 3, 0.8, nullptr },
		{ TEXT("coffeePot"), TEXT("the coffee pot"), 0.2, 5, 0.8, nullptr }, { TEXT("printer"), TEXT("the printer"), 0.4, 8, 0.8, nullptr }, { TEXT("clock"), TEXT("the clock"), 0.25, 10, 1, nullptr },
		{ TEXT("opsTerminal"), TEXT("the tracking terminal"), 0.4, 8, 1, nullptr }, { TEXT("halley"), TEXT("the Halley poster"), 0.6, 10, 1.1, nullptr }, { TEXT("decoder"), TEXT("the signal processor"), 0.5, 8, 1, nullptr },
		{ TEXT("map"), TEXT("the map on the wall"), 0.8, 10, 0.9, nullptr }, { TEXT("telex"), TEXT("the telex"), 0.4, 8, 0.8, nullptr }, { TEXT("radio"), TEXT("the radio"), 0.25, 6, 0.8, nullptr },
	};
	const FThing ANNEX[] = { { TEXT("vending"), TEXT("the vending machine"), 0.8, 12, 1, nullptr }, { TEXT("fieldBoxModel"), TEXT("the field box"), 0.4, 6, 1, nullptr }, { TEXT("recPhoneModel"), TEXT("the phone in the records room"), 0.2, 6, 1, nullptr } };
	const FThing YARD_THINGS[] = { { TEXT("motorBus"), TEXT("the S-03 motor cabinet"), 0.8, 25, 1, nullptr }, { TEXT("vane"), TEXT("B-12"), 0.7, 45, 1.2, nullptr }, { TEXT("wetBench"), TEXT("the wet bench"), 1.2, 8, 1, nullptr }, { TEXT("r07"), TEXT("R-07"), 0.4, 25, 1, nullptr } };
	const FThing STATION[] = {
		{ TEXT("hutDoor"), TEXT("the field hut"), 3, 260, 1.3, nullptr }, { TEXT("transit"), TEXT("the transit"), 0.6, 30, 1.1, nullptr }, { TEXT("markerA"), TEXT("fixed point A"), 0.4, 60, 1.3, nullptr },
		{ TEXT("markerB"), TEXT("fixed point B"), 0.4, 60, 1.2, nullptr }, { TEXT("stakesC"), TEXT("the stakes along C"), 3, 80, 1.2, nullptr }, { TEXT("cable"), TEXT("the cut cable"), 0.3, 12, 1.5, nullptr },
		{ TEXT("lamp"), TEXT("the field lamp"), 0.5, 60, 0.9, nullptr }, { TEXT("gate"), TEXT("the gate"), 2.4, 120, 0.9, nullptr }, { TEXT("receiver"), TEXT("the receiver"), 0.4, 6, 1.1, nullptr },
		{ TEXT("fieldPhone"), TEXT("the field telephone"), 0.3, 6, 1, nullptr }, { TEXT("diagram"), TEXT("the diagram on the wall"), 0.4, 5, 0.9, nullptr },
	};
	const FThing ROOM6[] = { { TEXT("tv"), TEXT("the television"), 0.5, 8, 1, nullptr }, { TEXT("walkie"), TEXT("the walkie-talkie"), 0.2, 4, 1.1, nullptr }, { TEXT("photo"), TEXT("the photograph by the bed"), 0.2, 4, 1, nullptr },
		{ TEXT("bed"), TEXT("the bed"), 1, 8, 0.6, nullptr }, { TEXT("phone"), TEXT("the phone"), 0.2, 5, 0.8, nullptr } };
	// ROOM6-FREEFORM-20261122 (A9, s47.motel.Room6): room 6 as Reyes's room in Freeform: N. Vega and her field radio are put away there
	// (FS47Predecessor's dressing), and Reyes's cards are up on the wall over the bed (their proxies with them).
	const FThing ROOM6_REYES[] = { { TEXT("tv"), TEXT("the television"), 0.5, 8, 1, nullptr }, { TEXT("photo"), TEXT("the snapshot on the dresser"), 0.2, 4, 1, nullptr },
		{ TEXT("bed"), TEXT("the bed"), 1, 8, 0.6, nullptr }, { TEXT("phone"), TEXT("the phone"), 0.2, 5, 0.8, nullptr },
		{ TEXT("fieldCard"), TEXT("the cards on the wall"), 0.35, 5, 1.2, nullptr }, { TEXT("correction"), TEXT("the tally on the wall"), 0.2, 4, 1.1, nullptr } };
	const FThing DINER[] = {
		{ TEXT("sign"), TEXT("the Mesa Diner sign"), 3, 900, 2.5, TEXT("diner") }, { TEXT("door"), TEXT("Mesa Diner"), 7, 500, 1.4, TEXT("diner") }, { TEXT("waitress"), TEXT("the waitress"), 0.4, 15, 2.5, nullptr },
		{ TEXT("driver"), TEXT("the driver"), 0.4, 15, 2.5, nullptr }, { TEXT("counter"), TEXT("the counter"), 2, 12, 0.7, nullptr }, { TEXT("jukebox"), TEXT("the jukebox"), 0.6, 12, 1, nullptr },
		{ TEXT("booth"), TEXT("the booth"), 0.9, 10, 0.7, nullptr }, { TEXT("clipping"), TEXT("the clipping on the wall"), 0.4, 5, 1.1, nullptr }, { TEXT("payphone"), TEXT("the payphone"), 0.3, 8, 0.9, nullptr },
		{ TEXT("coffee"), TEXT("the coffee"), 0.2, 3, 0.8, nullptr }, { TEXT("menu"), TEXT("the menu"), 0.6, 6, 0.8, nullptr }, { TEXT("rig"), TEXT("the rig on the lot"), 6, 200, 1.2, nullptr },
	};
	// world/geo.ts MOTEL_GLOWS[0]: the sign's red, in the numbers the motel was built in (before MOTEL_AT)
	const double MOTEL_SIGN[3] = { -30.4, 5.8, 30.2 };
}

namespace S47AlbumSubjects
{
	const TCHAR* CARDBOARD() { return TEXT("The cardboard alien. Who keeps moving it?"); }
	const TCHAR* JACKET() { return TEXT("Someone in a SARO jacket, standing out there. I was the only one on shift."); }
	const TCHAR* NINTH_PRINT() { return TEXT("The ninth one from the pasture, inside the fence. Not a drop of blood."); }

	bool RoomHas(const TCHAR* Key, bool bNoRadio)
	{
		if (bNoRadio && FCString::Strcmp(Key, TEXT("radio")) == 0) return false;
		for (const FThing& T : ROOM) if (FCString::Strcmp(Key, T.Key) == 0) return true;
		return false;
	}

	TArray<FS47Subject> AlbumSubjects(const FS47SubjectDeps& D)
	{
		TArray<FS47Subject> Out;
		US47Main* M = D.M;
		AS47Web* Web = M ? M->Web.Get() : nullptr;
		if (!Web) return Out;
		/** Where a shown object is (world terms), raised by dy; unset when it or a parent is hidden. */
		auto P = [](const FS47Obj& O, double Dy = 0) -> TOptional<FVector>
		{
			if (!O || !O.Shown()) return {};
			FVector W = O.WorldPosition(); W.Y += Dy;
			return W;
		};
		auto Add = [&Out](const FString& Name, const TArray<TOptional<FVector>>& At, TFunctionRef<void(FS47Subject&)> O)
		{
			FS47Subject S;
			S.Name = Name;
			for (const TOptional<FVector>& Pt : At) if (Pt) S.At.Add(*Pt);
			if (!S.At.Num()) return;
			O(S);
			Out.Add(S);
		};
		const bool bNoRadio = S47SaroNoRadio::On();
		UWorld* const Scene = Web->GetWorld();
		const bool bCountyE = S47CountyMap::IsCountyE(Scene);
		auto Things = [&](const FString& Prefix, const FThing* List, int32 N)
		{
			for (int32 I = 0; I < N; ++I)
			{
				const FThing& T = List[I];
				// NO-RADIO-20261125: the control room's radio is gone (its node hidden too, so its spot names nothing)
				if (List == ROOM && !RoomHas(T.Key, bNoRadio)) continue;
				if (bCountyE && T.Group && FCString::Strcmp(T.Group,TEXT("1420"))==0) continue;
				Add(T.Name, { P(Web->Obj(Prefix + T.Key)) }, [&T](FS47Subject& S) { S.R = T.R; S.Max = T.Max; S.W = T.W; if (T.Group) S.Group = T.Group; });
			}
		};
		const FS47Cam Camera = FS47Cam::Of(M->Player);
		const FVector Cam = Camera.Pos;
		const bool bOpen = D.Outdoors && D.Outdoors(), bNight = D.Night && D.Night();
		US47World* World = M->World;
		const FString Area = World ? World->Area : Web->Area();

		// County E keeps the saro leg while driving across the county and on exit.
		// Resolve its actual radio actors regardless of the legacy road/diner branch.
		const double Day = FMath::Fmod(FMath::Fmod(D.Clock ? D.Clock() : 0, 86400.0) + 86400.0, 86400.0);
		const bool bOnAir = Day < 4 * 3600 || Day > 20 * 3600;
		const FThing Studio = { TEXT("studio"), bOnAir ? TEXT("Earl at the microphone") : TEXT("the studio"), 1.5, 40, bOnAir ? 1.8 : 1.0, TEXT("1420") };
		const FThing AMDoor = { TEXT("amDoor"), TEXT("1420 AM"), 1.5, 120, 1, TEXT("1420") };
		if (bCountyE)
		{
			FVector DoorPoint, WindowPoint;
			if (CountyRadioPoints(Scene, DoorPoint, WindowPoint))
			{
				auto RadioSubject = [&Add](const FThing& T, const FVector& Point)
				{
					Add(T.Name, { Point }, [&T](FS47Subject& S)
					{
						S.R = T.R; S.Max = T.Max; S.W = T.W; S.Group = T.Group;
					});
				};
				RadioSubject(Studio, WindowPoint);
				RadioSubject(AMDoor, DoorPoint);
			}
		}

  // Ordinary Freeform cattle: subjects follow the actual shown herd and its
  // mode-reconciled root, never the Story ninth-cow photo/event identities.
  if(bCountyE)
  {
   FBox FarmBox(ForceInit);
   if(Scene&&Scene->PersistentLevel)for(AActor* A:Scene->PersistentLevel->Actors)
   {
    if(!IsValid(A)||A->IsHidden())continue;
    if(A->ActorHasTag(TEXT("S47County.Farm.Barn"))||A->ActorHasTag(TEXT("S47County.Farm.House")))FarmBox+=A->GetComponentsBoundingBox(true);
   }
   if(FarmBox.IsValid)Add(TEXT("Alderete farm"),{S47Three::ToThree(FarmBox.GetCenter())},[](FS47Subject& S){S.R=8;S.Max=220;S.W=1.3;S.Group=TEXT("alderete-farm");});
  }
  else if(S47FarmWorld::Enabled(M)&&S47FarmWorld::HouseVisible(M))
   Add(TEXT("Alderete farm"),{S47FarmWorld::HousePhotoPoint(M)},[](FS47Subject& S){S.R=8;S.Max=220;S.W=1.3;S.Group=TEXT("alderete-farm");});
  if(S47FarmWorld::Enabled(M)&&M->TownLayer)
  {
   const FString HerdArea=Area==TEXT("saro")?TEXT("saro"):Area==TEXT("road")||Area==TEXT("diner")?TEXT("road"):FString();
   for(const auto& H:M->TownLayer->Herds)if(H&&H->Area==HerdArea)
   {
    H->ReconcileMode();if(!H->Group.Shown())continue;
    TArray<TOptional<FVector>> Cattle;
    for(int32 I=0;I<H->Count();++I)
    {
     FVector At;if(!H->CowAt(I,At))continue;Cattle.Add(At);
     Add(FString(TEXT("Alderete Hereford "))+S47Herd::Tags()[I],{At},[](FS47Subject& S){S.R=1.2;S.Max=55;S.W=1.6;S.Group=TEXT("alderete-cattle");});
    }
    Add(TEXT("the Alderete pasture"),Cattle,[](FS47Subject& S){S.R=1.6;S.Max=130;S.W=1.15;S.Group=TEXT("alderete-cattle");});
   }
  }

		// anywhere: the truck where it stands
		if (FS47Truck* Tr = World ? World->TruckHere() : nullptr) Add(TEXT("the truck"), { P(Tr->Group, 1.1) }, [](FS47Subject& S) { S.R = 2.6; S.Max = 140; S.W = 1.2; });

		if (Area == TEXT("saro"))
		{
			// the array, and the near antennas by their numbers (only the most prominent is named)
			TArray<TOptional<FVector>> All;
			// (DishRig: 9 m and 6 m for the authored array; the AnyMachine dish is framed by its axle and its own size)
			const double SubjectY = Web->DishRig().Subject, SubjectR = 6 * Web->DishRig().Radius / 9;
			for (int32 I = 0; I < Web->DishCount(); ++I) All.Add(FVector(Web->DishX(I), SubjectY * Web->DishScale(I), Web->DishZ(I)));
			Add(TEXT("the antennas"), All, [](FS47Subject& S) { S.R = 7; S.Max = 900; S.W = 1.2; S.Group = TEXT("array"); });
			for (int32 I = 0; I < Web->DishCount(); ++I)
			{
				const FVector Pt(Web->DishX(I), SubjectY * Web->DishScale(I), Web->DishZ(I));
				const double Sc = Web->DishScale(I);
				if (FVector::Dist(Pt, Cam) < 60) Add(Web->DishId(I), { Pt }, [Sc, SubjectR](FS47Subject& S) { S.R = SubjectR * Sc; S.Max = 60; S.W = 1.25; S.Group = TEXT("array"); });
			}
			if (bOpen)
			{
				const FS47Area B = Web->Rect(TEXT("room.bounds")), Lab = Web->Rect(TEXT("yard.zone.lab"));
				Add(TEXT("the control room"), { FVector((B.MinX + B.MaxX) / 2, 2.6, (B.MinZ + B.MaxZ) / 2) }, [](FS47Subject& S) { S.R = 6; S.Max = 260; });
				if (Lab.bValid) Add(TEXT("the photo lab"), { FVector((Lab.MinX + Lab.MaxX) / 2, 2, (Lab.MinZ + Lab.MaxZ) / 2) }, [](FS47Subject& S) { S.R = 3.5; S.Max = 120; });
			}
			Things(TEXT("yard.objs."), YARD_THINGS, UE_ARRAY_COUNT(YARD_THINGS));
			Add(TEXT("the RX consoles"), { P(Web->Obj(TEXT("room.crtLeft.group")), 0.3), P(Web->Obj(TEXT("room.crtCenter.group")), 0.3), P(Web->Obj(TEXT("room.crtRight.group")), 0.3) },
				[](FS47Subject& S) { S.R = 0.45; S.Max = 12; S.W = 1.3; });
			Things(TEXT("room.objs."), ROOM, UE_ARRAY_COUNT(ROOM));
			// (Unreal only, Tom's request: the signal processor is the bought unit on the console desk, and
			// room.objs.decoder is taken away; S47ConsoleKit.h)
			if (const FS47ConsoleKit* Kit = M->Story && M->Story->Decoder.IsValid() ? M->Story->Decoder->Kit() : nullptr)
			{
				if (Kit->Obj().Shown()) Add(TEXT("the signal processor"), { TOptional<FVector>(Kit->At()) }, [](FS47Subject& S) { S.R = 0.35; S.Max = 8; S.W = 1; });
			}
			Things(TEXT("annex.objs."), ANNEX, UE_ARRAY_COUNT(ANNEX));
			// Sierra Motor Court down the highway: its sign from all over the site, the rooms nearer
			const S47Geo::FAt& At = S47Geo::MOTEL_AT();
			const TOptional<FVector> NativeSign = FS47MotelV2::SignPhotoTarget();
			const FVector SignAt = NativeSign.IsSet() ? NativeSign.GetValue() : FVector(MOTEL_SIGN[0] + At.X, MOTEL_SIGN[1] + At.Y, MOTEL_SIGN[2] + At.Z);
			Add(TEXT("the Sierra Motor Court sign"), { SignAt }, [](FS47Subject& S) { S.R = 3.5; S.Max = 1600; S.W = 3; S.Group = TEXT("motel"); });
			Add(TEXT("Sierra Motor Court"), { FVector(-40.8 + At.X, 2.2 + At.Y, 47 + At.Z) }, [](FS47Subject& S) { S.R = 14; S.Max = 500; S.W = 1.5; S.Group = TEXT("motel"); });
		}
		else if (Area == TEXT("station01"))
		{
			Things(TEXT("world.site.proxies."), STATION, UE_ARRAY_COUNT(STATION));
			if (D.M->TownLayer && D.M->TownLayer->NinthModel->bNinthDown) Add(TEXT("the dead cow"), { P(Web->Obj(TEXT("world.site.proxies.ninthBody"))), P(Web->Obj(TEXT("world.site.proxies.ninthHead"))) }, [](FS47Subject& S) { S.R = 1.3; S.Max = 45; S.W = 3; S.Odd = NINTH_PRINT(); });
		}
		else if (Area == TEXT("room6"))
		{
			if (FS47Predecessor::Room6On()) Things(TEXT("world.room6.proxies."), ROOM6_REYES, UE_ARRAY_COUNT(ROOM6_REYES)); // ROOM6-FREEFORM-20261122
			else
			{
				Add(TEXT("N. Vega"), { P(Web->Obj(TEXT("world.room6.objs.noraHead"))) }, [](FS47Subject& S) { S.R = 0.35; S.Max = 8; S.W = 2.5; });
				Things(TEXT("world.room6.proxies."), ROOM6, UE_ARRAY_COUNT(ROOM6));
			}
		}
		else if (Area == TEXT("diner") || Area == TEXT("road"))
		{
			Things(TEXT("world.diner.proxies."), DINER, UE_ARRAY_COUNT(DINER));
			// (world/Town.ts's people and the deputy's car as they are now: not ported yet; nobody in)
			const FS47Town* TownState = D.M->TownLayer ? D.M->TownLayer->Town.Get() : nullptr;
			const FThing Town[] = {
				{ TEXT("pumps"), TEXT("the gas station"), 4, 250, 1.2, nullptr }, { TEXT("gasWindow"), TEXT("the attendant behind the night window"), 0.8, 30, 2, nullptr },
				{ TEXT("sheriffWindow"), TownState && TownState->bDeputyIn ? TEXT("the deputy at his desk") : TEXT("the sheriff's substation"), 2, 150, TownState && TownState->bDeputyIn ? 1.8 : 1.1, nullptr },
				{ TEXT("laundromat"), TEXT("the laundromat"), 3, 150, 1, nullptr }, { TEXT("cinema"), TEXT("The Plaza"), 4, 250, 1.2, TEXT("plaza") }, { TEXT("marquee"), TEXT("the marquee"), 2, 250, 1.1, TEXT("plaza") },
				Studio, AMDoor,
				{ TEXT("souvenir"), TEXT("the souvenir shop"), 1.5, 120, 1.1, nullptr }, { TEXT("letters"), TEXT("the church sign"), 1.2, 80, 0.9, TEXT("church") }, { TEXT("churchDoor"), TEXT("the church"), 3, 250, 1, TEXT("church") },
				{ TEXT("feed"), TEXT("the feed store"), 3, 150, 0.9, nullptr }, { TEXT("payphone"), TEXT("the payphone"), 0.3, 12, 0.9, nullptr }, { TEXT("tv1"), TEXT("a lit window"), 0.8, 40, 0.6, nullptr },
				{ TEXT("tv2"), TEXT("a lit window"), 0.8, 40, 0.6, nullptr }, { TEXT("kitchen"), TEXT("a lit window"), 0.8, 40, 0.5, nullptr },
			};
			if (Web->Obj(TEXT("world.town.group"))) Things(TEXT("world.town.proxies."), Town, UE_ARRAY_COUNT(Town));
			if (TownState)
			{
				TArray<FThing> More;
				if (TownState->bWomanIn) More.Add({ TEXT("woman"), TEXT("the woman with the radio"), .5, 25, 2.2, nullptr });
				if (TownState->bSmokerIn) More.Add({ TEXT("smoker"), TEXT("the man on the stoop"), .5, 30, 2.2, nullptr });
				if (TownState->bPaperIn) More.Add({ TEXT("paper"), TEXT("the newspapers"), .3, 8, .9, nullptr });
				if (TownState->bDeputyIn || TownState->bCarOut) More.Add({ TEXT("patrolCar"), TownState->bCarOut ? (AS47Props::IsSwingOpen(TEXT("patrolCarDoor")) ? TEXT("the deputy's car with its door open") : TEXT("the deputy's empty car")) : TEXT("the patrol car"), 2.4, 120, TownState->bCarOut ? 2.4 : 1.1, nullptr });
				Things(TEXT("world.town.proxies."), More.GetData(), More.Num());
				if (TownState->bCutoutOut) Add(TEXT("the cardboard alien on the shoulder"), { TownState->Group.LocalToWorld(TownState->CutoutAt) + FVector(0, .6, 0) }, [](FS47Subject& S) { S.R = .6; S.Max = 120; S.W = 2.5; });
			}
		}

		// the sky at night: Halley's comet until it sets, and the Milky Way looking up
		if (bNight && bOpen)
		{
			// (the comet is up from the evening until it sets a little after three: Sky.setCometClock;
			// the sky follows the eye and is turned with the area's sky, World.skyYaw)
			const double S = FMath::Fmod(FMath::Fmod(D.Clock ? D.Clock() : 0, 86400.0) + 86400.0, 86400.0);
			const FS47Obj Comet = Web->Obj(TEXT("sky.comet"));
			if (Comet && (S > 20 * 3600 || S < 3 * 3600 + 5 * 60))
			{
				const FVector L = Comet.Position();
				const double Yaw = World ? World->SkyYaw() : 0;
				const FVector Rot(L.X * FMath::Cos(Yaw) + L.Z * FMath::Sin(Yaw), L.Y, -L.X * FMath::Sin(Yaw) + L.Z * FMath::Cos(Yaw));
				Add(TEXT("Halley's comet, low in the south"), { Cam + Rot }, [](FS47Subject& Sj) { Sj.Ang = 1.4; Sj.W = 1.6; Sj.Max = 1e6; Sj.bSky = true; });
			}
			const FVector F = Camera.Forward;
			if (F.Y > 0.45) Add(TEXT("the Milky Way"), { Cam + F * 900 }, [](FS47Subject& Sj) { Sj.Ang = 18; Sj.W = 0.35; Sj.Max = 1e6; Sj.bSky = true; });
			// no stars at 026 where the dishes point (story/starHole.ts: the sky's own, turned with the area's sky).
			// FX-01: HoleNow is the sky's own strength (Life.HoleNow); Ang is its angular size across in degrees
			// (the web version's 8 for its eight-degree field), now the larger shared field's EXTENT_DEG. The
			// album scores min(1, Ang / 8), so its weight is unchanged; a kept print keeps its own text and
			// targets (they are written when it is taken and never worked out again).
			if (const US47Away* Aw = M->Away; Aw && Aw->HoleNow() > 0.5)
			{
				Add(TEXT("no stars at 026"), { Cam + Aw->HoleDir() * 1400 }, [](FS47Subject& Sj) { Sj.Ang = FS47StarHole::EXTENT_DEG; Sj.Max = 1e6; Sj.bSky = true; Sj.Odd = FS47StarHole::HOLE_PRINT; Sj.Target = TEXT("starhole"); });
			}
		}

		// what should not be there
		const FS47Obj G = S47SceneObject(Web, TEXT("glimpse"));
		// (the figures only when they are more than a speck on the print: core/album.ts, Subject.h)
		if (G && G.Visible()) Add(TEXT("someone"), { P(G, 0.7), P(G, 1.05), P(G, 0.3) }, [](FS47Subject& S) { S.R = 0.3; S.Max = 330; S.Odd = FS47Album::NOBODY; S.H = 1.2; });
		if (D.M->TownLayer && !D.M->TownLayer->Cutouts->Up.IsEmpty()) Add(TEXT("the cardboard alien"), { D.M->TownLayer->Cutouts->Position() + FVector(0, .8, 0) }, [](FS47Subject& S) { S.R = .5; S.Max = 70; S.Odd = CARDBOARD(); S.H = 1.5; });
		for (int32 I = 0; I < Web->PartCount(); ++I)
		{
			const FS47WebNode* N = Web->Node(I);
			if (!N || N->Parent >= 0 || !N->bVis) continue;
			if (N->Name == TEXT("abduct:record")) Add(TEXT("someone in a SARO jacket"), { P(FS47Obj(Web, I), 1.1) }, [](FS47Subject& S) { S.R = 0.5; S.Max = 400; S.Odd = JACKET(); S.H = 1.75; });
			if (N->Name == TEXT("abduct:ring")) Add(TEXT("a ring of flattened grass, white with frost"), { P(FS47Obj(Web, I)) }, [](FS47Subject& S) { S.R = 2.7; S.Max = 50; S.W = 2; });
		}
		// (the time away's own are built at run time, not in the export: S47Away has them)
		if (const US47Away* Aw = M->Away; Aw && Aw->Abduction)
		{
			for (const FS47Abduction::FShown& R : Aw->Abduction->RecordsShown()) Add(TEXT("someone in a SARO jacket"), { FVector(R.At.X, R.At.Y + 1.1, R.At.Z) }, [](FS47Subject& S) { S.R = 0.5; S.Max = 400; S.Odd = JACKET(); S.H = 1.75; });
			for (const FVector& R : Aw->Abduction->RingsShown()) Add(TEXT("a ring of flattened grass, white with frost"), { R }, [](FS47Subject& S) { S.R = 2.7; S.Max = 50; S.W = 2; });
		}
		// PHOTO-LOOP-20261122 (S47PhotoLoop.h, s47.photo.Coherence): two known landmarks keep a target on the frame when they are in it (Expose):
		// the dish array, only from out beyond every dish by ArrayOutM (in the yard it stands behind every frame), and the Mesa Diner's sign
		if (S47PhotoLoop::Coherence())
		{
			double NearDish = 1e9;
			for (int32 I = 0; I < Web->DishCount(); ++I) NearDish = FMath::Min(NearDish, FVector2D::Distance(FVector2D(Web->DishX(I), Web->DishZ(I)), FVector2D(Cam.X, Cam.Z)));
			for (FS47Subject& S : Out)
			{
				if (S.Name == TEXT("the antennas") && Web->DishCount() > 0 && NearDish >= S47PhotoLoop::ArrayOutM) S.Target = S47PhotoLoop::LandmarkKey(TEXT("array"));
				else if (S.Name == TEXT("the Mesa Diner sign")) S.Target = S47PhotoLoop::LandmarkKey(TEXT("diner"));
			}
		}
		return Out;
	}
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/Engine.h"
#include "Misc/AutomationTest.h"
#include "S47CountySave.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FS47CountyBindingsTest, "S47.County.LiveBindings",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FS47CountyBindingsTest::RunTest(const FString&)
{
	// Run from the authored County E map. No teleport, progression changes, or slot writes.
	UWorld* Scene = nullptr;
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
		if (Context.WorldType == EWorldType::Game && S47CountyMap::IsCountyE(Context.World()))
			Scene = Context.World();
	if (!TestNotNull(TEXT("Caliche_E game world"), Scene)) return false;
	TSet<ULevel*> Owners;
	for (const TCHAR* Package : {S47CountyMap::Saro, S47CountyMap::Art, S47CountyMap::Fuel, S47CountyMap::Radio})
	{
		auto* Layer = S47CountyMap::FindLayer(Scene, Package);
		if (!TestNotNull(Package, Layer)) return false;
		Owners.Add(Layer);
	}
	TestEqual(TEXT("Distinct sublevels"), Owners.Num(), 4);
	FVector Door, Window;
	if (!TestTrue(TEXT("1420 AM entry and studio"), CountyRadioPoints(Scene, Door, Window))) return false;
	TestTrue(TEXT("Separate targets"), FVector::Dist(Door, Window) > .5);
	FVector Garage, RadioLot;
	const ULevel* SaroLayer = S47CountyMap::FindLayer(Scene, S47CountyMap::Saro);
	int32 GarageCount = 0, RadioCount = 0;
	for (TActorIterator<AActor> It(Scene); It; ++It)
	{
		if (It->ActorHasTag(TEXT("Caliche6B.Plot_radio")) && It->GetLevel() == Scene->PersistentLevel)
		{
			RadioLot = S47Three::ToThree(It->GetActorLocation());
			++RadioCount;
		}
		if (It->ActorHasTag(TEXT("S47SaroPart.eastwing.EastWingProp_71_SM_EW_GarageSlab")))
		{
			Garage = S47Three::ToThree(It->GetActorLocation());
			++GarageCount;
			TestTrue(TEXT("Garage owner"), It->GetLevel() == SaroLayer);
		}
	}
	if (!TestEqual(TEXT("One live radio plot"), RadioCount, 1)) return false;
	TestTrue(TEXT("Photo targets on the 12 x 14 m station plot"), FVector::Dist(Door, RadioLot) < 16.
		&& FVector::Dist(Window, RadioLot) < 16.);
	if (!TestEqual(TEXT("One garage"), GarageCount, 1)) return false;
	for (int32 Version : {1, 2})
	{
		const S47CountySave::FPose In{Door, Version == 1 ? Door : Garage, -.13, 2.6};
		const auto Anchor = S47CountySave::Write(Scene, In);
		if (!TestTrue(TEXT("Valid anchor"), Anchor.IsValid())) return false;
		const auto Wire = S47J::Read(S47J::Write(Anchor));
		if (!TestEqual(TEXT("Anchor version"), S47J::Int(Wire, TEXT("v")), Version)) return false;
		S47CountySave::FPose Out;
		if (!TestTrue(TEXT("Round trip"), S47CountySave::Read(Scene, Wire, Out))) return false;
		TestTrue(TEXT("Both poses"), In.Feet.Equals(Out.Feet, .001) && In.Truck.Equals(Out.Truck, .001)
			&& FMath::IsNearlyEqual(In.Look, Out.Look, .0001) && FMath::IsNearlyEqual(In.Heading, Out.Heading, .0001));
		S47J::Set(S47J::Obj(Wire, TEXT("vehicle")), TEXT("x"), 4001.);
		const S47CountySave::FPose Sentinel{FVector(1.,2.,3.), FVector(4.,5.,6.), .71, .81};
		Out = Sentinel;
		TestFalse(TEXT("Reject offset beyond 40 m"), S47CountySave::Read(Scene, Wire, Out));
		TestTrue(TEXT("No partial restore"), Out.Feet == Sentinel.Feet && Out.Truck == Sentinel.Truck
			&& Out.Look == Sentinel.Look && Out.Heading == Sentinel.Heading);
	}
	UE_LOG(LogTemp, Display, TEXT("S47 County targets (Three metres) door=%s studio=%s garage=%s"),
		*Door.ToString(), *Window.ToString(), *Garage.ToString());
	return !HasAnyErrors();
}
#endif
