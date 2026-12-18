#include "S47Graphics.h"
#include "S47Json.h"
#include "S47VramGuard.h"
#include "S47Perf.h"

namespace
{
	// Reject wrong JSON types, non-finite/fractional values, and values outside the documented
	// domain. A broken field falls back independently to the legacy preset, not an unsafe cast.
	int32 ReadInt(const TSharedPtr<FJsonObject>& O, const TCHAR* Key, int32 Default, int32 Min, int32 Max)
	{
		double Value = 0;
		const TSharedPtr<FJsonValue> Field = O.IsValid() ? O->TryGetField(Key) : nullptr;
		if (!Field.IsValid() || Field->Type != EJson::Number || !Field->TryGetNumber(Value) || !FMath::IsFinite(Value) ||
			Value < Min || Value > Max || FMath::FloorToDouble(Value) != Value) return Default;
		return int32(Value);
	}
}

FS47GraphicsSettings FS47GraphicsSettings::ForPreset(const FString& Value)
{
	FS47GraphicsSettings S;
	const FString Id = Value.TrimStartAndEnd().ToLower();
	if (Id == TEXT("low") || Id == TEXT("verylow"))
	{
		S.Shadows = 1; S.IndirectLighting = 0; S.Reflections = 1; S.AntiAliasing = 1;
		S.Fog = 0; S.Clouds = 0; S.Effects = 0; S.Detail = 0; S.Mirrors = 0;
		if (Id == TEXT("verylow"))
		{
			S.RenderScale = 50; S.Shadows = 0; S.Reflections = 0; S.Textures = 0; S.bHardwareRayTracing = false;
		}
	}
	else if (Id == TEXT("medium"))
	{
		// Keep image resolution while reducing indirect lighting and texture pressure first.
		S.IndirectLighting = 0; S.Reflections = 1; S.Textures = 1; S.Effects = 0; S.bHardwareRayTracing = false;
	}
	else if (Id == TEXT("ultra") || Id == TEXT("max"))
	{
		S.RenderScale = 100; S.Shadows = 3; S.IndirectLighting = 2; S.Reflections = 3;
		S.AntiAliasing = 3; S.Fog = 2; S.Clouds = 2; S.Detail = 2; S.Mirrors = 2;
		// GRAPHICS-MAX-20261203: Ultra with the MAX tiers of shadows, indirect lighting and reflections (S47Lighting); only chosen by name
		if (Id == TEXT("max")) { S.Shadows = 4; S.IndirectLighting = 3; S.Reflections = 4; }
	}
	return S;
}

void FS47GraphicsSettings::Normalize()
{
	RenderScale = FMath::Clamp(RenderScale, 50, 100);
	Shadows = FMath::Clamp(Shadows, 0, 4); IndirectLighting = FMath::Clamp(IndirectLighting, 0, 3);
	Reflections = FMath::Clamp(Reflections, 0, 4); Textures = FMath::Clamp(Textures, 0, 3);
	AntiAliasing = FMath::Clamp(AntiAliasing, 1, 3); Fog = FMath::Clamp(Fog, 0, 2);
	Clouds = FMath::Clamp(Clouds, 0, 2); Effects = FMath::Clamp(Effects, 0, 1); Detail = FMath::Clamp(Detail, 0, 2);
	Mirrors = FMath::Clamp(Mirrors, 0, 2);
	Look86 = FMath::Clamp(Look86, 0, 2);
}

