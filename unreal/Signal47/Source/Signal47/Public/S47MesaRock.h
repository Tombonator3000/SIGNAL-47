#pragma once
#include "CoreMinimal.h"
class AS47Web;
// Distant New Mexico mesas: swaps the Caliche CN5 backdrop (prop:streetGroundMesas, per-slot palette) and the
// legacy exported vertex-coloured mesa meshes ("mesas", "mesas:near")
// onto /Game/Licensed/Backdrop/M_S47_MesaRock (world-aligned photo sandstone x vertex colour).
// Areas load lazily, so Step rescans now and then. Without the licensed material nothing changes.
namespace S47MesaRock
{
 void Step(AS47Web* Web,double Dt);
 /** SURVEY-01: the desert ground's shared instance SARO's yard is drawn with (its tone follows the day), null before it is made
  *  or without M_S47_DesertGround. S47Station01Fix lays it on STATION 01's own sand. */
 class UMaterialInstanceDynamic* DesertGround();
}
