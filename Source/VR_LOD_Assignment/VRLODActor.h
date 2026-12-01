
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "VRLODActor.generated.h"


UCLASS(Blueprintable)
class VR_LOD_ASSIGNMENT_API AVRLODActor : public AActor
{
    GENERATED_BODY()

public:
    AVRLODActor();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LOD")
    TObjectPtr<UStaticMeshComponent> MeshComponent;

	//Add thee meshs references: High Medium and Low

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LOD")
    TObjectPtr<UStaticMesh> HighDetailMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LOD")
    TObjectPtr<UStaticMesh> MediumDetailMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LOD")
    TObjectPtr<UStaticMesh> LowDetailMesh;

    // Add the treshhold variable 

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LOD")
    float HighDetailThreshold = 0.3f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LOD")
    float LowDetailThreshold = 0.1f;
protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;
};

