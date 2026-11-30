// Somnigraph - Actividad 1 (Steering Behaviors)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SomniGoalAltar.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInterface;

/**
 * ALTAR de recomposición: esfera trigger. Si el Núcleo entra -> "recomposición" -> Escapes++ y reinicio.
 * El origen del actor va en el suelo.
 */
UCLASS()
class ACTIVIDAD_1_VERA_XIMENEZ_MIGUEL_ANGEL_IA_API ASomniGoalAltar : public AActor
{
	GENERATED_BODY()

public:
	ASomniGoalAltar();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Somni|Componentes")
	TObjectPtr<USceneComponent> Root;

	/** Esfera de recomposición: solo detecta pawns (los sensores de steering la ignoran). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Somni|Componentes")
	TObjectPtr<USphereComponent> Trigger;

	/** Base decorativa (sin colisión). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Somni|Componentes")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	/** Cristal flotante que gira (sin colisión). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Somni|Componentes")
	TObjectPtr<UStaticMeshComponent> CrystalMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Somni|Componentes")
	TObjectPtr<UPointLightComponent> AltarLight;

	/** Material opcional para base y cristal (con parámetro vectorial ColorParameterName). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual")
	TObjectPtr<UMaterialInterface> AltarMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual")
	FName ColorParameterName = TEXT("Color");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual")
	FLinearColor AltarColor = FLinearColor(0.55f, 1.0f, 0.85f);

	/** Grados por segundo del cristal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Somni|Visual")
	float CrystalSpinSpeed = 60.f;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
