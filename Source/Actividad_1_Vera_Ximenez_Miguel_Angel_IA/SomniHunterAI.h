// Somnigraph - Actividad 1 (Steering Behaviors)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SomniHunterAI.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class USomniSteeringComponent;
class ASomniCoreNPC;

/**
 * CAZADOR (modo de prueba, tecla P): cápsula con Pursuit al Núcleo + ObstacleAvoidance.
 * ~10 % más rápido que el Núcleo pero con menos fuerza de giro. Captura por distancia.
 * Mientras está activo, el Núcleo lo trata como su amenaza.
 */
UCLASS()
class ACTIVIDAD_1_VERA_XIMENEZ_MIGUEL_ANGEL_IA_API ASomniHunterAI : public ACharacter
{
	GENERATED_BODY()

public:
	ASomniHunterAI();

	// ------------------------------------------------------------------ Componentes (cápsula = cilindro + 2 esferas)

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Somni|Componentes")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Somni|Componentes")
	TObjectPtr<UStaticMeshComponent> TopCapMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Somni|Componentes")
	TObjectPtr<UStaticMeshComponent> BottomCapMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Somni|Componentes")
	TObjectPtr<USomniSteeringComponent> Steering;

	// ------------------------------------------------------------------ Reglas

	/** Distancia (XY) a la que atrapa al Núcleo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Cazador", meta=(ClampMin="0"))
	float CaptureRadius = 110.f;

	/** Empieza la partida ya cazando (útil para pruebas). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Steering|Cazador")
	bool bStartHunting = false;

	/** Núcleo a perseguir. Si está vacío se busca el primero del nivel. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Steering|Objetivos")
	TObjectPtr<ASomniCoreNPC> TargetCore;

	// ------------------------------------------------------------------ Visual

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual")
	TObjectPtr<UMaterialInterface> HunterMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual")
	FName ColorParameterName = TEXT("Color");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual")
	FLinearColor HunterColor = FLinearColor(0.45f, 0.05f, 0.85f);

	// ------------------------------------------------------------------ API

	UFUNCTION(BlueprintPure, Category="Somni|Cazador")
	bool IsHunting() const { return bHunting; }

	/** Activa/desactiva el Cazador. Al activarse aparece en su punto de inicio. */
	UFUNCTION(BlueprintCallable, Category="Somni|Cazador")
	void SetHunting(bool bNewHunting);

	/** Vuelve al punto de inicio (reinicio de ronda). */
	UFUNCTION(BlueprintCallable, Category="Somni|Cazador")
	void ResetToHome();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	void ApplyHuntingState();

	bool bHunting = false;
	FTransform HomeTransform;
};
