#pragma once

#include "CoreMinimal.h"

/**
 * Rules about what goes where along a street, shared by every system that has to agree on it:
 * the crosswalks, the street furniture on the sidewalks and the traffic signs (which stand before
 * the crosswalks and the crossings, clear of the furniture). Later also the parked cars.
 *
 * A street is the road between two crossings. Distances are measured along the street from the
 * edge of its first crossing, in centimetres.
 */
namespace CityStreetRules
{
	/** Gap between the edge of a crossing and the crosswalk next to it (cm). */
	inline constexpr double CrosswalkGap = 50.0;

	/** No traffic sign closer than this to the start of its street (cm): it would stand in the corner. */
	inline constexpr double SignStartMargin = 100.0;

	/**
	 * Centres of the crosswalks of one street, in order.
	 *
	 * bAtCrossings: one crosswalk at each end of the street, CrosswalkGap from the crossing.
	 * MinSpacing:   long streets also get crosswalks in between, evenly spread, as many as fit with
	 *               at least MinSpacing between two of them (Floor(Length / MinSpacing) - 1).
	 */
	EGOITZPINEIROTOOLSRUNTIME_API TArray<double> CrosswalkCenters(double StreetLength, double CrosswalkWidth, bool bAtCrossings, double MinSpacing);

	/**
	 * Positions of one kind of street furniture along one side of a block, from the start of the side.
	 *
	 * Every Spacing, never closer than CornerClearance to a corner, the pattern centred on the side
	 * and then shifted Phase * Spacing (Phase 0 - 1). Two kinds with the same Spacing and Phases 0 and
	 * 0.5 alternate. The pattern is symmetric: the same positions measured from either end.
	 */
	EGOITZPINEIROTOOLSRUNTIME_API TArray<double> FurniturePositions(double SideLength, double Spacing, double Phase, double CornerClearance);

	enum class ESignType : uint8
	{
		Crosswalk,    // pedestrian crossing ahead
		Yield,        // give way at the crossing ahead
		TrafficLight, // traffic light at the crossing ahead
	};

	/** How the crossing at the end of a street is controlled, for the traffic that reaches it. */
	enum class EEndControl : uint8
	{
		None,         // the street has priority
		Yield,        // a yield sign
		TrafficLight, // a traffic light
	};

	struct FStreetSign
	{
		/** Distance from the start of the street in the direction of the traffic (cm). */
		double Distance = 0.0;
		ESignType Type = ESignType::Crosswalk;
	};

	/** What a street needs to know to place its traffic signs. Distances in cm. */
	struct FSignRules
	{
		// The crosswalks of the street, exactly as CrosswalkCenters
		double CrosswalkWidth = 400.0;
		bool bAtCrossings = true;
		double MinSpacing = 6000.0;

		bool bCrosswalkSigns = true;               // a sign before every crosswalk the traffic reaches
		EEndControl EndControl = EEndControl::None; // the crossing the street ends in

		/** Distance between a sign and the crosswalk (or the crossing) it announces. */
		double Setback = 50.0;

		/** Street furniture on the same sidewalk, as distances in the direction of the traffic. */
		TArray<double> Furniture;
		/** Minimum distance between a sign and any piece of furniture. */
		double FurnitureClearance = 150.0;
	};

	/**
	 * Traffic signs for one direction of the traffic of a street, in order. The street is
	 * symmetric, so the same call serves both directions; only the furniture changes.
	 *
	 * - Yield or TrafficLight (EndControl): before the crossing the street ends in, or before the
	 *   crosswalk next to it if there is one (the stop line). That crosswalk then needs no crosswalk
	 *   sign of its own: the yield sign or the traffic light already stops the drivers there.
	 * - Crosswalk (bCrosswalkSigns): before every other crosswalk. The crosswalk at the start of the
	 *   street gets none: the drivers have just come out of the crossing.
	 *
	 * Each sign stands Setback before what it announces. If that spot is closer than
	 * FurnitureClearance to a lamp or a tree, the sign moves back until it is clear. A sign that would
	 * end up closer than SignStartMargin to the start of the street is dropped.
	 */
	EGOITZPINEIROTOOLSRUNTIME_API TArray<FStreetSign> StreetSigns(double StreetLength, const FSignRules& Rules);
}
