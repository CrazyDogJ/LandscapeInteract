// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LandscapeCaptureActor.generated.h"

UCLASS()
class LANDSCAPEINTERACT_API ALandscapeCaptureActor : public AActor
{
	GENERATED_BODY()

public:
	ALandscapeCaptureActor(const FObjectInitializer& ObjectInitializer);

	UPROPERTY()
	USceneComponent* SceneComponent = nullptr;
	
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "State")
	USceneCaptureComponent2D* SceneCaptureComponent2D = nullptr;
	
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "State", Transient)
	UMaterialInstanceDynamic* DrawMID = nullptr;
	
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "State")
	FVector2D MoveOffset = FVector2D(0.0f, 0.0f);
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Settings")
	UTextureRenderTarget2D* Capture = nullptr;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Settings")
	UTextureRenderTarget2D* Persistent = nullptr;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Settings")
	int RenderTargetSize = 1024;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Settings")
	float OrthoWidth = 4096.0f;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Settings")
	UMaterialInterface* PostProcessMaterial = nullptr;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Settings")
	UMaterialInterface* DrawToPersistentMaterial = nullptr;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Settings")
	UMaterialParameterCollection* MaterialParameterCollection = nullptr;
	
protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;
	
	UFUNCTION(BlueprintCallable)
	void UpdateOrthoWidth(const float InOrthoWidth);
	
private:
	void ApplyShowFlagSettings(USceneCaptureComponent2D* InSceneCapture2D) const;
	
	void UpdateCaptureLocation();
	
	void UpdateRenderTargets();
	
	void ClearRenderTargets();
	
	void UpdateDrawMID();
	
	FVector SnapToPixelWorldSize(const float PlayerX, const float PlayerY, const float PixelWorldSize) const;
	
	void MoveCapture();
	
	void DrawToPersistent();
};
