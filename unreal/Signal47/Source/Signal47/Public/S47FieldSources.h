#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

// FIELD-SOURCES-20261114 (→ M1, M3, M7), trinn 1: the field's sources, one identity for one happening and all that follows from it.
// See Docs/Design/World/FreeformFieldResearch/KRITIKK_20261114.md («Teknisk vei», «Trinn 1 – slik det er kodet») and Tom's decisions
// of 14 November in Docs/Active/DECISIONS.md. Pure: no world, no session, no Slate. Owned by FS47FreeformSession (FieldSources), beside
// the dossier.
//
// Trinn 1 changes no behaviour: nothing reads the register to decide anything. A source is written when the night's lead is drawn
// (FS47Happenings::DrawLead, the one thing out on the land the station's work can lead to), and found again for what the game already
// knows is about it: the take odd because of what is out tonight, the bearing that points there, a photograph claim, an observation
// or a witness statement got at its place the same night. Those carry its id (SourceId) and the source a link back.
//
// Id: "src.n<night>.<k>", k from 1 in the order the night's sources were made; the lead is made first (at 08:00, when the night's
// plan is drawn), so it is "src.n<night>.1" for the same seed and night in any Continue. One source a night per kind (Ensure finds it).
// Saved as "sources": { "list": [ { "id", "night", "kind", "place", "x", "z", "from", "until", "cause"?, "sig"?,
//   "links": [ { "w", "r", "at", "ok"? } ] } ] }. Optional: a save without it reads as an empty register, as before.
class FS47FieldSources
{
public:
 // What follows from a source: What one of LinkKinds ("signal", "light", "witness", "trace", "body", "bearing", "photo",
 // "observation"), Ref the thing's own id (a job, a claim, an observation, a statement, a bearing's target), At the clock (s),
 // bRealised: it happened (trinn 1 links only what happened).
 struct FLink{FString What,Ref;double At=-1;bool bRealised=false;};
 // Kind: the happening's id (director.json); Cause: empty in trinn 1 (trinn 2: equipment, local transmitter, unknown); Place: the
 // event place's id (S47EventPlaces) or the title it came under; X, Z road-local metres; From, Until clock seconds (-1 not known).
 struct FSource{FString Id;int32 Night=0;FString Kind,Cause,Place;double X=0,Z=0;double From=-1,Until=-1;FString Signature;TArray<FLink> Links;};
 static constexpr int32 MaxSources=64,MaxLinks=24,MaxIdLen=40;
 // How near a place a photograph, an observation or a statement must be got to be about a source there (road-local metres).
 static constexpr double NearM=250;

 static FString IdFor(int32 Night,int32 K){return FString::Printf(TEXT("src.n%d.%d"),Night,K);}
 static bool LinkKind(const FString& What);
 // The source of Kind on Night: found if there is one (nothing about it changes), otherwise made with the next k. Empty when Night
 // is not a night or Kind is empty. bOutNew: whether it was made now.
 FString Ensure(int32 Night,const FString& Kind,const FString& Place,double X,double Z,double From=-1,double Until=-1,bool* bOutNew=nullptr);
 const FSource* Find(const FString& Id) const;
 const FSource* FindFor(int32 Night,const FString& Kind) const;
 // The nearest of Night's sources within Reach of X, Z; empty if none.
 FString Near(int32 Night,double X,double Z,double Reach=NearM) const;
 // Once a What and Ref: a second link of the same is left as it was. False with no such source, an unknown What or an empty Ref.
 bool Link(const FString& Id,const FString& What,const FString& Ref,double At,bool bRealised=true);
 const TArray<FSource>& All() const{return List;}
 bool IsEmpty() const{return List.IsEmpty();}
 void Reset(){List.Reset();}
 // Null when there is nothing (the save then has no "sources").
 S47J::FObj Save() const;
 // The "sources" object, or null (an older save): an empty register.
 void Begin(const S47J::FObj& Saved);
 static bool SelfTest(TArray<FString>& Lines);

private:
 TArray<FSource> List;
 FSource* FindMut(const FString& Id){return List.FindByPredicate([&Id](const FSource& S){return S.Id==Id;});}
};
