// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TraversalComponent.generated.h"
#include "Components/StaticMeshComponent.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class TEMPLEFPS_API UTraversalComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UTraversalComponent();

	// Detect the wall in front of the character 
	AActor* DetectObstacle();

protected:
	// Called when the game starts

	

	virtual void BeginPlay() override;




	//find the top of the obstacle 
	void DetectTopSurface();

	//measure the height of the obstacle from the feet of the character 
	void CalculateObstacleHeight();

	// use this to measure whether the obstacle is short enough lenght wise not hieght wise to vault other wise literally just mantle it
	void DetectObstacleDepth();

	// Fnd a valid landing poiint 
	void DetectLandingSurface();

	// the player can fit along that path or area
	void ValidateClearance();

	// determine if we vault mantle do none of the above and so on
	void EvaluateTraversal();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	float DetectionDistance = 150.f;


	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	float MinimumObstacleHeight = 40.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	float MaximumVaultHeight = 110.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	float MaximumMantleHeight = 200.f;


	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	float MaximumVaultDepth = 100.f;




	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Traversal")
	bool DebubEnabled = true;

	

private:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UStaticMeshComponent* DetectedObstacle = nullptr;

};
