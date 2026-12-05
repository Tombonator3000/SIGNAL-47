#include "S47Inter.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "S47Web.h"
#include "S47Main.h"
#include "S47Freeform.h"
#include "S47Handling.h"
#include "S47FreeformWorld.h"
#include "S47IndoorDread.h"
#include "S47Walker.h"
#include "Engine/HitResult.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"
#include "CollisionShape.h"
#include "S47World.h"
#include "HAL/IConsoleManager.h"

FS47Interactable& US47Inter::Add(const FS47Interactable& It)
{
	if (const int32* Have = ById.Find(It.Id))
	{
		Items[*Have] = It;
	}
	else
	{
		ById.Add(It.Id, Items.Add(It));
	}
	if (Web && It.Object.IsValid()) Web->MarkUsable(It.Object.I, It.Id);
	return Items[ById[It.Id]];
}

FS47Interactable* US47Inter::Get(const FString& Id)
{
	const int32* I = ById.Find(Id);
	return I ? &Items[*I] : nullptr;
}

double US47Inter::RangeOf(const FString& Id) const
{
	if (const int32* I = ById.Find(Id); I && Items[*I].Range > 0) return Items[*I].Range;
	if (const FS47WebItem* E = Web ? Web->Item(Id) : nullptr) return E->Range;
	return -1;
}

bool US47Inter::IsLook(const FString& Id) const
{
	if (const int32* I = ById.Find(Id)) return Items[*I].bLook;
	const FS47WebItem* E = Web ? Web->Item(Id) : nullptr;
	return E && E->bLook;
}

FString US47Inter::LabelOf(const FString& Id) const
{
	// Mode-owned actions already win in HUD::Use. Give their visible prompts
	// the same priority: inactive Story bindings otherwise hide the run binder.
	US47Main* M = US47Main::Get(Web);
	if (M && M->IsFreeform() && M->Freeform && M->Freeform->Active())
	{
		const FString Label = M->Freeform->Label(Id);
		if (!Label.IsEmpty()) return Label;
	}
	if (const int32* I = ById.Find(Id)) return Items[*I].Label ? Items[*I].Label() : FString();
	return FallbackLabel ? FallbackLabel(Id) : FString();
}

void US47Inter::UseId(const FString& Id)
{
	if (const int32* I = ById.Find(Id))
	{
		if (Items[*I].Use) Items[*I].Use();
		return;
	}
	if (FallbackUse) FallbackUse(Id);
}

// PT159-S4/S7 (playtest of 0.9.159): the use ray only answers on its own channel, so a wall between the eye and a thing in reach
// did not stop it (PRINTER: NO PAPER WAITING through the control room's outer wall), and an invisible helper on the ray (a keyhole
// pick, a hidden old leaf) with nothing to offer or out of its own reach ended the pick in front of a door that had something to
// offer. Now: what is picked must be in sight (nothing solid and visible on the eye's line before it, ECC_Visibility), invisible
// helpers that have nothing to offer are looked past, and a door a hand's breadth off the crosshair still answers.
namespace S47InterLocal
{
	bool Shown(const UPrimitiveComponent* C) { return C && C->IsVisible() && !C->bHiddenInGame; }
	bool SeeThrough(const UPrimitiveComponent* C)
	{
		const UMaterialInterface* Mat = C && C->GetNumMaterials() > 0 ? C->GetMaterial(0) : nullptr;
		if (!Mat) return false;
		const EBlendMode Blend = Mat->GetBlendMode();
		return Blend != BLEND_Opaque && Blend != BLEND_Masked;
	}
	bool SolidSight(const UPrimitiveComponent* C)
	{
		return Shown(C) && C->IsQueryCollisionEnabled() && C->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block && !SeeThrough(C);
	}
	bool Mover(const AActor* A) { return A && A->IsA<APawn>(); }
}

bool US47Inter::SightBlockedBy(bool bShown, bool bUsable, bool bSeeThrough, bool bMover, bool bStartInside, bool bAtTarget, double BlockerCm, double TargetCm, double SlackCm)
{
	// Usable things are ordered by the use ray itself; people and the player move; glass and haze are seen through; the eye inside a
	// thing (a hide, a boarding proxy) is not behind it; what stands at the target (within NearCm of its box: its own casing, the
	// bezel round a screen, the desk under it) or behind it does not hide it. Anything else, shown and solid, before the target is
	// a wall: the control room's outer wall stands 50 cm and more outside the printer's box.
	if (!bShown || bUsable || bSeeThrough || bMover || bStartInside || bAtTarget) return false;
	return BlockerCm < TargetCm - SlackCm;
}

bool US47Inter::PassOver(bool bSolidSight, bool bStartInside)
{
	// An inert or out-of-reach hit: an invisible helper (a pick box, a hidden old leaf), or one the eye stands in, is looked past; a
	// thing the player sees stops the ray as before (it is in the way).
	return bStartInside || !bSolidSight;
}

// ENTRANCE-USABLE-20261204 (S47Inter.h): the hall dresser's small things answer a ball along the ray; the eye in a door's use box
static TAutoConsoleVariable<int32> CVarSmallAim(TEXT("s47.inter.SmallAim"), 1,
	TEXT("ENTRANCE-USABLE-20261204: 1 the spare key, the field radio and the recorder on the hall dresser answer a crosshair a few centimetres off them, and come before the flashlight charger beside them. 0 = as before (only an exact hit; the charger takes the aim)."), ECVF_Default);
