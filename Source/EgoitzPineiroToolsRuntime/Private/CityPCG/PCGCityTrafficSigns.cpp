#include "CityPCG/PCGCityTrafficSigns.h"

#include "CityPCG/CityPCGNames.h"
#include "CityPCGUtils.h"
#include "CityStreetRules.h"
#include "Helpers/PCGHelpers.h"
#include "PCGContext.h"
#include "PCGPin.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

#define LOCTEXT_NAMESPACE "PCGCityTrafficSigns"

namespace
{
	struct FSignPoint
	{
		FVector Location;
		double Yaw;
		int32 Axis;
	};

	/** Blocks found by the centre of their footprint (to 10 cm). */
	class FBlockLookup
	{
	public:
		explicit FBlockLookup(const TArray<CityPCG::FCityBox>& InBlocks)
			: Blocks(InBlocks)
		{
			for (int32 Index = 0; Index < Blocks.Num(); ++Index)
			{
				ByCenter.Add(Key(Blocks[Index].Center.X, Blocks[Index].Center.Y), Index);
			}
		}

		/** The block whose centre is within 50 cm of (X, Y), if any. */
		const CityPCG::FCityBox* Find(double X, double Y) const
		{
			const FIntPoint Center = Key(X, Y);
			for (int32 DX = -1; DX <= 1; ++DX)
			{
				for (int32 DY = -1; DY <= 1; ++DY)
				{
					if (const int32* Index = ByCenter.Find(Center + FIntPoint(DX, DY)))
					{
						const CityPCG::FCityBox& Block = Blocks[*Index];
						if (FVector2D::Distance(FVector2D(Block.Center), FVector2D(X, Y)) < 50.0)
						{
							return &Block;
						}
					}
				}
			}
			return nullptr;
		}

	private:
		static FIntPoint Key(double X, double Y)
		{
			return FIntPoint(FMath::RoundToInt32(X / 10.0), FMath::RoundToInt32(Y / 10.0));
		}

		const TArray<CityPCG::FCityBox>& Blocks;
		TMap<FIntPoint, int32> ByCenter;
	};
}

#if WITH_EDITOR
FText UPCGCityTrafficSignsSettings::GetNodeTooltipText() const
{
	return LOCTEXT("Tooltip", "Pedestrian crossing signs before the crosswalks, and traffic lights (in the centre) or yield signs before the crossings, on the sidewalk to the right of each lane.");
}
#endif

TArray<FPCGPinProperties> UPCGCityTrafficSignsSettings::InputPinProperties() const
{
	TArray<FPCGPinProperties> Pins;
	Pins.Emplace(CityPCGNames::RoadsPin, EPCGDataType::Point);
	Pins.Emplace(CityPCGNames::BlocksPin, EPCGDataType::Point);
	return Pins;
}

TArray<FPCGPinProperties> UPCGCityTrafficSignsSettings::OutputPinProperties() const
{
	TArray<FPCGPinProperties> Pins;
	Pins.Emplace(CityPCGNames::CrosswalkSignsPin, EPCGDataType::Point);
	Pins.Emplace(CityPCGNames::YieldSignsPin, EPCGDataType::Point);
	Pins.Emplace(CityPCGNames::TrafficLightsPin, EPCGDataType::Point);
	return Pins;
}

FPCGElementPtr UPCGCityTrafficSignsSettings::CreateElement() const
{
	return MakeShared<FPCGCityTrafficSignsElement>();
}

