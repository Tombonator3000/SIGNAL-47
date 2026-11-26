#pragma once

#include "CoreMinimal.h"

// D203-20261126 (s47.perf.Tex8kBias): the few textures imported at 8192 (the gas shop's cash register _BC/_N/_ORM, the heavy truck's
// base colour, the smoke flipbook, a crewneck stitch mask) streamed at 4096 below Ultra. In a cooked build the asset's LODBias is spent
// at cook time and ignored at run time; NumCinematicMipLevels is read by the streamer every update, so the top mip(s) are held back
// with it. The sky (TEXTUREGROUP_Skybox, never streamed) is left alone.
namespace S47TexCap
{
	// how many top mips to hold back on a texture this large in this group: Bias (the cvar) when the top mip is above 4096 on either
	// side, the group is not the sky and the graphics are not Ultra; else 0. Pure, for the self test.
	SIGNAL47_API int32 WantedHold(int32 Bias, int32 Width, int32 Height, int32 Group, bool bUltra, bool bStreamable);
	// ApplyGraphicsSettings: Ultra keeps the full size
	SIGNAL47_API void SetUltra(bool bUltra);
	// the loaded textures brought to what WantedHold says (also run every few seconds for textures loaded since); returns how many changed
	SIGNAL47_API int32 ApplyNow();
	SIGNAL47_API bool SelfTest(TArray<FString>& Out);
}