static TAutoConsoleVariable<int32> CVarDoorInside(TEXT("s47.inter.DoorInside"), 1,
	TEXT("ENTRANCE-USABLE-20261204: 1 standing inside a door's own use box (the visitor entrance's reaches into the hall) no longer offers that door whatever way you look; its leaf still does. 0 = as before."), ECVF_Default);

static TAutoConsoleVariable<int32> CVarSmallLazy(TEXT("s47.perf.SmallAimLazy"), 1,
	TEXT("PERF-N37: 1 the small things' ball sweep runs only when the eye is within 3 m of one of them (same prompts). 0 = the sweep every frame, as before."), ECVF_Default);

bool US47Inter::SmallBoxNear(const FBox& ThreeBox, const FVector& EyeUE, double ReachCm)
{
	if (!ThreeBox.IsValid) return true;
	const FVector EyeThree(EyeUE.X / 100.0, EyeUE.Z / 100.0, EyeUE.Y / 100.0);
	const double R = ReachCm / 100.0;
	return ThreeBox.ComputeSquaredDistanceToPoint(EyeThree) <= R * R;
}

bool US47Inter::SmallNearEye(const FVector& EyeUE) const
{
	const double Now = FPlatformTime::Seconds();
	const int32 Sig = Web->Items().Num() * 4096 + Web->UsableNodes().Num();
	if (Sig != SmallSig || Now - SmallBuiltAt > 2.0)
	{
		SmallSig = Sig; SmallBuiltAt = Now;
		SmallNodes.Reset();
		for (const FS47WebItem& It : Web->Items()) if (It.Node >= 0 && SmallThing(It.Id)) SmallNodes.AddUnique(It.Node);
		for (const TPair<int32, FString>& U : Web->UsableNodes()) if (SmallThing(U.Value)) SmallNodes.AddUnique(U.Key);
	}
	for (const int32 N : SmallNodes) if (SmallBoxNear(FS47Obj(Web, N).WorldBox(), EyeUE, SmallReachCm)) return true;
	return false;
}

bool US47Inter::SmallThing(const FString& Id)
{
	return Id == TEXT("office:key") || Id == TEXT("saroFieldRadio") || Id == TEXT("ff:tape:desk");
}

bool US47Inter::LowPick(const FString& Id)
{
	return Id == TEXT("ff:charger");
}

US47Inter::EJudge US47Inter::Judge(bool bUsable, bool bInReach, bool bOffers, bool bSolidSight, bool bStartInside, bool bInSight)
{
	// Not a thing to use, out of its reach or with nothing to offer now: seen and solid it is in the way (as before); an invisible
	// helper is looked past. In reach with something to offer: taken when in sight, else a wall is in the way.
	if (!bUsable || !bInReach || !bOffers) return PassOver(bSolidSight, bStartInside) ? EJudge::Pass : EJudge::Stop;
	return bInSight ? EJudge::Take : EJudge::Stop;
}

bool US47Inter::NearBoxEdge(const FVector& Local, const FVector& Half, double Margin)
{
	if (Half.X <= 0 || Half.Y <= 0 || Half.Z <= 0) return false;
	// the face is the axis the point stands furthest out along (relative to the half size); the edge is the nearest of the other two
	const FVector R(FMath::Abs(Local.X) / Half.X, FMath::Abs(Local.Y) / Half.Y, FMath::Abs(Local.Z) / Half.Z);
	const int32 Face = R.X >= R.Y && R.X >= R.Z ? 0 : R.Y >= R.Z ? 1 : 2;
	double Edge = 1e30;
	for (int32 A = 0; A < 3; ++A) if (A != Face) Edge = FMath::Min(Edge, Half[A] - FMath::Abs(Local[A]));
	return Edge <= Margin;
}

bool US47Inter::DoorLike(const FString& Id, bool bWebDoor)
{
	if (bWebDoor) return true;
	if (Id.StartsWith(TEXT("lock:"))) return false; // a keyhole is not the door: it keeps its own short reach
	// M1-TRUCKAIM-20261122 (critic d165: three tries at the driver's door, no prompt): a vehicle's boarding proxy is as big a thing
	// aimed at in passing as a door; a crosshair on the mirror, the door's edge or the gap at the fender found nothing.
	if (Id == TEXT("truck") || Id == TEXT("personalVehicle") || Id == TEXT("parkedServiceVehicle") || Id == TEXT("dinerTruck")) return true;
	if (Id.Contains(TEXT("mark"), ESearchCase::IgnoreCase)) return false; // a mark on a door is looked at where it is
	return Id.Contains(TEXT("door"), ESearchCase::IgnoreCase) || Id.EndsWith(TEXT("gate"), ESearchCase::IgnoreCase);
}

bool US47Inter::Occluded(const FVector& EyeUE, const FVector& AtUE, double SlackCm, const UPrimitiveComponent* Target) const
{
	UWorld* World = Web ? Web->GetWorld() : nullptr;
	if (!World) return false;
	const double TargetCm = FVector::Dist(EyeUE, AtUE);
	if (TargetCm <= SlackCm) return false;
	const FVector End = EyeUE + (AtUE - EyeUE).GetSafeNormal() * (TargetCm - SlackCm);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PickSight), false);
	if (const US47Main* Run = US47Main::Get(Web); Run && Run->Player) Q.AddIgnoredActor(Run->Player.Get());
	if (Target) Q.AddIgnoredComponent(Target);
	const FBox Near = Target ? Target->Bounds.GetBox().ExpandBy(NearCm) : FBox(ForceInit);
	for (int32 Tries = 0; Tries < 12; ++Tries)
	{
		FHitResult B;
		if (!World->LineTraceSingleByChannel(B, EyeUE, End, ECC_Visibility, Q)) return false;
		const UPrimitiveComponent* C = B.GetComponent();
		if (!C) return false;
		if (SightBlockedBy(S47InterLocal::Shown(C), !Web->UsableAt(C).IsEmpty(), S47InterLocal::SeeThrough(C), S47InterLocal::Mover(B.GetActor()),
			B.bStartPenetrating, Near.IsValid && Near.IsInside(B.ImpactPoint), B.Distance, TargetCm, SlackCm))
			return true;
		Q.AddIgnoredComponent(C);
	}
	return false;
}

