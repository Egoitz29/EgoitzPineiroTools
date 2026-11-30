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
}
