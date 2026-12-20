// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

// ==================== Includes ====================

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TraversalComponent.generated.h"
#include "Components/StaticMeshComponent.h"

// ==================== Logging ====================

DECLARE_LOG_CATEGORY_EXTERN(LogTraversal, Log, All);

// ==================== Traversal Component ====================

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TEMPLEFPS_API UTraversalComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	// ==================== Constructor ====================

	// Sets default values for this component's properties
	UTraversalComponent();

	// ==================== Public Traversal Interface ====================

	// Detect the wall in front of the character
	bool CanTraverse();

protected:

	// ==================== Component Lifecycle ====================

	// Called when the game starts
	virtual void BeginPlay() override;

	// ==================== Obstacle Detection ====================

	bool DetectObstacle(FHitResult& OutHit);

	//find the top of the obstacle
	bool DetectTopSurface(const FHitResult& ObstacleHit, FHitResult& OutTopHit);

	// ==================== Obstacle Measurement ====================

	//measure the height of the obstacle from the feet of the character
	float CalculateObstacleHeight(const FHitResult TopSurfaceHit);

	// use this to measure whether the obstacle is short enough lenght wise not hieght wise to vault other wise literally just mantle it
	float DetectObstacleDepth(const FHitResult& TopSurfaceHit);

	// ==================== Traversal Validation ====================

	// Fnd a valid landing poiint
	void DetectLandingSurface();

	// the player can fit along that path or area
	void ValidateClearance();

	// ==================== Traversal Evaluation ====================


	// ==================== Detection Settings ====================

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	float DetectionDistance = 150.f;

	// ==================== Traversal Height Settings ====================

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	float MinimumObstacleHeight = 40.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	float MaximumVaultHeight = 110.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	float MaximumMantleHeight = 200.f;

	// ==================== Traversal Depth Settings ====================

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	float MaximumVaultDepth = 100.f;

	// Distance Between Each Downward Trace
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	float DepthTraceSpacing = 10.f;

	//Maximum Distance Were Willing To Investigate
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	float MaxDepthCheckDistance = 200.f;

	// ==================== Debug Settings ====================

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	bool DebubEnabled = true;

private:

	// ==================== Component Lifecycle ====================

	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ==================== Runtime Data ====================

	UStaticMeshComponent* DetectedObstacle = nullptr;

};