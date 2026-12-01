// Somnigraph - Actividad 1 (Steering Behaviors)

#include "Jugador/SomniPlayerController.h"

#include "SomniTypes.h"
#include "Agentes/SomniCoreNPC.h"
#include "Gameplay/SomniGameMode.h"
#include "Gameplay/SomniGoalAltar.h"
#include "UI/SomniHUDWidget.h"
#include "Agentes/SomniHunterAI.h"
#include "Jugador/SomniOverheadCamera.h"

#include "Blueprint/UserWidget.h"
#include "DrawDebugHelpers.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace
{
	/** Actores con este tag (p. ej. la copa del cerezo gigante) se ocultan mientras la cámara cenital está activa. */
	const FName HideInOverheadTag(TEXT("HideInOverhead"));

	void SetHideInOverheadActorsHidden(UWorld* World, bool bHidden)
	{
		if (!World)
		{
			return;
		}

		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (It->ActorHasTag(HideInOverheadTag))
			{
				It->SetActorHiddenInGame(bHidden);
			}
		}
	}
}

ASomniPlayerController::ASomniPlayerController()
{
	HUDWidgetClass = USomniHUDWidget::StaticClass();
}

void ASomniPlayerController::BeginPlay()
{
	Super::BeginPlay(); // ejecuta también el BeginPlay del Blueprint del template

	if (!IsLocalController())
	{
		return;
	}

	// Igual que el template: esperar un frame a que el subsistema de Enhanced Input esté listo.
	GetWorldTimerManager().SetTimerForNextTick(this, &ASomniPlayerController::AddSomniMappingContexts);

	// HUD solo en niveles de Somnigraph (con Núcleo): el nivel del template queda como estaba.
	const ASomniGameMode* GameMode = ASomniGameMode::Get(this);
	if (GameMode && GameMode->GetCore() && HUDWidgetClass)
	{
		HUDWidget = CreateWidget<USomniHUDWidget>(this, HUDWidgetClass);
		if (HUDWidget)
		{
			HUDWidget->AddToViewport(0);
		}
	}
}

void ASomniPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (bCreateMissingInputAtRuntime)
	{
		CreateFallbackInput();
	}

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EnhancedInput)
	{
		UE_LOG(LogSomni, Warning, TEXT("SomniPlayerController: el InputComponent no es de Enhanced Input."));
		return;
	}

	auto Bind = [this, EnhancedInput](const UInputAction* Action, void (ASomniPlayerController::*Handler)())
	{
		if (Action)
		{
			EnhancedInput->BindAction(Action, ETriggerEvent::Started, this, Handler);
		}
	};

	Bind(AbsorbAction, &ASomniPlayerController::OnAbsorbPressed);
	Bind(ToggleHunterAction, &ASomniPlayerController::OnToggleHunterPressed);
	Bind(ToggleDebugAction, &ASomniPlayerController::OnToggleDebugPressed);
	Bind(ToggleCameraAction, &ASomniPlayerController::OnToggleCameraPressed);
	Bind(ResetRoundAction, &ASomniPlayerController::OnResetRoundPressed);
	Bind(SlowMotionAction, &ASomniPlayerController::OnSlowMotionPressed);
}

// ---------------------------------------------------------------------------- Input de respaldo

UInputAction* ASomniPlayerController::MakeFallbackAction(const TCHAR* Name, const FKey& Key)
{
	if (!FallbackMappingContext)
	{
		FallbackMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_SomniFallback"), RF_Transient);
	}

	UInputAction* Action = NewObject<UInputAction>(this, Name, RF_Transient);
	FallbackMappingContext->MapKey(Action, Key);
	UE_LOG(LogSomni, Log, TEXT("SomniPlayerController: %s no tenía asset; se usa una acción de respaldo en la tecla %s."), Name, *Key.ToString());
	return Action;
}

void ASomniPlayerController::CreateFallbackInput()
{
	if (!AbsorbAction)			{ AbsorbAction = MakeFallbackAction(TEXT("IA_Absorb_Fallback"), EKeys::F); }
	if (!ToggleHunterAction)	{ ToggleHunterAction = MakeFallbackAction(TEXT("IA_ToggleHunter_Fallback"), EKeys::P); }
	if (!ToggleDebugAction)		{ ToggleDebugAction = MakeFallbackAction(TEXT("IA_ToggleDebug_Fallback"), EKeys::G); }
	if (!ToggleCameraAction)	{ ToggleCameraAction = MakeFallbackAction(TEXT("IA_ToggleCamera_Fallback"), EKeys::C); }
	if (!ResetRoundAction)		{ ResetRoundAction = MakeFallbackAction(TEXT("IA_ResetRound_Fallback"), EKeys::R); }
	if (!SlowMotionAction)		{ SlowMotionAction = MakeFallbackAction(TEXT("IA_SlowMotion_Fallback"), EKeys::T); }
}

void ASomniPlayerController::AddSomniMappingContexts()
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Subsystem)
	{
		return;
	}

	if (SomniMappingContext)
	{
		Subsystem->AddMappingContext(SomniMappingContext, SomniMappingPriority);
	}
	if (FallbackMappingContext)
	{
		Subsystem->AddMappingContext(FallbackMappingContext, SomniMappingPriority);
	}
}

// ---------------------------------------------------------------------------- Acciones

