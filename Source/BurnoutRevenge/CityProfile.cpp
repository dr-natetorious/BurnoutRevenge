#include "CityProfile.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"

FCityProfile LoadCityProfile(const FString& JsonPath)
{
	FCityProfile P;
	FString Raw;
	if (!FFileHelper::LoadFileToString(Raw, *JsonPath)) return P;

	TSharedPtr<FJsonObject> Root;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Raw);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid()) return P;

	P.Name  = Root->GetStringField(TEXT("name"));
	P.Label = Root->GetStringField(TEXT("label"));

	FString Layout = Root->GetStringField(TEXT("layout"));
	if      (Layout == TEXT("organic")) P.Layout = ELayoutType::Organic;
	else if (Layout == TEXT("radial"))  P.Layout = ELayoutType::Radial;
	else                                P.Layout = ELayoutType::Grid;

	P.GridAngleDeg = (float)Root->GetNumberField(TEXT("grid_angle_deg"));
	P.BlockWM      = (float)Root->GetNumberField(TEXT("block_w_m"));
	P.BlockHM      = (float)Root->GetNumberField(TEXT("block_h_m"));
	P.MajorEveryNWide   = (int32)Root->GetNumberField(TEXT("major_every_n_wide"));
	P.MajorEveryNNarrow = (int32)Root->GetNumberField(TEXT("major_every_n_narrow"));
	P.JitterPct    = (float)Root->GetNumberField(TEXT("jitter_pct"));
	P.HeightP25M   = (float)Root->GetNumberField(TEXT("height_p25_m"));
	P.HeightP75M   = (float)Root->GetNumberField(TEXT("height_p75_m"));
	P.HeightMaxM   = (float)Root->GetNumberField(TEXT("height_max_m"));
	P.HeightMaxChance = (float)Root->GetNumberField(TEXT("height_max_chance"));
	P.BuildingWidthMinM = (float)Root->GetNumberField(TEXT("building_width_min_m"));
	P.BuildingWidthMaxM = (float)Root->GetNumberField(TEXT("building_width_max_m"));
	P.BuildingDepthM    = (float)Root->GetNumberField(TEXT("building_depth_m"));
	P.CityRadiusM  = (float)Root->GetNumberField(TEXT("city_radius_m"));
	P.PaletteName  = Root->GetStringField(TEXT("palette"));

	if (const TSharedPtr<FJsonObject>* RW = nullptr; Root->TryGetObjectField(TEXT("road_widths_m"), RW))
	{
		P.RoadWidths.Primary     = (float)(*RW)->GetNumberField(TEXT("primary"))     * 100.f;
		P.RoadWidths.Secondary   = (float)(*RW)->GetNumberField(TEXT("secondary"))   * 100.f;
		P.RoadWidths.Residential = (float)(*RW)->GetNumberField(TEXT("residential")) * 100.f;
	}

	double V = 0;
	if (Root->TryGetNumberField(TEXT("radial_count"),   V)) P.RadialCount   = (int32)V;
	if (Root->TryGetNumberField(TEXT("ring_spacing_m"), V)) P.RingSpacingM  = (float)V;

	const TArray<TSharedPtr<FJsonValue>>* LMArr;
	if (Root->TryGetArrayField(TEXT("landmarks"), LMArr))
	{
		for (const auto& LV : *LMArr)
		{
			auto LO = LV->AsObject();
			if (!LO.IsValid()) continue;
			FLandmark LM;
			LM.Type    = LO->GetStringField(TEXT("type"));
			LM.RadiusM = (float)LO->GetNumberField(TEXT("radius_m"));
			const TArray<TSharedPtr<FJsonValue>>* Off;
			if (LO->TryGetArrayField(TEXT("offset_m"), Off) && Off->Num() >= 2)
				LM.OffsetM = FVector2D((float)(*Off)[0]->AsNumber(), (float)(*Off)[1]->AsNumber());
			double H = 0;
			if (LO->TryGetNumberField(TEXT("height_m"), H)) LM.HeightM = (float)H;
			P.Landmarks.Add(LM);
		}
	}

	return P;
}
