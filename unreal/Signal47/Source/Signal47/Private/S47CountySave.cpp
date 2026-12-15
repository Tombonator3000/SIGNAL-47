#include "S47CountySave.h"

#include "S47CountyMap.h"
#include "S47Three.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace S47CountySave
{
	namespace
	{
		constexpr double RadiusSq = 4000. * 4000.;
		using FFrames = TMap<FString, FTransform>;

		// Live persistent-level markers, never editor-only actor labels or cached coordinates.
		// Do not silently resolve duplicate or malformed markers to another nearby site.
		bool CollectFrames(const UWorld* World, FFrames& Frames)
		{
			if (!IsInGameThread() || !IsValid(World) || !S47CountyMap::IsCountyE(World) || !World->PersistentLevel) return false;
			for (TActorIterator<ATargetPoint> It(World); It; ++It)
			{
				bool bNamed = false;
				for (FName Tag : It->Tags)
				{
					const FString Id = Tag.ToString();
					if (!Id.StartsWith(TEXT("Caliche6B.Plot_")) && !Id.StartsWith(TEXT("Caliche6B.Road_"))) continue;
					if (bNamed || It->GetLevel() != World->PersistentLevel || !It->GetRootComponent() || Frames.Contains(Id)) return false;
					const FTransform& Frame = It->GetActorTransform();
					if (!Frame.IsValid() || !Frame.GetScale3D().Equals(FVector::OneVector, .0001) ||
						!Frame.GetUnitAxis(EAxis::Z).Equals(FVector::UpVector, .0001)) return false;
					Frames.Add(Id, Frame);
					bNamed = true;
				}
			}
			return !Frames.IsEmpty();
		}

		const FString* Nearest(const FFrames& Frames, const FVector& Point)
		{
			const FString* Best = nullptr;
			double Distance = RadiusSq;
			for (const auto& Pair : Frames)
			{
				// Some road junctions share a location. Actor iteration order is not stable.
				const double D = Pair.Value.InverseTransformPosition(Point).SizeSquared();
				if (D < Distance || (D == Distance && (!Best || Pair.Key < *Best)))
				{
					Best = &Pair.Key;
					Distance = D;
				}
			}
			return Best;
		}

		FVector Facing(double Yaw)
		{
			return FVector(-FMath::Sin(Yaw), -FMath::Cos(Yaw), 0.);
		}

		double YawOf(const FVector& Direction)
		{
			return FMath::Atan2(-Direction.X, -Direction.Y);
		}

		S47J::FObj Relative(const FTransform& Frame, const FVector& Point, double Yaw)
		{
			const FVector Local = Frame.InverseTransformPosition(Point);
			auto Part = S47J::New();
			S47J::Set(Part, TEXT("x"), Local.X);
			S47J::Set(Part, TEXT("y"), Local.Y);
			S47J::Set(Part, TEXT("z"), Local.Z);
			S47J::Set(Part, TEXT("heading"), YawOf(Frame.InverseTransformVectorNoScale(Facing(Yaw))));
			return Part;
		}

		bool Number(const S47J::FObj& Obj, const TCHAR* Key, double& Value)
		{
			return Obj && Obj->HasTypedField<EJson::Number>(Key) && Obj->TryGetNumberField(Key, Value) && FMath::IsFinite(Value);
		}

		bool RestorePart(const S47J::FObj& Part, const FTransform& Frame, FVector& Position, double& Yaw)
		{
			FVector Local;
			double Angle;
			if (!Number(Part, TEXT("x"), Local.X) || !Number(Part, TEXT("y"), Local.Y) ||
				!Number(Part, TEXT("z"), Local.Z) || !Number(Part, TEXT("heading"), Angle) ||
				Local.SizeSquared() > RadiusSq || FMath::Abs(Angle) > UE_DOUBLE_PI + 1.e-9) return false;
			Position = S47Three::ToThree(Frame.TransformPosition(Local));
			Yaw = YawOf(Frame.TransformVectorNoScale(Facing(Angle)));
			return !Position.ContainsNaN() && FMath::IsFinite(Yaw);
		}
	}

	S47J::FObj Write(const UWorld* World, const FPose& Pose)
	{
		if (Pose.Feet.ContainsNaN() || Pose.Truck.ContainsNaN() ||
			!FMath::IsFinite(Pose.Look) || !FMath::IsFinite(Pose.Heading)) return {};
		FFrames Frames;
		if (!CollectFrames(World, Frames)) return {};
		const FVector Feet = S47Three::ToUE(Pose.Feet);
		const FVector Truck = S47Three::ToUE(Pose.Truck);
		const FString* Anchor = Nearest(Frames, Feet);
		const FString* Park = Nearest(Frames, Truck);
		if (!Anchor || !Park) return {};

		const bool bSplit = *Anchor != *Park;
		auto Record = S47J::New();
		S47J::Set(Record, TEXT("v"), bSplit ? 2 : 1);
		S47J::Set(Record, TEXT("map"), TEXT("Caliche_E"));
		S47J::Set(Record, TEXT("anchor"), *Anchor);
		if (bSplit) S47J::Set(Record, TEXT("park"), *Park);
		S47J::Set(Record, TEXT("operator"), Relative(Frames.FindChecked(*Anchor), Feet, Pose.Look));
		S47J::Set(Record, TEXT("vehicle"), Relative(Frames.FindChecked(*Park), Truck, Pose.Heading));
		return Record;
	}

	bool ValidRecord(const S47J::FObj& CountyAnchor)
	{
		double Version;
		if (!Number(CountyAnchor, TEXT("v"), Version) || (Version != 1. && Version != 2.) ||
			!S47J::Str(CountyAnchor, TEXT("map")).Equals(TEXT("Caliche_E"), ESearchCase::CaseSensitive) ||
			!CountyAnchor->HasTypedField<EJson::String>(TEXT("anchor"))) return false;
		const FString Anchor = S47J::Str(CountyAnchor, TEXT("anchor"));
		FString Park = Anchor;
		if (Version == 2.)
		{
			if (!CountyAnchor->HasTypedField<EJson::String>(TEXT("park"))) return false;
			Park = S47J::Str(CountyAnchor, TEXT("park"));
			if (Park == Anchor) return false;
		}
		else if (CountyAnchor->HasField(TEXT("park"))) return false;
		for (const FString& Id : {Anchor, Park})
			if (!((Id.StartsWith(TEXT("Caliche6B.Plot_")) || Id.StartsWith(TEXT("Caliche6B.Road_")))
				&& Id.Len() > FCString::Strlen(TEXT("Caliche6B.Plot_")) && Id.Len() < NAME_SIZE)) return false;
		FVector Point;
		double Angle;
		return RestorePart(S47J::Obj(CountyAnchor, TEXT("operator")), FTransform::Identity, Point, Angle)
			&& RestorePart(S47J::Obj(CountyAnchor, TEXT("vehicle")), FTransform::Identity, Point, Angle);
	}

	bool Read(const UWorld* World, const S47J::FObj& CountyAnchor, FPose& Out)
	{
		if (!ValidRecord(CountyAnchor)) return false;
		const FString Anchor = S47J::Str(CountyAnchor, TEXT("anchor"));
		const FString Park = S47J::Str(CountyAnchor, TEXT("park"), Anchor);
		FFrames Frames;
		if (!CollectFrames(World, Frames)) return false;
		const FTransform* Stand = Frames.Find(Anchor);
		const FTransform* Yard = Frames.Find(Park);
		FPose Candidate;
		if (!Stand || !Yard ||
			!RestorePart(S47J::Obj(CountyAnchor, TEXT("operator")), *Stand, Candidate.Feet, Candidate.Look) ||
			!RestorePart(S47J::Obj(CountyAnchor, TEXT("vehicle")), *Yard, Candidate.Truck, Candidate.Heading)) return false;
		Out = Candidate;
		return true;
	}
}
