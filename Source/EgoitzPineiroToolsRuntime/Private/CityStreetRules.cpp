#include "CityStreetRules.h"

namespace CityStreetRules
{
	TArray<double> CrosswalkCenters(double StreetLength, double CrosswalkWidth, bool bAtCrossings, double MinSpacing)
	{
		TArray<double> Centers;
		const double HalfWidth = 0.5 * FMath::Max(CrosswalkWidth, 0.0);
		if (StreetLength < 2.0 * (CrosswalkGap + HalfWidth))
		{
			return Centers; // too short for a crosswalk
		}

		if (bAtCrossings)
		{
			Centers.Add(CrosswalkGap + HalfWidth);
		}

		// Crosswalks in the middle of long streets: as many as fit, never closer than MinSpacing
		if (MinSpacing > 0.0)
		{
			const int32 Between = FMath::FloorToInt32(StreetLength / MinSpacing) - 1;
			for (int32 Index = 1; Index <= Between; ++Index)
			{
				Centers.Add(StreetLength * Index / (Between + 1));
			}
		}

		if (bAtCrossings)
		{
			Centers.Add(StreetLength - CrosswalkGap - HalfWidth);
		}
		return Centers;
	}

	TArray<double> FurniturePositions(double SideLength, double Spacing, double Phase, double CornerClearance)
	{
		TArray<double> Positions;
		Spacing = FMath::Max(Spacing, 1.0);
		Phase = FMath::Clamp(Phase, 0.0, 1.0);
		CornerClearance = FMath::Max(CornerClearance, 0.0);

		const double Usable = SideLength - 2.0 * CornerClearance;
		if (Usable < 0.0)
		{
			return Positions; // the side is too short to keep the corners clear
		}

		// The pattern is centred on the side, then shifted by Phase
		const int32 Count = FMath::FloorToInt32(Usable / Spacing) + 1;
		const double First = CornerClearance + 0.5 * (Usable - (Count - 1) * Spacing) + Phase * Spacing;
		for (int32 Step = 0; Step < Count; ++Step)
		{
			const double Along = First + Step * Spacing;
			if (Along > SideLength - CornerClearance + 1.0)
			{
				break;
			}
			Positions.Add(Along);
		}
		return Positions;
	}

	TArray<FStreetSign> StreetSigns(double StreetLength, const FSignRules& Rules)
	{
		const double HalfWidth = 0.5 * FMath::Max(Rules.CrosswalkWidth, 0.0);
		const double Setback = FMath::Max(Rules.Setback, 0.0);
		const double Clearance = FMath::Max(Rules.FurnitureClearance, 0.0);

		// Moves a sign back (against the traffic) until no furniture is too close
		auto ClearOfFurniture = [&Rules, Clearance](double Distance)
		{
			for (int32 Attempt = 0; Attempt <= Rules.Furniture.Num(); ++Attempt)
			{
				bool bMoved = false;
				for (const double Furniture : Rules.Furniture)
				{
					if (FMath::Abs(Furniture - Distance) < Clearance)
					{
						Distance = Furniture - Clearance;
						bMoved = true;
					}
				}
				if (!bMoved)
				{
					break;
				}
			}
			return Distance;
		};

		TArray<FStreetSign> Signs;
		auto AddSign = [&](double Distance, ESignType Type)
		{
			Distance = ClearOfFurniture(Distance);
			if (Distance >= SignStartMargin)
			{
				Signs.Add({ Distance, Type });
			}
		};

		const TArray<double> Crosswalks = CrosswalkCenters(StreetLength, Rules.CrosswalkWidth, Rules.bAtCrossings, Rules.MinSpacing);
		const double EndCrosswalk = StreetLength - CrosswalkGap - HalfWidth;
		const bool bHasEndCrosswalk = Rules.bAtCrossings && !Crosswalks.IsEmpty() && FMath::IsNearlyEqual(Crosswalks.Last(), EndCrosswalk, 1.0);

		const bool bControlledEnd = Rules.EndControl != EEndControl::None;
		if (Rules.bCrosswalkSigns)
		{
			for (const double Center : Crosswalks)
			{
				const bool bIsEndCrosswalk = bHasEndCrosswalk && FMath::IsNearlyEqual(Center, EndCrosswalk, 1.0);
				if (bIsEndCrosswalk && bControlledEnd)
				{
					continue; // the yield sign or the traffic light stands there
				}
				AddSign(Center - HalfWidth - Setback, ESignType::Crosswalk);
			}
		}

		if (bControlledEnd)
		{
			// The stop line: before the crosswalk next to the crossing, or before the crossing itself
			const double Stop = bHasEndCrosswalk ? EndCrosswalk - HalfWidth : StreetLength;
			AddSign(Stop - Setback, Rules.EndControl == EEndControl::TrafficLight ? ESignType::TrafficLight : ESignType::Yield);
		}

		Signs.Sort([](const FStreetSign& A, const FStreetSign& B) { return A.Distance < B.Distance; });
		return Signs;
	}
}
