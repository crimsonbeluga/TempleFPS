// Fill out your copyright notice in the Description page of Project Settings.

// ==================== Includes ====================

#include "TraversalComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "CollisionShape.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "DrawDebugHelpers.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"

// ==================== Logging ====================

DEFINE_LOG_CATEGORY(LogTraversal);

// ==================== Constructor ====================

// Sets default values for this component's properties
UTraversalComponent::UTraversalComponent()
{
    // Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
    // off to improve performance if you don't need them.
    PrimaryComponentTick.bCanEverTick = true;

    // ...
}

// ==================== Component Lifecycle ====================

// Called when the game starts
void UTraversalComponent::BeginPlay()
{
    Super::BeginPlay();
}

// Called every frame
void UTraversalComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

// ==================== Obstacle Detection ====================

bool UTraversalComponent::DetectObstacle(FHitResult& OutHit)
{
    AActor* Owner = GetOwner();

    if (!IsValid(Owner) || !GetWorld())
    {
        return false;
    }

    FVector StartLocation = Owner->GetActorLocation();

    FVector EndLocation = StartLocation
        + Owner->GetActorForwardVector() * DetectionDistance;

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(Owner);

    FCollisionShape Capsule = FCollisionShape::MakeCapsule(30.f, 60.f);

    bool bHit = GetWorld()->SweepSingleByChannel(
        OutHit,
        StartLocation,
        EndLocation,
        FQuat::Identity,
        ECC_GameTraceChannel3,
        Capsule,
        QueryParams
    );

    DrawDebugCapsule(
        GetWorld(),
        bHit ? OutHit.Location : EndLocation,
        Capsule.GetCapsuleHalfHeight(),
        Capsule.GetCapsuleRadius(),
        FQuat::Identity,
        bHit ? FColor::Green : FColor::Red,
        false,
        5.f
    );

    if (bHit)
    {
        UE_LOG(LogTemp, Warning, TEXT("Hit: %s"),
            *GetNameSafe(OutHit.GetActor()));
    }

    return bHit;
}

//find the top of the obstacle
bool UTraversalComponent::DetectTopSurface(const FHitResult& ObstacleHit, FHitResult& OutTopHit)
{
    // get the point of impact and the direction towarfs the object then move are starting position of the line trace 10 cm forward to ensure were
    // slightly inside the objexts horizontal foot print then move the start location 250 cm above thatin world space
    FVector StartLocation = ObstacleHit.ImpactPoint + GetOwner()->GetActorForwardVector() * 10.f + FVector(0.f, 0.f, 250.f);

    // make the end location of the trace go 50 centimeters past the surface of the object
    FVector EndLocation = StartLocation - FVector(0.f, 0.f, 300.f);

    FCollisionQueryParams QueryParams;

    //Ensure are trace does not hit are self
    QueryParams.AddIgnoredActor(GetOwner());

    // create the line trace single by channel and store the hit result in OutTopHit
    bool bHit = GetWorld()->LineTraceSingleByChannel(
        OutTopHit,
        StartLocation,
        EndLocation,
        ECC_GameTraceChannel3,
        QueryParams
    );

    DrawDebugLine(
        GetWorld(),
        StartLocation,
        EndLocation,
        bHit ? FColor::Green : FColor::Red,
        false,
        5.f
    );

    return bHit;
}

// ==================== Obstacle Measurement ====================

float UTraversalComponent::CalculateObstacleHeight(const FHitResult TopSurfaceHit)
{
    //cast the owner of this component as a character
    ACharacter* Character = Cast<ACharacter>(GetOwner());

    // if the character is not valid return
    if (!IsValid(Character))
    {
        UE_LOG(LogTraversal, Warning, TEXT("DetectTopSurface() | The Character were trying to get the capsule off of is not valid"))
            return -1.f;
    }

    // store a pointer to the capsule component on the character
    UCapsuleComponent* Capsule = Character->GetCapsuleComponent();

    // get the capsules z location and subtracte its scaled half height to get its bottom (the players feet position)
    float PlayerFeetZ = Capsule->GetComponentLocation().Z - Capsule->GetScaledCapsuleHalfHeight();

    // store a float that represents the obstacles top z by retrieve the z positon of the top surface hit impact point
    float ObstacleTopZ = TopSurfaceHit.ImpactPoint.Z;

    // calculate the height of the obstacle by taking the obstacle top z location and subtracting it from the player feet z location
    float ObstacleHeight = ObstacleTopZ - PlayerFeetZ;

    UE_LOG(LogTraversal, Log, TEXT("Obstacle Height: %.2f cm"),
        ObstacleHeight);

    // return obstacle height
    return ObstacleHeight;
}

