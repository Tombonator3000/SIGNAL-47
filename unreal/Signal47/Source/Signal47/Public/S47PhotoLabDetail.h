#pragma once

class AS47Web;
class USceneComponent;

// Additive authored fittings only; the original lab owns collision, interactions and light state.
namespace S47PhotoLabDetail
{
 bool Build(AS47Web* World);
 enum class EArchivePickup { Camera, Film };
 // Optional, owned by the current level. Consume immediately, never cache across Web changes.
 const USceneComponent* ArchiveMount(AS47Web& Web, EArchivePickup Pickup);
}
