#pragma once

#include "CoreMinimal.h"
#include "S47Json.h"
#include "S47LoudSlots.h"

class FS47FreeformSession;
class US47Main;

/**
 * Etappe 4B: Datadrevet felt-ticker (rene C++-typer uten UHT-makroer).
 *
 * Kjører rolige/troverdige VotV-inspirerte feltvarsler (og ca. 20-25 % falske alarmer
 * med vanlig forklaring) gjennom felles S47NightTally/S47LoudSlots/S47NightShape-låser.
 * Reelle treff varsles først med lyd/Omen ved valgt anker og overlates deretter til
 * FS47HiveFieldManifest; falske alarmer rydder alltid med S47NightTally::End.
 */
struct SIGNAL47_API FS47FieldTickerDef
{
	FName Id;
	S47LoudSlots::ESys Sys = S47LoudSlots::ESys::Light;
	int32 MinNight = 1;
	int32 MaxNight = 30;
	double MinHour = 19.5;
	double MaxHour = 29.0;
	bool bOnce = false;
	bool bFalseAlarm = false;
	double AudioLeadS = 4.0;
	double HoldS = 140.0;
	FName Area;
	FName Kind;
	FName AnchorId;
	float Chance = 0.25f;
	FString NoticeText;
};

class SIGNAL47_API FS47FieldTicker
{
public:
	/** Full datatabell for Natt 1-7+ (inkl. ca. 25 % falske alarmer). */
	static const TArray<FS47FieldTickerDef>& Catalog();
	static const FS47FieldTickerDef* FindDef(FName Id);

	/** Topp-vakter + verdensklargjøring + ingen opptak/milepæl/blokkering. */
	static bool PreRollAllows(const US47Main* M, const FS47FreeformSession& S, int32 Night, double NightHour);

	/**
	 * Deterministisk trekk fra seed + natt + halvtimes-bøtte.
	 * Når bIgnoreLiveGates == false sjekkes også S47LoudSlots::May og S47NightShape::Permits.
	 */
	static const FS47FieldTickerDef* PickForRoll(int32 Seed, int32 Night, double NightHour, const TSet<FName>& DoneOnce, bool bIgnoreLiveGates = false);

	/** Kjør én ramme i FreeformSession::Step. */
	static void Step(US47Main* M, FS47FreeformSession& S, double Dt);
	// Called only once the real destination (including an early wake) is known.
	static void BeforeClockSkip(US47Main* M, FS47FreeformSession& S, double To);

	/** Sant mens en ticker holder på med forvarsel (AudioLeadS). */
	static bool Busy();
	static bool HasDone(FName Id);

	static S47J::FObj Save();
	static void Load(const S47J::FObj& Saved);
	static void Reset();
	static void CancelForTest();

	static bool SelfTest(TArray<FString>& Lines);
};