// M1-TRUCKNEAR-20261122 (critics d165 and d169: at the parked truck's driver door, no prompt): the hidden box proxy may have no simple
// collision or stand off the jeep, so no trace answers. As the last fallback the eye's distance to the truck's footprint and the
// view's turn toward it decide, with no trace. 0 = as before.
static TAutoConsoleVariable<int32> CVarTruckNear(TEXT("s47.m1.TruckNear"), 1,
	TEXT("M1: on foot within 2.6 m of the parked truck and looking toward it (70 degrees), the truck answers the use prompt even when no ray hits its proxy. 0 = as before."), ECVF_Default);

bool US47Inter::TruckAimOk(double EyeX, double EyeZ, double DirX, double DirZ, double BoxX, double BoxZ, double Heading, double HalfW, double HalfL, double ReachM, double& OutDistM, double& OutNearX, double& OutNearZ)
{
	// Metres, three's X/Z. The nearest point of the rotated rectangle (the walker's InVehicle frame), the distance to it, and the
	// view's turn toward it.
	const double C = FMath::Cos(Heading), S = FMath::Sin(Heading), Dx = EyeX - BoxX, Dz = EyeZ - BoxZ;
	const double Lx = Dx * C - Dz * S, Lz = Dx * S + Dz * C;
	const double Nx = FMath::Clamp(Lx, -HalfW, HalfW), Nz = FMath::Clamp(Lz, -HalfL, HalfL);
	OutNearX = BoxX + Nx * C + Nz * S; OutNearZ = BoxZ - Nx * S + Nz * C;
	const double Ex = OutNearX - EyeX, Ez = OutNearZ - EyeZ;
	OutDistM = FMath::Sqrt(Ex * Ex + Ez * Ez);
	if (OutDistM > ReachM) return false;
	if (OutDistM < 0.01) return true; // inside the footprint: nothing to turn toward
	const double DLen = FMath::Sqrt(DirX * DirX + DirZ * DirZ);
	if (DLen < 1e-3) return false; // straight up or down
	return (Ex * DirX + Ez * DirZ) / (OutDistM * DLen) >= 0.3420; // cos 70 degrees
}

static TAutoConsoleVariable<int32> CVarTruckRearCargo(TEXT("s47.m1.TruckRearCargo"), 1,
	TEXT("PLAY2-TRUCKREAR: aiming at the rear of the parked truck (tailgate, rack, the bed from behind or its sides) offers the cargo rack; the cab, doors and hood get in. 0 = as before (only the small rack slab)."), ECVF_Default);

bool US47Inter::TruckFootAim(double EyeX, double EyeZ, double DirX, double DirZ, double BoxX, double BoxZ, double Heading, double HalfW, double HalfL, double& OutDistM, double& OutLocalZ)
{
	// Into the truck's frame (as TruckAimOk), then the 2-D ray against its rectangle: where the aim first meets the footprint (the eye
	// inside it: the eye's own point), its horizontal distance and its place along the length.
	const double C = FMath::Cos(Heading), S = FMath::Sin(Heading), Dx = EyeX - BoxX, Dz = EyeZ - BoxZ;
	const double Ex = Dx * C - Dz * S, Ez = Dx * S + Dz * C, Vx = DirX * C - DirZ * S, Vz = DirX * S + DirZ * C;
	const double VLen = FMath::Sqrt(Vx * Vx + Vz * Vz);
	if (FMath::Abs(Ex) <= HalfW && FMath::Abs(Ez) <= HalfL) { OutDistM = 0; OutLocalZ = Ez; return true; }
	if (VLen < 1e-3) return false;
	const double Ux = Vx / VLen, Uz = Vz / VLen;
	double T0 = 0, T1 = 1e9;
	for (int32 Ax = 0; Ax < 2; ++Ax)
	{
		const double O = Ax == 0 ? Ex : Ez, U = Ax == 0 ? Ux : Uz, Hh = Ax == 0 ? HalfW : HalfL;
		if (FMath::Abs(U) < 1e-9) { if (FMath::Abs(O) > Hh) return false; continue; }
		double Ta = (-Hh - O) / U, Tb = (Hh - O) / U;
		if (Ta > Tb) Swap(Ta, Tb);
		T0 = FMath::Max(T0, Ta); T1 = FMath::Min(T1, Tb);
		if (T0 > T1) return false;
	}
	OutDistM = T0; OutLocalZ = Ez + Uz * T0;
	return true;
}

