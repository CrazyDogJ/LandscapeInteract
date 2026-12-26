// Fill out your copyright notice in the Description page of Project Settings.

#include "LandscapeCaptureActor.h"

#include "Components/SceneCaptureComponent2D.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialParameterCollection.h"

#if ENGINE_MAJOR_VERSION == 5
#include "SceneView.h"
#include "SceneViewExtension.h"

namespace
{
	class FLandscapeCaptureViewExtension final : public ISceneViewExtension
	{
	public:
		virtual void SetupViewFamily(FSceneViewFamily& InViewFamily) override
		{
			// Keep rendering the capture, but skip it in FSkeletalMeshObject::UpdateMinDesiredLODLevel.
			InViewFamily.SetIsInFocus(false);
		}
	};
}
#endif

ALandscapeCaptureActor::ALandscapeCaptureActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	
	SceneComponent = CreateDefaultSubobject<USceneComponent>("Root");
	SetRootComponent(SceneComponent);
	
	SceneCaptureComponent2D = CreateDefaultSubobject<USceneCaptureComponent2D>("SceneCaptureComponent2D");
	SceneCaptureComponent2D->SetupAttachment(SceneComponent);
	SceneCaptureComponent2D->ProjectionType = ECameraProjectionMode::Orthographic;
#if ENGINE_MAJOR_VERSION == 5
	SceneCaptureComponent2D->bAutoCalculateOrthoPlanes = false;
#endif
	SceneCaptureComponent2D->CaptureSource = SCS_FinalColorLDR;
	SceneCaptureComponent2D->SetRelativeRotation(FRotator(90.0f, 90.0f, 0.0f));
	
	ApplyShowFlagSettings(SceneCaptureComponent2D);
	
#if ENGINE_MAJOR_VERSION == 5
	SceneCaptureComponent2D->bMainViewFamily = true;

	// SceneViewExtensions stores weak references. Share one stateless extension across landscape captures.
	static const TSharedRef<ISceneViewExtension, ESPMode::ThreadSafe> CaptureViewExtension =
		MakeShared<FLandscapeCaptureViewExtension, ESPMode::ThreadSafe>();
	SceneCaptureComponent2D->SceneViewExtensions.Add(CaptureViewExtension);
#endif
}

void ALandscapeCaptureActor::ApplyShowFlagSettings(USceneCaptureComponent2D* InSceneCapture2D) const
{
	if (InSceneCapture2D)
	{
		TArray<FEngineShowFlagsSetting> Settings;
 
		auto AddFlag = [&Settings](const TCHAR* Name, bool bEnabled)
		{
			FEngineShowFlagsSetting S;
			S.ShowFlagName = Name;   // 内部名称，不是编辑器显示的本地化名称
			S.Enabled      = bEnabled;
			Settings.Add(S);
		};
 
		AddFlag(TEXT("BSP"),false);
		AddFlag(TEXT("Cloud"),false);
		AddFlag(TEXT("Translucency"),false);
		AddFlag(TEXT("Landscape"),false);
		AddFlag(TEXT("Atmosphere"),false);
		AddFlag(TEXT("AntiAliasing"),false);
		AddFlag(TEXT("Particles"),false);
		AddFlag(TEXT("Decals"),false);
		AddFlag(TEXT("Fog"),false);
		
		AddFlag(TEXT("Paper2DSprites"),false);
		AddFlag(TEXT("AllowPrimitiveAlphaHoldout"),false);
		AddFlag(TEXT("DeferredLighting"),false);
		AddFlag(TEXT("DeferredAtmospherePass"),false);
		AddFlag(TEXT("TextRender"),false);
		AddFlag(TEXT("InstancedGrass"),false);
		
		AddFlag(TEXT("LocalExposure"),false);
		AddFlag(TEXT("Bloom"),false);
		AddFlag(TEXT("EyeAdaptation"),false);
		AddFlag(TEXT("Tonemapper"),false);
		AddFlag(TEXT("ToneCurve"),false);
		AddFlag(TEXT("LensDistortion"),false);
		
		AddFlag(TEXT("SkyLighting"),false);
		
		AddFlag(TEXT("DynamicShadows"),false);
		AddFlag(TEXT("AmbientOcclusion"),false);
		
		AddFlag(TEXT("AmbientCubemap"),false);
		AddFlag(TEXT("DistanceFieldAO"),false);
		AddFlag(TEXT("LightFunctions"),false);
		AddFlag(TEXT("LightShafts"),false);
		AddFlag(TEXT("ReflectionEnvironment"),false);
		AddFlag(TEXT("ScreenSpaceReflections"),false);
		AddFlag(TEXT("TexturedLightProfiles"),false);
		AddFlag(TEXT("VolumetricFog"),false);
 
		AddFlag(TEXT("Game"),false);
		AddFlag(TEXT("Lighting"),false);
		
#if ENGINE_MAJOR_VERSION == 4
		InSceneCapture2D->ShowFlagSettings = Settings;
#else
		InSceneCapture2D->SetShowFlagSettings(Settings);
#endif
	}
}

