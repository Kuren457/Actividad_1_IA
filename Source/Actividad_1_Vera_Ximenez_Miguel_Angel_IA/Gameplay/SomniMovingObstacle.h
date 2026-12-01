// Somnigraph - Actividad 1 (Steering Behaviors)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SomniMovingObstacle.generated.h"

class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ESomniObstacleMode : uint8
{
	/** Se desplaza entre dos puntos con un seno. */
	Oscilar		UMETA(DisplayName="Oscilar entre dos puntos"),
	/** Gira sobre su eje vertical. */
	Rotar		UMETA(DisplayName="Rotar")
};

/**
 * Obstáculo móvil (mesh BlockAll) que oscila entre dos puntos con un seno o rota.
 * Los dos puntos son: posición inicial ± MoveDirection * Amplitude.
 */
UCLASS()
class ACTIVIDAD_1_VERA_XIMENEZ_MIGUEL_ANGEL_IA_API ASomniMovingObstacle : public AActor
{
	GENERATED_BODY()

public:
	ASomniMovingObstacle();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Somni|Componentes")
	TObjectPtr<USceneComponent> Root;

	/** Malla de placeholder (cubo): se puede sustituir por una pieza del kit modular. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Somni|Componentes")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Obstaculo")
	ESomniObstacleMode Mode = ESomniObstacleMode::Oscilar;

	/** Dirección del desplazamiento (en el espacio local del actor). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Obstaculo", meta=(EditCondition="Mode==ESomniObstacleMode::Oscilar"))
	FVector MoveDirection = FVector(0.0, 1.0, 0.0);

	/** Distancia desde el centro hasta cada uno de los dos puntos extremos. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Obstaculo", meta=(ClampMin="0", EditCondition="Mode==ESomniObstacleMode::Oscilar"))
	float Amplitude = 500.f;

	/** Velocidad angular del seno (radianes/s). 1 = un ciclo cada ~6,3 s. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Obstaculo", meta=(ClampMin="0", EditCondition="Mode==ESomniObstacleMode::Oscilar"))
	float OscillationSpeed = 1.f;

	/** Grados por segundo en modo Rotar (negativo = sentido contrario). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Obstaculo", meta=(EditCondition="Mode==ESomniObstacleMode::Rotar"))
	float RotationSpeed = 45.f;

	/** Desfase inicial (radianes) para que varios obstáculos no vayan sincronizados. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Obstaculo")
	float PhaseOffset = 0.f;

	/** Vuelve a la posición/rotación inicial (reinicio de ronda). */
	UFUNCTION(BlueprintCallable, Category="Somni|Obstaculo")
	void ResetObstacle();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	FVector StartLocation = FVector::ZeroVector;
	FRotator StartRotation = FRotator::ZeroRotator;
	float ElapsedTime = 0.f;
};