void ASomniPlayerController::OnAbsorbPressed()
{
	ASomniGameMode* GameMode = ASomniGameMode::Get(this);
	ASomniCoreNPC* Core = GameMode ? GameMode->GetCore() : nullptr;
	if (!Core)
	{
		for (TActorIterator<ASomniCoreNPC> It(GetWorld()); It; ++It)
		{
			Core = *It;
			break;
		}
	}

	APawn* MyPawn = GetPawn();
	if (!Core || !MyPawn)
	{
		return;
	}

	if (!Core->TryAbsorb(MyPawn) && GameMode)
	{
		const float Distance = FVector::Dist2D(MyPawn->GetActorLocation(), Core->GetActorLocation());
		GameMode->ShowMessage(FString::Printf(TEXT("Demasiado lejos para absorber (%.0f / %.0f uu)"), Distance, Core->AbsorbRadius), 1.5f);
	}
}

void ASomniPlayerController::OnToggleHunterPressed()
{
	ASomniGameMode* GameMode = ASomniGameMode::Get(this);
	ASomniHunterAI* Hunter = GameMode ? GameMode->GetHunter() : nullptr;
	if (!Hunter)
	{
		for (TActorIterator<ASomniHunterAI> It(GetWorld()); It; ++It)
		{
			Hunter = *It;
			break;
		}
	}

	if (!Hunter)
	{
		if (GameMode)
		{
			GameMode->ShowMessage(TEXT("No hay Cazador en este nivel"));
		}
		return;
	}

	Hunter->SetHunting(!Hunter->IsHunting());
	if (GameMode)
	{
		GameMode->ShowMessage(Hunter->IsHunting() ? TEXT("Cazador ACTIVADO (P)") : TEXT("Cazador desactivado (P)"));
	}
}

void ASomniPlayerController::OnToggleDebugPressed()
{
	const bool bEnable = !SomniDebug::IsEnabled();
	if (ASomniGameMode* GameMode = ASomniGameMode::Get(this))
	{
		GameMode->SetDebugEnabled(bEnable);
		GameMode->ShowMessage(bEnable ? TEXT("Depuración visible (G)") : TEXT("Depuración oculta (G)"), 1.5f);
	}
	else
	{
		SomniDebug::SetEnabled(bEnable);
		if (!bEnable)
		{
			FlushPersistentDebugLines(GetWorld());
		}
	}
}

void ASomniPlayerController::OnToggleCameraPressed()
{
	ACameraActor* Camera = FindOrCreateOverheadCamera();
	if (!Camera)
	{
		return;
	}

	// En cenital el pawn sigue poseído: WASD lo sigue moviendo.
	bOverheadView = !bOverheadView;
	AActor* NewViewTarget = bOverheadView ? static_cast<AActor*>(Camera) : static_cast<AActor*>(GetPawn());
	SetViewTargetWithBlend(NewViewTarget, CameraBlendTime, VTBlend_Cubic);

	// Lo que tapa el patio desde arriba (tag HideInOverhead) solo se ve con la cámara del jugador.
	SetHideInOverheadActorsHidden(GetWorld(), bOverheadView);

	if (ASomniGameMode* GameMode = ASomniGameMode::Get(this))
	{
		GameMode->ShowMessage(bOverheadView ? TEXT("Cámara cenital (C)") : TEXT("Cámara del jugador (C)"), 1.5f);
	}
}

void ASomniPlayerController::OnResetRoundPressed()
{
	if (ASomniGameMode* GameMode = ASomniGameMode::Get(this))
	{
		GameMode->RestartRound();
	}
}

void ASomniPlayerController::OnSlowMotionPressed()
{
	bSlowMotion = !bSlowMotion;
	UGameplayStatics::SetGlobalTimeDilation(this, bSlowMotion ? SlowMotionTimeDilation : 1.f);

	if (ASomniGameMode* GameMode = ASomniGameMode::Get(this))
	{
		GameMode->ShowMessage(bSlowMotion ? FString::Printf(TEXT("Cámara lenta x%.1f (T)"), SlowMotionTimeDilation) : FString(TEXT("Velocidad normal (T)")), 1.5f);
	}
}

// ---------------------------------------------------------------------------- Cámara cenital

ACameraActor* ASomniPlayerController::FindOrCreateOverheadCamera()
{
	if (OverheadCamera)
	{
		return OverheadCamera;
	}

	for (TActorIterator<ASomniOverheadCamera> It(GetWorld()); It; ++It)
	{
		OverheadCamera = *It;
		return OverheadCamera;
	}

	// No hay ninguna en el nivel: se crea una encima del punto medio entre el Núcleo y el altar.
	FVector Center = GetPawn() ? GetPawn()->GetActorLocation() : FVector::ZeroVector;
	if (const ASomniGameMode* GameMode = ASomniGameMode::Get(this))
	{
		const ASomniCoreNPC* Core = GameMode->GetCore();
		const ASomniGoalAltar* Altar = GameMode->GetAltar();
		if (Core && Altar)
		{
			Center = (Core->GetActorLocation() + Altar->GetActorLocation()) * 0.5;
		}
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	OverheadCamera = GetWorld()->SpawnActor<ASomniOverheadCamera>(
		FVector(Center.X, Center.Y, Center.Z + AutoOverheadHeight), FRotator(-90.0, 0.0, 0.0), Params);
	return OverheadCamera;
}

void ASomniPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

#if ENABLE_DRAW_DEBUG
	// En cenital, marca al jugador y hacia dónde mira (su malla en primera persona no se ve desde arriba).
	APawn* MyPawn = GetPawn();
	if (bOverheadView && MyPawn)
	{
		const FVector Location = MyPawn->GetActorLocation();
		const FVector Forward = FRotator(0.0, GetControlRotation().Yaw, 0.0).Vector();
		DrawDebugCircle(GetWorld(), Location, 55.f, 24, FColor::White, false, -1.f, 0, 4.f, FVector(1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0), false);
		DrawDebugDirectionalArrow(GetWorld(), Location, Location + Forward * 160.0, 40.f, FColor::White, false, -1.f, 0, 4.f);
	}
#endif
}
