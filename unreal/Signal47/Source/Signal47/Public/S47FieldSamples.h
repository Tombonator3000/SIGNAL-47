#pragma once
#include "CoreMinimal.h"
#include "S47Json.h"

// FIELD-SOURCES-20261114 (→ M3, M4), trinn 3: samples as evidence (Tom, 14 November, decision 7: "bevis er mer enn bilder: prøver
// fra bakken, blod, rester og lignende, med opphav"). See Docs/Design/World/FreeformFieldResearch/KRITIKK_20261114.md («Trinn 3 – slik
// det er kodet»). Pure: no world, no session. Owned by FS47FreeformSession (Samples; the session's part is S47FreeformFieldEvidence.cpp).
//
// The kit is the station's sample case, the one the jar of ring soil for Dr. Ward came out of (FS47Happenings' "geiger jar"): six
// screw-top jars, a trowel, swabs and labels. A jar holds one sample with where, when and from what it was taken (the field source
// of trinn 1, "src.n3.1", or for the blood under the nose the record of the taking). At SARO the TEST LAB bench reads it the moment
// it is put in, and it goes on with the morning courier to Dr. Ward, whose reply comes on the telex the next morning (and pays,
// once a source and a kind of sample: FS47FieldPay). Neither ever says what it was: a reading, an opinion, never an answer, and
// never the words Freeform keeps out (S47Dossier::LintWords).
//
// Saved as "samples": { "list": [ { "jar", "k", "tr", "ref", "src"?, "place", "x", "z", "at", "night", "in"?, "read"?, "due"?, "ward"?,
// "paid"? } ] }. Optional: a save without it has no jar out.
namespace S47Samples
{
 enum class EKind : int32 { Soil=0, Plant, Hair, Fluid, Blood, Count, None=-1 };
 // What left it: plain ground (an ordinary place, a local transmitter, a stranded car), the scorched ring of a landing, a carcass,
 // marked ground of a source with no cause found, the player's own blood after being taken from the field.
 // STRIKE-FIELD-20261116: Strike, where lightning came down on Tafoya Flat (S47StrikeField.h): the fused sand of a fulgurite, the
 // scorched brush round it.
 enum class ETrace : int32 { Ordinary=0, Ring, Carcass, Marked, Taken, Strike, Count };
 inline constexpr int32 Jars=6;
 inline constexpr double ReachM=40;         // how near the source's place a sample is from its ground (road-local metres)
 inline constexpr double FreshFor=36*3600.; // how long after a source began its ground still holds what it left
 inline constexpr double BloodFor=8*3600.;  // how long after the taking the blood is still under the nose
 // N-88 (s47.body.HairOut, on): after a taking the hair that was cut where the head lay can be taken from the player (kind Hair, trace
 // Taken, for HairFor after the taking). At the bench it reads cut when the night is free for a study (N-74's one-per-night gate:
 // S47UfoTropes::StudyTaken), else shed; Dr. Ward answers the cut one with a question. 0: the taking gives blood only, as before.
 inline constexpr double HairFor=60*3600.;  // how long after the taking the hair can still be taken
 SIGNAL47_API bool HairOn();
 inline bool HairFresh(double Since){return Since>=0&&Since<=HairFor;}
 inline bool HairIsCut(bool bOn,bool bStudyTaken){return bOn&&!bStudyTaken;} // pure: the bench reads it cut only with the switch on and the night free
 // Pure: the wake line is due on waking night WakeNight (+1 or +2 after the taking), once per taking (ShownFor), after a real sleep.
 inline bool HairWakeDue(bool bOn,int32 TakenNight,int32 WakeNight,int32 ShownFor,double SleptSecs){return bOn&&TakenNight>0&&(WakeNight-TakenNight==1||WakeNight-TakenNight==2)&&ShownFor!=TakenNight&&SleptSecs>=2*3600.;}
 SIGNAL47_API FString HairWakeLine();
 SIGNAL47_API TArray<EKind> KindsAtWith(ETrace Trace,bool bHair); // KindsAt with the hair switch given
 SIGNAL47_API const TCHAR* KindId(EKind Kind);
 SIGNAL47_API EKind KindOfId(const FString& Id);
 SIGNAL47_API const TCHAR* TraceId(ETrace Trace);
 SIGNAL47_API ETrace TraceOfId(const FString& Id);
 // The kind of evidence it pays as, once a source (FS47FieldPay's Type): soil and plants "sample-ground", hair and fluids
 // "sample-residue", blood "sample-blood".
 SIGNAL47_API const TCHAR* PayType(EKind Kind);
 // A field source's kind (director.json's happening id) and cause (trinn 2: "equipment", "transmitter", "unknown"; empty in trinn 1)
 // as the ground it leaves; what can be taken there, in the order the kit takes it.
 SIGNAL47_API ETrace TraceFor(const FString& SourceKind,const FString& Cause);
 SIGNAL47_API TArray<EKind> KindsAt(ETrace Trace);
 // The label on the jar ("soil from inside the ring") and the notebook's line for it.
 SIGNAL47_API FString Label(EKind Kind,ETrace Trace);
 SIGNAL47_API FString JarLine(int32 Jar,EKind Kind,ETrace Trace,const FString& Place,double At);
 // The jar's number as written (stepped past any that reads 47, as the cassettes are counted).
 SIGNAL47_API int32 NextJar(int32 After);
 // What the TEST LAB bench makes of it, and Dr. Ward's reply (Variant: which of the wordings; Paid: what it pays, -1 paid before
 // for that place and kind, -2 the week's allowance used up).
 SIGNAL47_API FString BenchText(int32 Jar,EKind Kind,ETrace Trace,int32 Variant);
 SIGNAL47_API FString WardText(int32 Jar,EKind Kind,ETrace Trace,int32 Variant,int32 Paid);
 // When her reply is due: the first 08:00 at least six hours after the jar was read (the morning courier).
 SIGNAL47_API double WardDue(double ReadAt);
 // The kit's own words (taking, full, nothing here; the bench's toast).
 SIGNAL47_API FString TookToast(int32 Jar,EKind Kind,ETrace Trace);
 SIGNAL47_API FString FullToast();
 // TOWN-SHOPS-20261114: no empty jar left in the case (a jar taken goes on to Dr. Ward); Caliche Feed & Seed sells a carton of six.
 SIGNAL47_API FString NoJarToast();
 // TOWN-SHOPS-20261114: what can go in a sample bag instead of a jar (plants, hair, fluid), so a bag saves a jar; the line when it does;
 // and the thought when a wet sample (fluid, blood) is taken without work gloves (it is still taken).
 SIGNAL47_API bool Baggable(EKind Kind);
 SIGNAL47_API FString BagNote();
 SIGNAL47_API FString BareHandsNote();
 SIGNAL47_API FString NothingToast();
 SIGNAL47_API FString AllTakenToast();
 SIGNAL47_API FString NoneToReadToast();
 SIGNAL47_API FString BenchToast(int32 Jar);
 SIGNAL47_API FString AtBenchToast(); // the key at SARO: the jars go in the holder at the TEST LAB bench
 // The bench's short printout (the first sentence of BenchText's reading), for the bench's own line.
 SIGNAL47_API FString BenchShort(EKind Kind,ETrace Trace,int32 Variant);
 SIGNAL47_API FString KeyHelp();
 SIGNAL47_API TArray<FString> Words(); // every word the samples can show (S47Dossier::LintWords checks them)
 inline constexpr int32 WardPay=8;
}