FString US47Inter::TruckRearCargo(const FVector& EyeUE, const FVector& DirUE, const double* NearLocalZ) const
{
	if (CVarTruckRearCargo.GetValueOnGameThread() == 0 || !Web) return FString();
	US47Main* M = US47Main::Get(Web);
	if (!M || !M->IsFreeform() || !M->Freeform || !M->Freeform->Active() || !M->Freeform->Field || !M->Player || !M->Player->TruckBox || !M->World) return FString();
	if (M->World->bDriving || M->World->bCommuteVehicle) return FString(); // (the rack is drawn only then: FS47FreeformWorld::Apply)
	const AS47Walker::FTruckBox& B = *M->Player->TruckBox;
	if (B.Area != Web->Area() || B.HalfW <= 0 || B.HalfL <= 0) return FString();
	// which end is the bed: the rack's own point (FS47FreeformWorld::TruckPoint) in the truck's frame
	const FVector Rack = M->Freeform->Field->InteractionPoint(TEXT("ff:cargo"));
	const double C = FMath::Cos(B.Heading), S = FMath::Sin(B.Heading);
	const double RackZ = (Rack.X - B.X) * S + (Rack.Z - B.Z) * C, Sign = RackZ < 0 ? -1.0 : 1.0;
	double Dist = 0, Lz = 0;
	const bool bHit = TruckFootAim(EyeUE.X / 100.0, EyeUE.Y / 100.0, DirUE.X, DirUE.Y, B.X, B.Z, B.Heading, B.HalfW, B.HalfL, Dist, Lz);
	if (!bHit) { if (!NearLocalZ) return FString(); Lz = *NearLocalZ; }
	if (!TruckRearZone(Lz, B.HalfL, Sign)) return FString();
	// the horizontal distance back to the slanted view's own length
	const double Flat = FVector2D(DirUE.X, DirUE.Y).Size(), Full = DirUE.Size();
	const double Along = Flat > 1e-3 && Full > 1e-3 ? Dist * Full / Flat : Dist;
	const double R = RangeOf(TEXT("ff:cargo"));
	if (Along > (R > 0 ? R : 3.0) || LabelOf(TEXT("ff:cargo")).IsEmpty()) return FString();
	return TEXT("ff:cargo");
}

FString US47Inter::PickTruckNear(const FVector& EyeUE, const FVector& DirUE) const
{
	// The last fallback of Pick: nothing else was picked, so this steals nothing nearer.
	if (CVarTruckNear.GetValueOnGameThread() == 0 || !Web) return FString();
	US47Main* M = US47Main::Get(Web);
	if (!M || !M->IsFreeform() || !M->Player || !M->Player->TruckBox || !M->World || M->World->bDriving) return FString();
	const AS47Walker::FTruckBox& B = *M->Player->TruckBox;
	if (B.Area != Web->Area() || B.HalfW <= 0 || B.HalfL <= 0) return FString();
	// a loose thing in the hand keeps E for setting it down (the walker's phys:put), so the truck does not take the prompt
	if (M->Freeform && M->Freeform->Handling && M->Freeform->Handling->Holding()) return FString();
	// the cheap geometry first, the label (it walks the truck's choices) only for a view that already passes
	double Dist = 0, Nx = 0, Nz = 0;
	if (!TruckAimOk(EyeUE.X / 100.0, EyeUE.Y / 100.0, DirUE.X, DirUE.Y, B.X, B.Z, B.Heading, B.HalfW, B.HalfL, TruckNearM, Dist, Nx, Nz)) return FString();
	// not through a wall: a building between the eye and the truck hides the prompt as it does for any other thing (the near point
	// is taken at the eye's height, a metre of slack for the cab's own sides)
	if (Occluded(EyeUE, FVector(Nx * 100.0, Nz * 100.0, EyeUE.Z), 50.0, nullptr)) return FString();
	// PLAY2-TRUCKREAR-20261124: at the rear, the cargo rack (the near point's place along the truck when the view misses the footprint)
	{
		const double C = FMath::Cos(B.Heading), S = FMath::Sin(B.Heading), NearZ = (Nx - B.X) * S + (Nz - B.Z) * C;
		const FString Rear = TruckRearCargo(EyeUE, DirUE, &NearZ);
		if (!Rear.IsEmpty()) return Rear;
	}
	if (!ById.Contains(TEXT("truck")) || LabelOf(TEXT("truck")).IsEmpty()) return FString();
	static bool bLogged = false;
	if (!bLogged) { bLogged = true; UE_LOG(LogTemp, Display, TEXT("S47: truck near pick: %s at %.2f m"), TEXT("truck"), Dist); }
	return TEXT("truck");
}

