
// Fill out your copyright notice in the Description page of Project Settings.

// StaticMeshComponent.h --> access the mesh component and its bounds
// PlayerController.h --> get the player's viewport and project positions on the screen
// PlayerCameraManager.h --> get the camera location and rotation
// World.h --> access the current world and its actors
// cfloat --> use FLT_MAX

#include "VRLODActor.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include <cfloat>

// Sets default values
AVRLODActor::AVRLODActor()
{
    // Set this actor to call Tick() every frame
    PrimaryActorTick.bCanEverTick = true;

    // Create the component belonging to this actor and set it as the root component
    MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    RootComponent = MeshComponent;
}

// Called when the game starts or when spawned
void AVRLODActor::BeginPlay()
{
    Super::BeginPlay();
}

// Called every frame
void AVRLODActor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    // Get the player controller
    APlayerController* PlayerController =
        GetWorld()->GetFirstPlayerController();

    // Check if the player controller and mesh component exist
    if (!PlayerController || !MeshComponent)
    {
        return;
    }

    // Get the viewport dimensions
    int32 ViewportWidth, ViewportHeight;

    PlayerController->GetViewportSize(ViewportWidth, ViewportHeight);

    if (ViewportWidth <= 0 || ViewportHeight <= 0)
    {
        return;
    }

    // Get the mesh component's world-space bounds
    FVector BoundsOrigin = MeshComponent->Bounds.Origin;
    FVector BoundsExtent = MeshComponent->Bounds.BoxExtent;

    // Get the camera's position and forward direction
    APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager;

    if (!CameraManager)
    {
        return;
    }

    FVector CameraLocation = CameraManager->GetCameraLocation();
    FVector CameraForward = CameraManager->GetCameraRotation().Vector();

    // Calculate the 8 corners of the bounding box
    FVector Corners[8];

    for (int32 i = 0; i < 8; i++)
    {
        Corners[i] = BoundsOrigin + FVector(
            (i & 1 ? BoundsExtent.X : -BoundsExtent.X),
            (i & 2 ? BoundsExtent.Y : -BoundsExtent.Y),
            (i & 4 ? BoundsExtent.Z : -BoundsExtent.Z)
        );
    }

    // Store the depth of each corner relative to the camera's forward direction
    float CornerDepths[8];

    for (int32 i = 0; i < 8; i++)
    {
        FVector ToCorner = Corners[i] - CameraLocation;

        CornerDepths[i] = FVector::DotProduct(
            ToCorner, CameraForward);
    }

    // Define a small positive distance in front of the camera
    const float NearClipDepth = 1.0f;

    // Store the points that will be projected onto the screen
    FVector PointsToProject[20];
    int32 PointCount = 0;

    // Add the original corners that are in front of the near plane
    for (int32 i = 0; i < 8; i++)
    {
        if (CornerDepths[i] >= NearClipDepth)
        {
            PointsToProject[PointCount++] = Corners[i];
        }
    }

    // Check the 12 edges of the bounding box for intersections
    for (int32 i = 0; i < 8; i++)
    {
        // Each corner has three edges, one along each axis
        for (int32 Axis = 0; Axis < 3; Axis++)
        {
            int32 Bit = 1 << Axis;

            // Process each edge only once
            if ((i & Bit) == 0)
            {
                int32 j = i | Bit;

                float DepthA = CornerDepths[i];
                float DepthB = CornerDepths[j];

                // Check whether the edge crosses the near plane
                if ((DepthA < NearClipDepth && DepthB > NearClipDepth) ||
                    (DepthB < NearClipDepth && DepthA > NearClipDepth))
                {
                    // Calculate the intersection point
                    float T = (NearClipDepth - DepthA) / (DepthB - DepthA);

                    FVector Intersection = FMath::Lerp(
                        Corners[i], Corners[j], T);

                    PointsToProject[PointCount++] = Intersection;
                }
            }
        }
    }

    // Stop if the entire bounding box is behind the near plane
    if (PointCount == 0)
    {
        return;
    }

    // Project the collected points onto 2D screen space
    FVector2D ScreenCorners[20];

    // Track which points were successfully projected
    bool bCornerProjected[20] = {};

    for (int32 i = 0; i < PointCount; i++)
    {
        FVector2D ScreenPosition;

        bool bProjected =
            PlayerController->ProjectWorldLocationToScreen(
                PointsToProject[i], ScreenPosition);

        if (bProjected)
        {
            ScreenCorners[i] = ScreenPosition;
            bCornerProjected[i] = true;
        }
    }

    // Initialize the screen-space bounding rectangle
    float MinX = FLT_MAX;
    float MinY = FLT_MAX;
    float MaxX = -FLT_MAX;
    float MaxY = -FLT_MAX;

    bool bHasProjectedCorner = false;

    // Find the minimum and maximum screen coordinates
    for (int32 i = 0; i < PointCount; i++)
    {
        if (bCornerProjected[i])
        {
            MinX = FMath::Min(MinX, ScreenCorners[i].X);
            MinY = FMath::Min(MinY, ScreenCorners[i].Y);
            MaxX = FMath::Max(MaxX, ScreenCorners[i].X);
            MaxY = FMath::Max(MaxY, ScreenCorners[i].Y);

            bHasProjectedCorner = true;
        }
    }

    // Stop if no points were successfully projected
    if (!bHasProjectedCorner)
    {
        return;
    }

    // Clip the rectangle to the viewport boundaries
    MinX = FMath::Clamp(MinX, 0.0f, (float)ViewportWidth);
    MinY = FMath::Clamp(MinY, 0.0f, (float)ViewportHeight);
    MaxX = FMath::Clamp(MaxX, 0.0f, (float)ViewportWidth);
    MaxY = FMath::Clamp(MaxY, 0.0f, (float)ViewportHeight);

    // Calculate the visible width and height of the object
    float VisibleWidth = MaxX - MinX;
    float VisibleHeight = MaxY - MinY;

    // Check whether the object has a visible area on the screen
    if (VisibleWidth <= 0.0f || VisibleHeight <= 0.0f)
    {
        return;
    }

    // Calculate the visible area of the object in screen space
    float VisibleArea = VisibleWidth * VisibleHeight;

    // Calculate the total area of the viewport
    float ViewportArea = (float)ViewportWidth * (float)ViewportHeight;

    // Calculate the object's screen space coverage as a percentage
    // of the total viewport area
    float ScreenSizeRatio = VisibleArea / ViewportArea;

    // Select the appropriate mesh based on the screen size ratio and thresholds
    UStaticMesh* DesiredMesh = nullptr;

    if (ScreenSizeRatio >= HighDetailThreshold)
    {
        DesiredMesh = HighDetailMesh;
    }
    else if (ScreenSizeRatio >= LowDetailThreshold)
    {
        DesiredMesh = MediumDetailMesh;
    }
    else
    {
        DesiredMesh = LowDetailMesh;
    }

    // Change the mesh only if the selected mesh is different
    if (DesiredMesh && MeshComponent->GetStaticMesh() != DesiredMesh)
    {
        MeshComponent->SetStaticMesh(DesiredMesh);
    }
}