// Measure the obstacle's depth by performing downward traces at increasing distances
// from the previously detected top surface.
float UTraversalComponent::DetectObstacleDepth(
    const FHitResult& TopSurfaceHit)
{
    // Retrieve the actor that owns this traversal component.
    AActor* Owner = GetOwner();

    // Verify that the owner and world are valid and that the trace spacing
    // is greater than zero to prevent an infinite loop.
    if (!IsValid(Owner) || !GetWorld() || DepthTraceSpacing <= 0.f)
    {
        // Return -1 to indicate that the depth detection failed.
        return -1.f;
    }

    // Retrieve the direction the character is facing so we can measure
    // the obstacle's depth in the intended direction of traversal.
    FVector ForwardDirection = Owner->GetActorForwardVector();

    // Create the collision query parameters for our downward traces.
    FCollisionQueryParams QueryParams;

    // Ignore the owner to prevent the traces from detecting our own character.
    QueryParams.AddIgnoredActor(Owner);

    // Store the last confirmed distance at which a valid obstacle surface was detected.
    float ObstacleDepth = 0.f;

    // Begin measuring at the first trace spacing interval.
    // Continue until we reach the maximum depth check distance.
    // Increase the distance by the trace spacing after each iteration.
    for (float Distance = DepthTraceSpacing;
        Distance <= MaxDepthCheckDistance;
        Distance += DepthTraceSpacing)
    {
        // Calculate the starting position of the downward trace.
        // Begin at the original top surface impact point.
        // Move forward by the current distance being checked.
        // Move 30 cm upward so the trace begins above the original surface elevation.
        FVector StartLocation =
            TopSurfaceHit.ImpactPoint
            + ForwardDirection * Distance
            + FVector(0.f, 0.f, 30.f);

        // Calculate the ending position by moving 60 cm downward.
        // This places the endpoint 30 cm below the original top surface elevation.
        FVector EndLocation =
            StartLocation - FVector(0.f, 0.f, 60.f);

        // Create a hit result to store the collision information for this trace.
        FHitResult DepthHit;

        // Perform a downward line trace using the custom Traversal collision channel.
        // Store the collision information in DepthHit and whether a blocking hit
        // occurred in bHit.
        bool bHit = GetWorld()->LineTraceSingleByChannel(
            DepthHit,
            StartLocation,
            EndLocation,
            ECC_GameTraceChannel3,
            QueryParams
        );

        // Verify that the trace successfully hit a surface without starting inside geometry.
        // Ensure the detected component is the same component hit by the original top surface trace.
        // Check that the surface normal's Z component is at least 0.7, where 1.0 represents
        // a flat, upward-facing surface, rejecting slopes steeper than approximately 45.6 degrees.
        // All four conditions must be satisfied for this to remain a valid obstacle surface.
        bool bSameObstacle =
            bHit
            && !DepthHit.bStartPenetrating
            && DepthHit.GetComponent() == TopSurfaceHit.GetComponent()
            && DepthHit.ImpactNormal.Z >= 0.7f;

        // Draw the downward trace for debugging purposes.
        DrawDebugLine(
            GetWorld(),                                  // World in which to draw.
            StartLocation,                               // Starting position of the debug line.
            EndLocation,                                 // Ending position of the debug line.
            bSameObstacle ? FColor::Green : FColor::Red,  // Green if valid, red if invalid.
            false,                                       // Do not make the line persistent.
            5.f                                          // Display the line for five seconds.
        );

        // If the trace no longer detects a valid surface belonging to the original
        // obstacle, assume we have reached the end of its continuous traversable surface.
        if (!bSameObstacle)
        {
            // Exit the loop immediately to stop performing additional traces.
            break;
        }

        // Update the confirmed obstacle depth to the current distance because
        // this trace successfully detected a valid surface on the original obstacle.
        ObstacleDepth = Distance;
    }

    // Log the last confirmed obstacle depth in centimeters, formatted to two decimal places.
    UE_LOG(LogTraversal, Log, TEXT("Detected Depth: %.2f cm"),
        ObstacleDepth);

    // Return the last confirmed distance from the original top surface impact point.
    // If every trace succeeded, the obstacle extends at least this far.
    return ObstacleDepth;
}


// ==================== Traversal Evaluation ====================


// ==================== Traversal Validation ====================

void UTraversalComponent::DetectLandingSurface()
{

}

void UTraversalComponent::ValidateClearance()
{

}

// ==================== Public Traversal Interface ====================

bool UTraversalComponent::CanTraverse()
{
    // perform a sphere sweep to see if we detected a traversable obstacle
    FHitResult ObstacleHit;
    FHitResult TopSurfaceHit;

    if (!DetectObstacle(ObstacleHit))
    {
        UE_LOG(LogTraversal, Warning, TEXT("CanTraverse() | No Detected Obstacle"));
        return false;
    }

    if (!DetectTopSurface(ObstacleHit, TopSurfaceHit))
    {
        UE_LOG(LogTraversal, Warning, TEXT("CanTraverse() | No Top Surface Detected On Object hit"));
        return false;
    }

    float ObstacleHeight = CalculateObstacleHeight(TopSurfaceHit);

    float ObstacleDepth = DetectObstacleDepth(TopSurfaceHit);
     




    if (ObstacleHeight <= MaximumMantleHeight || ObstacleHeight > MaximumVaultHeight || validlandingsurface || validclearance)
    {
        return true;
    }
    else if (ObstacleHeight <= MaximumVaultHeight || ObstacleHeight <= MinimumObstacleHeight)
    {
        return true;
    }


    return false 


    /*

    DetectObstacle()

    DetectTopSurface()

    CalculateObstacleHeight()

    DetectObstacleDepth()

    EvaluateTraversal()

    DetectLandingSurface()

    ValidateClearance()

    */
}