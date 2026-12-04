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
 // Settled (trinn 2): the clock the player put an end to a local cause (the patch seated, the rig's battery unclipped); -1 not.
 // FELT-0212 slice D (S47FieldOutcome.h, s47.field.Outcomes): what the source came to when its night closed. Out the outcome's word
 // ("documented", "thin", "explained", "missed", "taken", "none"), Cq the one consequence it carries ("earl", "witness", "access",
 // "rake", "none"), CqState 0 not yet given, 1 waiting to land, 2 landed (3 queued with Earl on 1420), CqAt the clock it was decided.
 // Saved as "out" { "o", "c", "s", "at" } only once classified; an older save has none (classified when next its night is closed).
 struct FSource{FString Id;int32 Night=0;FString Kind,Cause,Place;double X=0,Z=0;double From=-1,Until=-1;FString Signature;TArray<FLink> Links;double Settled=-1;
  FString Out,Cq;int32 CqState=0;double CqAt=-1;};
 // FELT-0212 slice D: a week case's way out (FS47WeekCase::CloseCase) and the one world change it leaves, as a source's (Key "shed",
 // "post", "church", "field"; Outcome 1 A .. 5 E; Place the case's place in words). Saved in "sources" as "cases" (optional).
 struct FCaseOut{FString Key;int32 Night=0;int32 Outcome=0;FString Place,Cq;int32 CqState=1;double CqAt=-1;
  FString Id() const{return FString::Printf(TEXT("case.%s.%d"),*Key,Night);}};
 static constexpr int32 MaxCaseOuts=16;
 // False: one for that key and night already (or not sound).
 bool AddCaseOut(const FCaseOut& C);
 const TArray<FCaseOut>& CaseOuts() const{return Cases;}
 FCaseOut* EditCase(const FString& Id){return Cases.FindByPredicate([&Id](const FCaseOut& C){return C.Id()==Id;});}
 // The source to change its outcome on (FS47FieldOutcome only).
 FSource* Edit(const FString& Id){return FindMut(Id);}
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
 // The nearest of Night's sources within Reach of X, Z; empty if none. Never the equipment's (trinn 2: it is inside, at the rack).
 FString Near(int32 Night,double X,double Z,double Reach=NearM) const;
 // Once a What and Ref: a second link of the same is left as it was. False with no such source, an unknown What or an empty Ref.
 bool Link(const FString& Id,const FString& What,const FString& Ref,double At,bool bRealised=true);
 const TArray<FSource>& All() const{return List;}
 bool IsEmpty() const{return List.IsEmpty()&&Cases.IsEmpty();}
 void Reset(){List.Reset();Cases.Reset();Tells=FTells();bTellsBound=false;}
 // N-26 (s47.save.TellsOwed): the town's answer to the field work, still owed when saved (S47FieldOutcome's standing tells), kept over
 // Continue. Trust, Ward the last told levels (-1: none kept); Turn the trust it rose to. Saved as "tells" only while one is owed and
 // the cvar is on; an older save has none and behaves as before. bTellsBound: runtime, this session's tells state has been seeded.
 struct FTells{int32 Trust=-1,Ward=-1,Turn=0;bool bTrustOwed=false,bWardOwed=false;};
 FTells Tells;bool bTellsBound=false;
 SIGNAL47_API static bool TellsKept();
 // Null when there is nothing (the save then has no "sources").
 S47J::FObj Save() const;
 // The "sources" object, or null (an older save): an empty register.
 void Begin(const S47J::FObj& Saved);
 static bool SelfTest(TArray<FString>& Lines);

 // ---- FIELD-SOURCES-20261114 trinn 2: the extra pulse and its three causes (Tom 14 November, points 5 and 9) ----
 // An extra pulse the player is to follow (the first pulsar's, FS47FreeformSession::FirstPulseDue, or the take odd because of what is
 // out tonight, TakeAnomalous's bOutThere) is a source of its own, kind PulseKind, with one of three causes, never named by the game:
 // Equipment  a loose feed cable under the printer at the rack (inside): the ticks reach every arm at the same instant, so no bearing;
 //            they come back on the pulsar card until it is seated (Settle), then a new take is clean.
 // Transmitter a small rig out at one of the land's places (a pipe mast, a car battery, a grey box that clicks): heard as ticks on the
 //            walkie near it, louder closer; the packet's bearing points there; unclipped, the ticks stop and the next take is clean.
 // Unknown    what the ute-avvik does today: the night's lead (its landing traces, marks, lights) or, for the first pulse, the first
 //            night's line (the windmill's traces). One-off: nothing stays on the card.
 // Cause drawn from the seed and the night (DrawCause); the first pulse follows THE REPEATED INTERVAL's hidden cause (CauseFromCase),
 // so the case board's controls agree with what is out there. -S47PulseCause=equipment|transmitter|unknown forces it (ForcedCause).
 enum class ECause : uint8 { None, Equipment, Transmitter, Unknown };
 static constexpr const TCHAR* PulseKind=TEXT("extra_pulse");
 static const TCHAR* CauseName(ECause C);
 static ECause CauseOf(const FString& Name);
 // LOOP-R2-BAG-20261116: from a seeded sack a week (T, T, E, U, T, U, E shuffled), never one cause three nights running, the first
 // night's the transmitter's, no cable before night 3, the unknown by night UnknownBy (S47FieldSources.cpp, S47CauseBag).
 static constexpr int32 BagNights=7,UnknownBy=4;
 // LOOP-R4A-20261117: the unknowns in week Week's sack (1 the first): two, then three from week 2 (one transmitter fewer).
 static int32 SackUnknowns(int32 Week){return Week>=2?3:2;}
 static ECause DrawCause(int32 Seed,int32 Night);
 // THE REPEATED INTERVAL (FS47FreeformCases line 0): Feeder interference 0, Local intermittent transmitter 1, Follows the sky source 2.
 static ECause CauseFromCase(int32 Truth){return Truth==0?ECause::Equipment:Truth==1?ECause::Transmitter:ECause::Unknown;}
 static int32 CaseTruthOf(ECause C){return C==ECause::Equipment?0:C==ECause::Transmitter?1:2;}
 // The flag's value in a command line ("-S47PulseCause=transmitter"); None without it or with a word it does not know.
 static ECause ParseForced(const TCHAR* CommandLine);
 static ECause ForcedCause();
 static bool Local(ECause C){return C==ECause::Equipment||C==ECause::Transmitter;}
 // A local cause left as it is stays on the pulsar card this many nights after its own, then has gone by itself.
 static constexpr int32 StandNights=2;
 // Whether S is a local cause still standing on Night: the pulse's kind, a local cause, not settled, Night its own to StandNights on.
 static bool Stands(const FSource& S,int32 Night);
 bool SetCause(const FString& Id,ECause C);
 // HIVE-PLACES-20261201: a mark of what the source is beside its cause (saved as "sig", already optional): "hive:<act>:<slot>" for the
 // hive's leak (S47Crosstalk::LeakSignature). False with no such source.
 bool SetSignature(const FString& Id,const FString& Sig);
 bool Settle(const FString& Id,double At);
 // One bearing per source (Tom 14 November, point 8): a source with a bearing link has had its one.
 bool Pointed(const FString& Id) const;
 // Looked at out there: a photograph, an observation or a trace got at it.
 static bool Looked(const FSource& S);
 // LATE-CARD (Tom 14 November, point 3): whether S, a source of Night, is a field investigation under way: the player out at it
 // (within HoldAtM, road-local metres; Metres under 0: not known), or on the way to it: away from SARO (bAway), within HoldWayM, with
 // its bearing in hand and it not yet looked into. Not merely out somewhere with a slip in the pocket. Never the equipment's (it is
 // inside) or a settled one. Pure.
 static constexpr double HoldAtM=2*NearM,HoldWayM=1500;
 static bool HoldsFieldWork(const FSource& S,int32 Night,double Metres,bool bAway);
 static bool CauseSelfTest(TArray<FString>& Lines);

private:
 TArray<FSource> List;
 TArray<FCaseOut> Cases;
 FSource* FindMut(const FString& Id){return List.FindByPredicate([&Id](const FSource& S){return S.Id==Id;});}
};
