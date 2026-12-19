// Fill out your copyright notice in the Description page of Project Settings.


#include "TraversalComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "CollisionShape.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "DrawDebugHelpers.h"
#include "Kismet/KismetSystemLibrary.h"

// Sets default values for this component's properties
UTraversalComponent::UTraversalComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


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


AActor* UTraversalComponent::DetectObstacle()
{
    AActor* Owner = GetOwner();

    if (!Owner || !GetWorld())
    {
        return false;
    }

    FVector StartLocation = Owner->GetActorLocation();

    FVector EndLocation = StartLocation + Owner->GetActorForwardVector() * DetectionDistance;

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(Owner);

    FHitResult HitResult;

    FCollisionShape Capsule = FCollisionShape::MakeCapsule(30.f, 60.f);

    bool bHit = GetWorld()->SweepSingleByChannel(
        HitResult,
        StartLocation,
        EndLocation,
        FQuat::Identity,
        ECC_Visibility,
        Capsule,
        QueryParams
    );

    DrawDebugCapsule(
        GetWorld(),
        bHit ? HitResult.Location : EndLocation,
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
            *GetNameSafe(HitResult.GetActor()));

        return HitResult.GetActor();
    }

    return nullptr;
}