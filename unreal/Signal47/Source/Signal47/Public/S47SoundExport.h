#pragma once

#include "CoreMinimal.h"
#include "S47Audio.h"
#include "UObject/StrongObjectPtr.h"

// N1110 (dev only, not in shipping): -S47ExportSounds=<dir> renders today's synthesised sounds offline into 16-bit 48 kHz WAVE files
// (and an index.txt that says where each one plays), then lets the game go on; -S47ExportSoundsQuit exits after the export.
// Every clip runs the game's own code (FS47CB, FS47EncounterSound, S47AlienKinds, FS47ReceiverSound, US47Audio::Step and Beep) on a
// shadow of the live audio: a fresh context at time zero with the same buffers and bus levels (US47Audio::MakeOffline). Nothing
// is normalised: what is written is what the master would send out.
namespace S47SoundExport
{
	struct FClip { FString File; FString Where; TArray<float> Pcm; }; // 48 kHz, two channels interleaved

	/** One offline run: a shadow of Live on a fresh context; Go renders on from where it stands into Pcm. */
	struct SIGNAL47_API FRun
	{
		explicit FRun(const US47Audio& Live);
		FRun(const FRun&) = delete;
		FRun& operator=(const FRun&) = delete;
		US47Audio* Audio() const { return A.Get(); }
		void Go(double Seconds);
		TStrongObjectPtr<US47Audio> A;
		TArray<float> Pcm;
	};

	/** At startup: does the export when -S47ExportSounds=<dir> is on the command line. True when it ran. */
	SIGNAL47_API bool RunIfAsked(const US47Audio& Live);
	/** S47Happenings.cpp: the Geiger counter at three doses and the scorched ring's crackle. */
	SIGNAL47_API void HappeningClips(const US47Audio& Live, TArray<FClip>& Out);
	/** S47NumberCall.cpp (NUMBER-CALL-20261117): the number on the back of the contract, each of its six answers as heard on the handset. */
	SIGNAL47_API void NumberCallClips(const US47Audio& Live, TArray<FClip>& Out);
	/** S47ArrayWork.cpp (ARRAY-WORK-20261120): a sabotaged cabinet's short, a stalled drive's hum, the array PC's alarm. */
	SIGNAL47_API void ArrayWorkClips(const US47Audio& Live, TArray<FClip>& Out);
	/** S47ArrayMini.cpp (ARRAY-MINI-20261120): the hand sounds of the five repair jobs, each job in the order a hand makes them. */
	SIGNAL47_API void ArrayMiniClips(const US47Audio& Live, TArray<FClip>& Out);
	/** S47ArrayQuick.cpp (ARRAY-SOUND2-20261124): the turning array outdoors at 20 m, the same from the control room, a repaired dish's test turn. */
	SIGNAL47_API void ArraySoundClips(const US47Audio& Live, TArray<FClip>& Out);
	/** S47EastWingSound.cpp (EASTWING-SOUND-20261120): the east wing's rooms, tubes, fridge, clock, doors, and one walk of its route. */
	SIGNAL47_API void EastWingClips(const US47Audio& Live, TArray<FClip>& Out);
	/** S47RoomTone.cpp (ROOMTONE-20261120): each building's room tone shut in, and a walk into the sheriff's office and out at 23:00. */
	SIGNAL47_API void RoomToneClips(const US47Audio& Live, TArray<FClip>& Out);
	/** S47ArcadeWakes.cpp (ARCADE-WAKES-20261122): the diner's cabinet waking (its tune with and without a take's ticks) and its table's jingle. */
	SIGNAL47_API void ArcadeWakesClips(const US47Audio& Live, TArray<FClip>& Out);
	/** S47OrbAscent.cpp (ORB-ASCENT-20261124): a low light going straight up and its boom: orb_ascent_near, orb_ascent_far, orb_ascent_indoors. */
	SIGNAL47_API void OrbAscentClips(const US47Audio& Live, TArray<FClip>& Out);
	/** A clip's 48 kHz stereo as a 16-bit WAVE file (what the export writes; ROOMTONE-20261120 writes its own set with it). */
	SIGNAL47_API bool WriteWave(const FString& Path, const TArray<float>& Stereo);
}