FString US47Inter::Pick(const FVector& EyeUE, const FVector& DirUE, double MaxDist) const
{
	// Interaction.pick: the first thing that can be used on the ray (6 m), if it is in its range
	// and has something to offer now. Only usable things answer the trace, as only they are in
	// three's list of meshes.
	if (!Web || !Web->GetWorld()) return FString();
	const FVector Dir = DirUE.GetSafeNormal();
	TArray<FHitResult> Hits;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(S47Pick), true);
	Web->GetWorld()->LineTraceMultiByChannel(Hits, EyeUE, EyeUE + Dir * 600.0, ECC_GameTraceChannel1, Q);
	// Something at a door just now: while the visit lasts E is about that door, wherever on the line it lies. The leaf moves as the
	// handle is tried, so in town it and the proxy around it (town:cinema) took turns being first on the ray.
	US47Main* Run = US47Main::Get(Web);
	if (Run && Run->IsFreeform() && Run->Freeform && Run->Freeform->Active() && Run->Freeform->IndoorDread && Run->Freeform->IndoorDread->DoorActive())
		for (const FHitResult& H : Hits)
		{
			const FString Door = Run->Freeform->IndoorDread->DoorKeyOf(Web->UsableAt(H.GetComponent()));
			if (!Door.IsEmpty() && H.Distance / 100.0 <= RangeOf(Door) && !LabelOf(Door).IsEmpty() && !Occluded(EyeUE, H.ImpactPoint, SightSlackCm, H.GetComponent())) return Door;
		}
	// The ray's hits one at a time: a multi trace on a blocking channel ends at its first block, so a hit looked past is left out and
	// the ray is traced again from the eye (a few times at most).
	for (int32 Pass = 0; Pass < 8; ++Pass)
	{
		if (Pass > 0) { Hits.Reset(); Web->GetWorld()->LineTraceMultiByChannel(Hits, EyeUE, EyeUE + Dir * 600.0, ECC_GameTraceChannel1, Q); }
		if (Hits.IsEmpty()) break;
		bool bStop = false;
		for (const FHitResult& H : Hits)
		{
			UPrimitiveComponent* Hc = H.GetComponent();
			const bool bSolid = S47InterLocal::SolidSight(Hc);
			const FString Id = Web->UsableAt(Hc);
			const bool bUsable = !Id.IsEmpty() && !IsLook(Id);
			const double R = bUsable ? RangeOf(Id) : -1;
			const bool bInReach = bUsable && H.Distance / 100.0 <= (R > 0 ? R : MaxDist);
			if (bInReach)
			{
				// The personal wagon's boarding proxy encloses its driver door. While that leaf stands
				// open and the ray actually reaches it, "Close the door" wins; elsewhere boarding stays.
				if (Id == TEXT("personalVehicle") || Id == TEXT("truck"))
					for (const FHitResult& DoorHit : Hits)
						if (Web->UsableAt(DoorHit.GetComponent()) == TEXT("evening:personalDoor"))
						{
							if (DoorHit.Distance / 100.0 <= RangeOf(TEXT("evening:personalDoor")) && !LabelOf(TEXT("evening:personalDoor")).IsEmpty()) return TEXT("evening:personalDoor");
							break;
						}
				// The broad boarding proxy encloses the real cargo. When the player aims
				// at the parcel/rack, let that smaller physical target win the same ray.
				// Elsewhere on the jeep the ordinary boarding action is retained.
				if (Id == TEXT("truck") || Id == TEXT("parkedServiceVehicle") || Id == TEXT("dinerTruck"))
				{
					US47Main* M = US47Main::Get(Web);
					if (M && M->IsFreeform() && M->Freeform && M->Freeform->Active() && M->Freeform->Field && M->Freeform->Field->ParcelStage() >= 2)
					{
						FCollisionQueryParams CargoQuery(Q); CargoQuery.AddIgnoredComponent(Hc);
						TArray<FHitResult> CargoHits;
						Web->GetWorld()->LineTraceMultiByChannel(CargoHits, EyeUE, EyeUE + Dir * 600.0, ECC_GameTraceChannel1, CargoQuery);
						for (const FHitResult& CargoHit : CargoHits)
						{
							const FString CargoId = Web->UsableAt(CargoHit.GetComponent());
							if (CargoId.IsEmpty() || IsLook(CargoId)) continue;
							if ((CargoId == TEXT("ff:parcel") || CargoId == TEXT("ff:cargo")) && CargoHit.Distance / 100.0 <= RangeOf(CargoId) && !LabelOf(CargoId).IsEmpty()) return CargoId;
							break;
						}
					}
				}
			}
			// PLAY2-TRUCKREAR-20261124: the rear of the truck (tailgate, rack, the bed from behind or its sides) is the cargo rack; the
			// cab, its doors and the hood keep the boarding (s47.m1.TruckRearCargo 0: as before)
			if (bInReach && (Id == TEXT("truck") || Id == TEXT("dinerTruck")))
			{
				const FString Rear = TruckRearCargo(EyeUE, Dir);
				if (!Rear.IsEmpty()) return Rear;
			}
			// ENTRANCE-USABLE-20261204 (s47.inter.DoorInside): the visitor entrance's box the eye stands in is looked past (its leaf still answers);
			// only that door: the narrow inner doors keep their boxes, so they can still be closed from the doorway
			if (bUsable && PassDoorInside(CVarDoorInside.GetValueOnGameThread() != 0, H.bStartPenetrating, Id == TEXT("exitDoor") && Web->IsDoor(Id))) { Q.AddIgnoredComponent(Hc); continue; }
			const bool bOffers = bInReach && !LabelOf(Id).IsEmpty();
			// in reach and with something to offer: only if the eye sees it (no wall between)
			const bool bInSight = !bOffers || H.bStartPenetrating || !Occluded(EyeUE, H.ImpactPoint, SightSlackCm, Hc);
			const EJudge J = Judge(bUsable, bInReach, bOffers, bSolid, H.bStartPenetrating, bInSight);
			// REVIEW2-20261124: a person's talk box met within NpcEdgeCm of its edge: what is behind it (the till, a door) answers first,
			// when it is in reach, offers something and is seen; else the talk
			if (J == EJudge::Take && Id.StartsWith(TEXT("npc:")) && Hc && !H.bStartPenetrating)
			{
				const FTransform& Tm = Hc->GetComponentTransform();
				const FVector Local = Tm.InverseTransformPositionNoScale(H.ImpactPoint), Half = Tm.GetScale3D().GetAbs() * 50.; // (the engine's cube: 100 cm)
				if (NearBoxEdge(Local, Half, NpcEdgeCm))
				{
					FCollisionQueryParams Behind(Q); Behind.AddIgnoredComponent(Hc);
					TArray<FHitResult> Back;
					Web->GetWorld()->LineTraceMultiByChannel(Back, EyeUE, EyeUE + Dir * 600.0, ECC_GameTraceChannel1, Behind);
					for (const FHitResult& B : Back)
					{
						const FString BId = Web->UsableAt(B.GetComponent());
						if (BId.IsEmpty() || IsLook(BId) || BId.StartsWith(TEXT("npc:"))) { if (S47InterLocal::SolidSight(B.GetComponent())) break; continue; }
						const double BR = RangeOf(BId);
						if (B.Distance / 100.0 <= (BR > 0 ? BR : MaxDist) && !LabelOf(BId).IsEmpty() && !Occluded(EyeUE, B.ImpactPoint, SightSlackCm, B.GetComponent())) return BId;
						break;
					}
				}
			}
			// ENTRANCE-USABLE-20261204 (s47.inter.SmallAim): the charger gives way to the small things beside it
			if (J == EJudge::Take && LowPick(Id) && CVarSmallAim.GetValueOnGameThread() != 0)
			{
				const FString Small = PickSmallNear(EyeUE, Dir);
				if (!Small.IsEmpty()) return Small;
			}
			if (J == EJudge::Take) return Id;
			if (J == EJudge::Pass) { Q.AddIgnoredComponent(Hc); continue; }
			bStop = true; break;
		}
		if (bStop) break;
	}
	if (CVarSmallAim.GetValueOnGameThread() != 0)
	{
		const FString Small = PickSmallNear(EyeUE, Dir);
		if (!Small.IsEmpty()) return Small;
	}
	const FString Door = PickDoorNear(EyeUE, Dir);
	return Door.IsEmpty() ? PickTruckNear(EyeUE, Dir) : Door;
}

