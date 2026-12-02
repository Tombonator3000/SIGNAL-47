#include "S47Witness.h"
#include "S47FieldOutcome.h"
#include "HAL/IConsoleManager.h"
#include "S47PhotoOwn.h"
#include "S47Album.h"
#include "S47Freeform.h"
#include "S47Main.h"
#include "S47Places.h"
#include "S47RadioTips.h"
#include "S47UI.h"
#include "S47PointOut.h"

bool FS47Witness::Add(const FRec& In)
{
	if (In.Id.IsEmpty() || In.Text.IsEmpty() || !FS47Places::Def(In.PlaceId) || !FMath::IsFinite(In.Clock) || Find(In.Id)) return false;
	if (Kept.Num() >= MaxKept)
	{
		const int32 Old = Kept.IndexOfByPredicate([](const FRec& R) { return R.bPaid; });
		if (Old == INDEX_NONE) return false;
		Kept.RemoveAt(Old);
	}
	FRec R = In;
	R.Id = R.Id.Left(32); R.Who = R.Who.Left(48); R.SourceId = R.SourceId.Left(40); R.PlaceId = R.PlaceId.Left(64); R.Text = R.Text.Left(MaxText); R.Revised = R.Revised.Left(MaxText);
	Kept.Add(R);
	return true;
}

bool FS47Witness::IsOfPlace(const FRec& R, double EyeX, double EyeZ, double ForwardX, double ForwardZ, double ShotClock)
{
	const FS47Places::FDef* Def = FS47Places::Def(R.PlaceId);
	if (!Def || !FMath::IsFinite(EyeX) || !FMath::IsFinite(EyeZ) || !FMath::IsFinite(ShotClock)) return false;
	if (ShotClock < R.Clock || ShotClock - R.Clock > Window) return false;
	const double Dx = Def->X - EyeX, Dz = Def->Z - EyeZ, Dist = FMath::Sqrt(Dx * Dx + Dz * Dz);
	if (Dist > Reach) return false;
	if (Dist <= CloseUp) return true;
	const double Len = FMath::Sqrt(ForwardX * ForwardX + ForwardZ * ForwardZ);
	if (!FMath::IsFinite(Len) || Len < 0.05) return false;
	return (Dx * ForwardX + Dz * ForwardZ) / (Dist * Len) >= FMath::Cos(FMath::DegreesToRadians(FacingDegrees));
}

int32 FS47Witness::Match(double EyeX, double EyeZ, double ForwardX, double ForwardZ, double ShotClock) const
{
	for (int32 I = 0; I < Kept.Num(); ++I)
		if (!Kept[I].bPaid && IsOfPlace(Kept[I], EyeX, EyeZ, ForwardX, ForwardZ, ShotClock)) return I;
	return -1;
}

bool FS47Witness::Revise(const FString& Id, const FString& Text)
{
	FRec* R = Kept.FindByPredicate([&Id](const FRec& X) { return X.Id == Id; });
	if (!R || Text.IsEmpty() || !R->Revised.IsEmpty()) return false;
	R->Revised = Text.Left(MaxText);
	return true;
}

const FS47Witness::FRec* FS47Witness::About(const FString& PlaceId, const FString& SourceId) const
{
	// review S3: the source's own statement first, then the place's, newest first, never one already revised (a later thin night makes a
	// new change, it does not repeat the last)
	if (!SourceId.IsEmpty()) for (int32 I = Kept.Num() - 1; I >= 0; --I) if (Kept[I].SourceId == SourceId && Kept[I].Revised.IsEmpty()) return &Kept[I];
	if (!PlaceId.IsEmpty()) for (int32 I = Kept.Num() - 1; I >= 0; --I) if (Kept[I].PlaceId == PlaceId && Kept[I].Revised.IsEmpty()) return &Kept[I];
	return nullptr;
}

bool FS47Witness::MarkPaid(int32 Index)
{
	if (!Kept.IsValidIndex(Index) || Kept[Index].bPaid) return false;
	Kept[Index].bPaid = true;
	return true;
}