FS47GraphicsSettings FS47GraphicsSettings::FromJson(const TSharedPtr<FJsonObject>& O, const FString& LegacyQuality)
{
	FS47GraphicsSettings S = ForPreset(LegacyQuality);
	if (!O.IsValid() || ReadInt(O, TEXT("version"), -1, 1, 1) != 1) return S;
	S.RenderScale = ReadInt(O, TEXT("renderScale"), S.RenderScale, 50, 100);
	// GRAPHICS-MAX-20261203: 4, 3 and 4 are MAX; a file from before MAX holds at most Ultra's 3, 2 and 3 and loads as it was
	S.Shadows = ReadInt(O, TEXT("shadows"), S.Shadows, 0, 4);
	S.IndirectLighting = ReadInt(O, TEXT("indirectLighting"), S.IndirectLighting, 0, 3);
	S.Reflections = ReadInt(O, TEXT("reflections"), S.Reflections, 0, 4);
	S.Textures = ReadInt(O, TEXT("textures"), S.Textures, 0, 3);
	S.AntiAliasing = ReadInt(O, TEXT("antiAliasing"), S.AntiAliasing, 1, 3);
	S.Fog = ReadInt(O, TEXT("fog"), S.Fog, 0, 2);
	S.Clouds = ReadInt(O, TEXT("clouds"), S.Clouds, 0, 2);
	S.Effects = ReadInt(O, TEXT("effects"), S.Effects, 0, 1);
	S.Detail = ReadInt(O, TEXT("detail"), S.Detail, 0, 2);
	// MIRROR-OPTION-20261126: a file from before the option has no key: the saved preset's mirrors (Low 0, Medium/High 1 = lite, Ultra 2),
	// so an old preset still reads as that preset
	S.Mirrors = ReadInt(O, TEXT("mirrors"), S.Mirrors, 0, 2);
	// LOOK86-OPTION-20261126: a file from before the option has no key: off, as the game was
	S.Look86 = ReadInt(O, TEXT("look86"), 0, 0, 2);
	bool Hardware = S.bHardwareRayTracing;
	const TSharedPtr<FJsonValue> HardwareField = O->TryGetField(TEXT("hardwareRayTracing"));
	if (HardwareField.IsValid() && HardwareField->Type == EJson::Boolean && HardwareField->TryGetBool(Hardware)) S.bHardwareRayTracing = Hardware;
	// GRAPHICS-MAX-20261203: no key (a file from before the option) or a wrong type: off
	bool Mega = false;
	const TSharedPtr<FJsonValue> MegaField = O->TryGetField(TEXT("megaLights"));
	S.bMegaLights = MegaField.IsValid() && MegaField->Type == EJson::Boolean && MegaField->TryGetBool(Mega) && Mega;
	return S;
}

TSharedPtr<FJsonObject> FS47GraphicsSettings::ToJson() const
{
	FS47GraphicsSettings S = *this; S.Normalize();
	auto O = S47J::New();
	S47J::Set(O, TEXT("version"), 1);
	S47J::Set(O, TEXT("renderScale"), S.RenderScale); S47J::Set(O, TEXT("shadows"), S.Shadows);
	S47J::Set(O, TEXT("indirectLighting"), S.IndirectLighting); S47J::Set(O, TEXT("reflections"), S.Reflections);
	S47J::Set(O, TEXT("textures"), S.Textures); S47J::Set(O, TEXT("antiAliasing"), S.AntiAliasing);
	S47J::Set(O, TEXT("fog"), S.Fog); S47J::Set(O, TEXT("clouds"), S.Clouds);
	S47J::Set(O, TEXT("effects"), S.Effects); S47J::Set(O, TEXT("detail"), S.Detail);
	S47J::Set(O, TEXT("mirrors"), S.Mirrors);
	S47J::Set(O, TEXT("look86"), S.Look86);
	S47J::Set(O, TEXT("hardwareRayTracing"), S.bHardwareRayTracing);
	S47J::Set(O, TEXT("megaLights"), S.bMegaLights);
	return O;
}

bool FS47GraphicsSettings::operator==(const FS47GraphicsSettings& O) const
{
	return RenderScale == O.RenderScale && Shadows == O.Shadows && IndirectLighting == O.IndirectLighting &&
		Reflections == O.Reflections && Textures == O.Textures && AntiAliasing == O.AntiAliasing && Fog == O.Fog &&
		Clouds == O.Clouds && Effects == O.Effects && Detail == O.Detail && Mirrors == O.Mirrors && Look86 == O.Look86 && bHardwareRayTracing == O.bHardwareRayTracing && bMegaLights == O.bMegaLights;
}

FString FS47GraphicsSettings::PresetId() const
{
	for (const TCHAR* Id : { TEXT("verylow"), TEXT("low"), TEXT("medium"), TEXT("high"), TEXT("ultra"), TEXT("max") })
	{ // the film look is a taste, not a cost: it never makes a preset Custom (nor the experimental MegaLights switch, GRAPHICS-MAX-20261203)
		FS47GraphicsSettings P = ForPreset(Id); P.Look86 = Look86; P.bMegaLights = bMegaLights;
		if (*this == P) return Id;
	}
	return TEXT("custom");
}

FString FS47GraphicsSettings::LegacyQuality() const
{
	return Detail == 0 ? TEXT("low") : Detail == 2 ? TEXT("ultra") : TEXT("high");
}

int32 FS47GraphicsSettings::ResolvedReflections() const
{
	return IndirectLighting == 0 && Reflections >= 2 ? 1 : Reflections;
}