FString US47Inter::PickDoorNear(const FVector& EyeUE, const FVector& DirUE) const
{
	// PT159-S7: a door is a big thing aimed at in passing; a crosshair on its jamb, its edge or the gap beside the leaf found nothing.
	// A ball a hand's breadth wide along the same ray finds a door (and only a door) in its reach, still only if the eye sees it.
	UWorld* World = Web ? Web->GetWorld() : nullptr;
	if (!World) return FString();
	TArray<FHitResult> Hits;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PickDoor), false);
	for (int32 Pass = 0; Pass < 6; ++Pass)
	{
		Hits.Reset();
		World->SweepMultiByChannel(Hits, EyeUE, EyeUE + DirUE.GetSafeNormal() * 300.0, FQuat::Identity, ECC_GameTraceChannel1, FCollisionShape::MakeSphere(DoorAimCm), Q);
		if (Hits.IsEmpty()) return FString();
		for (const FHitResult& H : Hits)
		{
			Q.AddIgnoredComponent(H.GetComponent());
			if (H.bStartPenetrating) continue;
			const FString Id = Web->UsableAt(H.GetComponent());
			if (Id.IsEmpty() || IsLook(Id) || !DoorLike(Id, Web->IsDoor(Id))) continue;
			const double R = RangeOf(Id);
			if (H.Distance / 100.0 > (R > 0 ? R : 2.4) || LabelOf(Id).IsEmpty()) continue;
			if (Occluded(EyeUE, H.ImpactPoint, DoorSlackCm, H.GetComponent())) continue;
			return Id;
		}
	}
	return FString();
}

FString US47Inter::PickSmallNear(const FVector& EyeUE, const FVector& DirUE) const
{
	// ENTRANCE-USABLE-20261204: as PickDoorNear, for the hall dresser's small things: a ball SmallAimCm wide along the ray finds one in
	// its reach, with something to offer and in sight. Putting the recorder back is not offered this way (only an exact aim).
	UWorld* World = Web ? Web->GetWorld() : nullptr;
	if (!World) return FString();
	const bool bLazy = CVarSmallLazy.GetValueOnGameThread() != 0;
	if (!SmallDue(bLazy, !bLazy || SmallNearEye(EyeUE)))
	{
		++SmallSkipped;
		return FString();
	}
	if (bLazy && ++SmallSwept % 600 == 0 && FParse::Param(FCommandLine::Get(), TEXT("S47TimeLog")))
		UE_LOG(LogTemp, Display, TEXT("S47: inter: small aim swept %d of %d frames (lazy)"), SmallSwept, SmallSwept + SmallSkipped);
	TArray<FHitResult> Hits;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(S47PickSmall), false);
	for (int32 Pass = 0; Pass < 6; ++Pass)
	{
		Hits.Reset();
		World->SweepMultiByChannel(Hits, EyeUE, EyeUE + DirUE.GetSafeNormal() * 280.0, FQuat::Identity, ECC_GameTraceChannel1, FCollisionShape::MakeSphere(SmallAimCm), Q);
		if (Hits.IsEmpty()) return FString();
		for (const FHitResult& H : Hits)
		{
			Q.AddIgnoredComponent(H.GetComponent());
			if (H.bStartPenetrating) continue;
			const FString Id = Web->UsableAt(H.GetComponent());
			if (Id.IsEmpty() || IsLook(Id) || !SmallThing(Id)) continue;
			const double R = RangeOf(Id);
			if (H.Distance / 100.0 > (R > 0 ? R : 2.4)) continue;
			const FString Label = LabelOf(Id);
			if (Label.IsEmpty() || Label.StartsWith(TEXT("Put "))) continue;
			if (Occluded(EyeUE, H.ImpactPoint, SightSlackCm, H.GetComponent())) continue;
			return Id;
		}
	}
	return FString();
}

