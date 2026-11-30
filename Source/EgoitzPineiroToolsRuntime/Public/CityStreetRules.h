#pragma once

#include "CoreMinimal.h"

/**
 * Rules about what goes where along a street, shared by every system that has to agree on it:
 * crosswalks today, and later the parked cars (which must keep clear of them) and the signs and
 * traffic lights (which stand before them).
 *
 * A street is the road between two crossings. Distances are measured along the street from the
 * edge of its first crossing, in centimetres.
 */
namespace CityStreetRules
{
	/** Gap between the edge of a crossing and the crosswalk next to it (cm). */
	inline constexpr double CrosswalkGap = 50.0;

	/**
	 * Centres of the crosswalks of one street, in order.
	 *
	 * bAtCrossings: one crosswalk at each end of the street, CrosswalkGap from the crossing.
	 * MinSpacing:   long streets also get crosswalks in between, evenly spread, as many as fit with
	 *               at least MinSpacing between two of them (Floor(Length / MinSpacing) - 1).
	 */
	EGOITZPINEIROTOOLSRUNTIME_API TArray<double> CrosswalkCenters(double StreetLength, double CrosswalkWidth, bool bAtCrossings, double MinSpacing);
}