void ALandscapeCaptureActor::UpdateCaptureLocation()
{
	if (MaterialParameterCollection)
	{
		UKismetMaterialLibrary::SetVectorParameterValue(this, MaterialParameterCollection, 
			"CaptureLocation", FLinearColor(GetActorLocation()));
		UKismetMaterialLibrary::SetScalarParameterValue(this, MaterialParameterCollection, 
			"Z", GetActorLocation().Z);
	}
}

void ALandscapeCaptureActor::UpdateOrthoWidth(const float InOrthoWidth)
{
	if (SceneCaptureComponent2D)
	{
		SceneCaptureComponent2D->OrthoWidth = OrthoWidth;
	}

	if (MaterialParameterCollection)
	{
		UKismetMaterialLibrary::SetScalarParameterValue(this, MaterialParameterCollection, 
			"CaptureSize", OrthoWidth);
	}
}

void ALandscapeCaptureActor::UpdateRenderTargets()
{
	if (Capture)
	{
		if (Capture->SizeX != RenderTargetSize || Capture->SizeY != RenderTargetSize)
		{
			Capture->SizeX = RenderTargetSize;
			Capture->SizeY = RenderTargetSize;
		}
	}

	if (Persistent)
	{
		if (Persistent->SizeX != RenderTargetSize || Persistent->SizeY != RenderTargetSize)
		{
			Persistent->SizeX = RenderTargetSize;
			Persistent->SizeY = RenderTargetSize;
		}
	}
}

void ALandscapeCaptureActor::ClearRenderTargets()
{
	if (Capture)
	{
		UKismetRenderingLibrary::ClearRenderTarget2D(this, Capture);
	}

	if (Persistent)
	{
		UKismetRenderingLibrary::ClearRenderTarget2D(this, Persistent);
	}
}

void ALandscapeCaptureActor::UpdateDrawMID()
{
	if (!DrawMID)
	{
		DrawMID = UKismetMaterialLibrary::CreateDynamicMaterialInstance(this, DrawToPersistentMaterial);
	}
}

FVector ALandscapeCaptureActor::SnapToPixelWorldSize(const float PlayerX, const float PlayerY,
	const float PixelWorldSize) const
{
	return (FVector(FMath::FloorToDouble(PlayerX / PixelWorldSize),
					FMath::FloorToDouble(PlayerY / PixelWorldSize),
					0.0) + 0.5) * PixelWorldSize;
}

void ALandscapeCaptureActor::MoveCapture()
{
	if (const auto CamMan = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		const auto CamLoc = CamMan->GetCameraLocation();
		const float PixelWorldSize = FMath::Square(OrthoWidth) / FMath::Square(RenderTargetSize);
		const auto Snapped = SnapToPixelWorldSize(CamLoc.X, CamLoc.Y, PixelWorldSize);
		const auto SnappedOffset = Snapped - GetActorLocation();
		MoveOffset = FVector2D(SnappedOffset.X, SnappedOffset.Y);
		AddActorWorldOffset(FVector(MoveOffset, 0));
		UpdateCaptureLocation();
	}
}

void ALandscapeCaptureActor::DrawToPersistent()
{
	if (DrawMID)
	{
		const FVector2D OffsetScaled = MoveOffset / OrthoWidth;
		const FLinearColor Offset = FLinearColor(OffsetScaled.X, OffsetScaled.Y, 0, 1);
		DrawMID->SetVectorParameterValue("Offset", Offset);
		
		UKismetRenderingLibrary::DrawMaterialToRenderTarget(this, Persistent, DrawMID);
	}
}

void ALandscapeCaptureActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	
	if (SceneCaptureComponent2D)
	{
		SceneCaptureComponent2D->OrthoWidth = OrthoWidth;
		SceneCaptureComponent2D->PostProcessSettings.WeightedBlendables.Array = {FWeightedBlendable(1.0, PostProcessMaterial)};
		SceneCaptureComponent2D->TextureTarget = Capture;
	}
}

void ALandscapeCaptureActor::BeginPlay()
{
	Super::BeginPlay();
	
	UpdateOrthoWidth(OrthoWidth);
	UpdateDrawMID();
	UpdateRenderTargets();
	ClearRenderTargets();
}

void ALandscapeCaptureActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	MoveCapture();
	DrawToPersistent();
}
