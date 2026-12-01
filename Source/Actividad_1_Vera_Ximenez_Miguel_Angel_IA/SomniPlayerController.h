// Somnigraph - Actividad 1 (Steering Behaviors)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SomniPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class USomniHUDWidget;
class ACameraActor;

/**
 * PlayerController de Somnigraph. BP_FirstPersonPlayerController del template hereda de esta clase,
 * así que conserva su lógica (añadir IMC_Default / IMC_MouseLook, controles táctiles) y gana:
 *   F  Absorber al Núcleo (IA_Absorb, en IMC_Default)
 *   P  Activar/desactivar el Cazador
 *   G  Activar/desactivar la visualización de depuración
 *   C  Alternar cámara del jugador / cámara cenital (en cenital se ocultan los actores con el tag HideInOverhead)
 *   R  Reiniciar la ronda
 *   T  Cámara lenta (dilatación global del tiempo)
 */
UCLASS()
class ACTIVIDAD_1_VERA_XIMENEZ_MIGUEL_ANGEL_IA_API ASomniPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASomniPlayerController();

	// ------------------------------------------------------------------ Input (Enhanced Input)

	/** F: absorber al Núcleo. Debe estar mapeada en IMC_Default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Input")
	TObjectPtr<UInputAction> AbsorbAction;

	/** P: activar/desactivar el Cazador. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Input")
	TObjectPtr<UInputAction> ToggleHunterAction;

	/** G: activar/desactivar la visualización de depuración. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Input")
	TObjectPtr<UInputAction> ToggleDebugAction;

	/** C: alternar cámara del jugador / cenital. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Input")
	TObjectPtr<UInputAction> ToggleCameraAction;

	/** R: reiniciar la ronda. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Input")
	TObjectPtr<UInputAction> ResetRoundAction;

	/** T: cámara lenta. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Input")
	TObjectPtr<UInputAction> SlowMotionAction;

	/** Mapping context con las teclas de Somnigraph que no van en IMC_Default (P, G, C, R, T). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Input")
	TObjectPtr<UInputMappingContext> SomniMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Input")
	int32 SomniMappingPriority = 1;

	/** Si falta alguna acción, se crea en tiempo de ejecución con su tecla por defecto (red de seguridad). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Input")
	bool bCreateMissingInputAtRuntime = true;

	// ------------------------------------------------------------------ Cámara

	/** Cámara cenital. Si está vacía se usa la primera ASomniOverheadCamera del nivel (o se crea una). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Camara")
	TObjectPtr<ACameraActor> OverheadCamera;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Camara", meta=(ClampMin="0"))
	float CameraBlendTime = 0.75f;

	/** Altura de la cámara cenital creada automáticamente. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Camara", meta=(ClampMin="0"))
	float AutoOverheadHeight = 4200.f;

	// ------------------------------------------------------------------ Tiempo y HUD

	/** Dilatación global del tiempo con la cámara lenta (T). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Tiempo", meta=(ClampMin="0.01", ClampMax="1"))
	float SlowMotionTimeDilation = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|HUD")
	TSubclassOf<USomniHUDWidget> HUDWidgetClass;

	UFUNCTION(BlueprintPure, Category="Somni")
	bool IsOverheadView() const { return bOverheadView; }

	UFUNCTION(BlueprintPure, Category="Somni")
	bool IsSlowMotion() const { return bSlowMotion; }

	virtual void PlayerTick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	void OnAbsorbPressed();
	void OnToggleHunterPressed();
	void OnToggleDebugPressed();
	void OnToggleCameraPressed();
	void OnResetRoundPressed();
	void OnSlowMotionPressed();

private:
	/** Crea acciones de respaldo para las que no tengan asset asignado. */
	void CreateFallbackInput();
	void AddSomniMappingContexts();
	UInputAction* MakeFallbackAction(const TCHAR* Name, const FKey& Key);
	ACameraActor* FindOrCreateOverheadCamera();

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> FallbackMappingContext;

	UPROPERTY(Transient)
	TObjectPtr<USomniHUDWidget> HUDWidget;

	bool bOverheadView = false;
	bool bSlowMotion = false;
};
