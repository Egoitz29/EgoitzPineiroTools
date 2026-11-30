#include "CityPCG/PCGCityCrosswalks.h"

#include "CityPCG/CityPCGNames.h"
#include "CityPCGUtils.h"
#include "CityStreetRules.h"
#include "Helpers/PCGHelpers.h"
#include "PCGContext.h"
#include "PCGPin.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

#define LOCTEXT_NAMESPACE "PCGCityCrosswalks"

namespace
{
	constexpr double StripeThickness = 1.0; // cm, painted on top of the road

	struct FStripe
	{
		FVector Center;
		FVector Size;
		int32 Axis;
	};
}

#if WITH_EDITOR
FText UPCGCityCrosswalksSettings::GetNodeTooltipText() const
{
	return LOCTEXT("Tooltip", "Zebra crosswalks at both ends of every street and in the middle of long streets.");
}
#endif

TArray<FPCGPinProperties> UPCGCityCrosswalksSettings::InputPinProperties() const
{
	TArray<FPCGPinProperties> Pins;
	Pins.Emplace(CityPCGNames::RoadsPin, EPCGDataType::Point);
	return Pins;
}

TArray<FPCGPinProperties> UPCGCityCrosswalksSettings::OutputPinProperties() const
{
	TArray<FPCGPinProperties> Pins;
	Pins.Emplace(CityPCGNames::CrosswalksPin, EPCGDataType::Point);
	return Pins;
}

FPCGElementPtr UPCGCityCrosswalksSettings::CreateElement() const
{
	return MakeShared<FPCGCityCrosswalksElement>();
}

bool FPCGCityCrosswalksElement::ExecuteInternal(FPCGContext* Context) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(FPCGCityCrosswalksElement::Execute);

	const UPCGCityCrosswalksSettings* Settings = Context->GetInputSettings<UPCGCityCrosswalksSettings>();
	check(Settings);

	const TArray<CityPCG::FCityBox> Roads = CityPCG::ReadBoxes(Context, CityPCGNames::RoadsPin);

	const bool bAtCrossings = Settings->AtCrossings > 0.5;
	const double MinSpacing = FMath::Max(Settings->MinSpacing, 1.0) * 100.0;
	const double CrosswalkWidth = FMath::Max(Settings->CrosswalkWidth, 0.5) * 100.0;
	const double StripeWidth = FMath::Max(Settings->StripeWidth, 0.1) * 100.0;
	const double KerbMargin = FMath::Max(Settings->KerbMargin, 0.0) * 100.0;

	TArray<FStripe> Stripes;
	for (const CityPCG::FCityBox& Road : Roads)
	{
		// Crossings are square; a street is longer than wide. The long side is the direction of the traffic.
		if (FMath::IsNearlyEqual(Road.Size.X, Road.Size.Y, 1.0))
		{
			continue;
		}
		const bool bAlongX = Road.Size.X > Road.Size.Y;
		const double Length = bAlongX ? Road.Size.X : Road.Size.Y;
		const double RoadWidth = bAlongX ? Road.Size.Y : Road.Size.X;
		const double StreetStart = (bAlongX ? Road.Center.X : Road.Center.Y) - 0.5 * Length;
		const double Across = bAlongX ? Road.Center.Y : Road.Center.X;

		// Stripes across the road, centred, with the same gap between them as their width
		const double Usable = RoadWidth - 2.0 * KerbMargin;
		const int32 NumStripes = FMath::FloorToInt32((Usable + StripeWidth) / (2.0 * StripeWidth));
		if (NumStripes < 1)
		{
			continue;
		}
		const double FirstStripe = Across - 0.5 * (NumStripes - 1) * 2.0 * StripeWidth;

		for (const double Along : CityStreetRules::CrosswalkCenters(Length, CrosswalkWidth, bAtCrossings, MinSpacing))
		{
			for (int32 Stripe = 0; Stripe < NumStripes; ++Stripe)
			{
				const double StripeAcross = FirstStripe + Stripe * 2.0 * StripeWidth;
				const double StripeAlong = StreetStart + Along;
				FStripe& NewStripe = Stripes.AddDefaulted_GetRef();
				NewStripe.Center = bAlongX
					? FVector(StripeAlong, StripeAcross, Road.Top() + 0.5 * StripeThickness)
					: FVector(StripeAcross, StripeAlong, Road.Top() + 0.5 * StripeThickness);
				NewStripe.Size = bAlongX
					? FVector(CrosswalkWidth, StripeWidth, StripeThickness)
					: FVector(StripeWidth, CrosswalkWidth, StripeThickness);
				NewStripe.Axis = bAlongX ? 0 : 1;
			}
		}
	}

	UPCGBasePointData* Points = CityPCG::NewPoints(Context, Stripes.Num());
	auto Transforms = Points->GetTransformValueRange(/*bAllocate=*/false);
	auto Seeds = Points->GetSeedValueRange(/*bAllocate=*/false);
	auto Entries = Points->GetMetadataEntryValueRange(/*bAllocate=*/false);
	FPCGMetadataAttribute<int32>* AxisAttribute = CityPCG::CreateAttribute<int32>(Points, CityPCGNames::Axis, 0);

	for (int32 Index = 0; Index < Stripes.Num(); ++Index)
	{
		Transforms[Index] = CityPCG::MakeBoxTransform(Stripes[Index].Center, Stripes[Index].Size);
		Seeds[Index] = PCGHelpers::ComputeSeedFromPosition(Stripes[Index].Center);
		AxisAttribute->SetValue(Entries[Index], Stripes[Index].Axis);
	}

	CityPCG::AddOutput(Context, Points, CityPCGNames::CrosswalksPin);
	return true;
}

#undef LOCTEXT_NAMESPACE
