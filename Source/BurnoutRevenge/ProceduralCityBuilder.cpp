#include "ProceduralCityBuilder.h"
#include "Math/UnrealMathUtility.h"

// ── Deterministic hash (no UObject, safe on any thread) ──────────────────────

float FProceduralCityBuilder::DHash(int32 Seed)
{
	Seed = (Seed ^ 61) ^ (Seed >> 16);
	Seed *= 9;
	Seed ^= (Seed >> 4);
	Seed *= 0x27d4eb2d;
	Seed ^= (Seed >> 15);
	return (float)(Seed & 0xFFFF) / 65535.f;
}

float FProceduralCityBuilder::DHashRange(int32 Seed, float Min, float Max)
{
	return Min + DHash(Seed) * (Max - Min);
}

float FProceduralCityBuilder::SampleHeight(int32 Seed, const FCityProfile& P)
{
	float R = DHash(Seed);
	if (R < P.HeightMaxChance)
		return P.HeightMaxM * DHashRange(Seed ^ 0xABCD, 0.7f, 1.0f);
	float T = DHash(Seed ^ 0x1234);
	return P.HeightP25M + T * (P.HeightP75M - P.HeightP25M);
}

// ── Landmark helpers ──────────────────────────────────────────────────────────

bool FProceduralCityBuilder::InLandmarkZone(FVector2D WorldCm, const FCityProfile& P)
{
	for (const FLandmark& LM : P.Landmarks)
	{
		FVector2D CenterCm = LM.OffsetM * 100.f;
		if (FVector2D::Distance(WorldCm, CenterCm) < LM.RadiusM * 100.f)
			return true;
	}
	return false;
}

float FProceduralCityBuilder::LandmarkHeightOverride(FVector2D WorldCm, const FCityProfile& P)
{
	for (const FLandmark& LM : P.Landmarks)
	{
		FVector2D CenterCm = LM.OffsetM * 100.f;
		float Dist = FVector2D::Distance(WorldCm, CenterCm);
		float RadCm = LM.RadiusM * 100.f;
		if (Dist < RadCm)
		{
			if (LM.Type == TEXT("tower_cluster"))
			{
				// Height tapers toward edges
				float T = 1.f - Dist / RadCm;
				return LM.HeightM * FMath::Lerp(0.5f, 1.f, T);
			}
			if (LM.Type == TEXT("open_plaza"))
				return 0.f; // no buildings in plaza
		}
	}
	return -1.f; // no override
}

// ── Road segment builder ──────────────────────────────────────────────────────

void FProceduralCityBuilder::AddRoadSegment(FChunkGeometry& Out,
	FVector2D StartCm, FVector2D EndCm, float WidthCm, ERoadType Type)
{
	int32 Section = (Type == ERoadType::Motorway || Type == ERoadType::Primary) ? 1 : 2;
	float HalfW   = WidthCm * 0.5f;
	float Z       = (Section == 1) ? 1.f : 0.f;

	FVector A(StartCm.X, StartCm.Y, Z);
	FVector B(EndCm.X,   EndCm.Y,   Z);
	FVector Dir = (B - A).GetSafeNormal2D();
	if (Dir.IsNearlyZero()) return;
	FVector Perp(-Dir.Y, Dir.X, 0.f);

	auto& V = Out.RoadVerts[Section];
	auto& T = Out.RoadTris[Section];
	auto& N = Out.RoadNormals[Section];
	auto& U = Out.RoadUVs[Section];

	int32 Base = V.Num();
	V.Add(A - Perp * HalfW);
	V.Add(A + Perp * HalfW);
	V.Add(B - Perp * HalfW);
	V.Add(B + Perp * HalfW);
	N.Add(FVector::UpVector); N.Add(FVector::UpVector);
	N.Add(FVector::UpVector); N.Add(FVector::UpVector);
	float Len = FVector::Dist(A, B) / WidthCm;
	U.Add({0,0}); U.Add({1,0}); U.Add({0,Len}); U.Add({1,Len});
	T.Add(Base); T.Add(Base+1); T.Add(Base+2);
	T.Add(Base+1); T.Add(Base+3); T.Add(Base+2);

	// Curb strips (15cm raise, 30cm wide)
	for (int32 Side : {-1, 1})
	{
		int32 CB = V.Num();
		float S = (float)Side;
		V.Add(FVector((A - Perp * (S * HalfW)).X,           (A - Perp * (S * HalfW)).Y,           Z + 15.f));
		V.Add(FVector((A - Perp * (S * (HalfW + 30.f))).X,  (A - Perp * (S * (HalfW + 30.f))).Y,  Z + 15.f));
		V.Add(FVector((B - Perp * (S * HalfW)).X,           (B - Perp * (S * HalfW)).Y,           Z + 15.f));
		V.Add(FVector((B - Perp * (S * (HalfW + 30.f))).X,  (B - Perp * (S * (HalfW + 30.f))).Y,  Z + 15.f));
		N.Add(FVector::UpVector); N.Add(FVector::UpVector);
		N.Add(FVector::UpVector); N.Add(FVector::UpVector);
		U.Add({0,0}); U.Add({1,0}); U.Add({0,1}); U.Add({1,1});
		if (Side == -1) { T.Add(CB); T.Add(CB+1); T.Add(CB+2); T.Add(CB+1); T.Add(CB+3); T.Add(CB+2); }
		else            { T.Add(CB); T.Add(CB+2); T.Add(CB+1); T.Add(CB+1); T.Add(CB+2); T.Add(CB+3); }
	}
}