bool FS47GraphicsSettings::SelfTest(TArray<FString>& Out)
{
	bool Ok = true;
	auto Check = [&](bool Pass, const TCHAR* Name) { Ok &= Pass; Out.Add(FString(Pass ? TEXT("ok  graphics: ") : TEXT("FAIL graphics: ")) + Name); };
	for (const TCHAR* Id : { TEXT("verylow"), TEXT("low"), TEXT("medium"), TEXT("high"), TEXT("ultra"), TEXT("max") })
	{
		const FS47GraphicsSettings S = ForPreset(Id);
		Check(S.PresetId() == Id && FromJson(S47J::Read(S47J::Write(S.ToJson())), TEXT("high")) == S, *FString::Printf(TEXT("%s actual JSON serialization round trip and preset identity"), Id));
	}
	const auto Low = ForPreset(TEXT("low")), High = ForPreset(TEXT("high")), Ultra = ForPreset(TEXT("ultra")), VeryLow = ForPreset(TEXT("verylow"));
	Check(Low.RenderScale == 60 && Low.Shadows == 1 && Low.IndirectLighting == 0 && Low.Reflections == 1 && Low.Textures == 3 && Low.Fog == 0 && Low.Clouds == 0, TEXT("legacy Low renderer settings retained"));
	Check(High == FS47GraphicsSettings() && Ultra.RenderScale == 100 && Ultra.Shadows == 3 && Ultra.IndirectLighting == 2 && Ultra.Reflections == 3 && Ultra.Textures == 3, TEXT("legacy High and Ultra renderer settings retained"));
	Check(VeryLow.RenderScale == 50 && VeryLow.Shadows == 0 && VeryLow.IndirectLighting == 0 && VeryLow.Reflections == 0 && VeryLow.Fog == 0 && VeryLow.Clouds == 0 && VeryLow.Effects == 0 && !VeryLow.bHardwareRayTracing, TEXT("Very Low reduces costly features without a story option"));
	Check(FromJson(nullptr, TEXT("ultra")) == Ultra && FromJson(nullptr, TEXT("low")) == Low && ForPreset(TEXT("invalid")) == High, TEXT("missing graphics object migrates old quality and invalid preset is safe High"));
	auto Broken = S47J::Read(TEXT("{\"version\":1,\"renderScale\":1e100,\"shadows\":\"off\",\"indirectLighting\":null,\"reflections\":1.5,\"textures\":true,\"antiAliasing\":0,\"fog\":-1,\"clouds\":99,\"effects\":[],\"detail\":{},\"hardwareRayTracing\":\"false\"}"));
	Check(FromJson(Broken, TEXT("high")) == High, TEXT("invalid types, fractions and extreme values fall back field by field"));
	S47J::Set(Broken, TEXT("renderScale"), 75); const auto Partial = FromJson(Broken, TEXT("high"));
	Check(Partial.RenderScale == 75 && Partial.Shadows == High.Shadows && Partial.PresetId() == TEXT("custom"), TEXT("valid field survives damaged siblings and becomes Custom"));
	S47J::Set(Broken, TEXT("version"), 2);
	Check(FromJson(Broken, TEXT("low")) == Low, TEXT("unknown schema versions preserve legacy fallback"));
	auto Limits = High; Limits.RenderScale = 999; Limits.Shadows = -1; Limits.Reflections = 9; Limits.AntiAliasing = 0; Limits.Normalize();
	Check(Limits.RenderScale == 100 && Limits.Shadows == 0 && Limits.Reflections == 4 && Limits.AntiAliasing == 1, TEXT("runtime values normalize before application"));
	{ // GRAPHICS-MAX-20261203
		const auto Max = ForPreset(TEXT("MAX"));
		auto Same = Max; Same.Shadows = Ultra.Shadows; Same.IndirectLighting = Ultra.IndirectLighting; Same.Reflections = Ultra.Reflections;
		Check(Max.Shadows == 4 && Max.IndirectLighting == 3 && Max.Reflections == 4 && Max.Detail == 2 && Same == Ultra && Max.PresetId() == TEXT("max") && !Max.bMegaLights,
			TEXT("max: Ultra with shadows 4, indirect lighting 3, reflections 4 and full scenery detail; MegaLights stays off"));
		const auto UltraFile = FromJson(S47J::Read(S47J::Write(Ultra.ToJson())), TEXT("ultra")), OldUltra = FromJson(S47J::Read(TEXT("{\"version\":1,\"shadows\":3,\"indirectLighting\":2,\"reflections\":3}")), TEXT("ultra"));
		Check(UltraFile == Ultra && UltraFile.PresetId() == TEXT("ultra") && OldUltra.Shadows == 3 && OldUltra.IndirectLighting == 2 && OldUltra.Reflections == 3 && FromJson(nullptr, TEXT("ultra")) == Ultra && High == FS47GraphicsSettings(),
			TEXT("max: an old Ultra file and the legacy quality 'ultra' stay Ultra (never MAX); High stays the default"));
		auto Over = S47J::Read(TEXT("{\"version\":1,\"shadows\":5,\"indirectLighting\":4,\"reflections\":5}"));
		const auto OverLoaded = FromJson(Over, TEXT("high"));
		Check(OverLoaded.Shadows == High.Shadows && OverLoaded.IndirectLighting == High.IndirectLighting && OverLoaded.Reflections == High.Reflections,
			TEXT("max: values past MAX fall back field by field"));
		auto Mega = High; Mega.bMegaLights = true;
		auto NoMega = High.ToJson(); NoMega->RemoveField(TEXT("megaLights"));
		Check(Mega.PresetId() == TEXT("high") && Mega != High && FromJson(S47J::Read(S47J::Write(Mega.ToJson())), TEXT("high")) == Mega && !FromJson(NoMega, TEXT("high")).bMegaLights,
			TEXT("megaLights: saved, absent key loads OFF, never makes a preset Custom"));
	}
	Check(Low.LegacyQuality() == TEXT("low") && High.LegacyQuality() == TEXT("high") && Ultra.LegacyQuality() == TEXT("ultra"), TEXT("legacy detail consumers retain existing tiers"));
	auto ReflectionFallback = High; ReflectionFallback.IndirectLighting = 0;
	Check(ReflectionFallback.Reflections == 2 && ReflectionFallback.ResolvedReflections() == 1, TEXT("GI off resolves selected Lumen reflections to portable screen space"));
	ReflectionFallback.IndirectLighting = 1;
	Check(ReflectionFallback.ResolvedReflections() == 2 && ReflectionFallback == High, TEXT("GI restored recovers the preserved Lumen reflection preference"));
	// MIRROR-OPTION-20261126: the mirror tier follows the presets, loads as Standard from an older file, and clamps
	{ // LOOK86-OPTION-20261126
		auto L = High; L.Look86 = 2; auto Old = S47J::Read(TEXT("{\"version\":1}")); L.Normalize();
		auto Back = FromJson(S47J::Read(S47J::Write(L.ToJson())), TEXT("high")); auto Bad = High; Bad.Look86 = 9; Bad.Normalize();
		Check(High.Look86 == 0 && L.PresetId() == TEXT("high") && Back.Look86 == 2 && FromJson(Old, TEXT("high")).Look86 == 0 && Bad.Look86 == 2, TEXT("look86: off in every preset, saved, absent key loads OFF, never makes a preset Custom, normalize clamps 0..2"));
	}
	Check(VeryLow.Mirrors == 0 && Low.Mirrors == 0 && ForPreset(TEXT("medium")).Mirrors == 1 && High.Mirrors == 1 && Ultra.Mirrors == 2, TEXT("mirrors: Low 0, Medium and High 1 (lite), Ultra 2 (full)"));
	{
		auto NoKey = High.ToJson(); NoKey->RemoveField(TEXT("mirrors"));
		const auto Loaded = FromJson(NoKey, TEXT("high"));
		auto NoKeyUltra = Ultra.ToJson(); NoKeyUltra->RemoveField(TEXT("mirrors"));
		const auto LoadedUltra = FromJson(NoKeyUltra, TEXT("ultra"));
		Check(Loaded == High && Loaded.PresetId() == TEXT("high") && LoadedUltra.Mirrors == Ultra.Mirrors && LoadedUltra.PresetId() == TEXT("ultra"), TEXT("mirrors: settings without the key load as their preset's mirrors (High and Ultra stay themselves)"));
		auto MirrorTier = High; MirrorTier.Mirrors = 2;
		Check(MirrorTier != High && MirrorTier.PresetId() == TEXT("custom") && FromJson(S47J::Read(S47J::Write(MirrorTier.ToJson())), TEXT("high")) == MirrorTier, TEXT("mirrors: Full on High reads as Custom and survives JSON"));
		MirrorTier.Mirrors = 9; MirrorTier.Normalize(); const int32 MirrorHigh = MirrorTier.Mirrors; MirrorTier.Mirrors = -3; MirrorTier.Normalize();
		Check(MirrorHigh == 2 && MirrorTier.Mirrors == 0, TEXT("mirrors: normalize clamps to 0..2"));
	}
	Ok &= S47VramGuard::SelfTest(Out); // VRAM-GUARD-20261123: the budget model, the caps and the level it runs
	Ok &= S47Perf::SelfTest(Out); // GPU-FPS-20261126: the s47.perf cuts exist, are 1 (on) by default and name real engine variables
	return Ok;
}