class SIGNAL47_API FS47FieldSamples
{
public:
 // Ref: the source id, or (blood) the taking's record; SourceId: the field source (empty for blood away from any).
 // bIn: brought in to SARO; ReadAt: read at the bench (-1 not yet); WardDue, WardAt: her reply due and printed; Paid: what it paid.
 struct FSample
 {
  int32 Jar=0;S47Samples::EKind Kind=S47Samples::EKind::None;S47Samples::ETrace Trace=S47Samples::ETrace::Ordinary;
  FString Ref,SourceId,Place;double X=0,Z=0,At=-1;int32 Night=0;
  bool bIn=false;double ReadAt=-1,WardDue=-1,WardAt=-1;int32 Paid=-1;
  bool bCut=false; // N-88: a hair jar the bench read as cut (saved "cut")
 };
 static constexpr int32 MaxSamples=96;
 int32 Carried() const;                 // taken and not yet brought in
 int32 Free() const{return FMath::Max(0,S47Samples::Jars-Carried());}
 bool Has(const FString& Ref,S47Samples::EKind Kind) const;
 // Taken: the jar's number; 0 when no jar is free, it is had already, or what is given is not sound.
 int32 Take(S47Samples::EKind Kind,S47Samples::ETrace Trace,const FString& Ref,const FString& SourceId,const FString& Place,double X,double Z,double At,int32 Night);
 // GEIGER-USE-20261114: the dust off the sleeve the counter read over background after coming to (S47GeigerSurvey.h), a swab in a
 // jar: kind Fluid, trace Taken (the one kind the kit's KindsAt does not take of itself). Ref: the counter's record of the sleeve.
 int32 TakeSleeve(const FString& Ref,const FString& SourceId,const FString& Place,double X,double Z,double At,int32 Night);
 int32 BringIn();                       // every carried jar is at SARO now; how many
 FSample* NextToRead();                 // the first jar at SARO not yet read
 TArray<int32> WardDueBy(double Clock) const; // jars whose reply is due and not printed
 FSample* Find(int32 Jar);
 const FSample* Find(int32 Jar) const;
 const TArray<FSample>& All() const{return List;}
 TArray<const FSample*> OfSource(const FString& SourceId) const;
 bool IsEmpty() const{return List.IsEmpty();}
 void Reset(){List.Reset();}
 S47J::FObj Save() const; // null when there is none
 void Load(const S47J::FObj& Saved);
 static bool SelfTest(TArray<FString>& Lines);
private:
 TArray<FSample> List;
};
