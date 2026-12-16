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
    uint32 H = static_cast<uint32>(X) * 0x8DA6B343u;
    H ^= static_cast<uint32>(Y) * 0xD8163841u;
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
    const int32 ShoreX = FMath::Clamp(Cells / 4, 1, Cells - 1);
    const int32 BeachWidth = FMath::Max(3, Cells / 10);
    const float SeaLevel = 3.25f * CellSize;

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
            const int32 H = HeightAt(X, Y);
            const bool bOceanFloor = X < ShoreX;
            const bool bBeach = X < ShoreX + BeachWidth;
            const float Z = bOceanFloor ? 0.0f : (bBeach ? 3.0f : static_cast<float>(H));
            Vertices.Add(FVector(X * CellSize, Y * CellSize, Z * CellSize));

            UVs.Add(FVector2D(static_cast<float>(X), static_cast<float>(Y)));
            const uint32 Hash = static_cast<uint32>(X) * 0x8DA6B343u ^
                                static_cast<uint32>(Y) * 0xD8163841u ^
                                static_cast<uint32>(Seed);
            if (bOceanFloor)
            {
                // Dark seabed remains visible below the separate water plane.
                Colors.Add(FColor(72, 79, 83));
            }
            else if (bBeach)
            {
                // A slightly darker wet-sand band sits immediately above the tide line.
                const bool bWetSand = X < ShoreX + FMath::Max(2, BeachWidth / 3);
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

    // Separate, non-colliding ocean surface above the lowered seabed.
    TArray<FVector> WaterVertices = {
        FVector(0.0f, 0.0f, SeaLevel),
        FVector(ShoreX * CellSize, 0.0f, SeaLevel),
        FVector(0.0f, Cells * CellSize, SeaLevel),
        FVector(ShoreX * CellSize, Cells * CellSize, SeaLevel)
    };
    TArray<int32> WaterTriangles = {0, 1, 3, 0, 3, 2};
    TArray<FVector2D> WaterUVs = {
        FVector2D(0.0f, 0.0f), FVector2D(ShoreX, 0.0f),
        FVector2D(0.0f, Cells), FVector2D(ShoreX, Cells)
    };
    TArray<FColor> WaterColors;
    WaterColors.Init(FColor(35, 112, 184, 210), 4);
    WaterMesh->CreateMeshSection(0, WaterVertices, WaterTriangles, TArray<FVector>(),
                                 WaterUVs, WaterColors, TArray<FProcMeshTangent>(), false);
    WaterMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