S47J::FObj FS47Witness::Save() const
{
	auto O = S47J::New();
	if (Kept.IsEmpty()) return O;
	TArray<TSharedPtr<FJsonValue>> List;
	for (const FRec& R : Kept)
	{
		auto X = S47J::New();
		S47J::Set(X, TEXT("id"), R.Id); S47J::Set(X, TEXT("who"), R.Who); S47J::Set(X, TEXT("place"), R.PlaceId);
		S47J::Set(X, TEXT("text"), R.Text); S47J::Set(X, TEXT("clock"), R.Clock);
		if (R.bPaid) S47J::Set(X, TEXT("paid"), 1);
		if (!R.SourceId.IsEmpty()) S47J::Set(X, TEXT("src"), R.SourceId); // FIELD-SOURCES-20261114 trinn 1 (optional)
		if (!R.Revised.IsEmpty()) S47J::Set(X, TEXT("rev"), R.Revised); // FELT-0212 slice D (optional)
		List.Add(MakeShared<FJsonValueObject>(X));
	}
	O->SetArrayField(TEXT("list"), List);
	return O;
}

void FS47Witness::Load(const S47J::FObj& Saved)
{
	// An older save has none: nothing kept, nothing broken.
	Kept.Reset();
	for (const auto& V : S47J::Arr(Saved, TEXT("list")))
	{
		if (!V || V->Type != EJson::Object) continue;
		const auto O = V->AsObject();
		FRec R;
		R.Id = S47J::Str(O, TEXT("id")); R.Who = S47J::Str(O, TEXT("who")); R.PlaceId = S47J::Str(O, TEXT("place"));
		R.Text = S47J::Str(O, TEXT("text")); R.Clock = S47J::Num(O, TEXT("clock")); R.bPaid = S47J::Int(O, TEXT("paid")) != 0;
		R.SourceId = S47J::Str(O, TEXT("src")); // absent: none
		R.Revised = S47J::Str(O, TEXT("rev")); // FELT-0212 slice D, absent: as first said
		const bool bPaid = R.bPaid;
		if (Add(R) && bPaid) Kept.Last().bPaid = true;
	}
}

FString FS47Witness::NoteText(const FRec& R)
{
	// FELT-0212 slice D: a revised statement is shown as the speaker changed it, the first words kept
	const FString Rev = R.Revised.IsEmpty() || !S47FieldOutcome::On() ? FString() : FString::Printf(TEXT(" Later: \"%s\""), *R.Revised); // (s47.field.Outcomes 0: as before)
	return FString::Printf(TEXT("%s says: \"%s\"%s%s"), *R.Who, *R.Text, *Rev, R.bPaid ? TEXT(" [x] Matches your photograph.") : TEXT(" [ ] Not confirmed."));
}