bool US47Inter::ExamineAt(const FVector& EyeUE, const FVector& DirUE, FString& OutId, FString& OutText) const
{
	// Interaction.examine: the first thing on the line of sight (60 m) that has something to say
	if (!Web || !Web->GetWorld()) return false;
	TArray<FHitResult> Hits;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(S47Examine), true);
	Web->GetWorld()->LineTraceMultiByChannel(Hits, EyeUE, EyeUE + DirUE.GetSafeNormal() * 6000.0, ECC_GameTraceChannel1, Q);
	for (const FHitResult& H : Hits)
	{
		const FString Id = Web->UsableAt(H.GetComponent());
		if (Id.IsEmpty()) continue;
		const int32 Node = Web->NodeOf(H.GetComponent());
		if (Node >= 0 && !FS47Obj(Web, Node).Shown()) continue; // a hidden group: another area, a room not drawn
		const int32* I = ById.Find(Id);
		const FS47Interactable* It = I ? &Items[*I] : nullptr;
		const FS47Look* Look = (It && It->Examine) ? nullptr : Looks.Find(Id);
		TFunction<FString()> Say = (It && It->Examine) ? It->Examine : (Look ? Look->Say : TFunction<FString()>());
		if (!Say) continue;
		const double R = RangeOf(Id);
		const double Reach = Look ? (Look->Range > 0 ? Look->Range : (R > 0 ? R : 2.4) + 1) : (It ? It->ExamineRange : 8);
		if (H.Distance / 100.0 > Reach) continue;
		const FString Text = Say();
		if (!Text.IsEmpty()) { OutId = Id; OutText = Text; return true; }
	}
	return false;
}

