#pragma once
#include "CoreMinimal.h"

class AS47Web;
class FS47Fleet;
struct FS47Truck;

/** Tom's existing Tripo art; the original transport/story controllers remain authoritative. */
class SIGNAL47_API FS47TripoFleet
{
public:
 static TUniquePtr<FS47Fleet> InstallJeep(AS47Web* Web,FS47Truck& Truck);
 static void InstallWorld(AS47Web* Web);
private:
 /** JEEP2-20261117: the Jeep modelled to Tom's references; empty unless every one of its meshes is imported. */
 static TUniquePtr<FS47Fleet> InstallJeep2(AS47Web* Web,FS47Truck& Truck);
};
