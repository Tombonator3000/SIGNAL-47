#pragma once

#include "CoreMinimal.h"
#include "S47AnchorRegistry.h"
#include "S47FieldTicker.h"
#include "S47Json.h"
#include "S47LoudSlots.h"

class FS47FreeformSession;
class US47Main;
class UPrimitiveComponent;

/**
 * Etappe 4C: Aktiv 3D Hive-lokker og felt-manifestasjon (rene C++-typer uten UHT-makroer).
 *
 * Knytter sammen S47HiveLures / FS47FieldTicker med .umap-ankre (FS47AnchorRegistry),
 * ekte /Game/ PBR-meshes + Niagara FX + 3D-lyd, FS47OmenSource, S47Gaze::FWatcher +
 * S47PhotoGaze::Stands, samt lagrede konsekvenser til neste natt (Followed vs Ignored).
 */
enum class ES47ManifestVisual : uint8
{
	CraftSaucer,
	CraftTriangle,
	Orb,
	ShadowFigure,
	Crawler,
	Cosmic
};

enum class ES47ManifestOutcome : uint8
{
	None,
	Followed,
	Ignored
};

struct SIGNAL47_API FS47ManifestConsequence
{
	int32 Night = 0;
	bool bFollowed = false;
	FName AnchorId;
	FName Area;
	FString SourceId;
	FString OutcomeText;
	bool bNextNightAtSaro = false;
};

namespace FS47HiveFieldManifest
{
	/** Starter en manifestasjon fra en reell felt-ticker etter lydforvarselet. */
	SIGNAL47_API bool TriggerFromTicker(US47Main* M, FS47FreeformSession& S, const FS47FieldTickerDef& Def, const FS47AnchorEntry* PreferredAnchor = nullptr);

	/** Starter en 3D-manifestasjon når en Hive-lokker aktiveres eller går ut i feltet. */
	SIGNAL47_API bool TriggerFromLure(US47Main* M, FS47FreeformSession& S, const TCHAR* LureVariantName, int32 Night, int32 EmissionSlot = -1);

	/** Noterer at en ikke-fysisk Hive-lokker ble ignorert, så neste natt trekker nærmere SARO. */
	SIGNAL47_API void NoteLureIgnored(US47Main* M, FS47FreeformSession& S, int32 Night, const TCHAR* LureVariantName);

	/** Kjør én ramme i FS47FreeformSession::Step. */
	SIGNAL47_API void Step(US47Main* M, FS47FreeformSession& S, double Dt);
	SIGNAL47_API void BeforeClockSkip(US47Main* M, FS47FreeformSession& S, double To);

	SIGNAL47_API bool Active();
	SIGNAL47_API FName ActiveAnchorId();
	SIGNAL47_API FString ActiveSourceId();
	// The active body only. An orb is graded as a light, never by the Niagara simulation bounds.
	SIGNAL47_API const UPrimitiveComponent* PhotoBody(US47Main* M, bool& bOrb);
	SIGNAL47_API bool ShouldPrioritizeSaro(int32 Night);

	// A previous night's completed lure with its matching log entry. No pending radio state.
	SIGNAL47_API FName LastNightLure(const FS47FreeformSession& Session);
	SIGNAL47_API int32 FollowedCount();
	SIGNAL47_API int32 IgnoredCount();
	SIGNAL47_API const TArray<FS47ManifestConsequence>& Consequences();

	/** Velger og normaliserer anker via FS47AnchorRegistry (foretrekker lure, deretter stage; saro ved Ignored). */
	SIGNAL47_API FS47AnchorEntry ResolveAnchorFor(US47Main* M, FName PreferredArea, FName PreferredKind, FName PreferredId, bool bPreferSaro);

	SIGNAL47_API S47J::FObj Save();
	SIGNAL47_API void Load(const S47J::FObj& Saved);
	SIGNAL47_API void Reset();
	SIGNAL47_API void CancelForTest();

	SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
