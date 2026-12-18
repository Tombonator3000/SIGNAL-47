#pragma once

#include "S47AnchorRegistry.h"
#include "S47HighwayLandscape.h"
#include "S47Main.h"
#include "S47OpenLand.h"
#include "S47Three.h"
#include "S47Web.h"
#include "S47World.h"

namespace S47FieldFrame
{
	inline FString Frame(const FString& Area)
	{
		if (Area == TEXT("motel")) return TEXT("saro");
		if (Area == TEXT("diner")) return TEXT("road");
		return S47HighwayLandscape::Exterior(Area) ? Area : FString();
	}

	inline FString ActiveLeg(const US47Main* M)
	{
		const FString Shown = M && M->Web ? Frame(M->Web->Area()) : FString();
		if (M && M->World && M->World->bDriving && Frame(M->World->Leg) != Shown) return {};
		return Shown;
	}

	// Registry area X/Z are road-local except for SARO. The live motel desk, unlike
	// other land lures, is exported in the SARO scene (FS47Places::MotelDesk).
	inline FVector Scene(const FS47AnchorEntry& A, const FString& Leg)
	{
		const bool Desk = A.Area == TEXT("land") && A.Id == TEXT("motel") && A.Kind == TEXT("lure")
			&& A.Source == S47AnchorRegistry::ESource::LiveActor && A.bHasPosThree;
		FVector P = Desk ? A.PosThree : A.AreaPosThree;
		if (Desk || A.Area == TEXT("saro"))
		{
			double X = 0., Z = 0.;
			S47OpenLand::RoadOf(TEXT("saro"), P.X, P.Z, X, Z);
			P.X = X;
			P.Z = Z;
		}
		FVector ScenePos = S47OpenLand::FromRoad(Leg, P.X, P.Z);
		ScenePos.Y = P.Y + S47HighwayLandscape::AreaTransform(Leg).GetTranslation().Z * .01;
		return ScenePos;
	}

	// Synthetic fallback is relative to the player's current scene, unlike registered entries.
	inline void Freeze(FS47AnchorEntry& A, const FString& Leg)
	{
		if (A.bHasAreaPosThree) return;
		const FVector P = A.bHasPosThree ? A.PosThree : S47Three::ToThree(A.WorldUE);
		FVector Road = S47HighwayLandscape::ToCanonical(Leg.IsEmpty() ? FString(TEXT("saro")) : Leg, P);
		Road.X -= 8000.;
		A.AreaPosThree = Road;
		if (A.Area == TEXT("saro"))
		{
			A.AreaPosThree = S47OpenLand::FromRoad(TEXT("saro"), Road.X, Road.Z);
			A.AreaPosThree.Y = Road.Y;
		}
		A.bHasAreaPosThree = true;
	}

	inline double Yaw(const FString& Leg)
	{
		return S47HighwayLandscape::AreaTransform(Leg).Rotator().Yaw;
	}
}
