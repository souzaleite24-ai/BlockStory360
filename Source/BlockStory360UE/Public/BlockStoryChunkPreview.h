#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BlockStoryChunkPreview.generated.h"

UCLASS()
class BLOCKSTORY360UE_API ABlockStoryChunkPreview : public AActor
{
    GENERATED_BODY()

public:
    ABlockStoryChunkPreview();

    UPROPERTY(EditAnywhere, Category="BlockStory360|World", meta=(ClampMin="1", ClampMax="8"))
    int32 VisibleChunksPerAxis = 3;

    UPROPERTY(EditAnywhere, Category="BlockStory360|World", meta=(ClampMin="1"))
    int32 ChunkSize = 32;

    UPROPERTY(EditAnywhere, Category="BlockStory360|World")
    int32 Seed = 360;

    // Region origin in global voxel-cell coordinates. Adjacent regions must use
    // origins separated by VisibleChunksPerAxis * ChunkSize cells.
    UPROPERTY(EditAnywhere, Category="BlockStory360|Streaming")
    int32 WorldCellOriginX = 0;

    UPROPERTY(EditAnywhere, Category="BlockStory360|Streaming")
    int32 WorldCellOriginY = 0;

    UPROPERTY(EditAnywhere, Category="BlockStory360|World", meta=(ClampMin="10.0"))
    float CellSize = 100.0f;

protected:
    virtual void OnConstruction(const FTransform& Transform) override;

private:
    UPROPERTY(Transient)
    TObjectPtr<class UProceduralMeshComponent> PreviewMesh;

    UPROPERTY(Transient)
    TObjectPtr<class UProceduralMeshComponent> WaterMesh;

    int32 HeightAt(int32 X, int32 Y) const;
};