int32 FS47Witness::PayPhoto(US47Main* Main, const FS47AlbumShot& Shot)
{
	if (!Main || !Main->Freeform || !Main->Freeform->Tips || !Shot.Pose.IsSet() || !Shot.Pose->Valid()) return -1;
	FS47Witness& W = Main->Freeform->Tips->Witness();
	const FVector& Eye = Shot.Pose->Eye;
	const FVector& Fwd = Shot.Pose->Forward;
	const int32 Index = W.Match(Eye.X, Eye.Z, Fwd.X, Fwd.Z, Shot.Clock);
	if (Index < 0 || !W.MarkPaid(Index)) return -1;
	const FRec R = W.Records()[Index];
	FS47FreeformSession::EFieldPay Why = FS47FreeformSession::EFieldPay::Paid;
	const int32 Paid = Main->Freeform->EarnFieldFor(Bonus, TEXT("witness corroboration"), R.SourceId, TEXT("witness"), &Why); // FIELD-SOURCES-20261114 trinn 3: once a source (no source: as before)
	const bool bBefore = Why == FS47FreeformSession::EFieldPay::Before;
	const FS47Places::FDef* Def = FS47Places::Def(R.PlaceId);
	Main->Freeform->RecordEvidence(TEXT("witness-corroboration.") + R.Id,
		FString::Printf(TEXT("OPS CORROBORATION NOTE\nStatement: %s, %s\nPlace: %s\nPhotograph: %s\nThe statement and your own photograph are of the same place. Field allowance: $%d%s.\nPaid once per statement."),
			*R.Who, *FS47Places::SlipClock(R.Clock), Def ? Def->Title : TEXT("the place named"), *Shot.Id, Paid, bBefore ? *(FString(TEXT(". ")) + FS47FreeformSession::PaidBeforeLine(TEXT("statement")).LeftChop(1)) : Paid < Bonus ? TEXT(" (this week's field allowance is used up)") : TEXT("")));
	// LOOP-LEDGER-20261120: on the registration's one pay slip when there is one (its pay is a line there already, by EarnSide)
	const bool bOnSlip = Main->Freeform->SlipNote(Paid > 0 ? FString() : FString::Printf(TEXT("%s's statement backed up, no further pay"), *R.Who));
	if (Main->UI && !bOnSlip) Main->UI->Toast(Paid > 0 ? FString::Printf(TEXT("Your photograph backs up what %s told you: $%d field allowance."), *R.Who, Paid)
		: bBefore ? FString(TEXT("Your photograph backs up a statement. ")) + FS47FreeformSession::PaidBeforeLine(TEXT("statement"))
		: FString(TEXT("Your photograph backs up a statement. "))+(S47PhotoOwn::PayText()?FS47FreeformSession::CapUsedLine()+TEXT(" No payment."):FString(TEXT("This week's field allowance is used up: no payment."))), 5);
	UE_LOG(LogTemp, Display, TEXT("S47: witness %s corroborated by %s, $%d (N1110)"), *R.Id, *Shot.Id, Paid);
	// PLAN-CHECK-5 / P3 (s47.case.PointOut): a call on 1420 the registered photograph backs up waits for Earl's next turn
	if (S47PointOut::On() && S47PointOut::OnAir(R.Who)) Main->Freeform->Tips->Confirm(R.Id);
	return Paid;
}

