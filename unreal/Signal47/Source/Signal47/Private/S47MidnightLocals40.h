#pragma once

#include "CoreMinimal.h"

class AS47Web;
class USceneComponent;
class UPoseableMeshComponent;
class UStaticMeshComponent;
class UTexture2D;
class FJsonObject;

// LOCALS40 (round 3 S7, s47.caliche.Locals40, Tom 8 Dec: "førti lokale, nye navn, fylkesfoto tatt i spillet: ja").
// Forty county accounts instead of eight. Accounts 0-7 are the eight of D319 (the counter's own table, unchanged); 8-39 are new
// locals, each wearing one of the eight existing Tripo bodies with a fixed recipe of parts: a build (the body's width and height),
// a clothes tint (TextureTint on the baked material, within 12 per cent), headwear made in code from the engine's basic shapes (a
// feed cap, a cowboy hat, a hairnet), glasses, and something in the hand (the office cup, the shop bottle, the walkie, papers).
// No two accounts share body, headwear and hand. The county photo is taken in the game of that very figure (a scene capture of
// the base colour in a studio far below the map, turned into a black-and-white print) and cached for the session; the painted
// portrait is the fallback when no capture can be made.
// A copy's clothes tell (bSwappedClothes) is no longer a whole other body: it wears the real recipe with one part wrong, coarse
// early (the wrong hat, glasses missing or added), fine later (the tint, the cup in the other hand, the build a notch off).
// A local the clerk turned away on a signed night remembers it the next time they come in; a copy wearing that face does not.
// 0 = D319's eight locals exactly (the routes written before it hold it at 0).
namespace S47MidnightLocals40
{
	bool On();
	// s47.caliche.Locals40Photos: 1 every account's photo is taken in the game; 0 the eight keep their painted portraits.
	bool PhotosOn();
	constexpr int32 OldCount = 8, Count = 40;
	// Accounts the roster and the county index use: 40 with the switch on, 8 with it off.
	int32 Active();

	enum class EBuild : uint8 { Average, Lean, Stout, Broad };
	enum class ETint : uint8 { None, Warm, Cool };
	enum class EHat : uint8 { None, Cap, Cowboy, Hairnet };
	enum class EHand : uint8 { None, Cup, Bottle, Walkie, Papers };
	// The one part a copy gets wrong.
	enum class EWrong : uint8 { None, Hat, Glasses, Tint, HandSide, Build };
	constexpr int32 WrongKinds = 6;
	const TCHAR* WrongName(EWrong Wrong);

	struct FRecipe
	{
		uint8 Body = 0;
		EBuild Build = EBuild::Average;
		ETint Tint = ETint::None;
		EHat Hat = EHat::None;
		uint8 HatShade = 0;
		bool bGlasses = false;
		EHand Hand = EHand::None;
		bool bLeftHand = false;
		bool operator==(const FRecipe& O) const
		{
			return Body == O.Body && Build == O.Build && Tint == O.Tint && Hat == O.Hat && HatShade == O.HatShade && bGlasses == O.bGlasses
				&& Hand == O.Hand && bLeftHand == O.bLeftHand;
		}
		bool Plain() const { return Build == EBuild::Average && Tint == ETint::None && Hat == EHat::None && !bGlasses && Hand == EHand::None; }
	};

	// A new local's county record (accounts 8-39). Null for 0-7: those live in the counter's own table.
	struct FPerson
	{
		const TCHAR* Name;
		const TCHAR* Birth;
		const TCHAR* Account;
		const TCHAR* Tag;
		const TCHAR* Dispatch;
		const TCHAR* Docket;
		const TCHAR* Arrival;
		const TCHAR* FaceReply;
		const TCHAR* ClothesReply;
		bool bSignsLeft;
		int32 TermYear, TermMonth, TermDay;
		FRecipe Look;
	};
	const FPerson* Person(int32 Account);
	FRecipe Recipe(int32 Account);

	// What the figure at the till wears, as one int (the counter's ObservedAppearance): 0-39 an account as filed;
	// Count + Account * WrongKinds + Wrong: that account with one part wrong. Every code maps back to one of the eight bodies.
	int32 LookCode(int32 Account, EWrong Wrong);
	int32 LookAccount(int32 Code);
	EWrong LookWrong(int32 Code);
	FRecipe Shown(int32 Code);
	// The rig (0-7) for a look code; 0-7 map to themselves, so the station's own uses of the role are unchanged.
	int32 Body(int32 Code);
	// The part a copy gets wrong on Night: coarse to night 3, fine from night 4; never a part the recipe cannot show.
	EWrong WrongFor(const FRecipe& Look, int32 Night, uint32 Roll);
	FRecipe Apply(const FRecipe& From, EWrong Wrong);

	// The county file's lines, written from the parts. OwnBase: the eight's own wording (the counter's table); null for 8-39.
	FString ClothesText(int32 Code, const TCHAR* OwnBase);
	FString FaceText(int32 Code, const TCHAR* OwnBase);
	// Filed text kept for the life of the game (the counter's FAccount points at it): accounts 8-39 only.
	const TCHAR* FiledClothes(int32 Account);
	const TCHAR* FiledFace(int32 Account);

	// Turned-away memory: account numbers of locals the clerk wrongly turned away on a signed night, this contract.
	TArray<FString>& Remembered();
	TArray<FString> ReadCardFile(const FString& Path);
	void WriteCard(const TSharedPtr<FJsonObject>& Card);
	void SignNight(const TArray<FString>& TurnedAwayTonight);
	const TCHAR* RememberLine();

	// ---------- engine ----------
	// Puts the recipe for Code on a figure just made by the station (before its first pose); Stature is the figure's own.
	// With the switch off, or a plain recipe, nothing is added. Also queues the account's county photo (card creation).
	void Dress(AS47Web* W, USceneComponent* Root, UPoseableMeshComponent* Rig, UStaticMeshComponent* Static, int32 Code, double& Stature);
	// The county photo taken in the game, or null (the painted portrait is used): switch off, capture unavailable, or not yet taken.
	UTexture2D* CountyPhoto(int32 Account);
	bool HasTakenPhoto(int32 Account);

#if !UE_BUILD_SHIPPING
	// The locals40 route: looks dressed tonight (in order), photos taken and refused (no capture) since the last reset.
	struct FRouteStats { TArray<int32> Dressed; int32 Photos = 0, PhotoFails = 0, Parts = 0; };
	FRouteStats& RouteStats();
#endif

	// Test hold: -1 follows the cvar, 0/1 hold it.
	struct FTestHold
	{
		explicit FTestHold(int32 Value);
		~FTestHold();
		int32 Previous;
	};
	void SelfTest(TFunctionRef<void(bool, const FString&)> Check);
}
