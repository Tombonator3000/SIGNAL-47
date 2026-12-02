#pragma once
#include "CoreMinimal.h"

class US47Main;
class FS47FreeformSession;

// FELT-0212 (Tom, 2 December: «mye skjer, men merkes ikke»), slice C: ordinary explanations pay. See ~/scratch-bm/felt-20261202/six-map.md
// (C). About one lead night in four from night 3 (OrdinaryTonight: its own seeded draw, the cause sack untouched; never a big night, a
// spine night, a week case's night or the drive-out's night) the night's lead (FS47Happenings::DrawLead) is something ordinary instead:
//   Radiosonde  a weather balloon's instrument box and its burst rubber, its red beacon blinking (the balloon's own model where it is in)
//   Flare       a rancher's spent road flare, still smoking in a scorched patch
//   Trailer     a rancher's stock trailer left at a gate (the farm's own trailer model), its brand plate on the tail gate
// The real lead is let go that night (its happening draws its own place when it starts, as for a lead with no place), and the ordinary
// thing is the night's field source (kind "ordinary", its look in the source's signature "ord:<kind>"). Between CallFrom and CallTo
// its owner's words come over the CB in the truck (or SARO's phone, at SARO): a pencilled circle on the map (FS47Places::CallCircle),
// the ANYWHERE way. Picking it up or reading its plate (E), or a photograph of it registered for its source: EXPLAINED. Safe small pay
// (EarnFieldFor, Type "explained"), one standing mark, the bearing resolved, an OPS receipt ("EXPLAINED / radiosonde, weather service"),
// the notebook's line ("Only a balloon. This time."). The night then closes as Explained (S47FieldOutcome): its owner's gate opens.
// The doubt: on a later lead night (LikeTonight, once after each ordinary accounted for) the same look lies at that night's real lead
// place (kind "ordinary_like"): it will not come away, has no label and is warm. A record, a thought, a low rumble; nothing explained.
// (The Hive's own IHide intent is another slice's file; this is the seeded "looks like last time".)
//   s47.field.Ordinary  1 the above; 0 the leads exactly as before. Read live (a night already drawn keeps its draw).
namespace S47Ordinary
{
 enum class EKind : uint8 { None, Radiosonde, Flare, Trailer };
 inline constexpr int32 FromNight=3,Pay=6,Marks=1;
 inline constexpr float Share=.25f,LikeShare=.5f;
 inline constexpr double CallFrom=21.5,CallTo=23.5,CallLast=26.,CallSpread=30.,LiveS=150*60.;
 inline constexpr double DrawFarM=650.,UseRange=3.5,ShowFrom=20.,ShowUntilNext=14.; // hours of the night (FS47Happenings::NightHour)
 inline constexpr const TCHAR* SourceKind=TEXT("ordinary");
 inline constexpr const TCHAR* LikeKind=TEXT("ordinary_like");
 SIGNAL47_API bool On();
 // ---- pure ----
 SIGNAL47_API EKind OrdinaryTonight(int32 Seed,int32 Night);
 // The doubt: Night is a lead night after an ordinary one accounted for on LastNight (0 none), not too soon, not too late, half the time.
 SIGNAL47_API bool LikeTonight(int32 Seed,int32 Night,int32 LastNight);
 SIGNAL47_API double CallHour(int32 Seed,int32 Night);
 // Shown on its night from ShowFrom and the next morning until ShowUntilNext (NightOf, NightHour).
 SIGNAL47_API bool Shows(int32 SourceNight,int32 Night,double NightHour);
 SIGNAL47_API const TCHAR* KindName(EKind K);
 SIGNAL47_API EKind KindOf(const FString& Name);
 SIGNAL47_API FString Signature(EKind K,bool bLike);
 SIGNAL47_API EKind FromSignature(const FString& Sig);
 // The words.
 SIGNAL47_API FString CbLine(EKind K,const FString& Place);
 SIGNAL47_API FString PhoneLine(EKind K,const FString& Place);
 SIGNAL47_API FString Receipt(EKind K);
 SIGNAL47_API FString NoteLine(EKind K);
 SIGNAL47_API FString Label(EKind K);
 SIGNAL47_API FString Examine(EKind K);
 SIGNAL47_API FString LikeLabel(EKind K);
 SIGNAL47_API FString LikeExamine(EKind K);
 SIGNAL47_API FString LikeThought(EKind K);
 SIGNAL47_API FString LikeRecord(EKind K,const FString& Place);
 SIGNAL47_API TArray<FString> Words();
 // ---- the session ----
 // FS47Happenings::DrawLead, once its lead is drawn: true when tonight's lead is an ordinary one (DrawLead then lets the lead go).
 // bHeld: the night is the big night's or a spine beat's (never ordinary, never dressed).
 SIGNAL47_API bool OnLead(US47Main* M,int32 Night,const FString& Kind,const FString& Place,bool bHeld);
 // The same on a session (X, Z the place's, road-local). NightHeld: the big night's, a spine beat's, a week case's or the drive-out's
 // night: never ordinary, never dressed as one.
 SIGNAL47_API bool Claim(FS47FreeformSession& F,int32 Night,const FString& Kind,const FString& Place,double X,double Z,bool bHeld);
 SIGNAL47_API bool NightHeld(const FS47FreeformSession& F,int32 Night);
 SIGNAL47_API void Step(US47Main* M,double Dt);
 SIGNAL47_API bool SelfTest(TArray<FString>& Lines);
}
