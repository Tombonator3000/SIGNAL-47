#pragma once
#include "CoreMinimal.h"

class AS47Web;
class US47Main;
class UStaticMeshComponent;
class UStaticMesh;

// FAB-FACTORY-20261120 (Tom, 20 November 2026: props from the free FAB pack «Post-Apocalyptic Factory Overgrown Factory Facility &
// Vehicles», Indus North, Personal licence, made for UE 5.1). The pack lives only in the local checkout at /Game/OvergrownFactoryENV
// (unreal/.gitignore keeps it out of Git) and its assets are never edited or saved again: everything here is placed at run time.
//
// What goes where (s47.fab.Factory 1, the default):
//  - SARO's standby generator: SM_DieselGenerator_01 on a new pad in the pocket behind the control room, where Grounds.ts things()'s
//    beige housing stood (x 4.3, z 8.4). The housing (node 648, g445), its dark batch (node 649, g446: louvres, exhaust, the old control
//    box, and the dumpster's lid and feet, which are drawn again here) and its STANDBY GENERATOR card (node 650, g447) are hidden. The
//    Freeform generator control box, its interaction, sound and the old walk box stay as they are (S47FreeformWorld).
//  - The array: wooden cable drums beside the drive cabinets of S-01, S-02, S-04 and S-05, off the cable trench and the cabinet door.
//  - The east wing garage: three rusty drums by the roll-up door and a pallet jack along the west wall.
//  - The Alderete farm: a wheelbarrow and a wooden crate in front of the barn, two drums by the fuel tank (S47FarmDressing's fab rows).
// FAB-FACTORY2-20261120 (Tom: «Er det mer fra factory assets vi kan bruke? Reoler, utstyr, ledninger etc? Og flere steder?»):
//  - The array: at S-01..S-05 a cable on the ground from the drive cabinet's outer side, beside the spur, out to a junction box
//    (SM_ElectricBox_02) on a galvanised post where it comes up from the trench: cables to follow to the cabinets.
//  - SARO's walls: the generator's disconnect (SM_ElectricalPanel_01) on the annex's east wall in the pocket, its feed over the ground
//    from the set; a distribution panel with its conduit on the garage's east wall.
//  - Caliche: in the gas station's bay a stack of tyres, two drums, oil under the lift (decals); behind it a trash drum, cartons, a cone
//    and two drums; behind the sheriff's and the radio station's a trash drum and cartons; an air conditioner on each of their flat roofs.
// The pack's master material carries a moss layer (Moss_Opacity .2, .878 on two instances): every slot gets a dynamic instance with
// the moss at 0 (New Mexico, April 1986: nothing green grows on steel or wood).
// s47.fab.Factory 0, or the pack missing (one log line): exactly the old look and props.
namespace S47FabFactory
{
 // The cvar and the pack together: the FAB props stand.
 bool On();
 // The pack's meshes are there (cooked or in the editor's content).
 bool PackPresent();
 // F10: flip s47.fab.Factory; what is drawn follows at once, the farm's solids with the next area load.
 bool Toggle();
 // A pack mesh by its asset name (SM_Barrel_02), or null when the pack is missing.
 UStaticMesh* Mesh(const TCHAR* Name);
 // Every material slot of C as a dynamic instance with the pack's moss layer at 0.
 void MossOff(UStaticMeshComponent* C);
 // SARO's props (generator, array drums, garage). Called from S47FreeformWorld::Apply every step: builds once per web, then shows the
 // FAB props or the old ones as On() and bActive say.
 void ReconcileSaro(US47Main* M, bool bActive);
 // FAB-FACTORY2-20261120: Caliche's pieces (the gas station's bay and back, the sheriff's and the radio station's backs and roofs), built
 // the first time the town is drawn, shown as On() and bActive say.
 void ReconcileTown(US47Main* M, bool bActive);
 // Both, every Freeform step (S47FreeformWorld::Step): F10 and the console take effect at once, and the town is built when first seen.
 void Step(US47Main* M, bool bActive);
 int32 TownShown();
 // How many FAB pieces are drawn at SARO now, and whether the old generator housing is hidden (tests, the F10 line).
 int32 SaroShown();
 // GENERATOR-20261120: while the FAB set stands (built and shown), the top of its stack (Exhaust) and, when its disconnect is on the
 // annex wall, the place for that panel's pilot lamp on its door, in three.js metres. False while the old housing stands.
 bool GeneratorPoints(US47Main* M, FVector& Exhaust, FVector& DisconnectLamp, bool& bDisconnect);
 // ONE-STATION-20261208: each town piece's walk box (three x, z) where it is built (the rear yard's moved ones at their new spots)
 void ForEachTownBlock(TFunctionRef<void(const TCHAR* Id, double MinX, double MaxX, double MinZ, double MaxZ)> Visit);
 bool SelfTest(TArray<FString>& Lines);
}