bool US47Inter::SelfTest(TArray<FString>& Lines)
{
	// PT159-S4/S7: the use ray's rules as numbers, from the d159 playtest's cases (centimetres from the eye).
	bool bOk = true;
	auto Check = [&](bool bPass, const TCHAR* What) { bOk &= bPass; Lines.Add(FString(bPass ? TEXT("PASS ") : TEXT("FAIL ")) + TEXT("use prompt: ") + What); };
	// REVIEW2-20261124: a talk box's edge (the till beside a standing person's shoulder) and its middle
	Check(NearBoxEdge(FVector(20, 18, 40), FVector(20, 22, 50), NpcEdgeCm) && !NearBoxEdge(FVector(20, 0, 0), FVector(20, 22, 50), NpcEdgeCm) && NearBoxEdge(FVector(20, 0, 45), FVector(20, 22, 50), NpcEdgeCm)
		&& !NearBoxEdge(FVector(0, 0, 0), FVector(0, 1, 1), NpcEdgeCm),
		TEXT("a use ray on a person's talk box within 10 cm of its edge asks what is behind first; in its middle it is the talk"));
	// The printer from the yard (22:01): eye 1.0 m from its box through the outer wall, the wall's outer face 48 cm away, shown and solid.
	Check(SightBlockedBy(true, false, false, false, false, false, 48, 100, SightSlackCm),
		TEXT("a shown, solid wall between the eye and a thing in reach hides its prompt (the printer through the control room's outer wall)"));
	Check(!SightBlockedBy(true, false, false, false, false, true, 92, 100, SightSlackCm) && !SightBlockedBy(true, false, false, false, false, false, 95, 100, SightSlackCm),
		TEXT("what stands at the target (its casing, a screen's bezel, within reach of its box or the last 10 cm) does not hide it"));
	Check(!SightBlockedBy(false, false, false, false, false, false, 48, 100, SightSlackCm) && !SightBlockedBy(true, true, false, false, false, false, 48, 100, SightSlackCm)
		&& !SightBlockedBy(true, false, true, false, false, false, 48, 100, SightSlackCm) && !SightBlockedBy(true, false, false, true, false, false, 48, 100, SightSlackCm)
		&& !SightBlockedBy(true, false, false, false, true, false, 0, 100, SightSlackCm),
		TEXT("hidden geometry, usable things, glass, people and what the eye stands in do not hide a prompt"));
	// The judge, hit by hit along the ray.
	Check(Judge(true, true, true, true, false, true) == EJudge::Take && Judge(true, true, true, true, false, false) == EJudge::Stop,
		TEXT("a thing in reach with something to offer is taken when in sight, and not through a wall"));
	Check(Judge(true, false, false, false, false, true) == EJudge::Pass && Judge(true, true, false, false, false, true) == EJudge::Pass,
		TEXT("an invisible helper on the ray (a keyhole's pick box out of its 1.5 m, an inert proxy) is looked past to the door behind it"));
	Check(Judge(true, false, false, true, false, true) == EJudge::Stop && Judge(true, true, false, true, false, true) == EJudge::Stop
		&& Judge(false, false, false, true, false, true) == EJudge::Stop && Judge(false, false, false, false, false, true) == EJudge::Pass
		&& Judge(true, true, false, true, true, true) == EJudge::Pass,
		TEXT("a shown, solid thing with nothing to offer still stands in the way; one the eye stands in does not"));
	Check(DoorLike(TEXT("labDoor"), true) && DoorLike(TEXT("eastwing:personnel-door"), false) && DoorLike(TEXT("fieldGate"), false)
		&& DoorLike(TEXT("truck"), false) && !DoorLike(TEXT("lock:eastwing:personnel-door:out"), false) && !DoorLike(TEXT("ff:doormark"), false) && !DoorLike(TEXT("printer"), false),
		TEXT("the photo lab door and the east wing door answer a crosshair a hand's breadth off them; a keyhole, a mark and the printer do not"));
	// PERF-N37: the lazy gate agrees with the old every-frame sweep on fixed inputs (a box 2 m, 3.5 m and 12 m away; off = always)
	{
		const FBox Hall(FVector(-0.1, 1.0, 1.9), FVector(0.1, 1.2, 2.1)); // three metres; eye 2 m / 3.5 m / 12 m off in x (UE: x = three x)
		const bool bNear = SmallBoxNear(Hall, FVector(-100 * 2.1 - 0, 210, 100), SmallReachCm); // eye (-2.1,1.0,2.1): 2.0 m off
		const bool bMid = !SmallBoxNear(Hall, FVector(-360, 210, 100), SmallReachCm);
		const bool bFar = !SmallBoxNear(Hall, FVector(-1200, 210, 100), SmallReachCm);
		Check(bNear && bMid && bFar && SmallBoxNear(FBox(ForceInit), FVector::ZeroVector, SmallReachCm)
			&& SmallDue(false, false) && SmallDue(true, true) && !SmallDue(true, false) && SmallDue(false, true),
			TEXT("small aim lazy: the sweep runs near a small thing and when unsure, not far from them; off sweeps every time"));
	}
	// ENTRANCE-USABLE-20261204
	Check(SmallThing(TEXT("office:key")) && SmallThing(TEXT("saroFieldRadio")) && SmallThing(TEXT("ff:tape:desk")) && !SmallThing(TEXT("ff:charger")) && !SmallThing(TEXT("exitDoor"))
		&& LowPick(TEXT("ff:charger")) && !LowPick(TEXT("office:key")) && SmallAimCm > 5 && SmallAimCm < DoorAimCm,
		TEXT("the spare key, the field radio and the recorder answer a ball a few cm wide and come before the charger; doors keep their own"));
	Check(PassDoorInside(true, true, true) && !PassDoorInside(false, true, true) && !PassDoorInside(true, false, true) && !PassDoorInside(true, true, false),
		TEXT("the eye inside a web door's use box no longer offers the door; off, a ray that hits it, or a truck's boarding box: as before"));
	Check(DoorAimCm >= 10 && DoorAimCm <= 15 && DoorSlackCm > SightSlackCm && NearCm < 36,
		TEXT("the door's aim ball is a hand's breadth, its jamb allowed for, and the reach round a target stays inside a SARO wall's thickness (36 cm)"));
	// The parked truck's footprint (1.05 x 2.75 m half sizes), heading 0 and turned a quarter: 1 m beside it looking at it, 4 m off, looking away.
	{
		double D = 0, Nx = 0, Nz = 0;
		const bool bBeside = TruckAimOk(-2.05, 0, 1, 0, 0, 0, 0, 1.05, 2.75, TruckNearM, D, Nx, Nz) && FMath::Abs(D - 1.0) < 0.01;
		const bool bTurned = TruckAimOk(0, 2.05, 0, -1, 0, 0, HALF_PI, 1.05, 2.75, TruckNearM, D, Nx, Nz) && FMath::Abs(D - 1.0) < 0.01;
		const bool bFar = !TruckAimOk(-5.05, 0, 1, 0, 0, 0, 0, 1.05, 2.75, TruckNearM, D, Nx, Nz);
		const bool bAway = !TruckAimOk(-2.05, 0, -1, 0, 0, 0, 0, 1.05, 2.75, TruckNearM, D, Nx, Nz);
		Check(bBeside && bTurned && bFar && bAway, TEXT("the parked truck answers 1 m beside its box looking at it, not from 4 m and not looking away (s47.m1.TruckNear)"));
	}
	// PLAY2-TRUCKREAR-20261124: the Tripo Jeep's footprint (1.02 x 2.12 half sizes), heading 0, the bed at +Z: from 1.5 m behind the
	// tailgate, beside the bed and at the bed's corner it is the rack; at the driver's door and the hood it is the cab
	{
		double D = 0, Z = 0;
		const bool bBehind = TruckFootAim(0, 3.62, 0, -1, 0, 0, 0, 1.02, 2.12, D, Z) && FMath::Abs(D - 1.5) < .01 && TruckRearZone(Z, 2.12, 1);
		const bool bBedSide = TruckFootAim(-2.5, 1.4, 1, 0, 0, 0, 0, 1.02, 2.12, D, Z) && TruckRearZone(Z, 2.12, 1);
		const bool bCorner = TruckFootAim(-1.8, 3.4, .6, -.8, 0, 0, 0, 1.02, 2.12, D, Z) && TruckRearZone(Z, 2.12, 1);
		const bool bDoor = TruckFootAim(-2.5, -.1, 1, 0, 0, 0, 0, 1.02, 2.12, D, Z) && !TruckRearZone(Z, 2.12, 1);
		const bool bHood = TruckFootAim(0, -3.62, 0, 1, 0, 0, 0, 1.02, 2.12, D, Z) && !TruckRearZone(Z, 2.12, 1);
		const bool bFlip = TruckFootAim(0, -3.62, 0, 1, 0, 0, 0, 1.02, 2.12, D, Z) && TruckRearZone(Z, 2.12, -1); // the bed at -Z: the other end
		const bool bQuarter = TruckFootAim(3.62, 0, -1, 0, 0, 0, HALF_PI, 1.02, 2.12, D, Z) && TruckRearZone(Z, 2.12, 1); // turned a quarter, +Z local is world +X
		Check(bBehind && bBedSide && bCorner && bDoor && bHood && bFlip && bQuarter,
			TEXT("the parked truck's rear (tailgate, the bed from behind, its side and corner) offers the cargo rack; the driver's door and the hood get in (s47.m1.TruckRearCargo)"));
	}
	return bOk;
}