// ── Building placement for one block edge ────────────────────────────────────

void FProceduralCityBuilder::AddBlockBuildings(int32 BI, int32 BJ,
	FVector2D BLCm, FVector2D TRCm, float RoadHalfWidthCm,
	const FCityProfile& P, FChunkGeometry& Out)
{
	float Setback = RoadHalfWidthCm + 200.f; // 2m setback in cm
	float DepthCm = P.BuildingDepthM * 100.f;
	float CityRadCm = P.CityRadiusM * 100.f;

	// Inner extents (where buildings start, set back from road center)
	float InnerMinX = BLCm.X + Setback;
	float InnerMaxX = TRCm.X - Setback;
	float InnerMinY = BLCm.Y + Setback;
	float InnerMaxY = TRCm.Y - Setback;

	if (InnerMaxX - InnerMinX < 400.f || InnerMaxY - InnerMinY < 400.f) return;

	int32 EdgeSeed = BI * 10000 + BJ;

	// Fill 4 edges: bottom, top, left, right
	struct FEdge { FVector2D Origin, Along; float Length; int32 Axis; float FaceY; };
	TArray<FEdge> Edges = {
		{ {InnerMinX, InnerMinY}, {1,0}, InnerMaxX - InnerMinX, 0, InnerMinY + DepthCm * 0.5f },
		{ {InnerMinX, InnerMaxY}, {1,0}, InnerMaxX - InnerMinX, 0, InnerMaxY - DepthCm * 0.5f },
		{ {InnerMinX, InnerMinY}, {0,1}, InnerMaxY - InnerMinY, 1, InnerMinX + DepthCm * 0.5f },
		{ {InnerMaxX, InnerMinY}, {0,1}, InnerMaxY - InnerMinY, 1, InnerMaxX - DepthCm * 0.5f },
	};

	for (int32 E = 0; E < 4; E++)
	{
		const FEdge& Edge = Edges[E];
		float Pos = 0.f;
		int32 BldIdx = 0;

		while (Pos < Edge.Length - 400.f)
		{
			int32 Seed = (EdgeSeed * 100 + E * 10000 + BldIdx) ^ 0xDEAD;
			float BldW = DHashRange(Seed, P.BuildingWidthMinM * 100.f, P.BuildingWidthMaxM * 100.f);

			FVector2D AlongDir = Edge.Along;
			FVector2D CenterAlongCm = Edge.Origin + AlongDir * (Pos + BldW * 0.5f);
			FVector2D CenterCm = (E < 2)
				? FVector2D(CenterAlongCm.X, Edge.FaceY)
				: FVector2D(Edge.FaceY, CenterAlongCm.Y);

			// Clamp to city radius
			if (CenterCm.Size() < CityRadCm)
			{
				// Check landmark override
				float OverrideH = LandmarkHeightOverride(CenterCm, P);
				float HeightM = (OverrideH >= 0.f) ? OverrideH : SampleHeight(Seed ^ 0xF00D, P);

				if (HeightM > 0.f)
				{
					float HeightCm = HeightM * 100.f;
					FTransform T;
					T.SetLocation(FVector(CenterCm.X, CenterCm.Y, HeightCm * 0.5f));
					T.SetScale3D(FVector(BldW / 100.f, DepthCm / 100.f, HeightCm / 100.f));

					if (HeightCm < 2000.f)   // < 20m = low-rise
						Out.LowBuildingTransforms.Add(T);
					else
						Out.HighBuildingTransforms.Add(T);
				}
			}

			float Gap = DHashRange(Seed ^ 0xBEEF, 100.f, 300.f);
			Pos += BldW + Gap;
			BldIdx++;
		}
	}
}

