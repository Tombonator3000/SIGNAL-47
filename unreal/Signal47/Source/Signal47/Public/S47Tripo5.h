#pragma once
#include "CoreMinimal.h"

// TRIPO5-20261121 (Tom, 21 November): his five Tripo figures from the AlienEncounterConcepts sheets (Docs/Design/World/
// AlienEncounterConcepts), one for each of five historical accounts: Pascagoula 1973, Quarouble 1954, Kelly-Hopkinsville 1955,
// Flatwoods 1952, Petare 1954. Made on his paid Tripo plan: private, under /Game/Licensed/Tripo5, never in Git (Content/Licensed is
// ignored; /Game/Licensed is cooked whole). Prepared and imported with Tools/tripo5 (README): static meshes, decimated to 40k
// triangles with Unreal's LOD1/LOD2, baked 2K PBR, a simple capsule. Foot pivot on the ground, facing +Y (Three +Z), as the TripoNew
// figures. Flatwoods hovers: its hem is HoverM over its pivot, so that it floats when stood on the ground.
// Each is the static prop "glimpse_<id>" (S47RoadGlimpse::PathOf, S47Happenings), so a scenario may show it as it shows the Nordic.
// No rig and no animation yet (the animation rule: real motion retargeted, a later step). A build without them has none of them.
namespace S47Tripo5
{
 struct FModel
 {
  const TCHAR* Id;     // pascagoula, quarouble, kelly, flatwoods, petare: the prop is "glimpse_<Id>"
  const TCHAR* Label;  // for a log or a menu
  const TCHAR* Path;   // the private model
  double HeightM;      // the figure, foot (Flatwoods: hem) to top, as prepared
  const TCHAR* Group;  // the photograph's group (FS47FreeformDirector::StrangeGroupOf): SCEN-DOSSIER-JN-20261122, its own dossier kind's id
  const TCHAR* Before; // the group it was filed under before it had its own (s47.dossier.Later 0): the small ones', or the tall figure's
 };
 inline constexpr double HoverM = .15;
 SIGNAL47_API const TArray<FModel>& Models();
 SIGNAL47_API const FModel* Find(const FString& Id);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
