#include "BlockStoryChunkPreview.h"
#include "ProceduralMeshComponent.h"

ABlockStoryChunkPreview::ABlockStoryChunkPreview()
{
    PrimaryActorTick.bCanEverTick = false;
    PreviewMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ChunkPreviewMesh"));
    SetRootComponent(PreviewMesh);
    PreviewMesh->bUseAsyncCooking = true;

    WaterMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("WaterPreviewMesh"));
    WaterMesh->SetupAttachment(RootComponent);
    WaterMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

int32 ABlockStoryChunkPreview::HeightAt(int32 X, int32 Y) const
{
    const int32 GlobalX = X + WorldCellOriginX;
    const int32 GlobalY = Y + WorldCellOriginY;
    uint32 H = static_cast<uint32>(GlobalX) * 0x8DA6B343u;
    H ^= static_cast<uint32>(GlobalY) * 0xD8163841u;
    H ^= static_cast<uint32>(Seed) * 0xCB1AB31Fu;
    H ^= H >> 13; H *= 0x85EBCA6Bu; H ^= H >> 16;
    const int32 Noise = static_cast<int32>(H % 7u);
    return 4 + Noise;
}

void ABlockStoryChunkPreview::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (!PreviewMesh || !WaterMesh) return;

    PreviewMesh->ClearAllMeshSections();
    WaterMesh->ClearAllMeshSections();

    const int32 Cells = FMath::Max(1, VisibleChunksPerAxis) * FMath::Max(1, ChunkSize);
    // World plan is 8 km wide with the ocean on the western edge.
    // 250 logical 32 m cells span 8 km; keep the shoreline fixed in world space.
    const int32 WorldCellsAcross = FMath::Max(1, FMath::RoundToInt(8000.0f / 32.0f));
    const int32 BaseShoreGlobalX = WorldCellsAcross / 4;
    const int32 BeachWidth = 3;
    const float SeaLevel = 3.25f * CellSize;

    // Deterministic shoreline variation: broad bends plus small seeded irregularities.
    // The same row function is used by terrain and water so their edges stay aligned.
    const auto ShoreAt = [this, BaseShoreGlobalX](int32 LocalY) -> int32
    {
        const int32 GlobalY = LocalY + WorldCellOriginY;
        const float BroadBend = FMath::Sin(static_cast<float>(GlobalY) * 0.075f) * 8.0f;
        uint32 RowHash = static_cast<uint32>(GlobalY) * 0x9E3779B9u ^
                         static_cast<uint32>(Seed) * 0x85EBCA6Bu;
        RowHash ^= RowHash >> 16;
        const int32 FineBend = static_cast<int32>(RowHash % 5u) - 2;
        const int32 GlobalShoreX = BaseShoreGlobalX + FMath::RoundToInt(BroadBend) + FineBend;
        return GlobalShoreX - WorldCellOriginX;
    };

    TArray<FVector> Vertices;
    TArray<int32> Triangles;
    TArray<FVector> Normals;
    TArray<FVector2D> UVs;
    TArray<FColor> Colors;
    TArray<FProcMeshTangent> Tangents;
    Vertices.Reserve((Cells + 1) * (Cells + 1));

    for (int32 Y = 0; Y <= Cells; ++Y)
    {
        for (int32 X = 0; X <= Cells; ++X)
        {
            const int32 GlobalX = X + WorldCellOriginX;
            const int32 GlobalY = Y + WorldCellOriginY;
            const int32 H = HeightAt(X, Y);
            const int32 RowShoreX = ShoreAt(Y);
            const bool bOceanFloor = X < RowShoreX;
            const bool bBeach = X >= RowShoreX && X < RowShoreX + BeachWidth;
            const float Z = bOceanFloor ? 0.0f : (bBeach ? 3.0f : static_cast<float>(H));
            Vertices.Add(FVector(X * CellSize, Y * CellSize, Z * CellSize));

            UVs.Add(FVector2D(static_cast<float>(X), static_cast<float>(Y)));
            const uint32 Hash = static_cast<uint32>(GlobalX) * 0x8DA6B343u ^
                                static_cast<uint32>(GlobalY) * 0xD8163841u ^
                                static_cast<uint32>(Seed);
            if (bOceanFloor)
            {
                // Dark seabed remains visible below the separate water plane.
                Colors.Add(FColor(72, 79, 83));
            }
            else if (bBeach)
            {
                // A slightly darker wet-sand band sits immediately above the tide line.
                const bool bWetSand = X < RowShoreX + FMath::Max(1, BeachWidth / 3);
                Colors.Add(bWetSand ? FColor(177, 151, 105) : FColor(211, 184, 128));
            }
            else if (H >= 9 || ((Hash >> 5) & 15u) == 0u)
            {
                Colors.Add(FColor(112, 116, 120)); // rocky outcrops and high ground
            }
            else if ((Hash & 7u) == 0u)
            {
                Colors.Add(FColor(126, 83, 51)); // exposed dirt patches
            }
            else
            {
                // Small deterministic variation prevents the grassland from looking flat.
                const uint8 Green = static_cast<uint8>(137u + ((Hash >> 8) & 15u));
                Colors.Add(FColor(68, Green, 65));
            }
        }
    }

    for (int32 Y = 0; Y < Cells; ++Y)
    {
        for (int32 X = 0; X < Cells; ++X)
        {
            const int32 A = Y * (Cells + 1) + X;
            const int32 B = A + 1;
            const int32 C = A + Cells + 1;
            const int32 D = C + 1;
            Triangles.Append({A, B, D, A, D, C});
        }
    }

    PreviewMesh->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, true);
    PreviewMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

    // Separate non-colliding ocean surface follows the same irregular shoreline.
    TArray<FVector> WaterVertices;
    TArray<int32> WaterTriangles;
    TArray<FVector2D> WaterUVs;
    TArray<FColor> WaterColors;
    WaterVertices.Reserve((Cells + 1) * 2);
    WaterUVs.Reserve((Cells + 1) * 2);
    WaterColors.Init(FColor(35, 112, 184, 210), (Cells + 1) * 2);

    for (int32 Y = 0; Y <= Cells; ++Y)
    {
        const float WorldY = Y * CellSize;
        const int32 RowShoreX = FMath::Clamp(ShoreAt(Y), 0, Cells);
        WaterVertices.Add(FVector(0.0f, WorldY, SeaLevel));
        WaterVertices.Add(FVector(RowShoreX * CellSize, WorldY, SeaLevel));
        WaterUVs.Add(FVector2D(static_cast<float>(WorldCellOriginX), static_cast<float>(Y + WorldCellOriginY)));
        WaterUVs.Add(FVector2D(static_cast<float>(WorldCellOriginX + RowShoreX), static_cast<float>(Y + WorldCellOriginY)));
    }

    for (int32 Y = 0; Y < Cells; ++Y)
    {
        const int32 L0 = Y * 2;
        const int32 R0 = L0 + 1;
        const int32 L1 = L0 + 2;
        const int32 R1 = L0 + 3;
        WaterTriangles.Append({L0, R0, R1, L0, R1, L1});
    }

    WaterMesh->CreateMeshSection(0, WaterVertices, WaterTriangles, TArray<FVector>(),
                                 WaterUVs, WaterColors, TArray<FProcMeshTangent>(), false);
    WaterMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
