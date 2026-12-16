#include "BlockStoryChunkPreview.h"
#include "ProceduralMeshComponent.h"

ABlockStoryChunkPreview::ABlockStoryChunkPreview()
{
    PrimaryActorTick.bCanEverTick = false;
    PreviewMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ChunkPreviewMesh"));
    SetRootComponent(PreviewMesh);
    PreviewMesh->bUseAsyncCooking = true;
}

int32 ABlockStoryChunkPreview::HeightAt(int32 X, int32 Y) const
{
    // Deterministic integer hash shared as a documented prototype rule.
    uint32 H = static_cast<uint32>(X) * 0x8DA6B343u;
    H ^= static_cast<uint32>(Y) * 0xD8163841u;
    H ^= static_cast<uint32>(Seed) * 0xCB1AB31Fu;
    H ^= H >> 13; H *= 0x85EBCA6Bu; H ^= H >> 16;
    const int32 Noise = static_cast<int32>(H % 7u);
    return 3 + Noise;
}

void ABlockStoryChunkPreview::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (!PreviewMesh) return;

    PreviewMesh->ClearAllMeshSections();
    const int32 Cells = FMath::Max(1, VisibleChunksPerAxis) * FMath::Max(1, ChunkSize);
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
            Vertices.Add(FVector(X * CellSize, Y * CellSize, H * CellSize));
            UVs.Add(FVector2D(X, Y));
            const bool bCoast = H <= 5;
            Colors.Add(bCoast ? FColor(194, 166, 112) : FColor(75, 142, 73));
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
}
