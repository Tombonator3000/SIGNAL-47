#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

// FIELD-SOURCES-20261114 (→ M3, M7), trinn 3: field money once for each source and kind of evidence, and what a field week costs.
// See Docs/Design/World/FreeformFieldResearch/KRITIKK_20261114.md («Trinn 3 – slik det er kodet») and Tom's decisions of 14 November
// (Docs/Active/DECISIONS.md, point 4): the week's field cap (then $35; $60 since ECON-R3-20261117, FS47FreeformSession::SideCap) stands;
// a source and a kind of evidence pay once; distance gives no bonus. Pure: no world, no session. Owned by FS47FreeformSession
// (FieldPay; EarnFieldFor pays through EarnSide, the week's cap).
//
// Ref: the field source's id (FS47FieldSources, "src.n3.1"), or, where a thing has no source, its own once-only key (a taking's
// record for the blood under the nose). Type: the kind of evidence ("photo", "witness", "sample-ground", "sample-residue",
// "sample-blood", ...). Registered once, whatever the cap left of it: a second registration of the same Ref and Type is refused
// and counted (Refused). What the week cost is measured, not charged: the frames exposed (film at the shop's price over a roll's
// 36) and the fuel the truck burned (at the pump's price), so that Tom can see what a field week costs against what it paid.
// Saved as "fieldPay": { "paid": [ { "r", "t", "k", "o", "p", "w", "at" } ], "weeks": [ { "w", "p", "o", "x", "f", "fc", "u", "uc" } ] }.
// Optional: a save without it reads as nothing paid by source, as before.
class SIGNAL47_API FS47FieldPay
{
public:
 struct FPaid{FString Ref,Type,Kind;int32 Offered=0,Paid=0,Week=0;double At=-1;};
 // TOWN-SHOPS-20261114: Used, SupplyCost: the field supplies used up that week (a jar, a cast's plaster, ...: id to units) at the price
 // of one unit in town. Saved as "su" { id: units } and "sc" on the week's row, only when there are any.
 struct FWeek{int32 Week=0,Paid=0,Offered=0,Refused=0,Frames=0;double FilmCost=0,Fuel=0,FuelCost=0,SupplyCost=0;TMap<FString,int32> Used;};
 static constexpr int32 MaxPaid=512,MaxWeeks=12,MaxRef=64,MaxType=24;
 static int32 WeekOf(int32 Day){return FMath::Max(1,(Day-1)/7+1);}
 static bool Sound(const FString& Ref,const FString& Type){return !Ref.IsEmpty()&&Ref.Len()<=MaxRef&&!Type.IsEmpty()&&Type.Len()<=MaxType;}

 bool Has(const FString& Ref,const FString& Type) const;
 // The registration of Ref and Type (what was offered and what the cap let through). False, and nothing kept, when it was
 // registered before (Refused is counted for the week) or is not sound.
 bool Note(const FString& Ref,const FString& Type,const FString& Kind,int32 Offered,int32 Paid,int32 Week,double At);
 void Refused(int32 Week);
 // Field money that came with no source (EarnSide as before): it still goes in the week's sum.
 void Plain(int32 Week,int32 Offered,int32 Paid);
 // What the week cost: frames exposed and their dollars, fuel units burned and their dollars.
 void Film(int32 Week,int32 Frames,double Dollars);
 void Fuel(int32 Week,double Units,double Dollars);
 // TOWN-SHOPS-20261114: a field supply used up (FS47FreeformWorld::UseFieldSupply): Units of it, Dollars what they cost in town.
 void Supply(int32 Week,const FString& Id,int32 Units,double Dollars);
 const FWeek* WeekRow(int32 Week) const;
 const TArray<FPaid>& All() const{return Paid;}
 int32 PaidFor(const FString& Ref) const;
 // "src.n3.1 $18 (photo $10, sample-ground $8)"; empty for a Ref nothing was registered for.
 FString SourceLine(const FString& Ref) const;
 // The week as the log has it: paid against the cap, what was refused as paid before, film and fuel, and each source's sum.
 // SidePaid (review): the week's whole field money as EarnSide counted it (the geiger jar and the tips too); -1: not known.
 FString WeekLine(int32 Week,int32 Cap,int32 SidePaid=-1) const;
 // LOOP-R2A-20261116: the first of each kind of source delivered ("landing", "carcass", "rv", "jar", "logger"), paid once in a game
 // outside the week's cap (FS47FreeformSession::PayFirstKind). Saved as "first": [ key ]; an older save has none (each still to come).
 bool HasFirst(const FString& Key) const{return Firsts.Contains(Key);}
 bool NoteFirst(const FString& Key){if(Key.IsEmpty()||Key.Len()>MaxType||Firsts.Contains(Key)||Firsts.Num()>=16)return false;Firsts.Add(Key);return true;}
 const TArray<FString>& FirstsPaid() const{return Firsts;}
 bool IsEmpty() const{return Paid.IsEmpty()&&Weeks.IsEmpty()&&Firsts.IsEmpty();}
 void Reset(){Paid.Reset();Weeks.Reset();Firsts.Reset();}
 S47J::FObj Save() const; // null when there is nothing
 void Load(const S47J::FObj& Saved);
 static bool SelfTest(TArray<FString>& Lines);

private:
 TArray<FPaid> Paid;
 TArray<FWeek> Weeks;
 TArray<FString> Firsts;
 FWeek& WeekMut(int32 Week);
};