// ── Grid / Organic layout ─────────────────────────────────────────────────────

void FProceduralCityBuilder::BuildGrid(int32 GX, int32 GY,
	const FCityProfile& P, FChunkGeometry& Out)
{
	const float ChunkM = ChunkSizeCm / 100.f;
	float MinX = GX * ChunkM;
	float MaxX = MinX + ChunkM;
	float MinY = GY * ChunkM;
	float MaxY = MinY + ChunkM;
	float RadM = P.CityRadiusM;

	// Only generate if chunk overlaps city radius
	FVector2D ChunkCenter((MinX + MaxX) * 0.5f, (MinY + MaxY) * 0.5f);
	if (ChunkCenter.Size() > RadM + ChunkM) return;

	float JitterScale = P.JitterPct * FMath::Min(P.BlockWM, P.BlockHM) * 0.3f;

	// ── Horizontal roads (constant X, run along Y) ──────────────────────────
	float PrimaryWidthH = P.RoadWidths.Primary;
	float ResWidthH     = P.RoadWidths.Residential;
	float PrimaryHalfH  = PrimaryWidthH * 0.5f;

	int32 iMin = FMath::FloorToInt(MinX / P.BlockHM) - 1;
	int32 iMax = FMath::CeilToInt (MaxX / P.BlockHM) + 1;

	for (int32 i = iMin; i <= iMax; i++)
	{
		float Jitter = DHashRange(i * 7 + 1337, -JitterScale, JitterScale) * 100.f;
		float RoadX  = i * P.BlockHM * 100.f + Jitter;
		if (RoadX < (MinX - 1.f) * 100.f || RoadX > (MaxX + 1.f) * 100.f) continue;
		if (FMath::Abs(RoadX * 0.01f) > RadM + ChunkM) continue;

		bool bPrimary = (P.MajorEveryNNarrow > 0) && (((i % P.MajorEveryNNarrow) + P.MajorEveryNNarrow) % P.MajorEveryNNarrow == 0);
		float Width   = bPrimary ? PrimaryWidthH : ResWidthH;
		ERoadType Type= bPrimary ? ERoadType::Primary : ERoadType::Residential;

		AddRoadSegment(Out,
			FVector2D(RoadX, MinY * 100.f - Width),
			FVector2D(RoadX, MaxY * 100.f + Width),
			Width, Type);
	}

	// ── Vertical roads (constant Y, run along X) ────────────────────────────
	float PrimaryWidthV = P.RoadWidths.Primary;
	float ResWidthV     = P.RoadWidths.Residential;

	int32 jMin = FMath::FloorToInt(MinY / P.BlockWM) - 1;
	int32 jMax = FMath::CeilToInt (MaxY / P.BlockWM) + 1;

	for (int32 j = jMin; j <= jMax; j++)
	{
		float Jitter = DHashRange(j * 13 + 7777, -JitterScale, JitterScale) * 100.f;
		float RoadY  = j * P.BlockWM * 100.f + Jitter;
		if (RoadY < (MinY - 1.f) * 100.f || RoadY > (MaxY + 1.f) * 100.f) continue;
		if (FMath::Abs(RoadY * 0.01f) > RadM + ChunkM) continue;

		bool bPrimary = (P.MajorEveryNWide > 0) && (((j % P.MajorEveryNWide) + P.MajorEveryNWide) % P.MajorEveryNWide == 0);
		float Width   = bPrimary ? PrimaryWidthV : ResWidthV;
		ERoadType Type= bPrimary ? ERoadType::Primary : ERoadType::Residential;

		AddRoadSegment(Out,
			FVector2D(MinX * 100.f - Width, RoadY),
			FVector2D(MaxX * 100.f + Width, RoadY),
			Width, Type);
	}

	// ── Buildings: fill blocks overlapping this chunk ───────────────────────
	for (int32 i = iMin; i <= iMax - 1; i++)
	for (int32 j = jMin; j <= jMax - 1; j++)
	{
		float BLX = i * P.BlockHM * 100.f;
		float TRX = (i + 1) * P.BlockHM * 100.f;
		float BLY = j * P.BlockWM * 100.f;
		float TRY = (j + 1) * P.BlockWM * 100.f;

		// Only place buildings if block center is within chunk and city
		FVector2D BlockCenter((BLX + TRX) * 0.5f, (BLY + TRY) * 0.5f);
		FVector2D BlockCenterM = BlockCenter * 0.01f;
		if (BlockCenterM.X < MinX || BlockCenterM.X >= MaxX) continue;
		if (BlockCenterM.Y < MinY || BlockCenterM.Y >= MaxY) continue;
		if (BlockCenterM.Size() > RadM) continue;

		float RoadHW = P.RoadWidths.Residential * 0.5f;
		AddBlockBuildings(i, j, {BLX, BLY}, {TRX, TRY}, RoadHW, P, Out);
	}
}