bool FPCGCityTrafficSignsElement::ExecuteInternal(FPCGContext* Context) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(FPCGCityTrafficSignsElement::Execute);

	const UPCGCityTrafficSignsSettings* Settings = Context->GetInputSettings<UPCGCityTrafficSignsSettings>();
	check(Settings);

	const TArray<CityPCG::FCityBox> Roads = CityPCG::ReadBoxes(Context, CityPCGNames::RoadsPin);
	const TArray<CityPCG::FCityBox> Blocks = CityPCG::ReadBoxes(Context, CityPCGNames::BlocksPin);
	const FBlockLookup BlockLookup(Blocks);

	const bool bCrosswalkSigns = Settings->CrosswalkSigns > 0.5;
	const bool bYieldSigns = Settings->YieldSigns > 0.5;
	const bool bTrafficLights = Settings->TrafficLights > 0.5;
	const double TrafficLightRadius = FMath::Max(Settings->TrafficLightRadius, 0.0) * 100.0;
	const double CurbOffset = FMath::Max(Settings->CurbOffset, 0.0) * 100.0;
	const double FurnitureSpacing = FMath::Max(Settings->FurnitureSpacing, 1.0) * 100.0;
	const double FurnitureClearance = FMath::Max(Settings->FurnitureCornerClearance, 0.0) * 100.0;

	CityStreetRules::FSignRules Rules;
	Rules.CrosswalkWidth = FMath::Max(Settings->CrosswalkWidth, 0.5) * 100.0;
	Rules.bAtCrossings = Settings->AtCrossings > 0.5;
	Rules.MinSpacing = FMath::Max(Settings->MinSpacing, 1.0) * 100.0;
	Rules.bCrosswalkSigns = bCrosswalkSigns;
	Rules.Setback = FMath::Max(Settings->Setback, 0.0) * 100.0;
	Rules.FurnitureClearance = FMath::Max(Settings->FurnitureClearance, 0.0) * 100.0;

	TArray<FSignPoint> Found[3]; // indexed by CityStreetRules::ESignType
	if (bCrosswalkSigns || bYieldSigns || bTrafficLights)
	{
		for (const CityPCG::FCityBox& Road : Roads)
		{
			// Crossings are square; a street is longer than wide. The long side is the direction of the traffic.
			if (FMath::IsNearlyEqual(Road.Size.X, Road.Size.Y, 1.0))
			{
				continue;
			}
			const bool bAlongX = Road.Size.X > Road.Size.Y;
			const int32 Axis = bAlongX ? 0 : 1;
			const double Length = bAlongX ? Road.Size.X : Road.Size.Y;
			const double RoadWidth = bAlongX ? Road.Size.Y : Road.Size.X;
			const FVector2D Forward = bAlongX ? FVector2D(1.0, 0.0) : FVector2D(0.0, 1.0);
			const FVector2D Start = FVector2D(Road.Center) - 0.5 * Length * Forward;

			// Both directions. Traffic drives on the right: the sign stands on the sidewalk to the right of its lane.
			for (const double Direction : { 1.0, -1.0 })
			{
				const FVector2D Travel = Forward * Direction;
				const FVector2D Right(Travel.Y, -Travel.X);

				// The crossing this direction ends in: traffic lights near the centre, else a yield sign on the yield axis
				const FVector2D EndCrossing = FVector2D(Road.Center) + Travel * 0.5 * (Length + RoadWidth);
				Rules.EndControl = CityStreetRules::EEndControl::None;
				if (bTrafficLights && EndCrossing.Size() <= TrafficLightRadius)
				{
					Rules.EndControl = CityStreetRules::EEndControl::TrafficLight;
				}
				else if (bYieldSigns && Axis == Settings->YieldAxis)
				{
					Rules.EndControl = CityStreetRules::EEndControl::Yield;
				}

				// The sidewalk on that side is the block next to the street, as long as the street
				const FVector2D BlockCenter = FVector2D(Road.Center) + Right * 0.5 * (RoadWidth + Length);
				const CityPCG::FCityBox* Block = BlockLookup.Find(BlockCenter.X, BlockCenter.Y);
				if (!Block)
				{
					continue; // edge of the city: no sidewalk on this side
				}

				// Lamps and trees of that side. City Sidewalk Points runs every side counter-clockwise,
				// so along this side it counts against the traffic: distance = Length - position.
				Rules.Furniture.Reset();
				for (const double Phase : Settings->FurniturePhases)
				{
					for (const double Along : CityStreetRules::FurniturePositions(Length, FurnitureSpacing, Phase, FurnitureClearance))
					{
						Rules.Furniture.Add(Length - Along);
					}
				}

				for (const CityStreetRules::FStreetSign& Sign : CityStreetRules::StreetSigns(Length, Rules))
				{
					const double AlongStreet = Direction > 0.0 ? Sign.Distance : Length - Sign.Distance;
					const FVector2D Position = Start + Forward * AlongStreet + Right * (0.5 * RoadWidth + CurbOffset);
					const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(-Travel.Y, -Travel.X)); // facing the drivers

					Found[static_cast<int32>(Sign.Type)].Add({ FVector(Position.X, Position.Y, Block->Top()), Yaw, Axis });
				}
			}
		}
	}

	const FName Pins[3] = { CityPCGNames::CrosswalkSignsPin, CityPCGNames::YieldSignsPin, CityPCGNames::TrafficLightsPin };
	for (int32 Type = 0; Type < 3; ++Type)
	{
		// Small 50 cm debug box; scale 1 so the meshes keep their own size, pivot on the sidewalk
		UPCGBasePointData* Points = CityPCG::NewPoints(Context, Found[Type].Num(), FVector(25.0));
		auto Transforms = Points->GetTransformValueRange(/*bAllocate=*/false);
		auto Seeds = Points->GetSeedValueRange(/*bAllocate=*/false);
		auto Entries = Points->GetMetadataEntryValueRange(/*bAllocate=*/false);
		FPCGMetadataAttribute<int32>* AxisAttribute = CityPCG::CreateAttribute<int32>(Points, CityPCGNames::Axis, 0);

		for (int32 Index = 0; Index < Found[Type].Num(); ++Index)
		{
			const FSignPoint& Sign = Found[Type][Index];
			Transforms[Index] = FTransform(FRotator(0.0, Sign.Yaw, 0.0), Sign.Location);
			Seeds[Index] = PCGHelpers::ComputeSeedFromPosition(Sign.Location);
			AxisAttribute->SetValue(Entries[Index], Sign.Axis);
		}

		CityPCG::AddOutput(Context, Points, Pins[Type]);
	}
	return true;
}

#undef LOCTEXT_NAMESPACE
