#pragma once
#include "CoreMinimal.h"
#include "S47WebAudio.h"

// DOG-REAL-20261123 (Tom 22 Nov: the synthesised dog sounds were bad): real CC0 dog recordings (unreal/AudioSource/sfx/dog_real_*.wav,
// cut by provenance/dog-real/cut_dog_real.py; audio-raw.py gives them the keys dogRealWhimperA1..3, dogRealWhimperB1..3, dogRealPantC,
// dogRealBarkWhine, dogRealBarkWhineShort, dogRealBarkFar1, dogRealBarkFar2) play wherever the game plays dog0 or dog1: the lookup of
// those two names (US47Audio::Sfx, FS47Ambience::Far and PlayAt) answers with the next real cut instead, so no call site, saved tape or
// self-test changes. s47.audio.DogReal 0 plays the old synthesised dog0 and dog1; a build without the files keeps them too.
namespace S47DogReal
{
 bool Enabled();
 // The real cut to play in place of Name (dog0, dog1) when DogReal is on and the bank has it; null otherwise (then the name's own buffer).
 TSharedPtr<FS47AudioBuffer> For(const TMap<FString, TSharedPtr<FS47AudioBuffer>>& Buf, const FString& Name);
 // A whimper to play where the game wants the dog to whimper: a real cut's key when DogReal is on and the bank has one, else Old.
 FString Whimper(const TMap<FString, TSharedPtr<FS47AudioBuffer>>& Buf, const TCHAR* Old);
 // The panting key (the dogs lying down by the pump), or empty when off or missing.
 FString Pant(const TMap<FString, TSharedPtr<FS47AudioBuffer>>& Buf);
}
