#pragma once

#include "PCGSettings.h"
#include "PCGCityTrafficSigns.generated.h"

/**
 * Traffic signs on the sidewalks, for traffic that drives on the right.
 *
 * For each street and each direction of its traffic, CityStreetRules::StreetSigns decides the
 * signs: a pedestrian crossing sign before every crosswalk the drivers reach, and how the crossing
 * at the end of the street is controlled:
 * - Crossings closer than TrafficLightRadius to the city centre have a traffic light on every
 *   street that reaches them (TrafficLights).
 * - The other crossings: a yield sign on the streets along YieldAxis (YieldSigns); the streets of
 *   the other axis have priority.
 * Each sign or light stands on the sidewalk to the right of its lane, CurbOffset in from the kerb,
 * facing the drivers, and clear of the lamps and the trees.
 *
 * The crosswalk settings must be the ones of City Crosswalks, so the signs match the stripes; the
 * furniture settings, the ones of the City Sidewalk Points that place lamps and trees.
 *
 * Inputs: Roads (the streets) and Blocks (the sidewalks; a street side without a block, at the edge
 * of the city, gets no signs). Outputs: CrosswalkSigns, YieldSigns and TrafficLights, points with
 * scale 1 and the pivot on the sidewalk. Attribute Axis (0 = street along X, 1 = along Y).
 */
UCLASS(BlueprintType, ClassGroup = (Procedural))
class EGOITZPINEIROTOOLSRUNTIME_API UPCGCityTrafficSignsSettings : public UPCGSettings
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	virtual FName GetDefaultNodeName() const override { return TEXT("CityTrafficSigns"); }
	virtual FText GetDefaultNodeTitle() const override { return NSLOCTEXT("EgoitzPineiroTools", "CityTrafficSignsTitle", "City Traffic Signs"); }
	virtual FText GetNodeTooltipText() const override;
	virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::Spatial; }
#endif

protected:
	virtual TArray<FPCGPinProperties> InputPinProperties() const override;
	virtual TArray<FPCGPinProperties> OutputPinProperties() const override;
	virtual FPCGElementPtr CreateElement() const override;

public:
	/** 1 = a pedestrian crossing sign before the crosswalks; 0 = none. Connect CrosswalkSigns here. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Settings, meta = (PCG_Overridable, ClampMin = "0.0", ClampMax = "1.0"))
	double CrosswalkSigns = 1.0;

	/** 1 = a yield sign before the crossings, in the streets along YieldAxis; 0 = none. Connect YieldSigns here. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Settings, meta = (PCG_Overridable, ClampMin = "0.0", ClampMax = "1.0"))
	double YieldSigns = 1.0;

	/** 1 = traffic lights at the crossings closer than TrafficLightRadius to the centre; 0 = none. Connect TrafficLights here. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Settings, meta = (PCG_Overridable, ClampMin = "0.0", ClampMax = "1.0"))
	double TrafficLights = 1.0;

	/** Crossings closer than this to the city centre (the world origin) have traffic lights, in metres. Connect TrafficLightRadius here. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Settings, meta = (PCG_Overridable, ClampMin = "0.0", ForceUnits = "m"))
	double TrafficLightRadius = 150.0;

	/** Streets that give way at the crossings without traffic lights: 0 = along X, 1 = along Y. The others have priority. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Settings, meta = (PCG_Overridable, ClampMin = "0", ClampMax = "1"))
	int32 YieldAxis = 1;

	/** As in City Crosswalks. Connect CrosswalksAtCrossings here. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Crosswalks, meta = (PCG_Overridable, ClampMin = "0.0", ClampMax = "1.0"))
	double AtCrossings = 1.0;

	/** As in City Crosswalks, in metres. Connect CrosswalkMinSpacing here. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Crosswalks, meta = (PCG_Overridable, ClampMin = "1.0", ForceUnits = "m"))
	double MinSpacing = 60.0;

	/** As in City Crosswalks, in metres. Connect CrosswalkWidth here. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Crosswalks, meta = (PCG_Overridable, ClampMin = "0.5", ForceUnits = "m"))
	double CrosswalkWidth = 4.0;

	/** Distance between a sign and the crosswalk or crossing it announces, in metres. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Placement, meta = (PCG_Overridable, ClampMin = "0.0", ForceUnits = "m"))
	double Setback = 0.5;

	/** Distance from the kerb to the sign post, in metres. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Placement, meta = (PCG_Overridable, ClampMin = "0.0", ForceUnits = "m"))
	double CurbOffset = 0.3;

	/** Minimum distance along the sidewalk between a sign and a lamp or a tree, in metres. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Placement, meta = (PCG_Overridable, ClampMin = "0.0", ForceUnits = "m"))
	double FurnitureClearance = 1.5;

	/** Spacing of the street furniture (City Sidewalk Points), in metres. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Furniture, meta = (ClampMin = "1.0", ForceUnits = "m"))
	double FurnitureSpacing = 24.0;

	/** Corner clearance of the street furniture (City Sidewalk Points), in metres. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Furniture, meta = (ClampMin = "0.0", ForceUnits = "m"))
	double FurnitureCornerClearance = 6.0;

	/** Phase of each kind of street furniture (City Sidewalk Points): lamps 0, trees 0.5. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Furniture)
	TArray<double> FurniturePhases = { 0.0, 0.5 };
};

class FPCGCityTrafficSignsElement : public IPCGElement
{
protected:
	virtual bool ExecuteInternal(FPCGContext* Context) const override;
};