// ── Radial layout (Paris-style: rays from center + concentric rings) ─────────

void FProceduralCityBuilder::BuildRadial(int32 GX, int32 GY,
	const FCityProfile& P, FChunkGeometry& Out)
{
	const float ChunkM = ChunkSizeCm / 100.f;
	float MinXCm = GX * ChunkSizeCm;
	float MaxXCm = MinXCm + ChunkSizeCm;
	float MinYCm = GY * ChunkSizeCm;
	float MaxYCm = MinYCm + ChunkSizeCm;
	FVector2D ChunkCenter((MinXCm + MaxXCm) * 0.5f, (MinYCm + MaxYCm) * 0.5f);
	if (ChunkCenter.Size() * 0.01f > P.CityRadiusM + ChunkM) return;

	float RadiusCm   = P.CityRadiusM * 100.f;
	float RingSpacCm = P.RingSpacingM * 100.f;

	// Radial spokes
	for (int32 R = 0; R < P.RadialCount; R++)
	{
		float Angle = (float)R / P.RadialCount * 2.f * PI;
		FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
		AddRoadSegment(Out,
			FVector2D(0, 0),
			Dir * RadiusCm,
			P.RoadWidths.Primary, ERoadType::Primary);
	}

	// Concentric rings approximated as segments per chunk
	int32 NumRings = FMath::CeilToInt(P.CityRadiusM / P.RingSpacingM);
	for (int32 Ri = 1; Ri <= NumRings; Ri++)
	{
		float Ring = Ri * RingSpacCm;
		if (FVector2D::Distance(ChunkCenter, FVector2D::ZeroVector) > Ring + ChunkSizeCm * 1.5f) continue;
		if (FVector2D::Distance(ChunkCenter, FVector2D::ZeroVector) < Ring - ChunkSizeCm * 1.5f) continue;

		int32 Segments = FMath::Max(16, (int32)(Ring * 2.f * PI / (ChunkSizeCm * 0.5f)));
		bool bMajorRing = (Ri % 2 == 0);
		float Width = bMajorRing ? P.RoadWidths.Primary : P.RoadWidths.Residential;
		ERoadType Type = bMajorRing ? ERoadType::Primary : ERoadType::Residential;

		for (int32 S = 0; S < Segments; S++)
		{
			float A0 = (float)S       / Segments * 2.f * PI;
			float A1 = (float)(S + 1) / Segments * 2.f * PI;
			FVector2D P0(Ring * FMath::Cos(A0), Ring * FMath::Sin(A0));
			FVector2D P1(Ring * FMath::Cos(A1), Ring * FMath::Sin(A1));

			// Only add if segment touches chunk
			FVector2D Mid = (P0 + P1) * 0.5f;
			if (FMath::Abs(Mid.X - (MinXCm + ChunkSizeCm * 0.5f)) > ChunkSizeCm ||
			    FMath::Abs(Mid.Y - (MinYCm + ChunkSizeCm * 0.5f)) > ChunkSizeCm)
				continue;

			AddRoadSegment(Out, P0, P1, Width, Type);
		}
	}

	// Fill with a base grid too for buildings
	FCityProfile GridP = P;
	GridP.Layout = ELayoutType::Grid;
	BuildGrid(GX, GY, GridP, Out);
}

// ── Entry point ───────────────────────────────────────────────────────────────

void FProceduralCityBuilder::BuildChunk(int32 GX, int32 GY,
	const FCityProfile& Profile, FChunkGeometry& Out)
{
	Out.Key = FCityData::ChunkKey(GX, GY);

	switch (Profile.Layout)
	{
	case ELayoutType::Radial:
		BuildRadial(GX, GY, Profile, Out);
		break;
	case ELayoutType::Organic:
	case ELayoutType::Grid:
	default:
		BuildGrid(GX, GY, Profile, Out);
		break;
	}
}