bool FS47Witness::SelfTest(TArray<FString>& Lines)
{
	bool bOk = true;
	const auto Check = [&](bool bCond, const TCHAR* What) { if (!bCond) { bOk = false; Lines.Add(FString(TEXT("FAIL witness: ")) + What); } };
	const FS47Places::FDef* Wind = FS47Places::Def(TEXT("windmill"));
	if (!Wind) { Lines.Add(TEXT("FAIL witness: no windmill place")); return false; }
	FS47Witness W;
	FRec A; A.Id = TEXT("cb01"); A.Who = TEXT("a driver on the CB"); A.PlaceId = TEXT("windmill"); A.Text = TEXT("Saw a light by the windmill."); A.Clock = 20 * 3600.0;
	Check(W.Add(A) && !W.Add(A), TEXT("a statement is kept once"));
	FRec Bad = A; Bad.Id = TEXT("x"); Bad.PlaceId = TEXT("nowhere");
	Check(!W.Add(Bad), TEXT("a statement with no place on the map is not kept"));
	const double X = Wind->X, Z = Wind->Z, Soon = 23 * 3600.0;
	Check(W.Match(X, Z + 100, 0, -1, Soon) == 0, TEXT("a photograph facing the place, the same night, corroborates"));
	Check(W.Match(X, Z + 100, 0, 1, Soon) == -1, TEXT("facing away does not"));
	Check(W.Match(X, Z + 20, 0, 1, Soon) == 0, TEXT("a close-up needs no facing"));
	Check(W.Match(X, Z + 400, 0, -1, Soon) == -1, TEXT("too far does not"));
	Check(W.Match(X, Z + 100, 0, -1, 19 * 3600.0) == -1, TEXT("a photograph from before the statement does not"));
	Check(W.Match(X, Z + 100, 0, -1, A.Clock + 30 * 3600.0) == 0 && W.Match(X, Z + 100, 0, -1, A.Clock + 40 * 3600.0) == -1, TEXT("the next night counts, three nights on does not"));
	Check(W.MarkPaid(0) && !W.MarkPaid(0) && W.Match(X, Z + 100, 0, -1, Soon) == -1, TEXT("the bonus is paid once"));
	FS47Witness Back; Back.Load(S47J::Read(S47J::Write(W.Save())));
	Check(Back.Records().Num() == 1 && Back.Records()[0].bPaid && Back.Records()[0].Text == A.Text && S47J::Write(Back.Save()) == S47J::Write(W.Save()), TEXT("statements and their payment survive Continue"));
	FS47Witness Old; Old.Load(S47J::New());
	Check(Old.Records().IsEmpty() && W.Save()->Values.Num() > 0 && FS47Witness().Save()->Values.Num() == 0, TEXT("an older save has none and an empty set saves nothing"));
	const FString Note = NoteText(Back.Records()[0]);
	Check(Note.Contains(TEXT("driver")) && Note.Contains(TEXT("[x] Matches your photograph")) && !NoteText(FRec()).Contains(TEXT("[x]")) && Bonus == 8 && !Note.Contains(TEXT("taken")), TEXT("the notebook line says who and whether it matched, without explaining"));
	{
		// FELT-0212 slice D: a revision once, kept over a Continue, said in the notebook; an older record has none
		FS47Witness Rv; FRec B = A; B.SourceId = TEXT("src.n3.1"); Rv.Add(B);
		const bool bRev = Rv.Revise(B.Id, TEXT("It was lower than I said.")) && !Rv.Revise(B.Id, TEXT("again")) && !Rv.Revise(TEXT("none"), TEXT("x"));
		FS47Witness RvBack; RvBack.Load(S47J::Read(S47J::Write(Rv.Save())));
		IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("s47.field.Outcomes"));
		const int32 Was = Cv ? Cv->GetInt() : 1;
		if (Cv) Cv->Set(0, ECVF_SetByCode);
		const bool bOffPlain = !NoteText(RvBack.Records()[0]).Contains(TEXT("Later:"));
		if (Cv) Cv->Set(1, ECVF_SetByCode);
		const bool bOnSaid = NoteText(RvBack.Records()[0]).Contains(TEXT("Later:"));
		if (Cv) Cv->Set(Was, ECVF_SetByCode);
		Check(bRev && bOffPlain && bOnSaid && RvBack.Records().Num() == 1 && RvBack.Records()[0].Revised == TEXT("It was lower than I said.")
			&& !NoteText(A).Contains(TEXT("Later:")) && !S47J::Write(W.Save()).Contains(TEXT("\"rev\"")) && !Rv.About(TEXT("windmill"), FString()) && !Rv.About(TEXT("x"), TEXT("src.n3.1")) && !Rv.About(TEXT("x"), TEXT("src.n4.1"))
			&& [&A]() { FS47Witness Two; FRec C1 = A; C1.Id = TEXT("c1"); FRec C2 = A; C2.Id = TEXT("c2"); C2.SourceId = TEXT("src.n5.1"); Two.Add(C1); Two.Add(C2);
				const FRec* First = Two.About(TEXT("windmill"), TEXT("src.n5.1")); const bool bSrc = First && First->Id == TEXT("c2");
				Two.Revise(TEXT("c2"), TEXT("r")); const FRec* Next = Two.About(TEXT("windmill"), TEXT("src.n5.1"));
				return bSrc && Next && Next->Id == TEXT("c1"); }(),
			TEXT("FELT-0212: a statement revised once, kept over a Continue, shown beside the first words (not with s47.field.Outcomes 0); the source's own unrevised statement first, a revised one never again"));
	}
	FS47Witness Full;
	for (int32 I = 0; I < MaxKept + 3; ++I) { FRec F = A; F.Id = FString::Printf(TEXT("w%d"), I); Full.Add(F); }
	Check(Full.Records().Num() == MaxKept, TEXT("the notebook keeps a bounded number"));
	return bOk;
}
