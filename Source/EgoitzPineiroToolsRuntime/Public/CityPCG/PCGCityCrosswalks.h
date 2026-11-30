#pragma once

#include "PCGSettings.h"
#include "PCGCityCrosswalks.generated.h"

/**
 * Zebra crosswalks on the streets (the road boxes that join two crossings; the crossings
 * themselves are skipped).
 *
 * Where they go is CityStreetRules::CrosswalkCenters: one at each end of every street, next to the
 * crossing (AtCrossings), and more in the middle of long streets, never closer than MinSpacing.
 * Each crosswalk is a row of white stripes across the road, CrosswalkWidth long in the direction
 * of the traffic. Attribute Axis (0 = street along X, 1 = along Y).
 */
UCLASS(BlueprintType, ClassGroup = (Procedural))
class EGOITZPINEIROTOOLSRUNTIME_API UPCGCityCrosswalksSettings : public UPCGSettings
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	virtual FName GetDefaultNodeName() const override { return TEXT("CityCrosswalks"); }
	virtual FText GetDefaultNodeTitle() const override { return NSLOCTEXT("EgoitzPineiroTools", "CityCrosswalksTitle", "City Crosswalks"); }
	virtual FText GetNodeTooltipText() const override;
	virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::Spatial; }
#endif

protected:
	virtual TArray<FPCGPinProperties> InputPinProperties() const override;
	virtual TArray<FPCGPinProperties> OutputPinProperties() const override;
	virtual FPCGElementPtr CreateElement() const override;

public:
	/** 1 = a crosswalk at each end of every street, next to the crossing; 0 = none there. Connect CrosswalksAtCrossings here. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Settings, meta = (PCG_Overridable, ClampMin = "0.0", ClampMax = "1.0"))
	double AtCrossings = 1.0;

	/** Minimum distance between two crosswalks of the same street, in metres. Long streets get more in between. Connect CrosswalkMinSpacing here. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Settings, meta = (PCG_Overridable, ClampMin = "1.0", ForceUnits = "m"))
	double MinSpacing = 60.0;

	/** Length of the crosswalk in the direction of the traffic, in metres. Connect CrosswalkWidth here. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Settings, meta = (PCG_Overridable, ClampMin = "0.5", ForceUnits = "m"))
	double CrosswalkWidth = 4.0;

	/** Width of each stripe, in metres. The gaps between stripes are as wide. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Settings, meta = (PCG_Overridable, ClampMin = "0.1", ForceUnits = "m"))
	double StripeWidth = 0.5;

	/** Free space between the stripes and each kerb, in metres. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Settings, meta = (PCG_Overridable, ClampMin = "0.0", ForceUnits = "m"))
	double KerbMargin = 0.5;
};

class FPCGCityCrosswalksElement : public IPCGElement
{
protected:
	virtual bool ExecuteInternal(FPCGContext* Context) const override;
};
